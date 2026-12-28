/*
 * The spell skip (docs/fast-forward.md, "Skipping a spell"): --skip-spells lets Start skip
 * a spell, a party member's item or an enemy's special the way the console lets it skip an
 * S-move, and leaves the battle exactly as watching it would have.
 *
 * The console's S-move skip (battle_field_transition_start and battle_field_transition_task,
 * src/game/battle/command_entries.c) fades to black, stops the S-move's effect commands,
 * jumps the caster's motion to its end and lets the hits play after the fade. Stopping the
 * effects early changes the battle: they draw from the random chain (game_rand) every frame
 * they run, so the rolls after a skipped S-move are not the ones after a watched one. Spells
 * are never skipped on the console, and their scenes (common.std, damage.std) were not
 * written to be stopped.
 *
 * So this skip cuts nothing. On Start, the screen fades to black and the sound fades out
 * (skies_audio_output_gain), and the spell's own ticks run the skip's speed (skip_speed) times as fast as the
 * console's, sound frames included, until the hit lands (any slot's HP changes) or the
 * action ends; then the picture and the sound fade back in, in time to see the damage, as
 * the console's S-move skip shows its hits. Start again skips the rest the same way. Every tick runs the console's code with the console's sound frames, so the
 * damage, the random chain and everything else are what watching the spell leaves:
 * - without --fast, the ticks run on the host's clock (skies_game_speed) and so do the AI's
 *   buffers (skies_ai_host_speed), with the output playing as fast (skies_audio_output_speed);
 * - under --fast --pace, the virtual clock is held to the skip's speed (skip_speed) times real time
 *   (skies_pace_speed), which changes nothing the game reads;
 * - under --fast without --pace, the game already runs as fast as the host can: only the
 *   picture is covered.
 * The game never sees the Start press: it is taken off controller 1 while a spell plays.
 *
 * Off by default. What can be skipped is the acting slot's command (battle_access.h,
 * skippable) while the battle waits on its action (phase 4), or, in a ship battle, the rest
 * of the turn while its clock runs (ship_turn_playing): Start resolves the whole turn.
 */

#include <aurora/imgui.h>
#include <dolphin/pad.h>

#include <SDL3/SDL_timer.h>

#include <cstdint>
#include <cstdlib>
#include <cfloat>
#include <cstring>

extern "C" {
#include "platform.h"

#include "../../game/include/battle_access.h"

extern int32_t main_mode; /* main mode: 6 field, 7 battle */
extern int message_window_is_showing(void);
extern void *ship_battle_table;        /* the ship-battle table, while one runs */
extern unsigned char party_route[];    /* +4: the route id (500 and up: a ship battle's) */
extern float ship_battle_clock_rate;   /* 1 while a ship battle's turn plays, 0 at its menus */
}

#define MODULE "skies::spellskip"

namespace {

/* How many times the console's speed a skipped spell runs at, at most: a host that cannot
 * keep up runs it as fast as it can. Endymion's Mac reaches about 10x on a ship battle's turn
 * (2026-12-14), so this asks for more than any host gives. SKIES_SPELL_SKIP_SPEED=<n> sets
 * another, for tests. */
constexpr unsigned int SKIP_SPEED_DEFAULT = 32;
unsigned int skip_speed = SKIP_SPEED_DEFAULT;
/* Real time the picture and the sound take to fade out at the press, and back in after. */
constexpr Uint64 FADE_OUT_NS = 150000000ull;
constexpr Uint64 FADE_IN_NS = 300000000ull;
/* A skip that has not ended after this much real time stops (a safety net: the longest
 * scene on the disc ends by frame 988, 4 s at skip_speed; a ship battle's turn is longer). */
constexpr Uint64 SKIP_LIMIT_NS = 60000000000ull;
/* What playing() returns for a ship battle's turn. */
constexpr int SHIP_TURN = 100;

enum class Stage { Idle, Skipping, Returning };

bool enabled;
Stage stage = Stage::Idle;
int caster = -1;             /* the slot whose spell is skipped */
bool start_was_down = true;  /* a Start held into the spell is not a press */
bool requested;              /* Start pressed during a spell, for the next frame */
Uint64 stage_ns;             /* when the stage began (real time) */
float cover_at_return = 1.0f; /* the cover's opacity when the skip ended */
unsigned int skip_from;      /* the presented frame the skip began */
/* How the ticks were sped up, to undo it: 0 nothing, 1 the host's clock, 2 --pace. */
int lever;
float gain_set = 1.0f; /* the output's gain as last set */

/* SKIES_SPELL_SKIP_AUTO=<n>: for tests, Start is pressed n presented frames into every
 * spell. SKIES_SPELL_SKIP_TRACE: a line a frame while a spell plays. */
int auto_after = -1;
bool traced;
unsigned int spell_frames; /* presented frames the current spell has played */
int spell_slot = -1;
int hp_at_start[BATTLE_SLOTS]; /* every slot's HP when the skip began */

void read_environment() {
  static bool read;
  if (read) {
    return;
  }
  read = true;
  const char *after = getenv("SKIES_SPELL_SKIP_AUTO");
  if (after != nullptr && *after != '\0') {
    auto_after = atoi(after);
    skies_log(SKIES_LOG_INFO, MODULE, "SKIES_SPELL_SKIP_AUTO: Start %d frames into every spell", auto_after);
  }
  traced = getenv("SKIES_SPELL_SKIP_TRACE") != nullptr;
  const char *speed = getenv("SKIES_SPELL_SKIP_SPEED");
  if (speed != nullptr && atoi(speed) >= 1) {
    skip_speed = (unsigned int)atoi(speed);
    skies_log(SKIES_LOG_INFO, MODULE, "SKIES_SPELL_SKIP_SPEED: %ux", skip_speed);
  }
}

/* Whether a command of `kind` (battle_access.h) by `slot` plays a film worth skipping: a
 * party member's spell or item, an enemy's spell or special. Weapon attacks, Guard, Focus
 * and running are not skipped, an enemy's weapon attack, guard or run (its script's
 * commands 550, 551 and 552, docs/game/battles.md "Enemy scripts") neither. The disc's 24
 * S-moves keep the console's own skip, which a mod's does not have
 * (battle_field_transition_start): one is skipped as a spell is. */
bool skippable(int slot, int kind) {
  if (slot < BATTLE_PARTY_SLOTS) {
    if (kind == BATTLE_COMMAND_SMOVE) {
      const int value = battle_command_value(slot);
      return value < 0x24 || value > 0x3B;
    }
    return kind == BATTLE_COMMAND_MAGIC || kind == BATTLE_COMMAND_ITEM;
  }
  if (kind == BATTLE_COMMAND_MAGIC) {
    return true;
  }
  if (kind == BATTLE_COMMAND_ENEMY_ACTION) {
    const int value = battle_command_value(slot);
    return value < 550 || value > 552;
  }
  return false;
}

/* Whether a ship battle's turn is playing out: a ship battle's route (500 and up) with its
 * table made, its clock running (ship_battle_clock_step stops it, rate 0, at the turn's end
 * for the command menu). */
bool ship_turn_playing() {
  int32_t route;
  memcpy(&route, party_route + 4, sizeof(route));
  return route >= 500 && ship_battle_table != nullptr && ship_battle_clock_rate != 0.0f;
}

/* What plays now that Start may skip: the slot whose spell, item or special plays, SHIP_TURN
 * for a ship battle's turn, or -1. */
int playing() {
  if (ship_turn_playing()) {
    return SHIP_TURN;
  }
  if (main_mode != 7 || !battle_running() || battle_phase() != BATTLE_PHASE_WAIT_ACTION) {
    return -1;
  }
  const int slot = battle_acting_slot();
  if (slot < 0 || slot >= BATTLE_SLOTS || !skippable(slot, battle_command_kind(slot))) {
    return -1;
  }
  return slot;
}

/* How far the cover is drawn now: 0 clear, 1 black. */
float cover() {
  const Uint64 elapsed = SDL_GetTicksNS() - stage_ns;
  switch (stage) {
  case Stage::Skipping:
    return elapsed >= FADE_OUT_NS ? 1.0f : (float)elapsed / (float)FADE_OUT_NS;
  case Stage::Returning:
    return elapsed >= FADE_IN_NS ? 0.0f : cover_at_return * (1.0f - (float)elapsed / (float)FADE_IN_NS);
  default:
    return 0.0f;
  }
}

void speed_up() {
  if (!skies_fast()) {
    skies_game_speed(skip_speed);
    skies_ai_host_speed(skip_speed);
    skies_audio_output_speed(skip_speed);
    lever = 1;
  } else if (skies_paced()) {
    skies_pace_speed(skip_speed);
    lever = 2;
  } else {
    lever = 0;
  }
}

void slow_down() {
  if (lever == 1) {
    /* The game's speed goes back to whatever fast-forward asks for next (it re-applies it
     * after a skip: skies_fast_forward_frame). */
    skies_game_speed(1);
    skies_ai_host_speed(1);
    skies_audio_output_speed(1);
  } else if (lever == 2) {
    skies_pace_speed(1);
  }
  lever = 0;
}

void begin(int slot) {
  const float from = cover(); /* a press during the fade back in carries on from there */
  stage = Stage::Skipping;
  caster = slot;
  stage_ns = SDL_GetTicksNS() - (Uint64)(from * (float)FADE_OUT_NS);
  for (int i = 0; i < BATTLE_SLOTS; ++i) {
    hp_at_start[i] = battle_slot_hp(i, nullptr);
  }
  skip_from = skies_vi_frames();
  speed_up();
  if (slot == SHIP_TURN) {
    skies_log(SKIES_LOG_INFO, MODULE, "frame %u: skipping the rest of the ship battle's turn at %ux", skip_from,
              lever != 0 ? skip_speed : 1);
  } else {
    skies_log(SKIES_LOG_INFO, MODULE, "frame %u: skipping slot %d's command %d (value %d) at %ux", skip_from, slot,
              battle_command_kind(slot), battle_command_value(slot), lever != 0 ? skip_speed : 1);
  }
}

void end(const char *why) {
  cover_at_return = cover();
  stage = Stage::Returning;
  stage_ns = SDL_GetTicksNS();
  slow_down();
  /* What the output still holds was made while the skip ran: drop it, so the sound comes
   * back with the battle's own, not a quarter of a second behind it. */
  skies_audio_output_flush();
  skies_log(SKIES_LOG_INFO, MODULE, "frame %u: the spell skip ended after %u frames (%s)", skies_vi_frames(),
            skies_vi_frames() - skip_from, why);
}

/* The first slot whose HP changed since the skip began, or -1: the hit has landed. */
int hit_landed() {
  for (int i = 0; i < BATTLE_SLOTS; ++i) {
    if (battle_slot_hp(i, nullptr) != hp_at_start[i]) {
      return i;
    }
  }
  return -1;
}

void trace(int slot) {
  int hp[BATTLE_SLOTS];
  for (int i = 0; i < BATTLE_SLOTS; ++i) {
    hp[i] = battle_slot_hp(i, nullptr);
  }
  skies_log(SKIES_LOG_INFO, MODULE,
            "trace %u: phase %d.%d acting %d kind %d value %d spell %d stage %d hp %d %d %d %d | %d %d %d %d %d %d %d %d",
            skies_vi_frames(), battle_phase(), battle_phase_step(), battle_acting_slot(),
            battle_command_kind(battle_acting_slot()), battle_command_value(battle_acting_slot()), slot, (int)stage,
            hp[0], hp[1], hp[2], hp[3], hp[4], hp[5], hp[6], hp[7], hp[8], hp[9], hp[10], hp[11]);
}

} // namespace

extern "C" {

/* Save states (src/features/savestate): a skip under way ends without its fade, since the spell it
 * skipped is gone, or runs again. */
void skies_spell_skip_restart(void) {
  slow_down();
  stage = Stage::Idle;
  caster = spell_slot = -1;
  spell_frames = 0;
  requested = false;
  start_was_down = true;
}

void skies_spell_skip_enable(int on) { enabled = on != 0; }

/*
 * skies_spell_skip_pad (port; --skip-spells).
 * Game: none. Called from PADRead with controller 1 as the game would see it.
 * In: pad, controller 1 after the replay, the autopilot and the recording.
 * Out: none.
 * Side effects: while a spell, item or special plays, takes Start off the pad, so the game
 *   sees what it would if the spell were watched, and notes a new press (not with L and R
 *   held, which open the cheats menu) for skies_spell_skip_frame.
 * Confirmed: Mac runs (docs/fast-forward.md, "Skipping a spell").
 */
void skies_spell_skip_pad(PADStatus *pad) {
  if (!enabled) {
    return;
  }
  const bool down = (pad->button & PAD_BUTTON_START) != 0;
  const bool combo = (pad->button & (PAD_TRIGGER_L | PAD_TRIGGER_R)) == (PAD_TRIGGER_L | PAD_TRIGGER_R);
  if (playing() >= 0) {
    if (down && !start_was_down && !combo) {
      requested = true;
    }
    if (!combo) {
      pad->button = (uint16_t)(pad->button & ~PAD_BUTTON_START);
    }
  }
  start_was_down = down;
}

/*
 * skies_spell_skip_frame (port; --skip-spells).
 * Game: none. Called once per presented frame by skies_fast_forward_frame, before the next
 *   tick runs.
 * In: Start's press (skies_spell_skip_pad), the battle's phase, acting slot and command
 *   (battle_access.h); SKIES_SPELL_SKIP_AUTO and SKIES_SPELL_SKIP_TRACE for tests.
 * Out: 1 while the skip runs the ticks fast (fast-forward then leaves the game's speed
 *   alone), else 0.
 * Side effects: starts a skip on a press during a spell (the ticks and the sound frames
 *   the skip's speed (skip_speed) times as fast, the output with them), even while the last one fades back in;
 *   ends it at the first of: an HP change (the hit landed, so the damage is seen; not in a
 *   ship battle, whose turn is skipped whole), the action's or the turn's end, a message window (it may wait for A) or SKIP_LIMIT_NS; drops the output's
 *   queue at the end, and fades the sound out and back in with the cover.
 * Confirmed: Mac runs (docs/fast-forward.md, "Skipping a spell").
 */
int skies_spell_skip_frame(void) {
  if (!enabled) {
    return 0;
  }
  read_environment();
  const int slot = playing();
  if (slot != spell_slot) {
    spell_slot = slot;
    spell_frames = 0;
  } else if (slot >= 0) {
    ++spell_frames;
  }
  if (traced && (slot >= 0 || stage != Stage::Idle)) {
    trace(slot);
  }
  if (slot >= 0 && auto_after >= 0 && (int)spell_frames == auto_after && stage != Stage::Skipping) {
    requested = true;
  }
  switch (stage) {
  case Stage::Idle:
  case Stage::Returning:
    if (requested && slot >= 0 && message_window_is_showing() != 1) {
      begin(slot);
    } else if (stage == Stage::Returning && cover() <= 0.0f) {
      stage = Stage::Idle;
      caster = -1;
    }
    break;
  case Stage::Skipping:
    if (slot != caster) {
      end("the action ended");
    } else if (caster != SHIP_TURN && hit_landed() >= 0) {
      end("a hit landed"); /* the picture comes back for the damage; Start again skips the rest */
    } else if (message_window_is_showing() == 1) {
      end("a message"); /* it may wait for A, which nobody would see */
    } else if (SDL_GetTicksNS() - stage_ns >= SKIP_LIMIT_NS) {
      end("too long");
    }
    break;
  }
  requested = false;
  const float gain = 1.0f - cover();
  if (gain != gain_set) {
    gain_set = gain;
    skies_audio_output_gain(gain);
  }
  return stage == Stage::Skipping ? 1 : 0;
}

/* Before the frame ends (vi.c): the black cover over the whole window while a skip runs
 * and as it fades. */
void skies_spell_skip_draw(void) {
  if (!enabled || stage == Stage::Idle || skies_background_mode()) {
    return;
  }
  const float alpha = cover();
  if (alpha <= 0.0f) {
    return;
  }
  ImGuiIO &io = ImGui::GetIO();
  ImDrawList *draw = ImGui::GetForegroundDrawList();
  draw->AddRectFilled(ImVec2(0.0f, 0.0f), io.DisplaySize, IM_COL32(0, 0, 0, (int)(alpha * 255.0f + 0.5f)));
  if (stage == Stage::Skipping) {
    /* "Skipping" with dots that count, so a long skip (a ship battle's turn) never looks
     * frozen. */
    static const char *const texts[] = {"Skipping", "Skipping.", "Skipping..", "Skipping..."};
    const char *text = texts[(SDL_GetTicksNS() / 250000000ull) % 4];
    const float size = ImGui::GetFontSize() * 1.3f;
    const ImVec2 extent = ImGui::GetFont()->CalcTextSizeA(size, FLT_MAX, 0.0f, texts[3]);
    const ImVec2 at(io.DisplaySize.x - extent.x - 24.0f, io.DisplaySize.y - extent.y - 20.0f);
    draw->AddText(ImGui::GetFont(), size, at, IM_COL32(220, 220, 220, (int)(alpha * 200.0f + 0.5f)), text);
  }
}

} // extern "C"
