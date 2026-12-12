#include <stdio.h>
#include <string.h>

#include "check.h"
#include "event_queue.h"
#include "mock.h"
#include "protocol.h"
#include "state.h"

static EventQueue g_q;

static bool apply(ClientState *s, const char *line, double now) {
    return state_apply_message(s, line, now);
}

static int test_lobby_flow(void) {
    int f = 0;
    ClientState s;

    state_init(&s);
    CHECK(f, s.screen == SCR_TITLE);

    CHECK(f, apply(&s, "WELCOME|1|Ana|482913", 0));
    CHECK(f, s.screen == SCR_LOBBY && !s.is_host);
    CHECK(f, strcmp(s.name, "Ana") == 0 && strcmp(s.pin, "482913") == 0);

    CHECK(f, apply(&s, "LOBBY|3|Ana,Ben,Cy", 0));
    CHECK(f, s.screen == SCR_LOBBY && s.n_players == 3);
    CHECK(f, strcmp(s.players[2], "Cy") == 0);

    state_init(&s);
    CHECK(f, apply(&s, "ROOM|482913|CMSC 137 Networking Trivia|12", 0));
    CHECK(f, s.screen == SCR_LOBBY && s.is_host && s.q_total == 12);
    CHECK(f, strcmp(s.bank_title, "CMSC 137 Networking Trivia") == 0);

    CHECK(f, apply(&s, "LOBBY|0|", 0));
    CHECK(f, s.n_players == 0);
    return f;
}

static int test_question_round(void) {
    int f = 0;
    ClientState s;

    state_init(&s);
    apply(&s, "WELCOME|1|Ana|482913", 0);
    CHECK(f, apply(&s, "QUESTION|0|12|20000|Which layer?|Network|Transport|Session|Data Link", 5.5));
    CHECK(f, s.screen == SCR_QUESTION && s.q == 0 && s.q_total == 12 && s.time_ms == 20000);
    CHECK(f, s.q_arrived == 5.5);
    CHECK(f, strcmp(s.text, "Which layer?") == 0 && strcmp(s.choice[1], "Transport") == 0);

    CHECK(f, apply(&s, "LOCKED|0|2", 6));
    CHECK(f, s.locked_choice == 2 && s.screen == SCR_QUESTION);
    CHECK(f, apply(&s, "REVEAL|0|2", 7));
    CHECK(f, s.correct == 2 && s.screen == SCR_QUESTION);

    CHECK(f, apply(&s, "RESULT|0|2|1|950|950|1", 7));
    CHECK(f, s.screen == SCR_RESULT && s.is_correct && s.points == 950 && s.total == 950 && s.streak == 1);
    CHECK(f, apply(&s, "RANK|2|3|Ana|120|-|0", 7));
    CHECK(f, s.screen == SCR_RESULT && s.rank == 2 && s.rank_n == 3);
    CHECK(f, strcmp(s.ahead, "Ana") == 0 && s.ahead_gap == 120 && s.behind_gap == 0);

    apply(&s, "QUESTION|1|12|20000|Next?|A|B|C|D", 10);
    CHECK(f, s.locked_choice == 0 && s.correct == 0 && s.points == 0 && s.total == 950);
    return f;
}

static int test_leaderboard_delay(void) {
    int f = 0;
    ClientState s;

    state_init(&s);
    apply(&s, "WELCOME|1|Ana|482913", 0);
    apply(&s, "QUESTION|0|2|20000|Q?|A|B|C|D", 1);
    apply(&s, "REVEAL|0|1", 10);
    apply(&s, "RESULT|0|1|1|900|900|1", 10);
    apply(&s, "LEADERBOARD|2|Ana:900,Ben:0", 10);
    CHECK(f, s.screen == SCR_RESULT);
    CHECK(f, s.lb_k == 2 && strcmp(s.lb_name[0], "Ana") == 0 && s.lb_score[0] == 900);

    state_tick(&s, 12.9);
    CHECK(f, s.screen == SCR_RESULT);
    state_tick(&s, 13.0);
    CHECK(f, s.screen == SCR_LEADERBOARD);

    apply(&s, "QUESTION|1|2|20000|Q2?|A|B|C|D", 20);
    state_tick(&s, 99);
    CHECK(f, s.screen == SCR_QUESTION);

    /* A new question cancels a leaderboard that has not shown yet. */
    apply(&s, "LEADERBOARD|1|Ana:900", 30);
    apply(&s, "QUESTION|0|2|20000|Q?|A|B|C|D", 31);
    state_tick(&s, 99);
    CHECK(f, s.screen == SCR_QUESTION);

    /* The host never gets RESULT: reveal stays on the question until the leaderboard shows. */
    state_init(&s);
    apply(&s, "ROOM|482913|Bank|2", 0);
    apply(&s, "QUESTION|0|2|20000|Q?|A|B|C|D", 1);
    apply(&s, "REVEAL|0|3", 5);
    apply(&s, "LEADERBOARD|1|Ana:900", 5);
    CHECK(f, s.screen == SCR_QUESTION && s.correct == 3);
    state_tick(&s, 8);
    CHECK(f, s.screen == SCR_LEADERBOARD);
    return f;
}

static int test_gameover_and_limits(void) {
    int f = 0;
    ClientState s;
    char line[PROTO_LINE_MAX];
    int len;

    state_init(&s);
    len = snprintf(line, sizeof line, "GAMEOVER|30|");
    for (int i = 0; i < 30; i++) {
        len += snprintf(line + len, sizeof line - (size_t)len, "%sP%02d:500", i ? "," : "", i);
    }
    CHECK(f, apply(&s, line, 0));
    CHECK(f, s.screen == SCR_PODIUM);
    CHECK(f, s.lb_k == 30 && strcmp(s.lb_name[29], "P29") == 0 && s.lb_score[29] == 500);

    CHECK(f, apply(&s, "RANK|1|30|-|0|P01|0", 0));
    CHECK(f, s.screen == SCR_PODIUM && s.rank == 1);

    state_init(&s);
    len = snprintf(line, sizeof line, "QUESTION|0|1|5000|");
    memset(line + len, 'x', 900);
    line[len + 900] = '\0';
    strcat(line, "|A|B|C|D");
    CHECK(f, apply(&s, line, 0));
    CHECK(f, strlen(s.text) == sizeof s.text - 1 && s.choice[3][0] == 'D');

    state_init(&s);
    len = snprintf(line, sizeof line, "LOBBY|30|");
    for (int i = 0; i < 30; i++) {
        len += snprintf(line + len, sizeof line - (size_t)len, "%sAVeryLongPlayerNameX%d", i ? "," : "", i);
    }
    CHECK(f, apply(&s, line, 0));
    CHECK(f, s.n_players == 30 && strlen(s.players[29]) == 16);
    return f;
}

static int test_errors_and_disconnect(void) {
    int f = 0;
    ClientState s;

    state_init(&s);
    CHECK(f, apply(&s, "ERR|BAD_PIN|No room with that PIN", 0));
    CHECK(f, s.screen == SCR_TITLE && strcmp(s.err_code, "BAD_PIN") == 0);
    apply(&s, "WELCOME|1|Ana|482913", 0);
    CHECK(f, s.err_code[0] == '\0' && s.err_msg[0] == '\0');

    apply(&s, "QUESTION|0|2|20000|Q?|A|B|C|D", 1);
    apply(&s, "ERR|LATE|Too late", 2);
    CHECK(f, s.screen == SCR_QUESTION);

    apply(&s, "ROOM_CLOSED|Host left", 3);
    CHECK(f, s.screen == SCR_ERROR && strcmp(s.err_code, "ROOM_CLOSED") == 0);
    state_on_disconnect(&s);
    CHECK(f, strcmp(s.err_msg, "Host left") == 0);

    state_init(&s);
    apply(&s, "WELCOME|1|Ana|482913", 0);
    apply(&s, "LEADERBOARD|1|Ana:900", 10);
    state_on_disconnect(&s);
    CHECK(f, s.screen == SCR_ERROR && s.err_code[0] == '\0');
    state_tick(&s, 99);
    CHECK(f, s.screen == SCR_ERROR);

    state_init(&s);
    apply(&s, "GAMEOVER|1|Ana:900", 0);
    apply(&s, "ROOM_CLOSED|Host left", 1);
    state_on_disconnect(&s);
    CHECK(f, s.screen == SCR_PODIUM);

    /* SERVER_FULL is followed by a disconnect: the message must survive it. */
    state_init(&s);
    apply(&s, "ERR|SERVER_FULL|Server is full", 0);
    CHECK(f, s.screen == SCR_ERROR && strcmp(s.err_code, "SERVER_FULL") == 0);
    state_on_disconnect(&s);
    CHECK(f, s.screen == SCR_ERROR && strcmp(s.err_msg, "Server is full") == 0);

    /* A LEADERBOARD that arrives after a final screen must not pull the player off it. */
    state_init(&s);
    apply(&s, "GAMEOVER|1|Ana:900", 0);
    apply(&s, "LEADERBOARD|1|Ana:900", 1);
    state_tick(&s, 99);
    CHECK(f, s.screen == SCR_PODIUM);

    state_init(&s);
    apply(&s, "WELCOME|1|Ana|482913", 0);
    apply(&s, "ROOM_CLOSED|Host left", 1);
    apply(&s, "LEADERBOARD|1|Ana:900", 2);
    state_tick(&s, 99);
    CHECK(f, s.screen == SCR_ERROR);
    return f;
}

static int test_bad_lines(void) {
    int f = 0;
    ClientState s, before;
    const char *bad[] = { "", "NOPE", "QUESTION|x|12|20000|Q|A|B|C|D", "LOBBY|2|Ana", "LOCKED|0|9", "welcome|1|Ana|1" };

    state_init(&s);
    apply(&s, "WELCOME|1|Ana|482913", 0);
    before = s;
    for (size_t i = 0; i < sizeof bad / sizeof bad[0]; i++) {
        if (apply(&s, bad[i], 1) || memcmp(&before, &s, sizeof s) != 0) {
            FAIL(f, "bad line accepted or state changed: \"%s\"", bad[i]);
        }
    }

    {
        char big[PROTO_LINE_MAX + 10];
        memset(big, 'A', sizeof big - 1);
        big[sizeof big - 1] = '\0';
        CHECK(f, !apply(&s, big, 1));
    }

    CHECK(f, apply(&s, "PONG", 1));
    CHECK(f, memcmp(&before, &s, sizeof s) == 0);
    return f;
}

static int test_mock_script(void) {
    int f = 0;
    Mock m;
    ClientState s;
    Event ev;
    Screen order[16];
    int n = 0;
    double now;

    CHECK(f, evq_init(&g_q));
    mock_init(&m);
    state_init(&s);
    order[n++] = s.screen;

    for (now = 0; now <= 30 && n < 16; now += 0.05) {
        mock_poll(&m, &g_q, now);
        while (evq_pop(&g_q, &ev)) {
            CHECK(f, ev.type == EV_LINE && state_apply_message(&s, ev.line, now));
        }
        state_tick(&s, now);
        if (s.screen != order[n - 1] && n < 16) {
            order[n++] = s.screen;
        }
    }

    {
        const Screen want[] = { SCR_TITLE, SCR_LOBBY, SCR_QUESTION, SCR_RESULT, SCR_LEADERBOARD,
                                SCR_QUESTION, SCR_RESULT, SCR_LEADERBOARD, SCR_PODIUM };
        CHECK(f, n == (int)(sizeof want / sizeof want[0]));
        for (int i = 0; i < n && i < (int)(sizeof want / sizeof want[0]); i++) {
            if (order[i] != want[i]) {
                FAIL(f, "screen %d is %s, want %s", i, state_screen_name(order[i]), state_screen_name(want[i]));
            }
        }
    }
    CHECK(f, mock_done(&m));

    /* Nothing is due before its time. */
    mock_init(&m);
    mock_poll(&m, &g_q, 100.0);
    CHECK(f, evq_pop(&g_q, &ev));
    CHECK(f, evq_pop(&g_q, &ev));
    CHECK(f, !evq_pop(&g_q, &ev));
    mock_poll(&m, &g_q, 100.5);
    CHECK(f, !evq_pop(&g_q, &ev));

    evq_destroy(&g_q);
    return f;
}

int test_state(void) {
    int failures = 0;

    failures += test_lobby_flow();
    failures += test_question_round();
    failures += test_leaderboard_delay();
    failures += test_gameover_and_limits();
    failures += test_errors_and_disconnect();
    failures += test_bad_lines();
    failures += test_mock_script();
    return failures;
}
