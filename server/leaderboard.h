#ifndef KAHEET_LEADERBOARD_H
#define KAHEET_LEADERBOARD_H

#include <stddef.h>

/* Ranking rules: docs/ARCHITECTURE.md §6. Line formats: docs/PROTOCOL.md. */

#define LEADERBOARD_TOP     5   /* entries in LEADERBOARD */
#define LEADERBOARD_PODIUM  3   /* places in GAMEOVER */

typedef struct RankEntry {
    const char *name;
    int         score;
    int         rank;           /* set by leaderboard_sort */
} RankEntry;

typedef struct RankInfo {
    int         rank;
    int         n;              /* number of players */
    const char *ahead_name;     /* "-" if first */
    int         ahead_gap;      /* 0 if first */
    const char *behind_name;    /* "-" if last */
    int         behind_gap;     /* 0 if last */
} RankInfo;

/* Highest score first, ties A-Z (case-insensitive). Sets ranks 1, 2, 2, 4. */
void leaderboard_sort(RankEntry *entries, int n);

/* Rank of sorted[index] and the nearest strictly higher/lower scorers.
 * A bad index (not 0..n-1) gives rank 0. */
RankInfo leaderboard_rank_info(const RankEntry *sorted, int n, int index);

/* The format functions take a sorted list and return the line length,
 * or -1 if buf is too small. */

/* "LEADERBOARD|k|Ana:2850,Ben:1900\n": the top 5. */
int leaderboard_format_leaderboard(const RankEntry *sorted, int n, char *buf, size_t cap);

/* "GAMEOVER|k|...\n": everyone ranked 1-3, so ties can make k more than 3. */
int leaderboard_format_gameover(const RankEntry *sorted, int n, char *buf, size_t cap);

/* Writes "RANK|rank|n|ahead|gap|behind|gap\n". Returns the length, or -1. */
int leaderboard_format_rank(const RankInfo *info, char *buf, size_t cap);

#endif
