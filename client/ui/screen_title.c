#include "ui/screens.h"
#include "ui/theme.h"
#include "ui/widgets.h"

#include <stdio.h>
#include <string.h>

static void draw_field_err(Rectangle box, const char *msg) {
    if (!msg || msg[0] == '\0') {
        return;
    }
    DrawTextEx(ui_fonts()->mono_sm, msg,
               (Vector2){ box.x, box.y + box.height + 5.0f },
               16.0f, 0.7f, UI_DANGER);
}

static bool is_pin_err(const char *code) {
    return strcmp(code, "BAD_PIN") == 0 ||
           strcmp(code, "GAME_STARTED") == 0 ||
           strcmp(code, "ROOM_FULL") == 0;
}

static bool is_name_err(const char *code) {
    return strcmp(code, "BAD_NAME") == 0 || strcmp(code, "NAME_TAKEN") == 0;
}

static UiAction build_join_action(const UiTextBox *ip, const UiTextBox *pin, const UiTextBox *name) {
    UiAction act = { .type = ACT_JOIN };
    snprintf(act.ip, sizeof act.ip, "%.63s", ip->buf);
    snprintf(act.pin, sizeof act.pin, "%.6s", pin->buf);
    snprintf(act.name, sizeof act.name, "%.16s", name->buf);
    return act;
}

static UiAction build_host_action(const UiTextBox *ip, const UiTextBox *name, const UiTextBox *bank) {
    UiAction act = { .type = ACT_HOST };
    snprintf(act.ip, sizeof act.ip, "%.63s", ip->buf);
    snprintf(act.name, sizeof act.name, "%.16s", name->buf);
    snprintf(act.bank, sizeof act.bank, "%.63s", bank->buf);
    return act;
}

UiAction screen_title(const ClientState *s) {
    static bool init = false;
    static UiTextBox ip_box, name_box, pin_box, bank_box;

    if (!init) {
        ui_textbox_set(&ip_box, s->server_ip[0] ? s->server_ip : "127.0.0.1", 63);
        ui_textbox_set(&name_box, s->name[0] ? s->name : "Player", 16);
        ui_textbox_set(&pin_box, s->pin, 6);
        ui_textbox_set(&bank_box, s->bank_title[0] ? s->bank_title : "networking.csv", 63);
        pin_box.focused = true;
        init = true;
    }

    UiTextBox *tbs[4] = { &ip_box, &name_box, &pin_box, &bank_box };
    ui_textbox_tab(tbs, 4);

    ui_header_bar("KAHEET // NETWORK LAB", "F11 FULLSCREEN");

    const UiFonts *fonts = ui_fonts();
    ui_text_centered(fonts->lg, ui_sy(0.095f), "KAHEET",
                     (Vector2){ ui_sx(0.5f), ui_sy(0.165f) }, UI_ACCENT);
    ui_text_centered(fonts->mono_sm, ui_sy(0.028f), "CMSC 137 LIVE NETWORK QUIZ LAB",
                     (Vector2){ ui_sx(0.5f), ui_sy(0.235f) }, UI_TEXT_DIM);

    Rectangle card = { ui_sx(0.16f), ui_sy(0.28f), ui_sx(0.68f), ui_sy(0.62f) };
    ui_panel(card, "CONNECT TO ROOM");

    float col_w = card.width * 0.43f;
    float left_x = card.x + card.width * 0.05f;
    float right_x = card.x + card.width * 0.52f;
    float row1_y = card.y + card.height * 0.21f;
    float row2_y = card.y + card.height * 0.44f;
    float box_h = ui_sy(0.064f);

    Rectangle r_ip   = { left_x,  row1_y, col_w, box_h };
    Rectangle r_name = { right_x, row1_y, col_w, box_h };
    Rectangle r_pin  = { left_x,  row2_y, col_w, box_h };
    Rectangle r_bank = { right_x, row2_y, col_w, box_h };

    ui_textbox(&ip_box,   r_ip,   "SERVER IP",            "127.0.0.1");
    ui_textbox(&name_box, r_name, "NICKNAME",             "Your name");
    ui_textbox(&pin_box,  r_pin,  "ROOM PIN (JOIN)",      "6-digit PIN");
    ui_textbox(&bank_box, r_bank, "QUESTION BANK (HOST)", "networking.csv");

    if (s->err_code[0] != '\0') {
        if (is_pin_err(s->err_code)) {
            draw_field_err(r_pin, s->err_msg);
        } else if (is_name_err(s->err_code)) {
            draw_field_err(r_name, s->err_msg);
        } else if (strcmp(s->err_code, "BAD_BANK") == 0) {
            draw_field_err(r_bank, s->err_msg);
        } else {
            ui_text_centered(fonts->mono_sm, 18.0f, s->err_msg,
                             (Vector2){ ui_sx(0.5f), card.y + card.height * 0.61f }, UI_DANGER);
        }
    }

    float btn_y = card.y + card.height * 0.66f;
    float btn_h = ui_sy(0.072f);
    bool do_join = ui_button((Rectangle){ left_x,  btn_y, col_w, btn_h }, "JOIN GAME", true);
    bool do_host = ui_button((Rectangle){ right_x, btn_y, col_w, btn_h }, "HOST A GAME", false);
    bool do_quit = ui_button((Rectangle){ ui_sx(0.42f), card.y + card.height * 0.82f,
                                          ui_sx(0.16f), ui_sy(0.060f) }, "QUIT", false);

    if (IsKeyPressed(KEY_ENTER)) {
        if (bank_box.focused) {
            do_host = true;
        } else {
            do_join = true;
        }
    }

    if (do_join) {
        return build_join_action(&ip_box, &pin_box, &name_box);
    }
    if (do_host) {
        return build_host_action(&ip_box, &name_box, &bank_box);
    }
    if (do_quit) {
        return (UiAction){ .type = ACT_QUIT };
    }
    return (UiAction){ .type = ACT_NONE };
}
