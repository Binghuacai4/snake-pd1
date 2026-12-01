// [AI-assisted: Claude Code] Create and free a snake with malloc.
// Checked: CreateSnake(0) and CreateSnake(-5) return NULL; CreateSnake(25)
// and CreateSnake(40 * 40) succeed with head 0 and length 0; FreeSnake(NULL)
// does not crash. A leak checker was not available, so leaks are untested.
#include <stdlib.h>
#include "snake.h"

// Allocate a snake that can hold up to `capacity` segments.
// Returns NULL if capacity is invalid or memory runs out.
Snake *CreateSnake(int capacity)
{
    if (capacity <= 0) {
        return NULL;
    }

    // 1st malloc: the Snake struct itself.
    Snake *snake = malloc(sizeof(Snake));
    if (snake == NULL) {
        return NULL;
    }

    // 2nd malloc: the circular buffer of Points.
    snake->body = malloc(capacity * sizeof(Point));
    if (snake->body == NULL) {
        free(snake);   // undo the 1st malloc, or it leaks
        return NULL;
    }

    snake->head = 0;
    snake->length = 0;   // the starting snake is placed later
    snake->capacity = capacity;

    return snake;
}

// [AI-assisted: Claude Code] Put a straight snake on the map facing right:
// segment 0 is the head at (headX, headY), the others go left of it.
// Caller must make sure the snake fits (length <= capacity, x stays >= 0).
// Checked: PlaceSnake(s, 2, 2, 3) puts segments at (2,2), (1,2), (0,2), and
// the snake shows up in the middle of the map in the real game window.
void PlaceSnake(Snake *snake, int headX, int headY, int length)
{
    snake->head = 0;
    snake->length = length;
    for (int i = 0; i < length; i++) {
        // Segment i lives at (head + i) % capacity (see the circular buffer).
        int index = (snake->head + i) % snake->capacity;
        snake->body[index].x = headX - i;
        snake->body[index].y = headY;
    }
}

// [AI-assisted: Claude Code] Move the snake one cell by (dx, dy).
// Circular buffer trick: the head index steps back by one (wrapping around),
// and the new head position is written there. Nothing else is copied. The old
// tail is dropped just by NOT counting it any more (length stays the same).
// If grow is 1 the length goes up by one, so the tail is kept.
// Checked: on a capacity-5 buffer, 13 steps right keep the 3 segments in a
// straight line while the head index wraps around; turning down and growing
// also give the expected cells.
void MoveSnake(Snake *snake, int dx, int dy, int grow)
{
    Point oldHead = snake->body[snake->head];

    // + capacity keeps the number positive before the % (no negative index).
    snake->head = (snake->head - 1 + snake->capacity) % snake->capacity;
    snake->body[snake->head].x = oldHead.x + dx;
    snake->body[snake->head].y = oldHead.y + dy;

    if (grow == 1 && snake->length < snake->capacity) {
        snake->length++;
    }
}

// [AI-assisted: Claude Code] Return 1 if the cell (x, y) is part of the snake.
// When the snake is not growing this step, the tail will move away, so the
// tail cell is skipped (the head may safely move into it).
// Checked: body and head cells return 1; the tail cell returns 0 when not
// growing and 1 when growing; an empty cell returns 0.
int SnakeHitsSegment(const Snake *snake, int x, int y, int grow)
{
    int count = snake->length;
    if (grow == 0) {
        count--;
    }

    for (int i = 0; i < count; i++) {
        int index = (snake->head + i) % snake->capacity;
        if (snake->body[index].x == x && snake->body[index].y == y) {
            return 1;
        }
    }
    return 0;
}

// [AI-assisted: Claude Code] Remove `amount` segments from the tail end, but
// always keep at least the head. Same trick as moving: nothing is copied or
// freed, the length number just gets smaller and the old cells are ignored.
// Checked: shrinking length 8 by 3 gives 5; shrinking length 2 or 1 gives 1.
void ShrinkSnake(Snake *snake, int amount)
{
    snake->length -= amount;
    if (snake->length < 1) {
        snake->length = 1;
    }
}

// Free everything CreateSnake allocated, in reverse order.
void FreeSnake(Snake *snake)
{
    if (snake == NULL) {
        return;
    }

    free(snake->body);   // 1. the body array first (needs snake alive)
    free(snake);         // 2. then the Snake itself
}
