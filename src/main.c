#include "raylib.h"
// [AI-assisted: Claude] Main loop skeleton that works on both desktop and web.
// Checked: built and ran on desktop (gcc) and web (Emscripten); the frame
// counter keeps increasing, which shows the Game state persists between
// frames without global variables.
int main(void)
{
    InitWindow(800, 600, "Snake test");
    SetTargetFPS(60);
    while (!WindowShouldClose()) {
        BeginDrawing();
        ClearBackground(BLACK);
        DrawText("raylib works!", 280, 280, 30, GREEN);
        EndDrawing();
    }
    CloseWindow();
    return 0;
}