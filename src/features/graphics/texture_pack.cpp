/*
 * User texture packs (--textures, docs/texture-packs.md). Off by default; a port
 * enhancement with no console counterpart.
 *
 * A pack is a folder of PNG or DDS files named as Dolphin names its custom textures,
 * tex1_{w}x{h}[_m]_{texture hash}[_{palette hash}]_{format}.png, in any subfolders.
 * aurora does the work (aurora::texture::load_replacement_directory): it indexes the
 * names here and loads each image on a worker thread the first time the game binds a
 * texture whose GX data hashes to that name. The images stay on the user's disk; no
 * texture, original or replaced, is part of the port.
 */

#include <dolphin/gx/GXStruct.h> /* texture.hpp names GXTexObj without including it */
#include <dolphin/gx/GXGet.h>
#include <dolphin/gx/GXTexture.h>
#include <aurora/texture.hpp>

#include <xxhash.h>

#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <map>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>
#include <vector>

extern "C" {
#include "platform.h"
}

namespace {

aurora::texture::ReplacementGroup s_pack, s_originals, s_full_size, s_faces, s_clouds;

/* The pack's images (PNG or DDS) by stem, and their sizes once read (0 x 0: not read yet). */
struct Image {
  std::filesystem::path path;
  unsigned width = 0;
  unsigned height = 0;
  bool read = false;
};
std::map<std::string, Image> s_images;

/* A PNG's size, from its IHDR chunk (bytes 16 to 23, big-endian). */
bool png_size(const std::filesystem::path& path, unsigned& width, unsigned& height) {
  unsigned char header[24];
  FILE* file = std::fopen(path.string().c_str(), "rb");
  if (file == nullptr) {
    return false;
  }
  const size_t got = std::fread(header, 1, sizeof(header), file);
  std::fclose(file);
  if (got != sizeof(header) || header[1] != 'P' || header[2] != 'N' || header[3] != 'G') {
    return false;
  }
  width = (unsigned)header[16] << 24 | (unsigned)header[17] << 16 | (unsigned)header[18] << 8 | header[19];
  height = (unsigned)header[20] << 24 | (unsigned)header[21] << 16 | (unsigned)header[22] << 8 | header[23];
  return true;
}

/* A DDS's size, from its header ("DDS ", then the header's size, flags, height and width,
 * little-endian), as in a compressed pack (tools/textures/compress.py). */
bool dds_size(const std::filesystem::path& path, unsigned& width, unsigned& height) {
  unsigned char header[20];
  FILE* file = std::fopen(path.string().c_str(), "rb");
  if (file == nullptr) {
    return false;
  }
  const size_t got = std::fread(header, 1, sizeof(header), file);
  std::fclose(file);
  if (got != sizeof(header) || header[0] != 'D' || header[1] != 'D' || header[2] != 'S' || header[3] != ' ') {
    return false;
  }
  height = (unsigned)header[15] << 24 | (unsigned)header[14] << 16 | (unsigned)header[13] << 8 | header[12];
  width = (unsigned)header[19] << 24 | (unsigned)header[18] << 16 | (unsigned)header[17] << 8 | header[16];
  return true;
}

bool image_size(const std::filesystem::path& path, unsigned& width, unsigned& height) {
  return path.extension() == ".dds" ? dds_size(path, width, height) : png_size(path, width, height);
}

} // namespace

extern "C" {
int skies_texture_mips_enabled = 1;
}

namespace {
void drop(aurora::texture::ReplacementGroup& group) {
  if (!group.registrations.empty()) {
    aurora::texture::unregister_replacements(group);
  }
  group = {};
}
} // namespace

/* `dir` NULL: no pack. */
extern "C" int skies_texture_pack_load(const char* dir) {
  std::error_code ec;
  drop(s_pack);
  s_images.clear();
  if (dir == nullptr) {
    skies_widescreen_art_scan();
    return 1;
  }
  const std::filesystem::path root{dir};
  /* load_replacement_directory creates a missing folder, which would hide a typo. */
  if (!std::filesystem::is_directory(root, ec)) {
    skies_log(SKIES_LOG_ERROR, "skies::textures", "--textures: \"%s\" is not a folder", dir);
    return 0;
  }
  /* A pack painted at 4x and drawn small aliases when only its top level is sampled
   * (Soltis's pillars and panels, 2026-11-23; not the walls' glints, which are the
   * game's own effect): aurora builds the mip chain of each PNG as it loads and
   * samples replacements with linear mip filtering. --no-texture-mips leaves them at one
   * level, as before. */
  aurora::texture::set_generate_replacement_mipmaps(skies_texture_mips_enabled != 0);
  s_pack = aurora::texture::load_replacement_directory(root);
  for (auto it = std::filesystem::recursive_directory_iterator(root, ec);
       !ec && it != std::filesystem::recursive_directory_iterator(); it.increment(ec)) {
    const auto extension = it->path().extension();
    if (it->is_regular_file(ec) && (extension == ".png" || extension == ".dds")) {
      /* A PNG wins over a DDS of the same name, as nothing says which aurora took. */
      const auto [entry, added] = s_images.try_emplace(it->path().stem().string(), Image{it->path()});
      if (!added && extension == ".png") {
        entry->second = Image{it->path()};
      }
    }
  }
  skies_log(SKIES_LOG_INFO, "skies::textures", "texture pack \"%s\": %zu replacements", dir,
            s_pack.registrations.size());
  skies_widescreen_art_scan(); /* wide art in the pack (widescreen.c) */
  return 1;
}

/*
 * skies_dreamcast_textures_load (port; --dreamcast-textures, main.c).
 * In: dir: the folder the import made (src/features/restorations/dreamcast_textures.h), or NULL
 *   for none of them;
 *   use: the folders to load, a comma list of originals, full-size, faces and clouds, or
 *   NULL for all four.
 * Out: 1, or 0 when `use` names something else, or dir has none of the folders it names.
 *   A folder an older import didn't make is passed over (logged).
 * Side effects: registers the folders' images with aurora, the originals above a texture
 *   pack's and the others below, whichever loads first.
 */
extern "C" int skies_dreamcast_textures_load(const char* dir, const char* use) {
  const struct {
    const char* name;
    aurora::texture::ReplacementGroup* group;
    int priority;
  } folders[] = {{"originals", &s_originals, 1},
                 {"full-size", &s_full_size, -1},
                 {"faces", &s_faces, -1},
                 {"clouds", &s_clouds, -1}};
  std::vector<std::string> wanted;
  for (const auto& folder : folders) {
    drop(*folder.group);
  }
  if (dir == nullptr) {
    return 1;
  }
  const std::filesystem::path root{dir};
  for (const auto& folder : folders) {
    wanted.emplace_back(folder.name);
  }
  if (use != nullptr) {
    wanted.clear();
    std::string_view rest{use};
    while (!rest.empty()) {
      const size_t comma = rest.find(',');
      const std::string_view name = rest.substr(0, comma);
      rest = comma == std::string_view::npos ? std::string_view{} : rest.substr(comma + 1);
      if (name.empty()) {
        continue;
      }
      bool known = false;
      for (const auto& folder : folders) {
        known = known || name == folder.name;
      }
      if (!known) {
        skies_log(SKIES_LOG_ERROR, "skies::textures",
                  "--dreamcast-textures-use takes originals, full-size, faces and clouds, not \"%.*s\"",
                  (int)name.size(), name.data());
        return 0;
      }
      wanted.emplace_back(name);
    }
  }
  int loaded = 0;
  aurora::texture::set_generate_replacement_mipmaps(skies_texture_mips_enabled != 0);
  for (const auto& folder : folders) {
    std::error_code ec;
    if (std::find(wanted.begin(), wanted.end(), folder.name) == wanted.end()) {
      continue;
    }
    if (std::filesystem::is_directory(root / folder.name, ec)) {
      *folder.group = aurora::texture::load_replacement_directory(root / folder.name, {.priority = folder.priority});
      skies_log(SKIES_LOG_INFO, "skies::textures", "the Dreamcast's %s textures: %zu", folder.name,
                folder.group->registrations.size());
      loaded++;
    } else {
      skies_log(SKIES_LOG_INFO, "skies::textures", "the Dreamcast's %s textures: none (import them again for them)",
                folder.name);
    }
  }
  if (loaded == 0 && !wanted.empty()) {
    skies_log(SKIES_LOG_ERROR, "skies::textures",
              "--dreamcast-textures: \"%s\" is not a folder --import-dreamcast-textures made", dir);
  }
  return loaded != 0 || wanted.empty();
}

/*
 * skies_texture_key (port; called by widescreen.c's wide-art check).
 * In: texture: a GXTexObj (aurora's).
 * Out: 1 with the key a pack names it by, as aurora builds it (texture_replacement.cpp,
 *   build_source_key_base): the XXH64 of the base level's GX data (GXGetTexBufferSize
 *   bytes), the width, height and format. 0 for a paletted texture (its name also needs
 *   the palette's hash) or one without data.
 * Side effects: none.
 */
extern "C" int skies_texture_key(const void* texture, unsigned long long* hash, unsigned* width, unsigned* height,
                                 unsigned* format) {
  const auto* obj = static_cast<const GXTexObj*>(texture);
  const void* data = GXGetTexObjData(obj);
  const unsigned fmt = GXGetTexObjFmt(obj);
  if (data == nullptr || fmt == GX_TF_C4 || fmt == GX_TF_C8 || fmt == GX_TF_C14X2) {
    return 0;
  }
  *width = GXGetTexObjWidth(obj);
  *height = GXGetTexObjHeight(obj);
  *format = fmt;
  const u32 size = GXGetTexBufferSize((u16)*width, (u16)*height, fmt, GX_FALSE, 0);
  if (size == 0) {
    return 0;
  }
  *hash = XXH64(data, size, 0);
  return 1;
}

/*
 * skies_texture_pack_image (port; called by widescreen.c's wide-art check).
 * In: stem: a replacement's name without its extension.
 * Out: 1 with the size of the loaded pack's PNG or DDS of that name; 0 when there is
 *   none (or no pack, or its header does not read).
 * Side effects: reads the image's header the first time.
 */
extern "C" int skies_texture_pack_image(const char* stem, unsigned* width, unsigned* height) {
  const auto it = s_images.find(stem);
  if (it == s_images.end()) {
    return 0;
  }
  Image& image = it->second;
  if (!image.read) {
    image.read = true;
    if (!image_size(image.path, image.width, image.height)) {
      image.width = image.height = 0;
    }
  }
  *width = image.width;
  *height = image.height;
  return image.width != 0 && image.height != 0;
}

/*
 * skies_texture_replacement_loaded (port; called by widescreen.c's wide-art check).
 * In: texture: a GXTexObj (aurora's).
 * Out: 1 when the pack's replacement of it has its image loaded (aurora's
 *   replacement_loaded: the full image, or a DDS's thumbnail of it), so a bind now draws
 *   the replacement; 0 when it has none, or its image is still loading. aurora loads a
 *   replacement on a worker thread from the texture's first bind and publishes it at the
 *   end of a frame; until then the bind draws the original texture.
 * Side effects: none (hashes the texture's data to find its key).
 * Confirmed: 0 for the emblem's texture on frames 1462-1466 of the opening route with
 *   the prefetch off, 1 from the frame its image was published (2026-11-23,
 *   docs/widescreen.md).
 */
extern "C" int skies_texture_replacement_loaded(const void* texture) {
  return aurora::texture::replacement_loaded(static_cast<const GXTexObj*>(texture)) ? 1 : 0;
}

/*
 * skies_texture_pack_prefetch (port; called by widescreen.c's wide-art scan).
 * In: stem: a replacement's name without its extension, one the pack has.
 * Out: 1 when aurora has queued (or already holds) its image; 0 when the pack has no
 *   such image or aurora has nothing registered under its name.
 * Side effects: starts loading the image on aurora's worker threads
 *   (aurora::texture::prefetch_replacement), as the texture's first bind would.
 * Confirmed: the wide-art pack's six images loaded before the attract and the opening
 *   first draw them (2026-11-23, docs/widescreen.md).
 */
extern "C" int skies_texture_pack_prefetch(const char* stem) {
  const auto it = s_images.find(stem);
  if (it == s_images.end()) {
    return 0;
  }
  const auto key = aurora::texture::parse_replacement_filename(it->second.path.filename().string());
  return key.has_value() && aurora::texture::prefetch_replacement(*key) ? 1 : 0;
}
