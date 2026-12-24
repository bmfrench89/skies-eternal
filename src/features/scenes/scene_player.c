/*
 * --scene <id>: plays one of the story's cutscenes and ends (docs/cutscene-viewer.md).
 *
 * The game's cutscenes are field scripts, played live. The title front end already starts one
 * with no save loaded: its attract scenes (states 7 and 8, title_leave_with_script_9724) and a
 * new game (states 14 and 15) ask for a stage by name and enter the field. This does the same
 * with the scene's script, on a cleared game with the few flags and the party the script tests
 * for. Nothing of the player's is read, and no save can be written (skies_scene_active, which
 * src/sdk/card.c asks).
 *
 * The scene is over when its script leaves the map or asks for a battle, both of which take the
 * field's state machine out of its running state, or, for a scene that hands control back,
 * when the screen has faded to black. Holding Start for a second leaves early.
 */

#include "platform.h"

#include "scenes.h"

#include "../../game/include/main_mode.h"
#include "../../game/include/pad_record.h"

#include <stdint.h>

#define MODULE "skies::scene"
#define FIELD_RUNNING 8  /* field_mode_machine's running state */
#define FIELD_BATTLE 9   /* a battle was asked for: 9 to 11 */
#define PAD_START 0x1000
#define HOLD_TO_LEAVE 30 /* ticks */

extern int32_t main_mode;
extern int32_t field_stage_requested;
extern uint32_t event_flag_bits[];
extern char field_persistent_state[];
extern int32_t screen_fading;
extern int32_t fade_toward_black;
extern float fade_level;

extern void flags_clear_all(void);
extern void growth_tables_load(void);
extern void *words_clear_block(void *block, int32_t size);
extern void script_set_variable15(int32_t value);
extern void play_time_reset(void);
extern void party_member_join(int32_t member);
extern void warp_request_stage(char *name);
extern void main_mode_enter(int32_t mode);
extern void arena_free_all_list0_clone(void);
extern void disc_error_clear_latch(void);

static const SkiesScene *scene;
static int from_launcher;
static int begun;   /* the stage has been asked for */
static int running; /* the field has reached its running state */
static int maps;    /* further maps the scene has gone on to */
static int shown;   /* the picture has come up from black */
static int held;    /* ticks Start has been down */

/* The field is on its way to another map, not to a battle: it may already be loading it (0 to
 * 7) by the frame boundary. */
static int changing_maps(void) {
    const int state = main_mode_states[MAIN_MODE_FIELD];
    return main_mode == MAIN_MODE_FIELD && (state < FIELD_RUNNING || state > FIELD_BATTLE + 2);
}

static void flag_set(int flag) { event_flag_bits[flag >> 5] |= 1u << (flag & 31); }

int skies_scene_configure(const char *id, int launched) {
    scene = skies_scene_find(id);
    from_launcher = launched;
    if (scene == NULL) {
        int i;
        skies_log(SKIES_LOG_ERROR, MODULE, "--scene %s: there is no such scene; the scenes are:", id);
        for (i = 0; i < skies_scene_count(); i++) {
            skies_log(SKIES_LOG_ERROR, MODULE, "  %s", skies_scene_at(i)->id);
        }
        return 0;
    }
    return 1;
}

int skies_scene_active(void) { return scene != NULL; }

/*
 * skies_scene_title_state (port).
 * Game: none; title_front_run_frame asks it before it runs a state. States 7 to 9 are what
 *   follows the boot screens (the two attract scenes and the title), with the font and the
 *   audio memory loaded.
 * In: state, the title front end's state.
 * Out: 1 when the scene was started and the state must not run.
 * Side effects: clears the game as a new game does (title_front_state14_clear_for_new_game),
 *   sets the scene's flags, party and variable 15, asks for its stage and enters the field.
 * Confirmed: see docs/cutscene-viewer.md, "Tested".
 */
int skies_scene_title_state(int state) {
    int member;

    if (scene == NULL || begun || state < 7 || state > 9) {
        return 0;
    }
    begun = 1;
    skies_log(SKIES_LOG_INFO, MODULE, "playing %s (%s)", scene->id, scene->script);
    flags_clear_all();
    growth_tables_load();
    words_clear_block(field_persistent_state, 0xCC0);
    flag_set(0x445); /* as a new game does */
    if (scene->set >= 0) {
        flag_set(scene->set);
    }
    for (member = 0; member < 6; member++) {
        if (scene->party >> member & 1) {
            party_member_join(member);
        }
    }
    play_time_reset();
    warp_request_stage((char *)scene->script);
    script_set_variable15(scene->left);
    field_stage_requested = 1;
    main_mode_enter(MAIN_MODE_FIELD);
    arena_free_all_list0_clone();
    disc_error_clear_latch();
    return 1;
}

/* Whether the boot screens should pass without being held. */
int skies_scene_skips_boot_screens(void) { return scene != NULL; }

static void finish(const char *why) {
    skies_log(SKIES_LOG_INFO, MODULE, "%s is over: %s (frame %u)", scene->id, why, skies_vi_frames());
    if (from_launcher) {
        skies_restart_launcher("cutscenes");
    }
    skies_exit(0);
}

/* At each frame boundary (src/host/vi.c). */
void skies_scene_frame(void) {
    int black;

    if (scene == NULL || !begun) {
        return;
    }
    held = pad_records[0].held & PAD_START ? held + 1 : 0;
    if (held >= HOLD_TO_LEAVE) {
        finish("Start was held");
    }
    if (!running) {
        /* The script first reads variable 15 on the tick after the field starts running. */
        if (maps == 0) { /* a later map's comes from the game, as it leaves the one before */
            script_set_variable15(scene->left);
        }
        if (main_mode == MAIN_MODE_FIELD && main_mode_states[MAIN_MODE_FIELD] == FIELD_RUNNING) {
            running = 1;
            skies_log(SKIES_LOG_INFO, MODULE, "%s started (frame %u)", scene->id, skies_vi_frames());
        }
        return;
    }
    if (maps < scene->more && changing_maps()) {
        maps++;
        running = shown = 0;
        skies_log(SKIES_LOG_INFO, MODULE, "%s goes on to its next map (frame %u)", scene->id, skies_vi_frames());
        return;
    }
    if (main_mode != MAIN_MODE_FIELD || main_mode_states[MAIN_MODE_FIELD] != FIELD_RUNNING) {
        finish(main_mode_states[MAIN_MODE_FIELD] == FIELD_BATTLE ? "a battle was asked for" : "the script left the map");
    }
    black = fade_toward_black == 1 && screen_fading == 0 && fade_level >= 1.0f;
    if (fade_toward_black == 0 && screen_fading == 0) {
        shown = 1;
    }
    if (scene->ends == SKIES_SCENE_ENDS_BLACK && shown && black) {
        finish("it faded to black");
    }
}
