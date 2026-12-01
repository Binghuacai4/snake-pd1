// [AI-assisted: Claude Code] Random obstacles on the map (spec: placed with rand()).
// Checked: compiles together with map.c, snake.c and main.c with no warnings;
// behaviour is described at each function in obstacle.c.
#ifndef OBSTACLE_H
#define OBSTACLE_H

#include "map.h"
#include "snake.h"

#define OBSTACLE_PERCENT       5   // obstacles = this % of the map cells (at least 1)
#define OBSTACLE_SAFE_DISTANCE 3   // no obstacle within this many cells of the snake head

int GetObstacleCount(const Map *map);
int PlaceObstacles(Map *map, const Snake *snake, int count);

#endif
