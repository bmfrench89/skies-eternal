/*
 * map_object_anim: a map object's colour keys and animated texture.
 */

#include "anim_texture.h"
#include "pad_record.h"
#include "field_actor.h"

typedef signed short s16;

typedef signed int s32;
typedef float f32;
typedef unsigned char u8;
typedef unsigned int u32;
typedef unsigned short u16;

typedef struct ModlightObjectTaskObject {
    u8 pad_00[0x19];
    u8 status_19;
    u8 pad_1A[0xA];
    void *route_24;
} ModlightObjectTaskObject;

typedef struct FloorFlagTriggerSetupRecord {
    u32 kind_00;
    char pad_04[0x20];
    u32 value_24;
} FloorFlagTriggerSetupRecord;

typedef struct FloorFlagTriggerSetupItem {
    char pad_00[0x04];
    u32 id_04;
    char pad_08[0x08];
    unsigned int record_10 /* guest address: FloorFlagTriggerSetupRecord * */;
} FloorFlagTriggerSetupItem;

typedef struct FloorFlagTriggerSetupObject {
    char pad_00[0x1B8];
    unsigned int handle_1B8 /* guest address: void * */;
    char pad_1BC[0x0C];
    unsigned int item_1C8 /* guest address: FloorFlagTriggerSetupItem * */;
    char pad_1CC[0x70];
    u32 value_23C;
} FloorFlagTriggerSetupObject;

typedef struct FloorFlagTriggerTaskObject {
    u8 pad_00[0x19];
    u8 status_19;
    u8 pad_1A[0xA];
    FieldActor *route_24;
} FloorFlagTriggerTaskObject;

typedef struct ToggleObjectTaskWhenOffRoute {
    u8 pad_00[0x100];
    unsigned int resource_100 /* guest address: void * */;
} ToggleObjectTaskWhenOffRoute;

typedef struct ToggleObjectTaskWhenOffObject {
    u8 pad_00[0x19];
    u8 status_19;
    u8 pad_1A[0xA];
    ToggleObjectTaskWhenOffRoute *route_24;
} ToggleObjectTaskWhenOffObject;

typedef struct ToggleButtonTaskObject {
    u8 reserved_00[0x19];
    u8 status_19;
} ToggleButtonTaskObject;

extern char floor_flag_trigger_setup_message1[];
extern char floor_flag_trigger_setup_message2[];
extern u32 event_flag_bits[];
extern void *map_object_draw_toggle;
extern int player_ship_placed;
extern FieldActor *player_actor;
extern u8 uv_manager;

extern void route_task_release_models(ModlightObjectTaskObject *object);
extern int object_textures_register(void *object);
extern void map_object_take_textures(void *object, AnimTextureRange *record);
extern int fade_layer_object_shown(void *route);
extern void route_task_release(FloorFlagTriggerTaskObject *object);
extern u32 actor_poll_sync_record(FieldActor *route);
extern void debug_print_compiled_out(const char *format, ...);
extern void keyframe_animation_advance(void *state);
extern void keyframe_animation_start(void *animation, const void *table, s32 count, s32 mode);
extern void *texture_slot_allocate_placeholder(void);
extern s32 texture_slot_release(void *manager, void *allocation);
extern void *texture_slot_acquire(void *manager, void *key, void *resource, void *other, void *point);
extern void arena_free_list0_clone(void *resource);
extern void route_update_detailed_draw_and_animate(void *object);
extern void route_update_simple_draw_and_animate(void *object);
extern void route_object_draw_plain_wrapped(void *object);
extern void actor_switch_motion(s32 index, void *state, float value);
extern void texcoord_translate_tree(void *object, int first, int second, int mode);
extern int ground_floor_position(const f32 *vector, void *resource);
extern void *ground_probe_state_new(int first, int second, int third);
extern s32 texture_cache_register_list(void *resource);

s32 map_object_step_colour_keys(AnimTextureActor *object);
int map_object_step_texture(AnimTextureActor *object);
void map_object_texture_setup(AnimTextureActor *object);
void modlight_object_task(ModlightObjectTaskObject *object);
int floor_flag_trigger_setup(FloorFlagTriggerSetupObject *object);
void floor_flag_trigger_task(FloorFlagTriggerTaskObject *object);
void toggle_object_task_when_off(ToggleObjectTaskWhenOffObject *object);
void toggle_object_task_when_on(ToggleObjectTaskWhenOffObject *object);
void toggle_button_task(ToggleButtonTaskObject *object);

/* --- 0x800C5C14: step a map object's colour keys --- */

/*
 * Departure from the decomp: the
 * actor (the task's 0x270-byte payload) keeps its retail layout, so its colour table
 * slot (+0x264) holds a guest address (guest.h), read through HOST(); the decomp read
 * it as an 8-byte pointer. The table is map_object_texture_setup's command-4 payload, in host
 * order by words (model_data.c), so its count halfword and each key's colour bytes
 * are read where each word's conversion puts them (halfwords at offset ^ 2, bytes at
 * offset ^ 3); each key's duration is a whole word: anim_texture.h.
 * Port rule: preserve retail ABI and data assumptions (Endianness and
 * serialized data; see the development notes); Decision 0008 and Decision 0009 (actor
 * layout).
 *
 * At the end of a key takes its target colour as the current one, moves to the next
 * key (wrapping at the table's count) and takes its colour as the target and its
 * duration as the phase; otherwise eases the colour (+0x20..+0x28) toward the target.
 * Returns 3.
 */

s32 map_object_step_colour_keys(AnimTextureActor *object)
{
    s16 *index = &object->colour_index_200;
    s16 *phase = &object->colour_phase_202;
    f32 *current = object->colour_020;
    f32 *target = object->colour_target_250;

    if (*phase <= 1) {
        AnimTextureColourTable *table;
        AnimTextureColourKey *keys;
        AnimTextureColourKey *key;

        current[0] = target[0];
        current[1] = target[1];
        current[2] = target[2];

        table = (AnimTextureColourTable *)HOST(object->colour_keys_264);

        ++*index;
        keys = table->keys_08;

        {
            s16 count = ((AnimTextureColourTable *)HOST(object->colour_keys_264))->count_04;

            if (count <= *index) {
                *index = 0;
            }
        }

        key = keys + *index;
        target[0] = (f32)(key->red_01 - 255) / 255.0f;
        target[1] = (f32)(key->green_02 - 255) / 255.0f;
        target[2] = (f32)(key->blue_03 - 255) / 255.0f;
        *phase = key->duration_04;
    } else {
        f32 fraction = *phase;

        current[0] += (target[0] - current[0]) / fraction;
        current[1] += (target[1] - current[1]) / fraction;
        current[2] += (target[2] - current[2]) / fraction;
        --*phase;
    }

    return 3;
}

/* --- 0x800C5D78: step a map object's animated texture each frame --- */

/*
 * Departure from the decomp: the actor (the task's 0x270-byte payload) keeps its retail layout, so its
 * model (+0xE4), motion (+0xE8), animation state (+0x1B0) and alpha table (+0x25C)
 * slots hold guest addresses (guest.h), read through HOST(); the decomp read them as
 * 8-byte pointers. The alpha table is map_object_texture_setup's command-3 payload, in host order
 * by words (model_data.c), so its count byte and each key's halfwords are read where
 * each word's conversion puts them (bytes at offset ^ 3, halfwords at offset ^ 2):
 * anim_texture.h.
 * Port rule: preserve retail ABI and data assumptions (Endianness and
 * serialized data; see the development notes); Decision 0008 and Decision 0009 (actor
 * layout).
 *
 * Flag 1: draws through the motion (route_update_detailed_draw_and_animate) or without one (route_update_simple_draw_and_animate) and
 * steps the animation state (keyframe_animation_advance); otherwise draws plainly (route_object_draw_plain_wrapped).
 * Flag 2: at the end of a key moves to the next alpha key (wrapping at the count) and
 * takes its target and frames, otherwise eases the alpha toward the target. Flag 4
 * steps the colour (map_object_step_colour_keys); flag 8 applies the texture range (texcoord_translate_tree).
 * Returns 1.
 */

int map_object_step_texture(AnimTextureActor *object)
{
    if ((object->flags_188 & 1) != 0) {
        if (object->motion_0E8 != 0) {
            route_update_detailed_draw_and_animate(object);
        } else {
            route_update_simple_draw_and_animate(object);
        }
        keyframe_animation_advance(HOST(object->animation_1B0));
    } else {
        route_object_draw_plain_wrapped(object);
    }

    if ((object->flags_188 & 2) != 0) {
        s16 *index = &object->alpha_index_1FC;
        s16 *phase = &object->alpha_phase_1FE;

        if (*phase <= 1) {
            AnimTextureAlphaTable *table;
            AnimTextureAlphaKey *keys;

            object->alpha_01C = object->alpha_target_24C;
            table = (AnimTextureAlphaTable *)HOST(object->alpha_keys_25C);
            ++*index;
            keys = table->keys_04;

            {
                s16 count = ((AnimTextureAlphaTable *)HOST(object->alpha_keys_25C))->count_00;
                if (*index >= count) {
                    *index = 0;
                }
            }

            keys += *index;
            object->alpha_target_24C = (float)(keys->alpha_00 - 255) / 255.0f;
            *phase = keys->frames_02;
        } else {
            object->alpha_01C +=
                (object->alpha_target_24C - object->alpha_01C) / (float)*phase;
            --*phase;
        }
    }

    if ((object->flags_188 & 4) != 0) {
        map_object_step_colour_keys(object);
    }

    if ((object->flags_188 & 8) != 0) {
        texcoord_translate_tree(HOST(object->model_0E4), object->range_first_206,
                    object->range_second_208, object->range_mode_204);
    }

    return 1;
}

/* --- 0x800C5EE8: map object animated texture setup --- */

/*
 * Departure from the decomp: the actor (the task's 0x270-byte payload) keeps its retail
 * layout, so its model (+0xE4), texture list (+0x100), texture resource (+0x1AC),
 * animation state (+0x1B0), record (+0x1C8) and table (+0x25C, +0x260, +0x264) slots
 * hold guest addresses (guest.h), read through HOST() and stored through GUEST(), as
 * route_task_release_models releases them; so do the record's parameter list (+0x10), chunk list
 * (+0x1C) and texture list (+0x20), and the list's count at +0x04 is a u32. The
 * decomp read and wrote each slot as an 8-byte pointer. The commands from the
 * parameter list's +0x34 are in host order by words (model_data.c converts commands
 * only from +0x24), so the command headers and payloads are read where each word's
 * conversion puts their halfwords (offset ^ 2) and bytes (offset ^ 3), and the key
 * lookup walks the headers in that order (command_record_find_key reads them in retail order,
 * so it took the key as the length): anim_texture.h.
 * Port rule: preserve retail ABI and data assumptions (Endianness and
 * serialized data; see the development notes); Decision 0008 and Decision 0009 (actor
 * layout).
 *
 * With more than ten parameters and a texture size (parameter words +0x28/+0x2C,
 * cleared when only the first is positive), registers the record's texture list (or
 * the actor's when the record has none), makes the texture resource of that size
 * (texture_slot_acquire; any size for a negative width) and its animation state, dropping the
 * resource when the state fails, and keeps the list; otherwise takes the actor's own
 * list (object_textures_register). With a chunk list, starts motion 0 over the duration in word
 * +0x30. With more than twelve parameters takes the record's commands: 2, the
 * animation data (when its length checks out and there is an animation state); 3,
 * the alpha keys; 4, the colour keys; 5, a one-word texture range (map_object_take_textures),
 * setting flags 1, 2, 4 at +0x188 as each one starts.
 */

/* command_record_find_key over headers in host order by words: the command with key `value`,
 * stopping at a zero key, or null. No length bound, as retail. */
static AnimTextureCommand *map_object_texture_setup_find(AnimTextureCommand *record, int value_wide)
{
    s16 value = (s16)value_wide; /* narrowed on entry, as on PowerPC (decision 0013) */
    if (record == 0) {
        return 0;
    }
    while (record->key_02 != 0) {
        if (value == record->key_02) {
            break;
        }
        record = (AnimTextureCommand *)((char *)record + ((record->length_00 + 1) << 2));
    }
    if (value == record->key_02) {
        return record;
    }
    return 0;
}

/*
 * map_object_texture_setup: sets up a map object's animated texture from its record.
 *
 * Game: map objects with animated textures (the modlight task modlight_object_task calls it in state 0);
 *   no route had reached it when it was fixed.
 * In: object (the actor: model +0xE4, texture list +0x100, record +0x1C8); the record's
 *   parameter list (texture size words +0x28/+0x2C, duration +0x30, commands from +0x34).
 * Out: nothing.
 * Side effects: registers the texture list, makes the texture resource (texture_slot_acquire) and its
 *   animation state at +0x1AC/+0x1B0, starts motion 0, and takes the record's commands 2 to 5
 *   (animation data, alpha keys, colour keys, texture range) into +0x25C..+0x264, setting flags
 *   1, 2, 4 at +0x188.
 * Confirmed: read from code; fixed in the never-run audit (PR #85; docs/coverage.md, which
 *   notes animated_texture_actor_setup may need the same word-converted key lookup).
 */
void map_object_texture_setup(AnimTextureActor *object)
{
    AnimTextureRecord *state;
    AnimTextureParameters *definition;
    u8 *resource;
    s32 value;

    value = 0;
    state = (AnimTextureRecord *)HOST(object->record_1C8);
    definition = (AnimTextureParameters *)HOST(state->parameters_10);

    if (definition->count_00 > 10U) {
        value = definition->width_28;
        if (value > 0 && definition->height_2C <= 0) {
            value = 0;
        }
    }

    if (value != 0) {
        resource = (u8 *)HOST(object->textures_100);
        {
            u8 *candidate = (u8 *)HOST(state->textures_20);
            if (candidate != 0 && *(u32 *)(candidate + 4) != 0) {
                resource = candidate;
            }
        }

        texture_cache_register_list(resource);
        if (value < 0) {
            object->resource_1AC =
                GUEST(texture_slot_acquire(&uv_manager, HOST(object->model_0E4),
                                  HOST(object->textures_100), resource, 0));
        } else {
            s16 point[2];

            point[0] = (s16)value;
            point[1] = (s16)definition->height_2C;
            object->resource_1AC =
                GUEST(texture_slot_acquire(&uv_manager, HOST(object->model_0E4),
                                  HOST(object->textures_100), resource, point));
        }

        if (object->resource_1AC != 0) {
            object->animation_1B0 = GUEST(texture_slot_allocate_placeholder());
            if (object->animation_1B0 == 0) {
                texture_slot_release(&uv_manager, HOST(object->resource_1AC));
                object->resource_1AC = 0;
            }
        }
        object->textures_100 = GUEST(resource);
    } else {
        object_textures_register(object);
    }

    if (*(u32 *)HOST(state->chunks_1C) != 0) {
        s32 duration;

        duration = definition->count_00 > 11U ? definition->duration_30 : 1;
        actor_switch_motion(0, object, (float)duration / 100.0f);
    }

    if (definition->count_00 > 12U) {
        AnimTextureCommand *entry;

        if (object->resource_1AC != 0) {
            entry = map_object_texture_setup_find(definition->commands_34, 2);
            if (entry != 0) {
                AnimTextureFrames *point = (AnimTextureFrames *)(entry + 1);
                s32 words = ((point->count_00 - 1) * 4 + 8) / 4;
                if (words == entry->length_00) {
                    if (object->animation_1B0 != 0) {
                        object->animation_data_260 = GUEST(point);
                        keyframe_animation_start(HOST(object->animation_1B0),
                                    (u8 *)point + 4, point->count_00, 1);
                        object->flags_188 |= 1;
                    } else {
                        object->flags_188 &= ~1;
                    }
                }
            }
        }

        entry = map_object_texture_setup_find(definition->commands_34, 3);
        if (entry != 0) {
            AnimTextureAlphaTable *point = (AnimTextureAlphaTable *)(entry + 1);
            s32 words = ((point->count_00 - 1) * 4 + 8) / 4;
            if (words == entry->length_00) {
                object->alpha_keys_25C = GUEST(point);
                object->alpha_index_1FC = 0;
                object->alpha_01C = (float)(point->alpha_01 - 255) / 255.0f;
                object->alpha_target_24C =
                    (float)(point->keys_04[0].alpha_00 - 255) / 255.0f;
                object->alpha_phase_1FE = point->keys_04[0].frames_02;
                object->flags_188 |= 2;
            }
        }

        entry = map_object_texture_setup_find(definition->commands_34, 4);
        if (entry != 0) {
            AnimTextureColourTable *point = (AnimTextureColourTable *)(entry + 1);
            s32 words = ((point->count_04 - 1) * 8 + 16) / 4;
            if (words == entry->length_00) {
                object->colour_keys_264 = GUEST(point);
                object->colour_index_200 = 0;
                object->colour_020[0] = (float)(point->red_01 - 255) / 255.0f;
                object->colour_020[1] = (float)(point->green_02 - 255) / 255.0f;
                object->colour_020[2] = (float)(point->blue_03 - 255) / 255.0f;
                object->colour_target_250[0] =
                    (float)(point->keys_08[0].red_01 - 255) / 255.0f;
                object->colour_target_250[1] =
                    (float)(point->keys_08[0].green_02 - 255) / 255.0f;
                object->colour_target_250[2] =
                    (float)(point->keys_08[0].blue_03 - 255) / 255.0f;
                /* The stored phase is the low half of the big-endian word. */
                object->colour_phase_202 = (s16)point->keys_08[0].duration_04;
                object->flags_188 |= 4;
            }
        }

        entry = map_object_texture_setup_find(definition->commands_34, 5);
        if (entry != 0) {
            AnimTextureRange *point = (AnimTextureRange *)(entry + 1);

            if ((u32)entry->length_00 == 1U) {
                map_object_take_textures(object, point);
            }
        }
    }
}

/* --- 0x800C6310: the modlight task (map object animated texture) --- */

void modlight_object_task(ModlightObjectTaskObject *object)
{
    void *route = object->route_24;

    switch (object->status_19) {
    case 0:
    case 0xFE:
        map_object_texture_setup(route);
        object->status_19 = 1;
        break;
    case 1:
        if (fade_layer_object_shown(route) != 0) {
            map_object_step_texture(route);
        }
        break;
    default:
        route_task_release_models(object);
        break;
    }
}

/* --- 0x800C63A4: set up a trigger that sets a flag on a floor --- */

/*
 * floor_flag_trigger_setup: set up a trigger that sets a flag on a floor.
 *
 * Game: takes the game flag (0x600 to 0x77F) from parameter 9 and makes a ground probe for the
 *   trigger's own floor id.
 * In: the object.
 * Out: 1 when ready, else 0.
 * Side effects: allocates.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
int floor_flag_trigger_setup(FloorFlagTriggerSetupObject *object)
{
    int result = 0;
    FloorFlagTriggerSetupItem *item = ((FloorFlagTriggerSetupItem *)skies_host_address(object->item_1C8));
    FloorFlagTriggerSetupRecord *record;
    u32 value;

    if (item != 0) {
        record = ((FloorFlagTriggerSetupRecord *)skies_host_address(item->record_10));
        if (record != 0) {
            if (record->kind_00 == 9) {
                value = record->value_24;
                if (value >= 0x600 && value <= 0x77F) {
                    object->value_23C = value;
                    object->handle_1B8 = skies_guest_address(ground_probe_state_new(0xFFFF, (u16)item->id_04, 2));
                    if (object->handle_1B8 != 0) {
                        result = 1;
                    }
                } else {
                    debug_print_compiled_out(floor_flag_trigger_setup_message1, item->id_04, value);
                }
            } else {
                debug_print_compiled_out(floor_flag_trigger_setup_message2, item->id_04);
            }
        }
    }
    return result;
}

/* --- 0x800C6474: task of a trigger that sets a flag when the player steps on its floor --- */

/*
 * floor_flag_trigger_task: task of a trigger that sets a flag when the player steps on its floor.
 *
 * Game: once the player exists: sets its game flag when the player stands on the named floor and
 *   re-arms when they step off; a sync record can hold it.
 * In: the task record (state byte +0x19; its object at +0x24).
 * Out: none.
 * Side effects: writes the task and its object; releases them at the end.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void floor_flag_trigger_task(FloorFlagTriggerTaskObject *object)
{
    FieldActor *route = object->route_24;
    u32 route_state = actor_poll_sync_record(route);

    switch (object->status_19) {
    case 0:
    case 1:
    case 0xFE:
        if (player_actor == 0 || player_ship_placed == 0) {
            object->status_19 = 1;
            break;
        }
    case 2:
        if (floor_flag_trigger_setup(route) != 0) {
            if (route_state == 2) {
                object->status_19 = 5;
            } else {
                object->status_19 = 3;
            }
        } else {
            object->status_19 = 6;
        }
        break;
    case 3:
        if (route_state == 2) {
            object->status_19 = 5;
        } else {
            f32 vector[3];
            route_state = 0;

            vector[0] = player_actor->position.x;
            vector[1] = player_actor->position.y;
            vector[2] = player_actor->position.z;
            if (ground_floor_position(vector, ((void *)skies_host_address(route->collision))) != 0) {
                u32 *table = event_flag_bits;

                route_state = 1;
                table[route->work >> 5] |=
                    1 << (route->work & 0x1F);
            }
            if ((int)route_state != 0) {
                object->status_19 = 4;
            }
        }
        break;
    case 4:
        if (route_state == 2) {
            object->status_19 = 5;
        } else {
            f32 vector[3];

            vector[0] = player_actor->position.x;
            vector[1] = player_actor->position.y;
            vector[2] = player_actor->position.z;
            route_state = 0;
            if (ground_floor_position(vector, ((void *)skies_host_address(route->collision))) == 0) {
                route_state = 1;
            }
            if ((int)route_state != 0) {
                object->status_19 = 3;
            }
        }
        break;
    case 5:
        {
            int active = event_flag_bits[route->work >> 5] &
                         (1 << (route->work & 0x1F));
            active = (u32)(-active | active) >> 31;

            if (active == 0 && route_state == 1) {
                f32 vector[3];
                route_state = 0;

                vector[0] = player_actor->position.x;
                vector[1] = player_actor->position.y;
                vector[2] = player_actor->position.z;
                if (ground_floor_position(vector, ((void *)skies_host_address(route->collision))) != 0) {
                    u32 *table = event_flag_bits;

                    route_state = 1;
                    table[route->work >> 5] |=
                        1 << (route->work & 0x1F);
                }
                if ((int)route_state != 0) {
                    object->status_19 = 4;
                } else {
                    object->status_19 = 3;
                }
            }
        }
        break;
    case 6:
        break;
    default:
        if (route->collision != 0) {
            arena_free_list0_clone(((void *)skies_host_address(route->collision)));
            route->collision = 0;
        }
        route_task_release(object);
        break;
    }
}

/* --- 0x800C6724: task of an object drawn while the toggle is off --- */

/*
 * toggle_object_task_when_off: task of an object drawn while the toggle is off.
 *
 * Game: draws the object while map_object_draw_toggle is 0.
 * In: the task record (state byte +0x19; its object at +0x24).
 * Out: none.
 * Side effects: writes the task and its object; releases them at the end.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void toggle_object_task_when_off(ToggleObjectTaskWhenOffObject *object)
{
    ToggleObjectTaskWhenOffRoute *route = object->route_24;

    switch (object->status_19) {
    case 0:
        if (route->resource_100 != 0) {
            texture_cache_register_list(((void *)skies_host_address(route->resource_100)));
        }
        object->status_19 = 1;
        break;
    case 1:
        if (map_object_draw_toggle == 0) {
            route_object_draw_plain_wrapped(route);
        }
        break;
    case 2:
    case 0xFE:
        break;
    }
}

/* --- 0x800C67A8: task of an object drawn while the toggle is on --- */

/*
 * toggle_object_task_when_on: task of an object drawn while the toggle is on.
 *
 * Game: draws the object while map_object_draw_toggle is not 0.
 * In: the task record (state byte +0x19; its object at +0x24).
 * Out: none.
 * Side effects: writes the task and its object; releases them at the end.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void toggle_object_task_when_on(ToggleObjectTaskWhenOffObject *object)
{
    ToggleObjectTaskWhenOffRoute *route = object->route_24;

    switch (object->status_19) {
    case 0:
        if (route->resource_100 != 0) {
            texture_cache_register_list(((void *)skies_host_address(route->resource_100)));
        }
        object->status_19 = 1;
        break;
    case 1:
        if (map_object_draw_toggle != 0) {
            route_object_draw_plain_wrapped(route);
        }
        break;
    case 2:
    case 0xFE:
        break;
    }
}

/* --- 0x800C682C: task that flips the toggle on a button --- */

/*
 * toggle_button_task: task that flips the toggle on a button.
 *
 * Game: clears map_object_draw_toggle at the start and inverts it when controller 1 presses button 0x100.
 * In: the task record (state byte +0x19; its object at +0x24).
 * Out: none.
 * Side effects: writes the task and its object; releases them at the end.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void toggle_button_task(ToggleButtonTaskObject *object) {
    switch (object->status_19) {
    case 0:
        (*(u32 *)&map_object_draw_toggle) = 0;
        object->status_19 = 1;
    case 1:
        if ((pad_record_table[0]->pressed & 0x100) != 0) {
            (*(u32 *)&map_object_draw_toggle) = ~(*(u32 *)&map_object_draw_toggle);
        }
        break;
    case 2:
    case 0xFE:
        break;
    }
}
