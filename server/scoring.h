#ifndef KAHEET_SCORING_H
#define KAHEET_SCORING_H

#include <stdbool.h>
#include <stdint.h>

/* Scoring rules: docs/ARCHITECTURE.md §6. */

#define SCORING_MAX_POINTS   1000
#define SCORING_MIN_POINTS    500   /* correct answer at the buzzer */
#define SCORING_BONUS_STEP    100
#define SCORING_BONUS_MAX     500

/* 1000 if instant, 500 at the buzzer. Late answers (grace period) and limit 0 give 500. */
int scoring_speed_points(uint32_t elapsed_ms, uint32_t limit_ms);

/* 0 for streak 0-1, then +100 per answer, capped at 500. */
int scoring_streak_bonus(int streak);

/* Returns the points (0 if wrong) and updates *streak.
 * Hold the room lock if *streak belongs to a shared Player. */
int scoring_answer(bool correct, uint32_t elapsed_ms, uint32_t limit_ms, int *streak);

#endif
