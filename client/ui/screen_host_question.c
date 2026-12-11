#include "ui/screens.h"
#include "ui/theme.h"
#include "ui/widgets.h"

#include <stdio.h>

UiAction screen_host_question(const ClientState *s) {
    ui_header_bar("KAHEET // HOST PROJECTOR VIEW",
                  s->bank_title[0] ? s->bank_title : "LIVE QUIZ");

    const UiFonts *fonts = ui_fonts();
    char counter[48];
    snprintf(counter, sizeof counter, "QUESTION %d / %d", s->q + 1, s->q_total > 0 ? s->q_total : 1);
    DrawTextEx(fonts->md, counter, (Vector2){ ui_sx(0.035f), ui_sy(0.10f) },
               ui_sy(0.048f), 1.0f, UI_ACCENT);

    float total_s = (s->time_ms > 0) ? ((float)s->time_ms / 1000.0f) : 20.0f;
    float remaining = 0.0f;
    if (s->correct == 0) {
        float elapsed = (float)(GetTime() - s->q_arrived);
        if (elapsed < 0.0f) {
            elapsed = 0.0f;
        }
        remaining = total_s - elapsed;
        if (remaining < 0.0f) {
            remaining = 0.0f;
        }
    }

    ui_timer_bar((Rectangle){ ui_sx(0.36f), ui_sy(0.105f), ui_sx(0.605f), ui_sy(0.044f) },
                 remaining, total_s);

    Rectangle q_box = { ui_sx(0.035f), ui_sy(0.175f), ui_sx(0.93f), ui_sy(0.255f) };
    ui_panel(q_box, NULL);
    Rectangle q_inner = { q_box.x + 32.0f, q_box.y + 18.0f, q_box.width - 64.0f, q_box.height - 36.0f };
    ui_text_wrapped(fonts->mono_md, ui_sy(0.048f), s->text, q_inner, UI_TEXT);

    float grid_x = ui_sx(0.035f);
    float grid_y = ui_sy(0.455f);
    float gap_x  = ui_sx(0.02f);
    float gap_y  = ui_sy(0.025f);
    float tile_w = (ui_sx(0.93f) - gap_x) * 0.5f;
    float tile_h = ui_sy(0.185f);

    for (int i = 0; i < 4; i++) {
        int row = i / 2;
        int col = i % 2;
        Rectangle tile = {
            grid_x + (float)col * (tile_w + gap_x),
            grid_y + (float)row * (tile_h + gap_y),
            tile_w,
            tile_h
        };
        int state = UI_TILE_DISABLED;
        if (s->correct != 0) {
            state = (s->correct == i + 1) ? UI_TILE_CORRECT : UI_TILE_DIMMED;
        }
        ui_answer_tile(tile, i + 1, s->choice[i], state);
    }

    if (s->correct >= 1 && s->correct <= 4) {
        char ans_buf[96];
        snprintf(ans_buf, sizeof ans_buf, "ANSWER: #%d  %s", s->correct, s->choice[s->correct - 1]);
        Rectangle ans_box = { ui_sx(0.035f), ui_sy(0.875f), ui_sx(0.65f), ui_sy(0.082f) };
        ui_text_wrapped(fonts->mono_md, ui_sy(0.032f), ans_buf, ans_box, UI_OK);

        const char *btn_lbl = (s->q_total > 0 && s->q + 1 >= s->q_total)
                                  ? "FINAL STANDINGS"
                                  : "NEXT QUESTION";
        Rectangle next_btn = { ui_sx(0.72f), ui_sy(0.875f), ui_sx(0.245f), ui_sy(0.082f) };
        if (ui_button(next_btn, btn_lbl, true) || IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE)) {
            return (UiAction){ .type = ACT_NEXT };
        }
    } else {
        ui_text_centered(fonts->mono_sm, ui_sy(0.028f), "COLLECTING PLAYER ANSWERS...",
                         (Vector2){ ui_sx(0.5f), ui_sy(0.92f) }, UI_TEXT_DIM);
    }
    return (UiAction){ .type = ACT_NONE };
}
