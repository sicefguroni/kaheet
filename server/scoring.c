#include "scoring.h"

int scoring_speed_points(uint32_t elapsed_ms, uint32_t limit_ms) {
    uint64_t scaled;
    uint64_t quotient;
    uint64_t remainder;

    if (limit_ms == 0) {
        return SCORING_MIN_POINTS;
    }
    if (elapsed_ms > limit_ms) {
        elapsed_ms = limit_ms;
    }

    /* round(1000 - 500 * elapsed / limit) in integers; halves round up. */
    scaled = (uint64_t)SCORING_MIN_POINTS * elapsed_ms;
    quotient = scaled / limit_ms;
    remainder = scaled % limit_ms;
    return SCORING_MAX_POINTS - (int)quotient - (2 * remainder > limit_ms ? 1 : 0);
}

int scoring_streak_bonus(int streak) {
    int bonus;

    if (streak <= 1) {
        return 0;
    }
    bonus = SCORING_BONUS_STEP * (streak - 1);
    return bonus > SCORING_BONUS_MAX ? SCORING_BONUS_MAX : bonus;
}

int scoring_answer(bool correct, uint32_t elapsed_ms, uint32_t limit_ms, int *streak) {
    if (!correct) {
        *streak = 0;
        return 0;
    }
    *streak += 1;
    return scoring_speed_points(elapsed_ms, limit_ms) + scoring_streak_bonus(*streak);
}
