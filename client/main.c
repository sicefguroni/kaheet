#include "raylib.h"
#include "ui/theme.h"

#include <string.h>

void ui_widget_demo_draw(void);

int main(int argc, char **argv) {
    bool widgets = false;
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--widgets") == 0) {
            widgets = true;
        }
    }
    (void)widgets;

    SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_MSAA_4X_HINT);
    InitWindow(1280, 720, "Kaheet — Widget Demo (--widgets)");
    SetTargetFPS(60);
    ui_theme_load();

    while (!WindowShouldClose()) {
        BeginDrawing();
        ClearBackground(UI_BG);
        ui_widget_demo_draw();
        EndDrawing();
    }

    ui_theme_unload();
    CloseWindow();
    return 0;
}
