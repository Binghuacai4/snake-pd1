# [AI-assisted: Claude] Build script for the desktop version.
CC     = gcc
CFLAGS = -Wall -Wextra -std=c99
LIBS   = -lraylib -lopengl32 -lgdi32 -lwinmm
SRC    = $(wildcard src/*.c)

snake.exe: $(SRC)
	$(CC) $(CFLAGS) $(SRC) -o $@ $(LIBS)