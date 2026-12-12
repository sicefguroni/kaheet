#include "protocol.h"

#include <stdio.h>
#include <string.h>

#define NUM_MAX 999999999   /* nine digits always fit in an int */

static const struct {
    const char *name;
    ProtoType   type;
    int         nfields;    /* fields after the command */
} COMMANDS[] = {
    { "HOST", PROTO_HOST, 1 },           { "JOIN", PROTO_JOIN, 2 },
    { "START", PROTO_START, 0 },         { "ANSWER", PROTO_ANSWER, 2 },
    { "NEXT", PROTO_NEXT, 0 },           { "PING", PROTO_PING, 0 },
    { "BYE", PROTO_BYE, 0 },             { "ROOM", PROTO_ROOM, 3 },
    { "WELCOME", PROTO_WELCOME, 3 },     { "LOBBY", PROTO_LOBBY, 2 },
    { "QUESTION", PROTO_QUESTION, 8 },   { "LOCKED", PROTO_LOCKED, 2 },
    { "REVEAL", PROTO_REVEAL, 2 },       { "RESULT", PROTO_RESULT, 6 },
    { "RANK", PROTO_RANK, 6 },           { "LEADERBOARD", PROTO_LEADERBOARD, 2 },
    { "GAMEOVER", PROTO_GAMEOVER, 2 },   { "ROOM_CLOSED", PROTO_ROOM_CLOSED, 1 },
    { "PONG", PROTO_PONG, 0 },           { "ERR", PROTO_ERR, 2 },
};
#define COMMAND_COUNT (sizeof COMMANDS / sizeof COMMANDS[0])

/* ---- Framer ---- */

void proto_reader_init(LineReader *r) {
    r->len = 0;
    r->bad = false;
}

void proto_reader_feed(LineReader *r, const void *data, size_t len, ProtoLineFn fn, void *ctx) {
    const unsigned char *p = data;
    size_t i;

    for (i = 0; i < len; i++) {
        unsigned char c = p[i];

        if (c == '\n') {
            if (r->bad) {
                r->buf[0] = '\0';
                fn(ctx, PROTO_LINE_BAD, r->buf);
            } else {
                if (r->len > 0 && r->buf[r->len - 1] == '\r') {
                    r->len--;
                }
                r->buf[r->len] = '\0';
                fn(ctx, PROTO_LINE_OK, r->buf);
            }
            r->len = 0;
            r->bad = false;
        } else if (c == '\0' || r->len >= PROTO_LINE_MAX - 1) {
            r->bad = true;
        } else if (!r->bad) {
            r->buf[r->len++] = (char)c;
        }
    }
}

/* ---- Splitting and parsing ---- */

int proto_split(char *line, char *fields[PROTO_MAX_FIELDS]) {
    int n = 0;
    char *p;

    fields[n++] = line;
    for (p = line; *p != '\0'; p++) {
        if (*p == '|') {
            if (n == PROTO_MAX_FIELDS) {
                return -1;
            }
            *p = '\0';
            fields[n++] = p + 1;
        }
    }
    return n;
}

static bool parse_int(const char *s, int lo, int hi, int *out) {
    long v = 0;
    size_t n;

    for (n = 0; s[n] != '\0'; n++) {
        if (s[n] < '0' || s[n] > '9' || n >= 9) {
            return false;
        }
        v = v * 10 + (s[n] - '0');
    }
    if (n == 0 || v < lo || v > hi) {
        return false;
    }
    *out = (int)v;
    return true;
}

/* Splits "a,b,c" in place. An empty string is an empty list. Returns -1 on an empty item or too many. */
static int split_list(char *s, char *items[], int max) {
    int n = 0;
    int i;
    char *p;

    if (*s == '\0') {
        return 0;
    }
    items[n++] = s;
    for (p = s; *p != '\0'; p++) {
        if (*p == ',') {
            if (n == max) {
                return -1;
            }
            *p = '\0';
            items[n++] = p + 1;
        }
    }
    for (i = 0; i < n; i++) {
        if (items[i][0] == '\0') {
            return -1;
        }
    }
    return n;
}

static bool parse_board(char *list, int k, ProtoMsg *out) {
    char *items[PROTO_MAX_PLAYERS];
    int i;

    if (split_list(list, items, PROTO_MAX_PLAYERS) != k) {
        return false;
    }
    for (i = 0; i < k; i++) {
        char *colon = strchr(items[i], ':');

        if (colon == NULL || colon == items[i]) {
            return false;
        }
        *colon = '\0';
        out->u.board.name[i] = items[i];
        if (!parse_int(colon + 1, 0, NUM_MAX, &out->u.board.score[i])) {
            return false;
        }
    }
    out->u.board.k = k;
    return true;
}

static bool parse_lobby(char *f[], ProtoMsg *out) {
    char *items[PROTO_MAX_PLAYERS];
    int i;

    if (!parse_int(f[1], 0, PROTO_MAX_PLAYERS, &out->u.lobby.n)
        || split_list(f[2], items, PROTO_MAX_PLAYERS) != out->u.lobby.n) {
        return false;
    }
    for (i = 0; i < out->u.lobby.n; i++) {
        if (strchr(items[i], ':') != NULL) {
            return false;
        }
        out->u.lobby.names[i] = items[i];
    }
    return true;
}

static bool parse_question(char *f[], ProtoMsg *out) {
    int i;

    out->u.question.text = f[4];
    for (i = 0; i < 4; i++) {
        out->u.question.choice[i] = f[5 + i];
    }
    return parse_int(f[1], 0, NUM_MAX, &out->u.question.q)
        && parse_int(f[2], 1, NUM_MAX, &out->u.question.q_total)
        && parse_int(f[3], 1, NUM_MAX, &out->u.question.time_ms);
}

static bool parse_result(char *f[], ProtoMsg *out) {
    return parse_int(f[1], 0, NUM_MAX, &out->u.result.q)
        && parse_int(f[2], 0, 4, &out->u.result.your_choice)
        && parse_int(f[3], 0, 1, &out->u.result.is_correct)
        && parse_int(f[4], 0, NUM_MAX, &out->u.result.points)
        && parse_int(f[5], 0, NUM_MAX, &out->u.result.total)
        && parse_int(f[6], 0, NUM_MAX, &out->u.result.streak);
}

static bool parse_rank(char *f[], ProtoMsg *out) {
    out->u.rank.ahead_name = f[3];
    out->u.rank.behind_name = f[5];
    return parse_int(f[1], 1, NUM_MAX, &out->u.rank.rank)
        && parse_int(f[2], 1, NUM_MAX, &out->u.rank.n)
        && parse_int(f[4], 0, NUM_MAX, &out->u.rank.ahead_gap)
        && parse_int(f[6], 0, NUM_MAX, &out->u.rank.behind_gap);
}

static bool parse_fields(char *f[], ProtoMsg *out) {
    int k;

    switch (out->type) {
    case PROTO_HOST:
        out->u.host.bank = f[1];
        return true;
    case PROTO_JOIN:
        out->u.join.pin = f[1];
        out->u.join.name = f[2];
        return true;
    case PROTO_ANSWER:
        return parse_int(f[1], 0, NUM_MAX, &out->u.answer.q)
            && parse_int(f[2], 1, 4, &out->u.answer.choice);
    case PROTO_ROOM:
        out->u.room.pin = f[1];
        out->u.room.bank_title = f[2];
        return parse_int(f[3], 1, NUM_MAX, &out->u.room.q_total);
    case PROTO_WELCOME:
        out->u.welcome.name = f[2];
        out->u.welcome.pin = f[3];
        return parse_int(f[1], 0, NUM_MAX, &out->u.welcome.player_id);
    case PROTO_LOBBY:
        return parse_lobby(f, out);
    case PROTO_QUESTION:
        return parse_question(f, out);
    case PROTO_LOCKED:
        return parse_int(f[1], 0, NUM_MAX, &out->u.locked.q)
            && parse_int(f[2], 1, 4, &out->u.locked.choice);
    case PROTO_REVEAL:
        return parse_int(f[1], 0, NUM_MAX, &out->u.reveal.q)
            && parse_int(f[2], 1, 4, &out->u.reveal.correct);
    case PROTO_RESULT:
        return parse_result(f, out);
    case PROTO_RANK:
        return parse_rank(f, out);
    case PROTO_LEADERBOARD:
        return parse_int(f[1], 0, PROTO_MAX_ENTRIES, &k) && parse_board(f[2], k, out);
    case PROTO_GAMEOVER:
        return parse_int(f[1], 0, PROTO_MAX_PLAYERS, &k) && parse_board(f[2], k, out);
    case PROTO_ROOM_CLOSED:
        out->u.room_closed.reason = f[1];
        return true;
    case PROTO_ERR:
        out->u.err.code = f[1];
        out->u.err.message = f[2];
        return true;
    case PROTO_START:
    case PROTO_NEXT:
    case PROTO_PING:
    case PROTO_BYE:
    case PROTO_PONG:
        return true;
    }
    return false;
}

bool proto_parse(char *line, ProtoMsg *out) {
    char *f[PROTO_MAX_FIELDS];
    int n;
    size_t c;

    if (strchr(line, '\r') != NULL) {
        return false;
    }
    n = proto_split(line, f);
    if (n < 0) {
        return false;
    }
    for (c = 0; c < COMMAND_COUNT && strcmp(f[0], COMMANDS[c].name) != 0; c++) {
    }
    if (c == COMMAND_COUNT || n - 1 != COMMANDS[c].nfields) {
        return false;
    }

    memset(out, 0, sizeof *out);
    out->type = COMMANDS[c].type;
    return parse_fields(f, out);
}

/* ---- Building ---- */

typedef struct {
    char  *buf;
    size_t cap;
    size_t len;
    bool   ok;
} Out;

static void put_raw(Out *o, const char *s) {
    size_t n = strlen(s);

    if (!o->ok || o->len + n >= o->cap) {
        o->ok = false;
        return;
    }
    memcpy(o->buf + o->len, s, n + 1);
    o->len += n;
}

/* No escaping exists on the wire, so a string holding a delimiter can't be sent. */
static void put_str(Out *o, const char *s, const char *forbidden) {
    if (s == NULL || strpbrk(s, forbidden) != NULL) {
        o->ok = false;
        return;
    }
    put_raw(o, s);
}

static void put_int(Out *o, int v) {
    char tmp[16];

    if (v < 0) {
        o->ok = false;
        return;
    }
    snprintf(tmp, sizeof tmp, "%d", v);
    put_raw(o, tmp);
}

static void field_str(Out *o, const char *s) {
    put_raw(o, "|");
    put_str(o, s, "|\r\n");
}

static void field_int(Out *o, int v) {
    put_raw(o, "|");
    put_int(o, v);
}

static void put_item(Out *o, const char *s) {
    if (s == NULL || s[0] == '\0') {
        o->ok = false;
        return;
    }
    put_str(o, s, "|\r\n,:");
}

static void put_lobby(Out *o, const ProtoMsg *m) {
    int i;

    field_int(o, m->u.lobby.n);
    put_raw(o, "|");
    if (m->u.lobby.n > PROTO_MAX_PLAYERS) {
        o->ok = false;
    }
    for (i = 0; o->ok && i < m->u.lobby.n; i++) {
        if (i > 0) {
            put_raw(o, ",");
        }
        put_item(o, m->u.lobby.names[i]);
    }
}

static void put_board(Out *o, const ProtoMsg *m) {
    int i;

    field_int(o, m->u.board.k);
    put_raw(o, "|");
    if (m->u.board.k > (m->type == PROTO_GAMEOVER ? PROTO_MAX_PLAYERS : PROTO_MAX_ENTRIES)) {
        o->ok = false;
    }
    for (i = 0; o->ok && i < m->u.board.k; i++) {
        if (i > 0) {
            put_raw(o, ",");
        }
        put_item(o, m->u.board.name[i]);
        put_raw(o, ":");
        put_int(o, m->u.board.score[i]);
    }
}

static void put_question(Out *o, const ProtoMsg *m) {
    int i;

    field_int(o, m->u.question.q);
    field_int(o, m->u.question.q_total);
    field_int(o, m->u.question.time_ms);
    field_str(o, m->u.question.text);
    for (i = 0; i < 4; i++) {
        field_str(o, m->u.question.choice[i]);
    }
}

static void put_result(Out *o, const ProtoMsg *m) {
    field_int(o, m->u.result.q);
    field_int(o, m->u.result.your_choice);
    field_int(o, m->u.result.is_correct);
    field_int(o, m->u.result.points);
    field_int(o, m->u.result.total);
    field_int(o, m->u.result.streak);
}

static void put_rank(Out *o, const ProtoMsg *m) {
    field_int(o, m->u.rank.rank);
    field_int(o, m->u.rank.n);
    field_str(o, m->u.rank.ahead_name);
    field_int(o, m->u.rank.ahead_gap);
    field_str(o, m->u.rank.behind_name);
    field_int(o, m->u.rank.behind_gap);
}

static void put_fields(Out *o, const ProtoMsg *m) {
    switch (m->type) {
    case PROTO_HOST:
        field_str(o, m->u.host.bank);
        break;
    case PROTO_JOIN:
        field_str(o, m->u.join.pin);
        field_str(o, m->u.join.name);
        break;
    case PROTO_ANSWER:
        field_int(o, m->u.answer.q);
        field_int(o, m->u.answer.choice);
        break;
    case PROTO_ROOM:
        field_str(o, m->u.room.pin);
        field_str(o, m->u.room.bank_title);
        field_int(o, m->u.room.q_total);
        break;
    case PROTO_WELCOME:
        field_int(o, m->u.welcome.player_id);
        field_str(o, m->u.welcome.name);
        field_str(o, m->u.welcome.pin);
        break;
    case PROTO_LOBBY:
        put_lobby(o, m);
        break;
    case PROTO_QUESTION:
        put_question(o, m);
        break;
    case PROTO_LOCKED:
        field_int(o, m->u.locked.q);
        field_int(o, m->u.locked.choice);
        break;
    case PROTO_REVEAL:
        field_int(o, m->u.reveal.q);
        field_int(o, m->u.reveal.correct);
        break;
    case PROTO_RESULT:
        put_result(o, m);
        break;
    case PROTO_RANK:
        put_rank(o, m);
        break;
    case PROTO_LEADERBOARD:
    case PROTO_GAMEOVER:
        put_board(o, m);
        break;
    case PROTO_ROOM_CLOSED:
        field_str(o, m->u.room_closed.reason);
        break;
    case PROTO_ERR:
        field_str(o, m->u.err.code);
        field_str(o, m->u.err.message);
        break;
    case PROTO_START:
    case PROTO_NEXT:
    case PROTO_PING:
    case PROTO_BYE:
    case PROTO_PONG:
        break;
    }
}

int proto_build(char *out, size_t cap, const ProtoMsg *m) {
    Out o = { out, cap, 0, cap > 0 };
    size_t c;

    if (!o.ok) {
        return -1;
    }
    o.buf[0] = '\0';
    for (c = 0; c < COMMAND_COUNT && COMMANDS[c].type != m->type; c++) {
    }
    if (c == COMMAND_COUNT) {
        return -1;
    }
    put_raw(&o, COMMANDS[c].name);
    put_fields(&o, m);
    put_raw(&o, "\n");
    return o.ok ? (int)o.len : -1;
}

/* ---- Rules the parser leaves to the caller ---- */

bool proto_name_valid(const char *name) {
    size_t len = strlen(name);
    size_t i;

    if (len < 1 || len > 16 || name[0] == ' ' || name[len - 1] == ' ') {
        return false;
    }
    for (i = 0; i < len; i++) {
        char c = name[i];
        bool ok = (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9')
               || c == ' ' || c == '_' || c == '-';

        if (!ok) {
            return false;
        }
    }
    return true;
}

bool proto_pin_valid(const char *pin) {
    size_t i;

    if (strlen(pin) != 6) {
        return false;
    }
    for (i = 0; i < 6; i++) {
        if (pin[i] < '0' || pin[i] > '9') {
            return false;
        }
    }
    return true;
}
