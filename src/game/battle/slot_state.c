/*
 * slot_state: battle slots: which are live, and their task flags..
 */

#include "battle_setup.h"
#include "battle_camera.h"
#include "battle_object.h"
#include "battle_resource.h"
#include "task.h"
#include "njobject.h"
#include "scene_hooks.h" /* port: the 2.0 scene path (off by default) */
#include "guest.h"
#include "battle_data.h"
#include "loader.h"
#include "battle_command.h"
#include "battle_slot.h"
#include "battle_stage.h"
#include "battle_party.h"
#include "enemy_move.h"
#include "battle_formation.h"
#include "magic_record.h"
#include "item_record.h"
#include "character_record.h"
#include "game_progress.h"
#include "battle_log_message.h"
#include "battle_event_formation.h"
#include "slot_state_input.h"

extern const char *skies_language_text_at(unsigned int address, const char *us);
/* skies: --battle-buttons (src/features/controls/battle_buttons.c) */
extern int skies_battle_buttons(void);
extern int skies_battle_buttons_command(int ready, unsigned int *held, unsigned int *pressed, unsigned int *repeat);
extern void skies_battle_buttons_spin(int steps);
extern void skies_battle_buttons_extras(int back, int colour);

typedef float f32;
typedef unsigned int u32;
typedef signed short s16;
typedef unsigned short u16;
typedef unsigned char u8;
typedef signed char s8;
typedef signed int s32;

typedef struct {
    char pad_00[0x68];
    f32 value_68;
    char pad_6C[0x84];
    u32 flags_F0;
} BattleActorMirrorZeroValueFlagInner;

typedef struct {
    char pad_00[0x4C];
    BattleActorMirrorZeroValueFlagInner *inner_4C;
} BattleActorMirrorZeroValueFlagMiddle;

typedef struct {
    char pad_00[0x24];
    BattleActorMirrorZeroValueFlagMiddle *middle_24;
} BattleActorMirrorZeroValueFlagRoot;

typedef struct {
    char pad_00[0x68];
    f32 value_68;
    char pad_6C[0x80];
    u32 flags_EC;
} BattleActorPendingBit31DoneInner;

typedef struct {
    char pad_00[0x4C];
    BattleActorPendingBit31DoneInner *inner_4C;
} BattleActorPendingBit31DoneMiddle;

typedef struct {
    char pad_00[0x24];
    BattleActorPendingBit31DoneMiddle *middle_24;
} BattleActorPendingBit31DoneRoot;

typedef struct BattleCharacterSwitchMotionResourceHolder {
    char pad_00[8];
    void *root_08;
} BattleCharacterSwitchMotionResourceHolder;

typedef struct BattleCharacterSwitchMotionInner {
    char pad_00[2];
    s16 normal_02;
    char pad_04[2];
    s16 kind_06;
    s16 alternate_08;
    char pad_0A[0x52];
    GuestPtr value_5C;
    GuestPtr value_60;
    s16 current_64;
    f32 first_68;
    f32 second_6C;
    u32 value_70;
    char pad_74[0x78];
    u32 flags_EC;
    u32 flags_F0;
    char pad_F4[0x124];
    GuestPtr destination_218;
    char pad_21C[0xC];
    GuestPtr resource_228;
} BattleCharacterSwitchMotionInner;

typedef struct BattleCharacterSwitchMotionMiddle {
    char pad_00[0x10];
    GuestPtr holder_10;
    char pad_14[2];
    s16 record_16;
    char pad_18[0x34];
    BattleCharacterSwitchMotionInner *inner_4C;
} BattleCharacterSwitchMotionMiddle;

typedef struct StateRecord {
    s16 field_00;
    s16 type_02;
    s16 field_04;
    s16 value_06;
    u32 flags_08;
    unsigned char pad_0C[8];
    f32 value_14;
} StateRecord;

typedef struct State {
    unsigned char pad_00[6];
    s16 mode_06;
    s16 field_08;
    unsigned char pad_0A[0xD2];
    GuestPtr records_DC;
    unsigned char pad_E0[4];
    s16 index_E4;
    unsigned char pad_E6[0x11E];
    s16 alternate_204;
} State;

typedef struct Middle {
    unsigned char pad_00[0x4C];
    State *state_4C;
} Middle;

typedef struct {
    char pad_00[0x08];
    u32 flags_08;
    char pad_0C[0x0C];
} BattleCharacterRecordFlag80000Record;

typedef struct {
    char pad_00[0xDC];
    GuestPtr records_DC;
    char pad_E0[0x04];
    s16 index_E4;
} BattleCharacterRecordFlag80000Inner;

typedef struct {
    char pad_00[0x4C];
    BattleCharacterRecordFlag80000Inner *inner_4C;
} BattleCharacterRecordFlag80000Middle;

typedef struct {
    char pad_00[0x24];
    BattleCharacterRecordFlag80000Middle *middle_24;
} BattleCharacterRecordFlag80000Root;

typedef struct BattleCharacterStartActionMotionState {
    unsigned char pad_00[6];
    s16 mode_06;
    s16 field_08;
    unsigned char pad_0A[0xD2];
    GuestPtr records_DC;
    unsigned char pad_E0[4];
    s16 index_E4;
    s16 previous_E6;
    unsigned char pad_E8[8];
    u32 flags_F0;
    unsigned char pad_F4[0x110];
    s16 alternate_204;
} BattleCharacterStartActionMotionState;

typedef struct BattleCharacterStartActionMotionMiddle {
    unsigned char pad_00[0x4C];
    BattleCharacterStartActionMotionState *state_4C;
} BattleCharacterStartActionMotionMiddle;

typedef struct IndexedStateRecord {
    short field_00;
    short field_02;
    short field_04;
    short value_06;
    int field_08;
    int field_0C;
    int field_10;
    int field_14;
} IndexedStateRecord;

typedef struct BattleCharacterBlendIntoMotionStateRecord {
    char pad_00[8];
    u32 flags_08;
    char pad_0C[0xC];
} BattleCharacterBlendIntoMotionStateRecord;

typedef struct BattleCharacterBlendIntoMotionSnapshot {
    GuestPtr field_00;
    GuestPtr field_04;
    f32 field_08;
    f32 field_0C;
} BattleCharacterBlendIntoMotionSnapshot;

typedef struct BattleCharacterBlendIntoMotionState {
    char pad_00[0x5C];
    u32 field_5C;
    GuestPtr field_60;
    char pad_64[4];
    f32 field_68;
    f32 field_6C;
    u32 field_70;
    u32 field_74;
    u32 field_78;
    f32 field_7C;
    f32 field_80;
    BattleCharacterBlendIntoMotionSnapshot snapshot_84;
    char pad_94[0x48];
    GuestPtr records_DC;
} BattleCharacterBlendIntoMotionState;

typedef struct BattleCharacterBlendIntoMotionMiddle {
    char pad_00[0x4C];
    BattleCharacterBlendIntoMotionState *state_4C;
} BattleCharacterBlendIntoMotionMiddle;

typedef struct BattleMotionMatrixApplyForHandleNode {
    struct BattleMotionMatrixApplyForHandleNode *next;
    void *matrix;
    void *mapped;
    u8 state;
} BattleMotionMatrixApplyForHandleNode;

typedef struct BattleMotionMatrixSuspendOrResumeNode {
    struct BattleMotionMatrixSuspendOrResumeNode *next;
    void *payload;
    void *mapped;
    u8 state;
} BattleMotionMatrixSuspendOrResumeNode;

typedef struct BattlePartyMemberRecomputeStatsMember {
    s16 hp_max_00;
    s16 hp_bonus_02;
    u8 pad_04[4];
    s16 mp_max_08;
    s16 mp_bonus_0A;
    u8 pad_0C[0x10];
    u32 flags_1C;
    u32 status_20;
    u8 pad_24[4];
    s16 values_28[6];
    s16 bonus_34[6];
    s16 resist_40[16];
    s16 resist_bonus_60[16];
    s16 stats_80[5];
    s16 stat_bonus_8A[5];
    s16 derived_94[5];
    s16 pad_9E;
    s16 derived_bonus_A0[5];
    u8 pad_AA[0x0C];
    s16 class_B6;
    s8 hp_grow_B8;
    u8 pad_B9;
    s16 mp_grow_BA;
    s16 value_base_BC[6];
    s16 resist_base_C8[16];
    s16 stat_base_E8[5];
    s16 derived_base_F2[5];
    u8 pad_FC[6];
    s16 accessory_102;
    s16 accessory_104;
    u8 pad_106[4];
    s16 regen_10A;
    s16 drain_10C;
} BattlePartyMemberRecomputeStatsMember;

typedef struct BattlePartyMemberRecomputeStatsBase {
    u8 pad_00[0x24];
    s16 mp_24;
    u8 pad_26[0x0E];
    s16 values_34[6];
    s16 resist_40[16];
    u8 pad_60[0x38];
} BattlePartyMemberRecomputeStatsBase;

typedef struct BattlePartyMemberRecomputeStatsRecord {
    s8 key_00;
    u8 pad_01;
    s16 value_02;
} BattlePartyMemberRecomputeStatsRecord;

typedef struct BattlePartyMemberRecomputeStatsWeapon {
    u8 pad_00[0x18];
    s16 attack_18;
    s16 hit_1A;
    BattlePartyMemberRecomputeStatsRecord entries_1C[1];
} BattlePartyMemberRecomputeStatsWeapon;

typedef struct BattlePartyMemberRecomputeStatsLevel {
    u8 pad_00[6];
    s16 attack_06;
    u8 pad_08[0x70];
} BattlePartyMemberRecomputeStatsLevel;

typedef struct BattleMemberInitEnemyConfig {
    u8 pad_00[0x15];
    u8 kind_15;
    u8 element_16;
    u8 pad_17[0x03];
    s16 level_1A;
    s16 rank_1C;
    u8 pad_1E[0x06];
    u32 flags_24;
    f32 scale_28;
    s16 values_2C[6];
    s16 resistances_38[16];
    u8 pad_58[0x04];
    s16 stats_5C[5];
    s16 extras_66[6];
} BattleMemberInitEnemyConfig;

typedef struct BattleMemberInitPartyRecord {
    s16 state_00;
    u8 visible_02;
    u8 pad_03[0x07];
    s16 field_0A;
    s16 field_0C;
    s16 rank_0E;
    u8 pad_10[0x04];
    u32 flags_14;
    u8 pad_18[0x04];
    s16 values_1C[6];
    s16 resistances_28[16];
    s16 stats_48[5];
    s16 extras_52[6];
    u8 pad_5E[0x1A];
} BattleMemberInitPartyRecord;

typedef struct BattleMemberInitPartyClass {
    u8 pad_00[0x0C];
    u8 field_0C;
    u8 field_0D;
    u8 field_0E;
    u8 field_0F;
    s16 field_10;
    s16 field_12;
    s16 field_14;
    u8 pad_16[0x02];
    s16 value_18;
    s16 value_1A;
    u8 pad_1C[0x04];
    s16 field_20;
    s16 field_22;
} BattleMemberInitPartyClass;

typedef struct BattleMemberInitPartyBase {
    u8 pad_00[0x0D];
    u8 kind_0D;
    u8 element_0E;
    u8 pad_0F[0x09];
    s16 level_18;
    u8 pad_1A[0x16];
    f32 scale_30;
    u8 pad_34[0x64];
} BattleMemberInitPartyBase;

typedef struct BattleSetupMembersAndFormationConfig {
    u8 pad_000[0x2D0];
    s16 value_2D0;
    s16 value_2D2;
    u8 pad_2D4[2];
    s8 formation_2D6;
    u8 value_2D7;
    u8 value_2D8;
} BattleSetupMembersAndFormationConfig;

typedef struct BattleSetupMembersAndFormationParty {
    u8 pad_000[0x328];
    s8 members_328[4];
    u8 pad_32C[0x24];
    u32 value_350;
    u8 pad_354[0x3C0];
    u8 party_714[0x140];
} BattleSetupMembersAndFormationParty;

typedef struct BattleSetupMembersAndFormationEvent {
    u8 group_00;
    BattleFormationSlot entries_01[12];
} BattleSetupMembersAndFormationEvent;

typedef struct BattleSetupMembersAndFormationEventFile {
    u8 pad_000[0x640];
    /* 256 rows, up to the first record at +0x2B40; the field scripts' request_battle asks for
     * rows up to 246 (the decomp's type gives 0x48, the rows the ship-stage remap reaches). */
    BattleSetupMembersAndFormationEvent events_640[0x100];
} BattleSetupMembersAndFormationEventFile;

typedef struct BattleSetupMembersAndFormationEnemyData {
    u8 data_000[0x2AC];
} BattleSetupMembersAndFormationEnemyData;

typedef struct BattleSetupMembersAndFormationSceneHeader {
    s32 identifier_00;
    s32 fallback_04;
    u8 pad_008[0x298];
    BattleEventFormation formations_2A0[1];
} BattleSetupMembersAndFormationSceneHeader;

typedef union BattleSetupMembersAndFormationScene {
    BattleSetupMembersAndFormationSceneHeader header;
    BattleSetupMembersAndFormationEnemyData records[1];
} BattleSetupMembersAndFormationScene;

typedef struct BattleEnemyConfigLookupEntry {
    s32 identifier_00;
    u32 offset_04;
} BattleEnemyConfigLookupEntry;

typedef struct BattleMemberCanEquipItem {
    u8 pad_00[0x11];
    s8 level_11;
    u8 pad_12[0x0E];
} BattleMemberCanEquipItem;

typedef struct BattleMemberCanEquipGear {
    u8 pad_00[0x11];
    s8 mask_11;
    u8 pad_12[0x16];
} BattleMemberCanEquipGear;

typedef struct BattleSlotCommandClassChild {
    char pad_00[0x58];
    s8 field_58;
} BattleSlotCommandClassChild;

typedef struct BattleItemMenuTaskMenu BattleItemMenuTaskMenu;
typedef struct BattleItemMenuTaskTask {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 state_19;
    u8 pad_1A[0x0A];
    struct BattleItemMenuTaskMenu *menu_24;
} BattleItemMenuTaskTask;

typedef struct BattleItemMenuTaskMenu {
    s8 count_00;
    u8 pad_01[2];
    s8 cursor_03;
    u8 pad_04[0x84];
} BattleItemMenuTaskMenu;

typedef struct BattleItemMenuTaskInput {
    u8 pad_00[8];
    u32 flags_08;
    u32 buttons_0C;
    u8 pad_10[0x14];
} BattleItemMenuTaskInput;

typedef struct BattleItemMenuTaskOwner {
    u8 pad_00[0x19];
    u8 state_19;
} BattleItemMenuTaskOwner;

typedef struct BattleSlotRefundPendingCostObject {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 state_19;
    u8 pad_1A[0x0A];
    void *data_24;
} BattleSlotRefundPendingCostObject;

typedef struct BattleSlotRefundPendingCostData {
    s8 count;
    u8 pad_01[2];
    s8 selected;
    u8 pad_04[0x84];
} BattleSlotRefundPendingCostData;

typedef struct BattleSlotRefundPendingCostInput {
    u8 pad_00[8];
    u32 flags_08;
    u32 direction_flags_0C;
    u8 pad_10[0x14];
} BattleSlotRefundPendingCostInput;

typedef struct PlayerSelection {
    u8 value;
    u8 pad_01[0x0D];
} PlayerSelection;

typedef struct MenuTask {
    u8 pad_00[0x18];
    u8 flags;
    u8 state;
    u8 pad_1A[0x0A];
    void *data;
} MenuTask;

typedef struct MenuData {
    u8 count;
    s8 player;
    s8 available_players;
    s8 selected;
    u8 pad_04[3];
    u8 flags;
    u8 pad_08[6];
    PlayerSelection player_selections[4];
} MenuData;

typedef struct MenuEntry {
    u8 field_00;
    s8 field_01;
    s8 field_02;
    s8 field_03;
    u8 pad_04[8];
    short field_0C;
    u8 pad_0E[2];
} MenuEntry;

typedef struct InputState {
    u32 current;
    u32 previous;
    u32 pressed;
    u32 repeat;
    u32 hold_count;
    u32 repeat_limit;
    u32 repeat_row;
    u32 pad_1C;
    u32 pad_20;
} InputState;

typedef struct ParentTask {
    u8 pad_00[0x18];
    u8 flags;
    u8 state;
    u8 pad_1A[0x16];
    MenuData *data_28;
} ParentTask;

typedef struct PartyInventory {
    u8 pad_000[0x354];
    BattleItem items[80];
    BattleItem weapons[80];
    BattleItem armor[80];
} PartyInventory;

typedef struct ItemDef {
    u8 pad_00[0x20];
} ItemDef;

typedef struct GearDef {
    u8 pad_00[0x28];
} GearDef;

typedef struct BattleItemMenuFillPageMenuEntry {
    s8 active;
    s8 marker;
    u8 pad_02[2];
    s16 id;
    u8 pad_06[2];
    GuestPtr data;
    GuestPtr text;
} BattleItemMenuFillPageMenuEntry;

typedef struct BattleItemMenuFillPageMenuData {
    s8 count;
    s8 category;
    s8 available;
    s8 selected;
    s8 page;
    s8 page_count;
    s8 transition;
    u8 flags;
    BattleItemMenuFillPageMenuEntry entries[8];
} BattleItemMenuFillPageMenuData;

typedef struct BattleMenuTaskChooseCategoryEntryMenuEntry {
    s8 active;
    s8 value_01;
    u8 pad_02[2];
    s16 value_04;
    u8 pad_06[10];
} BattleMenuTaskChooseCategoryEntryMenuEntry;

typedef struct MenuRow {
    u8 pad_00[8];
    s8 active_08;
    s8 value_09;
    u8 pad_0A[2];
    s16 value_0C;
    u8 pad_0E[2];
} MenuRow;

typedef struct BattleMenuTaskChooseCategoryEntryMenuData {
    s8 count;
    s8 category;
    s8 available;
    s8 selected;
    s8 page;
    s8 page_count;
    s8 transition;
    u8 flags;
    BattleMenuTaskChooseCategoryEntryMenuEntry entries[8];
} BattleMenuTaskChooseCategoryEntryMenuData;

typedef struct BattleMenuTaskChooseCategoryEntryMenuTask {
    u8 pad_00[0x18];
    u8 flags;
    u8 state;
    u8 pad_1A[0x0A];
    BattleMenuTaskChooseCategoryEntryMenuData *data;
} BattleMenuTaskChooseCategoryEntryMenuTask;

typedef struct BattleMenuTaskChooseCategoryEntryInputState {
    u8 pad_00[8];
    u32 pressed;
    u32 repeat;
    u8 pad_10[0x14];
} BattleMenuTaskChooseCategoryEntryInputState;

typedef struct SkillEntry {
    u8 active;
    s8 level;
    s16 cost;
    s16 id;
    u8 pad_06[2];
    GuestPtr skill;
    GuestPtr text;
} SkillEntry;

typedef struct SkillMenu {
    s8 count;
    s8 selected;
    s8 available;
    u8 pad_03[3];
    u8 state;
    u8 flags;
    SkillEntry entries[8];
} SkillMenu;

typedef struct BattleSlotPendingItemReservationEntry {
    u8 pad_00[3];
    s8 cursor_03;
    u8 pad_04[8];
    s16 item_0C;
    u8 pad_0E[2];
} BattleSlotPendingItemReservationEntry;

typedef enum BattleSkillCategoryMenuTaskState {
    BATTLE_SKILL_CATEGORY_MENU_TASK_STATE_INIT,
    BATTLE_SKILL_CATEGORY_MENU_TASK_STATE_WAIT,
    BATTLE_SKILL_CATEGORY_MENU_TASK_STATE_INPUT,
    BATTLE_SKILL_CATEGORY_MENU_TASK_STATE_UNUSED3,
    BATTLE_SKILL_CATEGORY_MENU_TASK_STATE_UNUSED4,
    BATTLE_SKILL_CATEGORY_MENU_TASK_STATE_UNUSED5,
    BATTLE_SKILL_CATEGORY_MENU_TASK_STATE_RESUME,
    BATTLE_SKILL_CATEGORY_MENU_TASK_STATE_CLOSE
} BattleSkillCategoryMenuTaskState;

typedef struct BattleSkillCategoryMenuTaskEntry {
    s8 active;
    s8 field_01;
    s16 field_02;
    s16 value_04;
    u8 pad_06[2];
    GuestPtr resource_08;
    u8 pad_0C[4];
} BattleSkillCategoryMenuTaskEntry;

typedef struct BattleSkillCategoryMenuTaskData {
    s8 count;
    s8 selected;
    s8 available;
    s8 direction;
    s8 field_04;
    s8 field_05;
    s8 state;
    s8 flags;
    BattleSkillCategoryMenuTaskEntry entries[8];
} BattleSkillCategoryMenuTaskData;

typedef struct BattleSkillCategoryMenuTaskObject {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 state_19;
    u8 pad_1A[0x0A];
    BattleSkillCategoryMenuTaskData *data_24;
} BattleSkillCategoryMenuTaskObject;

typedef struct BattleCommandStoreAndOpenCursorObject {
    u8 pad_00[0x19];
    u8 field_19;
} BattleCommandStoreAndOpenCursorObject;

typedef struct BattleSmoveListSkillMenu {
    s8 count;
    u8 field_01;
    u8 field_02;
    u8 pad_03[3];
    u8 field_06;
    u8 field_07;
    SkillEntry entries[8];
} BattleSmoveListSkillMenu;

typedef struct Entry {
    s8 active;
    u8 pad1[3];
    short kind;
    u8 pad6[10];
} Entry;

typedef struct BattleSkillMenuTaskState {
    s8 count;
    u8 p1[2];
    s8 selected;
    u8 page, mode, event;
    s8 flags;
    Entry entries[8];
} BattleSkillMenuTaskState;

typedef struct Task {
    u8 pad[0x18];
    u8 flags, state;
    u8 pad1A[10];
    BattleSkillMenuTaskState *data;
} Task;

typedef struct Input {
    u32 p0, p4, pressed, repeat, p10, p14, p18, p1C, p20;
} Input;

typedef struct BattleSpecialMenuFillEntry {
    u8 active;
    s8 value_01;
    u8 pad_02[2];
    s16 type_04;
    u8 pad_06[2];
    GuestPtr resource_08;
    GuestPtr aux_0C;
} BattleSpecialMenuFillEntry;

typedef struct BattleSpecialMenuFillState {
    u8 count;
    u8 field_01;
    u8 field_02;
    u8 pad_03[3];
    u8 field_06;
    u8 field_07;
    BattleSpecialMenuFillEntry entries[8];
} BattleSpecialMenuFillState;

typedef struct BattleSpecialMenuTaskMenuData {
    s8 count;
    s8 category;
    s8 available;
    s8 selected;
    s8 page;
    s8 page_count;
    s8 transition;
    s8 flags;
    BattleMenuTaskChooseCategoryEntryMenuEntry entries[8];
} BattleSpecialMenuTaskMenuData;

typedef struct BattleSpecialMenuTaskMenuTask {
    u8 pad_00[0x18];
    u8 flags;
    u8 state;
    u8 pad_1A[0x0A];
    BattleSpecialMenuTaskMenuData *data;
} BattleSpecialMenuTaskMenuTask;

typedef struct BattleMenuDispatchModeObject {
    u8 pad[0x19];
    u8 field_19;
} BattleMenuDispatchModeObject;

typedef struct Row {
    s16 character, value_14, value_18, value_FE, value_FF, status;
    u8 choice, unknown_0D;
} Row;

typedef struct Panel {
    u8 active, unknown_01;
    Row rows[4];
} Panel;

typedef struct Menu {
    s8 *availability;
    u8 count;
    s8 selected;
    u8 command, hint, actor, active;
    u8 unknown_0A[2];
} Menu;

typedef struct BattleCommandMenuTaskTask {
    u8 unknown_00[0x18];
    u8 flags, state;
    u8 unknown_1A[0xA];
    Menu *menu;
    u8 *panel;
} BattleCommandMenuTaskTask;

typedef struct BattleCommandMenuTaskInput {
    u32 held, unknown_04, pressed, repeat;
    u8 unknown_10[8];
    u32 counter;
    u8 unknown_1C[8];
} BattleCommandMenuTaskInput;

typedef struct BattleMusicMoodTaskTask {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 state_19;
    u8 pad_1A[0x0A];
    s32 *menu_24;
} BattleMusicMoodTaskTask;

typedef struct BattleHelperTaskSmallTask {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 state_19;
    u8 pad_1A[0x0A];
    void *handle_24;
} BattleHelperTaskSmallTask;

typedef struct BattleStageNodeCreateKind5Command {
    s16 opcode_00;
    s16 index_02;
    s16 state_04;
    s16 value_06;
} BattleStageNodeCreateKind5Command;

typedef struct BattleStageNodeCreateKind5Record {
    GuestPtr value_00;
    u8 pad_04[0x48];
} BattleStageNodeCreateKind5Record;

typedef struct BattleStageNodeCreateKind5Task {
    u8 pad_00[0x0C];
    GuestPtr command_0C;
} BattleStageNodeCreateKind5Task;

typedef struct BattleStageNodeCreateKind5State {
    u8 pad_00[0x20];
    u32 table_index_20;
    u8 pad_24[4];
    BattleStageEntry *table_28;
} BattleStageNodeCreateKind5State;

typedef struct BattleStageNodeCreateKind5Inner {
    u32 value_00;
    s16 state_04;
    s16 value_06;
} BattleStageNodeCreateKind5Inner;

typedef struct BattleStageNodeCreateKind5Payload {
    GuestPtr value_00;
    u8 pad_04[0x48];
    BattleStageNodeCreateKind5Inner *inner_4C;
} BattleStageNodeCreateKind5Payload;

typedef struct BattleStageNodeCreateKind5Node {
    u8 pad_00[0x24];
    BattleStageNodeCreateKind5Payload *payload_24;
} BattleStageNodeCreateKind5Node;

typedef struct BattleStageNodeCreateKind4WordPair {
    u32 first;
    u32 second;
} BattleStageNodeCreateKind4WordPair;

typedef struct BattleStageNodeCreateKind4Command {
    s16 opcode_00;
    s16 index_02;
    BattleStageNodeCreateKind4WordPair values_04[8];
} BattleStageNodeCreateKind4Command;

typedef struct BattleStageNodeCreateKind4Inner {
    u32 value_00;
    s16 state_04;
    s16 value_06;
    u32 value_08;
    BattleStageNodeCreateKind4WordPair values_0C[8];
} BattleStageNodeCreateKind4Inner;

typedef struct BattleStageNodeCreateKind4Payload {
    GuestPtr value_00;
    u8 pad_04[0x48];
    BattleStageNodeCreateKind4Inner *inner_4C;
} BattleStageNodeCreateKind4Payload;

typedef struct BattleStageNodeCreateKind4Node {
    u8 pad_00[0x24];
    BattleStageNodeCreateKind4Payload *payload_24;
} BattleStageNodeCreateKind4Node;

typedef struct PlayerTask {
    u8 pad_00[0xC];
    GuestPtr player_0C;
} PlayerTask;

typedef struct BattleStageLoadEntryRecordsDescriptor {
    u32 type_00;
    u32 flags_04;
    u32 *values_08;
} BattleStageLoadEntryRecordsDescriptor;

/* battle_stage_state as battle_stage_load_entry_records reads it: the selected index
 * unsigned (the shared BattleStageState has it signed, and the host widens the two
 * differently), so this view stays. */
_Static_assert(__builtin_offsetof(BattleCharacterSwitchMotionInner, destination_218) == 0x218, "the battle state keeps retail layout");
_Static_assert(__builtin_offsetof(BattleCharacterSwitchMotionInner, resource_228) == 0x228, "the embedded model reference's handle");
_Static_assert(__builtin_offsetof(BattleCharacterSwitchMotionResourceHolder, root_08) == __builtin_offsetof(BattleResourceNode, model_08), "the registry node's model file");
_Static_assert(__builtin_offsetof(BattleCharacterSwitchMotionMiddle, inner_4C) == 0x50, "the state is the battle object's host pointer at +0x50");
_Static_assert(__builtin_offsetof(State, alternate_204) == 0x204, "the battle state keeps retail layout");
_Static_assert(__builtin_offsetof(Middle, state_4C) == 0x50, "the state is the battle object's host pointer at +0x50");
_Static_assert(__builtin_offsetof(BattleCharacterRecordFlag80000Inner, index_E4) == 0xE4, "the battle state keeps retail layout");
_Static_assert(__builtin_offsetof(BattleCharacterRecordFlag80000Middle, inner_4C) == 0x50, "the state is the battle object's host pointer at +0x50");
_Static_assert(__builtin_offsetof(BattleCharacterStartActionMotionState, alternate_204) == 0x204, "the battle state keeps retail layout");
_Static_assert(__builtin_offsetof(BattleCharacterStartActionMotionMiddle, state_4C) == 0x50, "the state is the battle object's host pointer at +0x50");
_Static_assert(sizeof(IndexedStateRecord) == 0x18, "records are 0x18 retail bytes");
_Static_assert(sizeof(BattleCharacterBlendIntoMotionSnapshot) == 0x10, "the blend snapshot is 0x10 retail bytes");
_Static_assert(sizeof(BattleCharacterBlendIntoMotionState) == 0xE0, "the battle state keeps retail layout");
_Static_assert(__builtin_offsetof(BattleCharacterBlendIntoMotionMiddle, state_4C) == 0x50, "the state is the battle object's host pointer at +0x50");
_Static_assert(sizeof(BattleMotionMatrixSuspendOrResumeNode) == 0x20 && __builtin_offsetof(BattleMotionMatrixSuspendOrResumeNode, state) == 0x18,
               "the host node battle_motion_matrix_push allocates");
_Static_assert(__builtin_offsetof(BattleMemberInitEnemyConfig, extras_66) == 0x66, "config fields at retail offsets (battle_data.h)");
_Static_assert(sizeof(BattleMemberInitPartyBase) == 0x98, "a base table record is 0x98 bytes");
_Static_assert(sizeof(BattleItemMenuFillPageMenuEntry) == 0x10, "a menu entry is 0x10 retail bytes");
_Static_assert(__builtin_offsetof(BattleItemMenuFillPageMenuEntry, data) == 0x08, "entry record at retail +0x08");
_Static_assert(__builtin_offsetof(BattleItemMenuFillPageMenuEntry, text) == 0x0C, "entry text at retail +0x0C");
_Static_assert(sizeof(SkillEntry) == 0x10, "a menu entry is 0x10 retail bytes");
_Static_assert(__builtin_offsetof(SkillEntry, skill) == 0x08, "entry record at retail +0x08");
_Static_assert(__builtin_offsetof(SkillEntry, text) == 0x0C, "entry text at retail +0x0C");
_Static_assert(sizeof(BattleSkillCategoryMenuTaskEntry) == 0x10, "a menu entry is 0x10 retail bytes");
_Static_assert(sizeof(BattleSpecialMenuFillEntry) == 0x10, "a menu entry is 0x10 retail bytes");
_Static_assert(__builtin_offsetof(BattleSpecialMenuFillEntry, resource_08) == 0x08, "entry record at retail +0x08");
_Static_assert(__builtin_offsetof(BattleSpecialMenuFillEntry, aux_0C) == 0x0C, "entry text at retail +0x0C");
_Static_assert(__builtin_offsetof(BattleStageNodeCreateKind5Task, command_0C) == __builtin_offsetof(BattleStdRecord, records_0C), "the .std record's data word");
_Static_assert(sizeof(BattleStageNodeCreateKind5Record) == 0x4C, "stage records keep their retail 0x4C stride");
_Static_assert(__builtin_offsetof(BattleStageNodeCreateKind5Payload, inner_4C) == 0x50, "the work record is the battle object's host pointer at +0x50");
_Static_assert(__builtin_offsetof(BattleStageNodeCreateKind5Node, payload_24) == 0x28, "task slot 0 is at host +0x28");
_Static_assert(__builtin_offsetof(BattleStageNodeCreateKind4Payload, inner_4C) == 0x50, "the work record is the battle object's host pointer at +0x50");
_Static_assert(__builtin_offsetof(BattleStageNodeCreateKind4Node, payload_24) == 0x28, "task slot 0 is at host +0x28");
_Static_assert(__builtin_offsetof(PlayerTask, player_0C) == __builtin_offsetof(BattleStdRecord, records_0C),
               "the .std record's data word");
_Static_assert(__builtin_offsetof(BattleStageLoadEntryRecordsDescriptor, values_08) == __builtin_offsetof(BattleResourceNode, model_08), "the node's model file");

extern EnemyMove enemy_moves[];
extern char battle_motion_matrix_delete_error[];
extern char battle_motion_matrix_add_error[];
extern int battle_event_ids[];
extern const BattlePartyMemberRecomputeStatsBase character_records[];
extern BattlePartyMemberRecomputeStatsWeapon weapon_records[];
extern BattleMemberCanEquipGear armor_records[];
extern BattleMemberCanEquipGear accessory_records[];
extern s8 battle_status_effects[];
extern void *magic_descriptions[];
extern void *weapon_descriptions[];
extern void *armor_descriptions[];
extern void *accessory_descriptions[];
extern void *item_descriptions[];
extern s16 battle_music_mood_characters[];
extern BattleCommandRecord battle_command_records[];
extern BattleSlotMotion battle_slots[];
extern BattleSetup battle_setup;
extern s16 battle_slot_characters[];
extern SkiesBattleMember *battle_members[];
extern BattleMotionMatrixSuspendOrResumeNode motion_matrix_list;
extern BattleStageState battle_stage_state;
extern BattleCameraGlobals battle_camera_globals;
extern BattleSlotRefundPendingCostInput pad_inputs[];
extern BattlePartyMemberRecomputeStatsLevel party_derived_stats[];
extern u8 event_flag_bits[];
extern void *battle_motion_matrix;
extern s32 battle_command_menu_value;
extern s32 battle_command_menu_mask;
extern s8 battle_item_targets[4];
extern s8 battle_item_target_flags[4];
extern s8 battle_menu_readiness;
extern s8 battle_wheel_option6_ready;
extern s32 battle_menu_display_open;
extern s8 *battle_wheel_flags;
extern s32 boss_music_m0462_layout;
extern BattleMenuDispatchModeObject *battle_category_menu_task;
extern BattleMenuDispatchModeObject *battle_special_menu_running;
extern BattleMenuDispatchModeObject *battle_skill_menu;
extern BattleMenuDispatchModeObject *battle_category_menu;
extern BattleMenuDispatchModeObject *battle_item_menu;
extern BattleMenuDispatchModeObject *battle_refund_task;
extern BattleMenuDispatchModeObject *battle_skill_category_menu;
extern BattleMenuDispatchModeObject *command_ring_task;
extern BattleLogMessage *battle_log_message;
extern s32 battle_party_left_to_act;
extern s32 battle_previous_selected_slot;
extern s32 battle_turn_slot;
extern s8 acting_battle_slot;
extern s32 current_battle_phase_step;
extern s32 current_battle_phase;
extern BattleEventFormation *battle_event_formation;
extern BattleSetupMembersAndFormationEventFile *battle_event_file;
extern BattleSetupMembersAndFormationScene *battle_encounter_file;
extern void* battle_helper_task;
extern s32 debug_battle_mode;
extern s16 battle_step_wait_bits;
extern BattleFormation *battle_formation;
extern s16 battle_enemy_kinds_loaded[4];
extern BattleParty *party_spirit;
extern s32 battle_bank_is_boss;
extern void *encounter_data;
extern s32 active_pad_index;
extern void* task_layer4;

extern int battle_actor_find_record(BattleCharacterStartActionMotionMiddle*, s16, s16);
extern void battle_menu_icon_request_release(void *arg0);
extern void battle_menu_icon_create_task(void *icon_owner);
extern void battle_status_text_request_release(void *);
extern void battle_status_text_create_task(Panel *);
extern void battle_menu_display_request_release(void *data);
extern void battle_menu_display_create_task(void *data);
extern void battle_wheel_menu_request_release(Menu *);
extern void battle_wheel_menu_create_task(Menu *);
extern void *battle_task_kind_callback(int size);
extern void arena_allocate_filled(void *out, int size, int value);
extern s32 battle_stage_lights_start_list(void *player);
extern void *ninja_tree_nth_node_preorder(void *object_tree, u16 target_index_wide);
extern int battle_model_record_read_chunk_value(void *root, GuestPtr *out, u32 value_index, int record_index);
extern void battle_resource_node_destroy(void *state, int destroy_children);
extern s32 battle_resources_ready(void);
extern s32 battle_registry_resources_loaded(void);
extern int battle_resource_node_name_exists(const char *name);
extern int battle_enemy_model_resolve(s16 kind, s16 alternate, s16 normal, void *destination);
extern void battle_enemy_model_name_format(s16 kind, s16 alternate, s16 normal, char *destination);
extern void battle_stage_object_create_for_record(u8 index, SlotStateInput *records, BattleStageLoadEntryRecordsDescriptor *descriptor);
extern short battle_slot_payload_value_06(s32 kind);
extern s32 battle_slot_command_resource_byte(s16 index_wide);
extern void loader_release(SkiesLoader *loader);
extern SkiesLoader *loader_open_sync(const char *path);
extern s32 loader_load_sync(SkiesLoader *loader);
extern s32 file_exists_on_disc(char *path);
extern void debug_print_compiled_out(char *msg, ...);
extern void words_copy_block(void *destination, void *source, u32 size);
extern void arena_free_list0_clone(BattleMotionMatrixSuspendOrResumeNode *node);
extern void *arena_allocate_counted_flagged_list0(int count, int size);
extern void *arena_allocate_tracked(u32 size);
extern s32 inventory_record_value_for_key(BattlePartyMemberRecomputeStatsRecord *record, s32 key);
extern short inventory_item_value_by_kind(s32 item, s32 kind);
extern s8 inventory_equipment_value_by_key(int item, s32 kind);
extern s32 party_member_has_learned(u8 *member, s8 skill);
extern s8 inventory_owned_count(s16 item);
extern s32 item_category(int item);
extern s8 moon_stones_owned_mask(void);
extern s32 party_is_healthy(void);
extern s32 flags_count_set_of_22(void);
extern void sound_request_stop_by_id(s32 enabled);
extern void sound_effect_play(s32 first, s32 second, s32 third);
extern s32 music_queue_request_list(s32 first, s32 count, ...);
extern void* task_set_task(void* parent, void (*callback)(void));
extern s32 fn_8025CB24(char *destination, const char *format, ...);
extern void game_qsort(void *base, s32 count, s32 size, s32 (*compare)(const void *, const void *));
extern void render_matrix_copy_current_out(void *matrix);
extern int render_matrix_invert(void *matrix);
extern void render_matrix_multiply(void *destination, void *source);
extern void render_matrix_copy(void *source, void *destination);
extern void motion_set_node_callback(void (*callback)(void *mapped));
extern void block_copy_bytes(void *destination, void *source, u32 size);
extern void block_fill_bytes(void *destination, s32 value, u32 size);
extern void skies_easy_battles_battle_set_up(void);

void battle_actor_mirror_zero_value_flag(BattleActorMirrorZeroValueFlagRoot *root);
u32 battle_actor_pending_bit31_done(BattleActorPendingBit31DoneRoot *root);
int battle_character_switch_motion(BattleCharacterSwitchMotionMiddle *middle, int value_wide, f32 first, f32 second, u32 flags, int mode_wide, int field_wide);
int battle_character_restart_looping_motion(SkiesTask *root);
u32 battle_character_record_flag_80000(BattleCharacterRecordFlag80000Root *root);
int battle_character_start_action_motion(SkiesTask* root, int mode_wide, int value_wide);
int battle_character_action_motion_id(void* object, int mode_wide, int lookup_value_wide);
int battle_character_blend_into_motion(BattleCharacterBlendIntoMotionMiddle *middle, u32 index, int entry_id, int variant, f32 first, f32 speed);
void battle_motion_matrix_apply_for_handle(void *mapped);
void battle_motion_matrix_suspend_or_resume(void *payload);
void battle_motion_matrix_remove_by_node(void *transform, void *object_tree, int node_index_wide);
void battle_motion_matrix_delete(void *payload, void *mapped);
int battle_motion_matrix_push(void *payload, void *object_tree, int node_index_wide, int state_wide);
void battle_motion_matrix_reset_list(void);
void battle_party_member_recompute_stats(s32 member);
void battle_member_init_enemy(SkiesBattleMember *member, BattleMemberInitEnemyConfig *config);
void battle_member_init_party(int kind_wide, SkiesBattleMember *member);
void battle_setup_members_and_formation(void);
void *battle_enemy_config_lookup(int index_wide);
int battle_party_any_flagged_for_target(void);
void battle_id_table_release(int id_wide);
void battle_id_table_add(int id_wide);
int battle_previous_route_mapped(void);
s32 battle_member_can_equip(s32 member, int item_wide);
void battle_party_slot_load_record(s32 index);
s32 battle_selected_command_state(void);
int battle_resource_class_byte(int index);
int battle_item_class_byte(int index);
int battle_weapon_class_byte(int index);
s32 battle_slot_command_class(s32 index);
u8 battle_move_targeting_code(s32 index);
u32 battle_record_is_able(SkiesBattleMember* record);
int battle_slot_is_able(int index_wide);
void battle_helper_task_spawn(int which);
int battle_skill_menu_compare(short *left, short *right);
BattleLogMessage *battle_log_message_step(void);
void battle_log_message_submit_for_category(s32 category, s32 target, s32 action);
void battle_message_banner_text(char *text);
s32 battle_slot_party_screen_index(s32 slot);
void battle_item_menu_task(BattleItemMenuTaskTask *task);
void battle_slot_refund_pending_cost(BattleSlotRefundPendingCostObject *object);
void battle_menu_task_choose_member(MenuTask *task);
void battle_item_menu_fill_page(BattleItemMenuFillPageMenuData *data);
void battle_menu_task_choose_category_entry(BattleMenuTaskChooseCategoryEntryMenuTask *task);
void battle_skill_menu_fill(SkillMenu *menu);
void battle_slot_pending_item_reservation(s32 index, int value_wide, s32 type);
void battle_skill_category_menu_task(BattleSkillCategoryMenuTaskObject *object);
void battle_command_store_and_open_cursor(BattleCommandStoreAndOpenCursorObject *object, s32 index, int value_wide, s32 type);
s32 battle_smove_list(s32 member, void *memberData, BattleSmoveListSkillMenu *menu);
void battle_skill_menu_task(Task *task);
void battle_special_menu_fill(BattleSpecialMenuFillState *state);
void battle_special_menu_task(BattleSpecialMenuTaskMenuTask *task);
void battle_menu_dispatch_mode(s32 index);
void battle_party_slot_character_id(Panel *panel);
s32 battle_menu_readiness_score(void);
void battle_command_menu_task(BattleCommandMenuTaskTask *task);
void battle_menu_task_finish(BattleMenuDispatchModeObject *task);
void battle_menu_tasks_finish(void);
void battle_command_menu_open(void);
void battle_music_mood_task(BattleMusicMoodTaskTask *task);
void battle_helper_task_small(BattleHelperTaskSmallTask *task);
void battle_stage_node_create_kind5(BattleStageNodeCreateKind5Task *task);
void battle_stage_node_create_kind4(BattleStageNodeCreateKind5Task *task);
void battle_stage_lights_start_from_record(PlayerTask *task);
void battle_stage_load_entry_records(SlotStateInput *header);

/* --- 0x80075D24: set an actor's flag 2 while its +0x68 value is zero --- */

/* Mirrors "value_68 == 0.0f" into bit 2 of flags_F0 of the task's state
   block (task +0x24 -> +0x4C). Caller: battle_character_draw_and_advance. */
/*
 * battle_actor_mirror_zero_value_flag: set an actor's flag 2 while its +0x68 value is zero.
 *
 * Game: in the state block (root +0x24, +0x4C) sets bit 2 of +0xF0 when the float at +0x68 is 0.0,
 *   else clears it.
 * In: the root.
 * Out: none.
 * Side effects: writes the state.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void battle_actor_mirror_zero_value_flag(BattleActorMirrorZeroValueFlagRoot *root) {
    BattleActorMirrorZeroValueFlagInner *inner = ((BattleActorMirrorZeroValueFlagMiddle *)TASK_SLOT0(root))->inner_4C;

    /* lbl_80348A70 is 0.0f. */
    if (0.0f == inner->value_68) {
        inner->flags_F0 |= 2;
        return;
    }

    if (inner->flags_F0 & 2) {
        inner->flags_F0 &= ~2;
    }
}

/* --- 0x80075D64: poll an actor's pending bit 31 --- */

/* Returns 1 unless bit 31 of the state block's flags_EC is set and
   value_68 is still below 1.0f (lbl_80348A74). Reaching 1.0f clears bit 31
   and returns 1. Many actor-turn callers poll it. */
/*
 * battle_actor_pending_bit31_done: poll an actor's pending bit 31.
 *
 * Game: true when bit 31 of +0xEC is clear, or clears it once the float at +0x68 reaches 1.0.
 * In: the root.
 * Out: 1 when done.
 * Side effects: may clear the bit.
 * Confirmed: read from the decompiled source; not traced in a run
 */
u32 battle_actor_pending_bit31_done(BattleActorPendingBit31DoneRoot *root) {
    BattleActorPendingBit31DoneInner *inner = ((BattleActorPendingBit31DoneMiddle *)TASK_SLOT0(root))->inner_4C;

    if (!(inner->flags_EC & 0x80000000)) {
        return 1;
    }

    if (inner->value_68 >= 1.0f) {
        u32 cleared_flags = inner->flags_EC & 0x7FFFFFFF;
        u32 result = 1;
        inner->flags_EC = cleared_flags;
        return result;
    }

    return 0;
}

/* --- 0x80075DAC: switch a battle character's motion, loading an external motion model when the record asks --- */

/*
 * Departure from the decomp: the battle object keeps
 * its model reference in retail layout (battle_object.h): its handle (+0x10) is a
 * guest address of a host registry node (BattleResourceNode, model file at host
 * +0x08) and its state stays the host pointer at +0x50. The 0x29C battle state
 * keeps retail layout: its animation words (+0x5C, +0x60) hold battle_model_record_read_chunk_value's 32-bit
 * guest addresses (read into 32-bit locals; the decomp's pointer locals would keep
 * 4 undefined bytes), and the model reference embedded at +0x218 (battle_model_reference_fill's,
 * through battle_enemy_model_resolve) has its model and handle words (+0x218, +0x228) as guest
 * addresses.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * Does nothing (returns 1) when the motion is already current and neither the
 * record (flag 0x04000000) nor the state (flags 1, 0x80000) forces a restart. With
 * record flag 0x80000 it releases the previous external motion model unless still
 * loaded, loads the one named for the action (battle_enemy_model_resolve into the state's +0x218
 * model reference) and takes its first motion; otherwise it takes motion `value`
 * from the character's own model. It reads the motion (and the next one with flag
 * 0x40000000) with battle_model_record_read_chunk_value, returning 0 when missing, and stores them with the
 * motion id, blend values and a zero frame.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

int battle_character_switch_motion(BattleCharacterSwitchMotionMiddle *middle, int value_wide, f32 first, f32 second,
                u32 flags, int mode_wide, int field_wide) {
    /* skies: narrowed on entry, as on PowerPC */
    u16 value = (u16)value_wide;
    s16 mode = (s16)mode_wide;
    s16 field = (s16)field_wide;
    char name[0x20];
    GuestPtr value_5C;
    GuestPtr value_60 = 0;
    void *root;
    s16 value_index;
    BattleCharacterSwitchMotionInner *inner = middle->inner_4C;

    if ((u16)value == inner->current_64 &&
        (flags & 0x04000000) == 0 &&
        (inner->flags_EC & 1) == 0 &&
        (inner->flags_F0 & 0x00080000) == 0) {
        return 1;
    }

    if ((flags & 0x00080000) != 0) {
        battle_enemy_model_name_format(inner->kind_06, inner->alternate_08, inner->normal_02,
                    name);
        if (battle_resource_node_name_exists(name) == 0 && inner->resource_228 != 0) {
            battle_resource_node_destroy(HOST(inner->resource_228), 1);
        }
        battle_enemy_model_resolve(mode, field, inner->normal_02,
                    &inner->destination_218);
        root = ((BattleCharacterSwitchMotionResourceHolder *)HOST(inner->resource_228))->root_08;
        value_index = 0;
    } else {
        root = ((BattleCharacterSwitchMotionResourceHolder *)HOST(middle->holder_10))->root_08;
        value_index = (s16)value;
    }

    if (battle_model_record_read_chunk_value(root, &value_5C, value_index,
                    middle->record_16) == 0) {
        return 0;
    }

    if ((flags & 0x40000000) != 0 &&
        battle_model_record_read_chunk_value(root, &value_60, value_index + 1,
                    middle->record_16) == 0) {
        return 0;
    }

    inner->value_5C = value_5C;
    inner->current_64 = value;
    inner->first_68 = first;
    inner->second_6C = second;
    inner->value_70 = 0;
    inner->value_60 = value_60;
    return 1;
}

/* --- 0x80075F2C: restart a battle character's current looping record's motion --- */

/*
 * Departure from the decomp: the 0x29C battle state keeps retail layout
 * (battle_object.h): its records (+0xDC) are a guest address, which the host view
 * would move to +0xE0 along with the record index (+0xE4) and the alternate record
 * (+0x204).
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * When the current record (+0xE4) is of type 1, starts its motion (or the alternate
 * record's for modes 2 and 7) from the start with the record's blend and flags
 * (battle_character_switch_motion) and returns 1; otherwise 0.
 */

int battle_character_restart_looping_motion(SkiesTask *root) {
    Middle *middle = ((Middle *)TASK_SLOT0(root));
    State *state = middle->state_4C;
    s16 value;
    f32 first;
    f32 second;
    u32 flags;
    u16 selected;
    s16 field;

    if (((StateRecord *)HOST(state->records_DC))[state->index_E4].type_02 != 1) {
        return 0;
    }

    if ((state->mode_06 == 2 || state->mode_06 == 7) &&
        state->alternate_204 != 0) {
        value = ((StateRecord *)HOST(state->records_DC))[state->alternate_204].value_06;
    } else {
        value = ((StateRecord *)HOST(state->records_DC))[state->index_E4].value_06;
    }

    first = 0.0f;
    second = ((StateRecord *)HOST(state->records_DC))[state->index_E4].value_14;
    flags = ((StateRecord *)HOST(state->records_DC))[state->index_E4].flags_08;
    selected = (u16)value;
    field = state->field_08;
    ((int (*)(Middle *, u16, f32, f32, u32, s16, s16))battle_character_switch_motion)(middle, selected, first, second, flags,
                 state->mode_06, field);
    return 1;
}

/* --- 0x80075FCC: read flag 0x80000 of a battle character's current record --- */

/*
 * Departure from the decomp: the 0x29C battle state keeps retail layout
 * (battle_object.h): its records (+0xDC) are a guest address, which the host view
 * would move to +0xE0 along with the record index (+0xE4).
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * Returns bit 19 of the current record's flags (records at +0xDC, 0x18-byte stride,
 * index at +0xE4).
 */

/* Returns bit 19 of flags_08 of the current record
   (records_DC[index_E4], stride 0x18) of the task's state block. */

u32 battle_character_record_flag_80000(BattleCharacterRecordFlag80000Root *root) {
    BattleCharacterRecordFlag80000Inner *inner = ((BattleCharacterRecordFlag80000Middle *)TASK_SLOT0(root))->inner_4C;

    return (((BattleCharacterRecordFlag80000Record *)HOST(inner->records_DC))[inner->index_E4].flags_08 >> 19) & 1;
}

/* --- 0x80075FF0: start a battle character's motion for an action --- */

/*
 * Departure from the decomp: the 0x29C battle state keeps retail layout (battle_object.h): its
 * records (+0xDC) are a guest address, which the host view would move to +0xE0
 * along with every later field.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * Unless the state holds its motion (flags 0x80000, 0x800), finds the record for
 * (mode, value) (battle_actor_find_record) and starts its motion (or the alternate record's for
 * modes 2 and 7) from the start with the record's blend and flags (battle_character_switch_motion);
 * records the index at +0xE6 and returns battle_character_switch_motion's result.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

static inline int select_value(SkiesTask* root, int mode_wide, int value_wide) {
    s16 mode = (s16)mode_wide; s16 value = (s16)value_wide; /* skies: narrowed on entry, as on PowerPC */
    BattleCharacterStartActionMotionMiddle* middle = ((BattleCharacterStartActionMotionMiddle *)TASK_SLOT0(root));
    BattleCharacterStartActionMotionState* state = middle->state_4C;
    int index = battle_actor_find_record(middle, mode, value);
    if (mode == 2 || mode == 7) {
        s16 selected = state->alternate_204;
        if (selected != 0) return ((StateRecord *)HOST(state->records_DC))[selected].value_06;
    }
    return ((StateRecord *)HOST(state->records_DC))[(s16)index].value_06;
}

int battle_character_start_action_motion(SkiesTask* root, int mode_wide, int value_wide) {
    s16 mode = (s16)mode_wide; s16 value = (s16)value_wide; /* skies: narrowed on entry, as on PowerPC */
    BattleCharacterStartActionMotionMiddle* middle = ((BattleCharacterStartActionMotionMiddle *)TASK_SLOT0(root));
    BattleCharacterStartActionMotionState* state = middle->state_4C;
    int index;
    int selected;
    int result;
    if (state->flags_F0 & 0x80000) return 0;
    if (state->flags_F0 & 0x800) return 0;
    index = battle_actor_find_record(middle, mode, value);
    selected = select_value(root, mode, value);
    result = ((int (*)(BattleCharacterStartActionMotionMiddle *, u16, f32, f32, u32, s16, s16))battle_character_switch_motion)(middle, (u16)selected, 0.0f,
        ((StateRecord *)HOST(state->records_DC))[(s16)index].value_14,
        ((StateRecord *)HOST(state->records_DC))[(s16)index].flags_08, mode, value);
    state->previous_E6 = index;
    return result;
}

/* --- 0x800760EC: read the motion id of a battle character's record for an action --- */

/*
 * Departure from the decomp: the task's slot 0 (its battle object) is at
 * host +0x28 (task.h), where the decomp reads retail +0x24, and the battle state is
 * the battle object's host pointer at +0x50 (battle_object.h), where the decomp
 * reads retail +0x4C. The 0x29C battle state keeps retail layout: its records word
 * (+0xDC) is a guest address.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0009 (task header); Decision 0010.
 *
 * Finds the record for (mode, value) (battle_actor_find_record) and returns its motion id
 * (+0x06), or the alternate record's (+0x204) for modes 2 and 7.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

int battle_character_action_motion_id(void* object, int mode_wide, int lookup_value_wide) {
    /* skies: narrowed on entry, as on PowerPC */
    short mode = (short)mode_wide;
    short lookup_value = (short)lookup_value_wide;
    unsigned char* container = (unsigned char*)((SkiesTask*)object)->slots[0];
    unsigned char* state = (unsigned char*)BATTLE_OBJECT_STATE(container);
    int index = battle_actor_find_record(container, mode, lookup_value);

    if (mode == 2 || mode == 7) {
        short selected = *(short*)(state + 0x204);
        if (selected != 0) {
            IndexedStateRecord* records = (IndexedStateRecord*)HOST(*(GuestPtr*)(state + 0xDC));
            return records[selected].value_06;
        }
    }

    {
        IndexedStateRecord* records = (IndexedStateRecord*)HOST(*(GuestPtr*)(state + 0xDC));
        return records[(short)index].value_06;
    }
}

/* --- 0x80076170: blend a battle character into a new motion, keeping the old one for the crossfade --- */

/*
 * Departure from the decomp: the 0x29C battle state keeps
 * retail layout (battle_object.h): its secondary animation word (+0x60), the two
 * animation words of the blend snapshot (+0x84, +0x88) and the records (+0xDC) are
 * guest addresses, which the host view would move along with every later field; the
 * snapshot's second word is written as a 4-byte slot.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * Saves the current motion and frame as the blend source (+0x74, +0x7C) and, for a
 * two-part motion, the secondary one in the snapshot (+0x84); starts the motion for
 * the action (battle_character_switch_motion, keeping the record's flag 0x80000 and marking two-part
 * blends); on success records the new motion and frame as the blend target, resets
 * the frame and sets the blend speed. Returns battle_character_switch_motion's result.
 */

int battle_character_blend_into_motion(BattleCharacterBlendIntoMotionMiddle *middle, u32 index, int entry_id, int variant,
                f32 first, f32 speed) {
    BattleCharacterBlendIntoMotionState *state = middle->state_4C;
    void *saved = 0;
    u32 flags = 0;
    s16 record_index;
    u16 selected_index;
    int result;

    state->field_74 = state->field_5C;
    state->field_7C = state->field_68;

    if (state->field_60 != 0) {
        saved = &state->snapshot_84;
        flags = 0x40000000;
        ((BattleCharacterBlendIntoMotionSnapshot *)saved)->field_00 = state->field_60;
        ((BattleCharacterBlendIntoMotionSnapshot *)saved)->field_08 = state->field_68;
    }

    record_index = (s16)((int (*)(BattleCharacterBlendIntoMotionMiddle *, int, int))battle_actor_find_record)(middle, entry_id, variant);
    if ((((BattleCharacterBlendIntoMotionStateRecord *)HOST(state->records_DC))[record_index].flags_08 & 0x00080000) != 0) {
        flags |= 0x00080000;
    }

    selected_index = (u16)index;
    result = ((int (*)(BattleCharacterBlendIntoMotionMiddle *, u16, f32, f32, u32, int, int))battle_character_switch_motion)(middle, selected_index, first, 1.0f,
                         flags, entry_id, variant);
    if (result == 0) {
        return result;
    }

    {
        state->field_78 = state->field_5C;
        state->field_80 = first;

        if (state->field_60 != 0) {
            *(GuestPtr *)((char *)saved + 4) = state->field_60;
            *(f32 *)((char *)saved + 0xC) = first;
        }

        state->field_68 = 0.0f;
        state->field_6C = speed;
        state->field_70 = 0;
    }

    return result;
}

/* --- 0x8007629C: apply or release the matrix state of every registration of a handle --- */

/*
 * battle_motion_matrix_apply_for_handle: apply or release the matrix state of every registration of a handle.
 *
 * Game: the hook a motion's walk calls at each node of a battle's trees (motion_set_node_callback):
 *   for each registration (battle_motion_matrix_push) of that node, copies the matrix it is drawn
 *   under, relative to the battle camera (state 0) or as it is (state 1). Weapons and attached
 *   effects are placed with the copies later in the tick.
 * In: the node (mapped).
 * Out: none.
 * Side effects: writes the registrations' matrices. Port: when the 2.0 scene records a draw, it
 *   runs at the record, not at the draw (copy_matrices, src/features/graphics/scene.c).
 * Confirmed: read from the decompiled source; not traced in a run
 */
void battle_motion_matrix_apply_for_handle(void *mapped) {
    BattleMotionMatrixApplyForHandleNode *node = (*(BattleMotionMatrixApplyForHandleNode *)&motion_matrix_list).next;

    while (node != 0) {
        if (mapped == node->mapped) {
            switch (node->state) {
            case 0:
                render_matrix_copy(node->matrix, battle_camera_globals.matrix);
                render_matrix_invert(node->matrix);
                render_matrix_copy_current_out(battle_motion_matrix);
                render_matrix_multiply(node->matrix, battle_motion_matrix);
                break;
            case 1:
                render_matrix_copy_current_out(node->matrix);
                break;
            }
        }

        node = node->next;
    }
}

static int tree_holds(const NjObject *node, const void *wanted) {
    for (; node != 0; node = (const NjObject *)HOST(node->next)) {
        if (node == wanted || (node->child != 0 && tree_holds((const NjObject *)HOST(node->child), wanted))) {
            return 1;
        }
    }
    return 0;
}

/* Port: whether a registration above waits for a node of the tree (scene_hooks.h). The game
 * empties the list when a battle starts, not when one ends, so after a battle it points into
 * freed memory. The game walks it only from the hook above, which the field replaces with its
 * own (frame_callbacks_clear_and_hook): while another hook is installed, the list is not read. */
extern void (*node_draw_hook)(void *node); /* what a motion's walk calls at each node (motion.c) */

int skies_battle_wants_matrices(const void *tree) {
    const BattleMotionMatrixApplyForHandleNode *node;

    if (node_draw_hook != battle_motion_matrix_apply_for_handle) {
        return 0;
    }
    node = (*(BattleMotionMatrixApplyForHandleNode *)&motion_matrix_list).next;
    for (; node != 0; node = node->next) {
        if (node->state <= 1 && tree_holds((const NjObject *)tree, node->mapped)) {
            return 1;
        }
    }
    return 0;
}

/* Port: whether a registration waits for this very node, for the hook the 2.0 scene puts in the
 * place of the one above while it draws (note_hand, src/features/graphics/scene.c). */
int skies_battle_wants_matrix(const void *wanted) {
    const BattleMotionMatrixApplyForHandleNode *node = (*(BattleMotionMatrixApplyForHandleNode *)&motion_matrix_list).next;

    for (; node != 0; node = node->next) {
        if (node->mapped == wanted && node->state <= 1) {
            return 1;
        }
    }
    return 0;
}

/* --- 0x80076344: suspend or resume a payload's motion matrix nodes --- */

/*
 * Departure from the decomp: the node {next, payload, mapped, state} is a host record private to
 * the motion_matrix_list list, 0x20 host bytes in the view battle_motion_matrix_push allocates it with
 * and battle_motion_matrix_apply_for_handle and battle_motion_matrix_delete walk it with. The decomp's view put a 4-byte pad
 * where the host node has its 8-byte `mapped` pointer, so the state byte was read at
 * host +0x14 instead of +0x18 and the toggle flipped a byte of `mapped`.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes).
 *
 * Toggles bit 0x80 of `state` on every GetMotMat list node (motion_matrix_list) whose
 * payload matches; battle_motion_matrix_apply_for_handle only acts on states 0 and 1, so the bit suspends or
 * resumes the entry. Caller: battle_weapon_effect_controller_task.
 */

void battle_motion_matrix_suspend_or_resume(void *payload) {
    BattleMotionMatrixSuspendOrResumeNode *node;
    BattleMotionMatrixSuspendOrResumeNode *cursor = &motion_matrix_list;

    while ((node = cursor->next) != 0) {
        if (node->payload == payload) {
            node->state ^= 0x80;
        }

        if (cursor->next == 0) {
            return;
        }
        cursor = cursor->next;
    }
}

/* --- 0x8007638C: remove a motion-matrix registration by tree position --- */

/* Resolves the mapped handle through ninja_tree_nth_node_preorder(object_tree, node_index) and removes
   the (transform, handle) registrations through battle_motion_matrix_delete (bDelGetMotMat). */
/*
 * battle_motion_matrix_remove_by_node: remove a motion-matrix registration by tree position.
 *
 * Game: resolves the n-th node of the tree (ninja_tree_nth_node_preorder) and calls battle_motion_matrix_delete for it.
 * In: owner, tree root, n (16-bit).
 * Out: none.
 * Side effects: as the callee.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void battle_motion_matrix_remove_by_node(void *transform, void *object_tree, int node_index_wide) { u16 node_index = (u16)node_index_wide; /* skies: narrowed on entry, as on PowerPC */
    void *temp = ((void * (*)(void *, int))ninja_tree_nth_node_preorder)(object_tree, node_index);
    battle_motion_matrix_delete(transform, temp);
}

/* --- 0x800763D0: bDelGetMotMat (name from its error string battle_motion_matrix_delete_error) --- */

/* bDelGetMotMat (name from its error string battle_motion_matrix_delete_error): unlinks and
   frees every motion_matrix_list list node that matches both payload and mapped. */
void battle_motion_matrix_delete(void *payload, void *mapped) {
    BattleMotionMatrixSuspendOrResumeNode *node;
    BattleMotionMatrixSuspendOrResumeNode *cursor = &motion_matrix_list;

    if (cursor->next == 0) {
        /* Empty-list diagnostic; debug_print_compiled_out is an empty stub in retail. */
        debug_print_compiled_out(battle_motion_matrix_delete_error);
    }

    while ((node = cursor->next) != 0) {
        if (node->payload == payload && node->mapped == mapped) {
            cursor->next = node->next;
            /* After an unlink the cursor still advances, so the node that followed
               the removed one is never tested (retail behaviour). */
            arena_free_list0_clone(node);
        }

        if (cursor->next == 0) {
            return;
        }

        cursor = cursor->next;
    }
}

/* --- 0x80076478: push a motion matrix node --- */

/*
 * Departure from the decomp: the node
 * {next, payload, mapped, state} is a host record private to the motion_matrix_list list
 * (battle_motion_matrix_apply_for_handle, battle_motion_matrix_delete walk it with the same host view), 0x20 host bytes, so it
 * is allocated at sizeof instead of retail's 0x10, which the host node overran.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes).
 *
 * bAddGetMotMat: allocates a node {next, payload, mapped, state} with mapped =
 * ninja_tree_nth_node_preorder(object_tree, node_index) and pushes it at the head of the motion_matrix_list list. Always
 * returns 1.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

/* bAddGetMotMat (name from its error string battle_motion_matrix_add_error): allocates a
   0x10-byte node {next, payload, mapped, state} and pushes it at the head
   of the motion_matrix_list list. Always returns 1. */
int battle_motion_matrix_push(void *payload, void *object_tree, int node_index_wide, int state_wide) {
    u16 node_index = (u16)node_index_wide; u8 state = (u8)state_wide; /* skies: narrowed on entry, as on PowerPC */
    BattleMotionMatrixSuspendOrResumeNode *node;
    BattleMotionMatrixSuspendOrResumeNode *mapped = ninja_tree_nth_node_preorder(object_tree, node_index);
    BattleMotionMatrixSuspendOrResumeNode *head = &motion_matrix_list;

    /* The diagnostics are no-ops (debug_print_compiled_out is empty); execution continues. */
    if (payload == 0 || mapped == 0) {
        debug_print_compiled_out(battle_motion_matrix_add_error);
    }

    node = arena_allocate_counted_flagged_list0(1, sizeof(BattleMotionMatrixSuspendOrResumeNode));
    if (node == 0) {
        debug_print_compiled_out(battle_motion_matrix_add_error);
    }

    node->payload = payload;
    node->mapped = mapped;
    node->state = state;
    node->next = head->next;
    head->next = node;

    return 1;
}

/* --- 0x8007651C: reset the motion matrix list at battle start --- */

/*
 * Departure from the decomp: the node {next, payload, mapped, state} is a host record private to the
 * motion_matrix_list list, 0x20 host bytes in the view battle_motion_matrix_push allocates it with and
 * battle_motion_matrix_apply_for_handle, battle_motion_matrix_delete and battle_motion_matrix_suspend_or_resume walk it with. The decomp's view put a
 * 4-byte pad where the host node has its 8-byte `mapped` pointer; this unit only
 * clears the head's `next`, so the view is declared as the others have it, which
 * leaves motion_matrix_list with one host layout (config/retail_data.json takes this
 * unit's).
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes).
 *
 * Battle-start reset of the GetMotMat list (motion_matrix_list): empties it, installs
 * battle_motion_matrix_apply_for_handle as the render-node callback and allocates the 0x40-byte battle_motion_matrix.
 * Caller: battle_start_reset_subsystems.
 */

void battle_motion_matrix_reset_list(void) {
    BattleMotionMatrixSuspendOrResumeNode *head = &motion_matrix_list;
    BattleMotionMatrixSuspendOrResumeNode *node = 0;

    head->next = node;

    /* `node` is 0 here, so this free loop never runs: old nodes are
       dropped, not freed (retail behaviour). */
    while (node != 0) {
        BattleMotionMatrixSuspendOrResumeNode *next = node->next;
        arena_free_list0_clone(node);
        node = next;
    }

    motion_set_node_callback(battle_motion_matrix_apply_for_handle);
    battle_motion_matrix = arena_allocate_tracked(0x40);
}

/* --- 0x80076584: recompute a party member's battle stats --- */

static inline s32 accessory_bonus(s32 member, s32 kind)
{
    s32 sum = 0;
    s32 item;

    item = (u8)((BattlePartyMemberRecomputeStatsMember * *)&battle_members)[member]->accessory_102;
    if (item != -1) {
        sum = inventory_item_value_by_kind(item, kind);
    }
    item = (u8)((BattlePartyMemberRecomputeStatsMember * *)&battle_members)[member]->accessory_104;
    if (item != -1) {
        sum = (s16)(sum + inventory_item_value_by_kind(item, kind));
    }
    return sum;
}

static inline s32 weapon_bonus(s32 member, s32 kind)
{
    return inventory_record_value_for_key(weapon_records[(u8)((BattlePartyMemberRecomputeStatsMember * *)&battle_members)[member]->class_B6].entries_1C, kind);
}

static inline s32 base_value(const BattlePartyMemberRecomputeStatsBase *base, s32 index)
{
    return base->values_34[index];
}

/*
 * battle_party_member_recompute_stats: recompute a party member's battle stats.
 *
 * Game: rebuilds the derived stats from the class table, the base table character_records and the
 *   member record: base plus accessory bonuses and the party's skill modifiers.
 * In: the member.
 * Out: none.
 * Side effects: writes the member record.
 * Confirmed: the decompiled source, which titles it so; not traced in a run
 */
void battle_party_member_recompute_stats(s32 member)
{
    BattlePartyMemberRecomputeStatsMember *record;
    CharacterRecord *class_info;
    const BattlePartyMemberRecomputeStatsBase *base;
    s32 kind;
    s32 i;
    s32 j;
    s32 sum;
    s32 value;
    s32 total;
    s32 stat;
    s32 mp_bonus;

    kind = game_progress.party[member];
    record = ((BattlePartyMemberRecomputeStatsMember * *)&battle_members)[member];
    base = &character_records[kind];
    class_info = &game_progress.characters[kind];
    party_spirit->value_03 = -1;
    for (i = 0; i <= 3; i++) {
        if (((BattlePartyMemberRecomputeStatsMember * *)&battle_members)[i] != 0) {
            value = inventory_equipment_value_by_key(((BattlePartyMemberRecomputeStatsMember * *)&battle_members)[i]->accessory_104, 0x53);
            if (value != -1) {
                party_spirit->value_03 = value;
            }
        }
    }
    party_spirit->value_02 = -1;
    for (j = 0; j <= 3; j++) {
        if (((BattlePartyMemberRecomputeStatsMember * *)&battle_members)[j] != 0) {
            value = inventory_equipment_value_by_key(((BattlePartyMemberRecomputeStatsMember * *)&battle_members)[j]->accessory_104, 0x51);
            if (value != -1) {
                party_spirit->value_02 = value;
            }
        }
    }

    record->status_20 &= 0xFFF8FFB3;
    if ((s16)accessory_bonus(member, 0x40) != 0) {
        record->status_20 |= 8;
    }
    party_derived_stats[kind].attack_06 = game_progress.characters[kind].spirit;
    if ((s16)accessory_bonus(member, 0x44) != 0) {
        record->status_20 |= 0x10000U;
        party_derived_stats[kind].attack_06 = 0;
    }
    if ((s16)accessory_bonus(member, 0x41) != 0) {
        record->status_20 |= 4;
    }
    if ((s16)accessory_bonus(member, 0x42) != 0) {
        record->status_20 |= 0x40;
    }
    record->regen_10A = 0;
    sum = accessory_bonus((s8)member, 0x4E);
    if ((s16)sum != 0) {
        record->status_20 |= 0x40000U;
        record->regen_10A = sum;
    }
    record->drain_10C = 0;
    sum = accessory_bonus(member, 0x4D);
    if ((s16)sum != 0) {
        record->status_20 |= 0x20000U;
        record->drain_10C = sum;
    }
    record->hp_grow_B8 = accessory_bonus(member, 0x4E);
    record->hp_max_00 = record->hp_grow_B8 + record->hp_bonus_02;
    record->mp_grow_BA = base->mp_24;
    record->mp_grow_BA += accessory_bonus(member, 0x49);
    record->mp_max_08 = record->mp_grow_BA + record->mp_bonus_0A;

    for (j = 0; j < 6; j++) {
        stat = base_value(base, j);
        total = stat + accessory_bonus(member, j + 0x20);
        total += weapon_bonus(member, j + 0x20);
        record->value_base_BC[j] = total;
        stat = total;
        stat += record->bonus_34[j];
        record->values_28[j] = stat;
    }
    for (i = 0; i < 16; i++) {
        value = base->resist_40[i];
        total = value + accessory_bonus(member, i + 0x30);
        total += weapon_bonus(member, i + 0x30);
        record->resist_base_C8[i] = total;
        record->resist_40[i] = total + record->resist_bonus_60[i];
    }
    for (i = 0; i < 5; i++) {
        total = class_info->stats_3A[i];
        total += accessory_bonus(member, i);
        total += weapon_bonus(member, i);
        record->stat_base_E8[i] = total;
        record->stats_80[i] = total + record->stat_bonus_8A[i];
        if (record->stats_80[i] > 999) {
            record->stats_80[i] = 999;
        }
    }
    total = record->stat_base_E8[0];
    total += accessory_bonus(member, 0x10);
    total += weapon_bonus(member, 0x10);
    total += weapon_records[(u8)((BattlePartyMemberRecomputeStatsMember * *)&battle_members)[member]->class_B6].attack_18;
    record->derived_base_F2[0] = total;
    record->derived_94[0] = total + record->derived_bonus_A0[0];
    if (record->derived_94[0] > 999) {
        record->derived_94[0] = 999;
    }
    total = record->stat_base_E8[2];
    total += accessory_bonus(member, 0x11);
    total += weapon_bonus(member, 0x11);
    record->derived_base_F2[1] = total;
    record->derived_94[1] = total + record->derived_bonus_A0[1];
    if (record->derived_94[1] > 999) {
        record->derived_94[1] = 999;
    }
    total = record->stat_base_E8[2];
    total += accessory_bonus(member, 0x12);
    total += weapon_bonus(member, 0x12);
    record->derived_base_F2[2] = total;
    record->derived_94[2] = total + record->derived_bonus_A0[2];
    if (record->derived_94[2] > 999) {
        record->derived_94[2] = 999;
    }
    stat = weapon_records[(u8)((BattlePartyMemberRecomputeStatsMember * *)&battle_members)[member]->class_B6].hit_1A;
    total = stat + accessory_bonus(member, 0x13);
    total += weapon_bonus(member, 0x13);
    record->derived_base_F2[3] = total;
    record->derived_94[3] = total + record->derived_bonus_A0[3];
    if (record->derived_94[3] > 999) {
        record->derived_94[3] = 999;
    }
    total = record->stat_base_E8[3];
    total += accessory_bonus(member, 0x14);
    total += weapon_bonus(member, 0x14);
    record->derived_base_F2[4] = total;
    record->derived_94[4] = total + record->derived_bonus_A0[4];
    if (record->derived_94[4] > 999) {
        record->derived_94[4] = 999;
    }

    if (record->status_20 & 8) {
        ((BattlePartyMemberRecomputeStatsMember * *)&battle_members)[member]->flags_1C |= 8;
    }
    if (record->status_20 & 4) {
        ((BattlePartyMemberRecomputeStatsMember * *)&battle_members)[member]->flags_1C |= 4;
    }
    if (record->status_20 & 0x10) {
        ((BattlePartyMemberRecomputeStatsMember * *)&battle_members)[member]->flags_1C |= 0x10;
    }
    if (record->status_20 & 0x40) {
        ((BattlePartyMemberRecomputeStatsMember * *)&battle_members)[member]->flags_1C |= 0x40;
        for (i = 0; i < 16; i++) {
            record->resist_40[i] = 0;
        }
    }
    if (record->status_20 & 0x40000) {
        ((BattlePartyMemberRecomputeStatsMember * *)&battle_members)[member]->flags_1C |= 0x40000U;
    }
    if (record->status_20 & 0x20000) {
        ((BattlePartyMemberRecomputeStatsMember * *)&battle_members)[member]->flags_1C |= 0x20000U;
    }
    total = (s8)accessory_bonus(member, 0x4F);
    mp_bonus = weapon_bonus(member, 0x4F);
    total += mp_bonus;
    i = 0;
    do {
        record->resist_base_C8[i] += total;
        record->resist_40[i] += total;
        i++;
    } while (i < 16);
}

/* --- 0x800770B8: initialise an enemy battle member from its config record --- */

/*
 * Departure from the decomp: the member keeps its retail 0x114-byte layout, so the config slot
 * at +0x110 holds a guest address (guest.h) instead of a pointer, which on the host
 * would grow the member past its allocation (decision 0010). The config is in host
 * byte order (battle_data.h).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008; Decision 0010.
 *
 * Clears the state, timer and flags, sets the visible and B9 flags, copies the
 * config's +0x24 word into +0x14 and +0x18, its rank into both rank fields, the six
 * values, sixteen resistances, five stats and six extras into their base and live
 * arrays (zeroing the bonus arrays), then the size bytes, flags halfword and scale;
 * zeroes the remaining counters and stores the config's guest address at +0x110.
 * Host: in a New Game+, the HP and five of the numbers then rise to the party's level
 * (skies_new_game_plus_enemy, docs/new-game-plus.md).
 */
extern void skies_new_game_plus_enemy(SkiesBattleMember *member);

void battle_member_init_enemy(SkiesBattleMember *member, BattleMemberInitEnemyConfig *config)
{
    s32 i;

    member->state = 0;
    member->flag_B8 = 0;
    member->timer = 0;
    member->flag_04 = 0;
    member->visible = 1;
    member->flag_B9 = 1;
    member->flag_06 = 0;
    member->hp = config->flags_24;
    member->hp_max = config->flags_24;
    member->base_rank = config->rank_1C;
    member->rank = config->rank_1C;
    member->field_0A = 0;
    member->field_0C = 0;
    member->field_0E = 0;
    i = 0;
    do {
        member->base_values[i] = config->values_2C[i];
        member->values[i] = config->values_2C[i];
        member->value_bonuses[i] = 0;
        i++;
    } while (i < 6);
    i = 0;
    do {
        member->base_resistances[i] = config->resistances_38[i];
        member->resistances[i] = config->resistances_38[i];
        member->resistance_bonuses[i] = 0;
        i++;
    } while (i < 16);
    i = 0;
    do {
        member->base_stats[i] = config->stats_5C[i];
        member->stats[i] = config->stats_5C[i];
        member->stat_bonuses[i] = 0;
        i++;
    } while (i < 5);
    i = 0;
    do {
        member->base_extras[i] = config->extras_66[i];
        member->extras[i] = config->extras_66[i];
        member->extra_bonuses[i] = 0;
        i++;
    } while (i < 6);
    member->width = config->kind_15;
    member->height = config->element_16;
    member->flags = config->level_1A;
    member->counter_chance = 0;
    member->weapon = 0;
    member->round_flags = 0;
    member->status = 0;
    member->scale = config->scale_28;
    member->base_state = 0;
    member->spirit_bonus = 0;
    member->config = GUEST(config);
    skies_new_game_plus_enemy(member); /* skies: New Game+, as strong as the party */
}

/* --- 0x80077228: initialise a party battle member --- */

/*
 * Departure from the decomp: the
 * member keeps its retail 0x114-byte layout, so the slot at +0x110 holds the guest
 * address (guest.h) of the party member's record in the character base table
 * character_records instead of a pointer, which on the host would grow the member past
 * its allocation (decision 0010).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008; Decision 0010.
 *
 * Initialises the member for party kind `kind` from the save record
 * party_derived_stats[kind], the class entry at game_progress + kind * 0x5C and the base
 * record character_records[kind]: state and visibility, hp and maximum, rank, the values,
 * resistances, stats and extras (base and live, bonuses zeroed), kind, element,
 * level and scale from the base record, the class bytes and halfwords, and the base
 * record's guest address at +0x110. Sibling of battle_member_init_enemy.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

void battle_member_init_party(int kind_wide, SkiesBattleMember *member)
{
    s8 kind = (s8)kind_wide; /* skies: narrowed on entry, as on PowerPC */
    BattleMemberInitPartyRecord *record;
    BattleMemberInitPartyClass *class_info;
    BattleMemberInitPartyBase *base;
    s32 i;
    s8 kind_value;
    u8 element;
    s16 level;
    f32 scale;

    record = ((BattleMemberInitPartyRecord *)&party_derived_stats) + kind;
    class_info = (BattleMemberInitPartyClass *)&((u8 *)&game_progress)[kind * 0x5C];
    base = &((BattleMemberInitPartyBase *)&character_records)[kind];
    member->flag_B8 = record->state_00;
    member->state = (s8)record->state_00;
    member->timer = 0;
    member->flag_04 = 0;
    member->flag_B9 = record->visible_02;
    member->visible = record->visible_02;
    member->flag_06 = 0;
    member->hp = class_info->value_18;
    member->hp_max = class_info->value_1A;
    member->base_rank = record->rank_0E;
    member->rank = record->rank_0E;
    member->field_0A = 0;
    member->field_0C = 0;
    member->field_0E = 0;
    i = 0;
    do {
        member->base_values[i] = record->values_1C[i];
        member->values[i] = record->values_1C[i];
        member->value_bonuses[i] = 0;
        i++;
    } while (i < 6);
    i = 0;
    do {
        member->base_resistances[i] = record->resistances_28[i];
        member->resistances[i] = record->resistances_28[i];
        member->resistance_bonuses[i] = 0;
        i++;
    } while (i < 16);
    i = 0;
    do {
        member->base_stats[i] = record->stats_48[i];
        member->stats[i] = record->stats_48[i];
        member->stat_bonuses[i] = 0;
        i++;
    } while (i < 5);
    i = 0;
    do {
        member->base_extras[i] = record->extras_52[i];
        member->extras[i] = record->extras_52[i];
        member->extra_bonuses[i] = 0;
        i++;
    } while (i < 6);
    /* The base kind and element are read as signed/unsigned bytes ahead of the
     * stores, as retail does. */
    kind_value = base->kind_0D;
    element = base->element_0E;
    member->width = kind_value;
    level = base->level_18;
    member->height = element;
    scale = base->scale_30;
    member->flags = level;
    member->counter_chance = class_info->field_20;
    member->weapon = class_info->field_10;
    member->status = record->flags_14;
    member->base_flags_20 = record->flags_14;
    member->base_state = record->field_0A;
    member->spirit_bonus = record->field_0C;
    member->scale = scale;
    member->mp = class_info->field_0D;
    member->max_mp = class_info->field_0E;
    member->weapon_element = class_info->field_0F;
    member->armor = class_info->field_12;
    member->accessory = class_info->field_14;
    member->knock_outs = class_info->field_0C;
    member->enemies_defeated = class_info->field_22;
    member->config = GUEST(base);
}

/* --- 0x80077428: battle set-up: members and formation --- */

/*
 * Departure from the decomp: the files it loads are put into host byte order right after the load
 * (battle_data.h; plan section 5.3), with their lengths from the loader record
 * (loader.h): epevent.evp's table and records, and each ecinit/ebinit config. The
 * field's .enp (encounter_data) was converted when encounter_files_load loaded it and is not
 * converted again. Two retail out-of-bounds accesses are defined: a fifth distinct
 * enemy kind among slots 4..11 reads configs[4] past the four-entry array, so its
 * config is looked up on its own, uncached (porting rules "Recovered 2026-09-27
 * (batch 11)"); and the event row's twelve 3-byte entries are copied into the
 * 0x26-byte formation buffer as 0x24 bytes, where retail copies 0x25 and writes the
 * next row's group byte one past the allocation (nothing reads it).
 * Port rule: preserve retail ABI and data assumptions;
 * Recovered 2026-09-27 (batch 11); Decision 0010 (battle data).
 *
 * Allocates the battle setup (0x178, party_spirit) from the save state and the
 * formation buffer (0x26, battle_formation, cleared to 0xFF); creates a 0x114-byte member
 * for each party slot (battle_member_init_party). For an event battle (battle_setup.event !=
 * -1, remapped for the ship stages by the fourth party member) it loads epevent.evp
 * (or, in the debug battle mode debug_battle_mode, uses encounter_data), takes the stage's
 * event row: entry 11's bytes are the formation and event values (then cleared), the
 * entries become the formation; otherwise the formation comes from the .enp
 * (battle_encounter_file = encounter_data; formation variant_02, or battle_event_formation). Then each
 * enemy slot 4..11 gets a 0x114-byte member initialised by battle_member_init_enemy from its
 * kind's config, each distinct kind's config found once (battle_enemy_kinds_loaded): loaded from
 * ecinit/ebinit when variant_02 is -1, else battle_enemy_config_lookup, falling back to the .enp's
 * entry-0 expression (retail's 0x2AC-stride index; no retail formation reaches it).
 */

/* file_load_whole (load a whole file), then `to_host` on it. The bytes the loader wrote:
 * the decompressed length of an AKLZ file, the file's length otherwise. Port addition:
 * epevent.evp gets room past its end for the enemies the mods add (patch.enemy's
 * copy_of), which are appended as it is put into host order. */
static void *battle_setup_members_and_formation_load(const char *path, int (*to_host)(void *file, unsigned int length))
{
    SkiesLoader *loader;
    void *buffer;
    u32 length;
    u32 room;

    loader = loader_open_sync(path);
    if (loader == 0) {
        return 0;
    }
    room = to_host == skies_enemy_events_to_host ? skies_enemy_events_room() : 0;
    buffer = arena_allocate_tracked(loader->aligned + room);
    if (buffer == 0) {
        loader_release(loader);
        return 0;
    }
    loader->buffer = buffer;
    loader_load_sync(loader);
    length = (u32)(loader->compressed != 0 ? loader->count : loader->total);
    if (length > loader->aligned) {
        length = loader->aligned;
    }
    room = room != 0 ? loader->aligned + room : 0; /* the buffer's size */
    loader_release(loader);
    if (room != 0) {
        skies_enemy_events_to_host_in(buffer, length, room);
    } else {
        to_host(buffer, length);
    }
    return buffer;
}

static inline s32 battle_setup_members_and_formation_leader_present(SkiesBattleMember **member)
{
    s32 i;

    for (i = 0; i <= 3; i++) {
        if (((s32 (*)(s8))battle_slot_is_able)(i) != 0 && (member[i]->status & 0x10000) != 0) {
            return 1;
        }
    }
    return 0;
}

static inline void battle_setup_members_and_formation_init_leader_values(void)
{
    if (battle_setup_members_and_formation_leader_present(battle_members) != 0) {
        party_spirit->current = 0;
        party_spirit->display = 0;
    } else {
        party_spirit->current = (*(BattleSetupMembersAndFormationConfig *)&party_derived_stats).value_2D2;
        party_spirit->display = (*(BattleSetupMembersAndFormationConfig *)&party_derived_stats).value_2D2;
    }
}

static inline BattleSetupMembersAndFormationEnemyData *battle_setup_members_and_formation_load_enemy(s32 enemy)
{
    char path[40];
    s32 file;

    if (enemy >= 0x80) {
        file = enemy - 0x80;
        fn_8025CB24(path, "../battle/ebinit%03d.dat", file);
        if (file_exists_on_disc(path) == 0) {
            fn_8025CB24(path, "../battle/ecinit000.dat", file);
        }
        skies_enemy_config_file(path); /* skies: the file, for its patches alone (enemy_hook.c) */
        return battle_setup_members_and_formation_load(path, skies_enemy_config_to_host);
    }
    fn_8025CB24(path, "../battle/ecinit%03d.dat", enemy);
    if (file_exists_on_disc(path) == 0) {
        fn_8025CB24(path, "../battle/ecinit000.dat", enemy);
    }
    skies_enemy_config_file(path); /* skies: the file, for its patches alone (enemy_hook.c) */
    return battle_setup_members_and_formation_load(path, skies_enemy_config_to_host);
}

/* The config of enemy kind `enemy`, as the slot loop finds a new kind's. */
static inline BattleSetupMembersAndFormationEnemyData *battle_setup_members_and_formation_config(s32 enemy)
{
    BattleSetupMembersAndFormationEnemyData *config;

    if (battle_setup.formation == -1) {
        return battle_setup_members_and_formation_load_enemy(enemy);
    }
    config = ((BattleSetupMembersAndFormationEnemyData * (*)(u8))battle_enemy_config_lookup)(enemy);
    if (config == 0) {
        config = &battle_encounter_file->records[battle_encounter_file->header.fallback_04];
    }
    return config;
}

/*
 * battle_setup_members_and_formation: sets up a battle: the party and enemy members and the formation.
 *
 * Game: the start of every battle, random or event: who fights and with what stats.
 * In: none; reads the save state, the event battle number (battle_setup), the field's .enp
 *   (encounter_data) and the debug battle mode (debug_battle_mode).
 * Out: nothing.
 * Side effects: allocates the battle setup (0x178, party_spirit), the formation buffer
 *   (0x26, battle_formation) and a 0x114-byte member per party slot and enemy slot 4..11; loads
 *   epevent.evp and ecinit/ebinit configs. On the host it then calls
 *   skies_easy_battles_battle_set_up, from which --easy-battles holds the members' HP.
 * Confirmed: runs in every battle of the port's routes (five random battles in the PR #78
 *   soak test); docs/cheats.md, "Easy battles".
 */
void battle_setup_members_and_formation(void)
{
    s32 i;
    s32 stage;
    s8 *source;
    s32 kind;
    BattleEventFormation *formation;
    BattleSetupMembersAndFormationEnemyData *configs[4];
    s32 enemy;
    s16 *known;
    SkiesBattleMember *object;
    s8 formation_id;
    s32 slot;
    BattleSetupMembersAndFormationEvent *event_row;

    i = 0;
    do {
        battle_slot_characters[i] = -1;
        i++;
    } while (i < 12);

    party_spirit = arena_allocate_tracked(0x178);
    party_spirit->limit = (*(BattleSetupMembersAndFormationConfig *)&party_derived_stats).value_2D0;
    i = 0;
    do {
        party_spirit->drops[i].count = -1;
        party_spirit->drops[i].id = -1;
        i++;
    } while (i < 8);
    party_spirit->experience = 0;
    party_spirit->money = 0;
    party_spirit->enemies_defeated = (*(BattleSetupMembersAndFormationParty *)&game_progress).value_350;
    words_copy_block(party_spirit->items, (*(BattleSetupMembersAndFormationParty *)&game_progress).party_714, 0x140);
    battle_formation = arena_allocate_tracked(0x26);
    block_fill_bytes(battle_formation, 0xFF, 0x26);

    source = (*(BattleSetupMembersAndFormationParty *)&game_progress).members_328;
    for (i = 0; i <= 3; i++) {
        kind = *source++;
        if (kind != -1) {
            object = arena_allocate_counted_flagged_list0(1, 0x114);
            battle_members[i] = object;
            ((void (*)(s8, SkiesBattleMember *))battle_member_init_party)(kind, object);
            battle_formation->slots[i].kind = kind;
        } else {
            battle_members[i] = 0;
        }
        battle_slot_characters[i] = kind;
    }

    battle_setup_members_and_formation_init_leader_values();
    party_spirit->event_05 = 0;
    party_spirit->event_04 = 0;

    stage = battle_setup.event;
    if (stage != -1) {
        switch (stage) {
        case 0x2D:
            switch ((*(BattleSetupMembersAndFormationParty *)&game_progress).members_328[3]) {
            case 3:
                break;
            case 4:
                stage = 0x2E;
                break;
            case 5:
                stage = 0x2F;
                break;
            }
            break;
        case 0x1D:
            switch ((*(BattleSetupMembersAndFormationParty *)&game_progress).members_328[3]) {
            case 3:
                break;
            case 4:
                stage = 0x30;
                break;
            case 5:
                stage = 0x33;
                break;
            }
            break;
        case 0x1E:
            switch ((*(BattleSetupMembersAndFormationParty *)&game_progress).members_328[3]) {
            case 3:
                break;
            case 4:
                stage = 0x31;
                break;
            case 5:
                battle_setup.event = 0x33;
                stage = 0x34;
                break;
            }
            break;
        case 0x1F:
            switch ((*(BattleSetupMembersAndFormationParty *)&game_progress).members_328[3]) {
            case 3:
                break;
            case 4:
                stage = 0x32;
                break;
            case 5:
                stage = 0x35;
                break;
            }
            break;
        case 0x45:
            switch ((*(BattleSetupMembersAndFormationParty *)&game_progress).members_328[3]) {
            case 3:
                break;
            case 4:
                stage = 0x46;
                break;
            case 5:
                stage = 0x47;
                break;
            }
            break;
        }
        battle_setup.event = stage;
        if (debug_battle_mode == 0) {
            if (battle_bank_is_boss == 1) {
                battle_helper_task_spawn(1);
            } else {
                battle_helper_task_spawn(0);
            }
        }
        if (debug_battle_mode != 0) {
            battle_event_file = encounter_data;
        } else {
            battle_event_file = battle_setup_members_and_formation_load("/battle/epevent.evp", skies_enemy_events_to_host);
        }
        /* Port addition: the row may be one a mod added past the file's (battle_data.h). */
        event_row = skies_enemy_event_row(battle_event_file->events_640, stage);
        party_spirit->event_05 = event_row->entries_01[11].y;
        party_spirit->event_04 = event_row->entries_01[11].x;
        party_spirit->formation = event_row->entries_01[11].kind;
        event_row->entries_01[11].y = -1;
        event_row->entries_01[11].x = -1;
        event_row->entries_01[11].kind = 0xFF;
        /* Retail copies 0x25 bytes, the last one past the 0x26-byte buffer. */
        block_copy_bytes(battle_formation->slots, event_row->entries_01,
                    sizeof(battle_formation->slots));
        battle_formation->formation = -1;
        battle_formation->group = event_row->group_00;
        party_spirit->group_01 = battle_formation->group;
        party_spirit->value_02 = (*(BattleSetupMembersAndFormationConfig *)&party_derived_stats).value_2D7;
        party_spirit->value_03 = (*(BattleSetupMembersAndFormationConfig *)&party_derived_stats).value_2D8;
    } else {
        battle_encounter_file = encounter_data;
        battle_helper_task_spawn(0);
        if (battle_setup.formation == -1) {
            formation = battle_event_formation;
        } else {
            formation = &battle_encounter_file->header.formations_2A0[battle_setup.formation];
        }
        formation_id = (*(BattleSetupMembersAndFormationConfig *)&party_derived_stats).formation_2D6;
        battle_formation->formation = formation_id;
        if (formation_id == -1) {
            battle_formation->formation = formation->id_00;
        }
        party_spirit->formation = battle_formation->formation;
        party_spirit->value_02 = (*(BattleSetupMembersAndFormationConfig *)&party_derived_stats).value_2D7;
        party_spirit->value_03 = (*(BattleSetupMembersAndFormationConfig *)&party_derived_stats).value_2D8;
        battle_formation->group = formation->group;
        party_spirit->group_01 = formation->group;
        i = 0;
        do {
            battle_formation->slots[i + 4].kind = formation->enemies[i];
            i++;
        } while (i < 8);
    }

    battle_enemy_kinds_loaded[0] = -1;
    battle_enemy_kinds_loaded[1] = -1;
    battle_enemy_kinds_loaded[2] = -1;
    battle_enemy_kinds_loaded[3] = -1;
    for (i = 4; i <= 11; i++) {
        kind = (s8)battle_formation->slots[i].kind;
        if (kind == -1) {
            battle_slot_characters[i] = kind;
            battle_members[i] = 0;
            continue;
        }
        enemy = kind & 0xFF;
        battle_slot_characters[i] = enemy;
        slot = 0;
        known = battle_enemy_kinds_loaded;
        do {
            if (enemy == *known) {
                break;
            }
            if (*known == -1) {
                battle_enemy_kinds_loaded[slot] = enemy;
                configs[slot] = battle_setup_members_and_formation_config(enemy);
                break;
            }
            slot++;
            known++;
        } while (slot < 4);
        object = arena_allocate_counted_flagged_list0(1, 0x114);
        battle_members[i] = object;
        /* A fifth distinct kind: retail reads configs[4], past the array. */
        battle_member_init_enemy(object, slot < 4 ? configs[slot] : battle_setup_members_and_formation_config(enemy));
    }
    skies_easy_battles_battle_set_up(); /* skies: --easy-battles (src/features/cheats/easy_battles.c) */
}

/* --- 0x80077B88: enemy config record lookup --- */

/*
 * Departure from the decomp: returns a pointer instead of a u32 (retail adds the table's address to a u32, which
 * cuts a host pointer to 32 bits), and a config file it loads itself is put into host
 * byte order right after the load (battle_data.h; plan section 5.3), with its length
 * from the loader record (loader.h). The matching-only battle_enemy_config_lookup_names is dropped.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0010 (battle data).
 *
 * With an event battle (battle_setup.event != -1) the 0xC8-entry table of
 * epevent.evp (battle_event_file) is searched, with a field encounter
 * (variant_02 != -1) the 0x54-entry table of the map's .enp (battle_encounter_file); the
 * record is the table's address plus the matching entry's offset, or null when no
 * entry matches. Without either, battle/ebinit%03d.dat (kind >= 0x80, numbered from
 * 0x80) or ecinit%03d.dat is loaded, falling back to ecinit000.dat when the file is
 * missing. Both tables are already in host order (battle_setup_members_and_formation, encounter_files_load).
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

/* file_load_whole (load a whole file), then the config into host order. The bytes the
 * loader wrote: the decompressed length of an AKLZ file, the file's length otherwise. */
static void *load_config(char *path)
{
    SkiesLoader *loader;
    void *buffer;
    u32 length;

    loader = loader_open_sync(path);
    if (loader == 0) {
        return 0;
    }
    buffer = arena_allocate_tracked(loader->aligned);
    if (buffer == 0) {
        loader_release(loader);
        return 0;
    }
    loader->buffer = buffer;
    loader_load_sync(loader);
    length = (u32)(loader->compressed != 0 ? loader->count : loader->total);
    if (length > loader->aligned) {
        length = loader->aligned;
    }
    loader_release(loader);
    skies_enemy_config_file(path); /* skies: the file, for its patches alone (enemy_hook.c) */
    skies_enemy_config_to_host(buffer, length);
    return buffer;
}

/*
 * battle_enemy_config_lookup: finds the config record of an enemy kind as a battle is set up.
 *
 * Game: gives the battle each enemy's stats record: from the event-battle table
 *   (epevent.evp), from the map's encounter table (.enp) for a field encounter, or else
 *   from battle/ebinit%03d.dat or ecinit%03d.dat (ecinit000.dat when missing).
 * In: index_wide, the enemy kind (narrowed to 8 bits). Reads battle_setup (event number,
 *   field variant) and the tables battle_event_file, battle_encounter_file.
 * Out: a pointer to the record, or null when no table entry matches.
 * Side effects: may load a config file and convert it to host byte order.
 * Confirmed: entering the first battle faulted at 0x85859704 when it returned the
 *   address as an int; returning a pointer fixed it (decision 0010; the development notes
 *   "Integer types truncate host addresses").
 */
void *battle_enemy_config_lookup(int index_wide)
{
    u8 index = (u8)index_wide; /* skies: narrowed on entry, as on PowerPC */
    char path[0x20];
    BattleEnemyConfigLookupEntry *entry;
    BattleEnemyConfigLookupEntry *table;
    s32 count;
    s32 i;
    s32 number;
    s32 file;

    number = index;
    if (battle_setup.event != -1) {
        entry = (*(BattleEnemyConfigLookupEntry * *)&battle_event_file);
        table = (*(BattleEnemyConfigLookupEntry * *)&battle_event_file);
    } else if (battle_setup.formation == -1) {
        if (number >= 0x80) {
            file = number - 0x80;
            fn_8025CB24(path, "../battle/ebinit%03d.dat", file);
            if (file_exists_on_disc(path) == 0) {
                fn_8025CB24(path, "../battle/ecinit000.dat", file);
            }
            return load_config(path);
        }
        fn_8025CB24(path, "../battle/ecinit%03d.dat", number);
        if (file_exists_on_disc(path) == 0) {
            fn_8025CB24(path, "../battle/ecinit000.dat", number);
        }
        return load_config(path);
    } else {
        entry = (*(BattleEnemyConfigLookupEntry * *)&battle_encounter_file);
        table = (*(BattleEnemyConfigLookupEntry * *)&battle_encounter_file);
    }
    count = 0x54;
    if (battle_setup.event != -1) {
        count = 0xC8;
    }
    for (i = 0; i < count; i++, entry++) {
        if (entry->identifier_00 == number) {
            return (u8 *)table + entry->offset_04;
        }
    }
    return 0;
}

/* --- 0x80077CCC: test whether a present party member carries a target's flag --- */

/*
 * battle_party_any_flagged_for_target: test whether a present party member carries a target's flag.
 *
 * Game: scans slots 0 to 3 that are present and able.
 * In: as the decompiled source.
 * Out: 1 or 0.
 * Side effects: none.
 * Confirmed: read from the decompiled source; not traced in a run
 */
int battle_party_any_flagged_for_target(void) {
    int index;

    for (index = 0; index <= 3; index++) {
        if (battle_slot_is_able((signed char)index) != 0 &&
            (battle_members[index]->status & 0x10000)) {
            return 1;
        }
    }
    return 0;
}

/* --- 0x80077D40: drop one reference to an id in the 80-entry table --- */

/*
 * battle_id_table_release: drop one reference to an id in the 80-entry table.
 *
 * Game: decrements the id's count and frees the entry at zero.
 * In: the id.
 * Out: none.
 * Side effects: writes the table.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void battle_id_table_release(int id_wide)
{ s16 id = (s16)id_wide; /* skies: narrowed on entry, as on PowerPC */
    BattleItem *cursor;
    BattleItem *base;
    int i;

    base = party_spirit->items;
    i = 0;
    cursor = base;
    for (;;) {
        if (id == cursor->id) {
            base[i].count--;
            if (base[i].count > 0) {
                return;
            }
            base[i].id = -1;
            return;
        }
        i++;
        cursor++;
        if (i >= 0x50) {
            return;
        }
    }
}

/* --- 0x80077DA0: add a reference to an id in the 80-entry table --- */

/*
 * battle_id_table_add: add a reference to an id in the 80-entry table.
 *
 * Game: finds or creates the id's entry (state +0x38, four bytes each) and raises its saturating
 *   count.
 * In: the id (16-bit).
 * Out: none.
 * Side effects: writes the table.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void battle_id_table_add(int id_wide)
{ s16 id = (s16)id_wide; /* skies: narrowed on entry, as on PowerPC */
    BattleItem *cursor;
    BattleItem *base;
    int i;
    BattleItem *free_cursor;
    int free_index;

    base = party_spirit->items;
    i = 0;
    cursor = base;
    for (;;) {
        if (id == cursor->id) {
            if (base[i].count >= 99) {
                return;
            }
            base[i].count++;
            return;
        }
        i++;
        cursor++;
        if (i >= 0x50) {
            break;
        }
    }

    free_index = 0;
    free_cursor = base;
    for (;;) {
        if (free_cursor->id == -1) {
            base[free_index].id = id;
            base[free_index].count = 1;
            return;
        }
        free_index++;
        free_cursor++;
        if (free_index >= 0x50) {
            return;
        }
    }
}

/* --- 0x80077E34: map the previous route through a lookup table --- */

/* Maps the s16 at battle_setup[0] (the published previous route, -1 when
   none) through the int table battle_event_ids. Returns -1 for -1.
   Caller: battle_stv_family_base. */
/*
 * battle_previous_route_mapped: map the previous route through a lookup table.
 *
 * Game: returns battle_event_ids[battle_setup[0]], or -1 when that is -1.
 * In: none.
 * Out: the mapped value.
 * Side effects: none.
 * Confirmed: read from the decompiled source; not traced in a run
 */
int battle_previous_route_mapped(void) {
    short index = battle_setup.event;
    /* Port addition: the table has 248 entries; a mod's battle past them has none (-1). */
    if (index < 0 || index >= 248) {
        return -1;
    }
    return battle_event_ids[index];
}

/* --- 0x80077E60: test whether a party member may equip an item --- */

/*
 * battle_member_can_equip: test whether a party member may equip an item.
 *
 * Game: compares the member's class byte (game_progress +0x328) with the item's table entry by
 *   category: items, weapons and the others as the decompiled source.
 * In: member, item.
 * Out: 1 or 0.
 * Side effects: none.
 * Confirmed: the decompiled source, which titles it so; not traced in a run
 */
s32 battle_member_can_equip(s32 member, int item_wide) { s16 item = (s16)item_wide; /* skies: narrowed on entry, as on PowerPC */
    s32 shift;
    s32 class;
    s32 category;
    s8 count;
    s32 i;

    class = game_progress.party[member];
    shift = 5 - class;
    category = item_category(item);
    count = inventory_owned_count(item);

    switch (category) {
    case 0:
        if (class == ((BattleMemberCanEquipItem *)&weapon_records)[item].level_11) {
            return 1;
        }
        break;
    case 1:
        if (((1 << shift) & armor_records[(s16)(item - 0x50)].mask_11) != 0) {
            for (i = 0; i < 4; i++) {
                if (battle_members[i] != 0 && item == battle_members[i]->armor && member != i) {
                    count--;
                    if (count <= 0) {
                        return 0;
                    }
                }
            }
            return 1;
        }
        break;
    case 2:
        if (((1 << shift) & accessory_records[(s16)(item - 0xA0)].mask_11) != 0) {
            for (i = 0; i < 4; i++) {
                if (battle_members[i] != 0 && item == battle_members[i]->accessory && member != i) {
                    count--;
                    if (count <= 0) {
                        return 0;
                    }
                }
            }
            return 1;
        }
        break;
    }
    return 0;
}

/* --- 0x8007814C: load a party slot's record into its battle state --- */

/*
 * battle_party_slot_load_record: load a party slot's record into its battle state.
 *
 * Game: reads the active-slot byte at game_progress +0x328 + index and, unless negative, copies the
 *   member record into the battle tables.
 * In: the index.
 * Out: none.
 * Side effects: writes the battle tables.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void battle_party_slot_load_record(s32 index)
{
    s32 active;
    u8 *source;
    u8 *state;
    u8 *output;
    s16 value;

    active = *(s8 *)(((u8 *)&game_progress) + 0x328 + index);
    if (active < 0) {
        return;
    }

    source = ((u8 * *)&battle_members)[index];
    state = ((u8 *)&game_progress) + active * 0x5C;
    output = ((u8 *)&party_derived_stats) + active * 0x78;

    *(s16 *)(state + 0x10) = *(s16 *)(source + 0xB6);
    *(s16 *)(state + 0x12) = *(s16 *)(source + 0x102);
    *(s16 *)(state + 0x14) = *(s16 *)(source + 0x104);
    *(u8 *)(state + 0x0D) = *(u8 *)(source + 0xFE);

    if (*(s32 *)(source + 0x14) == 0) {
        *(s32 *)(source + 0x14) = 1;
    }

    *(s16 *)(state + 0x18) = *(s32 *)(source + 0x14);
    *(s16 *)(state + 0x20) = *(s16 *)(source + 0xB4);
    *(u8 *)(state + 0x0C) = *(u8 *)(source + 0x106);
    *(s16 *)(state + 0x22) = *(s16 *)(source + 0x108);
    *(u8 *)(state + 0x0F) = *(u8 *)(source + 0x100);
    *(u8 *)(state + 0x0D) = *(u8 *)(source + 0xFE);
    *(u8 *)(state + 0x0E) = *(u8 *)(source + 0xFF);

    if ((s8)state[0x0D] > (s8)state[0x0E]) {
        state[0x0D] = state[0x0E];
    }

    value = (s8)source[0xB8];
    *(s16 *)(output + 0x00) = value;
    output[0x02] = source[0xB9];
    *(s16 *)(output + 0x0E) = *(s16 *)(source + 0xBA);
    *(s16 *)(output + 0x1C) = *(s16 *)(source + 0xBC);
    *(s16 *)(output + 0x1E) = *(s16 *)(source + 0xBE);
    *(s16 *)(output + 0x20) = *(s16 *)(source + 0xC0);
    *(s16 *)(output + 0x22) = *(s16 *)(source + 0xC2);
    *(s16 *)(output + 0x24) = *(s16 *)(source + 0xC4);
    *(s16 *)(output + 0x26) = *(s16 *)(source + 0xC6);
    *(s16 *)(output + 0x28) = *(s16 *)(source + 0xC8);
    *(s16 *)(output + 0x2A) = *(s16 *)(source + 0xCA);
    *(s16 *)(output + 0x2C) = *(s16 *)(source + 0xCC);
    *(s16 *)(output + 0x2E) = *(s16 *)(source + 0xCE);
    *(s16 *)(output + 0x30) = *(s16 *)(source + 0xD0);
    *(s16 *)(output + 0x32) = *(s16 *)(source + 0xD2);
    *(s16 *)(output + 0x34) = *(s16 *)(source + 0xD4);
    *(s16 *)(output + 0x36) = *(s16 *)(source + 0xD6);
    *(s16 *)(output + 0x38) = *(s16 *)(source + 0xD8);
    *(s16 *)(output + 0x3A) = *(s16 *)(source + 0xDA);
    *(s16 *)(output + 0x3C) = *(s16 *)(source + 0xDC);
    *(s16 *)(output + 0x3E) = *(s16 *)(source + 0xDE);
    *(s16 *)(output + 0x40) = *(s16 *)(source + 0xE0);
    *(s16 *)(output + 0x42) = *(s16 *)(source + 0xE2);
    *(s16 *)(output + 0x44) = *(s16 *)(source + 0xE4);
    *(s16 *)(output + 0x46) = *(s16 *)(source + 0xE6);
    *(s16 *)(output + 0x48) = *(s16 *)(source + 0xE8);
    *(s16 *)(output + 0x4A) = *(s16 *)(source + 0xEA);
    *(s16 *)(output + 0x4C) = *(s16 *)(source + 0xEC);
    *(s16 *)(output + 0x4E) = *(s16 *)(source + 0xEE);
    *(s16 *)(output + 0x50) = *(s16 *)(source + 0xF0);
    *(s16 *)(output + 0x52) = *(s16 *)(source + 0xF2);
    *(s16 *)(output + 0x54) = *(s16 *)(source + 0xF4);
    *(s16 *)(output + 0x56) = *(s16 *)(source + 0xF6);
    *(s16 *)(output + 0x58) = *(s16 *)(source + 0xF8);
    *(s16 *)(output + 0x5A) = *(s16 *)(source + 0xFA);
    *(s16 *)(output + 0x5C) = *(s16 *)(source + 0xFC);
}

/* --- 0x8007833C: read the selected slot's command state --- */

/*
 * battle_selected_command_state: read the selected slot's command state.
 *
 * Game: returns battle_command_records[battle_turn_slot].state.
 * In: none.
 * Out: the state.
 * Side effects: none.
 * Confirmed: read from the decompiled source; not traced in a run
 */
s32 battle_selected_command_state(void) {
    return battle_command_records[battle_turn_slot].kind;
}

/* --- 0x80078354: look up an enemy resource's class byte --- */

/* Reads the signed byte at +0x526 of 0x24-byte record `index` of
   enemy_moves: the command-kind-12 class lookup (as in battle_slot_command_resource_byte). */
/*
 * battle_resource_class_byte: look up an enemy resource's class byte.
 *
 * Game: returns the signed byte enemy_moves[index * 0x24 + 0x526] (command kind 12).
 * In: index.
 * Out: the byte.
 * Side effects: none.
 * Confirmed: read from the decompiled source; not traced in a run
 */
int battle_resource_class_byte(int index) {
    return ((signed char *)&enemy_moves)[index * 0x24 + 0x526];
}

/* --- 0x80078370: look up an item's class byte --- */

/* Reads the signed byte of 0x24-byte record `index` at
   item_records - 0x21AE: the command-kind-5 (item) class lookup
   (as in battle_slot_command_resource_byte). */
/*
 * battle_item_class_byte: look up an item's class byte.
 *
 * Game: returns the signed byte of the item row in item_records (command kind 5).
 * In: item id.
 * Out: the byte.
 * Side effects: none.
 * Confirmed: read from the decompiled source; not traced in a run
 */
int battle_item_class_byte(int index) {
    return item_records[index - 0xF0].effect;
}

/* --- 0x8007838C: look up a weapon's class byte --- */

/* Reads the signed byte at +0x15 of 0x30-byte record `index` of
   magic_records: the party kind 1/2/8 class lookup (as in battle_slot_command_resource_byte). */
/*
 * battle_weapon_class_byte: look up a weapon's class byte.
 *
 * Game: returns the signed byte magic_records[index * 0x30 + 0x15] (party command kinds 1, 2, 8).
 * In: index.
 * Out: the byte.
 * Side effects: none.
 * Confirmed: read from the decompiled source; not traced in a run
 */
int battle_weapon_class_byte(int index) {
    return magic_records[index].effect;
}

/* --- 0x800783A8: class byte of a battle slot's current command --- */

/*
 * Departure from the decomp: the battle member keeps its retail 0x114-byte layout, so its config
 * slot at +0x110 holds a guest address (guest.h) instead of a pointer, which on the
 * host would grow the member past its allocation (decision 0010); the config is
 * read through HOST(), in host byte order (battle_data.h).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008; Decision 0010.
 *
 * For command kind 3, party slots map their item through weapon_records and
 * battle_status_effects and enemy slots read their config's +0x58 byte (-1 becomes 0); other
 * kinds use battle_slot_command_resource_byte.
 */

/* Returns a signed class byte for battle slot `index`. For command kind 3,
   party slots (0..3) go through weapon_records and battle_status_effects, and enemy
   slots read child_110->field_58, with -1 mapped to 0. Other kinds use
   battle_slot_command_resource_byte. Caller: battle_command_source_classify. */
s32 battle_slot_command_class(s32 index) {
    s32 value;

    switch (battle_command_records[index].kind) {
    case 3:
        if (index <= 3) {
            value = ((s8 *)&weapon_records)[battle_members[index]->weapon * 0x20 + 0x15];
            if (value == -1) {
                return 0;
            }
            return battle_status_effects[value * 0x14 + 0x11];
        }

        value = ((BattleSlotCommandClassChild *)HOST(battle_members[index]->config))->field_58;
        if (value != -1) {
            goto done;
        }
        value = 0;
    done:
        return value;

    default:
        return (s8)battle_slot_command_resource_byte((s16)index);
    }
}

/* --- 0x80078478: battle slot presentation-code lookup --- */

u8 battle_move_targeting_code(s32 index) {
    switch (battle_command_records[index].kind) {
    case 3:
        if (battle_command_records[index].target < 4) {
            return 1;
        }
        return 3;
    case 12:
        return enemy_moves[(s16)(battle_command_records[index].value + 0x24)].targeting;
    case 8: {
        s16 slot = battle_command_records[index].value - 0x3c;

        return magic_records[(s16)(slot + 0x3c)].target;
    }
    case 1:
    case 2: {
        s16 resource = battle_command_records[index].value;
        s32 value;

        if (index >= 4) {
            return enemy_moves[resource].targeting;
        }
        value = magic_records[resource].target;
        if (battle_members[index]->status & 0x400000) {
            switch (value) {
            case 3:
                value = 1;
                break;
            case 4:
                value = 2;
                break;
            default:
                if (value >= 0x20 && value < 0x60) {
                    value = 0x60;
                }
                break;
            }
        }
        return value;
    }
    case 5:
        return item_records[battle_command_records[index].value - 0xF0].target;
    }
    return 0;
}

/* --- 0x800785EC: test that a member record is present and able --- */

/* Returns 1 when the combatant record is non-null and has neither flag
   0x2000 nor 0x100 set in flags_1C (the battle_slot_is_able test on a record). */
/*
 * battle_record_is_able: test that a member record is present and able.
 *
 * Game: true when the record is non-null and lacks status 0x2100.
 * In: the record.
 * Out: 1 or 0.
 * Side effects: none.
 * Confirmed: the decompiled source, which titles it so; not traced in a run
 */
u32 battle_record_is_able(SkiesBattleMember* record) {
    if (record != 0 && (record->status & 0x2100) == 0) {
        return 1;
    }

    return 0;
}

/* --- 0x80078610: test that a battle slot is present and able --- */

/* Returns 1 when battle slot `index` is in 0..11, has a record in
   battle_members and has neither flag 0x2000 nor 0x100 set in flags_1C. */
/*
 * battle_slot_is_able: test that a battle slot is present and able.
 *
 * Game: true when the index is 0 to 11, battle_members[index] is non-null and lacks status 0x2100;
 *   used throughout the battle code to decide whether a slot can act or be targeted.
 * In: the slot (8-bit).
 * Out: 1 or 0.
 * Side effects: none.
 * Confirmed: the decompiled source, which titles it so; not traced in a run
 */
int battle_slot_is_able(int index_wide) { signed char index = (signed char)index_wide; /* skies: narrowed on entry, as on PowerPC */
    SkiesBattleMember* record;

    if (index >= 0 && index <= 0xB) {
        record = battle_members[index];
        if (record != 0 && (record->status & 0x2100) == 0) {
            return 1;
        }
    }

    return 0;
}

/* --- 0x80078658: spawn one of two battle helper tasks --- */

/* Spawns a child task of pool task_layer4 into battle_helper_task:
   battle_music_mood_task for which == 1, battle_helper_task_small for which == 0, nothing
   otherwise. Caller: battle_setup_members_and_formation. */
/*
 * battle_helper_task_spawn: spawn one of two battle helper tasks.
 *
 * Game: 1 spawns the party recovery advisor task battle_music_mood_task, 0 spawns battle_helper_task_small, into
 *   battle_helper_task.
 * In: which.
 * Out: none.
 * Side effects: creates a task.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void battle_helper_task_spawn(int which) {
    if (which == 1) {
        battle_helper_task = task_set_task(task_layer4, battle_music_mood_task);
    } else if (which == 0) {
        battle_helper_task = task_set_task(task_layer4, battle_helper_task_small);
    }
}

/* --- 0x800786B0: qsort comparator (game_qsort) for skill menu entries --- */

/* qsort comparator (game_qsort) for skill menu entries: ascending by the
   s16 at +2 (SkillEntry.cost in the callers battle_skill_menu_fill/battle_smove_list). */
int battle_skill_menu_compare(short *left, short *right) {
    return left[1] - right[1];
}

/* --- 0x800786C0: step the battle log message --- */

/*
 * battle_log_message_step: step the battle log message.
 *
 * Game: a per-frame state machine that picks the caption for the acting party slot and returns the
 *   shared message record battle_log_message, or null while nothing shows.
 * In: none.
 * Out: the message record or null.
 * Side effects: writes battle_log_message.
 * Confirmed: the decompiled source, which titles it so; not traced in a run
 */
BattleLogMessage *battle_log_message_step(void)
{
    s32 index;
    s32 action;

    if (current_battle_phase != 4) {
        return 0;
    }
    index = acting_battle_slot;
    if (battle_step_wait_bits & 0x2000) {
        battle_log_message->action = battle_slots[index].state;
        battle_log_message->target = battle_slots[index].value_06;
        battle_log_message->flag_0A = 0;
        battle_message_banner_text((char *)skies_language_text_at(0x802B0C10, "Do nothing")); /* skies: language */
        return battle_log_message;
    }
    switch (battle_log_message->state_00) {
    case 0:
        battle_log_message->state_00 = 10;
        return 0;
    case 10:
        if (battle_registry_resources_loaded() == 0) {
            return 0;
        }
        action = battle_slots[index].state;
        battle_log_message->action = action;
        battle_log_message->target = battle_slots[index].value_06;
        battle_log_message->flag_0A = 0;
        switch (action) {
        case 5:
            battle_log_message->state_00 = 1;
            battle_message_banner_text((char *)skies_language_text_at(0x802B0C1C, "    Attack    ")); /* skies: language */
            break;
        case 6:
            battle_log_message->state_00 = 1;
            battle_message_banner_text((char *)skies_language_text_at(0x802B0C2C, "Critical Hit")); /* skies: language */
            break;
        case 7:
            battle_log_message->state_00 = 1;
            battle_message_banner_text((char *)skies_language_text_at(0x802B0C1C, "    Attack    ")); /* skies: language */
            break;
        case 9:
            battle_log_message->state_00 = 2;
            battle_log_message->flag_0A = 1;
            battle_message_banner_text((char *)skies_language_text_at(0x80348A78, "Focus")); /* skies: language */
            break;
        case 10:
            battle_log_message->state_00 = 2;
            battle_message_banner_text((char *)skies_language_text_at(0x802B0C3C, "      Run      ")); /* skies: language */
            break;
        case 12:
            battle_log_message->state_00 = 2;
            battle_log_message->flag_0A = 0;
            switch (battle_slots[index].kind_08) {
            case 0:
            case 6:
                battle_log_message->state_00 = 3;
                battle_log_message->timer = 60;
                break;
            }
            battle_log_message_submit_for_category(index, battle_log_message->target, action);
            break;
        case 11:
        case 13:
            battle_log_message->state_00 = 2;
            battle_log_message->flag_0A = 0;
            battle_log_message_submit_for_category(index, battle_log_message->target, action);
            break;
        default:
            return 0;
        }
        break;
    case 1:
        switch (battle_slot_payload_value_06(battle_slots[index].target)) {
        case 4:
            battle_message_banner_text((char *)skies_language_text_at(0x802B0C4C, "Counter Attack")); /* skies: language */
            break;
        case 5:
            battle_message_banner_text((char *)skies_language_text_at(0x802B0C4C, "Counter Attack")); /* skies: language */
            break;
        default:
            if (battle_log_message->action != battle_slots[index].state) {
                return 0;
            }
            break;
        }
        break;
    case 2:
        if (battle_log_message->action != battle_slots[index].state) {
            if (battle_resources_ready() != 0) {
                return 0;
            }
        }
        break;
    case 3:
        if (battle_log_message->timer-- <= 0) {
            if (battle_log_message->target < 36) {
                battle_message_banner_text((char *)skies_language_text_at(0x802B0C5C, "Magic failure")); /* skies: language */
            } else {
                battle_message_banner_text((char *)skies_language_text_at(0x802B0C6C, "S.Move failure")); /* skies: language */
            }
            battle_log_message->state_00 = 2;
        }
        break;
    default:
        return 0;
    }
    return battle_log_message;
}

/* --- 0x80078A20: pick and submit a table message for the current category --- */

/*
 * battle_log_message_submit_for_category: pick and submit a table message for the current category.
 *
 * Game: chooses among the category 11, 12 and 13 layouts and forwards the message.
 * In: as the decompiled source.
 * Out: none.
 * Side effects: writes the shared message state.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void battle_log_message_submit_for_category(s32 category, s32 target, s32 action) {
    char *message;

    switch (action) {
    case 11:
        message = (char *)(((u8 *)&enemy_moves) + (target + 0x24) * 0x24);
        break;
    case 12:
        if (category <= 3) {
            message = magic_records[target].name;
            (*(BattleLogMessage * *)&battle_log_message)->flag_0A = 1;
        } else {
            message = (char *)(((u8 *)&enemy_moves) + target * 0x24);
        }
        break;
    case 13:
    default:
        if (category <= 3) {
            (*(BattleLogMessage * *)&battle_log_message)->flag_0A = 1;
        }
        message = item_records[target].name;
        break;
    }

    battle_message_banner_text(message);
}

/* --- 0x80078AD4: battle message banner text --- */

/*
 * Departure from the decomp: the length
 * scan, which tests only the even offsets, stops at a terminator at an odd offset
 * too. Retail reads on past the end of the message: "      Run      " (battle_log_message_step)
 * fills its 16 bytes, and retail read the next literal's "Co" and copied 19 bytes
 * into the 0x11-byte field at the end of the 0x1C-byte block (battle_phase_init), 2 bytes
 * past it; "Focus" and "Magic failure" read the alignment padding after them. The text
 * shown is the same: retail's copy stops showing at the terminator, and its padding is
 * then none, as it is here. For the item, magic and skill names (battle_log_message_submit_for_category) the scan
 * stops where retail's does: the byte after an odd-length name is 0 in every record
 * of enemy_moves, magic_records and item_records.
 * porting rules: "Retail bugs the port must handle".
 *
 * Centres the message in the 16-character field at battle_log_message + 0x0B: the length
 * is counted in steps of two (at most 0x12), and spaces pad both sides.
 */

void battle_message_banner_text(char *text) {
    int length;
    int first_padding;
    int second_padding;
    int index;
    char *destination;

    length = 0;
    while (length < 0x12) {
        /* A terminator at the odd offset just passed ends the message: retail reads
         * on past it (see the header comment). */
        if (length > 0 && ((signed char *)text)[length - 1] == 0) {
            break;
        }
        if (((signed char *)text)[length] == 0) {
            break;
        }
        length += 2;
    }

    first_padding = (0x10 - length) / 2;
    second_padding = 0x10 - length - first_padding;
    destination = (*(BattleLogMessage * *)&battle_log_message)->message;

    index = 0;
    while (index < first_padding) {
        *destination++ = 0x20;
        index++;
    }

    index = 0;
    while (index < length) {
        *destination++ = *text++;
        index++;
    }

    index = 0;
    while (index < second_padding) {
        *destination++ = 0x20;
        index++;
    }
    *destination = 0;
}

/* --- 0x80078D24: resolve the party position a slot's command points at --- */

/*
 * battle_slot_party_screen_index: resolve the party position a slot's command points at.
 *
 * Game: for command classes 0x1D and 0x1E takes the first party member with a status in 0x85E80,
 *   for 0x1B, 0x1C and 0x2F the first out of the battle, else the slot; returns that member's
 *   screen index 0 to 3.
 * In: the slot.
 * Out: the index.
 * Side effects: none.
 * Confirmed: read from the decompiled source; not traced in a run
 */
s32 battle_slot_party_screen_index(s32 slot)
{
    s32 target;
    s32 i;
    s8 kind;

    kind = ((s8 (*)(int))battle_slot_command_resource_byte)(slot);
    target = slot;
    switch (kind) {
    case 0x1D:
    case 0x1E:
        for (i = 0; i < 4; i++) {
            if (battle_members[i] != 0 && (battle_members[i]->status & 0x85E80)) {
                target = i;
                break;
            }
        }
        break;
    case 0x1B:
    case 0x1C:
    case 0x2F:
        for (i = 0; i < 4; i++) {
            if (battle_members[i] != 0 && (battle_members[i]->status & 0x2100)) {
                target = i;
                break;
            }
        }
        break;
    }
    for (i = 0; i < 4; i++) {
        if (battle_item_targets[i] == target) {
            return i;
        }
    }
    return 0;
}

/* --- 0x80078EFC: battle item menu task --- */

/*
 * Departure from the decomp: the menu task
 * global battle_item_menu is a task pointer (battle_menu_dispatch_mode stores task_set_task's result;
 * config/retail_data.json lays it out as a host pointer), so it is declared as one
 * and cleared whole; as an s32 the clear left the pointer's high half behind.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0009 (task header).
 *
 * Builds the item menu (0x88-byte menu data, arena_allocate_tracked), moves the cursor on input
 * and applies or cancels the choice; on exit it records whether any later party slot
 * can still act (battle_party_left_to_act), finishes the task and clears battle_item_menu.
 */

static inline s32 collect_members(void)
{
    s32 i;
    s32 count;

    battle_item_target_flags[0] = -1;
    battle_item_target_flags[1] = -1;
    battle_item_target_flags[2] = -1;
    battle_item_target_flags[3] = -1;
    i = 0;
    count = 0;
    do {
        if ((s8)((u8 *)&game_progress)[i + 0x328] != -1) {
            battle_item_targets[count++] = i;
        }
        i++;
    } while (i <= 3);
    return count;
}

static inline void refund(s32 index)
{
    s8 pending;
    s16 item;
    ItemRecord *entry;

    pending = battle_command_records[index].field_0D;
    if (pending <= 0) {
        return;
    }
    switch (battle_command_records[battle_turn_slot].kind) {
    case 5:
        item = battle_command_records[battle_turn_slot].value;
        if (item != -1) {
            entry = &item_records[item - 0xF0];
            if (entry->value_14 != 0) {
                ((void (*)(s16))battle_id_table_add)(item);
            }
        }
        break;
    case 1:
        battle_members[index]->mp++;
        /* fall through */
    case 2:
    case 8:
        party_spirit->display += pending;
        break;
    }
    battle_command_records[index].field_0D = 0;
}

static inline void finish(BattleItemMenuTaskTask *task)
{
    s32 i;
    s32 ok;

    ok = 1;
    for (i = battle_turn_slot; i <= 3; i++) {
        /* Retail re-arms the flag on the last slot (cmpwi/bne/li before the call). */
        if (i == 3) {
            ok = 1;
        }
        if (((s32 (*)(s8))battle_slot_is_able)((s8)i) != 0) {
            ok = 0;
            break;
        }
    }
    battle_party_left_to_act = ok;
    task->flags_18 |= 0x40;
    (*(void * *)&battle_item_menu) = 0;
}

void battle_item_menu_task(BattleItemMenuTaskTask *task)
{
    BattleItemMenuTaskMenu *menu;
    s32 index;
    s32 kind;
    u32 flags;

    index = battle_turn_slot;
    kind = battle_command_records[index].kind;
    switch (task->state_19) {
    case 0:
        battle_party_left_to_act = 1;
        task->state_19 = 2;
        menu = arena_allocate_tracked(0x88);
        task->menu_24 = menu;
        menu->count_00 = collect_members();
        menu->cursor_03 = battle_slot_party_screen_index(index);
        break;
    case 2:
        menu = task->menu_24;
        if (menu->count_00 > 1) {
            if (((BattleItemMenuTaskInput *)&pad_inputs)[active_pad_index].buttons_0C & 8) {
                menu->cursor_03--;
                ((u8 * (*)(s32, s8, s8))sound_effect_play)(0, 1, 0);
            }
            if (((BattleItemMenuTaskInput *)&pad_inputs)[active_pad_index].buttons_0C & 4) {
                menu->cursor_03++;
                ((u8 * (*)(s32, s8, s8))sound_effect_play)(0, 1, 0);
            }
        }
        if (menu->cursor_03 < 0) {
            menu->cursor_03 = menu->count_00 - 1;
        }
        if (menu->cursor_03 >= menu->count_00) {
            menu->cursor_03 = 0;
        }
        battle_previous_selected_slot = battle_item_targets[menu->cursor_03];
        flags = ((BattleItemMenuTaskInput *)&pad_inputs)[active_pad_index].flags_08;
        if (flags & 0x100) {
            switch (kind) {
            case 1:
                battle_menu_task_finish((*(BattleItemMenuTaskOwner * *)&battle_skill_category_menu));
                break;
            case 5:
                battle_menu_task_finish((*(BattleItemMenuTaskOwner * *)&battle_category_menu));
                break;
            case 2:
                if ((*(BattleItemMenuTaskOwner * *)&battle_skill_menu) != 0) {
                    battle_menu_task_finish((*(BattleItemMenuTaskOwner * *)&battle_skill_menu));
                }
                break;
            }
            battle_previous_selected_slot = -1;
            current_battle_phase_step = 3;
            battle_command_records[index].target = battle_item_targets[menu->cursor_03];
            battle_menu_task_finish(task);
            ((u8 * (*)(s32, s8, s8))sound_effect_play)(0, 1, 2);
            break;
        }
        if (flags & 0x200) {
            switch (kind) {
            case 1:
                refund(index);
                (*(BattleItemMenuTaskOwner * *)&battle_skill_category_menu)->state_19 = 2;
                break;
            case 5:
                refund(index);
                (*(BattleItemMenuTaskOwner * *)&battle_category_menu)->state_19 = 3;
                break;
            case 2:
                refund(index);
                (*(BattleItemMenuTaskOwner * *)&battle_skill_menu)->state_19 = 2;
                break;
            }
            battle_previous_selected_slot = -1;
            finish(task);
        }
        break;
    case 7:
        finish(task);
        break;
    }
}

/* --- 0x800794D8: refunds the acting slot's positive pending cost (item, uses and shared budget) and clears it --- */

/* Refunds the acting slot's positive pending cost (item, uses and shared budget) and clears it. */
static inline void release_pending(s32 index)
{
    s8 pending;
    s16 resource;
    const ItemRecord *entry;

    pending = battle_command_records[index].field_0D;
    if (pending <= 0) {
        return;
    }
    switch (battle_command_records[battle_turn_slot].kind) {
    case 5:
        resource = battle_command_records[battle_turn_slot].value;
        if (resource != -1) {
            entry = &item_records[resource - 0xF0];
            if (entry->value_14 != 0) {
                battle_id_table_add(resource);
            }
        }
        break;
    case 1:
        battle_members[index]->mp++;
    case 2:
    case 8:
        party_spirit->display += pending;
        break;
    }
    battle_command_records[index].field_0D = 0;
}

/* Clears the target list and appends every active enemy slot 4..11. */
static inline s32 collect_targets(void)
{
    s32 i;
    s32 count;

    for (i = 0; i < 8; i++) {
        battle_item_target_flags[i] = -1;
    }
    i = 4;
    count = 0;
    for (; i <= 11; i++) {
        if (battle_slot_is_able((s8)i) != 0) {
            battle_item_target_flags[count++] = (s8)i;
        }
    }
    return count;
}

/* Returns the list position of the remembered target, or 0 when it is no longer listed. */
static inline s32 find_target(s32 target)
{
    s32 i;

    for (i = 0; i < 8; i++) {
        if (battle_item_target_flags[i] == target) {
            return i;
        }
    }
    return 0;
}

/* Publishes whether any player slot from index through 3 is still active and closes the menu. */
static inline void finish_menu(BattleSlotRefundPendingCostObject *object, s32 index)
{
    s32 available;

    available = 1;
    for (; index <= 3; index++) {
        if (index == 3) {
            available = 1;
        }
        if (battle_slot_is_able((s8)index) != 0) {
            available = 0;
            break;
        }
    }
    battle_party_left_to_act = available;
    object->flags_18 |= 0x40;
    (*(BattleSlotRefundPendingCostObject * *)&battle_refund_task) = 0;
}

void battle_slot_refund_pending_cost(BattleSlotRefundPendingCostObject *object) {
    s32 current;
    BattleSlotRefundPendingCostData *data;
    s32 type;
    s32 choice;
    s32 index;
    u32 flags;

    current = battle_turn_slot;
    type = battle_command_records[current].kind;

    switch (object->state_19) {
    case 0:
        battle_party_left_to_act = 1;
        object->state_19 = 2;
        data = arena_allocate_tracked(0x88);
        object->data_24 = data;

        data->count = (s8)collect_targets();

        switch (type) {
        case 1:
        case 2:
            choice = battle_command_records[current].menu_target_18;
            break;
        case 5:
            choice = battle_command_records[current].item_target;
            break;
        case 4:
        default:
            choice = battle_command_records[current].prior_target;
            break;
        }

        index = find_target(choice);
        data->selected = (s8)index;
        break;

    case 2:
        data = object->data_24;
        if (data->count > 1) {
            if ((pad_inputs[active_pad_index].direction_flags_0C & 8) != 0) {
                sound_effect_play(0, 1, 0);
                data->selected--;
            }
            if ((pad_inputs[active_pad_index].direction_flags_0C & 4) != 0) {
                sound_effect_play(0, 1, 0);
                data->selected++;
            }
        }
        if (data->selected < 0) {
            data->selected = data->count - 1;
        }
        if (data->selected >= data->count) {
            data->selected = 0;
        }

        battle_previous_selected_slot = battle_item_target_flags[data->selected];
        flags = pad_inputs[active_pad_index].flags_08;
        if ((flags & 0x100) != 0) {
            switch (type) {
            case 3:
                if ((battle_members[current]->flags & 0x40) != 0) {
                    battle_command_records[current].value = 0;
                } else {
                    battle_command_records[current].value = 1;
                }
                break;
            case 1:
                battle_menu_task_finish((*(BattleSlotRefundPendingCostObject * *)&battle_skill_category_menu));
                break;
            case 5:
                battle_menu_task_finish((*(BattleSlotRefundPendingCostObject * *)&battle_category_menu));
                break;
            case 2:
                if ((*(BattleSlotRefundPendingCostObject * *)&battle_skill_menu) != 0) {
                    battle_menu_task_finish((*(BattleSlotRefundPendingCostObject * *)&battle_skill_menu));
                }
                break;
            }
            current_battle_phase_step = 3;
            battle_command_records[current].target = battle_item_target_flags[data->selected];
            battle_previous_selected_slot = -1;
            battle_menu_task_finish(object);
            sound_effect_play(0, 1, 2);
            break;
        }

        if ((flags & 0x200) == 0) {
            break;
        }

        switch (type) {
        case 3:
            (*(BattleSlotRefundPendingCostObject * *)&command_ring_task)->state_19 = 2;
            break;
        case 1:
            (*(BattleSlotRefundPendingCostObject * *)&battle_skill_category_menu)->state_19 = 2;
            release_pending(current);
            break;
        case 5:
            (*(BattleSlotRefundPendingCostObject * *)&battle_category_menu)->state_19 = 3;
            release_pending(current);
            break;
        case 2:
            (*(BattleSlotRefundPendingCostObject * *)&battle_skill_menu)->state_19 = 2;
            release_pending(current);
            break;
        }

        battle_previous_selected_slot = -1;
        finish_menu(object, battle_turn_slot);
        break;

    case 7:
        finish_menu(object, current);
        break;
    }
}

/* --- 0x80079C5C: battle menu task: choose a party member --- */

/*
 * battle_menu_task_choose_member: battle menu task: choose a party member.
 *
 * Game: allocates the menu, moves among the available members with wrap, confirms or cancels,
 *   passes all four members' choices to the parent menu and cleans up.
 * In: the task.
 * Out: none.
 * Side effects: writes the menu state.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void battle_menu_task_choose_member(MenuTask *task) {
    MenuData *data;
    MenuEntry *entries;
    SkiesBattleMember **records;
    MenuData *output;
    int player;
    int old_value;
    int value;
    s8 old_selection;
    u32 flags;

    switch (task->state) {
    case 0:
        data = arena_allocate_tracked(0x88);
        task->data = data;
        data->selected = -1;
        data->count = 6;
        data->available_players = moon_stones_owned_mask();
        data->player = battle_members[(*(u32 *)&battle_turn_slot)]->weapon_element;
        data->flags |= 1;
        battle_menu_icon_create_task(data);
        task->state = 2;
        break;

    case 2:
        data = task->data;
        flags = ((InputState *)&pad_inputs)[(*(u32 *)&active_pad_index)].repeat;
        if ((flags & 1) != 0) {
            old_value = data->player;
            value = old_value;
            do {
                value--;
                if (value < 0) {
                    value = 5;
                }
            } while ((data->available_players & (1 << value)) == 0);
            if (value != old_value) {
                data->player = value;
                sound_effect_play(0, 1, 0);
            }
        }

        flags = ((InputState *)&pad_inputs)[(*(u32 *)&active_pad_index)].repeat;
        if ((flags & 2) != 0) {
            old_value = data->player;
            value = old_value;
            do {
                value++;
                if (value > 5) {
                    value = 0;
                }
            } while ((data->available_players & (1 << value)) == 0);
            if (value != old_value) {
                data->player = value;
                sound_effect_play(0, 1, 0);
            }
        }

        flags = ((InputState *)&pad_inputs)[(*(u32 *)&active_pad_index)].pressed;
        if ((flags & 0x100) != 0) {
            (*(MenuTask * *)&battle_category_menu)->state = 3;
            task->state = 7;
            battle_members[(*(u32 *)&battle_turn_slot)]->weapon_element = data->player;
            data = (*(MenuTask * *)&battle_category_menu)->data;
            entries = (MenuEntry *)data;
            battle_members[(*(u32 *)&battle_turn_slot)]->weapon = entries[data->selected].field_0C;
            old_selection = data->selected;
            battle_item_menu_fill_page((*(MenuTask * *)&battle_category_menu)->data);
            data->selected = old_selection;
            data->flags |= 1;
            battle_party_member_recompute_stats((*(u32 *)&battle_turn_slot));
            records = battle_members;
            output = (*(ParentTask * *)&command_ring_task)->data_28;
            for (player = 0; player < 4; player++) {
                if (records[player] != 0) {
                    output->player_selections[player].value = records[player]->weapon_element;
                }
            }
            sound_effect_play(0, 1, 22);
            (*(ParentTask * *)&command_ring_task)->state = 2;
            (*(MenuTask * *)&battle_category_menu)->state = 7;
            task->state = 7;
        } else if ((flags & 0x200) != 0) {
            (*(MenuTask * *)&battle_category_menu)->state = 3;
            task->state = 7;
            sound_effect_play(0, 1, 7);
        }
        break;

    case 7:
        battle_menu_icon_request_release(task->data);
        task->flags |= 0x40;
        (*(MenuTask * *)&battle_category_menu_task) = 0;
        break;
    }
}

/* --- 0x80079F74: fill the item menu page --- */

/*
 * Departure from the decomp: the battle menu
 * data keeps its retail layout: its creators (battle_skill_menu_task, battle_special_menu_task, battle_item_menu_task,
 * battle_menu_task_choose_member, battle_menu_task_choose_category_entry ...) allocate 0x88 bytes, an 8-byte header and eight
 * 0x10-byte entries, which the scalar views index at that stride, so the two address
 * words of an entry (+0x08 the record, +0x0C the text) are guest addresses (guest.h).
 * Each entry stores the guest addresses of its item record (weapon_records,
 * armor_records, accessory_records or item_records, retail data) and of its text (an entry
 * of weapon_descriptions, armor_descriptions, accessory_descriptions or item_descriptions, which point into the
 * retail image).
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008.
 *
 * Works out which item categories the party has, keeps the current category if it is
 * available, counts its items and fills the current page (six entries) with their
 * ids, records, texts and markers.
 */

void battle_item_menu_fill_page(BattleItemMenuFillPageMenuData *data) {
    s32 shown;
    s32 member;
    s16 id;
    s32 index;
    s32 count;
    s32 scan;
    BattleItem *slot;
    s32 category;
    s32 i;
    BattleItem *gear;

    member = battle_turn_slot;
    data->available = 2;

    for (scan = 0, slot = (*(PartyInventory *)&game_progress).weapons; scan < 80; scan++, slot++) {
        if (slot->id != -1 && ((s32 (*)(s32, s16))battle_member_can_equip)(member, slot->id) != 0) {
            data->available |= 4;
            break;
        }
    }

    for (i = 0, gear = (*(PartyInventory *)&game_progress).armor; i < 80; i++, gear++) {
        if (gear->id != -1 && ((s32 (*)(s32, s16))battle_member_can_equip)(member, gear->id) != 0) {
            data->available |= 8;
            break;
        }
    }

    slot = party_spirit->items;
    scan = 0;
    do {
        id = slot->id;
        if (id != -1) {
            index = id - 0xF0;
            if ((item_records[index].usable & 2) != 0) {
                data->available |= 1;
                break;
            }
        }
        scan++;
        slot++;
    } while (scan < 80);

    category = data->category;
    for (;;) {
        if ((data->available & (1 << (category - 9))) != 0) {
            data->category = category;
            break;
        }
        category++;
        if (category > 14) {
            category = 9;
        }
    }

    switch (data->category) {
    case 10:
        slot = (*(PartyInventory *)&game_progress).items;
        for (i = count = 0; i < 80; i++) {
            if (slot->id != -1 && ((s32 (*)(s32, s16))battle_member_can_equip)(member, slot->id) != 0) {
                count++;
            }
            slot++;
        }
        data->page_count = count / 6;
        if (count % 6 != 0) {
            data->page_count++;
        }

        slot = (*(PartyInventory *)&game_progress).items;
        for (i = count = shown = 0; i < 80; i++) {
            id = slot->id;
            if (id != -1 && ((s32 (*)(s32, s16))battle_member_can_equip)(member, id) != 0) {
                if (data->page * 6 <= count) {
                    data->entries[shown].id = id;
                    data->entries[shown].data = GUEST(&((ItemDef *)&weapon_records)[id]);
                    data->entries[shown].text = GUEST(weapon_descriptions[id]);
                    if (id == battle_members[battle_turn_slot]->weapon) {
                        data->entries[shown].marker = -1;
                    } else {
                        data->entries[shown].marker = -2;
                    }
                    data->entries[shown].active = 1;
                    shown++;
                }
                count++;
            }
            slot++;
            if (shown >= 6) {
                break;
            }
        }
        break;

    case 11:
        slot = (*(PartyInventory *)&game_progress).weapons;
        for (i = count = 0; i < 80; i++) {
            id = slot->id;
            if (id != -1 && ((s32 (*)(s32, s16))battle_member_can_equip)(member, id) != 0) {
                s32 remaining;
                s32 j;

                remaining = slot->count;
                for (j = 0; j <= 3; j++) {
                    if (((s32 (*)(s8))battle_slot_is_able)(j) != 0 && battle_turn_slot != j &&
                        id == battle_members[j]->armor) {
                        remaining--;
                    }
                }
                if (remaining > 0) {
                    count++;
                }
            }
            slot++;
        }
        data->page_count = count / 6;
        if (count % 6 != 0) {
            data->page_count++;
        }

        slot = (*(PartyInventory *)&game_progress).weapons;
        for (i = count = shown = 0; i < 80; i++) {
            id = slot->id;
            if (id != -1 && ((s32 (*)(s32, s16))battle_member_can_equip)(member, id) != 0) {
                s32 remaining;
                s32 j;

                remaining = slot->count;
                index = id - 0x50;
                for (j = 0; j <= 3; j++) {
                    if (((s32 (*)(s8))battle_slot_is_able)(j) != 0 && battle_turn_slot != j &&
                        id == battle_members[j]->armor) {
                        remaining--;
                    }
                }
                if (remaining > 0 && data->page * 6 <= count) {
                    data->entries[shown].id = id;
                    data->entries[shown].data = GUEST(&((GearDef *)&armor_records)[index]);
                    data->entries[shown].text = GUEST(armor_descriptions[index]);
                    if (id == battle_members[battle_turn_slot]->armor) {
                        data->entries[shown].marker = -1;
                    } else {
                        data->entries[shown].marker = -2;
                    }
                    data->entries[shown].active = 1;
                    shown++;
                }
                count++;
            }
            slot++;
            if (shown >= 6) {
                break;
            }
        }
        break;

    case 12:
        slot = (*(PartyInventory *)&game_progress).armor;
        for (i = count = 0; i < 80; i++) {
            id = slot->id;
            if (id != -1 && ((s32 (*)(s32, s16))battle_member_can_equip)(member, id) != 0) {
                s32 remaining;
                s32 j;

                remaining = slot->count;
                for (j = 0; j <= 3; j++) {
                    if (((s32 (*)(s8))battle_slot_is_able)(j) != 0 && battle_turn_slot != j &&
                        id == battle_members[j]->accessory) {
                        remaining--;
                    }
                }
                if (remaining > 0) {
                    count++;
                }
            }
            slot++;
        }
        data->page_count = count / 6;
        if (count % 6 != 0) {
            data->page_count++;
        }

        slot = (*(PartyInventory *)&game_progress).armor;
        for (i = count = shown = 0; i < 80; i++) {
            id = slot->id;
            if (id != -1 && ((s32 (*)(s32, s16))battle_member_can_equip)(member, id) != 0) {
                s32 remaining;
                s32 j;

                remaining = slot->count;
                index = id - 0xA0;
                for (j = 0; j <= 3; j++) {
                    if (((s32 (*)(s8))battle_slot_is_able)(j) != 0 && battle_turn_slot != j &&
                        id == battle_members[j]->accessory) {
                        remaining--;
                    }
                }
                if (remaining > 0 && data->page * 6 <= count) {
                    data->entries[shown].id = id;
                    data->entries[shown].data = GUEST(&((GearDef *)&accessory_records)[index]);
                    data->entries[shown].text = GUEST(accessory_descriptions[index]);
                    if (id == battle_members[battle_turn_slot]->accessory) {
                        data->entries[shown].marker = -1;
                    } else {
                        data->entries[shown].marker = -2;
                    }
                    data->entries[shown].active = 1;
                    shown++;
                }
                count++;
            }
            slot++;
            if (shown >= 6) {
                break;
            }
        }
        break;

    case 9:
    case 13:
    case 14:
        slot = party_spirit->items;
        for (i = count = 0; i < 80; i++, slot++) {
            id = slot->id;
            if (id != -1) {
                index = id - 0xF0;
                if ((item_records[index].usable & 2) != 0) {
                    count++;
                }
            }
        }
        data->page_count = count / 6;
        if (count % 6 != 0) {
            data->page_count++;
        }

        slot = party_spirit->items;
        count = 0;
        for (i = shown = 0; i < 80; i++) {
            id = slot->id;
            if (id != -1) {
                index = id - 0xF0;
                if (((item_records[index].usable >> 1) & 1) != 0) {
                    if (data->page * 6 <= count) {
                        data->entries[shown].id = id;
                        data->entries[shown].data = GUEST(&item_records[index]);
                        data->entries[shown].text = GUEST(item_descriptions[index]);
                        data->entries[shown].marker = slot->count;
                        data->entries[shown].active = 1;
                        shown++;
                    }
                    count++;
                }
            }
            slot++;
            if (shown >= 6) {
                break;
            }
        }
        break;
    }

    data->count = shown;
    for (; shown < 6; shown++) {
        data->entries[shown].id = -1;
        data->entries[shown].data = 0;
        data->entries[shown].marker = -1;
        data->entries[shown].active = 0;
    }
    data->transition = 0;
    data->flags = 0;
}

/* --- 0x8007A890: battle menu task: choose a category and an entry --- */

/*
 * battle_menu_task_choose_category_entry: battle menu task: choose a category and an entry.
 *
 * Game: allocates, moves through categories and pages with wrap, confirms an entry, starts the
 *   child menu, updates the member's options and cleans up.
 * In: the task.
 * Out: none.
 * Side effects: writes the menu state.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void battle_menu_task_choose_category_entry(BattleMenuTaskChooseCategoryEntryMenuTask *task) {
    BattleMenuTaskChooseCategoryEntryMenuData *data;
    BattleMenuTaskChooseCategoryEntryMenuEntry *entry;
    MenuRow *row;
    s32 current;
    s32 old_value;
    s32 value;
    s8 old_selection;
    u32 flags;

    switch (task->state) {
    case 0:
        task->state = 1;
        data = arena_allocate_tracked(0x88);
        task->data = data;
        data->category = 9;
        data->page = 0;
        battle_item_menu_fill_page(data);
        data->selected = -1;
        data->flags |= 1;
        break;

    case 1:
        if (battle_menu_display_open != 0) {
            break;
        }
        battle_menu_display_create_task(task->data);
        task->state = 2;
        battle_menu_display_open = 1;
        task->data->page = 0;
        break;

    case 2:
        data = task->data;
        flags = ((BattleMenuTaskChooseCategoryEntryInputState *)&pad_inputs)[active_pad_index].repeat;
        if ((flags & 1) != 0) {
            old_value = data->category;
            value = old_value;
            do {
                value--;
                if (value < 9) {
                    value = 14;
                }
            } while ((data->available & (1 << (value - 9))) == 0);
            if (value != old_value) {
                data->category = value;
                data->page = 0;
                battle_item_menu_fill_page(data);
                data->selected = -1;
                data->flags |= 1;
                sound_effect_play(0, 1, 0);
            }
        }
        flags = ((BattleMenuTaskChooseCategoryEntryInputState *)&pad_inputs)[active_pad_index].repeat;
        if ((flags & 2) != 0) {
            old_value = data->category;
            value = old_value;
            do {
                value++;
                if (value > 14) {
                    value = 9;
                }
            } while ((data->available & (1 << (value - 9))) == 0);
            if (value != old_value) {
                data->category = value;
                data->page = 0;
                battle_item_menu_fill_page(data);
                data->selected = -1;
                data->flags |= 1;
                sound_effect_play(0, 1, 0);
            }
        }

        flags = ((BattleMenuTaskChooseCategoryEntryInputState *)&pad_inputs)[active_pad_index].pressed;
        if ((flags & 0x100) != 0) {
            data->selected = 0;
            task->state = 3;
            sound_effect_play(0, 1, 2);
            break;
        }
        if ((flags & 0x200) != 0) {
            (*(BattleMenuTaskChooseCategoryEntryMenuTask * *)&command_ring_task)->state = 2;
            task->state = 7;
            sound_effect_play(0, 1, 7);
            break;
        }
        flags = ((BattleMenuTaskChooseCategoryEntryInputState *)&pad_inputs)[active_pad_index].repeat;
        if ((flags & 8) != 0) {
            data->selected = data->count - 1;
            task->state = 3;
            sound_effect_play(0, 1, 0);
        }
        flags = ((BattleMenuTaskChooseCategoryEntryInputState *)&pad_inputs)[active_pad_index].repeat;
        if ((flags & 4) != 0) {
            data->selected = 0;
            task->state = 3;
            sound_effect_play(0, 1, 0);
        }
        break;

    case 3:
        data = task->data;
        data->transition = 0;
        flags = ((BattleMenuTaskChooseCategoryEntryInputState *)&pad_inputs)[active_pad_index].pressed;
        if ((flags & 0x200) != 0) {
            task->state = 2;
            data->selected = -1;
            sound_effect_play(0, 1, 0);
        }
        if (data->selected < 0 || data->count == 0) {
            break;
        }

        flags = ((BattleMenuTaskChooseCategoryEntryInputState *)&pad_inputs)[active_pad_index].repeat;
        if ((flags & 8) != 0) {
            sound_effect_play(0, 1, 0);
            data->transition = 1;
            if (data->selected == 0) {
                task->state = 2;
                data->selected = -1;
                data->transition = 0;
            }
            break;
        }
        if ((flags & 4) != 0) {
            sound_effect_play(0, 1, 0);
            data->transition = 2;
            if (data->selected == data->count - 1) {
                task->state = 2;
                data->selected = -1;
                data->transition = 0;
            }
            break;
        }
        old_value = data->page;
            if ((flags & 1) != 0) {
                data->page--;
                if (data->page < 0) {
                    data->page = data->page_count - 1;
                }
                if (old_value != data->page) {
                    sound_effect_play(0, 1, 0);
                }
                battle_item_menu_fill_page(data);
                data->flags |= 1;
                data->selected = 0;
                break;
            }
            if ((flags & 2) != 0) {
                data->page++;
                if (data->page >= data->page_count) {
                    data->page = 0;
                }
                if (old_value != data->page) {
                    sound_effect_play(0, 1, 0);
                }
                battle_item_menu_fill_page(data);
                data->selected = 0;
                data->flags |= 1;
                break;
            }
        flags = ((BattleMenuTaskChooseCategoryEntryInputState *)&pad_inputs)[active_pad_index].pressed;
        if ((flags & 0x100) != 0) {
            current = battle_turn_slot;
            entry = &data->entries[data->selected];
            if (entry->active == 0) {
                break;
            }
            switch (data->category) {
            case 10:
                if ((*(BattleMenuTaskChooseCategoryEntryMenuTask * *)&battle_category_menu_task) == 0) {
                    task->state = 4;
                    (*(BattleMenuTaskChooseCategoryEntryMenuTask * *)&battle_category_menu_task) = task_set_task((*(BattleMenuTaskChooseCategoryEntryMenuTask * *)&battle_category_menu), battle_menu_task_choose_member);
                    sound_effect_play(0, 1, 2);
                }
                break;
            case 11:
                row = (MenuRow *)((u8 *)data + data->selected * 0x10);
                if (row->value_09 == -1) {
                    battle_members[current]->armor = -1;
                } else {
                    battle_members[current]->armor = row->value_0C;
                    sound_effect_play(0, 1, 0x16);
                }
                old_selection = data->selected;
                battle_item_menu_fill_page(data);
                data->selected = old_selection;
                data->flags |= 1;
                battle_party_member_recompute_stats(current);
                (*(BattleMenuTaskChooseCategoryEntryMenuTask * *)&command_ring_task)->state = 2;
                task->state = 7;
                break;
            case 12:
                row = (MenuRow *)((u8 *)data + data->selected * 0x10);
                if (row->value_09 == -1) {
                    battle_members[current]->accessory = -1;
                } else {
                    battle_members[current]->accessory = row->value_0C;
                    sound_effect_play(0, 1, 0x16);
                }
                old_selection = data->selected;
                battle_item_menu_fill_page(data);
                data->selected = old_selection;
                data->flags |= 1;
                battle_party_member_recompute_stats(current);
                (*(BattleMenuTaskChooseCategoryEntryMenuTask * *)&command_ring_task)->state = 2;
                task->state = 7;
                break;
            case 9:
                battle_command_store_and_open_cursor(task, current, entry->value_04, 5);
                battle_command_records[battle_turn_slot].kind = 5;
                sound_effect_play(0, 1, 2);
                break;
            }
            break;
        }
        if ((flags & 0x400) != 0) {
            data->flags |= 2;
            task->state = 6;
            sound_effect_play(0, 1, 6);
        }
        break;

    case 4:
    case 5:
        break;

    case 6:
        if (((BattleMenuTaskChooseCategoryEntryInputState *)&pad_inputs)[active_pad_index].pressed != 0) {
            task->state = 3;
            task->data->flags &= ~2;
            sound_effect_play(0, 1, 7);
        }
        break;

    case 7:
        task->flags |= 0x40;
        (*(BattleMenuTaskChooseCategoryEntryMenuTask * *)&battle_category_menu) = 0;
        battle_menu_display_request_release(task->data);
        battle_menu_display_open = 0;
        break;
    }
}

/* --- 0x8007B010: fill a member's skill menu --- */

/*
 * Departure from the decomp: the battle
 * menu data keeps its retail layout: its creators (battle_skill_menu_task, battle_special_menu_task,
 * battle_item_menu_task, battle_menu_task_choose_member, battle_menu_task_choose_category_entry ...) allocate 0x88 bytes, an 8-byte header
 * and eight 0x10-byte entries, which the scalar views index at that stride, so the
 * two address words of an entry (+0x08 the record, +0x0C the text) are guest
 * addresses (guest.h). Each entry stores the guest addresses of its skill record
 * (magic_records, retail data) and of its text (an entry of magic_descriptions, which points
 * into the retail image).
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008.
 *
 * Lists the member's usable skills of the menu's kinds with their cost, level and
 * text, marks the ones the member can afford, pads the rest of the eight entries and
 * sorts them by cost (game_qsort with battle_skill_menu_compare, at sizeof(SkillEntry) = 0x10).
 */

/* The skill table is .rodata: reading it through a const object lets its loads
 * schedule across the entry stores, as retail does (lbz level; stw skill; lha cost). */

static inline s32 HasSkillInCategory(u8 *member, s32 category) {
    s32 id;
    for (id = 0; id < 0x24; id++) {
        if (party_member_has_learned(member, id) != 0 && magic_records[id].element == category) {
            return 1;
        }
    }
    return 0;
}

void battle_skill_menu_fill(SkillMenu *menu) {
    s32 kind;
    s32 id;
    s32 category;
    s32 count;
    s32 level;
    u8 *member;
    s32 candidate;

    menu->available = 0;
    member = ((u8 *)&game_progress) + (s8)((u8 *)&game_progress)[battle_turn_slot + 0x328] * 0x5C;
    for (category = 0; category < 6; category++) {
        if (HasSkillInCategory(member, category)) {
            menu->available |= 1 << category;
        }
    }

    candidate = menu->selected;
    for (;;) {
        if (menu->available & (1 << (candidate - 3))) {
            menu->selected = candidate;
            break;
        }
        candidate++;
        if (candidate > 8) {
            candidate = 3;
        }
    }

    kind = menu->selected - 3;
    level = party_spirit->display;
    for (id = count = 0; id < 0x24; id++) {
        if (party_member_has_learned(member, id) != 0 && magic_records[id].element == kind) {
            s32 need;
            menu->entries[count].id = id;
            need = magic_records[id].sp;
            menu->entries[count].skill = GUEST(&magic_records[id]);
            menu->entries[count].cost = magic_records[id].value_12;
            menu->entries[count].level = need;
            menu->entries[count].text = GUEST(magic_descriptions[id]);
            if (level >= need && battle_members[battle_turn_slot]->mp > 0) {
                menu->entries[count].active = 1;
            } else {
                menu->entries[count].active = 0;
            }
            count++;
        }
    }
    menu->count = count;
    for (; count < 8; count++) {
        menu->entries[count].id = -1;
        menu->entries[count].cost = 10000;
        menu->entries[count].skill = 0;
        menu->entries[count].level = -1;
        menu->entries[count].active = 0;
    }
    game_qsort(menu->entries, menu->count, sizeof(SkillEntry), battle_skill_menu_compare);
    menu->state = 0;
    menu->flags = 0;
}

/* --- 0x8007B328: returns a pending item reservation of the acting slot --- */

/* Returns a pending item reservation of the acting slot. */
static inline void battle_slot_pending_item_reservation_release_pending(s32 index)
{
    s8 pending;
    s16 resource;
    const ItemRecord *entry;

    pending = battle_command_records[index].field_0D;
    if (pending <= 0) {
        return;
    }
    switch (battle_command_records[battle_turn_slot].kind) {
    case 5:
        resource = battle_command_records[battle_turn_slot].value;
        if (resource != -1) {
            entry = &item_records[resource - 0xF0];
            if (entry->value_14 != 0) {
                battle_id_table_add(resource);
            }
        }
        break;
    case 1:
        battle_members[index]->mp++;
    case 2:
    case 8:
        party_spirit->display += pending;
        break;
    }
    battle_command_records[index].field_0D = 0;
}

void battle_slot_pending_item_reservation(s32 index, int value_wide, s32 type)
{ s8 value = (s8)value_wide; /* skies: narrowed on entry, as on PowerPC */
    BattleSlotPendingItemReservationEntry *menu;
    s16 item;
    const ItemRecord *entry;

    switch (type) {
    case 5:
        battle_slot_pending_item_reservation_release_pending(index);
        menu = ((BattleSlotPendingItemReservationEntry *)TASK_SLOT0(*(SkiesTask * *)&battle_category_menu));
        item = menu[menu->cursor_03].item_0C;
        battle_command_records[battle_turn_slot].value = item;
        entry = &item_records[item - 0xF0];
        if (entry->value_14 != 0) {
            battle_id_table_release(item);
        }
        battle_command_records[index].field_0D = 1;
        break;
    case 1:
        battle_members[index]->mp--;
    case 2:
    case 8:
        battle_slot_pending_item_reservation_release_pending(index);
        party_spirit->display -= value;
        battle_command_records[index].field_0D = value;
        break;
    }
}

/* --- 0x8007B5B0: battle skill-category menu task --- */

/*
 * Departure from the decomp: the
 * battle menu data keeps its retail layout: its creators (battle_skill_menu_task, battle_special_menu_task,
 * battle_item_menu_task, battle_menu_task_choose_member, battle_menu_task_choose_category_entry ...) allocate 0x88 bytes, an 8-byte header
 * and eight 0x10-byte entries, which the scalar views index at that stride, so the
 * two address words of an entry (+0x08 the record, +0x0C the text) are guest
 * addresses (guest.h). This unit only indexes the entries; its view declared the
 * record word as a pointer, which made its entries 0x18 bytes on the host.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0009 (task header).
 *
 * Builds and shows the member's skill menu (battle_skill_menu_fill, battle_menu_display_create_task), moves the
 * cursor and the category on input, applies an active entry (battle_command_store_and_open_cursor) or cancels,
 * and releases the display on exit.
 */

void battle_skill_category_menu_task(BattleSkillCategoryMenuTaskObject *object)
{
    BattleSkillCategoryMenuTaskData *data;
    BattleSkillCategoryMenuTaskEntry *entry;
    s32 index;
    s32 candidate;
    s32 current;
    s8 direction;
    u32 state;
    u32 flags;

    state = object->state_19;

    switch (state) {
    case 0:
        object->state_19 = 1;
        data = arena_allocate_tracked(0x88);
        object->data_24 = data;
        data->selected = 3;
        battle_skill_menu_fill(data);
        data->flags |= 1;
        data->direction = 0;
        data->field_04 = 0;
        data->field_05 = 1;
        break;
    case 1:
        if (battle_menu_display_open != 0) {
            break;
        }
        battle_menu_display_create_task(object->data_24);
        object->state_19 = 2;
        battle_menu_display_open = 1;
        break;
    case 2:
        data = object->data_24;
        data->state = 0;
        direction = data->direction;
        if (direction < 0) {
            break;
        }

        if (data->count > 1) {
            current = active_pad_index;
            flags = pad_inputs[current].direction_flags_0C;
            if ((flags & 0x8) != 0) {
                sound_effect_play(0, 1, 0);
                data->state = 1;
                break;
            }
            if ((flags & 0x4) != 0) {
                sound_effect_play(0, 1, 0);
                data->state = 2;
                break;
            }
        }

        current = active_pad_index;
        flags = pad_inputs[current].direction_flags_0C;
        if ((flags & 1) != 0) {
            index = data->selected;
            candidate = index;
            do {
                candidate--;
                if (candidate < 3) {
                    candidate = 8;
                }
            } while ((data->available & (1 << (candidate - 3))) == 0);
            if (index == candidate) {
                break;
            }
            data->selected = candidate;
            data->direction = 0;
            battle_skill_menu_fill(data);
            data->flags |= 1;
            sound_effect_play(0, 1, 0);
            break;
        }
        if ((flags & 2) != 0) {
            index = data->selected;
            candidate = index;
            do {
                candidate++;
                if (candidate > 8) {
                    candidate = 3;
                }
            } while ((data->available & (1 << (candidate - 3))) == 0);
            if (index == candidate) {
                break;
            }
            data->selected = candidate;
            data->direction = 0;
            battle_skill_menu_fill(data);
            data->flags |= 1;
            sound_effect_play(0, 1, 0);
            break;
        }

        flags = pad_inputs[current].flags_08;
        if ((flags & 0x100) != 0) {
            index = direction;
            entry = &data->entries[index];
            if (entry->active != 0) {
                ((void (*)(BattleSkillCategoryMenuTaskObject *, s32, s16, s32))battle_command_store_and_open_cursor)(object, battle_turn_slot, entry->value_04, 1);
                battle_command_records[battle_turn_slot].kind = 1;
                sound_effect_play(0, 1, 2);
            } else {
                sound_effect_play(0, 1, 3);
            }
            break;
        }
        if ((flags & 0x200) != 0) {
            (*(BattleSkillCategoryMenuTaskObject * *)&command_ring_task)->state_19 = 2;
            object->state_19 = 7;
            sound_effect_play(0, 1, 7);
            break;
        }
        if ((flags & 0x400) == 0) {
            break;
        }
        data->flags |= 2;
        object->state_19 = 6;
        sound_effect_play(0, 1, 6);
        break;
    case 3:
        break;
    case 6:
        current = active_pad_index;
        if (pad_inputs[current].flags_08 == 0) {
            break;
        }
        object->state_19 = 2;
        data = object->data_24;
        data->flags &= ~2;
        sound_effect_play(0, 1, 7);
        break;
    case 7:
        object->flags_18 |= 0x40;
        (*(BattleSkillCategoryMenuTaskObject * *)&battle_skill_category_menu) = 0;
        battle_menu_display_request_release(object->data_24);
        battle_menu_display_open = 0;
        break;
    }
}

/* --- 0x8007B958: store a chosen command and open its target cursor --- */

/*
 * battle_command_store_and_open_cursor: takes the command a party member picked in a battle menu.
 *
 * Game: stores the chosen spell, S-move or item in the member's command record and
 *   decides what the player picks next from the move's targeting code (battle_move_targeting_code):
 *   1 and 0x60..0xC7 open the party cursor (battle_item_menu_task), 3 and 0x20..0x3F the enemy
 *   cursor (battle_slot_refund_pending_cost); 0, 2, 4, 5, 6 and 0x40..0x5F need no target, so the menu
 *   closes and the command phase moves on.
 * In: the menu task, the member slot, the chosen id, the command kind (1 Magic,
 *   2 S-Move, 5 Items, 8 Vyse's special commands).
 * Out: nothing.
 * Side effects: reserves the cost (battle_slot_pending_item_reservation), writes battle_command_records[slot] +0x06
 *   (and +0x04 for a self-targeted move), spawns a cursor task, sets current_battle_phase_step.
 * Confirmed: read from code (2026-11-16).
 */

void battle_command_store_and_open_cursor(BattleCommandStoreAndOpenCursorObject *object, s32 index, int value_wide, s32 type) { s16 value = (s16)value_wide; /* skies: narrowed on entry, as on PowerPC */
    s32 state;
    s16 command;
    BattleCommandStoreAndOpenCursorObject *target;
    s32 slot;
    s32 mode;
    s32 offset;
    s8 callback_value;

    command = value;
    target = object;
    slot = index;
    mode = type;

    switch (mode) {
    case 8:
        callback_value = (s8)party_spirit->display;
        break;
    case 1:
    case 2:
        callback_value = magic_records[command].sp;
        break;
    case 5:
    default:
        callback_value = 0;
        break;
    }

    ((s32 (*)(s32, int, s32))battle_slot_pending_item_reservation)(slot, callback_value, mode);
    offset = slot << 5;
    *(s16 *)((u8 *)battle_command_records + offset + 6) = command;
    state = battle_move_targeting_code(slot);

    switch ((u8)state) {
    case 1:
        if ((*(BattleCommandStoreAndOpenCursorObject * *)&battle_item_menu) == 0) {
            (*(BattleCommandStoreAndOpenCursorObject * *)&battle_item_menu) = task_set_task(target, battle_item_menu_task);
            target->field_19 = 4;
        }
        return;
    case 3:
        if ((*(BattleCommandStoreAndOpenCursorObject * *)&battle_refund_task) == 0) {
            (*(BattleCommandStoreAndOpenCursorObject * *)&battle_refund_task) = task_set_task(target, battle_slot_refund_pending_cost);
            target->field_19 = 4;
        }
        return;
    case 0:
    case 2:
    case 4:
    case 5:
    case 6:
        *((u8 *)battle_command_records + offset + 4) = (u8)slot;
        switch (mode) {
        case 1:
            battle_menu_task_finish((*(BattleCommandStoreAndOpenCursorObject * *)&battle_skill_category_menu));
            break;
        case 2:
            if ((*(BattleCommandStoreAndOpenCursorObject * *)&battle_skill_menu) != 0) {
                battle_menu_task_finish((*(BattleCommandStoreAndOpenCursorObject * *)&battle_skill_menu));
            }
            break;
        case 5:
            battle_menu_task_finish((*(BattleCommandStoreAndOpenCursorObject * *)&battle_category_menu));
            break;
        case 8:
            if ((*(BattleCommandStoreAndOpenCursorObject * *)&battle_special_menu_running) != 0) {
                battle_menu_task_finish((*(BattleCommandStoreAndOpenCursorObject * *)&battle_special_menu_running));
            }
            break;
        }
        current_battle_phase_step = 3;
        return;
    }

    if ((u8)state >= 0x20 && (u8)state < 0x40) {
        if ((*(BattleCommandStoreAndOpenCursorObject * *)&battle_refund_task) == 0) {
            (*(BattleCommandStoreAndOpenCursorObject * *)&battle_refund_task) = task_set_task(target, battle_slot_refund_pending_cost);
            target->field_19 = 4;
        }
    }

    if ((u8)state >= 0x40 && (u8)state < 0x60) {
        current_battle_phase_step = 3;
        switch (mode) {
        case 1:
            battle_menu_task_finish((*(BattleCommandStoreAndOpenCursorObject * *)&battle_skill_category_menu));
            break;
        case 2:
            if ((*(BattleCommandStoreAndOpenCursorObject * *)&battle_skill_menu) != 0) {
                battle_menu_task_finish((*(BattleCommandStoreAndOpenCursorObject * *)&battle_skill_menu));
            }
            break;
        case 5:
            battle_menu_task_finish((*(BattleCommandStoreAndOpenCursorObject * *)&battle_category_menu));
            break;
        }
    }

    if ((u8)state >= 0x60 && (u8)state < 0xC8) {
        if ((*(BattleCommandStoreAndOpenCursorObject * *)&battle_item_menu) == 0) {
            (*(BattleCommandStoreAndOpenCursorObject * *)&battle_item_menu) = task_set_task(target, battle_item_menu_task);
            target->field_19 = 4;
        }
    }

    if ((u8)state >= 0xC8) {
        current_battle_phase_step = 3;
        switch (mode) {
        case 1:
            battle_menu_task_finish((*(BattleCommandStoreAndOpenCursorObject * *)&battle_skill_category_menu));
            break;
        case 2:
            if ((*(BattleCommandStoreAndOpenCursorObject * *)&battle_skill_menu) != 0) {
                battle_menu_task_finish((*(BattleCommandStoreAndOpenCursorObject * *)&battle_skill_menu));
            }
            break;
        case 5:
            battle_menu_task_finish((*(BattleCommandStoreAndOpenCursorObject * *)&battle_category_menu));
            break;
        }
    }
}

/* --- 0x8007BC6C: battle S-move list --- */

/*
 * Departure from the decomp: the battle menu data
 * keeps its retail layout: its creators (battle_skill_menu_task, battle_special_menu_task, battle_item_menu_task,
 * battle_menu_task_choose_member, battle_menu_task_choose_category_entry ...) allocate 0x88 bytes, an 8-byte header and eight
 * 0x10-byte entries, which the scalar views index at that stride, so the two address
 * words of an entry (+0x08 the record, +0x0C the text) are guest addresses (guest.h).
 * Each entry stores the guest addresses of its skill record (magic_records, retail
 * data) and of its text (an entry of magic_descriptions, which points into the retail
 * image).
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008.
 *
 * Lists the member's usable skills of the menu's kinds with their cost, level and
 * text, marks the ones the member can afford, pads the rest of the eight entries and
 * sorts them by cost (game_qsort with battle_skill_menu_compare, at sizeof(SkillEntry) = 0x10).
 */

/* The skill table is .rodata; const lets its loads schedule across the entry stores. */

/* s32 with no return statement: retail keeps r3 out of the post-sort
 * constant (li r4, 1), as in bound_sfx_slots_service (standing allowance); the caller
 * ignores the value. */
s32 battle_smove_list(s32 member, void *memberData, BattleSmoveListSkillMenu *menu) {
    s32 id;
    s32 count;
    s32 level;

    menu->field_01 = 0;
    count = 0;
    level = party_spirit->display;
    /* skies: mods (docs/new-moves.md part 2). On past the combos (0x3C, 0x3D) to the S-moves
     * a mod adds, 0x3E and 0x3F; an id without a mod's record has kind 0 and is not listed.
     * The menu holds eight. */
    for (id = 0x24; id < SKIES_MAGIC_COUNT && count < 8; id++) {
        if (id == 0x3C || id == 0x3D) {
            continue;
        }
        if (party_member_has_learned(memberData, id) != 0
            && (magic_records[id].kind == 1 || magic_records[id].kind == 2)) {
            s32 need;
            menu->entries[count].id = id;
            need = magic_records[id].sp;
            menu->entries[count].cost = magic_records[id].value_12;
            menu->entries[count].skill = GUEST(&magic_records[id]);
            menu->entries[count].level = need;
            menu->entries[count].text = GUEST(magic_descriptions[id]);
            if (level >= need) {
                menu->entries[count].active = 1;
            } else {
                menu->entries[count].active = 0;
            }
            if (id == 0x39 && (battle_members[battle_turn_slot]->status & 0x1000)) {
                menu->entries[count].active = 0;
            }
            count++;
        }
    }
    menu->count = count;
    for (; count < 8; count++) {
        menu->entries[count].id = -1;
        menu->entries[count].cost = 10000;
        menu->entries[count].skill = 0;
        menu->entries[count].level = -1;
        menu->entries[count].active = 0;
    }
    game_qsort(menu->entries, menu->count, sizeof(SkillEntry), battle_skill_menu_compare);
    menu->field_02 = 1;
    menu->field_06 = 0;
    menu->field_07 = 0;
}

/* --- 0x8007BEB4: battle skill menu task --- */

/*
 * Departure from the decomp: the menu task
 * global battle_skill_menu is a task pointer (config/retail_data.json lays it out as a
 * host pointer), so it is declared as one and cleared whole; as an int the clear left
 * the pointer's high half behind.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0009 (task header).
 *
 * Builds the skill menu (battle_smove_list into a 0x88-byte menu data) and shows it
 * (battle_menu_display_create_task); handles cursor, accept (battle_command_store_and_open_cursor), cancel and help input; on exit
 * finishes the task, clears battle_skill_menu and releases the display (battle_menu_display_request_release).
 */

void battle_skill_menu_task(Task *task)
{
    BattleSkillMenuTaskState *s;
    Entry *entry;
    s8 selected;
    switch (task->state) {
    case 0:
        task->state = 1;
        s = arena_allocate_tracked(0x88);
        task->data = s;
        battle_smove_list(((s8 *)&game_progress)[0x328 + battle_turn_slot],
                    ((s8 *)&game_progress) + ((s8 *)&game_progress)[0x328 + battle_turn_slot] * 0x5C, s);
        s->selected = 0;
        s->page = 0;
        s->mode = 1;
        s->flags |= 1;
    case 1:
        if (battle_menu_display_open == 0) {
            battle_menu_display_create_task(task->data);
            task->state = 2;
            battle_menu_display_open = 1;
        }
        break;
    case 2:
        s = task->data;
        s->event = 0;
        selected = s->selected;
        if (selected >= 0) {
            if (s->count > 1) {
                if (((Input *)&pad_inputs)[active_pad_index].repeat & 8) {
                    s->event = 1;
                    sound_effect_play(0, 1, 0);
                    break;
                }
                if (((Input *)&pad_inputs)[active_pad_index].repeat & 4) {
                    s->event = 2;
                    sound_effect_play(0, 1, 0);
                    break;
                }
            }
            if (((Input *)&pad_inputs)[active_pad_index].pressed & 0x100) {
                entry = &s->entries[selected];
                if (entry->active) {
                    sound_effect_play(0, 1, 2);
                    task->state = 4;
                    battle_command_store_and_open_cursor(task, battle_turn_slot, entry->kind, 2);
                    ((u32 (*)[8])&battle_command_records)[battle_turn_slot][0] = 2;
                } else
                    sound_effect_play(0, 1, 3);
            } else if (((Input *)&pad_inputs)[active_pad_index].pressed & 0x200) {
                (*(Task * *)&command_ring_task)->state = 2;
                s->event = 4;
                task->state = 7;
                s->flags &= ~1;
                sound_effect_play(0, 1, 7);
            } else if (((Input *)&pad_inputs)[active_pad_index].pressed & 0x400) {
                s->flags |= 2;
                task->state = 6;
                sound_effect_play(0, 1, 6);
            }
        }
        break;
    case 3:
        break;
    case 6:
        if (((Input *)&pad_inputs)[active_pad_index].pressed) {
            task->state = 2;
            task->data->flags &= ~2;
            sound_effect_play(0, 1, 7);
        }
        break;
    case 7:
        task->flags |= 0x40;
        (*(void * *)&battle_skill_menu) = 0;
        battle_menu_display_request_release(task->data);
        battle_menu_display_open = 0;
        break;
    }
}

/* --- 0x8007C194: fill the special-command menu --- */

/*
 * Departure from the decomp: the battle
 * menu data keeps its retail layout: its creators (battle_skill_menu_task, battle_special_menu_task,
 * battle_item_menu_task, battle_menu_task_choose_member, battle_menu_task_choose_category_entry ...) allocate 0x88 bytes, an 8-byte header
 * and eight 0x10-byte entries, which the scalar views index at that stride, so the
 * two address words of an entry (+0x08 the record, +0x0C the text) are guest
 * addresses (guest.h). The two entries store the guest addresses of their skill
 * records (magic_records + 0xB70 / + 0xB40, retail data) and of their texts. The texts
 * are the words at retail +0xF4 and +0xF0 of magic_descriptions, a table of retail words
 * that the host lays out as 8-byte pointers (config/retail_data.json), so they are
 * its entries 0x3D and 0x3C.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008.
 *
 * Adds the entries the battle offers (type 0x3D when battle_menu_readiness is 2 or 5, 0x3C
 * when it is 3 or 5) with the party level as value, and clears the other entries.
 */

void battle_special_menu_fill(BattleSpecialMenuFillState *state) {
    s16 value;
    s32 count;
    s32 index;
    BattleSpecialMenuFillEntry *entry;

    state->field_01 = 0;
    count = 0;
    value = party_spirit->display;

    if (battle_menu_readiness == 2 || battle_menu_readiness == 5) {
        entry = &state->entries[count];
        entry->type_04 = 0x3D;
        entry->resource_08 = GUEST(&magic_records[61]);
        entry->value_01 = value;
        entry->aux_0C = GUEST(magic_descriptions[0xF4 / 4]);
        entry->active = 1;
        count = 1;
    }

    if (battle_menu_readiness == 3 || battle_menu_readiness == 5) {
        entry = &state->entries[count];
        entry->type_04 = 0x3C;
        entry->resource_08 = GUEST(&magic_records[60]);
        entry->value_01 = value;
        entry->aux_0C = GUEST(magic_descriptions[0xF0 / 4]);
        entry->active = 1;
        count++;
    }

    state->count = (u8)count;
    for (index = count; index < 8; index++) {
        state->entries[index].type_04 = -1;
        state->entries[index].resource_08 = 0;
        state->entries[index].value_01 = -1;
        state->entries[index].active = 0;
    }

    state->field_02 = 1;
    state->field_06 = 0;
    state->field_07 = 0;
}

/* --- 0x8007C344: battle special menu task --- */

/*
 * Departure from the decomp: the menu task
 * global battle_special_menu_running is a task pointer (battle_menu_dispatch_mode stores task_set_task's result;
 * config/retail_data.json lays it out as a host pointer), so it is declared as one
 * and cleared whole; as an s32 the clear left the pointer's high half behind.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0009 (task header).
 *
 * Builds the special-command menu (battle_special_menu_fill into a 0x88-byte menu data) and shows
 * it (battle_menu_display_create_task); handles cursor, accept (battle_command_store_and_open_cursor) and cancel input; on exit
 * finishes the task, clears battle_special_menu_running and releases the display (battle_menu_display_request_release).
 */

void battle_special_menu_task(BattleSpecialMenuTaskMenuTask *task)
{
    BattleSpecialMenuTaskMenuData *data;
    BattleMenuTaskChooseCategoryEntryMenuEntry *entry;
    s8 selected;
    u32 flags;

    switch (task->state) {
    case 0:
        task->state = 1;
        data = arena_allocate_tracked(0x88);
        task->data = data;
        battle_special_menu_fill(data);
        data->selected = 0;
        data->page = 0;
        data->page_count = 1;
        data->flags |= 1;
    case 1:
        if (battle_menu_display_open == 0) {
            battle_menu_display_create_task(task->data);
            task->state = 2;
            battle_menu_display_open = 1;
        }
        break;

    case 2:
        data = task->data;
        data->transition = 0;
        selected = data->selected;
        if (selected < 0) {
            break;
        }
        if (data->count > 1) {
            flags = ((BattleMenuTaskChooseCategoryEntryInputState *)&pad_inputs)[active_pad_index].repeat;
            if ((flags & 8) != 0) {
                data->transition = 1;
                sound_effect_play(0, 1, 0);
                break;
            }
            if ((flags & 4) != 0) {
                data->transition = 2;
                sound_effect_play(0, 1, 0);
                break;
            }
        }
        flags = ((BattleMenuTaskChooseCategoryEntryInputState *)&pad_inputs)[active_pad_index].pressed;
        if ((flags & 0x100) != 0) {
            entry = &data->entries[selected];
            if (entry->active != 0) {
                sound_effect_play(0, 1, 2);
                task->state = 4;
                ((void (*)(BattleSpecialMenuTaskMenuTask *, s32, s16, s32))battle_command_store_and_open_cursor)(task, battle_turn_slot, entry->value_04, 8);
                battle_command_records[battle_turn_slot].kind = 8;
            } else {
                sound_effect_play(0, 1, 3);
            }
        } else if ((flags & 0x200) != 0) {
            (*(BattleSpecialMenuTaskMenuTask * *)&command_ring_task)->state = 2;
            data->transition = 4;
            task->state = 7;
            data->flags &= ~1;
            sound_effect_play(0, 1, 7);
        } else if ((flags & 0x400) != 0) {
            data->flags |= 2;
            task->state = 6;
            sound_effect_play(0, 1, 6);
        }
        break;

    case 3:
        break;

    case 6:
        if (((BattleMenuTaskChooseCategoryEntryInputState *)&pad_inputs)[active_pad_index].pressed != 0) {
            task->state = 2;
            task->data->flags &= ~2;
            sound_effect_play(0, 1, 7);
        }
        break;

    case 7:
        task->flags |= 0x40;
        (*(void * *)&battle_special_menu_running) = 0;
        battle_menu_display_request_release(task->data);
        battle_menu_display_open = 0;
        break;
    }
}

/* --- 0x8007C600: dispatch a battle menu mode --- */

/*
 * battle_menu_dispatch_mode: dispatch a battle menu mode.
 *
 * Game: modes 0 and 4 set the slot state to 3; mode 6 creates the battle_special_menu_task task or resets the
 *   four slots; modes 1, 2, 3 and 5 create their menu tasks on first use.
 * In: as the decompiled source.
 * Out: none.
 * Side effects: creates tasks; writes the slot records.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void battle_menu_dispatch_mode(s32 index) {
    BattleCommandRecord *record;
    s32 current;

    if (battle_wheel_flags[index] == 0) {
        return;
    }
    current = battle_turn_slot;
    switch (index) {
    case 0:
    case 4:
        current_battle_phase_step = 3;
        battle_command_records[current].target = (u8)current;
        battle_command_records[current].value = -1;
        break;
    case 6:
        if (battle_wheel_flags[6] == 2) {
            if (battle_special_menu_running == 0) {
                command_ring_task->field_19 = 4;
                battle_special_menu_running = task_set_task(command_ring_task, battle_special_menu_task);
            }
        } else {
            current_battle_phase = 2;
            current_battle_phase_step = 0;
            battle_menu_tasks_finish();
            record = &battle_command_records[0];
            record[0].kind = 4;
            record[0].target = 0;
            record[0].value = -1;
            record[1].kind = 4;
            record[1].target = 1;
            record[1].value = -1;
            record[2].kind = 4;
            record[2].target = 2;
            record[2].value = -1;
            record[3].kind = 4;
            record[3].target = 3;
            record[3].value = -1;
        }
        break;
    case 3:
        if (battle_refund_task == 0) {
            command_ring_task->field_19 = 5;
            battle_refund_task = task_set_task(command_ring_task, battle_slot_refund_pending_cost);
        }
        break;
    case 1:
        if (battle_skill_category_menu == 0) {
            command_ring_task->field_19 = 4;
            battle_skill_category_menu = task_set_task(command_ring_task, battle_skill_category_menu_task);
        }
        break;
    case 5:
        if (battle_category_menu == 0) {
            command_ring_task->field_19 = 4;
            battle_category_menu = task_set_task(command_ring_task, battle_menu_task_choose_category_entry);
        }
        break;
    case 2:
        if (battle_skill_menu == 0) {
            command_ring_task->field_19 = 4;
            battle_skill_menu = task_set_task(command_ring_task, battle_skill_menu_task);
        }
        break;
    }

    battle_command_records[battle_turn_slot].kind = index;
}

/* --- 0x8007C7F8: party slot i -> character id --- */

void battle_party_slot_character_id(Panel *panel)
{
    int i;
    panel->active = 0;
    for (i = 0; i < 4; i++) {
        SkiesBattleMember *actor = battle_members[i];
        if (actor != 0) {
            s16 status = 0;
            u32 flags;
            s16 other;
            /* party slot i -> character id; each character record is 0x5C bytes */
            s8 character = (s8)((u8 *)&game_progress)[0x328 + i];
            Row *row = &panel->rows[i];
            row->character = *(s8 *)(((u8 *)&game_progress) + character * 92 + 0xB);
            row->value_14 = actor->hp;
            row->value_18 = actor->hp_max;
            row->value_FE = actor->mp;
            row->value_FF = actor->max_mp;
            row->choice = battle_members[i]->weapon_element;
            flags = actor->status;
            if (flags & 0x80) status += 1;
            if (flags & 0x100) status += 2;
            if (flags & 0x200) status += 4;
            if (flags & 0x400) status += 8;
            if (flags & 0x800) status += 16;
            if (flags & 0x1000) status += 32;
            if (flags & 0x4000) status += 64;
            other = actor->field_0E;
            if (other & 1) status |= 0x80;
            if (other & 2) status |= 0x80;
            if (other & 8) status |= 0x80;
            if (other & 0x10) status |= 0x80;
            if (other & 4) status |= 0x100;
            if (other & 0x20) status |= 0x200;
            if (other & 0x40) status |= 0x200;
            if (other & 0x80) status |= 0x200;
            if (other & 0x100) status |= 0x200;
            if (other & 0x200) status |= 0x400;
            row->status = status;
        }
    }
    battle_status_text_create_task(panel);
}

/* --- 0x8007C9CC: score the active channel's readiness --- */

/*
 * battle_menu_readiness_score: score the active channel's readiness.
 *
 * Game: scans the four party records for unavailable or blocked members, adds 2 when the shared
 *   threshold reaches 100 and 3 when the auxiliary check passes.
 * In: none.
 * Out: the score.
 * Side effects: none.
 * Confirmed: read from the decompiled source; not traced in a run
 */
s32 battle_menu_readiness_score(void) {
    s32 result = 0;
    s32 index;

    if ((*(u32 *)(event_flag_bits + 0x24) & 0x10000000) != 0) {
        if ((s8)((u8 *)&game_progress)[battle_turn_slot + 0x328] == 0) {
            if (party_spirit->limit == party_spirit->current) {
                for (index = 0; index <= 3; index++) {
                    if (battle_slot_is_able(index) == 0) {
                        goto done;
                    }
                    if ((battle_members[index]->status & 0x6D00) != 0) {
                        goto done;
                    }
                }

                if (*(s16 *)(((u8 *)&game_progress) + 0x348) >= 100) {
                    result = 2;
                }

            done:
                if ((u32)flags_count_set_of_22() != 0) {
                    result += 3;
                }
            }
        }
    }

    return result;
}

/* --- 0x8007CAB0: battle command menu task --- */

/*
 * Departure from the decomp: its command
 * menu record is the host view `{s8 *availability; u8 count; ...}` that it shares
 * with the wheel menu task battle_wheel_menu_task (both put count at host +0x08), 0x10 host
 * bytes, so it is allocated at sizeof(Menu) instead of retail's 12 bytes, which the
 * host record overran.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0009 (task header).
 *
 * Creates the command menu (record, 58-byte panel and the 7-byte availability table
 * battle_wheel_flags) and shows it (battle_wheel_menu_create_task, battle_party_slot_character_id); handles rotation, accept
 * (spawning the chosen command's menu) and cancel; on exit releases the displays and
 * clears command_ring_task.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 *
 * With --battle-buttons (port only, off by default; docs/controls.md) each command also has
 * a button of its own, and B, X and Y's own jobs here move to the D-pad and Start.
 */

static inline ItemRecord *item_record(int identifier_wide)
{
    s16 identifier = (s16)identifier_wide; /* skies: narrowed on entry, as on PowerPC */
    return &item_records[identifier - 240];
}

void battle_command_menu_task(BattleCommandMenuTaskTask *task)
{
    s32 i, available, current;
    s32 j;
    s8 pending;
    u8 *character;
    Menu *menu;
    u32 held, pressed, repeat; /* skies: the pad's words, once --battle-buttons has read them */
    int skies_command;

    switch (task->state) {
    case 0:
        task->state = 1;
        task->menu = arena_allocate_tracked(sizeof(Menu));
        task->panel = arena_allocate_tracked(58);
        battle_wheel_flags = arena_allocate_tracked(7);
        battle_menu_display_open = 0;
        battle_wheel_menu_create_task(task->menu);
        battle_party_slot_character_id(task->panel);
        battle_command_records[current = battle_turn_slot].kind = 3;
        available = 1;
        for (; current <= 3; current++) {
            if (current == 3) {
                available = 1;
            }
            if (((s32 (*)(s8))battle_slot_is_able)((s8)current) != 0) {
                available = 0;
                break;
            }
        }
        battle_party_left_to_act = available;
        if (party_spirit->event_05 == 1)
            battle_wheel_option6_ready = 0;
        else
            battle_wheel_option6_ready = 1;
        /* Initialization immediately prepares this actor's menu. */
    case 1:
        character = ((u8 *)&game_progress) + (s8)((u8 *)&game_progress)[0x328 + battle_turn_slot] * 92;
        battle_menu_readiness = battle_menu_readiness_score();
        if (battle_menu_readiness == 0) {
            for (i = 0; i < 4; i++) {
                if ((battle_members[i]->status & 0x6D00) == 0)
                    break;
            }
            if (i == battle_turn_slot && party_spirit->event_05 == 0)
                battle_wheel_option6_ready = 1;
        }
        current = battle_turn_slot;
        pending = battle_command_records[battle_turn_slot].field_0D;
        if (pending > 0) {
            switch (battle_command_records[battle_turn_slot].kind) {
            case 5:
                if (battle_command_records[battle_turn_slot].value != -1 &&
                    item_record(battle_command_records[battle_turn_slot].value)->value_14 != 0)
                    ((void (*)(s16))battle_id_table_add)(battle_command_records[battle_turn_slot].value);
                break;
            case 1:
                battle_members[current]->mp++;
            case 2:
            case 8:
                party_spirit->display += pending;
                break;
            }
            battle_command_records[current].field_0D = 0;
        }
        battle_previous_selected_slot = -1;
        menu = task->menu;
        menu->count = 7;
        menu->availability = battle_wheel_flags;
        menu->actor = battle_turn_slot;
        menu->selected = 3;
        battle_wheel_flags[3] = 1;
        battle_wheel_flags[1] = 0;
        if ((battle_members[battle_turn_slot]->status & 0x200) == 0) {
            for (j = 0; j < 36; j++) {
                if (party_member_has_learned(character, (s8)j) != 0) {
                    battle_wheel_flags[1] = 1;
                    break;
                }
            }
        }
        battle_wheel_flags[5] = 1;
        battle_wheel_flags[0] = 1;
        if (battle_members[battle_turn_slot]->status & 0x1000)
            battle_wheel_flags[0] = 0;
        battle_wheel_flags[4] = 1;
        switch (battle_wheel_option6_ready) {
        case 1:
            battle_wheel_flags[6] = 1;
            battle_wheel_option6_ready = 0;
            break;
        case 0:
            battle_wheel_flags[6] = 0;
            break;
        }
        if (battle_menu_readiness != 0) {
            battle_wheel_flags[6] = 2;
            battle_wheel_option6_ready = 0;
        }
        battle_wheel_flags[2] = 0;
        for (i = 36; i < 60; i++) {
            if (party_member_has_learned(character, (s8)i) != 0) {
                battle_wheel_flags[2] = 1;
                break;
            }
        }
        /* skies: mods (docs/new-moves.md part 2). The S-moves a mod adds, when the mod is here
         * (a record of an S-move's kind). */
        for (i = 0x3E; i < SKIES_MAGIC_COUNT; i++) {
            if (party_member_has_learned(character, (s8)i) != 0 &&
                (magic_records[i].kind == 1 || magic_records[i].kind == 2)) {
                battle_wheel_flags[2] = 1;
            }
        }
        task->state = 2;
        break;
    case 2:
        task->state = 3;
        break;
    case 3:
        menu = task->menu;
        menu->command = 0;
        menu->hint = 0;
        menu->active = 1;
        held = ((BattleCommandMenuTaskInput *)&pad_inputs)[active_pad_index].held;
        pressed = ((BattleCommandMenuTaskInput *)&pad_inputs)[active_pad_index].pressed;
        repeat = ((BattleCommandMenuTaskInput *)&pad_inputs)[active_pad_index].repeat;
        /* skies: --battle-buttons: a command's own button is the wheel turned to it and A. */
        skies_command = skies_battle_buttons_command(menu->selected >= 0, &held, &pressed, &repeat);
        if (skies_command >= 0) {
            if (menu->availability[skies_command] == 0) {
                sound_effect_play(0, 1, 3);
                break;
            }
            skies_battle_buttons_spin(skies_command - menu->selected);
            menu->selected = skies_command;
            pressed = 0x100;
        }
        if (skies_battle_buttons()) {
            s32 skies_stones = moon_stones_owned_mask() & 0x3F;
            for (i = battle_turn_slot - 1; i >= 0 && (battle_members[i]->status & 0x6D00) != 0; i--) {
            }
            skies_battle_buttons_extras(i >= 0, (skies_stones & (skies_stones - 1)) != 0);
        }
        if (held & 8) {
            if (menu->selected != 6) menu->hint = 2;
        } else if (held & 4) {
            if (menu->selected != 0) menu->hint = 1;
        } else if (held & 1) {
            if (menu->selected != 6) menu->hint = 2;
        } else if (held & 2) {
            if (menu->selected != 0) menu->hint = 2;
        }
        if (menu->selected < 0) break;
        if (repeat & 8) {
            if (menu->selected != 6) {
                sound_effect_play(0, 1, 15);
                ((BattleCommandMenuTaskInput *)&pad_inputs)[active_pad_index].counter = 0;
                menu->command = 2;
            }
        } else if (repeat & 4) {
            if (menu->selected != 0) {
                sound_effect_play(0, 1, 15);
                ((BattleCommandMenuTaskInput *)&pad_inputs)[active_pad_index].counter = 0;
                menu->command = 1;
            }
        } else if (repeat & 1) {
            if (menu->selected != 6) {
                sound_effect_play(0, 1, 15);
                ((BattleCommandMenuTaskInput *)&pad_inputs)[active_pad_index].counter = 0;
                menu->command = 2;
            }
        } else if (repeat & 2) {
            if (menu->selected != 0) {
                sound_effect_play(0, 1, 15);
                ((BattleCommandMenuTaskInput *)&pad_inputs)[active_pad_index].counter = 0;
                menu->command = 1;
            }
        } else if (pressed & 0x100) {
            if (menu->availability[menu->selected] != 0) {
                battle_menu_dispatch_mode(menu->selected);
                sound_effect_play(0, 1, 2);
            } else {
                sound_effect_play(0, 1, 3);
            }
        } else if (pressed & 0x200) {
            i = battle_turn_slot;
            for (;;) {
                if (i <= 0) return;
                --i;
                if ((battle_members[i]->status & 0x6D00) == 0) break;
            }
            current_battle_phase_step = 4;
            task->state = 4;
            sound_effect_play(0, 1, 15);
        } else {
            if (pressed & 0x400) {
                task->panel[0] = 1;
                task->state = 6;
                sound_effect_play(0, 1, 6);
            }
            if (pressed & 0x800) {
                s32 mask = moon_stones_owned_mask();
                battle_command_menu_mask = mask;
                if (mask != 0) {
                    s32 old, next;
                    old = battle_command_menu_value = battle_members[battle_turn_slot]->weapon_element;
                    next = old;
                    do {
                        next++;
                        if (next > 5) next = 0;
                    } while ((mask & (1 << next)) == 0);
                    if (next != old) {
                        battle_command_menu_value = next;
                        sound_effect_play(0, 1, 0);
                        battle_members[battle_turn_slot]->weapon_element = battle_command_menu_value;
                        task->panel[battle_turn_slot * 14 + 14] = battle_command_menu_value;
                        sound_effect_play(0, 1, 22);
                    }
                }
            }
        }
        break;
    case 6:
        if (((BattleCommandMenuTaskInput *)&pad_inputs)[active_pad_index].pressed != 0) {
            task->state = 2;
            task->panel[0] = 0;
            sound_effect_play(0, 1, 7);
        }
        break;
    case 4:
        task->menu->active = 0;
        break;
    case 5:
        task->state = 4;
        break;
    case 7:
        task->flags |= 0x40;
        if (battle_wheel_flags != 0) {
            arena_free_list0_clone(battle_wheel_flags);
            battle_wheel_flags = 0;
        }
        (*(BattleCommandMenuTaskTask * *)&command_ring_task) = 0;
        battle_wheel_menu_request_release(task->menu);
        battle_status_text_request_release(task->panel);
        break;
    }
}

/* --- 0x8007D318: move a battle menu task to its finish state --- */

/* Sets a battle menu task's state byte (+0x19) to 7, its finish state,
   when the task pointer is non-null. */
/*
 * battle_menu_task_finish: move a battle menu task to its finish state.
 *
 * Game: sets the task state byte (+0x19) to 7 when the task exists.
 * In: the task.
 * Out: none.
 * Side effects: writes the task.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void battle_menu_task_finish(BattleMenuDispatchModeObject *task) {
    if (task != 0) {
        task->field_19 = 7;
    }
}

/* --- 0x8007D32C: moves each live battle menu task (command_ring_task down to battle_category_menu_task) to state 7, its finish state --- */

/* Moves each live battle menu task (command_ring_task down to battle_category_menu_task)
   to state 7, its finish state. */
void battle_menu_tasks_finish(void) {
    if (command_ring_task != 0) {
        command_ring_task->field_19 = 7;
    }
    if (battle_skill_category_menu != 0) {
        battle_skill_category_menu->field_19 = 7;
    }
    if (battle_refund_task != 0) {
        battle_refund_task->field_19 = 7;
    }
    if (battle_item_menu != 0) {
        battle_item_menu->field_19 = 7;
    }
    if (battle_category_menu != 0) {
        battle_category_menu->field_19 = 7;
    }
    if (battle_skill_menu != 0) {
        battle_skill_menu->field_19 = 7;
    }
    if (battle_special_menu_running != 0) {
        battle_special_menu_running->field_19 = 7;
    }
    if (battle_category_menu_task != 0) {
        battle_category_menu_task->field_19 = 7;
    }
}

/* --- 0x8007D3D0: open the battle command menu task --- */

/* Spawns the battle command menu task battle_command_menu_task into command_ring_task and
   clears the other seven menu task pointers. Caller: battle_phase_command_entry. */
/*
 * battle_command_menu_open: open the battle command menu task.
 *
 * Game: spawns battle_command_menu_task into command_ring_task and clears the other seven menu task pointers; spins
 *   forever if the spawn fails.
 * In: none.
 * Out: none.
 * Side effects: creates a task.
 * Confirmed: the decompiled source, which titles it so; not traced in a run
 */
void battle_command_menu_open(void) {
    command_ring_task = task_set_task(task_layer4, battle_command_menu_task);
    if (command_ring_task == 0) {
        /* Retail hangs forever when the task cannot be allocated. */
        for (;;) {
        }
    }

    battle_skill_category_menu = 0;
    battle_category_menu = 0;
    battle_skill_menu = 0;
    battle_category_menu_task = 0;
    battle_refund_task = 0;
    battle_item_menu = 0;
    battle_special_menu_running = 0;
}

/* --- 0x8007D42C: battle-music mood task (boss battle banks m0460/m0462) --- */

/*
 * Port addition: whether the mood counts the HP of an enemy of `kind`. Retail's test is the
 * kind, 0x80 and up (0xFFFF: an empty slot). An enemy a mod added to a story battle
 * (patch.enemy's copy_of, enemy_hook.c) has a low kind of its own, and counts as the one it
 * copies does; left out, its battle would start with the music of one nearly won.
 */
static s32 music_mood_counts(s32 kind_wide)
{
    s16 kind = (s16)kind_wide;

    return kind != -1 && (battle_setup.event != -1 ? skies_enemy_event_model_kind(kind) : kind) >= 0x80;
}

void battle_music_mood_task(BattleMusicMoodTaskTask *task)
{
    s32 i;
    s32 total_max;
    s32 total_hp;
    s32 hp_total;
    s32 price_total;
    s32 hp;
    s32 max;
    s16 item;
    u8 *member;

    switch (task->state_19) {
    case 0:
        task->state_19 = 1;
        task->menu_24 = arena_allocate_tracked(4);
        for (i = 0; i < 12; i++) {
            battle_music_mood_characters[i] = battle_slot_characters[i];
        }
    case 1:
        if (party_is_healthy() != 0) {
            task->state_19 = 2;
        } else {
            task->state_19 = 3;
        }
        break;
    case 3:
        total_max = 0;
        total_hp = 0;
        for (i = 0; i < 4; i++) {
            member = ((u8 * *)&battle_members)[i];
            if (member != 0) {
                max = *(s32 *)(member + 0x18);
                hp = *(s32 *)(member + 0x14);
                if ((f32)hp / (f32)max < 0.25f) {
                    return;
                }
                total_max += max;
                total_hp += hp;
            }
        }
        if ((f32)total_hp / (f32)total_max < 0.75) {
            return;
        }
        price_total = 1;
        hp_total = 0;
        for (i = 4; i <= 11; i++) {
            item = battle_music_mood_characters[i];
            if (music_mood_counts(item)) {
                price_total += *(s32 *)(battle_enemy_config_lookup(item & 0xFF) + 0x24);
                if (battle_slot_is_able(i) != 0) {
                    hp_total += *(s32 *)(((u8 * *)&battle_members)[i] + 0x14);
                }
            }
        }
        if ((f32)hp_total / (f32)price_total >= 0.3) {
            goto rested;
        }
        task->state_19 = 4;
        if (boss_music_m0462_layout == 1) {
            *task->menu_24 = music_queue_request_list(0, 5, 4, 0xE, 4, 8, 4, 9, 4, 10, 4, 0xB);
        } else {
            *task->menu_24 = music_queue_request_list(0, 3, 4, 0xB, 4, 6, 4, 7);
        }
        break;
    rested:
        task->state_19 = 2;
        if (boss_music_m0462_layout != 1) {
            *task->menu_24 = music_queue_request_list(0, 5, 4, 10, 4, 0, 4, 1, 4, 2, 4, 3);
        }
        break;
    case 4:
        total_max = 0;
        total_hp = 0;
        for (i = 0; i < 4; i++) {
            member = ((u8 * *)&battle_members)[i];
            if (member != 0) {
                max = *(s32 *)(member + 0x18);
                hp = *(s32 *)(member + 0x14);
                if ((f32)hp / (f32)max < 0.25f) {
                    goto weak;
                }
                total_max += max;
                total_hp += hp;
            }
        }
        if ((f32)total_hp / (f32)total_max < 0.4) {
            goto weak;
        }
        price_total = 1;
        hp_total = 0;
        for (i = 4; i <= 11; i++) {
            item = battle_music_mood_characters[i];
            if (music_mood_counts(item)) {
                price_total += *(s32 *)(battle_enemy_config_lookup(item & 0xFF) + 0x24);
                if (battle_slot_is_able(i) != 0) {
                    hp_total += *(s32 *)(((u8 * *)&battle_members)[i] + 0x14);
                }
            }
        }
        if ((f32)hp_total / (f32)price_total >= 0.5) {
            goto recovered;
        }
        break;
    weak:
        task->state_19 = 3;
        if (boss_music_m0462_layout == 1) {
            *task->menu_24 = music_queue_request_list(0, 9, 4, 0xD, 4, 0, 4, 1, 4, 2, 4, 3, 4, 4, 4, 5, 4, 6, 4, 7);
        } else {
            *task->menu_24 = music_queue_request_list(0, 3, 4, 8, 4, 4, 4, 5);
        }
        break;
    recovered:
        task->state_19 = 2;
        if (boss_music_m0462_layout == 1) {
            *task->menu_24 = music_queue_request_list(0, 9, 4, 0xD, 4, 0, 4, 1, 4, 2, 4, 3, 4, 4, 4, 5, 4, 6, 4, 7);
        } else {
            *task->menu_24 = music_queue_request_list(0, 5, 4, 9, 4, 0, 4, 1, 4, 2, 4, 3);
        }
        break;
    default:
        total_max = 0;
        total_hp = 0;
        for (i = 0; i < 4; i++) {
            member = ((u8 * *)&battle_members)[i];
            if (member != 0) {
                max = *(s32 *)(member + 0x18);
                hp = *(s32 *)(member + 0x14);
                if ((f32)hp / (f32)max < 0.25f) {
                    goto low;
                }
                total_max += max;
                total_hp += hp;
            }
        }
        if ((f32)total_hp / (f32)total_max < 0.4) {
            goto low;
        }
        price_total = 1;
        hp_total = 0;
        for (i = 4; i <= 11; i++) {
            item = battle_music_mood_characters[i];
            if (music_mood_counts(item)) {
                price_total += *(s32 *)(battle_enemy_config_lookup(item & 0xFF) + 0x24);
                if (battle_slot_is_able(i) != 0) {
                    hp_total += *(s32 *)(((u8 * *)&battle_members)[i] + 0x14);
                }
            }
        }
        if ((f32)hp_total / (f32)price_total < 0.5) {
            goto short_of_items;
        }
        break;
    low:
        task->state_19 = 3;
        if (boss_music_m0462_layout != 1) {
            *task->menu_24 = music_queue_request_list(0, 3, 4, 0xC, 4, 4, 4, 5);
        }
        break;
    short_of_items:
        task->state_19 = 4;
        if (boss_music_m0462_layout == 1) {
            *task->menu_24 = music_queue_request_list(0, 5, 4, 0xE, 4, 8, 4, 9, 4, 10, 4, 0xB);
        } else {
            *task->menu_24 = music_queue_request_list(0, 3, 4, 0xD, 4, 6, 4, 7);
        }
        break;
    case 0xFF:
        sound_request_stop_by_id(1);
        task->flags_18 |= 0x40;
        battle_helper_task = 0;
        break;
    }
}

/* --- 0x8007DE54: a small battle helper task --- */

/*
 * battle_helper_task_small: a small battle helper task.
 *
 * Game: state 0 allocates four bytes at +0x24 and goes on to state 1, which runs to completion as
 *   the decompiled source.
 * In: the task.
 * Out: none.
 * Side effects: allocates; writes the task.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void battle_helper_task_small(BattleHelperTaskSmallTask *task)
{
    switch (task->state_19) {
    case 0:
        task->handle_24 = arena_allocate_tracked(4);
        task->state_19 = 1;
    case 1:
        task->state_19 = 2;
        break;
    case 0xFF:
        sound_request_stop_by_id(1);
        task->flags_18 |= 0x40;
        battle_helper_task = 0;
        break;
    }
}

/* --- 0x8007DEE0: create a stage node object (kind 5 --- */

/*
 * Departure from the decomp: the input is the retail .std record (BattleStdRecord,
 * battle_resource.h; battle_record_dispatch_packed_key and battle_record_dispatch_key_pair dispatch it by key), so its data
 * word (+0x0C) is a guest address; the stage entry (battle_stage_state +0x28) keeps
 * retail 0x14 bytes, so its records word (+0x00) is a guest address and its count
 * is at +0x0C, and the stage records keep their retail 0x4C stride with the model
 * word (+0x00) a guest address. The object is a host battle object
 * (battle_object.h), allocated at sizeof(BattleObject) instead of retail 0x58, with
 * its node word (+0x00) a guest address and its work record the host pointer at
 * +0x50.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * When the data's stage record index (+0x00) is below the selected stage entry's
 * count, creates a kind 5 stage task (battle_task_kind_callback) whose object names node +0x02 of
 * that stage record's model tree (ninja_tree_nth_node_preorder), with an 8-byte work record
 * (scalars) with the data's state and value.
 */

void battle_stage_node_create_kind5(BattleStageNodeCreateKind5Task *task) {
    BattleStageNodeCreateKind5Command *command;
    BattleStageNodeCreateKind5State *state;
    BattleStageNodeCreateKind5Node *node;
    BattleStageNodeCreateKind5Payload *payload;

    state = &battle_stage_state;
    command = (BattleStageNodeCreateKind5Command *)HOST(task->command_0C);

    if (command->opcode_00 >= state->table_28[state->table_index_20].count) {
        return;
    }

    node = task_set_task(task_layer4, battle_task_kind_callback(5));
    arena_allocate_filled(&node->payload_24, sizeof(BattleObject), 0);
    payload = node->payload_24;
    payload->value_00 = GUEST(ninja_tree_nth_node_preorder(
        HOST(((BattleStageNodeCreateKind5Record *)HOST(state->table_28[state->table_index_20].records))[command->opcode_00]
            .value_00),
        (u16)command->index_02));
    arena_allocate_filled(&payload->inner_4C, 8, 0);
    payload->inner_4C->state_04 = command->state_04;
    payload->inner_4C->value_06 = command->value_06;
}

/* --- 0x8007DFC0: create a stage node object (kind 4 --- */

/*
 * Departure from the decomp: the input is the retail .std record (BattleStdRecord,
 * battle_resource.h; battle_record_dispatch_packed_key and battle_record_dispatch_key_pair dispatch it by key), so its data
 * word (+0x0C) is a guest address; the stage entry (battle_stage_state +0x28) keeps
 * retail 0x14 bytes, so its records word (+0x00) is a guest address and its count
 * is at +0x0C, and the stage records keep their retail 0x4C stride with the model
 * word (+0x00) a guest address. The object is a host battle object
 * (battle_object.h), allocated at sizeof(BattleObject) instead of retail 0x58, with
 * its node word (+0x00) a guest address and its work record the host pointer at
 * +0x50.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * When the data's stage record index (+0x00) is below the selected stage entry's
 * count, creates a kind 4 stage task (battle_task_kind_callback) whose object names node +0x02 of
 * that stage record's model tree (ninja_tree_nth_node_preorder), with a 0x4C-byte work record
 * (scalars) with the data's eight word pairs and state -1.
 */

void battle_stage_node_create_kind4(BattleStageNodeCreateKind5Task *task) {
    BattleStageNodeCreateKind4Command *command;
    BattleStageNodeCreateKind5State *state;
    BattleStageNodeCreateKind4Node *node;
    BattleStageNodeCreateKind4Payload *payload;
    BattleStageNodeCreateKind4Inner *inner;

    state = &battle_stage_state;
    command = (BattleStageNodeCreateKind4Command *)HOST(task->command_0C);

    if (command->opcode_00 >= state->table_28[state->table_index_20].count) {
        return;
    }

    node = task_set_task(task_layer4, battle_task_kind_callback(4));
    arena_allocate_filled(&node->payload_24, sizeof(BattleObject), 0);
    payload = node->payload_24;
    payload->value_00 = GUEST(ninja_tree_nth_node_preorder(
        HOST(((BattleStageNodeCreateKind5Record *)HOST(state->table_28[state->table_index_20].records))[command->opcode_00]
            .value_00),
        (u16)command->index_02));
    arena_allocate_filled(&payload->inner_4C, 0x4C, 0);
    inner = payload->inner_4C;
    inner->values_0C[0] = command->values_04[0];
    inner->values_0C[1] = command->values_04[1];
    inner->values_0C[2] = command->values_04[2];
    inner->values_0C[3] = command->values_04[3];
    inner->values_0C[4] = command->values_04[4];
    inner->values_0C[5] = command->values_04[5];
    inner->values_0C[6] = command->values_04[6];
    inner->values_0C[7] = command->values_04[7];
    payload->inner_4C->state_04 = -1;
}

/* --- 0x8007E118: start a stage's light list from a .std record --- */

/*
 * Departure from the decomp: the input is the retail .std record (BattleStdRecord, battle_resource.h;
 * battle_record_dispatch_packed_key and battle_record_dispatch_key_pair dispatch key 1 to it, as keys 0, 2 and 3 to battle_stage_load_entry_records,
 * battle_stage_node_create_kind4 and battle_stage_node_create_kind5), so its data word (+0x0C) is a guest address, read
 * through HOST(). The decomp's `void *` there read 8 bytes at host +0x10.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008; Decision 0010.
 *
 * Starts the light tasks of the record's light list (battle_stage_lights_start_list).
 */

void battle_stage_lights_start_from_record(PlayerTask *task) {
    battle_stage_lights_start_list(HOST(task->player_0C));
}

/* --- 0x8007E13C: load the selected stage entry's records from a .std record --- */

/*
 * Departure from the decomp: the input is the retail .std record (BattleStdRecord, battle_resource.h;
 * battle_record_dispatch_packed_key dispatches it by key), so its data word (+0x0C) is a guest address; the
 * stage entry (battle_stage_state +0x28) keeps retail 0x14 bytes, so its records and resource
 * node words (+0x00, +0x04) are guest addresses and its count is at +0x0C; the stage
 * records keep their retail 0x4C stride, so the node word each gets (+0x10) is a guest
 * address. The node is the host BattleResourceNode, its model file at host +0x08.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008; Decision 0010.
 *
 * Sets the selected entry's count from the first word of its node's model file,
 * allocates count 0x4C-byte records, and for each copies the source record, gives it the
 * entry's node at +0x10 and creates its stage object (battle_stage_object_create_for_record).
 */

void battle_stage_load_entry_records(SlotStateInput *header) {
    int i;
    SlotStateInput *records;
    BattleStageLoadEntryRecordsDescriptor *descriptor;

    (*(BattleStageState *)&battle_stage_state).entries[(*(BattleStageState *)&battle_stage_state).selected].count =
        ((BattleStageLoadEntryRecordsDescriptor *)HOST((*(BattleStageState *)&battle_stage_state).entries[(*(BattleStageState *)&battle_stage_state).selected].resource))->values_08[0];
    (*(BattleStageState *)&battle_stage_state).entries[(*(BattleStageState *)&battle_stage_state).selected].records =
        GUEST(arena_allocate_tracked((*(BattleStageState *)&battle_stage_state).entries[(*(BattleStageState *)&battle_stage_state).selected].count * 0x4C));
    header = (SlotStateInput *)HOST(header->records);

    for (i = 0; i < (*(BattleStageState *)&battle_stage_state).entries[(*(BattleStageState *)&battle_stage_state).selected].count; i++) {
        ((SlotStateInput *)HOST((*(BattleStageState *)&battle_stage_state).entries[(*(BattleStageState *)&battle_stage_state).selected].records))[i] =
            ((SlotStateInput *)header)[i];
        descriptor = (BattleStageLoadEntryRecordsDescriptor *)HOST((*(BattleStageState *)&battle_stage_state).entries[(*(BattleStageState *)&battle_stage_state).selected].resource);
        records = (SlotStateInput *)HOST((*(BattleStageState *)&battle_stage_state).entries[(*(BattleStageState *)&battle_stage_state).selected].records);
        records[i].field_10 = GUEST(descriptor);
        battle_stage_object_create_for_record((u8)i, records, descriptor);
    }
}
