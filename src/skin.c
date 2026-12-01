// [AI-assisted: Claude Code] Skin table, written as a switch so there is no
// global array (the project must not use global variables).
// Checked: GetSkin(-1) and GetSkin(99) fall back to the first skin; a skin is
// locked one point below its threshold and unlocked exactly at it (100, 300,
// 600, 1000, 1500); the first skin is always unlocked; 1500 unlocks all 6.
#include "skin.h"

int GetSkinCount(void)
{
    return SKIN_COUNT;
}

// Total score needed to unlock skin `index` (0 means free from the start).
int GetSkinUnlockScore(int index)
{
    switch (index) {
    case 1:
        return SKIN_UNLOCK_OCEAN_BLUE;
    case 2:
        return SKIN_UNLOCK_SUNSET_ORANGE;
    case 3:
        return SKIN_UNLOCK_CANDY_PINK;
    case 4:
        return SKIN_UNLOCK_ROYAL_PURPLE;
    case 5:
        return SKIN_UNLOCK_GHOST_WHITE;
    default:
        return 0;
    }
}

// 1 if a player with this total score may use skin `index`.
int IsSkinUnlocked(int index, int totalScore)
{
    if (totalScore >= GetSkinUnlockScore(index)) {
        return 1;
    }
    return 0;
}

// How many skins this total score has unlocked. Used to tell, after a round,
// whether the player just unlocked something new.
int CountUnlockedSkins(int totalScore)
{
    int count = 0;
    for (int i = 0; i < SKIN_COUNT; i++) {
        count += IsSkinUnlocked(i, totalScore);
    }
    return count;
}

// Return the skin with this index. An index outside 0..SKIN_COUNT-1 falls back
// to the first skin, so a bad number can never give an empty skin.
// To add a skin: add a case here and raise SKIN_COUNT in skin.h.
Skin GetSkin(int index)
{
    Skin skin;

    switch (index) {
    case 1:
        skin.name = "Ocean Blue";
        skin.head = SKYBLUE;
        skin.body = BLUE;
        break;
    case 2:
        skin.name = "Sunset Orange";
        skin.head = ORANGE;
        skin.body = (Color){ 200, 100, 0, 255 };
        break;
    case 3:
        skin.name = "Candy Pink";
        skin.head = PINK;
        skin.body = MAGENTA;
        break;
    case 4:
        skin.name = "Royal Purple";
        skin.head = VIOLET;
        skin.body = PURPLE;
        break;
    case 5:
        skin.name = "Ghost White";
        skin.head = WHITE;
        skin.body = LIGHTGRAY;
        break;
    default:
        skin.name = "Classic Green";
        skin.head = GREEN;      // raylib's GREEN is the bright one, LIME the darker one
        skin.body = LIME;
        break;
    }
    return skin;
}
