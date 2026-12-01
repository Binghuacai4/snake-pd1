// [AI-assisted: Claude Code] Drawing helpers shared by every screen (title,
// skins, map size, game over, HUD), so they all look like one game. The look is
// pixel art: sharp corners cut in steps, sprites drawn from small character
// grids, and text sizes that are multiples of 10 (the built-in font is 10 pixels
// tall, so these sizes keep every letter pixel crisp). The helpers draw only
// basic shapes and text; none of them knows anything about the game state.
// Checked: compiles with no warnings in the desktop and the web builds. No rounded
// shape or circle call is left anywhere in the source, and all 53 text calls use a
// size that is a multiple of 10.
#ifndef UI_H
#define UI_H

#include "raylib.h"
#include "skin.h"

#define SCREEN_WIDTH  800
#define SCREEN_HEIGHT 600

// Text sizes: whole multiples of the font's native 10 pixels.
#define FONT_SMALL   20
#define FONT_MEDIUM  30
#define FONT_LARGE   40
#define FONT_HEADING 70
#define FONT_TITLE   120

// The colors used by all screens (written as macros, so there are no global
// variables).
#define UI_FLOOR_A    ((Color){ 20, 30, 24, 255 })
#define UI_FLOOR_B    ((Color){ 26, 38, 30, 255 })
#define UI_BORDER     ((Color){ 70, 110, 80, 255 })
#define UI_PANEL      ((Color){ 8, 13, 10, 255 })
#define UI_TEXT_SOFT  ((Color){ 175, 195, 180, 255 })
#define UI_TEXT_DIM   ((Color){ 130, 150, 135, 255 })
#define UI_GOLD       ((Color){ 255, 205, 60, 255 })

void DrawCenteredText(const char *text, int y, int fontSize, Color color);
void DrawShadowTitle(const char *text, int y, int fontSize, Color color);
void DrawAccentLine(int y, int width, Color color);
void DrawMenuBackground(void);
void DrawChamferRect(Rectangle rect, int cut, Color color);
void DrawPanel(Rectangle rect);
void DrawUiButton(Rectangle rect, const char *label, int fontSize, int selected, Skin skin);
void DrawProgressBar(Rectangle rect, float fraction, Color fill);

// Pixel art pieces.
void DrawPixelSprite(const char *const *rows, int cols, int rowCount, float x, float y, float width);
void DrawPixelSpriteTinted(const char *const *rows, int cols, int rowCount, float x, float y, float width,
                           Color main, Color dark);
void DrawPixelTile(Rectangle tile, Color color);
void DrawSnakeEyes(float centerX, float centerY, float dirX, float dirY, float size);
void DrawApple(int x, int y, int cellSize);
void DrawStar(int x, int y, int cellSize, Color main, Color dark);
void DrawStone(int x, int y, int cellSize);
void DrawHeart(float x, float y, float pixelSize);
void DrawArrow(float x, float y, float pixelSize, int pointsRight, Color color);

#endif
