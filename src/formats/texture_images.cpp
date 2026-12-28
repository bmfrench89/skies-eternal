/*
 * Decoding the pictures in a texture archive (texture_images.h).
 *
 * The Dreamcast's PVRT picture: "PVRT", u32 length, u8 colour format (0 ARGB1555, 1 RGB565,
 * 2 ARGB4444), u8 layout, u16 0, u16 width, u16 height, then the texels, all little-endian.
 * The layouts on the game's discs:
 *
 *   0x01       square, twiddled (texels in Morton order, y in the low bit)
 *   0x02       the same with mipmaps, smallest first after 2 bytes of padding
 *   0x03       VQ: a codebook of 256 2x2 blocks (each in Morton order too), then a byte
 *              per block, twiddled
 *   0x04       VQ with mipmaps, smallest first, a byte for the 1x1 level
 *   0x09       rows of texels
 *   0x0D       rectangular, twiddled: squares of the shorter side one after another
 *   0x10, 0x11 VQ with a smaller codebook for small pictures (below), without and with
 *              mipmaps
 *
 * Confirmed: each of the 26,456 names on both the Japanese Dreamcast discs and the US
 * GameCube disc decoded and compared (2026-12-15). The GameCube's were made from the same
 * art: the median difference is 0.5 to 5 of 255 for each pairing of a layout and a texel
 * format but two, twiddled ARGB4444 (157 pictures, median 49) and rectangular twiddled (2),
 * which nobody has looked into. That was a scratch decoder in Python this one follows; this
 * one's pictures were looked at on sheets beside the GameCube's (some 150 of the 4,024 the
 * import writes).
 */

#include "texture_images.h"

#include <algorithm>
#include <cstdlib>
#include <cstring>

namespace skies::images {

namespace {

uint16_t be16(const uint8_t *p) { return (uint16_t)(p[0] << 8 | p[1]); }
uint16_t le16(const uint8_t *p) { return (uint16_t)(p[0] | p[1] << 8); }

uint8_t expand(uint32_t value, int bits) {
  switch (bits) {
  case 3:
    return (uint8_t)(value << 5 | value << 2 | value >> 1);
  case 4:
    return (uint8_t)(value << 4 | value);
  case 5:
    return (uint8_t)(value << 3 | value >> 2);
  default:
    return (uint8_t)(value << 2 | value >> 4);
  }
}

struct Texel {
  uint8_t r, g, b, a;
};

Texel rgb565(uint32_t v) { return {expand(v >> 11 & 31, 5), expand(v >> 5 & 63, 6), expand(v & 31, 5), 255}; }

Texel rgb5a3(uint32_t v) {
  if (v & 0x8000) {
    return {expand(v >> 10 & 31, 5), expand(v >> 5 & 31, 5), expand(v & 31, 5), 255};
  }
  return {expand(v >> 8 & 15, 4), expand(v >> 4 & 15, 4), expand(v & 15, 4), expand(v >> 12 & 7, 3)};
}

Texel ia8(uint32_t v) {
  const uint8_t i = (uint8_t)(v & 0xFF);
  return {i, i, i, (uint8_t)(v >> 8)};
}

Texel gx_colour(uint32_t v, uint32_t format) { return format == 0 ? ia8(v) : format == 1 ? rgb565(v) : rgb5a3(v); }

Texel pvr_colour(uint32_t v, uint32_t format) {
  switch (format) {
  case 0:
    return {expand(v >> 10 & 31, 5), expand(v >> 5 & 31, 5), expand(v & 31, 5), (uint8_t)(v & 0x8000 ? 255 : 0)};
  case 1:
    return rgb565(v);
  default:
    return {expand(v >> 8 & 15, 4), expand(v >> 4 & 15, 4), expand(v & 15, 4), expand(v >> 12 & 15, 4)};
  }
}

Image blank(uint32_t width, uint32_t height) {
  Image image;
  image.width = width;
  image.height = height;
  image.rgba.assign((size_t)width * height * 4, 0);
  return image;
}

void set(Image &image, uint32_t x, uint32_t y, Texel t) {
  if (x < image.width && y < image.height) {
    std::memcpy(&image.rgba[((size_t)y * image.width + x) * 4], &t, 4);
  }
}

/* Where texel (x, y) of a twiddled w x h picture is. */
uint32_t twiddled(uint32_t x, uint32_t y, uint32_t w, uint32_t h) {
  const uint32_t side = std::min(w, h);
  uint32_t at = (std::max(x, y) / side) * side * side;
  x %= side;
  y %= side;
  for (uint32_t bit = 0; (1u << bit) < side; bit++) {
    at |= (y >> bit & 1) << (2 * bit) | (x >> bit & 1) << (2 * bit + 1);
  }
  return at;
}

bool power_of_two(uint32_t v) { return v != 0 && (v & (v - 1)) == 0; }

/* The tiles of a GX format: texels across and down, bytes. */
bool gx_tile(uint32_t format, uint32_t &w, uint32_t &h, uint32_t &bytes) {
  bytes = 32;
  switch (format) {
  case 0x0: /* I4 */
  case 0x8: /* C4 */
  case 0xE: /* CMPR */
    w = h = 8;
    return true;
  case 0x1: /* I8 */
  case 0x2: /* IA4 */
  case 0x9: /* C8 */
    w = 8;
    h = 4;
    return true;
  case 0x3: /* IA8 */
  case 0x4: /* RGB565 */
  case 0x5: /* RGB5A3 */
    w = h = 4;
    return true;
  case 0x6: /* RGBA8 */
    w = h = 4;
    bytes = 64;
    return true;
  default:
    return false;
  }
}

/* One 4x4 block of CMPR: DXT1 with its colours and bits big-endian. */
void cmpr_block(Image &image, uint32_t x0, uint32_t y0, const uint8_t *p) {
  const uint32_t c0 = be16(p), c1 = be16(p + 2);
  Texel pal[4] = {rgb565(c0), rgb565(c1), {}, {}};
  const auto mix = [&](int a, int b, int over) {
    return Texel{(uint8_t)((a * pal[0].r + b * pal[1].r) / over), (uint8_t)((a * pal[0].g + b * pal[1].g) / over),
                 (uint8_t)((a * pal[0].b + b * pal[1].b) / over), 255};
  };
  if (c0 > c1) {
    pal[2] = mix(2, 1, 3);
    pal[3] = mix(1, 2, 3);
  } else {
    pal[2] = mix(1, 1, 2);
    pal[3] = {0, 0, 0, 0};
  }
  for (uint32_t y = 0; y < 4; y++) {
    for (uint32_t x = 0; x < 4; x++) {
      set(image, x0 + x, y0 + y, pal[p[4 + y] >> (6 - 2 * x) & 3]);
    }
  }
}

} // namespace

size_t gx_base_size(uint32_t format, uint32_t width, uint32_t height) {
  uint32_t w, h, bytes;
  if (!gx_tile(format, w, h, bytes)) {
    return 0;
  }
  return (size_t)((width + w - 1) / w) * ((height + h - 1) / h) * bytes;
}

Image decode_gx(uint32_t format, uint32_t width, uint32_t height, const uint8_t *data, size_t size,
                const uint8_t *palette, size_t palette_entries, uint32_t palette_format) {
  uint32_t tw, th, bytes;
  const bool indexed = format == 0x8 || format == 0x9;
  if (!gx_tile(format, tw, th, bytes) || width == 0 || height == 0 || gx_base_size(format, width, height) > size ||
      (indexed && palette == nullptr)) {
    return {};
  }
  Image image = blank(width, height);
  const uint8_t *tile = data;
  for (uint32_t y0 = 0; y0 < height; y0 += th) {
    for (uint32_t x0 = 0; x0 < width; x0 += tw, tile += bytes) {
      if (format == 0xE) {
        for (uint32_t k = 0; k < 4; k++) {
          cmpr_block(image, x0 + (k & 1) * 4, y0 + (k >> 1) * 4, tile + 8 * k);
        }
        continue;
      }
      for (uint32_t k = 0; k < tw * th; k++) {
        Texel t;
        const uint32_t nibble = k & 1 ? tile[k / 2] & 15 : tile[k / 2] >> 4;
        switch (format) {
        case 0x0:
          t.r = t.g = t.b = t.a = expand(nibble, 4);
          break;
        case 0x1:
          t.r = t.g = t.b = t.a = tile[k];
          break;
        case 0x2:
          t.r = t.g = t.b = expand(tile[k] & 15, 4);
          t.a = expand(tile[k] >> 4, 4);
          break;
        case 0x3:
          t = ia8(be16(tile + 2 * k));
          break;
        case 0x4:
          t = rgb565(be16(tile + 2 * k));
          break;
        case 0x5:
          t = rgb5a3(be16(tile + 2 * k));
          break;
        case 0x6:
          t = {tile[2 * k + 1], tile[32 + 2 * k], tile[32 + 2 * k + 1], tile[2 * k]};
          break;
        default: {
          const uint32_t index = format == 0x8 ? nibble : tile[k];
          t = index < palette_entries ? gx_colour(be16(palette + 2 * index), palette_format) : Texel{0, 0, 0, 0};
        }
        }
        set(image, x0 + k % tw, y0 + k / tw, t);
      }
    }
  }
  return image;
}

Image decode_pvr(const uint8_t *data, size_t size) {
  if (size < 16 || std::memcmp(data, "PVRT", 4) != 0) {
    return {};
  }
  const uint32_t colour = data[8], layout = data[9], width = le16(data + 12), height = le16(data + 14);
  const uint8_t *texels = data + 16;
  const size_t room = size - 16;
  if (colour > 2 || !power_of_two(width) || !power_of_two(height)) {
    return {};
  }
  Image image;
  const bool mipmapped = layout == 0x02 || layout == 0x04 || layout == 0x11;
  switch (layout) {
  case 0x01:
  case 0x02:
  case 0x09:
  case 0x0D: {
    size_t offset = 0;
    if (mipmapped) {
      offset = 2;
      for (uint32_t side = 1; side < width; side *= 2) {
        offset += (size_t)side * side * 2;
      }
    }
    if (offset + (size_t)width * height * 2 > room) {
      return {};
    }
    image = blank(width, height);
    for (uint32_t y = 0; y < height; y++) {
      for (uint32_t x = 0; x < width; x++) {
        const size_t at = layout == 0x09 ? (size_t)y * width + x : twiddled(x, y, width, height);
        set(image, x, y, pvr_colour(le16(texels + offset + at * 2), colour));
      }
    }
    return image;
  }
  case 0x03:
  case 0x04:
  case 0x10:
  case 0x11: {
    /* The small codebooks: 16 blocks up to 16 texels, then 32 (64 with mipmaps) at 32, 128
     * (256) at 64. */
    uint32_t codes = 256;
    if (layout == 0x10) {
      codes = width <= 16 ? 16 : width == 32 ? 32 : width == 64 ? 128 : 256;
    } else if (layout == 0x11) {
      codes = width <= 16 ? 16 : width == 32 ? 64 : 256;
    }
    size_t offset = (size_t)codes * 8;
    if (mipmapped) {
      for (uint32_t side = 1; side < width; side *= 2) {
        offset += side <= 2 ? 1 : (size_t)(side / 2) * (side / 2);
      }
    }
    if (width < 2 || height < 2 || offset + (size_t)(width / 2) * (height / 2) > room) {
      return {};
    }
    image = blank(width, height);
    for (uint32_t y = 0; y < height; y++) {
      for (uint32_t x = 0; x < width; x++) {
        const uint32_t code =
            std::min<uint32_t>(texels[offset + twiddled(x / 2, y / 2, width / 2, height / 2)], codes - 1);
        set(image, x, y, pvr_colour(le16(texels + code * 8 + ((x & 1) * 2 + (y & 1)) * 2), colour));
      }
    }
    return image;
  }
  default:
    return {};
  }
}

Image reduced(const Image &image, uint32_t width, uint32_t height) {
  if (!image || width == 0 || height == 0) {
    return {};
  }
  Image out = blank(width, height);
  for (uint32_t y = 0; y < height; y++) {
    const uint32_t y0 = (uint32_t)((uint64_t)y * image.height / height);
    const uint32_t y1 = std::max(y0 + 1, (uint32_t)((uint64_t)(y + 1) * image.height / height));
    for (uint32_t x = 0; x < width; x++) {
      const uint32_t x0 = (uint32_t)((uint64_t)x * image.width / width);
      const uint32_t x1 = std::max(x0 + 1, (uint32_t)((uint64_t)(x + 1) * image.width / width));
      uint64_t sum[4] = {0, 0, 0, 0};
      for (uint32_t v = y0; v < y1; v++) {
        const uint8_t *p = &image.rgba[((size_t)v * image.width + x0) * 4];
        for (uint32_t u = x0; u < x1; u++, p += 4) {
          for (int c = 0; c < 3; c++) {
            sum[c] += (uint32_t)p[c] * p[3];
          }
          sum[3] += p[3];
        }
      }
      const uint64_t count = (uint64_t)(x1 - x0) * (y1 - y0);
      uint8_t *o = &out.rgba[((size_t)y * width + x) * 4];
      for (int c = 0; c < 3; c++) {
        o[c] = (uint8_t)(sum[c] / (count * 255));
      }
      o[3] = (uint8_t)(sum[3] / count);
    }
  }
  return out;
}

} // namespace skies::images

extern "C" uint8_t *skies_gx_rgba(unsigned int format, unsigned int width, unsigned int height, const void *data, size_t size,
                                  const void *palette, size_t palette_entries, unsigned int palette_format) {
  const skies::images::Image image =
      skies::images::decode_gx(format, width, height, static_cast<const uint8_t *>(data), size,
                               static_cast<const uint8_t *>(palette), palette_entries, palette_format);
  uint8_t *rgba = image ? static_cast<uint8_t *>(std::malloc(image.rgba.size())) : nullptr;
  if (rgba != nullptr) {
    std::memcpy(rgba, image.rgba.data(), image.rgba.size());
  }
  return rgba;
}
