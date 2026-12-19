/*
 * The Eternal title logo (docs/title-logo.md): the title screen's logo sprite draws
 * assets/title/eternal-logo.png (compiled in) instead of the Legends logo from the
 * title atlas. The game still places, fades and layers the sprite; the port changes its
 * texture and draws it at 75% of the Legends logo's size (--title-logo-scale changes
 * that), moved sideways so "Eternal" sits over "Press Start". --legacy-title-logo keeps
 * the Legends logo.
 */
#include <dolphin/gx/GXEnum.h>
#include <dolphin/gx/GXStruct.h>
#include <dolphin/gx/GXTexture.h>
#include <png.h>

#include <algorithm>
#include <cstdlib>
#include <cstring>

extern "C" {
#include "platform.h"

extern const unsigned char skies_eternal_logo_png[];
extern const unsigned long skies_eternal_logo_png_size;
}

namespace {
/* The logo's size against the Legends logo's frame (8,30 to 626,293 on the 640x480
 * screen). At 1 the Eternal art looked too large for the title (Endymion, 2026-11-16). */
constexpr float kDefaultScale = 0.75f;
/* Where the middle of "Eternal" is across assets/title/eternal-logo.png, as a share of its
 * width: its glow runs from x 970 to 1918 of 2784 (rows 1100 to 1120, below ARCADIA).
 * The art is centred on its bounding box, which the wing on the right and a wide faint
 * glow on the left pull off the word, so drawn on the frame's centre "Eternal" sat about
 * 8 of 640 pixels right of "Press Start" (Endymion, 2026-11-18). "Press Start" is centred
 * within a pixel of the logo frame's centre (x 317 at 640x480, measured in his 2548-pixel
 * capture), so the logo moves by this word's distance from the texture's middle. */
constexpr float kEternalCentreU = 1444.0f / 2784.0f;
float s_scale = kDefaultScale;
bool s_enabled = true;
bool s_tried = false;
bool s_loaded = false;
GXTexObj s_texture;
unsigned char* s_pixels = nullptr;

bool load() {
  unsigned width = 0;
  unsigned height = 0;
  unsigned char* pixels = skies_png_rgba(skies_eternal_logo_png, skies_eternal_logo_png_size, &width, &height);
  if (pixels == nullptr) {
    return false;
  }
  s_pixels = skies_rgba_texture(&s_texture, pixels, width, height);
  return s_pixels != nullptr;
}
} // namespace

/* Decodes a PNG to 8-bit RGBA rows (malloc'd; the caller keeps it), or null after
 * logging why. */
extern "C" unsigned char* skies_png_rgba(const unsigned char* png, unsigned long size, unsigned* width,
                                         unsigned* height) {
  png_image image;
  std::memset(&image, 0, sizeof(image));
  image.version = PNG_IMAGE_VERSION;
  if (!png_image_begin_read_from_memory(&image, png, size)) {
    skies_log(SKIES_LOG_ERROR, "skies::title", "logo art: %s; keeping the original", image.message);
    return nullptr;
  }
  image.format = PNG_FORMAT_RGBA;
  auto* pixels = static_cast<unsigned char*>(std::malloc(PNG_IMAGE_SIZE(image)));
  if (pixels == nullptr || !png_image_finish_read(&image, nullptr, pixels, 0, nullptr)) {
    skies_log(SKIES_LOG_ERROR, "skies::title", "logo art: %s; keeping the original", image.message);
    png_image_free(&image);
    std::free(pixels);
    return nullptr;
  }
  *width = image.width;
  *height = image.height;
  return pixels;
}

/* Builds a mip chain of 8-bit RGBA rows (each level half the last, rounded down, by a
 * 2x2 box filter) down to about 128 pixels. Takes the level-0 pixels (freed here);
 * returns the chain (malloc'd) and its level count, or null. Touches nothing shared, so
 * the intro logo builds its chains on a thread of its own (skies_intro_logo_prepare). The
 * logo art is drawn from 4K down to a few hundred pixels wide, so it needs the smaller
 * levels not to alias. */
extern "C" unsigned char* skies_rgba_mips(unsigned char* pixels, unsigned width, unsigned height, unsigned* levels_out) {
  unsigned levels = 1;
  size_t bytes = static_cast<size_t>(width) * height * 4;
  for (unsigned w = width, h = height; (w > 128 || h > 128) && levels < 11; ++levels) {
    w = w > 1 ? w / 2 : 1;
    h = h > 1 ? h / 2 : 1;
    bytes += static_cast<size_t>(w) * h * 4;
  }
  auto* chain = static_cast<unsigned char*>(std::malloc(bytes));
  if (chain == nullptr) {
    std::free(pixels);
    return nullptr;
  }
  std::memcpy(chain, pixels, static_cast<size_t>(width) * height * 4);
  std::free(pixels);
  const unsigned char* src = chain;
  unsigned char* dst = chain + static_cast<size_t>(width) * height * 4;
  unsigned w = width, h = height;
  for (unsigned l = 1; l < levels; ++l) {
    const unsigned nw = w > 1 ? w / 2 : 1;
    const unsigned nh = h > 1 ? h / 2 : 1;
    for (unsigned y = 0; y < nh; ++y) {
      const unsigned y0 = std::min(2 * y, h - 1), y1 = std::min(2 * y + 1, h - 1);
      for (unsigned x = 0; x < nw; ++x) {
        const unsigned x0 = std::min(2 * x, w - 1), x1 = std::min(2 * x + 1, w - 1);
        for (unsigned c = 0; c < 4; ++c) {
          const unsigned sum = src[(y0 * w + x0) * 4 + c] + src[(y0 * w + x1) * 4 + c] + src[(y1 * w + x0) * 4 + c] +
                               src[(y1 * w + x1) * 4 + c];
          dst[(y * nw + x) * 4 + c] = static_cast<unsigned char>((sum + 2) / 4);
        }
      }
    }
    src = dst;
    dst += static_cast<size_t>(nw) * nh * 4;
    w = nw;
    h = nh;
  }
  *levels_out = levels;
  return chain;
}

/* Initialises obj with a chain from skies_rgba_mips: GX_TF_RGBA8_PC, clamped,
 * trilinear. The chain is read whenever obj is drawn, so the caller keeps it. */
extern "C" void skies_rgba_texture_init(void* object, unsigned char* chain, unsigned width, unsigned height,
                                        unsigned levels) {
  auto* obj = static_cast<GXTexObj*>(object);
  GXInitTexObj(obj, chain, static_cast<u16>(width), static_cast<u16>(height), GX_TF_RGBA8_PC, GX_CLAMP, GX_CLAMP,
               levels > 1 ? GX_TRUE : GX_FALSE);
  GXInitTexObjLOD(obj, levels > 1 ? GX_LIN_MIP_LIN : GX_LINEAR, GX_LINEAR, 0.f, static_cast<float>(levels - 1), 0.f,
                  GX_FALSE, GX_FALSE, GX_ANISO_1);
}

/* Builds a mip chain of 8-bit RGBA rows (skies_rgba_mips) and initialises obj with it
 * (skies_rgba_texture_init). Takes the level-0 pixels (freed here); returns the chain (the
 * caller keeps it while obj is used), or null. */
extern "C" unsigned char* skies_rgba_texture(void* object, unsigned char* pixels, unsigned width, unsigned height) {
  unsigned levels = 0;
  unsigned char* chain = skies_rgba_mips(pixels, width, height, &levels);
  if (chain != nullptr) {
    skies_rgba_texture_init(object, chain, width, height, levels);
  }
  return chain;
}

extern "C" void skies_title_logo_legacy(void) { s_enabled = false; }

extern "C" int skies_title_logo_enabled(void) { return s_enabled ? 1 : 0; }

/* The scale the sprite draw shrinks the logo by, about the frame's centre. */
extern "C" float skies_title_logo_scale(void) { return s_scale; }

/* How far to move the drawn logo right, as a share of its drawn width, so the middle of
 * "Eternal" lands on the frame's centre, under which "Press Start" sits. */
extern "C" float skies_title_logo_shift(void) { return 0.5f - kEternalCentreU; }

/* --title-logo-scale <f>: a scale from 0.25 to 1.5; returns 0 (and keeps the default)
 * for anything else. */
extern "C" int skies_title_logo_set_scale(const char* text) {
  char* end = nullptr;
  const float value = std::strtof(text, &end);
  if (end == text || *end != '\0' || !(value >= 0.25f && value <= 1.5f)) {
    skies_log(SKIES_LOG_ERROR, "skies::title", "--title-logo-scale wants a number from 0.25 to 1.5, not '%s'", text);
    return 0;
  }
  s_scale = value;
  return 1;
}

/*
 * Game: none (host replacement of the title logo's texture).
 * In: whether --legacy-title-logo was given; the compiled-in logo PNG.
 * Out: 1 when the Eternal logo is ready to replace the title logo sprite's texture,
 *   0 to draw the game's own.
 * Side effects: decodes the logo once, on first use.
 * Confirmed: title captures before and after (docs/title-logo.md).
 */
extern "C" int skies_title_logo_ready(void) {
  if (!s_enabled) {
    return 0;
  }
  if (!s_tried) {
    s_tried = true;
    s_loaded = load();
  }
  return s_loaded ? 1 : 0;
}

/* Loads the Eternal logo into texture map 0, over the atlas the sprite draw bound. */
extern "C" void skies_title_logo_bind(void) {
  if (s_loaded) {
    GXLoadTexObj(&s_texture, GX_TEXMAP0);
  }
}
