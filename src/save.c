// [AI-assisted: Claude Code] Load and save the total score.
// Checked: no file gives 0; saving 1234 then loading gives 1234; saving again
// overwrites instead of appending; a file with text or with a negative number
// loads as 0.
#include <stdio.h>
#include "save.h"

// Read the saved total. A missing file (first run), an unreadable file or a
// negative number all give 0, so a bad file can never break the game.
int LoadTotalScore(void)
{
    FILE *file = fopen(SAVE_FILE_NAME, "r");
    if (file == NULL) {
        return 0;
    }

    int total = 0;
    if (fscanf(file, "%d", &total) != 1 || total < 0) {
        total = 0;
    }
    fclose(file);
    return total;
}

// Write the total, replacing the old file. If the file cannot be opened (for
// example a read-only folder) we just skip saving; the game keeps running.
void SaveTotalScore(int totalScore)
{
    FILE *file = fopen(SAVE_FILE_NAME, "w");
    if (file == NULL) {
        return;
    }
    fprintf(file, "%d\n", totalScore);
    fclose(file);
}
