# Snake (NCKU PD1 Final Project)

A pixel-art Snake game written in C with [raylib](https://www.raylib.com/).
Eat apples, dodge stones, grab colored star boosters, and reach **5000 points** to win.
It runs as a Windows desktop program and as a web game on itch.io.

## Links

| What | Link |
|---|---|
| Play in the browser (itch.io) | https://binghuacai4.itch.io/snake |
| 10-minute code walkthrough video | https://youtu.be/dbHgKnlwW14 |
| 1-minute gameplay showcase video | https://youtu.be/G2BxV49NiVE |

## Division of Labor

This is a one-person project.

| Student ID | Contribution (parts worked on) |
|---|---|
| F74154118 | Everything: map system, snake, booster system, obstacles, advanced part (skins and saving, sound effects and music, pixel-art UI, web build), README, itch.io page, videos |

## How to Play

- At the start, type a map width and height (each from 5 to 40; they can differ).
- Guide the snake to the red apples. Each apple makes the snake one segment longer and gives 100 points.
- Hitting a wall, a gray stone (obstacle) or your own body costs a life. With no lives left, the round ends.
- Reach **5000 points** in one round to win.

### Controls

| Key | Action |
|---|---|
| W / A / S / D | Move up / left / down / right |
| Arrow keys, Enter | Navigate the menus |
| Esc | Go back |
| M | Music and sound on / off |
| Mouse | Click the menu buttons |

### Boosters

About 25% of the food is a star. The star color shows which booster you will get (the type is chosen with `rand()` when the star is created).

| Star | Booster | Effect |
|---|---|---|
| Yellow | Speed Booster | 5 seconds of double speed, 3 foods on the map at once, and triple points per food |
| Cyan | Size Reducer | The snake loses 3 segments (it always keeps its head) |
| Pink | Extra Life | One more life |

The numbers above are `#define`s in `src/booster.h`.

## Project Structure

| File | Job |
|---|---|
| `src/main.c` | Game loop, menus, screens |
| `src/map.c` | Map created with `malloc`, freed with `FreeMap` |
| `src/snake.c` | Snake stored in a circular buffer |
| `src/obstacle.c` | Random obstacles; flood fill and dead-end checks keep the map playable |
| `src/booster.c` | The three boosters, scoring, lives |
| `src/skin.c`, `src/save.c` | Snake skins and saving the total score |
| `src/audio.c`, `src/music.c` | Sound effects and background music, generated in real time |
| `src/ui.c` | Pixel-art interface drawing |

There are no global variables. All game data lives in one `Game` struct that is passed by pointer.

## Build and Run

### Desktop (Windows, MSYS2 / mingw-w64)

Requirements: `gcc`, `mingw32-make`, and raylib installed so that `-lraylib` can be found.

```
mingw32-make
.\snake.exe
```

If `mingw32-make` says `Permission denied`, close the game window first.

### Web (Emscripten)

Requirements: the Emscripten SDK and the raylib source (default path `D:/tools/raylib/src`, change it with `RAYLIB_WEB=...`).
Run `emsdk_env.bat` in the same terminal first.

```
mingw32-make web    # builds build/web/index.html
mingw32-make itch   # also packs snake-web.zip for itch.io
```

## AI Usage

I used AI tools during development, and most of the code was generated with them.

- **Claude Code** wrote most of the source code (map, snake, obstacles, boosters, UI, audio, music, skins, saving, web build) following my instructions.
- **Claude (chat)** helped with planning and setting up the development environment (MSYS2, raylib, Emscripten) and the Makefile.

Every AI-assisted part in the source code is marked with an `[AI-assisted]` comment, followed by a `Checked:` line that says how it was tested. I read and tested the code, and I explain it in the code walkthrough video.
