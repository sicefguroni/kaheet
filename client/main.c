#include <stdio.h>
#include <string.h>

#include "raylib.h"

#include "event_queue.h"
#include "mock.h"
#include "state.h"
#include "ui/theme.h"

static EventQueue g_queue;

static void drain_events(ClientState *state, double now) {
    Event ev;

    while (evq_pop(&g_queue, &ev)) {
        if (ev.type == EV_DISCONNECTED) {
            state_on_disconnect(state);
        } else if (!state_apply_message(state, ev.line, now)) {
            fprintf(stderr, "ignored bad line: %s\n", ev.line);
        }
    }
}

/* Placeholder until the real screens (S1-12) are wired in by S1-13. */
static void draw_state(const ClientState *s) {
    char buf[256];
    int y = 40;

    snprintf(buf, sizeof buf, "screen: %s   role: %s",
             state_screen_name(s->screen),
             s->is_host ? "host" : "player");
    DrawText(buf, 40, y, 32, RAYWHITE);

    snprintf(buf, sizeof buf, "pin %s   name %s   players %d",
             s->pin, s->name, s->n_players);
    DrawText(buf, 40, y += 50, 24, LIGHTGRAY);

    snprintf(buf, sizeof buf, "q %d/%d   locked %d   correct %d",
             s->q + 1, s->q_total, s->locked_choice, s->correct);
    DrawText(buf, 40, y += 36, 24, LIGHTGRAY);

    DrawText(s->text, 40, y += 36, 24, LIGHTGRAY);

    snprintf(buf, sizeof buf, "points %d   total %d   streak %d   rank %d/%d",
             s->points, s->total, s->streak, s->rank, s->rank_n);
    DrawText(buf, 40, y += 36, 24, LIGHTGRAY);

    for (int i = 0; i < s->lb_k; i++) {
        snprintf(buf, sizeof buf, "%d. %s  %d",
                 i + 1, s->lb_name[i], s->lb_score[i]);
        DrawText(buf, 40, y += 30, 24, GOLD);
    }

    if (s->err_msg[0] != '\0') {
        snprintf(buf, sizeof buf, "%s %s", s->err_code, s->err_msg);
        DrawText(buf, 40, y += 36, 24, RED);
    }
}

int main(int argc, char **argv) {
    bool use_mock = false;
    Mock mock;
    ClientState state;
    Screen shown;

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--mock") == 0) {
            use_mock = true;
        }
    }

    if (!evq_init(&g_queue)) {
        fprintf(stderr, "kaheet-client: could not initialise the event queue\n");
        return 1;
    }

    mock_init(&mock);
    state_init(&state);
    shown = state.screen;

    SetConfigFlags(FLAG_WINDOW_RESIZABLE);
    InitWindow(1280, 720, "Kaheet");
    SetTargetFPS(60);

    if (!ui_theme_load()) {
        TraceLog(LOG_ERROR, "Failed to load UI theme fonts");
        CloseWindow();
        evq_destroy(&g_queue);
        return 1;
    }

    while (!WindowShouldClose()) {
        double now = GetTime();

        if (use_mock) {
            mock_poll(&mock, &g_queue, now);
        }

        drain_events(&state, now);
        state_tick(&state, now);

        if (state.screen != shown) {
            shown = state.screen;
            printf("screen -> %s\n", state_screen_name(shown));
            fflush(stdout);
        }

        BeginDrawing();
        ClearBackground(UI_BG);
        draw_state(&state);
        EndDrawing();
    }

    ui_theme_unload();
    CloseWindow();
    evq_destroy(&g_queue);

    return 0;
}
