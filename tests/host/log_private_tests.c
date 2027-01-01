/*
 * Tests of what the Android log leaves out (src/host/log_private.h).
 * tools/checks.sh builds and runs them under the units-only preset:
 *
 *     cmake --build --preset units-only --target log_private_tests
 *     build/units-only/log_private_tests
 */

#include "log_private.h"

#include <stdio.h>
#include <string.h>

static int failures;

static void check(const char *line, const char *wanted) {
    char got[256];
    skies_log_private(got, sizeof(got), line);
    if (strcmp(got, wanted) != 0) {
        printf("\"%s\"\n  gave   \"%s\"\n  wanted \"%s\"\n", line, got, wanted);
        failures++;
    }
}

int main(void) {
    char small[8];

    check("[INFO: skies::dvd] frame 12, 0.400 s: open /field/a099a.sct\n",
          "[INFO: skies::dvd] frame 12, 0.400 s: open /field/a099a.sct\n");
    check("the port's own folder is /storage/emulated/0/Android/data/io.github.itsendymion.skieseternal/files/\n",
          "the port's own folder is (app)/\n");
    check("/storage/emulated/0/Android/data/a.b/files/USA/Card A/x.gci is missing", "(app)/USA/Card A/x.gci is missing");
    check("disc found at /storage/1234-ABCD/Dana's games/Skies (USA).rvz\n", "disc found at (storage)/Skies (USA).rvz\n");
    check("\"/storage/emulated/0/Dana/pack\" is not a folder / file", "\"(storage)/pack\" is not a folder / file");
    check("/sdcard/Dana/a to /storage/emulated/0/Dana/b", "(storage)/a to (storage)/b");
    check("could not open content://com.android.externalstorage.documents/document/primary%3ADana%2FSkies.rvz: gone",
          "could not open (picked file).rvz: gone");
    check("disc content://x/document/primary%3ADana%2FSkies.rvz\n", "disc (picked file).rvz\n");
    check("disc content://x/document/msf%3A1234\n", "disc (picked file)\n");
    check("", "");

    skies_log_private(small, sizeof(small), "/storage/emulated/0/a");
    if (strcmp(small, "(storag") != 0) {
        printf("a line too long for its place gave \"%s\"\n", small);
        failures++;
    }
    if (failures == 0) {
        printf("log_private: all passed\n");
    }
    return failures != 0;
}
