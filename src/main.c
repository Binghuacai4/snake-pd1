#include "raylib.h"
// [AI-assisted: Claude] Minimal raylib window to verify the setup.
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