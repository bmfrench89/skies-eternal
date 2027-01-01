#ifndef SKIES_LOG_PRIVATE_H
#define SKIES_LOG_PRIVATE_H

#include <stddef.h>

/*
 * Writes `line` to `out` (always ended, cut at `size`) without the folders a player keeps
 * things in, for the log they share from Android (docs/android.md, "The log and crash
 * reports"):
 *
 *     /storage/emulated/0/Android/data/<app>/files/USA/Card A   (app)/USA/Card A
 *     /storage/emulated/0/Games/Dana's/Skies.rvz                (storage)/Skies.rvz
 *     content://com.android.externalstorage.../Skies.rvz        (picked file).rvz
 *
 * A path may have spaces and nothing says where it ends, so its folders go up to the last
 * slash of the line (or of the quotes around it): more may be hidden than the path, never less.
 */
void skies_log_private(char *out, size_t size, const char *line);

#endif
