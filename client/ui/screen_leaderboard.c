#include "ui/screens.h"
#include "ui/theme.h"
#include "ui/widgets.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

static void format_rank_footer(const ClientState *s, char *out, size_t out_sz) {
    if (s->rank <= 0 || s->rank_n <= 0) {
        snprintf(out, out_sz, "Waiting for rank data...");
        return;
    }

    char ahead_part[64];
    if (s->ahead[0] == '\0' || strcmp(s->ahead, "-") == 0) {
        snprintf(ahead_part, sizeof ahead_part, "you're in 1st place!");
    } else {
        snprintf(ahead_part, sizeof ahead_part, "%d pts behind %s", s->ahead_gap, s->ahead);
    }

    char behind_part[64];
    if (s->behind[0] == '\0' || strcmp(s->behind, "-") == 0) {
        snprintf(behind_part, sizeof behind_part, "no one behind you");
    } else {
        snprintf(behind_part, sizeof behind_part, "%d pts ahead of %s", s->behind_gap, s->behind);
    }

    snprintf(out, out_sz, "You are #%d of %d: %s, %s", s->rank, s->rank_n, ahead_part, behind_part);
}

static void draw_lb_row(Rectangle r, int comp_rank, const char *name, int score,
                        int leader_score, bool is_me) {
    Color border = is_me ? UI_OK : UI_MUTED;
    DrawRectangleRounded(r, 0.14f, 6, UI_SURFACE);
    DrawRectangleRoundedLinesEx(r, 0.14f, 6, is_me ? 2.5f : 1.5f, border);

    const UiFonts *fonts = ui_fonts();
    char rk_buf[16];
    snprintf(rk_buf, sizeof rk_buf, "#%d", comp_rank);
    Color rk_col = (comp_rank == 1) ? UI_GOLD : (is_me ? UI_OK : UI_TEXT);
    ui_text_centered(fonts->mono_md, fminf(26.0f, r.height * 0.45f), rk_buf,
                     (Vector2){ r.x + r.width * 0.045f, r.y + r.height * 0.5f }, rk_col);

    float av_sz = r.height * 0.64f;
    ui_draw_avatar((Rectangle){ r.x + r.width * 0.085f, r.y + (r.height - av_sz) * 0.5f, av_sz, av_sz }, name);

    float txt_sz = fminf(24.0f, r.height * 0.42f);
    DrawTextEx(fonts->mono_md, name,
               (Vector2){ r.x + r.width * 0.14f, r.y + (r.height - txt_sz) * 0.5f },
               txt_sz, 0.8f, is_me ? UI_OK : UI_TEXT);

    float bar_x = r.x + r.width * 0.36f;
    float bar_max_w = r.width * 0.48f;
    float frac = (leader_score > 0) ? ((float)score / (float)leader_score) : 0.0f;
    if (frac < 0.0f) {
        frac = 0.0f;
    }
    if (frac > 1.0f) {
        frac = 1.0f;
    }
    float bar_w = fmaxf(frac * bar_max_w, score > 0 ? 12.0f : 0.0f);
    Rectangle bar_bg = { bar_x, r.y + r.height * 0.28f, bar_max_w, r.height * 0.44f };
    DrawRectangleRounded(bar_bg, 0.3f, 4, UI_BAR);
    if (bar_w > 0.0f) {
        Rectangle bar_fg = { bar_x, bar_bg.y, bar_w, bar_bg.height };
        DrawRectangleRounded(bar_fg, 0.3f, 4, is_me ? UI_OK : (comp_rank == 1 ? UI_GOLD : UI_ACCENT));
    }

    char sc_buf[24];
    snprintf(sc_buf, sizeof sc_buf, "%d", score);
    Vector2 m = MeasureTextEx(fonts->mono_md, sc_buf, txt_sz, 0.8f);
    DrawTextEx(fonts->mono_md, sc_buf,
               (Vector2){ r.x + r.width * 0.96f - m.x, r.y + (r.height - m.y) * 0.5f },
               txt_sz, 0.8f, comp_rank == 1 ? UI_GOLD : UI_TEXT);
}

UiAction screen_leaderboard(const ClientState *s) {
    char q_lbl[48];
    snprintf(q_lbl, sizeof q_lbl, "QUESTION %d / %d", s->q + 1, s->q_total > 0 ? s->q_total : 1);
    ui_header_bar("KAHEET // STANDINGS", q_lbl);

    const UiFonts *fonts = ui_fonts();
    ui_text_centered(fonts->md, ui_sy(0.056f), "TOP 5 LEADERBOARD",
                     (Vector2){ ui_sx(0.5f), ui_sy(0.135f) }, UI_ACCENT);

    int count = s->lb_k;
    if (count > 5) {
        count = 5;
    }
    int leader_score = (count > 0) ? s->lb_score[0] : 0;

    float row_x = ui_sx(0.07f);
    float row_w = ui_sx(0.86f);
    float row_h = ui_sy(0.088f);
    float start_y = ui_sy(0.195f);
    float gap = ui_sy(0.016f);

    int comp_rank = 1;
    for (int i = 0; i < count; i++) {
        if (i > 0 && s->lb_score[i] < s->lb_score[i - 1]) {
            comp_rank = i + 1;
        }
        Rectangle row_r = { row_x, start_y + (float)i * (row_h + gap), row_w, row_h };
        bool is_me = (!s->is_host && s->name[0] != '\0' && strcmp(s->lb_name[i], s->name) == 0);
        draw_lb_row(row_r, comp_rank, s->lb_name[i], s->lb_score[i], leader_score, is_me);
    }

    if (!s->is_host) {
        Rectangle footer = { row_x, ui_sy(0.755f), row_w, ui_sy(0.135f) };
        ui_panel(footer, "YOUR RANK");
        char msg[192];
        format_rank_footer(s, msg, sizeof msg);
        ui_text_centered(fonts->mono_sm, ui_sy(0.030f), msg,
                         (Vector2){ footer.x + footer.width * 0.5f, footer.y + footer.height * 0.66f },
                         UI_TEXT);
    } else {
        const char *btn_lbl = (s->q_total > 0 && s->q + 1 >= s->q_total)
                                  ? "SHOW PODIUM"
                                  : "NEXT QUESTION";
        Rectangle next_btn = { ui_sx(0.37f), ui_sy(0.80f), ui_sx(0.26f), ui_sy(0.085f) };
        if (ui_button(next_btn, btn_lbl, true) || IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE)) {
            return (UiAction){ .type = ACT_NEXT };
        }
    }

    return (UiAction){ .type = ACT_NONE };
}
