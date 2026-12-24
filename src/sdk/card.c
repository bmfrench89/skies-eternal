/*
 * CARD adapters (config/bridge.json "adapters").
 *
 * The SDK's CARDInit takes no arguments; aurora's takes the game and maker codes
 * that name the save files (include/dolphin/card.h). The game's own disc header
 * says GEAE and 8P.
 */

#include "bridge.h"
#include "platform.h"

#include <aurora/card.h>

#include <errno.h>
#include <string.h>
#include <sys/stat.h>

#ifdef _WIN32
#include <direct.h>
#define make_directory(path) _mkdir(path)
#else
#define make_directory(path) mkdir(path, 0755)
#endif

#define MODULE "skies::card"

/* Makes `path` and its parents; 0 when one cannot be made. */
static int make_directories(char *path) {
    /* Windows paths may use either separator, and start with a drive such as C:. */
    char *start = path[0] != '\0' && path[1] == ':' && path[2] != '\0' ? path + 3 : path + 1;

    for (char *slash = start + strcspn(start, "/\\");; slash = slash + 1 + strcspn(slash + 1, "/\\")) {
        char separator = *slash;

        if (separator == '\0') {
            slash = NULL;
        } else {
            *slash = '\0';
        }
        int made = make_directory(path) == 0 || errno == EEXIST;
        if (slash != NULL) {
            *slash = separator;
        }
        if (!made) {
            return 0;
        }
        if (slash == NULL || slash[1] == '\0') {
            return 1;
        }
    }
}

/* --card-dir is passed to aurora as its user folder (src/app/main.c), whose USA/Card A
 * aurora takes for slot A when CARDInit runs. CARDSetBasePath would set the folder
 * alone, but it names the region from aurora's 4-byte game code with strlen, which reads
 * past it (an ASan global-buffer-overflow in get_card_region). This makes the folder. */
int skies_card_configure(const char *directory) {
    char folder[1100];

    if (directory[0] == '\0' || strlen(directory) > 1024) {
        skies_log(SKIES_LOG_ERROR, MODULE, "--card-dir: the path is empty or too long");
        return 0;
    }
    snprintf(folder, sizeof(folder), "%s/USA/Card A", directory);
    if (!make_directories(folder)) {
        skies_log(SKIES_LOG_ERROR, MODULE, "--card-dir: cannot make \"%s\": %s", folder, strerror(errno));
        return 0;
    }
    return 1;
}

/* CARDInit: aurora mounts slot A's GCI folder, <user folder>/USA/Card A (the per-user
 * folder, or --card-dir), and formats an empty one. --import-card's saves go into the
 * folder here, and aurora reopens it to see them. */
void fn_80245758(void) {
    char path[1100];

    CARDInit("GEAE", "8P");
    if (skies_save_files_import() > 0) {
        aurora_card_remount(0);
    }
    if (aurora_card_get_path("GEAE", AURORA_CARD_GCI_DIRECTORY, 0, path, sizeof(path)) != 0) {
        skies_log(SKIES_LOG_INFO, MODULE, "memory card in slot A: %s", path);
    }
}

/* CARDProbeEx: the SDK lets either size pointer be NULL, as memory_card_service_channel passes them;
 * aurora's form writes both unchecked, so the adapter supplies its own. */
s32 fn_80248708(s32 chan, s32 *memSize, s32 *sectorSize) {
    s32 memory = 0;
    s32 sector = 0;
    s32 result = CARDProbeEx(chan, &memory, &sector);

    if (memSize != NULL) {
        *memSize = memory;
    }
    if (sectorSize != NULL) {
        *sectorSize = sector;
    }
    return result;
}

/*
 * Reads and writes of the game's save file (src/formats/save_data.c): retail keeps
 * the save image big-endian on the card, the port keeps it in host order. The write
 * goes out from a converted copy, so the game's buffer is untouched; a read is
 * converted in place before the game sees it. Aurora runs the async forms at once and
 * calls their callback before returning, so these do the same after converting.
 */

/* CARDReadAsync */
s32 fn_8024A324(const CARDFileInfo *fileInfo, void *addr, s32 length, s32 offset, CARDCallback callback) {
    s32 result;

    skies_barrier_before_write(addr, (size_t)length); /* the host's read does not fault: it fails */
    result = CARDRead(fileInfo, addr, length, offset);
    skies_barrier_write_done(addr);

    if (result == CARD_RESULT_READY && offset == 0) {
        skies_save_file_from_retail(addr, (unsigned int)length);
    }
    if (callback != NULL) {
        callback(fileInfo->chan, result);
    }
    return result;
}

/* CARDRead */
s32 fn_8024A46C(const CARDFileInfo *fileInfo, void *addr, s32 length, s32 offset) {
    return fn_8024A324(fileInfo, addr, length, offset, NULL);
}

/* CARDWriteAsync */
s32 fn_8024A6D4(const CARDFileInfo *fileInfo, const void *addr, s32 length, s32 offset, CARDCallback callback) {
    void *copy = NULL;
    s32 result;

    if (skies_scene_active()) { /* the cutscene viewer: its made-up game is never saved */
        if (callback != NULL) {
            callback(fileInfo->chan, CARD_RESULT_NOCARD);
        }
        return CARD_RESULT_NOCARD;
    }
    if (offset == 0 && length > 0) {
        copy = malloc((size_t)length);
        if (copy != NULL) {
            memcpy(copy, addr, (size_t)length);
            if (skies_save_file_to_retail(copy, (unsigned int)length)) {
                addr = copy;
            }
        }
    }
    result = CARDWrite(fileInfo, addr, length, offset);
    free(copy);
    if (callback != NULL) {
        callback(fileInfo->chan, result);
    }
    return result;
}
