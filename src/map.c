// [AI-assisted: Claude] Create and free a 2D map with malloc.
// Checked: CreateMap(10, 8) returns a 10x8 map and FreeMap frees it
// without crashing; CreateMap(3, 8) returns NULL (below the minimum size).
#include <stdlib.h>
#include "map.h"

// Allocate a width x height map. Every cell starts as CELL_EMPTY.
// Returns NULL if the size is invalid or memory runs out.
Map *CreateMap(int width, int height)
{
    if (width < MAP_MIN_SIZE || height < MAP_MIN_SIZE ||
        width > MAP_MAX_SIZE || height > MAP_MAX_SIZE) {
        return NULL;
    }

    Map *map = malloc(sizeof(Map));
    if (map == NULL) {
        return NULL;
    }

    map->width = width;
    map->height = height;

    // One pointer per row.
    map->cells = malloc(height * sizeof(CellType *));
    if (map->cells == NULL) {
        free(map);
        return NULL;
    }

    // Each row holds `width` cells.
    for (int y = 0; y < height; y++) {
        map->cells[y] = malloc(width * sizeof(CellType));
        if (map->cells[y] == NULL) {
            // Undo the rows that were already allocated.
            for (int i = 0; i < y; i++) {
                free(map->cells[i]);
            }
            free(map->cells);
            free(map);
            return NULL;
        }
        for (int x = 0; x < width; x++) {
            map->cells[y][x] = CELL_EMPTY;
        }
    }

    return map;
}

// Free everything CreateMap allocated, in reverse order.
void FreeMap(Map *map)
{
    if (map == NULL) {
        return;
    }

    for (int y = 0; y < map->height; y++) {
        free(map->cells[y]);   // 1. each row
    }
    free(map->cells);          // 2. the row-pointer array
    free(map);                 // 3. the Map itself
}