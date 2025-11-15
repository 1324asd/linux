#define _GNU_SOURCE
#include <arpa/inet.h>
#include <errno.h>
#include <netinet/in.h>
#include <signal.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/un.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>
#include "protocol.h"

/* From game_logic.c */
typedef struct GameState GameState;
GameState *game_new(int rows, int cols, int mines);
void game_free(GameState *g);
int game_open(GameState *g, int r, int c);
void game_flag(GameState *g, int r, int c);
void game_render(GameState *g, char *out, size_t outsz);
int game_score(GameState *g);

static void reap(int sig) {
	(void)sig;
	while (waitpid(-1, NULL, WNOHANG) > 0) {}
}

static int send_score_to_leaderboard(const ScoreEntry *se) {
	int fd = socket(AF_UNIX, SOCK_DGRAM, 0);
	if (fd < 0) return -1;
	struct sockaddr_un addr;
	memset(&addr, 0, sizeof(addr));
	addr.sun_family = AF_UNIX;
	strncpy(addr.sun_path, LEADERBOARD_SOCK_PATH, sizeof(addr.sun_path)-1);
	/* Message format: type 'S' + ScoreEntry raw */
	char buf[1 + sizeof(ScoreEntry)];
	buf[0] = 'S';
	memcpy(buf+1, se, sizeof(ScoreEntry));
	int rc = sendto(fd, buf, sizeof(buf), 0, (struct sockaddr*)&addr, sizeof(addr));
	close(fd);
	return rc < 0 ? -1 : 0;
}

static void handle_client(int cfd, struct sockaddr_in *peer) {
	FILE *io = fdopen(cfd, "r+");
	if (!io) { close(cfd); return; }
	setvbuf(io, NULL, _IOLBF, 0);

	fprintf(io, "Welcome to proxx-mines (daemon mode). Enter your username:\n> ");
	char username[MAX_NAME_LEN]={0};
	if (!fgets(username, sizeof(username), io)) { fclose(io); return; }
	char *nl = strchr(username, '\n'); if (nl) *nl=0;

	fprintf(io, "Hello %s. Commands: NEW r c m | OPEN r c | FLAG r c | QUIT\n", username);

	GameState *g = NULL;
	char line[MAX_LINE];
	time_t start = time(NULL);
	char mode[16]="default";

	while (fgets(line, sizeof(line), io)) {
		if (strncmp(line, "QUIT", 4)==0) {
			fprintf(io, "Bye.\n");
			break;
		} else if (strncmp(line, "NEW", 3)==0) {
			int r,c,m;
			if (sscanf(line+3, "%d %d %d", &r,&c,&m)!=3) {
				fprintf(io, "ERR usage: NEW rows cols mines\n");
				continue;
			}
			if (g) { game_free(g); g=NULL; }
			g = game_new(r,c,m);
			fprintf(io, "OK new game %dx%d with %d mines.\n", r,c,m);
		} else if (strncmp(line, "OPEN", 4)==0) {
			if (!g) { fprintf(io, "ERR start a game first.\n"); continue; }
			int r,c;
			if (sscanf(line+4, "%d %d", &r,&c)!=2) { fprintf(io, "ERR usage: OPEN r c\n"); continue; }
			int rc = game_open(g, r, c);
			char board[4096];
			game_render(g, board, sizeof(board));
			fprintf(io, "%s\n", board);
			if (rc < 0) {
				int score = game_score(g);
				fprintf(io, "BOOM! You lose. Score=%d\n", score);
				ScoreEntry se = { .score=score, .duration_sec=(int)(time(NULL)-start) };
				strncpy(se.username, username, sizeof(se.username)-1);
				strncpy(se.mode, mode, sizeof(se.mode)-1);
				send_score_to_leaderboard(&se);
				break;
			}
		} else if (strncmp(line, "FLAG", 4)==0) {
			if (!g) { fprintf(io, "ERR start a game first.\n"); continue; }
			int r,c;
			if (sscanf(line+4, "%d %d", &r,&c)!=2) { fprintf(io, "ERR usage: FLAG r c\n"); continue; }
			game_flag(g, r, c);
			char board[4096];
			game_render(g, board, sizeof(board));
			fprintf(io, "%s\n", board);
		} else if (strncmp(line, "MODE", 4)==0) {
			/* Placeholder to switch 'default'/'special' if upstream auth grants it */
			char m[16]; if (sscanf(line+4, "%15s", m)==1) { strncpy(mode, m, sizeof(mode)-1); fprintf(io, "OK mode=%s\n", mode); }
		} else {
			fprintf(io, "ERR unknown command.\n");
		}
	}

	if (g) {
		/* If ended by win */
		int score = game_score(g);
		if (score > 0) {
			ScoreEntry se = { .score=score, .duration_sec=(int)(time(NULL)-start) };
			strncpy(se.username, username, sizeof(se.username)-1);
			strncpy(se.mode, mode, sizeof(se.mode)-1);
			send_score_to_leaderboard(&se);
		}
		game_free(g);
	}
	fclose(io);
}

int main(void) {
	signal(SIGCHLD, reap);
	int sfd = socket(AF_INET, SOCK_STREAM, 0);
	if (sfd < 0) { perror("socket"); return 1; }
	int opt=1; setsockopt(sfd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

	struct sockaddr_in addr;
	memset(&addr, 0, sizeof(addr));
	addr.sin_family = AF_INET;
	addr.sin_port = htons(SERVER_LISTEN_PORT);
	addr.sin_addr.s_addr = htonl(INADDR_ANY);
	if (bind(sfd, (struct sockaddr*)&addr, sizeof(addr))<0) { perror("bind"); return 1; }
	if (listen(sfd, 64)<0) { perror("listen"); return 1; }

	fprintf(stdout, "mines_server listening on %d\n", SERVER_LISTEN_PORT);
	for (;;) {
		struct sockaddr_in peer; socklen_t plen=sizeof(peer);
		int cfd = accept(sfd, (struct sockaddr*)&peer, &plen);
		if (cfd < 0) {
			if (errno==EINTR) continue;
			perror("accept"); continue;
		}
		pid_t pid = fork();
		if (pid==0) {
			close(sfd);
			handle_client(cfd, &peer);
			_exit(0);
		}
		close(cfd);
	}
	return 0;
}


