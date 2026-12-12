#ifndef KAHEET_UI_THEME_H
#define KAHEET_UI_THEME_H

#include <stdbool.h>
#include "raylib.h"

typedef struct {
    Font sm, md, lg, xl;
    Font mono_sm, mono_md;
} UiFonts;

extern const Color UI_BG;
extern const Color UI_BAR;
extern const Color UI_SURFACE;
extern const Color UI_ACCENT;
extern const Color UI_OK;
extern const Color UI_GOLD;
extern const Color UI_DANGER;
extern const Color UI_MUTED;
extern const Color UI_TEXT;
extern const Color UI_TEXT_DIM;
extern const Color UI_TILE[4];
extern const Color UI_TILE_TEXT[4];

// Loads all required theme fonts
// Returns false if any required font cannot be loaded
// Must be called after InitWindow()
bool ui_theme_load(void);
void ui_theme_unload(void);
const UiFonts *ui_fonts(void);

float ui_sx(float frac);
float ui_sy(float frac);

void ui_text_centered(Font f, float size, const char *s, Vector2 center, Color c);
void ui_text_wrapped(Font f, float size, const char *s, Rectangle box, Color c);

#endif
