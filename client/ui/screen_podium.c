#include "ui/screens.h"
#include "ui/theme.h"
#include "ui/widgets.h"

#include <math.h>
#include <stdio.h>

static void draw_podium_step(Rectangle r, int place, const char *name, int score, Color accent) {
    DrawRectangleRounded(r, 0.08f, 6, UI_SURFACE);
    DrawRectangleRoundedLinesEx(r, 0.08f, 6, 3.0f, accent);

    const UiFonts *fonts = ui_fonts();
    char place_buf[8];
    snprintf(place_buf, sizeof place_buf, "#%d", place);
    ui_text_centered(fonts->mono_md, fminf(46.0f, r.height * 0.21f), place_buf,
                     (Vector2){ r.x + r.width * 0.5f, r.y + r.height * 0.16f }, accent);

    float av_sz = fminf(48.0f, r.height * 0.23f);
    ui_draw_avatar((Rectangle){ r.x + (r.width - av_sz) * 0.5f, r.y + r.height * 0.29f, av_sz, av_sz }, name);

    ui_text_centered(fonts->mono_md, fminf(26.0f, r.width * 0.12f), name,
                     (Vector2){ r.x + r.width * 0.5f, r.y + r.height * 0.65f }, UI_TEXT);

    char sc_buf[24];
    snprintf(sc_buf, sizeof sc_buf, "%d pts", score);
    ui_text_centered(fonts->mono_sm, fminf(22.0f, r.width * 0.10f), sc_buf,
                     (Vector2){ r.x + r.width * 0.5f, r.y + r.height * 0.83f }, accent);
}

UiAction screen_podium(const ClientState *s) {
    ui_header_bar("KAHEET // GAME OVER", "FINAL PODIUM");

    const UiFonts *fonts = ui_fonts();
    ui_text_centered(fonts->lg, ui_sy(0.085f), "FINAL PODIUM",
                     (Vector2){ ui_sx(0.5f), ui_sy(0.155f) }, UI_GOLD);

    const Color silver = { 0xC0, 0xC8, 0xD4, 255 };
    const Color bronze = { 0xCD, 0x7F, 0x32, 255 };

    float col_w = ui_sx(0.22f);
    float base_y = ui_sy(0.70f);

    if (s->lb_k >= 2) {
        float h2 = ui_sy(0.32f);
        draw_podium_step((Rectangle){ ui_sx(0.16f), base_y - h2, col_w, h2 },
                         2, s->lb_name[1], s->lb_score[1], silver);
    }
    if (s->lb_k >= 1) {
        float h1 = ui_sy(0.43f);
        draw_podium_step((Rectangle){ ui_sx(0.39f), base_y - h1, col_w, h1 },
                         1, s->lb_name[0], s->lb_score[0], UI_GOLD);
    }
    if (s->lb_k >= 3) {
        float h3 = ui_sy(0.25f);
        draw_podium_step((Rectangle){ ui_sx(0.62f), base_y - h3, col_w, h3 },
                         3, s->lb_name[2], s->lb_score[2], bronze);
    }

    if (!s->is_host && s->rank > 0) {
        char rank_line[96];
        snprintf(rank_line, sizeof rank_line, "You finished #%d of %d (%d pts)",
                 s->rank, s->rank_n > 0 ? s->rank_n : s->rank, s->total);
        ui_text_centered(fonts->mono_md, ui_sy(0.036f), rank_line,
                         (Vector2){ ui_sx(0.5f), ui_sy(0.775f) }, UI_ACCENT);
    }

    Rectangle back_btn = { ui_sx(0.39f), ui_sy(0.84f), ui_sx(0.22f), ui_sy(0.08f) };
    if (ui_button(back_btn, "BACK TO TITLE", true) || IsKeyPressed(KEY_ENTER)) {
        return (UiAction){ .type = ACT_BACK };
    }
    return (UiAction){ .type = ACT_NONE };
}
