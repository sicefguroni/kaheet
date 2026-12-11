#ifndef KAHEET_TESTS_CHECK_H
#define KAHEET_TESTS_CHECK_H

#include <stdio.h>

/*
 * Tiny test helpers. A failed check is recorded and the test keeps going, so one
 * run reports every broken check. `failures` is any int lvalue you own.
 */
#define FAIL(failures, ...)                                         \
    do {                                                            \
        fprintf(stderr, "FAIL %s:%d: ", __FILE__, __LINE__);        \
        fprintf(stderr, __VA_ARGS__);                               \
        fputc('\n', stderr);                                        \
        (failures)++;                                               \
    } while (0)

#define CHECK(failures, cond)                                       \
    do {                                                            \
        if (!(cond)) {                                              \
            FAIL(failures, "%s", #cond);                            \
        }                                                           \
    } while (0)

#endif
