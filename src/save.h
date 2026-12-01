// [AI-assisted: Claude Code] Remember the player's total score between runs, so
// it can unlock skins. The score is stored as one number in a small text file
// in the folder the game is started from.
// Checked: a saved number is read back unchanged (see save.c); the save file is
// listed in .gitignore so it is not pushed to GitHub.
#ifndef SAVE_H
#define SAVE_H

#define SAVE_FILE_NAME "snake_save.txt"

int LoadTotalScore(void);
void SaveTotalScore(int totalScore);

#endif
