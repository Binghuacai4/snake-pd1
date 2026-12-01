// [AI-assisted: Claude] Main loop skeleton that works on both desktop and web.
// Checked: built and ran on desktop (gcc) and web (Emscripten); the frame
// counter keeps increasing, which shows the Game state persists between
// frames without global variables.
#include <stdio.h>
#include <stdlib.h>
#include "map.h"
#include "snake.h"
#include "raylib.h"
#if defined(PLATFORM_WEB)
#include <emscripten/emscripten.h>
#endif

#define SCREEN_WIDTH  800
#define SCREEN_HEIGHT 600
#define INPUT_MAX_DIGITS 2   // map size is at most 40, so 2 digits is enough
#define MOVE_INTERVAL 0.2f   // seconds per snake step (0.2 = 5 cells per second)

// [AI-assisted: Claude Code] Which screen the game is showing right now.
// One enum lets UpdateDrawFrame pick what to update/draw with a single switch.
// Checked: the program starts on the menu and switches to the map screen
// after a valid size is entered.
typedef enum {
    STATE_MENU,       // player enters the map size (step 2)
    STATE_PLAYING,    // the snake is moving
    STATE_GAMEOVER    // win/lose message + restart prompt
} GameState;

// All game state lives here (no global variables).
// [AI-assisted: Claude Code] Added `state` and `map`; the Game struct is the
// only thing we pass around, so every function can reach everything through it.
// Checked: typed digits show up in the active field and the game state
// changes after Enter; no crash in normal use.
typedef struct {
    GameState state;
    Map *map;         // NULL until a map has been created
    Snake *snake;     // NULL until the game starts (created after the map)
    // [AI-assisted: Claude Code] Direction: (dirX, dirY) is where the snake went
    // on its last step; (nextDirX, nextDirY) is what the player asked for since.
    // Keeping both stops a fast "right then left" from reversing into itself.
    // Checked: TODO
    int dirX;
    int dirY;
    int nextDirX;
    int nextDirY;
    float moveTimer;  // seconds collected since the last snake step
    int waitingForInput;   // 1 = snake stands still until the first valid key
    // [AI-assisted: Claude Code] Menu input. Two text fields (0 = width,
    // 1 = height), each a tiny char buffer. We keep the typed text as a string
    // and only convert it to a number when the player presses Enter.
    // Checked: typed digits show up in the active field and the game state
    // changes after Enter; no crash in normal use.
    char inputText[2][INPUT_MAX_DIGITS + 1];   // +1 for the '\0' terminator
    int inputLen[2];                           // digits typed so far
    int activeField;                           // which field is being typed
    int showError;                             // 1 = last size was invalid
    int frameCount;   // placeholder: will be replaced by snake, score...
} Game;

// [AI-assisted: Claude Code] Empty both input fields and go back to the first
// one. Used at startup and after an invalid size, so the player starts clean.
// Checked: after an invalid size (e.g. 3 and 8), both fields are cleared
// and typing starts again from the width field.
static void ResetInput(Game *game)
{
    for (int i = 0; i < 2; i++) {
        game->inputText[i][0] = '\0';   // an empty string
        game->inputLen[i] = 0;
    }
    game->activeField = 0;
}

// [AI-assisted: Claude Code] Allocate a Game that starts on the menu. The map
// is NOT created here any more: we do not know its size until the player
// types it. Returns NULL if malloc fails.
// Checked: the game starts on the menu with no map; no crash at startup.
static Game *CreateGame(void)
{
    Game *game = malloc(sizeof(Game));
    if (game == NULL) {
        return NULL;
    }

    game->state = STATE_MENU;
    game->map = NULL;               // no map yet; DestroyGame handles NULL
    game->snake = NULL;             // no snake yet either
    game->showError = 0;
    game->frameCount = 0;
    ResetInput(game);
    return game;
}

// [AI-assisted: Claude Code] Free everything CreateGame allocated, in
// reverse order: the map first (it is owned by game), then game itself.
// Checked: closing the window exits normally without crashing.
static void DestroyGame(Game *game)
{
    if (game == NULL) {
        return;
    }
    FreeSnake(game->snake);   // created last, so freed first
    FreeMap(game->map);       // FreeMap already ignores NULL
    free(game);
}

// [AI-assisted: Claude Code] Work out how big one cell is and where the grid
// starts on screen. DrawMap and DrawSnake both need the same numbers, so they
// share this function instead of copying the math. The three results come back
// through pointers because a C function can only return one value.
// Checked: 12x8 gives cell 66 and offset (4, 36); 40x5 gives cell 20 and
// offset (0, 250); 5x5 gives cell 120 and offset (100, 0). All match a hand
// calculation, and the map is still drawn centered with square cells.
static void GetMapLayout(const Map *map, int *cellSize, int *offsetX, int *offsetY)
{
    *cellSize = SCREEN_WIDTH / map->width;
    if (SCREEN_HEIGHT / map->height < *cellSize) {
        *cellSize = SCREEN_HEIGHT / map->height;
    }
    *offsetX = (SCREEN_WIDTH - *cellSize * map->width) / 2;
    *offsetY = (SCREEN_HEIGHT - *cellSize * map->height) / 2;
}

// [AI-assisted: Claude Code] Draw the map as a grid of squares, scaled to fit
// the window and centered. Cell size is an int, so we take the smaller of the
// two fits (width-wise and height-wise) to keep the cells square.
// Checked: maps of different sizes (e.g. 12x8) are drawn as square cells
// centered in the window.
static void DrawMap(const Map *map)
{
    int cellSize;
    int offsetX;
    int offsetY;
    GetMapLayout(map, &cellSize, &offsetX, &offsetY);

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

// [AI-assisted: Claude Code] Draw every snake segment as a filled square.
// Segment i sits at body[(head + i) % capacity]; i = 0 is the head (lighter
// green so you can tell which end is which). This is the placeholder look;
// the sprites will replace the rectangles later.
// Checked: after entering a map size, the snake is visible in the middle of
// the map, drawn on top of the grid.
static void DrawSnake(const Map *map, const Snake *snake)
{
    int cellSize;
    int offsetX;
    int offsetY;
    GetMapLayout(map, &cellSize, &offsetX, &offsetY);

    for (int i = 0; i < snake->length; i++) {
        int index = (snake->head + i) % snake->capacity;
        Color color = GREEN;
        if (i == 0) {
            color = LIME;
        }
        DrawRectangle(offsetX + snake->body[index].x * cellSize,
                      offsetY + snake->body[index].y * cellSize,
                      cellSize, cellSize, color);
    }
}

// [AI-assisted: Claude Code] Turn the two typed strings into numbers and try
// to build the map. CreateMap already rejects sizes outside the allowed range
// (it returns NULL), so we reuse that check instead of repeating it here.
// Checked: 3 and 8 shows the red error and resets the fields; 12 and 8
// starts the game with a 12x8 map.
static void TryStartGame(Game *game)
{
    int width = atoi(game->inputText[0]);    // "12" -> 12, "" -> 0
    int height = atoi(game->inputText[1]);

    FreeSnake(game->snake);                  // safe when NULL; helps restarts
    game->snake = NULL;
    FreeMap(game->map);                      // safe when NULL; helps restarts
    game->map = CreateMap(width, height);
    if (game->map == NULL) {
        game->showError = 1;                 // invalid size: ask again
        ResetInput(game);
        return;
    }

    // [AI-assisted: Claude Code] The snake can never be longer than the number
    // of cells, so capacity = width * height. It starts with 3 segments,
    // head in the middle of the map, facing right.
    game->snake = CreateSnake(width * height);
    if (game->snake == NULL) {
        FreeMap(game->map);                  // undo the map, then ask again
        game->map = NULL;
        game->showError = 1;
        ResetInput(game);
        return;
    }
    PlaceSnake(game->snake, width / 2, height / 2, 3);
    game->dirX = 1;                          // starts moving right
    game->dirY = 0;
    game->nextDirX = 1;
    game->nextDirY = 0;
    game->moveTimer = 0.0f;
    game->waitingForInput = 1;               // wait for the player's first key

    game->showError = 0;
    game->state = STATE_PLAYING;
}

// [AI-assisted: Claude Code] Handle one frame of menu input: digits are
// appended to the active field, Backspace deletes one, Enter moves on to the
// height field and then starts the game. GetCharPressed() also works in the
// web build, which is why we do not use scanf.
// Checked: digits are accepted up to 2 characters, letters are ignored,
// Backspace deletes the last digit, and Enter moves to the next field.
static void UpdateMenu(Game *game)
{
    int field = game->activeField;

    // GetCharPressed returns one typed character per call, 0 when none left.
    int key = GetCharPressed();
    while (key > 0) {
        if (key >= '0' && key <= '9' && game->inputLen[field] < INPUT_MAX_DIGITS) {
            game->inputText[field][game->inputLen[field]] = (char)key;
            game->inputLen[field]++;
            game->inputText[field][game->inputLen[field]] = '\0';
        }
        key = GetCharPressed();
    }

    if (IsKeyPressed(KEY_BACKSPACE) == 1 && game->inputLen[field] > 0) {
        game->inputLen[field]--;
        game->inputText[field][game->inputLen[field]] = '\0';
    }

    if (IsKeyPressed(KEY_ENTER) == 1) {
        if (field == 0) {
            game->activeField = 1;           // width done, now type the height
        } else {
            TryStartGame(game);
        }
    }
}

// [AI-assisted: Claude Code] Draw the menu: two lines, with a "_" cursor after
// the field that is being typed, plus a red error line after a bad size.
// Checked: the "_" cursor appears after the active field, and the red
// error message appears after an invalid size.
static void DrawMenu(const Game *game)
{
    DrawText("Enter the map size, then press Enter", 100, 120, 28, GREEN);

    const char *labels[2] = { "Width : ", "Height: " };
    for (int i = 0; i < 2; i++) {
        const char *cursor = "";
        if (game->activeField == i) {
            cursor = "_";
        }
        DrawText(TextFormat("%s%s%s", labels[i], game->inputText[i], cursor),
                 100, 200 + i * 60, 32, WHITE);
    }

    if (game->showError == 1) {
        DrawText(TextFormat("Size must be %d to %d", MAP_MIN_SIZE, MAP_MAX_SIZE),
                 100, 360, 28, RED);
    }
}

// [AI-assisted: Claude Code] One frame of play: read WASD, and every
// MOVE_INTERVAL seconds move the snake one cell. The frame time is added to a
// timer; when it passes the interval we step once and subtract the interval
// (not reset to 0, so the speed stays steady). Hitting a wall or the snake's
// own body ends the game.
// Checked: TODO
static void UpdatePlaying(Game *game)
{
    // A turn is allowed unless it is the exact opposite of the last step.
    // `pressed` becomes 1 when a valid direction key was accepted this frame.
    int pressed = 0;
    if (IsKeyPressed(KEY_W) == 1 && game->dirY != 1) {
        game->nextDirX = 0;
        game->nextDirY = -1;
        pressed = 1;
    }
    if (IsKeyPressed(KEY_S) == 1 && game->dirY != -1) {
        game->nextDirX = 0;
        game->nextDirY = 1;
        pressed = 1;
    }
    if (IsKeyPressed(KEY_A) == 1 && game->dirX != 1) {
        game->nextDirX = -1;
        game->nextDirY = 0;
        pressed = 1;
    }
    if (IsKeyPressed(KEY_D) == 1 && game->dirX != -1) {
        game->nextDirX = 1;
        game->nextDirY = 0;
        pressed = 1;
    }

    // Before the first valid key the snake stands still and no time is saved.
    if (game->waitingForInput == 1) {
        if (pressed == 0) {
            return;
        }
        game->waitingForInput = 0;
        game->moveTimer = 0.0f;
    }

    game->moveTimer += GetFrameTime();
    if (game->moveTimer < MOVE_INTERVAL) {
        return;
    }
    game->moveTimer -= MOVE_INTERVAL;

    game->dirX = game->nextDirX;
    game->dirY = game->nextDirY;

    Snake *snake = game->snake;
    int newX = snake->body[snake->head].x + game->dirX;
    int newY = snake->body[snake->head].y + game->dirY;

    int outside = 0;
    if (newX < 0 || newX >= game->map->width || newY < 0 || newY >= game->map->height) {
        outside = 1;
    }
    if (outside == 1 || SnakeHitsSegment(snake, newX, newY, 0) == 1) {
        game->state = STATE_GAMEOVER;
        return;
    }

    MoveSnake(snake, game->dirX, game->dirY, 0);
}

// [AI-assisted: Claude Code] On the game over screen, Enter goes back to the
// menu so the player can type a new size and play again.
// Checked: TODO
static void UpdateGameOver(Game *game)
{
    if (IsKeyPressed(KEY_ENTER) == 1) {
        game->state = STATE_MENU;
        ResetInput(game);
    }
}

// Runs once per frame: read input -> update -> draw.
// [AI-assisted: Claude Code] The switch sends each state to its own update and
// drawing code. Update happens before BeginDrawing so input is handled first.
// Checked: the menu and map screens are each drawn in the right state;
// the game over screen is still a placeholder.
static void UpdateDrawFrame(void *arg)
{
    Game *game = (Game *)arg;
    game->frameCount++;

    if (game->state == STATE_MENU) {
        UpdateMenu(game);
    } else if (game->state == STATE_PLAYING) {
        UpdatePlaying(game);
    } else if (game->state == STATE_GAMEOVER) {
        UpdateGameOver(game);
    }

    BeginDrawing();
    ClearBackground(BLACK);
    switch (game->state) {
    case STATE_MENU:
        DrawMenu(game);
        break;
    case STATE_PLAYING:
        DrawMap(game->map);
        DrawSnake(game->map, game->snake);
        if (game->waitingForInput == 1) {
            DrawText("Press W / A / S / D to start", 20, 20, 24, WHITE);
        }
        break;
    case STATE_GAMEOVER:
        DrawMap(game->map);       // keep the final position visible
        DrawSnake(game->map, game->snake);
        DrawText("GAME OVER", 20, 20, 40, RED);
        DrawText("Press Enter to play again", 20, 70, 24, WHITE);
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
