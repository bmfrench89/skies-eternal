/*
 * owner_particles: the owner effect state task and its particles.
 */

#include "guest.h"
#include "vec3f.h"
#include "field_actor.h"

typedef unsigned char u8;

typedef signed short s16;
typedef signed int s32;
typedef unsigned int u32;
typedef float f32;
typedef signed char s8;

typedef struct DiscoveryParticleTaskVertex {
    u8 data[0x40];
} DiscoveryParticleTaskVertex;

typedef struct DiscoveryParticleTaskOwner {
    u8 pad_000[0x1C];
    f32 value_01C;
    u8 pad_020[0x30];
    f32 value_050;
    f32 value_054;
    f32 value_058;
    u8 pad_05C[0x10C];
    s16 mode_168;
    u8 pad_16A[0x16];
    s32 timer_180;
    u8 pad_184[0x84];
    s16 next_mode_208;
    u8 pad_20A[0x52];
    GuestPtr state_25C;
} DiscoveryParticleTaskOwner;

typedef struct DiscoveryParticleTaskState {
    u32 flags_00;
    s32 kind_04;
    s32 frame_08;
    s32 value_0C;
    s32 count_10;
    s32 value_14;
    s32 pass_18;
    GuestPtr vertices_1C;
    GuestPtr particles_20;
    s32 vertex_count_24;
    GuestPtr keys_28;
    u8 pad_2C[0xC];
    s32 value_38;
    s32 value_3C;
    GuestPtr owner_40;
    u8 pad_44[0x44];
} DiscoveryParticleTaskState;

typedef struct DiscoveryParticleTaskLink {
    u8 pad_00[0x8];
    GuestPtr owner_08;
} DiscoveryParticleTaskLink;

typedef struct DiscoveryParticleTaskTask {
    u8 pad_000[0x1D8];
    GuestPtr link_1D8;
} DiscoveryParticleTaskTask;

typedef struct DiscoveryParticleTaskWork {
    u8 pad_00[0x1C];
    GuestPtr buffer_1C; /* the effect state (discovery_card_start_particles) */
} DiscoveryParticleTaskWork;

typedef struct DiscoveryParticleTaskContext {
    u32 words[10];
} DiscoveryParticleTaskContext;

typedef struct Child { u8 pad[0x50]; float x,y,z; } Child;

typedef struct State {
    u32 flags;
    u8 pad04[0xC];
    int frame,age;
    u8 pad18[0x14];
    float x,y,z;
    int duration,decay;
    GuestPtr child; /* +0x40, the owner actor */
} State;

typedef struct DiscoveryStepChildScaleChild {
    unsigned char pad_00[0x50];
    f32 value_50;
    f32 value_54;
    f32 value_58;
} DiscoveryStepChildScaleChild;

typedef struct DiscoveryStepChildScaleState {
    u32 flags_00;
    unsigned char pad_04[4];
    s32 frame_08;
    unsigned char pad_0C[4];
    s32 count_10;
    unsigned char pad_14[0x14];
    GuestPtr resource_28;
    unsigned char pad_2C[0x14];
    GuestPtr child_40;
} DiscoveryStepChildScaleState;

typedef struct DiscoveryParticlesAngleWalkNode {
    u8 pad_00[0x0C];
    Vec3f scale_0C;
    u8 pad_18[0x2C - 0x18];
    s32 values_2C[9];
    u8 pad_50[0x58 - 0x50];
} DiscoveryParticlesAngleWalkNode;

typedef struct DiscoveryParticlesAngleWalkOwner {
    u8 pad_00[4];
    s32 mode_04;
    u8 pad_08[0x20 - 0x08];
    GuestPtr nodes_20;
    s32 count_24;
} DiscoveryParticlesAngleWalkOwner;

typedef struct DiscoveryParticlesBuildQuadsInput {
    Vec3f position;
    f32 speed_0C;
    f32 speed_10;
    f32 speed_14;
    u8 pad_18[0x20];
    s32 angle_38;
    u8 pad_3C[4];
    s32 angle_40;
    u8 pad_44[0x10];
    u32 color_54;
} DiscoveryParticlesBuildQuadsInput;

typedef struct DiscoveryParticlesBuildQuadsCorner {
    Vec3f position;
    u32 color;
} DiscoveryParticlesBuildQuadsCorner;

typedef struct DiscoveryParticlesBuildQuadsVertex {
    DiscoveryParticlesBuildQuadsCorner corners[4];
} DiscoveryParticlesBuildQuadsVertex;

typedef struct DiscoveryParticlesBuildQuadsState {
    u32 flags_00;
    s32 mode_04;
    u8 pad_08[0x10];
    s32 timer_18;
    GuestPtr vertices_1C;
    GuestPtr inputs_20;
    s32 count_24;
} DiscoveryParticlesBuildQuadsState;

typedef struct DiscoveryParticlesSeedInput {
    f32 x;
    f32 y;
    f32 z;
    f32 value_0C;
    f32 value_10;
    f32 value_14;
    f32 value_18;
    u32 color_1C;
    f32 value_20;
    f32 value_24;
    f32 value_28;
    u32 random_2C[3];
    u32 value_38;
    u32 color_3C;
    u32 value_40;
    u32 value_44;
    u32 value_48;
    u32 value_4C;
    f32 spread;
    u32 color_54;
} DiscoveryParticlesSeedInput;

typedef struct DiscoveryParticlesSeedVertex {
    f32 x0;
    f32 y0;
    f32 z0;
    u32 color0;
    f32 x1;
    f32 y1;
    f32 z1;
    u32 color1;
    f32 x2;
    f32 y2;
    f32 z2;
    u32 color2;
    f32 x3;
    f32 y3;
    f32 z3;
    u32 color3;
} DiscoveryParticlesSeedVertex;

typedef struct DiscoveryParticlesSeedState {
    u32 flags;
    s32 mode;
    u8 pad_08[0x14];
    GuestPtr vertices;
    GuestPtr inputs;
    s32 count;
} DiscoveryParticlesSeedState;

typedef struct DiscoveryParticlesRotateVertex {
    f32 x;
    f32 y;
    f32 z;
    u8 pad_0C[4];
} DiscoveryParticlesRotateVertex;

typedef struct DiscoveryParticlesRotateNode {
    f32 x;
    f32 y;
    f32 z;
    u8 pad_0C[0x20];
    s32 pitch_2C;
    s32 yaw_30;
    s32 roll_34;
    u8 pad_38[0x20];
} DiscoveryParticlesRotateNode;

typedef struct DiscoveryParticlesRotateMesh {
    u8 pad_00[0x1C];
    GuestPtr vertices_1C;
    GuestPtr nodes_20;
    s32 count_24;
} DiscoveryParticlesRotateMesh;

typedef struct BeamQuadBuildVertex {
    f32 x;
    f32 y;
    f32 z;
    u32 color;
} BeamQuadBuildVertex;

typedef struct BeamQuadBuildPalette {
    u32 colors[4];
} BeamQuadBuildPalette;

typedef struct DiscoveryParticlesMoveFadeParticle {
    f32 position_00[3];
    f32 acceleration_0C[3];
    f32 fade_18;
    f32 velocity_1C[3];
    s32 frame_28;
    unsigned char pad_2C[0x2C];
} DiscoveryParticlesMoveFadeParticle;

typedef struct DiscoveryParticlesMoveFadeState {
    u32 flags_00;
    unsigned char pad_04[0x14];
    s32 frame_18;
    GuestPtr vertices_1C;
    GuestPtr particles_20;
    u32 count_24;
} DiscoveryParticlesMoveFadeState;

typedef struct DiscoveryParticlesSegmentsParticle {
    f32 position_00[3];
    f32 acceleration_0C[3];
    f32 fade_18;
    f32 velocity_1C[3];
    s32 frame_28;
    u8 pad_2C[0x28];
    u8 rgba_54[4];
} DiscoveryParticlesSegmentsParticle;

typedef struct DiscoveryParticlesSegmentsState {
    u32 flags_00;
    u8 pad_04[0x14];
    s32 frame_18;
    GuestPtr vertices_1C;
    GuestPtr particles_20;
    s32 count_24;
} DiscoveryParticlesSegmentsState;

typedef struct DiscoveryParticlesSpawnInput {
    u8 pad_00[0x38];
    f32 position_38[3];
} DiscoveryParticlesSpawnInput;

typedef struct DiscoveryParticlesSpawnOutput {
    f32 position_00[3];
    f32 acceleration_0C[3];
    u8 pad_18[4];
    f32 velocity_1C[3];
    s32 frame_28;
    u8 pad_2C[0x28];
    u8 rgba_54[4];
} DiscoveryParticlesSpawnOutput;

typedef struct DiscoveryParticlesSpawnState {
    u32 flags_00;
    u8 pad_04[0x1C];
    GuestPtr output_20;
    s32 count_24;
    u8 pad_28[0x18];
    GuestPtr input_40;
} DiscoveryParticlesSpawnState;

typedef struct DiscoveryEffectPassState {
    u32 flags_00;
    unsigned char pad_04[0x14];
    s32 frame_18;
    GuestPtr list_1C;
    GuestPtr output_20;
    s32 count_24;
} DiscoveryEffectPassState;

typedef struct SbTama00RouteTaskTask {
    u8 pad_00[0x18]; u8 flags_18; u8 state_19; u8 pad_1A; u8 timer_1B;
    u8 pad_1C[0x24 - 0x1C]; FieldActor *owner_24;
} SbTama00RouteTaskTask;

typedef struct SbTama00RouteTaskSub { u8 pad_00[0x1A0]; u32 field_1A0; } SbTama00RouteTaskSub;

typedef struct SbTama00RouteTaskData {
    u32 flags_00; u8 pad_04[0x0C - 0x04]; s32 value_0C;
    u8 pad_10[0x5C - 0x10]; void *links_5C[5]; FieldActor *owner_70;
} SbTama00RouteTaskData;

_Static_assert(__builtin_offsetof(DiscoveryParticleTaskOwner, mode_168) == 0x168, "actor +0x168 keeps its retail offset");
_Static_assert(__builtin_offsetof(DiscoveryParticleTaskOwner, timer_180) == 0x180, "actor +0x180 keeps its retail offset");
_Static_assert(__builtin_offsetof(DiscoveryParticleTaskOwner, next_mode_208) == 0x208, "actor +0x208 keeps its retail offset");
_Static_assert(__builtin_offsetof(DiscoveryParticleTaskOwner, state_25C) == 0x25C, "actor per-kind slot is retail +0x25C");
_Static_assert(sizeof(DiscoveryParticleTaskOwner) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(sizeof(DiscoveryParticleTaskState) == 0x88, "the effect state is 0x88 retail bytes");
_Static_assert(__builtin_offsetof(DiscoveryParticleTaskState, owner_40) == 0x40, "the owner is retail +0x40");
_Static_assert(__builtin_offsetof(DiscoveryParticleTaskLink, owner_08) == 0x08, "script state target is retail +0x08");
_Static_assert(sizeof(DiscoveryParticleTaskLink) <= 0x320, "the script state is 0x320 bytes");
_Static_assert(__builtin_offsetof(DiscoveryParticleTaskTask, link_1D8) == 0x1D8, "actor script state slot is retail +0x1D8");
_Static_assert(sizeof(DiscoveryParticleTaskTask) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(SbTama00RouteTaskTask, flags_18) == 0x18, "task flags at +0x18 (task.h)");
_Static_assert(__builtin_offsetof(SbTama00RouteTaskTask, state_19) == 0x19, "task state at +0x19 (task.h)");
_Static_assert(__builtin_offsetof(SbTama00RouteTaskTask, owner_24) == 0x28, "task slot 0 is at host +0x28 (task.h)");
_Static_assert(__builtin_offsetof(SbTama00RouteTaskData, owner_70) == 0x88, "owner at host +0x88, as ship_shot_transition_task reads it");
_Static_assert(sizeof(SbTama00RouteTaskData) == 0x90, "the effect state is 0x90 host bytes");

extern const f32 discovery_particle_keys[5];
extern u8 discovery_step_knots_a[];
extern u8 discovery_step_knots_b[];
extern const BeamQuadBuildPalette beam_quad_colors;
extern const f32 discovery_particle_acceleration[3];
extern const f32 discovery_particle_axis[3];
extern const f32 discovery_particle_quad_offset[3];
extern const f32 discovery_particle_base[3];
extern u32 discovery_particle_color;

extern void bspline_value_1d(void *,int,int,float *,float);
extern int ship_shot_tama00_callback_true(void);
extern void ship_shot_transition_task(FieldActor *owner);
extern s32 script_actor_step(FieldActor *owner);
extern void script_handler_install(FieldActor *owner, s32 id, void *callback);
extern void actor_script_state_free(FieldActor *owner);
extern void actor_script_state_create(SbTama00RouteTaskTask *task);
extern void draw_context_pop(s32 value);
extern s32 draw_context_push(DiscoveryParticleTaskContext *context);
extern void draw_context_init_default(DiscoveryParticleTaskContext *context);
extern void arena_free_list0(void *resource);
extern void *arena_allocate_counted_list0(s32 heap, u32 size);
extern u32 fn_8025A1A4(f32 value);
extern s32 game_rand(void);
extern void primitive_end_coloured_strip_3d(void);
extern void primitive_draw_coloured_strip_3d(void *entry, s32 value);
extern void primitive_begin_coloured_strip_3d(s32 value);
extern f32 angle_cosine_16bit(s32 angle);
extern f32 angle_sine_16bit(s32 angle);
extern f32 math_signed_sqrt(double value);
extern void *memset(void *dst, int value, unsigned int size);

s32 discovery_particle_task(DiscoveryParticleTaskTask *task, DiscoveryParticleTaskWork *work);
void discovery_step_position(State *state);
void discovery_step_child_scale(DiscoveryStepChildScaleState *state);
void discovery_particles_angle_walk(DiscoveryParticlesAngleWalkOwner *owner);
void discovery_particles_build_quads(DiscoveryParticlesBuildQuadsState *state);
void discovery_particles_seed(DiscoveryParticlesSeedState *state);
void discovery_particles_rotate(DiscoveryParticlesRotateMesh *mesh);
void beam_quad_build(f32 alpha, const Vec3f *start, const Vec3f *end, BeamQuadBuildVertex *vertices, const BeamQuadBuildPalette *palette);
void discovery_particles_move_fade(DiscoveryParticlesMoveFadeState *state);
void discovery_particles_segments(DiscoveryParticlesSegmentsState *state);
void discovery_particles_spawn(DiscoveryParticlesSpawnState *state);
void discovery_effect_pass(DiscoveryEffectPassState *state);
void vec3_lerp_points(Vec3f *out, f32 t, Vec3f *start, Vec3f *end);
void sb_tama00_route_task(SbTama00RouteTaskTask *task);

/* --- 0x8011F000: discovery particle effect task --- */

/*
 * Departure from the decomp: the actors
 * (0x270-byte payloads) and the script state (actor +0x1D8, 0x320 bytes) keep their
 * retail layout, so the state slot, the state's target (+0x08, the owner) and the
 * owner's per-kind slot (+0x25C, the effect state block) hold guest addresses
 * (guest.h): read through HOST(), the block stored as GUEST(). The block itself and
 * the command's object keep the views the decomp declares. The owner is tested for
 * null before its +0x25C is read: retail reads address 0x25C there and then returns
 * 0, which the host cannot read.
 * The effect state itself (from the work block's +0x1C, src/game/include/effect_state.h)
 * keeps its retail 0x88-byte layout too: its arrays, key table and owner are guest
 * addresses. The decomp's host view put them at other offsets than the rest of the
 * family's, and the Pirate's Grave discovery crashed in discovery_particles_spawn.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * Mode 0 sets up the state block from the work buffer and falls into mode 1, which
 * runs the enabled passes (flags 1/2/4/8), draws the vertex list while flag 2 is set
 * (clearing it after 30 passes) and finishes after 35 frames once flags 1/2/4 are
 * clear: flag 0x80000000 moves the owner to mode 2 with its +0x50 triple set to 1.0.
 * Mode 2 returns 0; mode 0x100 counts down +0x180 and then enters the queued mode at
 * +0x208; any other mode resets to 0.
 */

/*
 * discovery_particle_task: runs the particle effect around a landmark while its discovery card is up.
 *
 * Game: the particles that play around a world-map landmark when it is discovered (the
 *   Pirate's Grave first), for the card's duration.
 * In: task, the actor running the command (script state +0x1D8, whose +0x08 is the owner;
 *   the owner's +0x25C holds the effect state); work, the request's work block (+0x1C, the
 *   0x88-byte effect state from discovery_card_start_particles/script_cmd_particle_request).
 * Out: 0 when there is no owner or in mode 2, else 1.
 * Side effects: sets up the state, runs the enabled passes (spawn discovery_particles_spawn, move
 *   discovery_particles_move_fade, colour discovery_particles_segments, rotate discovery_particles_rotate), draws the vertex list; when
 *   finished moves the owner to mode 2.
 * Confirmed: seen in the port and Dolphin from the same save; the Pirate's Grave crashed in
 *   the family until PR #71 (docs/game/world-map.md, "Discoveries"; the development notes,
 *   the discovery effect's 0x88-byte state).
 */
s32 discovery_particle_task(DiscoveryParticleTaskTask *task, DiscoveryParticleTaskWork *work)
{
    DiscoveryParticleTaskOwner *owner = (DiscoveryParticleTaskOwner *)HOST(((DiscoveryParticleTaskLink *)HOST(task->link_1D8))->owner_08);
    DiscoveryParticleTaskState *state;
    DiscoveryParticleTaskVertex *vertex;
    s32 count;
    s32 i;
    DiscoveryParticleTaskContext context;

    if (owner == 0) {
        return 0;
    }
    state = (DiscoveryParticleTaskState *)HOST(owner->state_25C);
    switch (owner->mode_168) {
    case 0: {
        DiscoveryParticleTaskState *fresh = (DiscoveryParticleTaskState *)HOST(work->buffer_1C);

        owner->state_25C = GUEST(fresh);
        fresh->flags_00 = 0x011E0105;
        fresh->kind_04 = 2;
        fresh->frame_08 = 0;
        fresh->value_0C = 0;
        fresh->count_10 = 0;
        fresh->value_14 = 0;
        fresh->pass_18 = 0;
        fresh->vertex_count_24 = 250;
        fresh->keys_28 = GUEST(discovery_particle_keys);
        fresh->value_38 = 8;
        fresh->value_3C = 0;
        fresh->owner_40 = GUEST(owner);
        owner->mode_168 = 1;
        owner->value_01C = 0.0f;
        state = fresh;
    }
    case 1:
        if (state == 0) {
            break;
        }
        state->frame_08++;
        if (state->flags_00 & 1) {
            discovery_effect_pass(state);
        }
        if (state->flags_00 & 2) {
            if (state->pass_18 != 0) {
                discovery_particles_angle_walk(state);
            } else {
                discovery_particles_seed(state);
            }
            discovery_particles_build_quads(state);
            if (state->flags_00 & 0x80000) {
                draw_context_init_default(&context);
                context.words[7] = 8;
                context.words[8] = 10;
                draw_context_push(&context);
            }
            count = state->vertex_count_24;
            vertex = (DiscoveryParticleTaskVertex *)HOST(state->vertices_1C);
            primitive_begin_coloured_strip_3d(1);
            for (i = 0; i < count; i++) {
                primitive_draw_coloured_strip_3d(vertex++, 4);
            }
            primitive_end_coloured_strip_3d();
            if (state->flags_00 & 0x80000) {
                draw_context_pop(0);
            }
            if (++state->pass_18 >= 30) {
                state->flags_00 &= 0xFFFFFFFD;
            }
        }
        if (state->flags_00 & 4) {
            discovery_step_child_scale(state);
        }
        if (state->flags_00 & 8) {
            discovery_step_position(state);
        }
        if (state->frame_08 >= 35 && (state->flags_00 & 7) == 0) {
            state->flags_00 = 0x80000000;
        }
        if (state->flags_00 & 0x80000000) {
            owner->mode_168 = 2;
            owner->value_050 = owner->value_054 = owner->value_058 = 1.0f;
        }
        break;
    case 2:
        return 0;
    case 0x100:
        if (--owner->timer_180 <= 0) {
            owner->mode_168 = owner->next_mode_208;
            owner->next_mode_208 = -1;
        }
        break;
    default:
        owner->mode_168 = 0;
        break;
    }
    return 1;
}

/* --- 0x8011F274: position step: samples two curves into the owner's +0x50 triple and its own +0x2C triple --- */

/*
 * Departure from the decomp: The discovery effect's 0x88-byte state (src/game/include/effect_state.h:
 * discovery_card_start_particles allocates it as the type-175 request's work record, discovery_particle_task runs it)
 * keeps its retail layout, so its vertex and particle arrays (+0x1C, +0x20), key table
 * (+0x28) and owner actor (+0x40) are guest addresses (guest.h), read through HOST().
 * The decomp's views declared them host pointers, at three different host layouts
 * across the family, and the first discovery on the world map (the Pirate's Grave)
 * crashed in discovery_particles_spawn reading its input through a null pointer.
 * Port rule: preserve retail ABI and data assumptions; decision 0008 (see
 * the development notes).
 *
 * Otherwise the decomp unit through its transforms, unchanged.
 */

void discovery_step_position(State *state) {
    float sample;
    float duration = state->duration;
    float progress = (float)state->frame / duration;
    float amplitude = 1.0f - (float)state->age / 20.0f;
    Child *child = (Child *)HOST(state->child);
    float horizontal,vertical;
    bspline_value_1d(discovery_step_knots_a,9,3,&sample,progress);
    sample *= amplitude;
    horizontal = 0.01f * (100.0f + sample);
    bspline_value_1d(discovery_step_knots_b,9,3,&sample,progress);
    sample *= amplitude;
    vertical = 0.01f * (100.0f + sample);
    child->x = horizontal;
    state->x = horizontal;
    child->y = vertical;
    state->y = vertical;
    child->z = horizontal;
    state->z = horizontal;
    if ((float)++state->frame >= duration) {
        state->frame = 0;
        state->duration = (int)(duration - (float)state->decay);
    }
    if (++state->age >= 20) state->flags &= ~8u;
}

/* --- 0x8011F44C: child scale step: samples the key table into the owner's +0x50 triple --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Departure from the decomp: The discovery effect's 0x88-byte state (src/game/include/effect_state.h:
 * discovery_card_start_particles allocates it as the type-175 request's work record, discovery_particle_task runs it)
 * keeps its retail layout, so its vertex and particle arrays (+0x1C, +0x20), key table
 * (+0x28) and owner actor (+0x40) are guest addresses (guest.h), read through HOST().
 * The decomp's views declared them host pointers, at three different host layouts
 * across the family, and the first discovery on the world map (the Pirate's Grave)
 * crashed in discovery_particles_spawn reading its input through a null pointer.
 * Port rule: preserve retail ABI and data assumptions; decision 0008 (see
 * the development notes).
 *
 * Otherwise the decomp unit through its transforms, unchanged.
 */

void discovery_step_child_scale(DiscoveryStepChildScaleState *state)
{
    DiscoveryStepChildScaleChild *child;
    f32 progress;
    f32 sample;
    f32 value;

    child = (DiscoveryStepChildScaleChild *)HOST(state->child_40);
    if (state->frame_08 < 0) {
        progress = 0.0f;
    } else {
        progress = (f32)state->count_10 / 15.0f;
        if ((state->flags_00 & 0x100) != 0) {
            bspline_value_1d(HOST(state->resource_28), 5, 3, &sample, progress);
            value = 0.8f * sample * 0.01f;
        } else {
            value = 0.0f;
        }
    }

    child->value_50 = value;
    child->value_54 = 0.5f * progress + value;
    child->value_58 = value;

    if (state->frame_08 >= 0) {
        if (++state->count_10 >= 15) {
            state->count_10 = 0;
            state->flags_00 |= 8;
            state->flags_00 &= ~0x4u;
        }
    }
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x8011F560: node pass: random angle walk over the particles, written to their scale --- */

/*
 * Departure from the decomp: The discovery effect's 0x88-byte state (src/game/include/effect_state.h:
 * discovery_card_start_particles allocates it as the type-175 request's work record, discovery_particle_task runs it)
 * keeps its retail layout, so its vertex and particle arrays (+0x1C, +0x20), key table
 * (+0x28) and owner actor (+0x40) are guest addresses (guest.h), read through HOST().
 * The decomp's views declared them host pointers, at three different host layouts
 * across the family, and the first discovery on the world map (the Pirate's Grave)
 * crashed in discovery_particles_spawn reading its input through a null pointer.
 * Port rule: preserve retail ABI and data assumptions; decision 0008 (see
 * the development notes).
 *
 * Otherwise the decomp unit through its transforms, unchanged.
 */

/* 0x58-byte particle node: values_2C[0..2] are the per-axis amplitudes written
   back by the mode switch, values_2C[3..8] are three (angle, angle) pairs that
   drift by a random step every update. */

#pragma STDC FP_CONTRACT ON /* skies: on */

void discovery_particles_angle_walk(DiscoveryParticlesAngleWalkOwner *owner)
{
    s32 sums[3];
    s32 *sum_base = sums;
    s32 count = owner->count_24;
    DiscoveryParticlesAngleWalkNode *node = (DiscoveryParticlesAngleWalkNode *)HOST(owner->nodes_20);
    s32 *values;
    const f32 *axis = discovery_particle_axis;
    s32 *value;
    s32 *sum;
    s32 j;
    s32 i;
    s32 amount;
    f32 *dst;
    f32 total;
    f32 wave;
    f32 cosine;

    do {
        sums[0] = 0;
        sums[1] = 0;
        sums[2] = 0;
        total = 0.0f;
        values = node->values_2C;
        for (i = 3; i < 9; i++) {
            values[i] += 910.0f * ((1.0f / 32768.0f) * (f32)game_rand());
        }
        for (j = 0, value = values, sum = sum_base; j < 3; j++, value += 2, sum++) {
            cosine = angle_cosine_16bit(value[3]);
            wave = cosine + angle_sine_16bit(value[4]);
            amount = (65536.0f / 360.0f) * (2.0f + wave);
            if (amount < 0) {
                amount = (s32)(0U - (u32)amount);
            }
            *sum += amount;
            if (wave < 0.0f) {
                wave = -wave;
            }
            total += wave;
        }
        switch (owner->mode_04) {
        case 0:
            sums[0] *= 5.0f;
            values[0] = sums[0];
            sums[1] *= 5.0f;
            values[1] = sums[1];
            sums[2] *= 5.0f;
            values[2] = sums[2];
            total = 2.8f * total + 1.0f;
            break;
        case 1:
            sums[0] *= 3;
            values[0] = sums[0];
            sums[1] *= 3;
            values[1] = sums[1];
            sums[2] *= 3;
            values[2] = sums[2];
            total = 1.8f * total + 0.2f;
            break;
        case 2:
            sums[0] *= 2;
            values[0] = sums[0];
            sums[1] *= 2;
            values[1] = sums[1];
            sums[2] *= 2;
            values[2] = sums[2];
            total += 0.1f;
            break;
        }
        /* Walk the constant axis and rewind it, as accepted discovery_particles_spawn does:
           retail keeps the pointer's net zero step as addi r26,r26,0. */
        dst = &node->scale_0C.x;
        *dst++ = total * *axis++;
        *dst++ = total * *axis++;
        *dst++ = total * *axis++;
        axis -= 3;
        node++;
    } while (--count != 0);
}

#pragma STDC FP_CONTRACT DEFAULT /* skies: reset */

/* --- 0x8011F8A8: vertex build: the particles' quads into the vertex array --- */

/*
 * Departure from the decomp: The discovery effect's 0x88-byte state (src/game/include/effect_state.h:
 * discovery_card_start_particles allocates it as the type-175 request's work record, discovery_particle_task runs it)
 * keeps its retail layout, so its vertex and particle arrays (+0x1C, +0x20), key table
 * (+0x28) and owner actor (+0x40) are guest addresses (guest.h), read through HOST().
 * The decomp's views declared them host pointers, at three different host layouts
 * across the family, and the first discovery on the world map (the Pirate's Grave)
 * crashed in discovery_particles_spawn reading its input through a null pointer.
 * Port rule: preserve retail ABI and data assumptions; decision 0008 (see
 * the development notes).
 *
 * Otherwise the decomp unit through its transforms, unchanged.
 */

#pragma STDC FP_CONTRACT ON /* skies: on */

static inline u32 discovery_particles_build_quads_fade(DiscoveryParticlesBuildQuadsState *state, const u32 *source) {
    f32 factor;
    u32 color;
    u32 alpha;

    if (state->timer_18 < 15) {
        factor = (f32)state->timer_18 / 15.0f;
    } else {
        factor = 1.0f - (f32)(state->timer_18 - 15) / 15.0f;
    }
    color = *source;
    alpha = fn_8025A1A4(factor * (f32)(color >> 24)) << 24;
    return alpha | (color & 0x00FFFFFF);
}

void discovery_particles_build_quads(DiscoveryParticlesBuildQuadsState *state) {
    s32 count;
    DiscoveryParticlesBuildQuadsInput *input;
    DiscoveryParticlesBuildQuadsVertex *current;
    DiscoveryParticlesBuildQuadsVertex *vertex;
    const f32 *offset;
    u32 color;
    f32 ten;
    double tenth;
    f32 step;
    f32 vx;
    f32 vz;
    f32 vy;
    f32 s;
    f32 c;

    offset = discovery_particle_quad_offset;
    count = state->count_24;
    input = (DiscoveryParticlesBuildQuadsInput *)HOST(state->inputs_20);
    vertex = (DiscoveryParticlesBuildQuadsVertex *)HOST(state->vertices_1C);
    tenth = 0.1;
    ten = 10.0f;
    step = 1.0f / 60.0f;
    do {
        current = vertex;
        vertex++;
        vx = input->speed_0C * step;
        vz = -input->speed_10 * step;
        vy = input->speed_14 * step;
        s = angle_cosine_16bit(input->angle_38);
        c = angle_cosine_16bit(input->angle_40);
        switch (state->mode_04) {
        case 0:
            vx += s;
            vy += c;
            break;
        case 1:
        case 2:
            vy += c;
            vx += 3.0f * s;
            break;
        }
        if (state->flags_00 & 0x01000000) {
            color = discovery_particles_build_quads_fade(state, &input->color_54);
        } else {
            color = discovery_particles_build_quads_fade(state, &discovery_particle_color);
        }
        vx *= tenth;
        vy *= tenth;
        vz *= ten;
        vx += *offset++;
        vz += *offset++;
        vy += *offset++;
        offset -= 3;
        input->position.x += vx;
        input->position.y += vz;
        input->position.z += vy;
        input++;
        current->corners[0].position.x += vx;
        current->corners[0].position.y += vz;
        current->corners[0].position.z += vy;
        current->corners[0].color = color;
        current->corners[1].position.x += vx;
        current->corners[1].position.y += vz;
        current->corners[1].position.z += vy;
        current->corners[1].color = color;
        current->corners[2].position.x += vx;
        current->corners[2].position.y += vz;
        current->corners[2].position.z += vy;
        current->corners[2].color = color;
        current->corners[3].position.x += vx;
        current->corners[3].position.y += vz;
        current->corners[3].position.z += vy;
        current->corners[3].color = color;
    } while (--count != 0);
    discovery_particles_rotate(state);
}

#pragma STDC FP_CONTRACT DEFAULT /* skies: reset */

/* --- 0x8011FC10: seed the discovery effect's particles --- */


/*
 * Departure from the decomp: the particle
 * colour is a packed 0xAARRGGBB word (discovery_particles_build_quads takes the alpha as color >> 24 and
 * the colour as color & 0xFFFFFF). Retail wrote it through its bytes in memory order,
 * which on the big-endian console is alpha, red, green, blue: byte 0 cleared the
 * alpha, and with flag 0x01000000 (which discovery_particle_task sets) the four random draws gave
 * an alpha of 0x80..0xFE, then red, green and blue. On the little-endian host the
 * bytes ran the other way, so the particles drew with a blue of 0x80..0xFE and a
 * random alpha down to 0. The channels are named by significance instead, and the
 * random draws keep their order.
 * The discovery effect's 0x88-byte state keeps its retail layout (overrides/
 * effect_state.h), so its vertex and particle arrays at +0x1C and +0x20 are guest
 * addresses (guest.h), read through HOST(); the host pointers moved them and the
 * Pirate's Grave discovery crashed in the family (discovery_particles_spawn).
 * Port rule: preserve retail ABI and data assumptions (Endianness and serialized
 * data; see the development notes).
 *
 * For each of the state's particles: with flag 0x01000000 draws a colour (alpha, red,
 * green, blue) into the input's +0x54; places the quad's four corners at the input's
 * position plus or minus half a random spread (2 - rand / 32768, kept at +0x50), with
 * the colour less its alpha; draws three random words into +0x2C; clears +0x0C..+0x18.
 * Then hands the batch to discovery_particles_rotate.
 */

/*
 * discovery_particles_seed: seeds a particle quad batch with random colours and spreads.
 *
 * Game: the particles of the discovery effect around a landmark while the discovery card is
 *   up (discovery_particle_task's family; docs/game/world-map.md).
 * In: the discovery effect's 0x88-byte state (vertex array +0x1C, particle inputs +0x20,
 *   count).
 * Out: nothing.
 * Side effects: per particle, with flag 0x01000000 draws a random colour into +0x54 (alpha
 *   0x80..0xFE); sets the quad corners from a random spread (+0x50); three random words into
 *   +0x2C; clears +0x0C..+0x18; then discovery_particles_rotate. Draws from rand, so it moves the RNG.
 * Confirmed: the particles drew bluish and sometimes invisible until the colour was packed by
 *   significance (byte-order sweep, the development notes, bug 4); the Pirate's
 *   Grave discovery played through in the port and in Dolphin after the state's layout fix
 *   (PR #71; the development notes).
 */
void discovery_particles_seed(DiscoveryParticlesSeedState *state)
{
    s32 i;
    DiscoveryParticlesSeedInput *input;
    DiscoveryParticlesSeedVertex *current;
    DiscoveryParticlesSeedVertex *vertex;
    u32 *randomValues;
    s32 j;
    s32 randomNumber;
    u32 color;
    f32 zero;
    double half;
    f32 two;
    f32 scale;
    f32 randomScale;
    f32 x;
    f32 y;
    f32 z;
    f32 spread;

    color = discovery_particle_color & 0x00FFFFFF; /* skies: retail cleared byte 0, the alpha */
    i = state->count;
    vertex = (DiscoveryParticlesSeedVertex *)HOST(state->vertices);
    input = (DiscoveryParticlesSeedInput *)HOST(state->inputs);
    half = 0.5;
    zero = 0.0f;
    scale = 3.0517578125e-05f;
    two = 2.0f;

    do {
        current = vertex;
        ++vertex;
        if ((state->flags & 0x01000000) != 0) {
            /* skies: retail's bytes 0..3, drawn in that order, are alpha, red,
             * green and blue */
            u32 alpha = (u8)((game_rand() % 0x7F) + 0x80);
            u32 red = (u8)game_rand();
            u32 green = (u8)game_rand();
            u32 blue = (u8)game_rand();
            color = alpha << 24 | red << 16 | green << 8 | blue;
            input->color_54 = color;
            color &= 0x00FFFFFF;
        }

        x = input->x;
        y = input->y;
        z = input->z;
        randomNumber = game_rand();
        randomValues = (u32 *)input;
        j = 0;
        randomScale = (f32)randomNumber;
        randomScale = scale * randomScale;
        input->spread = two - randomScale;
        spread = (f32)(half * input->spread);

        current->x0 = x - spread;
        current->y0 = y;
        current->z0 = z - spread;
        current->color0 = color;
        current->x1 = x - spread;
        current->y1 = y;
        current->z1 = z + spread;
        current->color1 = color;
        current->x2 = x + spread;
        current->y2 = y;
        current->z2 = z - spread;
        current->color2 = color;
        current->x3 = x + spread;
        current->y3 = y;
        current->z3 = z + spread;
        current->color3 = color;

        do {
            randomValues[11] = game_rand();
            ++j;
            ++randomValues;
        } while (j < 3);

        input->value_0C = zero;
        --i;
        input->value_10 = zero;
        input->value_14 = zero;
        input->value_18 = zero;
        ++input;
    } while (i != 0);

    discovery_particles_rotate(state);
}

/* --- 0x8011FE2C: discovery particles: rotate quads --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Departure from the decomp: the discovery effect's 0x88-byte state keeps its
 * retail layout (src/game/include/effect_state.h), so its vertex and particle arrays (+0x1C,
 * +0x20) are guest addresses (guest.h), read through HOST(); the decomp's host
 * pointers read the two words as one (a fault at the retail address 0x802B322C after
 * the Pirate's Grave discovery).
 * Port rule: preserve retail ABI and data assumptions; decision 0008 (see
 * the development notes).
 *
 * Otherwise the decomp unit, unchanged.
 */

/*
 * discovery_particles_rotate: turns each discovery particle's quad by the particle's angles.
 *
 * Game: one pass of the landmark discovery's particle effect.
 * In: mesh, the 0x88-byte effect state (vertex array +0x1C, particle array +0x20).
 * Out: nothing.
 * Side effects: rewrites each particle's quad vertices rotated about its centre.
 * Confirmed: faulted at the retail address 0x802B322C after the Pirate's Grave discovery
 *   until PR #71 (the development notes; docs/game/world-map.md, "Discoveries").
 */
void discovery_particles_rotate(DiscoveryParticlesRotateMesh *mesh)
{
    s32 count;
    DiscoveryParticlesRotateVertex *vertex;
    DiscoveryParticlesRotateNode *node;
    f32 sa;
    f32 ca;
    f32 sb;
    f32 cb;
    f32 sc;
    f32 cc;
    f32 dx;
    f32 px;
    f32 py;
    f32 pz;
    f32 dy;
    f32 dz;
    f32 x1;
    f32 y2;
    f32 z2;
    f32 x3;
    f32 y3;
    f32 z1;
    s32 i;
    DiscoveryParticlesRotateVertex *v;

    count = mesh->count_24;
    vertex = (DiscoveryParticlesRotateVertex *)HOST(mesh->vertices_1C);
    node = (DiscoveryParticlesRotateNode *)HOST(mesh->nodes_20);
    do {
        sa = angle_sine_16bit(node->pitch_2C);
        ca = angle_cosine_16bit(node->pitch_2C);
        sb = angle_sine_16bit(node->yaw_30);
        cb = angle_cosine_16bit(node->yaw_30);
        sc = angle_sine_16bit(node->roll_34);
        cc = angle_cosine_16bit(node->roll_34);
        px = node->x;
        py = node->y;
        pz = node->z;
        v = vertex;
        vertex += 4;
        for (i = 0; i < 4; i++) {
            dx = v[i].x - px;
            dy = v[i].y - py;
            dz = v[i].z - pz;
            x1 = dz * sb + dx * cb;
            z1 = dz * cb - dx * sb;
            y2 = dy * ca - z1 * sa;
            z2 = dy * sa + z1 * ca;
            x3 = x1 * cc - y2 * sc;
            y3 = x1 * sc + y2 * cc;
            v[i].z = pz + z2;
            v[i].x = px + x3;
            v[i].y = py + y3;
        }
        node++;
    } while (--count != 0);
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x8011FFF0: build the quad of a beam between two points --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */

/*
 * beam_quad_build: build the quad of a beam between two points.
 *
 * Game: two vertices 0.04 either side of the start and two 0.6 either side of the end, offset
 *   along a fixed twist of the beam's direction; colours from the palette (or the default) with
 *   alpha scaled.
 * In: alpha, start, end, four vertices, palette or 0.
 * Out: none.
 * Side effects: writes the vertices.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void beam_quad_build(f32 alpha, const Vec3f *start, const Vec3f *end, BeamQuadBuildVertex *vertices, const BeamQuadBuildPalette *palette)
{
    BeamQuadBuildPalette colors;
    f32 dx;
    f32 dy;
    f32 dz;
    f32 start_x;
    f32 end_x;
    f32 start_y;
    f32 end_y;
    f32 start_z;
    f32 end_z;
    f32 scale;
    f32 length;
    u32 color;
    const u32 *palette_colors;

    if (palette != 0) {
        palette_colors = &colors.colors[3];
        colors.colors[0] = palette->colors[0];
        colors.colors[1] = palette->colors[0];
        colors.colors[2] = palette->colors[0];
        colors.colors[3] = palette->colors[0];
    } else {
        palette_colors = &colors.colors[3];
        colors = beam_quad_colors;
    }
    if (alpha < 0.0f) {
        alpha = 0.0f;
    }
    start_y = start->y;
    end_y = end->y;
    start_x = start->x;
    dy = start_y - end_y;
    end_x = end->x;
    start_z = start->z;
    dx = start_x - end_x;
    end_z = end->z;
    dz = start_z - end_z;
    length = dx * dx + dy * dy + dz * dz;
    scale = 0.0f;
    if (length) {
        scale = 1.0f / math_signed_sqrt(length);
    }
    scale = 0.04f * scale;
    dx *= scale;
    dy *= scale;
    dz *= scale;
    color = palette_colors[-3];
    color = (color & 0x00FFFFFF) | (fn_8025A1A4(alpha * (f32)(color >> 24)) << 24);
    vertices[0].x = start_x + dx;
    vertices[0].y = start_y - dy;
    vertices[0].z = start_z + dz;
    vertices[0].color = color;
    color = palette_colors[-2];
    color = (color & 0x00FFFFFF) | (fn_8025A1A4(alpha * (f32)(color >> 24)) << 24);
    vertices[1].x = start_x - dx;
    vertices[1].y = start_y + dy;
    vertices[1].z = start_z - dz;
    vertices[1].color = color;
    dx *= 15.0f;
    dy *= 15.0f;
    dz *= 15.0f;
    color = palette_colors[-1];
    color = (color & 0x00FFFFFF) | (fn_8025A1A4(alpha * (f32)(color >> 24)) << 24);
    vertices[2].x = end_x + dx;
    vertices[2].y = end_y - dy;
    vertices[2].z = end_z + dz;
    vertices[2].color = color;
    color = palette_colors[0];
    color = (color & 0x00FFFFFF) | (fn_8025A1A4(alpha * (f32)(color >> 24)) << 24);
    vertices[3].x = end_x - dx;
    vertices[3].y = end_y + dy;
    vertices[3].z = end_z - dz;
    vertices[3].color = color;
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x801202C4: discovery particles: move and fade --- */

/*
 * Departure from the decomp: The discovery effect's 0x88-byte state (src/game/include/effect_state.h:
 * discovery_card_start_particles allocates it as the type-175 request's work record, discovery_particle_task runs it)
 * keeps its retail layout, so its vertex and particle arrays (+0x1C, +0x20), key table
 * (+0x28) and owner actor (+0x40) are guest addresses (guest.h), read through HOST().
 * The decomp's views declared them host pointers, at three different host layouts
 * across the family, and the first discovery on the world map (the Pirate's Grave)
 * crashed in discovery_particles_spawn reading its input through a null pointer.
 * Port rule: preserve retail ABI and data assumptions; decision 0008 (see
 * the development notes).
 *
 * Otherwise the decomp unit through its transforms, unchanged.
 */

#pragma STDC FP_CONTRACT ON /* skies: on */

/* Velocity component truncated to whole units and scaled by the remaining
   fade: amount * (1 - fraction), written as -amount * fraction + amount. */
static inline f32 faded_velocity(f32 velocity, f32 fraction)
{
    s32 amount = (s32)velocity;
    return (f32)(-amount) * fraction + (f32)amount;
}

/*
 * discovery_particles_move_fade: moves and fades the discovery particles.
 *
 * Game: one pass of the landmark discovery's particle effect: the particles drift by their
 *   velocity and fade after their start frame.
 * In: state, the 0x88-byte effect state (vertex and particle arrays, key table, owner).
 * Out: nothing.
 * Side effects: updates each particle's position and fade.
 * Confirmed: seen in the port since PR #71 (docs/game/world-map.md, "Discoveries").
 */
void discovery_particles_move_fade(DiscoveryParticlesMoveFadeState *state)
{
    u32 count;
    DiscoveryParticlesMoveFadeParticle *particle;
    f32 fraction;
    s32 start;
    f32 *position;
    f32 *velocity;

    particle = (DiscoveryParticlesMoveFadeParticle *)HOST(state->particles_20);
    count = state->count_24;
    if (state->flags_00 & 0x40000) {
        do {
            start = particle->frame_28;
            if (state->frame_18 < start) {
                particle->fade_18 = 0.0f;
                ++particle;
                continue;
            }
            fraction = (f32)(state->frame_18 - start) / (f32)(15 - start);
            particle->fade_18 = fraction;
            /* Walk position and velocity together, as the sibling particle
               updaters discovery_particles_segments and discovery_particles_spawn do. */
            position = particle->position_00;
            velocity = particle->velocity_1C;
            *position++ += faded_velocity(*velocity++, fraction);
            *position++ += faded_velocity(*velocity++, fraction);
            *position++ += faded_velocity(*velocity++, fraction);
            ++particle;
        } while (--count);
    } else {
        do {
            if (state->frame_18 < particle->frame_28) {
                ++particle;
                continue;
            }
            position = particle->position_00;
            velocity = particle->velocity_1C;
            *position++ += *velocity++;
            *position++ += *velocity++;
            *position++ += *velocity++;
            ++particle;
        } while (--count);
    }
}

#pragma STDC FP_CONTRACT DEFAULT /* skies: reset */

/* --- 0x8012048C: discovery particles: coloured segments --- */

/*
 * Departure from the decomp: The discovery effect's 0x88-byte state (src/game/include/effect_state.h:
 * discovery_card_start_particles allocates it as the type-175 request's work record, discovery_particle_task runs it)
 * keeps its retail layout, so its vertex and particle arrays (+0x1C, +0x20), key table
 * (+0x28) and owner actor (+0x40) are guest addresses (guest.h), read through HOST().
 * The decomp's views declared them host pointers, at three different host layouts
 * across the family, and the first discovery on the world map (the Pirate's Grave)
 * crashed in discovery_particles_spawn reading its input through a null pointer.
 * Port rule: preserve retail ABI and data assumptions; decision 0008 (see
 * the development notes).
 *
 * Otherwise the decomp unit through its transforms, unchanged.
 */

#pragma STDC FP_CONTRACT ON /* skies: on */

/*
 * discovery_particles_segments: writes the discovery particles as coloured segments.
 *
 * Game: one pass of the landmark discovery's particle effect: what the particles look like.
 * In: state, the 0x88-byte effect state (vertex and particle arrays, key table, owner).
 * Out: nothing.
 * Side effects: writes a coloured segment per particle into the vertex array.
 * Confirmed: seen in the port since PR #71 (docs/game/world-map.md, "Discoveries").
 */
void discovery_particles_segments(DiscoveryParticlesSegmentsState *state)
{
    s32 count = state->count_24;
    DiscoveryParticlesSegmentsParticle *particle = (DiscoveryParticlesSegmentsParticle *)HOST(state->particles_20);
    BeamQuadBuildVertex *vertices = (BeamQuadBuildVertex *)HOST(state->vertices_1C);
    f32 end[3];
    u32 flags;
    s32 delta;
    s32 distance;
    f32 alpha;
    const BeamQuadBuildPalette *palette;
    f32 *position;
    f32 *velocity;
    f32 *dst;

    do {
        flags = state->flags_00;
        if (flags & 0x100000) {
            distance = state->frame_18 - 14;
            delta = distance;
            if (distance < 0) {
                delta = -distance;
            }
            if (delta <= 10) {
                alpha = (f32)delta / 10.0f;
            } else {
                alpha = 1.0f;
            }
        } else {
            alpha = 1.0f - particle->fade_18;
        }
        if (flags & 0x1000000) {
            palette = (const BeamQuadBuildPalette *)particle->rgba_54;
        } else {
            palette = 0;
        }
        /* Walk position and velocity into the segment end point, then rewind
           both: retail keeps the walked ends (addi r3,+0xC / addi r7,+0x28 in
           both arms) and rewinds with subi r3,r3,0xC / -0xC(r7) displacements,
           the same walk-and-rewind idiom as the sibling discovery_particles_spawn. */
        position = particle->position_00;
        velocity = particle->velocity_1C;
        dst = end;
        if (flags & 2) {
            *dst++ = *velocity++ * 5.0f + *position++;
            *dst++ = *velocity++ * 5.0f + *position++;
            *dst++ = *velocity++ * 5.0f + *position++;
        } else {
            *dst++ = *position++ + *velocity++;
            *dst++ = *position++ + *velocity++;
            *dst++ = *position++ + *velocity++;
        }
        position -= 3;
        velocity -= 3;
        velocity[0] += particle->acceleration_0C[0];
        velocity[1] += particle->acceleration_0C[1];
        velocity[2] += particle->acceleration_0C[2];
        beam_quad_build(alpha, (Vec3f *)position, (Vec3f *)end, vertices, palette);
        vertices += 4;
        particle++;
    } while (--count != 0);
}

#pragma STDC FP_CONTRACT DEFAULT /* skies: reset */

/* --- 0x8012061C: discovery particles: spawn --- */

/*
 * Departure from the decomp: The discovery effect's 0x88-byte state (src/game/include/effect_state.h:
 * discovery_card_start_particles allocates it as the type-175 request's work record, discovery_particle_task runs it)
 * keeps its retail layout, so its vertex and particle arrays (+0x1C, +0x20), key table
 * (+0x28) and owner actor (+0x40) are guest addresses (guest.h), read through HOST().
 * The decomp's views declared them host pointers, at three different host layouts
 * across the family, and the first discovery on the world map (the Pirate's Grave)
 * crashed in discovery_particles_spawn reading its input through a null pointer.
 * Port rule: preserve retail ABI and data assumptions; decision 0008 (see
 * the development notes).
 *
 * Otherwise the decomp unit through its transforms, unchanged.
 */

#pragma STDC FP_CONTRACT ON /* skies: on */

/*
 * discovery_particles_spawn: spawns the discovery particles at the landmark's owner.
 *
 * Game: the start of the landmark discovery's particle effect.
 * In: state, the 0x88-byte effect state (owner actor +0x40, particle array +0x20).
 * Out: nothing.
 * Side effects: places every particle at the owner's position with a random velocity.
 * Confirmed: the Pirate's Grave discovery crashed here (owner read at a host offset) until
 *   PR #71 (the development notes; docs/game/world-map.md, "Discoveries").
 */
void discovery_particles_spawn(DiscoveryParticlesSpawnState *state)
{
    s32 count = state->count_24;
    f32 *position = ((DiscoveryParticlesSpawnInput *)HOST(state->input_40))->position_38;
    const f32 *acceleration = discovery_particle_acceleration;
    DiscoveryParticlesSpawnOutput *output = (DiscoveryParticlesSpawnOutput *)HOST(state->output_20);
    f32 max = 5.0f;
    f32 inverse;
    f32 x, y, z;
    f32 base_x = discovery_particle_base[0];
    f32 base_y = discovery_particle_base[1];
    f32 base_z = discovery_particle_base[2];
    f32 spread = (f32)(0.5 * max);
    f32 length, magnitude;
    f32 *dst;

    do {
        /* Walk the source vector and rewind it: retail keeps the pointer's
           net zero step as addi r29,r29,0 (and addi r28,r28,0 below). */
        dst = output->position_00;
        *dst++ = *position++;
        *dst++ = *position++;
        *dst++ = *position++;
        position -= 3;

        x = max * (3.0517578125e-05f * (f32)game_rand()) - spread;
        y = max * (3.0517578125e-05f * (f32)game_rand()) - spread;
        z = max * (3.0517578125e-05f * (f32)game_rand()) - spread;

        length = math_signed_sqrt((z * z) + ((x * x) + (y * y)));
        if (length) {
            inverse = 1.0f / length;
        } else {
            inverse = 1.0f;
        }

        if ((state->flags_00 & 0x10000) != 0) {
            magnitude = 5.0f * inverse;
        } else {
            magnitude = inverse * (5.0f * (3.0517578125e-05f * (f32)game_rand()));
        }

        output->velocity_1C[0] = magnitude * x + base_x;
        output->velocity_1C[1] = magnitude * y + base_y;
        output->velocity_1C[2] = magnitude * z + base_z;

        if ((state->flags_00 & 0x20000) != 0) {
            output->frame_28 = 0;
        } else {
            output->frame_28 = game_rand() % 15;
            if (output->frame_28 < 0) {
                output->frame_28 = 0;
            }
        }

        dst = output->acceleration_0C;
        *dst++ = *acceleration++;
        *dst++ = *acceleration++;
        *dst++ = *acceleration++;
        acceleration -= 3;

        if ((state->flags_00 & 0x1000000) != 0) {
            output->rgba_54[0] = (u8)(game_rand() % 127 + 128);
            output->rgba_54[1] = (u8)game_rand();
            output->rgba_54[2] = (u8)game_rand();
            output->rgba_54[3] = (u8)game_rand();
        }

        output++;
    } while (--count != 0);
}

#pragma STDC FP_CONTRACT DEFAULT /* skies: reset */

/* --- 0x8012092C: discovery effect pass --- */

/*
 * Departure from the decomp: the render-state record on its stack is the
 * 0x28 bytes draw_context_fill_defaults fills (via draw_context_init_default; flags, identifier, a word, four floats
 * and three words up to +0x24), where the decomp declared nine words, so draw_context_fill_defaults's
 * last store went past it. On the console the store lands in the caller's frame
 * padding; draw_context_push then reads the tenth word. Found by scanning every call of
 * draw_context_init_default/draw_context_fill_defaults for the size of the record passed (as menu_save_field_view).
 * The discovery effect's 0x88-byte state keeps its retail layout (overrides/
 * effect_state.h), so its vertex and particle arrays at +0x1C and +0x20 are guest
 * addresses (guest.h), read through HOST(); the host pointers moved them and the
 * Pirate's Grave discovery crashed in the family (discovery_particles_spawn).
 * porting rules: "Retail bugs the port must handle".
 *
 * Otherwise the decomp unit unchanged.
 */

/*
 * discovery_effect_pass: a discovery effect pass: advances its child animation state.
 *
 * Game: one of the passes of the discovery effect (run by discovery_particle_task) that plays when a
 *   discovery such as the Pirate's Grave is found.
 * In: state (the 0x88-byte discovery effect state, retail layout; vertex and particle arrays at
 *   +0x1C/+0x20).
 * Out: nothing.
 * Side effects: refreshes the output records, brackets flagged render work with a render-state
 *   record, processes each +0x40 entry and advances the frame counter (at 15 sets the completion
 *   bit).
 * Confirmed: its stack render-state record was 0x24 bytes where draw_context_fill_defaults fills 0x28 (PR #70,
 *   the development notes "Scan every caller"); the effect state's layout was fixed when the
 *   Pirate's Grave discovery crashed in this family (PR #71, "Play the game to find crashes").
 */
void discovery_effect_pass(DiscoveryEffectPassState *state)
{
    void *entry;
    void *current;
    s32 count;
    s32 i;
    s32 frame;
    DiscoveryParticleTaskContext context;

    if (state->frame_18 != 0) {
        discovery_particles_move_fade(state);
    } else {
        discovery_particles_spawn(state);
    }
    discovery_particles_segments(state);

    if ((state->flags_00 & 0x80000) != 0) {
        draw_context_init_default(&context);
        context.words[7] = 8;
        context.words[8] = 10;
        draw_context_push(&context);
    }

    count = state->count_24;
    entry = HOST(state->list_1C);
    primitive_begin_coloured_strip_3d(1);
    for (i = 0; i < count; i++) {
        current = entry;
        entry = (unsigned char *)entry + 0x40;
        primitive_draw_coloured_strip_3d(current, 4);
    }
    primitive_end_coloured_strip_3d();

    if ((state->flags_00 & 0x80000) != 0) {
        draw_context_pop(0);
    }

    frame = state->frame_18 + 1;
    state->frame_18 = frame;
    if (frame >= 15) {
        state->flags_00 |= 2;
        state->flags_00 &= ~0x40001u;
        discovery_particles_move_fade(state);
        discovery_particles_segments(state);
        state->frame_18 = 0;
    }
}

/* --- 0x80120A50: vec3 lerp --- */

/* Vec3 lerp: out = start + (end - start) * t, one fused multiply-add per
   component (z, y, x). All inputs are read first, so out may alias an input. */
#pragma STDC FP_CONTRACT ON /* skies: on */
void vec3_lerp_points(Vec3f *out, f32 t, Vec3f *start, Vec3f *end) {
    f32 start_z = start->z;
    f32 end_z = end->z;
    f32 start_x = start->x;
    f32 start_y = start->y;
    f32 end_y = end->y;
    f32 end_x = end->x;

    out->z = start_z + (end_z - start_z) * t;
    out->y = start_y + (end_y - start_y) * t;
    out->x = start_x + (end_x - start_x) * t;
}
#pragma STDC FP_CONTRACT DEFAULT /* skies: reset */

/* --- 0x80120A90: "sb_tama00" route task callback --- */

/*
 * Departure from the decomp: the
 * task's actor (its 0x270-byte payload, task slot 0 at host +0x28 as task.h has it)
 * keeps its retail layout: its script state (+0x1D8) and effect state (+0x25C) slots
 * are guest addresses. The effect state (retail 0x7C bytes) is private to this unit,
 * ship_shot_transition_task and ship_cannon_effect_route_setup, which agree on its host layout: five host pointers
 * from +0x5C (host +0x60..+0x87) and the owner after them at host +0x88, 0x90 bytes.
 * So it is allocated and cleared at sizeof instead of 0x7C, and its owner is stored
 * at host +0x88 where ship_shot_transition_task reads it (the decomp's +0x70 would land on
 * ship_cannon_effect_route_setup's target pointer).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008, Decision 0009 (task header and actor layout) and Decision 0010
 * (private payloads).
 *
 * State 0 marks the actor busy, allocates and clears the effect state,
 * creates the script state (actor_script_state_create) and installs ship_shot_tama00_callback_true for slot 0 and slot
 * 13. State 1 runs the script, clears the effect state on a +0x1FB request and on a
 * +0x1EC trigger starts the effect (state 2, the +0x1F1 value at +0x0C). State 2 binds
 * the owner once, runs the script and the effect (ship_shot_transition_task) and returns to state 1
 * when the effect finishes. State 0xFF (or an inherited kill) frees the effect state
 * and the script state and sets the kill flag.
 */

void sb_tama00_route_task(SbTama00RouteTaskTask *task)
{
    FieldActor *owner = task->owner_24;
    SbTama00RouteTaskData *data = HOST(owner->slots_25C);
    s32 state;
    if ((task->flags_18 & 0x20) != 0) task->state_19 = 0xFF;
    state = task->state_19;
    switch (state) {
    case 0:
        task->timer_1B = 0xFA;
        owner->marker_26C = 1;
        data = arena_allocate_counted_list0(1, sizeof(SbTama00RouteTaskData));
        memset(data, 0, sizeof(SbTama00RouteTaskData));
        owner->slots_25C = GUEST(data);
        owner->pending = 0;
        actor_script_state_create(task);
        script_handler_install(owner, 0, ship_shot_tama00_callback_true);
        script_handler_install(owner, 0x0D, ship_shot_tama00_callback_true);
        ((SbTama00RouteTaskSub *)HOST(owner->node_1D8))->field_1A0 = 0;
        task->state_19 = 1;
        break;
    case 1:
        script_actor_step(owner);
        if (owner->active == 1) { memset(data, 0, sizeof(SbTama00RouteTaskData)); owner->active = 0; }
        if (owner->enabled_1EC != 0) {
            owner->pending = 1; task->state_19 = 2; data->value_0C = owner->secondary;
        }
        break;
    case 2:
        if (owner->pending == 1) { data->owner_70 = owner; owner->pending = 0; }
        script_actor_step(owner); ship_shot_transition_task(owner);
        if ((data->flags_00 & 0x80000000) != 0) {
            owner->enabled_1EC = 0; owner->active = 1; task->state_19 = 1;
        }
        break;
    case 0xFE:
        break;
    case 0xFF:
        if (owner->slots_25C != 0) { arena_free_list0(HOST(owner->slots_25C)); owner->slots_25C = 0; }
        actor_script_state_free(owner); task->flags_18 |= 0x40; break;
    default: break;
    }
}
