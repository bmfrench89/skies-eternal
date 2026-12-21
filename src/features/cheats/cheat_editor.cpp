/*
 * The cheats menu's Items and Party pages (docs/cheats.md, "Items and party"), opened from
 * the Tools page. Players asked for a cheats menu that gives items and edits the inventory
 * and the party; the game was never made to have those changed under it, so the first
 * time either page opens in a run it shows a warning first, and A must be pressed on it.
 *
 * Items: the kind (weapons, armor, accessories, items, key items, the ship's cannons,
 * accessories and items), the item (every record of the kind with a name, in id order),
 * how many the party holds, and the party's gold. Left and Right change a line and repeat
 * while held; A gives one more of the item (on the Held line, as many as the game holds,
 * 99) or 10,000 gold.
 *
 * Party: the six characters, each in or out of the party, and a line that heals the party.
 * A puts a character in or takes them out (never a fifth, never the last), Right gives a
 * character their next level.
 *
 * A change is queued when it is pressed and made at the VI frame boundary
 * (cheat_editor_frame, from skies_cheat_menu_frame), between two of the game's frames, by
 * the game's own functions (game_edit.c). It is made only where skies_edit_blocked finds
 * nothing in the way (a battle, a ship battle, the game's menu, a shop); otherwise the page
 * says why and nothing changes. Each change is logged (skies::menu), and the pages read
 * controller 1 as the rest of the menu does, so a recorded session replays them.
 */

#include "cheat_editor.h"

#include <aurora/imgui.h>
#include <dolphin/pad.h>

#include <cstdio>
#include <string>
#include <vector>

#define MODULE "skies::menu"

extern "C" {
#include "platform.h"
#include "../language/language.h"
}

ImFont *skies_dialogue_log_japanese_font();

namespace {

constexpr int kMembers = 6;
constexpr int kRepeatAfter = 18; /* frames a Left or Right is held before it repeats */
constexpr int kRepeatEvery = 3;
constexpr int kMostHeld = 99;
constexpr int kGoldStep = 1000;
constexpr int kGoldGift = 10000;
constexpr float kMenuFontScale = 1.6f; /* the menu's text size (skies_cheat_menu_draw) */
const char *const kMemberNames[kMembers] = {"Vyse", "Aika", "Fina", "Drachma", "Enrique", "Gilder"};

enum ItemLine { kKind, kItem, kHeld, kGold, kItemLines };
constexpr int kHealLine = kMembers;
constexpr int kPartyLines = kMembers + 1;

enum Change { kGive, kSetHeld, kAddGold, kJoin, kLeave, kLevelUp, kHeal };
struct Pending {
    Change change;
    int a;     /* the item id, the member, or the gold */
    int b;     /* how many */
    int kind;  /* the item's kind */
};

bool warned;  /* the warning has been read this run */
bool warning; /* it is showing */
int page = kCheatEditorItems;
int item_line = kItem;
int kind = 3; /* Items, the kind a player wants first */
int item_index[SKIES_EDIT_KINDS];
int party_line;
std::vector<int> ids[SKIES_EDIT_KINDS];
std::vector<std::string> names[SKIES_EDIT_KINDS];
bool listed;
std::vector<Pending> pending;
std::string notice;
int held_frames;

std::string utf8(const char *text) {
    char out[96];
    skies_game_text_utf8(text, out, sizeof(out));
    return out;
}

/* Every named record of each kind; the names are the language's, so this waits for the
 * first use, by when the retail data and the language are loaded. */
void list_items() {
    if (listed) {
        return;
    }
    listed = true;
    for (int k = 0; k < SKIES_EDIT_KINDS; k++) {
        const int first = skies_edit_kind_first(k);
        for (int id = first; id < first + skies_edit_kind_count(k); id++) {
            const char *name = skies_edit_item_name(k, id);
            if (name == nullptr) {
                continue;
            }
            std::string shown = utf8(name);
            if (!shown.empty()) {
                ids[k].push_back(id);
                names[k].push_back(shown);
            }
        }
    }
}

int current_id() {
    return ids[kind].empty() ? -1 : ids[kind][item_index[kind]];
}

std::string member_name(int member) {
    std::string name = utf8(skies_edit_member_name(member));
    return name.empty() ? kMemberNames[member] : name;
}

void queue(Change change, int a, int b) {
    pending.push_back({change, a, b, kind});
}

int step(int value, int count, int by) {
    return count == 0 ? 0 : (value + by % count + count) % count;
}

/* Left/Right as pressed, then again every few frames while held: -1, 1 or 0. */
int sideways(uint16_t pressed, uint16_t held) {
    if (pressed & PAD_BUTTON_LEFT) {
        held_frames = 0;
        return -1;
    }
    if (pressed & PAD_BUTTON_RIGHT) {
        held_frames = 0;
        return 1;
    }
    if ((held & (PAD_BUTTON_LEFT | PAD_BUTTON_RIGHT)) == 0) {
        held_frames = 0;
        return 0;
    }
    held_frames++;
    if (held_frames >= kRepeatAfter && (held_frames - kRepeatAfter) % kRepeatEvery == 0) {
        return (held & PAD_BUTTON_LEFT) ? -1 : 1;
    }
    return 0;
}

void items_press(uint16_t pressed, uint16_t held) {
    if (pressed & PAD_BUTTON_UP) {
        item_line = step(item_line, kItemLines, -1);
        return;
    }
    if (pressed & PAD_BUTTON_DOWN) {
        item_line = step(item_line, kItemLines, 1);
        return;
    }
    const int by = sideways(pressed, held);
    const int id = current_id();
    switch (item_line) {
    case kKind:
        if (by != 0 || (pressed & PAD_BUTTON_A)) {
            kind = step(kind, SKIES_EDIT_KINDS, by != 0 ? by : 1);
        }
        break;
    case kItem:
        if (by != 0) {
            item_index[kind] = step(item_index[kind], (int)ids[kind].size(), by);
        } else if ((pressed & PAD_BUTTON_A) && id >= 0) {
            queue(kGive, id, 1);
        }
        break;
    case kHeld:
        if (id < 0) {
            break;
        }
        if (by != 0) {
            queue(kGive, id, by);
        } else if (pressed & PAD_BUTTON_A) {
            queue(kSetHeld, id, kMostHeld);
        }
        break;
    case kGold:
        if (by != 0) {
            queue(kAddGold, by * kGoldStep, 0);
        } else if (pressed & PAD_BUTTON_A) {
            queue(kAddGold, kGoldGift, 0);
        }
        break;
    }
}

void party_press(uint16_t pressed) {
    if (pressed & PAD_BUTTON_UP) {
        party_line = step(party_line, kPartyLines, -1);
    } else if (pressed & PAD_BUTTON_DOWN) {
        party_line = step(party_line, kPartyLines, 1);
    } else if (party_line == kHealLine) {
        if (pressed & PAD_BUTTON_A) {
            queue(kHeal, 0, 0);
        }
    } else if (pressed & PAD_BUTTON_A) {
        queue(skies_edit_member_in_party(party_line) ? kLeave : kJoin, party_line, 0);
    } else if (pressed & PAD_BUTTON_RIGHT) {
        queue(kLevelUp, party_line, 0);
    }
}

/* Makes one queued change, by the game's functions, and says what it did. */
void make(const Pending &change, unsigned int frame) {
    char text[160];
    switch (change.change) {
    case kGive:
    case kSetHeld: {
        const int k = change.kind;
        const int before = skies_edit_item_held(change.a);
        const int asked = change.change == kGive ? before + change.b : change.b;
        const int after = skies_edit_item_set(k, change.a, asked);
        const std::string name = utf8(skies_edit_item_name(k, change.a));
        if (after == before) {
            std::snprintf(text, sizeof text, "%s: %s", name.c_str(),
                          asked > before ? (before >= kMostHeld ? "99 is the most the party holds"
                                                                : "no room left for another kind of these")
                                         : "the party is using the rest");
        } else {
            std::snprintf(text, sizeof text, "%s: %d held (was %d)", name.c_str(), after, before);
        }
        break;
    }
    case kAddGold: {
        const int before = skies_edit_gold();
        skies_edit_gold_set(before + change.a);
        std::snprintf(text, sizeof text, "Gold: %d (was %d)", skies_edit_gold(), before);
        break;
    }
    case kJoin:
        if (skies_edit_member_join(change.a)) {
            std::snprintf(text, sizeof text, "%s joins the party", member_name(change.a).c_str());
        } else {
            std::snprintf(text, sizeof text, "%s can't join: the party has four already",
                          member_name(change.a).c_str());
        }
        break;
    case kLeave:
        if (skies_edit_member_leave(change.a)) {
            std::snprintf(text, sizeof text, "%s leaves the party", member_name(change.a).c_str());
        } else {
            std::snprintf(text, sizeof text, "%s stays: the party needs someone", member_name(change.a).c_str());
        }
        break;
    case kLevelUp: {
        const int before = skies_edit_member_level(change.a);
        const int after = skies_edit_member_level_up(change.a);
        if (after == before) {
            std::snprintf(text, sizeof text, "%s is at the top level", member_name(change.a).c_str());
        } else {
            std::snprintf(text, sizeof text, "%s: level %d (was %d)", member_name(change.a).c_str(), after, before);
        }
        break;
    }
    case kHeal:
        skies_edit_party_heal();
        std::snprintf(text, sizeof text, "The party's HP and MP are full");
        break;
    }
    notice = text;
    skies_log(SKIES_LOG_INFO, MODULE, "frame %u: %s", frame, text);
}

void line(bool chosen, const ImVec4 &on, const ImVec4 &off, const char *label, const std::string &value) {
    ImGui::TextColored(chosen ? on : off, "%s %-10s %s", chosen ? ">" : " ", label, value.c_str());
}

} // namespace

void cheat_editor_open(int which) {
    page = which;
    warning = !warned;
    held_frames = 0;
    notice.clear(); /* the other page's last change is not this page's */
}

bool cheat_editor_press(uint16_t pressed, uint16_t held, unsigned int frame) {
    if (warning) {
        if (pressed & PAD_BUTTON_A) {
            warning = false;
            warned = true;
            skies_log(SKIES_LOG_INFO, MODULE, "frame %u: the warning on changing items and the party is read",
                      frame);
        }
        return !(pressed & (PAD_BUTTON_B | PAD_BUTTON_Y));
    }
    if (pressed & (PAD_BUTTON_B | PAD_BUTTON_Y)) {
        return false;
    }
    list_items();
    if (page == kCheatEditorItems) {
        items_press(pressed, held);
    } else {
        party_press(pressed);
    }
    return true;
}

void cheat_editor_frame() {
    if (pending.empty()) {
        return;
    }
    const unsigned int frame = skies_vi_frames();
    if (const char *blocked = skies_edit_blocked()) {
        notice = std::string(blocked) + ": nothing was changed";
        skies_log(SKIES_LOG_INFO, MODULE, "frame %u: %zu change(s) left undone: %s", frame, pending.size(), blocked);
    } else {
        for (const Pending &change : pending) {
            make(change, frame);
        }
    }
    pending.clear();
}

void cheat_editor_draw(const ImVec4 &chosen, const ImVec4 &plain) {
    const ImVec4 warm(1.0f, 0.55f, 0.35f, 1.0f);
    if (warning) {
        ImGui::TextColored(warm, "Changing items and the party");
        ImGui::Spacing();
        ImGui::TextUnformatted("The game was never made to have these changed under it.");
        ImGui::TextUnformatted("A key item or a party member the story doesn't expect can");
        ImGui::TextUnformatted("stop a scene, break an event or lock you out of the rest of");
        ImGui::TextUnformatted("the game, and a save made afterwards keeps the damage.");
        ImGui::TextUnformatted("Keep a save from before you change anything.");
        ImGui::Separator();
        ImGui::TextDisabled("A I understand   B back");
        return;
    }
    list_items();
    const char *blocked = skies_edit_blocked();
    /* The game's Japanese names need the log's font; the menu's own text is ASCII, which
     * that font has too. */
    ImFont *font = skies_language_japanese() ? skies_dialogue_log_japanese_font() : nullptr;
    if (font != nullptr) {
        const ImFont *menu = ImGui::GetFont();
        const float size = menu->FontSize * menu->Scale * kMenuFontScale;
        ImGui::PushFont(font);
        ImGui::SetWindowFontScale(size / (font->FontSize * font->Scale));
    }
    char value[128];
    if (page == kCheatEditorItems) {
        ImGui::TextDisabled("Items");
        const int id = current_id();
        line(item_line == kKind, chosen, plain, "Kind", std::string("< ") + skies_edit_kind_name(kind) + " >");
        line(item_line == kItem, chosen, plain, "Item",
             id < 0 ? std::string("(none)") : "< " + names[kind][item_index[kind]] + " >");
        if (id >= 0) {
            const int in_use = skies_edit_item_in_use(kind, id);
            std::snprintf(value, sizeof value, "< %d >%s", skies_edit_item_held(id),
                          in_use > 0 ? (kind == 5 || kind == 6 ? "  (fitted to the ship)" : "  (worn)") : "");
        } else {
            std::snprintf(value, sizeof value, "-");
        }
        line(item_line == kHeld, chosen, plain, "Held", value);
        std::snprintf(value, sizeof value, "< %d >", skies_edit_gold());
        line(item_line == kGold, chosen, plain, "Gold", value);
    } else {
        ImGui::TextDisabled("Party");
        for (int member = 0; member < kMembers; member++) {
            std::snprintf(value, sizeof value, "Lv %-3d %s", skies_edit_member_level(member),
                          skies_edit_member_in_party(member) ? "In the party" : "-");
            const bool on = party_line == member;
            ImGui::TextColored(on ? chosen : plain, "%s %-10s %s", on ? ">" : " ", member_name(member).c_str(), value);
        }
        ImGui::TextColored(party_line == kHealLine ? chosen : plain, "%s Heal the party (HP and MP)",
                           party_line == kHealLine ? ">" : " ");
    }
    if (font != nullptr) {
        ImGui::PopFont();
        ImGui::SetWindowFontScale(kMenuFontScale);
    }
    ImGui::Separator();
    if (blocked != nullptr) {
        ImGui::TextColored(warm, "%s", blocked);
    } else if (!notice.empty()) {
        ImGui::TextColored(plain, "%s", notice.c_str());
    }
    if (page == kCheatEditorItems) {
        ImGui::TextDisabled(item_line == kGold   ? "Left/Right 1,000   A +10,000   B back"
                            : item_line == kHeld ? "Left/Right one   A fill to 99   B back"
                            : item_line == kItem ? "Left/Right choose   A give one   B back"
                                                 : "Left/Right kind   Up/Down choose   B back");
    } else {
        ImGui::TextDisabled(party_line == kHealLine ? "A heal   B back" : "A join or leave   Right level up   B back");
    }
}
