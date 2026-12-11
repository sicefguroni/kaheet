#include "ui/theme.h"
#include "ui/widgets.h"

#include <stdio.h>

void ui_widget_demo_draw(void) {
    static bool init = false;
    static UiTextBox tb_name, tb_pin;
    static int clicks = 0;
    static int locked = 0;
    static bool show_correct = false;
    static double timer_start = 0.0;

    if (!init) {
        ui_textbox_set(&tb_name, "Angelle", 16);
        ui_textbox_set(&tb_pin, "482913", 6);
        tb_name.focused = true;
        timer_start = GetTime();
        init = true;
    }

    UiTextBox *tbs[2] = { &tb_name, &tb_pin };
    ui_textbox_tab(tbs, 2);

    ui_header_bar("KAHEET // WIDGET DEMO (--widgets)", "S1-10 + S1-11 ACCEPTANCE");

    const UiFonts *fonts = ui_fonts();

    /* 200-char wrap test (S1-10 acceptance) */
    Rectangle wrap_panel = { ui_sx(0.03f), ui_sy(0.10f), ui_sx(0.46f), ui_sy(0.28f) };
    ui_panel(wrap_panel, "WORD WRAP TEST (200 CHARS)");
    const char *long_q =
        "In TCP congestion control, when duplicate ACKs arrive for a lost segment during "
        "fast recovery, how does the sender adjust cwnd and ssthresh before transmitting "
        "the next unacknowledged packet in flight?";
    Rectangle wrap_box = { wrap_panel.x + 18.0f, wrap_panel.y + 48.0f,
                           wrap_panel.width - 36.0f, wrap_panel.height - 58.0f };
    ui_text_wrapped(fonts->mono_sm, 21.0f, long_q, wrap_box, UI_TEXT);

    /* Textboxes + Buttons + Avatar */
    Rectangle form_panel = { ui_sx(0.51f), ui_sy(0.10f), ui_sx(0.46f), ui_sy(0.28f) };
    ui_panel(form_panel, "INPUTS, BUTTONS & AVATAR");
    ui_textbox(&tb_name, (Rectangle){ form_panel.x + 20.0f, form_panel.y + 72.0f,
                                      form_panel.width * 0.44f, 42.0f }, "NICKNAME", "Name");
    ui_textbox(&tb_pin,  (Rectangle){ form_panel.x + form_panel.width * 0.50f, form_panel.y + 72.0f,
                                      form_panel.width * 0.30f, 42.0f }, "PIN", "6 digits");
    ui_draw_avatar((Rectangle){ form_panel.x + form_panel.width - 66.0f,
                                form_panel.y + 68.0f, 48.0f, 48.0f }, tb_name.buf);

    char btn_lbl[48];
    snprintf(btn_lbl, sizeof btn_lbl, "PRIMARY (%d)", clicks);
    if (ui_button((Rectangle){ form_panel.x + 20.0f, form_panel.y + 134.0f, 175.0f, 44.0f },
                  btn_lbl, true)) {
        clicks++;
    }
    if (ui_button((Rectangle){ form_panel.x + 210.0f, form_panel.y + 134.0f, 155.0f, 44.0f },
                  "RESET TILES", false)) {
        locked = 0;
        show_correct = false;
        timer_start = GetTime();
    }
    if (ui_button((Rectangle){ form_panel.x + 380.0f, form_panel.y + 134.0f, 155.0f, 44.0f },
                  show_correct ? "HIDE REVEAL" : "REVEAL #2", false)) {
        show_correct = !show_correct;
    }

    /* Timer bar */
    float total_s = 10.0f;
    float elapsed = (float)(GetTime() - timer_start);
    if (elapsed > total_s + 1.0f) {
        timer_start = GetTime();
        elapsed = 0.0f;
    }
    ui_timer_bar((Rectangle){ ui_sx(0.03f), ui_sy(0.415f), ui_sx(0.94f), ui_sy(0.042f) },
                 total_s - elapsed, total_s);

    /* Answer tiles */
    const char *choices[4] = {
        "SYN-ACK sets cwnd = 1 MSS",
        "ssthresh = cwnd / 2; fast retransmit",
        "TCP resets RTT backoff timer",
        "UDP fallback on port 5137"
    };
    float tile_w = ui_sx(0.46f);
    float tile_h = ui_sy(0.21f);
    for (int i = 0; i < 4; i++) {
        int row = i / 2;
        int col = i % 2;
        Rectangle r = {
            ui_sx(0.03f) + (float)col * ui_sx(0.48f),
            ui_sy(0.49f) + (float)row * ui_sy(0.235f),
            tile_w,
            tile_h
        };
        int st = UI_TILE_NORMAL;
        if (show_correct) {
            st = (i == 1) ? UI_TILE_CORRECT : UI_TILE_DIMMED;
        } else if (locked != 0) {
            st = (locked == i + 1) ? UI_TILE_LOCKED : UI_TILE_DIMMED;
        }
        if (ui_answer_tile(r, i + 1, choices[i], st) && !show_correct && locked == 0) {
            locked = i + 1;
        }
    }
}
