#include "raylib.h"
#include "ui/theme.h"

int main(void) {
    SetConfigFlags(FLAG_WINDOW_RESIZABLE);
    InitWindow(1280, 720, "Kaheet — Theme Test (S1-10)");
    SetTargetFPS(60);

    if (!ui_theme_load()) {
        TraceLog(LOG_ERROR, "Failed to load UI theme fonts");
        CloseWindow();
        return 1;
    }

    const char *long_q =
        "In TCP congestion control, when duplicate ACKs arrive for a lost segment during "
        "fast recovery, how does the sender adjust cwnd and ssthresh before transmitting "
        "the next unacknowledged packet in flight?";

    while (!WindowShouldClose()) {
        BeginDrawing();
        ClearBackground(UI_BG);

        const UiFonts *fonts = ui_fonts();
        ui_text_centered(fonts->lg, 72.0f, "KAHEET THEME",
                         (Vector2){ ui_sx(0.5f), ui_sy(0.14f) }, UI_ACCENT);

        Rectangle box = { ui_sx(0.12f), ui_sy(0.28f), ui_sx(0.76f), ui_sy(0.32f) };
        DrawRectangleRounded(box, 0.05f, 6, UI_SURFACE);
        DrawRectangleRoundedLinesEx(box, 0.05f, 6, 2.0f, UI_ACCENT);
        Rectangle inner = { box.x + 24.0f, box.y + 16.0f, box.width - 48.0f, box.height - 32.0f };
        ui_text_wrapped(fonts->mono_md, 26.0f, long_q, inner, UI_TEXT);

        for (int i = 0; i < 4; i++) {
            Rectangle swatch = { ui_sx(0.12f + (float)i * 0.20f), ui_sy(0.68f),
                                 ui_sx(0.16f), ui_sy(0.14f) };
            DrawRectangleRounded(swatch, 0.12f, 6, UI_TILE[i]);
            ui_text_centered(fonts->md, 40.0f, TextFormat("%d", i + 1),
                             (Vector2){ swatch.x + swatch.width * 0.5f,
                                        swatch.y + swatch.height * 0.5f },
                             UI_TILE_TEXT[i]);
        }

        EndDrawing();
    }

    ui_theme_unload();
    CloseWindow();
    return 0;
}
