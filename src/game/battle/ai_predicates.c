/*
 * ai_predicates: the AI's predicate table and what it queues on the other slots..
 */

#include "guest.h"
#include "battle_piece.h"
#include "battle_object.h"
#include "battle_data.h"
#include "battle_command.h"
#include "battle_slot.h"
#include "task.h"
#include "field_actor.h"
#include "board_candidate.h"

typedef signed char s8;
typedef float f32;
typedef unsigned int u32;
typedef unsigned char u8;
typedef signed short s16;
typedef signed int s32;
typedef unsigned short u16;

typedef struct BattleAiHpAtMostTenthState {
    unsigned char pad[0x14];
    int value0;
    int value1;
} BattleAiHpAtMostTenthState;

typedef struct BattleSlotTaskChooseActionRecord {
    char pad_00[0x1C];
    u32 flags;
    char pad_20[0x8E];
    s16 field_AE;
} BattleSlotTaskChooseActionRecord;

typedef struct BattleSlotTaskChooseActionData {
    s16 index;
    char pad_02[2];
    u32 flags;
    GuestPtr record;
    char pad_0C[8];
    s8 field_14;
} BattleSlotTaskChooseActionData;

typedef struct BattleSlotTaskChooseActionObject BattleSlotTaskChooseActionObject;
typedef struct BattleSlotTaskChooseActionObject {
    void (*callback)(BattleSlotTaskChooseActionObject*);
    char pad_08[0x11];
    u8 state;
    char pad_1A[0xE];
    BattleSlotTaskChooseActionData* data;
} BattleSlotTaskChooseActionObject;

typedef struct BattleSlotTaskState13ThenReleaseData {
    s16 index;
    s16 value_02;
    u32 flags;
    char pad_08[0x44];
    int value_4C;
    u8 state_50;
} BattleSlotTaskState13ThenReleaseData;

typedef struct BattleSlotTaskState13ThenReleaseObject {
    char pad_00[0x19];
    u8 state;
    char pad_1A[0xA];
    BattleSlotTaskState13ThenReleaseData* data;
} BattleSlotTaskState13ThenReleaseObject;

typedef struct BattlePieceTaskWaitAndRebuildData {
    s16 index;
    char pad_02[0x4A];
    int value_4C;
    u8 state_50;
} BattlePieceTaskWaitAndRebuildData;

typedef struct BattlePieceTaskWaitAndRebuildObject {
    char pad_00[0x19];
    u8 state;
    char pad_1A[0xA];
    BattlePieceTaskWaitAndRebuildData* data;
} BattlePieceTaskWaitAndRebuildObject;

typedef struct BattlePieceTaskPickMoveCellTask {
    u8 pad_00[0x19];
    u8 state_19;
    u8 pad_1A[0xA];
    BattlePiece *payload_24;
} BattlePieceTaskPickMoveCellTask;

typedef struct BattlePieceTaskPickMoveCellTable {
    BoardCandidate entries[12];
} BattlePieceTaskPickMoveCellTable;

typedef struct Cell {
    s8 x;
    s8 y;
} Cell;

typedef struct Work {
    s16 index_00;
    char pad_02[0xA];
    s8 x_0C;
    s8 y_0D;
    char pad_0E[6];
    s8 count_14;
    char pad_15;
    s8 mode_16;
    Cell path_17[0x1E];
    u8 grid_53[0x79];
} Work;

typedef struct Object {
    void (*callback)(struct Object *);
    char pad_04[0x11];
    u8 state_19;
} Object;

typedef struct BattlePieceTaskTwoStageData {
    s16 index;
    char pad_02[0x15];
    u8 field_17;
    u8 field_18;
} BattlePieceTaskTwoStageData;

typedef struct BattlePieceTaskTwoStageObject {
    char pad_00[0x19];
    u8 state;
    char pad_1A[0xA];
    BattlePieceTaskTwoStageData* data;
} BattlePieceTaskTwoStageObject;

typedef struct BattleSlotTaskTwoStateStepRecord {
    char pad_00[0xAE];
    s16 flags_AE;
} BattleSlotTaskTwoStateStepRecord;

typedef struct BattleSlotTaskTwoStateStepData {
    s16 index;
    char pad_02[6];
    GuestPtr record;
    char pad_0C[0x40];
    int value_4C;
} BattleSlotTaskTwoStateStepData;

typedef struct BattleSlotTaskTwoStateStepObject {
    char pad_00[0x19];
    u8 state;
    char pad_1A[0xA];
    BattleSlotTaskTwoStateStepData *data;
} BattleSlotTaskTwoStateStepObject;

typedef struct BattlePieceTaskModeGateData {
    s16 index;
    char pad_02[2];
    u32 flags;
    char pad_08[0x44];
    int value_4C;
    s8 state_50;
} BattlePieceTaskModeGateData;

typedef struct BattlePieceTaskModeGateObject {
    char pad_00[0x19];
    u8 state;
    char pad_1A[0xA];
    BattlePieceTaskModeGateData* data;
} BattlePieceTaskModeGateObject;

typedef struct BattleSlotTaskAfterState16Data {
    s16 index;
    char pad_02[0x06];
    GuestPtr owner_08;
    char pad_0C[0x40];
    int value_4C;
    u8 state_50;
} BattleSlotTaskAfterState16Data;

typedef struct BattleSlotTaskAfterState16Object {
    char pad_00[0x19];
    u8 state;
    char pad_1A[0xA];
    BattleSlotTaskAfterState16Data *data;
} BattleSlotTaskAfterState16Object;

typedef struct BattleSlotTaskInteractionWork {
    s16 index_00;
    s16 type_02;
    u32 flags_04;
    char pad_08[0x44];
    s32 saved_mode_4C;
    s8 state_50;
} BattleSlotTaskInteractionWork;

typedef struct BattleSlotTaskInteractionObject {
    void (*callback)(void);
    char pad_04[0x10];
    u8 flags_18;
    u8 state_19;
    char pad_1A[0xA];
    BattleSlotTaskInteractionWork *work_24;
} BattleSlotTaskInteractionObject;

typedef struct BattleSlotTaskWaitThenInteractionData {
    s16 index;
    char pad_02[6];
    GuestPtr record;
    char pad_0C[0x44];
    s8 state_50;
} BattleSlotTaskWaitThenInteractionData;

typedef struct BattleSlotTaskWaitThenInteractionObject {
    char pad_00[0x19];
    u8 state;
    char pad_1A[0xA];
    BattleSlotTaskWaitThenInteractionData* data;
} BattleSlotTaskWaitThenInteractionObject;

typedef struct BattleSlotTaskTwoModeOperationData {
    s16 index;
    char pad_02[0xA];
    s8 field_0C;
    s8 field_0D;
} BattleSlotTaskTwoModeOperationData;

typedef struct BattleSlotTaskTwoModeOperationObject {
    char pad_00[0x19];
    u8 state;
    char pad_1A[0xA];
    BattleSlotTaskTwoModeOperationData* data;
} BattleSlotTaskTwoModeOperationObject;

typedef struct Data {
    s16 index;
    u8 pad2[2];
    u32 flags;
    u8 pad8[0x44];
    u32 saved;
    u8 state;
    s8 timer;
} Data;

typedef struct BattleSlotTaskPairedActionObject {
    u8 pad[0x19];
    u8 state;
    u8 pad1a[0xA];
    Data *data;
} BattleSlotTaskPairedActionObject;

typedef struct BattleSlotCandidateStepWorkEntry {
    s8 index;
    char pad_01[3];
    s32 value;
    char pad_08[4];
} BattleSlotCandidateStepWorkEntry;

typedef struct BattleSlotCandidateStepState {
    s16 index_00;
    s16 mode_02;
    char pad_04[4];
    GuestPtr inner_08;
    char pad_0C[0x44];
    s8 phase_50;
} BattleSlotCandidateStepState;

typedef struct BattleSlotCandidateStepObject {
    void (*callback_00)(void);
    char pad_04[0x11];
    u8 slot_state_19;
    char pad_1A[0x0A];
    BattleSlotCandidateStepState *state_24;
} BattleSlotCandidateStepObject;

typedef struct BattleSlotCandidateStepWorkTable {
    BattleSlotCandidateStepWorkEntry entries[12];
} BattleSlotCandidateStepWorkTable;

typedef struct BattleSlotCallbackRoutingData {
    s16 index;
    char pad_02[6];
    GuestPtr record;
} BattleSlotCallbackRoutingData;

typedef struct BattleSlotCallbackRoutingObject {
    void (*callback)(void);
    char pad_08[0x11];
    u8 state_19;
    char pad_1A[0x0A];
    BattleSlotCallbackRoutingData *data_24;
} BattleSlotCallbackRoutingObject;

typedef struct BattlePiecesIdleAllExceptState {
    char pad_00[0x10];
    GuestPtr callback_10;
} BattlePiecesIdleAllExceptState;

typedef struct BattleAfterimageCommandTaskResource {
    u8 pad_00[0x12];
    s16 value_12;
} BattleAfterimageCommandTaskResource;

typedef struct BattleAfterimageCommandTaskNested {
    u8 pad_00[0x1C];
    s32 value_1C;
    s32 value_20;
    s32 value_24;
    s32 value_28;
    s32 value_2C;
    s32 value_30;
    u8 pad_34[0x28];
    s32 value_5C;
    u8 pad_5C[0x08];
    float value_68;
    u8 pad_6C[0xE8];
    s32 value_154;
    u8 pad_158[0x3C];
    s32 value_194;
    s32 value_198;
    float value_19C;
} BattleAfterimageCommandTaskNested;

typedef struct BattleAfterimageCommandTaskInner {
    u8 pad_00[0x1C];
    float position[3];
    s32 rotation[3];
    u8 pad_34[0x18];
    BattleAfterimageCommandTaskNested *nested_4C;
} BattleAfterimageCommandTaskInner;

typedef struct BattleAfterimageCommandTaskPayload {
    GuestPtr state_00;
    GuestPtr resource_04;
    GuestPtr optional_08;
    u8 pad_0C[0x04];
    GuestPtr value_10;
    u8 pad_14[0x10];
    float vector_24[3];
    s32 value_30;
    s32 value_34;
    s32 value_38;
    float vector_3C[3];
    u8 pad_48[0x04];
    u8 flag_4C;
    u8 pad_4D[0x07];
    u8 value_54[0x40];
    s32 value_94;
    u8 pad_98[0x30];
    s32 value_C8;
    s32 value_CC;
    float value_D0;
    u32 flags_D4;
    u8 pad_D8[0x04];
    u32 flags_DC;
    float value_E0;
    u8 pad_E4[0x18];
    s16 value_FC;
    s16 value_FE;
} BattleAfterimageCommandTaskPayload;

typedef struct BattleAfterimageCommandTaskObject {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 state_19;
    u8 pad_1A[0x0A];
    BattleAfterimageCommandTaskPayload *payload_24;
} BattleAfterimageCommandTaskObject;

typedef struct BattlePieceKnockOffTaskOwner {
    u8 pad_00[0x24];
    BattleObject *inner_24;
} BattlePieceKnockOffTaskOwner;

typedef struct BattlePieceKnockOffTaskResource {
    u8 pad_00[0x10];
    s16 kind_10;
    s16 delay_12;
    Vec3f scale_14;
} BattlePieceKnockOffTaskResource;

typedef struct BattlePieceKnockOffTaskPiece {
    GuestPtr handle_00;
    u8 pad_04[4];
    GuestPtr model_08;
    u8 pad_0C[0x10];
    Vec3f position_1C;
    s32 rotation_28[3];
} BattlePieceKnockOffTaskPiece;

typedef struct BattlePieceKnockOffTaskRender {
    u32 flags_00;
    u32 pad_04;
    u32 flags_08;
    f32 alpha_0C;
} BattlePieceKnockOffTaskRender;

typedef struct BattlePieceKnockOffTaskWork {
    GuestPtr owner_00;
    GuestPtr resource_04;
    BattlePieceKnockOffTaskPiece piece_08;
    u8 pad_3C[0x18];
    u8 motion_54[0x40];
    u8 effect_94[0x30];
    s32 enabled_C4;
    u32 color_C8;
    f32 fade_CC;
    BattlePieceKnockOffTaskRender render_D0;
    u8 pad_E0[0x18];
    Vec3f velocity_F8;
    Vec3f direction_104;
    s16 timer_110;
    s16 bounces_112;
} BattlePieceKnockOffTaskWork;

typedef struct BattlePieceKnockOffTaskTask {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 state_19;
    u8 pad_1A[0x0A];
    BattlePieceKnockOffTaskWork *work_24;
} BattlePieceKnockOffTaskTask;

typedef struct BattleFadeAndHoldTaskWork BattleFadeAndHoldTaskWork;
typedef struct BattleFadeAndHoldTaskTask {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 state_19;
    u8 pad_1A[0x0A];
    BattleFadeAndHoldTaskWork *work_24;
} BattleFadeAndHoldTaskTask;

typedef struct BattleFadeAndHoldTaskWork {
    GuestPtr owner_00;
    GuestPtr resource_04;
    u8 pad_08[0x18];
    s16 frame_20;
    GuestPtr handle_24;
} BattleFadeAndHoldTaskWork;

typedef struct BattleFadeAndHoldTaskIntermediate BattleFadeAndHoldTaskIntermediate;
typedef struct BattleFadeAndHoldTaskState BattleFadeAndHoldTaskState;
typedef struct BattleFadeAndHoldTaskIntermediate {
    u8 pad_000[0x2C];
    s32 field_2C;
    u8 pad_030[0x1C];
    BattleFadeAndHoldTaskState *state_4C;
} BattleFadeAndHoldTaskIntermediate;

typedef struct BattleFadeAndHoldTaskState {
    u8 pad_000[0xEC];
    u32 flags_EC;
    u32 flags_F0;
    u8 pad_0F4[0x70];
    f32 progress_164;
    u8 pad_168[0x94];
    GuestPtr handle_1FC;
} BattleFadeAndHoldTaskState;

typedef struct BattleFadeAndHoldTaskResource {
    u8 pad_00[0x10];
    s16 value_10;
    s16 value_12;
    s16 value_14;
    s16 value_16;
    s16 value_18;
    s16 value_1A;
    s16 value_1C;
    s16 value_1E;
    s16 value_20;
} BattleFadeAndHoldTaskResource;

typedef struct BattleCommandStartAfterimageNested {
    u8 pad_000[0x154];
    s32 value_154;
} BattleCommandStartAfterimageNested;

typedef struct BattleCommandStartAfterimageResource {
    u8 pad_00[0x08];
    s32 value_08;
    u8 pad_0C[0x28];
    float vector_34[3];
    u8 pad_40[0x04];
    u8 flag_44;
    u8 pad_45[0x07];
    BattleCommandStartAfterimageNested* nested_4C;
} BattleCommandStartAfterimageResource;

typedef struct BattleCommandStartAfterimageOwner {
    u8 pad_00[0x0C];
    GuestPtr value_0C;
} BattleCommandStartAfterimageOwner;

typedef struct BattleCommandStartAfterimagePayload {
    GuestPtr descriptor_00;
    GuestPtr owner_value_04;
    s32 nested_value_08;
    u8 pad_0C[0x04];
    s32 resource_value_10;
    u8 pad_14[0x28];
    float vector_3C[3];
    u8 pad_48[0x04];
    u8 flag_4C;
} BattleCommandStartAfterimagePayload;

typedef struct BattleCommandStartAfterimageWrapper {
    u8 pad_00[0x24];
    BattleCommandStartAfterimagePayload* payload_24;
} BattleCommandStartAfterimageWrapper;

typedef struct BattleCommandStartPieceKnockOffOwnerValue {
    u8 pad_00[0x10];
    s16 value_10;
} BattleCommandStartPieceKnockOffOwnerValue;

typedef struct BattleCommandStartFadeAndHoldOwner {
    char pad_00[0x24];
    void *state_24;
} BattleCommandStartFadeAndHoldOwner;

typedef struct BattleCommandStartFadeAndHoldNode {
    char pad_00[0x0C];
    GuestPtr resource_0C;
} BattleCommandStartFadeAndHoldNode;

typedef struct BattleCommandStartFadeAndHoldSpawn {
    char pad_00[0x24];
    void *payload_24;
} BattleCommandStartFadeAndHoldSpawn;

typedef struct BattleCommandStartFadeAndHoldPayload {
    GuestPtr owner_00;
    GuestPtr resource_04;
} BattleCommandStartFadeAndHoldPayload;

typedef struct BattleKeyedNodeSetValueNode {
    void *field_00;
    struct BattleKeyedNodeSetValueNode *next_04;
    void *field_08;
} BattleKeyedNodeSetValueNode;

typedef struct BattleKeyedNodeFindNode {
    void *field_0;
    struct BattleKeyedNodeFindNode *next;
    void *field_8;
    void *field_C;
    s16 key;
} BattleKeyedNodeFindNode;

typedef struct BattleKeyedListTailNode {
    void *field_00;
    struct BattleKeyedListTailNode *next_04;
} BattleKeyedListTailNode;

typedef struct BattleKeyedNodeRemoveNode {
    struct BattleKeyedNodeRemoveNode* previous_00;
    struct BattleKeyedNodeRemoveNode* next_04;
} BattleKeyedNodeRemoveNode;

typedef struct BattleKeyedNodeInsertNode {
    struct BattleKeyedNodeInsertNode* previous_00;
    struct BattleKeyedNodeInsertNode* next_04;
    void* value_08;
    void* value_0C;
    s16 key_10;
} BattleKeyedNodeInsertNode;

typedef struct RouteObject RouteObject;
typedef struct RouteTask {
    u8 pad_00[0x19];
    u8 state_19;
    u8 pad_1A[0xA];
    RouteObject* route_24;
} RouteTask;

typedef struct RouteObject {
    u8 pad_000[0x17C];
    u32 ship_id_17C;
    u8 pad_180[0x48];
    GuestPtr group_1C8;
    u8 pad_1CC[4];
    GuestPtr next_1D0;
} RouteObject;

typedef struct RouteObjectGroup {
    u8 pad_00[0x14];
    GuestPtr list_14;
    u8 pad_18[0x8];
    GuestPtr model_20;
} RouteObjectGroup;

typedef struct RouteModelList {
    s32 count_00;
    GuestPtr entries_04[1];
} RouteModelList;

typedef struct RouteModelHandle {
    u8 pad_00[4];
    u32 model_04;
} RouteModelHandle;

typedef struct RouteModelEntry {
    u8 pad_00[0x8];
    RouteModelHandle model_08;
} RouteModelEntry;

typedef struct RouteChainListWordRouteObjectGroup {
    u8 pad_00[0x1C];
    unsigned int list_1C /* guest address: RouteChainListWordRouteModelList * */;
} RouteChainListWordRouteObjectGroup;

typedef struct RouteChainListWordRouteModelList {
    s32 count_00;
    u32 entries_04[1];
} RouteChainListWordRouteModelList;

typedef struct ManshipRecordStoreOrReleaseTable {
    u16 ids_00[0x40];
    u8 records_80[0x40][0x2E];
} ManshipRecordStoreOrReleaseTable;

typedef struct ManshipRecordStoreOrReleaseScene {
    u8 pad_00[0x18];
    s32 state_18;
} ManshipRecordStoreOrReleaseScene;

typedef struct {
    s32 x;
    s32 y;
    s32 z;
} WorldPositionInCellVec3i;

_Static_assert(__builtin_offsetof(BattleSlotTaskChooseActionData, record) == 0x08, "the piece's member is retail +0x08 (battle_piece.h)");
_Static_assert(__builtin_offsetof(BattleSlotTaskChooseActionData, field_14) == 0x14, "piece +0x14 keeps its retail offset");
_Static_assert(__builtin_offsetof(BattleSlotTaskChooseActionObject, state) == 0x19, "task state is at retail +0x19 (task.h)");
_Static_assert(__builtin_offsetof(BattleSlotTaskChooseActionObject, data) == 0x28, "task slot 0 is at host +0x28 (task.h)");
_Static_assert(__builtin_offsetof(BattleSlotTaskTwoStateStepData, record) == 0x08, "the piece's member is retail +0x08 (battle_piece.h)");
_Static_assert(__builtin_offsetof(BattleSlotTaskTwoStateStepData, value_4C) == 0x4C, "piece +0x4C keeps its retail offset");
_Static_assert(__builtin_offsetof(BattleSlotTaskTwoStateStepObject, state) == 0x19, "the task state stays at retail +0x19 (task.h)");
_Static_assert(__builtin_offsetof(BattleSlotTaskTwoStateStepObject, data) == 0x28, "task slot 0 is at host +0x28 (task.h)");
_Static_assert(__builtin_offsetof(BattleSlotTaskAfterState16Data, owner_08) == 0x08, "the piece's member is retail +0x08 (battle_piece.h)");
_Static_assert(__builtin_offsetof(BattleSlotTaskAfterState16Data, value_4C) == 0x4C, "piece +0x4C keeps its retail offset");
_Static_assert(__builtin_offsetof(BattleSlotTaskAfterState16Data, state_50) == 0x50, "piece +0x50 keeps its retail offset");
_Static_assert(__builtin_offsetof(BattleSlotTaskAfterState16Object, state) == 0x19, "the task state stays at retail +0x19 (task.h)");
_Static_assert(__builtin_offsetof(BattleSlotTaskAfterState16Object, data) == 0x28, "task slot 0 is at host +0x28 (task.h)");
_Static_assert(__builtin_offsetof(BattleSlotTaskWaitThenInteractionData, record) == 0x08, "the piece's member is retail +0x08 (battle_piece.h)");
_Static_assert(__builtin_offsetof(BattleSlotTaskWaitThenInteractionData, state_50) == 0x50, "piece +0x50 keeps its retail offset");
_Static_assert(__builtin_offsetof(BattleSlotTaskWaitThenInteractionObject, state) == 0x19, "the task state stays at retail +0x19 (task.h)");
_Static_assert(__builtin_offsetof(BattleSlotTaskWaitThenInteractionObject, data) == 0x28, "task slot 0 is at host +0x28 (task.h)");
_Static_assert(__builtin_offsetof(BattleSlotCandidateStepState, mode_02) == __builtin_offsetof(BattlePiece, kind_02) &&
                   __builtin_offsetof(BattleSlotCandidateStepState, inner_08) == __builtin_offsetof(BattlePiece, member_08) &&
                   __builtin_offsetof(BattleSlotCandidateStepState, phase_50) == __builtin_offsetof(BattlePiece, state_50),
               "the grid piece keeps its retail layout (battle_piece.h)");
_Static_assert(__builtin_offsetof(BattleSlotCandidateStepObject, slot_state_19) == 0x19, "the task state stays at retail +0x19 (task.h)");
_Static_assert(__builtin_offsetof(BattleSlotCandidateStepObject, state_24) == 0x28, "task slot 0 is at host +0x28 (task.h)");
_Static_assert(__builtin_offsetof(BattleSlotCallbackRoutingData, record) == 0x08, "the piece's member is retail +0x08 (battle_piece.h)");
_Static_assert(__builtin_offsetof(BattleSlotCallbackRoutingObject, state_19) == 0x19, "the task state stays at retail +0x19 (task.h)");
_Static_assert(__builtin_offsetof(BattleSlotCallbackRoutingObject, data_24) == 0x28, "task slot 0 is at host +0x28 (task.h)");
_Static_assert(__builtin_offsetof(BattlePiecesIdleAllExceptState, callback_10) == 0x10, "next callback at retail +0x10 (battle_piece.h)");
_Static_assert(sizeof(BattleAfterimageCommandTaskPayload) == 0x100, "battle_command_start_afterimage allocates the payload at 0x100 retail bytes");
_Static_assert(__builtin_offsetof(BattleAfterimageCommandTaskInner, nested_4C) == 0x50, "the state is the battle object's host pointer at +0x50");
_Static_assert(__builtin_offsetof(BattleAfterimageCommandTaskNested, value_154) == 0x154, "the battle state keeps retail offsets");
_Static_assert(sizeof(BattlePieceKnockOffTaskWork) == 0x114, "battle_command_start_piece_knock_off allocates the payload at 0x114 retail bytes");
_Static_assert(sizeof(struct BattleFadeAndHoldTaskWork) == 0x28, "battle_command_start_fade_and_hold allocates the payload at 0x28 retail bytes");
_Static_assert(__builtin_offsetof(struct BattleFadeAndHoldTaskState, handle_1FC) == 0x1FC, "the battle state keeps retail layout");
_Static_assert(__builtin_offsetof(struct BattleFadeAndHoldTaskIntermediate, state_4C) == 0x50, "the state is the battle object's host pointer at +0x50");
_Static_assert(sizeof(BattleCommandStartAfterimageOwner) == 0x10, "the match entry's params word is at retail +0x0C");
_Static_assert(__builtin_offsetof(BattleCommandStartAfterimagePayload, flag_4C) == 0x4C, "the payload keeps retail layout");
_Static_assert(__builtin_offsetof(BattleCommandStartAfterimageResource, nested_4C) == 0x50, "the state is the battle object's host pointer at +0x50");
_Static_assert(sizeof(BattleCommandStartFadeAndHoldNode) == 0x10, "the match entry's params word is at retail +0x0C");
_Static_assert(__builtin_offsetof(BattleCommandStartFadeAndHoldOwner, state_24) == 0x28, "task slot 0 is at host +0x28");
_Static_assert(__builtin_offsetof(RouteTask, state_19) == 0x19, "the task state stays at retail +0x19 (task.h)");
_Static_assert(__builtin_offsetof(RouteTask, route_24) == 0x28, "task slot 0 is at host +0x28 (task.h)");
_Static_assert(__builtin_offsetof(RouteObject, ship_id_17C) == 0x17C, "actor +0x17C keeps its retail offset");
_Static_assert(__builtin_offsetof(RouteObject, group_1C8) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(__builtin_offsetof(RouteObject, next_1D0) == 0x1D0, "actor next slot is retail +0x1D0");
_Static_assert(sizeof(RouteObject) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(RouteObjectGroup, model_20) == 0x20, "record texture list is retail +0x20");
_Static_assert(sizeof(RouteModelHandle) == 8, "a texture list is two retail words");

extern const char manship_store_message[];
extern const char manship_release_message[];
extern const char manship_load_message[];
extern s32 manship_record_offsets[];
extern BattlePieceTaskPickMoveCellTable battle_ai_candidates;
extern s16 *battle_keyed_list_values[];
extern BattleKeyedNodeSetValueNode *battle_keyed_lists[];
extern u8 manship_record_state[];
extern FieldActor *manship_record_ships[];
extern BattleCommandRecord battle_command_records[];
extern SkiesTask *battle_piece_tasks[];
extern BattleSlotMotion battle_slots[];
extern s16 battle_slot_characters[];
extern SkiesBattleMember *battle_members[];
extern ManshipRecordStoreOrReleaseScene main_mode_states;
extern s32 battle_slot_interaction_mode;
extern s32 lbl_80346C24;
extern int manship_record_new;
extern s32 manship_record_count;
extern s8 acting_battle_slot;
extern int current_battle_phase;
extern s32 battle_initiative;
extern BattleSlotTaskInteractionObject *battle_helper_task;
extern s16 battle_turn_wait_bits;
extern FieldActor *player_actor;
extern ManshipRecordStoreOrReleaseTable *manship_records;
extern u32 battle_next_id;

extern void battle_slot_update_low_value_flag(s16 index);
extern void battle_character_last_node_position(void *object, void *out);
extern void *battle_character_resolve_partner(void *object);
extern SkiesTask *battle_character_find_by_id_or_first(int index);
extern s32 battle_action_reverses_value(int action);
extern void battle_object_bind_texture_list(void *object);
extern void battle_model_reference_draw(BattlePieceKnockOffTaskPiece *piece);
extern void battle_model_dispatch_op2_scalar_alt(void *object_tree, void *motion_link, float value, u8 mode);
extern BattleCommandStartAfterimageWrapper* battle_task_node_create_counted(void (*callback)(void));
extern s32 battle_command_params_apply_to_actor(void* owner_value, BattleCommandStartAfterimageNested* nested);
extern void battle_object_submit_glow(void *state);
extern void battle_point_transform_optional(Vec3f *origin, Vec3f *position, void *motion);
extern void arena_allocate_filled(BattleCommandStartAfterimagePayload** payload, s32 size, s32 mode);
extern void *ninja_tree_nth_node_preorder(void *model, u16 kind);
extern int battle_resources_ready(void);
extern void battle_mld_file_id_release(s32 count);
extern void battle_mld_add_reference(s32 count);
extern void battle_vector_copy(void *src, void *dst);
extern f32 battle_distance_3d(f32 *from, f32 *to);
extern void ninja_tree_show_or_hide_forward(void *object, s32 enabled);
extern void battle_motion_matrix_remove_by_node(void *transform, void *object_tree, s32 node_index_wide);
extern void battle_motion_matrix_push(void *payload, void *object_tree, s32 node_index_wide, s32 state_wide);
extern unsigned char battle_move_targeting_code(s32 index);
extern int battle_slot_is_able(int index);
extern int battle_piece_touches_forward(int index, int target);
extern int battle_slot_release_untouched(s32 index);
extern int battle_slot_readiness_filter(s16 index, int mode);
extern s32 battle_piece_task_interrupt(BattlePieceTaskPickMoveCellTask *task);
extern void battle_piece_task_idle(void);
extern void battle_board_restore_footprint(s32 index);
extern void battle_piece_step_away_from_target(BattlePieceTaskTwoStageData* data, int mode);
extern s32 battle_target_is_selectable(s32 value);
extern void battle_slot_state_reset_to_4(s16 index);
extern void battle_slot_state_set_and_restart(int index, int mode);
extern void battle_slot_state_change(s16 index, int value);
extern void battle_slot_pick_idle_state(int index, int mode);
extern void battle_piece_trace_path(BattlePiece *payload, int index);
extern s32 battle_piece_try_move_footprint(Work *work, int x, int y, int slot);
extern s32 battle_current_slot_command_resource_byte_discard(void);
extern int battle_piece_moves_twice(int index);
extern int battle_board_pick_neighbour_by_direction(s8 *position, int value, u8 *grid, u8 *direction);
extern s32 battle_board_formation_fits(int x, int y, u8 *grid, s32 index);
extern int battle_piece_touches(int index, int value);
extern s32 battle_piece_validate_candidate(s32 index, s32 value);
extern void battle_board_collect_candidates(s32 index, BoardCandidate *entries, s32 flags);
extern int battle_board_pick_first_candidate(int index, int value);
extern void battle_action_object_advance(BattleSlotTaskChooseActionObject* object);
extern void battle_slot_task_paired_interaction(BattleSlotTaskChooseActionObject* object);
extern void battle_piece_task_move(BattleSlotTaskChooseActionObject* object);
extern void battle_command_guard_twin(BattleSlotTaskChooseActionObject* object);
extern void battle_slot_task_flee(BattleSlotTaskChooseActionObject* object);
extern int battle_enemy_slot_choose_target(int index);
extern void battle_enemy_slot_target_for_command(s16 index);
extern s32 table_find_fixed_width(void *table, void *key, s32 count, s32 size);
extern void fog_turn_off(void);
extern void route_task_release(RouteTask* task);
extern SkiesTask* field_record_spawned_object(u32 id);
extern void draw_context_pop(void *destination);
extern void draw_context_push(void *source);
extern void draw_context_init_default(void *);
extern void debug_print_compiled_out(char *format, ...);
extern void arena_free_list0_clone(void *object);
extern void *arena_allocate_tracked(s32 size);
extern s32 flags_count_set_of_22(void);
extern void texture_cache_release_list(void* model, s32 value);
extern void texture_cache_register_list(void* model);
extern void fn_8025CB24(char *dst, const char *fmt, ...);
extern int game_rand(void);
extern void light_bank1_to_view_space(void);
extern void light_bank2_to_view_space(void);
extern void render_matrix_rotate_zyx(s32 matrix, s32 x, s32 y, s32 z);
extern void render_matrix_rotate_y(void *object, s32 arg);
extern void render_matrix_scale(s32 matrix, float x, float y, float z);
extern void render_matrix_translate(s32 matrix, float x, float y, float z);
extern void render_matrix_set_identity(void *object);
extern void vector_normalise(Vec3f *vector);
extern void render_matrix_pop(void);
extern void render_matrix_push(void);

int battle_ai_any_party_45_away(int index);
int battle_ai_any_party_30_away(int index);
int battle_ai_all_party_beyond_45(int index);
int battle_ai_all_party_beyond_30(int index);
int battle_ai_pending_bit1(int index);
int battle_ai_pending_bit0(int index);
int battle_ai_hp_at_most_tenth(int unused, BattleAiHpAtMostTenthState *state);
int battle_ai_hp_at_most_quarter(int unused, BattleAiHpAtMostTenthState* state);
int battle_ai_hp_at_most_half(int unused, BattleAiHpAtMostTenthState* state);
int battle_ai_hp_is_full(int unused, BattleAiHpAtMostTenthState *state);
void battle_slot_task_choose_action(BattleSlotTaskChooseActionObject* object);
void battle_slot_task_state13_then_release(BattleSlotTaskState13ThenReleaseObject* object);
void battle_piece_task_wait_and_rebuild(BattlePieceTaskWaitAndRebuildObject* object);
void battle_piece_task_idle_then_release(BattlePieceTaskWaitAndRebuildObject* object);
void battle_piece_task_pick_move_cell(BattlePieceTaskPickMoveCellTask *task);
s32 battle_piece_place_queued(int index_wide, Work *work, Object *object);
void battle_piece_task_reapply_then_release(BattlePieceTaskWaitAndRebuildObject* object);
void battle_piece_task_two_stage(BattlePieceTaskTwoStageObject* object);
void battle_slot_task_two_state_step(BattleSlotTaskTwoStateStepObject *object);
void battle_piece_task_mode_gate(BattlePieceTaskModeGateObject* object);
void battle_slot_task_after_state16(BattleSlotTaskAfterState16Object* object);
void battle_slot_task_interaction(BattleSlotTaskInteractionObject *object);
void battle_slot_task_wait_then_interaction(BattleSlotTaskWaitThenInteractionObject* object);
void battle_slot_task_two_mode_operation(BattleSlotTaskTwoModeOperationObject* object);
void battle_piece_task_reset_then_reapply(u8 *object);
void battle_slot_task_paired_action(BattleSlotTaskPairedActionObject *object);
void battle_slot_candidate_step(BattleSlotCandidateStepObject *object);
s32 battle_target_validity_for_actor(int target_wide);
void battle_slot_callback_routing(BattleSlotCallbackRoutingObject *object);
void battle_pieces_idle_all_except(int excluded);
void battle_slots_route_all_except(int excluded);
void battle_afterimage_command_task(BattleAfterimageCommandTaskObject *object);
void battle_piece_knock_off_task(BattlePieceKnockOffTaskTask *task);
void battle_fade_and_hold_task(BattleFadeAndHoldTaskTask *task);
s32 battle_command_start_afterimage(BattleCommandStartAfterimageOwner* owner, SkiesTask* descriptor);
s32 battle_command_start_piece_knock_off(BattleCommandStartAfterimageOwner* owner, SkiesTask* descriptor);
int battle_command_start_fade_and_hold(BattleCommandStartFadeAndHoldNode *node, BattleCommandStartFadeAndHoldOwner *owner);
void battle_keyed_node_set_value(int index_wide, s32 key, void *value);
BattleKeyedNodeFindNode *battle_keyed_node_find(BattleKeyedNodeFindNode *node, s32 key_arg);
BattleKeyedListTailNode *battle_keyed_list_tail(BattleKeyedListTailNode *node);
s32 battle_keyed_node_remove(int index_wide, s32 key);
s32 battle_keyed_node_insert(int index_wide, s32 key);
void debug_error_screen_stub(void);
void battle_ship_link_route_object(RouteTask* task);
u32 route_chain_list_word(FieldActor* route, s32 index);
u32 battle_issue_next_id(void);
void battle_reset_id_counter(void);
void manship_record_store_or_release(int id_wide, u8 *source);
int manship_record_was_new(void);
u8 *manship_record_load(FieldActor *ship);
void world_position_in_cell(const Vec3f *input, Vec3f *output);

/* --- 0x8008B600: AI test 9: some party member is at least 45 away --- */

/* Predicate-table entry (ai_tests[9]): returns 1 when any active
   slot 0..3 object is at least 45 units from slot index's object. */
/*
 * battle_ai_any_party_45_away: AI test 9: some party member is at least 45 away.
 *
 * Game: compares the slot's piece position with each active piece of slots 0 to 3.
 * In: the slot index (the member record is the second argument, unused or read as noted).
 * Out: 1 or 0.
 * Side effects: none.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
int battle_ai_any_party_45_away(int index) {
    Vec3f base_position;
    Vec3f test_position;
    int i;
    f32 threshold;
    BattleObject *position_owner;

    /* Object +0x24 -> record whose Vec3 position is at +0x1C. */
    position_owner = ((BattleObject *)TASK_SLOT0(battle_character_find_by_id_or_first((s8)index)));
    /* lbl_80348AE0 = 45.0f */
    threshold = 45.0f;
    base_position.x = position_owner->ref.position.x;
    base_position.y = position_owner->ref.position.y;
    base_position.z = position_owner->ref.position.z;

    for (i = 0; i <= 3; i++) {
        /* Slot record present and without flags 0x2100. */
        if (battle_slot_is_able((s8)i) != 0) {
            position_owner = ((BattleObject *)TASK_SLOT0(battle_character_find_by_id_or_first((s8)i)));
            test_position.x = position_owner->ref.position.x;
            test_position.y = position_owner->ref.position.y;
            test_position.z = position_owner->ref.position.z;
            if (battle_distance_3d(&base_position.x, &test_position.x) >= threshold) {
                return 1;
            }
        }
    }

    return 0;
}

/* --- 0x8008B6C4: AI test 8: some party member is at least 30 away --- */

/* Predicate-table entry (ai_tests[8]): returns 1 when any active
   slot 0..3 object is at least 30 units from slot index's object. */
/*
 * battle_ai_any_party_30_away: AI test 8: some party member is at least 30 away.
 *
 * Game: as battle_ai_any_party_45_away with 30.
 * In: the slot index (the member record is the second argument, unused or read as noted).
 * Out: 1 or 0.
 * Side effects: none.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
int battle_ai_any_party_30_away(int index) {
    Vec3f base_position;
    Vec3f test_position;
    int i;
    f32 threshold;
    BattleObject *position_owner;

    /* Object +0x24 -> record whose Vec3 position is at +0x1C. */
    position_owner = ((BattleObject *)TASK_SLOT0(battle_character_find_by_id_or_first((s8)index)));
    /* lbl_80348AE4 = 30.0f */
    threshold = 30.0f;
    base_position.x = position_owner->ref.position.x;
    base_position.y = position_owner->ref.position.y;
    base_position.z = position_owner->ref.position.z;

    for (i = 0; i <= 3; i++) {
        /* Slot record present and without flags 0x2100. */
        if (battle_slot_is_able((s8)i) != 0) {
            position_owner = ((BattleObject *)TASK_SLOT0(battle_character_find_by_id_or_first((s8)i)));
            test_position.x = position_owner->ref.position.x;
            test_position.y = position_owner->ref.position.y;
            test_position.z = position_owner->ref.position.z;
            if (battle_distance_3d(&base_position.x, &test_position.x) >= threshold) {
                return 1;
            }
        }
    }

    return 0;
}

/* --- 0x8008B788: AI test 7: every party member is more than 45 away --- */

/* Predicate-table entry (ai_tests[7]): returns 1 when every active
   slot 0..3 object is farther than 45 units from slot index's object. */
/*
 * battle_ai_all_party_beyond_45: AI test 7: every party member is more than 45 away.
 *
 * Game: fails as soon as an active piece of slots 0 to 3 is within 45.
 * In: the slot index (the member record is the second argument, unused or read as noted).
 * Out: 1 or 0.
 * Side effects: none.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
int battle_ai_all_party_beyond_45(int index) {
    Vec3f base_position;
    Vec3f test_position;
    int i;
    f32 threshold;
    BattleObject *position_owner;

    /* Object +0x24 -> record whose Vec3 position is at +0x1C. */
    position_owner = ((BattleObject *)TASK_SLOT0(battle_character_find_by_id_or_first((s8)index)));
    /* lbl_80348AE0 = 45.0f */
    threshold = 45.0f;
    base_position.x = position_owner->ref.position.x;
    base_position.y = position_owner->ref.position.y;
    base_position.z = position_owner->ref.position.z;

    for (i = 0; i <= 3; i++) {
        /* Slot record present and without flags 0x2100. */
        if (battle_slot_is_able((s8)i) != 0) {
            position_owner = ((BattleObject *)TASK_SLOT0(battle_character_find_by_id_or_first((s8)i)));
            test_position.x = position_owner->ref.position.x;
            test_position.y = position_owner->ref.position.y;
            test_position.z = position_owner->ref.position.z;
            if (battle_distance_3d(&base_position.x, &test_position.x) <= threshold) {
                return 0;
            }
        }
    }

    return 1;
}

/* --- 0x8008B84C: AI test 6: every party member is more than 30 away --- */

/* Predicate-table entry (ai_tests[6]): returns 1 when every active
   slot 0..3 object is farther than 30 units from slot index's object. */
/*
 * battle_ai_all_party_beyond_30: AI test 6: every party member is more than 30 away.
 *
 * Game: as battle_ai_all_party_beyond_45 with 30.
 * In: the slot index (the member record is the second argument, unused or read as noted).
 * Out: 1 or 0.
 * Side effects: none.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
int battle_ai_all_party_beyond_30(int index) {
    Vec3f base_position;
    Vec3f test_position;
    int i;
    f32 threshold;
    BattleObject *position_owner;

    /* Object +0x24 -> record whose Vec3 position is at +0x1C. */
    position_owner = ((BattleObject *)TASK_SLOT0(battle_character_find_by_id_or_first((s8)index)));
    /* lbl_80348AE4 = 30.0f */
    threshold = 30.0f;
    base_position.x = position_owner->ref.position.x;
    base_position.y = position_owner->ref.position.y;
    base_position.z = position_owner->ref.position.z;

    for (i = 0; i <= 3; i++) {
        /* Slot record present and without flags 0x2100. */
        if (battle_slot_is_able((s8)i) != 0) {
            position_owner = ((BattleObject *)TASK_SLOT0(battle_character_find_by_id_or_first((s8)i)));
            test_position.x = position_owner->ref.position.x;
            test_position.y = position_owner->ref.position.y;
            test_position.z = position_owner->ref.position.z;
            if (battle_distance_3d(&base_position.x, &test_position.x) <= threshold) {
                return 0;
            }
        }
    }

    return 1;
}

/* --- 0x8008B910: AI condition: the actor lost HP to a spell this round (+0x10 bit 0x2) --- */

/*
 * battle_ai_pending_bit1: AI condition: the actor's pending bit 1.
 *
 * Game: Lost HP to a spell this round, the party's or an enemy's (bit 0x2: set beside 0x1 when the
 *   acting slot's command is Magic; seen in a run): the script's `self.hit_by_magic_this_round()`.
 *   Set by battle_action_object_advance (an enemy's spell or move), battle_command_magic_and_smove
 *   (the party's Magic) and battle_effect_damage_member (a hit); battle_round_begin clears bits
 *   0x2E103 each round and keeps the others for the battle.
 * In: the member index.
 * Out: 1 or 0.
 * Side effects: none.
 * Confirmed: the setters read from the code; on the Mac (2026-11-18, watches on the member words in
 *   two battles) bits 0x1, 0x2, 0x10, 0x40, 0x4000 and 0x8000 were seen set as described and the
 *   round reset seen clearing 0x1, 0x4000 and 0x8000 and keeping 0x40; the other bits are read from
 *   the code only
 */
int battle_ai_pending_bit1(int index) {
    return (battle_members[index]->round_flags >> 1) & 1;
}

/* --- 0x8008B92C: AI condition: the actor lost HP this round (+0x10 bit 0x1) --- */

/*
 * battle_ai_pending_bit0: AI condition: the actor's pending bit 0.
 *
 * Game: Lost HP this round (bit 0x1 of its +0x10 word: set where the battle takes HP,
 *   battle_effect_take_hp; seen in a run): the script's `self.hurt_this_round()`. Set by
 *   battle_action_object_advance (an enemy's spell or move), battle_command_magic_and_smove (the
 *   party's Magic) and battle_effect_damage_member (a hit); battle_round_begin clears bits 0x2E103
 *   each round and keeps the others for the battle.
 * In: the member index.
 * Out: 1 or 0.
 * Side effects: none.
 * Confirmed: the setters read from the code; on the Mac (2026-11-18, watches on the member words in
 *   two battles) bits 0x1, 0x2, 0x10, 0x40, 0x4000 and 0x8000 were seen set as described and the
 *   round reset seen clearing 0x1, 0x4000 and 0x8000 and keeping 0x40; the other bits are read from
 *   the code only
 */
int battle_ai_pending_bit0(int index) {
    return battle_members[index]->round_flags & 1;
}

/* --- 0x8008B948: AI test: HP at most a tenth of the maximum --- */

/*
 * battle_ai_hp_at_most_tenth: AI test: HP at most a tenth of the maximum.
 *
 * Game: member HP (+0x14) against maximum (+0x18) / 10.
 * In: the slot index (the member record is the second argument, unused or read as noted).
 * Out: 1 or 0.
 * Side effects: none.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
int battle_ai_hp_at_most_tenth(int unused, BattleAiHpAtMostTenthState *state) {
    int value1 = state->value1;
    int value0 = state->value0;

    return value1 / 10 >= value0;
}

/* --- 0x8008B97C: AI test: HP at most a quarter of the maximum --- */

/*
 * battle_ai_hp_at_most_quarter: AI test: HP at most a quarter of the maximum.
 *
 * Game: member HP (+0x14) against maximum (+0x18) / 4.
 * In: the slot index (the member record is the second argument, unused or read as noted).
 * Out: 1 or 0.
 * Side effects: none.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
int battle_ai_hp_at_most_quarter(int unused, BattleAiHpAtMostTenthState* state) {
    int value1 = state->value1;
    int value0 = state->value0;
    int quarter = value1 / 4;

    return !(quarter < value0);
}

/* --- 0x8008B9A0: AI test: HP at most half of the maximum --- */

/*
 * battle_ai_hp_at_most_half: AI test: HP at most half of the maximum.
 *
 * Game: member HP (+0x14) against maximum (+0x18) / 2.
 * In: the slot index (the member record is the second argument, unused or read as noted).
 * Out: 1 or 0.
 * Side effects: none.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
int battle_ai_hp_at_most_half(int unused, BattleAiHpAtMostTenthState* state) {
    int value1 = state->value1;
    int value0 = state->value0;
    int half = value1 / 2;

    return !(half < value0);
}

/* --- 0x8008B9C8: AI test 0: HP equals the maximum --- */

/* Predicate-table entry (ai_tests[0]) called with the slot's
   battle_members record: true when +0x18 equals +0x14 (siblings compare +0x14
   with +0x18 / 2, / 4, / 10; a current/maximum pair). */
/*
 * battle_ai_hp_is_full: AI test 0: HP equals the maximum.
 *
 * Game: member HP (+0x14) equal to +0x18.
 * In: the slot index (the member record is the second argument, unused or read as noted).
 * Out: 1 or 0.
 * Side effects: none.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
int battle_ai_hp_is_full(int unused, BattleAiHpAtMostTenthState *state) {
    int value1 = state->value1;
    int value0 = state->value0;

    return value1 == value0;
}

/* --- 0x8008B9E0: battle slot task, choose the action --- */

/*
 * Departure from the decomp: the
 * task header is the host SkiesTask (task.h), so the state byte the decomp reaches
 * through `callback; char pad[0x15]` (host +0x1D) is at its retail +0x19 here, and
 * the data slot stays at slot 0 (host +0x28).
 * The grid piece at slot 0 keeps its retail layout (battle_piece.h): its member
 * (+0x08) is a guest address, read through HOST(), and the fields after it stay at
 * their retail offsets.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header); Decision 0010.
 *
 * Waits for the slot to become ready, then installs the action handler that
 * battle_command_records[index] selects (command 3/1/12, 4, 6) on battle_piece_tasks[index].
 */

/* Task callback for slots 4..11 (battle_phase_start_acting_slot): waits for the slot to become
   ready, then picks the action handler from battle_command_records[index] (command
   word, s8 target, s16 sub-value) and installs it on battle_piece_tasks[index]. */
void battle_slot_task_choose_action(BattleSlotTaskChooseActionObject* object) {
    s16 index;
    BattleSlotTaskChooseActionData* data;
    BattleSlotTaskChooseActionRecord* record;
    int state;

    data = object->data;
    record = (BattleSlotTaskChooseActionRecord *)HOST(data->record);
    index = data->index;

    switch (object->state) {
    case 0:
        /* Record flags 0x6500: do not act; report through data flag 2. */
        if (record->flags & 0x6500) {
            data->flags |= 2;
            break;
        }

        if (battle_slot_readiness_filter(index, 0x16) != 0) {
            ((void (*)(s16, int))battle_slot_pick_idle_state)(index, 0);
            object->state = 10;
        }
        break;

    case 10:
        if (battle_slot_readiness_filter(index, 0) != 0) {
            object->state = 20;
        }
        break;

    case 20:
        /* Record flag 0x800 forces command 3 with a freshly selected target. */
        if (record->flags & 0x800) {
            battle_command_records[index].kind = 3;
            battle_command_records[index].value = 0;
            if (battle_enemy_slot_choose_target(index) == 0) {
                battle_command_records[index].value = 1;
            }
            state = 3;
        } else {
            state = battle_command_records[index].kind;
        }

        /* Sub-values 0x3B/0x36 (and command 12 with 0x118/0x11B below) fall
           back when companion slots 4..6 are inactive. */
        if ((battle_command_records[index].value == 0x3B ||
             battle_command_records[index].value == 0x36) &&
            (((int (*)(s8))battle_slot_is_able)(4) == 0 || ((int (*)(s8))battle_slot_is_able)(5) == 0)) {
            battle_command_records[index].kind = 3;
            battle_command_records[index].value = 0;
            if (battle_enemy_slot_choose_target(index) == 0) {
                battle_command_records[index].value = 1;
            }
            state = 3;
        }

        if (battle_command_records[index].kind == 12 &&
            battle_command_records[index].value == 0x118 &&
            (((int (*)(s8))battle_slot_is_able)(4) == 0 || ((int (*)(s8))battle_slot_is_able)(5) == 0 ||
             ((int (*)(s8))battle_slot_is_able)(6) == 0)) {
            battle_command_records[index].kind = 3;
            battle_command_records[index].value = 0;
            if (battle_enemy_slot_choose_target(index) == 0) {
                battle_command_records[index].value = 1;
            }
            state = 3;
        }

        if (battle_command_records[index].kind == 12 &&
            battle_command_records[index].value == 0x11B &&
            (((int (*)(s8))battle_slot_is_able)(4) == 0 || ((int (*)(s8))battle_slot_is_able)(5) == 0)) {
            battle_command_records[index].kind = 1;
            battle_command_records[index].value = 5;
            state = 1;
        }

        switch (state) {
        case 3:
            if ((record->field_AE & 0x20) == 0 ||
                (record->field_AE & 0x80) == 0) {
                if (record->field_AE & 0x80) {
                    if (game_rand() % 10 > 3 &&
                        (record->field_AE & 0x40)) {
                        battle_command_records[index].value = 0;
                        if (battle_enemy_slot_choose_target(index) == 0) {
                            battle_command_records[index].value = 1;
                        } else if (battle_piece_moves_twice(index) == 0 &&
                                   ((BattleSlotTaskChooseActionData *)TASK_SLOT0(battle_piece_tasks[index]))->field_14 <= 4) {
                            goto select_callback;
                        }
                    }
                } else {
                    battle_command_records[index].value = 0;
                    if (battle_enemy_slot_choose_target(index) == 0) {
                        battle_command_records[index].value = 1;
                    } else {
                        goto select_callback;
                    }
                }
            }

            /* Refresh the target, then test contact with it (battle_piece_touches). */
            battle_enemy_slot_target_for_command(index);
            if (battle_piece_touches(index, battle_command_records[index].target) != 0) {
                if (record->field_AE & 0x40) {
                    battle_command_records[index].value = 0;
                    if (battle_enemy_slot_choose_target(index) == 0) {
                        battle_command_records[index].value = 1;
                    }
                }
            } else {
                battle_command_records[index].value = 1;
            }

        /* Sub-value 0 installs and runs battle_piece_task_move now; otherwise battle_slot_task_paired_interaction. */
        select_callback:
            if (battle_command_records[index].value == 0) {
                battle_piece_tasks[index]->callback = battle_piece_task_move;
                battle_piece_tasks[index]->state = 0;
                battle_piece_task_move(object);
            } else {
                battle_piece_tasks[index]->callback = battle_slot_task_paired_interaction;
                battle_piece_tasks[index]->state = 0;
            }
            break;

        case 4:
            battle_piece_tasks[index]->callback = battle_command_guard_twin;
            battle_piece_tasks[index]->state = 0;
            break;

        case 6:
            battle_piece_tasks[index]->callback = battle_slot_task_flee;
            battle_piece_tasks[index]->state = 0;
            break;

        case 1:
        case 12:
            battle_enemy_slot_target_for_command(index);
            battle_piece_tasks[index]->callback = battle_action_object_advance;
            battle_piece_tasks[index]->state = 0;
            break;
        }

        data->flags |= 1;
        break;
    }
}

/* --- 0x8008BE94: slot task: enter slot state 0x13, then release --- */

/* Slot task: enters slot state 0x13 and marks the slot in battle_turn_wait_bits,
   waits for global readiness, then releases the slot via battle_piece_task_interrupt. */
/*
 * battle_slot_task_state13_then_release: slot task: enter slot state 0x13, then release.
 *
 * Game: unless the member is flagged 0x2100 enters slot state 0x13 and sets the slot's bit in
 *   battle_turn_wait_bits; then, when the battle phase is not 4 and the queued work is done, releases.
 * In: the slot's task (state byte +0x19; data at +0x24 with the slot index at +0).
 * Out: none.
 * Side effects: writes the task, its data and the slot records (battle_slots).
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
void battle_slot_task_state13_then_release(BattleSlotTaskState13ThenReleaseObject* object) {
    BattleSlotTaskState13ThenReleaseData* data;
    s16 index;

    data = object->data;
    index = data->index;

    switch (object->state) {
    case 0:
        data->state_50 = 3;
        battle_slots[index].kind_08 = 1;

        /* Same activity test as battle_slot_is_able. */
        if ((battle_members[index]->status & 0x2100) == 0) {
            battle_slot_state_change(index, 0x13);
            battle_turn_wait_bits |= 1 << index;
            battle_slots[index].ready = 1;
            object->state = 1;
        }
        break;

    case 1:
        if (current_battle_phase != 4 && battle_resources_ready() == 1) {
            battle_slot_characters[index] = data->value_02;
            /* Clears flag 0x20. */
            data->flags = __rlwinm(data->flags, 0, 27, 25);
            battle_slot_pick_idle_state(index, 0);
            object->state = 10;
        }
        break;

    case 10:
        if (battle_slot_readiness_filter(index, 0) != 0) {
            battle_piece_task_interrupt(object);
        }
        break;
    }
}

/* --- 0x8008BFDC: battle piece task: wait, reselect the idle state and rebuild the work list --- */

/* Slot task: reapplies the saved slot state (battle_slot_pick_idle_state), waits, then
   stores the first entry of the rebuilt work list in the slot's +0x0D and
   releases the slot. State 20 is entered externally. */
void battle_piece_task_wait_and_rebuild(BattlePieceTaskWaitAndRebuildObject* object) {
    BattlePieceTaskWaitAndRebuildData* data;
    s16 index;

    data = object->data;
    index = data->index;

    switch (object->state) {
    case 0:
        if (battle_slot_readiness_filter(index, 0) != 0) {
            data->value_4C = battle_slots[index].state;
            battle_slot_pick_idle_state(index, data->value_4C);
            data->state_50 = 0;
            object->state = 1;
        }
        break;

    case 1:
        if (battle_slot_readiness_filter(index, 0) != 0) {
            data->state_50 = 1;
            object->state = 2;
        }
        break;

    case 2:
        /* Work-list mode 2 for slots 0..3, 1 otherwise. */
        battle_slots[index].value_0D = battle_board_pick_first_candidate(index, (index < 4) + 1);
        battle_piece_task_interrupt(object);
        break;

    case 20:
        if (battle_slot_readiness_filter(index, 0x12) != 0) {
            battle_slot_pick_idle_state(index, data->value_4C);
            object->state = 1;
        }
        break;
    }
}

/* --- 0x8008C124: slot task: take idle state 2, wait, release --- */

/* Slot task: selects idle mode 2, waits for it, then releases the slot.
   State 20 (entered externally) reapplies the saved state. */
/*
 * battle_piece_task_idle_then_release: slot task: take idle state 2, wait, release.
 *
 * Game: used when a queued placement cannot be done directly: selects state 2, waits for it, then
 *   retries the release each frame; state 20 waits for mode 0x12 and reapplies the saved state.
 * In: the slot's task (state byte +0x19; data at +0x24 with the slot index at +0).
 * Out: none.
 * Side effects: writes the task, its data and the slot records (battle_slots).
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
void battle_piece_task_idle_then_release(BattlePieceTaskWaitAndRebuildObject* object) {
    BattlePieceTaskWaitAndRebuildData* data;
    s16 index;

    data = object->data;
    index = data->index;

    switch (object->state) {
    case 0:
        battle_slot_pick_idle_state(index, 2);
        data->value_4C = battle_slots[index].state;
        data->state_50 = 0;
        object->state = 1;
        break;

    case 1:
        if (battle_slot_readiness_filter(index, 2) != 0) {
            data->state_50 = 1;
            object->state = 2;
        }
        break;

    case 2:
        battle_piece_task_interrupt(object);
        break;

    case 20:
        if (battle_slot_readiness_filter(index, 0x12) != 0) {
            battle_slot_pick_idle_state(index, data->value_4C);
            object->state = 1;
        }
        break;
    }
}

/* --- 0x8008C21C: slot task: choose a board cell to move to --- */

static inline BoardCandidate *battle_piece_task_pick_move_cell_prepare_candidates(int index_wide)
{ s16 index = (s16)index_wide; /* skies: narrowed on entry, as on PowerPC */
    BoardCandidate *entries;
    s32 count;

    entries = battle_ai_candidates.entries;
    for (count = 0; count < 12; count++) {
        entries[count].distance = 127;
        entries[count].index_00 = -1;
    }
    battle_board_collect_candidates(index, entries, index < 4 ? 2 : 1);
    return entries;
}

/*
 * battle_piece_task_pick_move_cell: slot task: choose a board cell to move to.
 *
 * Game: fills 12 candidate cells, takes the first that is not the acting slot's, is free and can
 *   be reached, stores it as the slot's target and places the piece; falls back to waiting when
 *   none fits.
 * In: the slot's task (state byte +0x19; data at +0x24 with the slot index at +0).
 * Out: none.
 * Side effects: writes the task, its data and the slot records (battle_slots).
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
void battle_piece_task_pick_move_cell(BattlePieceTaskPickMoveCellTask *task)
{
    s16 index;
    BattlePiece *payload;
    s32 id;
    BoardCandidate *entries;
    s32 i;
    s32 value;

    payload = task->payload_24;
    index = payload->index_00;
    switch (task->state_19) {
    case 0:
        entries = battle_piece_task_pick_move_cell_prepare_candidates(index);
        i = 0;
        value = entries[0].index_00;
        do {
            if (acting_battle_slot != value && battle_target_is_selectable(value) == 0 && battle_piece_validate_candidate(index, value) != 0) {
                task->state_19 = 1;
                battle_slots[index].value_0D = value;
                return;
            }
            i++;
            value = entries[i].index_00;
        } while (value != -1);
        i = 0;
        id = entries[0].index_00;
        do {
            if (battle_piece_validate_candidate(index, id) != 0) {
                task->state_19 = 1;
                battle_slots[index].value_0D = id;
                return;
            }
            i++;
            id = entries[i].index_00;
        } while (id != -1);
        battle_piece_tasks[index]->callback = battle_piece_task_wait_and_rebuild;
        battle_piece_tasks[index]->state = 0;
        break;
    case 1:
        if (battle_piece_place_queued(index, payload, task) == 0) {
            battle_slot_pick_idle_state(index, 0);
            task->state_19 = 10;
        }
        break;
    case 2:
        if (((s32 (*)(s32, s32))battle_slot_readiness_filter)(index, 4) != 0) {
            battle_piece_trace_path(payload, index);
            task->state_19 = 1;
            if (battle_piece_task_interrupt(task) == 0) {
                if (battle_piece_place_queued(index, payload, task) == 0) {
                    battle_slot_pick_idle_state(index, 0);
                    task->state_19 = 10;
                }
            } else {
                battle_slot_pick_idle_state(index, 2);
            }
        }
        break;
    case 10:
        if (((s32 (*)(s32, s32))battle_slot_readiness_filter)(index, 0) != 0) {
            battle_piece_task_interrupt(task);
        }
        break;
    }
}

/* --- 0x8008C4C0: places a queued piece by mode --- */

/* Places a queued piece by mode: modes 1/2 hand the slot to a follow-up
 * handler (or run it immediately when the runtime value differs from the
 * active one and the validity check fails); modes 3/4 walk the preferred
 * direction path back from the origin cell, then commit the first cell. */
s32 battle_piece_place_queued(int index_wide, Work *work, Object *object)
{ s16 index = (s16)index_wide; /* skies: narrowed on entry, as on PowerPC */
    s8 position[2];
    u8 direction[2];
    u8 *grid;
    s8 count;
    int value;
    s8 n;
    int i;

    value = battle_slots[index].value_0D;
    battle_piece_validate_candidate(index, value);

    switch (work->mode_16) {
    case 1:
    case 2:
        value = battle_slots[index].value_0D;
        if ((s8)(*(u8 *)&acting_battle_slot) != value && battle_target_is_selectable(value) == 0) {
            battle_piece_tasks[index]->callback = battle_slot_task_paired_action;
            battle_piece_tasks[index]->state = 0;
            battle_slot_task_paired_action(object);
        } else {
            battle_piece_tasks[index]->callback = battle_piece_task_idle_then_release;
            battle_piece_tasks[index]->state = 0;
        }
        break;

    case 3:
    case 4:
        count = work->count_14;
        grid = work->grid_53;
        if (count == 0) {
            battle_piece_task_interrupt(object);
            return 0;
        }
        position[0] = work->x_0C;
        position[1] = work->y_0D;
        direction[0] = 0;
        direction[1] = 0;
        for (n = count, i = 0; n > 0; n--, i++) {
            if (battle_board_pick_neighbour_by_direction(position, n, grid, direction) == 0) {
                battle_piece_task_interrupt(object);
                return 0;
            }
            work->path_17[i].x = position[0];
            work->path_17[i].y = position[1];
        }
        if (battle_board_formation_fits(work->path_17[0].x, work->path_17[0].y, grid, index) == 0) {
            battle_piece_task_interrupt(object);
            return 0;
        }
        battle_piece_try_move_footprint(work, work->path_17[0].x, work->path_17[0].y, index);
        battle_slot_state_reset_to_4(index);
        object->state_19 = 2;
        break;

    default:
        battle_piece_task_interrupt(object);
        return 0;
    }
    return 1;
}

/* --- 0x8008C6BC: slot task: reapply the slot's state, wait, release --- */

/*
 * battle_piece_task_reapply_then_release: slot task: reapply the slot's state, wait, release.
 *
 * Game: saves the slot state word, selects it again, waits for it to settle and releases.
 * In: the slot's task (state byte +0x19; data at +0x24 with the slot index at +0).
 * Out: none.
 * Side effects: writes the task, its data and the slot records (battle_slots).
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
void battle_piece_task_reapply_then_release(BattlePieceTaskWaitAndRebuildObject* object) {
    BattlePieceTaskWaitAndRebuildData* data;
    s16 index;

    data = object->data;
    index = data->index;

    switch (object->state) {
    case 0:
        data->value_4C = battle_slots[index].state;
        battle_slot_pick_idle_state(index, data->value_4C);
        data->state_50 = 0;
        object->state = 1;

    case 1:
        if (battle_slot_readiness_filter(index, 0) != 0) {
            data->state_50 = 1;
            object->state = 2;
        }
        break;

    case 2:
        battle_piece_task_interrupt(object);
        break;

    case 20:
        if (battle_slot_readiness_filter(index, 0x12) != 0) {
            battle_slot_pick_idle_state(index, data->value_4C);
            object->state = 1;
        }
        break;
    }
}

/* --- 0x8008C7B0: battle piece task: two-stage callback state machine --- */

void battle_piece_task_two_stage(BattlePieceTaskTwoStageObject* object) {
    BattlePieceTaskTwoStageData* data;
    s16 index;

    data = object->data;
    index = data->index;

    switch (object->state) {
    case 0:
        if (battle_slot_readiness_filter(index, 0x16) == 0) {
            break;
        }

        data = object->data;
        if (index < 4) {
            battle_piece_step_away_from_target(data, 2);
        } else {
            battle_piece_step_away_from_target(data, 1);
        }

        if ((s8)data->field_17 != 0) {
            battle_piece_try_move_footprint(data, data->field_17, data->field_18, index);
            battle_slot_state_set_and_restart(index, 0xF);
            object->state = 1;
        } else {
            battle_slot_pick_idle_state(index, 0);
            battle_piece_tasks[index]->callback = (void (*)(void))battle_piece_task_wait_and_rebuild;
            battle_piece_tasks[index]->state = 0;
        }
        break;

    case 1:
        if (battle_slot_readiness_filter(index, 0xF) == 0) {
            break;
        }

        battle_piece_trace_path(data, index);
        object->state = 0;
        if (battle_piece_task_interrupt(object) != 0) {
            battle_slot_pick_idle_state(index, 0);
            break;
        }

        data = object->data;
        if (index < 4) {
            battle_piece_step_away_from_target(data, 2);
        } else {
            battle_piece_step_away_from_target(data, 1);
        }

        if ((s8)data->field_17 != 0) {
            battle_piece_try_move_footprint(data, data->field_17, data->field_18, index);
            battle_slot_state_set_and_restart(index, 0xF);
            object->state = 1;
        } else {
            battle_slot_pick_idle_state(index, 0);
            battle_piece_tasks[index]->callback = (void (*)(void))battle_piece_task_wait_and_rebuild;
            battle_piece_tasks[index]->state = 0;
        }
        break;
    }
}

/* --- 0x8008C98C: two-state battle-slot task step --- */

/*
 * Departure from the decomp: the task
 * header is the host SkiesTask (task.h), whose callback at +0x00 is an 8-byte host
 * pointer, so the decomp's view `callback; u8 pad_04[0x15]; state_19` of the
 * battle-slot tasks in battle_piece_tasks put the state byte at host +0x1D. The pad is 0x11
 * bytes, which keeps the state at its retail +0x19 (and slot 0 at host +0x28).
 * The grid piece at slot 0 keeps its retail layout (battle_piece.h): its member
 * (+0x08) is a guest address, read through HOST(), and the fields after it stay at
 * their retail offsets.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009 (task header); Decision 0010.
 *
 * Waits for the slot's resource operation and, when the record's flag 0x400 is set,
 * selects a target (battle_board_pick_first_candidate); then waits for the idle operation and installs
 * battle_piece_task_reapply_then_release.
 */

void battle_slot_task_two_state_step(BattleSlotTaskTwoStateStepObject *object)
{
    s16 index;
    BattleSlotTaskTwoStateStepData *data;
    BattleSlotTaskTwoStateStepRecord *record;

    data = object->data;
    record = (BattleSlotTaskTwoStateStepRecord *)HOST(data->record);
    index = data->index;

    switch (object->state) {
    case 0:
        if (battle_slot_readiness_filter(index, 0x16) == 0) {
            break;
        }

        if ((record->flags_AE & 0x400) == 0) {
            ((void (*)(s16, int))battle_slot_pick_idle_state)(index, 0);
            object->state = 1;
        } else {
            signed char value;

            data->value_4C = 2;
            value = ((int (*)(int, int))battle_board_pick_first_candidate)(index, index < 4 ? 2 : 1);
            battle_slots[index].value_0D = value;
            object->state = 1;
        }
        break;

    case 1:
        if (battle_slot_readiness_filter(index, 0) != 0) {
            battle_piece_tasks[index]->callback = battle_piece_task_reapply_then_release;
            battle_piece_tasks[index]->state = 0;
        }
        break;
    }
}

/* --- 0x8008CAB4: slot task: wait for the mode and pending work, then finish --- */

/*
 * battle_piece_task_mode_gate: slot task: wait for the mode and pending work, then finish.
 *
 * Game: marks the slot active for child states 4 and 5, waits for the global mode and the queue,
 *   submits the saved value, and in state 10 finishes once mode 0 is ready.
 * In: the slot's task (state byte +0x19; data at +0x24 with the slot index at +0).
 * Out: none.
 * Side effects: writes the task, its data and the slot records (battle_slots).
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
void battle_piece_task_mode_gate(BattlePieceTaskModeGateObject* object) {
    BattlePieceTaskModeGateData* data;
    s16 index;

    data = object->data;
    index = data->index;

    switch (object->state) {
    case 0:
        if (data->state_50 == 4) {
            object->state = 1;
        }
        if (data->state_50 == 5) {
            object->state = 1;
        }
        battle_slots[index].ready = 1;
        break;

    case 1:
        if (current_battle_phase != 4 && battle_resources_ready() == 1) {
            data->flags = __rlwinm(data->flags, 0, 27, 25);
            battle_slot_pick_idle_state(index, data->value_4C);
            object->state = 10;
        }
        break;

    case 10:
        if (battle_slot_readiness_filter(index, 0) != 0) {
            battle_piece_task_interrupt(object);
        }
        break;
    }
}

/* --- 0x8008CBB8: slot task: after slot state 0x16, return to idle or re-place --- */

/*
 * Departure from the decomp: the task header is
 * the host SkiesTask (task.h), whose callback at +0x00 is an 8-byte host pointer, so
 * the decomp's view `callback; u8 pad_04[0x15]; state` of the battle-slot tasks in
 * battle_piece_tasks put the state byte at host +0x1D. The pad is 0x11 bytes, which keeps
 * the state at its retail +0x19 (and slot 0 at host +0x28).
 * The grid piece at slot 0 keeps its retail layout (battle_piece.h): its member
 * (+0x08) is a guest address, read through HOST(), and the fields after it stay at
 * their retail offsets.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009 (task header); Decision 0010.
 *
 * Waits for the slot's resource operation, then either plays the idle operation or,
 * with the owner's flag 0x400, selects a target (battle_board_pick_first_candidate); when done installs
 * battle_piece_task_mode_gate and runs battle_slot_update_low_value_flag.
 */

/*
 * battle_slot_task_after_state16: slot task: after slot state 0x16, return to idle or re-place.
 *
 * Game: waits for state 0x16; without member flag 0x400 returns to state 0 and installs
 *   battle_piece_task_mode_gate, otherwise selects state 2 and picks a new target cell.
 * In: the slot's task (state byte +0x19; data at +0x24 with the slot index at +0).
 * Out: none.
 * Side effects: writes the task, its data and the slot records (battle_slots).
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
void battle_slot_task_after_state16(BattleSlotTaskAfterState16Object* object) {
    s16 index;
    BattleSlotTaskAfterState16Data* data;
    BattleSlotTaskTwoStateStepRecord* owner;

    data = object->data;
    owner = (BattleSlotTaskTwoStateStepRecord *)HOST(data->owner_08);
    index = data->index;

    switch (object->state) {
    case 0:
        data->state_50 = 0;
        object->state = 1;
        /* fall through */
    case 1:
        if (((int (*)(int, int))battle_slot_readiness_filter)(index, 0x16) != 0) {
            if ((owner->flags_AE & 0x400) == 0) {
                ((void (*)(s16, int))battle_slot_pick_idle_state)(index, 0);
                object->state = 2;
            } else {
                ((void (*)(s16, int))battle_slot_pick_idle_state)(index, 2);
                object->state = 10;
                battle_slots[index].value_0D = battle_board_pick_first_candidate(index, (index < 4) + 1);
            }
        }
        break;

    case 2:
        if (((int (*)(int, int))battle_slot_readiness_filter)(index, 0) != 0) {
            data->value_4C = 0;
            battle_piece_tasks[index]->callback = battle_piece_task_mode_gate;
            battle_piece_tasks[index]->state = 0;
            data->state_50 = 3;
            battle_slot_update_low_value_flag(index);
        }
        break;

    case 10:
        if (((int (*)(int, int))battle_slot_readiness_filter)(index, 2) != 0) {
            data->value_4C = 2;
            battle_slots[index].value_0D = battle_board_pick_first_candidate(index, (index < 4) + 1);
            data->state_50 = 3;
            battle_piece_tasks[index]->callback = battle_piece_task_mode_gate;
            battle_piece_tasks[index]->state = 0;
            battle_slot_update_low_value_flag(index);
        }
        break;
    }
}

/* --- 0x8008CDA8: slot task: run an interaction to its end --- */

static inline void copy_status(int index_wide)
{ s16 index = (s16)index_wide; /* skies: narrowed on entry, as on PowerPC */
    battle_command_records[index].linked_0A = 0;
    battle_command_records[index].target_0B = index;
    battle_slots[index].flag_0A = battle_command_records[index].linked_0A;
    battle_slots[index].byte_0B = battle_command_records[index].target_0B;
    battle_slots[index].byte_0C = battle_command_records[index].flag_0C;
}

/*
 * battle_slot_task_interaction: slot task: run an interaction to its end.
 *
 * Game: sets up by the battle mode, polls for completion, passes the status on, repairs references
 *   in slots 4 to 11, restores the callback of party slots and clears the slot from the active
 *   mask.
 * In: the slot's task (state byte +0x19; data at +0x24 with the slot index at +0).
 * Out: none.
 * Side effects: writes the task, its data and the slot records (battle_slots).
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
void battle_slot_task_interaction(BattleSlotTaskInteractionObject *object)
{
    s32 slot;
    BattleSlotTaskInteractionWork *work;
    s16 index;
    SkiesBattleMember *record;
    SkiesBattleMember **records;

    records = battle_members;
    work = object->work_24;
    index = work->index_00;
    record = records[index];

    switch (object->state_19) {
    case 0:
        work->saved_mode_4C = battle_slots[index].state;
        work->state_50 = 3;
        object->state_19 = 2;
        break;

    case 2:
        if (work->state_50 == 4 || work->state_50 == 5) {
            int mode;
            s8 result;

            object->state_19 = 3;
            mode = battle_slots[acting_battle_slot].state;
            battle_slot_interaction_mode = mode;

            switch (mode) {
            case 5:
            case 6:
            case 7:
                lbl_80346C24 = 0;
                break;
            case 12:
                result = battle_current_slot_command_resource_byte_discard();
                switch (result) {
                case 5:
                case 6:
                    lbl_80346C24 = 0;
                    break;
                default:
                    lbl_80346C24 = 1;
                    break;
                }
                break;
            case 11:
                result = battle_current_slot_command_resource_byte_discard();
                switch (result) {
                case 5:
                case 6:
                case 44:
                    lbl_80346C24 = 0;
                    break;
                default:
                    lbl_80346C24 = 1;
                    break;
                }
                break;
            case 20:
            case 21:
            default:
                lbl_80346C24 = 1;
                break;
            }
        }
        break;

    case 3:
    {
        s32 target = index;

        if (battle_slot_readiness_filter(index, 22) != 0) {
            if (work->state_50 == 5) {
                ((BattleSlotTaskInteractionWork *)TASK_SLOT0(battle_piece_tasks[index]))->flags_04 &= 0xFFFFFFDFu;
            } else {
                battle_slot_pick_idle_state(index, work->saved_mode_4C);
            }

            if (lbl_80346C24 != 0 && battle_resources_ready() != 1) {
                break;
            }

            copy_status(index);
            if ((records[index]->status & 0x2100) != 0) {
                battle_slot_state_change(index, 14);
                object->state_19 = 4;
                switch (work->type_02) {
                case 0x80: case 0x81: case 0x82: case 0x86:
                case 0x88: case 0x89: case 0x8A: case 0x8B:
                case 0x8E: case 0x90: case 0x94: case 0x9A:
                    if (((BattleSlotTaskInteractionObject * *)&battle_piece_tasks)[4] == 0 || ((BattleSlotTaskInteractionObject * *)&battle_piece_tasks)[5] == 0) {
                        if (battle_helper_task != 0) {
                            battle_helper_task->state_19 = 0xFF;
                        }
                    }
                    break;
                }
            } else {
                object->state_19 = 10;
            }
            break;
        }

        if (battle_action_reverses_value(battle_current_slot_command_resource_byte_discard()) == 0 || work->state_50 == 5) {
            if (battle_slot_release_untouched(target) != 0) {
                work->flags_04 &= 0xFFFFFFDFu;
            }
            break;
        }

        {
            int result = (u8)battle_move_targeting_code(acting_battle_slot);

            if (result < 200 &&
                battle_slots[acting_battle_slot].target == target &&
                (records[index]->status & 8) == 0) {
                break;
            }
            if (result <= 6 || battle_slot_release_untouched(target) == 0) {
                break;
            }
        }

        battle_slot_pick_idle_state(index, work->saved_mode_4C);
        battle_slots[index].ready = 1;
        copy_status(index);
        if ((records[index]->status & 0x2100) != 0) {
            battle_slot_state_change(index, 14);
            object->state_19 = 4;
            switch (work->type_02) {
            case 0x80: case 0x81: case 0x82: case 0x86:
            case 0x88: case 0x89: case 0x8A: case 0x8B:
            case 0x8E: case 0x90: case 0x94: case 0x9A:
                if (((BattleSlotTaskInteractionObject * *)&battle_piece_tasks)[4] == 0 || ((BattleSlotTaskInteractionObject * *)&battle_piece_tasks)[5] == 0) {
                    if (battle_helper_task != 0) {
                        battle_helper_task->state_19 = 0xFF;
                    }
                }
                break;
            }
        } else {
            object->state_19 = 10;
        }
        break;
    }

    case 4:
        slot = index;
        if (battle_slot_readiness_filter(index, 14) != 0) {
            int i;

            record->status &= 8;
            record->status |= 0x100;
            for (i = 4; i <= 11; i++) {
                if (battle_slots[i].target == slot) {
                    battle_slots[i].target = i;
                }
                if (battle_slots[i].value_0D == slot) {
                    battle_slots[i].value_0D = i;
                }
            }

            if (index >= 4) {
                battle_board_restore_footprint(slot);
                object->flags_18 |= 0x40;
                ((BattleSlotTaskInteractionObject * *)&battle_piece_tasks)[index] = 0;
            } else {
                battle_piece_tasks[index]->callback = battle_slot_task_state13_then_release;
                battle_piece_tasks[index]->state = 0;
            }
            battle_slot_characters[index] = -2;
            battle_turn_wait_bits &= ~(1 << slot);
        }
        break;

    case 10:
        if (battle_resources_ready() == 1 && battle_slot_readiness_filter(index, 0) != 0) {
            battle_piece_task_interrupt(object);
        }
        break;
    }
}

/* --- 0x8008D3B0: slot task: wait for the slot's operation, then the interaction --- */

/*
 * Departure from the decomp: the task header is
 * the host SkiesTask (task.h), whose callback at +0x00 is an 8-byte host pointer, so
 * the decomp's view `callback; u8 pad_04[0x15]; state` of the battle-slot tasks in
 * battle_piece_tasks put the state byte at host +0x1D. The pad is 0x11 bytes, which keeps
 * the state at its retail +0x19 (and slot 0 at host +0x28).
 * The grid piece at slot 0 keeps its retail layout (battle_piece.h): its member
 * (+0x08) is a guest address, read through HOST(), and the fields after it stay at
 * their retail offsets.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009 (task header); Decision 0010.
 *
 * Waits for the indexed resource operation, records the shared selector byte when the
 * record flag is set, resets the local state, then falls through to the completion
 * poll that restores battle_slot_task_interaction as the indexed callback.
 */

/*
 * battle_slot_task_wait_then_interaction: slot task: wait for the slot's operation, then the interaction.
 *
 * Game: records the shared selector byte when the member is flagged, then installs battle_slot_task_interaction.
 * In: the slot's task (state byte +0x19; data at +0x24 with the slot index at +0).
 * Out: none.
 * Side effects: writes the task, its data and the slot records (battle_slots).
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
void battle_slot_task_wait_then_interaction(BattleSlotTaskWaitThenInteractionObject* object) {
    s16 index;
    int selector;
    BattleSlotTaskWaitThenInteractionData* data;
    BattleSlotTaskTwoStateStepRecord* record;

    data = object->data;
    record = (BattleSlotTaskTwoStateStepRecord *)HOST(data->record);
    index = data->index;
    selector = acting_battle_slot;

    switch (object->state) {
    case 0:
        if (battle_slot_readiness_filter(index, 0x16) == 0) {
            break;
        }

        if ((record->flags_AE & 0x400) != 0) {
            battle_slots[index].target = selector;
            ((void (*)(s16, int))battle_slot_pick_idle_state)(index, 2);
        } else {
            ((void (*)(s16, int))battle_slot_pick_idle_state)(index, 0);
        }

        data->state_50 = 0;
        object->state = 1;

    case 1:
        if (battle_slot_readiness_filter(index, 0) != 0) {
            battle_piece_tasks[index]->callback = battle_slot_task_interaction;
            battle_piece_tasks[index]->state = 0;
        }
        break;
    }
}

/* --- 0x8008D4A4: slot task: start an operation with two mode bytes and finish it --- */

/*
 * battle_slot_task_two_mode_operation: slot task: start an operation with two mode bytes and finish it.
 *
 * Game: takes the modes from data +0x0C and +0x0D, starts the operation, waits for mode 4, runs
 *   the completion callbacks and retries the last until accepted.
 * In: the slot's task (state byte +0x19; data at +0x24 with the slot index at +0).
 * Out: none.
 * Side effects: writes the task, its data and the slot records (battle_slots).
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
void battle_slot_task_two_mode_operation(BattleSlotTaskTwoModeOperationObject* object) {
    s16 index;
    BattleSlotTaskTwoModeOperationData* data;
    s8 mode;
    s8 value;

    data = object->data;
    index = data->index;

    switch (object->state) {
    case 0:
        if (battle_slot_readiness_filter(index, 0) != 0) {
            object->state = 1;

            if (data->field_0C == 1) {
                if (data->field_0D == 1) {
                    mode = 1;
                    value = 7;
                } else {
                    mode = 7;
                    value = 7;
                }
            } else if (data->field_0D == 1) {
                mode = 1;
                value = 1;
            } else {
                mode = 7;
                value = 1;
            }

            battle_piece_try_move_footprint(data, mode, value, index);
            battle_slot_state_reset_to_4(index);
            object->state = 1;
        }
        break;

    case 1:
        if (battle_slot_readiness_filter(index, 4) != 0) {
            battle_slot_pick_idle_state(index, 0);
            battle_piece_trace_path(data, index);
            battle_piece_task_interrupt(object);
            battle_slot_pick_idle_state(index, 0);
            object->state = 2;
        }
        break;

    case 2:
        if (battle_slot_readiness_filter(index, 0) != 0) {
            battle_piece_task_interrupt(object);
            object->state = 2;
        }
        break;
    }
}

/* --- 0x8008D610: slot task: return to state 0, then reapply --- */

/*
 * Departure from the decomp: the piece task keeps its grid piece at slot 0, host +0x28 (task.h),
 * where the decomp reads retail +0x24.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0009 (task header); Decision 0010.
 *
 * State 0 starts the piece's idle motion (battle_slot_pick_idle_state) and moves to 1; state 1 waits
 * for battle_slot_readiness_filter and then switches the piece task to battle_piece_task_reapply_then_release in state 0.
 */

/*
 * battle_piece_task_reset_then_reapply: slot task: return to state 0, then reapply.
 *
 * Game: selects state 0, waits for it and installs battle_piece_task_reapply_then_release.
 * In: the slot's task (state byte +0x19; data at +0x24 with the slot index at +0).
 * Out: none.
 * Side effects: writes the task, its data and the slot records (battle_slots).
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
void battle_piece_task_reset_then_reapply(u8 *object)
{
    s16 index = *(s16 *)*(u8 **)(object + 0x28);

    switch (object[0x19]) {
    case 0:
        ((void (*)(s16, int))battle_slot_pick_idle_state)(index, 0);
        object[0x19] = 1;
    case 1:
        if (battle_slot_readiness_filter(index, 0) != 0) {
            *(void (**)(void))((u8 * *)&battle_piece_tasks)[index] = battle_piece_task_reapply_then_release;
            ((u8 * *)&battle_piece_tasks)[index][0x19] = 0;
        }
        break;
    }
}

/* --- 0x8008D6B4: slot task: an action shared with the target partner --- */

/*
 * battle_slot_task_paired_action: slot task: an action shared with the target partner.
 *
 * Game: starts the paired action with the slot's target, waits for both to be ready, then hands
 *   the partner the shared action.
 * In: the slot's task (state byte +0x19; data at +0x24 with the slot index at +0).
 * Out: none.
 * Side effects: writes the task, its data and the slot records (battle_slots).
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
void battle_slot_task_paired_action(BattleSlotTaskPairedActionObject *object) {
    Data *data;
    Data *peer;
    s16 index;
    int target;

    data = object->data;
    index = data->index;
    target = battle_slots[index].value_0D;
    peer = ((Data *)TASK_SLOT0(battle_piece_tasks[target]));
    switch (object->state) {
    case 0:
        battle_slot_pick_idle_state(index, 2);
        data->saved = battle_slots[index].state;
        data->state = 0;
        object->state = 1;
        data->timer = 0;
        break;
    case 1:
        if (battle_slot_readiness_filter(index, 2) != 0) {
            if (battle_piece_touches_forward(index, target) != 0) {
                data->state = 2;
                object->state = 2;
            } else {
                battle_piece_task_interrupt(object);
            }
        }
        break;
    case 2:
        if ((int)data->state == 2) {
            if ((s8)peer->state == 1) {
                data->timer = 8;
                data->state |= 0x20;
                peer->state |= 0x10;
                battle_slot_state_change(index, 0x11);
                battle_slots[index].target = target;
                battle_slots[target].ready = 0;
                peer->flags |= 0x20;
                battle_piece_tasks[target]->state = 0x14;
                object->state = 3;
                return;
            }
            if ((s8)peer->state == 2 && peer->timer >= data->timer) {
                if (data->timer <= 0) {
                    data->timer = 8;
                    data->state |= 0x20;
                    peer->state |= 0x10;
                    battle_slot_state_change(index, 0x11);
                    battle_slots[index].target = target;
                    battle_slots[target].ready = 0;
                    peer->flags |= 0x20;
                    object->state = 3;
                    battle_piece_tasks[target]->state = 0x14;
                    return;
                }
                data->timer--;
            }
        }
        battle_piece_task_interrupt(object);
        break;
    case 3:
        if (battle_slot_readiness_filter(index, 0x11) != 0) {
            object->state = 1;
            battle_piece_task_interrupt(object);
            battle_slot_pick_idle_state(index, 2);
        }
        break;
    case 0x14:
        if (battle_slot_readiness_filter(index, 0x12) != 0) {
            object->state = 1;
            battle_slot_pick_idle_state(index, 2);
            data->timer = 0;
            battle_piece_task_interrupt(object);
        }
        break;
    }
}

/* --- 0x8008D960: a battle slot's candidate step --- */

/*
 * Departure from the decomp: the grid
 * piece at slot 0 of the slot's piece task keeps its retail layout (battle_piece.h), so
 * its member word (+0x08) is a guest address, read through HOST(), as battle_slot_task_wait_then_interaction reads
 * it. The decomp's pointer there read 8 bytes and moved the phase byte from +0x50 to
 * host +0x54. The task header is the host SkiesTask (task.h): the state byte stays at
 * retail +0x19 and slot 0 is at host +0x28, as the transforms already had them.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008; Decision 0009 (task header); Decision 0010.
 *
 * State 0 hands the slot back to battle_slot_task_two_state_step unless the member's flag 0x40 is set.
 * State 1 clears the phase, ranks the candidates (battle_board_collect_candidates) and records in
 * battle_slots the first ranked one that is not acting_battle_slot and that battle_target_is_selectable
 * accepts, or else, once battle_slot_readiness_filter allows, calls battle_slot_pick_idle_state (mode 2 for flag 0x400,
 * else 0). State 2, once ready, installs the next callback by battle_target_validity_for_actor's result:
 * battle_slot_task_interaction, battle_piece_task_mode_gate (phase 3), battle_slot_task_two_state_step for a party slot in mode 2, else
 * battle_slot_task_paired_action.
 */

/* Resets the shared 12-entry ranking table and lets battle_board_collect_candidates rank it;
 * same helper shape as accepted battle_piece_task_pick_move_cell (inlined in retail). */
static inline BattleSlotCandidateStepWorkEntry *prepare_candidates(int index_wide)
{ s16 index = (s16)index_wide; /* skies: narrowed on entry, as on PowerPC */
    BattleSlotCandidateStepWorkEntry *entries;
    s32 count;

    entries = (*(BattleSlotCandidateStepWorkTable *)&battle_ai_candidates).entries;
    for (count = 0; count < 12; count++) {
        entries[count].value = 127;
        entries[count].index = -1;
    }
    battle_board_collect_candidates(index, entries, 3);
    return entries;
}

void battle_slot_candidate_step(BattleSlotCandidateStepObject *object)
{
    s16 index;
    BattleSlotCandidateStepWorkEntry *entry;
    s32 count;
    BattleSlotCandidateStepState *state;
    BattleSlotTaskTwoStateStepRecord *inner;
    s32 value;

    state = object->state_24;
    inner = (BattleSlotTaskTwoStateStepRecord *)HOST(state->inner_08);
    index = state->index_00;
    switch (object->slot_state_19) {
    case 0:
        if ((inner->flags_AE & 0x40) == 0) {
            battle_piece_tasks[index]->callback = battle_slot_task_two_state_step;
            battle_piece_tasks[index]->state = 0;
            break;
        }
        object->slot_state_19 = 1;
    case 1:
        state->phase_50 = 0;
        object->slot_state_19 = 2;
        entry = prepare_candidates(index);
        for (count = 0; count <= 11; count++, entry++) {
            if (entry->value != 1) {
                break;
            }
            value = entry->index;
            if (acting_battle_slot != value && battle_target_is_selectable(value) == 0) {
                battle_slots[index].value_0D = value;
                return;
            }
        }
        if (((int (*)(int, int))battle_slot_readiness_filter)(index, 0) != 0) {
            if (inner->flags_AE & 0x400) {
                battle_slot_pick_idle_state(index, 2);
            } else {
                battle_slot_pick_idle_state(index, 0);
            }
        }
        break;
    case 2:
        if (((int (*)(int, int))battle_slot_readiness_filter)(index, 0) != 0) {
            s32 result = battle_target_validity_for_actor(index);

            if (result == 1) {
                battle_piece_tasks[index]->callback = battle_slot_task_interaction;
                battle_piece_tasks[index]->state = 0;
            } else if (result == 2) {
                state->phase_50 = 3;
                battle_piece_tasks[index]->callback = battle_piece_task_mode_gate;
                battle_piece_tasks[index]->state = 0;
            } else if (index <= 3 && state->mode_02 == 2) {
                battle_piece_tasks[index]->callback = battle_slot_task_two_state_step;
                battle_piece_tasks[index]->state = 0;
            } else {
                battle_piece_tasks[index]->callback = battle_slot_task_paired_action;
                battle_piece_tasks[index]->state = 0;
            }
        }
        break;
    }
}

/* --- 0x8008DC1C: whether a slot may be targeted by the acting character --- */

/*
 * battle_target_validity_for_actor: whether a slot may be targeted by the acting character.
 *
 * Game: by the actor's command targeting code and status type: codes 1 and 3 accept only the
 *   stored partner, 2 the party side, 4 the enemy side, 6 either; returns the code the caller
 *   acts on (0 to 4).
 * In: the target slot.
 * Out: the validity code.
 * Side effects: none.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
s32 battle_target_validity_for_actor(int target_wide)
{ s16 target = (s16)target_wide; /* skies: narrowed on entry, as on PowerPC */
    s32 type;
    s32 result;
    s8 partner;
    s32 kind;
    s32 flags;
    s16 id;

    result = 0;
    type = battle_command_records[acting_battle_slot].kind;
    id = ((BattlePiece *)TASK_SLOT0(((SkiesTask * *)&battle_piece_tasks)[acting_battle_slot]))->kind_02;
    if (id == 0x8A || id == 0x8B) {
        id = ((BattlePiece *)TASK_SLOT0(((SkiesTask * *)&battle_piece_tasks)[target]))->kind_02;
        if (id == 0x8A || id == 0x8B) {
            switch (type) {
            case 3:
                return 4;
            case 0xC:
                if (battle_command_records[acting_battle_slot].value == 0x37) {
                    return 4;
                }
                break;
            }
        }
    }
    partner = battle_command_records[acting_battle_slot].target;
    kind = battle_move_targeting_code(acting_battle_slot);
    switch (type) {
    case 1:
    case 2:
    case 3:
    case 5:
    case 8:
    case 0xB:
    case 0xC:
        switch (kind) {
        case 0:
        case 5:
            break;
        case 1:
        case 3:
            if (target == partner) {
                result = 1;
            }
            break;
        case 2:
            if (target < 4) {
                result = 1;
            }
            break;
        case 4:
            if (battle_command_records[target].kind == 0xB && type == 8) {
                return 3;
            }
            if (target >= 4) {
                result = 1;
            }
            break;
        case 6:
            if (type == 8) {
                flags = flags_count_set_of_22();
                if (target >= 4) {
                    if (flags & 0xFF) {
                        result = 1;
                    }
                } else if (flags & 0xFF00) {
                    result = 2;
                }
                return result;
            }
            result = 1;
            break;
        default:
            if (kind >= 0x20 && kind < 0x60) {
                if (target >= 4) {
                    result = 1;
                }
            } else if (kind >= 0x60) {
                if (target < 4) {
                    result = 1;
                }
            } else {
                result = 1;
            }
            break;
        }
        break;
    }
    if (result != 0) {
        flags = battle_members[acting_battle_slot]->status;
        if ((flags & 0x800) == 0) {
            if (target < 4) {
                if (acting_battle_slot < 4 && (flags & 0x400000) == 0) {
                    result = 2;
                }
            } else if (target >= 4) {
                if (acting_battle_slot >= 4) {
                    result = 2;
                }
            }
        }
    } else if (type == 1 && ((BattleObject *)TASK_SLOT0(((SkiesTask * (*)(int))battle_character_find_by_id_or_first)((s8)target)))->state->id_02 == 0x39) {
        result = 5;
    }
    return result;
}

/* --- 0x8008DEEC: battle-slot callback routing --- */

/*
 * Departure from the decomp: the task
 * header is the host SkiesTask (task.h), whose callback at +0x00 is an 8-byte host
 * pointer, so the decomp's view `callback; u8 pad_04[0x15]; state_19` of the
 * battle-slot tasks in battle_piece_tasks put the state byte at host +0x1D. The pad is 0x11
 * bytes, which keeps the state at its retail +0x19 (and slot 0 at host +0x28).
 * The grid piece at slot 0 keeps its retail layout (battle_piece.h): its member
 * (+0x08) is a guest address, read through HOST(), and the fields after it stay at
 * their retail offsets.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009 (task header); Decision 0010.
 *
 * Requires battle_slot_readiness_filter(index, 0x16), then routes nonzero battle_target_validity_for_actor results to
 * battle_slot_task_wait_then_interaction, battle_slot_task_after_state16, battle_piece_task_reapply_then_release, battle_slot_task_two_mode_operation and battle_piece_task_reset_then_reapply; for selector
 * zero the record flags, shared mode and slot index select battle_slot_candidate_step, battle_piece_task_reset_then_reapply,
 * battle_slot_task_two_state_step, battle_piece_task_two_stage or battle_piece_task_pick_move_cell, always resetting the slot's state byte.
 */

/* Retail callback routing recovered with natural GC/1.3 lowering. */

void battle_slot_callback_routing(BattleSlotCallbackRoutingObject *object) {
    s16 index;
    BattleSlotCallbackRoutingData *data;
    SkiesBattleMember *record;
    int selector;
    s16 flags;

    data = object->data_24;
    record = (SkiesBattleMember *)HOST(data->record);
    index = data->index;
    switch (object->state_19) {
    case 0:
        break;
    default:
        return;
    }

    if (battle_slot_readiness_filter(index, 0x16) == 0) {
        return;
    }

    selector = ((int (*)(s16))battle_target_validity_for_actor)(index);
    if (selector != 0) {
        switch (selector) {
        case 1:
            battle_piece_tasks[index]->callback = battle_slot_task_wait_then_interaction;
            battle_piece_tasks[index]->state = 0;
            goto fn_done;
        case 2:
            battle_piece_tasks[index]->callback = battle_slot_task_after_state16;
            battle_piece_tasks[index]->state = 0;
            goto fn_done;
        case 3:
            battle_piece_tasks[index]->callback = battle_piece_task_reapply_then_release;
            battle_piece_tasks[index]->state = 0;
            goto fn_done;
        case 4:
            battle_piece_tasks[index]->callback = battle_slot_task_two_mode_operation;
            battle_piece_tasks[index]->state = 0;
            goto fn_done;
        case 5:
            battle_piece_tasks[index]->callback = battle_piece_task_reset_then_reapply;
            battle_piece_tasks[index]->state = 0;
            goto fn_done;
        default:
            goto fn_done;
        }
    }

    if ((record->status & 0x800) != 0) {
        battle_piece_tasks[index]->callback = battle_slot_candidate_step;
        battle_piece_tasks[index]->state = 0;
        return;
    }

    if ((record->status & 0x6500) != 0) {
        battle_piece_tasks[index]->callback = battle_piece_task_reset_then_reapply;
        battle_piece_tasks[index]->state = 0;
        return;
    }

    if (battle_initiative == 0 && index < 4) {
        battle_piece_tasks[index]->callback = battle_slot_task_two_state_step;
        battle_piece_tasks[index]->state = 0;
        return;
    }

    if (battle_initiative == 2 && index >= 4) {
        battle_piece_tasks[index]->callback = battle_slot_task_two_state_step;
        battle_piece_tasks[index]->state = 0;
        return;
    }

    flags = battle_members[index]->flags;
    if ((flags & 1) == 0) {
        battle_piece_tasks[index]->callback = battle_slot_task_two_state_step;
        battle_piece_tasks[index]->state = 0;
        return;
    }

    if ((record->status & 1) != 0 && (flags & 2) != 0) {
        if (index <= 3) {
            battle_piece_tasks[index]->callback = battle_piece_task_two_stage;
            battle_piece_tasks[index]->state = 0;
        } else {
            battle_piece_tasks[index]->callback = battle_slot_task_two_state_step;
            battle_piece_tasks[index]->state = 0;
        }
        return;
    }

    if ((flags & 0x10) != 0 && (flags & 2) != 0) {
        if (index <= 3) {
            battle_piece_tasks[index]->callback = battle_piece_task_two_stage;
            battle_piece_tasks[index]->state = 0;
        } else {
            battle_piece_tasks[index]->callback = battle_slot_task_two_state_step;
            battle_piece_tasks[index]->state = 0;
        }
        return;
    }

    if ((flags & 0x20) != 0) {
        battle_piece_tasks[index]->callback = battle_slot_task_two_state_step;
        battle_piece_tasks[index]->state = 0;
    } else {
        battle_piece_tasks[index]->callback = battle_piece_task_pick_move_cell;
        battle_piece_tasks[index]->state = 0;
    }

fn_done:
    return;
}

/* --- 0x8008E2B0: set every active piece but one to idle --- */

/*
 * Departure from the decomp: the grid piece keeps its retail layout (battle_piece.h), so its
 * next-callback word +0x10 is a 32-bit slot holding the guest address of a retail
 * function (GUEST() of the function), and the piece fields after it stay at their
 * retail offsets.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0009 (task header); Decision 0010.
 *
 * For every slot other than `excluded` that is alive (battle_slot_is_able), sets the piece's
 * next callback to battle_piece_task_idle.
 */

/*
 * battle_pieces_idle_all_except: set every active piece but one to idle.
 *
 * Game: installs battle_piece_task_idle on slots 0 to 11 other than the excluded one.
 * In: the excluded slot.
 * Out: none.
 * Side effects: writes the slots' task callbacks.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
void battle_pieces_idle_all_except(int excluded) {
    int index;

    for (index = 0; index < 12; index++) {
        if (index != excluded && ((int (*)(s8))battle_slot_is_able)((s8)index) != 0) {
            ((BattlePiecesIdleAllExceptState *)TASK_SLOT0(((SkiesTask * *)&battle_piece_tasks)[index]))->callback_10 = GUEST((void *)battle_piece_task_idle);
        }
    }
}

/* --- 0x8008E338: set every active slot but one to the routing callback --- */

/*
 * Departure from the decomp: the grid piece keeps its retail layout (battle_piece.h), so its
 * next-callback word +0x10 is a 32-bit slot holding the guest address of a retail
 * function (GUEST() of the function), and the piece fields after it stay at their
 * retail offsets.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0009 (task header); Decision 0010.
 *
 * For every slot other than `excluded` that is alive (battle_slot_is_able), sets the piece's
 * next callback to battle_slot_callback_routing and the slot's bit in battle_turn_wait_bits.
 */

/*
 * battle_slots_route_all_except: set every active slot but one to the routing callback.
 *
 * Game: installs battle_slot_callback_routing on slots 0 to 11 other than the excluded one and
 *   sets their bits in battle_turn_wait_bits.
 * In: the excluded slot.
 * Out: none.
 * Side effects: writes the slots' task callbacks and the mask.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
void battle_slots_route_all_except(int excluded) {
    int index;

    for (index = 0; index < 12; index++) {
        if (index != excluded && ((int (*)(s8))battle_slot_is_able)((s8)index) != 0) {
            ((BattlePiecesIdleAllExceptState *)TASK_SLOT0(((SkiesTask* *)&battle_piece_tasks)[index]))->callback_10 = GUEST((void *)battle_slot_callback_routing);
            battle_turn_wait_bits |= 1 << index;
        }
    }
}

/* --- 0x8008E3BC: per-frame handler of a group-5 afterimage command task --- */

/*
 * Departure from the decomp: the 0x100-byte payload keeps the retail layout its
 * creator battle_command_start_afterimage writes: the owner task (+0x00), the params (+0x04), the
 * owner's model (+0x08) and resource (+0x10) are guest addresses, where the
 * decomp's host pointers moved every later field and read past the allocation. The
 * owner's battle state keeps retail layout (battle_object.h), so its clip (+0x5C)
 * and node table (+0x154) words are guest addresses, passed on as host pointers
 * (battle_model_dispatch_op2_scalar_alt, battle_motion_matrix_push, battle_motion_matrix_remove_by_node take pointers).
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * State 0 locks the loader (battle_mld_add_reference) and waits the params' delay (+0x12) in
 * state 1, then starts the owner's afterimage record (battle_motion_matrix_push). State 2
 * snapshots the owner's position, rotation, clip and frame when it has a model.
 * State 3 fades and scales the image, mirrors the owner's glow (battle_object_submit_glow) and
 * draws the model with the snapshot clip until the fade reaches -1. State 4
 * releases the record and the loader; state 5 kills the task.
 */

#pragma STDC FP_CONTRACT ON /* retail: #pragma fp_contract on (decision 0013) */

void battle_afterimage_command_task(BattleAfterimageCommandTaskObject *object) {
    BattleAfterimageCommandTaskPayload *payload = object->payload_24;
    const SkiesTask *state = (const SkiesTask *)HOST(payload->state_00);
    BattleAfterimageCommandTaskInner *inner = ((BattleAfterimageCommandTaskInner *)TASK_SLOT0(state));
    BattleAfterimageCommandTaskNested *nested = inner->nested_4C;
    const BattleAfterimageCommandTaskResource *resource = (const BattleAfterimageCommandTaskResource *)HOST(payload->resource_04);

    switch (object->state_19) {
    case 0:
        battle_mld_add_reference(1);
        if (resource->value_12 != 0) {
            object->state_19 = 1;
        } else {
            object->state_19 = 2;
            break;
        }
        payload->value_FC = 0;
    case 1:
        if (payload->value_FC >= resource->value_12) {
            payload->value_FC = 0;
            object->state_19 = 2;
            battle_motion_matrix_push(&payload->value_54, HOST((u32)nested->value_154), 0, 0);
        } else {
            payload->value_FC++;
        }
        break;
    case 2:
        if (payload->optional_08 != 0) {
            battle_vector_copy(inner->position, &payload->vector_24);
            payload->value_30 = inner->rotation[0];
            payload->value_34 = inner->rotation[1];
            payload->value_38 = inner->rotation[2];
            payload->value_94 = nested->value_5C;
            payload->value_FE = (s16)nested->value_68;
            draw_context_init_default(&payload->flags_D4);
            object->state_19 = 3;
        } else {
            object->state_19 = 4;
        }
    case 3:
        payload->vector_3C[0] -= 0.1f;
        payload->vector_3C[1] += 0.05f * (float)payload->value_FC;
        payload->vector_3C[2] -= 0.1f;
        payload->value_E0 = -(0.1f * (float)payload->value_FC);
        payload->flags_D4 |= 0x800;
        payload->flags_DC |= 0x800;
        if (payload->value_E0 <= -1.0f) {
            payload->value_E0 = -1.0f;
            payload->value_FC = 0;
            object->state_19 = 4;
        }
        payload->value_C8 = nested->value_194;
        payload->value_CC = nested->value_198;
        payload->value_D0 = nested->value_19C;
        if (payload->value_C8 == 1) {
            battle_object_submit_glow(&payload->pad_98);
        }
        payload->value_FC++;
        draw_context_push(&payload->flags_D4);
        if (payload->optional_08 != 0) {
            ninja_tree_show_or_hide_forward(HOST(payload->optional_08), 1);
            battle_object_bind_texture_list(HOST(payload->value_10));
            render_matrix_push();
            light_bank1_to_view_space();
            light_bank2_to_view_space();
            render_matrix_translate(0, payload->vector_24[0], payload->vector_24[1],
                        payload->vector_24[2]);
            render_matrix_rotate_zyx(0, payload->value_30, payload->value_34, payload->value_38);
            render_matrix_scale(0, payload->vector_3C[0], payload->vector_3C[1],
                        payload->vector_3C[2]);
            battle_model_dispatch_op2_scalar_alt(HOST(payload->optional_08), HOST((u32)payload->value_94),
                        (float)payload->value_FE, payload->flag_4C);
            render_matrix_pop();
            ninja_tree_show_or_hide_forward(HOST(payload->optional_08), 0);
        }
        draw_context_pop(&payload->flags_D4);
        if (payload->value_C8 == 1) {
            fog_turn_off();
        }
        break;
    case 4:
        battle_mld_file_id_release(1);
        battle_motion_matrix_remove_by_node(&payload->value_54, HOST((u32)nested->value_154), 0);
        object->state_19 = 5;
        break;
    case 5:
        object->flags_18 |= 0x40;
        break;
    }
}
#pragma STDC FP_CONTRACT DEFAULT /* skies: reset */

/* --- 0x8008E6F4: per-frame handler of a group-5 command task that knocks a piece off an actor's model --- */

/*
 * Departure from the decomp: the command payload (allocated
 * 0x114 retail bytes by battle_command_start_piece_knock_off) keeps retail layout, so its owner task and
 * config words (+0x00, +0x04) are guest addresses, and its piece at +0x08 is a
 * retail model reference whose node and resource words (+0x08, +0x10) are guest
 * addresses. The owner's battle state (the battle object's host pointer at +0x50)
 * keeps retail layout: its node table (+0x154) is a guest address, which the host
 * view would move to +0x158.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * State 0 registers the piece (battle_keyed_node_insert; ends when it cannot), then waits the
 * config's delay and attaches a matrix to the piece's joint. State 2 places the
 * piece at the joint, launches it away from the owner scaled by the config, with a
 * random spin, and hides it on the model (battle_keyed_node_set_value). State 3 spins and drops it,
 * bouncing on the ground, and fades it out with a glow after two bounces. While
 * active it draws the piece alone, hiding the model's nodes after it
 * (battle_keyed_list_values). State 5 detaches the matrix and restores the piece (battle_keyed_node_remove);
 * state 6 kills the task.
 */

static inline void show_piece(BattlePieceKnockOffTaskWork *work, BattleState *actor, BattlePieceKnockOffTaskPiece *piece)
{
    BattlePieceKnockOffTaskOwner *owner;
    BattleObject *other;
    s16 kind;
    s32 id;
    s32 i;

    kind = ((BattlePieceKnockOffTaskResource *)HOST(work->resource_04))->kind_10;
    id = actor->slot;
    owner = ((BattlePieceKnockOffTaskOwner * (*)(s32))battle_character_find_by_id_or_first)(id);
    other = owner->inner_24;
    ninja_tree_show_or_hide_forward(ninja_tree_nth_node_preorder(HOST(owner->inner_24->state->model), kind), 1);
    for (i = 0; i < other->ref.model_node_count; i++) {
        if (battle_keyed_list_values[id][i] == 0) {
            break;
        }
        if (battle_keyed_list_values[id][i] > kind) {
            ninja_tree_show_or_hide_forward(ninja_tree_nth_node_preorder(HOST(((BattlePieceKnockOffTaskOwner * (*)(s32))battle_character_find_by_id_or_first)(id)->inner_24->state->model), battle_keyed_list_values[id][i]), 0);
        }
    }
    battle_object_bind_texture_list(HOST(piece->model_08));
    battle_model_reference_draw(piece);
    ninja_tree_show_or_hide_forward(HOST(piece->handle_00), 0);
}

void battle_piece_knock_off_task(BattlePieceKnockOffTaskTask *task)
{
    BattlePieceKnockOffTaskWork *work;
    BattlePieceKnockOffTaskResource *resource;
    BattleObject *inner;
    BattleState *actor;
    BattlePieceKnockOffTaskPiece *piece;
    s32 active;
    Vec3f delta;
    Vec3f origin;
    active = 0;
    work = task->work_24;
    piece = &work->piece_08;
    resource = (BattlePieceKnockOffTaskResource *)HOST(work->resource_04);
    inner = ((BattlePieceKnockOffTaskOwner *)HOST(work->owner_00))->inner_24;
    actor = ((BattlePieceKnockOffTaskOwner *)HOST(work->owner_00))->inner_24->state;
    switch (task->state_19) {
    case 0:
        battle_mld_add_reference(1);
        if (battle_keyed_node_insert(actor->slot, ((BattlePieceKnockOffTaskResource *)HOST(work->resource_04))->kind_10) == 0) {
            task->state_19 = 5;
        }
        if (resource->delay_12 != 0) {
            task->state_19 = 1;
        } else {
            task->state_19 = 2;
        }
        work->timer_110 = 0;
        break;
    case 1:
        if (work->timer_110 >= resource->delay_12) {
            task->state_19 = 2;
            work->timer_110 = 0;
            ((void (*)(void *, void *, u16, s32))battle_motion_matrix_push)(work->motion_54, HOST(actor->model), resource->kind_10, 0);
        } else {
            work->timer_110++;
        }
        break;
    case 2:
        if (piece->handle_00 != 0) {
            origin.z = origin.y = origin.x = 0.0f;
            battle_point_transform_optional(&origin, &piece->position_1C, work->motion_54);
            origin.x = inner->ref.position.x;
            origin.y = inner->ref.position.y;
            origin.z = inner->ref.position.z;
            delta.x = piece->position_1C.x - origin.x;
            delta.y = piece->position_1C.y - origin.y;
            delta.z = piece->position_1C.z - origin.z;
            vector_normalise(&delta);
            work->velocity_F8.x = delta.x * ((BattlePieceKnockOffTaskResource *)HOST(work->resource_04))->scale_14.x;
            work->velocity_F8.y = delta.y * ((BattlePieceKnockOffTaskResource *)HOST(work->resource_04))->scale_14.y;
            work->velocity_F8.z = delta.z * ((BattlePieceKnockOffTaskResource *)HOST(work->resource_04))->scale_14.z;
            battle_vector_copy(&work->velocity_F8, &work->direction_104);
            piece->rotation_28[0] = (s32)((65536.0f / 360.0f) * (360.0f * ((1.0f / 32768.0f) * (f32)game_rand())));
            piece->rotation_28[1] = (s32)((65536.0f / 360.0f) * (360.0f * ((1.0f / 32768.0f) * (f32)game_rand())));
            piece->rotation_28[2] = (s32)((65536.0f / 360.0f) * (360.0f * ((1.0f / 32768.0f) * (f32)game_rand())));
            work->bounces_112 = 0;
            draw_context_init_default(&work->render_D0);
            work->render_D0.flags_00 |= 0x800;
            work->render_D0.flags_08 |= 0x1800;
            ((void (*)(s32, s32, s32))battle_keyed_node_set_value)(actor->slot, ((BattlePieceKnockOffTaskResource *)HOST(work->resource_04))->kind_10, 1);
            task->state_19 = 3;
        } else {
            task->state_19 = 5;
        }
        /* fall through */
    case 3:
        active = 1;
        piece->rotation_28[0] += 0x71C;
        piece->rotation_28[1] += 0x71C;
        piece->rotation_28[2] += 0x71C;
        piece->position_1C.x += work->velocity_F8.x;
        piece->position_1C.y += work->velocity_F8.y;
        piece->position_1C.z += work->velocity_F8.z;
        work->velocity_F8.y -= 0.5f;
        if (piece->position_1C.y <= 0.0f) {
            piece->position_1C.y = 0.0f;
            work->bounces_112++;
            work->velocity_F8.x = 0.8f * work->direction_104.x;
            work->velocity_F8.y = 0.8f * work->direction_104.y;
            work->velocity_F8.z = 0.8f * work->direction_104.z;
            battle_vector_copy(&work->velocity_F8, &work->direction_104);
        }
        if (work->bounces_112 >= 2) {
            work->render_D0.alpha_0C = -(0.1f * (f32)work->timer_110);
            if (work->render_D0.alpha_0C <= -1.0f) {
                work->render_D0.alpha_0C = -1.0f;
                work->timer_110 = 0;
                task->state_19 = 5;
            }
            work->enabled_C4 = 1;
            work->color_C8 = 0xFF0000FF;
            work->fade_CC = 0.1f * (f32)work->timer_110;
            battle_object_submit_glow(work->effect_94);
            work->timer_110++;
        }
        break;
    case 5:
        battle_mld_file_id_release(1);
        ((void (*)(void *, void *, u16))battle_motion_matrix_remove_by_node)(work->motion_54, HOST(actor->model), resource->kind_10);
        battle_keyed_node_remove(actor->slot, ((BattlePieceKnockOffTaskResource *)HOST(work->resource_04))->kind_10);
        task->state_19 = 6;
        break;
    case 6:
        task->flags_18 |= 0x40;
        break;
    }
    if (active == 1) {
        draw_context_push(&work->render_D0);
        if (piece->handle_00 != 0) {
            show_piece(work, actor, piece);
        }
        draw_context_pop(&work->render_D0);
        fog_turn_off();
    }
}

/* --- 0x8008EC84: per-frame handler of a group-5 command task that fades an actor out, holds it at a fixed matrix and fades it back --- */

/*
 * Departure from the decomp: the
 * command payload (allocated 0x28 retail bytes by battle_command_start_fade_and_hold) keeps retail layout,
 * so its owner task, config and matrix words (+0x00, +0x04, +0x24) are guest
 * addresses. The owner's battle object keeps its model reference in retail layout
 * (battle_object.h): its +0x2C word is the 32-bit Y rotation (render_matrix_rotate_y takes it
 * as an int; the decomp's pointer there would move the state to +0x58), and the
 * state stays the host pointer at +0x50. The 0x29C battle state keeps retail
 * layout: its matrix word (+0x1FC) is a guest address.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * State 0 saves the owner's position and its target's (battle_character_last_node_position), marks the
 * state (flags 0x80000000 in +0xF0, 0x200 in +0xEC) and allocates a matrix. Over
 * the config's frame thresholds it fades the owner out (+0x164 to -1), publishes a
 * matrix at the target position with the owner's rotation in the state (+0x1FC,
 * flag 0x40000000), fades it back in, fades out again and clears the matrix, fades
 * in, then clears the marks, frees the matrix and kills the task.
 */

void battle_fade_and_hold_task(BattleFadeAndHoldTaskTask *task) {
    BattleFadeAndHoldTaskIntermediate *intermediate;
    BattleFadeAndHoldTaskWork *work;
    SkiesTask *owner;
    BattleFadeAndHoldTaskResource *resource;
    BattleFadeAndHoldTaskState *state;
    void *result;

    work = task->work_24;
    resource = (BattleFadeAndHoldTaskResource *)HOST(work->resource_04);
    owner = (SkiesTask *)HOST(work->owner_00);
    intermediate = ((BattleFadeAndHoldTaskIntermediate *)TASK_SLOT0(owner));
    state = intermediate->state_4C;
    result = battle_character_resolve_partner(owner);

    work->frame_20++;
    switch (task->state_19) {
    case 0:
        battle_vector_copy(&intermediate->pad_000[0x1C], &work->pad_08[0]);
        battle_character_last_node_position(result, &work->pad_08[0x0C]);
        work->frame_20 = 0;
        state->flags_F0 |= 0x80000000;
        state->flags_EC |= 0x200;
        if (resource->value_10 == 0) {
            task->state_19 = 4;
        } else {
            task->state_19 = 1;
        }
        work->handle_24 = GUEST(arena_allocate_tracked(0x40));

    case 1:
        if (work->frame_20 >= resource->value_10) {
            task->state_19 = 2;
        }
        break;

    case 2: {
        f32 step = 1.0f / (f32)(resource->value_12 - resource->value_10);
        state->progress_164 -= step;
        if (state->progress_164 <= -1.0f) {
            state->progress_164 = -1.0f;
            render_matrix_set_identity(HOST(work->handle_24));
            state->flags_F0 |= 0x40000000U;
            ((void (*)(void *, f32, f32, f32))render_matrix_translate)(HOST(work->handle_24), *(f32 *)&work->pad_08[0x0C],
                        *(f32 *)&work->pad_08[0x10], *(f32 *)&work->pad_08[0x14]);
            render_matrix_rotate_y(HOST(work->handle_24), intermediate->field_2C);
            state->handle_1FC = work->handle_24;
            if (work->frame_20 < resource->value_14) {
                task->state_19 = 3;
            } else {
                task->state_19 = 4;
            }
        }
    } break;

    case 3:
        if (work->frame_20 >= resource->value_14) {
            task->state_19 = 4;
        }
        break;

    case 4: {
        f32 step = 1.0f / (f32)(resource->value_16 - resource->value_12);
        state->progress_164 += step;
        if (state->progress_164 >= 0.0f) {
            state->progress_164 = 0.0f;
            if (work->frame_20 < resource->value_18) {
                task->state_19 = 5;
            } else {
                task->state_19 = 7;
            }
        }
    } break;

    case 5:
        if (work->frame_20 >= resource->value_18) {
            if (work->frame_20 >= resource->value_1A - 1) {
                task->state_19 = 7;
            } else {
                task->state_19 = 6;
            }
        }
        break;

    case 6:
        if (work->frame_20 >= resource->value_1A - 1) {
            task->state_19 = 7;
        }
        break;

    case 7: {
        f32 step = 1.0f / (f32)(resource->value_1C - resource->value_1A);
        state->progress_164 -= step;
        if (state->progress_164 <= -1.0f) {
            state->progress_164 = -1.0f;
            state->handle_1FC = 0;
            state->flags_F0 &= 0xBFFFFFFF;
            if (work->frame_20 >= resource->value_1E - 1) {
                task->state_19 = 9;
            } else {
                task->state_19 = 8;
            }
        }
    } break;

    case 8:
        if (work->frame_20 >= resource->value_1E - 1) {
            task->state_19 = 9;
        }
        break;

    case 9: {
        f32 step = 1.0f / (f32)(resource->value_20 - resource->value_1E);
        state->progress_164 += step;
        if (state->progress_164 >= 0.0f) {
            state->progress_164 = 0.0f;
            task->state_19 = 10;
        }
    } break;

    case 10:
        state->progress_164 = 0.0f;
        state->flags_F0 &= 0x7FFFFFFFU;
        state->flags_EC &= 0xFFFFFDFF;
        if (work->handle_24 != 0) {
            arena_free_list0_clone(HOST(work->handle_24));
            work->handle_24 = 0;
        }
        task->state_19 = 11;
        break;

    case 11:
        task->flags_18 |= 0x40;
        break;
    }
}

/* --- 0x8008F084: group-5 command handler: start a battle_afterimage_command_task effect task --- */

/*
 * Departure from the decomp: the match entry is a retail resource entry
 * (BattleResourceEntry, battle_resource.h), so its params word (+0x0C) is a guest
 * address. The 0x100-byte payload keeps retail layout, so the owner task and params
 * words (+0x00, +0x04) are stored with GUEST(); +0x08 is the owner's node table
 * word (state +0x154, a guest address copied as it is), and +0x10 the owner's
 * resource word (a guest address in the retail model reference, battle_object.h).
 * The owner's state stays the battle object's host pointer at +0x50.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * When the params apply to the owner (battle_command_params_apply_to_actor), creates a battle_afterimage_command_task task with
 * a zeroed 0x100-byte payload holding the owner, the params, the node table, the
 * owner's resource word, scale and draw mode, and returns 1; otherwise 0.
 */

s32 battle_command_start_afterimage(BattleCommandStartAfterimageOwner* owner,
                 SkiesTask* descriptor) {
    BattleCommandStartAfterimageResource* resource = ((BattleCommandStartAfterimageResource *)TASK_SLOT0(descriptor));
    BattleCommandStartAfterimageNested* nested = resource->nested_4C;
    void* owner_value = HOST(owner->value_0C);
    BattleCommandStartAfterimageWrapper* wrapper;
    BattleCommandStartAfterimagePayload* payload;

    if (battle_command_params_apply_to_actor(owner_value, nested) != 0) {
        wrapper = battle_task_node_create_counted(battle_afterimage_command_task);
        arena_allocate_filled(&wrapper->payload_24, 0x100, 0);
        payload = wrapper->payload_24;
        payload->descriptor_00 = GUEST(descriptor);
        payload->owner_value_04 = GUEST(owner_value);
        payload->nested_value_08 = nested->value_154;
        payload->resource_value_10 = resource->value_08;
        payload->vector_3C[0] = resource->vector_34[0];
        payload->vector_3C[1] = resource->vector_34[1];
        payload->vector_3C[2] = resource->vector_34[2];
        payload->flag_4C = resource->flag_44;
    } else {
        return 0;
    }
    return 1;
}

/* --- 0x8008F138: group-5 command handler: start a piece knock-off task (battle_piece_knock_off_task --- */

/*
 * Departure from the decomp: the match entry is a retail resource entry
 * (BattleResourceEntry, battle_resource.h), so its params word (+0x0C) is a guest
 * address. The 0x114-byte payload keeps retail layout, so the owner task and params
 * words (+0x00, +0x04) are stored with GUEST(); +0x08 is the node named by the
 * params' +0x10 index in the owner's node table (ninja_tree_nth_node_preorder, which takes the table
 * as a pointer and returns one: the decomp declares s32 for both, so the prototype
 * here declares pointers and the node is stored with GUEST()), and +0x10 the
 * owner's resource word (a guest address in the retail model reference,
 * battle_object.h). The owner's state stays the battle object's host pointer at
 * +0x50.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * When the params apply to the owner (battle_command_params_apply_to_actor), creates a battle_piece_knock_off_task task with
 * a zeroed 0x114-byte payload holding the owner, the params, the node, the owner's
 * resource word, scale and draw mode, and returns 1; otherwise 0.
 */

s32 battle_command_start_piece_knock_off(BattleCommandStartAfterimageOwner* owner,
                 SkiesTask* descriptor) {
    BattleCommandStartAfterimageResource* resource = ((BattleCommandStartAfterimageResource *)TASK_SLOT0(descriptor));
    BattleCommandStartAfterimageNested* nested = resource->nested_4C;
    BattleCommandStartPieceKnockOffOwnerValue* owner_value = HOST(owner->value_0C);
    BattleCommandStartAfterimageWrapper* wrapper;
    BattleCommandStartAfterimagePayload* payload;

    if (battle_command_params_apply_to_actor(owner_value, nested) != 0) {
        wrapper = battle_task_node_create_counted(battle_piece_knock_off_task);
        arena_allocate_filled(&wrapper->payload_24, 0x114, 0);
        payload = wrapper->payload_24;
        payload->descriptor_00 = GUEST(descriptor);
        payload->owner_value_04 = GUEST(owner_value);
        payload->nested_value_08 = GUEST(ninja_tree_nth_node_preorder(HOST(nested->value_154),
                                                     owner_value->value_10));
        payload->resource_value_10 = resource->value_08;
        payload->vector_3C[0] = resource->vector_34[0];
        payload->vector_3C[1] = resource->vector_34[1];
        payload->vector_3C[2] = resource->vector_34[2];
        payload->flag_4C = resource->flag_44;
    } else {
        return 0;
    }
    return 1;
}

/* --- 0x8008F1F8: group-5 command handler: start a fade-and-hold task (battle_fade_and_hold_task --- */

/*
 * Departure from the decomp: the match entry is a retail resource entry
 * (BattleResourceEntry, battle_resource.h), so its params word (+0x0C) is a guest
 * address; the owner's battle state is the battle object's host pointer at +0x50
 * (battle_object.h), where the decomp reads retail +0x4C. The 0x28-byte payload
 * keeps retail layout, so the owner task and params words (+0x00, +0x04) are stored
 * with GUEST().
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * When the params apply to the owner (battle_command_params_apply_to_actor), creates a battle_fade_and_hold_task task with
 * a zeroed 0x28-byte payload holding the owner and the params, and returns 1;
 * otherwise 0.
 */

int battle_command_start_fade_and_hold(BattleCommandStartFadeAndHoldNode *node, BattleCommandStartFadeAndHoldOwner *owner) {
    void *resource = HOST(node->resource_0C);
    void *state = BATTLE_OBJECT_STATE(owner->state_24);
    BattleCommandStartFadeAndHoldSpawn *spawn;
    BattleCommandStartFadeAndHoldPayload *payload;

    if (battle_command_params_apply_to_actor(resource, state) != 0) {
        spawn = battle_task_node_create_counted(battle_fade_and_hold_task);
        arena_allocate_filled(&spawn->payload_24, 0x28, 0);
        payload = spawn->payload_24;
        payload->owner_00 = GUEST(owner);
        payload->resource_04 = GUEST(resource);
    } else {
        return 0;
    }
    return 1;
}

/* --- 0x8008F288: set the value of a keyed node --- */

/*
 * battle_keyed_node_set_value: set the value of a keyed node.
 *
 * Game: finds the node with the key in list battle_keyed_lists[index] and stores the value at +8.
 * In: list index, key, value.
 * Out: none.
 * Side effects: writes the node.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
void battle_keyed_node_set_value(int index_wide, s32 key, void *value) { s16 index = (s16)index_wide; /* skies: narrowed on entry, as on PowerPC */
    BattleKeyedNodeSetValueNode *node;

    node = battle_keyed_node_find(battle_keyed_lists[index], key);
    node->field_08 = value;
}

/* --- 0x8008F2CC: returns the first node from `node` (not null-checked) whose s16 key equals (s16)key, or null --- */

/* Returns the first node from `node` (not null-checked) whose s16 key
   equals (s16)key, or null. The nine unrolled steps before the self-call
   are retail's bounded recursion unrolling. */
BattleKeyedNodeFindNode *battle_keyed_node_find(BattleKeyedNodeFindNode *node, s32 key_arg) {
    s32 key = (s16)key_arg;

    if (node->key == key) {
        return node;
    }
    node = node->next;
    if (node == 0) {
        return 0;
    }
    if (node->key == key) {
        return node;
    }
    node = node->next;
    if (node == 0) {
        return 0;
    }
    if (node->key == key) {
        return node;
    }
    node = node->next;
    if (node == 0) {
        return 0;
    }
    if (node->key == key) {
        return node;
    }
    node = node->next;
    if (node == 0) {
        return 0;
    }
    if (node->key == key) {
        return node;
    }
    node = node->next;
    if (node == 0) {
        return 0;
    }
    if (node->key == key) {
        return node;
    }
    node = node->next;
    if (node == 0) {
        return 0;
    }
    if (node->key == key) {
        return node;
    }
    node = node->next;
    if (node == 0) {
        return 0;
    }
    if (node->key == key) {
        return node;
    }
    node = node->next;
    if (node == 0) {
        return 0;
    }
    if (node->key == key) {
        return node;
    }
    node = node->next;
    if (node == 0) {
        return 0;
    }
    return battle_keyed_node_find(node, key_arg);
}

/* --- 0x8008F434: last node of a keyed list --- */

/*
 * battle_keyed_list_tail: last node of a keyed list.
 *
 * Game: follows the next links.
 * In: a node.
 * Out: the last node.
 * Side effects: none.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
BattleKeyedListTailNode *battle_keyed_list_tail(BattleKeyedListTailNode *node) {
    if (node->next_04 == 0) {
        return node;
    }
    return battle_keyed_list_tail(node->next_04);
}

/* --- 0x8008F508: remove a keyed node from its list --- */

/*
 * battle_keyed_node_remove: remove a keyed node from its list.
 *
 * Game: unlinks the node; removing the only node clears the head and frees the list's storage.
 * In: list index, key.
 * Out: 1 when removed.
 * Side effects: writes the list; may free.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
s32 battle_keyed_node_remove(int index_wide, s32 key) { s16 index = (s16)index_wide; /* skies: narrowed on entry, as on PowerPC */
    BattleKeyedNodeRemoveNode* node;

    if (((BattleKeyedNodeRemoveNode* *)&battle_keyed_lists)[index] == 0) {
        return 0;
    }
    node = battle_keyed_node_find(((BattleKeyedNodeRemoveNode* *)&battle_keyed_lists)[index], key);
    if (node == 0) {
        return 0;
    }
    if (node->previous_00 == 0) {
        if (node->next_04 == 0) {
            ((BattleKeyedNodeRemoveNode* *)&battle_keyed_lists)[index] = 0;
            arena_free_list0_clone(((void* *)&battle_keyed_list_values)[index]);
            ((void* *)&battle_keyed_list_values)[index] = 0;
        } else {
            ((BattleKeyedNodeRemoveNode* *)&battle_keyed_lists)[index] = node->next_04;
            ((BattleKeyedNodeRemoveNode* *)&battle_keyed_lists)[index]->previous_00 = 0;
        }
    } else {
        node->previous_00->next_04 = node->next_04;
    }
    arena_free_list0_clone(node);
    return 1;
}

/* --- 0x8008F5E0: insert a keyed node into an indexed list --- */

/*
 * Departure from the decomp: the list node {previous, next, value_08, value_0C, key} is a host record
 * private to the battle_keyed_lists lists (battle_keyed_node_find, battle_keyed_node_set_value, battle_keyed_list_tail and
 * battle_keyed_node_remove walk it with the same host view), 0x28 host bytes, so it is allocated
 * at sizeof instead of retail's 0x14, which the host node overran.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes).
 *
 * Inserts a unique keyed node at the tail of list `index` (creating the head and the
 * list's slot table of `slot_count_14` shorts on first use) and records the key in the
 * first free slot. Returns 1 on insertion, 0 for key 0, a duplicate or a failed
 * allocation.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

s32 battle_keyed_node_insert(int index_wide, s32 key) {
    s16 index = (s16)index_wide; /* skies: narrowed on entry, as on PowerPC */
    BattleObject* state = ((BattleObject *)TASK_SLOT0(((SkiesTask* (*)(s8))battle_character_find_by_id_or_first)((s8)index)));
    BattleKeyedNodeInsertNode* node;
    BattleKeyedNodeInsertNode* tail;
    s32 slot;

    if ((s16)key == 0) {
        return 0;
    }

    if (((BattleKeyedNodeInsertNode* *)&battle_keyed_lists)[index] == 0) {
        arena_allocate_filled(&((BattleKeyedNodeInsertNode* *)&battle_keyed_lists)[index], sizeof(BattleKeyedNodeInsertNode), 0);
        if (((BattleKeyedNodeInsertNode* *)&battle_keyed_lists)[index] == 0) {
            return 0;
        }
        arena_allocate_filled(&battle_keyed_list_values[index], state->ref.model_node_count * 2, 0);
        if (battle_keyed_list_values[index] == 0) {
            arena_free_list0_clone(((BattleKeyedNodeInsertNode* *)&battle_keyed_lists)[index]);
            ((BattleKeyedNodeInsertNode* *)&battle_keyed_lists)[index] = 0;
            return 0;
        }
        node = ((BattleKeyedNodeInsertNode* *)&battle_keyed_lists)[index];
    } else {
        if (battle_keyed_node_find(((BattleKeyedNodeInsertNode* *)&battle_keyed_lists)[index], key) != 0) {
            return 0;
        }
        tail = battle_keyed_list_tail(((BattleKeyedNodeInsertNode* *)&battle_keyed_lists)[index]);
        arena_allocate_filled(&tail->next_04, sizeof(BattleKeyedNodeInsertNode), 0);
        if (tail->next_04 == 0) {
            return 0;
        }
        node = tail->next_04;
        node->previous_00 = tail;
    }

    node->key_10 = key;
    node->value_08 = 0;
    for (slot = 0; slot < state->ref.model_node_count; slot++) {
        if (battle_keyed_list_values[index][slot] == 0) {
            battle_keyed_list_values[index][slot] = key;
            break;
        }
    }
    return 1;
}

/* --- 0x8008F75C: empty stub of a debug error screen --- */

/* Empty in retail. Callers pass (message, detail, instruction, value): a
   stripped debug error screen (e.g. the pet/weapon-number error). */
/*
 * debug_error_screen_stub: empty stub of a debug error screen.
 *
 * Game: does nothing; retail callers pass messages such as "pet number error" and "resume with
 *   controller 3's B button".
 * In: four unused arguments.
 * Out: none.
 * Side effects: none.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
void debug_error_screen_stub(void) {
}

/* --- 0x8008F760: link a ship's route object into its owner's chain --- */

#define GROUP(route) ((RouteObjectGroup*)HOST((route)->group_1C8))

#define NEXT(route) ((RouteObject*)HOST((route)->next_1D0))

/*
 * Departure from the decomp: the route object (a 0x270-byte actor payload) keeps its retail layout, so
 * its field record (+0x1C8) and next-object (+0x1D0) slots hold guest addresses
 * (guest.h); so do the record's model list (+0x14), the list's items and its texture
 * list (+0x20) (model_data.h). An item's texture list at +0x08 is {entries, count} in
 * retail words, so the word tested at +0x0C is the 32-bit count, not a pointer at host
 * +0x10. The owner from field_record_spawned_object is a task (host header, slot 0 at host +0x28).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * Route task: links the route object into the chain of the object found by
 * field_record_spawned_object(id) and registers its texture lists (texture_cache_register_list); state 0xFF unlinks it
 * and releases them (texture_cache_release_list). Without an owner tears the task down.
 */

/* Route task: links the route object into the chain of the record found by
   field_record_spawned_object(id) and registers its texture tables; state 0xFF unlinks and
   releases them. */
void battle_ship_link_route_object(RouteTask* task) {
    RouteObject* route;
    SkiesTask* ship;
    RouteModelList* list;
    RouteModelEntry* entry;
    RouteModelHandle* handle;
    RouteObject* cursor;
    GuestPtr next;
    void* model;
    s32 i;

    route = task->route_24;

    switch (task->state_19) {
    case 0:
    case 0xFE:
        ship = field_record_spawned_object(route->ship_id_17C);
        /* No owner record: tear down, state unchanged. */
        if (ship == 0) {
            route_task_release(task);
            break;
        }

        model = HOST(GROUP(route)->model_20);
        if (model != 0) {
            texture_cache_register_list(model);
        }

        list = HOST(GROUP(route)->list_14);
        for (i = 0; i < list->count_00; i++) {
            entry = HOST(list->entries_04[i]);
            if (entry != 0) {
                handle = &entry->model_08;
                if (handle->model_04 != 0) {
                    texture_cache_register_list(handle);
                }
            }
        }

        /* Insert after the owner's head route object. */
        cursor = ((RouteObject *)TASK_SLOT0(ship));
        next = cursor->next_1D0;
        cursor->next_1D0 = GUEST(route);
        route->next_1D0 = next;
        task->state_19 = 0xA;
        break;

    case 0x0A:
        break;

    case 0xFF:
        ship = field_record_spawned_object(route->ship_id_17C);
        if (ship != 0) {
            cursor = ((RouteObject *)TASK_SLOT0(ship));
            while (cursor != 0) {
                if (cursor->next_1D0 == GUEST(route)) {
                    cursor->next_1D0 = route->next_1D0;
                    break;
                }
                cursor = NEXT(cursor);
            }
        }

        model = HOST(GROUP(route)->model_20);
        if (model != 0) {
            texture_cache_release_list(model, 0);
        }

        list = HOST(GROUP(route)->list_14);
        for (i = 0; i < list->count_00; i++) {
            entry = HOST(list->entries_04[i]);
            if (entry != 0) {
                handle = &entry->model_08;
                if (handle->model_04 != 0) {
                    texture_cache_release_list(handle, 0);
                }
            }
        }

        route_task_release(task);
        break;
    }
}

/* --- 0x8008F8FC: first nonzero list word at an index along an object chain --- */

/* Returns the first nonzero word at `index` in the +0x1C lists along the
   route chain (next at +0x1D0), or 0. */
/*
 * route_chain_list_word: first nonzero list word at an index along an object chain.
 *
 * Game: reads word index of the object's list (+0x1C8, +0x1C) and, when it is absent or zero,
 *   tries the next object (+0x1D0).
 * In: the object, index.
 * Out: the word or 0.
 * Side effects: none.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
u32 route_chain_list_word(FieldActor* route, s32 index) {
    RouteChainListWordRouteModelList* list;
    u32 value;

    list = ((RouteChainListWordRouteModelList *)skies_host_address(((RouteChainListWordRouteObjectGroup *)skies_host_address(route->input))->list_1C));
    if (list->count_00 > index) {
        value = list->entries_04[index];
    } else {
        value = 0;
    }

    if (value != 0) {
        return value;
    }

    route = ((FieldActor *)skies_host_address(route->next));
    while (route != 0) {
        list = ((RouteChainListWordRouteModelList *)skies_host_address(((RouteChainListWordRouteObjectGroup *)skies_host_address(route->input))->list_1C));
        if (list->count_00 > index) {
            list = (RouteChainListWordRouteModelList*)((u8*)list + (index * 4));
            value = list->entries_04[0];
        } else {
            value = 0;
        }

        if (value != 0) {
            return value;
        }
        route = ((FieldActor *)skies_host_address(route->next));
    }

    return 0;
}

/* --- 0x8008F980: issues the next id --- */

/* Issues the next id: increments battle_next_id and wraps to 65000 once the
   old value exceeds 65500. */
u32 battle_issue_next_id(void) {
    u32 value = battle_next_id;

    battle_next_id = value + 1;
    if (value > 0xFFDC) {
        battle_next_id = 0xFDE8;
    }
    return battle_next_id;
}

/* --- 0x8008F9A8: resets the battle_issue_next_id id counter to 65000 --- */

/* Resets the battle_issue_next_id id counter to 65000. */
void battle_reset_id_counter(void) {
    (*(int *)&battle_next_id) = 0xFDE8;
}

/* --- 0x8008F9B8: save or free a world map ship's record --- */

/*
 * manship_record_store_or_release: save or free a world map ship's record.
 *
 * Game: finds the ship id in the table of 64; outside scene state 8 copies the live record back
 *   into its slot, in state 8 frees the slot. A missing id reports "Manship Mem Error". Clears
 *   the ship from the registered list.
 * In: the ship.
 * Out: none.
 * Side effects: writes the tables.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
void manship_record_store_or_release(int id_wide, u8 *source)
{ s16 id = (s16)id_wide; /* skies: narrowed on entry, as on PowerPC */
    u16 key;
    s32 index;
    s32 i;
    u8 *record;

    key = id;
    if (main_mode_states.state_18 != 8) {
        index = table_find_fixed_width(manship_records, &key, 0x40, 2);
        if (index == -1) {
            char text[0x34];

            fn_8025CB24(text, manship_store_message, (s32)player_actor->position.x, (s32)player_actor->position.z);
            debug_print_compiled_out(text);
            return;
        }
        record = (u8 *)manship_records + (index * 0x2E + 0x80);
        for (i = 0; i < 0x2E; i++) {
            *record++ = source[manship_record_offsets[i]];
        }
    } else {
        index = table_find_fixed_width(manship_records, &key, 0x40, 2);
        if (index == -1) {
            char text[0x34];

            fn_8025CB24(text, manship_release_message, (s32)player_actor->position.x, (s32)player_actor->position.z);
            debug_print_compiled_out(text);
            return;
        }
        manship_records->ids_00[index] = 0;
        manship_record_count--;
    }
    for (i = 0; i < 0x40; i++) {
        if (manship_record_ships[i] != 0 && manship_record_ships[i]->id_17A == key) {
            manship_record_ships[i] = 0;
            break;
        }
    }
}

/* --- 0x8008FC48: whether the last ship record load made a new record --- */

/* Returns the flag manship_record_load sets to 1 when it allocated a new ship
   record and to 0 when it loaded an existing one. */
/*
 * manship_record_was_new: whether the last ship record load made a new record.
 *
 * Game: returns manship_record_new.
 * In: none.
 * Out: 1 or 0.
 * Side effects: none.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
int manship_record_was_new(void) {
    return manship_record_new;
}

/* --- 0x8008FC50: load a world map ship's record into the live buffer --- */

/*
 * manship_record_load: load a world map ship's record into the live buffer.
 *
 * Game: clears the 0x70-byte live record, registers the ship, and either copies its saved record
 *   in or claims a new slot (setting the "new" flag).
 * In: the ship.
 * Out: none.
 * Side effects: writes the tables.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
u8 *manship_record_load(FieldActor *ship)
{
    s32 i;
    s32 index;
    u16 empty;
    char text[0x34];
    u8 *record;

    for (i = 0; i < 0x70; i++) {
        manship_record_state[i] = 0;
    }
    for (i = 0; i < 0x40; i++) {
        if (manship_record_ships[i] == 0) {
            manship_record_ships[i] = ship;
            break;
        }
    }
    index = table_find_fixed_width(manship_records, &ship->id_17A, 0x40, 2);
    if (index == -1) {
        empty = 0;
        index = table_find_fixed_width(manship_records, &empty, 0x40, 2);
        if (index == -1) {
            fn_8025CB24(text, manship_load_message, (s32)player_actor->position.x, (s32)player_actor->position.z, ship->id_17A);
            debug_print_compiled_out(text);
            return 0;
        }
        manship_records->ids_00[index] = ship->id_17A;
        manship_record_new = 1;
        manship_record_count++;
    } else {
        record = (u8 *)manship_records + (index * 0x2E + 0x80);
        for (i = 0; i < 0x2E; i++) {
            manship_record_state[manship_record_offsets[i]] = *record++;
        }
        manship_record_new = 0;
    }
    manship_record_state[0] = 1;
    return manship_record_state;
}

/* --- 0x8008FFA4: position relative to its world map cell's centre --- */

/*
 * world_position_in_cell: position relative to its world map cell's centre.
 *
 * Game: the world is cells of 2400 from (8400, 7200); subtracts the centre of the cell the
 *   position is in from x and z.
 * In: input, output.
 * Out: none.
 * Side effects: writes the output.
 * Confirmed: read from the decompiled source and the code; not traced in a run
 */
void world_position_in_cell(const Vec3f *input, Vec3f *output)
{
    s32 column;
    s32 row;
    f32 x;
    f32 z;

    column = (s32)((8400.0f - input->x) / 2400.0f);
    row = (s32)((7200.0f - input->z) / 2400.0f);
    x = 8400.0f + ((f32)(s32)(-(2400.0f * (f32)column)) - 1200.0f);
    z = 7200.0f + ((f32)(s32)(-(2400.0f * (f32)row)) - 1200.0f);
    output->x = input->x - x;
    output->y = input->y;
    output->z = input->z - z;
}
