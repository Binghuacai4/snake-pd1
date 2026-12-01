// [AI-assisted: Claude Code] Booster system: Speed Booster, Size Reducer,
// Extra Life. Some foods are stars; when a star appears, rand() decides which
// booster it is, and each booster has its own star color. All numbers you may want
// to tweak live in the defines below.
// Checked: compiles together with snake.c and main.c with no warnings; the
// values below were exercised by the tests listed in booster.c.
#ifndef BOOSTER_H
#define BOOSTER_H

#include "map.h"
#include "snake.h"

#define BOOSTER_SPAWN_PERCENT   25     // chance that a new food is a star
#define BOOSTER_SPEED_SECONDS   5.0f   // how long Speed Booster lasts
#define BOOSTER_SPEED_FACTOR    2.0f   // step time is divided by this while active
#define BOOSTER_SHRINK_AMOUNT   3      // segments removed by Size Reducer
#define BOOSTER_MESSAGE_SECONDS 2.0f   // how long "Got: ..." stays on screen
#define SPEED_FOOD_COUNT        3      // foods kept on the map during Speed Booster
#define SCORE_PER_FOOD          100    // points for one food
#define SCORE_SPEED_MULTIPLIER  3      // points are multiplied by this during Speed Booster

typedef enum {
    BOOSTER_SPEED,
    BOOSTER_SIZE_REDUCER,
    BOOSTER_EXTRA_LIFE,
    BOOSTER_COUNT        // not a real booster: the number of types
} BoosterType;

// Everything the booster system remembers (lives, timers).
typedef struct {
    int lives;                // crashes the player can still survive + 1
    float speedTimeLeft;      // seconds of Speed Booster left (0 = inactive)
    BoosterType lastType;     // last booster picked up, for the HUD message
    float messageTimeLeft;    // seconds the pickup message is still shown
} BoosterState;

void ResetBoosters(BoosterState *state);
int RollBoosterSpawn(void);
BoosterType RollBoosterType(void);
int IsBoosterCell(CellType cell);
BoosterType CellToBooster(CellType cell);
CellType BoosterToCell(BoosterType type);
void ApplyBooster(BoosterState *state, Snake *snake, BoosterType type);
void UpdateBoosters(BoosterState *state, float deltaTime);
float GetStepInterval(const BoosterState *state, float baseInterval);
int GetFoodScore(const BoosterState *state);
int GetTargetFoodCount(const BoosterState *state);
const char *BoosterName(BoosterType type);

#endif
