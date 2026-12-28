/*
 * The Eternal logo in the boot intro (docs/title-logo.md, "The intro").
 *
 * At the end of the boot intro (the a299a02 event scene) the game builds its logo in
 * stages:
 *   1. the letters of "SKIES of ARCADIA" fly in one after another: each is a chunk
 *      model of its glyph (ei090001..ei090026), drawn several times a frame under
 *      different matrices (the ghost copies), with a light trail behind it (ei0901xx,
 *      the glyph's outline lofted towards the camera) and a white flash as it lands
 *      (an untextured model with the glyph's extent);
 *   2. the LEGENDS banner wipes in left to right: a run of chunk models (ei090011),
 *      one every 2 frames, each reaching further right;
 *   3. a trail of the whole logo's outline bursts out (ei090111), a flat quad of the
 *      whole logo (ei090504) takes over, and a white silhouette of it (ei090505)
 *      flashes over it and fades.
 *
 * Here each glyph model is drawn as a card cut from the Eternal logo
 * (assets/title/intro/pieces.png), through the game's own chunk path: the card's
 * vertex and polygon lists replace the glyph's, keep its material commands, and are
 * drawn under its matrix, so the motion, the ghost copies and their fades are the
 * game's. The cards sit where their letters are in the Eternal logo, laid out in the
 * glyphs' model space: as wide as the glyph row, its middle as high as the Legends
 * logo's, centred on the model's origin. In flight, and in its afterimages, a card is
 * drawn with the flight art instead (flight.png, the piece alone fading out inside its cuts): a piece runs on
 * past its cuts into its neighbours' art, which put together makes the logo but on a card
 * flying alone showed as a torn edge. A trail becomes a stack of the card's outline strokes
 * (edges.png) along the same loft as the glyph's, and the whole-logo trail the same
 * with the whole outline (outline.png). A white flash draws the card's white
 * silhouette (silhouettes.png) with its glyph's material. The banner models draw
 * "Eternal" with the wing, cut (with a soft edge) at the same share of its width as the
 * banner model reaches across the letters; once one has drawn all of it, the port draws
 * the whole banner itself after the glyph S's card for as long as the letters last (the
 * scene's own banner model, drawn after the light rays, stops showing from about 1096).
 * The flat quad draws the Eternal logo over the cards'
 * rectangle as the camera last saw it, and the flash its silhouette (mask.png) over
 * that rectangle grown by the flash's margin.
 *
 * The game draws the letters translucent, into the depth-sorted lists it replays after
 * the scene's opaque models, with depth writes off (the "muted" render flag 0x4000 of
 * scene_render_layered_pass), so the cloud sea's planes, which sort after the letters,
 * draw over whatever of a letter lies below the horizon. The Legends glyphs sit in one
 * line just above it; our second line (ARCADIA) sits in the cloud sea, where the planes
 * covered about two thirds of it. So once a card is drawn, it is drawn again into the
 * depth buffer alone (no colour, no alpha), with the alpha test letting through only
 * where the card is nearly opaque: the planes then stay behind the art, and still mist
 * over the card's soft glow, as they do over the Legends glyphs (porting rules has no
 * entry: this departs only from how the port's own replacement art is drawn).
 *
 * The pieces are found by name in the game's list of loaded textures (loaded_texture_list),
 * read again each frame: a model is one of them when its first texture command binds
 * one of those textures. --legacy-title-logo keeps the Legends logo here too.
 */
#include <dolphin/gx/GXEnum.h>
#include <dolphin/gx/GXStruct.h>
#include <dolphin/gx/GXTexture.h>

#include <atomic>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <thread>
#include <unordered_map>
#include <vector>

#include "intro_logo_pieces.h"

extern "C" {
#include "platform.h"

extern const unsigned char skies_intro_pieces_png[];
extern const unsigned long skies_intro_pieces_png_size;
extern const unsigned char skies_intro_flight_png[];
extern const unsigned long skies_intro_flight_png_size;
extern const unsigned char skies_intro_silhouettes_png[];
extern const unsigned long skies_intro_silhouettes_png_size;
extern const unsigned char skies_intro_edges_png[];
extern const unsigned long skies_intro_edges_png_size;
extern const unsigned char skies_intro_outline_png[];
extern const unsigned long skies_intro_outline_png_size;
extern const unsigned char skies_intro_mask_png[];
extern const unsigned long skies_intro_mask_png_size;
extern const unsigned char skies_eternal_logo_png[];
extern const unsigned long skies_eternal_logo_png_size;

extern void* skies_texture_list;
extern float* matrix_stack_top;    /* the matrix stack's top (3x4, row-major) */
extern float model_projection[16]; /* the projection the model path loads (4x4, row-major) */
extern void* loaded_texture_list;     /* the loaded-texture list (texture_cache_register_archive_texture's nodes) */
unsigned int skies_vi_frames(void);
extern float scene_diffuse_offset[]; /* the scene's offset to model diffuse colours (A, R, G, B) */

// The model draw's state (chunk_cpu.c) and its strip walker, for the cards' depth walk.
extern int draw_pass;  /* the draw pass: 1 and 2 opaque, 3 to 6 translucent */
extern int chunk_draw_layer;  /* the layer the walker draws: 1 skips translucent strips */
extern int transformed_vertex_kind;  /* the transformed vertices' kind */
extern unsigned char* transformed_vertices; /* the transformed vertices */
extern int chunk_draw_flags;  /* the drawers' control flags: 0x800 forces strip flags */
extern int forced_strip_keep_mask;  /* the strip flags kept, then */
extern int forced_strip_set_mask;  /* and those set (chunk_cpu_set_forced_strip_flags) */
void chunk_cpu_walk_strips_effect(short* stream, unsigned kind, void* context);
unsigned chunk_cpu_transform_vertices_effect(unsigned* cursor, void* base);
void view_load_projection_lit_no_model(void);
// The alpha test the TEV setups load for translucent strips (material_set_draw_parameters
// and material_set_pointer with slot 1; tev_setup_textured): the depth compare's place,
// then compare 0, reference 0, the operation, compare 1, reference 1.
extern void* z_compare_before_texture;
extern int alpha_compare_0;
extern unsigned char alpha_ref_0;
extern int alpha_compare_op;
extern int alpha_compare_1;
extern unsigned char alpha_ref_1;
// The GX adapters (src/sdk/bridge_generated.c, real_clouds.cpp).
void fn_80251AAC(int update);  /* GXSetColorUpdate */
void fn_80251AD8(int update);  /* GXSetAlphaUpdate */
void fn_80251B04(int compare, GXCompare func, int update); /* GXSetZMode */
void fn_80251B38(int before_texture);                     /* GXSetZCompLoc */
void fn_802514C8(GXCompare c0, int r0, GXAlphaOp op, GXCompare c1, int r1); /* GXSetAlphaCompare */
// The render state (render_state.h, retail layout): its first three halfwords are the
// depth mode the game last set (render_set_depth_test): compare, function, update.
extern unsigned short render_state_current[];
}

namespace {
constexpr int kPieces = SKIES_INTRO_PIECES;
constexpr int kBanner = kPieces - 1;
constexpr int kTrailSlices = 24;
constexpr unsigned char kDepthAlpha = 230; // a card writes depth where its alpha is at least this
constexpr float kWipeFeather = 0.06f; // the banner's soft wipe front, per card width
constexpr int kWipeSlices = 8;        // in this many steps of alpha
constexpr int kMaxShapes = 400;       // card strips given a vertex count of their own (--fps pairing)
constexpr float kWholeShare = 0.95f;  // a banner model reaching this share draws the whole banner
constexpr float kLanding = 8.f;       // a letter this close to the glyph S's pose shows its piece next frame

enum class Kind { None, Letter, Trail, Banner, Flat, Flash, White, Outline };
struct Role {
  Kind kind;
  int piece;
};

// The intro's textures, in the order of the logo's letters.
struct Name {
  const char* name;
  Kind kind;
  int piece;
};
constexpr Name kNames[] = {
    {"ei090001", Kind::Letter, 0},  {"ei090002", Kind::Letter, 1},  {"ei090003", Kind::Letter, 2},
    {"ei090004", Kind::Letter, 3},  {"ei090005", Kind::Letter, 4},  {"ei090006", Kind::Letter, 5},
    {"ei090007", Kind::Letter, 6},  {"ei090008", Kind::Letter, 7},  {"ei090009", Kind::Letter, 8},
    {"ei090010", Kind::Letter, 9},  {"ei090024", Kind::Letter, 10}, {"ei090025", Kind::Letter, 11},
    {"ei090026", Kind::Letter, 12}, {"ei090101", Kind::Trail, 0},   {"ei090102", Kind::Trail, 1},
    {"ei090103", Kind::Trail, 2},   {"ei090104", Kind::Trail, 3},   {"ei090105", Kind::Trail, 4},
    {"ei090106", Kind::Trail, 5},   {"ei090107", Kind::Trail, 6},   {"ei090108", Kind::Trail, 7},
    {"ei090109", Kind::Trail, 8},   {"ei090110", Kind::Trail, 9},   {"ei090124", Kind::Trail, 10},
    {"ei090125", Kind::Trail, 11},  {"ei090126", Kind::Trail, 12},  {"ei090011", Kind::Banner, kBanner},  {"ei090111", Kind::Outline, -1},
    {"ei090504", Kind::Flat, -1},   {"ei090505", Kind::Flash, -1},
};
constexpr int kNameCount = sizeof(kNames) / sizeof(kNames[0]);

// texture_cache_register_archive_texture's loaded-texture node (host layout): the archive entry's name, its texture
// name record (whose third word, at +0x28, the registration left holding the texture's
// cache binding) and the link.
struct TextureNode {
  char name[0x20];
  uint32_t record[2];
  uint32_t binding;
  int32_t refs;
  TextureNode* next;
};
static_assert(offsetof(TextureNode, binding) == 0x28 && offsetof(TextureNode, next) == 0x30,
              "texture_cache_register_archive_texture's node: binding at +0x28, link at +0x30");

struct Rect {
  float x0, y0, x1, y1;
};

struct Texture {
  GXTexObj obj;
  unsigned char* pixels = nullptr; // the mip chain obj reads, kept while the program runs
  float width = 0.f, height = 0.f;
  unsigned levels = 0;             // the chain's levels (init_textures gives obj them)
};

struct Quad {
  Rect r;
  float z;
  float u1;          // the quad's right edge in the card's texture (0-1), for the banner's cut
  float u0 = 0.f;    // and its left edge
  float alpha = 1.f; // its share of the material's alpha (the banner's soft wipe front)
};

// A chunk model drawn as one of ours: its replacement lists, built once.
struct Model {
  uint32_t vlist = 0, plist = 0; // the model's own list words, to notice a reused address
  Role role{Kind::None, -1};
  Rect bbox{};                   // the glyph model's x/y extent
  float z0 = 0.f, z1 = 0.f;      // its z extent
  const int16_t* source = nullptr; // the model's own polygon list
  std::vector<uint32_t> verts;
  std::vector<int16_t> polys;
  bool built = false;
  int16_t strip = 0;             // its strip's header word

  // What build_lists was given, to build the polygon lists of the model's afterimages
  // (copy_polys): each copy the scene draws gets a list whose strips have vertex counts
  // of their own, kept while the copy lasts.
  bool unique = false;
  const int16_t* prefix = nullptr; // the polygon list whose material commands the card keeps
  uint32_t vhead = 0;              // the vertex list's first word
  std::vector<Quad> quads;
  std::vector<std::vector<int16_t>> variants; // by variant number; 0 is polys
  std::unordered_map<uint64_t, int> copies;   // this frame's copies: their variant numbers
  std::unordered_map<uint64_t, int> previous; // and those of the last frame the model was drawn in
  unsigned copiesFrame = ~0u;

  // A letter flies in with the flight art and shows its piece once it has landed
  // (note_letter): its matrix (not an afterimage's) as last drawn, and whether it had all
  // but reached the glyph S's then.
  float mtx[12] = {};
  unsigned mtxFrame = ~0u;
  bool landed = false;
};

bool s_enabled = true;
bool s_loaded = false;
bool s_failed = false;

// The art decoded on a thread of its own (skies_intro_logo_prepare): ready() takes it.
// Detached, and nothing it touches has a destructor, so quitting before the logo is safe.
bool s_decoding = false;                 // the thread was started
std::atomic<bool> s_decoded{false};      // and has finished (its results below are written)
bool s_decodeOk = false;
double s_decodeMs = 0.0;
std::chrono::steady_clock::time_point s_decodeEnd;
Texture s_piece[kPieces];
Texture s_flight[kPieces]; // the pieces alone, fading out inside their cuts: the letters in flight
Texture s_silhouette[kPieces];
Texture s_edge[kPieces];
Texture s_outline;
Texture s_flat;
Texture s_flash;

unsigned s_frame = ~0u;
uint32_t s_bindings[kNameCount];
bool s_any = false;
std::unordered_map<const void*, Model> s_models;

bool s_haveGlyphS = false;
Rect s_glyphS{};            // the glyph S model's extent: the layout's anchor
float s_lettersRight = 0.f; // the right edge of the glyph models seen, for the banner's wipe
bool s_haveScreen = false;
Rect s_screen{};            // the cards' layout as last projected, 640x480
Texture* s_quadTexture = nullptr; // the art for the effect quad being drawn
float s_savedOffset[4] = {};      // the diffuse offset's colour while a trail draws
bool s_offsetSaved = false;
int16_t* s_depthPolys = nullptr;  // the letter card just drawn, for its depth walk
int16_t s_depthStrip = 0;         // and its strip's header word

// Once the banner has wiped in, the port draws it itself, right after the glyph S's card,
// until the flat logo takes over, before the three models the scene draws between the
// letters and its banner model (the light rays): from about 1096 the scene's banner,
// drawn after them, no longer shows, which left the cards without "Eternal" and the
// wing until the flat logo at 1103.
Model* s_banner = nullptr;      // the whole banner, once a banner model has drawn all of it
unsigned s_bannerFrame = ~0u;   // the frame the port last drew it in
bool s_bannerNext = false;      // the glyph S's card was just drawn: draw the banner after it
float s_letterMtx[12] = {};     // the glyph S card's matrix, this frame
unsigned s_letterFrame = ~0u;
float s_bannerRel[12] = {};     // the banner's matrix relative to the glyph S's
bool s_haveRel = false;
int s_shapes = 0;               // card strips given a vertex count of their own so far
uint64_t s_copy = 0;            // the afterimage being drawn (putmodel_ex_draw_afterimages), or 0

uint16_t swap16(uint16_t v) { return static_cast<uint16_t>(v << 8 | v >> 8); }

// Takes the pixels (freed by skies_rgba_mips, which keeps a mip chain of them). Only the
// chain: init_textures makes the GXTexObj on the game thread.
bool make_texture(Texture& t, unsigned char* pixels, unsigned w, unsigned h) {
  t.pixels = skies_rgba_mips(pixels, w, h, &t.levels);
  t.width = static_cast<float>(w);
  t.height = static_cast<float>(h);
  return t.pixels != nullptr;
}

// Cuts each piece's cell out of an atlas into a texture of its own.
bool cut(const unsigned char* atlas, unsigned aw, unsigned ah, Texture* out) {
  for (int k = 0; k < kPieces; ++k) {
    const auto& c = skies_intro_pieces[k].cell;
    const auto x0 = static_cast<unsigned>(std::lround(c[0] * aw));
    const auto y0 = static_cast<unsigned>(std::lround(c[1] * ah));
    const auto w = static_cast<unsigned>(std::lround(c[2] * aw)) - x0;
    const auto h = static_cast<unsigned>(std::lround(c[3] * ah)) - y0;
    auto* px = static_cast<unsigned char*>(std::malloc(static_cast<size_t>(w) * h * 4));
    if (px == nullptr) {
      return false;
    }
    for (unsigned y = 0; y < h; ++y) {
      std::memcpy(px + static_cast<size_t>(y) * w * 4, atlas + (static_cast<size_t>(y0 + y) * aw + x0) * 4,
                  static_cast<size_t>(w) * 4);
    }
    if (!make_texture(out[k], px, w, h)) {
      return false;
    }
  }
  return true;
}

bool load() {
  unsigned w = 0, h = 0;
  unsigned char* atlas = skies_png_rgba(skies_intro_pieces_png, skies_intro_pieces_png_size, &w, &h);
  bool pieces = atlas != nullptr && cut(atlas, w, h, s_piece);
  if (pieces) {
    // flight.png is the flight art's alpha (grey, decoded as RGBA with it in each colour
    // channel), in pieces.png's cells; the colours are the pieces'.
    unsigned fw = 0, fh = 0;
    unsigned char* alpha = skies_png_rgba(skies_intro_flight_png, skies_intro_flight_png_size, &fw, &fh);
    pieces = alpha != nullptr && fw == w && fh == h;
    if (pieces) {
      for (size_t i = 0; i < static_cast<size_t>(w) * h; ++i) {
        atlas[i * 4 + 3] = alpha[i * 4];
      }
      pieces = cut(atlas, w, h, s_flight);
    }
    std::free(alpha);
  }
  std::free(atlas);
  if (!pieces) {
    return false;
  }
  atlas = skies_png_rgba(skies_intro_silhouettes_png, skies_intro_silhouettes_png_size, &w, &h);
  const bool silhouettes = atlas != nullptr && cut(atlas, w, h, s_silhouette);
  std::free(atlas);
  if (!silhouettes) {
    return false;
  }
  atlas = skies_png_rgba(skies_intro_edges_png, skies_intro_edges_png_size, &w, &h);
  const bool edges = atlas != nullptr && cut(atlas, w, h, s_edge);
  std::free(atlas);
  if (!edges) {
    return false;
  }
  unsigned char* px = skies_png_rgba(skies_eternal_logo_png, skies_eternal_logo_png_size, &w, &h);
  if (px == nullptr) {
    return false;
  }
  if (!make_texture(s_flat, px, w, h)) {
    return false;
  }
  px = skies_png_rgba(skies_intro_outline_png, skies_intro_outline_png_size, &w, &h);
  if (px == nullptr) {
    return false;
  }
  if (!make_texture(s_outline, px, w, h)) {
    return false;
  }
  px = skies_png_rgba(skies_intro_mask_png, skies_intro_mask_png_size, &w, &h);
  if (px == nullptr) {
    return false;
  }
  if (!make_texture(s_flash, px, w, h)) {
    return false;
  }
  return true;
}

// Gives each texture's GXTexObj its chain (load made the chains, maybe on another thread).
void init_textures() {
  auto init = [](Texture& t) {
    skies_rgba_texture_init(&t.obj, t.pixels, static_cast<unsigned>(t.width), static_cast<unsigned>(t.height),
                            t.levels);
  };
  for (int k = 0; k < kPieces; ++k) {
    init(s_piece[k]);
    init(s_flight[k]);
    init(s_silhouette[k]);
    init(s_edge[k]);
  }
  init(s_outline);
  init(s_flat);
  init(s_flash);
}

/*
 * ready: whether the intro logo's art is loaded, loading it the first time it is needed.
 * Game: none (port feature).
 * In: s_enabled (--legacy-title-logo clears it); the art decoded by
 *   skies_intro_logo_prepare's thread, if it was started.
 * Out: true once every texture's GXTexObj is initialised; false under
 *   --legacy-title-logo or if the art failed to decode (then never tried again).
 * Side effects: the first call waits for the decoding thread if it hasn't finished (and
 *   logs how long), or decodes on this thread if none was started; initialises the
 *   GXTexObjs here, on the game thread.
 * Confirmed: Odin 2 Portal, --fps 60, 2026-12-17 (build/thor-stutter/after/logo): decoding
 *   here on the logo's first frame stopped the screen for about 480 ms (issue 1, "a
 *   stutter when the intro shows the new logo").
 */
bool ready() {
  if (!s_enabled || s_failed) {
    return false;
  }
  if (!s_loaded) {
    bool ok;
    if (s_decoding) {
      if (!s_decoded.load(std::memory_order_acquire)) {
        const auto start = std::chrono::steady_clock::now();
        while (!s_decoded.load(std::memory_order_acquire)) {
          std::this_thread::sleep_for(std::chrono::milliseconds(1));
        }
        skies_log(SKIES_LOG_INFO, "skies::intro_logo",
                  "the logo's art was still decoding when the logo began: waited %.0f ms for it",
                  std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count());
      } else {
        skies_log(SKIES_LOG_INFO, "skies::intro_logo", "the logo's art was decoded in %.0f ms, %.1f s before it was needed",
                  s_decodeMs,
                  std::chrono::duration<double>(std::chrono::steady_clock::now() - s_decodeEnd).count());
      }
      ok = s_decodeOk;
    } else {
      ok = load();
    }
    if (ok) {
      init_textures();
    }
    s_loaded = ok;
    s_failed = !ok;
  }
  return s_loaded;
}

// Reads the loaded-texture list once a frame: which of the intro's textures are loaded,
// under which bindings. Forgets the models when none is (the scene was released, and
// its addresses may be reused).
void refresh() {
  const unsigned frame = skies_vi_frames();
  if (frame == s_frame) {
    return;
  }
  s_frame = frame;
  bool any = false;
  for (auto& b : s_bindings) {
    b = 0;
  }
  int guard = 0;
  for (auto* node = static_cast<TextureNode*>(loaded_texture_list); node != nullptr && guard < 100000;
       node = node->next, ++guard) {
    if (std::strncmp(node->name, "ei090", 5) != 0) {
      continue;
    }
    for (int i = 0; i < kNameCount; ++i) {
      if (std::strncmp(node->name, kNames[i].name, 8) == 0 && (node->name[8] == '\0' || node->name[8] == '.')) {
        s_bindings[i] = node->binding;
        any = true;
      }
    }
  }
  if (!any && s_any) {
    s_banner = nullptr;
    s_haveRel = false;
    s_shapes = 0;
    s_models.clear();
    s_haveGlyphS = false;
    s_haveScreen = false;
    s_lettersRight = 0.f;
  }
  s_any = any;
}

Role role_of(uint32_t binding) {
  if (binding != 0) {
    for (int i = 0; i < kNameCount; ++i) {
      if (s_bindings[i] == binding) {
        return {kNames[i].kind, kNames[i].piece};
      }
    }
  }
  return {Kind::None, -1};
}

// The cache binding a texture list entry names (12-byte name records: descriptor,
// flags, binding).
uint32_t list_binding(const void* list, uint32_t index) {
  if (list == nullptr) {
    return 0;
  }
  const auto* table = static_cast<const uint32_t*>(list);
  if (index >= table[1]) {
    return 0;
  }
  const auto* entries = static_cast<const uint32_t*>(skies_host_address(table[0]));
  return entries != nullptr ? entries[index * 3 + 2] : 0;
}

// The binding of the first texture a chunk polygon list binds (chunk_cpu_walk_strips_effect's walk:
// 0-7 state commands, 8-0xF a texture with its index next, 0x10-0x3F a material with
// a word count; a strip, 0x40 on, ends the search).
uint32_t first_binding(const int16_t* p) {
  for (int guard = 0; p != nullptr && guard < 256; ++guard) {
    const int word = *p++;
    const int op = word & 0xFF;
    if (op == 0xFF || op == 4 || op >= 0x40) {
      return 0;
    }
    if (op < 8) {
      continue;
    }
    if (op < 0x10) {
      return list_binding(skies_texture_list, static_cast<uint16_t>(*p) & 0x1FFF);
    }
    const int count = *p++;
    p += count;
  }
  return 0;
}

// The glyph model's extent, from its vertex list (chunk_cpu_transform_vertices_effect's commands: a header word
// with the block's word count in its high half, a word with the vertex count, then the
// vertices, each starting with its position).
bool extent(const uint32_t* cmd, Rect& r, float& z0, float& z1) {
  r = {1e9f, 1e9f, -1e9f, -1e9f};
  z0 = 1e9f;
  z1 = -1e9f;
  bool any = false;
  for (int guard = 0; cmd != nullptr && (cmd[0] & 0xFF) != 0xFF && guard < 64; ++guard) {
    const uint32_t words = cmd[0] >> 16;
    const uint32_t count = cmd[1] >> 16;
    const uint32_t stride = count != 0 ? (words - 1) / count : 0;
    if (stride >= 3) {
      const auto* v = reinterpret_cast<const float*>(cmd + 2);
      for (uint32_t i = 0; i < count; ++i, v += stride) {
        r.x0 = std::fmin(r.x0, v[0]);
        r.x1 = std::fmax(r.x1, v[0]);
        r.y0 = std::fmin(r.y0, v[1]);
        r.y1 = std::fmax(r.y1, v[1]);
        z0 = std::fmin(z0, v[2]);
        z1 = std::fmax(z1, v[2]);
        any = true;
      }
    }
    cmd += 1 + words;
  }
  return any;
}

// The Eternal logo laid out in the glyphs' model space (y up), centred on the model's
// x = 0 (where the camera ends up looking): as wide as the glyph row the glyph S starts
// (its left edge to the mirror of it), less kLayoutScale, and with the Eternal S's
// middle level with the glyph S's, then raised by kLayoutRaise of its height: the Legends
// logo is one line and a banner, ours two lines and "Eternal", so level S's alone left
// ours reaching further down, its middle 4.2% of the picture's height below the Legends
// logo's (57.4% of the way down against 53.2%, frame 1090; the layout is 40.5% of it high).
constexpr float kLayoutScale = 0.92f;
constexpr float kLayoutRaise = 0.104f;
Rect layout() {
  const auto& s = skies_intro_pieces[0].logo;
  const float width = -2.f * s_glyphS.x0 * kLayoutScale;
  const float height = width * s_flat.height / s_flat.width;
  const float top = (s_glyphS.y0 + s_glyphS.y1) / 2 + ((s[1] + s[3]) / 2 + kLayoutRaise) * height;
  return {-width / 2, top - height, width / 2, top};
}

// A piece's card in model space.
Rect card(const Rect& l, int piece) {
  const auto& p = skies_intro_pieces[piece].logo;
  const float w = l.x1 - l.x0;
  const float h = l.y1 - l.y0;
  return {l.x0 + p[0] * w, l.y1 - p[3] * h, l.x0 + p[2] * w, l.y1 - p[1] * h};
}

// Copies the polygon list's material and state commands, without its textures (the
// card's is bound directly), up to its first strip, whose header word goes to *strip.
bool copy_prefix(const int16_t* p, std::vector<int16_t>& out, int& strip) {
  for (int guard = 0; p != nullptr && guard < 256; ++guard) {
    const int o = *p & 0xFF;
    if (o == 0xFF || o == 4 || o == 5) {
      return false;
    }
    if (o >= 0x40) {
      strip = static_cast<uint16_t>(*p);
      return true;
    }
    if (o < 8) {
      out.push_back(*p++);
      continue;
    }
    if (o < 0x10) {
      p += 2;
      if ((*p & 0x18) != 0) {
        p += 8;
      }
      continue;
    }
    const int count = p[1];
    out.insert(out.end(), p, p + 2 + count);
    p += 2 + count;
  }
  return false;
}

// Builds a vertex list of the quads' corners and a polygon list of one strip each. With
// white, the material's diffuse becomes opaque white (a white flash's silhouette).
void build_lists(Model& m, const int16_t* plist, const uint32_t* vlist, const std::vector<Quad>& quads, bool white,
                 bool unique) {
  int strip = 0;
  std::vector<int16_t> prefix;
  if (!copy_prefix(plist, prefix, strip)) {
    return;
  }
  // The first material command's first colour is the diffuse, two halfwords that
  // material_apply_material_chunk reads as B<<8|G and R<<8|A.
  size_t material = prefix.size();
  for (size_t i = 0; i + 3 < prefix.size();) {
    const int o = prefix[i] & 0xFF;
    if (o < 8) {
      ++i;
      continue;
    }
    const int count = prefix[i + 1];
    if (count >= 2) {
      material = i;
      break;
    }
    i += 2 + count;
  }
  if (white && material < prefix.size()) {
    prefix[material + 2] = static_cast<int16_t>(0xFFFF);
    prefix[material + 3] = static_cast<int16_t>(0xFFFF);
  }
  const int n = static_cast<int>(quads.size());
  m.verts.clear();
  m.verts.push_back((vlist[0] & 0xFFFF) | static_cast<uint32_t>(1 + n * 4 * 6) << 16);
  m.verts.push_back(static_cast<uint32_t>(n * 4) << 16);
  for (const auto& q : quads) {
    const float corners[4][2] = {{q.r.x0, q.r.y1}, {q.r.x0, q.r.y0}, {q.r.x1, q.r.y1}, {q.r.x1, q.r.y0}};
    for (const auto& c : corners) {
      const float v[6] = {c[0], c[1], q.z, 0.f, 0.f, 1.f};
      uint32_t w[6];
      std::memcpy(w, v, sizeof(v));
      m.verts.insert(m.verts.end(), w, w + 6);
    }
  }
  m.verts.push_back(0xFF);

  // The strip keeps the glyph's strip type and flags; texture coordinates are 0-256
  // (UVN, 0x41) or 0-1024 (UVH, 0x42), stored byte-reversed as the model data has them.
  if ((strip & 0xFF) != 0x41 && (strip & 0xFF) != 0x42) {
    strip = (strip & 0xFF00) | 0x41; // an untextured strip (the white flash): textured, UVN
  }
  const int one = (strip & 0xFF) == 0x42 ? 1024 : 256;
  m.strip = static_cast<int16_t>(strip);
  m.polys = prefix;
  // One strip block per run of quads with the same alpha; a run with another alpha than
  // the one before it gets the material command again first, its diffuse alpha scaled
  // (the scene's offset is still added to it, material_apply_material_chunk).
  float alpha = 1.f;
  for (int q0 = 0; q0 < n;) {
    int q1 = q0;
    while (q1 < n && quads[q1].alpha == quads[q0].alpha) {
      ++q1;
    }
    if (quads[q0].alpha != alpha && material < prefix.size()) {
      alpha = quads[q0].alpha;
      const int count = prefix[material + 1];
      const size_t at = m.polys.size();
      m.polys.insert(m.polys.end(), prefix.begin() + static_cast<long>(material),
                     prefix.begin() + static_cast<long>(material) + 2 + count);
      const int a = static_cast<uint16_t>(m.polys[at + 3]) & 0xFF;
      m.polys[at + 3] = static_cast<int16_t>((static_cast<uint16_t>(m.polys[at + 3]) & 0xFF00) |
                                             static_cast<int>(std::lround(a * alpha)));
    }
    const int k = q1 - q0;
    // With unique, each quad's strip repeats its last corner an even number of times (empty
    // triangles), a number no other card's strip uses: --fps pairs a draw with the previous
    // tick's by its shape (vertex count among it), so a card that appears (a new banner model
    // every 2 ticks, a wipe slice) has no partner and is drawn where it is, instead of being
    // blended with another card's quad in the pictures between ticks.
    std::vector<int> counts;
    int words = 1;
    for (int q = q0; q < q1; ++q) {
      const int extra = unique && s_shapes < kMaxShapes ? 2 * ++s_shapes : 0;
      counts.push_back(4 + extra);
      words += 1 + 3 * (4 + extra);
    }
    m.polys.push_back(static_cast<int16_t>(strip));
    m.polys.push_back(static_cast<int16_t>(words));
    m.polys.push_back(static_cast<int16_t>(k));
    for (int q = q0; q < q1; ++q) {
      const int u0 = static_cast<int>(std::lround(quads[q].u0 * (one - 1)));
      const int u1 = static_cast<int>(std::lround(quads[q].u1 * (one - 1)));
      const int uv[4][2] = {{u0, 0}, {u0, one - 1}, {u1, 0}, {u1, one - 1}};
      const int count = counts[static_cast<size_t>(q - q0)];
      m.polys.push_back(static_cast<int16_t>(count));
      for (int c = 0; c < count; ++c) {
        const int corner = c < 4 ? c : 3;
        m.polys.push_back(static_cast<int16_t>(q * 4 + corner));
        m.polys.push_back(static_cast<int16_t>(swap16(static_cast<uint16_t>(uv[corner][0]))));
        m.polys.push_back(static_cast<int16_t>(swap16(static_cast<uint16_t>(uv[corner][1]))));
      }
    }
    q0 = q1;
  }
  m.polys.push_back(0xFF);
  m.built = true;
}

// The polygon list to draw a model with. The scene draws a letter several times a frame:
// itself, and its afterimages (putmodel_ex_draw_afterimages), each at a fixed point of the
// letter's flight, all with one model and so one polygon list. --fps pairs a draw with the
// previous tick's by its shape and then by its order among the draws of that shape, and the
// afterimages sort by depth, so when the oldest ran out (1058 to 1064 for the last A) the
// rest shifted by one: the letter itself paired with the afterimage gone ahead of it and
// was drawn half way to it, a solid A right of ARCADIA in the picture between two ticks.
// So each afterimage gets a list of its own (a variant: the same strips with vertex counts
// no other strip uses), the one it had in the frame before, while it lasts. A new
// afterimage takes a variant none drawn in this frame or the one before has, so it pairs
// with nothing and is drawn where it is. The letter itself keeps the model's own list.
std::vector<int16_t>& copy_polys(Model& m, unsigned frame) {
  if (m.copiesFrame != frame) {
    m.previous.swap(m.copies);
    m.copies.clear();
    m.copiesFrame = frame;
  }
  if (s_copy == 0 || !m.unique) {
    return m.polys;
  }
  int v = 0;
  if (const auto it = m.copies.find(s_copy); it != m.copies.end()) {
    v = it->second;
  } else if (const auto was = m.previous.find(s_copy); was != m.previous.end()) {
    v = was->second;
  } else {
    const auto taken = [&m](int k) {
      for (const auto* set : {&m.copies, &m.previous}) {
        for (const auto& [key, n] : *set) {
          if (n == k) {
            return true;
          }
        }
      }
      return false;
    };
    for (v = 1; taken(v); ++v) {
    }
  }
  m.copies[s_copy] = v;
  while (static_cast<int>(m.variants.size()) <= v) {
    Model variant;
    if (!m.variants.empty()) {
      build_lists(variant, m.prefix, &m.vhead, m.quads, m.role.kind == Kind::White, true);
    }
    m.variants.push_back(std::move(variant.polys)); // variant 0 stays empty: it is m.polys
  }
  return m.variants[static_cast<size_t>(v)].empty() ? m.polys : m.variants[static_cast<size_t>(v)];
}

// Projects a model-space rectangle at depth z through the current matrix and projection
// into 640x480.
bool project(const Rect& r, float z, Rect& out) {
  const float* m = matrix_stack_top;
  const float* p = model_projection;
  out = {1e9f, 1e9f, -1e9f, -1e9f};
  const float xs[2] = {r.x0, r.x1};
  const float ys[2] = {r.y0, r.y1};
  for (float x : xs) {
    for (float y : ys) {
      const float vx = m[0] * x + m[1] * y + m[2] * z + m[3];
      const float vy = m[4] * x + m[5] * y + m[6] * z + m[7];
      const float vz = m[8] * x + m[9] * y + m[10] * z + m[11];
      const float cx = p[0] * vx + p[1] * vy + p[2] * vz + p[3];
      const float cy = p[4] * vx + p[5] * vy + p[6] * vz + p[7];
      const float cw = p[12] * vx + p[13] * vy + p[14] * vz + p[15];
      if (cw <= 1e-6f) {
        return false;
      }
      const float sx = (cx / cw + 1.f) * 320.f;
      const float sy = (1.f - cy / cw) * 240.f;
      out.x0 = std::fmin(out.x0, sx);
      out.x1 = std::fmax(out.x1, sx);
      out.y0 = std::fmin(out.y0, sy);
      out.y1 = std::fmax(out.y1, sy);
    }
  }
  return true;
}

// A trail: the outline of g (the far z end, z0) lofted to a copy scaled by s at the near
// end (z1). Finds that copy from the trail's extent and g's, and lofts the card c the
// same way, in slices.
void loft(const Rect& g, const Model& m, const Rect& c, std::vector<Quad>& quads) {
  const Rect& t = m.bbox;
  const float gw = g.x1 - g.x0, gh = g.y1 - g.y0;
  float s = 1.f;
  if (gh > 0.f && t.y0 < g.y0 - 1e-3f && t.y1 > g.y1 + 1e-3f) {
    s = (t.y1 - t.y0) / gh;
  } else if (gw > 0.f && t.x0 < g.x0 - 1e-3f && t.x1 > g.x1 + 1e-3f) {
    s = (t.x1 - t.x0) / gw;
  }
  const float fx0 = t.x0 < g.x0 - 1e-3f ? t.x0 : t.x1 - s * gw;
  const float fy0 = t.y0 < g.y0 - 1e-3f ? t.y0 : t.y1 - s * gh;
  // The card's far end: its own size scaled by s, moved as far from g's far end as the
  // card is from g, so a card away from its glyph trails parallel to it.
  const float fcx = fx0 + s * gw / 2 + ((c.x0 + c.x1) - (g.x0 + g.x1)) / 2;
  const float fcy = fy0 + s * gh / 2 + ((c.y0 + c.y1) - (g.y0 + g.y1)) / 2;
  const float hw = s * (c.x1 - c.x0) / 2, hh = s * (c.y1 - c.y0) / 2;
  const Rect far = {fcx - hw, fcy - hh, fcx + hw, fcy + hh};
  for (int i = 0; i < kTrailSlices; ++i) {
    const float a = (static_cast<float>(i) + 0.5f) / kTrailSlices;
    quads.push_back({{c.x0 + (far.x0 - c.x0) * a, c.y0 + (far.y0 - c.y0) * a, c.x1 + (far.x1 - c.x1) * a,
                      c.y1 + (far.y1 - c.y1) * a},
                     m.z0 + (m.z1 - m.z0) * a, 1.f});
  }
}

// The share of the banner card a banner model draws: the banner model reaches from its
// left edge to bbox.x1 of the letters' width. The scene's last banner model stops at
// 0.983 of it (the one before, at 0.908; 13 models, about 0.0755 apart), so from
// kWholeShare on it is the whole banner: no cut and no soft front.
float banner_share(const Model& m) {
  const float full = s_lettersRight - m.bbox.x0;
  const float share = full > 0.f ? (m.bbox.x1 - m.bbox.x0) / full : 1.f;
  return share >= kWholeShare ? 1.f : std::fmax(share, 0.f);
}

// The cards for a model, in model space; false to draw the model as it is.
bool cards(const Model& m, const Rect& l, std::vector<Quad>& quads) {
  const Rect c = m.role.piece >= 0 ? card(l, m.role.piece) : l;
  switch (m.role.kind) {
  case Kind::Letter:
  case Kind::White:
    quads.push_back({c, m.z0, 1.f});
    return true;
  case Kind::Banner: {
    // Draw the banner model's share of the piece, from its left.
    // The front of the wipe is soft: the last kWipeFeather of the card's width before it
    // fades out in kWipeSlices steps, so the wing and "Eternal" aren't cut along a
    // straight line as they appear.
    const float share = banner_share(m);
    const float w = c.x1 - c.x0;
    const float feather = share >= 1.f ? 0.f : std::fmin(kWipeFeather, share);
    const float solid = share - feather;
    if (solid > 0.f) {
      quads.push_back({{c.x0, c.y0, c.x0 + w * solid, c.y1}, m.z0, solid});
    }
    for (int i = 0; feather > 0.f && i < kWipeSlices; ++i) {
      const float a = solid + feather * static_cast<float>(i) / kWipeSlices;
      const float b = solid + feather * static_cast<float>(i + 1) / kWipeSlices;
      quads.push_back({{c.x0 + w * a, c.y0, c.x0 + w * b, c.y1}, m.z0, b, a,
                       1.f - (static_cast<float>(i) + 0.5f) / kWipeSlices});
    }
    return !quads.empty();
  }
  case Kind::Trail: {
    const Model* glyph = nullptr;
    for (const auto& [key, g] : s_models) {
      if (g.role.kind == Kind::Letter && g.role.piece == m.role.piece) {
        glyph = &g;
        break;
      }
    }
    if (glyph == nullptr) {
      return false;
    }
    loft(glyph->bbox, m, c, quads);
    return true;
  }
  case Kind::Outline: {
    // The whole logo's trail: lofted from the extent of the glyphs and the banner, as
    // the logo's own outline is.
    Rect g{1e9f, 1e9f, -1e9f, -1e9f};
    bool any = false;
    for (const auto& [key, o] : s_models) {
      if (o.role.kind == Kind::Letter || o.role.kind == Kind::Banner) {
        g = {std::fmin(g.x0, o.bbox.x0), std::fmin(g.y0, o.bbox.y0), std::fmax(g.x1, o.bbox.x1),
             std::fmax(g.y1, o.bbox.y1)};
        any = true;
      }
    }
    if (!any) {
      return false;
    }
    loft(g, m, l, quads);
    return true;
  }
  default:
    return false;
  }
}
} // namespace

extern "C" void skies_intro_logo_legacy(void) { s_enabled = false; }

/*
 * skies_intro_logo_prepare: starts decoding the intro logo's art on a thread of its own.
 * Game: none (port feature).
 * In: s_enabled (nothing under --legacy-title-logo).
 * Out: none.
 * Side effects: once, starts a detached thread that runs load() (decodes the PNGs, cuts
 *   the atlases into pieces and builds their mip chains; two 4096x2048 atlases at a time
 *   at most, freed down to the kept chains) and then sets s_decoded; ready() takes the
 *   result on the logo's first frame. The boot intro reaches the logo about 17 s in.
 * Confirmed: Odin 2 Portal, --fps 60, 2026-12-17 (build/thor-stutter/after/logo): decoded
 *   in 559 ms, 36 s before the logo; the logo's 488 ms stop is gone, peak RSS unchanged.
 */
extern "C" void skies_intro_logo_prepare(void) {
  if (!s_enabled || s_decoding || s_loaded || s_failed) {
    return;
  }
  s_decoding = true;
  std::thread([] {
    const auto start = std::chrono::steady_clock::now();
    s_decodeOk = load();
    s_decodeEnd = std::chrono::steady_clock::now();
    s_decodeMs = std::chrono::duration<double, std::milli>(s_decodeEnd - start).count();
    s_decoded.store(true, std::memory_order_release);
  }).detach();
}

namespace {
// Walks a letter card's polygon list again into the depth buffer only: colour and alpha
// updates off, depth compare LEQUAL with writes on, and the translucent strips' alpha
// test (through the globals tev_setup_textured reads) passing only alpha >= kDepthAlpha,
// tested before the depth write. Puts back the alpha-test globals and loads again the
// state they and the render state mirror render_state_current describe.
void depth_walk(int16_t* polys) {
  void* const place = z_compare_before_texture;
  const int c0 = alpha_compare_0, op = alpha_compare_op, c1 = alpha_compare_1;
  const unsigned char r0 = alpha_ref_0, r1 = alpha_ref_1;
  z_compare_before_texture = nullptr; // compare depth after texturing, so the alpha test gates the write
  alpha_compare_0 = GX_GEQUAL;
  alpha_ref_0 = kDepthAlpha;
  alpha_compare_op = GX_AOP_AND;
  alpha_compare_1 = GX_ALWAYS;
  alpha_ref_1 = 0;
  fn_80251AAC(0);
  fn_80251AD8(0);
  fn_80251B04(1, GX_LEQUAL, 1);
  // The strip drawers pick each strip's cull mode by the layer (strip_cull_modes_reversed and
  // strip_cull_modes): pass 4 draws layer 3 and then layer 4, and a card's faces draw in only
  // one of them, so the walk goes over every layer the pass drew.
  const int layer = chunk_draw_layer;
  for (int l = draw_pass == 4 ? 3 : layer; l <= layer; ++l) {
    chunk_draw_layer = l;
    chunk_cpu_walk_strips_effect(polys, static_cast<unsigned>(transformed_vertex_kind), transformed_vertices);
  }
  chunk_draw_layer = layer;
  z_compare_before_texture = place;
  alpha_compare_0 = c0;
  alpha_ref_0 = r0;
  alpha_compare_op = op;
  alpha_compare_1 = c1;
  alpha_ref_1 = r1;
  fn_80251AAC(1); // the game never leaves them off (boot.c turns them off and on again)
  fn_80251AD8(1);
  fn_80251B04(render_state_current[0], static_cast<GXCompare>(render_state_current[1]), render_state_current[2]);
  fn_80251B38(static_cast<int>(reinterpret_cast<uintptr_t>(place) & 0xFF));
  fn_802514C8(static_cast<GXCompare>(c0), r0, static_cast<GXAlphaOp>(op), static_cast<GXCompare>(c1), r1);
}

// out = a after b, for 3x4 row-major affine matrices (out may not alias either).
void compose(const float* a, const float* b, float* out) {
  for (int r = 0; r < 3; ++r) {
    for (int c = 0; c < 4; ++c) {
      out[r * 4 + c] = a[r * 4] * b[c] + a[r * 4 + 1] * b[4 + c] + a[r * 4 + 2] * b[8 + c] + (c == 3 ? a[r * 4 + 3] : 0.f);
    }
  }
}

// The inverse of a 3x4 row-major affine matrix; false when it has none.
bool invert(const float* m, float* out) {
  const float a = m[0], b = m[1], c = m[2], d = m[4], e = m[5], f = m[6], g = m[8], h = m[9], i = m[10];
  const float A = e * i - f * h, B = f * g - d * i, C = d * h - e * g;
  const float det = a * A + b * B + c * C;
  if (std::fabs(det) < 1e-12f) {
    return false;
  }
  const float r[9] = {A / det, (c * h - b * i) / det, (b * f - c * e) / det,
                      B / det, (a * i - c * g) / det, (c * d - a * f) / det,
                      C / det, (b * g - a * h) / det, (a * e - b * d) / det};
  for (int row = 0; row < 3; ++row) {
    out[row * 4] = r[row * 3];
    out[row * 4 + 1] = r[row * 3 + 1];
    out[row * 4 + 2] = r[row * 3 + 2];
    out[row * 4 + 3] = -(r[row * 3] * m[3] + r[row * 3 + 1] * m[7] + r[row * 3 + 2] * m[11]);
  }
  return true;
}

// Notes a letter's own draw (not an afterimage's) and, at the glyph S's, which letters have
// landed. The scene draws the letters last to first, the glyph S last, and a letter at rest
// under the S's matrix. A letter's last steps towards it are 13.7, 5.7, 0.9 and 0 (in the
// glyphs' model units, along the line it flies in on): one within kLanding of the S's
// matrix in this frame shows its piece from the next, from 0.9 away, where it already lines
// up with its neighbours (with the flight art there, the seams it shares with them showed
// as gaps for a frame). The glyph S, with nothing beside it yet when it rests, shows its
// piece once the first letter after it does.
void note_letter(Model& m, unsigned frame) {
  std::memcpy(m.mtx, matrix_stack_top, sizeof(m.mtx));
  m.mtxFrame = frame;
  float inverse[12];
  if (m.role.piece != 0 || !invert(m.mtx, inverse)) {
    return;
  }
  bool any = false;
  for (auto& [key, g] : s_models) {
    if (g.role.kind == Kind::Letter && g.role.piece != 0 && g.mtxFrame == frame) {
      float rel[12];
      compose(inverse, g.mtx, rel);
      g.landed = std::sqrt(rel[3] * rel[3] + rel[7] * rel[7] + rel[11] * rel[11]) < kLanding;
      any = any || g.landed;
    }
  }
  m.landed = any;
}

// Draws the whole banner card as its model would (its own lists, under its matrix as
// last seen relative to the glyph S's), for every layer the pass draws, then walks it
// into the depth buffer as a letter card is. Puts back the current matrix, the
// projection load and the vertex kind.
void draw_banner() {
  Model& b = *s_banner;
  float saved[12];
  std::memcpy(saved, matrix_stack_top, sizeof(saved));
  if (s_haveRel) {
    compose(s_bannerRel, saved, matrix_stack_top);
  }
  const int kind = transformed_vertex_kind;
  transformed_vertex_kind = static_cast<int>(chunk_cpu_transform_vertices_effect(b.verts.data(), transformed_vertices));
  view_load_projection_lit_no_model();
  GXLoadTexObj(&s_piece[kBanner].obj, GX_TEXMAP0);
  const int layer = chunk_draw_layer;
  for (int l = draw_pass == 4 ? 3 : layer; l <= layer; ++l) {
    chunk_draw_layer = l;
    chunk_cpu_walk_strips_effect(b.polys.data(), static_cast<unsigned>(transformed_vertex_kind), transformed_vertices);
  }
  chunk_draw_layer = layer;
  depth_walk(b.polys.data());
  std::memcpy(matrix_stack_top, saved, sizeof(saved));
  transformed_vertex_kind = kind;
}
} // namespace

/*
 * Game: none (host step after a chunk model is drawn, from chunk_cpu_draw_model_effect).
 * In: whether skies_intro_logo_model set the scene's diffuse offset aside for a trail, or
 *   left a letter card for its depth walk; the draw pass draw_pass and the walker's
 *   layer chunk_draw_layer the model was drawn with.
 * Out: none.
 * Side effects: restores the colour part of scene_diffuse_offset (the offset material_apply_material_chunk adds
 *   to model diffuse colours while bit 0x20 of chunk_draw_flags is set). After a letter card
 *   drawn as a translucent strip, walks it again into the depth buffer only, where its
 *   art is nearly opaque (depth_walk), so the cloud sea's planes, which the scene draws
 *   later with depth writes off, stay behind the letters. After the glyph S's card, once
 *   a banner model has drawn the whole banner, draws the banner card too (draw_banner,
 *   once a frame), so it lasts as long as the letters do.
 * Confirmed: intro trail captures before and after, per-channel tint measurements
 *   (the development notes, 2026-11-14); ARCADIA over the cloud sea before and after
 *   the depth walk, frames 1040-1160, 4:3 and --widescreen (docs/title-logo.md, 2026-12-07);
 *   the banner to the flat logo, every frame 1092-1103, --widescreen (2026-12-07).
 */
extern "C" void skies_intro_logo_drawn(void) {
  if (s_offsetSaved) {
    for (int c = 1; c < 4; ++c) {
      scene_diffuse_offset[c] = s_savedOffset[c];
    }
    s_offsetSaved = false;
  }
  if (s_depthPolys != nullptr) {
    int16_t* polys = s_depthPolys;
    s_depthPolys = nullptr;
    // The card's strip is translucent (attribute bit 8, as the walker reads it: the intro
    // forces it through chunk_draw_flags 0x800), so it drew only where the walker's layer was
    // not 1 (passes 1 and 3 to 6), and with the alpha test of slot 1 (the texture's alpha).
    int word = s_depthStrip;
    if (chunk_draw_flags & 0x800) {
      word = static_cast<int16_t>((word & forced_strip_keep_mask) | forced_strip_set_mask);
    }
    const bool translucent = ((word >> 8) & 8) != 0;
    if (translucent && draw_pass >= 1 && draw_pass <= 6 && chunk_draw_layer != 1) {
      depth_walk(polys);
      if (s_bannerNext && s_banner != nullptr && s_bannerFrame != skies_vi_frames()) {
        s_bannerFrame = skies_vi_frames();
        draw_banner();
      }
    }
  }
  s_bannerNext = false;
}

/*
 * Game: none (host hook, from putmodel_ex_draw_afterimages around each afterimage it draws).
 * In: the afterimage node being drawn, its pose (position, rotation and scale words) and its
 *   motion frame; a null node once it is drawn.
 * Out: none.
 * Side effects: s_copy names the afterimage (a hash of the node's address, pose and frame,
 *   which stay put while it lasts; 0 for none), for copy_polys to give it a polygon list
 *   of its own.
 * Confirmed: a trace of the last A's draws, 1057-1064: the letter and up to four
 *   afterimages a frame, the oldest running out at 1058, 1060, 1062 and 1064; --fps 60
 *   pictures of ticks 1015-1112 before and after (docs/title-logo.md, 2026-12-07).
 */
extern "C" void skies_intro_logo_afterimage(const void* node, const uint32_t* pose, float frame) {
  if (node == nullptr || pose == nullptr) {
    s_copy = 0;
    return;
  }
  uint64_t h = 14695981039346656037ull; // FNV-1a
  const auto mix = [&h](uint64_t word) {
    for (int b = 0; b < 8; ++b) {
      h = (h ^ ((word >> (8 * b)) & 0xFF)) * 1099511628211ull;
    }
  };
  mix(reinterpret_cast<uintptr_t>(node));
  for (int i = 0; i < 9; ++i) {
    mix(pose[i]);
  }
  uint32_t bits;
  std::memcpy(&bits, &frame, sizeof(bits));
  mix(bits);
  s_copy = h != 0 ? h : 1;
}

/*
 * Game: none (host replacement of the intro logo's glyph, trail and banner models).
 * In: a chunk model about to be drawn (chunk_cpu_draw_model_effect) and its vertex and polygon lists.
 * Out: 1 with *vlist and *plist pointing at a card's lists (the card's texture loaded
 *   into texture map 0), when the model is one of the intro logo's; 0 to draw the model.
 * Side effects: reads the loaded-texture list once a frame; caches each model's cards;
 *   records the layout's projection for the flat logo quad; for a trail, zeroes the
 *   colour part of the scene's diffuse offset scene_diffuse_offset until skies_intro_logo_drawn
 *   (the alpha part, the trails' fade, stays); for a letter card, leaves its polygon
 *   list for skies_intro_logo_drawn's depth walk; notes the glyph S card's matrix and
 *   the banner's relative to it; once the port has drawn the whole banner this frame,
 *   gives the scene's banner models an empty polygon list; draws an afterimage of a
 *   letter, flash or banner card with a polygon list of its own (copy_polys); draws a
 *   letter in flight, and every afterimage, with the flight art (flight.png: the piece
 *   alone, fading out inside its cuts) and a letter from 0.9 short of rest on with its
 *   piece (note_letter).
 * Confirmed: intro captures before and after (docs/title-logo.md); the flight art by --fps 60
 *   pictures of ticks 1015-1112 at 16:9 and 4:3 against d4c4de6a, which differ only from
 *   1023 to 1064, while letters and afterimages fly (2026-12-07).
 */
extern "C" int skies_intro_logo_model(void* model, void** vlist, void** plist) {
  if (!s_enabled || model == nullptr || *vlist == nullptr || *plist == nullptr) {
    return 0;
  }
  refresh();
  if (!s_any) {
    return 0;
  }
  const auto* words = static_cast<const uint32_t*>(model);
  const auto* polys = static_cast<const int16_t*>(*plist);
  const auto* verts = static_cast<const uint32_t*>(*vlist);
  auto it = s_models.find(model);
  if (it == s_models.end() || it->second.vlist != words[0] || it->second.plist != words[1]) {
    Model m;
    m.vlist = words[0];
    m.plist = words[1];
    m.source = polys;
    m.role = role_of(first_binding(polys));
    if (m.role.kind == Kind::Flat || m.role.kind == Kind::Flash || !extent(verts, m.bbox, m.z0, m.z1)) {
      m.role = {Kind::None, -1};
    } else if (m.role.kind == Kind::None && first_binding(polys) == 0) {
      // A letter's white flash: an untextured model just in front of its glyph, with
      // exactly the glyph's extent.
      for (const auto& [key, g] : s_models) {
        if (g.role.kind == Kind::Letter && std::fabs(g.bbox.x0 - m.bbox.x0) < 1e-3f &&
            std::fabs(g.bbox.x1 - m.bbox.x1) < 1e-3f && std::fabs(g.bbox.y0 - m.bbox.y0) < 1e-3f &&
            std::fabs(g.bbox.y1 - m.bbox.y1) < 1e-3f) {
          m.role = {Kind::White, g.role.piece};
          break;
        }
      }
    }
    it = s_models.insert_or_assign(model, std::move(m)).first;
  }
  Model& m = it->second;
  if (m.role.kind == Kind::None || !ready()) {
    return 0;
  }
  if (m.role.kind == Kind::Letter) {
    if (m.role.piece == 0 && !s_haveGlyphS) {
      s_glyphS = m.bbox;
      s_haveGlyphS = true;
    }
    s_lettersRight = std::fmax(s_lettersRight, m.bbox.x1);
  }
  if (!s_haveGlyphS) {
    return 0; // nothing to lay the cards out by yet: draw the game's
  }
  const Rect l = layout();
  if (!m.built) {
    std::vector<Quad> quads;
    const int16_t* prefix = polys;
    if (m.role.kind == Kind::White) {
      // A white flash's own material leaves the texture out: it draws with its glyph's.
      prefix = nullptr;
      for (const auto& [key, g] : s_models) {
        if (g.role.kind == Kind::Letter && g.role.piece == m.role.piece) {
          prefix = g.source;
          break;
        }
      }
    }
    if (prefix != nullptr && cards(m, l, quads)) {
      m.unique = m.role.kind == Kind::Letter || m.role.kind == Kind::White || m.role.kind == Kind::Banner;
      m.prefix = prefix;
      m.vhead = verts[0];
      m.quads = quads;
      build_lists(m, prefix, verts, quads, m.role.kind == Kind::White, m.unique);
    }
    if (!m.built) {
      return 0;
    }
  }
  if (m.role.kind == Kind::Letter) {
    Rect screen;
    if (project(l, m.z0, screen)) {
      s_screen = screen;
      s_haveScreen = true;
    }
  }
  const unsigned frame = skies_vi_frames();
  if (m.role.kind == Kind::Letter && m.role.piece == 0 && s_bannerFrame != frame) {
    // Until the banner is drawn this frame, the glyph S's card is where it goes.
    std::memcpy(s_letterMtx, matrix_stack_top, sizeof(s_letterMtx));
    s_letterFrame = frame;
  }
  if (m.role.kind == Kind::Banner) {
    if (banner_share(m) >= 1.f) {
      float inverse[12];
      if (s_letterFrame == frame && invert(s_letterMtx, inverse)) {
        compose(matrix_stack_top, inverse, s_bannerRel);
        s_haveRel = true;
      }
      if (s_banner == nullptr) {
        s_banner = &m;
      }
    }
    if (s_bannerFrame == frame) {
      // The port has drawn the whole banner this frame: the scene's banner models draw nothing.
      static int16_t none[] = {0xFF};
      *plist = none;
      return 1;
    }
  }
  if (m.role.kind == Kind::Letter && s_copy == 0) {
    note_letter(m, frame);
  }
  // A letter in flight, and each of its afterimages, draws alone: the flight art, whose cuts
  // fade out. Landed, it draws its piece, which runs on past the cuts under its neighbours,
  // so the letters put together are the logo.
  const bool flying = m.role.kind == Kind::Letter && (s_copy != 0 || !m.landed);
  const Texture& art = m.role.kind == Kind::Outline ? s_outline
                       : m.role.kind == Kind::Trail ? s_edge[m.role.piece]
                       : m.role.kind == Kind::White ? s_silhouette[m.role.piece]
                       : flying                     ? s_flight[m.role.piece]
                                                    : s_piece[m.role.piece];
  if (m.role.kind == Kind::Trail || m.role.kind == Kind::Outline) {
    // The scene adds an offset to the trails' diffuse colour (bit 0x20 of chunk_draw_flags,
    // material_apply_material_chunk): its alpha fades them in and out, and its colour part (red -0.61)
    // tints them for the Legends trail art. Ours keep the fade and take their colour
    // from their own art; skies_intro_logo_drawn puts the offset back.
    for (int c = 1; c < 4; ++c) {
      s_savedOffset[c] = scene_diffuse_offset[c];
      scene_diffuse_offset[c] = 0.f;
    }
    s_offsetSaved = true;
  }
  GXLoadTexObj(const_cast<GXTexObj*>(&art.obj), GX_TEXMAP0);
  std::vector<int16_t>& polys_drawn = copy_polys(m, frame);
  *vlist = m.verts.data();
  *plist = polys_drawn.data();
  s_depthPolys = m.role.kind == Kind::Letter ? polys_drawn.data() : nullptr;
  s_depthStrip = m.strip;
  s_bannerNext = m.role.kind == Kind::Letter && m.role.piece == 0;
  return 1;
}

/*
 * Game: none (host replacement of the intro's flat logo quad and its flash).
 * In: an effect quad's texture list and frame (effect_quad_draw_fullscreen, after it bound them) and its
 *   four corners (x, y pairs, 640x480).
 * Out: 1 when the quad is the intro's flat logo or flash: the corners are moved onto the
 *   cards' layout and the Eternal art is loaded into texture map 0; 0 otherwise.
 * Side effects: none beyond those.
 * Confirmed: intro captures before and after (docs/title-logo.md); with --widescreen at
 *   16:9 the quad matched the cards' width only with the factor applied (2026-12-07).
 */
extern "C" int skies_intro_logo_quad(void* list, int index, float* corners) {
  if (!s_enabled) {
    return 0;
  }
  refresh();
  if (!s_any) {
    return 0;
  }
  const Role role = role_of(list_binding(list, static_cast<uint32_t>(index)));
  if ((role.kind != Kind::Flat && role.kind != Kind::Flash) || !ready()) {
    return 0;
  }
  Rect r;
  if (s_haveScreen) {
    // The cards were projected through the game's perspective (model_projection), which
    // --widescreen widens k times; the quad is 2D, which keeps its 4:3 shape in the middle
    // of the frame. Spread the cards' x out by k about the centre, so the quad covers them:
    // without it the flat logo drew k times narrower than the cards it takes over from.
    const float k = skies_widescreen_factor();
    r = {320.f + (s_screen.x0 - 320.f) * k, s_screen.y0, 320.f + (s_screen.x1 - 320.f) * k, s_screen.y1};
  } else {
    // No card has been drawn: fit the logo in the quad's height, centred.
    float x0 = corners[0], x1 = corners[0], y0 = corners[1], y1 = corners[1];
    for (int i = 1; i < 4; ++i) {
      x0 = std::fmin(x0, corners[i * 2]);
      x1 = std::fmax(x1, corners[i * 2]);
      y0 = std::fmin(y0, corners[i * 2 + 1]);
      y1 = std::fmax(y1, corners[i * 2 + 1]);
    }
    const float w = (y1 - y0) * s_flat.width / s_flat.height;
    r = {(x0 + x1 - w) / 2, y0, (x0 + x1 + w) / 2, y1};
  }
  if (role.kind == Kind::Flash) {
    const float margin = SKIES_INTRO_FLASH_MARGIN * (r.x1 - r.x0);
    r = {r.x0 - margin, r.y0 - margin, r.x1 + margin, r.y1 + margin};
  }
  // Keep each corner on its side of the quad's centre, whatever order they run in.
  float cx = 0.f, cy = 0.f;
  for (int i = 0; i < 4; ++i) {
    cx += corners[i * 2] / 4;
    cy += corners[i * 2 + 1] / 4;
  }
  for (int i = 0; i < 4; ++i) {
    corners[i * 2] = corners[i * 2] < cx ? r.x0 : r.x1;
    corners[i * 2 + 1] = corners[i * 2 + 1] < cy ? r.y0 : r.y1;
  }
  s_quadTexture = role.kind == Kind::Flat ? &s_flat : &s_flash;
  return 1;
}

/* sprite_draw_polygon, before it draws an effect quad: effect_draw_polygon_2d binds the quad's texture again
 * after skies_intro_logo_quad, so the Eternal art is loaded here, over it. */
extern "C" void skies_intro_logo_rebind(void) {
  if (s_quadTexture != nullptr) {
    GXLoadTexObj(&s_quadTexture->obj, GX_TEXMAP0);
  }
}

/* Whether skies_intro_logo_rebind has art to load over the quad's texture. */
extern "C" int skies_intro_logo_own_quad(void) { return s_quadTexture != nullptr; }

/*
 * Game: none (host; asked by sprite_draw_polygon before it draws an effect quad).
 * In: nothing (the quad skies_intro_logo_quad last chose art for).
 * Out: 1 when the quad being drawn is the intro's flat logo, 0 otherwise.
 * Side effects: none.
 * Why: --fps pairs a draw with the previous tick's by its shape (format, primitive, vertex
 *   count) and blends the pair in the pictures between ticks. The flat logo and its flash
 *   were both 4-vertex strips with the same texture coordinates and centre, so the flat
 *   logo, appearing at 1103, paired with the flash quad of 1102 and was drawn half way to
 *   its size: its dark outline showed past the flash's soft edge for one picture.
 *   sprite_draw_polygon draws the flat logo as a 5-vertex strip (the last corner again, an
 *   empty triangle), a shape no other quad has, so it pairs only with itself.
 * Confirmed: --fps 60 pictures of ticks 1015-1112 before and after (docs/title-logo.md,
 *   2026-12-07): the in-between pictures at the flash lost the outline; the tick pictures
 *   are unchanged.
 */
extern "C" int skies_intro_logo_flat_quad(void) { return s_quadTexture != nullptr && s_quadTexture == &s_flat; }

/* effect_quad_draw_fullscreen, after it drew the quad. */
extern "C" void skies_intro_logo_quad_end(void) { s_quadTexture = nullptr; }
