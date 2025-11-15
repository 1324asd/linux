#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>
#include "protocol.h"

static int query_top(int topn) {
	int fd = socket(AF_UNIX, SOCK_DGRAM, 0);
	if (fd<0) { perror("socket"); return 1; }
	struct sockaddr_un local, remote;
	memset(&local, 0, sizeof(local));
	local.sun_family = AF_UNIX;
	snprintf(local.sun_path, sizeof(local.sun_path), "/run/proxx/proxxctl.%d", getpid());
	unlink(local.sun_path);
	if (bind(fd, (struct sockaddr*)&local, sizeof(local))<0) { perror("bind"); return 1; }

	memset(&remote, 0, sizeof(remote));
	remote.sun_family = AF_UNIX;
	strncpy(remote.sun_path, LEADERBOARD_SOCK_PATH, sizeof(remote.sun_path)-1);

	char msg[1 + sizeof(int32_t)];
	msg[0] = 'Q';
	memcpy(msg+1, &topn, sizeof(int32_t));
	if (sendto(fd, msg, sizeof(msg), 0, (struct sockaddr*)&remote, sizeof(remote))<0) { perror("sendto"); return 1; }

	char buf[8192];
	ssize_t n = recvfrom(fd, buf, sizeof(buf), 0, NULL, NULL);
	if (n <= 0) { perror("recvfrom"); return 1; }
	if (buf[0] != 'T') { fprintf(stderr, "bad reply\n"); return 1; }
	int32_t count; memcpy(&count, buf+1, sizeof(count));
	ScoreEntry *arr = (ScoreEntry*)(buf+1+sizeof(int32_t));
	if ((size_t)n < 1 + sizeof(int32_t) + count*sizeof(ScoreEntry)) {
		fprintf(stderr, "truncated reply\n"); return 1;
	}
	for (int i=0;i<count;i++) {
		printf("%2d) %-16s mode=%-8s score=%d dur=%ds\n", i+1, arr[i].username, arr[i].mode, arr[i].score, arr[i].duration_sec);
	}
	unlink(local.sun_path);
	close(fd);
	return 0;
}

int main(int argc, char **argv) {
	int n = 10;
	if (argc > 1) n = atoi(argv[1]);
	if (n < 1) n = 10;
	return query_top(n);
}


