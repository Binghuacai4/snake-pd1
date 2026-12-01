// [AI-assisted: Claude Code] Snake skins: a name plus a head color and a body
// color. The player picks one on the skin screen and DrawSnake uses it.
// Red, yellow and gray are NOT used on purpose: they already mean food,
// booster food and obstacles on the map.
// Checked: all 6 skins have a name, a head color different from the body color,
// no red / yellow / gray, and no two skins share a body color.
#ifndef SKIN_H
#define SKIN_H

#include "raylib.h"

#define SKIN_COUNT 6

// Total score needed to unlock each skin (the first skin is free).
// One food is worth 100 points (SCORE_PER_FOOD in booster.h), so the first
// unlock needs just one food. Raise these if skins unlock too fast.
#define SKIN_UNLOCK_OCEAN_BLUE     100
#define SKIN_UNLOCK_SUNSET_ORANGE  300
#define SKIN_UNLOCK_CANDY_PINK     600
#define SKIN_UNLOCK_ROYAL_PURPLE  1000
#define SKIN_UNLOCK_GHOST_WHITE   1500

typedef struct {
    const char *name;
    Color head;
    Color body;
} Skin;

int GetSkinCount(void);
Skin GetSkin(int index);
int GetSkinUnlockScore(int index);
int IsSkinUnlocked(int index, int totalScore);
int CountUnlockedSkins(int totalScore);

#endif
