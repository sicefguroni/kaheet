#ifndef KAHEET_CLIENT_STATE_H
#define KAHEET_CLIENT_STATE_H

#include <stdbool.h>

#define STATE_LB_MAX 30   /* GAMEOVER lists every player tied for the podium */
#define STATE_RESULT_HOLD_S 3.0

typedef enum {
    SCR_TITLE,
    SCR_LOBBY,
    SCR_QUESTION,
    SCR_RESULT,
    SCR_LEADERBOARD,
    SCR_PODIUM,
    SCR_ERROR
} Screen;

typedef struct {
    Screen screen;
    bool is_host;
    char server_ip[64], pin[7], name[17], bank_title[64];
    int n_players;
    char players[30][17];                               /* LOBBY */
    int q, q_total, time_ms;
    double q_arrived;                                   /* QUESTION */
    char text[201], choice[4][61];
    int locked_choice;                                  /* LOCKED, 0 = none */
    int correct;                                        /* REVEAL, 0 = not yet */
    int your_choice, is_correct, points, total, streak; /* RESULT */
    int rank, rank_n, ahead_gap, behind_gap;            /* RANK */
    char ahead[17], behind[17];
    int lb_k;
    char lb_name[STATE_LB_MAX][17];
    int lb_score[STATE_LB_MAX];                         /* LEADERBOARD / GAMEOVER */
    char err_code[16], err_msg[128];                    /* ERR, ROOM_CLOSED, disconnect */
    double lb_at;                                       /* when to show the leaderboard, 0 = not scheduled */
} ClientState;

typedef enum {
    ACT_NONE,
    ACT_HOST,
    ACT_JOIN,
    ACT_START,
    ACT_ANSWER,
    ACT_NEXT,
    ACT_BACK,
    ACT_QUIT
} UiActionType;

typedef struct {
    UiActionType type;
    int choice;                                         /* ACT_ANSWER: 1-4 */
    char ip[64], pin[7], name[17], bank[64];            /* ACT_HOST, ACT_JOIN */
} UiAction;

void state_init(ClientState *s);

/* Applies one server line. Returns false, leaving s untouched, if the line is not valid protocol.
 * now is in seconds (raylib's GetTime()). */
bool state_apply_message(ClientState *s, const char *line, double now);

/* Call every frame: switches Result to Leaderboard once the hold time has passed. */
void state_tick(ClientState *s, double now);

void state_on_disconnect(ClientState *s);

const char *state_screen_name(Screen screen);

#endif
