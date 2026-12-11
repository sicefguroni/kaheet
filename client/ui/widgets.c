#include "ui/widgets.h"
#include "ui/theme.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

static Color darken_color(Color c, float factor) {
    return (Color){
        (unsigned char)((float)c.r * factor),
        (unsigned char)((float)c.g * factor),
        (unsigned char)((float)c.b * factor),
        c.a
    };
}

static Color brighten_color(Color c, int delta) {
    int r = (int)c.r + delta;
    int g = (int)c.g + delta;
    int b = (int)c.b + delta;
    return (Color){
        (unsigned char)(r > 255 ? 255 : r),
        (unsigned char)(g > 255 ? 255 : g),
        (unsigned char)(b > 255 ? 255 : b),
        c.a
    };
}

bool ui_button(Rectangle r, const char *label, bool primary) {
    return ui_button_ex(r, label, primary, false);
}

bool ui_button_ex(Rectangle r, const char *label, bool primary, bool disabled) {
    Vector2 mouse = GetMousePosition();
    bool hovered = !disabled && CheckCollisionPointRec(mouse, r);
    bool down = hovered && IsMouseButtonDown(MOUSE_BUTTON_LEFT);
    bool clicked = hovered && IsMouseButtonReleased(MOUSE_BUTTON_LEFT);

    Color bg = disabled ? UI_MUTED : (primary ? UI_OK : UI_SURFACE);
    Color border = disabled ? UI_MUTED : (primary ? UI_OK : UI_ACCENT);
    Color fg = disabled ? UI_TEXT_DIM : (primary ? UI_BAR : UI_TEXT);

    if (hovered && !down) {
        bg = primary ? brighten_color(bg, 18) : brighten_color(bg, 16);
    }

    float offset_y = down ? 3.0f : 0.0f;
    Rectangle shadow = { r.x, r.y + 4.0f, r.width, r.height };
    DrawRectangleRounded(shadow, 0.16f, 6, darken_color(bg, 0.45f));

    Rectangle face = { r.x, r.y + offset_y, r.width, r.height };
    DrawRectangleRounded(face, 0.16f, 6, bg);
    DrawRectangleRoundedLinesEx(face, 0.16f, 6, 2.0f, border);

    float font_size = fminf(24.0f, r.height * 0.48f);
    Vector2 center = { face.x + face.width * 0.5f, face.y + face.height * 0.5f };
    ui_text_centered(ui_fonts()->mono_md, font_size, label, center, fg);
    return clicked;
}

void ui_textbox_set(UiTextBox *tb, const char *text, int max_len) {
    if (max_len <= 0 || max_len >= (int)sizeof(tb->buf)) {
        max_len = (int)sizeof(tb->buf) - 1;
    }
    tb->max = max_len;
    snprintf(tb->buf, sizeof tb->buf, "%.*s", max_len, text ? text : "");
    tb->len = (int)strlen(tb->buf);
}

void ui_textbox_tab(UiTextBox *tbs[], int count) {
    if (!IsKeyPressed(KEY_TAB) || count <= 0) {
        return;
    }
    bool reverse = IsKeyDown(KEY_LEFT_SHIFT) || IsKeyDown(KEY_RIGHT_SHIFT);
    int cur = -1;
    for (int i = 0; i < count; i++) {
        if (tbs[i]->focused) {
            cur = i;
            tbs[i]->focused = false;
        }
    }
    int next = (cur < 0) ? 0 : (reverse ? (cur - 1 + count) % count : (cur + 1) % count);
    tbs[next]->focused = true;
}

static void textbox_handle_input(UiTextBox *tb) {
    if (!tb->focused) {
        return;
    }
    int max_len = (tb->max > 0 && tb->max < (int)sizeof(tb->buf)) ? tb->max : ((int)sizeof(tb->buf) - 1);
    int key = GetCharPressed();
    while (key > 0) {
        if (key >= 32 && key <= 126 && tb->len < max_len) {
            tb->buf[tb->len++] = (char)key;
            tb->buf[tb->len] = '\0';
        }
        key = GetCharPressed();
    }
    if ((IsKeyPressed(KEY_BACKSPACE) || IsKeyPressedRepeat(KEY_BACKSPACE)) && tb->len > 0) {
        tb->buf[--tb->len] = '\0';
    }
}

void ui_textbox(UiTextBox *tb, Rectangle r, const char *label, const char *placeholder) {
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        tb->focused = CheckCollisionPointRec(GetMousePosition(), r);
    }
    textbox_handle_input(tb);

    const UiFonts *fonts = ui_fonts();
    if (label && label[0] != '\0') {
        DrawTextEx(fonts->mono_sm, label, (Vector2){ r.x, r.y - 24.0f }, 18.0f, 0.8f, UI_ACCENT);
    }

    Color border = tb->focused ? UI_ACCENT : UI_MUTED;
    DrawRectangleRounded(r, 0.14f, 6, UI_BAR);
    DrawRectangleRoundedLinesEx(r, 0.14f, 6, 2.0f, border);

    float text_sz = fminf(22.0f, r.height * 0.48f);
    Vector2 pos = { r.x + 12.0f, r.y + (r.height - text_sz) * 0.5f };

    if (tb->len > 0) {
        DrawTextEx(fonts->mono_sm, tb->buf, pos, text_sz, 0.9f, UI_TEXT);
    } else if (placeholder && placeholder[0] != '\0') {
        DrawTextEx(fonts->mono_sm, placeholder, pos, text_sz, 0.9f, UI_TEXT_DIM);
    }

    if (tb->focused && ((int)(GetTime() * 2.0) % 2 == 0)) {
        Vector2 m = MeasureTextEx(fonts->mono_sm, tb->buf, text_sz, 0.9f);
        float cx = pos.x + m.x + 2.0f;
        if (cx < r.x + r.width - 8.0f) {
            DrawRectangleRec((Rectangle){ cx, r.y + 8.0f, 2.5f, r.height - 16.0f }, UI_ACCENT);
        }
    }
}

bool ui_answer_tile(Rectangle r, int n, const char *text, int state) {
    int idx = (n >= 1 && n <= 4) ? (n - 1) : 0;
    bool interactive = (state == UI_TILE_NORMAL);
    Vector2 mouse = GetMousePosition();
    bool hovered = interactive && CheckCollisionPointRec(mouse, r);
    bool down = hovered && IsMouseButtonDown(MOUSE_BUTTON_LEFT);
    bool clicked = hovered && IsMouseButtonReleased(MOUSE_BUTTON_LEFT);

    Color bg = UI_TILE[idx];
    Color fg = UI_TILE_TEXT[idx];
    if (state == UI_TILE_DIMMED) {
        bg = Fade(bg, 0.28f);
        fg = Fade(fg, 0.45f);
    } else if (hovered && !down) {
        bg = brighten_color(bg, 18);
    }

    float offset_y = down ? 4.0f : 0.0f;
    Rectangle lip = { r.x, r.y + 6.0f, r.width, r.height };
    DrawRectangleRounded(lip, 0.12f, 6, darken_color(bg, 0.48f));

    Rectangle face = { r.x, r.y + offset_y, r.width, r.height };
    DrawRectangleRounded(face, 0.12f, 6, bg);

    if (state == UI_TILE_LOCKED) {
        DrawRectangleRoundedLinesEx(face, 0.12f, 6, 4.0f, UI_TEXT);
    } else if (state == UI_TILE_CORRECT) {
        DrawRectangleRoundedLinesEx(face, 0.12f, 6, 5.0f, UI_OK);
    } else if (hovered) {
        DrawRectangleRoundedLinesEx(face, 0.12f, 6, 2.5f, UI_TEXT);
    }

    const UiFonts *fonts = ui_fonts();
    char num_str[4];
    snprintf(num_str, sizeof num_str, "%d", n);
    float num_sz = fminf(68.0f, face.height * 0.55f);
    float badge_w = fminf(78.0f, face.width * 0.18f);
    ui_text_centered(fonts->lg, num_sz, num_str,
                     (Vector2){ face.x + badge_w * 0.55f, face.y + face.height * 0.5f }, fg);

    Rectangle text_box = {
        face.x + badge_w + 6.0f,
        face.y + 8.0f,
        face.width - badge_w - 22.0f,
        face.height - 16.0f
    };
    float txt_sz = fminf(26.0f, face.height * 0.24f);
    if (txt_sz < 18.0f) {
        txt_sz = 18.0f;
    }
    ui_text_wrapped(fonts->mono_md, txt_sz, text ? text : "", text_box, fg);
    return clicked;
}

void ui_timer_bar(Rectangle r, float remaining_s, float total_s) {
    if (total_s <= 0.0f) {
        total_s = 1.0f;
    }
    if (remaining_s < 0.0f) {
        remaining_s = 0.0f;
    }
    if (remaining_s > total_s) {
        remaining_s = total_s;
    }

    float ratio = remaining_s / total_s;
    Color fill_col = (remaining_s < 5.0f) ? UI_DANGER : UI_OK;

    float label_w = 72.0f;
    float bar_w = r.width - label_w - 10.0f;
    if (bar_w < 40.0f) {
        bar_w = r.width;
        label_w = 0.0f;
    }

    const int segments = 20;
    float gap = 5.0f;
    float seg_w = (bar_w - (float)(segments - 1) * gap) / (float)segments;
    int active = (int)ceilf(ratio * (float)segments);

    for (int i = 0; i < segments; i++) {
        Rectangle seg = { r.x + (float)i * (seg_w + gap), r.y, seg_w, r.height };
        DrawRectangleRounded(seg, 0.25f, 4, (i < active) ? fill_col : UI_MUTED);
    }

    if (label_w > 0.0f) {
        char buf[16];
        snprintf(buf, sizeof buf, "%ds", (int)ceilf(remaining_s));
        Vector2 c = { r.x + bar_w + 10.0f + label_w * 0.5f, r.y + r.height * 0.5f };
        ui_text_centered(ui_fonts()->mono_md, fminf(28.0f, r.height * 1.05f), buf, c, fill_col);
    }
}

void ui_panel(Rectangle r, const char *title) {
    DrawRectangleRounded(r, 0.04f, 6, UI_SURFACE);
    DrawRectangleRoundedLinesEx(r, 0.04f, 6, 2.0f, UI_ACCENT);

    if (title && title[0] != '\0') {
        DrawTextEx(ui_fonts()->sm, title, (Vector2){ r.x + 18.0f, r.y + 12.0f }, 22.0f, 0.9f, UI_ACCENT);
        DrawLineEx((Vector2){ r.x + 12.0f, r.y + 42.0f },
                   (Vector2){ r.x + r.width - 12.0f, r.y + 42.0f }, 1.5f, UI_MUTED);
    }
}

void ui_header_bar(const char *left_text, const char *right_text) {
    float w = (float)GetScreenWidth();
    float h = ui_sy(0.075f);
    if (h < 46.0f) {
        h = 46.0f;
    }
    DrawRectangleRec((Rectangle){ 0.0f, 0.0f, w, h }, UI_BAR);
    DrawLineEx((Vector2){ 0.0f, h }, (Vector2){ w, h }, 2.0f, UI_MUTED);

    const UiFonts *fonts = ui_fonts();
    float font_sz = fminf(22.0f, h * 0.44f);
    if (left_text && left_text[0] != '\0') {
        DrawTextEx(fonts->mono_md, left_text, (Vector2){ ui_sx(0.025f), (h - font_sz) * 0.5f },
                   font_sz, 0.9f, UI_ACCENT);
    }
    if (right_text && right_text[0] != '\0') {
        Vector2 m = MeasureTextEx(fonts->mono_sm, right_text, font_sz * 0.9f, 0.9f);
        DrawTextEx(fonts->mono_sm, right_text,
                   (Vector2){ w - ui_sx(0.025f) - m.x, (h - m.y) * 0.5f },
                   font_sz * 0.9f, 0.9f, UI_TEXT_DIM);
    }
}

void ui_draw_avatar(Rectangle r, const char *name) {
    unsigned int hash = 2166136261u;
    if (name) {
        for (const unsigned char *p = (const unsigned char *)name; *p; p++) {
            hash ^= *p;
            hash *= 16777619u;
        }
    }
    Color palette[4] = { UI_ACCENT, UI_OK, UI_GOLD, UI_DANGER };
    Color fg = palette[hash & 3u];
    DrawRectangleRounded(r, 0.2f, 4, UI_BAR);

    float pad = r.width * 0.15f;
    float cell = (r.width - 2.0f * pad) / 5.0f;
    for (int row = 0; row < 5; row++) {
        for (int col = 0; col < 3; col++) {
            unsigned int bit = (unsigned int)(row * 3 + col);
            if ((hash >> (bit + 2u)) & 1u) {
                float y = r.y + pad + (float)row * cell;
                DrawRectangleRec((Rectangle){ r.x + pad + (float)col * cell, y, cell, cell }, fg);
                if (col < 2) {
                    int mirror = 4 - col;
                    DrawRectangleRec((Rectangle){ r.x + pad + (float)mirror * cell, y, cell, cell }, fg);
                }
            }
        }
    }
}
