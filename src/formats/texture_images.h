/*
 * The pictures in a texture archive, decoded: the GameCube's (GX formats) and the
 * Dreamcast's (PVR). Host code for the Dreamcast texture import
 * (src/features/restorations/dreamcast_textures.cpp) and for the solid pebbles of --rocks
 * (src/features/graphics/rocks.c); the game draws its textures through aurora and uses none of this.
 */
#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

namespace skies::images {

/* Straight (not premultiplied) RGBA, 8 bits a channel, the top row first. */
struct Image {
  uint32_t width = 0;
  uint32_t height = 0;
  std::vector<uint8_t> rgba;

  explicit operator bool() const { return !rgba.empty(); }
};

/* Bytes of a GX image's base level (GXGetTexBufferSize with one level); 0 for a format the
 * archives don't use. */
size_t gx_base_size(uint32_t format, uint32_t width, uint32_t height);

/* Decodes the base level of a GX image: I4, I8, IA4, IA8, RGB565, RGB5A3, RGBA8, C4 and C8
 * with a palette of `palette_entries` big-endian entries in `palette_format` (0 IA8, 1
 * RGB565, 2 RGB5A3), and CMPR. Empty when the format is another, or the data too short. */
Image decode_gx(uint32_t format, uint32_t width, uint32_t height, const uint8_t *data, size_t size,
                const uint8_t *palette = nullptr, size_t palette_entries = 0, uint32_t palette_format = 0);

/* Decodes the largest level of a Dreamcast picture, from its "PVRT" header. Empty when it
 * isn't one, is in a form the game's discs don't use, or is cut short. */
Image decode_pvr(const uint8_t *data, size_t size);

/* The image averaged to width x height, its colours weighted by their alpha and left
 * premultiplied: what two versions of a picture are compared on. */
Image reduced(const Image &image, uint32_t width, uint32_t height);

} // namespace skies::images

/* decode_gx for C callers: rows of RGBA to be freed, or NULL. */
extern "C" uint8_t *skies_gx_rgba(unsigned int format, unsigned int width, unsigned int height, const void *data, size_t size,
                                  const void *palette, size_t palette_entries, unsigned int palette_format);
