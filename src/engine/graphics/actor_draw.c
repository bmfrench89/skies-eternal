/*
 * actor_draw: drawing actors and route objects (the animated models of a map).
 *
 * A route object carries its position, two rotations and a rotation mode (+0x16E:
 * which axes come from which rotation, matrix_rotate_by_object_mode and matrix_rotate_by_mode_masked), a scale, a model
 * handle and up to two motions. route_object_push_draw_context pushes its draw context; route_object_draw_animated,
 * route_object_draw_blended and route_object_draw_animated_model draw it with its motions (model_draw_with_motions one or two,
 * model_draw_blended_motions blended), route_object_draw_three_ways draws it plainly or as a deferred model, and
 * route_object_draw_scroll_slot_motion and route_object_draw_scroll_slot draw it through a texture-scroll slot
 * (texture_slot.c). actor_step_motion_and_texture steps the motion frame and the frame-table texture
 * animation (route_object_restart_frame_animation, route_object_set_animation_direction restart it). actor_draw_node_tree and ninja_tree_draw_staged draw
 * a node tree through the renderer stages. The last functions set the rotations or
 * flags of one level of a node hierarchy.
 *
 * Each function still has its own record of the object, named for it, where the
 * functions named the fields differently.
 */

#include "guest.h"
#include "main_mode.h"
#include "field_actor.h"
#include "scene_hooks.h"
#include "rock_hooks.h"

typedef signed int s32;

typedef unsigned short u16;
typedef unsigned int u32;
typedef float f32;
typedef signed short s16;
typedef unsigned char u8;

typedef union RouteObjectPushDrawContextWordFloat {
    f32 f;
    u32 u;
} RouteObjectPushDrawContextWordFloat;

typedef struct RouteObjectPushDrawContextPayload {
    RouteObjectPushDrawContextWordFloat value_1C;
    u32 word_20;
    u32 word_24;
    u32 word_28;
} RouteObjectPushDrawContextPayload;

typedef struct RouteObjectPushDrawContextArg {
    u32 pad_00;
    s32 mode_04;
    s32 flag_08;
    u32 pad_0C;
    u32 pad_10;
    u32 mask_14;
    u32 flags_18;
    RouteObjectPushDrawContextPayload payload;
    u32 word_2C;
    u32 word_30;
    u32 word_34;
    char pad_38[0x13E];
    u16 field_176;
} RouteObjectPushDrawContextArg;

typedef struct RouteObjectPushDrawContextContext {
    u32 flags_00;
    u32 mask_04;
    u32 flags_08;
    RouteObjectPushDrawContextPayload payload;
    u32 word_1C;
    u32 word_20;
    u32 word_24;
} RouteObjectPushDrawContextContext;

typedef struct Animation {
    u32 tag;
    u32 count;
} Animation;

typedef struct Context {
    GuestPtr tag;
    u32 value;
} Context;

typedef struct BlendValues {
    GuestPtr previous;
    GuestPtr current;
    f32 previous_frame;
    f32 current_frame;
} BlendValues;

typedef struct RouteObjectDrawBlendedRouteRenderState {
    char pad_000[0x1C];
    f32 field_01C;
    char pad_020[0x18];
    f32 position_038[3];
    s32 rotation_044[3];
    f32 scale_050[3];
    char pad_05C[0x58];
    f32 position_0B4[3];
    s32 rotation_0C0[3];
    char pad_0CC[0x18];
    GuestPtr model_0E4;
    GuestPtr field_0E8;
    GuestPtr secondary_0EC;
    GuestPtr previous_0F0;
    GuestPtr previous_secondary_0F4;
    char pad_0F8[8];
    GuestPtr context_100;
    char pad_104[0x68];
    s16 field_16C;
    s16 field_16E;
    char pad_170[6];
    u16 field_176;
    char pad_178[0x0C];
    s32 field_184;
    char pad_188[4];
    f32 frame_18C;
    f32 step_190;
    char pad_194[4];
    s32 field_198;
    s32 done_19C;
    f32 previous_frame_1A0;
    f32 blend_1A4;
    f32 blend_step_1A8;
} RouteObjectDrawBlendedRouteRenderState;

typedef struct RouteObjectDrawAnimatedModelMapState {
    s32 map_00;
    u32 field_04;
    char area_letter_08;
    u8 pad_09[0xB];
} RouteObjectDrawAnimatedModelMapState;

typedef struct RouteObjectDrawAnimatedModelObject {
    char pad_000[0x17A];
    u16 object_id_17A;
} RouteObjectDrawAnimatedModelObject;

typedef struct Resource {
    u32 words[3];
} Resource;

typedef struct RouteObjectDrawAnimatedContext {
    GuestPtr resources;
    u32 value;
} RouteObjectDrawAnimatedContext;

typedef struct RouteObjectDrawAnimatedLeaf {
    s32 count;
    char pad_04[0x10];
    u32 flags_14;
} RouteObjectDrawAnimatedLeaf;

typedef struct RouteObjectDrawAnimatedLink {
    char pad_00[0x10];
    GuestPtr leaf_10;
} RouteObjectDrawAnimatedLink;

typedef struct RouteObjectDrawAnimatedState {
    char pad_000[0x1C];
    f32 field_01C;
    char pad_020[0x18];
    f32 position_038[3];
    s32 rotation_044[3];
    f32 scale_050[3];
    char pad_05C[0x58];
    f32 position_0B4[3];
    s32 rotation_0C0[3];
    char pad_0CC[0x18];
    u32 handle_0E4;
    GuestPtr animation_0E8;
    GuestPtr secondary_0EC;
    char pad_0F0[0x10];
    GuestPtr resource_100;
    char pad_104[0x68];
    s16 field_16C;
    s16 field_16E;
    char pad_170[6];
    u16 field_176;
    char pad_178[0x0C];
    s32 field_184;
    char pad_188[4];
    f32 frame_18C;
    f32 step_190;
    char pad_194[4];
    s32 done_198;
    char pad_19C[0x2C];
    GuestPtr link_1C8;
} RouteObjectDrawAnimatedState;

typedef struct RouteObjectDrawWithTexturesResource {
    GuestPtr field_00;
    unsigned int field_04;
} RouteObjectDrawWithTexturesResource;

typedef struct RouteObjectRestartFrameAnimationRouteAnimState {
    s16 value_00;
    s16 count_02;
    int* table_04;
    int wrapped_08;
    s16 index_0C;
    s16 timer_0E;
    s16 period_10;
} RouteObjectRestartFrameAnimationRouteAnimState;

typedef struct RouteObjectSetAnimationDirectionRouteAnimState {
    u16 value_00;
    s16 count_02;
    int* table_04;
    int wrapped_08;
    s16 index_0C;
    s16 timer_0E;
    s16 period_10;
    s16 step_12;
} RouteObjectSetAnimationDirectionRouteAnimState;

typedef struct ActorStepMotionAndTextureRouteFloatState ActorStepMotionAndTextureRouteFloatState;

typedef struct ActorStepMotionAndTextureRouteObject ActorStepMotionAndTextureRouteObject;

typedef struct RouteObjectDrawScrollSlotMotionRouteAnimState {
    s16 value_00;
    s16 count_02;
    int *table_04;
} RouteObjectDrawScrollSlotMotionRouteAnimState;

typedef struct RouteObjectDrawScrollSlotMotionRouteRenderState {
    char pad_000[0x1C];
    f32 field_01C;
    char pad_020[0x18];
    f32 position_038[3];
    s32 rotation_044[3];
    f32 scale_050[3];
    char pad_05C[0x58];
    f32 position_0B4[3];
    s32 rotation_0C0[3];
    char pad_0CC[0x1C];
    unsigned int field_0E8 /* guest address: void * */;
    char pad_0EC[0x80];
    s16 field_16C;
    s16 field_16E;
    char pad_170[6];
    u16 field_176;
    char pad_178[0x0C];
    s32 field_184;
    char pad_188[4];
    f32 frame_18C;
    f32 step_190;
    char pad_194[4];
    s32 field_198;
    char pad_19C[0x10];
    unsigned int field_1AC /* guest address: void * */;
    unsigned int anim_1B0 /* guest address: RouteObjectDrawScrollSlotMotionRouteAnimState * */;
} RouteObjectDrawScrollSlotMotionRouteRenderState;

typedef struct RouteObjectDrawScrollSlotAnim {
    s16 value_00;
    s16 count_02;
    int *table_04;
    s32 wrapped_08;
    s16 index_0C;
    s16 timer_0E;
    s16 period_10;
    s16 step_12;
} RouteObjectDrawScrollSlotAnim;

typedef struct RouteObjectDrawScrollSlotState {
    char pad_000[0x1C];
    f32 field_01C;
    char pad_020[0x18];
    f32 position_038[3];
    s32 rotation_044[3];
    f32 scale_050[3];
    char pad_05C[0x58];
    f32 position_0B4[3];
    s32 rotation_0C0[3];
    char pad_0CC[0xA0];
    s16 field_16C;
    s16 field_16E;
    char pad_170[6];
    u16 field_176;
    char pad_178[0x0C];
    s32 field_184;
    char pad_188[0x24];
    unsigned int resource_1AC /* guest address: void * */;
    unsigned int anim_1B0 /* guest address: RouteObjectDrawScrollSlotAnim * */;
} RouteObjectDrawScrollSlotState;

typedef struct RouteObjectDrawThreeWaysContext {
    u32 words[10];
} RouteObjectDrawThreeWaysContext;

typedef struct RouteObjectDrawThreeWaysLink {
    char pad_00[0x10];
    unsigned int leaf_10 /* guest address: RouteObjectDrawAnimatedLeaf * */;
} RouteObjectDrawThreeWaysLink;

typedef struct RouteObjectDrawThreeWaysState {
    char pad_000[0x1C];
    f32 field_01C;
    char pad_020[0x18];
    f32 position_038[3];
    s32 rotation_044[3];
    f32 scale_050[3];
    char pad_05C[0x58];
    f32 position_0B4[3];
    s32 rotation_0C0[3];
    char pad_0CC[0x18];
    u32 handle_0E4;
    char pad_0E8[0x18];
    unsigned int resource_100 /* guest address: void * */;
    char pad_104[0x68];
    s16 field_16C;
    s16 field_16E;
    char pad_170[6];
    u16 field_176;
    char pad_178[0x0C];
    s32 field_184;
    char pad_188[0x40];
    unsigned int link_1C8 /* guest address: RouteObjectDrawThreeWaysLink * */;
} RouteObjectDrawThreeWaysState;

typedef struct ActorDrawNodeTreeState {
    char pad_000[0x1C];
    f32 field_01C;
    char pad_020[0x18];
    f32 position_038[3];
    s32 rotation_044[3];
    f32 scale_050[3];
    char pad_05C[0x88];
    GuestPtr handle_0E4;
    char pad_0E8[0x18];
    GuestPtr resource_100;
    char pad_104[0x72];
    u16 field_176;
    char pad_178[0x0C];
    s32 field_184;
} ActorDrawNodeTreeState;

typedef struct NinjaTreeDrawStagedNode {
    char pad_00[4];
    GuestPtr handle_04;
    f32 position_08[3];
    s32 rotation_14[3];
    f32 scale_20[3];
    GuestPtr child_2C;
    GuestPtr child_30;
} NinjaTreeDrawStagedNode;

typedef struct MatrixRotateByObjectModeRotation {
    s32 x;
    s32 y;
    s32 z;
} MatrixRotateByObjectModeRotation;

typedef struct MatrixRotateByObjectModeSelector {
    s16 value;
} MatrixRotateByObjectModeSelector;

typedef struct ModelDrawBlendedMotionsValues {
    GuestPtr field_00;
    GuestPtr field_04;
    f32 field_08;
    f32 field_0C;
} ModelDrawBlendedMotionsValues;

typedef struct ModelDrawBlendedMotionsPair {
    GuestPtr field_00;
    GuestPtr field_04;
} ModelDrawBlendedMotionsPair;

typedef struct ActorSwitchMotionItem {
    u32 pad_0;
    u32 count_4;
} ActorSwitchMotionItem;

typedef struct ActorSwitchMotionList {
    u32 count_0;
    GuestPtr items_4[];
} ActorSwitchMotionList;

typedef struct ActorSwitchMotionListOwner {
    unsigned char pad_0[0x1C];
    GuestPtr list_1C;
} ActorSwitchMotionListOwner;

_Static_assert(sizeof(Context) == 8, "texture lists are 8 bytes");
_Static_assert(sizeof(BlendValues) == 0x10, "model_draw_blended_motions reads 16-byte blend records");
_Static_assert(__builtin_offsetof(RouteObjectDrawBlendedRouteRenderState, model_0E4) == 0x0E4, "actor model slot is retail +0xE4");
_Static_assert(__builtin_offsetof(RouteObjectDrawBlendedRouteRenderState, field_0E8) == 0x0E8, "actor motion slot is retail +0xE8");
_Static_assert(__builtin_offsetof(RouteObjectDrawBlendedRouteRenderState, secondary_0EC) == 0x0EC, "actor secondary slot is retail +0xEC");
_Static_assert(__builtin_offsetof(RouteObjectDrawBlendedRouteRenderState, previous_0F0) == 0x0F0, "actor previous motion slot is retail +0xF0");
_Static_assert(__builtin_offsetof(RouteObjectDrawBlendedRouteRenderState, previous_secondary_0F4) == 0x0F4, "actor previous secondary slot is retail +0xF4");
_Static_assert(__builtin_offsetof(RouteObjectDrawBlendedRouteRenderState, context_100) == 0x100, "actor texture list slot is retail +0x100");
_Static_assert(__builtin_offsetof(RouteObjectDrawBlendedRouteRenderState, blend_step_1A8) == 0x1A8, "actor +0x1A8 keeps its retail offset");
_Static_assert(sizeof(RouteObjectDrawBlendedRouteRenderState) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(sizeof(Resource) == 0xC, "texture name records are 12 bytes");
_Static_assert(sizeof(RouteObjectDrawAnimatedContext) == 8, "texture lists are 8 bytes");
_Static_assert(__builtin_offsetof(RouteObjectDrawAnimatedState, handle_0E4) == 0x0E4, "actor model handle is retail +0xE4");
_Static_assert(__builtin_offsetof(RouteObjectDrawAnimatedState, animation_0E8) == 0x0E8, "actor animation slot is retail +0xE8");
_Static_assert(__builtin_offsetof(RouteObjectDrawAnimatedState, secondary_0EC) == 0x0EC, "actor secondary slot is retail +0xEC");
_Static_assert(__builtin_offsetof(RouteObjectDrawAnimatedState, resource_100) == 0x100, "actor texture list slot is retail +0x100");
_Static_assert(__builtin_offsetof(RouteObjectDrawAnimatedState, done_198) == 0x198, "actor +0x198 keeps its retail offset");
_Static_assert(__builtin_offsetof(RouteObjectDrawAnimatedState, link_1C8) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(sizeof(RouteObjectDrawAnimatedState) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(sizeof(RouteObjectDrawWithTexturesResource) == 8, "texture lists are 8 bytes");
_Static_assert(__builtin_offsetof(ActorDrawNodeTreeState, handle_0E4) == 0x0E4, "actor model slot is retail +0xE4");
_Static_assert(__builtin_offsetof(ActorDrawNodeTreeState, resource_100) == 0x100, "actor texture list slot is retail +0x100");
_Static_assert(__builtin_offsetof(ActorDrawNodeTreeState, field_176) == 0x176, "actor +0x176 keeps its retail offset");
_Static_assert(__builtin_offsetof(ActorDrawNodeTreeState, field_184) == 0x184, "actor +0x184 keeps its retail offset");
_Static_assert(sizeof(ActorDrawNodeTreeState) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(sizeof(ActorSwitchMotionList) == 4, "the +0x1C list's items follow its count");
_Static_assert(__builtin_offsetof(ActorSwitchMotionListOwner, list_1C) == 0x1C, "record +0x1C keeps its retail offset");

extern f32 lbl_8030E814[3];
extern f32 deferred_model_script_vector[4];
extern RouteObjectDrawAnimatedModelMapState party_route;
extern s32 object_draw_cull_off;
extern s32 actor_draw_state_applied;
extern s32 actor_draw_state;
extern s32 route_fog_draw_unlit;
extern s32 actor_draw_state_latched;
extern s32 main_mode;
extern void *vertex_stream_buffer;
extern s32 model_draw_current_handle;
extern int motion_angle_no_wrap;

extern u32 route_chain_list_word(FieldActor* state, u32 selector);
extern void frame_callbacks_run_2_and_5(void *context);
extern void frame_callbacks_run_0_and_3(void *context);
extern void *model_chunk_skip_known_header(void *value);
extern s32 model_chunk_skip_ninja_header(u32 *handle);
extern void draw_context_copy_current(RouteObjectPushDrawContextContext* context);
extern void draw_context_pop(s32 destination);
extern void draw_context_push(RouteObjectPushDrawContextContext* context);
extern void flags_hook_return_one(void (*callback)(void), s32 arg1);
extern void render_command_run_04000000(void *object_tree, void *motion_link, f32 scalar, void *pair, u32 adjusted);
extern void render_command_run_02000000(void *object_tree, void *motion_link, f32 scalar, void *link_shape_motion, u32 render_flags);
extern void render_command_run_01000000(void *object_tree, void *motion_link, f32 scalar, void *link_shape_motion, u32 render_flags);
extern void render_command_run_00400000(void *object_tree, void *motion_link, f32 scalar, u32 kind);
extern void render_command_run_00200000(void *object_tree, void *motion_link, f32 scalar, u32 render_flags);
extern void render_command_run_00100000(void *object_tree, void *motion_link, f32 scalar, u32 render_flags);
extern void render_command_run_00040000(void *handle, void *value0, void *value1, f32 amount, u32 kind);
extern void render_command_run_00020000(void *object_tree, void *motion, void *shape_motion, f32 scalar, u32 render_flags);
extern void render_command_run_00010000(void *handle, void *value0, void *value1, f32 amount, u32 kind);
extern void render_command_run_00004000(void *handle, void *value, f32 amount, u32 kind);
extern void render_command_run_00002000(void *handle, void *value, f32 amount, u32 kind);
extern void render_command_run_00001000(void *handle, void *value, f32 amount, u32 kind);
extern void render_command_run_00000008(void *handle, u32 selector);
extern void render_command_run_00000004(void *handle, u32 selector);
extern void render_command_run_00000002(void *handle, u32 selector);
extern void render_command_run_00000001(void *handle, u32 selector);
extern void deferred_record_model(u32 handle, f32 *vector);
extern void texture_slot_draw_model_with_motion(int field_176, void *field_1AC, f32 frame, s16 value, void *field_0E8);
extern void texture_slot_draw_model(int field_176, void *field_1AC, int value);
extern void model_draw_with_staged_command(u32 kind, u32 model);
extern void camera_rotate_matrix_with_angles(void *matrix, s32 x, s32 y, s32 z);
extern void camera_face_matrix_z(void *matrix, s32 x, s32 y, s32 z);
extern void camera_face_matrix_y(void *matrix, s32 x, s32 y, s32 z);
extern void camera_face_matrix_x(void *matrix, s32 x, s32 y, s32 z);
extern void camera_face_matrix_all(void *matrix, s32 x, s32 y, s32 z);
extern void light_bank1_to_view_space(void);
extern void light_bank2_to_view_space(void);
extern void render_matrix_rotate_zyx(void *matrix, s32 x, s32 y, s32 z);
extern void render_matrix_rotate_yxz(void *matrix, s32 x, s32 y, s32 z);
extern void render_matrix_scale(s32 matrix, f32 x, f32 y, f32 z);
extern void render_matrix_translate(s32 matrix, f32 x, f32 y, f32 z);
extern void render_matrix_pop(void);
extern void render_matrix_push(void);
extern void motion_set_unwrapped_blend(int value);
extern void vertex_stream_set_work_area(void *buffer, s32 size);
extern void render_set_depth_test(s32 enabled, s32 mode, s32 update);
extern void render_texture_select_list(Context *context);

void route_object_push_draw_context(RouteObjectPushDrawContextArg* object);
void route_object_draw_blended(RouteObjectDrawBlendedRouteRenderState *state);
void route_object_draw_animated_model(RouteObjectDrawAnimatedModelObject* object, int frame_index, void* motion);
void route_object_draw_animated(RouteObjectDrawAnimatedState *state, s32 index, void *value, u32 end_adjust);
void route_object_draw_with_textures(FieldActor* route);
void route_update_detailed_draw_and_animate(void* route);
void route_update_detailed_draw_and_advance(void* route);
void route_update_simple_draw_and_animate(void* route);
void route_object_restart_frame_animation(FieldActor* route, int index_wide);
void route_object_set_animation_direction(FieldActor* route, int step_wide);
void actor_step_motion_and_texture(void* route, int update_anim, int update_float);
void route_object_draw_scroll_slot_motion(RouteObjectDrawScrollSlotMotionRouteRenderState *state);
void route_object_draw_scroll_slot(RouteObjectDrawScrollSlotState *state);
void route_object_draw_plain_wrapped(FieldActor* route);
void route_object_draw_deferred_state(void *route);
void route_object_draw_deferred_fog(void *route);
void route_object_draw_three_ways(s32 mode, RouteObjectDrawThreeWaysState *state);
void actor_draw_node_tree(ActorDrawNodeTreeState *state);
void ninja_tree_draw_staged(s32 x, s32 y, s32 z, s32 selector, NinjaTreeDrawStagedNode *node);
void matrix_rotate_by_object_mode(void *matrix, void *state);
void matrix_rotate_by_mode_masked(void *matrix, int selector_wide, s32 x, s32 y, s32 z);
void model_draw_blended_motions(u32 kind, u32 handle, f32 value, ModelDrawBlendedMotionsValues *values, ModelDrawBlendedMotionsPair *pair);
void model_draw_with_motions(int kind, u32 handle, f32 amount, void *value0, void *value1);
void actor_switch_motion(s32 index, FieldActor *state, f32 value);
void actor_note_selected_change(u32 selector, FieldActor* state);
void deferred_publish_four_floats(f32 *vector);
void actor_draw_empty_callback(void);
void actor_draw_set_state_word(int state_word);
void actor_draw_init_float_records(void);
s32 route_transition_is_active(void);
void hierarchy_level_set_rotation_y(u8* hierarchy, s32 level, s32 angle);
void hierarchy_level_set_rotation_x(u8* hierarchy, s32 level, s32 angle);
void hierarchy_level_mask_flags(u8* hierarchy, s32 level, u32 and_mask, u32 or_mask);

/* --- 0x801E4FD4: push a route object's draw context --- */

void route_object_push_draw_context(RouteObjectPushDrawContextArg* object) {
    RouteObjectPushDrawContextContext context;

    draw_context_copy_current(&context);

    if (object_draw_cull_off == 1) {
        context.flags_00 &= ~0x100;
    }

    context.flags_00 = (context.flags_00 & ~4) | 0x800;

    if (0.0f == object->payload.value_1C.f) {
        context.flags_08 &= ~0x800;
    } else {
        context.flags_08 |= 0x800;
    }

    if (object->mode_04 == 1) {
        if ((object->field_176 & 0x7F) < 5) {
            if (actor_draw_state_latched != -1) {
                context.flags_00 |= 0x400;
            } else {
                context.flags_00 &= ~0x400;
            }
        } else {
            context.flags_00 |= 0x400;
        }
    } else {
        context.flags_00 &= ~0x400;
    }

    context.payload = object->payload;
    context.mask_04 &= object->mask_14;
    context.flags_08 &= ~0x6000;
    context.flags_08 |= object->flags_18;

    if (object->flag_08 == 1) {
        context.flags_00 |= 0x40;
    } else {
        context.flags_00 &= ~0x40;
    }

    context.word_1C = object->word_30;
    context.word_20 = object->word_34;
    context.word_24 = object->word_2C;

    draw_context_push(&context);
}

/* --- 0x801E5148: draw a route object blending two motions --- */

/*
 * Departure from the decomp: the object (a 0x270-byte actor payload) keeps its retail layout, so its model
 * (+0xE4), motion (+0xE8, +0xEC) and previous motion (+0xF0, +0xF4) slots and its
 * texture list (+0x100) hold guest addresses (guest.h). The texture list keeps its
 * retail layout {entries, count} (as texture_cache_register_list and the texture cache read it); its
 * count goes to route_object_draw_animated_model in the pointer-typed parameter, as on the console. The
 * blend records handed to model_draw_blended_motions are retail-shaped, as model_draw_blended_motions declares
 * them (motion words, then frames), so they carry the motions' guest addresses. The
 * model goes to model_chunk_skip_known_header as a host pointer, and to model_draw_with_staged_command and model_draw_blended_motions,
 * which define it as a 32-bit handle, as its guest address.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * Without a model does nothing; without a previous motion draws plainly
 * (route_object_draw_animated_model). While hidden only advances the blend. Otherwise selects the texture
 * list, builds the matrix from position, rotation (by the +0x16E mode) and scale,
 * and draws the clamped previous and current frames blended by +0x1A4
 * (model_draw_blended_motions), advancing the blend and setting done at its end; without a motion
 * draws the model plainly (model_draw_with_staged_command).
 */

void route_object_draw_blended(RouteObjectDrawBlendedRouteRenderState *state)
{
    if (state->model_0E4 == 0) {
        return;
    }
    if (state->previous_0F0 == 0) {
        void *value;
        if (state->context_100 != 0) {
            value = (void *)(__UINTPTR_TYPE__)((Context *)HOST(state->context_100))->value;
        } else {
            value = 0;
        }
        route_object_draw_animated_model(state, 0, value);
        return;
    }
    if (state->field_184 != 0 || -1.0f >= state->field_01C) {
        if (state->field_0E8 != 0) {
            f32 blend = state->blend_1A4 + state->blend_step_1A8;

            state->blend_1A4 = blend;
            if (blend > 1.0f - state->blend_step_1A8) {
                state->done_19C = 1;
                state->blend_1A4 = 0.0f;
            }
        } else {
            state->done_19C = 1;
        }
        return;
    }
    if (state->context_100 != 0) {
        render_texture_select_list((Context *)HOST(state->context_100));
    }
    render_matrix_push();
    light_bank1_to_view_space();
    light_bank2_to_view_space();
    route_object_push_draw_context(state);

    if (state->field_16C == 0) {
        s32 x;
        s32 y;
        s32 z;

        render_matrix_translate(0, state->position_038[0], state->position_038[1],
                    state->position_038[2]);
        z = state->rotation_044[2];
        y = state->rotation_044[1];
        x = state->rotation_044[0];
        switch (state->field_16E) {
        case 0:
            render_matrix_rotate_yxz(0, x, y, z);
            break;
        case 1:
            x = 0;
            y = 0;
            z = 0;
            camera_face_matrix_all(0, x, y, z);
            break;
        case 2:
            x = 0;
            camera_face_matrix_x(0, x, y, z);
            break;
        case 3:
            y = 0;
            camera_face_matrix_y(0, x, y, z);
            break;
        case 4:
            z = 0;
            camera_face_matrix_z(0, x, y, z);
            break;
        case 5:
            x = 0;
            y = 0;
            camera_rotate_matrix_with_angles(0, x, y, z);
            break;
        }
    } else {
        render_matrix_translate(0, state->position_038[0], state->position_038[1],
                    state->position_038[2]);
        render_matrix_rotate_yxz(0, state->rotation_044[0], state->rotation_044[1],
                    state->rotation_044[2]);
        render_matrix_translate(0, state->position_0B4[0], state->position_0B4[1],
                    state->position_0B4[2]);
        switch (state->field_16E) {
        case 0:
            render_matrix_rotate_yxz(0, state->rotation_0C0[0], state->rotation_0C0[1],
                        state->rotation_0C0[2]);
            break;
        case 1:
            camera_face_matrix_all(0, -state->rotation_044[0], -state->rotation_044[1],
                        -state->rotation_044[2]);
            break;
        case 2:
            camera_face_matrix_x(0, -state->rotation_044[0], state->rotation_0C0[1],
                        state->rotation_0C0[2]);
            break;
        case 3:
            camera_face_matrix_y(0, state->rotation_0C0[0], -state->rotation_044[1],
                        state->rotation_0C0[2]);
            break;
        case 4:
            camera_face_matrix_z(0, state->rotation_0C0[0], state->rotation_0C0[1],
                        -state->rotation_044[2]);
            break;
        case 5:
            camera_rotate_matrix_with_angles(0, -state->rotation_044[0], -state->rotation_044[1],
                        state->rotation_0C0[2]);
            break;
        }
    }

    render_matrix_scale(0, state->scale_050[0], state->scale_050[1],
                state->scale_050[2]);

    if (state->field_0E8 != 0) {
        BlendValues values;
        f32 blend;

        model_chunk_skip_known_header(HOST(state->model_0E4));
        values.previous = state->previous_0F0;
        values.current = state->field_0E8;
        values.previous_frame = state->previous_frame_1A0;
        values.current_frame = state->frame_18C;
        if (values.previous_frame >= (f32)((Animation *)HOST(values.previous))->count) {
            values.previous_frame = (f32)(((Animation *)HOST(values.previous))->count - 1);
        } else if (values.previous_frame < 0.0f) {
            values.previous_frame = 0.0f;
        }
        if (values.current_frame >= (f32)((Animation *)HOST(state->field_0E8))->count) {
            values.current_frame = (f32)(((Animation *)HOST(state->field_0E8))->count - 1);
        } else if (values.current_frame < 0.0f) {
            values.current_frame = 0.0f;
        }
        if (state->blend_1A4 >= 1.0f) {
            state->blend_1A4 = 0.9999f;
        } else if (state->blend_1A4 < 0.0f) {
            state->blend_1A4 = 0.0f;
        }
        if (state->secondary_0EC != 0) {
            BlendValues secondary;
            secondary.previous = state->previous_secondary_0F4;
            secondary.current = state->secondary_0EC;
            secondary.previous_frame = values.previous_frame;
            secondary.current_frame = values.current_frame;
            model_draw_blended_motions(state->field_176, state->model_0E4, state->blend_1A4, &values, &secondary);
        } else {
            model_draw_blended_motions(state->field_176, state->model_0E4, state->blend_1A4, &values, 0);
        }
        blend = state->blend_1A4 + state->blend_step_1A8;
        state->blend_1A4 = blend;
        if (blend >= 1.0f) {
            state->done_19C = 1;
            state->blend_1A4 = 0.0f;
        }
    } else {
        model_draw_with_staged_command(state->field_176, state->model_0E4);
        state->done_19C = 1;
    }
    draw_context_pop(0);
    render_matrix_pop();
}

/* --- 0x801E5608: draw an animated model object, with exceptions for a few objects on a few maps --- */

/* Draws an animated model object through route_object_draw_animated. A few specific
   objects on specific maps (party_route holds the current map number and
   area letter) are drawn with motion_angle_no_wrap cleared via motion_set_unwrapped_blend(0), some
   of them with route_object_draw_animated's final flag set; the saved value is restored
   afterwards. */
void route_object_draw_animated_model(RouteObjectDrawAnimatedModelObject* object, int frame_index, void* motion) {
    int special;
    int flag;
    int saved;

    flag = 0;
    special = 0;

    if (party_route.map_00 == 0xD && party_route.area_letter_08 == 'a') {
        if (object->object_id_17A == 0x3F0) {
            special = 1;
        } else if (object->object_id_17A == 0x3F2) {
            special = 1;
        } else if (object->object_id_17A == 0x3F5) {
            special = 1;
        }
    }

    if (party_route.map_00 == 0xD &&
        party_route.area_letter_08 == 'd' &&
        object->object_id_17A == 0x3EE) {
        special = 1;
    }

    if (party_route.map_00 == 0x1C &&
        party_route.area_letter_08 == 'a') {
        if (object->object_id_17A == 0x1450) {
            special = 1;
        } else if (object->object_id_17A == 0x1455) {
            special = 1;
        } else if (object->object_id_17A == 0x1456) {
            special = 1;
        }
    }

    if (party_route.map_00 == 0x11 &&
        party_route.area_letter_08 == 'f' &&
        object->object_id_17A == 0x0BC6) {
        special = 1;
        flag = 1;
    }

    if (party_route.map_00 == 0x11 &&
        party_route.area_letter_08 == 'f' &&
        object->object_id_17A == 0x0BC6) {
        special = 1;
        flag = 1;
    }

    if (party_route.map_00 == 0x11 &&
        party_route.area_letter_08 == 'i' &&
        object->object_id_17A == 0x7594) {
        special = 1;
        flag = 1;
    }

    if (party_route.map_00 == 0xFA && party_route.area_letter_08 == 'a' &&
        (object->object_id_17A == 0x7D00 ||
         (u16)(object->object_id_17A - 0x7D01) <= 2 ||
         object->object_id_17A == 0x7D04)) {
        special = 1;
        flag = 1;
    }

    if (party_route.map_00 == 0x0A &&
        party_route.area_letter_08 == 'a' &&
        object->object_id_17A == 0x0DAF) {
        special = 1;
        flag = 1;
    }

    saved = motion_angle_no_wrap;

    if (special != 0) {
        motion_set_unwrapped_blend(0);
    }

    route_object_draw_animated(object, frame_index, motion, flag);
    motion_set_unwrapped_blend(saved);
}

/* --- 0x801E583C: draw an animated route object --- */

#define ANIMATION(state) ((Animation *)HOST((state)->animation_0E8))

/*
 * Departure from the decomp: the
 * object (a 0x270-byte actor payload) keeps its retail layout, so its animation
 * (+0xE8), secondary motion (+0xEC), texture list (+0x100) and field record (+0x1C8)
 * slots hold guest addresses (guest.h), read through HOST(); so does the record's
 * parameter list (+0x10, model_data.h). The texture list keeps its retail layout
 * {entries, count} (as texture_cache_register_list and the texture cache read it), so the
 * one-entry-offset list this unit builds on its stack for render_texture_select_list is
 * retail-shaped too: the entries' guest address and the count, which arrives in the
 * pointer-typed `value` parameter.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * Without a model handle does nothing. While hidden (+0x1C above the threshold and
 * +0x184 clear) only advances the frame. Otherwise selects the texture list from
 * entry `index`, builds the object's matrix from its position, rotation (by the
 * +0x16E mode) and scale, and draws it with its animation (model_draw_with_motions, then advances
 * and wraps the frame, setting done at the end) or without (model_draw_with_staged_command), with the
 * record's flag 1 (parameter word 5) bracketing the draw by render_set_depth_test.
 */


void route_object_draw_animated(RouteObjectDrawAnimatedState *state, s32 index, void *value, u32 end_adjust)
{
    RouteObjectDrawAnimatedLink *link;
    RouteObjectDrawAnimatedLeaf *leaf;
    /* render_texture_select_list keeps a pointer to it until the draw below; retail's frame holds it
       for the whole call, so it lives at function scope here. */
    RouteObjectDrawAnimatedContext context;

    if (state->handle_0E4 == 0) {
        return;
    }
    if (state->field_184 != 0 || -1.0f >= state->field_01C) {
        if (state->animation_0E8 != 0) {
            state->frame_18C += state->step_190;
            if (0.0f > state->step_190) {
                if (0.0f > state->frame_18C) {
                    state->done_198 = 1;
                    do {
                        state->frame_18C = (f32)ANIMATION(state)->count + state->frame_18C;
                    } while (state->frame_18C < 0.0f);
                }
            } else {
                if (state->frame_18C > (f32)ANIMATION(state)->count - 1.0f) {
                    state->done_198 = 1;
                    if (state->frame_18C >= (f32)ANIMATION(state)->count) {
                        state->frame_18C = 0.0f;
                    }
                }
            }
        } else {
            state->done_198 = 1;
        }
        return;
    }
    if (state->resource_100 != 0) {
        context.value = (u32)(__UINTPTR_TYPE__)value;
        context.resources = GUEST((Resource *)HOST(((RouteObjectDrawAnimatedContext *)HOST(state->resource_100))->resources) + index);
        render_texture_select_list(&context);
    }
    render_matrix_push();
    light_bank1_to_view_space();
    light_bank2_to_view_space();
    route_object_push_draw_context(state);

    if (state->field_16C == 0) {
        s32 x;
        s32 y;
        s32 z;

        render_matrix_translate(0, state->position_038[0], state->position_038[1],
                    state->position_038[2]);
        z = state->rotation_044[2];
        y = state->rotation_044[1];
        x = state->rotation_044[0];
        switch (state->field_16E) {
        case 0:
            render_matrix_rotate_yxz(0, x, y, z);
            break;
        case 1:
            x = 0;
            y = 0;
            z = 0;
            camera_face_matrix_all(0, x, y, z);
            break;
        case 2:
            x = 0;
            camera_face_matrix_x(0, x, y, z);
            break;
        case 3:
            y = 0;
            camera_face_matrix_y(0, x, y, z);
            break;
        case 4:
            z = 0;
            camera_face_matrix_z(0, x, y, z);
            break;
        case 5:
            x = 0;
            y = 0;
            camera_rotate_matrix_with_angles(0, x, y, z);
            break;
        }
    } else {
        render_matrix_translate(0, state->position_038[0], state->position_038[1],
                    state->position_038[2]);
        render_matrix_rotate_yxz(0, state->rotation_044[0], state->rotation_044[1],
                    state->rotation_044[2]);
        render_matrix_translate(0, state->position_0B4[0], state->position_0B4[1],
                    state->position_0B4[2]);
        switch (state->field_16E) {
        case 0:
            render_matrix_rotate_yxz(0, state->rotation_0C0[0], state->rotation_0C0[1],
                        state->rotation_0C0[2]);
            break;
        case 1:
            camera_face_matrix_all(0, -state->rotation_044[0], -state->rotation_044[1],
                        -state->rotation_044[2]);
            break;
        case 2:
            camera_face_matrix_x(0, -state->rotation_044[0], state->rotation_0C0[1],
                        state->rotation_0C0[2]);
            break;
        case 3:
            camera_face_matrix_y(0, state->rotation_0C0[0], -state->rotation_044[1],
                        state->rotation_0C0[2]);
            break;
        case 4:
            camera_face_matrix_z(0, state->rotation_0C0[0], state->rotation_0C0[1],
                        -state->rotation_044[2]);
            break;
        case 5:
            camera_rotate_matrix_with_angles(0, -state->rotation_044[0], -state->rotation_044[1],
                        state->rotation_0C0[2]);
            break;
        }
    }

    render_matrix_scale(0, state->scale_050[0], state->scale_050[1], state->scale_050[2]);

    link = (RouteObjectDrawAnimatedLink *)HOST(state->link_1C8);
    if (link != 0) {
        leaf = (RouteObjectDrawAnimatedLeaf *)HOST(link->leaf_10);
        if (((leaf->count > 4 ? leaf->flags_14 : 0) & 1) != 0) {
            render_set_depth_test(1, 3, 0);
        }
    }

    if (state->animation_0E8 != 0) {
        if (state->frame_18C >= (f32)ANIMATION(state)->count) {
            state->frame_18C = (f32)(ANIMATION(state)->count - 1);
        } else if (state->frame_18C < 0.0f) {
            state->frame_18C = 0.0f;
        }
        model_draw_with_motions(state->field_176, state->handle_0E4, state->frame_18C, HOST(state->animation_0E8),
                    HOST(state->secondary_0EC));
        state->frame_18C += state->step_190;
        if (0.0f > state->step_190) {
            if (0.0f > state->frame_18C) {
                state->done_198 = 1;
                do {
                    state->frame_18C = (f32)ANIMATION(state)->count + state->frame_18C;
                } while (state->frame_18C < 0.0f);
            }
        } else {
            if (state->frame_18C > (f32)(ANIMATION(state)->count - (end_adjust + 1))) {
                state->done_198 = 1;
                if (state->frame_18C >
                    (f32)ANIMATION(state)->count - (state->step_190 + (f32)end_adjust)) {
                    state->frame_18C = state->frame_18C - (f32)ANIMATION(state)->count;
                }
            }
        }
    } else {
        model_draw_with_staged_command(state->field_176, state->handle_0E4);
        state->done_198 = 1;
    }

    link = (RouteObjectDrawAnimatedLink *)HOST(state->link_1C8);
    if (link != 0) {
        leaf = (RouteObjectDrawAnimatedLeaf *)HOST(link->leaf_10);
        if (((leaf->count > 4 ? leaf->flags_14 : 0) & 1) != 0) {
            render_set_depth_test(1, 3, 1);
        }
    }

    draw_context_pop(0);
    render_matrix_pop();
}

/* --- 0x801E5DF0: draw a route object with its texture list --- */

/*
 * Departure from the decomp: the object (a 0x270-byte actor payload) keeps its retail layout, so its
 * texture list slot (+0x100) holds a guest address (guest.h), read through HOST().
 * The list keeps its retail layout (as texture_cache_register_list reads it): the count at +0x04 is
 * a u32, which goes on to route_object_draw_animated_model in its pointer-typed parameter, as on the
 * console.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * Draws the object (route_object_draw_animated_model, frame 0) with its list's count, or 0 without a list.
 */

void route_object_draw_with_textures(FieldActor* route) {
    RouteObjectDrawWithTexturesResource* resource = (RouteObjectDrawWithTexturesResource*)HOST(route->resource_100);
    void* value;

    if (resource != 0) {
        value = (void*)(__UINTPTR_TYPE__)resource->field_04;
    } else {
        value = 0;
    }
    route_object_draw_animated_model(route, 0, value);
}

/* --- 0x801E5E2C: route update: detailed draw, frame advance and animation step --- */

/* Route update: detailed draw, float-frame advance and animation-index step. Retail's
   leaves whatever actor_step_motion_and_texture left in r3, and no caller reads it, so this
   and the two below return nothing (they returned that register until
   tools/port/voidresult.py flagged it, 2026-11-16). */
void route_update_detailed_draw_and_animate(void* route) {
    actor_step_motion_and_texture(route, 1, 1);
}

/* --- 0x801E5E54: route update: detailed draw and frame advance --- */

/* Route update: detailed draw and float-frame advance, no animation step. */
void route_update_detailed_draw_and_advance(void* route) {
    actor_step_motion_and_texture(route, 0, 1);
}

/* --- 0x801E5E7C: route update: simple draw and animation step --- */

/* Route update: simple draw (marks wrapped) and animation-index step. */
void route_update_simple_draw_and_animate(void* route) {
    actor_step_motion_and_texture(route, 1, 0);
}

/* --- 0x801E5EA4: restart a route object's frame-table animation at an index --- */

/*
 * Restarts a route object's frame-table animation at index (0 when out
 * of range) and reloads its value and timer.
 */
void route_object_restart_frame_animation(FieldActor* route, int index_wide) { s16 index = (s16)index_wide; /* skies: narrowed on entry, as on PowerPC */
    RouteObjectRestartFrameAnimationRouteAnimState* anim = ((RouteObjectRestartFrameAnimationRouteAnimState *)skies_host_address(route->anim));

    if (anim == 0) {
        return;
    }

    if (anim->table_04 != 0) {
        if (index >= 0 && index < anim->count_02) {
            anim->index_0C = index;
        } else {
            anim->index_0C = 0;
            index = 0;
        }

        anim->wrapped_08 = 0;
        anim->value_00 = anim->table_04[index];
        anim->timer_0E = anim->period_10;
    } else {
        anim->value_00 = 0;
    }
}

/* --- 0x801E5F1C: set a route animation's direction and restart it --- */

/*
 * Sets a route animation's step direction and restarts it at the first
 * (step >= 0) or last frame-table entry.
 */
void route_object_set_animation_direction(FieldActor* route, int step_wide) { s16 step = (s16)step_wide; /* skies: narrowed on entry, as on PowerPC */
    RouteObjectSetAnimationDirectionRouteAnimState* anim = ((RouteObjectSetAnimationDirectionRouteAnimState *)skies_host_address(route->anim));

    if (anim == 0) {
        return;
    }

    if (anim->table_04 != 0) {
        anim->step_12 = step;

        if (step >= 0) {
            anim->index_0C = 0;
        } else {
            anim->index_0C = anim->count_02 - 1;
        }

        anim->wrapped_08 = 0;
        anim->value_00 = anim->table_04[anim->index_0C];
        anim->timer_0E = anim->period_10;
    } else {
        anim->value_00 = 0;
    }
}

/* --- 0x801E5F8C: step actor motion and texture animation --- */

#define FLOAT_STATE(obj) ((ActorStepMotionAndTextureRouteFloatState*)HOST(*(GuestPtr*)((u8*)(obj) + 0xE8)))

#define FLOAT_COUNT(state) (*(u32*)((u8*)(state) + 4))

#define FRAME(obj) (*(f32*)((u8*)(obj) + 0x18C))

#define STEP(obj) (*(f32*)((u8*)(obj) + 0x190))

#define WRAPPED(obj) (*(int*)((u8*)(obj) + 0x198))

#define ANIM(obj) ((RouteObjectSetAnimationDirectionRouteAnimState*)HOST(*(GuestPtr*)((u8*)(obj) + 0x1B0)))

/*
 * Departure from the decomp: the actor (a 0x270-byte payload) keeps its retail layout, so its motion
 * (+0xE8) and animation state (+0x1B0) slots hold guest addresses (guest.h), read
 * through HOST() as route_object_draw_scroll_slot_motion reads them. The decomp read each as an 8-byte pointer:
 * the guest address plus the next slot, so the first actor with a texture animation
 * (after Antonio's battle) crashed here. The animation state (texture_slot_allocate_placeholder) keeps the
 * host view the decomp declares, as keyframe_animation_advance's; the motion's frame count is the
 * retail word at +0x04.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * With update_float, draws the actor (route_object_draw_scroll_slot_motion) and, with a motion, steps the frame
 * by the step, wrapping at either end of the motion and setting the wrapped flag;
 * otherwise draws it still (route_object_draw_scroll_slot) and sets the flag. With update_anim and an
 * animation table, counts the timer down and on expiry steps the index (wrapping at
 * either end and setting the state's wrapped flag), loads the table's value and
 * restarts the timer.
 */

/* skies: the actor's slots hold guest addresses (decision 0009). */

/*
 * actor_step_motion_and_texture: steps an actor's motion frame and texture animation.
 *
 * Game: animates field actors: the frame of their motion and their texture animation (the
 *   first such actor appears after Antonio's battle).
 * In: route, the actor payload (motion +0xE8, animation state +0x1B0 as guest addresses);
 *   update_anim; update_float.
 * Out: nothing.
 * Side effects: draws the actor (route_object_draw_scroll_slot_motion, or route_object_draw_scroll_slot still); advances and wraps the
 *   motion frame and the animation index and timer, setting the wrapped flags.
 * Confirmed: crashed after Antonio's battle on 8-byte slot reads hidden in raw-offset macros;
 *   fixed in PR #43; an
 *   ASan run of opening-antonio.txt to frame 28400 then had no report.
 */
void actor_step_motion_and_texture(void* route, int update_anim, int update_float) {
    ActorStepMotionAndTextureRouteObject* obj = (ActorStepMotionAndTextureRouteObject*)route;
    int animate = update_anim;

    if (update_float != 0) {
        route_object_draw_scroll_slot_motion(obj);
        if (FLOAT_STATE(obj) != 0) {
            f32 zero = 0.0f;

            FRAME(obj) += STEP(obj);
            if (zero > STEP(obj)) {
                if (zero > FRAME(obj)) {
                    WRAPPED(obj) = 1;
                    FRAME(obj) = (f32)FLOAT_COUNT(FLOAT_STATE(obj)) - 1.0f;
                }
            } else if (FRAME(obj) > (f32)FLOAT_COUNT(FLOAT_STATE(obj)) - 1.0f) {
                WRAPPED(obj) = 1;
                FRAME(obj) = zero;
            }
        }
    } else {
        route_object_draw_scroll_slot(obj);
        WRAPPED(obj) = 1;
    }

    if (animate != 0) {
        if (ANIM(obj) != 0 && ANIM(obj)->table_04 != 0) {
            ANIM(obj)->timer_0E -= 1;
            if (ANIM(obj)->timer_0E <= 0) {
                ANIM(obj)->index_0C += ANIM(obj)->step_12;
                if (ANIM(obj)->index_0C < 0 || ANIM(obj)->count_02 <= ANIM(obj)->index_0C) {
                    if (ANIM(obj)->step_12 >= 0) {
                        ANIM(obj)->index_0C = 0;
                    } else {
                        ANIM(obj)->index_0C = ANIM(obj)->count_02 - 1;
                    }
                    ANIM(obj)->wrapped_08 = 1;
                }
                ANIM(obj)->value_00 = ANIM(obj)->table_04[ANIM(obj)->index_0C];
                ANIM(obj)->timer_0E = ANIM(obj)->period_10;
            }
        }
    }
}

/* --- 0x801E6148: draw a route object through its texture-scroll slot, with or without a motion --- */

void route_object_draw_scroll_slot_motion(RouteObjectDrawScrollSlotMotionRouteRenderState *state) {
    if (state->field_1AC == 0) {
        return;
    }
    if (state->field_01C <= -1.0f) {
        return;
    }
    switch (state->field_184) {
    case 0:
        break;
    default:
        return;
    }

    render_matrix_push();
    light_bank1_to_view_space();
    light_bank2_to_view_space();
    route_object_push_draw_context(state);

    if (state->field_16C == 0) {
        s32 x;
        s32 y;
        s32 z;

        render_matrix_translate(0, state->position_038[0], state->position_038[1],
                    state->position_038[2]);
        z = state->rotation_044[2];
        y = state->rotation_044[1];
        x = state->rotation_044[0];
        switch (state->field_16E) {
        case 0:
            render_matrix_rotate_yxz(0, x, y, z);
            break;
        case 1:
            x = 0;
            y = 0;
            z = 0;
            camera_face_matrix_all(0, x, y, z);
            break;
        case 2:
            x = 0;
            camera_face_matrix_x(0, x, y, z);
            break;
        case 3:
            y = 0;
            camera_face_matrix_y(0, x, y, z);
            break;
        case 4:
            z = 0;
            camera_face_matrix_z(0, x, y, z);
            break;
        case 5:
            x = 0;
            y = 0;
            camera_rotate_matrix_with_angles(0, x, y, z);
            break;
        }
    } else {
        render_matrix_translate(0, state->position_038[0], state->position_038[1],
                    state->position_038[2]);
        render_matrix_rotate_yxz(0, state->rotation_044[0], state->rotation_044[1],
                    state->rotation_044[2]);
        render_matrix_translate(0, state->position_0B4[0], state->position_0B4[1],
                    state->position_0B4[2]);
        switch (state->field_16E) {
        case 0:
            render_matrix_rotate_yxz(0, state->rotation_0C0[0], state->rotation_0C0[1],
                        state->rotation_0C0[2]);
            break;
        case 1:
            camera_face_matrix_all(0, -state->rotation_044[0], -state->rotation_044[1],
                        -state->rotation_044[2]);
            break;
        case 2:
            camera_face_matrix_x(0, -state->rotation_044[0], state->rotation_0C0[1],
                        state->rotation_0C0[2]);
            break;
        case 3:
            camera_face_matrix_y(0, state->rotation_0C0[0], -state->rotation_044[1],
                        state->rotation_0C0[2]);
            break;
        case 4:
            camera_face_matrix_z(0, state->rotation_0C0[0], state->rotation_0C0[1],
                        -state->rotation_044[2]);
            break;
        case 5:
            camera_rotate_matrix_with_angles(0, -state->rotation_044[0], -state->rotation_044[1],
                        state->rotation_0C0[2]);
            break;
        }
    }

    render_matrix_scale(0, state->scale_050[0], state->scale_050[1],
                state->scale_050[2]);

    if (state->field_0E8 != 0) {
        RouteObjectDrawScrollSlotMotionRouteAnimState *anim = ((RouteObjectDrawScrollSlotMotionRouteAnimState *)skies_host_address(state->anim_1B0));
        if (anim != 0) {
            texture_slot_draw_model_with_motion(state->field_176, ((void *)skies_host_address(state->field_1AC)), state->frame_18C,
                        anim->value_00, ((void *)skies_host_address(state->field_0E8)));
        } else {
            texture_slot_draw_model_with_motion(state->field_176, ((void *)skies_host_address(state->field_1AC)), state->frame_18C,
                        0, ((void *)skies_host_address(state->field_0E8)));
        }
    } else {
        RouteObjectDrawScrollSlotMotionRouteAnimState *anim = ((RouteObjectDrawScrollSlotMotionRouteAnimState *)skies_host_address(state->anim_1B0));
        if (anim != 0) {
            texture_slot_draw_model(state->field_176, ((void *)skies_host_address(state->field_1AC)), anim->value_00);
        } else {
            texture_slot_draw_model(state->field_176, ((void *)skies_host_address(state->field_1AC)), 0);
        }
    }

    draw_context_pop(0);
    render_matrix_pop();
}

/* --- 0x801E6438: draw a route object through its texture-scroll slot --- */

void route_object_draw_scroll_slot(RouteObjectDrawScrollSlotState *state) {
    if (state->resource_1AC == 0) {
        return;
    }
    if (state->field_01C <= -1.0f) {
        return;
    }
    switch (state->field_184) {
    case 0:
        break;
    default:
        return;
    }

    render_matrix_push();
    light_bank1_to_view_space();
    light_bank2_to_view_space();
    route_object_push_draw_context(state);

    if (state->field_16C == 0) {
        s32 x;
        s32 y;
        s32 z;

        render_matrix_translate(0, state->position_038[0], state->position_038[1],
                    state->position_038[2]);
        z = state->rotation_044[2];
        y = state->rotation_044[1];
        x = state->rotation_044[0];
        switch (state->field_16E) {
        case 0:
            render_matrix_rotate_yxz(0, x, y, z);
            break;
        case 1:
            x = 0;
            y = 0;
            z = 0;
            camera_face_matrix_all(0, x, y, z);
            break;
        case 2:
            x = 0;
            camera_face_matrix_x(0, x, y, z);
            break;
        case 3:
            y = 0;
            camera_face_matrix_y(0, x, y, z);
            break;
        case 4:
            z = 0;
            camera_face_matrix_z(0, x, y, z);
            break;
        case 5:
            x = 0;
            y = 0;
            camera_rotate_matrix_with_angles(0, x, y, z);
            break;
        }
    } else {
        render_matrix_translate(0, state->position_038[0], state->position_038[1],
                    state->position_038[2]);
        render_matrix_rotate_yxz(0, state->rotation_044[0], state->rotation_044[1],
                    state->rotation_044[2]);
        render_matrix_translate(0, state->position_0B4[0], state->position_0B4[1],
                    state->position_0B4[2]);
        switch (state->field_16E) {
        case 0:
            render_matrix_rotate_yxz(0, state->rotation_0C0[0], state->rotation_0C0[1],
                        state->rotation_0C0[2]);
            break;
        case 1:
            camera_face_matrix_all(0, -state->rotation_044[0], -state->rotation_044[1],
                        -state->rotation_044[2]);
            break;
        case 2:
            camera_face_matrix_x(0, -state->rotation_044[0], state->rotation_0C0[1],
                        state->rotation_0C0[2]);
            break;
        case 3:
            camera_face_matrix_y(0, state->rotation_0C0[0], -state->rotation_044[1],
                        state->rotation_0C0[2]);
            break;
        case 4:
            camera_face_matrix_z(0, state->rotation_0C0[0], state->rotation_0C0[1],
                        -state->rotation_044[2]);
            break;
        case 5:
            camera_rotate_matrix_with_angles(0, -state->rotation_044[0], -state->rotation_044[1],
                        state->rotation_0C0[2]);
            break;
        }
    }

    render_matrix_scale(0, state->scale_050[0], state->scale_050[1], state->scale_050[2]);

    if (state->anim_1B0 != 0) {
        texture_slot_draw_model(state->field_176, ((void *)skies_host_address(state->resource_1AC)),
                    ((RouteObjectDrawScrollSlotAnim *)skies_host_address(state->anim_1B0))->value_00);
    } else {
        texture_slot_draw_model(state->field_176, ((void *)skies_host_address(state->resource_1AC)), 0);
    }

    draw_context_pop(0);
    render_matrix_pop();
}

/* --- 0x801E66E0: draw a route object plainly and mark it wrapped --- */

void route_object_draw_plain_wrapped(FieldActor* route) {
    route_object_draw_three_ways(0, route);
    route->mode_198 = 1;
}

/* --- 0x801E671C: draw a route object as a deferred model, state word set --- */

void route_object_draw_deferred_state(void *route) {
    route_object_draw_three_ways(2, route);
}

/* --- 0x801E6744: draw a route object as a deferred model under the fog flag --- */

void route_object_draw_deferred_fog(void *route) {
    route_object_draw_three_ways(1, route);
}

/* --- 0x801E676C: draw a route object in one of three ways --- */

void route_object_draw_three_ways(s32 mode, RouteObjectDrawThreeWaysState *state) {
    if (state->handle_0E4 == 0) {
        return;
    }
    if (state->field_01C <= -1.0f) {
        return;
    }
    switch (state->field_184) {
    case 0:
        break;
    default:
        return;
    }
    {
        RouteObjectDrawThreeWaysLink *link;
        RouteObjectDrawAnimatedLeaf *leaf;

        if (state->resource_100 != 0) {
            render_texture_select_list(((void *)skies_host_address(state->resource_100)));
        }
        render_matrix_push();
        light_bank1_to_view_space();
        light_bank2_to_view_space();

        if (state->field_16C == 0) {
            s32 x;
            s32 y;
            s32 z;

            render_matrix_translate(0, state->position_038[0], state->position_038[1],
                        state->position_038[2]);
            z = state->rotation_044[2];
            y = state->rotation_044[1];
            x = state->rotation_044[0];
            switch (state->field_16E) {
            case 0:
                render_matrix_rotate_yxz(0, x, y, z);
                break;
            case 1:
                x = 0;
                y = 0;
                z = 0;
                camera_face_matrix_all(0, x, y, z);
                break;
            case 2:
                x = 0;
                camera_face_matrix_x(0, x, y, z);
                break;
            case 3:
                y = 0;
                camera_face_matrix_y(0, x, y, z);
                break;
            case 4:
                z = 0;
                camera_face_matrix_z(0, x, y, z);
                break;
            case 5:
                x = 0;
                y = 0;
                camera_rotate_matrix_with_angles(0, x, y, z);
                break;
            }
        } else {
            render_matrix_translate(0, state->position_038[0], state->position_038[1],
                        state->position_038[2]);
            render_matrix_rotate_yxz(0, state->rotation_044[0], state->rotation_044[1],
                        state->rotation_044[2]);
            render_matrix_translate(0, state->position_0B4[0], state->position_0B4[1],
                        state->position_0B4[2]);
            switch (state->field_16E) {
            case 0:
                render_matrix_rotate_yxz(0, state->rotation_0C0[0], state->rotation_0C0[1],
                            state->rotation_0C0[2]);
                break;
            case 1:
                camera_face_matrix_all(0, -state->rotation_044[0], -state->rotation_044[1],
                            -state->rotation_044[2]);
                break;
            case 2:
                camera_face_matrix_x(0, -state->rotation_044[0], state->rotation_0C0[1],
                            state->rotation_0C0[2]);
                break;
            case 3:
                camera_face_matrix_y(0, state->rotation_0C0[0], -state->rotation_044[1],
                            state->rotation_0C0[2]);
                break;
            case 4:
                camera_face_matrix_z(0, state->rotation_0C0[0], state->rotation_0C0[1],
                            -state->rotation_044[2]);
                break;
            case 5:
                camera_rotate_matrix_with_angles(0, -state->rotation_044[0], -state->rotation_044[1],
                            state->rotation_0C0[2]);
                break;
            }
        }

        render_matrix_scale(0, state->scale_050[0], state->scale_050[1], state->scale_050[2]);

        link = ((RouteObjectDrawThreeWaysLink *)skies_host_address(state->link_1C8));
        if (link != 0) {
            leaf = ((RouteObjectDrawAnimatedLeaf *)skies_host_address(link->leaf_10));
            if (((leaf->count > 4 ? leaf->flags_14 : 0) & 1) != 0) {
                render_set_depth_test(1, 3, 0);
            }
        }

        if (mode == 0) {
            route_object_push_draw_context(state);
            model_draw_with_staged_command(state->field_176, state->handle_0E4);
        } else if (mode == 1) {
            RouteObjectDrawThreeWaysContext context;
            u32 handle;
            f32 vector[4];

            draw_context_copy_current(&context);
            if (route_fog_draw_unlit != 0) {
                context.words[0] |= 0x2000;
            }
            draw_context_push(&context);
            handle = state->handle_0E4;
            if (model_chunk_skip_ninja_header(&handle) != 0) {
                model_draw_current_handle = handle;
                vector[0] = 0.0f;
                vector[1] = 0.0f;
                vector[2] = 0.0f;
                vector[3] = 0.0f;
                deferred_record_model(handle, vector);
            }
        } else if (mode == 2) {
            u32 handle;
            f32 vector[4];

            route_object_push_draw_context(state);
            handle = state->handle_0E4;
            if (model_chunk_skip_ninja_header(&handle) != 0) {
                actor_draw_state = -1;
                model_draw_current_handle = handle;
                vector[0] = 0.0f;
                vector[1] = 0.0f;
                vector[2] = 0.0f;
                vector[3] = 0.0f;
                deferred_record_model(handle, vector);
            }
        }

        link = ((RouteObjectDrawThreeWaysLink *)skies_host_address(state->link_1C8));
        if (link != 0) {
            leaf = ((RouteObjectDrawAnimatedLeaf *)skies_host_address(link->leaf_10));
            if (((leaf->count > 4 ? leaf->flags_14 : 0) & 1) != 0) {
                render_set_depth_test(1, 3, 1);
            }
        }

        draw_context_pop(0);
        render_matrix_pop();
    }
}

/* --- 0x801E6B5C: draw an actor's model node tree --- */

/*
 * Departure from the decomp: the
 * actor (a 0x270-byte payload) keeps its retail layout, so its model (+0xE4) and
 * texture list (+0x100) slots hold guest addresses (guest.h). The decomp passes the
 * model's root node (model + 8) to ninja_tree_draw_staged as a u32; ninja_tree_draw_staged defines that
 * parameter as a node pointer, so it is declared so here and given HOST(model) + 8.
 * The texture list goes to render_texture_select_list through HOST().
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * Without a model, while hidden (+0x1C at or below the threshold) or with +0x184
 * set, does nothing. Otherwise selects the texture list, builds the actor's matrix
 * from its position, rotation and scale and draws the node tree (ninja_tree_draw_staged) with
 * the +0x176 selector.
 */

/* As ninja_tree_draw_staged defines it: the last argument is the model's root node. */

void actor_draw_node_tree(ActorDrawNodeTreeState *state) {
    if (state->handle_0E4 == 0) {
        return;
    }
    if (state->field_01C <= -1.0f) {
        return;
    }
    switch (state->field_184) {
    case 0:
        break;
    default:
        return;
    }

    if (state->resource_100 != 0) {
        render_texture_select_list(HOST(state->resource_100));
    }
    render_matrix_push();
    light_bank1_to_view_space();
    light_bank2_to_view_space();
    route_object_push_draw_context(state);
    render_matrix_translate(0, state->position_038[0], state->position_038[1],
                state->position_038[2]);
    render_matrix_rotate_zyx(0, state->rotation_044[0], state->rotation_044[1],
                state->rotation_044[2]);
    render_matrix_scale(0, state->scale_050[0], state->scale_050[1],
                state->scale_050[2]);
    if (skies_scene_live == 0 ||
        skies_scene_take_nodes(state->rotation_044[0], state->rotation_044[1], state->rotation_044[2],
                               state->field_176, (char *)HOST(state->handle_0E4) + 8,
                               __builtin_return_address(0)) == 0) { /* port: else the scene draws it (decision 0054) */
        ninja_tree_draw_staged(state->rotation_044[0], state->rotation_044[1],
                    state->rotation_044[2], state->field_176,
                    (char *)HOST(state->handle_0E4) + 8);
    }
    draw_context_pop(0);
    render_matrix_pop();
}

/* --- 0x801E6C3C: draw a Ninja object tree through the renderer stages --- */

/*
 * Departure from the decomp: the objects are model file data at their retail 0x34-byte layout,
 * so the model word (+0x04) and the child and sibling links (+0x2C, +0x30) hold guest
 * addresses (the POF0 relocation model_chunk_apply_pof0 stores them so), read through HOST(); the
 * stages (render_command_run_00000008 .. render_command_run_00000001, whose overrides take `void *`) get the model's
 * host pointer.
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * Pushes the matrix and translates by the object's position; with a model, rotates by
 * its angles (accumulating them into x, y, z) and stages the selector's command (0..3)
 * for the model under a counter-rotated matrix. Scales, walks the children, undoes the
 * angles, pops the matrix and walks the siblings.
 */

/* Traverses the render-node tree and dispatches each node's resource. */
void ninja_tree_draw_staged(s32 x, s32 y, s32 z, s32 selector,
                 NinjaTreeDrawStagedNode *node) {
    render_matrix_push();
    light_bank1_to_view_space();
    light_bank2_to_view_space();
    render_matrix_translate(0, node->position_08[0], node->position_08[1],
                node->position_08[2]);

    if (node->handle_04 != 0) {
        render_matrix_rotate_zyx(0, node->rotation_14[0], node->rotation_14[1],
                    node->rotation_14[2]);
        x += node->rotation_14[0];
        y += node->rotation_14[1];
        z += node->rotation_14[2];
    }

    render_matrix_scale(0, node->scale_20[0], node->scale_20[1], node->scale_20[2]);

    if (node->handle_04 != 0) {
        s32 dispatch;
        void *handle;

        render_matrix_push();
        light_bank1_to_view_space();
        light_bank2_to_view_space();
        if (skies_rocks_on == 0 || skies_rock_solid(HOST(node->handle_04)) == 0) {
            camera_face_matrix_all(0, -x, -y, -z);
        } /* port: else a solid stone in a flat card's place (--rocks) */

        dispatch = selector;
        handle = HOST(node->handle_04);
        if (dispatch < 0) {
            dispatch = -dispatch;
        }
        switch (dispatch & 0x7F) {
        case 0:
            render_command_run_00000002(handle, dispatch);
            break;
        case 1:
            render_command_run_00000001(handle, dispatch);
            break;
        case 2:
            render_command_run_00000008(handle, dispatch);
            break;
        case 3:
            render_command_run_00000004(handle, dispatch);
            break;
        }
        render_matrix_pop();
    }

    if (node->child_2C != 0) {
        ninja_tree_draw_staged(x, y, z, selector, (NinjaTreeDrawStagedNode *)HOST(node->child_2C));
    }

    if (node->handle_04 != 0) {
        x -= node->rotation_14[0];
        y -= node->rotation_14[1];
        z -= node->rotation_14[2];
    }

    render_matrix_pop();

    if (node->child_30 != 0) {
        ninja_tree_draw_staged(x, y, z, selector, (NinjaTreeDrawStagedNode *)HOST(node->child_30));
    }
}

/* --- 0x801E6DD4: rotate a matrix by an object's rotation mode, from its two rotations --- */

/* skies: the matrix is the pointer it is, through this and the rotations it calls; the decomp's s32 loses
 * the address's upper half on a 64-bit host (porting rules, "ABI and data assumptions to preserve now";
 * decision 0008). A ship battle's shot effects pass a real one (ship_owner_apply_transform_and_action). */
void matrix_rotate_by_object_mode(void *matrix, void *state) {
    MatrixRotateByObjectModeRotation *rotation_044;
    MatrixRotateByObjectModeRotation *rotation_0C0;
    MatrixRotateByObjectModeSelector *selector;

    rotation_044 = (MatrixRotateByObjectModeRotation *)((u8 *)state + 0x44);
    rotation_0C0 = (MatrixRotateByObjectModeRotation *)((u8 *)state + 0xC0);
    selector = (MatrixRotateByObjectModeSelector *)((u8 *)state + 0x16E);

    switch (selector->value) {
    case 0:
        render_matrix_rotate_yxz(matrix, rotation_0C0->x, rotation_0C0->y, rotation_0C0->z);
        break;
    case 1:
        camera_face_matrix_all(matrix, -rotation_044->x, -rotation_044->y, -rotation_044->z);
        break;
    case 2:
        camera_face_matrix_x(matrix, -rotation_044->x, rotation_0C0->y, rotation_0C0->z);
        break;
    case 3:
        camera_face_matrix_y(matrix, rotation_0C0->x, -rotation_044->y, rotation_0C0->z);
        break;
    case 4:
        camera_face_matrix_z(matrix, rotation_0C0->x, rotation_0C0->y, -rotation_044->z);
        break;
    case 5:
        camera_rotate_matrix_with_angles(matrix, -rotation_044->x, -rotation_044->y, rotation_0C0->z);
        break;
    }
}

/* --- 0x801E6EC0: rotate a matrix by a rotation mode, zeroing the axes the mode drops --- */

void matrix_rotate_by_mode_masked(void *matrix, int selector_wide, s32 x, s32 y, s32 z) { s16 selector = (s16)selector_wide; /* skies: narrowed on entry, as on PowerPC */
    switch (selector) {
    case 0:
        render_matrix_rotate_yxz(matrix, x, y, z);
        break;
    case 1:
        x = 0;
        y = 0;
        z = 0;
        camera_face_matrix_all(matrix, x, y, z);
        break;
    case 2:
        x = 0;
        camera_face_matrix_x(matrix, x, y, z);
        break;
    case 3:
        y = 0;
        camera_face_matrix_y(matrix, x, y, z);
        break;
    case 4:
        z = 0;
        camera_face_matrix_z(matrix, x, y, z);
        break;
    case 5:
        x = 0;
        y = 0;
        camera_rotate_matrix_with_angles(matrix, x, y, z);
        break;
    }
}

/* --- 0x801E6F88: draw a model blended between motions --- */

/*
 * Departure from the decomp: the handle is the actor's +0xE4 word, a guest address (decision 0009), stepped in
 * place by model_chunk_skip_ninja_header and handed to the hooks and renderer stages (whose overrides
 * take `void *`) as the host pointer; the blend records stay host pointers instead of
 * passing through u32 casts, and their motion words (route_object_draw_blended fills them from the
 * actor's retail-layout slots) are guest addresses, converted where a stage takes one.
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * Without blend records draws plainly (model_draw_with_staged_command). Otherwise records the handle in
 * model_draw_current_handle, steps it over a Ninja chunk header and runs the leave hooks; with
 * values only, kind 0..3 stages command 0x00200000, 0x00100000 or 0x00400000; with
 * one pair word set, the single-input command 0x00020000 for that motion and its
 * frame; otherwise kind + 0xF stages 0x02000000, 0x01000000 or 0x04000000. Runs the
 * enter hooks.
 */

/*
 * Blended render path: selects a staged renderer command from kind and
 * the optional value/pair inputs; with neither it delegates to model_draw_with_staged_command.
 */
void model_draw_blended_motions(u32 kind, u32 handle, f32 value, ModelDrawBlendedMotionsValues *values,
                 ModelDrawBlendedMotionsPair *pair) {
    if (skies_scene_live != 0 &&
        skies_scene_take_blended((int)kind, handle, value, values, pair, __builtin_return_address(0)) != 0) {
        return; /* port: the scene draws it (decision 0054) */
    }
    if (values == 0 && pair == 0) {
        model_draw_with_staged_command(kind, handle);
        return;
    }

    model_draw_current_handle = handle;
    model_chunk_skip_ninja_header(&handle);
    frame_callbacks_run_0_and_3(HOST(handle));

    /* Values only: commands 0x00200000 / 0x00100000 / 0x00400000. */
    if (pair == 0) {
        switch (kind & 0x7F) {
        case 0:
            render_command_run_00200000(HOST(handle), values, value, kind);
            break;
        case 1:
            render_command_run_00100000(HOST(handle), values, value, kind);
            break;
        case 2:
            render_command_run_00400000(HOST(handle), values, value, kind);
            break;
        case 3:
            render_command_run_00400000(HOST(handle), values, value, kind);
            break;
        }
    /* Exactly one pair word set: single-input command 0x00020000. */
    } else if (pair->field_00 == 0 && pair->field_04 != 0) {
        render_command_run_00020000(HOST(handle), HOST(values->field_04), HOST(pair->field_04), values->field_0C,
                    kind + 0xF);
    } else if (pair->field_00 != 0 && pair->field_04 == 0) {
        render_command_run_00020000(HOST(handle), HOST(values->field_00), HOST(pair->field_00), values->field_08,
                    kind + 0xF);
    } else {
        /* Both or neither pair word set: commands 0x02000000 / 0x01000000 / 0x04000000. */
        u32 adjusted = kind + 0xF;

        switch (adjusted & 0x7F) {
        case 0xF:
            render_command_run_02000000(HOST(handle), values, value, pair, adjusted);
            break;
        case 0x10:
            render_command_run_01000000(HOST(handle), values, value, pair, adjusted);
            break;
        case 0x11:
            render_command_run_04000000(HOST(handle), values, value, pair, adjusted);
            break;
        case 0x12:
            render_command_run_04000000(HOST(handle), values, value, pair, adjusted);
            break;
        }
    }

    frame_callbacks_run_2_and_5(HOST(handle));
}

/* --- 0x801E7194: draw a model with one or two motions --- */

/*
 * Departure from the decomp: the handle is the actor's +0xE4 word, a guest address (decision 0009), stepped in
 * place by model_chunk_skip_ninja_header and handed to the hooks and renderer stages (whose overrides
 * take `void *`) as the host pointer; the motions, host pointers from the callers,
 * reach the stages without the u32 casts that truncated them.
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * Without a first motion draws plainly (model_draw_with_staged_command). Otherwise records the handle in
 * model_draw_current_handle, steps it and both motions over their Ninja chunk headers, shifts kinds
 * 5 and up down by 5 unless actor_draw_state_latched is -1 and runs the leave hooks; one motion
 * stages kind 0..3 as 0x00002000, 0x00001000 or 0x00004000, two stage kind + 0xF as
 * 0x00020000, 0x00010000 or 0x00040000. Runs the enter hooks.
 *
 * Port: under the 2.0 scene path (SKIES_SCENE, src/features/graphics/scene.c, decision 0054)
 * the call is handed to the scene, which draws it later by calling this function again with
 * the path held off. Off by default, when it changes nothing.
 */

void model_draw_with_motions(int kind, u32 handle, f32 amount, void *value0, void *value1) {
    if (skies_scene_live != 0 &&
        skies_scene_take_motions(kind, handle, amount, value0, value1, __builtin_return_address(0)) != 0) {
        return; /* port: the scene draws it (decision 0054) */
    }
    if (value0 == 0) {
        model_draw_with_staged_command(kind, handle);
        return;
    }

    model_draw_current_handle = handle;
    model_chunk_skip_ninja_header(&handle);
    value0 = model_chunk_skip_known_header(value0);

    if ((kind & 0x7F) >= 5 && actor_draw_state_latched != -1) {
        kind -= 5;
    }

    frame_callbacks_run_0_and_3(HOST(handle));
    value1 = model_chunk_skip_known_header(value1);

    if (value1 == 0) {
        switch (kind & 0x7F) {
        case 0:
            render_command_run_00002000(HOST(handle), value0, amount, kind);
            break;
        case 1:
            render_command_run_00001000(HOST(handle), value0, amount, kind);
            break;
        case 2:
            render_command_run_00004000(HOST(handle), value0, amount, kind);
            break;
        case 3:
            render_command_run_00004000(HOST(handle), value0, amount, kind);
            break;
        }
    } else {
        u32 adjusted = kind + 0xF;

        switch (adjusted & 0x7F) {
        case 0xF:
            render_command_run_00020000(HOST(handle), value0, value1, amount, adjusted);
            break;
        case 0x10:
            render_command_run_00010000(HOST(handle), value0, value1, amount, adjusted);
            break;
        case 0x11:
            render_command_run_00040000(HOST(handle), value0, value1, amount, adjusted);
            break;
        case 0x12:
            render_command_run_00040000(HOST(handle), value0, value1, amount, adjusted);
            break;
        }
    }

    frame_callbacks_run_2_and_5(HOST(handle));
}

/* --- 0x801E735C: switch an actor to another motion --- */

/*
 * Departure from the decomp: the
 * actor (a 0x270-byte payload) keeps its retail layout, so its motion (+0xE8),
 * previous motion (+0xF0) and field record (+0x1C8) slots hold guest addresses
 * (guest.h); so do the record's +0x1C chunk list and its items (model_data.h, as the
 * model relocation model_load_relocate_mld leaves them), which are copied into the actor as they
 * are. The decomp's 8-byte pointers moved +0x18C..+0x1A4.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * Saves the phase, resets the phase, speed, offset, mode and flag, and selects item
 * `index` of the record's +0x1C list as the current motion (keeping the old one as
 * previous), or none. A reverse speed starts the phase at the motion's last frame.
 */

void actor_switch_motion(s32 index, FieldActor *state, f32 value) {
    f32 previous_phase;
    ActorSwitchMotionList *list;
    ActorSwitchMotionList *entries;
    GuestPtr *items;

    previous_phase = state->frame;
    state->previous_frame = previous_phase;
    state->frame = 0.0f;
    state->step_190 = value;
    state->blend = 0.0f;
    state->mode_198 = 0;
    state->done_19C = 0;

    list = (ActorSwitchMotionList *)HOST(((ActorSwitchMotionListOwner *)HOST(state->input))->list_1C);
    if (index < list->count_0) {
        entries = list + 1;
        items = (GuestPtr *)entries;
        if (items[index] != 0) {
            state->previous = state->current_E8;
            state->current_E8 = items[index];
        } else {
            state->current_E8 = 0;
        }
    } else {
        state->current_E8 = 0;
    }

    if (state->current_E8 != 0 && 0.0f > value) {
        state->frame = (f32)((ActorSwitchMotionItem *)HOST(state->current_E8))->count_4 - 1.0f;
    }
}

/* --- 0x801E7414: note a change of an actor's selected value --- */

void actor_note_selected_change(u32 selector, FieldActor* state) {
    u32 current;

    current = route_chain_list_word(state, selector);
    state->mode_198_u32 = 0;

    if (current != state->current_E8) {
        state->previous = state->current_E8;
        state->current_E8 = current;

        if (state->previous_frame == state->frame) {
            state->done_19C_u32 = 1;
        } else {
            state->done_19C_u32 = 0;
        }

        state->previous_frame = state->frame;
        state->frame = 0.0f;
        state->blend = 0.0f;
    }
}

/* --- 0x801E749C: publish the four floats deferred draws take --- */

/*
 * Publishes the four-float vector that model_draw_with_staged_command passes to deferred_record_model
 * for render kinds 5..8.
 */
void deferred_publish_four_floats(f32 *vector) {
    deferred_model_script_vector[0] = vector[0];
    deferred_model_script_vector[1] = vector[1];
    deferred_model_script_vector[2] = vector[2];
    deferred_model_script_vector[3] = vector[3];
}

/* --- 0x801E74C4: empty callback --- */

/* Empty callback passed to the stub registration hook flags_hook_return_one. */
void actor_draw_empty_callback(void) {
}

/* --- 0x801E74C8: set the state word actor_draw_state --- */

/* Sets state word actor_draw_state (script command script_cmd_set_actor_draw_state passes 0 or -1). */
void actor_draw_set_state_word(int state_word) {
    actor_draw_state = state_word;
}

/* --- 0x801E74D0: initialise two float records and their state --- */

/*
 * Departure from the decomp: the
 * 0x70000-byte work buffer vertex_stream_buffer that boot allocates (game_boot) is a
 * pointer. Retail declares it s32 and passes it on as one, which on a 64-bit host
 * truncates it. Port rule: preserve retail ABI and data assumptions (see
 * the development notes).
 *
 * Clears the three- and four-float records, hands the buffer to vertex_stream_set_work_area, primes
 * three state words to 0x80, registers actor_draw_empty_callback and clears the last state word.
 */

void actor_draw_init_float_records(void) {
    f32 zero;
    s32 value;

    zero = 1.0f;
    lbl_8030E814[2] = zero;
    lbl_8030E814[1] = zero;
    lbl_8030E814[0] = zero;
    vertex_stream_set_work_area(vertex_stream_buffer, 0x70000);

    value = 0x80;
    actor_draw_state = value;
    actor_draw_state_applied = value;
    actor_draw_state_latched = value;
    flags_hook_return_one(actor_draw_empty_callback, 0);

    zero = 1.0f;
    deferred_model_script_vector[3] = zero;
    deferred_model_script_vector[2] = zero;
    deferred_model_script_vector[1] = zero;
    deferred_model_script_vector[0] = zero;
    route_fog_draw_unlit = 0;
}

/* --- 0x801E7554: whether main mode 6 is in its route transition --- */

/*
 * Returns 1 while main mode 6 is in its route/warp transition state
 * (main_mode_states[6] == 0xF, written by field_mode_request_leave_flagged).
 */
s32 route_transition_is_active(void) {
    s32 result = 0;

    if (main_mode == 6) {
        if (main_mode_states[MAIN_MODE_FIELD] == 0xF) {
            result = 1;
        }
    }

    return result;
}

/* --- 0x801E7580: set rotation Y on every node of a hierarchy level --- */

/*
 * Departure from the decomp: the nodes are the Ninja objects of model file data at their retail layout, so the
 * child and sibling links (+0x2C, +0x30) hold guest addresses (the POF0 relocation
 * model_chunk_apply_pof0 stores them so), read through HOST().
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * Descends (s16)depth levels through child (+0x2C) from the display root (model + 8),
 * stopping early at null, then stores value into rotation Y (+0x18) of that node and
 * of each sibling (+0x30).
 */

/*
 * Descends depth levels through child (+0x2C) from the display root, then
 * sets rotation Y (+0x18) on that node and all its next (+0x30) siblings.
 */
void hierarchy_level_set_rotation_y(u8* hierarchy, s32 level, s32 angle) {
    u8* node = hierarchy + 8;
    s32 index = 0;
    s32 limit = (s16)level;

    while (index != limit && node != 0) {
        node = (u8*)HOST(*(GuestPtr*)(node + 0x2C));
        index++;
    }

    while (node != 0) {
        *(s32*)(node + 0x18) = angle;
        node = (u8*)HOST(*(GuestPtr*)(node + 0x30));
    }
}

/* --- 0x801E75C0: set rotation X on every node of a hierarchy level --- */

/*
 * Departure from the decomp: the nodes are the Ninja objects of model file data at their retail layout, so the
 * child and sibling links (+0x2C, +0x30) hold guest addresses (the POF0 relocation
 * model_chunk_apply_pof0 stores them so), read through HOST().
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * Descends (s16)depth levels through child (+0x2C) from the display root (model + 8),
 * stopping early at null, then stores value into rotation X (+0x14) of that node and
 * of each sibling (+0x30).
 */

/*
 * Descends depth levels through child (+0x2C) from the display root, then
 * sets rotation X (+0x14) on that node and all its next (+0x30) siblings.
 */
void hierarchy_level_set_rotation_x(u8* hierarchy, s32 level, s32 angle) {
    u8* node = hierarchy + 8;
    s32 index = 0;
    s32 limit = (s16)level;

    while (index != limit && node != 0) {
        node = (u8*)HOST(*(GuestPtr*)(node + 0x2C));
        index++;
    }

    while (node != 0) {
        *(s32*)(node + 0x14) = angle;
        node = (u8*)HOST(*(GuestPtr*)(node + 0x30));
    }
}

/* --- 0x801E7600: mask the flags of every node of a hierarchy level --- */

/*
 * Departure from the decomp: the nodes are the Ninja objects of model file data at their retail layout, so the
 * child and sibling links (+0x2C, +0x30) hold guest addresses (the POF0 relocation
 * model_chunk_apply_pof0 stores them so), read through HOST().
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * Descends (s16)depth levels through child (+0x2C) from the display root (model + 8),
 * stopping early at null, then sets the flags word (+0x00) of that node and of each
 * sibling (+0x30) to (flags & and_mask) | or_mask, as two stores.
 */

/*
 * Descends depth levels through child (+0x2C) from the display root, then
 * masks the flags word of that node and all its next (+0x30) siblings.
 */
void hierarchy_level_mask_flags(u8* hierarchy, s32 level, u32 and_mask, u32 or_mask) {
    u8* node = hierarchy + 8;
    s32 index = 0;
    s32 limit = (s16)level;

    while (index != limit && node != 0) {
        node = (u8*)HOST(*(GuestPtr*)(node + 0x2C));
        index++;
    }

    while (node != 0) {
        u32* flags = (u32*)node;
        *flags = *flags & and_mask;
        *flags = *flags | or_mask;
        node = (u8*)HOST(*(GuestPtr*)(node + 0x30));
    }
}
