#include "check.h"
#include "protocol.h"

#include <stdlib.h>
#include <string.h>

#define MAX_COLLECTED 8

typedef struct {
    int             n;
    ProtoLineStatus status[MAX_COLLECTED];
    char            line[MAX_COLLECTED][PROTO_LINE_MAX];
} Collected;

static void collect(void *ctx, ProtoLineStatus status, char *line) {
    Collected *c = ctx;

    if (c->n < MAX_COLLECTED) {
        c->status[c->n] = status;
        snprintf(c->line[c->n], sizeof c->line[c->n], "%s", line);
    }
    c->n++;
}

static void feed(LineReader *r, Collected *c, const char *s) {
    proto_reader_feed(r, s, strlen(s), collect, c);
}

static int test_framer(void) {
    int f = 0;
    LineReader r;
    Collected c;
    char *big;
    size_t i;

    /* One whole line. */
    proto_reader_init(&r);
    memset(&c, 0, sizeof c);
    feed(&r, &c, "PING\n");
    CHECK(f, c.n == 1 && c.status[0] == PROTO_LINE_OK && strcmp(c.line[0], "PING") == 0);

    /* A line split across two reads: nothing comes out until the newline. */
    proto_reader_init(&r);
    memset(&c, 0, sizeof c);
    feed(&r, &c, "JOIN|4829");
    CHECK(f, c.n == 0);
    feed(&r, &c, "13|Ana\n");
    CHECK(f, c.n == 1 && strcmp(c.line[0], "JOIN|482913|Ana") == 0);

    /* Two messages in one read, plus the start of a third. */
    proto_reader_init(&r);
    memset(&c, 0, sizeof c);
    feed(&r, &c, "PING\nSTART\nANSW");
    CHECK(f, c.n == 2 && strcmp(c.line[0], "PING") == 0 && strcmp(c.line[1], "START") == 0);
    feed(&r, &c, "ER|0|2\n");
    CHECK(f, c.n == 3 && strcmp(c.line[2], "ANSWER|0|2") == 0);

    /* One byte at a time gives the same lines. */
    proto_reader_init(&r);
    memset(&c, 0, sizeof c);
    {
        const char *stream = "HOST|networking.csv\nNEXT\n";

        for (i = 0; stream[i] != '\0'; i++) {
            proto_reader_feed(&r, &stream[i], 1, collect, &c);
        }
    }
    CHECK(f, c.n == 2 && strcmp(c.line[0], "HOST|networking.csv") == 0 && strcmp(c.line[1], "NEXT") == 0);

    /* CRLF is accepted; an empty line is delivered as an empty string. */
    proto_reader_init(&r);
    memset(&c, 0, sizeof c);
    feed(&r, &c, "PING\r\n\nBYE\r\n");
    CHECK(f, c.n == 3 && strcmp(c.line[0], "PING") == 0 && c.line[1][0] == '\0' && strcmp(c.line[2], "BYE") == 0);

    /* The limit is 1024 bytes including the newline: 1023 bytes is fine, 1024 is not. */
    big = malloc(PROTO_LINE_MAX + 8);
    if (big == NULL) {
        FAIL(f, "malloc failed");
        return f;
    }
    memset(big, 'x', PROTO_LINE_MAX + 8);
    proto_reader_init(&r);
    memset(&c, 0, sizeof c);
    proto_reader_feed(&r, big, PROTO_LINE_MAX - 1, collect, &c);
    feed(&r, &c, "\n");
    CHECK(f, c.n == 1 && c.status[0] == PROTO_LINE_OK && strlen(c.line[0]) == PROTO_LINE_MAX - 1);
    memset(&c, 0, sizeof c);
    proto_reader_feed(&r, big, PROTO_LINE_MAX, collect, &c);
    feed(&r, &c, "\n");
    CHECK(f, c.n == 1 && c.status[0] == PROTO_LINE_BAD && c.line[0][0] == '\0');

    /* An endless line is reported once, in pieces too, and the next line still works. */
    memset(&c, 0, sizeof c);
    for (i = 0; i < 5; i++) {
        proto_reader_feed(&r, big, PROTO_LINE_MAX, collect, &c);
    }
    CHECK(f, c.n == 0);
    feed(&r, &c, "\nPING\n");
    CHECK(f, c.n == 2 && c.status[0] == PROTO_LINE_BAD && c.status[1] == PROTO_LINE_OK
             && strcmp(c.line[1], "PING") == 0);
    free(big);

    /* A NUL byte makes the line bad. */
    proto_reader_init(&r);
    memset(&c, 0, sizeof c);
    proto_reader_feed(&r, "PI\0NG\nSTART\n", 12, collect, &c);
    CHECK(f, c.n == 2 && c.status[0] == PROTO_LINE_BAD && c.status[1] == PROTO_LINE_OK);

    return f;
}

static int test_split(void) {
    int f = 0;
    char *fields[PROTO_MAX_FIELDS];
    char a[] = "a|b|c";
    char b[] = "a||b";
    char c[] = "";
    char d[] = "a|";
    char e[] = "|";
    char nine[] = "1|2|3|4|5|6|7|8|9";
    char ten[] = "1|2|3|4|5|6|7|8|9|10";

    CHECK(f, proto_split(a, fields) == 3 && strcmp(fields[0], "a") == 0 && strcmp(fields[2], "c") == 0);
    CHECK(f, proto_split(b, fields) == 3 && fields[1][0] == '\0' && strcmp(fields[2], "b") == 0);
    CHECK(f, proto_split(c, fields) == 1 && fields[0][0] == '\0');
    CHECK(f, proto_split(d, fields) == 2 && fields[1][0] == '\0');
    CHECK(f, proto_split(e, fields) == 2 && fields[0][0] == '\0' && fields[1][0] == '\0');
    CHECK(f, proto_split(nine, fields) == 9);
    CHECK(f, proto_split(ten, fields) == -1);
    return f;
}

/* Every example line in PROTOCOL.md §5, plus the four commands it does not show. */
static const char *const SESSION[] = {
    "HOST|networking.csv",
    "ROOM|482913|CMSC 137 Networking Trivia|12",
    "JOIN|482913|Ana",
    "WELCOME|1|Ana|482913",
    "LOBBY|1|Ana",
    "ERR|NAME_TAKEN|Name already taken in this room",
    "LOBBY|2|Ana,Ben",
    "START",
    "QUESTION|0|12|20000|Which layer of the OSI model does TCP operate at?|Network|Transport|Session|Data Link",
    "ANSWER|0|2",
    "LOCKED|0|2",
    "REVEAL|0|2",
    "RESULT|0|2|1|950|950|1",
    "RESULT|0|1|0|0|0|0",
    "RANK|1|2|-|0|Ben|950",
    "RANK|2|2|Ana|950|-|0",
    "LEADERBOARD|2|Ana:950,Ben:0",
    "NEXT",
    "GAMEOVER|2|Ana:9400,Ben:7150",
    "PING",
    "PONG",
    "BYE",
    "ROOM_CLOSED|Host left the room",
    "LOBBY|0|",
    "LEADERBOARD|0|",
    "ERR|BAD_MSG|",
};

static int test_roundtrip(void) {
    int f = 0;
    size_t i;

    for (i = 0; i < sizeof SESSION / sizeof SESSION[0]; i++) {
        char line[PROTO_LINE_MAX];
        char out[PROTO_LINE_MAX];
        char expect[PROTO_LINE_MAX];
        ProtoMsg m;
        int n;

        snprintf(line, sizeof line, "%s", SESSION[i]);
        snprintf(expect, sizeof expect, "%s\n", SESSION[i]);
        if (!proto_parse(line, &m)) {
            FAIL(f, "parse failed: %s", SESSION[i]);
            continue;
        }
        n = proto_build(out, sizeof out, &m);
        if (n != (int)strlen(expect) || strcmp(out, expect) != 0) {
            FAIL(f, "round trip changed: %s", SESSION[i]);
        }
    }
    return f;
}

static int test_parse_values(void) {
    int f = 0;
    char line[PROTO_LINE_MAX];
    ProtoMsg m;

    snprintf(line, sizeof line, "QUESTION|3|12|15000|Is TCP, reliable?|Yes|No|Maybe|Only: sometimes");
    CHECK(f, proto_parse(line, &m) && m.type == PROTO_QUESTION);
    CHECK(f, m.u.question.q == 3 && m.u.question.q_total == 12 && m.u.question.time_ms == 15000);
    CHECK(f, strcmp(m.u.question.text, "Is TCP, reliable?") == 0);
    CHECK(f, strcmp(m.u.question.choice[0], "Yes") == 0 && strcmp(m.u.question.choice[3], "Only: sometimes") == 0);

    snprintf(line, sizeof line, "LOBBY|3|Ana,Ben,Cy");
    CHECK(f, proto_parse(line, &m) && m.type == PROTO_LOBBY && m.u.lobby.n == 3);
    CHECK(f, strcmp(m.u.lobby.names[0], "Ana") == 0 && strcmp(m.u.lobby.names[2], "Cy") == 0);

    snprintf(line, sizeof line, "RESULT|4|0|0|0|1200|0");
    CHECK(f, proto_parse(line, &m) && m.u.result.your_choice == 0 && m.u.result.total == 1200);

    /* "-" is a placeholder only when the gap is 0: a player can be named "-". */
    snprintf(line, sizeof line, "RANK|2|3|-|120|Cy|50");
    CHECK(f, proto_parse(line, &m) && strcmp(m.u.rank.ahead_name, "-") == 0 && m.u.rank.ahead_gap == 120);

    snprintf(line, sizeof line, "LEADERBOARD|3|Ana:2850,Ben:1900,Cy:950");
    CHECK(f, proto_parse(line, &m) && m.type == PROTO_LEADERBOARD && m.u.board.k == 3);
    CHECK(f, strcmp(m.u.board.name[1], "Ben") == 0 && m.u.board.score[1] == 1900);

    /* GAMEOVER lists everyone tied for the podium, so it can be longer than 5. */
    snprintf(line, sizeof line, "GAMEOVER|7|A:9,B:8,C:7,D:7,E:7,F:7,G:7");
    CHECK(f, proto_parse(line, &m) && m.type == PROTO_GAMEOVER && m.u.board.k == 7);
    CHECK(f, strcmp(m.u.board.name[6], "G") == 0 && m.u.board.score[6] == 7);

    /* An empty field is allowed by the parser; the caller judges it. */
    snprintf(line, sizeof line, "JOIN||Ana");
    CHECK(f, proto_parse(line, &m) && m.u.join.pin[0] == '\0' && strcmp(m.u.join.name, "Ana") == 0);
    snprintf(line, sizeof line, "JOIN|482913|");
    CHECK(f, proto_parse(line, &m) && m.u.join.name[0] == '\0');
    return f;
}

static int test_parse_rejects(void) {
    int f = 0;
    size_t i;
    static const char *const BAD[] = {
        "", "FOO", "ping", "Ping", "PING|x", "START|1", "JOIN", "JOIN|482913", "JOIN|482913|Ana|extra",
        "ANSWER|x|1", "ANSWER|0|0", "ANSWER|0|5", "ANSWER|-1|2", "ANSWER|1|2x", "ANSWER| 1|2",
        "ANSWER||2", "ANSWER|1234567890|2",
        "QUESTION|0|12|20000|text|a|b|c", "QUESTION|0|12|0|text|a|b|c|d",
        "REVEAL|0|0", "RESULT|0|2|2|1|1|1", "RESULT|0|5|1|1|1|1", "RANK|0|2|-|0|-|0",
        "LOBBY|3|Ana,Ben", "LOBBY|1|Ana,Ben", "LOBBY|2|Ana,,Ben", "LOBBY|1|", "LOBBY|31|a", "LOBBY|1|a:b",
        "LEADERBOARD|2|Ana:1", "LEADERBOARD|1|Ana:x", "LEADERBOARD|1|:5", "LEADERBOARD|1|Ana",
        "LEADERBOARD|1|Ana:1:2", "LEADERBOARD|6|a:1,b:1,c:1,d:1,e:1,f:1",
        "ERR|BAD_MSG", "ROOM|1|t|0", "1|2|3|4|5|6|7|8|9|10",
        "PING\r",
    };

    for (i = 0; i < sizeof BAD / sizeof BAD[0]; i++) {
        char line[PROTO_LINE_MAX];
        ProtoMsg m;

        snprintf(line, sizeof line, "%s", BAD[i]);
        if (proto_parse(line, &m)) {
            FAIL(f, "accepted a bad line: \"%s\"", BAD[i]);
        }
    }
    return f;
}

static int test_build_rules(void) {
    int f = 0;
    char out[PROTO_LINE_MAX];
    char tiny[17];
    ProtoMsg m;
    int n;

    memset(&m, 0, sizeof m);
    m.type = PROTO_JOIN;
    m.u.join.pin = "482913";
    m.u.join.name = "Ana";
    n = proto_build(out, sizeof out, &m);
    CHECK(f, n == 16 && strcmp(out, "JOIN|482913|Ana\n") == 0);

    /* Exactly fits: n + 1 bytes (the NUL). One byte less fails. */
    CHECK(f, proto_build(tiny, 17, &m) == 16);
    CHECK(f, proto_build(tiny, 16, &m) == -1);
    CHECK(f, proto_build(tiny, 0, &m) == -1);

    /* No escaping exists, so delimiters in a field are refused. */
    m.u.join.name = "a|b";
    CHECK(f, proto_build(out, sizeof out, &m) == -1);
    m.u.join.name = "line\nbreak";
    CHECK(f, proto_build(out, sizeof out, &m) == -1);
    m.u.join.name = "cr\r";
    CHECK(f, proto_build(out, sizeof out, &m) == -1);
    m.u.join.name = NULL;
    CHECK(f, proto_build(out, sizeof out, &m) == -1);

    /* List items also refuse ',' and ':' and empty names. */
    memset(&m, 0, sizeof m);
    m.type = PROTO_LOBBY;
    m.u.lobby.n = 2;
    m.u.lobby.names[0] = "Ana";
    m.u.lobby.names[1] = "B,en";
    CHECK(f, proto_build(out, sizeof out, &m) == -1);
    m.u.lobby.names[1] = "B:en";
    CHECK(f, proto_build(out, sizeof out, &m) == -1);
    m.u.lobby.names[1] = "";
    CHECK(f, proto_build(out, sizeof out, &m) == -1);
    m.u.lobby.names[1] = "Ben";
    CHECK(f, proto_build(out, sizeof out, &m) > 0 && strcmp(out, "LOBBY|2|Ana,Ben\n") == 0);
    m.u.lobby.n = PROTO_MAX_PLAYERS + 1;
    CHECK(f, proto_build(out, sizeof out, &m) == -1);

    /* Negative numbers and a too-long board are refused. */
    memset(&m, 0, sizeof m);
    m.type = PROTO_REVEAL;
    m.u.reveal.q = -1;
    m.u.reveal.correct = 2;
    CHECK(f, proto_build(out, sizeof out, &m) == -1);
    memset(&m, 0, sizeof m);
    m.type = PROTO_GAMEOVER;
    m.u.board.k = PROTO_MAX_PLAYERS + 1;
    CHECK(f, proto_build(out, sizeof out, &m) == -1);

    m.u.board.k = PROTO_MAX_PLAYERS;
    for (int i = 0; i < PROTO_MAX_PLAYERS; i++) {
        m.u.board.name[i] = "Ana";
        m.u.board.score[i] = 500;
    }
    CHECK(f, proto_build(out, sizeof out, &m) > 0);
    m.type = PROTO_LEADERBOARD;
    m.u.board.k = PROTO_MAX_ENTRIES + 1;
    CHECK(f, proto_build(out, sizeof out, &m) == -1);

    /* A bad type value is refused. */
    m.type = (ProtoType)99;
    CHECK(f, proto_build(out, sizeof out, &m) == -1);
    return f;
}

static int test_validators(void) {
    int f = 0;

    CHECK(f, proto_name_valid("Ana"));
    CHECK(f, proto_name_valid("a b"));
    CHECK(f, proto_name_valid("A-1_x"));
    CHECK(f, proto_name_valid("-"));
    CHECK(f, proto_name_valid("1234567890123456"));
    CHECK(f, !proto_name_valid(""));
    CHECK(f, !proto_name_valid("12345678901234567"));
    CHECK(f, !proto_name_valid(" Ana"));
    CHECK(f, !proto_name_valid("Ana "));
    CHECK(f, !proto_name_valid("a|b"));
    CHECK(f, !proto_name_valid("a,b"));
    CHECK(f, !proto_name_valid("a:b"));
    CHECK(f, !proto_name_valid("Jos\xc3\xa9"));

    CHECK(f, proto_pin_valid("482913"));
    CHECK(f, proto_pin_valid("000000"));
    CHECK(f, !proto_pin_valid(""));
    CHECK(f, !proto_pin_valid("12345"));
    CHECK(f, !proto_pin_valid("1234567"));
    CHECK(f, !proto_pin_valid("12345a"));
    CHECK(f, !proto_pin_valid("-12345"));
    return f;
}

int test_protocol(void) {
    return test_framer() + test_split() + test_roundtrip() + test_parse_values()
         + test_parse_rejects() + test_build_rules() + test_validators();
}
