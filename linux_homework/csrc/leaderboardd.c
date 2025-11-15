// Proxx leaderboard daemon: receives scores over UNIX DGRAM and persists leaderboard
#define _GNU_SOURCE
#include <sys/socket.h>
#include <sys/un.h>
#include <sys/stat.h>
#include <unistd.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <errno.h>
#include "score_ipc.h"

#define MAX_ENTRIES 1000
#define TOP_N 20

typedef struct {
	ProxxScoreMsg msg;
} Entry;

static Entry entries[MAX_ENTRIES];
static size_t entryCount = 0;

static int cmp_entry(const void *a, const void *b) {
	const Entry *ea = (const Entry*)a, *eb = (const Entry*)b;
	return proxx_compare_score(&ea->msg, &eb->msg);
}

static void write_leaderboard_json(void) {
	qsort(entries, entryCount, sizeof(Entry), cmp_entry);
	FILE *f = fopen(PROXX_LDB_PATH, "w");
	if (!f) return;
	fprintf(f, "{ \"top\": [\n");
	size_t limit = entryCount < TOP_N ? entryCount : TOP_N;
	for (size_t i=0; i<limit; i++) {
		const ProxxScoreMsg *m = &entries[i].msg;
		fprintf(f,
			"  {\"rank\": %zu, \"user\": \"%s\", \"won\": %u, \"seconds\": %u, "
			"\"w\": %u, \"h\": %u, \"mines\": %u, \"ts\": %llu}%s\n",
			i+1, m->username, m->won, m->secondsElapsed,
			m->board.width, m->board.height, m->board.mines,
			(unsigned long long)m->finishedAt, (i+1<limit)?",":"");
	}
	fprintf(f, "] }\n");
	fclose(f);
}

int main(void) {
	umask(0077);
	mkdir("/run/proxx", 0755);
	mkdir("/var/lib/proxx", 0750);

	FILE *logf = fopen(PROXX_LOG_PATH, "a");
	if (!logf) {
		perror("open log");
		return 1;
	}

	int fd = socket(AF_UNIX, SOCK_DGRAM, 0);
	if (fd < 0) { perror("socket"); return 1; }

	struct sockaddr_un addr = {0};
	addr.sun_family = AF_UNIX;
	strncpy(addr.sun_path, PROXX_SCORE_SOCK, sizeof(addr.sun_path)-1);
	unlink(PROXX_SCORE_SOCK);
	if (bind(fd, (struct sockaddr*)&addr, sizeof(addr)) < 0) {
		perror("bind");
		return 1;
	}
	chmod(PROXX_SCORE_SOCK, 0660);

	if (daemon(0, 0) < 0) {
		perror("daemon");
	}

	while (1) {
		ProxxScoreMsg m;
		ssize_t n = recv(fd, &m, sizeof(m), 0);
		if (n < 0) {
			if (errno == EINTR) continue;
			perror("recv");
			sleep(1);
			continue;
		}
		if ((size_t)n < sizeof(ProxxScoreMsg)) continue;

		fprintf(logf, "%llu %s won=%u sec=%u %ux%u mines=%u\n",
			(unsigned long long)m.finishedAt, m.username, m.won, m.secondsElapsed,
			m.board.width, m.board.height, m.board.mines);
		fflush(logf);

		if (entryCount < MAX_ENTRIES) {
			entries[entryCount++].msg = m;
		} else {
			entries[rand() % MAX_ENTRIES].msg = m;
		}
		write_leaderboard_json();
	}
}


