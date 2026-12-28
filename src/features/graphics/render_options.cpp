/*
 * The renderer's options (docs/graphics-options.md): texture filtering, anisotropic
 * filtering, MSAA, the resolution the picture is drawn at, the renderer (aurora's backend),
 * and the FPS counter. Port enhancements with no console counterpart, each off (as the
 * console drew it) by default. The ideas follow the Skies recomp's settings menu; the code
 * is the port's own, in the itsendymion/aurora fork (aurora_set_texture_filtering,
 * aurora_set_msaa) and here.
 *
 * The flags are read before aurora starts (main.c); what needs a device waits for
 * skies_render_options_apply, which main calls once aurora is up and the launcher, if it
 * opened, has closed, before the game's first frame, and the options in the game after a change
 * (src/features/options).
 */

#include <aurora/aurora.h>
#include <aurora/gfx.h>
#include <aurora/imgui.h>
#include <dolphin/vi.h>

#include <SDL3/SDL_timer.h>

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

#define MODULE "skies::render"

/* skies_render_options_apply lets go of aurora's normal buffer. */
#include "../../../extern/aurora/lib/webgpu/gpu.hpp"
#include "../savestate/save_state.h"

extern "C" {
#include "platform.h"
}

namespace {

unsigned msaa_samples = 1;
int resolution_scale; /* 0: the window's own size */
unsigned msaa_applied = 1;
int resolution_applied;
bool show_fps;
int renderer_guarded; /* a renderer was asked for and its start is not yet known to be good */

/* The renderer choices the launcher and --renderer name, and aurora's backend for each. */
struct Renderer {
    const char *name;
    AuroraBackend backend;
};
constexpr Renderer kRenderers[] = {
    {"auto", BACKEND_AUTO},         {"d3d12", BACKEND_D3D12},   {"d3d11", BACKEND_D3D11},
    {"vulkan", BACKEND_VULKAN},     {"metal", BACKEND_METAL},   {"opengl", BACKEND_OPENGL},
    {"opengles", BACKEND_OPENGLES},
};

/* The file that says a chosen renderer's start is under way: written before aurora opens the
 * window, removed once frames have been shown. Found at the next start, it means the last
 * one never got that far (a crash or a hang as the renderer started). */
std::string guard_path() {
    const char *folder = skies_user_folder();
    return std::string(folder != nullptr ? folder : "") + "renderer_starting.txt";
}

} // namespace

/*
 * skies_texture_filtering_configure (port; --texture-filter and --anisotropy, src/app/main.c).
 * Game: none.
 * In: the filter ("sharp", "smooth", or NULL for the game's own) and the anisotropy ("2" to
 *   "16", or NULL for the game's own, which on Skies is 1x).
 * Out: 1, or 0 having logged why a value is not one of those.
 * Side effects: aurora_set_texture_filtering, which applies to perspective draws from the
 *   next texture bound; the 2D overlay keeps the game's own filters.
 * Confirmed: Mac replay suite (s37, opening), 2026-12-20: --texture-filter sharp makes floors,
 *   walls and hulls nearest (15% of the cabin floor's pixels change) and leaves the HUD and
 *   text; smooth changes 0.1-1.4% (the hulls); --anisotropy 16 0.4-1.9%. Game state (random
 *   draws, battles, card files) matches main's with each (docs/graphics-options.md).
 */
extern "C" int skies_texture_filtering_configure(const char *filter, const char *anisotropy) {
    AuroraTextureFilter mode = AURORA_TEXTURE_FILTER_GAME;
    unsigned long level = 0;
    if (filter != nullptr) {
        if (std::strcmp(filter, "sharp") == 0) {
            mode = AURORA_TEXTURE_FILTER_NEAREST;
        } else if (std::strcmp(filter, "smooth") == 0) {
            mode = AURORA_TEXTURE_FILTER_LINEAR;
        } else if (std::strcmp(filter, "game") != 0) {
            skies_log(SKIES_LOG_ERROR, MODULE, "--texture-filter=%s: expected sharp, smooth or game", filter);
            return 0;
        }
    }
    if (anisotropy != nullptr) {
        char *end = nullptr;
        level = std::strtoul(anisotropy, &end, 10);
        if (end == anisotropy || *end != '\0' || (level != 1 && level != 2 && level != 4 && level != 8 && level != 16)) {
            skies_log(SKIES_LOG_ERROR, MODULE, "--anisotropy=%s: expected 1, 2, 4, 8 or 16", anisotropy);
            return 0;
        }
    }
    aurora_set_texture_filtering(mode, (uint16_t)level);
    if (mode != AURORA_TEXTURE_FILTER_GAME || level > 1) {
        skies_log(SKIES_LOG_INFO, MODULE, "textures: %s filtering, anisotropy %s",
                  mode == AURORA_TEXTURE_FILTER_NEAREST  ? "sharp"
                  : mode == AURORA_TEXTURE_FILTER_LINEAR ? "smooth"
                                                         : "the game's",
                  level > 1 ? anisotropy : "the game's");
    }
    return 1;
}

/* --msaa <samples>: 1 (off) or 4. Applied by skies_render_options_apply. */
extern "C" int skies_msaa_configure(const char *samples) {
    char *end = nullptr;
    const unsigned long value = std::strtoul(samples, &end, 10);
    if (end == samples || *end != '\0' || (value != 1 && value != 4)) {
        skies_log(SKIES_LOG_ERROR, MODULE, "--msaa=%s: expected 1 or 4 samples", samples);
        return 0;
    }
    msaa_samples = (unsigned)value;
    return 1;
}

/* --resolution <n>: the picture drawn at n times the GameCube's 640x480 (at the window's
 * shape), 1 to 8, or 0 for the window's own size. Applied by skies_render_options_apply. */
extern "C" int skies_resolution_configure(const char *scale) {
    char *end = nullptr;
    const long value = std::strtol(scale, &end, 10);
    if (end == scale || *end != '\0' || value < 0 || value > 8) {
        skies_log(SKIES_LOG_ERROR, MODULE, "--resolution=%s: expected 1 to 8 (times 480 lines)", scale);
        return 0;
    }
    resolution_scale = (int)value;
    return 1;
}

extern "C" void skies_show_fps_enable(int on) { show_fps = on != 0; }

/*
 * skies_render_options_apply (port; after aurora_initialize and the launcher, src/app/main.c).
 * Game: none.
 * In: none; the options configured above, and whether a look that reads the scene's normal
 *   buffer is on (cel shading's ink, Valkyria, sun shafts, real clouds).
 * Out: nothing.
 * Side effects: aurora_set_msaa, unless one of those looks is on, which wins (logged): aurora's
 *   normal buffer has one sample, so with MSAA they lose the inner lines and the shapes they
 *   read from it (docs/cel-shading.md). VISetFrameBufferScale for --resolution, with the area
 *   resampler fitting the picture to the window (a box filter: shrinking 4x to the window
 *   averages every pixel it covers, and growing 1x keeps the pixels square and crisp).
 *   aurora_want_normals for those looks. aurora else turns the buffer on for the frame after the
 *   first that asks, which needs every pipeline anew: just after a save state was loaded in a
 *   new process, one picture was mostly dark (god rays, Mac, 2026-12-24).
 * Confirmed: Mac replay suite (s37, opening), 2026-12-20: --msaa 4 blends the spar's steps with
 *   no seams on decks, floors or rigging; --resolution 1 and 3 capture 640x480 and 1920x1440
 *   with post effects and HUD in place; game state matches main's (docs/graphics-options.md).
 */
extern "C" void skies_render_options_apply(void) {
    const char *look = skies_painterly_enabled()     ? "--valkyria"
                       : skies_cel_shade_outlines()  ? "--cel-shade's ink"
                       : skies_god_rays_enabled()    ? "--god-rays"
                       : skies_real_clouds_wanted()  ? "--real-clouds"
                                                     : nullptr;
    if (look != nullptr) {
        aurora_want_normals(); /* from the first frame: turning them on later costs a frame's draws */
    }
    const unsigned samples = look != nullptr ? 1 : msaa_samples;
    if (samples != msaa_samples) {
        skies_log(SKIES_LOG_WARNING, MODULE, "--msaa is off: %s reads the scene's normals, which MSAA can't keep", look);
    }
    if (samples != msaa_applied) {
        if (samples > 1 && aurora::webgpu::g_graphicsConfig.normalBuffer) {
            /* A look that read the normals was on until now, and aurora refuses MSAA while it keeps
             * them. aurora_set_msaa makes the targets anew, without them. */
            skies_state_settle_renderer();
            aurora::webgpu::g_graphicsConfig.normalBuffer = false;
            aurora::webgpu::g_normalBuffer = {};
        }
        const uint32_t applied = aurora_set_msaa(samples);
        skies_log(SKIES_LOG_INFO, MODULE, "MSAA: %u samples%s", applied,
                  applied != samples ? " (the device would not take more)" : "");
        msaa_applied = samples;
    }
    if (resolution_scale != resolution_applied) {
        aurora_set_resampler(resolution_scale > 0 ? SAMPLER_AREA : SAMPLER_BILINEAR);
        VISetFrameBufferScale((float)resolution_scale);
        if (resolution_scale > 0) {
            skies_log(SKIES_LOG_INFO, MODULE, "resolution: %dx the GameCube's 480 lines", resolution_scale);
        } else {
            skies_log(SKIES_LOG_INFO, MODULE, "resolution: the window's");
        }
        resolution_applied = resolution_scale;
    }
}

/*
 * skies_renderer_choose (port; --renderer, src/app/main.c, before aurora_initialize).
 * Game: none.
 * In: the renderer asked for ("d3d12", "vulkan", ...; NULL or "auto" for aurora's own pick).
 * Out: aurora's backend for it, or BACKEND_AUTO: for an unknown name (logged), and when the
 *   last start with a chosen renderer never showed its frames (its guard file is still there;
 *   logged, and *fell_back set so the launcher's setting goes back to Automatic).
 * Side effects: writes the guard file for a chosen renderer; skies_renderer_started removes
 *   it. Aurora itself falls back to the next backend when the chosen one can't open a device;
 *   the guard covers a start that crashes or hangs after that.
 * Confirmed: Mac, --renderer metal, 2026-12-20: logs "renderer: metal", and the guard file is
 *   gone after the run. Not yet seen after a start that crashed.
 */
extern "C" int skies_renderer_choose(const char *name, int *fell_back) {
    *fell_back = 0;
    if (name == nullptr || name[0] == 0 || std::strcmp(name, "auto") == 0) {
        std::remove(guard_path().c_str());
        return BACKEND_AUTO;
    }
    AuroraBackend backend = BACKEND_AUTO;
    bool known = false;
    for (const Renderer &renderer : kRenderers) {
        if (std::strcmp(name, renderer.name) == 0) {
            backend = renderer.backend;
            known = true;
        }
    }
    if (!known) {
        skies_log(SKIES_LOG_WARNING, MODULE, "--renderer=%s: not a renderer (auto, d3d12, d3d11, vulkan, metal, "
                                              "opengl, opengles); aurora picks", name);
        return BACKEND_AUTO;
    }
    const std::string path = guard_path();
    if (FILE *last = std::fopen(path.c_str(), "rb")) {
        char before[32] = {};
        const size_t read = std::fread(before, 1, sizeof(before) - 1, last);
        before[read] = 0;
        std::fclose(last);
        std::remove(path.c_str());
        skies_log(SKIES_LOG_WARNING, MODULE,
                  "the last start with the %s renderer never showed its frames: starting with aurora's own pick",
                  before[0] != 0 ? before : name);
        *fell_back = 1;
        return BACKEND_AUTO;
    }
    if (FILE *guard = std::fopen(path.c_str(), "wb")) {
        std::fputs(name, guard);
        std::fclose(guard);
        renderer_guarded = 1;
    }
    skies_log(SKIES_LOG_INFO, MODULE, "renderer: %s", name);
    return backend;
}

/* The chosen renderer has shown frames: its start was good (skies_renderer_choose). */
extern "C" void skies_renderer_started(void) {
    if (renderer_guarded) {
        renderer_guarded = 0;
        std::remove(guard_path().c_str());
    }
}

/* The name --renderer gives aurora's backend, for the launcher's restart (src/app/main.c). */
extern "C" const char *skies_renderer_name(int backend) {
    for (const Renderer &renderer : kRenderers) {
        if (renderer.backend == backend) {
            return renderer.name;
        }
    }
    return "auto";
}

/*
 * skies_fps_counter_draw (port; --show-fps), before aurora_end_frame, beside the shader notice.
 * Game: none.
 * In: none; aurora's count of the pictures presented over the last second.
 * Out: nothing.
 * Side effects: an ImGui window in the top-left corner with the count, refreshed twice a
 *   second so it can be read; drawn at the window's own size, over the picture. Not in
 *   --background runs, so unattended captures are unchanged.
 * Confirmed: Mac, windowed with --fps display on a 120 Hz display, 2026-12-20: a small dark
 *   box at the top left reading 90-125 FPS through the opening (docs/graphics-options.md).
 */
extern "C" void skies_fps_counter_draw(void) {
    static Uint64 last;
    static float shown;
    if (!show_fps || skies_background_mode()) {
        return;
    }
    const Uint64 now = SDL_GetTicksNS();
    if (now - last >= 500000000ull) {
        shown = aurora_get_fps();
        last = now;
    }
    ImGui::SetNextWindowPos(ImVec2(12.0f, 12.0f), ImGuiCond_Always);
    ImGui::SetNextWindowBgAlpha(0.45f);
    ImGui::Begin("FPS", nullptr,
                 ImGuiWindowFlags_NoInputs | ImGuiWindowFlags_NoNav | ImGuiWindowFlags_NoDecoration |
                     ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoSavedSettings |
                     ImGuiWindowFlags_NoFocusOnAppearing);
    ImGui::SetWindowFontScale(1.3f);
    ImGui::Text("%.0f FPS", shown);
    ImGui::End();
}
