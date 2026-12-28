/*
 * The launcher's options over the stopped game (docs/launcher.md, "In the game"; decision 0057): the
 * cheats menu's Options line (L + R + Start) opens the launcher's own pages (src/launcher/src/host/
 * in_game.rs) over a dimmed picture of the game, for the mouse, the keyboard, a controller or a
 * finger. The choices are kept in launcher.ini as they are made, and change the game as the page
 * closes, between two frames; full screen and Mute sound change at once.
 *
 * --record-pad notes what changed ("# option", src/sdk/pad.c) and a replay changes it at the same
 * frame, without the page.
 *
 * For tests, SKIES_OPTIONS="<frame>:<step>,<step>,...;<frame>:..." opens the page after that frame,
 * takes the steps and goes back. A step is a choice ("bloom=subtle", by the launcher's ids) or
 * letters: l r u d a b press what they say, and a dot only waits, 30 display frames. It asks for
 * SKIES_LAUNCHER_SETTINGS, a settings file of the test's own, so no player's is written.
 */

#include "options.h"

#include "../savestate/hold.h"
#include "../savestate/save_state.h"
#include "../savestate/save_state_slots.h"

#include <aurora/aurora.h>
#include <aurora/gfx.h>
#include <imgui.h>

#include <SDL3/SDL_events.h>
#include <SDL3/SDL_video.h>

#include <cstdlib>
#include <string>
#include <vector>

extern "C" {
#include "../../host/platform.h"
#include "skies_launcher.h"
}

#define MODULE "skies::options"

namespace {

bool asked;
int waited; /* ticks, for the picture */
bool open;
bool go_back; /* Android's Back */

struct Visit {
    unsigned int frame;
    std::vector<std::string> steps;
};
std::vector<Visit> visits; /* SKIES_OPTIONS' */
std::vector<std::string> steps; /* of the page now open */
size_t step_at, letter_at;
int letter_frames;

std::vector<std::string> split(const std::string &text, char at) {
    std::vector<std::string> parts;
    size_t from = 0, to;
    while ((to = text.find(at, from)) != std::string::npos) {
        parts.push_back(text.substr(from, to - from));
        from = to + 1;
    }
    parts.push_back(text.substr(from));
    return parts;
}

void read_script() {
    const char *setting = getenv("SKIES_OPTIONS");
    if (setting == nullptr) {
        return;
    }
    if (getenv("SKIES_LAUNCHER_SETTINGS") == nullptr) {
        skies_log(SKIES_LOG_ERROR, MODULE, "SKIES_OPTIONS: left out, without SKIES_LAUNCHER_SETTINGS");
        return;
    }
    for (const std::string &visit : split(setting, ';')) {
        const size_t colon = visit.find(':');
        if (colon == std::string::npos) {
            skies_log(SKIES_LOG_ERROR, MODULE, "SKIES_OPTIONS: cannot read \"%s\"", visit.c_str());
            continue;
        }
        visits.push_back({unsigned(strtoul(visit.c_str(), nullptr, 10)), split(visit.substr(colon + 1), ',')});
    }
}

/* One display frame of the steps. Each letter is held for 3 frames, with 12 of nothing after it. */
void take_step() {
    static const struct {
        char letter;
        ImGuiKey key;
    } Keys[] = {{'l', ImGuiKey_LeftArrow}, {'r', ImGuiKey_RightArrow}, {'u', ImGuiKey_UpArrow},
                {'d', ImGuiKey_DownArrow}, {'a', ImGuiKey_Space},      {'b', ImGuiKey_Escape}};
    if (step_at >= steps.size()) {
        go_back = true;
        return;
    }
    const std::string &step = steps[step_at];
    if (step.find('=') != std::string::npos) {
        skies_launcher_options_choose(step.c_str());
        step_at++;
        return;
    }
    if (letter_at >= step.size()) {
        letter_at = 0;
        step_at++;
        return;
    }
    for (const auto &known : Keys) {
        if (known.letter == step[letter_at] && (letter_frames == 0 || letter_frames == 3)) {
            ImGui::GetIO().AddKeyEvent(known.key, letter_frames == 0);
        }
    }
    if (++letter_frames >= (step[letter_at] == '.' ? 30 : 15)) {
        letter_frames = 0;
        letter_at++;
    }
}

bool full_screen() {
    SDL_Window *window = aurora_get_window();
    return window != nullptr && (SDL_GetWindowFlags(window) & SDL_WINDOW_FULLSCREEN) != 0;
}

/* What the player can have changed since the command line said it: with the cheats menu and F11. */
std::string changed_since() {
    static const struct {
        const char *id;
        int kind;
    } Rates[] = {{"encounter_rate", SKIES_RATE_ENCOUNTERS},
                 {"exp_rate", SKIES_RATE_EXP},
                 {"gold_rate", SKIES_RATE_GOLD},
                 {"magic_exp_rate", SKIES_RATE_MAGIC_EXP}};
    std::string text;
    for (const auto &rate : Rates) {
        const int quarters = skies_rate_get(rate.kind); /* 1 is a quarter, 4 the console's */
        char value[16];
        snprintf(value, sizeof(value), "%g", quarters / 4.0);
        text += std::string(rate.id) + "=" + (quarters == 0 ? "off" : value) + "\n";
    }
    text += std::string("encounters=") + (skies_cheat_menu_encounters_get() ? "on" : "off") + "\n";
    text += "field_of_view=" + std::to_string(skies_field_of_view_get()) + "\n";
    text += std::string("display=") + (full_screen() ? "fullscreen" : "window") + "\n";
    if (skies_quick_controls_get() >= 0) {
        text += std::string("quick_controls=") + (skies_quick_controls_get() > 0 ? "on" : "off") + "\n";
    }
    return text;
}

/* Between two frames: changes options, and begins the open tick again. */
template <typename Change> void change_between_frames(Change &&change) {
    skies_state_settle_renderer();
    skies_barrier_lift();
    skies_frame_rate_restart();
    change();
    hold_resume();
}

/*
 * show_options (port; the launcher's options in the game).
 * Game: none; the top of the main loop, with the next tick's frame open and nothing drawn in it.
 * In: the picture of the game, when there is one; the command line the game runs with.
 * Out: none.
 * Side effects: holds the game while every display frame shows the launcher's pages, until the
 *   player goes back. Then what they changed is set (skies_options_change) and the open tick begins
 *   again, with the retrace clock from now.
 * Confirmed: docs/launcher.md, "In the game".
 */
void show_options() {
    int argc = 0;
    char **argv = nullptr;
    const unsigned int frame = skies_vi_frames();

    skies_options_now(&argc, &argv);
    char *const program = argv[0];
    if (!skies_launcher_options_open(argc, argv, changed_since().c_str(), &argc, &argv)) {
        skies_save_state_notice("The options could not be opened");
        return;
    }
    skies_options_played(argc, argv);
    skies_log(SKIES_LOG_INFO, MODULE, "frame %u: the options open", frame);
    open = true;
    go_back = false;
    step_at = letter_at = 0;
    letter_frames = 0;
    const bool by_script = !steps.empty();

    HoldPage page;
    page.touch_buttons = false;
    page.keyboard = false; /* the Controls page sets the pad's keys */
    page.feed = [by_script] {
        if (by_script) {
            take_step();
        }
        skies_launcher_options_feed();
    };
    page.draw = [] {
        hold_picture_draw(ImGui::GetBackgroundDrawList(), ImGui::GetIO().DisplaySize, IM_COL32(6, 12, 28, 150));
        go_back = skies_launcher_options_draw() != 0 || go_back;
    };
    page.step = [&] {
        if (skies_launcher_options_changed(program, &argc, &argv)) {
            skies_options_try(argc, argv);
        }
        return !go_back;
    };
    hold_game(page);

    skies_launcher_options_close();
    open = false;
    steps.clear();
    change_between_frames([&] { skies_options_change(argc, argv); });
    skies_log(SKIES_LOG_INFO, MODULE, "frame %u: the options close", frame);
}

} // namespace

extern "C" {

void skies_options_ask(void) {
    if (!skies_pad_replaying()) {
        asked = true;
        waited = 0;
    }
}

int skies_options_event(const SDL_Event *event) {
    if (!open) {
        return 0;
    }
    if (event->type == SDL_EVENT_KEY_DOWN && !event->key.repeat) {
        const SDL_Scancode key = event->key.scancode;
        if (key == SDL_SCANCODE_AC_BACK) {
            go_back = true;
        } else if (key == SDL_SCANCODE_F11) {
            skies_launcher_options_choose(full_screen() ? "display=window" : "display=fullscreen");
        } else {
            skies_launcher_options_key(key);
        }
    }
    /* The touch controls must hear of a finger that was on them as the page opened. */
    return event->type != SDL_EVENT_FINGER_UP && event->type != SDL_EVENT_FINGER_CANCELED;
}

void skies_options_poll(void) {
    static bool read;
    if (!read) {
        read = true;
        read_script();
    }
    if (const char *option = skies_pad_replay_option()) {
        change_between_frames([&] {
            skies_options_replay(option);
            while ((option = skies_pad_replay_option()) != nullptr) {
                skies_options_replay(option);
            }
        });
    }
    if (!visits.empty() && skies_vi_frames() >= visits.front().frame) {
        steps = std::move(visits.front().steps);
        visits.erase(visits.begin());
        asked = true;
        waited = 0;
    }
    if (!asked) {
        return;
    }
    if (const char *blocked = skies_state_blocked()) {
        skies_log(SKIES_LOG_WARNING, MODULE, "frame %u: left out: %s", skies_vi_frames(), blocked);
        skies_save_state_notice(blocked);
        asked = false;
        steps.clear();
        return;
    }
    /* The game's picture is asked for at the first look, then waited for while it runs on. */
    if (waited++ == 0) {
        hold_picture_ask();
    }
    if (hold_picture_waiting() && waited < kHoldPictureWait) {
        return;
    }
    asked = false;
    show_options();
    hold_picture_done();
}

} // extern "C"
