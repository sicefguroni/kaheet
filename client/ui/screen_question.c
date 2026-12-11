#include "ui/screens.h"
#include "ui/theme.h"
#include "ui/widgets.h"

#include <stdio.h>

static int check_answer_hotkey(void) {
    const int keys_top[4] = { KEY_ONE, KEY_TWO, KEY_THREE, KEY_FOUR };
    const int keys_kp[4]  = { KEY_KP_1, KEY_KP_2, KEY_KP_3, KEY_KP_4 };
    for (int i = 0; i < 4; i++) {
        if (IsKeyPressed(keys_top[i]) || IsKeyPressed(keys_kp[i])) {
            return i + 1;
        }
    }
    return 0;
}

UiAction screen_question(const ClientState *s) {
    char left[48], right[64];
    snprintf(left, sizeof left, "QUESTION %d / %d", s->q + 1, s->q_total > 0 ? s->q_total : 1);
    snprintf(right, sizeof right, "SCORE: %d   STREAK: %dx", s->total, s->streak);
    ui_header_bar(left, right);

    float total_s = (s->time_ms > 0) ? ((float)s->time_ms / 1000.0f) : 20.0f;
    float elapsed = (float)(GetTime() - s->q_arrived);
    if (elapsed < 0.0f) {
        elapsed = 0.0f;
    }
    float remaining = total_s - elapsed;
    if (remaining < 0.0f) {
        remaining = 0.0f;
    }

    ui_timer_bar((Rectangle){ ui_sx(0.035f), ui_sy(0.105f), ui_sx(0.93f), ui_sy(0.036f) },
                 remaining, total_s);

    Rectangle q_box = { ui_sx(0.035f), ui_sy(0.165f), ui_sx(0.93f), ui_sy(0.25f) };
    ui_panel(q_box, NULL);

    Rectangle q_inner = { q_box.x + 28.0f, q_box.y + 16.0f, q_box.width - 56.0f, q_box.height - 32.0f };
    ui_text_wrapped(ui_fonts()->mono_md, ui_sy(0.044f), s->text, q_inner, UI_TEXT);

    bool can_answer = (s->locked_choice == 0 && remaining > 0.0f);
    int chosen = can_answer ? check_answer_hotkey() : 0;

    float grid_x = ui_sx(0.035f);
    float grid_y = ui_sy(0.45f);
    float gap_x  = ui_sx(0.02f);
    float gap_y  = ui_sy(0.025f);
    float tile_w = (ui_sx(0.93f) - gap_x) * 0.5f;
    float tile_h = ui_sy(0.205f);

    for (int i = 0; i < 4; i++) {
        int row = i / 2;
        int col = i % 2;
        Rectangle tile = {
            grid_x + (float)col * (tile_w + gap_x),
            grid_y + (float)row * (tile_h + gap_y),
            tile_w,
            tile_h
        };
        int tile_state = UI_TILE_NORMAL;
        if (s->locked_choice != 0) {
            tile_state = (s->locked_choice == i + 1) ? UI_TILE_LOCKED : UI_TILE_DIMMED;
        } else if (remaining <= 0.0f) {
            tile_state = UI_TILE_DIMMED;
        }
        if (ui_answer_tile(tile, i + 1, s->choice[i], tile_state) && can_answer) {
            chosen = i + 1;
        }
    }

    const char *hint = "PRESS KEYS 1-4 OR CLICK A TILE";
    Color hint_col = UI_TEXT_DIM;
    if (s->locked_choice != 0) {
        hint = "ANSWER LOCKED - WAITING FOR REVEAL";
        hint_col = UI_ACCENT;
    } else if (remaining <= 0.0f) {
        hint = "TIME UP - WAITING FOR REVEAL";
        hint_col = UI_DANGER;
    }
    ui_text_centered(ui_fonts()->mono_sm, ui_sy(0.025f), hint,
                     (Vector2){ ui_sx(0.5f), ui_sy(0.945f) }, hint_col);

    if (chosen >= 1 && chosen <= 4) {
        return (UiAction){ .type = ACT_ANSWER, .choice = chosen };
    }
    return (UiAction){ .type = ACT_NONE };
}
