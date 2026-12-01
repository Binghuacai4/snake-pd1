// [AI-assisted: Claude Code] Booster system implementation.
// Checked: Extra Life adds a life; Speed Booster halves the step interval,
// lasts 5 s (6 s of updates ends it) and restarts when eaten again; Size
// Reducer cuts 3 segments and never goes below length 1; over 3000 rolls all
// three types appear about equally and about 24 % of foods are booster foods.
#include <stdlib.h>
#include "booster.h"

// Start a new game: one life, no active effects.
void ResetBoosters(BoosterState *state)
{
    state->lives = 1;
    state->speedTimeLeft = 0.0f;
    state->lastType = BOOSTER_SPEED;
    state->messageTimeLeft = 0.0f;
}

// Return 1 if the next food should be a booster food (BOOSTER_SPAWN_PERCENT %).
int RollBoosterSpawn(void)
{
    if (rand() % 100 < BOOSTER_SPAWN_PERCENT) {
        return 1;
    }
    return 0;
}

// Pick one of the three boosters at random (spec: decided with rand()).
BoosterType RollBoosterType(void)
{
    return (BoosterType)(rand() % BOOSTER_COUNT);
}

// [AI-assisted: Claude Code] 1 if this map cell holds a star (of any color).
// Checked: true for the three star cells; false for empty, food and obstacle cells.
int IsBoosterCell(CellType cell)
{
    if (cell == CELL_STAR_SPEED || cell == CELL_STAR_REDUCER || cell == CELL_STAR_LIFE) {
        return 1;
    }
    return 0;
}

// [AI-assisted: Claude Code] Which booster a star cell stands for. Only call it
// for a cell where IsBoosterCell() is 1 (any other cell gives Speed Booster).
// Checked: each star cell maps to its own booster, and mapping a booster to a cell and
// back gives the same booster for all three.
BoosterType CellToBooster(CellType cell)
{
    switch (cell) {
    case CELL_STAR_REDUCER:
        return BOOSTER_SIZE_REDUCER;
    case CELL_STAR_LIFE:
        return BOOSTER_EXTRA_LIFE;
    default:
        return BOOSTER_SPEED;
    }
}

// [AI-assisted: Claude Code] The star cell that holds a given booster.
// Checked: the three boosters give three different star cells, and IsBoosterCell()
// is true for each of them.
CellType BoosterToCell(BoosterType type)
{
    switch (type) {
    case BOOSTER_SIZE_REDUCER:
        return CELL_STAR_REDUCER;
    case BOOSTER_EXTRA_LIFE:
        return CELL_STAR_LIFE;
    default:
        return CELL_STAR_SPEED;
    }
}

// Apply the effect of one booster. The switch has one case per booster, so it
// is easy to see (and change) what each one does.
void ApplyBooster(BoosterState *state, Snake *snake, BoosterType type)
{
    switch (type) {
    case BOOSTER_SPEED:
        state->speedTimeLeft = BOOSTER_SPEED_SECONDS;   // re-eating restarts it
        break;
    case BOOSTER_SIZE_REDUCER:
        ShrinkSnake(snake, BOOSTER_SHRINK_AMOUNT);
        break;
    case BOOSTER_EXTRA_LIFE:
        state->lives++;
        break;
    case BOOSTER_COUNT:
        break;   // not a real booster; only here so the switch covers every value
    }
    state->lastType = type;
    state->messageTimeLeft = BOOSTER_MESSAGE_SECONDS;
}

// Count the timers down. Call once per frame while the game is running.
void UpdateBoosters(BoosterState *state, float deltaTime)
{
    if (state->speedTimeLeft > 0.0f) {
        state->speedTimeLeft -= deltaTime;
        if (state->speedTimeLeft < 0.0f) {
            state->speedTimeLeft = 0.0f;
        }
    }
    if (state->messageTimeLeft > 0.0f) {
        state->messageTimeLeft -= deltaTime;
        if (state->messageTimeLeft < 0.0f) {
            state->messageTimeLeft = 0.0f;
        }
    }
}

// Seconds per snake step: shorter while Speed Booster is active.
float GetStepInterval(const BoosterState *state, float baseInterval)
{
    if (state->speedTimeLeft > 0.0f) {
        return baseInterval / BOOSTER_SPEED_FACTOR;
    }
    return baseInterval;
}

// [AI-assisted: Claude Code] Points for eating one food right now: triple while
// Speed Booster is active (the faster snake is harder to control, so it pays more).
// Checked: the test gives 100 normally, 300 during Speed (still 300 after
// picking Extra Life) and 100 again after it ends.
int GetFoodScore(const BoosterState *state)
{
    if (state->speedTimeLeft > 0.0f) {
        return SCORE_PER_FOOD * SCORE_SPEED_MULTIPLIER;
    }
    return SCORE_PER_FOOD;
}

// [AI-assisted: Claude Code] How many foods the map should hold right now:
// SPEED_FOOD_COUNT while Speed Booster is active (more food to grab at triple
// points), otherwise just one.
// Checked: the test gives 1 normally, 3 during Speed and 1 again after it
// ends; in play, the map shows 3 foods during Speed.
int GetTargetFoodCount(const BoosterState *state)
{
    if (state->speedTimeLeft > 0.0f) {
        return SPEED_FOOD_COUNT;
    }
    return 1;
}

// Text shown to the player.
const char *BoosterName(BoosterType type)
{
    switch (type) {
    case BOOSTER_SPEED:
        return "Speed Booster";
    case BOOSTER_SIZE_REDUCER:
        return "Size Reducer";
    case BOOSTER_EXTRA_LIFE:
        return "Extra Life";
    case BOOSTER_COUNT:
        break;
    }
    return "?";
}
