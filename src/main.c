// [AI-assisted: Claude] Main loop skeleton that works on both desktop and web.
// Checked: built and ran on desktop (gcc) and web (Emscripten); the frame
// counter keeps increasing, which shows the Game state persists between
// frames without global variables.
#include <stdlib.h>
#include "raylib.h"
#if defined(PLATFORM_WEB)
#include <emscripten/emscripten.h>
#endif

// All game state lives here (no global variables).
typedef struct {
    int frameCount;  // placeholder: will be replaced by map, snake, score...
} Game;

// Runs once per frame: read input -> update -> draw.
static void UpdateDrawFrame(void *arg)
{
    Game *game = (Game *)arg;
    game->frameCount++;

    BeginDrawing();
    ClearBackground(BLACK);
    DrawText(TextFormat("Frame: %d", game->frameCount), 20, 20, 20, GREEN);
    EndDrawing();
}

int main(void)
{
    Game *game = malloc(sizeof(Game));
    if (game == NULL) return 1;
    game->frameCount = 0;

    InitWindow(800, 600, "Snake");

#if defined(PLATFORM_WEB)
    // The browser controls the loop; pass the game pointer as the argument.
    emscripten_set_main_loop_arg(UpdateDrawFrame, game, 0, 1);
#else
    SetTargetFPS(60);
    while (!WindowShouldClose()) {
        UpdateDrawFrame(game);
    }
#endif

    CloseWindow();
    free(game);
    return 0;
}