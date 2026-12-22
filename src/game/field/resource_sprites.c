/*
 * resource_sprites: sprite groups drawn with the textures of the four resource slots..
 */

#include "guest.h"

typedef float f32;
typedef unsigned int u32;
typedef signed char s8;
typedef signed int s32;
typedef unsigned char u8;
typedef double f64;

typedef struct SpriteGroupDrawSlot3UnkArg {
    void* list;
    f32 field04;
    f32 field08;
    u32 flags;
    u32 mode;
    f32 field14;
    f32 field18;
} SpriteGroupDrawSlot3UnkArg;

typedef struct SpriteGroupDrawSlot3UnkHolder {
    int field00; /* the record count */
    GuestPtr field04; /* the records */
} SpriteGroupDrawSlot3UnkHolder;

typedef struct SpriteGroupDrawSlot3UnkDraw {
    unsigned char pad00[0x20];
    GuestPtr field20;
} SpriteGroupDrawSlot3UnkDraw;

typedef struct ResourceSlotsReleaseModelsNested {
    u8 pad_00[0x20];
    GuestPtr resource_20;
} ResourceSlotsReleaseModelsNested;

typedef struct ResourceSlotsReleaseModelsOwner {
    u8 pad_00[4];
    GuestPtr nested_04; /* ResourceSlotsReleaseModelsNested[] */
} ResourceSlotsReleaseModelsOwner;

typedef struct ResourceSlotLoadModelModel {
    unsigned char pad_00[0x20];
    GuestPtr model_20;
} ResourceSlotLoadModelModel;

typedef struct ResourceSlotLoadModelResource {
    unsigned char pad_00[4];
    GuestPtr owner_04; /* ResourceSlotLoadModelModel[] */
} ResourceSlotLoadModelResource;

typedef struct SailingPanelSlideStepState {
    u8 pad_00;
    s8 done_01;
    s8 kind_02;
    u8 pad_03;
    f32 values_04[7];
    f32 target_20;
    u8 pad_24[0x0C];
    f32 current_30;
    f32 minimum_34;
    f32 threshold_38;
    f32 acceleration_3C;
    f32 limit_40;
    f32 velocity_44;
} SailingPanelSlideStepState;

typedef struct SailingPanelSlideStepNode {
    u8 pad_00[0x24];
    SailingPanelSlideStepState *state_24;
} SailingPanelSlideStepNode;

_Static_assert(__builtin_offsetof(SpriteGroupDrawSlot3UnkHolder, field04) == 0x04, "the model file's records word is +0x04 (model_data.h)");
_Static_assert(__builtin_offsetof(SpriteGroupDrawSlot3UnkDraw, field20) == 0x20, "a record's texture list is +0x20 (model_data.h)");
_Static_assert(__builtin_offsetof(ResourceSlotsReleaseModelsOwner, nested_04) == 0x04, "the model file's records word is +0x04 (model_data.h)");
_Static_assert(__builtin_offsetof(ResourceSlotsReleaseModelsNested, resource_20) == 0x20, "a record's texture list is +0x20 (model_data.h)");
_Static_assert(__builtin_offsetof(ResourceSlotLoadModelResource, owner_04) == 0x04, "the model file's records word is +0x04 (model_data.h)");
_Static_assert(__builtin_offsetof(ResourceSlotLoadModelModel, model_20) == 0x20, "a record's texture list is +0x20 (model_data.h)");

extern const char resource_slot_load_model_format[];
extern signed char script_byte_variables[];
extern SpriteGroupDrawSlot3UnkHolder* resource_slot0;
extern SpriteGroupDrawSlot3UnkHolder* resource_slot1;
extern SpriteGroupDrawSlot3UnkHolder* resource_slot2;
extern SpriteGroupDrawSlot3UnkHolder* resource_slot3;
extern SailingPanelSlideStepNode *altitude_panel_node;

extern f64 __fabs(f64 value);
extern s32 interpolation_step_two_axis(f32 *interpolation);
extern void interpolation_target_set_six(f32 *interpolation, f32 x, f32 y);
extern void altitude_panel_draw(void);
extern void altitude_panel_request_close(void);
extern void altitude_panel_create_task(int value);
extern void camera_angle_panel_request_close(void);
extern void camera_angle_panel_create_task(int value);
extern void sailing_panel_request_close(void);
extern void sailing_panel_create_task(int value);
extern void sprite_group_emit_to_ring_logo(void*, u32, u32, f32, f32, f32, f32, f32, f32, void*);
extern ResourceSlotLoadModelResource *model_load_with_textures(char *name);
extern void arena_free_list0_clone(void *resource);
extern void texture_cache_release_list(void *resource, int mode);
extern void texture_cache_register_list(void *model);
extern int fn_8025CB24(char *destination, const char *format, ...);

void sprite_group_draw_slot3(SpriteGroupDrawSlot3UnkArg* arg);
void sprite_group_draw_slot2(SpriteGroupDrawSlot3UnkArg* arg);
void sprite_group_draw_slot1(SpriteGroupDrawSlot3UnkArg* arg);
void sprite_group_draw_slot0(SpriteGroupDrawSlot3UnkArg* arg);
void sailing_panels_close_all(void);
void sailing_panels_create_for_ship(void);
void sailing_panels_load_model_for_ship(void);
void resource_slots_release_models(void);
void resource_slot_load_model(int mode_wide);
s32 sailing_panel_slide_step(s32 result);

/* --- 0x8016AA9C: draw a sprite group with the textures of resource slot 3 --- */

/*
 * Departure from the decomp: the model file resource_slot3 (resource_slot_load_model) keeps its retail layout
 * with guest addresses (model_data.h), so its records word (+0x04) and the first
 * record's texture list (+0x20) are read through HOST(); the decomp's views read 8
 * bytes at host +0x08 and +0x20.
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * Draws the record's list through sprite_group_emit_to_ring_logo at scale 1.0 with the record's
 * position, flags, mode and two values, and the model file's texture list.
 */

/* A model file's header (model_data.h): the records at +0x04. */

/* A model file's first record (model_data.h): the texture list at +0x20. */

void sprite_group_draw_slot3(SpriteGroupDrawSlot3UnkArg* arg) {
    f32 zero = 1.0f;
    SpriteGroupDrawSlot3UnkDraw* draw = HOST(resource_slot3->field04);

    sprite_group_emit_to_ring_logo(
        arg->list,
        arg->flags,
        arg->mode,
        zero,
        zero,
        arg->field04,
        arg->field08,
        arg->field14,
        arg->field18,
        HOST(draw->field20));
}

/* --- 0x8016AAF0: draw a sprite group with the textures of resource slot 2 --- */

/*
 * Departure from the decomp: the model file resource_slot2 (resource_slot_load_model) keeps its retail layout
 * with guest addresses (model_data.h), so its records word (+0x04) and the first
 * record's texture list (+0x20) are read through HOST(); the decomp's views read 8
 * bytes at host +0x08 and +0x20.
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * Draws the record's list through sprite_group_emit_to_ring_logo at scale 1.0 with the record's
 * position, flags, mode and two values, and the model file's texture list.
 */

/* A model file's header (model_data.h): the records at +0x04. */

/* A model file's first record (model_data.h): the texture list at +0x20. */

void sprite_group_draw_slot2(SpriteGroupDrawSlot3UnkArg* arg) {
    f32 zero = 1.0f;
    SpriteGroupDrawSlot3UnkDraw* draw = HOST(resource_slot2->field04);

    sprite_group_emit_to_ring_logo(
        arg->list,
        arg->flags,
        arg->mode,
        zero,
        zero,
        arg->field04,
        arg->field08,
        arg->field14,
        arg->field18,
        HOST(draw->field20));
}

/* --- 0x8016AB44: draw a sprite group with the textures of resource slot 1 --- */

/*
 * Departure from the decomp: the model file resource_slot1 (resource_slot_load_model) keeps its retail layout
 * with guest addresses (model_data.h), so its records word (+0x04) and the first
 * record's texture list (+0x20) are read through HOST(); the decomp's views read 8
 * bytes at host +0x08 and +0x20.
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * Draws the record's list through sprite_group_emit_to_ring_logo at scale 1.0 with the record's
 * position, flags, mode and two values, and the model file's texture list.
 */

/* A model file's header (model_data.h): the records at +0x04. */

/* A model file's first record (model_data.h): the texture list at +0x20. */

/*
 * Sky HUD item draw callback (record visible_00 == 1): emits the item
 * sprites through sprite_group_emit_to_ring_logo with the model of resource slot 1
 * (resource_slot1, loaded by resource_slot_load_model).
 */
void sprite_group_draw_slot1(SpriteGroupDrawSlot3UnkArg* arg) {
    /* lbl_8034ABAC is 1.0f despite the local's name. */
    f32 zero = 1.0f;
    SpriteGroupDrawSlot3UnkDraw* draw = HOST(resource_slot1->field04);

    sprite_group_emit_to_ring_logo(
        arg->list,
        arg->flags,
        arg->mode,
        zero,
        zero,
        arg->field04,
        arg->field08,
        arg->field14,
        arg->field18,
        HOST(draw->field20));
}

/* --- 0x8016AB98: draw a sprite group with the textures of resource slot 0 --- */

/*
 * Departure from the decomp: the model file resource_slot0 (resource_slot_load_model) keeps its retail layout
 * with guest addresses (model_data.h), so its records word (+0x04) and the first
 * record's texture list (+0x20) are read through HOST(); the decomp's views read 8
 * bytes at host +0x08 and +0x20.
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * Draws the record's list through sprite_group_emit_to_ring_logo at scale 1.0 with the record's
 * position, flags, mode and two values, and the model file's texture list.
 */

/* A model file's header (model_data.h): the records at +0x04. */

/* A model file's first record (model_data.h): the texture list at +0x20. */

/*
 * Sky HUD item draw callback (record visible_00 == 0): as sprite_group_draw_slot1
 * but with the model of resource slot 0 (resource_slot0).
 */
void sprite_group_draw_slot0(SpriteGroupDrawSlot3UnkArg* arg) {
    /* lbl_8034ABAC is 1.0f despite the local's name. */
    f32 zero = 1.0f;
    SpriteGroupDrawSlot3UnkDraw* draw = HOST(resource_slot0->field04);

    sprite_group_emit_to_ring_logo(
        arg->list,
        arg->flags,
        arg->mode,
        zero,
        zero,
        arg->field04,
        arg->field08,
        arg->field14,
        arg->field18,
        HOST(draw->field20));
}

/* --- 0x8016ABEC: close the sailing panels and free their models --- */

/*
 * sailing_panels_close_all: close the sailing panels and free their models.
 *
 * Game: asks the altitude, camera angle and sailing panels to close and releases the four resource
 *   slots.
 * In: none.
 * Out: none.
 * Side effects: writes the panel tasks; frees.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void sailing_panels_close_all(void) {
    sailing_panel_request_close();
    camera_angle_panel_request_close();
    altitude_panel_request_close();
    resource_slots_release_models();
}

/* --- 0x8016AC18: create the sailing panels for the current ship --- */

/*
 * sailing_panels_create_for_ship: create the sailing panels for the current ship.
 *
 * Game: maps the ship class (script_byte_variables[6]) to a panel variant (0, 2 or 3), creates the altitude
 *   and camera angle panels and, for variant 1, the sailing panel.
 * In: none.
 * Out: none.
 * Side effects: creates tasks.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void sailing_panels_create_for_ship(void) {
    int value;

    switch (script_byte_variables[6]) {
    case 0:
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
    case 7:
    case 12:
        value = 0;
        break;
    case 6:
    case 8:
    case 9:
        value = 2;
        break;
    case 10:
    case 11:
    case 13:
    case 14:
    case 15:
    case 16:
        value = 3;
        break;
    }

    altitude_panel_create_task(value);
    camera_angle_panel_create_task(value);
    if (value == 1) {
        sailing_panel_create_task(value);
    }
}

/* --- 0x8016ACA0: load the panel model for the current ship --- */

/*
 * sailing_panels_load_model_for_ship: load the panel model for the current ship.
 *
 * Game: maps the ship class to variant 0, 2 or 3 and loads that resource slot.
 * In: none.
 * Out: none.
 * Side effects: loads.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void sailing_panels_load_model_for_ship(void) {
    s32 mode;

    switch (script_byte_variables[6]) {
    case 0:
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
    case 7:
    case 12:
        mode = 0;
        break;
    case 6:
    case 8:
    case 9:
        mode = 2;
        break;
    case 10:
    case 11:
    case 13:
    case 14:
    case 15:
    case 16:
        mode = 3;
        break;
    }

    resource_slot_load_model(mode);
}

/* --- 0x8016AD08: release the four resource slots' models --- */

#define RESOURCE_SLOTS_RELEASE_MODELS_MODEL_TEXTURES(model) HOST(((ResourceSlotsReleaseModelsNested *)HOST((model)->nested_04))->resource_20)

/*
 * Departure from the decomp: the model files resource_slot0 .. resource_slot3 (resource_slot_load_model) keep their retail layout
 * with guest addresses (model_data.h), so their records word (+0x04) and the first
 * record's texture list (+0x20) are read through HOST(); the decomp's view read 8
 * bytes at host +0x08 and +0x20.
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * For resource_slot0, resource_slot1, resource_slot2 and resource_slot3 in turn, a loaded file
 * has its first record's textures released (texture_cache_release_list, mode 1), is freed
 * (arena_free_list0_clone) and its slot cleared.
 */

/* A model file's first record (model_data.h): the texture list at +0x20. */

/* A model file's header (model_data.h): the records at +0x04. */

/* The texture list of a model file's first record. */

void resource_slots_release_models(void) {
    if ((*(ResourceSlotsReleaseModelsOwner * *)&resource_slot0) != 0) {
        texture_cache_release_list(RESOURCE_SLOTS_RELEASE_MODELS_MODEL_TEXTURES((*(ResourceSlotsReleaseModelsOwner * *)&resource_slot0)), 1);
        arena_free_list0_clone((*(ResourceSlotsReleaseModelsOwner * *)&resource_slot0));
        (*(ResourceSlotsReleaseModelsOwner * *)&resource_slot0) = 0;
    }
    if ((*(ResourceSlotsReleaseModelsOwner * *)&resource_slot1) != 0) {
        texture_cache_release_list(RESOURCE_SLOTS_RELEASE_MODELS_MODEL_TEXTURES((*(ResourceSlotsReleaseModelsOwner * *)&resource_slot1)), 1);
        arena_free_list0_clone((*(ResourceSlotsReleaseModelsOwner * *)&resource_slot1));
        (*(ResourceSlotsReleaseModelsOwner * *)&resource_slot1) = 0;
    }
    if ((*(ResourceSlotsReleaseModelsOwner * *)&resource_slot2) != 0) {
        texture_cache_release_list(RESOURCE_SLOTS_RELEASE_MODELS_MODEL_TEXTURES((*(ResourceSlotsReleaseModelsOwner * *)&resource_slot2)), 1);
        arena_free_list0_clone((*(ResourceSlotsReleaseModelsOwner * *)&resource_slot2));
        (*(ResourceSlotsReleaseModelsOwner * *)&resource_slot2) = 0;
    }
    if ((*(ResourceSlotsReleaseModelsOwner * *)&resource_slot3) != 0) {
        texture_cache_release_list(RESOURCE_SLOTS_RELEASE_MODELS_MODEL_TEXTURES((*(ResourceSlotsReleaseModelsOwner * *)&resource_slot3)), 1);
        arena_free_list0_clone((*(ResourceSlotsReleaseModelsOwner * *)&resource_slot3));
        (*(ResourceSlotsReleaseModelsOwner * *)&resource_slot3) = 0;
    }
}

/* --- 0x8016ADD4: load the model of one of four resource slots --- */

#define RESOURCE_SLOT_LOAD_MODEL_MODEL_TEXTURES(model) HOST(((ResourceSlotLoadModelModel *)HOST((model)->owner_04))->model_20)

/*
 * Departure from the decomp: the model file model_load_with_textures returns keeps its retail layout with guest
 * addresses (model_data.h), so its records word (+0x04) and the first record's texture
 * list (+0x20) are read through HOST(); the decomp's view read 8 bytes at host +0x08
 * and +0x20.
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * Formats the name resource_slot_load_model_format with the mode (2 for mode 3); modes 0-3 load it into
 * resource_slot0, resource_slot1, resource_slot2 or resource_slot3 and register its first
 * record's textures (texture_cache_register_list). Other modes only format the name.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

/* A model file's first record (model_data.h): the texture list at +0x20. */

/* A model file's header (model_data.h): the records at +0x04. */

/* The texture list of a model file's first record. */

void resource_slot_load_model(int mode_wide) {
    signed char mode = (signed char)mode_wide; /* skies: narrowed on entry, as on PowerPC */
    char name[0x20];

    fn_8025CB24(name, resource_slot_load_model_format, (mode == 3) ? 2 : mode);

    switch (mode) {
    case 0:
        (*(ResourceSlotLoadModelResource * *)&resource_slot0) = model_load_with_textures(name);
        texture_cache_register_list(RESOURCE_SLOT_LOAD_MODEL_MODEL_TEXTURES((*(ResourceSlotLoadModelResource * *)&resource_slot0)));
        break;
    case 1:
        (*(ResourceSlotLoadModelResource * *)&resource_slot1) = model_load_with_textures(name);
        texture_cache_register_list(RESOURCE_SLOT_LOAD_MODEL_MODEL_TEXTURES((*(ResourceSlotLoadModelResource * *)&resource_slot1)));
        break;
    case 2:
        (*(ResourceSlotLoadModelResource * *)&resource_slot2) = model_load_with_textures(name);
        texture_cache_register_list(RESOURCE_SLOT_LOAD_MODEL_MODEL_TEXTURES((*(ResourceSlotLoadModelResource * *)&resource_slot2)));
        break;
    case 3:
        (*(ResourceSlotLoadModelResource * *)&resource_slot3) = model_load_with_textures(name);
        texture_cache_register_list(RESOURCE_SLOT_LOAD_MODEL_MODEL_TEXTURES((*(ResourceSlotLoadModelResource * *)&resource_slot3)));
        break;
    }
}

/* --- 0x8016AEBC: step a sailing panel's slide and spring --- */

/*
 * sailing_panel_slide_step: step a sailing panel's slide and spring.
 *
 * Game: by the step kind starts the slide in from -60 or out, advances it, or marks it done; then
 *   steps the vertical spring toward its target.
 * In: none.
 * Out: none.
 * Side effects: writes the panel record.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s32 sailing_panel_slide_step(s32 result)
{
    SailingPanelSlideStepNode *node;
    SailingPanelSlideStepState *state;
    s8 direction;

    node = altitude_panel_node;
    state = node->state_24;
    switch (state->kind_02) {
    case 0:
        if (node != 0) {
            state->done_01 = 0;
        }
        if (altitude_panel_node != 0) {
            altitude_panel_node->state_24->values_04[0] = -60.0f;
            altitude_panel_node->state_24->values_04[1] = 0.0f;
        }
        if (altitude_panel_node != 0) {
            interpolation_target_set_six(altitude_panel_node->state_24->values_04, 0.0f, 0.0f);
        }
        if (altitude_panel_node != 0) {
            altitude_panel_node->state_24->kind_02 = 6;
        }
        break;
    case 1:
        if (node != 0) {
            state->done_01 = 0;
        }
        if (altitude_panel_node != 0) {
            altitude_panel_node->state_24->values_04[0] = 0.0f;
            altitude_panel_node->state_24->values_04[1] = 0.0f;
        }
        if (altitude_panel_node != 0) {
            interpolation_target_set_six(altitude_panel_node->state_24->values_04, -60.0f, 0.0f);
        }
        if (altitude_panel_node != 0) {
            altitude_panel_node->state_24->kind_02 = 6;
        }
        break;
    case 6:
        if (node != 0) {
            result = interpolation_step_two_axis(state->values_04);
        }
        if (result == 1 && altitude_panel_node != 0) {
            altitude_panel_node->state_24->kind_02 = 10;
        }
        break;
    case 7:
        if (node != 0) {
            state->done_01 = 0;
        }
        if (altitude_panel_node != 0) {
            altitude_panel_node->state_24->values_04[0] = 0.0f;
            altitude_panel_node->state_24->values_04[1] = 0.0f;
        }
        if (altitude_panel_node != 0) {
            altitude_panel_node->state_24->kind_02 = 10;
        }
        break;
    case 8:
        if (node != 0) {
            state->done_01 = 1;
        }
        if (altitude_panel_node != 0) {
            altitude_panel_node->state_24->values_04[0] = 0.0f;
            altitude_panel_node->state_24->values_04[1] = 0.0f;
        }
        if (altitude_panel_node != 0) {
            altitude_panel_node->state_24->kind_02 = 10;
        }
        break;
    case 2:
    case 3:
    case 4:
    case 5:
    case 9:
    case 10:
        break;
    }

    state = altitude_panel_node->state_24;
    if ((f32)__fabs(state->current_30 - state->target_20) <= state->threshold_38 &&
        (f32)__fabs(state->velocity_44) <= state->threshold_38) {
        state->current_30 = state->target_20;
    } else {
        if (state->acceleration_3C + (state->current_30 + state->velocity_44) > state->target_20) {
            direction = -1;
        } else {
            direction = 1;
        }
        state->acceleration_3C = state->threshold_38 * direction;
        state->velocity_44 += state->acceleration_3C;
        if ((f32)__fabs(state->velocity_44) > state->limit_40) {
            f32 limit = state->limit_40;

            state->velocity_44 = (state->velocity_44 > 0.0f) ? limit : -1.0f * limit;
        }
        state->current_30 += state->velocity_44;
        if (state->current_30 < state->minimum_34) {
            state->current_30 = state->minimum_34;
        }
    }
    if (altitude_panel_node->state_24->done_01 == 0) {
        altitude_panel_draw();
    }
    return 1;
}
