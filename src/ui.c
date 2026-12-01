// [AI-assisted: Claude Code] Shared drawing helpers (see ui.h).
// Checked: screenshots of the title, skin, map size, game over and in-game screens
// (also on 5 x 5 and 40 x 40 maps) and the real Chrome page show pixel-crisp panels,
// buttons, sprites, hearts, progress bars and eyes, with nothing blurry.
#include "ui.h"

// Round a float position to the nearest whole pixel. Pixel art only looks
// crisp when every edge sits on a whole pixel.
static int Snap(float value)
{
    return (int)(value + 0.5f);
}

// Draw a text line centered horizontally; MeasureText tells us how wide it will
// be, so x = (screen width - text width) / 2.
void DrawCenteredText(const char *text, int y, int fontSize, Color color)
{
    DrawText(text, (SCREEN_WIDTH - MeasureText(text, fontSize)) / 2, y, fontSize, color);
}

// A big centered heading with a hard drop shadow: the same text drawn twice,
// the dark copy shifted down and right.
void DrawShadowTitle(const char *text, int y, int fontSize, Color color)
{
    int x = (SCREEN_WIDTH - MeasureText(text, fontSize)) / 2;
    int shift = fontSize / 20 + 2;

    DrawText(text, x + shift, y + shift, fontSize, Fade(BLACK, 0.8f));
    DrawText(text, x, y, fontSize, color);
}

// A short bar under a heading: the color with a darker line along its bottom.
void DrawAccentLine(int y, int width, Color color)
{
    int x = (SCREEN_WIDTH - width) / 2;

    DrawRectangle(x, y, width, 6, color);
    DrawRectangle(x, y + 4, width, 2, ColorBrightness(color, -0.35f));
}

// The same two-tone checkerboard as the game board, darkened at the top and the
// bottom so headings and hints stand out. The darkening is a stack of thin
// translucent bars whose alpha fades towards the middle (a hand-made gradient).
void DrawMenuBackground(void)
{
    const int cell = 40;

    for (int y = 0; y * cell < SCREEN_HEIGHT; y++) {
        for (int x = 0; x * cell < SCREEN_WIDTH; x++) {
            Color floor = UI_FLOOR_A;
            if ((x + y) % 2 == 1) {
                floor = UI_FLOOR_B;
            }
            DrawRectangle(x * cell, y * cell, cell, cell, floor);
        }
    }

    const int bars = 24;
    for (int i = 0; i < bars; i++) {
        float strength = 0.85f * (1.0f - (float)i / bars);
        DrawRectangle(0, i * 10, SCREEN_WIDTH, 10, Fade(BLACK, strength));
        DrawRectangle(0, SCREEN_HEIGHT - (i + 1) * 10, SCREEN_WIDTH, 10, Fade(BLACK, strength));
    }
}

// A rectangle whose four corners are cut off in a square step of `cut` pixels,
// the classic pixel-art "rounded" corner. It is just two overlapping plain
// rectangles: one without the left and right edges' ends, one without the top
// and bottom edges' ends.
void DrawChamferRect(Rectangle rect, int cut, Color color)
{
    int x0 = Snap(rect.x);
    int y0 = Snap(rect.y);
    int x1 = Snap(rect.x + rect.width);
    int y1 = Snap(rect.y + rect.height);

    DrawRectangle(x0 + cut, y0, (x1 - x0) - 2 * cut, y1 - y0, color);
    DrawRectangle(x0, y0 + cut, x1 - x0, (y1 - y0) - 2 * cut, color);
}

// A dark box with a stepped border; things that belong together sit on it.
void DrawPanel(Rectangle rect)
{
    DrawChamferRect(rect, 8, UI_BORDER);
    DrawChamferRect((Rectangle){ rect.x + 3, rect.y + 3, rect.width - 6, rect.height - 6 }, 6, UI_PANEL);
}

// A button. A selected (or hovered) button is filled with the skin's color, has
// a bright border and a wide soft glow; the others are dark with a thin border.
void DrawUiButton(Rectangle rect, const char *label, int fontSize, int selected, Skin skin)
{
    int textY = Snap(rect.y + (rect.height - fontSize) / 2.0f);
    int textX = Snap(rect.x + (rect.width - MeasureText(label, fontSize)) / 2.0f);

    if (selected == 1) {
        DrawChamferRect((Rectangle){ rect.x - 6, rect.y - 6, rect.width + 12, rect.height + 12 },
                        10, Fade(skin.head, 0.28f));
        DrawChamferRect(rect, 6, skin.head);
        DrawChamferRect((Rectangle){ rect.x + 3, rect.y + 3, rect.width - 6, rect.height - 6 }, 4, skin.body);
        // A darker strip along the bottom gives the button some depth.
        DrawRectangle(Snap(rect.x) + 7, Snap(rect.y + rect.height) - 8, Snap(rect.width) - 14, 4,
                      ColorBrightness(skin.body, -0.25f));
        DrawText(label, textX, textY - 1, fontSize, BLACK);
    } else {
        DrawChamferRect(rect, 6, UI_BORDER);
        DrawChamferRect((Rectangle){ rect.x + 2, rect.y + 2, rect.width - 4, rect.height - 4 }, 5,
                        (Color){ 12, 20, 16, 255 });
        DrawText(label, textX, textY - 1, fontSize, WHITE);
    }
}

// A horizontal bar that is `fraction` full (0.0 to 1.0; values outside are
// clamped), split into ten blocks by thin gaps. Used for "how far to the next
// skin" and similar.
void DrawProgressBar(Rectangle rect, float fraction, Color fill)
{
    if (fraction < 0.0f) {
        fraction = 0.0f;
    }
    if (fraction > 1.0f) {
        fraction = 1.0f;
    }

    int x = Snap(rect.x);
    int y = Snap(rect.y);
    int width = Snap(rect.width);
    int height = Snap(rect.height);
    const Color track = { 14, 22, 18, 255 };

    DrawRectangle(x, y, width, height, UI_BORDER);
    DrawRectangle(x + 2, y + 2, width - 4, height - 4, track);
    DrawRectangle(x + 2, y + 2, Snap((width - 4) * fraction), height - 4, fill);
    // Gaps every tenth, drawn over the fill, make it look like separate blocks.
    for (int i = 1; i < 10; i++) {
        DrawRectangle(x + 2 + (width - 4) * i / 10 - 1, y + 2, 2, height - 4, track);
    }
}

// A little picture drawn from text: each character of `rows` is one big pixel
// ('.' = see-through, the other letters pick a color, see PixelColor). `cols`
// is the width in pixels and `rowCount` the height. The picture is `width`
// screen pixels wide; each pixel is a square with edges on whole screen pixels,
// so the picture is scaled the "nearest neighbor" way and stays sharp.
// 'm' and 'd' are the "tint" letters: they take the main and dark colors given
// by the caller, so one picture (the star) can be drawn in any color.
static Color PixelColor(char code, Color main, Color dark)
{
    switch (code) {
    case 'm': return main;
    case 'd': return dark;
    case 'r': return (Color){ 225, 45, 55, 255 };       // red
    case 'R': return (Color){ 150, 25, 45, 255 };       // dark red
    case 'p': return (Color){ 255, 170, 170, 255 };     // pink highlight
    case 'w': return (Color){ 255, 255, 255, 255 };     // white
    case 'g': return (Color){ 70, 200, 80, 255 };       // leaf green
    case 'b': return (Color){ 120, 75, 40, 255 };       // brown
    case 'y': return (Color){ 235, 160, 0, 255 };       // gold
    case 'Y': return (Color){ 255, 225, 90, 255 };      // light gold
    case 's': return (Color){ 132, 136, 146, 255 };     // stone
    case 'S': return (Color){ 66, 68, 78, 255 };        // dark stone
    case 'h': return (Color){ 190, 194, 204, 255 };     // stone highlight
    default:  return (Color){ 255, 0, 255, 255 };       // unknown code: loud magenta
    }
}

void DrawPixelSpriteTinted(const char *const *rows, int cols, int rowCount, float x, float y, float width,
                           Color main, Color dark)
{
    for (int r = 0; r < rowCount; r++) {
        for (int c = 0; c < cols; c++) {
            char code = rows[r][c];
            if (code == '.') {
                continue;
            }
            int left = Snap(x + width * c / cols);
            int right = Snap(x + width * (c + 1) / cols);
            int top = Snap(y + width * r / cols);
            int bottom = Snap(y + width * (r + 1) / cols);
            DrawRectangle(left, top, right - left, bottom - top, PixelColor(code, main, dark));
        }
    }
}

// The same, for pictures that do not use the tint letters.
void DrawPixelSprite(const char *const *rows, int cols, int rowCount, float x, float y, float width)
{
    DrawPixelSpriteTinted(rows, cols, rowCount, x, y, width, MAGENTA, MAGENTA);
}

// One snake segment: a dark outline with cut corners, the body color inside, a
// light strip along the top and a dark strip along the bottom for shading.
void DrawPixelTile(Rectangle tile, Color color)
{
    int cut = (int)(tile.width / 8.0f);
    if (cut < 1) {
        cut = 1;
    }
    Rectangle inner = { tile.x + cut, tile.y + cut, tile.width - 2.0f * cut, tile.height - 2.0f * cut };
    int strip = cut;

    DrawChamferRect(tile, cut, ColorBrightness(color, -0.5f));
    DrawChamferRect(inner, cut > 1 ? cut - 1 : 0, color);
    DrawRectangle(Snap(inner.x) + cut, Snap(inner.y), Snap(inner.width) - 2 * cut, strip,
                  ColorBrightness(color, 0.3f));
    DrawRectangle(Snap(inner.x) + cut, Snap(inner.y + inner.height) - strip, Snap(inner.width) - 2 * cut, strip,
                  ColorBrightness(color, -0.22f));
}

// Two square eyes on a head whose middle is (centerX, centerY) and whose size is
// `size` pixels. (dirX, dirY) is the direction the snake looks: the eyes sit a
// bit forward and to both sides, and the black pupils sit further forward.
void DrawSnakeEyes(float centerX, float centerY, float dirX, float dirY, float size)
{
    float sideX = -dirY;                              // sideways = direction turned 90 degrees
    float sideY = dirX;
    int eye = Snap(size * 0.22f);
    if (eye < 2) {
        eye = 2;
    }
    int pupil = eye / 2;
    if (pupil < 1) {
        pupil = 1;
    }

    for (int side = -1; side <= 1; side += 2) {
        float ex = centerX + dirX * size * 0.18f + sideX * side * size * 0.22f;
        float ey = centerY + dirY * size * 0.18f + sideY * side * size * 0.22f;
        DrawRectangle(Snap(ex) - eye / 2, Snap(ey) - eye / 2, eye, eye, WHITE);
        DrawRectangle(Snap(ex + dirX * eye * 0.3f) - pupil / 2, Snap(ey + dirY * eye * 0.3f) - pupil / 2,
                      pupil, pupil, BLACK);
    }
}

// The apple (normal food), an 8 x 8 pixel picture, inside the cell whose
// top-left corner is (x, y).
void DrawApple(int x, int y, int cellSize)
{
    const char *rows[8] = {
        "...bg...",
        ".rrrrrr.",
        "rrprrrrr",
        "rrrrrrrR",
        "rrrrrrrR",
        "rrrrrrRR",
        ".rrrrRR.",
        "..RRRR..",
    };
    float width = cellSize * 0.84f;

    DrawPixelSprite(rows, 8, 8, x + (cellSize - width) / 2.0f, y + (cellSize - width) / 2.0f, width);
}

// A star in the color `main` (with `dark` for its shaded side). Each booster
// has its own star color. A white sparkle pixel blinks on and off (GetTime()
// decides), which is what tells the player it is something special.
void DrawStar(int x, int y, int cellSize, Color main, Color dark)
{
    const char *bright[8] = {
        "...mm...",
        "..mmmm..",
        "mmmwwmmm",
        ".mmwwmd.",
        "..mmmd..",
        "..mmdd..",
        ".mmd.dd.",
        ".m....d.",
    };
    const char *plain[8] = {
        "...mm...",
        "..mmmm..",
        "mmmmmmmm",
        ".mmmmmd.",
        "..mmmd..",
        "..mmdd..",
        ".mmd.dd.",
        ".m....d.",
    };
    float width = cellSize * 0.84f;
    int sparkle = ((int)(GetTime() * 2.5)) % 2;      // switches twice a second

    DrawPixelSpriteTinted(sparkle == 0 ? bright : plain, 8, 8, x + (cellSize - width) / 2.0f,
                          y + (cellSize - width) / 2.0f, width, main, dark);
}

// The obstacle: a gray stone with a light top-left and a dark outline.
void DrawStone(int x, int y, int cellSize)
{
    const char *rows[8] = {
        ".SSSSSS.",
        "ShhhsssS",
        "ShhsssSS",
        "SsssssSS",
        "SssssssS",
        "SsssssSS",
        "SSsSSSSS",
        ".SSSSSS.",
    };
    float width = cellSize * 0.92f;

    DrawPixelSprite(rows, 8, 8, x + (cellSize - width) / 2.0f, y + (cellSize - width) / 2.0f, width);
}

// A triangle made of four columns of square pixels (7, 5, 3 and 1 tall), used
// as the menu pointer. (x, y) is the top-left of the 4 x 7 pixel box.
void DrawArrow(float x, float y, float pixelSize, int pointsRight, Color color)
{
    for (int column = 0; column < 4; column++) {
        // For an arrow pointing right the tall column is on the left; for one
        // pointing left it is on the right.
        int slot = (pointsRight == 1) ? column : 3 - column;
        DrawRectangle(Snap(x + slot * pixelSize), Snap(y + column * pixelSize),
                      Snap(pixelSize), Snap((7 - 2 * column) * pixelSize), color);
    }
}

// A heart (one life), 7 x 6 pixels, with its top-left corner at (x, y).
void DrawHeart(float x, float y, float pixelSize)
{
    const char *rows[6] = {
        ".rr.rr.",
        "rprrrrr",
        "rrrrrrR",
        ".rrrrR.",
        "..rrR..",
        "...R...",
    };

    DrawPixelSprite(rows, 7, 6, x, y, 7.0f * pixelSize);
}
