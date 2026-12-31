/*
 * Save states: the player's side (docs/save-states.md; design in the development notes).
 *
 * F5 saves to the quick slot and F8 loads it. F6, or L + R + X on controller 1, stops the game and
 * shows every slot with its picture and time: the quick slot and eight numbered ones. There A loads
 * the chosen slot, X saves to it, Y deletes it and B goes back to the game; the keyboard, the mouse
 * and a finger work too.
 *
 * A state is saved and loaded at the top of the main loop, where the game holds nothing on the
 * stack (save_state.c). The screen of slots runs there as well: the frame already open for the next
 * tick shows it, and so do the frames after, until one is left open for the game to go on in. The
 * game's sound plays on, as in photo mode.
 *
 * A picture of the game goes with each state: the next one shown after the player asks is copied
 * from the GPU (hold.cpp), so the save waits a tick or two for it. The file is packed on a thread
 * of its own, from the state in memory. The quick slot's stays in memory, so that F8 is instant;
 * not on Android, where the memory is dearer than the wait.
 *
 * With --auto-save (src/features/saves/auto_save.c) three more slots fill themselves, each new state
 * in place of the oldest. They stand in a column of their own on the screen, newest first, where
 * the player can load and delete them but not save.
 *
 * The files are in <user folder>/States: quick.state, slot1.state to slot8.state and auto1.state to
 * auto3.state. For tests,
 * SKIES_STATE_FOLDER=<folder> puts them there instead, and lets the keys work while a --replay-pad
 * file plays, which otherwise has them do nothing: an unattended replay would wait here for good.
 */

#include "hold.h"
#include "save_state.h"
#include "save_state_room.h"
#include "save_state_slots.h"

#include <aurora/aurora.h>
#include <aurora/imgui.h>
#include <imgui_internal.h> /* ImTextCharFromUtf8 */
#include <dolphin/pad.h>

#include <SDL3/SDL_events.h>
#include <SDL3/SDL_filesystem.h>
#include <SDL3/SDL_thread.h>
#include <SDL3/SDL_video.h>

#include <algorithm>
#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <memory>
#include <string>
#include <vector>

extern "C" {
#include "../../host/platform.h"
#include "../saves/auto_save.h"

#include "../controls/controls.h"
}

#define MODULE "skies::state"

/* The launcher's typefaces, or nullptr when it never ran (src/launcher/c/host_layer.cpp). */
ImFont *skies_launcher_overlay_font(bool heading);
/* The dialogue log's font with Japanese, or nullptr (src/features/dialogue/dialogue_log.cpp). */
ImFont *skies_dialogue_log_japanese_font();

namespace {

constexpr int kOwn = 9; /* the player's: the quick slot, then 1 to 8 */
constexpr int kAutomatic = 3; /* and the ones that fill themselves */
constexpr int kSlots = kOwn + kAutomatic;
constexpr int kColumns = 3, kRows = kOwn / kColumns; /* the player's; the automatic ones are one more */
static_assert(kAutomatic == kRows);
constexpr uint16_t kCombo = PAD_TRIGGER_L | PAD_TRIGGER_R | PAD_BUTTON_X;
constexpr int kStickStep = 48; /* stick past this counts as a D-pad press */
constexpr int kTriggerDead = 24;

using Block = std::unique_ptr<uint8_t, decltype(&free)>;

bool enabled = true;

/* --- the slots --- */

enum class Kind { Empty, Filled, Damaged };

struct Slot {
    Kind kind = Kind::Empty;
    SkiesStateHeader header{};
    std::vector<uint8_t> picture; /* SKIES_STATE_PICTURE_BYTES */
    ImTextureID texture = 0;
    bool texture_old = false; /* the picture changed since the texture was filled */
};

Slot slots[kSlots];
bool slots_read;
std::shared_ptr<uint8_t> quick; /* the quick slot's state, unpacked */

int newest_first[kAutomatic]; /* the automatic slots, as their column shows them */

bool automatic(int slot) { return slot >= kOwn; }

std::string slot_name(int slot) {
    return slot == 0 ? "Quick slot" : automatic(slot) ? "Automatic" : "Slot " + std::to_string(slot);
}

/* SKIES_STATE_FOLDER, for tests; empty without it. */
const std::string &test_folder() {
    static const std::string folder = [] {
        const char *setting = getenv("SKIES_STATE_FOLDER");
        return std::string(setting != nullptr ? setting : "");
    }();
    return folder;
}

std::string slot_path(int slot) {
    const char *user = skies_user_folder();
    const std::string folder =
        !test_folder().empty() ? test_folder() + "/" : std::string(user != nullptr ? user : "") + "States/";
    SDL_CreateDirectory(folder.c_str());
    return folder +
           (slot == 0         ? std::string("quick")
            : automatic(slot) ? "auto" + std::to_string(slot - kOwn + 1)
                              : "slot" + std::to_string(slot)) +
           ".state";
}

void read_slot(int index) {
    Slot &slot = slots[index];
    slot.picture.resize(SKIES_STATE_PICTURE_BYTES);
    const int found = skies_state_file_peek(slot_path(index).c_str(), &slot.header, slot.picture.data());
    slot.kind = found == 1 ? Kind::Filled : found == 0 ? Kind::Empty : Kind::Damaged;
    slot.texture_old = true;
}

/* The first look at the files. */
void finish_writing();
void read_slots() {
    if (!slots_read) {
        slots_read = true;
        skies_at_exit(finish_writing); /* a state is never left half packed */
        for (int i = 0; i < kSlots; i++) {
            read_slot(i);
        }
    }
}

/* The automatic slots by their age; the ones without a state last. */
void sort_automatic() {
    for (int i = 0; i < kAutomatic; i++) {
        newest_first[i] = kOwn + i;
    }
    std::stable_sort(std::begin(newest_first), std::end(newest_first), [](int a, int b) {
        const auto age = [](const Slot &slot) { return slot.kind == Kind::Filled ? slot.header.time : INT64_MIN; };
        return age(slots[a]) > age(slots[b]);
    });
}

/* The automatic slot the next state goes in: one with no use, or else the oldest. */
int automatic_next() {
    sort_automatic();
    for (int i = kAutomatic - 1; i >= 0; i--) {
        const Slot &slot = slots[newest_first[i]];
        if (slot.kind != Kind::Filled || skies_state_refusal(&slot.header) != nullptr) {
            return newest_first[i];
        }
    }
    return newest_first[kAutomatic - 1];
}

/* --- the thread that writes a file --- */

struct Writing {
    int slot = -1;
    std::string path;
    SkiesStateHeader header{};
    std::vector<uint8_t> picture;
    std::shared_ptr<uint8_t> state;
} writing;
SDL_Thread *writer;
std::atomic_bool write_failed;

int SDLCALL write_slot(void *) {
    if (!skies_state_file_write(writing.path.c_str(), &writing.header,
                                writing.header.screen_width != 0 ? writing.picture.data() : nullptr,
                                writing.state.get())) {
        write_failed = true;
    }
    writing.state.reset();
    return 0;
}

void finish_writing() {
    SDL_WaitThread(writer, nullptr); /* nothing for NULL */
    writer = nullptr;
}

/* --- what the player asked for --- */

enum class Want { Nothing, Save, Load, Slots };
Want want;
int waited; /* ticks, for the picture */
bool automatic_wanted; /* a state no one asked for; gives way to what the player asks */
std::string script;

/* --- the pad outside the screen --- */

bool combo_was_held;
bool draining; /* the screen has closed and the buttons that closed it are still held */
unsigned int last_pad_frame = ~0u;

/* --- the screen --- */

struct Screen {
    bool open = false;
    bool automatic = false; /* the automatic slots are shown */
    int chosen = 0;
    enum class Ask { Nothing, Replace, Delete } ask = Ask::Nothing;
    std::string say; /* a line at the foot, until the next press */
    bool keyboard = false; /* the last press came from it, so its keys are named */
    uint16_t held = 0xFFFF; /* the pad's buttons last frame */
    uint16_t keys = 0;     /* presses from the keyboard and the pointer since then, as buttons */
    bool pointed = false;  /* a click or a tap since then, at (x, y) of the window, 0 to 1 */
    float x = 0, y = 0;
    size_t script_at = 0;
    int script_frames = 0;
} screen;

/* Nothing here while a replay plays, unless a test asks (SKIES_STATE_FOLDER). */
bool off() { return !enabled || (skies_pad_replaying() && test_folder().empty()); }

bool save_to(int index) {
    Slot &slot = slots[index];
    finish_writing();
    if (index == 0) {
        quick.reset(); /* two states at once are 400 MB */
    }
    std::shared_ptr<uint8_t> state(skies_state_take(&writing.header), &free);
    if (state == nullptr) {
        return false;
    }
    if (!hold_picture_small(slot.picture, writing.header.screen_width, writing.header.screen_height)) {
        slot.picture.assign(SKIES_STATE_PICTURE_BYTES, 0);
    }
    slot.header = writing.header;
    slot.kind = Kind::Filled;
    slot.texture_old = true;
#ifndef __ANDROID__
    if (index == 0) {
        quick = state;
    }
#endif
    writing.slot = index;
    writing.path = slot_path(index);
    writing.picture = slot.picture;
    writing.state = std::move(state);
    writer = SDL_CreateThread(write_slot, "save state", nullptr);
    if (writer == nullptr) {
        write_slot(nullptr);
    }
    return true;
}

/* Returns what to tell the player when it is not loaded, or nullptr. */
const char *load_from(int index) {
    Slot &slot = slots[index];
    if (slot.kind != Kind::Filled) {
        return slot.kind == Kind::Empty ? "Nothing is saved there yet" : "The file is damaged";
    }
    if (const char *refusal = skies_state_refusal(&slot.header)) {
        return refusal;
    }
    if (index == 0 && quick != nullptr) {
        return skies_state_put_back(&slot.header, quick.get()) ? nullptr : "Could not load it";
    }
    if (writing.slot == index) {
        finish_writing();
    }
    SkiesStateHeader header;
    Block state(skies_state_file_read(slot_path(index).c_str(), &header), &free);
    if (state == nullptr) {
        return "The file is damaged";
    }
    return skies_state_put_back(&header, state.get()) ? nullptr : "Could not load it";
}

void delete_slot(int index) {
    if (writing.slot == index) {
        finish_writing();
    }
    if (index == 0) {
        quick.reset();
    }
    SDL_RemovePath(slot_path(index).c_str());
    read_slot(index);
    skies_log(SKIES_LOG_INFO, MODULE, "%s deleted", slot_name(index).c_str());
}

/* The time a state was saved, as "Dec 24, 7:12 PM", with the year when it is not this one. */
std::string time_text(int64_t seconds) {
    const time_t then = time_t(seconds), now = time(nullptr);
    char text[64];
    tm when{}, today{};
#ifdef _WIN32
    localtime_s(&when, &then);
    localtime_s(&today, &now);
#else
    localtime_r(&then, &when);
    localtime_r(&now, &today);
#endif
    static const char *const Months[] = {"Jan", "Feb", "Mar", "Apr", "May", "Jun",
                                         "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};
    const int hour = when.tm_hour % 12 == 0 ? 12 : when.tm_hour % 12;
    if (when.tm_year == today.tm_year) {
        snprintf(text, sizeof(text), "%s %d, %d:%02d %s", Months[when.tm_mon % 12], when.tm_mday, hour, when.tm_min,
                 when.tm_hour < 12 ? "AM" : "PM");
    } else {
        snprintf(text, sizeof(text), "%s %d, %d", Months[when.tm_mon % 12], when.tm_mday, when.tm_year + 1900);
    }
    return text;
}

/* --- drawing --- */

constexpr ImU32 kWhite = IM_COL32(245, 245, 240, 255);
constexpr ImU32 kDim = IM_COL32(175, 180, 190, 255);
constexpr ImU32 kGold = IM_COL32(255, 214, 90, 255);

ImFont *latin_font(bool heading) {
    ImFont *font = skies_launcher_overlay_font(heading);
    return font != nullptr ? font : ImGui::GetFont();
}

/* A font with every character of the text, or nullptr: a place's name can be Japanese. */
ImFont *font_for(const char *text) {
    for (ImFont *font : {latin_font(false), skies_dialogue_log_japanese_font()}) {
        const char *at = text, *const end = text + strlen(text);
        while (font != nullptr && at < end) {
            unsigned int character = 0;
            at += std::max(1, ImTextCharFromUtf8(&character, at, end));
            if (font->FindGlyphNoFallback(ImWchar(character)) == nullptr) {
                font = nullptr;
            }
        }
        if (font != nullptr) {
            return font;
        }
    }
    return nullptr;
}

/* The text's width, or draws it with its left end, middle or right end (`align` 0, 0.5, 1) at x. */
float put_text(ImDrawList *list, float size, float x, float y, float align, ImU32 color, const std::string &text,
               bool heading = false, ImFont *font = nullptr) {
    if (font == nullptr) {
        font = latin_font(heading);
    }
    const float width = font->CalcTextSizeA(size, FLT_MAX, 0.0f, text.c_str()).x;
    if (list != nullptr) {
        const ImVec2 at(x - width * align, y);
        list->AddText(font, size, ImVec2(at.x + size * 0.06f, at.y + size * 0.06f), IM_COL32(0, 0, 0, color >> 24), text.c_str());
        list->AddText(font, size, at, color, text.c_str());
    }
    return width;
}

/* A slot's texture, filled when its picture has changed. */
ImTextureID slot_texture(Slot &slot) {
    if (slot.texture == 0 || slot.texture_old) {
        std::vector<uint8_t> rgba(size_t(SKIES_STATE_PICTURE_WIDTH) * SKIES_STATE_PICTURE_HEIGHT * 4, 255);
        for (size_t i = 0; i < rgba.size() / 4; i++) {
            memcpy(&rgba[i * 4], &slot.picture[i * 3], 3);
        }
        if (slot.texture == 0) {
            slot.texture = aurora_imgui_add_texture(SKIES_STATE_PICTURE_WIDTH, SKIES_STATE_PICTURE_HEIGHT, rgba.data());
        } else {
            aurora_imgui_update_texture(slot.texture, rgba.data());
        }
        slot.texture_old = false;
    }
    return slot.texture;
}

struct Hint {
    uint16_t button;
    const char *pad;
    const char *key;
    const char *does;
};

/* A line of what the buttons do, centred on x. A click on one presses it. */
void put_hints(ImDrawList *list, float unit, float x, float y, const std::vector<Hint> &hints, ImVec2 pointer) {
    const float size = 21.0f * unit, gap = 30.0f * unit;
    float width = -gap;
    for (const Hint &hint : hints) {
        width += gap + put_text(nullptr, size, 0, 0, 0, 0, std::string(screen.keyboard ? hint.key : hint.pad) + "  " + hint.does);
    }
    float at = x - width * 0.5f;
    for (const Hint &hint : hints) {
        const std::string name = std::string(screen.keyboard ? hint.key : hint.pad) + "  ";
        const float begin = at;
        at += put_text(list, size, at, y, 0, kGold, name);
        at += put_text(list, size, at, y, 0, kWhite, hint.does);
        if (screen.pointed && pointer.x >= begin - gap * 0.4f && pointer.x < at + gap * 0.4f && pointer.y >= y - size * 0.5f &&
            pointer.y < y + size * 1.6f) {
            screen.pointed = false;
            screen.keys |= hint.button;
        }
        at += gap;
    }
}

void draw_slot(ImDrawList *list, int index, float x, float y, float width, float height, float unit) {
    Slot &slot = slots[index];
    const bool chosen = index == screen.chosen;
    const char *refusal = slot.kind == Kind::Damaged  ? "The file is damaged"
                          : slot.kind == Kind::Filled ? skies_state_refusal(&slot.header)
                                                      : nullptr;
    const ImVec2 from(x, y), to(x + width, y + height);
    const float round = 6.0f * unit;
    list->AddRectFilled(from, to, IM_COL32(10, 14, 24, 225), round);
    if (slot.kind == Kind::Filled && slot.header.screen_width != 0) {
        ImVec2 a = from, b = to;
        hold_fit(a, b, float(slot.header.screen_width) / float(slot.header.screen_height));
        list->AddImageRounded(slot_texture(slot), a, b, ImVec2(0, 0), ImVec2(1, 1),
                              refusal != nullptr ? IM_COL32(90, 90, 100, 255) : IM_COL32_WHITE, round);
    }
    if (slot.kind == Kind::Empty) {
        put_text(list, 20.0f * unit, x + width * 0.5f, y + height * 0.5f - 10.0f * unit, 0.5f, kDim, "Empty");
    } else if (refusal != nullptr) {
        const float size = std::min(16.0f * unit, 16.0f * unit * (width * 0.92f) /
                                                      std::max(1.0f, put_text(nullptr, 16.0f * unit, 0, 0, 0, 0, refusal)));
        put_text(list, size, x + width * 0.5f, y + height * 0.5f - 8.0f * unit, 0.5f, kWhite, refusal);
    }
    list->AddRect(from, to, chosen ? kGold : IM_COL32(120, 130, 150, 160), round, 0, (chosen ? 4.0f : 1.5f) * unit);

    /* "#1 Shrine Island", as the game's own save files have it, over the time. */
    const float under = y + height + 4.0f * unit, name_x = x + 2.0f * unit;
    ImFont *const area_font =
        slot.kind == Kind::Filled && slot.header.area[0] != '\0' ? font_for(slot.header.area) : nullptr;
    if (area_font == nullptr) {
        put_text(list, 19.0f * unit, name_x, under, 0, chosen ? kGold : kWhite, slot_name(index));
    } else {
        const std::string number = index == 0         ? "Quick  "
                                   : automatic(index) ? ""
                                                      : "#" + std::to_string(index) + "  ";
        const float wide = put_text(nullptr, 19.0f * unit, 0, 0, 0, 0, number) +
                           put_text(nullptr, 19.0f * unit, 0, 0, 0, 0, slot.header.area, false, area_font);
        const float text = 19.0f * unit * std::min(1.0f, (width - 4.0f * unit) / wide);
        const float at = name_x + put_text(list, text, name_x, under, 0, kGold, number);
        put_text(list, text, at, under, 0, chosen ? kGold : kWhite, slot.header.area, false, area_font);
    }
    if (slot.kind == Kind::Filled) {
        put_text(list, 15.0f * unit, name_x, under + 22.0f * unit, 0, kDim, time_text(slot.header.time));
    }
}

void draw_screen() {
    const ImGuiIO &io = ImGui::GetIO();
    const ImVec2 size = io.DisplaySize;
    const float unit = std::min(size.y / 720.0f, size.x / (screen.automatic ? 1130.0f : 860.0f));
    const float center = size.x * 0.5f;
    const float apart = 26.0f * unit; /* of the automatic slots, on top of the gap */
    const float width = 240.0f * unit, height = 138.0f * unit, gap_x = 26.0f * unit, gap_y = 50.0f * unit;
    const float left = center - (width * kColumns + gap_x * (kColumns - 1) +
                                 (screen.automatic ? width + gap_x + apart : 0.0f)) * 0.5f;
    const float top = size.y * 0.5f - 262.0f * unit;
    const ImVec2 pointer(screen.x * size.x, screen.y * size.y);

    ImGui::SetNextWindowPos(ImVec2(0, 0));
    ImGui::SetNextWindowSize(size);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
    ImGui::Begin("Save states", nullptr,
                 ImGuiWindowFlags_NoInputs | ImGuiWindowFlags_NoNav | ImGuiWindowFlags_NoDecoration |
                     ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoFocusOnAppearing |
                     ImGuiWindowFlags_NoBackground);
    ImDrawList *list = ImGui::GetWindowDrawList();
    hold_picture_draw(list, size, IM_COL32(6, 12, 28, 165));

    put_text(list, 38.0f * unit, center, top - 76.0f * unit, 0.5f, kGold, "Save states", true);
    /* Clear of the automatic slots' heading, whichever the font. */
    const char *const warning = "They stop loading when the game is updated. Keep saving in the game too.";
    const float warning_size =
        20.0f * unit * std::min(1.0f, 640.0f * unit / put_text(nullptr, 20.0f * unit, 0, 0, 0, 0, warning));
    put_text(list, warning_size, center, top - 33.0f * unit, 0.5f, kWhite, warning);
    if (screen.automatic) {
        const float x = left + float(kColumns) * (width + gap_x) + apart;
        list->AddLine(ImVec2(x - (gap_x + apart) * 0.5f, top), ImVec2(x - (gap_x + apart) * 0.5f, top + 3.0f * height + 2.6f * gap_y),
                      IM_COL32(120, 130, 150, 110), 1.5f * unit);
        put_text(list, 19.0f * unit, x + width * 0.5f, top - 27.0f * unit, 0.5f, kGold, "Automatic");
    }
    for (int place = 0; place < (screen.automatic ? kSlots : kOwn); place++) {
        const bool own = place < kOwn;
        const int i = own ? place : newest_first[place - kOwn];
        const int column = own ? place % kColumns : kColumns, row = own ? place / kColumns : place - kOwn;
        const float x = left + float(column) * (width + gap_x) + (own ? 0.0f : apart), y = top + float(row) * (height + gap_y);
        if (screen.pointed && screen.ask == Screen::Ask::Nothing && pointer.x >= x && pointer.x < x + width &&
            pointer.y >= y && pointer.y < y + height) {
            screen.pointed = false;
            if (screen.chosen == i) {
                screen.keys |= slots[i].kind == Kind::Filled ? PAD_BUTTON_A : PAD_BUTTON_X;
            }
            screen.chosen = i;
            screen.say.clear();
        }
        draw_slot(list, i, x, y, width, height, unit);
    }

    const float foot = top + 3.0f * height + 3.0f * gap_y;
    if (!screen.say.empty()) {
        put_text(list, 21.0f * unit, center, foot - 6.0f * unit, 0.5f, kWhite, screen.say);
    }
    if (screen.ask == Screen::Ask::Nothing) {
        std::vector<Hint> hints;
        if (slots[screen.chosen].kind == Kind::Filled && skies_state_refusal(&slots[screen.chosen].header) == nullptr) {
            hints.push_back({PAD_BUTTON_A, "A", "Enter", "Load"});
        }
        if (!automatic(screen.chosen)) {
            hints.push_back({PAD_BUTTON_X, "X", "S", "Save here"});
        }
        if (slots[screen.chosen].kind != Kind::Empty) {
            hints.push_back({PAD_BUTTON_Y, "Y", "Delete", "Delete"});
        }
        hints.push_back({PAD_BUTTON_B, "B", "Esc", "Back to the game"});
        put_hints(list, unit, center, foot + 26.0f * unit, hints, pointer);
    } else {
        const ImVec2 middle(center, size.y * 0.5f), half(250.0f * unit, 72.0f * unit);
        const std::string name = screen.chosen == 0         ? "the quick slot"
                                 : automatic(screen.chosen) ? "this automatic slot"
                                                            : slot_name(screen.chosen);
        list->AddRectFilled(ImVec2(0, 0), size, IM_COL32(0, 0, 0, 120));
        list->AddRectFilled(ImVec2(middle.x - half.x, middle.y - half.y), ImVec2(middle.x + half.x, middle.y + half.y),
                            IM_COL32(14, 22, 44, 250), 10.0f * unit);
        list->AddRect(ImVec2(middle.x - half.x, middle.y - half.y), ImVec2(middle.x + half.x, middle.y + half.y), kGold,
                      10.0f * unit, 0, 2.0f * unit);
        put_text(list, 25.0f * unit, center, middle.y - 46.0f * unit, 0.5f, kWhite,
                 (screen.ask == Screen::Ask::Replace ? "Replace what is in " : "Delete what is in ") + name + "?");
        put_hints(list, unit, center, middle.y + 16.0f * unit,
                  {{PAD_BUTTON_A, "A", "Enter", screen.ask == Screen::Ask::Replace ? "Replace" : "Delete"},
                   {PAD_BUTTON_B, "B", "Esc", "Keep it"}},
                  pointer);
    }
    screen.pointed = false; /* on nothing */
    ImGui::End();
    ImGui::PopStyleVar(2);
}

/* --- the screen's input --- */

/* The next step of a run without hands: each move is held for 3 frames and followed by 12 with
 * nothing pressed. l r u d a b x y press what they say; a dot only waits, half a second. */
uint16_t script_buttons() {
    static const struct {
        char move;
        uint16_t button;
    } Moves[] = {{'l', PAD_BUTTON_LEFT}, {'r', PAD_BUTTON_RIGHT}, {'u', PAD_BUTTON_UP}, {'d', PAD_BUTTON_DOWN},
                 {'a', PAD_BUTTON_A},    {'b', PAD_BUTTON_B},     {'x', PAD_BUTTON_X},  {'y', PAD_BUTTON_Y}};
    if (screen.script_at >= script.size()) {
        return ++screen.script_frames < 120 ? 0 : PAD_BUTTON_B; /* played out and still open */
    }
    const char move = script[screen.script_at];
    uint16_t buttons = 0;
    for (const auto &known : Moves) {
        if (known.move == move && screen.script_frames < 3) {
            buttons = known.button;
        }
    }
    if (++screen.script_frames >= (move == '.' ? 30 : 15)) {
        screen.script_frames = 0;
        screen.script_at++;
    }
    return buttons;
}

/* What was newly pressed: the pad with the touch controls on it, the keyboard and the pointer. */
uint16_t read_presses() {
    PADStatus pads[PAD_MAX_CONTROLLERS];
    memset(pads, 0, sizeof(pads));
    if (script.empty()) {
        PADRead(pads);
        skies_touch_pad(&pads[0]);
    } else {
        pads[0].button = script_buttons();
    }
    uint16_t buttons = pads[0].button;
    buttons |= pads[0].stickY > kStickStep ? PAD_BUTTON_UP : pads[0].stickY < -kStickStep ? PAD_BUTTON_DOWN : 0;
    buttons |= pads[0].stickX > kStickStep ? PAD_BUTTON_RIGHT : pads[0].stickX < -kStickStep ? PAD_BUTTON_LEFT : 0;
    uint16_t pressed = buttons & ~screen.held;
    screen.held = buttons;
    if (pressed != 0) {
        screen.keyboard = false;
    }
    if ((buttons & kCombo) == kCombo && (pressed & kCombo) != 0) {
        pressed = PAD_BUTTON_B; /* the combo that opened it closes it */
    }
    pressed |= screen.keys;
    screen.keys = 0;
    return pressed;
}

/* Saves to the chosen slot and says how it went. */
void save_chosen() {
    const bool saved = save_to(screen.chosen);
    screen.say = saved ? "Saved to " + (screen.chosen == 0 ? std::string("the quick slot") : slot_name(screen.chosen))
                       : "Could not save";
}

/* One frame's presses. Returns whether a state was loaded. */
bool act(uint16_t pressed) {
    Slot &slot = slots[screen.chosen];
    if (pressed == 0) {
        return false;
    }
    if (screen.ask != Screen::Ask::Nothing) {
        const Screen::Ask asked = screen.ask;
        if (pressed & PAD_BUTTON_B) {
            screen.ask = Screen::Ask::Nothing;
        } else if (pressed & PAD_BUTTON_A) {
            screen.ask = Screen::Ask::Nothing;
            if (asked == Screen::Ask::Replace) {
                save_chosen();
            } else {
                delete_slot(screen.chosen);
                screen.say = "Deleted";
            }
        }
        return false;
    }
    screen.say.clear();
    if (pressed & PAD_BUTTON_B) {
        screen.open = false;
    } else if (pressed & PAD_BUTTON_A) {
        const char *problem = load_from(screen.chosen);
        if (problem == nullptr) {
            screen.open = false;
            skies_save_state_notice("Loaded");
            return true;
        }
        screen.say = problem;
    } else if (pressed & PAD_BUTTON_X) {
        if (automatic(screen.chosen)) {
            screen.say = "The game fills these by itself";
        } else if (slot.kind == Kind::Empty) {
            save_chosen();
        } else {
            screen.ask = Screen::Ask::Replace;
        }
    } else if (pressed & PAD_BUTTON_Y) {
        if (slot.kind != Kind::Empty) {
            screen.ask = Screen::Ask::Delete;
        }
    } else {
        const int columns = kColumns + screen.automatic;
        int column = screen.chosen % kColumns, row = screen.chosen / kColumns;
        if (automatic(screen.chosen)) {
            column = kColumns;
            row = int(std::find(std::begin(newest_first), std::end(newest_first), screen.chosen) - newest_first);
        }
        column += (pressed & PAD_BUTTON_RIGHT) ? 1 : (pressed & PAD_BUTTON_LEFT) ? columns - 1 : 0;
        row += (pressed & PAD_BUTTON_DOWN) ? 1 : (pressed & PAD_BUTTON_UP) ? kRows - 1 : 0;
        column %= columns;
        row %= kRows;
        screen.chosen = column == kColumns ? newest_first[row] : row * kColumns + column;
    }
    return false;
}

/*
 * show_slots (port; save states).
 * Game: none; the top of the main loop, with the next tick's frame open and nothing drawn in it.
 * In: the picture of the game, when there is one.
 * Out: whether a state was loaded.
 * Side effects: holds the game while every display frame shows the slots and reads the pad, the
 *   keyboard and the pointer, until the player loads a state or goes back. Then begins the open
 *   tick again (skies_vi_restart_tick), with the retrace clock from now.
 * Confirmed: the development notes, "The screen of slots".
 */
bool show_slots() {
    bool loaded = false;
    const unsigned int frame = skies_vi_frames();

    skies_log(SKIES_LOG_INFO, MODULE, "frame %u: the slots open", frame);
    screen.open = true;
    sort_automatic();
    screen.automatic = skies_auto_save_enabled() || slots[newest_first[0]].kind == Kind::Filled;
    if (automatic(screen.chosen)) {
        screen.chosen = screen.automatic ? newest_first[0] : 0; /* they have moved since */
    }
    screen.ask = Screen::Ask::Nothing;
    screen.say.clear();
    screen.held = script.empty() ? 0xFFFF : 0; /* what the player holds as it opens is no press */
    screen.keys = 0;
    screen.pointed = false;
    screen.script_at = 0;
    screen.script_frames = 0;

    HoldPage page;
    page.draw = draw_screen;
    page.step = [&loaded] {
        loaded = act(read_presses());
        return screen.open;
    };
    hold_game(page);

    draining = script.empty();
    script.clear();
    if (!loaded) {
        hold_resume();
    }
    skies_log(SKIES_LOG_INFO, MODULE, "frame %u: the slots close%s", frame, loaded ? ", a state loaded" : "");
    return loaded;
}

} // namespace

extern "C" {

void skies_save_states_enable(int on) { enabled = on != 0; }

void skies_state_slots_script(const char *moves) {
    script = moves;
    want = Want::Slots;
    waited = 0;
}

/*
 * skies_save_state_pad (port; save states).
 * Game: none; called by PADRead with controller 1 as the game would see it.
 * In: controller 1.
 * Out: 1 while the slots have the controller (just asked for, or closed with buttons still held).
 * Side effects: L + R + X, newly held, asks for the screen of slots.
 * Confirmed: the development notes, "The screen of slots".
 */
int skies_save_state_pad(const PADStatus *pad) {
    const unsigned int frame = skies_vi_frames();
    const bool held = (pad->button & kCombo) == kCombo;
    if (off()) {
        return 0;
    }
    if (frame != last_pad_frame) {
        last_pad_frame = frame;
        if (held && !combo_was_held && !draining && want == Want::Nothing && !skies_cheat_menu_open() &&
            !skies_photo_capturing()) {
            want = Want::Slots;
            waited = 0;
            draining = true;
        }
        combo_was_held = held;
        if (draining && want == Want::Nothing && pad->button == 0 && abs(pad->stickX) <= kStickStep &&
            abs(pad->stickY) <= kStickStep && pad->triggerLeft <= kTriggerDead && pad->triggerRight <= kTriggerDead) {
            draining = false;
        }
    }
    return draining;
}

/* Window events: F5, F6 and F8 while the game runs, unless the player gave them to the pad; the
 * keyboard, the mouse and a finger while the slots show. */
void skies_save_state_event(const SDL_Event *event) {
    if (off()) {
        return;
    }
    if (screen.open) {
        static const struct {
            SDL_Scancode key;
            uint16_t button;
        } Keys[] = {{SDL_SCANCODE_LEFT, PAD_BUTTON_LEFT},   {SDL_SCANCODE_RIGHT, PAD_BUTTON_RIGHT},
                    {SDL_SCANCODE_UP, PAD_BUTTON_UP},       {SDL_SCANCODE_DOWN, PAD_BUTTON_DOWN},
                    {SDL_SCANCODE_RETURN, PAD_BUTTON_A},    {SDL_SCANCODE_KP_ENTER, PAD_BUTTON_A},
                    {SDL_SCANCODE_S, PAD_BUTTON_X},         {SDL_SCANCODE_DELETE, PAD_BUTTON_Y},
                    {SDL_SCANCODE_BACKSPACE, PAD_BUTTON_Y}, {SDL_SCANCODE_ESCAPE, PAD_BUTTON_B},
                    {SDL_SCANCODE_F6, PAD_BUTTON_B},        {SDL_SCANCODE_AC_BACK, PAD_BUTTON_B}};
        if (event->type == SDL_EVENT_KEY_DOWN) {
            for (const auto &known : Keys) {
                if (known.key == event->key.scancode) {
                    screen.keys |= known.button;
                    screen.keyboard = known.key != SDL_SCANCODE_AC_BACK;
                }
            }
        } else if (event->type == SDL_EVENT_MOUSE_BUTTON_DOWN && event->button.button == SDL_BUTTON_LEFT) {
            int width = 1, height = 1;
            SDL_GetWindowSize(aurora_get_window(), &width, &height);
            screen.x = event->button.x / float(std::max(width, 1));
            screen.y = event->button.y / float(std::max(height, 1));
            screen.pointed = true;
        } else if (event->type == SDL_EVENT_FINGER_DOWN) {
            screen.x = event->tfinger.x;
            screen.y = event->tfinger.y;
            screen.pointed = true;
            screen.keyboard = false; /* the touch controls have the pad's buttons */
        }
        return;
    }
    if (event->type != SDL_EVENT_KEY_DOWN || event->key.repeat || want != Want::Nothing) {
        return;
    }
    const SDL_Scancode key = event->key.scancode;
    if ((key != SDL_SCANCODE_F5 && key != SDL_SCANCODE_F6 && key != SDL_SCANCODE_F8) || skies_controls_key_bound(key)) {
        return;
    }
    want = key == SDL_SCANCODE_F5 ? Want::Save : key == SDL_SCANCODE_F6 ? Want::Slots : Want::Load;
    screen.keyboard = true;
    waited = 0;
}

void skies_state_slots_read(void) {
    if (enabled) {
        read_slots();
    }
}

void skies_state_slots_automatic_soon(void) {
    if (enabled) {
        skies_state_room_prepare();
    }
}

int skies_state_slots_automatic(void) {
    if (!enabled || want != Want::Nothing) {
        return 0;
    }
    automatic_wanted = true;
    waited = 0;
    return 1;
}

int skies_state_slots_poll(void) {
    if (write_failed.exchange(false)) {
        skies_save_state_notice("The state could not be written to disk");
    }
    if (want != Want::Nothing) {
        automatic_wanted = false;
    } else if (!automatic_wanted) {
        return 0;
    }
    read_slots();
    if (const char *blocked = skies_state_blocked()) {
        if (automatic_wanted) { /* a menu came up meanwhile; the next one will do */
            automatic_wanted = false;
            hold_picture_done();
            return 0;
        }
        skies_log(SKIES_LOG_WARNING, MODULE, "frame %u: left out: %s", skies_vi_frames(), blocked);
        skies_save_state_notice(blocked);
        script.clear();
        want = Want::Nothing;
        return 0;
    }
    if (want == Want::Load) {
        want = Want::Nothing;
        const char *problem = load_from(0);
        skies_save_state_notice(problem == nullptr ? "Loaded" : problem);
        return problem == nullptr;
    }
    /* Asked for at the first look, then waited for while the game runs on. */
    if (waited++ == 0) {
        hold_picture_ask();
        if (want != Want::Slots) { /* the screen holds the game anyway */
            skies_state_room_prepare();
        }
    }
    if (hold_picture_waiting() && waited < kHoldPictureWait) {
        return 0;
    }
    bool loaded = false;
    if (automatic_wanted) {
        automatic_wanted = false;
        if (save_to(automatic_next())) {
            skies_save_state_notice("Autosaved");
        }
    } else if (want == Want::Save) {
        /* F5 can be all a player ever uses, so the first one after each start says what a state is not. */
        static bool warned;
        if (!save_to(0)) {
            skies_save_state_notice("Could not save");
        } else if (warned) {
            skies_save_state_notice("Saved");
        } else {
            warned = true;
            skies_save_state_notice_for("Saved. An update will stop it loading: save in the game too", 5.0f);
        }
    } else {
        loaded = show_slots();
    }
    want = Want::Nothing;
    hold_picture_done();
    return loaded;
}

/*
 * skies_state_slots_finish (port; from skies_exit and skies_restart, src/host/log.c).
 * Game: none.
 * In: none.
 * Out: none.
 * Side effects: waits until the state being written is in its file. Before the graphics shut down, which could still fail, and
 *   before a restart, which would end the thread that writes: the old file would stay and the new state be lost.
 * Confirmed: on the Mac (2026-12-31), states taken 2 and 7 frames before a quit and just before a soft reset were
 *   complete and loaded in a new process. The loss itself was read from code: the build before kept them too, by timing.
 */
void skies_state_slots_finish(void) { finish_writing(); }

} // extern "C"
