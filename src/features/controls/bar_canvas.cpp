/*
 * The battle bar's drawing (bar_canvas.h). The letters are the disc's: each glyph of its font file, 24
 * lines high, is taken once the font is loaded, made three times as fine with its edges kept sharp, and
 * laid in one picture; a letter the font lacks comes from assets/language/letters.bin, as the game's own
 * text gets it (decision 0058). Everything goes out through the engine's textured 2D strip.
 */

#include "bar_canvas.h"

#include <dolphin/gx.h>
#include <png.h>

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <vector>

extern "C" {
#include "../language/letters.h"
#include "platform.h"

/* src/engine */
typedef struct TexturedVertex {
  float x, y, z, s, t;
  uint32_t color; /* 0xAARRGGBB */
} TexturedVertex;
void primitive_textured_strip_2d(const TexturedVertex *vertices, int32_t count, int32_t enabled);
void render_forget_loaded_state(void);
void render_set_depth_test(int32_t enabled, int32_t mode, int32_t update);
float screen_depth_map_range(float depth);
void *text_find_glyph(int code, int32_t *packed);
void text_expand_glyph(unsigned char *dst, const unsigned char *src);
extern int32_t font_loader_state;
int skies_language_text_encoding(void);
void skies_scene_at_once(int on);
void skies_gx_end(void); /* src/sdk/gx_draw.c */

/* src/features/logo/title_logo.cpp */
unsigned char *skies_rgba_mips(unsigned char *pixels, unsigned width, unsigned height, unsigned *levels);
void skies_rgba_texture_init(void *object, unsigned char *chain, unsigned width, unsigned height, unsigned levels);
}

namespace bar {

struct Picture {
  GXTexObj object;
  int w, h;
};

namespace {

constexpr float kStep = 0.00001f;
float depth;
const Picture *bound;

/* --- the letters ------------------------------------------------------------------------------- */

constexpr int kFine = 3, kWide = 12, kHigh = 24, kEdge = 2; /* a letter's cell, and the pixels of the font round it */
constexpr int kCellW = (kWide + 2 * kEdge) * kFine, kCellH = (kHigh + 2 * kEdge) * kFine;
constexpr int kFirst = 0x20, kLast = 0x180, kColumns = 32; /* ASCII, Latin-1 and Latin Extended-A */
constexpr int kRowsOf = (kLast - kFirst + kColumns - 1) / kColumns;

constexpr float kBetween = 2.2f, kSpace = 7.0f; /* the font's pixels from a letter to the next, and for a space */

struct Letter {
  bool there;
  float left, wide; /* its ink, in the font's pixels */
};
Letter letters[kLast - kFirst];
Picture *letter_picture;
float cap_top = 4.0f, cap_high = 16.0f; /* where the capitals are in the 24 lines */
bool letters_tried;

/* A letter's half of its 24x24 glyph, as coverage. 0 when there is none. */
bool take_letter(int code, float out[kHigh][kWide]) {
  unsigned char glyph[SKIES_GLYPH_BYTES] = {};
  int half = 0;
  if (code < 0x80 || (code < 0x100 && skies_language_text_encoding() == 1 /* the European disc's font */)) {
    int32_t packed = 0;
    const void *found = text_find_glyph(code, &packed);
    if (found == nullptr) {
      return false;
    }
    if (packed != 0) {
      text_expand_glyph(glyph, static_cast<const unsigned char *>(found));
    } else {
      std::memcpy(glyph, found, sizeof(glyph));
    }
    half = code & 1;
  } else if (!skies_letter_glyph((unsigned)code, 0, glyph)) {
    return false;
  }
  for (int y = 0; y < kHigh; ++y) {
    for (int x = 0; x < kWide; ++x) { /* I4, in tiles of 8x8 */
      const int px = x + half * kWide, byte = (y / 8 * 3 + px / 8) * 32 + y % 8 * 4 + px % 8 / 2;
      out[y][x] = (float)(px & 1 ? glyph[byte] & 15 : glyph[byte] >> 4) / 15.0f;
    }
  }
  return true;
}

float cubic(float t) { /* Catmull-Rom */
  t = std::fabs(t);
  return t < 1.0f ? (1.5f * t - 2.5f) * t * t + 1.0f : t < 2.0f ? ((-0.5f * t + 2.5f) * t - 4.0f) * t + 2.0f : 0.0f;
}

/* The letter at (x, y) of the font's pixels, between them. */
float sample(const float in[kHigh][kWide], float x, float y) {
  const int x0 = (int)std::floor(x), y0 = (int)std::floor(y);
  float sum = 0.0f;
  for (int j = y0 - 1; j <= y0 + 2; ++j) {
    for (int i = x0 - 1; i <= x0 + 2; ++i) {
      if (i >= 0 && i < kWide && j >= 0 && j < kHigh) {
        sum += in[j][i] * cubic(x - (float)i) * cubic(y - (float)j);
      }
    }
  }
  return sum;
}

void make_letters() {
  std::vector<unsigned char> pixels((size_t)kColumns * kCellW * kRowsOf * kCellH * 4, 255);
  for (size_t i = 3; i < pixels.size(); i += 4) {
    pixels[i] = 0;
  }
  float digits_left = kWide, digits_right = 0.0f;
  for (int code = kFirst; code < kLast; ++code) {
    float in[kHigh][kWide];
    Letter &letter = letters[code - kFirst];
    if (!take_letter(code, in)) {
      continue;
    }
    int left = kWide, right = -1, top = kHigh, foot = -1;
    for (int y = 0; y < kHigh; ++y) {
      for (int x = 0; x < kWide; ++x) {
        if (in[y][x] > 0.3f) {
          left = std::min(left, x);
          right = std::max(right, x);
          top = std::min(top, y);
          foot = std::max(foot, y);
        }
      }
    }
    letter.there = true;
    letter.left = right < 0 ? 0.0f : (float)left;
    letter.wide = right < 0 ? kSpace - kBetween : (float)(right - left + 1); /* a space has none */
    if (code == 'H' && foot > top) {
      cap_top = (float)top;
      cap_high = (float)(foot - top + 1);
    }
    if (code >= '0' && code <= '9' && right >= 0) {
      digits_left = std::min(digits_left, (float)left);
      digits_right = std::max(digits_right, (float)(right + 1));
    }
    const int cell_x = (code - kFirst) % kColumns * kCellW, cell_y = (code - kFirst) / kColumns * kCellH;
    for (int y = 0; y < kCellH; ++y) {
      for (int x = 0; x < kCellW; ++x) {
        const float value = sample(in, ((float)x + 0.5f) / kFine - kEdge - 0.5f, ((float)y + 0.5f) / kFine - kEdge - 0.5f);
        const float ink = std::clamp((value - 0.2f) / 0.45f, 0.0f, 1.0f); /* an edge a fine pixel wide or so */
        pixels[((size_t)(cell_y + y) * kColumns * kCellW + cell_x + x) * 4 + 3] = (unsigned char)(ink * 255.0f + 0.5f);
      }
    }
  }
  for (int code = '0'; code <= '9' && digits_right > digits_left; ++code) { /* numbers keep their width as they change */
    letters[code - kFirst].left = digits_left;
    letters[code - kFirst].wide = digits_right - digits_left;
  }
  letter_picture = picture(pixels.data(), kColumns * kCellW, kRowsOf * kCellH);
}

/* The next character of UTF-8, and `words` past it; a mark the font has no letter for is one it has. */
int next(const char *&words, const char *end) {
  const auto *p = reinterpret_cast<const unsigned char *>(words);
  const int more = p[0] < 0x80 ? 0 : p[0] < 0xE0 ? 1 : p[0] < 0xF0 ? 2 : 3;
  int code = more == 0 ? p[0] : p[0] & (0x3F >> more);
  ++words;
  for (int i = 0; i < more && words < end && (static_cast<unsigned char>(*words) & 0xC0) == 0x80; ++i) {
    code = code << 6 | (static_cast<unsigned char>(*words++) & 0x3F);
  }
  if (code == 0x2018 || code == 0x2019) {
    code = '\'';
  } else if (code == 0x201C || code == 0x201D) {
    code = '"';
  } else if (code == 0x2013 || code == 0x2014) {
    code = '-';
  }
  return code >= kFirst && code < kLast && letters[code - kFirst].there ? code : '?';
}

float per_pixel(float size) { return size * 0.7f / cap_high; }

/* --- to the engine ------------------------------------------------------------------------------- */

void send(const Picture *p, TexturedVertex *v, int count) {
  static Picture *white;
  if (p == nullptr) {
    if (white == nullptr) {
      const std::vector<unsigned char> pixels(8 * 8 * 4, 255);
      white = picture(pixels.data(), 8, 8);
    }
    p = white;
  }
  if (p == nullptr) {
    return;
  }
  if (p != bound) {
    skies_gx_end(); /* the last strip is held until the next graphics call of the game's: it would take this texture */
    GXLoadTexObj(const_cast<GXTexObj *>(&p->object), GX_TEXMAP0);
    bound = p;
  }
  const float z = screen_depth_map_range(depth); /* as every 2D drawer of the game does before its strip */
  for (int i = 0; i < count; ++i) {
    v[i].z = z;
  }
  depth += kStep;
  primitive_textured_strip_2d(v, count, 1);
}

} // namespace

Picture *picture(const unsigned char *rgba, int width, int height) {
  const size_t bytes = (size_t)width * (size_t)height * 4;
  auto *pixels = static_cast<unsigned char *>(std::malloc(bytes));
  unsigned levels = 0;
  if (pixels == nullptr) {
    return nullptr;
  }
  std::memcpy(pixels, rgba, bytes);
  unsigned char *chain = skies_rgba_mips(pixels, (unsigned)width, (unsigned)height, &levels);
  if (chain == nullptr) {
    return nullptr;
  }
  auto *p = new Picture{{}, width, height};
  skies_rgba_texture_init(&p->object, chain, (unsigned)width, (unsigned)height, levels);
  return p;
}

Picture *picture_png(const unsigned char *png, unsigned size) {
  png_image image = {};
  image.version = PNG_IMAGE_VERSION;
  if (png_image_begin_read_from_memory(&image, png, size)) {
    image.format = PNG_FORMAT_RGBA;
    std::vector<unsigned char> pixels(PNG_IMAGE_SIZE(image));
    if (png_image_finish_read(&image, nullptr, pixels.data(), 0, nullptr)) {
      return picture(pixels.data(), (int)image.width, (int)image.height);
    }
  }
  skies_log(SKIES_LOG_ERROR, "skies::bar", "a picture of the battle bar: %s", image.message);
  png_image_free(&image);
  return nullptr;
}

int picture_width(const Picture *p) { return p->w; }
int picture_height(const Picture *p) { return p->h; }

bool open(float from) {
  if (letter_picture == nullptr && !letters_tried && font_loader_state >= 3) {
    letters_tried = true;
    make_letters();
  }
  if (letter_picture == nullptr) {
    return false;
  }
  depth = from;
  bound = nullptr;
  skies_scene_at_once(1); /* the scene keeps the texture the game bound, not one of these (decision 0054) */
  return true;
}

void close() {
  skies_scene_at_once(0);
  render_forget_loaded_state();
}

void image(const Picture *p, float x, float y, float w, float h, float u0, float v0, float u1, float v1,
           uint32_t colour) {
  if (w <= 0.0f || h <= 0.0f || colour >> 24 == 0) {
    return;
  }
  const float across = p != nullptr ? 1.0f / (float)p->w : 0.0f, down = p != nullptr ? 1.0f / (float)p->h : 0.0f;
  const float s0 = p != nullptr ? u0 * across : 0.5f, s1 = p != nullptr ? u1 * across : 0.5f;
  const float t0 = p != nullptr ? v0 * down : 0.5f, t1 = p != nullptr ? v1 * down : 0.5f;
  TexturedVertex v[4] = {{x, y, 0.0f, s0, t0, colour},
                         {x, y + h, 0.0f, s0, t1, colour},
                         {x + w, y, 0.0f, s1, t0, colour},
                         {x + w, y + h, 0.0f, s1, t1, colour}};
  send(p, v, 4);
}

void box(float x, float y, float w, float h, uint32_t colour) { image(nullptr, x, y, w, h, 0, 0, 0, 0, colour); }

void nine(const Picture *p, float x, float y, float w, float h, float cut, float corner, uint32_t colour) {
  corner = std::min(corner, std::min(w, h) * 0.5f);
  if (p == nullptr || w <= 0.0f || h <= 0.0f || colour >> 24 == 0) {
    return;
  }
  const float xs[4] = {x, x + corner, x + w - corner, x + w}, ys[4] = {y, y + corner, y + h - corner, y + h};
  const float s = cut / (float)p->w, t = cut / (float)p->h;
  const float ss[4] = {0.0f, s, 1.0f - s, 1.0f}, ts[4] = {0.0f, t, 1.0f - t, 1.0f};
  TexturedVertex v[3 * 8 + 2 * 2];
  int count = 0;
  for (int row = 0; row < 3; ++row) {
    if (row > 0) { /* on to the next row, by triangles of no size */
      v[count] = v[count - 1];
      ++count;
      v[count++] = {xs[0], ys[row], 0.0f, ss[0], ts[row], colour};
    }
    for (int i = 0; i < 4; ++i) {
      v[count++] = {xs[i], ys[row], 0.0f, ss[i], ts[row], colour};
      v[count++] = {xs[i], ys[row + 1], 0.0f, ss[i], ts[row + 1], colour};
    }
  }
  send(p, v, count);
}

void fade(float x, float y, float w, float h, const uint32_t colours[4]) {
  TexturedVertex v[4];
  for (int i = 0; i < 4; ++i) {
    v[i] = {i & 2 ? x + w : x, i & 1 ? y + h : y, 0.0f, 0.5f, 0.5f, colours[i]};
  }
  send(nullptr, v, 4);
}

void shade(float x, float y, float w, float h, const uint32_t colours[4]) {
  skies_gx_end();
  render_set_depth_test(1, GX_LEQUAL, 0);
  fade(x, y, w, h, colours);
  skies_gx_end();
  render_set_depth_test(1, GX_LEQUAL, 1); /* as the 2D drawing has it */
}

void corners(const float (*at)[2], int count, uint32_t colour) {
  TexturedVertex v[4];
  for (int i = 0; i < count && i < 4; ++i) {
    v[i] = {at[i][0], at[i][1], 0.0f, 0.5f, 0.5f, colour};
  }
  send(nullptr, v, std::min(count, 4));
}

float width(const char *words, const char *end, float size) {
  float wide = 0.0f;
  while (words < end) {
    wide += letters[next(words, end) - kFirst].wide + kBetween;
  }
  return wide > 0.0f ? (wide - kBetween) * per_pixel(size) : 0.0f;
}
float width(const char *words, float size) { return width(words, words + std::strlen(words), size); }

void words(float x, float y, float size, uint32_t colour, const char *words, const char *end, float squeeze) {
  const float unit = per_pixel(size), across_unit = unit * squeeze;
  const float top = y + size * 0.18f - (cap_top + kEdge) * unit;
  if (end == nullptr) {
    end = words + std::strlen(words);
  }
  std::vector<TexturedVertex> strip; /* one for them all, joined by triangles of no size */
  const float across = 1.0f / (float)letter_picture->w, down = 1.0f / (float)letter_picture->h;
  while (words < end) {
    const int code = next(words, end);
    const Letter &letter = letters[code - kFirst];
    if (code != ' ' && code != 0xA0) {
      /* a pixel of the font past the ink on each side, for its soft edge */
      const float cell_x = (float)((code - kFirst) % kColumns * kCellW), cell_y = (float)((code - kFirst) / kColumns * kCellH);
      const float s0 = (cell_x + (letter.left - 1.0f + kEdge) * kFine) * across, s1 = s0 + (letter.wide + 2.0f) * kFine * across;
      const float t0 = cell_y * down, t1 = (cell_y + kCellH) * down;
      const float x0 = x - across_unit, x1 = x0 + (letter.wide + 2.0f) * across_unit, foot = top + (float)(kHigh + 2 * kEdge) * unit;
      const TexturedVertex first = {x0, top, 0.0f, s0, t0, colour};
      if (!strip.empty()) {
        strip.push_back(strip.back());
        strip.push_back(first);
      }
      strip.insert(strip.end(), {first, {x0, foot, 0.0f, s0, t1, colour}, {x1, top, 0.0f, s1, t0, colour}, {x1, foot, 0.0f, s1, t1, colour}});
    }
    x += (letter.wide + kBetween) * across_unit;
  }
  if (!strip.empty() && colour >> 24 != 0) {
    send(letter_picture, strip.data(), (int)strip.size());
  }
}

} // namespace bar
