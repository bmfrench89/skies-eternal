/*
 * Tests of the texture decoders (src/formats/texture_images.cpp) on made-up pictures: one
 * gradient, each texel its own colour, written in each layout by the definitions below and
 * read back; and every picture cut short, which must give none rather than read past it.
 */

#include "texture_images.h"

#include <cstdio>
#include <cstring>
#include <memory>
#include <vector>

using namespace skies::images;

static int failures;

#define CHECK(condition, ...)                                                                                          \
  do {                                                                                                                 \
    if (!(condition)) {                                                                                                \
      std::printf("%s:%d: ", __FILE__, __LINE__);                                                                      \
      std::printf(__VA_ARGS__);                                                                                        \
      std::printf("\n");                                                                                               \
      failures++;                                                                                                      \
    }                                                                                                                  \
  } while (0)

/* Texel (x, y)'s RGB565 colour, different for each in a 32x32 picture. */
static uint16_t colour(uint32_t x, uint32_t y) { return (uint16_t)((x & 31) << 11 | (y & 31) << 1 | ((x ^ y) & 31)); }

static std::vector<uint8_t> rgb(uint16_t v) {
  const int r = v >> 11, g = v >> 5 & 63, b = v & 31;
  return {(uint8_t)(r << 3 | r >> 2), (uint8_t)(g << 2 | g >> 4), (uint8_t)(b << 3 | b >> 2), 255};
}

static void expect_gradient(const Image &image, uint32_t w, uint32_t h, const char *what) {
  CHECK(image.width == w && image.height == h, "%s: %ux%u, not %ux%u", what, image.width, image.height, w, h);
  for (uint32_t y = 0; image && y < h; y++) {
    for (uint32_t x = 0; x < w; x++) {
      if (std::memcmp(&image.rgba[(y * w + x) * 4], rgb(colour(x, y)).data(), 4) != 0) {
        CHECK(false, "%s: texel %u, %u is wrong", what, x, y);
        return;
      }
    }
  }
}

/* A copy of exactly `size` bytes on the heap, so a sanitizer sees a read past it. */
static Image decode_cut(const std::vector<uint8_t> &data, size_t size) {
  std::unique_ptr<uint8_t[]> copy(new uint8_t[size + (size == 0)]);
  std::memcpy(copy.get(), data.data(), size);
  return decode_pvr(copy.get(), size);
}

static void expect_cut_short(const std::vector<uint8_t> &data, const char *what) {
  for (size_t size = 0; size < data.size(); size += size < 64 ? 1 : 61) {
    CHECK(!decode_cut(data, size), "%s: a picture out of %zu of its %zu bytes", what, size, data.size());
  }
  CHECK(!decode_cut(data, data.size() - 1), "%s: a picture without its last byte", what);
}

static std::vector<uint8_t> header(uint8_t layout, uint16_t w, uint16_t h) {
  std::vector<uint8_t> out = {'P', 'V', 'R', 'T', 0, 0, 0, 0, 1 /* RGB565 */, layout, 0, 0};
  for (const uint16_t v : {w, h}) {
    out.push_back((uint8_t)v);
    out.push_back((uint8_t)(v >> 8));
  }
  return out;
}

static void put16(std::vector<uint8_t> &out, uint16_t v) {
  out.push_back((uint8_t)v);
  out.push_back((uint8_t)(v >> 8));
}

/* Calls visit(x, y) over a square in the Dreamcast's twiddled order: down first, then
 * across, at every scale. */
template <typename Visit> static void twiddle(uint32_t x, uint32_t y, uint32_t side, const Visit &visit) {
  if (side == 1) {
    visit(x, y);
    return;
  }
  const uint32_t half = side / 2;
  twiddle(x, y, half, visit);
  twiddle(x, y + half, half, visit);
  twiddle(x + half, y, half, visit);
  twiddle(x + half, y + half, half, visit);
}

static void test_pvr() {
  std::vector<uint8_t> data = header(0x01, 16, 16);
  twiddle(0, 0, 16, [&](uint32_t x, uint32_t y) { put16(data, colour(x, y)); });
  expect_gradient(decode_pvr(data.data(), data.size()), 16, 16, "twiddled");
  expect_cut_short(data, "twiddled");

  data = header(0x02, 16, 16); /* two bytes, then 1x1 to 8x8 */
  data.resize(data.size() + 2 + 2 * (1 + 4 + 16 + 64), 0xAA);
  twiddle(0, 0, 16, [&](uint32_t x, uint32_t y) { put16(data, colour(x, y)); });
  expect_gradient(decode_pvr(data.data(), data.size()), 16, 16, "twiddled with mipmaps");
  expect_cut_short(data, "twiddled with mipmaps");

  data = header(0x09, 32, 8);
  for (uint32_t y = 0; y < 8; y++) {
    for (uint32_t x = 0; x < 32; x++) {
      put16(data, colour(x, y));
    }
  }
  expect_gradient(decode_pvr(data.data(), data.size()), 32, 8, "rows");
  expect_cut_short(data, "rows");

  for (const bool wide : {true, false}) {
    data = header(0x0D, wide ? 32 : 8, wide ? 8 : 32);
    for (uint32_t square = 0; square < 4; square++) {
      twiddle(wide ? square * 8 : 0, wide ? 0 : square * 8, 8,
              [&](uint32_t x, uint32_t y) { put16(data, colour(x, y)); });
    }
    expect_gradient(decode_pvr(data.data(), data.size()), wide ? 32 : 8, wide ? 8 : 32, "rectangular twiddled");
    expect_cut_short(data, "rectangular twiddled");
  }

  /* VQ: each 2x2 block of an 8x8 picture has a code of its own, its texels down first. */
  for (const uint8_t layout : {0x03, 0x04, 0x10, 0x11}) {
    const size_t codes = layout < 0x10 ? 256 : 16;
    data = header(layout, 8, 8);
    for (uint32_t k = 0; k < codes; k++) {
      const uint32_t x = k % 4 * 2, y = k / 4 * 2;
      for (const uint16_t v : {colour(x, y), colour(x, y + 1), colour(x + 1, y), colour(x + 1, y + 1)}) {
        put16(data, v);
      }
    }
    if (layout == 0x04 || layout == 0x11) { /* 1x1, 2x2 and 4x4 */
      data.resize(data.size() + 1 + 1 + 4, 0);
    }
    twiddle(0, 0, 4, [&](uint32_t x, uint32_t y) { data.push_back((uint8_t)(y * 4 + x)); });
    char what[32];
    std::snprintf(what, sizeof what, "VQ 0x%02X", layout);
    expect_gradient(decode_pvr(data.data(), data.size()), 8, 8, what);
    expect_cut_short(data, what);
  }

  data = header(0x05, 8, 8); /* a palette's: not on the game's discs */
  data.resize(4096, 0);
  CHECK(!decode_pvr(data.data(), data.size()), "a layout the discs don't use gave a picture");
  data = header(0x01, 12, 12);
  data.resize(4096, 0);
  CHECK(!decode_pvr(data.data(), data.size()), "a size that isn't a power of two gave a picture");
}

static void test_gx() {
  std::vector<uint8_t> data; /* RGB565: 4x4 tiles, big-endian */
  for (uint32_t ty = 0; ty < 8; ty += 4) {
    for (uint32_t tx = 0; tx < 16; tx += 4) {
      for (uint32_t k = 0; k < 16; k++) {
        const uint16_t v = colour(tx + k % 4, ty + k / 4);
        data.push_back((uint8_t)(v >> 8));
        data.push_back((uint8_t)v);
      }
    }
  }
  CHECK(gx_base_size(4, 16, 8) == data.size(), "RGB565's size is %zu", gx_base_size(4, 16, 8));
  expect_gradient(decode_gx(4, 16, 8, data.data(), data.size()), 16, 8, "RGB565");
  CHECK(!decode_gx(4, 16, 8, data.data(), data.size() - 1), "RGB565 cut short gave a picture");

  /* C8 with an RGB565 palette, an index past it clear. */
  std::vector<uint8_t> palette, indices(32, 1);
  for (const uint16_t v : {colour(0, 0), colour(5, 9)}) {
    palette.push_back((uint8_t)(v >> 8));
    palette.push_back((uint8_t)v);
  }
  indices[9] = 7;
  const Image indexed = decode_gx(9, 8, 4, indices.data(), indices.size(), palette.data(), 2, 1);
  CHECK(indexed && std::memcmp(&indexed.rgba[0], rgb(colour(5, 9)).data(), 4) == 0, "C8's colour is wrong");
  CHECK(indexed && indexed.rgba[(8 + 1) * 4 + 3] == 0, "an index past the palette isn't clear");
  CHECK(!decode_gx(9, 8, 4, indices.data(), indices.size()), "C8 without a palette gave a picture");

  /* CMPR: the second 4x4 block of the tile is at the top right; code 3 is clear when the
   * first colour isn't the larger. */
  std::vector<uint8_t> cmpr(32, 0);
  const uint8_t block[8] = {0x00, 0x00, 0xF8, 0x00, 0x55, 0x55, 0x55, 0xFF};
  std::memcpy(&cmpr[8], block, 8);
  const Image dxt = decode_gx(14, 8, 8, cmpr.data(), cmpr.size());
  const uint8_t red[4] = {255, 0, 0, 255};
  CHECK(dxt && std::memcmp(&dxt.rgba[4 * 4], red, 4) == 0, "CMPR's block order or colour is wrong");
  CHECK(dxt && dxt.rgba[(3 * 8 + 4) * 4 + 3] == 0, "CMPR's clear code isn't clear");
  CHECK(!decode_gx(7, 8, 8, cmpr.data(), cmpr.size()), "an unknown format gave a picture");
}

static void test_reduced() {
  Image image;
  image.width = image.height = 2;
  image.rgba = {200, 0, 0, 255, 0, 100, 0, 0, 200, 0, 0, 255, 0, 100, 0, 0};
  const Image one = reduced(image, 1, 1);
  const uint8_t expected[4] = {100, 0, 0, 127}; /* the clear texels' green doesn't show */
  CHECK(one && std::memcmp(one.rgba.data(), expected, 4) == 0, "reduced gave %d %d %d %d", one.rgba[0], one.rgba[1],
        one.rgba[2], one.rgba[3]);
  CHECK(reduced(image, 4, 4).rgba.size() == 64, "an image smaller than the size asked for");
}

int main() {
  test_pvr();
  test_gx();
  test_reduced();
  if (failures == 0) {
    std::printf("texture image tests passed\n");
  }
  return failures != 0;
}
