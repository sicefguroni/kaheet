#ifndef KAHEET_PROTOCOL_H
#define KAHEET_PROTOCOL_H

#include <stdbool.h>
#include <stddef.h>

/* Wire protocol v1: docs/PROTOCOL.md. */

#define PROTO_LINE_MAX    1024   /* longest line, including the '\n' */
#define PROTO_MAX_FIELDS     9   /* QUESTION: command + 8 fields */
#define PROTO_MAX_PLAYERS   30
#define PROTO_MAX_ENTRIES    5

/* ---- Framer: bytes from recv() -> complete lines ---- */

typedef enum {
    PROTO_LINE_OK,
    PROTO_LINE_BAD      /* longer than the limit, or it contains a NUL byte */
} ProtoLineStatus;

/* line has no '\n' or trailing '\r' and may be edited; it is only valid during the call.
 * For PROTO_LINE_BAD it is an empty string. */
typedef void (*ProtoLineFn)(void *ctx, ProtoLineStatus status, char *line);

typedef struct LineReader {
    char   buf[PROTO_LINE_MAX];
    size_t len;
    bool   bad;
} LineReader;

void proto_reader_init(LineReader *r);

/* Any slicing of the stream works: half a line, or many lines in one call. */
void proto_reader_feed(LineReader *r, const void *data, size_t len, ProtoLineFn fn, void *ctx);

/* ---- Messages ---- */

typedef enum {
    PROTO_HOST, PROTO_JOIN, PROTO_START, PROTO_ANSWER, PROTO_NEXT, PROTO_PING, PROTO_BYE,
    PROTO_ROOM, PROTO_WELCOME, PROTO_LOBBY, PROTO_QUESTION, PROTO_LOCKED, PROTO_REVEAL,
    PROTO_RESULT, PROTO_RANK, PROTO_LEADERBOARD, PROTO_GAMEOVER, PROTO_ROOM_CLOSED,
    PROTO_PONG, PROTO_ERR
} ProtoType;

/* String fields point into the line that was parsed (or that the caller fills in for
 * proto_build), so copy them before the line buffer is reused. */
typedef struct ProtoMsg {
    ProtoType type;
    union {
        struct { const char *bank; } host;
        struct { const char *pin, *name; } join;
        struct { int q, choice; } answer;                    /* choice 1-4 */
        struct { const char *pin, *bank_title; int q_total; } room;
        struct { int player_id; const char *name, *pin; } welcome;
        struct { int n; const char *names[PROTO_MAX_PLAYERS]; } lobby;
        struct { int q, q_total, time_ms; const char *text, *choice[4]; } question;
        struct { int q, choice; } locked;                    /* choice 1-4 */
        struct { int q, correct; } reveal;                   /* correct 1-4 */
        struct { int q, your_choice, is_correct, points, total, streak; } result;  /* your_choice 0 = none */
        /* "No one ahead/behind" means the gap is 0 ("-" is also a legal player name). */
        struct { int rank, n; const char *ahead_name; int ahead_gap;
                 const char *behind_name; int behind_gap; } rank;
        struct { int k; const char *name[PROTO_MAX_PLAYERS]; int score[PROTO_MAX_PLAYERS]; } board; /* LEADERBOARD (k <= 5), GAMEOVER (k <= 30: ties) */
        struct { const char *reason; } room_closed;
        struct { const char *code, *message; } err;
    } u;
} ProtoMsg;

/* Splits a line at every '|' in place. Empty fields are kept ("a||b" is 3 fields, "" is 1).
 * Returns the field count, or -1 if there are more than PROTO_MAX_FIELDS. */
int proto_split(char *line, char *fields[PROTO_MAX_FIELDS]);

/* Splits the line in place and fills out. Returns false for anything that PROTOCOL.md calls
 * BAD_MSG: unknown command, wrong field count, a bad or out-of-range number, a malformed list.
 * It does not judge names or PINs: use proto_name_valid() and proto_pin_valid(). */
bool proto_parse(char *line, ProtoMsg *out);

/* Writes the line with its '\n' and a terminating NUL. Returns the length (without the NUL),
 * or -1 if it does not fit or a string holds '|', '\r' or '\n' (list items also reject ',' and ':'). */
int proto_build(char *out, size_t cap, const ProtoMsg *msg);

bool proto_name_valid(const char *name);   /* 1-16 chars of [A-Za-z0-9 _-], no edge spaces */
bool proto_pin_valid(const char *pin);     /* exactly 6 digits */

#endif
