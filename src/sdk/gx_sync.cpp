/*
 * GX synchronisation the SDK leaves implicit.
 *
 * On the console the GPU reads a texture when it draws with it, and a block the game
 * frees keeps its bytes until something reuses it, so freeing a texture right after
 * the draws that sample it is harmless. Aurora reads textures when its FIFO processor
 * reaches those draws, which may be after the game has freed (and, under the heap's
 * red zones, poisoned) or reused the block. skies_gx_drain closes the open primitive
 * and waits until aurora has processed every command written so far; the texture
 * heap calls it before it frees a block (src/engine/memory/fn_80005AD8.c). aurora's public
 * GXDrawDone would also do it, but it queues a draw-done token that runs the game's
 * draw-done callback.
 *
 * heap_free waits only when the block holds memory handed to aurora since the last drain
 * (skies_gx_drain_before_free; the tracking is in src/sdk/gx_objects.c). SKIES_FREE_DRAIN=always
 * waits before every free as before. SKIES_SHADOW=frees still waits before every free, and
 * stops when aurora reads a block during a wait the new rule would have skipped.
 */

#include "../../extern/aurora/lib/gx/fifo.hpp"

#include <dolphin/gx/GXAurora.h>

extern "C" {
#include "platform.h"
}

#include <atomic>
#include <cstdint>
#include <cstdlib>
#include <cstring>

extern "C" void skies_gx_end(void);

extern "C" void skies_gx_drain(void) {
    skies_gx_end();
    aurora::gx::fifo::drain();
    skies_gx_drained();
}

namespace {
enum class FreeDrain { Unknown, Handed, Always, Shadow };
FreeDrain free_drain = FreeDrain::Unknown;

/* The block a shadow wait would have skipped, while aurora drains. */
std::atomic<uintptr_t> shadow_begin{0};
std::atomic<uintptr_t> shadow_end{0};

void shadow_read(const void *data, size_t size) {
    const auto begin = reinterpret_cast<uintptr_t>(data);
    const uintptr_t block_begin = shadow_begin.load(std::memory_order_acquire);
    if (block_begin == 0) {
        return;
    }
    const uintptr_t block_end = shadow_end.load(std::memory_order_acquire);
    if (block_end > block_begin && begin < block_end && begin + size > block_begin) {
        skies_log(SKIES_LOG_FATAL, "skies::gx",
                  "SKIES_SHADOW=frees: aurora read %p (0x%zX bytes) from the block at 0x%zX (0x%zX bytes), "
                  "which heap_free would not have waited for",
                  data, size, static_cast<size_t>(block_begin), static_cast<size_t>(block_end - block_begin));
        abort();
    }
}

FreeDrain free_drain_mode() {
    if (free_drain == FreeDrain::Unknown) {
        const char *setting = std::getenv("SKIES_FREE_DRAIN");
        const char *shadow = std::getenv("SKIES_SHADOW");
        if (setting != nullptr && std::strcmp(setting, "always") == 0) {
            free_drain = FreeDrain::Always;
        } else if (shadow != nullptr && std::strstr(shadow, "frees") != nullptr) {
            free_drain = FreeDrain::Shadow;
            GXAuroraSetReadHook(shadow_read);
        } else {
            free_drain = FreeDrain::Handed;
        }
    }
    return free_drain;
}
} // namespace

/* A drain of the port's own, where the console has none: memory aurora may not have read yet is
 * about to be freed (heap_free) or written again (text.c's glyph ring). It drains everything,
 * the held commands too; gx_draw.c leaves its check for rewritten arrays to the next drain the
 * console has. */
extern "C" void skies_gx_drain_for_reuse(void) {
    skies_gx_free_drain(1);
    skies_gx_drain();
    skies_gx_free_drain(0);
}

/* heap_free's wait. While gx_draw.c holds commands back (late array copies, filled at the
 * frame's end or GXDrawDone), a block handed only to commands aurora already has waits for
 * those alone, so the free does not move when the late arrays are read; one handed to the
 * held commands drains them all. */
static void free_wait(const void *block, size_t size) {
    if (skies_gx_holding() && !skies_gx_handed_since_hold(block, size)) {
        aurora::gx::fifo::wait_published();
        skies_gx_published_drained();
        skies_barrier_lift(); /* aurora has read a frame it reads during this one (vi.c) */
        return;
    }
    skies_gx_drain_for_reuse();
}

extern "C" void skies_gx_drain_before_free(const void *block, size_t size) {
    skies_gx_arrays_freeing(block, size);
    switch (free_drain_mode()) {
    case FreeDrain::Always:
        free_wait(block, size);
        return;
    case FreeDrain::Handed:
        if (skies_gx_handed(block, size)) {
            free_wait(block, size);
        }
        return;
    case FreeDrain::Shadow:
    case FreeDrain::Unknown:
        if (skies_gx_handed(block, size)) {
            free_wait(block, size);
            return;
        }
        shadow_end.store(reinterpret_cast<uintptr_t>(block) + size, std::memory_order_release);
        shadow_begin.store(reinterpret_cast<uintptr_t>(block), std::memory_order_release);
        free_wait(block, size);
        shadow_begin.store(0, std::memory_order_release);
        shadow_end.store(0, std::memory_order_release);
        return;
    }
}
