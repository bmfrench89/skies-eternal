/*
 * Fast-forward (docs/fast-forward.md): the game's ticks run faster than the console's while
 * the sound keeps real time, so the music plays at its own tempo and pitch.
 *
 * - --fast-forward <2|3|4>: while L1 (LB) on a controller or Tab on the keyboard is held,
 *   anywhere in the game.
 * - --battle-speed <2|3|4>: a standing speed in battles and ship battles; clicking the
 *   right stick, or the ` key, turns it off and on again during play.
 *
 * Both are off by default. Each tick runs the console's code; only the time between ticks
 * shrinks (skies_game_speed, src/host/vi.c), while the sound keeps real time, so a wait on
 * the sound (a voice or effect ending) takes fewer ticks and the game's state can part from
 * a normal-speed run's there. Under --fast the sound's clock is the virtual one, so a change
 * of speed changes how many sound frames a tick makes (skies_ai_speed); --record-pad notes
 * each change and --replay-pad plays them back, so a session replays the same.
 */

#include <aurora/imgui.h>
#include <dolphin/pad.h>

#include <SDL3/SDL_gamepad.h>
#include <SDL3/SDL_keyboard.h>
#include <SDL3/SDL_timer.h>

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

extern "C" {
#include "platform.h"

extern int32_t main_mode;           /* main mode: 6 field, 7 battle */
extern void *ship_battle_table;             /* the ship-battle table, while one runs */
extern unsigned char party_route[];   /* +4: the route id (500 and up: a ship battle's) */
}

#define MODULE "skies::fastforward"

namespace {

unsigned int hold_speed;       /* --fast-forward: 0 off */
unsigned int battle_speed = 1; /* --battle-speed: 1 off */
bool battle_on = true;         /* the right stick's toggle */
bool toggle_was_down;
unsigned int speed_now = 1;
bool door_now;                 /* --quick-doors alone has the speed up: no ">> 2x" */
bool touch_on;                 /* the second screen's button (companion.c): as if L1 were held */
/* --fast --pace: the most the host kept up with during this fast-forward. The sound's clock
 * is the game's divided by the speed, so a host that can't run the game that fast would
 * starve the sound: once the game falls 100 ms behind, the speed steps down until the
 * player lets go (or the battle ends). 0 when not capped. */
unsigned int speed_cap;
Uint64 notice_until_ns;        /* the toggle's notice */
bool notice_battle_on;

/* SKIES_FAST_FORWARD=<speed>@<from>-<to>[,...]: for tests, the speed over those presented
 * frames, as if the button were held. */
struct Forced {
  unsigned int speed;
  unsigned int from;
  unsigned int to;
};
Forced forced[16];
int forced_count = -1;

void read_forced() {
  const char *env = getenv("SKIES_FAST_FORWARD");
  forced_count = 0;
  while (env != nullptr && *env != '\0' && forced_count < 16) {
    Forced f{};
    if (sscanf(env, "%u@%u-%u", &f.speed, &f.from, &f.to) == 3 && f.speed >= 1) {
      forced[forced_count++] = f;
      skies_log(SKIES_LOG_INFO, MODULE, "SKIES_FAST_FORWARD: %ux from frame %u to %u", f.speed, f.from, f.to);
    }
    env = strchr(env, ',');
    if (env != nullptr) {
      ++env;
    }
  }
}

unsigned int forced_speed(unsigned int frame) {
  if (forced_count < 0) {
    read_forced();
  }
  for (int i = 0; i < forced_count; ++i) {
    if (frame >= forced[i].from && frame < forced[i].to) {
      return forced[i].speed;
    }
  }
  return 0;
}

/* Whether the player's own keyboard bindings give `scancode` to a GameCube button. */
bool key_bound(SDL_Scancode scancode) {
  u32 count = 0;
  const PADKeyButtonBinding *bindings = PADGetKeyButtonBindings(0, &count);
  for (u32 i = 0; bindings != nullptr && i < count; ++i) {
    if (bindings[i].scancode == scancode) {
      return true;
    }
  }
  return false;
}

bool key_down(SDL_Scancode scancode) {
  int count = 0;
  const bool *keys = SDL_GetKeyboardState(&count);
  return keys != nullptr && (int)scancode < count && keys[scancode] && !key_bound(scancode);
}

/* Whether a controller holds `button`, which none of the GameCube buttons are mapped to on
 * it (a GameCube controller, through an adapter or as a Switch Online pad, has none spare). */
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

/* A battle (main mode 7) or a ship battle (a route of 500 or more with its table made). */
bool in_battle() {
  int32_t route;
  memcpy(&route, party_route + 4, sizeof(route));
  return main_mode == 7 || (route >= 500 && ship_battle_table != nullptr);
}

/* The speed the player asks for now: the held button's, or the battle speed's in a battle. */
unsigned int live_speed() {
  unsigned int speed = 1;
  const bool battle = battle_speed > 1 && in_battle();
  const bool toggle = battle && (button_down(SDL_GAMEPAD_BUTTON_RIGHT_STICK) || key_down(SDL_SCANCODE_GRAVE));
  if (toggle && !toggle_was_down) {
    battle_on = !battle_on;
    notice_battle_on = battle_on;
    notice_until_ns = SDL_GetTicksNS() + 2000000000ull;
    skies_log(SKIES_LOG_INFO, MODULE, "frame %u: battle speed %s", skies_vi_frames(), battle_on ? "on" : "off");
  }
  toggle_was_down = toggle;
  if (battle && battle_on) {
    speed = battle_speed;
  }
  if (hold_speed > 1 && hold_speed > speed &&
      (button_down(SDL_GAMEPAD_BUTTON_LEFT_SHOULDER) || key_down(SDL_SCANCODE_TAB))) {
    speed = hold_speed;
  }
  /* The second screen's fast-forward button: --fast-forward's speed, 2 without it. */
  if (touch_on) {
    const unsigned int touch_speed = hold_speed > 1 ? hold_speed : 2;
    if (touch_speed > speed) {
      speed = touch_speed;
    }
  }
  return speed;
}

} // namespace

extern "C" {

int skies_fast_forward_set(unsigned int speed) {
  if (speed < 2 || speed > 4) {
    return 0;
  }
  hold_speed = speed;
  return 1;
}

void skies_fast_forward_touch(int on) {
  if (touch_on != (on != 0)) {
    skies_log(SKIES_LOG_INFO, MODULE, "frame %u: the second screen's fast-forward %s", skies_vi_frames(),
              on ? "on" : "off");
  }
  touch_on = on != 0;
}

int skies_fast_forward_touch_on(void) { return touch_on ? 1 : 0; }

unsigned int skies_fast_forward_touch_speed(void) { return hold_speed > 1 ? hold_speed : 2; }

int skies_battle_speed_set(unsigned int speed) {
  if (speed < 2 || speed > 4) {
    return 0;
  }
  battle_speed = speed;
  return 1;
}

/*
 * skies_fast_forward_frame (port; fast-forward).
 * Game: none. Called once per presented frame (fn_8023E460), before the next tick runs.
 * In: the replay's recorded speed while a replay plays (skies_pad_replay_fast_forward);
 *   otherwise SKIES_FAST_FORWARD's frames, and, when real time matters (not --background, and
 *   not --fast without --pace), L1/LB or Tab held (--fast-forward) and the main mode and
 *   route (--battle-speed, with the right stick or ` turning it off and on in a battle);
 *   then a door's speed (--quick-doors, skies_quick_doors_speed) if it is faster. A door
 *   runs only when the game keeps real time and, in a replay, only under SKIES_QUICK_FROM
 *   (skies_quick_door_entry): a replay plays its recorded speeds, the doors' among them.
 * Out: none.
 * Side effects: on a change, sets the game's speed for the ticks that follow
 *   (skies_game_speed), notes it in --record-pad's file and logs it.
 * Confirmed: Mac runs, 2026-11-26 (docs/fast-forward.md); doors, 2026-12-16 (docs/quick-move.md).
 */
void skies_fast_forward_frame(void) {
  const unsigned int frame = skies_vi_frames();
  unsigned int speed = 1;
  unsigned int forced_now;
  if (skies_spell_skip_frame() && !skies_fast()) {
    /* A spell skip has the host's clock (spell_skip.cpp); once it ends, the speed asked for
     * then is set again, without a line in --record-pad's file (nothing the game reads
     * changed). Under --fast it holds the pace instead, and fast-forward goes on as ever. */
    speed_now = 0;
    return;
  }
  const bool real_time = !skies_background_mode() && (!skies_fast() || skies_paced());
  const bool replaying = skies_pad_replay_fast_forward(&speed) != 0;
  if (!replaying) {
    speed = 1;
    if (real_time) {
      speed = live_speed();
    }
  }
  forced_now = forced_speed(frame);
  if (forced_now != 0) {
    speed = forced_now;
  }
  /* --quick-doors: a door the player goes through, at the faster of its speed and theirs. */
  const unsigned int door = skies_quick_doors_speed();
  door_now = door > speed;
  if (door_now) {
    speed = door;
  }
  if (speed <= 1 || replaying) {
    speed_cap = 0; /* a replay plays the speeds it recorded, caps and all */
  } else if (skies_fast() && skies_paced() && speed_now > 1 && skies_pace_lag_ms() >= 100) {
    if (speed_cap == 0 || speed_now <= speed_cap) {
      speed_cap = speed_now > 2 ? speed_now - 1 : 1;
      skies_log(SKIES_LOG_WARNING, MODULE,
                "frame %u: the host fell %u ms behind %ux, so the sound would run dry: %ux until released", frame,
                skies_pace_lag_ms(), speed_now, speed_cap);
    }
  }
  if (speed_cap != 0 && speed > speed_cap) {
    speed = speed_cap;
  }
  if (speed == speed_now) {
    return;
  }
  const bool after_skip = speed_now == 0;
  speed_now = speed;
  skies_game_speed(speed);
  if (after_skip) {
    return;
  }
  skies_pad_record_fast_forward(speed);
  if (speed > 1) {
    skies_log(SKIES_LOG_INFO, MODULE, "frame %u: fast-forward at %ux%s", frame, speed, door_now ? " (a door)" : "");
  } else {
    skies_log(SKIES_LOG_INFO, MODULE, "frame %u: back to the console's speed", frame);
  }
}

/* Before the frame ends (vi.c): a small ">> 3x" in the top-right corner while the game runs
 * fast, and the battle toggle's notice for two seconds after it is pressed. */
void skies_fast_forward_draw(void) {
  char text[48];
  const Uint64 now = SDL_GetTicksNS();
  if (skies_background_mode()) {
    return;
  }
  if (now < notice_until_ns) {
    snprintf(text, sizeof(text), notice_battle_on ? "Battle speed %ux" : "Battle speed off", battle_speed);
  } else if (speed_now > 1 && !door_now) {
    snprintf(text, sizeof(text), ">> %ux", speed_now);
  } else {
    return;
  }
  ImGuiIO &io = ImGui::GetIO();
  ImGui::SetNextWindowPos(ImVec2(io.DisplaySize.x - 16.0f, 16.0f), ImGuiCond_Always, ImVec2(1.0f, 0.0f));
  ImGui::SetNextWindowBgAlpha(0.5f);
  ImGui::Begin("Fast-forward", nullptr,
               ImGuiWindowFlags_NoInputs | ImGuiWindowFlags_NoNav | ImGuiWindowFlags_NoDecoration |
                   ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoSavedSettings |
                   ImGuiWindowFlags_NoFocusOnAppearing);
  ImGui::SetWindowFontScale(1.3f);
  ImGui::TextUnformatted(text);
  ImGui::End();
}

} // extern "C"
