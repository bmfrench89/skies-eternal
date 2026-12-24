/*
 * mld_references: descriptor task callbacks and the MLD references a battle holds..
 */

#include "battle_setup.h"
#include "battle_formation.h"
#include "guest.h"
#include "task.h"
#include "battle_resource.h"
#include "battle_files.h"
#include "battle_globals.h"
#include "battle_data.h"
#include "battle_command.h"
#include "battle_slot.h"
#include "battle_party.h"
#include "magic_record.h"
#include "item_record.h"
#include "character_record.h"
#include "game_progress.h"
#include "vec3f.h"

typedef float f32;
typedef signed short s16;
typedef signed int s32;
typedef unsigned char u8;
typedef unsigned int u32;
typedef signed char s8;
typedef unsigned short u16;

typedef struct BattleLightTaskType2Slot {
    void *field_00;
    void *field_04;
    void *field_08;
    u8 field_0C;
    char pad_0D[3];
} BattleLightTaskType2Slot;

typedef struct BattleLightTaskType2Control {
    u8 field_00;
    char pad_01[3];
    s32 field_04;
    s16 field_08;
    char pad_0A[6];
    f32 field_10;
    char pad_14[0x1C];
    f32 field_30;
    f32 field_34;
    f32 field_38;
    char pad_3C[0x0C];
    f32 field_48;
    f32 field_4C;
    char pad_50[0x14];
} BattleLightTaskType2Control;

typedef struct BattleLightTaskType2Obj {
    char pad_00[0x19];
    u8 field_19;
    char pad_1A[0x0A];
    void *field_24;
} BattleLightTaskType2Obj;

typedef struct BattleStageLightsStartListEntry {
    s8 field_00;
    char pad_01;
    s16 field_02;
    char pad_04[4];
    s16 field_08;
    char pad_0A[0x5A];
    GuestPtr field_64;
} BattleStageLightsStartListEntry;

typedef struct BattleEffectChannelsApplyControl {
    s8 field_00;
    char pad_01[3];
    s32 field_04;
    s16 field_08;
    char pad_0A[2];
    f32 field_0C;
    f32 field_10;
    f32 field_14;
    char pad_18[0x18];
    f32 field_30;
    f32 field_34;
    f32 field_38;
    f32 field_3C;
    f32 field_40;
    f32 field_44;
    f32 field_48;
    f32 field_4C;
} BattleEffectChannelsApplyControl;

typedef struct BattleStageLightStartTaskDescriptor {
    char pad_00[0x19];
    s8 field_19;
    char pad_1A[0x0A];
    void *payload;
} BattleStageLightStartTaskDescriptor;

typedef struct BattleStageLightStartTaskEntry {
    char pad_00[0x64];
} BattleStageLightStartTaskEntry;

typedef struct BattleStageLightStartTaskPayload {
    char pad_00[0x28];
    BattleStageLightStartTaskEntry copy;
    void *field_8C;
} BattleStageLightStartTaskPayload;

typedef struct BattleLoaderFetchModelArchivesTaskPayload {
    char pad_00[8];
    void *field_08;
    char pad_0C[0x80];
    s16 field_8C;
    char pad_8E[6];
    void *field_94;
    s16 field_98;
    s16 field_9A;
    void *field_9C;
    s16 field_A0;
    char pad_A2[2];
    void *field_A4;
} BattleLoaderFetchModelArchivesTaskPayload;

typedef struct BattleLoaderFetchModelArchivesTaskObject {
    char pad_00[0x18];
    u8 field_18;
    u8 field_19;
    char pad_1A[0x0A];
    BattleLoaderFetchModelArchivesTaskPayload *payload;
} BattleLoaderFetchModelArchivesTaskObject;

typedef struct BattleCharacterLoaderTaskEntry {
    s32 count_00;
    void *data_04;
    char name_08[0x14];
} BattleCharacterLoaderTaskEntry;

typedef struct BattleCharacterLoaderTaskItem {
    u8 pad_00[4];
    GuestPtr pointer_04;
    u8 pad_08[8];
} BattleCharacterLoaderTaskItem;

typedef struct BattleCharacterLoaderTaskBlock {
    u8 pad_00[4];
    s16 count_04;
    u8 pad_06[2];
    BattleCharacterLoaderTaskItem items_08[1];
} BattleCharacterLoaderTaskBlock;

typedef struct BattleCharacterLoaderTaskLoader {
    u8 pad_00[4];
    BattleCharacterLoaderTaskEntry *entries_04;
    void *handle_08;
    char name_0C[0x80];
    s16 index_8C;
    u8 pad_8E[0x12];
    s16 cursor_A0;
    u8 pad_A2[2];
    void *progress_A4;
    s8 mode_A8;
} BattleCharacterLoaderTaskLoader;

typedef struct BattleCharacterLoaderTaskTask {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 state_19;
    u8 pad_1A[0xA];
    BattleCharacterLoaderTaskLoader *loader_24;
} BattleCharacterLoaderTaskTask;

typedef struct BattleNinjaTreeFindNumberedNodeNode {
    u8 pad_00[0x2C];
    /* +0x2C first child, +0x30 next sibling */
    GuestPtr child;
    GuestPtr next;
} BattleNinjaTreeFindNumberedNodeNode;

typedef struct BattleModelRecordReadChunkValueValues {
    u32 count;
    s32 values[1];
} BattleModelRecordReadChunkValueValues;

typedef struct BattleModelRecordReadChunkValueRecord {
    char pad_00[0x1C];
    GuestPtr values;
    char pad_20[0x48];
} BattleModelRecordReadChunkValueRecord;

typedef struct BattleModelRecordReadChunkValueRoot {
    char pad_00[4];
    GuestPtr records;
} BattleModelRecordReadChunkValueRoot;

typedef struct BattleModelRecordFirstChunkItemChild {
    u32 field_0;
    GuestPtr field_4;
} BattleModelRecordFirstChunkItemChild;

typedef struct BattleModelRecordFirstChunkItemRecord {
    char pad_0[0x14];
    GuestPtr child;
    char pad_18[0x50];
} BattleModelRecordFirstChunkItemRecord;

typedef struct BattleModelRecordFirstChunkItemRoot {
    char pad_0[4];
    GuestPtr records;
} BattleModelRecordFirstChunkItemRoot;

typedef struct BattleModelSkipChunkHeadersCursor {
    GuestPtr ptr;
} BattleModelSkipChunkHeadersCursor;

typedef struct BattleModelSkipChunkHeadersChild {
    u32 count_0;
    GuestPtr cursor;
} BattleModelSkipChunkHeadersChild;

typedef struct BattleModelSkipChunkHeadersList {
    u32 count;
    GuestPtr records;
} BattleModelSkipChunkHeadersList;

typedef struct BattleResourceNodeDropReferenceState {
    char pad_0[4];
    s16 counter;
} BattleResourceNodeDropReferenceState;

typedef struct BattleResourceNodeDestroyChunk {
    u32 field_0;
    u32 field_4;
    u32 field_8;
} BattleResourceNodeDestroyChunk;

typedef struct BattleResourceNodeDestroyRecord {
    char pad_0[0x14];
    GuestPtr child;
    char pad_18[8];
    GuestPtr field_20;
    char pad_24[0x44];
} BattleResourceNodeDestroyRecord;

typedef struct BattleResourcesReadySlot {
    s32 count;
    void *payload;
    char pad_8[0x14];
} BattleResourcesReadySlot;

typedef struct BattleResourcesReadyNode {
    s32 count;
    s32 pending;
    char pad_8[8];
    struct BattleResourcesReadyNode *next;
} BattleResourcesReadyNode;

typedef struct BattleResourcesSweepPendingNode {
    s32 count;
    s32 pending;
    u8 pad_08[8];
    struct BattleResourcesSweepPendingNode *next;
} BattleResourcesSweepPendingNode;

typedef struct BattleResourcesSweepPendingEntry {
    u8 pad_00[8];
    void *payload;
    char name[0x2C];
    struct BattleResourcesSweepPendingEntry *next;
} BattleResourcesSweepPendingEntry;

typedef struct BattleResourcesFinishCleanupEntry {
    u8 pad_00[8];
    void *payload;
    char name[0x20];
    void *auxiliary;
    u8 pad_30[8];
    struct BattleResourcesFinishCleanupEntry *next;
} BattleResourcesFinishCleanupEntry;

typedef struct BattleRecordTableFindNamedPayloadSlot {
    s32 count;
    void *payload;
    char name[0x14];
} BattleRecordTableFindNamedPayloadSlot;

typedef struct BattleStartCharacterArchiveLoaderDescriptor {
    char pad_0[0x24];
    void *payload;
} BattleStartCharacterArchiveLoaderDescriptor;

typedef struct BattleLoaderReadRegistryFilesTaskEntry {
    s32 field_00;
    void *field_04;
    char field_08[0x10];
    s32 field_18;
} BattleLoaderReadRegistryFilesTaskEntry;

typedef struct BattleLoaderReadRegistryFilesTaskWork {
    char pad_00[0x4];
    BattleLoaderReadRegistryFilesTaskEntry *entries_04;
    void *owner_08;
    char path_0C[0x80];
    s16 index_8C;
} BattleLoaderReadRegistryFilesTaskWork;

typedef struct BattleLoaderReadRegistryFilesTaskTask {
    char pad_00[0x18];
    u8 flags_18;
    u8 state_19;
    char pad_1A[0xA];
    BattleLoaderReadRegistryFilesTaskWork *work_24;
} BattleLoaderReadRegistryFilesTaskTask;

typedef struct BattleArchiveLoadEntryModelTexture {
    u8 pad_00[8];
    u32 handle_08;
} BattleArchiveLoadEntryModelTexture;

typedef struct BattleArchiveLoadEntryModelChild {
    u32 cursor_00;
    GuestPtr texture_04;
} BattleArchiveLoadEntryModelChild;

typedef struct BattleArchiveLoadEntryModelResource {
    u32 handle_00;
} BattleArchiveLoadEntryModelResource;

typedef struct BattleArchiveLoadEntryModelRecord {
    u8 pad_00[0x14];
    GuestPtr child_14;
    u8 pad_18[8];
    GuestPtr resource_20;
    u8 pad_24[0x44];
} BattleArchiveLoadEntryModelRecord;

typedef struct BattleArchiveLoadEntryModelModel {
    u32 count_00;
    GuestPtr records_04;
} BattleArchiveLoadEntryModelModel;

typedef struct BattleArchiveLoadEntryModelNamedEntry {
    char name_00[0x18];
    u32 size_18;
    GuestPtr data_1C;
} BattleArchiveLoadEntryModelNamedEntry;

typedef struct BattleResourceBlockKeysUniqueEntry {
    u32 key;
    u32 data;
    u32 field_08;
    u32 field_0C;
} BattleResourceBlockKeysUniqueEntry;

typedef struct BattleResourceBlockKeysUniqueBlock {
    u32 field_00;
    s16 count_04;
    s16 field_06;
    BattleResourceBlockKeysUniqueEntry entries_08[];
} BattleResourceBlockKeysUniqueBlock;

typedef struct BattleResourceNodeFindByIdNode {
    u8 pad_00[8];
    void* payload;
    char name[0x2C];
    struct BattleResourceNodeFindByIdNode* next;
} BattleResourceNodeFindByIdNode;

typedef struct Node {
    char pad_00[0x4];
    signed short state_04;
    char pad_06[0x2];
    void *payload_08;
    char pad_0C[0x2C];
    struct Node *next_38;
} Node;

typedef struct BattleModelLoadByPathEntry {
    s32 key;
    void *payload;
    char name[0x14];
} BattleModelLoadByPathEntry;

typedef struct BattleModelLoadByPathState {
    u32 fields[2];
    void *model;
} BattleModelLoadByPathState;

typedef struct BattleSpiritRecoverEndOfRoundStats {
    u8 pad_00[6];
    s16 value_06;
    u8 pad_08[0x70];
} BattleSpiritRecoverEndOfRoundStats;

typedef struct BattlePhaseSideRanMember {
    s8 index_00;
    u8 alive_01;
    u8 level_02;
    u8 kind_03;
    u32 stats_04;
    u32 resource_08;
    u8 values_0C[6];
    u8 pad_12[2];
    u32 items_14[6];
    s16 deltas_2C[9];
    u8 flags_3E[5];
    u8 pad_43;
} BattlePhaseSideRanMember;

typedef struct BattlePhaseSideRanParty {
    s32 field_00;
    s32 field_04;
    s32 field_08;
    s16 field_0C;
    u8 field_0E;
    u8 pad_0F;
    s16 field_10;
    u8 field_12;
    u8 pad_13;
    s16 field_14;
    u8 field_16;
    u8 pad_17;
    s16 mode_18;
    u8 pad_1A[2];
    void *field_1C;
    BattlePhaseSideRanMember members_20[4];
} BattlePhaseSideRanParty;

typedef struct BattlePhaseSideRanRecord {
    u8 pad_00[0x0B];
    u8 kind_0B;
    u8 pad_0C[0x18];
    u32 stats_24;
    u8 pad_28[0x0C];
    u8 values_34[6];
    u8 pad_3A[0x22];
} BattlePhaseSideRanRecord;

typedef struct BattlePhaseSideRanStore {
    u8 pad_00[0x18];
    u32 resource_18;
    u8 pad_1C[0x44];
    u32 items_60[6];
} BattlePhaseSideRanStore;

typedef struct BattlePhaseSideRanBattle {
    BattlePhaseSideRanRecord records_00[8];
    u8 pad_2E0[0x48];
    s8 members_328[4];
    u8 pad_32C[0x1A];
    s16 counter_346;
    s16 timer_348;
    u8 pad_34A[6];
    s32 value_350;
    u8 pad_354[0x3C0];
    u8 copy_714[0x140];
} BattlePhaseSideRanBattle;

typedef struct BattlePhaseSideRanDisplay {
    u8 pad_00[0xC8];
    u32 flags_C8;
} BattlePhaseSideRanDisplay;

typedef struct BattlePhaseVictoryResultsItem {
    s16 id_00;
    s8 count_02;
    u8 pad_03;
} BattlePhaseVictoryResultsItem;

typedef struct BattlePhaseVictoryResultsEntry {
    s8 slot_00;
    u8 active_01;
    u8 element_02;
    u8 level_03;
    s32 exp_04;
    s32 value_08;
    u8 stats_0C[6];
    u8 pad_12[2];
    s32 values_14[6];
    s16 deltas_2C[9];
    u8 flags_3E[5];
    u8 pad_43;
} BattlePhaseVictoryResultsEntry;

typedef struct BattlePhaseVictoryResultsResult {
    s32 share_00;
    s32 level_04;
    s32 gold_08;
    BattlePhaseVictoryResultsItem items_0C[3];
    s16 flags_18;
    u8 pad_1A[2];
    void *field_1C;
    BattlePhaseVictoryResultsEntry entries_20[4];
} BattlePhaseVictoryResultsResult;

typedef struct BattlePhaseVictoryResultsRecord {
    u8 pad_00[0x0B];
    u8 level_0B;
    u8 pad_0C[2];
    s8 value_0E;
    u8 pad_0F[0x0B];
    s16 value_1A;
    s16 value_1C;
    s16 value_1E;
    u8 pad_20[4];
    s32 exp_24;
    u8 pad_28[4];
    u8 flags_2C[5];
    u8 pad_31[3];
    u8 stats_34[6];
    s16 values_3A[5];
    s32 element_exp_44[6];
} BattlePhaseVictoryResultsRecord;

typedef struct BattlePhaseVictoryResultsParty {
    BattlePhaseVictoryResultsRecord records_00[8];
    u8 pad_2E0[0x48];
    s8 members_328[4];
    u8 pad_32C[0x18];
    s16 battles_344;
    s16 value_346;
    s16 milestones_348;
    u8 pad_34A[2];
    s32 gold_34C;
    s32 value_350;
    u8 pad_354[0x3C0];
    u8 copy_714[0x140];
} BattlePhaseVictoryResultsParty;

typedef struct BattlePhaseVictoryResultsStatus {
    u8 pad_00[0x18];
    s32 value_18;
    u8 pad_1C[0x44];
    s32 values_60[6];
} BattlePhaseVictoryResultsStatus;

typedef struct RecordValues {
    s16 v0;
    s16 v1;
    s16 v2;
    s16 v3;
    s16 v4;
    s16 v5;
    s16 v6;
    s16 v7;
    s16 v8;
    s16 v9;
    s16 v10;
    s16 v11;
    s16 v12;
    s16 v13;
    s16 v14;
    s16 v15;
} RecordValues;

typedef union RecordFlags {
    u32 raw;
    struct {
        u32 pad_80000000_08000000 : 6;
        u32 transient_02000000 : 1;
        u32 pad_01000000 : 1;
        u32 inactive_00800000 : 1;
        u32 pad_00400000_00080000 : 4;
        u32 bonus_00040000 : 1;
        u32 pad_00020000_00008000 : 3;
        u32 countdown_00004000 : 1;
        u32 pad_00002000_00001000 : 2;
        u32 random_state_00000C00 : 2;
        u32 pad_00000200_00000100 : 2;
        u32 charge_00000080 : 1;
        u32 transient_00000040 : 1;
        u32 pad_00000020 : 1;
        u32 transient_00000010 : 1;
        u32 transient_00000008 : 1;
        u32 transient_00000004 : 1;
        u32 active_00000002 : 1;
        u32 transient_00000001 : 1;
    } bits;
} RecordFlags;

typedef struct SlotRecord {
    s16 count_00;
    u8 pad_02[2];
    s8 countdown_04;
    u8 pad_05[3];
    s16 value_08;
    s16 value_0A;
    u8 pad_0C[8];
    s32 current_14;
    s32 limit_18;
    RecordFlags flags_1C;
    u8 pad_20[0x20];
    RecordValues values_40;
    u8 pad_60[0x54];
    s16 state_B4;
    u8 pad_B6[0x12];
    RecordValues saved_C8;
    u8 pad_E8[0x22];
    s16 additive_10A;
    u8 pad_10C[4];
    GuestPtr owner_110;
} SlotRecord;

typedef struct RuntimeState {
    u8 pad_00[0x38];
    s32 value_38;
    s32 value_3C;
} RuntimeState;

typedef struct RuntimeObject {
    void (*callback_00)(void);
    u8 pad_08[0x10];
    u8 flags_18;
    u8 state_19;
    u8 pad_1A[0x0E];
    RuntimeState* state_24;
} RuntimeObject;

typedef struct BattlePhaseAfterActionInner {
    u8 pad_00[4];
    u32 flags_04;
} BattlePhaseAfterActionInner;

typedef struct BattlePhaseAfterActionObject {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 pad_19[0xB];
    BattlePhaseAfterActionInner *inner_24;
} BattlePhaseAfterActionObject;

typedef struct BattlePhaseWaitState {
    u32 field_00;
    u32 flags_04;
} BattlePhaseWaitState;

typedef struct ObjectState {
    u8 pad_00[4];
    u32 flags_04;
    u8 pad_08[8];
    GuestPtr callback_10;
    u8 pad_14[0x3c];
    u8 byte_50;
} ObjectState;

typedef struct BattlePhaseBuildTurnOrderRecord {
    u8 pad_000[0x10];
    s32 flags_010;
    u8 pad_014[8];
    s32 flags_01C;
    s32 source_flags_020;
    s16 current_024;
    s16 previous_026;
    u8 pad_028[0x18];
    s16 values_040[16];
    u8 pad_060[0x28];
    s16 weight_088;
    u8 pad_08A[0x74];
    u8 counter_0FE;
    u8 pad_0FF[0x0B];
    s16 restore_10A;
} BattlePhaseBuildTurnOrderRecord;

typedef struct ObjectPayload {
    u8 pad_00[2];
    s16 type_02;
} ObjectPayload;

typedef struct Candidate {
    s8 index_00;
    u8 pad_01[3];
    s32 key_04;
    u8 pad_08[4];
} Candidate;

typedef struct BattleSelectionReconcileAndAdvanceObject {
    u8 pad_00[0x19];
    u8 field_19;
} BattleSelectionReconcileAndAdvanceObject;

_Static_assert(sizeof(BattleLightTaskType2Slot) == 0x20, "light registry slots are 0x20 host bytes");
_Static_assert(sizeof(BattleLightTaskType2Control) == 0x64, "the control block is 0x64 retail bytes");
_Static_assert(__builtin_offsetof(BattleLightTaskType2Obj, field_24) == 0x28, "task slot 0 is at host +0x28");
_Static_assert(sizeof(BattleStageLightsStartListEntry) == 0x68, "light entries are 0x68 retail bytes");
_Static_assert(__builtin_offsetof(BattleLoaderFetchModelArchivesTaskObject, payload) == 0x28, "task slot 0 is at host +0x28");
_Static_assert(__builtin_offsetof(BattleLoaderFetchModelArchivesTaskPayload, field_A4) == 0xB8, "battle_start_character_archive_loader fills this host payload");
_Static_assert(sizeof(BattleCharacterLoaderTaskItem) == 0x10, "an archive item is 0x10 bytes");
_Static_assert(sizeof(BattleCharacterLoaderTaskEntry) == sizeof(BattleRegistryEntry), "registry entries are host records");
_Static_assert(__builtin_offsetof(BattleCharacterLoaderTaskLoader, entries_04) == __builtin_offsetof(BattleLoader, entries_08), "BattleLoader");
_Static_assert(__builtin_offsetof(BattleCharacterLoaderTaskLoader, name_0C) == __builtin_offsetof(BattleLoader, name_18), "BattleLoader");
_Static_assert(__builtin_offsetof(BattleCharacterLoaderTaskLoader, index_8C) == __builtin_offsetof(BattleLoader, index_98), "BattleLoader");
_Static_assert(__builtin_offsetof(BattleCharacterLoaderTaskLoader, cursor_A0) == __builtin_offsetof(BattleLoader, cursor_AC), "BattleLoader");
_Static_assert(__builtin_offsetof(BattleCharacterLoaderTaskLoader, progress_A4) == __builtin_offsetof(BattleLoader, entry_B0), "BattleLoader");
_Static_assert(__builtin_offsetof(BattleCharacterLoaderTaskLoader, mode_A8) == __builtin_offsetof(BattleLoader, mode_B8), "BattleLoader");
_Static_assert(sizeof(BattleNinjaTreeFindNumberedNodeNode) == 0x34, "a Ninja object keeps its retail 0x34 bytes");
_Static_assert(sizeof(BattleModelRecordReadChunkValueRecord) == 0x68, "model records are 0x68 bytes");
_Static_assert(sizeof(BattleModelRecordFirstChunkItemRecord) == 0x68, "model records are 0x68 bytes");
_Static_assert(sizeof(BattleResourceNodeDestroyRecord) == 0x68, "model records are 0x68 bytes");
_Static_assert(sizeof(BattleLoaderReadRegistryFilesTaskEntry) == sizeof(BattleRegistryEntry), "registry entries are host records");
_Static_assert(__builtin_offsetof(BattleLoaderReadRegistryFilesTaskEntry, field_18) == __builtin_offsetof(BattleRegistryEntry, owner_20), "BattleRegistryEntry");
_Static_assert(__builtin_offsetof(BattleLoaderReadRegistryFilesTaskWork, entries_04) == __builtin_offsetof(BattleLoader, entries_08), "BattleLoader");
_Static_assert(__builtin_offsetof(BattleLoaderReadRegistryFilesTaskWork, owner_08) == __builtin_offsetof(BattleLoader, handle_10), "BattleLoader");
_Static_assert(__builtin_offsetof(BattleLoaderReadRegistryFilesTaskWork, path_0C) == __builtin_offsetof(BattleLoader, name_18), "BattleLoader");
_Static_assert(__builtin_offsetof(BattleLoaderReadRegistryFilesTaskWork, index_8C) == __builtin_offsetof(BattleLoader, index_98), "BattleLoader");
_Static_assert(sizeof(BattleArchiveLoadEntryModelRecord) == 0x68, "model records are 0x68 bytes");
_Static_assert(__builtin_offsetof(BattlePhaseSideRanParty, members_20) == 0x28, "the result members follow the host pointer at +0x20 (BattlePhaseVictoryResultsResult)");
_Static_assert(sizeof(SlotRecord) == 0x114, "a battle member is 0x114 bytes (battle_data.h)");
_Static_assert(__builtin_offsetof(RuntimeObject, flags_18) == 0x18, "task flags are at retail +0x18 (task.h)");
_Static_assert(__builtin_offsetof(RuntimeObject, state_19) == 0x19, "task state is at retail +0x19 (task.h)");
_Static_assert(__builtin_offsetof(RuntimeObject, state_24) == 0x28, "task slot 0 is at host +0x28 (task.h)");
_Static_assert(__builtin_offsetof(ObjectState, callback_10) == 0x10, "next callback at retail +0x10 (battle_piece.h)");
_Static_assert(__builtin_offsetof(ObjectState, byte_50) == 0x50, "piece +0x50 at retail");

extern char battle_action_archive_format[];
extern char battle_action_archive_plain_format[];
extern char battle_character_loader_prefix[];
extern char battle_crew_archive_format[];
extern char battle_model_archive_name[];
extern char battle_mld_release_error[];
extern char battle_model_load_error[];
extern void (*stage_light_task_callbacks[])(void *);
extern Candidate turn_order_candidates[];
extern BattlePhaseSideRanParty battle_result;
extern BattleCommandRecord battle_command_records[];
extern s8 battle_turn_order[12];
extern SkiesTask *battle_piece_tasks[];
extern BattleSlotMotion battle_slots[];
extern BattleSetup battle_setup;
extern s16 battle_slot_characters[];
extern SkiesBattleMember *battle_members[];
extern void *battle_light_registry[][4];
extern BattleGlobals battle_state;
extern BattleSpiritRecoverEndOfRoundStats party_derived_stats[];
extern BattlePhaseSideRanDisplay event_flag_bits;
extern s32 game_over_prompt_state;
extern s16 battle_victory_timer;
extern s32 battle_upkeep_timer;
extern s32 battle_upkeep_slots;
extern BattleSelectionReconcileAndAdvanceObject *command_ring_task;
extern void *battle_log_message;
extern s32 battle_previous_selected_slot;
extern s32 battle_selected_slot;
extern s32 battle_turn_slot;
extern u8 acting_battle_slot;
extern s8 battle_turn_index;
extern s32 current_battle_phase_step;
extern s32 current_battle_phase;
extern u8 battle_round_counter;
extern s32 battle_initiative;
extern s32 lbl_80347348;
extern s32 battle_win_music;
extern s16 battle_exit_route;
extern RuntimeObject* battle_helper_task;
extern s32 debug_battle_mode;
extern s16 battle_turn_wait_bits;
extern s16 battle_step_wait_bits;
extern s16 battle_slot_wait_bits;
extern s32 battle_mode_state;
extern BattleFormation *battle_formation;
extern BattleParty *party_spirit;
extern BattleRegistryEntry *battle_resource_registry;
extern BattleResourcesReadyNode *battle_mld_references;
extern BattleResourceNode *battle_loaded_resources;
extern void *growth_tables;
extern s32 screen_fading;
extern void *task_layer4;
extern const char battle_loader_prefix_format;
extern char battle_character_loader_format[5];
extern const u8 chunk_header_magic_a;
extern const u8 chunk_header_magic_b;
extern char battle_model_path_start[];
extern char battle_model_load_by_path_format[];

extern void battle_resource_free_table(void *record);
extern void battle_slot_update_low_value_flag(s16 index);
extern s32 sort_compare_second_word(s32 *left, s32 *right);
extern void battle_pending_flag_task_start_unless_blocked(void);
extern void battle_character_action_archive_name(void *object, s16 kind_wide, s16 variant_wide, void *out);
extern s8 battle_party_mask_code(void);
extern u32 battle_party_member_mask(int mode);
extern void battle_gauge_create_tasks(void);
extern s16 battle_slot_activity_mode(int index);
extern void battle_effect_apply_to_slot(s16 index, s16 hit_kind_wide, s16 target_value);
extern void battle_queue_party_piece_models(void);
extern void battle_register_enemy_model_links(void);
extern void battle_draw_axis_marker(void *dest, s32 value, unsigned int count);
extern void *battle_resource_unpack_file(void *input);
extern int battle_resource_id_format_name(s32 value, const char *name);
extern u8 battle_parse_save_command_name(const char *name, s32 *value);
extern void battle_vector_subtract(f32 *left, f32 *right, f32 *difference);
extern void battle_string_strip_extension(void *str);
extern int arena_allocate_filled(void *out, s32 size, u8 value);
extern void battle_vector_copy(f32 *src, f32 *dst);
extern void ninja_tree_apply_mask_forward(u8 *node, u32 mask, u8 operation_wide);
extern s32 battle_party_any_flagged_for_target(void);
extern void battle_id_table_add(int value);
extern void battle_party_slot_load_record(s32 index);
extern s16 battle_resource_class_byte(int index);
extern s32 battle_slot_is_able(int index);
extern void battle_menu_tasks_finish(void);
extern void battle_command_menu_open(void);
extern s32 battle_slot_readiness_filter(s32 index, s32 mode);
extern void battle_board_restore_footprint(s32 index);
extern void battle_slot_state_change(s16 index, s32 value);
extern void battle_slot_pick_idle_state(s16 index, s32 mode);
extern void battle_party_command_dispatch(void);
extern s32 battle_ai_assign_enemy_command(s32 index);
extern void battle_slot_task_choose_action(void);
extern void battle_slot_task_state13_then_release(void);
extern void battle_pieces_idle_all_except(s32 excluded);
extern void battle_slots_route_all_except(s32 excluded);
extern void fade_clear_now(void);
extern void fade_request_step_flag(void);
extern void *file_request_take_result(void *handle);
extern int file_request_is_complete(void *handle);
extern void *file_request_queue_read(const char *text);
extern int file_exists_on_disc(const char *text);
extern BattleArchiveLoadEntryModelModel *model_load_register_textures(void *payload);
extern void *model_load_with_textures(char *path);
extern void debug_print_compiled_out(char *, ...);
extern void *words_copy_block(u8 *destination, u8 *source, u32 size);
extern u32 *arena_allocate_or_resize_list0(void *value, u32 size);
extern void arena_free_list0_clone(void *resource);
extern void *arena_allocate_tracked(s32 size);
extern u8 party_work_out_vyse_title(void);
extern void party_refresh_summary(void);
extern void inventory_add_item(int id);
extern s32 party_member_set_experience(s32 member, s32 value);
extern void party_member_set_magic_experience(s32 member, s32 element, s32 value);
extern s32 skies_rates_exp(s32 value); /* src/features/cheats/rates.c */
extern s32 skies_rates_gold(s32 value);
extern s32 skies_rates_magic_exp(s32 value);
extern void sound_handle_stop_longest_fade(s32 mode);
extern BattleStageLightStartTaskDescriptor *task_set_task(void *parent, void (*callback)(void *));
extern void texture_cache_release_archive(void *list, s32 force);
extern void texture_cache_release_list(void *table, s32 force);
extern void texture_cache_register_list(void *resource);
extern u32 aram_cache_find_path(const char *name);
extern void *aram_cache_read_back(s32 index);
extern int fn_8025CB24(char *destination, const char *format, ...);
extern void game_qsort(void *table, u32 count, u32 width, s32 (*compare)(s32 *, s32 *));
extern s32 game_rand(void);
extern s32 fn_8025EF48(const u8 *left, const u8 *right, u32 count);
extern int fn_8025EF88(char *left, char *right);
extern char *fn_8025F0B0(char *destination, const char *source);
extern char *fn_8025F120(char *destination, const char *source);
extern void light_bank1_set_range(s32 index, f32 scale, f32 rate);
extern void light_bank1_set_point(s32 index, f32 x, f32 y, f32 z);
extern void light_bank1_set_directional(s32 index, f32 x, f32 y, f32 z);
extern void light_bank1_set_colour(s32 index, f32 r, f32 g, f32 b);
extern void light_bank1_set_ambient(f32 r, f32 g, f32 b);
extern void light_bank1_switch(s32 index, s32 active);
extern void light_bank1_set_second_word(s32 second_word);
extern void light_bank2_set_directional(s32 index, f32 x, f32 y, f32 z);
extern void light_bank2_set_colour(s32 index, f32 r, f32 g, f32 b);
extern void light_bank2_set_ambient(f32 r, f32 g, f32 b);
extern void light_bank2_switch(s32 index, s32 active);
extern void light_bank2_set_second_word(s32 second_word);
extern f32 angle_cosine_16bit(s32);
extern f32 angle_sine_16bit(s32);
extern void simple_light1_set_colour(f32 x, f32 y, f32 z);
extern void simple_light1_set_gains(f32 x, f32 y);
extern void simple_light1_set_direction(f32 x, f32 y, f32 z);
extern void simple_light2_set_colour(f32 x, f32 y, f32 z);
extern void simple_light2_set_gains(f32 x, f32 y);
extern void simple_light2_set_direction(f32 x, f32 y, f32 z);
extern void block_fill_bytes(char *dst, s32 value, s32 count);
extern void *memcpy(void *destination, const void *source, u32 length);
extern void *memset(void *destination, s32 value, u32 length);
extern int skies_battle_archive_to_host(void *archive, unsigned int length);
extern void skies_enemy_round_begins(void);

void battle_float_states_init(void);
void battle_descriptor_task_type3_empty(void);
void battle_descriptor_task_type1_empty(void);
void battle_descriptor_task_type0_empty(void);
void battle_light_task_type2(BattleLightTaskType2Obj *obj);
s32 battle_descriptor_registry_release(void *target);
s32 battle_light_registry_slot_is_free(s32 index);
void battle_light_registry_set_value(s32 index, s32 value);
void *battle_light_registry_get_value(s32 index);
void *battle_descriptor_registry_entry(s32 index);
void battle_light_registry_reset(void);
s32 battle_stage_lights_start_list(BattleStageLightsStartListEntry *entries);
void battle_effect_channels_apply(BattleEffectChannelsApplyControl *control);
void battle_descriptor_registry_slot_init(s32 index, void *field_00, void *field_04);
s32 battle_stage_light_start_task(s32 light_type, BattleStageLightStartTaskDescriptor **out, BattleStageLightStartTaskEntry *entry, void *unused3);
void battle_loader_fetch_model_archives_task(BattleLoaderFetchModelArchivesTaskObject *object);
void battle_character_loader_task(BattleCharacterLoaderTaskTask *task);
void battle_resource_entries_clear(void);
void battle_queue_crew_archive(void);
void battle_queue_model_archives(int mode_wide, int arg_wide);
int battle_path_join_and_validate(const char *lhs, const char *rhs);
int battle_state_word_68_is_zero(void);
void battle_resource_directory_prefix(void *prefix_out, void *name);
void *ninja_tree_nth_node_preorder(void *object_tree, int target_index_wide);
void battle_ninja_tree_find_numbered_node( BattleNinjaTreeFindNumberedNodeNode *node, int target_wide, u16 *index, BattleNinjaTreeFindNumberedNodeNode **out );
s32 battle_model_record_read_chunk_value( BattleModelRecordReadChunkValueRoot *root, s32 *out, u32 value_index, s32 record_index );
void battle_model_record_first_chunk_item(BattleModelRecordFirstChunkItemRoot *root, void **out, s32 index);
void battle_model_skip_chunk_headers(BattleResourceNode *root);
s32 battle_resource_node_drop_reference(BattleResourceNodeDropReferenceState *state, s32 destroy_children);
void battle_resource_node_destroy(BattleResourceNode *state, s32 destroyChildren);
s32 battle_resources_ready(void);
s16 battle_resources_pending_total(s32 unused);
void battle_resources_sweep_pending(void);
s32 battle_resources_finish_cleanup(void);
void battle_mld_free_released(void);
int battle_mld_all_released(void);
void battle_mld_file_id_release(s32 count);
int battle_mld_add_reference(s32 count);
int battle_mld_file_id_is_special(s32 count);
void *battle_record_table_find_named_payload(char *name);
int battle_registry_resources_loaded(void);
int battle_start_resource_table_loader(void);
int battle_start_character_file_loader(void);
int battle_start_character_archive_loader(void *owner, int first_value_wide, int second_value_wide);
void battle_loader_read_registry_files_task(BattleLoaderReadRegistryFilesTaskTask *task);
void battle_loader_fetch_character_files_task(SkiesTask *task);
void battle_archive_load_entry_model(void *source, int mode_wide);
s32 battle_archive_load_next_run(BattleArchive *block, s16 *loaded, s32 keep, u32 **result);
int battle_resource_block_keys_unique(BattleResourceBlockKeysUniqueBlock *block);
int battle_archive_load_next_few(BattleArchive *block, BattleArchiveEntry **cursor, s16 *entry_count, int remaining_wide);
int battle_archive_load_all_models(BattleArchive *block);
void battle_registry_register_name(BattleRegistryEntry *entries, char *name, int owner);
BattleResourceNodeFindByIdNode* battle_resource_node_find_by_id(int identifier);
int battle_resource_node_name_exists(const char* name);
s16 battle_resource_node_find_or_load(void *source, const char *name, BattleResourceNode **out, void *payload);
s16 battle_resource_node_from_memory(void *first, void *second, void *third, void *payload);
s16 battle_resource_node_find_or_load_empty(void *name, void *context, void *handle);
int battle_resource_has_single_reference(Node *wanted);
void battle_resource_allocate_lists(void);
void battle_model_load_by_path(const char *path, const char *name, BattleModelLoadByPathState *state);
s32 battle_selector_next_usable(void);
s32 battle_command_goes_first_class(s32 index);
void battle_spirit_recover_end_of_round(void);
void battle_phase_side_ran(void);
void battle_phase_loss(void);
void battle_phase_victory_results(void);
void battle_phase_upkeep(void);
void battle_phase_after_action(void);
void battle_phase_wait(void);
void battle_phase_start_acting_slot(void);
void battle_phase_build_turn_order(void);
void battle_phase_command_entry(void);
void battle_selection_reconcile_and_advance(void);
void battle_phase_init(void);
void vec3_pair_move_toward_each_other(Vec3f *point_a, Vec3f *point_b, f32 scale);
void battle_vector_subtract_second(float *from, float *to, float *difference);
void battle_vector_from_angle(f32 *out, f32 scale, s32 angle);

/* --- 0x8006B3EC: initialise six float states --- */

/*
 * battle_float_states_init: initialise six float states.
 *
 * Game: calls three pairs of setters (simple_light2_set_direction family and simple_light1_set_direction family) with fixed
 *   tuples.
 * In: none.
 * Out: none.
 * Side effects: as the callees.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void battle_float_states_init(void) {
    simple_light2_set_direction(0.0f, 0.0f, 1.0f);
    simple_light2_set_gains(0.2f, 0.8f);
    simple_light2_set_colour(1.0f, 1.0f, 1.0f);
    simple_light1_set_direction(0.0f, 0.0f, 1.0f);
    simple_light1_set_gains(0.0f, 0.0f);
    simple_light1_set_colour(0.0f, 0.0f, 0.0f);
}

/* --- 0x8006B460: empty task callback of descriptor type 3 --- */

/* No-op task callback for battle_stage_light_start_task descriptor type 3 (stage_light_task_callbacks[3]). */
/*
 * battle_descriptor_task_type3_empty: empty task callback of descriptor type 3.
 *
 * Game: entry 3 of stage_light_task_callbacks; does nothing.
 * In: none.
 * Out: none.
 * Side effects: none.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void battle_descriptor_task_type3_empty(void) {
}

/* --- 0x8006B464: empty task callback of descriptor type 1 --- */

/* No-op task callback for battle_stage_light_start_task descriptor type 1 (stage_light_task_callbacks[1]). */
/*
 * battle_descriptor_task_type1_empty: empty task callback of descriptor type 1.
 *
 * Game: entry 1 of stage_light_task_callbacks; does nothing.
 * In: none.
 * Out: none.
 * Side effects: none.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void battle_descriptor_task_type1_empty(void) {
}

/* --- 0x8006B468: empty task callback of descriptor type 0 --- */

/* No-op task callback for battle_stage_light_start_task descriptor type 0 (stage_light_task_callbacks[0]). */
/*
 * battle_descriptor_task_type0_empty: empty task callback of descriptor type 0.
 *
 * Game: entry 0 of stage_light_task_callbacks; does nothing.
 * In: none.
 * Out: none.
 * Side effects: none.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void battle_descriptor_task_type0_empty(void) {
}

/* --- 0x8006B46C: per-frame callback of the type-2 light tasks --- */

/*
 * Departure from the decomp: the light registry battle_light_registry keeps the host layout every other unit
 * compiles (four 0x20-byte slots {entry, task, value, in use}; config/data_layouts.json),
 * where the decomp's view declared the value as a u32 and gave the slots a 0x18-byte
 * stride. The value slot is read as a host word and its low 32 bits compared, as
 * retail compares the 32-bit word.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009 (task header).
 *
 * The control block is the task payload's +0x28 (0x64 bytes, scalars). State 0 clears
 * it and sets its defaults, then falls into state 1, which sets flag 0x40000000 and
 * goes to state 3. States 3 and 5 alternate as the value of the control's registry
 * slot (+0x08) becomes 1 or 0; an index of 4 or more reads 0.
 */

void *memset(void *dest, s32 value, u32 count);

void battle_light_task_type2(BattleLightTaskType2Obj *obj) {
    BattleLightTaskType2Control *control;
    u32 slot_value;

    control = (BattleLightTaskType2Control *)((char *)obj->field_24 + 0x28);

    switch (obj->field_19) {
    case 0:
        memset(control, 0, sizeof(BattleLightTaskType2Control));
        control->field_08 = 1;
        control->field_30 = 0.1f;
        control->field_34 = 0.5f;
        control->field_38 = 0.3f;
        control->field_10 = 60.0f;
        control->field_48 = 80.0f;
        control->field_4C = 300.0f;
        obj->field_19 = 1;
    case 1:
        control->field_04 |= 0x40000000;
        obj->field_19 = 3;
        break;
    case 3:
        battle_effect_channels_apply(control);
        if (control->field_08 >= 4) {
            slot_value = 0;
        } else {
            slot_value = (u32)(__UINTPTR_TYPE__)((BattleLightTaskType2Slot *)&battle_light_registry)[control->field_08].field_08;
        }
        if (slot_value == 1) {
            obj->field_19 = 5;
        }
        break;
    case 5:
        if (control->field_08 >= 4) {
            slot_value = 0;
        } else {
            slot_value = (u32)(__UINTPTR_TYPE__)((BattleLightTaskType2Slot *)&battle_light_registry)[control->field_08].field_08;
        }
        if (slot_value == 0) {
            obj->field_19 = 3;
        }
        break;
    }
}

/* --- 0x8006B5B8: release the registry slot holding a descriptor --- */

/* Registry slot: entry copy, descriptor, user value, in-use flag. */

void *memset(void *dest, s32 value, unsigned int count);

/* Frees the battle_light_registry registry slot whose descriptor is `target`. An entry
   of kind 4 first resets effect state (slot index + 1) to mode 0. Returns 0. */
/*
 * battle_descriptor_registry_release: release the registry slot holding a descriptor.
 *
 * Game: frees the entry of the four-slot registry battle_light_registry whose descriptor is the target.
 * In: the descriptor.
 * Out: as the decompiled source.
 * Side effects: writes battle_light_registry.
 * Confirmed: the decompiled source, which titles it so; not traced in a run
 */
s32 battle_descriptor_registry_release(void *target) {
    s32 index;
    void *entry;

    entry = 0;

    for (index = 0; index < 4; index++) {
        if (((BattleLightTaskType2Slot *)&battle_light_registry)[index].field_04 == target) {
            entry = ((BattleLightTaskType2Slot *)&battle_light_registry)[index].field_00;
            break;
        }
    }

    if (entry == 0) {
        return 0;
    }

    /* Entry kind byte; +0x08 halfword is the entry's registry slot index. */
    switch (*(char *)entry) {
    case 4:
        light_bank1_switch(((s16 *)entry)[4] + 1, 0);
        break;
    }

    memset(&((BattleLightTaskType2Slot *)&battle_light_registry)[index], 0, sizeof(BattleLightTaskType2Slot));
    return 0;
}

/* --- 0x8006B670: returns 1 when registry slot `index` (< 4) of battle_light_registry is free, else 0 --- */

/* Returns 1 when registry slot `index` (< 4) of battle_light_registry is free, else 0. */
s32 battle_light_registry_slot_is_free(s32 index) {
    s32 slot_index = (s16)index;

    if (slot_index >= 4) {
        return 0;
    }

    return ((BattleLightTaskType2Slot *)&battle_light_registry)[slot_index].field_0C == 0;
}

/* --- 0x8006B6A4: set a light registry slot's value --- */

/*
 * Departure from the decomp: the
 * value is an int (its callers battle_command_stage_light_task and battle_command_stage_light2_task pass 1 or a value they
 * read back with battle_light_registry_get_value as an int; battle_light_task_type2 compares it with 0 and 1), so it
 * is taken as an s32 and widened into the registry's host pointer-sized slot
 * (battle_light_registry, four 0x20-byte slots; config/data_layouts.json). Taking an int
 * argument as `void *` would leave the register's upper half unspecified on the host,
 * and battle_object_glide_task compares the whole slot with 0.
 * Port rule: preserve retail ABI and data assumptions.
 *
 * Stores `value` in slot `index` (+0x08); ignores an index of 4 or more.
 */

/* Stores a caller value in registry slot `index` (+0x08); ignores index >= 4. */
void battle_light_registry_set_value(s32 index, s32 value) {
    s32 slot_index = (s16)index;

    if (slot_index >= 4) {
        return;
    }

    ((BattleLightTaskType2Slot *)&battle_light_registry)[slot_index].field_08 = (void *)(__INTPTR_TYPE__)value;
}

/* --- 0x8006B6C8: returns registry slot `index`'s caller value (+0x08), or null for index >= 4 --- */

/* Returns registry slot `index`'s caller value (+0x08), or null for index >= 4. */
void *battle_light_registry_get_value(s32 index) {
    s32 slot_index = (s16)index;

    if (slot_index >= 4) {
        return 0;
    }

    return ((BattleLightTaskType2Slot *)&battle_light_registry)[slot_index].field_08;
}

/* --- 0x8006B6F4: get a registry slot's entry pointer --- */

/* Same 4 x 16-byte registry, viewed as four words per slot. */

/* Returns registry slot `index`'s entry pointer (word 0, the descriptor
   payload's entry copy), or null for index >= 4. */
/*
 * battle_descriptor_registry_entry: get a registry slot's entry pointer.
 *
 * Game: returns word 0 of slot index of battle_light_registry, or null for index 4 or more.
 * In: index.
 * Out: the pointer.
 * Side effects: none.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void *battle_descriptor_registry_entry(s32 index) {
    s32 slot_index = (s16)index;
    void *(*slots)[4];

    if (slot_index >= 4) {
        return 0;
    }

    slots = battle_light_registry;
    return slots[slot_index][0];
}

/* --- 0x8006B71C: light registry reset --- */

/*
 * Departure from the decomp: the registry battle_light_registry keeps the host layout every other
 * unit compiles (four 0x20-byte slots {entry, task, value, in use};
 * config/data_layouts.json), so it is cleared by its host size, where the decomp's
 * `unsigned char[0x40]` view cleared only the first two host slots.
 * Port rule: preserve retail ABI and data assumptions.
 *
 * Zeroes the four registry slots, then resets the first effect-state bank
 * (light_bank1_set_second_word(4): word 1 = 4; light_bank1_switch(0, 0): every state to mode 0) and the
 * mirrored bank (light_bank2_set_second_word(4), light_bank2_switch(0, 0)). Caller: battle_start_reset_subsystems.
 */

void *memset(void *dest, s32 value, u32 count);

/*
 * battle_light_registry_reset: resets the light registry and both effect-state banks for a battle.
 *
 * Game: part of the battle's set-up (state 3 of battle_mode_state_machine, through battle_start_reset_subsystems): clears
 *   the four light slots and puts every effect state back to mode 0.
 * In: none.
 * Out: nothing.
 * Side effects: zeroes battle_light_registry at its host size (four 0x20-byte slots); light_bank1_set_second_word(4),
 *   light_bank1_switch(0, 0), light_bank2_set_second_word(4), light_bank2_switch(0, 0).
 * Confirmed: in a run, its clear of the new 0x80 host bytes, before retail_data.json was
 *   regenerated (the registry still laid out at 0x60), zeroed controller 1's pad pointer
 *   and the battle stage load crashed reading input; an lldb hardware watchpoint found
 *   this writer (PR #13; the development notes "Regenerate after every curated layout
 *   change").
 */
void battle_light_registry_reset(void) {
    memset(((BattleLightTaskType2Slot *)&battle_light_registry), 0, sizeof(BattleLightTaskType2Slot[4]));
    light_bank1_set_second_word(4);
    light_bank1_switch(0, 0);
    light_bank2_set_second_word(4);
    light_bank2_switch(0, 0);
}

/* --- 0x8006B774: start the light tasks of a stage light list --- */

/*
 * Departure from the decomp: the list (a stage command payload, retail layout) keeps 0x68-byte entries, so the
 * entry's +0x64 word is a guest address (the decomp's `void *` made the host stride
 * 0x70), and the task's payload is read from slot 0 at host +0x28 (SkiesTask) instead of
 * the raw retail word 9.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008; Decision 0009 (task header).
 *
 * Walks up to 32 entries (a negative kind byte ends the list); for each entry whose
 * light slot (+0x08, below 4) is free, starts its task (battle_stage_light_start_task) and records the
 * entry copy, the task and the in-use flag in battle_light_registry[slot]. Returns the entries
 * examined.
 */

/* Walks up to 32 0x68-byte entries (terminated by a negative kind byte),
   creating a descriptor with battle_stage_light_start_task for each entry whose registry slot
   (+0x08) is free and recording it there. Returns the entries examined. */
s32 battle_stage_lights_start_list(BattleStageLightsStartListEntry *entries) {
    BattleStageLightsStartListEntry *entry;
    s8 index;
    s32 slot_index;
    s32 light_type;
    void *light_context;
    void *found;
    s32 is_available;

    index = 0;
    if (entries != 0) {
        goto has_entries;
    }

    return 0;
    goto loop_test;

loop_body:
    /* Negative kind byte terminates the list. */
    if (entry->field_00 < 0) {
        goto done;
    }

    light_context = HOST(entry->field_64);
    light_type = entry->field_02;
    /* Always true here: inlined slot-index helper with null default 1. */
    if (entry != 0) {
        slot_index = entry->field_08;
    } else {
        slot_index = 1;
    }

    if ((s16)slot_index >= 4) {
        is_available = 0;
    } else {
        BattleLightTaskType2Slot *probe_slot;

        probe_slot = &((BattleLightTaskType2Slot *)&battle_light_registry)[(s16)slot_index];
        if (probe_slot->field_0C != 0) {
            is_available = 0;
        } else {
            is_available = 1;
        }
    }

    if (is_available == 0) {
        found = 0;
    } else if (battle_stage_light_start_task(light_type, &found, entry, light_context) != 0) {
        /* Entry copy inside the descriptor payload (task slot 0, +0x28). */
        ((BattleLightTaskType2Slot *)&battle_light_registry)[(s16)slot_index].field_00 = (void *)((char *)((SkiesTask *)found)->slots[0] + 0x28);
        ((BattleLightTaskType2Slot *)&battle_light_registry)[(s16)slot_index].field_04 = found;
        ((BattleLightTaskType2Slot *)&battle_light_registry)[(s16)slot_index].field_08 = 0;
        ((BattleLightTaskType2Slot *)&battle_light_registry)[(s16)slot_index].field_0C = 1;
    }

    entry++;
    index++;

loop_test:
    if (index < 0x20) {
        goto loop_body;
    }

done:
    return index;

has_entries:
    entry = entries;
    goto loop_test;
}

/* --- 0x8006B8A8: apply the control state to the paired effect channels --- */

#define CLAMP_MIN_MAX3(a, b, c) \
    do { \
        limit = 0.0f; \
        if ((a) < limit) { \
            (a) = limit; \
        } \
        limit = 0.0f; \
        if ((b) < limit) { \
            (b) = limit; \
        } \
        limit = 0.0f; \
        if ((c) < limit) { \
            (c) = limit; \
        } \
        limit = 1.0f; \
        if ((a) > limit) { \
            (a) = limit; \
        } \
        limit = 1.0f; \
        if ((b) > limit) { \
            (b) = limit; \
        } \
        limit = 1.0f; \
        if ((c) > limit) { \
            (c) = limit; \
        } \
    } while (0)

/*
 * battle_effect_channels_apply: apply the control state to the paired effect channels.
 *
 * Game: enables or disables them, updates position and intensity, clamps two colour triplets and
 *   calls the renderer helpers for the primary and secondary modes.
 * In: as the decompiled source.
 * Out: none.
 * Side effects: writes the renderer state.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void battle_effect_channels_apply(BattleEffectChannelsApplyControl *control) {
    f32 x;
    f32 y;
    f32 z;
    f32 pos_x;
    f32 pos_y;
    f32 pos_z;
    f32 limit;
    f32 scaled;
    f32 vec[3];
    s32 index;

    switch (control->field_00) {
    case 4:
        if (control->field_04 & 0x40000000) {
            light_bank1_switch(control->field_08 + 1, 1);
            light_bank2_switch(control->field_08 + 1, 1);
            if (control->field_08 == 0) {
                if (control->field_04 & 0x20000000) {
                    battle_vector_copy(&control->field_0C, vec);
                    vec[1] += 30.0f;
                    battle_draw_axis_marker(vec, 0, 4);
                    limit = 0.0f;
                    vec[2] = limit;
                    vec[0] = limit;
                    vec[1] = 30.0f;
                    battle_draw_axis_marker(vec, 0, 4);
                }

                pos_x = control->field_0C;
                pos_y = control->field_10;
                pos_z = control->field_14;
                light_bank1_set_directional(1, pos_x, pos_y, pos_z);

                x = control->field_30;
                z = control->field_38;
                y = control->field_34;
                CLAMP_MIN_MAX3(x, y, z);
                light_bank1_set_colour(1, x, y, z);

                x = control->field_3C;
                z = control->field_44;
                y = control->field_40;
                CLAMP_MIN_MAX3(x, y, z);
                light_bank1_set_ambient(x, y, z);

                light_bank2_set_directional(1, pos_x, pos_y, pos_z);

                x = control->field_30;
                z = control->field_38;
                y = control->field_34;
                CLAMP_MIN_MAX3(x, y, z);
                light_bank2_set_colour(1, x, y, z);

                x = control->field_3C;
                z = control->field_44;
                y = control->field_40;
                CLAMP_MIN_MAX3(x, y, z);
                light_bank2_set_ambient(x, y, z);
            } else {
                if (control->field_04 & 0x20000000) {
                    battle_draw_axis_marker(&control->field_0C, 0, 4);
                }

                index = control->field_08 + 1;
                light_bank1_set_point(index, control->field_0C, control->field_10, control->field_14);
                scaled = control->field_4C;
                scaled = 8.0f * scaled;
                light_bank1_set_range(control->field_08 + 1, control->field_48, scaled);

                x = control->field_30;
                index = control->field_08 + 1;
                z = control->field_38;
                y = control->field_34;
                CLAMP_MIN_MAX3(x, y, z);
                light_bank1_set_colour(index, x, y, z);
            }
        } else {
            light_bank1_switch(control->field_08 + 1, 0);
            light_bank2_switch(control->field_08 + 1, 0);
        }
        break;
    case 3:
        x = control->field_3C;
        z = control->field_44;
        y = control->field_40;
        CLAMP_MIN_MAX3(x, y, z);
        light_bank1_set_ambient(x, y, z);

        x = control->field_3C;
        z = control->field_44;
        y = control->field_40;
        CLAMP_MIN_MAX3(x, y, z);
        light_bank2_set_ambient(x, y, z);
        break;
    }
}

/* --- 0x8006BD84: initialise a registry slot --- */

/*
 * battle_descriptor_registry_slot_init: initialise a registry slot.
 *
 * Game: stores the two pointers, clears +8 and sets the byte flag at +0xC.
 * In: index, two pointers.
 * Out: none.
 * Side effects: writes battle_light_registry.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void battle_descriptor_registry_slot_init(s32 index, void *field_00, void *field_04) {
    s32 slot_index = (s16)index;
    ((BattleLightTaskType2Slot *)&battle_light_registry)[slot_index].field_00 = field_00;
    ((BattleLightTaskType2Slot *)&battle_light_registry)[slot_index].field_04 = field_04;
    ((BattleLightTaskType2Slot *)&battle_light_registry)[slot_index].field_08 = 0;
    ((BattleLightTaskType2Slot *)&battle_light_registry)[slot_index].field_0C = 1;
}

/* --- 0x8006BDB4: start a stage light task --- */

/*
 * Departure from the decomp: the task's payload
 * is allocated and cleared at its host size (the 0x64-byte light entry copy at +0x28 and
 * the pointer after it, which the host puts at +0x90) instead of 0x90, which the pointer
 * overran.
 * Port rule: preserve retail ABI and data assumptions.
 *
 * For light types 0..3 creates a task with stage_light_task_callbacks[type] as its callback (other
 * types return 0), gives it a cleared payload holding a copy of the entry (and marks the
 * task +0x19) and, for types 0 and 1, a 3-byte block at the payload's pointer. Returns 1.
 */

/* The light task's payload, private to it and its callbacks (stage_light_task_callbacks): the light
 * entry's retail bytes at +0x28 and a host pointer after them. */

void *memset(void *dest, s32 value, u32 count);

/*
 * battle_stage_light_start_task: starts a stage light task of a given light type.
 *
 * Game: lights a battle or field stage (inferred from the light entry it copies); the task's
 *   function comes from the data table stage_light_task_callbacks by type, one of the 525 functions the game
 *   reaches only through data.
 * In: light_type (the light type, 0..3), out (receives the task), entry (a 0x64-byte light entry, or
 *   null), unused3 (unused here).
 * Out: 1 for types 0..3, else 0 (no task).
 * Side effects: creates the task under task_layer4 (task_set_task); allocates and clears its
 *   payload at host size, copies the entry to payload +0x28 and sets task +0x19 to 1; types 0
 *   and 1 get a 3-byte block at the payload's pointer, the others a null pointer.
 * Confirmed: read from code; docs/game/tasks-and-actors.md "Everything is a task" (the table
 *   pick).
 */
s32 battle_stage_light_start_task(s32 light_type, BattleStageLightStartTaskDescriptor **out, BattleStageLightStartTaskEntry *entry, void *unused3) {
    s32 type;
    s8 callback_index;
    BattleStageLightStartTaskDescriptor *descriptor;
    BattleStageLightStartTaskPayload *payload;

    type = (s16)light_type;
    switch (type) {
    case 0:
        callback_index = 0;
        break;
    case 1:
        callback_index = 1;
        break;
    case 2:
        callback_index = 2;
        break;
    case 3:
        callback_index = 3;
        break;
    default:
        return 0;
    }

    *out = task_set_task(task_layer4, stage_light_task_callbacks[(u8)callback_index]);
    descriptor = *out;
    descriptor->payload = arena_allocate_tracked(sizeof(BattleStageLightStartTaskPayload));
    memset(descriptor->payload, 0, sizeof(BattleStageLightStartTaskPayload));

    if (entry != 0) {
        payload = descriptor->payload;
        payload->copy = *entry;
        descriptor->field_19 = 1;
    }

    switch (type) {
    case 0:
    case 1:
        payload = descriptor->payload;
        arena_allocate_filled(&payload->field_8C, 3, 0);
        break;
    default:
        payload = descriptor->payload;
        payload->field_8C = 0;
        break;
    }

    return 1;
}

/* --- 0x8006BEFC: loader task: fetch a character's numbered model archives --- */

/*
 * Departure from the decomp: each archive is put into host byte order as it arrives
 * (battle_files.h; plan section 5.3), before battle_resource_block_keys_unique reads its keys. The payload is
 * this task's host layout, which battle_start_character_archive_loader's override fills by these field names
 * (allocated at its sizeof); battle_archive_load_next_few's cursor is the host pointer at +0xA4's field.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0010.
 *
 * State 1 names the next archive from the object's model (battle_character_action_archive_name) and the archive
 * number (battle_action_archive_format, or battle_action_archive_plain_format for number 0 when the numbered one is missing);
 * with no such file state 5 resets the number and state 6 clears the loader claim (bit
 * 31 of battle_state +0x6C) and ends the task. State 2 waits for the file; an archive
 * with unique keys is loaded in runs of ten from the end (state 3, battle_archive_load_next_run), any
 * other in order (state 4, battle_archive_load_next_few); each finished archive is freed and the number
 * advances.
 *
 * The port's addition: when the last archive is read (state 5), report_archive_gaps names in the
 * log each model the action's scenes ask for that no archive held.
 */

/* The port's addition. battle_action_collect_candidates leaves each model an action's scenes name
 * pointing at its own registry entry while the action's archives load; one they do not hold is
 * never loaded, and the scene later reads that entry as a model file and the game stops on its
 * texture table ("texture table offset at +0x10 (0x0)"). The disc's archives hold all their
 * moves' models; a mod's new move must too (docs/new-moves.md, "The move's archive"). This names
 * each such model first, and changes nothing. */
static void report_archive_gaps(BattleLoaderFetchModelArchivesTaskPayload *payload) {
    extern void skies_log(int level, const char *module, const char *format, ...);
    BattleRegistryEntry *entry;
    char model[0x20];
    char archive[0x20];

    for (entry = battle_resource_registry; entry->key_00 > 0; entry++) {
        if (entry->payload_08 != (void *)&entry->payload_08 || entry->key_00 == BATTLE_REGISTRY_NAMED ||
            battle_resource_node_find_by_id(entry->key_00) != 0) {
            continue;
        }
        if (battle_resource_id_format_name(entry->key_00, model) == 0) {
            continue;
        }
        battle_character_action_archive_name(payload->field_94, payload->field_98, payload->field_9A, archive);
        skies_log(3, "skies::battle", "%s: an action's scene names it, but its archive /BEFF/%s (or a numbered "
                  "one) does not hold it, so it is not loaded", model, archive);
    }
}

void battle_loader_fetch_model_archives_task(BattleLoaderFetchModelArchivesTaskObject *object) {
    BattleLoaderFetchModelArchivesTaskPayload *payload;
    void *next;
    char result[0x20];
    char name[0x40];

    payload = object->payload;
    switch (object->field_19) {
    case 0:
        object->field_19 = 1;
    case 1:
        battle_character_action_archive_name(payload->field_94, payload->field_98, payload->field_9A, result);
        battle_string_strip_extension(result);
        fn_8025CB24(name, battle_action_archive_format, result, payload->field_8C);
        if (file_exists_on_disc(name) == 0 && payload->field_8C == 0) {
            fn_8025CB24(name, battle_action_archive_plain_format, result);
        }
        if (file_exists_on_disc(name) == 0) {
            object->field_19 = 5;
            break;
        }
        payload->field_08 = file_request_queue_read(name);
        object->field_19 = 2;
        break;
    case 2:
        if (file_request_is_complete(payload->field_08) == 1) {
            payload->field_9C = file_request_take_result(payload->field_08);
            skies_battle_archive_to_host(payload->field_9C, battle_block_length(payload->field_9C));
            if (battle_resource_block_keys_unique(payload->field_9C) != 0) {
                object->field_19 = 3;
                break;
            }
            battle_character_action_archive_name(payload->field_94, payload->field_98, payload->field_9A, result);
            object->field_19 = 4;
        }
        break;
    case 3:
        if (battle_archive_load_next_run(payload->field_9C, &payload->field_A0,
                        0x0A, &next) == 0) {
            payload->field_9C = next;
            arena_free_list0_clone(payload->field_9C);
            payload->field_A0 = 0;
            payload->field_8C++;
            object->field_19 = 1;
        } else {
            payload->field_9C = next;
        }
        break;
    case 4:
        if (battle_archive_load_next_few(payload->field_9C, &payload->field_A4,
                        &payload->field_A0, 0x0A) == 0) {
            arena_free_list0_clone(payload->field_9C);
            payload->field_A0 = 0;
            payload->field_8C++;
            object->field_19 = 1;
        }
        break;
    case 5:
        report_archive_gaps(payload);
        payload->field_8C = 0;
        object->field_19 = 6;
        break;
    case 6:
        ((s32 *)&battle_state)[0x6C / 4] &= 0x7FFFFFFF;
        object->field_18 |= 0x40;
        break;
    }
}

/* --- 0x8006C124: battle character loader task --- */

/*
 * Departure from the decomp: the battle globals battle_state keep their
 * retail layout (src/game/include/battle_globals.h), so the task holding the loader claim at
 * +0x68 is a guest address (guest.h); declared as a pointer it moved the flags word to
 * host +0x70. An archive block keeps its retail layout (decision 0010: battle files
 * stay retail-shaped): its 0x10-byte items hold the payload's offset at +0x04, which
 * the relocation turns into the payload's guest address instead of a pointer computed
 * through u32 (which truncated host addresses and gave the items a 0x18-byte stride);
 * battle_archive_load_entry_model reads that word as a guest address. The archive arrives big-endian and is
 * converted once when it is ready (state 2), before anything reads it (battle_files.h).
 * The loader payload is the host BattleLoader (battle_resource.h) that its creators
 * allocate: battle_archive_load_next_few's next-entry cursor at retail +0xA4 is a pointer there, so the
 * mode byte follows it at host +0xB8. The registry entries keep the view the decomp
 * declares, which is BattleRegistryEntry's shape.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008; Decision 0010.
 *
 * State 0 takes the claim slot at +0x68 when it is free; the following states walk the
 * registry entries, read each archive (ARAM or disc), relocate and attach its items
 * (battle_archive_load_entry_model) or load single models, and the last state clears the loader claim (bit
 * 31 of the battle flags), releases the slot when it holds this task and ends the
 * task.
 */

static inline void relocate_block(BattleCharacterLoaderTaskBlock *block)
{
    BattleCharacterLoaderTaskItem *items;
    u8 *base;
    s16 i;

    items = (BattleCharacterLoaderTaskItem *)((u8 *)block + 8);
    base = (u8 *)block;
    for (i = block->count_04 - 1; i >= 0; i--) {
        items[i].pointer_04 = GUEST(base + items[i].pointer_04);
        battle_archive_load_entry_model(&items[i], 0);
        /* Retail refreshes both pointers from callee-saved copies after the
           call (mr r4,r30; mr r6,r31): the source re-derives them here. */
        items = (BattleCharacterLoaderTaskItem *)((u8 *)block + 8);
        base = (u8 *)block;
    }
    arena_allocate_or_resize_list0(block, (s32)((u8 *)HOST(items[0].pointer_04) - (u8 *)block));
}

/*
 * battle_character_loader_task: the battle character loader task.
 *
 * Game: loads the characters' archives and models for a battle: each battle registry entry's
 *   archive (from ARAM or disc) or single model, relocated and attached (battle_archive_load_entry_model).
 * In: the task; its slot-0 loader (the host BattleLoader: entries, name, cursor, mode) and the
 *   battle globals battle_state (+0x68 the loader claim, +0x6C the flags).
 * Out: nothing.
 * Side effects: takes the claim slot at +0x68 when free; converts each archive to host byte
 *   order once it is read (state 2), relocating item payloads to guest addresses; at the end
 *   clears bit 31 of the battle flags, releases the claim and ends the task.
 * Confirmed: read from code; the development notes 5.3 names it as one of the four byte-order
 *   swap points at the load boundary (with file_load_whole, loader_step_aklz and model_load_relocate_mld).
 */
void battle_character_loader_task(BattleCharacterLoaderTaskTask *task)
{
    BattleCharacterLoaderTaskLoader *loader;
    BattleCharacterLoaderTaskEntry *entry;
    char path[0x48];
    char prefix[0x20];
    void *next;
    s32 value;
    u8 kind;
    s32 ready;
    u32 index;

    loader = task->loader_24;
    switch (task->state_19) {
    case 0:
        if (battle_state.main_task == 0) {
            battle_state.main_task = GUEST(task);
        }
        task->state_19 = 1;
        /* fall through */
    case 1:
        entry = &loader->entries_04[loader->index_8C];
        if (entry->count_00 > 0) {
            fn_8025F120(loader->name_0C, entry->name_08);
            kind = battle_parse_save_command_name(loader->name_0C, &value);
            switch (kind) {
            case 0:
            default:
                fn_8025CB24(prefix, battle_character_loader_prefix);
                break;
            case 1:
                switch (value / 100000) {
                case 99:
                    fn_8025CB24(prefix, battle_character_loader_prefix);
                    break;
                default:
                    fn_8025CB24(prefix, ((char *)&battle_loader_prefix_format));
                    break;
                }
                break;
            case 2:
            case 3:
                fn_8025CB24(prefix, ((char *)&battle_loader_prefix_format));
                break;
            }
            fn_8025CB24(path, battle_character_loader_format, prefix, loader->name_0C);
            if (file_exists_on_disc(path) == 0) {
                loader->index_8C++;
            } else {
                if (loader->entries_04[loader->index_8C].data_04 == 0) {
                    index = aram_cache_find_path(loader->name_0C);
                    if (index != -1) {
                        loader->entries_04[loader->index_8C].data_04 = aram_cache_read_back(index);
                    }
                    if (loader->entries_04[loader->index_8C].data_04 == 0) {
                        loader->handle_08 = file_request_queue_read(path);
                    }
                }
                loader->index_8C++;
                task->state_19 = 2;
            }
        } else {
            task->state_19 = 5;
        }
        break;
    case 2:
        if (loader->handle_08 != 0) {
            ready = file_request_is_complete(loader->handle_08);
        } else {
            ready = 1;
        }
        if (ready != 0) {
            if (loader->entries_04[loader->index_8C - 1].data_04 == 0) {
                loader->entries_04[loader->index_8C - 1].data_04 = file_request_take_result(loader->handle_08);
            }
            skies_battle_archive_to_host(loader->entries_04[loader->index_8C - 1].data_04,
                                         battle_block_length(loader->entries_04[loader->index_8C - 1].data_04));
            if (battle_resource_block_keys_unique(loader->entries_04[loader->index_8C - 1].data_04) != 0) {
                if (loader->mode_A8 == 0) {
                    task->state_19 = 3;
                } else {
                    task->state_19 = 6;
                }
            } else {
                task->state_19 = 4;
            }
        }
        break;
    case 3:
        if (battle_archive_load_next_run(loader->entries_04[loader->index_8C - 1].data_04, &loader->cursor_A0, 10, &next) == 0) {
            loader->entries_04[loader->index_8C - 1].data_04 = next;
            arena_free_list0_clone(loader->entries_04[loader->index_8C - 1].data_04);
            loader->cursor_A0 = 0;
            task->state_19 = 1;
        } else {
            loader->entries_04[loader->index_8C - 1].data_04 = next;
        }
        break;
    case 4:
        if (battle_archive_load_next_few(loader->entries_04[loader->index_8C - 1].data_04, &loader->progress_A4, &loader->cursor_A0, 10) == 0) {
            arena_free_list0_clone(loader->entries_04[loader->index_8C - 1].data_04);
            loader->cursor_A0 = 0;
            task->state_19 = 1;
        }
        break;
    case 6:
        relocate_block(loader->entries_04[loader->index_8C - 1].data_04);
        arena_free_list0_clone(loader->entries_04[loader->index_8C - 1].data_04);
        loader->cursor_A0 = 0;
        task->state_19 = 1;
        break;
    case 5:
        loader->index_8C = 0;
        task->state_19 = 7;
        break;
    case 7:
        battle_state.flags &= ~0x80000000;
        if (HOST(battle_state.main_task) == task) {
            battle_state.main_task = 0;
        }
        task->flags_18 |= 0x40;
        break;
    }
}

/* --- 0x8006C5A4: empties the resource entry table --- */

/* Empties the resource entry table: entry 0's id = -1 (terminator). */
void battle_resource_entries_clear(void) {
    (*(int * *)&battle_resource_registry)[0] = -1;
}

/* --- 0x8006C5B4: queue the crew's model archive --- */

/*
 * Departure from the decomp: the registry
 * holds the host entries of battle_resource.h (the inlined battle_registry_register_name writes an int
 * owner), and the loader task's payload is the host BattleLoader, allocated at its
 * sizeof instead of 0xAC, with the registry and the mode stored in its fields.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009 (task header); Decision 0010.
 *
 * Empties the registry, registers "PCP%02d.MLK" for the crew id battle_party_mask_code returns
 * (the inlined battle_registry_register_name, owner 0), and unless a loader holds the claim (bit 31 of
 * battle_state +0x6C), takes it and starts a battle_character_loader_task loader task over the registry
 * with mode 0.
 */

static inline void RegisterName(BattleRegistryEntry *entries, char *name, int owner)
{
    s16 index;

    index = 0;

    while (entries[index].key_00 > 0) {
        if (fn_8025EF88(name, entries[index].name_10) == 0) {
            return;
        }

        index++;
        if (index >= 128) {
            return;
        }
    }

    fn_8025F120(entries[index].name_10, name);
    entries[index].key_00 = BATTLE_REGISTRY_NAMED;
    entries[index].payload_08 = 0;
    entries[index].owner_20 = owner;
    entries[index + 1].key_00 = -1;
}

static inline int AcquireFlag(void)
{
    if ((battle_state.flags & 0x80000000) != 0) {
        return 0;
    }
    battle_state.flags |= 0x80000000;
    return 1;
}

/*
 * skies: a party the original never fields gets its members' effects too.
 *
 * Game: the party's attack effects are only in PCP00.MLK to PCP09.MLK, one archive per party the
 *   story has (battle_party_mask_code). Any other party gets PCP00, with Vyse's, Aika's and the
 *   shared effects, so an attack of Drachma's, Enrique's or Gilder's then asks for a file that
 *   isn't on the disc and the file queue writes through a null loader, in retail as here. For
 *   such a party this also registers the archive of Vyse with each of the three who is present;
 *   the loader skips the models it already has (battle_archive_load_entry_model). The parties
 *   the original knows load what they always did.
 * In: the archive's code; the battle's characters.
 * Out: none.
 * Side effects: writes battle_resource_registry.
 * Confirmed: the crash seen on the Mac with Drachma, Enrique and Gilder alone and with Aika and
 *   Drachma (the development notes, "A party the story never has").
 */
static void register_missing_member_archives(int code)
{
    static const struct {
        u8 member;  /* battle_party_member_mask's bit */
        u8 archive; /* the code of the member with Vyse */
    } archives[] = {{0x08, 5}, {0x10, 1}, {0x20, 7}};
    char name[0x18];
    u32 members;
    u32 i;

    if (code != 0) {
        return;
    }
    members = battle_party_member_mask(0);
    for (i = 0; i < sizeof(archives) / sizeof(archives[0]); i++) {
        if (members & archives[i].member) {
            fn_8025CB24(name, battle_crew_archive_format, archives[i].archive);
            RegisterName(battle_resource_registry, name, 0);
        }
    }
}

void battle_queue_crew_archive(void)
{
    char name[0x18];
    SkiesTask *node;
    BattleLoader *loader;
    s8 id;

    battle_resource_registry->key_00 = -1;
    id = battle_party_mask_code();
    fn_8025CB24(name, battle_crew_archive_format, id);
    RegisterName(battle_resource_registry, name, 0);
    register_missing_member_archives(id); /* skies: parties the story never has */
    if (AcquireFlag()) {
        node = task_set_task(task_layer4, battle_character_loader_task);
        ((void (*)(void *, s32, s32))arena_allocate_filled)(&node->slots[0], sizeof(BattleLoader), 0);
        loader = node->slots[0];
        loader->entries_08 = battle_resource_registry;
        loader->mode_B8 = 0;
    }
}

/* --- 0x8006C710: queue the battle's model archives --- */

/*
 * Departure from the decomp: the
 * registry holds the host entries of battle_resource.h (the inlined battle_registry_register_name writes
 * an int owner), and the loader task's payload is the host BattleLoader, allocated at
 * its sizeof instead of 0xAC, with the registry and the mode stored in its fields.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009 (task header); Decision 0010.
 *
 * Empties the registry; in mode 0 registers "JOUCHU.MLK" (the inlined battle_registry_register_name,
 * owner 0) with ARAM bank 7 (aram_cache_read_back) as its payload. Registers the enemies'
 * archives (battle_register_enemy_model_links) and the party's extra archives (battle_queue_party_piece_models), and unless a
 * loader holds the claim (bit 31 of battle_state +0x6C), takes it and starts a
 * battle_character_loader_task loader task over the registry with mode `arg`.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

void battle_queue_model_archives(int mode_wide, int arg_wide)
{
    s8 mode = (s8)mode_wide; u8 arg = (u8)arg_wide; /* skies: narrowed on entry, as on PowerPC */
    SkiesTask *node;
    BattleLoader *loader;

    battle_resource_registry->key_00 = -1;
    if (mode == 0) {
        RegisterName(battle_resource_registry, battle_model_archive_name, 0);
        battle_resource_registry->payload_08 = aram_cache_read_back(7);
    }
    battle_register_enemy_model_links();
    battle_queue_party_piece_models();
    if (AcquireFlag()) {
        node = task_set_task(task_layer4, battle_character_loader_task);
        ((void (*)(void *, s32, s32))arena_allocate_filled)(&node->slots[0], sizeof(BattleLoader), 0);
        loader = node->slots[0];
        loader->entries_08 = battle_resource_registry;
        loader->mode_B8 = arg;
    }
}

/* --- 0x8006C860: join two strings into a path and validate it --- */

/*
 * battle_path_join_and_validate: join two strings into a path and test that the disc has it.
 *
 * Game: builds lhs followed by rhs in a 0x100-byte buffer and asks file_exists_on_disc;
 *   battle_character_action_archive_exists uses it to ask whether a character's /BEFF/
 *   action archive exists.
 * In: lhs, rhs.
 * Out: file_exists_on_disc's result (nonzero when the file is on the disc).
 * Side effects: none beyond the lookup.
 * Confirmed: retail's last act is the call to file_exists_on_disc, whose r3 is left as the
 *   result, and battle_character_action_archive_exists passes it on to a caller that tests it.
 *   The copy was declared void and returned it only while the host compiler left x0 alone; it
 *   returns it outright since the function trace build (the development notes, "Host runtime
 *   and aurora"; 2026-11-16).
 */
int battle_path_join_and_validate(const char *lhs, const char *rhs) {
    char path[0x100];

    block_fill_bytes(path, 0, 0xFF);
    /* strcat; no length check. */
    fn_8025F0B0(path, lhs);
    fn_8025F0B0(path, rhs);
    return file_exists_on_disc(path);
}

/* --- 0x8006C8C4: test that the battle state word +0x68 is zero --- */

/* Returns 1 when the word at battle_state + 0x68 is zero. */
/*
 * battle_state_word_68_is_zero: test that the battle state word +0x68 is zero.
 *
 * Game: returns !*(u32 *)(battle_state + 0x68).
 * In: none.
 * Out: 1 or 0.
 * Side effects: none.
 * Confirmed: read from the decompiled source; not traced in a run
 */
int battle_state_word_68_is_zero(void) {
    return (int)!*(u32 *)(((u8 *)&battle_state) + 0x68);
}

/* --- 0x8006C8DC: write the battle resource directory for a name --- */

/* "/BCHARA/" */
/* "/BEFF/" */

/* Writes the resource directory prefix for `name` into `prefix_out`: "/BEFF/"
   for kinds 2/3 and kind-1 names not in the 99xxxxx range, otherwise "/BCHARA/"
   (kind parsed by battle_parse_save_command_name). */
/*
 * battle_resource_directory_prefix: write the battle resource directory for a name.
 *
 * Game: writes "/BCHARA/" or "/BEFF/" by the kind parsed from the name.
 * In: output, name.
 * Out: none.
 * Side effects: writes the output.
 * Confirmed: the decompiled source, which titles it so; not traced in a run
 */
void battle_resource_directory_prefix(void *prefix_out, void *name) {
    s32 value;

    switch (battle_parse_save_command_name(name, &value)) {
    /* Kind 0 (M or C names) and unknown (0xFF): /BCHARA/. */
    case 0:
    default:
        fn_8025CB24(prefix_out, battle_character_loader_prefix);
        break;
    /* E names: value / 100000 == 99 keeps /BCHARA/. */
    case 1:
        switch (value / 100000) {
        case 99:
            goto case_one_rodata;
        default:
            goto case_one_small;
        }
    case_one_rodata:
        fn_8025CB24(prefix_out, battle_character_loader_prefix);
        break;
    case_one_small:
        fn_8025CB24(prefix_out, &battle_loader_prefix_format);
        break;
    case 2:
    case 3:
        fn_8025CB24(prefix_out, &battle_loader_prefix_format);
        break;
    }
}

/* --- 0x8006C9AC: find the n-th node of an object tree in preorder --- */

/* Returns the preorder node number `target_index` (0 = root) of an object tree linked
   by child +0x2C and sibling +0x30, or null. */
/*
 * ninja_tree_nth_node_preorder: find the n-th node of an object tree in preorder.
 *
 * Game: walks child +0x2C and sibling +0x30; null when the tree is smaller.
 * In: root, n (16-bit).
 * Out: the node or null.
 * Side effects: none.
 * Confirmed: the decompiled source, which titles it so; not traced in a run
 */
void *ninja_tree_nth_node_preorder(void *object_tree, int target_index_wide) { u16 target_index = (u16)target_index_wide; /* skies: narrowed on entry, as on PowerPC */
    u16 index;
    void *out;

    index = 0;
    out = 0;
    battle_ninja_tree_find_numbered_node(object_tree, target_index, &index, &out);

    return out;
}

/* --- 0x8006C9E4: preorder walk of a Ninja object tree to the node with a given number --- */

/*
 * Departure from the decomp: the tree is relocated model data (model_data.c) in
 * retail layout: each Ninja object is 0x34 bytes with its child and sibling links
 * (+0x2C, +0x30) as guest addresses (the same node as battle_model_tree_fade_vertex_alpha's), so the links
 * are followed with HOST(); the decomp's host pointers would read them at +0x30 and
 * +0x38. The node and the result stay host pointers, as ninja_tree_nth_node_preorder and its callers
 * pass them.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008.
 *
 * Counts nodes in preorder in *index (children before siblings) and records the
 * first node whose number equals `target` in *out.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

/* Recursive preorder walker for ninja_tree_nth_node_preorder: counts nodes in *index and
   records the node reached when *index equals target. */

void battle_ninja_tree_find_numbered_node(
    BattleNinjaTreeFindNumberedNodeNode *node,
    int target_wide,
    u16 *index,
    BattleNinjaTreeFindNumberedNodeNode **out
) {
    u16 target = (u16)target_wide; /* skies: narrowed on entry, as on PowerPC */
    if (target == *index) {
        if (*out == 0) {
            *out = node;
        }
    } else {
        (*index)++;
        if (node->child != 0) {
            battle_ninja_tree_find_numbered_node((BattleNinjaTreeFindNumberedNodeNode *)HOST(node->child), target, index, out);
        }
        if (node->next != 0) {
            battle_ninja_tree_find_numbered_node((BattleNinjaTreeFindNumberedNodeNode *)HOST(node->next), target, index, out);
        }
    }
}

/* --- 0x8006CEEC: read one value of a model record's chunk list --- */

/*
 * Departure from the decomp: the relocated model file keeps its retail layout (model_data.h), so its records
 * word and the record's +0x1C list are guest addresses, and records are 0x68 bytes (the
 * decomp's view read host pointers at +0x08 and +0x20 with a 0x70 stride). The value,
 * itself a guest address, is stored into *out as the 32-bit word it is, as retail does.
 * porting rules: "battle_model_record_read_chunk_value" (record_index is not bounds-checked, as in retail); "ABI
 * and data assumptions to preserve now"; Decision 0008.
 *
 * Reads values[value_index] of record `record_index`'s +0x1C list into *out; returns 0
 * when value_index is not below the list's count, else 1.
 */

s32 battle_model_record_read_chunk_value(
    BattleModelRecordReadChunkValueRoot *root,
    s32 *out,
    u32 value_index,
    s32 record_index
) {
    BattleModelRecordReadChunkValueValues *values =
        (BattleModelRecordReadChunkValueValues *)HOST(((BattleModelRecordReadChunkValueRecord *)HOST(root->records))[record_index].values);

    if (value_index >= values->count) {
        return 0;
    }

    *out = values->values[value_index];
    return 1;
}

/* --- 0x8006CF28: fetch a model record's first chunk item --- */

/*
 * Departure from the decomp: the relocated model file keeps its retail layout (model_data.h), so its records word,
 * the record's chunk list (+0x14) and the item are guest addresses; the item is stored
 * into *out as a host pointer, since every caller (battle_model_reference_fill, battle_stage_object_create,
 * battle_stage_object_create_for_record) declares its output a pointer variable.
 * porting rules: "battle_model_record_first_chunk_item" (retail tests record 0's list, not record `index`'s);
 * "ABI and data assumptions to preserve now"; Decision 0008.
 *
 * Unless record 0's chunk list is empty (count 0), stores the first item of record
 * `index`'s chunk list in *out.
 */

void battle_model_record_first_chunk_item(BattleModelRecordFirstChunkItemRoot *root, void **out, s32 index) {
    BattleModelRecordFirstChunkItemRecord *records = (BattleModelRecordFirstChunkItemRecord *)HOST(root->records);

    /* Retail tests record 0, not record `index`. */
    if (((BattleModelRecordFirstChunkItemChild *)HOST(records->child))->field_0 == 0) {
        return;
    }

    *out = HOST(((BattleModelRecordFirstChunkItemChild *)HOST(records[index].child))->field_4);
}

/* --- 0x8006CF54: skip the Ninja chunk headers of a loaded model's records --- */

/*
 * Departure from the decomp: the node is the host node of battle_resource.h, and the relocated
 * model file keeps its retail layout (model_data.h), so its records word, each record's
 * chunk list (+0x14), the list's first item and the word that item names are guest
 * addresses; skipping the 8-byte header adds 8 to that guest address. The record
 * counter is a u32 instead of a u8, which never ended for more than 255 records.
 * porting rules: "battle_model_skip_chunk_headers"; "ABI and data assumptions to
 * preserve now"; Decision 0008; Decision 0010.
 *
 * For each record of the node's model whose chunk list has a first item: when the data
 * that item points to starts with "NJCM" it is advanced past the 8-byte header and every
 * object of the chunk model gets flag 0x80000000 (ninja_tree_apply_mask_forward, operation 0); with
 * "NJBM" it is only advanced.
 */

/* "NJCM" */
/* "NJBM" */

void battle_model_skip_chunk_headers(BattleResourceNode *root) {
    u32 i;
    BattleModelRecordFirstChunkItemRecord *records;
    BattleModelSkipChunkHeadersList *list;

    i = 0;
    list = root->model_08;
    records = (BattleModelRecordFirstChunkItemRecord *)HOST(list->records);

    while (i < list->count) {
        BattleModelSkipChunkHeadersCursor *cursor;

        cursor = (BattleModelSkipChunkHeadersCursor *)HOST(((BattleModelSkipChunkHeadersChild *)HOST(records[i].child))->cursor);
        if (cursor != 0) {
            if (fn_8025EF48(HOST(cursor->ptr), &chunk_header_magic_a, 4) == 0) {
                cursor->ptr += 8;
                /* Operation 0 = OR the mask into each object's word 0. */
                ninja_tree_apply_mask_forward(HOST(cursor->ptr), 0x80000000, 0);
            } else if (fn_8025EF48(HOST(cursor->ptr), &chunk_header_magic_b, 4) == 0) {
                cursor->ptr += 8;
            }
        }
        i++;
    }
}

/* --- 0x8006D02C: drops one reference (+0x04) from a resource node --- */

/* Drops one reference (+0x04) from a resource node; at zero, destroys it
   with battle_resource_node_destroy. Returns the remaining count, or 0. */
s32 battle_resource_node_drop_reference(BattleResourceNodeDropReferenceState *state, s32 destroy_children) {
    s32 counter = state->counter;

    if (counter == 0) {
        return 0;
    }

    state->counter = counter - 1;
    {
        s16 remaining = state->counter;

        if (remaining == 0) {
            battle_resource_node_destroy(state, destroy_children);
            return 0;
        }

        return remaining;
    }
}

/* --- 0x8006D080: destroy a resource node --- */

/*
 * Departure from the decomp: the node is the
 * host node of battle_resource.h, and its model file keeps its retail layout
 * (model_data.h), so the records word, record 0's chunk list (+0x14) and texture list
 * (+0x20), and the list's first item are guest addresses. `child` starts null instead of
 * uninitialised.
 * porting rules: "battle_resource_node_destroy"; "ABI and data assumptions to
 * preserve now"; Decision 0008; Decision 0010.
 *
 * Frees the node's records block (+0x2C) and resource table (+0x30, battle_resource_free_table). With
 * `destroyChildren`, for each record of the model releases record 0's texture list and
 * the textures of the chunk item last taken (retail reads record 0's list on every pass)
 * through texture_cache_release_list, then the model (texture_cache_release_archive). Unlinks the node; when it was the
 * last node and children are destroyed, the next resource id (battle_state +0x00) falls
 * back to the previous node's id, or 0x100. Frees the model and the node.
 */

/* The chunk the list's first item names; +0x08 is released by address. */

void battle_resource_node_destroy(BattleResourceNode *state, s32 destroyChildren) {
    BattleResourceNode *next;
    BattleResourceNode *prev;

    if (state->records_30 != 0) {
        arena_free_list0_clone(state->records_30);
    }

    if (state->table_38 != 0) {
        battle_resource_free_table(state->table_38);
    }

    if (destroyChildren != 0) {
        BattleResourceNodeDestroyChunk *child = 0;
        u32 index;
        u16 i = 0;
        BattleModelSkipChunkHeadersList *list = state->model_08;

        while ((index = i) < list->count) {
            BattleResourceNodeDestroyRecord *records = (BattleResourceNodeDestroyRecord *)HOST(list->records);

            /* Retail reads record 0 here; `child` keeps the previous value otherwise. */
            if (((BattleModelRecordFirstChunkItemChild *)HOST(records->child))->field_0 != 0) {
                child = (BattleResourceNodeDestroyChunk *)HOST(((BattleModelRecordFirstChunkItemChild *)HOST(records[index].child))->field_4);
            }

            /* Record 0's table, released on every iteration (retail). */
            if (records->field_20 != 0 && *(u32 *)HOST(records->field_20) != 0) {
                texture_cache_release_list(HOST(records->field_20), 0);
            }

            if (child != 0 && child->field_8 != 0) {
                texture_cache_release_list(&child->field_8, 0);
            }

            i++;
        }

        texture_cache_release_archive(list, 0);
    }

    next = state->next_40;
    prev = state->previous_48;
    if (next != 0) {
        next->previous_48 = prev;
    } else if (destroyChildren != 0) {
        if (prev != 0) {
            ((u32 *)&battle_state)[0] = prev->identifier_00;
        } else {
            /* Same value battle_resource_allocate_lists initialises it to. */
            ((u32 *)&battle_state)[0] = 0x100;
        }
    }

    if (prev != 0) {
        prev->next_40 = next;
    }

    arena_free_list0_clone(state->model_08);
    arena_free_list0_clone(state);
}

/* --- 0x8006D1C4: test that the queued resource work is done --- */

static inline s16 find_pending(BattleResourcesReadyNode *node, s32 count) {
    if (node == 0) {
        return 0;
    }

    do {
        if (node->count == count) {
            return node->pending;
        }
        node = node->next;
    } while (node != 0);

    return 0;
}

/*
 * battle_resources_ready: test that the queued resource work is done.
 *
 * Game: false with a missing payload, a pending list entry, a failing global check or a slot in
 *   state 3.
 * In: none.
 * Out: 1 when ready.
 * Side effects: none.
 * Confirmed: read from the decompiled source; not traced in a run
 */
s32 battle_resources_ready(void) {
    BattleResourcesReadySlot *slot;
    s16 i;

    if ((slot = (*(BattleResourcesReadySlot * *)&battle_resource_registry)) == 0) {
        return 1;
    }

    for (;;) {
        s32 count = slot->count;

        if (count <= 0) {
            break;
        }
        if (slot->payload == 0) {
            goto payload_missing;
        }
        if (find_pending(battle_mld_references, count) != 0) {
            return 0;
        }
        goto next_slot;

payload_missing:
        return 0;

next_slot:
        slot++;
    }

    if (battle_resources_pending_total(1) != 0) {
        return 0;
    }

    for (i = 0; i < 12; i++) {
        if (battle_slot_activity_mode(i) == 3) {
            return 0;
        }
    }

    return 1;
}

/* --- 0x8006D2C4: sum the pending counts of the resource list --- */

/*
 * battle_resources_pending_total: sum the pending counts of the resource list.
 *
 * Game: adds pending over the nodes with a positive count.
 * In: unused.
 * Out: the sum (16-bit).
 * Side effects: none.
 * Confirmed: read from the decompiled source; not traced in a run
 */
s16 battle_resources_pending_total(s32 unused) {
    BattleResourcesReadyNode *node = battle_mld_references;
    s16 total = 0;

    if (node == 0) {
        return 0;
    }

    do {
        if (node->count > 0) {
            total += node->pending;
        }
        node = node->next;
    } while (node != 0);

    return total;
}

/* --- 0x8006D308: sweep the resource list once nothing is pending --- */

static inline s32 battle_resources_sweep_pending_all_clear(void)
{
    BattleResourcesSweepPendingNode *node = (*(BattleResourcesSweepPendingNode * *)&battle_mld_references);

    if (node == 0) {
        return 0;
    }
    for (;;) {
        BattleResourcesSweepPendingNode *next;

        if (node->pending != 0 && node->count > 0) {
            return 0;
        }
        next = node->next;
        if (next == 0) {
            break;
        }
        node = next;
    }
    return 1;
}

static inline BattleResourcesSweepPendingEntry *battle_resources_sweep_pending_find(const char *name)
{
    BattleResourcesSweepPendingEntry *entry = (*(BattleResourcesSweepPendingEntry * *)&battle_loaded_resources);

    if (entry->payload == 0) {
        return 0;
    }
    for (;;) {
        if (entry->payload != 0 && fn_8025EF88(name, entry->name) == 0) {
            return entry;
        }
        if (entry->next != 0) {
            entry = entry->next;
        } else {
            return 0;
        }
    }
}

/*
 * battle_resources_sweep_pending: sweep the resource list once nothing is pending.
 *
 * Game: for each node with a positive count and no pending flag resolves its name and handles its
 *   entry in battle_loaded_resources as the decompiled source.
 * In: none.
 * Out: as the decompiled source.
 * Side effects: writes the lists.
 * Confirmed: the decompiled source, which titles it so; not traced in a run
 */
void battle_resources_sweep_pending(void)
{
    BattleResourcesSweepPendingEntry *entry;
    BattleResourcesSweepPendingNode *node;
    char name[0x20];
    s32 identifier;
    s32 hundreds;
    s32 keep;

    node = (*(BattleResourcesSweepPendingNode * *)&battle_mld_references);
    if (node == 0) {
        return;
    }
    if (battle_resources_sweep_pending_all_clear() == 0) {
        return;
    }
    for (;;) {
        BattleResourcesSweepPendingNode *next;

        if (node->pending == 0 && node->count > 0) {
            battle_resource_id_format_name(node->count, name);
            entry = battle_resources_sweep_pending_find(name);
            if (entry != 0) {
                identifier = node->count;
                hundreds = identifier / 100;
                switch (hundreds) {
                case 0:
                case 1:
                case 5:
                case 1002:
                    keep = 1;
                    break;
                default:
                    switch (identifier / 100000) {
                    case 2: case 3: case 4: case 5: case 6: case 7: case 8: case 9: case 10:
                    case 13: case 14:
                    case 17: case 18:
                    case 21: case 22:
                    case 50: case 51:
                    case 99:
                        keep = 1;
                        break;
                    default:
                        switch (hundreds) {
                        case 23034:
                            keep = 1;
                            break;
                        default:
                            keep = 0;
                            break;
                        }
                        break;
                    }
                    break;
                }
                if (keep == 0) {
                    battle_resource_node_destroy(entry, 1);
                }
            }
        }
        next = node->next;
        if (next == 0) {
            break;
        }
        node = next;
    }
    battle_mld_free_released();
}

/* --- 0x8006D524: finish the resource cleanup once every request has cleared --- */

static inline s32 battle_resources_finish_cleanup_all_clear(void)
{
    BattleResourcesSweepPendingNode *node = (*(BattleResourcesSweepPendingNode * *)&battle_mld_references);

    if (node == 0) {
        return 0;
    }
    for (;;) {
        BattleResourcesSweepPendingNode *next;

        if (node->pending != 0 && node->count > 0) {
            return 0;
        }
        next = node->next;
        if (next == 0) {
            break;
        }
        node = next;
    }
    return 1;
}

static inline BattleResourcesFinishCleanupEntry *battle_resources_finish_cleanup_find(const char *name)
{
    BattleResourcesFinishCleanupEntry *entry = (*(BattleResourcesFinishCleanupEntry * *)&battle_loaded_resources);

    if (entry->payload == 0) {
        return 0;
    }
    for (;;) {
        if (entry->payload != 0 && fn_8025EF88(name, entry->name) == 0) {
            return entry;
        }
        if (entry->next != 0) {
            entry = entry->next;
        } else {
            return 0;
        }
    }
}

/*
 * battle_resources_finish_cleanup: finish the resource cleanup once every request has cleared.
 *
 * Game: returns 1 at once without a list and 0 while a positive request is pending; otherwise
 *   releases by the id classes of the decompiled source.
 * In: none.
 * Out: 1 when done.
 * Side effects: frees resources.
 * Confirmed: read from the decompiled source; not traced in a run
 */
s32 battle_resources_finish_cleanup(void)
{
    BattleResourcesSweepPendingNode *node;
    s32 identifier;
    s32 hundreds;
    s32 keep;

    node = (*(BattleResourcesSweepPendingNode * *)&battle_mld_references);
    if (node == 0) {
        return 1;
    }
    if (battle_resources_finish_cleanup_all_clear() == 0) {
        return 0;
    }
    for (;;) {
        BattleResourcesSweepPendingNode *next;

        if (node->pending == 0 && node->count > 0) {
            identifier = node->count;
            hundreds = identifier / 100;
            switch (hundreds) {
            case 0:
            case 1:
            case 5:
            case 1002:
                keep = 1;
                break;
            default:
                switch (identifier / 100000) {
                case 2: case 3: case 4: case 5: case 6: case 7: case 8: case 9: case 10:
                case 13: case 14:
                case 17: case 18:
                case 21: case 22:
                case 50: case 51:
                case 99:
                    keep = 1;
                    break;
                default:
                    switch (hundreds) {
                    case 23034:
                        keep = 1;
                        break;
                    default:
                        keep = 0;
                        break;
                    }
                    break;
                }
                break;
            }
            if (keep == 0) {
                char name[0x20];
                BattleResourcesFinishCleanupEntry *entry;

                battle_resource_id_format_name(identifier, name);
                entry = battle_resources_finish_cleanup_find(name);
                if (entry != 0) {
                    battle_resource_node_destroy(entry, 1);
                }
            } else {
                char name[0x20];
                BattleResourcesFinishCleanupEntry *entry;

                battle_resource_id_format_name(identifier, name);
                entry = battle_resources_finish_cleanup_find(name);
                if (entry != 0 && entry->auxiliary != 0) {
                    arena_free_list0_clone(entry->auxiliary);
                    entry->auxiliary = 0;
                }
            }
        }
        next = node->next;
        if (next == 0) {
            break;
        }
        node = next;
    }
    battle_mld_free_released();
    return 1;
}

/* --- 0x8006D7CC: free the released MLD references --- */

/*
 * Departure from the decomp: the MLD
 * reference list holds the host records of battle_resource.h, whose previous link sits
 * behind the next link (the decomp's view puts it before).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0010.
 *
 * Walks battle_mld_references; each record with no references and a positive id is unlinked and
 * freed (arena_free_list0_clone) once the walk has moved past it; when such a record has no
 * previous record the walk ends after freeing it.
 */

void battle_mld_free_released(void) {
    BattleMldReference *node = (*(BattleMldReference * *)&battle_mld_references);

    if (node == 0) {
        return;
    }

    for (;;) {
        BattleMldReference *removed;

        if (node->count_04 == 0 && node->id_00 > 0) {
            BattleMldReference *next = node->next_10;
            BattleMldReference *prev = node->previous_18;

            if (next != 0) {
                next->previous_18 = prev;
            }
            if (prev != 0) {
                prev->next_10 = next;
            }

            removed = node;
            node = prev;
            if (prev == 0) {
                if (removed != 0) {
                    arena_free_list0_clone(removed);
                }
                return;
            }
        } else {
            removed = 0;
        }

        if (node->next_10 != 0) {
            node = node->next_10;
            if (removed != 0) {
                arena_free_list0_clone(removed);
            }
        } else {
            if (removed != 0) {
                arena_free_list0_clone(removed);
            }
            return;
        }
    }
}

/* --- 0x8006D888: returns 0 while any MLD reference node with a positive id still has a nonzero count, else 1 --- */

/* Returns 0 while any MLD reference node with a positive id still has a
   nonzero count, else 1. */
int battle_mld_all_released(void) {
    BattleResourcesReadyNode *node = battle_mld_references;

    if (node == 0) {
        return 0;
    }

    for (;;) {
        BattleResourcesReadyNode *next;

        if (node->pending != 0 && node->count > 0) {
            return 0;
        }

        next = node->next;
        if (next == 0) {
            break;
        }
        node = next;
    }

    return 1;
}

/* --- 0x8006D8DC: release one reference to an MLD file id --- */

/* "Error: bFreeMldFileId MINUS" */

/* Drops one reference to MLD file id `count`; reports an underflow with
   "Error: bFreeMldFileId MINUS". */
/*
 * battle_mld_file_id_release: release one reference to an MLD file id.
 *
 * Game: decrements the count of the id's node in battle_mld_references; prints "Error: bFreeMldFileId
 *   MINUS" when it goes below 0.
 * In: the id.
 * Out: none.
 * Side effects: writes the node.
 * Confirmed: the decompiled source, which titles it so; not traced in a run
 */
void battle_mld_file_id_release(s32 count) {
    BattleResourcesReadyNode *node = battle_mld_references;

    if (node == 0) {
        return;
    }

    for (;;) {
        if (node->count == count) {
            node->pending -= 1;
            if (node->pending < 0) {
                debug_print_compiled_out(battle_mld_release_error);
            }
            return;
        }

        if (node->next == 0) {
            return;
        }
        node = node->next;
    }
}

/* --- 0x8006D954: add a reference to an MLD file id --- */

/*
 * Departure from the decomp: the MLD
 * reference list holds the host records of battle_resource.h, so a new record is
 * allocated and cleared at sizeof(BattleMldReference) instead of 0x14, with its previous
 * link behind the next link.
 * porting rules: "battle_mld_add_reference / battle_resource_allocate_lists"; "ABI and data
 * assumptions to preserve now"; Decision 0010.
 *
 * Id 0 returns 0. A listed id gets one more reference and returns the new count;
 * otherwise a record with one reference is appended and 1 is returned.
 */

void *memset(void *dest, int value, u32 count);

int battle_mld_add_reference(s32 count) {
    BattleMldReference *node = (*(BattleMldReference * *)&battle_mld_references);

    if (count == 0) {
        return 0;
    }

    for (;;) {
        if (node->id_00 == count) {
            node->count_04 += 1;
            return node->count_04;
        }

        if (node->next_10 != 0) {
            node = node->next_10;
            continue;
        }

        {
            BattleMldReference *prev = node;

            node->next_10 = arena_allocate_tracked(sizeof(BattleMldReference));
            node = node->next_10;
            memset(node, 0, sizeof(BattleMldReference));
            node->previous_18 = prev;
            node->id_00 = count;
            node->count_04 = 1;
        }
        return 1;
    }
}

/* --- 0x8006DA04: classify an encoded id into the special set --- */

/*
 * battle_mld_file_id_is_special: classify an encoded id into the special set.
 *
 * Game: tests quotients of id / 100 and id / 100000.
 * In: the id.
 * Out: 1 or 0.
 * Side effects: none.
 * Confirmed: read from the decompiled source; not traced in a run
 */
int battle_mld_file_id_is_special(s32 count) {
    s32 kind = count / 100;

    switch (kind) {
    case 0:
    case 1:
    case 5:
    case 1002:
        return 1;
    }

    switch (count / 100000) {
    case 2:
    case 3:
    case 4:
    case 5:
    case 6:
    case 7:
    case 8:
    case 9:
    case 10:
    case 13:
    case 14:
    case 17:
    case 18:
    case 21:
    case 22:
    case 50:
    case 51:
    case 99:
        return 1;
    }

    switch (kind) {
    case 23034:
        return 1;
    }

    return 0;
}

/* --- 0x8006DAF8: find a named payload in a record table --- */

/*
 * battle_record_table_find_named_payload: find a named payload in a record table.
 *
 * Game: considers records whose count is 9,999,999 and compares names.
 * In: the name.
 * Out: the payload or null.
 * Side effects: none.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void *battle_record_table_find_named_payload(char *name) {
    s32 offset = 0;
    s16 index = 0;
    s32 count;

    while ((count = *(s32 *)((char *)(*(BattleRecordTableFindNamedPayloadSlot * *)&battle_resource_registry) + offset)) > 0) {
        BattleRecordTableFindNamedPayloadSlot *slot = (BattleRecordTableFindNamedPayloadSlot *)((char *)(*(BattleRecordTableFindNamedPayloadSlot * *)&battle_resource_registry) + offset);

        if (count == 9999999 && fn_8025EF88(name, slot->name) == 0) {
            return (*(BattleRecordTableFindNamedPayloadSlot * *)&battle_resource_registry)[index].payload;
        }
        offset += sizeof(BattleRecordTableFindNamedPayloadSlot);
        index++;
    }

    return 0;
}

/* --- 0x8006DB94: are the registry's resources loaded? --- */

/*
 * Departure from the decomp: the
 * registry holds the host entries of battle_resource.h, walked by sizeof instead of the
 * retail 0x1C stride, with the payload at its host offset.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0010.
 *
 * Returns 0 at the first entry with a positive key and no payload; otherwise 1 when the
 * loader claim (bit 31 of battle_state +0x6C) is clear, else 0.
 */

int battle_registry_resources_loaded(void) {
    BattleRegistryEntry *record = battle_resource_registry;

    while (record->key_00 > 0) {
        if (record->payload_08 == 0) {
            return 0;
        }
        record++;
    }

    /* 1 when the claim bit is clear. */
    return (u32)__cntlzw(*(u32 *)(((u8 *)&battle_state) + 0x6C) & 0x80000000) >> 5;
}

/* --- 0x8006DBDC: start the resource-table loader --- */

/*
 * Departure from the decomp: the loader
 * task's payload is the host BattleLoader (battle_resource.h), allocated at its sizeof
 * instead of 0xAC, with the registry stored in its field; the task's slot 0 is read at
 * host +0x28 (SkiesTask).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009 (task header); Decision 0010.
 *
 * Unless a loader holds the claim (bit 31 of battle_state +0x6C), takes it, starts a
 * battle_loader_read_registry_files_task loader task over the registry battle_resource_registry and returns 1; else returns 0.
 */

int battle_start_resource_table_loader(void) {
    u32 *flags = (u32 *)(((u8 *)&battle_state) + 0x6C);
    SkiesTask *descriptor;
    int claimed;

    if ((*flags & 0x80000000) != 0) {
        claimed = 0;
    } else {
        *flags |= 0x80000000;
        claimed = 1;
    }

    if (claimed == 0) {
        return 0;
    }

    descriptor = task_set_task(task_layer4, battle_loader_read_registry_files_task);
    arena_allocate_filled(&descriptor->slots[0], sizeof(BattleLoader), 0);
    ((BattleLoader *)descriptor->slots[0])->entries_08 = battle_resource_registry;
    return 1;
}

/* --- 0x8006DC6C: start the character-file loader --- */

/*
 * Departure from the decomp: the loader
 * task's payload is the host BattleLoader (battle_resource.h), allocated at its sizeof
 * instead of 0xAC, with the registry stored in its field; the task's slot 0 is read at
 * host +0x28 (SkiesTask).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009 (task header); Decision 0010.
 *
 * Unless a loader holds the claim (bit 31 of battle_state +0x6C), takes it, starts a
 * battle_loader_fetch_character_files_task loader task over the registry battle_resource_registry and returns 1; else returns 0.
 */

int battle_start_character_file_loader(void) {
    u32 *flags = (u32 *)(((u8 *)&battle_state) + 0x6C);
    SkiesTask *descriptor;
    int claimed;

    if ((*flags & 0x80000000) != 0) {
        claimed = 0;
    } else {
        *flags |= 0x80000000;
        claimed = 1;
    }

    if (claimed == 0) {
        return 0;
    }

    descriptor = task_set_task(task_layer4, battle_loader_fetch_character_files_task);
    arena_allocate_filled(&descriptor->slots[0], sizeof(BattleLoader), 0);
    ((BattleLoader *)descriptor->slots[0])->entries_08 = battle_resource_registry;
    return 1;
}

/* --- 0x8006DCFC: start the character archive loader --- */

/*
 * Departure from the decomp: the
 * loader's payload is battle_loader_fetch_model_archives_task's host layout, allocated at its sizeof instead of 0xAC
 * and filled by field (the object, retail +0x94, sits at host +0x98, and the two keys
 * after it) instead of at raw retail offsets, which disagreed with the reader's view.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0010.
 *
 * Unless a loader holds the claim (bit 31 of battle_state +0x6C), takes it, starts a
 * battle_loader_fetch_model_archives_task task with the object and the two keys and returns 1; else returns 0.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

/* battle_loader_fetch_model_archives_task's host payload (its view, compiled for the host). */

int battle_start_character_archive_loader(void *owner, int first_value_wide, int second_value_wide) {
    s16 first_value = (s16)first_value_wide; s16 second_value = (s16)second_value_wide; /* skies: narrowed on entry, as on PowerPC */
    u32 *flags = (u32 *)(((u8 *)&battle_state) + 0x6C);
    BattleStartCharacterArchiveLoaderDescriptor *descriptor;
    int claimed;

    if ((*flags & 0x80000000) != 0) {
        claimed = 0;
    } else {
        *flags |= 0x80000000;
        claimed = 1;
    }

    if (claimed == 0) {
        return 0;
    }

    descriptor = task_set_task(task_layer4, battle_loader_fetch_model_archives_task);
    arena_allocate_filled(&descriptor->payload, sizeof(BattleLoaderFetchModelArchivesTaskPayload), 0);
    ((BattleLoaderFetchModelArchivesTaskPayload *)descriptor->payload)->field_94 = owner;
    ((BattleLoaderFetchModelArchivesTaskPayload *)descriptor->payload)->field_98 = first_value;
    ((BattleLoaderFetchModelArchivesTaskPayload *)descriptor->payload)->field_9A = second_value;
    return 1;
}

/* --- 0x8006DDBC: loader task: read each registry entry's file and publish the first twelve resource tables --- */

/*
 * Departure from the decomp: the battle globals battle_state keep
 * their retail layout (src/game/include/battle_globals.h). The twelve cached tables at +0x108
 * are guest addresses (guest.h) of the entry tables battle_resource_unpack_file builds (it returns a
 * pointer; the decomp declares an int and casts), and the twelve keys at +0x138 are the
 * s32 keys battle_resource_load_character_table compares, stored as 32-bit words where the decomp stores
 * pointer-sized values (porting rules "battle_loader_read_registry_files_task": entry i goes to +0x108 + 4i and
 * +0x138 + 4i). The loader payload and the registry entries keep the views the decomp
 * declares, which are the host BattleLoader and BattleRegistryEntry (battle_resource.h);
 * the entry's owner (retail +0x18, host +0x20) is the s32 id the registry's writers store,
 * read as one instead of through a pointer-sized member.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008; Decision 0010.
 *
 * State 1 resolves the next entry's file name (battle_resource_id_format_name, else the entry's own name),
 * picks the /BCHARA/ or /BEFF/ prefix from its key and starts the read; state 2 stores
 * the loaded file in the entry and, for the first twelve, publishes its table and key;
 * state 4 releases the loader claim (battle flag bit 31) and ends the task.
 */

/* "%s%s" */

/* Loader task callback (battle_start_resource_table_loader): loads each table entry's file from
   /BCHARA/ or /BEFF/ in turn, publishing the first 12 in battle_state,
   then releases the loader claim and ends the task. */
void battle_loader_read_registry_files_task(BattleLoaderReadRegistryFilesTaskTask *task) {
    BattleLoaderReadRegistryFilesTaskWork *work;

    work = task->work_24;
    /* 0: start, 1: request next entry, 2: wait for read, 4: finish. */
    switch (task->state_19) {
    case 0:
        task->state_19 = 1;
    case 1:
        if (work->entries_04[work->index_8C].field_00 > 0) {
            s32 value;
            char part[0x20];
            char path[0x40];

            /* Sentinel id: use the entry's own name. */
            if (battle_resource_id_format_name(work->entries_04[work->index_8C].field_00, work->path_0C) == 0) {
                fn_8025F120(work->path_0C, work->entries_04[work->index_8C].field_08);
            }

            /* Inlined battle_resource_directory_prefix prefix selection. */
            switch (battle_parse_save_command_name(work->path_0C, &value)) {
            case 0:
            default:
                fn_8025CB24(part, battle_character_loader_prefix);
                break;
            case 1:
                switch (value / 100000) {
                case 99:
                    goto use_rodata;
                default:
                    goto use_small;
                }
            use_rodata:
                fn_8025CB24(part, battle_character_loader_prefix);
                break;
            use_small:
                fn_8025CB24(part, &battle_loader_prefix_format);
                break;
            case 2:
            case 3:
                fn_8025CB24(part, &battle_loader_prefix_format);
                break;
            }

            fn_8025CB24(path, &(*(const char *)&battle_character_loader_format), part, work->path_0C);
            work->owner_08 = file_request_queue_read(path);
            work->index_8C++;
            task->state_19 = 2;
        } else {
            task->state_19 = 4;
        }
        break;
    case 2:
        if (file_request_is_complete(work->owner_08) == 1) {
            work->entries_04[work->index_8C - 1].field_04 = file_request_take_result(work->owner_08);
            /* index_8C is already incremented: arrays at +0x108 and +0x138. */
            if (work->index_8C - 1 < 0xC) {
                *(GuestPtr *)(((u8 *)&battle_state) + 0x104 + (work->index_8C * 4)) =
                    GUEST(battle_resource_unpack_file(work->entries_04[work->index_8C - 1].field_04));
                *(s32 *)(((u8 *)&battle_state) + 0x134 + (work->index_8C * 4)) =
                    work->entries_04[work->index_8C - 1].field_18;
            }
            task->state_19 = 1;
        }
        break;
    case 4:
        *(u32 *)(((u8 *)&battle_state) + 0x6C) = *(u32 *)(((u8 *)&battle_state) + 0x6C) << 1 >> 1;
        /* Ends the task. */
        task->flags_18 |= 0x40;
        break;
    }
}

/* --- 0x8006E00C: loader task: fetch the registry's character files --- */

/*
 * Departure from the decomp: the payload is the host BattleLoader and the registry holds the host entries
 * of battle_resource.h (the decomp's views put the owner at host +0x20 as 8 bytes and
 * agree on the rest); the task's payload is read from slot 0 at host +0x28 (SkiesTask).
 * Each file is put into host byte order as it arrives (battle_files.h; plan section 5.3):
 * a .STD record table or resource table is converted, a model file is left to
 * model_load_relocate_mld. The files reach battle_character_attach_records, battle_character_load_records_from_registry and battle_resource_load_character_table through
 * battle_record_table_find_named_payload, which convert nothing.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009 (task header); Decision 0010.
 *
 * State 1: for the next entry with a positive key, names the file (battle_resource_id_format_name, or the
 * entry's own name for a named entry); a file in the ARAM resource table (aram_cache_find_path,
 * aram_cache_read_back) becomes the entry's payload at once; otherwise it is requested from
 * "/BCHARA/" or "/BEFF/" (the inlined battle_resource_directory_prefix prefix choice) and state 2 waits for
 * it (file_request_is_complete, file_request_take_result). With no entry left, state 4 clears the loader claim
 * (bit 31 of battle_state +0x6C) and ends the task.
 */

/* A loaded character file into host order: .STD tables are converted, models left. */
static void *to_host(void *file)
{
    if (file != 0) {
        skies_battle_std_to_host(file, battle_block_length(file));
    }
    return file;
}

void battle_loader_fetch_character_files_task(SkiesTask *task) {
    BattleLoader *work;

    work = task->slots[0];
    switch (task->state) {
    case 0:
        task->state = 1;
    case 1:
        if (work->entries_08[work->index_98].key_00 > 0) {
            s32 value;
            s32 resource_index;
            void *resource;
            char part[0x20];
            char path[0x40];

            if (battle_resource_id_format_name(work->entries_08[work->index_98].key_00, work->name_18) == 0) {
                fn_8025F120(work->name_18, work->entries_08[work->index_98].name_10);
            }

            resource_index = ((s32 (*)(const char *))aram_cache_find_path)(work->name_18);
            /* resource_index != -1 */
            if ((u32)(resource_index + 0x10000) != 0xFFFF) {
                resource = aram_cache_read_back(resource_index);
                if (resource != 0) {
                    work->entries_08[work->index_98].payload_08 = to_host(resource);
                    work->index_98++;
                    break;
                }
            }

            /* Inlined battle_resource_directory_prefix prefix selection. */
            switch (battle_parse_save_command_name(work->name_18, &value)) {
            case 0:
            default:
                fn_8025CB24(part, battle_character_loader_prefix);
                break;
            case 1:
                switch (value / 100000) {
                case 99:
                    goto use_rodata;
                default:
                    goto use_small;
                }
            use_rodata:
                fn_8025CB24(part, battle_character_loader_prefix);
                break;
            use_small:
                fn_8025CB24(part, &battle_loader_prefix_format);
                break;
            case 2:
            case 3:
                fn_8025CB24(part, &battle_loader_prefix_format);
                break;
            }

            fn_8025CB24(path, &(*(const char *)&battle_character_loader_format), part, work->name_18);
            work->handle_10 = file_request_queue_read(path);
            work->index_98++;
            task->state = 2;
        } else {
            task->state = 4;
        }
        break;
    case 2:
        if (file_request_is_complete(work->handle_10) == 1) {
            work->entries_08[work->index_98 - 1].payload_08 = to_host(file_request_take_result(work->handle_10));
            task->state = 1;
        }
        break;
    case 4:
        *(u32 *)(((u8 *)&battle_state) + 0x6C) = *(u32 *)(((u8 *)&battle_state) + 0x6C) << 1 >> 1;
        /* Ends the task. */
        task->flags |= 0x40;
        break;
    }
}

/* --- 0x8006E244: load an archive entry's model into the resource list --- */

/*
 * Departure from the decomp: the loaded-resource list holds the host nodes of battle_resource.h
 * (allocated at sizeof(BattleResourceNode)); the archive entry keeps its retail layout,
 * so its data word is the guest address its loader relocated it to; and the relocated
 * model file keeps its retail layout (model_data.h), so its records word, each record's
 * chunk list (+0x14) and texture list (+0x20), and the list's first item are guest
 * addresses. `texture` starts null instead of uninitialised.
 * Port rule: preserve retail ABI and data assumptions;
 * "battle_archive_load_entry_model" (attach_model reads `texture` before assignment); Decision 0008;
 * Decision 0010.
 *
 * Takes the size, data and name of a keyed archive entry (mode 0, named by battle_resource_id_format_name
 * from its key) or of a named entry (mode 1; no caller uses it). Returns at once when a
 * node with that name is loaded; otherwise loads the model into the empty list head or a
 * new node appended to the list: mode 0 copies the data into a new block first, mode 1
 * uses it in place; relocates it (model_load_register_textures), adjusts its chunk models (battle_model_skip_chunk_headers),
 * names the node with count 0, registers the textures of each record (texture_cache_register_list;
 * like retail, the chunk-list and texture-list tests read record 0 on every pass and
 * `texture` keeps its previous value when record 0's list is empty) and sets node flag
 * 0x20000000.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

/* The chunk the list's first item names; +0x08 is a word texture_cache_register_list takes by address. */

/* A record's chunk list: count, then the items. */

/* model_data.h's 0x68-byte record, retail layout. */

/* Mode 1 source: a named resource entry (retail layout; no caller passes one). */

/* Returns a heap copy of the resource data. */
static inline void *copy_payload(void *data, u32 size)
{
    void *payload = arena_allocate_tracked(size);

    memcpy(payload, data, size);
    return payload;
}

/* Loads the model into `node` and registers its textures. */
static inline void attach_model(BattleResourceNode *node, int mode_wide, void *data, u32 size,
                                const char *name)
{
    s8 mode = (s8)mode_wide; /* skies: narrowed on entry, as on PowerPC */
    void *payload;
    BattleArchiveLoadEntryModelTexture *texture;
    u16 i;
    BattleArchiveLoadEntryModelModel *model;
    BattleArchiveLoadEntryModelRecord *records;
    u32 index;

    texture = 0;
    payload = mode != 0 ? data : copy_payload(data, size);
    node->model_08 = model_load_register_textures(payload);
    battle_model_skip_chunk_headers(node);
    fn_8025F120(node->name_10, name);
    node->count_04 = 0;
    model = node->model_08;
    i = 0;
    while ((index = i) < model->count_00) {
        records = (BattleArchiveLoadEntryModelRecord *)HOST(model->records_04);
        if (((BattleArchiveLoadEntryModelChild *)HOST(records->child_14))->cursor_00 != 0) {
            texture = (BattleArchiveLoadEntryModelTexture *)HOST(((BattleArchiveLoadEntryModelChild *)HOST(records[index].child_14))->texture_04);
        }
        if (records->resource_20 != 0 &&
            ((BattleArchiveLoadEntryModelResource *)HOST(records->resource_20))->handle_00 != 0) {
            texture_cache_register_list(HOST(records->resource_20));
        }
        if (texture != 0 && texture->handle_08 != 0) {
            texture_cache_register_list(&texture->handle_08);
        }
        i++;
    }
    node->flags_50 |= 0x20000000u;
}

void battle_archive_load_entry_model(void *source, int mode_wide)
{
    s8 mode = (s8)mode_wide; /* skies: narrowed on entry, as on PowerPC */
    BattleResourceNode *node;
    u32 size;
    void *data;
    char name[0x20];

    switch (mode) {
    case 0: {
        BattleArchiveEntry *keyed = source;

        size = keyed->size_08;
        data = HOST(keyed->data_04);
        battle_resource_id_format_name(keyed->key_00, name);
        break;
    }
    case 1: {
        BattleArchiveLoadEntryModelNamedEntry *named = source;

        size = named->size_18;
        data = HOST(named->data_1C);
        fn_8025F120(name, named->name_00);
        break;
    }
    }

    node = battle_loaded_resources;
    if (node->model_08 == 0) {
        attach_model(node, mode, data, size, name);
        return;
    }

    for (;;) {
        if (node->model_08 != 0 && fn_8025EF88(name, node->name_10) == 0) {
            return;
        }
        if (node->next_40 == 0) {
            break;
        }
        node = node->next_40;
    }

    /* No node has this name: append a new node and load the model into it. */
    {
        BattleResourceNode *fresh;

        node->next_40 = arena_allocate_tracked(sizeof(BattleResourceNode));
        fresh = node->next_40;
        memset(fresh, 0, sizeof(BattleResourceNode));
        fresh->previous_48 = node;
        attach_model(fresh, mode, data, size, name);
    }
}

/* --- 0x8006E4CC: load the next run of an archive's models --- */

/*
 * Departure from the decomp: the archive keeps its retail layout (battle_resource.h, BattleArchive), so each
 * entry's data offset is relocated to a guest address instead of `offset + (u32)block`,
 * and the shrink size is taken from the host address it names. The loop computes the
 * entries and base once.
 * Port rule: preserve retail ABI and data assumptions;
 * "Loop re-derivation after relocation calls — battle_archive_load_next_run / battle_character_loader_task"; Decision 0008.
 *
 * Walks the entries backwards from the last one not yet loaded (count - *loaded - 1)
 * down to `keep` entries further (not below 0): relocates each entry's data, loads it
 * (battle_archive_load_entry_model, mode 0) and counts it in *loaded. Then shrinks the block to end where
 * the lowest entry's data starts (arena_allocate_or_resize_list0) and stores the result in *result.
 * Returns 1 while entries remain below, 0 when entry 0 was loaded.
 */

s32 battle_archive_load_next_run(BattleArchive *block, s16 *loaded, s32 keep, u32 **result)
{
    BattleArchiveEntry *entries;
    s16 last;
    s16 index;
    s16 stop;

    entries = block->entries_08;
    last = block->count_04 - *loaded;
    last--;
    if (last < 0) {
        last = 0;
    }
    stop = last - keep;
    if (stop < 0) {
        stop = 0;
    }
    for (index = last; index >= stop; index--) {
        entries[index].data_04 = GUEST((u8 *)block + entries[index].data_04);
        ((void (*)(BattleArchiveEntry *, s8))battle_archive_load_entry_model)(&entries[index], 0);
        (*loaded)++;
    }
    *result = arena_allocate_or_resize_list0(block, (u32)((u8 *)HOST(entries[stop].data_04) - (u8 *)block));
    if (stop != 0) {
        return 1;
    }
    return 0;
}

/* --- 0x8006E5BC: test that a resource block's entry keys are unique --- */

/*
 * battle_resource_block_keys_unique: test that a resource block's entry keys are unique.
 *
 * Game: compares each 0x10-byte entry's key with all later ones.
 * In: the block.
 * Out: 1 or 0.
 * Side effects: none.
 * Confirmed: read from the decompiled source; not traced in a run
 */
int battle_resource_block_keys_unique(BattleResourceBlockKeysUniqueBlock *block)
{
    s16 count = block->count_04;
    BattleResourceBlockKeysUniqueEntry *entries = block->entries_08;
    u32 key;
    s16 outer;
    s16 inner;

    if (count <= 1) {
        return 1;
    }

    for (outer = 0; outer < count - 1; outer++) {
        key = entries[outer].key;

        for (inner = outer + 1; inner < count; inner++) {
            if (key == entries[inner].key) {
                return 0;
            }
        }
    }

    return 1;
}

/* --- 0x8006E640: load the next few models of an archive in order --- */

/*
 * Departure from the decomp: the archive keeps its retail layout (battle_resource.h, BattleArchive), so
 * each entry's data offset is relocated to a guest address instead of
 * `offset + (u32)block`. The cursor is a host pointer in the loader's host payload
 * (BattleLoader.entry_B0), where retail keeps it in the 4-byte slot +0xA4.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008; Decision 0010.
 *
 * Starts at entry 0 when *entry_count is 0, else at *cursor. For up to `remaining`
 * entries: returns 0 once *entry_count reaches the archive's count; otherwise relocates
 * the entry's data, loads it (battle_archive_load_entry_model, mode 0), counts it and steps on. Stores the
 * next entry in *cursor and returns 1.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

int battle_archive_load_next_few(BattleArchive *block, BattleArchiveEntry **cursor,
                s16 *entry_count, int remaining_wide)
{
    s16 remaining = (s16)remaining_wide; /* skies: narrowed on entry, as on PowerPC */
    BattleArchiveEntry *entry;

    if (*entry_count == 0) {
        entry = block->entries_08;
    } else {
        entry = *cursor;
    }

    while (remaining != 0) {
        if (block->count_04 <= *entry_count) {
            return 0;
        }

        entry->data_04 = GUEST((u8 *)block + entry->data_04);
        ((void (*)(BattleArchiveEntry *, s8))battle_archive_load_entry_model)(entry, 0);

        (*entry_count)++;
        remaining--;
        entry++;
    }

    *cursor = entry;
    return 1;
}

/* --- 0x8006E6E4: load every model of a read-ahead archive --- */

/*
 * Departure from the decomp: the archive is put into host byte order first (battle_files.h; plan section 5.3), here
 * at its only consumer, right after battle_character_read_files_ahead / battle_command_call_chara_task read it into
 * battle_state +0x104; it keeps its retail layout (battle_resource.h, BattleArchive), so
 * each entry's data offset is relocated to a guest address instead of
 * `offset + (u32)block`.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008; Decision 0010.
 *
 * For each entry in order: relocates its data and loads it (battle_archive_load_entry_model, mode 0).
 * Returns 0.
 */

int battle_archive_load_all_models(BattleArchive *block)
{
    BattleArchiveEntry *entry;
    s16 index;

    skies_battle_archive_to_host(block, battle_block_length(block));
    index = 0;
    entry = block->entries_08;
    while (index < block->count_04) {
        entry->data_04 = GUEST((u8 *)block + entry->data_04);
        ((void (*)(BattleArchiveEntry *, s8))battle_archive_load_entry_model)(entry, 0);
        entry++;
        index++;
    }

    return 0;
}

/* --- 0x8006E75C: register a name in the resource registry --- */

/*
 * Departure from the decomp: the registry holds the host entries of battle_resource.h; the owner is a 32-bit id
 * (battle_queue_character_models, battle_register_character_models and battle_cupil_models_register pass s32 keys, the others 0), not an
 * address, so it is an int, which keeps the entry at the shape the registry's other
 * views compile to. The terminator after entry 0x7F lands in the registry's 0x81st entry.
 * Port rule: preserve retail ABI and data assumptions;
 * "Recovered 2026-09-27 (batch 11)" (battle_resource_register_id's terminator); Decision 0010.
 *
 * Walks the entries with a positive key: an entry with this name returns, as does the
 * 128th entry. Otherwise the first free entry takes the name, the named key 9999999, no
 * payload and the owner, and the next entry becomes the terminator (-1).
 */

void battle_registry_register_name(BattleRegistryEntry *entries, char *name, int owner)
{
    s16 index;

    index = 0;

    while (entries[index].key_00 > 0) {
        if (fn_8025EF88(name, entries[index].name_10) == 0) {
            return;
        }

        index++;
        if (index >= 128) {
            return;
        }
    }

    fn_8025F120(entries[index].name_10, name);
    entries[index].key_00 = BATTLE_REGISTRY_NAMED;
    entries[index].payload_08 = 0;
    entries[index].owner_20 = owner;
    entries[index + 1].key_00 = -1;
}

/* --- 0x8006E810: find the live list node of an id --- */

/*
 * battle_resource_node_find_by_id: find the live list node of an id.
 *
 * Game: formats the id's name and walks the chain (+0x38) comparing names.
 * In: the id.
 * Out: the node or null.
 * Side effects: none.
 * Confirmed: read from the decompiled source; not traced in a run
 */
BattleResourceNodeFindByIdNode* battle_resource_node_find_by_id(int identifier) {
    char name[0x20];
    BattleResourceNodeFindByIdNode* node;

    battle_resource_id_format_name(identifier, name);
    node = (*(BattleResourceNodeFindByIdNode* *)&battle_loaded_resources);

    if (node->payload == 0) {
        return 0;
    }

    for (;;) {
        if (node->payload != 0 && fn_8025EF88(name, node->name) == 0) {
            return node;
        }

        if (node->next != 0) {
            node = node->next;
        } else {
            return 0;
        }
    }
}

/* --- 0x8006E898: test whether a named live node exists --- */

/*
 * battle_resource_node_name_exists: test whether a named live node exists.
 *
 * Game: walks the chain comparing the string at +0x0C of nodes with a payload.
 * In: the name.
 * Out: 1 or 0.
 * Side effects: none.
 * Confirmed: read from the decompiled source; not traced in a run
 */
int battle_resource_node_name_exists(const char* name) {
    BattleResourceNodeFindByIdNode* node = (*(BattleResourceNodeFindByIdNode* *)&battle_loaded_resources);

    if (node->payload == 0) {
        return 0;
    }

    for (;;) {
        if (node->payload != 0 && fn_8025EF88(name, node->name) == 0) {
            return 1;
        }

        if (node->next != 0) {
            node = node->next;
        } else {
            return 0;
        }
    }
}

/* --- 0x8006E924: find or load a named resource node --- */

/*
 * Departure from the decomp: the
 * loaded-resource list holds the host nodes of battle_resource.h, so a new node is
 * allocated and cleared at sizeof(BattleResourceNode) instead of 0x44, and the links,
 * name and model are read at the host node's offsets.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0010.
 *
 * With an empty list head, loads into the head: from `source`/`name` through
 * battle_model_load_by_path when `payload` is null, else by relocating the in-memory model `payload`
 * (model_load_register_textures) and adjusting its chunk models (battle_model_skip_chunk_headers); names it, sets its count
 * to 1 and returns 1. Otherwise walks the list: a node with a model and this name gets
 * one more reference and its count is returned; at the end a new node is appended,
 * loaded the same way, and returns 1. The node goes to *out.
 */

s16 battle_resource_node_find_or_load(void *source, const char *name,
                BattleResourceNode **out, void *payload) {
    BattleResourceNode *next;
    BattleResourceNode *node;

    node = battle_loaded_resources;
    if (node->model_08 == 0) {
        if (payload == 0) {
            battle_model_load_by_path(source, name, node);
        } else {
            node->model_08 = model_load_register_textures(payload);
            battle_model_skip_chunk_headers(node);
        }

        fn_8025F120(node->name_10, name);
        node->count_04 = 1;
        *out = node;
        return node->count_04;
    }

    for (;;) {
        if (node->model_08 != 0 &&
            fn_8025EF88(name, node->name_10) == 0) {
            *out = node;
            node->count_04++;
            return node->count_04;
        }

        if (node->next_40 != 0) {
            node = node->next_40;
        } else {
            node->next_40 = arena_allocate_tracked(sizeof(BattleResourceNode));
            next = node->next_40;
            memset(next, 0, sizeof(BattleResourceNode));
            next->previous_48 = node;

            if (payload == 0) {
                battle_model_load_by_path(source, name, next);
            } else {
                next->model_08 = model_load_register_textures(payload);
                battle_model_skip_chunk_headers(next);
            }

            fn_8025F120(next->name_10, name);
            next->count_04 = 1;
            *out = next;
            return next->count_04;
        }
    }
}

/* --- 0x8006EA70: find or load a resource node from a model already in memory --- */

/*
 * Departure from the decomp: the model is passed on as a pointer; the decomp passes it through
 * an int (battle_stage_load_models_and_buffers hands it a relocated archive entry's data), which would cut a host
 * address to 32 bits. The reference count is returned, as battle_resource_node_find_or_load_empty does.
 * Port rule: preserve retail ABI and data assumptions.
 *
 * Calls battle_resource_node_find_or_load(source, name, out, payload).
 */

s16 battle_resource_node_from_memory(void *first, void *second, void *third, void *payload) {
    return battle_resource_node_find_or_load(first, second, third, payload);
}

/* --- 0x8006EA90: find or load a named resource node with no payload --- */

/*
 * Departure from the decomp: returns battle_resource_node_find_or_load's reference count, which battle_model_reference_fill reads; retail
 * leaves it in r3 from a function declared void.
 * porting rules: "battle_resource_node_find_or_load_empty".
 *
 * Calls battle_resource_node_find_or_load(source, name, out, NULL), which finds the node named `name` in the
 * loaded-resource list (adding a reference) or loads it from `source`.
 */

s16 battle_resource_node_find_or_load_empty(void *name, void *context, void *handle) {
    return battle_resource_node_find_or_load(name, context, handle, 0);
}

/* --- 0x8006EAB4: returns 1 when `wanted` is in the battle_loaded_resources resource list with exactly one reference, else 0 --- */

/* Returns 1 when `wanted` is in the battle_loaded_resources resource list with exactly
   one reference, else 0. */
int battle_resource_has_single_reference(Node *wanted) {
    Node *node;

    node = (*(Node * *)&battle_loaded_resources);
    if (node->payload_08 == 0) {
        return 0;
    }

    while (1) {
        Node *next;

        if (node == wanted) {
            return node->state_04 == 1;
        }

        next = node->next_38;
        if (next != 0) {
            node = next;
            continue;
        } else {
            break;
        }
    }

    return 0;
}

/* --- 0x8006EB04: allocate the resource list heads and the resource registry --- */

/*
 * Departure from the decomp: the loaded-resource list head and the MLD reference list head are
 * the host records of battle_resource.h, allocated at their host sizes instead of 0x44
 * and 0x14, and the registry holds 0x81 host entries instead of 0xE00 bytes (128 retail
 * entries of 0x1C), since battle_resource_register_id and battle_registry_register_name write the terminator after entry
 * 0x7F. The next resource id goes to the battle globals' +0x00 word as before.
 * Port rule: preserve retail ABI and data assumptions;
 * "Recovered 2026-09-27 (batch 11)" (battle_resource_register_id); Decision 0010.
 *
 * Allocates and clears the loaded-resource list head (battle_loaded_resources), sets the next
 * resource id (battle_state +0x00) to 0x100, allocates and clears the MLD reference
 * list head (battle_mld_references) with id -1, and allocates the cleared registry
 * (battle_resource_registry) terminated by id -1.
 */

void battle_resource_allocate_lists(void) {
    void *ptr;

    ptr = arena_allocate_tracked(sizeof(BattleResourceNode));
    battle_loaded_resources = ptr;
    memset(ptr, 0, sizeof(BattleResourceNode));

    ((u32 *)&battle_state)[0] = 0x100;

    ptr = arena_allocate_tracked(sizeof(BattleMldReference));
    (*(BattleMldReference * *)&battle_mld_references) = ptr;
    memset(ptr, 0, sizeof(BattleMldReference));

    (*(BattleMldReference * *)&battle_mld_references)->id_00 = -1;
    arena_allocate_filled((void **)&battle_resource_registry, BATTLE_REGISTRY_ENTRIES * sizeof(BattleRegistryEntry), 0);
    battle_resource_registry->key_00 = -1;
}

/* --- 0x8006EB88: load a battle model by path and name --- */

/*
 * Departure from the decomp: the
 * battle globals battle_state keep their retail layout (src/game/include/battle_globals.h), so
 * the read-ahead model file at +0xF8 is a guest address (guest.h), converted to a host
 * pointer for model_load_register_textures. The resource registry battle_resource_registry and the loader state keep
 * the views the decomp declares. The name key battle_parse_save_command_name stores is an s32, kept in an
 * s32 local instead of a pointer-sized one.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008; Decision 0010.
 *
 * Builds the full path ("/BCHARA/" prefix unless the path is absolute). A crew model
 * ("cr...") comes from the registry's 9999999 entry with the formatted name. Otherwise
 * the read-ahead file at +0xF8 is used and consumed, or the registry entry with the
 * name's key. Without a model the path is loaded with model_load_with_textures; battle_model_skip_chunk_headers finishes
 * the state.
 */

static inline void *lookup_model_name(char *name) {
    s32 offset;
    s16 index;
    s32 key;

    index = 0;
    offset = 0;
    while ((key = ((BattleModelLoadByPathEntry *)((char *)(*(BattleModelLoadByPathEntry * *)&battle_resource_registry) + offset))->key) > 0) {
        BattleModelLoadByPathEntry *entry = (BattleModelLoadByPathEntry *)((char *)(*(BattleModelLoadByPathEntry * *)&battle_resource_registry) + offset);

        if (key == 9999999 && fn_8025EF88(name, entry->name) == 0) {
            return (*(BattleModelLoadByPathEntry * *)&battle_resource_registry)[index].payload;
        }
        offset += sizeof(BattleModelLoadByPathEntry);
        index++;
    }
    return 0;
}

static inline s32 is_crew_model_name(const char *name) {
    if ((s8)name[0] == 'c' || (s8)name[0] == 'C') {
        if ((s8)name[1] == 'r' || (s8)name[1] == 'R') {
            return 1;
        }
    }
    return 0;
}

void battle_model_load_by_path(const char *path, const char *name, BattleModelLoadByPathState *state) {
    char full_path[0x40];
    char model_name[0x40];
    s32 key;
    s16 index;

    if ((s8)path[0] != '/') {
        fn_8025F120(full_path, battle_model_path_start);
        fn_8025F0B0(full_path, path);
        fn_8025F0B0(full_path, name);
    } else {
        fn_8025CB24(full_path, battle_character_loader_format, path, name);
    }

    index = 0;
    if (is_crew_model_name(name)) {
        void *payload;

        fn_8025CB24(model_name, battle_model_load_by_path_format, name);
        payload = lookup_model_name(model_name);
        if (payload != 0) {
            state->model = model_load_register_textures(payload);
        } else {
            debug_print_compiled_out(battle_model_load_error);
        }
    } else {
        battle_parse_save_command_name(name, &key);
        if (battle_state.read_ahead_model != 0) {
            state->model = model_load_register_textures(HOST(battle_state.read_ahead_model));
            battle_state.read_ahead_model = 0;
        } else {
            s32 offset = 0;

            while (((BattleModelLoadByPathEntry *)((char *)(*(BattleModelLoadByPathEntry * *)&battle_resource_registry) + offset))->key > 0) {
                if (key == ((BattleModelLoadByPathEntry *)((char *)(*(BattleModelLoadByPathEntry * *)&battle_resource_registry) + offset))->key) {
                    void *payload = (*(BattleModelLoadByPathEntry * *)&battle_resource_registry)[index].payload;

                    if (payload != 0) {
                        state->model = model_load_register_textures(payload);
                    }
                    break;
                }
                offset += sizeof(BattleModelLoadByPathEntry);
                index++;
            }
        }
    }

    if (state->model == 0) {
        state->model = model_load_with_textures(full_path);
    }
    battle_model_skip_chunk_headers(state);
}

/* --- 0x8006EDA0: pick the next usable entry of the rotating selector table --- */

/*
 * battle_selector_next_usable: pick the next usable entry of the rotating selector table.
 *
 * Game: starts after the global selector and examines up to twelve entries; a -1 sentinel returns
 *   -1.
 * In: none.
 * Out: the entry, or -1.
 * Side effects: as the decompiled source.
 * Confirmed: read from the decompiled source; not traced in a run
 */
s32 battle_selector_next_usable(void) {
    s8 *table;
    s32 candidate;
    s32 index;
    SkiesBattleMember **records;
    BattleCommandRecord *entries;

    table = battle_turn_order;
    records = battle_members;
    entries = battle_command_records;
    index = battle_turn_index;
    table += index;

    for (;;) {
        index++;
        table++;
        if (index >= 12) {
            return -1;
        }

        candidate = *table;
        if (candidate == -1) {
            return -1;
        }
        if (battle_slot_is_able(candidate) == 0) {
            continue;
        }
        if ((records[candidate]->status & 0x6500) != 0) {
            continue;
        }
        if (entries[candidate].kind == 11) {
            continue;
        }
        return candidate;
    }
}

/* --- 0x8006EE54: classify a command that goes first in the round --- */

s32 battle_command_goes_first_class(s32 index) {
    switch (battle_command_records[index].kind) {
    case 4:
        return 1;

    case 6:
        if (index <= 3) {
            return 2;
        }
        break;

    case 2:
        if (magic_records[(u8)battle_command_records[index].value].kind == 2) {
            return 2;
        }
        break;

    case 12:
        switch ((u8)battle_resource_class_byte((s16)battle_command_records[index].value)) {
        case 0x25:
        case 0x26:
        case 0x27:
        case 0x28:
        case 0x2A:
        case 0x43:
            return 2;
        }
        break;

    case 8:
        if (battle_command_records[index].value == 0x3D) {
            return 2;
        }
        break;
    }

    return 0;
}

/* --- 0x8006EF48: Spirit recovery at the end of a round --- */

/*
 * battle_spirit_recover_end_of_round: the party's Spirit recovery, run by the end-of-round upkeep.
 *
 * Game: adds to the battle's Spirit gauge, for each party member able to act and
 *   without a status in 0x3100, that character's per-round value (party_derived_stats row
 *   +0x06) plus the member's bonus (+0x10C), and caps the gauge at its limit.
 * In: none; the members battle_members[0..3], the character kinds battle_slot_characters.
 * Out: nothing.
 * Side effects: party_spirit current (+0x08) and displayed (+0x0A).
 * Confirmed: read from code (2026-11-16); the gauge's addresses were confirmed with
 *   cheat watches.
 */

void battle_spirit_recover_end_of_round(void)
{
    s32 total;
    s32 index;
    SkiesBattleMember *member;

    for (index = 0, total = 0; index <= 3; index++) {
        if (battle_slot_is_able((s8)index) != 0) {
            member = battle_members[index];
            if ((member->status & 0x3100) == 0) {
                total += party_derived_stats[battle_slot_characters[index]].value_06;
                total += member->spirit_bonus;
            }
        }
    }
    party_spirit->current += total;
    party_spirit->display += total;
    if (party_spirit->current > party_spirit->limit) {
        party_spirit->current = party_spirit->limit;
    }
    party_spirit->display = party_spirit->current;
}

/* --- 0x8006F020: battle phase: end of battle --- */

/*
 * Departure from the decomp: the battle
 * result battle_result has the host layout config/retail_data.json gives it
 * (battle_phase_victory_results's BattlePhaseVictoryResultsResult): its +0x1C word is the experience table pointer
 * (growth_tables, a pointer global), 8 host bytes, so the member results follow at
 * host +0x28. The decomp's view here declared it an s32 and put the members at +0x20,
 * and stored a cut pointer; the field and the global are pointers here.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes).
 *
 * Fills the battle result (shares, flags, the experience table and each party
 * member's results), then runs the end-of-battle steps and moves the battle to its
 * exit state.
 */

/* The kinds of the enemy slots 4..11 of the formation must all be special ids. */
static inline s32 formation_is_valid(BattleFormation *formation)
{
    s32 i;

    for (i = 4; i < 12; i++) {
        switch (formation->slots[i].kind) {
        case 0x1D:
        case 0x1E:
        case 0x29:
        case 0x3A:
        case 0x59:
        case 0x6D:
        case 0x79:
        case 0xFF:
            break;
        default:
            return 0;
        }
    }
    return 1;
}

void battle_phase_side_ran(void)
{
    s32 i;
    s32 index;
    BattlePhaseSideRanMember *member;
    BattlePhaseSideRanRecord *record;
    BattlePhaseSideRanStore *store;
    SkiesBattleMember *actor;
    s32 k;

    index = 0;
    for (i = 0; i < 4; i++) {
        battle_result.members_20[i].index_00 = -1;
        if (battle_members[i] != 0 && (battle_members[i]->status & 0x100)) {
            index++;
        }
    }
    battle_result.field_00 = 0;
    battle_result.field_04 = 0;
    battle_result.field_08 = 0;
    battle_result.field_0C = -1;
    battle_result.field_0E = 0;
    battle_result.field_10 = -1;
    battle_result.field_12 = 0;
    battle_result.field_14 = -1;
    battle_result.field_16 = 0;
    battle_result.mode_18 = 0;
    if (formation_is_valid(battle_formation)) {
        battle_result.mode_18 |= 2;
    }
    battle_result.field_1C = growth_tables;
    for (i = 0; i <= 3; i++) {
        if (debug_battle_mode == 0 && (event_flag_bits.flags_C8 & 0x200) == 0) {
            battle_party_slot_load_record(i);
        }
        index = (*(BattlePhaseSideRanBattle *)&game_progress).members_328[i];
        if (index == -1) {
            break;
        }
        member = &battle_result.members_20[i];
        actor = battle_members[i];
        record = &(*(BattlePhaseSideRanBattle *)&game_progress).records_00[index];
        store = &((BattlePhaseSideRanStore *)&party_derived_stats)[index];
        member->index_00 = index;
        member->alive_01 = 0;
        if (actor != 0 && (actor->status & 0x100) == 0) {
            member->alive_01 = 1;
        }
        actor = battle_members[i];
        member->level_02 = actor->weapon_element;
        member->kind_03 = record->kind_0B;
        member->stats_04 = record->stats_24;
        member->resource_08 = store->resource_18;
        member->kind_03 = record->kind_0B;
        for (k = 0; k < 6; k++) {
            member->values_0C[k] = record->values_34[k];
            member->items_14[k] = store->items_60[k];
        }
        member->deltas_2C[0] = 0;
        member->deltas_2C[1] = 0;
        member->deltas_2C[2] = 0;
        member->deltas_2C[3] = 0;
        member->deltas_2C[4] = 0;
        member->deltas_2C[5] = 0;
        member->deltas_2C[8] = 0;
        member->deltas_2C[7] = 0;
        member->deltas_2C[6] = 0;
        for (k = 0; k < 5; k++) {
            member->flags_3E[k] = 0;
        }
    }
    words_copy_block((*(BattlePhaseSideRanBattle *)&game_progress).copy_714, (u8 *)party_spirit->items, 0x140);
    (*(BattlePhaseSideRanBattle *)&game_progress).value_350 = party_spirit->enemies_defeated;
    if (++(*(BattlePhaseSideRanBattle *)&game_progress).counter_346 > 30000) {
        (*(BattlePhaseSideRanBattle *)&game_progress).counter_346 = 30000;
    }
    if ((*(BattlePhaseSideRanBattle *)&game_progress).counter_346 % 3 == 0) {
        (*(BattlePhaseSideRanBattle *)&game_progress).timer_348--;
        if ((*(BattlePhaseSideRanBattle *)&game_progress).timer_348 < 0) {
            (*(BattlePhaseSideRanBattle *)&game_progress).timer_348 = 0;
        }
        party_work_out_vyse_title();
    }
    party_refresh_summary();
    battle_exit_route = 0;
    battle_mode_state = 6;
}

/* --- 0x8006F424: battle phase 8: the party lost --- */

void battle_phase_loss(void)
{
    sound_handle_stop_longest_fade(1);
    battle_win_music = 0xFFFF;
    battle_mode_state = 6;
    switch (party_spirit->event_04) {
    case 2:
        battle_exit_route = 3;
        break;
    case 1:
        battle_exit_route = 1;
        battle_mode_state = 9;
        game_over_prompt_state = 0;
        break;
    case 0:
    default:
        battle_exit_route = 2;
        break;
    }
}

/* --- 0x8006F4B0: battle results: rewards --- */

/* One dropped item stack in the battle result (count, item id). */

/* Battle outcome block pointed to by party_spirit. */

/* Three-byte formation/gear record; entries 4..11 are checked. */

/* Party member record, 0x5C bytes. */

/* Per-member status block, 0x78 bytes. */

static inline s32 battle_phase_victory_results_all_special(BattleFormation *formation)
{
    s32 i;

    for (i = 4; i < 12; i++) {
        switch (formation->slots[i].kind) {
        case 0x1D:
        case 0x1E:
        case 0x29:
        case 0x3A:
        case 0x59:
        case 0x6D:
        case 0x79:
        case 0xFF:
            break;
        default:
            return 0;
        }
    }
    return 1;
}

/*
 * battle_phase_victory_results: battle results: the rewards.
 *
 * Game: the results screens after a won battle: shares the experience among the active
 *   party, adds the gold, consolidates the drops into three items, awards element (magic)
 *   experience and records level-up growth and newly learned flags.
 * In: none; the battle outcome party_spirit (level +0x01, exp +0x30, gold +0x34, drops
 *   +0x0E), the party block game_progress (0x5C-byte character records, members at +0x328),
 *   the battle members battle_members, the result state battle_result (each member's share +0x00,
 *   the magic experience +0x04 and the gold +0x08 the results screen shows).
 * Out: nothing.
 * Side effects: adds gold to game_progress +0x34C (clamped at 99,999,999), writes each
 *   character's experience and element experience (`s32 element_exp_44[6]` at record
 *   +0x44..+0x58: each active member gains the battle's level in the element of every active
 *   member's Moon Stone, twice in their own), grants the items, bumps the battle and
 *   milestone counters (+0x344, +0x348); allocates and frees a snapshot of the members'
 *   stats. On the host, the share, the gold and the level are scaled by the rate settings
 *   (src/features/cheats/rates.c), which return them unchanged at 1x.
 * Confirmed: read from code. The gold word is the one the infinite-gold cheat writes
 *   (docs/cheats.md, format example). Its element-experience array, indexed by element
 *   inside a record indexed by character, was missed by the first save width map and showed
 *   as reversed words against Dolphin's memory. The
 *   rate hooks: a run on the Mac (docs/cheats.md, "Rates").
 */
void battle_phase_victory_results(void)
{
    s32 gold;
    s32 i;
    s16 id;
    s32 share;
    BattlePhaseVictoryResultsEntry *entry;
    BattlePhaseVictoryResultsEntry *old;
    BattlePhaseVictoryResultsEntry *prev;
    BattlePhaseVictoryResultsRecord *record;
    s32 j;
    s32 k;
    s32 count;
    s32 other;
    s8 element;
    s32 level;
    s32 amount;
    s32 slot;
    s32 magic; /* skies: the battle's level, scaled by the magic EXP rate */

    switch (current_battle_phase_step) {
    case 0:
        battle_victory_timer = 0x1C2;
        for (i = 0; i <= 3; i++) {
            if (battle_slot_is_able(i) != 0) {
                battle_slots[i].ready = 0;
            }
        }
        current_battle_phase_step = 1;
        break;
    case 1:
        if (battle_resources_ready() == 0) {
            return;
        }
        if (battle_victory_timer-- < 0) {
            current_battle_phase_step = 2;
        }
        for (i = 0; i <= 3; i++) {
            if (battle_slot_is_able(i) != 0 && battle_slot_readiness_filter(i, 0x16) == 0) {
                return;
            }
        }
        current_battle_phase_step = 2;
        break;
    case 2:
        count = 0;
        for (i = 0; i <= 3; i++) {
            (*(BattlePhaseVictoryResultsResult *)&battle_result).entries_20[i].slot_00 = -1;
            if (battle_slot_is_able(i) != 0) {
                count++;
            }
        }
        share = (party_spirit->experience + count - 1) / count;
        /* skies: rates: each member's share, the magic experience and the gold, scaled by
         * the rate settings (unchanged at 1x, rates.c). */
        share = skies_rates_exp(share);
        (*(BattlePhaseVictoryResultsResult *)&battle_result).share_00 = share;
        magic = skies_rates_magic_exp(party_spirit->group_01);
        (*(BattlePhaseVictoryResultsResult *)&battle_result).level_04 = magic;
        gold = skies_rates_gold(party_spirit->money);
        (*(BattlePhaseVictoryResultsResult *)&battle_result).gold_08 = gold;
        (*(BattlePhaseVictoryResultsParty *)&game_progress).gold_34C += gold;
        if ((*(BattlePhaseVictoryResultsParty *)&game_progress).gold_34C > 99999999) {
            (*(BattlePhaseVictoryResultsParty *)&game_progress).gold_34C = 99999999;
        }
        (*(BattlePhaseVictoryResultsResult *)&battle_result).items_0C[0].id_00 = -1;
        (*(BattlePhaseVictoryResultsResult *)&battle_result).items_0C[0].count_02 = 0;
        (*(BattlePhaseVictoryResultsResult *)&battle_result).items_0C[1].id_00 = -1;
        (*(BattlePhaseVictoryResultsResult *)&battle_result).items_0C[1].count_02 = 0;
        (*(BattlePhaseVictoryResultsResult *)&battle_result).items_0C[2].id_00 = -1;
        (*(BattlePhaseVictoryResultsResult *)&battle_result).items_0C[2].count_02 = 0;
        for (i = 0; i < 8; i++) {
            id = party_spirit->drops[i].id;
            if (id != -1) {
                for (k = 0; k < 3; k++) {
                    if ((*(BattlePhaseVictoryResultsResult *)&battle_result).items_0C[k].id_00 == id) {
                        (*(BattlePhaseVictoryResultsResult *)&battle_result).items_0C[k].count_02 += party_spirit->drops[i].count;
                        k = 10;
                        break;
                    }
                }
                if (k != 10) {
                    for (k = 0; k < 3; k++) {
                        if ((*(BattlePhaseVictoryResultsResult *)&battle_result).items_0C[k].id_00 == -1) {
                            (*(BattlePhaseVictoryResultsResult *)&battle_result).items_0C[k].id_00 = id;
                            (*(BattlePhaseVictoryResultsResult *)&battle_result).items_0C[k].count_02 = party_spirit->drops[i].count;
                            break;
                        }
                    }
                }
            }
        }
        (*(BattlePhaseVictoryResultsResult *)&battle_result).flags_18 = 0;
        if (battle_phase_victory_results_all_special(battle_formation)) {
            (*(BattlePhaseVictoryResultsResult *)&battle_result).flags_18 |= 1;
        }
        (*(BattlePhaseVictoryResultsResult *)&battle_result).field_1C = growth_tables;
        old = arena_allocate_tracked(0x110);
        {
            BattlePhaseVictoryResultsStatus *status;

            for (i = 0; i <= 3; i++) {
                if (debug_battle_mode == 0 && (event_flag_bits.flags_C8 & 0x200) == 0) {
                    battle_party_slot_load_record(i);
                }
                gold = (*(BattlePhaseVictoryResultsParty *)&game_progress).members_328[i];
                if (gold == -1) {
                    break;
                }
                entry = &(*(BattlePhaseVictoryResultsResult *)&battle_result).entries_20[i];
                prev = &old[i];
                entry->slot_00 = gold;
                record = &(*(BattlePhaseVictoryResultsParty *)&game_progress).records_00[gold];
                entry->active_01 = 0;
                status = &((BattlePhaseVictoryResultsStatus *)&party_derived_stats)[gold];
                if (battle_slot_is_able(i) != 0) {
                    entry->active_01 = 1;
                }
                entry->element_02 = battle_members[i]->weapon_element;
                entry->level_03 = record->level_0B;
                entry->exp_04 = record->exp_24;
                entry->value_08 = status->value_18;
                for (k = 0; k < 6; k++) {
                    entry->stats_0C[k] = record->stats_34[k];
                    entry->values_14[k] = status->values_60[k];
                }
                for (k = 0; k < 5; k++) {
                    prev->flags_3E[k] = record->flags_2C[k];
                }
                prev->deltas_2C[0] = record->values_3A[0];
                prev->deltas_2C[1] = record->values_3A[1];
                prev->deltas_2C[2] = record->values_3A[2];
                prev->deltas_2C[3] = record->values_3A[3];
                prev->deltas_2C[4] = record->values_3A[4];
                prev->deltas_2C[5] = record->value_1A;
                prev->deltas_2C[8] = record->value_0E;
                prev->deltas_2C[7] = record->value_1E;
                prev->deltas_2C[6] = record->value_1C;
                if (battle_slot_is_able(i) != 0) {
                    party_member_set_experience(gold, record->exp_24 + share);
                }
                entry->deltas_2C[0] = record->values_3A[0] - prev->deltas_2C[0];
                entry->deltas_2C[1] = record->values_3A[1] - prev->deltas_2C[1];
                entry->deltas_2C[2] = record->values_3A[2] - prev->deltas_2C[2];
                entry->deltas_2C[3] = record->values_3A[3] - prev->deltas_2C[3];
                entry->deltas_2C[4] = record->values_3A[4] - prev->deltas_2C[4];
                entry->deltas_2C[5] = record->value_1A - prev->deltas_2C[5];
                entry->deltas_2C[8] = record->value_0E - prev->deltas_2C[8];
                entry->deltas_2C[7] = record->value_1E - prev->deltas_2C[7];
                entry->deltas_2C[6] = record->value_1C - prev->deltas_2C[6];
            }
        }
        for (i = 0; i <= 3; i++) {
            slot = (*(BattlePhaseVictoryResultsParty *)&game_progress).members_328[i];
            if (slot == -1) {
                break;
            }
            if (battle_slot_is_able(i) != 0) {
                element = battle_members[i]->weapon_element;
                for (j = 0; j <= 3; j++) {
                    if (battle_slot_is_able(j) != 0) {
                        other = (*(BattlePhaseVictoryResultsParty *)&game_progress).members_328[j];
                        if (other == -1) {
                            break;
                        }
                        /* skies: rates: the scaled level, as the results screen shows it. */
                        level = magic;
                        amount = level + (*(BattlePhaseVictoryResultsParty *)&game_progress).records_00[other].element_exp_44[element];
                        if (slot == other) {
                            amount += level;
                        }
                        party_member_set_magic_experience(other, element, amount);
                    }
                }
            }
        }
        for (i = 0; i <= 3; i++) {
            if (battle_slot_is_able(i) != 0) {
                slot = (*(BattlePhaseVictoryResultsParty *)&game_progress).members_328[i];
                if (slot == -1) {
                    break;
                }
                record = &(*(BattlePhaseVictoryResultsParty *)&game_progress).records_00[slot];
                prev = &old[i];
                entry = &(*(BattlePhaseVictoryResultsResult *)&battle_result).entries_20[i];
                for (k = 0; k < 5; k++) {
                    entry->flags_3E[k] = record->flags_2C[k] & ~prev->flags_3E[k];
                }
            }
        }
        arena_free_list0_clone(old);
        party_refresh_summary();
        words_copy_block((*(BattlePhaseVictoryResultsParty *)&game_progress).copy_714, (u8 *)party_spirit->items, 0x140);
        (*(BattlePhaseVictoryResultsParty *)&game_progress).value_350 = party_spirit->enemies_defeated;
        for (i = 0; i < 3; i++) {
            id = (*(BattlePhaseVictoryResultsResult *)&battle_result).items_0C[i].id_00;
            if (id != -1) {
                for (count = 0; count < (*(BattlePhaseVictoryResultsResult *)&battle_result).items_0C[i].count_02; count++) {
                    inventory_add_item(id);
                }
            }
        }
        switch (battle_setup.event) {
        case 0x1F:
        case 0x32:
        case 0x35:
            battle_exit_route = 4;
            break;
        default:
            battle_exit_route = 0;
            break;
        }
        battle_mode_state = 6;
        if (++(*(BattlePhaseVictoryResultsParty *)&game_progress).battles_344 > 30000) {
            (*(BattlePhaseVictoryResultsParty *)&game_progress).battles_344 = 30000;
        }
        if ((*(BattlePhaseVictoryResultsParty *)&game_progress).battles_344 % 10 == 0) {
            if (++(*(BattlePhaseVictoryResultsParty *)&game_progress).milestones_348 > 0xFF) {
                (*(BattlePhaseVictoryResultsParty *)&game_progress).milestones_348 = 0xFF;
            }
            party_work_out_vyse_title();
        }
        break;
    }
}

/* --- 0x8006FD6C: battle phase 6: end-of-round upkeep --- */

/*
 * Departure from the decomp: the
 * battle member keeps its retail 0x114-byte layout, so its config slot at +0x110
 * holds a guest address (guest.h) instead of a pointer (decision 0010), read through
 * HOST() in host byte order (battle_data.h); and the slot tasks of battle_piece_tasks and
 * battle_helper_task are the host SkiesTask (task.h), so their flags and state bytes, which
 * the decomp reaches through `void (*)(void); u8 pad[0x14]` (host +0x1C/+0x1D), are at
 * their retail +0x18/+0x19, and slot 0 stays at host +0x28.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008; Decision 0009 (task header); Decision 0010.
 *
 * Waits for the loaders (battle_resources_ready). State 0: for each live slot clears its work
 * values, applies regeneration (flag 0x40000) and +0x10A, charges the per-turn cost
 * (party: game_progress +0x3E, enemy: config +0x60, doubled) of a charging member,
 * marking slots that cannot pay, ages the random and countdown states, clears the
 * per-round flags and restores the live resistances from their saved copies; then
 * the shared totals. States 50/51 run and wait for each live slot's mode-0 action;
 * state 1 ends the battle when one side is gone (phase 7 or 8) or starts the next
 * round; states 10/11 retire the slots that could not pay; 100/101 time out a loss.
 */

static inline s32 clamp_sum(s32 limit, s32 current, s32 delta)
{
    current += delta;
    return current > limit ? limit : current;
}

void battle_phase_upkeep(void)
{
    s32 index;
    s32 slot;
    SlotRecord** record_cursor;
    RuntimeObject** object_cursor;
    CharacterRecord* config;

    if (battle_slot_wait_bits != 0) {
        return;
    }
    if (battle_resources_ready() != 1) {
        return;
    }

    switch (current_battle_phase_step) {
    case 0: {
        s32 value;

        battle_initiative = 1;
        battle_upkeep_slots = 0;
        for (slot = 0; slot <= 11; slot++) {
            SlotRecord* record = ((SlotRecord* *)&battle_members)[slot];

            if (((s32 (*)(s8))battle_slot_is_able)((s8)slot) != 0) {
                ((RuntimeState *)TASK_SLOT0(battle_piece_tasks[slot]))->value_38 = 0;
                ((RuntimeState *)TASK_SLOT0(battle_piece_tasks[slot]))->value_3C = 0;

                {
                    s32 count;

                    if ((record->flags_1C.raw & 0x40000) != 0 &&
                        (count = record->count_00) >= 1) {
                        count += record->current_14;
                        if (count > record->limit_18) {
                            count = record->limit_18;
                        }
                        record->current_14 = count;
                    }
                }

                {
                    value = record->additive_10A + record->current_14;
                    if (value > record->limit_18) {
                        value = record->limit_18;
                    }
                    record->current_14 = value;
                }

                if ((record->flags_1C.raw & 0x80) != 0 &&
                    (record->flags_1C.raw & 0x6100) == 0) {
                    s16 cost;
                    RuntimeState* state;
                    if (slot <= 3) {
                        cost = ((CharacterRecord *)&game_progress)[slot].stats_3A[2] * 2;
                    } else {
                        cost = *(s16*)((u8*)HOST(record->owner_110) + 0x60) * 2;
                    }
                    state = ((RuntimeState *)TASK_SLOT0(battle_piece_tasks[slot]));
                    state->value_3C = cost;
                    if (record->current_14 - state->value_3C <= 0) {
                        battle_upkeep_slots |= 1 << slot;
                    } else {
                        battle_effect_apply_to_slot((s16)slot, 0, 0);
                    }
                }

                if ((record->flags_1C.raw & 0x800) != 0 &&
                    (game_rand() % 100) < 25) {
                    record->flags_1C.raw &= 0xFFFFF3FF;
                }

                if ((record->flags_1C.raw & 0x4000) != 0) {
                    record->countdown_04--;
                    if (record->countdown_04 <= 0) {
                        record->flags_1C.raw &= 0xFFFFBFFF;
                    }
                }

                record->flags_1C.raw &= 0xFFFFFFFE;
                if ((record->flags_1C.raw & 2) != 0 ||
                    (record->flags_1C.raw & 0x800000) != 0) {
                    record->flags_1C.raw &= 0xFFFFFFFD;
                    record->flags_1C.raw &= 0xFF7FFFFF;
                    if (record->value_08 != 0 || record->value_0A != 0) {
                        record->value_08 -= record->value_0A;
                        record->value_0A = 0;
                        record->state_B4 = 1;
                    }
                }

                record->flags_1C.raw &= 0xFDFFFFFF;
                record->flags_1C.raw &= 0xFFFFFFFB;
                record->flags_1C.raw &= 0xFFFFFFF7;
                record->flags_1C.raw &= 0xFFFFFFEF;
                record->flags_1C.raw &= 0xFFFFFFBF;

                record->values_40.v0 = record->saved_C8.v0;
                record->values_40.v1 = record->saved_C8.v1;
                record->values_40.v2 = record->saved_C8.v2;
                record->values_40.v3 = record->saved_C8.v3;
                record->values_40.v4 = record->saved_C8.v4;
                record->values_40.v5 = record->saved_C8.v5;
                record->values_40.v6 = record->saved_C8.v6;
                record->values_40.v7 = record->saved_C8.v7;
                record->values_40.v8 = record->saved_C8.v8;
                record->values_40.v9 = record->saved_C8.v9;
                record->values_40.v10 = record->saved_C8.v10;
                record->values_40.v11 = record->saved_C8.v11;
                record->values_40.v12 = record->saved_C8.v12;
                record->values_40.v13 = record->saved_C8.v13;
                record->values_40.v14 = record->saved_C8.v14;
                record->values_40.v15 = record->saved_C8.v15;
                battle_slot_update_low_value_flag((s16)slot);
            }

            if (record != 0) {
                record->flags_1C.raw &= 0xFFFFFFF7;
            }
        }

        if (battle_party_any_flagged_for_target() != 0) {
            (*(BattleParty* *)&party_spirit)->current = 0;
            (*(BattleParty* *)&party_spirit)->display = 0;
        } else {
            battle_spirit_recover_end_of_round();
        }
        current_battle_phase_step = 50;
        break;
    }

    case 50:
        for (index = 0; index <= 11; index++) {
            if (((s32 (*)(s8))battle_slot_is_able)((s8)index) != 0) {
                battle_slot_pick_idle_state((s16)index, 0);
            }
        }
        current_battle_phase_step = 51;
        break;

    case 51:
        for (index = 0; index <= 11; index++) {
            if (((s32 (*)(s8))battle_slot_is_able)((s8)index) != 0 &&
                battle_slot_readiness_filter((s16)index, 0) == 0) {
                break;
            }
        }
        if (battle_upkeep_slots != 0) {
            current_battle_phase_step = 10;
        } else {
            current_battle_phase_step = 1;
        }
        break;

    case 1: {
        s32 active_groups;

        if (battle_step_wait_bits != 0) {
            break;
        }
        index = 0;
        active_groups = 0;
        do {
            if (((s32 (*)(s8))battle_slot_is_able)((s8)index) != 0) {
                active_groups = 1;
                break;
            }
            index++;
        } while (index <= 3);
        for (index = 4; index <= 11; index++) {
            if (((s32 (*)(s8))battle_slot_is_able)((s8)index) != 0) {
                active_groups += 2;
                break;
            }
        }

        switch (active_groups) {
        case 0:
        case 2:
            if (battle_helper_task != 0) {
                battle_helper_task->state_19 = 0xFF;
            }
            current_battle_phase = 8;
            current_battle_phase_step = 0;
            return;
        case 1:
            if (battle_helper_task != 0) {
                battle_helper_task->state_19 = 0xFF;
            }
            current_battle_phase = 7;
            current_battle_phase_step = 0;
            return;
        default: {
            battle_round_counter++;
            battle_previous_selected_slot = -1;
            {
                index = 0;
                do {
                    battle_command_records[index].kind = -1;
                    battle_command_records[index].target = (u8)index;
                    battle_command_records[index].value = -1;
                    battle_command_records[index].field_0D = 0;
                    battle_command_records[index].field_0E = 0;
                    battle_slots[index].target = (u8)index;
                    battle_slots[index].kind_08 = -1;
                    index++;
                } while (index < 12);
            }
            skies_enemy_round_begins(); /* skies: the enemy scripts' round_begins (enemy_hook.c) */
            current_battle_phase = 2;
            current_battle_phase_step = 0;

            index = 0;
            do {
                if (((s32 (*)(s8))battle_slot_is_able)((s8)index) != 0 &&
                    ((((SlotRecord* *)&battle_members)[index]->flags_1C.raw & 0x6D00) == 0)) {
                    battle_turn_slot = index;
                    battle_selected_slot = index;
                    current_battle_phase = 1;
                    current_battle_phase_step = 0;
                    break;
                }
                index++;
            } while (index <= 3);
            break;
        }
        }
        break;
    }

    case 10:
        if (battle_slot_wait_bits == 0) {
            for (index = 0; index <= 11; index++) {
                if ((battle_upkeep_slots & (1 << index)) != 0) {
                    battle_effect_apply_to_slot((s16)index, 0, 0);
                    battle_slot_state_change((s16)index, 14);
                }
            }
            current_battle_phase_step = 11;
        }
        break;

    case 11: {
        if (battle_slot_wait_bits != 0) {
            break;
        }
        for (index = 0; index <= 11; index++) {
            u32 bit = 1 << index;
            s32 selected = battle_upkeep_slots;
            selected &= bit;
            selected = (u32)(-selected | selected) >> 31;
            if (selected != 0) {
                if (battle_slot_readiness_filter(index, 14) == 0) {
                    break;
                }
                battle_upkeep_slots &= ~bit;
                if (index >= 4) {
                    RuntimeObject* object;
                    battle_board_restore_footprint(index);
                    object = (RuntimeObject *)battle_piece_tasks[index];
                    object->flags_18 |= 0x40;
                    battle_piece_tasks[index] = 0;
                } else {
                    battle_piece_tasks[index]->callback = battle_slot_task_state13_then_release;
                    battle_piece_tasks[index]->state = 0;
                }
                battle_slot_characters[index] = -2;
                battle_turn_wait_bits &= ~bit;
            }
        }
        current_battle_phase_step = 1;
        break;
    }

    case 100:
        for (index = 4; index <= 11; index++) {
            if (((s32 (*)(s8))battle_slot_is_able)((s8)index) != 0) {
                battle_slot_pick_idle_state((s16)index, 0);
            }
        }
        battle_upkeep_timer = 100;
        current_battle_phase_step = 101;
        break;

    case 101:
        if (battle_upkeep_timer-- <= 0) {
            current_battle_phase = 8;
            current_battle_phase_step = 0;
        }
        break;
    }
}

/* --- 0x8007050C: battle phase 5: after an action, remove the fallen and pick what is next --- */

void battle_phase_after_action(void) {
    s32 i;
    s32 active;
    SkiesBattleMember *record;
    BattlePhaseAfterActionObject *object;
    u8 value;

    switch (current_battle_phase_step) {
    case 0:
        if (battle_slot_wait_bits != 0) return;
        if (battle_step_wait_bits != 0) return;
        if (battle_turn_wait_bits != 0) return;
        if (battle_resources_ready() != 1) return;

        for (i = 0; i <= 0xB; i++) {
            if (battle_slot_is_able((s8)i) != 0) {
                battle_slots[i].target = (u8)i;
                battle_slots[i].value_0D = (u8)i;
                ((void (*)(int))battle_slot_update_low_value_flag)((s8)i);
                ((void (*)(int, s32))battle_slot_pick_idle_state)((s16)i, 0);
                battle_slots[i].kind_08 = -1;
                battle_command_records[i].result_08 = -1;
                record = battle_members[i];
                value = record->mp;
                if ((s8)value > (s8)record->max_mp) {
                    record->mp = record->max_mp;
                }
            }
        }
        battle_resources_finish_cleanup();
        current_battle_phase_step = 1;
        break;
    default:
        break;
    }

    for (active = i = 0; i <= 3; i++) {
        if (battle_slot_is_able((s8)i) != 0) {
            active = 1;
            break;
        }
    }
    for (i = 4; i <= 0xB; i++) {
        if (battle_slot_is_able((s8)i) != 0) {
            active += 2;
            break;
        }
    }

    switch (active) {
    case 2:
        object = ((BattlePhaseAfterActionObject * *)&battle_piece_tasks)[(*(s8 *)&acting_battle_slot)];
        if (object != 0) {
            if ((object->inner_24->flags_04 & 0x10) != 0) {
                current_battle_phase = 9;
                current_battle_phase_step = 0;
                return;
            }
            current_battle_phase = 8;
            current_battle_phase_step = 0;
            return;
        }
        current_battle_phase = 8;
        current_battle_phase_step = 0;
        return;
    case 1:
        current_battle_phase = 7;
        current_battle_phase_step = 0;
        return;
    default:
        break;
    }

    record = battle_members[(*(s8 *)&acting_battle_slot)];
    if (record != 0 && (record->status & 0x100) == 0) {
        object = ((BattlePhaseAfterActionObject * *)&battle_piece_tasks)[(*(s8 *)&acting_battle_slot)];
        if ((object->inner_24->flags_04 & 0x10) != 0) {
            if ((*(s8 *)&acting_battle_slot) <= 3) {
                current_battle_phase = 9;
                current_battle_phase_step = 0;
                return;
            }
            battle_board_restore_footprint((*(s8 *)&acting_battle_slot));
            battle_piece_tasks[(*(s8 *)&acting_battle_slot)]->flags |= 0x40;
            ((BattlePhaseAfterActionObject * *)&battle_piece_tasks)[(*(s8 *)&acting_battle_slot)] = 0;
            for (i = 4; i <= 0xB; i++) {
                if (battle_slot_is_able((s8)i) != 0) {
                    break;
                }
            }
            current_battle_phase = 7;
            current_battle_phase_step = 0;
        }
    }

    battle_turn_index++;
    if (battle_turn_index >= 0xC) {
        current_battle_phase = 6;
        current_battle_phase_step = 0;
        return;
    }
    if ((s8)((u8 *)&battle_turn_order)[battle_turn_index] == -1) {
        current_battle_phase = 6;
        current_battle_phase_step = 0;
        return;
    }
    current_battle_phase = 3;
    current_battle_phase_step = 0;

}

/* --- 0x80070848: battle phase 4: wait for the action to finish --- */

void battle_phase_wait(void)
{
    SkiesTask *object;

    object = ((SkiesTask * *)&battle_piece_tasks)[(s8)acting_battle_slot];
    if (object == 0) {
        current_battle_phase = 5;
        current_battle_phase_step = 0;
        battle_pending_flag_task_start_unless_blocked();
    } else if ((((BattlePhaseWaitState *)TASK_SLOT0(object))->flags_04 & 0x13) != 0) {
        current_battle_phase = 5;
        current_battle_phase_step = 0;
        battle_pending_flag_task_start_unless_blocked();
    }
}

/* --- 0x800708C0: battle phase: collect the slots' commands --- */

/*
 * Departure from the decomp: the grid piece keeps its retail layout (battle_piece.h), so its
 * next-callback word +0x10 is a 32-bit slot holding the guest address of a retail
 * function (GUEST() of the function), and the piece fields after it stay at their
 * retail offsets.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0009 (task header); Decision 0010.
 *
 * Battle phase handler (battle_phase_handlers), the acting slot's turn: in step 0 it picks the
 * slot's fallback target, queues its command task as the piece's next callback
 * (battle_party_command_dispatch for the party, battle_slot_task_choose_action for enemies), clears the slots' command
 * bytes and the pieces' +0x50 bytes and queues battle_piece_task_idle on the others
 * (battle_pieces_idle_all_except); step 1 waits for the command's result flags (+0x04) and either
 * moves on (battle_slots_route_all_except) or ends the turn.
 */

static inline u32 record_flags(const SkiesBattleMember *record)
{
    return record->status;
}

static inline SkiesBattleMember *actor_record(s32 index)
{
    return battle_members[index];
}

void battle_phase_start_acting_slot(void) {
    s32 index;
    s32 mapped;
    s32 fallback;
    s32 i;
    u32 flags;
    SkiesTask *object;
    SkiesBattleMember *record;

    index = (s8)acting_battle_slot;
    switch (current_battle_phase_step) {
    case 0:
        mapped = battle_turn_order[(s8)(*(u8 *)&battle_turn_index)];
        if (mapped == -1) {
            current_battle_phase = 6;
            current_battle_phase_step = 0;
            break;
        }

        acting_battle_slot = mapped;
        if (((s32 (*)(s8))battle_slot_is_able)(mapped) == 0) {
            current_battle_phase = 5;
            current_battle_phase_step = 0;
            break;
        }

        record = actor_record(mapped);
        flags = record_flags(record);
        if ((flags & 0x6500) != 0) {
            current_battle_phase = 5;
            current_battle_phase_step = 0;
            break;
        }

        if (battle_command_records[mapped].kind == 11) {
            current_battle_phase = 5;
            current_battle_phase_step = 0;
            break;
        }

        if ((flags & 0x02000000) != 0) {
            record->status = flags & ~0x02000000;
            current_battle_phase = 5;
            current_battle_phase_step = 0;
            break;
        }

        fallback = battle_command_records[mapped].target;
        if (fallback == -1 || ((s32 (*)(s8))battle_slot_is_able)(fallback) != 0) {
            fallback = mapped;
        }
        battle_slots[mapped].target = fallback;
        if ((battle_turn_wait_bits & (1 << mapped)) != 0) {
            break;
        }

        if (mapped < 4) {
            ((ObjectState *)TASK_SLOT0(((SkiesTask * *)&battle_piece_tasks)[mapped]))->callback_10 = GUEST((void *)battle_party_command_dispatch);
        } else {
            ((ObjectState *)TASK_SLOT0(((SkiesTask * *)&battle_piece_tasks)[mapped]))->callback_10 = GUEST((void *)battle_slot_task_choose_action);
        }

        for (i = 0; i < 12; i++) {
            battle_command_records[i].linked_0A = 0;
            battle_command_records[i].target_0B = -1;
            battle_command_records[i].flag_0C = 0xff;
            battle_command_records[i].reaction_09 = -1;
            battle_slots[i].flag_0A = 0;
            battle_slots[i].byte_0B = -1;
            battle_slots[i].byte_0C = 0xff;
            if (((SkiesTask * *)&battle_piece_tasks)[i] != 0) {
                ((ObjectState *)TASK_SLOT0(((SkiesTask * *)&battle_piece_tasks)[i]))->byte_50 = 0;
            }
        }

        current_battle_phase_step = 1;
        ((ObjectState *)TASK_SLOT0(((SkiesTask * *)&battle_piece_tasks)[mapped]))->flags_04 = 0;
        battle_pieces_idle_all_except(mapped);
        break;

    case 1:
        object = ((SkiesTask * *)&battle_piece_tasks)[index];
        flags = ((ObjectState *)TASK_SLOT0(object))->flags_04 & 0x13;
        switch ((s32)flags) {
        case 1:
            current_battle_phase_step = 2;
            battle_slots_route_all_except(index);
            ((ObjectState *)TASK_SLOT0(((SkiesTask * *)&battle_piece_tasks)[index]))->flags_04 &= ~0x13;
            break;
        case 2:
        case 3:
            current_battle_phase = 5;
            current_battle_phase_step = 0;
            ((ObjectState *)TASK_SLOT0(object))->flags_04 &= ~0x13;
            break;
        }
        break;

    case 2:
        *(s16 *)battle_log_message = 0;
        lbl_80347348 = 0;
        current_battle_phase = 4;
        current_battle_phase_step = 0;
        break;
    }
}

/* --- 0x80070C18: build the round's turn order --- */

/*
 * battle_phase_build_turn_order: battle phase 2, the turn order of a round.
 *
 * Game: each able enemy's script picks its command (battle_ai_assign_enemy_command), then every
 *   combatant with a command gets a key and the sorted slots go to battle_turn_order.
 *   Commands battle_command_goes_first_class marks as going first take a fixed key by the piece's kind;
 *   the rest get Quick (member +0x88) plus a random amount below half the average
 *   Quick. A member who chose Guard (kind 4) is not in the order: its guard bit is
 *   set here. In a first strike or an ambush (battle_initiative 2 or 0) only one side is
 *   in the order, and Vyse's special commands (kind 8) force mode 2 for the round.
 * In: none; the command records battle_command_records, the members battle_members.
 * Out: nothing.
 * Side effects: the enemies' commands, the order battle_turn_order, the round flags of
 *   every member, pre-turn item effects for the party; draws from the battle RNG.
 * Confirmed: read from code (2026-11-15/16); the start modes by the roaming enemies
 *   work (docs/game/random-encounters.md).
 */

void battle_phase_build_turn_order(void) {
    BattleCommandRecord *list_states;
    s32 count;
    s32 index;
    s32 i;
    s32 j;
    s32 lower;
    s32 upper;
    s32 total;
    s32 linked;
    BattlePhaseBuildTurnOrderRecord *actor;
    s32 slot;
    BattleCommandRecord *state;
    Candidate *candidate;
    CharacterRecord *row;
    ItemRecord *item;
    s16 value;

    if (battle_state_word_68_is_zero() == 0) {
        return;
    }

    battle_selected_slot = (s8)((u8 *)&party_derived_stats)[0x2D4];
    if (battle_command_records[0].kind == 8) {
        battle_initiative = 2;
    }

    if (battle_initiative != 2) {
        for (i = 4; i <= 11; i++) {
            if (battle_slot_is_able(i) != 0 && (((BattlePhaseBuildTurnOrderRecord * *)&battle_members)[i]->flags_01C & 0x6500) == 0) {
                battle_command_records[i].kind = battle_ai_assign_enemy_command(i);
            }
        }
    } else {
        i = 4;
        do {
            battle_command_records[i].kind = 3;
            i++;
        } while (i <= 11);
    }

    for (i = 0; i <= 11; i++) {
        if (battle_slot_is_able(i) != 0) {
            ((BattlePhaseBuildTurnOrderRecord * *)&battle_members)[i]->flags_010 &= 0xFFFD1EFC;
            ((BattlePhaseBuildTurnOrderRecord * *)&battle_members)[i]->previous_026 = ((BattlePhaseBuildTurnOrderRecord * *)&battle_members)[i]->current_024;
            ((BattlePhaseBuildTurnOrderRecord * *)&battle_members)[i]->current_024 = 0;
        }
    }

    for (slot = 0; slot < 12; slot++) {
        actor = ((BattlePhaseBuildTurnOrderRecord * *)&battle_members)[slot];
        state = &battle_command_records[slot];
        if (actor == 0) {
            continue;
        }
        if ((actor->flags_01C & 0x800) != 0 && battle_command_records[0].kind != 8) {
            state->kind = 3;
        }
        if (slot <= 3) {
            actor->flags_01C &= 0xFFFCFFB3;
            if (actor->source_flags_020 & 0x8) ((BattlePhaseBuildTurnOrderRecord * *)&battle_members)[slot]->flags_01C |= 0x8;
            if (actor->source_flags_020 & 0x10000) ((BattlePhaseBuildTurnOrderRecord * *)&battle_members)[slot]->flags_01C |= 0x10000;
            if (actor->source_flags_020 & 0x4) ((BattlePhaseBuildTurnOrderRecord * *)&battle_members)[slot]->flags_01C |= 0x4;
            if (actor->source_flags_020 & 0x10) ((BattlePhaseBuildTurnOrderRecord * *)&battle_members)[slot]->flags_01C |= 0x10;
            if (actor->source_flags_020 & 0x40) {
                ((BattlePhaseBuildTurnOrderRecord * *)&battle_members)[slot]->flags_01C |= 0x40;
                for (j = 0; j < 16; j++) {
                    actor->values_040[j] = 0;
                }
            }
            if (actor->source_flags_020 & 0x40000) {
                ((BattlePhaseBuildTurnOrderRecord * *)&battle_members)[slot]->flags_01C |= 0x40000;
                *(s16 *)actor = actor->restore_10A;
            }
            if (actor->source_flags_020 & 0x20000) ((BattlePhaseBuildTurnOrderRecord * *)&battle_members)[slot]->flags_01C |= 0x20000;
        }

        switch (state->kind) {
        case 3:
            state->prior_kind = state->kind;
            state->prior_target = state->target;
            break;
        case 1:
        case 2:
        case 8:
            state->prior_kind = state->kind;
            state->prior_value = state->value;
            state->prior_target = state->target;
            break;
        case 5:
            state->prior_kind = state->kind;
            state->item_value = state->value;
            state->item_target = state->target;
            break;
        case 0:
        case 4:
        case 6:
            state->prior_kind = state->kind;
            break;
        }
    }

    switch (battle_initiative) {
    case 0:
        lower = 4;
        upper = 11;
        break;
    case 2:
        lower = 0;
        upper = 3;
        break;
    default:
        lower = 0;
        upper = 11;
        break;
    }

    for (count = 0; count < 12; count++) {
        turn_order_candidates[count].index_00 = -1;
        turn_order_candidates[count].key_04 = -1;
        battle_turn_order[count] = -1;
    }

    count = 0;
    total = 0;
    for (i = lower; i <= upper; i++) {
        actor = ((BattlePhaseBuildTurnOrderRecord * *)&battle_members)[i];
        state = &battle_command_records[i];
        if (actor == 0 || (actor->flags_01C & 0x6500) != 0) {
            continue;
        }
        if (state->kind == 4) {
            actor->flags_01C |= 1;
        } else if (state->kind != -1) {
            turn_order_candidates[count].index_00 = i;
            count++;
            total += actor->weight_088;
            if (state->value == 0x53) {
                linked = state->target;
                if (battle_command_records[linked].kind == 4) {
                    turn_order_candidates[count].index_00 = linked;
                    count++;
                    total += ((BattlePhaseBuildTurnOrderRecord * *)&battle_members)[linked]->weight_088;
                }
            }
        }
    }

    total /= count;
    list_states = battle_command_records;

    for (i = 0; i < count; i++) {
        candidate = &turn_order_candidates[i];
        index = candidate->index_00;

        if (candidate->key_04 == -1) {
            if (battle_command_goes_first_class(index) != 0) {
                switch (((ObjectPayload *)TASK_SLOT0(((SkiesTask * *)&battle_piece_tasks)[index]))->type_02) {
                case 0: candidate->key_04 = 0x40000; break;
                case 1: candidate->key_04 = 0x30000; break;
                case 2: candidate->key_04 = 0x60000; break;
                case 3: candidate->key_04 = 0x10000; break;
                case 4: candidate->key_04 = 0x50000; break;
                case 5: candidate->key_04 = 0x20000; break;
                default: candidate->key_04 = 0x10000; break;
                }
            } else {
                actor = ((BattlePhaseBuildTurnOrderRecord * *)&battle_members)[index];
                if (total / 2 != 0) {
                    candidate->key_04 = actor->weight_088 + (s32)((u32 (*)(void))game_rand)() % (total / 2);
                } else {
                    candidate->key_04 = actor->weight_088;
                }
            }
        }

        if (list_states[index].value == 0x53) {
            linked = list_states[index].target;
            row = &((CharacterRecord *)&game_progress)[((ObjectPayload *)TASK_SLOT0(((SkiesTask * *)&battle_piece_tasks)[linked]))->type_02];
            if ((row->learned[4] & 0xF0) != 0 || ((s8)row->learned[5] & 0xFF) != 0 ||
                (row->learned[6] & 3) != 0) {
                candidate->key_04 = 0x80000;
                for (j = 0; j < count; j++) {
                    if (turn_order_candidates[j].index_00 == linked) {
                        turn_order_candidates[j].key_04 = 0x70000;
                        switch (battle_command_records[linked].kind) {
                        case 5:
                            value = battle_command_records[linked].value;
                            if (value != -1) {
                                item = &item_records[value - 0xF0];
                                if (item->value_14 != 0) {
                                    battle_id_table_add(value);
                                }
                            }
                            break;
                        case 1:
                            ((BattlePhaseBuildTurnOrderRecord * *)&battle_members)[linked]->counter_0FE++;
                            break;
                        }
                        battle_command_records[linked].kind = 2;
                        battle_command_records[linked].value = 0x77;
                        break;
                    }
                }
            } else {
                list_states[index].value = 0x54;
                if (battle_command_records[linked].kind == 4) {
                    for (j = 0; j < count; j++) {
                        if (turn_order_candidates[j].index_00 == linked) {
                            turn_order_candidates[j].index_00 = -1;
                            turn_order_candidates[j].key_04 = -1;
                            count--;
                            break;
                        }
                    }
                }
            }
        }
    }

    game_qsort(turn_order_candidates, count, sizeof(Candidate), sort_compare_second_word);
    for (i = 0; i < count; i++) {
        battle_turn_order[i] = turn_order_candidates[count - i - 1].index_00;
    }

    (*(u8 *)&battle_turn_index) = 0;
    current_battle_phase = 3;
    current_battle_phase_step = 0;
    for (i = 0; i <= 3; i++) {
        if (((BattlePhaseBuildTurnOrderRecord * *)&battle_members)[i] != 0) {
            switch (battle_command_records[i].kind) {
            case 5:
                value = battle_command_records[i].value;
                if (value != -1) {
                    item = &item_records[value - 0xF0];
                    if (item->value_14 != 0) {
                        battle_id_table_add(value);
                    }
                }
                break;
            case 1:
                ((BattlePhaseBuildTurnOrderRecord * *)&battle_members)[i]->counter_0FE++;
                break;
            }
        }
    }
}

/* --- 0x800715F0: fall through --- */

void battle_phase_command_entry(void) {
    s32 index;
    s8 *byte;
    SkiesBattleMember **record;
    BattleCommandRecord *state;
    BattleSlotMotion *entry;
    u32 flags;

    switch (current_battle_phase_step) {
    case 0:
        index = 0;
        do {
            battle_command_records[index].kind = -1;
            battle_command_records[index].target = (u8)index;
            battle_command_records[index].value = -1;
            battle_slots[index].target = (u8)index;
            battle_command_records[index].field_0D = 0;
            battle_command_records[index].field_0E = 0;
            battle_slots[index].kind_08 = -1;
            index += 1;
        } while (index < 12);

        battle_turn_slot = 0;
        battle_selected_slot = 0;
        battle_command_menu_open();

        byte = &((s8 *)&game_progress)[battle_turn_slot];
        record = &battle_members[battle_turn_slot];
        state = &battle_command_records[battle_turn_slot];
        for (;;) {
            if (byte[0x328] == -1) {
                current_battle_phase = 2;
                current_battle_phase_step = 0;
                battle_menu_tasks_finish();
                break;
            }

            flags = (*record)->status;
            if ((flags & 0x6D00) != 0) {
                if ((flags & 0x800) != 0) {
                    state->kind = 3;
                    state->target = -1;
                }

                byte += 1;
                record += 1;
                battle_turn_slot += 1;
                state += 1;
                battle_selected_slot += 1;
            } else {
                current_battle_phase_step = 2;
                break;
            }
        }
        break;

    case 4:
        index = battle_turn_slot;
        if (index > 0) {
            battle_turn_slot = index - 1;
            battle_selected_slot -= 1;
        }
        record = &battle_members[battle_turn_slot];
        for (;;) {
            index = battle_turn_slot;
            if (index < 0) {
                battle_turn_slot = 0;
                battle_selected_slot = 0;
                break;
            }

            if (((*record)->status & 0x6D00) == 0) {
                break;
            }

            battle_turn_slot = index - 1;
            record -= 1;
            battle_selected_slot -= 1;
        }
        current_battle_phase_step = 1;
        battle_selection_reconcile_and_advance();
        break;

    case 3:
        battle_turn_slot += 1;
        battle_selected_slot += 1;
        current_battle_phase_step = 1;
        /* fall through */

    case 1:
        battle_selection_reconcile_and_advance();
        break;

    case 5:
        current_battle_phase = 2;
        current_battle_phase_step = 0;
        battle_menu_tasks_finish();
        break;
    }
}

/* --- 0x8007181C: reconcile the active selection and publish the next state --- */

/*
 * battle_selection_reconcile_and_advance: reconcile the active selection and publish the next state.
 *
 * Game: advances eligible entries, marks flagged ones state 3 and writes the next state through
 *   battle_selected_slot, battle_turn_slot, current_battle_phase_step and current_battle_phase.
 * In: none.
 * Out: none.
 * Side effects: writes those globals.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void battle_selection_reconcile_and_advance(void) {
    s8 *byte;
    SkiesBattleMember **record;
    BattleCommandRecord *state;
    u32 flags;

    if (battle_command_records[0].kind == 8) {
        battle_turn_slot -= 1;
        current_battle_phase = 2;
        current_battle_phase_step = 0;
        battle_menu_tasks_finish();
        battle_command_records[1].kind = 11;
        battle_command_records[2].kind = 11;
        battle_command_records[3].kind = 11;
        return;
    }

    if (battle_turn_slot < 0) {
        battle_turn_slot = 0;
        battle_selected_slot = 0;
    }

    byte = &((s8 *)&game_progress)[battle_turn_slot];
    record = &battle_members[battle_turn_slot];
    state = &battle_command_records[battle_turn_slot];

    for (;;) {
        if (battle_turn_slot > 3) {
            battle_turn_slot -= 1;
            current_battle_phase = 2;
            current_battle_phase_step = 0;
            battle_menu_tasks_finish();
            return;
        }

        if (byte[0x328] == -1) {
            battle_turn_slot -= 1;
            current_battle_phase = 2;
            current_battle_phase_step = 0;
            battle_menu_tasks_finish();
            return;
        }

        flags = (*record)->status;
        if ((flags & 0x6D00) == 0) {
            current_battle_phase_step = 2;
            command_ring_task->field_19 = 1;
            return;
        }

        if ((flags & 0x800) != 0) {
            state->kind = 3;
            state->target = -1;
        }

        byte += 1;
        record += 1;
        battle_turn_slot += 1;
        state += 1;
        battle_selected_slot += 1;
    }
}

/* --- 0x80071990: battle phase 0: set up the command records and the first mode --- */

void battle_phase_init(void) {
    s32 index;

    if (screen_fading == 1) {
        return;
    }

    fade_clear_now();
    fade_request_step_flag();
    if (battle_initiative == 0) {
        current_battle_phase = 2;
        current_battle_phase_step = 0;
    } else {
        current_battle_phase = 1;
        current_battle_phase_step = 0;
    }
    battle_gauge_create_tasks();
    battle_turn_slot = 0;
    battle_selected_slot = 0;
    battle_previous_selected_slot = -1;
    acting_battle_slot = 0;
    (*(u16 *)&battle_slot_wait_bits) = 0;
    (*(u16 *)&battle_step_wait_bits) = 0;
    (*(u16 *)&battle_turn_wait_bits) = 0;
    battle_round_counter = 1;
    battle_log_message = arena_allocate_tracked(0x1C);

    index = 0;
    do {
        battle_command_records[index].kind = -1;
        battle_command_records[index].target = (u8)index;
        battle_command_records[index].value = -1;
        battle_command_records[index].field_0D = 0;
        battle_command_records[index].field_0E = 0;
        battle_slots[index].target = (u8)index;
        battle_slots[index].kind_08 = -1;
        index++;
    } while (index < 12);
    skies_enemy_round_begins(); /* skies: the enemy scripts' round_begins (enemy_hook.c) */
}

/* --- 0x80071A78: move two vectors toward each other --- */

/*
 * vec3_pair_move_toward_each_other: move two vectors toward each other.
 *
 * Game: adds the scaled difference to each.
 * In: two vectors, factor.
 * Out: none.
 * Side effects: writes both.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void vec3_pair_move_toward_each_other(Vec3f *point_a, Vec3f *point_b, f32 scale) {
    Vec3f first;
    Vec3f second;

    battle_vector_subtract(&point_a->x, &point_b->x, &first.x);
    battle_vector_subtract(&point_b->x, &point_a->x, &second.x);

    first.x = 0.5f * (scale * first.x);
    second.x = 0.5f * (scale * second.x);
    first.y = 0.5f * (scale * first.y);
    second.y = 0.5f * (scale * second.y);
    first.z = 0.5f * (scale * first.z);
    second.z = 0.5f * (scale * second.z);

    point_a->x += first.x;
    point_a->y += first.y;
    point_a->z += first.z;
    point_b->x += second.x;
    point_b->y += second.y;
    point_b->z += second.z;
}

/* --- 0x80071B98: out = b - a for three floats --- */

/* out = b - a for three floats. */
void battle_vector_subtract_second(float *from, float *to, float *difference) {
    difference[0] = to[0] - from[0];
    difference[1] = to[1] - from[1];
    difference[2] = to[2] - from[2];
}

/* --- 0x80071BCC: sets out.x = scale * sin(angle) and out.z = scale * cos(angle) --- */

/* Sets out.x = scale * sin(angle) and out.z = scale * cos(angle); out.y is
   unchanged. */
void battle_vector_from_angle(f32 *out, f32 scale, s32 angle) {
    out[0] = scale * angle_sine_16bit(angle);
    out[2] = scale * angle_cosine_16bit(angle);
}
