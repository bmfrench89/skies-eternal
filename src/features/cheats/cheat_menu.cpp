/*
 * The cheats menu (decision 0020; docs/cheats.md, "The cheats menu"): L + R + Start
 * on controller 1 opens a small overlay over the game; the D-pad or the stick moves
 * between its lines, A changes one, and B or L + R + Start again closes it. While it
 * is open the game sees controller 1 released, so nothing pressed in it reaches the
 * game, and after it closes the game gets the controller back once everything is let
 * go.
 *
 * The menu reads controller 1 as the game would have (after --replay-pad, --press and
 * the autopilot, and after --record-pad has written it), so a recorded session replays
 * its menu use exactly, toggles included, as long as the replay starts the menu in the
 * same state (--no-encounters, which tools/run/play.sh saves in argsN.txt).
 *
 * X turns to a second page, the rates (rates.c, docs/cheats.md "Rates"): random battles on
 * foot and on the world map, EXP, gold and magic EXP, each stepped through its presets with
 * Left and Right (A steps up and wraps round). The first page keeps its two lines and its
 * Up/Down wrapping as they were, so a session recorded before the second page existed
 * replays the same; nothing on the first page ever read X, Left or Right.
 *
 * Y turns to the Tools page (docs/photo-mode.md, decision 0053): photo mode, a screenshot, and the
 * field of view (--field-of-view, docs/camera-control.md), Left and Right in 5% steps. Y or X
 * turns back. Nothing read Y in the menu before, so a session recorded earlier replays the same.
 * Photo mode and the screenshot do nothing while a --replay-pad file plays (an unattended
 * replay would hold in photo mode with no one to close it).
 *
 * The Tools page's last two lines open the Items and Party pages (cheat_editor.cpp, docs/cheats.md
 * "Items and party"): give items, set how many are held and the gold, put characters in the party
 * or take them out, level them up and heal them, behind a warning the first time in a run. B or
 * Y goes back to the Tools page from them. The two lines come after the old three, so Down from
 * the first line goes where it went; only Up from the first line, which wrapped round to the
 * field of view, now lands on the Party line.
 *
 * The first page's last line, Quit game, ends the session the way closing the window does, for
 * players with a controller and a full screen and no close button to press (docs/cheats.md
 * "Quit game"). It asks first, with Keep playing chosen. The quit itself waits for the frame to
 * finish (skies_vi_poll_events asks skies_cheat_menu_quits), and for a save being written. The
 * line changes where Up and Down wrap on the first page, so a recording says it was made with it
 * ("# cheats-menu quit", src/sdk/pad.c), and a replay of an older one leaves it out.
 *
 * Above it, in a game the launcher started, Options... opens the launcher's options over the
 * stopped game (src/features/options, docs/launcher.md "In the game"). A recording says it was made
 * with that line too ("# cheats-menu options"), and in a replay choosing it only closes the menu:
 * the changes made there are in the recording.
 *
 * Random battles: encounter_scheduler_step, the encounter scheduler, returns at once while bit 2 of
 * the event flag word event_flag_bits + 0x80 is set; nothing else reads that bit and
 * field_script_scene_teardown clears it (tools/routes/no-encounters.cheat). Once either toggle has been
 * turned off, the menu owns the bit: at each VI frame boundary it sets it where
 * encounters are off for the current route (99 is the world map, every other route is
 * on foot) and clears it where they are on. Until then the bit is left alone, so a run
 * that never uses the menu plays as retail does, and a --cheat file's write still works.
 */

#include "cheat_editor.h"
#include "../options/options.h"

#include <aurora/imgui.h>
#include <dolphin/pad.h>

#include <cstdint>

#define MODULE "skies::menu"

extern "C" {
#include "platform.h"
extern uint8_t event_flag_bits[]; /* the event flag words */
extern uint8_t party_route[]; /* +0x04: the route */
extern int32_t card_write_in_progress; /* a card write is in progress */
}

namespace {

constexpr uint16_t kCombo = PAD_TRIGGER_L | PAD_TRIGGER_R | PAD_BUTTON_START;
constexpr uint32_t kNoEncounterBit = 2;
constexpr int32_t kWorldMapRoute = 99;
constexpr int8_t kStickStep = 48; /* stick past this counts as a D-pad press */

enum Line { kOnFoot, kWorldMap, kToggleCount, kOptions = kToggleCount, kQuit, kLineCount };
constexpr unsigned int kQuitWaitFrames = 300; /* the longest a quit waits for a save */
enum Page { kBattles, kRates, kTools, kEditor };
constexpr int kRateLines = SKIES_RATE_COUNT;
enum ToolLine { kPhoto, kScreenshot, kFieldOfView, kItemsPage, kPartyPage, kQuickControls, kToolLines };
/* The last line is there only with --quick-controls. */
int tool_lines() { return skies_quick_controls_get() >= 0 ? kToolLines : kQuickControls; }
constexpr int kFovStep = 5;
constexpr int kFovLeast = 70;
constexpr int kFovMost = 150;

bool open;
bool draining; /* closed, but the buttons that closed it are still held */
bool combo_was_held;
uint16_t previous;   /* the buttons last frame, D-pad included from the stick */
unsigned int last_frame = ~0u;
int selected;
int page;
int rate_selected;
int tool_selected;
int page_before_tools;
bool confirming;    /* Quit game was picked, and the menu asks whether to */
bool confirm_quit;  /* the question's chosen line: quit, or keep playing */
bool quitting;      /* the answer was to quit */
unsigned int quit_frame;
bool encounters[kToggleCount] = {true, true};
bool owns_bit;

uint16_t with_stick(const PADStatus *pad) {
    uint16_t buttons = pad->button;
    if (pad->stickY > kStickStep) {
        buttons |= PAD_BUTTON_UP;
    } else if (pad->stickY < -kStickStep) {
        buttons |= PAD_BUTTON_DOWN;
    }
    if (pad->stickX > kStickStep) {
        buttons |= PAD_BUTTON_RIGHT;
    } else if (pad->stickX < -kStickStep) {
        buttons |= PAD_BUTTON_LEFT;
    }
    return buttons;
}

const char *line_name(int line) { return line == kOnFoot ? "random battles on foot" : "random battles on the world map"; }

void toggle(int line, unsigned int frame) {
    encounters[line] = !encounters[line];
    owns_bit = true;
    skies_log(SKIES_LOG_INFO, MODULE, "frame %u: %s %s", frame, line_name(line), encounters[line] ? "on" : "off");
}

/* The first page's lines: a replay has the ones it was recorded with. */
bool has_line(int line) {
    return line == kQuit ? skies_pad_menu_has_quit() != 0 : line != kOptions || skies_pad_menu_has_options() != 0;
}

void move_selected(int step) {
    do {
        selected = (selected + step + kLineCount) % kLineCount;
    } while (!has_line(selected));
}

/* A press while the menu asks whether to quit. */
void confirm_press(uint16_t pressed, unsigned int frame) {
    if (pressed & PAD_BUTTON_B) {
        confirming = false;
    } else if (pressed & (PAD_BUTTON_UP | PAD_BUTTON_DOWN)) {
        confirm_quit = !confirm_quit;
    } else if (pressed & PAD_BUTTON_A) {
        confirming = false;
        if (confirm_quit) {
            quitting = true;
            quit_frame = frame;
            skies_log(SKIES_LOG_INFO, MODULE, "frame %u: quit from the cheats menu", frame);
        }
    }
}

const char *rate_label(int line) {
    switch (line) {
    case SKIES_RATE_ENCOUNTERS:
        return "Battles on foot";
    case SKIES_RATE_WORLD_MAP:
        return "Battles on the world map";
    case SKIES_RATE_EXP:
        return "EXP";
    case SKIES_RATE_GOLD:
        return "Gold";
    default:
        return "Magic EXP";
    }
}

/* A press on the rates page. */
void rates_press(uint16_t pressed, unsigned int frame) {
    int line = rate_selected; /* Up and Down move off it, which changes no rate */
    int before = skies_rate_get(line);

    if (pressed & PAD_BUTTON_UP) {
        rate_selected = (rate_selected + kRateLines - 1) % kRateLines;
    } else if (pressed & PAD_BUTTON_DOWN) {
        rate_selected = (rate_selected + 1) % kRateLines;
    } else if (pressed & PAD_BUTTON_RIGHT) {
        skies_rate_step(rate_selected, 1);
    } else if (pressed & PAD_BUTTON_LEFT) {
        skies_rate_step(rate_selected, -1);
    } else if (pressed & PAD_BUTTON_A) {
        skies_rate_step(rate_selected, 1);
        if (skies_rate_get(rate_selected) == before) { /* at the top: round to the bottom */
            skies_rate_set(rate_selected, 0);
        }
    }
    if (skies_rate_get(line) != before) {
        skies_log(SKIES_LOG_INFO, MODULE, "frame %u: %s %s", frame, skies_rate_name(line),
                  skies_rate_label(skies_rate_get(line)));
    }
}

/* A press on the Tools page. Returns whether the menu closes. */
bool tools_press(uint16_t pressed, unsigned int frame) {
    if ((tool_selected == kItemsPage || tool_selected == kPartyPage) && (pressed & PAD_BUTTON_A)) {
        cheat_editor_open(tool_selected == kItemsPage ? kCheatEditorItems : kCheatEditorParty);
        page = kEditor;
        skies_log(SKIES_LOG_INFO, MODULE, "frame %u: the %s page", frame, tool_selected == kItemsPage ? "Items" : "Party");
        return false;
    }
    if (pressed & PAD_BUTTON_UP) {
        tool_selected = (tool_selected + tool_lines() - 1) % tool_lines();
    } else if (pressed & PAD_BUTTON_DOWN) {
        tool_selected = (tool_selected + 1) % tool_lines();
    } else if (tool_selected == kFieldOfView && (pressed & (PAD_BUTTON_LEFT | PAD_BUTTON_RIGHT | PAD_BUTTON_A))) {
        int fov = skies_field_of_view_get();
        fov += (pressed & PAD_BUTTON_LEFT) ? -kFovStep : kFovStep;
        if (fov > kFovMost) {
            fov = (pressed & PAD_BUTTON_A) ? kFovLeast : kFovMost;
        }
        fov = fov < kFovLeast ? kFovLeast : fov;
        skies_field_of_view_set(fov);
        skies_log(SKIES_LOG_INFO, MODULE, "frame %u: field of view %d%%", frame, fov);
    } else if (tool_selected == kQuickControls) {
        if (pressed & (PAD_BUTTON_LEFT | PAD_BUTTON_RIGHT | PAD_BUTTON_A)) {
            skies_quick_controls_set(!skies_quick_controls_get());
        }
    } else if (pressed & PAD_BUTTON_A) {
        if (skies_pad_replaying()) {
            skies_log(SKIES_LOG_INFO, MODULE, "frame %u: %s left alone while --replay-pad plays", frame,
                      tool_selected == kPhoto ? "photo mode" : "the screenshot");
            return false;
        }
        if (tool_selected == kPhoto) {
            skies_photo_open();
        } else {
            skies_photo_screenshot();
        }
        skies_log(SKIES_LOG_INFO, MODULE, "frame %u: the cheats menu closes for %s", frame,
                  tool_selected == kPhoto ? "photo mode" : "a screenshot");
        return true;
    }
    return false;
}

} // namespace

/* --encounters-from <frame>: both toggles turn on at that frame, as if the menu had
 * been used there, so a replay recorded with random battles off can soak them from a
 * point in the session. */
static unsigned int encounters_from = ~0u;

extern "C" void skies_cheat_menu_encounters_from(unsigned int frame) {
    encounters_from = frame;
}

/* The second screen's Random battles button: both toggles, as the menu sets them. */
extern "C" int skies_cheat_menu_encounters_on(void) {
    return encounters[kOnFoot] || encounters[kWorldMap] ? 1 : 0;
}

extern "C" void skies_cheat_menu_set_encounters(int on) {
    encounters[kOnFoot] = on != 0;
    encounters[kWorldMap] = on != 0;
    owns_bit = true;
    skies_log(SKIES_LOG_INFO, MODULE, "frame %u: random battles %s (the second screen)", skies_vi_frames(),
              on ? "on" : "off");
}

extern "C" void skies_cheat_menu_encounters(int on) {
    encounters[kOnFoot] = on != 0;
    encounters[kWorldMap] = on != 0;
    owns_bit = true;
}

extern "C" int skies_cheat_menu_encounters_get(void) { return encounters[kOnFoot] || encounters[kWorldMap]; }

/* Called from PADRead with controller 1 as the game would see it. Returns 1 when the
 * menu has the controller, and the caller then releases it for the game. */
extern "C" int skies_cheat_menu_pad(const struct PADStatus *pad) {
    unsigned int frame = skies_vi_frames();
    bool held;
    uint16_t buttons;
    uint16_t pressed;

    if (frame == last_frame) {
        return open; /* one step a frame, however often the game reads the pad */
    }
    last_frame = frame;
    if (quitting) {
        return 1; /* nothing more reaches the menu or the game */
    }
    buttons = with_stick(pad);
    pressed = buttons & ~previous;
    previous = buttons;
    held = (pad->button & kCombo) == kCombo;
    if (held && !combo_was_held) {
        combo_was_held = true;
        open = !open;
        draining = !open;
        confirming = false;
        skies_log(SKIES_LOG_INFO, MODULE, "frame %u: the cheats menu %s", frame, open ? "opens" : "closes");
        return 1; /* the combo itself never reaches the game */
    }
    combo_was_held = held;
    /* --hold-b-skips-battles reads B as the game gets it: released while the menu has it. */
    skies_rates_pad(open || draining ? 0u : pad->button);
    if (!open) {
        /* After closing, the game gets the controller back once everything is let go,
         * so the button that closed the menu never reads as a fresh press. */
        if (draining && buttons == 0) {
            draining = false;
        }
        return draining;
    }
    if (confirming) {
        confirm_press(pressed, frame);
    } else if (page == kEditor) {
        if (!cheat_editor_press(pressed, buttons, frame)) {
            page = kTools;
        }
    } else if (pressed & PAD_BUTTON_B) {
        open = false;
        draining = true;
        skies_log(SKIES_LOG_INFO, MODULE, "frame %u: the cheats menu closes", frame);
    } else if (pressed & PAD_BUTTON_Y) {
        if (page == kTools) {
            page = page_before_tools;
        } else {
            page_before_tools = page;
            page = kTools;
        }
    } else if (page == kTools) {
        if (pressed & PAD_BUTTON_X) {
            page = page_before_tools;
        } else if (tools_press(pressed, frame)) {
            open = false;
            draining = true;
        }
    } else if (pressed & PAD_BUTTON_X) {
        page = page == kBattles ? kRates : kBattles;
    } else if (page == kRates) {
        rates_press(pressed, frame);
    } else if (pressed & PAD_BUTTON_UP) {
        move_selected(-1);
    } else if (pressed & PAD_BUTTON_DOWN) {
        move_selected(1);
    } else if (pressed & PAD_BUTTON_A) {
        if (selected == kQuit) {
            confirming = true;
            confirm_quit = false;
        } else if (selected == kOptions) {
            open = false;
            draining = true;
            skies_log(SKIES_LOG_INFO, MODULE, "frame %u: the cheats menu closes for the options", frame);
            skies_options_ask();
        } else {
            toggle(selected, frame);
        }
    }
    return 1;
}

extern "C" int skies_cheat_menu_open(void) { return open; }

/* Whether the player has quit from the menu and the session can end now: not while the game
 * writes a save, unless that has gone on so long that it must be stuck. */
extern "C" int skies_cheat_menu_quits(void) {
    return quitting && (card_write_in_progress == 0 || skies_vi_frames() - quit_frame >= kQuitWaitFrames);
}

/* At the VI frame boundary, after the --cheat writes: the Items and Party pages' changes, and
 * the encounter bit for this route. */
extern "C" void skies_cheat_menu_frame(void) {
    uint32_t *flags;
    int32_t route;

    cheat_editor_frame();

    if (encounters_from != ~0u && skies_vi_frames() >= encounters_from) {
        encounters_from = ~0u;
        encounters[kOnFoot] = true;
        encounters[kWorldMap] = true;
        owns_bit = true;
        skies_log(SKIES_LOG_INFO, MODULE, "frame %u: random battles on (--encounters-from)", skies_vi_frames());
    }
    if (!owns_bit) {
        return;
    }
    flags = reinterpret_cast<uint32_t *>(event_flag_bits + 0x80);
    route = *reinterpret_cast<int32_t *>(party_route + 4);
    if (encounters[route == kWorldMapRoute ? kWorldMap : kOnFoot]) {
        *flags &= ~kNoEncounterBit;
    } else {
        *flags |= kNoEncounterBit;
    }
}

/* Before aurora_end_frame: the overlay, while the menu is open. */
extern "C" void skies_cheat_menu_draw(void) {
    if (!open) {
        return;
    }
    ImGuiIO &io = ImGui::GetIO();
    ImGui::SetNextWindowPos(ImVec2(io.DisplaySize.x * 0.5f, io.DisplaySize.y * 0.35f), ImGuiCond_Always,
                            ImVec2(0.5f, 0.5f));
    ImGui::SetNextWindowBgAlpha(0.85f);
    ImGui::Begin("Cheats", nullptr,
                 ImGuiWindowFlags_NoInputs | ImGuiWindowFlags_NoNav | ImGuiWindowFlags_AlwaysAutoResize |
                     ImGuiWindowFlags_NoScrollbar |
                     ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoFocusOnAppearing |
                     ImGuiWindowFlags_NoCollapse);
    ImGui::SetWindowFontScale(1.6f);
    const ImVec4 chosen(1.0f, 0.85f, 0.3f, 1.0f);
    const ImVec4 plain(0.9f, 0.9f, 0.9f, 1.0f);
    if (quitting) {
        ImGui::TextUnformatted("Quitting...");
    } else if (confirming) {
        ImGui::TextUnformatted("Quit the game?");
        ImGui::TextUnformatted("Anything since your last save will be lost.");
        ImGui::Spacing();
        ImGui::TextColored(confirm_quit ? plain : chosen, "%s Keep playing", confirm_quit ? " " : ">");
        ImGui::TextColored(confirm_quit ? chosen : plain, "%s Quit game", confirm_quit ? ">" : " ");
        ImGui::Separator();
        ImGui::TextDisabled("Up/Down choose   A pick   B back");
    } else if (page == kBattles) {
        for (int line = 0; line < kToggleCount; line++) {
            const char *label = line == kOnFoot ? "Random battles on foot" : "Random battles on the world map";
            ImGui::TextColored(line == selected ? chosen : plain, "%s %-32s %s", line == selected ? ">" : " ", label,
                               encounters[line] ? "On" : "Off");
        }
        if (has_line(kOptions)) {
            ImGui::TextColored(selected == kOptions ? chosen : plain, "%s Options...", selected == kOptions ? ">" : " ");
        }
        if (has_line(kQuit)) {
            ImGui::TextColored(selected == kQuit ? chosen : plain, "%s Quit game...", selected == kQuit ? ">" : " ");
        }
        ImGui::Separator();
        ImGui::TextDisabled("Up/Down choose   A change   X rates   Y tools   B close");
    } else if (page == kTools) {
        ImGui::TextDisabled("Tools");
        const char *labels[kToolLines] = {"Photo mode (L + R + Y)", "Save a screenshot (F12)", "Field of view",
                                          "Items and gold...", "Party...", "Quicker controls"};
        for (int line = 0; line < tool_lines(); line++) {
            if (line == kFieldOfView) {
                ImGui::TextColored(line == tool_selected ? chosen : plain, "%s %-32s < %d%% >",
                                   line == tool_selected ? ">" : " ", labels[line], skies_field_of_view_get());
            } else if (line == kQuickControls) {
                ImGui::TextColored(line == tool_selected ? chosen : plain, "%s %-32s < %s >",
                                   line == tool_selected ? ">" : " ", labels[line],
                                   skies_quick_controls_get() > 0 ? "On" : "Off");
            } else {
                ImGui::TextColored(line == tool_selected ? chosen : plain, "%s %s", line == tool_selected ? ">" : " ",
                                   labels[line]);
            }
        }
        ImGui::Separator();
        ImGui::TextDisabled("Up/Down choose   A open   Left/Right change   Y back   B close");
    } else if (page == kEditor) {
        cheat_editor_draw(chosen, plain);
    } else {
        ImGui::TextDisabled("Rates");
        for (int line = 0; line < kRateLines; line++) {
            ImGui::TextColored(line == rate_selected ? chosen : plain, "%s %-32s < %s >", line == rate_selected ? ">" : " ",
                               rate_label(line), skies_rate_label(skies_rate_get(line)));
        }
        ImGui::Separator();
        ImGui::TextDisabled("Up/Down choose   Left/Right change   X battles   Y tools   B close");
    }
    ImGui::End();
}
