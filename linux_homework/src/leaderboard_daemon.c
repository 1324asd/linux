#define _GNU_SOURCE
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/un.h>
#include <time.h>
#include <unistd.h>
#include "protocol.h"

static int ensure_runtime_paths(void) {
	/* Ensure /run/proxx and /var/lib/proxx exist */
	if (mkdir("/run/proxx", 0755) < 0 && errno != EEXIST) {
		perror("mkdir /run/proxx"); return -1;
	}
	if (mkdir("/var/lib/proxx", 0755) < 0 && errno != EEXIST) {
		perror("mkdir /var/lib/proxx"); return -1;
	}
	return 0;
}

static int persist_score(const ScoreEntry *se) {
	FILE *f = fopen(LEADERBOARD_DB_PATH, "a");
	if (!f) { perror("open db"); return -1; }
	/* Simple line-based CSV: ts,username,mode,score,duration */
	time_t now = time(NULL);
	fprintf(f, "%ld,%s,%s,%d,%d\n", (long)now, se->username, se->mode, se->score, se->duration_sec);
	fclose(f);
	return 0;
}

static int compare_scores_desc(const void *a, const void *b) {
	const ScoreEntry *sa = a, *sb=b;
	if (sa->score != sb->score) return sb->score - sa->score;
	return sa->duration_sec - sb->duration_sec;
}

static int load_top(ScoreEntry *out, int maxn) {
	FILE *f = fopen(LEADERBOARD_DB_PATH, "r");
	if (!f) return 0;
	ScoreEntry *all = NULL; size_t cap=0, len=0;
	char *line = NULL; size_t n=0;
	while (getline(&line, &n, f) != -1) {
		long ts; char name[MAX_NAME_LEN], mode[16]; int score, dur;
		if (sscanf(line, "%ld,%63[^,],%15[^,],%d,%d", &ts, name, mode, &score, &dur)==5) {
			if (len==cap) { cap = cap?cap*2:64; all = realloc(all, cap*sizeof(*all)); }
			memset(&all[len], 0, sizeof(*all));
			all[len].score = score;
			all[len].duration_sec = dur;
			strncpy(all[len].username, name, sizeof(all[len].username)-1);
			strncpy(all[len].mode, mode, sizeof(all[len].mode)-1);
			len++;
		}
	}
	free(line); fclose(f);
	qsort(all, len, sizeof(*all), compare_scores_desc);
	int outn = (len< (size_t)maxn) ? (int)len : maxn;
	for (int i=0;i<outn;i++) out[i]=all[i];
	free(all);
	return outn;
}

int main(void) {
	if (ensure_runtime_paths()<0) return 1;
	unlink(LEADERBOARD_SOCK_PATH);
	int fd = socket(AF_UNIX, SOCK_DGRAM, 0);
	if (fd<0) { perror("socket"); return 1; }
	struct sockaddr_un addr;
	memset(&addr, 0, sizeof(addr));
	addr.sun_family = AF_UNIX;
	strncpy(addr.sun_path, LEADERBOARD_SOCK_PATH, sizeof(addr.sun_path)-1);
	if (bind(fd, (struct sockaddr*)&addr, sizeof(addr))<0) { perror("bind"); return 1; }
	chmod(LEADERBOARD_SOCK_PATH, 0666);
	fprintf(stdout, "leaderboardd ready at %s\n", LEADERBOARD_SOCK_PATH);

	for (;;) {
		char buf[1024];
		struct sockaddr_un peer; socklen_t plen=sizeof(peer);
		ssize_t n = recvfrom(fd, buf, sizeof(buf), 0, (struct sockaddr*)&peer, &plen);
		if (n <= 0) { if (errno==EINTR) continue; perror("recvfrom"); continue; }
		if (buf[0]=='S' && n >= 1 + (ssize_t)sizeof(ScoreEntry)) {
			ScoreEntry se;
			memcpy(&se, buf+1, sizeof(se));
			persist_score(&se);
		} else if (buf[0]=='Q' && n >= 1 + (ssize_t)sizeof(int32_t)) {
			int32_t topn;
			memcpy(&topn, buf+1, sizeof(topn));
			if (topn<1) topn=10; if (topn>100) topn=100;
			ScoreEntry arr[100];
			int got = load_top(arr, topn);
			/* reply: 'T' + int32_t count + array of ScoreEntry (count) */
			size_t reply_sz = 1 + sizeof(int32_t) + got*sizeof(ScoreEntry);
			char *reply = malloc(reply_sz);
			reply[0] = 'T';
			memcpy(reply+1, &got, sizeof(int32_t));
			memcpy(reply+1+sizeof(int32_t), arr, got*sizeof(ScoreEntry));
			sendto(fd, reply, reply_sz, 0, (struct sockaddr*)&peer, plen);
			free(reply);
		}
	}
}


