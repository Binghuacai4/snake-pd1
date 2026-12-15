// [AI-assisted: Claude] Main loop skeleton that works on both desktop and web.
// Checked: built and ran on desktop (gcc) and web (Emscripten); the frame
// counter keeps increasing, which shows the Game state persists between
// frames without global variables.
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "map.h"
#include "snake.h"
#include "booster.h"
#include "obstacle.h"
#include "skin.h"
#include "save.h"
#include "audio.h"
#include "ui.h"
#include "raylib.h"
#if defined(PLATFORM_WEB)
#include <emscripten/emscripten.h>
#endif

#define INPUT_MAX_DIGITS 2   // map size is at most 40, so 2 digits is enough
#define MOVE_INTERVAL 0.2f   // seconds per snake step (0.2 = 5 cells per second)
#define HUD_HEIGHT 40        // strip at the top of the window for lives / messages
#define WIN_SCORE 5000       // reaching this score in one round wins the game
#define HUD_FONT_SIZE FONT_SMALL   // text size of the top strip
#define BOARD_MARGIN 6       // free pixels above and below the grid

// [AI-assisted: Claude Code] Which screen the game is showing right now.
// One enum lets UpdateDrawFrame pick what to update/draw with a single switch.
// Checked: in play, the game opens on the main screen and moves through the
// skin screen, size menu, play and game over screens as expected.
typedef enum {
    STATE_TITLE,      // main screen: Start / Items / Skin / Exit
    STATE_ITEMS,      // what the apple, the stars and the stone do
    STATE_SKIN,       // pick the snake color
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
    // Checked: in play, WASD turns the snake, and pressing the opposite key
    // does not make it reverse into its own body.
    int dirX;
    int dirY;
    int nextDirX;
    int nextDirY;
    float moveTimer;  // seconds collected since the last snake step
    Point prevTail;   // where the tail was before the last step (for smooth drawing)
    int animate;      // 1 = a step happened since start/crash, so slide between cells
    int waitingForInput;   // 1 = snake stands still until the first valid key
    int won;               // 1 = the snake filled the whole map (no room for food)
    BoosterState boosters; // lives and booster timers (see booster.h)
    int score;             // points collected in this round
    // [AI-assisted: Claude Code] Main screen state: which button is highlighted,
    // which skin is equipped (an index for GetSkin; always an unlocked one),
    // which skin the skin screen is currently showing (skinPreview, may be
    // locked), and a flag the main loop checks so Exit can end the program.
    // Checked: in play, the highlight moves between buttons, the chosen skin
    // is used for the snake, and Exit closes the program.
    int titleSelected;
    int skinIndex;
    int skinPreview;
    int shouldExit;
    // [AI-assisted: Claude Code] Progress that survives between runs: the total
    // of all finished rounds (loaded from / saved to a file), and how many skins
    // the round that just ended unlocked (for the game over message).
    // Checked: in play, the total score is still there after closing and
    // reopening the game, and the "New skin unlocked" message appears when a
    // round crosses a threshold.
    int totalScore;
    int newUnlocks;
    GameAudio audio;       // sound effects (loaded in main, after the window exists)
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

    game->state = STATE_TITLE;      // the game opens on the main screen
    game->titleSelected = 0;        // "Start" is highlighted first
    game->skinIndex = 0;            // classic green
    game->skinPreview = 0;
    game->shouldExit = 0;
    game->totalScore = LoadTotalScore();   // 0 on the very first run
    game->newUnlocks = 0;
    game->audio.ready = 0;          // sounds are loaded later, after InitWindow
    game->audio.muted = 0;
    game->audio.musicReady = 0;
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
// The top HUD_HEIGHT pixels are kept free for the HUD, so the grid is centered
// in the rest of the window.
// BOARD_MARGIN keeps a little free space on all four sides of the grid, so its
// border (drawn 3 px outside the cells) is never cut off by the window edge,
// even when the map fills the whole width or height.
// Checked: 12x8 gives cell 65 and offset (10, 60); 40x5 gives cell 19 and
// offset (20, 272); 5x5 gives cell 109 and offset (127, 47); 40x40 gives cell
// 13 and offset (140, 60). For all 1296 legal sizes (5 to 40 each way) the
// grid and its border stay inside the window and below the HUD strip, and the
// left and right gaps differ by at most 1 px.
static void GetMapLayout(const Map *map, int *cellSize, int *offsetX, int *offsetY)
{
    int usableWidth = SCREEN_WIDTH - 2 * BOARD_MARGIN;
    int usableHeight = SCREEN_HEIGHT - HUD_HEIGHT - 2 * BOARD_MARGIN;

    *cellSize = usableWidth / map->width;
    if (usableHeight / map->height < *cellSize) {
        *cellSize = usableHeight / map->height;
    }
    *offsetX = BOARD_MARGIN + (usableWidth - *cellSize * map->width) / 2;
    *offsetY = HUD_HEIGHT + BOARD_MARGIN + (usableHeight - *cellSize * map->height) / 2;
}

// [AI-assisted: Claude Code] The main color of a booster's star, and the darker
// color of its shaded side. Each booster has its own: yellow for Speed, cyan for
// Size Reducer, pink for Extra Life.
// Checked: screenshots show a yellow, a cyan and a pink star on the map, in the
// items list and in the HUD message; each is clearly different from the others.
static Color BoosterStarColor(BoosterType type)
{
    switch (type) {
    case BOOSTER_SIZE_REDUCER:
        return (Color){ 60, 220, 255, 255 };
    case BOOSTER_EXTRA_LIFE:
        return (Color){ 255, 90, 170, 255 };
    default:
        return (Color){ 255, 215, 50, 255 };
    }
}

static Color BoosterStarDark(BoosterType type)
{
    return ColorBrightness(BoosterStarColor(type), -0.4f);
}

// [AI-assisted: Claude Code] Draw the map: a two-tone checkerboard floor with a
// border, then whatever sits on each cell (apple, gem or stone). Scaled to fit
// the window and centered; cell size is an int, so we take the smaller of the
// two fits (width-wise and height-wise) to keep the cells square.
// Checked: rendered offscreen and looked at on 5x5, 12x8 and 40x40: the
// checkerboard floor and the full border are visible, nothing is cut off.
static void DrawMap(const Map *map)
{
    int cellSize;
    int offsetX;
    int offsetY;
    GetMapLayout(map, &cellSize, &offsetX, &offsetY);

    const Color floorA = { 20, 30, 24, 255 };
    const Color floorB = { 26, 38, 30, 255 };

    for (int y = 0; y < map->height; y++) {
        for (int x = 0; x < map->width; x++) {
            int px = offsetX + x * cellSize;
            int py = offsetY + y * cellSize;

            // (x + y) % 2 flips every cell, which gives the checkerboard.
            Color floor = floorA;
            if ((x + y) % 2 == 1) {
                floor = floorB;
            }
            DrawRectangle(px, py, cellSize, cellSize, floor);

            // cells[y][x]: row first, then column (see map.h)
            if (map->cells[y][x] == CELL_FOOD) {
                DrawApple(px, py, cellSize);
            } else if (IsBoosterCell(map->cells[y][x]) == 1) {
                BoosterType type = CellToBooster(map->cells[y][x]);
                DrawStar(px, py, cellSize, BoosterStarColor(type), BoosterStarDark(type));
            } else if (map->cells[y][x] == CELL_OBSTACLE) {
                DrawStone(px, py, cellSize);
            }
        }
    }

    Rectangle border = { offsetX - 3, offsetY - 3, map->width * cellSize + 6, map->height * cellSize + 6 };
    DrawRectangleLinesEx(border, 3, (Color){ 70, 110, 80, 255 });
}

// [AI-assisted: Claude Code] Draw the snake as pixel-art tiles. Segment i sits at
// body[(head + i) % capacity]; i = 0 is the head, drawn in the skin's head color
// with two square eyes that look in the direction of travel (found from where
// the second segment is). Every second body segment is a little darker to give a
// striped look, and the last segment is smaller so the tail tapers.
// Checked: screenshots on 5 x 5, 12 x 8 and 40 x 40 maps in three skins: shaded square
// tiles with a light top and dark bottom, a smaller tail, and square eyes that look
// left when the snake travels left. Still readable at 13 pixels per cell.
// Smooth movement: the game logic still moves in whole cells, but each segment is
// DRAWN part-way between its old cell and its new one. Segment i came from where
// segment i + 1 is now (the body shifts one place per step); only the tail needs
// the saved prevTail. t goes 0 -> 1 between two steps (1 = no animation).
static void DrawSnake(const Map *map, const Snake *snake, Skin skin, Point prevTail, float t)
{
    int cellSize;
    int offsetX;
    int offsetY;
    GetMapLayout(map, &cellSize, &offsetX, &offsetY);

    float pad = cellSize / 16.0f;
    if (pad < 1.0f) {
        pad = 1.0f;
    }

    // Draw from the tail to the head so the head ends up on top.
    for (int i = snake->length - 1; i >= 0; i--) {
        Point cell = snake->body[(snake->head + i) % snake->capacity];
        float inset = pad;
        if (i == snake->length - 1 && snake->length > 1) {
            inset = pad * 3.0f;                       // tapered tail
        }
        Point from = prevTail;
        if (i < snake->length - 1) {
            from = snake->body[(snake->head + i + 1) % snake->capacity];
        }
        float drawX = from.x + (cell.x - from.x) * t;
        float drawY = from.y + (cell.y - from.y) * t;
        Rectangle tile = { offsetX + drawX * cellSize + inset, offsetY + drawY * cellSize + inset,
                           cellSize - 2 * inset, cellSize - 2 * inset };

        Color color = skin.body;
        if (i == 0) {
            color = skin.head;
        } else if (i % 2 == 1) {
            color = ColorBrightness(skin.body, -0.12f);
        }
        DrawPixelTile(tile, color);
    }

    // Eyes: the direction is head cell minus the next segment's cell.
    Point head = snake->body[snake->head];
    float dirX = 1.0f;
    float dirY = 0.0f;
    if (snake->length > 1) {
        Point next = snake->body[(snake->head + 1) % snake->capacity];
        dirX = (float)(head.x - next.x);
        dirY = (float)(head.y - next.y);
    }
    Point headFrom = prevTail;
    if (snake->length > 1) {
        headFrom = snake->body[(snake->head + 1) % snake->capacity];
    }
    float headDrawX = headFrom.x + (head.x - headFrom.x) * t;
    float headDrawY = headFrom.y + (head.y - headFrom.y) * t;
    DrawSnakeEyes(offsetX + headDrawX * cellSize + cellSize / 2.0f,
                  offsetY + headDrawY * cellSize + cellSize / 2.0f,
                  dirX, dirY, (float)cellSize);
}

// [AI-assisted: Claude Code] Put one food on a random empty cell that is not
// under the snake. We first COUNT the valid cells, then pick the n-th one, so
// it always finishes (guessing random cells could loop forever on a nearly full
// map). Returns 1 on success, 0 if there is no free cell left.
// With a small chance (BOOSTER_SPAWN_PERCENT) the new item is a booster food
// instead of a normal food; both make the snake grow when eaten.
// Checked: on a 5x5 map with a 3-segment snake, 1000 spawns always gave
// exactly one item, never under the snake, all 22 free cells were used, and
// about 22 % were booster foods; on a completely full map it returns 0.
static int SpawnFood(Map *map, const Snake *snake)
{
    // A star's booster is decided right here with rand(), so its color shows
    // the player what it will give.
    CellType item = CELL_FOOD;
    if (RollBoosterSpawn() == 1) {
        item = BoosterToCell(RollBoosterType());
    }

    int candidates = 0;
    for (int y = 0; y < map->height; y++) {
        for (int x = 0; x < map->width; x++) {
            if (map->cells[y][x] == CELL_EMPTY &&
                SnakeHitsSegment(snake, x, y, 1) == 0) {
                candidates++;
            }
        }
    }
    if (candidates == 0) {
        return 0;
    }

    int pick = rand() % candidates;   // which valid cell to use, 0-based
    for (int y = 0; y < map->height; y++) {
        for (int x = 0; x < map->width; x++) {
            if (map->cells[y][x] == CELL_EMPTY &&
                SnakeHitsSegment(snake, x, y, 1) == 0) {
                if (pick == 0) {
                    map->cells[y][x] = item;
                    return 1;
                }
                pick--;
            }
        }
    }
    return 0;
}

// [AI-assisted: Claude Code] How many food items (normal or booster) are on the
// map right now.
// Checked: the count is 1 after FillFood(1) and 3 after FillFood(3) in the
// test, and it matches what is drawn in the game.
static int CountFoodOnMap(const Map *map)
{
    int count = 0;
    for (int y = 0; y < map->height; y++) {
        for (int x = 0; x < map->width; x++) {
            if (map->cells[y][x] == CELL_FOOD || IsBoosterCell(map->cells[y][x]) == 1) {
                count++;
            }
        }
    }
    return count;
}

// [AI-assisted: Claude Code] Spawn food until the map holds `target` items.
// Existing items are never removed, so if there are already more than target
// (Speed Booster just ended) nothing happens. Stops early if the map is full.
// Checked: the test tops up to 1 and then 3 items, never removes any, never
// puts food under the snake, and with only 2 free cells and target 5 it stops
// at 2 without looping forever; in play, 3 foods appear during Speed.
static void FillFood(Map *map, const Snake *snake, int target)
{
    int count = CountFoodOnMap(map);
    while (count < target) {
        if (SpawnFood(map, snake) == 0) {
            return;
        }
        count++;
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
    game->prevTail = game->snake->body[(game->snake->head + game->snake->length - 1) % game->snake->capacity];
    game->waitingForInput = 1;               // wait for the player's first key
    game->animate = 0;
    game->won = 0;
    ResetBoosters(&game->boosters);          // one life, no effects
    game->score = 0;
    // Obstacles go in before the first food, so food never lands on one.
    PlaceObstacles(game->map, game->snake, GetObstacleCount(game->map));
    FillFood(game->map, game->snake, GetTargetFoodCount(&game->boosters));   // first food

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
    // Esc goes back to the main screen.
    if (IsKeyPressed(KEY_ESCAPE) == 1) {
        game->state = STATE_TITLE;
        return;
    }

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

// [AI-assisted: Claude Code] The map size screen: a heading, a panel with the
// two input boxes (the active one glows and has a blinking underscore cursor),
// and a live preview of the board the typed size would make. The preview keeps
// the real width : height proportion, and shows a "?" until both numbers are
// valid. A red banner explains a rejected size.
// Checked: screenshots of an empty form, 12 x 8, 40 x 40 and a rejected size show the
// glowing active box, the underscore cursor, the board preview and the banner. In real
// Chrome, clicking "Play again" opened this screen and typing 10 + Enter moved the
// cursor to Height with the preview still at "?".
static void DrawMenu(const Game *game)
{
    Skin skin = GetSkin(game->skinIndex);
    float time = (float)GetTime();

    DrawMenuBackground();
    DrawShadowTitle("MAP SIZE", 26, FONT_HEADING, skin.head);
    DrawAccentLine(108, 220, skin.body);
    DrawCenteredText(TextFormat("Choose a width and a height from %d to %d", MAP_MIN_SIZE, MAP_MAX_SIZE),
                     128, FONT_SMALL, UI_TEXT_SOFT);

    DrawPanel((Rectangle){ 100, 175, 600, 250 });

    const char *labels[2] = { "Width", "Height" };
    for (int i = 0; i < 2; i++) {
        float y = 210.0f + i * 90.0f;
        Rectangle box = { 270, y, 150, 56 };

        DrawText(labels[i], 140, (int)y + 13, FONT_MEDIUM, UI_TEXT_SOFT);

        if (game->activeField == i) {
            DrawChamferRect((Rectangle){ box.x - 6, box.y - 6, box.width + 12, box.height + 12 },
                            10, Fade(skin.head, 0.28f));
            DrawChamferRect(box, 6, skin.head);
        } else {
            DrawChamferRect(box, 6, UI_BORDER);
        }
        DrawChamferRect((Rectangle){ box.x + 3, box.y + 3, box.width - 6, box.height - 6 }, 4,
                        (Color){ 10, 16, 13, 255 });

        const char *digits = game->inputText[i];
        DrawText(digits, (int)box.x + 16, (int)box.y + 13, FONT_MEDIUM, WHITE);
        if (game->inputLen[i] == 0 && game->activeField != i) {
            DrawText("5 - 40", (int)box.x + 16, (int)box.y + 18, FONT_SMALL, UI_TEXT_DIM);
        }
        // Blinking underscore cursor: it is shown during every second half-second.
        if (game->activeField == i && ((int)(time * 2.0f)) % 2 == 0) {
            DrawRectangle((int)box.x + 16 + MeasureText(digits, FONT_MEDIUM) + 4, (int)box.y + 40, 16, 4,
                          skin.head);
        }
    }

    // Live preview of the board, drawn with whole-pixel cells so it stays sharp.
    int width = atoi(game->inputText[0]);
    int height = atoi(game->inputText[1]);
    Rectangle area = { 470, 200, 200, 160 };
    int valid = 0;
    if (width >= MAP_MIN_SIZE && width <= MAP_MAX_SIZE && height >= MAP_MIN_SIZE && height <= MAP_MAX_SIZE) {
        valid = 1;
    }

    if (valid == 1) {
        int cell = (int)fminf(area.width / width, area.height / height);
        if (cell < 1) {
            cell = 1;
        }
        int boardX = (int)area.x + ((int)area.width - cell * width) / 2;
        int boardY = (int)area.y + ((int)area.height - cell * height) / 2;
        for (int y = 0; y < height; y++) {
            for (int x = 0; x < width; x++) {
                // Lighter than the real floor, so the little board is easy to see.
                Color floor = (Color){ 45, 70, 52, 255 };
                if ((x + y) % 2 == 1) {
                    floor = (Color){ 58, 90, 66, 255 };
                }
                DrawRectangle(boardX + x * cell, boardY + y * cell, cell, cell, floor);
            }
        }
        DrawRectangleLinesEx((Rectangle){ boardX - 4.0f, boardY - 4.0f, cell * width + 8.0f, cell * height + 8.0f },
                             4, skin.body);
        const char *caption = TextFormat("%d x %d", width, height);
        DrawText(caption, (int)area.x + ((int)area.width - MeasureText(caption, FONT_SMALL)) / 2, 374,
                 FONT_SMALL, UI_TEXT_SOFT);
    } else {
        DrawRectangleLinesEx(area, 4, (Color){ 40, 58, 48, 255 });
        DrawText("?", (int)area.x + ((int)area.width - MeasureText("?", 80)) / 2, (int)area.y + 40, 80,
                 (Color){ 55, 75, 62, 255 });
        DrawText("Preview", (int)area.x + ((int)area.width - MeasureText("Preview", FONT_SMALL)) / 2, 374,
                 FONT_SMALL, UI_TEXT_DIM);
    }

    if (game->showError == 1) {
        Rectangle banner = { 200, 445, 400, 46 };
        DrawChamferRect(banner, 6, (Color){ 200, 70, 70, 255 });
        DrawChamferRect((Rectangle){ banner.x + 3, banner.y + 3, banner.width - 6, banner.height - 6 }, 4,
                        (Color){ 44, 14, 18, 255 });
        DrawCenteredText(TextFormat("Size must be %d to %d", MAP_MIN_SIZE, MAP_MAX_SIZE), 453, FONT_MEDIUM,
                         (Color){ 240, 110, 110, 255 });
    }

    DrawCenteredText("Enter: next / start      Backspace: delete      Esc: back", 545, FONT_SMALL, UI_TEXT_DIM);
}

// [AI-assisted: Claude Code] The round is over (death or win): switch to the game
// over screen, add this round's score to the saved total, write it to the file,
// and remember how many skins that just unlocked.
// Checked: 80 + 40 gives a total of 120, writes 120 to the file and reports 1
// new skin; a later round with nothing new reports 0; a 1300-point round that
// crosses four thresholds reports 4.
static void EndRound(Game *game)
{
    int before = CountUnlockedSkins(game->totalScore);
    game->totalScore += game->score;
    SaveTotalScore(game->totalScore);
    game->newUnlocks = CountUnlockedSkins(game->totalScore) - before;
    game->state = STATE_GAMEOVER;
}

// [AI-assisted: Claude Code] Win check: if this round's score has reached
// WIN_SCORE, mark the round as won and end it. Returns 1 if the round ended,
// so the caller can stop updating.
// Checked: scores 4900 and 4999 do not win; exactly 5000 and an overshoot of
// 5200 do win, bank the score into the saved total and show the game over
// screen with won = 1; a round that ends by crashing is not marked as won.
static int CheckWin(Game *game)
{
    if (game->score >= WIN_SCORE) {
        game->won = 1;
        PlayEffect(&game->audio, SOUND_WIN);
        EndRound(game);
        return 1;
    }
    return 0;
}

// [AI-assisted: Claude Code] The snake hit a wall or itself. With an extra life
// the player loses one life and the snake stands still until a key is pressed;
// with no extra life the game ends.
// Checked: in play, with Extra Life a crash costs one life and the snake waits
// for a key; with one life left a crash shows GAME OVER.
static void HandleCrash(Game *game)
{
    PlayEffect(&game->audio, SOUND_CRASH);
    if (game->boosters.lives > 1) {
        game->boosters.lives--;
        game->waitingForInput = 1;
        game->animate = 0;
    } else {
        EndRound(game);
    }
}

// [AI-assisted: Claude Code] One frame of play: read WASD, and every step
// interval move the snake one cell. The frame time is added to a timer; when
// it passes the interval we step once and subtract the interval (not reset to
// 0, so the speed stays steady). The interval comes from the booster system,
// so Speed Booster makes it shorter. Eating a food grows the snake; eating a
// booster food also applies a random booster.
// Checked: in play, the snake waits for the first WASD key, moves at a steady
// speed, grows and scores when it eats, and the three boosters (faster, shorter,
// extra life) work; the snake never reverses into itself.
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

    UpdateBoosters(&game->boosters, GetFrameTime());
    float interval = GetStepInterval(&game->boosters, MOVE_INTERVAL);

    game->moveTimer += GetFrameTime();
    if (game->moveTimer < interval) {
        return;
    }
    game->moveTimer -= interval;

    game->dirX = game->nextDirX;
    game->dirY = game->nextDirY;

    Snake *snake = game->snake;
    int newX = snake->body[snake->head].x + game->dirX;
    int newY = snake->body[snake->head].y + game->dirY;

    int outside = 0;
    if (newX < 0 || newX >= game->map->width || newY < 0 || newY >= game->map->height) {
        outside = 1;
    }
    if (outside == 1) {
        HandleCrash(game);
        return;
    }

    // Food ahead means the snake grows: the tail stays, so the length is +1.
    CellType target = game->map->cells[newY][newX];
    if (target == CELL_OBSTACLE) {
        HandleCrash(game);       // an obstacle hurts like a wall
        return;
    }
    int grow = 0;
    if (target == CELL_FOOD || IsBoosterCell(target) == 1) {
        grow = 1;
    }
    if (SnakeHitsSegment(snake, newX, newY, grow) == 1) {
        HandleCrash(game);
        return;
    }

    // Remember the tail's old cell so DrawSnake can slide the tail out of it.
    game->prevTail = snake->body[(snake->head + snake->length - 1) % snake->capacity];
    MoveSnake(snake, game->dirX, game->dirY, grow);
    game->animate = 1;

    if (grow == 1) {
        game->map->cells[newY][newX] = CELL_EMPTY;       // food eaten
        // Score first: a Speed Booster picked up by THIS food only counts for
        // the next food.
        game->score += GetFoodScore(&game->boosters);
        if (CheckWin(game) == 1) {
            return;
        }
        if (IsBoosterCell(target) == 1) {
            ApplyBooster(&game->boosters, snake, CellToBooster(target));
            // Size Reducer may have cut the tail off: restart the tail from where it is now.
            game->prevTail = snake->body[(snake->head + snake->length - 1) % snake->capacity];
            PlayEffect(&game->audio, SOUND_BOOSTER);
        } else {
            PlayEffect(&game->audio, SOUND_EAT);
        }
        // Refill after applying the booster: starting Speed tops the map up to
        // 3 foods right away. If nothing could be placed, the map is full.
        FillFood(game->map, snake, GetTargetFoodCount(&game->boosters));
        if (CountFoodOnMap(game->map) == 0) {
            game->won = 1;                               // no room left: you win
            EndRound(game);
        }
    }
}

// ---- Game over screen ----

// [AI-assisted: Claude Code] The two buttons on the game over screen, side by
// side: 0 = Play again, 1 = Main screen. Used for drawing and for mouse clicks.
// Checked: the two buttons are side by side without overlapping, the pair is
// centered, and both sit inside the panel below the progress bar.
static Rectangle GetGameOverButton(int i)
{
    return (Rectangle){ 150.0f + i * 260.0f, 410.0f, 240.0f, 54.0f };
}

// [AI-assisted: Claude Code] On the game over screen, Enter (or clicking
// "Play again") goes to the size menu so the player can type a new size and
// play again; Esc (or clicking "Main screen") goes back to the main screen,
// where Exit lives.
// Checked: in real Chrome, clicking "Play again" with the mouse opened the map
// size screen. The Enter key, the Esc key and the "Main screen" click use the same
// code, but this run did not exercise them.
static void UpdateGameOver(Game *game)
{
    int again = IsKeyPressed(KEY_ENTER);
    int back = IsKeyPressed(KEY_ESCAPE);

    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) == 1) {
        Vector2 mouse = GetMousePosition();
        if (CheckCollisionPointRec(mouse, GetGameOverButton(0)) == 1) {
            again = 1;
        }
        if (CheckCollisionPointRec(mouse, GetGameOverButton(1)) == 1) {
            back = 1;
        }
    }

    if (again == 1) {
        PlayEffect(&game->audio, SOUND_CLICK);
        game->state = STATE_MENU;
        ResetInput(game);
    } else if (back == 1) {
        PlayEffect(&game->audio, SOUND_CLICK);
        game->state = STATE_TITLE;
    }
}

// [AI-assisted: Claude Code] The strip at the top. Left to right: lives as pixel
// hearts, the Speed Booster time left (with a small bar), then either the start
// prompt or a "Got: ..." message with a gem icon, and the score on the right.
// A thin bar along the bottom edge fills up as the score approaches WIN_SCORE.
// Checked: screenshots with speed + message, the start prompt, 3 lives and 8 lives. The
// measured gaps are 18 px (lives to speed), 17 px (speed to gem) and 82 px (message
// to the largest possible score, 5299).
static void DrawHud(const Game *game)
{
    Skin skin = GetSkin(game->skinIndex);

    DrawRectangle(0, 0, SCREEN_WIDTH, HUD_HEIGHT, (Color){ 8, 12, 10, 255 });

    // Goal bar: a dark track with the skin-colored fill on top of it.
    float fraction = (float)game->score / (float)WIN_SCORE;
    if (fraction > 1.0f) {
        fraction = 1.0f;
    }
    DrawRectangle(0, HUD_HEIGHT - 4, SCREEN_WIDTH, 4, (Color){ 30, 42, 34, 255 });
    DrawRectangle(0, HUD_HEIGHT - 4, (int)(SCREEN_WIDTH * fraction), 4, skin.head);

    // Lives: up to 4 hearts, otherwise one heart and a number (so a long row of
    // hearts can never run into the Speed Booster text next to it).
    int lives = game->boosters.lives;
    if (lives <= 4) {
        for (int i = 0; i < lives; i++) {
            DrawHeart(12.0f + i * 28.0f, 10.0f, 3.0f);
        }
    } else {
        DrawHeart(12.0f, 10.0f, 3.0f);
        DrawText(TextFormat("x %d", lives), 40, 9, HUD_FONT_SIZE, WHITE);
    }

    // Speed Booster: the time left and a bar that shrinks under the text.
    if (game->boosters.speedTimeLeft > 0.0f) {
        const char *speedText = TextFormat("SPEED %.1fs", game->boosters.speedTimeLeft);
        int speedWidth = MeasureText(speedText, HUD_FONT_SIZE);
        DrawText(speedText, 135, 6, HUD_FONT_SIZE, ORANGE);
        DrawRectangle(135, 28, (int)(speedWidth * game->boosters.speedTimeLeft / BOOSTER_SPEED_SECONDS), 4,
                      ORANGE);
    }

    // Score is right-aligned: measure the text to find where it must start.
    const char *scoreText = TextFormat("Score: %d / %d", game->score, WIN_SCORE);
    DrawText(scoreText, SCREEN_WIDTH - MeasureText(scoreText, HUD_FONT_SIZE) - 16, 9, HUD_FONT_SIZE, WHITE);

    if (game->waitingForInput == 1) {
        DrawText("Press WASD to move", 290, 9, HUD_FONT_SIZE, WHITE);
    } else if (game->boosters.messageTimeLeft > 0.0f) {
        BoosterType last = game->boosters.lastType;
        DrawStar(266, 6, 24, BoosterStarColor(last), BoosterStarDark(last));
        DrawText(TextFormat("Got: %s", BoosterName(last)), 296, 9, HUD_FONT_SIZE, BoosterStarColor(last));
    }
}

// ---- Main screen (Start / Items / Skin / Exit) ----

#define TITLE_BUTTON_WIDTH  300
#define TITLE_BUTTON_HEIGHT 48

// [AI-assisted: Claude Code] How many buttons the main screen shows: Start,
// Items, Skin and Exit. The web build has no Exit button: a game cannot close a
// browser tab.
// Checked: the desktop build reports 4 buttons; in real Chrome the web build shows 3
// (Start, Items, Skin) and no Exit.
static int GetTitleItemCount(void)
{
#if defined(PLATFORM_WEB)
    return 3;
#else
    return 4;
#endif
}

// [AI-assisted: Claude Code] Where button number i sits: centered, stacked
// downwards. Used for both drawing and mouse hit testing, so they always match.
// Checked: all four buttons are inside the window, exactly centered, do not overlap
// each other, and the last one ends at y = 492, above the hint text.
static Rectangle GetTitleButton(int i)
{
    Rectangle button;
    button.x = (SCREEN_WIDTH - TITLE_BUTTON_WIDTH) / 2;
    button.y = 270 + i * 58;
    button.width = TITLE_BUTTON_WIDTH;
    button.height = TITLE_BUTTON_HEIGHT;
    return button;
}

// [AI-assisted: Claude Code] Do what a main screen button says: 0 = Start (go to
// the size menu), 1 = Items, 2 = Skin, 3 = Exit (the main loop sees the flag).
// Checked: Start goes to the size menu and clears the error flag; Items opens the items
// screen; Skin opens the skin screen on the equipped skin; Exit sets the exit flag.
static void ActivateTitleItem(Game *game, int item)
{
    PlayEffect(&game->audio, SOUND_CLICK);
    if (item == 0) {
        game->state = STATE_MENU;
        ResetInput(game);
        game->showError = 0;
    } else if (item == 1) {
        game->state = STATE_ITEMS;
    } else if (item == 2) {
        game->skinPreview = game->skinIndex;   // open on the skin in use
        game->state = STATE_SKIN;
    } else {
        game->shouldExit = 1;
    }
}

// [AI-assisted: Claude Code] Keyboard (W/S or arrows, Enter) and mouse (hover to
// highlight, click to choose) both work. The mouse only moves the highlight
// when it actually moves, so it does not fight with the keyboard.
// Checked: in play, W/S, the arrow keys and Enter work, and so do hovering and
// clicking with the mouse.
static void UpdateTitle(Game *game)
{
    int count = GetTitleItemCount();

    if (IsKeyPressed(KEY_W) == 1 || IsKeyPressed(KEY_UP) == 1) {
        game->titleSelected = (game->titleSelected + count - 1) % count;
    }
    if (IsKeyPressed(KEY_S) == 1 || IsKeyPressed(KEY_DOWN) == 1) {
        game->titleSelected = (game->titleSelected + 1) % count;
    }

    Vector2 mouse = GetMousePosition();
    Vector2 moved = GetMouseDelta();
    for (int i = 0; i < count; i++) {
        if (CheckCollisionPointRec(mouse, GetTitleButton(i)) == 1) {
            if (moved.x != 0.0f || moved.y != 0.0f) {
                game->titleSelected = i;
            }
            if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) == 1) {
                ActivateTitleItem(game, i);
                return;
            }
        }
    }

    if (IsKeyPressed(KEY_ENTER) == 1 || IsKeyPressed(KEY_SPACE) == 1) {
        ActivateTitleItem(game, game->titleSelected);
    }
}

// [AI-assisted: Claude Code] A snake that crawls across the main screen from
// left to right, wraps around, and waves up and down. Every segment sits at
// x = (head position) - i * spacing and uses the same wave function of x, so
// the body follows the head's path. Its position comes from GetTime(), so it
// needs no stored state.
// Checked: screenshots two seconds apart show the snake in two places, waving, with
// shaded tiles and square eyes, in the classic green and pink skins; it passes behind
// the buttons without covering a label.
static void DrawTitleSnake(Skin skin)
{
    const int segments = 14;
    const float spacing = 22.0f;
    const float baseSize = 30.0f;
    const float baseY = 462.0f;

    float travel = SCREEN_WIDTH + segments * spacing + 40.0f;     // one lap, including off-screen parts
    float headX = fmodf((float)GetTime() * 120.0f, travel);

    // Tail first, so the head is drawn on top.
    for (int i = segments - 1; i >= 0; i--) {
        float x = headX - i * spacing;
        if (x < -baseSize || x > SCREEN_WIDTH + baseSize) {
            continue;
        }
        float size = baseSize * (1.0f - 0.45f * i / segments);    // thinner towards the tail
        float y = baseY + sinf(x * 0.03f) * 16.0f;

        Color color = skin.body;
        if (i == 0) {
            color = skin.head;
        } else if (i % 2 == 1) {
            color = ColorBrightness(skin.body, -0.12f);
        }
        DrawPixelTile((Rectangle){ x - size / 2.0f, y - size / 2.0f, size, size }, color);

        if (i == 0) {
            // Look along the wave: the slope of y gives the direction of travel.
            float slope = cosf(x * 0.03f) * 16.0f * 0.03f;
            DrawSnakeEyes(x, y, 1.0f, slope, size);
        }
    }
}

// [AI-assisted: Claude Code] The main screen. From back to front: checkerboard
// background, an apple and a star (it changes color every second) floating up and
// down, the title with a drop shadow, a tagline and the player's progress, the
// crawling snake, and the buttons (the highlighted one has a pixel arrow on each
// side that moves in and out), then the key hints. All colors come from the
// equipped skin.
// Checked: screenshots with each button highlighted in two skins, and the same screen
// in real Chrome (3 buttons, no Exit): the star in the corner changes color, the four
// buttons fit above the hints and nothing overlaps. The motion is seen only while the
// game runs.
static void DrawTitle(const Game *game)
{
    Skin skin = GetSkin(game->skinIndex);
    float time = (float)GetTime();

    DrawMenuBackground();

    // Decorations next to the title; each one bobs with a different phase.
    BoosterType shown = (BoosterType)(((int)time) % BOOSTER_COUNT);
    DrawApple(80, (int)(95 + sinf(time * 2.0f) * 8.0f), 80);
    DrawStar(640, (int)(100 + sinf(time * 2.0f + 1.5f) * 8.0f), 80, BoosterStarColor(shown), BoosterStarDark(shown));

    DrawShadowTitle("SNAKE", 70, FONT_TITLE, skin.head);
    DrawAccentLine(198, 260, skin.body);
    DrawCenteredText("Eat. Grow. Don't crash.", 214, FONT_SMALL, UI_TEXT_SOFT);
    DrawCenteredText(TextFormat("Total score %d     Skins unlocked %d / %d",
                                game->totalScore, CountUnlockedSkins(game->totalScore), GetSkinCount()),
                     242, FONT_SMALL, UI_TEXT_DIM);

    // The snake is drawn BEFORE the buttons, so it crawls behind them and never
    // covers a label.
    DrawTitleSnake(skin);

    const char *labels[4] = { "Start", "Items", "Skin", "Exit" };
    for (int i = 0; i < GetTitleItemCount(); i++) {
        Rectangle button = GetTitleButton(i);
        DrawUiButton(button, labels[i], FONT_MEDIUM, game->titleSelected == i, skin);

        if (game->titleSelected == i) {
            // Arrows on both sides that move in and out (whole pixels: 4 px steps).
            float bob = (float)((int)(time * 4.0f) % 2) * 4.0f;
            float arrowY = button.y + button.height / 2.0f - 14.0f;
            DrawArrow(button.x - 40 + bob, arrowY, 4.0f, 1, skin.head);
            DrawArrow(button.x + button.width + 24 - bob, arrowY, 4.0f, 0, skin.head);
        }
    }

    DrawCenteredText("W / S or arrows + Enter, or click", 530, FONT_SMALL, UI_TEXT_DIM);
    if (game->audio.muted == 1) {
        DrawCenteredText("M: sound is OFF", 560, FONT_SMALL, UI_TEXT_DIM);
    } else {
        DrawCenteredText("M: sound is ON", 560, FONT_SMALL, UI_TEXT_DIM);
    }
}

// ---- Skin screen ----

#define SKIN_PREVIEW_SEGMENTS 6    // length of the little snake on the skin screen
#define SKIN_PREVIEW_CELL     44   // size of one preview segment in pixels

// [AI-assisted: Claude Code] Rectangles for the "<" arrow, the ">" arrow and the
// Back button. which: 0 = left arrow, 1 = right arrow, 2 = Back.
// Checked: both arrows are outside the panel and the preview snake, Back is
// centered below the panel and above the hint line.
static Rectangle GetSkinButton(int which)
{
    if (which == 0) {
        return (Rectangle){ 70.0f, 282.0f, 64.0f, 64.0f };
    }
    if (which == 1) {
        return (Rectangle){ 666.0f, 282.0f, 64.0f, 64.0f };
    }
    return (Rectangle){ (SCREEN_WIDTH - 200) / 2.0f, 482.0f, 200.0f, 50.0f };
}

// [AI-assisted: Claude Code] Move the skin screen to the previous/next skin
// (step -1 or +1), wrapping around at both ends. Locked skins can be looked at.
// Checked: stepping back from the first skin lands on the last one, and six
// steps forward return to where it started.
static void StepSkin(Game *game, int step)
{
    int count = GetSkinCount();
    game->skinPreview = (game->skinPreview + step + count) % count;
    PlayEffect(&game->audio, SOUND_CLICK);
}

// [AI-assisted: Claude Code] Leave the skin screen. If the skin on display is
// unlocked it becomes the equipped skin; if it is still locked, the old skin
// stays equipped.
// Checked: with a total of 150, leaving on the unlocked Ocean Blue equips it;
// leaving on the locked Royal Purple keeps Ocean Blue; both go back to the
// main screen.
static void LeaveSkinScreen(Game *game)
{
    if (IsSkinUnlocked(game->skinPreview, game->totalScore) == 1) {
        game->skinIndex = game->skinPreview;
    }
    game->state = STATE_TITLE;
}

// [AI-assisted: Claude Code] A/D or Left/Right pick the previous/next skin,
// Enter or Esc goes back (equipping the shown skin when unlocked). The same
// three actions work with mouse clicks.
// Checked: in play, A/D and the arrow keys change the skin, clicking the arrows
// and Back works, and a locked skin is not equipped when leaving.
static void UpdateSkin(Game *game)
{
    if (IsKeyPressed(KEY_A) == 1 || IsKeyPressed(KEY_LEFT) == 1) {
        StepSkin(game, -1);
    }
    if (IsKeyPressed(KEY_D) == 1 || IsKeyPressed(KEY_RIGHT) == 1) {
        StepSkin(game, 1);
    }
    if (IsKeyPressed(KEY_ENTER) == 1 || IsKeyPressed(KEY_ESCAPE) == 1) {
        LeaveSkinScreen(game);
        return;
    }

    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) == 1) {
        Vector2 mouse = GetMousePosition();
        if (CheckCollisionPointRec(mouse, GetSkinButton(0)) == 1) {
            StepSkin(game, -1);
        }
        if (CheckCollisionPointRec(mouse, GetSkinButton(1)) == 1) {
            StepSkin(game, 1);
        }
        if (CheckCollisionPointRec(mouse, GetSkinButton(2)) == 1) {
            LeaveSkinScreen(game);
        }
    }
}

// [AI-assisted: Claude Code] The skin screen: a heading, a total score line, a
// panel with the skin's name, one square marker per skin (the shown one is
// bigger and framed, locked ones are dim), a little pixel snake wiggling in that
// skin's colors (gray and still when locked), and a status line. A locked skin
// shows a progress bar towards its unlock score. The arrows and Back are buttons
// that light up when the mouse is over them.
// Checked: screenshots of an equipped, an unlocked and a locked skin and the last skin
// show square markers, the shaded preview snake and the segmented progress bar. In real
// Chrome, hovering the right arrow lit it up and clicking it showed the next skin.
static void DrawSkinScreen(const Game *game)
{
    Skin equipped = GetSkin(game->skinIndex);
    Skin skin = GetSkin(game->skinPreview);
    int unlocked = IsSkinUnlocked(game->skinPreview, game->totalScore);
    float time = (float)GetTime();
    Vector2 mouse = GetMousePosition();

    DrawMenuBackground();
    DrawShadowTitle("SKINS", 26, FONT_HEADING, equipped.head);
    DrawAccentLine(108, 200, equipped.body);
    DrawCenteredText(TextFormat("Total score  %d", game->totalScore), 124, FONT_MEDIUM, UI_GOLD);

    DrawPanel((Rectangle){ 150, 170, 500, 270 });

    // A locked skin shows its name in gray.
    Color nameColor = skin.head;
    if (unlocked == 0) {
        nameColor = GRAY;
    }
    DrawCenteredText(skin.name, 184, FONT_LARGE, nameColor);

    // One square marker per skin, in a row; the marker of the shown skin is
    // bigger with a white frame, and locked skins are dim.
    int count = GetSkinCount();
    for (int i = 0; i < count; i++) {
        int centerX = (int)(SCREEN_WIDTH / 2.0f + (i - (count - 1) / 2.0f) * 28.0f);
        Color markerColor = (Color){ 60, 70, 62, 255 };
        if (IsSkinUnlocked(i, game->totalScore) == 1) {
            markerColor = GetSkin(i).body;
        }
        if (i == game->skinPreview) {
            DrawRectangle(centerX - 8, 238, 16, 16, markerColor);
            DrawRectangleLinesEx((Rectangle){ centerX - 12.0f, 234.0f, 24.0f, 24.0f }, 2, WHITE);
        } else {
            DrawRectangle(centerX - 4, 242, 8, 8, markerColor);
        }
    }

    // Preview snake: the tail on the left, the head on the right (facing right).
    // An unlocked snake wiggles in whole-pixel steps; a locked one is dark gray
    // and still.
    float startX = (SCREEN_WIDTH - SKIN_PREVIEW_SEGMENTS * SKIN_PREVIEW_CELL) / 2.0f;
    for (int i = 0; i < SKIN_PREVIEW_SEGMENTS; i++) {
        float centerX = startX + i * SKIN_PREVIEW_CELL + SKIN_PREVIEW_CELL / 2.0f;
        float centerY = 312.0f;
        if (unlocked == 1) {
            centerY += (float)((int)(sinf(time * 3.0f + i * 0.7f) * 2.0f)) * 4.0f;
        }
        float size = SKIN_PREVIEW_CELL * 0.86f;
        if (i == 0) {
            size = SKIN_PREVIEW_CELL * 0.62f;               // tapered tail
        }

        Color color = skin.body;
        if (i == SKIN_PREVIEW_SEGMENTS - 1) {
            color = skin.head;
        } else if (i % 2 == 1) {
            color = ColorBrightness(skin.body, -0.12f);
        }
        if (unlocked == 0) {
            color = (Color){ 55, 58, 62, 255 };
            if (i == SKIN_PREVIEW_SEGMENTS - 1) {
                color = (Color){ 75, 78, 84, 255 };
            }
        }
        DrawPixelTile((Rectangle){ centerX - size / 2.0f, centerY - size / 2.0f, size, size }, color);
        if (i == SKIN_PREVIEW_SEGMENTS - 1 && unlocked == 1) {
            DrawSnakeEyes(centerX, centerY, 1.0f, 0.0f, size);
        }
    }

    // Status line inside the panel.
    if (unlocked == 0) {
        int need = GetSkinUnlockScore(game->skinPreview);
        DrawCenteredText(TextFormat("LOCKED - needs %d total score", need), 362, FONT_SMALL,
                         (Color){ 240, 110, 110, 255 });
        DrawProgressBar((Rectangle){ 250, 392, 300, 18 }, (float)game->totalScore / (float)need, skin.head);
        DrawCenteredText(TextFormat("%d / %d", game->totalScore, need), 414, FONT_SMALL, UI_TEXT_DIM);
    } else if (game->skinPreview == game->skinIndex) {
        DrawCenteredText("EQUIPPED", 366, FONT_MEDIUM, GREEN);
    } else {
        DrawCenteredText("Press Enter to equip", 366, FONT_MEDIUM, WHITE);
    }

    // Arrows and Back: a button lights up while the mouse is over it.
    DrawUiButton(GetSkinButton(0), "<", FONT_LARGE, CheckCollisionPointRec(mouse, GetSkinButton(0)), equipped);
    DrawUiButton(GetSkinButton(1), ">", FONT_LARGE, CheckCollisionPointRec(mouse, GetSkinButton(1)), equipped);
    DrawUiButton(GetSkinButton(2), "Back", FONT_MEDIUM, CheckCollisionPointRec(mouse, GetSkinButton(2)), equipped);

    DrawCenteredText("A / D or arrows to change  -  Enter or Esc to go back", 556, FONT_SMALL, UI_TEXT_DIM);
}

// ---- Items screen ----

// [AI-assisted: Claude Code] The Back button on the items screen.
// Checked: the button is centered, below the list panel and above the hint line.
static Rectangle GetItemsButton(void)
{
    return (Rectangle){ (SCREEN_WIDTH - 200) / 2.0f, 508.0f, 200.0f, 44.0f };
}

// [AI-assisted: Claude Code] Enter, Esc or a click on Back returns to the main screen.
// Checked: in real Chrome, clicking the Items button opened the items screen and Esc
// returned to the main screen. The Enter key and the Back button use the same code but
// were not exercised in this run.
static void UpdateItems(Game *game)
{
    int back = 0;
    if (IsKeyPressed(KEY_ENTER) == 1 || IsKeyPressed(KEY_ESCAPE) == 1) {
        back = 1;
    }
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) == 1 &&
        CheckCollisionPointRec(GetMousePosition(), GetItemsButton()) == 1) {
        back = 1;
    }
    if (back == 1) {
        PlayEffect(&game->audio, SOUND_CLICK);
        game->state = STATE_TITLE;
    }
}

// [AI-assisted: Claude Code] One line of the items list: the item's name (in its
// own color) and, under it, what it does. The picture is drawn by the caller.
// Checked: the five rows in the screenshots each show a colored name with a readable
// line under it.
static void DrawItemText(int rowY, const char *name, Color nameColor, const char *description)
{
    DrawText(name, 170, rowY + 2, FONT_MEDIUM, nameColor);
    DrawText(description, 170, rowY + 34, FONT_SMALL, UI_TEXT_SOFT);
}

// [AI-assisted: Claude Code] The items screen: a picture, a name and a one-line
// explanation for the apple, each of the three stars and the stone. The numbers in
// the explanations come from the same defines the game uses (points, seconds,
// segments), so they stay correct when those values are changed.
// Checked: screenshots (desktop render and real Chrome) show the apple, the three stars
// and the stone with correct, fitting text; the numbers (+100, 5 s, 3 apples, x3, 3
// segments, 25 %) match the defines in booster.h.
static void DrawItemsScreen(const Game *game)
{
    Skin skin = GetSkin(game->skinIndex);
    Vector2 mouse = GetMousePosition();

    DrawMenuBackground();
    DrawShadowTitle("ITEMS", 26, FONT_HEADING, skin.head);
    DrawAccentLine(108, 200, skin.body);
    DrawCenteredText(TextFormat("About %d%% of the food is a star. Each color is a different power-up.",
                                BOOSTER_SPAWN_PERCENT),
                     124, FONT_SMALL, UI_TEXT_SOFT);

    DrawPanel((Rectangle){ 80, 150, 640, 340 });

    const int firstRow = 162;
    const int rowStep = 64;

    DrawApple(96, firstRow, 56);
    DrawItemText(firstRow, "Apple", (Color){ 240, 70, 80, 255},
                 TextFormat("+%d points, and the snake grows by 1", SCORE_PER_FOOD));

    BoosterType types[3] = { BOOSTER_SPEED, BOOSTER_SIZE_REDUCER, BOOSTER_EXTRA_LIFE };
    for (int i = 0; i < 3; i++) {
        int rowY = firstRow + (i + 1) * rowStep;
        DrawStar(96, rowY, 56, BoosterStarColor(types[i]), BoosterStarDark(types[i]));
        const char *description = "";
        if (types[i] == BOOSTER_SPEED) {
            description = TextFormat("Faster for %.0f s: %d apples at once, x%d points", BOOSTER_SPEED_SECONDS,
                                     SPEED_FOOD_COUNT, SCORE_SPEED_MULTIPLIER);
        } else if (types[i] == BOOSTER_SIZE_REDUCER) {
            description = TextFormat("Shrinks the snake by %d segments", BOOSTER_SHRINK_AMOUNT);
        } else {
            description = "Survive one more crash (+1 life)";
        }
        DrawItemText(rowY, BoosterName(types[i]), BoosterStarColor(types[i]), description);
    }

    DrawStone(96, firstRow + 4 * rowStep, 56);
    DrawItemText(firstRow + 4 * rowStep, "Stone", (Color){ 190, 194, 204, 255 },
                 "An obstacle: hitting it costs a life");

    DrawUiButton(GetItemsButton(), "Back", FONT_MEDIUM, CheckCollisionPointRec(mouse, GetItemsButton()), skin);
    DrawCenteredText("Enter or Esc to go back", 566, FONT_SMALL, UI_TEXT_DIM);
}

// [AI-assisted: Claude Code] The game over screen drawn on top of the dimmed
// map: a panel with YOU WIN or GAME OVER, two boxes for this round's score and
// the saved total, a line about the next skin to unlock (or a green banner if
// one was just unlocked) with a progress bar, and the two buttons.
// Checked: screenshots of a loss, a win with every skin unlocked and a new unlock show
// the panel, both boxes, the segmented bar and the buttons without the map showing
// through. In real Chrome the panel appeared after a crash.
static void DrawGameOverMessage(const Game *game)
{
    Skin skin = GetSkin(game->skinIndex);
    Vector2 mouse = GetMousePosition();

    DrawRectangle(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, Fade(BLACK, 0.62f));
    DrawPanel((Rectangle){ 130, 95, 540, 405 });

    if (game->won == 1) {
        DrawShadowTitle("YOU WIN!", 108, FONT_HEADING, GREEN);
        DrawAccentLine(190, 180, GREEN);
    } else {
        DrawShadowTitle("GAME OVER", 108, FONT_HEADING, (Color){ 235, 60, 80, 255 });
        DrawAccentLine(190, 180, (Color){ 235, 60, 80, 255 });
    }

    // Two stat boxes: this round, and the saved total.
    const char *captions[2] = { "SCORE", "TOTAL" };
    int values[2] = { game->score, game->totalScore };
    for (int i = 0; i < 2; i++) {
        Rectangle box = { 160.0f + i * 250.0f, 212.0f, 230.0f, 86.0f };
        DrawChamferRect(box, 6, Fade(WHITE, 0.07f));
        DrawText(captions[i], (int)box.x + ((int)box.width - MeasureText(captions[i], FONT_SMALL)) / 2,
                 (int)box.y + 10, FONT_SMALL, UI_TEXT_DIM);
        const char *number = TextFormat("%d", values[i]);
        DrawText(number, (int)box.x + ((int)box.width - MeasureText(number, FONT_LARGE)) / 2,
                 (int)box.y + 34, FONT_LARGE, UI_GOLD);
    }

    // Skin progress: a banner when something was just unlocked, then how far it
    // is to the next locked skin (or a note that everything is unlocked).
    if (game->newUnlocks > 0) {
        Skin fresh = GetSkin(CountUnlockedSkins(game->totalScore) - 1);
        DrawCenteredText(TextFormat("NEW SKIN UNLOCKED: %s", fresh.name), 312, FONT_SMALL, GREEN);
    }
    int next = -1;
    for (int i = 0; i < GetSkinCount() && next < 0; i++) {
        if (IsSkinUnlocked(i, game->totalScore) == 0) {
            next = i;
        }
    }
    if (next >= 0) {
        int need = GetSkinUnlockScore(next);
        DrawCenteredText(TextFormat("Next skin: %s at %d", GetSkin(next).name, need), 344, FONT_SMALL,
                         UI_TEXT_SOFT);
        DrawProgressBar((Rectangle){ 200, 372, 400, 18 }, (float)game->totalScore / (float)need, skin.head);
    } else {
        DrawCenteredText("All skins unlocked!", 346, FONT_SMALL, UI_GOLD);
    }

    // The first button is highlighted unless the mouse is over the second one.
    int overSecond = CheckCollisionPointRec(mouse, GetGameOverButton(1));
    DrawUiButton(GetGameOverButton(0), "Play again", FONT_MEDIUM, overSecond == 0, skin);
    DrawUiButton(GetGameOverButton(1), "Main screen", FONT_MEDIUM, overSecond, skin);

    DrawCenteredText("Enter: play again      Esc: main screen", 518, FONT_SMALL, UI_TEXT_DIM);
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

    // M switches all sound on or off, on any screen.
    if (IsKeyPressed(KEY_M) == 1) {
        ToggleMute(&game->audio);
    }

    // Keep the music going. It plays a quarter faster while Speed Booster is on.
    float musicTempo = 1.0f;
    if (game->state == STATE_PLAYING && game->boosters.speedTimeLeft > 0.0f) {
        musicTempo = 1.25f;
    }
    UpdateMusic(&game->audio, musicTempo);

    if (game->state == STATE_TITLE) {
        UpdateTitle(game);
    } else if (game->state == STATE_ITEMS) {
        UpdateItems(game);
    } else if (game->state == STATE_SKIN) {
        UpdateSkin(game);
    } else if (game->state == STATE_MENU) {
        UpdateMenu(game);
    } else if (game->state == STATE_PLAYING) {
        UpdatePlaying(game);
    } else if (game->state == STATE_GAMEOVER) {
        UpdateGameOver(game);
    }

    BeginDrawing();
    ClearBackground(BLACK);
    // How far the snake is between two steps. Standing still (waiting for a key,
    // crashed, game over) means no animation, so t = 1.
    float t = 1.0f;
    if (game->state == STATE_PLAYING && game->waitingForInput == 0 && game->animate == 1) {
        t = game->moveTimer / GetStepInterval(&game->boosters, MOVE_INTERVAL);
        if (t > 1.0f) {
            t = 1.0f;
        }
        if (t < 0.0f) {
            t = 0.0f;
        }
    }
    switch (game->state) {
    case STATE_TITLE:
        DrawTitle(game);
        break;
    case STATE_ITEMS:
        DrawItemsScreen(game);
        break;
    case STATE_SKIN:
        DrawSkinScreen(game);
        break;
    case STATE_MENU:
        DrawMenu(game);
        break;
    case STATE_PLAYING:
        DrawMap(game->map);
        DrawSnake(game->map, game->snake, GetSkin(game->skinIndex), game->prevTail, t);
        DrawHud(game);
        break;
    case STATE_GAMEOVER:
        DrawMap(game->map);       // keep the final position visible
        DrawSnake(game->map, game->snake, GetSkin(game->skinIndex), game->prevTail, 1.0f);
        DrawHud(game);
        DrawGameOverMessage(game);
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

    srand((unsigned int)time(NULL));   // seed once so food positions differ per run
    SetConfigFlags(FLAG_VSYNC_HINT);   // sync to the monitor refresh: no tearing
    InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, "Snake");
    SetExitKey(KEY_NULL);   // raylib closes the window on Esc by default; Esc now means "back"
    InitGameAudio(&game->audio);   // needs the window to exist first

#if defined(PLATFORM_WEB)
    // The browser controls the loop; pass the game pointer as the argument.
    emscripten_set_main_loop_arg(UpdateDrawFrame, game, 0, 1);
#else
    SetTargetFPS(60);
    // The window's X button still works; the Exit button sets game->shouldExit.
    while (WindowShouldClose() == 0 && game->shouldExit == 0) {
        UpdateDrawFrame(game);
    }
#endif

    CloseGameAudio(&game->audio);
    CloseWindow();
    DestroyGame(game);
    return 0;
}
