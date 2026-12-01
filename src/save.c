// [AI-assisted: Claude Code] Load and save the total score.
// Desktop: one number in a small text file. Web: the same number in the
// browser's localStorage (a web page has no real file system, so a file would
// be gone as soon as the tab closes).
// Checked: desktop: no file gives 0; saving 1234 then loading gives 1234; saving
// again overwrites; a file with text or a negative number loads as 0.
// Web (real Chrome, tiny test page): nothing stored, "hello" and "-50" all load
// as 0; a stored 4200 loads as 4200; saving 777, 5 and 123456 reads back the
// same numbers and the value really appears in localStorage.
#include <stdio.h>
#include "save.h"

#if defined(PLATFORM_WEB)
#include <emscripten/emscripten.h>

// EM_JS lets us write a small JavaScript function and call it like a C one.
// An empty, broken or negative stored value counts as 0.
EM_JS(int, WebLoadTotal, (void), {
    var stored = localStorage.getItem("snakeTotalScore");
    if (stored === null) {
        return 0;
    }
    var value = parseInt(stored, 10);
    if (isNaN(value) || value < 0) {
        return 0;
    }
    return value;
});

EM_JS(void, WebSaveTotal, (int total), {
    localStorage.setItem("snakeTotalScore", String(total));
});

int LoadTotalScore(void)
{
    return WebLoadTotal();
}

void SaveTotalScore(int totalScore)
{
    WebSaveTotal(totalScore);
}

#else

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

#endif
