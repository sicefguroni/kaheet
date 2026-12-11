#include "check.h"
#include "scoring.h"

static int test_speed(void) {
    int f = 0;
    uint32_t ms;
    int prev;

    CHECK(f, scoring_speed_points(0, 20000) == 1000);       /* instant */
    CHECK(f, scoring_speed_points(1, 20000) == 1000);       /* 999.975 */
    CHECK(f, scoring_speed_points(2000, 20000) == 950);
    CHECK(f, scoring_speed_points(10000, 20000) == 750);    /* half time */
    CHECK(f, scoring_speed_points(19999, 20000) == 500);    /* last millisecond */
    CHECK(f, scoring_speed_points(20000, 20000) == 500);    /* buzzer */
    CHECK(f, scoring_speed_points(20250, 20000) == 500);    /* grace period */
    CHECK(f, scoring_speed_points(2500, 5000) == 750);      /* shortest limit */
    CHECK(f, scoring_speed_points(30000, 60000) == 750);    /* longest limit */
    CHECK(f, scoring_speed_points(1000, 0) == 500);         /* limit 0 */

    /* Halves round up: 999.5 -> 1000, 998.5 -> 999. */
    CHECK(f, scoring_speed_points(1, 1000) == 1000);
    CHECK(f, scoring_speed_points(3, 1000) == 999);

    /* Every millisecond: stays in 500-1000 and never goes up. */
    prev = SCORING_MAX_POINTS;
    for (ms = 0; ms <= 20000; ms++) {
        int pts = scoring_speed_points(ms, 20000);
        if (pts < SCORING_MIN_POINTS || pts > SCORING_MAX_POINTS || pts > prev) {
            FAIL(f, "speed points %d at %u ms (previous %d)", pts, (unsigned)ms, prev);
            break;
        }
        prev = pts;
    }

    return f;
}

static int test_streak_bonus(void) {
    int f = 0;

    CHECK(f, scoring_streak_bonus(0) == 0);
    CHECK(f, scoring_streak_bonus(1) == 0);
    CHECK(f, scoring_streak_bonus(2) == 100);
    CHECK(f, scoring_streak_bonus(3) == 200);
    CHECK(f, scoring_streak_bonus(4) == 300);
    CHECK(f, scoring_streak_bonus(5) == 400);
    CHECK(f, scoring_streak_bonus(6) == 500);
    CHECK(f, scoring_streak_bonus(7) == 500);                /* capped */

    return f;
}

static int test_answer(void) {
    int f = 0;
    int streak;
    int i;

    /* Examples table in ARCHITECTURE.md §6. */
    streak = 0;
    CHECK(f, scoring_answer(true, 2000, 20000, &streak) == 950);
    CHECK(f, streak == 1);

    streak = 2;
    CHECK(f, scoring_answer(true, 10000, 20000, &streak) == 950);
    CHECK(f, streak == 3);

    streak = 6;
    CHECK(f, scoring_answer(true, 20000, 20000, &streak) == 1000);
    CHECK(f, streak == 7);

    streak = 4;
    CHECK(f, scoring_answer(false, 1000, 20000, &streak) == 0);
    CHECK(f, streak == 0);

    /* 7 instant answers in a row: 1000, 1100 ... 1500, 1500. */
    streak = 0;
    for (i = 1; i <= 7; i++) {
        int expected = 1000 + (i <= 6 ? 100 * (i - 1) : 500);
        CHECK(f, scoring_answer(true, 0, 20000, &streak) == expected);
        CHECK(f, streak == i);
    }

    /* Wrong answer resets the streak. */
    CHECK(f, scoring_answer(false, 0, 20000, &streak) == 0);
    CHECK(f, scoring_answer(true, 0, 20000, &streak) == 1000);
    CHECK(f, streak == 1);

    return f;
}

int test_scoring(void) {
    return test_speed() + test_streak_bonus() + test_answer();
}
