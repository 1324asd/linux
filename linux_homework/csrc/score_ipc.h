// Shared IPC protocol for Proxx Minesweeper components
#pragma once
#include <stdint.h>

#define PROXX_SCORE_SOCK "/run/proxx/score.sock"
#define PROXX_LOG_PATH   "/var/lib/proxx/scores.log"
#define PROXX_LDB_PATH   "/var/lib/proxx/leaderboard.json"

typedef struct {
	uint32_t width;
	uint32_t height;
	uint32_t mines;
} ProxxBoard;

typedef struct {
	char username[64];
	uint32_t secondsElapsed;
	ProxxBoard board;
	uint32_t won;           // 1=win, 0=loss
	uint64_t finishedAt;    // unix seconds
} ProxxScoreMsg;

// Rank: win first, then shorter time, then higher density, then username
static inline int proxx_compare_score(const ProxxScoreMsg *a, const ProxxScoreMsg *b) {
	if (a->won != b->won) return (int)b->won - (int)a->won;
	if (a->secondsElapsed != b->secondsElapsed)
		return (a->secondsElapsed < b->secondsElapsed) ? -1 : 1;
	uint64_t cellsA = (uint64_t)a->board.width * (uint64_t)a->board.height;
	uint64_t cellsB = (uint64_t)b->board.width * (uint64_t)b->board.height;
	uint64_t denA = cellsA ? (a->board.mines * 100000ull) / cellsA : 0;
	uint64_t denB = cellsB ? (b->board.mines * 100000ull) / cellsB : 0;
	if (denA != denB) return (denB > denA) ? 1 : -1;
	// username tiebreak
	const unsigned char *ua = (const unsigned char*)a->username;
	const unsigned char *ub = (const unsigned char*)b->username;
	for (size_t i=0; i<sizeof(a->username); i++) {
		if (ua[i] != ub[i]) return (ua[i] < ub[i]) ? -1 : 1;
		if (ua[i] == '\0') break;
	}
	return 0;
}


