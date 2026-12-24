/*
 * ship_menu: the world map's Map, To Bridge and Save panel and the ship menu.
 */

#include "sprite.h"
#include "task.h"
#include "pad_record.h"

extern const char *skies_language_text_at(unsigned int address, const char *us);

typedef unsigned char u8;

typedef signed short s16;
typedef signed int s32;
typedef unsigned int u32;
typedef float f32;
typedef signed char s8;

typedef struct Pair {
    f32 x;
    f32 y;
} Pair;

typedef struct State {
    s16 remaining_00;
    u8 pad_02[0x06];
    f32 alpha_08;
    s16 enabled_0C[3];
    u8 pad_12[0x02];
    Pair position_14[3];
    Pair offset_2C[3];
} State;

typedef struct TextOffset {
    s16 x;
    s16 y;
} TextOffset;

typedef struct DrawState {
    u32 color;
    u32 unknown_04[2];
    f32 depth;
    f32 scale_x;
    f32 scale_y;
    u32 unknown_18[4];
} DrawState;

typedef union ColorWord {
    u32 word;
    u8 bytes[4];
} ColorWord;

typedef struct ShipMenuEntriesAnimatePair {
    f32 first;
    f32 second;
} ShipMenuEntriesAnimatePair;

typedef struct ShipMenuEntriesAnimateState {
    s16 remaining_00;
    char pad_02[0x06];
    f32 level_08;
    s16 enabled_0C[3];
    char pad_12[0x02];
    ShipMenuEntriesAnimatePair pairs_14[6];
} ShipMenuEntriesAnimateState;

typedef struct InputRow {
    char pad_00[0x02];
    s8 field_02;
    s8 field_03;
    char pad_04[8];
} InputRow;

typedef struct ShipMenuResetForModeState {
    s16 remaining_00;
    s16 mode_02;
    s32 selected_04;
    f32 level_08;
    s16 enabled_0C[3];
    char pad_12[0x02];
    ShipMenuEntriesAnimatePair pairs_14[6];
} ShipMenuResetForModeState;

typedef struct WorldmapShipMenuTaskState {
    char pad_00[0x04];
    s32 field_04;
    f32 field_08;
} WorldmapShipMenuTaskState;

typedef struct WorldmapShipMenuTaskObj {
    char pad_00[0x18];
    u8 flags_18;
    u8 state_19;
    char pad_1A[0x0E];
    WorldmapShipMenuTaskState *field_24;
    char pad_30[0x34];
    s32 field_14;
} WorldmapShipMenuTaskObj;

typedef struct EncounterSceneTaskStartRuntimeState {
    u8 pad_00[0x84];
    u32 flags_84;
} EncounterSceneTaskStartRuntimeState;

typedef struct EncounterSceneTaskStartTask {
    u8 pad_00[0x24];
    u8 *payload_24;
} EncounterSceneTaskStartTask;

_Static_assert(__builtin_offsetof(WorldmapShipMenuTaskObj, flags_18) == 0x18, "task flags are +0x18 (task.h)");
_Static_assert(__builtin_offsetof(WorldmapShipMenuTaskObj, state_19) == 0x19, "task state is +0x19 (task.h)");
_Static_assert(__builtin_offsetof(WorldmapShipMenuTaskObj, field_24) == 0x28, "task slot 0 is at host +0x28 (task.h)");
_Static_assert(__builtin_offsetof(WorldmapShipMenuTaskObj, field_14) == 0x64, "task index (retail +0x14) is host +0x64 (task.h)");
_Static_assert(__builtin_offsetof(EncounterSceneTaskStartTask, payload_24) == 0x28, "task slot 0 is at host +0x28 (task.h)");

extern char ship_menu_reset_for_mode_message1[];
extern char ship_menu_reset_for_mode_message2[];
extern SpriteTexture ship_menu_textures[];
extern SpriteEntry ship_menu_map_panel_entries[];
extern SpriteGroup ship_menu_map_panel;
extern SpriteEntry lbl_802E1A94[];
extern SpriteGroup ship_menu_to_bridge_panel;
extern SpriteEntry lbl_802E1AE4[];
extern SpriteGroup ship_menu_map_caption;
extern SpriteEntry lbl_802E1F44[];
extern SpriteGroup ship_menu_bridge_button;
extern SpriteEntry lbl_802E23A4[];
extern SpriteGroup ship_menu_save_panel;
extern SpriteEntry ship_menu_save_caption_entries[];
extern SpriteGroup ship_menu_save_button;
extern s8 script_byte_variables[];
extern EncounterSceneTaskStartRuntimeState event_flag_bits;
extern u32 button_action_masks[];
extern InputRow pad_button_hold_frames[];
extern s32 ship_menu_open_to_map;
extern s32 worldmap_screen_open;
extern s32 save_requested;
extern s32 encounter_scheduler_state;
extern s32 field_menu_open;
extern s32 field_menu_allowed;
extern s32 player_input_diverted;
extern s32 screen_fading;
extern s32 active_pad_index;
extern void *task_layer0;
extern s32 reset_in_progress;

extern void field_ship_bridge_script_start(void);
extern s32 field_ship_has_bridge_script(void);
extern void worldmap_screen_state_create(void);
extern s32 deferred_callback_register(void *callback, u32 argument);
extern void ship_route_transition_request_fixed(void);
extern void fade_start_from_black(f32 value);
extern void fade_start_to_black(f32 value);
extern void sprite_group_draw_quads_state2_default(SpriteGroup *list, u32 state_flags, u32 mode, u32 flags, f32 depth, f32 auxiliary, f32 rgb, f32 alpha);
extern void debug_print_compiled_out(const char *format, ...);
extern void text_queue_at_position(s32 x, s32 y, const char *text);
extern void text_style_copy(DrawState *destination);
extern void text_style_set_scales(f32 scale_x, f32 scale_y);
extern void text_style_set_depth(f32 depth);
extern void text_style_set_colour(u32 color);
extern void sound_sequences_apply_levels(void);
extern void sound_sequences_scale_master(s32 value_wide);
extern void sound_effect_play(s32 priority, s32 index_wide, s32 variant_wide);
extern EncounterSceneTaskStartTask *task_create_payload_after_parent(void *parent, void *callback, s32 size);
extern void task_set_index_limit(s32 index_limit);
extern void capture_draw_overlay(float first, float second);
extern void capture_copy_frame(void);
extern void *texture_cache_find_record(s32 id);
extern void camera_capture_target(void);

void worldmap_ship_menu_draw(State *state);
void ship_menu_entries_animate(ShipMenuEntriesAnimateState *state);
s32 ship_menu_navigate(s16 *state);
void ship_menu_reset_for_mode(ShipMenuResetForModeState *state);
void encounter_scene_frame_hook(void);
void worldmap_ship_menu_task(WorldmapShipMenuTaskObj *menu_task);
s32 encounter_scene_task_start(s32 open_to_map);

/* --- 0x800D7B28: world map Map / To Bridge / Save panel draw --- */

/*
 * Departure from the decomp: its six sprite groups are read from the retail image (sprite.h), where
 * their texture and entry words are guest addresses, as sprite_group_draw_quads_state2 reads every group;
 * the decomp's own copies held 8-byte pointers, so the drawer read half of one and
 * crashed as the panel opened (SIGSEGV at 0x15 in sprite_quads_draw).
 * The caption colour is the word 0xFF100800 with its alpha set through bytes[0], the
 * word's most significant byte in retail memory. On a little-endian host bytes[0] is
 * the low byte, so the caption kept full alpha and took the alpha as its blue; the
 * packed word is rebuilt with the alpha on top.
 * Port rule: preserve retail ABI and data assumptions.
 */

/* Menu state (layout shared with the accepted ship_menu_entries_animate). */

/* The panels and captions are sprite groups (sprite.h): retail-layout records whose
 * texture and entry words are guest addresses, as sprite_group_draw_quads_state2 reads them. They are
 * the unit's own .data, which the retail image holds at these labels with the
 * addresses already in place, so the panel draws them from there. */

/* Draw-state record copied by text_style_copy (text_style). */

/* The unit's .data (0x802E1468..0x802E2884) in decomp order. */

/* lbl_802E2854: {caption, panel} per button. */
static SpriteGroup *const s_buttons[3][2] = {
    { &ship_menu_map_caption, &ship_menu_map_panel },
    { &ship_menu_bridge_button, &ship_menu_to_bridge_panel },
    { &ship_menu_save_button, &ship_menu_save_panel },
};
static TextOffset s_text_offsets[3] = { { 259, 133 }, { 259, 204 }, { 259, 275 } };
static const char *s_texts[3] = { "Map", "To Bridge", "Save" };
/* skies: language. Where the US executable holds them. */
static const u32 s_text_addresses[3] = { 0x80349528, 0x802B15B0, 0x8034952C };

static inline void draw_list(SpriteGroup *list, u32 state_flags, f32 depth, const Pair *delta, f32 rgb, f32 alpha)
{
    f32 x = list->origin_x_14;
    f32 y = list->origin_y_18;

    list->origin_x_14 += delta->x;
    list->origin_y_18 += delta->y;
    sprite_group_draw_quads_state2_default(list, state_flags, 0, 1, depth, 1.0f, rgb, alpha);
    list->origin_x_14 = x;
    list->origin_y_18 = y;
}

/*
 * worldmap_ship_menu_draw: draws the world map's Map / To Bridge / Save panel.
 *
 * Game: the panel that opens with Z on the world map; its parchment buttons come from the
 *   right half of a 1024x512 RGB5A3 atlas whose left half holds the screen capture.
 * In: state, worldmap_ship_menu_task's menu state (alpha +0x08, the three buttons' enabled bytes
 *   +0x0C and positions +0x14, offsets +0x2C).
 * Out: nothing.
 * Side effects: draws each enabled button's caption text and its two sprite groups (from
 *   ship_menu_textures .. ship_menu_save_button in the retail image, drawn by sprite_group_draw_quads_state2), faded by the
 *   alpha; saves and restores the text colour, scale and depth.
 * Confirmed: seen in the port and Dolphin; crashed as it opened until PR #67, and the
 *   caption did not fade until PR #24 (the development notes, "An override that copies a
 *   unit's pointer-bearing .data"; the development notes;
 *   docs/game/world-map.md, "The Z menu shares a texture with a screen capture").
 */
void worldmap_ship_menu_draw(State *state)
{
    DrawState saved;
    ColorWord color;
    s32 i;
    f32 shade;

    text_style_copy(&saved);
    color.word = 0xFF100800;
    color.bytes[0] = (s32)(255.0f * state->alpha_08);
    /* skies: bytes[0] is the word's most significant byte (the alpha) in retail
     * memory; the colour passed on is that packed ARGB word. */
    color.word = (u32)color.bytes[0] << 24 | 0x100800;
    text_style_set_colour(color.word);
    text_style_set_depth(-1.02f);
    text_style_set_scales(1.0f, 1.0f);
    for (i = 0; i < 3; i++) {
        if (state->enabled_0C[i]) {
            text_queue_at_position((s16)((s32)state->position_14[i].x + s_text_offsets[i].x),
                        (s16)((s32)state->position_14[i].y + s_text_offsets[i].y),
                        skies_language_text_at(s_text_addresses[i], s_texts[i])); /* skies: language */
        }
    }
    text_style_set_colour(saved.color);
    text_style_set_scales(saved.scale_x, saved.scale_y);
    text_style_set_depth(saved.depth);

    for (i = 0; i < 3; i++) {
        if (state->enabled_0C[i]) {
            shade = 0.5f * (state->position_14[i].x / -3.0f);
            shade += 0.5f;
            draw_list(s_buttons[i][1], 1, -2.82f, &state->offset_2C[i], shade, state->alpha_08);
            draw_list(s_buttons[i][0], 0, -2.72f, &state->position_14[i], shade, state->alpha_08);
        }
    }
}

/* --- 0x800D7D60: animate the three-entry ship menu --- */

/*
 * ship_menu_entries_animate: animate the three-entry ship menu.
 *
 * Game: raises the menu's level and moves each enabled entry's four values toward their open or
 *   closed targets, snapping when they arrive.
 * In: the menu state.
 * Out: none.
 * Side effects: writes it.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void ship_menu_entries_animate(ShipMenuEntriesAnimateState *state)
{
    f32 limit = 1.0f;
    s32 i;
    s32 remaining;
    f32 target_first;
    f32 target_second;
    f32 target_third;
    f32 target_fourth;
    f32 previous;
    f32 speed;

    if (limit > state->level_08) {
        state->level_08 += 0.33333334f;
        if (limit < state->level_08) {
            state->level_08 = limit;
        }
    }

    remaining = state->remaining_00;
    i = 0;
    do {
        if (state->enabled_0C[i] != 0) {
            if (remaining == 0) {
                target_fourth = speed = 2.0f;
                target_first = -3.0f;
                target_second = -6.0f;
                target_third = 1.0f;
            } else {
                target_first = target_second = target_third = target_fourth = 0.0f;
                speed = -2.0f;
            }

            previous = state->pairs_14[i].first;
            if (target_first != previous) {
                state->pairs_14[i].first = previous + (-3.0f) / speed;
                previous -= target_first;
                if (0.0f < previous * (state->pairs_14[i].first - target_first)) {
                    state->pairs_14[i].second += -6.0f / speed;
                    state->pairs_14[i + 3].first += 1.0f / speed;
                    state->pairs_14[i + 3].second += 2.0f / speed;
                } else {
                    state->pairs_14[i].first = target_first;
                    state->pairs_14[i].second = target_second;
                    state->pairs_14[i + 3].first = target_third;
                    state->pairs_14[i + 3].second = target_fourth;
                }
            }
            remaining--;
        }
        i++;
    } while (i < 3);
}

/* --- 0x800D7E7C: move the selection in the three-entry ship menu --- */

/* State: selection/count at 0/2, selected entry at 4, enabled flags at 12. */
/*
 * ship_menu_navigate: move the selection in the three-entry ship menu.
 *
 * Game: wraps the selection on up and down; cancel returns -1 and confirm the underlying index of
 *   the selected entry.
 * In: the menu state.
 * Out: the choice, -1 for cancel, or a no-choice value.
 * Side effects: writes it.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s32 ship_menu_navigate(s16 *state) {
    s32 result = 0;

    if (state[1] > 1) {
        s32 index = active_pad_index;
        u32 flags = pad_record_table[index]->pressed;
        s32 previous = state[0];

        if ((flags & 8) != 0 || pad_button_hold_frames[index].field_03 > 0x1E) {
            state[0]--;
        } else if ((flags & 4) != 0 || pad_button_hold_frames[index].field_02 > 0x1E) {
            state[0]++;
        }

        if (state[0] < 0) {
            state[0] = state[1] - 1;
        } else if (state[1] <= state[0]) {
            state[0] = 0;
        }

        if (previous != state[0]) {
            sound_effect_play(1, 1, 0);
        }
    }

    {
        s32 index = active_pad_index;
        u32 *masks = button_action_masks;
        u32 flags = pad_record_table[index]->pressed;

        if ((masks[1] & flags) != 0 || (flags & 0x1000) != 0) {
            result = -1;
        } else if ((masks[0] & flags) != 0) {
            s16 *entry;
            s32 i = 0;
            s32 remaining = state[0];
            entry = state;

            for (;;) {
                if (entry[6] != 0) {
                    if (remaining == 0) {
                        *(s32 *)&state[2] = i;
                    }
                    remaining--;
                }
                i++;
                entry++;
                if (i >= 3) {
                    break;
                }
            }
            result = 1;
            sound_effect_play(1, 1, 2);
        } else {
            result = 0;
        }
    }

    return result;
}

/* --- 0x800D8014: reset the three-entry ship menu --- */

/*
 * ship_menu_reset_for_mode: reset the three-entry ship menu.
 *
 * Game: mode 0 enables all three entries, 1 the first and last, 2 the middle one; lays out the
 *   highlight pairs.
 * In: the menu state, mode.
 * Out: none.
 * Side effects: writes it.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void ship_menu_reset_for_mode(ShipMenuResetForModeState *state)
{
    s8 mode = script_byte_variables[0x11];
    s32 i;
    s32 found;

    switch (mode) {
    case 0:
        if (field_ship_has_bridge_script() == 0) {
            debug_print_compiled_out(ship_menu_reset_for_mode_message1, script_byte_variables[6], mode);
        }
        state->enabled_0C[0] = state->enabled_0C[1] = state->enabled_0C[2] = 1;
        state->mode_02 = 3;
        break;
    case 1:
        state->enabled_0C[0] = 1;
        state->enabled_0C[1] = 0;
        state->enabled_0C[2] = 1;
        state->mode_02 = 2;
        break;
    case 2:
        if (field_ship_has_bridge_script() == 0) {
            debug_print_compiled_out(ship_menu_reset_for_mode_message1, script_byte_variables[6], mode);
        }
        state->enabled_0C[0] = 0;
        state->enabled_0C[1] = 1;
        state->enabled_0C[2] = 0;
        state->mode_02 = 1;
        break;
    default:
        debug_print_compiled_out(ship_menu_reset_for_mode_message2, mode);
        break;
    }

    state->remaining_00 = found = i = 0;
    state->selected_04 = found;
    do {
        if (found == 0 && state->enabled_0C[i] != 0) {
            state->pairs_14[i].first = -3.0f;
            found++;
            state->pairs_14[i].second = -6.0f;
            state->pairs_14[i + 3].first = 1.0f;
            state->pairs_14[i + 3].second = 2.0f;
        } else {
            state->pairs_14[i].first = state->pairs_14[i].second = state->pairs_14[i + 3].first = state->pairs_14[i + 3].second = 0.0f;
        }
        i++;
    } while (i < 3);

    pad_button_hold_frames[active_pad_index].field_03 = 0;
    pad_button_hold_frames[active_pad_index].field_02 = 0;
    state->level_08 = 0.0f;
}

/* --- 0x800D81E8: frame hook registered by encounter_scene_task_start (deferred_callback_register) --- */

/* Frame hook registered by encounter_scene_task_start (deferred_callback_register): reloads the screen
 * texture and draws the full-screen copy at depth -2.92, opacity 1.0. */
void encounter_scene_frame_hook(void) {
    capture_copy_frame();
    capture_draw_overlay(-2.92f, 1.0f);
}

/* --- 0x800D8214: world map ship menu task (Z) --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Departure from the decomp: the task
 * header is the host SkiesTask (task.h), so the task's root layer index (retail
 * +0x14, which the decomp's view declares before the flags) is at host +0x64, the
 * flags and state at their retail +0x18/+0x19 and slot 0 at host +0x28.
 *
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008 and Decision 0009 (task header).
 *
 * Limits the scheduler to the task's layer and runs the menu: opens it (or skips to
 * the chosen action when ship_menu_open_to_map is set), takes the choice, fades, then opens
 * the Map (worldmap_screen_state_create; inferred from the panel's order), goes to the bridge
 * (field_ship_bridge_script_start) or sets the save request (ship_route_transition_request_fixed); a cancel fades the menu out.
 * On exit restores the layer limit and kills the task. Draws the camera and menu
 * while visible.
 */

/*
 * worldmap_ship_menu_task: the world map's ship menu task (Z): Map, To Bridge or Save.
 *
 * Game: the menu Z opens on the world map. Choice 1 goes to the bridge (field_ship_bridge_script_start); choice
 *   2 sets the save request (ship_route_transition_request_fixed), and the scene's save task opens the save menu
 *   with location 0x3C. Choice 0 calls worldmap_screen_state_create, which allocates the world map block
 *   worldmap_screen_state (the Map screen, inferred from the panel's order).
 * In: menu_task, the menu task (state +0x19, menu state at +0x24); ship_menu_open_to_map (skip to the
 *   chosen action; 2, the port's own, skips to Save for --save-anywhere), reset_in_progress (force close).
 * Out: nothing.
 * Side effects: limits the scheduler to the task's layer, fades, draws the panel
 *   (worldmap_ship_menu_draw) and camera, and on exit restores the layer limit and kills the task.
 * Confirmed: read from code; the save path is the one --save-anywhere mirrors (decision
 *   0017, docs/decisions/0017-save-anywhere.md).
 */
void worldmap_ship_menu_task(WorldmapShipMenuTaskObj *menu_task) {
    WorldmapShipMenuTaskState *state;
    s32 do_camera;
    s32 do_draw;
    s32 result;

    do_camera = 1;
    do_draw = 1;
    state = menu_task->field_24;

    if (reset_in_progress != 0) {
        menu_task->state_19 = 9;
    }

    switch (menu_task->state_19) {
    case 0:
    case 0xFE:
        task_set_index_limit(menu_task->field_14);
        ship_menu_reset_for_mode(menu_task->field_24);
        sound_sequences_scale_master(-0x1F);
        /* skies: 2 is --save-anywhere's: as if Save were chosen, where the story lets the panel have it */
        if (ship_menu_open_to_map != 0 &&
            (ship_menu_open_to_map != 2 || ((ShipMenuResetForModeState *)state)->enabled_0C[2] != 0)) {
            state->field_04 = ship_menu_open_to_map == 2 ? 2 : 0;
            menu_task->state_19 = 2;
            break;
        }
        menu_task->state_19 = 1;
    case 1:
        ship_menu_entries_animate(state);
        result = ship_menu_navigate(state);
        if (result != 0) {
            s32 next_state = 2;
            if (result < 0) {
                next_state = 6;
            }
            menu_task->state_19 = next_state;
        }
        break;
    case 2:
        fade_start_to_black(15.0f);
        menu_task->state_19 = 3;
        break;
    case 3:
        if (screen_fading == 0) {
            do_camera = 0;
            do_draw = 0;
            if (state->field_04 == 0) {
                worldmap_screen_state_create();
                menu_task->state_19 = 4;
            } else if (state->field_04 == 1) {
                field_ship_bridge_script_start();
                menu_task->state_19 = 9;
            } else {
                menu_task->state_19 = 8;
                ship_route_transition_request_fixed();
            }
        }
        break;
    case 4:
        do_camera = 0;
        do_draw = 0;
        if (worldmap_screen_open == 0) {
            fade_start_from_black(15.0f);
            state->field_08 = 0.0f;
            menu_task->state_19 = 5;
        }
        break;
    case 5:
        do_draw = 0;
        if (screen_fading == 0) {
            menu_task->state_19 = 9;
        }
        break;
    case 6:
        menu_task->state_19 = 7;
    case 7: {
        f32 limit = 0.0f;
        f32 value = state->field_08;
        state->field_08 = value - 0.33333334f;
        if (limit >= state->field_08) {
            menu_task->state_19 = 9;
        }
        break;
    }
    case 8:
        if (save_requested != 0) {
            do_draw = 0;
            do_camera = 0;
            break;
        }
    default:
        task_set_index_limit(0x7FFFFFFF);
        field_menu_allowed = 1;
        player_input_diverted = 0;
        sound_sequences_apply_levels();
        menu_task->flags_18 |= 0x40;
        return;
    }

    if (do_camera != 0) {
        capture_draw_overlay(-2.92f, 0.5f * (1.0f - state->field_08) + 0.5f);
    }
    if (do_draw != 0) {
        worldmap_ship_menu_draw(state);
    }
    camera_capture_target();
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x800D84AC: start the encounter scene task --- */

/*
 * Departure from the decomp: retail
 * puts the task's 0x44-byte payload at task +0x28, over the header's last slots and
 * into the 0x44 bytes the creator adds. With the host header (task.h) the slots end
 * at +0x58, where the scheduler link follows, so a payload at host +0x30 would
 * overwrite the link; the payload goes at SKIES_TASK_PAYLOAD (host +0x80), inside
 * the room task_create_payload_after_parent allocates. worldmap_ship_menu_task reaches it only through slot 0.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009 (task header).
 *
 * Unless an encounter, event or scene is already running: when the scene file is
 * present (texture_cache_find_record) and the deferred callback encounter_scene_frame_hook is queued, creates the
 * scene task (worldmap_ship_menu_task) under task_layer0, marks the scene running with `open_to_map`
 * as its kind and returns 1; else 0.
 */

s32 encounter_scene_task_start(s32 open_to_map) {
    s32 result = 0;
    EncounterSceneTaskStartTask *task;

    if (encounter_scheduler_state == 0 &&
        (event_flag_bits.flags_84 & 0x80000000U) == 0 &&
        field_menu_open == 0 &&
        player_input_diverted == 0) {
        if (texture_cache_find_record(0x1869E) != 0 &&
            deferred_callback_register(encounter_scene_frame_hook, 0) != 0) {
            task = task_create_payload_after_parent(task_layer0, worldmap_ship_menu_task, 0x44);
            if (task != 0) {
                task->payload_24 = (u8 *)SKIES_TASK_PAYLOAD(task);
                field_menu_allowed = 0;
                player_input_diverted = 1;
                ship_menu_open_to_map = open_to_map;
                result = 1;
            }
        }
    }

    return result;
}
