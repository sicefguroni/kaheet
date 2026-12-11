#ifndef KAHEET_EVENT_QUEUE_H
#define KAHEET_EVENT_QUEUE_H

/* Thread-safe ring buffer: the net thread pushes lines, the main thread pops them. */

#include <pthread.h>
#include <stdbool.h>

#define EVQ_CAPACITY 256
#define EVQ_LINE_MAX 1024  /* max protocol line length, including the terminator */

typedef enum {
    EV_LINE,
    EV_DISCONNECTED
} EventType;

typedef struct {
    EventType type;
    char      line[EVQ_LINE_MAX];
} Event;

/* About 256 KB: keep it static or on the heap. */
typedef struct {
    char            lines[EVQ_CAPACITY][EVQ_LINE_MAX];
    int             head;
    int             tail;
    int             count;
    bool            disconnect_pending;
    pthread_mutex_t lock;
} EventQueue;

typedef enum {
    EVQ_OK,
    EVQ_FULL,
    EVQ_TOO_LONG,
    EVQ_ERROR
} EvqStatus;

bool evq_init(EventQueue *q);
void evq_destroy(EventQueue *q);

/* Net thread: queue one line (no trailing '\n'). A non-OK result means it was NOT queued. */
EvqStatus evq_push_line(EventQueue *q, const char *line);

/* Net thread: the connection is gone. Uses a flag, so a full queue can't lose it. */
bool evq_push_disconnect(EventQueue *q);

/* Main thread: take the oldest event without blocking. EV_DISCONNECTED comes once, after all lines. */
bool evq_pop(EventQueue *q, Event *out);

#endif
