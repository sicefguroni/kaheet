#include "check.h"
#include "leaderboard.h"

#include <string.h>

static char line[256];

static int test_sort(void) {
    int f = 0;
    RankEntry e[] = {{"Dee", 500, 0}, {"Cy", 800, 0}, {"Ana", 900, 0}, {"Ben", 800, 0}};
    RankEntry all_tied[] = {{"cy", 100, 0}, {"Ana", 100, 0}, {"ben", 100, 0}};
    RankEntry zeros[] = {{"Ben", 0, 0}, {"Ana", 0, 0}};

    /* Ties share a rank: 1, 2, 2, 4. Tied names A-Z. */
    leaderboard_sort(e, 4);
    CHECK(f, strcmp(e[0].name, "Ana") == 0 && e[0].rank == 1);
    CHECK(f, strcmp(e[1].name, "Ben") == 0 && e[1].rank == 2);
    CHECK(f, strcmp(e[2].name, "Cy") == 0 && e[2].rank == 2);
    CHECK(f, strcmp(e[3].name, "Dee") == 0 && e[3].rank == 4);

    /* Alphabetical order ignores case. */
    leaderboard_sort(all_tied, 3);
    CHECK(f, strcmp(all_tied[0].name, "Ana") == 0);
    CHECK(f, strcmp(all_tied[1].name, "ben") == 0);
    CHECK(f, strcmp(all_tied[2].name, "cy") == 0);
    CHECK(f, all_tied[0].rank == 1 && all_tied[1].rank == 1 && all_tied[2].rank == 1);

    /* Everyone at 0 (start of the game). */
    leaderboard_sort(zeros, 2);
    CHECK(f, strcmp(zeros[0].name, "Ana") == 0 && zeros[1].rank == 1);

    leaderboard_sort(e, 0);                                   /* no players: no crash */

    return f;
}

static int test_rank_info(void) {
    int f = 0;
    RankEntry e[] = {{"Ana", 900, 0}, {"Ben", 800, 0}, {"Cy", 800, 0}, {"Dee", 500, 0}};
    RankEntry one[] = {{"Solo", 1200, 0}};
    RankEntry two[] = {{"Ana", 950, 0}, {"Ben", 0, 0}};
    RankInfo r;

    leaderboard_sort(e, 4);

    /* First place: no one ahead. */
    r = leaderboard_rank_info(e, 4, 0);
    CHECK(f, r.rank == 1 && r.n == 4);
    CHECK(f, strcmp(r.ahead_name, "-") == 0 && r.ahead_gap == 0);
    CHECK(f, strcmp(r.behind_name, "Ben") == 0 && r.behind_gap == 100);

    /* Tied players skip each other (strictly higher/lower). */
    r = leaderboard_rank_info(e, 4, 1);
    CHECK(f, r.rank == 2);
    CHECK(f, strcmp(r.ahead_name, "Ana") == 0 && r.ahead_gap == 100);
    CHECK(f, strcmp(r.behind_name, "Dee") == 0 && r.behind_gap == 300);
    r = leaderboard_rank_info(e, 4, 2);
    CHECK(f, r.rank == 2 && strcmp(r.ahead_name, "Ana") == 0);

    /* Last place: no one behind. */
    r = leaderboard_rank_info(e, 4, 3);
    CHECK(f, r.rank == 4);
    CHECK(f, strcmp(r.ahead_name, "Cy") == 0 && r.ahead_gap == 300);
    CHECK(f, strcmp(r.behind_name, "-") == 0 && r.behind_gap == 0);

    /* Single player. */
    leaderboard_sort(one, 1);
    r = leaderboard_rank_info(one, 1, 0);
    CHECK(f, r.rank == 1 && r.n == 1);
    CHECK(f, strcmp(r.ahead_name, "-") == 0 && strcmp(r.behind_name, "-") == 0);

    /* PROTOCOL.md example. */
    leaderboard_sort(two, 2);
    r = leaderboard_rank_info(two, 2, 0);
    CHECK(f, leaderboard_format_rank(&r, line, sizeof(line)) > 0);
    CHECK(f, strcmp(line, "RANK|1|2|-|0|Ben|950\n") == 0);
    r = leaderboard_rank_info(two, 2, 1);
    leaderboard_format_rank(&r, line, sizeof(line));
    CHECK(f, strcmp(line, "RANK|2|2|Ana|950|-|0\n") == 0);

    /* Bad index: rank 0, no crash. */
    r = leaderboard_rank_info(two, 2, 2);
    CHECK(f, r.rank == 0 && strcmp(r.ahead_name, "-") == 0);
    r = leaderboard_rank_info(two, 2, -1);
    CHECK(f, r.rank == 0);

    /* Buffer too small: -1, never overflows. */
    {
        char small[8];
        r = leaderboard_rank_info(two, 2, 0);
        CHECK(f, leaderboard_format_rank(&r, small, sizeof(small)) == -1);
    }

    return f;
}

static int test_format(void) {
    int f = 0;
    RankEntry seven[] = {{"G", 100, 0}, {"F", 200, 0}, {"E", 300, 0}, {"D", 400, 0},
                         {"C", 500, 0}, {"B", 600, 0}, {"A", 700, 0}};
    RankEntry two[] = {{"Ben", 0, 0}, {"Ana", 950, 0}};
    char small[16];
    int len;

    /* Only the top 5 are listed. */
    leaderboard_sort(seven, 7);
    len = leaderboard_format_leaderboard(seven, 7, line, sizeof(line));
    CHECK(f, strcmp(line, "LEADERBOARD|5|A:700,B:600,C:500,D:400,E:300\n") == 0);
    CHECK(f, len == (int)strlen(line));

    /* GAMEOVER lists the top 3. */
    leaderboard_format_gameover(seven, 7, line, sizeof(line));
    CHECK(f, strcmp(line, "GAMEOVER|3|A:700,B:600,C:500\n") == 0);

    /* Podium includes ties at 3rd; LEADERBOARD stays at 5. */
    {
        RankEntry tied[] = {{"Eve", 1200, 0}, {"Ana", 900, 0}, {"Gus", 800, 0},
                            {"Ben", 800, 0}, {"Cy", 800, 0}, {"Dee", 500, 0}};
        RankEntry top_tie[] = {{"B", 900, 0}, {"A", 900, 0}, {"C", 900, 0},
                               {"D", 900, 0}, {"E", 100, 0}};

        leaderboard_sort(tied, 6);
        leaderboard_format_gameover(tied, 6, line, sizeof(line));
        CHECK(f, strcmp(line, "GAMEOVER|5|Eve:1200,Ana:900,Ben:800,Cy:800,Gus:800\n") == 0);

        leaderboard_format_leaderboard(tied, 6, line, sizeof(line));
        CHECK(f, strcmp(line, "LEADERBOARD|5|Eve:1200,Ana:900,Ben:800,Cy:800,Gus:800\n") == 0);

        /* 4 tied for 1st: all on the podium, rank 5 is not. */
        leaderboard_sort(top_tie, 5);
        leaderboard_format_gameover(top_tie, 5, line, sizeof(line));
        CHECK(f, strcmp(line, "GAMEOVER|4|A:900,B:900,C:900,D:900\n") == 0);
    }

    /* Fewer players than the limit: PROTOCOL.md example. */
    leaderboard_sort(two, 2);
    leaderboard_format_leaderboard(two, 2, line, sizeof(line));
    CHECK(f, strcmp(line, "LEADERBOARD|2|Ana:950,Ben:0\n") == 0);

    /* No players. */
    leaderboard_format_leaderboard(two, 0, line, sizeof(line));
    CHECK(f, strcmp(line, "LEADERBOARD|0|\n") == 0);

    /* Buffer too small: -1, never overflows. */
    CHECK(f, leaderboard_format_leaderboard(seven, 7, small, sizeof(small)) == -1);

    return f;
}

int test_leaderboard(void) {
    return test_sort() + test_rank_info() + test_format();
}
