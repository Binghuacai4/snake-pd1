// [AI-assisted: Claude] Map data structure and functions.
// Checked: compiles with no errors when included in main.c and map.c.
#ifndef MAP_H
#define MAP_H

#define MAP_MIN_SIZE 5    // required by the spec
#define MAP_MAX_SIZE 40   // keeps each cell large enough to see

// What a map cell can contain. The snake is stored separately. There is one
// kind of star per booster: the color the player sees decides what it gives.
typedef enum {
    CELL_EMPTY,
    CELL_FOOD,
    CELL_OBSTACLE,
    CELL_STAR_SPEED,      // Speed Booster
    CELL_STAR_REDUCER,    // Size Reducer
    CELL_STAR_LIFE        // Extra Life
} CellType;

typedef struct {
    int width;          // number of columns (x)
    int height;         // number of rows (y)
    CellType **cells;   // access with cells[y][x]
} Map;

Map *CreateMap(int width, int height);
void FreeMap(Map *map);

#endif