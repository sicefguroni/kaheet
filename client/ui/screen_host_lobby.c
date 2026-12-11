#include "ui/screens.h"
#include "ui/theme.h"
#include "ui/widgets.h"

#include <math.h>
#include <stdio.h>

static void draw_host_player_cell(Rectangle r, const char *name) {
    DrawRectangleRounded(r, 0.16f, 6, UI_BAR);
    DrawRectangleRoundedLinesEx(r, 0.16f, 6, 1.5f, UI_ACCENT);

    float av_sz = r.height * 0.66f;
    ui_draw_avatar((Rectangle){ r.x + 8.0f, r.y + (r.height - av_sz) * 0.5f, av_sz, av_sz }, name);

    float font_sz = fminf(24.0f, r.height * 0.46f);
    Vector2 pos = { r.x + av_sz + 14.0f, r.y + (r.height - font_sz) * 0.5f };
    DrawTextEx(ui_fonts()->mono_sm, name, pos, font_sz, 0.8f, UI_TEXT);
}

UiAction screen_host_lobby(const ClientState *s) {
    ui_header_bar("KAHEET // HOST LOBBY", s->bank_title[0] ? s->bank_title : "QUIZ ROOM");

    const UiFonts *fonts = ui_fonts();
    Rectangle top_panel = { ui_sx(0.03f), ui_sy(0.105f), ui_sx(0.94f), ui_sy(0.28f) };
    ui_panel(top_panel, "JOIN WITH ROOM PIN");

    float pin_sz = fmaxf(96.0f, ui_sy(0.165f));
    if (GetScreenHeight() >= 900) {
        pin_sz = 128.0f;
    }
    ui_text_centered(fonts->xl, pin_sz, s->pin[0] ? s->pin : "------",
                     (Vector2){ top_panel.x + top_panel.width * 0.27f,
                                top_panel.y + top_panel.height * 0.60f }, UI_GOLD);

    float info_x = top_panel.x + top_panel.width * 0.52f;
    float info_sz = fmaxf(22.0f, ui_sy(0.034f));
    char addr_buf[96], bank_buf[96], count_buf[64];
    snprintf(addr_buf, sizeof addr_buf, "SERVER: %s:5137", s->server_ip[0] ? s->server_ip : "127.0.0.1");
    snprintf(bank_buf, sizeof bank_buf, "BANK: %s (%d Q)",
             s->bank_title[0] ? s->bank_title : "Quiz", s->q_total);
    snprintf(count_buf, sizeof count_buf, "PLAYERS JOINED: %d / 30", s->n_players);

    DrawTextEx(fonts->mono_md, addr_buf,  (Vector2){ info_x, top_panel.y + top_panel.height * 0.28f }, info_sz, 0.9f, UI_TEXT);
    DrawTextEx(fonts->mono_sm, bank_buf,  (Vector2){ info_x, top_panel.y + top_panel.height * 0.52f }, info_sz * 0.88f, 0.8f, UI_ACCENT);
    DrawTextEx(fonts->mono_md, count_buf, (Vector2){ info_x, top_panel.y + top_panel.height * 0.74f }, info_sz * 0.95f, 0.9f,
               s->n_players > 0 ? UI_OK : UI_TEXT_DIM);

    Rectangle roster = { ui_sx(0.03f), ui_sy(0.41f), ui_sx(0.94f), ui_sy(0.43f) };
    ui_panel(roster, "CONNECTED PLAYERS");

    if (s->n_players <= 0) {
        ui_text_centered(fonts->mono_md, ui_sy(0.036f),
                         "Waiting for players to join using the Room PIN...",
                         (Vector2){ roster.x + roster.width * 0.5f, roster.y + roster.height * 0.56f },
                         UI_TEXT_DIM);
    } else {
        int count = s->n_players > 30 ? 30 : s->n_players;
        const int cols = 5;
        float pad_x = roster.width * 0.025f;
        float gap_x = roster.width * 0.015f;
        float cell_w = (roster.width - 2.0f * pad_x - (float)(cols - 1) * gap_x) / (float)cols;
        float avail_h = roster.height - 62.0f;
        float cell_h = (avail_h - 5.0f * 8.0f) / 6.0f;
        float start_y = roster.y + 52.0f;

        for (int i = 0; i < count; i++) {
            int row = i / cols;
            int col = i % cols;
            Rectangle cell = {
                roster.x + pad_x + (float)col * (cell_w + gap_x),
                start_y + (float)row * (cell_h + 8.0f),
                cell_w,
                cell_h
            };
            draw_host_player_cell(cell, s->players[i]);
        }
    }

    Rectangle back_btn  = { ui_sx(0.03f), ui_sy(0.87f), ui_sx(0.15f), ui_sy(0.08f) };
    Rectangle start_btn = { ui_sx(0.73f), ui_sy(0.87f), ui_sx(0.24f), ui_sy(0.08f) };

    if (ui_button(back_btn, "BACK", false)) {
        return (UiAction){ .type = ACT_BACK };
    }
    if (ui_button_ex(start_btn, "START QUIZ", true, s->n_players < 1)) {
        return (UiAction){ .type = ACT_START };
    }
    return (UiAction){ .type = ACT_NONE };
}
