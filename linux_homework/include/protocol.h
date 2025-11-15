#ifndef PROTOCOL_H
#define PROTOCOL_H

#include <stdint.h>

#define SERVER_LISTEN_ADDR "0.0.0.0"
#define SERVER_LISTEN_PORT 5555

#define LEADERBOARD_SOCK_PATH "/run/proxx/leaderboard.sock"
#define LEADERBOARD_DB_PATH "/var/lib/proxx/leaderboard.db"

#define MAX_NAME_LEN 64
#define MAX_LINE 512

typedef struct {
	int32_t rows;
	int32_t cols;
	int32_t mines;
} GameConfig;

typedef struct {
	int32_t score;
	int32_t duration_sec;
	char    username[MAX_NAME_LEN];
	char    mode[16]; /* e.g., default, special */
} ScoreEntry;

/* Simple text protocol over TCP for the game:
 * - Server greets and asks for username
 * - Client sends lines of commands:
 *   NEW rows cols mines
 *   OPEN r c
 *   FLAG r c
 *   QUIT
 * - Server responds with lines and board snapshots
 *
 * Leaderboard IPC protocol over Unix DGRAM socket:
 *  - Message type: 'S' submit ScoreEntry
 *  - Message type: 'Q' query top N (payload: int32_t N), reply via DGRAM
 */

#endif


