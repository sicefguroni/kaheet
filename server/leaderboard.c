#include "leaderboard.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Case-insensitive strcmp (strcasecmp isn't available on Windows). */
static int name_compare(const char *a, const char *b) {
    while (*a != '\0' && tolower((unsigned char)*a) == tolower((unsigned char)*b)) {
        a++;
        b++;
    }
    return tolower((unsigned char)*a) - tolower((unsigned char)*b);
}

static int entry_compare(const void *pa, const void *pb) {
    const RankEntry *a = pa;
    const RankEntry *b = pb;
    int diff;

    if (a->score != b->score) {
        return a->score > b->score ? -1 : 1;
    }
    diff = name_compare(a->name, b->name);
    return diff != 0 ? diff : strcmp(a->name, b->name);
}

void leaderboard_sort(RankEntry *entries, int n) {
    int i;

    if (n <= 0) {
        return;
    }
    qsort(entries, (size_t)n, sizeof(entries[0]), entry_compare);
    /* A tie copies the rank above; others get their position, so ranks skip after ties. */
    for (i = 0; i < n; i++) {
        entries[i].rank = (i > 0 && entries[i].score == entries[i - 1].score)
                              ? entries[i - 1].rank
                              : i + 1;
    }
}

RankInfo leaderboard_rank_info(const RankEntry *sorted, int n, int index) {
    RankInfo info = {0, n, "-", 0, "-", 0};
    int score;
    int i;

    if (index < 0 || index >= n) {
        return info;                    /* rank 0 = not found */
    }
    info.rank = sorted[index].rank;
    score = sorted[index].score;

    for (i = index - 1; i >= 0; i--) {
        if (sorted[i].score > score) {
            info.ahead_name = sorted[i].name;
            info.ahead_gap = sorted[i].score - score;
            break;
        }
    }
    for (i = index + 1; i < n; i++) {
        if (sorted[i].score < score) {
            info.behind_name = sorted[i].name;
            info.behind_gap = score - sorted[i].score;
            break;
        }
    }
    return info;
}

/* Writes "<type>|k|Name:score,...\n" with the first k entries. */
static int format_entries(const char *type, const RankEntry *sorted, int k,
                          char *buf, size_t cap) {
    size_t len;
    int written;
    int i;

    written = snprintf(buf, cap, "%s|%d|", type, k);
    if (written < 0 || (size_t)written >= cap) {
        return -1;
    }
    len = (size_t)written;

    for (i = 0; i < k; i++) {
        written = snprintf(buf + len, cap - len, "%s%s:%d",
                           i > 0 ? "," : "", sorted[i].name, sorted[i].score);
        if (written < 0 || (size_t)written >= cap - len) {
            return -1;
        }
        len += (size_t)written;
    }

    if (len + 1 >= cap) {
        return -1;
    }
    buf[len++] = '\n';
    buf[len] = '\0';
    return (int)len;
}

int leaderboard_format_leaderboard(const RankEntry *sorted, int n, char *buf, size_t cap) {
    int k = n < LEADERBOARD_TOP ? n : LEADERBOARD_TOP;

    return format_entries("LEADERBOARD", sorted, k, buf, cap);
}

int leaderboard_format_gameover(const RankEntry *sorted, int n, char *buf, size_t cap) {
    int k = 0;

    while (k < n && sorted[k].rank <= LEADERBOARD_PODIUM) {
        k++;                            /* everyone ranked 1-3, ties included */
    }
    return format_entries("GAMEOVER", sorted, k, buf, cap);
}

int leaderboard_format_rank(const RankInfo *info, char *buf, size_t cap) {
    int written = snprintf(buf, cap, "RANK|%d|%d|%s|%d|%s|%d\n",
                           info->rank, info->n, info->ahead_name, info->ahead_gap,
                           info->behind_name, info->behind_gap);

    if (written < 0 || (size_t)written >= cap) {
        return -1;
    }
    return written;
}
