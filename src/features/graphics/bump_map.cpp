/*
 * Bump mapping (--bump-map, docs/bump-mapping.md). Off by default; a port enhancement
 * with no console counterpart.
 *
 * The work is aurora's (aurora::gfx::set_bump_mapping, lib/gx/shader.cpp on the
 * itsendymion/aurora fork): opaque, depth-writing 3D draws take a height from their base
 * texture's brightness and are shaded per pixel by how the bumped surface faces a fixed
 * light at the viewer's upper left. This file only turns it on and picks the strength.
 */
#include <aurora/gfx.hpp>

#include <cstdlib>
#include <string>

extern "C" {
#include "platform.h"
}

namespace {
constexpr const char *MODULE = "skies::bump";

/* An environment variable as a float, for tuning in runs without a rebuild. */
void env_float(const char *name, float &value) {
    const char *text = getenv(name);
    if (text != nullptr && *text != '\0') {
        value = strtof(text, nullptr);
    }
}
} // namespace

/*
 * Game: none (a port option).
 * In: mode, null for the default look, or a comma-separated list of: subtle, strong
 *   (shallower or deeper relief), shiny (a highlight where the relief catches the light).
 * Out: 1, or 0 having logged why for an unknown word.
 * Side effects: sets aurora's bump-mapping settings; SKIES_BUMP_DEPTH, SKIES_BUMP_SHADE
 *   and SKIES_BUMP_SHINE override the numbers.
 * Confirmed: n/a (an option; docs/bump-mapping.md).
 */
extern "C" int skies_bump_map_configure(const char *mode) {
    aurora::gfx::BumpMapping settings;
    settings.enabled = true;
    std::string words = mode != nullptr ? mode : "";
    size_t start = 0;
    while (start <= words.size() && !words.empty()) {
        const size_t comma = words.find(',', start);
        const std::string word = words.substr(start, comma == std::string::npos ? std::string::npos : comma - start);
        if (word == "subtle") {
            settings.depth = 3.0f;
            settings.shade = 1.0f;
        } else if (word == "strong") {
            settings.depth = 8.0f;
            settings.shade = 1.4f;
        } else if (word == "shiny") {
            settings.shine = 0.25f;
        } else if (!word.empty()) {
            skies_log(SKIES_LOG_ERROR, MODULE, "--bump-map=%s: expected subtle, strong or shiny", mode);
            return 0;
        }
        if (comma == std::string::npos) {
            break;
        }
        start = comma + 1;
    }
    env_float("SKIES_BUMP_DEPTH", settings.depth);
    env_float("SKIES_BUMP_SHADE", settings.shade);
    env_float("SKIES_BUMP_SHINE", settings.shine);
    aurora::gfx::set_bump_mapping(settings);
    skies_log(SKIES_LOG_INFO, MODULE, "bump mapping: depth %.2f, shade %.2f, shine %.2f", settings.depth,
              settings.shade, settings.shine);
    return 1;
}

extern "C" void skies_bump_map_off(void) { aurora::gfx::set_bump_mapping({}); }
