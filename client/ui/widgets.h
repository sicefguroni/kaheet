#ifndef KAHEET_UI_WIDGETS_H
#define KAHEET_UI_WIDGETS_H

#include <stdbool.h>
#include "raylib.h"

enum {
    UI_TILE_NORMAL   = 0,
    UI_TILE_LOCKED   = 1,
    UI_TILE_DIMMED   = 2,
    UI_TILE_CORRECT  = 3,
    UI_TILE_DISABLED = 4
};

typedef struct {
    char buf[64];
    int  len;
    int  max;
    bool focused;
} UiTextBox;

bool ui_button(Rectangle r, const char *label, bool primary);
bool ui_button_ex(Rectangle r, const char *label, bool primary, bool disabled);

void ui_textbox(UiTextBox *tb, Rectangle r, const char *label, const char *placeholder);
void ui_textbox_set(UiTextBox *tb, const char *text, int max_len);
void ui_textbox_tab(UiTextBox *tbs[], int count);

bool ui_answer_tile(Rectangle r, int n, const char *text, int state);
void ui_timer_bar(Rectangle r, float remaining_s, float total_s);
void ui_panel(Rectangle r, const char *title);

void ui_header_bar(const char *left_text, const char *right_text);
void ui_draw_avatar(Rectangle r, const char *name);

#endif
