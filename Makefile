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

# [AI-assisted: Claude Code] Pack the web build for itch.io. itch.io wants one
# zip with index.html at its top level, so the three build files are written
# into snake-web.zip without the build/web/ folder in front of their names.
# Checked: "mingw32-make itch" builds the web version and creates
# snake-web.zip with index.html, index.js and index.wasm at the top level.
itch: web
	python -c "import zipfile; z = zipfile.ZipFile('snake-web.zip', 'w', zipfile.ZIP_DEFLATED); [z.write('build/web/' + f, f) for f in ('index.html', 'index.js', 'index.wasm')]; z.close()"

.PHONY: web itch
