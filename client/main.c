#include "raylib.h"

int main(void) {
    const int screen_width = 1280;
    const int screen_height = 720;

    InitWindow(
        screen_width,
        screen_height,
        "Kaheet"
    );

    SetTargetFPS(60);

    while (!WindowShouldClose()) {
        BeginDrawing();

        ClearBackground(RAYWHITE);

        EndDrawing();
    }

    CloseWindow();

    return 0;
}
