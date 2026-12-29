/*
 * script_messages: script commands that show message panels, and type-6 requests..
 */

#include <stdarg.h>
#include <stdio.h>
#include "float_convert.h"
#include "guest.h"
#include "pad_record.h"
#include "game_progress.h"
#include "vec3f.h"
#include "field_actor.h"
#include "field_script_state.h"
#include "live_camera.h"
#include "field_puzzle_message_block.h"
#include "text.h"

typedef signed short s16;
typedef signed int s32;
typedef unsigned short u16;
typedef unsigned int u32;
typedef unsigned char u8;
typedef float f32;
typedef signed char s8;

typedef struct ScriptCmdMessagePanelSlidePayload {
    u32 field_00;
    s32 value_04;
    GuestPtr text_08;
} ScriptCmdMessagePanelSlidePayload;

typedef struct ScriptCmdMessagePanelSlideBlock {
    f32 x_00;
    f32 y_04;
    s32 state_08;
    GuestPtr payload_0C;
    s16 field_10;
    s16 field_12;
    s16 field_14;
    s16 field_16;
    s16 field_18;
} ScriptCmdMessagePanelSlideBlock;

typedef struct ScriptCmdMessagePanelSlideParsedValues {
    s32 first;
    s32 second;
} ScriptCmdMessagePanelSlideParsedValues;

typedef struct ScriptCmdMessagePanelSlideState {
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
} ScriptCmdMessagePanelSlideState;

typedef struct ScriptCmdMessagePanelSlideGlobal {
    char pad_0000[0x8];
    s16 field_0008;
    char pad_000A[0x153A];
    s32 table_1544[0x21];
    s32 field_15C8;
} ScriptCmdMessagePanelSlideGlobal;

typedef struct ScriptCmdSenninBlock {
    u32 field_00;
    char pad_04[0x4];
    GuestPtr payload_08;
} ScriptCmdSenninBlock;

typedef struct ScriptStatisticsTextBuildBuffers {
    char first[17];
    char second[17];
    char third[22];
} ScriptStatisticsTextBuildBuffers;

typedef struct ScriptCmdStatisticsMessageObject {
    u32 state;
    u8 pad_04[4];
    GuestPtr resource;
} ScriptCmdStatisticsMessageObject;

typedef struct ScriptCmdStatisticsMessageState {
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
} ScriptCmdStatisticsMessageState;

typedef struct ParserState {
    u8 pad_00[0x1C];
    GuestPtr cursor_1C;
} ParserState;

typedef struct Components {
    s32 upper;
    s32 middle;
    s32 masked;
} Components;

typedef struct PlannerSelector {
    s32 type_00;
    u8 pad_04[0x20];
    s32 value_24;
} PlannerSelector;

typedef struct PlannerInfo {
    u8 pad_00[0x10];
    GuestPtr selector_10;
} PlannerInfo;

typedef struct RuntimeState {
    u8 pad_00[0x20];
    s32 field_20;
} RuntimeState;

typedef struct BattleMode {
    u8 pad_00[4];
    s32 mode_04;
    s8 code_08;
} BattleMode;

typedef struct UnlockChoice {
    s32 result;
    u32 flag;
} UnlockChoice;

typedef struct RewardEntry {
    u32 item;
    u32 count;
} RewardEntry;

typedef struct Object {
    u8 pad_00[0x44];
    s32 field_44;
    s32 field_48;
    s32 field_4C;
} Object;

typedef struct RouteData {
    u8 pad_00[0x7C];
    u32 field_7C;
    u8 pad_80[0x08];
    u32 field_88;
    u8 pad_8C[0x08];
    u32 field_94;
} RouteData;

typedef struct RuntimeGlobal {
    u8 pad_00[0x187A];
    s16 depth_187A;
    GuestPtr return_cursors[32];
} RuntimeGlobal;

typedef struct Vec3s32 { s32 x; s32 y; s32 z; } Vec3s32;

typedef struct RouteResource {
    u8 pad_00[0x18];
    GuestPtr position_18;
    GuestPtr scale_1C;
    GuestPtr rotation_20;
    u8 pad_2C[0x08];
} RouteResource;

typedef struct RouteInfo {
    u8 pad_00[0x10];
    GuestPtr selector_10;
    u8 pad_14[0x30];
    f32 field_44;
    f32 field_48;
    f32 field_4C;
    f32 field_50;
    f32 field_54;
    f32 field_58;
} RouteInfo;

typedef struct RouteSelector {
    s32 type;
    u8 pad_04[0x20];
    u32 value_24;
} RouteSelector;

typedef struct RouteObject {
    u8 pad_000[0x38];
    f32 field_038;
    f32 field_03C;
    f32 field_040;
    s32 field_044;
    s32 field_048;
    s32 field_04C;
    u8 pad_050[0xB4];
    f32 field_104;
    f32 field_108;
    f32 field_10C;
    u8 pad_110[0xAC];
    GuestPtr resource_1BC;
    u8 pad_1C0[0x08];
    GuestPtr info_1C8;
} RouteObject;

typedef struct ScriptCmdCreateType8Tag3Object {
    u32 state;
    u8 pad_04[0x14];
    u16 value_18;
    u8 pad_1A[2];
    s32 field_1C;
} ScriptCmdCreateType8Tag3Object;

typedef struct ScriptCmdCreateType8Tag3State {
    s32 active;
    u32 field_04;
    s32 handle;
    u8 pad_0C[4];
    s16 field_10;
    u8 pad_12[0x0A];
    GuestPtr cursor_1C;
    u32 field_20;
    u32 field_24;
    u32 field_28;
    GuestPtr field_2C;
    GuestPtr object_30;
} ScriptCmdCreateType8Tag3State;

typedef struct DiscoveryBannerDrawBanner {
    f32 x_00;
    s16 y_04;
    s16 width_06;
    f32 scale_x_08;
    f32 scale_y_0C;
} DiscoveryBannerDrawBanner;

typedef struct DiscoveryBannerDrawOwner {
    u8 pad_000[0x100];
    GuestPtr handle_100;
} DiscoveryBannerDrawOwner;

typedef struct DiscoveryBannerDrawQuest {
    GuestPtr name_00; /* const char * */
    u8 pad_04[0x24];
} DiscoveryBannerDrawQuest;

typedef struct DiscoveryBannerDrawLabel {
    const char *text_00;
    const char *text_04;
    const char *text_08;
} DiscoveryBannerDrawLabel;

typedef struct DiscoveryCardStartParticlesSub {
    char pad_00[0x1C];
    GuestPtr field_1C; /* vertices */
    GuestPtr field_20; /* particles */
    char pad_24[0x64];
} DiscoveryCardStartParticlesSub;

typedef struct DiscoveryCardStartParticlesRecord {
    s32 active;
    u32 field_04;
    u32 handle;
    GuestPtr object_0C;
    s16 field_10;
    s16 field_12;
    u32 field_14;
    u32 field_18; /* the record type, which picks its handler in script_opcode_table */
    u32 field_1C; /* the cursor */
    u32 type;
    u32 identifier;
    u32 tagged_id;
    GuestPtr object_2C;
    GuestPtr object_30;
} DiscoveryCardStartParticlesRecord;

typedef struct DiscoveryObject {
    Vec3f position;          /* 0x00 */
    Vec3f rotation;          /* 0x0C */
    f32 camera[6];          /* 0x18: x, y, z, three angles in degrees */
    f32 banner_x;           /* 0x30 */
    f32 banner_alpha;       /* 0x34 */
    s16 entry_count;        /* 0x38 */
    s16 selected_entry;     /* 0x3A */
    GuestPtr entries;       /* 0x3C: u32 identifiers */
    u32 wait_handle;        /* 0x40 */
} DiscoveryObject;

typedef struct ScriptTask {
    s32 active;             /* 0x00 */
    u32 field_04;           /* 0x04 */
    s32 is_new;             /* 0x08 */
    GuestPtr object_0C;     /* 0x0C */
    s16 field_10;           /* 0x10 */
    s16 field_12;           /* 0x12 */
    u32 field_14;           /* 0x14 */
    u32 field_18;           /* 0x18 */
    GuestPtr cursor;        /* 0x1C */
    u32 discovery;          /* 0x20 */
    u32 started;            /* 0x24 */
    s32 phase;              /* 0x28 */
    s32 timer;              /* 0x2C */
    GuestPtr object;        /* 0x30: DiscoveryObject */
} ScriptTask;

typedef struct ActorEntryList {
    u8 pad_00[0x10];
    GuestPtr entries;       /* 0x10: count, then identifiers */
} ActorEntryList;

typedef struct DiscoveryActor {
    u8 pad_000[0x1C8];
    GuestPtr list;          /* 0x1C8 */
    u8 pad_1CC[0x30];
    s16 selected_entry;     /* 0x1FC */
} DiscoveryActor;

typedef struct DiscoveryInfo {
    GuestPtr name;          /* 0x00: char * */
    GuestPtr title;         /* 0x04: char * */
    u8 pad_08[4];
    u16 rank;               /* 0x0C */
    u8 pad_0E[0x1A];
} DiscoveryInfo;

typedef struct ActorSlot {
    s32 active;
    u32 identifier;
} ActorSlot;

typedef struct ScriptCmdHakkenScriptGlobals {
    u8 pad_0000[0x0A];
    s16 mode;               /* 0x000A */
    u8 pad_000C[0x0C];
    ActorSlot slots[0x100]; /* 0x0018 */
    u8 pad_0818[0xD64];
    u32 wait_handle;        /* 0x157C */
} ScriptCmdHakkenScriptGlobals;

typedef struct FieldState {
    s32 field_00;
    s32 map;                /* 0x04 */
    u8 pad_08[0x0C];
} FieldState;

typedef struct CameraTarget {
    u8 pad_00[0x38];
    f32 x;                  /* 0x38 */
    f32 y;                  /* 0x3C */
    f32 z;                  /* 0x40 */
    s32 angle_x;            /* 0x44 */
    s32 angle_y;            /* 0x48 */
    s32 angle_z;            /* 0x4C */
} CameraTarget;

typedef struct ActorModel {
    u8 pad_000[0x1BC];
    GuestPtr motion;        /* 0x1BC */
} ActorModel;

typedef struct ScriptUnlockChoiceHighestUnlockChoice {
    s32 result;
    u32 bit;
} ScriptUnlockChoiceHighestUnlockChoice;

typedef struct QuestLogLayoutLinesBlock {
    f32 x_00;
    f32 y_04;
    s32 state_08;
    GuestPtr payload_0C;
    s16 index_10;
    s16 threshold_12;
    s16 shown_14;
    s16 progress_16;
    s16 lines_18;
} QuestLogLayoutLinesBlock;

typedef struct QuestLogLayoutLinesColor {
    u8 r;
    u8 g;
    u8 b;
    u8 a;
} QuestLogLayoutLinesColor;

typedef struct EventFlagsCountSetSaveMember {
    u8 level_00;
    u8 pad_01[0x5B];
} EventFlagsCountSetSaveMember;

typedef struct EventFlagsCountSetSaveData {
    u8 pad_000[0x0C];
    EventFlagsCountSetSaveMember members_00C[6];
    u8 pad_234[0xF9];
    u8 field_32D;
    u8 pad_32E[0x16];
    s16 field_344;
    s16 field_346;
    u8 pad_348[8];
    u32 field_350;
} EventFlagsCountSetSaveData;

typedef struct ScriptRequestQueueObject {
    u32 state;
    u8 pad_04[0x14];
    u16 identifier;
    u8 pad_1A[2];
    u32 field_1C;
    u8 pad_20[0x24];
} ScriptRequestQueueObject;

typedef struct ScriptRequestQueueRecord {
    s32 active;
    u32 field_04;
    u32 handle;
    GuestPtr object_0C;
    u16 field_10;
    u16 field_12;
    u32 field_14;
    u32 field_18; /* the record type, which picks its handler in script_opcode_table */
    u32 field_1C; /* the cursor */
    u32 type;
    u32 identifier;
    u32 taggedId;
    GuestPtr object_2C;
    GuestPtr object_30;
} ScriptRequestQueueRecord;

typedef struct ScriptPoseSetPositionRotationState {
    Vec3f position;
    s32 rotationX;
    s32 rotationY;
    s32 rotationZ;
} ScriptPoseSetPositionRotationState;

typedef struct ScriptPoseSetPositionRotationGlobal {
    u8 unknown_0000[0x18FC];
    ScriptPoseSetPositionRotationState state;
} ScriptPoseSetPositionRotationGlobal;

typedef struct ScriptCameraTakeLivePoseSnapshot {
    f32 first;
    f32 second;
    f32 third;
    s32 fourth;
    s32 fifth;
    s32 sixth;
} ScriptCameraTakeLivePoseSnapshot;

typedef struct ScriptCameraTakeLivePoseSourceState {
    u8 unknown_00[0x10];
    ScriptCameraTakeLivePoseSnapshot snapshot;
} ScriptCameraTakeLivePoseSourceState;

typedef struct ScriptCameraTakeLivePoseGlobalState {
    u8 unknown_0000[0x18FC];
    ScriptCameraTakeLivePoseSnapshot snapshot;
} ScriptCameraTakeLivePoseGlobalState;

typedef struct ScriptObjectQueueTag1aObject {
    u32 state;
    u8 unknown_04[0x14];
    u16 value;
    u16 identifier;
    u8 unknown_1C[0x28];
} ScriptObjectQueueTag1aObject;

typedef struct ScriptObjectQueueTag1aRecord {
    s32 active;
    u32 field_04;
    u32 handle;
    GuestPtr object_0C;
    u16 field_10;
    u16 field_12;
    u32 field_14;
    u32 field_18;
    GuestPtr field_1C;
    u32 type;
    u32 identifier;
    u32 taggedId;
    GuestPtr object_2C;
    GuestPtr object_30;
} ScriptObjectQueueTag1aRecord;

typedef struct ScriptObjectQueueTag1aEntityState {
    u32 field_00;
    u32 field_04;
    GuestPtr activeObject;
} ScriptObjectQueueTag1aEntityState;

typedef struct ScriptObjectQueueTag1aLookup {
    u8 unknown_00[0x24];
    FieldActor *entity;
} ScriptObjectQueueTag1aLookup;

typedef struct ScriptObjectQueueTag19Object {
    u32 state;
    u8 unknown_04[0x14];
    u16 value;
    u16 identifier;
    u32 owner;
    Vec3f position;
    Vec3f rotation;
    u8 unknown_38[0x0C];
} ScriptObjectQueueTag19Object;

typedef struct ScriptObjectQueuePathFollowPathRecord {
    f32 x;
    f32 y;
    f32 z;
    u8 unused_0C[12];
    f32 speed;
    u32 word_1C;
    u32 word_20;
    f32 value_24;
    u32 word_28;
    u32 word_2C;
} ScriptObjectQueuePathFollowPathRecord;

typedef struct ScriptObjectQueuePathFollowObject {
    u32 state;
    u8 unknown_04[0x10];
    u32 active;
    u16 identifier;
    u16 unknown_1A;
    u32 count;
    ScriptObjectQueuePathFollowPathRecord *records;
    void *interpolator;
} ScriptObjectQueuePathFollowObject;

typedef struct ScriptObjectQueuePathFollowEntityState {
    u8 unknown_00[8];
    GuestPtr activeObject;
} ScriptObjectQueuePathFollowEntityState;

typedef struct ScriptObjectQueueTag0fObject {
    u32 state;
    u8 unknown_04[0x14];
    u16 value;
    u16 field_1A;
    u32 owner;
    u8 unknown_20[0x24];
} ScriptObjectQueueTag0fObject;

typedef struct ScriptTaskQueueTag0dRecord {
    s32 active;
    u32 field_04;
    u32 field_08;
    GuestPtr object;
    u16 field_10;
    u16 field_12;
    u32 field_14;
    u32 field_18;
    u32 field_1C;
    u32 field_20;
    u32 field_24;
    u32 field_28;
    u32 field_2C;
    u32 field_30;
} ScriptTaskQueueTag0dRecord;

_Static_assert(sizeof(ScriptCmdMessagePanelSlidePayload) == 0xC, "the posted payload is 0xC bytes");
_Static_assert(sizeof(ScriptCmdMessagePanelSlideBlock) == 0x1C, "the panel block is 0x1C bytes");
_Static_assert(sizeof(ScriptCmdMessagePanelSlideState) == 0x34, "a task record is 0x34 bytes");
_Static_assert(sizeof(ScriptCmdSenninBlock) == 0xC, "the posted block is 0xC bytes");
_Static_assert(sizeof(ScriptCmdStatisticsMessageObject) == 0xC, "the posted block is 0xC bytes");
_Static_assert(sizeof(ScriptCmdStatisticsMessageState) == 0x34, "a task record is 0x34 bytes");
_Static_assert(sizeof(ParserState) == 0x20, "the task record cursor is at +0x1C");
_Static_assert(__builtin_offsetof(PlannerInfo, selector_10) == 0x10, "record parameter list is retail +0x10");
_Static_assert(sizeof(RewardEntry) == 8, "reward entries are two retail words");
_Static_assert(sizeof(RuntimeGlobal) == 0x18FC, "the return stack is field_script_state+0x187C");
_Static_assert(__builtin_offsetof(RouteResource, rotation_20) == 0x20, "the volume list header keeps its retail offsets");
_Static_assert(__builtin_offsetof(RouteInfo, selector_10) == 0x10, "record parameter list is retail +0x10");
_Static_assert(__builtin_offsetof(RouteInfo, field_58) == 0x58, "record rotation and scale are retail +0x50..+0x58");
_Static_assert(__builtin_offsetof(RouteObject, field_104) == 0x104, "actor +0x104 keeps its retail offset");
_Static_assert(__builtin_offsetof(RouteObject, resource_1BC) == 0x1BC, "actor volume list slot is retail +0x1BC");
_Static_assert(__builtin_offsetof(RouteObject, info_1C8) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(sizeof(RouteObject) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(sizeof(ScriptCmdCreateType8Tag3State) == 0x34, "a task record is 0x34 bytes");
_Static_assert(sizeof(DiscoveryBannerDrawQuest) == 0x28, "a discovery entry is 0x28 retail bytes");
_Static_assert(sizeof(DiscoveryCardStartParticlesSub) == 0x88, "the effect state is 0x88 retail bytes");
_Static_assert(sizeof(DiscoveryCardStartParticlesRecord) == 0x34, "a task record is 0x34 bytes");
_Static_assert(sizeof(DiscoveryObject) == 0x44, "the discovery object is 0x44 bytes");
_Static_assert(sizeof(ScriptTask) == 0x34, "a task record is 0x34 bytes");
_Static_assert(__builtin_offsetof(ActorEntryList, entries) == 0x10, "record parameter list is retail +0x10");
_Static_assert(__builtin_offsetof(DiscoveryActor, list) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(__builtin_offsetof(DiscoveryActor, selected_entry) == 0x1FC, "actor +0x1FC keeps its retail offset");
_Static_assert(sizeof(DiscoveryActor) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(sizeof(DiscoveryInfo) == 0x28, "a discovery entry is 0x28 retail bytes");
_Static_assert(sizeof(ScriptCmdHakkenScriptGlobals) == 0x1580, "the sound handle is field_script_state+0x157C");
_Static_assert(__builtin_offsetof(ActorModel, motion) == 0x1BC, "actor descriptor slot is retail +0x1BC");
_Static_assert(sizeof(CameraTarget) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(sizeof(QuestLogLayoutLinesBlock) == 0x1C, "the panel block is 0x1C bytes");
_Static_assert(sizeof(ScriptRequestQueueRecord) == 0x34, "a task record is 0x34 bytes");
_Static_assert(sizeof(ScriptRequestQueueObject) == 0x44, "the request block is 0x44 bytes");
_Static_assert(sizeof(ScriptObjectQueueTag1aObject) == 0x44, "the posted object is 0x44 bytes");
_Static_assert(sizeof(ScriptObjectQueueTag1aRecord) == 0x34, "a task record is 0x34 bytes");
_Static_assert(__builtin_offsetof(ScriptObjectQueueTag1aEntityState, activeObject) == 0x08, "script state target is retail +0x08");
_Static_assert(__builtin_offsetof(ScriptObjectQueueTag1aLookup, entity) == 0x28, "task slot 0 is at host +0x28 (task.h)");
_Static_assert(sizeof(ScriptObjectQueueTag19Object) == 0x44, "the posted object is 0x44 bytes");
_Static_assert(__builtin_offsetof(ScriptObjectQueuePathFollowObject, records) == 0x20,
               "the path records at +0x20, as the kind-6 handlers read them");
_Static_assert(sizeof(ScriptObjectQueuePathFollowObject) <= 0x44, "the object fits retail's 0x44 bytes");
_Static_assert(__builtin_offsetof(ScriptObjectQueuePathFollowEntityState, activeObject) == 0x08, "script state target is retail +0x08");
_Static_assert(sizeof(ScriptObjectQueueTag0fObject) == 0x44, "the posted object is 0x44 bytes");
_Static_assert(sizeof(ScriptTaskQueueTag0dRecord) == 0x34, "a task record is 0x34 bytes");

extern char vyse_titles[];
extern char script_messages_constants[];
extern UnlockChoice script_unlock_choices[];
extern char script_cmd_sennin_message1[];
extern char script_cmd_sennin_message2[];
extern char fixed_item_award_format[];
/* skies: language (decision 0048): Japanese text the executable map moved (language.h). */
extern const char *skies_language_string(const char *us);
extern const char *skies_language_text_at(unsigned int address, const char *us);
extern char script_cmd_create_type8_tag3_message1[];
extern char script_cmd_create_type8_tag3_message2[];
extern char script_cmd_create_type8_tag2_message1[];
extern char script_cmd_create_type8_tag2_message2[];
extern char script_cmd_create_type8_tag1_message1[];
extern char script_cmd_create_type8_tag1_message2[];
extern char script_cmd_create_type8_tag0_message1[];
extern char script_cmd_create_type8_tag0_message2[];
extern char discovery_card_assert_format[];
extern char discovery_card_source_name[];
extern DiscoveryBannerDrawQuest discovery_entries[];
extern DiscoveryBannerDrawLabel item_texts[];
extern s16 quest_log_entries[];
extern u16 discovery_event_object_ids[];
extern const char *statistics_message_formats[];
extern RouteData award_item_script_template;
extern FieldScriptState field_script_state;
extern u8 script_byte_variables[];
extern u32 event_flag_bits[];
extern LiveCamera live_camera;
extern u32 button_action_masks[];
extern BattleMode party_route;
extern DiscoveryBannerDrawBanner discovery_banner_frame_state;
extern char script_award_message_text[];
/*
 * skies: language (decision 0058). Retail prints an award's message into the 0x90 bytes of
 * script_award_message_text and counts on its names being short. A translation's name can be 31
 * letters and its sentence longer than the disc's, so the port stops at the buffer's end.
 */
#define AWARD_MESSAGE_SIZE 0x90
static void award_message_print(const char *format, ...) {
    va_list arguments;
    va_start(arguments, format);
    vsnprintf(script_award_message_text, AWARD_MESSAGE_SIZE, format, arguments);
    va_end(arguments);
}
extern const char *statistics_kind100_format;
extern FieldActor *player_actor;
extern u32 active_pad_index;
extern s32 message_panel_table_index;
extern ScriptCmdMessagePanelSlidePayload *message_panel_slide_payload;
extern s32 discovery_particle_count;
extern const char script_cmd_grant_pickup_format[];
extern const char pickup_item_amount_format[];
extern const char pickup_other_amount_format[];

extern void camera_request_set_opt1000_byte(s32 value);
extern void camera_view_request_start(u8 value);
extern void camera_request_set_flag0(s32 value);
extern f32 discovery_banner_frame_draw(void *record);
extern void discovery_archive_release(void);
extern void discovery_resources_start_load(void *object);
extern void resource_strip_draw_shifted(f32 x, f32 y);
extern void route_archive_release(void);
extern void route_archive_load(void);
extern s32 field_message_post(u32 field0, u32 field4, u32 field8, u32 fieldC);
extern s32 player_collision_list_touches(void *motion);
extern void screen_rectangle_draw_textured(s32 x, s32 y, s32 x2, s32 y2, void *handle, s32 index, f32 timer, f32 z);
extern void minimap_destination_set(const Vec3f *vector, const Components *components);
extern void map_display_switch_ship(s32 value);
extern void selection_screen_dispatch(s32 value);
extern void warp_entry_ids_set(s32 first, s32 second);
extern s32 named_file_take_if_loaded(char *path);
extern void field_data_unload_base_name(char *path);
extern void *named_file_request(char *path);
extern void *field_index_spawned_object(u32 key);
extern void actor_morph_step(void *object, s32 mode);
extern RouteObject *actor_script_target(RouteObject *object);
extern FieldActor *actor_find_by_id(u16 identifier);
extern void script_path_snap_ground(s32 count, ScriptObjectQueuePathFollowPathRecord *records, void *entity);
extern void *spline_path_build_twin(s32 count, ScriptObjectQueuePathFollowPathRecord *records, Vec3f *initial);
extern void altitude_panel_set_step_kind(unsigned char value);
extern void camera_angle_panel_set_step_kind(signed char value);
extern void sailing_panel_set_step_kind(s32 value);
extern void debug_print_compiled_out(char *format, ...);
extern void arena_free_list0(void *ptr);
extern void arena_free_list0_clone(void *block);
extern ScriptCmdMessagePanelSlideBlock *arena_allocate_counted_list0(s32 heap, u32 size);
extern void *arena_allocate_tracked(s32 size);
extern TextRecord *text_queue_at_position(s32 x, s32 y, const char *text);
extern void flag_40f_set_with_partner(s32 value);
extern s8 party_work_out_vyse_title(void);
extern void inventory_add_item(s16 item);
extern s8 inventory_owned_count(s32 item);
extern const char *item_data_row(s16 item);
extern f32 script_eval_expression(u8 **cursor);
extern s16 script_slot_find_by_id(u32 identifier);
extern void resource_slots_post_create(u32 tag, u32 value);
extern s32 script_object_queue_tag0a(u32 identifier, const Vec3f *position, u32 first, u32 second, u32 third, s32 amount);
extern s32 script_object_queue_tag20(u32 identifier, u32 field_1C, u32 field_20, s32 amount, u32 field_2C, f32 value);
extern s32 script_object_queue_tag12(u32 identifier, u32 field_1C, u32 field_20, s32 amount);
extern s32 script_object_queue_tag13(u32 identifier, u32 field_1C, u32 field_20, s32 amount);
extern s32 script_object_queue_tag03(u32 identifier, u32 field_1C);
extern s32 script_prerequisite_queue(u32 identifier);
extern s32 script_message_show_text(const char *source);
extern void *script_object_post_tag0d(ScriptTaskQueueTag0dRecord *record, u32 identifier);
extern void *script_slot_object_post(ScriptObjectQueueTag1aRecord *record, u32 identifier);
extern void script_task_record_insert(ScriptCmdCreateType8Tag3State *state);
extern void script_command_post_object(DiscoveryCardStartParticlesRecord *record, u32 type, u32 identifier, u32 tag, u32 instance, FieldPuzzleMessageBlock *object);
extern void script_command_post_object_unlinked(ScriptCmdCreateType8Tag3State *state, u32 type, u32 identifier, u32 tag, u32 instance, ScriptCmdCreateType8Tag3Object *object);
extern s32 script_task_uses_callback(u32 callback_index);
extern u32 sound_handle_is_playing(u32 handle);
extern void sound_handle_fade_volume(u32 object, s8 value, s16 mode);
extern void *sound_effect_play(int first, int second, int third);
extern void ship_stats_setup_dispatch(s32 value);
extern void collision_list_update_world(RouteResource *resource);
extern s32 fn_8025A1A4(f32 value);
extern s32 fn_8025CB24(char *destination, const char *format, ...);
extern u32 strlen(u8 *str);

s32 script_cmd_message_panel_slide(u32 flags, ScriptCmdMessagePanelSlideState *state);
s32 script_cmd_sennin(u32 flags, ScriptCmdMessagePanelSlideState *state);
char *script_statistics_text_build(s32 kind);
s32 script_cmd_statistics_message(u32 flags, ScriptCmdStatisticsMessageState *state);
s32 script_cmd_ec_vector_and_bytes(u32 flags, ParserState *state);
s32 script_cmd_select_ship_map(u32 flags, ParserState* state);
s32 script_cmd_battle_setup_select(u32 flags, ParserState* state);
s32 script_cmd_recruit_crew(u32 flags, ParserState* state);
s16 script_cmd_selection_screen_open(u32 flags, ParserState *state);
s16 script_cmd_sailing_panel_hide(u32 flags, ParserState* state);
s16 script_cmd_sailing_panel_show(u32 flags, ParserState *state);
s16 script_cmd_flight_panels_hide(u32 flags, ParserState *state);
s16 script_cmd_flight_panels_show(u32 flags, ParserState *state);
s16 script_cmd_sound_fade_volume(u32 flags, ParserState *state);
s32 script_cmd_grant_pickup(u32 flags, ParserState *state);
s32 script_cmd_treasure(u32 flags, ParserState *state);
s32 script_cmd_award_fixed_item(u32 flags, ParserState *state);
s32 script_cmd_reset_actor_poses(u32 flags, ParserState *state);
s32 script_cmd_set_warp_entry_ids(u32 flags, void *state);
s32 script_cmd_create_type8_tag3(int flags_wide, ScriptCmdCreateType8Tag3State *state);
s32 script_cmd_create_type8_tag2(int flags_wide, ScriptCmdCreateType8Tag3State *state);
s32 script_cmd_create_type8_tag1(int flags_wide, ScriptCmdCreateType8Tag3State *state);
s32 script_cmd_create_type8_tag0(int flags_wide, ScriptCmdCreateType8Tag3State *state);
void discovery_banner_draw(f32 y, f32 timer, s32 index);
void discovery_card_start_particles(u32 identifier);
s32 script_cmd_hakken(int flags_wide, ScriptTask *task);
s32 script_unlock_choice_highest(void);
void quest_log_layout_lines(QuestLogLayoutLinesBlock *block);
void event_flags_count_set(void);
void sound_effect_start_keep(int first, int second, int third);
s32 script_request_queue(u32 identifier);
s32 script_request_queue_tag1(u32 identifier);
void script_pose_set_position_rotation(const Vec3f *position, const Vec3f *rotation);
void script_camera_take_live_pose(void);
s32 script_object_queue_tag1a(u32 value, u32 identifier);
s32 script_object_queue_tag19(u32 value, u32 owner, u32 identifier, const Vec3f *position, const Vec3f *rotation);
s32 script_object_queue_path_follow(u32 identifier, s32 count, ScriptObjectQueuePathFollowPathRecord *first, ...);
s32 script_object_queue_tag0f(u32 value, u32 owner);
s32 script_task_queue_tag0d(u32 identifier);

/* --- 0x8020AAA8: script command: slide in a message panel and post its labelled text --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout
 * (field_script_runtime_init allocates 0x180 of them in 0x4E00 bytes), so its cursor at +0x1C, the
 * posted payload word at +0x2C and the panel block at +0x30 are guest addresses
 * (guest.h), as in script_command_parse's override; the decomp casts the u32 cursor to a
 * pointer, which truncates a host address. The post result at +0x08 is
 * field_message_post's 0/1 answer, and the four post words +0x20..+0x2C go to field_message_post as
 * the u32 words it takes. The panel block (0x1C bytes) and the posted payload (0xC
 * bytes) are heap allocations of their retail sizes, so their pointers (block +0x0C
 * to the payload, payload +0x08 to the text) are guest addresses too; host pointers
 * would move the later fields past the end of the allocation. message_panel_slide_payload has its
 * host size (config/retail_data.json) and keeps a host pointer. The text offset is
 * added as an s32: retail adds the u32 to a 32-bit address, where a backward offset
 * wraps; on a 64-bit host the zero-extended u32 would move 4 GiB on.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it allocates the panel block (arena_allocate_counted_list0), reads a value (the
 * lbl_8034C248 sentinel float means 0x7FFFFFFF, otherwise an expression,
 * script_eval_expression) into field_script_state+0x1544[message_panel_table_index], reads the text offset word and
 * stores the cursor, and finds the text framed by the 9/0x1D words at the offset
 * (logging a missing frame). It sets the busy word at field_script_state+0x15C8, allocates
 * the payload in message_panel_slide_payload (arena_allocate_tracked) with the never-assigned second value and
 * the text (ending it with "\c" unless that value is the sentinel, as in retail),
 * seeds the block and calls route_archive_load. On a tick (flag 2) states 0 and 1 ease the
 * panel in, posting the payload as type 5 (script_command_post_object_unlinked) when it arrives, and draw it
 * (resource_strip_draw_shifted, quest_log_layout_lines); state 2 draws it at rest. It then retries the post
 * while +0x08 is 0, logging at the fifth try; once the payload's state is 2 it clears
 * the busy word, calls route_archive_release, frees the payload and returns 0. Flag bit 3
 * clears the busy word and returns 0. Otherwise it returns 1.
 */

s32 script_cmd_message_panel_slide(u32 flags, ScriptCmdMessagePanelSlideState *state) {
    u8 *cursor;
    ScriptCmdMessagePanelSlideBlock *block;
    s32 first;
    u16 flag_bits;
    u8 *payload;
    char *message_base;
    f32 dx;
    f32 dy;
    s32 second;
    message_base = script_messages_constants;
    flag_bits = (u16)flags;

    if (flags & 1) {
        block = arena_allocate_counted_list0(1, 0x1c);
        cursor = (u8 *)HOST(state->cursor_1C) + 4;
        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            first = 0x7fffffff;
        } else {
            first = ppc_fctiwz(script_eval_expression(&cursor));
        }
        (*(ScriptCmdMessagePanelSlideGlobal *)&field_script_state).table_1544[message_panel_table_index] = first;

        payload = cursor;
        cursor += 4;
        state->cursor_1C = GUEST(cursor);
        payload += (s32)(*(u32 *)payload & ~3U);
        if (*(u32 *)payload == 9) {
            payload += 4;
            while (*(u32 *)payload != 0x1d) {
                payload += 4;
            }
            payload += 4;
        } else {
            debug_print_compiled_out(message_base + 0xcbc);
        }

        (*(ScriptCmdMessagePanelSlideGlobal *)&field_script_state).field_15C8 = 1;
        if (block == 0) {
            debug_print_compiled_out(message_base + 0xcd8);
        }

        message_panel_slide_payload = arena_allocate_tracked(0xc);
        message_panel_slide_payload->field_00 = 0;
        message_panel_slide_payload->value_04 = second;
        if (second != 0x7fffffff) {
            u8 *end = payload + strlen(payload);
            end[-2] = 0x5c;
            end[-1] = 0x63;
        }
        message_panel_slide_payload->text_08 = GUEST(payload);

        block->x_00 = 640.0f;
        block->y_04 = 0.0f;
        block->state_08 = 0;
        block->field_12 = quest_log_entries[0x10];
        block->field_10 = 0;
        block->field_14 = 0;
        block->field_16 = (*(ScriptCmdMessagePanelSlideGlobal *)&field_script_state).table_1544[message_panel_table_index];
        block->field_18 = 0;
        block->payload_0C = GUEST(message_panel_slide_payload);
        state->block_30 = GUEST(block);
        route_archive_load();
    }

    if (flag_bits & 2) {
        block = (ScriptCmdMessagePanelSlideBlock *)HOST(state->block_30);
        switch (block->state_08) {
        case 0:
            block->state_08++;
            /* fall through */
        case 1:
            dx = 0.2f * -block->x_00;
            dy = 0.05f * (1.0f + block->y_04);
            block->x_00 += dx;
            block->y_04 += dy;
            if (block->y_04 >= 1.0f) {
                block->y_04 = 1.0f;
            }
            if (block->x_00 <= 1.0f) {
                block->state_08++;
                ((void (*)(ScriptCmdMessagePanelSlideState *, s32, s32, s32, s16, ScriptCmdMessagePanelSlidePayload *))script_command_post_object_unlinked)(state, 5, 0, 0, (*(ScriptCmdMessagePanelSlideGlobal *)&field_script_state).field_0008,
                            (ScriptCmdMessagePanelSlidePayload *)HOST(block->payload_0C));
            }
            resource_strip_draw_shifted(block->x_00, 1.0f);
            quest_log_layout_lines(block);
            break;
        case 2:
            resource_strip_draw_shifted(0.0f, 1.0f);
            quest_log_layout_lines(block);
            break;
        }

        if (state->field_08 == 0) {
            state->field_08 = field_message_post(state->field_20, state->field_24,
                                          state->field_28, state->field_2C);
            state->count_10++;
            if (state->count_10 == 5) {
                debug_print_compiled_out(message_base + 0xcf4);
            }
        } else if (((ScriptCmdMessagePanelSlidePayload *)HOST(block->payload_0C))->field_00 == 2) {
            (*(ScriptCmdMessagePanelSlideGlobal *)&field_script_state).field_15C8 = 0;
            route_archive_release();
            arena_free_list0_clone(message_panel_slide_payload);
            return 0;
        }
    }

    if (flag_bits & 8) {
        (*(ScriptCmdMessagePanelSlideGlobal *)&field_script_state).field_15C8 = 0;
        return 0;
    }

    return 1;
}

/* --- 0x8020AE04: script opcode 0x105, scptSENNIN: post the discovery-count text as a message, wait for it and free it --- */

/*
 * Departure from the decomp: the task record
 * keeps its retail 0x34-byte layout (field_script_runtime_init allocates 0x180 of them in 0x4E00
 * bytes), so its cursor at +0x1C, the posted block word at +0x2C and the block at
 * +0x30 are guest addresses (guest.h), as in script_command_parse's override; the decomp casts
 * the u32 cursor to a pointer, which truncates a host address. The post result at
 * +0x08 is field_message_post's 0/1 answer, and the four post words +0x20..+0x2C go to
 * field_message_post as the u32 words it takes. The posted block is a 0xC-byte heap
 * allocation that the receiver reads, so its text pointer at +0x08 is a guest
 * address as well; a host pointer would not fit in the block.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it steps the cursor past the opcode word, builds the kind-100
 * text (script_statistics_text_build), sets the busy word at field_script_state+0x15C8, allocates the block
 * (arena_allocate_counted_list0) with the text and posts it as type 5 (script_command_post_object_unlinked). On a tick
 * (flag 2) it retries the post while +0x08 is 0, logging at the fifth try; once the
 * block's state is 2 it clears the busy word, frees the text (arena_free_list0) and
 * returns 0. Flag bit 3 clears the busy word and returns 0. Otherwise it returns 1.
 */

/* Script opcode 0x105 ("scptSENNIN", script_opcode_table handler): post the kind-100
 * text from script_statistics_text_build (discovery count) as a type-5 message, poll until it
 * finishes, then free the text. */
s32 script_cmd_sennin(u32 flags, ScriptCmdMessagePanelSlideState *state) {
    u8 *cursor;
    ScriptCmdSenninBlock *block;
    u8 *payload;
    u16 flag_bits;

    flag_bits = (u16)flags;

    /* Message 1 (parse, from script_command_parse): read operands, build and post the message block. */
    if (flags & 1) {
        cursor = (u8 *)HOST(state->cursor_1C);
        state->cursor_1C = GUEST(cursor + 4);
        /* script_statistics_text_build takes only the kind; the cursor argument is ignored. */
        payload = ((u8 * (*)(s32, u8 *))script_statistics_text_build)(0x64, cursor);

        /* Busy flag: a script message is in progress. */
        (*(FieldScriptState *)&field_script_state).paused = 1;
        block = arena_allocate_counted_list0(1, 0xC);
        if (block == 0) {
            debug_print_compiled_out(script_cmd_sennin_message1);
        }

        state->block_30 = GUEST(block);
        block->field_00 = 0;
        block->payload_08 = GUEST(payload);
        /* Post as type 5; +0x08 receives the field_message_post queue result, +0x20..+0x2C the post words. */
        ((void (*)(ScriptCmdMessagePanelSlideState *, s32, s32, s32, s16, ScriptCmdSenninBlock *))script_command_post_object_unlinked)(state, 5, 0, 0, (*(FieldScriptState *)&field_script_state).next_id, block);
    }

    /* Message 2 (tick, from field_script_runtime_tick): retry the post until the queue accepts it, then wait for block state 2 (message finished). */
    if (flag_bits & 2) {
        block = (ScriptCmdSenninBlock *)HOST(state->block_30);
        if (state->field_08 == 0) {
            state->field_08 = field_message_post(state->field_20, state->field_24, state->field_28, state->field_2C);
            state->count_10++;
            if (state->count_10 == 5) {
                debug_print_compiled_out(script_cmd_sennin_message2);
            }
        } else if (block->field_00 == 2) {
            (*(FieldScriptState *)&field_script_state).paused = 0;
            if (block->payload_08 != 0) {
                arena_free_list0(HOST(block->payload_08));
                block->payload_08 = 0;
            }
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

/* --- 0x8020AF8C: build the text of a statistics message --- */

static inline s32 count_flags(void)
{
    s32 i;
    s32 total = 0;
    u32 bit;
    u8 flags;

    for (i = 0; i < 0x77; i++) {
        bit = (u32)(i + 0x800);
        flags = (event_flag_bits[bit >> 5] & (1U << (bit & 31))) != 0;
        if ((s32)flags == 1) {
            total++;
        }
    }
    return total;
}

/*
 * script_statistics_text_build: build the text of a statistics message.
 *
 * Game: writes the number a statistics message shows, by kind (0 to 10, and 100): counters of the
 *   save record (game_progress +0x344, +0x346, +0x350), bytes of the member records, the
 *   percentage of flags 0x800 to 0x876 that are set, and the script words field_script_state +0x17A0
 *   and +0x17A4.
 * In: the kind and the text buffer.
 * Out: the text.
 * Side effects: writes the buffer.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
char *script_statistics_text_build(s32 kind)
{
    char *text;
    ScriptStatisticsTextBuildBuffers buffers;

    text = arena_allocate_counted_list0(1, 0x96);
    switch (kind) {
    case 0:
        fn_8025CB24(buffers.first, script_cmd_grant_pickup_format, *(s16 *)(((u8 *)&game_progress) + 0x344));
        fn_8025CB24(text, statistics_message_formats[0], buffers.first);
        break;
    case 1:
        fn_8025CB24(buffers.first, script_cmd_grant_pickup_format, *(s16 *)(((u8 *)&game_progress) + 0x344));
        fn_8025CB24(text, statistics_message_formats[1], buffers.first);
        break;
    case 2:
        fn_8025CB24(buffers.first, script_cmd_grant_pickup_format, *(u32 *)(((u8 *)&game_progress) + 0x350));
        fn_8025CB24(text, statistics_message_formats[2], buffers.first);
        break;
    case 3:
        fn_8025CB24(buffers.first, script_cmd_grant_pickup_format, *(s16 *)(((u8 *)&game_progress) + 0x346));
        fn_8025CB24(text, statistics_message_formats[3], buffers.first);
        break;
    case 4:
        fn_8025CB24(buffers.first, script_cmd_grant_pickup_format, *(s16 *)(((u8 *)&game_progress) + 0x346));
        fn_8025CB24(text, statistics_message_formats[4], buffers.first);
        break;
    case 5:
        fn_8025CB24(buffers.first, script_cmd_grant_pickup_format, ((u8 *)&game_progress)[0xC]);
        fn_8025CB24(buffers.second, script_cmd_grant_pickup_format, ((u8 *)&game_progress)[0x68]);
        fn_8025CB24(buffers.third, script_cmd_grant_pickup_format, ((u8 *)&game_progress)[0xC4]);
        fn_8025CB24(text, statistics_message_formats[5], buffers.first, buffers.second, buffers.third);
        break;
    case 6:
        fn_8025CB24(buffers.first, script_cmd_grant_pickup_format, ((u8 *)&game_progress)[0x120]);
        fn_8025CB24(buffers.second, script_cmd_grant_pickup_format, ((u8 *)&game_progress)[0x17C]);
        fn_8025CB24(buffers.third, script_cmd_grant_pickup_format, ((u8 *)&game_progress)[0x1D8]);
        fn_8025CB24(text, statistics_message_formats[6], buffers.first, buffers.second, buffers.third);
        break;
    case 7:
        fn_8025CB24(buffers.first, script_cmd_grant_pickup_format,
                    fn_8025A1A4(100.0f * ((f32)count_flags() / 119.0f)));
        fn_8025CB24(text, statistics_message_formats[7], buffers.first);
        break;
    case 8:
        fn_8025CB24(buffers.first, script_cmd_grant_pickup_format,
                    fn_8025A1A4(100.0f * ((f32)count_flags() / 119.0f)));
        fn_8025CB24(text, statistics_message_formats[8], buffers.first);
        break;
    case 9:
        fn_8025CB24(buffers.first, script_cmd_grant_pickup_format, *(u32 *)(((u8 *)&field_script_state) + 0x17A0));
        fn_8025CB24(buffers.second, script_cmd_grant_pickup_format, *(u32 *)(((u8 *)&field_script_state) + 0x17A4));
        fn_8025CB24(text, statistics_message_formats[9], buffers.first, buffers.second);
        break;
    case 10:
        fn_8025CB24(buffers.first, script_cmd_grant_pickup_format, *(s16 *)(((u8 *)&game_progress) + 0x344));
        fn_8025CB24(text, statistics_message_formats[10], buffers.first);
        break;
    case 100:
        fn_8025CB24(buffers.first, script_cmd_grant_pickup_format, *(s8 *)(script_byte_variables + 0x33));
        fn_8025CB24(text, statistics_kind100_format, buffers.first);
        break;
    }
    return text;
}

/* --- 0x8020B4AC: script opcode 0x103: post a statistics text as a message, wait for it and free it --- */

/*
 * Departure from the decomp: the task record keeps its retail
 * 0x34-byte layout (field_script_runtime_init allocates 0x180 of them in 0x4E00 bytes), so its
 * cursor at +0x1C, the posted block word at +0x2C and the block at +0x30 are guest
 * addresses (guest.h), as in script_command_parse's override; the decomp casts the u32 cursor
 * to a pointer, which truncates a host address. The post result at +0x08 is
 * field_message_post's 0/1 answer, and the four post words +0x20..+0x2C go to field_message_post as
 * the u32 words it takes. The posted block is a 0xC-byte heap allocation that the
 * receiver reads, so its text pointer at +0x08 is a guest address as well; a host
 * pointer would not fit in the block.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it reads a kind (the lbl_8034C248 sentinel float means
 * 0x7FFFFFFF, otherwise an expression, script_eval_expression), stores the cursor, builds the
 * text for that kind (script_statistics_text_build), sets the busy word at field_script_state+0x15C8,
 * allocates the block (arena_allocate_counted_list0) with the text and posts it as type 5
 * (script_command_post_object_unlinked). On a tick (flag 2) it retries the post while +0x08 is 0, logging at
 * the fifth try; once the block's state is 2 it clears the busy word, frees the text
 * (arena_free_list0) and returns 0. Flag bit 3 clears the busy word and returns 0.
 * Otherwise it returns 1.
 */

/* script_statistics_text_build is defined `char *script_statistics_text_build(s32 kind)`: it returns the
   formatted 0x96-byte message text. */

/* Script opcode 0x103 (script_opcode_table handler): post the script_statistics_text_build statistics text
 * of a script-chosen kind as a type-5 message, poll until it finishes, then free
 * the text. */
s32 script_cmd_statistics_message(u32 flags, ScriptCmdStatisticsMessageState *state) {
    u16 masked_flags;
    u8 *cursor;
    s32 value;
    ScriptCmdStatisticsMessageObject *object;
    void *text;

    masked_flags = flags;
    /* Message 1 (parse, from script_command_parse): read operands, build and post the message block. */
    if (flags & 1) {
        cursor = (u8 *)HOST(state->cursor) + 4;
        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            /* FLT_MAX in the operand stream means "no value". */
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        state->cursor = GUEST(cursor);
        /* A sentinel kind hits script_statistics_text_build's default case (unformatted text). */
        text = script_statistics_text_build(value);
        /* Busy flag (field_script_state + 0x15C8): a script message is in progress. */
        (*(FieldScriptState *)&field_script_state).paused = 1;
        object = arena_allocate_counted_list0(1, 0xC);
        if (object == 0) {
            debug_print_compiled_out(script_cmd_sennin_message1);
        }
        state->object = GUEST(object);
        object->state = 0;
        object->resource = GUEST(text);
        /* Post as type 5; +0x08 receives the field_message_post queue result, +0x20..+0x2C the post words. */
        ((void (*)(ScriptCmdStatisticsMessageState *, s32, s32, s32, s16, ScriptCmdStatisticsMessageObject *))script_command_post_object_unlinked)(state, 5, 0, 0, (*(FieldScriptState *)&field_script_state).next_id, object);
    }

    /* Message 2 (tick, from field_script_runtime_tick): retry the post until the queue accepts it, then wait for block state 2 (message finished). */
    if (masked_flags & 2) {
        object = (ScriptCmdStatisticsMessageObject *)HOST(state->object);
        if (state->handle == 0) {
            state->handle = field_message_post(state->handle_arg0, state->handle_arg1,
                                        state->handle_arg2, state->handle_arg3);
            state->retry_count++;
            if (state->retry_count == 5) {
                debug_print_compiled_out(script_cmd_sennin_message2);
            }
        } else if (object->state == 2) {
            (*(FieldScriptState *)&field_script_state).paused = 0;
            if (object->resource != 0) {
                arena_free_list0(HOST(object->resource));
                object->resource = 0;
            }
            return 0;
        }
    }

    /* Message 8 (destruct): drop the busy flag. */
    if (masked_flags & 8) {
        (*(FieldScriptState *)&field_script_state).paused = 0;
        return 0;
    }
    return 1;
}

/* --- 0x8020B670: script command: pass a vector and three numbers to the route markers (0xEC) --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte
 * layout (field_script_runtime_init allocates 0x180 of them in 0x4E00 bytes), so its cursor at
 * +0x1C is a guest address (guest.h), as in script_command_parse's override; the decomp casts
 * the u32 to a pointer, which truncates a host address.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it reads three floats and three integers (the lbl_8034C248
 * sentinel float means 0x7FFFFFFF, otherwise an expression, script_eval_expression), stores the
 * cursor, defaults missing integers to 0xFF, 0 and 0 and passes both to minimap_destination_set.
 * It returns 1 when flag bit 3 is set, otherwise 0.
 */

/* Script opcode 0xEC (script_opcode_table handler): read a float vector and three optional
 * integers (defaults 0xFF, 0, 0) and publish them through minimap_destination_set. */
/*
 * script_cmd_ec_vector_and_bytes: script command: pass a vector and three numbers to the route markers (0xEC).
 *
 * Game: reads a vector and up to three integers (defaults 0xFF, 0, 0) and hands them to
 *   minimap_destination_set in the route markers.
 * In: flags (the message: 1 parse, 2 tick, 8 end), state (the script task record; its cursor at
 *   +0x1C).
 * Out: the handler's answer to the message (field_script_runtime_tick reads it: 0 lets the script
 *   go on).
 * Side effects: whatever minimap_destination_set does with them. Steps the cursor past the command.
 * Confirmed: read from the code and the decompiled source; not traced in a run; what
 *   minimap_destination_set does is not worked out
 */
s32 script_cmd_ec_vector_and_bytes(u32 flags, ParserState *state) {
    u16 masked_flags = flags;
    u8 *cursor;
    s32 value;
    Vec3f vector;
    Components components;

    if (flags & 1) {
        cursor = (u8 *)HOST(state->cursor_1C) + 4;
        vector.x = script_eval_expression(&cursor);
        vector.y = script_eval_expression(&cursor);
        vector.z = script_eval_expression(&cursor);

        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        components.upper = value;

        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        components.middle = value;

        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        components.masked = value;

        state->cursor_1C = GUEST(cursor);
        if (components.upper == 0x7FFFFFFF) {
            /* Missing first component defaults to 0xFF, the others to 0. */
            components.upper = 0xFF;
        }
        if (components.middle == 0x7FFFFFFF) {
            components.middle = 0;
        }
        if (components.masked == 0x7FFFFFFF) {
            components.masked = 0;
        }
        minimap_destination_set(&vector, &components);
    }

    /* One-shot command: the parse call returns 0, so no record is inserted. */
    if (masked_flags & 8) {
        return 1;
    }
    return 0;
}

/* --- 0x8020B80C: script opcode 0xEB: select a ship route object through map_display_switch_ship --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout
 * (field_script_runtime_init allocates 0x180 of them in 0x4E00 bytes), so its cursor at +0x1C is a
 * guest address (guest.h), as in script_command_parse's override; the decomp casts the u32 to
 * a pointer, which truncates a host address.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it reads an integer (the lbl_8034C248 sentinel float means
 * 0x7FFFFFFF, otherwise an expression, script_eval_expression), stores the cursor and passes it
 * to map_display_switch_ship. It returns 1 when flag bit 3 is set, otherwise 0.
 */

/* Script opcode 0xEB (script_opcode_table handler): read one optional integer and select
 * that ship route object through map_display_switch_ship. */
s32 script_cmd_select_ship_map(u32 flags, ParserState* state) {
    u16 masked_flags = flags;
    u8* cursor;
    s32 value;

    if (flags & 1) {
        cursor = (u8 *)HOST(state->cursor_1C) + 4;
        if (3.4028235e38f == *(f32*)cursor) {
            cursor += 4;
            /* FLT_MAX in the operand stream means "no value". */
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        state->cursor_1C = GUEST(cursor);
        map_display_switch_ship(value);
    }

    /* One-shot command: the parse call returns 0, so no record is inserted. */
    if (masked_flags & 8) {
        return 1;
    }

    return 0;
}

/* --- 0x8020B8AC: script command: choose the ship battle setup (0xDE) --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte
 * layout (field_script_runtime_init allocates 0x180 of them in 0x4E00 bytes), so its cursor at
 * +0x1C is a guest address (guest.h), as in script_command_parse's override; the decomp casts
 * the u32 to a pointer, which truncates a host address.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it reads an integer (the lbl_8034C248 sentinel float means
 * 0x7FFFFFFF, otherwise an expression, script_eval_expression), stores the cursor and passes it
 * to ship_stats_setup_dispatch. It returns 1 when flag bit 3 is set, otherwise 0.
 */

/* Script opcode 0xDE (script_opcode_table handler): read one optional integer and pass it
 * to the battle setup selector ship_stats_setup_dispatch. */
/*
 * script_cmd_battle_setup_select: script command: choose the ship battle setup (0xDE).
 *
 * Game: reads a number and passes it to ship_stats_setup_dispatch (ship stats).
 * In: flags (the message: 1 parse, 2 tick, 8 end), state (the script task record; its cursor at
 *   +0x1C).
 * Out: the handler's answer to the message (field_script_runtime_tick reads it: 0 lets the script
 *   go on).
 * Side effects: sets the ship battle setup. Steps the cursor past the command.
 * Confirmed: read from the code and the decompiled source; not traced in a run; the
 *   callee is not worked out
 */
s32 script_cmd_battle_setup_select(u32 flags, ParserState* state) {
    u16 masked_flags = flags;
    u8* cursor;
    s32 value;

    if (flags & 1) {
        cursor = (u8 *)HOST(state->cursor_1C) + 4;
        if (3.4028235e38f == *(f32*)cursor) {
            cursor += 4;
            /* FLT_MAX in the operand stream means "no value". */
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        state->cursor_1C = GUEST(cursor);
        ship_stats_setup_dispatch(value);
    }

    /* One-shot command: the parse call returns 0, so no record is inserted. */
    if (masked_flags & 8) {
        return 1;
    }

    return 0;
}

/* --- 0x8020B94C: script command: recruit a crew member (0xDA) --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout
 * (field_script_runtime_init allocates 0x180 of them in 0x4E00 bytes), so its cursor at +0x1C is a
 * guest address (guest.h), as in script_command_parse's override; the decomp casts the u32 to
 * a pointer, which truncates a host address.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it reads an integer (the lbl_8034C248 sentinel float means
 * 0x7FFFFFFF, otherwise an expression, script_eval_expression) and stores the cursor, then
 * passes the value to flag_40f_set_with_partner. It returns 1 when flag bit 3 is set, otherwise 0.
 */

/* Script opcode 0xDA (script_opcode_table handler): read one optional integer and enable
 * that party/battle selector through flag_40f_set_with_partner. */
/*
 * script_cmd_recruit_crew: script command: recruit a crew member (0xDA).
 *
 * Game: reads a crew id and calls flag_40f_set_with_partner, which sets the "recruited" flag 0x40F
 *   + id.
 * In: flags (the message: 1 parse, 2 tick, 8 end), state (the script task record; its cursor at
 *   +0x1C).
 * Out: the handler's answer to the message (field_script_runtime_tick reads it: 0 lets the script
 *   go on).
 * Side effects: sets game flags. Steps the cursor past the command.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s32 script_cmd_recruit_crew(u32 flags, ParserState* state) {
    u16 masked_flags = flags;
    u8* cursor;
    s32 value;

    if (flags & 1) {
        cursor = (u8 *)HOST(state->cursor_1C) + 4;
        if (3.4028235e38f == *(f32*)cursor) {
            cursor += 4;
            /* FLT_MAX in the operand stream means "no value". */
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        state->cursor_1C = GUEST(cursor);
        flag_40f_set_with_partner(value);
    }

    /* One-shot command: the parse call returns 0, so no record is inserted. */
    if (masked_flags & 8) {
        return 1;
    }

    return 0;
}

/* --- 0x8020B9EC: script command: open a selection screen --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout (field_script_runtime_init
 * allocates 0x180 of them in 0x4E00 bytes), so its cursor at +0x1C is a guest
 * address (guest.h), as in script_command_parse's override; the decomp casts the u32 to a
 * pointer, which truncates a host address.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it reads an integer (the lbl_8034C248 sentinel float means
 * 0x7FFFFFFF, otherwise an expression, script_eval_expression) and stores the cursor, then
 * calls selection_screen_dispatch with the value plus 1 for values 0..4 (other values do nothing).
 * It returns 1 when flag bit 3 is set, otherwise 0.
 */

/*
 * script_cmd_selection_screen_open: script command: open a selection screen.
 *
 * Game: reads a value 0 to 4 and calls selection_screen_dispatch with 1 to 5.
 * In: flags (the message: 1 parse, 2 tick, 8 end), state (the script task record; its cursor at
 *   +0x1C).
 * Out: the handler's answer to the message (field_script_runtime_tick reads it: 0 lets the script
 *   go on).
 * Side effects: opens the screen. Steps the cursor past the command.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s16 script_cmd_selection_screen_open(u32 flags, ParserState *state) {
    u16 masked_flags = flags;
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

        switch (value) {
        case 0:
            selection_screen_dispatch(1);
            break;
        case 1:
            selection_screen_dispatch(2);
            break;
        case 2:
            selection_screen_dispatch(3);
            break;
        case 3:
            selection_screen_dispatch(4);
            break;
        case 4:
            selection_screen_dispatch(5);
            break;
        }
    }

    return (s16)((masked_flags & 8) >> 3);
}

/* --- 0x8020BAE0: script command: hide the sailing panel --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout (field_script_runtime_init
 * allocates 0x180 of them in 0x4E00 bytes), so its cursor at +0x1C is a guest
 * address (guest.h), as in script_command_parse's override; the decomp casts the u32 to a
 * pointer, which truncates a host address.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it reads an integer (the lbl_8034C248 sentinel float means
 * 0x7FFFFFFF, otherwise an expression, script_eval_expression) and stores the cursor, then
 * calls sailing_panel_set_step_kind(8) for 0 and sailing_panel_set_step_kind(5) otherwise. It returns 1 when flag
 * bit 3 is set, otherwise 0.
 */

/*
 * script_cmd_sailing_panel_hide: script command: hide the sailing panel.
 *
 * Game: reads a value: 0 hides the panel at once (step kind 8), anything else slides it out (kind
 *   5).
 * In: flags (the message: 1 parse, 2 tick, 8 end), state (the script task record; its cursor at
 *   +0x1C).
 * Out: the handler's answer to the message (field_script_runtime_tick reads it: 0 lets the script
 *   go on).
 * Side effects: sets the sailing panel state. Steps the cursor past the command.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s16 script_cmd_sailing_panel_hide(u32 flags, ParserState* state) {
    u16 masked_flags = flags;
    u8* cursor;
    s32 value;

    if (flags & 1) {
        cursor = (u8 *)HOST(state->cursor_1C) + 4;
        if (3.4028235e38f == *(f32*)cursor) {
            cursor += 4;
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        state->cursor_1C = GUEST(cursor);

        if ((u32)value == 0) {
            sailing_panel_set_step_kind(8);
        } else {
            sailing_panel_set_step_kind(5);
        }
    }

    return (s16)((masked_flags & 8) >> 3);
}

/* --- 0x8020BB8C: script command: show the sailing panel --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout (field_script_runtime_init
 * allocates 0x180 of them in 0x4E00 bytes), so its cursor at +0x1C is a guest
 * address (guest.h), as in script_command_parse's override; the decomp casts the u32 to a
 * pointer, which truncates a host address.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it reads an integer (the lbl_8034C248 sentinel float means
 * 0x7FFFFFFF, otherwise an expression, script_eval_expression) and stores the cursor, then
 * calls sailing_panel_set_step_kind(7) for 0 and sailing_panel_set_step_kind(4) otherwise. It returns 1 when flag
 * bit 3 is set, otherwise 0.
 */

/*
 * script_cmd_sailing_panel_show: script command: show the sailing panel.
 *
 * Game: reads a value: 0 shows the panel at once (step kind 7), anything else slides it in (kind
 *   4).
 * In: flags (the message: 1 parse, 2 tick, 8 end), state (the script task record; its cursor at
 *   +0x1C).
 * Out: the handler's answer to the message (field_script_runtime_tick reads it: 0 lets the script
 *   go on).
 * Side effects: sets the sailing panel state. Steps the cursor past the command.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s16 script_cmd_sailing_panel_show(u32 flags, ParserState *state) {
    u16 masked_flags = flags;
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

        if ((u32)value == 0) {
            sailing_panel_set_step_kind(7);
        } else {
            sailing_panel_set_step_kind(4);
        }
    }

    return (s16)((masked_flags & 8) >> 3);
}

/* --- 0x8020BC38: script command: hide the camera angle and altitude panels --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout (field_script_runtime_init
 * allocates 0x180 of them in 0x4E00 bytes), so its cursor at +0x1C is a guest
 * address (guest.h), as in script_command_parse's override; the decomp casts the u32 to a
 * pointer, which truncates a host address.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it reads an integer (the lbl_8034C248 sentinel float means
 * 0x7FFFFFFF, otherwise an expression, script_eval_expression) and stores the cursor, then
 * calls camera_angle_panel_set_step_kind(8) and altitude_panel_set_step_kind(8) for 0, or camera_angle_panel_set_step_kind(3) and
 * altitude_panel_set_step_kind(1) otherwise. It returns 1 when flag bit 3 is set, otherwise 0.
 */

/*
 * script_cmd_flight_panels_hide: script command: hide the camera angle and altitude panels.
 *
 * Game: reads a value: 0 hides both at once (kind 8 each), anything else slides them out (camera
 *   angle kind 3, altitude kind 1).
 * In: flags (the message: 1 parse, 2 tick, 8 end), state (the script task record; its cursor at
 *   +0x1C).
 * Out: the handler's answer to the message (field_script_runtime_tick reads it: 0 lets the script
 *   go on).
 * Side effects: sets both panels' states. Steps the cursor past the command.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s16 script_cmd_flight_panels_hide(u32 flags, ParserState *state) {
    u16 masked_flags = flags;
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

        if ((u32)value == 0) {
            camera_angle_panel_set_step_kind(8);
            altitude_panel_set_step_kind(8);
        } else {
            camera_angle_panel_set_step_kind(3);
            altitude_panel_set_step_kind(1);
        }
    }

    return (s16)((masked_flags & 8) >> 3);
}

/* --- 0x8020BCF4: script command: show the camera angle and altitude panels --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout (field_script_runtime_init
 * allocates 0x180 of them in 0x4E00 bytes), so its cursor at +0x1C is a guest
 * address (guest.h), as in script_command_parse's override; the decomp casts the u32 to a
 * pointer, which truncates a host address.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it reads an integer (the lbl_8034C248 sentinel float means
 * 0x7FFFFFFF, otherwise an expression, script_eval_expression) and stores the cursor, then
 * calls camera_angle_panel_set_step_kind(7) and altitude_panel_set_step_kind(7) for 0, or altitude_panel_set_step_kind(0) and
 * camera_angle_panel_set_step_kind(2) otherwise. It returns 1 when flag bit 3 is set, otherwise 0.
 */

/*
 * script_cmd_flight_panels_show: script command: show the camera angle and altitude panels.
 *
 * Game: reads a value: 0 shows both at once (kind 7 each), anything else slides them in (camera
 *   angle kind 2, altitude kind 0).
 * In: flags (the message: 1 parse, 2 tick, 8 end), state (the script task record; its cursor at
 *   +0x1C).
 * Out: the handler's answer to the message (field_script_runtime_tick reads it: 0 lets the script
 *   go on).
 * Side effects: sets both panels' states. Steps the cursor past the command.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s16 script_cmd_flight_panels_show(u32 flags, ParserState *state) {
    u16 masked_flags = flags;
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

        if ((u32)value == 0) {
            camera_angle_panel_set_step_kind(7);
            altitude_panel_set_step_kind(7);
        } else {
            altitude_panel_set_step_kind(0);
            camera_angle_panel_set_step_kind(2);
        }
    }

    return (s16)((masked_flags & 8) >> 3);
}

/* --- 0x8020BDB0: script command: fade a sound's volume --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout (field_script_runtime_init
 * allocates 0x180 of them in 0x4E00 bytes), so its cursor at +0x1C is a guest
 * address (guest.h), as in script_command_parse's override; the decomp casts the u32 to a
 * pointer, which truncates a host address.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it reads three integers (the lbl_8034C248 sentinel float means
 * 0x7FFFFFFF, otherwise an expression, script_eval_expression), stores the cursor and passes
 * them to sound_handle_fade_volume. It returns 1 when flag bit 3 is set, otherwise 0.
 */

/*
 * script_cmd_sound_fade_volume: script command: fade a sound's volume.
 *
 * Game: reads three integers and passes them to sound_handle_fade_volume.
 * In: flags (the message: 1 parse, 2 tick, 8 end), state (the script task record; its cursor at
 *   +0x1C).
 * Out: the handler's answer to the message (field_script_runtime_tick reads it: 0 lets the script
 *   go on).
 * Side effects: starts the fade. Steps the cursor past the command.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s16 script_cmd_sound_fade_volume(u32 flags, ParserState *state) {
    u16 masked_flags = flags;
    u8 *cursor;
    u32 first;
    s32 second;
    s32 third;
    s32 value;

    if (flags & 1) {
        cursor = (u8 *)HOST(state->cursor_1C) + 4;
        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        first = value;

        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        second = value;

        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        third = value;

        state->cursor_1C = GUEST(cursor);
        sound_handle_fade_volume((u32)first, second, third);
    }

    if (masked_flags & 8) {
        return 1;
    }
    return 0;
}

/* --- 0x8020BEE8: script command: grant an item or money once and run the pickup script --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte
 * layout (field_script_runtime_init allocates 0x180 of them in 0x4E00 bytes), so its cursor at
 * +0x1C is a guest address (guest.h), as in script_command_parse's override; the decomp casts
 * the u32 to a pointer, which truncates a host address. The return stack at
 * field_script_state+0x187C keeps its retail four-byte slots (field_script_state keeps its
 * retail layout, config/data_layouts.json), so the cursor is pushed as it is. The
 * cursor then moves to the script at script_messages_constants+0xC04 (lbl_802D6218+0x34, a
 * retail-image script, config/data_layouts.json), whose guest address is its
 * retail address.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it reads an item (below 0x200; otherwise money) and an event bit
 * (the lbl_8034C248 sentinel float means 0x7FFFFFFF, otherwise an expression,
 * script_eval_expression), stores the cursor and sets the busy word at field_script_state+0x15C8.
 * When the event bit in event_flag_bits is already set it formats the "already taken"
 * message. Otherwise, when the stock is below its cap (99 items, 99999999 money),
 * it formats the found message, sets the bit, grants up to one (inventory_add_item or
 * game_progress+0x34C) and plays the pickup effect (script_object_queue_tag12, script_object_queue_tag0a,
 * script_object_queue_tag03, script_object_queue_tag13); at the cap it formats the "full" message. Each path
 * shows the message (script_message_show_text), pushes the cursor on the return stack and
 * continues in the pickup script. It always returns 0.
 */

static inline s32 flag_set(u32 word, u32 slot)
{
    s32 owned = event_flag_bits[word] & (1 << (slot & 0x1F));
    return owned != 0;
}

s32 script_cmd_grant_pickup(u32 flags, ParserState *state)
{
    char *message_base;
    char amount[24];
    char text[64]; /* skies: language: 24 in retail; the European "%s gold" is longer */
    Vec3f position;
    u8 *cursor;
    s32 value;
    s32 first;
    u32 count;
    u32 second;
    u32 word;
    s32 owned;
    s32 enough;
    s32 gain;
    s32 i;
    f32 height;

    message_base = script_messages_constants;
    if (flags & 1) {
        cursor = (u8 *)HOST(state->cursor_1C);
        cursor += 4;
        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        first = (u16)value;

        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        second = (u16)value;
        state->cursor_1C = GUEST(cursor);

        if (first < 0x200) {
            count = inventory_owned_count((s16)first);
            fn_8025CB24(amount, script_cmd_grant_pickup_format, 1);
            fn_8025CB24(text, (char *)skies_language_string(pickup_item_amount_format), amount); /* skies: language */
        } else {
            fn_8025CB24(amount, script_cmd_grant_pickup_format, 1);
            fn_8025CB24(text, (char *)skies_language_string(pickup_other_amount_format), amount); /* skies: language */
            count = *(u32 *)(((u8 *)&game_progress) + 0x34C);
        }

        word = second >> 5;
        (*(FieldScriptState *)&field_script_state).paused = 1;
        owned = flag_set(word, second);
        if (owned == 1) {
            script_object_queue_tag12(0xFFFF, 1, 0, 100);
            script_object_queue_tag20(0xFFFF, 1, 0x7FFFFFFF, 100, 1, 5.0f);
            if (first < 0x200) {
                award_message_print((char *)skies_language_string(message_base + 0xD40), item_data_row((s16)first), text);
            } else {
                award_message_print((char *)skies_language_string(message_base + 0xD78), text);
            }
            script_message_show_text(script_award_message_text);
            (*(FieldScriptState *)&field_script_state).stack_187C[++(*(FieldScriptState *)&field_script_state).count_187A] = state->cursor_1C;
            state->cursor_1C = GUEST(message_base + 0xC04);
        } else {
            enough = 0;
            if (first < 0x200) {
                if (count < 99) {
                    enough = 1;
                }
            } else if (count < 99999999) {
                enough = 1;
            }
            if (enough) {
                if (first < 0x200) {
                    if (count + 1 > 99) {
                        gain = 99 - count;
                    } else {
                        gain = 1;
                    }
                } else {
                    if (count + 1 > 99999999) {
                        gain = 99999999 - count;
                    } else {
                        gain = 1;
                    }
                }
                if (first < 0x200) {
                    award_message_print((char *)skies_language_string(message_base + 0xDA8), item_data_row((s16)first), text);
                } else {
                    award_message_print((char *)skies_language_string(message_base + 0xDC8), text);
                }
                script_message_show_text(script_award_message_text);
                event_flag_bits[word] |= 1 << (second & 0x1F);
                if (first < 0x200) {
                    for (i = 0; i < gain; i++) {
                        inventory_add_item(first);
                    }
                } else {
                    *(u32 *)(((u8 *)&game_progress) + 0x34C) += gain;
                }
                script_object_queue_tag12(0xFFFF, 1, 0, 100);
                height = 0.005493164f * (f32)*(s32 *)(((u8 *)&live_camera) + 0x20);
                position.x = position.z = 0.0f;
                position.y = height;
                script_object_queue_tag0a(0xFFFF, &position, 5, 2, 0x7FFFFFFF, 200);
                script_object_queue_tag03(0xFFFF, 1);
                script_object_queue_tag13(0xFFFF, 0x32, 0x7FFFFFFF, 100);
            } else {
                script_object_queue_tag12(0xFFFF, 1, 0, 100);
                if (first < 0x200) {
                    award_message_print((char *)skies_language_string(message_base + 0xDE4), item_data_row((s16)first), text);
                } else {
                    award_message_print((char *)skies_language_string(message_base + 0xE20), text);
                }
                script_message_show_text(script_award_message_text);
            }
            (*(FieldScriptState *)&field_script_state).stack_187C[++(*(FieldScriptState *)&field_script_state).count_187A] = state->cursor_1C;
            state->cursor_1C = GUEST(message_base + 0xC04);
        }
    }
    return 0;
}

/* --- 0x8020C390: script opcode OP TREASURE: open a chest and grant its reward --- */

#define HAS_SPECIAL_ROUTE(state)                                                           \
    (((state)->mode_04 == 0x1C && (state)->code_08 == 0x62) ||                             \
     ((state)->mode_04 == 0x7A && (state)->code_08 == 0x61) ||                             \
     ((state)->mode_04 == 0x7D && (state)->code_08 == 0x61) ||                             \
     ((state)->mode_04 == 0x7D && (state)->code_08 == 0x62) ||                             \
     ((state)->mode_04 == 0x7D && (state)->code_08 == 0x64))

#define POOL(offset) (script_messages_constants + (offset))

#define pool_rewards_3A0 ((const RewardEntry *)POOL(0x3A0))

#define pool_script_C04 POOL(0xC04)

#define pool_script_C80 POOL(0xC80)

#define pool_text_D40 ((char *)skies_language_string(POOL(0xD40))) /* skies: language */

#define pool_text_D78 ((char *)skies_language_string(POOL(0xD78))) /* skies: language */

#define pool_text_DA8 ((char *)skies_language_string(POOL(0xDA8))) /* skies: language */

#define pool_text_DC8 ((char *)skies_language_string(POOL(0xDC8))) /* skies: language */

#define pool_text_DE4 ((char *)skies_language_string(POOL(0xDE4))) /* skies: language */

#define pool_text_E20 ((char *)skies_language_string(POOL(0xE20))) /* skies: language */

#define pool_text_E5C POOL(0xE5C)

/*
 * Departure from the decomp: the decomp includes a header generated from the retail image to
 * define the scpteve.c .rodata pool as private copies, which a build without a disc
 * cannot compile and which have no guest address; the override reads the pool where
 * the retail image keeps it, at script_messages_constants + its retail offsets, as script_cmd_grant_pickup's
 * override does. The task record keeps its retail 0x34-byte layout, so its cursor at
 * +0x1C is a guest address (guest.h); the decomp cast the u32 to a pointer, which
 * truncates a host address. The cursor moves to the pool's scripts by their guest
 * addresses, their retail addresses; the return stack at field_script_state+0x187C keeps
 * its retail four-byte slots, so the cursor is pushed as it is. The chest actor
 * (actor_find_by_id, a 0x270-byte payload) keeps its retail layout, so its field record
 * (+0x1C8) and the record's parameter list (+0x10, model_data.h) are guest
 * addresses, read through HOST().
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * On parse (flag 1) it reads a chest actor id (the 3.4028235e+38 sentinel float means
 * 0x7FFFFFFF, otherwise an expression, script_eval_expression) and looks up the reward (item and
 * count, or gold) by the record's planner slot (parameter word 8 when the record has
 * more than 8 words). With the chest's collected flag (0x800 + slot in event_flag_bits)
 * already set it formats the "already taken" message. Otherwise, below the cap (99
 * items, 99999999 gold) it formats the found message, sets the flag, grants up to the
 * cap and plays the pickup effect; at the cap it formats the "full" message. Each path
 * shows the message (script_message_show_text), pushes the cursor on the return stack and continues
 * in the plain chest script, or in the special-route one (party_route modes). It
 * always returns 0.
 */

/* The scpteve.c .rodata pool in the retail image (see the header comment). */
/* Byte view: the typed field read (f32)state.field_20 colours the
 * conversion FPRs differently (8 differ), as in the twin script_cmd_grant_pickup. */

static inline s32 treasure_collected(u32 word, u32 slot) {
    s32 owned = event_flag_bits[word] & (1 << (slot & 0x1F));
    return owned != 0;
}

/* scpteve.c .rodata pool (retail script_messages_constants + 0x000..0xE70), read in the retail
 * image at its retail offsets: the reward table (+0x3A0, script_unlock_choices + 0xA8, retail
 * words in host order), the two embedded scripts (+0xC04 and +0xC80, lbl_802D6218 +
 * 0x34 and + 0xB0, code words in host order, config/data_layouts.json) and the
 * message templates (bytes). */

s32 script_cmd_treasure(u32 flags, ParserState *state) {
    u8 *cursor;
    u32 word_offset;
    s32 planner_slot;
    s32 actor_id;
    s32 command_id;
    s32 requested_amount;
    s32 index;
    u32 available;
    s32 amount;
    s32 parsed;
    s32 valid;
    s32 active;
    s32 special;
    u32 bit_index;
    GuestPtr next_cursor;
    f32 height;
    char first[0x18];
    char second[64]; /* skies: language: 0x18 in retail; the European "%s gold" is longer */
    Vec3f vector;

    if ((flags & 1) != 0) {

        cursor = (u8 *)HOST(state->cursor_1C);
        cursor += 4;
        if (3.4028235e+38f == *(f32 *)cursor) {
            cursor += 4;
            parsed = 0x7FFFFFFF;
        } else {
            parsed = ppc_fctiwz(script_eval_expression(&cursor));
        }
        actor_id = (u16)parsed;
        state->cursor_1C = GUEST(cursor);

        {
            FieldActor *actor;
            PlannerSelector *selector;
            actor = actor_find_by_id(actor_id);
            if (actor == 0) {
                debug_print_compiled_out(pool_text_E5C);
            }
            selector = (PlannerSelector *)HOST(((PlannerInfo *)HOST(actor->input))->selector_10);
            if (selector->type_00 > 8) {
                planner_slot = selector->value_24;
            } else {
                planner_slot = 0;
            }
        }

        {
            const RewardEntry *choice = pool_rewards_3A0;
            command_id = choice[planner_slot].item;
            requested_amount = choice[planner_slot].count;
        }
        if (command_id < 0x200) {
            available = inventory_owned_count((s16)command_id);
            fn_8025CB24(first, "%d", requested_amount);
            fn_8025CB24(second, (char *)skies_language_string(pickup_item_amount_format), first); /* skies: language */
        } else {
            fn_8025CB24(first, "%d", requested_amount);
            fn_8025CB24(second, (char *)skies_language_text_at(0x8034C27C, "%s gold"), first); /* skies: language */
            available = game_progress.gold;
        }

        bit_index = (u32)planner_slot + 0x800U;
        word_offset = (bit_index >> 5);
        (*(FieldScriptState *)&field_script_state).paused = 1;
        active = treasure_collected(word_offset, bit_index);
        if (active == 1) {
            if (command_id < 0x200) {
                award_message_print(pool_text_D40, item_data_row((s16)command_id),
                            second);
            } else {
                award_message_print(pool_text_D78, second);
            }
            script_message_show_text(script_award_message_text);

            (*(FieldScriptState *)&field_script_state).stack_187C[++(*(FieldScriptState *)&field_script_state).count_187A] = state->cursor_1C;

            if (HAS_SPECIAL_ROUTE(&party_route)) {
                script_prerequisite_queue(0xFFFF);
                if (party_route.mode_04 == 0x1C && party_route.code_08 == 0x62) {
                    script_object_queue_tag12(0xFFFF, 1, 0, 100);
                }
                state->cursor_1C = GUEST(pool_script_C80);
            } else {
                script_object_queue_tag12(0xFFFF, 1, 0, 100);
                script_object_queue_tag20(0xFFFF, 1, 0x7FFFFFFF, 100, 1, 5.0f);
                state->cursor_1C = GUEST(pool_script_C04);
            }
        } else {

            valid = 0;
            if (command_id < 0x200) {
                if ((u32)available < 0x63) {
                    valid = 1;
                }
            } else if ((u32)available < 0x05F5E0FF) {
                valid = 1;
            }

            if (valid != 0) {
                amount = requested_amount;
                if (command_id < 0x200) {
                    if ((u32)(available + amount) > 0x63) {
                        amount = 0x63 - available;
                    } else {
                        amount = requested_amount;
                    }
                } else if ((u32)(available + amount) > 0x05F5E0FF) {
                    amount = 0x05F5E0FF - available;
                } else {
                    amount = requested_amount;
                }

                if (command_id < 0x200) {
                    award_message_print(pool_text_DA8, item_data_row((s16)command_id),
                                second);
                } else {
                    award_message_print(pool_text_DC8, second);
                }
                script_message_show_text(script_award_message_text);
                event_flag_bits[word_offset] |= 1 << (bit_index & 0x1F);

                if (command_id < 0x200) {
                    index = 0;
                    while (index < amount) {
                        inventory_add_item((s16)command_id);
                        index++;
                    }
                } else {
                    game_progress.gold += amount;
                }

                script_object_queue_tag13(actor_id, 0, 0x7FFFFFFF, 100);
                if (HAS_SPECIAL_ROUTE(&party_route)) {
                    script_prerequisite_queue(0xFFFF);
                    if (party_route.mode_04 == 0x1C && party_route.code_08 == 0x62) {
                        script_object_queue_tag12(0xFFFF, 1, 0, 100);
                    }
                } else {
                    script_object_queue_tag12(0xFFFF, 1, 0, 100);
                    height = 0.005493164f * (f32)*(s32 *)(((u8 *)&live_camera) + 0x20);
                    vector.x = vector.z = 0.0f;
                    vector.y = height;
                    script_object_queue_tag0a(0xFFFF, &vector, 5, 2, 0x7FFFFFFF, 200);
                    script_object_queue_tag03(0xFFFF, 1);
                    script_object_queue_tag13(0xFFFF, 0x32, 0x7FFFFFFF, 100);
                }
                script_task_queue_tag0d(actor_id);
            } else {
                if (HAS_SPECIAL_ROUTE(&party_route)) {
                    script_prerequisite_queue(0xFFFF);
                    if (party_route.mode_04 == 0x1C && party_route.code_08 == 0x62) {
                        script_object_queue_tag12(0xFFFF, 1, 0, 100);
                    }
                } else {
                    script_object_queue_tag12(0xFFFF, 1, 0, 100);
                }
                if (command_id < 0x200) {
                    award_message_print(pool_text_DE4, item_data_row((s16)command_id),
                                second);
                } else {
                    award_message_print(pool_text_E20, second);
                }
                script_message_show_text(script_award_message_text);
            }

            (*(FieldScriptState *)&field_script_state).stack_187C[++(*(FieldScriptState *)&field_script_state).count_187A] = state->cursor_1C;
            special = HAS_SPECIAL_ROUTE(&party_route);
            next_cursor = GUEST(pool_script_C04);
            if (special != 0) {
                next_cursor = GUEST(pool_script_C80);
            }
            state->cursor_1C = next_cursor;
        }
    }
    return 0;
}

/* --- 0x8020CBA4: script command: award a fixed item once and run its pickup script --- */

/*
 * Departure from the decomp: the return stack at field_script_state+0x187C keeps its
 * retail four-byte slots (field_script_state keeps its retail layout,
 * config/data_layouts.json), and the task record keeps its retail 0x34-byte layout
 * (field_script_runtime_init allocates 0x180 of them in 0x4E00 bytes), so the record's cursor at
 * +0x1C is a guest address (guest.h) and is pushed onto the stack as it is. The
 * cursor then moves to the script embedded in award_item_script_template, whose guest address is
 * its retail address.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) decodes the selector and the event index and commits the cursor,
 * then calls sound_effect_start_keep(0, 1, 0xB, 1). It returns when event bit 0xA00 + index is
 * already set in event_flag_bits. Otherwise it picks the item for the selector (0x121,
 * 0x103 or 0x122; any other selector leaves it unset, as in retail), sets the bit,
 * spawns the pickup effect at the stored bearing (script_prerequisite_queue, script_object_queue_tag0a,
 * script_object_queue_tag03, script_object_queue_tag13), writes the leader's three angles as float words into the
 * template, formats the item name message (fn_8025CB24, script_message_show_text), grants the item
 * (inventory_add_item), pushes the cursor on the return stack and continues in the template.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

static inline s32 script_cmd_award_fixed_item_flag_set(u32 word, int slot_wide)
{
    u16 slot = (u16)slot_wide; /* skies: narrowed on entry, as on PowerPC */
    s32 owned = event_flag_bits[word] & (1 << (slot & 0x1F));

    return owned != 0;
}

s32 script_cmd_award_fixed_item(u32 flags, ParserState *state)
{
    u8 *cursor;
    s32 object_id;
    s32 first;
    s32 second;
    Object *object;
    f32 values[3];
    u32 index;
    u32 bit;
    u32 word;
    int owned;
    f32 converted;

    if ((flags & 1) != 0) {
        cursor = (u8 *)HOST(state->cursor_1C);
        cursor += 4;
        if (3.4028235e+38f == *(f32 *)cursor) {
            cursor += 4;
            first = 0x7FFFFFFF;
        } else {
            first = ppc_fctiwz(script_eval_expression(&cursor));
        }
        if (3.4028235e+38f == *(f32 *)cursor) {
            cursor += 4;
            second = 0x7FFFFFFF;
        } else {
            second = ppc_fctiwz(script_eval_expression(&cursor));
        }
        state->cursor_1C = GUEST(cursor);

        ((void (*)(u32, u32, u32, u32))sound_effect_start_keep)(0, 1, 0xB, 1);
        index = (u32)(second + 0xA00);
        word = index >> 5;
        bit = 1 << (index & 0x1F);
        owned = script_cmd_award_fixed_item_flag_set(word, index);
        if (owned == 1) {
            return 0;
        }

        /* Retail leaves object_id unset for any other selector. */
        switch (first) {
        case 0:
            object_id = 0x121;
            break;
        case 1:
            object_id = 0x103;
            break;
        case 2:
            object_id = 0x122;
            break;
        }

        event_flag_bits[word] |= bit;
        script_prerequisite_queue(0xFFFF);

        values[1] = 0.005493164f * (f32)live_camera.rotation_y_s32;
        values[2] = 0.0f;
        values[0] = 0.0f;
        script_object_queue_tag0a(0xFFFF, values, 5, 2, 0x7FFFFFFF, 200);
        script_object_queue_tag03(0xFFFF, 3);
        script_object_queue_tag13(0xFFFF, 0x32, 0x7FFFFFFF, 0x64);

        object = actor_find_by_id(0xFFFF);
        converted = 0.005493164f * (f32)object->field_44;
        award_item_script_template.field_7C = *(u32 *)&converted;
        converted = 0.005493164f * (f32)object->field_48;
        award_item_script_template.field_88 = *(u32 *)&converted;
        converted = 0.005493164f * (f32)object->field_4C;
        award_item_script_template.field_94 = *(u32 *)&converted;
        award_message_print((char *)skies_language_string(fixed_item_award_format), item_data_row(object_id)); /* skies: language */
        script_message_show_text(script_award_message_text);
        inventory_add_item(object_id);
        (*(RuntimeGlobal *)&field_script_state).return_cursors[++(*(RuntimeGlobal *)&field_script_state).depth_187A] = state->cursor_1C;
        state->cursor_1C = GUEST(&award_item_script_template);
    }
    return 0;
}

/* --- 0x8020CEB4: script opcode 0x98: reset listed actors and their partners to their stored pose --- */

#define INFO(object) ((RouteInfo *)HOST((object)->info_1C8))

#define SELECTOR(object) ((struct RouteSelector *)HOST(INFO(object)->selector_10))

#define RESOURCE(object) ((RouteResource *)HOST((object)->resource_1BC))

#define POSITION(object) ((Vec3f *)HOST(RESOURCE(object)->position_18))

#define ROTATION(object) ((Vec3s32 *)HOST(RESOURCE(object)->rotation_20))

/*
 * Departure from the decomp: the task record keeps its retail
 * 0x34-byte layout (field_script_runtime_init allocates 0x180 of them in 0x4E00 bytes), so its
 * cursor at +0x1C is a guest address (guest.h), as in script_command_parse's override; the
 * decomp's `u8 *` member would move to +0x20 on a 64-bit host. The actors (0x270-byte
 * payloads) keep their retail layout, so their volume list (+0x1BC) and field record
 * (+0x1C8) slots hold guest addresses, as do the record's parameter list (+0x10) and
 * the volume list header's position and rotation pointers (+0x18, +0x20; retail
 * layout, as collision_list_build_attach builds it); all are read through HOST().
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * On parse (flag 1) it reads the count word after the opcode, then for each entry
 * reads an actor identifier (the lbl_8034C248 sentinel float means 0x7FFFFFFF,
 * otherwise an expression, script_eval_expression), copies the pose stored in the actor's info
 * block (+0x1C8) into its position, angles (scaled by lbl_8034C28C) and transform
 * resource and reapplies it (collision_list_update_world), then does the same for the partner its
 * selector names (type above 8) or actor 0. It stores the final cursor and returns 1
 * when flag bit 3 is set, otherwise 0.
 */

/* Script opcode 0x98 (script_opcode_table handler): for each listed actor id, reset the
 * actor and its selector-linked partner to the pose stored in info_1C8 and
 * reapply the transform resource. */
s32 script_cmd_reset_actor_poses(u32 flags, ParserState *state)
{
    u16 masked_flags = flags;
    u8 *cursor;
    u8 *values;
    u32 count;
    u32 i;
    s32 value;
    s32 secondary_value;
    u16 identifier;
    RouteObject *object;
    f32 scale;
    f32 sentinel;

    if ((flags & 1) != 0) {
        cursor = (u8 *)HOST(state->cursor_1C);
        i = 0;
        sentinel = 3.4028235e38f;
        /* 65536 / 360: degrees to 16-bit angle units. */
        scale = 182.04445f;
        values = (cursor += 4);
        cursor += 4;
        count = *(u32 *)values;

        for (; i < count; i++) {
            if (sentinel == *(f32 *)cursor) {
                cursor += 4;
                value = 0x7FFFFFFF;
            } else {
                value = ppc_fctiwz(script_eval_expression(&cursor));
            }

            identifier = (u16)value;
            /* Lookup results are not null-checked (retail). */
            object = actor_script_target(actor_find_by_id(identifier));
            object->field_038 = INFO(object)->field_44;
            object->field_03C = INFO(object)->field_48;
            object->field_040 = INFO(object)->field_4C;
            object->field_044 = (s32)(scale * INFO(object)->field_50);
            object->field_048 = (s32)(scale * INFO(object)->field_54);
            object->field_04C = (s32)(scale * INFO(object)->field_58);
            object->field_104 = object->field_038;
            object->field_108 = object->field_03C;
            object->field_10C = object->field_040;
            POSITION(object)->x = object->field_038;
            POSITION(object)->y = object->field_03C;
            POSITION(object)->z = object->field_040;
            ROTATION(object)->x = object->field_044;
            ROTATION(object)->y = object->field_048;
            ROTATION(object)->z = object->field_04C;
            collision_list_update_world(RESOURCE(object));

            /* Partner id: selector value for types above 8, otherwise id 0. */
            if (SELECTOR(object)->type > 8) {
                secondary_value = SELECTOR(object)->value_24;
            } else {
                secondary_value = 0;
            }
            identifier = (u16)secondary_value;
            object = actor_script_target(actor_find_by_id(identifier));
            object->field_038 = INFO(object)->field_44;
            object->field_03C = INFO(object)->field_48;
            object->field_040 = INFO(object)->field_4C;
            object->field_044 = (s32)(scale * INFO(object)->field_50);
            object->field_048 = (s32)(scale * INFO(object)->field_54);
            object->field_04C = (s32)(scale * INFO(object)->field_58);
            object->field_104 = object->field_038;
            object->field_108 = object->field_03C;
            object->field_10C = object->field_040;
            POSITION(object)->x = object->field_038;
            POSITION(object)->y = object->field_03C;
            POSITION(object)->z = object->field_040;
            ROTATION(object)->x = object->field_044;
            ROTATION(object)->y = object->field_048;
            ROTATION(object)->z = object->field_04C;
            collision_list_update_world(RESOURCE(object));
        }
        state->cursor_1C = GUEST(cursor);
    }

    /* One-shot command: the parse call returns 0, so no record is inserted. */
    if ((masked_flags & 8) != 0) {
        return 1;
    }
    return 0;
}

/* --- 0x8020D1C0: script command: store the warp entry ids --- */

/*
 * Departure from the decomp: the task record keeps
 * its retail 0x34-byte layout (field_script_runtime_init allocates 0x180 of them in 0x4E00 bytes),
 * so its cursor at +0x1C is a guest address (guest.h), as in script_command_parse's override;
 * the decomp reads the slot as a host pointer, which takes the cursor and the next
 * word as one address.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On the parse message (bit 0) it reads the command's operands after the command
 * word, stores the cursor back and hands the operands to warp_entry_ids_set.
 */

/*
 * script_cmd_set_warp_entry_ids: script command: store the warp entry ids.
 *
 * Game: reads the ids and stores them for the next area change.
 * In: flags (the message: 1 parse, 2 tick, 8 end), state (the script task record; its cursor at
 *   +0x1C).
 * Out: the handler's answer to the message (field_script_runtime_tick reads it: 0 lets the script
 *   go on).
 * Side effects: writes the stored ids. Steps the cursor past the command.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s32 script_cmd_set_warp_entry_ids(u32 flags, void *state) {
    u8 *cursor;
    s32 first;
    s32 second;
    u16 masked_flags = flags;

    if (flags & 1) {
        cursor = (u8 *)HOST(*(GuestPtr *)((u8 *)state + 0x1C)) + 4;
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

        warp_entry_ids_set(first, second);
        *(GuestPtr *)((u8 *)state + 0x1C) = GUEST(cursor);
    }

    if (masked_flags & 8) {
        return 1;
    }
    return 0;
}

/* --- 0x8020D2A8: script command, type 8 tag 3: create objects for a list of identifiers and wait for their posts --- */

/*
 * Departure from the decomp: the task record keeps
 * its retail 0x34-byte layout (field_script_runtime_init allocates 0x180 of them in 0x4E00 bytes),
 * so its cursor at +0x1C, the posted object word at +0x2C and the object at +0x30
 * are guest addresses (guest.h), as in script_command_parse's override; the decomp's `u8 *`
 * cursor would move every later field on a 64-bit host. The post result at +0x08 is
 * field_message_post's 0/1 answer, and the four post words +0x20..+0x2C go to field_message_post
 * as the u32 words it takes, so the message queue receives the object's guest
 * address.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it reads a value (the lbl_8034C248 sentinel float means
 * 0x7FFFFFFF, otherwise an expression, script_eval_expression) and a count; for each identifier
 * it allocates a 0x44-byte object (arena_allocate_counted_list0) with the identifier and the value,
 * posts it as type 8 tag 3 (script_command_post_object_unlinked) and inserts the record (script_task_record_insert). It
 * stores the final cursor and returns 0. On a tick (flag 2) it retries the post
 * while +0x08 is 0, logging at the fifth try, and returns 0 once the object's state
 * is 2. Otherwise it returns 1.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

s32 script_cmd_create_type8_tag3(int flags_wide, ScriptCmdCreateType8Tag3State *state)
{
    u16 flags = (u16)flags_wide; /* skies: narrowed on entry, as on PowerPC */
    u16 masked_flags;
    u8 *cursor;
    u8 *values;
    s32 value;
    ScriptCmdCreateType8Tag3Object *object;
    s32 count;
    s32 index;
    s32 first_value;
    f32 sentinel;
    f32 first_sentinel;

    masked_flags = flags;

    if (flags & 1) {
        first_sentinel = 3.4028235e38f;
        cursor = (u8 *)HOST(state->cursor_1C) + 4;
        if (first_sentinel == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        first_value = value;

        sentinel = 3.4028235e38f;
        values = cursor;
        cursor += 4;
        count = *(s32 *)values;
        for (index = 0; index < count; index++) {
            object = arena_allocate_counted_list0(1, 0x44);
            if (object == 0) {
                debug_print_compiled_out(script_cmd_create_type8_tag3_message1);
            }
            state->object_30 = GUEST(object);
            object->state = 0;
            if (sentinel == *(f32 *)cursor) {
                cursor += 4;
                value = 0x7FFFFFFF;
            } else {
                value = ppc_fctiwz(script_eval_expression(&cursor));
            }
            object->value_18 = value;
            object->field_1C = first_value;
            script_command_post_object_unlinked(state, 8, object->value_18, 3,
                        field_script_state.next_id, object);
            state->active = 1;
            state->field_10 = 0;
            script_task_record_insert(state);
        }

        state->cursor_1C = GUEST(cursor);
        return 0;
    }

    if (masked_flags & 2) {
        ScriptCmdCreateType8Tag3Object *completion_object;

        completion_object = (ScriptCmdCreateType8Tag3Object *)HOST(state->object_30);
        if (state->handle == 0) {
            state->handle = field_message_post(state->field_20, state->field_24,
                                        state->field_28, state->field_2C);
            state->field_10++;
            if (state->field_10 == 5) {
                debug_print_compiled_out(script_cmd_create_type8_tag3_message2);
            }
        } else if (completion_object->state == 2) {
            return 0;
        }
    }
    return 1;
}

/* --- 0x8020D488: script command, type 8 tag 2: create objects for a list of identifiers and wait for their posts --- */

/*
 * Departure from the decomp: the task record keeps
 * its retail 0x34-byte layout (field_script_runtime_init allocates 0x180 of them in 0x4E00 bytes),
 * so its cursor at +0x1C, the posted object word at +0x2C and the object at +0x30
 * are guest addresses (guest.h), as in script_command_parse's override; the decomp's `u8 *`
 * cursor would move every later field on a 64-bit host. The post result at +0x08 is
 * field_message_post's 0/1 answer, and the four post words +0x20..+0x2C go to field_message_post
 * as the u32 words it takes, so the message queue receives the object's guest
 * address.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it reads a value (the lbl_8034C248 sentinel float means
 * 0x7FFFFFFF, otherwise an expression, script_eval_expression) and a count; for each identifier
 * it allocates a 0x44-byte object (arena_allocate_counted_list0) with the identifier and the value,
 * posts it as type 8 tag 2 (script_command_post_object_unlinked) and inserts the record (script_task_record_insert). It
 * stores the final cursor and returns 0. On a tick (flag 2) it retries the post
 * while +0x08 is 0, logging at the fifth try, and returns 0 once the object's state
 * is 2. Otherwise it returns 1.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

s32 script_cmd_create_type8_tag2(int flags_wide, ScriptCmdCreateType8Tag3State *state)
{
    u16 flags = (u16)flags_wide; /* skies: narrowed on entry, as on PowerPC */
    u16 masked_flags;
    u8 *cursor;
    u8 *values;
    s32 value;
    ScriptCmdCreateType8Tag3Object *object;
    s32 count;
    s32 index;
    s32 first_value;
    f32 sentinel;
    f32 first_sentinel;

    masked_flags = flags;

    if (flags & 1) {
        first_sentinel = 3.4028235e38f;
        cursor = (u8 *)HOST(state->cursor_1C) + 4;
        if (first_sentinel == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        first_value = value;

        sentinel = 3.4028235e38f;
        values = cursor;
        cursor += 4;
        count = *(s32 *)values;
        for (index = 0; index < count; index++) {
            object = arena_allocate_counted_list0(1, 0x44);
            if (object == 0) {
                debug_print_compiled_out(script_cmd_create_type8_tag2_message1);
            }
            state->object_30 = GUEST(object);
            object->state = 0;
            if (sentinel == *(f32 *)cursor) {
                cursor += 4;
                value = 0x7FFFFFFF;
            } else {
                value = ppc_fctiwz(script_eval_expression(&cursor));
            }
            object->value_18 = value;
            object->field_1C = first_value;
            script_command_post_object_unlinked(state, 8, object->value_18, 2,
                        field_script_state.next_id, object);
            state->active = 1;
            state->field_10 = 0;
            script_task_record_insert(state);
        }

        state->cursor_1C = GUEST(cursor);
        return 0;
    }

    if (masked_flags & 2) {
        ScriptCmdCreateType8Tag3Object *completion_object;

        completion_object = (ScriptCmdCreateType8Tag3Object *)HOST(state->object_30);
        if (state->handle == 0) {
            state->handle = field_message_post(state->field_20, state->field_24,
                                        state->field_28, state->field_2C);
            state->field_10++;
            if (state->field_10 == 5) {
                debug_print_compiled_out(script_cmd_create_type8_tag2_message2);
            }
        } else if (completion_object->state == 2) {
            return 0;
        }
    }
    return 1;
}

/* --- 0x8020D668: script command, type 8 tag 1: create objects for a list of identifiers and wait for their posts --- */

/*
 * Departure from the decomp: the task record keeps
 * its retail 0x34-byte layout (field_script_runtime_init allocates 0x180 of them in 0x4E00 bytes),
 * so its cursor at +0x1C, the posted object word at +0x2C and the object at +0x30
 * are guest addresses (guest.h), as in script_command_parse's override; the decomp's `u8 *`
 * cursor would move every later field on a 64-bit host. The post result at +0x08 is
 * field_message_post's 0/1 answer, and the four post words +0x20..+0x2C go to field_message_post
 * as the u32 words it takes, so the message queue receives the object's guest
 * address.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it reads a value (the lbl_8034C248 sentinel float means
 * 0x7FFFFFFF, otherwise an expression, script_eval_expression) and a count; for each identifier
 * it allocates a 0x44-byte object (arena_allocate_counted_list0) with the identifier and the value,
 * posts it as type 8 tag 1 (script_command_post_object_unlinked) and inserts the record (script_task_record_insert). It
 * stores the final cursor and returns 0. On a tick (flag 2) it retries the post
 * while +0x08 is 0, logging at the fifth try, and returns 0 once the object's state
 * is 2. Otherwise it returns 1.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

s32 script_cmd_create_type8_tag1(int flags_wide, ScriptCmdCreateType8Tag3State *state)
{
    u16 flags = (u16)flags_wide; /* skies: narrowed on entry, as on PowerPC */
    u16 masked_flags;
    u8 *cursor;
    u8 *values;
    s32 value;
    ScriptCmdCreateType8Tag3Object *object;
    s32 count;
    s32 index;
    s32 first_value;
    f32 sentinel;
    f32 first_sentinel;

    masked_flags = flags;

    if (flags & 1) {
        first_sentinel = 3.4028235e38f;
        cursor = (u8 *)HOST(state->cursor_1C) + 4;
        if (first_sentinel == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        first_value = value;

        sentinel = 3.4028235e38f;
        values = cursor;
        cursor += 4;
        count = *(s32 *)values;
        for (index = 0; index < count; index++) {
            object = arena_allocate_counted_list0(1, 0x44);
            if (object == 0) {
                debug_print_compiled_out(script_cmd_create_type8_tag1_message1);
            }
            state->object_30 = GUEST(object);
            object->state = 0;
            if (sentinel == *(f32 *)cursor) {
                cursor += 4;
                value = 0x7FFFFFFF;
            } else {
                value = ppc_fctiwz(script_eval_expression(&cursor));
            }
            object->value_18 = value;
            object->field_1C = first_value;
            script_command_post_object_unlinked(state, 8, object->value_18, 1,
                        field_script_state.next_id, object);
            state->active = 1;
            state->field_10 = 0;
            script_task_record_insert(state);
        }

        state->cursor_1C = GUEST(cursor);
        return 0;
    }

    if (masked_flags & 2) {
        ScriptCmdCreateType8Tag3Object *completion_object;

        completion_object = (ScriptCmdCreateType8Tag3Object *)HOST(state->object_30);
        if (state->handle == 0) {
            state->handle = field_message_post(state->field_20, state->field_24,
                                        state->field_28, state->field_2C);
            state->field_10++;
            if (state->field_10 == 5) {
                debug_print_compiled_out(script_cmd_create_type8_tag1_message2);
            }
        } else if (completion_object->state == 2) {
            return 0;
        }
    }
    return 1;
}

/* --- 0x8020D848: script command, type 8 tag 0: create objects for a list of identifiers and wait for their posts --- */

/*
 * Departure from the decomp: the task record keeps
 * its retail 0x34-byte layout (field_script_runtime_init allocates 0x180 of them in 0x4E00 bytes),
 * so its cursor at +0x1C, the posted object word at +0x2C and the object at +0x30
 * are guest addresses (guest.h), as in script_command_parse's override; the decomp's `u8 *`
 * cursor would move every later field on a 64-bit host. The post result at +0x08 is
 * field_message_post's 0/1 answer, and the four post words +0x20..+0x2C go to field_message_post
 * as the u32 words it takes, so the message queue receives the object's guest
 * address. The opening `cursor_1C += 4` steps the guest address, which moves it by
 * the same four bytes within the script body.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it reads a value (the lbl_8034C248 sentinel float means
 * 0x7FFFFFFF, otherwise an expression, script_eval_expression) and a count; for each identifier
 * it allocates a 0x44-byte object (arena_allocate_counted_list0) with the identifier and the value,
 * posts it as type 8 tag 0 (script_command_post_object_unlinked) and inserts the record (script_task_record_insert). It
 * stores the final cursor and returns 0. On a tick (flag 2) it retries the post
 * while +0x08 is 0, logging at the fifth try, and returns 0 once the object's state
 * is 2. Otherwise it returns 1.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

s32 script_cmd_create_type8_tag0(int flags_wide, ScriptCmdCreateType8Tag3State *state)
{
    u16 flags = (u16)flags_wide; /* skies: narrowed on entry, as on PowerPC */
    u16 masked_flags;
    u8 *cursor;
    u8 *values;
    s32 value;
    ScriptCmdCreateType8Tag3Object *object;
    s32 count;
    s32 index;
    s32 first_value;
    f32 sentinel;
    f32 first_sentinel;

    masked_flags = flags;

    if (flags & 1) {
        first_sentinel = 3.4028235e38f;
        cursor = (u8 *)HOST(state->cursor_1C += 4);
        if (first_sentinel == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        first_value = value;

        sentinel = 3.4028235e38f;
        values = cursor;
        cursor += 4;
        count = *(s32 *)values;
        for (index = 0; index < count; index++) {
            object = arena_allocate_counted_list0(1, 0x44);
            if (object == 0) {
                debug_print_compiled_out(script_cmd_create_type8_tag0_message1);
            }
            state->object_30 = GUEST(object);
            object->state = 0;
            if (sentinel == *(f32 *)cursor) {
                cursor += 4;
                value = 0x7FFFFFFF;
            } else {
                value = ppc_fctiwz(script_eval_expression(&cursor));
            }
            object->value_18 = value;
            object->field_1C = first_value;
            script_command_post_object_unlinked(state, 8, object->value_18, 0,
                        field_script_state.next_id, object);
            state->active = 1;
            state->field_10 = 0;
            script_task_record_insert(state);
        }

        state->cursor_1C = GUEST(cursor);
        return 0;
    }

    if (masked_flags & 2) {
        ScriptCmdCreateType8Tag3Object *completion_object;

        completion_object = (ScriptCmdCreateType8Tag3Object *)HOST(state->object_30);
        if (state->handle == 0) {
            state->handle = field_message_post(state->field_20, state->field_24,
                                        state->field_28, state->field_2C);
            state->field_10++;
            if (state->field_10 == 5) {
                debug_print_compiled_out(script_cmd_create_type8_tag0_message2);
            }
        } else if (completion_object->state == 2) {
            return 0;
        }
    }
    return 1;
}

/* --- 0x8020DA2C: draw the discovery banner --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Departure from the decomp: the discovery
 * table discovery_entries keeps its retail layout (config/data_layouts.json): 89 0x28-byte
 * entries whose text words +0x00/+0x04/+0x08 are guest addresses, read through HOST();
 * the decomp's 8-byte pointer read the table at a 0x30 stride. The actor_find_by_id(0x752F)
 * actor keeps its retail layout (Decision 0009), so its texture list at +0x100 is a guest
 * address, read through HOST() as src/game/field/fn_800DE00C.c does.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout). The text nodes' colour is the packed
 * 0xAARRGGBB word message_window_draw also writes; retail stored its bytes 0xFF, 0x20, 0x10,
 * 0x08 in memory order, which a little-endian host reads as alpha 0x08, so the
 * discovery's name and description were all but transparent ("Packed color conversion
 * and equality contracts").
 *
 * When actor 0x752F exists: places the banner at (-1.5, y), width 0x48, takes its scale
 * (discovery_banner_frame_draw), prints the discovery's name and its item_texts text in 0xFF201008 at
 * that scale, and draws the actor's picture (screen_rectangle_draw_textured) beside them with `timer`.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

/* item_texts: three text pointers per 0x0C-byte record (config/data_layouts.json). */

static inline void banner_set(DiscoveryBannerDrawBanner *banner, f32 x, int y_wide, int width_wide, f32 scale_x, f32 scale_y) {
    s16 y = (s16)y_wide; s16 width = (s16)width_wide; /* skies: narrowed on entry, as on PowerPC */
    banner->x_00 = x;
    banner->y_04 = y;
    banner->width_06 = width;
    banner->scale_x_08 = scale_x;
    banner->scale_y_0C = scale_y;
}

/*
 * discovery_banner_draw: draws the discovery banner (the journal card's title and description).
 *
 * Game: the card that appears when a discovery is found on the world map (the Pirate's Grave
 *   first), with the discovery's name, its text and the picture.
 * In: y, the banner's height; timer, for the picture; index, the discovery (discovery_entries and
 *   item_texts); actor 0x752F (actor_find_by_id), whose texture list is at +0x100.
 * Out: nothing.
 * Side effects: prints two text nodes in 0xFF201008 and draws the actor's picture (screen_rectangle_draw_textured).
 * Confirmed: the text was all but transparent (colour bytes written in memory order, alpha
 *   0x08); with the packed word, the card matches Dolphin pixel for pixel from Endymion's save
 *   (PR #71, the development notes, "Play the game to find crashes no route reaches").
 */
void discovery_banner_draw(f32 y, f32 timer, s32 index) {
    DiscoveryBannerDrawOwner *owner;
    TextRecord *node;
    f32 scale;
    f32 top;

    owner = ((DiscoveryBannerDrawOwner * (*)(u32))actor_find_by_id)(0x752F);
    if (owner != 0) {
        banner_set(&discovery_banner_frame_state, -1.5f, y, 0x48, 1.0f, 1.0f);
        scale = discovery_banner_frame_draw(&discovery_banner_frame_state);
        node = text_queue_at_position((s32)(330.0f + y), 0x58, HOST(discovery_entries[index].name_00));
        node->style_00.pen_04.depth = scale;
        node->style_00.color_00 = 0xFF201008u;
        node = text_queue_at_position((s32)(295.0f + y), 0x79, item_texts[index].text_08);
        node->style_00.pen_04.depth = scale;
        node->style_00.color_00 = 0xFF201008u;
        top = 20.0f + y;
        screen_rectangle_draw_textured((s32)top, 100, (s32)(256.0f + top), 0x164, HOST(owner->handle_100), 0, timer, scale);
    }
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x8020DBC4: start the discovery card's particle effect --- */

/*
 * Departure from the decomp: the task record keeps its retail
 * 0x34-byte layout (field_script_runtime_init allocates 0x180 of them in 0x4E00 bytes, and
 * script_task_record_insert copies 0x34 bytes), so its object words at +0x0C, +0x2C and +0x30 are
 * guest addresses (guest.h) and +0x08 is the u32 field_message_post returns, as script_cmd_particle_request,
 * the type-175 handler, reads them. The decomp's host view (pointers at +0x08, +0x0C,
 * +0x2C and +0x30) moved every later field 8 bytes on, so the record kept type 0 (the
 * script `if`) and a null cursor (script_request_queue has the same fault). The 0x44-byte block
 * and its 0x88-byte work record keep their retail layout too: the block's +0x1C (the
 * work record) and the work record's +0x1C and +0x20 (its vertex and particle arrays)
 * are guest addresses. The work record is the discovery effect's state that
 * discovery_particle_task and its passes run (src/game/include/effect_state.h), which read it at three
 * host layouts before.
 * Port rule: preserve retail ABI and data assumptions; decision 0008 (see
 * the development notes).
 *
 * Allocates the 0x44-byte block, its 0x88-byte work record and the work record's two
 * arrays (discovery_particle_count entries of 0x58 and of 0x40 bytes), warning (debug_print_compiled_out) when an
 * allocation fails, links them, prepares a type-6 request with tag 0x28
 * (script_command_post_object) and inserts the record with type 175, active, cursor and +0x10
 * cleared (script_task_record_insert).
 */

/*
 * discovery_card_start_particles: starts the discovery card's particle effect around a landmark.
 *
 * Game: while the "You have found ..." journal card is up after a discovery, particles burst
 *   around the landmark for 15 frames; the discovery command (script_cmd_hakken) calls this with
 *   the discovering actor's entry.
 * In: identifier, the owner the request goes to (an entry of the actor's list).
 * Out: nothing.
 * Side effects: allocates the 0x44-byte request, its 0x88-byte effect state and the vertex and
 *   particle arrays (discovery_particle_count x 0x40 and x 0x58); prepares a type-6 request with tag 0x28
 *   (script_command_post_object) and inserts a script task record of type 175 (script_cmd_particle_request's) with a null
 *   cursor (script_task_record_insert). The owner's task discovery_particle_task then runs the effect.
 * Confirmed: Endymion's world-map session crashed at the first discovery (Pirate's Grave): the
 *   stack record's host view moved its fields, so the record kept type 0 (`if`) and a null
 *   cursor, and the effect state was read at three host layouts; after the fixes the event
 *   plays frame-aligned with Dolphin from the same save (PR #71; the development notes "Play
 *   the game to find crashes no route reaches"; docs/game/world-map.md "Discoveries").
 */
void discovery_card_start_particles(u32 identifier)
{
    DiscoveryCardStartParticlesSub *sub;
    FieldPuzzleMessageBlock *object;
    DiscoveryCardStartParticlesRecord record;
    void *alloc;

    object = arena_allocate_counted_list0(1, 0x44);
    if (object == 0) {
        ((void (*)(char *, char *, s32, ...))debug_print_compiled_out)(discovery_card_assert_format, discovery_card_source_name, 0x404);
    }
    record.object_30 = GUEST(object);

    sub = arena_allocate_counted_list0(1, 0x88);
    if (sub == 0) {
        ((void (*)(char *, char *, s32, ...))debug_print_compiled_out)(discovery_card_assert_format, discovery_card_source_name, 0x40C);
    }

    alloc = arena_allocate_counted_list0(1, discovery_particle_count * 0x58);
    sub->field_20 = GUEST(alloc);
    if (alloc == 0) {
        ((void (*)(char *, char *, s32, ...))debug_print_compiled_out)(discovery_card_assert_format, discovery_card_source_name, 0x40F);
    }

    alloc = arena_allocate_counted_list0(1, discovery_particle_count << 6);
    sub->field_1C = GUEST(alloc);
    if (alloc == 0) {
        ((void (*)(char *, char *, s32, ...))debug_print_compiled_out)(discovery_card_assert_format, discovery_card_source_name, 0x412);
    }

    object->sub = GUEST(sub);
    script_command_post_object(&record, 6, identifier, 0x28, (*(FieldScriptState *)&field_script_state).next_id, object);
    record.field_18 = 175;
    record.active = 1;
    record.field_1C = 0;
    record.field_10 = 0;
    script_task_record_insert(&record);
}

/* --- 0x8020DD1C: script command hakken: the discovery event --- */

#define FLAG_WORD(flag) (event_flag_bits[(u32)(flag) >> 5])

#define FLAG_MASK(flag) (1U << ((u32)(flag) & 0x1F))

#define SET_FLAG(flag) (FLAG_WORD(flag) |= FLAG_MASK(flag))

#define CLEAR_FLAG(flag) (FLAG_WORD(flag) &= ~FLAG_MASK(flag))

#define FLAG_DISCOVERY_ACTIVE 0x44F

#define FLAG_UNLOCK_SCAN_OFF 0x416

#define FLAG_DISCOVERED 0xB54

#define FLAG_DISCOVERY_RANKED 0xBAE

#define DISCOVERY_COUNT 88

#define ACTOR_DISCOVERY_BASE 0x1194

#define unlock_choices script_unlock_choices

#define SCPTEVE_TEXT_FE8 ((char *)skies_language_string(discovery_card_source_name + 0x40)) /* skies: language */

#define ENTRIES(object) ((u32 *)HOST((object)->entries))

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout (field_script_runtime_init allocates
 * 0x180 of them in 0x4E00 bytes), so its cursor at +0x1C, the link at +0x0C and the
 * discovery object at +0x30 are guest addresses (guest.h), as in script_command_parse's
 * override; the decomp's pointers would make the record 0x48 bytes and move the
 * discovery id, phase and timer. The discovery object is a 0x44-byte heap block that
 * keeps its retail layout: its entry list at +0x3C points into the actor's field
 * record parameter list and is a guest address, and the message handle at +0x40 is
 * the u32 sound handle that sound_effect_start_keep keeps at field_script_state+0x157C (a u32 there
 * too, decision 0008) and sound_handle_is_playing takes. The actor's +0x1C8 field record keeps
 * its retail layout, so its +0x10 parameter list (count, then identifiers) is a
 * guest address, as in spawned_task_init_object's override. script_object_queue_tag0f takes the owner as the u32
 * data word its override declares. The decomp includes a header generated from the
 * retail image for the scpteve.c .rodata pool (script_messages_constants); the override reads the
 * two pool objects it uses in the retail image instead (the unlock table
 * script_unlock_choices, pool +0x2F8, as script_unlock_choice_highest declares it, and the "found" message
 * template at pool +0xFE8, discovery_card_source_name + 0x40) and leaves out the rest of the pool,
 * which only reproduced its layout. The actor (a 0x270-byte payload) keeps its retail
 * layout (Decision 0009), so its field record (+0x1C8) and descriptor (+0x1BC) slots
 * are guest addresses, read through HOST(); the descriptor goes to player_collision_list_touches as the
 * host pointer its override takes. The discovery table discovery_entries keeps its retail
 * layout (config/data_layouts.json), so an entry's title (+0x04) is a guest address read
 * through HOST() and its rank is the u16 at +0x0C.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0005; Decision 0008 and Decision 0009 (actor layout).
 *
 * On entry (flag 1) it sets event flag 0x44F, acquires its resources, reads the
 * discovery id (FLT_MAX for all) and the banner position, rotation and camera from
 * the script (script_eval_expression) and allocates the discovery object. For actor
 * discoveries (0x1194 and up) it takes the actor's selected entry (13 when 0) and
 * entry list. A discovery already found starts at once; a new one sets the rank flag
 * from the unlock table, the found flag and the found count, releases the actors and
 * queues their tasks (script_object_queue_tag0f), starts the fanfare and keeps its handle. Each
 * frame (flag 2) it steps the phase: load the hakken model, hide the discovering
 * actors, wait for the load or the button, place the model, fade the banner in, hold
 * it until the button and the message, restore the camera and resources (script_task_queue_tag0d)
 * and finally free the model and object and return 0. Before it starts, it shows the
 * "found" message with the discovery title (script_message_show_text).
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

/* 0x44-byte discovery banner state allocated by the first run. */

/* The scpteve.c .rodata pool (retail script_messages_constants) in the retail image: the unlock
 * table at pool +0x2F8 and the "found" message template at pool +0xFE8. */

static inline u8 bit_is_set(u32 bit)
{
    return (event_flag_bits[bit >> 5] & (1U << (bit & 0x1F))) != 0;
}

/* Same-TU script_unlock_choice_highest, inlined: highest unlock choice whose flag is set. */
static inline s32 find_unlock_choice(void)
{
    s32 index;
    s32 is_set;
    u32 bit;

    for (index = 19; index >= 0; index--) {
        bit = unlock_choices[index].flag;
        is_set = bit_is_set(bit);
        if (is_set == 1 && index >= 0) {
            return unlock_choices[index].result;
        }
    }
    return 0;
}

static inline void acquire_resources(void)
{
    u32 index;

    for (index = 0; index < 9; index++) {
        if (field_index_spawned_object(discovery_event_object_ids[index]) != 0) {
            script_request_queue(discovery_event_object_ids[index]);
        }
    }
}

static inline void release_resources(void)
{
    u32 index;

    for (index = 0; index < 9; index++) {
        if (field_index_spawned_object(discovery_event_object_ids[index]) != 0) {
            script_request_queue_tag1(discovery_event_object_ids[index]);
        }
    }
}

extern void skies_event_wait_press(void); /* src/devtools/events.c */

static inline s32 input_pressed(void)
{
    skies_event_wait_press(); /* skies: --trace-events (the discovery card waits for A) */
    return (button_action_masks[0] & pad_record_table[active_pad_index]->pressed) != 0;
}

/*
 * script_cmd_hakken: script command "hakken": the discovery event on the world map.
 *
 * Game: runs when A finds a hidden landmark (the first is the Pirate's Grave, due south of the
 *   start): loads the landmark's model hakken%02d.mld and the banner art, turns the camera
 *   to it, fades in the journal card with picture, name and text, waits for A and the
 *   message, sets the found and rank flags, plays the fanfare and turns the camera back.
 * In: flags (1 entry, 2 per frame; low 16 bits); task, the script task record (retail layout:
 *   cursor +0x1C, discovery object +0x30). Reads from the script the discovery id (FLT_MAX
 *   for all), banner position, rotation and camera; the discovery table discovery_entries (title
 *   +0x04, rank +0x0C) and the unlock table script_unlock_choices.
 * Out: 0 when the event has finished and its model and object are freed (or at once when an
 *   actor discovery has no actor); otherwise 1 (still running).
 * Side effects: sets event flag 0x44F, the discovery's found (0xB54 + id) and rank flags and
 *   the found count; allocates the 0x44-byte discovery object; hides and later restores the
 *   discovering actors; starts the particle effect (discovery_card_start_particles); shows the "found" message
 *   (script_message_show_text); starts the fanfare and keeps its handle at field_script_state +0x157C.
 * Confirmed: Endymion's hand-sailed session crashed at the Pirate's Grave; three layout bugs
 *   fixed along this event, after which it plays frame-aligned with Dolphin and the card
 *   matches pixel for pixel (PR #71; the development notes "Play the game to find crashes
 *   no route reaches"; docs/game/world-map.md "Discoveries").
 */
s32 script_cmd_hakken(int flags_wide, ScriptTask *task)
{
    u16 flags = (u16)flags_wide; /* skies: narrowed on entry, as on PowerPC */
    DiscoveryObject *object;
    u32 discovery;

    if (flags & 1) {
        u8 *cursor;
        u32 mask;
        u32 found;
        u32 *word;
        u32 index;
        DiscoveryActor *actor;

        cursor = HOST(task->cursor);
        cursor += 4;
        SET_FLAG(FLAG_DISCOVERY_ACTIVE);

        acquire_resources();

        if (3.4028235e+38f == *(f32 *)cursor) {
            cursor += 4;
            discovery = 0x7FFFFFFF;
        } else {
            discovery = ppc_fctiwz(script_eval_expression(&cursor));
        }

        script_camera_take_live_pose();
        object = arena_allocate_counted_list0(1, sizeof(DiscoveryObject));
        task->object = GUEST(object);
        object->position.x = script_eval_expression(&cursor);
        object->position.y = script_eval_expression(&cursor);
        object->position.z = script_eval_expression(&cursor);
        object->rotation.x = script_eval_expression(&cursor);
        object->rotation.y = script_eval_expression(&cursor);
        object->rotation.z = script_eval_expression(&cursor);
        object->camera[0] = script_eval_expression(&cursor);
        object->camera[1] = script_eval_expression(&cursor);
        object->camera[2] = script_eval_expression(&cursor);
        object->camera[3] = script_eval_expression(&cursor);
        object->camera[4] = script_eval_expression(&cursor);
        object->camera[5] = script_eval_expression(&cursor);
        script_pose_set_position_rotation(&object->position, &object->rotation);

        task->cursor = GUEST(cursor);
        task->field_04 = 0;
        object->banner_x = 640.0f;
        object->banner_alpha = 0.0f;
        task->discovery = discovery;

        if (discovery >= ACTOR_DISCOVERY_BASE) {
            actor = actor_find_by_id(discovery);
            if (actor == 0) {
                debug_print_compiled_out("scptGetHakken(%d) actptr == NULL ", discovery);
            }
        }

        if (discovery < ACTOR_DISCOVERY_BASE) {
            index = discovery;
        } else {
            s16 selected_entry;

            if (actor == 0) {
                return 0;
            }
            selected_entry = actor->selected_entry;
            if (selected_entry == 0) {
                object->selected_entry = 13;
            } else {
                object->selected_entry = selected_entry;
            }
            object->entry_count = ((u32 *)HOST(((ActorEntryList *)HOST(actor->list))->entries))[0];
            object->entries = GUEST((u32 *)HOST(((ActorEntryList *)HOST(actor->list))->entries) + 1);
            index = ENTRIES(object)[object->selected_entry];
        }

        task->phase = 0;
        word = &FLAG_WORD(index + FLAG_DISCOVERED);
        mask = FLAG_MASK(index + FLAG_DISCOVERED);
        found = *word;
        found = !!(mask & found);
        if (found != 0) {
            task->started = 1;
            task->is_new = 0;
            object->wait_handle = 0;
        } else {
            task->started = 0;
            if (!bit_is_set(FLAG_UNLOCK_SCAN_OFF)) {
                s32 choice;

                choice = find_unlock_choice();
                if (choice > ((DiscoveryInfo *)&discovery_entries)[index].rank) {
                    SET_FLAG(index + FLAG_DISCOVERY_RANKED);
                }
            }

            task->is_new = 1;
            *word |= mask;
            script_byte_variables[0x33] = 0;
            {
                s32 i;
                u8 is_set;

                for (i = 0; i < DISCOVERY_COUNT; i++) {
                    is_set = bit_is_set(i + FLAG_DISCOVERED);
                    if (is_set) {
                        script_byte_variables[0x33]++;
                    }
                }
            }

            {
                u32 identifier;

                identifier = task->discovery;
                if (identifier < ACTOR_DISCOVERY_BASE) {
                    identifier += ACTOR_DISCOVERY_BASE;
                }
                if (actor_find_by_id(identifier) != 0) {
                    script_request_queue_tag1(identifier);
                }
            }

            if (task->discovery >= ACTOR_DISCOVERY_BASE) {
                s32 entry;

                script_object_queue_tag0f(task->discovery, 0);
                for (entry = object->selected_entry + 2;
                     entry < object->entry_count; entry++) {
                    script_request_queue_tag1(ENTRIES(object)[entry]);
                }
                if (task->discovery != ENTRIES(object)[object->selected_entry + 1]) {
                    script_object_queue_tag0f(ENTRIES(object)[object->selected_entry + 1], 0);
                }
                for (entry = object->selected_entry + 2;
                     entry < object->entry_count; entry++) {
                    script_object_queue_tag0f(ENTRIES(object)[entry], 0);
                }
            }

            ((void (*)(s32, s32, s32, s32))sound_effect_start_keep)(1, 1, 0x21, 1);
            object->wait_handle = (*(ScriptCmdHakkenScriptGlobals *)&field_script_state).wait_handle;
        }
        script_object_queue_tag0f(0xFFFF, 0);
    }

    if (flags & 2) {
        char path[0x20];

        discovery = task->discovery;
        object = HOST(task->object);
        if (discovery >= ACTOR_DISCOVERY_BASE) {
            discovery -= ACTOR_DISCOVERY_BASE;
        }

        if (task->started != 0) {
            switch (task->phase) {
            case 0:
                fn_8025CB24(path, "hakken%02d.mld", discovery);
                discovery_resources_start_load(named_file_request(path));
                task->phase++;
                task->timer = 0;
                /* fall through */
            case 1:
                if (task->is_new == 0) {
                    task->phase++;
                    break;
                }
                if ((*(ScriptCmdHakkenScriptGlobals *)&field_script_state).mode > 2) {
                    break;
                }
                if (script_task_uses_callback(0x18) == 1) {
                    break;
                }
                if (task->discovery >= ACTOR_DISCOVERY_BASE) {
                    s32 slot;

                    if (script_task_uses_callback(0xAF) == 1) {
                        break;
                    }

                    actor_morph_step(actor_script_target(actor_find_by_id(task->discovery)), 0);
                    slot = script_slot_find_by_id(task->discovery);
                    (*(ScriptCmdHakkenScriptGlobals *)&field_script_state).slots[slot].active = 0;

                    if (task->is_new != 0) {
                        if (task->discovery !=
                            ENTRIES(object)[object->selected_entry + 1]) {
                            actor_morph_step(actor_script_target(actor_find_by_id(
                                ENTRIES(object)[object->selected_entry + 1])), 0);
                            slot = script_slot_find_by_id(
                                ENTRIES(object)[object->selected_entry + 1]);
                            (*(ScriptCmdHakkenScriptGlobals *)&field_script_state).slots[slot].active = 0;
                        }

                        {
                            s32 entry;

                            for (entry = 15; entry < object->entry_count; entry++) {
                                actor_morph_step(actor_script_target(actor_find_by_id(
                                    ENTRIES(object)[entry])), 0);
                                slot = script_slot_find_by_id(ENTRIES(object)[entry]);
                                (*(ScriptCmdHakkenScriptGlobals *)&field_script_state).slots[slot].active = 0;
                            }
                        }
                    }
                }
                task->phase++;
                break;

            case 2:
                fn_8025CB24(path, "hakken%02d.mld", discovery);
                if (named_file_take_if_loaded(path) == 1) {
                    task->phase = 4;
                }
                break;

            case 3:
                if (task->is_new == 0 || input_pressed()) {
                    task->phase++;
                }
                break;

            case 4:
                script_pose_set_position_rotation(&object->position, &object->rotation);
                task->phase++;
                task->timer = 0;
                /* fall through */

            case 5: {
                f32 x_step;
                f32 alpha_step;

                x_step = 0.2f * (16.0f - object->banner_x);
                alpha_step = 0.05f * (1.0f - object->banner_alpha);
                if (alpha_step < 0.005f && x_step < 0.001f) {
                    task->phase++;
                }
                discovery_banner_draw(object->banner_x, object->banner_alpha, discovery);
                object->banner_x += x_step;
                object->banner_alpha += alpha_step;
                break;
            }

            case 6:
                discovery_banner_draw(object->banner_x, 1.0f, discovery);
                if (input_pressed()) {
                    task->phase++;
                }
                break;

            case 7:
                discovery_banner_draw(object->banner_x, 1.0f, discovery);
                if (object->wait_handle == 0) {
                    task->phase++;
                    break;
                }
                if (sound_handle_is_playing(object->wait_handle) == 0) {
                    task->phase++;
                }
                break;

            case 8: {
                CameraTarget *target;
                ActorModel *model;
                DiscoveryActor *actor;
                u32 identifier;

                discovery_banner_draw(object->banner_x, 1.0f, discovery);
                task->phase++;
                if ((*(FieldState *)&party_route).map == 0x63 || (*(FieldState *)&party_route).map == 0x7A) {
                    camera_view_request_start(0x0D);
                    camera_request_set_opt1000_byte(2);
                    camera_request_set_flag0(1);
                }

                identifier = task->discovery;
                if (identifier < ACTOR_DISCOVERY_BASE) {
                    identifier += ACTOR_DISCOVERY_BASE;
                }
                actor = actor_find_by_id(identifier);
                if (actor != 0) {
                    model = actor_script_target(actor);
                    if (player_collision_list_touches(HOST(model->motion)) != 0) {
                        target = actor_script_target((*(void * *)&player_actor));
                        if (3.4028235e+38f != object->camera[0]) {
                            target->x = object->camera[0];
                        }
                        if (3.4028235e+38f != object->camera[1]) {
                            target->y = object->camera[1];
                        }
                        if (3.4028235e+38f != object->camera[2]) {
                            target->z = object->camera[2];
                        }
                        if (3.4028235e+38f != object->camera[3]) {
                            target->angle_x = (s32)(182.04445f * object->camera[3]);
                        }
                        if (3.4028235e+38f != object->camera[4]) {
                            target->angle_y = (s32)(182.04445f * object->camera[4]);
                        }
                        if (3.4028235e+38f != object->camera[5]) {
                            target->angle_z = (s32)(182.04445f * object->camera[5]);
                        }
                    }
                }

                script_task_queue_tag0d(0xFFFF);
                CLEAR_FLAG(FLAG_DISCOVERY_ACTIVE);
                release_resources();
                break;
            }

            case 9:
                fn_8025CB24(path, "hakken%02d.mld", discovery);
                field_data_unload_base_name(path);
                discovery_archive_release();
                if (task->object != 0) {
                    arena_free_list0(HOST(task->object));
                    task->object = 0;
                }
                task->timer = 0;
                task->phase = 0;
                task->started = 0;
                task->discovery = 0;
                sound_handle_fade_volume(1, 0x7F, 100);
                return 0;

            default:
                break;
            }
        } else {
            if (task->discovery >= ACTOR_DISCOVERY_BASE) {
                discovery_card_start_particles(ENTRIES(object)[object->selected_entry + 1]);
            }
            award_message_print(SCPTEVE_TEXT_FE8,
                        HOST(((DiscoveryInfo *)&discovery_entries)[discovery].title));
            script_message_show_text(script_award_message_text);
            sound_handle_fade_volume(1, -20, 100);
            task->started = 1;
            task->phase = 0;
        }
    }

    return 1;
}

/* --- 0x8020E984: result of the highest unlocked choice --- */

/*
 * script_unlock_choice_highest: result of the highest unlocked choice.
 *
 * Game: walks the 20 entries of script_unlock_choices and answers the result of the highest one whose bit
 *   is set in the mask.
 * In: the mask.
 * Out: the entry's result.
 * Side effects: none.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s32 script_unlock_choice_highest(void)
{
    s32 index;
    s32 is_set;
    u32 bit;

    for (index = 19; index >= 0; index--) {
        bit = ((ScriptUnlockChoiceHighestUnlockChoice *)&script_unlock_choices)[index].bit;
        is_set = bit_is_set(bit);
        if (is_set == 1 && index >= 0) {
            return ((ScriptUnlockChoiceHighestUnlockChoice *)&script_unlock_choices)[index].result;
        }
    }
    return 0;
}

/* --- 0x8020EAF4: lay out the quest-log page lines --- */

/*
 * Departure from the decomp: the
 * panel block is a 0x1C-byte heap allocation (script_cmd_message_panel_slide allocates it with
 * arena_allocate_counted_list0(1, 0x1c)), so it keeps that retail layout with its payload pointer at
 * +0x0C as a guest address (guest.h), as in script_cmd_message_panel_slide's override; the decomp's
 * `void *` would move the entry index, threshold, shown flag, progress and line
 * count at +0x10..+0x18 past the end of the block. This unit never touches the
 * payload.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * For rows 0..7: once progress reaches the threshold with the shown flag clear and
 * flag bit 0x6A of event_flag_bits set, it adds the heading line (text_queue_at_position with the
 * vyse_titles text for party_work_out_vyse_title) and sets the shown flag; rows past eight lines
 * are skipped. Otherwise it tests the next quest_log_entries entry (kind 0 always, kind 1
 * a flag bit differing from the expected value, kind 2 a script_byte_variables byte equal to
 * it, each only at or above the block threshold), advances the index and threshold,
 * and adds a line for a match or retries the row. Every line gets colour
 * FF/20/10/08. It then resets the index, threshold, shown flag and line count.
 */

static inline s32 quest_log_layout_lines_bit_is_set(u32 bit)
{
    u32 flag;
    u32 mask;

    mask = 1 << (bit & 0x1F);
    flag = event_flag_bits[bit >> 5] & mask;
    flag = flag != 0;
    return flag;
}

void quest_log_layout_lines(QuestLogLayoutLinesBlock *block)
{
    QuestLogLayoutLinesColor *color;
    s16 *entry;
    s32 row;
    s32 i;
    s32 match;

    for (row = 0; row < 8; row++) {
        if (block->progress_16 >= block->threshold_12 && block->shown_14 == 0 && (event_flag_bits[3] & 0x04000000)) {
            color = ((QuestLogLayoutLinesColor * (*)(s32, s16, const char *))text_queue_at_position)((s32)(182.0f + block->x_00), (s16)(row * 0x18 + 0x52), (char *)skies_language_string((char *)vyse_titles + party_work_out_vyse_title() * 0x22)); /* skies: language */
            color->r = 0xFF;
            color->g = 0x20;
            color->b = 0x10;
            color->a = 8;
            row++;
            block->shown_14 = 1;
            block->lines_18++;
        }
        if (block->lines_18 >= 8) {
            continue;
        }
        i = block->index_10;
        while (i < 0x11) {
            entry = &quest_log_entries[i * 0x14];
            match = 0;
            if (entry[0x10] >= block->threshold_12) {
                switch (entry[0x11]) {
                case 0:
                    match = 1;
                    break;
                case 1:
                    if (entry[0x13] != quest_log_layout_lines_bit_is_set(entry[0x12])) {
                        match = 1;
                    }
                    break;
                case 2:
                    if (((s8 *)&script_byte_variables)[entry[0x12]] == entry[0x13]) {
                        match = 1;
                    }
                    break;
                }
            }
            i++;
            block->index_10 = i;
            block->threshold_12 = entry[0x24];
            if (match) {
                block->lines_18++;
                color = ((QuestLogLayoutLinesColor * (*)(s32, s16, const char *))text_queue_at_position)((s32)(182.0f + block->x_00), (s16)(row * 0x18 + 0x52), (const char *)entry);
                color->r = 0xFF;
                color->g = 0x20;
                color->b = 0x10;
                color->a = 8;
                break;
            }
            row--;
            break;
        }
    }
    block->index_10 = 0;
    block->threshold_12 = quest_log_entries[0x10];
    block->shown_14 = 0;
    block->lines_18 = 0;
}

/* --- 0x8020ED58: number of the 119 event flags 0x800..0x876 that are set --- */

/* Number of the 119 event flags 0x800..0x876 that are set. */

/* Copies save-file summary fields (counters, party levels, completion rate
 * of the 0x800 flag block, and two little-endian words from script_byte_variables)
 * into the runtime record. */
void event_flags_count_set(void)
{
    (*(FieldScriptState *)&field_script_state).field_163C = (*(EventFlagsCountSetSaveData *)&game_progress).field_344;
    (*(FieldScriptState *)&field_script_state).field_1640 = (*(EventFlagsCountSetSaveData *)&game_progress).field_350;
    (*(FieldScriptState *)&field_script_state).field_1644 = (*(EventFlagsCountSetSaveData *)&game_progress).field_346;
    (*(FieldScriptState *)&field_script_state).levels[0] = (*(EventFlagsCountSetSaveData *)&game_progress).members_00C[0].level_00;
    (*(FieldScriptState *)&field_script_state).levels[1] = (*(EventFlagsCountSetSaveData *)&game_progress).members_00C[1].level_00;
    (*(FieldScriptState *)&field_script_state).levels[2] = (*(EventFlagsCountSetSaveData *)&game_progress).members_00C[2].level_00;
    (*(FieldScriptState *)&field_script_state).levels[3] = (*(EventFlagsCountSetSaveData *)&game_progress).members_00C[3].level_00;
    (*(FieldScriptState *)&field_script_state).levels[4] = (*(EventFlagsCountSetSaveData *)&game_progress).members_00C[4].level_00;
    (*(FieldScriptState *)&field_script_state).levels[5] = (*(EventFlagsCountSetSaveData *)&game_progress).members_00C[5].level_00;
    (*(FieldScriptState *)&field_script_state).rate = (s32)(100.0f * ((f32)count_flags() / 119.0f));
    (*(FieldScriptState *)&field_script_state).field_1664 = (*(EventFlagsCountSetSaveData *)&game_progress).field_32D;
    (*(FieldScriptState *)&field_script_state).word_17A0 = script_byte_variables[0x4E];
    (*(FieldScriptState *)&field_script_state).word_17A0 |= script_byte_variables[0x4F] << 8;
    (*(FieldScriptState *)&field_script_state).word_17A0 |= script_byte_variables[0x50] << 16;
    (*(FieldScriptState *)&field_script_state).word_17A0 |= script_byte_variables[0x51] << 24;
    (*(FieldScriptState *)&field_script_state).word_17A4 = script_byte_variables[0x52];
    (*(FieldScriptState *)&field_script_state).word_17A4 |= script_byte_variables[0x53] << 8;
    (*(FieldScriptState *)&field_script_state).word_17A4 |= script_byte_variables[0x54] << 16;
    (*(FieldScriptState *)&field_script_state).word_17A4 |= script_byte_variables[0x55] << 24;
    (*(FieldScriptState *)&field_script_state).field_1668 = (*(FieldScriptState *)&field_script_state).word_17A0;
}

/* --- 0x8020EEE8: start a sound effect and keep its handle --- */

/*
 * Departure from the decomp: the effect handle at field_script_state+0x157C is the 32-bit id + 0x100 that sound_effect_play
 * returns in a pointer-width value, so the slot is a u32 instead of a pointer, which
 * would also overwrite the word at +0x1580 on a 64-bit host (field_script_state keeps its
 * retail layout, config/data_layouts.json).
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * Forwards its three arguments to sound_effect_play and stores the handle, or 0 when the
 * effect was refused.
 */

void sound_effect_start_keep(int first, int second, int third)
{
    void *value = sound_effect_play(first, second, third);

    if (value != 0) {
        (*(FieldScriptState *)&field_script_state).wait_handle = (unsigned int)(__UINTPTR_TYPE__)value;
    } else {
        (*(FieldScriptState *)&field_script_state).wait_handle = 0;
    }
}

/* --- 0x8020EF30: queue a script request and task record --- */

/*
 * Departure from the decomp: the task record
 * keeps its retail 0x34-byte layout (field_script_runtime_init allocates 0x180 of them in 0x4E00
 * bytes, and script_task_record_insert copies 0x34 bytes), so its object words at +0x0C, +0x2C and
 * +0x30 are guest addresses (guest.h) and +0x08 is the u32 field_message_post returns, as in
 * script_cmd_queue_type9_tag2's and script_command_post_object's overrides. The decomp's host view (pointers at +0x08,
 * +0x0C, +0x2C and +0x30) moved every later field 8 bytes on: the record type 99 or 98
 * landed at +0x20, so the record kept type 0 (the script `if`) and a null cursor at
 * +0x1C, and field_script_runtime_tick ran `if` on it and crashed reading address 4 when the world
 * map's first discovery (the Pirate's Grave) was found.
 * Port rule: preserve retail ABI and data assumptions; decision 0008 (see
 * the development notes).
 *
 * Allocates a 0x44-byte block from heap 1 and returns 0 when that fails; otherwise
 * keeps it at +0x30, stores the id in it (+0x18 and +0x1C) with state 0, prepares a
 * type-9 request with the tag (script_command_post_object) and inserts the record with type 99
 * (tag 2) or 98 (tag 1), active, cursor and +0x10 cleared (script_task_record_insert). Returns 1.
 */

static inline s32 queue_request(u32 identifier, u32 tag, u32 kind)
{
    ScriptRequestQueueRecord record;
    ScriptRequestQueueObject *object;

    object = arena_allocate_counted_list0(1, sizeof(ScriptRequestQueueObject));
    if (object == 0) {
        return 0;
    }

    record.object_30 = GUEST(object);
    object->identifier = identifier;
    object->field_1C = object->identifier;
    object->state = 0;
    script_command_post_object(&record, 9, object->identifier, tag, (*(FieldScriptState *)&field_script_state).next_id, object);
    record.field_18 = kind;
    record.active = 1;
    record.field_1C = 0;
    record.field_10 = 0;
    script_task_record_insert(&record);
    return 1;
}

/*
 * script_request_queue: queues a type-9 script request for an id and inserts its task record.
 *
 * Game: starts the script event of the first discovery (the Pirate's Grave) on the world map
 *   (inferred to serve other discoveries too).
 * In: identifier, the script id (tag 2; script_request_queue_tag1 is the tag 1 variant).
 * Out: 1, or 0 when the 0x44-byte block can't be allocated.
 * Side effects: allocates the block from heap 1; prepares the request (script_command_post_object); inserts a
 *   0x34-byte record of type 99 (tag 2) or 98 (tag 1) with script_task_record_insert.
 * Confirmed: with the decomp's host view the record kept type 0 (`if`) and a null cursor, and
 *   field_script_runtime_tick faulted at address 4 when the Pirate's Grave was found; found from Endymion's
 *   save with an lldb watchpoint (PR #71, the development notes).
 */
s32 script_request_queue(u32 identifier)
{
    return queue_request(identifier, 2, 99);
}

/* --- 0x8020EFD4: queue a script request with tag 1 (record type 98) --- */

/*
 * script_request_queue_tag1: queue a script request with tag 1 (record type 98).
 *
 * Game: the sibling of script_request_queue, which uses tag 2 and type 99: allocates the 0x44-byte
 *   request, posts a type-9 object request with tag 1 and inserts a type-98 task record.
 * In: the identifier.
 * Out: 1, or 0 when the allocation fails.
 * Side effects: allocates from heap 1; inserts a script task record.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s32 script_request_queue_tag1(u32 identifier)
{
    return queue_request(identifier, 1, 98);
}

/* --- 0x8020F078: store a position and rotation in the script globals --- */

/*
 * script_pose_set_position_rotation: store a position and rotation in the script globals.
 *
 * Game: copies a position and a rotation, scaled by lbl_8034C2C0, into field_script_state.
 * In: position and rotation.
 * Out: none.
 * Side effects: writes field_script_state.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void script_pose_set_position_rotation(const Vec3f *position,
                 const Vec3f *rotation)
{
    (*(ScriptPoseSetPositionRotationGlobal *)&field_script_state).state.position.x = position->x;
    (*(ScriptPoseSetPositionRotationGlobal *)&field_script_state).state.position.y = position->y;
    (*(ScriptPoseSetPositionRotationGlobal *)&field_script_state).state.position.z = position->z;
    (*(ScriptPoseSetPositionRotationGlobal *)&field_script_state).state.rotationX = (s32)(182.04445f * rotation->x);
    (*(ScriptPoseSetPositionRotationGlobal *)&field_script_state).state.rotationY = (s32)(182.04445f * rotation->y);
    (*(ScriptPoseSetPositionRotationGlobal *)&field_script_state).state.rotationZ = (s32)(182.04445f * rotation->z);
}

/* --- 0x8020F0F0: copy the live camera pose into the script globals --- */

/*
 * script_camera_take_live_pose: copy the live camera pose into the script globals.
 *
 * Game: copies the camera snapshot live_camera into field_script_state and calls
 *   camera_view_request_start(0).
 * In: none.
 * Out: none.
 * Side effects: writes field_script_state; starts a camera view request.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void script_camera_take_live_pose(void) {
    f32 first = (*(ScriptCameraTakeLivePoseSourceState *)&live_camera).snapshot.first;
    f32 second = (*(ScriptCameraTakeLivePoseSourceState *)&live_camera).snapshot.second;
    f32 third = (*(ScriptCameraTakeLivePoseSourceState *)&live_camera).snapshot.third;
    s32 fourth = (*(ScriptCameraTakeLivePoseSourceState *)&live_camera).snapshot.fourth;
    s32 fifth = (*(ScriptCameraTakeLivePoseSourceState *)&live_camera).snapshot.fifth;
    s32 sixth = (*(ScriptCameraTakeLivePoseSourceState *)&live_camera).snapshot.sixth;

    (*(ScriptCameraTakeLivePoseGlobalState *)&field_script_state).snapshot.first = first;
    (*(ScriptCameraTakeLivePoseGlobalState *)&field_script_state).snapshot.second = second;
    (*(ScriptCameraTakeLivePoseGlobalState *)&field_script_state).snapshot.third = third;
    (*(ScriptCameraTakeLivePoseGlobalState *)&field_script_state).snapshot.fourth = fourth;
    (*(ScriptCameraTakeLivePoseGlobalState *)&field_script_state).snapshot.fifth = fifth;
    (*(ScriptCameraTakeLivePoseGlobalState *)&field_script_state).snapshot.sixth = sixth;
    ((void (*)(s32))camera_view_request_start)(0);
}

/* --- 0x8020F154: create a type-6 object, tag 0x1A, and queue a task record for it, after a prerequisite record when the entity has no active object --- */

/*
 * Departure from the decomp: the task records it prepares keep their retail 0x34-byte layout
 * (field_script_runtime_init allocates 0x180 of them in 0x4E00 bytes, and script_task_record_insert copies these
 * stack records into one), so the object linked at +0x0C, +0x2C and +0x30 and the
 * cursor at +0x1C are guest addresses (guest.h), as in script_command_post_object's override, and
 * the post result at +0x08 is field_message_post's u32 answer; the decomp's pointers would
 * make the record 0x48 bytes and the copy would keep only part of it.
 * The entity (a 0x270-byte actor payload) keeps its retail layout (Decision 0009), so
 * its script state slot (+0x1D8) and the state's active object (+0x08) hold guest
 * addresses, read through HOST(); the task field_index_spawned_object returns keeps its actor in
 * slot 0, at host +0x28 (task.h), where the declaration puts it.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * Resolves the entity (player_actor for identifier 0xFFFF, else the field_index_spawned_object
 * lookup's +0x24; a missing lookup skips to creation). When the entity has no
 * active object it queues a prerequisite record (script_slot_object_post, queue tag 0x1A). It
 * then allocates the 0x44-byte object (0 on failure), stores the value halfword at
 * +0x18 and the identifier at +0x1A, clears its state, posts it as type 6 tag 0x1A
 * (script_command_post_object), sets the record's queue tag 0x6B, active, cursor 0 and +0x10 0,
 * inserts it (script_task_record_insert) and returns 1.
 */

s32 script_object_queue_tag1a(u32 value, u32 identifier)
{
    ScriptObjectQueueTag1aRecord record;
    ScriptObjectQueueTag1aRecord prerequisite;
    ScriptObjectQueueTag1aObject *object;
    FieldActor *entity;

    if ((u16)identifier == 0xFFFF) {
        entity = player_actor;
    } else {
        ScriptObjectQueueTag1aLookup *lookup = field_index_spawned_object(identifier);

        if (lookup == 0) {
            goto create_object;
        }
        entity = lookup->entity;
    }

    if (entity != 0 && ((ScriptObjectQueueTag1aEntityState *)HOST(entity->node_1D8))->activeObject == 0) {
        if (script_slot_object_post(&prerequisite, (u16)identifier) != 0) {
            prerequisite.field_18 = 0x1A;
            prerequisite.active = 1;
            prerequisite.field_1C = 0;
            prerequisite.field_10 = 0;
            script_task_record_insert(&prerequisite);
        }
    }

create_object:
    object = arena_allocate_counted_list0(1, sizeof(ScriptObjectQueueTag1aObject));
    if (object == 0) {
        return 0;
    }

    record.object_30 = GUEST(object);
    object->value = value;
    object->identifier = identifier;
    object->state = 0;
    script_command_post_object(&record, 6, object->identifier, 0x1A,
                (*(FieldScriptState *)&field_script_state).next_id, object);
    record.field_18 = 0x6B;
    record.active = 1;
    record.field_1C = 0;
    record.field_10 = 0;
    script_task_record_insert(&record);
    return 1;
}

/* --- 0x8020F278: create a positioned type-6 object, tag 0x19, and queue a task record for it, after a prerequisite record when the entity has no active object --- */

/*
 * Departure from the decomp: the task records it prepares keep their retail 0x34-byte
 * layout (field_script_runtime_init allocates 0x180 of them in 0x4E00 bytes, and script_task_record_insert
 * copies these stack records into one), so the object linked at +0x0C, +0x2C and
 * +0x30 and the cursor at +0x1C are guest addresses (guest.h), as in script_command_post_object's
 * override, and the post result at +0x08 is field_message_post's u32 answer. The owner at
 * object +0x1C is a data word, not a pointer (lens_fx_record_refresh passes its config's +0x28
 * word, script_cmd_hakken passes 0), so it is a u32 parameter and field: the decomp's
 * `void *` would move the position and rotation off their retail offsets +0x20 and
 * +0x2C, where the other producer of tag 0x19 objects (script_cmd_post_type6_tag19) puts them.
 * The entity (a 0x270-byte actor payload) keeps its retail layout (Decision 0009), so
 * its script state slot (+0x1D8) and the state's active object (+0x08) hold guest
 * addresses, read through HOST(); the task field_index_spawned_object returns keeps its actor in
 * slot 0, at host +0x28 (task.h), where the declaration puts it.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * Resolves the entity (player_actor for identifier 0xFFFF, else the field_index_spawned_object
 * lookup's +0x24; a missing lookup skips to creation). When the entity has no
 * active object it queues a prerequisite record (script_slot_object_post, queue tag 0x1A). It
 * then allocates the 0x44-byte object (0 on failure), stores value, owner,
 * identifier, position and rotation at +0x18..+0x34, clears its state, posts it as
 * type 6 tag 0x19 (script_command_post_object), sets the record's queue tag 0x6A, active, cursor 0
 * and +0x10 0, inserts it (script_task_record_insert) and returns 1.
 */

s32 script_object_queue_tag19(u32 value, u32 owner, u32 identifier,
                const Vec3f *position,
                const Vec3f *rotation)
{
    ScriptObjectQueueTag1aRecord record;
    ScriptObjectQueueTag1aRecord prerequisite;
    ScriptObjectQueueTag19Object *object;
    FieldActor *entity;

    if ((u16)identifier == 0xFFFF) {
        entity = player_actor;
    } else {
        ScriptObjectQueueTag1aLookup *lookup = field_index_spawned_object(identifier);

        if (lookup == 0) {
            goto create_object;
        }
        entity = lookup->entity;
    }

    if (entity != 0 && ((ScriptObjectQueueTag1aEntityState *)HOST(entity->node_1D8))->activeObject == 0) {
        if (script_slot_object_post(&prerequisite, (u16)identifier) != 0) {
            prerequisite.field_18 = 0x1A;
            prerequisite.active = 1;
            prerequisite.field_1C = 0;
            prerequisite.field_10 = 0;
            script_task_record_insert(&prerequisite);
        }
    }

create_object:
    object = arena_allocate_counted_list0(1, sizeof(ScriptObjectQueueTag19Object));
    if (object == 0) {
        return 0;
    }

    record.object_30 = GUEST(object);
    object->value = value;
    object->owner = owner;
    object->identifier = identifier;
    object->position.x = position->x;
    object->position.y = position->y;
    object->position.z = position->z;
    object->rotation.x = rotation->x;
    object->rotation.y = rotation->y;
    object->rotation.z = rotation->z;
    object->state = 0;
    script_command_post_object(&record, 6, object->identifier, 0x19,
                (*(FieldScriptState *)&field_script_state).next_id, object);
    record.field_18 = 0x6A;
    record.active = 1;
    record.field_1C = 0;
    record.field_10 = 0;
    script_task_record_insert(&record);
    return 1;
}

/* --- 0x8020F3D4: create a path-follow type-6 object, tag 6, from `count` path records and queue a task record for it, after a prerequisite record when the entity has no active object --- */

/*
 * Departure from the decomp: CodeWarrior varargs
 * (__builtin_va_info and __va_arg) replaced by <stdarg.h>. The task records it
 * prepares keep their retail 0x34-byte layout (field_script_runtime_init allocates 0x180 of them
 * in 0x4E00 bytes, and script_task_record_insert copies these stack records into one), so the
 * object linked at +0x0C, +0x2C and +0x30 and the cursor at +0x1C are guest
 * addresses (guest.h), as in script_command_post_object's override, and the post result at +0x08 is
 * field_message_post's u32 answer; the decomp's pointers would make the record 0x48 bytes.
 * The object keeps the host shape that the other producer of tag 6 objects
 * (script_cmd_route_path_tag6's override) and the path-follow handlers (actor_start_path_move, script_cmd_move_timed_path,
 * script_cmd_move_keyed_path, script_cmd_move_path_animating, script_cmd_move_path_sampled, script_cmd_move_curve_animating, actor_path_follow_step, script_cmd_move_keyed_track)
 * declare: the count at +0x1C, the path records as a host pointer at +0x20 and the
 * interpolator as a host pointer after it (+0x28 on the host). Nothing reads past
 * it, so it is allocated at retail's 0x44 bytes, as script_cmd_route_path_tag6 does, rather than at
 * the decomp struct's host size (0x50).
 * The entity (a 0x270-byte actor payload) keeps its retail layout (Decision 0009), so
 * its script state slot (+0x1D8) and the state's active object (+0x08) hold guest
 * addresses, read through HOST(); the task field_index_spawned_object returns keeps its actor in
 * slot 0, at host +0x28 (task.h), where the declaration puts it.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * Returns 0 for no records. Resolves the entity (player_actor for identifier 0xFFFF,
 * else the field_index_spawned_object lookup's +0x24; a missing lookup skips to creation) and, when
 * it has no active object, queues a prerequisite record (script_slot_object_post, queue tag
 * 0x1A). It then allocates the object (0 on failure), stores the identifier and
 * count, copies the first record and the variadic ones (pointers) into a
 * count x 0x30 array (freeing the object and returning 0 when that fails), resolves
 * the entity again (0 when missing) and, when it has a script state, projects the
 * records onto the state's active object or the entity (script_path_snap_ground), builds the
 * interpolator (spline_path_build_twin; 0 on failure) and restores the record heights and the
 * base position. It marks the object active, posts it as type 6 tag 6
 * (script_command_post_object), sets the record's queue tag 0x23, active, cursor 0 and +0x10 0,
 * inserts it (script_task_record_insert) and returns 1.
 */

s32 script_object_queue_path_follow(u32 identifier, s32 count,
                ScriptObjectQueuePathFollowPathRecord *first, ...)
{
    va_list arguments;
    ScriptObjectQueueTag1aRecord record;
    ScriptObjectQueueTag1aRecord prerequisite;
    ScriptObjectQueuePathFollowObject *object;
    FieldActor *entity;
    FieldActor *base;
    ScriptObjectQueuePathFollowPathRecord *records;
    void *interpolator;
    f32 saved_x;
    f32 saved_y;
    f32 saved_z;
    s32 record_index;

    if (count == 0) {
        return 0;
    }

    if ((u16)identifier == 0xFFFF) {
        entity = player_actor;
    } else {
        ScriptObjectQueueTag1aLookup *lookup = field_index_spawned_object(identifier);

        if (lookup == 0) {
            goto create_object;
        }
        entity = lookup->entity;
    }

    if (entity != 0 && ((ScriptObjectQueuePathFollowEntityState *)HOST(entity->node_1D8))->activeObject == 0) {
        if (script_slot_object_post(&prerequisite, (u16)identifier) != 0) {
            prerequisite.field_18 = 0x1A;
            prerequisite.active = 1;
            prerequisite.field_1C = 0;
            prerequisite.field_10 = 0;
            script_task_record_insert(&prerequisite);
        }
    }

create_object:
    object = arena_allocate_counted_list0(1, 0x44);
    if (object == 0) {
        return 0;
    }

    record.object_30 = GUEST(object);
    object->identifier = (u16)identifier;
    object->state = 0;
    object->count = count;
    records = (ScriptObjectQueuePathFollowPathRecord *)arena_allocate_counted_list0(
        1, count * sizeof(ScriptObjectQueuePathFollowPathRecord));
    if (records == 0) {
        if (object != 0) {
            arena_free_list0(object);
        }
        return 0;
    }

    object->records = records;
    object->records[0] = *first;
    va_start(arguments, first);
    for (record_index = 1; record_index < count; record_index++) {
        ScriptObjectQueuePathFollowPathRecord *source;

        source = va_arg(arguments, ScriptObjectQueuePathFollowPathRecord *);
        records = (ScriptObjectQueuePathFollowPathRecord *)((u8 *)object->records + record_index * 0x30);
        *records = *source;
    }
    va_end(arguments);

    if (object->identifier == 0xFFFF) {
        entity = player_actor;
    } else {
        ScriptObjectQueueTag1aLookup *lookup = field_index_spawned_object(object->identifier);

        if (lookup == 0) {
            return 0;
        }
        entity = lookup->entity;
    }
    if (entity == 0) {
        return 0;
    }

    if (entity->node_1D8 != 0) {
        f32 *values;

        base = (FieldActor *)HOST(((ScriptObjectQueuePathFollowEntityState *)HOST(entity->node_1D8))->activeObject);
        if (base == 0) {
            base = (FieldActor *)entity;
        }
        saved_x = base->position.x;
        saved_y = base->position.y;
        saved_z = base->position.z;
        values = (f32 *)arena_allocate_counted_list0(1, object->count * sizeof(f32));
        {
            u32 i;

            for (i = 0; i < object->count; i++) {
                values[i] = object->records[i].y;
            }
        }
        script_path_snap_ground(object->count, object->records, base);
        interpolator = spline_path_build_twin(object->count, object->records,
                                   &base->position);
        object->interpolator = interpolator;
        if (interpolator == 0) {
            return 0;
        }
        for (record_index = 0; record_index < object->count; record_index++) {
            object->records[record_index].y = values[record_index];
        }
        if (values != 0) {
            arena_free_list0(values);
        }
        base->position.x = saved_x;
        base->position.y = saved_y;
        base->position.z = saved_z;
    }

    object->active = 1;
    script_command_post_object(&record, 6, object->identifier, 6,
                (*(FieldScriptState *)&field_script_state).next_id, object);
    record.field_18 = 0x23;
    record.active = 1;
    record.field_1C = 0;
    record.field_10 = 0;
    script_task_record_insert(&record);
    return 1;
}

/* --- 0x8020F7F8: create a type-6 object, tag 0xF, and queue a task record for it, after a prerequisite record when the entity has no active object --- */

/*
 * Departure from the decomp: the task records it prepares keep their retail 0x34-byte layout
 * (field_script_runtime_init allocates 0x180 of them in 0x4E00 bytes, and script_task_record_insert copies these
 * stack records into one), so the object linked at +0x0C, +0x2C and +0x30 and the
 * cursor at +0x1C are guest addresses (guest.h), as in script_command_post_object's override, and
 * the post result at +0x08 is field_message_post's u32 answer. The owner is a data word,
 * not a pointer (script_cmd_hakken passes 0; value 0x10000 hands it to resource_slots_post_create as a
 * u32 payload), so it is a u32 parameter and object field at +0x1C, where the other
 * producer of tag 0xF objects (script_cmd_create_objects_tag0f) stores its value word; the decomp's
 * `void *` would move it and every later field on a 64-bit host.
 * The entity (a 0x270-byte actor payload) keeps its retail layout (Decision 0009), so
 * its script state slot (+0x1D8) and the state's active object (+0x08) hold guest
 * addresses, read through HOST(); the task field_index_spawned_object returns keeps its actor in
 * slot 0, at host +0x28 (task.h), where the declaration puts it.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * Value 0x10000 calls resource_slots_post_create(0x2A, owner) and returns 1. Otherwise it resolves
 * the entity (player_actor for value 0xFFFF, else the field_index_spawned_object lookup's +0x24; a
 * missing lookup skips to creation) and, when the entity has no active object,
 * queues a prerequisite record (script_slot_object_post, queue tag 0x1A). It then allocates the
 * 0x44-byte object (0 on failure), stores the value halfword at +0x18 and the owner
 * at +0x1C, clears its state, posts it as type 6 tag 0xF (script_command_post_object), sets the
 * record's queue tag 0x2A, active, cursor 0 and +0x10 0, inserts it (script_task_record_insert)
 * and returns 1.
 */

s32 script_object_queue_tag0f(u32 value, u32 owner)
{
    ScriptObjectQueueTag1aRecord record;
    ScriptObjectQueueTag1aRecord prerequisite;
    ScriptObjectQueueTag0fObject *object;
    FieldActor *entity;

    if (value == 0x10000) {
        resource_slots_post_create(0x2A, owner);
        return 1;
    }

    if ((u16)value == 0xFFFF) {
        entity = player_actor;
    } else {
        ScriptObjectQueueTag1aLookup *lookup = field_index_spawned_object(value);

        if (lookup == 0) {
            goto create_object;
        }
        entity = lookup->entity;
    }

    if (entity != 0 && ((ScriptObjectQueueTag1aEntityState *)HOST(entity->node_1D8))->activeObject == 0) {
        if (script_slot_object_post(&prerequisite, (u16)value) != 0) {
            prerequisite.field_18 = 0x1A;
            prerequisite.active = 1;
            prerequisite.field_1C = 0;
            prerequisite.field_10 = 0;
            script_task_record_insert(&prerequisite);
        }
    }

create_object:
    object = arena_allocate_counted_list0(1, sizeof(ScriptObjectQueueTag0fObject));
    if (object == 0) {
        return 0;
    }

    record.object_30 = GUEST(object);
    object->value = value;
    object->owner = owner;
    object->state = 0;
    script_command_post_object(&record, 6, object->value, 0xF,
                (*(FieldScriptState *)&field_script_state).next_id, object);
    record.field_18 = 0x2A;
    record.active = 1;
    record.field_1C = 0;
    record.field_10 = 0;
    script_task_record_insert(&record);
    return 1;
}

/* --- 0x8020F934: queue a tag-0xD task record for an identifier --- */

/*
 * Departure from the decomp: the task record it prepares keeps its retail 0x34-byte layout
 * (field_script_runtime_init allocates 0x180 of them in 0x4E00 bytes, and script_task_record_insert copies this
 * stack record into one), so the object script_object_post_tag0d links at +0x0C is a guest
 * address (guest.h), as in script_object_post_tag0d's override; the decomp's `void *` makes the
 * record 0x38 bytes and moves every later field, so the copy would read the queue
 * tag, cursor and post words 4 bytes off.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * Creates the type-6 object and posts it into the record with tag 0xD (script_object_post_tag0d,
 * identifier truncated to 16 bits); returns 0 when that fails. Otherwise it sets the
 * record's queue tag 0x29, active, cursor 0 and +0x10 0, inserts it (script_task_record_insert)
 * and returns 1.
 */

s32 script_task_queue_tag0d(u32 identifier)
{
    ScriptTaskQueueTag0dRecord record;

    if (script_object_post_tag0d(&record, (u16)identifier) == 0) {
        return 0;
    }

    record.field_18 = 0x29;
    record.active = 1;
    record.field_1C = 0;
    record.field_10 = 0;
    script_task_record_insert(&record);
    return 1;
}
