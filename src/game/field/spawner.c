/*
 * spawner: particle spawners and their falling particles.
 */

#include "guest.h"
#include "vec3f.h"
#include "field_message_queue.h"
#include "field_actor.h"

typedef unsigned short u16;

typedef signed int s32;
typedef unsigned int u32;
typedef float f32;
typedef signed short s16;
typedef unsigned char u8;
typedef signed char s8;

typedef struct FallingParticleMoveObject {
    char pad_000[0x38];
    f32 x_038;
    f32 y_03c;
    f32 z_040;
    s32 rot_044[3];
    char pad_050[0x0C];
    f32 field_05c;
    f32 field_060;
    f32 field_064;
    char pad_068[0x58];
    s32 velocity_c0;
    s32 velocity_c4;
    char pad_c8[0x3C];
    f32 x_104;
    f32 y_108;
    f32 z_10c;
    s32 field_110;
    char pad_114[0x40];
    f32 field_154;
    f32 field_158;
    f32 field_15c;
    f32 field_160;
    char pad_164[0x54];
    GuestPtr pending_1b8;
    char pad_1bc[0x90];
    f32 field_24c;
} FallingParticleMoveObject;

typedef struct ParticleGridMoveDrawObject {
    char pad_000[0x38];
    f32 x_038;
    f32 y_03c;
    f32 z_040;
    u32 rot_044;
    u32 rot_048;
    char pad_04c[0x10];
    f32 field_05c;
    f32 field_060;
    f32 field_064;
    char pad_068[0x58];
    u32 velocity_c0;
    u32 velocity_c4;
    char pad_c8[0x1C];
    GuestPtr field_0e4;
    char pad_0e8[0x1C];
    f32 reset_x_104;
    f32 reset_y_108;
    f32 reset_z_10c;
    char pad_110[0xA8];
    GuestPtr pending_1b8;
    char pad_1bc[0x40];
    s16 field_1fc;
    char pad_1fe[0x3E];
    u32 field_23c;
    char pad_240[0x0C];
    f32 field_24c;
    char pad_250[0x0C];
    GuestPtr field_25c;
    GuestPtr field_260;
} ParticleGridMoveDrawObject;

typedef struct Entry { Vec3f velocity; int countdown; } Entry;

typedef struct Owner {
    u8 pad[0x5C]; Vec3f velocity;
    u8 pad68[0x118]; int countdown;
    u8 pad184[0x78]; short count,field1FE,interval,duration,batch;
    u8 pad206[0x4E]; float scale;
    u8 pad258[4]; unsigned int entries /* guest address: Entry * */; unsigned int positions /* guest address: Vec * */;
} Owner;

typedef struct SpawnerCmdSequenceSource {
    s16 field_2;
    s16 field_0;
} SpawnerCmdSequenceSource;

typedef struct SpawnerCmdSequenceDest {
    u8 pad0[0x260];
    GuestPtr field_260;
} SpawnerCmdSequenceDest;

typedef struct SpawnerCmdKindFallingParticleDest {
    u8 pad0[0x1ed];
    u8 field_1ed;
    u8 pad1ee[0x7a];
    GuestPtr field_268;
} SpawnerCmdKindFallingParticleDest;

typedef struct SpawnerCommandTimingSource {
    u8 pad0[0x14];
    s16 field_16;
    s16 field_14;
    s16 field_1a;
    s16 field_18;
    u16 field_1e;
    s16 field_1c;
} SpawnerCommandTimingSource;

typedef struct SpawnerCommandTimingDest {
    u8 pad0[0x1ec];
    u8 field_1ec;
    u8 pad1ed[0x1];
    u8 field_1ee;
    u8 field_1ef;
    u8 pad1f0[0xe];
    s16 field_1fe;
    s16 field_200;
    u8 pad202[0x2];
    s16 field_204;
    u8 pad206[0x26];
    u16 field_22c;
    u8 pad22e[0x36];
    GuestPtr field_264;
} SpawnerCommandTimingDest;

typedef struct ParticleGridAllocateSphereMotion {
    f32 velocity[3];
    s32 countdown_0C;
} ParticleGridAllocateSphereMotion;

typedef struct ParticleGridAllocateSphereActor {
    u8 pad_000[0x38];
    Vec3f position_038;
    u8 pad_044[0x13C];
    s32 count_180;
    u8 pad_184[0x78];
    s16 count_1FC;
    s16 total_1FE;
    s16 value_200;
    u8 pad_202[0x4E];
    f32 scale_250;
    u8 pad_254[8];
    unsigned int motions_25C /* guest address: ParticleGridAllocateSphereMotion * */;
    unsigned int positions_260 /* guest address: Vec3 * */;
} ParticleGridAllocateSphereActor;

typedef struct SpawnedFallingParticleTaskSpec {
    f32 base_00;
    f32 range_04;
    f32 x_08;
    f32 z_0C;
    u16 id_12; /* skies: retail +0x12, at host +0x10 in the host-order word */
    s16 count_10; /* skies: retail +0x10, at host +0x12 */
} SpawnedFallingParticleTaskSpec;

typedef struct SpawnedFallingParticleTaskEntry {
    u32 value_00;
} SpawnedFallingParticleTaskEntry;

typedef struct SpawnedFallingParticleTaskList {
    u32 count_00;
    GuestPtr entries_04[1];
} SpawnedFallingParticleTaskList;

typedef struct SpawnedFallingParticleTaskNode {
    u8 pad_00[0x14];
    GuestPtr list_14;
} SpawnedFallingParticleTaskNode;

typedef struct SpawnedFallingParticleTaskActor {
    u8 pad_000[0x1C];
    f32 timer_01C;
    u8 pad_020[0x18];
    f32 position_038[3];
    u8 pad_044[0x1C];
    f32 value_060;
    u8 pad_064[0x80];
    u32 value_0E4;
    u8 pad_0E8[0x1C];
    f32 anchor_104[3];
    s32 value_110;
    u8 pad_114[0x44];
    f32 value_158;
    f32 value_15C;
    f32 value_160;
    u8 pad_164[0x1C];
    s32 count_180;
    u8 pad_184[0x34];
    GuestPtr handle_1B8;
    u8 pad_1BC[0x0C];
    GuestPtr node_1C8;
    u8 pad_1CC[0x80];
    f32 value_24C;
    u8 pad_250[0x18];
    GuestPtr spec_268;
} SpawnedFallingParticleTaskActor;

typedef struct SpawnedFallingParticleTaskOwner {
    u8 pad_000[0x202];
    s16 count_202;
    u8 pad_204[0x28];
    u16 flags_22C;
} SpawnedFallingParticleTaskOwner;

typedef struct SpawnedFallingParticleTaskParent {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 pad_19[0x0B];
    SpawnedFallingParticleTaskOwner *owner_24;
} SpawnedFallingParticleTaskParent;

typedef struct SpawnedFallingParticleTaskTask {
    u8 pad_00[0x08];
    SpawnedFallingParticleTaskParent *parent_08;
    u8 pad_10[0x09];
    u8 state_19;
    u8 pad_1A[0x0A];
    SpawnedFallingParticleTaskActor *actor_24;
} SpawnedFallingParticleTaskTask;

typedef struct SpawnedParticleGridTaskSpec {
    f32 base_00;
    f32 range_04;
    f32 value_08;
    f32 value_0C;
    f32 value_10;
    u32 resource_14;
    /* skies: host order by words; each retail halfword sits at offset ^ 2. */
    s16 value_1A;
    s16 count_18;
    s16 value_1E;
    s16 value_1C;
} SpawnedParticleGridTaskSpec;

typedef struct SpawnedParticleGridTaskActor {
    u8 pad_000[0x1C];
    f32 timer_01C;
    u8 pad_020[0x18];
    f32 position_038[3];
    u8 pad_044[0x1C];
    f32 value_060;
    u8 pad_064[0x80];
    u32 value_0E4;
    u8 pad_0E8[0x1C];
    f32 anchor_104[3];
    s32 value_110;
    u8 pad_114[0x44];
    f32 value_158;
    f32 value_15C;
    f32 value_160;
    u8 pad_164[0x1C];
    s32 count_180;
    u8 pad_184[0x34];
    GuestPtr handle_1B8;
    u8 pad_1BC[0x0C];
    GuestPtr node_1C8;
    u8 pad_1CC[0x30];
    s16 count_1FC;
    u8 pad_1FE[2];
    s16 value_200;
    s16 value_202;
    s16 value_204;
    u8 pad_206[0x36];
    u32 resource_23C;
    u8 pad_240[0xC];
    f32 value_24C;
    f32 value_250;
    f32 value_254;
    u8 pad_258[4];
    GuestPtr motion_25C;
    u8 pad_260[8];
    GuestPtr spec_268;
} SpawnedParticleGridTaskActor;

typedef struct SpawnedParticleGridTaskTask {
    u8 pad_00[0x08];
    SpawnedFallingParticleTaskParent *parent_08;
    u8 pad_10[0x09];
    u8 state_19;
    u8 pad_1A[0x0A];
    SpawnedParticleGridTaskActor *actor_24;
} SpawnedParticleGridTaskTask;

typedef struct SpawnedParticleTaskSpec {
    f32 base_00;
    f32 range_04;
    u16 id_0A; /* skies: retail +0x0A, at host +0x08 in the host-order word */
    s16 count_08; /* skies: retail +0x08, at host +0x0A */
} SpawnedParticleTaskSpec;

typedef struct SpawnedParticleTaskActor {
    u8 pad_000[0x1C];
    f32 timer_01C;
    u8 pad_020[0x18];
    f32 position_038[3];
    u8 pad_044[0x1C];
    f32 value_060;
    u8 pad_064[0x80];
    u32 value_0E4;
    u8 pad_0E8[0x1C];
    f32 anchor_104[3];
    u8 pad_110[0x70];
    s32 count_180;
    u8 pad_184[0x34];
    GuestPtr handle_1B8;
    u8 pad_1BC[0x0C];
    GuestPtr node_1C8;
    u8 pad_1CC[0x9C];
    GuestPtr spec_268;
} SpawnedParticleTaskActor;

typedef struct SpawnedParticleTaskTask {
    u8 pad_00[0x08];
    SpawnedFallingParticleTaskParent *parent_08;
    u8 pad_10[0x09];
    u8 state_19;
    u8 pad_1A[0x0A];
    SpawnedParticleTaskActor *actor_24;
} SpawnedParticleTaskTask;

typedef struct SpawnedParticleRandomizeConfig {
    f32 field_00;
    f32 field_04;
    f32 field_08;
    f32 field_0C;
    f32 field_10;
} SpawnedParticleRandomizeConfig;

typedef struct SpawnedParticleRandomizeObject {
    u8 pad_000[0x264];
    unsigned int config_264 /* guest address: SpawnedParticleRandomizeConfig * */;
} SpawnedParticleRandomizeObject;

typedef struct SpawnedParticleRandomizeOutput {
    u8 pad_00[0x38];
    f32 field_38;
    u8 pad_3C[0x04];
    f32 field_40;
    s32 field_44;
    s32 field_48;
    u8 pad_4C[0x04];
    f32 field_50;
    f32 field_54;
    f32 field_58;
    u8 pad_5C[0x64];
    s32 field_C0;
    s32 field_C4;
} SpawnedParticleRandomizeOutput;

typedef struct SpawnerBurstAdvanceEntry {
    u16 duration_02;
    u16 value_00;
    u8 pad_04[4];
} SpawnerBurstAdvanceEntry;

typedef struct SpawnerBurstAdvanceSequence {
    s16 mode_02;
    s16 count_00;
    SpawnerBurstAdvanceEntry entries_04[1];
} SpawnerBurstAdvanceSequence;

typedef struct SpawnerBurstAdvanceOwner {
    u8 pad_000[0x180];
    s32 field_180;
    u8 pad_184[0x78];
    s16 field_1FC;
} SpawnerBurstAdvanceOwner;

typedef struct SpawnerEmitParticlesEntry {
    s16 pad_00[2];
    s16 range_06;
    s16 base_04;
} SpawnerEmitParticlesEntry;

typedef struct SpawnerEmitParticlesConfig {
    u8 pad_00[4];
    SpawnerEmitParticlesEntry entries_04[1];
} SpawnerEmitParticlesConfig;

typedef struct SpawnerEmitParticlesOwner {
    u8 pad_00[0x19];
    s8 state_19;
} SpawnerEmitParticlesOwner;

typedef struct SpawnerEmitParticlesObject {
    u8 pad_000[0x180];
    s32 timer_180;
    u8 pad_184[0x69];
    s8 kind_1ED;
    s8 base_1EE;
    s8 range_1EF;
    u8 pad_1F0[0x0C];
    s16 index_1FC;
    s16 timer_base_1FE;
    s16 timer_range_200;
    s16 count_202;
    s16 limit_204;
    u8 pad_206[0x5A];
    GuestPtr config_260;
} SpawnerEmitParticlesObject;

typedef struct SpawnerEmitParticlesSlot {
    u8 pad_00[0x24];
    void *data_24;
} SpawnerEmitParticlesSlot;

typedef struct ParticleSpawnerTaskTask {
    u8 pad_00[0x19];
    u8 state_19;
    u8 pad_1A[0x0A];
    FieldActor *route_24;
} ParticleSpawnerTaskTask;

typedef struct ParticleSpawnerTaskSequence {
    u8 pad_00[0x04];
    u16 duration_06;
    u16 value_04;
} ParticleSpawnerTaskSequence;

typedef struct FieldRecordFindLowestFromRecord {
    u32 kind_00;
    u32 id_04;
    u32 value_08;
    u32 value_0C;
} FieldRecordFindLowestFromRecord;

typedef int (*FieldRecordFindMatchingBelowPredicate)(
    FieldRecordFindLowestFromRecord *record, void *context);

typedef struct FieldRecordRemoveTable {
    FieldRecordFindLowestFromRecord *records_00;
    u32 value_04;
    short value_08;
    short count_0A;
    short value_0C;
    short value_0E;
} FieldRecordRemoveTable;

typedef struct FieldRecordRemoveByKindRecord {
    u32 value_00;
    u32 value_04;
    u32 value_08;
    u32 value_0C;
} FieldRecordRemoveByKindRecord;

typedef struct FieldRecordRemoveByKindTable {
    FieldRecordRemoveByKindRecord *records_00;
    u32 value_04;
    short value_08;
    short count_0A;
    short value_0C;
    short value_0E;
} FieldRecordRemoveByKindTable;

typedef struct FieldMessagePostRecord {
    u32 field_00;
    u32 field_04;
    u32 field_08;
    u32 field_0C;
} FieldMessagePostRecord;

typedef struct FieldMessagePostTable {
    FieldMessagePostRecord *records_00;
    u32 value_04;
    s16 capacity_08;
    s16 write_index_0A;
    s16 base_index_0C;
    s16 end_index_0E;
} FieldMessagePostTable;

typedef struct {
    void *resource_00;
    u8 pad_04[4];
    u16 value_08;
    u16 value_0A;
    u16 value_0C;
    u16 value_0E;
} FieldRecordTableFreeState;

typedef struct FieldMessageMergePendingTable {
    FieldMessagePostRecord *records_00;
    GuestPtr pending_records_04;
    s16 capacity_08;
    s16 write_index_0A;
    s16 pending_count_0C;
    s16 end_index_0E;
} FieldMessageMergePendingTable;

_Static_assert(__builtin_offsetof(FallingParticleMoveObject, pending_1b8) == 0x1B8, "actor collision slot is retail +0x1B8");
_Static_assert(__builtin_offsetof(FallingParticleMoveObject, field_24c) == 0x24C, "actor +0x24C keeps its retail offset");
_Static_assert(sizeof(FallingParticleMoveObject) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(ParticleGridMoveDrawObject, field_0e4) == 0x0E4, "actor model slot is retail +0xE4");
_Static_assert(__builtin_offsetof(ParticleGridMoveDrawObject, pending_1b8) == 0x1B8, "actor collision slot is retail +0x1B8");
_Static_assert(__builtin_offsetof(ParticleGridMoveDrawObject, field_1fc) == 0x1FC, "actor +0x1FC keeps its retail offset");
_Static_assert(__builtin_offsetof(ParticleGridMoveDrawObject, field_23c) == 0x23C, "actor +0x23C keeps its retail offset");
_Static_assert(__builtin_offsetof(ParticleGridMoveDrawObject, field_25c) == 0x25C, "actor +0x25C slot is retail +0x25C");
_Static_assert(__builtin_offsetof(ParticleGridMoveDrawObject, field_260) == 0x260, "actor +0x260 slot is retail +0x260");
_Static_assert(sizeof(ParticleGridMoveDrawObject) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(SpawnerCmdSequenceDest, field_260) == 0x260, "actor per-kind slot is retail +0x260");
_Static_assert(sizeof(SpawnerCmdSequenceDest) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(SpawnerCmdKindFallingParticleDest, field_1ed) == 0x1ED, "actor +0x1ED keeps its retail offset");
_Static_assert(__builtin_offsetof(SpawnerCmdKindFallingParticleDest, field_268) == 0x268, "actor per-kind slot is retail +0x268");
_Static_assert(sizeof(SpawnerCmdKindFallingParticleDest) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(SpawnerCommandTimingSource, field_14) == 0x16 && __builtin_offsetof(SpawnerCommandTimingSource, field_1e) == 0x1C,
               "retail halfwords sit at offset ^ 2 in the host-order payload");
_Static_assert(__builtin_offsetof(SpawnerCommandTimingDest, field_22c) == 0x22C, "actor +0x22C keeps its retail offset");
_Static_assert(__builtin_offsetof(SpawnerCommandTimingDest, field_264) == 0x264, "actor +0x264 slot is retail +0x264");
_Static_assert(sizeof(SpawnerCommandTimingDest) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(SpawnedFallingParticleTaskNode, list_14) == 0x14, "record model list is retail +0x14");
_Static_assert(__builtin_offsetof(SpawnedFallingParticleTaskActor, value_0E4) == 0x0E4, "actor model slot is retail +0xE4");
_Static_assert(__builtin_offsetof(SpawnedFallingParticleTaskActor, count_180) == 0x180, "actor +0x180 keeps its retail offset");
_Static_assert(__builtin_offsetof(SpawnedFallingParticleTaskActor, handle_1B8) == 0x1B8, "actor collision slot is retail +0x1B8");
_Static_assert(__builtin_offsetof(SpawnedFallingParticleTaskActor, node_1C8) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(__builtin_offsetof(SpawnedFallingParticleTaskActor, value_24C) == 0x24C, "actor +0x24C keeps its retail offset");
_Static_assert(__builtin_offsetof(SpawnedFallingParticleTaskActor, spec_268) == 0x268, "actor +0x268 slot is retail +0x268");
_Static_assert(sizeof(SpawnedFallingParticleTaskActor) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(SpawnedFallingParticleTaskParent, flags_18) == 0x18, "task flags stay at +0x18 (task.h)");
_Static_assert(__builtin_offsetof(SpawnedFallingParticleTaskParent, owner_24) == 0x28, "task slot 0 is at host +0x28 (task.h)");
_Static_assert(__builtin_offsetof(SpawnedFallingParticleTaskTask, parent_08) == 0x08, "task parent is at host +0x08 (task.h)");
_Static_assert(__builtin_offsetof(SpawnedFallingParticleTaskTask, state_19) == 0x19, "task state stays at +0x19 (task.h)");
_Static_assert(__builtin_offsetof(SpawnedFallingParticleTaskTask, actor_24) == 0x28, "task slot 0 is at host +0x28 (task.h)");
_Static_assert(__builtin_offsetof(SpawnedParticleGridTaskSpec, count_18) == 0x1A && __builtin_offsetof(SpawnedParticleGridTaskSpec, value_1E) == 0x1C,
               "the key-4 spec's retail halfwords sit at offset ^ 2 in host order");
_Static_assert(__builtin_offsetof(SpawnedParticleGridTaskActor, value_0E4) == 0x0E4, "actor model slot is retail +0xE4");
_Static_assert(__builtin_offsetof(SpawnedParticleGridTaskActor, count_180) == 0x180, "actor +0x180 keeps its retail offset");
_Static_assert(__builtin_offsetof(SpawnedParticleGridTaskActor, handle_1B8) == 0x1B8, "actor collision slot is retail +0x1B8");
_Static_assert(__builtin_offsetof(SpawnedParticleGridTaskActor, node_1C8) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(__builtin_offsetof(SpawnedParticleGridTaskActor, count_1FC) == 0x1FC, "actor +0x1FC keeps its retail offset");
_Static_assert(__builtin_offsetof(SpawnedParticleGridTaskActor, resource_23C) == 0x23C, "actor +0x23C keeps its retail offset");
_Static_assert(__builtin_offsetof(SpawnedParticleGridTaskActor, motion_25C) == 0x25C, "actor +0x25C slot is retail +0x25C");
_Static_assert(__builtin_offsetof(SpawnedParticleGridTaskActor, spec_268) == 0x268, "actor +0x268 slot is retail +0x268");
_Static_assert(sizeof(SpawnedParticleGridTaskActor) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(SpawnedParticleGridTaskTask, parent_08) == 0x08, "task parent is at host +0x08 (task.h)");
_Static_assert(__builtin_offsetof(SpawnedParticleGridTaskTask, state_19) == 0x19, "task state stays at +0x19 (task.h)");
_Static_assert(__builtin_offsetof(SpawnedParticleGridTaskTask, actor_24) == 0x28, "task slot 0 is at host +0x28 (task.h)");
_Static_assert(__builtin_offsetof(SpawnedParticleTaskActor, value_0E4) == 0x0E4, "actor model slot is retail +0xE4");
_Static_assert(__builtin_offsetof(SpawnedParticleTaskActor, count_180) == 0x180, "actor +0x180 keeps its retail offset");
_Static_assert(__builtin_offsetof(SpawnedParticleTaskActor, handle_1B8) == 0x1B8, "actor collision slot is retail +0x1B8");
_Static_assert(__builtin_offsetof(SpawnedParticleTaskActor, node_1C8) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(__builtin_offsetof(SpawnedParticleTaskActor, spec_268) == 0x268, "actor +0x268 slot is retail +0x268");
_Static_assert(sizeof(SpawnedParticleTaskActor) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(SpawnedParticleTaskTask, parent_08) == 0x08, "task parent is at host +0x08 (task.h)");
_Static_assert(__builtin_offsetof(SpawnedParticleTaskTask, state_19) == 0x19, "task state stays at +0x19 (task.h)");
_Static_assert(__builtin_offsetof(SpawnedParticleTaskTask, actor_24) == 0x28, "task slot 0 is at host +0x28 (task.h)");
_Static_assert(__builtin_offsetof(SpawnerBurstAdvanceSequence, count_00) == 0x02 &&
                   __builtin_offsetof(SpawnerBurstAdvanceSequence, entries_04) == 0x04 && sizeof(SpawnerBurstAdvanceEntry) == 8,
               "retail halfwords sit at offset ^ 2 in the host-order sequence");
_Static_assert(__builtin_offsetof(SpawnerBurstAdvanceOwner, field_1FC) == 0x1FC, "actor +0x1FC keeps its retail offset");
_Static_assert(__builtin_offsetof(SpawnerEmitParticlesEntry, base_04) == 0x06, "retail halfword +0x04 sits at host +0x06");
_Static_assert(__builtin_offsetof(SpawnerEmitParticlesObject, limit_204) == 0x204, "actor +0x204 keeps its retail offset");
_Static_assert(__builtin_offsetof(SpawnerEmitParticlesObject, config_260) == 0x260, "actor +0x260 slot is retail +0x260");
_Static_assert(sizeof(SpawnerEmitParticlesObject) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(SpawnerEmitParticlesSlot, data_24) == 0x28, "task slot 0 is at host +0x28 (task.h)");
_Static_assert(__builtin_offsetof(ParticleSpawnerTaskTask, route_24) == 0x28, "task slot 0 is at host +0x28 (task.h)");
_Static_assert(__builtin_offsetof(ParticleSpawnerTaskSequence, value_04) == 0x06, "retail halfword +0x04 sits at host +0x06");
_Static_assert(sizeof(FieldMessagePostRecord) == 0x10, "a queue record is 0x10 bytes");

extern char particle_spawner_commands[];
extern FieldMessageQueue field_message_queue;
extern int field_record_scan_count;

extern s32 angle_difference_wrapped(s32 angle, s32 offset);
extern void route_task_release_models(ParticleSpawnerTaskTask *task);
extern s32 object_textures_register(FieldActor *route);
extern int fade_layer_object_shown(FallingParticleMoveObject *object);
extern void object_commands_dispatch(ParticleSpawnerTaskTask *task, void *resource, s32 mode);
extern void route_task_release(SpawnedFallingParticleTaskTask *task);
extern s32 actor_poll_sync_record(FieldActor *route);
extern SpawnerEmitParticlesSlot *route_actor_task_spawn(SpawnerEmitParticlesOwner *owner, void *callback);
extern void rotation_length_vector(Vec3f *destination, const s32 rotation[3], f32 scale);
extern void rotation_scaled_fixed_vector(Vec3f *,const int *,int,float);
extern void angle_pitch_and_yaw_of_vector(int *,const Vec3f *);
extern void words_copy_block(void *destination, void *source, s32 size);
extern void arena_free_list0(void *);
extern void arena_free_list0_clone(void *value);
extern FieldMessagePostRecord *arena_allocate_counted_list0(int count, u32 size);
extern void *arena_allocate_tracked(s32 size);
extern void route_object_draw_plain_wrapped(FallingParticleMoveObject *object);
extern int ground_floor_position(Vec3f *position, void *collision);
extern void *ground_probe_state_new(s32 first, s32 second, s32 third);
extern int game_rand(void);
extern void light_bank1_to_view_space(void);
extern void light_bank2_to_view_space(void);
extern f32 angle_cosine_16bit(s32 angle);
extern f32 angle_sine_16bit(s32 angle);
extern f32 math_signed_sqrt(double value);
extern void render_matrix_pop(void);
extern void render_matrix_push(void);
extern void primitive_draw_points(void *value, int state, f32 amount);
extern void primitive_end_points(void);
extern void primitive_begin_points_or_lines(u32 value);

void falling_particle_move(FallingParticleMoveObject *object);
void particle_grid_move_draw(ParticleGridMoveDrawObject *object);
void particle_grid_move_and_release(Owner *owner);
s32 spawner_cmd_sequence(void *unused0, SpawnerCmdSequenceDest *dest, SpawnerCmdSequenceSource *source, int index_wide);
s32 spawner_cmd_kind_falling_particle(void *unused0, SpawnerCmdKindFallingParticleDest *dest, SpawnerCmdSequenceSource *source, s32 length);
s32 spawner_cmd_kind_particle_grid(void *unused0, SpawnerCmdKindFallingParticleDest *dest, SpawnerCmdSequenceSource *source, s32 length);
s32 spawner_cmd_kind_particle(void *unused0, SpawnerCmdKindFallingParticleDest *dest, SpawnerCmdSequenceSource *source, s32 length);
s32 spawner_command_timing(void *unused0, SpawnerCommandTimingDest *dest, SpawnerCommandTimingSource *source, s32 length);
void particle_grid_allocate_sphere(ParticleGridAllocateSphereActor *actor);
void spawned_falling_particle_task(SpawnedFallingParticleTaskTask *task);
void spawned_particle_grid_task(SpawnedParticleGridTaskTask *task);
void spawned_particle_task(SpawnedParticleTaskTask *task);
void spawned_particle_randomize(SpawnedParticleRandomizeObject *object, SpawnedParticleRandomizeOutput *output);
s32 spawner_burst_advance(SpawnerBurstAdvanceOwner *owner, SpawnerBurstAdvanceSequence *sequence);
void spawner_emit_particles(SpawnerEmitParticlesOwner *owner, SpawnerEmitParticlesObject *object);
void particle_spawner_task(ParticleSpawnerTaskTask *task);
FieldRecordFindLowestFromRecord *field_record_find_lowest_from(u32 kind, u32 id, u32 minimum);
FieldRecordFindLowestFromRecord *field_record_find_lowest(u32 kind, u32 id);
FieldRecordFindLowestFromRecord *field_record_find_matching_below( FieldRecordFindMatchingBelowPredicate predicate, void *context, u32 maximum);
FieldRecordFindLowestFromRecord *field_record_find_matching( FieldRecordFindMatchingBelowPredicate predicate, void *context);
FieldRecordFindLowestFromRecord *field_record_find_first(u32 kind, u32 id);
int field_record_remove(u32 kind, u32 id, u32 value);
int field_record_remove_by_kind_id(u32 kind, u32 id);
int field_record_remove_by_kind(u32 value);
int field_message_post(u32 field0, u32 field4, u32 field8, u32 fieldC);
void field_record_table_free(void);
void field_message_merge_pending(void);
void field_message_queue_allocate(int capacity);

/* --- 0x800CAF6C: move a falling spawned particle actor --- */

/*
 * Departure from the decomp: the
 * actor (a 0x270-byte payload) keeps its retail layout, so its collision slot (+0x1B8)
 * holds a guest address (guest.h), read through HOST() and cleared with 0.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * Moves the actor by its velocity plus its drift (+0x158/+0x160, weighted by +0x24C),
 * spins it, bends its velocity along its facing, adds gravity (+0x15C), rights its
 * pitch, and grows the weight. With a collision volume, an actor outside it is put
 * back to its anchor (+0x104); still outside, it stops, comes to rest and frees the
 * volume. Then updates and draws it (fade_layer_object_shown, route_object_draw_plain_wrapped).
 */

#pragma STDC FP_CONTRACT ON /* retail: #pragma fp_contract on (decision 0013) */

void falling_particle_move(FallingParticleMoveObject *object)
{
    Vec3f direction;
    s32 angle;
    s32 other_angle;
    s32 other_angle_abs;
    s32 angle_abs;

    object->x_038 += object->field_158 * object->field_24c + object->field_05c;
    object->y_03c += object->field_060;
    object->z_040 += object->field_160 * object->field_24c + object->field_064;
    object->rot_044[0] += object->velocity_c0;
    object->rot_044[1] += object->velocity_c4;

    rotation_length_vector(&direction, object->rot_044, object->field_060);

    if (0.0f > direction.y) {
        direction.x = -direction.x;
        direction.y = -direction.y;
        direction.z = -direction.z;
    }

    if (0.0001f < direction.y) {
        object->field_05c = direction.x;
        object->field_060 += direction.y;
        object->field_064 = direction.z;
    }

    object->field_060 += object->field_15c;

    angle = angle_difference_wrapped(0x4000, object->rot_044[0]);
    other_angle = angle_difference_wrapped(0xC000, object->rot_044[0]);
    angle_abs = angle;
    if (angle_abs < 0) {
        angle_abs = -angle_abs;
    }
    other_angle_abs = other_angle;
    if (other_angle_abs < 0) {
        other_angle_abs = -other_angle_abs;
    }
    if (angle_abs > other_angle_abs) {
        angle = other_angle;
    }
    if (angle != 0) {
        object->field_110 = angle / 32;
    }
    object->velocity_c0 += object->field_110;

    if (1.0f > object->field_24c) {
        object->field_24c += 0.016666668f;
    }

    if (object->pending_1b8 != 0) {
        direction.x = object->x_038;
        direction.y = object->y_03c;
        direction.z = object->z_040;
        if (ground_floor_position(&direction, HOST(object->pending_1b8)) == 0) {
            direction.x = object->x_104;
            object->x_038 = direction.x;
            direction.z = object->z_10c;
            object->z_040 = direction.z;
            if (ground_floor_position(&direction, HOST(object->pending_1b8)) == 0) {
                object->y_03c = object->y_108;
                object->rot_044[0] += angle;
                object->field_110 = 0;
                object->velocity_c0 = 0;
                object->velocity_c4 = 0;
                object->field_064 = 0.0f;
                object->field_060 = 0.0f;
                object->field_05c = 0.0f;
                object->field_160 = 0.0f;
                object->field_15c = 0.0f;
                object->field_158 = 0.0f;
                arena_free_list0_clone(HOST(object->pending_1b8));
                object->pending_1b8 = 0;
            }
        }
    }

    fade_layer_object_shown(object);
    route_object_draw_plain_wrapped(object);
}

/* --- 0x800CB1D0: move and draw a particle grid actor --- */

/*
 * Departure from the decomp: the
 * actor (a 0x270-byte payload) keeps its retail layout, so its model (+0xE4), collision
 * (+0x1B8), motion table (+0x25C) and point array (+0x260, particle_grid_allocate_sphere) slots hold
 * guest addresses (guest.h), read through HOST(). Its +0x23C, which the decomp declares
 * `void *`, is the points' packed colour (copied from the spawn spec, spawned_particle_grid_task;
 * primitive_begin_points_or_lines takes a u32): a u32.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * Moves and spins the actor. With a collision volume, an actor outside it is put back
 * to its anchor (+0x104); still outside, it stops and frees the volume. When the actor
 * updates (fade_layer_object_shown): draws its points (colour +0x23C, +0x1FC points of size +0x24C)
 * when it has a motion table, and its model when it has one (route_object_draw_plain_wrapped).
 */

void particle_grid_move_draw(ParticleGridMoveDrawObject *object) {
    Vec3f position;

    object->x_038 += object->field_05c;
    object->y_03c += object->field_060;
    object->z_040 += object->field_064;
    object->rot_044 += object->velocity_c0;
    object->rot_048 += object->velocity_c4;

    if (object->pending_1b8 != 0) {
        position.x = object->x_038;
        position.y = object->y_03c;
        position.z = object->z_040;
        if (ground_floor_position(&position, HOST(object->pending_1b8)) == 0) {
            position.x = object->reset_x_104;
            object->x_038 = position.x;
            position.z = object->reset_z_10c;
            object->z_040 = position.z;
            if (ground_floor_position(&position, HOST(object->pending_1b8)) == 0) {
                object->y_03c = object->reset_y_108;
                object->velocity_c4 = 0;
                object->velocity_c0 = 0;
                object->field_064 = 0.0f;
                object->field_060 = 0.0f;
                object->field_05c = 0.0f;
                arena_free_list0_clone(HOST(object->pending_1b8));
                object->pending_1b8 = 0;
            }
        }
    }

    if (fade_layer_object_shown(object) != 0) {
        if (object->field_25c != 0) {
            render_matrix_push();
            light_bank1_to_view_space();
            light_bank2_to_view_space();
            primitive_begin_points_or_lines(object->field_23c);
            primitive_draw_points(HOST(object->field_260), object->field_1fc, object->field_24c);
            primitive_end_points();
            render_matrix_pop();
        }
        if (object->field_0e4 != 0) {
            route_object_draw_plain_wrapped(object);
        }
    }
}

/* --- 0x800CB338: move a particle grid and release more of it --- */

/*
 * particle_grid_move_and_release: move a particle grid and release more of it.
 *
 * Game: unreleased particles move with the owner, released ones with their own velocity; on a
 *   timer releases a random few more, each with a random life and a velocity spread about the
 *   owner's.
 * In: the owner.
 * Out: none.
 * Side effects: writes the grid; draws random numbers.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void particle_grid_move_and_release(Owner *owner)
{
    int rotation[3];
    Entry *cursor,*last;
    Vec3f *position;
    int remaining;
    Entry *first;
    int number;
    float scale;
    remaining=owner->count;
    cursor=((Entry *)skies_host_address(owner->entries));
    position=((Vec3f *)skies_host_address(owner->positions));
    if(remaining>0) {
        float x=owner->velocity.x,y=owner->velocity.y,z=owner->velocity.z;
        do {
            if(cursor->countdown!=0) break;
            remaining--;
            cursor++;
            position->x+=x;
            position->y+=y;
            position->z+=z;
            position++;
        } while(remaining>0);
        first=cursor;
        if(remaining>0) {
            last=cursor+(remaining-1);
            do {
                remaining--;
                position->x+=cursor->velocity.x;
                position->y+=cursor->velocity.y;
                position->z+=cursor->velocity.z;
                cursor++; position++;
            } while(remaining>0);
            last->countdown--;
            if(last->countdown<=0) owner->count--;
        }
        owner->countdown--;
        if(owner->countdown<=0) {
            number=(int)(owner->batch*(3.0517578e-5f*game_rand()));
            number++;
            do {
                /* Retail walks backward and dereferences only slots at or above the base. */
                first--;
                if(((Entry *)skies_host_address(owner->entries))<=first) {
                    first->countdown=(int)(owner->duration*(3.0517578e-5f*game_rand()));
                    scale=owner->scale*(3.0517578e-5f*game_rand());
                    angle_pitch_and_yaw_of_vector(rotation,&owner->velocity);
                    rotation_scaled_fixed_vector(&first->velocity,rotation,(int)(65536.0f*(3.0517578e-5f*game_rand())),scale);
                }
            } while(--number>0);
            owner->countdown=(int)(owner->interval*(3.0517578e-5f*game_rand()));
        }
    }
}

/* --- 0x800CB610: spawner command 6: take the spawn sequence --- */

/*
 * Departure from the decomp: the spawner (a 0x270-byte actor payload) keeps
 * its retail layout, so its spawn sequence (+0x260) and spawn spec (+0x268) slots
 * hold guest addresses (guest.h): the command payload, which lies in the field
 * record's parameter list (MEM1 file data), is stored with GUEST(), as particle_spawner_task,
 * spawner_emit_particles and the spawned tasks (spawned_falling_particle_task, spawned_particle_grid_task, spawned_particle_task) read it.
 * The decomp's 8-byte pointers put +0x260 at host +0x260..+0x268 (over +0x264) and
 * +0x268 at host +0x270, past the payload. The payload is in host order by words
 * (model_data.c), so the key-6 count halfword (retail +0x00) is read at host +0x02,
 * where the word's conversion puts it. The handlers take object_commands_dispatch's four
 * arguments (owner, object, payload, length); the owner is a host pointer.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * Key 6 accepts the spawn sequence when the command length matches a 4-byte header
 * plus payload[0] 8-byte entries, storing it at +0x260; otherwise clears it and fails.
 * Keys 5/4/3 set the spawn kind byte +0x1ED to 2/1/0 and store the spec at +0x268.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

/* skies: the payload's first word in host order; retail +0x00 (the count) is at
 * host +0x02 and retail +0x02 (the sequence mode, spawner_burst_advance) at host +0x00. */

/* Spawner command handlers from table particle_spawner_commands (dispatched by
 * object_commands_dispatch from particle_spawner_task). Key 6: accepts the spawn sequence when
 * the command length matches a 4-byte header plus payload[0] 8-byte
 * entries, storing it at +0x260; otherwise clears it and fails. */
/*
 * spawner_cmd_sequence: spawner command 6: take the spawn sequence.
 *
 * Game: accepts the sequence when the command's length fits its entry count and stores it at
 *   +0x260.
 * In: owner, object, the command words, its length (16-bit).
 * Out: 1 when accepted.
 * Side effects: writes the object.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s32 spawner_cmd_sequence(void *unused0, SpawnerCmdSequenceDest *dest, SpawnerCmdSequenceSource *source, int index_wide) {
    s16 index = (s16)index_wide; /* skies: narrowed on entry, as on PowerPC */
    s32 result = 0;
    s32 value = (((source->field_0 - 1) << 3) + 12) / 4;

    if (value == index) {
        dest->field_260 = GUEST(source);
        result = 1;
    } else {
        dest->field_260 = 0;
    }

    return result;
}

/* --- 0x800CB650: spawner command 5: spawn kind 2 --- */

/*
 * spawner_cmd_kind_falling_particle: spawner command 5: spawn kind 2.
 *
 * Game: key 5 of the spawner's command list: selects spawn kind 2 (spawned_falling_particle_task)
 *   and keeps the spec payload.
 * In: the owner (unused), the spawner object, the payload, its length (unused).
 * Out: 1.
 * Side effects: writes the kind byte at +0x1ED and the payload's guest address at +0x268.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s32 spawner_cmd_kind_falling_particle(void *unused0, SpawnerCmdKindFallingParticleDest *dest, SpawnerCmdSequenceSource *source, s32 length) {
    s32 result;

    dest->field_1ed = 2;
    result = 1;
    dest->field_268 = GUEST(source);
    return result;
}

/* --- 0x800CB664: spawner command 4: spawn kind 1 --- */

/*
 * spawner_cmd_kind_particle_grid: spawner command 4: spawn kind 1.
 *
 * Game: key 4 of the spawner's command list: selects spawn kind 1 (spawned_particle_grid_task) and
 *   keeps the spec payload.
 * In: the owner (unused), the spawner object, the payload, its length (unused).
 * Out: 1.
 * Side effects: writes the kind byte at +0x1ED and the payload's guest address at +0x268.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s32 spawner_cmd_kind_particle_grid(void *unused0, SpawnerCmdKindFallingParticleDest *dest, SpawnerCmdSequenceSource *source, s32 length) {
    s32 result;

    dest->field_1ed = 1;
    result = 1;
    dest->field_268 = GUEST(source);
    return result;
}

/* --- 0x800CB678: spawner command 3: spawn kind 0 --- */

/*
 * spawner_cmd_kind_particle: spawner command 3: spawn kind 0.
 *
 * Game: key 3 of the spawner's command list: selects spawn kind 0 (spawned_particle_task) and
 *   keeps the spec payload.
 * In: the owner (unused), the spawner object, the payload, its length (unused).
 * Out: 1.
 * Side effects: writes the kind byte at +0x1ED and the payload's guest address at +0x268.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s32 spawner_cmd_kind_particle(void *unused0, SpawnerCmdKindFallingParticleDest *dest, SpawnerCmdSequenceSource *source, s32 length) {
    s32 result;

    dest->field_1ed = 0;
    result = 1;
    dest->field_268 = GUEST(source);
    return result;
}

/* --- 0x800CB68C: spawner command 2 of particle_spawner_commands: timing and capacity --- */

/*
 * Departure from the decomp: the spawner (a 0x270-byte actor payload) keeps its retail layout, so
 * its scatter spec slot (+0x264) holds a guest address (guest.h): the command payload,
 * which lies in the field record's parameter list (MEM1 file data), is stored with
 * GUEST(), as spawned_particle_randomize reads it. The decomp's 8-byte pointer store would overwrite
 * the spawn spec slot +0x268. The payload is in host order by words (model_data.c), so
 * its halfwords (+0x14..+0x1F) are declared where each word's conversion puts them
 * (each retail halfword at offset ^ 2). The handler takes object_commands_dispatch's four arguments
 * (owner, object, payload, length).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * Stores the payload at +0x264, clears the active byte +0x1EC (particle_spawner_task presets
 * it to 1) and copies the payload's flags (+0x1E) to +0x22C, timer base and range
 * (+0x14, +0x16) to +0x1FE/+0x200, burst base and range (+0x18, +0x1A) to the bytes
 * +0x1EE/+0x1EF and capacity (+0x1C) to +0x204. Returns 1.
 */

/* skies: the payload in host order by words; the halfwords of each word swap places
 * (retail +0x14 at host +0x16, +0x16 at +0x14, and so on). The five words before
 * them are floats (spawned_particle_randomize). */

/* Spawner command key 2: copies the spawn timing and capacity fields used
 * by spawner_emit_particles from the payload and clears the active byte +0x1EC. */
s32 spawner_command_timing(void *unused0, SpawnerCommandTimingDest *dest, SpawnerCommandTimingSource *source, s32 length) {
    s32 zero;
    s32 result;

    dest->field_264 = GUEST(source);
    zero = 0;
    result = 1;
    dest->field_1ec = zero;
    /* flags: bit 0 = allocate handles, bit 1 = particle_spawner_task branch */
    dest->field_22c = source->field_1e;
    /* timer base / range */
    dest->field_1fe = source->field_14;
    dest->field_200 = source->field_16;
    /* burst count base / range (bytes) */
    dest->field_1ee = source->field_18;
    dest->field_1ef = source->field_1a;
    /* capacity */
    dest->field_204 = source->field_1c;
    return result;
}

/* --- 0x800CB6D0: allocate a particle grid on concentric spheres --- */

/*
 * particle_grid_allocate_sphere: allocate a particle grid on concentric spheres.
 *
 * Game: rounds the count to rings, allocates the motion and position arrays and places the
 *   particles on rings of growing radius round the actor.
 * In: the actor.
 * Out: none.
 * Side effects: allocates; writes the actor.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void particle_grid_allocate_sphere(ParticleGridAllocateSphereActor *actor)
{
    s32 rotation[3];
    s32 count;
    s32 rings;
    s32 total;
    s32 i;
    ParticleGridAllocateSphereMotion *motion;
    Vec3f *position;
    s32 step_z;
    s32 angle;
    s32 step_ring;
    s32 k;
    s32 j;
    f32 root;
    f32 value;
    f32 step;
    f32 scale;
    f32 base_x;
    f32 base_y;
    f32 base_z;

    value = actor->count_1FC;
    root = math_signed_sqrt(value);
    count = (s32)root;
    rings = (s32)math_signed_sqrt(root);
    total = count * (rings * rings);
    actor->count_1FC = total;
    actor->total_1FE = total;
    total = (s16)total;
    scale = actor->scale_250 / (f32)rings;
    step = scale;
    motion = arena_allocate_tracked(total * sizeof(ParticleGridAllocateSphereMotion) + total * sizeof(Vec3f));
    if (motion != 0) {
        actor->motions_25C = skies_guest_address(motion);
        position = (Vec3f *)(motion + total);
        actor->positions_260 = skies_guest_address(position);
        step_z = 0x10000 / count;
        base_x = actor->position_038.x;
        base_y = actor->position_038.y;
        base_z = actor->position_038.z;
        angle = 0;
        rotation[2] = 0;
        rotation[1] = 0;
        rotation[0] = 0;
        step_ring = 0x8000 / rings;
        k = rings;
        do {
            j = rings;
            do {
                i = count;
                do {
                    rotation_scaled_fixed_vector(position, rotation, angle, scale);
                    angle += step_z;
                    position->x += base_x;
                    position->y += base_y;
                    position->z += base_z;
                    position++;
                    motion->countdown_0C = 0;
                    motion++;
                } while (--i > 0);
                rotation[0] += step_ring;
            } while (--j > 0);
            rotation[2] += step_ring;
            scale += step;
        } while (--k > 0);
    } else {
        actor->motions_25C = 0;
        actor->positions_260 = 0;
    }
    actor->count_180 = (s32)((f32)actor->value_200 * (3.0517578e-5f * (f32)game_rand()));
}

/* --- 0x800CB90C: a spawned falling particle, spawn kind 2 --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Departure from the decomp: The task's parent pointer is 8 bytes, so the padding after it is 9 bytes (the
 * decomp's 0xD put the state at +0x1D); the parent's flags stay at +0x18 and its slot 0
 * (the spawner actor) is at host +0x28, as the host header (task.h) has them. The actor
 * (a 0x270-byte copy of the spawner, spawner_emit_particles) keeps its retail layout, so its
 * collision (+0x1B8), field record (+0x1C8) and spec (+0x268, a command payload inside
 * the record's parameter list, spawner_cmd_kind_falling_particle..spawner_cmd_kind_particle) slots hold guest addresses
 * (guest.h), read through HOST(); the record's +0x14 model list and its items are guest
 * addresses too (model_data.h), and an item's first word (the model's guest address) is
 * copied into the actor's +0xE4 as it is. The spec is in host order by words
 * (model_data.c), so its halfwords (+0x10, +0x12) are declared where the word's
 * conversion puts them (offset ^ 2).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header and actor layout).
 *
 * State 0 sets up from the key-5 spec (fall speed, drift, frame count, an optional
 * collision volume when the spawner's flag 0x1 is set) and picks a random model from
 * the record's list; 1 moves for the frame count (falling_particle_move); 2 fades out and draws;
 * anything else drops the spawner's live count, frees the volume and ends the task.
 */

/* Matching-only literal ordering: place the signed-conversion bias before
 * the three float literals, as in the shared retail pool at 0x80349278.
 * The configured relinker discards this helper and the duplicate pool;
 * the target uses the existing retail constants through proven aliases. */
static double order_sdata2(void)
{
    return 4503601774854144.0;
}

/* Task for spawn kind 2 (spawner_emit_particles): the actor is a copy of the spawner
 * and spec_268 its key-5 payload. State 0 sets up from the spec, 1 moves
 * for count frames, 2 fades the timer to -1, anything else releases. */
void spawned_falling_particle_task(SpawnedFallingParticleTaskTask *task)
{
    SpawnedFallingParticleTaskActor *actor;
    SpawnedFallingParticleTaskSpec *spec;
    SpawnedFallingParticleTaskOwner *owner;
    SpawnedFallingParticleTaskList *list;
    SpawnedFallingParticleTaskEntry *entry;
    s32 index;

    actor = task->actor_24;
    if ((task->parent_08->flags_18 & 0x40) == 0) {
        owner = task->parent_08->owner_24;
    } else {
        owner = 0;
        task->state_19 = 0xFF;
    }
    switch (task->state_19) {
    /* setup: random base + range * rand() / 32768 */
    case 0:
        spec = (SpawnedFallingParticleTaskSpec *)HOST(actor->spec_268);
        actor->value_15C = actor->value_060 = spec->base_00 + spec->range_04 * (3.0517578e-5f * game_rand());
        actor->value_158 = spec->x_08;
        actor->value_160 = spec->z_0C;
        actor->value_24C = 0.0f;
        actor->count_180 = spec->count_10;
        /* spawner flag bit 0: allocate a handle */
        if ((owner->flags_22C & 1) != 0) {
            actor->handle_1B8 = GUEST(ground_probe_state_new(0xFFFF, spec->id_12, 1));
        } else {
            actor->handle_1B8 = 0;
        }
        list = (SpawnedFallingParticleTaskList *)HOST(((SpawnedFallingParticleTaskNode *)HOST(actor->node_1C8))->list_14);
        if (list->count_00 > 1) {
            index = (s32)((0.2f + list->count_00) * (3.0517578e-5f * game_rand()));
            if ((s32)list->count_00 > index) {
                entry = (SpawnedFallingParticleTaskEntry *)HOST(list->entries_04[index]);
            } else {
                entry = 0;
            }
            if (entry != 0) {
                actor->value_0E4 = entry->value_00;
            }
        }
        actor->value_110 = 0;
        actor->anchor_104[0] = actor->position_038[0];
        actor->anchor_104[1] = actor->position_038[1];
        actor->anchor_104[2] = actor->position_038[2];
        task->state_19 = 1;
        break;
    case 1:
        falling_particle_move(actor);
        actor->count_180--;
        if (actor->count_180 <= 0) {
            task->state_19 = 2;
        }
        actor->anchor_104[0] = actor->position_038[0];
        actor->anchor_104[1] = actor->position_038[1];
        actor->anchor_104[2] = actor->position_038[2];
        break;
    /* fade out over 1/30 steps, end below -1.0 */
    case 2:
        actor->timer_01C -= (1.0f / 30.0f);
        if (-1.0f > actor->timer_01C) {
            task->state_19 = 0xFF;
        } else {
            if (fade_layer_object_shown(actor) != 0) {
                route_object_draw_plain_wrapped(actor);
            }
        }
        break;
    case 0xFE:
        break;
    /* release: owner live count, handle, task */
    default:
        if (owner != 0) {
            owner->count_202--;
        }
        actor->node_1C8 = 0;
        if (actor->handle_1B8 != 0) {
            arena_free_list0_clone(HOST(actor->handle_1B8));
            actor->handle_1B8 = 0;
        }
        route_task_release(task);
        break;
    }
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x800CBBBC: a spawned particle grid, spawn kind 1 --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Departure from the decomp: The task's parent pointer is 8 bytes, so the padding after it is 9 bytes (the
 * decomp's 0xD put the state at +0x1D); the parent's flags stay at +0x18 and its slot 0
 * (the spawner actor) is at host +0x28, as the host header (task.h) has them. The actor
 * (a 0x270-byte copy of the spawner, spawner_emit_particles) keeps its retail layout, so its
 * collision (+0x1B8), field record (+0x1C8) and spec (+0x268, a command payload inside
 * the record's parameter list, spawner_cmd_kind_falling_particle..spawner_cmd_kind_particle) slots hold guest addresses
 * (guest.h), read through HOST(); the record's +0x14 model list and its items are guest
 * addresses too (model_data.h), and an item's first word (the model's guest address) is
 * copied into the actor's +0xE4 as it is. Its motion
 * table (+0x25C, particle_grid_allocate_sphere) is a guest address too. The spec's +0x14 and the actor's
 * +0x23C, which the decomp declares `void *`, are the points' packed colour (primitive_begin_points_or_lines
 * takes a u32): u32, which also puts the spec's later halfwords back at +0x18..+0x1E.
 * The spec is in host order by words (model_data.c), so those halfwords are declared
 * where each word's conversion puts them (offset ^ 2).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header and actor layout).
 *
 * State 0 sets up from the key-4 spec (rise, sizes, colour, point count, timers), lays
 * out the points (particle_grid_allocate_sphere), picks a random model from the record's list and takes
 * an optional collision volume when the spawner's flag 0x1 is set; 1 runs until the
 * first point starts (particle_grid_move_and_release, particle_grid_move_draw); 2 fades the actor while points live;
 * anything else frees the points, drops the spawner's live count, frees the volume and
 * ends the task.
 */

/* Matching-only ordering for the shared pool at 80349278; the configured
 * relinker discards these helpers and duplicate literals. */
static double order_signed_bias(void) { return 4503601774854144.0; }
static f32 order_index_bias(void) { return 0.2f; }
static f32 order_fade_step(void) { return 1.0f / 30.0f; }

/* Task for spawn kind 1 (spawner_emit_particles): a particle grid actor built by
 * particle_grid_allocate_sphere from the key-4 spec at +0x268. State 1 runs until the first
 * particle countdown starts, state 2 until count_1FC reaches 0. */
void spawned_particle_grid_task(SpawnedParticleGridTaskTask *task)
{
    SpawnedParticleGridTaskActor *actor;
    SpawnedParticleGridTaskSpec *spec;
    SpawnedFallingParticleTaskOwner *owner;
    SpawnedFallingParticleTaskList *list;
    SpawnedFallingParticleTaskEntry *entry;
    s32 index;

    actor = task->actor_24;
    if ((task->parent_08->flags_18 & 0x40) == 0) {
        owner = task->parent_08->owner_24;
    } else {
        owner = 0;
        task->state_19 = 0xFF;
    }
    switch (task->state_19) {
    case 0:
        spec = (SpawnedParticleGridTaskSpec *)HOST(actor->spec_268);
        actor->value_060 = spec->base_00 + spec->range_04 * (3.0517578e-5f * game_rand());
        actor->value_250 = spec->value_08;
        actor->value_24C = spec->value_0C;
        actor->value_254 = spec->value_10;
        actor->resource_23C = spec->resource_14;
        actor->count_1FC = spec->count_18;
        actor->value_200 = spec->value_1A;
        actor->value_202 = spec->value_1C;
        actor->value_204 = spec->value_1E;
        /* allocates motion_25C/positions_260; may leave them null */
        particle_grid_allocate_sphere(actor);
        list = (SpawnedFallingParticleTaskList *)HOST(((SpawnedFallingParticleTaskNode *)HOST(actor->node_1C8))->list_14);
        if (list->count_00 > 1) {
            index = (s32)((0.2f + list->count_00) * (3.0517578e-5f * game_rand()));
            if ((s32)list->count_00 > index) {
                entry = (SpawnedFallingParticleTaskEntry *)HOST(list->entries_04[index]);
            } else {
                entry = 0;
            }
            if (entry != 0) {
                actor->value_0E4 = entry->value_00;
            }
        }
        if ((owner->flags_22C & 1) != 0) {
            actor->handle_1B8 = GUEST(ground_probe_state_new(0xFFFF, 0xFFFF, 1));
        } else {
            actor->handle_1B8 = 0;
        }
        actor->anchor_104[0] = actor->position_038[0];
        actor->anchor_104[1] = actor->position_038[1];
        actor->anchor_104[2] = actor->position_038[2];
        task->state_19 = 1;
        break;
    case 1:
        particle_grid_move_and_release(actor);
        particle_grid_move_draw(actor);
        /* no null check on motion_25C (see PORTING) */
        if (((ParticleGridAllocateSphereMotion *)HOST(actor->motion_25C))->countdown_0C > 0) {
            task->state_19 = 2;
        }
        actor->anchor_104[0] = actor->position_038[0];
        actor->anchor_104[1] = actor->position_038[1];
        actor->anchor_104[2] = actor->position_038[2];
        break;
    case 2:
        particle_grid_move_and_release(actor);
        if (-1.0f < actor->timer_01C) {
            actor->timer_01C -= (1.0f / 30.0f);
        }
        if (actor->count_1FC <= 0) {
            task->state_19 = 0xFF;
        } else {
            particle_grid_move_draw(actor);
        }
        break;
    case 0xFE:
        break;
    /* release: particle arrays, owner live count, handle, task */
    default:
        if (actor->motion_25C != 0) {
            arena_free_list0_clone(HOST(actor->motion_25C));
        }
        if (owner != 0) {
            owner->count_202--;
        }
        actor->node_1C8 = 0;
        if (actor->handle_1B8 != 0) {
            arena_free_list0_clone(HOST(actor->handle_1B8));
            actor->handle_1B8 = 0;
        }
        route_task_release(task);
        break;
    }
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x800CBE98: a spawned particle, spawn kind 0 --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Departure from the decomp: The task's parent pointer is 8 bytes, so the padding after it is 9 bytes (the
 * decomp's 0xD put the state at +0x1D); the parent's flags stay at +0x18 and its slot 0
 * (the spawner actor) is at host +0x28, as the host header (task.h) has them. The actor
 * (a 0x270-byte copy of the spawner, spawner_emit_particles) keeps its retail layout, so its
 * collision (+0x1B8), field record (+0x1C8) and spec (+0x268, a command payload inside
 * the record's parameter list, spawner_cmd_kind_falling_particle..spawner_cmd_kind_particle) slots hold guest addresses
 * (guest.h), read through HOST(); the record's +0x14 model list and its items are guest
 * addresses too (model_data.h), and an item's first word (the model's guest address) is
 * copied into the actor's +0xE4 as it is. The spec is in host order by words
 * (model_data.c), so its halfwords (+0x08, +0x0A) are declared where the word's
 * conversion puts them (offset ^ 2).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header and actor layout).
 *
 * State 0 sets up from the key-3 spec (speed, frame count, an optional collision volume
 * when the spawner's flag 0x1 is set) and picks a random model from the record's list;
 * 1 moves for the frame count (particle_grid_move_draw); 2 fades out while moving; anything else
 * drops the spawner's live count, frees the volume and ends the task.
 */

void spawned_particle_task(SpawnedParticleTaskTask *task)
{
    SpawnedParticleTaskActor *actor;
    SpawnedParticleTaskSpec *spec;
    SpawnedFallingParticleTaskOwner *owner;
    SpawnedFallingParticleTaskList *list;
    SpawnedFallingParticleTaskEntry *entry;
    s32 index;

    actor = task->actor_24;
    if ((task->parent_08->flags_18 & 0x40) == 0) {
        owner = task->parent_08->owner_24;
    } else {
        owner = 0;
        task->state_19 = 0xFF;
    }
    switch (task->state_19) {
    case 0:
        spec = (SpawnedParticleTaskSpec *)HOST(actor->spec_268);
        actor->value_060 = spec->base_00 + spec->range_04 * (3.0517578e-5f * game_rand());
        actor->count_180 = spec->count_08;
        if ((owner->flags_22C & 1) != 0) {
            actor->handle_1B8 = GUEST(ground_probe_state_new(0xFFFF, spec->id_0A, 1));
        } else {
            actor->handle_1B8 = 0;
        }
        list = (SpawnedFallingParticleTaskList *)HOST(((SpawnedFallingParticleTaskNode *)HOST(actor->node_1C8))->list_14);
        if (list->count_00 > 1) {
            index = (s32)((0.2f + list->count_00) * (3.0517578e-5f * game_rand()));
            if ((s32)list->count_00 > index) {
                entry = (SpawnedFallingParticleTaskEntry *)HOST(list->entries_04[index]);
            } else {
                entry = 0;
            }
            if (entry != 0) {
                actor->value_0E4 = entry->value_00;
            }
        }
        actor->anchor_104[0] = actor->position_038[0];
        actor->anchor_104[1] = actor->position_038[1];
        actor->anchor_104[2] = actor->position_038[2];
        task->state_19 = 1;
        break;
    case 1:
        particle_grid_move_draw(actor);
        actor->count_180--;
        if (actor->count_180 <= 0) {
            task->state_19 = 2;
        }
        actor->anchor_104[0] = actor->position_038[0];
        actor->anchor_104[1] = actor->position_038[1];
        actor->anchor_104[2] = actor->position_038[2];
        break;
    case 2:
        actor->timer_01C -= (1.0f / 30.0f);
        if (-1.0f > actor->timer_01C) {
            task->state_19 = 0xFF;
        } else {
            particle_grid_move_draw(actor);
        }
        break;
    case 0xFE:
        break;
    default:
        if (owner != 0) {
            owner->count_202--;
        }
        actor->node_1C8 = 0;
        if (actor->handle_1B8 != 0) {
            arena_free_list0_clone(HOST(actor->handle_1B8));
            actor->handle_1B8 = 0;
        }
        route_task_release(task);
        break;
    }
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x800CC114: randomise a spawned particle --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */

/*
 * spawned_particle_randomize: randomise a spawned particle.
 *
 * Game: moves it a random distance in a random horizontal direction, and gives it a random size,
 *   two random signed spins and two random angles from the spawner's configuration.
 * In: the spawner, the particle.
 * Out: none.
 * Side effects: writes the particle; draws random numbers.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void spawned_particle_randomize(SpawnedParticleRandomizeObject *object, SpawnedParticleRandomizeOutput *output) {
    SpawnedParticleRandomizeConfig *config = ((SpawnedParticleRandomizeConfig *)skies_host_address(object->config_264));
    s32 angle = (s32)(65536.0f *
                      (3.0517578e-5f * (f32)game_rand()));
    f32 radius;
    f32 signed_range;

    radius = config->field_00 * (3.0517578e-5f * (f32)game_rand());
    output->field_38 += radius * angle_cosine_16bit(angle);
    output->field_40 += radius * angle_sine_16bit(angle);

    output->field_50 = output->field_54 = output->field_58 =
        config->field_04 +
        config->field_08 * (3.0517578e-5f * (f32)game_rand());

    if (0.4f < 3.0517578e-5f * (f32)game_rand()) {
        signed_range = -config->field_0C;
    } else {
        signed_range = config->field_0C;
    }
    output->field_C0 = (s32)(182.04445f *
                             (signed_range *
                              (3.0517578e-5f * (f32)game_rand())));

    if (0.4f < 3.0517578e-5f * (f32)game_rand()) {
        signed_range = -config->field_10;
    } else {
        signed_range = config->field_10;
    }
    output->field_C4 = (s32)(182.04445f *
                             (signed_range *
                              (3.0517578e-5f * (f32)game_rand())));

    output->field_44 = (s32)(182.04445f *
                             (360.0f *
                              (3.0517578e-5f * (f32)game_rand())));
    output->field_48 = (s32)(182.04445f *
                             (360.0f *
                              (3.0517578e-5f * (f32)game_rand())));
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x800CC3D4: advance a spawner's burst sequence --- */

/*
 * Departure from the decomp: the
 * sequence is the key-6 command payload of particle_spawner_commands (spawner_cmd_sequence), which lies in
 * the field record's parameter list and is in host order by words (model_data.c), so
 * its halfwords are declared where each word's conversion puts them (each retail
 * halfword at offset ^ 2). spawner_emit_particles passes it through HOST(). The spawner keeps
 * its retail layout (it has no pointer before +0x1FC).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009 (actor layout).
 *
 * Advances the index at +0x1FC; past the last entry holds it there (mode 0), wraps to
 * 0 (mode 1) or holds it and returns 0 (any other mode). Loads the entry's timer base
 * into +0x180 and adds a random share of its range when that is non-zero. Returns 1
 * otherwise.
 */

/* skies: host order by words; retail {u16 value; u16 duration} at +0x00/+0x02 are at
 * host +0x02/+0x00. */

/* skies: retail {s16 count; s16 mode} at +0x00/+0x02 are at host +0x02/+0x00. */

s32 spawner_burst_advance(SpawnerBurstAdvanceOwner *owner, SpawnerBurstAdvanceSequence *sequence) {
    s32 result = 1;
    s16 index;
    SpawnerBurstAdvanceEntry *entry;

    owner->field_1FC++;
    index = owner->field_1FC;

    if (sequence->count_00 <= index) {
        switch (sequence->mode_02) {
        case 0:
            owner->field_1FC = sequence->count_00 - 1;
            break;
        case 1:
            owner->field_1FC = 0;
            break;
        default:
            owner->field_1FC = sequence->count_00 - 1;
            result = 0;
            break;
        }
    }

    entry = sequence->entries_04;
    entry += owner->field_1FC;
    owner->field_180 = entry->value_00;

    if (entry->duration_02 != 0) {
        owner->field_180 +=
            (s32)(entry->duration_02 * (3.0517578e-5f * game_rand()));
    }

    return result;
}

/* --- 0x800CC4F0: emit a spawner's particles --- */

/*
 * Departure from the decomp: the spawned
 * task's slot 0 is at host +0x28, which the decomp's `pad_00[0x24]` declaration already
 * gives (task.h). The spawner (a 0x270-byte actor payload) keeps its retail layout, so
 * its spawn sequence slot (+0x260, a command payload inside its record's parameter
 * list, spawner_cmd_sequence) holds a guest address (guest.h), read through HOST(); the
 * sequence is in host order by words (model_data.c), so its entries' burst halfwords
 * are declared where each word's conversion puts them (offset ^ 2). Each
 * particle starts as a 0x270-byte copy of the spawner, guest addresses included.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header and actor layout).
 *
 * When the timer (+0x180) runs out and the spawner updates (fade_layer_object_shown): spawns a
 * random number of particles (from the sequence's current entry, or +0x1EE/+0x1EF)
 * within the live limit (+0x204 - +0x202), of the kind +0x1ED (spawned_particle_task,
 * spawned_particle_grid_task, spawned_falling_particle_task), each a copy of the spawner scattered by spawned_particle_randomize. Then
 * advances the sequence (spawner_burst_advance; at its end the owner task moves to state 3) or
 * rearms the timer from +0x1FE/+0x200.
 */

/* skies: host order by words; retail +0x04 (base) and +0x06 (range) are at host
 * +0x06 and +0x04. */

void spawner_emit_particles(SpawnerEmitParticlesOwner *owner, SpawnerEmitParticlesObject *object)
{
    s32 count;
    s32 room;
    SpawnerEmitParticlesSlot *slot;
    SpawnerEmitParticlesEntry *entry;

    object->timer_180--;
    if (object->timer_180 > 0) {
        return;
    }
    if (fade_layer_object_shown(object) != 0) {
        if (object->config_260 != 0) {
            entry = ((SpawnerEmitParticlesConfig *)HOST(object->config_260))->entries_04;
            entry = &entry[object->index_1FC];
            count = entry->base_04 + (s32)((f32)entry->range_06 * (3.0517578e-5f * (f32)game_rand()));
        } else {
            count = object->base_1EE + (s32)((f32)object->range_1EF * (3.0517578e-5f * (f32)game_rand()));
        }
        room = object->limit_204 - object->count_202;
        while (count-- > 0 && room-- > 0) {
            switch (object->kind_1ED) {
            case 0:
                slot = route_actor_task_spawn(owner, spawned_particle_task);
                break;
            case 1:
                slot = route_actor_task_spawn(owner, spawned_particle_grid_task);
                break;
            case 2:
                slot = route_actor_task_spawn(owner, spawned_falling_particle_task);
                break;
            default:
                slot = 0;
                break;
            }
            if (slot != 0) {
                words_copy_block(slot->data_24, object, 0x270);
                spawned_particle_randomize(object, slot->data_24);
                object->count_202++;
            }
        }
    }
    if (object->config_260 != 0) {
        if (spawner_burst_advance(object, (SpawnerEmitParticlesConfig *)HOST(object->config_260)) == 0) {
            owner->state_19 = 3;
        }
    } else {
        object->timer_180 = object->timer_base_1FE + (s32)((f32)object->timer_range_200 * (3.0517578e-5f * (f32)game_rand()));
    }
}

/* --- 0x800CC770: a particle spawner's task --- */

/*
 * Departure from the decomp: the task's slot
 * 0 is at host +0x28, as the host header (task.h) has it. The spawner (a 0x270-byte
 * actor payload) keeps its retail layout, so its spawn sequence slot (+0x260, a command
 * payload inside its record's parameter list, spawner_cmd_sequence) holds a guest address
 * (guest.h), read through HOST(). The sequence is in host order by words
 * (model_data.c), so its first entry's halfwords are declared where the word's
 * conversion puts them (retail +0x04 at host +0x06, +0x06 at +0x04).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header and actor layout).
 *
 * State 0 registers the textures (object_textures_register), runs the record's spawner commands
 * (object_commands_dispatch with particle_spawner_commands) and, when they set it up, follows the script
 * (actor_poll_sync_record) into 1 or 3; otherwise idles in 4. State 1 arms the first burst timer
 * from the sequence or the spawner's range; 2 emits (spawner_emit_particles) until the script
 * stops it; 3 waits for the script to restart. Ending releases the object
 * (route_task_release_models).
 */

/* skies: entry 0's word in host order (spawner_burst_advance's {u16 value; u16 duration}). */

void particle_spawner_task(ParticleSpawnerTaskTask *task) {
    FieldActor *route = task->route_24;
    ParticleSpawnerTaskSequence *sequence;
    s32 result;

    switch (task->state_19) {
    case 0:
        object_textures_register(route);
        route->enabled_1EC = 1;
        route->threshold = 3;
        object_commands_dispatch(task, particle_spawner_commands, 5);
        if (route->enabled_1EC != 1 && route->threshold != 3) {
            route->velocity.z = 0.0f;
            route->velocity.x = 0.0f;
            result = actor_poll_sync_record(route);
            switch (result) {
            case 0:
                task->state_19 =
                    ((route->slot_count_22C & 2) != 0) ? 1 : 3;
                break;
            case 1:
                task->state_19 = 1;
                break;
            case 2:
                task->state_19 = 3;
                break;
            default:
                break;
            }
        } else {
            task->state_19 = 4;
        }
        break;
    case 1:
        sequence = (ParticleSpawnerTaskSequence *)HOST(route->parent_payload_260);
        if (sequence != 0) {
            route->delay = 0;
            route->timer = sequence->value_04;
            if (sequence->duration_06 != 0) {
                route->timer +=
                    (s32)(sequence->duration_06 *
                          (3.0517578e-5f * game_rand()));
            }
        } else {
            route->timer =
                route->branch +
                (s32)(route->enabled_1EF *
                      (3.0517578e-5f * game_rand()));
        }
        task->state_19 = 2;
        /* fall through */
    case 2:
        if (actor_poll_sync_record(route) == 2) {
            task->state_19 = 3;
        } else {
            spawner_emit_particles(task, route);
        }
        break;
    case 3:
        if (actor_poll_sync_record(route) == 1) {
            task->state_19 = 1;
        }
        break;
    case 4:
    case 0xFE:
        break;
    default:
        route_task_release_models(task);
        break;
    }
}

/* --- 0x800CC9EC: find the lowest-ordered record at or above a minimum --- */

/*
 * field_record_find_lowest_from: find the lowest-ordered record at or above a minimum.
 *
 * Game: searches the field record table (field_message_queue; 16-byte records of kind, id, order in the
 *   low half of word 2) for the kind and id.
 * In: kind, id, minimum order.
 * Out: the record or 0.
 * Side effects: writes the scan counter field_record_scan_count.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
FieldRecordFindLowestFromRecord *field_record_find_lowest_from(u32 kind, u32 id, u32 minimum) {
    FieldRecordFindLowestFromRecord *record;
    FieldRecordFindLowestFromRecord *result = 0;
    u32 bestValue = 0xFFFF;
    s16 count;

    field_record_scan_count = 0;
    count = field_message_queue.count_0A;

    for (record = ((FieldRecordFindLowestFromRecord *)field_message_queue.records);
         field_record_scan_count < count;
         record++) {
        if (kind == record->kind_00 && id == record->id_04) {
            u32 value = record->value_08 & 0xFFFF;

            if (value >= minimum && value <= bestValue) {
                result = record;
                bestValue = value;
            }
        }

        field_record_scan_count++;
    }

    return result;
}

/* --- 0x800CCA6C: find the lowest-ordered record of a kind and id --- */

/*
 * field_record_find_lowest: find the lowest-ordered record of a kind and id.
 *
 * Game: as field_record_find_lowest_from without a minimum.
 * In: kind, id.
 * Out: the record or 0.
 * Side effects: writes the scan counter.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
FieldRecordFindLowestFromRecord *field_record_find_lowest(u32 kind, u32 id) {
    FieldRecordFindLowestFromRecord *record;
    FieldRecordFindLowestFromRecord *result = 0;
    u32 bestValue = 0xFFFF;
    s16 count;

    field_record_scan_count = 0;
    count = field_message_queue.count_0A;

    for (record = ((FieldRecordFindLowestFromRecord *)field_message_queue.records);
         field_record_scan_count < count;
         record++) {
        if (kind == record->kind_00 && id == record->id_04) {
            u32 value = record->value_08 & 0xFFFF;

            if (value <= bestValue) {
                result = record;
                bestValue = value;
            }
        }

        field_record_scan_count++;
    }

    return result;
}

/* --- 0x800CCAE4: find the lowest-ordered record a test accepts, under a maximum --- */

/*
 * field_record_find_matching_below: find the lowest-ordered record a test accepts, under a maximum.
 *
 * Game: calls the test for each record.
 * In: test, its context, maximum order.
 * Out: the record or 0.
 * Side effects: writes the scan counter.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
FieldRecordFindLowestFromRecord *field_record_find_matching_below(
    FieldRecordFindMatchingBelowPredicate predicate, void *context, u32 maximum) {
    FieldRecordFindLowestFromRecord *record;
    FieldRecordFindLowestFromRecord *result = 0;

    if (predicate != 0 && context != 0) {
        FieldMessageQueue *table = &field_message_queue;

        field_record_scan_count = 0;
        record = ((FieldRecordFindLowestFromRecord *)table->records);

        while (field_record_scan_count < table->count_0A) {
            if (predicate(record, context) != 0) {
                u32 value = record->value_08 & 0xFFFF;

                if (value <= maximum) {
                    result = record;
                    maximum = value;
                }
            }

            field_record_scan_count++;
            record++;
        }
    }

    return result;
}

/* --- 0x800CCB94: find the lowest-ordered record a test accepts --- */

/*
 * field_record_find_matching: find the lowest-ordered record a test accepts.
 *
 * Game: calls the test for each record.
 * In: test, its context.
 * Out: the record or 0.
 * Side effects: writes the scan counter.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
FieldRecordFindLowestFromRecord *field_record_find_matching(
    FieldRecordFindMatchingBelowPredicate predicate, void *context) {
    FieldRecordFindLowestFromRecord *record;
    FieldRecordFindLowestFromRecord *result = 0;
    u32 bestValue = 0xFFFF;

    if (predicate != 0 && context != 0) {
        FieldMessageQueue *table = &field_message_queue;

        field_record_scan_count = 0;
        record = ((FieldRecordFindLowestFromRecord *)table->records);

        while (field_record_scan_count < table->count_0A) {
            if (predicate(record, context) != 0) {
                u32 value = record->value_08 & 0xFFFF;

                if (value <= bestValue) {
                    result = record;
                    bestValue = value;
                }
            }

            field_record_scan_count++;
            record++;
        }
    }

    return result;
}

/* --- 0x800CCC48: find the first record of a kind and id --- */

/*
 * field_record_find_first: find the first record of a kind and id.
 *
 * Game: in table order.
 * In: kind, id.
 * Out: the record or 0.
 * Side effects: writes the scan counter.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
FieldRecordFindLowestFromRecord *field_record_find_first(u32 kind, u32 id) {
    FieldRecordFindLowestFromRecord *record = ((FieldRecordFindLowestFromRecord *)field_message_queue.records);

    field_record_scan_count = 0;

    while (field_record_scan_count < field_message_queue.count_0A) {
        if (kind == record->kind_00 && id == record->id_04) {
            return record;
        }

        field_record_scan_count++;
        record++;
    }

    return 0;
}

/* --- 0x800CCCA4: remove the record with a kind, id and word 2 --- */

/*
 * field_record_remove: remove the record with a kind, id and word 2.
 *
 * Game: closes the gap and lowers the count.
 * In: kind, id, word 2.
 * Out: 1 when removed.
 * Side effects: writes the table.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
int field_record_remove(u32 kind, u32 id, u32 value) {
    FieldRecordFindLowestFromRecord *record;
    int count = (*(FieldRecordRemoveTable *)&field_message_queue).count_0A;

    for (record = (*(FieldRecordRemoveTable *)&field_message_queue).records_00; count > 0;
         record++, count--) {
        if (kind == record->kind_00 && id == record->id_04 &&
            value == record->value_08) {
            int remaining = --count;

            while (remaining-- > 0) {
                FieldRecordFindLowestFromRecord *source = record + 1;

                *record = *source;
                record = source;
            }

            (*(FieldRecordRemoveTable *)&field_message_queue).count_0A = (*(FieldRecordRemoveTable *)&field_message_queue).count_0A - 1;
            (*(FieldRecordRemoveTable *)&field_message_queue).value_0E =
                (*(FieldRecordRemoveTable *)&field_message_queue).count_0A + (*(FieldRecordRemoveTable *)&field_message_queue).value_0C;
            return 1;
        }
    }

    return 0;
}

/* --- 0x800CCE0C: remove the first record of a kind and id --- */

/*
 * field_record_remove_by_kind_id: remove the first record of a kind and id.
 *
 * Game: closes the gap and lowers the count.
 * In: kind, id.
 * Out: 1 when removed.
 * Side effects: writes the table.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
int field_record_remove_by_kind_id(u32 kind, u32 id) {
    FieldRecordFindLowestFromRecord *record;
    int count = (*(FieldRecordRemoveTable *)&field_message_queue).count_0A;

    for (record = (*(FieldRecordRemoveTable *)&field_message_queue).records_00; count > 0;
         record++, count--) {
        if (kind == record->kind_00 && id == record->id_04) {
            int remaining = --count;

            while (remaining-- > 0) {
                FieldRecordFindLowestFromRecord *source = record + 1;

                *record = *source;
                record = source;
            }

            (*(FieldRecordRemoveTable *)&field_message_queue).count_0A = (*(FieldRecordRemoveTable *)&field_message_queue).count_0A - 1;
            (*(FieldRecordRemoveTable *)&field_message_queue).value_0E =
                (*(FieldRecordRemoveTable *)&field_message_queue).count_0A + (*(FieldRecordRemoveTable *)&field_message_queue).value_0C;
            return 1;
        }
    }

    return 0;
}

/* --- 0x800CCF68: remove the first record of a kind --- */

/*
 * field_record_remove_by_kind: remove the first record of a kind.
 *
 * Game: closes the gap and lowers the count.
 * In: kind.
 * Out: 1 when removed.
 * Side effects: writes the table.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
int field_record_remove_by_kind(u32 value) {
    FieldRecordRemoveByKindRecord *record;
    int count = (*(FieldRecordRemoveByKindTable *)&field_message_queue).count_0A;

    for (record = (*(FieldRecordRemoveByKindTable *)&field_message_queue).records_00; count > 0;
         record++, count--) {
        if (value == record->value_00) {
            int remaining = --count;

            while (remaining-- > 0) {
                FieldRecordRemoveByKindRecord *source = record + 1;

                *record = *source;
                record = source;
            }

            (*(FieldRecordRemoveByKindTable *)&field_message_queue).count_0A = (*(FieldRecordRemoveByKindTable *)&field_message_queue).count_0A - 1;
            (*(FieldRecordRemoveByKindTable *)&field_message_queue).value_0E =
                (*(FieldRecordRemoveByKindTable *)&field_message_queue).count_0A + (*(FieldRecordRemoveByKindTable *)&field_message_queue).value_0C;
            return 1;
        }
    }

    return 0;
}

/* --- 0x800CD0B8: post a message to the field message queue --- */

int field_message_post(u32 field0, u32 field4, u32 field8, u32 fieldC) {
    if ((*(FieldMessagePostTable *)&field_message_queue).end_index_0E < (*(FieldMessagePostTable *)&field_message_queue).capacity_08) {
        FieldMessagePostRecord *record =
            &(*(FieldMessagePostTable *)&field_message_queue).records_00[(*(FieldMessagePostTable *)&field_message_queue).write_index_0A];

        record->field_00 = field0;
        record->field_04 = field4;
        record->field_08 = field8;
        record->field_0C = fieldC;
        (*(FieldMessagePostTable *)&field_message_queue).write_index_0A++;
        (*(FieldMessagePostTable *)&field_message_queue).end_index_0E =
            (*(FieldMessagePostTable *)&field_message_queue).write_index_0A + (*(FieldMessagePostTable *)&field_message_queue).base_index_0C;
        return 1;
    }

    return 0;
}

/* --- 0x800CD11C: free the field record table --- */

/*
 * field_record_table_free: free the field record table.
 *
 * Game: frees the records and zeroes the counts.
 * In: none.
 * Out: none.
 * Side effects: frees.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void field_record_table_free(void) {
    if ((*(FieldRecordTableFreeState *)&field_message_queue).resource_00 != 0) {
        arena_free_list0((*(FieldRecordTableFreeState *)&field_message_queue).resource_00);
    }

    (*(FieldRecordTableFreeState *)&field_message_queue).resource_00 = 0;
    (*(FieldRecordTableFreeState *)&field_message_queue).value_0E = 0;
    (*(FieldRecordTableFreeState *)&field_message_queue).value_0C = 0;
    (*(FieldRecordTableFreeState *)&field_message_queue).value_0A = 0;
    (*(FieldRecordTableFreeState *)&field_message_queue).value_08 = 0;
}

/* --- 0x800CD16C: merge the field message queue's pending records --- */

/*
 * Departure from the decomp: the queue descriptor field_message_queue keeps the host layout nine units and
 * field_record_table_free declare, {records, u32 +0x04, four s16}, so the pending-range pointer
 * at +0x04 is a guest address (guest.h) that field_message_queue_allocate stores, instead of a
 * pointer that would move the four indices on a 64-bit host. The records keep their
 * retail 0x10 bytes of four u32 words.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * Returns at once when the signed pending count is zero. Otherwise it copies that
 * many records from the pending range to the active range at the write index, adds
 * the pending count to the write index, clears the pending count and mirrors the
 * write index into the end index.
 */

void field_message_merge_pending(void) {
    int count = (*(FieldMessageMergePendingTable *)&field_message_queue).pending_count_0C;

    if ((s16)count != 0) {
        FieldMessagePostRecord *destination =
            &(*(FieldMessageMergePendingTable *)&field_message_queue).records_00[(*(FieldMessageMergePendingTable *)&field_message_queue).write_index_0A];
        FieldMessagePostRecord *source =
            (FieldMessagePostRecord *)HOST((*(FieldMessageMergePendingTable *)&field_message_queue).pending_records_04);
        int remaining = count;

        do {
            *destination = *source;
            source++;
            destination++;
        } while (--remaining > 0);

        (*(FieldMessageMergePendingTable *)&field_message_queue).write_index_0A +=
            (*(FieldMessageMergePendingTable *)&field_message_queue).pending_count_0C;
        (*(FieldMessageMergePendingTable *)&field_message_queue).pending_count_0C = 0;
        (*(FieldMessageMergePendingTable *)&field_message_queue).end_index_0E =
            (*(FieldMessageMergePendingTable *)&field_message_queue).write_index_0A;
    }
}

/* --- 0x800CD1F0: allocate the field message queue --- */

/*
 * Departure from the decomp: the
 * queue descriptor field_message_queue has one host layout that nine units declare as
 * {records, u32 +0x04, four s16} (retail_data.json, type FieldRecordFindLowestFromTable) and that
 * field_record_table_free agrees with, while this unit and field_message_merge_pending declare +0x04 a second
 * record pointer, which on the host moves the four indices by four bytes. The
 * pending-range pointer at +0x04 is therefore a guest address (guest.h) in the u32
 * slot the other units see. The records keep their retail 0x10 bytes of four u32
 * words; word +0x0C carries a posted object's guest address.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * Allocates twice the capacity (narrowed to s16) of 0x10-byte records through
 * arena_allocate_counted_list0 and stores the base. On success it stores the capacity and points the
 * pending range right after the active capacity; on failure it clears the capacity.
 * It always clears the write index, the pending count and the end index.
 */

void field_message_queue_allocate(int capacity) {
    (*(FieldMessageMergePendingTable *)&field_message_queue).records_00 =
        arena_allocate_counted_list0((s16)capacity * 2, sizeof(FieldMessagePostRecord));

    if ((*(FieldMessageMergePendingTable *)&field_message_queue).records_00 != 0) {
        (*(FieldMessageMergePendingTable *)&field_message_queue).capacity_08 = capacity;
        (*(FieldMessageMergePendingTable *)&field_message_queue).pending_records_04 =
            GUEST(&(*(FieldMessageMergePendingTable *)&field_message_queue).records_00[(s16)capacity]);
    } else {
        (*(FieldMessageMergePendingTable *)&field_message_queue).capacity_08 = 0;
    }

    (*(FieldMessageMergePendingTable *)&field_message_queue).write_index_0A = 0;
    (*(FieldMessageMergePendingTable *)&field_message_queue).pending_count_0C = 0;
    (*(FieldMessageMergePendingTable *)&field_message_queue).end_index_0E = 0;
}
