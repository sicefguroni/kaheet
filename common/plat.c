#define _POSIX_C_SOURCE 200809L

#include "plat.h"

#include <errno.h>
#include <time.h>

uint64_t plat_now_ms(void) {
    struct timespec now;

    if (clock_gettime(CLOCK_MONOTONIC, &now) != 0) {
        return 0;
    }

    return ((uint64_t)now.tv_sec * 1000ULL)
        + ((uint64_t)now.tv_nsec / 1000000ULL);
}

void plat_sleep_ms(uint32_t duration_ms) {
    struct timespec requested;

    requested.tv_sec = (time_t)(duration_ms / 1000U);
    requested.tv_nsec = (long)(duration_ms % 1000U) * 1000000L;

    while (nanosleep(&requested, &requested) != 0) {
        if (errno != EINTR) {
            break;
        }
    }
}

