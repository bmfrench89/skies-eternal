/*
 * script_commands: the bulk of the field script's commands: event flags, requests, camera effects..
 */

#include "float_convert.h"
#include "guest.h"
#include "task.h"
#include "pad_record.h"
#include "character_record.h"
#include "game_progress.h"
#include "vec3f.h"
#include "field_script_state.h"
#include "live_camera.h"
#include "field_actor.h"
#include "field_puzzle_message_block.h"

typedef signed char s8;
typedef signed int s32;
typedef unsigned char u8;
typedef unsigned int u32;
typedef float f32;
typedef unsigned short u16;
typedef signed short s16;

typedef struct ParserState {
    u8 pad_00[0x1C];
    GuestPtr cursor_1C;
} ParserState;

typedef struct ScriptCmdLoadPairTableParserState {
    u8 pad_00[0x1C];
    GuestPtr cursor;
} ScriptCmdLoadPairTableParserState;

typedef struct Entry {
    s8 first;
    s8 second;
    u16 duration;
} Entry;

typedef void (*RecordCallback)(u8 *record);

typedef struct ScriptCmdPublishWarpStateState {
    u8 pad00[0x1C];
    GuestPtr cursor1C;
} ScriptCmdPublishWarpStateState;

typedef struct ScriptCmdParentOffState {
    char pad_0[0x1c];
    GuestPtr cursor;
} ScriptCmdParentOffState;

typedef struct ScriptCmdParentOffObj {
    char pad_0[0x24];
    void *field_24;
} ScriptCmdParentOffObj;

typedef struct ScriptCmdSpawnOnActorParams {
    u16 id;
    u16 kind;
    s32 value;
    f32 position[3];
    f32 offset[3];
    /* Matching-only: retail reserves 0x10 more stack bytes after the offsets
     * (frame 0x70); this call site never writes them. */
    f32 reserved[4];
} ScriptCmdSpawnOnActorParams;

typedef struct ScriptCmdSpawnOnActorRecord {
    u8 pad_00[0x24];
    void *actor_24;
} ScriptCmdSpawnOnActorRecord;

typedef struct ScriptCmdSetExploredGridParserState ScriptCmdSetExploredGridParserState;

typedef struct ScriptCmdPartyRestoreMpParserState {
    u8 pad_00[0x1C];
    u32 cursor;
} ScriptCmdPartyRestoreMpParserState;

typedef struct RuntimeState {
    u8 pad_00[0x80];
    u32 channel_flags;
} RuntimeState;

typedef struct ScriptCmdWaitButtonObject {
    u8 pad_00[0x1C];
    s32 state;
    s32 remaining;
} ScriptCmdWaitButtonObject;

typedef struct ScriptCmdWaitButtonState {
    u8 pad_00[0x1C];
    unsigned int cursor /* guest address: u8 * */;
    u8 pad_20[0x10];
    unsigned int object /* guest address: ScriptCmdWaitButtonObject * */;
} ScriptCmdWaitButtonState;

typedef struct RouteTransform {
    f32 values[4];
} RouteTransform;

typedef struct ProgressState {
    u8 pad_C50[0xC50];
    s32 limit;
    s32 current;
    f32 progress;
    u32 enabled;
    u8 color[4];
    f32 phase;
} ProgressState;

typedef struct BattleState {
    u8 pad_0000[0xC50];
    s32 field_0C50;
    s32 field_0C54;
    f32 field_0C58;
    u32 field_0C5C;
    u8 field_0C60[4];
    f32 field_0C64;
} BattleState;

typedef struct ScriptCmdEaYieldState {
    char pad_0[0x1c];
    s32 value;
} ScriptCmdEaYieldState;

typedef struct ScriptCmdRouteTransitionWaitState {
    char pad_0[0x1c];
    u32 cursor;
} ScriptCmdRouteTransitionWaitState;

typedef struct ScriptCmdRequestStreamState {
    char pad_0[0x1C];
    GuestPtr cursor;
} ScriptCmdRequestStreamState;

typedef struct RouteParserState {
    u8 pad_00[0x04];
    u32 field_04;
    u8 pad_08[0x14];
    GuestPtr cursor_1C;
    u8 pad_20[0x10];
    GuestPtr route_handle_30;
} RouteParserState;

typedef struct ScriptCmdRequestFileWaitState {
    char pad_0[0x1c];
    GuestPtr cursor;
    char pad_20[0x10];
    GuestPtr route_handle;
} ScriptCmdRequestFileWaitState;

typedef struct ScriptCmdRequestBattleState {
    u8 pad_00[0x4];
    s32 field_04;
    u8 pad_08[0x14];
    GuestPtr cursor;
} ScriptCmdRequestBattleState;

typedef struct MemberData {
    u8 pad_00[0x10];
    GuestPtr list_10;
} MemberData;

typedef struct Member {
    u8 pad_000[0x1C8];
    GuestPtr data_1C8;
} Member;

typedef struct Record {
    u8 pad_00[0x24];
    Member *member_24;
} Record;

typedef struct Resolved {
    u8 pad_000[0x26C];
    u8 active_26C;
} Resolved;

typedef struct ScriptCmdQueueType9Tag2FlaggedState {
    u32 active;
    u32 index;
    s32 handle;
    GuestPtr object_0C;
    s16 retry_count;
    u16 field_12;
    u32 field_14;
    u32 field_18;
    GuestPtr cursor;
    u32 handle_arg0;
    u32 handle_arg1;
    u32 handle_arg2;
    GuestPtr handle_arg3;
    GuestPtr block;
} ScriptCmdQueueType9Tag2FlaggedState;

typedef struct ScriptCmdQueueType9Tag1FlaggedBlock {
    u32 state;
    u8 pad_04[0x14];
    u16 identifier;
    u8 pad_1A[2];
    u32 identifier_copy;
    u8 pad_20[0x24];
} ScriptCmdQueueType9Tag1FlaggedBlock;

typedef struct ScriptCmdQueueType9Tag1FlaggedState {
    u32 active;
    u32 index;
    s32 handle;
    u8 pad_0C[4];
    s16 retry_count;
    u8 pad_12[0x0A];
    GuestPtr cursor;
    u32 handle_arg0;
    u32 handle_arg1;
    u32 handle_arg2;
    GuestPtr handle_arg3;
    GuestPtr block;
} ScriptCmdQueueType9Tag1FlaggedState;

typedef struct SharedValues {
    u8 pad_0000[0x14B8];
    s32 values[3];
    u8 pad_14C4[7];
    u8 modes[3];
} SharedValues;

typedef struct CameraRecord {
    u8 pad_00[4];
    u32 enabled;
    f32 x0, y0, z0;
    f32 x1, y1;
    f32 z1, x2, y2;
} CameraRecord;

typedef struct TrackKey {
    f32 x0, y0, z0;
    f32 z1, x2, y2;
    u32 duration;
    f32 x1, y1;
} TrackKey;

typedef struct TrackGlobals {
    u8 pad_000[0xC68];
    s32 enabled[7];
    u16 count[8];
    s32 elapsed[7];
    s32 total[7];
    TrackKey keys[7][8];
} TrackGlobals;

typedef struct ParsedValues {
    s32 first;
    s32 second;
    s32 third;
} ParsedValues;

typedef struct ScriptCmdFadeToBlackParserState {
    u8 pad_00[0x1C];
    u32 cursor;
    u8 pad_20[0x10];
    u32 pending;
} ScriptCmdFadeToBlackParserState;

typedef struct ScriptCmdQueueType6Tag27Object {
    u32 state;
    u8 pad_04[0x14];
    u16 identifier;
    u8 pad_1A[2];
    u32 value;
    u8 pad_20[0x24];
} ScriptCmdQueueType6Tag27Object;

typedef struct ScriptCmdQueueType6Tag27State {
    u8 pad_00[8];
    s32 handle;
    u8 pad_0C[4];
    s16 retry_count;
    u8 pad_12[0xA];
    GuestPtr cursor;
    u32 handle_arg0;
    u32 handle_arg1;
    u32 handle_arg2;
    GuestPtr handle_arg3;
    GuestPtr object;
} ScriptCmdQueueType6Tag27State;

typedef struct CommandObject {
    u32 state;
    u8 pad_04[0x14];
    s32 value;
    u32 field_1C;
    u32 field_20;
    u8 pad_24[0x20];
} CommandObject;

typedef struct ScriptCmdQueueType7Tag2ParserState {
    u8 pad_00[0x8];
    s32 handle;
    u8 pad_0C[0x4];
    s16 retry_count;
    u8 pad_12[0xA];
    GuestPtr cursor;
    u32 handle_arg0;
    u32 handle_arg1;
    u32 handle_arg2;
    GuestPtr handle_arg3;
    GuestPtr object;
} ScriptCmdQueueType7Tag2ParserState;

typedef struct ScriptCmdQueueType7Tag4CommandObject {
    u32 state;
    u8 pad_04[0x14];
    s32 value;
    s32 second_value;
    u32 field_20;
    u8 pad_24[0x20];
} ScriptCmdQueueType7Tag4CommandObject;

typedef struct ScriptCmdQueueType7Tag1CommandObject {
    u32 state;
    u8 pad_04[0x14];
    s32 value;
    u32 field_1C;
    s32 third_value;
    u8 pad_24[0x20];
} ScriptCmdQueueType7Tag1CommandObject;

typedef struct ScriptCmdQueueType7Tag0CommandObject {
    u32 state;
    u8 pad_04[0x14];
    s32 value;
    s32 second_value;
    s32 third_value;
    u8 pad_24[0x20];
} ScriptCmdQueueType7Tag0CommandObject;

typedef struct Path {
    u32 count;
    u32 index;
    s32 *durations;
    Vec3f **points;
    Vec3f **pointControls;
    Vec3f **targets;
    Vec3f **targetControls;
    f32 *rolls;
    u8 *modes;
} Path;

typedef struct ScriptCmdCameraPathEasedParserState {
    u8 pad_00[0x10];
    s16 frame;
    u8 pad_12[0x0A];
    GuestPtr cursor;
    u8 pad_20[0x10];
    GuestPtr path;
} ScriptCmdCameraPathEasedParserState;

typedef struct ScriptCmdCameraPathBuildPath {
    u32 nodeCount;
    u32 field_04;
    s32 *durations;
    Vec3f **positions;
    Vec3f **positionControls;
    Vec3f **targets;
    Vec3f **targetControls;
    f32 *values;
} ScriptCmdCameraPathBuildPath;

typedef struct ScriptCmdCameraPathBuildParser {
    u8 pad_00[0x1C];
    GuestPtr cursor;
    u8 pad_20[0x10];
    GuestPtr path;
} ScriptCmdCameraPathBuildParser;

typedef struct ScriptCmdCameraPathFromViewPath {
    u32 count;
    u32 index;
    s32 *durations;
    Vec3f **points;
    Vec3f **pointControls;
    Vec3f **targets;
    Vec3f **targetControls;
    f32 *rolls;
} ScriptCmdCameraPathFromViewPath;

typedef struct ScriptCmdCameraPathTargetsPath {
    u32 count;
    u32 index;
    s32 *durations;
    Vec3f **points;
    Vec3f **pointControls;
    Vec3f **targets;
    Vec3f **targetControls;
} ScriptCmdCameraPathTargetsPath;

typedef struct ScriptCmdCameraFacePointObject {
    s32 count;
    s32 delta_x;
    s32 delta_y;
    s32 delta_z;
    s32 target_x;
    s32 target_y;
    s32 target_z;
} ScriptCmdCameraFacePointObject;

typedef struct ScriptCmdCameraFacePointState {
    u8 pad_00[0x10];
    s16 frame;
    u8 pad_12[0xA];
    unsigned int cursor /* guest address: u8 * */;
    u8 pad_20[0x10];
    unsigned int object /* guest address: ScriptCmdCameraFacePointObject * */;
} ScriptCmdCameraFacePointState;

typedef struct Interpolation {
    u32 field_00;
    u8 pad_04[0x14];
    u32 duration_18;
    f32 scalar_1C;
    u32 frame_20;
    f32 base_x_24;
    f32 base_y_28;
    f32 base_z_2C;
    u8 pad_30[0x14];
} Interpolation;

typedef struct State {
    u8 pad_00[0x1C];
    GuestPtr cursor_1C;
    u8 pad_20[0x10];
    GuestPtr interpolation_30;
} State;

typedef struct ScalarInput {
    f32 pad_00[2];
    f32 scalar_08;
} ScalarInput;

typedef struct ScriptCmdCameraEffectEndParserState {
    u8 pad_00[4];
    u32 field_04;
    u8 pad_08[0x14];
    GuestPtr cursor_1C;
    u32 field_20;
} ScriptCmdCameraEffectEndParserState;

typedef struct RouteRuntime {
    u8 pad_00[0x88];
    u32 flags_88;
} RouteRuntime;

typedef struct ScriptCmdCameraEffect3DelayedCommandObject {
    f32 first;
    f32 second;
    f32 third;
    f32 fourth;
    f32 fifth;
    f32 sixth;
    f32 seventh;
    f32 eighth;
    s32 value;
} ScriptCmdCameraEffect3DelayedCommandObject;

typedef struct ScriptCmdCameraEffect3DelayedParserState {
    u8 pad_00[0x4];
    u32 field_04;
    u8 pad_08[0x14];
    unsigned int cursor_1C /* guest address: u8 * */;
    u32 counter_20;
    u8 pad_24[0xC];
    unsigned int object_30 /* guest address: ScriptCmdCameraEffect3DelayedCommandObject * */;
} ScriptCmdCameraEffect3DelayedParserState;

typedef struct ScriptCmdCameraPoseFromLiveSnapshot {
    f32 first;
    f32 second;
    f32 third;
    s32 fourth;
    s32 fifth;
    s32 sixth;
} ScriptCmdCameraPoseFromLiveSnapshot;

typedef struct ScriptCmdCameraPoseFromLiveSourceState {
    u8 unknown_00[0x10];
    ScriptCmdCameraPoseFromLiveSnapshot snapshot;
} ScriptCmdCameraPoseFromLiveSourceState;

typedef struct ScriptCmdCameraPoseFromLiveGlobalState {
    u8 unknown_0000[0x18FC];
    ScriptCmdCameraPoseFromLiveSnapshot snapshot;
} ScriptCmdCameraPoseFromLiveGlobalState;

typedef struct RelativeRecord {
    u32 pad_0;
    u32 offset_4;
} RelativeRecord;

typedef struct ScriptCmdStartObjectDoneRelativeRecord {
    u32 pad_0;
    u32 offset;
} ScriptCmdStartObjectDoneRelativeRecord;

typedef struct ResourceSlotsPostCreateInput {
    u32 field_00;
    u32 field_04;
    u32 field_08;
    u32 field_0C;
    u32 field_10;
} ResourceSlotsPostCreateInput;

typedef struct ResourceSlotsPostCreateRecord {
    s32 active;
    u32 field_04;
    u32 field_08;
    GuestPtr object;
    u16 field_10;
    u16 field_12;
    u32 field_14;
    u32 field_18;
    GuestPtr cursor_1C;
    u32 field_20;
    u32 field_24;
    u32 field_28;
    u32 field_2C;
    u32 field_30;
} ResourceSlotsPostCreateRecord;

typedef struct ResourceSlotsPostCreateGlobal {
    u32 fields_00[6];
    struct {
        s32 active;
        u32 field_04;
    } entries[0x100];
} ResourceSlotsPostCreateGlobal;

typedef struct ScriptCmdCreateObjectsTag0fObject {
    u32 state;
    u8 pad_04[0x14];
    u16 identifier;
    u8 pad_1A[2];
    u32 value;
} ScriptCmdCreateObjectsTag0fObject;

typedef struct ScriptCmdCreateObjectsTag0fInput {
    u32 first_identifier;
    f32 value;
    u32 count;
} ScriptCmdCreateObjectsTag0fInput;

typedef struct ScriptCmdCreateObjectsTag0fState {
    s32 active;
    u8 pad_04[4];
    s32 handle;
    u8 pad_0C[4];
    s16 retry_count;
    u8 pad_12[0xA];
    GuestPtr cursor;
    u32 handle_arg0;
    u32 handle_arg1;
    u32 handle_arg2;
    GuestPtr handle_arg3;
    GuestPtr object;
} ScriptCmdCreateObjectsTag0fState;

typedef struct ScriptCmdCreateEventObjectObject {
    u32 state;
    u8 pad_04[0x14];
    u16 identifier;
    u8 pad_1A[0x2A];
} ScriptCmdCreateEventObjectObject;

typedef struct ScriptCmdCreateEventObjectState {
    u8 pad_00[8];
    s32 handle;
    GuestPtr object_0C;
    s16 retry_count;
    u8 pad_12[0xA];
    GuestPtr cursor;
    u32 type;
    u32 identifier;
    u32 tagged_id;
    GuestPtr object_2C;
    GuestPtr object_30;
} ScriptCmdCreateEventObjectState;

typedef struct ScriptCmdCreateEventObjectGlobalEntry {
    s32 active;
    u32 identifier;
} ScriptCmdCreateEventObjectGlobalEntry;

typedef struct ScriptCmdCreateEventObjectGlobal {
    u8 pad_00[0x18];
    ScriptCmdCreateEventObjectGlobalEntry entries[0x100];
} ScriptCmdCreateEventObjectGlobal;

typedef struct ScriptCmdPostObjectTag1bObject {
    u32 state;
    u8 pad_04[0x14];
    u16 first_identifier;
    u16 second_identifier;
    f32 first_value;
    f32 second_value;
    f32 third_value;
} ScriptCmdPostObjectTag1bObject;

typedef struct ScriptCmdPostObjectTag08Object {
    u32 state;
    u8 pad_04[0x14];
    u16 identifier;
    u8 pad_1A[2];
    f32 value;
} ScriptCmdPostObjectTag08Object;

typedef struct ScriptCmdPostObjectTag05Object {
    u32 state;
    u8 pad_04[0x14];
    u16 identifier;
    u8 pad_1A[2];
    f32 first_value;
    f32 second_value;
    f32 third_value;
    f32 fourth_value;
    f32 fifth_value;
    f32 sixth_value;
    u32 final_value;
} ScriptCmdPostObjectTag05Object;

typedef struct ScriptCmdPostObjectTag03Object {
    u32 state;
    u8 pad_04[0x14];
    u16 value;
    u8 pad_1A[2];
    u32 value_1C;
    u8 pad_20[0x24];
} ScriptCmdPostObjectTag03Object;

typedef struct ScriptCmdPostObjectTag11Object {
    u32 state;
    u8 pad_04[0x14];
    u16 identifier;
    u8 pad_1A[2];
    u32 slot;
} ScriptCmdPostObjectTag11Object;

typedef struct ScriptCmdCreateSlotObjectGlobal {
    u32 fields_00[6];
    struct {
        u32 state;
        u32 field_04;
    } entries[0x100];
} ScriptCmdCreateSlotObjectGlobal;

typedef struct ScriptCmdChangePartsObject {
    u32 state;
    u8 pad_04[0x14];
    u16 identifier;
    u8 pad_1A[2];
    u32 value_1C;
    u32 value_20;
} ScriptCmdChangePartsObject;

typedef struct ScriptCmdCreateObjectsTag1dInput {
    u32 field_00;
    f32 field_04;
    u32 field_08;
    u32 field_0C;
    u32 field_10;
} ScriptCmdCreateObjectsTag1dInput;

typedef struct ScriptCmdCreateObjectsTag1dObject {
    u32 state;
    u8 pad_04[0x14];
    u16 identifier;
    u8 pad_1A[2];
    u32 field_1C;
} ScriptCmdCreateObjectsTag1dObject;

typedef struct ScriptCmdCreateObjectsTag1dRecord {
    s32 active;
    u32 field_04;
    s32 field_08;
    GuestPtr object_0C;
    s16 field_10;
    u16 field_12;
    u32 field_14;
    u32 field_18;
    GuestPtr cursor_1C;
    u32 handle_arg0;
    u32 handle_arg1;
    u32 handle_arg2;
    GuestPtr handle_arg3;
    GuestPtr object;
} ScriptCmdCreateObjectsTag1dRecord;

typedef struct ScriptCmdPostObjectTag22Object {
    u32 state;
    u8 pad_04[0x14];
    u16 identifier;
    u8 pad_1A[2];
    u32 first_value;
    f32 second_value;
    f32 third_value;
    f32 fourth_value;
    u8 pad_2C[0xC];
    u32 fifth_value;
    u32 sixth_value;
} ScriptCmdPostObjectTag22Object;

typedef struct ScriptCmdPostObjectTag2aObject {
    u32 state;
    u8 pad_04[0x14];
    u16 identifier;
    u8 pad_1A[2];
    s32 first_value;
    u8 pad_20[4];
    f32 second_value;
} ScriptCmdPostObjectTag2aObject;

typedef struct ScriptCmdPostObjectTag29Object {
    u32 state;
    u8 pad_04[0x14];
    u16 identifier;
    u16 secondary_identifier;
    f32 first_value;
    f32 second_value;
    f32 third_value;
    u32 final_value;
} ScriptCmdPostObjectTag29Object;

typedef struct ScriptCmdPostObjectTag23Object {
    u32 state;
    u8 pad_04[0x14];
    u16 identifier;
    u8 pad_1A[2];
    f32 first_value;
    f32 second_value;
    f32 third_value;
    u32 final_value;
} ScriptCmdPostObjectTag23Object;

typedef struct ScriptCmdVariable12FromQueryParserState {
    u8 pad_00[0x1C];
    GuestPtr cursor_1c;
} ScriptCmdVariable12FromQueryParserState;

typedef struct ScriptCmdMessagePayloadBlock {
    u32 field_00;
    s32 value_04;
    s32 value_08;
    GuestPtr payload_0C;
} ScriptCmdMessagePayloadBlock;

typedef struct ScriptCmdMessagePayloadParsedValues {
    s32 first;
    s32 second;
} ScriptCmdMessagePayloadParsedValues;

typedef struct ScriptCmdMessagePayloadState {
    char pad_00[0x8];
    s32 field_08;
    char pad_0C[0x4];
    s16 count_10;
    char pad_12[0xA];
    GuestPtr cursor_1C;
    u32 field_20;
    u32 field_24;
    u32 field_28;
    GuestPtr field_2C;
    GuestPtr block_30;
} ScriptCmdMessagePayloadState;

typedef struct ScriptCmdMessageOffsetBlock {
    u32 state_00;
    u32 field_04;
    u32 value_08;
    GuestPtr payload_0C;
} ScriptCmdMessageOffsetBlock;

typedef struct ScriptCmdMessageOffsetState {
    u8 pad_00[0x8];
    s32 field_08;
    u8 pad_0C[0x4];
    s16 count_10;
    u8 pad_12[0xA];
    GuestPtr cursor_1C;
    u32 field_20;
    u32 field_24;
    u32 field_28;
    GuestPtr field_2C;
    GuestPtr block_30;
} ScriptCmdMessageOffsetState;

typedef struct ScriptCmdPrintMesBlock {
    u32 field_00;
    s32 value_04;
    GuestPtr payload_08;
} ScriptCmdPrintMesBlock;

typedef struct ScriptCmdPrintTextBlock {
    u32 field_00;
    char pad_04[0x4];
    GuestPtr payload_08;
} ScriptCmdPrintTextBlock;

_Static_assert(sizeof(ParserState) == 0x20, "the task record cursor is at +0x1C");
_Static_assert(sizeof(ScriptCmdLoadPairTableParserState) == 0x20, "the task record cursor is at +0x1C");
_Static_assert(sizeof(ScriptCmdPublishWarpStateState) == 0x20, "the task record cursor is at +0x1C");
_Static_assert(sizeof(ScriptCmdParentOffState) == 0x20, "the task record cursor is at +0x1C");
_Static_assert(sizeof(ProgressState) == 0xC68, "the phase is field_script_state+0xC64");
_Static_assert(sizeof(BattleState) == 0xC68, "the phase is field_script_state+0xC64");
_Static_assert(sizeof(ScriptCmdRequestStreamState) == 0x20, "the task record cursor is at +0x1C");
_Static_assert(sizeof(RouteParserState) == 0x34, "a task record is 0x34 bytes");
_Static_assert(sizeof(ScriptCmdRequestFileWaitState) == 0x34, "a task record is 0x34 bytes");
_Static_assert(sizeof(ScriptCmdRequestBattleState) == 0x20, "the task record cursor is at +0x1C");
_Static_assert(__builtin_offsetof(MemberData, list_10) == 0x10, "record parameter list is retail +0x10");
_Static_assert(__builtin_offsetof(Member, data_1C8) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(sizeof(Member) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(Record, member_24) == 0x28, "task slot 0 is at host +0x28 (task.h)");
_Static_assert(__builtin_offsetof(Resolved, active_26C) == 0x26C, "actor busy byte is retail +0x26C");
_Static_assert(sizeof(Resolved) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(sizeof(ScriptCmdQueueType9Tag2FlaggedState) == 0x34, "a task record is 0x34 bytes");
_Static_assert(sizeof(ScriptCmdQueueType9Tag1FlaggedState) == 0x34, "a task record is 0x34 bytes");
_Static_assert(sizeof(ScriptCmdQueueType6Tag27State) == 0x34, "a task record is 0x34 bytes");
_Static_assert(sizeof(ScriptCmdQueueType7Tag2ParserState) == 0x34, "a task record is 0x34 bytes");
_Static_assert(sizeof(ScriptCmdCameraPathEasedParserState) == 0x34, "a task record is 0x34 bytes");
_Static_assert(sizeof(ScriptCmdCameraPathBuildParser) == 0x34, "a task record is 0x34 bytes");
_Static_assert(sizeof(State) == 0x34, "a task record is 0x34 bytes");
_Static_assert(sizeof(ScriptCmdCameraEffectEndParserState) == 0x24, "the record fields end at +0x24");
_Static_assert(__builtin_offsetof(ScriptCmdCameraPoseFromLiveSourceState, snapshot) == 0x10, "live_camera's pose is retail +0x10");
_Static_assert(sizeof(ResourceSlotsPostCreateRecord) == 0x34, "a task record is 0x34 bytes");
_Static_assert(sizeof(ScriptCmdCreateObjectsTag0fState) == 0x34, "a task record is 0x34 bytes");
_Static_assert(sizeof(ScriptCmdCreateEventObjectState) == 0x34, "a task record is 0x34 bytes");
_Static_assert(sizeof(ScriptCmdCreateObjectsTag1dRecord) == 0x34, "a task record is 0x34 bytes");
_Static_assert(sizeof(ScriptCmdVariable12FromQueryParserState) == 0x20, "the task record cursor is at +0x1C");
_Static_assert(sizeof(ScriptCmdMessagePayloadBlock) == 0x10, "the posted block is 0x10 bytes");
_Static_assert(sizeof(ScriptCmdMessagePayloadState) == 0x34, "a task record is 0x34 bytes");
_Static_assert(sizeof(ScriptCmdMessageOffsetBlock) == 0x10, "the posted block is 0x10 bytes");
_Static_assert(sizeof(ScriptCmdMessageOffsetState) == 0x34, "a task record is 0x34 bytes");
_Static_assert(sizeof(ScriptCmdPrintMesBlock) == 0xC, "the posted block is 0xC bytes");
_Static_assert(sizeof(ScriptCmdPrintTextBlock) == 0xC, "the posted block is 0xC bytes");

extern ResourceSlotsPostCreateInput script_print_command_template;
extern ResourceSlotsPostCreateInput script_create_command_template;
extern ResourceSlotsPostCreateInput resource_slots_command_template;
extern char script_cmd_parent_off_message[];
extern char script_cmd_spawn_on_actor_message[];
extern char script_cmd_wait_button_message[];
extern char script_cmd_delete_bg_stub_message[];
extern char script_cmd_insert_bg_stub_message[];
extern char script_cmd_kill_stub_message[];
extern char script_cmd_queue_type9_tag2_message1[];
extern char script_cmd_queue_type9_tag2_message2[];
extern char script_cmd_queue_type6_tag27_message1[];
extern char script_cmd_queue_type6_tag27_message2[];
extern char script_cmd_queue_type7_tag2_message1[];
extern char script_cmd_queue_type7_tag2_message2[];
extern char script_cmd_queue_type7_tag5_message1[];
extern char script_cmd_queue_type7_tag5_message2[];
extern char script_cmd_queue_type7_tag3_message1[];
extern char script_cmd_queue_type7_tag3_message2[];
extern char script_cmd_queue_type7_tag4_message1[];
extern char script_cmd_queue_type7_tag4_message2[];
extern char script_cmd_queue_type7_tag1_message1[];
extern char script_cmd_queue_type7_tag1_message2[];
extern char script_cmd_queue_type7_tag0_message1[];
extern char script_cmd_queue_type7_tag0_message2[];
extern char script_cmd_camera_path_eased_message[];
extern char script_cmd_camera_path_build_message[];
extern char script_cmd_camera_path_from_view_message[];
extern char script_cmd_camera_path_targets_message[];
extern char script_cmd_camera_pull_back_message[];
extern char script_cmd_create_objects_tag0f_message1[];
extern char script_cmd_create_objects_tag0f_message2[];
extern char script_cmd_create_event_object_message1[];
extern char script_cmd_create_event_object_message2[];
extern char script_cmd_post_object_tag1b_message1[];
extern char script_cmd_post_object_tag1b_message2[];
extern char script_cmd_post_object_tag08_message1[];
extern char script_cmd_post_object_tag08_message2[];
extern char script_cmd_post_object_tag05_message1[];
extern char script_cmd_post_object_tag05_message2[];
extern char script_cmd_post_object_tag04_message1[];
extern char script_cmd_post_object_tag04_message2[];
extern char script_cmd_post_object_tag2d_message1[];
extern char script_cmd_post_object_tag2d_message2[];
extern char script_cmd_post_object_tag03_message1[];
extern char script_cmd_post_object_tag03_message2[];
extern char script_cmd_post_object_tag11_message1[];
extern char script_cmd_post_object_tag11_message2[];
extern char script_cmd_create_slot_object_message[];
extern char script_cmd_change_parts_message1[];
extern char script_cmd_change_parts_message2[];
extern char script_cmd_text_change_message1[];
extern char script_cmd_text_change_message2[];
extern char script_cmd_cwait_message1[];
extern char script_cmd_cwait_message2[];
extern char script_cmd_create_objects_tag1e_message1[];
extern char script_cmd_create_objects_tag1e_message2[];
extern char script_cmd_create_objects_tag1d_message1[];
extern char script_cmd_create_objects_tag1d_message2[];
extern char script_cmd_post_object_tag22_message1[];
extern char script_cmd_post_object_tag22_message2[];
extern char script_cmd_post_object_tag2a_message1[];
extern char script_cmd_post_object_tag2a_message2[];
extern char script_cmd_post_object_tag29_message1[];
extern char script_cmd_post_object_tag29_message2[];
extern char script_cmd_post_object_tag23_message1[];
extern char script_cmd_post_object_tag23_message2[];
extern char script_cmd_post_object_tag2c_message1[];
extern char script_cmd_post_object_tag2c_message2[];
extern char script_cmd_post_object_tag2b_message[];
extern char script_cmd_message_offset_message1[];
extern char script_cmd_message_offset_message2[];
extern char script_cmd_print_text_message[];
extern ScalarInput script_camera_pull_back_vector;
extern u8 party_derived_stats[];
extern FieldScriptState field_script_state;
extern f32 scene_lights[];
extern RuntimeState event_flag_bits;
extern LiveCamera live_camera;
extern s32 save_requested;
extern s32 shop_screen_open;
extern s32 field_left_for_stage;
extern s32 screen_fading;
extern f32 fade_level;
extern f32 fade_steps;
extern s32 fade_toward_black;
extern void *task_layer1;

extern int __cntlzw(u32 value);
extern void camera_request_set_opt1000_byte(s8 value);
extern void camera_request_set_opt1000_value_scalars(u16 value, f32 scalar0, f32 scalar1);
extern void camera_request_set_opt1000_value_scalar(u16 value, f32 scalar);
extern void camera_request_set_opt2000_values_scalar(u16 identifier, int enabled, f32 rate);
extern void camera_request_set_opt1000_values_scalar(u16 identifier, int value, f32 rate);
extern void camera_request_set_scalar50(f32 scalar);
extern void camera_request_set_scalar4c(f32 scalar);
extern void camera_request_set_angle(s16 value);
extern void camera_request_set_value58(u16 value);
extern void camera_request_set_value62(s16 value);
extern void camera_request_set_scalars54_5c(f32 scalar0, f32 scalar1);
extern void camera_request_set_limit(f32 scalar);
extern void camera_request_set_scalar54(f32 scalar);
extern void camera_request_set_words34(s32 value0, s32 value1, s32 value2);
extern void camera_request_set_vector28(f32 scalar0, f32 scalar1, f32 scalar2);
extern void camera_request_set_vector1c(f32 scalar0, f32 scalar1, f32 scalar2);
extern void camera_request_set_vector10(f32 scalar0, f32 scalar1, f32 scalar2);
extern void camera_request_set_eye(f32 scalar0, f32 scalar1, f32 scalar2);
extern void camera_view_request_start(u8 value);
extern void camera_request_set_kind15(void);
extern void camera_request_flag2_set(s8 enabled);
extern void camera_request_set_flag0(s8 enabled);
extern s32 camera_kind_current(void);
extern void camera_selector_set_idle(u32 flags);
extern void encounter_request_battle(s32 value0, s32 value1, s32 value2, s32 value3);
extern void world_map_warp_to_position(f32 x, f32 y, f32 z);
extern s32 field_message_post(u32 field0, u32 field4, u32 field8, u32 fieldC);
extern void fade_layer_range_set(f32 first, f32 second);
extern void fade_layer_tween_start(s32 count, f32 first, f32 second);
extern void fade_layer_colour_tween_start(u32 packed, s32 count);
extern void fade_layer_set_target_id(u16 value);
extern void fade_layer_set_enabled(s32 enabled);
extern void fade_layer_set_level(s32 enabled);
extern void fade_layer_set_mode(int value);
extern void party_member_leave_with_equipment(s32 value);
extern void party_member_leave(s32 value);
extern void party_member_join(s32 value);
extern void route_transition_request(u32 value);
extern void saved_pose_apply(u8 *cursor);
extern void field_mode_request_leave_flagged(u8 *cursor);
extern void warp_request_default_stage(u8 *cursor);
extern void warp_request_stage_unparsed(void *object);
extern s32 named_file_take_if_loaded(void *route_handle);
extern void field_data_unload_base_name(void *value);
extern void *named_file_request(char *route);
extern ScriptCmdParentOffObj *field_index_spawned_object(s32 id);
extern void player_change_post(s32 value);
extern s32 player_action_class(void);
extern void route_command_publish_kind1(s32 value, f32 first, f32 second, f32 third, f32 fourth);
extern void route_command_publish_kind2(s32 value, f32 first, f32 second, f32 third, f32 fourth, f32 fifth, f32 sixth);
extern FieldActor *actor_script_target(void *route);
extern u8 *actor_find_by_id(u16 identifier);
extern s32 actor_has_script_target(FieldActor *object);
extern void pose_link_end(void *arg);
extern void pose_link_start(void *root, u32 id, s32 value, f32 *position, s32 *scaled);
extern void world_map_set_explored_grid(s32 value);
extern void menu_root_create_mode1(void *owner, s32 value, u8 mode);
extern void menu_root_create_mode0(void *owner, s32 value);
extern void fade_clear_now(void);
extern void fade_set_black_now(void);
extern void scene_light_set_numbered(s32 track, s32 identifier, f32 x0, f32 y0, f32 z0, f32 x1, f32 y1, f32 z1, f32 x2, f32 y2);
extern void scene_light_set_directional(s32 identifier, f32 first, f32 second, f32 third, f32 fourth, f32 fifth, f32 sixth);
extern void scene_light_set_colour(s32 identifier, f32 first, f32 second, f32 third);
extern void scene_light_set_point(s32 identifier, f32 first, f32 second, f32 third, f32 fourth, f32 fifth, f32 sixth, f32 seventh, f32 eighth);
extern void debug_print_compiled_out(char *format, ...);
extern void arena_free_list0(void *block);
extern void *arena_allocate_counted_list0(s32 kind, u32 size);
extern void deferred_publish_four_floats(RouteTransform *transform);
extern void actor_draw_set_state_word(s32 value);
extern void save_data_sum_category(void);
extern void party_swap_with_stored_copy(void);
extern s32 party_member_has_learned(u8 *member, s8 skill);
extern s32 inventory_owned_count(s32 value);
extern f32 script_eval_expression(u8 **cursor);
extern s16 script_slot_find_by_id(int identifier);
extern void script_camera_path_free(void);
extern void script_set_variable15(s32 value);
extern u32 script_unlock_choice_highest(void);
extern s32 script_task_queue_tag0d(u32 identifier);
extern void script_prerequisite_queue(u16 identifier);
extern ScriptCmdCreateEventObjectObject *script_object_post_tag0d(ScriptCmdCreateEventObjectState *state, u32 identifier);
extern ScriptCmdPostObjectTag11Object *script_slot_object_post(ScriptCmdQueueType6Tag27State *state, u32 identifier);
extern void script_tasks_destroy_bulk(void *cursor);
extern void script_tasks_destroy_kind(u32 identifier, s32 kind);
extern int script_task_record_insert(ResourceSlotsPostCreateRecord *record);
extern void script_command_post_object(ScriptCmdQueueType9Tag2FlaggedState *state, s32 type, s32 identifier, s32 tag, s32 instance, FieldPuzzleMessageBlock *block);
extern void script_command_post_object_unlinked(ScriptCmdQueueType7Tag2ParserState *state, s32 type, s32 value, s32 tag, s16 instance, CommandObject *object);
extern u32 rumble_default_channel(void);
extern f32 easing_ratio(f32 value, f32 duration, s32 mode);
extern void bezier_cubic_evaluate(f32 time, f32 duration, const Vec3f *a, const Vec3f *b, const Vec3f *c, const Vec3f *d, Vec3f *out);
extern void bezier_handles_from_points(s32 count, Vec3f **points, Vec3f **controls);
extern void points_to_rotation(Vec3f *first, Vec3f *second, s32 *angles);
extern void vector_rotate_by_angles(const void *input, void *output, s32 x, s32 y, s32 z);
extern void point_back_along_rotation(Vec3f *input, s32 *rotation, Vec3f *output, f32 scale);
extern void audio_stream_start_request(s32 value);
extern void audio_stream_request_by_name(s32 value, u8 *target);
extern void collision_resource_select_entry(u32 first, u16 second, s16 third);
extern void camera_ease_field_of_view(s32 count, f32 value);
extern s32 game_rand(void);
extern f32 render_math_angle_function(s32 angle);
extern void *memcpy(void *dst, const void *src, u32 n);
extern u32 strlen(u8 *str);

s32 script_cmd_flag_from_skill(u32 flags, ParserState *state);
s32 script_cmd_post_type2_request(u32 flags, ParserState *state);
s32 script_cmd_load_pair_table(u32 flags, ScriptCmdLoadPairTableParserState *state);
s32 script_cmd_run_entity_callbacks(u32 flags, ScriptCmdLoadPairTableParserState *state);
int script_cmd_publish_warp_state(u32 active, ScriptCmdPublishWarpStateState *state);
s32 script_cmd_parent_off(u32 flags, ScriptCmdParentOffState *state);
s32 script_cmd_spawn_on_actor(u32 flags, ScriptCmdLoadPairTableParserState *state);
s32 script_cmd_set_explored_grid(u32 flags, ScriptCmdSetExploredGridParserState* state);
s32 script_cmd_party_restore_mp(int flags_wide, ScriptCmdPartyRestoreMpParserState *state);
s32 script_cmd_party_restore_hp(int flags_wide, ScriptCmdPartyRestoreMpParserState *state);
int script_cmd_ship_restore_hp(u32 flags, u8 *object);
s32 script_cmd_wait_button(u32 flags, ScriptCmdWaitButtonState *state);
s32 script_cmd_skip_operand(u32 flags, ParserState *state);
s32 script_cmd_owner_value_mode(u32 flags, ScriptCmdLoadPairTableParserState *state);
s32 script_cmd_owner_value(u32 flags, ScriptCmdLoadPairTableParserState *state);
s32 script_cmd_battle_route_transform(u32 flags, ParserState *state);
s32 script_cmd_set_actor_draw_state(int flags_wide, ScriptCmdLoadPairTableParserState *state);
s32 script_cmd_get_item_count(int flags_wide, ScriptCmdLoadPairTableParserState *state);
s32 script_cmd_copy_actor_transform(int flags_wide, ScriptCmdLoadPairTableParserState *state);
s32 script_cmd_random_to_variable(u32 flags, ScriptCmdLoadPairTableParserState *state);
s32 script_cmd_fade_colour_in(u32 flags, ScriptCmdLoadPairTableParserState *state);
s32 script_cmd_fade_colour_out(u32 flags, ScriptCmdLoadPairTableParserState *state);
s32 script_cmd_fade_grey_in(int flags_wide, ScriptCmdLoadPairTableParserState *state);
s32 script_cmd_fade_grey_out(u32 flags, ParserState *state);
int script_cmd_party_merge_saved(u32 active, ParserState* state);
int script_cmd_party_restore(u32 active, ParserState* state);
s32 script_cmd_party_remove_e3(u32 flags, ParserState* state);
s32 script_cmd_party_remove(u32 flags, ParserState* state);
s32 script_cmd_party_add(u32 flags, ParserState* state);
int script_cmd_apply_route_snapshot(u32 active, ScriptCmdPublishWarpStateState *state);
s32 script_cmd_ea_yield(u32 flags, ScriptCmdEaYieldState *state);
s32 script_cmd_route_transition_wait(u32 flags, ScriptCmdRouteTransitionWaitState *state);
int script_cmd_2c_stub(void);
s32 script_cmd_audio_stream_start(u32 flags, ScriptCmdParentOffState *state);
s32 script_cmd_request_stream(u32 flags, ScriptCmdRequestStreamState *state);
int script_cmd_delete_bg_stub(void);
int script_cmd_insert_bg_stub(void);
int script_cmd_default_warp_load(u32 active, ScriptCmdPublishWarpStateState *state);
s32 script_cmd_collision_select_entry(u32 flags, u8 *state);
s32 script_cmd_wait_file(u32 flags, RouteParserState *state);
int script_cmd_release_file(u32 flags, ScriptCmdLoadPairTableParserState *stream);
s32 script_cmd_request_file_wait(u32 flags, ScriptCmdRequestFileWaitState *state);
int script_cmd_kill_stub(void);
s32 script_cmd_request_battle(u32 flags, ScriptCmdRequestBattleState *state);
s32 script_cmd_set_member_value(u32 flags, ScriptCmdLoadPairTableParserState *state);
s32 script_cmd_activate_members(u32 flags, ScriptCmdLoadPairTableParserState *state);
s32 script_notify_record_actors(u32 flags, ScriptCmdLoadPairTableParserState *state);
s32 script_cmd_queue_type9_tag2_flagged(u32 flags, ScriptCmdQueueType9Tag2FlaggedState *state);
s32 script_cmd_queue_type9_tag1_flagged(u32 flags, ScriptCmdQueueType9Tag1FlaggedState *state);
s32 script_cmd_queue_type9_tag2(u32 flags, ScriptCmdQueueType9Tag2FlaggedState *state);
s32 script_cmd_queue_type9_tag1(u32 flags, ScriptCmdQueueType9Tag1FlaggedState *state);
s32 script_cmd_fog_fade_value(u32 flags, ScriptCmdSetExploredGridParserState* state);
s32 script_cmd_fade_layer_level(u32 flags, ScriptCmdLoadPairTableParserState *state);
s32 script_cmd_fade_layer_enabled(u32 flags, ScriptCmdLoadPairTableParserState *state);
s32 script_cmd_set_indexed_value_mode(u32 flags, ScriptCmdLoadPairTableParserState *state);
s32 script_cmd_first_pair_value(u32 flags, ScriptCmdLoadPairTableParserState *state);
s32 script_cmd_second_pair_value(u32 flags, ScriptCmdLoadPairTableParserState *state);
s16 script_cmd_camera_track_select(u32 flags, ScriptCmdLoadPairTableParserState *state);
s32 script_cmd_camera_track2(u32 flags, ScriptCmdLoadPairTableParserState *state);
s32 script_cmd_camera_track1(u32 flags, ScriptCmdLoadPairTableParserState *state);
s32 script_cmd_camera_track0(u32 flags, ScriptCmdLoadPairTableParserState *state);
s32 script_cmd_camera_record_set(u32 flags, ScriptCmdLoadPairTableParserState *state);
s32 script_cmd_camera_track2_set(u32 flags, ScriptCmdLoadPairTableParserState *state);
s32 script_cmd_camera_track1_set(u32 flags, ScriptCmdLoadPairTableParserState *state);
s32 script_cmd_camera_track0_set(u32 flags, ScriptCmdLoadPairTableParserState *state);
int script_cmd_fade_mode_off(u32 flags, ParserState* state);
s32 script_cmd_fade_mode_on(u32 flags, ParserState *state);
s32 script_cmd_fade_layer_colour_and_level(u32 flags, u8 *state);
s32 script_cmd_set_actors_value(u32 flags, ScriptCmdLoadPairTableParserState *state);
s32 script_cmd_fade_to_black(int flags_wide, ScriptCmdFadeToBlackParserState *state);
extern void skies_quick_door_command(int command);
extern void skies_event_ask(const char *text);   /* skies: --trace-events (src/devtools/events.c) */
extern void skies_event_answer(int answer);
extern void skies_event_battle(int a, int b, int c, int d);
s32 fn_8020170C(int flags_wide, ScriptCmdFadeToBlackParserState *state);
s32 script_cmd_queue_type6_tag27(int flags_wide, ScriptCmdQueueType6Tag27State *state);
s32 script_cmd_queue_type7_tag2(int flags_wide, ScriptCmdQueueType7Tag2ParserState *state);
s32 script_cmd_queue_type7_tag5(int flags_wide, ScriptCmdQueueType7Tag2ParserState *state);
s32 script_cmd_queue_type7_tag3(int flags_wide, ScriptCmdQueueType7Tag2ParserState *state);
s32 script_cmd_queue_type7_tag4(int flags_wide, ScriptCmdQueueType7Tag2ParserState *state);
s32 script_cmd_queue_type7_tag1(int flags_wide, ScriptCmdQueueType7Tag2ParserState *state);
s32 script_cmd_queue_type7_tag0(int flags_wide, ScriptCmdQueueType7Tag2ParserState *state);
s16 script_cmd_camera_path_eased(u32 flags, ScriptCmdCameraPathEasedParserState *state);
s32 script_cmd_camera_path_build(u32 flags, ScriptCmdCameraPathBuildParser *parser);
s16 script_cmd_camera_path_from_view(u32 flags, ScriptCmdCameraPathEasedParserState *state);
s16 script_cmd_camera_path_targets(u32 flags, ScriptCmdCameraPathEasedParserState *state);
s16 script_cmd_camera_effect_setup(u32 flags, ParserState *state);
s16 script_cmd_camera_place_aim(u32 flags, ScriptCmdLoadPairTableParserState *state);
s32 script_cmd_camera_set_pose(u32 flags, ParserState *state);
s16 script_cmd_camera_fov_eased(u32 flags, ParserState *state);
s16 script_cmd_camera_fov(u32 flags, ScriptCmdLoadPairTableParserState* state);
s16 script_cmd_camera_face_point(u32 flags, ScriptCmdCameraFacePointState *state);
s32 script_cmd_set_variable12(u32 flags, ParserState *state);
s16 script_cmd_camera_pull_back(u32 flags, State *state);
s16 script_cmd_camera_angles_eased(u32 flags, ScriptCmdCameraFacePointState *state);
s16 script_cmd_camera_effect_end(u32 flags, ScriptCmdCameraEffectEndParserState *state);
s16 script_cmd_camera_effect13(u32 flags, ParserState *state);
s16 script_cmd_camera_effect1(u32 flags, ParserState *state);
s16 script_cmd_camera_effect11(u32 flags, ParserState *state);
s32 script_cmd_camera_effect10(u32 flags, ParserState *state);
s32 script_cmd_camera_effect9(u32 flags, ParserState *state);
s16 script_cmd_camera_effect8(u32 flags, ParserState *state);
s16 script_cmd_camera_effect7(u32 flags, ParserState *state);
s16 script_cmd_camera_effect1_full_vector28(u32 flags, ParserState *state);
s16 script_cmd_camera_effect1_full_vector1c(u32 flags, ParserState *state);
s16 script_cmd_camera_effect6(u32 flags, ParserState *state);
s16 script_cmd_camera_effect5(u32 flags, ParserState *state);
s16 script_cmd_camera_effect4(u32 flags, ParserState *state);
s16 script_cmd_camera_effect3_delayed(u32 flags, ScriptCmdCameraEffect3DelayedParserState *state);
s16 script_cmd_camera_effect2(u32 flags, ParserState *state);
s16 script_cmd_camera_effect1_vector28(u32 flags, ParserState *state);
s16 script_cmd_camera_effect1_vector1c(u32 flags, ParserState *state);
s32 script_cmd_camera_pose_from_live(u32 flags, ParserState *context);
s32 script_cmd_camera_end(u32 flags, ParserState *context);
s32 script_cmd_camera_selector_idle(u32 flags, ParserState *context);
s32 script_cmd_warp_request_stage(u32 flags, ParserState *context);
s32 script_cmd_start_object_done(u32 flags, ScriptCmdLoadPairTableParserState* context);
s32 script_cmd_set_route_destination(u32 flags, ParserState *state);
s32 script_cmd_destroy_kind5_tasks(u32 flags, ParserState *state);
s32 script_cmd_reset_routes(u32 flags, ParserState *state);
void resource_slots_post_create(u32 tag, u32 owner);
s32 script_cmd_create_objects_tag0f(u32 flags, ScriptCmdCreateObjectsTag0fState *state);
s32 script_cmd_create_event_object(u32 flags, ScriptCmdCreateEventObjectState *state);
s32 script_cmd_player_change(u32 flags, ParserState *state);
s32 script_cmd_post_object_tag1b(u32 flags, ScriptCmdQueueType6Tag27State *state);
s32 script_cmd_post_object_tag08(int flags_wide, ScriptCmdQueueType6Tag27State *state);
s32 script_cmd_post_object_tag05(u32 flags, ScriptCmdQueueType6Tag27State *state);
s32 script_cmd_post_object_tag04(u32 flags, ScriptCmdQueueType6Tag27State *state);
s32 script_cmd_post_object_tag2d(u32 flags, ScriptCmdQueueType6Tag27State *state);
s32 script_cmd_post_object_tag03(u32 flags, ScriptCmdQueueType6Tag27State *state);
s32 script_cmd_post_object_tag11(u32 flags, ScriptCmdQueueType6Tag27State *state);
s32 script_cmd_create_slot_object(u32 flags, ScriptCmdQueueType6Tag27State *state);
s32 script_cmd_change_parts(u32 flags, ScriptCmdQueueType6Tag27State *state);
s32 script_cmd_text_change(u32 flags, ScriptCmdQueueType6Tag27State *state);
s32 script_cmd_cwait(u32 flags, ScriptCmdQueueType6Tag27State *state);
void script_create_objects_tag1e_all_slots(u32 command, u32 operand);
s32 script_cmd_create_objects_tag1e(u32 flags, ScriptCmdCreateObjectsTag0fState *state);
void script_create_objects_tag1d_all_slots(u32 command, u32 operand);
s32 script_cmd_create_objects_tag1d(u32 flags, ScriptCmdCreateObjectsTag1dRecord *record);
s32 script_cmd_post_object_tag22(int flags_wide, ScriptCmdQueueType6Tag27State *state);
s32 script_cmd_post_object_tag2a(int flags_wide, ScriptCmdQueueType6Tag27State *state);
s32 script_cmd_post_object_tag29(int flags_wide, ScriptCmdQueueType6Tag27State *state);
s32 script_cmd_post_object_tag23(int flags_wide, ScriptCmdQueueType6Tag27State *state);
s32 script_cmd_post_object_tag2c(int flags_wide, ScriptCmdQueueType6Tag27State *state);
s32 script_cmd_post_object_tag2b(int flags_wide, ScriptCmdQueueType6Tag27State *state);
s16 script_cmd_route_command_kind1(u32 flags, ParserState *state);
s16 script_cmd_route_command_kind2(u32 flags, ParserState *state);
s16 script_cmd_variable12_from_query(u32 flags, ScriptCmdVariable12FromQueryParserState *state);
s32 script_cmd_message_payload(u32 flags, ScriptCmdMessagePayloadState *state);
s32 script_cmd_message_offset(u32 flags, ScriptCmdMessageOffsetState *state);
int script_handler_stub_zero(void);
s32 script_cmd_print_mes(u32 flags, ScriptCmdMessagePayloadState *state);
s32 script_cmd_print_text(u32 flags, ScriptCmdMessagePayloadState *state);

/* --- 0x801FCFF0: script command: event flag from party skill knowledge --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout (field_script_runtime_init
 * allocates 0x180 of them in 0x4E00 bytes), so its cursor at +0x1C is a guest
 * address (guest.h), as in script_command_parse's override; the decomp declares it u8 *,
 * which on a 64-bit host moves it to +0x20 and reads 8 bytes.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) reads three operands (member, skill, flag; the lbl_8034C1E0
 * sentinel means 0x7FFFFFFF, otherwise script_eval_expression evaluates an expression) and
 * stores the advanced cursor. Member 6 clears event flag `flag` in event_flag_bits and
 * sets it when any of the four active party slots (game_progress+0x328) has a member
 * that knows the skill (party_member_has_learned); any other member sets or clears the flag from
 * that member's check. It returns 0.
 */

/* Script command: set event flag `flag` when party member `member` knows
 * `skill`, else clear it. Member 6 means "any of the four active party slots"
 * (flag cleared first, then set by each slot whose member knows the skill). */
s32 script_cmd_flag_from_skill(u32 flags, ParserState *state)
{
    u8 *cursor;
    s32 member;
    s32 skill;
    s32 flag;
    u8 *slot;
    u8 *members;
    s32 mask;
    s32 i;

    if (flags & 1) {
        cursor = (u8 *)HOST(state->cursor_1C) + 4;
        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            member = 0x7FFFFFFF;
        } else {
            member = ppc_fctiwz(script_eval_expression(&cursor));
        }

        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            skill = 0x7FFFFFFF;
        } else {
            skill = ppc_fctiwz(script_eval_expression(&cursor));
        }

        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            flag = 0x7FFFFFFF;
        } else {
            flag = ppc_fctiwz(script_eval_expression(&cursor));
        }

        state->cursor_1C = GUEST(cursor);
        if (member == 6) {
            ((u32 *)&event_flag_bits)[(u32)flag >> 5] &= ~(mask = 1 << (flag & 31));
            members = ((u8 *)&game_progress);
            slot = members;
            for (i = 0; i < 4; i++) {
                if (party_member_has_learned(members + (s8)slot[0x328] * 0x5C, skill) != 0) {
                    ((u32 *)&event_flag_bits)[(u32)flag >> 5] |= mask;
                }
                slot++;
            }
        } else if (party_member_has_learned(((u8 *)&game_progress) + member * 0x5C, skill) != 0) {
            ((u32 *)&event_flag_bits)[(u32)flag >> 5] |= 1 << (flag & 31);
        } else {
            ((u32 *)&event_flag_bits)[(u32)flag >> 5] &= ~(1 << (flag & 31));
        }
    }

    return 0;
}

/* --- 0x801FD1D0: script command: post a type-2 runtime request --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout (field_script_runtime_init
 * allocates 0x180 of them in 0x4E00 bytes), so its cursor at +0x1C is a guest
 * address (guest.h), as in script_command_parse's override; the decomp casts the u32 to a
 * pointer, which truncates a host address.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) skips the command word, reads one operand (the lbl_8034C1E0
 * sentinel means 0x7FFFFFFF, otherwise script_eval_expression evaluates an expression), stores
 * the advanced cursor, and writes request type 2 to field_script_state+0x82C and the
 * operand to +0x834. It returns 0.
 */

s32 script_cmd_post_type2_request(u32 flags, ParserState *state) {
    u8 *cursor;
    s32 value;

    if (flags & 1) {
        cursor = (u8 *)HOST(state->cursor_1C) + 4;
        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        state->cursor_1C = GUEST(cursor);
        *(u32 *)(((u8 *)&field_script_state) + 0x82C) = 2;
        *(s32 *)(((u8 *)&field_script_state) + 0x834) = value;
    }

    return 0;
}

/* --- 0x801FD264: script command: load the counted byte-pair/duration table --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout
 * (field_script_runtime_init allocates 0x180 of them in 0x4E00 bytes), so its cursor at +0x1C is
 * a guest address (guest.h), as in script_command_parse's override; the decomp casts the u32
 * to a pointer, which truncates a host address.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) skips the command word and reads the entry count, refreshes the
 * pad channel at field_script_state+0x828 (rumble_default_channel), clears +0x842/+0x844/+0x83C and
 * parses up to count {s8, s8, u16 duration} entries into +0x848 (sentinel-aware
 * operands). A zero duration records the second byte at +0x838 and the one-past
 * index at +0x840 and stops; running out of entries zero-terminates the last one
 * instead. It publishes the first byte as a float at +0x830 and mode 3 at +0x82C,
 * stores the advanced cursor and returns 0.
 */

s32 script_cmd_load_pair_table(u32 flags, ScriptCmdLoadPairTableParserState *state) {
    if ((flags & 1) != 0) {
        u32 *cursor;
        Entry *entries;
        s32 index;
        s32 count;
        Entry *entry;
        f32 sentinel;
        s32 first;
        u8 *globals;

        cursor = (u32 *)((u8 *)HOST(state->cursor) + 4);
        count = *cursor++;
        *(u32 *)(((u8 *)&field_script_state) + 0x828) = rumble_default_channel();
        sentinel = 3.4028235e38f;
        entries = (Entry *)(((u8 *)&field_script_state) + 0x848);
        entry = entries;
        index = 0;
        *(u16 *)(((u8 *)&field_script_state) + 0x842) = 0;
        *(u32 *)(((u8 *)&field_script_state) + 0x844) = 0;
        *(u32 *)(((u8 *)&field_script_state) + 0x83C) = 0;

        while (index < count) {
            s32 value;

            if (sentinel == *(f32 *)cursor) {
                cursor += 1;
                value = 0x7FFFFFFF;
            } else {
                value = ppc_fctiwz(script_eval_expression((u8 **)&cursor));
            }
            entry->first = value;

            if (sentinel == *(f32 *)cursor) {
                cursor += 1;
                value = 0x7FFFFFFF;
            } else {
                value = ppc_fctiwz(script_eval_expression((u8 **)&cursor));
            }
            entry->second = value;

            if (sentinel == *(f32 *)cursor) {
                cursor += 1;
                value = 0x7FFFFFFF;
            } else {
                value = ppc_fctiwz(script_eval_expression((u8 **)&cursor));
            }
            entry->duration = value;

            if (entry->duration == 0) {
                *(s32 *)(((u8 *)&field_script_state) + 0x838) = entry->second;
                *(u16 *)(((u8 *)&field_script_state) + 0x840) = index + 1;
                break;
            }
            entry += 1;
            index += 1;
        }

        if (index >= count) {
            entry[-1].duration = 0;
            *(u16 *)(((u8 *)&field_script_state) + 0x840) = count;
            *(s32 *)(((u8 *)&field_script_state) + 0x838) = entry[-1].second;
        }

        first = entries[0].first;
        globals = ((u8 *)&field_script_state);
        *(f32 *)(globals + 0x830) = first;
        *(u32 *)(globals + 0x82C) = 3;
        state->cursor = GUEST(cursor);
    }
    return 0;
}

/* --- 0x801FD44C: script command: run a counted list of entity callbacks --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout (field_script_runtime_init
 * allocates 0x180 of them in 0x4E00 bytes), so its cursor at +0x1C is a guest
 * address (guest.h), as in script_command_parse's override; the decomp casts the u32 to a
 * pointer, which truncates a host address.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) skips the command word and reads the count, then for each
 * sentinel-aware identifier looks up the record (field_index_spawned_object, identifier narrowed
 * to 16 bits); a found record gets byte +0x19 set to 0xFF and its first-slot
 * callback called with itself. It stores the advanced cursor and returns 0. Without
 * flag 1 it returns 1 unless flag 8 is set.
 */

s32 script_cmd_run_entity_callbacks(u32 flags, ScriptCmdLoadPairTableParserState *state) {
    u16 masked_flags = flags;

    if ((flags & 1) != 0) {
        u32 *cursor = (u32 *)HOST(state->cursor);
        s32 index = 0;
        f32 sentinel = 3.4028235e38f;
        s32 count;

        cursor += 1;
        count = *cursor++;
        while (index < count) {
            s32 identifier;
            u8 *record;

            if (sentinel == *(f32 *)cursor) {
                cursor += 1;
                identifier = 0x7FFFFFFF;
            } else {
                identifier = ppc_fctiwz(script_eval_expression((u8 **)&cursor));
            }
            record = ((u8 * (*)(int))field_index_spawned_object)((u16)identifier);
            if (record != 0) {
                record[0x19] = 0xFF;
                (*(RecordCallback *)record)(record);
            }
            index += 1;
        }
        state->cursor = GUEST(cursor);
        return 0;
    }
    if ((masked_flags & 8) != 0) {
        return 0;
    }
    return 1;
}

/* --- 0x801FD54C: script command 0xED: publish the route/warp transition state --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout
 * (field_script_runtime_init allocates 0x180 of them in 0x4E00 bytes), so its cursor at +0x1C is
 * a guest address (guest.h), as in script_command_parse's override; the decomp declares it
 * u8 *, which on a 64-bit host moves it to +0x20 and reads 8 bytes.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * With flag 1 it advances the cursor past the command word and calls field_mode_request_leave_flagged
 * with the old cursor (which it ignores: it writes state 0xF to main_mode_states+0x18
 * and 1 to field_leave_to_title). It always returns 0.
 */

/*
 * Script command 0xED (script_opcode_table[0xED], flags 0): consumes the command word
 * and publishes the route/warp transition state (field_mode_request_leave_flagged ignores the cursor).
 */
int script_cmd_publish_warp_state(u32 active, ScriptCmdPublishWarpStateState *state) {
    u8 *cursor;

    if (active & 1) {
        cursor = (u8 *)HOST(state->cursor1C);
        state->cursor1C = GUEST(cursor + 4);
        field_mode_request_leave_flagged(cursor);
    }
    return 0;
}

/* --- 0x801FD584: script command 0xDD "scptParentOffD": clear an actor's pose link --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout
 * (field_script_runtime_init allocates 0x180 of them in 0x4E00 bytes), so its cursor at +0x1C is
 * a guest address (guest.h), as in script_command_parse's override; the decomp casts the u32
 * to a pointer, which truncates a host address.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) reads two sentinel-aware operands (the first is decoded and
 * discarded, the second is the id) and stores the advanced cursor. It looks the id
 * up (field_index_spawned_object), logs "task nothing" through the no-op sink when that fails (and
 * still reads the null record, as on the console), and ends the pose link of the
 * record's +0x24 actor (pose_link_end). It returns 0, or 1 without flag 1.
 */

/*
 * Script command handler (descriptor script_opcode_table[0xDD], flags 1): message 1 = parse
 * (script_command_parse), 2 = per-tick update (field_script_runtime_tick), 8 = destruct gate.
 * "scptParentOffD": looks up entity `id` (field_index_spawned_object) and clears its actor's
 * pose link (pose_link_end). A failed lookup is logged and then dereferenced.
 */
s32 script_cmd_parent_off(u32 flags, ScriptCmdParentOffState *state) {
    u8 *cursor;
    s32 id;
    ScriptCmdParentOffObj *obj;

    if (flags & 1) {
        cursor = (u8 *)HOST(state->cursor) + 4;
        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
        } else {
            script_eval_expression(&cursor); /* first operand decoded and discarded */
        }

        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            id = 0x7fffffff;
        } else {
            id = ppc_fctiwz(script_eval_expression(&cursor));
        }

        state->cursor = GUEST(cursor);
        obj = field_index_spawned_object(id);
        if (obj == 0) {
            debug_print_compiled_out(script_cmd_parent_off_message, id); /* "task nothing #%d"; no-op sink, obj stays null */
        }
        pose_link_end(obj->field_24);
        return 0;
    }

    return 1;
}

/* --- 0x801FD668: script command: spawn on an entity's actor --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout (field_script_runtime_init allocates
 * 0x180 of them in 0x4E00 bytes), so its cursor at +0x1C is a guest address
 * (guest.h), as in script_command_parse's override; the decomp casts the u32 to a pointer,
 * which truncates a host address.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) reads three sentinel-aware operands (u16 id, s32 value, u16
 * kind), a position and an offset triple, scales the offsets to ints by
 * lbl_8034C1F0 and stores the advanced cursor. It looks the kind up (field_index_spawned_object,
 * logging script_cmd_spawn_on_actor_message when that fails) and calls pose_link_start with the record's
 * +0x24 actor, the id, the value, the position and the scaled offsets. It returns
 * 0, or 1 without flag 1.
 */

s32 script_cmd_spawn_on_actor(u32 flags, ScriptCmdLoadPairTableParserState *state)
{
    u8 *cursor;
    s32 scaled[3];
    ScriptCmdSpawnOnActorParams params;
    s32 parsed;
    ScriptCmdSpawnOnActorRecord *record;

    if (flags & 1) {
        cursor = (u8 *)HOST(state->cursor) + 4;
        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            parsed = 0x7FFFFFFF;
        } else {
            parsed = ppc_fctiwz(script_eval_expression(&cursor));
        }
        params.id = parsed;

        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            parsed = 0x7FFFFFFF;
        } else {
            parsed = ppc_fctiwz(script_eval_expression(&cursor));
        }
        params.value = parsed;

        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            parsed = 0x7FFFFFFF;
        } else {
            parsed = ppc_fctiwz(script_eval_expression(&cursor));
        }
        params.kind = parsed;

        params.position[0] = script_eval_expression(&cursor);
        params.position[1] = script_eval_expression(&cursor);
        params.position[2] = script_eval_expression(&cursor);
        params.offset[0] = script_eval_expression(&cursor);
        params.offset[1] = script_eval_expression(&cursor);
        params.offset[2] = script_eval_expression(&cursor);
        scaled[0] = (s32)(182.04445f * params.offset[0]);
        scaled[1] = (s32)(182.04445f * params.offset[1]);
        scaled[2] = (s32)(182.04445f * params.offset[2]);
        state->cursor = GUEST(cursor);

        record = field_index_spawned_object(params.kind);
        if (record == 0) {
            debug_print_compiled_out(script_cmd_spawn_on_actor_message, params.kind);
        }
        pose_link_start(record->actor_24, params.id, params.value, params.position, scaled);
        return 0;
    }
    return 1;
}

/* --- 0x801FD850: script command: switch the explored map to a larger grid --- */

/*
 * Departure from the decomp: the task record keeps its
 * retail 0x34-byte layout, so its cursor at +0x1C is a guest address into the script
 * body (guest.h), read with HOST() and stored with GUEST(); the decomp read and wrote
 * 8 bytes there.
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * On the parse message (flag 1) reads the operand after the opcode word: the
 * sentinel float lbl_8034C1E0 stands for 0x7FFFFFFF, anything else is an expression
 * (script_eval_expression); passes the value to world_map_set_explored_grid and advances the cursor. Returns 1
 * when flag 8 is set, else 0.
 */

static inline u8* Cursor(ScriptCmdSetExploredGridParserState* state)
{
    return (u8*)HOST(*(GuestPtr*)((u8*)state + 0x1C));
}

static inline void SetCursor(ScriptCmdSetExploredGridParserState* state, u8* cursor)
{
    *(GuestPtr*)((u8*)state + 0x1C) = GUEST(cursor);
}

/*
 * script_cmd_set_explored_grid: script command: switch the explored map to a larger grid.
 *
 * Game: reads a grid number and hands it to world_map_set_explored_grid: the script side of the
 *   world map growing.
 * In: flags (the message: 1 parse, 2 tick, 8 end), state (the script task record; its cursor at
 *   +0x1C).
 * Out: the handler's answer to the message (field_script_runtime_tick reads it: 0 lets the script
 *   go on).
 * Side effects: rewrites the explored cell flags. Steps the cursor past the command.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s32 script_cmd_set_explored_grid(u32 flags, ScriptCmdSetExploredGridParserState* state)
{
    u16 masked_flags = flags;
    u8* cursor;
    s32 value;

    if (flags & 1) {
        cursor = Cursor(state) + 4;
        if (3.4028235e38f == *(f32*)cursor) {
            cursor += 4;
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        world_map_set_explored_grid(value);
        SetCursor(state, cursor);
    }

    if (masked_flags & 8) {
        return 1;
    }
    return 0;
}

/* --- 0x801FD8F0: script command: restore the party's MP --- */

/*
 * script_cmd_party_restore_mp: script command: restore the party's MP.
 *
 * Game: for each of the six characters whose "in the party" flag (0x408 + member) is set, sets MP
 *   (member record +0x0D) to maximum MP (+0x0E).
 * In: flags (the message: 1 parse, 2 tick, 8 end), state (the script task record; its cursor at
 *   +0x1C).
 * Out: the handler's answer to the message (field_script_runtime_tick reads it: 0 lets the script
 *   go on).
 * Side effects: writes the member records. Steps the cursor past the command.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s32 script_cmd_party_restore_mp(int flags_wide, ScriptCmdPartyRestoreMpParserState *state) { u16 flags = (u16)flags_wide; /* skies: narrowed on entry, as on PowerPC */
    u16 masked_flags = flags;

    if ((flags & 1) != 0) {
        u32 channel_flags;

        state->cursor += 4;
        channel_flags = event_flag_bits.channel_flags;
        if (((channel_flags >> 8) & 1) != 0) {
            ((CharacterRecord *)&game_progress)[0].mp = ((CharacterRecord *)&game_progress)[0].max_mp;
        }
        if ((channel_flags & 0x200) != 0) {
            ((CharacterRecord *)&game_progress)[1].mp = ((CharacterRecord *)&game_progress)[1].max_mp;
        }
        if ((channel_flags & 0x400) != 0) {
            ((CharacterRecord *)&game_progress)[2].mp = ((CharacterRecord *)&game_progress)[2].max_mp;
        }
        if ((channel_flags & 0x800) != 0) {
            ((CharacterRecord *)&game_progress)[3].mp = ((CharacterRecord *)&game_progress)[3].max_mp;
        }
        if ((channel_flags & 0x1000) != 0) {
            ((CharacterRecord *)&game_progress)[4].mp = ((CharacterRecord *)&game_progress)[4].max_mp;
        }
        if ((channel_flags & 0x2000) != 0) {
            ((CharacterRecord *)&game_progress)[5].mp = ((CharacterRecord *)&game_progress)[5].max_mp;
        }
    }
    return (s16)((masked_flags >> 3) & 1);
}

/* --- 0x801FD9B0: script command: restore the party's HP --- */

/*
 * script_cmd_party_restore_hp: script command: restore the party's HP.
 *
 * Game: for each of the six characters whose "in the party" flag (0x408 + member) is set, sets HP
 *   (member record +0x18) to maximum HP (+0x1A).
 * In: flags (the message: 1 parse, 2 tick, 8 end), state (the script task record; its cursor at
 *   +0x1C).
 * Out: the handler's answer to the message (field_script_runtime_tick reads it: 0 lets the script
 *   go on).
 * Side effects: writes the member records. Steps the cursor past the command.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s32 script_cmd_party_restore_hp(int flags_wide, ScriptCmdPartyRestoreMpParserState *state) { u16 flags = (u16)flags_wide; /* skies: narrowed on entry, as on PowerPC */
    u16 masked_flags = flags;

    if ((flags & 1) != 0) {
        u32 channel_flags;

        state->cursor += 4;
        channel_flags = event_flag_bits.channel_flags;
        if (((channel_flags >> 8) & 1) != 0) {
            ((CharacterRecord *)&game_progress)[0].hp = ((CharacterRecord *)&game_progress)[0].max_hp;
        }
        if ((channel_flags & 0x200) != 0) {
            ((CharacterRecord *)&game_progress)[1].hp = ((CharacterRecord *)&game_progress)[1].max_hp;
        }
        if ((channel_flags & 0x400) != 0) {
            ((CharacterRecord *)&game_progress)[2].hp = ((CharacterRecord *)&game_progress)[2].max_hp;
        }
        if ((channel_flags & 0x800) != 0) {
            ((CharacterRecord *)&game_progress)[3].hp = ((CharacterRecord *)&game_progress)[3].max_hp;
        }
        if ((channel_flags & 0x1000) != 0) {
            ((CharacterRecord *)&game_progress)[4].hp = ((CharacterRecord *)&game_progress)[4].max_hp;
        }
        if ((channel_flags & 0x2000) != 0) {
            ((CharacterRecord *)&game_progress)[5].hp = ((CharacterRecord *)&game_progress)[5].max_hp;
        }
    }
    return (s16)((masked_flags >> 3) & 1);
}

/* --- 0x801FDA70: script command: restore the ship's HP --- */

/*
 * script_cmd_ship_restore_hp: script command: restore the ship's HP.
 *
 * Game: sets the ship's HP (game_progress +0x157C) to its derived maximum (party_derived_stats +0x2DC).
 * In: flags (the message: 1 parse, 2 tick, 8 end), state (the script task record; its cursor at
 *   +0x1C).
 * Out: the handler's answer to the message (field_script_runtime_tick reads it: 0 lets the script
 *   go on).
 * Side effects: writes the ship record. Steps the cursor past the command.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
int script_cmd_ship_restore_hp(u32 flags, u8 *object) {
    u16 value = flags;

    if ((value & 1) != 0) {
        *(u32 *)(object + 0x1C) += 4;
        *(u32 *)(((u8 *)&game_progress) + 0x157C) =
            *(u32 *)(party_derived_stats + 0x2DC);
    }

    if ((value & 8) != 0) {
        return 1;
    }

    return 0;
}

/* --- 0x801FDAB8: script command: wait for a button or a time --- */

/*
 * script_cmd_wait_button: script command: wait for a button or a time.
 *
 * Game: reads a kind and a frame count, then holds the script until the count runs out or a button
 *   is pressed: kind 0 the 0x100 button, the 0x1000 button or any of 0x1F00; kind 1 the last two;
 *   kind 2 the last (the cases fall through).
 * In: flags (the message: 1 parse, 2 tick, 8 end), state (the script task record; its cursor at
 *   +0x1C).
 * Out: the handler's answer to the message (field_script_runtime_tick reads it: 0 lets the script
 *   go on).
 * Side effects: allocates a 0x44-byte block for the kind and the count. Steps the cursor past the
 *   command.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s32 script_cmd_wait_button(u32 flags, ScriptCmdWaitButtonState *state)
{
    u16 local_flags = flags;

    if (flags & 1) {
        u8 *cursor = ((u8 *)skies_host_address(state->cursor)) + 4;
        ScriptCmdWaitButtonObject *object = arena_allocate_counted_list0(1, 0x44);
        s32 value;

        if (object == 0) {
            debug_print_compiled_out(script_cmd_wait_button_message);
        }
        state->object = skies_guest_address(object);

        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        object->state = value;

        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        object->remaining = value;
        state->cursor = skies_guest_address(cursor);
    }

    if (local_flags & 2) {
        ScriptCmdWaitButtonObject *object = ((ScriptCmdWaitButtonObject *)skies_host_address(state->object));

        if (--object->remaining == 0) {
            return 0;
        }
        switch (object->state) {
        case 0:
            if ((pad_record_table[0]->pressed & 0x100) != 0) {
                return 0;
            }
        case 1:
            if ((pad_record_table[0]->pressed & 0x1000) != 0) {
                return 0;
            }
        case 2:
            if ((pad_record_table[0]->pressed & 0x1F00) != 0) {
                return 0;
            }
        default:
            break;
        }
    }

    if (local_flags & 8) {
        return 0;
    }
    return 1;
}

/* --- 0x801FDC70: script command: skip one operand --- */

/*
 * Departure from the decomp: the
 * task record keeps its retail 0x34-byte layout (field_script_runtime_init allocates 0x180 of them
 * in 0x4E00 bytes), so its cursor at +0x1C is a guest address (guest.h), as in
 * script_command_parse's override; the decomp casts the u32 to a pointer, which truncates a
 * host address.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it steps past the opcode word, then either skips the
 * lbl_8034C1E0 sentinel float or evaluates the operand's expression (script_eval_expression)
 * and discards it, and commits the cursor. It always returns 0.
 */

s32 script_cmd_skip_operand(u32 flags, ParserState *state) {
    u8 *cursor;

    if (flags & 1) {
        cursor = (u8 *)HOST(state->cursor_1C) + 4;
        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
        } else {
            script_eval_expression(&cursor);
        }
        state->cursor_1C = GUEST(cursor);
    }

    return 0;
}

/* --- 0x801FDCDC: script command: apply an owner value with the current runtime mode --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout
 * (field_script_runtime_init allocates 0x180 of them in 0x4E00 bytes), so its cursor at +0x1C is a
 * guest address (guest.h), as in script_command_parse's override; the decomp casts the u32 to
 * a pointer, which truncates a host address.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it decodes a sentinel-or-integer operand, commits the cursor and
 * calls menu_root_create_mode1 with the shared owner task_layer1, the value and the low byte
 * of script_unlock_choice_highest. Each tick (flag 2) it returns 0 while the readiness word
 * shop_screen_open is zero; flag 8 returns 0 as well; otherwise it returns 1.
 */

s32 script_cmd_owner_value_mode(u32 flags, ScriptCmdLoadPairTableParserState *state) {
    s32 value;
    u16 masked_flags = flags;

    if ((flags & 1) != 0) {
        u8 *cursor = (u8 *)HOST(state->cursor) + 4;

        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        state->cursor = GUEST(cursor);
        menu_root_create_mode1(task_layer1, value, (u8)script_unlock_choice_highest());
    }

    if ((masked_flags & 2) != 0 && shop_screen_open == 0) {
        return 0;
    }
    if ((masked_flags & 8) != 0) {
        return 0;
    }
    return 1;
}

/* --- 0x801FDDB0: script command: apply an owner value --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout (field_script_runtime_init allocates 0x180 of
 * them in 0x4E00 bytes), so its cursor at +0x1C is a guest address (guest.h), as in
 * script_command_parse's override; the decomp casts the u32 to a pointer, which truncates a
 * host address.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it decodes a sentinel-or-integer operand, commits the cursor and
 * calls menu_root_create_mode0 with the shared owner task_layer1 and the value. Each tick
 * (flag 2) it returns 0 while the readiness word shop_screen_open is zero; flag 8
 * returns 0 as well; otherwise it returns 1.
 */

s32 script_cmd_owner_value(u32 flags, ScriptCmdLoadPairTableParserState *state) {
    u16 masked_flags = flags;

    if ((flags & 1) != 0) {
        u8 *cursor = (u8 *)HOST(state->cursor) + 4;
        s32 value;

        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        state->cursor = GUEST(cursor);
        menu_root_create_mode0(task_layer1, value);
    }

    if ((masked_flags & 2) != 0 && shop_screen_open == 0) {
        return 0;
    }
    if ((masked_flags & 8) != 0) {
        return 0;
    }
    return 1;
}

/* --- 0x801FDE70: script command: set the battle-route transform --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout (field_script_runtime_init
 * allocates 0x180 of them in 0x4E00 bytes), so its cursor at +0x1C is a guest address
 * (guest.h), as in script_command_parse's override; the decomp casts the u32 to a pointer,
 * which truncates a host address.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it steps past the opcode word, evaluates four float expressions
 * (script_eval_expression), commits the cursor and passes the four values to deferred_publish_four_floats. It
 * returns 1 for flag 8 and 0 otherwise.
 */

s32 script_cmd_battle_route_transform(u32 flags, ParserState *state) {
    u16 masked_flags = flags;
    u8 *cursor;
    RouteTransform transform;

    if (flags & 1) {
        cursor = (u8 *)HOST(state->cursor_1C) + 4;
        transform.values[0] = script_eval_expression(&cursor);
        transform.values[1] = script_eval_expression(&cursor);
        transform.values[2] = script_eval_expression(&cursor);
        transform.values[3] = script_eval_expression(&cursor);
        state->cursor_1C = GUEST(cursor);
        deferred_publish_four_floats(&transform);
    }

    if (masked_flags & 8) {
        return 1;
    }
    return 0;
}

/* --- 0x801FDF0C: script command: set the actor draw state --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout (field_script_runtime_init
 * allocates 0x180 of them in 0x4E00 bytes), so its cursor at +0x1C is a guest address
 * (guest.h), as in script_command_parse's override; the decomp casts the u32 to a pointer,
 * which truncates a host address.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it decodes a sentinel-or-integer operand, commits the cursor,
 * turns any nonzero value into -1 and passes it to actor_draw_set_state_word. It returns 1 for
 * flag 8 and 0 otherwise.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

/*
 * script_cmd_set_actor_draw_state: script command: set the actor draw state.
 *
 * Game: reads a value and passes 0 or -1 (for any nonzero value) to actor_draw_set_state_word.
 * In: flags (the message: 1 parse, 2 tick, 8 end), state (the script task record; its cursor at
 *   +0x1C).
 * Out: the handler's answer to the message (field_script_runtime_tick reads it: 0 lets the script
 *   go on).
 * Side effects: sets the draw state word. Steps the cursor past the command.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s32 script_cmd_set_actor_draw_state(int flags_wide, ScriptCmdLoadPairTableParserState *state) {
    u16 flags = (u16)flags_wide; /* skies: narrowed on entry, as on PowerPC */
    if ((flags & 1) != 0) {
        u8 *cursor = (u8 *)HOST(state->cursor) + 4;
        s32 value;

        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        state->cursor = GUEST(cursor);
        if (value != 0) {
            value = -1;
        }
        actor_draw_set_state_word(value);
    }

    if ((flags & 8) != 0) {
        return 1;
    }
    return 0;
}

/* --- 0x801FDFB8: script command: read how many of an item the party owns --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout
 * (field_script_runtime_init allocates 0x180 of them in 0x4E00 bytes), so its cursor at +0x1C is a
 * guest address (guest.h), as in script_command_parse's override; the decomp casts the u32 to
 * a pointer, which truncates a host address. field_script_state keeps its retail layout
 * (config/data_layouts.json), so the s32 at +0x15D4 is written as in the decomp.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it decodes a sentinel-or-integer operand, commits the cursor,
 * passes the value narrowed to s16 to inventory_owned_count and stores the sign-extended low
 * byte of its result at field_script_state+0x15D4. It returns 1 for flag 8 and 0
 * otherwise.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

/*
 * script_cmd_get_item_count: script command: read how many of an item the party owns.
 *
 * Game: reads an item id and stores inventory_owned_count for it in script variable 36
 *   (field_script_state +0x15D4), where the script's next test reads it.
 * In: flags (the message: 1 parse, 2 tick, 8 end), state (the script task record; its cursor at
 *   +0x1C).
 * Out: the handler's answer to the message (field_script_runtime_tick reads it: 0 lets the script
 *   go on).
 * Side effects: writes the variable. Steps the cursor past the command.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s32 script_cmd_get_item_count(int flags_wide, ScriptCmdLoadPairTableParserState *state) {
    u16 flags = (u16)flags_wide; /* skies: narrowed on entry, as on PowerPC */
    if ((flags & 1) != 0) {
        u8 *cursor = (u8 *)HOST(state->cursor) + 4;
        s32 value;

        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        state->cursor = GUEST(cursor);
        *(s32 *)(((u8 *)&field_script_state) + 0x15D4) = (s8)inventory_owned_count((s16)value);
    }

    if ((flags & 8) != 0) {
        return 1;
    }
    return 0;
}

/* --- 0x801FE06C: script command: copy an actor's transform into field_script_state+0x15A4 --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout
 * (field_script_runtime_init allocates 0x180 of them in 0x4E00 bytes), so its cursor at +0x1C is a
 * guest address (guest.h), as in script_command_parse's override; the decomp casts the u32 to
 * a pointer, which truncates a host address. field_script_state keeps its retail layout
 * (config/data_layouts.json), so the nine words at +0x15A4 are written as in the
 * decomp.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it decodes a sentinel-or-integer actor id, commits the cursor
 * and looks the actor up by its low 16 bits (actor_find_by_id), returning 0 when there is
 * none. Otherwise it takes the actor's script target (actor_script_target) and copies its
 * position, its three 16-bit angles scaled by lbl_8034C1F4, and its scale into the
 * shared transform. It returns 1 for flag 8 and 0 otherwise.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

s32 script_cmd_copy_actor_transform(int flags_wide, ScriptCmdLoadPairTableParserState *state) {
    u16 flags = (u16)flags_wide; /* skies: narrowed on entry, as on PowerPC */
    if ((flags & 1) != 0) {
        u8 *cursor = (u8 *)HOST(state->cursor) + 4;
        s32 identifier;
        FieldActor *record;
        f32 value;

        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            identifier = 0x7FFFFFFF;
        } else {
            identifier = ppc_fctiwz(script_eval_expression(&cursor));
        }
        state->cursor = GUEST(cursor);

        record = ((void * (*)(u32))actor_find_by_id)((u16)identifier);
        if (record == 0) {
            return 0;
        }
        record = actor_script_target(record);

        value = record->position.x;
        *(u32 *)(((u8 *)&field_script_state) + 0x15A4) = *(u32 *)&value;
        value = record->position.y;
        *(u32 *)(((u8 *)&field_script_state) + 0x15A8) = *(u32 *)&value;
        value = record->position.z;
        *(u32 *)(((u8 *)&field_script_state) + 0x15AC) = *(u32 *)&value;
        value = 0.005493164f * (s32)(u16)record->angle_x;
        *(u32 *)(((u8 *)&field_script_state) + 0x15B0) = *(u32 *)&value;
        value = 0.005493164f * (s32)(u16)record->angle_u32;
        *(u32 *)(((u8 *)&field_script_state) + 0x15B4) = *(u32 *)&value;
        value = 0.005493164f * (s32)(u16)record->angle_z;
        *(u32 *)(((u8 *)&field_script_state) + 0x15B8) = *(u32 *)&value;
        value = record->scale.x;
        *(u32 *)(((u8 *)&field_script_state) + 0x15BC) = *(u32 *)&value;
        value = record->scale.y;
        *(u32 *)(((u8 *)&field_script_state) + 0x15C0) = *(u32 *)&value;
        value = record->scale.z;
        *(u32 *)(((u8 *)&field_script_state) + 0x15C4) = *(u32 *)&value;
    }

    if ((flags & 8) != 0) {
        return 1;
    }
    return 0;
}

/* --- 0x801FE21C: script command: store a random number in a variable --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte
 * layout (field_script_runtime_init allocates 0x180 of them in 0x4E00 bytes), so its cursor at
 * +0x1C is a guest address (guest.h), as in script_command_parse's override; the decomp casts
 * the u32 to a pointer, which truncates a host address. field_script_state keeps its retail
 * layout (config/data_layouts.json), so the s32 slots are indexed as in the decomp.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it decodes a sentinel-or-integer slot index, commits the cursor,
 * samples game_rand, scales it by lbl_8034C1FC and lbl_8034C1F8 and stores the
 * truncated integer in s32 slot 0x561 + index of field_script_state (unchecked, as on the
 * console). It returns 1 for flag 8 and 0 otherwise.
 */

/*
 * script_cmd_random_to_variable: script command: store a random number in a variable.
 *
 * Game: reads an index and stores a random number (game_rand scaled by lbl_8034C1FC and
 *   lbl_8034C1F8) in script variable 16 + index (field_script_state +0x1584).
 * In: flags (the message: 1 parse, 2 tick, 8 end), state (the script task record; its cursor at
 *   +0x1C).
 * Out: the handler's answer to the message (field_script_runtime_tick reads it: 0 lets the script
 *   go on).
 * Side effects: writes the variable; the index is not checked. Steps the cursor past the command.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s32 script_cmd_random_to_variable(u32 flags, ScriptCmdLoadPairTableParserState *state) {
    s32 index;
    u16 masked_flags = flags;

    if ((flags & 1) != 0) {
        u8 *cursor = (u8 *)HOST(state->cursor) + 4;

        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            index = 0x7FFFFFFF;
        } else {
            index = ppc_fctiwz(script_eval_expression(&cursor));
        }
        state->cursor = GUEST(cursor);
        ((s32 *)&field_script_state)[0x561 + index] =
            (s32)(9999.0f * (3.0517578e-5f * game_rand()));
    }

    if ((masked_flags & 8) != 0) {
        return 1;
    }
    return 0;
}

/* --- 0x801FE310: script command: fade the shared colour in --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout (field_script_runtime_init allocates 0x180 of
 * them in 0x4E00 bytes), so its cursor at +0x1C is a guest address (guest.h), as in
 * script_command_parse's override; the decomp casts the u32 to a pointer, which truncates a
 * host address. The four bytes at field_script_state+0xC60 are the alpha, red, green and
 * blue of the ARGB colour word that script_fade_overlay_draw tests (& 0xFF000000) and
 * primitive_draw_coloured_strip_2d draws as a native u32, so on a little-endian host they are declared in
 * the word's native byte order (alpha last) instead of retail's big-endian order.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it decodes sentinel-aware red, green and blue, a scale
 * expression (stored at +0xC64) and a sentinel-aware duration, commits the cursor,
 * maps a zero duration to 1 and the sentinel to 30, and starts the ramp (position
 * 0, alpha 0, the colour). Each tick (flag 2) it marks the ramp active, advances the
 * position and stores the intensity lbl_8034C200 * position / limit; past
 * lbl_8034C200 the alpha saturates at 0xFF and it returns 0, else the alpha takes
 * the truncated intensity and it returns 0 at the limit. Flag 8 clears the active
 * word. It returns 1 otherwise.
 */

s32 script_cmd_fade_colour_in(u32 flags, ScriptCmdLoadPairTableParserState *state)
{
    s32 red;
    s32 green;
    s32 blue;
    u16 masked_flags = flags;

    if (flags & 1) {
        u8 *cursor = (u8 *)HOST(state->cursor) + 4;
        s32 limit;
        s32 normalized;
        f32 scale;

        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            red = 0x7FFFFFFF;
        } else {
            red = ppc_fctiwz(script_eval_expression(&cursor));
        }
        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            green = 0x7FFFFFFF;
        } else {
            green = ppc_fctiwz(script_eval_expression(&cursor));
        }
        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            blue = 0x7FFFFFFF;
        } else {
            blue = ppc_fctiwz(script_eval_expression(&cursor));
        }
        scale = script_eval_expression(&cursor);
        (*(FieldScriptState *)&field_script_state).phase = scale;
        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            limit = 0x7FFFFFFF;
        } else {
            limit = ppc_fctiwz(script_eval_expression(&cursor));
        }
        state->cursor = GUEST(cursor);
        normalized = limit;

        if ((u32)normalized == 0) {
            normalized = 1;
        }
        if ((u32)normalized == 0x7FFFFFFF) {
            normalized = 30;
        }
        (*(FieldScriptState *)&field_script_state).position_C54 = 0;
        (*(FieldScriptState *)&field_script_state).limit_C50 = normalized;
        (*(FieldScriptState *)&field_script_state).mode_C63 = 0;
        (*(FieldScriptState *)&field_script_state).red_C62 = red;
        (*(FieldScriptState *)&field_script_state).green_C61 = green;
        (*(FieldScriptState *)&field_script_state).blue_C60 = blue;
    }

    if (masked_flags & 2) {
        f32 intensity;

        (*(FieldScriptState *)&field_script_state).pending = 1;
        (*(FieldScriptState *)&field_script_state).position_C54 += 1;
        intensity =
            255.0f * ((f32)(*(FieldScriptState *)&field_script_state).position_C54 /
                            (f32)(*(FieldScriptState *)&field_script_state).limit_C50);
        (*(FieldScriptState *)&field_script_state).intensity_C58 = intensity;
        if (intensity > 255.0f) {
            (*(FieldScriptState *)&field_script_state).mode_C63 = 0xFF;
            return 0;
        }
        (*(FieldScriptState *)&field_script_state).mode_C63 = (u8)(s32)intensity;
        if ((*(FieldScriptState *)&field_script_state).limit_C50 == (*(FieldScriptState *)&field_script_state).position_C54) {
            return 0;
        }
    }

    if (masked_flags & 8) {
        (*(FieldScriptState *)&field_script_state).pending = 0;
        return 1;
    }
    return 1;
}

/* --- 0x801FE560: script command: fade the shared colour out --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout (field_script_runtime_init allocates
 * 0x180 of them in 0x4E00 bytes), so its cursor at +0x1C is a guest address
 * (guest.h), as in script_command_parse's override; the decomp casts the u32 to a pointer,
 * which truncates a host address. The four bytes at field_script_state+0xC60 are the
 * alpha, red, green and blue of the ARGB colour word that script_fade_overlay_draw tests
 * (& 0xFF000000) and primitive_draw_coloured_strip_2d draws as a native u32, so on a little-endian host
 * they are declared in the word's native byte order (alpha last) instead of retail's
 * big-endian order.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it decodes sentinel-aware colour components, a scalar
 * expression (stored at +0xC64) and a sentinel-aware duration, commits the cursor,
 * maps a zero duration to 1 and the sentinel to 30, and starts the countdown (count
 * and base, alpha 0xFF, the colour). Each tick (flag 2) it marks the fade enabled,
 * decrements the count and stores the ratio lbl_8034C200 * count / base; below
 * lbl_8034C204 it clears the alpha and the enabled word and returns 0, else the
 * alpha takes the truncated ratio and it returns 0 (disabled) when the count reaches
 * zero. It returns 1 otherwise.
 */

s32 script_cmd_fade_colour_out(u32 flags, ScriptCmdLoadPairTableParserState *state)
{
    s32 first;
    s32 second;
    s32 third;
    f32 value;
    s32 parsed;
    s32 count;
    u16 masked_flags = flags;

    if (flags & 1) {
        u8 *cursor = (u8 *)HOST(state->cursor) + 4;

        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            first = 0x7FFFFFFF;
        } else {
            first = ppc_fctiwz(script_eval_expression(&cursor));
        }
        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            second = 0x7FFFFFFF;
        } else {
            second = ppc_fctiwz(script_eval_expression(&cursor));
        }
        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            third = 0x7FFFFFFF;
        } else {
            third = ppc_fctiwz(script_eval_expression(&cursor));
        }
        value = script_eval_expression(&cursor);
        (*(FieldScriptState *)&field_script_state).phase = value;
        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            parsed = 0x7FFFFFFF;
        } else {
            parsed = ppc_fctiwz(script_eval_expression(&cursor));
        }
        state->cursor = GUEST(cursor);

        count = parsed;
        if ((u32)parsed == 0) {
            count = 1;
        }
        if (count == 0x7FFFFFFF) {
            count = 30;
        }
        (*(FieldScriptState *)&field_script_state).position_C54 = count;
        (*(FieldScriptState *)&field_script_state).limit_C50 = count;
        (*(FieldScriptState *)&field_script_state).mode_C63 = 0xFF;
        (*(FieldScriptState *)&field_script_state).red_C62 = first;
        (*(FieldScriptState *)&field_script_state).green_C61 = second;
        (*(FieldScriptState *)&field_script_state).blue_C60 = third;
    }

    if (masked_flags & 2) {
        f32 ratio;

        (*(FieldScriptState *)&field_script_state).pending = 1;
        (*(FieldScriptState *)&field_script_state).position_C54 -= 1;
        ratio = 255.0f *
            ((f32)(*(FieldScriptState *)&field_script_state).position_C54 / (f32)(*(FieldScriptState *)&field_script_state).limit_C50);
        (*(FieldScriptState *)&field_script_state).intensity_C58 = ratio;
        if (ratio < 0.0f) {
            (*(FieldScriptState *)&field_script_state).mode_C63 = 0;
            (*(FieldScriptState *)&field_script_state).pending = 0;
            return 0;
        }
        (*(FieldScriptState *)&field_script_state).mode_C63 = (u8)(s32)ratio;
        if ((*(FieldScriptState *)&field_script_state).position_C54 == 0) {
            (*(FieldScriptState *)&field_script_state).pending = 0;
            return 0;
        }
    }
    return 1;
}

/* --- 0x801FE7A0: script command: fade a grey colour in, unless event_flag_bits+0x04 bit 17 is set --- */

#define ARGB_ALPHA (__BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__ ? 3 : 0)

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte
 * layout (field_script_runtime_init allocates 0x180 of them in 0x4E00 bytes), so its cursor at
 * +0x1C is a guest address (guest.h), as in script_command_parse's override; the decomp casts
 * the u32 to a pointer, which truncates a host address. The word at
 * field_script_state+0xC60 is the ARGB colour that script_fade_overlay_draw tests (& 0xFF000000) and
 * primitive_draw_coloured_strip_2d draws as a native u32; the decomp stores it whole and then its alpha
 * as the byte at +0xC60, its first byte on the big-endian console. The colour is
 * declared as its four bytes and the alpha written through ARGB_ALPHA, the alpha's
 * byte in the native word (+0xC63 on a little-endian host).
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it decodes a sentinel-aware duration and commits the cursor,
 * then returns 0 while the guard bit is set. Otherwise it sets the colour to
 * 0x00C0C0C0, the intensity to lbl_8034C204, the limit (zero maps to 1, the sentinel
 * to 30), position 0 and the phase lbl_8034C208. Each tick (flag 2) it marks the fade
 * enabled, advances the position and stores lbl_8034C200 * position / limit; past
 * lbl_8034C200 the alpha saturates at 0xFF and it returns 0, else the alpha takes the
 * truncated value and it returns 0 at the limit. Flag 8 clears the enabled word. It
 * returns 1 otherwise.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

/* The alpha's byte in the native ARGB word at +0xC60. */

s32 script_cmd_fade_grey_in(int flags_wide, ScriptCmdLoadPairTableParserState *state)
{
    u16 flags = (u16)flags_wide; /* skies: narrowed on entry, as on PowerPC */
    if (flags & 1) {
        u8 *cursor = (u8 *)HOST(state->cursor) + 4;
        s32 value;

        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        state->cursor = GUEST(cursor);

        if ((s32)((*(u32 *)(((u8 *)&event_flag_bits) + 4) >> 17) & 1) == 1) {
            return 0;
        }

        *(u32 *)(*(ProgressState *)&field_script_state).color = 0xC0C0C0;
        (*(ProgressState *)&field_script_state).progress = 0.0f;
        if ((u32)value == 0) {
            value = 1;
        }
        if (value == 0x7FFFFFFF) {
            value = 30;
        }
        (*(ProgressState *)&field_script_state).limit = value;
        (*(ProgressState *)&field_script_state).current = 0;
        (*(ProgressState *)&field_script_state).phase = -1.0f;
    }

    if (flags & 2) {
        f32 progress;

        (*(ProgressState *)&field_script_state).enabled = 1;
        (*(ProgressState *)&field_script_state).current += 1;
        progress =
            255.0f * ((f32)(*(ProgressState *)&field_script_state).current /
                            (f32)(*(ProgressState *)&field_script_state).limit);
        (*(ProgressState *)&field_script_state).progress = progress;
        if (progress > 255.0f) {
            (*(ProgressState *)&field_script_state).color[ARGB_ALPHA] = 0xFF;
            return 0;
        }
        (*(ProgressState *)&field_script_state).color[ARGB_ALPHA] = (u8)(s32)progress;
        if ((*(ProgressState *)&field_script_state).limit == (*(ProgressState *)&field_script_state).current) {
            return 0;
        }
    }

    if (flags & 8) {
        (*(ProgressState *)&field_script_state).enabled = 0;
        return 1;
    }
    return 1;
}

/* --- 0x801FE960: script command: fade a grey colour out --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout (field_script_runtime_init allocates 0x180 of
 * them in 0x4E00 bytes), so its cursor at +0x1C is a guest address (guest.h), as in
 * script_command_parse's override; the decomp declares it a pointer, which moves it on a
 * 64-bit host. The word at field_script_state+0xC60 is the ARGB colour that script_fade_overlay_draw
 * tests (& 0xFF000000) and primitive_draw_coloured_strip_2d draws as a native u32; the decomp stores it
 * whole and then its alpha as byte 0, its first byte on the big-endian console. The
 * alpha is written through ARGB_ALPHA, its byte in the native word (+0xC63 on a
 * little-endian host).
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it decodes a sentinel-aware duration, commits the cursor, sets
 * the colour to 0xFFC0C0C0, the count and base to the duration (zero maps to 1, the
 * sentinel to 30) and the phase to lbl_8034C208. Each tick (flag 2) it marks the
 * fade enabled, decrements the count and stores lbl_8034C200 * count / base; below
 * lbl_8034C204 it clears the alpha and the enabled word and returns 0, else the
 * alpha takes the truncated value and it returns 0 (disabled) when the count reaches
 * zero. Flag 8 clears the enabled word. It returns 1 otherwise.
 */

/* The alpha's byte in the native ARGB word at +0xC60. */

s32 script_cmd_fade_grey_out(u32 flags, ParserState *state)
{
    u16 masked_flags = flags;

    if (flags & 1) {
        u8 *cursor = (u8 *)HOST(state->cursor_1C) + 4;
        u32 parsed_value;
        u32 value;

        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            parsed_value = 0x7FFFFFFF;
        } else {
            parsed_value = (u32)ppc_fctiwz(script_eval_expression(&cursor));
        }
        state->cursor_1C = GUEST(cursor);

        value = parsed_value;
        *(u32 *)(*(BattleState *)&field_script_state).field_0C60 = 0xFFC0C0C0;
        if (value == 0) {
            value = 1;
        }
        if (value == 0x7FFFFFFF) {
            value = 30;
        }
        (*(BattleState *)&field_script_state).field_0C54 = value;
        (*(BattleState *)&field_script_state).field_0C50 = value;
        (*(BattleState *)&field_script_state).field_0C64 = -1.0f;
    }

    if (masked_flags & 2) {
        f32 progress;

        (*(BattleState *)&field_script_state).field_0C5C = 1;
        (*(BattleState *)&field_script_state).field_0C54 -= 1;
        progress =
            255.0f * ((f32)(*(BattleState *)&field_script_state).field_0C54 /
                            (f32)(*(BattleState *)&field_script_state).field_0C50);
        (*(BattleState *)&field_script_state).field_0C58 = progress;
        if (progress < 0.0f) {
            (*(BattleState *)&field_script_state).field_0C60[ARGB_ALPHA] = 0;
            (*(BattleState *)&field_script_state).field_0C5C = 0;
            return 0;
        }
        (*(BattleState *)&field_script_state).field_0C60[ARGB_ALPHA] = (u8)progress;
        if ((*(BattleState *)&field_script_state).field_0C54 == 0) {
            (*(BattleState *)&field_script_state).field_0C5C = 0;
            return 0;
        }
    }

    if (masked_flags & 8) {
        (*(BattleState *)&field_script_state).field_0C5C = 0;
        return 1;
    }
    return 1;
}

/* --- 0x801FEB08: script command 0xE5: merge the saved party block --- */

/*
 * Departure from the decomp: the
 * task record keeps its retail 0x34-byte layout (field_script_runtime_init allocates 0x180 of them
 * in 0x4E00 bytes), so its cursor at +0x1C is a guest address (guest.h), as in
 * script_command_parse's override; the decomp declares it a pointer, which moves it on a
 * 64-bit host. save_data_sum_category is defined void (void), so it is called through that
 * prototype instead of with the cursor as an extra argument.
 * Port rule: preserve retail ABI and data assumptions; "Recovered 2026-09-27
 * (batch 11)" (script_cmd_party_merge_saved); decision 0008.
 *
 * On parse (flag 1) it steps the cursor past the command word and calls save_data_sum_category.
 * It always returns 0.
 */

/*
 * Script command 0xE5 (script_opcode_table[0xE5], flags 1): consumes the command word
 * and merges the saved party block (save_data_sum_category takes no argument).
 */
int script_cmd_party_merge_saved(u32 active, ParserState* state) {
    u8* cursor;

    if (active & 1) {
        cursor = (u8*)HOST(state->cursor_1C);
        state->cursor_1C = GUEST(cursor + 4);
        save_data_sum_category();
    }
    return 0;
}

/* --- 0x801FEB40: script command 0xE4: restore the party from its saved copy --- */

/*
 * Departure from the decomp: the
 * task record keeps its retail 0x34-byte layout (field_script_runtime_init allocates 0x180 of them
 * in 0x4E00 bytes), so its cursor at +0x1C is a guest address (guest.h), as in
 * script_command_parse's override; the decomp declares it a pointer, which moves it on a
 * 64-bit host. party_swap_with_stored_copy is defined void (void), so it is called through that
 * prototype instead of with the cursor as an extra argument.
 * Port rule: preserve retail ABI and data assumptions; "Recovered 2026-09-27
 * (batch 11)" (script_cmd_party_restore); decision 0008.
 *
 * On parse (flag 1) it steps the cursor past the command word and calls party_swap_with_stored_copy.
 * It always returns 0.
 */

/*
 * Script command 0xE4 (script_opcode_table[0xE4], flags 1): consumes the command word
 * and restores the party from its saved copy (party_swap_with_stored_copy takes no argument).
 */
int script_cmd_party_restore(u32 active, ParserState* state) {
    u8* cursor;

    if (active & 1) {
        cursor = (u8*)HOST(state->cursor_1C);
        state->cursor_1C = GUEST(cursor + 4);
        party_swap_with_stored_copy();
    }
    return 0;
}

/* --- 0x801FEB78: script command 0xE3: remove a party member --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout (field_script_runtime_init allocates
 * 0x180 of them in 0x4E00 bytes), so its cursor at +0x1C is a guest address
 * (guest.h), as in script_command_parse's override; the decomp casts the u32 to a pointer,
 * which truncates a host address.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it reads the operand after the opcode word: the lbl_8034C1E0
 * sentinel float means 0x7FFFFFFF, otherwise it evaluates an expression
 * (script_eval_expression). It commits the cursor and removes that party member (party_member_leave_with_equipment).
 * It always returns 0.
 */

/*
 * Script command handler (descriptor script_opcode_table[0xE3], flags 1): message 1 = parse
 * (script_command_parse), 2 = per-tick update (field_script_runtime_tick), 8 = destruct gate.
 * Removes party member `value` (party_member_leave_with_equipment, party_remove_member_with_equipment path).
 */
s32 script_cmd_party_remove_e3(u32 flags, ParserState* state) {
    u8* cursor;
    s32 value;

    if (flags & 1) {
        cursor = (u8*)HOST(state->cursor_1C) + 4;
        if (3.4028235e38f == *(f32*)cursor) {
            cursor += 4;
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        state->cursor_1C = GUEST(cursor);
        party_member_leave_with_equipment(value);
    }

    return 0;
}

/* --- 0x801FEBFC: script command 0x9E: remove a party member --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout (field_script_runtime_init allocates
 * 0x180 of them in 0x4E00 bytes), so its cursor at +0x1C is a guest address
 * (guest.h), as in script_command_parse's override; the decomp casts the u32 to a pointer,
 * which truncates a host address.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it reads the operand after the opcode word: the lbl_8034C1E0
 * sentinel float means 0x7FFFFFFF, otherwise it evaluates an expression
 * (script_eval_expression). It steps the cursor past the operand and removes that party member
 * (party_member_leave, the party_remove_member path). It always returns 0.
 */

s32 script_cmd_party_remove(u32 flags, ParserState* state) {
    u8* cursor;
    s32 value;

    if (flags & 1) {
        cursor = (u8*)HOST(state->cursor_1C) + 4;
        if (3.4028235e38f == *(f32*)cursor) {
            cursor += 4;
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        state->cursor_1C = GUEST(cursor);
        party_member_leave(value);
    }

    return 0;
}

/* --- 0x801FEC80: script command 0x9D: add a party member --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout (field_script_runtime_init allocates
 * 0x180 of them in 0x4E00 bytes), so its cursor at +0x1C is a guest address
 * (guest.h), as in script_command_parse's override; the decomp casts the u32 to a pointer,
 * which truncates a host address.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it reads the operand after the opcode word: the lbl_8034C1E0
 * sentinel float means 0x7FFFFFFF, otherwise it evaluates an expression
 * (script_eval_expression). It steps the cursor past the operand and adds that party member
 * (party_member_join: registers a new member or re-adds a returning one). It always
 * returns 0.
 */

s32 script_cmd_party_add(u32 flags, ParserState* state) {
    u8* cursor;
    s32 value;

    if (flags & 1) {
        cursor = (u8*)HOST(state->cursor_1C) + 4;
        if (3.4028235e38f == *(f32*)cursor) {
            cursor += 4;
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        state->cursor_1C = GUEST(cursor);
        party_member_join(value);
    }

    return 0;
}

/* --- 0x801FED04: script command 0x9C: apply the selected route snapshot --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout (field_script_runtime_init
 * allocates 0x180 of them in 0x4E00 bytes), so its cursor at +0x1C is a guest
 * address (guest.h), as in script_command_parse's override; the decomp declares it u8 *, an
 * 8-byte field on the host.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it steps the cursor over the command word and applies the
 * selected route snapshot (saved_pose_apply, which ignores the cursor it is passed). It
 * always returns 0.
 */

int script_cmd_apply_route_snapshot(u32 active, ScriptCmdPublishWarpStateState *state) {
    u8 *cursor;

    if (active & 1) {
        cursor = (u8 *)HOST(state->cursor1C);
        state->cursor1C = GUEST(cursor + 4);
        saved_pose_apply(cursor);
    }
    return 0;
}

/* --- 0x801FED3C: script command: command 0xEA, which only yields --- */

/*
 * Script command 0xEA (script_opcode_table[0xEA], flags 0): consumes the command word
 * and does nothing else; the chain stops until the next tick.
 */
/*
 * script_cmd_ea_yield: script command: command 0xEA, which only yields.
 *
 * Game: does nothing but end the script's run for this tick.
 * In: flags (the message: 1 parse, 2 tick, 8 end), state (the script task record; its cursor at
 *   +0x1C).
 * Out: the handler's answer to the message (field_script_runtime_tick reads it: 0 lets the script
 *   go on).
 * Side effects: none. Steps the cursor past the command.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s32 script_cmd_ea_yield(u32 flags, ScriptCmdEaYieldState *state) {
    if (flags & 1) {
        state->value += 4; /* record cursor at +0x1C */
    }

    return 0;
}

/* --- 0x801FED58: script command: ask for the route transition and wait (0x8A) --- */

/*
 * Script command handler (descriptor script_opcode_table[0x8A], flags 0): message 1 = parse
 * (script_command_parse), 2 = per-tick update (field_script_runtime_tick), 8 = destruct gate.
 * Requests the route transition (route_transition_request -> save_requested = 1) and blocks
 * until save_requested returns to 0.
 */
/*
 * script_cmd_route_transition_wait: script command: ask for the route transition and wait (0x8A).
 *
 * Game: calls route_transition_request, which sets save_requested, and holds the script until that word returns
 *   to 0.
 * In: flags (the message: 1 parse, 2 tick, 8 end), state (the script task record; its cursor at
 *   +0x1C).
 * Out: the handler's answer to the message (field_script_runtime_tick reads it: 0 lets the script
 *   go on).
 * Side effects: starts the transition. Steps the cursor past the command.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s32 script_cmd_route_transition_wait(u32 flags, ScriptCmdRouteTransitionWaitState *state) {
    u16 masked_flags;
    u32 value;

    masked_flags = flags;
    if (flags & 1) {
        value = state->cursor;
        state->cursor = value + 4;
        route_transition_request(value);
        return 1;
    }

    if ((masked_flags & 2) && (save_requested == 0)) {
        return 0;
    }

    if (masked_flags & 8) {
        return 0;
    }

    return 1;
}

/* --- 0x801FEDC8: script command 0x2C: a stub that answers 1 --- */

/*
 * Script command 0x2C stub (script_opcode_table[0x2C], flags 1, kind 6): answers 1 to
 * every message without consuming the command word.
 */
/*
 * script_cmd_2c_stub: script command 0x2C: a stub that answers 1.
 *
 * Game: answers 1 to every message without consuming the command word.
 * In: none.
 * Out: 1.
 * Side effects: none.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
int script_cmd_2c_stub(void) {
    return 1;
}

/* --- 0x801FEDD0: script command: start the audio stream (0xD8) --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout (field_script_runtime_init allocates 0x180 of
 * them in 0x4E00 bytes), so its cursor at +0x1C is a guest address (guest.h), as in
 * script_command_parse's override; the decomp casts the u32 to a pointer, which truncates a
 * host address.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it reads the operand after the opcode word: the lbl_8034C1E0
 * sentinel float means 0x7FFFFFFF, otherwise it evaluates an expression
 * (script_eval_expression). It steps the cursor past the operand and calls audio_stream_start_request (stream
 * start), which ignores the value. It always returns 0.
 */

/*
 * script_cmd_audio_stream_start: script command: start the audio stream (0xD8).
 *
 * Game: reads one operand, which the callee ignores, and calls audio_stream_start_request.
 * In: flags (the message: 1 parse, 2 tick, 8 end), state (the script task record; its cursor at
 *   +0x1C).
 * Out: the handler's answer to the message (field_script_runtime_tick reads it: 0 lets the script
 *   go on).
 * Side effects: asks for the stream to start. Steps the cursor past the command.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s32 script_cmd_audio_stream_start(u32 flags, ScriptCmdParentOffState *state) {
    u8 *cursor;
    s32 value;

    if (flags & 1) {
        cursor = (u8 *)HOST(state->cursor) + 4;
        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7fffffff;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        state->cursor = GUEST(cursor);
        audio_stream_start_request(value);
    }

    return 0;
}

/* --- 0x801FEE54: script command: request a sound stream --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout (field_script_runtime_init allocates 0x180 of
 * them in 0x4E00 bytes), so its cursor at +0x1C is a guest address (guest.h), as in
 * script_command_parse's override; the decomp casts the u32 to a pointer, which truncates a
 * host address. The string offset is added to the cursor as an s32, as in
 * script_cmd_goto's override: a zero-extended u32 would move a 64-bit pointer 4 GiB on.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it reads the mode operand after the opcode word (the
 * lbl_8034C1E0 sentinel float means 0x7FFFFFFF, otherwise an expression,
 * script_eval_expression), then the offset word of the file-name suffix, relative to that word.
 * It steps the cursor past both and requests the stream "/sound/<suffix>"
 * (audio_stream_request_by_name: mode 0 at 22050 Hz, mode 1 at 44100 Hz). It always returns 0.
 */

s32 script_cmd_request_stream(u32 flags, ScriptCmdRequestStreamState *state) {
    u8 *cursor;
    s32 value;
    u8 *target;

    if (flags & 1) {
        cursor = (u8 *)HOST(state->cursor) + 4;
        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        target = cursor + (s32)*(u32 *)cursor;
        cursor += 4;
        state->cursor = GUEST(cursor);
        audio_stream_request_by_name(value, target);
    }

    return 0;
}

/* --- 0x801FEEE8: script command 0x3A: only logs "scptDELL BG: SYNTAX ERROR!!!" --- */

/*
 * Script command 0x3A (flags 1): logs "scptDELL BG: SYNTAX ERROR!!!" and does
 * not consume the command word.
 */
/*
 * script_cmd_delete_bg_stub: script command 0x3A: only logs "scptDELL BG: SYNTAX ERROR!!!".
 *
 * Game: a command with no body left in this build: it passes the message to the compiled-out debug
 *   print and does not consume the command word.
 * In: none.
 * Out: 0.
 * Side effects: none.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
int script_cmd_delete_bg_stub(void) {
    debug_print_compiled_out(script_cmd_delete_bg_stub_message);
    return 0;
}

/* --- 0x801FEF18: script command 0x39: only logs "scptINS BG: SYNTAX ERROR!!!" --- */

/*
 * Script command 0x39 (flags 1): logs "scptINS BG: SYNTAX ERROR!!!" and does
 * not consume the command word.
 */
/*
 * script_cmd_insert_bg_stub: script command 0x39: only logs "scptINS BG: SYNTAX ERROR!!!".
 *
 * Game: a command with no body left in this build: it passes the message to the compiled-out debug
 *   print and does not consume the command word.
 * In: none.
 * Out: 0.
 * Side effects: none.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
int script_cmd_insert_bg_stub(void) {
    debug_print_compiled_out(script_cmd_insert_bg_stub_message);
    return 0;
}

/* --- 0x801FEF48: script command 0x73: start the default route-warp load --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout (field_script_runtime_init
 * allocates 0x180 of them in 0x4E00 bytes), so its cursor at +0x1C is a guest
 * address (guest.h), as in script_command_parse's override; the decomp declares it u8 *, an
 * 8-byte field on the host.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it steps the cursor over the command word and starts the
 * default route-warp load of me002z.sct (warp_request_default_stage, which ignores the cursor it is
 * passed). It always returns 0.
 */

int script_cmd_default_warp_load(u32 active, ScriptCmdPublishWarpStateState *state) {
    u8 *cursor;

    if (active & 1) {
        cursor = (u8 *)HOST(state->cursor1C);
        state->cursor1C = GUEST(cursor + 4);
        warp_request_default_stage(cursor);
    }
    return 0;
}

/* --- 0x801FEF80: script command: select a collision resource entry --- */

/*
 * Departure from the decomp: the task record keeps
 * its retail 0x34-byte layout (field_script_runtime_init allocates 0x180 of them in 0x4E00 bytes),
 * so its cursor at +0x1C is a guest address (guest.h), as in script_command_parse's override;
 * the decomp reads the slot as a host pointer, which takes the cursor and the next
 * word as one address.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On the parse message (bit 0) it reads the command's operands after the command
 * word, stores the cursor back and hands the operands to collision_resource_select_entry.
 */

static inline s32 ReadInteger(u8 **cursor)
{
    if (3.4028235e38f == *(f32 *)*cursor) {
        *cursor += 4;
        return 0x7FFFFFFF;
    }
    return ppc_fctiwz(script_eval_expression(cursor));
}

/*
 * script_cmd_collision_select_entry: script command: select a collision resource entry.
 *
 * Game: reads two values and calls collision_resource_select_entry(0xFFFF, first, second).
 * In: flags (the message: 1 parse, 2 tick, 8 end), state (the script task record; its cursor at
 *   +0x1C).
 * Out: the handler's answer to the message (field_script_runtime_tick reads it: 0 lets the script
 *   go on).
 * Side effects: selects the entry. Steps the cursor past the command.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s32 script_cmd_collision_select_entry(u32 flags, u8 *state)
{
    GuestPtr *state_cursor = (GuestPtr *)(state + 0x1C);

    if ((flags & 1) != 0) {
        u8 *cursor = (u8 *)HOST(*state_cursor) + 4;
        u16 second;
        s16 third;

        second = (u16)ReadInteger(&cursor);
        third = (s16)ReadInteger(&cursor);
        *state_cursor = GUEST(cursor);
        collision_resource_select_entry(0xFFFF, second, third);
    }
    return 0;
}

/* --- 0x801FF05C: script command: wait for a named file to load --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout (field_script_runtime_init allocates
 * 0x180 of them in 0x4E00 bytes), so its cursor at +0x1C and the file-name pointer
 * it keeps at +0x30 are guest addresses (guest.h), as in script_command_parse's override; the
 * decomp casts the u32 cursor to a pointer, which truncates a host address, and
 * declares +0x30 void *, an 8-byte field on the host. The name offset is added to
 * the cursor as an s32, as in script_cmd_goto's override: a zero-extended u32 would move
 * a 64-bit pointer 4 GiB on.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it reads the offset word after the opcode word, keeps the name
 * it points to (relative to that word) at +0x30, clears +0x04 and steps the cursor
 * past the word. On update (flag 2) it returns 0 and clears +0x30 once named_file_take_if_loaded
 * reports the named file loaded; on destruct (flag 8) it returns 0. Otherwise it
 * returns 1 (keep waiting). Unlike script_cmd_request_file_wait it does not request the file.
 */

s32 script_cmd_wait_file(u32 flags, RouteParserState *state) {
    u16 masked_flags;
    u8 *base;
    u8 *payload;
    void *route_handle;

    masked_flags = flags;
    if (flags & 1) {
        base = (u8 *)HOST(state->cursor_1C);
        payload = base + 4;
        route_handle = payload + (s32)*(u32 *)(base + 4);
        state->cursor_1C = GUEST(payload + 4);
        state->field_04 = 0;
        state->route_handle_30 = GUEST(route_handle);
    }

    if ((masked_flags & 2) && (named_file_take_if_loaded(HOST(state->route_handle_30)) == 1)) {
        state->route_handle_30 = 0;
        return 0;
    }

    if (masked_flags & 8) {
        return 0;
    }

    return 1;
}

/* --- 0x801FF0F8: script command: release a named file --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout (field_script_runtime_init
 * allocates 0x180 of them in 0x4E00 bytes), so its cursor at +0x1C is a guest
 * address (guest.h), as in script_command_parse's override; the decomp declares it u8 *, an
 * 8-byte field on the host. The name offset is added as an s32, as in script_cmd_goto's
 * override: a zero-extended u32 would move a 64-bit pointer 4 GiB on.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it reads the offset word after the opcode word, steps the cursor
 * past it and releases the lookup entry named by the string it points to (relative to
 * that word; field_data_unload_base_name). It always returns 0.
 */

/*
 * script_cmd_release_file: script command: releases a named file's lookup entry.
 *
 * Game: an event unloading a file it no longer needs, such as a028ea07.mld after the crystal
 *   vision.
 * In: flags (acts on 1, parse); stream, the 0x34-byte script task record (cursor at +0x1C).
 * Out: 0.
 * Side effects: steps the cursor past the offset word; releases the entry (field_data_unload_base_name), which
 *   frees the file and kills its tasks (field_data_release_path -> field_data_teardown -> task_release).
 * Confirmed: a release run under lldb caught it unloading a028ea07.mld at frame 30937
 *   (the development notes, PR #46).
 */
int script_cmd_release_file(u32 flags, ScriptCmdLoadPairTableParserState *stream) {
    if (flags & 1) {
        u8 *cursor = (u8 *)HOST(stream->cursor);
        u8 *payload = cursor + 4;
        u32 size = *(u32 *)(cursor + 4);

        stream->cursor = GUEST(payload + 4);
        field_data_unload_base_name(payload + (s32)size);
    }
    return 0;
}

/* --- 0x801FF13C: script command 0x17: request a named file and wait until it is loaded --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout
 * (field_script_runtime_init allocates 0x180 of them in 0x4E00 bytes), so its cursor at +0x1C and
 * the file-name pointer it keeps at +0x30 are guest addresses (guest.h), as in
 * script_command_parse's override; the decomp casts the u32 cursor to a pointer, which
 * truncates a host address, and declares +0x30 void *, an 8-byte field on the host.
 * The name offset is added to the cursor as an s32, as in script_cmd_goto's override: a
 * zero-extended u32 would move a 64-bit pointer 4 GiB on.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it reads the offset word after the opcode word, steps the cursor
 * past it, requests the file named by the string it points to (relative to that
 * word; named_file_request) and keeps the name at +0x30. On update (flag 2) it returns 0 and
 * clears +0x30 once named_file_take_if_loaded reports the file loaded; on destruct (flag 8) it
 * returns 0. Otherwise it returns 1 (keep waiting).
 */

s32 script_cmd_request_file_wait(u32 flags, ScriptCmdRequestFileWaitState *state) {
    u16 masked_flags;
    u8 *base;
    u8 *cursor;
    u32 offset;
    void *route_handle;

    masked_flags = flags;
    if (flags & 1) {
        base = (u8 *)HOST(state->cursor);
        cursor = base + 4;
        offset = *(u32 *)(base + 4);
        state->cursor = GUEST(cursor + 4);
        route_handle = cursor + (s32)offset; /* name string, offset relative to the offset word */
        named_file_request((char *)route_handle);
        state->route_handle = GUEST(route_handle); /* +0x30 holds the name, not a handle */
    }

    if ((masked_flags & 2) && (named_file_take_if_loaded(HOST(state->route_handle)) == 1)) {
        state->route_handle = 0;
        return 0;
    }

    if (masked_flags & 8) {
        return 0;
    }

    return 1;
}

/* --- 0x801FF1E0: script command 0x43: only logs "scptKill: SYNTAX ERROR!!!" --- */

/*
 * Script command 0x43 (flags 0): logs "scptKill: SYNTAX ERROR!!!" and does
 * not consume the command word.
 */
/*
 * script_cmd_kill_stub: script command 0x43: only logs "scptKill: SYNTAX ERROR!!!".
 *
 * Game: a command with no body left in this build: it passes the message to the compiled-out debug
 *   print and does not consume the command word.
 * In: none.
 * Out: 0.
 * Side effects: none.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
int script_cmd_kill_stub(void) {
    debug_print_compiled_out(script_cmd_kill_stub_message);
    return 0;
}

/* --- 0x801FF210: script command: encounter_request_battle with four integer operands --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout (field_script_runtime_init
 * allocates 0x180 of them in 0x4E00 bytes), so its cursor at +0x1C is a guest address
 * (guest.h), as in script_command_parse's override; the decomp casts the u32 to a pointer,
 * which truncates a host address.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it reads four operands after the opcode word (each the
 * lbl_8034C1E0 sentinel float, meaning 0x7FFFFFFF, or an expression, script_eval_expression),
 * steps the cursor past them, passes them to encounter_request_battle and clears the record's
 * +0x04 flags. It always returns 0.
 */

s32 script_cmd_request_battle(u32 flags, ScriptCmdRequestBattleState *state)
{
    u8 *cursor;
    s32 value;
    s32 setup_event;
    s32 event;
    s32 battle_index;
    s32 transition;

    if (flags & 1) {
        cursor = (u8 *)HOST(state->cursor) + 4;
        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        setup_event = value;

        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        event = value;

        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        battle_index = value;

        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        transition = value;

        state->cursor = GUEST(cursor);
        encounter_request_battle(setup_event, event, battle_index, transition);
        skies_event_battle(setup_event, event, battle_index, transition); /* skies: --trace-events */
        state->field_04 = 0;
    }

    return 0;
}

/* --- 0x801FF380: script command: set a value on a looked-up object's active member --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout
 * (field_script_runtime_init allocates 0x180 of them in 0x4E00 bytes), so its cursor at +0x1C is a
 * guest address (guest.h), as in script_command_parse's override; the decomp casts the u32 to
 * a pointer, which truncates a host address. The object field_index_spawned_object returns is a
 * task, whose object is slot 0 of the host header (task.h), not retail +0x24; that
 * actor (a 0x270-byte payload) keeps its retail layout (decision 0009), so its script
 * state slot (+0x1D8) is a guest address read with HOST().
 * Port rule: preserve retail ABI and data assumptions; decisions 0008 and 0009.
 *
 * On parse (flag 1) it reads a value and an identifier after the opcode word (each
 * the lbl_8034C1E0 sentinel float, meaning 0x7FFFFFFF, or an expression,
 * script_eval_expression) and steps the cursor past them. When the identifier names an object
 * (field_index_spawned_object) whose member at +0x24 is active (+0x26C == 1), it stores the value at
 * +0x1A0 of the member's +0x1D8 target. It always returns 0.
 */

s32 script_cmd_set_member_value(u32 flags, ScriptCmdLoadPairTableParserState *state) {
    if ((flags & 1) != 0) {
        u8 *cursor = (u8 *)HOST(state->cursor) + 4;
        s32 value;
        s32 identifier;
        u8 *record;

        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            identifier = 0x7FFFFFFF;
        } else {
            identifier = ppc_fctiwz(script_eval_expression(&cursor));
        }
        state->cursor = GUEST(cursor);

        record = field_index_spawned_object(identifier);
        if (record != 0) {
            u8 *member = (u8 *)((SkiesTask *)record)->slots[0];
            if (member != 0 && *(u8 *)(member + 0x26C) == 1) {
                u8 *target = HOST(*(GuestPtr *)(member + 0x1D8));
                *(s32 *)(target + 0x1A0) = value;
            }
        }
    }
    return 0;
}

/* --- 0x801FF470: script command: activate a looked-up object's member list --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout
 * (field_script_runtime_init allocates 0x180 of them in 0x4E00 bytes), so its cursor at +0x1C is a
 * guest address (guest.h), as in script_command_parse's override; the decomp casts the u32 to
 * a pointer, which truncates a host address. memcpy takes the GameCube's u32 length
 * (the prelude routes it to skies_memcpy) instead of an unsigned long. The actor
 * (a 0x270-byte payload, slot 0 of the task field_index_spawned_object returns, at host +0x28 as
 * task.h has it) keeps its retail layout, so its field record slot (+0x1C8) holds a
 * guest address, as does the record's parameter list (+0x10); both are read through
 * HOST().
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * On parse (flag 1) it reads an identifier after the opcode word (the lbl_8034C1E0
 * sentinel float means 0x7FFFFFFF, otherwise an expression, script_eval_expression) and steps
 * the cursor past it. When the identifier names an object (field_index_spawned_object), it copies
 * the count-prefixed id list of its member (+0x24, +0x1C8, +0x10) into a heap-1
 * block, zeroes repeated ids, and for each remaining id whose actor is active
 * (actor_find_by_id, +0x26C == 1) calls script_task_queue_tag0d; then it frees the copy. It always
 * returns 0.
 */

static inline Member *record_member(Record *record)
{
    Member *member;

    member = record->member_24;
    return member;
}

static inline u32 *member_list(Member *member)
{
    return (u32 *)HOST(((MemberData *)HOST(member->data_1C8))->list_10);
}

static inline u32 list_size(u32 *list)
{
    u32 size;

    size = list[0] * sizeof(u32);
    return size;
}

static inline void activate_members(u32 *copy, s32 count)
{
    s32 k;
    u16 member_identifier;
    u32 *p;
    Resolved *resolved;

    p = copy + 1;
    for (k = 1; k < count - 1; k += 2) {
        member_identifier = *p;
        if (member_identifier != 0) {
            resolved = ((Resolved * (*)(unsigned int))actor_find_by_id)(member_identifier);
            if (resolved != 0 && resolved->active_26C == 1) {
                script_task_queue_tag0d(member_identifier);
            }
        }
        p += 2;
    }
}

s32 script_cmd_activate_members(u32 flags, ScriptCmdLoadPairTableParserState *state) {
    if ((flags & 1) != 0) {
        u8 *cursor = (u8 *)HOST(state->cursor);
        s32 identifier;
        Record *record;

        cursor += 4;
        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            identifier = 0x7FFFFFFF;
        } else {
            identifier = ppc_fctiwz(script_eval_expression(&cursor));
        }
        state->cursor = GUEST(cursor);

        record = ((Record * (*)(int))field_index_spawned_object)((u16)identifier);
        if (record != 0) {
            Member *member;
            s32 count;
            u32 size;
            u32 *copy;
            u32 *list;
            s32 i;
            s32 j;

            member = record_member(record);
            list = member_list(member);
            count = list[0];
            size = list_size(list);
            copy = arena_allocate_counted_list0(1, size);
            memcpy(copy, member_list(member) + 1, size);
            for (i = 1; i < count - 1; i += 2) {
                for (j = i + 2; j < count - 1; j += 2) {
                    if (copy[i] == copy[j]) {
                        copy[j] = 0;
                    }
                }
            }
            activate_members(copy, count);
            if (copy != 0) {
                arena_free_list0(copy);
            }
        }
    }
    return 0;
}

/* --- 0x801FF604: notify the actors an actor's record names, in a script command --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout, so its
 * cursor (+0x1C) is a guest address into the script body, read with HOST() and stored
 * with GUEST() (the decomp cast it through a u32); the object field_index_spawned_object returns is
 * the record's task, whose object is slot 0 of the host header (task.h); the member
 * actor keeps its retail layout, so its field record (+0x1C8) and the record's
 * parameter list (+0x10) are guest addresses. porting rules: "ABI and data assumptions
 * to preserve now"; Decision 0008 and Decision 0009.
 *
 * On the parse message reads an id (the sentinel lbl_8034C1E0 stands for 0x7FFFFFFF,
 * else an expression) and finds its task (field_index_spawned_object); for each id in that actor's
 * parameter list (every other word from the second) whose actor (actor_find_by_id) has
 * +0x26C set to 1, calls script_prerequisite_queue with the id. Returns 0.
 */

s32 script_notify_record_actors(u32 flags, ScriptCmdLoadPairTableParserState *state) {
    if ((flags & 1) != 0) {
        u8 *cursor = (u8 *)HOST(state->cursor);
        s32 identifier;
        u8 *record;

        cursor += 4;
        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            identifier = 0x7FFFFFFF;
        } else {
            identifier = ppc_fctiwz(script_eval_expression(&cursor));
        }
        state->cursor = GUEST(cursor);

        record = ((u8 * (*)(int))field_index_spawned_object)((u16)identifier);
        if (record != 0) {
            s32 end;
            s32 offset;
            s32 index;
            u8 *member;
            s32 *list;

            member = (u8 *)((SkiesTask *)record)->slots[0];
            index = 1;
            offset = 4;
            list = (s32 *)HOST(*(GuestPtr *)((u8 *)HOST(*(GuestPtr *)(member + 0x1C8)) + 0x10));
            end = list[0] - 1;

            while (index < end) {
                s32 raw_identifier;
                u16 member_identifier;
                u8 *resolved;

                list = (s32 *)HOST(*(GuestPtr *)((u8 *)HOST(*(GuestPtr *)(member + 0x1C8)) + 0x10));
                if (list[0] > index) {
                    list = (s32 *)((u8 *)list + offset);
                    raw_identifier = list[1];
                } else {
                    raw_identifier = 0;
                }
                member_identifier = (u16)raw_identifier;
                resolved = actor_find_by_id(member_identifier);
                if (resolved != 0 && *(u8 *)(resolved + 0x26C) == 1) {
                    script_prerequisite_queue(member_identifier);
                }
                offset += 8;
                index += 2;
            }
        }
    }
    return 0;
}

/* --- 0x801FF714: script command: queue type 9 requests with tag 2, record flag set --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout (field_script_runtime_init
 * allocates 0x180 of them in 0x4E00 bytes), so its cursor at +0x1C is a guest address
 * (guest.h), as in script_command_parse's override. The decomp declares the cursor u32 and
 * casts it to a pointer (which truncates a host address), and declares the request
 * words +0x0C, +0x20..+0x2C and the block slot +0x30 as pointers (8 bytes each on the
 * host). Here +0x0C, +0x2C (the block, as script_command_post_object links it) and +0x30 hold guest
 * addresses, +0x20..+0x28 (type, identifier, tagged id) are u32, and +0x08 is the s32
 * success flag field_message_post returns (1 queued, 0 queue full); the retry passes the
 * four words to field_message_post as the u32s it takes.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it reads a count after the opcode word, then for each of that
 * many id operands (the lbl_8034C1E0 sentinel float, meaning 0x7FFFFFFF, or an
 * expression, script_eval_expression) allocates a 0x44-byte block from heap 1 (warning when that
 * fails), keeps it at +0x30, stores the id in it, prepares a type-9 request with tag
 * 2 (script_command_post_object) and inserts a copy of the record (script_task_record_insert). It sets +0x04 to 1,
 * steps the cursor past the operands and returns 0. On update (flag 2) it retries a
 * request that did not queue (warning on the fifth try) and returns 0 once the
 * block's state reaches 2; on destruct (flag 8) it returns 0. Otherwise it returns 1.
 */

/*
 * script_cmd_queue_type9_tag2_flagged: script command: queue type 9 requests with tag 2, record flag set.
 *
 * Game: reads a count and that many object ids; for each allocates a 0x44-byte block, posts a type
 *   9 request with tag 2 for the object (script_command_post_object) and inserts a copy of the
 *   record. The record's word +4 is left 1. On later ticks it retries a request the queue refused
 *   and ends once the block's state reaches 2.
 * In: flags (the message: 1 parse, 2 tick, 8 end), state (the script task record; its cursor at
 *   +0x1C).
 * Out: the handler's answer to the message (field_script_runtime_tick reads it: 0 lets the script
 *   go on).
 * Side effects: allocates blocks, posts field messages and inserts script task records. Steps the
 *   cursor past the command.
 * Confirmed: read from the code and the decompiled source; not traced in a run; what a
 *   type 9 request does to the object is not worked out
 */
s32 script_cmd_queue_type9_tag2_flagged(u32 flags, ScriptCmdQueueType9Tag2FlaggedState *state) {
    u16 flag_bits;
    FieldPuzzleMessageBlock *block;
    u8 *cursor;
    u8 *values;
    s32 index;
    s32 count;
    s32 value;

    flag_bits = (u16)flags;

    if (flags & 1) {
        cursor = (u8 *)HOST(state->cursor);
        values = (cursor += 4);
        cursor += 4;
        count = *(s32 *)values;
        index = 0;
        while (index < count) {
            block = arena_allocate_counted_list0(1, 0x44);
            if (block == 0) {
                debug_print_compiled_out(script_cmd_queue_type9_tag2_message1, index);
            }
            state->block = GUEST(block);
            block->field_00 = 0;

            if (3.4028235e38f == *(f32 *)cursor) {
                cursor += 4;
                value = 0x7FFFFFFF;
            } else {
                value = ppc_fctiwz(script_eval_expression(&cursor));
            }
            block->identifier = (u16)value;
            block->sub = block->identifier;
            script_command_post_object(state, 9, block->identifier, 2,
                        (*(FieldScriptState *)&field_script_state).next_id, block);
            state->active = 1;
            state->retry_count = 0;
            script_task_record_insert(state);
            index++;
        }
        state->index = 1;
        state->cursor = GUEST(cursor);
        return 0;
    }

    if (flag_bits & 2) {
        block = (FieldPuzzleMessageBlock *)HOST(state->block);
        if (state->handle == 0) {
            state->handle = field_message_post(state->handle_arg0, state->handle_arg1,
                                        state->handle_arg2, state->handle_arg3);
            state->retry_count++;
            if (state->retry_count == 5) {
                debug_print_compiled_out(script_cmd_queue_type9_tag2_message2);
            }
        } else if (block->field_00 == 2) {
            return 0;
        }
    }

    if (flag_bits & 8) {
        return 0;
    }
    return 1;
}

/* --- 0x801FF8D4: script command: queue type 9 requests with tag 1, record flag set --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout (field_script_runtime_init
 * allocates 0x180 of them in 0x4E00 bytes), so its cursor at +0x1C is a guest address
 * (guest.h), as in script_command_parse's override. The decomp declares the cursor u32 and
 * casts it to a pointer (which truncates a host address), and declares the request
 * words +0x0C, +0x20..+0x2C and the block slot +0x30 as pointers (8 bytes each on the
 * host). Here +0x0C, +0x2C (the block, as script_command_post_object links it) and +0x30 hold guest
 * addresses, +0x20..+0x28 (type, identifier, tagged id) are u32, and +0x08 is the s32
 * success flag field_message_post returns (1 queued, 0 queue full); the retry passes the
 * four words to field_message_post as the u32s it takes.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it reads a count after the opcode word, then for each of that
 * many id operands (the lbl_8034C1E0 sentinel float, meaning 0x7FFFFFFF, or an
 * expression, script_eval_expression) allocates a 0x44-byte block from heap 1, keeps it at
 * +0x30, stores the id in it, prepares a type-9 request with tag 1 (script_command_post_object) and
 * inserts a copy of the record (script_task_record_insert). It sets +0x04 to 1, steps the cursor
 * past the operands and returns 0. On update (flag 2) it retries a request that did
 * not queue and returns 0 once the block's state reaches 2; on destruct (flag 8) it
 * returns 0. Otherwise it returns 1.
 */

/*
 * script_cmd_queue_type9_tag1_flagged: script command: queue type 9 requests with tag 1, record flag set.
 *
 * Game: reads a count and that many object ids; for each allocates a 0x44-byte block, posts a type
 *   9 request with tag 1 for the object (script_command_post_object) and inserts a copy of the
 *   record. The record's word +4 is left 1. On later ticks it retries a request the queue refused
 *   and ends once the block's state reaches 2.
 * In: flags (the message: 1 parse, 2 tick, 8 end), state (the script task record; its cursor at
 *   +0x1C).
 * Out: the handler's answer to the message (field_script_runtime_tick reads it: 0 lets the script
 *   go on).
 * Side effects: allocates blocks, posts field messages and inserts script task records. Steps the
 *   cursor past the command.
 * Confirmed: read from the code and the decompiled source; not traced in a run; what a
 *   type 9 request does to the object is not worked out
 */
s32 script_cmd_queue_type9_tag1_flagged(u32 flags, ScriptCmdQueueType9Tag1FlaggedState *state) {
    u16 flag_bits;
    ScriptCmdQueueType9Tag1FlaggedBlock *block;
    u8 *cursor;
    u8 *values;
    s32 index;
    s32 count;
    s32 value;

    flag_bits = (u16)flags;

    if (flags & 1) {
        cursor = (u8 *)HOST(state->cursor);
        values = (cursor += 4);
        cursor += 4;
        count = *(s32 *)values;
        index = 0;
        while (index < count) {
            block = arena_allocate_counted_list0(1, 0x44);
            state->block = GUEST(block);
            block->state = 0;

            if (3.4028235e38f == *(f32 *)cursor) {
                cursor += 4;
                value = 0x7FFFFFFF;
            } else {
                value = ppc_fctiwz(script_eval_expression(&cursor));
            }
            block->identifier = (u16)value;
            block->identifier_copy = block->identifier;
            script_command_post_object(state, 9, block->identifier, 1,
                        field_script_state.next_id, block);
            state->active = 1;
            state->retry_count = 0;
            script_task_record_insert(state);
            index++;
        }
        state->cursor = GUEST(cursor);
        state->index = 1;
        return 0;
    }

    if (flag_bits & 2) {
        block = (ScriptCmdQueueType9Tag1FlaggedBlock *)HOST(state->block);
        if (state->handle == 0) {
            state->handle = field_message_post(state->handle_arg0, state->handle_arg1,
                                        state->handle_arg2, state->handle_arg3);
            state->retry_count++;
        } else if (block->state == 2) {
            return 0;
        }
    }

    if (flag_bits & 8) {
        return 0;
    }
    return 1;
}

/* --- 0x801FFA60: script command: queue type 9 requests with tag 2 --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout (field_script_runtime_init
 * allocates 0x180 of them in 0x4E00 bytes), so its cursor at +0x1C is a guest address
 * (guest.h), as in script_command_parse's override. The decomp declares the cursor u32 and
 * casts it to a pointer (which truncates a host address), and declares the request
 * words +0x0C, +0x20..+0x2C and the block slot +0x30 as pointers (8 bytes each on the
 * host). Here +0x0C, +0x2C (the block, as script_command_post_object links it) and +0x30 hold guest
 * addresses, +0x20..+0x28 (type, identifier, tagged id) are u32, and +0x08 is the s32
 * success flag field_message_post returns (1 queued, 0 queue full); the retry passes the
 * four words to field_message_post as the u32s it takes.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it reads a count after the opcode word, then for each of that
 * many id operands (the lbl_8034C1E0 sentinel float, meaning 0x7FFFFFFF, or an
 * expression, script_eval_expression) allocates a 0x44-byte block from heap 1 (warning when that
 * fails), keeps it at +0x30, stores the id in it, prepares a type-9 request with tag
 * 2 (script_command_post_object) and inserts a copy of the record (script_task_record_insert). It sets +0x04 to 0,
 * steps the cursor past the operands and returns 0. On update (flag 2) it retries a
 * request that did not queue (warning on the fifth try) and returns 0 once the
 * block's state reaches 2; on destruct (flag 8) it returns 0. Otherwise it returns 1.
 */

/*
 * script_cmd_queue_type9_tag2: script command: queue type 9 requests with tag 2.
 *
 * Game: reads a count and that many object ids; for each allocates a 0x44-byte block, posts a type
 *   9 request with tag 2 for the object (script_command_post_object) and inserts a copy of the
 *   record. The record's word +4 is left 0. On later ticks it retries a request the queue refused
 *   and ends once the block's state reaches 2.
 * In: flags (the message: 1 parse, 2 tick, 8 end), state (the script task record; its cursor at
 *   +0x1C).
 * Out: the handler's answer to the message (field_script_runtime_tick reads it: 0 lets the script
 *   go on).
 * Side effects: allocates blocks, posts field messages and inserts script task records. Steps the
 *   cursor past the command.
 * Confirmed: read from the code and the decompiled source; not traced in a run; what a
 *   type 9 request does to the object is not worked out
 */
s32 script_cmd_queue_type9_tag2(u32 flags, ScriptCmdQueueType9Tag2FlaggedState *state) {
    u16 flag_bits;
    FieldPuzzleMessageBlock *block;
    u8 *cursor;
    u8 *values;
    s32 index;
    s32 count;
    s32 value;

    flag_bits = (u16)flags;

    if (flags & 1) {
        cursor = (u8 *)HOST(state->cursor);
        values = (cursor += 4);
        cursor += 4;
        count = *(s32 *)values;
        index = 0;
        while (index < count) {
            block = arena_allocate_counted_list0(1, 0x44);
            if (block == 0) {
                debug_print_compiled_out(script_cmd_queue_type9_tag2_message1, index);
            }
            state->block = GUEST(block);
            block->field_00 = 0;

            if (3.4028235e38f == *(f32 *)cursor) {
                cursor += 4;
                value = 0x7FFFFFFF;
            } else {
                value = ppc_fctiwz(script_eval_expression(&cursor));
            }
            block->identifier = (u16)value;
            block->sub = block->identifier;
            script_command_post_object(state, 9, block->identifier, 2,
                        (*(FieldScriptState *)&field_script_state).next_id, block);
            state->active = 1;
            state->retry_count = 0;
            script_task_record_insert(state);
            index++;
        }
        state->index = 0;
        state->cursor = GUEST(cursor);
        return 0;
    }

    if (flag_bits & 2) {
        block = (FieldPuzzleMessageBlock *)HOST(state->block);
        if (state->handle == 0) {
            state->handle = field_message_post(state->handle_arg0, state->handle_arg1,
                                        state->handle_arg2, state->handle_arg3);
            state->retry_count++;
            if (state->retry_count == 5) {
                debug_print_compiled_out(script_cmd_queue_type9_tag2_message2);
            }
        } else if (block->field_00 == 2) {
            return 0;
        }
    }

    if (flag_bits & 8) {
        return 0;
    }
    return 1;
}

/* --- 0x801FFC20: script command: queue type 9 requests with tag 1 --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout (field_script_runtime_init
 * allocates 0x180 of them in 0x4E00 bytes), so its cursor at +0x1C is a guest address
 * (guest.h), as in script_command_parse's override. The decomp declares the cursor u32 and
 * casts it to a pointer (which truncates a host address), and declares the request
 * words +0x0C, +0x20..+0x2C and the block slot +0x30 as pointers (8 bytes each on the
 * host). Here +0x0C, +0x2C (the block, as script_command_post_object links it) and +0x30 hold guest
 * addresses, +0x20..+0x28 (type, identifier, tagged id) are u32, and +0x08 is the s32
 * success flag field_message_post returns (1 queued, 0 queue full); the retry passes the
 * four words to field_message_post as the u32s it takes.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it reads a count after the opcode word, then for each of that
 * many id operands (the lbl_8034C1E0 sentinel float, meaning 0x7FFFFFFF, or an
 * expression, script_eval_expression) allocates a 0x44-byte block from heap 1, keeps it at
 * +0x30, stores the id in it and looks the id up (field_index_spawned_object), prepares a type-9
 * request with tag 1 (script_command_post_object) and inserts a copy of the record (script_task_record_insert). It
 * sets +0x04 to 0, steps the cursor past the operands and returns 0. On update (flag
 * 2) it retries a request that did not queue and returns 0 once the block's state
 * reaches 2; on destruct (flag 8) it returns 0. Otherwise it returns 1.
 */

/*
 * script_cmd_queue_type9_tag1: script command: queue type 9 requests with tag 1.
 *
 * Game: reads a count and that many object ids; for each allocates a 0x44-byte block, posts a type
 *   9 request with tag 1 for the object (script_command_post_object) and inserts a copy of the
 *   record, after indexing the object (field_index_spawned_object). The record's word +4 is left
 *   0. On later ticks it retries a request the queue refused and ends once the block's state
 *   reaches 2.
 * In: flags (the message: 1 parse, 2 tick, 8 end), state (the script task record; its cursor at
 *   +0x1C).
 * Out: the handler's answer to the message (field_script_runtime_tick reads it: 0 lets the script
 *   go on).
 * Side effects: allocates blocks, posts field messages and inserts script task records. Steps the
 *   cursor past the command.
 * Confirmed: read from the code and the decompiled source; not traced in a run; what a
 *   type 9 request does to the object is not worked out
 */
s32 script_cmd_queue_type9_tag1(u32 flags, ScriptCmdQueueType9Tag1FlaggedState *state) {
    u16 flag_bits;
    ScriptCmdQueueType9Tag1FlaggedBlock *block;
    u8 *cursor;
    u8 *values;
    s32 index;
    s32 count;
    s32 value;

    flag_bits = (u16)flags;

    if (flags & 1) {
        cursor = (u8 *)HOST(state->cursor);
        values = (cursor += 4);
        cursor += 4;
        count = *(s32 *)values;
        index = 0;
        while (index < count) {
            block = arena_allocate_counted_list0(1, 0x44);
            state->block = GUEST(block);
            block->state = 0;

            if (3.4028235e38f == *(f32 *)cursor) {
                cursor += 4;
                value = 0x7FFFFFFF;
            } else {
                value = ppc_fctiwz(script_eval_expression(&cursor));
            }
            block->identifier = (u16)value;
            block->identifier_copy = block->identifier;
            field_index_spawned_object(block->identifier);
            script_command_post_object(state, 9, block->identifier, 1,
                        field_script_state.next_id, block);
            state->active = 1;
            state->retry_count = 0;
            script_task_record_insert(state);
            index++;
        }
        state->cursor = GUEST(cursor);
        state->index = 0;
        return 0;
    }

    if (flag_bits & 2) {
        block = (ScriptCmdQueueType9Tag1FlaggedBlock *)HOST(state->block);
        if (state->handle == 0) {
            state->handle = field_message_post(state->handle_arg0, state->handle_arg1,
                                        state->handle_arg2, state->handle_arg3);
            state->retry_count++;
        } else if (block->state == 2) {
            return 0;
        }
    }

    if (flag_bits & 8) {
        return 0;
    }
    return 1;
}

/* --- 0x801FFDB4: script command: pass a value to the fog fade --- */

/*
 * Departure from the decomp: the task record keeps its
 * retail 0x34-byte layout, so its cursor at +0x1C is a guest address into the script
 * body (guest.h), read with HOST() and stored with GUEST(); the decomp read and wrote
 * 8 bytes there.
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * On the parse message (flag 1) reads the operand after the opcode word: the
 * sentinel float lbl_8034C1E0 stands for 0x7FFFFFFF, anything else is an expression
 * (script_eval_expression); passes the value to fade_layer_set_target_id and advances the cursor. Returns 0.
 */

/*
 * script_cmd_fog_fade_value: script command: pass a value to the fog fade.
 *
 * Game: reads a value and passes it to fade_layer_set_target_id.
 * In: flags (the message: 1 parse, 2 tick, 8 end), state (the script task record; its cursor at
 *   +0x1C).
 * Out: the handler's answer to the message (field_script_runtime_tick reads it: 0 lets the script
 *   go on).
 * Side effects: what the callee does. Steps the cursor past the command.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s32 script_cmd_fog_fade_value(u32 flags, ScriptCmdSetExploredGridParserState* state)
{
    if ((flags & 1) != 0) {
        u8* cursor = Cursor(state) + 4;
        s32 value;

        if (3.4028235e38f == *(f32*)cursor) {
            cursor += 4;
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        fade_layer_set_target_id(value);
        SetCursor(state, cursor);
    }
    return 0;
}

/* --- 0x801FFE3C: script command: set the fade_layer_set_level switch --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout (field_script_runtime_init allocates
 * 0x180 of them in 0x4E00 bytes), so its cursor at +0x1C is a guest address
 * (guest.h), as in script_command_parse's override; the decomp casts the u32 to a pointer,
 * which truncates a host address.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it reads an operand after the opcode word (the lbl_8034C1E0
 * sentinel float, meaning 0x7FFFFFFF, or an expression, script_eval_expression) and steps the
 * cursor past it. It calls fade_layer_set_level(1) when the value is 0x7FFFFFFF or 1, else
 * fade_layer_set_level(0). It always returns 0.
 */

s32 script_cmd_fade_layer_level(u32 flags, ScriptCmdLoadPairTableParserState *state) {
    if ((flags & 1) != 0) {
        u8 *cursor = (u8 *)HOST(state->cursor) + 4;
        s32 value;

        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        state->cursor = GUEST(cursor);

        if (value == 0x7FFFFFFF) {
            fade_layer_set_level(1);
        } else if ((u32)value == 1) {
            fade_layer_set_level(1);
        } else {
            fade_layer_set_level(0);
        }
    }
    return 0;
}

/* --- 0x801FFEF0: script command: set the fade_layer_set_enabled switch --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout (field_script_runtime_init allocates
 * 0x180 of them in 0x4E00 bytes), so its cursor at +0x1C is a guest address
 * (guest.h), as in script_command_parse's override; the decomp casts the u32 to a pointer,
 * which truncates a host address.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it reads an operand after the opcode word (the lbl_8034C1E0
 * sentinel float, meaning 0x7FFFFFFF, or an expression, script_eval_expression) and steps the
 * cursor past it. It calls fade_layer_set_enabled(1) when the value is 0x7FFFFFFF or 1, else
 * fade_layer_set_enabled(0). It always returns 0.
 */

s32 script_cmd_fade_layer_enabled(u32 flags, ScriptCmdLoadPairTableParserState *state) {
    if ((flags & 1) != 0) {
        u8 *cursor = (u8 *)HOST(state->cursor) + 4;
        s32 value;

        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        state->cursor = GUEST(cursor);

        if (value == 0x7FFFFFFF) {
            fade_layer_set_enabled(1);
        } else if ((u32)value == 1) {
            fade_layer_set_enabled(1);
        } else {
            fade_layer_set_enabled(0);
        }
    }
    return 0;
}

/* --- 0x801FFFA4: script command: set an indexed value and its mode --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout
 * (field_script_runtime_init allocates 0x180 of them in 0x4E00 bytes), so its cursor at +0x1C is a
 * guest address (guest.h), as in script_command_parse's override; the decomp casts the u32 to
 * a pointer, which truncates a host address.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it reads an index and a value after the opcode word (each (the
 * lbl_8034C1E0 sentinel float, meaning 0x7FFFFFFF, or an expression, script_eval_expression))
 * and a mode byte (an expression), steps the cursor past them and stores the value at
 * field_script_state+0x14B8 and the mode at +0x14CB, each indexed by the index. It always
 * returns 0.
 */

/*
 * script_cmd_set_indexed_value_mode: script command: set an indexed value and its mode.
 *
 * Game: reads an index, a value and a mode byte, and stores the value in the word table at
 *   field_script_state +0x14B8 and the mode in the byte table at +0x14CB, both by the index.
 * In: flags (the message: 1 parse, 2 tick, 8 end), state (the script task record; its cursor at
 *   +0x1C).
 * Out: the handler's answer to the message (field_script_runtime_tick reads it: 0 lets the script
 *   go on).
 * Side effects: writes the two tables. Steps the cursor past the command.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s32 script_cmd_set_indexed_value_mode(u32 flags, ScriptCmdLoadPairTableParserState *state) {
    s32 index;
    s32 value;

    if ((flags & 1) != 0) {
        u8 *cursor = (u8 *)HOST(state->cursor) + 4;
        u8 mode;

        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            index = 0x7FFFFFFF;
        } else {
            index = ppc_fctiwz(script_eval_expression(&cursor));
        }
        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        mode = (u8)ppc_fctiwz(script_eval_expression(&cursor));
        state->cursor = GUEST(cursor);
        (*(SharedValues *)&field_script_state).values[index] = value;
        (*(SharedValues *)&field_script_state).modes[index] = mode;
    }
    return 0;
}

/* --- 0x802000A0: script command: set the first paired value and mode --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout (field_script_runtime_init allocates
 * 0x180 of them in 0x4E00 bytes), so its cursor at +0x1C is a guest address
 * (guest.h), as in script_command_parse's override; the decomp casts the u32 to a pointer,
 * which truncates a host address.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it reads a value after the opcode word (the lbl_8034C1E0 sentinel
 * float, meaning 0x7FFFFFFF, or an expression, script_eval_expression) and a mode (an
 * expression), steps the cursor past them and stores the value at field_script_state+0x14B0
 * and the mode byte at +0x14C9. It always returns 0.
 */

s32 script_cmd_first_pair_value(u32 flags, ScriptCmdLoadPairTableParserState *state) {
    if ((flags & 1) != 0) {
        u8 *cursor = (u8 *)HOST(state->cursor) + 4;
        s32 value;
        s32 mode;

        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        mode = ppc_fctiwz(script_eval_expression(&cursor));
        state->cursor = GUEST(cursor);
        *(s32 *)(((u8 *)&field_script_state) + 0x14B0) = value;
        *(u8 *)(((u8 *)&field_script_state) + 0x14C9) = mode;
    }
    return 0;
}

/* --- 0x8020014C: script command: set the second paired value and mode --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout (field_script_runtime_init
 * allocates 0x180 of them in 0x4E00 bytes), so its cursor at +0x1C is a guest address
 * (guest.h), as in script_command_parse's override; the decomp casts the u32 to a pointer,
 * which truncates a host address.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it reads a value after the opcode word (the lbl_8034C1E0 sentinel
 * float, meaning 0x7FFFFFFF, or an expression, script_eval_expression) and a mode (an
 * expression), steps the cursor past them and stores the value at field_script_state+0x14B4
 * and the mode byte at +0x14CA. It always returns 0.
 */

s32 script_cmd_second_pair_value(u32 flags, ScriptCmdLoadPairTableParserState *state) {
    if ((flags & 1) != 0) {
        u8 *cursor = (u8 *)HOST(state->cursor) + 4;
        s32 value;
        s32 mode;

        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        mode = ppc_fctiwz(script_eval_expression(&cursor));
        state->cursor = GUEST(cursor);
        *(s32 *)(((u8 *)&field_script_state) + 0x14B4) = value;
        *(u8 *)(((u8 *)&field_script_state) + 0x14CA) = mode;
    }
    return 0;
}

/* --- 0x802001F8: script command: script a selectable camera track --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout (field_script_runtime_init allocates
 * 0x180 of them in 0x4E00 bytes), so its cursor at +0x1C is a guest address
 * (guest.h), as in script_command_parse's override; the decomp casts the u32 to a pointer,
 * which truncates a host address.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it reads the key count and the track number (the lbl_8034C1E0
 * sentinel float, meaning 0x7FFFFFFF, or an expression, script_eval_expression) after the opcode
 * word. Track slot track+3 in field_script_state restarts with key 0 taken from
 * scene_lights[track+8]; each further key reads eight expressions and the previous
 * key's duration. The last key repeats the first duration, which also joins the
 * total. A first duration of 0 disables the track and applies key 1 at once
 * (scene_light_set_numbered); otherwise the track is enabled. The cursor ends past the operands.
 * It returns 1 on destruct (flag 8), else 0.
 */

/* scene_lights record layout; accepted scene_light_set_numbered fills record index + 3 and copies it to index + 8. */

/* One interpolation key; `duration` is the time to reach the next key. */

/*
 * Track slots 0 and 2 are parsed by script_cmd_camera_track0 and script_cmd_camera_track2; the
 * selectable tracks handled here start at slot 3.
 */

/* Reads an integer script operand; the sentinel word means "unbounded". */
static inline s32 read_int_operand(u8 **cursor, f32 sentinel) {
    if (sentinel == *(f32 *)*cursor) {
        *cursor += 4;
        return 0x7FFFFFFF;
    }
    return ppc_fctiwz(script_eval_expression(cursor));
}

s16 script_cmd_camera_track_select(u32 flags, ScriptCmdLoadPairTableParserState *state) {
    u16 masked_flags = flags;
    if ((flags & 1) != 0) {
        u8 *cursor = (u8 *)HOST(state->cursor) + 4;
        s32 track;
        s32 index;
        s32 count;
        s32 total;
        f32 sentinel;

        {
            u32 *header = (u32 *)cursor;
            cursor = (u8 *)(header + 1);
            count = *header + 1;
        }
        track = read_int_operand(&cursor, 3.4028235e38f);
        sentinel = 3.4028235e38f;
        (*(TrackGlobals *)&field_script_state).elapsed[track + 3] = 0;
        (*(TrackGlobals *)&field_script_state).count[track + 3] = count;

        /* Key 0 starts from the track's current record values. */
        (*(TrackGlobals *)&field_script_state).keys[track + 3][0].z1 = ((CameraRecord *)&scene_lights)[track + 8].z1;
        (*(TrackGlobals *)&field_script_state).keys[track + 3][0].x2 = ((CameraRecord *)&scene_lights)[track + 8].x2;
        (*(TrackGlobals *)&field_script_state).keys[track + 3][0].y2 = ((CameraRecord *)&scene_lights)[track + 8].y2;
        (*(TrackGlobals *)&field_script_state).keys[track + 3][0].x1 = ((CameraRecord *)&scene_lights)[track + 8].x1;
        (*(TrackGlobals *)&field_script_state).keys[track + 3][0].y1 = ((CameraRecord *)&scene_lights)[track + 8].y1;
        (*(TrackGlobals *)&field_script_state).keys[track + 3][0].x0 = ((CameraRecord *)&scene_lights)[track + 8].x0;
        (*(TrackGlobals *)&field_script_state).keys[track + 3][0].y0 = ((CameraRecord *)&scene_lights)[track + 8].y0;
        (*(TrackGlobals *)&field_script_state).keys[track + 3][0].z0 = ((CameraRecord *)&scene_lights)[track + 8].z0;
        total = 0;
        index = 0;
        while (index < count - 1) {
            (*(TrackGlobals *)&field_script_state).keys[track + 3][index + 1].x0 = script_eval_expression(&cursor);
            (*(TrackGlobals *)&field_script_state).keys[track + 3][index + 1].y0 = script_eval_expression(&cursor);
            (*(TrackGlobals *)&field_script_state).keys[track + 3][index + 1].z0 = script_eval_expression(&cursor);
            (*(TrackGlobals *)&field_script_state).keys[track + 3][index + 1].x1 = script_eval_expression(&cursor);
            (*(TrackGlobals *)&field_script_state).keys[track + 3][index + 1].y1 = script_eval_expression(&cursor);
            (*(TrackGlobals *)&field_script_state).keys[track + 3][index + 1].z1 = script_eval_expression(&cursor);
            (*(TrackGlobals *)&field_script_state).keys[track + 3][index + 1].x2 = script_eval_expression(&cursor);
            (*(TrackGlobals *)&field_script_state).keys[track + 3][index + 1].y2 = script_eval_expression(&cursor);
            (*(TrackGlobals *)&field_script_state).keys[track + 3][index].duration =
                read_int_operand(&cursor, sentinel);
            total += (*(TrackGlobals *)&field_script_state).keys[track + 3][index].duration;
            index++;
        }

        /* Close the sequence with the first duration, then include it in the total. */
        (*(TrackGlobals *)&field_script_state).keys[track + 3][count - 1].duration =
            (*(TrackGlobals *)&field_script_state).keys[track + 3][0].duration;
        total += (*(TrackGlobals *)&field_script_state).keys[track + 3][0].duration;
        (*(TrackGlobals *)&field_script_state).total[track + 3] = total;
        state->cursor = GUEST(cursor);
        if ((*(TrackGlobals *)&field_script_state).keys[track + 3][0].duration == 0) {
            (*(TrackGlobals *)&field_script_state).enabled[track + 3] = 0;
            (*(TrackGlobals *)&field_script_state).count[track + 3] = 0;
            scene_light_set_numbered(track, 1, (*(TrackGlobals *)&field_script_state).keys[track + 3][1].x0,
                        (*(TrackGlobals *)&field_script_state).keys[track + 3][1].y0,
                        (*(TrackGlobals *)&field_script_state).keys[track + 3][1].z0,
                        (*(TrackGlobals *)&field_script_state).keys[track + 3][1].x1,
                        (*(TrackGlobals *)&field_script_state).keys[track + 3][1].y1,
                        (*(TrackGlobals *)&field_script_state).keys[track + 3][1].z1,
                        (*(TrackGlobals *)&field_script_state).keys[track + 3][1].x2,
                        (*(TrackGlobals *)&field_script_state).keys[track + 3][1].y2);
        } else {
            (*(TrackGlobals *)&field_script_state).enabled[track + 3] = 1;
        }
    }
    return (s16)((masked_flags >> 3) & 1);
}

/* --- 0x80200460: script command: script camera track 2 --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout (field_script_runtime_init allocates 0x180 of
 * them in 0x4E00 bytes), so its cursor at +0x1C is a guest address (guest.h), as in
 * script_command_parse's override; the decomp casts the u32 to a pointer, which truncates a
 * host address.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it reads the key count after the opcode word, restarts the track
 * (enable flag field_script_state+0xC70, key count +0xC88) with key 0 from scene_lights,
 * and reads each further key (six expressions and a duration (the lbl_8034C1E0
 * sentinel float, meaning 0x7FFFFFFF, or an expression, script_eval_expression)). The last key
 * repeats the first duration, which also joins the total. A first duration of 0
 * disables the track and applies key 1 at once (scene_light_set_directional); otherwise the track is
 * enabled. The cursor ends past the operands. It always returns 0.
 */

s32 script_cmd_camera_track2(u32 flags, ScriptCmdLoadPairTableParserState *state) {
    if ((flags & 1) != 0) {
        u8 *cursor = (u8 *)HOST(state->cursor) + 4;
        u8 *global = ((u8 *)&field_script_state);
        s32 limit;
        u16 count;
        u8 *entry = global;
        s32 index;
        s32 total;
        f32 sentinel = 3.4028235e38f;

        *(u32 *)(global + 0xC9C) = 0;
        {
            u32 *header = (u32 *)cursor;
            cursor = (u8 *)(header + 1);
            count = (u16)(*header + 1);
        }
        *(u16 *)(global + 0xC88) = count;
        limit = count - 1;
        total = 0;
        index = 0;
        *(f32 *)(global + 0xF18) = scene_lights[0x15C / 4];
        *(f32 *)(global + 0xF1C) = scene_lights[0x160 / 4];
        *(f32 *)(global + 0xF20) = scene_lights[0x164 / 4];
        *(f32 *)(global + 0xF0C) = scene_lights[0x148 / 4];
        *(f32 *)(global + 0xF10) = scene_lights[0x14C / 4];
        *(f32 *)(global + 0xF14) = scene_lights[0x150 / 4];

        while (index < limit) {
            s32 value;

            *(f32 *)(entry + 0xF30) = script_eval_expression(&cursor);
            *(f32 *)(entry + 0xF34) = script_eval_expression(&cursor);
            *(f32 *)(entry + 0xF38) = script_eval_expression(&cursor);
            *(f32 *)(entry + 0xF3C) = script_eval_expression(&cursor);
            *(f32 *)(entry + 0xF40) = script_eval_expression(&cursor);
            *(f32 *)(entry + 0xF44) = script_eval_expression(&cursor);
            if (sentinel == *(f32 *)cursor) {
                cursor += 4;
                value = 0x7FFFFFFF;
            } else {
                value = ppc_fctiwz(script_eval_expression(&cursor));
            }
            *(s32 *)(entry + 0xF24) = value;
            index += 1;
            total += *(s32 *)(entry + 0xF24);
            entry += 0x24;
        }

        /* Close the sequence with the first entry, then include it in the total. */
        *(s32 *)(((u8 *)&field_script_state) + 0xF00 + count * 0x24) =
            *(u32 *)(((u8 *)&field_script_state) + 0xF24);
        total += *(u32 *)(((u8 *)&field_script_state) + 0xF24);
        *(s32 *)(((u8 *)&field_script_state) + 0xCB8) = total;
        state->cursor = GUEST(cursor);
        if (*(u32 *)(((u8 *)&field_script_state) + 0xF24) == 0) {
            *(s32 *)(((u8 *)&field_script_state) + 0xC70) = 0;
            *(u16 *)(((u8 *)&field_script_state) + 0xC88) = 0;
            scene_light_set_directional(1, *(f32 *)(((u8 *)&field_script_state) + 0xF30),
                        *(f32 *)(((u8 *)&field_script_state) + 0xF34),
                        *(f32 *)(((u8 *)&field_script_state) + 0xF38),
                        *(f32 *)(((u8 *)&field_script_state) + 0xF3C),
                        *(f32 *)(((u8 *)&field_script_state) + 0xF40),
                        *(f32 *)(((u8 *)&field_script_state) + 0xF44));
        } else {
            *(s32 *)(((u8 *)&field_script_state) + 0xC70) = 1;
        }
    }
    return 0;
}

/* --- 0x80200634: script command: script camera track 1 --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout (field_script_runtime_init allocates 0x180 of
 * them in 0x4E00 bytes), so its cursor at +0x1C is a guest address (guest.h), as in
 * script_command_parse's override; the decomp casts the u32 to a pointer, which truncates a
 * host address.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it reads the key count after the opcode word, restarts the track
 * (enable flag field_script_state+0xC6C, key count +0xC86) with key 0 from scene_lights,
 * and reads each further key (three expressions and a duration (the lbl_8034C1E0
 * sentinel float, meaning 0x7FFFFFFF, or an expression, script_eval_expression)). The last key
 * repeats the first duration, which also joins the total. A first duration of 0
 * disables the track and applies key 1 at once (scene_light_set_colour); otherwise the track is
 * enabled. The cursor ends past the operands. It always returns 0.
 */

s32 script_cmd_camera_track1(u32 flags, ScriptCmdLoadPairTableParserState *state) {
    if ((flags & 1) != 0) {
        u8 *cursor = (u8 *)HOST(state->cursor) + 4;
        u8 *global = ((u8 *)&field_script_state);
        s32 limit;
        u16 count;
        u8 *entry = global;
        s32 index;
        s32 total;
        f32 sentinel = 3.4028235e38f;

        *(u32 *)(global + 0xC98) = 0;
        {
            u32 *header = (u32 *)cursor;
            cursor = (u8 *)(header + 1);
            count = (u16)(*header + 1);
        }
        *(u16 *)(global + 0xC86) = count;
        limit = count - 1;
        total = 0;
        index = 0;
        *(f32 *)(global + 0xDF8) = scene_lights[0x134 / 4];
        *(f32 *)(global + 0xDFC) = scene_lights[0x138 / 4];
        *(f32 *)(global + 0xE00) = scene_lights[0x13C / 4];

        while (index < limit) {
            s32 value;

            *(f32 *)(entry + 0xE1C) = script_eval_expression(&cursor);
            *(f32 *)(entry + 0xE20) = script_eval_expression(&cursor);
            *(f32 *)(entry + 0xE24) = script_eval_expression(&cursor);
            if (sentinel == *(f32 *)cursor) {
                cursor += 4;
                value = 0x7FFFFFFF;
            } else {
                value = ppc_fctiwz(script_eval_expression(&cursor));
            }
            *(s32 *)(entry + 0xE04) = value;
            index += 1;
            total += *(s32 *)(entry + 0xE04);
            entry += 0x24;
        }

        /* Close the sequence with the first entry, then include it in the total. */
        *(s32 *)(((u8 *)&field_script_state) + 0xDE0 + count * 0x24) =
            *(u32 *)(((u8 *)&field_script_state) + 0xE04);
        total += *(u32 *)(((u8 *)&field_script_state) + 0xE04);
        *(s32 *)(((u8 *)&field_script_state) + 0xCB4) = total;
        state->cursor = GUEST(cursor);
        if (*(u32 *)(((u8 *)&field_script_state) + 0xE04) == 0) {
            *(s32 *)(((u8 *)&field_script_state) + 0xC6C) = 0;
            *(u16 *)(((u8 *)&field_script_state) + 0xC86) = 0;
            scene_light_set_colour(1, *(f32 *)(((u8 *)&field_script_state) + 0xE1C),
                        *(f32 *)(((u8 *)&field_script_state) + 0xE20),
                        *(f32 *)(((u8 *)&field_script_state) + 0xE24));
        } else {
            *(s32 *)(((u8 *)&field_script_state) + 0xC6C) = 1;
        }
    }
    return 0;
}

/* --- 0x802007C0: script command: script camera track 0 --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout (field_script_runtime_init allocates 0x180 of
 * them in 0x4E00 bytes), so its cursor at +0x1C is a guest address (guest.h), as in
 * script_command_parse's override; the decomp casts the u32 to a pointer, which truncates a
 * host address.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it reads the key count after the opcode word, restarts the track
 * (enable flag field_script_state+0xC68, key count +0xC84) with key 0 from scene_lights,
 * and reads each further key (eight expressions and a duration (the lbl_8034C1E0
 * sentinel float, meaning 0x7FFFFFFF, or an expression, script_eval_expression)). The last key
 * repeats the first duration, which also joins the total. A first duration of 0
 * disables the track and applies key 1 at once (scene_light_set_point); otherwise the track is
 * enabled. The cursor ends past the operands. It always returns 0.
 */

s32 script_cmd_camera_track0(u32 flags, ScriptCmdLoadPairTableParserState *state) {
    if ((flags & 1) != 0) {
        u8 *cursor = (u8 *)HOST(state->cursor) + 4;
        u8 *global = ((u8 *)&field_script_state);
        s32 limit;
        u16 count;
        u8 *entry = global;
        s32 index;
        s32 total;
        f32 sentinel = 3.4028235e38f;

        *(u32 *)(global + 0xC94) = 0;
        {
            u32 *header = (u32 *)cursor;
            cursor = (u8 *)(header + 1);
            count = (u16)(*header + 1);
        }
        *(u16 *)(global + 0xC84) = count;
        limit = count - 1;
        total = 0;
        index = 0;
        *(f32 *)(global + 0xCD8) = scene_lights[7];
        *(f32 *)(global + 0xCDC) = scene_lights[8];
        *(f32 *)(global + 0xCE0) = scene_lights[9];
        *(f32 *)(global + 0xCCC) = scene_lights[2];
        *(f32 *)(global + 0xCD0) = scene_lights[3];
        *(f32 *)(global + 0xCD4) = scene_lights[4];
        *(f32 *)(global + 0xCE8) = scene_lights[5];
        *(f32 *)(global + 0xCEC) = scene_lights[6];

        while (index < limit) {
            s32 value;

            *(f32 *)(entry + 0xCF0) = script_eval_expression(&cursor);
            *(f32 *)(entry + 0xCF4) = script_eval_expression(&cursor);
            *(f32 *)(entry + 0xCF8) = script_eval_expression(&cursor);
            *(f32 *)(entry + 0xD0C) = script_eval_expression(&cursor);
            *(f32 *)(entry + 0xD10) = script_eval_expression(&cursor);
            *(f32 *)(entry + 0xCFC) = script_eval_expression(&cursor);
            *(f32 *)(entry + 0xD00) = script_eval_expression(&cursor);
            *(f32 *)(entry + 0xD04) = script_eval_expression(&cursor);
            if (sentinel == *(f32 *)cursor) {
                cursor += 4;
                value = 0x7FFFFFFF;
            } else {
                value = ppc_fctiwz(script_eval_expression(&cursor));
            }
            *(s32 *)(entry + 0xCE4) = value;
            index += 1;
            total += *(s32 *)(entry + 0xCE4);
            entry += 0x24;
        }

        /* Close the sequence with the first entry, then include it in the total. */
        *(s32 *)(((u8 *)&field_script_state) + 0xCC0 + count * 0x24) =
            *(u32 *)(((u8 *)&field_script_state) + 0xCE4);
        total += *(u32 *)(((u8 *)&field_script_state) + 0xCE4);
        *(s32 *)(((u8 *)&field_script_state) + 0xCB0) = total;
        state->cursor = GUEST(cursor);
        if (*(u32 *)(((u8 *)&field_script_state) + 0xCE4) == 0) {
            *(s32 *)(((u8 *)&field_script_state) + 0xC68) = 0;
            *(u16 *)(((u8 *)&field_script_state) + 0xC84) = 0;
            scene_light_set_point(1, *(f32 *)(((u8 *)&field_script_state) + 0xCF0),
                        *(f32 *)(((u8 *)&field_script_state) + 0xCF4),
                        *(f32 *)(((u8 *)&field_script_state) + 0xCF8),
                        *(f32 *)(((u8 *)&field_script_state) + 0xD0C),
                        *(f32 *)(((u8 *)&field_script_state) + 0xD10),
                        *(f32 *)(((u8 *)&field_script_state) + 0xCFC),
                        *(f32 *)(((u8 *)&field_script_state) + 0xD00),
                        *(f32 *)(((u8 *)&field_script_state) + 0xD04));
        } else {
            *(s32 *)(((u8 *)&field_script_state) + 0xC68) = 1;
        }
    }
    return 0;
}

/* --- 0x802009C4: script command: set a selectable camera record at once --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout (field_script_runtime_init
 * allocates 0x180 of them in 0x4E00 bytes), so its cursor at +0x1C is a guest address
 * (guest.h), as in script_command_parse's override; the decomp casts the u32 to a pointer,
 * which truncates a host address.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it reads two identifiers (the lbl_8034C1E0 sentinel float,
 * meaning 0x7FFFFFFF, or an expression, script_eval_expression) and eight expressions after the
 * opcode word, passes them to scene_light_set_numbered and steps the cursor past them. It always
 * returns 0.
 */

s32 script_cmd_camera_record_set(u32 flags, ScriptCmdLoadPairTableParserState *state) {
    if ((flags & 1) != 0) {
        u8 *cursor = (u8 *)HOST(state->cursor) + 4;
        s32 value;
        f32 first;
        f32 second;
        f32 third;
        f32 fourth;
        f32 fifth;
        f32 sixth;
        f32 seventh;
        f32 eighth;
        s32 first_identifier;

        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        first_identifier = value;

        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }

        first = script_eval_expression(&cursor);
        second = script_eval_expression(&cursor);
        third = script_eval_expression(&cursor);
        fourth = script_eval_expression(&cursor);
        fifth = script_eval_expression(&cursor);
        sixth = script_eval_expression(&cursor);
        seventh = script_eval_expression(&cursor);
        eighth = script_eval_expression(&cursor);
        scene_light_set_numbered(first_identifier, value, first, second,
                    third, fourth, fifth, sixth, seventh, eighth);

        state->cursor = GUEST(cursor);
    }
    return 0;
}

/* --- 0x80200B90: script command: set camera track 2 at once --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout (field_script_runtime_init allocates
 * 0x180 of them in 0x4E00 bytes), so its cursor at +0x1C is a guest address
 * (guest.h), as in script_command_parse's override; the decomp casts the u32 to a pointer,
 * which truncates a host address.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it reads an identifier (the lbl_8034C1E0 sentinel float, meaning
 * 0x7FFFFFFF, or an expression, script_eval_expression) and six expressions after the opcode
 * word, applies them (scene_light_set_directional), steps the cursor past them and stops the scripted
 * track (field_script_state+0xC70 and its key count at +0xC88 cleared). It always returns
 * 0.
 */

s32 script_cmd_camera_track2_set(u32 flags, ScriptCmdLoadPairTableParserState *state) {
    if ((flags & 1) != 0) {
        u8 *cursor = (u8 *)HOST(state->cursor) + 4;
        s32 identifier;
        f32 first;
        f32 second;
        f32 third;
        f32 fourth;
        f32 fifth;
        f32 sixth;

        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            identifier = 0x7FFFFFFF;
        } else {
            identifier = ppc_fctiwz(script_eval_expression(&cursor));
        }

        first = script_eval_expression(&cursor);
        second = script_eval_expression(&cursor);
        third = script_eval_expression(&cursor);
        fourth = script_eval_expression(&cursor);
        fifth = script_eval_expression(&cursor);
        sixth = script_eval_expression(&cursor);
        scene_light_set_directional(identifier, first, second, third, fourth, fifth, sixth);

        state->cursor = GUEST(cursor);
        *(u32 *)(((u8 *)&field_script_state) + 0xC70) = 0;
        *(u16 *)(((u8 *)&field_script_state) + 0xC88) = 0;
    }
    return 0;
}

/* --- 0x80200CE4: script command: set camera track 1 at once --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout (field_script_runtime_init allocates
 * 0x180 of them in 0x4E00 bytes), so its cursor at +0x1C is a guest address
 * (guest.h), as in script_command_parse's override; the decomp casts the u32 to a pointer,
 * which truncates a host address.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it reads an identifier (the lbl_8034C1E0 sentinel float, meaning
 * 0x7FFFFFFF, or an expression, script_eval_expression) and three expressions after the opcode
 * word, applies them (scene_light_set_colour), steps the cursor past them and stops the scripted
 * track (field_script_state+0xC6C and its key count at +0xC86 cleared). It always returns
 * 0.
 */

s32 script_cmd_camera_track1_set(u32 flags, ScriptCmdLoadPairTableParserState *state) {
    s32 identifier;
    u16 masked_flags = flags;

    if ((flags & 1) != 0) {
        u8 *cursor = (u8 *)HOST(state->cursor) + 4;
        f32 first;
        f32 second;
        f32 third;

        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            identifier = 0x7FFFFFFF;
        } else {
            identifier = ppc_fctiwz(script_eval_expression(&cursor));
        }

        first = script_eval_expression(&cursor);
        second = script_eval_expression(&cursor);
        third = script_eval_expression(&cursor);
        scene_light_set_colour(identifier, first, second, third);

        state->cursor = GUEST(cursor);
        *(u32 *)(((u8 *)&field_script_state) + 0xC6C) = 0;
        *(u16 *)(((u8 *)&field_script_state) + 0xC86) = 0;
    }

    if ((masked_flags & 8) != 0) {
        return 0;
    }
    return 0;
}

/* --- 0x80200DF4: script command: set camera track 0 at once --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout (field_script_runtime_init allocates
 * 0x180 of them in 0x4E00 bytes), so its cursor at +0x1C is a guest address
 * (guest.h), as in script_command_parse's override; the decomp casts the u32 to a pointer,
 * which truncates a host address.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it reads an identifier (the lbl_8034C1E0 sentinel float, meaning
 * 0x7FFFFFFF, or an expression, script_eval_expression) and eight expressions after the opcode
 * word, applies them (scene_light_set_point), steps the cursor past them and stops the scripted
 * track (field_script_state+0xC68 and its key count at +0xC84 cleared). It always returns
 * 0.
 */

s32 script_cmd_camera_track0_set(u32 flags, ScriptCmdLoadPairTableParserState *state) {
    if ((flags & 1) != 0) {
        u8 *cursor = (u8 *)HOST(state->cursor) + 4;
        s32 identifier;
        f32 first;
        f32 second;
        f32 third;
        f32 fourth;
        f32 fifth;
        f32 sixth;
        f32 seventh;
        f32 eighth;

        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            identifier = 0x7FFFFFFF;
        } else {
            identifier = ppc_fctiwz(script_eval_expression(&cursor));
        }

        first = script_eval_expression(&cursor);
        second = script_eval_expression(&cursor);
        third = script_eval_expression(&cursor);
        fourth = script_eval_expression(&cursor);
        fifth = script_eval_expression(&cursor);
        sixth = script_eval_expression(&cursor);
        seventh = script_eval_expression(&cursor);
        eighth = script_eval_expression(&cursor);
        scene_light_set_point(identifier, first, second, third, fourth, fifth, sixth,
                    seventh, eighth);

        state->cursor = GUEST(cursor);
        *(u32 *)(((u8 *)&field_script_state) + 0xC68) = 0;
        *(u16 *)(((u8 *)&field_script_state) + 0xC84) = 0;
    }
    return 0;
}

/* --- 0x80200F88: script command: switch the fade_layer_set_mode effect off --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout (field_script_runtime_init
 * allocates 0x180 of them in 0x4E00 bytes), so its cursor at +0x1C is a guest address
 * (guest.h), as in script_command_parse's override; the decomp declares it u8 *, an 8-byte
 * field on the host.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it steps the cursor over the command word and calls
 * fade_layer_set_mode(0). It always returns 0. The step adds 4 to the guest address, which
 * moves the host pointer by 4 too.
 */

int script_cmd_fade_mode_off(u32 flags, ParserState* state) {
    if (flags & 1) {
        state->cursor_1C += 4;
        fade_layer_set_mode(0);
    }
    return 0;
}

/* --- 0x80200FC4: script command: configure and switch on the fade_layer_set_mode effect --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout
 * (field_script_runtime_init allocates 0x180 of them in 0x4E00 bytes), so its cursor at +0x1C is a
 * guest address (guest.h), as in script_command_parse's override; the decomp declares it u8 *,
 * an 8-byte field on the host.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it reads nine operands after the opcode word: three colour bytes,
 * a count, two floats, a count and two floats (counts (the lbl_8034C1E0 sentinel
 * float, meaning 0x7FFFFFFF, or an expression, script_eval_expression), floats expressions).
 * Counts of 0 or 0x7FFFFFFF become 1 and sentinel floats take the defaults
 * lbl_8034C20C and lbl_8034C210. It steps the cursor past them, then calls
 * fade_layer_range_set, fade_layer_colour_tween_start (packed colour), fade_layer_tween_start and fade_layer_set_mode(1). It always
 * returns 0.
 */

s32 script_cmd_fade_mode_on(u32 flags, ParserState *state)
{
    u8 *cursor;
    ParsedValues values;
    u32 fourth;
    u32 sixth;
    s32 value;
    f32 fifth;
    f32 eighth;
    f32 seventh;
    f32 ninth;
    u32 packed;

    if (flags & 1) {
        cursor = (u8 *)HOST(state->cursor_1C) + 4;
        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            values.first = 0x7fffffff;
        } else {
            values.first = ppc_fctiwz(script_eval_expression(&cursor));
        }

        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            values.second = 0x7fffffff;
        } else {
            values.second = ppc_fctiwz(script_eval_expression(&cursor));
        }

        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            values.third = 0x7fffffff;
        } else {
            values.third = ppc_fctiwz(script_eval_expression(&cursor));
        }

        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7fffffff;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        fourth = value;

        fifth = script_eval_expression(&cursor);
        seventh = script_eval_expression(&cursor);

        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7fffffff;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        sixth = value;

        eighth = script_eval_expression(&cursor);
        ninth = script_eval_expression(&cursor);

        packed = ((u8)values.first << 16) | ((u8)values.second << 8) | (u8)values.third;
        if (fourth == 0x7fffffff || fourth == 0) {
            fourth = 1;
        }
        if (3.4028235e38f == fifth) {
            fifth = 1.0f;
        }
        if (sixth == 0x7fffffff || sixth == 0) {
            sixth = 1;
        }
        if (3.4028235e38f == eighth) {
            eighth = 200.0f;
        }
        state->cursor_1C = GUEST(cursor);
        fade_layer_range_set(seventh, ninth);
        fade_layer_colour_tween_start(packed, fourth);
        fade_layer_tween_start(sixth, fifth, eighth);
        fade_layer_set_mode(1);
    }

    return 0;
}

/* --- 0x80201228: script command: start a colour change and a level change of the fade layer --- */

/*
 * Departure from the decomp: the task record keeps
 * its retail 0x34-byte layout (field_script_runtime_init allocates 0x180 of them in 0x4E00 bytes),
 * so its cursor at +0x1C is a guest address (guest.h), as in script_command_parse's override;
 * the decomp reads the slot as a host pointer, which takes the cursor and the next
 * word as one address.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On the parse message (bit 0) it reads the command's operands after the command
 * word, stores the cursor back and hands the operands to fade_layer_range_set, fade_layer_colour_tween_start, fade_layer_tween_start and fade_layer_set_mode.
 */

/*
 * script_cmd_fade_layer_colour_and_level: script command: start a colour change and a level change of the fade layer.
 *
 * Game: reads a colour (three bytes), its frame count, two levels and their frame count; starts
 *   the colour transition (fade_layer_range_set, fade_layer_colour_tween_start) and the level tween (fade_layer_tween_start)
 *   and turns the layer on.
 * In: flags (the message: 1 parse, 2 tick, 8 end), state (the script task record; its cursor at
 *   +0x1C).
 * Out: the handler's answer to the message (field_script_runtime_tick reads it: 0 lets the script
 *   go on).
 * Side effects: starts the transitions; fade_layer_set_mode(1). Steps the cursor past the command.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s32 script_cmd_fade_layer_colour_and_level(u32 flags, u8 *state)
{
    GuestPtr *state_cursor = (GuestPtr *)(state + 0x1C);

    if ((flags & 1) != 0) {
        u8 *cursor = (u8 *)HOST(*state_cursor) + 4;
        s32 red;
        s32 green;
        s32 blue;
        u32 color_steps;
        f32 first_value;
        f32 second_value;
        u32 value_steps;
        u32 color;

        red = ReadInteger(&cursor);
        green = ReadInteger(&cursor);
        blue = ReadInteger(&cursor);
        color_steps = ReadInteger(&cursor);
        first_value = script_eval_expression(&cursor);
        second_value = script_eval_expression(&cursor);
        value_steps = ReadInteger(&cursor);
        color = ((red & 0xFF) << 16) | ((green & 0xFF) << 8) | (blue & 0xFF);
        if (color_steps == 0x7FFFFFFF) {
            color_steps = 1;
        }
        if (3.4028235e38f == first_value) {
            first_value = 1.0f;
        }
        if (3.4028235e38f == second_value) {
            second_value = 200.0f;
        }
        if (value_steps == 0x7FFFFFFF) {
            value_steps = 1;
        }
        *state_cursor = GUEST(cursor);
        fade_layer_range_set(0.0f, 1.0f);
        fade_layer_colour_tween_start(color, color_steps);
        fade_layer_tween_start(value_steps, first_value, second_value);
        fade_layer_set_mode(1);
    }
    return 0;
}

/* --- 0x80201458: script command: set a value on a list of actors --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout (field_script_runtime_init allocates
 * 0x180 of them in 0x4E00 bytes), so its cursor at +0x1C is a guest address
 * (guest.h), as in script_command_parse's override; the decomp casts the u32 to a pointer,
 * which truncates a host address. The actor (a 0x270-byte payload) and its script
 * state keep their retail layout (decision 0009), so the script state slot (+0x1D8)
 * and the state's target (+0x08) are guest addresses read with HOST().
 * Port rule: preserve retail ABI and data assumptions; decisions 0008 and 0009.
 *
 * On parse (flag 1) it reads a value (the lbl_8034C1E0 sentinel float, meaning
 * 0x7FFFFFFF, or an expression, script_eval_expression) and a count after the opcode word, then
 * that many actor ids. For each actor (actor_find_by_id) it stores the value at +0x2C and
 * at +0x2C of the object its +0x1D8 child links at +0x08; a missing actor stops the
 * list there (the cursor is left after its id). It returns 0 on parse and 1
 * otherwise.
 */

s32 script_cmd_set_actors_value(u32 flags, ScriptCmdLoadPairTableParserState *state) {
    if ((flags & 1) != 0) {
        u32 *cursor = (u32 *)HOST(state->cursor);
        s32 value;
        s32 count;
        s32 index;
        f32 sentinel;

        cursor += 1;
        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 1;
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression((u8 **)&cursor));
        }

        count = *cursor++;
        sentinel = 3.4028235e38f;
        index = 0;
        while (index < count) {
            s32 identifier;
            u8 *member;

            if (sentinel == *(f32 *)cursor) {
                cursor += 1;
                identifier = 0x7FFFFFFF;
            } else {
                identifier = ppc_fctiwz(script_eval_expression((u8 **)&cursor));
            }
            member = actor_find_by_id((u16)identifier);
            if (member == 0) {
                state->cursor = GUEST(cursor);
                return 0;
            }
            *(s32 *)(member + 0x2C) = value;
            member = HOST(*(GuestPtr *)(member + 0x1D8));
            if (member != 0) {
                member = HOST(*(GuestPtr *)(member + 8));
                if (member != 0) {
                    *(s32 *)(member + 0x2C) = value;
                }
            }
            index += 1;
        }
        state->cursor = GUEST(cursor);
        return 0;
    }
    return 1;
}

/* --- 0x802015AC: script command: fade the screen to black over a time --- */

/*
 * script_cmd_fade_to_black: script command: fade the screen to black over a time.
 *
 * Game: reads a frame count: 0 blacks the screen at once, otherwise it sets the fade target
 *   (fade_level), its length (fade_steps) and direction, and holds the script until the fade
 *   (screen_fading) ends. Does nothing while bit 17 of the flag word event_flag_bits +4 is set.
 * In: flags (the message: 1 parse, 2 tick, 8 end), state (the script task record; its cursor at
 *   +0x1C).
 * Out: the handler's answer to the message (field_script_runtime_tick reads it: 0 lets the script
 *   go on).
 * Side effects: starts the fade. Steps the cursor past the command.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s32 script_cmd_fade_to_black(int flags_wide, ScriptCmdFadeToBlackParserState *state) { u16 flags = (u16)flags_wide; /* skies: narrowed on entry, as on PowerPC */
    u16 masked_flags = flags;

    if ((flags & 1) != 0) {
        u8 *cursor = (u8 *)skies_host_address(state->cursor);
        s32 value;

        cursor += 4;
        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        state->cursor = (u32)skies_guest_address(cursor);
        state->pending = 0;

        if ((s32)((*(u32 *)(((u8 *)&event_flag_bits) + 4) >> 17) & 1) == 1) {
            return 0;
        }
        skies_quick_door_command(1); /* skies: --quick-doors, a fade (src/features/quickmove) */
        if ((u32)value == 0) {
            fade_set_black_now();
            return 0;
        }

        fade_level = 0.0f;
        if (value == 0x7FFFFFFF) {
            fade_steps = 30.0f;
        } else {
            fade_steps = (f32)(u32)(value + 1);
        }
        fade_toward_black = 1;
    }

    if ((masked_flags & 2) != 0) {
        if (state->pending != 0) {
            if (screen_fading == 0) {
                state->pending = 0;
                return 0;
            }
        } else {
            state->pending = 1;
        }
    }
    if ((masked_flags & 8) != 0) {
        state->pending = 0;
        return 0;
    }
    return 1;
}

s32 fn_8020170C(int flags_wide, ScriptCmdFadeToBlackParserState *state) { u16 flags = (u16)flags_wide; /* skies: narrowed on entry, as on PowerPC */
    u16 masked_flags = flags;

    if ((flags & 1) != 0) {
        u8 *cursor = (u8 *)skies_host_address(state->cursor);
        s32 value;

        cursor += 4;
        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        state->cursor = (u32)skies_guest_address(cursor);
        state->pending = 0;

        if ((u32)value == 0) {
            fade_clear_now();
            return 0;
        }

        if (value == 0x7FFFFFFF) {
            fade_steps = 30.0f;
        } else {
            fade_steps = (f32)(u32)(value + 1);
        }
        fade_level = 1.0f;
        fade_toward_black = 0;
    }

    if ((masked_flags & 2) != 0) {
        if (state->pending != 0) {
            if (screen_fading == 0) {
                state->pending = 0;
                return 0;
            }
        } else {
            state->pending = 1;
        }
    }
    if ((masked_flags & 8) != 0) {
        state->pending = 0;
        return 0;
    }
    return 1;
}

/* --- 0x8020184C: script command: queue a type-6 request (tag 0x27 --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout
 * (field_script_runtime_init allocates 0x180 of them in 0x4E00 bytes), so its cursor at +0x1C is a
 * guest address (guest.h), as in script_command_parse's override; the decomp declares it u8 *,
 * an 8-byte field on the host. The decomp also declares the request words
 * +0x20..+0x2C and the object slot +0x30 as pointers (8 bytes each on the host). Here
 * +0x20..+0x28 (type, identifier, tagged id) are u32 and +0x2C (the object, as
 * script_command_post_object and script_command_post_object_unlinked link it) and +0x30 hold guest addresses; +0x08 is the
 * s32 success flag field_message_post returns (1 queued, 0 queue full), and the retry passes
 * the four words to field_message_post as the u32s it takes.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it allocates a 0x44-byte object from heap 1 (warning when that
 * fails), keeps it at +0x30, reads an id and a value after the opcode word (each (the
 * lbl_8034C1E0 sentinel float, meaning 0x7FFFFFFF, or an expression, script_eval_expression))
 * into it, steps the cursor past them and prepares the request (script_command_post_object). On
 * update (flag 2) it retries a request that did not queue (warning on the fifth try)
 * and returns 0 once the object's state reaches 2; on destruct (flag 8) it returns 0.
 * Otherwise it returns 1.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

s32 script_cmd_queue_type6_tag27(int flags_wide, ScriptCmdQueueType6Tag27State *state)
{
    u16 flags = (u16)flags_wide; /* skies: narrowed on entry, as on PowerPC */
    u16 flag_bits;
    u8 *cursor;
    s32 value;
    ScriptCmdQueueType6Tag27Object *object;

    flag_bits = flags;
    if (flags & 1) {
        cursor = (u8 *)HOST(state->cursor) + 4;
        object = arena_allocate_counted_list0(1, sizeof(ScriptCmdQueueType6Tag27Object));
        if (object == 0) {
            debug_print_compiled_out(script_cmd_queue_type6_tag27_message1);
        }
        state->object = GUEST(object);
        object->state = 0;

        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        object->identifier = (s16)value;

        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        object->value = (u16)value;

        state->cursor = GUEST(cursor);
        script_command_post_object(state, 6, object->identifier, 0x27,
                    field_script_state.next_id, object);
    }

    if (flag_bits & 2) {
        object = (ScriptCmdQueueType6Tag27Object *)HOST(state->object);
        if (state->handle == 0) {
            state->handle = field_message_post(state->handle_arg0, state->handle_arg1,
                                        state->handle_arg2, state->handle_arg3);
            state->retry_count++;
            if (state->retry_count == 5) {
                debug_print_compiled_out(script_cmd_queue_type6_tag27_message2);
            }
        } else if (object->state == 2) {
            return 0;
        }
    }

    if (flag_bits & 8) {
        return 0;
    }
    return 1;
}

/* --- 0x802019F8: script command: queue a type-7 request (tag 2 --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout (field_script_runtime_init
 * allocates 0x180 of them in 0x4E00 bytes), so its cursor at +0x1C is a guest address
 * (guest.h), as in script_command_parse's override; the decomp casts the u32 to a pointer,
 * which truncates a host address. The decomp also declares the request words
 * +0x20..+0x2C and the object slot +0x30 as pointers (8 bytes each on the host). Here
 * +0x20..+0x28 (type, identifier, tagged id) are u32 and +0x2C (the object, as
 * script_command_post_object and script_command_post_object_unlinked link it) and +0x30 hold guest addresses; +0x08 is the
 * s32 success flag field_message_post returns (1 queued, 0 queue full), and the retry passes
 * the four words to field_message_post as the u32s it takes.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it allocates a 0x44-byte object from heap 1 (warning when that
 * fails), keeps it at +0x30, reads a value after the opcode word (the lbl_8034C1E0
 * sentinel float, meaning 0x7FFFFFFF, or an expression, script_eval_expression) into it, clears
 * its +0x1C and +0x20 words and state, steps the cursor past the operand and prepares
 * the request (script_command_post_object_unlinked). On update (flag 2) it retries a request that did not
 * queue (warning on the fifth try) and returns 0 once the object's state reaches 2;
 * on destruct (flag 8) it returns 0. Otherwise it returns 1.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

s32 script_cmd_queue_type7_tag2(int flags_wide, ScriptCmdQueueType7Tag2ParserState *state) {
    u16 flags = (u16)flags_wide; /* skies: narrowed on entry, as on PowerPC */
    u8 *cursor;
    CommandObject *object;
    s32 value;
    u16 masked_flags;

    masked_flags = flags;
    if ((flags & 1) != 0) {
        cursor = (u8 *)HOST(state->cursor);
        cursor += 4;
        object = arena_allocate_counted_list0(1, sizeof(CommandObject));
        if (object == 0) {
            debug_print_compiled_out(script_cmd_queue_type7_tag2_message1);
        }
        state->object = GUEST(object);

        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        object->value = value;
        object->field_20 = 0;
        object->field_1C = 0;
        state->cursor = GUEST(cursor);
        object->state = 0;
        script_command_post_object_unlinked(state, 7, object->value, 2,
                    (*(FieldScriptState *)&field_script_state).next_id, object);
    }

    if ((masked_flags & 2) != 0) {
        object = (CommandObject *)HOST(state->object);
        if (state->handle == 0) {
            state->handle = field_message_post(state->handle_arg0, state->handle_arg1,
                                        state->handle_arg2, state->handle_arg3);
            state->retry_count++;
            if (state->retry_count == 5) {
                debug_print_compiled_out(script_cmd_queue_type7_tag2_message2);
            }
        } else if (object->state == 2) {
            return 0;
        }
    }

    if ((masked_flags & 8) != 0) {
        return 0;
    }
    return 1;
}

/* --- 0x80201B6C: script command: queue a type-7 request (tag 5 --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout (field_script_runtime_init
 * allocates 0x180 of them in 0x4E00 bytes), so its cursor at +0x1C is a guest address
 * (guest.h), as in script_command_parse's override; the decomp casts the u32 to a pointer,
 * which truncates a host address. The decomp also declares the request words
 * +0x20..+0x2C and the object slot +0x30 as pointers (8 bytes each on the host). Here
 * +0x20..+0x28 (type, identifier, tagged id) are u32 and +0x2C (the object, as
 * script_command_post_object and script_command_post_object_unlinked link it) and +0x30 hold guest addresses; +0x08 is the
 * s32 success flag field_message_post returns (1 queued, 0 queue full), and the retry passes
 * the four words to field_message_post as the u32s it takes.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it allocates a 0x44-byte object from heap 1 (warning when that
 * fails), keeps it at +0x30, reads a value after the opcode word (the lbl_8034C1E0
 * sentinel float, meaning 0x7FFFFFFF, or an expression, script_eval_expression) into it, clears
 * its +0x1C and +0x20 words and state, steps the cursor past the operand and prepares
 * the request (script_command_post_object_unlinked). On update (flag 2) it retries a request that did not
 * queue (warning on the fifth try) and returns 0 once the object's state reaches 2;
 * on destruct (flag 8) it returns 0. Otherwise it returns 1.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

s32 script_cmd_queue_type7_tag5(int flags_wide, ScriptCmdQueueType7Tag2ParserState *state) {
    u16 flags = (u16)flags_wide; /* skies: narrowed on entry, as on PowerPC */
    u8 *cursor;
    CommandObject *object;
    s32 value;
    u16 masked_flags;

    masked_flags = flags;
    if ((flags & 1) != 0) {
        cursor = (u8 *)HOST(state->cursor);
        cursor += 4;
        object = arena_allocate_counted_list0(1, sizeof(CommandObject));
        if (object == 0) {
            debug_print_compiled_out(script_cmd_queue_type7_tag5_message1);
        }
        state->object = GUEST(object);

        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        object->value = value;
        object->field_20 = 0;
        object->field_1C = 0;
        state->cursor = GUEST(cursor);
        object->state = 0;
        script_command_post_object_unlinked(state, 7, object->value, 5,
                    (*(FieldScriptState *)&field_script_state).next_id, object);
    }

    if ((masked_flags & 2) != 0) {
        object = (CommandObject *)HOST(state->object);
        if (state->handle == 0) {
            state->handle = field_message_post(state->handle_arg0, state->handle_arg1,
                                        state->handle_arg2, state->handle_arg3);
            state->retry_count++;
            if (state->retry_count == 5) {
                debug_print_compiled_out(script_cmd_queue_type7_tag5_message2);
            }
        } else if (object->state == 2) {
            return 0;
        }
    }

    if ((masked_flags & 8) != 0) {
        return 0;
    }
    return 1;
}

/* --- 0x80201CE0: script command: queue a type-7 request (tag 3 --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout (field_script_runtime_init
 * allocates 0x180 of them in 0x4E00 bytes), so its cursor at +0x1C is a guest address
 * (guest.h), as in script_command_parse's override; the decomp casts the u32 to a pointer,
 * which truncates a host address. The decomp also declares the request words
 * +0x20..+0x2C and the object slot +0x30 as pointers (8 bytes each on the host). Here
 * +0x20..+0x28 (type, identifier, tagged id) are u32 and +0x2C (the object, as
 * script_command_post_object and script_command_post_object_unlinked link it) and +0x30 hold guest addresses; +0x08 is the
 * s32 success flag field_message_post returns (1 queued, 0 queue full), and the retry passes
 * the four words to field_message_post as the u32s it takes.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it allocates a 0x44-byte object from heap 1 (warning when that
 * fails), keeps it at +0x30, reads a value after the opcode word (the lbl_8034C1E0
 * sentinel float, meaning 0x7FFFFFFF, or an expression, script_eval_expression) into it, clears
 * its +0x1C and +0x20 words and state, steps the cursor past the operand and prepares
 * the request (script_command_post_object_unlinked). On update (flag 2) it retries a request that did not
 * queue (warning on the fifth try) and returns 0 once the object's state reaches 2;
 * on destruct (flag 8) it returns 0. Otherwise it returns 1.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

s32 script_cmd_queue_type7_tag3(int flags_wide, ScriptCmdQueueType7Tag2ParserState *state) {
    u16 flags = (u16)flags_wide; /* skies: narrowed on entry, as on PowerPC */
    u8 *cursor;
    CommandObject *object;
    s32 value;
    u16 masked_flags;

    masked_flags = flags;
    if ((flags & 1) != 0) {
        cursor = (u8 *)HOST(state->cursor);
        cursor += 4;
        object = arena_allocate_counted_list0(1, sizeof(CommandObject));
        if (object == 0) {
            debug_print_compiled_out(script_cmd_queue_type7_tag3_message1);
        }
        state->object = GUEST(object);

        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        object->value = value;
        object->field_20 = 0;
        object->field_1C = 0;
        state->cursor = GUEST(cursor);
        object->state = 0;
        script_command_post_object_unlinked(state, 7, object->value, 3,
                    (*(FieldScriptState *)&field_script_state).next_id, object);
    }

    if ((masked_flags & 2) != 0) {
        object = (CommandObject *)HOST(state->object);
        if (state->handle == 0) {
            state->handle = field_message_post(state->handle_arg0, state->handle_arg1,
                                        state->handle_arg2, state->handle_arg3);
            state->retry_count++;
            if (state->retry_count == 5) {
                debug_print_compiled_out(script_cmd_queue_type7_tag3_message2);
            }
        } else if (object->state == 2) {
            return 0;
        }
    }

    if ((masked_flags & 8) != 0) {
        return 0;
    }
    return 1;
}

/* --- 0x80201E54: script command: queue a type-7 request (tag 4 --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout (field_script_runtime_init
 * allocates 0x180 of them in 0x4E00 bytes), so its cursor at +0x1C is a guest address
 * (guest.h), as in script_command_parse's override; the decomp casts the u32 to a pointer,
 * which truncates a host address. The decomp also declares the request words
 * +0x20..+0x2C and the object slot +0x30 as pointers (8 bytes each on the host). Here
 * +0x20..+0x28 (type, identifier, tagged id) are u32 and +0x2C (the object, as
 * script_command_post_object and script_command_post_object_unlinked link it) and +0x30 hold guest addresses; +0x08 is the
 * s32 success flag field_message_post returns (1 queued, 0 queue full), and the retry passes
 * the four words to field_message_post as the u32s it takes.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it allocates a 0x44-byte object from heap 1 (warning when that
 * fails), keeps it at +0x30, reads two values after the opcode word (each (the
 * lbl_8034C1E0 sentinel float, meaning 0x7FFFFFFF, or an expression, script_eval_expression))
 * into its +0x18 and +0x1C, clears +0x20 and its state, steps the cursor past the
 * operands and prepares the request (script_command_post_object_unlinked). On update (flag 2) it retries a
 * request that did not queue (warning on the fifth try) and returns 0 once the
 * object's state reaches 2; on destruct (flag 8) it returns 0. Otherwise it returns
 * 1.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

s32 script_cmd_queue_type7_tag4(int flags_wide, ScriptCmdQueueType7Tag2ParserState *state) {
    u16 flags = (u16)flags_wide; /* skies: narrowed on entry, as on PowerPC */
    u8 *cursor;
    ScriptCmdQueueType7Tag4CommandObject *object;
    s32 value;
    u16 masked_flags;

    masked_flags = flags;
    if ((flags & 1) != 0) {
        cursor = (u8 *)HOST(state->cursor);
        cursor += 4;
        object = arena_allocate_counted_list0(1, sizeof(ScriptCmdQueueType7Tag4CommandObject));
        if (object == 0) {
            debug_print_compiled_out(script_cmd_queue_type7_tag4_message1);
        }
        state->object = GUEST(object);

        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        object->value = value;

        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        object->second_value = value;
        object->field_20 = 0;
        state->cursor = GUEST(cursor);
        object->state = 0;
        script_command_post_object_unlinked(state, 7, object->value, 4,
                    (*(FieldScriptState *)&field_script_state).next_id, object);
    }

    if ((masked_flags & 2) != 0) {
        object = (ScriptCmdQueueType7Tag4CommandObject *)HOST(state->object);
        if (state->handle == 0) {
            state->handle = field_message_post(state->handle_arg0, state->handle_arg1,
                                        state->handle_arg2, state->handle_arg3);
            state->retry_count++;
            if (state->retry_count == 5) {
                debug_print_compiled_out(script_cmd_queue_type7_tag4_message2);
            }
        } else if (object->state == 2) {
            return 0;
        }
    }

    if ((masked_flags & 8) != 0) {
        return 0;
    }
    return 1;
}

/* --- 0x80202004: script command: queue a type-7 request (tag 1 --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout (field_script_runtime_init
 * allocates 0x180 of them in 0x4E00 bytes), so its cursor at +0x1C is a guest address
 * (guest.h), as in script_command_parse's override; the decomp casts the u32 to a pointer,
 * which truncates a host address. The decomp also declares the request words
 * +0x20..+0x2C and the object slot +0x30 as pointers (8 bytes each on the host). Here
 * +0x20..+0x28 (type, identifier, tagged id) are u32 and +0x2C (the object, as
 * script_command_post_object and script_command_post_object_unlinked link it) and +0x30 hold guest addresses; +0x08 is the
 * s32 success flag field_message_post returns (1 queued, 0 queue full), and the retry passes
 * the four words to field_message_post as the u32s it takes.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it allocates a 0x44-byte object from heap 1 (warning when that
 * fails), keeps it at +0x30, reads two values after the opcode word (each (the
 * lbl_8034C1E0 sentinel float, meaning 0x7FFFFFFF, or an expression, script_eval_expression))
 * into its +0x18 and +0x20, clears +0x1C and its state, steps the cursor past the
 * operands and prepares the request (script_command_post_object_unlinked). On update (flag 2) it retries a
 * request that did not queue (warning on the fifth try) and returns 0 once the
 * object's state reaches 2; on destruct (flag 8) it returns 0. Otherwise it returns
 * 1.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

s32 script_cmd_queue_type7_tag1(int flags_wide, ScriptCmdQueueType7Tag2ParserState *state) {
    u16 flags = (u16)flags_wide; /* skies: narrowed on entry, as on PowerPC */
    u16 masked_flags;
    u8 *cursor;
    s32 value;

    masked_flags = flags;
    if ((flags & 1) != 0) {
        ScriptCmdQueueType7Tag1CommandObject *object;

        cursor = (u8 *)HOST(state->cursor);
        cursor += 4;
        object = arena_allocate_counted_list0(1, sizeof(ScriptCmdQueueType7Tag1CommandObject));
        if (object == 0) {
            debug_print_compiled_out(script_cmd_queue_type7_tag1_message1);
        }
        state->object = GUEST(object);

        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        object->value = value;
        object->field_1C = 0;

        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        object->third_value = value;
        state->cursor = GUEST(cursor);
        object->state = 0;
        script_command_post_object_unlinked(state, 7, object->value, 1,
                    (*(FieldScriptState *)&field_script_state).next_id, object);
    }

    if ((masked_flags & 2) != 0) {
        ScriptCmdQueueType7Tag1CommandObject *object;

        object = (ScriptCmdQueueType7Tag1CommandObject *)HOST(state->object);
        if (state->handle == 0) {
            state->handle = field_message_post(state->handle_arg0, state->handle_arg1,
                                        state->handle_arg2, state->handle_arg3);
            state->retry_count++;
            if (state->retry_count == 5) {
                debug_print_compiled_out(script_cmd_queue_type7_tag1_message2);
            }
        } else if (object->state == 2) {
            return 0;
        }
    }

    if ((masked_flags & 8) != 0) {
        return 0;
    }
    return 1;
}

/* --- 0x802021B8: script command: queue a type-7 request (tag 0 --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout (field_script_runtime_init
 * allocates 0x180 of them in 0x4E00 bytes), so its cursor at +0x1C is a guest address
 * (guest.h), as in script_command_parse's override; the decomp casts the u32 to a pointer,
 * which truncates a host address. The decomp also declares the request words
 * +0x20..+0x2C and the object slot +0x30 as pointers (8 bytes each on the host). Here
 * +0x20..+0x28 (type, identifier, tagged id) are u32 and +0x2C (the object, as
 * script_command_post_object and script_command_post_object_unlinked link it) and +0x30 hold guest addresses; +0x08 is the
 * s32 success flag field_message_post returns (1 queued, 0 queue full), and the retry passes
 * the four words to field_message_post as the u32s it takes.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it allocates a 0x44-byte object from heap 1 (warning when that
 * fails), keeps it at +0x30, reads three values after the opcode word (each (the
 * lbl_8034C1E0 sentinel float, meaning 0x7FFFFFFF, or an expression, script_eval_expression))
 * into its +0x18, +0x1C and +0x20 (0x7FFFFFFF in the third becomes 0), clears its
 * state, steps the cursor past the operands and prepares the request (script_command_post_object_unlinked).
 * On update (flag 2) it retries a request that did not queue (warning on the fifth
 * try) and returns 0 once the object's state reaches 2; on destruct (flag 8) it
 * returns 0. Otherwise it returns 1.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

s32 script_cmd_queue_type7_tag0(int flags_wide, ScriptCmdQueueType7Tag2ParserState *state) {
    u16 flags = (u16)flags_wide; /* skies: narrowed on entry, as on PowerPC */
    u8 *cursor;
    ScriptCmdQueueType7Tag0CommandObject *object;
    s32 value;
    u16 masked_flags;

    masked_flags = flags;
    if ((flags & 1) != 0) {
        cursor = (u8 *)HOST(state->cursor);
        cursor += 4;
        object = arena_allocate_counted_list0(1, sizeof(ScriptCmdQueueType7Tag0CommandObject));
        if (object == 0) {
            debug_print_compiled_out(script_cmd_queue_type7_tag0_message1);
        }
        state->object = GUEST(object);

        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        object->value = value;

        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        object->second_value = value;

        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        object->third_value = value;
        state->cursor = GUEST(cursor);
        if (object->third_value == 0x7FFFFFFF) {
            object->third_value = 0;
        }
        object->state = 0;
        script_command_post_object_unlinked(state, 7, object->value, 0,
                    (*(FieldScriptState *)&field_script_state).next_id, object);
    }

    if ((masked_flags & 2) != 0) {
        object = (ScriptCmdQueueType7Tag0CommandObject *)HOST(state->object);
        if (state->handle == 0) {
            state->handle = field_message_post(state->handle_arg0, state->handle_arg1,
                                        state->handle_arg2, state->handle_arg3);
            state->retry_count++;
            if (state->retry_count == 5) {
                debug_print_compiled_out(script_cmd_queue_type7_tag0_message2);
            }
        } else if (object->state == 2) {
            return 0;
        }
    }

    if ((masked_flags & 8) != 0) {
        return 0;
    }
    return 1;
}

/* --- 0x802023BC: script command: run a scripted camera path with easing --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout (field_script_runtime_init
 * allocates 0x180 of them in 0x4E00 bytes), so its cursor at +0x1C is a guest address
 * (guest.h), as in script_command_parse's override; the decomp declares it u8 *, an 8-byte
 * field on the host. The path at +0x30 is a heap block with host pointers, so the
 * record keeps its guest address. The pointer arrays were allocated at 4 and 8 bytes
 * per node, the console's pointer size; they take sizeof(Vec3 *) per pointer instead,
 * as script_cmd_camera_path_from_view already does. The camera live_camera keeps its retail 0x58-byte
 * layout (config/data_layouts.json), so the eye word at +0x08 in the decomp's
 * (unused) view of it is a guest address.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it frees the global path (script_camera_path_free), allocates the path and
 * its arrays from heap 1 (warning when the path itself fails) and keeps it at +0x30.
 * It reads the node count after the opcode word, then for each node its position, two
 * angles, roll, duration (the sentinel meaning 0x7FFFFFFF, at least 1) and easing
 * mode, with its rotated target (point_back_along_rotation). It builds the control points of both
 * curves (bezier_handles_from_points), steps the cursor past the operands and marks the path active.
 * On update (flag 2) it advances the frame, interpolates position and target along
 * the eased curves (easing_ratio, bezier_cubic_evaluate) into the runtime camera, and at the
 * last node sets the final pose, frees the path's arrays and returns 0. On destruct
 * (flag 8) it frees them and clears the active flag. Otherwise it returns 1.
 */

#pragma STDC FP_CONTRACT ON /* retail: #pragma fp_contract on (decision 0013) */
s16 script_cmd_camera_path_eased(u32 flags, ScriptCmdCameraPathEasedParserState *state)
{
    u16 maskedFlags = flags;
    u8 *cursor;
    u8 *countCursor;
    s32 mode;
    Path *path;
    Vec3f derivedTarget;
    s32 rotation[3];
    Vec3f target;
    u32 i;
    u32 pointIndex, controlIndex, cleanupIndex;
    s32 duration;
    f32 ratio, time;
    if (flags & 1) {
        cursor = (u8 *)HOST(state->cursor);
        script_camera_path_free();
        cursor += 4;
        path = arena_allocate_counted_list0(1, sizeof(Path));
        if (!path) debug_print_compiled_out(script_cmd_camera_path_eased_message);
        state->path = GUEST(path);
        path->index = 0;
        countCursor = cursor;
        cursor = countCursor + 4;
        path->count = *(u32 *)countCursor;
        path->points = arena_allocate_counted_list0(1, path->count * sizeof(Vec3f *));
        path->targets = arena_allocate_counted_list0(1, path->count * sizeof(Vec3f *));
        path->pointControls = arena_allocate_counted_list0(1, path->count * 2 * sizeof(Vec3f *));
        path->targetControls = arena_allocate_counted_list0(1, path->count * 2 * sizeof(Vec3f *));
        path->durations = arena_allocate_counted_list0(1, path->count * 4);
        path->rolls = arena_allocate_counted_list0(1, path->count * 4);
        path->modes = arena_allocate_counted_list0(1, path->count);
        for (i = 0; i < path->count; i++) {
            path->points[i] = arena_allocate_counted_list0(1, sizeof(Vec3f));
            path->targets[i] = arena_allocate_counted_list0(1, sizeof(Vec3f));
            path->pointControls[2*i] = arena_allocate_counted_list0(1, sizeof(Vec3f));
            path->pointControls[2*i+1] = arena_allocate_counted_list0(1, sizeof(Vec3f));
            path->targetControls[2*i] = arena_allocate_counted_list0(1, sizeof(Vec3f));
            path->targetControls[2*i+1] = arena_allocate_counted_list0(1, sizeof(Vec3f));
            path->points[i]->x = script_eval_expression(&cursor);
            path->points[i]->y = script_eval_expression(&cursor);
            path->points[i]->z = script_eval_expression(&cursor);
            if (path->points[i]->x == 0.0f) path->points[i]->x = 0.1f;
            if (path->points[i]->y == 0.0f) path->points[i]->y = 0.1f;
            if (path->points[i]->z == 0.0f) path->points[i]->z = 0.1f;
            rotation[0] = (s32)(182.04445f * script_eval_expression(&cursor));
            rotation[1] = (s32)(182.04445f * script_eval_expression(&cursor));
            path->rolls[i] = script_eval_expression(&cursor);
            rotation[2] = (s32)(182.04445f * path->rolls[i]);
            if (3.4028235e38f == *(f32 *)cursor) { cursor += 4; duration = 0x7fffffff; }
            else duration = ppc_fctiwz(script_eval_expression(&cursor));
            path->durations[i] = duration;
            if (path->durations[i] <= 0) path->durations[i] = 1;
            if (3.4028235e38f == *(f32 *)cursor) { cursor += 4; mode = 0x7fffffff; }
            else mode = ppc_fctiwz(script_eval_expression(&cursor));
            path->modes[i] = mode;
            point_back_along_rotation(path->points[i], rotation, &derivedTarget, 100.0f);
            path->targets[i]->x = derivedTarget.x;
            if (path->targets[i]->x == 0.0f) path->targets[i]->x = 0.1f;
            path->targets[i]->y = derivedTarget.y;
            if (path->targets[i]->y == 0.0f) path->targets[i]->y = 0.1f;
            path->targets[i]->z = derivedTarget.z;
            if (path->targets[i]->z == 0.0f) path->targets[i]->z = 0.1f;
        }
        bezier_handles_from_points(path->count, path->points, path->pointControls);
        bezier_handles_from_points(path->count, path->targets, path->targetControls);
        state->cursor = GUEST(cursor);
        (*(FieldScriptState *)&field_script_state).active = 1;
    }
    if (maskedFlags & 2) {
        path = (Path *)HOST(state->path);
        if (state->frame == path->durations[path->index + 1]) {
            state->frame = 0;
            if (++path->index == path->count - 1) {
                points_to_rotation(path->targets[path->index], path->points[path->index], (*(FieldScriptState *)&field_script_state).angles);
                (*(FieldScriptState *)&field_script_state).vector.x = path->points[path->index]->x;
                (*(FieldScriptState *)&field_script_state).vector.y = path->points[path->index]->y;
                (*(FieldScriptState *)&field_script_state).vector.z = path->points[path->index]->z;
                (*(FieldScriptState *)&field_script_state).angles[2] = (s32)(182.04445f * path->rolls[path->index]);
        for (pointIndex = 0, controlIndex = 0, cleanupIndex = 0; cleanupIndex < path->count; pointIndex++, controlIndex += 2, cleanupIndex++) {
            if (path->points[pointIndex]) { arena_free_list0(path->points[pointIndex]); path->points[pointIndex] = 0; }
            if (path->targets[pointIndex]) { arena_free_list0(path->targets[pointIndex]); path->targets[pointIndex] = 0; }
            if (path->pointControls[controlIndex]) { arena_free_list0(path->pointControls[controlIndex]); path->pointControls[controlIndex] = 0; }
            if (path->pointControls[controlIndex+1]) { arena_free_list0(path->pointControls[controlIndex+1]); path->pointControls[controlIndex+1] = 0; }
            if (path->targetControls[controlIndex]) { arena_free_list0(path->targetControls[controlIndex]); path->targetControls[controlIndex] = 0; }
            if (path->targetControls[controlIndex+1]) { arena_free_list0(path->targetControls[controlIndex+1]); path->targetControls[controlIndex+1] = 0; }
        }
        if (path->points) { arena_free_list0(path->points); path->points = 0; }
        if (path->targets) { arena_free_list0(path->targets); path->targets = 0; }
        if (path->pointControls) { arena_free_list0(path->pointControls); path->pointControls = 0; }
        if (path->targetControls) { arena_free_list0(path->targetControls); path->targetControls = 0; }
        if (path->durations) { arena_free_list0(path->durations); path->durations = 0; }
        if (path->rolls) { arena_free_list0(path->rolls); path->rolls = 0; }
        if (path->modes) { arena_free_list0(path->modes); path->modes = 0; }
        (*(FieldScriptState *)&field_script_state).active = 0;
                return 0;
            }
        }
        ratio = easing_ratio((f32)(state->frame + 1), (f32)path->durations[path->index + 1], path->modes[path->index + 1]);
        duration = path->durations[path->index + 1];
        time = (f32)duration * ratio;
        bezier_cubic_evaluate(time, (f32)duration, path->points[path->index], path->pointControls[2*path->index], path->pointControls[2*path->index+1], path->points[path->index+1], &(*(FieldScriptState *)&field_script_state).vector);
        bezier_cubic_evaluate(time, (f32)duration, path->targets[path->index], path->targetControls[2*path->index], path->targetControls[2*path->index+1], path->targets[path->index+1], &target);
        points_to_rotation(&target, &(*(FieldScriptState *)&field_script_state).vector, (*(FieldScriptState *)&field_script_state).angles);
        (*(FieldScriptState *)&field_script_state).angles[2] = (s32)(182.04445f * (path->rolls[path->index] + ratio * (path->rolls[path->index+1] - path->rolls[path->index])));
        state->frame++;
    }
    if (maskedFlags & 8) {
        u32 cleanupIndex;
        Path *cleanupPath = (Path *)HOST(state->path);
        for (cleanupIndex = 0; cleanupIndex < cleanupPath->count; cleanupIndex++) {
            if (cleanupPath->points[cleanupIndex]) { arena_free_list0(cleanupPath->points[cleanupIndex]); cleanupPath->points[cleanupIndex] = 0; }
            if (cleanupPath->targets[cleanupIndex]) { arena_free_list0(cleanupPath->targets[cleanupIndex]); cleanupPath->targets[cleanupIndex] = 0; }
            if (cleanupPath->pointControls[2*cleanupIndex]) { arena_free_list0(cleanupPath->pointControls[2*cleanupIndex]); cleanupPath->pointControls[2*cleanupIndex] = 0; }
            if (cleanupPath->pointControls[2*cleanupIndex+1]) { arena_free_list0(cleanupPath->pointControls[2*cleanupIndex+1]); cleanupPath->pointControls[2*cleanupIndex+1] = 0; }
            if (cleanupPath->targetControls[2*cleanupIndex]) { arena_free_list0(cleanupPath->targetControls[2*cleanupIndex]); cleanupPath->targetControls[2*cleanupIndex] = 0; }
            if (cleanupPath->targetControls[2*cleanupIndex+1]) { arena_free_list0(cleanupPath->targetControls[2*cleanupIndex+1]); cleanupPath->targetControls[2*cleanupIndex+1] = 0; }
        }
        if (cleanupPath->points) { arena_free_list0(cleanupPath->points); cleanupPath->points = 0; }
        if (cleanupPath->targets) { arena_free_list0(cleanupPath->targets); cleanupPath->targets = 0; }
        if (cleanupPath->pointControls) { arena_free_list0(cleanupPath->pointControls); cleanupPath->pointControls = 0; }
        if (cleanupPath->targetControls) { arena_free_list0(cleanupPath->targetControls); cleanupPath->targetControls = 0; }
        if (cleanupPath->durations) { arena_free_list0(cleanupPath->durations); cleanupPath->durations = 0; }
        if (cleanupPath->rolls) { arena_free_list0(cleanupPath->rolls); cleanupPath->rolls = 0; }
        if (cleanupPath->modes) { arena_free_list0(cleanupPath->modes); cleanupPath->modes = 0; }
        (*(FieldScriptState *)&field_script_state).active = 0;
    }
    return 1;
}

/* --- 0x80202DEC: script command: build the camera path --- */

/*
 * Departure from the decomp: the path slot at field_script_state+0x1914 holds a guest address (guest.h), since
 * field_script_state keeps its retail 0x1920-byte layout (config/data_layouts.json) and a
 * pointer there would move the node index at +0x1918. The task record keeps its
 * retail 0x34-byte layout (field_script_runtime_init allocates 0x180 of them in 0x4E00 bytes), so
 * its cursor at +0x1C and its object at +0x30 are guest addresses too. The path is a
 * heap block allocated at its host size with host pointers, which script_camera_path_advance,
 * script_camera_path_free and bezier_handles_from_points read in place.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it frees the previous path (script_camera_path_free), allocates the path and
 * its arrays from heap 1 (warning when the path itself fails), publishes it in the
 * runtime and the record, seeds node 0 from live_camera's position and its
 * rotated target, reads each scripted node (position, two angles, roll, duration with the
 * sentinel meaning 0x7FFFFFFF, at least 1) and its rotated target, appends two
 * closing nodes that repeat the first two, builds the control points of both curves
 * (bezier_handles_from_points) and marks the path ready at node 0. It always returns 0.
 */

/* The camera live_camera keeps its retail 0x58-byte layout (config/data_layouts.json). */

/*
 * script_cmd_camera_path_build: script command: builds the scripted camera path.
 *
 * Game: an event's camera move along a path of scripted nodes.
 * In: flags (acts on 1, parse); parser, the 0x34-byte script task record (cursor +0x1C,
 *   object +0x30 as guest addresses).
 * Out: 0.
 * Side effects: frees the previous path (script_camera_path_free); allocates the new path from heap 1 and
 *   publishes it at field_script_state + 0x1914 (a guest address) and in the record; seeds node 0
 *   from the camera live_camera, reads the nodes, adds two closing nodes and builds the
 *   curves (bezier_handles_from_points).
 * Confirmed: read from code; override since the milestone 2 import (PR #44).
 */
s32 script_cmd_camera_path_build(u32 flags, ScriptCmdCameraPathBuildParser *parser)
{
    u8 *cursor;
    u8 *countCursor;
    Vec3f transformed;
    s32 rotation[3];
    ScriptCmdCameraPathBuildPath *path;
    u32 index;
    u32 sourceCount;
    s32 tail; /* control-array index in the parse loop, then the wrap-around node offset */
    u32 pointIndex;
    f32 transformScale;

    if (flags & 1) {
        cursor = (u8 *)HOST(parser->cursor);
        script_camera_path_free();
        cursor += 4;
        path = arena_allocate_counted_list0(1, sizeof(ScriptCmdCameraPathBuildPath));
        (*(FieldScriptState *)&field_script_state).path = GUEST(path);
        if (path == 0) {
            debug_print_compiled_out(script_cmd_camera_path_build_message);
        }
        parser->path = GUEST(path);

        countCursor = cursor;
        cursor = countCursor + 4;
        sourceCount = *(u32 *)countCursor + 1;
        path->nodeCount = sourceCount + 2;
        path->field_04 = 0;
        path->positions = arena_allocate_counted_list0(1, path->nodeCount * sizeof(Vec3f *));
        path->positionControls =
            arena_allocate_counted_list0(1, path->nodeCount * 2 * sizeof(Vec3f *));
        path->targets = arena_allocate_counted_list0(1, path->nodeCount * sizeof(Vec3f *));
        path->targetControls =
            arena_allocate_counted_list0(1, path->nodeCount * 2 * sizeof(Vec3f *));
        path->durations = arena_allocate_counted_list0(1, path->nodeCount * sizeof(s32));
        path->values = arena_allocate_counted_list0(1, path->nodeCount * sizeof(f32));

        path->positions[0] = arena_allocate_counted_list0(1, sizeof(Vec3f));
        path->targets[0] = arena_allocate_counted_list0(1, sizeof(Vec3f));
        path->positions[0]->x = (*(LiveCamera *)&live_camera).position.x;
        path->positions[0]->y = (*(LiveCamera *)&live_camera).position.y;
        path->positions[0]->z = (*(LiveCamera *)&live_camera).position.z;
        transformScale =
            320.0f /
            ((f32 (*)(s32, LiveCamera *, f32, f32))render_math_angle_function)((s32)(182.04445f *
                              (0.5f * (*(LiveCamera *)&live_camera).current_50)),
                        &(*(LiveCamera *)&live_camera), 0.5f, 182.04445f);
        point_back_along_rotation(path->positions[0], (*(FieldScriptState *)&field_script_state).angles,
                    path->targets[0], transformScale);

        path->values[0] = 0.005493164f * (f32)(*(FieldScriptState *)&field_script_state).angles[2];
        for (pointIndex = 0, tail = 0, index = 0;
             index < path->nodeCount - 3;
             pointIndex++, tail += 2, index++) {
            s32 duration;

            path->positions[pointIndex + 1] = arena_allocate_counted_list0(1, sizeof(Vec3f));
            path->targets[pointIndex + 1] = arena_allocate_counted_list0(1, sizeof(Vec3f));
            path->positionControls[tail] = arena_allocate_counted_list0(1, sizeof(Vec3f));
            path->positionControls[tail + 1] =
                arena_allocate_counted_list0(1, sizeof(Vec3f));
            path->targetControls[tail] = arena_allocate_counted_list0(1, sizeof(Vec3f));
            path->targetControls[tail + 1] =
                arena_allocate_counted_list0(1, sizeof(Vec3f));

            path->positions[pointIndex + 1]->x = script_eval_expression(&cursor);
            if (path->positions[pointIndex + 1]->x == 0.0f) {
                path->positions[pointIndex + 1]->x = 0.1f;
            }
            path->positions[pointIndex + 1]->y = script_eval_expression(&cursor);
            if (path->positions[pointIndex + 1]->y == 0.0f) {
                path->positions[pointIndex + 1]->y = 0.1f;
            }
            path->positions[pointIndex + 1]->z = script_eval_expression(&cursor);
            if (path->positions[pointIndex + 1]->z == 0.0f) {
                path->positions[pointIndex + 1]->z = 0.1f;
            }

            rotation[0] = (s32)(182.04445f * script_eval_expression(&cursor));
            rotation[1] = (s32)(182.04445f * script_eval_expression(&cursor));
            path->values[pointIndex + 1] = script_eval_expression(&cursor);
            rotation[2] =
                (s32)(182.04445f * path->values[pointIndex + 1]);

            if (3.4028235e38f == *(f32 *)cursor) {
                cursor += 4;
                duration = 0x7FFFFFFF;
            } else {
                duration = ppc_fctiwz(script_eval_expression(&cursor));
            }
            path->durations[pointIndex] = duration;
            if (path->durations[pointIndex] <= 0) {
                path->durations[pointIndex] = 1;
            }

            point_back_along_rotation(path->positions[pointIndex + 1], rotation, &transformed,
                        100.0f);
            path->targets[pointIndex + 1]->x = transformed.x;
            if (path->targets[pointIndex + 1]->x == 0.0f) {
                path->targets[pointIndex + 1]->x = 0.1f;
            }
            path->targets[pointIndex + 1]->y = transformed.y;
            if (path->targets[pointIndex + 1]->y == 0.0f) {
                path->targets[pointIndex + 1]->y = 0.1f;
            }
            path->targets[pointIndex + 1]->z = transformed.z;
            if (path->targets[pointIndex + 1]->z == 0.0f) {
                path->targets[pointIndex + 1]->z = 0.1f;
            }
        }

        parser->cursor = GUEST(cursor);
        path->positionControls[index * 2] = arena_allocate_counted_list0(1, sizeof(Vec3f));
        path->positionControls[index * 2 + 1] = arena_allocate_counted_list0(1, sizeof(Vec3f));
        path->targetControls[index * 2] = arena_allocate_counted_list0(1, sizeof(Vec3f));
        path->targetControls[index * 2 + 1] = arena_allocate_counted_list0(1, sizeof(Vec3f));

        tail = 0;
        do {
            path->positions[tail + sourceCount] = arena_allocate_counted_list0(1, sizeof(Vec3f));
            path->targets[tail + sourceCount] = arena_allocate_counted_list0(1, sizeof(Vec3f));
            path->positionControls[(tail + sourceCount) * 2] =
                arena_allocate_counted_list0(1, sizeof(Vec3f));
            path->positionControls[(tail + sourceCount) * 2 + 1] =
                arena_allocate_counted_list0(1, sizeof(Vec3f));
            path->targetControls[(tail + sourceCount) * 2] =
                arena_allocate_counted_list0(1, sizeof(Vec3f));
            path->targetControls[(tail + sourceCount) * 2 + 1] =
                arena_allocate_counted_list0(1, sizeof(Vec3f));

            path->positions[tail + sourceCount]->x = path->positions[1 + tail]->x;
            path->positions[tail + sourceCount]->y = path->positions[1 + tail]->y;
            path->positions[tail + sourceCount]->z = path->positions[1 + tail]->z;
            path->targets[tail + sourceCount]->x = path->targets[1 + tail]->x;
            path->targets[tail + sourceCount]->y = path->targets[1 + tail]->y;
            path->targets[tail + sourceCount]->z = path->targets[1 + tail]->z;
            path->durations[tail + sourceCount - 1] = path->durations[tail];
            tail++;
        } while (tail < 2);

        bezier_handles_from_points(path->nodeCount, path->positions, path->positionControls);
        bezier_handles_from_points(path->nodeCount, path->targets, path->targetControls);
        (*(FieldScriptState *)&field_script_state).active = 1;
        (*(FieldScriptState *)&field_script_state).pathIndex = 0;
    }
    return 0;
}

/* --- 0x802034B0: script command: run a scripted camera path from the current view --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout
 * (field_script_runtime_init allocates 0x180 of them in 0x4E00 bytes), so its cursor at +0x1C is a
 * guest address (guest.h), as in script_command_parse's override; the decomp declares it u8 *,
 * an 8-byte field on the host. The path at +0x30 is a heap block with host pointers,
 * so the record keeps its guest address. The camera live_camera keeps its retail
 * 0x58-byte layout (config/data_layouts.json), so its eye at +0x08 is a guest address
 * too, read with HOST().
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it frees the global path (script_camera_path_free), allocates the path and
 * its arrays from heap 1 (warning when the path itself fails) and keeps it at +0x30.
 * Node 0 is the camera's eye (live_camera+0x08) and its target rotated from the
 * runtime angles at a distance derived from the camera's +0x50 value; each scripted
 * node reads its position, two angles, roll and duration (the sentinel meaning
 * 0x7FFFFFFF, at least 1), with its rotated target (point_back_along_rotation). It builds the
 * control points of both curves (bezier_handles_from_points), steps the cursor past the operands and
 * marks the path active. On update (flag 2) it advances the frame, interpolates
 * position, target and roll linearly in time (bezier_cubic_evaluate) into the runtime camera,
 * and at the last node sets the final pose, frees the path and returns 0. On destruct
 * (flag 8) it frees it and clears the active flag. It returns 1 otherwise.
 */

s16 script_cmd_camera_path_from_view(u32 flags, ScriptCmdCameraPathEasedParserState *state)
{
    u16 maskedFlags = flags;
    u8 *cursor;
    u8 *countCursor;
    ScriptCmdCameraPathFromViewPath *path;
    Vec3f derivedTarget;
    s32 rotation[3];
    Vec3f target;
    u32 initIndex;
    u32 pointIndex;
    u32 controlIndex;
    u32 cleanupIndex;
    s32 duration;
    f32 scale;

    if (flags & 1) {
        cursor = (u8 *)HOST(state->cursor);
        script_camera_path_free();
        cursor += 4;
        path = arena_allocate_counted_list0(1, sizeof(ScriptCmdCameraPathFromViewPath));
        if (path == 0) debug_print_compiled_out(script_cmd_camera_path_from_view_message);
        state->path = GUEST(path);
        countCursor = cursor;
        cursor = countCursor + 4;
        path->count = *(u32 *)countCursor + 1;
        path->index = 0;
        path->points = arena_allocate_counted_list0(1, path->count * sizeof(Vec3f *));
        path->pointControls = arena_allocate_counted_list0(1, path->count * 2 * sizeof(Vec3f *));
        path->targets = arena_allocate_counted_list0(1, path->count * sizeof(Vec3f *));
        path->targetControls = arena_allocate_counted_list0(1, path->count * 2 * sizeof(Vec3f *));
        path->durations = arena_allocate_counted_list0(1, path->count * sizeof(s32));
        path->rolls = arena_allocate_counted_list0(1, path->count * sizeof(f32));
        path->points[0] = arena_allocate_counted_list0(1, sizeof(Vec3f));
        path->targets[0] = arena_allocate_counted_list0(1, sizeof(Vec3f));
        path->points[0]->x = ((Vec3f *)HOST(live_camera.eye_08))->x;
        path->points[0]->y = ((Vec3f *)HOST(live_camera.eye_08))->y;
        path->points[0]->z = ((Vec3f *)HOST(live_camera.eye_08))->z;
        scale = 320.0f / render_math_angle_function((s32)(182.04445f * (0.5f * live_camera.current_50)));
        point_back_along_rotation(path->points[0], (*(FieldScriptState *)&field_script_state).angles, path->targets[0], scale);
        path->rolls[0] = 0.005493164f * (f32)(*(FieldScriptState *)&field_script_state).angles[2];
        for (initIndex = 0; initIndex < path->count - 1; initIndex++) {
            path->points[initIndex + 1] = arena_allocate_counted_list0(1, sizeof(Vec3f));
            path->targets[initIndex + 1] = arena_allocate_counted_list0(1, sizeof(Vec3f));
            path->pointControls[2 * initIndex] = arena_allocate_counted_list0(1, sizeof(Vec3f));
            path->pointControls[2 * initIndex + 1] = arena_allocate_counted_list0(1, sizeof(Vec3f));
            path->targetControls[2 * initIndex] = arena_allocate_counted_list0(1, sizeof(Vec3f));
            path->targetControls[2 * initIndex + 1] = arena_allocate_counted_list0(1, sizeof(Vec3f));
            path->points[initIndex + 1]->x = script_eval_expression(&cursor);
            if (path->points[initIndex + 1]->x == 0.0f)
                path->points[initIndex + 1]->x = 0.1f;
            path->points[initIndex + 1]->y = script_eval_expression(&cursor);
            if (path->points[initIndex + 1]->y == 0.0f)
                path->points[initIndex + 1]->y = 0.1f;
            path->points[initIndex + 1]->z = script_eval_expression(&cursor);
            if (path->points[initIndex + 1]->z == 0.0f)
                path->points[initIndex + 1]->z = 0.1f;
            rotation[0] = (s32)(182.04445f * script_eval_expression(&cursor));
            rotation[1] = (s32)(182.04445f * script_eval_expression(&cursor));
            path->rolls[initIndex + 1] = script_eval_expression(&cursor);
            rotation[2] = (s32)(182.04445f * path->rolls[initIndex + 1]);
            if (3.4028235e38f == *(f32 *)cursor) { cursor += 4; duration = 0x7FFFFFFF; }
            else duration = ppc_fctiwz(script_eval_expression(&cursor));
            path->durations[initIndex] = duration;
            if (path->durations[initIndex] <= 0) path->durations[initIndex] = 1;
            point_back_along_rotation(path->points[initIndex + 1], rotation, &derivedTarget, 100.0f);
            path->targets[initIndex + 1]->x = derivedTarget.x;
            if (path->targets[initIndex + 1]->x == 0.0f)
                path->targets[initIndex + 1]->x = 0.1f;
            path->targets[initIndex + 1]->y = derivedTarget.y;
            if (path->targets[initIndex + 1]->y == 0.0f)
                path->targets[initIndex + 1]->y = 0.1f;
            path->targets[initIndex + 1]->z = derivedTarget.z;
            if (path->targets[initIndex + 1]->z == 0.0f)
                path->targets[initIndex + 1]->z = 0.1f;
        }
        bezier_handles_from_points(path->count, path->points, path->pointControls);
        bezier_handles_from_points(path->count, path->targets, path->targetControls);
        state->cursor = GUEST(cursor);
        (*(FieldScriptState *)&field_script_state).active = 1;
    }

    if (maskedFlags & 2) {
        path = (ScriptCmdCameraPathFromViewPath *)HOST(state->path);
        if (state->frame == path->durations[path->index]) {
            state->frame = 0;
            path->index++;
            if (path->index >= path->count - 1) {
                points_to_rotation(path->targets[path->index], path->points[path->index], (*(FieldScriptState *)&field_script_state).angles);
                (*(FieldScriptState *)&field_script_state).vector.x = path->points[path->index]->x;
                (*(FieldScriptState *)&field_script_state).vector.y = path->points[path->index]->y;
                (*(FieldScriptState *)&field_script_state).vector.z = path->points[path->index]->z;
                if (path->points[0] != 0) { arena_free_list0(path->points[0]); path->points[0] = 0; }
                if (path->targets[0] != 0) { arena_free_list0(path->targets[0]); path->targets[0] = 0; }
                for (pointIndex = 0, controlIndex = 0, cleanupIndex = 0;
                     cleanupIndex < path->count - 1;
                     pointIndex++, controlIndex += 2, cleanupIndex++) {
                    if (path->points[pointIndex + 1] != 0) { arena_free_list0(path->points[pointIndex + 1]); path->points[pointIndex + 1] = 0; }
                    if (path->targets[pointIndex + 1] != 0) { arena_free_list0(path->targets[pointIndex + 1]); path->targets[pointIndex + 1] = 0; }
                    if (path->pointControls[controlIndex] != 0) { arena_free_list0(path->pointControls[controlIndex]); path->pointControls[controlIndex] = 0; }
                    if (path->pointControls[controlIndex + 1] != 0) { arena_free_list0(path->pointControls[controlIndex + 1]); path->pointControls[controlIndex + 1] = 0; }
                    if (path->targetControls[controlIndex] != 0) { arena_free_list0(path->targetControls[controlIndex]); path->targetControls[controlIndex] = 0; }
                    if (path->targetControls[controlIndex + 1] != 0) { arena_free_list0(path->targetControls[controlIndex + 1]); path->targetControls[controlIndex + 1] = 0; }
                }
                if (path->rolls != 0) { arena_free_list0(path->rolls); path->rolls = 0; }
                if (path->points != 0) { arena_free_list0(path->points); path->points = 0; }
                if (path->targets != 0) { arena_free_list0(path->targets); path->targets = 0; }
                if (path->pointControls != 0) { arena_free_list0(path->pointControls); path->pointControls = 0; }
                if (path->targetControls != 0) { arena_free_list0(path->targetControls); path->targetControls = 0; }
                if (path->durations != 0) { arena_free_list0(path->durations); path->durations = 0; }
                (*(FieldScriptState *)&field_script_state).active = 0;
                return 0;
            }
        }
        bezier_cubic_evaluate((f32)state->frame, (f32)path->durations[path->index],
                    path->points[path->index], path->pointControls[2 * path->index],
                    path->pointControls[2 * path->index + 1], path->points[path->index + 1],
                    &(*(FieldScriptState *)&field_script_state).vector);
        bezier_cubic_evaluate((f32)state->frame, (f32)path->durations[path->index],
                    path->targets[path->index], path->targetControls[2 * path->index],
                    path->targetControls[2 * path->index + 1], path->targets[path->index + 1], &target);
        points_to_rotation(&target, &(*(FieldScriptState *)&field_script_state).vector, (*(FieldScriptState *)&field_script_state).angles);
        (*(FieldScriptState *)&field_script_state).angles[2] = (s32)(182.04445f *
            (path->rolls[path->index] +
             ((f32)state->frame / (f32)path->durations[path->index]) *
             (path->rolls[path->index + 1] - path->rolls[path->index])));
        state->frame++;
    }
    if (maskedFlags & 8) {
        u32 i;
        ScriptCmdCameraPathFromViewPath *cleanupPath;
        cleanupPath = (ScriptCmdCameraPathFromViewPath *)HOST(state->path);
        if (cleanupPath->points[0] != 0) { arena_free_list0(cleanupPath->points[0]); cleanupPath->points[0] = 0; }
        if (cleanupPath->targets[0] != 0) { arena_free_list0(cleanupPath->targets[0]); cleanupPath->targets[0] = 0; }
        for (i = 0; i < cleanupPath->count - 1; i++) {
            if (cleanupPath->points[i + 1] != 0) { arena_free_list0(cleanupPath->points[i + 1]); cleanupPath->points[i + 1] = 0; }
            if (cleanupPath->targets[i + 1] != 0) { arena_free_list0(cleanupPath->targets[i + 1]); cleanupPath->targets[i + 1] = 0; }
            if (cleanupPath->pointControls[2 * i] != 0) { arena_free_list0(cleanupPath->pointControls[2 * i]); cleanupPath->pointControls[2 * i] = 0; }
            if (cleanupPath->pointControls[2 * i + 1] != 0) { arena_free_list0(cleanupPath->pointControls[2 * i + 1]); cleanupPath->pointControls[2 * i + 1] = 0; }
            if (cleanupPath->targetControls[2 * i] != 0) { arena_free_list0(cleanupPath->targetControls[2 * i]); cleanupPath->targetControls[2 * i] = 0; }
            if (cleanupPath->targetControls[2 * i + 1] != 0) { arena_free_list0(cleanupPath->targetControls[2 * i + 1]); cleanupPath->targetControls[2 * i + 1] = 0; }
        }
        if (cleanupPath->rolls != 0) { arena_free_list0(cleanupPath->rolls); cleanupPath->rolls = 0; }
        if (cleanupPath->points != 0) { arena_free_list0(cleanupPath->points); cleanupPath->points = 0; }
        if (cleanupPath->targets != 0) { arena_free_list0(cleanupPath->targets); cleanupPath->targets = 0; }
        if (cleanupPath->pointControls != 0) { arena_free_list0(cleanupPath->pointControls); cleanupPath->pointControls = 0; }
        if (cleanupPath->targetControls != 0) { arena_free_list0(cleanupPath->targetControls); cleanupPath->targetControls = 0; }
        if (cleanupPath->durations != 0) { arena_free_list0(cleanupPath->durations); cleanupPath->durations = 0; }
        (*(FieldScriptState *)&field_script_state).active = 0;
        return 1;
    }
    return 1;
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x80203FFC: script command: run a scripted camera path with explicit targets --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout
 * (field_script_runtime_init allocates 0x180 of them in 0x4E00 bytes), so its cursor at +0x1C is a
 * guest address (guest.h), as in script_command_parse's override; the decomp declares it u8 *,
 * an 8-byte field on the host. The path at +0x30 is a heap block with host pointers,
 * so the record keeps its guest address. The camera live_camera keeps its retail
 * 0x58-byte layout (config/data_layouts.json), so its eye at +0x08 is a guest address
 * too, read with HOST().
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it frees the global path (script_camera_path_free), allocates the path and
 * its arrays from heap 1 (warning when the path itself fails) and keeps it at +0x30.
 * Node 0 is the camera's eye (live_camera+0x08) and its target rotated from the
 * runtime angles at a distance derived from the camera's +0x50 value; each scripted
 * node reads its position, its target and its duration (the sentinel meaning
 * 0x7FFFFFFF, at least 1). It builds the control points of both curves (bezier_handles_from_points),
 * steps the cursor past the operands and marks the path active. On update (flag 2) it
 * advances the frame and interpolates position and target (bezier_cubic_evaluate) into the
 * runtime camera, and at the last node sets the final pose, frees the path and
 * returns 0. On destruct (flag 8) it frees it and clears the active flag. It returns
 * 1 otherwise.
 */

s16 script_cmd_camera_path_targets(u32 flags, ScriptCmdCameraPathEasedParserState *state)
{
    u16 maskedFlags = flags;
    u8 *cursor;
    u8 *countCursor;
    ScriptCmdCameraPathTargetsPath *path;
    Vec3f target;
    u32 initIndex;
    u32 pointIndex;
    u32 controlIndex;
    u32 cleanupIndex;
    s32 duration;
    f32 scale;

    if (flags & 1) {
        cursor = (u8 *)HOST(state->cursor);
        script_camera_path_free();
        cursor += 4;
        path = arena_allocate_counted_list0(1, sizeof(ScriptCmdCameraPathTargetsPath));
        if (path == 0) debug_print_compiled_out(script_cmd_camera_path_targets_message);
        state->path = GUEST(path);
        countCursor = cursor;
        cursor = countCursor + 4;
        path->count = *(u32 *)countCursor + 1;
        path->index = 0;
        path->points = arena_allocate_counted_list0(1, path->count * sizeof(Vec3f *));
        path->pointControls = arena_allocate_counted_list0(1, path->count * 2 * sizeof(Vec3f *));
        path->targets = arena_allocate_counted_list0(1, path->count * sizeof(Vec3f *));
        path->targetControls = arena_allocate_counted_list0(1, path->count * 2 * sizeof(Vec3f *));
        path->durations = arena_allocate_counted_list0(1, path->count * sizeof(s32));
        path->points[0] = arena_allocate_counted_list0(1, sizeof(Vec3f));
        path->targets[0] = arena_allocate_counted_list0(1, sizeof(Vec3f));
        path->points[0]->x = ((Vec3f *)HOST(live_camera.eye_08))->x;
        path->points[0]->y = ((Vec3f *)HOST(live_camera.eye_08))->y;
        path->points[0]->z = ((Vec3f *)HOST(live_camera.eye_08))->z;
        scale = 320.0f / render_math_angle_function((s32)(182.04445f * (0.5f * live_camera.current_50)));
        point_back_along_rotation(path->points[0], (*(FieldScriptState *)&field_script_state).angles, path->targets[0], scale);
        for (initIndex = 0; initIndex < path->count - 1; initIndex++) {
            path->points[initIndex + 1] = arena_allocate_counted_list0(1, sizeof(Vec3f));
            path->targets[initIndex + 1] = arena_allocate_counted_list0(1, sizeof(Vec3f));
            path->pointControls[2 * initIndex] = arena_allocate_counted_list0(1, sizeof(Vec3f));
            path->pointControls[2 * initIndex + 1] = arena_allocate_counted_list0(1, sizeof(Vec3f));
            path->targetControls[2 * initIndex] = arena_allocate_counted_list0(1, sizeof(Vec3f));
            path->targetControls[2 * initIndex + 1] = arena_allocate_counted_list0(1, sizeof(Vec3f));
            path->points[initIndex + 1]->x = script_eval_expression(&cursor);
            if (path->points[initIndex + 1]->x == 0.0f)
                path->points[initIndex + 1]->x = 1e-5f;
            path->points[initIndex + 1]->y = script_eval_expression(&cursor);
            if (path->points[initIndex + 1]->y == 0.0f)
                path->points[initIndex + 1]->y = 1e-5f;
            path->points[initIndex + 1]->z = script_eval_expression(&cursor);
            if (path->points[initIndex + 1]->z == 0.0f)
                path->points[initIndex + 1]->z = 1e-5f;
            path->targets[initIndex + 1]->x = script_eval_expression(&cursor);
            if (path->targets[initIndex + 1]->x == 0.0f)
                path->targets[initIndex + 1]->x = 1e-5f;
            path->targets[initIndex + 1]->y = script_eval_expression(&cursor);
            if (path->targets[initIndex + 1]->y == 0.0f)
                path->targets[initIndex + 1]->y = 1e-5f;
            path->targets[initIndex + 1]->z = script_eval_expression(&cursor);
            if (path->targets[initIndex + 1]->z == 0.0f)
                path->targets[initIndex + 1]->z = 1e-5f;
            if (3.4028235e38f == *(f32 *)cursor) { cursor += 4; duration = 0x7FFFFFFF; }
            else duration = ppc_fctiwz(script_eval_expression(&cursor));
            path->durations[initIndex] = duration;
            if (path->durations[initIndex] <= 0) path->durations[initIndex] = 1;
        }
        bezier_handles_from_points(path->count, path->points, path->pointControls);
        bezier_handles_from_points(path->count, path->targets, path->targetControls);
        state->cursor = GUEST(cursor);
        (*(FieldScriptState *)&field_script_state).active = 1;
    }

    if (maskedFlags & 2) {
        path = (ScriptCmdCameraPathTargetsPath *)HOST(state->path);
        if (state->frame == path->durations[path->index]) {
            state->frame = 0;
            path->index++;
            if (path->index >= path->count - 1) {
                points_to_rotation(path->targets[path->index], path->points[path->index], (*(FieldScriptState *)&field_script_state).angles);
                (*(FieldScriptState *)&field_script_state).vector.x = path->points[path->index]->x;
                (*(FieldScriptState *)&field_script_state).vector.y = path->points[path->index]->y;
                (*(FieldScriptState *)&field_script_state).vector.z = path->points[path->index]->z;
                if (path->points[0] != 0) { arena_free_list0(path->points[0]); path->points[0] = 0; }
                if (path->targets[0] != 0) { arena_free_list0(path->targets[0]); path->targets[0] = 0; }
                for (pointIndex = 0, controlIndex = 0, cleanupIndex = 0;
                     cleanupIndex < path->count - 1;
                     pointIndex++, controlIndex += 2, cleanupIndex++) {
                    if (path->points[pointIndex + 1] != 0) { arena_free_list0(path->points[pointIndex + 1]); path->points[pointIndex + 1] = 0; }
                    if (path->targets[pointIndex + 1] != 0) { arena_free_list0(path->targets[pointIndex + 1]); path->targets[pointIndex + 1] = 0; }
                    if (path->pointControls[controlIndex] != 0) { arena_free_list0(path->pointControls[controlIndex]); path->pointControls[controlIndex] = 0; }
                    if (path->pointControls[controlIndex + 1] != 0) { arena_free_list0(path->pointControls[controlIndex + 1]); path->pointControls[controlIndex + 1] = 0; }
                    if (path->targetControls[controlIndex] != 0) { arena_free_list0(path->targetControls[controlIndex]); path->targetControls[controlIndex] = 0; }
                    if (path->targetControls[controlIndex + 1] != 0) { arena_free_list0(path->targetControls[controlIndex + 1]); path->targetControls[controlIndex + 1] = 0; }
                }
                if (path->points != 0) { arena_free_list0(path->points); path->points = 0; }
                if (path->targets != 0) { arena_free_list0(path->targets); path->targets = 0; }
                if (path->pointControls != 0) { arena_free_list0(path->pointControls); path->pointControls = 0; }
                if (path->targetControls != 0) { arena_free_list0(path->targetControls); path->targetControls = 0; }
                if (path->durations != 0) { arena_free_list0(path->durations); path->durations = 0; }
                (*(FieldScriptState *)&field_script_state).active = 0;
                return 0;
            }
        }
        bezier_cubic_evaluate((f32)state->frame, (f32)path->durations[path->index],
                    path->points[path->index], path->pointControls[2 * path->index],
                    path->pointControls[2 * path->index + 1], path->points[path->index + 1],
                    &(*(FieldScriptState *)&field_script_state).vector);
        bezier_cubic_evaluate((f32)state->frame, (f32)path->durations[path->index],
                    path->targets[path->index], path->targetControls[2 * path->index],
                    path->targetControls[2 * path->index + 1], path->targets[path->index + 1], &target);
        points_to_rotation(&target, &(*(FieldScriptState *)&field_script_state).vector, (*(FieldScriptState *)&field_script_state).angles);
        state->frame++;
    }
    if (maskedFlags & 8) {
        u32 i;
        ScriptCmdCameraPathTargetsPath *cleanupPath;
        cleanupPath = (ScriptCmdCameraPathTargetsPath *)HOST(state->path);
        if (cleanupPath->points[0] != 0) { arena_free_list0(cleanupPath->points[0]); cleanupPath->points[0] = 0; }
        if (cleanupPath->targets[0] != 0) { arena_free_list0(cleanupPath->targets[0]); cleanupPath->targets[0] = 0; }
        for (i = 0; i < cleanupPath->count - 1; i++) {
            if (cleanupPath->points[i + 1] != 0) { arena_free_list0(cleanupPath->points[i + 1]); cleanupPath->points[i + 1] = 0; }
            if (cleanupPath->targets[i + 1] != 0) { arena_free_list0(cleanupPath->targets[i + 1]); cleanupPath->targets[i + 1] = 0; }
            if (cleanupPath->pointControls[2 * i] != 0) { arena_free_list0(cleanupPath->pointControls[2 * i]); cleanupPath->pointControls[2 * i] = 0; }
            if (cleanupPath->pointControls[2 * i + 1] != 0) { arena_free_list0(cleanupPath->pointControls[2 * i + 1]); cleanupPath->pointControls[2 * i + 1] = 0; }
            if (cleanupPath->targetControls[2 * i] != 0) { arena_free_list0(cleanupPath->targetControls[2 * i]); cleanupPath->targetControls[2 * i] = 0; }
            if (cleanupPath->targetControls[2 * i + 1] != 0) { arena_free_list0(cleanupPath->targetControls[2 * i + 1]); cleanupPath->targetControls[2 * i + 1] = 0; }
        }
        if (cleanupPath->points != 0) { arena_free_list0(cleanupPath->points); cleanupPath->points = 0; }
        if (cleanupPath->targets != 0) { arena_free_list0(cleanupPath->targets); cleanupPath->targets = 0; }
        if (cleanupPath->pointControls != 0) { arena_free_list0(cleanupPath->pointControls); cleanupPath->pointControls = 0; }
        if (cleanupPath->targetControls != 0) { arena_free_list0(cleanupPath->targetControls); cleanupPath->targetControls = 0; }
        if (cleanupPath->durations != 0) { arena_free_list0(cleanupPath->durations); cleanupPath->durations = 0; }
        (*(FieldScriptState *)&field_script_state).active = 0;
    }
    return 1;
}

/* --- 0x802049BC: script command: set up the fn_80097xxx camera effect --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout (field_script_runtime_init
 * allocates 0x180 of them in 0x4E00 bytes), so its cursor at +0x1C is a guest address
 * (guest.h), as in script_command_parse's override; the decomp declares it u8 *, an 8-byte
 * field on the host.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it frees the global path (script_camera_path_free) and reads eight operands
 * after the opcode word: three floats, a value (the lbl_8034C1E0 sentinel float,
 * meaning 0x7FFFFFFF, or an expression, script_eval_expression), three floats and an enable word
 * (likewise). It steps the cursor past them, replaces sentinel floats with defaults
 * (lbl_8034C204, lbl_8034C234), and configures the effect through camera_view_request_start(2),
 * camera_request_set_opt1000_value_scalar, camera_request_set_vector28, camera_request_set_vector10 and camera_request_set_vector1c, then camera_request_set_flag0(1) when the
 * enable word is 0, else camera_request_set_flag0(0). It returns 1 on destruct (flag 8), else 0.
 */

s16 script_cmd_camera_effect_setup(u32 flags, ParserState *state)
{
    u16 masked_flags = flags;
    u16 value;
    u16 enabled;
    s32 parsed_value;
    f32 first;
    f32 second;
    f32 third;
    f32 fourth;
    f32 fifth;
    f32 sixth;
    f32 fourth_sentinel;
    u8 *cursor;

    if ((flags & 1) != 0) {
        cursor = (u8 *)HOST(state->cursor_1C);
        script_camera_path_free();
        cursor += 4;
        first = script_eval_expression(&cursor);
        second = script_eval_expression(&cursor);
        third = script_eval_expression(&cursor);
        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            parsed_value = 0x7FFFFFFF;
        } else {
            parsed_value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        value = (u16)parsed_value;
        fourth = script_eval_expression(&cursor);
        fifth = script_eval_expression(&cursor);
        sixth = script_eval_expression(&cursor);
        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            parsed_value = 0x7FFFFFFF;
        } else {
            parsed_value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        enabled = (u16)parsed_value;
        fourth_sentinel = 3.4028235e38f;
        state->cursor_1C = GUEST(cursor);
        if (fourth_sentinel == fourth) {
            fourth = 0.0f;
        }
        if (3.4028235e38f == fifth) {
            fifth = 14.0f;
        }
        if (3.4028235e38f == sixth) {
            sixth = 0.0f;
        }
        camera_view_request_start(2);
        camera_request_set_opt1000_value_scalar(value, fifth);
        camera_request_set_vector28(0.0f, 0.0f, 0.0f);
        camera_request_set_vector10(fourth, fifth, sixth);
        camera_request_set_vector1c(first, second, third);
        if (enabled == 0) {
            ((void (*)(s16))camera_request_set_flag0)(1);
        } else {
            ((void (*)(s16))camera_request_set_flag0)(0);
        }
    }

    if ((masked_flags & 8) != 0) {
        return 1;
    }
    return 0;
}

/* --- 0x80204BE8: script command: place the camera and aim it at a point --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout (field_script_runtime_init
 * allocates 0x180 of them in 0x4E00 bytes), so its cursor at +0x1C is a guest address
 * (guest.h), as in script_command_parse's override; the decomp declares it u8 *, an 8-byte
 * field on the host.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it frees the global path (script_camera_path_free), reads a position and a
 * target (six expressions) after the opcode word and steps the cursor past them. The
 * position goes to field_script_state+0x18FC and the angles that aim it at the target
 * (points_to_rotation) to +0x1908. It returns 1 on destruct (flag 8), else 0.
 */

s16 script_cmd_camera_place_aim(u32 flags, ScriptCmdLoadPairTableParserState *state)
{
    u16 narrowed_flags = flags;

    if ((flags & 1) != 0) {
        u8 *cursor;
        Vec3f first;
        Vec3f second;

        cursor = (u8 *)HOST(state->cursor);
        script_camera_path_free();
        cursor += 4;

        first.x = script_eval_expression(&cursor);
        first.y = script_eval_expression(&cursor);
        first.z = script_eval_expression(&cursor);
        second.x = script_eval_expression(&cursor);
        second.y = script_eval_expression(&cursor);
        second.z = script_eval_expression(&cursor);

        state->cursor = GUEST(cursor);
        (*(FieldScriptState *)&field_script_state).vector.x = first.x;
        (*(FieldScriptState *)&field_script_state).vector.y = first.y;
        (*(FieldScriptState *)&field_script_state).vector.z = first.z;
        points_to_rotation(&second, &first,
                    (*(FieldScriptState *)&field_script_state).angles);
    }

    if ((narrowed_flags & 8) != 0) {
        return 1;
    }
    return 0;
}

/* --- 0x80204CD0: script command: set the camera position and angles --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout (field_script_runtime_init
 * allocates 0x180 of them in 0x4E00 bytes), so its cursor at +0x1C is a guest address
 * (guest.h), as in script_command_parse's override; the decomp declares it u8 *, an 8-byte
 * field on the host.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it frees the global path (script_camera_path_free), reads six expressions
 * after the opcode word and steps the cursor past them. The first three go to
 * field_script_state+0x18FC as the position and the last three, scaled by lbl_8034C1F0 to
 * angle units, to +0x1908. It returns 1 on destruct (flag 8), else 0.
 */

s32 script_cmd_camera_set_pose(u32 flags, ParserState *state)
{
    f32 first;
    f32 second;
    f32 third;
    f32 fourth;
    f32 fifth;
    f32 sixth;
    u16 masked_flags = flags;
    u8 *cursor;

    if ((flags & 1) != 0) {
        cursor = (u8 *)HOST(state->cursor_1C);

        script_camera_path_free();
        cursor += 4;
        first = script_eval_expression(&cursor);
        second = script_eval_expression(&cursor);
        third = script_eval_expression(&cursor);
        fourth = script_eval_expression(&cursor);
        fifth = script_eval_expression(&cursor);
        sixth = script_eval_expression(&cursor);
        state->cursor_1C = GUEST(cursor);
        (*(FieldScriptState *)&field_script_state).vector.x = first;
        (*(FieldScriptState *)&field_script_state).vector.y = second;
        (*(FieldScriptState *)&field_script_state).vector.z = third;
        (*(FieldScriptState *)&field_script_state).angles[0] = (s32)(182.04445f * fourth);
        (*(FieldScriptState *)&field_script_state).angles[1] = (s32)(182.04445f * fifth);
        (*(FieldScriptState *)&field_script_state).angles[2] = (s32)(182.04445f * sixth);
    }

    if ((masked_flags & 8) != 0) {
        return 1;
    }
    return 0;
}

/* --- 0x80204E28: script command: ease the camera's field of view --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout (field_script_runtime_init allocates
 * 0x180 of them in 0x4E00 bytes), so its cursor at +0x1C is a guest address
 * (guest.h), as in script_command_parse's override; the decomp declares it u8 *, an 8-byte
 * field on the host.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it reads a value (an expression) and a frame count (the
 * lbl_8034C1E0 sentinel float, meaning 0x7FFFFFFF, or an expression, script_eval_expression)
 * after the opcode word and steps the cursor past them. A count of 0 becomes 1 and a
 * sentinel value takes lbl_8034C238; it calls camera_ease_field_of_view(count, value). It returns 1
 * on destruct (flag 8), else 0.
 */

/*
 * script_cmd_camera_fov_eased: script command: ease the camera's field of view.
 *
 * Game: reads a field of view (the default lbl_8034C238 for the sentinel) and a frame count, and
 *   calls camera_ease_field_of_view.
 * In: flags (the message: 1 parse, 2 tick, 8 end), state (the script task record; its cursor at
 *   +0x1C).
 * Out: the handler's answer to the message (field_script_runtime_tick reads it: 0 lets the script
 *   go on).
 * Side effects: starts the ease. Steps the cursor past the command.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s16 script_cmd_camera_fov_eased(u32 flags, ParserState *state) {
    u16 narrowed_flags;

    narrowed_flags = flags;
    if ((flags & 1) != 0) {
        u8 *cursor;
        f32 value;
        u32 count;

        cursor = (u8 *)HOST(state->cursor_1C) + 4;
        value = script_eval_expression(&cursor);
        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            count = 0x7FFFFFFF;
        } else {
            count = ppc_fctiwz(script_eval_expression(&cursor));
        }
        state->cursor_1C = GUEST(cursor);
        if (count == 0) {
            count = 1;
        }
        if (3.4028235e38f == value) {
            camera_ease_field_of_view(count, 60.0f);
        } else {
            camera_ease_field_of_view(count, value);
        }
    }

    return (narrowed_flags >> 3) & 1;
}

/* --- 0x80204F04: script command: set the camera's field of view --- */

/*
 * Departure from the decomp: the
 * task record keeps its retail 0x34-byte layout (field_script_runtime_init allocates 0x180 of them
 * in 0x4E00 bytes), so its cursor at +0x1C is a guest address (guest.h), as in
 * script_command_parse's override; the decomp declares it u8 *, an 8-byte field on the host.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it reads a value (an expression) after the opcode word and steps
 * the cursor past it. A sentinel value takes lbl_8034C238; it calls camera_ease_field_of_view(1,
 * value). It returns 1 on destruct (flag 8), else 0.
 */

/*
 * script_cmd_camera_fov: script command: set the camera's field of view.
 *
 * Game: reads a field of view (the default lbl_8034C238 for the sentinel) and applies it in one
 *   frame (camera_ease_field_of_view).
 * In: flags (the message: 1 parse, 2 tick, 8 end), state (the script task record; its cursor at
 *   +0x1C).
 * Out: the handler's answer to the message (field_script_runtime_tick reads it: 0 lets the script
 *   go on).
 * Side effects: sets the field of view. Steps the cursor past the command.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s16 script_cmd_camera_fov(u32 flags, ScriptCmdLoadPairTableParserState* state) {
    u16 narrowed_flags;

    narrowed_flags = flags;
    if ((flags & 1) != 0) {
        u8* cursor;
        f32 zero;
        f32 value;

        cursor = (u8 *)HOST(state->cursor);
        cursor += 4;
        value = script_eval_expression(&cursor);
        zero = 3.4028235e38f;
        state->cursor = GUEST(cursor);
        if (zero == value) {
            camera_ease_field_of_view(1, 60.0f);
        } else {
            camera_ease_field_of_view(1, value);
        }
    }

    return (narrowed_flags >> 3) & 1;
}

/* --- 0x80204F8C: script command: turn the script camera to face a point --- */

/*
 * script_cmd_camera_face_point: script command: turn the script camera to face a point.
 *
 * Game: reads a point and a frame count, works out the angles from the script camera's position to
 *   the point (points_to_rotation) and either sets them at once or steps the three angles of the script
 *   camera (in field_script_state) there over the count.
 * In: flags (the message: 1 parse, 2 tick, 8 end), state (the script task record; its cursor at
 *   +0x1C).
 * Out: the handler's answer to the message (field_script_runtime_tick reads it: 0 lets the script
 *   go on).
 * Side effects: frees the camera path; allocates a 0x1C-byte block for the steps; sets and clears
 *   the camera's active flag. Steps the cursor past the command.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s16 script_cmd_camera_face_point(u32 flags, ScriptCmdCameraFacePointState *state)
{
    s32 count;
    u16 masked_flags;

    masked_flags = flags;
    if ((flags & 1) != 0) {
        ScriptCmdCameraFacePointObject *object;
        Vec3f target;
        s32 angles[3];
        u8 *cursor;

        cursor = ((u8 *)skies_host_address(state->cursor));
        script_camera_path_free();
        cursor += 4;
        target.x = script_eval_expression(&cursor);
        target.y = script_eval_expression(&cursor);
        target.z = script_eval_expression(&cursor);
        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            count = 0x7FFFFFFF;
        } else {
            count = ppc_fctiwz(script_eval_expression(&cursor));
        }
        state->cursor = skies_guest_address(cursor);
        points_to_rotation(&target, &(*(FieldScriptState *)&field_script_state).vector, angles);
        if (count <= 0 || count == 1) {
            (*(FieldScriptState *)&field_script_state).angles[0] = angles[0];
            (*(FieldScriptState *)&field_script_state).angles[1] = angles[1];
            (*(FieldScriptState *)&field_script_state).angles[2] = angles[2];
            return 0;
        }

        (*(FieldScriptState *)&field_script_state).active = 1;
        object = arena_allocate_counted_list0(1, 0x1C);
        object->count = count;
        object->delta_x = (s16)(angles[0] - (*(FieldScriptState *)&field_script_state).angles[0]) / count;
        object->delta_y = (s16)(angles[1] - (*(FieldScriptState *)&field_script_state).angles[1]) / count;
        object->delta_z = (s16)(angles[2] - (*(FieldScriptState *)&field_script_state).angles[2]) / count;
        object->target_x = angles[0];
        object->target_y = angles[1];
        object->target_z = angles[2];
        state->object = skies_guest_address(object);
    }

    if ((masked_flags & 2) != 0) {
        ScriptCmdCameraFacePointObject *object = ((ScriptCmdCameraFacePointObject *)skies_host_address(state->object));
        s16 frame;

        (*(FieldScriptState *)&field_script_state).angles[0] += object->delta_x;
        (*(FieldScriptState *)&field_script_state).angles[1] += object->delta_y;
        (*(FieldScriptState *)&field_script_state).angles[2] += object->delta_z;
        frame = state->frame;
        frame++;
        state->frame = frame;
        if (frame == object->count) {
            (*(FieldScriptState *)&field_script_state).angles[0] = object->target_x;
            (*(FieldScriptState *)&field_script_state).angles[1] = object->target_y;
            (*(FieldScriptState *)&field_script_state).angles[2] = object->target_z;
            (*(FieldScriptState *)&field_script_state).active = 0;
            return 0;
        }
    }

    if ((masked_flags & 8) != 0) {
        (*(FieldScriptState *)&field_script_state).active = 0;
    }
    return 1;
}

/* --- 0x802051D0: script command: set script variable 12 --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout
 * (field_script_runtime_init allocates 0x180 of them in 0x4E00 bytes), so its cursor at +0x1C is a
 * guest address (guest.h), as in script_command_parse's override; the decomp declares it u8 *,
 * an 8-byte field on the host.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it reads a value (the lbl_8034C1E0 sentinel float, meaning
 * 0x7FFFFFFF, or an expression, script_eval_expression) after the opcode word, stores it at
 * field_script_state+0x1574 and steps the cursor past it. It returns 1 on destruct (flag
 * 8), else 0.
 */

/*
 * script_cmd_set_variable12: script command: set script variable 12.
 *
 * Game: reads a value and stores it in script variable 12 (field_script_state +0x1574).
 * In: flags (the message: 1 parse, 2 tick, 8 end), state (the script task record; its cursor at
 *   +0x1C).
 * Out: the handler's answer to the message (field_script_runtime_tick reads it: 0 lets the script
 *   go on).
 * Side effects: writes the variable. Steps the cursor past the command.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s32 script_cmd_set_variable12(u32 flags, ParserState *state)
{
    u16 narrowed_flags = flags;
    u8 *cursor = (u8 *)HOST(state->cursor_1C);

    if ((flags & 1) != 0) {
        s32 value;

        cursor += 4;
        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        (*(FieldScriptState *)&field_script_state).selected_1574 = value;
        state->cursor_1C = GUEST(cursor);
    }

    if ((narrowed_flags & 8) != 0) {
        return 1;
    }
    return 0;
}

/* --- 0x8020527C: script command: move the camera back along its view over a frame count --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout
 * (field_script_runtime_init allocates 0x180 of them in 0x4E00 bytes), so its cursor at +0x1C is a
 * guest address (guest.h), as in script_command_parse's override; the decomp declares it u8 *,
 * an 8-byte field on the host. The block at +0x30 is a heap block, so the record
 * keeps its guest address.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it reads a distance (an expression) and a frame count (the
 * lbl_8034C1E0 sentinel float, meaning 0x7FFFFFFF, or an expression, script_eval_expression)
 * after the opcode word. A count of 0 or 1 returns 0 at once, leaving the cursor
 * where it was (as on the console). Otherwise it marks the camera active, keeps a
 * 0x44-byte heap-1 block at +0x30 (warning when the allocation fails) with the count,
 * the distance and the camera position at field_script_state+0x18FC, and steps the cursor
 * past the operands. On update (flag 2) it rotates the distance vector script_camera_pull_back_vector
 * by the camera angles (vector_rotate_by_angles) and moves the position back from its start by
 * that vector times frame/count; at the count it clears the active flag and returns
 * 0. On destruct (flag 8) it clears the flag. Otherwise it returns 1.
 */

s16 script_cmd_camera_pull_back(u32 flags, State *state)
{
    u16 masked_flags = flags;
    Interpolation *interpolation;

    if ((flags & 1) != 0) {
        u8 *cursor = (u8 *)HOST(state->cursor_1C) + 4;
        f32 scalar;
        s32 parsed_duration;
        u32 duration;

        scalar = script_eval_expression(&cursor);
        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            duration = 0x7FFFFFFF;
        } else {
            parsed_duration = ppc_fctiwz(script_eval_expression(&cursor));
            duration = parsed_duration;
        }

        if (duration == 0 || duration == 1) {
            return 0;
        }

        (*(FieldScriptState *)&field_script_state).active = 1;
        interpolation = arena_allocate_counted_list0(1, 0x44);
        if (interpolation == 0) {
            debug_print_compiled_out(script_cmd_camera_pull_back_message);
        }
        state->interpolation_30 = GUEST(interpolation);
        interpolation->field_00 = 0;
        interpolation->frame_20 = 0;
        interpolation->duration_18 = duration;
        interpolation->scalar_1C = scalar;
        interpolation->base_x_24 = (*(FieldScriptState *)&field_script_state).vector.x;
        interpolation->base_y_28 = (*(FieldScriptState *)&field_script_state).vector.y;
        interpolation->base_z_2C = (*(FieldScriptState *)&field_script_state).vector.z;
        state->cursor_1C = GUEST(cursor);
    }

    if ((masked_flags & 2) != 0) {
        Vec3f transformed;
        f32 progress;
        f32 duration;
        f32 ratio;

        state = (State *)HOST(state->interpolation_30);
        interpolation = (Interpolation *)state;
        script_camera_pull_back_vector.scalar_08 = interpolation->scalar_1C;
        vector_rotate_by_angles(&script_camera_pull_back_vector,
                    &transformed,
                    (*(FieldScriptState *)&field_script_state).angles[0],
                    (*(FieldScriptState *)&field_script_state).angles[1],
                    (*(FieldScriptState *)&field_script_state).angles[2]);
        progress = (f32)interpolation->frame_20;
        duration = (f32)interpolation->duration_18;
        ratio = progress / duration;
        (*(FieldScriptState *)&field_script_state).vector.x = interpolation->base_x_24 -
                                     transformed.x * ratio;
        (*(FieldScriptState *)&field_script_state).vector.y = interpolation->base_y_28 -
                                     transformed.y * ratio;
        (*(FieldScriptState *)&field_script_state).vector.z = interpolation->base_z_2C -
                                     transformed.z * ratio;
        if (interpolation->frame_20++ == interpolation->duration_18) {
            (*(FieldScriptState *)&field_script_state).active = 0;
            return 0;
        }
    }

    if ((masked_flags & 8) != 0) {
        (*(FieldScriptState *)&field_script_state).active = 0;
    }
    return 1;
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x8020549C: script command: turn the script camera to three angles --- */

/*
 * script_cmd_camera_angles_eased: script command: turn the script camera to three angles.
 *
 * Game: reads three angles (scaled by lbl_8034C1F0) and a frame count, and sets the script
 *   camera's angles at once or steps them there over the count.
 * In: flags (the message: 1 parse, 2 tick, 8 end), state (the script task record; its cursor at
 *   +0x1C).
 * Out: the handler's answer to the message (field_script_runtime_tick reads it: 0 lets the script
 *   go on).
 * Side effects: frees the camera path; allocates a 0x1C-byte block for the steps; sets and clears
 *   the camera's active flag. Steps the cursor past the command.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s16 script_cmd_camera_angles_eased(u32 flags, ScriptCmdCameraFacePointState *state)
{
    s32 value;
    u16 masked_flags;
    s32 first;
    s32 second;
    s32 third;
    u8 *cursor;

    masked_flags = flags;

    if ((flags & 1) != 0) {
        ScriptCmdCameraFacePointObject *object;

        cursor = ((u8 *)skies_host_address(state->cursor));
        script_camera_path_free();
        cursor += 4;
        first = (s32)(script_eval_expression(&cursor) * 182.04445f);
        second = (s32)(script_eval_expression(&cursor) * 182.04445f);
        third = (s32)(script_eval_expression(&cursor) * 182.04445f);
        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        state->cursor = skies_guest_address(cursor);
        if (value <= 0 || value == 1) {
            (*(FieldScriptState *)&field_script_state).angles[0] = first;
            (*(FieldScriptState *)&field_script_state).angles[1] = second;
            (*(FieldScriptState *)&field_script_state).angles[2] = third;
            return 0;
        }

        (*(FieldScriptState *)&field_script_state).active = 1;
        object = arena_allocate_counted_list0(1, 0x1C);
        object->count = value;
        object->delta_x = (s16)(first - (*(FieldScriptState *)&field_script_state).angles[0]) / value;
        object->delta_y = (s16)(second - (*(FieldScriptState *)&field_script_state).angles[1]) / value;
        object->delta_z = (s16)(third - (*(FieldScriptState *)&field_script_state).angles[2]) / value;
        object->target_x = first;
        object->target_y = second;
        object->target_z = third;
        state->object = skies_guest_address(object);
    }

    if ((masked_flags & 2) != 0) {
        ScriptCmdCameraFacePointObject *object = ((ScriptCmdCameraFacePointObject *)skies_host_address(state->object));
        s16 frame;

        (*(FieldScriptState *)&field_script_state).angles[0] += object->delta_x;
        (*(FieldScriptState *)&field_script_state).angles[1] += object->delta_y;
        (*(FieldScriptState *)&field_script_state).angles[2] += object->delta_z;
        frame = state->frame;
        state->frame = frame + 1;
        if (frame == object->count) {
            (*(FieldScriptState *)&field_script_state).active = 0;
            return 0;
        }
    }

    if ((masked_flags & 8) != 0) {
        (*(FieldScriptState *)&field_script_state).active = 0;
    }
    return 1;
}

/* --- 0x802056A8: script command: end the fn_80097xxx camera effect --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout (field_script_runtime_init allocates
 * 0x180 of them in 0x4E00 bytes), so its cursor at +0x1C is a guest address
 * (guest.h), as in script_command_parse's override; the decomp declares it u8 *, an 8-byte
 * field on the host.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it frees the global path (script_camera_path_free), reads an enable word (the
 * lbl_8034C1E0 sentinel float, meaning 0x7FFFFFFF, or an expression, script_eval_expression)
 * after the opcode word and steps the cursor past it. It reads the effect mode
 * (camera_kind_current), stops the effect (camera_request_set_kind15) and calls camera_request_set_flag0(1) when the
 * word is 0, else camera_request_set_flag0(0). In mode 2 it sets a two-frame countdown at +0x20,
 * clears +0x04 and returns 1; on update (flag 2) the countdown clears bit 1 of
 * event_flag_bits+0x88 and returns 0 when it runs out, else returns 1. It returns 1 on
 * destruct (flag 8), else 0.
 */

s16 script_cmd_camera_effect_end(u32 flags, ScriptCmdCameraEffectEndParserState *state)
{
    s32 value;
    u16 masked_flags = flags;
    s8 mode;
    u8 *cursor;

    if ((flags & 1) != 0) {
        cursor = (u8 *)HOST(state->cursor_1C);

        script_camera_path_free();
        cursor += 4;
        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        state->cursor_1C = GUEST(cursor);

        mode = camera_kind_current();
        camera_request_set_kind15();
        if (value == 0) {
            camera_request_set_flag0(1);
        } else {
            camera_request_set_flag0(0);
        }

        if (mode == 2) {
            state->field_20 = 2;
            state->field_04 = 0;
            return 1;
        }
    }

    if ((masked_flags & 2) != 0) {
        if (--state->field_20 == 0) {
            (*(RouteRuntime *)&event_flag_bits).flags_88 &= 0xFFFFFFFD;
            state->field_20 = 0;
            return 0;
        }
        return 1;
    }

    if ((masked_flags & 8) != 0) {
        return 1;
    }
    return 0;
}

/* --- 0x802057E0: script command: start camera effect 13 --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout (field_script_runtime_init allocates 0x180 of
 * them in 0x4E00 bytes), so its cursor at +0x1C is a guest address (guest.h), as in
 * script_command_parse's override; the decomp declares it u8 *, an 8-byte field on the host.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it frees the global path (script_camera_path_free), reads a value and an
 * enable word (each (the lbl_8034C1E0 sentinel float, meaning 0x7FFFFFFF, or an
 * expression, script_eval_expression)) after the opcode word and steps the cursor past them. It
 * selects effect 13 (camera_view_request_start), passes the value as a byte to camera_request_set_opt1000_byte, and
 * calls camera_request_set_flag0(1) when the enable word is 0, else camera_request_set_flag0(0). It returns 1
 * on destruct (flag 8), else 0.
 */

s16 script_cmd_camera_effect13(u32 flags, ParserState *state)
{
    s32 value;
    s32 second;
    u16 masked_flags = flags;
    s8 first;
    u8 *cursor;

    if ((flags & 1) != 0) {
        cursor = (u8 *)HOST(state->cursor_1C);

        script_camera_path_free();
        cursor += 4;
        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        first = (s8)value;

        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            second = 0x7FFFFFFF;
        } else {
            second = ppc_fctiwz(script_eval_expression(&cursor));
        }

        state->cursor_1C = GUEST(cursor);
        camera_view_request_start(13);
        camera_request_set_opt1000_byte(first);
        if (second == 0) {
            camera_request_set_flag0(1);
        } else {
            camera_request_set_flag0(0);
        }
    }

    if ((masked_flags & 8) != 0) {
        return 1;
    }
    return 0;
}

/* --- 0x802058F8: script command: start camera effect 1 --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout (field_script_runtime_init allocates 0x180 of
 * them in 0x4E00 bytes), so its cursor at +0x1C is a guest address (guest.h), as in
 * script_command_parse's override; the decomp declares it u8 *, an 8-byte field on the host.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it frees the global path (script_camera_path_free), reads three floats
 * (expressions) and an enable word (the lbl_8034C1E0 sentinel float, meaning
 * 0x7FFFFFFF, or an expression, script_eval_expression) after the opcode word and steps the
 * cursor past them. It selects effect 1 (camera_view_request_start), passes the floats to
 * camera_request_set_vector28 unless the first is the sentinel, calls camera_request_flag2_set(0), and calls
 * camera_request_set_flag0(1) when the enable word is 0, else camera_request_set_flag0(0). It returns 1 on
 * destruct (flag 8), else 0.
 */

s16 script_cmd_camera_effect1(u32 flags, ParserState *state)
{
    s32 value;
    f32 first;
    f32 second;
    f32 third;
    u16 masked_flags = flags;
    u8 *cursor;

    if ((flags & 1) != 0) {
        cursor = (u8 *)HOST(state->cursor_1C);

        script_camera_path_free();
        cursor += 4;
        first = script_eval_expression(&cursor);
        second = script_eval_expression(&cursor);
        third = script_eval_expression(&cursor);
        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        state->cursor_1C = GUEST(cursor);
        camera_view_request_start(1);
        if (3.4028235e38f != first) {
            camera_request_set_vector28(first, second, third);
        }
        camera_request_flag2_set(0);
        if (value == 0) {
            camera_request_set_flag0(1);
        } else {
            camera_request_set_flag0(0);
        }
    }

    if ((masked_flags & 8) != 0) {
        return 1;
    }
    return 0;
}

/* --- 0x80205A3C: script command: start camera effect 11 --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout (field_script_runtime_init allocates 0x180 of
 * them in 0x4E00 bytes), so its cursor at +0x1C is a guest address (guest.h), as in
 * script_command_parse's override; the decomp declares it u8 *, an 8-byte field on the host.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it frees the global path (script_camera_path_free), reads six floats
 * (expressions) and an enable word (the lbl_8034C1E0 sentinel float, meaning
 * 0x7FFFFFFF, or an expression, script_eval_expression) after the opcode word and steps the
 * cursor past them. It selects effect 11 (camera_view_request_start), passes the first three floats
 * to camera_request_set_vector28 unless the first is the sentinel, and the others (sentinels replaced
 * by lbl_8034C234, lbl_8034C23C and lbl_8034C240) to camera_request_set_vector10, camera_request_set_limit and
 * camera_request_set_angle; then it calls camera_request_set_flag0(1) when the enable word is 0, else
 * camera_request_set_flag0(0). It returns 1 on destruct (flag 8), else 0.
 */

s16 script_cmd_camera_effect11(u32 flags, ParserState *state)
{
    s32 value;
    f32 first;
    f32 second;
    f32 third;
    f32 fourth;
    f32 fifth;
    f32 sixth;
    u16 masked_flags = flags;
    u8 *cursor;

    if ((flags & 1) != 0) {
        cursor = (u8 *)HOST(state->cursor_1C);

        script_camera_path_free();
        cursor += 4;
        first = script_eval_expression(&cursor);
        second = script_eval_expression(&cursor);
        third = script_eval_expression(&cursor);
        fourth = script_eval_expression(&cursor);
        fifth = script_eval_expression(&cursor);
        sixth = script_eval_expression(&cursor);
        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        state->cursor_1C = GUEST(cursor);
        camera_view_request_start(11);
        if (3.4028235e38f != first) {
            camera_request_set_vector28(first, second, third);
        }
        if (3.4028235e38f == fourth) {
            fourth = 14.0f;
        }
        camera_request_set_vector10(0.0f, fourth, 0.0f);
        if (3.4028235e38f == fifth) {
            fifth = 40.0f;
        }
        camera_request_set_limit(fifth);
        if (3.4028235e38f == sixth) {
            sixth = 348.0f;
        }
        camera_request_set_angle((s16)sixth);
        if (value == 0) {
            ((void (*)(s16))camera_request_set_flag0)(1);
        } else {
            ((void (*)(s16))camera_request_set_flag0)(0);
        }
    }

    if ((masked_flags & 8) != 0) {
        return 1;
    }
    return 0;
}

/* --- 0x80205C24: script command: start camera effect 10 --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout (field_script_runtime_init allocates 0x180 of
 * them in 0x4E00 bytes), so its cursor at +0x1C is a guest address (guest.h), as in
 * script_command_parse's override; the decomp declares it u8 *, an 8-byte field on the host.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it frees the global path (script_camera_path_free) and reads a value (the
 * lbl_8034C1E0 sentinel float, meaning 0x7FFFFFFF, or an expression, script_eval_expression),
 * seven floats (expressions) and an enable word (likewise). It does not step over the
 * opcode word first: the decode starts at the opcode word itself, as on the console.
 * It selects effect 10 (camera_view_request_start) and calls camera_request_set_opt1000_value_scalars, camera_request_set_vector10 and
 * camera_request_set_words34 (the last two floats scaled to angle units by lbl_8034C1F0), then
 * camera_request_set_flag0(1) when the enable word is 0, else camera_request_set_flag0(0), and steps the cursor
 * past the operands. It returns 1 on destruct (flag 8), else 0.
 */

s32 script_cmd_camera_effect10(u32 flags, ParserState *state)
{
    u16 masked_flags = flags;
    s32 value;
    f32 first;
    f32 second;
    f32 third;
    f32 fourth;
    f32 fifth;
    f32 sixth;
    f32 seventh;
    u16 first_value;
    u8 *cursor;

    if ((flags & 1) != 0) {
        cursor = (u8 *)HOST(state->cursor_1C);

        script_camera_path_free();
        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        first_value = value;
        first = script_eval_expression(&cursor);
        second = script_eval_expression(&cursor);
        third = script_eval_expression(&cursor);
        fourth = script_eval_expression(&cursor);
        fifth = script_eval_expression(&cursor);
        sixth = script_eval_expression(&cursor);
        seventh = script_eval_expression(&cursor);
        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        camera_view_request_start(10);
        camera_request_set_opt1000_value_scalars(first_value, first, second);
        camera_request_set_vector10(third, fourth, fifth);
        camera_request_set_words34((s32)(182.04445f * sixth),
                    (s32)(182.04445f * seventh), 0);
        if ((u16)value == 0) {
            ((void (*)(s16))camera_request_set_flag0)(1);
        } else {
            ((void (*)(s16))camera_request_set_flag0)(0);
        }
        state->cursor_1C = GUEST(cursor);
    }

    if ((masked_flags & 8) != 0) {
        return 1;
    }
    return 0;
}

/* --- 0x80205E48: script command: start camera effect 9 --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout (field_script_runtime_init allocates 0x180 of
 * them in 0x4E00 bytes), so its cursor at +0x1C is a guest address (guest.h), as in
 * script_command_parse's override; the decomp declares it u8 *, an 8-byte field on the host.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it frees the global path (script_camera_path_free) and reads an enable word
 * (the lbl_8034C1E0 sentinel float, meaning 0x7FFFFFFF, or an expression,
 * script_eval_expression). It does not step over the opcode word first: the decode starts at the
 * opcode word itself, as on the console. It selects effect 9 (camera_view_request_start) and calls
 * camera_request_set_flag0(1) when the word is 0, else camera_request_set_flag0(0), and steps the cursor past
 * the operand. It returns 1 on destruct (flag 8), else 0.
 */

s32 script_cmd_camera_effect9(u32 flags, ParserState *state)
{
    s32 value;
    u8 *cursor;
    u16 masked_flags = flags;

    if ((flags & 1) != 0) {
        cursor = (u8 *)HOST(state->cursor_1C);

        script_camera_path_free();
        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        camera_view_request_start(9);
        if ((u16)value == 0) {
            camera_request_set_flag0(1);
        } else {
            camera_request_set_flag0(0);
        }
        state->cursor_1C = GUEST(cursor);
    }

    if ((masked_flags & 8) != 0) {
        return 1;
    }
    return 0;
}

/* --- 0x80205F14: script command: start camera effect 8 --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout (field_script_runtime_init allocates 0x180 of
 * them in 0x4E00 bytes), so its cursor at +0x1C is a guest address (guest.h), as in
 * script_command_parse's override; the decomp declares it u8 *, an 8-byte field on the host.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it frees the global path (script_camera_path_free) and reads four floats
 * (expressions; sentinels take lbl_8034C234, lbl_8034C210, lbl_8034C244 and
 * lbl_8034C244) and an enable word (the lbl_8034C1E0 sentinel float, meaning
 * 0x7FFFFFFF, or an expression, script_eval_expression). It does not step over the opcode word
 * first: the decode starts at the opcode word itself, as on the console. It selects
 * effect 8 (camera_view_request_start) and calls camera_request_set_scalar54, camera_request_set_vector10 and camera_request_set_words34 (the last
 * two floats scaled to angle units by lbl_8034C1F0), then camera_request_set_flag0(1) when the
 * enable word is 0, else camera_request_set_flag0(0), and steps the cursor past the operands. It
 * returns 1 on destruct (flag 8), else 0.
 */

s16 script_cmd_camera_effect8(u32 flags, ParserState *state)
{
    s32 value;
    f32 first;
    f32 second;
    f32 third;
    f32 fourth;
    f32 sentinel;

    u16 masked_flags = flags;
    u8 *cursor;

    if ((flags & 1) != 0) {
        cursor = (u8 *)HOST(state->cursor_1C);

        script_camera_path_free();
        first = script_eval_expression(&cursor);
        if (3.4028235e38f == first) {
            first = 14.0f;
        }
        second = script_eval_expression(&cursor);
        if (3.4028235e38f == second) {
            second = 200.0f;
        }
        third = script_eval_expression(&cursor);
        if (3.4028235e38f == third) {
            third = 337.5f;
        }
        fourth = script_eval_expression(&cursor);
        sentinel = 3.4028235e38f;
        if (sentinel == fourth) {
            fourth = 337.5f;
        }
        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        camera_view_request_start(8);
        camera_request_set_scalar54(second);
        camera_request_set_vector10(0.0f, first, 0.0f);
        camera_request_set_words34((s32)(182.04445f * third),
                    (s32)(182.04445f * fourth), 0);
        if ((u32)value == 0) {
            camera_request_set_flag0(1);
        } else {
            camera_request_set_flag0(0);
        }
        state->cursor_1C = GUEST(cursor);
    }

    if ((masked_flags & 8) == 0) {
        goto return_zero;
    }
    return 1;

return_zero:
    return 0;
}

/* --- 0x802060D4: script command: start camera effect 7 --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout (field_script_runtime_init allocates 0x180 of
 * them in 0x4E00 bytes), so its cursor at +0x1C is a guest address (guest.h), as in
 * script_command_parse's override; the decomp declares it u8 *, an 8-byte field on the host.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it frees the global path (script_camera_path_free), reads an identifier and a
 * rate in percent (each (the lbl_8034C1E0 sentinel float, meaning 0x7FFFFFFF, or an
 * expression, script_eval_expression); 0x7FFFFFFF means 100) after the opcode word and steps the
 * cursor past them. It selects effect 7 (camera_view_request_start) and calls camera_request_set_opt1000_values_scalar and
 * camera_request_set_opt2000_values_scalar with the identifier and the rate / 100. It returns 1 on destruct (flag
 * 8), else 0.
 */

s16 script_cmd_camera_effect7(u32 flags, ParserState *state)
{
    u16 masked_flags = flags;
    s32 value;
    s32 rate_value;
    f32 rate;
    s32 identifier;
    u8 *cursor;

    if ((flags & 1) != 0) {
        cursor = (u8 *)HOST(state->cursor_1C);

        script_camera_path_free();
        cursor += 4;
        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        identifier = (u16)value;

        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        rate_value = value;
        if (value == 0x7FFFFFFF) {
            rate_value = 100;
        }
        state->cursor_1C = GUEST(cursor);

        camera_view_request_start(7);
        rate = (f32)rate_value / 100.0f;
        camera_request_set_opt1000_values_scalar(identifier, 0, rate);
        camera_request_set_opt2000_values_scalar(identifier, 1, rate);
    }

    if ((masked_flags & 8) != 0) {
        return 1;
    }
    return 0;
}

/* --- 0x8020623C: script command: camera effect 1 with six values, vector at +0x28 --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout (field_script_runtime_init
 * allocates 0x180 of them in 0x4E00 bytes), so its cursor at +0x1C is a guest address
 * (guest.h), as in script_command_parse's override; the decomp declares it u8 *, an 8-byte
 * field on the host.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it frees the global path (script_camera_path_free), reads six floats
 * (expressions) and an enable word (the lbl_8034C1E0 sentinel float, meaning
 * 0x7FFFFFFF, or an expression, script_eval_expression) after the opcode word and steps the
 * cursor past them. It selects effect 1 (camera_view_request_start), passes the first three floats
 * to camera_request_set_vector28 unless the first is the sentinel, and the others (sentinels replaced
 * by lbl_8034C234, lbl_8034C23C and lbl_8034C240) to camera_request_set_vector10, camera_request_set_limit and
 * camera_request_set_angle; then it calls camera_request_set_flag0(1) when the enable word is 0, else
 * camera_request_set_flag0(0). It returns 1 on destruct (flag 8), else 0.
 */

/*
 * script_cmd_camera_effect1_full_vector28: script command: camera effect 1 with six values, vector at +0x28.
 *
 * Game: starts camera view request 1 with a vector for the request's +0x28 (unless the sentinel),
 *   a height for the vector at +0x10, a limit and an angle, defaults for the sentinels, and the
 *   request flag from the last operand.
 * In: flags (the message: 1 parse, 2 tick, 8 end), state (the script task record; its cursor at
 *   +0x1C).
 * Out: the handler's answer to the message (field_script_runtime_tick reads it: 0 lets the script
 *   go on).
 * Side effects: frees the camera path and fills the camera request record camera_request. Steps the
 *   cursor past the command.
 * Confirmed: read from the code and the decompiled source; not traced in a run; what
 *   each request field does to the camera is not worked out
 */
s16 script_cmd_camera_effect1_full_vector28(u32 flags, ParserState *state)
{
    s32 value;
    f32 first;
    f32 second;
    f32 third;
    f32 fourth;
    f32 fifth;
    f32 sixth;
    u16 masked_flags = flags;
    u8 *cursor;

    if ((flags & 1) != 0) {
        cursor = (u8 *)HOST(state->cursor_1C);

        script_camera_path_free();
        cursor += 4;
        first = script_eval_expression(&cursor);
        second = script_eval_expression(&cursor);
        third = script_eval_expression(&cursor);
        fourth = script_eval_expression(&cursor);
        fifth = script_eval_expression(&cursor);
        sixth = script_eval_expression(&cursor);
        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        state->cursor_1C = GUEST(cursor);
        camera_view_request_start(1);
        if (3.4028235e38f != first) {
            camera_request_set_vector28(first, second, third);
        }
        if (3.4028235e38f == fourth) {
            fourth = 14.0f;
        }
        camera_request_set_vector10(0.0f, fourth, 0.0f);
        if (3.4028235e38f == fifth) {
            fifth = 40.0f;
        }
        camera_request_set_limit(fifth);
        if (3.4028235e38f == sixth) {
            sixth = 348.0f;
        }
        camera_request_set_angle((s16)sixth);
        if (value == 0) {
            ((void (*)(s16))camera_request_set_flag0)(1);
        } else {
            ((void (*)(s16))camera_request_set_flag0)(0);
        }
    }

    if ((masked_flags & 8) != 0) {
        return 1;
    }
    return 0;
}

/* --- 0x80206424: script command: camera effect 1 with six values, vector at +0x1C --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout (field_script_runtime_init
 * allocates 0x180 of them in 0x4E00 bytes), so its cursor at +0x1C is a guest address
 * (guest.h), as in script_command_parse's override; the decomp declares it u8 *, an 8-byte
 * field on the host.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it frees the global path (script_camera_path_free), reads six floats
 * (expressions) and an enable word (the lbl_8034C1E0 sentinel float, meaning
 * 0x7FFFFFFF, or an expression, script_eval_expression) after the opcode word and steps the
 * cursor past them. It selects effect 1 (camera_view_request_start), passes the first three floats
 * to camera_request_set_vector1c unless the first is the sentinel, and the others (sentinels replaced
 * by lbl_8034C234, lbl_8034C23C and lbl_8034C240) to camera_request_set_vector10, camera_request_set_limit and
 * camera_request_set_angle; then it calls camera_request_set_flag0(1) when the enable word is 0, else
 * camera_request_set_flag0(0). It returns 1 on destruct (flag 8), else 0.
 */

/*
 * script_cmd_camera_effect1_full_vector1c: script command: camera effect 1 with six values, vector at +0x1C.
 *
 * Game: as script_cmd_camera_effect1_full_vector28, with the vector going to the request's +0x1C.
 * In: flags (the message: 1 parse, 2 tick, 8 end), state (the script task record; its cursor at
 *   +0x1C).
 * Out: the handler's answer to the message (field_script_runtime_tick reads it: 0 lets the script
 *   go on).
 * Side effects: frees the camera path and fills the camera request record camera_request. Steps the
 *   cursor past the command.
 * Confirmed: read from the code and the decompiled source; not traced in a run; what
 *   each request field does to the camera is not worked out
 */
s16 script_cmd_camera_effect1_full_vector1c(u32 flags, ParserState *state)
{
    s32 value;
    f32 first;
    f32 second;
    f32 third;
    f32 fourth;
    f32 fifth;
    f32 sixth;
    u16 masked_flags = flags;
    u8 *cursor;

    if ((flags & 1) != 0) {
        cursor = (u8 *)HOST(state->cursor_1C);

        script_camera_path_free();
        cursor += 4;
        first = script_eval_expression(&cursor);
        second = script_eval_expression(&cursor);
        third = script_eval_expression(&cursor);
        fourth = script_eval_expression(&cursor);
        fifth = script_eval_expression(&cursor);
        sixth = script_eval_expression(&cursor);
        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        state->cursor_1C = GUEST(cursor);
        camera_view_request_start(1);
        if (3.4028235e38f != first) {
            camera_request_set_vector1c(first, second, third);
        }
        if (3.4028235e38f == fourth) {
            fourth = 14.0f;
        }
        camera_request_set_vector10(0.0f, fourth, 0.0f);
        if (3.4028235e38f == fifth) {
            fifth = 40.0f;
        }
        camera_request_set_limit(fifth);
        if (3.4028235e38f == sixth) {
            sixth = 348.0f;
        }
        ((void (*)(s32))camera_request_set_angle)((s32)sixth);
        if (value == 0) {
            camera_request_set_flag0(1);
        } else {
            camera_request_set_flag0(0);
        }
    }

    if ((masked_flags & 8) != 0) {
        return 1;
    }
    return 0;
}

/* --- 0x8020660C: script command: start camera effect 6 --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout (field_script_runtime_init allocates 0x180 of
 * them in 0x4E00 bytes), so its cursor at +0x1C is a guest address (guest.h), as in
 * script_command_parse's override; the decomp declares it u8 *, an 8-byte field on the host.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it frees the global path (script_camera_path_free), reads eight floats, a
 * value (the lbl_8034C1E0 sentinel float, meaning 0x7FFFFFFF, or an expression,
 * script_eval_expression), two floats and an enable word (likewise) after the opcode word and
 * steps the cursor past them. It selects effect 6 (camera_view_request_start) and passes the floats
 * on (camera_request_set_eye and camera_request_set_vector10 unless their first is the sentinel, camera_request_set_scalar54,
 * camera_request_set_words34, camera_request_set_scalar4c and camera_request_set_scalar50 unless sentinel), with camera_request_set_value58(0) or
 * (0x8000) when the value equals lbl_8034C204 or lbl_8034C20C; then it calls
 * camera_request_set_flag0(1) when the enable word is 0, else camera_request_set_flag0(0). It returns 1 on
 * destruct (flag 8), else 0.
 */

s16 script_cmd_camera_effect6(u32 flags, ParserState *state)
{
    s32 first_value;
    s32 second_value;
    f32 first;
    f32 second;
    f32 third;
    f32 fourth;
    f32 fifth;
    f32 sixth;
    f32 seventh;
    f32 eighth;
    f32 first_value_scalar;
    f32 ninth;
    f32 tenth;
    u16 masked_flags = flags;
    u8 *cursor;

    if ((flags & 1) != 0) {
        cursor = (u8 *)HOST(state->cursor_1C);

        script_camera_path_free();
        cursor += 4;
        first = script_eval_expression(&cursor);
        second = script_eval_expression(&cursor);
        third = script_eval_expression(&cursor);
        fourth = script_eval_expression(&cursor);
        fifth = script_eval_expression(&cursor);
        sixth = script_eval_expression(&cursor);
        seventh = script_eval_expression(&cursor);
        eighth = script_eval_expression(&cursor);
        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            first_value = 0x7FFFFFFF;
        } else {
            first_value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        first_value_scalar = (f32)first_value;
        ninth = script_eval_expression(&cursor);
        tenth = script_eval_expression(&cursor);
        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            second_value = 0x7FFFFFFF;
        } else {
            second_value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        state->cursor_1C = GUEST(cursor);
        camera_view_request_start(6);
        if (3.4028235e38f != first) {
            camera_request_set_eye(first, second, third);
        }
        if (3.4028235e38f != fourth) {
            camera_request_set_vector10(fourth, fifth, sixth);
        }
        camera_request_set_scalar54(seventh);
        camera_request_set_words34((s32)eighth, 0, 0);
        if (0.0f == first_value_scalar) {
            camera_request_set_value58(0);
        }
        if (1.0f == first_value_scalar) {
            camera_request_set_value58(0x8000);
        }
        if (3.4028235e38f != ninth) {
            camera_request_set_scalar4c(ninth);
        }
        if (3.4028235e38f != tenth) {
            camera_request_set_scalar50(tenth);
        }
        if (second_value == 0) {
            camera_request_set_flag0(1);
        } else {
            camera_request_set_flag0(0);
        }
    }

    if ((masked_flags & 8) != 0) {
        return 1;
    }
    return 0;
}

/* --- 0x80206904: script command: start camera effect 5 --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout (field_script_runtime_init allocates 0x180 of
 * them in 0x4E00 bytes), so its cursor at +0x1C is a guest address (guest.h), as in
 * script_command_parse's override; the decomp declares it u8 *, an 8-byte field on the host.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it frees the global path (script_camera_path_free), reads six floats
 * (expressions) and an enable word (the lbl_8034C1E0 sentinel float, meaning
 * 0x7FFFFFFF, or an expression, script_eval_expression) after the opcode word and steps the
 * cursor past them. It selects effect 5 (camera_view_request_start) and passes the floats in threes
 * to camera_request_set_vector1c and camera_request_set_vector10, each unless its first is the sentinel; then it
 * calls camera_request_set_flag0(1) when the enable word is 0, else camera_request_set_flag0(0). It returns 1
 * on destruct (flag 8), else 0.
 */

s16 script_cmd_camera_effect5(u32 flags, ParserState *state)
{
    s32 value;
    f32 first;
    f32 second;
    f32 third;
    f32 fourth;
    f32 fifth;
    f32 sixth;
    u16 masked_flags = flags;
    u8 *cursor;

    if ((flags & 1) != 0) {
        cursor = (u8 *)HOST(state->cursor_1C);

        script_camera_path_free();
        cursor += 4;
        first = script_eval_expression(&cursor);
        second = script_eval_expression(&cursor);
        third = script_eval_expression(&cursor);
        fourth = script_eval_expression(&cursor);
        fifth = script_eval_expression(&cursor);
        sixth = script_eval_expression(&cursor);
        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        state->cursor_1C = GUEST(cursor);
        camera_view_request_start(5);
        if (3.4028235e38f != first) {
            camera_request_set_vector1c(first, second, third);
        }
        if (3.4028235e38f != fourth) {
            camera_request_set_vector10(fourth, fifth, sixth);
        }
        if (value == 0) {
            camera_request_set_flag0(1);
        } else {
            camera_request_set_flag0(0);
        }
    }

    if ((masked_flags & 8) != 0) {
        return 1;
    }
    return 0;
}

/* --- 0x80206AB0: script command: start camera effect 4 --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout (field_script_runtime_init allocates 0x180 of
 * them in 0x4E00 bytes), so its cursor at +0x1C is a guest address (guest.h), as in
 * script_command_parse's override; the decomp declares it u8 *, an 8-byte field on the host.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it frees the global path (script_camera_path_free), selects effect 4
 * (camera_view_request_start) and reads, after the opcode word, eight floats (expressions) passed
 * on as it goes to camera_request_set_vector28, camera_request_set_vector10 and camera_request_set_scalars54_5c, then an enable word and
 * a value (each (the lbl_8034C1E0 sentinel float, meaning 0x7FFFFFFF, or an
 * expression, script_eval_expression)); the value goes to camera_request_set_value62. It steps the cursor past
 * the operands, passes the first three floats to camera_request_set_vector28 again unless the first
 * is the sentinel, and calls camera_request_set_flag0(1) when the enable word is 0, else
 * camera_request_set_flag0(0). It returns 1 on destruct (flag 8), else 0.
 */

s16 script_cmd_camera_effect4(u32 flags, ParserState *state)
{
    f32 fourth;
    f32 fifth;
    f32 sixth;
    f32 first;
    f32 second;
    f32 third;
    f32 pair0;
    f32 pair1;
    s32 first_value;
    s32 second_value;
    u16 masked_flags = flags;
    u8 *cursor;

    if ((flags & 1) != 0) {
        cursor = (u8 *)HOST(state->cursor_1C);

        script_camera_path_free();
        camera_view_request_start(4);
        cursor += 4;
        first = script_eval_expression(&cursor);
        second = script_eval_expression(&cursor);
        third = script_eval_expression(&cursor);
        camera_request_set_vector28(first, second, third);
        fourth = script_eval_expression(&cursor);
        fifth = script_eval_expression(&cursor);
        sixth = script_eval_expression(&cursor);
        camera_request_set_vector10(fourth, fifth, sixth);
        pair0 = script_eval_expression(&cursor);
        pair1 = script_eval_expression(&cursor);
        camera_request_set_scalars54_5c(pair0, pair1);
        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            first_value = 0x7FFFFFFF;
        } else {
            first_value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            second_value = 0x7FFFFFFF;
        } else {
            second_value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        camera_request_set_value62((s16)second_value);
        state->cursor_1C = GUEST(cursor);
        if (3.4028235e38f != first) {
            camera_request_set_vector28(first, second, third);
        }
        if (first_value == 0) {
            camera_request_set_flag0(1);
        } else {
            camera_request_set_flag0(0);
        }
    }

    return (masked_flags & 8) != 0;
}

/* --- 0x80206CBC: script command: camera effect 3, applied two ticks later --- */

/*
 * script_cmd_camera_effect3_delayed: script command: camera effect 3, applied two ticks later.
 *
 * Game: reads eight values and a flag into a 0x24-byte block, and on the second tick after starts
 *   camera view request 3 with them: the vectors at +0x28 and +0x10 and the scalars at +0x4C and
 *   +0x50, each unless it is the sentinel.
 * In: flags (the message: 1 parse, 2 tick, 8 end), state (the script task record; its cursor at
 *   +0x1C).
 * Out: the handler's answer to the message (field_script_runtime_tick reads it: 0 lets the script
 *   go on).
 * Side effects: frees the camera path and fills the camera request record camera_request. Steps the
 *   cursor past the command.
 * Confirmed: read from the code and the decompiled source; not traced in a run; what
 *   each request field does to the camera is not worked out
 */
s16 script_cmd_camera_effect3_delayed(u32 flags, ScriptCmdCameraEffect3DelayedParserState *state)
{
    ScriptCmdCameraEffect3DelayedCommandObject *object;
    s32 value;
    u16 masked_flags = flags;
    u8 *cursor;

    if ((flags & 1) != 0) {
        cursor = ((u8 *)skies_host_address(state->cursor_1C));

        script_camera_path_free();
        cursor += 4;
        object = arena_allocate_counted_list0(1, sizeof(ScriptCmdCameraEffect3DelayedCommandObject));
        object->first = script_eval_expression(&cursor);
        object->second = script_eval_expression(&cursor);
        object->third = script_eval_expression(&cursor);
        object->fourth = script_eval_expression(&cursor);
        object->fifth = script_eval_expression(&cursor);
        object->sixth = script_eval_expression(&cursor);
        object->seventh = script_eval_expression(&cursor);
        object->eighth = script_eval_expression(&cursor);
        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        object->value = value;
        state->object_30 = skies_guest_address(object);
        state->cursor_1C = skies_guest_address(cursor);
        state->counter_20 = 2;
        state->field_04 = 0;
        return 1;
    }

    if ((masked_flags & 2) != 0) {
        if (--state->counter_20 == 0) {
            object = ((ScriptCmdCameraEffect3DelayedCommandObject *)skies_host_address(state->object_30));
            state->counter_20 = 0;
            ((void (*)(int))camera_view_request_start)(3);
            if (3.4028235e38f != object->first) {
                camera_request_set_vector28(object->first, object->second, object->third);
            }
            if (3.4028235e38f != object->fourth) {
                camera_request_set_vector10(object->fourth, object->fifth, object->sixth);
            }
            if (3.4028235e38f != object->seventh) {
                camera_request_set_scalar4c(object->seventh);
            }
            if (3.4028235e38f != object->eighth) {
                camera_request_set_scalar50(object->eighth);
            }
            if (object->value == 0) {
                ((void (*)(int))camera_request_set_flag0)(1);
            } else {
                ((void (*)(int))camera_request_set_flag0)(0);
            }
            return 0;
        }
        return 1;
    }

    if ((masked_flags & 8) != 0) {
        return 1;
    }
    return 0;
}

/* --- 0x80206EA8: script command: start camera effect 2 --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout (field_script_runtime_init allocates 0x180 of
 * them in 0x4E00 bytes), so its cursor at +0x1C is a guest address (guest.h), as in
 * script_command_parse's override; the decomp declares it u8 *, an 8-byte field on the host.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it frees the global path (script_camera_path_free), sets bit 1 of
 * event_flag_bits+0x88, reads an identifier (the lbl_8034C1E0 sentinel float, meaning
 * 0x7FFFFFFF, or an expression, script_eval_expression), a float (an expression) and an enable
 * word (likewise) after the opcode word and steps the cursor past them. It selects
 * effect 2 (camera_view_request_start), calls camera_request_set_opt1000_value_scalar with the identifier and the float, and
 * camera_request_set_flag0(1) when the enable word is 0, else camera_request_set_flag0(0). It returns 1 on
 * destruct (flag 8), else 0.
 */

s16 script_cmd_camera_effect2(u32 flags, ParserState *state)
{
    s32 value;
    s32 second;
    f32 scalar;
    u16 identifier;
    u16 masked_flags = flags;
    u8 *cursor;

    if ((flags & 1) != 0) {
        cursor = (u8 *)HOST(state->cursor_1C);

        script_camera_path_free();
        (*(RouteRuntime *)&event_flag_bits).flags_88 |= 2;
        cursor += 4;
        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        identifier = (u16)value;
        scalar = script_eval_expression(&cursor);
        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            second = 0x7FFFFFFF;
        } else {
            second = ppc_fctiwz(script_eval_expression(&cursor));
        }
        state->cursor_1C = GUEST(cursor);
        camera_view_request_start(2);
        camera_request_set_opt1000_value_scalar(identifier, scalar);
        if ((u16)second == 0) {
            camera_request_set_flag0(1);
        } else {
            camera_request_set_flag0(0);
        }
    }

    if ((masked_flags & 8) != 0) {
        return 1;
    }
    return 0;
}

/* --- 0x80206FF4: script command: camera effect 1 with a vector at +0x28 --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout
 * (field_script_runtime_init allocates 0x180 of them in 0x4E00 bytes), so its cursor at +0x1C is a
 * guest address (guest.h), as in script_command_parse's override; the decomp declares it u8 *,
 * an 8-byte field on the host.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it frees the global path (script_camera_path_free), reads three floats
 * (expressions) and an enable word (the lbl_8034C1E0 sentinel float, meaning
 * 0x7FFFFFFF, or an expression, script_eval_expression) after the opcode word and steps the
 * cursor past them. It selects effect 1 (camera_view_request_start), passes the floats to
 * camera_request_set_vector28 unless the first is the sentinel, and calls camera_request_set_flag0(1) when the
 * enable word is 0, else camera_request_set_flag0(0). It returns 1 on destruct (flag 8), else 0.
 */

/*
 * script_cmd_camera_effect1_vector28: script command: camera effect 1 with a vector at +0x28.
 *
 * Game: starts camera view request 1 with only a vector for the request's +0x28 and the request
 *   flag.
 * In: flags (the message: 1 parse, 2 tick, 8 end), state (the script task record; its cursor at
 *   +0x1C).
 * Out: the handler's answer to the message (field_script_runtime_tick reads it: 0 lets the script
 *   go on).
 * Side effects: frees the camera path and fills the camera request record camera_request. Steps the
 *   cursor past the command.
 * Confirmed: read from the code and the decompiled source; not traced in a run; what
 *   each request field does to the camera is not worked out
 */
s16 script_cmd_camera_effect1_vector28(u32 flags, ParserState *state)
{
    s32 value;
    f32 first;
    f32 second;
    f32 third;
    u16 masked_flags = flags;
    u8 *cursor;

    if ((flags & 1) != 0) {
        cursor = (u8 *)HOST(state->cursor_1C);

        script_camera_path_free();
        cursor += 4;
        first = script_eval_expression(&cursor);
        second = script_eval_expression(&cursor);
        third = script_eval_expression(&cursor);
        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        state->cursor_1C = GUEST(cursor);
        camera_view_request_start(1);
        if (3.4028235e38f != first) {
            camera_request_set_vector28(first, second, third);
        }
        if (value == 0) {
            camera_request_set_flag0(1);
        } else {
            camera_request_set_flag0(0);
        }
    }

    if ((masked_flags & 8) != 0) {
        return 1;
    }
    return 0;
}

/* --- 0x80207130: script command: camera effect 1 with a vector at +0x1C --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout
 * (field_script_runtime_init allocates 0x180 of them in 0x4E00 bytes), so its cursor at +0x1C is a
 * guest address (guest.h), as in script_command_parse's override; the decomp declares it u8 *,
 * an 8-byte field on the host.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it frees the global path (script_camera_path_free), reads three floats
 * (expressions) and an enable word (the lbl_8034C1E0 sentinel float, meaning
 * 0x7FFFFFFF, or an expression, script_eval_expression) after the opcode word and steps the
 * cursor past them. It selects effect 1 (camera_view_request_start), passes the floats to
 * camera_request_set_vector1c unless the first is the sentinel, and calls camera_request_set_flag0(1) when the
 * enable word is 0, else camera_request_set_flag0(0). It returns 1 on destruct (flag 8), else 0.
 */

/*
 * script_cmd_camera_effect1_vector1c: script command: camera effect 1 with a vector at +0x1C.
 *
 * Game: starts camera view request 1 with only a vector for the request's +0x1C and the request
 *   flag.
 * In: flags (the message: 1 parse, 2 tick, 8 end), state (the script task record; its cursor at
 *   +0x1C).
 * Out: the handler's answer to the message (field_script_runtime_tick reads it: 0 lets the script
 *   go on).
 * Side effects: frees the camera path and fills the camera request record camera_request. Steps the
 *   cursor past the command.
 * Confirmed: read from the code and the decompiled source; not traced in a run; what
 *   each request field does to the camera is not worked out
 */
s16 script_cmd_camera_effect1_vector1c(u32 flags, ParserState *state)
{
    s32 value;
    f32 first;
    f32 second;
    f32 third;
    u16 masked_flags = flags;
    u8 *cursor;

    if ((flags & 1) != 0) {
        cursor = (u8 *)HOST(state->cursor_1C);

        script_camera_path_free();
        cursor += 4;
        first = script_eval_expression(&cursor);
        second = script_eval_expression(&cursor);
        third = script_eval_expression(&cursor);
        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        state->cursor_1C = GUEST(cursor);
        camera_view_request_start(1);
        if (3.4028235e38f != first) {
            camera_request_set_vector1c(first, second, third);
        }
        if (value == 0) {
            camera_request_set_flag0(1);
        } else {
            camera_request_set_flag0(0);
        }
    }

    if ((masked_flags & 8) != 0) {
        return 1;
    }
    return 0;
}

/* --- 0x8020726C: script command: take the camera pose from the live camera --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout (field_script_runtime_init
 * allocates 0x180 of them in 0x4E00 bytes), so its cursor at +0x1C is a guest address
 * (guest.h), as in script_command_parse's override; the decomp declares it u8 *, an 8-byte
 * field on the host. The camera live_camera keeps its retail 0x58-byte layout
 * (config/data_layouts.json), so its position and angles are read at retail +0x10.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it frees the global path (script_camera_path_free), steps the cursor over the
 * command word, copies the live camera's position and angles (live_camera) to
 * field_script_state+0x18FC and selects camera effect 0 (camera_view_request_start). It returns 1 on
 * destruct (flag 8), else 0.
 */

s32 script_cmd_camera_pose_from_live(u32 flags, ParserState *context) {
    u16 options = flags;

    if ((flags & 1) != 0) {
        u8 *cursor = (u8 *)HOST(context->cursor_1C);
        f32 first;
        f32 second;
        f32 third;
        s32 fourth;
        s32 fifth;
        s32 sixth;

        script_camera_path_free();
        context->cursor_1C = GUEST(cursor + 4);
        first = (*(ScriptCmdCameraPoseFromLiveSourceState *)&live_camera).snapshot.first;
        second = (*(ScriptCmdCameraPoseFromLiveSourceState *)&live_camera).snapshot.second;
        third = (*(ScriptCmdCameraPoseFromLiveSourceState *)&live_camera).snapshot.third;
        fourth = (*(ScriptCmdCameraPoseFromLiveSourceState *)&live_camera).snapshot.fourth;
        fifth = (*(ScriptCmdCameraPoseFromLiveSourceState *)&live_camera).snapshot.fifth;
        sixth = (*(ScriptCmdCameraPoseFromLiveSourceState *)&live_camera).snapshot.sixth;
        (*(ScriptCmdCameraPoseFromLiveGlobalState *)&field_script_state).snapshot.first = first;
        (*(ScriptCmdCameraPoseFromLiveGlobalState *)&field_script_state).snapshot.second = second;
        (*(ScriptCmdCameraPoseFromLiveGlobalState *)&field_script_state).snapshot.third = third;
        (*(ScriptCmdCameraPoseFromLiveGlobalState *)&field_script_state).snapshot.fourth = fourth;
        (*(ScriptCmdCameraPoseFromLiveGlobalState *)&field_script_state).snapshot.fifth = fifth;
        (*(ScriptCmdCameraPoseFromLiveGlobalState *)&field_script_state).snapshot.sixth = sixth;
        ((void (*)(s32))camera_view_request_start)(0);
    }

    if ((options & 8) != 0) {
        return 1;
    }
    return 0;
}

/* --- 0x8020731C: script command: end the scripted camera --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout (field_script_runtime_init allocates 0x180 of
 * them in 0x4E00 bytes), so its cursor at +0x1C is a guest address (guest.h), as in
 * script_command_parse's override; the decomp declares it u8 *, an 8-byte field on the host.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it steps the cursor over the command word, runs script_tasks_destroy_bulk
 * (which ignores the cursor it is passed), frees the global path (script_camera_path_free) and
 * clears field_script_state+0x15CC. It always returns 0.
 */

s32 script_cmd_camera_end(u32 flags, ParserState *context)
{
    if ((flags & 1) != 0) {
        u8 *cursor = (u8 *)HOST(context->cursor_1C);
        context->cursor_1C = GUEST(cursor + 4);
        script_tasks_destroy_bulk(cursor);
        script_camera_path_free();
        (*(FieldScriptState *)&field_script_state).active = 0;
    }
    return 0;
}

/* --- 0x80207368: script command: let the idle camera start --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout (field_script_runtime_init allocates 0x180 of
 * them in 0x4E00 bytes), so its cursor at +0x1C is a guest address (guest.h), as in
 * script_command_parse's override; the decomp's `u8 *` member would move to +0x20 on a 64-bit
 * host.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it keeps the cursor, calls camera_selector_set_idle(flags) and steps the
 * cursor past the opcode word. It always returns 0.
 */

/*
 * script_cmd_camera_selector_idle: script command: let the idle camera start.
 *
 * Game: calls camera_selector_set_idle, which sets the camera selector to 1.
 * In: flags (the message: 1 parse, 2 tick, 8 end), state (the script task record; its cursor at
 *   +0x1C).
 * Out: the handler's answer to the message (field_script_runtime_tick reads it: 0 lets the script
 *   go on).
 * Side effects: sets field_camera_init_state. Steps the cursor past the command.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s32 script_cmd_camera_selector_idle(u32 flags, ParserState *context)
{
    if ((flags & 1) != 0) {
        u8 *cursor = (u8 *)HOST(context->cursor_1C);
        camera_selector_set_idle(flags);
        context->cursor_1C = GUEST(cursor + 4);
    }
    return 0;
}

/* --- 0x802073B4: script command: ask for a warp to a stage named in the script --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout
 * (field_script_runtime_init allocates 0x180 of them in 0x4E00 bytes), so its cursor at +0x1C is a
 * guest address (guest.h), as in script_command_parse's override. The relative offset is
 * added as an s32: retail adds the u32 to a 32-bit address, where a backward offset
 * wraps; on a 64-bit host the zero-extended u32 would move 4 GiB on.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it reads the offset word after the opcode, passes the address
 * of that word plus the offset to warp_request_stage_unparsed and steps the cursor past both words.
 * It returns 1 when flag bit 3 is set, otherwise 0.
 */

/*
 * script_cmd_warp_request_stage: script command: ask for a warp to a stage named in the script.
 *
 * Game: reads an offset to a stage record in the script body and passes its address to
 *   warp_request_stage_unparsed.
 * In: flags (the message: 1 parse, 2 tick, 8 end), state (the script task record; its cursor at
 *   +0x1C).
 * Out: the handler's answer to the message (field_script_runtime_tick reads it: 0 lets the script
 *   go on).
 * Side effects: requests the warp. Steps the cursor past the command.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s32 script_cmd_warp_request_stage(u32 flags, ParserState *context)
{
    u16 options = flags;

    if ((flags & 1) != 0) {
        RelativeRecord *record = (RelativeRecord *)HOST(context->cursor_1C);
        u32 relative_offset = record->offset_4;
        u8 *relative_base = (u8 *)&record->offset_4;

        warp_request_stage_unparsed(relative_base + (s32)relative_offset);
        context->cursor_1C = GUEST(relative_base + 4);
        skies_quick_door_command(2); /* skies: --quick-doors, a warp (src/features/quickmove) */
    }
    if ((options & 8) != 0) {
        return 1;
    }
    return 0;
}

/* --- 0x80207428: script command: start a script-relative object and mark it done --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout
 * (field_script_runtime_init allocates 0x180 of them in 0x4E00 bytes), so its cursor at +0x1C is a
 * guest address (guest.h), as in script_command_parse's override. The relative offset is
 * added as an s32: retail adds the u32 to a 32-bit address, where a backward offset
 * wraps; on a 64-bit host the zero-extended u32 would move 4 GiB on.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it reads the offset word after the opcode, passes the address
 * of that word plus the offset to warp_request_stage_unparsed, steps the cursor past both words,
 * calls script_set_variable15(40000) and sets field_left_for_stage. It returns 1 when flag bit 3 is
 * set, otherwise 0.
 */

s32 script_cmd_start_object_done(u32 flags, ScriptCmdLoadPairTableParserState* context) {
    u16 options;

    options = flags;
    if ((flags & 1) != 0) {
        ScriptCmdStartObjectDoneRelativeRecord* record;
        u32 relative_offset;
        u8* relative_base;

        record = (ScriptCmdStartObjectDoneRelativeRecord*)HOST(context->cursor);
        relative_offset = record->offset;
        relative_base = (u8*)&record->offset;
        warp_request_stage_unparsed(relative_base + (s32)relative_offset);
        context->cursor = GUEST(relative_base + 4);
        script_set_variable15(40000);
        field_left_for_stage = 1;
    }

    if ((options & 8) != 0) {
        return 1;
    }
    return 0;
}

/* --- 0x802074B0: script command: set a route destination --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout (field_script_runtime_init allocates 0x180 of
 * them in 0x4E00 bytes), so its cursor at +0x1C is a guest address (guest.h), as in
 * script_command_parse's override; the decomp's `u8 *` member would move to +0x20 on a 64-bit
 * host.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it steps past the opcode word, evaluates three floats
 * (script_eval_expression), stores the cursor after the third and passes them in order to
 * world_map_warp_to_position. It returns 1 when flag bit 3 is set, otherwise 0.
 */

static inline f32 DecodeAndStore(ParserState *state, u8 **cursor)
{
    f32 value = script_eval_expression(cursor);
    state->cursor_1C = GUEST(*cursor);
    return value;
}

s32 script_cmd_set_route_destination(u32 flags, ParserState *state)
{
    u16 masked_flags = flags;

    if ((flags & 1) != 0) {
        u8 *cursor;
        f32 x;
        f32 y;

        cursor = (u8 *)HOST(state->cursor_1C) + 4;
        x = script_eval_expression(&cursor);
        y = script_eval_expression(&cursor);
        world_map_warp_to_position(x, y, DecodeAndStore(state, &cursor));
    }

    if ((masked_flags & 8) != 0) {
        return 1;
    }
    return 0;
}

/* --- 0x80207554: script command: destroy the kind-5 tasks of a list of entities --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout
 * (field_script_runtime_init allocates 0x180 of them in 0x4E00 bytes), so its cursor at +0x1C is a
 * guest address (guest.h), as in script_command_parse's override; the decomp's `u8 *` member
 * would move to +0x20 on a 64-bit host.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it reads the count word after the opcode, then for each entry
 * reads an identifier (the lbl_8034C1E0 sentinel float means 0x7FFFFFFF, otherwise an
 * expression, script_eval_expression) and calls script_tasks_destroy_kind with its low halfword and kind 5.
 * It stores the final cursor and always returns 0.
 */

s32 script_cmd_destroy_kind5_tasks(u32 flags, ParserState *state)
{
    u8 *cursor;
    u8 *values;
    f32 sentinel;
    s32 i;
    s32 count;
    s32 value;

    if ((flags & 1) != 0) {
        cursor = (u8 *)HOST(state->cursor_1C);
        sentinel = 3.4028235e38f;
        values = (cursor += 4);
        cursor += 4;
        count = *(s32 *)values;

        for (i = 0; i < count; i++) {
            if (sentinel == *(f32 *)cursor) {
                cursor += 4;
                value = 0x7FFFFFFF;
            } else {
                value = ppc_fctiwz(script_eval_expression(&cursor));
            }
            script_tasks_destroy_kind((u16)value, 5);
        }
        state->cursor_1C = GUEST(cursor);
    }

    return 0;
}

/* --- 0x80207630: script command: reset the routes of a list of entities --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout (field_script_runtime_init
 * allocates 0x180 of them in 0x4E00 bytes), so its cursor at +0x1C is a guest address
 * (guest.h), as in script_command_parse's override; the decomp's `u8 *` member would move to
 * +0x20 on a 64-bit host.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it reads the count word after the opcode, then for each entry
 * reads an identifier (the lbl_8034C1E0 sentinel float means 0x7FFFFFFF, otherwise an
 * expression, script_eval_expression), destroys its kind-2 tasks (script_tasks_destroy_kind) and, when the
 * entity's route is active (actor_find_by_id, actor_has_script_target), writes lbl_8034C204 to the
 * route's +0x190 (actor_script_target). It stores the final cursor and always returns 0.
 */

s32 script_cmd_reset_routes(u32 flags, ParserState *state)
{
    u8 *cursor;
    u8 *values;
    f32 sentinel;
    s32 i;
    s32 count;
    s32 value;
    u16 identifier;
    FieldActor *object;
    FieldActor *route;

    if ((flags & 1) != 0) {
        cursor = (u8 *)HOST(state->cursor_1C);
        i = 0;
        sentinel = 3.4028235e38f;
        values = (cursor += 4);
        cursor += 4;
        count = *(s32 *)values;

        for (; i < count; i++) {
            if (sentinel == *(f32 *)cursor) {
                cursor += 4;
                value = 0x7FFFFFFF;
            } else {
                value = ppc_fctiwz(script_eval_expression(&cursor));
            }

            identifier = (u16)value;
            script_tasks_destroy_kind(identifier, 2);
            object = actor_find_by_id(identifier);
            if (actor_has_script_target(object) == 1) {
                route = actor_script_target(object);
                route->step_190 = 0.0f;
            }
        }
        state->cursor_1C = GUEST(cursor);
    }

    return 0;
}

/* --- 0x80207738: post a create request for every active resource slot --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout (field_script_runtime_init
 * allocates 0x180 of them in 0x4E00 bytes), so its linked object at +0x0C and its
 * cursor at +0x1C are guest addresses (guest.h), as in script_command_parse's override. A
 * guest address cannot name the stack, so the command words are built in the
 * template resource_slots_command_template itself (a retail-image label, so its guest address is its
 * retail address) instead of in a stack copy: only this unit uses the template, it
 * rewrites words 0, 1 and 3 before every use and never writes words 2 and 4, so
 * script_cmd_create_objects_tag0f reads the same five words as in retail.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * For each active entry of the 0x100-slot table at field_script_state+0x18, it fills the
 * command (the caller's first word, the second word and the slot index as
 * 0x08000000 immediates), points a local record's cursor at it, sets +0x30 to 0 and
 * +0x18 to the first word and parses it with script_cmd_create_objects_tag0f (message 1); a parse that
 * answers 1 is activated and inserted (script_task_record_insert).
 */

void resource_slots_post_create(u32 tag, u32 owner)
{
    ResourceSlotsPostCreateRecord record;
    ResourceSlotsPostCreateInput *input;
    s32 index;

    for (index = 0; index < 0x100; index++) {
        if ((*(ResourceSlotsPostCreateGlobal *)&field_script_state).entries[index].active != 0) {
            /* Retail copies the template to the stack; see the header. */
            input = &resource_slots_command_template;
            record.cursor_1C = GUEST(input);
            input->field_00 = tag;
            input->field_04 = owner + 0x08000000;
            input->field_0C = index + 0x08000000;

            record.field_30 = 0;
            record.field_18 = tag;
            if (((s16 (*)(u32, ResourceSlotsPostCreateRecord *))script_cmd_create_objects_tag0f)(1, &record) == 1) {
                record.active = 1;
                record.field_10 = 0;
                record.field_08 = 0;
                script_task_record_insert(&record);
            }
        }
    }
}

/* --- 0x80207830: script command, tag 0xF: create objects for a list of identifiers and wait for their posts --- */

/*
 * Departure from the decomp: the task record keeps its
 * retail 0x34-byte layout (field_script_runtime_init allocates 0x180 of them in 0x4E00 bytes), so
 * its cursor at +0x1C, the posted object word at +0x2C and the object at +0x30 are
 * guest addresses (guest.h), as in script_command_parse's override. The post result at +0x08
 * is field_message_post's 0/1 answer, and the four post words +0x20..+0x2C go to
 * field_message_post as the u32 words it takes, so the message queue receives the object's
 * guest address.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it reads a first identifier word and a value (the lbl_8034C1E0
 * sentinel float means 0x7FFFFFFF, otherwise an expression, script_eval_expression), then a
 * count. A count of 0x10000 hands both to resource_slots_post_create and returns 0. Otherwise, for
 * each identifier it allocates a 0x44-byte object (arena_allocate_counted_list0), stores identifier
 * and value, posts it as type 6 tag 0xF (script_command_post_object) and inserts the record
 * (script_task_record_insert); it stores the final cursor and returns 0. On a tick (flag 2) it
 * retries the post while +0x08 is 0, logging at the fifth try, and returns 0 once
 * the object's state is 2. Otherwise it returns 1.
 */

s32 script_cmd_create_objects_tag0f(u32 flags, ScriptCmdCreateObjectsTag0fState *state)
{
    s32 value;
    u16 flag_bits;
    ScriptCmdCreateObjectsTag0fInput *input;
    u8 *cursor;
    u8 *values;
    ScriptCmdCreateObjectsTag0fObject *object;
    u32 first_identifier;
    u32 count;
    s32 identifier;
    s32 index;

    flag_bits = flags;

    if (flags & 1) {
        input = (ScriptCmdCreateObjectsTag0fInput *)HOST(state->cursor);
        cursor = (u8 *)input;
        cursor += 4;
        first_identifier = input->first_identifier;

        if (3.4028235e38f == input->value) {
            cursor += 4;
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }

        values = cursor;
        cursor += 4;
        count = *(u32 *)values;

        if (count == 0x10000) {
            resource_slots_post_create(first_identifier, value);
            return 0;
        }

        for (index = 0; index < count; index++) {
            object = arena_allocate_counted_list0(1, 0x44);
            if (object == 0) {
                debug_print_compiled_out(script_cmd_create_objects_tag0f_message1, index);
            }
            state->object = GUEST(object);
            object->state = 0;

            if (3.4028235e38f == *(f32 *)cursor) {
                cursor += 4;
                identifier = 0x7FFFFFFF;
            } else {
                identifier = ppc_fctiwz(script_eval_expression(&cursor));
            }
            object->identifier = (u16)identifier;
            object->value = value;
            script_command_post_object(state, 6, object->identifier, 0xF,
                        field_script_state.next_id, object);

            state->active = 1;
            state->retry_count = 0;
            script_task_record_insert(state);
        }

        state->cursor = GUEST(cursor);
        return 0;
    }

    if (flag_bits & 2) {
        object = (ScriptCmdCreateObjectsTag0fObject *)HOST(state->object);
        if (state->handle == 0) {
            state->handle = field_message_post(state->handle_arg0,
                                        state->handle_arg1,
                                        state->handle_arg2,
                                        state->handle_arg3);
            state->retry_count++;
            if (state->retry_count == 5) {
                debug_print_compiled_out(script_cmd_create_objects_tag0f_message2);
            }
        } else if (object->state == 2) {
            return 0;
        }
    }

    if (flag_bits & 8) {
        return 1;
    }
    return 1;
}

/* --- 0x80207A40: script command: create an event object through script_object_post_tag0d and wait for its post --- */

/*
 * Departure from the decomp: the task record keeps its retail
 * 0x34-byte layout (field_script_runtime_init allocates 0x180 of them in 0x4E00 bytes), so its
 * cursor at +0x1C and the objects at +0x0C, +0x2C and +0x30 are guest addresses
 * (guest.h), as in script_command_parse's override. The post result at +0x08 is
 * field_message_post's 0/1 answer (an int, never dereferenced), and the four post words
 * +0x20..+0x2C go to field_message_post as the u32 words it takes, so the message queue
 * receives the object's guest address.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it reads an identifier (the lbl_8034C1E0 sentinel float means
 * 0x7FFFFFFF, otherwise an expression, script_eval_expression) and stores the cursor. The
 * identifier 0x10000 runs script_task_queue_tag0d for every active entry of the 0x100-slot table
 * at field_script_state+0x18 and returns 0; any other allocates and posts the object
 * (script_object_post_tag0d). On a tick (flag 2) it retries the post while +0x08 is 0, logging at
 * the fifth try; once the object's state is 2 it clears the identifier's table entry
 * (script_slot_find_by_id, logging a missing one) and returns 0. Flag bit 3 clears the entry the
 * same way. Otherwise it returns 1.
 */

s32 script_cmd_create_event_object(u32 flags, ScriptCmdCreateEventObjectState *state)
{
    u16 flag_bits;
    u8 *cursor;
    s32 value;
    s32 i;
    s16 index;
    ScriptCmdCreateEventObjectObject *object;
    ScriptCmdCreateEventObjectObject *cleanup_object;

    flag_bits = (u16)flags;

    if (flags & 1) {
        cursor = (u8 *)HOST(state->cursor);
        cursor += 4;
        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        state->cursor = GUEST(cursor);
        if (value == 0x10000) {
            for (i = 0; i < 0x100; i++) {
                if ((*(ScriptCmdCreateEventObjectGlobal *)&field_script_state).entries[i].active != 0) {
                    script_task_queue_tag0d((*(ScriptCmdCreateEventObjectGlobal *)&field_script_state).entries[i].identifier);
                }
            }
            return 0;
        }
        script_object_post_tag0d(state, value);
    }

    if (flag_bits & 2) {
        object = (ScriptCmdCreateEventObjectObject *)HOST(state->object_30);
        if (state->handle == 0) {
            state->handle = field_message_post(state->type, state->identifier,
                                        state->tagged_id, state->object_2C);
            state->retry_count++;
            if (state->retry_count == 5) {
                debug_print_compiled_out(script_cmd_create_event_object_message1, object->identifier);
            }
        } else if (object->state == 2) {
            index = script_slot_find_by_id(object->identifier);
            if (index != -1) {
                (*(ScriptCmdCreateEventObjectGlobal *)&field_script_state).entries[index].active = 0;
            } else {
                debug_print_compiled_out(script_cmd_create_event_object_message2, object->identifier);
            }
            return 0;
        }
    }

    if (flag_bits & 8) {
        cleanup_object = (ScriptCmdCreateEventObjectObject *)HOST(state->object_30);
        index = script_slot_find_by_id(cleanup_object->identifier);
        if (index != -1) {
            (*(ScriptCmdCreateEventObjectGlobal *)&field_script_state).entries[index].active = 0;
        } else {
            debug_print_compiled_out(script_cmd_create_event_object_message2, cleanup_object->identifier);
        }
    }
    return 1;
}

/* --- 0x80207C2C: script command: publish an integer through player_change_post --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout
 * (field_script_runtime_init allocates 0x180 of them in 0x4E00 bytes), so its cursor at +0x1C is a
 * guest address (guest.h), as in script_command_parse's override; the decomp casts the u32
 * to a pointer, which truncates a host address.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it reads the operand after the opcode word (the lbl_8034C1E0
 * sentinel float means 0x7FFFFFFF, otherwise an expression, script_eval_expression), stores the
 * cursor and passes the value to player_change_post. It returns 1 when flag bit 3 is set,
 * otherwise 0.
 */

s32 script_cmd_player_change(u32 flags, ParserState *state)
{
    u16 options;
    u8 *cursor;
    s32 value;

    options = flags;
    if ((flags & 1) != 0) {
        cursor = (u8 *)HOST(state->cursor_1C);
        cursor += 4;
        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        state->cursor_1C = GUEST(cursor);
        player_change_post(value);
    }
    if ((options & 8) != 0) {
        return 1;
    }
    return 0;
}

/* --- 0x80207CD0: script command, tag 0x1B: post an object with two identifiers and three floats and wait for it --- */

/*
 * Departure from the decomp: the task record keeps its
 * retail 0x34-byte layout (field_script_runtime_init allocates 0x180 of them in 0x4E00 bytes), so
 * its cursor at +0x1C, the posted object word at +0x2C and the object at +0x30 are
 * guest addresses (guest.h), as in script_command_parse's override. The post result at +0x08
 * is field_message_post's 0/1 answer, and the four post words +0x20..+0x2C go to
 * field_message_post as the u32 words it takes, so the message queue receives the object's
 * guest address.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it reads two identifiers (the lbl_8034C1E0 sentinel float means
 * 0x7FFFFFFF, otherwise an expression, script_eval_expression) and three floats, stores the
 * cursor, allocates a 0x44-byte object (arena_allocate_counted_list0), fills it and posts it as type 6
 * tag 0x1B (script_command_post_object). On a tick (flag 2) it retries the post while +0x08 is 0,
 * logging at the fifth try, and returns 0 once the object's state is 2. Otherwise it
 * returns 1.
 */

s32 script_cmd_post_object_tag1b(u32 flags, ScriptCmdQueueType6Tag27State *state)
{
    u16 flag_bits;
    u8 *cursor;
    ScriptCmdPostObjectTag1bObject *object;
    s32 value;
    s32 first_identifier;
    s32 second_identifier;
    f32 first_value;
    f32 second_value;
    f32 third_value;

    flag_bits = (u16)flags;

    if (flags & 1) {
        cursor = (u8 *)HOST(state->cursor);
        cursor += 4;
        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        first_identifier = (u16)value;
        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        second_identifier = (u16)value;
        first_value = script_eval_expression(&cursor);
        second_value = script_eval_expression(&cursor);
        third_value = script_eval_expression(&cursor);
        state->cursor = GUEST(cursor);
        object = arena_allocate_counted_list0(1, 0x44);
        if (object == 0) {
            debug_print_compiled_out(script_cmd_post_object_tag1b_message1);
        }
        state->object = GUEST(object);
        object->state = 0;
        object->first_identifier = (u16)first_identifier;
        object->second_identifier = (u16)second_identifier;
        object->first_value = first_value;
        object->second_value = second_value;
        object->third_value = third_value;
        script_command_post_object(state, 6, first_identifier, 0x1B,
                    field_script_state.next_id, object);
    }

    if (flag_bits & 2) {
        object = (ScriptCmdPostObjectTag1bObject *)HOST(state->object);
        if (state->handle == 0) {
            state->handle = field_message_post(state->handle_arg0, state->handle_arg1,
                                        state->handle_arg2, state->handle_arg3);
            state->retry_count++;
            if (state->retry_count == 5) {
                debug_print_compiled_out(script_cmd_post_object_tag1b_message2);
            }
        } else if (object->state == 2) {
            return 0;
        }
    }

    if (flag_bits & 8) {
        return 1;
    }
    return 1;
}

/* --- 0x80207ED0: script command, tag 8: post an object with an identifier and a float and wait for it --- */

/*
 * Departure from the decomp: the task record keeps its retail
 * 0x34-byte layout (field_script_runtime_init allocates 0x180 of them in 0x4E00 bytes), so its
 * cursor at +0x1C, the posted object word at +0x2C and the object at +0x30 are guest
 * addresses (guest.h), as in script_command_parse's override; the decomp casts the u32 cursor
 * to a pointer, which truncates a host address. The post result at +0x08 is
 * field_message_post's 0/1 answer, and the four post words +0x20..+0x2C go to field_message_post as
 * the u32 words it takes, so the message queue receives the object's guest address.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it allocates a 0x44-byte object (arena_allocate_counted_list0), reads an
 * identifier (the lbl_8034C1E0 sentinel float means 0x7FFFFFFF, otherwise an
 * expression, script_eval_expression) and a float into it, stores the cursor and posts it as
 * type 6 tag 8 (script_command_post_object). On a tick (flag 2) it retries the post while +0x08 is
 * 0, logging at the fifth try, and returns 0 once the object's state is 2. Otherwise
 * it returns 1.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

s32 script_cmd_post_object_tag08(int flags_wide, ScriptCmdQueueType6Tag27State *state)
{
    u16 flags = (u16)flags_wide; /* skies: narrowed on entry, as on PowerPC */
    u8 *cursor;
    ScriptCmdPostObjectTag08Object *object;
    s32 value;
    u16 flag_bits;

    flag_bits = flags;

    if (flags & 1) {
        cursor = (u8 *)HOST(state->cursor);
        cursor += 4;
        object = arena_allocate_counted_list0(1, 0x44);
        if (object == 0) {
            debug_print_compiled_out(script_cmd_post_object_tag08_message1);
        }
        state->object = GUEST(object);

        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        object->identifier = (u16)value;
        object->value = script_eval_expression(&cursor);
        state->cursor = GUEST(cursor);
        object->state = 0;
        script_command_post_object(state, 6, object->identifier, 8,
                    field_script_state.next_id, object);
    }

    if (flag_bits & 2) {
        object = (ScriptCmdPostObjectTag08Object *)HOST(state->object);
        if (state->handle == 0) {
            state->handle = field_message_post(state->handle_arg0, state->handle_arg1,
                                        state->handle_arg2, state->handle_arg3);
            state->retry_count++;
            if (state->retry_count == 5) {
                debug_print_compiled_out(script_cmd_post_object_tag08_message2);
            }
        } else if (object->state == 2) {
            return 0;
        }
    }

    if (flag_bits & 8) {
        return 1;
    }
    return 1;
}

/* --- 0x80208044: script command, tag 5: post an object with an identifier, six floats and an integer and wait for it --- */

/*
 * Departure from the decomp: the task record
 * keeps its retail 0x34-byte layout (field_script_runtime_init allocates 0x180 of them in 0x4E00
 * bytes), so its cursor at +0x1C, the posted object word at +0x2C and the object at
 * +0x30 are guest addresses (guest.h), as in script_command_parse's override; the decomp casts
 * the u32 cursor to a pointer, which truncates a host address. The post result at
 * +0x08 is field_message_post's 0/1 answer, and the four post words +0x20..+0x2C go to
 * field_message_post as the u32 words it takes, so the message queue receives the object's
 * guest address.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it allocates a 0x44-byte object (arena_allocate_counted_list0), reads an
 * identifier (the lbl_8034C1E0 sentinel float means 0x7FFFFFFF, otherwise an
 * expression, script_eval_expression), six floats and a final integer into it, stores the
 * cursor and posts it as type 6 tag 5 (script_command_post_object). On a tick (flag 2) it retries
 * the post while +0x08 is 0, logging at the fifth try, and returns 0 once the
 * object's state is 2. Otherwise it returns 1.
 */

s32 script_cmd_post_object_tag05(u32 flags, ScriptCmdQueueType6Tag27State *state)
{
    u8 *cursor;
    ScriptCmdPostObjectTag05Object *object;
    s32 value;
    u16 flag_bits;

    flag_bits = flags;

    if (flags & 1) {
        cursor = (u8 *)HOST(state->cursor);
        cursor += 4;
        object = arena_allocate_counted_list0(1, 0x44);
        if (object == 0) {
            debug_print_compiled_out(script_cmd_post_object_tag05_message1);
        }
        state->object = GUEST(object);

        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        object->identifier = (u16)value;
        object->first_value = script_eval_expression(&cursor);
        object->second_value = script_eval_expression(&cursor);
        object->third_value = script_eval_expression(&cursor);
        object->fourth_value = script_eval_expression(&cursor);
        object->fifth_value = script_eval_expression(&cursor);
        object->sixth_value = script_eval_expression(&cursor);
        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        object->final_value = value;
        state->cursor = GUEST(cursor);
        object->state = 0;
        script_command_post_object(state, 6, object->identifier, 5,
                    field_script_state.next_id, object);
    }

    if (flag_bits & 2) {
        object = (ScriptCmdPostObjectTag05Object *)HOST(state->object);
        if (state->handle == 0) {
            state->handle = field_message_post(state->handle_arg0, state->handle_arg1,
                                        state->handle_arg2, state->handle_arg3);
            state->retry_count++;
            if (state->retry_count == 5) {
                debug_print_compiled_out(script_cmd_post_object_tag05_message2);
            }
        } else if (object->state == 2) {
            return 0;
        }
    }

    if (flag_bits & 8) {
        return 1;
    }
    return 1;
}

/* --- 0x80208234: script command, tag 4: post an object with an identifier, six floats and an integer and wait for it --- */

/*
 * Departure from the decomp: the task record
 * keeps its retail 0x34-byte layout (field_script_runtime_init allocates 0x180 of them in 0x4E00
 * bytes), so its cursor at +0x1C, the posted object word at +0x2C and the object at
 * +0x30 are guest addresses (guest.h), as in script_command_parse's override; the decomp casts
 * the u32 cursor to a pointer, which truncates a host address. The post result at
 * +0x08 is field_message_post's 0/1 answer, and the four post words +0x20..+0x2C go to
 * field_message_post as the u32 words it takes, so the message queue receives the object's
 * guest address.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it allocates a 0x44-byte object (arena_allocate_counted_list0), reads an
 * identifier (the lbl_8034C1E0 sentinel float means 0x7FFFFFFF, otherwise an
 * expression, script_eval_expression), six floats and a final integer into it, stores the
 * cursor and posts it as type 6 tag 4 (script_command_post_object). On a tick (flag 2) it retries
 * the post while +0x08 is 0, logging at the fifth try, and returns 0 once the
 * object's state is 2. Otherwise it returns 1.
 */

s32 script_cmd_post_object_tag04(u32 flags, ScriptCmdQueueType6Tag27State *state)
{
    u8 *cursor;
    ScriptCmdPostObjectTag05Object *object;
    s32 value;
    u16 flag_bits;

    flag_bits = flags;

    if (flags & 1) {
        cursor = (u8 *)HOST(state->cursor);
        cursor += 4;
        object = arena_allocate_counted_list0(1, 0x44);
        if (object == 0) {
            debug_print_compiled_out(script_cmd_post_object_tag04_message1);
        }
        state->object = GUEST(object);

        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        object->identifier = (u16)value;
        object->first_value = script_eval_expression(&cursor);
        object->second_value = script_eval_expression(&cursor);
        object->third_value = script_eval_expression(&cursor);
        object->fourth_value = script_eval_expression(&cursor);
        object->fifth_value = script_eval_expression(&cursor);
        object->sixth_value = script_eval_expression(&cursor);
        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        object->final_value = value;
        state->cursor = GUEST(cursor);
        object->state = 0;
        script_command_post_object(state, 6, object->identifier, 4,
                    field_script_state.next_id, object);
    }

    if (flag_bits & 2) {
        object = (ScriptCmdPostObjectTag05Object *)HOST(state->object);
        if (state->handle == 0) {
            state->handle = field_message_post(state->handle_arg0, state->handle_arg1,
                                        state->handle_arg2, state->handle_arg3);
            state->retry_count++;
            if (state->retry_count == 5) {
                debug_print_compiled_out(script_cmd_post_object_tag04_message2);
            }
        } else if (object->state == 2) {
            return 0;
        }
    }

    if (flag_bits & 8) {
        return 1;
    }
    return 1;
}

/* --- 0x80208424: script command, tag 0x2D: post an object with an identifier and an integer and wait for it --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout (field_script_runtime_init allocates 0x180 of
 * them in 0x4E00 bytes), so its cursor at +0x1C, the posted object word at +0x2C and
 * the object at +0x30 are guest addresses (guest.h), as in script_command_parse's override.
 * The post result at +0x08 is field_message_post's 0/1 answer, and the four post words
 * +0x20..+0x2C go to field_message_post as the u32 words it takes, so the message queue
 * receives the object's guest address.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it allocates a 0x44-byte object (arena_allocate_counted_list0), reads an
 * identifier and an integer (the lbl_8034C1E0 sentinel float means 0x7FFFFFFF,
 * otherwise an expression, script_eval_expression) into it, stores the cursor and posts it as
 * type 6 tag 0x2D (script_command_post_object). On a tick (flag 2) it retries the post while +0x08 is 0,
 * logging at the fifth try, and returns 0 once the object's state is 2.
 * Otherwise it returns 1.
 */

s32 script_cmd_post_object_tag2d(u32 flags, ScriptCmdQueueType6Tag27State *state)
{
    u16 flag_bits;
    ScriptCmdCreateObjectsTag0fObject *object;
    u8 *cursor;
    s32 value;

    flag_bits = (u16)flags;

    if (flags & 1) {
        cursor = (u8 *)HOST(state->cursor);
        cursor += 4;
        object = arena_allocate_counted_list0(1, 0x44);
        if (object == 0) {
            debug_print_compiled_out(script_cmd_post_object_tag2d_message1);
        }
        state->object = GUEST(object);

        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        object->identifier = (u16)value;

        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        object->value = value;

        state->cursor = GUEST(cursor);
        object->state = 0;
        script_command_post_object(state, 6, object->identifier, 0x2D,
                    field_script_state.next_id, object);
    }

    if (flag_bits & 2) {
        object = (ScriptCmdCreateObjectsTag0fObject *)HOST(state->object);
        if (state->handle == 0) {
            state->handle = field_message_post(state->handle_arg0, state->handle_arg1,
                                        state->handle_arg2, state->handle_arg3);
            state->retry_count++;
            if (state->retry_count == 5) {
                debug_print_compiled_out(script_cmd_post_object_tag2d_message2);
            }
        } else if (object->state == 2) {
            return 0;
        }
    }

    if (flag_bits & 8) {
        return 1;
    }
    return 1;
}

/* --- 0x802085CC: script command, tag 3: post an object with an identifier and an integer and wait for it --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout (field_script_runtime_init allocates 0x180 of
 * them in 0x4E00 bytes), so its cursor at +0x1C, the posted object word at +0x2C and
 * the object at +0x30 are guest addresses (guest.h), as in script_command_parse's override.
 * The post result at +0x08 is field_message_post's 0/1 answer, and the four post words
 * +0x20..+0x2C go to field_message_post as the u32 words it takes, so the message queue
 * receives the object's guest address.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 */

/*
 * script_cmd_post_object_tag03: script command: set a scene object's face.
 *
 * Game: how a field script changes a character's expression: it posts actor command 3
 *   (script_cmd_copy_model_vector, which copies one of the model's expression textures over
 *   the face) to the object with the given id. Scenes do it as a line starts, often from
 *   a delayed payload (register_payload) so the face changes partway through the line. The
 *   party are objects 30000 (Vyse) to 30005 (Gilder) in every scene; others have the
 *   scene's own ids (3000 to 4999 for those the player can talk to).
 * In: flags (the message: 1 parse, 2 tick, 8 end), state (the script task record; its
 *   cursor at +0x1C). Operands: the object id and the expression's index in the model's
 *   expression list (the lbl_8034C1E0 sentinel float means 0x7FFFFFFF, otherwise an
 *   expression, script_eval_expression).
 * Out: 1 while the post waits, 0 once the object has taken it (its state is 2).
 * Side effects: on parse allocates a 0x44-byte object (arena_allocate_counted_list0) with
 *   the id (as a halfword) and the index, stores the cursor and posts it as type 6 tag 3
 *   (script_command_post_object); on a tick retries the post while +0x08 is 0, logging at the
 *   fifth try.
 * Confirmed: read from the code; on the disc's 258 scripts (tools/scripting/fieldscript.py
 *   speakers, 2026-11-18) the objects whose face it sets just before each line vote the
 *   party's names onto 30000 to 30005, one each (docs/field-scripts.md). Not traced in a run.
 */
s32 script_cmd_post_object_tag03(u32 flags, ScriptCmdQueueType6Tag27State *state)
{
    u16 flag_bits;
    ScriptCmdPostObjectTag03Object *object;
    u8 *cursor;
    s32 value;

    flag_bits = (u16)flags;

    if (flags & 1) {
        cursor = (u8 *)HOST(state->cursor);
        cursor += 4;
        object = arena_allocate_counted_list0(1, 0x44);
        if (object == 0) {
            debug_print_compiled_out(script_cmd_post_object_tag03_message1);
        }
        state->object = GUEST(object);

        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        object->value = (u16)value;

        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        object->value_1C = value;

        state->cursor = GUEST(cursor);
        object->state = 0;
        script_command_post_object(state, 6, object->value, 3,
                    field_script_state.next_id, object);
    }

    if (flag_bits & 2) {
        object = (ScriptCmdPostObjectTag03Object *)HOST(state->object);
        if (state->handle == 0) {
            state->handle = field_message_post(state->handle_arg0, state->handle_arg1,
                                        state->handle_arg2, state->handle_arg3);
            state->retry_count++;
            if (state->retry_count == 5) {
                debug_print_compiled_out(script_cmd_post_object_tag03_message2);
            }
        } else if (object->state == 2) {
            return 0;
        }
    }

    if (flag_bits & 8) {
        return 1;
    }
    return 1;
}

/* --- 0x80208774: script command, tag 0x11: post an object for an identifier and wait for it --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout (field_script_runtime_init allocates 0x180 of
 * them in 0x4E00 bytes), so its cursor at +0x1C, the posted object word at +0x2C and
 * the object at +0x30 are guest addresses (guest.h), as in script_command_parse's override.
 * The post result at +0x08 is field_message_post's 0/1 answer, and the four post words
 * +0x20..+0x2C go to field_message_post as the u32 words it takes, so the message queue
 * receives the object's guest address.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it allocates a 0x44-byte object (arena_allocate_counted_list0), reads an
 * identifier (the lbl_8034C1E0 sentinel float means 0x7FFFFFFF, otherwise an
 * expression, script_eval_expression) into it, posts it as type 6 tag 0x11 (script_command_post_object) and
 * stores the cursor. On a tick (flag 2) it retries the post while +0x08 is 0,
 * logging at the fifth try, and returns 0 once the object's state is 2.
 * Otherwise it returns 1.
 */

s32 script_cmd_post_object_tag11(u32 flags, ScriptCmdQueueType6Tag27State *state)
{
    u16 flag_bits;
    ScriptCmdPostObjectTag11Object *object;
    u8 *cursor;
    s32 value;

    flag_bits = (u16)flags;

    if (flags & 1) {
        cursor = (u8 *)HOST(state->cursor);
        object = arena_allocate_counted_list0(1, 0x44);
        if (object == 0) {
            debug_print_compiled_out(script_cmd_post_object_tag11_message1);
        }
        state->object = GUEST(object);

        cursor += 4;
        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        object->identifier = (u16)value;
        object->state = 0;
        script_command_post_object(state, 6, object->identifier, 0x11,
                    field_script_state.next_id, object);
        state->cursor = GUEST(cursor);
    }

    if (flag_bits & 2) {
        object = (ScriptCmdPostObjectTag11Object *)HOST(state->object);
        if (state->handle == 0) {
            state->handle = field_message_post(state->handle_arg0, state->handle_arg1,
                                        state->handle_arg2, state->handle_arg3);
            state->retry_count++;
            if (state->retry_count == 5) {
                debug_print_compiled_out(script_cmd_post_object_tag11_message2);
            }
        } else if (object->state == 2) {
            return 0;
        }
    }

    return 1;
}

/* --- 0x802088D8: script command: create a slot object through script_slot_object_post and wait for its post --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout (field_script_runtime_init allocates 0x180 of
 * them in 0x4E00 bytes), so its cursor at +0x1C, the posted object word at +0x2C and
 * the object at +0x30 are guest addresses (guest.h), as in script_command_parse's override.
 * The post result at +0x08 is field_message_post's 0/1 answer, and the four post words
 * +0x20..+0x2C go to field_message_post as the u32 words it takes, so the message queue
 * receives the object's guest address.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it reads an identifier (the lbl_8034C1E0 sentinel float means
 * 0x7FFFFFFF, otherwise an expression, script_eval_expression), stores the cursor and creates
 * and posts the object (script_slot_object_post), returning 0 when that fails. On a tick (flag 2)
 * it retries the post while +0x08 is 0, logging at the fifth try; once the object's
 * state is 2 it sets the state of its slot in the table at field_script_state+0x18 to 2 and
 * returns 0. Otherwise it returns 1 when flag bit 3 is clear and 0 when it is set.
 */

s32 script_cmd_create_slot_object(u32 flags, ScriptCmdQueueType6Tag27State *state)
{
    u16 flag_bits;
    ScriptCmdPostObjectTag11Object *object;
    u8 *cursor;
    s32 value;

    flag_bits = (u16)flags;

    if (flags & 1) {
        cursor = (u8 *)HOST(state->cursor);
        cursor += 4;
        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        state->cursor = GUEST(cursor);
        if (script_slot_object_post(state, value) == 0) {
            return 0;
        }
    }

    if (flag_bits & 2) {
        object = (ScriptCmdPostObjectTag11Object *)HOST(state->object);
        if (state->handle == 0) {
            state->handle = field_message_post(state->handle_arg0, state->handle_arg1,
                                        state->handle_arg2, state->handle_arg3);
            state->retry_count++;
            if (state->retry_count == 5) {
                debug_print_compiled_out(script_cmd_create_slot_object_message, object->identifier);
            }
        } else if (object->state == 2) {
            (*(ScriptCmdCreateSlotObjectGlobal *)&field_script_state).entries[object->slot].state = 2;
            return 0;
        }
    }

    return (u32)__cntlzw(flag_bits & 8) >> 5;
}

/* --- 0x80208A20: script command ChangeParts, tag 0xE: post an object with an identifier and two integers and wait for it --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout (field_script_runtime_init allocates 0x180 of
 * them in 0x4E00 bytes), so its cursor at +0x1C, the posted object word at +0x2C and
 * the object at +0x30 are guest addresses (guest.h), as in script_command_parse's override;
 * the decomp casts the u32 cursor to a pointer, which truncates a host address. The
 * post result at +0x08 is field_message_post's 0/1 answer, and the four post words
 * +0x20..+0x2C go to field_message_post as the u32 words it takes, so the message queue
 * receives the object's guest address.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it allocates a 0x44-byte object (arena_allocate_counted_list0), reads an
 * identifier and two integers (the lbl_8034C1E0 sentinel float means 0x7FFFFFFF,
 * otherwise an expression, script_eval_expression) into it, stores the cursor and posts it as
 * type 6 tag 0xE (script_command_post_object). On a tick (flag 2) it retries the post while +0x08 is 0,
 * logging at the fifth try, and returns 0 once the object's state is 2.
 * Otherwise it returns 1.
 */

/*
 * Script command handler (descriptor script_opcode_table[0x61], flags 1): message 1 = parse
 * (script_command_parse), 2 = per-tick update (field_script_runtime_tick), 8 = destruct gate.
 * "ChangeParts": posts a type-6 message (tag 0x0E) for a new 0x44-byte object, retries
 * the post each tick while unhandled, and finishes at object state 2.
 */
s32 script_cmd_change_parts(u32 flags, ScriptCmdQueueType6Tag27State *state)
{
    u16 flag_bits;
    ScriptCmdChangePartsObject *object;
    u8 *cursor;
    s32 value;
    u16 identifier;

    flag_bits = flags;

    if (flags & 1) {
        cursor = (u8 *)HOST(state->cursor);
        cursor += 4;

        object = arena_allocate_counted_list0(1, 0x44);
        if (object == 0) {
            debug_print_compiled_out(script_cmd_change_parts_message1);
        }
        state->object = GUEST(object);

        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        identifier = (u16)value;
        object->identifier = identifier;

        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        object->value_1C = value;

        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        object->value_20 = value;

        state->cursor = GUEST(cursor);
        object->state = 0;
        script_command_post_object(state, 6, object->identifier, 0x0E, /* type 6, tag 0x0E */
                    field_script_state.next_id, object);
    }

    if (flag_bits & 2) {
        object = (ScriptCmdChangePartsObject *)HOST(state->object);
        if (state->handle == 0) {
            state->handle = field_message_post(state->handle_arg0, state->handle_arg1,
                                        state->handle_arg2, state->handle_arg3);
            state->retry_count++;
            if (state->retry_count == 5) { /* logs once at the fifth failed post, keeps retrying */
                debug_print_compiled_out(script_cmd_change_parts_message2);
            }
        } else if (object->state == 2) { /* receiver finished: record is removed */
            return 0;
        }
    }

    if (flag_bits & 8) {
        return 1;
    }
    return 1;
}

/* --- 0x80208C08: script command TextChange, tag 0x10: post an object with an identifier and a slot and wait for it --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout (field_script_runtime_init allocates 0x180 of
 * them in 0x4E00 bytes), so its cursor at +0x1C, the posted object word at +0x2C and
 * the object at +0x30 are guest addresses (guest.h), as in script_command_parse's override;
 * the decomp casts the u32 cursor to a pointer, which truncates a host address. The
 * post result at +0x08 is field_message_post's 0/1 answer, and the four post words
 * +0x20..+0x2C go to field_message_post as the u32 words it takes, so the message queue
 * receives the object's guest address.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it reads an identifier and a slot (the lbl_8034C1E0 sentinel
 * float means 0x7FFFFFFF, otherwise an expression, script_eval_expression), allocates a
 * 0x44-byte object (arena_allocate_counted_list0) holding them, posts it as type 6 tag 0x10
 * (script_command_post_object) and stores the cursor. On a tick (flag 2) it retries the post while +0x08 is 0,
 * logging at the fifth try, and returns 0 once the object's state is 2.
 * Otherwise it returns 1.
 */

/*
 * Script command handler (descriptor script_opcode_table[0x64], flags 0): message 1 = parse
 * (script_command_parse), 2 = per-tick update (field_script_runtime_tick), 8 = destruct gate.
 * "TextChange": posts a type-6 message (tag 0x10) for a new 0x44-byte object, retries
 * the post each tick while unhandled, and finishes at object state 2.
 */
s32 script_cmd_text_change(u32 flags, ScriptCmdQueueType6Tag27State *state)
{
    u8 *cursor;
    s32 slot;
    ScriptCmdPostObjectTag11Object *object;
    s32 value;
    u16 identifier;
    u16 flag_bits;

    flag_bits = flags;

    if (flags & 1) {
        cursor = (u8 *)HOST(state->cursor) + 4;

        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        identifier = (u16)value;

        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            slot = 0x7FFFFFFF;
        } else {
            slot = ppc_fctiwz(script_eval_expression(&cursor));
        }

        object = arena_allocate_counted_list0(1, 0x44);
        if (object == 0) {
            debug_print_compiled_out(script_cmd_text_change_message1);
        }
        state->object = GUEST(object);
        object->state = 0;
        object->identifier = (u16)identifier;
        object->slot = slot;
        script_command_post_object(state, 6, object->identifier, 0x10, /* type 6, tag 0x10 */
                    field_script_state.next_id, object);
        state->cursor = GUEST(cursor);
    }

    if (flag_bits & 2) {
        object = (ScriptCmdPostObjectTag11Object *)HOST(state->object);
        if (state->handle == 0) {
            state->handle = field_message_post(state->handle_arg0, state->handle_arg1,
                                        state->handle_arg2, state->handle_arg3);
            state->retry_count++;
            if (state->retry_count == 5) { /* logs once at the fifth failed post, keeps retrying */
                debug_print_compiled_out(script_cmd_text_change_message2);
            }
        } else if (object->state == 2) { /* receiver finished: record is removed */
            return 0;
        }
    }

    if (flag_bits & 8) {
        return 1;
    }
    return 1;
}

/* --- 0x80208D9C: script command CWait, tag 0x1C: post an object with an identifier and a slot and wait for it --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout (field_script_runtime_init allocates 0x180 of
 * them in 0x4E00 bytes), so its cursor at +0x1C, the posted object word at +0x2C and
 * the object at +0x30 are guest addresses (guest.h), as in script_command_parse's override;
 * the decomp casts the u32 cursor to a pointer, which truncates a host address. The
 * post result at +0x08 is field_message_post's 0/1 answer, and the four post words
 * +0x20..+0x2C go to field_message_post as the u32 words it takes, so the message queue
 * receives the object's guest address.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it reads an identifier and a slot (the lbl_8034C1E0 sentinel
 * float means 0x7FFFFFFF, otherwise an expression, script_eval_expression), allocates a
 * 0x44-byte object (arena_allocate_counted_list0) holding them, posts it as type 6 tag 0x1C
 * (script_command_post_object) and stores the cursor. On a tick (flag 2) it retries the post while +0x08 is 0,
 * logging at the fifth try, and returns 0 once the object's state is 2.
 * Otherwise it returns 1.
 */

/*
 * Script command handler (descriptor script_opcode_table[0x75], flags 0): message 1 = parse
 * (script_command_parse), 2 = per-tick update (field_script_runtime_tick), 8 = destruct gate.
 * "CWait": posts a type-6 message (tag 0x1C) for a new 0x44-byte object, retries
 * the post each tick while unhandled, and finishes at object state 2.
 */
s32 script_cmd_cwait(u32 flags, ScriptCmdQueueType6Tag27State *state)
{
    u8 *cursor;
    s32 slot;
    ScriptCmdPostObjectTag11Object *object;
    s32 value;
    u16 identifier;
    u16 flag_bits;

    flag_bits = flags;

    if (flags & 1) {
        cursor = (u8 *)HOST(state->cursor) + 4;

        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        identifier = (u16)value;

        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            slot = 0x7FFFFFFF;
        } else {
            slot = ppc_fctiwz(script_eval_expression(&cursor));
        }

        object = arena_allocate_counted_list0(1, 0x44);
        if (object == 0) {
            debug_print_compiled_out(script_cmd_cwait_message1);
        }
        state->object = GUEST(object);
        object->state = 0;
        object->identifier = (u16)identifier;
        object->slot = slot;
        script_command_post_object(state, 6, object->identifier, 0x1C, /* type 6, tag 0x1C */
                    field_script_state.next_id, object);
        state->cursor = GUEST(cursor);
    }

    if (flag_bits & 2) {
        object = (ScriptCmdPostObjectTag11Object *)HOST(state->object);
        if (state->handle == 0) {
            state->handle = field_message_post(state->handle_arg0, state->handle_arg1,
                                        state->handle_arg2, state->handle_arg3);
            state->retry_count++;
            if (state->retry_count == 5) { /* logs once at the fifth failed post, keeps retrying */
                debug_print_compiled_out(script_cmd_cwait_message2);
            }
        } else if (object->state == 2) { /* receiver finished: record is removed */
            return 0;
        }
    }

    if (flag_bits & 8) {
        return 1;
    }
    return 1;
}

/* --- 0x80208F30: post a tag 0x1E create request for every active script slot --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout (field_script_runtime_init
 * allocates 0x180 of them in 0x4E00 bytes), so its linked object at +0x0C and its
 * cursor at +0x1C are guest addresses (guest.h), as in script_command_parse's override. A
 * guest address cannot name the stack, so the command words are built in the
 * template script_create_command_template itself (a retail-image label, so its guest address is its
 * retail address) instead of in a stack copy: only this unit uses the template, it
 * rewrites words 0, 1 and 3 before every use and never writes words 2 and 4, so
 * script_cmd_create_objects_tag1e reads the same five words as in retail.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * For each active entry of the 0x100-slot table at field_script_state+0x18, it fills the
 * command (the caller's first word, the second word and the slot index as
 * 0x08000000 immediates), points a local record's cursor at it, sets +0x30 to 0 and
 * +0x18 to the first word and parses it with script_cmd_create_objects_tag1e (message 1); a parse that
 * answers 1 is activated and inserted (script_task_record_insert).
 */

/*
 * script_create_objects_tag1e_all_slots: post a tag 0x1E create request for every active script slot.
 *
 * Game: builds the command for each active entry of the 256 script object slots (field_script_state
 *   +0x18) and runs it through script_cmd_create_objects_tag1e, inserting the records that parse.
 * In: command (the command word), operand (its second operand).
 * Out: none.
 * Side effects: writes the command template (script_create_command_template or script_print_command_template) and inserts script task
 *   records.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void script_create_objects_tag1e_all_slots(u32 command, u32 operand)
{
    ResourceSlotsPostCreateRecord record;
    ResourceSlotsPostCreateInput *input;
    s32 index;

    for (index = 0; index < 0x100; index++) {
        if ((*(ResourceSlotsPostCreateGlobal *)&field_script_state).entries[index].active != 0) {
            /* Retail copies the template to the stack; see the header. */
            input = &script_create_command_template;
            record.cursor_1C = GUEST(input);
            input->field_00 = command;
            input->field_04 = operand + 0x08000000;
            input->field_0C = index + 0x08000000;

            record.field_30 = 0;
            record.field_18 = command;
            if (((s16 (*)(u32, ResourceSlotsPostCreateRecord *))script_cmd_create_objects_tag1e)(1, &record) == 1) {
                record.active = 1;
                record.field_10 = 0;
                record.field_08 = 0;
                script_task_record_insert(&record);
            }
        }
    }
}

/* --- 0x80209028: script command, tag 0x1E: create objects for a list of identifiers and wait for their posts --- */

/*
 * Departure from the decomp: the task record keeps its
 * retail 0x34-byte layout (field_script_runtime_init allocates 0x180 of them in 0x4E00 bytes), so
 * its cursor at +0x1C, the posted object word at +0x2C and the object at +0x30 are
 * guest addresses (guest.h), as in script_command_parse's override. The post result at +0x08
 * is field_message_post's 0/1 answer, and the four post words +0x20..+0x2C go to
 * field_message_post as the u32 words it takes, so the message queue receives the object's
 * guest address.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it reads a first identifier word and a value (the lbl_8034C1E0
 * sentinel float means 0x7FFFFFFF, otherwise an expression, script_eval_expression), then a
 * count. A count of 0x10000 hands both to script_create_objects_tag1e_all_slots and returns 0. Otherwise, for
 * each identifier it allocates a 0x44-byte object (arena_allocate_counted_list0), stores identifier
 * and value, posts it as type 6 tag 0x1E (script_command_post_object) and inserts the record
 * (script_task_record_insert); it stores the final cursor and returns 0. On a tick (flag 2) it
 * retries the post while +0x08 is 0, logging at the fifth try, and returns 0 once
 * the object's state is 2. Otherwise it returns 1.
 */

s32 script_cmd_create_objects_tag1e(u32 flags, ScriptCmdCreateObjectsTag0fState *state)
{
    s32 value;
    u16 flag_bits;
    ScriptCmdCreateObjectsTag0fInput *input;
    u8 *cursor;
    u8 *values;
    ScriptCmdCreateObjectsTag0fObject *object;
    u32 first_identifier;
    u32 count;
    s32 identifier;
    s32 index;

    flag_bits = flags;

    if (flags & 1) {
        input = (ScriptCmdCreateObjectsTag0fInput *)HOST(state->cursor);
        cursor = (u8 *)input;
        cursor += 4;
        first_identifier = input->first_identifier;

        if (3.4028235e38f == input->value) {
            cursor += 4;
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }

        values = cursor;
        cursor += 4;
        count = *(u32 *)values;

        if (count == 0x10000) {
            script_create_objects_tag1e_all_slots(first_identifier, value);
            return 0;
        }

        for (index = 0; index < count; index++) {
            object = arena_allocate_counted_list0(1, 0x44);
            if (object == 0) {
                debug_print_compiled_out(script_cmd_create_objects_tag1e_message1, index);
            }
            state->object = GUEST(object);
            object->state = 0;

            if (3.4028235e38f == *(f32 *)cursor) {
                cursor += 4;
                identifier = 0x7FFFFFFF;
            } else {
                identifier = ppc_fctiwz(script_eval_expression(&cursor));
            }
            object->identifier = (u16)identifier;
            object->value = value;
            script_command_post_object(state, 6, object->identifier, 0x1E,
                        field_script_state.next_id, object);

            state->active = 1;
            state->retry_count = 0;
            script_task_record_insert(state);
        }

        state->cursor = GUEST(cursor);
        return 0;
    }

    if (flag_bits & 2) {
        object = (ScriptCmdCreateObjectsTag0fObject *)HOST(state->object);
        if (state->handle == 0) {
            state->handle = field_message_post(state->handle_arg0,
                                        state->handle_arg1,
                                        state->handle_arg2,
                                        state->handle_arg3);
            state->retry_count++;
            if (state->retry_count == 5) {
                debug_print_compiled_out(script_cmd_create_objects_tag1e_message2);
            }
        } else if (object->state == 2) {
            return 0;
        }
    }

    if (flag_bits & 8) {
        return 1;
    }
    return 1;
}

/* --- 0x80209238: post a tag 0x1D create request for every active script slot --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout (field_script_runtime_init
 * allocates 0x180 of them in 0x4E00 bytes), so its linked object at +0x0C and its
 * cursor at +0x1C are guest addresses (guest.h), as in script_command_parse's override. A
 * guest address cannot name the stack, so the command words are built in the
 * template script_print_command_template itself (a retail-image label, so its guest address is its
 * retail address) instead of in a stack copy: only this unit uses the template, it
 * rewrites words 0, 1 and 3 before every use and never writes words 2 and 4, so
 * script_cmd_create_objects_tag1d reads the same five words as in retail.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * For each active entry of the 0x100-slot table at field_script_state+0x18, it fills the
 * command (the caller's first word, the second word and the slot index as
 * 0x08000000 immediates), points a local record's cursor at it, sets +0x30 to 0 and
 * +0x18 to the first word and parses it with script_cmd_create_objects_tag1d (message 1); a parse that
 * answers 1 is activated and inserted (script_task_record_insert).
 */

/*
 * script_create_objects_tag1d_all_slots: post a tag 0x1D create request for every active script slot.
 *
 * Game: builds the command for each active entry of the 256 script object slots (field_script_state
 *   +0x18) and runs it through script_cmd_create_objects_tag1d, inserting the records that parse.
 * In: command (the command word), operand (its second operand).
 * Out: none.
 * Side effects: writes the command template (script_create_command_template or script_print_command_template) and inserts script task
 *   records.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void script_create_objects_tag1d_all_slots(u32 command, u32 operand)
{
    ResourceSlotsPostCreateRecord record;
    ResourceSlotsPostCreateInput *input;
    s32 index;

    for (index = 0; index < 0x100; index++) {
        if ((*(ResourceSlotsPostCreateGlobal *)&field_script_state).entries[index].active != 0) {
            /* Retail copies the template to the stack; see the header. */
            input = &script_print_command_template;
            record.cursor_1C = GUEST(input);
            input->field_00 = command;
            input->field_04 = operand + 0x08000000;
            input->field_0C = index + 0x08000000;

            record.field_30 = 0;
            record.field_18 = command;
            if (((s16 (*)(u32, ResourceSlotsPostCreateRecord *))script_cmd_create_objects_tag1d)(1, &record) == 1) {
                record.active = 1;
                record.field_10 = 0;
                record.field_08 = 0;
                script_task_record_insert(&record);
            }
        }
    }
}

/* --- 0x80209330: script command, tag 0x1D: create objects for a list of identifiers and wait for their posts --- */

/*
 * Departure from the decomp: the task record keeps its
 * retail 0x34-byte layout (field_script_runtime_init allocates 0x180 of them in 0x4E00 bytes), so
 * its linked object at +0x0C, its cursor at +0x1C, the posted object word at +0x2C
 * and the object at +0x30 are guest addresses (guest.h), as in script_command_parse's
 * override. The post result at +0x08 is field_message_post's 0/1 answer, and the four post
 * words +0x20..+0x2C go to field_message_post as the u32 words it takes, so the message
 * queue receives the object's guest address.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it reads a first word and a value (the lbl_8034C1E0 sentinel
 * float means 0x7FFFFFFF, otherwise an expression, script_eval_expression), then a count. A
 * count of 0x10000 hands both to script_create_objects_tag1d_all_slots and returns 0. Otherwise, for each
 * identifier it allocates a 0x44-byte object (arena_allocate_counted_list0), stores identifier and
 * value, posts it as type 6 tag 0x1D (script_command_post_object) and inserts the record
 * (script_task_record_insert); it stores the final cursor and returns 0. On a tick (flag 2) it
 * retries the post while +0x08 is 0, logging at the fifth try, and returns 0 once the
 * object's state is 2 (checked even right after a retry). Otherwise it returns 1.
 */

s32 script_cmd_create_objects_tag1d(u32 flags, ScriptCmdCreateObjectsTag1dRecord *record)
{
    u16 flag_bits;
    s32 value;
    ScriptCmdCreateObjectsTag1dInput *input;
    u8 *cursor;
    u8 *values;
    ScriptCmdCreateObjectsTag1dObject *object;
    u32 first;
    u32 count;
    s32 identifier;
    s32 index;

    flag_bits = flags;

    if (flags & 1) {
        input = (ScriptCmdCreateObjectsTag1dInput *)HOST(record->cursor_1C);
        cursor = (u8 *)input;
        cursor += 4;
        first = input->field_00;
        if (3.4028235e38f == input->field_04) {
            cursor += 4;
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        values = cursor;
        cursor += 4;
        count = *(u32 *)values;
        if (count == 0x10000) {
            script_create_objects_tag1d_all_slots(first, value);
            return 0;
        }

        for (index = 0; index < count; index++) {
            object = arena_allocate_counted_list0(1, 0x44);
            if (object == 0) {
                debug_print_compiled_out(script_cmd_create_objects_tag1d_message1, index);
            }
            record->object = GUEST(object);
            object->state = 0;
            if (3.4028235e38f == *(f32 *)cursor) {
                cursor += 4;
                identifier = 0x7FFFFFFF;
            } else {
                identifier = ppc_fctiwz(script_eval_expression(&cursor));
            }
            object->identifier = (u16)identifier;
            object->field_1C = value;
            script_command_post_object(record, 6, object->identifier, 0x1D,
                        field_script_state.next_id, object);
            record->active = 1;
            record->field_10 = 0;
            script_task_record_insert(record);
        }
        record->cursor_1C = GUEST(cursor);
        return 0;
    }

    if (flag_bits & 2) {
        object = (ScriptCmdCreateObjectsTag1dObject *)HOST(record->object);
        if (record->field_08 == 0) {
            record->field_08 = field_message_post(record->handle_arg0,
                                           record->handle_arg1,
                                           record->handle_arg2,
                                           record->handle_arg3);
            record->field_10++;
            if (record->field_10 == 5) {
                debug_print_compiled_out(script_cmd_create_objects_tag1d_message2);
            }
        }
        if (object->state == 2) {
            return 0;
        }
    }

    if (flag_bits & 8) {
        return 1;
    }
    return 1;
}

/* --- 0x80209548: script command, tag 0x22: post an object with an identifier, integers and floats and wait for it --- */

/*
 * Departure from the decomp: the task record keeps
 * its retail 0x34-byte layout (field_script_runtime_init allocates 0x180 of them in 0x4E00 bytes),
 * so its cursor at +0x1C, the posted object word at +0x2C and the object at +0x30 are
 * guest addresses (guest.h), as in script_command_parse's override; the decomp casts the u32
 * cursor to a pointer, which truncates a host address. The post result at +0x08 is
 * field_message_post's 0/1 answer, and the four post words +0x20..+0x2C go to field_message_post as
 * the u32 words it takes, so the message queue receives the object's guest address.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it allocates a 0x44-byte object (arena_allocate_counted_list0) and reads into it
 * an identifier, an integer, three floats and two more integers (the lbl_8034C1E0
 * sentinel float means 0x7FFFFFFF, otherwise an expression, script_eval_expression), stores the
 * cursor, turns a sentinel first or fifth value into 0 and posts it as type 6 tag
 * 0x22 (script_command_post_object). On a tick (flag 2) it retries the post while +0x08 is 0,
 * logging at the fifth try, and returns 0 once the object's state is 2. Otherwise it
 * returns 1.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

s32 script_cmd_post_object_tag22(int flags_wide, ScriptCmdQueueType6Tag27State *state)
{
    u16 flags = (u16)flags_wide; /* skies: narrowed on entry, as on PowerPC */
    u8 *cursor;
    ScriptCmdPostObjectTag22Object *object;
    s32 value;
    u16 flag_bits;

    flag_bits = flags;

    if (flag_bits & 1) {
        cursor = (u8 *)HOST(state->cursor) + 4;
        object = arena_allocate_counted_list0(1, 0x44);
        if (object == 0) {
            debug_print_compiled_out(script_cmd_post_object_tag22_message1);
        }
        state->object = GUEST(object);

        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        object->identifier = (u16)value;

        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        object->first_value = value;
        object->second_value = script_eval_expression(&cursor);
        object->third_value = script_eval_expression(&cursor);
        object->fourth_value = script_eval_expression(&cursor);
        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        object->fifth_value = value;
        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        object->sixth_value = value;
        state->cursor = GUEST(cursor);
        if (object->fifth_value == 0x7FFFFFFF) {
            object->fifth_value = 0;
        }
        if (object->first_value == 0x7FFFFFFF) {
            object->first_value = 0;
        }
        object->state = 0;
        script_command_post_object(state, 6, object->identifier, 0x22,
                    field_script_state.next_id, object);
    }

    if (flag_bits & 2) {
        object = (ScriptCmdPostObjectTag22Object *)HOST(state->object);
        if (state->handle == 0) {
            state->handle = field_message_post(state->handle_arg0, state->handle_arg1,
                                        state->handle_arg2, state->handle_arg3);
            state->retry_count++;
            if (state->retry_count == 5) {
                debug_print_compiled_out(script_cmd_post_object_tag22_message2);
            }
        } else if (object->state == 2) {
            return 0;
        }
    }

    if (flag_bits & 8) {
        return 1;
    }
    return 1;
}

/* --- 0x802097C0: script command, tag 0x2A: post an object with an identifier, an integer and a float and wait for it --- */

/*
 * Departure from the decomp: the task record keeps
 * its retail 0x34-byte layout (field_script_runtime_init allocates 0x180 of them in 0x4E00 bytes),
 * so its cursor at +0x1C, the posted object word at +0x2C and the object at +0x30
 * are guest addresses (guest.h), as in script_command_parse's override; the decomp casts the
 * u32 cursor to a pointer, which truncates a host address. The post result at +0x08
 * is field_message_post's 0/1 answer, and the four post words +0x20..+0x2C go to
 * field_message_post as the u32 words it takes, so the message queue receives the object's
 * guest address.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it allocates a 0x44-byte object (arena_allocate_counted_list0), reads an
 * identifier, an integer (the lbl_8034C1E0 sentinel float means 0x7FFFFFFF,
 * otherwise an expression, script_eval_expression) and a float into it, posts it as type 6 tag
 * 0x2A (script_command_post_object) and stores the cursor. On a tick (flag 2) it retries the post
 * while +0x08 is 0, logging at the fifth try, and returns 0 once the object's state
 * is 2. Otherwise it returns 1.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

s32 script_cmd_post_object_tag2a(int flags_wide, ScriptCmdQueueType6Tag27State *state)
{
    u16 flags = (u16)flags_wide; /* skies: narrowed on entry, as on PowerPC */
    u8 *cursor;
    ScriptCmdPostObjectTag2aObject *object;
    s32 value;
    u16 flag_bits;

    flag_bits = flags;

    if (flag_bits & 1) {
        cursor = (u8 *)HOST(state->cursor);
        object = arena_allocate_counted_list0(1, 0x44);
        if (object == 0) {
            debug_print_compiled_out(script_cmd_post_object_tag2a_message1);
        }
        state->object = GUEST(object);

        cursor += 4;
        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        object->identifier = (u16)value;

        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        object->first_value = value;
        object->second_value = script_eval_expression(&cursor);
        object->state = 0;
        script_command_post_object(state, 6, object->identifier, 0x2A,
                    field_script_state.next_id, object);
        state->cursor = GUEST(cursor);
    }

    if (flag_bits & 2) {
        object = (ScriptCmdPostObjectTag2aObject *)HOST(state->object);
        if (state->handle == 0) {
            state->handle = field_message_post(state->handle_arg0, state->handle_arg1,
                                        state->handle_arg2, state->handle_arg3);
            state->retry_count++;
            if (state->retry_count == 5) {
                debug_print_compiled_out(script_cmd_post_object_tag2a_message2);
            }
        } else if (object->state == 2) {
            return 0;
        }
    }

    if (flag_bits & 8) {
        return 1;
    }
    return 1;
}

/* --- 0x80209974: script command, tag 0x29: post an object with two identifiers, three floats and a count and wait for it --- */

/*
 * Departure from the decomp: the task record
 * keeps its retail 0x34-byte layout (field_script_runtime_init allocates 0x180 of them in 0x4E00
 * bytes), so its cursor at +0x1C, the posted object word at +0x2C and the object at
 * +0x30 are guest addresses (guest.h), as in script_command_parse's override; the decomp
 * casts the u32 cursor to a pointer, which truncates a host address. The post result
 * at +0x08 is field_message_post's 0/1 answer, and the four post words +0x20..+0x2C go to
 * field_message_post as the u32 words it takes, so the message queue receives the object's
 * guest address.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it allocates a 0x44-byte object (arena_allocate_counted_list0), reads two
 * identifiers (the lbl_8034C1E0 sentinel float means 0x7FFFFFFF, otherwise an
 * expression, script_eval_expression), three floats and a final integer into it, stores the
 * cursor, turns a sentinel final value into 1 and posts it as type 6 tag 0x29
 * (script_command_post_object). On a tick (flag 2) it retries the post while +0x08 is 0, logging at
 * the fifth try, and returns 0 once the object's state is 2. Otherwise it returns 1.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

s32 script_cmd_post_object_tag29(int flags_wide, ScriptCmdQueueType6Tag27State *state)
{
    u16 flags = (u16)flags_wide; /* skies: narrowed on entry, as on PowerPC */
    u8 *cursor;
    ScriptCmdPostObjectTag29Object *object;
    s32 value;
    u16 flag_bits;

    flag_bits = flags;

    if (flags & 1) {
        cursor = (u8 *)HOST(state->cursor) + 4;
        object = arena_allocate_counted_list0(1, 0x44);
        if (object == 0) {
            debug_print_compiled_out(script_cmd_post_object_tag29_message1);
        }
        state->object = GUEST(object);

        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        object->identifier = (u16)value;

        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        object->secondary_identifier = (u16)value;
        object->first_value = script_eval_expression(&cursor);
        object->second_value = script_eval_expression(&cursor);
        object->third_value = script_eval_expression(&cursor);
        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        object->final_value = value;
        state->cursor = GUEST(cursor);
        if (object->final_value == 0x7FFFFFFF) {
            object->final_value = 1;
        }
        object->state = 0;
        script_command_post_object(state, 6, object->identifier, 0x29,
                    field_script_state.next_id, object);
    }

    if (flag_bits & 2) {
        object = (ScriptCmdPostObjectTag29Object *)HOST(state->object);
        if (state->handle == 0) {
            state->handle = field_message_post(state->handle_arg0, state->handle_arg1,
                                        state->handle_arg2, state->handle_arg3);
            state->retry_count++;
            if (state->retry_count == 5) {
                debug_print_compiled_out(script_cmd_post_object_tag29_message2);
            }
        } else if (object->state == 2) {
            return 0;
        }
    }

    if (flag_bits & 8) {
        return 1;
    }
    return 1;
}

/* --- 0x80209B94: script command, tag 0x23: post an object with an identifier, three floats and a count and wait for it --- */

/*
 * Departure from the decomp: the task record
 * keeps its retail 0x34-byte layout (field_script_runtime_init allocates 0x180 of them in 0x4E00
 * bytes), so its cursor at +0x1C, the posted object word at +0x2C and the object at
 * +0x30 are guest addresses (guest.h), as in script_command_parse's override; the decomp
 * casts the u32 cursor to a pointer, which truncates a host address. The post result
 * at +0x08 is field_message_post's 0/1 answer, and the four post words +0x20..+0x2C go to
 * field_message_post as the u32 words it takes, so the message queue receives the object's
 * guest address.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it allocates a 0x44-byte object (arena_allocate_counted_list0), reads an
 * identifier (the lbl_8034C1E0 sentinel float means 0x7FFFFFFF, otherwise an
 * expression, script_eval_expression), three floats and a final integer into it, stores the
 * cursor, turns a sentinel final value into 1 and posts it as type 6 tag 0x23
 * (script_command_post_object). On a tick (flag 2) it retries the post while +0x08 is 0, logging at
 * the fifth try, and returns 0 once the object's state is 2. Otherwise it returns 1.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

s32 script_cmd_post_object_tag23(int flags_wide, ScriptCmdQueueType6Tag27State *state)
{
    u16 flags = (u16)flags_wide; /* skies: narrowed on entry, as on PowerPC */
    u8 *cursor;
    ScriptCmdPostObjectTag23Object *object;
    s32 value;
    u16 flag_bits;

    flag_bits = flags;

    if (flags & 1) {
        cursor = (u8 *)HOST(state->cursor) + 4;
        object = arena_allocate_counted_list0(1, 0x44);
        if (object == 0) {
            debug_print_compiled_out(script_cmd_post_object_tag23_message1);
        }
        state->object = GUEST(object);

        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        object->identifier = (u16)value;
        object->first_value = script_eval_expression(&cursor);
        object->second_value = script_eval_expression(&cursor);
        object->third_value = script_eval_expression(&cursor);
        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        object->final_value = value;
        state->cursor = GUEST(cursor);
        if (object->final_value == 0x7FFFFFFF) {
            object->final_value = 1;
        }
        object->state = 0;
        script_command_post_object(state, 6, object->identifier, 0x23,
                    field_script_state.next_id, object);
    }

    if (flag_bits & 2) {
        object = (ScriptCmdPostObjectTag23Object *)HOST(state->object);
        if (state->handle == 0) {
            state->handle = field_message_post(state->handle_arg0, state->handle_arg1,
                                        state->handle_arg2, state->handle_arg3);
            state->retry_count++;
            if (state->retry_count == 5) {
                debug_print_compiled_out(script_cmd_post_object_tag23_message2);
            }
        } else if (object->state == 2) {
            return 0;
        }
    }

    if (flag_bits & 8) {
        return 1;
    }
    return 1;
}

/* --- 0x80209D74: script command, tag 0x2C: post an object for an identifier and wait for it --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte
 * layout (field_script_runtime_init allocates 0x180 of them in 0x4E00 bytes), so its cursor at
 * +0x1C, the posted object word at +0x2C and the object at +0x30 are guest addresses
 * (guest.h), as in script_command_parse's override; the decomp casts the u32 cursor to a
 * pointer, which truncates a host address. The post result at +0x08 is field_message_post's
 * 0/1 answer, and the four post words +0x20..+0x2C go to field_message_post as the u32
 * words it takes, so the message queue receives the object's guest address.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it allocates a 0x44-byte object (arena_allocate_counted_list0), reads an
 * identifier (the lbl_8034C1E0 sentinel float means 0x7FFFFFFF, otherwise an
 * expression, script_eval_expression) into it, stores the cursor and posts it as type 6 tag
 * 0x2C (script_command_post_object). On a tick (flag 2) it retries the post while +0x08 is 0,
 * logging at the fifth try, and returns 0 once the object's state is 2. Otherwise it
 * returns 1.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

s32 script_cmd_post_object_tag2c(int flags_wide, ScriptCmdQueueType6Tag27State *state)
{
    u16 flags = (u16)flags_wide; /* skies: narrowed on entry, as on PowerPC */
    u8 *cursor;
    ScriptCmdPostObjectTag11Object *object;
    s32 value;
    u16 flag_bits;

    flag_bits = flags;

    if (flags & 1) {
        cursor = (u8 *)HOST(state->cursor) + 4;
        object = arena_allocate_counted_list0(1, 0x44);
        if (object == 0) {
            debug_print_compiled_out(script_cmd_post_object_tag2c_message1);
        }
        state->object = GUEST(object);

        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        object->identifier = (u16)value;
        state->cursor = GUEST(cursor);
        object->state = 0;
        script_command_post_object(state, 6, object->identifier, 0x2C,
                    field_script_state.next_id, object);
    }

    if (flag_bits & 2) {
        object = (ScriptCmdPostObjectTag11Object *)HOST(state->object);
        if (state->handle == 0) {
            state->handle = field_message_post(state->handle_arg0, state->handle_arg1,
                                        state->handle_arg2, state->handle_arg3);
            state->retry_count++;
            if (state->retry_count == 5) {
                debug_print_compiled_out(script_cmd_post_object_tag2c_message2);
            }
        } else if (object->state == 2) {
            return 0;
        }
    }

    if (flag_bits & 8) {
        return 1;
    }
    return 1;
}

/* --- 0x80209ED8: script command, tag 0x2B: post an object with an identifier and a float and wait for it --- */

/*
 * Departure from the decomp: the task record keeps its retail
 * 0x34-byte layout (field_script_runtime_init allocates 0x180 of them in 0x4E00 bytes), so its
 * cursor at +0x1C, the posted object word at +0x2C and the object at +0x30 are guest
 * addresses (guest.h), as in script_command_parse's override; the decomp casts the u32 cursor
 * to a pointer, which truncates a host address. The post result at +0x08 is
 * field_message_post's 0/1 answer, and the four post words +0x20..+0x2C go to field_message_post
 * as the u32 words it takes, so the message queue receives the object's guest
 * address.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it allocates a 0x44-byte object (arena_allocate_counted_list0), reads an
 * identifier (the lbl_8034C1E0 sentinel float means 0x7FFFFFFF, otherwise an
 * expression, script_eval_expression) and a float into it, stores the cursor and posts it as
 * type 6 tag 0x2B (script_command_post_object). On a tick (flag 2) it retries the post while +0x08
 * is 0, logging at the fifth try, and returns 0 once the object's state is 2.
 * Otherwise it returns 1.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

s32 script_cmd_post_object_tag2b(int flags_wide, ScriptCmdQueueType6Tag27State *state)
{
    u16 flags = (u16)flags_wide; /* skies: narrowed on entry, as on PowerPC */
    u8 *cursor;
    ScriptCmdPostObjectTag08Object *object;
    s32 value;
    u16 flag_bits;

    flag_bits = flags;

    if (flags & 1) {
        cursor = (u8 *)HOST(state->cursor) + 4;
        object = arena_allocate_counted_list0(1, 0x44);
        if (object == 0) {
            debug_print_compiled_out(script_cmd_post_object_tag23_message1);
        }
        state->object = GUEST(object);

        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        object->identifier = (u16)value;
        object->value = script_eval_expression(&cursor);
        state->cursor = GUEST(cursor);
        object->state = 0;
        script_command_post_object(state, 6, object->identifier, 0x2B,
                    field_script_state.next_id, object);
    }

    if (flag_bits & 2) {
        object = (ScriptCmdPostObjectTag08Object *)HOST(state->object);
        if (state->handle == 0) {
            state->handle = field_message_post(state->handle_arg0, state->handle_arg1,
                                        state->handle_arg2, state->handle_arg3);
            state->retry_count++;
            if (state->retry_count == 5) {
                debug_print_compiled_out(script_cmd_post_object_tag2b_message);
            }
        } else if (object->state == 2) {
            return 0;
        }
    }

    if (flag_bits & 8) {
        return 1;
    }
    return 1;
}

/* --- 0x8020A048: script command: pass an integer and four floats to route_command_publish_kind1 --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout
 * (field_script_runtime_init allocates 0x180 of them in 0x4E00 bytes), so its cursor at +0x1C is a
 * guest address (guest.h), as in script_command_parse's override; the decomp's `u8 *` member
 * would move to +0x20 on a 64-bit host.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it reads an integer after the opcode word (the lbl_8034C1E0
 * sentinel float means 0x7FFFFFFF, otherwise an expression, script_eval_expression) and four
 * floats, passes them to route_command_publish_kind1 and stores the cursor. It returns 1 when flag
 * bit 3 is set, otherwise 0.
 */

s16 script_cmd_route_command_kind1(u32 flags, ParserState *state) {
    s32 value;
    f32 first;
    f32 second;
    f32 third;
    f32 fourth;
    u16 masked_flags = flags;
    u8 *cursor = (u8 *)HOST(state->cursor_1C);

    if ((flags & 1) != 0) {
        cursor += 4;
        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        first = script_eval_expression(&cursor);
        second = script_eval_expression(&cursor);
        third = script_eval_expression(&cursor);
        fourth = script_eval_expression(&cursor);
        route_command_publish_kind1(value, first, second, third, fourth);
        state->cursor_1C = GUEST(cursor);
    }

    if ((masked_flags & 8) != 0) {
        return 1;
    }
    return 0;
}

/* --- 0x8020A168: script command: pass an integer and six floats to route_command_publish_kind2 --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout
 * (field_script_runtime_init allocates 0x180 of them in 0x4E00 bytes), so its cursor at +0x1C is a
 * guest address (guest.h), as in script_command_parse's override; the decomp's `u8 *` member
 * would move to +0x20 on a 64-bit host.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it reads an integer after the opcode word (the lbl_8034C1E0
 * sentinel float means 0x7FFFFFFF, otherwise an expression, script_eval_expression) and six
 * floats, passes them to route_command_publish_kind2 and stores the cursor. It returns 1 when flag
 * bit 3 is set, otherwise 0.
 */

s16 script_cmd_route_command_kind2(u32 flags, ParserState *state) {
    s32 value;
    f32 first;
    f32 second;
    f32 third;
    f32 fourth;
    f32 fifth;
    f32 sixth;
    u16 masked_flags = flags;
    u8 *cursor = (u8 *)HOST(state->cursor_1C);

    if ((flags & 1) != 0) {
        cursor += 4;
        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        first = script_eval_expression(&cursor);
        second = script_eval_expression(&cursor);
        third = script_eval_expression(&cursor);
        fourth = script_eval_expression(&cursor);
        fifth = script_eval_expression(&cursor);
        sixth = script_eval_expression(&cursor);
        route_command_publish_kind2(value, first, second, third, fourth, fifth, sixth);
        state->cursor_1C = GUEST(cursor);
    }

    if ((masked_flags & 8) != 0) {
        return 1;
    }
    return 0;
}

/* --- 0x8020A2C8: script command: set script variable 12 from a query --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout (field_script_runtime_init
 * allocates 0x180 of them in 0x4E00 bytes), so its cursor at +0x1C is a guest
 * address (guest.h), as in script_command_parse's override; the decomp's `u8 *` member would
 * move to +0x20 on a 64-bit host.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it steps the cursor past the opcode word and stores
 * player_action_class's answer (0 for -1) at field_script_state+0x1574. It returns 1 when flag bit
 * 3 is set, otherwise 0.
 */

/*
 * script_cmd_variable12_from_query: script command: set script variable 12 from a query.
 *
 * Game: stores what player_action_class answers (0 for -1) in script variable 12 (field_script_state +0x1574).
 * In: flags (the message: 1 parse, 2 tick, 8 end), state (the script task record; its cursor at
 *   +0x1C).
 * Out: the handler's answer to the message (field_script_runtime_tick reads it: 0 lets the script
 *   go on).
 * Side effects: writes the variable. Steps the cursor past the command.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s16 script_cmd_variable12_from_query(u32 flags, ScriptCmdVariable12FromQueryParserState *state) {
    u16 narrowed_flags = flags;
    u8 *cursor = (u8 *)HOST(state->cursor_1c);

    if ((narrowed_flags & 1) != 0) {
        s32 selected;

        state->cursor_1c = GUEST(cursor + 4);
        selected = player_action_class();
        if (selected != -1) {
            (*(FieldScriptState *)&field_script_state).selected_1574 = selected;
        } else {
            (*(FieldScriptState *)&field_script_state).selected_1574 = 0;
        }
    }

    return (narrowed_flags >> 3) & 1;
}

/* --- 0x8020A338: script command: post a message payload and wait for its answer --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout
 * (field_script_runtime_init allocates 0x180 of them in 0x4E00 bytes), so its cursor at +0x1C, the
 * posted block word at +0x2C and the block at +0x30 are guest addresses (guest.h),
 * as in script_command_parse's override; the decomp casts the u32 cursor to a pointer, which
 * truncates a host address. The post result at +0x08 is field_message_post's 0/1 answer,
 * and the four post words +0x20..+0x2C go to field_message_post as the u32 words it takes.
 * The posted block is a 0x10-byte heap allocation that the receiver reads, so its
 * string pointer at +0x0C is a guest address as well (script_cmd_message_offset stores the same
 * word as a u32). The payload offset is added as an s32: retail adds the u32 to a
 * 32-bit address, where a backward offset wraps; on a 64-bit host the zero-extended
 * u32 would move 4 GiB on.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it reads a first value, the payload offset word and a second
 * value (the lbl_8034C1E0 sentinel float means 0x7FFFFFFF, otherwise an expression,
 * script_eval_expression) and stores the cursor. It finds the string framed by the 9/0x1D words
 * at the payload (logging a missing frame), sets the busy word at
 * field_script_state+0x15C8, allocates the block (arena_allocate_counted_list0) with both values and the
 * string, ending the string with "\c" when the second value is not the sentinel,
 * and posts it as type 5 (script_command_post_object_unlinked). On a tick (flag 2) it retries the post while
 * +0x08 is 0, logging at the fifth try; once the block's state is 2 it clears the
 * busy word, stores the first value at field_script_state+0x1568 and returns 0. Flag bit 3
 * clears the busy word and returns 0. Otherwise it returns 1.
 */

s32 script_cmd_message_payload(u32 flags, ScriptCmdMessagePayloadState *state) {
    u8 *cursor;
    ScriptCmdMessagePayloadBlock *block;
    ScriptCmdMessagePayloadParsedValues values;
    u16 flag_bits;
    u8 *payload;
    char *message_base;
    message_base = ((char *)&script_print_command_template);
    flag_bits = (u16)flags;

    if (flags & 1) {
        cursor = (u8 *)HOST(state->cursor_1C) + 4;
        if (3.4028235e38f == *(float *)cursor) {
            cursor += 4;
            values.first = 0x7fffffff;
        } else {
            values.first = ppc_fctiwz(script_eval_expression(&cursor));
        }

        payload = cursor;
        cursor += 4;
        if (3.4028235e38f == *(float *)cursor) {
            cursor += 4;
            values.second = 0x7fffffff;
        } else {
            values.second = ppc_fctiwz(script_eval_expression(&cursor));
        }

        state->cursor_1C = GUEST(cursor);
        payload += (s32)(*(u32 *)payload & ~3U);
        if (*(u32 *)payload == 9) {
            payload += 4;
            while (*(u32 *)payload != 0x1d) {
                payload += 4;
            }
            payload += 4;
        } else {
            debug_print_compiled_out(message_base + 0x828);
        }

        (*(FieldScriptState *)&field_script_state).paused = 1;
        block = arena_allocate_counted_list0(1, 0x10);
        if (block == 0) {
            debug_print_compiled_out(message_base + 0x844);
        }

        state->block_30 = GUEST(block);
        block->field_00 = 0;
        block->value_08 = values.first;
        block->value_04 = values.second;
        if (values.second != 0x7fffffff) {
            u8 *end = payload + strlen(payload);
            end[-2] = 0x5c;
            end[-1] = 0x63;
        }
        block->payload_0C = GUEST(payload);
        skies_event_ask((const char *)payload); /* skies: --trace-events */
        script_command_post_object_unlinked(state, 5, 0, 1, (*(FieldScriptState *)&field_script_state).next_id, block);
    }

    if (flag_bits & 2) {
        block = (ScriptCmdMessagePayloadBlock *)HOST(state->block_30);
        if (state->field_08 == 0) {
            state->field_08 = field_message_post(state->field_20, state->field_24,
                                          state->field_28, state->field_2C);
            state->count_10++;
            if (state->count_10 == 5) {
                debug_print_compiled_out(message_base + 0x860);
            }
        } else if (block->field_00 == 2) {
            (*(FieldScriptState *)&field_script_state).paused = 0;
            (*(FieldScriptState *)&field_script_state).result = block->value_08;
            skies_event_answer(block->value_08); /* skies: --trace-events and the pilot */
            return 0;
        }
    }

    if (flag_bits & 8) {
        (*(FieldScriptState *)&field_script_state).paused = 0;
        return 0;
    }

    return 1;
}

/* --- 0x8020A584: script command: post a message offset and wait for its answer --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout
 * (field_script_runtime_init allocates 0x180 of them in 0x4E00 bytes), so its cursor at +0x1C, the
 * posted block word at +0x2C and the block at +0x30 are guest addresses (guest.h),
 * as in script_command_parse's override; the decomp casts the u32 cursor to a pointer, which
 * truncates a host address. The post result at +0x08 is field_message_post's 0/1 answer,
 * and the four post words +0x20..+0x2C go to field_message_post as the u32 words it takes.
 * The posted block is a 0x10-byte heap allocation that the receiver reads, so its
 * payload word at +0x0C holds a guest address too. The payload offset is added as an
 * s32: retail adds the u32 to a 32-bit address, where a backward offset wraps; on a
 * 64-bit host the zero-extended u32 would move 4 GiB on.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it reads a value (the lbl_8034C1E0 sentinel float means
 * 0x7FFFFFFF, otherwise an expression, script_eval_expression) and an offset word, stores the
 * cursor after it, sets the busy word at field_script_state+0x15C8, allocates the block
 * (arena_allocate_counted_list0) with the value and the address of the offset word plus the offset,
 * and posts it as type 5 (script_command_post_object_unlinked). On a tick (flag 2) it retries the post while
 * +0x08 is 0, logging at the fifth try; once the block's state is 2 it clears the
 * busy word, stores the value at field_script_state+0x1568 and returns 0. Flag bit 3 clears
 * the busy word and returns 0. Otherwise it returns 1.
 */

s32 script_cmd_message_offset(u32 flags, ScriptCmdMessageOffsetState *state) {
    u8 *cursor;
    u8 *record;
    s32 value;
    ScriptCmdMessageOffsetBlock *block;
    u8 *payload;
    u16 flag_bits;

    flag_bits = (u16)flags;

    if (flags & 1) {
        cursor = (u8 *)HOST(state->cursor_1C) + 4;
        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7fffffff;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }

        record = cursor;
        payload = record + (s32)*(u32 *)record;
        cursor = record + 4;
        state->cursor_1C = GUEST(cursor);

        (*(FieldScriptState *)&field_script_state).paused = 1;
        block = arena_allocate_counted_list0(1, 0x10);
        if (block == 0) {
            debug_print_compiled_out(script_cmd_message_offset_message1);
        }

        state->block_30 = GUEST(block);
        block->state_00 = 0;
        block->value_08 = value;
        block->payload_0C = GUEST(payload);
        script_command_post_object_unlinked(state, 5, 0, 1, (*(FieldScriptState *)&field_script_state).next_id, block);
    }

    if (flag_bits & 2) {
        block = (ScriptCmdMessageOffsetBlock *)HOST(state->block_30);
        if (state->field_08 == 0) {
            state->field_08 = field_message_post(state->field_20, state->field_24,
                                          state->field_28, state->field_2C);
            state->count_10++;
            if (state->count_10 == 5) {
                debug_print_compiled_out(script_cmd_message_offset_message2);
            }
        } else if (block->state_00 == 2) {
            (*(FieldScriptState *)&field_script_state).paused = 0;
            (*(FieldScriptState *)&field_script_state).result_u32 = block->value_08;
            return 0;
        }
    }

    if (flag_bits & 8) {
        (*(FieldScriptState *)&field_script_state).paused = 0;
        return 0;
    }

    return 1;
}

/* --- 0x8020A72C: a handler that answers 0 --- */

/*
 * script_handler_stub_zero: a handler that answers 0.
 *
 * Game: an unused entry of a dispatch table.
 * In: none.
 * Out: 0.
 * Side effects: none.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
int script_handler_stub_zero(void) {
    return 0;
}

/* --- 0x8020A734: script opcode 0x90, scptPRINT MES: post a labelled text as a message and wait for it --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout (field_script_runtime_init allocates 0x180 of
 * them in 0x4E00 bytes), so its cursor at +0x1C, the posted block word at +0x2C and
 * the block at +0x30 are guest addresses (guest.h), as in script_command_parse's override;
 * the decomp casts the u32 cursor to a pointer, which truncates a host address. The
 * post result at +0x08 is field_message_post's 0/1 answer, and the four post words
 * +0x20..+0x2C go to field_message_post as the u32 words it takes. The posted block is a
 * 0xC-byte heap allocation that the receiver reads, so its text pointer at +0x08 is
 * a guest address as well; a host pointer would not fit in the block. The text
 * offset is added as an s32: retail adds the u32 to a 32-bit address, where a
 * backward offset wraps; on a 64-bit host the zero-extended u32 would move 4 GiB on.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it reads the text offset word and an optional value (the
 * lbl_8034C1E0 sentinel float means 0x7FFFFFFF, otherwise an expression,
 * script_eval_expression), stores the cursor and finds the text framed by the 9/0x1D words at
 * the offset (logging a missing frame). It sets the busy word at
 * field_script_state+0x15C8, allocates the block (arena_allocate_counted_list0) with the value and the
 * text, ending the text with "\c" when there is a value, and posts it as type 5
 * (script_command_post_object_unlinked). On a tick (flag 2) it retries the post while +0x08 is 0, logging at
 * the fifth try; once the block's state is 2 it clears the busy word and returns 0.
 * Flag bit 3 clears the busy word and returns 0. Otherwise it returns 1.
 */

/* Script opcode 0x90 ("scptPRINT MES", script_opcode_table handler): post the text after
 * a 9 ... 0x1D label frame as a type-5 message with an optional value, then poll
 * until the message block reports state 2. */
s32 script_cmd_print_mes(u32 flags, ScriptCmdMessagePayloadState *state) {
    u8 *cursor;
    u8 *record;
    ScriptCmdPrintMesBlock *block;
    s32 value;
    u8 *payload;
    char *message_base;
    u16 flag_bits;

    message_base = ((char *)&script_print_command_template);
    flag_bits = (u16)flags;

    /* Message 1 (parse, from script_command_parse): read operands, build and post the message block. */
    if (flags & 1) {
        record = (u8 *)HOST(state->cursor_1C) + 4;
        cursor = record;
        cursor = cursor + 4;
        /* Optional value; the FLT_MAX sentinel selects 0x7FFFFFFF (none). */
        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7fffffff;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }

        state->cursor_1C = GUEST(cursor);
        payload = record + (s32)(*(u32 *)record & ~3U);
        /* Label frame: skip from tag 9 to the 0x1D terminator; the text follows. */
        if (*(u32 *)payload == 9) {
            payload += 4;
            while (*(u32 *)payload != 0x1d) {
                payload += 4;
            }
            payload += 4;
        } else {
            /* "scptPRINT MES: NO LABEL!"; the unskipped payload is used. */
            debug_print_compiled_out(message_base + 0x884);
        }

        /* Busy flag: a script message is in progress. */
        (*(FieldScriptState *)&field_script_state).paused = 1;
        block = arena_allocate_counted_list0(1, 0xC);
        if (block == 0) {
            debug_print_compiled_out(message_base + 0x8A0);
        }

        state->block_30 = GUEST(block);
        block->field_00 = 0;
        block->value_04 = value;
        /* With a value, the text's last two bytes are rewritten in place to "\c". */
        if (value != 0x7fffffff) {
            u8 *end = payload + strlen(payload);
            end[-2] = 0x5C;
            end[-1] = 0x63;
        }
        block->payload_08 = GUEST(payload);
        /* Post as type 5; +0x08 receives the field_message_post queue result, +0x20..+0x2C the post words. */
        script_command_post_object_unlinked(state, 5, 0, 0, (*(FieldScriptState *)&field_script_state).next_id, block);
    }

    /* Message 2 (tick, from field_script_runtime_tick): retry the post until the queue accepts it, then wait for block state 2 (message finished). */
    if (flag_bits & 2) {
        block = (ScriptCmdPrintMesBlock *)HOST(state->block_30);
        if (state->field_08 == 0) {
            state->field_08 = field_message_post(state->field_20, state->field_24, state->field_28, state->field_2C);
            state->count_10++;
            /* Logged once on the fifth failed post; retries continue. */
            if (state->count_10 == 5) {
                debug_print_compiled_out(message_base + 0x8C0);
            }
        } else if (block->field_00 == 2) {
            (*(FieldScriptState *)&field_script_state).paused = 0;
            return 0;
        }
    }

    /* Message 8 (destruct): drop the busy flag. */
    if (flag_bits & 8) {
        (*(FieldScriptState *)&field_script_state).paused = 0;
        return 0;
    }

    return 1;
}

/* --- 0x8020A938: script opcode 0x18, scptPRINT: post an inline text as a message and wait for it --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout (field_script_runtime_init allocates 0x180 of
 * them in 0x4E00 bytes), so its cursor at +0x1C, the posted block word at +0x2C and
 * the block at +0x30 are guest addresses (guest.h), as in script_command_parse's override;
 * the decomp casts the u32 cursor to a pointer, which truncates a host address. The
 * post result at +0x08 is field_message_post's 0/1 answer, and the four post words
 * +0x20..+0x2C go to field_message_post as the u32 words it takes. The posted block is a
 * 0xC-byte heap allocation that the receiver reads, so its text pointer at +0x08 is
 * a guest address as well; a host pointer would not fit in the block. The text
 * offset is added as an s32: retail adds the u32 to a 32-bit address, where a
 * backward offset wraps; on a 64-bit host the zero-extended u32 would move 4 GiB on.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it reads the text offset word, stores the cursor after it, sets
 * the busy word at field_script_state+0x15C8, allocates the block (arena_allocate_counted_list0) with the
 * text at the offset word plus the offset and posts it as type 5 (script_command_post_object_unlinked). On a
 * tick (flag 2) it retries the post while +0x08 is 0, logging at the fifth try; once
 * the block's state is 2 it clears the busy word and returns 0. Flag bit 3 clears
 * the busy word and returns 0. Otherwise it returns 1.
 */

/* Script opcode 0x18 ("scptPRINT", script_opcode_table handler): post the inline text at
 * record + length as a type-5 message and poll until the block reports state 2. */
s32 script_cmd_print_text(u32 flags, ScriptCmdMessagePayloadState *state) {
    u32 length;
    u8 *record;
    ScriptCmdPrintTextBlock *block;
    u8 *payload;
    u16 flag_bits;

    flag_bits = (u16)flags;

    /* Message 1 (parse, from script_command_parse): read operands, build and post the message block. */
    if (flags & 1) {
        record = (u8 *)HOST(state->cursor_1C) + 4;
        length = *(u32 *)record;
        state->cursor_1C = GUEST(record + 4);
        /* Block word +4 is never written by this command. */
        payload = record + (s32)length;

        /* Busy flag: a script message is in progress. */
        (*(FieldScriptState *)&field_script_state).paused = 1;
        block = arena_allocate_counted_list0(1, 0xC);
        if (block == 0) {
            debug_print_compiled_out(script_cmd_print_text_message);
        }

        state->block_30 = GUEST(block);
        block->field_00 = 0;
        block->payload_08 = GUEST(payload);
        /* Post as type 5; +0x08 receives the field_message_post queue result, +0x20..+0x2C the post words. */
        script_command_post_object_unlinked(state, 5, 0, 0, (*(FieldScriptState *)&field_script_state).next_id, block);
    }

    /* Message 2 (tick, from field_script_runtime_tick): retry the post until the queue accepts it, then wait for block state 2 (message finished). */
    if (flag_bits & 2) {
        block = (ScriptCmdPrintTextBlock *)HOST(state->block_30);
        if (state->field_08 == 0) {
            state->field_08 = field_message_post(state->field_20, state->field_24, state->field_28, state->field_2C);
            state->count_10++;
            /* Logged once on the fifth failed post; retries continue. */
            if (state->count_10 == 5) {
                debug_print_compiled_out(script_cmd_message_offset_message2);
            }
        } else if (block->field_00 == 2) {
            (*(FieldScriptState *)&field_script_state).paused = 0;
            return 0;
        }
    }

    /* Message 8 (destruct): drop the busy flag. */
    if (flag_bits & 8) {
        (*(FieldScriptState *)&field_script_state).paused = 0;
        return 0;
    }

    return 1;
}
