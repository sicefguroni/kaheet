#include "ui/screens.h"
#include "ui/theme.h"
#include "ui/widgets.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

static void draw_player_chip(Rectangle r, const char *name, bool is_me) {
    Color border = is_me ? UI_OK : UI_MUTED;
    DrawRectangleRounded(r, 0.16f, 6, UI_BAR);
    DrawRectangleRoundedLinesEx(r, 0.16f, 6, is_me ? 2.5f : 1.5f, border);

    float av_sz = r.height * 0.68f;
    ui_draw_avatar((Rectangle){ r.x + 8.0f, r.y + (r.height - av_sz) * 0.5f, av_sz, av_sz }, name);

    float font_sz = fminf(20.0f, r.height * 0.44f);
    Vector2 pos = { r.x + av_sz + 16.0f, r.y + (r.height - font_sz) * 0.5f };
    DrawTextEx(ui_fonts()->mono_sm, name, pos, font_sz, 0.8f, is_me ? UI_OK : UI_TEXT);
}

UiAction screen_lobby(const ClientState *s) {
    char header_r[32];
    snprintf(header_r, sizeof header_r, "PIN %s", s->pin[0] ? s->pin : "------");
    ui_header_bar("KAHEET // PLAYER LOBBY", header_r);

    Rectangle card = { ui_sx(0.10f), ui_sy(0.12f), ui_sx(0.80f), ui_sy(0.70f) };
    char title[48];
    snprintf(title, sizeof title, "ROOM %s // WAITING FOR HOST", s->pin[0] ? s->pin : "------");
    ui_panel(card, title);

    const UiFonts *fonts = ui_fonts();
    char joined[48];
    snprintf(joined, sizeof joined, "JOINED AS: %s", s->name[0] ? s->name : "Player");
    ui_text_centered(fonts->md, ui_sy(0.045f), joined,
                     (Vector2){ ui_sx(0.5f), card.y + card.height * 0.17f }, UI_OK);

    char sub[64];
    snprintf(sub, sizeof sub, "Waiting for host to start (%d / 30 players)...", s->n_players);
    ui_text_centered(fonts->mono_sm, ui_sy(0.026f), sub,
                     (Vector2){ ui_sx(0.5f), card.y + card.height * 0.25f }, UI_TEXT_DIM);

    int count = s->n_players > 30 ? 30 : s->n_players;
    const int cols = 3;
    float pad_x = card.width * 0.05f;
    float gap_x = card.width * 0.025f;
    float chip_w = (card.width - 2.0f * pad_x - (float)(cols - 1) * gap_x) / (float)cols;
    float chip_h = ui_sy(0.056f);
    float start_y = card.y + card.height * 0.32f;

    for (int i = 0; i < count; i++) {
        int row = i / cols;
        int col = i % cols;
        if (row >= 6) {
            break;
        }
        Rectangle chip = {
            card.x + pad_x + (float)col * (chip_w + gap_x),
            start_y + (float)row * (chip_h + 8.0f),
            chip_w,
            chip_h
        };
        bool is_me = (strcmp(s->players[i], s->name) == 0);
        draw_player_chip(chip, s->players[i], is_me);
    }

    Rectangle back_btn = { ui_sx(0.41f), ui_sy(0.86f), ui_sx(0.18f), ui_sy(0.072f) };
    if (ui_button(back_btn, "LEAVE ROOM", false)) {
        return (UiAction){ .type = ACT_BACK };
    }
    return (UiAction){ .type = ACT_NONE };
}
