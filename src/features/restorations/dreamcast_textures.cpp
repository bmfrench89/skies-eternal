/*
 * The Dreamcast texture import (dreamcast_textures.h).
 *
 * Both games keep a model's textures in the archive at the end of its file, under the same
 * names, in files of the same names (src/formats/texture_data.c describes the GameCube's;
 * tools/dcaudio/textures.c the Dreamcast's). The steps:
 *
 * 1. Every model file of the GameCube disc is read and each texture's pack name worked out
 *    (aurora's, which is Dolphin's: size, XXH64 of the base level, of the palette entries it
 *    uses, format), with a small picture of it to compare.
 * 2. dcaudio --textures copies from the Dreamcast discs the pictures with those names that
 *    are larger, or of any size for an original, a face or a cloud.
 * 3. Each GameCube texture is paired with the Dreamcast's: the one of the same name in the
 *    same file, else another of that name. A name is sometimes used again for another
 *    picture, so a full-size one must look like the GameCube's when both are shrunk. An
 *    original is meant to differ: it comes from the same file, or, for a file only Legends
 *    has, through a GameCube picture that looks the same and has one. A face or a cloud is
 *    the same size on both, and must look alike too.
 * 4. The pairs are written as PNG files.
 */

#include "dreamcast_textures.h"

#include "pose_files.h"

#include "../../formats/texture_images.h"

extern "C" {
#include "../language/disc_source.h"
#include "platform.h"
}

#include <png.h>
#include <xxhash.h>

#include <algorithm>
#include <array>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <mutex>
#include <thread>
#include <unordered_map>

#define MODULE "skies::restorations"

namespace fs = std::filesystem;

namespace skies::restorations {

namespace {

using images::Image;

/* The pictures Legends repainted, found by comparing every texture both discs have (the US
 * GameCube disc and the Japanese Dreamcast discs, 2026-12-15) and looking at the pairs. Left
 * out: text, and the characters whose pictures were laid out again for a new model (Vyse,
 * Aika, Drachma, the crew's hands), which would not fit the GameCube's. */
constexpr const char *const originals[] = {
    /* Vigoro's bare chest, under an undershirt since: the field's and the battles'. */
    "tc901408", "tc901409", "tg013008", "tg013009",
    /* The dancer Belleza plays in Nasrad, without the strap Legends added. */
    "tc040601",
    /* Faces flushed with drink. */
    "tc020610", "tc063010", "tc070710", "tc070711", "tc070712", "tc070713", "tkcr1200",
    /* The men with a cigar in the corner of the mouth. */
    "tc071310", "tc071311",
    /* The weapons merchant's mouth, open round his cigar; Legends clenched his teeth. */
    "tc011310",
    /* Wine and spirits, which Legends turned to blue and green: the glasses and bottles, and
     * the crew's. */
    "cr1001", "cr1002", "tg027012", "tg027013", "tc904301", "tc904303", "tc002003", "tc010302", "tc020601",
    "tc020604", "tc070604", "tc903404",
    /* The coffin of the battle's status window, with its cross. */
    "icon301",
};

/* The opening's sky. A new game starts at night with Fina's little ship flying over the
 * clouds as the Valuan ship hunts it (field/a201a.mld), and the skies of other scenes
 * (a002aa09.mld, a002ayuu.mld, a002ahiru.mld, the title's a299a00.mld, Valua's a034a.mld)
 * are pictures of the same kind: C4 or C8 on the GameCube with 6 to 8 steps of transparency
 * where the Dreamcast's have 14 to 16, so soft edges and thin cloud show as blotches; the
 * colours are the same. Found by comparing every paletted texture of those files with the
 * Dreamcast's of the same name and size, keeping those whose Dreamcast copy is smoother, and
 * checked by giving each a solid colour in a run of the opening (2026-12-20,
 * docs/restorations.md). Left out: Fina's hair (hi002006, tm002006), which has the same
 * fault but is no sky. */
constexpr const char *const clouds[] = {
    /* The opening's night sky: the wisps over Fina's ship, and the haze at the cloud sea's
     * horizon below it. */
    "bg_cldt6", "hor_004",
    /* The big white clouds under Fina's ship, linePut quads in a201a: pure white with the
     * shape in a dithered alpha, which the GameCube's C4 with an RGB5A3 palette gives 8 steps
     * where the Dreamcast's ARGB4444 has 16 (compared in Flycast, 2026-12-20). */
    "ei000801", "ei000802",
    /* Scattered cloud and the haze over it, by day and in the evening. ob020009 is the same
     * picture as bgcl0101 and bgcl1100, and is the title's (a299a00.mld). */
    "bgcl0101", "bgcl0102", "ob020009", "ob020111", "bgcl1100", "bgcl1200",
    /* The sunset glow over the clouds, which has 259 colours on the Dreamcast and 16 here. */
    "ob020113",
};

/* Two faces the face rule (is_face) names that are not faces: an eye-like orb and a
 * pattern. */
constexpr const char *const not_faces[] = {"tc901910", "tc901917"};

/* The files of Gilder's smoking victory pose (smoking_pose.c), kept whole. */
constexpr const char *const pose_files[] = {"beff/pcwin.mlk", "bchara/ma005.std", "bchara/ma0050.std"};

constexpr uint32_t kSmall = 16;     /* the side of the pictures compared */
constexpr int kChanged = 24;        /* the least difference in a changed one's most changed cell, of 255 */
constexpr double kAlike = 10.0;     /* the mean difference two versions of one picture stay under, of 255 */

bool is_original(const std::string &name) {
  return std::find(std::begin(originals), std::end(originals), name) != std::end(originals);
}

bool is_cloud(const std::string &name) {
  return std::find(std::begin(clouds), std::end(clouds), name) != std::end(clouds);
}

/* Whether a name is a face's in the field (tcNNNNnn, nn from 10: the face is nn 10 and its
 * expressions follow; below 10 are the body, hair and clothes) or a battle crew member's
 * (tkcrNNNN). Checked by eye against the 64x64 ones both discs share (2026-12-20). */
bool is_face(const std::string &name) {
  const auto digits = [&](size_t from, size_t count) {
    return std::all_of(name.begin() + (long)from, name.begin() + (long)(from + count),
                       [](char c) { return c >= '0' && c <= '9'; });
  };
  if (name.size() != 8 || std::find(std::begin(not_faces), std::end(not_faces), name) != std::end(not_faces)) {
    return false;
  }
  if (name.compare(0, 4, "tkcr") == 0) {
    return digits(4, 4);
  }
  return name.compare(0, 2, "tc") == 0 && digits(2, 6) && name[6] != '0';
}

std::string lower(std::string text) {
  std::transform(text.begin(), text.end(), text.begin(),
                 [](unsigned char c) { return (char)(c >= 'A' && c <= 'Z' ? c + 32 : c); });
  return text;
}

bool ends_with(const std::string &text, const char *end) {
  const size_t n = std::strlen(end);
  return text.size() >= n && text.compare(text.size() - n, n, end) == 0;
}

uint32_t be32(const uint8_t *p) { return (uint32_t)p[0] << 24 | p[1] << 16 | p[2] << 8 | p[3]; }
uint32_t le32(const uint8_t *p) { return p[0] | p[1] << 8 | p[2] << 16 | (uint32_t)p[3] << 24; }
uint16_t be16(const uint8_t *p) { return (uint16_t)(p[0] << 8 | p[1]); }
uint16_t le16(const uint8_t *p) { return (uint16_t)(p[0] | p[1] << 8); }

/* The file and its folder, "field/a222af20.mld", as dcaudio names them. */
std::string short_path(const std::string &path) {
  size_t slash = path.rfind('/');
  if (slash != std::string::npos && slash != 0) {
    slash = path.rfind('/', slash - 1);
  }
  return lower(slash == std::string::npos ? path : path.substr(slash + 1));
}

fs::path to_path(const std::string &path) { return fs::path(std::u8string(path.begin(), path.end())); }

std::string from_path(const fs::path &path) {
  const std::u8string text = path.u8string();
  return std::string(text.begin(), text.end());
}

/* Runs work(0) to work(count - 1) on every core. */
void in_parallel(size_t count, const std::function<void(size_t)> &work) {
  std::atomic<size_t> next{0};
  std::vector<std::thread> threads;
  const size_t wanted = std::clamp<size_t>(std::thread::hardware_concurrency(), 1, 12);
  for (size_t i = 0; i < std::min(wanted, count); i++) {
    threads.emplace_back([&] {
      for (size_t k = next++; k < count; k = next++) {
        work(k);
      }
    });
  }
  for (std::thread &thread : threads) {
    thread.join();
  }
}

/* ---- The GameCube's textures ------------------------------------------------------------- */

/* AKLZ, unpacked (src/engine/resource/aklz.c has the format); a file without the tag as it is. */
std::vector<uint8_t> unpacked(std::vector<uint8_t> data) {
  if (data.size() < 16 || std::memcmp(data.data(), "AKLZ", 4) != 0) {
    return data;
  }
  const size_t size = be32(&data[12]);
  if (size > (64u << 20)) {
    return {};
  }
  std::vector<uint8_t> out;
  out.reserve(size);
  std::array<uint8_t, 4096> window{};
  size_t at = 16, write = 0xFEE;
  const auto put = [&](uint8_t byte) {
    out.push_back(byte);
    window[write] = byte;
    write = (write + 1) & 0xFFF;
  };
  while (out.size() < size && at < data.size()) {
    const uint32_t flags = data[at++];
    for (int bit = 0; bit < 8 && out.size() < size && at < data.size(); bit++) {
      if (flags >> bit & 1) {
        put(data[at++]);
      } else if (at + 2 <= data.size()) {
        const size_t from = data[at] | (data[at + 1] & 0xF0u) << 4;
        const size_t length = (data[at + 1] & 0xFu) + 3;
        at += 2;
        for (size_t k = 0; k < length && out.size() < size; k++) {
          put(window[(from + k) & 0xFFF]);
        }
      } else {
        at = data.size();
      }
    }
  }
  return out;
}

/* One picture on the GameCube disc, however many files hold it. */
struct Texture {
  std::string name; /* in lower case */
  std::string stem; /* its name in a pack, without the extension */
  uint32_t width = 0, height = 0;
  uint32_t format = 0; /* GX's: 8 C4, 9 C8, 14 CMPR */
  Image small;
  std::vector<std::string> places; /* "field/a222af20.mld#:tabaco" */
};

/* The palette entries a C4 or C8 picture uses, hashed as aurora does
 * (compute_referenced_tlut_hash): from the lowest to the highest. False when the palette is
 * shorter. */
bool palette_hash(uint32_t format, const uint8_t *texels, size_t size, const uint8_t *palette, size_t entries,
                  uint64_t *hash) {
  uint32_t low = 0xFFFF, high = 0;
  for (size_t i = 0; i < size; i++) {
    const uint32_t a = format == 8 ? texels[i] >> 4 : texels[i], b = format == 8 ? texels[i] & 15 : texels[i];
    low = std::min({low, a, b});
    high = std::max({high, a, b});
  }
  if (size == 0 || high >= entries) {
    return false;
  }
  *hash = XXH64(palette + 2 * low, 2 * (size_t)(high + 1 - low), 0);
  return true;
}

/* The textures of one model file, added to `out`; `place` is "folder/file#member:". */
void model_textures(const uint8_t *data, size_t size, const std::string &place, std::vector<Texture> *out) {
  if (size < 0x14) {
    return;
  }
  const size_t table = be32(data + 0x10);
  if (table == 0 || table + 4 > size) {
    return;
  }
  const size_t count = be32(data + table);
  if (count == 0 || count > 4096 || (size - table - 4) / 0x2C < count) {
    return;
  }
  size_t at = table + 4 + count * 0x2C;
  while (at < size && data[at] == 0) {
    at++;
  }
  for (size_t i = 0; i < count; i++) {
    const uint8_t *entry = data + table + 4 + i * 0x2C;
    const size_t length = be32(entry + 0x28);
    if (length > size - at) {
      return;
    }
    const uint8_t *image = data + at;
    at += length;
    /* Past the index chunk to the picture's; its length is little-endian. */
    size_t o = 0;
    while (o + 8 <= length && (std::memcmp(image + o, "GCIX", 4) == 0 || std::memcmp(image + o, "GBIX", 4) == 0) &&
           le32(image + o + 4) <= 0x100) {
      o += 8 + le32(image + o + 4);
    }
    if (o + 16 > length || std::memcmp(image + o, "GVRT", 4) != 0) {
      continue;
    }
    const uint32_t word = be32(image + o + 8), format = word & 0xFF, flags = word >> 8 & 0xFF;
    Texture texture;
    texture.format = format;
    texture.width = be16(image + o + 12);
    texture.height = be16(image + o + 14);
    const uint8_t *texels = image + o + 16, *palette = nullptr;
    size_t room = length - o - 16, entries = 0;
    if (format == 8 || format == 9) {
      entries = format == 8 ? 16 : 256;
      if (!(flags & 0x08) || room < entries * 2) {
        continue; /* its palette is elsewhere */
      }
      palette = texels;
      texels += entries * 2;
      room -= entries * 2;
    }
    const size_t base = images::gx_base_size(format, texture.width, texture.height);
    const Image decoded = images::decode_gx(format, texture.width, texture.height, texels, room, palette, entries,
                                            flags >> 4 & 3);
    if (!decoded) {
      continue;
    }
    char stem[128];
    const unsigned long long hash = XXH64(texels, base, 0);
    if (palette != nullptr) {
      uint64_t tlut = 0;
      if (!palette_hash(format, texels, base, palette, entries, &tlut)) {
        continue;
      }
      std::snprintf(stem, sizeof stem, "tex1_%ux%u_%016llx_%016llx_%u", texture.width, texture.height, hash,
                    (unsigned long long)tlut, format);
    } else {
      std::snprintf(stem, sizeof stem, "tex1_%ux%u_%016llx_%u", texture.width, texture.height, hash, format);
    }
    texture.stem = stem;
    texture.name = lower(std::string((const char *)entry, strnlen((const char *)entry, 0x20)));
    texture.small = images::reduced(decoded, kSmall, kSmall);
    texture.places.push_back(place + texture.name);
    out->push_back(std::move(texture));
  }
}

/* The textures of one disc file: a model file, or an archive of them. */
void file_textures(const std::string &path, const std::vector<uint8_t> &data, std::vector<Texture> *out) {
  if (ends_with(path, ".mld")) {
    model_textures(data.data(), data.size(), path + "#:", out);
    return;
  }
  const bool named = ends_with(path, ".mll");
  const size_t entry_size = named ? 0x20 : 0x10;
  const int count = data.size() >= 8 ? (int16_t)be16(&data[4]) : 0;
  if (count <= 0 || (data.size() - 8) / entry_size < (size_t)count) {
    return;
  }
  for (int i = 0; i < count; i++) {
    const uint8_t *entry = &data[8 + (size_t)i * entry_size];
    const size_t offset = be32(entry + (named ? 0x14 : 4)), length = be32(entry + (named ? 0x18 : 8));
    std::string member;
    if (offset > data.size() || length > data.size() - offset) {
      continue;
    }
    if (named) {
      member = lower(std::string((const char *)entry, strnlen((const char *)entry, 0x14)));
      if (!ends_with(member, ".mld")) {
        continue;
      }
    } else {
      char key[16];
      std::snprintf(key, sizeof key, "%08x", (unsigned)be32(entry));
      member = key;
    }
    model_textures(data.data() + offset, length, path + "#" + member + ":", out);
  }
}

int is_model_file(const char *path) {
  const std::string name = lower(path);
  return ends_with(name, ".mld") || ends_with(name, ".mlk") || ends_with(name, ".sml") || ends_with(name, ".mll");
}

struct DiscFileRef {
  std::string path;
  size_t size;
  const SkiesOverlaySource *ops;
  void *source;
};

void remember_file(void *context, const char *path, size_t size, const SkiesOverlaySource *ops, void *source) {
  static_cast<std::vector<DiscFileRef> *>(context)->push_back({path, size, ops, source});
}

bool read_file(const DiscFileRef &file, std::vector<uint8_t> *data) {
  void *handle = file.ops->open(file.source);
  if (handle == nullptr) {
    return false;
  }
  data->resize(file.size);
  const bool ok = file.ops->read(handle, data->data(), file.size) == (int64_t)file.size;
  file.ops->close(handle);
  return ok;
}

class Import {
public:
  explicit Import(const TextureImport &import) : import_(import) {}
  TextureImportResult run();

private:
  enum Group { kOriginal, kFullSize, kFace, kCloud, kGroups };
  struct Job {
    const Texture *texture;
    uint32_t picture;
    Group group;
  };

  bool cancelled() const { return import_.cancelled != nullptr && import_.cancelled->load(); }
  void progress(float part, const char *doing) const {
    if (import_.progress) {
      import_.progress(part, doing);
    }
  }
  bool read_gamecube();
  bool read_dreamcast(const fs::path &folder);
  bool parse_pictures();
  const Image &small_picture(uint32_t index);
  void pair();
  bool write(const fs::path &folder);

  const TextureImport &import_;
  TextureImportResult result_;
  std::vector<Texture> textures_;
  std::vector<uint8_t> file_; /* what dcaudio wrote */
  struct Picture {
    size_t offset, size;
    uint32_t texels;
    Image small;
  };
  struct WholeFile {
    std::string path;
    size_t offset, size;
  };
  std::vector<WholeFile> whole_; /* the pose's files */
  std::vector<Picture> pictures_;
  std::unordered_map<std::string, uint32_t> by_place_;
  std::unordered_map<std::string, std::vector<uint32_t>> by_name_;
  std::vector<Job> jobs_;
};

bool Import::read_gamecube() {
  SkiesDisc *disc = skies_disc_open(import_.gamecube.c_str());
  if (disc == nullptr) {
    result_.error = "The GameCube disc doesn't open as Skies of Arcadia Legends.";
    return false;
  }
  std::vector<DiscFileRef> files;
  skies_disc_files(disc, is_model_file, remember_file, &files);
  std::mutex lock;
  std::unordered_map<std::string, size_t> known; /* name and stem -> its place in textures_ */
  std::atomic<size_t> done{0};
  std::atomic<int> unread{0};
  in_parallel(files.size(), [&](size_t i) {
    if (cancelled()) {
      return;
    }
    std::vector<uint8_t> data;
    std::vector<Texture> found;
    if (read_file(files[i], &data)) {
      file_textures(short_path(files[i].path), unpacked(std::move(data)), &found);
    } else {
      unread++;
    }
    std::lock_guard<std::mutex> guard(lock);
    for (Texture &texture : found) {
      const auto [entry, added] = known.try_emplace(texture.name + "/" + texture.stem, textures_.size());
      if (added) {
        textures_.push_back(std::move(texture));
      } else {
        textures_[entry->second].places.push_back(std::move(texture.places[0]));
      }
    }
    progress(0.4f * (float)++done / (float)files.size(), "Reading the GameCube disc");
  });
  for (const DiscFileRef &file : files) {
    std::free(file.source);
  }
  skies_disc_close(disc);
  if (unread != 0) {
    result_.error = "The GameCube disc couldn't be read (" + std::to_string(unread) + " files).";
    return false;
  }
  if (textures_.empty()) {
    result_.error = "No textures on the GameCube disc.";
    return false;
  }
  /* The threads finish in any order: the same discs give the same pack. */
  for (Texture &texture : textures_) {
    std::sort(texture.places.begin(), texture.places.end());
  }
  std::sort(textures_.begin(), textures_.end(), [](const Texture &a, const Texture &b) {
    return a.name != b.name ? a.name < b.name : a.stem < b.stem;
  });
  return true;
}

bool Import::read_dreamcast(const fs::path &folder) {
  const fs::path names = folder / "names.txt", copied = folder / "textures.bin";
  {
    /* Each name with its smallest size here: dcaudio leaves out what is no larger. An
     * original, a face or a cloud is copied at any size (0). */
    std::ofstream out(names, std::ios::binary);
    for (size_t i = 0; i < textures_.size();) {
      const std::string &name = textures_[i].name;
      uint32_t texels = is_original(name) || is_face(name) || is_cloud(name) ? 0 : ~0u;
      for (; i < textures_.size() && textures_[i].name == name; i++) {
        texels = std::min(texels, textures_[i].width * textures_[i].height);
      }
      if (!name.empty() && name.find_first_of(" \t\r\n") == std::string::npos) {
        out << name << ' ' << texels << '\n';
      }
    }
    for (const char *file : pose_files) {
      out << "file " << file << '\n';
    }
    if (!out.flush()) {
      result_.error = "Couldn't write to " + from_path(folder) + ".";
      return false;
    }
  }
  std::vector<std::string> args = {"--textures", from_path(names), "--out", from_path(copied)};
  for (const std::string &disc : import_.dreamcast) {
    args.push_back("--disc");
    args.push_back(disc);
  }
  std::string error, said, last;
  const int status = import_.dcaudio(
      args,
      [&](const std::string &line) {
        int done = 0, total = 0;
        if (std::sscanf(line.c_str(), "done %d/%d", &done, &total) == 2 && total > 0) {
          progress(0.4f + 0.4f * (float)done / (float)total, "Reading the Dreamcast discs");
        } else if (line.compare(0, 6, "error ") == 0 && said.empty()) {
          said = line.substr(6);
        }
        if (!line.empty()) {
          last = line;
        }
      },
      &error);
  if (cancelled()) {
    return false;
  }
  if (status != 0) {
    result_.error = !error.empty() ? error : !said.empty() ? said : "The importer stopped (" + last + ").";
    return false;
  }
  std::ifstream in(copied, std::ios::binary);
  file_.assign(std::istreambuf_iterator<char>(in), {});
  return parse_pictures();
}

/* dcaudio's file (tools/dcaudio/textures.c). */
bool Import::parse_pictures() {
  size_t at = 6;
  bool ended = false;
  if (file_.size() >= at && std::memcmp(file_.data(), "DCTX1\n", 6) == 0) {
    while (at < file_.size() && !ended) {
      const uint8_t *p = &file_[at];
      const size_t room = file_.size() - at;
      if (p[0] == 'P' && room >= 5 && le32(p + 1) <= room - 5) {
        const size_t size = le32(p + 1);
        pictures_.push_back({at + 5, size, size >= 16 ? (uint32_t)le16(p + 17) * le16(p + 19) : 0, {}});
        at += 5 + size;
      } else if (p[0] == 'U' && room >= 7 && le16(p + 5) <= room - 7 && le32(p + 1) < pictures_.size()) {
        const uint32_t index = le32(p + 1);
        const std::string place((const char *)p + 7, le16(p + 5));
        by_place_.emplace(place, index);
        std::vector<uint32_t> &named = by_name_[place.substr(place.rfind(':') + 1)];
        if (std::find(named.begin(), named.end(), index) == named.end()) {
          named.push_back(index);
        }
        at += 7 + place.size();
      } else if (p[0] == 'F' && room >= 7 && le16(p + 1) <= room - 7 &&
                 le32(p + 3 + le16(p + 1)) <= room - 7 - le16(p + 1)) {
        const size_t name = le16(p + 1), size = le32(p + 3 + name);
        whole_.push_back({std::string((const char *)p + 3, name), at + 7 + name, size});
        at += 7 + name + size;
      } else {
        ended = p[0] == 'E';
        break;
      }
    }
  }
  if (!ended) {
    result_.error = "What the importer copied from the Dreamcast discs is cut short.";
    return false;
  }
  if (pictures_.empty()) {
    result_.error = "No Skies of Arcadia textures on these Dreamcast discs.";
    return false;
  }
  return true;
}

const Image &Import::small_picture(uint32_t index) {
  Picture &picture = pictures_[index];
  if (!picture.small) {
    picture.small = images::reduced(images::decode_pvr(&file_[picture.offset], picture.size), kSmall, kSmall);
  }
  return picture.small;
}

/* Whether two small pictures are versions of one: their colours and their alpha. */
bool alike(const Image &a, const Image &b) {
  if (!a || !b || a.rgba.size() != b.rgba.size()) {
    return false;
  }
  double colour = 0, alpha = 0;
  for (size_t i = 0; i < a.rgba.size(); i++) {
    (i % 4 == 3 ? alpha : colour) += std::abs((int)a.rgba[i] - (int)b.rgba[i]);
  }
  const double texels = (double)a.rgba.size() / 4;
  return colour / (texels * 3) < kAlike && alpha / texels < kAlike;
}

/* Whether some part of a picture is another in the other version: one cell of the small
 * pictures (premultiplied, so what shows) whose colour or alpha differs by kChanged. */
bool changed(const Image &a, const Image &b) {
  if (!a || !b || a.rgba.size() != b.rgba.size()) {
    return true;
  }
  for (size_t i = 0; i < a.rgba.size(); i += 4) {
    const uint8_t *p = &a.rgba[i], *q = &b.rgba[i];
    int colour = 0;
    for (int c = 0; c < 3; c++) {
      colour += std::abs(p[c] - q[c]);
    }
    if (colour > kChanged * 3 || std::abs(p[3] - q[3]) > kChanged) {
      return true;
    }
  }
  return false;
}

void Import::pair() {
  const auto placed = [&](const Texture &texture) -> const uint32_t * {
    for (const std::string &place : texture.places) {
      const auto it = by_place_.find(place);
      if (it != by_place_.end()) {
        return &it->second;
      }
    }
    return nullptr;
  };
  for (size_t i = 0; i < textures_.size(); i++) {
    const Texture &texture = textures_[i];
    const uint32_t *same = placed(texture);
    if (is_original(texture.name)) {
      /* The textures of a name are side by side. */
      for (size_t k = i; same == nullptr && k-- > 0 && textures_[k].name == texture.name;) {
        same = alike(textures_[k].small, texture.small) ? placed(textures_[k]) : nullptr;
      }
      for (size_t k = i + 1; same == nullptr && k < textures_.size() && textures_[k].name == texture.name; k++) {
        same = alike(textures_[k].small, texture.small) ? placed(textures_[k]) : nullptr;
      }
      /* Legends left some files' copies as they were: a texture pack's are better there. */
      if (same != nullptr && changed(small_picture(*same), texture.small)) {
        jobs_.push_back({&texture, *same, kOriginal});
      }
      continue;
    }
    std::vector<uint32_t> candidates;
    if (same != nullptr) {
      candidates.push_back(*same);
    }
    if (const auto it = by_name_.find(texture.name); it != by_name_.end()) {
      candidates.insert(candidates.end(), it->second.begin(), it->second.end());
    }
    const uint32_t texels = texture.width * texture.height;
    /* A face the GameCube block-compressed at the Dreamcast's 64x64 (the ones it drew again
     * at 128 are sharper as they are), or a cloud it gave a shorter palette. */
    const bool face = is_face(texture.name) && texture.format == 14 && texture.width == 64 && texture.height == 64;
    const bool cloud = is_cloud(texture.name) && (texture.format == 8 || texture.format == 9);
    for (const uint32_t index : candidates) {
      if (pictures_[index].texels > texels && alike(small_picture(index), texture.small)) {
        jobs_.push_back({&texture, index, kFullSize});
        break;
      }
      if ((face || cloud) && pictures_[index].texels == texels && alike(small_picture(index), texture.small)) {
        jobs_.push_back({&texture, index, face ? kFace : kCloud});
        break;
      }
    }
  }
}

bool write_png(const fs::path &path, const Image &image) {
  png_image png;
  std::memset(&png, 0, sizeof png);
  png.version = PNG_IMAGE_VERSION;
  png.width = image.width;
  png.height = image.height;
  png.format = PNG_FORMAT_RGBA;
  png.flags = PNG_IMAGE_FLAG_FAST;
  png_alloc_size_t size = PNG_IMAGE_PNG_SIZE_MAX(png);
  std::vector<uint8_t> out(size);
  if (!png_image_write_to_memory(&png, out.data(), &size, 0, image.rgba.data(), 0, nullptr)) {
    return false;
  }
  std::ofstream file(path, std::ios::binary);
  file.write((const char *)out.data(), (std::streamsize)size);
  return (bool)file.flush();
}

/* The folders, by group (dreamcast_textures.h). */
constexpr const char *const kFolders[] = {"originals", "full-size", "faces", "clouds"};

bool Import::write(const fs::path &folder) {
  std::error_code error;
  for (const char *name : kFolders) {
    fs::create_directories(folder / name, error);
  }
  /* One file a texture: two names may share one, and an original comes first. */
  std::unordered_map<std::string, bool> taken;
  std::vector<Job> jobs;
  for (int group = 0; group < kGroups; group++) {
    for (const Job &job : jobs_) {
      if (job.group == group && taken.emplace(job.texture->stem, true).second) {
        jobs.push_back(job);
      }
    }
  }
  std::atomic<size_t> done{0};
  std::atomic<int> failed{0};
  std::array<std::atomic<int>, kGroups> written{};
  std::mutex lock;
  in_parallel(jobs.size(), [&](size_t i) {
    if (cancelled() || failed != 0) {
      return;
    }
    const Job &job = jobs[i];
    const Picture &picture = pictures_[job.picture];
    const Image image = images::decode_pvr(&file_[picture.offset], picture.size);
    if (image) {
      const fs::path path = folder / kFolders[job.group] / (job.texture->stem + ".png");
      if (write_png(path, image)) {
        written[job.group]++;
      } else {
        failed++;
      }
    }
    std::lock_guard<std::mutex> guard(lock);
    progress(0.8f + 0.2f * (float)++done / (float)jobs.size(), "Writing the textures");
  });
  /* The pose's files, as they are on the disc: all of them, or none. */
  bool smokes = false; /* only the Japanese discs' */
  for (const WholeFile &file : whole_) {
    smokes = smokes || (file.path == "bchara/ma0050.std" && skies_pose_smokes({&file_[file.offset], file.size}));
  }
  if (smokes && whole_.size() == std::size(pose_files) && failed == 0) {
    fs::create_directories(folder / "pose", error);
    for (const WholeFile &file : whole_) {
      std::ofstream out(folder / "pose" / file.path.substr(file.path.rfind('/') + 1), std::ios::binary);
      out.write((const char *)&file_[file.offset], (std::streamsize)file.size);
      failed += out.flush() ? 0 : 1;
    }
    result_.pose = failed == 0;
  }
  /* What each file is, for whoever wants to know. */
  std::ofstream list(folder / "contents.txt", std::ios::binary);
  for (const Job &job : jobs) {
    list << kFolders[job.group] << '/' << job.texture->stem << ".png " << job.texture->name << ' '
         << job.texture->places[0] << '\n';
  }
  result_.originals = written[kOriginal];
  result_.full_size = written[kFullSize];
  result_.faces = written[kFace];
  result_.clouds = written[kCloud];
  if (failed != 0) {
    result_.error = "Couldn't write the textures to " + from_path(folder) + ": is the disk full?";
    return false;
  }
  return true;
}

TextureImportResult Import::run() {
  const fs::path folder = to_path(import_.folder), work = folder / "importing";
  std::error_code error;
  fs::create_directories(work, error);
  if (error) {
    result_.error = "Couldn't make the folder " + from_path(work) + ": " + error.message();
    return result_;
  }
  if (read_gamecube() && !cancelled() && read_dreamcast(work) && !cancelled()) {
    pair();
    skies_log(SKIES_LOG_INFO, MODULE, "%zu GameCube textures, %zu Dreamcast pictures, %zu pairs", textures_.size(),
              pictures_.size(), jobs_.size());
    write(folder);
  }
  fs::remove_all(work, error);
  if (cancelled() && result_.error.empty()) {
    result_.error = "Import cancelled.";
  }
  return result_;
}

} // namespace

TextureImportResult import_textures(const TextureImport &import) { return Import(import).run(); }

} // namespace skies::restorations
