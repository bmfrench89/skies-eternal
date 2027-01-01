/*
 * The dialogue log (--dialogue-log, docs/dialogue-log.md): a scrollable history of the
 * lines the dialog box has shown, with who said them, opened over the game with Back
 * (Select, View) on a controller or Backspace on the keyboard. Off by default.
 *
 * The dialog box hands over each message as it takes it from the field's queue
 * (message_window_take_posted, src/engine/text/message_window.c): it walks the nodes the
 * game has just parsed the message into and passes on the speaker nodes (\h, the name in
 * Shift-JIS brackets) and the text runs, a page break as a new line. A message is taken
 * only once the one before has closed, so the log gets each line as it begins to show.
 * Choices (a box that asks the player to pick) come the same way and are shown as such.
 * The log keeps its own copies in host memory and reads nothing else of the game's, so it
 * changes no game state and draws nothing from the random chain.
 *
 * While the log is open the game sees controller 1 released, as with the cheats menu: a
 * scene that waits for the button waits, one that runs on a timer runs on, and its lines
 * join the log as they come. Up and Down (the D-pad or the stick) scroll, L and R turn a
 * page, the mouse wheel scrolls too, and B or Back closes it; the game gets the controller
 * back once everything is let go. PADRead asks before it writes --record-pad's line, so a
 * recording holds the controller as the game saw it and replays the same without the log.
 *
 * Back is the button the GameCube's layout leaves spare on an Xbox, PlayStation or Steam
 * Deck pad (aurora's defaults); a controller that maps it to a GameCube button (a
 * Switch Online GameCube pad gives it Z) leaves it to the game, as fast_forward.cpp does
 * with L1. Backspace likewise, unless the player's own keyboard layout uses it.
 *
 * The log belongs to the save. A save made with the option on carries a tag in bytes of the
 * image retail never reads or writes (+0x2360: "DLG1" and a 64-bit id, after
 * --load-where-saved's block), and the log as it stood is written to
 * <user folder>/Dialogue log/<id>.txt. Loading a save brings back its log, or an empty one
 * for a save without a tag (from before the option, or from Dolphin); a New Game empties it.
 * Each save gets a new id, so a save loaded and saved elsewhere leaves the first one's log
 * alone; past kFileMax files the oldest go.
 *
 * With Japanese (decision 0048) the lines are Shift-JIS through and through: each two-byte
 * code goes to Unicode through code page 932 (skies_shift_jis_unicode), and the log draws them
 * in a font of its own, the launcher's Fredoka with M PLUS Rounded 1c merged in for the
 * Japanese (assets/launcher/README.md), made before the first frame because the atlas cannot
 * change during one. Chinese, from the fan translation of that disc, keeps the kana and marks
 * and has characters of its own from 0x8890 on, which only its font tells apart: each is a
 * private-use character here (skies_language_unicode), drawn with the disc's own glyph. So a
 * log kept with Chinese reads in Chinese alone. With English the full-width letters and marks read as ASCII, which the
 * launcher's fonts have.
 *
 * SKIES_DIALOGUE_LOG=<from>-<to>[,...] (for tests): the log is open over those presented
 * frames, as if Back were pressed at <from> and again at <to>.
 */

#include <aurora/aurora.h>
#include <aurora/imgui.h>
#include <imgui_internal.h> /* ImFontBuilderIO */
#include <dolphin/pad.h>

#include <SDL3/SDL_filesystem.h>
#include <SDL3/SDL_gamepad.h>
#include <SDL3/SDL_iostream.h>
#include <SDL3/SDL_keyboard.h>
#include <SDL3/SDL_timer.h>
#include <SDL3/SDL_video.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <deque>
#include <random>
#include <set>
#include <string>
#include <utility>
#include <vector>

extern "C" {
#include "platform.h"
#include "auto_advance.h"

#include "../controls/controls.h"
#include "../language/language.h"
#include "../language/text_page.h"
#include "../options/options.h"
#include "../savestate/save_state.h"
extern const unsigned char skies_launcher_fredoka_medium_ttf[];
extern const unsigned long skies_launcher_fredoka_medium_ttf_size;
extern const unsigned char skies_launcher_japanese_ttf[];
extern const unsigned long skies_launcher_japanese_ttf_size;
extern const unsigned char skies_launcher_letters_ttf[];
extern const unsigned long skies_launcher_letters_ttf_size;
}

/* The launcher's typefaces, when it loaded them (src/launcher). */
ImFont *skies_launcher_overlay_font(bool heading);

#define MODULE "skies::dialoguelog"

namespace {

struct Entry {
  std::string speaker; /* as shown, without the brackets; empty for narration */
  std::string text;    /* UTF-8, the box's own line breaks kept */
  bool choice;         /* a box that asks the player to pick a line */
};

constexpr size_t kEntryMax = 400;
constexpr size_t kFileMax = 400;          /* saved logs kept in the folder */
constexpr unsigned int kImageTag = 0x2360; /* in the save image: "DLG1", then the id */
constexpr char kTag[4] = {'D', 'L', 'G', '1'};
constexpr const char *kHeader = "Skies Eternal dialogue log 1";
constexpr int8_t kStickStep = 48; /* the stick past this counts as a D-pad press */

bool enabled;
std::deque<Entry> entries;
Entry building;
bool building_any;
std::set<unsigned int> unmapped; /* Shift-JIS codes met that the log cannot show, logged once */
ImFont *language_font; /* the log's font with Japanese, Chinese or a language mod (skies_dialogue_log_prepare) */
std::vector<ImWchar> language_ranges; /* its characters past Latin-1: the atlas keeps the pointer */

bool open;
bool draining;      /* closed, but buttons are still held */
bool toggle_was_down;
uint16_t previous;  /* last frame's buttons, the stick as the D-pad */
unsigned int last_frame = ~0u;
int held_direction; /* -1 up, 1 down: scrolled smoothly while held */
int pages;          /* L and R presses since the last draw */
int to_bottom;      /* draws left that scroll to the newest line: two, since the first
                       draw of the list does not know its height yet */

/* ------------------------------------------------------------------------- */
/* The text */

/* What a Shift-JIS character shows as with English, for the punctuation and full-width
 * letters an English line can carry. The launcher's fonts have ASCII and Latin-1 only. */
const char *shift_jis(unsigned int code) {
  static char single[2];
  if (code >= 0x824F && code <= 0x8258) { /* full-width digits */
    single[0] = (char)('0' + (code - 0x824F));
    return single;
  }
  if (code >= 0x8260 && code <= 0x8279) { /* full-width capitals */
    single[0] = (char)('A' + (code - 0x8260));
    return single;
  }
  if (code >= 0x8281 && code <= 0x829A) { /* full-width small letters */
    single[0] = (char)('a' + (code - 0x8281));
    return single;
  }
  switch (code) {
  case 0x8140: return " ";
  case 0x8141: case 0x8143: return ",";
  case 0x8142: case 0x8144: return ".";
  case 0x8145: return "\xC2\xB7"; /* middle dot */
  case 0x8146: return ":";
  case 0x8147: return ";";
  case 0x8148: return "?";
  case 0x8149: return "!";
  case 0x814F: return "^";
  case 0x8151: return "_";
  case 0x815B: case 0x815D: case 0x817C: return "-";
  case 0x815C: return "--";
  case 0x815E: return "/";
  case 0x815F: return "\\";
  case 0x8160: case 0x8150: return "~";
  case 0x8162: return "|";
  case 0x8163: return "...";
  case 0x8164: return "..";
  case 0x8165: case 0x8166: return "'";
  case 0x8167: case 0x8168: return "\"";
  case 0x8169: return "(";
  case 0x816A: return ")";
  case 0x816B: case 0x816D: case 0x8175: case 0x8177: case 0x8179: return "[";
  case 0x816C: case 0x816E: case 0x8176: case 0x8178: case 0x817A: return "]";
  case 0x816F: return "{";
  case 0x8170: return "}";
  case 0x8171: case 0x8183: return "<";
  case 0x8172: case 0x8184: return ">";
  case 0x8173: return "\xC2\xAB"; /* the name brackets, should one turn up in a line */
  case 0x8174: return "\xC2\xBB";
  case 0x817B: return "+";
  case 0x817D: return "\xC2\xB1";
  case 0x817E: return "\xC3\x97";
  case 0x8180: return "\xC3\xB7";
  case 0x8181: return "=";
  case 0x818B: return "\xC2\xB0";
  case 0x818F: return "\\";
  case 0x8190: return "$";
  case 0x8193: return "%";
  case 0x8194: return "#";
  case 0x8195: return "&";
  case 0x8196: case 0x8199: case 0x819A: case 0x81A6: return "*";
  case 0x8197: return "@";
  case 0x8198: return "\xC2\xA7";
  case 0x819B: case 0x819C: case 0x819D: return "o";
  case 0x81A8: return "->";
  case 0x81A9: return "<-";
  case 0x81AA: return "^";
  case 0x81AB: return "v";
  case 0x81F4: return "~"; /* a note of music */
  default: return nullptr;
  }
}

/* What a European byte from 0x80 to 0x9F shows as (Windows-1252, in the ASCII the overlay's
 * fonts have); "" where it has none. From 0xA0 a byte is the Latin-1 character of the same
 * number. */
const char *const windows_1252[32] = {
    "E", "", ",", "f", ",,", "...", "+", "+", "^", "%", "S", "<", "OE", "", "Z", "",
    "", "'", "'", "\"", "\"", "\xC2\xB7", "-", "--", "~", "TM", "s", ">", "oe", "", "z", "Y"};

void append_utf8(std::string &out, unsigned int code) {
  if (code < 0x80) {
    out += (char)code;
  } else if (code < 0x800) {
    out += (char)(0xC0 | code >> 6);
    out += (char)(0x80 | (code & 0x3F));
  } else {
    out += (char)(0xE0 | code >> 12);
    out += (char)(0x80 | ((code >> 6) & 0x3F));
    out += (char)(0x80 | (code & 0x3F));
  }
}

/* Appends European text (Windows-1252, one byte a character; decision 0046), or a language
 * mod's (one byte a character in its own page; decision 0058), to `out` as UTF-8. A name's brackets (\xAB and \xBB) are dropped. */
void append_single_byte(std::string &out, const unsigned char *p, bool name) {
  const bool mod = skies_language_is_mod() != 0;
  for (; *p != 0; p++) {
    unsigned int code = *p;
    if (code == '\n') {
      out += '\n';
    } else if (code == 0x7F) {
      out += ' ';
    } else if (code >= 0x20 && code < 0x7F) {
      out += (char)code;
    } else if (mod && code >= 0x80) {
      const unsigned int unicode = skies_text_page_unicode(code);
      if (unicode != 0 && !(name && (code == 0xAB || code == 0xBB))) {
        append_utf8(out, unicode);
      }
    } else if (code >= 0xA0) {
      if (!(name && (code == 0xAB || code == 0xBB))) {
        append_utf8(out, code);
      }
    } else if (code >= 0x80) {
      out += windows_1252[code - 0x80];
    }
  }
}

/* Appends `text` (the game's bytes: ASCII, and Shift-JIS with lead bytes 0x81 to 0x98, as
 * text_read_character_code reads them) to `out` as UTF-8: with Japanese each two-byte code
 * as its Unicode character, with English as shift_jis's ASCII. A name's brackets are
 * dropped. */
void append(std::string &out, const char *text, bool name) {
  const unsigned char *p = reinterpret_cast<const unsigned char *>(text);
  if (skies_language_text_encoding() != SKIES_TEXT_SHIFT_JIS) {
    append_single_byte(out, p, name);
    return;
  }
  const bool japanese = skies_language_japanese() != 0;
  while (*p != 0) {
    unsigned int code = *p;
    if (code >= 0x81 && code <= 0x98 && p[1] != 0) {
      code = (code << 8) | p[1];
      p += 2;
    } else {
      p++;
    }
    if (code == '\n') {
      out += '\n';
    } else if (code == 0x7F) {
      out += ' '; /* the box's space inside a name */
    } else if (code >= 0x20 && code < 0x7F) {
      out += (char)code;
    } else if (code >= 0x100) {
      if (name && (code == 0x8173 || code == 0x8174)) {
        continue;
      }
      const unsigned int unicode = japanese ? skies_language_unicode(code) : 0;
      const char *shown = japanese ? nullptr : shift_jis(code);
      if (unicode != 0) {
        append_utf8(out, unicode);
      } else if (shown != nullptr) {
        out += shown;
      } else if (unmapped.insert(code).second) {
        skies_log(SKIES_LOG_INFO, MODULE, "a character the log cannot show: Shift-JIS 0x%04X", code);
      }
    }
  }
}

/* `text` without the spaces and line breaks round it, full-width spaces (U+3000, which a
 * Japanese box with no speaker gives as its name) included. */
std::string trimmed(const std::string &text) {
  static const std::string kWide = "\xE3\x80\x80";
  size_t first = 0;
  size_t last = text.size();
  for (;;) {
    if (first < last && (text[first] == ' ' || text[first] == '\n')) {
      first++;
    } else if (last - first >= 3 && text.compare(first, 3, kWide) == 0) {
      first += 3;
    } else {
      break;
    }
  }
  for (;;) {
    if (last > first && (text[last - 1] == ' ' || text[last - 1] == '\n')) {
      last--;
    } else if (last - first >= 3 && text.compare(last - 3, 3, kWide) == 0) {
      last -= 3;
    } else {
      break;
    }
  }
  return text.substr(first, last - first);
}

void finish_entry() {
  Entry entry = building;
  entry.speaker = trimmed(entry.speaker);
  entry.text = trimmed(entry.text);
  building.text.clear();
  building_any = false;
  if (entry.text.empty()) {
    return;
  }
  /* The same line again (a door tried four times) is kept once. */
  if (!entries.empty() && entries.back().speaker == entry.speaker && entries.back().text == entry.text &&
      entries.back().choice == entry.choice) {
    return;
  }
  skies_log(SKIES_LOG_DEBUG, MODULE, "frame %u: %s%s%s", skies_vi_frames(), entry.speaker.c_str(),
            entry.speaker.empty() ? "" : ": ", entry.text.c_str());
  entries.push_back(std::move(entry));
  while (entries.size() > kEntryMax) {
    entries.pop_front();
  }
}

/* ------------------------------------------------------------------------- */
/* Saved with the save */

std::string folder() {
  const char *user = skies_user_folder();
  return user != nullptr ? std::string(user) + "Dialogue log" : std::string();
}

std::string file_for(uint64_t id) {
  char name[32];
  snprintf(name, sizeof(name), "/%016llx.txt", (unsigned long long)id);
  return folder() + name;
}

void escape(std::string &out, const std::string &text) {
  for (char c : text) {
    if (c == '\\') {
      out += "\\\\";
    } else if (c == '\n') {
      out += "\\n";
    } else if (c == '\t') {
      out += "\\t";
    } else {
      out += c;
    }
  }
}

std::string unescape(const std::string &text) {
  std::string out;
  for (size_t i = 0; i < text.size(); ++i) {
    if (text[i] == '\\' && i + 1 < text.size()) {
      const char c = text[++i];
      out += c == 'n' ? '\n' : c == 't' ? '\t' : c;
    } else {
      out += text[i];
    }
  }
  return out;
}

/* Keeps the newest kFileMax logs in the folder. */
void prune() {
  struct Found {
    std::string path;
    SDL_Time modified;
  };
  std::vector<Found> found;
  const std::string dir = folder();
  SDL_EnumerateDirectory(
      dir.c_str(),
      [](void *user, const char *dirname, const char *fname) -> SDL_EnumerationResult {
        auto *list = static_cast<std::vector<Found> *>(user);
        std::string path = dirname;
        if (!path.empty() && path.back() != '/' && path.back() != '\\') {
          path += '/';
        }
        path += fname;
        SDL_PathInfo info;
        if (std::strlen(fname) == 20 && std::strcmp(fname + 16, ".txt") == 0 && SDL_GetPathInfo(path.c_str(), &info) &&
            info.type == SDL_PATHTYPE_FILE) {
          list->push_back({path, info.modify_time});
        }
        return SDL_ENUM_CONTINUE;
      },
      &found);
  if (found.size() <= kFileMax) {
    return;
  }
  std::sort(found.begin(), found.end(), [](const Found &a, const Found &b) { return a.modified > b.modified; });
  for (size_t i = kFileMax; i < found.size(); ++i) {
    SDL_RemovePath(found[i].path.c_str());
  }
}

uint64_t new_id() {
  static std::random_device device;
  uint64_t id = ((uint64_t)device() << 32) ^ device() ^ SDL_GetTicksNS() ^ ((uint64_t)time(nullptr) << 20);
  return id != 0 ? id : 1;
}

bool write_log(uint64_t id) {
  const std::string dir = folder();
  if (dir.empty() || !SDL_CreateDirectory(dir.c_str())) {
    return false;
  }
  std::string out = kHeader;
  out += '\n';
  for (const Entry &entry : entries) {
    out += entry.choice ? "1\t" : "0\t";
    escape(out, entry.speaker);
    out += '\t';
    escape(out, entry.text);
    out += '\n';
  }
  const std::string path = file_for(id);
  SDL_IOStream *io = SDL_IOFromFile(path.c_str(), "wb");
  if (io == nullptr) {
    return false;
  }
  const bool written = SDL_WriteIO(io, out.data(), out.size()) == out.size();
  return SDL_CloseIO(io) && written;
}

bool read_log(uint64_t id) {
  size_t size = 0;
  char *data = static_cast<char *>(SDL_LoadFile(file_for(id).c_str(), &size));
  if (data == nullptr) {
    return false;
  }
  std::string text(data, size);
  SDL_free(data);
  size_t at = text.find('\n');
  if (at == std::string::npos || text.compare(0, at, kHeader) != 0) {
    return false;
  }
  entries.clear();
  while (++at < text.size()) {
    size_t end = text.find('\n', at);
    if (end == std::string::npos) {
      end = text.size();
    }
    const std::string line = text.substr(at, end - at);
    const size_t first = line.find('\t');
    const size_t second = first == std::string::npos ? first : line.find('\t', first + 1);
    if (second != std::string::npos) {
      entries.push_back({unescape(line.substr(first + 1, second - first - 1)), unescape(line.substr(second + 1)),
                         line[0] == '1'});
    }
    at = end;
  }
  while (entries.size() > kEntryMax) {
    entries.pop_front();
  }
  return true;
}

/* ------------------------------------------------------------------------- */
/* The buttons */

/* SKIES_DIALOGUE_LOG's frames. */
struct Forced {
  unsigned int from;
  unsigned int to;
};
Forced forced[8];
int forced_count = -1;

bool forced_open(unsigned int frame) {
  if (forced_count < 0) {
    const char *env = getenv("SKIES_DIALOGUE_LOG");
    forced_count = 0;
    while (env != nullptr && *env != '\0' && forced_count < 8) {
      Forced f{};
      if (sscanf(env, "%u-%u", &f.from, &f.to) == 2 && f.to > f.from) {
        forced[forced_count++] = f;
        skies_log(SKIES_LOG_INFO, MODULE, "SKIES_DIALOGUE_LOG: open from frame %u to %u", f.from, f.to);
      }
      env = strchr(env, ',');
      if (env != nullptr) {
        ++env;
      }
    }
  }
  for (int i = 0; i < forced_count; ++i) {
    if (frame >= forced[i].from && frame < forced[i].to) {
      return true;
    }
  }
  return false;
}

uint16_t with_stick(const PADStatus *pad) {
  uint16_t buttons = pad->button;
  if (pad->stickY > kStickStep) {
    buttons |= PAD_BUTTON_UP;
  } else if (pad->stickY < -kStickStep) {
    buttons |= PAD_BUTTON_DOWN;
  }
  return buttons;
}

bool key_down(SDL_Scancode scancode) {
  int count = 0;
  const bool *keys = SDL_GetKeyboardState(&count);
  return keys != nullptr && (int)scancode < count && keys[scancode] && !skies_controls_key_bound(scancode);
}

/* Whether a controller holds `button` where none of the GameCube buttons are mapped to it
 * (as fast_forward.cpp asks about L1). */
bool button_down(SDL_GamepadButton button) {
  for (u32 port = 0; port < PAD_MAX_CONTROLLERS; ++port) {
    const s32 index = PADGetIndexForPort(port);
    SDL_Gamepad *pad;
    u32 count = 0;
    const PADButtonMapping *buttons;
    const PADAxisMapping *axes;
    bool mapped = false;
    if (index < 0 || PADIsGCAdapter(port)) {
      continue;
    }
    pad = PADGetSDLGamepadForIndex((u32)index);
    if (pad == nullptr) {
      continue;
    }
    buttons = PADGetButtonMappings(port, &count);
    for (u32 i = 0; buttons != nullptr && i < count; ++i) {
      mapped = mapped || buttons[i].nativeButton == (u32)button;
    }
    axes = PADGetAxisMappings(port, &count);
    for (u32 i = 0; axes != nullptr && i < count; ++i) {
      mapped = mapped || axes[i].nativeButton == (s32)button;
    }
    if (!mapped && SDL_GetGamepadButton(pad, button)) {
      return true;
    }
  }
  return false;
}

/* ------------------------------------------------------------------------- */
/* The font for Japanese and for a language mod */

void add_character(unsigned int unicode, void *context) {
  if (unicode >= 0x100) {
    static_cast<std::vector<ImWchar> *>(context)->push_back((ImWchar)unicode);
  }
}

/* The same without the kanji, whose places the Chinese disc's own characters take. */
void add_mark(unsigned int unicode, void *context) {
  if (unicode < 0x4E00 || unicode > 0x9FFF) {
    add_character(unicode, context);
  }
}

/* The characters of the language's text from U+0100 on (Fredoka has the rest), as ImGui's glyph
 * ranges, pairs of first and last, then 0: what skies_shift_jis_unicode gives, or a language
 * mod's own page. */
std::vector<ImWchar> text_ranges() {
  std::vector<ImWchar> characters;
  if (skies_language_is_mod()) {
    for (unsigned int byte = 0x80; byte < 0x100; ++byte) {
      add_character(skies_text_page_unicode(byte), &characters);
    }
  } else {
    skies_shift_jis_characters(skies_language_chinese() ? add_mark : add_character, &characters);
  }
  std::sort(characters.begin(), characters.end());
  characters.erase(std::unique(characters.begin(), characters.end()), characters.end());
  std::vector<ImWchar> ranges;
  for (size_t i = 0; i < characters.size(); ++i) {
    if (i == 0 || characters[i] != ranges.back() + 1) {
      ranges.push_back(characters[i]);
      ranges.push_back(characters[i]);
    } else {
      ranges.back() = characters[i];
    }
  }
  ranges.push_back(0);
  return ranges;
}

/* The Chinese disc's glyph at `slot`, 24 by 24, over the `side` by `side` pixels at `out`. */
void draw_chinese_glyph(int slot, unsigned char *out, int side, int stride) {
  unsigned char glyph[24 * 24];
  if (!skies_language_chinese_glyph(slot, glyph)) {
    return;
  }
  const auto at = [&glyph](int x, int y) {
    return (float)glyph[std::clamp(y, 0, 23) * 24 + std::clamp(x, 0, 23)];
  };
  for (int y = 0; y < side; ++y) {
    for (int x = 0; x < side; ++x) {
      const float u = ((float)x + 0.5f) * 24.0f / (float)side - 0.5f;
      const float v = ((float)y + 0.5f) * 24.0f / (float)side - 0.5f;
      const int left = (int)std::floor(u);
      const int top = (int)std::floor(v);
      const float right = u - (float)left;
      const float low = v - (float)top;
      out[y * stride + x] = (unsigned char)(
          (at(left, top) * (1.0f - right) + at(left + 1, top) * right) * (1.0f - low) +
          (at(left, top + 1) * (1.0f - right) + at(left + 1, top + 1) * right) * low + 0.5f);
    }
  }
}

/* Builds the atlas with ImGui's own builder (none set picks it), then draws the Chinese glyphs in
 * the places it kept for them. */
bool build_with_chinese(ImFontAtlas *atlas) {
  const ImFontBuilderIO *const this_one = atlas->FontBuilderIO;
  atlas->FontBuilderIO = nullptr;
  const bool built = atlas->Build();
  atlas->FontBuilderIO = this_one;
  if (!built) {
    return false;
  }
  for (const ImFontAtlasCustomRect &rect : atlas->CustomRects) {
    if (rect.Font == language_font && rect.GlyphID >= SKIES_CHINESE_UNICODE && rect.IsPacked() &&
        atlas->TexPixelsAlpha8 != nullptr) {
      draw_chinese_glyph((int)(rect.GlyphID - SKIES_CHINESE_UNICODE),
                         atlas->TexPixelsAlpha8 + (size_t)rect.Y * atlas->TexWidth + rect.X, rect.Width,
                         atlas->TexWidth);
    }
  }
  return true;
}
const ImFontBuilderIO chinese_builder = {build_with_chinese};

/* Asks the atlas for a place for each of the Chinese font's characters, as wide as the text is
 * high. */
void add_chinese_glyphs(ImFontAtlas *atlas, ImFont *font, float pixels) {
  unsigned char glyph[24 * 24];
  const int side = (int)std::lround(pixels);
  for (int slot = 0; slot < SKIES_CHINESE_SLOTS; ++slot) {
    if (skies_language_chinese_glyph(slot, glyph)) {
      atlas->AddCustomRectFontGlyph(font, (ImWchar)(SKIES_CHINESE_UNICODE + slot), side, side, (float)side);
    }
  }
  atlas->FontBuilderIO = &chinese_builder;
}

void close_log(unsigned int frame) {
  open = false;
  draining = true;
  held_direction = 0;
  skies_log(SKIES_LOG_INFO, MODULE, "frame %u: the dialogue log closes", frame);
}

/* The touch screen's button for --auto-dialogue as last drawn, in fractions of the window; empty
 * while it is not shown. */
struct Box {
  float left, top, right, bottom;
};
Box auto_button;

/*
 * draw_auto_dialogue (port; --auto-dialogue).
 * Game: none.
 * In: the countdown (auto_advance.c); whether the touch controls show.
 * Out: none.
 * Side effects: draws the countdown at the top of the screen. With the touch controls it is a
 *   button as tall as their top row, with a pause or play sign, and stays for as long as a
 *   message is up, so a finger can find it: the middle of the top row is free in both of their
 *   arrangements. Z at the large size leaves 9 units right of the middle on a 4:3 screen, which
 *   is what the width goes by. Sets auto_button.
 * Confirmed: me103a and me103b on the Mac, 2027-01-01.
 */
void draw_auto_dialogue() {
  const ImGuiIO &io = ImGui::GetIO();
  const float left = skies_auto_dialogue_progress();
  const ImU32 back = IM_COL32(8, 16, 33, 215), ink = IM_COL32(255, 240, 200, 255), gold = IM_COL32(240, 196, 100, 255);
  ImDrawList *draw = ImGui::GetForegroundDrawList();
  if (io.DisplaySize.x <= 0.0f || io.DisplaySize.y <= 0.0f) {
    return;
  }
  ImFont *font = skies_launcher_overlay_font(false); /* none in a run without the launcher */
  if (font == nullptr) {
    font = ImGui::GetFont();
  }
  if (skies_touch_shown()) {
    if (!skies_auto_dialogue_reading()) {
      return;
    }
    const float unit = io.DisplaySize.y / 100.0f; /* as the touch controls measure (touch_layout.h) */
    const float size = 4.2f * unit, middle = io.DisplaySize.x * 0.5f, line = 9.5f * unit;
    const ImVec2 from(middle - 8.2f * unit, line - 4.5f * unit), to(middle + 8.2f * unit, line + 4.5f * unit);
    const float sign = middle - 4.9f * unit;
    const ImVec2 text = font->CalcTextSizeA(size, 1000.0f, 0.0f, "Auto");
    draw->AddRectFilled(from, to, back, 2.0f * unit);
    draw->AddRect(from, to, IM_COL32(240, 196, 100, 150), 2.0f * unit, 0, 0.3f * unit);
    if (skies_auto_dialogue_paused()) {
      draw->AddTriangleFilled({sign - 1.4f * unit, line - 1.9f * unit}, {sign - 1.4f * unit, line + 1.9f * unit},
                              {sign + 1.9f * unit, line}, ink);
    } else {
      draw->AddRectFilled({sign - 1.5f * unit, line - 1.8f * unit}, {sign - 0.4f * unit, line + 1.8f * unit}, ink);
      draw->AddRectFilled({sign + 0.4f * unit, line - 1.8f * unit}, {sign + 1.5f * unit, line + 1.8f * unit}, ink);
    }
    draw->AddText(font, size, {middle + 2.6f * unit - text.x * 0.5f, line - text.y * 0.5f}, ink, "Auto");
    if (left > 0.0f) {
      const float bar = to.y - 1.0f * unit, start = from.x + 1.7f * unit;
      draw->AddLine({start, bar}, {start + 13.0f * unit * left, bar}, gold, 0.5f * unit);
    }
    /* A finger lands beside what it aims at: a little more than the button is its own. */
    auto_button = {(from.x - 2.0f * unit) / io.DisplaySize.x, 0.0f, (to.x + 2.0f * unit) / io.DisplaySize.x,
                   (to.y + 2.0f * unit) / io.DisplaySize.y};
    return;
  }
  if (left == 0.0f) {
    return;
  }
  const float size = std::max(14.0f, io.DisplaySize.y / 40.0f);
  const char *label = left < 0.0f ? "Auto paused" : "Auto";
  const float width = font->CalcTextSizeA(size, 1000.0f, 0.0f, label).x + size;
  const float x = (io.DisplaySize.x - width) * 0.5f;
  const float y = size * 0.6f;
  draw->AddRectFilled({x, y}, {x + width, y + 1.7f * size}, back, size * 0.35f);
  draw->AddText(font, size, {x + size * 0.5f, y + size * 0.25f}, ink, label);
  if (left > 0.0f) {
    const float bar = y + size * 1.42f;
    draw->AddLine({x + size * 0.4f, bar}, {x + size * 0.4f + (width - size * 0.8f) * left, bar}, gold, size * 0.1f);
  }
}

} // namespace

extern "C" {

void skies_dialogue_log_enable(int on) { enabled = on != 0; }

int skies_auto_dialogue_button_at(float x, float y) {
  return x >= auto_button.left && x < auto_button.right && y >= auto_button.top && y < auto_button.bottom;
}

/* Reuse the log's checks for keys and buttons already bound to the GameCube pad. */
int skies_auto_dialogue_shortcut(void) {
  return key_down(SDL_SCANCODE_F7) || button_down(SDL_GAMEPAD_BUTTON_LEFT_STICK);
}

/*
 * skies_dialogue_log_prepare (port; --dialogue-log).
 * Game: none. Called by main once the language is open, before the first frame.
 * In: the window's height and pixel density.
 * Out: none.
 * Side effects: with Japanese (decision 0048), adds the log's font to ImGui's atlas: Fredoka
 *   Medium with M PLUS Rounded 1c Medium merged in for every character code page 932 gives
 *   (about 3,600; assets/launcher/README.md), rasterized near the log's text size (a 30th
 *   of the window's height) but no larger than 40 pixels, which keeps the atlas about
 *   2048x3300. With Chinese, the disc's own
 *   glyphs take the kanji's place. With a language mod (decision 0058), the same with the mod's
 *   own letters. Without the launcher it first adds ImGui's default font, so that stays the
 *   first font, which the cheats menu and the other overlays use. aurora rebuilds the
 *   atlas's texture at the next frame (imgui::new_frame).
 * Confirmed: Mac runs with the Japanese disc, 2026-12-14, and its Chinese translation,
 *   2026-12-31 (docs/dialogue-log.md, "Japanese" and "Chinese").
 */
void skies_dialogue_log_prepare(void) {
  const bool mod = skies_language_is_mod() != 0;
  if ((!enabled && !skies_options_available()) || (!skies_language_japanese() && !mod) || language_font != nullptr) {
    return;
  }
  ImFontAtlas *atlas = ImGui::GetIO().Fonts;
  if (atlas->Locked) {
    skies_log(SKIES_LOG_WARNING, MODULE, "the font atlas is in use: the log shows Latin-1 alone");
    return;
  }
  SDL_Window *window = aurora_get_window();
  float density = window != nullptr ? SDL_GetWindowPixelDensity(window) : 0.0f;
  if (!(density > 0.0f)) {
    density = 1.0f;
  }
  int width = 0;
  int height = 0;
  if (window != nullptr) {
    SDL_GetWindowSize(window, &width, &height);
  }
  const float pixels = std::clamp(std::max(14.0f, (float)height / 30.0f) * density, 20.0f, 40.0f);
  language_ranges = text_ranges();
  if (atlas->Fonts.empty()) {
    atlas->AddFontDefault();
  }
  atlas->Flags |= ImFontAtlasFlags_NoPowerOfTwoHeight;
  ImFontConfig latin;
  latin.FontDataOwnedByAtlas = false; /* compiled-in bytes */
  latin.OversampleH = 2;
  latin.PixelSnapH = false;
  ImFont *font = atlas->AddFontFromMemoryTTF(const_cast<unsigned char *>(skies_launcher_fredoka_medium_ttf),
                                             (int)skies_launcher_fredoka_medium_ttf_size, pixels, &latin, nullptr);
  if (font == nullptr) {
    skies_log(SKIES_LOG_WARNING, MODULE, "cannot load the log's font: the log shows Latin-1 alone");
    return;
  }
  ImFontConfig more;
  more.FontDataOwnedByAtlas = false;
  more.MergeMode = true;
  more.OversampleH = mod ? 2 : 1; /* the kana and kanji are many; one sample across is enough for them */
  more.PixelSnapH = false;
  if (language_ranges.size() > 1) {
    atlas->AddFontFromMemoryTTF(
        const_cast<unsigned char *>(mod ? skies_launcher_letters_ttf : skies_launcher_japanese_ttf),
        (int)(mod ? skies_launcher_letters_ttf_size : skies_launcher_japanese_ttf_size), pixels, &more,
        language_ranges.data());
  }
  if (skies_language_chinese()) {
    add_chinese_glyphs(atlas, font, pixels);
  }
  font->Scale = 1.0f / density;
  language_font = font;
  skies_log(SKIES_LOG_INFO, MODULE, "the log's %s font: %zu ranges at %.0f pixels", skies_language_code(),
            (language_ranges.size() - 1) / 2, pixels);
}

int skies_dialogue_log_enabled(void) { return enabled; }

/*
 * skies_dialogue_log_begin, _speaker, _text, _end (port; --dialogue-log).
 * Game: none; the dialog box (message_window_take_posted) reports a message it has taken.
 * In: begin: whether the box asks for a choice; speaker: a speaker node's text (the name in
 *   Shift-JIS brackets, a full-width space for none); text: a text run, or "\n" for a page.
 * Out: none.
 * Side effects: keeps the message in the log's own memory (the last kEntryMax); a speaker
 *   who takes over mid-message starts an entry of their own.
 * Confirmed: Mac runs, 2026-12-13 (docs/dialogue-log.md).
 */
void skies_dialogue_log_begin(int choice) {
  building = Entry{};
  building.choice = choice != 0;
  building_any = false;
}

void skies_dialogue_log_speaker(const char *name) {
  std::string speaker;
  append(speaker, name, true);
  if (building_any) {
    bool choice = building.choice;
    finish_entry();
    building.choice = choice;
  }
  building.speaker = speaker;
}

void skies_dialogue_log_text(const char *text) {
  append(building.text, text, false);
  building_any = building_any || !trimmed(building.text).empty();
}

void skies_dialogue_log_end(void) { finish_entry(); }

/*
 * skies_dialogue_log_stamp (port; --dialogue-log).
 * Game: none. Called by save_build_image_from_game, which builds the image the save menu
 *   writes.
 * In: image, the 0x3200-byte save image in host order.
 * Out: none.
 * Side effects: writes "DLG1" and a new 64-bit id at image +0x2360 (bytes retail never
 *   reads or writes, and save_data.c's byte-order map leaves alone) and the log as it stands
 *   to <user folder>/Dialogue log/<id>.txt; keeps the newest kFileMax such files.
 * Confirmed: Mac runs, 2026-12-13 (docs/dialogue-log.md).
 */
void skies_dialogue_log_stamp(uint8_t *image) {
  if (!enabled) {
    return;
  }
  const uint64_t id = new_id();
  if (!write_log(id)) {
    skies_log(SKIES_LOG_WARNING, MODULE, "cannot write the save's dialogue log to %s", file_for(id).c_str());
    return;
  }
  std::memcpy(image + kImageTag, kTag, sizeof(kTag));
  std::memcpy(image + kImageTag + 4, &id, sizeof(id));
  skies_log(SKIES_LOG_INFO, MODULE, "the save carries its dialogue log (%zu lines, %016llx)", entries.size(),
            (unsigned long long)id);
  prune();
}

/* A save that carries a log is about to be replaced by an automatic one (src/features/saves/auto_save.c):
 * its log goes too, or an evening's automatic saves would push the player's own past kFileMax. */
void skies_dialogue_log_forget(const uint8_t *image) {
  uint64_t id = 0;
  if (std::memcmp(image + kImageTag, kTag, sizeof(kTag)) == 0) {
    std::memcpy(&id, image + kImageTag + 4, sizeof(id));
    SDL_RemovePath(file_for(id).c_str());
  }
}

/*
 * skies_dialogue_log_restore (port; --dialogue-log).
 * Game: none. Called by save_restore_game_from_image once it has restored a loaded save.
 * In: image, the save image in host order: its tag at +0x2360.
 * Out: none.
 * Side effects: replaces the log with the save's, or empties it when the save has none.
 * Confirmed: Mac runs, 2026-12-13 (docs/dialogue-log.md).
 */
void skies_dialogue_log_restore(const uint8_t *image) {
  uint64_t id = 0;
  if (!enabled) {
    return;
  }
  if (std::memcmp(image + kImageTag, kTag, sizeof(kTag)) == 0) {
    std::memcpy(&id, image + kImageTag + 4, sizeof(id));
  }
  if (id != 0 && read_log(id)) {
    skies_log(SKIES_LOG_INFO, MODULE, "the save's dialogue log: %zu lines (%016llx)", entries.size(),
              (unsigned long long)id);
    return;
  }
  entries.clear();
  skies_log(SKIES_LOG_INFO, MODULE, id != 0 ? "the save's dialogue log is missing: the log starts empty"
                                            : "the save has no dialogue log: the log starts empty");
}

/* A New Game (title_front_state14_clear_for_new_game): the log starts empty. */
void skies_dialogue_log_clear(void) {
  if (enabled) {
    entries.clear();
  }
}

/*
 * skies_dialogue_log_pad (port; --dialogue-log).
 * Game: none. Called from PADRead with controller 1 as the game would see it, before
 *   --record-pad writes it.
 * In: controller 1; Back on a controller and Backspace on the keyboard where nothing maps
 *   them to a GameCube button.
 * Out: 1 while the log has the controller (open, or closed with buttons still held): the
 *   caller then releases it for the game.
 * Side effects: opens and closes the log; Up/Down and L/R scroll it.
 * Confirmed: Mac runs, 2026-12-13 (docs/dialogue-log.md).
 */
int skies_dialogue_log_pad(const struct PADStatus *pad) {
  const unsigned int frame = skies_vi_frames();
  if (!enabled) {
    return 0;
  }
  if (frame == last_frame) {
    return open || draining; /* one step a frame, however often the game reads the pad */
  }
  last_frame = frame;
  const bool toggle = button_down(SDL_GAMEPAD_BUTTON_BACK) || key_down(SDL_SCANCODE_BACKSPACE) ||
                      (forced_count != 0 && forced_open(frame) != open);
  const uint16_t buttons = with_stick(pad);
  const uint16_t pressed = buttons & ~previous;
  previous = buttons;
  if (toggle && !toggle_was_down) {
    toggle_was_down = true;
    if (open) {
      close_log(frame);
    } else {
      open = true;
      draining = false;
      to_bottom = 2;
      pages = 0;
      skies_log(SKIES_LOG_INFO, MODULE, "frame %u: the dialogue log opens (%zu lines)", frame, entries.size());
    }
    return 1;
  }
  toggle_was_down = toggle;
  if (!open) {
    if (draining && buttons == 0 && !toggle) {
      draining = false;
    }
    return draining;
  }
  if (pressed & PAD_BUTTON_B) {
    close_log(frame);
    return 1;
  }
  held_direction = (buttons & PAD_BUTTON_UP) ? -1 : (buttons & PAD_BUTTON_DOWN) ? 1 : 0;
  if (pressed & PAD_TRIGGER_L) {
    pages--;
  }
  if (pressed & PAD_TRIGGER_R) {
    pages++;
  }
  return 1;
}

/* Before the frame ends (vi.c): the log, while it is open. */
void skies_dialogue_log_draw(void) {
  auto_button = {};
  if (!open) {
    if (!skies_background_mode()) {
      draw_auto_dialogue();
    }
    return;
  }
  ImGuiIO &io = ImGui::GetIO();
  ImFont *body = language_font != nullptr ? language_font : skies_launcher_overlay_font(false);
  ImFont *heading = skies_launcher_overlay_font(true);
  ImFont *base = body != nullptr ? body : ImGui::GetFont();
  /* Text about a 30th of the screen's height, whichever font. */
  const float text_size = std::max(14.0f, io.DisplaySize.y / 30.0f);
  const float scale = text_size / (base->FontSize * base->Scale);

  const ImVec2 size(std::min(io.DisplaySize.x * 0.86f, text_size * 42.0f), io.DisplaySize.y * 0.82f);
  ImGui::SetNextWindowPos(ImVec2(io.DisplaySize.x * 0.5f, io.DisplaySize.y * 0.5f), ImGuiCond_Always,
                          ImVec2(0.5f, 0.5f));
  ImGui::SetNextWindowSize(size, ImGuiCond_Always);
  ImGui::SetNextWindowBgAlpha(0.95f);
  ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(text_size * 1.1f, text_size * 0.8f));
  ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, text_size * 0.5f);
  ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 1.0f);
  ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0.03f, 0.06f, 0.13f, 1.0f));
  ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(0.85f, 0.70f, 0.35f, 0.6f));
  const ImGuiWindowFlags fixed = ImGuiWindowFlags_NoInputs | ImGuiWindowFlags_NoNav | ImGuiWindowFlags_NoSavedSettings |
                                 ImGuiWindowFlags_NoFocusOnAppearing | ImGuiWindowFlags_NoCollapse |
                                 ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove;
  ImGui::Begin("Dialogue log", nullptr, fixed);
  if (body != nullptr) {
    ImGui::PushFont(body);
  }
  ImGui::SetWindowFontScale(scale);

  const ImVec4 gold(1.0f, 0.82f, 0.42f, 1.0f);
  const ImVec4 plain(0.93f, 0.93f, 0.95f, 1.0f);
  const ImVec4 asked(0.62f, 0.80f, 1.0f, 1.0f);
  const ImVec4 faint(0.62f, 0.66f, 0.74f, 1.0f);

  if (heading != nullptr) {
    ImGui::PushFont(heading);
    ImGui::SetWindowFontScale(text_size * 1.25f / (heading->FontSize * heading->Scale));
    ImGui::TextColored(gold, "Log");
    ImGui::PopFont();
    ImGui::SetWindowFontScale(scale);
  } else {
    ImGui::TextColored(gold, "Log");
  }
  ImGui::Separator();

  const float footer = ImGui::GetTextLineHeightWithSpacing() + ImGui::GetStyle().ItemSpacing.y * 2.0f;
  ImGui::BeginChild("lines", ImVec2(0.0f, -footer), ImGuiChildFlags_None,
                    ImGuiWindowFlags_NoInputs | ImGuiWindowFlags_NoNav);
  /* The child takes the window's font scale on top of its own (ImGui multiplies them). */
  if (entries.empty()) {
    ImGui::TextColored(faint, "Nothing has been said yet.");
  }
  const std::string *last_speaker = nullptr;
  for (const Entry &entry : entries) {
    if (!entry.speaker.empty() && (last_speaker == nullptr || *last_speaker != entry.speaker || entry.choice)) {
      ImGui::Dummy(ImVec2(0.0f, text_size * 0.25f));
      ImGui::TextColored(gold, "%s", entry.speaker.c_str());
    } else if (entry.speaker.empty() && last_speaker != nullptr && !last_speaker->empty()) {
      ImGui::Dummy(ImVec2(0.0f, text_size * 0.25f));
    }
    ImGui::PushStyleColor(ImGuiCol_Text, entry.choice ? asked : plain);
    ImGui::Indent(text_size * 0.6f);
    ImGui::PushTextWrapPos(0.0f);
    ImGui::TextUnformatted(entry.text.c_str());
    ImGui::PopTextWrapPos();
    ImGui::Unindent(text_size * 0.6f);
    ImGui::PopStyleColor();
    ImGui::Dummy(ImVec2(0.0f, text_size * 0.2f));
    last_speaker = entry.choice ? nullptr : &entry.speaker;
  }

  /* Scrolling: the newest line on opening, then the held direction, the pages and the wheel. */
  float scroll = ImGui::GetScrollY();
  if (held_direction != 0) {
    scroll += held_direction * text_size * 18.0f * std::min(io.DeltaTime, 0.1f);
  }
  if (pages != 0) {
    scroll += pages * ImGui::GetWindowHeight() * 0.85f;
    pages = 0;
  }
  if (io.MouseWheel != 0.0f) {
    scroll -= io.MouseWheel * text_size * 3.0f;
  }
  if (to_bottom > 0) {
    ImGui::SetScrollHereY(1.0f);
    to_bottom--;
  } else if (scroll != ImGui::GetScrollY()) {
    ImGui::SetScrollY(std::clamp(scroll, 0.0f, ImGui::GetScrollMaxY()));
  }
  ImGui::EndChild();

  ImGui::Separator();
  ImGui::TextColored(faint, "Up/Down scroll    L/R page    B close");
  if (body != nullptr) {
    ImGui::PopFont();
  }
  ImGui::End();
  ImGui::PopStyleColor(2);
  ImGui::PopStyleVar(3);
}

/*
 * skies_game_text_utf8 (port).
 * Game: none. The cheats menu's Items and Party pages call it for the names they show.
 * In: text (the game's bytes, in the language's encoding), out and its size.
 * Out: none.
 * Side effects: writes the text to out as UTF-8, as the log converts a speaker's name (its
 *   brackets dropped, the spaces round it trimmed), cut to fit.
 * Confirmed: read from the code.
 */
void skies_game_text_utf8(const char *text, char *out, size_t size) {
  std::string converted;
  append(converted, text, true);
  std::snprintf(out, size, "%s", trimmed(converted).c_str());
}

/* Save states (src/features/savestate): the lines heard so far and the one being gathered, so a
 * loaded state's log ends where its scene is. */
void skies_state_dialogue_log(SkiesState *state) {
  std::string text; /* each entry: whether it is a choice, then its two strings, each ended by a 0 */
  const auto put = [&text](const Entry &entry) {
    text += entry.choice ? '1' : '0';
    (text += entry.speaker) += '\0';
    (text += entry.text) += '\0';
  };
  uint32_t size;
  if (!skies_state_loading(state)) {
    put(building);
    for (const Entry &entry : entries) {
      put(entry);
    }
  }
  size = (uint32_t)text.size();
  skies_state_local(state, "dialogue log size", &size, sizeof(size));
  text.resize(size);
  skies_state_local(state, "dialogue log", text.data(), size);
  SKIES_STATE_VALUE(state, building_any);
  if (!skies_state_loading(state)) {
    return;
  }
  entries.clear();
  building = Entry{};
  bool first = true;
  for (size_t at = 0; at < text.size();) {
    Entry entry{};
    entry.choice = text[at++] == '1';
    entry.speaker = text.c_str() + at;
    at += entry.speaker.size() + 1;
    entry.text = text.c_str() + std::min(at, text.size());
    at += entry.text.size() + 1;
    if (first) {
      building = std::move(entry);
      first = false;
    } else {
      entries.push_back(std::move(entry));
    }
  }
}

} // extern "C"

/* The log's font with Japanese, or null: without it, the game's Japanese text shows in no
 * overlay font (the cheats menu's Items and Party pages draw names in it). */
ImFont *skies_dialogue_log_japanese_font() { return language_font; }
