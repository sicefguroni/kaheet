#include "raylib.h"
#include "state.h"
#include "ui/screens.h"
#include "ui/theme.h"

#include <stdio.h>
#include <string.h>

void ui_widget_demo_draw(void);

typedef struct {
    int  slide;
    bool host_mode;
} MockRunner;

static void fill_mock_players(ClientState *s, int n) {
    static const char *names[12] = {
        "Ana", "Ben", "Cy", "Angelle", "Cef", "Dominique",
        "Francis", "Aira", "Alice", "Bob", "Eve", "Mallory"
    };
    s->n_players = n > 12 ? 12 : n;
    for (int i = 0; i < s->n_players; i++) {
        snprintf(s->players[i], sizeof s->players[i], "%s", names[i]);
    }
}

static void load_mock_slide(ClientState *s, int slide, bool is_host) {
    memset(s, 0, sizeof *s);
    s->is_host = is_host;
    snprintf(s->server_ip, sizeof s->server_ip, "192.168.1.42");
    snprintf(s->pin, sizeof s->pin, "482913");
    snprintf(s->name, sizeof s->name, "Angelle");
    snprintf(s->bank_title, sizeof s->bank_title, "CMSC 137 Networking Trivia");
    s->q = 0;
    s->q_total = 12;
    s->time_ms = 20000;
    s->q_arrived = GetTime();
    snprintf(s->text, sizeof s->text, "Which layer of the OSI model does TCP operate at?");
    snprintf(s->choice[0], sizeof s->choice[0], "Network");
    snprintf(s->choice[1], sizeof s->choice[1], "Transport");
    snprintf(s->choice[2], sizeof s->choice[2], "Session");
    snprintf(s->choice[3], sizeof s->choice[3], "Data Link");
    fill_mock_players(s, 12);

    s->lb_k = 5;
    snprintf(s->lb_name[0], 17, "Ana");     s->lb_score[0] = 2850;
    snprintf(s->lb_name[1], 17, "Angelle"); s->lb_score[1] = 1900;
    snprintf(s->lb_name[2], 17, "Ben");     s->lb_score[2] = 1900;
    snprintf(s->lb_name[3], 17, "Cy");      s->lb_score[3] = 950;
    snprintf(s->lb_name[4], 17, "Alice");   s->lb_score[4] = 500;

    s->rank = 2;
    s->rank_n = 12;
    snprintf(s->ahead, 17, "Ana");
    s->ahead_gap = 950;
    snprintf(s->behind, 17, "Cy");
    s->behind_gap = 950;
    s->total = 1900;

    switch (slide) {
        case 0: s->screen = SCR_TITLE; break;
        case 1: s->screen = SCR_LOBBY; break;
        case 2: s->screen = SCR_QUESTION; break;
        case 3:
            s->screen = SCR_QUESTION;
            if (is_host) {
                s->correct = 2;
            } else {
                s->locked_choice = 2;
            }
            break;
        case 4:
            s->screen = SCR_RESULT;
            s->correct = 2;
            s->your_choice = 2;
            s->is_correct = 1;
            s->points = 1050;
            s->streak = 2;
            break;
        case 5:
            s->screen = SCR_RESULT;
            s->correct = 2;
            s->your_choice = 1;
            s->is_correct = 0;
            s->points = 0;
            s->streak = 0;
            break;
        case 6:
            s->screen = SCR_RESULT;
            s->correct = 2;
            s->your_choice = 0;
            s->is_correct = 0;
            s->points = 0;
            s->streak = 0;
            break;
        case 7:
            s->screen = SCR_LEADERBOARD;
            break;
        case 8:
            s->screen = SCR_PODIUM;
            s->rank = 4;
            s->total = 1650;
            break;
        default:
            s->screen = SCR_ERROR;
            snprintf(s->err_code, sizeof s->err_code, "EV_DISCONNECTED");
            snprintf(s->err_msg, sizeof s->err_msg, "Lost connection to server.");
            break;
    }
}

static UiAction dispatch_screen(const ClientState *s) {
    switch (s->screen) {
        case SCR_TITLE:       return screen_title(s);
        case SCR_LOBBY:       return s->is_host ? screen_host_lobby(s) : screen_lobby(s);
        case SCR_QUESTION:    return s->is_host ? screen_host_question(s) : screen_question(s);
        case SCR_RESULT:      return screen_result(s);
        case SCR_LEADERBOARD: return screen_leaderboard(s);
        case SCR_PODIUM:      return screen_podium(s);
        case SCR_ERROR:       return screen_error(s);
    }
    return (UiAction){ .type = ACT_NONE };
}

static void handle_mock_action(ClientState *s, MockRunner *mr, UiAction act, bool *quit) {
    if (act.type == ACT_QUIT) {
        *quit = true;
    } else if (act.type == ACT_HOST) {
        mr->host_mode = true;
        mr->slide = 1;
        load_mock_slide(s, mr->slide, mr->host_mode);
        snprintf(s->server_ip, sizeof s->server_ip, "%s", act.ip);
        snprintf(s->bank_title, sizeof s->bank_title, "%s", act.bank);
    } else if (act.type == ACT_JOIN) {
        if (strcmp(act.pin, "000000") == 0) {
            snprintf(s->err_code, sizeof s->err_code, "BAD_PIN");
            snprintf(s->err_msg, sizeof s->err_msg, "No room with that PIN");
        } else if (strcmp(act.name, "dup") == 0) {
            snprintf(s->err_code, sizeof s->err_code, "NAME_TAKEN");
            snprintf(s->err_msg, sizeof s->err_msg, "Name already taken in this room");
        } else {
            mr->host_mode = false;
            mr->slide = 1;
            load_mock_slide(s, mr->slide, mr->host_mode);
            snprintf(s->name, sizeof s->name, "%s", act.name[0] ? act.name : "Player");
        }
    } else if (act.type == ACT_START || act.type == ACT_NEXT) {
        mr->slide = (mr->slide + 1) % 10;
        load_mock_slide(s, mr->slide, mr->host_mode);
    } else if (act.type == ACT_ANSWER) {
        s->locked_choice = act.choice;
    } else if (act.type == ACT_BACK) {
        mr->slide = 0;
        load_mock_slide(s, mr->slide, mr->host_mode);
    }
}

static void toggle_fullscreen_window(void) {
    if (IsWindowFullscreen()) {
        ToggleFullscreen();
        SetWindowSize(1280, 720);
    } else {
        int mon = GetCurrentMonitor();
        SetWindowSize(GetMonitorWidth(mon), GetMonitorHeight(mon));
        ToggleFullscreen();
    }
}

int main(int argc, char **argv) {
    bool widget_demo = false;
    bool mock_mode = true; /* Default until S1-13 network integration lands */
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--widgets") == 0) {
            widget_demo = true;
        } else if (strcmp(argv[i], "--mock") == 0) {
            mock_mode = true;
        }
    }

    SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_MSAA_4X_HINT);
    InitWindow(1280, 720, "Kaheet");
    SetWindowMinSize(800, 520);
    SetTargetFPS(60);
    ui_theme_load();

    ClientState state;
    MockRunner mr = { .slide = 0, .host_mode = false };
    load_mock_slide(&state, mr.slide, mr.host_mode);

    Screen prev_screen = state.screen;
    bool prev_host = state.is_host;
    float fade_alpha = 0.0f;
    bool quit = false;

    while (!WindowShouldClose() && !quit) {
        if (IsKeyPressed(KEY_F11)) {
            toggle_fullscreen_window();
        }
        if (mock_mode && !widget_demo) {
            if (IsKeyPressed(KEY_RIGHT)) {
                mr.slide = (mr.slide + 1) % 10;
                load_mock_slide(&state, mr.slide, mr.host_mode);
            } else if (IsKeyPressed(KEY_LEFT)) {
                mr.slide = (mr.slide + 9) % 10;
                load_mock_slide(&state, mr.slide, mr.host_mode);
            } else if (IsKeyPressed(KEY_H)) {
                mr.host_mode = !mr.host_mode;
                load_mock_slide(&state, mr.slide, mr.host_mode);
            }
        }

        if (state.screen != prev_screen || state.is_host != prev_host) {
            fade_alpha = 0.85f;
            prev_screen = state.screen;
            prev_host = state.is_host;
        }
        if (fade_alpha > 0.0f) {
            fade_alpha -= GetFrameTime() * 5.0f;
            if (fade_alpha < 0.0f) {
                fade_alpha = 0.0f;
            }
        }

        BeginDrawing();
        ClearBackground(UI_BG);
        if (widget_demo) {
            ui_widget_demo_draw();
        } else {
            UiAction act = dispatch_screen(&state);
            handle_mock_action(&state, &mr, act, &quit);
            if (mock_mode) {
                DrawTextEx(ui_fonts()->mono_sm,
                           "MOCK: Left/Right cycle screens | H toggle host/player | F11 fullscreen",
                           (Vector2){ ui_sx(0.02f), ui_sy(0.968f) }, 14.0f, 0.5f, UI_TEXT_DIM);
            }
        }
        if (fade_alpha > 0.0f) {
            DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), Fade(UI_BG, fade_alpha));
        }
        EndDrawing();
    }

    ui_theme_unload();
    CloseWindow();
    return 0;
}
