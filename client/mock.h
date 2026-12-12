#ifndef KAHEET_CLIENT_MOCK_H
#define KAHEET_CLIENT_MOCK_H

#include <stdbool.h>
#include <stddef.h>

#include "event_queue.h"

/* Scripted server lines for --mock. Lines go through the same EventQueue the net thread fills. */

typedef struct {
    size_t next;
    double start;
    bool   started;
} Mock;

void mock_init(Mock *m);

/* Pushes every line whose time has come. now is in seconds; the first call starts the clock. */
void mock_poll(Mock *m, EventQueue *q, double now);

bool mock_done(const Mock *m);

#endif
