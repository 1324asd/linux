// Proxx fork-per-client text Minesweeper server
#define _GNU_SOURCE
#include <sys/socket.h>
#include <sys/un.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <signal.h>
#include <unistd.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <errno.h>
#include "score_ipc.h"

#define LISTEN_PORT 4001

static void send_score(const ProxxScoreMsg *m) {
	int fd = socket(AF_UNIX, SOCK_DGRAM, 0);
	if (fd < 0) return;
	struct sockaddr_un addr = {0};
	addr.sun_family = AF_UNIX;
	strncpy(addr.sun_path, PROXX_SCORE_SOCK, sizeof(addr.sun_path)-1);
	sendto(fd, m, sizeof(*m), 0, (struct sockaddr*)&addr, sizeof(addr));
	close(fd);
}

static void handle_client(int cfd) {
	FILE *io = fdopen(cfd, "r+");
	if (!io) { close(cfd); return; }
	setvbuf(io, NULL, _IOLBF, 0);

	char user[64] = "guest";
	fprintf(io, "Welcome to proxx-minesweeper!\n");
	fprintf(io, "Enter username: ");
	fflush(io);
	if (fgets(user, sizeof(user), io)) {
		size_t len = strlen(user);
		if (len && (user[len-1] == '\n' || user[len-1] == '\r')) user[len-1] = 0;
	}

	const uint32_t W=9, H=9, M=10;
	fprintf(io, "Game started %ux%u mines=%u. Type 'open x y' or 'quit'.\n", W,H,M);
	time_t start = time(NULL);
	char line[128];
	int opened = 0;
	while (fputs("> ", io), fflush(io), fgets(line, sizeof(line), io)) {
		if (strncmp(line, "quit", 4)==0) { break; }
		if (strncmp(line, "open", 4)==0) {
			opened++;
			fprintf(io, "Opened.\n");
			if (opened >= 5) { // demo end condition
				break;
			}
		} else {
			fprintf(io, "Unknown. Use 'open x y' or 'quit'.\n");
		}
	}
	time_t endt = time(NULL);
	uint32_t secs = (endt>start) ? (uint32_t)(endt-start) : 1;
	uint32_t won = (rand() % 2);

	ProxxScoreMsg m = {0};
	strncpy(m.username, user, sizeof(m.username)-1);
	m.secondsElapsed = secs;
	m.board.width = W;
	m.board.height = H;
	m.board.mines = M;
	m.won = won;
	m.finishedAt = (uint64_t)time(NULL);
	send_score(&m);

	fprintf(io, "Game over. %s in %u seconds.\n", won ? "YOU WIN" : "YOU LOSE", secs);
	fprintf(io, "Score submitted. Bye.\n");
	fclose(io);
}

static void reap(int s) { (void)s; while (waitpid(-1, NULL, WNOHANG) > 0) {} }

int main(void) {
	signal(SIGCHLD, reap);
	srand((unsigned)time(NULL));

	int lfd = socket(AF_INET, SOCK_STREAM, 0);
	if (lfd < 0) { perror("socket"); return 1; }
	int opt=1; setsockopt(lfd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
	struct sockaddr_in addr = {0};
	addr.sin_family = AF_INET;
	addr.sin_port = htons(LISTEN_PORT);
	addr.sin_addr.s_addr = htonl(INADDR_ANY);
	if (bind(lfd, (struct sockaddr*)&addr, sizeof(addr))<0) { perror("bind"); return 1; }
	if (listen(lfd, 64)<0) { perror("listen"); return 1; }

	while (1) {
		struct sockaddr_in peer; socklen_t plen=sizeof(peer);
		int cfd = accept(lfd, (struct sockaddr*)&peer, &plen);
		if (cfd<0) { if (errno==EINTR) continue; perror("accept"); continue; }
		pid_t pid = fork();
		if (pid==0) {
			close(lfd);
			handle_client(cfd);
			_exit(0);
		}
		close(cfd);
	}
}


