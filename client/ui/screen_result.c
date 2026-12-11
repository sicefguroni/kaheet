#include "ui/screens.h"
#include "ui/theme.h"
#include "ui/widgets.h"

#include <stdio.h>

static void compute_breakdown(const ClientState *s, int *speed_pts, int *streak_bonus) {
    if (!s->is_correct || s->points <= 0) {
        *speed_pts = 0;
        *streak_bonus = 0;
        return;
    }
    int sb = (s->streak > 1) ? (100 * (s->streak - 1)) : 0;
    if (sb > 500) {
        sb = 500;
    }
    int sp = s->points - sb;
    if (sp < 0) {
        sp = 0;
    }
    *speed_pts = sp;
    *streak_bonus = sb;
}

UiAction screen_result(const ClientState *s) {
    char q_lbl[48];
    snprintf(q_lbl, sizeof q_lbl, "QUESTION %d / %d", s->q + 1, s->q_total > 0 ? s->q_total : 1);
    ui_header_bar("KAHEET // RESULT", q_lbl);

    const UiFonts *fonts = ui_fonts();
    float bar_h = ui_sy(0.075f);
    if (bar_h < 46.0f) {
        bar_h = 46.0f;
    }

    Color banner_bg = s->is_correct ? UI_OK : UI_DANGER;
    Rectangle banner = { 0.0f, bar_h + ui_sy(0.015f), (float)GetScreenWidth(), ui_sy(0.15f) };
    DrawRectangleRec(banner, banner_bg);

    char banner_txt[64];
    if (s->is_correct) {
        snprintf(banner_txt, sizeof banner_txt, "CORRECT!  +%d PTS", s->points);
    } else if (s->your_choice == 0) {
        snprintf(banner_txt, sizeof banner_txt, "TIME UP!  +0 PTS");
    } else {
        snprintf(banner_txt, sizeof banner_txt, "WRONG ANSWER  +0 PTS");
    }
    ui_text_centered(fonts->mono_md, ui_sy(0.072f), banner_txt,
                     (Vector2){ ui_sx(0.5f), banner.y + banner.height * 0.5f }, UI_BAR);

    Rectangle card = { ui_sx(0.14f), ui_sy(0.28f), ui_sx(0.72f), ui_sy(0.56f) };
    ui_panel(card, "PAYLOAD BREAKDOWN");

    int speed_pts = 0;
    int streak_bonus = 0;
    compute_breakdown(s, &speed_pts, &streak_bonus);

    float x_lbl = card.x + card.width * 0.07f;
    float x_val = card.x + card.width * 0.45f;
    float sz = ui_sy(0.036f);

    char speed_buf[32], streak_buf[64], total_buf[32], rank_buf[48], ans_buf[96];
    snprintf(speed_buf, sizeof speed_buf, "%d pts", speed_pts);
    snprintf(streak_buf, sizeof streak_buf, "+%d pts (%dx streak)", streak_bonus, s->streak);
    snprintf(total_buf, sizeof total_buf, "%d pts", s->total);
    if (s->rank > 0 && s->rank_n > 0) {
        snprintf(rank_buf, sizeof rank_buf, "#%d of %d", s->rank, s->rank_n);
    } else {
        snprintf(rank_buf, sizeof rank_buf, "--");
    }
    if (s->correct >= 1 && s->correct <= 4) {
        snprintf(ans_buf, sizeof ans_buf, "#%d  %s", s->correct, s->choice[s->correct - 1]);
    } else {
        snprintf(ans_buf, sizeof ans_buf, "--");
    }

    DrawTextEx(fonts->mono_sm, "SPEED POINTS",   (Vector2){ x_lbl, card.y + card.height * 0.21f }, sz, 0.8f, UI_TEXT_DIM);
    DrawTextEx(fonts->mono_md, speed_buf,        (Vector2){ x_val, card.y + card.height * 0.20f }, sz, 0.8f, UI_TEXT);

    DrawTextEx(fonts->mono_sm, "STREAK BONUS",   (Vector2){ x_lbl, card.y + card.height * 0.36f }, sz, 0.8f, UI_TEXT_DIM);
    DrawTextEx(fonts->mono_md, streak_buf,       (Vector2){ x_val, card.y + card.height * 0.35f }, sz, 0.8f,
               s->streak > 0 ? UI_GOLD : UI_TEXT_DIM);

    DrawTextEx(fonts->mono_sm, "TOTAL SCORE",    (Vector2){ x_lbl, card.y + card.height * 0.51f }, sz, 0.8f, UI_TEXT_DIM);
    DrawTextEx(fonts->mono_md, total_buf,        (Vector2){ x_val, card.y + card.height * 0.50f }, sz * 1.15f, 0.9f, UI_OK);

    DrawTextEx(fonts->mono_sm, "CURRENT RANK",   (Vector2){ x_lbl, card.y + card.height * 0.67f }, sz, 0.8f, UI_TEXT_DIM);
    DrawTextEx(fonts->mono_md, rank_buf,         (Vector2){ x_val, card.y + card.height * 0.66f }, sz, 0.8f, UI_ACCENT);

    DrawTextEx(fonts->mono_sm, "CORRECT ANSWER", (Vector2){ x_lbl, card.y + card.height * 0.82f }, sz * 0.85f, 0.8f, UI_TEXT_DIM);
    DrawTextEx(fonts->mono_sm, ans_buf,          (Vector2){ x_val, card.y + card.height * 0.82f }, sz * 0.85f, 0.8f, UI_OK);

    ui_text_centered(fonts->mono_sm, ui_sy(0.026f), "Standings coming up next...",
                     (Vector2){ ui_sx(0.5f), ui_sy(0.91f) }, UI_TEXT_DIM);
    return (UiAction){ .type = ACT_NONE };
}
