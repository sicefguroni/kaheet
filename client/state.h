#ifndef KAHEET_CLIENT_STATE_H
#define KAHEET_CLIENT_STATE_H

#include <stdbool.h>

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
    char lb_name[5][17];
    int lb_score[5];                                    /* LEADERBOARD / GAMEOVER */
    char err_code[16], err_msg[128];                    /* ERR, ROOM_CLOSED, disconnect */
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

#endif
