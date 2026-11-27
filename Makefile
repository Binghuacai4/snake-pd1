# [AI-assisted: Claude] Build script for the desktop version.
# Checked: "mingw32-make" builds snake.exe with no errors, and the
# program runs and opens the game window.
CC     = gcc
CFLAGS = -Wall -Wextra -std=c99
LIBS   = -lraylib -lopengl32 -lgdi32 -lwinmm
SRC    = $(wildcard src/*.c)

snake.exe: $(SRC)
	$(CC) $(CFLAGS) $(SRC) -o $@ $(LIBS)


# [AI-assisted: Claude] Web build with Emscripten.
# Checked: "mingw32-make web" builds build/web/index.html, and the
# program runs in Chrome through "emrun build/web/index.html".
# Run D:\tools\emsdk\emsdk_env.bat in the same Command Prompt first.
RAYLIB_WEB ?= D:/tools/raylib/src
WEBFLAGS    = -Os -Wall -std=c99 -DPLATFORM_WEB -s USE_GLFW=3 -s ASYNCIFY

web: $(SRC)
	python -c "import os; os.makedirs('build/web', exist_ok=True)"
	emcc $(SRC) -o build/web/index.html $(WEBFLAGS) -I$(RAYLIB_WEB) $(RAYLIB_WEB)/libraylib.web.a --shell-file $(RAYLIB_WEB)/minshell.html

.PHONY: web
