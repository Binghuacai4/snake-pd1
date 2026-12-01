// [AI-assisted: Claude Code] Skeleton only; fields filled in by the author.
// Checked: included by main.c and snake.c, compiles with -Wall -Wextra and
// no warnings; Point and Snake fields are used correctly (body[i].x / .y).
#ifndef SNAKE_H
#define SNAKE_H

// One cell position on the map
typedef struct {
    int x;
    int y;
} Point;

typedef struct {
    Point *body;      // malloc'd array of Point (circular buffer)
    int head;       // index of the head in body
    int length;        // current snake length
    int capacity;        // max length = map width * map height
} Snake;

Snake *CreateSnake(int capacity);
void FreeSnake(Snake *snake);
void PlaceSnake(Snake *snake, int headX, int headY, int length);
void MoveSnake(Snake *snake, int dx, int dy, int grow);
int SnakeHitsSegment(const Snake *snake, int x, int y, int grow);
void ShrinkSnake(Snake *snake, int amount);

#endif
