/*
 * The port's own folder (docs/android.md): launcher.ini, the scripts folder (with its
 * mods) and, unless --card-dir names another, the memory card and aurora's controller
 * map. On the desktop it is SDL's pref path for "Skies Eternal", the folder aurora
 * would choose by itself. On Android the pref path is private to the app, so the port
 * uses the app's folder on shared storage instead
 * (/storage/emulated/0/Android/data/io.github.itsendymion.skieseternal/files), which
 * `adb push` and a computer's USB file transfer can reach: the player copies the disc,
 * font_western.bin and saves there, and the launcher finds them.
 *
 * In the Flatpak (docs/flatpak.md) SDL's pref path would be the sandbox's own
 * ~/.var/app/<app id>/data/Skies Eternal; the port keeps the folder the tarball uses,
 * ~/.local/share/Skies Eternal, which the Flatpak's permissions expose. Both downloads then
 * share the disc, font, settings and saves, and the player's README holds for both.
 *
 * Started by a game launcher that keeps the game's data with it (RecompLauncher, Quiver
 * Launcher: docs/launchers.md), the folder it names in RECOMPLAUNCHER_DATA wins over all
 * of these, so the launcher can back up, move and uninstall everything the port writes.
 *
 * The portable download (docs/portable.md) has portable.txt beside the program, and keeps
 * everything in userdata/ there instead, so nothing goes in the computer's own folders.
 */

#include "platform.h"

#include <SDL3/SDL_error.h>
#include <SDL3/SDL_init.h>
#include <SDL3/SDL_filesystem.h>
#include <SDL3/SDL_iostream.h>
#include <SDL3/SDL_stdinc.h>
#ifdef __ANDROID__
#include <SDL3/SDL_system.h>
#endif

#include <stdio.h>

#define MODULE "skies::host"

#if defined(__linux__) && !defined(__ANDROID__)
/* The host's data folder seen from inside a Flatpak: flatpak sets XDG_DATA_HOME to the
 * sandbox's, and passes the host's on as HOST_XDG_DATA_HOME when the host set one. */
static void flatpak_folder(char *folder, size_t size) {
    const char *data = SDL_getenv("HOST_XDG_DATA_HOME");
    const char *home = SDL_getenv("HOME");
    if (data != NULL && data[0] == '/') {
        snprintf(folder, size, "%s/Skies Eternal/", data);
    } else if (home != NULL && home[0] == '/') {
        snprintf(folder, size, "%s/.local/share/Skies Eternal/", home);
    } else {
        return;
    }
    if (!SDL_CreateDirectory(folder)) {
        skies_log(SKIES_LOG_WARNING, MODULE, "can't use %s from the Flatpak (%s): using the sandbox's folder",
                  folder, SDL_GetError());
        folder[0] = '\0';
    }
}
#endif

/* RECOMPLAUNCHER_DATA ending in a separator, made if it isn't there, or "" without it. */
static const char *launcher_data(void) {
    static char folder[1024];
    static int decided;
    if (!decided) {
        const char *data = SDL_getenv("RECOMPLAUNCHER_DATA");
        decided = 1;
        if (data != NULL && data[0] != '\0') {
            size_t length = SDL_strlen(data);
            const int separated = data[length - 1] == '/' || data[length - 1] == '\\';
            snprintf(folder, sizeof(folder), "%s%s", data, separated ? "" : "/");
            if (!SDL_CreateDirectory(folder)) {
                skies_log(SKIES_LOG_WARNING, MODULE, "can't use the game launcher's folder %s (%s)", folder,
                          SDL_GetError());
                folder[0] = '\0';
            }
        }
    }
    return folder;
}

const char *skies_launcher_data_folder(void) {
    const char *data = launcher_data();
    return data[0] != '\0' ? data : NULL;
}

/* userdata/ beside the program when portable.txt is there too, else "". Android's program is
 * in an APK, a Mac app's is inside its bundle and the Flatpak's folder is read-only. */
static const char *portable_data(void) {
    static char folder[1024];
#if !defined(__ANDROID__) && !defined(__APPLE__)
    static int decided;
    if (!decided) {
        const char *base = SDL_GetBasePath();
        char marker[1024];
        decided = 1;
        if (base != NULL && SDL_getenv("FLATPAK_ID") == NULL) {
            snprintf(marker, sizeof(marker), "%sportable.txt", base);
            if (SDL_GetPathInfo(marker, NULL)) {
                /* The separator base ends in, so that Windows shows the player one kind. */
                snprintf(folder, sizeof(folder), "%suserdata%c", base, base[SDL_strlen(base) - 1]);
            }
        }
    }
#endif
    return folder;
}

const char *skies_portable_problem(void) {
    static char problem[1400];
    const char *folder = portable_data();
    char probe[1100];
    SDL_IOStream *file;
    if (folder[0] == '\0' || launcher_data()[0] != '\0') {
        return NULL;
    }
    snprintf(probe, sizeof(probe), "%swrite-test.tmp", folder);
    file = SDL_CreateDirectory(folder) ? SDL_IOFromFile(probe, "wb") : NULL;
    if (file != NULL) {
        SDL_CloseIO(file);
        SDL_RemovePath(probe);
        return NULL;
    }
    snprintf(problem, sizeof(problem),
             "This portable version keeps your saves and settings beside the game, but it can't write to\n%s\n\n"
             "Move the SkiesEternal folder somewhere you can write to, such as your Documents, and start it again.",
             folder);
    return problem;
}

int skies_portable(void) { return launcher_data()[0] == '\0' && portable_data()[0] != '\0'; }

const char *skies_kept_folder(void) {
    const char *data = launcher_data()[0] != '\0' ? launcher_data() : portable_data();
    return data[0] != '\0' ? data : NULL;
}

const char *skies_cache_folder(void) {
    static char folder[1024];
    static int decided;
    if (!decided) {
        const char *data = skies_kept_folder();
        decided = 1;
        if (data != NULL) {
            snprintf(folder, sizeof(folder), "%scache/", data);
            if (!SDL_CreateDirectory(folder)) {
                skies_log(SKIES_LOG_WARNING, MODULE, "can't make %s (%s): the shader cache goes in the port's own folder",
                          folder, SDL_GetError());
                folder[0] = '\0';
            }
        }
    }
    return folder[0] != '\0' ? folder : NULL;
}

const char *skies_user_folder(void) {
    static char folder[1024];
    static int decided;
    if (!decided) {
        decided = 1;
        if (skies_kept_folder() != NULL) {
            snprintf(folder, sizeof(folder), "%s", skies_kept_folder());
        }
#ifdef __ANDROID__
        if (folder[0] == '\0') {
            /* getExternalFilesDir, which Android creates when it answers. */
            const char *external = SDL_GetAndroidExternalStoragePath();
            if (external != NULL && (SDL_GetAndroidExternalStorageState() & SDL_ANDROID_EXTERNAL_STORAGE_WRITE) != 0) {
                snprintf(folder, sizeof(folder), "%s/", external);
            } else {
                skies_log(SKIES_LOG_WARNING, MODULE,
                          "no shared storage folder (%s): using the app's private folder, which a computer can't reach",
                          SDL_GetError());
            }
        }
#endif
#if defined(__linux__) && !defined(__ANDROID__)
        if (folder[0] == '\0' && SDL_getenv("FLATPAK_ID") != NULL) {
            flatpak_folder(folder, sizeof(folder));
        }
#endif
        if (folder[0] == '\0') {
            char *pref = SDL_GetPrefPath(NULL, "Skies Eternal");
            if (pref == NULL) {
                skies_log(SKIES_LOG_WARNING, MODULE, "no folder of the port's own: %s", SDL_GetError());
            } else {
                snprintf(folder, sizeof(folder), "%s", pref);
                SDL_free(pref);
            }
        }
        if (folder[0] != '\0') {
            skies_log(SKIES_LOG_INFO, MODULE, "the port's own folder is %s", folder);
        }
    }
    return folder[0] != '\0' ? folder : NULL;
}

void skies_app_identity(void) {
#if defined(__linux__) && !defined(__ANDROID__)
    /* Wayland's app id and X11's window class come from this, else from the executable's
     * name; in the Flatpak they must be its app id, which names its desktop entry, for the
     * desktop to give the window the entry's name and icon. */
    const char *flatpak = SDL_getenv("FLATPAK_ID");
    if (flatpak != NULL && flatpak[0] != '\0') {
        SDL_SetAppMetadataProperty(SDL_PROP_APP_METADATA_IDENTIFIER_STRING, flatpak);
    }
#endif
}
