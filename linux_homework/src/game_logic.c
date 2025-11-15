#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>
#include <time.h>
#include "protocol.h"

typedef struct {
	int rows;
	int cols;
	int mines;
	unsigned char *mined;   /* rows*cols, 1 if mine */
	unsigned char *opened;  /* rows*cols */
	unsigned char *flagged; /* rows*cols */
	int cells_opened;
	time_t started_at;
	bool over;
	bool won;
} GameState;

static inline int idx(GameState *g, int r, int c) {
	return r * g->cols + c;
}

static int count_adjacent(GameState *g, int r, int c) {
	int cnt = 0;
	for (int dr=-1; dr<=1; dr++) {
		for (int dc=-1; dc<=1; dc++) {
			if (dr==0 && dc==0) continue;
			int nr=r+dr, nc=c+dc;
			if (nr<0||nr>=g->rows||nc<0||nc>=g->cols) continue;
			if (g->mined[idx(g,nr,nc)]) cnt++;
		}
	}
	return cnt;
}

static void shuffle(int *a, int n) {
	for (int i=n-1;i>0;i--) {
		int j = rand() % (i+1);
		int t=a[i]; a[i]=a[j]; a[j]=t;
	}
}

GameState *game_new(int rows, int cols, int mines) {
	if (rows<5) rows=5;
	if (cols<5) cols=5;
	if (mines<1) mines=1;
	int total = rows*cols;
	if (mines > total-1) mines = total-1;

	GameState *g = calloc(1, sizeof(GameState));
	g->rows=rows; g->cols=cols; g->mines=mines;
	g->mined = calloc(total, 1);
	g->opened = calloc(total, 1);
	g->flagged = calloc(total, 1);
	g->started_at = time(NULL);

	int *pos = malloc(total*sizeof(int));
	for (int i=0;i<total;i++) pos[i]=i;
	shuffle(pos, total);
	for (int i=0;i<mines;i++) g->mined[pos[i]] = 1;
	free(pos);
	return g;
}

void game_free(GameState *g) {
	if (!g) return;
	free(g->mined);
	free(g->opened);
	free(g->flagged);
	free(g);
}

static void open_zero_flood(GameState *g, int r, int c) {
	int qcap = g->rows*g->cols;
	int *qr = malloc(qcap*sizeof(int));
	int *qc = malloc(qcap*sizeof(int));
	int qh=0, qt=0;
	qr[qt]=r; qc[qt]=c; qt++;
	while (qh<qt) {
		int cr = qr[qh], cc = qc[qh]; qh++;
		int i = idx(g,cr,cc);
		if (g->opened[i]) continue;
		g->opened[i]=1; g->cells_opened++;
		if (count_adjacent(g, cr, cc)==0) {
			for (int dr=-1; dr<=1; dr++) {
				for (int dc=-1; dc<=1; dc++) {
					if (dr==0 && dc==0) continue;
					int nr=cr+dr, nc=cc+dc;
					if (nr<0||nr>=g->rows||nc<0||nc>=g->cols) continue;
					int ni = idx(g,nr,nc);
					if (!g->opened[ni] && !g->flagged[ni]) {
						qr[qt]=nr; qc[qt]=nc; qt++;
					}
				}
			}
		}
	}
	free(qr); free(qc);
}

int game_open(GameState *g, int r, int c) {
	if (g->over) return 0;
	if (r<0||r>=g->rows||c<0||c>=g->cols) return 0;
	int i = idx(g,r,c);
	if (g->opened[i] || g->flagged[i]) return 0;
	if (g->mined[i]) {
		g->over=true; g->won=false;
		return -1;
	}
	open_zero_flood(g, r, c);
	int safe_cells = g->rows*g->cols - g->mines;
	if (g->cells_opened >= safe_cells) {
		g->over=true; g->won=true;
	}
	return 1;
}

void game_flag(GameState *g, int r, int c) {
	if (g->over) return;
	if (r<0||r>=g->rows||c<0||c>=g->cols) return;
	int i=idx(g,r,c);
	if (g->opened[i]) return;
	g->flagged[i] = !g->flagged[i];
}

void game_render(GameState *g, char *out, size_t outsz) {
	/* Simple ASCII board */
	size_t off=0;
	for (int r=0;r<g->rows;r++) {
		for (int c=0;c<g->cols;c++) {
			int i=idx(g,r,c);
			char ch='.';
			if (g->opened[i]) {
				int adj = count_adjacent(g,r,c);
				ch = adj ? ('0'+adj) : ' ';
			} else if (g->flagged[i]) {
				ch = 'F';
			} else {
				ch = '#';
			}
			if (off+2<outsz) {
				out[off++]=ch; out[off++]=' ';
			}
		}
		if (off+1<outsz) out[off++]='\n';
	}
	if (off<outsz) out[off]='\0';
}

int game_score(GameState *g) {
	if (!g->over) return 0;
	int base = g->rows*g->cols - g->mines;
	int time_penalty = (int)(time(NULL) - g->started_at);
	if (!g->won) return base/10;
	int score = base * 10 - time_penalty;
	if (score < 0) score = 0;
	return score;
}

/* Expose small API */
typedef struct GameState GameStatePublic;
GameStatePublic *game_new(int rows, int cols, int mines);
void game_free(GameStatePublic *g);
int game_open(GameStatePublic *g, int r, int c);
void game_flag(GameStatePublic *g, int r, int c);
void game_render(GameStatePublic *g, char *out, size_t outsz);
int game_score(GameStatePublic *g);


