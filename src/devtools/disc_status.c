/*
 * --disc-error <message>:<first>-<last>: the drive reports an error between two frames, so
 * the game's disc-error screen (src/engine/platform/disc_error.c) can be looked at. The
 * messages are the game's: 0 fatal error, 1 no disc, 2 cover open, 3 wrong disc, 4 read
 * retry. Reads themselves go on working: only the status the game polls changes.
 */

#include "platform.h"

#include <stdio.h>

static int message = -1;
static unsigned int first, last;

int skies_disc_error_configure(const char *text) {
    if (sscanf(text, "%d:%u-%u", &message, &first, &last) != 3 || message < 0 || message > 4 || last < first) {
        message = -1;
        return 0;
    }
    return 1;
}

/*
 * Game: the drive status the disc-error check reads, as --disc-error says for its frames.
 * In: the drive's own status. Out: it, or the error's. Side effects: none.
 * Confirmed: each message seen in a run from the US and the European disc (2026-12-15).
 */
int skies_drive_status(int status) {
    static const int errors[] = {-1, 4, 5, 6, 11}; /* DVD_STATE_*: fatal, no disc, cover open, wrong disc, retry */
    unsigned int frame = skies_vi_frames();
    return message >= 0 && frame >= first && frame <= last ? errors[message] : status;
}
