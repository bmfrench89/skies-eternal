/*
 * lens_fx: effect records, Eff_ShamLensFx and the streak strip.
 */

#include "guest.h"
#include "msl_sqrtf.h"
#include "vec3f.h"
#include "field_actor.h"
#include "widescreen_pin.h" /* skies_widescreen_factor */

typedef signed int s32;

typedef unsigned int u32;
typedef float f32;
typedef unsigned char u8;
typedef unsigned short u16;
typedef int s32;
typedef signed short s16;

typedef struct StreakQuadQueueLong {
    f32 value_00;
    f32 value_04;
    f32 value_08;
    f32 value_0C;
    f32 value_10;
    u32 value_14;
    f32 value_18;
    f32 value_1C;
    f32 value_20;
    f32 value_24;
    f32 value_28;
    u32 value_2C;
    f32 value_30;
    f32 value_34;
    f32 value_38;
    f32 value_3C;
    f32 value_40;
    u32 value_44;
    f32 value_48;
    f32 value_4C;
    f32 value_50;
    f32 value_54;
    f32 value_58;
    u32 value_5C;
} StreakQuadQueueLong;

typedef struct StreakQuadQueueShort {
    f32 value_00;
    f32 value_04;
    f32 value_08;
    u32 value_0C;
    f32 value_10;
    f32 value_14;
    f32 value_18;
    u32 value_1C;
    f32 value_20;
    f32 value_24;
    f32 value_28;
    u32 value_2C;
    f32 value_30;
    f32 value_34;
    f32 value_38;
    u32 value_3C;
} StreakQuadQueueShort;

typedef struct StreakQuadQueueEntry {
    StreakQuadQueueLong value;
    void *source_60;
} StreakQuadQueueEntry;

typedef struct LensFxRecordRefreshVector {
    u32 x;
    u32 y;
    u32 z;
} LensFxRecordRefreshVector;

typedef struct LensFxRecordRefreshConfig {
    u8 pad_00[0x24];
    u32 value_24;
    u32 owner_28;
    LensFxRecordRefreshVector position_2C;
    LensFxRecordRefreshVector rotation_38;
    u32 value_44;
    u32 value_48;
    u32 value_4C;
    u32 value_50;
    u32 value_54;
    u32 value_58;
    u32 value_5C;
    u32 value_60;
    u32 value_64;
    u32 value_68;
    u32 value_6C;
    u32 value_70;
    u32 value_74;
    u32 value_78;
    u32 value_7C;
    f32 value_80;
    f32 value_84;
    f32 value_88;
    s32 value_8C;
    u32 value_90;
    f32 value_94;
    u32 value_98;
    f32 value_9C;
    f32 value_A0;
    u32 value_A4;
    u32 value_A8;
    u32 value_AC;
    u32 value_B0;
    u32 value_B4;
    u32 value_B8;
    u32 value_BC;
    u32 value_C0;
    u32 value_C4;
    u32 value_C8;
    u32 value_CC;
    f32 value_D0;
    u32 value_D4;
    u32 value_D8;
    u32 value_DC;
    u32 value_E0;
    u32 value_E4;
    u32 value_E8;
    u32 value_EC;
    f32 value_F0;
} LensFxRecordRefreshConfig;

typedef struct LensFxRecordRefreshChainValue {
    u32 value_00;
} LensFxRecordRefreshChainValue;

typedef struct LensFxRecordRefreshChainNode {
    GuestPtr value_00;
    u8 pad_04[0x04];
    GuestPtr value_08;
    GuestPtr value_0C;
} LensFxRecordRefreshChainNode;

typedef struct LensFxRecordRefreshInnerObject {
    u8 pad_00[0x10];
    GuestPtr config;
    u8 pad_14[0x0C];
    GuestPtr value_20;
} LensFxRecordRefreshInnerObject;

typedef struct LensFxRecordRefreshInner {
    u8 pad_00[0x17A];
    u16 value_17A;
    u8 pad_17C[0x4C];
    GuestPtr object_1C8;
    u8 pad_1CC[0x10];
    u32 value_1DC;
} LensFxRecordRefreshInner;

typedef struct LensFxRecordRefreshData {
    u32 flags;
    f32 value_04;
    f32 value_08;
    u32 value_0C;
    u32 value_10;
    u32 value_14;
    u8 value_18;
    u8 value_19;
    u8 value_1A;
    u8 value_1B;
    u8 value_1C;
    u8 value_1D;
    u8 value_1E;
    u8 value_1F;
    u8 value_20;
    u8 value_21;
    u8 value_22;
    u8 value_23;
    u32 value_24;
    u32 value_28;
    u32 value_2C;
    f32 value_30;
    f32 value_34;
    f32 value_38;
    f32 value_3C;
    f32 value_40;
    f32 value_44;
    f32 value_48;
    u8 pad_4C[0x04];
    f32 value_50;
    u16 value_54;
    u16 value_56;
    f32 value_58;
    f32 value_5C;
    f32 value_60;
    f32 value_64;
    f32 value_68;
    f32 value_6C;
    f32 value_70;
    f32 value_74;
    u8 pad_78[0x08];
    u32 value_80;
    u8 pad_84[0x04];
    GuestPtr value_88;
    f32 value_8C;
    f32 value_90;
    f32 value_94;
    u32 value_98;
    f32 value_9C;
    f32 value_A0;
    f32 value_A4;
    u32 value_A8;
    f32 value_AC;
    f32 value_B0;
    f32 value_B4;
    u32 value_B8;
    f32 value_BC;
    f32 value_C0;
    f32 value_C4;
    u32 value_C8;
    f32 value_CC;
    u32 value_D0;
    u32 value_D4;
} LensFxRecordRefreshData;

typedef struct LensFxTaskData {
    u32 flags;
    u8 pad_04[0x84];
    GuestPtr field_88;
    u8 pad_8C[0x74];
} LensFxTaskData;

typedef struct LensFxTaskConfig2 {
    u32 value_00;
    u8 pad_04[0x20];
    u32 value_24;
} LensFxTaskConfig2;

typedef struct LensFxTaskConfig1 {
    u8 pad_00[0x10];
    GuestPtr value_10;
} LensFxTaskConfig1;

typedef struct LensFxTaskSub {
    u8 pad_00[0x1A0];
    u32 value_1A0;
} LensFxTaskSub;

typedef struct LensFxTaskObject {
    u8 pad_00[0x18];
    u8 flags;
    u8 state;
    u8 pad_1A;
    u8 field_1B;
    u8 pad_1C[4];
    f32 field_20;
    FieldActor *inner;
    u8 pad_28[0x234];
} LensFxTaskObject;

typedef struct StreakLightFalloffVertex {
    u8 pad_00[0x0C];
    u32 color;
} StreakLightFalloffVertex;

typedef struct StreakLightFalloffLight {
    u32 flags;
    f32 x;
    f32 y;
    u8 pad_0C[0x38];
    f32 inner_radius;
    f32 outer_radius;
    u8 pad_4C[0x40];
    StreakLightFalloffVertex vertices[4];
    u8 pad_CC[4];
    s32 alpha;
    s32 alpha_min;
} StreakLightFalloffLight;

typedef struct StreakStripRebuildVertex {
    f32 x;
    f32 y;
    f32 z;
    f32 u;
    f32 v;
    u32 color;
} StreakStripRebuildVertex;

typedef struct StreakStripRebuildQuad {
    StreakStripRebuildVertex v[4];
} StreakStripRebuildQuad;

typedef struct StreakStripRebuildStreak {
    u32 flags_00;
    u8 pad_04[0x14];
    u8 colors_18[3][4];
    s32 count_24;
    s32 count_28;
    s32 count_2C;
    u8 pad_30[0x10];
    f32 far_40;
    u8 pad_44[0x0C];
    f32 blend_50;
    u8 pad_54[0x34];
    GuestPtr quads_88;
    u8 pad_8C[0x4C];
} StreakStripRebuildStreak;

typedef struct StreakQuadUpdateVec2 {
    f32 x;
    f32 y;
} StreakQuadUpdateVec2;

typedef struct StreakQuadUpdateQuad {
    StreakStripRebuildVertex vertices[4];
} StreakQuadUpdateQuad;

typedef struct StreakQuadUpdateData {
    u32 flags;
    StreakQuadUpdateVec2 target_04;
    s32 size_0C;
    s32 size_10;
    s32 size_14;
    char pad_18[0x0C];
    s32 count_24;
    s32 count_28;
    s32 count_2C;
    f32 spread_30;
    f32 spread_34;
    f32 spacing_38;
    f32 scale_3C;
    char pad_40[0x0C];
    s32 angle_4C;
    f32 fraction_50;
    s16 mode_54;
    s16 operation_56;
    f32 curve_58[8];
    StreakQuadUpdateVec2 curve_out_78;
    u32 owner_80;
    char pad_84[4];
    GuestPtr quads_88;
    char shadow_8C[0x4C];
} StreakQuadUpdateData;

typedef struct StreakQuadUpdateRenderState {
    char pad_00[4];
    char pad_04[0x15];
    unsigned char kind_19;
} StreakQuadUpdateRenderState;

typedef struct StreakQuadUpdateRender {
    char pad_00[4];
    GuestPtr state_04;
} StreakQuadUpdateRender;

typedef struct StreakQuadUpdateSub {
    char pad_00[0x1A0];
    s32 value_1A0;
} StreakQuadUpdateSub;

typedef struct StreakQuadUpdateContext {
    u32 words[7];
    s32 mode;
    s32 operation;
    u32 other;
} StreakQuadUpdateContext;

typedef struct StreakQuadUpdateMatrix {
    f32 m[4][4];
} StreakQuadUpdateMatrix;

_Static_assert(sizeof(LensFxRecordRefreshConfig) == 0xF4, "the parameter list items up to +0xF0");
_Static_assert(__builtin_offsetof(LensFxRecordRefreshInner, value_17A) == 0x17A, "actor id is retail +0x17A");
_Static_assert(__builtin_offsetof(LensFxRecordRefreshInner, object_1C8) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(__builtin_offsetof(LensFxRecordRefreshInner, value_1DC) == 0x1DC, "actor route base is retail +0x1DC");
_Static_assert(sizeof(LensFxRecordRefreshInner) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(sizeof(LensFxRecordRefreshData) == 0xD8, "the effect record is 0xD8 bytes");
_Static_assert(__builtin_offsetof(LensFxTaskData, field_88) == 0x88, "the effect record's element buffer is retail +0x88");
_Static_assert(__builtin_offsetof(LensFxTaskConfig1, value_10) == 0x10, "record parameter list is retail +0x10");
_Static_assert(__builtin_offsetof(LensFxTaskObject, flags) == 0x18, "task flags at +0x18 (task.h)");
_Static_assert(__builtin_offsetof(LensFxTaskObject, field_20) == 0x20, "task priority at +0x20 (task.h)");
_Static_assert(__builtin_offsetof(LensFxTaskObject, inner) == 0x28, "task slot 0 is at host +0x28 (task.h)");
_Static_assert(sizeof(StreakStripRebuildQuad) == 0x60, "quads are 0x60 bytes");
_Static_assert(__builtin_offsetof(StreakStripRebuildStreak, far_40) == 0x40, "far depth at retail +0x40");
_Static_assert(__builtin_offsetof(StreakStripRebuildStreak, blend_50) == 0x50, "blend at retail +0x50");
_Static_assert(__builtin_offsetof(StreakStripRebuildStreak, quads_88) == 0x88, "quad array at retail +0x88");
_Static_assert(sizeof(StreakStripRebuildStreak) == 0xD8, "the streak record is 0xD8 bytes");
_Static_assert(__builtin_offsetof(StreakQuadUpdateData, owner_80) == 0x80, "streak record +0x80 keeps its retail offset");
_Static_assert(__builtin_offsetof(StreakQuadUpdateData, quads_88) == 0x88, "streak record quad array is retail +0x88");
_Static_assert(sizeof(StreakQuadUpdateData) == 0xD8, "the streak record is 0xD8 bytes");
_Static_assert(__builtin_offsetof(StreakQuadUpdateRender, state_04) == 0x04, "script state task slot is retail +0x04");

extern int heap_current_index;
extern StreakQuadQueueEntry *streak_quads;
extern s32 streak_quad_count;

extern double __fabs(double value);
extern void heap_free(s32 heap_index, void *allocation);
extern void *heap_allocate_zeroed(s32 heap_index, u32 size);
extern void bspline_point_2d(f32 *points, s32 count, s32 degree, StreakQuadUpdateVec2 *output, f32 t);
extern void script_actor_step(FieldActor *);
extern void script_handler_install(FieldActor *, s32, void (*)(void));
extern void actor_script_state_free(FieldActor *);
extern void actor_script_state_create(LensFxTaskObject *);
extern FieldActor *actor_script_target(FieldActor *inner);
extern void draw_context_pop(s32 value);
extern s32 draw_context_push(StreakQuadUpdateContext *context);
extern void draw_context_init_default(StreakQuadUpdateContext *context);
extern void arena_free_list0(void *);
extern LensFxRecordRefreshData *arena_allocate_counted_list0(s32 heap, u32 size);
extern s32 script_object_queue_tag1a(u32, u32);
extern s32 script_object_queue_tag19(u32 value, u32 owner, u32 identifier, const void *position, const void *rotation);
extern double fn_802629B0(double y, double x);
extern f32 angle_cosine_16bit(s32 angle);
extern f32 angle_sine_16bit(s32 angle);
extern void render_matrix_transform_direction(StreakQuadUpdateMatrix *matrix, const Vec3f *source, Vec3f *destination);
extern void render_matrix_copy_current_out(StreakQuadUpdateMatrix *matrix);
extern void render_matrix_get_translation(StreakQuadUpdateMatrix *matrix, Vec3f *output);
extern void render_matrix_project_to_screen(StreakQuadUpdateMatrix *matrix, const Vec3f *input, StreakQuadUpdateVec2 *output);
extern void render_setup_empty_stub(void *slot);
extern void *memset(void *, s32, u32);

void streak_quad_queue(void *source, void *owner);
s32 lens_fx_record_refresh(LensFxRecordRefreshInner *inner, LensFxRecordRefreshData *data, s32 mode);
void lens_fx_task(LensFxTaskObject *object);
int lens_fx_callback13_stub(void);
f32 streak_light_falloff(StreakLightFalloffLight *light, f32 x, f32 y);
s32 streak_strip_rebuild(f32 depth, f32 x, f32 y, void *streak);
s32 streak_quad_update(FieldActor *inner);

/* --- 0x8011D7BC: queue a streak quad --- */

/*
 * streak_quad_queue: queue a streak quad.
 *
 * Game: appends a four-vertex record to the 20-entry table streak_quads: the 0x60-byte form as is
 *   with an owner, the 0x40-byte form widened with zeroes without.
 * In: the record, owner or 0.
 * Out: none.
 * Side effects: appends; ignores a 21st.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void streak_quad_queue(void *source, void *owner) {
    StreakQuadQueueEntry *entry;

    if (streak_quad_count >= 0x14)
        return;

    entry = &streak_quads[streak_quad_count];
    if (owner != 0) {
        entry->value.value_00 = ((StreakQuadQueueLong *)source)->value_00;
        entry->value.value_04 = ((StreakQuadQueueLong *)source)->value_04;
        entry->value.value_08 = ((StreakQuadQueueLong *)source)->value_08;
        entry->value.value_0C = ((StreakQuadQueueLong *)source)->value_0C;
        entry->value.value_10 = ((StreakQuadQueueLong *)source)->value_10;
        entry->value.value_14 = ((StreakQuadQueueLong *)source)->value_14;
        entry->value.value_18 = ((StreakQuadQueueLong *)source)->value_18;
        entry->value.value_1C = ((StreakQuadQueueLong *)source)->value_1C;
        entry->value.value_20 = ((StreakQuadQueueLong *)source)->value_20;
        entry->value.value_24 = ((StreakQuadQueueLong *)source)->value_24;
        entry->value.value_28 = ((StreakQuadQueueLong *)source)->value_28;
        entry->value.value_2C = ((StreakQuadQueueLong *)source)->value_2C;
        entry->value.value_30 = ((StreakQuadQueueLong *)source)->value_30;
        entry->value.value_34 = ((StreakQuadQueueLong *)source)->value_34;
        entry->value.value_38 = ((StreakQuadQueueLong *)source)->value_38;
        entry->value.value_3C = ((StreakQuadQueueLong *)source)->value_3C;
        entry->value.value_40 = ((StreakQuadQueueLong *)source)->value_40;
        entry->value.value_44 = ((StreakQuadQueueLong *)source)->value_44;
        entry->value.value_48 = ((StreakQuadQueueLong *)source)->value_48;
        entry->value.value_4C = ((StreakQuadQueueLong *)source)->value_4C;
        entry->value.value_50 = ((StreakQuadQueueLong *)source)->value_50;
        entry->value.value_54 = ((StreakQuadQueueLong *)source)->value_54;
        entry->value.value_58 = ((StreakQuadQueueLong *)source)->value_58;
        entry->value.value_5C = ((StreakQuadQueueLong *)source)->value_5C;
    } else {
        entry->value.value_00 = ((StreakQuadQueueShort *)source)->value_00;
        entry->value.value_04 = ((StreakQuadQueueShort *)source)->value_04;
        entry->value.value_08 = ((StreakQuadQueueShort *)source)->value_08;
        entry->value.value_0C = 0.0f;
        entry->value.value_10 = 0.0f;
        entry->value.value_14 = ((StreakQuadQueueShort *)source)->value_0C;
        entry->value.value_18 = ((StreakQuadQueueShort *)source)->value_10;
        entry->value.value_1C = ((StreakQuadQueueShort *)source)->value_14;
        entry->value.value_20 = ((StreakQuadQueueShort *)source)->value_18;
        entry->value.value_24 = 0.0f;
        entry->value.value_28 = 0.0f;
        entry->value.value_2C = ((StreakQuadQueueShort *)source)->value_1C;
        entry->value.value_30 = ((StreakQuadQueueShort *)source)->value_20;
        entry->value.value_34 = ((StreakQuadQueueShort *)source)->value_24;
        entry->value.value_38 = ((StreakQuadQueueShort *)source)->value_28;
        entry->value.value_3C = 0.0f;
        entry->value.value_40 = 0.0f;
        entry->value.value_44 = ((StreakQuadQueueShort *)source)->value_2C;
        entry->value.value_48 = ((StreakQuadQueueShort *)source)->value_30;
        entry->value.value_4C = ((StreakQuadQueueShort *)source)->value_34;
        entry->value.value_50 = ((StreakQuadQueueShort *)source)->value_38;
        entry->value.value_54 = 0.0f;
        entry->value.value_58 = 0.0f;
        entry->value.value_5C = ((StreakQuadQueueShort *)source)->value_3C;
    }
    entry->source_60 = owner;
    streak_quad_count++;
}

/* --- 0x8011D958: initialise or refresh an effect record from its object's configuration --- */

/*
 * Departure from the decomp: the configuration is the object's field record
 * parameter list (the 0x68-byte record at the actor's +0x1C8, model_data.h), which
 * keeps its retail layout in the field data file: the model relocation (model_load_relocate_mld)
 * turns the record's +0x10 list and +0x20 texture list into guest addresses
 * (guest.h), which spawned_task_init_object's override reads the same way, and every list item is
 * a 32-bit data word in host order (src/formats/model_data.c). The items the
 * decomp declares as pointers (+0x28 owner, +0x90, +0x98, +0xA4..+0xB0, +0xBC) only
 * travel as data or are tested against 0, so they are u32: as pointers they would
 * move every later item on a 64-bit host. The owner goes to script_object_queue_tag19 as the u32
 * word its override takes. The current-value chain from the texture list (entries, the bound cache
 * record at the entry's +0x08 and its slot at +0x0C) is guest addresses as
 * render_texture_bind_record_to_entry_wrapper and texture_list_load_by_key store them. The effect record is the 0xD8-byte block
 * lens_fx_task allocates and clears at that size, so it keeps its retail layout and
 * its element buffer at +0x88 is a guest address too: the decomp's pointer would
 * move +0x8C..+0xD4 by 4 bytes and the last store would land past the block. The
 * packed colour word is built with shifts so it holds retail's value (+0xC8 item in
 * the high byte, then +0xC4, +0xC0, and the +0xCC item in the low byte); the
 * decomp's byte stores through a union give it the reverse order on a little-endian
 * host.
 * The object is the actor (the 0x270-byte payload), which keeps its retail layout:
 * its record slot (+0x1C8) is a guest address and the route base stays at +0x1DC.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * Mode 0 clears the flags, posts the configured value, owner, identifier (+0x17A
 * plus +0x1DC), position and rotation through script_object_queue_tag19, takes the element counts
 * from the configuration and allocates count x 0x60 bytes (0 on failure); refresh
 * modes keep only the flags above bit 12. Both copy the scalar items, derive the
 * normalised and converted values, map the selector at +0x8C and the non-zero items
 * to flags, read the current value through the texture chain, set the output
 * defaults, pack the colour into four slots and copy the +0xD8 item's low byte when
 * flag 0x200 is set. Returns 1.
 */

s32 lens_fx_record_refresh(LensFxRecordRefreshInner *inner, LensFxRecordRefreshData *data, s32 mode) {
    LensFxRecordRefreshConfig *config;
    LensFxRecordRefreshChainNode *nested;
    const void *position;
    void *allocation;
    u32 packed;
    u32 nested_value;
    f32 color_value;

    config = HOST(((LensFxRecordRefreshInnerObject *)HOST(inner->object_1C8))->config);
    if (mode == 0) {
        data->flags = 0;
        position = &config->position_2C;
        script_object_queue_tag19(config->value_24, config->owner_28,
                    inner->value_17A + inner->value_1DC,
                    position, (const u8 *)position + 0x0C);
        data->value_24 = config->rotation_38.y;
        data->value_28 = config->rotation_38.z;
        data->value_2C = data->value_24 + data->value_28;
        allocation = arena_allocate_counted_list0(1, data->value_2C * 0x60);
        if (allocation == 0)
            return 0;
        data->value_88 = GUEST(allocation);
    } else {
        data->flags = (data->flags >> 13) << 13;
    }

    data->value_0C = config->value_44;
    data->value_19 = config->value_48;
    data->value_1A = config->value_4C;
    data->value_1B = config->value_50;
    data->value_18 = config->value_54;
    data->value_10 = config->value_58;
    data->value_1D = config->value_5C;
    data->value_1E = config->value_60;
    data->value_1F = config->value_64;
    data->value_1C = config->value_68;
    data->value_14 = config->value_6C;
    data->value_21 = config->value_70;
    data->value_22 = config->value_74;
    data->value_23 = config->value_78;
    data->value_20 = config->value_7C;
    data->value_34 = config->value_84;
    data->value_38 = config->value_88;
    data->value_30 = 1.0f / (1.0f + data->value_34);
    data->value_40 = -1.0f / config->value_94;
    data->value_3C = config->value_80;
    data->value_58 = 0.0f;
    data->value_5C = 0.0f;
    data->value_60 = 30.0f;
    data->value_64 = (f32)config->value_E4;
    data->value_68 = 50.0f;
    data->value_6C = (f32)config->value_E8;
    data->value_70 = 100.0f;
    data->value_74 = 100.0f;
    data->value_54 = config->value_B4;
    data->value_56 = config->value_B8;
    data->value_44 = config->value_9C;
    data->value_48 = config->value_A0;
    data->value_50 = config->value_F0;
    data->value_04 = 320.0f;
    data->value_08 = 240.0f;

    switch (config->value_8C) {
    case 1:
        data->flags |= 2;
        break;
    case 2:
        data->flags |= 4;
        break;
    case 3:
        data->flags |= 8;
        break;
    default:
        break;
    }
    if (config->value_90 != 0)
        data->flags |= 0x10;
    if (config->value_98 != 0)
        data->flags |= 0x20;
    if (config->value_A4 != 0)
        data->flags |= 0x40;
    if (config->value_A8 != 0)
        data->flags |= 0x80;
    if (config->value_AC != 0)
        data->flags |= 0x01000000U;
    if (config->value_B0 != 0)
        data->flags |= 1;
    if (config->value_BC != 0)
        data->flags |= 0x100;
    if (config->value_D4 != 0)
        data->flags |= 0x200;
    if (config->value_DC != 0)
        data->flags |= 0x400;
    if (config->value_E0 != 0)
        data->flags |= 0x800;
    if (config->value_EC != 0)
        data->flags |= 0x1000;

    nested = HOST(((LensFxRecordRefreshInnerObject *)HOST(inner->object_1C8))->value_20);
    if (nested != 0) {
        nested = HOST(nested->value_00);
        nested = HOST(nested->value_08);
    } else {
        nested = 0;
    }
    nested_value = ((LensFxRecordRefreshChainValue *)HOST(nested->value_0C))->value_00;
    data->value_80 = nested_value;
    data->value_CC = config->value_D0;
    data->value_9C = 0.0f;
    data->value_8C = 0.0f;
    data->value_B0 = 0.0f;
    data->value_90 = 0.0f;
    data->value_BC = 640.0f;
    data->value_AC = 640.0f;
    data->value_C0 = 480.0f;
    data->value_A0 = 480.0f;
    color_value = data->value_CC;
    data->value_C4 = color_value;
    data->value_B4 = color_value;
    data->value_A4 = color_value;
    data->value_94 = color_value;
    packed = (u32)(u8)config->value_C8 << 24 | (u32)(u8)config->value_C4 << 16 |
             (u32)(u8)config->value_C0 << 8 | (u8)config->value_CC;
    data->value_D0 = config->value_CC;
    data->value_C8 = packed;
    data->value_B8 = packed;
    data->value_A8 = packed;
    data->value_98 = packed;
    if ((data->flags & 0x200) != 0)
        data->value_D4 = config->value_D8 & 0xFF;
    else
        data->value_D4 = 0;
    return 1;
}

/* --- 0x8011DD9C: effect object task callback --- */

/*
 * Departure from the decomp: the object's
 * actor (its 0x270-byte payload, task slot 0 at host +0x28 as task.h has it) keeps its
 * retail layout: its field record (+0x1C8), script state (+0x1D8) and effect record
 * (+0x25C) slots are guest addresses, and so is the record's parameter list (+0x10,
 * model_data.h), whose item at +0x24 is the u32 data word script_object_queue_tag1a takes. The
 * effect record is the 0xD8-byte block allocated here; its element buffer at +0x88 is
 * a guest address, as lens_fx_record_refresh's override stores it.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header and actor layout).
 *
 * State 0 allocates the shared 0x7D0-byte scratch block once, marks the actor busy
 * and, for records with at least 0x3D parameters, allocates and clears the effect
 * record, creates the script state (actor_script_state_create) and installs streak_quad_update (slot 0) and
 * lens_fx_callback13_stub (slot 13); otherwise waits in state 4 for the parameters. State 1 runs
 * the script (script_actor_step) and on a +0x1FB request frees the element buffer, clears
 * the record and posts the effect (script_object_queue_tag1a). State 2 (re)initialises the record
 * (lens_fx_record_refresh) and runs the script. State 0xFF (or an inherited kill, flag 0x20)
 * frees the scratch block, the element buffer, the record and the script state and
 * sets the kill flag. Every pass resets the priority.
 */

void lens_fx_task(LensFxTaskObject *object) {
    FieldActor *inner = object->inner;
    LensFxTaskData *data = HOST(inner->slots_25C);

    if ((object->flags & 0x20) != 0)
        object->state = 0xFF;

    switch (object->state) {
    case 0:
        goto state0;
    case 1:
        goto state1;
    case 2:
        goto state2;
    case 3:
        goto done;
    case 4:
        goto state4;
    case 5:
        goto done;
    case 0xFF:
        goto stateFF;
    default:
        goto done;
    }

state0:
        if ((*(void * *)&streak_quads) == 0) {
            (*(void * *)&streak_quads) = heap_allocate_zeroed(heap_current_index, 0x7D0);
            streak_quad_count = 0;
        }
        object->field_1B = 0xFA;
        inner->marker_26C = 1;
        if (((LensFxTaskConfig2 *)HOST(((LensFxTaskConfig1 *)HOST(inner->input))->value_10))->value_00 < 0x3D) {
            object->state = 4;
            goto done;
        }
        data = arena_allocate_counted_list0(1, 0xD8);
        memset(data, 0, 0xD8);
        inner->slots_25C = GUEST(data);
        inner->pending = 0;
        actor_script_state_create(object);
        script_handler_install(inner, 0, streak_quad_update);
        script_handler_install(inner, 0xD, (void (*)(void))lens_fx_callback13_stub);
        ((LensFxTaskSub *)HOST(inner->node_1D8))->value_1A0 = 0;
        object->state = 1;
        goto done;

state1:
        script_actor_step(inner);
        if (inner->active == 1) {
            if (data->field_88 != 0) {
                arena_free_list0(HOST(data->field_88));
                data->field_88 = 0;
            }
            memset(data, 0, 0xD8);
            script_object_queue_tag1a(((LensFxTaskConfig2 *)HOST(((LensFxTaskConfig1 *)HOST(inner->input))->value_10))->value_24,
                        inner->id_17A);
            inner->active = 0;
        }
        goto done;

state2:
        if (inner->pending == 1) {
            if (lens_fx_record_refresh(inner, data, 0) == 0)
                goto done;
            inner->pending = 0;
        }
        if ((data->flags & 0x01000000) != 0)
            lens_fx_record_refresh(inner, data, 1);
        script_actor_step(inner);
        goto done;

state4:
        if (inner != 0 && ((LensFxTaskConfig2 *)HOST(((LensFxTaskConfig1 *)HOST(inner->input))->value_10))->value_00 >= 0x3D)
            object->state = 0;
        goto done;

stateFF:
        if ((*(void * *)&streak_quads) != 0) {
            heap_free(heap_current_index, (*(void * *)&streak_quads));
            (*(void * *)&streak_quads) = 0;
        }
        if (data != 0 && data->field_88 != 0) {
            arena_free_list0(HOST(data->field_88));
            data->field_88 = 0;
        }
        if (inner->slots_25C != 0) {
            arena_free_list0(HOST(inner->slots_25C));
            inner->slots_25C = 0;
        }
        actor_script_state_free(inner);
        object->flags |= 0x40;
        goto done;

done:
    object->field_20 = -1.5f;
}

/* --- 0x8011E040: "Eff_ShamLensFx" (lens_fx_task) route callback 13 stub --- */

/* "Eff_ShamLensFx" (lens_fx_task) route callback 13 stub. Always returns 1. */
int lens_fx_callback13_stub(void) {
    return 1;
}

/* --- 0x8011E048: how strongly a streak's light reaches a point --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */

/*
 * streak_light_falloff: how strongly a streak's light reaches a point.
 *
 * Game: 1 at the centre falling to 0 at the outer radius, in two ramps around the inner radius; by
 *   its flags the light's own vertex alpha is faded to match.
 * In: the light, x, y.
 * Out: 0 to 1.
 * Side effects: may write the light's vertex colours and flag 0x20000.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
f32 streak_light_falloff(StreakLightFalloffLight *light, f32 x, f32 y)
{
    f32 dx;
    f32 dy;
    double squared;
    f32 length;
    f32 distance;
    f32 inner;
    f32 outer;
    f32 ratio;
    s32 alpha_min;
    u32 color;

    dx = x - light->x;
    dy = y - light->y;
    squared = __fabs(dx * dx + dy * dy);
    length = sqrtf((f32)squared);
    distance = length;
    inner = light->inner_radius;
    outer = light->outer_radius;
    if (length < 0.025f) {
        distance = 0.0f;
    }
    if (distance >= outer) {
        return 0.0f;
    }
    if (distance <= inner) {
        ratio = distance / inner;
        if (light->flags & 0x100) {
            color = light->vertices[0].color & 0x00FFFFFF;
            if (light->flags & 0x200) {
                alpha_min = light->alpha_min;
                color |= (alpha_min
                          + (s32)((1.0f - ratio)
                                  * (f32)(light->alpha - alpha_min)))
                         << 24;
            } else {
                color |= ((s32)((f32)light->alpha * (1.0f - ratio))) << 24;
            }
            light->vertices[3].color = color;
            light->vertices[2].color = color;
            light->vertices[1].color = color;
            light->vertices[0].color = color;
            light->flags |= 0x20000u;
        }
    } else {
        ratio = 1.0f - (distance - inner) / (outer - inner);
        if (light->flags & 0x200) {
            light->vertices[0].color = light->vertices[1].color
                = light->vertices[2].color = light->vertices[3].color
                = (((s32)((f32)light->alpha_min * ratio)) << 24)
                  | (light->vertices[0].color & 0x00FFFFFF);
            light->flags |= 0x20000u;
        }
    }
    return ratio;
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x8011E250: rebuild the streak strip's depths and colour gradient --- */

/*
 * Whole-function asm in the decomp, written from its C reference in
 * the decompiled source and the arithmetic of the asm. The streak record is the
 * 0xD8-byte block lens_fx_task allocates, at its retail layout as its caller
 * streak_quad_update's override declares it: the quad array word (+0x88) holds a guest
 * address, read through HOST().
 * porting rules: "Assembly-owned replacement boundaries" (streak_strip_rebuild); "ABI and data
 * assumptions to preserve now"; Decision 0008.
 *
 * With n = count_2C quads (0x60 bytes, four {x, y, z, u, v, colour} vertices), quad
 * i gets z = (far_40 - depth) * (i * (-1 / (f32)(s16)(n - 1))) + depth (one fmadds;
 * a single quad gives 0 * -inf, a NaN, as in retail) and texture coordinates (0, 0)
 * (0, 1) (1, 0) (1, 1). The light falloff streak_light_falloff(streak, x, y) scales the alpha
 * when flag 0x20 is set (returning 0 when it is 0.0), else 1.0. The first count_24
 * quads blend start (+0x18) to middle (+0x1C) with t = blend_50 for a single quad or
 * i / (count_24 - 1); the next count_28 continue middle to end (+0x20) with
 * t = 1 - blend_50 or i / (count_28 - 1). Each channel is t * (b - a) + a (one
 * fmadds over the integer difference), the first byte also multiplied by the
 * falloff; colour = c0 << 24 | c1 << 16 | c2 << 8 | c3 goes to all four vertices,
 * after render_setup_empty_stub(&quad colour) (empty). Returns 1. Retail reads (s16)(n - 1)
 * through the GQR5 s16 fast cast (psq_l), exact, and stores each channel through the
 * GQR2 u8 fast cast (psq_st), which truncates toward zero and saturates to 0..255,
 * as below.
 */

static u32 u8sat(f32 value)
{
    if (!(value > 0.0f)) {
        return 0;
    }
    if (value >= 255.0f) {
        return 255;
    }
    return (u32)value;
}

/* Colours one quad between two RGBA byte groups at t, the first byte also scaled. */
static void streak_strip_rebuild_color(StreakStripRebuildQuad *quad, const u8 *from, const u8 *to, f32 t,
                              f32 intensity)
{
    f32 c0 = intensity * __builtin_fmaf(t, (f32)(to[0] - from[0]), (f32)from[0]);
    f32 c1 = __builtin_fmaf(t, (f32)(to[1] - from[1]), (f32)from[1]);
    f32 c2 = __builtin_fmaf(t, (f32)(to[2] - from[2]), (f32)from[2]);
    f32 c3 = __builtin_fmaf(t, (f32)(to[3] - from[3]), (f32)from[3]);
    u32 color;

    render_setup_empty_stub(&quad->v[0].color);
    color = (u8sat(c0) << 24) | (u8sat(c1) << 16) | (u8sat(c2) << 8) | u8sat(c3);
    quad->v[0].color = color;
    quad->v[1].color = color;
    quad->v[2].color = color;
    quad->v[3].color = color;
}

s32 streak_strip_rebuild(f32 depth, f32 x, f32 y, void *streak)
{
    StreakStripRebuildStreak *record = streak;
    StreakStripRebuildQuad *quad = (StreakStripRebuildQuad *)HOST(record->quads_88);
    f32 step = -1.0f / (f32)(s16)(record->count_2C - 1);
    f32 intensity;
    f32 t;
    s32 i;

    for (i = 0; i < record->count_2C; i++, quad++) {
        f32 z = __builtin_fmaf(record->far_40 - depth, (f32)i * step, depth);

        quad->v[0].z = z;
        quad->v[1].z = z;
        quad->v[2].z = z;
        quad->v[3].z = z;
        quad->v[0].u = 0.0f;
        quad->v[0].v = 0.0f;
        quad->v[1].u = 0.0f;
        quad->v[1].v = 1.0f;
        quad->v[2].u = 1.0f;
        quad->v[2].v = 0.0f;
        quad->v[3].u = 1.0f;
        quad->v[3].v = 1.0f;
    }

    quad = (StreakStripRebuildQuad *)HOST(record->quads_88);
    if ((record->flags_00 & 0x20) != 0) {
        intensity = streak_light_falloff(record, x, y);
        if (0.0f == intensity) {
            return 0;
        }
    } else {
        intensity = 1.0f;
    }

    for (i = 0; i < record->count_24; i++, quad++) {
        if (record->count_24 == 1) {
            t = record->blend_50;
        } else {
            t = (f32)i / (f32)(record->count_24 - 1);
        }
        streak_strip_rebuild_color(quad, record->colors_18[0], record->colors_18[1], t, intensity);
    }

    for (i = 0; i < record->count_28; i++, quad++) {
        if (record->count_28 == 1) {
            t = 1.0f - record->blend_50;
        } else {
            t = (f32)i / (f32)(record->count_28 - 1);
        }
        streak_strip_rebuild_color(quad, record->colors_18[1], record->colors_18[2], t, intensity);
    }

    return 1;
}

/* --- 0x8011E72C: screen-space streak quad update --- */

/*
 * queue_glare_wash (port): queues a light's glare over the whole picture (the record's shadow_8C,
 *   0..640 by 0..480). field_quads_sort_and_draw puts the quad back into the 3D view, which
 *   --widescreen widens, and the 2D stretch never sees it: 640 wide, it covered only the 4:3 middle.
 *   Its x is moved out about the centre by the width factor in a copy; the factor is 1 with
 *   --widescreen off (docs/widescreen.md).
 */
static void queue_glare_wash(const void *shadow) {
    StreakQuadQueueShort wash = *(const StreakQuadQueueShort *)shadow;
    const f32 k = skies_widescreen_factor();

    if (k != 1.0f) {
        wash.value_00 = 320.0f + (wash.value_00 - 320.0f) * k;
        wash.value_10 = 320.0f + (wash.value_10 - 320.0f) * k;
        wash.value_20 = 320.0f + (wash.value_20 - 320.0f) * k;
        wash.value_30 = 320.0f + (wash.value_30 - 320.0f) * k;
    }
    streak_quad_queue(&wash, 0);
}

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Departure from the decomp: the actor
 * (a 0x270-byte payload) keeps its retail layout: its script state (+0x1D8) and streak
 * record (+0x25C) slots are guest addresses. The view actor (actor_script_target) is one too:
 * its +0x1D8 is the script state, whose +0x04 is the task's guest address, and the
 * render kind read at +0x19 is that task's state byte (host header, task.h). The
 * streak record is the 0xD8-byte block lens_fx_task allocates; it keeps retail layout,
 * so its quad array (+0x88) is a guest address and its +0x80 word, which lens_fx_record_refresh's
 * override fills as a u32 texture value, is a u32 that travels to streak_quad_queue as its
 * `owner` argument.
 * The SDK's atan2 is declared with the double parameters the bridge defines
 * (decision 0013).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header and actor layout).
 *
 * See decompiled source: projects the view position, places
 * the streak's quads between the screen point and the (mirrored or pulled) target,
 * rotating them by flag 0x40, and unless the script state's +0x1A0 is set submits them
 * (streak_quad_queue) inside an optional render context.
 * Port (--widescreen): the wash over the whole picture covers the wide frame (queue_glare_wash),
 * and flag 0x10's test, which drops the effect once its light leaves the screen, takes the wide
 * frame's sides.
 */

static inline void streak_quad_update_rotate(StreakStripRebuildVertex *vertex, f32 cx, f32 cy, f32 x,
                                      f32 y, s32 angle)
{
    f32 s = angle_sine_16bit(angle);
    f32 c = angle_cosine_16bit(angle);
    f32 dx = x - cx;
    f32 dy = y - cy;

    vertex->x = cx + (dx * c - dy * s);
    vertex->y = cy + (dx * s + dy * c);
}

s32 streak_quad_update(FieldActor *inner)
{
    s32 i;
    StreakQuadUpdateData *data;
    StreakQuadUpdateVec2 *target;
    StreakQuadUpdateQuad *quads;
    StreakQuadUpdateQuad *quad;
    FieldActor *view;
    s32 j;
    s32 curve;
    u32 owner;
    f32 left;
    f32 top;
    f32 depth;
    f32 bottom;
    f32 x;
    f32 y;
    f32 scale;
    f32 cx;
    f32 cy;
    f32 size;
    f32 right;
    f32 t;
    StreakQuadUpdateVec2 screen;
    Vec3f position;
    Vec3f offset;
    Vec3f transformed;
    StreakQuadUpdateMatrix matrix;
    StreakQuadUpdateContext context;
    const f32 wide = 320.0f * skies_widescreen_factor(); /* skies: half the frame's width */

    data = HOST(inner->slots_25C);
    target = &data->target_04;
    quads = HOST(data->quads_88);
    scale = 0.5f * data->scale_3C;
    view = actor_script_target(inner);
    if (((StreakQuadUpdateRenderState *)HOST(((StreakQuadUpdateRender *)HOST(view->node_1D8))->state_04))->kind_19 != 2) {
        return 0;
    }
    if ((data->flags & 0x10000) == 0) {
        data->flags |= 0x10000u;
        return 0;
    }
    position.x = view->position.x + view->offset.x;
    position.y = view->position.y + view->offset.y;
    position.z = view->position.z + view->offset.z;
    render_matrix_copy_current_out(&matrix);
    render_matrix_transform_direction(&matrix, &position, &transformed);
    render_matrix_get_translation(&matrix, &offset);
    depth = transformed.z + offset.z - 1.0f;
    if (!(depth <= 0.0f)) {
        return 0;
    }
    render_matrix_project_to_screen(0, &position, &screen);
    x = screen.x;
    y = screen.y;
    if ((data->flags & 0x10) != 0 &&
        (x < 320.0f - wide || x > 320.0f + wide || y < 0.0f || y > 480.0f)) { /* skies: retail 0 and 640 */
        return 0;
    }
    render_setup_empty_stub(target);
    if ((data->flags & 2) != 0) {
        target->x = 640.0f - x;
        target->y = 480.0f - y;
    } else if ((data->flags & 4) != 0) {
        target->x = (f32)(((320 - (s32)x) >> 1) + 320);
        target->y = (f32)(((240 - (s32)y) >> 1) + 240);
    } else if ((data->flags & 8) != 0) {
        target->x = (f32)(((320 - (s32)x) >> 2) + 320);
        target->y = (f32)(((240 - (s32)y) >> 2) + 240);
    }
    if (streak_strip_rebuild(depth, x, y, data) == 0) {
        return 0;
    }
    if ((data->flags & 0x40) != 0) {
        data->angle_4C = (s32)(10430.381f * (f32)fn_802629B0(y - target->y, x - target->x));
        if ((data->flags & 0x80) != 0) {
            data->angle_4C = 0x10000 - data->angle_4C;
        }
    }

    for (i = 0; i < data->count_24 + data->count_28; i++) {
        quad = quads++;
        if (i < data->count_24) {
            if (data->count_24 == 1) {
                t = data->fraction_50;
            } else {
                t = (f32)i / (f32)(data->count_24 - 1);
            }
            curve = data->flags & 0x400;
            if (curve == 0 || (data->flags & 0x800) == 0) {
                size = scale * (t * ((f32)data->size_10 - (f32)data->size_0C) + (f32)data->size_0C);
            }
            if (curve != 0) {
                bspline_point_2d(data->curve_58, 4, 3, &data->curve_out_78, t);
                t = 0.01f * data->curve_out_78.y;
            }
            if ((data->flags & 0x800) != 0) {
                size = scale * (t * ((f32)data->size_10 - (f32)data->size_0C) + (f32)data->size_0C);
            }
            cx = (target->x - x) * (t * data->spread_30) + x;
            cy = (target->y - y) * (t * data->spread_30) + y;
        } else {
            j = i - data->count_24;
            if (data->count_28 == 1) {
                t = 1.0f - data->fraction_50;
            } else {
                t = (f32)j / (f32)(data->count_28 - 1);
            }
            curve = data->flags & 0x400;
            if (curve == 0 || (data->flags & 0x800) == 0) {
                size = scale * (t * ((f32)data->size_14 - (f32)data->size_10) + (f32)data->size_10);
            }
            if (curve != 0) {
                bspline_point_2d(data->curve_58, 4, 3, &data->curve_out_78, 1.0f - t);
                t = 1.0f - 0.01f * data->curve_out_78.y;
                if ((data->flags & 0x800) != 0) {
                    size = scale * (t * ((f32)data->size_14 - (f32)data->size_10) + (f32)data->size_10);
                }
                cx = (target->x - x) * (data->spread_34 + t) + x;
                cy = (target->y - y) * (data->spread_34 + t) + y;
            } else {
                cx = (target->x - x) * ((1.0f + data->spacing_38) * (f32)j + data->spread_34) + x;
                cy = (target->y - y) * ((1.0f + data->spacing_38) * (f32)j + data->spread_34) + y;
            }
        }
        left = cx - size;
        top = cy - size;
        bottom = cy + size;
        right = cx + size;
        if ((data->flags & 0x40) != 0) {
            render_setup_empty_stub(quad);
            streak_quad_update_rotate(&quad->vertices[0], cx, cy, left, top, data->angle_4C);
            streak_quad_update_rotate(&quad->vertices[1], cx, cy, left, bottom, data->angle_4C);
            render_setup_empty_stub(&quad->vertices[2]);
            streak_quad_update_rotate(&quad->vertices[2], cx, cy, right, top, data->angle_4C);
            streak_quad_update_rotate(&quad->vertices[3], cx, cy, right, bottom, data->angle_4C);
        } else {
            quad->vertices[0].x = quad->vertices[1].x = left;
            quad->vertices[2].x = quad->vertices[3].x = right;
            quad->vertices[0].y = quad->vertices[2].y = top;
            quad->vertices[1].y = quad->vertices[3].y = bottom;
        }
    }

    if (((StreakQuadUpdateSub *)HOST(inner->node_1D8))->value_1A0 == 0) {
        if ((data->flags & 0x20100) == 0x20100) {
            queue_glare_wash(data->shadow_8C); /* skies: --widescreen */
        }
        if ((data->flags & 1) != 0) {
            draw_context_init_default(&context);
            context.mode = data->mode_54;
            context.operation = data->operation_56;
            draw_context_push(&context);
        }
        owner = data->owner_80;
        quad = HOST(data->quads_88);
        for (j = 0; j < data->count_2C; j++) {
            streak_quad_queue(quad++, (void *)(__UINTPTR_TYPE__)owner);
        }
        if ((data->flags & 1) != 0) {
            draw_context_pop(0);
        }
    }
    data->flags &= ~0x20000u;
    return 1;
}
#pragma STDC FP_CONTRACT OFF
