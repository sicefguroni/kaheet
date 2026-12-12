#include "state.h"

#include <stdio.h>
#include <string.h>

#include "protocol.h"

#define SET_STR(dst, src) snprintf((dst), sizeof (dst), "%s", (src))

void state_init(ClientState *s) {
    memset(s, 0, sizeof *s);
    s->screen = SCR_TITLE;
}

static void clear_error(ClientState *s) {
    s->err_code[0] = '\0';
    s->err_msg[0] = '\0';
}

static void enter_lobby(ClientState *s, bool is_host, const char *pin) {
    s->is_host = is_host;
    SET_STR(s->pin, pin);
    clear_error(s);
    s->screen = SCR_LOBBY;
}

static void apply_lobby(ClientState *s, const ProtoMsg *m) {
    s->n_players = m->u.lobby.n;
    for (int i = 0; i < s->n_players; i++) {
        SET_STR(s->players[i], m->u.lobby.names[i]);
    }
}

static void apply_question(ClientState *s, const ProtoMsg *m, double now) {
    s->q = m->u.question.q;
    s->q_total = m->u.question.q_total;
    s->time_ms = m->u.question.time_ms;
    s->q_arrived = now;
    SET_STR(s->text, m->u.question.text);
    for (int i = 0; i < 4; i++) {
        SET_STR(s->choice[i], m->u.question.choice[i]);
    }
    s->locked_choice = 0;
    s->correct = 0;
    s->your_choice = 0;
    s->is_correct = 0;
    s->points = 0;
    s->streak = 0;
    s->lb_at = 0;
    s->screen = SCR_QUESTION;
}

static void apply_result(ClientState *s, const ProtoMsg *m) {
    s->your_choice = m->u.result.your_choice;
    s->is_correct = m->u.result.is_correct;
    s->points = m->u.result.points;
    s->total = m->u.result.total;
    s->streak = m->u.result.streak;
    s->screen = SCR_RESULT;
}

static void apply_rank(ClientState *s, const ProtoMsg *m) {
    s->rank = m->u.rank.rank;
    s->rank_n = m->u.rank.n;
    SET_STR(s->ahead, m->u.rank.ahead_name);
    s->ahead_gap = m->u.rank.ahead_gap;
    SET_STR(s->behind, m->u.rank.behind_name);
    s->behind_gap = m->u.rank.behind_gap;
}

static void apply_board(ClientState *s, const ProtoMsg *m) {
    int k = m->u.board.k;

    s->lb_k = k;
    for (int i = 0; i < k; i++) {
        SET_STR(s->lb_name[i], m->u.board.name[i]);
        s->lb_score[i] = m->u.board.score[i];
    }
}

static void enter_error(ClientState *s, const char *code, const char *msg) {
    if (s->screen == SCR_PODIUM || s->screen == SCR_ERROR) {
        return;
    }
    SET_STR(s->err_code, code);
    SET_STR(s->err_msg, msg);
    s->lb_at = 0;
    s->screen = SCR_ERROR;
}

static void apply_parsed(ClientState *s, const ProtoMsg *m, double now) {
    switch (m->type) {
    case PROTO_ROOM:
        s->q_total = m->u.room.q_total;
        SET_STR(s->bank_title, m->u.room.bank_title);
        enter_lobby(s, true, m->u.room.pin);
        break;
    case PROTO_WELCOME:
        SET_STR(s->name, m->u.welcome.name);
        enter_lobby(s, false, m->u.welcome.pin);
        break;
    case PROTO_LOBBY:
        apply_lobby(s, m);
        break;
    case PROTO_QUESTION:
        apply_question(s, m, now);
        break;
    case PROTO_LOCKED:
        s->locked_choice = m->u.locked.choice;
        break;
    case PROTO_REVEAL:
        s->correct = m->u.reveal.correct;
        break;
    case PROTO_RESULT:
        apply_result(s, m);
        break;
    case PROTO_RANK:
        apply_rank(s, m);
        break;
    case PROTO_LEADERBOARD:
        apply_board(s, m);
        s->lb_at = now + STATE_RESULT_HOLD_S;
        break;
    case PROTO_GAMEOVER:
        apply_board(s, m);
        s->lb_at = 0;
        s->screen = SCR_PODIUM;
        break;
    case PROTO_ROOM_CLOSED:
        enter_error(s, "ROOM_CLOSED", m->u.room_closed.reason);
        break;
    case PROTO_ERR:
        SET_STR(s->err_code, m->u.err.code);
        SET_STR(s->err_msg, m->u.err.message);
        if (strcmp(m->u.err.code, "SERVER_FULL") == 0) {
            s->lb_at = 0;
            s->screen = SCR_ERROR;
        }
        break;
    default:
        break;
    }
}

bool state_apply_message(ClientState *s, const char *line, double now) {
    char buf[PROTO_LINE_MAX];
    ProtoMsg msg;

    if (strlen(line) >= sizeof buf) {
        return false;
    }
    memcpy(buf, line, strlen(line) + 1);
    if (!proto_parse(buf, &msg)) {
        return false;
    }
    apply_parsed(s, &msg, now);
    return true;
}

void state_tick(ClientState *s, double now) {
    if (s->lb_at > 0 && now >= s->lb_at) {
        s->lb_at = 0;
        if (s->screen == SCR_QUESTION || s->screen == SCR_RESULT) {
            s->screen = SCR_LEADERBOARD;
        }
    }
}

void state_on_disconnect(ClientState *s) {
    enter_error(s, "", "Lost connection to server.");
}

const char *state_screen_name(Screen screen) {
    switch (screen) {
    case SCR_TITLE:       return "TITLE";
    case SCR_LOBBY:       return "LOBBY";
    case SCR_QUESTION:    return "QUESTION";
    case SCR_RESULT:      return "RESULT";
    case SCR_LEADERBOARD: return "LEADERBOARD";
    case SCR_PODIUM:      return "PODIUM";
    case SCR_ERROR:       return "ERROR";
    }
    return "?";
}
