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

// Free everything CreateSnake allocated, in reverse order.
void FreeSnake(Snake *snake)
{
    if (snake == NULL) {
        return;
    }

    free(snake->body);   // 1. the body array first (needs snake alive)
    free(snake);         // 2. then the Snake itself
}
