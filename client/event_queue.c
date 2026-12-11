#include "event_queue.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static bool evq_lock(EventQueue *q) {
    return pthread_mutex_lock(&q->lock) == 0;
}

static void evq_unlock(EventQueue *q) {
    if (pthread_mutex_unlock(&q->lock) != 0) {
        fprintf(stderr, "event_queue: pthread_mutex_unlock failed\n");
        abort();
    }
}

bool evq_init(EventQueue *q) {
    q->head = 0;
    q->tail = 0;
    q->count = 0;
    q->disconnect_pending = false;
    return pthread_mutex_init(&q->lock, NULL) == 0;
}

void evq_destroy(EventQueue *q) {
    if (pthread_mutex_destroy(&q->lock) != 0) {
        fprintf(stderr, "event_queue: pthread_mutex_destroy failed\n");
    }
}

EvqStatus evq_push_line(EventQueue *q, const char *line) {
    if (strlen(line) >= EVQ_LINE_MAX) {
        return EVQ_TOO_LONG;
    }

    if (!evq_lock(q)) {
        return EVQ_ERROR;
    }

    EvqStatus status = EVQ_FULL;
    if (q->count < EVQ_CAPACITY) {
        snprintf(q->lines[q->tail], EVQ_LINE_MAX, "%s", line);
        q->tail = (q->tail + 1) % EVQ_CAPACITY;
        q->count++;
        status = EVQ_OK;
    }

    evq_unlock(q);
    return status;
}

bool evq_push_disconnect(EventQueue *q) {
    if (!evq_lock(q)) {
        return false;
    }
    q->disconnect_pending = true;
    evq_unlock(q);
    return true;
}

bool evq_pop(EventQueue *q, Event *out) {
    if (!evq_lock(q)) {
        return false;
    }

    bool have_event = true;
    if (q->count > 0) {
        out->type = EV_LINE;
        snprintf(out->line, EVQ_LINE_MAX, "%s", q->lines[q->head]);
        q->head = (q->head + 1) % EVQ_CAPACITY;
        q->count--;
    } else if (q->disconnect_pending) {
        out->type = EV_DISCONNECTED;
        out->line[0] = '\0';
        q->disconnect_pending = false;
    } else {
        have_event = false;
    }

    evq_unlock(q);
    return have_event;
}
