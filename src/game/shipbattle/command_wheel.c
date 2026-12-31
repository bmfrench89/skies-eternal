/*
 * command_wheel: the command wheel and the battle list's flags..
 */

#include "task.h"
#include "sprite.h"
#include "guest.h"
#include "widescreen_pin.h" /* skies: --widescreen edge pins */
#include "battle_bar_art.h" /* skies: --battle-bar */
#include "vec3f.h"

/* skies: --battle-buttons (src/features/controls/battle_buttons.c) */
extern void skies_battle_buttons_ship_wheel(const float *x, const float *y, const signed char *there,
                                            const signed char *ready, int selection, float shift);

typedef unsigned char u8;
typedef signed char s8;
typedef float f32;
typedef signed int s32;
typedef double f64;

typedef struct MaskedFloatState {
    char pad0[0x30];
    float values[8];
    char pad50[0xE];
    s8 mask;
} MaskedFloatState;

typedef struct ShipCommandWheelCreateTaskInner {
    u8 field_00;
    u8 field_01;
    u8 pad_02[4];
    s8 field_06;
    u8 pad_07[0x49];
    int field_50;
    f32 field_54;
    f32 field_58;
    u8 field_5c;
    u8 field_5d;
} ShipCommandWheelCreateTaskInner;

typedef struct ShipCommandWheelTaskState {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 state_19;
} ShipCommandWheelTaskState;

typedef struct ShipCommandWheelResourceStepInner {
    s8 field_00;
    s8 field_01;
    u8 field_02;
    u8 field_03;
    u8 field_04;
    u8 field_05;
    u8 field_06;
    u8 pad_07[0x49];
    int field_50;
    f32 field_54;
    f32 field_58;
    u8 field_5c;
    u8 field_5d;
} ShipCommandWheelResourceStepInner;

typedef struct ShipCommandWheelResourceStepRoot {
    u8 pad_00[0x24];
    ShipCommandWheelResourceStepInner *inner;
    void **resources;
} ShipCommandWheelResourceStepRoot;

typedef struct ShipCommandWheelDrawArg {
    void *list;
    f32 field_04;
    f32 field_08;
    u32 flags;
    u32 mode;
    f32 field_14;
    f32 field_18;
} ShipCommandWheelDrawArg;

typedef struct ShipCommandWheelDrawInner {
    u8 pad_00[2];
    u8 field_02;
    u8 field_03;
    u8 field_04;
    u8 field_05;
    u8 pad_06[2];
    f32 field_08;
    u8 pad_0C[4];
    f32 values_10[8];
    f32 values_30[8];
    s32 field_50;
    f32 values_54[2];
    s8 field_5c[2];
    s8 field_5e;
    u8 pad_5f[8];
    u8 field_67;
    s8 field_68;
} ShipCommandWheelDrawInner;

typedef struct ShipCommandWheelDrawRoot {
    u8 pad_00[0x24];
    ShipCommandWheelDrawInner *inner;
    SpriteGroup **resources;
} ShipCommandWheelDrawRoot;

typedef struct ShipCommandWheelReplaceResourcesInner {
    u8 pad_00[4];
    s8 field_04;
    u8 field_05;
    u8 pad_06[0x59];
    s8 field_5f[8];
} ShipCommandWheelReplaceResourcesInner;

typedef struct ShipCommandWheelReplaceResourcesRoot {
    u8 pad_00[0x24];
    ShipCommandWheelReplaceResourcesInner *inner;
    void **resources;
} ShipCommandWheelReplaceResourcesRoot;

typedef struct ShipCommandWheelHighlightStepInner {
    u8 field_00;
    u8 field_01;
    u8 pad_02[3];
    u8 field_05;
    s8 field_06;
    u8 pad_07[0x49];
    int field_50;
    float field_54;
    float field_58;
    u8 field_5c;
    u8 field_5d;
    u8 pad_5e;
    s8 field_5f[8];
} ShipCommandWheelHighlightStepInner;

typedef struct ShipCommandWheelHighlightStepRoot {
    u8 pad_00[0x24];
    ShipCommandWheelHighlightStepInner *inner;
    void **resources;
} ShipCommandWheelHighlightStepRoot;

typedef struct ShipCommandWheelInitResourcesInner {
    u8 pad_00[4];
    s8 field_04;
    u8 field_05;
    u8 pad_06[0x4A];
    int field_50;
} ShipCommandWheelInitResourcesInner;

typedef struct ShipCommandWheelInitResourcesRoot {
    u8 pad_00[0x24];
    ShipCommandWheelInitResourcesInner *inner;
    void **resources;
} ShipCommandWheelInitResourcesRoot;

typedef struct ShipCommandWheelSelectPairInner {
    u8 field_00;
    u8 field_01;
    u8 pad_02[2];
    s8 field_04;
    u8 field_05;
    s8 field_06;
    u8 pad_07[0x49];
    int field_50;
    float field_54;
    float field_58;
    u8 field_5c;
    u8 field_5d;
    u8 pad_5e;
    s8 field_5f[8];
} ShipCommandWheelSelectPairInner;

typedef struct ShipCommandWheelSelectPairRoot {
    u8 pad_00[0x24];
    ShipCommandWheelSelectPairInner *inner;
    void **resources;
} ShipCommandWheelSelectPairRoot;

typedef f32 ShipCommandWheelRotateMatrix[4][4];

typedef struct ShipCommandWheelRotateRecord {
    u8 pad_00[0x14];
    f32 x;
    f32 y;
} ShipCommandWheelRotateRecord;

typedef struct ShipCommandWheelRotateInner {
    u8 pad_00[0x08];
    f32 base;
    f32 angle;
    f32 quantized[8];
} ShipCommandWheelRotateInner;

typedef struct ShipCommandWheelRotateRoot {
    u8 pad_00[0x24];
    ShipCommandWheelRotateInner *inner;
    ShipCommandWheelRotateRecord **records;
} ShipCommandWheelRotateRoot;

typedef struct ShipCommandWheelLayoutEntity {
    u8 pad_00[0x14];
    f32 x_14;
    f32 y_18;
} ShipCommandWheelLayoutEntity;

typedef struct ShipCommandWheelLayoutRecord {
    u8 pad_00[0x10];
    f32 angles_10[8];
} ShipCommandWheelLayoutRecord;

typedef struct ShipCommandWheelLayoutOwner {
    u8 pad_00[0x24];
    ShipCommandWheelLayoutRecord *record_24;
    ShipCommandWheelLayoutEntity **entities_28;
} ShipCommandWheelLayoutOwner;

typedef struct ShipCommandWheelLoadResourcesInner {
    u8 field_00;
    u8 field_01;
    u8 field_02;
    u8 field_03;
    s8 field_04;
    u8 field_05;
    u8 pad_06[6];
    float field_0c;
    float field_10;
    float field_14;
    float field_18;
    float field_1c;
    float field_20;
    float field_24;
    float field_28;
    float field_2c;
    float values[8];
    u8 pad_50[0x0e];
    s8 field_5e;
    u8 field_5f[8];
} ShipCommandWheelLoadResourcesInner;

typedef struct ShipCommandWheelLoadResourcesResources {
    void *field_00;
    void *field_04;
    void *field_08;
    void *field_0c;
    void *field_10;
    void *field_14;
    void *field_18;
    void *field_1c;
    void *field_20;
    void *field_24;
    void *field_28;
    void *field_2c;
    void *field_30;
    void *field_34;
    void *field_38;
    void *field_3c;
    void *field_40;
    void *field_44;
} ShipCommandWheelLoadResourcesResources;

typedef struct ShipCommandWheelLoadResourcesRoot {
    u8 pad_00[0x24];
    ShipCommandWheelLoadResourcesInner *inner;
    ShipCommandWheelLoadResourcesResources *resources;
} ShipCommandWheelLoadResourcesRoot;

typedef struct ShipCommandWheelLoadResourcesLoopCursor {
    s8 index;
    int offset;
} ShipCommandWheelLoadResourcesLoopCursor;

_Static_assert(__builtin_offsetof(ShipCommandWheelDrawRoot, inner) == 0x28, "the payload is task slot 0, host +0x28 (task.h)");
_Static_assert(__builtin_offsetof(ShipCommandWheelDrawRoot, resources) == 0x30, "the resource table is task slot 1, host +0x30 (task.h)");
_Static_assert(__builtin_offsetof(SpriteGroup, entries_04) == 0x04, "a sprite group's entries word is retail +0x04 (sprite.h)");
_Static_assert(__builtin_offsetof(SpriteEntry, color_14) == 0x14, "an entry's colour is retail +0x14 (sprite.h)");
_Static_assert(__builtin_offsetof(ShipCommandWheelDrawInner, field_68) == 0x68, "the wheel payload is at retail offsets (ship_command_wheel_load_resources)");
_Static_assert(sizeof(ShipCommandWheelLoadResourcesResources) == 0x90, "18 host pointers");

extern void *ship_hud_sprites2;
extern u8 *ship_command_wheel;
extern unsigned char *ship_battle_list;
extern void *task_layer4;
extern const f32 lbl_8034A450;

extern void ship_draw_sprite_group_context_f0(ShipCommandWheelDrawArg *arg);
extern void ship_list_cursor_pair_draw(void);
extern void ship_battle_list_draw_rows(void);
extern void ship_battle_list_draw_commands(void);
extern void ship_battle_list_load_resources(void);
extern void sprite_arena_release(void *allocation);
extern void *sprite_copy_draw_context_head(const void *source);
extern void *sprite_file_find_group(void *table, int index);
extern void sprite_fill_box(void *record, int colour, float depth, float x, float y, float width, float height);
extern f32 sprite_draw_flat_shape(void *record);
extern ShipCommandWheelCreateTaskInner *arena_allocate_tracked(int);
extern SkiesTask *task_set_task(void *, void (*)(void *));
extern void render_matrix_transform_point(ShipCommandWheelRotateMatrix matrix, Vec3f *input, Vec3f *output);
extern void render_matrix_rotate_about_axis(ShipCommandWheelRotateMatrix matrix, Vec3f *axis, int angle);
extern void render_matrix_set_identity(ShipCommandWheelRotateMatrix matrix);

void ship_command_wheel_set_mode(int value_wide);
int ship_command_wheel_get_entry6_variant(void);
void ship_command_wheel_set_entry6_variant(int variant);
void ship_command_wheel_set_entry6_enable(int enabled);
void ship_command_wheel_set_entry7_enable(int enabled);
void ship_command_wheel_set_mask(int mask_wide);
void ship_command_wheel_reset(void);
int ship_command_wheel_is_in_mode(void);
void ship_command_wheel_set_rotation_step(int step);
void ship_command_wheel_set_mode_second(int mode);
void ship_command_wheel_set_hidden(int hidden);
void ship_command_wheel_request_shutdown(void);
void ship_command_wheel_create_task(void);
void ship_command_wheel_task(ShipCommandWheelTaskState *state);
int ship_command_wheel_resource_step(void *unused);
void ship_command_wheel_draw(void);
void ship_command_wheel_replace_resources(void);
void ship_command_wheel_highlight_step(void);
void ship_command_wheel_init_resources(void);
void ship_command_wheel_select_pair(int entry_index);
void ship_command_wheel_rotate(int step_wide);
void ship_command_wheel_layout(void);
void ship_command_wheel_load_resources(void);
void ship_battle_list_set_flag_31(int flag);
void ship_battle_list_set_header_cursor(int header_cursor);
void ship_battle_list_set_row_mask(int mask);
void ship_battle_list_copy_row_icons(unsigned char *types);
void ship_battle_list_copy_row_values(unsigned char *row_values);
void ship_battle_list_copy_row_entries(void **entries);
void ship_battle_list_set_highlighted_row(int row_index);
void ship_battle_list_set_byte_08(int page);
void ship_battle_list_set_flag_07(int flag);
void ship_battle_list_set_selected_tab(int tab);
void ship_battle_list_set_sprite_mask(int sprite_mask);
void ship_battle_list_set_kind(int kind);
void ship_battle_list_set_hidden(int hidden);
void ship_battle_list_request_shutdown(void);
void ship_battle_list_create_task(void);
void ship_battle_list_task(unsigned char *task);

/* --- 0x8012C390: set the command wheel's mode --- */

/*
 * Departure from the decomp: the wheel
 * task's slot 0 (its payload) is at host +0x28, as the host header (task.h) has it,
 * where the decomp reads retail +0x24.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009 (task header).
 *
 * Unless the wheel is already in mode 1, resets its +0x54/+0x58 floats; then stores
 * the mode (payload +0x67) and clears +0x68.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

void ship_command_wheel_set_mode(int value_wide) {
    u8 value = (u8)value_wide; /* skies: narrowed on entry, as on PowerPC */
    s8 *inner = ((s8 *)((SkiesTask *)ship_command_wheel)->slots[0]);

    if (inner[0x67] != 1) {
        *(f32 *)(inner + 0x54) = 1.0f;
        *(f32 *)(((s8 *)((SkiesTask *)ship_command_wheel)->slots[0]) + 0x58) = 0.0f;
    }

    (((u8 *)((SkiesTask *)ship_command_wheel)->slots[0]))[0x67] = value;
    (((u8 *)((SkiesTask *)ship_command_wheel)->slots[0]))[0x68] = 0;
}

/* --- 0x8012C3DC: read the wheel's entry-6 variant --- */

/*
 * Departure from the decomp: the
 * wheel task's slot 0 (its payload) is at host +0x28, as the host header (task.h) has
 * it, where the decomp reads retail +0x24.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009 (task header).
 *
 * See the comment above the function.
 */

/* Returns the wheel's entry-6 variant byte (inner +4 of ship_command_wheel);
 * 0 selects resource 0x8C, non-zero 0x8D. */
int ship_command_wheel_get_entry6_variant(void) {
    unsigned char *inner = ((unsigned char *)((SkiesTask *)ship_command_wheel)->slots[0]);
    return (signed char)inner[4];
}

/* --- 0x8012C3F0: set the wheel's entry-6 variant --- */

/*
 * Departure from the decomp: the
 * wheel task's slot 0 (its payload) is at host +0x28 and slot 1 (its resource table,
 * retail +0x28) at host +0x30, as the host header (task.h) has them. The resource
 * table holds host pointers, as ship_command_wheel_load_resources, ship_command_wheel_init_resources and ship_command_wheel_highlight_step fill it and
 * ship_command_wheel_resource_step reads it (`resources[i]`), so retail byte +0x18 is entry 6.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009 (task header).
 *
 * See the comment above the function.
 */

/* Sets the wheel's entry-6 variant byte and points resource slot 6 at
 * resource 0x8C (byte 0) or 0x8D. */
void ship_command_wheel_set_entry6_variant(int variant) {
    unsigned char *inner = (unsigned char *)((SkiesTask *)ship_command_wheel)->slots[0];
    void *resource;

    inner[4] = variant;
    if ((signed char)((unsigned char *)((SkiesTask *)ship_command_wheel)->slots[0])[4] == 0) {
        resource = sprite_file_find_group(ship_hud_sprites2, 0x8c);
    } else {
        resource = sprite_file_find_group(ship_hud_sprites2, 0x8d);
    }
    /* resources[6]; the previous pointer is not released. */
    ((void **)((SkiesTask *)ship_command_wheel)->slots[1])[0x18 / 4] = resource;
}

/* --- 0x8012C454: set the wheel's entry-6 enable --- */

/*
 * Departure from the decomp: the wheel
 * task's slot 0 (its payload) is at host +0x28, as the host header (task.h) has it,
 * where the decomp reads retail +0x24.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009 (task header).
 *
 * See the comment above the function.
 */

/* Sets the wheel's entry-6 enable byte (inner +3); ship_command_wheel_draw draws
 * entry 6 at 1.0 only when it is 1. */
void ship_command_wheel_set_entry6_enable(int enabled) {
    unsigned char *inner = ((unsigned char *)((SkiesTask *)ship_command_wheel)->slots[0]);
    inner[3] = enabled;
}

/* --- 0x8012C464: set the wheel's entry-7 enable --- */

/*
 * Departure from the decomp: the wheel
 * task's slot 0 (its payload) is at host +0x28, as the host header (task.h) has it,
 * where the decomp reads retail +0x24.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009 (task header).
 *
 * See the comment above the function.
 */

/* Sets the wheel's entry-7 enable byte (inner +2); ship_command_wheel_draw draws
 * entry 7 at 1.0 only when it is 1. */
void ship_command_wheel_set_entry7_enable(int enabled) {
    unsigned char *inner = ((unsigned char *)((SkiesTask *)ship_command_wheel)->slots[0]);
    inner[2] = enabled;
}

/* --- 0x8012C474: publish the wheel's eight-bit mask --- */

/*
 * ship_command_wheel_set_mask: publish the wheel's eight-bit mask.
 *
 * Game: stores the mask at +0x5E and expands it into eight per-entry floats.
 * In: the mask.
 * Out: none.
 * Side effects: writes the wheel state.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_command_wheel_set_mask(int mask_wide)
{ s8 mask = (s8)mask_wide; /* skies: narrowed on entry, as on PowerPC */
    s8 index;

    ((MaskedFloatState *)TASK_SLOT0(*(SkiesTask * *)&ship_command_wheel))->mask = mask;
    for (index = 0; index < 8; index++) {
        if (mask & (1 << index)) {
            ((MaskedFloatState *)TASK_SLOT0(*(SkiesTask * *)&ship_command_wheel))->values[index] = 1.0f;
        } else {
            ((MaskedFloatState *)TASK_SLOT0(*(SkiesTask * *)&ship_command_wheel))->values[index] = 0.5f;
        }
    }
}

/* --- 0x8012C4E8: reset the command wheel --- */

#define WHEEL_INNER(root) ((u8 *)((SkiesTask *)(root))->slots[0])

#define WHEEL_RESOURCES(root) ((void **)((SkiesTask *)(root))->slots[1])

/*
 * Departure from the decomp: the wheel task's
 * slot 0 (its payload) and slot 1 (its resource table) are at host +0x28 and +0x30,
 * as the host header (task.h) has them, where the decomp reads retail +0x24/+0x28. The
 * resource table (ship_command_wheel_load_resources, arena_allocate_tracked(0x48)) is the array of host pointers that
 * ship_command_wheel_resource_step and ship_command_wheel_select_pair index as `resources[offset / 4]`; the decomp's raw
 * `*(void **)(table + 0x30)` stores at retail byte offsets, which on the host overlap
 * one another, so they are written as that array's elements 0x30 / 4 .. 0x3C / 4.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009 (task header).
 *
 * Resets the wheel (ship_command_wheel_layout), clears entry 6's variant (-1), restores the payload's
 * scales (+0x54/+0x58/+0x0C), counts (+0x5C/+0x5D = 3) and +0x50, and points resource
 * slots 12..15 at resources 0x14, 0x14, 0x2D and 0x2D (sprite_file_find_group).
 */

void ship_command_wheel_reset(void) {
    u8 *root;
    void *resource;

    ship_command_wheel_layout();

    root = ship_command_wheel;
    if (root != 0) {
        ((s8 *)WHEEL_INNER(root))[6] = -1;
    }

    {
        u8 *inner;
        float value54;

        inner = WHEEL_INNER(ship_command_wheel);
        value54 = 1.0f;
        *(float *)(inner + 0x54) = value54;
        *(float *)(WHEEL_INNER(ship_command_wheel) + 0x58) = 0.0f;
    }
    WHEEL_INNER(ship_command_wheel)[0x5c] = 3;
    WHEEL_INNER(ship_command_wheel)[0x5d] = 3;
    *(int *)(WHEEL_INNER(ship_command_wheel) + 0x50) = 0;

    WHEEL_RESOURCES(ship_command_wheel)[0x30 / 4] = sprite_file_find_group(ship_hud_sprites2, 0x14);
    WHEEL_RESOURCES(ship_command_wheel)[0x34 / 4] = sprite_file_find_group(ship_hud_sprites2, 0x14);
    WHEEL_RESOURCES(ship_command_wheel)[0x38 / 4] = sprite_file_find_group(ship_hud_sprites2, 0x2d);
    {
        u8 *resource_root;
        float value0c;

        resource = sprite_file_find_group(ship_hud_sprites2, 0x2d);
        resource_root = ship_command_wheel;
        value0c = 0.0f;
        WHEEL_RESOURCES(resource_root)[0x3c / 4] = resource;
        *(float *)(WHEEL_INNER(ship_command_wheel) + 0xc) = value0c;
    }
}

/* --- 0x8012C5DC: is the command wheel in a mode --- */

/*
 * Departure from the decomp: the wheel
 * task's slot 0 (its payload) is at host +0x28, as the host header (task.h) has it,
 * where the decomp reads retail +0x24.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009 (task header).
 *
 * Returns whether the wheel's mode byte (payload +1) is non-zero.
 */

int ship_command_wheel_is_in_mode(void) {
    return (s8)((u8 *)((SkiesTask *)ship_command_wheel)->slots[0])[1] != 0;
}

/* --- 0x8012C5FC: set the wheel's rotation step --- */

/*
 * Departure from the decomp: the wheel
 * task's slot 0 (its payload) is at host +0x28, as the host header (task.h) has it,
 * where the decomp reads retail +0x24.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009 (task header).
 *
 * See the comment above the function.
 */

/* Sets the wheel's signed rotation step (inner +6), used by the mode-3/4
 * rotation in ship_command_wheel_resource_step. */
void ship_command_wheel_set_rotation_step(int step) {
    if (ship_command_wheel == 0) {
        return;
    }
    (((unsigned char *)((SkiesTask *)ship_command_wheel)->slots[0]))[6] = step;
}

/* --- 0x8012C614: set the command wheel mode --- */

#define ROOT_INNER(root) ((unsigned char *)((SkiesTask *)(root))->slots[0])

/*
 * Departure from the decomp: the wheel
 * task's slot 0 (its payload) is at host +0x28, as the host header (task.h) has it,
 * where the decomp reads retail +0x24.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009 (task header).
 *
 * Sets the wheel mode (inner +1) dispatched by ship_command_wheel_resource_step. Mode 9 (restore) is
 * accepted only while the wheel is in mode 8.
 */

void ship_command_wheel_set_mode_second(int mode) {
    unsigned char *root = ship_command_wheel;

    if (root == 0) {
        return;
    }
    /* Mode 9 ends the mode-8 highlight cycle. */
    if ((signed char)mode == 9) {
        if ((int)ROOT_INNER(root)[1] != 8) {
            return;
        }
    }
    ROOT_INNER(root)[1] = mode;
}

/* --- 0x8012C648: set the command wheel's hidden flag --- */

/*
 * Departure from the decomp: the
 * wheel task's slot 0 (its payload) is at host +0x28, as the host header (task.h) has
 * it, where the decomp reads retail +0x24.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009 (task header).
 *
 * Sets the wheel's hidden flag (inner +0); ship_command_wheel_resource_step draws the wheel only while it
 * is 0.
 */

void ship_command_wheel_set_hidden(int hidden) {
    if (ship_command_wheel == 0) {
        return;
    }
    ((unsigned char *)((SkiesTask *)ship_command_wheel)->slots[0])[0] = hidden;
}

/* --- 0x8012C660: requests shutdown of the ship_command_wheel wheel task (state 2) --- */

/* Requests shutdown of the ship_command_wheel wheel task (state 2). */
void ship_command_wheel_request_shutdown(void) {
    ship_command_wheel[0x19] = 2;
}

/* --- 0x8012C670: create the wheel task and its inner state --- */

/*
 * ship_command_wheel_create_task: create the wheel task and its inner state.
 *
 * Game: registers the ship_command_wheel_task task and allocates the state.
 * In: none.
 * Out: none.
 * Side effects: creates a task.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_command_wheel_create_task(void) {
    (*(SkiesTask * *)&ship_command_wheel) = task_set_task(task_layer4, ship_command_wheel_task);
    TASK_SLOT0(*(SkiesTask * *)&ship_command_wheel) = arena_allocate_tracked(0x6c);

    if ((*(SkiesTask * *)&ship_command_wheel) != 0) {
        ((ShipCommandWheelCreateTaskInner *)TASK_SLOT0(*(SkiesTask * *)&ship_command_wheel))->field_00 = 1;
    }
    if ((*(SkiesTask * *)&ship_command_wheel) != 0) {
        ((ShipCommandWheelCreateTaskInner *)TASK_SLOT0(*(SkiesTask * *)&ship_command_wheel))->field_01 = 0;
    }
    if ((*(SkiesTask * *)&ship_command_wheel) != 0) {
        ((ShipCommandWheelCreateTaskInner *)TASK_SLOT0(*(SkiesTask * *)&ship_command_wheel))->field_06 = -1;
    }

    ((ShipCommandWheelCreateTaskInner *)TASK_SLOT0(*(SkiesTask * *)&ship_command_wheel))->field_54 = 1.0f;
    ((ShipCommandWheelCreateTaskInner *)TASK_SLOT0(*(SkiesTask * *)&ship_command_wheel))->field_58 = 0.0f;
    ((ShipCommandWheelCreateTaskInner *)TASK_SLOT0(*(SkiesTask * *)&ship_command_wheel))->field_5c = 3;
    ((ShipCommandWheelCreateTaskInner *)TASK_SLOT0(*(SkiesTask * *)&ship_command_wheel))->field_5d = 3;
    ((ShipCommandWheelCreateTaskInner *)TASK_SLOT0(*(SkiesTask * *)&ship_command_wheel))->field_50 = 0;
}

/* --- 0x8012C744: task: the wheel's five-state lifecycle --- */

/*
 * ship_command_wheel_task: task: the wheel's five-state lifecycle.
 *
 * Game: initialises, waits for readiness, runs and finishes.
 * In: the task.
 * Out: none.
 * Side effects: writes the task.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_command_wheel_task(ShipCommandWheelTaskState *state) {
    switch (state->state_19) {
    case 0:
    case 0xFE:
        ship_command_wheel_load_resources();
        ship_command_wheel_layout();
        state->state_19 = 1;
        break;
    case 1:
        if (ship_command_wheel_resource_step(state) == 0) {
            state->state_19 = 2;
        }
        break;
    case 2:
        state->state_19 = 0xFF;
        break;
    case 0xFF:
        state->flags_18 |= 0x40;
        break;
    }
}

/* --- 0x8012C7E8: advance the wheel's resource state machine --- */

#define ROOT (*(ShipCommandWheelResourceStepRoot * *)&ship_command_wheel)

/*
 * ship_command_wheel_resource_step: advance the wheel's resource state machine.
 *
 * Game: steps through modes 0, 3/4, 5/6, 7/8 and 9, updates the progress and floats, rotates the
 *   resources after three ticks and calls the completion updater.
 * In: as the decompiled source.
 * Out: none.
 * Side effects: writes the wheel state.
 * Confirmed: read from the decompiled source; not traced in a run
 */
int ship_command_wheel_resource_step(void *unused) {
    s8 state = ROOT->inner->field_01;
    ShipCommandWheelResourceStepInner *inner = ROOT->inner;

    (void)unused;
    switch (state) {
    case 0:
        inner->field_50 = 0;
        break;
    case 3:
        ship_command_wheel_select_pair(inner->field_06);
        if ((*(ShipCommandWheelResourceStepRoot * *)&ship_command_wheel) != 0) {
            ROOT->inner->field_01 = 4;
        }
        /* fall through */
    case 4:
        inner = ROOT->inner;
        inner->field_50++;
        ship_command_wheel_rotate(ROOT->inner->field_06);
        inner = ROOT->inner;
        inner->field_54 -= 0.33333334f;
        inner = ROOT->inner;
        inner->field_58 += 0.33333334f;
        if (ROOT->inner->field_50 >= 3) {
            ROOT->resources[0x30 / 4] = ROOT->resources[0x34 / 4];
            ROOT->resources[0x38 / 4] = ROOT->resources[0x3c / 4];
            inner = ROOT->inner;
            inner->field_54 = 1.0f;
            inner = ROOT->inner;
            inner->field_58 = 0.0f;
            inner = ROOT->inner;
            inner->field_5c = inner->field_5d;
            if ((*(ShipCommandWheelResourceStepRoot * *)&ship_command_wheel) != 0) {
                ROOT->inner->field_01 = 0;
            }
            ROOT->inner->field_50 = 0;
        }
        break;
    case 5:
        if ((*(ShipCommandWheelResourceStepRoot * *)&ship_command_wheel) != 0) {
            inner->field_01 = 6;
        }
        break;
    case 6:
        ship_command_wheel_init_resources();
        inner = ROOT->inner;
        inner->field_50++;
        if (ROOT->inner->field_50 >= 3) {
            if ((*(ShipCommandWheelResourceStepRoot * *)&ship_command_wheel) != 0) {
                ROOT->inner->field_01 = 0;
            }
            ROOT->inner->field_50 = 0;
        }
        break;
    case 7:
        if ((*(ShipCommandWheelResourceStepRoot * *)&ship_command_wheel) != 0) {
            inner->field_01 = 8;
        }
        break;
    case 8:
        ship_command_wheel_highlight_step();
        inner = ROOT->inner;
        inner->field_50++;
        if (ROOT->inner->field_50 >= 3) {
            if ((*(ShipCommandWheelResourceStepRoot * *)&ship_command_wheel) != 0) {
                ROOT->inner->field_01 = 0;
            }
            ROOT->inner->field_50 = 0;
        }
        break;
    case 9:
        ship_command_wheel_replace_resources();
        if ((*(ShipCommandWheelResourceStepRoot * *)&ship_command_wheel) != 0) {
            ROOT->inner->field_01 = 0;
        }
        ROOT->inner->field_50 = 0;
        break;
    }

    if (ROOT->inner->field_00 == 0) {
        ship_command_wheel_draw();
    }
    return 1;
}

/* --- 0x8012CA4C: draw the command wheel --- */

#define GROUP_ENTRIES(group) ((SpriteEntry *)HOST((group)->entries_04))

/*
 * Departure from the decomp: the wheel's
 * resources (task slot 1 of ship_command_wheel) are sprite groups ship_command_wheel_load_resources takes from
 * sprite_file_find_group, game data in retail layout (src/game/include/sprite.h), so a group's entries
 * word (+0x04) is a guest address, read through HOST(), and the first entry's colour is
 * the u32 at +0x14 of it; the decomp read the word as an 8-byte pointer at host +0x08
 * (the group's count and padding) and wrote the colour through it. ship_status_gauge_draw fixed
 * the same view.
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * Draws the wheel's eighteen groups through ship_draw_sprite_group_context_f0: the eight entries with the
 * payload's values (+0x10, +0x30), groups 8 .. 11 (8 with the payload's +0x08), the two
 * side groups when +0x05 is 1, groups 14 and 15, whose first entry's colour steps
 * through the flash (+0x68) while +0x67 is set and is 0xFFC8C8C8 otherwise, and the
 * last two.
 */

#pragma STDC FP_CONTRACT ON /* retail: #pragma fp_contract on (decision 0013) */

/* A wheel resource is a sprite group (sprite.h); its entries word is a guest address. */

/* skies: --battle-buttons (src/features/controls/battle_buttons.c) draws each command's button on
 * its gear: where they are now. */
static void ship_command_wheel_report(void)
{
    const ShipCommandWheelDrawInner *inner = (*(ShipCommandWheelDrawRoot * *)&ship_command_wheel)->inner;
    f32 x[8];
    f32 y[8];
    s8 there[8];
    s8 ready[8];
    s32 i;

    for (i = 0; i < 8; i++) {
        SpriteGroup *gear = (*(ShipCommandWheelDrawRoot * *)&ship_command_wheel)->resources[i];
        x[i] = 19.0f + gear->origin_x_14;
        y[i] = 19.0f + gear->origin_y_18;
        there[i] = i < 6 || (i == 6 ? inner->field_03 : inner->field_02) == 1;
        ready[i] = (inner->field_5e >> i) & 1;
    }
    skies_battle_buttons_ship_wheel(x, y, there, ready, inner->field_50 == 0 ? inner->field_5c[0] : -1,
                                    skies_widescreen_pin_shift(0.0f, 200.0f));
}

static int bar_drawn; /* port: the bar was drawn since the turn grid was */

/*
 * ship_bar_draw_pictures (port; --battle-bar): the game's own pictures on the bar.
 * In: held, 1 for a dragged command's and 0 for the others; the depth of the first; the wheel's gears and
 *   the list's icons (sprite groups of ship_hud_sprites2); skies_battle_bar_art.
 * Side effects: draws them where the bar has them.
 */
static void ship_bar_draw_pictures(int held, f32 from)
{
    /* ship_command_wheel_replace_resources': the wheel's own flip over as it opens for the next member */
    static const int gears[8] = {16, 14, 12, 11, 15, 13, 0x8C, 17};
    BattleBarArt art;
    s32 i;

    for (i = 0; skies_battle_bar_art(i, &art); i++) {
        const f32 depth = from + (held ? 0.0f : 0.0001f * (f32)i);
        SpriteGroup *group = 0;
        const SpriteEntry *entry;
        ShipCommandWheelDrawArg arg;
        f32 x, y;

        if (art.held != held) {
            continue;
        }
        if (art.kind == BAR_ART_GEAR && art.id >= 0 && art.id < 8) {
            group = sprite_file_find_group(ship_hud_sprites2, art.id == 6 && (*(ShipCommandWheelDrawRoot * *)&ship_command_wheel)->inner->field_04 != 0
                                                                  ? 0x8D : gears[art.id]);
        } else if (art.kind == BAR_ART_ICON) {
            group = sprite_file_find_group(ship_hud_sprites2, art.id);
        }
        if (group == 0 || group->entries_04 == 0 || group->count_08 < 1) {
            continue;
        }
        entry = GROUP_ENTRIES(group);
        x = group->origin_x_14;
        y = group->origin_y_18;
        group->origin_x_14 = art.x + art.w * 0.5f - (entry->x0_04 + entry->x1_0C) * 0.5f;
        group->origin_y_18 = art.y + art.h * 0.5f - (entry->y0_08 + entry->y1_10) * 0.5f;
        arg.list = group;
        arg.field_04 = depth;
        arg.field_08 = 0.0f;
        arg.flags = 0;
        arg.mode = 0;
        arg.field_14 = art.bright;
        arg.field_18 = 1.0f;
        ship_draw_sprite_group_context_f0(&arg);
        group->origin_x_14 = x;
        group->origin_y_18 = y;
    }
}

/*
 * ship_bar_draw (port; --battle-bar): the bar, in place of the wheel: its pieces and words
 *   (skies_battle_bar_paint), and between them the game's own pictures.
 * Side effects: draws them, past the 4:3 screen's sides in a wide picture.
 */
static void ship_bar_draw(void)
{
    const int pin = skies_widescreen_pin(SKIES_PIN_STAY);

    skies_battle_bar_paint(BAR_PAINT_UNDER, -1.09f); /* over the turn grid's -1.0998, which an open list covers */
    ship_bar_draw_pictures(0, -1.0865f);
    skies_battle_bar_paint(BAR_PAINT_OVER, -1.083f);
    skies_widescreen_pin(pin);
    bar_drawn = 1;
}

/*
 * ship_bar_draw_on_grid (port; --battle-bar, called by the turn grid's task once the grid is drawn): the
 *   marks on the rounds, and the command being dragged over them. The grid's task runs after the wheel's,
 *   and these are see-through: drawn with the bar they would keep the grid out from under them.
 * Side effects: draws them, when the bar itself was drawn.
 */
void ship_bar_draw_on_grid(void)
{
    if (bar_drawn) {
        const int pin = skies_widescreen_pin(SKIES_PIN_STAY);
        skies_battle_bar_paint(BAR_PAINT_GRID, -1.079f);
        ship_bar_draw_pictures(1, -1.075f);
        skies_widescreen_pin(pin);
        bar_drawn = 0;
    }
}

/*
 * ship_command_wheel_draw: draw the ship battle's command wheel.
 * Game: the command wheel at the bottom left of a ship battle (Attack, Focus, ...).
 * In: none (the wheel task ship_command_wheel).
 * Out: nothing.
 * Side effects: draws the wheel as described above. With --widescreen it is drawn at
 *   the wide frame's left side (skies_widescreen_pin; port only, off by default). While
 *   --battle-bar has the commands it draws the bar instead (ship_bar_draw).
 * Confirmed: the s35 replay's first ship battle (frame 30665) at 4:3, 16:9 and 21:9;
 *   docs/widescreen.md "Edge pinning".
 */
void ship_command_wheel_draw(void) {
    const int skies_pin = skies_widescreen_pin(SKIES_PIN_LEFT); /* skies: --widescreen edge pin */
    ShipCommandWheelDrawArg arg;
    s32 i;

    if (skies_battle_bar_active()) {
        skies_widescreen_pin(skies_pin);
        ship_bar_draw(); /* skies: --battle-bar */
        return;
    }
    if (skies_battle_bar_hides_wheel()) {
        skies_widescreen_pin(skies_pin);
        return; /* the bar comes with the next pad read */
    }
    for (i = 0; i < 0x12; i++) {
        if (i >= 0 && i < 8) {
            arg.list = (*(ShipCommandWheelDrawRoot * *)&ship_command_wheel)->resources[i];
            arg.field_04 = 0.0001f * (f32)i + (-1.3f);
            arg.field_08 = (*(ShipCommandWheelDrawRoot * *)&ship_command_wheel)->inner->values_10[i];
            arg.flags = 0;
            arg.mode = 0;
            arg.field_14 = (*(ShipCommandWheelDrawRoot * *)&ship_command_wheel)->inner->values_30[i];
            arg.field_18 = 1.0f;
            if (i == 6 && (s32)(*(ShipCommandWheelDrawRoot * *)&ship_command_wheel)->inner->field_03 != 1) {
                arg.field_18 = 0.0f;
            }
            if (i == 7 && (s32)(*(ShipCommandWheelDrawRoot * *)&ship_command_wheel)->inner->field_02 != 1) {
                arg.field_18 = 0.0f;
            }
        }

        else if (i >= 8 && i < 0xc) {
            arg.list = (*(ShipCommandWheelDrawRoot * *)&ship_command_wheel)->resources[i];
            arg.field_04 = 0.0001f * (f32)i + (-1.3f);
            if (i == 8) {
                arg.field_08 = (*(ShipCommandWheelDrawRoot * *)&ship_command_wheel)->inner->field_08;
            } else {
                arg.field_08 = 0.0f;
            }
            arg.flags = 0;
            arg.mode = 0;
            arg.field_14 = 1.0f;
            arg.field_18 = 1.0f;
        }

        else if (i >= 0xc && i < 0xe) {
            ShipCommandWheelDrawInner *inner = (*(ShipCommandWheelDrawRoot * *)&ship_command_wheel)->inner;
            s32 side;

            if ((s32)inner->field_05 == 1) {
                arg.list = (*(ShipCommandWheelDrawRoot * *)&ship_command_wheel)->resources[i];
                arg.field_04 = 0.0001f * (f32)i + (-1.2989999f);
                arg.field_08 = 1.0f;
                arg.flags = 0;
                arg.mode = 0;
                side = i != 0xc;
                arg.field_18 = inner->values_54[side];
                if (((inner->field_5e &
                    (1 << inner->field_5c[side])) != 0) & 1U) {
                    arg.field_14 = 1.0f;
                } else {
                    arg.field_14 = 0.5f;
                }
                ship_draw_sprite_group_context_f0(&arg);
            }
        }

        else if (i >= 0xe && i < 0x10) {
            SpriteGroup *resource;
            s8 state;

            arg.list = (*(ShipCommandWheelDrawRoot * *)&ship_command_wheel)->resources[i];
            arg.field_04 = 0.0001f * (f32)i + (-1.2989999f);
            arg.field_08 = 0.0f;
            arg.flags = 0;
            arg.mode = 0;
            arg.field_18 = (*(ShipCommandWheelDrawRoot * *)&ship_command_wheel)->inner->values_54[i != 0xe];
            arg.field_14 = 1.0f;

            if ((s32)(*(ShipCommandWheelDrawRoot * *)&ship_command_wheel)->inner->field_67 == 1) {
                state = (*(ShipCommandWheelDrawRoot * *)&ship_command_wheel)->inner->field_68;
                if (state >= 0 && state < 3) {
                    u8 level = (3 - (u8)state) * 0x15 + 0xc0;
                    u8 red = level, green = level, blue = 0xC0, alpha = 0xFF;

                    resource = (SpriteGroup *)arg.list;
                    GROUP_ENTRIES(resource)->color_14 = ((u32)alpha << 24) + ((u32)red << 16) + ((u32)green << 8) + blue;
                } else {
                    resource = (SpriteGroup *)arg.list;
                    GROUP_ENTRIES(resource)->color_14 = 0xffc8c8c8;
                    (*(ShipCommandWheelDrawRoot * *)&ship_command_wheel)->inner->field_68 = 4;
                    (*(ShipCommandWheelDrawRoot * *)&ship_command_wheel)->inner->field_67 = 0;
                }
                (*(ShipCommandWheelDrawRoot * *)&ship_command_wheel)->inner->field_68++;
            } else {
                GROUP_ENTRIES((SpriteGroup *)arg.list)->color_14 = 0xffc8c8c8;
            }
        }

        else {
            arg.list = (*(ShipCommandWheelDrawRoot * *)&ship_command_wheel)->resources[i];
            arg.field_04 = 0.0001f * (f32)i + (-1.2989999f);
            arg.field_08 = 0.0f;
            arg.flags = 0;
            arg.mode = 0;
            arg.field_14 = 1.0f;
            arg.field_18 = 1.0f;
        }

        if (i < 0xc || i >= 0xe) {
            ship_draw_sprite_group_context_f0(&arg);
        }
    }
    ship_command_wheel_report();
    skies_widescreen_pin(skies_pin);
}
#pragma STDC FP_CONTRACT DEFAULT /* skies: reset */

/* skies: a gear of the wheel, for ship_access.h: 0 not there, 1 there but not to be chosen, 2 ready. */
int ship_wheel_gear(int place)
{
    const ShipCommandWheelDrawInner *inner;

    if (ship_command_wheel == 0 || place < 0 || place > 7) {
        return 0;
    }
    inner = (*(ShipCommandWheelDrawRoot * *)&ship_command_wheel)->inner;
    if ((place == 6 && inner->field_03 != 1) || (place == 7 && inner->field_02 != 1)) {
        return 0;
    }
    return 1 + ((inner->field_5e >> place) & 1);
}

/* --- 0x8012CE60: replace the eight slot resources --- */

/*
 * ship_command_wheel_replace_resources: replace the eight slot resources.
 *
 * Game: releases each and installs its table entry (0x8C or 0x8D for slot six), then relays out.
 * In: as the decompiled source.
 * Out: none.
 * Side effects: writes the wheel state.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_command_wheel_replace_resources(void) {
    int i;
    void *resource;

    for (i = 0; i < 8; i++) {
        if ((*(ShipCommandWheelReplaceResourcesRoot * *)&ship_command_wheel)->inner->field_5f[i] == 1) {
            sprite_arena_release((*(ShipCommandWheelReplaceResourcesRoot * *)&ship_command_wheel)->resources[i]);
            switch (i) {
            case 0:
                resource = sprite_file_find_group(ship_hud_sprites2, 16);
                break;
            case 1:
                resource = sprite_file_find_group(ship_hud_sprites2, 14);
                break;
            case 2:
                resource = sprite_file_find_group(ship_hud_sprites2, 12);
                break;
            case 3:
                resource = sprite_file_find_group(ship_hud_sprites2, 11);
                break;
            case 4:
                resource = sprite_file_find_group(ship_hud_sprites2, 15);
                break;
            case 5:
                resource = sprite_file_find_group(ship_hud_sprites2, 13);
                break;
            case 6:
                if ((*(ShipCommandWheelReplaceResourcesRoot * *)&ship_command_wheel)->inner->field_04 == 0) {
                    resource = sprite_file_find_group(ship_hud_sprites2, 0x8C);
                } else {
                    resource = sprite_file_find_group(ship_hud_sprites2, 0x8D);
                }
                break;
            case 7:
                resource = sprite_file_find_group(ship_hud_sprites2, 17);
                break;
            default:
                resource = sprite_file_find_group(ship_hud_sprites2, 17);
                break;
            }
            (*(ShipCommandWheelReplaceResourcesRoot * *)&ship_command_wheel)->resources[i] = resource;
            ship_command_wheel_layout();
        }
    }

    (*(ShipCommandWheelReplaceResourcesRoot * *)&ship_command_wheel)->inner->field_05 = 1;
}

/* --- 0x8012CFC8: mode-8 highlight step of the ship_command_wheel wheel --- */

/* Mode-8 highlight step of the ship_command_wheel wheel: for each flagged entry,
 * cycles its resource through clones of 18, 19 and 8 on ticks 0..2 and
 * re-lays out the wheel; the caller advances the tick. */
void ship_command_wheel_highlight_step(void) {
    int i;

    for (i = 0; i < 8; i++) {
        if ((*(ShipCommandWheelHighlightStepRoot * *)&ship_command_wheel)->inner->field_5f[i] == 1) {
            switch ((*(ShipCommandWheelHighlightStepRoot * *)&ship_command_wheel)->inner->field_50) {
            /* Tick 0: the previous (tick-2) clone is not released (retail leak). */
            case 0:
                (*(ShipCommandWheelHighlightStepRoot * *)&ship_command_wheel)->inner->field_05 = 0;
                (*(ShipCommandWheelHighlightStepRoot * *)&ship_command_wheel)->resources[i] = sprite_copy_draw_context_head(sprite_file_find_group(ship_hud_sprites2, 18));
                ship_command_wheel_layout();
                break;
            case 1:
                sprite_arena_release((*(ShipCommandWheelHighlightStepRoot * *)&ship_command_wheel)->resources[i]);
                (*(ShipCommandWheelHighlightStepRoot * *)&ship_command_wheel)->resources[i] = sprite_copy_draw_context_head(sprite_file_find_group(ship_hud_sprites2, 19));
                ship_command_wheel_layout();
                break;
            case 2:
                sprite_arena_release((*(ShipCommandWheelHighlightStepRoot * *)&ship_command_wheel)->resources[i]);
                (*(ShipCommandWheelHighlightStepRoot * *)&ship_command_wheel)->resources[i] = sprite_copy_draw_context_head(sprite_file_find_group(ship_hud_sprites2, 8));
                ship_command_wheel_layout();
                break;
            }
        }
    }

    if ((*(ShipCommandWheelHighlightStepRoot * *)&ship_command_wheel)->inner->field_50 == 2) {
        /* The caller's increment restarts the cycle at tick 0. */
        (*(ShipCommandWheelHighlightStepRoot * *)&ship_command_wheel)->inner->field_50 = -1;
    }
}

/* --- 0x8012D0F4: initialise or replace the eight slot resources by mode --- */

/*
 * ship_command_wheel_init_resources: initialise or replace the eight slot resources by mode.
 *
 * Game: for modes 0, 1 and 2, then lays the wheel out and marks it ready.
 * In: as the decompiled source.
 * Out: none.
 * Side effects: writes the wheel state.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_command_wheel_init_resources(void) {
    int state = (*(ShipCommandWheelInitResourcesRoot * *)&ship_command_wheel)->inner->field_50;
    void *resource;

    switch (state) {
    case 0:
        (*(ShipCommandWheelInitResourcesRoot * *)&ship_command_wheel)->inner->field_05 = 0;
        (*(ShipCommandWheelInitResourcesRoot * *)&ship_command_wheel)->resources[0] = sprite_copy_draw_context_head(sprite_file_find_group(ship_hud_sprites2, 8));
        (*(ShipCommandWheelInitResourcesRoot * *)&ship_command_wheel)->resources[1] = sprite_copy_draw_context_head(sprite_file_find_group(ship_hud_sprites2, 8));
        (*(ShipCommandWheelInitResourcesRoot * *)&ship_command_wheel)->resources[2] = sprite_copy_draw_context_head(sprite_file_find_group(ship_hud_sprites2, 8));
        (*(ShipCommandWheelInitResourcesRoot * *)&ship_command_wheel)->resources[3] = sprite_copy_draw_context_head(sprite_file_find_group(ship_hud_sprites2, 8));
        (*(ShipCommandWheelInitResourcesRoot * *)&ship_command_wheel)->resources[4] = sprite_copy_draw_context_head(sprite_file_find_group(ship_hud_sprites2, 8));
        (*(ShipCommandWheelInitResourcesRoot * *)&ship_command_wheel)->resources[5] = sprite_copy_draw_context_head(sprite_file_find_group(ship_hud_sprites2, 8));
        (*(ShipCommandWheelInitResourcesRoot * *)&ship_command_wheel)->resources[6] = sprite_copy_draw_context_head(sprite_file_find_group(ship_hud_sprites2, 8));
        (*(ShipCommandWheelInitResourcesRoot * *)&ship_command_wheel)->resources[7] = sprite_copy_draw_context_head(sprite_file_find_group(ship_hud_sprites2, 8));
        ship_command_wheel_layout();
        break;
    case 1:
        sprite_arena_release((*(ShipCommandWheelInitResourcesRoot * *)&ship_command_wheel)->resources[0]);
        sprite_arena_release((*(ShipCommandWheelInitResourcesRoot * *)&ship_command_wheel)->resources[1]);
        sprite_arena_release((*(ShipCommandWheelInitResourcesRoot * *)&ship_command_wheel)->resources[2]);
        sprite_arena_release((*(ShipCommandWheelInitResourcesRoot * *)&ship_command_wheel)->resources[3]);
        sprite_arena_release((*(ShipCommandWheelInitResourcesRoot * *)&ship_command_wheel)->resources[4]);
        sprite_arena_release((*(ShipCommandWheelInitResourcesRoot * *)&ship_command_wheel)->resources[5]);
        sprite_arena_release((*(ShipCommandWheelInitResourcesRoot * *)&ship_command_wheel)->resources[6]);
        sprite_arena_release((*(ShipCommandWheelInitResourcesRoot * *)&ship_command_wheel)->resources[7]);
        (*(ShipCommandWheelInitResourcesRoot * *)&ship_command_wheel)->resources[0] = sprite_copy_draw_context_head(sprite_file_find_group(ship_hud_sprites2, 0x12));
        (*(ShipCommandWheelInitResourcesRoot * *)&ship_command_wheel)->resources[1] = sprite_copy_draw_context_head(sprite_file_find_group(ship_hud_sprites2, 0x12));
        (*(ShipCommandWheelInitResourcesRoot * *)&ship_command_wheel)->resources[2] = sprite_copy_draw_context_head(sprite_file_find_group(ship_hud_sprites2, 0x12));
        (*(ShipCommandWheelInitResourcesRoot * *)&ship_command_wheel)->resources[3] = sprite_copy_draw_context_head(sprite_file_find_group(ship_hud_sprites2, 0x12));
        (*(ShipCommandWheelInitResourcesRoot * *)&ship_command_wheel)->resources[4] = sprite_copy_draw_context_head(sprite_file_find_group(ship_hud_sprites2, 0x12));
        (*(ShipCommandWheelInitResourcesRoot * *)&ship_command_wheel)->resources[5] = sprite_copy_draw_context_head(sprite_file_find_group(ship_hud_sprites2, 0x12));
        (*(ShipCommandWheelInitResourcesRoot * *)&ship_command_wheel)->resources[6] = sprite_copy_draw_context_head(sprite_file_find_group(ship_hud_sprites2, 0x12));
        (*(ShipCommandWheelInitResourcesRoot * *)&ship_command_wheel)->resources[7] = sprite_copy_draw_context_head(sprite_file_find_group(ship_hud_sprites2, 0x12));
        ship_command_wheel_layout();
        break;
    case 2:
        sprite_arena_release((*(ShipCommandWheelInitResourcesRoot * *)&ship_command_wheel)->resources[0]);
        sprite_arena_release((*(ShipCommandWheelInitResourcesRoot * *)&ship_command_wheel)->resources[1]);
        sprite_arena_release((*(ShipCommandWheelInitResourcesRoot * *)&ship_command_wheel)->resources[2]);
        sprite_arena_release((*(ShipCommandWheelInitResourcesRoot * *)&ship_command_wheel)->resources[3]);
        sprite_arena_release((*(ShipCommandWheelInitResourcesRoot * *)&ship_command_wheel)->resources[4]);
        sprite_arena_release((*(ShipCommandWheelInitResourcesRoot * *)&ship_command_wheel)->resources[5]);
        sprite_arena_release((*(ShipCommandWheelInitResourcesRoot * *)&ship_command_wheel)->resources[6]);
        sprite_arena_release((*(ShipCommandWheelInitResourcesRoot * *)&ship_command_wheel)->resources[7]);
        (*(ShipCommandWheelInitResourcesRoot * *)&ship_command_wheel)->resources[0] = sprite_file_find_group(ship_hud_sprites2, 0x10);
        (*(ShipCommandWheelInitResourcesRoot * *)&ship_command_wheel)->resources[1] = sprite_file_find_group(ship_hud_sprites2, 0x0E);
        (*(ShipCommandWheelInitResourcesRoot * *)&ship_command_wheel)->resources[2] = sprite_file_find_group(ship_hud_sprites2, 0x0C);
        (*(ShipCommandWheelInitResourcesRoot * *)&ship_command_wheel)->resources[3] = sprite_file_find_group(ship_hud_sprites2, 0x0B);
        (*(ShipCommandWheelInitResourcesRoot * *)&ship_command_wheel)->resources[4] = sprite_file_find_group(ship_hud_sprites2, 0x0F);
        (*(ShipCommandWheelInitResourcesRoot * *)&ship_command_wheel)->resources[5] = sprite_file_find_group(ship_hud_sprites2, 0x0D);
        if ((*(ShipCommandWheelInitResourcesRoot * *)&ship_command_wheel)->inner->field_04 == 0) {
            resource = sprite_file_find_group(ship_hud_sprites2, 0x8C);
        } else {
            resource = sprite_file_find_group(ship_hud_sprites2, 0x8D);
        }
        (*(ShipCommandWheelInitResourcesRoot * *)&ship_command_wheel)->resources[6] = resource;
        (*(ShipCommandWheelInitResourcesRoot * *)&ship_command_wheel)->resources[7] = sprite_file_find_group(ship_hud_sprites2, 0x11);
        ship_command_wheel_layout();
        (*(ShipCommandWheelInitResourcesRoot * *)&ship_command_wheel)->inner->field_05 = 1;
        break;
    }
}

/* --- 0x8012D508: select the wheel's paired resources --- */

/*
 * ship_command_wheel_select_pair: select the wheel's paired resources.
 *
 * Game: picks the pair at +0x34 and +0x3C from the difference of the inner byte +0x5C and the
 *   argument, and resets two floats.
 * In: as the decompiled source.
 * Out: none.
 * Side effects: writes the wheel state.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_command_wheel_select_pair(int entry_index) {
    ShipCommandWheelSelectPairRoot *root = (*(ShipCommandWheelSelectPairRoot * *)&ship_command_wheel);
    s8 state = root->inner->field_5c - entry_index;

    root->inner->field_5d = state;
    switch (state) {
    case 0:
        (*(ShipCommandWheelSelectPairRoot * *)&ship_command_wheel)->resources[0x34 / 4] = sprite_file_find_group(ship_hud_sprites2, 0x19);
        (*(ShipCommandWheelSelectPairRoot * *)&ship_command_wheel)->resources[0x3c / 4] = sprite_file_find_group(ship_hud_sprites2, 0x32);
        break;
    case 1:
        (*(ShipCommandWheelSelectPairRoot * *)&ship_command_wheel)->resources[0x34 / 4] = sprite_file_find_group(ship_hud_sprites2, 0x17);
        (*(ShipCommandWheelSelectPairRoot * *)&ship_command_wheel)->resources[0x3c / 4] = sprite_file_find_group(ship_hud_sprites2, 0x30);
        break;
    case 2:
        (*(ShipCommandWheelSelectPairRoot * *)&ship_command_wheel)->resources[0x34 / 4] = sprite_file_find_group(ship_hud_sprites2, 0x15);
        (*(ShipCommandWheelSelectPairRoot * *)&ship_command_wheel)->resources[0x3c / 4] = sprite_file_find_group(ship_hud_sprites2, 0x2e);
        break;
    case 3:
        (*(ShipCommandWheelSelectPairRoot * *)&ship_command_wheel)->resources[0x34 / 4] = sprite_file_find_group(ship_hud_sprites2, 0x14);
        (*(ShipCommandWheelSelectPairRoot * *)&ship_command_wheel)->resources[0x3c / 4] = sprite_file_find_group(ship_hud_sprites2, 0x2d);
        break;
    case 4:
        (*(ShipCommandWheelSelectPairRoot * *)&ship_command_wheel)->resources[0x34 / 4] = sprite_file_find_group(ship_hud_sprites2, 0x18);
        (*(ShipCommandWheelSelectPairRoot * *)&ship_command_wheel)->resources[0x3c / 4] = sprite_file_find_group(ship_hud_sprites2, 0x31);
        break;
    case 5:
        (*(ShipCommandWheelSelectPairRoot * *)&ship_command_wheel)->resources[0x34 / 4] = sprite_file_find_group(ship_hud_sprites2, 0x16);
        (*(ShipCommandWheelSelectPairRoot * *)&ship_command_wheel)->resources[0x3c / 4] = sprite_file_find_group(ship_hud_sprites2, 0x2f);
        break;
    case 6:
        if ((*(ShipCommandWheelSelectPairRoot * *)&ship_command_wheel)->inner->field_04 == 0) {
            (*(ShipCommandWheelSelectPairRoot * *)&ship_command_wheel)->resources[0x34 / 4] = sprite_file_find_group(ship_hud_sprites2, 0x8e);
            (*(ShipCommandWheelSelectPairRoot * *)&ship_command_wheel)->resources[0x3c / 4] = sprite_file_find_group(ship_hud_sprites2, 0x90);
        } else {
            (*(ShipCommandWheelSelectPairRoot * *)&ship_command_wheel)->resources[0x34 / 4] = sprite_file_find_group(ship_hud_sprites2, 0x8f);
            (*(ShipCommandWheelSelectPairRoot * *)&ship_command_wheel)->resources[0x3c / 4] = sprite_file_find_group(ship_hud_sprites2, 0x90);
        }
        break;
    case 7:
        (*(ShipCommandWheelSelectPairRoot * *)&ship_command_wheel)->resources[0x34 / 4] = sprite_file_find_group(ship_hud_sprites2, 0x1a);
        (*(ShipCommandWheelSelectPairRoot * *)&ship_command_wheel)->resources[0x3c / 4] = sprite_file_find_group(ship_hud_sprites2, 0x33);
        break;
    }

    (*(ShipCommandWheelSelectPairRoot * *)&ship_command_wheel)->inner->field_54 = 1.0f;
    (*(ShipCommandWheelSelectPairRoot * *)&ship_command_wheel)->inner->field_58 = 0.0f;
}

/* --- 0x8012D760: rotate the eight wheel records by a stick delta --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */

/*
 * ship_command_wheel_rotate: rotate the eight wheel records by a stick delta.
 *
 * Game: turns the input into an angle delta and rotates each record about the pivot.
 * In: the input (8-bit).
 * Out: none.
 * Side effects: writes the wheel.
 * Confirmed: the decompiled source, which titles it so; not traced in a run
 */
void ship_command_wheel_rotate(int step_wide) { s8 step = (s8)step_wide; /* skies: narrowed on entry, as on PowerPC */
    Vec3f input;
    Vec3f output;
    Vec3f axis;
    ShipCommandWheelRotateMatrix matrix;
    unsigned int angle;
    int i;
    f32 delta;
    ShipCommandWheelRotateInner *inner;
    f32 zero;
    f32 one;
    f32 pivot_y;
    f32 offset_x;
    f32 pivot_x;
    f32 value;

    delta = 30.0f * (f32)step / 3.0f;
    (*(ShipCommandWheelRotateRoot * *)&ship_command_wheel)->inner->angle += delta;
    angle = (int)(182.04445f * delta);
    zero = 0.0f;
    one = 1.0f;
    pivot_x = 19.0f;
    offset_x = 102.0f;
    pivot_y = 381.0f;
    axis.x = zero;
    axis.y = zero;
    axis.z = one;

    for (i = 0; i < 8; i++) {
        ShipCommandWheelRotateRecord *record = (*(ShipCommandWheelRotateRoot * *)&ship_command_wheel)->records[i];

        input.x = pivot_x + record->x - offset_x;
        input.y = pivot_x + record->y - pivot_y;
        input.z = zero;
        render_matrix_set_identity(matrix);
        render_matrix_rotate_about_axis(matrix, &axis, angle);
        render_matrix_transform_point(matrix, &input, &output);
        record->x = offset_x + (output.x - pivot_x);
        record->y = pivot_y + (output.y - pivot_x);
    }

    inner = (*(ShipCommandWheelRotateRoot * *)&ship_command_wheel)->inner;
    value = (f32)(int)((-6.0f * inner->angle + 180.0f) * 182.04445f);
    inner->quantized[0] = value;
    inner = (*(ShipCommandWheelRotateRoot * *)&ship_command_wheel)->inner;
    value = (f32)(int)((-6.0f * inner->angle + 360.0f) * 182.04445f);
    inner->quantized[1] = value;
    inner = (*(ShipCommandWheelRotateRoot * *)&ship_command_wheel)->inner;
    value = (f32)(int)((-6.0f * inner->angle + 540.0f) * 182.04445f);
    inner->quantized[2] = value;
    inner = (*(ShipCommandWheelRotateRoot * *)&ship_command_wheel)->inner;
    value = (f32)(int)((-6.0f * inner->angle + 720.0f) * 182.04445f);
    inner->quantized[3] = value;
    inner = (*(ShipCommandWheelRotateRoot * *)&ship_command_wheel)->inner;
    value = (f32)(int)((-6.0f * inner->angle + 900.0f) * 182.04445f);
    inner->quantized[4] = value;
    inner = (*(ShipCommandWheelRotateRoot * *)&ship_command_wheel)->inner;
    value = (f32)(int)((-6.0f * inner->angle + 1080.0f) * 182.04445f);
    inner->quantized[5] = value;
    inner = (*(ShipCommandWheelRotateRoot * *)&ship_command_wheel)->inner;
    value = (f32)(int)((-6.0f * inner->angle + 1260.0f) * 182.04445f);
    inner->quantized[6] = value;
    inner = (*(ShipCommandWheelRotateRoot * *)&ship_command_wheel)->inner;
    value = (f32)(int)((-6.0f * inner->angle + 1440.0f) * 182.04445f);
    inner->quantized[7] = value;
    inner = (*(ShipCommandWheelRotateRoot * *)&ship_command_wheel)->inner;
    value = (f32)(int)(182.04445f * (-1.0f * (inner->angle / 3.0f)));
    inner->base = value;
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x8012DB18: lay out the eight-entry wheel --- */

#define ANGLE(degrees) (182.04445f * (degrees))

#define STORE_ANGLE(index, degrees) \
    angle = ANGLE(degrees); \
    value = (f32)(s32)angle; \
    (*(ShipCommandWheelLayoutOwner * *)&ship_command_wheel)->record_24->angles_10[index] = value

#define STORE_WIDE_ANGLE(index, degrees) \
    angle = ANGLE(degrees); \
    (*(ShipCommandWheelLayoutOwner * *)&ship_command_wheel)->record_24->angles_10[index] = (f32)(s32)(f64)angle

/*
 * ship_command_wheel_layout: lay out the eight-entry wheel.
 *
 * Game: places the eight entities of ship_command_wheel at 30-degree steps around (151, 316).
 * In: none.
 * Out: none.
 * Side effects: writes the wheel.
 * Confirmed: the decompiled source, which titles it so; not traced in a run
 */
void ship_command_wheel_layout(void)
{
    ShipCommandWheelRotateMatrix matrix;
    Vec3f source;
    Vec3f result;
    Vec3f axis;
    s32 i;
    ShipCommandWheelLayoutEntity *entity;
    s32 step;
    s32 k;
    f32 turn;
    f32 angle;
    f32 value;

    axis.x = 0.0f;
    axis.y = 0.0f;
    axis.z = 1.0f;
    for (i = 0; i < 8; i++) {
        entity = (*(ShipCommandWheelLayoutOwner * *)&ship_command_wheel)->entities_28[i];
        source.x = 69.0f;
        source.y = -45.0f;
        source.z = 0.0f;
        render_matrix_set_identity(matrix);
        render_matrix_rotate_about_axis(matrix, &axis, (s32)ANGLE(30.0f * (f32)i));
        render_matrix_transform_point(matrix, &source, &result);
        entity->x_14 = 151.0f + (result.x - source.x);
        entity->y_18 = 316.0f + (result.y - source.y);
    }

    STORE_ANGLE(0, 0.0f);
    STORE_ANGLE(1, -180.0f);
    STORE_ANGLE(2, -360.0f);
    STORE_ANGLE(3, -540.0f);
    STORE_ANGLE(4, -720.0f);
    STORE_ANGLE(5, -900.0f);
    STORE_ANGLE(6, -1080.0f);
    STORE_ANGLE(7, -1260.0f);

    turn = ANGLE(30.0f);
    step = -(s32)turn;
    for (k = 0; k < 3; k++) {
        axis.x = 0.0f;
        axis.y = 0.0f;
        axis.z = 1.0f;
        for (i = 0; i < 8; i++) {
            entity = (*(ShipCommandWheelLayoutOwner * *)&ship_command_wheel)->entities_28[i];
            source.x = (19.0f + entity->x_14) - 102.0f;
            source.y = (19.0f + entity->y_18) - 381.0f;
            source.z = 0.0f;
            render_matrix_set_identity(matrix);
            render_matrix_rotate_about_axis(matrix, &axis, step);
            render_matrix_transform_point(matrix, &source, &result);
            entity->x_14 = 102.0f + (result.x - 19.0f);
            entity->y_18 = 381.0f + (result.y - 19.0f);
        }
        STORE_ANGLE(0, -180.0f);
        STORE_ANGLE(1, -360.0f);
        STORE_ANGLE(2, -540.0f);
        STORE_ANGLE(3, -720.0f);
        STORE_ANGLE(4, -900.0f);
        STORE_ANGLE(5, -1080.0f);
        STORE_ANGLE(6, -1260.0f);
        STORE_WIDE_ANGLE(7, -1440.0f);
    }
}

/* --- 0x8012DFE0: load the command wheel's resources --- */

/*
 * Departure from the decomp: the
 * resource table (task slot 1 of ship_command_wheel) is the array of 18 host pointers that
 * its readers ship_command_wheel_reset, ship_command_wheel_resource_step and ship_command_wheel_select_pair index, 0x90 host bytes, so it
 * is allocated at sizeof instead of retail's 0x48, which the host stores overran.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0009 (task header).
 *
 * Fills the table with eighteen sprite groups of ship_hud_sprites2 (entry 6 by the wheel's
 * variant: 0x8C or 0x8D) and resets the wheel's eight entry scales and values.
 */

void ship_command_wheel_load_resources(void) {
    ShipCommandWheelLoadResourcesLoopCursor cursor;
    void *resource;

    (*(ShipCommandWheelLoadResourcesRoot * *)&ship_command_wheel)->resources = arena_allocate_tracked(sizeof(ShipCommandWheelLoadResourcesResources));
    (*(ShipCommandWheelLoadResourcesRoot * *)&ship_command_wheel)->resources->field_00 = sprite_file_find_group(ship_hud_sprites2, 0x10);
    (*(ShipCommandWheelLoadResourcesRoot * *)&ship_command_wheel)->resources->field_04 = sprite_file_find_group(ship_hud_sprites2, 0x0e);
    (*(ShipCommandWheelLoadResourcesRoot * *)&ship_command_wheel)->resources->field_08 = sprite_file_find_group(ship_hud_sprites2, 0x0c);
    (*(ShipCommandWheelLoadResourcesRoot * *)&ship_command_wheel)->resources->field_0c = sprite_file_find_group(ship_hud_sprites2, 0x0b);
    (*(ShipCommandWheelLoadResourcesRoot * *)&ship_command_wheel)->resources->field_10 = sprite_file_find_group(ship_hud_sprites2, 0x0f);
    (*(ShipCommandWheelLoadResourcesRoot * *)&ship_command_wheel)->resources->field_14 = sprite_file_find_group(ship_hud_sprites2, 0x0d);
    if ((*(ShipCommandWheelLoadResourcesRoot * *)&ship_command_wheel)->inner->field_04 == 0) {
        resource = sprite_file_find_group(ship_hud_sprites2, 0x8c);
    } else {
        resource = sprite_file_find_group(ship_hud_sprites2, 0x8d);
    }
    (*(ShipCommandWheelLoadResourcesRoot * *)&ship_command_wheel)->resources->field_18 = resource;
    (*(ShipCommandWheelLoadResourcesRoot * *)&ship_command_wheel)->resources->field_1c = sprite_file_find_group(ship_hud_sprites2, 0x11);
    (*(ShipCommandWheelLoadResourcesRoot * *)&ship_command_wheel)->resources->field_20 = sprite_file_find_group(ship_hud_sprites2, 0x09);
    (*(ShipCommandWheelLoadResourcesRoot * *)&ship_command_wheel)->resources->field_24 = sprite_file_find_group(ship_hud_sprites2, 0x0a);
    (*(ShipCommandWheelLoadResourcesRoot * *)&ship_command_wheel)->resources->field_28 = sprite_file_find_group(ship_hud_sprites2, 0x1b);
    (*(ShipCommandWheelLoadResourcesRoot * *)&ship_command_wheel)->resources->field_2c = sprite_file_find_group(ship_hud_sprites2, 0x1c);
    (*(ShipCommandWheelLoadResourcesRoot * *)&ship_command_wheel)->resources->field_30 = sprite_file_find_group(ship_hud_sprites2, 0x14);
    (*(ShipCommandWheelLoadResourcesRoot * *)&ship_command_wheel)->resources->field_34 = sprite_file_find_group(ship_hud_sprites2, 0x14);
    (*(ShipCommandWheelLoadResourcesRoot * *)&ship_command_wheel)->resources->field_38 = sprite_file_find_group(ship_hud_sprites2, 0x2d);
    (*(ShipCommandWheelLoadResourcesRoot * *)&ship_command_wheel)->resources->field_3c = sprite_file_find_group(ship_hud_sprites2, 0x2d);
    (*(ShipCommandWheelLoadResourcesRoot * *)&ship_command_wheel)->resources->field_40 = sprite_file_find_group(ship_hud_sprites2, 0x1d);
    resource = sprite_file_find_group(ship_hud_sprites2, 0x1e);
    (*(ShipCommandWheelLoadResourcesRoot * *)&ship_command_wheel)->resources->field_44 = resource;

    (*(ShipCommandWheelLoadResourcesRoot * *)&ship_command_wheel)->inner->field_10 = 0.0f;
    (*(ShipCommandWheelLoadResourcesRoot * *)&ship_command_wheel)->inner->values[0] = 1.0f;
    (*(ShipCommandWheelLoadResourcesRoot * *)&ship_command_wheel)->inner->field_14 = 0.0f;
    (*(ShipCommandWheelLoadResourcesRoot * *)&ship_command_wheel)->inner->values[1] = 1.0f;
    (*(ShipCommandWheelLoadResourcesRoot * *)&ship_command_wheel)->inner->field_18 = 0.0f;
    (*(ShipCommandWheelLoadResourcesRoot * *)&ship_command_wheel)->inner->values[2] = 1.0f;
    (*(ShipCommandWheelLoadResourcesRoot * *)&ship_command_wheel)->inner->field_1c = 0.0f;
    (*(ShipCommandWheelLoadResourcesRoot * *)&ship_command_wheel)->inner->values[3] = 1.0f;
    (*(ShipCommandWheelLoadResourcesRoot * *)&ship_command_wheel)->inner->field_20 = 0.0f;
    (*(ShipCommandWheelLoadResourcesRoot * *)&ship_command_wheel)->inner->values[4] = 1.0f;
    (*(ShipCommandWheelLoadResourcesRoot * *)&ship_command_wheel)->inner->field_24 = 0.0f;
    (*(ShipCommandWheelLoadResourcesRoot * *)&ship_command_wheel)->inner->values[5] = 1.0f;
    (*(ShipCommandWheelLoadResourcesRoot * *)&ship_command_wheel)->inner->field_28 = 0.0f;
    (*(ShipCommandWheelLoadResourcesRoot * *)&ship_command_wheel)->inner->values[6] = 1.0f;
    (*(ShipCommandWheelLoadResourcesRoot * *)&ship_command_wheel)->inner->field_2c = 0.0f;
    (*(ShipCommandWheelLoadResourcesRoot * *)&ship_command_wheel)->inner->values[7] = 1.0f;
    (*(ShipCommandWheelLoadResourcesRoot * *)&ship_command_wheel)->inner->field_0c = 0.0f;
    cursor.index = 0;
    cursor.offset = cursor.index;
    (*(ShipCommandWheelLoadResourcesRoot * *)&ship_command_wheel)->inner->field_5e = 0x0f;

    for (; cursor.index < 8; cursor.offset += 4, cursor.index++) {
        if (0x0f & (1 << cursor.index)) {
            *(float *)((u8 *)(*(ShipCommandWheelLoadResourcesRoot * *)&ship_command_wheel)->inner + 0x30 + cursor.offset) = 1.0f;
        } else {
            *(float *)((u8 *)(*(ShipCommandWheelLoadResourcesRoot * *)&ship_command_wheel)->inner + 0x30 + cursor.offset) = 0.5f;
        }
    }

    (*(ShipCommandWheelLoadResourcesRoot * *)&ship_command_wheel)->inner->field_03 = 0;
    (*(ShipCommandWheelLoadResourcesRoot * *)&ship_command_wheel)->inner->field_04 = 0;
    if ((*(ShipCommandWheelLoadResourcesRoot * *)&ship_command_wheel)->inner->field_04 == 0) {
        resource = sprite_file_find_group(ship_hud_sprites2, 0x8c);
    } else {
        resource = sprite_file_find_group(ship_hud_sprites2, 0x8d);
    }
    (*(ShipCommandWheelLoadResourcesRoot * *)&ship_command_wheel)->resources->field_18 = resource;
    (*(ShipCommandWheelLoadResourcesRoot * *)&ship_command_wheel)->inner->field_02 = 0;
    (*(ShipCommandWheelLoadResourcesRoot * *)&ship_command_wheel)->inner->field_5f[0] = 0;
    (*(ShipCommandWheelLoadResourcesRoot * *)&ship_command_wheel)->inner->field_5f[1] = 0;
    (*(ShipCommandWheelLoadResourcesRoot * *)&ship_command_wheel)->inner->field_5f[2] = 0;
    (*(ShipCommandWheelLoadResourcesRoot * *)&ship_command_wheel)->inner->field_5f[3] = 0;
    (*(ShipCommandWheelLoadResourcesRoot * *)&ship_command_wheel)->inner->field_5f[4] = 0;
    (*(ShipCommandWheelLoadResourcesRoot * *)&ship_command_wheel)->inner->field_5f[5] = 0;
    (*(ShipCommandWheelLoadResourcesRoot * *)&ship_command_wheel)->inner->field_5f[6] = 0;
    (*(ShipCommandWheelLoadResourcesRoot * *)&ship_command_wheel)->inner->field_5f[7] = 0;
    (*(ShipCommandWheelLoadResourcesRoot * *)&ship_command_wheel)->inner->field_5f[0] = 1;
    (*(ShipCommandWheelLoadResourcesRoot * *)&ship_command_wheel)->inner->field_05 = 1;
}

/* --- 0x8012E404: set the battle list's flag_31 --- */

/*
 * Departure from the decomp: the list
 * task's slot 0 (its payload) is at host +0x28, as the host header (task.h) has it,
 * where the decomp reads retail +0x24.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009 (task header).
 *
 * See the comment above the function.
 */

/* Sets the battle list's flag_31 (payload +0x31); ship_battle_list_draw_commands draws
 * sprites 12-14 when it is 1. */
void ship_battle_list_set_flag_31(int flag) {
    unsigned char *inner = ((unsigned char *)((SkiesTask *)ship_battle_list)->slots[0]);
    inner[0x31] = flag;
}

/* --- 0x8012E414: set the battle list's header-cursor flag --- */

/*
 * Departure from the decomp: the list task's slot 0 (its payload) is at host +0x28, as the host header (task.h)
 * has it, where the decomp reads retail +0x24.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009 (task header).
 *
 * See the comment above the function.
 */

/* Sets the battle list's header-cursor flag (payload +0x32); ship_list_cursor_pair_draw
 * draws its cursor pair when it is 1. */
void ship_battle_list_set_header_cursor(int header_cursor) {
    unsigned char *inner = ((unsigned char *)((SkiesTask *)ship_battle_list)->slots[0]);
    inner[0x32] = header_cursor;
}

/* --- 0x8012E424: set the battle list's row-enable mask --- */

/*
 * Departure from the decomp: the
 * list task's slot 0 (its payload) is at host +0x28, as the host header (task.h) has
 * it, where the decomp reads retail +0x24.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009 (task header).
 *
 * See the comment above the function.
 */

/* Sets the battle list's row-enable bitmask (payload +0x30); ship_battle_list_draw_rows
 * tints enabled rows bright. */
void ship_battle_list_set_row_mask(int mask) {
    unsigned char *inner = ((unsigned char *)((SkiesTask *)ship_battle_list)->slots[0]);
    inner[0x30] = mask;
}

/* --- 0x8012E434: copy the battle list's row icon ids --- */

/*
 * Departure from the decomp: the
 * list task's slot 0 (its payload) is at host +0x28, as the host header (task.h) has
 * it, where the decomp reads retail +0x24.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009 (task header).
 *
 * See the comment above the function.
 */

/* Copies the six row icon ids to payload +0x2A..+0x2F of ship_battle_list. */
void ship_battle_list_copy_row_icons(unsigned char *types) {
    (((unsigned char *)((SkiesTask *)ship_battle_list)->slots[0]))[0x2A] = types[0];
    (((unsigned char *)((SkiesTask *)ship_battle_list)->slots[0]))[0x2B] = types[1];
    (((unsigned char *)((SkiesTask *)ship_battle_list)->slots[0]))[0x2C] = types[2];
    (((unsigned char *)((SkiesTask *)ship_battle_list)->slots[0]))[0x2D] = types[3];
    (((unsigned char *)((SkiesTask *)ship_battle_list)->slots[0]))[0x2E] = types[4];
    (((unsigned char *)((SkiesTask *)ship_battle_list)->slots[0]))[0x2F] = types[5];
}

/* --- 0x8012E498: copy the battle list's row values --- */

/*
 * Departure from the decomp: the
 * list task's slot 0 (its payload) is at host +0x28, as the host header (task.h) has
 * it, where the decomp reads retail +0x24.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009 (task header).
 *
 * See the comment above the function.
 */

/* Copies the six row values to payload +0x24..+0x29 of ship_battle_list
 * (-2 prints a placeholder string, otherwise a number). */
void ship_battle_list_copy_row_values(unsigned char *row_values) {
    (((unsigned char *)((SkiesTask *)ship_battle_list)->slots[0]))[0x24] = row_values[0];
    (((unsigned char *)((SkiesTask *)ship_battle_list)->slots[0]))[0x25] = row_values[1];
    (((unsigned char *)((SkiesTask *)ship_battle_list)->slots[0]))[0x26] = row_values[2];
    (((unsigned char *)((SkiesTask *)ship_battle_list)->slots[0]))[0x27] = row_values[3];
    (((unsigned char *)((SkiesTask *)ship_battle_list)->slots[0]))[0x28] = row_values[4];
    (((unsigned char *)((SkiesTask *)ship_battle_list)->slots[0]))[0x29] = row_values[5];
}

/* --- 0x8012E4FC: copy the battle list's row entries --- */

/*
 * Departure from the decomp: the
 * list task's slot 0 (its payload) is at host +0x28, as the host header (task.h) has
 * it, where the decomp reads retail +0x24. The payload is a 0x38-byte block
 * (ship_battle_list_create_task) that the list's setters write at retail offsets, so it keeps retail
 * layout and its six row entries (+0x0C..+0x20) are guest addresses (guest.h). The
 * callers (ship_option_page_publish, ship_skill_menu_build_rows) pass an array of six host entry pointers (into
 * retail tables), which the decomp read as int words; it is read as pointers here.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header).
 *
 * See the comment above the function.
 */

/* Copies the six row entry words to payload +0x0C..+0x20 of ship_battle_list;
 * null entries are not drawn. */
void ship_battle_list_copy_row_entries(void **entries) {
    ((GuestPtr *)((SkiesTask *)ship_battle_list)->slots[0])[3] = GUEST(entries[0]);
    ((GuestPtr *)((SkiesTask *)ship_battle_list)->slots[0])[4] = GUEST(entries[1]);
    ((GuestPtr *)((SkiesTask *)ship_battle_list)->slots[0])[5] = GUEST(entries[2]);
    ((GuestPtr *)((SkiesTask *)ship_battle_list)->slots[0])[6] = GUEST(entries[3]);
    ((GuestPtr *)((SkiesTask *)ship_battle_list)->slots[0])[7] = GUEST(entries[4]);
    ((GuestPtr *)((SkiesTask *)ship_battle_list)->slots[0])[8] = GUEST(entries[5]);
}

/* --- 0x8012E560: set the battle list's highlighted row --- */

/*
 * Departure from the decomp: the
 * list task's slot 0 (its payload) is at host +0x28, as the host header (task.h) has
 * it, where the decomp reads retail +0x24.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009 (task header).
 *
 * See the comment above the function.
 */

/* Sets the battle list's highlighted row (payload +0x09, -1 = none). */
void ship_battle_list_set_highlighted_row(int row_index) {
    unsigned char *inner = ((unsigned char *)((SkiesTask *)ship_battle_list)->slots[0]);
    inner[9] = row_index;
}

/* --- 0x8012E570: set the battle list's payload byte +8 --- */

/*
 * Departure from the decomp: the
 * list task's slot 0 (its payload) is at host +0x28, as the host header (task.h) has
 * it, where the decomp reads retail +0x24.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009 (task header).
 *
 * See the comment above the function.
 */

/* Sets battle list payload byte +0x08 (no accepted reader found). */
/*
 * ship_battle_list_set_byte_08: set the battle list's payload byte +8.
 *
 * Game: stores the low byte in the ship_battle_list payload.
 * In: the value.
 * Out: none.
 * Side effects: writes the payload.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_battle_list_set_byte_08(int page) {
    unsigned char *inner = ((unsigned char *)((SkiesTask *)ship_battle_list)->slots[0]);
    inner[8] = page;
}

/* --- 0x8012E580: set the battle list's flag_07 --- */

/*
 * Departure from the decomp: the list
 * task's slot 0 (its payload) is at host +0x28, as the host header (task.h) has it,
 * where the decomp reads retail +0x24.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009 (task header).
 *
 * See the comment above the function.
 */

/* Sets the battle list's flag_07 (payload +0x07); 1 suppresses sprites 12-14. */
void ship_battle_list_set_flag_07(int flag) {
    unsigned char *inner = ((unsigned char *)((SkiesTask *)ship_battle_list)->slots[0]);
    inner[7] = flag;
}

/* --- 0x8012E590: set the battle list's selected tab --- */

/*
 * Departure from the decomp: the
 * list task's slot 0 (its payload) is at host +0x28, as the host header (task.h) has
 * it, where the decomp reads retail +0x24.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009 (task header).
 *
 * See the comment above the function.
 */

/* Sets the battle list's selected tab (payload +0x06), which positions the
 * header cursor. */
void ship_battle_list_set_selected_tab(int tab) {
    unsigned char *inner = ((unsigned char *)((SkiesTask *)ship_battle_list)->slots[0]);
    inner[6] = tab;
}

/* --- 0x8012E5A0: set the battle list's sprite mask --- */

/*
 * Departure from the decomp: the
 * list task's slot 0 (its payload) is at host +0x28, as the host header (task.h) has
 * it, where the decomp reads retail +0x24.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009 (task header).
 *
 * See the comment above the function.
 */

/* Sets the battle list's sprite bitmask (payload halfword +0x04). */
void ship_battle_list_set_sprite_mask(int sprite_mask) {
    unsigned short *inner = ((unsigned short *)((SkiesTask *)ship_battle_list)->slots[0]);
    inner[2] = sprite_mask;
}

/* --- 0x8012E5B0: set the battle list's kind --- */

/*
 * Departure from the decomp: the list
 * task's slot 0 (its payload) is at host +0x28, as the host header (task.h) has it,
 * where the decomp reads retail +0x24.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009 (task header).
 *
 * See the comment above the function.
 */

/* Sets the battle list's kind (payload +0x02). */
void ship_battle_list_set_kind(int kind) {
    unsigned char *inner = ((unsigned char *)((SkiesTask *)ship_battle_list)->slots[0]);
    inner[2] = kind;
}

/* --- 0x8012E5C0: set the battle list's hidden flag --- */

/*
 * Departure from the decomp: the
 * list task's slot 0 (its payload) is at host +0x28, as the host header (task.h) has
 * it, where the decomp reads retail +0x24.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009 (task header).
 *
 * Sets the battle list's hidden flag (payload +0x00) when the task exists.
 */

void ship_battle_list_set_hidden(int hidden) {
    unsigned char *outer = ship_battle_list;
    if (outer != 0) {
        unsigned char *inner = (unsigned char *)((SkiesTask *)outer)->slots[0];
        inner[0] = hidden;
    }
}

/* --- 0x8012E5D8: requests shutdown of the ship_battle_list battle list task (state 2) --- */

/* Requests shutdown of the ship_battle_list battle list task (state 2). */
void ship_battle_list_request_shutdown(void) {
    ship_battle_list[0x19] = 2;
}

/* --- 0x8012E5E8: creates the battle list task (callback ship_battle_list_task) with its 0x38-byte payload and starts it hidden --- */

/* Creates the battle list task (callback ship_battle_list_task) with its 0x38-byte
 * payload and starts it hidden. */
void ship_battle_list_create_task(void) {
    (*(SkiesTask * *)&ship_battle_list) = task_set_task(task_layer4, ship_battle_list_task);
    TASK_SLOT0(*(SkiesTask * *)&ship_battle_list) = arena_allocate_tracked(0x38);

    if ((*(SkiesTask * *)&ship_battle_list) != 0) {
        /* Hidden; ship_battle_list_reset_payload installs the other defaults. */
        ((unsigned char *)TASK_SLOT0(*(SkiesTask * *)&ship_battle_list))[0] = 1;
    }
}

/* --- 0x8012E640: battle list task callback --- */

/*
 * Departure from the decomp: the list task's
 * slot 0 (its payload) is at host +0x28, as the host header (task.h) has it, where the
 * decomp reads retail +0x24; the state (+0x19) and flags (+0x18) stay at their retail
 * offsets.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009 (task header).
 *
 * See the comment above the function.
 */

/* Battle list task callback: init loads resources and payload defaults
 * (ship_battle_list_load_resources); state 1 draws the sprites, rows and header cursor while
 * the list is not hidden; state 2 -> 0xFF -> finished flag 0x40.
 *
 * ship_battle_list_task: the ship battle's command list task.
 * Game: the list of weapons or commands that opens at the right of a ship battle: its
 *   frame and cursor (ship_battle_list_draw_commands), its rows' names, values and icons (ship_battle_list_draw_rows)
 *   and the header cursor (ship_list_cursor_pair_draw).
 * In: task, the task (state +0x19, flags +0x18; the payload ship_battle_list).
 * Out: nothing.
 * Side effects: as above. With --widescreen the list is drawn at the wide frame's
 *   right side, text included (skies_widescreen_pin; port only, off by default).
 * Confirmed: the s35 replay's first ship battle (frames 31291-31439) at 4:3, 16:9 and
 *   21:9; docs/widescreen.md "Edge pinning". */
void ship_battle_list_task(unsigned char *task) {
    int state = task[0x19];

    switch (state) {
    case 0:
    case 0xfe:
        ship_battle_list_load_resources();
        task[0x19] = 1;
        break;
    case 1:
        /* Payload byte 0: hidden flag. */
        if (*(signed char *)((unsigned char *)((SkiesTask *)ship_battle_list)->slots[0]) == 0 &&
            !skies_battle_bar_active()) { /* skies: --battle-bar draws a list of its own (port only) */
            const int skies_pin = skies_widescreen_pin(SKIES_PIN_RIGHT); /* skies: --widescreen edge pin */
            ship_battle_list_draw_commands();
            ship_battle_list_draw_rows();
            ship_list_cursor_pair_draw();
            skies_widescreen_pin(skies_pin);
        }
        break;
    case 2:
        task[0x19] = 0xff;
        break;
    case 0xff:
        task[0x18] |= 0x40;
        break;
    }
}
