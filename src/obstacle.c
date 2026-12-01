// [AI-assisted: Claude Code] Place random obstacles without trapping the player.
// Checked: on 1400 random maps (7 sizes from 5x5 to 40x40, 200 each) every
// obstacle was outside the safe zone and off the snake, all free cells stayed
// connected, and no free cell had fewer than 2 open neighbors (no dead ends);
// the game builds with no warnings.
#include <stdlib.h>
#include "obstacle.h"

// How many obstacles a map gets: OBSTACLE_PERCENT % of its cells, at least one.
// Checked: 5x5 gives 1, 10x10 gives 5, 40x40 gives 80.
int GetObstacleCount(const Map *map)
{
    int count = map->width * map->height * OBSTACLE_PERCENT / 100;
    if (count < 1) {
        count = 1;
    }
    return count;
}

// Flood fill: starting at (startX, startY), count every cell we can walk to
// without crossing an obstacle. If this equals the number of non-obstacle cells,
// the obstacles have not cut the map into separate pieces.
// It uses an explicit stack (a malloc'd array) instead of recursion, because a
// 40 x 40 map could need 1600 nested calls. Returns -1 if malloc fails.
// Checked: its answer agreed with a separate recursive flood fill in the test
// on all 1400 maps (no obstacle was kept if it split the map).
static int CountReachable(const Map *map, int startX, int startY)
{
    int total = map->width * map->height;
    char *visited = calloc(total, sizeof(char));   // 0 = not seen yet
    int *stack = malloc(total * sizeof(int));      // cell numbers still to visit
    if (visited == NULL || stack == NULL) {
        free(visited);
        free(stack);
        return -1;
    }

    const int stepX[4] = { 1, -1, 0, 0 };
    const int stepY[4] = { 0, 0, 1, -1 };

    int top = 0;
    int reached = 0;
    stack[top] = startY * map->width + startX;
    top++;
    visited[startY * map->width + startX] = 1;

    // Every cell is pushed at most once, so a stack of `total` entries is enough.
    while (top > 0) {
        top--;
        int cell = stack[top];
        reached++;
        int x = cell % map->width;
        int y = cell / map->width;

        for (int d = 0; d < 4; d++) {
            int nx = x + stepX[d];
            int ny = y + stepY[d];
            if (nx < 0 || nx >= map->width || ny < 0 || ny >= map->height) {
                continue;
            }
            if (map->cells[ny][nx] == CELL_OBSTACLE || visited[ny * map->width + nx] == 1) {
                continue;
            }
            visited[ny * map->width + nx] = 1;
            stack[top] = ny * map->width + nx;
            top++;
        }
    }

    free(stack);
    free(visited);
    return reached;
}

// [AI-assisted: Claude Code] How many of the 4 neighbors of (x, y) are inside
// the map and not an obstacle. Walls and obstacles both count as "closed".
// Checked: with obstacles at (8,1) and (9,2) on a 10x10 map, cell (9,1) has
// exactly 1 open neighbor (the screenshot trap); an open middle cell has 4.
static int CountOpenNeighbors(const Map *map, int x, int y)
{
    const int stepX[4] = { 1, -1, 0, 0 };
    const int stepY[4] = { 0, 0, 1, -1 };
    int open = 0;

    for (int d = 0; d < 4; d++) {
        int nx = x + stepX[d];
        int ny = y + stepY[d];
        if (nx >= 0 && nx < map->width && ny >= 0 && ny < map->height &&
            map->cells[ny][nx] != CELL_OBSTACLE) {
            open++;
        }
    }
    return open;
}

// [AI-assisted: Claude Code] Return 1 if the obstacle just placed at (x, y)
// left a free neighbor with only ONE way out. Such a cell is a dead end: food
// there could be eaten, but the snake would be stuck right after. Every free
// cell must keep at least 2 open neighbors, and only the neighbors of the new
// obstacle can have lost one, so only those are checked.
// Checked: an obstacle at (8,1) alone is fine, adding (9,2) is flagged as a
// dead end (the trap from the screenshot), and an obstacle in the open middle
// is fine.
static int CreatesDeadEnd(const Map *map, int x, int y)
{
    const int stepX[4] = { 1, -1, 0, 0 };
    const int stepY[4] = { 0, 0, 1, -1 };

    for (int d = 0; d < 4; d++) {
        int nx = x + stepX[d];
        int ny = y + stepY[d];
        if (nx < 0 || nx >= map->width || ny < 0 || ny >= map->height) {
            continue;
        }
        if (map->cells[ny][nx] == CELL_OBSTACLE) {
            continue;
        }
        if (CountOpenNeighbors(map, nx, ny) < 2) {
            return 1;
        }
    }
    return 0;
}

// Try to place `count` obstacles on random empty cells. A cell is rejected if it
// is too close to the snake's head, if it would create a dead end (CreatesDeadEnd),
// or if putting an obstacle there would split the free cells into separate
// areas (checked with CountReachable). The number of tries is limited so a
// crowded map cannot make this loop forever.
// Returns how many obstacles were really placed.
// Checked: on the 1400 test maps it always placed the full count; asking for
// 60 obstacles on an 8x8 map stopped after 15 without hanging, and the free
// cells were still connected.
int PlaceObstacles(Map *map, const Snake *snake, int count)
{
    Point head = snake->body[snake->head];
    int placed = 0;
    int attempts = 0;
    int maxAttempts = count * 50 + 50;

    while (placed < count && attempts < maxAttempts) {
        attempts++;
        int x = rand() % map->width;
        int y = rand() % map->height;

        if (map->cells[y][x] != CELL_EMPTY) {
            continue;
        }
        if (abs(x - head.x) + abs(y - head.y) <= OBSTACLE_SAFE_DISTANCE) {
            continue;
        }
        if (SnakeHitsSegment(snake, x, y, 1) == 1) {
            continue;
        }

        map->cells[y][x] = CELL_OBSTACLE;
        if (CreatesDeadEnd(map, x, y) == 1) {
            map->cells[y][x] = CELL_EMPTY;   // it would make a dead end: undo
            continue;
        }
        int freeCells = map->width * map->height - (placed + 1);
        if (CountReachable(map, head.x, head.y) != freeCells) {
            map->cells[y][x] = CELL_EMPTY;   // it would split the map: undo
            continue;
        }
        placed++;
    }
    return placed;
}
