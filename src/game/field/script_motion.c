/*
 * script_motion: script commands that move a target along its velocity, and texture lookups in an actor chain..
 */

#include "guest.h"
#include "vec3f.h"
#include "field_actor.h"
#include "scene_hooks.h"

typedef signed short s16;
typedef signed int s32;
typedef unsigned char u8;
typedef unsigned int u32;
typedef float f32;
typedef unsigned short u16;

typedef struct ScriptCmdMoveVelocityGoalLink {
    u8 pad_00[0x18];
    GuestPtr position_18;
    u8 pad_1C[4];
    GuestPtr angles_20;
} ScriptCmdMoveVelocityGoalLink;

typedef struct ScriptCmdMoveVelocityGoalOwner {
    u8 pad_00[0x38];
    Vec3f position_38;
    s32 angle_44[3];
    u8 pad_50[0xC];
    Vec3f velocity_5C;
    u8 pad_68[0x9C];
    Vec3f target_104;
    u8 pad_110[0xA8];
    GuestPtr collision_1B8;
    GuestPtr link_1BC;
} ScriptCmdMoveVelocityGoalOwner;

typedef struct ScriptCmdMoveVelocityGoalChild {
    u8 pad_00[8];
    GuestPtr owner_08;
    u8 pad_0C[0xE];
    s16 index_1A;
} ScriptCmdMoveVelocityGoalChild;

typedef struct ScriptCmdMoveVelocityGoalRoot {
    u8 pad_00[0x38];
    Vec3f position_38;
    u8 pad_44[0xC0];
    Vec3f target_104;
    u8 pad_110[0xC8];
    GuestPtr child_1D8;
} ScriptCmdMoveVelocityGoalRoot;

typedef struct ScriptCmdMoveVelocityGoalRecord {
    u8 pad_00[4];
    f32 speed_04;
    u8 pad_08[0x28];
} ScriptCmdMoveVelocityGoalRecord;

typedef struct ScriptCmdMoveVelocityGoalEvent {
    u8 pad_00[0x1C];
    u32 count_1C;
    ScriptCmdMoveVelocityGoalRecord *records_20;
} ScriptCmdMoveVelocityGoalEvent;

typedef struct ActorPathAimAtEntryEntry {
    Vec3f position;
    u8 pad_0C[0x0C];
    f32 duration_18;
    u8 pad_1C[0x0C];
    u32 resource_28;
    u8 pad_2C[4];
} ActorPathAimAtEntryEntry;

typedef struct ActorPathAimAtEntryCandidate {
    u8 pad_00[0x1C];
    u32 count_1C;
    ActorPathAimAtEntryEntry *entries_20;
} ActorPathAimAtEntryCandidate;

typedef struct ActorPathAimAtEntryState {
    u8 pad_000[0x38];
    Vec3f position_038;
    u8 pad_044[0x18];
    Vec3f output_05C;
    u8 pad_068[0x9C];
    Vec3f target_104;
    u8 pad_110[0x54];
    f32 field_164;
    u8 pad_168[0x50];
    unsigned int resource_1B8 /* guest address: void * */;
} ActorPathAimAtEntryState;

typedef struct ActorPathAimAtEntryOwner {
    u8 pad_00[8];
    unsigned int state_08 /* guest address: ActorPathAimAtEntryState * */;
    u8 pad_0C[0x0E];
    signed short index_1A;
} ActorPathAimAtEntryOwner;

typedef struct ActorPathAimAtEntrySelf {
    u8 pad_000[0x1D8];
    unsigned int owner_1D8 /* guest address: ActorPathAimAtEntryOwner * */;
} ActorPathAimAtEntrySelf;

typedef struct ActorAngleDeltaUnwindStepRates {
    char pad_00[0x14];
    s32 values_14[1];
} ActorAngleDeltaUnwindStepRates;

typedef struct ActorAngleDeltaUnwindStepSub {
    char pad_00[0x2C];
    unsigned int rates_2C /* guest address: ActorAngleDeltaUnwindStepRates * */;
} ActorAngleDeltaUnwindStepSub;

typedef struct ActorAngleDeltaUnwindStepContext {
    char pad_00[0x60];
    s32 deltas_60[0x09];
    unsigned int sub_84 /* guest address: ActorAngleDeltaUnwindStepSub * */;
} ActorAngleDeltaUnwindStepContext;

typedef struct ActorAngleDeltaUnwindStepObject {
    char pad_00[0x1D8];
    unsigned int context_1D8 /* guest address: ActorAngleDeltaUnwindStepContext * */;
} ActorAngleDeltaUnwindStepObject;

typedef struct ActorAngleStepToTargetData {
    char pad_00[0x68];
    s32 steps_68[0x2A];
    s32 targets_110[1];
} ActorAngleStepToTargetData;

typedef struct ActorAngleStepToTargetContext {
    char pad_00[0x08];
    unsigned int data_08 /* guest address: ActorAngleStepToTargetData * */;
    char pad_0C[0x54 - 0x0C];
    s32 values_54[0x0C];
    unsigned int sub_84 /* guest address: ActorAngleDeltaUnwindStepSub * */;
} ActorAngleStepToTargetContext;

typedef struct ActorAngleTurnArmValues {
    unsigned char pad_00[20];
    int current[3];
} ActorAngleTurnArmValues;

typedef struct ActorAngleTurnArmValueOwner {
    unsigned char pad_00[44];
    unsigned int values /* guest address: ActorAngleTurnArmValues * */;
} ActorAngleTurnArmValueOwner;

typedef struct ActorAngleTurnArmChannelState {
    unsigned char pad_00[104];
    int step[3];
    unsigned char pad_74[156];
    int position[3];
} ActorAngleTurnArmChannelState;

typedef struct ActorAngleTurnArmRuntime {
    unsigned char pad_00[8];
    unsigned int channels /* guest address: ActorAngleTurnArmChannelState * */;
    unsigned char pad_0C[72];
    int active[3];
    unsigned char pad_60[36];
    unsigned int value_owner /* guest address: ActorAngleTurnArmValueOwner * */;
} ActorAngleTurnArmRuntime;

typedef struct ActorAngleTurnArmSelf {
    unsigned char pad_00[472];
    unsigned int runtime /* guest address: ActorAngleTurnArmRuntime * */;
} ActorAngleTurnArmSelf;

typedef struct ActorLookAnglesClampChannels {
    u8 pad_00[0x44];
    s32 base_44[3];
    u8 pad_50[0x18];
    s32 speed_68[3];
    u8 pad_74[0x9C];
    s32 angle_110[3];
} ActorLookAnglesClampChannels;

typedef struct ActorLookAnglesClampValues {
    u8 pad_00[0x14];
    s32 offset_14[3];
} ActorLookAnglesClampValues;

typedef struct ActorLookAnglesClampOwner {
    u8 pad_00[0x2C];
    unsigned int values_2C /* guest address: ActorLookAnglesClampValues * */;
} ActorLookAnglesClampOwner;

typedef struct ActorLookAnglesClampRuntime {
    u8 pad_00[0x8];
    unsigned int channels_08 /* guest address: ActorLookAnglesClampChannels * */;
    u8 pad_0C[0x48];
    s32 velocity_54[3];
    u8 pad_60[0x24];
    unsigned int owner_84 /* guest address: ActorLookAnglesClampOwner * */;
} ActorLookAnglesClampRuntime;

typedef struct AngleTripleSetStepsState {
    u8 pad_00[0x44];
    int current;
    u8 pad_48[0x20];
    int step;
    u8 pad_6C[0xA4];
    int target;
} AngleTripleSetStepsState;

typedef struct ActorStepAnglesPublishChild {
    u8 pad_00[0x18];
    GuestPtr position_18;
    u8 pad_1C[4];
    GuestPtr values_20;
} ActorStepAnglesPublishChild;

typedef struct ActorStepAnglesPublishOwner {
    u8 pad_00[0x38];
    Vec3f position_38;
    u32 value_44;
    u32 value_48;
    u32 value_4C;
    u8 pad_50[0x16C];
    GuestPtr child_1BC;
} ActorStepAnglesPublishOwner;

typedef struct AngleStepMinimumState {
    u8 pad_000[0x44];
    int current[3];
    u8 pad_050[0x0C];
    f32 progress_5C;
    f32 progress_60;
    f32 progress_64;
    int step[3];
    u8 pad_074[0x9C];
    int target[3];
    u8 pad_11C[0x74];
    f32 speed_190;
} AngleStepMinimumState;

typedef struct NinjaTreeFindMaterialKeyRecord {
    s16 type;
    u8 pad_02[2];
    u32 field_04;
    u32 field_08;
    u32 field_0C;
} NinjaTreeFindMaterialKeyRecord;

typedef struct NinjaTreeFindMaterialKeyOwner {
    u8 pad_00[4];
    GuestPtr cursor_04; /* the polygon list */
} NinjaTreeFindMaterialKeyOwner;

typedef struct NinjaTreeFindMaterialKeyNode {
    u32 flags_00;
    GuestPtr owner_04; /* the model */
    u8 pad_08[0x24];
    GuestPtr child_2C; /* child */
    GuestPtr child_30; /* sibling */
} NinjaTreeFindMaterialKeyNode;

typedef struct ActorAngleDeltasDiscardCounters {
    unsigned char pad_00[0x14];
    s32 first_14;
    s32 second_18;
} ActorAngleDeltasDiscardCounters;

typedef struct ActorAngleDeltasDiscardNode {
    unsigned char pad_00[0x2C];
    unsigned int counters_2C /* guest address: ActorAngleDeltasDiscardCounters * */;
} ActorAngleDeltasDiscardNode;

typedef struct ActorAngleDeltasDiscardState {
    unsigned char pad_00[0x54];
    s32 pending_54;
    s32 pending_58;
    unsigned char pad_5C[4];
    s32 first_delta_60;
    s32 second_delta_64;
    unsigned char pad_68[0x1C];
    unsigned int node_84 /* guest address: ActorAngleDeltasDiscardNode * */;
} ActorAngleDeltasDiscardState;

typedef struct ActorAngleDeltasDiscardObject {
    unsigned char pad_00[0x1D8];
    unsigned int state_1D8 /* guest address: ActorAngleDeltasDiscardState * */;
} ActorAngleDeltasDiscardObject;

typedef struct ActorSnapToNamedFloorObject {
    u8 pad_00[0x1B8];
    unsigned int field_1B8 /* guest address: void * */;
} ActorSnapToNamedFloorObject;

typedef struct ActorChainFindEntryVec {
    int x;
    int y;
    int z;
} ActorChainFindEntryVec;

typedef struct ActorChainFindEntryVecArray {
    GuestPtr items;
    u32 count;
} ActorChainFindEntryVecArray;

typedef struct ActorChainFindEntryVecOwner {
    u8 pad_000[0x20];
    GuestPtr array_020;
} ActorChainFindEntryVecOwner;

typedef struct ActorChainFindEntryNode {
    u8 pad_000[0x1C8];
    GuestPtr owner_1C8;
    u8 pad_1CC[4];
    GuestPtr next_1D0;
} ActorChainFindEntryNode;

typedef struct ActorChainFindTextureNameEntry {
    GuestPtr name;
    u32 value_04;
    u32 value_08;
} ActorChainFindTextureNameEntry;

typedef struct ActorChainFindTextureNameTable {
    GuestPtr entries;
    u32 count;
} ActorChainFindTextureNameTable;

typedef struct ActorChainFindTextureNameNode {
    u8 pad_000[0x100];
    GuestPtr table_100;
    u8 pad_104[0xCC];
    GuestPtr next_1D0;
} ActorChainFindTextureNameNode;

typedef struct ActorChainChunkPayloadEntry ActorChainChunkPayloadEntry;

typedef struct ActorChainChunkPayloadEntryTable {
    s32 count;
    GuestPtr entries[1];
} ActorChainChunkPayloadEntryTable;

typedef struct ActorChainChunkPayloadEntryOwner {
    u8 pad_000[0x14];
    GuestPtr table_014;
} ActorChainChunkPayloadEntryOwner;

typedef struct ActorChainChunkFirstWordEntry {
    GuestPtr value_000;
} ActorChainChunkFirstWordEntry;

typedef struct ActorApplyAnimationOffsetOutput {
    Vec3f position;
    s32 rotation[3];
    u8 pad_18[0x0C];
} ActorApplyAnimationOffsetOutput;

typedef struct ActorApplyAnimationOffsetBackup {
    Vec3f offset;
    Vec3f *saved_offset;
    ActorApplyAnimationOffsetOutput transform;
} ActorApplyAnimationOffsetBackup;

typedef struct ActorApplyAnimationOffsetObject {
    u8 pad_000[0x38];
    ActorApplyAnimationOffsetOutput transform_38;
    u8 pad_05C[0x58];
    Vec3f offset_B4;
    s32 turn_C0[3];
    u8 pad_0CC[0x18];
    GuestPtr animation_E4;
    GuestPtr context_E8;
    u8 pad_0EC[0x80];
    s16 mode_16C;
    s16 phase_16E;
    u8 pad_170[0x1C];
    f32 frame_18C;
} ActorApplyAnimationOffsetObject;

_Static_assert(__builtin_offsetof(ScriptCmdMoveVelocityGoalLink, angles_20) == 0x20, "the volume list header keeps its retail layout");
_Static_assert(__builtin_offsetof(ScriptCmdMoveVelocityGoalOwner, target_104) == 0x104, "actor +0x104 keeps its retail offset");
_Static_assert(__builtin_offsetof(ScriptCmdMoveVelocityGoalOwner, link_1BC) == 0x1BC, "actor volume list slot is retail +0x1BC");
_Static_assert(sizeof(ScriptCmdMoveVelocityGoalOwner) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(ScriptCmdMoveVelocityGoalChild, index_1A) == 0x1A, "script state +0x1A keeps its retail offset");
_Static_assert(__builtin_offsetof(ScriptCmdMoveVelocityGoalRoot, child_1D8) == 0x1D8, "actor script state slot is retail +0x1D8");
_Static_assert(__builtin_offsetof(ActorStepAnglesPublishChild, values_20) == 0x20, "the volume list header keeps its retail layout");
_Static_assert(__builtin_offsetof(ActorStepAnglesPublishOwner, child_1BC) == 0x1BC, "actor volume list slot is retail +0x1BC");
_Static_assert(sizeof(ActorStepAnglesPublishOwner) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(ActorStepAnglesPublishChild, position_18) == 0x18, "the volume list header keeps its retail layout");
_Static_assert(sizeof(NinjaTreeFindMaterialKeyNode) == 0x34, "a Ninja object is 0x34 bytes");
_Static_assert(sizeof(ActorChainFindEntryVecArray) == 8, "the record's +0x20 list is 8 bytes");
_Static_assert(__builtin_offsetof(ActorChainFindEntryVecOwner, array_020) == 0x20, "record +0x20 keeps its retail offset");
_Static_assert(__builtin_offsetof(ActorChainFindEntryNode, owner_1C8) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(__builtin_offsetof(ActorChainFindEntryNode, next_1D0) == 0x1D0, "actor next slot is retail +0x1D0");
_Static_assert(sizeof(ActorChainFindEntryNode) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(sizeof(ActorChainFindTextureNameEntry) == 0xC, "texture name records are 12 bytes");
_Static_assert(sizeof(ActorChainFindTextureNameTable) == 8, "texture lists are 8 bytes");
_Static_assert(__builtin_offsetof(ActorChainFindTextureNameNode, table_100) == 0x100, "actor texture list slot is retail +0x100");
_Static_assert(__builtin_offsetof(ActorChainFindTextureNameNode, next_1D0) == 0x1D0, "actor next slot is retail +0x1D0");
_Static_assert(sizeof(ActorChainFindTextureNameNode) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(sizeof(ActorChainChunkPayloadEntryTable) == 8, "the record's +0x14 table is a count and 4-byte items");
_Static_assert(__builtin_offsetof(ActorChainChunkPayloadEntryOwner, table_014) == 0x14, "record +0x14 keeps its retail offset");
_Static_assert(__builtin_offsetof(ActorApplyAnimationOffsetObject, animation_E4) == 0x0E4, "actor model slot is retail +0xE4");
_Static_assert(__builtin_offsetof(ActorApplyAnimationOffsetObject, context_E8) == 0x0E8, "actor animation slot is retail +0xE8");
_Static_assert(__builtin_offsetof(ActorApplyAnimationOffsetObject, mode_16C) == 0x16C, "actor +0x16C keeps its retail offset");
_Static_assert(__builtin_offsetof(ActorApplyAnimationOffsetObject, frame_18C) == 0x18C, "actor frame is retail +0x18C");
_Static_assert(sizeof(ActorApplyAnimationOffsetObject) <= 0x270, "the actor payload is 0x270 bytes");

extern f32 actor_path_aim_step[3];
extern void *player_actor;

extern s32 __abs(s32 value);
extern void follower_sample_offset(ActorApplyAnimationOffsetOutput *output, ActorApplyAnimationOffsetObject *object, void *context, f32 frame);
extern NinjaTreeFindMaterialKeyRecord *ninja_find_chunk_in_range(s16 *cursor, s16 minimum, s16 maximum);
extern void words_copy_block(void *destination, const void *source, s32 size);
extern void route_object_draw_deferred_fog(ActorApplyAnimationOffsetObject *object);
extern void direction_to_rotation(Vec3f *vector, s32 rotation[3]);
extern void vector_rotate_by_angles(const void *input, void *output, s32 x, s32 y, s32 z);
extern void collision_list_update_world(ScriptCmdMoveVelocityGoalLink *link);
extern s32 ground_floor_position(Vec3f *position, void *collision);
extern void *ground_floor_named_mesh(Vec3f *position, void *resource, s32 limit, int value);
extern int fn_8025EF48(const char *left, const char *right, u32 count);
extern f32 vector_dot_product(Vec3f *first, Vec3f *second);
extern void *memset(void *destination, int value, u32 size);
extern unsigned int strlen(const char *string);

s32 script_cmd_move_velocity_goal(ScriptCmdMoveVelocityGoalRoot *root, ScriptCmdMoveVelocityGoalEvent *event);
void actor_path_aim_at_entry(ActorPathAimAtEntrySelf *self, ActorPathAimAtEntryCandidate *candidate);
void points_to_rotation_checked(Vec3f *from, Vec3f *position, Vec3f *rotation_out);
s32 actor_angle_delta_unwind_step(ActorAngleDeltaUnwindStepObject *object, s32 index);
s32 actor_angle_step_to_target(ActorAngleDeltaUnwindStepObject *object, s32 index);
void actor_angle_turn_arm(ActorAngleTurnArmSelf* self, int value, int channel);
s32 actor_look_angles_clamp(FieldActor *self, s32 *angles);
s32 rotation_max_difference_steps(s32 *rotation, s32 *target);
void angle_triple_set_steps(AngleTripleSetStepsState *state, int value);
int actor_step_angles_publish(u8 *state, float value);
void angle_step_minimum(AngleStepMinimumState *state, int *target, int value, f32 *previous_speed);
void actor_sync_collision_list(ActorStepAnglesPublishOwner *owner);
NinjaTreeFindMaterialKeyNode *ninja_tree_find_material_key(NinjaTreeFindMaterialKeyNode *node, u32 key);
void actor_angle_deltas_discard(ActorAngleDeltasDiscardObject *object);
int actor_snap_to_named_floor(ActorSnapToNamedFloorObject *object, unsigned int value);
ActorChainFindEntryVec *actor_chain_find_entry(ActorChainFindEntryNode *root, u32 index);
ActorChainFindTextureNameEntry *actor_chain_find_texture_name(ActorChainFindTextureNameNode *root, const char **key);
void *actor_chain_chunk_payload(ActorChainFindEntryNode *root, s32 index);
void *actor_chain_chunk_first_word(ActorChainFindEntryNode *root, s32 index);
void actor_apply_animation_offset(ActorApplyAnimationOffsetObject *object);

/* --- 0x801664A4: script command: move the target along its velocity until it reaches its goal --- */

#define LINK(owner) ((ScriptCmdMoveVelocityGoalLink *)HOST((owner)->link_1BC))

/*
 * Departure from the decomp: the actor (a 0x270-byte payload) and its
 * script state (actor +0x1D8, 0x320 bytes) keep their retail layout, so the state
 * slot, the state's target (+0x08, another actor) and the target's collision (+0x1B8)
 * and volume list (+0x1BC) slots hold guest addresses (guest.h), read through
 * HOST(); the list (collision_list_from_tree) keeps its retail layout too (collision_list_update_world,
 * collision_list_new_box), so its position (+0x18) and rotation (+0x20) words are guest
 * addresses, read through HOST(). The command's object keeps the host view the
 * decomp declares (as in script_cmd_turn_to_goal).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * Returns 2 without a target. With the state's record index inside the command's
 * record list it adds the target's velocity to its position (snapping it to the
 * ground, ground_floor_position, when the record's speed is the ground marker), and once the
 * target has passed its goal stops it, moves the actor to its goal and returns 1 when
 * more records follow, else 3 (0 while moving); then publishes the target's position
 * and rotation to its volume list (collision_list_update_world).
 */

static inline s32 script_cmd_move_velocity_goal_settled2(ScriptCmdMoveVelocityGoalOwner *owner)
{
    Vec3f delta;
    Vec3f velocity;
    s32 settled;

    settled = 1;
    if (&owner->velocity_5C != 0 && &owner->position_38 != 0 && &owner->target_104 != 0) {
        delta.x = owner->target_104.x - owner->position_38.x;
        delta.y = 0.0f;
        delta.z = owner->target_104.z - owner->position_38.z;
        velocity.x = owner->velocity_5C.x;
        velocity.y = 0.0f;
        velocity.z = owner->velocity_5C.z;
        if (vector_dot_product(&delta, &velocity) > 0.0f) {
            settled = 0;
        }
    }
    return settled;
}

static inline s32 script_cmd_move_velocity_goal_settled(ScriptCmdMoveVelocityGoalOwner *owner)
{
    Vec3f delta;
    Vec3f velocity;

    if (&owner->velocity_5C != 0 && &owner->position_38 != 0 && &owner->target_104 != 0) {
        delta.x = owner->target_104.x - owner->position_38.x;
        delta.y = owner->target_104.y - owner->position_38.y;
        delta.z = owner->target_104.z - owner->position_38.z;
        velocity.x = owner->velocity_5C.x;
        velocity.y = owner->velocity_5C.y;
        velocity.z = owner->velocity_5C.z;
        if (vector_dot_product(&delta, &velocity) > 0.0f) {
            return 0;
        }
    }
    return 1;
}

static inline void script_cmd_move_velocity_goal_sync(ScriptCmdMoveVelocityGoalOwner *owner)
{
    ScriptCmdMoveVelocityGoalLink *link;
    Vec3f *position;
    f32 x;
    f32 y;
    f32 z;

    if (owner == 0) {
        return;
    }
    if (owner->link_1BC == 0) {
        return;
    }
    link = LINK(owner);
    position = (Vec3f *)HOST(link->position_18);
    x = owner->position_38.x;
    y = owner->position_38.y;
    z = owner->position_38.z;
    position->z = z;
    position->y = y;
    position->x = x;
    ((s32 *)HOST(LINK(owner)->angles_20))[0] = owner->angle_44[0];
    ((s32 *)HOST(LINK(owner)->angles_20))[1] = owner->angle_44[1];
    ((s32 *)HOST(LINK(owner)->angles_20))[2] = owner->angle_44[2];
    collision_list_update_world(LINK(owner));
}

s32 script_cmd_move_velocity_goal(ScriptCmdMoveVelocityGoalRoot *root, ScriptCmdMoveVelocityGoalEvent *event)
{
    ScriptCmdMoveVelocityGoalChild *child;
    ScriptCmdMoveVelocityGoalOwner *owner;
    s32 result;
    ScriptCmdMoveVelocityGoalRecord *record;
    s32 ready;
    s32 more;
    f32 x;
    f32 y;
    f32 z;
    f32 px;
    f32 py;
    f32 pz;
    f32 vx;
    f32 vy;
    f32 vz;

    result = 2;
    child = (ScriptCmdMoveVelocityGoalChild *)HOST(root->child_1D8);
    owner = (ScriptCmdMoveVelocityGoalOwner *)HOST(child->owner_08);
    if (owner != 0) {
        if (child != 0 && event != 0 && event->records_20 != 0 && event->count_1C != 0 && event->count_1C > (u32)child->index_1A) {
            ready = 1;
        } else {
            ready = 0;
        }
        if (ready != 0) {
            record = &event->records_20[child->index_1A];
            pz = owner->position_38.z;
            vz = owner->velocity_5C.z;
            py = owner->position_38.y;
            vy = owner->velocity_5C.y;
            px = owner->position_38.x;
            vx = owner->velocity_5C.x;
            owner->position_38.z = pz + vz;
            owner->position_38.y = py + vy;
            owner->position_38.x = px + vx;
            if (1.1754944e-38f == record->speed_04) {
                ground_floor_position(&owner->position_38, HOST(owner->collision_1B8));
            }
            result = 0;
            if ((1.1754944e-38f == record->speed_04 && script_cmd_move_velocity_goal_settled2(owner) != 0) || (1.1754944e-38f != record->speed_04 && script_cmd_move_velocity_goal_settled(owner) != 0)) {
                owner->velocity_5C.z = 0.0f;
                owner->velocity_5C.y = 0.0f;
                owner->velocity_5C.x = 0.0f;
                x = root->target_104.x;
                y = root->target_104.y;
                z = root->target_104.z;
                root->position_38.z = z;
                root->position_38.y = y;
                root->position_38.x = x;
                if (1.1754944e-38f == record->speed_04) {
                    ground_floor_position(&owner->position_38, HOST(owner->collision_1B8));
                }
                more = 0;
                if (event->count_1C != 0 && (u32)child->index_1A < event->count_1C - 1) {
                    more = 1;
                }
                result = more ? 1 : 3;
            }
            script_cmd_move_velocity_goal_sync(owner);
        }
    }
    return result;
}

/* --- 0x8016679C: aim an actor at its current path entry --- */

static inline s32 actor_path_aim_at_entry_HasCandidate(ActorPathAimAtEntryOwner *owner,
                                          ActorPathAimAtEntryCandidate *candidate) {
    if (owner != 0 && candidate != 0 && candidate->entries_20 != 0 &&
        candidate->count_1C != 0 && candidate->count_1C > owner->index_1A) {
        return 1;
    }
    return 0;
}

/*
 * actor_path_aim_at_entry: aim an actor at its current path entry.
 *
 * Game: without a valid entry clears the step vector (+0x5C) and targets the current position.
 *   Otherwise snaps to the entry's named floor, targets the entry (keeping the height when the
 *   entry has none) and sets the step vector to the entry's speed along the direction to it.
 * In: actor, path.
 * Out: none.
 * Side effects: writes the state copy.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void actor_path_aim_at_entry(ActorPathAimAtEntrySelf *self, ActorPathAimAtEntryCandidate *candidate) {
    ActorPathAimAtEntryState *state = ((ActorPathAimAtEntryState *)skies_host_address(((ActorPathAimAtEntryOwner *)skies_host_address(self->owner_1D8))->state_08));
    ActorPathAimAtEntryEntry *entry;
    s32 valid = actor_path_aim_at_entry_HasCandidate(((ActorPathAimAtEntryOwner *)skies_host_address(self->owner_1D8)), candidate);

    if (valid != 0) {
        goto valid_candidate;
    }

    {
        state->output_05C.z = 0.0f;
        state->output_05C.y = 0.0f;
        state->output_05C.x = 0.0f;
        {
            f32 x = state->position_038.x;
            f32 y = state->position_038.y;
            f32 z = state->position_038.z;
            state->target_104.z = z;
            state->target_104.y = y;
            state->target_104.x = x;
        }
        goto done;
    }

valid_candidate:
    entry = candidate->entries_20 + ((ActorPathAimAtEntryOwner *)skies_host_address(self->owner_1D8))->index_1A;

    if (entry->resource_28 != 0x7FFFFFFF && state != 0 &&
        state->resource_1B8 != 0) {
        ground_floor_named_mesh(&state->position_038,
                    ((void *)skies_host_address(state->resource_1B8)),
                    0xFFFF,
                    (u16)entry->resource_28);
    }

    state->target_104.x = entry->position.x;
    state->target_104.y = entry->position.y;
    state->target_104.z = entry->position.z;
    if (1.1754944e-38f == entry->position.y) {
        state->target_104.y = state->position_038.y;
    }

    {
        s32 rotation[3];
        Vec3f transformed;
        Vec3f delta;

        if (&state->position_038 != 0 && &state->target_104 != 0) {
            delta.x = state->target_104.x - state->position_038.x;
            delta.y = state->target_104.y - state->position_038.y;
            delta.z = state->target_104.z - state->position_038.z;
            direction_to_rotation(&delta, rotation);
        }

        state->field_164 = entry->duration_18;
        actor_path_aim_step[2] = state->field_164;
        vector_rotate_by_angles(actor_path_aim_step,
                    &transformed,
                    rotation[0],
                    rotation[1],
                    rotation[2]);
        state->output_05C.x = transformed.x;
        state->output_05C.y = transformed.y;
        state->output_05C.z = transformed.z;
    }

done:;
}

/* --- 0x8016694C: rotation from one point toward another, null-safe --- */

/*
 * points_to_rotation_checked: rotation from one point toward another, null-safe.
 *
 * Game: computes the difference and calls direction_to_rotation when all three pointers are
 *   present.
 * In: from, to, output rotation.
 * Out: none.
 * Side effects: writes the output.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void points_to_rotation_checked(Vec3f *from, Vec3f *position, Vec3f *rotation_out) {
    Vec3f delta;

    if (from != 0 && position != 0 && rotation_out != 0) {
        delta.x = position->x - from->x;
        delta.y = position->y - from->y;
        delta.z = position->z - from->z;
        direction_to_rotation(&delta, rotation_out);
    }
}

/* Port: the scene is told before a node's three angles are written: the actor was drawn
 * before, perhaps not yet (decision 0054). */
static void node_angles_edit(s32 *angles) {
    if (skies_scene_live != 0) {
        skies_scene_edit(angles, 12);
    }
}

/* --- 0x801669BC: step one angle delta back toward zero --- */

/*
 * actor_angle_delta_unwind_step: step one angle delta back toward zero.
 *
 * Game: moves the link's delta (+0x60 + 4*index) toward 0 by 0x2D8 (4 degrees) and the model's
 *   angle with it; the last partial step lands exactly.
 * In: actor, axis index.
 * Out: 1 while still stepping or when there is no model, 0 when at zero.
 * Side effects: writes the link and the model's angles.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s32 actor_angle_delta_unwind_step(ActorAngleDeltaUnwindStepObject *object, s32 index)
{
    ActorAngleDeltaUnwindStepSub *sub;
    ActorAngleDeltaUnwindStepRates *rates;
    s32 delta;
    s32 remaining;
    s32 distance;
    ActorAngleDeltaUnwindStepContext *context;

    context = ((ActorAngleDeltaUnwindStepContext *)skies_host_address(object->context_1D8));
    sub = ((ActorAngleDeltaUnwindStepSub *)skies_host_address(context->sub_84));

    if (sub == 0) {
        return 1;
    }
    if (sub->rates_2C != 0) {
        rates = ((ActorAngleDeltaUnwindStepRates *)skies_host_address(sub->rates_2C));
        delta = context->deltas_60[index];
        if (delta == 0) {
            return 0;
        }
        node_angles_edit(rates->values_14);
        if (delta > 0) {
            context->deltas_60[index] = delta - 0x2D8;
            rates->values_14[index] -= 0x2D8;
        } else {
            context->deltas_60[index] = delta + 0x2D8;
            rates->values_14[index] += 0x2D8;
        }
        remaining = context->deltas_60[index];
        distance = remaining;
        if (remaining < 0) {
            distance = -remaining;
        }
        if (distance < 0x2D8) {
            rates->values_14[index] -= remaining;
            context->deltas_60[index] = 0;
            return 0;
        }
    }
    return 1;
}

/* --- 0x80166A78: step one angle toward its target --- */

static inline s32 abs_value(s32 value)
{
    if (value < 0) {
        value = -value;
    }
    return value;
}

/*
 * actor_angle_step_to_target: step one angle toward its target.
 *
 * Game: adds the per-frame step (+0x68) to the angle until within 0x2D8 of the target (+0x110),
 *   then lands on it.
 * In: actor, axis index.
 * Out: 0 while stepping, 1 when done or when there is no model.
 * Side effects: writes the link and the model's angles.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s32 actor_angle_step_to_target(ActorAngleDeltaUnwindStepObject *object, s32 index)
{
    ActorAngleStepToTargetContext *context;
    ActorAngleStepToTargetData *data;
    ActorAngleDeltaUnwindStepRates *rates;
    s32 delta;
    s32 distance;

    context = ((ActorAngleStepToTargetContext *)skies_host_address(object->context_1D8));
    data = ((ActorAngleStepToTargetData *)skies_host_address(context->data_08));
    if (context->sub_84 == 0) {
        return 1;
    }
    if (context->values_54[index] == data->targets_110[index]) {
        return 1;
    }
    if (((ActorAngleDeltaUnwindStepSub *)skies_host_address(context->sub_84))->rates_2C != 0) {
        rates = ((ActorAngleDeltaUnwindStepRates *)skies_host_address(((ActorAngleDeltaUnwindStepSub *)skies_host_address(context->sub_84))->rates_2C));
        delta = data->targets_110[index] - context->values_54[index];
        distance = abs_value(delta);
        node_angles_edit(rates->values_14);
        if (distance > 0x2D8) {
            rates->values_14[index] += data->steps_68[index];
            context->values_54[index] += data->steps_68[index];
            return 0;
        }
        rates->values_14[index] += delta;
        context->values_54[index] = data->targets_110[index];
    }
    return 1;
}

/* --- 0x80166B2C: arm a turn to an angle by the shortest way --- */

/*
 * actor_angle_turn_arm: arm a turn to an angle by the shortest way.
 *
 * Game: takes the shortest signed 16-bit difference from the model's current angle, stores it as
 *   the target and sets the step to +728 or -728 (4 degrees a frame).
 * In: actor, angle, axis index.
 * Out: none.
 * Side effects: writes the link and the state copy.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void actor_angle_turn_arm(ActorAngleTurnArmSelf* self, int value, int channel)
{
    ActorAngleTurnArmRuntime* runtime = ((ActorAngleTurnArmRuntime *)skies_host_address(self->runtime));
    ActorAngleTurnArmValueOwner* value_owner = ((ActorAngleTurnArmValueOwner *)skies_host_address(runtime->value_owner));
    ActorAngleTurnArmChannelState* channels = ((ActorAngleTurnArmChannelState *)skies_host_address(runtime->channels));
    int difference;
    if (value_owner->values == 0) {
        return;
    }

    difference = value - ((ActorAngleTurnArmValues *)skies_host_address(value_owner->values))->current[channel];
    value = difference & 0xFFFF;
    if (value > 0x8000) {
        value -= 0x10000;
    }

    runtime->active[channel] = 0;
    channels->position[channel] = value;
    if ((short)value > 0) {
        channels->step[channel] = 728;
    } else if ((short)value < 0) {
        channels->step[channel] = -728;
    }
}

/* --- 0x80166BA8: clamp look angles to the head limits and arm the turn --- */

static inline void clamp_angles(ActorLookAnglesClampRuntime *runtime, ActorLookAnglesClampChannels *channels, ActorLookAnglesClampValues *values, s32 *angles, s32 *limits)
{
    s32 i;

    for (i = 0; i < 3; i++) {
        s32 lower;
        s32 upper;

        angles[i] = (angles[i] - channels->base_44[i] - values->offset_14[i]) & 0xFFFF;
        if (angles[i] > 0x8000) {
            angles[i] -= 0x10000;
        }
        if (values->offset_14[i] + angles[i] < (lower = (s32)(182.04445f * -limits[i]))) {
            angles[i] = lower - values->offset_14[i];
        }
        if (values->offset_14[i] + angles[i] > (upper = (s32)(182.04445f * limits[i]))) {
            angles[i] = upper - values->offset_14[i];
        }
        runtime->velocity_54[i] = 0;
        channels->angle_110[i] = angles[i];
        channels->speed_68[i] = (s16)angles[i] > 0 ? 728 : -728;
    }
}

/*
 * actor_look_angles_clamp: clamp look angles to the head limits and arm the turn.
 *
 * Game: for each axis makes the angle relative, clamps it to 90, 60 and 30 degrees and arms a 4
 *   degree a frame turn. script_target_face_player calls it.
 * In: actor, angles.
 * Out: 1 when armed, 0 without a player or model.
 * Side effects: writes the angles, link and state copy.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s32 actor_look_angles_clamp(FieldActor *self, s32 *angles)
{
    s32 limits[3] = {90, 60, 30};
    ActorLookAnglesClampRuntime *runtime;
    ActorLookAnglesClampOwner *owner;
    ActorLookAnglesClampChannels *channels;

    if (player_actor == 0) {
        return 0;
    }
    runtime = ((ActorLookAnglesClampRuntime *)skies_host_address(self->node_1D8));
    channels = ((ActorLookAnglesClampChannels *)skies_host_address(runtime->channels_08));
    owner = ((ActorLookAnglesClampOwner *)skies_host_address(runtime->owner_84));
    if (owner == 0) {
        return 0;
    }
    if (owner->values_2C != 0) {
        clamp_angles(runtime, channels, ((ActorLookAnglesClampValues *)skies_host_address(owner->values_2C)), angles, limits);
        return 1;
    }
    return 0;
}

/* --- 0x80166D40: largest angle difference of two rotations, in 12 degree steps --- */

/* Largest per-axis angle difference between two s32 rotation triples, in
 * 12-degree steps (0x10000 / 30 = 2184); returns 1 when either is missing. */
/*
 * rotation_max_difference_steps: largest angle difference of two rotations, in 12 degree steps.
 *
 * Game: the largest per-axis signed 16-bit difference divided by 2184.
 * In: two rotation triples.
 * Out: the count; 1 when either is missing.
 * Side effects: none.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s32 rotation_max_difference_steps(s32 *rotation, s32 *target)
{
    s32 result = 1;
    s16 max;
    s16 delta;
    s32 axis;

    if (rotation != 0 && target != 0) {
        max = 0;
        for (axis = 0; axis < 3; axis++) {
            delta = __abs((s16)(target[axis] - rotation[axis]));
            max = (max > delta) ? max : delta;
        }
        result = max / 2184;
    }
    return result;
}

/* --- 0x80166E14: set the per-frame steps of three angles for a duration --- */

/*
 * angle_triple_set_steps: set the per-frame steps of three angles for a duration.
 *
 * Game: for each of three (current, target, step) angles sets step = difference / frames, or one
 *   degree (0xB6) in the right direction when that rounds to 0.
 * In: the angles, frame count (at least 1).
 * Out: none.
 * Side effects: writes the steps.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void angle_triple_set_steps(AngleTripleSetStepsState *state, int value) {
    int step;
    AngleTripleSetStepsState *primary;
    AngleTripleSetStepsState *secondary;
    unsigned int i;
    s16 divisor;

    if (state == 0) {
        return;
    }
    if (value <= 0) {
        value = 1;
    }
    primary = state;
    secondary = state;
    divisor = (s16)value;

    for (i = 0; i < 3; i++) {
        s16 delta = (s16)(primary->target - primary->current);

        primary->step = (s16)(delta / divisor);
        if (primary->step == 0 && delta != 0) {
            step = 0;

            if (state != 0 && i < 3) {
                delta = (s16)(secondary->target - secondary->current);
                if (delta < 0) {
                    step = -0xB6;
                } else if (delta > 0) {
                    step = 0xB6;
                }
            }
            primary->step = step;
        }
        primary = (AngleTripleSetStepsState *)((u8 *)primary + 4);
        secondary = (AngleTripleSetStepsState *)((u8 *)secondary + 4);
    }
}

/* --- 0x80166EC4: step an actor's angles toward their targets and publish its transform --- */

#define ACTOR_STEP_ANGLES_PUBLISH_CHILD(owner) ((ActorStepAnglesPublishChild *)HOST((owner)->child_1BC))

/*
 * Departure from the decomp: the actor (a 0x270-byte payload) keeps its
 * retail layout, so its volume list slot (+0x1BC) holds a guest address (guest.h);
 * the list (collision_list_from_tree) keeps its retail layout too (collision_list_update_world, collision_list_new_box), so
 * its position (+0x18) and rotation (+0x20) words are guest addresses, read through
 * HOST() (as in actor_sync_collision_list).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * Advances each of the three angles at +0x44 by its step at +0x68, snapping it to the
 * target at +0x110 once the step reaches or crosses it; publishes the position and
 * angles to the volume list (collision_list_update_world) and, when all three are complete, stores
 * the value at +0x190. Returns whether all three completed (1 for a null actor).
 */

static inline void publish_transform(ActorStepAnglesPublishOwner *owner)
{
    ActorStepAnglesPublishChild *child;
    Vec3f *position;
    float x;
    float y;
    float z;

    if (owner == 0) {
        return;
    }
    if (owner->child_1BC == 0) {
        return;
    }

    child = ACTOR_STEP_ANGLES_PUBLISH_CHILD(owner);
    position = (Vec3f *)HOST(child->position_18);
    x = owner->position_38.x;
    y = owner->position_38.y;
    z = owner->position_38.z;
    position->z = z;
    position->y = y;
    position->x = x;

    ((u32 *)HOST(ACTOR_STEP_ANGLES_PUBLISH_CHILD(owner)->values_20))[0] = owner->value_44;
    ((u32 *)HOST(ACTOR_STEP_ANGLES_PUBLISH_CHILD(owner)->values_20))[1] = owner->value_48;
    ((u32 *)HOST(ACTOR_STEP_ANGLES_PUBLISH_CHILD(owner)->values_20))[2] = owner->value_4C;
    collision_list_update_world(ACTOR_STEP_ANGLES_PUBLISH_CHILD(owner));
}

static inline int update_axis(u8 *state, unsigned int axis) {
    if (state != 0 && axis < 3) {
        short remaining;
        *(int *)(state + 0x44 + axis * 4) += *(int *)(state + 0x68 + axis * 4);
        remaining = (short)(*(int *)(state + 0x110 + axis * 4) - *(int *)(state + 0x44 + axis * 4));
        if ((*(int *)(state + 0x68 + axis * 4) > 0 && remaining <= 0) ||
            (*(int *)(state + 0x68 + axis * 4) <= 0 && remaining >= 0)) {
            *(int *)(state + 0x44 + axis * 4) = *(int *)(state + 0x110 + axis * 4);
            return 1;
        }
    }
    return 0;
}
static inline int update_angles(u8 *state) {
    int complete = 1;
    unsigned int axis;
    if (state != 0) {
        for (axis = 0; axis < 3; axis++) complete = update_axis(state, axis) && complete;
    }
    return complete;
}
int actor_step_angles_publish(u8 *state, float value) {
    int complete = 1;
    if (state != 0) {
        complete = update_angles(state);
        publish_transform((ActorStepAnglesPublishOwner *)state);
        if (complete) *(float *)(state + 0x190) = value;
    }
    return complete;
}

/* --- 0x80167034: minimum per-frame step (0xB6) in the direction of the remaining s16 delta --- */

/* Minimum per-frame step (0xB6) in the direction of the remaining s16 delta. */
static inline int step_sign(AngleStepMinimumState *state, unsigned int axis)
{
    int step = 0;

    if (state != 0 && axis < 3) {
        s16 delta = (s16)(state->target[axis] - state->current[axis]);
        if (delta < 0) {
            step = -0xB6;
        } else if (delta > 0) {
            step = 0xB6;
        }
    }
    return step;
}

/* Same computation as angle_triple_set_steps, inlined here by the retail compiler. */
static inline void set_steps(AngleStepMinimumState *state, int value)
{
    int i;
    s16 divisor;

    if (state == 0) {
        return;
    }
    if (value <= 0) {
        value = 1;
    }
    divisor = (s16)value;

    for (i = 0; i < 3; i++) {
        s16 delta = (s16)(state->target[i] - state->current[i]);

        state->step[i] = (s16)(delta / divisor);
        if (state->step[i] == 0 && delta != 0) {
            state->step[i] = step_sign(state, i);
        }
    }
}

void angle_step_minimum(AngleStepMinimumState *state, int *target, int value, f32 *previous_speed)
{
    if (state != 0) {
        memset(state->step, 0, 0xC);
        state->progress_64 = 0.0f;
        state->progress_60 = 0.0f;
        state->progress_5C = 0.0f;
        state->current[0] = (s16)state->current[0];
        state->current[1] = (s16)state->current[1];
        state->current[2] = (s16)state->current[2];
        state->target[0] = (s16)target[0];
        state->target[1] = (s16)target[1];
        state->target[2] = (s16)target[2];
        set_steps(state, value);
        if (previous_speed != 0) {
            *previous_speed = state->speed_190;
        }
        state->speed_190 = state->speed_190 * 0.5f;
    }
}

/* --- 0x801671C0: sync an actor's collision volume list to its position and rotation --- */

#define ACTOR_SYNC_COLLISION_LIST_CHILD(owner) ((ActorStepAnglesPublishChild *)HOST((owner)->child_1BC))

/*
 * Departure from the decomp: the actor (a 0x270-byte payload) keeps its retail
 * layout, so its volume list slot (+0x1BC) holds a guest address (guest.h); the list
 * (collision_list_from_tree) keeps its retail 0x34-byte header too (collision_list_update_world's override), so its
 * position (+0x18) and rotation (+0x20) pointers are guest addresses, read through
 * HOST().
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 */

void actor_sync_collision_list(ActorStepAnglesPublishOwner *owner)
{
    ActorStepAnglesPublishChild *child;
    Vec3f *position;
    float x;
    float y;
    float z;

    if (owner == 0) {
        return;
    }
    if (owner->child_1BC == 0) {
        return;
    }

    child = ACTOR_SYNC_COLLISION_LIST_CHILD(owner);
    position = (Vec3f *)HOST(child->position_18);
    x = owner->position_38.x;
    y = owner->position_38.y;
    z = owner->position_38.z;
    position->z = z;
    position->y = y;
    position->x = x;

    ((u32 *)HOST(ACTOR_SYNC_COLLISION_LIST_CHILD(owner)->values_20))[0] = owner->value_44;
    ((u32 *)HOST(ACTOR_SYNC_COLLISION_LIST_CHILD(owner)->values_20))[1] = owner->value_48;
    ((u32 *)HOST(ACTOR_SYNC_COLLISION_LIST_CHILD(owner)->values_20))[2] = owner->value_4C;
    collision_list_update_world(ACTOR_SYNC_COLLISION_LIST_CHILD(owner));
}

/* --- 0x80167244: find the Ninja object whose material carries a key --- */

#define SWAP_U32(value) \
    ((((value) & 0xFF00FF00u) >> 8) | (((value) & 0x00FF00FFu) << 8))

/*
 * Departure from the decomp: the model file keeps its retail layout, so an object's model,
 * child and sibling and a model's polygon list are guest addresses (model_chunk_apply_pof0),
 * read with HOST(); the material word is recovered from the converter's 16-bit
 * host order (see SWAP_U32).
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * Depth first, sibling before child: an object matches when the first material
 * chunk (types 0x14..0x17) of its model's polygon list holds `key` in the low 24
 * bits of its type's colour word.
 */

/* Retail swaps the material word it reads big-endian, which gives the four bytes'
 * little-endian value. The model converter put the polygon list in host order as
 * 16-bit units (model_data.c), so a native read gives the bytes as b2 b3 b0 b1;
 * swapping the bytes within each half gives retail's b3 b2 b1 b0. */

NinjaTreeFindMaterialKeyNode *ninja_tree_find_material_key(NinjaTreeFindMaterialKeyNode *node, u32 key)
{
    NinjaTreeFindMaterialKeyNode *result = 0;
    NinjaTreeFindMaterialKeyRecord *record;
    u32 value;

    if (node != 0) {
        if (node->owner_04 != 0) {
            NinjaTreeFindMaterialKeyOwner *model = (NinjaTreeFindMaterialKeyOwner *)HOST(node->owner_04);
            record = ninja_find_chunk_in_range((s16 *)HOST(model->cursor_04), 0x14, 0x17);
            if (record != 0) {
                value = 0;
                switch ((u8)record->type) {
                case 0x14:
                    value = SWAP_U32(record->field_04) & 0xFFFFFF;
                    break;
                case 0x15:
                case 0x16:
                    value = SWAP_U32(record->field_08) & 0xFFFFFF;
                    break;
                case 0x17:
                    value = SWAP_U32(record->field_0C) & 0xFFFFFF;
                    break;
                }

                if (value == key) {
                    result = node;
                }
            }
        }

        if (result == 0 && node->child_30 != 0) {
            result = ninja_tree_find_material_key((NinjaTreeFindMaterialKeyNode *)HOST(node->child_30), key);
        }
        if (result == 0 && node->child_2C != 0) {
            result = ninja_tree_find_material_key((NinjaTreeFindMaterialKeyNode *)HOST(node->child_2C), key);
        }
    }

    return result;
}

/* --- 0x80167374: discard an actor's pending angle deltas --- */

/*
 * actor_angle_deltas_discard: discard an actor's pending angle deltas.
 *
 * Game: subtracts the two pending deltas (+0x60, +0x64) from the model's angles and clears them
 *   and the values at +0x54 and +0x58.
 * In: the actor.
 * Out: none.
 * Side effects: writes the link and the model's angles.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void actor_angle_deltas_discard(ActorAngleDeltasDiscardObject *object) {
    ActorAngleDeltasDiscardState *state = ((ActorAngleDeltasDiscardState *)skies_host_address(object->state_1D8));

    if (state == 0) {
        return;
    }
    if (state->node_84 == 0) {
        return;
    }
    if (((ActorAngleDeltasDiscardNode *)skies_host_address(state->node_84))->counters_2C == 0) {
        return;
    }

    node_angles_edit(&((ActorAngleDeltasDiscardCounters *)skies_host_address(((ActorAngleDeltasDiscardNode *)skies_host_address(state->node_84))->counters_2C))->first_14);
    ((ActorAngleDeltasDiscardCounters *)skies_host_address(((ActorAngleDeltasDiscardNode *)skies_host_address(state->node_84))->counters_2C))->first_14 -= state->first_delta_60;
    ((ActorAngleDeltasDiscardCounters *)skies_host_address(((ActorAngleDeltasDiscardNode *)skies_host_address(state->node_84))->counters_2C))->second_18 -= state->second_delta_64;
    state->pending_58 = 0;
    state->pending_54 = 0;
    state->second_delta_64 = 0;
    state->first_delta_60 = 0;
}

/* --- 0x801673D8: put an actor on a named floor mesh --- */

/*
 * actor_snap_to_named_floor: put an actor on a named floor mesh.
 *
 * Game: calls ground_floor_named_mesh for the actor's position (+0x38) with its collision resource
 *   (+0x1B8).
 * In: actor, mesh id.
 * Out: the callee's answer, or 0 without a resource.
 * Side effects: may write the position.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
int actor_snap_to_named_floor(ActorSnapToNamedFloorObject *object, unsigned int value) {
    if (object != 0 && object->field_1B8 != 0) {
        return ((int (*)(void *, void *, int, int))ground_floor_named_mesh)(
            (u8 *)object + 0x38,
            ((void *)skies_host_address(object->field_1B8)),
            0xFFFF,
            (u16)value
        );
    }

    return 0;
}

/* --- 0x80167428: find an indexed 12-byte entry along an actor chain --- */

#define ARRAY(node) ((ActorChainFindEntryVecArray *)HOST(((ActorChainFindEntryVecOwner *)HOST((node)->owner_1C8))->array_020))

/*
 * Departure from the decomp: the actor (a 0x270-byte payload) keeps its retail layout, so its
 * field record (+0x1C8) and next actor (+0x1D0) slots hold guest addresses
 * (guest.h); so do the record's +0x20 list and the list's items word, which the
 * model relocation (model_load_relocate_mld, model_file_relocate_texture_list) leaves as guest addresses in the
 * file's retail 8-byte {items, count} list.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * Returns the index'th 12-byte element of the first actor along the +0x1D0 chain
 * whose record's +0x20 array holds that index, or 0.
 */

ActorChainFindEntryVec *actor_chain_find_entry(ActorChainFindEntryNode *root, u32 index)
{
    ActorChainFindEntryNode *node;
    ActorChainFindEntryVecArray *array;

    array = ARRAY(root);
    if (index < array->count) {
        return &((ActorChainFindEntryVec *)HOST(array->items))[index];
    }

    for (node = (ActorChainFindEntryNode *)HOST(root->next_1D0); node != 0; node = (ActorChainFindEntryNode *)HOST(node->next_1D0)) {
        array = ARRAY(node);
        if (index < array->count) {
            return &((ActorChainFindEntryVec *)HOST(array->items))[index];
        }
    }

    return 0;
}

/* --- 0x8016748C: find a texture name in an actor chain's texture lists --- */

#define ACTOR_CHAIN_FIND_TEXTURE_NAME_TABLE(node) ((ActorChainFindTextureNameTable *)HOST((node)->table_100))

#define NAME(entry) ((const char *)HOST((entry)->name))

#define KEY(key) ((const char *)HOST(*(const GuestPtr *)(key)))

/*
 * Departure from the decomp: the actors (0x270-byte payloads) keep their retail layout, so
 * their texture list (+0x100) and next-actor (+0x1D0) slots hold guest addresses
 * (guest.h), read through HOST(). The lists and their 12-byte name records keep
 * their retail layout (as texture_cache_register_list reads them): the entries word and each
 * record's name word are guest addresses. `key` points at such a name record (the
 * record list's first entry, or the one cached at script state +0x74), so its first
 * word is the guest address of the name too.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * Returns the first record, in the root's list and then along the +0x1D0 chain,
 * whose name is a prefix of the key's name (compared over the record name's
 * length), or null.
 */

ActorChainFindTextureNameEntry *actor_chain_find_texture_name(ActorChainFindTextureNameNode *root, const char **key)
{
    u32 index;
    ActorChainFindTextureNameNode *node;
    ActorChainFindTextureNameEntry *entry;

    for (index = 0; index < ACTOR_CHAIN_FIND_TEXTURE_NAME_TABLE(root)->count; index++) {
        entry = &((ActorChainFindTextureNameEntry *)HOST(ACTOR_CHAIN_FIND_TEXTURE_NAME_TABLE(root)->entries))[index];
        if (fn_8025EF48(NAME(entry), KEY(key), strlen(NAME(entry))) == 0) {
            return entry;
        }
    }

    for (node = (ActorChainFindTextureNameNode *)HOST(root->next_1D0); node != 0; node = (ActorChainFindTextureNameNode *)HOST(node->next_1D0)) {
        for (index = 0; index < ACTOR_CHAIN_FIND_TEXTURE_NAME_TABLE(node)->count; index++) {
            entry = &((ActorChainFindTextureNameEntry *)HOST(ACTOR_CHAIN_FIND_TEXTURE_NAME_TABLE(node)->entries))[index];
            if (fn_8025EF48(NAME(entry), KEY(key), strlen(NAME(entry))) == 0) {
                return entry;
            }
        }
    }

    return 0;
}

/* --- 0x80167578: find an indexed model chunk along an actor chain, return its payload --- */

#define ACTOR_CHAIN_CHUNK_PAYLOAD_TABLE(node) ((ActorChainChunkPayloadEntryTable *)HOST(((ActorChainChunkPayloadEntryOwner *)HOST((node)->owner_1C8))->table_014))

/*
 * Departure from the decomp: the actor (a 0x270-byte payload) keeps its retail layout, so its field record
 * (+0x1C8) and next actor (+0x1D0) slots hold guest addresses (guest.h); so do the
 * record's +0x14 table (a count and 4-byte items, as the model relocation model_load_relocate_mld
 * leaves it) and its items.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * Returns the address eight bytes into the index'th non-null entry of the first actor
 * along the +0x1D0 chain whose record's +0x14 table has one, or 0.
 */

void *actor_chain_chunk_payload(ActorChainFindEntryNode *root, s32 index)
{
    ActorChainFindEntryNode *node;
    ActorChainChunkPayloadEntryTable *table;
    ActorChainChunkPayloadEntry *entry;

    table = ACTOR_CHAIN_CHUNK_PAYLOAD_TABLE(root);
    if (table->count > index) {
        table = (ActorChainChunkPayloadEntryTable *)((u8 *)table + index * 4);
        entry = (ActorChainChunkPayloadEntry *)HOST(table->entries[0]);
    } else {
        entry = 0;
    }
    if (entry != 0) {
        return (u8 *)entry + 8;
    }

    for (node = (ActorChainFindEntryNode *)HOST(root->next_1D0); node != 0; node = (ActorChainFindEntryNode *)HOST(node->next_1D0)) {
        table = ACTOR_CHAIN_CHUNK_PAYLOAD_TABLE(node);
        if (table->count > index) {
            table = (ActorChainChunkPayloadEntryTable *)((u8 *)table + index * 4);
            entry = (ActorChainChunkPayloadEntry *)HOST(table->entries[0]);
        } else {
            entry = 0;
        }
        if (entry != 0) {
            return (u8 *)entry + 8;
        }
    }

    return 0;
}

/* --- 0x80167604: find an indexed model chunk along an actor chain, return its first word --- */

#define ACTOR_CHAIN_CHUNK_FIRST_WORD_TABLE(node) ((ActorChainChunkPayloadEntryTable *)HOST(((ActorChainChunkPayloadEntryOwner *)HOST((node)->owner_1C8))->table_014))

/*
 * Departure from the decomp: the actor (a 0x270-byte payload) keeps its retail layout, so its field record
 * (+0x1C8) and next actor (+0x1D0) slots hold guest addresses (guest.h); so do the
 * record's +0x14 table (a count and 4-byte items, as the model relocation model_load_relocate_mld
 * leaves it) and its items and the entry's first word, which model_file_resolve_chunk resolves
 * to the guest address of the chunk a model reference names.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * Returns the first word (as an address) of the index'th non-null entry of the first
 * actor along the +0x1D0 chain whose record's +0x14 table has one, or 0.
 */

void *actor_chain_chunk_first_word(ActorChainFindEntryNode *root, s32 index)
{
    ActorChainFindEntryNode *node;
    ActorChainChunkPayloadEntryTable *table;
    ActorChainChunkFirstWordEntry *entry;

    table = ACTOR_CHAIN_CHUNK_FIRST_WORD_TABLE(root);
    if (table->count > index) {
        table = (ActorChainChunkPayloadEntryTable *)((u8 *)table + index * 4);
        entry = (ActorChainChunkFirstWordEntry *)HOST(table->entries[0]);
    } else {
        entry = 0;
    }
    if (entry != 0) {
        return HOST(entry->value_000);
    }

    for (node = (ActorChainFindEntryNode *)HOST(root->next_1D0); node != 0; node = (ActorChainFindEntryNode *)HOST(node->next_1D0)) {
        table = ACTOR_CHAIN_CHUNK_FIRST_WORD_TABLE(node);
        if (table->count > index) {
            table = (ActorChainChunkPayloadEntryTable *)((u8 *)table + index * 4);
            entry = (ActorChainChunkFirstWordEntry *)HOST(table->entries[0]);
        } else {
            entry = 0;
        }
        if (entry != 0) {
            return HOST(entry->value_000);
        }
    }

    return 0;
}

/* --- 0x80167690: apply an actor's animation offset for one update --- */

/*
 * Departure from the decomp: the actor (a 0x270-byte payload) keeps its retail layout, so its model
 * (+0xE4) and animation (+0xE8) slots hold guest addresses (guest.h): the model's is
 * saved and restored as it is, the animation goes to follower_sample_offset through HOST(). The
 * decomp's 8-byte pointers moved +0x16C..+0x18C.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * Without an actor or model returns. Saves the transform block (+0x38), the offset
 * vector (+0xB4) and the turn words (+0xC0); adds the animation's position and
 * rotation at the current frame (follower_sample_offset) into the transform, runs route_object_draw_deferred_fog
 * with mode 1 and phase 0, then restores everything it changed.
 */

void actor_apply_animation_offset(ActorApplyAnimationOffsetObject *object)
{
    ActorApplyAnimationOffsetOutput output;
    Vec3f offset;
    Vec3f *saved_offset;
    ActorApplyAnimationOffsetOutput saved;
    f32 x;
    f32 y;
    f32 z;
    f32 out_z;
    f32 pos_z;
    f32 pos_x;
    f32 pos_y;
    f32 out_x;
    f32 out_y;
    s32 turn_x;
    s32 turn_y;
    s32 turn_z;
    GuestPtr animation;
    s16 mode;
    s16 phase;

    if (object == 0) {
        return;
    }
    animation = object->animation_E4;
    if (animation == 0) {
        return;
    }
    words_copy_block(&saved, &object->transform_38, sizeof(saved));
    saved_offset = &offset;
    x = object->offset_B4.x;
    y = object->offset_B4.y;
    saved_offset->y = y;
    saved_offset->z = object->offset_B4.z;
    saved_offset->x = x;
    turn_x = object->turn_C0[0];
    turn_y = object->turn_C0[1];
    turn_z = object->turn_C0[2];
    follower_sample_offset(&output, object, HOST(object->context_E8), object->frame_18C);
    pos_z = object->transform_38.position.z;
    out_z = output.position.z;
    pos_x = object->transform_38.position.x;
    pos_y = object->transform_38.position.y;
    out_x = output.position.x;
    out_y = output.position.y;
    z = pos_z + out_z;
    y = pos_y + out_y;
    x = pos_x + out_x;
    object->transform_38.position.z = z;
    object->transform_38.position.y = y;
    object->transform_38.position.x = x;
    object->transform_38.rotation[0] += output.rotation[0];
    object->transform_38.rotation[1] += output.rotation[1];
    object->transform_38.rotation[2] += output.rotation[2];
    mode = object->mode_16C;
    phase = object->phase_16E;
    object->mode_16C = 1;
    object->phase_16E = 0;
    route_object_draw_deferred_fog(object);
    object->mode_16C = mode;
    object->phase_16E = phase;
    z = saved_offset->z;
    y = saved_offset->y;
    x = saved_offset->x;
    object->offset_B4.z = z;
    object->offset_B4.y = y;
    object->offset_B4.x = x;
    object->turn_C0[0] = turn_x;
    object->turn_C0[1] = turn_y;
    object->turn_C0[2] = turn_z;
    words_copy_block(&object->transform_38, &saved, sizeof(saved));
    object->animation_E4 = animation;
}
