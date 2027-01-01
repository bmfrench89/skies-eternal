#ifndef SKIES_SAVE_STATE_H
#define SKIES_SAVE_STATE_H

/*
 * Save states: the whole running game, taken between two frames and
 * put back.
 *
 * Each source that holds state of the running game has a function skies_state_<source> that
 * names what it holds; the same function saves and loads, so the two cannot drift apart.
 */

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct SkiesState SkiesState;

/* Whether the state is being loaded (else it is being saved). */
int skies_state_loading(const SkiesState *state);

/* `size` bytes at `data`, saved or put back. Host pointers in them (4-byte aligned) into the
 * program, MEM1 or a moved block (skies_state_moved) are corrected once everything is loaded. */
void skies_state_bytes(SkiesState *state, const char *name, void *data, size_t size);
/* The same for something that is gone, or used up, before everything is loaded (a local, a
 * buffer sent to the GPU): its pointers are not corrected (skies_state_pointer does it). */
void skies_state_local(SkiesState *state, const char *name, void *data, size_t size);
#define SKIES_STATE_VALUE(state, value) skies_state_bytes(state, #value, &(value), sizeof(value))

/* A block that was at `old_address` when the state was saved is at `new_address` now. Loading
 * only. */
void skies_state_moved(SkiesState *state, const void *old_address, size_t size, void *new_address);

/* What a saved pointer points at now. Loading only. */
void *skies_state_pointer(const SkiesState *state, const void *old_address);

/* The load cannot go on (the file does not fit this program). */
void skies_state_fail(SkiesState *state, const char *why);

/* Each holder of state. */
void skies_state_interrupts(SkiesState *state); /* src/host/interrupts.c */
void skies_state_os(SkiesState *state);         /* src/host/os.c */
void skies_state_vi(SkiesState *state);         /* src/host/vi.c */
void skies_state_audio(SkiesState *state);      /* src/host/audio.c */
void skies_state_dsp(SkiesState *state);        /* src/host/dsp.c */
void skies_state_dvd(SkiesState *state);        /* src/sdk/dvd.c */
void skies_state_pad(SkiesState *state);        /* src/sdk/pad.c */
void skies_state_gx_objects(SkiesState *state); /* src/sdk/gx_objects.c */
void skies_state_gx_draw(SkiesState *state);    /* src/sdk/gx_draw.c */
void skies_state_gx_copy(SkiesState *state);    /* src/sdk/gx_copy.cpp */
void skies_state_gx_misc(SkiesState *state);    /* src/sdk/gx_misc.c */
void skies_state_battle_data(SkiesState *state);  /* src/formats: what is already converted */
void skies_state_script_data(SkiesState *state);
void skies_state_musyx_data(SkiesState *state);
void skies_state_model_data(SkiesState *state);
void skies_state_texture_data(SkiesState *state);
void skies_state_renderer(SkiesState *state);   /* save_state_gx.cpp: aurora's GX state and copies */
/* What the port's own features carry from frame to frame, each at the end of its source. */
void skies_state_passes(SkiesState *state);      /* src/features/graphics/cel_shade.cpp */
void skies_state_god_rays(SkiesState *state);
void skies_state_real_clouds(SkiesState *state);
void skies_state_fine_rocks(SkiesState *state);
void skies_state_widescreen(SkiesState *state);
void skies_state_scene(SkiesState *state);
void skies_state_day_night(SkiesState *state);   /* src/features/worldmap */
void skies_state_lip_sync(SkiesState *state);    /* src/features/dialogue */
void skies_state_smoking_pose(SkiesState *state); /* src/features/restorations */
void skies_state_easy_battles(SkiesState *state); /* src/features/cheats */
void skies_state_rates(SkiesState *state);
void skies_state_camera_control(SkiesState *state); /* src/features/camera */
void skies_state_mouse_camera(SkiesState *state);
void skies_state_map_objects(SkiesState *state); /* src/features/mapobjects */
void skies_state_dialogue_log(SkiesState *state); /* src/features/dialogue */
void skies_state_dc_music(SkiesState *state);    /* src/features/music */

/* After a load: nothing is blended with a picture of before it. */
void skies_vi_restart_tick(void);    /* src/host/vi.c: the open frame's tick begins again */
void skies_frame_rate_restart(void); /* src/features/graphics/frame_rate.c, for it */
void skies_live_restart(void);       /* src/features/graphics/live_step.c, for that */
void skies_spell_skip_restart(void); /* src/features/fastforward/spell_skip.cpp: no skip is under way */
void skies_rocks_restart(void);      /* src/features/graphics/rocks.c: no model is known */
void skies_weather_restart(void);    /* src/features/worldmap/weather.cpp: with it off, no storm is left */
void skies_real_clouds_restart(void); /* src/features/graphics/real_clouds.cpp: what waits for the clouds */
void skies_cloud_walls_restart(void); /* src/features/graphics/cloud_walls.cpp: no wall is known */
void skies_companion_restart(void);  /* src/features/companion/companion.c: the second screen reads all again */

/* src/features/live_battle/live_battle.c: whether --live-battles is on, and one is being fought. */
int skies_live_battle_enabled(void);
int skies_live_battle_running(void);

/* save_state_area.c: the name of the place the game is in, UTF-8; empty where it has none. */
void skies_state_area(char *out, size_t size);

/* save_state_gx.cpp: every command read and every frame encoded, so nothing reads or writes
 * the game's memory. */
void skies_state_settle_renderer(void);
/* Asks the GPU for the pictures the state will hold; skies_state_renderer waits for them. */
void skies_state_renderer_begin(void);
/* src/sdk/dvd.c: waits until every read under way has its bytes in memory. */
void skies_state_settle_dvd(void);

/* First in main: on macOS, unless save states are off, starts the program again in place at a
 * fixed address (save_state_program.c). */
void skies_save_state_place(char *argv[]);
/* Top of the main loop, between two frames (src/game/system/main.c): saves or loads what the
 * player or SKIES_STATE asks for. */
void skies_save_state_poll(void);

/* The player's side (save_state_slots.cpp). F5 saves to the quick slot and F8 loads it; F6, or
 * L + R + X on controller 1, opens the screen of slots. On unless --no-save-states. */
struct PADStatus;
union SDL_Event;
void skies_save_states_enable(int on);
/* PADRead (src/sdk/pad.c): 1 while the slots have controller 1, which the game then sees released. */
int skies_save_state_pad(const struct PADStatus *pad);
void skies_save_state_event(const union SDL_Event *event); /* src/host/vi.c, each window event */
/* src/host/vi.c, where a picture's scene is drawn and its overlays are not: keeps the picture when
 * a state is about to be saved (hold.cpp). */
void skies_hold_picture_point(void);
void skies_save_state_draw(void); /* before a frame ends: the notice */
void skies_save_state_notice(const char *text); /* shown for a second from now (save_state_notice.cpp) */
void skies_save_state_notice_for(const char *text, float seconds); /* a sentence takes longer to read */
/* States loaded so far: --capture adds "_load<n>" to its names after a load, since the frames count
 * from the state's again. */
extern int skies_state_loads;

#ifdef __cplusplus
}
#endif

#endif
