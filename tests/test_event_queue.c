#include <pthread.h>
#include <sched.h>
#include <stdio.h>
#include <string.h>

#include "check.h"
#include "event_queue.h"

#define MSG_COUNT 10000  /* S0-09 acceptance criterion */

static EventQueue g_q;

static int test_fifo_and_wraparound(void) {
    int failures = 0;
    Event ev;
    char want[32];

    CHECK(failures, evq_init(&g_q));
    CHECK(failures, !evq_pop(&g_q, &ev));  /* empty queue */

    for (int i = 0; i < EVQ_CAPACITY * 3; i++) {
        snprintf(want, sizeof want, "LINE|%d", i);
        CHECK(failures, evq_push_line(&g_q, want) == EVQ_OK);
        CHECK(failures, evq_pop(&g_q, &ev));
        CHECK(failures, ev.type == EV_LINE);
        CHECK(failures, strcmp(ev.line, want) == 0);
    }

    int next_in = 0;
    int next_out = 0;
    for (int round = 0; round < EVQ_CAPACITY; round++) {
        for (int k = 0; k < 5; k++) {
            snprintf(want, sizeof want, "N|%d", next_in++);
            CHECK(failures, evq_push_line(&g_q, want) == EVQ_OK);
        }
        for (int k = 0; k < 5; k++) {
            snprintf(want, sizeof want, "N|%d", next_out++);
            CHECK(failures, evq_pop(&g_q, &ev) && strcmp(ev.line, want) == 0);
        }
    }

    CHECK(failures, !evq_pop(&g_q, &ev));
    evq_destroy(&g_q);
    return failures;
}

static int test_full_queue_rejects_new_lines(void) {
    int failures = 0;
    Event ev;

    CHECK(failures, evq_init(&g_q));
    for (int i = 0; i < EVQ_CAPACITY; i++) {
        CHECK(failures, evq_push_line(&g_q, "X") == EVQ_OK);
    }
    CHECK(failures, evq_push_line(&g_q, "X") == EVQ_FULL);  /* not silently dropped */

    CHECK(failures, evq_pop(&g_q, &ev));                    /* frees one slot */
    CHECK(failures, evq_push_line(&g_q, "X") == EVQ_OK);
    evq_destroy(&g_q);
    return failures;
}

static int test_line_length_limit(void) {
    int failures = 0;
    Event ev;
    char longest[EVQ_LINE_MAX];
    char too_long[EVQ_LINE_MAX + 1];

    memset(longest, 'a', sizeof longest - 1);
    longest[sizeof longest - 1] = '\0';          /* EVQ_LINE_MAX - 1 chars: fits */
    memset(too_long, 'a', sizeof too_long - 1);
    too_long[sizeof too_long - 1] = '\0';        /* EVQ_LINE_MAX chars: no room for the NUL */

    CHECK(failures, evq_init(&g_q));
    CHECK(failures, evq_push_line(&g_q, too_long) == EVQ_TOO_LONG);
    CHECK(failures, evq_push_line(&g_q, "") == EVQ_OK);  /* an empty line is still a line */
    CHECK(failures, evq_push_line(&g_q, longest) == EVQ_OK);

    CHECK(failures, evq_pop(&g_q, &ev) && ev.line[0] == '\0');
    CHECK(failures, evq_pop(&g_q, &ev) && strcmp(ev.line, longest) == 0);
    CHECK(failures, !evq_pop(&g_q, &ev));  /* the too-long line never got in */
    evq_destroy(&g_q);
    return failures;
}

static int test_disconnect_comes_last_and_once(void) {
    int failures = 0;
    Event ev;

    CHECK(failures, evq_init(&g_q));
    CHECK(failures, evq_push_line(&g_q, "A") == EVQ_OK);
    CHECK(failures, evq_push_line(&g_q, "B") == EVQ_OK);
    CHECK(failures, evq_push_disconnect(&g_q));

    CHECK(failures, evq_pop(&g_q, &ev) && ev.type == EV_LINE && strcmp(ev.line, "A") == 0);
    CHECK(failures, evq_pop(&g_q, &ev) && ev.type == EV_LINE && strcmp(ev.line, "B") == 0);
    CHECK(failures, evq_pop(&g_q, &ev) && ev.type == EV_DISCONNECTED);
    CHECK(failures, !evq_pop(&g_q, &ev));  /* delivered once, so a `while (pop)` loop ends */
    evq_destroy(&g_q);
    return failures;
}

static int test_disconnect_survives_a_full_queue(void) {
    int failures = 0;
    Event ev;

    CHECK(failures, evq_init(&g_q));
    for (int i = 0; i < EVQ_CAPACITY; i++) {
        CHECK(failures, evq_push_line(&g_q, "X") == EVQ_OK);
    }
    CHECK(failures, evq_push_disconnect(&g_q));  /* no free slot, still must not be lost */

    for (int i = 0; i < EVQ_CAPACITY; i++) {
        CHECK(failures, evq_pop(&g_q, &ev) && ev.type == EV_LINE);
    }
    CHECK(failures, evq_pop(&g_q, &ev) && ev.type == EV_DISCONNECTED);
    evq_destroy(&g_q);
    return failures;
}

static void *producer_thread(void *arg) {
    int *failures = arg;
    char line[32];

    for (int i = 0; i < MSG_COUNT; i++) {
        snprintf(line, sizeof line, "MSG|%d", i);
        EvqStatus st;
        while ((st = evq_push_line(&g_q, line)) == EVQ_FULL) {
            sched_yield();
        }
        if (st != EVQ_OK) {
            FAIL(*failures, "producer: push of message %d failed (status %d)", i, (int)st);
            break;
        }
    }
    CHECK(*failures, evq_push_disconnect(&g_q));
    return NULL;
}

static int test_producer_consumer_in_order(void) {
    int failures = 0;
    int producer_failures = 0;
    int expected = 0;
    bool in_order = true;
    bool saw_disconnect = false;
    pthread_t producer;
    Event ev;
    char want[32];

    CHECK(failures, evq_init(&g_q));
    if (pthread_create(&producer, NULL, producer_thread, &producer_failures) != 0) {
        FAIL(failures, "pthread_create failed");
        evq_destroy(&g_q);
        return failures;
    }

    while (!saw_disconnect) {
        if (!evq_pop(&g_q, &ev)) {
            sched_yield();
            continue;
        }
        if (ev.type == EV_DISCONNECTED) {
            saw_disconnect = true;
            continue;
        }
        snprintf(want, sizeof want, "MSG|%d", expected);
        if (in_order && strcmp(ev.line, want) != 0) {
            in_order = false;
            FAIL(failures, "out of order: expected '%s', got '%s'", want, ev.line);
        }
        expected++;
    }

    if (pthread_join(producer, NULL) != 0) {
        FAIL(failures, "pthread_join failed");
    }
    failures += producer_failures;

    CHECK(failures, expected == MSG_COUNT);   /* none lost, none duplicated */
    CHECK(failures, !evq_pop(&g_q, &ev));
    evq_destroy(&g_q);
    return failures;
}

int test_event_queue(void) {
    int failures = 0;

    failures += test_fifo_and_wraparound();
    failures += test_full_queue_rejects_new_lines();
    failures += test_line_length_limit();
    failures += test_disconnect_comes_last_and_once();
    failures += test_disconnect_survives_a_full_queue();
    failures += test_producer_consumer_in_order();

    printf("event_queue: %s\n", failures == 0 ? "ok" : "FAILED");
    return failures;
}
