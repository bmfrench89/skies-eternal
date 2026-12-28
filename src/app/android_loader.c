/*
 * Android: puts the game's library at the same address in every run, for save states.
 *
 * A save state holds the game's memory with its pointers into the program (the development notes
 * save-states.md, "The program"). Android places a library wherever there is room, and an app can't
 * ask for another start of itself without that as the Mac's does. But a library can be loaded into
 * memory reserved for it. SkiesActivity loads this small one first: it reserves the place and loads
 * libmain.so there, so that the activity's own load of "main", which follows, finds it loaded.
 *
 * When the place is taken the game's library is loaded wherever Android likes, as before, and a
 * state is only for the session that saved it (skies_state_refusal).
 */

#include <android/dlext.h>
#include <android/log.h>
#include <dlfcn.h>
#include <jni.h>
#include <stdint.h>
#include <sys/mman.h>

#define TAG "skies::loader"

/* Below 2^39, all the address space some devices' kernels give an app, and far from both ends,
 * where Android puts what it loads. MEM1 follows at 0x2180000000 (aurora, OSMemory.cpp). */
#define PLACE 0x2000000000ull
#define ROOM 0x40000000ull

JNIEXPORT jint JNICALL JNI_OnLoad(JavaVM *vm, void *reserved) {
    void *const wanted = (void *)(uintptr_t)PLACE;
    void *place = mmap(wanted, ROOM, PROT_NONE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_NORESERVE, -1, 0);
    (void)vm;
    (void)reserved;
    if (place == wanted) {
        android_dlextinfo how = {0};
        how.flags = ANDROID_DLEXT_RESERVED_ADDRESS;
        how.reserved_addr = place;
        how.reserved_size = ROOM;
        if (android_dlopen_ext("libmain.so", RTLD_NOW, &how) != NULL) {
            return JNI_VERSION_1_6; /* what is left of the room stays reserved */
        }
        __android_log_print(ANDROID_LOG_WARN, TAG, "the game was not loaded at its place: %s", dlerror());
    } else {
        __android_log_print(ANDROID_LOG_WARN, TAG, "the game's place is taken");
    }
    if (place != MAP_FAILED) {
        munmap(place, ROOM);
    }
    return JNI_VERSION_1_6;
}
