#include "ui/theme.h"

#include <stdio.h>
#include <string.h>

const Color UI_BG       = { 0x0A, 0x16, 0x24, 255 };
const Color UI_BAR      = { 0x05, 0x0D, 0x16, 255 };
const Color UI_SURFACE  = { 0x13, 0x28, 0x3F, 255 };
const Color UI_ACCENT   = { 0x4C, 0xC9, 0xF0, 255 };
const Color UI_OK       = { 0x5E, 0xF3, 0x8C, 255 };
const Color UI_GOLD     = { 0xFF, 0xD1, 0x66, 255 };
const Color UI_DANGER   = { 0xF8, 0x86, 0x87, 255 };
const Color UI_MUTED    = { 0x24, 0x40, 0x5F, 255 };
const Color UI_TEXT     = { 0xF4, 0xF7, 0xFA, 255 };
const Color UI_TEXT_DIM = { 0x8F, 0xA6, 0xBF, 255 };

const Color UI_TILE[4] = {
    { 0xB4, 0x23, 0x2F, 255 },
    { 0x1D, 0x58, 0xB8, 255 },
    { 0xF2, 0xC2, 0x30, 255 },
    { 0x1F, 0x7A, 0x45, 255 }
};

const Color UI_TILE_TEXT[4] = {
    { 0xFF, 0xFF, 0xFF, 255 },
    { 0xFF, 0xFF, 0xFF, 255 },
    { 0x05, 0x0D, 0x16, 255 },
    { 0xFF, 0xFF, 0xFF, 255 }
};

static UiFonts g_fonts;
static bool g_loaded = false;

static Font load_font_size(const char *primary, const char *fallback, int px, int filter) {
    const char *app_dir = GetApplicationDirectory();
    const char *names[2] = { primary, fallback };
    char path[512];

    for (int i = 0; i < 2; i++) {
        if (!names[i]) {
            continue;
        }
        const char *prefixes[3] = { "%sassets/fonts/%s", "%s../assets/fonts/%s", "assets/fonts/%s" };
        for (int p = 0; p < 3; p++) {
            if (p < 2) {
                snprintf(path, sizeof path, prefixes[p], app_dir, names[i]);
            } else {
                snprintf(path, sizeof path, prefixes[p], names[i]);
            }
            if (FileExists(path)) {
                Font f = LoadFontEx(path, px, NULL, 0);
                if (IsFontValid(f)) {
                    SetTextureFilter(f.texture, filter);
                    return f;
                }
            }
        }
    }
    return GetFontDefault();
}

static void unload_if_custom(Font *f) {
    Font def = GetFontDefault();
    if (IsFontValid(*f) && f->texture.id != def.texture.id) {
        UnloadFont(*f);
    }
    *f = (Font){ 0 };
}

bool ui_theme_load(void) {
    if (g_loaded) {
        return true;
    }

    g_fonts.sm = load_font_size("PixelifySans-Regular.ttf", "PixelifySans.ttf", 24, TEXTURE_FILTER_POINT);
    g_fonts.md = load_font_size("PixelifySans-Bold.ttf",    "PixelifySans.ttf", 40, TEXTURE_FILTER_POINT);
    g_fonts.lg = load_font_size("PixelifySans-Bold.ttf",    "PixelifySans.ttf", 72, TEXTURE_FILTER_POINT);
    g_fonts.xl = load_font_size("PixelifySans-Bold.ttf",    "PixelifySans.ttf", 128, TEXTURE_FILTER_POINT);

    g_fonts.mono_sm = load_font_size("JetBrainsMono-Regular.ttf", "JetBrainsMono.ttf", 24, TEXTURE_FILTER_BILINEAR);
    g_fonts.mono_md = load_font_size("JetBrainsMono-Bold.ttf",    "JetBrainsMono.ttf", 40, TEXTURE_FILTER_BILINEAR);

    g_loaded = true;
    return IsFontValid(g_fonts.sm) && IsFontValid(g_fonts.mono_sm);
}

void ui_theme_unload(void) {
    if (!g_loaded) {
        return;
    }
    unload_if_custom(&g_fonts.sm);
    unload_if_custom(&g_fonts.md);
    unload_if_custom(&g_fonts.lg);
    unload_if_custom(&g_fonts.xl);
    unload_if_custom(&g_fonts.mono_sm);
    unload_if_custom(&g_fonts.mono_md);
    g_loaded = false;
}

const UiFonts *ui_fonts(void) {
    return &g_fonts;
}

float ui_sx(float frac) {
    return frac * (float)GetScreenWidth();
}

float ui_sy(float frac) {
    return frac * (float)GetScreenHeight();
}

void ui_text_centered(Font f, float size, const char *s, Vector2 center, Color c) {
    if (!s || s[0] == '\0') {
        return;
    }
    float spacing = size * 0.04f;
    Vector2 m = MeasureTextEx(f, s, size, spacing);
    Vector2 pos = { center.x - m.x * 0.5f, center.y - m.y * 0.5f };
    DrawTextEx(f, s, pos, size, spacing, c);
}

#define WRAP_MAX_LINES 16
#define WRAP_LINE_LEN  256

static int wrap_split_lines(Font f, float size, float spacing, const char *s, float max_w,
                            char lines[WRAP_MAX_LINES][WRAP_LINE_LEN]) {
    char copy[512];
    snprintf(copy, sizeof copy, "%s", s);

    int count = 0;
    lines[0][0] = '\0';
    char *tok = copy;

    while (*tok && count < WRAP_MAX_LINES) {
        while (*tok == ' ') {
            tok++;
        }
        if (*tok == '\0') {
            break;
        }
        char *end = tok;
        while (*end && *end != ' ' && *end != '\n') {
            end++;
        }
        char sep = *end;
        *end = '\0';

        char cand[WRAP_LINE_LEN * 2 + 2];
        if (lines[count][0] == '\0') {
            snprintf(cand, sizeof cand, "%.255s", tok);
        } else {
            snprintf(cand, sizeof cand, "%.255s %.255s", lines[count], tok);
        }

        if (lines[count][0] != '\0' && MeasureTextEx(f, cand, size, spacing).x > max_w) {
            if (count + 1 < WRAP_MAX_LINES) {
                count++;
                snprintf(lines[count], WRAP_LINE_LEN, "%.255s", tok);
            }
        } else {
            snprintf(lines[count], WRAP_LINE_LEN, "%.255s", cand);
        }

        if (sep == '\n' && count + 1 < WRAP_MAX_LINES) {
            count++;
            lines[count][0] = '\0';
        }
        tok = (sep == '\0') ? end : end + 1;
    }

    if (count < WRAP_MAX_LINES && lines[count][0] != '\0') {
        count++;
    }
    return count;
}

void ui_text_wrapped(Font f, float size, const char *s, Rectangle box, Color c) {
    if (!s || s[0] == '\0') {
        return;
    }
    float spacing = size * 0.04f;
    char lines[WRAP_MAX_LINES][WRAP_LINE_LEN];
    int n = wrap_split_lines(f, size, spacing, s, box.width, lines);
    if (n <= 0) {
        return;
    }

    float line_h = size * 1.25f;
    float total_h = (float)n * line_h;
    float start_y = box.y + (box.height - total_h) * 0.5f;
    if (start_y < box.y) {
        start_y = box.y;
    }

    for (int i = 0; i < n; i++) {
        Vector2 m = MeasureTextEx(f, lines[i], size, spacing);
        Vector2 pos = { box.x + (box.width - m.x) * 0.5f, start_y + (float)i * line_h };
        DrawTextEx(f, lines[i], pos, size, spacing, c);
    }
}
