// [AI-assisted: Claude] Main loop skeleton that works on both desktop and web.
// Checked: built and ran on desktop (gcc) and web (Emscripten); the frame
// counter keeps increasing, which shows the Game state persists between
// frames without global variables.
#include <stdio.h>
#include <stdlib.h>
#include "map.h"
#include "raylib.h"
#if defined(PLATFORM_WEB)
#include <emscripten/emscripten.h>
#endif

#define SCREEN_WIDTH  800
#define SCREEN_HEIGHT 600

// [AI-assisted: Claude Code] Which screen the game is showing right now.
// One enum lets UpdateDrawFrame pick what to update/draw with a single switch.
// Checked: TODO
typedef enum {
    STATE_MENU,       // player enters the map size (step 2)
    STATE_PLAYING,    // the snake is moving
    STATE_GAMEOVER    // win/lose message + restart prompt
} GameState;

// All game state lives here (no global variables).
// [AI-assisted: Claude Code] Added `state` and `map`; the Game struct is the
// only thing we pass around, so every function can reach everything through it.
// Checked: TODO
typedef struct {
    GameState state;
    Map *map;         // NULL until a map has been created
    int frameCount;   // placeholder: will be replaced by snake, score...
} Game;

// [AI-assisted: Claude Code] Allocate a Game and its map. Returns NULL on
// failure and frees whatever was already allocated, so main() only has to
// check one pointer. The 20x15 map is temporary until the menu (step 2)
// lets the player choose the size.
// Checked: TODO
static Game *CreateGame(void)
{
    Game *game = malloc(sizeof(Game));
    if (game == NULL) {
        return NULL;
    }

    game->state = STATE_PLAYING;    // temporary: skip the menu for now
    game->frameCount = 0;
    game->map = CreateMap(20, 15);
    if (game->map == NULL) {
        free(game);                 // map failed, so undo the Game allocation
        return NULL;
    }
    return game;
}

// [AI-assisted: Claude Code] Free everything CreateGame allocated, in
// reverse order: the map first (it is owned by game), then game itself.
// Checked: TODO
static void DestroyGame(Game *game)
{
    if (game == NULL) {
        return;
    }
    FreeMap(game->map);   // FreeMap already ignores NULL
    free(game);
}

// [AI-assisted: Claude Code] Draw the map as a grid of squares, scaled to fit
// the window and centered. Cell size is an int, so we take the smaller of the
// two fits (width-wise and height-wise) to keep the cells square.
// Checked: TODO
static void DrawMap(const Map *map)
{
    int cellSize = SCREEN_WIDTH / map->width;
    if (SCREEN_HEIGHT / map->height < cellSize) {
        cellSize = SCREEN_HEIGHT / map->height;
    }
    int offsetX = (SCREEN_WIDTH - cellSize * map->width) / 2;
    int offsetY = (SCREEN_HEIGHT - cellSize * map->height) / 2;

    for (int y = 0; y < map->height; y++) {
        for (int x = 0; x < map->width; x++) {
            // cells[y][x]: row first, then column (see map.h)
            Color color = DARKGRAY;
            if (map->cells[y][x] == CELL_FOOD) {
                color = RED;
            }
            DrawRectangleLines(offsetX + x * cellSize, offsetY + y * cellSize,
                               cellSize, cellSize, color);
        }
    }
}

// Runs once per frame: read input -> update -> draw.
// [AI-assisted: Claude Code] The switch sends each state to its own drawing
// code. Only PLAYING does something real yet; the others are placeholders.
// Checked: TODO
static void UpdateDrawFrame(void *arg)
{
    Game *game = (Game *)arg;
    game->frameCount++;

    BeginDrawing();
    ClearBackground(BLACK);
    switch (game->state) {
    case STATE_MENU:
        DrawText("MENU (todo)", 20, 20, 20, GREEN);
        break;
    case STATE_PLAYING:
        DrawMap(game->map);
        break;
    case STATE_GAMEOVER:
        DrawText("GAME OVER (todo)", 20, 20, 20, GREEN);
        break;
    }
    EndDrawing();
}

int main(void)
{
    Game *game = CreateGame();
    if (game == NULL) {
        printf("Failed to create the game\n");
        return 1;
    }

    InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, "Snake");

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
    DestroyGame(game);
    return 0;
}
