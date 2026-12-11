#include "ui/screens.h"
#include "ui/theme.h"
#include "ui/widgets.h"

#include <string.h>

UiAction screen_error(const ClientState *s) {
    ui_header_bar("KAHEET // CONNECTION", "DISCONNECTED");

    const UiFonts *fonts = ui_fonts();
    Rectangle card = { ui_sx(0.18f), ui_sy(0.21f), ui_sx(0.64f), ui_sy(0.54f) };
    DrawRectangleRounded(card, 0.04f, 6, UI_SURFACE);
    DrawRectangleRoundedLinesEx(card, 0.04f, 6, 2.5f, UI_DANGER);

    const char *heading = (s->err_code[0] != '\0') ? s->err_code : "CONNECTION LOST";
    ui_text_centered(fonts->md, ui_sy(0.062f), heading,
                     (Vector2){ ui_sx(0.5f), card.y + card.height * 0.24f }, UI_DANGER);

    const char *msg = (s->err_msg[0] != '\0') ? s->err_msg : "Lost connection to server.";
    Rectangle msg_box = { card.x + 36.0f, card.y + card.height * 0.34f, card.width - 72.0f, card.height * 0.24f };
    ui_text_wrapped(fonts->mono_md, ui_sy(0.034f), msg, msg_box, UI_TEXT);

    if (strcmp(s->err_code, "SERVER_FULL") != 0 && s->total > 0) {
        ui_text_centered(fonts->mono_sm, ui_sy(0.028f), "Your score is saved on the server.",
                         (Vector2){ ui_sx(0.5f), card.y + card.height * 0.65f }, UI_OK);
    }

    Rectangle back_btn = { ui_sx(0.39f), card.y + card.height * 0.75f, ui_sx(0.22f), ui_sy(0.08f) };
    if (ui_button(back_btn, "BACK TO TITLE", true) || IsKeyPressed(KEY_ENTER)) {
        return (UiAction){ .type = ACT_BACK };
    }
    return (UiAction){ .type = ACT_NONE };
}
