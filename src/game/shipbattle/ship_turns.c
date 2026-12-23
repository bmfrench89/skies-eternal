/*
 * ship_turns: the menu panel's numbers and names, scoring, and the bulk of a ship battle's turn..
 */

#include "guest.h"
#include "enemy_ship.h"
#include "task.h"
#include "ship_table.h"
#include "crew_entry.h"
#include "ship_route.h"
#include "pad_record.h"
#include "magic_record.h"
#include "item_record.h"
#include "crew_record.h"
#include "character_record.h"
#include "game_progress.h"
#include "field_script_state.h"
#include "field_actor.h"

extern const char *skies_language_string(const char *us);

extern const char *skies_language_text_at(unsigned int address, const char *us);

/* skies: --battle-buttons (src/features/controls/battle_buttons.c) */
extern int skies_battle_buttons(void);
extern int skies_battle_buttons_ship_command(int ready, unsigned int *pressed, unsigned int *repeat);
extern int skies_battle_buttons_ship_gear(int command);
extern float skies_ship_panel_lift;
extern void skies_battle_buttons_extras(int back, int colour);
extern int skies_battle_buttons_round(unsigned int *pressed, int turn, unsigned int open);
extern void skies_battle_buttons_rounds(int member, int first, int last, int turn, unsigned int open);

typedef unsigned char u8;
typedef unsigned int u32;
typedef int s32;
typedef float f32;
typedef signed char s8;
typedef unsigned short u16;
typedef signed short s16;

typedef struct ShipMenuPanelDrawStateIconsArg {
    void *list;
    f32 field04;
    f32 field08;
    u32 flags;
    u32 mode;
    f32 field14;
    f32 field18;
} ShipMenuPanelDrawStateIconsArg;

typedef struct ShipMenuPanelDrawStateIconsObject {
    u8 pad00[0x14];
    f32 field14;
    f32 field18;
} ShipMenuPanelDrawStateIconsObject;

typedef struct ShipMenuPanelDrawNumbersPayload {
    u8 pad00[4];
    s8 field04;
    u8 pad05[3];
    s32 field08;
    s32 field0C;
    s32 field10;
    s32 field14;
    GuestPtr field18; /* the party stats record */
} ShipMenuPanelDrawNumbersPayload;

typedef struct ShipMenuPanelDrawNumbersState {
    u8 pad00[0x24];
    ShipMenuPanelDrawNumbersPayload *field24;
} ShipMenuPanelDrawNumbersState;

typedef struct ShipMenuPanelDrawNumbersArg {
    signed short x;
    signed short y;
    s32 value;
    f32 scale;
    f32 zero;
    s32 color;
} ShipMenuPanelDrawNumbersArg;

typedef struct ShipResultsPanelDrawChild {
    u8 pad00[4];
    f32 base_04;
    u8 pad08[4];
    f32 height_0C;
    u8 pad10[4];
    u32 color_14;
} ShipResultsPanelDrawChild;

typedef struct ShipResultsPanelDrawObject {
    u8 pad00[4];
    GuestPtr child_04; /* ShipResultsPanelDrawChild[] */
} ShipResultsPanelDrawObject;

typedef struct ShipResultsPanelDrawRecord {
    GuestPtr object;
} ShipResultsPanelDrawRecord;

typedef struct ShipResultsPanelDrawProgress {
    u8 pad00[0x10];
    s32 current_10;
    s32 total_14;
} ShipResultsPanelDrawProgress;

typedef struct ShipResultsPanelDrawState {
    u8 pad00[0x24];
    ShipResultsPanelDrawProgress *progress_24;
    ShipResultsPanelDrawRecord *records_28;
} ShipResultsPanelDrawState;

typedef struct DigitModel {
    u8 pad_00[0x14];
    u32 color_14;
} DigitModel;

typedef struct DigitSprite {
    u8 pad_00[4];
    GuestPtr model_04; /* DigitModel[] */
    u8 pad_08[0x0C];
    f32 x_14;
    f32 y_18;
} DigitSprite;

typedef struct NumberDisplay {
    s16 x_00;
    s16 y_02;
    s32 value_04;
    f32 field_08;
    f32 field_0C;
    u32 color_10;
} NumberDisplay;

typedef struct SpriteDraw {
    DigitSprite *sprite_00;
    f32 field_04;
    f32 field_08;
    u32 flags_0C;
    u32 mode_10;
    f32 field_14;
    f32 field_18;
} SpriteDraw;

typedef struct ShipSummaryRestoreListsCell {
    s16 value_00;
    u8 flag_02;
    u8 pad_03;
} ShipSummaryRestoreListsCell;

typedef struct ShipSummaryRestoreListsSource {
    u8 pad_00[0x0E];
    ShipSummaryRestoreListsCell grid_0E[10][8];
    ShipSummaryRestoreListsCell extra_14E[5][6];
} ShipSummaryRestoreListsSource;

typedef struct ShipSummaryRestoreListsState {
    u8 pad_00[0x3EC];
    ShipSummaryRestoreListsCell grid_3EC[10][8];
    u8 pad_52C[0x66C - 0x52C];
    ShipSummaryRestoreListsCell extra_66C[5][6];
} ShipSummaryRestoreListsState;

typedef struct ShipSummaryRestoreListsGame {
    u8 pad_00[0x328];
    ShipSummaryRestoreListsState state_328;
} ShipSummaryRestoreListsGame;

typedef struct ShipSummaryWriteBackPartySlot {
    char pad_00[0x0B];
    s8 kind_0B;
    char pad_0C[0x02];
    u8 value_0E;
    char pad_0F[0x0D];
} ShipSummaryWriteBackPartySlot;

typedef struct ShipSummaryWriteBackPartyState {
    char pad_00[0x1C6];
    ShipSummaryWriteBackPartySlot slots_1C6[4];
    char pad_236[0x02];
    s32 field_238;
    char pad_23C[0x14];
    s32 value_250;
} ShipSummaryWriteBackPartyState;

typedef struct ShipRecordInitFromTemplatePart {
    u8 raw_00[0x12];
    s16 level_12;
    s8 kind_14;
    s8 slot_15;
    s16 hp_16;
    s16 mp_18;
    s16 attack_1A;
    s16 defense_1C;
    s8 flag_1E;
    s8 flag_1F;
    s8 flag_20;
    u8 pad_21;
} ShipRecordInitFromTemplatePart;

typedef struct ShipRecordInitFromTemplateCard {
    u8 raw_00[0x11];
    s8 id_11;
    u8 pad_12[2];
    s32 max_hp_14;
    s32 current_hp_18;
    s16 mp_1C;
    s16 mpBonus_1E;
    s16 attack_20;
    s16 attackBonus_22;
    s16 defense_24;
    s16 defenseBonus_26;
    s16 stat_28;
    s16 stat_2A;
    s16 stat_2C;
    s16 stat_2E;
    s16 stat_30;
    s16 stat_32;
    s16 bonus_34[6];
    s16 speed_40;
    s16 speedBonus_42;
    s16 luck_44;
    s16 luckBonus_46;
    s16 will_48;
    s16 extra_4A[7];
    s32 exp_58;
    s32 next_5C;
    ShipRecordInitFromTemplatePart parts_60[5];
} ShipRecordInitFromTemplateCard;

typedef struct ShipRecordInitFromTemplateTable {
    const u8 *entries_00[4];
} ShipRecordInitFromTemplateTable;

typedef struct ShipDescriptorInitDestination {
    u8 text[0x11];
    s16 status;
    s8 result_a;
    s8 result_b;
    s16 value_a;
    s16 value_b;
    s16 value_c;
    s16 value_d;
    u8 value_e;
    u8 value_f;
    u8 value_g;
} ShipDescriptorInitDestination;

typedef struct ShipWeaponInfoFillInfo {
    char name_00[0x11];
    char pad_11[0x01];
    s16 id_12;
    u8 kind_14;
    u8 rank_15;
    s16 attack_16;
    s16 attack_bonus_18;
    s16 hit_1A;
    s16 hit_bonus_1C;
    s8 range_1E;
    s8 cost_1F;
    s8 flag_20;
} ShipWeaponInfoFillInfo;

typedef struct ShipWeaponInfoFillEquipment {
    char name_00[0x11];
    s8 mask_11;
    s8 kind_12;
    s8 rank_13;
    s16 value_14;
    s16 value_16;
    s8 range_18;
    s8 cost_19;
    u8 bonus_1A[4];
    u8 pad_1E[6];
} ShipWeaponInfoFillEquipment;

typedef struct ShipWeaponInfoFillMember {
    char pad_00[0x18];
    s16 ids_18[5];
} ShipWeaponInfoFillMember;

typedef struct ShipPartyShipInitFromConfigPart {
    u8 raw_00[0x22];
} ShipPartyShipInitFromConfigPart;

typedef struct ShipPartyShipInitFromConfigCard {
    u8 raw_00[0x11];
    s8 id_11;
    u8 pad_12[2];
    s32 hp_14;
    s32 hpMax_18;
    s16 mp_1C;
    s16 mpBonus_1E;
    s16 attack_20;
    s16 attackBonus_22;
    s16 defense_24;
    s16 defenseBonus_26;
    s16 stat_28[6];
    s16 bonus_34[6];
    s16 speed_40;
    s16 speedBonus_42;
    s16 luck_44;
    s16 luckBonus_46;
    s16 extra_48[8];
    u32 flags_58;
    s32 next_5C;
    ShipPartyShipInitFromConfigPart parts_60[5];
} ShipPartyShipInitFromConfigCard;

typedef struct ShipSummarySnapshotSummary {
    s8 head_00[4];
    s16 level_04;
    s16 hp_06;
    s16 mp_08;
    s16 zero_0A;
    s16 mpMax_0C;
    ShipSummaryRestoreListsCell grid_0E[10][8];
    ShipSummaryRestoreListsCell extra_14E[5][6];
} ShipSummarySnapshotSummary;

typedef struct ShipSummarySnapshotState {
    u8 head_00[4];
    u8 pad_04[0x1C];
    s16 level_20;
    u8 pad_22[0x3EC - 0x22];
    ShipSummaryRestoreListsCell grid_3EC[10][8];
    u8 pad_52C[0x66C - 0x52C];
    ShipSummaryRestoreListsCell extra_66C[5][6];
} ShipSummarySnapshotState;

typedef struct ShipSummarySnapshotGame {
    u8 pad_00[0x328];
    ShipSummarySnapshotState state_328;
    u8 pad_A0C[0x1568 - 0x328 - sizeof(ShipSummarySnapshotState)];
    s8 party_1568[0x138];
} ShipSummarySnapshotGame;

typedef struct ShipSummarySnapshotConfig {
    u8 pad_00[0x2D0];
    s16 hpBase_2D0;
    s16 mpBase_2D2;
} ShipSummarySnapshotConfig;

typedef struct ShipSummaryMemberCopyOutput {
    u8 pad_00[0x0B];
    s8 record_index;
    u8 fields_0C[0x0C];
    s16 value_18;
    s16 value_1A;
} ShipSummaryMemberCopyOutput;

typedef struct ShipSummaryRefreshRecordsSelection {
    s32 value;
    void *config;
} ShipSummaryRefreshRecordsSelection;

typedef struct ShipResourceTransferTaskState {
    u8 pad0[0x19];
    u8 state;
    u8 pad1[2];
    u8 timer;
    u8 pad2[7];
    void *slot_a;
    void *slot_b;
} ShipResourceTransferTaskState;

typedef struct ShipResourceTransferTaskCallState {
    void *slot;
    s32 doubled_count;
} ShipResourceTransferTaskCallState;

typedef struct PartyEntry { s16 kind; s16 value; } PartyEntry;

typedef struct ShipChoiceGridSetSlotAndRowCommand {
    s8 row;
    s8 column;
    s8 slot;
    s8 value;
    s8 row_value;
} ShipChoiceGridSetSlotAndRowCommand;

typedef struct ShipTargetCursorMoveState {
    u8 pad_00[2];
    s8 mode;
    u8 pad_03[1];
    s8 row;
    u8 pad_05[3];
    s8 current;
    s8 next;
} ShipTargetCursorMoveState;

typedef struct ShipTargetCursorMoveVariantMenu {
    s8 pad_00[2];
    s8 column_02;
    s8 pad_03;
    s8 kind_04;
    s8 pad_05[3];
    s8 cursor_08;
    s8 last_09;
} ShipTargetCursorMoveVariantMenu;

typedef struct ShipOptionMenuNavigateRecord {
    u8 pad_00[0x0C];
    u32 buttons_0C;
    u8 pad_10[0x14];
} ShipOptionMenuNavigateRecord;

typedef struct ShipOptionMenuNavigateMenu {
    u8 pad_00[6];
    s8 page_06;
    s8 cursor_07;
    u8 pad_08[2];
    u8 flag_0A;
    u8 pad_0B[5];
    s8 slots_10[6];
    s16 value_16;
} ShipOptionMenuNavigateMenu;

typedef struct ShipOptionMenuNavigateQuery {
    u8 *state;
    s32 enabled;
} ShipOptionMenuNavigateQuery;

typedef struct ShipCommandMenuOptionMenuState {
    u8 pad_00;
    s8 state;
    s8 player;
    u8 pad_03[3];
    s8 page;
    s8 selection;
    s8 opponent;
    u8 pad_09;
    u8 active;
    u8 pad_0B[5];
    s8 values[6];
    s16 amount;
    s16 costs[4];
} ShipCommandMenuOptionMenuState;

typedef struct ShipCommandMenuOptionAvailability {
    u8 pad_00[0x58];
    u32 mask;
} ShipCommandMenuOptionAvailability;

typedef struct ShipCommandMenuOptionSelectionRequest {
    s8 value;
    s8 player;
    s8 mode;
    s8 first;
    s8 second;
} ShipCommandMenuOptionSelectionRequest;

typedef struct ShipCommandMenuPickSlotKind6Menu {
    u8 pad_00;
    s8 state_01;
    s8 column_02;
    u8 pad_03[5];
    s8 selected_08;
    u8 pad_09;
    s8 flag_0A;
} ShipCommandMenuPickSlotKind6Menu;

typedef struct ShipPartyGridCursorStepInput {
    u32 current_00;
    u32 previous_04;
    u32 pressed_08;
    u32 repeat_0C;
    u8 pad_10[0x14];
} ShipPartyGridCursorStepInput;

typedef struct ShipPartyGridCursorStepCursor {
    u8 pad_00[2];
    s8 member_02;
    u8 pad_03[2];
    s8 column_05;
    u8 pad_06;
    s8 row_07;
    u8 pad_08[2];
    u8 dirty_0A;
    u8 pad_0B[5];
    s8 slots_10[6];
    s16 value_16;
} ShipPartyGridCursorStepCursor;

typedef struct {
    char pad[2];
    s16 value;
} ShipSkillCompareCostUnk;

typedef struct ShipSkillCollectLearnedSortedEntry {
    u8 index_00;
    u8 pad_01;
    s16 value_02;
} ShipSkillCollectLearnedSortedEntry;

typedef struct ShipSkillMenuBuildRowsSlot {
    s16 id;
    s8 count;
    u8 pad_3;
} ShipSkillMenuBuildRowsSlot;

typedef struct SkillMenu {
    u8 pad_00;
    s8 state_01;
    s8 player_02;
    u8 pad_03[2];
    s8 page_05;
    u8 pad_06;
    s8 selection_07;
    s8 target_08;
    u8 pad_09;
    u8 active_0A;
    u8 pad_0B[5];
    s8 skills_10[6];
    s16 points_16;
    s16 costs_18[4];
} SkillMenu;

typedef struct Item {
    s16 id;
    s8 count;
    u8 other;
} Item;

typedef struct {
    u8 pad;
    u8 value;
} ShipCommandPageEnter4Unk;

typedef struct Payload {
    u8 unknown_00;
    s8 state, column;
    u8 unknown_03;
    s8 slot;
    u8 unknown_05[3];
    s8 selected, last;
    u8 active;
    u8 unknown_0B[11];
    s16 total;
    s16 costs[4];
} Payload;

typedef struct SelectionKind { s16 kind, unknown; } SelectionKind;

typedef struct ShipPartyMemberShowNameMember {
    char pad_00[0x04];
    s8 slot_04;
} ShipPartyMemberShowNameMember;

typedef struct ShipPartyMemberShowNameRow {
    char pad_00[0x12];
    s16 id_12;
    char pad_14[0x0E];
} ShipPartyMemberShowNameRow;

typedef struct ShipMenuFillMemberListsMember {
    u8 pad_00[0x14];
    s8 kind_14;
    u8 pad_15[0x0A];
    s8 level_1F;
    s8 bonus_20;
    u8 pad_21;
} ShipMenuFillMemberListsMember;

typedef struct ShipMenuFillMemberListsRoster {
    u8 pad_00[0x11];
    s8 rank_11;
    u8 pad_12[0x4E];
    ShipMenuFillMemberListsMember members_60[5];
} ShipMenuFillMemberListsRoster;

typedef struct ShipMenuFillMemberListsParty {
    s8 order_000[4];
    u8 pad_004[0x234];
    ShipMenuFillMemberListsRoster roster_238;
} ShipMenuFillMemberListsParty;

typedef struct ShipMenuFillMemberListsRecord {
    s16 state_00;
    u8 pad_02[2];
} ShipMenuFillMemberListsRecord;

typedef struct Menu {
    u8 pad_00;
    s8 state_01;
    s8 column_02;
    u8 pad_03;
    s8 slot_04;
    u8 pad_05[3];
    s8 first_08;
    s8 last_09;
    s8 help_0A;
    u8 pad_0B[0x0B];
    s16 points_16;
    s16 spent_18[4];
} Menu;

typedef struct ShipCommandMenuSpecialMoveInput {
    u32 currentButtons;
    u32 previousButtons;
    u32 pressedButtons;
    u32 directionFlags;
    u32 releasedButtons;
    u32 analogX;
    u32 analogY;
    u32 triggerLeft;
    u32 triggerRight;
} ShipCommandMenuSpecialMoveInput;

typedef struct ShipCommandMenuPickSlotKind3Menu {
    u8 pad_00;
    s8 state_01;
    s8 column_02;
    u8 pad_03[5];
    s8 selected_08;
    u8 pad_09;
    s8 flag_0A;
    u8 pad_0B[0xB];
    s16 sound_16;
} ShipCommandMenuPickSlotKind3Menu;

typedef struct ShipItemMenuCursorStepMenu {
    u8 pad_00[5];
    s8 mode_05;
    s8 page_06;
    s8 cursor_07;
    u8 pad_08[2];
    s8 flag_0A;
    u8 pad_0B[5];
    s8 slots_10[6];
} ShipItemMenuCursorStepMenu;

typedef struct ShipCommandMenuItemMenu {
    u8 pad_00;
    s8 state_01;
    s8 column_02;
    u8 pad_03[2];
    s8 mode_05;
    s8 page_06;
    s8 cursor_07;
    s8 selected_08;
    u8 pad_09;
    s8 flag_0A;
    u8 pad_0B[5];
    s8 slots_10[6];
} ShipCommandMenuItemMenu;

typedef struct {
    char pad;
    s8 value;
} ShipCommandPageUpdate0Unk;

typedef struct Command {s8 row,column,slot;s8 value,row_value;} Command;

typedef struct ShipCommandRecordsDecodeRecord {
    s16 type;
    s16 value;
} ShipCommandRecordsDecodeRecord;

typedef struct ShipPartyColumnOpenPageMenu {
    u8 pad_00[2];
    s8 column_02;
    u8 pad_03[0x13];
    s16 sound_16;
} ShipPartyColumnOpenPageMenu;

typedef struct ShipPartyColumnOpenPageItems {
    s32 first;
    s32 second;
    s32 third;
} ShipPartyColumnOpenPageItems;

typedef struct ShipCommandListCursorStepState {
    u8 pad_00[2];
    s8 member_02; /* skies: named for --battle-buttons */
    s8 selection_03;
    u8 pad_04[7];
    s8 moving_0B;
} ShipCommandListCursorStepState;

typedef struct ShipCommandColumnCountdownStepState {
    u8 pad_00[2];
    s8 count_02;
} ShipCommandColumnCountdownStepState;

typedef struct ShipCommandEntryMenuTask {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 state_19;
    u8 pad_1a[0x0A];
    void *list_24;
    void *entry_28;
} ShipCommandEntryMenuTask;

/*
 * The ship battle's menu record ship_battle_menu (0x20 bytes, .bss, retail layout): the
 * command entry menu's state byte, the member being entered and the command chosen, six
 * page bytes, the message flag, the list task's guest address and the spirit points left
 * (ship_command_entry_menu; ship_party_menu_drop_list_task clears the task,
 * ship_menu_record_reset zeroes the record).
 */
typedef struct ShipBattleMenu {
    s8 state;
    u8 pad_01;
    s8 member;
    s8 command;
    s8 page_04;
    s8 page_05;
    s8 page_06;
    s8 page_07;
    s8 page_08;
    s8 page_09;
    s8 message;
    s8 flag_0b;
    GuestPtr task;
    u8 pad_10[6];
    s16 points;
    s16 value_18;
    s16 value_1a;
    s16 value_1c;
    s16 value_1e;
} ShipBattleMenu;

typedef struct ShipCommandEntryMenuFlags {
    u8 pad_00[0x84];
    u32 flags_84;
    u8 pad_88[0x74];
    u32 flags_fc;
} ShipCommandEntryMenuFlags;


typedef struct PartyRowTask {
    u8 pad0[0x19];
    u8 state;
    u8 pad1[2];
    u8 timer;
    u8 pad2[7];
    PartyEntry *slot_a;
    PartyEntry *slot_b;
} PartyRowTask;

typedef struct ShipPartyMenuCloseHandle {
    s32 state_00;
} ShipPartyMenuCloseHandle;

typedef struct ShipEnemyCannonShotRecordEntry {
    u8 pad_00[0x2C];
    s16 state_2C;
    u8 pad_2E[0x10];
} ShipEnemyCannonShotRecordEntry;

typedef struct ShipEnemyFillPlayRecordResult {
    s16 kind_00;
    s16 owner_02;
    s16 skill_04;
    s16 target_06;
} ShipEnemyFillPlayRecordResult;

typedef struct ShipPartyPlayCardEntry {
    u8 pad_000[0x126];
    s16 value_126;
} ShipPartyPlayCardEntry;

typedef struct ShipPartyPlayCardResult {
    u8 pad_00[7];
    s8 state_07;
} ShipPartyPlayCardResult;

typedef struct ShipPartyPlayCardTarget {
    u8 pad_00[0x5C];
    u32 flags_5C;
} ShipPartyPlayCardTarget;

typedef struct ShipPartyPlayCardSlot {
    s16 id_00;
    s8 count_02;
    u8 pad_03;
} ShipPartyPlayCardSlot;

typedef struct ShipPartyPlayCardParty {
    u8 pad_000[6];
    s16 value_06;
    s16 value_08;
    u8 pad_00A[4];
    ShipPartyPlayCardSlot items_00E[0x50];
    ShipPartyPlayCardSlot spells_14E[0x1E];
    u8 pad_1C6[0x0E];
    struct {
        u8 count_00;
        u8 pad_01[0x1B];
    } uses_1D4[1];
} ShipPartyPlayCardParty;

typedef struct ShipPartyPlayCardSpell {
    u8 pad_00[0x12];
    u8 kind_12;
    u8 pad_13;
    s8 chance_14;
    u8 pad_15[0x0F];
} ShipPartyPlayCardSpell;

typedef struct ShipPartyPlayCardClass {
    u8 pad_00[6];
    s16 bonus_06;
    u8 pad_08[0x70];
} ShipPartyPlayCardClass;

typedef struct ShipApplySlotScoreGauge {
    u8 pad_00[0x14];
    s32 max_14;
    s32 current_18;
} ShipApplySlotScoreGauge;

typedef struct ShipApplySlotScoreParty {
    u8 pad_00[6];
    s16 max_06;
    s16 current_08;
} ShipApplySlotScoreParty;

typedef struct ShipDealNextCardSeed {
    s8 kind_00;
    s8 slot_01;
    s8 index_02;
    s8 id_03;
    s8 last_04;
} ShipDealNextCardSeed;

typedef struct ShipDealNextCardSeedTable {
    u8 pad_00[0x14];
    ShipDealNextCardSeed seeds_14[4];
} ShipDealNextCardSeedTable;

typedef struct ShipDealNextCardSlotTable {
    u8 pad_000[0x328];
    u8 values_328[0x16A0 - 0x328];
} ShipDealNextCardSlotTable;

typedef struct ShipDealNextCardUnit {
    u8 type_00;
    u8 kind_01;
    u8 pad_02[0x20];
} ShipDealNextCardUnit;

typedef struct ShipDealNextCardGauge {
    u8 pad_00[0x74];
    ShipDealNextCardUnit units_74[5];
} ShipDealNextCardGauge;

typedef struct ShipDealNextCardParty {
    u8 pad_000[0x0E];
    ShipPartyPlayCardSlot items_00E[0x50];
    ShipPartyPlayCardSlot spells_14E[0x1E];
} ShipDealNextCardParty;

typedef struct ShipDealNextCardSpell {
    u8 pad_00[0x12];
    u8 cost_12;
    u8 pad_13[0x0B];
    u8 kind_1E;
    u8 pad_1F[5];
} ShipDealNextCardSpell;

typedef struct ShipBattleEndRoundEntry {
    s16 value_00;
    u8 pad_02[2];
    s16 extra_04;
    u8 pad_06[0x22 - 6];
} ShipBattleEndRoundEntry;

typedef struct ShipBattleEndRoundGauge {
    u8 pad_00[0x1C];
    s16 attack_1C;
    u8 pad_1E[2];
    s16 defense_20;
    u8 pad_22[0x1E];
    s16 speed_40;
    u8 pad_42[0x34];
    ShipBattleEndRoundEntry entries_76[5];
} ShipBattleEndRoundGauge;

typedef struct ShipBattleEndRoundParty {
    u8 pad_00[6];
    s16 max_06;
    s16 current_08;
    u8 pad_0A[2];
    s16 gain_0C;
} ShipBattleEndRoundParty;

typedef struct ShipTimedEffectsStepState {
    unsigned char pad_00[0x1C];
    s16 value_1C;
    s16 delta_1E;
    s16 value_20;
    s16 delta_22;
    s16 value_24;
    s16 delta_26;
    unsigned char pad_28[0x18];
    s16 value_40;
    s16 delta_42;
    unsigned char pad_44[0x0C];
    s16 timer_50;
    s16 timer_52;
    s16 timer_54;
    s16 timer_56;
    unsigned char pad_58[0x1E];
    s16 value_76;
    s16 delta_78;
    s16 value_7A;
    s16 delta_7C;
    unsigned char pad_7E[0x1A];
    s16 value_98;
    s16 delta_9A;
    s16 value_9C;
    s16 delta_9E;
    unsigned char pad_A0[0x1A];
    s16 value_BA;
    s16 delta_BC;
    s16 value_BE;
    s16 delta_C0;
    unsigned char pad_C2[0x1A];
    s16 value_DC;
    s16 delta_DE;
    s16 value_E0;
    s16 delta_E2;
    unsigned char pad_E4[0x1A];
    s16 value_FE;
    s16 delta_100;
    s16 value_102;
    s16 delta_104;
} ShipTimedEffectsStepState;

typedef struct RewardItem {
    s16 id;
    s8 count;
    u8 pad_03;
} RewardItem;

typedef struct RewardMember {
    s8 id;
    u8 active;
    u8 pad_02;
    u8 level;
    s32 experience;
    s32 reference;
    u8 pad_0C[0x20];
    s16 stats[9];
    u8 pad_3E[6];
} RewardMember;

typedef struct RewardResult {
    s32 experience;
    s32 unused;
    s32 money;
    RewardItem items[3];
    s16 mode;
    u8 pad_1A[2];
    void *experience_table;
    RewardMember members[4];
} RewardResult;

typedef struct Values {
    u8 pad[6];
    s16 total, spent;
} Values;

typedef struct ShipAiEvaluateRuleRule {
    s16 kind_00;
    s16 value_02;
    s16 pass_04[4];
    s16 fail_0C[4];
} ShipAiEvaluateRuleRule;

typedef struct ShipAiEvaluateRuleStats {
    u8 pad_00[8];
    s16 level_08;
} ShipAiEvaluateRuleStats;

typedef struct ShipStatusCounterPositiveRecord {
    u8 pad_00[0x50];
    s16 field_50;
    s16 field_52;
    s16 field_54;
    s16 field_56;
} ShipStatusCounterPositiveRecord;

typedef struct Value {
    char pad_00[0x24];
    s16 value_24;
} Value;

typedef struct ShipRollCardMissStats {
    u8 pad_00[0x40];
    s16 defense_40;
} ShipRollCardMissStats;

typedef struct ShipCardEffectAccumulateDamageEffect {
    u8 pad_00[0x1C];
    s16 power_1C;
    s8 category_1E;
    s8 magic_1F;
    u8 pad_20[4];
} ShipCardEffectAccumulateDamageEffect;

typedef struct ShipCardEffectAccumulateDamageSkill {
    s16 power_00;
    u8 pad_02[7];
    s8 cost_09;
    u8 pad_0A[0x18];
} ShipCardEffectAccumulateDamageSkill;

typedef struct ShipCardEffectAccumulateDamageStats {
    u8 pad_00[0x1C];
    s16 defense_1C;
    u8 pad_1E[2];
    s16 spirit_20;
    u8 pad_22[0x22];
    s16 power_44;
    u8 pad_46[0x30];
    ShipCardEffectAccumulateDamageSkill skills_76[5];
} ShipCardEffectAccumulateDamageStats;

typedef struct ShipCardEffectAccumulateDamageMember {
    u8 pad_00[0x48];
    s16 attack_bonus_48;
    s16 magic_bonus_4A;
    s16 defense_bonus_4C;
    u8 pad_4E[0x2A];
} ShipCardEffectAccumulateDamageMember;

typedef struct CategoryStats { u8 pad00[0x28]; s16 modifiers[6]; } CategoryStats;

typedef struct ShipCardApplyStatSide {
    char pad_00[0x56];
    s16 stat_56;
} ShipCardApplyStatSide;

typedef struct ShipCardApplyStatAction {
    s8 kind_00;
    s8 target_01;
    char pad_02[0x05];
    s8 state_07;
    s16 id_08;
} ShipCardApplyStatAction;

typedef struct ShipCardApplyStatSkill {
    char pad_00[0x13];
    s8 level_13;
    char pad_14[0x10];
} ShipCardApplyStatSkill;

typedef struct ShipCardApplySpiritCostPlayer {
    u8 pad_00[0x1C];
    s16 hp_1C;
    s16 hpBoost_1E;
    u8 pad_20[0x30];
    s16 spirit_50;
    u8 pad_52[2];
    s16 lock_54;
    u8 pad_56[0x20];
    s16 attack_76;
    s16 attackBoost_78;
    u8 pad_7A[0x1E];
    s16 defense_98;
    s16 defenseBoost_9A;
    u8 pad_9C[0x1E];
    s16 magic_BA;
    s16 magicBoost_BC;
    u8 pad_BE[0x1E];
    s16 speed_DC;
    s16 speedBoost_DE;
    u8 pad_E0[0x1E];
    s16 luck_FE;
    s16 luckBoost_100;
} ShipCardApplySpiritCostPlayer;

typedef struct ShipCardApplyPoolDoublingCard {
    s8 kind_00;
    s8 side_01;
    u8 pad_02[5];
    u8 playable_07;
    s16 id_08;
} ShipCardApplyPoolDoublingCard;

typedef struct ShipCardApplyPoolDoublingPlayer {
    u8 pad_00[0x24];
    s16 pool_24;
    s16 reserve_26;
    u8 pad_28[0x2A];
    s16 last_52;
    s16 blocked_54;
} ShipCardApplyPoolDoublingPlayer;

typedef struct ShipCardApplyPoolDoublingSpell {
    u8 pad_00[0x13];
    s8 cost_13;
    u8 pad_14[0x10];
} ShipCardApplyPoolDoublingSpell;

typedef struct ShipCardApplyWeakeningValues {
    u8 pad_00[0x1C];
    s16 value_1C;
    s16 delta_1E;
    s16 value_20;
    s16 delta_22;
    u8 pad_24[0x1C];
    s16 value_40;
    s16 delta_42;
    u8 pad_44[0x0C];
    s16 timer_50;
    s16 timer_52;
    s16 timer_54;
    u8 pad_56[0x20];
    s16 value_76;
    s16 delta_78;
    s16 value_7A;
    s16 delta_7C;
    u8 pad_7E[0x1A];
    s16 value_98;
    s16 delta_9A;
    s16 value_9C;
    s16 delta_9E;
    u8 pad_A0[0x1A];
    s16 value_BA;
    s16 delta_BC;
    s16 value_BE;
    s16 delta_C0;
    u8 pad_C2[0x1A];
    s16 value_DC;
    s16 delta_DE;
    s16 value_E0;
    s16 delta_E2;
    u8 pad_E4[0x1A];
    s16 value_FE;
    s16 delta_100;
    s16 value_102;
    s16 delta_104;
} ShipCardApplyWeakeningValues;

typedef struct ShipCardScoreClashSide {
    char pad_00[0x24];
    s16 strength_24;
} ShipCardScoreClashSide;

typedef struct RouteWarpMenuState {
    s32 previous_route_id_00;
    s32 route_id_04;
    s8 route_letter_08;
} RouteWarpMenuState;

typedef struct ModeStateArray {
    unsigned char pad_00[0x18];
    s32 mode6_state_18;
} ModeStateArray;

typedef CrewEntry ShipViewFiguresFound;

typedef struct {
    char pad_0[0x8];
    int value;
} ShipSceneControllerClearFlagChild;

typedef struct {
    char pad_0[0x24];
    ShipSceneControllerClearFlagChild *child;
} ShipSceneControllerClearFlagState;

typedef struct ShipPartyMenuEnterOnceState {
    char pad_000[0x102];
    unsigned char flag_102;
} ShipPartyMenuEnterOnceState;

typedef struct ShipSceneBindCameraPathShipsPath {
    char pad_000[0x24];
    char name[1];
} ShipSceneBindCameraPathShipsPath;

typedef struct ShipSceneBindCameraPathShipsShipData {
    char pad_000[0xE8];
    GuestPtr motion;
    char pad_0EC[0xDC];
    GuestPtr path;
} ShipSceneBindCameraPathShipsShipData;

typedef struct ShipSceneBindCameraPathShipsShip {
    char pad_000[0x24];
    ShipSceneBindCameraPathShipsShipData *data;
} ShipSceneBindCameraPathShipsShip;

typedef struct ShipSceneBindCameraPathShipsStateInner {
    GuestPtr ship_a;
    GuestPtr ship_b;
} ShipSceneBindCameraPathShipsStateInner;

typedef struct ShipSceneBindCameraPathShipsState {
    char pad_000[0x24];
    ShipSceneBindCameraPathShipsStateInner *inner;
} ShipSceneBindCameraPathShipsState;

typedef struct ShipLinkToRouteAux {
    char pad_000[0x84];
    GuestPtr linked_ship;
} ShipLinkToRouteAux;

typedef struct ShipLinkToRouteShipData {
    char pad_000[0xE8];
    GuestPtr motion;
    char pad_0EC[0xF8];
    GuestPtr aux;
} ShipLinkToRouteShipData;

typedef struct ShipLinkToRouteShip {
    char pad_000[0x24];
    ShipLinkToRouteShipData *data;
} ShipLinkToRouteShip;

typedef struct ShipScriptCopyBytePairsEntry {
    u16 first;
    u16 second;
} ShipScriptCopyBytePairsEntry;

typedef struct ShipScriptCopyBytePairsValues {
    s32 index;
    u8 first[8];
    u8 second[8];
} ShipScriptCopyBytePairsValues;

typedef struct ShipScriptPublishParameterRecordValues {
    u32 record_index;
    s32 delta;
    s32 value_08;
    s32 value_0c;
    s32 value_10;
    s32 value_14;
    s32 value_18;
    s32 value_1c;
    u32 value_20;
    u16 value_24;
    u16 value_26;
    u16 value_28;
    u16 value_2a;
    f32 value_2c;
    f32 value_30;
    f32 value_34;
    f32 value_38;
    u16 value_3c;
    u16 value_3e;
} ShipScriptPublishParameterRecordValues;

typedef struct LinkOwner {
    char pad0[0x4];
    void *head;
    void *pad8;
    void *tail;
} LinkOwner;

typedef struct LinkNode {
    char pad0[0x8];
    LinkOwner *owner;
    void *padC;
    struct LinkNode *prev;
    struct LinkNode *next;
} LinkNode;

typedef struct CleanupNode {
    void *word0;
    struct CleanupNode *child;
} CleanupNode;

typedef struct LoopClearState {
    s32 count;
    s32 offset;
} LoopClearState;

typedef struct ShipSequenceTaskEntry {
    u32 offset;
    u32 index;
} ShipSequenceTaskEntry;

typedef struct ShipSequenceTaskList {
    s32 count;
    u32 value_04;
    ShipSequenceTaskEntry entries[1];
} ShipSequenceTaskList;

typedef struct ShipSequenceTaskGroup {
    u8 pad_00[0x04];
    u32 value_04;
    u8 pad_08[0x08];
    GuestPtr list_10;
} ShipSequenceTaskGroup;

typedef struct ShipSequenceTaskObject {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 state_19;
    u8 pad_1A[0x0A];
    FieldActor *child_24;
} ShipSequenceTaskObject;

typedef struct ShipSequenceTaskRecordPayload {
    s32 mode_00;
    s32 value_04;
} ShipSequenceTaskRecordPayload;

typedef struct ShipSequenceTaskRecord {
    u32 kind_00;
    u32 id_04;
    u32 packed_08;
    GuestPtr payload_0C;
} ShipSequenceTaskRecord;

typedef void (*ShipActorCreateScriptStateCallback)(void);

typedef struct ShipActorCreateScriptStateCallbackPair {
    GuestPtr primary;
    GuestPtr secondary;
} ShipActorCreateScriptStateCallbackPair;

typedef struct ShipActorCreateScriptStateModel {
    u8 pad_00[0x14];
    u32 x_14;
    u32 y_18;
    u32 z_1C;
} ShipActorCreateScriptStateModel;

typedef struct ShipActorCreateScriptStateResource {
    u8 pad_00[0x2C];
    GuestPtr model_2C;
} ShipActorCreateScriptStateResource;

typedef struct ShipActorCreateScriptStateData {
    u32 flags_00;
    GuestPtr owner_04;
    u32 word_08;
    s16 half_0C;
    s16 half_0E;
    s32 kind_10;
    s16 half_14;
    s16 half_16;
    s16 half_18;
    u8 pad_1A[4];
    s16 half_1E;
    u8 pad_20[0x28];
    u32 x_48;
    u32 y_4C;
    u32 z_50;
    u8 pad_54[0x18];
    u32 word_6C;
    u32 word_70;
    u32 word_74;
    u8 bytes_78[0xC];
    GuestPtr resource_84;
    GuestPtr resource_88;
    GuestPtr resource_8C;
    u32 word_90;
    u32 word_94;
    u8 pad_98[0x40];
    u32 word_D8;
    u8 pad_DC[4];
    u32 word_E0;
    u8 pad_E4[0x40];
    u32 word_124;
    u8 pad_128[4];
    u32 word_12C;
    u8 pad_130[0x40];
    u32 word_170;
    u8 pad_174[4];
    u32 word_178;
    u32 word_17C;
    u32 word_180;
    u8 pad_184[0x18];
    f32 scale_19C;
    u8 pad_1A0[4];
    u8 block_1A4[0xBC];
    GuestPtr callbacks_260[48];
} ShipActorCreateScriptStateData;

typedef struct ShipActorCreateScriptStateRoute {
    u8 pad_00[0x2A];
    u16 id_2A;
} ShipActorCreateScriptStateRoute;

typedef struct ShipActorCreateScriptStateSource {
    u8 pad_00[0x20];
    GuestPtr resource_20;
    char name_24[1];
} ShipActorCreateScriptStateSource;

typedef struct ShipActorCreateScriptStateOwner {
    u8 pad_000[0xE4];
    GuestPtr value_E4;
    u8 pad_0E8[0x92];
    u16 id_17A;
    u8 pad_17C[0x3C];
    GuestPtr route_1B8;
    u8 pad_1BC[0xC];
    GuestPtr source_1C8;
    u8 pad_1CC[0xC];
    GuestPtr data_1D8;
} ShipActorCreateScriptStateOwner;

typedef struct ShipSequenceStartShipsEntry {
    u32 resource_id;
    u32 route_id;
} ShipSequenceStartShipsEntry;

typedef struct ShipSequenceStartShipsList {
    s32 count;
    u32 state;
    ShipSequenceStartShipsEntry entries[1];
} ShipSequenceStartShipsList;

typedef struct ShipSequenceStartShipsGroup {
    u8 pad_00[0x10];
    GuestPtr list_10;
} ShipSequenceStartShipsGroup;

typedef struct ShipSequenceStartShipsResource {
    u8 pad_00[0x1D8];
    GuestPtr state_1D8;
    u8 pad_1DC[0x1F];
    u8 handled_1FB;
    u8 pad_1FC[0x70];
    u8 ready_26C;
} ShipSequenceStartShipsResource;

typedef struct ShipSequenceStartShipsShip {
    u8 pad_00[0x19];
    u8 state_19;
    u8 pad_1A[0xA];
    ShipSequenceStartShipsResource *resource_24;
} ShipSequenceStartShipsShip;

typedef struct ShipSequenceStartShipsOwner {
    u8 pad_000[0x1C8];
    GuestPtr group_1C8;
    u8 pad_1CC[0x10];
    u32 route_base_1DC;
    u8 pad_1E0[0x1C];
    s16 current_1FC;
} ShipSequenceStartShipsOwner;

typedef struct ShipSequenceAdvanceShipsResource {
    u8 pad_00[0x1FA];
    u8 handled_1FA;
    u8 pad_1FB[0x71];
    u8 ready_26C;
} ShipSequenceAdvanceShipsResource;

typedef struct ShipSequenceAdvanceShipsShip {
    u8 pad_00[0x19];
    u8 state_19;
    u8 pad_1A[0xA];
    ShipSequenceAdvanceShipsResource *resource_24;
} ShipSequenceAdvanceShipsShip;

typedef struct ShipSequenceAdvanceShipsOwner {
    u8 pad_000[0x1C8];
    GuestPtr group_1C8;
    u8 pad_1CC[0x10];
    u32 route_base_1DC;
    u8 pad_1E0[0x1C];
    s16 current_1FC;
    s16 limit_1FE;
} ShipSequenceAdvanceShipsOwner;

_Static_assert(__builtin_offsetof(ShipMenuPanelDrawNumbersPayload, field18) == 0x18, "the stats record is payload word 6 (ship_menu_panel_set_stats_record)");
_Static_assert(__builtin_offsetof(ShipResultsPanelDrawState, records_28) == 0x30, "retail +0x28 is task slot 1, host +0x30 (task.h)");
_Static_assert(__builtin_offsetof(ShipResultsPanelDrawObject, child_04) == 0x04, "a sprite group's entries word is retail +0x04 (sprite.h)");
_Static_assert(__builtin_offsetof(ShipResultsPanelDrawChild, color_14) == 0x14, "an entry's colour is retail +0x14 (sprite.h)");
_Static_assert(__builtin_offsetof(DigitSprite, model_04) == 0x04, "a sprite group's entries word is retail +0x04 (sprite.h)");
_Static_assert(__builtin_offsetof(DigitSprite, x_14) == 0x14, "a sprite group's origin is retail +0x14 (sprite.h)");
_Static_assert(__builtin_offsetof(ShipBattleMenu, points) == 0x16, "the menu state keeps its retail layout");
_Static_assert(sizeof(ShipBattleMenu) == 0x20, "the menu state keeps its retail layout");
_Static_assert(__builtin_offsetof(ShipBattleMenu, task) == 0x0C, "the task keeps its retail offset");
_Static_assert(__builtin_offsetof(ShipEnemyCannonShotRecordEntry, state_2C) == 0x2C, "the row status is retail +0x2C");
_Static_assert(__builtin_offsetof(ShipSceneBindCameraPathShipsShipData, motion) == 0xE8, "actor motion slot is retail +0xE8");
_Static_assert(__builtin_offsetof(ShipSceneBindCameraPathShipsShipData, path) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(sizeof(ShipSceneBindCameraPathShipsShipData) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(ShipSceneBindCameraPathShipsShip, data) == 0x28, "task slot 0 is at host +0x28 (task.h)");
_Static_assert(__builtin_offsetof(ShipSceneBindCameraPathShipsState, inner) == 0x28, "task slot 0 is at host +0x28 (task.h)");
_Static_assert(__builtin_offsetof(ShipLinkToRouteAux, linked_ship) == 0x84, "aux block linked ship is retail +0x84");
_Static_assert(__builtin_offsetof(ShipLinkToRouteShipData, motion) == 0xE8, "actor motion slot is retail +0xE8");
_Static_assert(__builtin_offsetof(ShipLinkToRouteShipData, aux) == 0x1E4, "actor aux slot is retail +0x1E4");
_Static_assert(sizeof(ShipLinkToRouteShipData) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(ShipLinkToRouteShip, data) == 0x28, "task slot 0 is at host +0x28 (task.h)");
_Static_assert(__builtin_offsetof(ShipSequenceTaskGroup, list_10) == 0x10, "record parameter list is retail +0x10");
_Static_assert(__builtin_offsetof(ShipSequenceTaskObject, flags_18) == 0x18, "task flags at +0x18 (task.h)");
_Static_assert(__builtin_offsetof(ShipSequenceTaskObject, state_19) == 0x19, "task state at +0x19 (task.h)");
_Static_assert(__builtin_offsetof(ShipSequenceTaskObject, child_24) == 0x28, "task slot 0 is at host +0x28 (task.h)");
_Static_assert(sizeof(ShipSequenceTaskRecord) == 0x10, "a queue record is 0x10 bytes");
_Static_assert(__builtin_offsetof(ShipActorCreateScriptStateResource, model_2C) == 0x2C, "Ninja objects keep their retail layout");
_Static_assert(sizeof(ShipActorCreateScriptStateCallbackPair) == 8, "actor_message_table pairs are two retail words");
_Static_assert(__builtin_offsetof(ShipActorCreateScriptStateData, owner_04) == 0x04, "script state task slot is retail +0x04");
_Static_assert(__builtin_offsetof(ShipActorCreateScriptStateData, resource_84) == 0x84, "script state resource slots are retail +0x84");
_Static_assert(__builtin_offsetof(ShipActorCreateScriptStateData, word_D8) == 0xD8, "script state +0xD8 keeps its retail offset");
_Static_assert(__builtin_offsetof(ShipActorCreateScriptStateData, scale_19C) == 0x19C, "script state +0x19C keeps its retail offset");
_Static_assert(__builtin_offsetof(ShipActorCreateScriptStateData, block_1A4) == 0x1A4, "script state messages are retail +0x1A4");
_Static_assert(__builtin_offsetof(ShipActorCreateScriptStateData, callbacks_260) == 0x260, "script state callbacks are retail +0x260");
_Static_assert(sizeof(ShipActorCreateScriptStateData) == 0x320, "the script state is 0x320 bytes");
_Static_assert(__builtin_offsetof(ShipActorCreateScriptStateSource, name_24) == 0x24, "record name is retail +0x24");
_Static_assert(__builtin_offsetof(ShipActorCreateScriptStateOwner, value_E4) == 0x0E4, "actor model slot is retail +0xE4");
_Static_assert(__builtin_offsetof(ShipActorCreateScriptStateOwner, id_17A) == 0x17A, "actor id is retail +0x17A");
_Static_assert(__builtin_offsetof(ShipActorCreateScriptStateOwner, route_1B8) == 0x1B8, "actor collision slot is retail +0x1B8");
_Static_assert(__builtin_offsetof(ShipActorCreateScriptStateOwner, source_1C8) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(__builtin_offsetof(ShipActorCreateScriptStateOwner, data_1D8) == 0x1D8, "actor script state slot is retail +0x1D8");
_Static_assert(sizeof(ShipActorCreateScriptStateOwner) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(ShipSequenceStartShipsGroup, list_10) == 0x10, "record parameter list is retail +0x10");
_Static_assert(__builtin_offsetof(ShipSequenceStartShipsResource, state_1D8) == 0x1D8, "actor script state slot is retail +0x1D8");
_Static_assert(__builtin_offsetof(ShipSequenceStartShipsResource, handled_1FB) == 0x1FB, "actor +0x1FB keeps its retail offset");
_Static_assert(__builtin_offsetof(ShipSequenceStartShipsResource, ready_26C) == 0x26C, "actor busy byte is retail +0x26C");
_Static_assert(sizeof(ShipSequenceStartShipsResource) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(ShipSequenceStartShipsShip, state_19) == 0x19, "task state at +0x19 (task.h)");
_Static_assert(__builtin_offsetof(ShipSequenceStartShipsShip, resource_24) == 0x28, "task slot 0 is at host +0x28 (task.h)");
_Static_assert(__builtin_offsetof(ShipSequenceStartShipsOwner, group_1C8) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(__builtin_offsetof(ShipSequenceStartShipsOwner, route_base_1DC) == 0x1DC, "actor route base is retail +0x1DC");
_Static_assert(__builtin_offsetof(ShipSequenceStartShipsOwner, current_1FC) == 0x1FC, "actor +0x1FC keeps its retail offset");
_Static_assert(sizeof(ShipSequenceStartShipsOwner) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(ShipSequenceAdvanceShipsResource, ready_26C) == 0x26C, "actor busy byte is retail +0x26C");
_Static_assert(sizeof(ShipSequenceAdvanceShipsResource) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(ShipSequenceAdvanceShipsShip, state_19) == 0x19, "task state at +0x19 (task.h)");
_Static_assert(__builtin_offsetof(ShipSequenceAdvanceShipsShip, resource_24) == 0x28, "task slot 0 is at host +0x28 (task.h)");
_Static_assert(__builtin_offsetof(ShipSequenceAdvanceShipsOwner, group_1C8) == 0x1C8, "actor record slot is retail +0x1C8");
_Static_assert(__builtin_offsetof(ShipSequenceAdvanceShipsOwner, route_base_1DC) == 0x1DC, "actor route base is retail +0x1DC");
_Static_assert(__builtin_offsetof(ShipSequenceAdvanceShipsOwner, limit_1FE) == 0x1FE, "actor +0x1FE keeps its retail offset");
_Static_assert(sizeof(ShipSequenceAdvanceShipsOwner) <= 0x270, "the actor payload is 0x270 bytes");

extern char ship_menu_strings[];
extern char ship_route_strings[];
extern char ship_view_figures_message[];
extern char ship_script_byte_pairs_error[];
extern char ship_route_selection_message[];
extern char ship_route_entries_error[];
extern char ship_route_entries_error2[];
extern const ShipActorCreateScriptStateCallbackPair actor_message_table[];
extern const EnemyShip ship_templates[];
extern const ShipWeaponInfoFillEquipment ship_cannon_records[];
extern ItemRecord ship_item_records[];
extern s32 (*ship_command_page_handlers[8])(ShipBattleMenu *menu);
extern s32 (*ship_command_update_handlers[8])(ShipBattleMenu *menu);
extern void (*ship_command_type_callbacks[])(int);
extern s32 (*ship_bonus_conditions[])(void);
extern void (*card_effect_handlers[])(s8 *record, s32 index);
extern char ship_route_warp_name[];
extern s32 ship_card_kind_results[];
extern char *item_descriptions[];
extern char *ship_part_descriptions[];
extern char *ship_item_descriptions[];
extern char *item_category4_help_texts[];
extern void *crew_help_texts[];
extern ShipRecordInitFromTemplateTable ship_record_part_tables[];
extern u8 ship_side_record_table[];
extern ShipSummaryWriteBackPartyState shared_party_record;
extern ShipBattleMenu ship_battle_menu;
extern RewardResult battle_result;
extern ShipChoiceGridSetSlotAndRowCommand ship_command_window[];
extern CrewEntry ship_crew_entries[];
extern ShipRoute ship_route_table[];
extern ShipCommandMenuSpecialMoveInput pad_inputs[];
extern ShipSummarySnapshotConfig party_derived_stats;
extern FieldScriptState field_script_state;
extern ShipPartyMenuEnterOnceState script_byte_variables;
extern ShipCommandEntryMenuFlags event_flag_bits;
extern RouteWarpMenuState party_route;
extern ModeStateArray main_mode_states;
extern void *ship_hud_sprites0;
extern SkiesTask *ship_menu_panel;
extern s8 ship_menu_flag_saved;
extern s8 lbl_80346F61;
extern s32 ship_menu_published_second;
extern s32 ship_menu_published_first;
extern s32 ship_menu_selection_second;
extern s32 ship_menu_selection_first;
extern ShipPartyMenuCloseHandle *ship_party_menu_caller;
extern s32 lbl_80346F78;
extern s32 ship_route_pending;
extern GuestPtr *ship_shared_table;
extern void *ship_ai_rules;
extern s32 ship_card_play_kind;
extern ShipBattleTable *ship_battle_table;
extern int ship_orders_pending;
extern s32 ship_party_menu_active;
extern char ship_party_menu_handle;
extern u32 ship_round_limit;
extern s32 ship_crew_entry_count;
extern ShipSceneControllerClearFlagState *ship_scene_camera;
extern ShipRouteRecord *ship_route_entry;
extern ShipRoute *ship_selected_route;
extern s32 ship_route_entry_index;
extern s32 ship_rule_turn;
extern s32 ship_round_counter;
extern s32 ship_pending_route;
extern s32 ship_route_entry_count;
extern PartyEntry *ship_scene_buffer;
extern s32 ship_rounds_per_turn;
extern s32 ship_rounds_elapsed;
extern s32 ship_turn_counter;
extern f32 ship_battle_clock;
extern s32 ship_route_warp_pending;
extern s32 field_menu_allowed;
extern s32 player_control_locked;
extern void *growth_tables;
extern s32 active_pad_index;
extern void *window_task_layer;
extern char ship_blank_name_text[2];

extern int __cntlzw(u32 value);
extern void camera_view_request_start(int);
extern int attached_child_state_code(ShipSequenceStartShipsResource *resource);
extern ShipSequenceTaskRecord *field_record_find_lowest(s32 kind, u32 id);
extern s32 gate_id_block(int id);
extern u16 route_id_tens_digit(int id);
extern u16 gate_id_hundreds(int id);
extern s32 route_gate_id_valid(int id);
extern void warp_save_player_pose(void);
extern void warp_request_by_name(const char *route_name);
extern void warp_request_stage_unparsed(char *route_name);
extern ShipSceneBindCameraPathShipsShip *field_record_spawned_object(unsigned int id);
extern void *field_index_get(u32 key);
extern PartyEntry *ship_weighted_record_slot_base(void);
extern s32 ship_weighted_state_boundary_test(void);
extern void ship_weighted_clock_run(void);
extern void ship_weighted_clock_pause(void);
extern void ship_weighted_clock_reset(void);
extern void ship_clock_route_entry(void);
extern ShipViewFiguresFound *ship_crew_entry_find(s32 id);
extern void ship_draw_sprite_group_context_f4(ShipMenuPanelDrawStateIconsArg *arg);
extern void ship_status_gauge_set_target(s32 value);
extern void ship_status_gauge_set_current(s32 value);
extern void ship_status_gauge_set_maximum(s32 value);
extern void ship_status_gauge_set_mode(int mode);
extern void ship_status_hud_set_state(s32 value);
extern void ship_status_hud_set_hide(s32 value);
extern void ship_fade_overlay_set_state(s32 value);
extern void ship_command_wheel_set_mode(u8 value);
extern void ship_command_wheel_set_entry6_variant(s8 value);
extern void ship_command_wheel_set_entry6_enable(s8 value);
extern void ship_command_wheel_set_entry7_enable(s8 value);
extern void ship_command_wheel_set_mask(s32);
extern void ship_command_wheel_reset(void);
extern int ship_command_wheel_is_in_mode(void);
extern void ship_command_wheel_set_rotation_step(int delta);
extern void ship_command_wheel_set_mode_second(int sound);
extern void ship_command_wheel_set_hidden(s32 value);
extern void ship_battle_list_set_flag_31(s32 value);
extern void ship_battle_list_set_header_cursor(s32 value);
extern void ship_battle_list_set_row_mask(s32);
extern void ship_battle_list_copy_row_icons(s8 *);
extern void ship_battle_list_copy_row_values(s8 *);
extern void ship_battle_list_copy_row_entries(void **);
extern void ship_battle_list_set_highlighted_row(s8 cursor);
extern void ship_battle_list_set_byte_08(s32);
extern void ship_battle_list_set_flag_07(s32 value);
extern void ship_battle_list_set_selected_tab(s32 value);
extern void ship_battle_list_set_sprite_mask(s32 value);
extern void ship_battle_list_set_kind(s32 value);
extern void ship_battle_list_set_hidden(s32 value);
extern void ship_name_caption_set_side(s8 flag);
extern void ship_name_caption_set_text(const void *value);
extern void ship_name_caption_set_hidden(s32 value);
extern s32 ship_rank_panel_in_modes_13_16(void);
extern void ship_rank_panel_set_row_count(s8 count);
extern void ship_rank_panel_recolour_and_publish(void);
extern void ship_rank_panel_cache_words(u32 *words);
extern void ship_rank_panel_set_selection_block(u32 *source);
extern void ship_rank_panel_set_selection(int value);
extern s32 ship_rank_panel_flag_set(void);
extern void ship_rank_panel_set_mode(int value);
extern void ship_rank_panel_set_byte0(int value);
extern void ship_grid_panel_set_mode(int mode);
extern void ship_grid_panel_set_selected_choice(s8 kind);
extern void ship_choice_grid_copy_kinds(u8 *buffer);
extern void ship_grid_panel_set_byte_03(s8 kind);
extern void ship_grid_panel_set_byte_02(s32 value);
extern void ship_choice_grid_set_cell_value(int row, int column, int value);
extern void ship_choice_grid_set_slot(int, int, s32);
extern void ship_choice_grid_set_slot_and_row(ShipChoiceGridSetSlotAndRowCommand *command);
extern void ship_choice_grid_show_or_hide(s32 mode);
extern void ship_menu_panel_store_item_codes(ShipPartyColumnOpenPageItems *items);
extern void ship_menu_panel_set_stats_record(const void *stats);
extern void ship_menu_panel_set_word5(s32 value);
extern void ship_menu_panel_set_word4(s32 value);
extern void ship_menu_panel_set_word3(s32 value);
extern void ship_menu_panel_set_word2(s32 value);
extern void ship_menu_panel_set_byte_04(u8 value);
extern void ship_menu_panel_set_byte_02(u8 value);
extern void ship_menu_panel_set_step(u8 value);
extern void ship_menu_panel_set_hidden(u8 value);
extern void ship_table_record_refresh_bytes(s32 table_index, s32 record_index);
extern void ship_association_reapply(s32 value);
extern void ship_lane_building(void);
extern void ship_entry_register_value(int id, void *value);
extern void ship_display_slots_hide_all(void);
extern void ship_display_slots_rebuild(void);
extern s32 ship_match_row_byte_3f_or_57(s32 selector, s32 index);
extern s32 ship_match_row_byte_3a_or_52(s32 side, s32 row_index);
extern void actor_script_state_free(FieldActor *child);
extern ShipActorCreateScriptStateResource *ninja_tree_find_material_key(void *value, u32 mask);
extern void *model_chunk_skip_known_header(void *value);
extern void packed_colour_scale_bytes(u32 color, u8 *bytes, f32 rgb, f32 alpha);
extern void *sprite_file_find_group(void *table, s32 index);
extern void debug_print_compiled_out(char *format, ...);
extern void *words_copy_block(void *destination, const void *source, u32 size);
extern void *words_clear_block(void *destination, s32 size);
extern s32 *arena_allocate_or_move_list0(s32 *payload, s32 size);
extern void arena_free_list0_clone(void *object);
extern void *arena_allocate_counted_list0(s32 heap, u32 size);
extern void *arena_allocate_counted_flagged_list0(int value, unsigned int size);
extern void *arena_allocate_tracked(s32 size);
extern void text_queue_at_position(s32 x, s32 y, void *text);
extern void text_style_set_depth(f32 value);
extern f32 text_style_get_depth(void);
extern void text_style_set_colour(s32 value);
extern void text_colour_stack_pop(s32 value);
extern void text_colour_stack_push(void);
extern int flag_425_test(int value);
extern void party_refresh_summary(void);
extern void inventory_add_item(int value);
extern void party_member_set_experience(s32 member, u32 value);
extern s32 skies_rates_exp(s32 value); /* src/features/cheats/rates.c */
extern s32 skies_rates_gold(s32 value);
extern void script_set_variable15(int value);
extern void script_task_destruct(s32 index);
extern void *sound_effect_play(int first, int second, int third);
extern s32 ship_stats_table_id_valid(s32 id);
extern s32 ship_stats_selector_id_valid(s32 value);
extern s32 ship_stats_weapon_id_valid(s32 id);
extern s32 ship_stats_equipment_slot_valid(s32 slot);
extern void ship_stats_active_selectors(s8 *selectors);
extern s32 ship_stats_weapon_cost(ShipWeaponInfoFillMember *member, void *party, const ShipWeaponInfoFillEquipment *equipment);
extern s32 ship_stats_weapon_range(ShipWeaponInfoFillMember *member, void *party, const ShipWeaponInfoFillEquipment *equipment);
extern s32 ship_stats_part_hit_value(ShipWeaponInfoFillMember *member, void *party, const ShipWeaponInfoFillEquipment *equipment);
extern s32 ship_stats_part_attack_value(ShipWeaponInfoFillMember *member, void *party, const ShipWeaponInfoFillEquipment *equipment);
extern s32 ship_stats_reserved_zero(s8 *state, s8 *selectors);
extern s32 ship_stats_value_bonus_kind6(s8 *state, s8 *selectors);
extern s32 ship_stats_value_1a_capped_99(s8 *party, void *selectors);
extern s32 ship_stats_value_18_capped_99(s8 *party, void *selectors);
extern s32 ship_stats_channel_value(s8 *state, s8 *selectors, s32 index);
extern s32 ship_stats_value_bonus_kind4(s8 *state, s8 *selectors);
extern s32 ship_stats_value_bonus_kind3(s8 *state, s8 *selectors);
extern s32 ship_stats_value_bonus_kind2(s8 *state, s8 *selectors);
extern s32 ship_stats_maximum_hp(s8 *state, s8 *selectors);
extern ShipCommandEntryMenuTask *task_create_payload_after_current(void *pool, void (*callback)(void), s32 priority);
extern void texture_cache_register_list(void *resource);
extern int fn_8025CB24(char *destination, const char *format, ...);
extern void game_qsort(void *base, u32 count, u32 size, s32 (*compare)(const void *, const void *));
extern int game_rand(void);
extern int fn_8025EF88(char *lhs, char *rhs);
extern u8 *fn_8025F0DC(u8 *destination, const u8 *source, u32 size);
extern void *memset(void *destination, int value, u32 size);
extern void skies_easy_battles_ship_set_up(void);

void ship_menu_panel_draw_state_icons(void);
void ship_menu_panel_draw_numbers(void);
void ship_results_panel_draw(void);
void ship_draw_right_aligned_number(NumberDisplay *display, s32 spacing);
void *ship_menu_digit_resource(int index_wide);
void ship_summary_restore_lists(ShipSummaryRestoreListsSource *source);
void ship_summary_write_back_party(void);
void ship_record_init_from_template(ShipRecordInitFromTemplateCard *card, s32 id);
void ship_descriptor_init(ShipDescriptorInitDestination *destination, const EnemyShipWeapon *source, const u8 *text);
void ship_weapon_info_fill(ShipWeaponInfoFillInfo *info, ShipWeaponInfoFillMember *member, void *party, s32 slot);
void ship_party_ship_init_from_config(ShipPartyShipInitFromConfigCard *card);
void ship_summary_snapshot(ShipSummarySnapshotSummary *summary);
void ship_summary_member_copy(ShipSummaryMemberCopyOutput *output, s32 index, s32 value);
void ship_summary_refresh_records(void);
void ship_summary_refresh_with_values(int count, int *values);
u8 *ship_side_records(void);
u8 *ship_party_record(void);
void ship_resource_transfer_task(ShipResourceTransferTaskState *task);
s32 ship_command_row_available(s32 target, s32 row, s32 kind, s32 member, s32 count);
int ship_command_selection_adjust_endpoint(int first, int row, int column, int fallback);
void ship_target_cursor_move(ShipTargetCursorMoveState *state);
int ship_command_columns_init_range(int first, int row, int column, int last_row, int mode);
void ship_target_cursor_move_variant(ShipTargetCursorMoveVariantMenu *menu);
int ship_party_row_cursor_step(int current, int column, int kind, int member, int marker);
void ship_party_slot_move_to_reserve(s32 index, s32 target);
void ship_command_record_placement(s32 row, s32 column, s32 kind, s32 value, s32 extra, s32 last);
int ship_party_selection_copy(s8 *output);
s32 ship_option_can_choose(s8 *list, s32 index, s32 budget);
void ship_option_record_placement(void *first, void *second, s8 *values, int index);
int ship_option_select_and_navigate(int current, int column, s8 *values, int index);
void ship_option_menu_navigate(ShipOptionMenuNavigateMenu *menu);
s32 ship_option_page_collect(s8 *output, s32 page);
void ship_option_page_publish(s32 context, int page_wide, s8 *slots);
s32 ship_command_menu_option(ShipCommandMenuOptionMenuState *data);
int ship_command_page_enter_7(unsigned char *page);
void ship_command_record_kind6(int row, int column);
s32 ship_command_menu_pick_slot_kind6(ShipCommandMenuPickSlotKind6Menu *menu);
int ship_command_page_enter_5(unsigned char *page);
void ship_command_record_kind5(int row, int column, int extra);
void ship_party_grid_cursor_step(ShipPartyGridCursorStepCursor *cursor, s32 unused, s32 unused2);
int ship_state_map_six(int value);
int ship_state_validate_six(int value);
s32 ship_skill_compare_cost(ShipSkillCompareCostUnk *left, ShipSkillCompareCostUnk *right);
s32 ship_skill_collect_learned_sorted(u8 *out, s8 *mask, s32 kind);
void ship_skill_menu_build_rows(s32 context, s32 sign, s8 *slots);
s32 ship_command_menu_skill(SkillMenu *menu);
s32 ship_command_page_enter_4(ShipCommandPageEnter4Unk *page);
s32 ship_command_menu_special_target(Payload *payload);
s32 ship_command_page_enter_6(ShipCommandPageEnter4Unk *page);
void ship_command_entry_clear(s32 entry_index);
void ship_command_record_kind4_range(int first, int second, int value, int mode);
s32 ship_command_bound_selection(s32 slot, s32 start, s32 value, s32 adjustment, s32 budget);
int ship_command_adjust_value_by_pad(int first, int second, int value, int mode);
void ship_party_member_show_name(ShipPartyMemberShowNameMember *member);
void ship_menu_fill_member_lists(s32 limit);
s32 ship_command_menu_special_move(Menu *menu);
s32 ship_command_page_enter_3(ShipCommandPageEnter4Unk *page);
void ship_command_record_kind3(int row, int column);
s32 ship_command_menu_pick_slot_kind3(ShipCommandMenuPickSlotKind3Menu *menu);
s32 ship_command_page_enter_2(ShipCommandPageEnter4Unk *page);
s32 ship_item_usable_index(s32 mode, Item *items, s32 index);
void ship_item_record_placement(void *column, void *row, s32 kind, s8 *values, s32 index);
s32 ship_item_list_mode_find_usable(s32 value, s32 step);
s32 ship_item_list_mode_step(s32 value);
s32 ship_item_list_mode_first_usable(void);
int ship_item_page_wrap(int mode, int index);
s32 ship_item_page_step(s32 first, s32 value);
void ship_item_menu_cursor_step(ShipItemMenuCursorStepMenu *menu);
s32 ship_item_page_collect(s8 *output, s32 mode, s32 page);
void ship_item_menu_build_rows(s32 mode, int page_wide, s8 *slots);
s32 ship_item_page_count(s32 mode);
s32 ship_item_count_usable(s32 mode);
s32 ship_item_lists_available_flags(void);
void ship_item_menu_publish(s32 mode, s32 page, s32 cursor_row, void *slots);
s32 ship_command_menu_item(ShipCommandMenuItemMenu *menu);
s32 ship_command_page_enter_1(ShipCommandPageEnter4Unk *page);
void ship_command_record_kind0(int row, int column);
s32 ship_command_page_update_0(ShipCommandPageUpdate0Unk *page);
s32 ship_command_page_enter_0(ShipCommandPageEnter4Unk *page);
void ship_command_slot_clear(s32 slot);
void ship_command_column_apply_and_replay(u8 *state);
void ship_command_availability_mask(s32 row, s32 selection);
void ship_command_column_replay(int column, int count);
s32 ship_command_row_level_rules(s32 target, s32 row, s32 count);
s32 ship_command_cell_flags(s32 index, s32 mode);
void ship_command_clamp_target_range(s32 slot, s32 start, s32 column, s32 budget);
void ship_command_window_clear_empty_cells(void);
void ship_command_window_mark_target_cells(void);
void ship_command_window_init(s32 column_count, s32 row_count);
void ship_command_menu_open_at_first_free(s32 kind);
void ship_command_records_decode(void *records, s32 count, u32 *kinds_out, u32 *values_out);
void ship_party_column_open_page(ShipPartyColumnOpenPageMenu *menu);
s32 ship_member4_second_kind_available(void);
s32 ship_value_meets_threshold(s32 value);
int ship_slots_either_positive(void);
s32 ship_command_list_clamp_cursor(s32 count, s32 step);
s32 ship_list_cursor_step(s32 value);
int ship_command_list_cursor_step(ShipCommandListCursorStepState *state);
void ship_command_column_countdown_step(ShipCommandColumnCountdownStepState *state);
void ship_command_entry_menu(void);
void ship_party_menu_drop_list_task(void);
void ship_party_menu_rows(void);
void ship_state_pair_publish(u32 first, u32 second);
void ship_menu_record_reset(void);
void ship_party_menu_close(void);
void ship_party_menu_open(ShipPartyMenuCloseHandle *handle);
void ship_party_menu_reset(void);
int ship_bonus_condition_flag_42d(void);
int ship_bonus_condition_flag_42e(void);
int ship_party_reached_threshold(void);
int ship_bonus_condition_one_in_2(void);
int ship_bonus_condition_one_in_5(void);
int ship_bonus_condition_one_in_10(void);
int ship_bonus_condition_one_in_100(void);
int ship_bonus_condition_always(void);
void ship_apply_played_card(s32 slot);
void ship_enemy_cannon_shot(ShipTableCard *input, s32 outer, s32 inner);
void ship_enemy_fill_play_record(s8 *card, s32 slot);
void ship_party_play_card(s32 slot);
void ship_record_party_attack(ShipTableCard *input, s32 outer, s32 inner);
s32 ship_apply_slot_score(s32 slot, s32 side);
void ship_deal_next_card(ShipTableCard *card, s32 slot);
void ship_round_pull_pending_records(void);
void ship_battle_end_round(void);
void ship_timed_effects_step(ShipTimedEffectsStepState *state, int mode);
void ship_resolve_slot_after_play(s32 slot, s32 side);
void ship_clock_update_callback_empty(void);
void ship_battle_apply_result(void);
void ship_battle_create_table(void *unused);
void ship_side_entry_list_build(s32 index, s32 mode);
void ship_record_select_binary_mode(int index, int reverse);
s16 *ship_ai_evaluate_rule(s32 slot, s32 target);
int ship_status_counter_positive(int mode, int index, int kind);
int ship_roll_run_away(ShipTablePlay *result, Value *first, Value *second);
s32 ship_roll_card_miss(ShipTablePlay *action, s32 index);
int ship_roll_table_percentage(s8 *card, int index);
void ship_command_records_process_64_75(s8 *record, s32 index);
void ship_card_apply_selector_amount(s8 *selector);
void ship_card_effect_side_flag_40(void* object);
void ship_card_effect_side_flag_20(void* object);
void ship_card_effect_side_flag_10(void* object);
void ship_card_effect_side_flag_08(void* object);
void ship_card_effect_side_flag_04(s8* card);
void ship_card_effect_side_flag_02(s8* card);
void ship_card_effect_boost_gauge(s8* card);
void ship_card_effect_accumulate_damage(s8 *selector, s32 index);
s32 ship_card_damage_roll(s32 first,s32 second,s32 category,s32 index,s8 *selector);
void ship_record_apply_extent_delta(void *unused, int index);
void ship_record_add_selector_amount(s8* selector, s32 index, s32 amount);
void ship_selector_table_destination(s8 *selector, s32 index);
void ship_card_effect_store_deficit(s8* selector, s32 index);
void ship_card_apply_stat(ShipCardApplyStatAction *action);
void ship_card_apply_spirit_cost(s8 *card);
void ship_card_apply_pool_doubling(ShipCardApplyPoolDoublingCard *card);
void ship_card_apply_weakening(s8 *record);
void ship_card_effect_15_empty(void);
s16 ship_card_score_clash(ShipTableRow *object);
void ship_state_pair_publish_forward(u32 first, u32 second);
void ship_script_command_empty_two_args(void);
void ship_route_warp_to_name(const char *route_name);
void ship_route_warp_me099a(void);
void ship_route_warp_start(char *route_name);
void ship_script_command_empty_a(void);
void ship_script_command_empty_b(void);
void ship_view_figures(s32 ship_id);
s32 ship_card_kind_result_code(s32 side, s32 ship_id);
void ship_scene_controller_clear_flag(void);
void ship_scene_controller_set_flag_and_request(void);
void ship_state_store_float_as_int(void);
void ship_script_command_empty_c(void);
void ship_script_command_empty_pair(void);
void ship_clock_pause(void);
void ship_clock_resume(void);
void ship_party_menu_enter_once(void);
void ship_scene_bind_camera_path_ships(unsigned int ship_id_a, unsigned int ship_id_b);
void ship_link_to_route(u32 first_id, u32 second_id);
void ship_script_copy_byte_pairs(ShipScriptCopyBytePairsValues *values);
void ship_route_commit_selection(void);
void ship_route_selection_begin(s32 value);
void ship_script_place_enemy_action(s32 index, s32 kind, s32 mode, s32 value, s32 extent);
void ship_script_publish_parameter_record(ShipScriptPublishParameterRecordValues *values);
void ship_route_entries_allocate(s32 index);
void ship_route_entry_init_state(s32 value);
void ship_route_entries_free(void);
void ship_route_scene_reset_globals(void);
void ship_node_unlink_and_clear(void *obj);
void ship_node_unlink(LinkNode *node);
void ship_node_destroy_chain(CleanupNode *obj);
void ship_shared_table_release(void);
void ship_shared_table_allocate(void);
void ship_shared_table_release_finished(void);
void ship_sequence_task(ShipSequenceTaskObject *object);
s32 ship_actor_create_script_state(SkiesTask *task);
void ship_sequence_start_ships(ShipSequenceStartShipsOwner *owner);
s32 ship_sequence_advance_ships(ShipSequenceAdvanceShipsOwner *owner, s32 unused1);

/* --- 0x8013360C: draw up to three state icons of the menu panel --- */

/*
 * ship_menu_panel_draw_state_icons: draw up to three state icons of the menu panel.
 *
 * Game: for the payload entries at +0x1C, +0x20 and +0x24 picks resources 0x1F to 0x22 by state 0
 *   to 3 and draws them at x 0x86, 0xA2 and 0xBE.
 * In: the payload.
 * Out: none.
 * Side effects: draws.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_menu_panel_draw_state_icons(void) {
    s32 object_offset;
    s32 coordinate;
    s32 i;
    s32 state;
    ShipMenuPanelDrawStateIconsArg arg;

    coordinate = 0x86;
    object_offset = 0;
    for (i = 0; i < 3; i++) {
        arg.list = 0;
        state = *(s32 *)(((u8 *)TASK_SLOT0(ship_menu_panel)) + object_offset + 0x1C);

        switch (state) {
        case 0:
            arg.list = sprite_file_find_group(ship_hud_sprites0, 0x1F);
            break;
        case 1:
            arg.list = sprite_file_find_group(ship_hud_sprites0, 0x20);
            break;
        case 2:
            arg.list = sprite_file_find_group(ship_hud_sprites0, 0x21);
            break;
        case 3:
            arg.list = sprite_file_find_group(ship_hud_sprites0, 0x22);
            break;
        }

        if (arg.list != 0) {
            ((ShipMenuPanelDrawStateIconsObject *)arg.list)->field14 = (f32)coordinate;
            ((ShipMenuPanelDrawStateIconsObject *)arg.list)->field18 = 258.0f;
            arg.field04 = -1.298f;
            arg.field08 = 1.0f;
            arg.flags = 0;
            arg.mode = 0;
            arg.field14 = 1.0f;
            arg.field18 = 1.0f;
            ship_draw_sprite_group_context_f4(&arg);
        }

        object_offset += 4;
        coordinate += 0x1C;
    }
}

/* --- 0x80133750: draw the menu panel's numbers and name --- */

/*
 * Departure from the decomp: the
 * payload keeps its retail layout of ten 32-bit words (ship_menu_panel_create_task allocates 0x28
 * bytes), so word 6 (+0x18), the stats record ship_menu_panel_set_stats_record stores, is a guest address
 * read through HOST(); the decomp's view declared it a pointer and read 8 bytes there,
 * over word 7.
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * Draws payload byte +4 and words 2, 3 and 4 as numbers (ship_draw_right_aligned_number) at their fixed
 * positions, then, when a stats record is set, the text at its start at (0x15, 0xE1)
 * in colour 0xFFC8C8C8 (text_queue_at_position).
 */

void ship_menu_panel_draw_numbers(void) {
    ShipMenuPanelDrawNumbersArg arg;
    f32 saved;

    arg.x = 0x37;
    arg.y = 0xC6;
    arg.value = (*(ShipMenuPanelDrawNumbersState * *)&ship_menu_panel)->field24->field04;
    arg.scale = -1.2989999f;
    arg.zero = 1.0f;
    arg.color = -0x373738;
    ship_draw_right_aligned_number(&arg, 0xC);

    arg.x = 0x70;
    arg.y = 0xC6;
    arg.value = (*(ShipMenuPanelDrawNumbersState * *)&ship_menu_panel)->field24->field08;
    arg.scale = -1.2989999f;
    arg.zero = 1.0f;
    arg.color = -0x373738;
    ship_draw_right_aligned_number(&arg, 0xC);

    arg.x = 0x94;
    arg.y = 0xC6;
    arg.value = (*(ShipMenuPanelDrawNumbersState * *)&ship_menu_panel)->field24->field0C;
    arg.scale = -1.2989999f;
    arg.zero = 1.0f;
    arg.color = -0x373738;
    ship_draw_right_aligned_number(&arg, 0xC);

    arg.x = 0x67;
    arg.y = 0xFF;
    arg.value = (*(ShipMenuPanelDrawNumbersState * *)&ship_menu_panel)->field24->field10;
    arg.scale = -1.2989999f;
    arg.zero = 1.0f;
    arg.color = -0x373738;
    ship_draw_right_aligned_number(&arg, 0xC);

    if ((*(ShipMenuPanelDrawNumbersState * *)&ship_menu_panel)->field24->field18 != 0) {
        saved = text_style_get_depth();
        text_style_set_depth(-1.2989999f);
        text_colour_stack_push();
        text_style_set_colour(-0x373738);
        text_queue_at_position(0x15, 0xE1 - (s32)skies_ship_panel_lift, HOST((*(ShipMenuPanelDrawNumbersState * *)&ship_menu_panel)->field24->field18));
        text_colour_stack_pop(1);
        text_style_set_depth(saved);
    }
}

/* --- 0x80133900: draw the results panel's groups and gauge --- */

#define CHILD(list) ((ShipResultsPanelDrawChild *)HOST(((ShipResultsPanelDrawObject *)(list))->child_04))

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Departure from the decomp: the
 * handle table (task slot 1) keeps retail's eleven 32-bit words holding sprite groups'
 * guest addresses (ship_results_panel_task), read by retail offset through HOST(); the decomp read
 * 8-byte pointers at a 4-byte stride. The groups are at retail layout (src/game/include/sprite.h),
 * so the gauge group's entries word (+0x04) is a guest address too.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header).
 *
 * Draws table groups 0 .. 10 at depth -1.3 + 0.0001 i (ship_draw_sprite_group_context_f4); group 10, the gauge,
 * first has its bar stretched to 80 x current / total and its colour graded by that
 * ratio.
 */

static inline u32 ship_results_panel_draw_pack(const u8 *bytes)
{
    return ((u32)bytes[0] << 24) + ((u32)bytes[1] << 16) + ((u32)bytes[2] << 8) + bytes[3];
}

void ship_results_panel_draw(void)
{
    u8 bytes[4];
    ShipMenuPanelDrawStateIconsArg arg;
    ShipResultsPanelDrawObject *object;
    ShipResultsPanelDrawProgress *progress;
    f32 ratio;
    s32 offset;
    s32 i;

    for (i = 0, offset = 0; i < 11; i++, offset += 4) {
        if (i >= 0 && i < 7) {
            arg.list = HOST(*(GuestPtr *)((u8 *)(*(ShipResultsPanelDrawState * *)&ship_menu_panel)->records_28 + offset));
            arg.field04 = 0.0001f * (f32)i + -1.3f;
            arg.field08 = 1.0f;
            arg.flags = 0;
            arg.mode = 0;
            arg.field14 = 1.0f;
            arg.field18 = 1.0f;
        } else if (i == 10) {
            progress = (*(ShipResultsPanelDrawState * *)&ship_menu_panel)->progress_24;
            ratio = (f32)progress->current_10 / (f32)progress->total_14;
            arg.list = HOST(*(GuestPtr *)((u8 *)(*(ShipResultsPanelDrawState * *)&ship_menu_panel)->records_28 + offset));
            object = arg.list;
            CHILD(object)->height_0C = 80.0f * ratio + CHILD(object)->base_04;
            packed_colour_scale_bytes(CHILD(arg.list)->color_14, bytes, 1.0f, 1.0f);
            if (ratio > 0.5f) {
                bytes[0] = 0xFA;
                bytes[3] = 0x20;
                bytes[1] = (s32)(376.0f * (1.0f - ratio)) + 0x20;
                bytes[2] = 0xFA - (s32)(100.0f * (1.0f - ratio));
            } else {
                bytes[0] = 0xFA;
                bytes[3] = 0x20;
                bytes[1] = (s32)(30.0f * (1.0f - 2.0f * ratio)) + 0xDC;
                bytes[2] = 0xC8 - (s32)(168.0f * (1.0f - 2.0f * ratio));
            }
            CHILD(arg.list)->color_14 = ship_results_panel_draw_pack(bytes);
            arg.field04 = 0.0001f * (f32)i + -1.3f;
            arg.field08 = 1.0f;
            arg.flags = 0;
            arg.mode = 1;
            arg.field14 = 1.0f;
            arg.field18 = 1.0f;
        } else {
            arg.list = HOST(*(GuestPtr *)((u8 *)(*(ShipResultsPanelDrawState * *)&ship_menu_panel)->records_28 + offset));
            arg.field04 = 0.0001f * (f32)i + -1.3f;
            arg.field08 = 1.0f;
            arg.flags = 0;
            arg.mode = 0;
            arg.field14 = 1.0f;
            arg.field18 = 1.0f;
        }
        ship_draw_sprite_group_context_f4(&arg);
    }
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x80133BE0: draw a right-aligned number in digit sprites --- */

/*
 * Departure from the decomp: the digit sprites ship_menu_digit_resource returns (sprite_file_find_group) are sprite groups at retail layout
 * (src/game/include/sprite.h), so a group's entries word (+0x04) is a guest address, read through
 * HOST(); the decomp's view declared it a pointer, which put the origin at host
 * +0x1C/+0x20.
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * See the comment above the function.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

/* Digit sprite returned by ship_menu_digit_resource (resource 0x15 + digit). */

/* Caller-filled request (ship_menu_panel_draw_numbers builds one on its stack). */

/* Argument block of ship_draw_sprite_group_context_f4. */

/* Draws one digit sprite at (x, y) tinted with color, then restores the sprite's own color. */
static inline void DrawDigit(int digit_wide, s32 x, s32 y, f32 field_04, f32 field_18, u32 color)
{
    s8 digit = (s8)digit_wide; /* skies: narrowed on entry, as on PowerPC */
    SpriteDraw draw;
    u32 saved_color;

    draw.sprite_00 = ((DigitSprite * (*)(s8))ship_menu_digit_resource)(digit);
    saved_color = ((DigitModel *)HOST(draw.sprite_00->model_04))->color_14;
    draw.sprite_00->x_14 = x;
    draw.sprite_00->y_18 = y;
    ((DigitModel *)HOST(draw.sprite_00->model_04))->color_14 = color;
    draw.field_04 = field_04;
    draw.field_08 = 0.0f;
    draw.flags_0C = 0;
    draw.mode_10 = 0;
    draw.field_14 = 1.0f;
    draw.field_18 = field_18;
    ship_draw_sprite_group_context_f4(&draw);
    ((DigitModel *)HOST(draw.sprite_00->model_04))->color_14 = saved_color;
}

/*
 * Draws display->value as up to eight decimal digits, right-aligned: digit k
 * (k = 0 for the ones) is placed at x - spacing * k. Leading zeros are
 * suppressed; the ones digit is always drawn.
 */
void ship_draw_right_aligned_number(NumberDisplay *display, s32 spacing)
{
    s32 value;
    s16 x;
    s16 y;
    f32 field_08;
    f32 field_0C;
    u32 color;
    s16 d7;
    s16 d6;
    s16 d5;
    s16 d4;
    s16 d3;
    s16 d2;
    s16 d1;
    s16 d0;
    s32 leading;

    value = display->value_04;
    d7 = value / 10000000;
    d6 = (value - d7 * 10000000) / 1000000;
    d5 = (value - d7 * 10000000 - d6 * 1000000) / 100000;
    d4 = (value - d7 * 10000000 - d6 * 1000000 - d5 * 100000) / 10000;
    d3 = (value - d7 * 10000000 - d6 * 1000000 - d5 * 100000 - d4 * 10000) / 1000;
    d2 = (value - d7 * 10000000 - d6 * 1000000 - d5 * 100000 - d4 * 10000 - d3 * 1000) / 100;
    d1 = (value - d7 * 10000000 - d6 * 1000000 - d5 * 100000 - d4 * 10000 - d3 * 1000 - d2 * 100) / 10;
    d0 = value - d7 * 10000000 - d6 * 1000000 - d5 * 100000 - d4 * 10000 - d3 * 1000 - d2 * 100 - d1 * 10;
    x = display->x_00;
    y = display->y_02;
    field_08 = display->field_08;
    field_0C = display->field_0C;
    color = display->color_10;
    leading = 1;

    if (d7 > 0) {
        leading = 0;
        DrawDigit(d7, x - spacing * 7, y, field_08, field_0C, color);
    }
    if (d6 > 0) {
        leading = 0;
        DrawDigit(d6, x - spacing * 6, y, field_08, field_0C, color);
    } else if (leading != 1) {
        DrawDigit(d6, x - spacing * 6, y, field_08, field_0C, color);
    }
    if (d5 > 0) {
        leading = 0;
        DrawDigit(d5, x - spacing * 5, y, field_08, field_0C, color);
    } else if (leading != 1) {
        DrawDigit(d5, x - spacing * 5, y, field_08, field_0C, color);
    }
    if (d4 > 0) {
        leading = 0;
        DrawDigit(d4, x - spacing * 4, y, field_08, field_0C, color);
    } else if (leading != 1) {
        DrawDigit(d4, x - spacing * 4, y, field_08, field_0C, color);
    }
    if (d3 > 0) {
        leading = 0;
        DrawDigit(d3, x - spacing * 3, y, field_08, field_0C, color);
    } else if (leading != 1) {
        DrawDigit(d3, x - spacing * 3, y, field_08, field_0C, color);
    }
    if (d2 > 0) {
        leading = 0;
        DrawDigit(d2, x - spacing * 2, y, field_08, field_0C, color);
    } else if (leading != 1) {
        DrawDigit(d2, x - spacing * 2, y, field_08, field_0C, color);
    }
    if (d1 > 0) {
        leading = 0;
        DrawDigit(d1, x - spacing * 1, y, field_08, field_0C, color);
    } else if (leading != 1) {
        DrawDigit(d1, x - spacing * 1, y, field_08, field_0C, color);
    }
    DrawDigit(d0, x, y, field_08, field_0C, color);
}

/* --- 0x80134668: pick the resource of a digit --- */

/*
 * ship_menu_digit_resource: pick the resource of a digit.
 *
 * Game: maps 0 to 9 to resources 0x15 to 0x1E of ship_hud_sprites0; anything else gives 0x15.
 * In: the digit (8-bit).
 * Out: the resource.
 * Side effects: none.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void *ship_menu_digit_resource(int index_wide)
{ s8 index = (s8)index_wide; /* skies: narrowed on entry, as on PowerPC */
    switch (index) {
    case 0:
        return sprite_file_find_group(ship_hud_sprites0, 0x15);
    case 1:
        return sprite_file_find_group(ship_hud_sprites0, 0x16);
    case 2:
        return sprite_file_find_group(ship_hud_sprites0, 0x17);
    case 3:
        return sprite_file_find_group(ship_hud_sprites0, 0x18);
    case 4:
        return sprite_file_find_group(ship_hud_sprites0, 0x19);
    case 5:
        return sprite_file_find_group(ship_hud_sprites0, 0x1A);
    case 6:
        return sprite_file_find_group(ship_hud_sprites0, 0x1B);
    case 7:
        return sprite_file_find_group(ship_hud_sprites0, 0x1C);
    case 8:
        return sprite_file_find_group(ship_hud_sprites0, 0x1D);
    case 9:
        return sprite_file_find_group(ship_hud_sprites0, 0x1E);
    default:
        return sprite_file_find_group(ship_hud_sprites0, 0x15);
    }
}

/* --- 0x80134754: copy a saved summary's two lists back to the game state --- */

/*
 * ship_summary_restore_lists: copy a saved summary's two lists back to the game state.
 *
 * Game: copies the 10 by 8 list (+0x0E) and the 5 by 6 list (+0x14E) into game_progress; the
 *   inverse of ship_summary_snapshot.
 * In: the summary.
 * Out: none.
 * Side effects: writes game_progress.
 * Confirmed: the decompiled source, which titles it so; not traced in a run
 */
void ship_summary_restore_lists(ShipSummaryRestoreListsSource *source)
{
    ShipSummaryRestoreListsState *state;
    s32 i;
    s32 j;

    if (source == 0) {
        return;
    }
    state = &(*(ShipSummaryRestoreListsGame *)&game_progress).state_328;
    for (i = 0; i < 10; i++) {
        for (j = 0; j < 8; j++) {
            state->grid_3EC[i][j].value_00 = source->grid_0E[i][j].value_00;
            state->grid_3EC[i][j].flag_02 = source->grid_0E[i][j].flag_02;
        }
    }
    for (i = 0; i < 5; i++) {
        for (j = 0; j < 6; j++) {
            state->extra_66C[i][j].value_00 = source->extra_14E[i][j].value_00;
            state->extra_66C[i][j].flag_02 = source->extra_14E[i][j].flag_02;
        }
    }
}

/* --- 0x80134900: write the ship battle's party state back to the game --- */

/*
 * ship_summary_write_back_party: write the ship battle's party state back to the game.
 *
 * Game: restores the lists (ship_summary_restore_lists), then copies each of the four member slots' value byte
 *   into the matching character record.
 * In: none.
 * Out: none.
 * Side effects: writes game_progress.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_summary_write_back_party(void)
{
    ShipSummaryWriteBackPartyState *state = &shared_party_record;
    ShipSummaryWriteBackPartySlot *slot;
    s8 *record;
    s32 i;

    ship_summary_restore_lists(state);
    if (shared_party_record.slots_1C6 != 0) {
        slot = state->slots_1C6;
        for (i = 0; i < 4; i++, slot++) {
            if (slot != 0 && slot->kind_0B >= 0 && slot->kind_0B < 6) {
                ((CharacterRecord *)((u8 *)&game_progress))[slot->kind_0B].mp = slot->value_0E;
            }
        }
    }
    if (&state->field_238 != 0) {
        record = (s8 *)(((u8 *)&game_progress) + 0x1568);
        if (*record < 0) {
            record = 0;
        }
        if (record != 0) {
            *(s32 *)(record + 0x14) = state->value_250;
        }
    }
}

/* --- 0x80134A3C: initialise a ship record from its template --- */

/* Ship template table (.rodata; const as in accepted ship_apply_slot_score). */

static inline void clear_part(ShipRecordInitFromTemplatePart *part)
{
    if (part != 0) {
        memset(part, 0, 0x11);
        part->level_12 = -1;
        part->kind_14 = -1;
        part->slot_15 = -1;
        part->hp_16 = 0;
        part->mp_18 = 0;
        part->attack_1A = 0;
        part->defense_1C = 0;
        part->flag_1E = 0;
        part->flag_1F = 0;
        part->flag_20 = 0;
    }
}

static inline void init_parts(ShipRecordInitFromTemplatePart *parts, const EnemyShipWeapon *sources, const u8 **entries)
{
    s32 i;

    if (parts == 0 || sources == 0 || entries == 0) {
        return;
    }
    for (i = 0; i < 4; i++) {
        ship_descriptor_init(&parts[i], &sources[i], entries[i]);
    }
    for (; i < 5; i++) {
        clear_part(&parts[i]);
    }
}

/* Initialize a ship card from its template, then its four named parts and
 * one empty part. Maximum and current HP both begin at the template value. */
/*
 * ship_record_init_from_template: initialise a ship record from its template.
 *
 * Game: when the ship id is valid copies the 17-byte name and id and sets maximum HP (+0x14) and
 *   current HP (+0x18) from the template, with the other fields of the decompiled source.
 * In: the record, the ship id.
 * Out: none.
 * Side effects: writes the record.
 * Confirmed: the decompiled source, which titles it so; not traced in a run
 */
void ship_record_init_from_template(ShipRecordInitFromTemplateCard *card, s32 id)
{
    const EnemyShip *source;
    s32 value;

    if (card == 0 || ship_stats_table_id_valid(id) == 0) {
        return;
    }
    source = &ship_templates[id];
    words_copy_block(card, source, 0x11);
    card->id_11 = id;
    card->max_hp_14 = source->hp;
    /* Matching-only read view preserves both retail HP loads at 80134A94/80134A9C. */
    card->current_hp_18 = ((EnemyShip *)source)->hp;
    card->mp_1C = source->mp;
    card->mpBonus_1E = 0;
    card->attack_20 = source->attack;
    card->attackBonus_22 = 0;
    card->defense_24 = source->defense;
    card->defenseBonus_26 = 0;
    value = source->elements[0];
    card->stat_28 = value;
    card->bonus_34[0] = 0;
    value = source->elements[1];
    card->stat_2A = value;
    card->bonus_34[1] = 0;
    value = source->elements[2];
    card->stat_2C = value;
    card->bonus_34[2] = 0;
    value = source->elements[3];
    card->stat_2E = value;
    card->bonus_34[3] = 0;
    value = source->elements[4];
    card->stat_30 = value;
    card->bonus_34[4] = 0;
    value = source->elements[5];
    card->stat_32 = value;
    card->bonus_34[5] = 0;
    card->speed_40 = source->speed;
    card->speedBonus_42 = 0;
    card->luck_44 = source->luck;
    card->luckBonus_46 = 0;
    card->will_48 = source->will;
    card->extra_4A[0] = 0;
    card->extra_4A[1] = 0;
    card->extra_4A[2] = 0;
    card->extra_4A[3] = 0;
    card->extra_4A[4] = 0;
    card->extra_4A[5] = 0;
    card->extra_4A[6] = 0;
    card->exp_58 = 0;
    card->next_5C = 0;
    init_parts(card->parts_60, source->weapons, ship_record_part_tables[id].entries_00);
}

/* --- 0x80134C24: initialise a descriptor from a source record and label --- */

/*
 * ship_descriptor_init: initialise a descriptor from a source record and label.
 *
 * Game: a null source gives the empty descriptor; otherwise copies the bounded label and the
 *   source's halfwords and bytes.
 * In: as the decompiled source.
 * Out: none.
 * Side effects: writes the descriptor.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_descriptor_init(ShipDescriptorInitDestination *destination,
                 const EnemyShipWeapon *source,
                 const u8 *text)
{
    if (destination == 0) {
        return;
    }

    if (source == 0) {
        if (destination != 0) {
            memset(destination, 0, 0x11);
            destination->status = -1;
            destination->result_a = -1;
            destination->result_b = -1;
            destination->value_a = 0;
            destination->value_b = 0;
            destination->value_c = 0;
            destination->value_d = 0;
            destination->value_e = 0;
            destination->value_f = 0;
            destination->value_g = 0;
        }
        return;
    }

    if (text == 0) {
        memset(destination, 0, 0x11);
    } else {
        fn_8025F0DC(destination->text, text, 0x10);
        destination->text[0x10] = 0;
    }

    destination->status = -1;
    destination->result_a = source->kind;
    destination->result_b = source->value_08;
    destination->value_a = source->attack;
    destination->value_b = 0;
    destination->value_c = source->hit;
    destination->value_d = 0;
    destination->value_e = source->value_04;
    destination->value_f = 0;
    destination->value_g = 0;
}

/* --- 0x80134D1C: fill a weapon info card --- */

/* One 0x22-byte equipment entry of the party card (ship_party_ship_init_from_config parts_60[5]). */

/* 0x24-byte equipment definition in ship_cannon_records, indexed by id - 0x190. */

/*
 * ship_weapon_info_fill: fill a weapon info card.
 *
 * Game: clears the card when the member, party, slot or weapon id is invalid; otherwise fills it
 *   from the weapon table.
 * In: info, member, party, slot.
 * Out: none.
 * Side effects: writes the card.
 * Confirmed: the decompiled source, which titles it so; not traced in a run
 */
void ship_weapon_info_fill(ShipWeaponInfoFillInfo *info, ShipWeaponInfoFillMember *member, void *party, s32 slot)
{
    const ShipWeaponInfoFillEquipment *equipment;
    s16 id;

    if (info == 0) {
        return;
    }
    if (member == 0 || party == 0 || ship_stats_equipment_slot_valid(slot) == 0 || ship_stats_weapon_id_valid(member->ids_18[slot]) == 0) {
        if (info != 0) {
            memset(info, 0, 0x11);
            info->rank_15 = info->kind_14 = info->id_12 = -1;
            info->attack_16 = 0;
            info->attack_bonus_18 = 0;
            info->hit_1A = 0;
            info->hit_bonus_1C = 0;
            info->range_1E = 0;
            info->cost_1F = 0;
            info->flag_20 = 0;
        }
    } else {
        id = member->ids_18[slot];
        equipment = &ship_cannon_records[id - 0x190];
        words_copy_block(info->name_00, equipment->name_00, 0x11);
        info->id_12 = id;
        info->kind_14 = equipment->kind_12;
        info->rank_15 = equipment->rank_13;
        info->attack_16 = ship_stats_part_attack_value(member, party, equipment);
        info->attack_bonus_18 = 0;
        info->hit_1A = ship_stats_part_hit_value(member, party, equipment);
        info->hit_bonus_1C = 0;
        info->range_1E = ship_stats_weapon_range(member, party, equipment);
        info->cost_1F = ship_stats_weapon_cost(member, party, equipment);
        info->flag_20 = 0;
    }
}

/* --- 0x80134E7C: initialise the party ship's stats from the active configuration --- */

static inline void initialize_base_stats(ShipPartyShipInitFromConfigCard *card, s8 *state, s8 *selectors)
{
    words_copy_block(card, state + 2, 0x11);
    card->id_11 = state[0];
    card->hp_14 = ship_stats_maximum_hp(state, selectors);
    card->hpMax_18 = *(s32 *)(state + 0x14);
    card->mp_1C = ship_stats_value_bonus_kind2(state, selectors);
    card->mpBonus_1E = 0;
    card->attack_20 = ship_stats_value_bonus_kind3(state, selectors);
    card->attackBonus_22 = 0;
    card->defense_24 = ship_stats_value_bonus_kind4(state, selectors);
    card->defenseBonus_26 = 0;
}

static inline void initialize_remaining_fields(ShipPartyShipInitFromConfigCard *card, s8 *state, s8 *selectors)
{
    s8 *sel;
    ShipPartyShipInitFromConfigPart *part;
    s32 n;
    u32 bit;
    s32 value;
    s32 k;

    card->speed_40 = ship_stats_value_bonus_kind6(state, selectors);
    card->speedBonus_42 = 0;
    card->luck_44 = ship_stats_reserved_zero(state, selectors);
    card->extra_48[7] = card->extra_48[6] = card->extra_48[5] =
        card->extra_48[4] = card->extra_48[3] = card->extra_48[2] =
        card->extra_48[1] = card->extra_48[0] = card->luckBonus_46 = k = 0;
    if (card->parts_60 != 0 && state != 0 && selectors != 0) {
        part = card->parts_60;
        for (k = 0; k < 5; k++, part++) {
            ship_weapon_info_fill(part, state, selectors, k);
        }
    }
    if (&card->flags_58 != 0 && selectors != 0) {
        card->flags_58 = n = 0;
        bit = 1;
        sel = selectors;
        for (; n < 0x16; n++, sel++) {
            value = *sel;
            if (ship_stats_selector_id_valid(value) != 0) {
                card->flags_58 |= bit << value;
            }
        }
    }
    card->next_5C = 0;
}

/*
 * ship_party_ship_init_from_config: initialise the party ship's stats from the active configuration.
 *
 * Game: fills the base statistics, bonuses, five part records and selector mask from game_progress
 *   +0x1568.
 * In: as the decompiled source.
 * Out: none.
 * Side effects: writes the record.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_party_ship_init_from_config(ShipPartyShipInitFromConfigCard *card)
{
    s32 i;
    u8 *cursor;
    /* Retail reserves this buffer; ship_stats_active_selectors fills 22 selector bytes. */
    s8 selectors[0x20];
    s8 *state;

    if (card == 0) {
        return;
    }
    state = (s8 *)&game_progress + 0x1568;
    if (state[0] < 0) {
        state = 0;
    }
    if (state == 0) {
        return;
    }
    ship_stats_active_selectors(selectors);
    initialize_base_stats(card, state, selectors);
    /* Walk corresponding halfwords in the stat (+0x28) and bonus (+0x34)
     * arrays from their common card base. Each iteration advances two bytes. */
    cursor = (u8 *)card;
    for (i = 0; i < 6; i++, cursor += sizeof(s16)) {
        *(s16 *)(cursor + 0x28) = ship_stats_channel_value(state, selectors, i);
        *(s16 *)(cursor + 0x34) = 0;
    }
    initialize_remaining_fields(card, state, selectors);
}

/* --- 0x8013506C: snapshot the party state into a summary --- */

/*
 * ship_summary_snapshot: snapshot the party state into a summary.
 *
 * Game: copies the party ship, the active selectors, the members and both lists into the summary.
 * In: the summary.
 * Out: none.
 * Side effects: writes the summary.
 * Confirmed: the decompiled source, which titles it so; not traced in a run
 */
void ship_summary_snapshot(ShipSummarySnapshotSummary *summary)
{
    s8 selectors[0x18];
    s8 *party;
    ShipSummarySnapshotState *state;
    s32 value;
    u32 i;
    s32 j;

    if (summary == 0) {
        return;
    }
    party = (s8 *)&(*(ShipSummarySnapshotGame *)&game_progress) + 0x1568;
    state = &(*(ShipSummarySnapshotGame *)&game_progress).state_328;
    if ((*(ShipSummarySnapshotGame *)&game_progress).party_1568[0] < 0) {
        party = 0;
    }
    ship_stats_active_selectors(selectors);
    summary->head_00[0] = state->head_00[0];
    summary->head_00[1] = state->head_00[1];
    summary->head_00[2] = state->head_00[2];
    summary->head_00[3] = state->head_00[3];
    summary->level_04 = (*(ShipSummarySnapshotGame *)&game_progress).state_328.level_20;
    summary->hp_06 = party_derived_stats.hpBase_2D0;
    summary->hp_06 += ship_stats_value_18_capped_99(party, selectors);
    if (summary->hp_06 >= 0x63) {
        value = 0x63;
    } else {
        value = summary->hp_06;
    }
    summary->hp_06 = value;
    summary->mp_08 = party_derived_stats.mpBase_2D2;
    summary->mp_08 += ship_stats_value_1a_capped_99(party, selectors);
    summary->mpMax_0C = summary->mp_08;
    summary->zero_0A = 0;
    for (i = 0; i < 10; i++) {
        for (j = 0; j < 8; j++) {
            summary->grid_0E[i][j].value_00 = state->grid_3EC[i][j].value_00;
            summary->grid_0E[i][j].flag_02 = state->grid_3EC[i][j].flag_02;
        }
    }
    for (i = 0; i < 5; i++) {
        for (j = 0; j < 6; j++) {
            summary->extra_14E[i][j].value_00 = state->extra_66C[i][j].value_00;
            summary->extra_14E[i][j].flag_02 = state->extra_66C[i][j].flag_02;
        }
    }
}

/* --- 0x80135290: copy one party member's header into an output --- */

/*
 * ship_summary_member_copy: copy one party member's header into an output.
 *
 * Game: for index 0 to 3 resolves the member through game_progress +0x328, copies its header and
 *   adds the table value of party_derived_stats to the caller's offset.
 * In: as the decompiled source.
 * Out: none.
 * Side effects: writes the output.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_summary_member_copy(ShipSummaryMemberCopyOutput *output, s32 index, s32 value)
{
    s32 record_index;
    u8 *record;
    u8 *base;
    u8 *cursor;
    s16 table_value;

    record = 0;
    if (output == 0 || index < 0 || index >= 4) {
        return;
    }

    base = ((u8 *)&game_progress);
    cursor = base + index;
    record_index = *(s8 *)(cursor + 0x328);
    if (record_index >= 0) {
        record = base + record_index * 0x5C;
    }
    output->record_index = record_index;
    if (record == 0) {
        return;
    }

    words_copy_block(output, record, 0x0B);
    output->fields_0C[0] = record[0x0B];
    output->fields_0C[1] = record[0x0E];
    output->fields_0C[2] = record[0x0D];
    output->fields_0C[3] = record[0x2C];
    output->fields_0C[4] = record[0x2D];
    output->fields_0C[5] = record[0x2E];
    output->fields_0C[6] = record[0x2F];
    output->fields_0C[7] = record[0x30];
    output->fields_0C[8] = record[0x31];
    output->fields_0C[9] = record[0x32];
    output->fields_0C[10] = record[0x33];
    table_value = *(s16 *)(((u8 *)&party_derived_stats) + record_index * 0x78 + 0x4A);
    output->value_18 = table_value + value;
    output->value_1A = 0;
}

/* --- 0x801353A8: rebuild the shared party record and its four member records --- */

/*
 * ship_summary_refresh_records: rebuild the shared party record and its four member records.
 *
 * Game: snapshots into shared_party_record, fills the four records from the active configuration and
 *   finalises the state.
 * In: none.
 * Out: none.
 * Side effects: writes shared_party_record.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_summary_refresh_records(void)
{
    ShipSummaryRefreshRecordsSelection selection;
    s32 index;
    u8 *records;
    u8 *state;
    /* skies: 0x16, not retail's 0x14: ship_stats_active_selectors always fills 22 bytes, and retail
     * wrote the last two into its frame's padding (porting rules has it for field_menu_ship_max_hp). */
    u8 local[0x16];

    state = ((u8 *)&shared_party_record);
    ship_summary_snapshot(state);
    selection.value = 0;
    if (state + 0x1C6 != 0) {
        selection.config = ((u8 *)&game_progress) + 0x1568;
        if (*(signed char *)selection.config < 0) {
            selection.config = (void *)(__INTPTR_TYPE__)selection.value;
        }
        if (selection.config != 0) {
            ship_stats_active_selectors(local);
            selection.value = ship_stats_reserved_zero(selection.config, local);
        }
        index = 0;
        records = state + 0x1C6;
        for (; index < 4; index++, records += 0x1C) {
            ship_summary_member_copy(records, index, selection.value);
        }
    }
    ship_party_ship_init_from_config(state + 0x238);
}

/* --- 0x80135474: rebuild the shared party record, then set up to four values --- */

static inline void reset_and_set_records(int count, int *values)
{
    s32 index;
    u8 *record;
    int *cursor;
    u8 *records;
    u8 *state;
    /* skies: 0x16, not retail's 0x14: ship_stats_active_selectors always fills 22 bytes, and retail
     * wrote the last two into its frame's padding (porting rules has it for field_menu_ship_max_hp). */
    u8 local[0x16];
    void *config;
    s32 value;
    int slot;

    state = ((u8 *)&shared_party_record);
    ship_summary_snapshot(state);
    value = 0;
    records = state + 0x1C6;
    if (records != 0) {
        config = ((u8 *)&game_progress) + 0x1568;
        if (*(signed char *)config < 0) {
            config = (void *)(__INTPTR_TYPE__)value;
        }
        if (config != 0) {
            ship_stats_active_selectors(local);
            value = ship_stats_reserved_zero(config, local);
        }
        index = 0;
        for (; index < 4; index++, records += 0x1C) {
            ship_summary_member_copy(records, index, value);
        }
    }
    ship_party_ship_init_from_config(state + 0x238);
    record = ship_side_record_table;
    if (record == 0 || values == 0 || count <= 0 || count > 4) return;
    cursor = values;
    for (slot = 0; slot < count; slot++) {
        ship_record_init_from_template(record, *cursor);
        cursor++;
        record += 0x10C;
    }
}
/*
 * ship_summary_refresh_with_values: rebuild the shared party record, then set up to four values.
 *
 * Game: runs the same rebuild and stores count values (at most 4) into the records.
 * In: count, values.
 * Out: none.
 * Side effects: writes shared_party_record.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_summary_refresh_with_values(int count, int *values)
{
    if (values == 0 || count > 4) return;
    reset_and_set_records(count, values);
}

/* --- 0x8013558C: get the four 0x10C-byte side records --- */

/* Return ship_side_record_table, four 0x10C-byte records that callers index
   themselves. */
/*
 * ship_side_records: get the four 0x10C-byte side records.
 *
 * Game: returns ship_side_record_table.
 * In: none.
 * Out: the array.
 * Side effects: none.
 * Confirmed: read from the decompiled source; not traced in a run
 */
u8 *ship_side_records(void) {
    return ship_side_record_table;
}

/* --- 0x80135598: get the shared party record --- */

/* Return the shared party record shared_party_record (0x348 bytes; the first four
   signed bytes are the slot list, negative = free). */
/*
 * ship_party_record: get the shared party record.
 *
 * Game: returns shared_party_record (0x348 bytes), which about 70 callers read. The party record is
 *   shared_party_record (ship_party_record): four slot bytes, the 80-entry list at +0xE, the 30-entry list at
 *   +0x14E and the stats block at +0x238.
 * In: none.
 * Out: the record.
 * Side effects: none.
 * Confirmed: the decompiled source, which titles it so; not traced in a run
 */
u8 *ship_party_record(void) {
    return ((u8 *)&shared_party_record);
}

/* --- 0x801355A4: task: wait for the subsystem and stage two resource transfers --- */

/*
 * ship_resource_transfer_task: task: wait for the subsystem and stage two resource transfers.
 *
 * Game: a nine-phase state machine (state +0x19, countdown +0x1C, slots +0x24 and +0x28) that
 *   cycles back to its first wait.
 * In: the task.
 * Out: none.
 * Side effects: writes the task.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_resource_transfer_task(ShipResourceTransferTaskState *task)
{
    u32 high_b[8];
    u32 high_a[8];
    u32 low_b[8];
    u32 low_a[8];
    s32 ready;
    s32 count;
    u32 timer;
    u8 *base;
    ShipResourceTransferTaskCallState call_state;

    if (task == 0) {
        return;
    }

    switch (task->state) {
    case 0:
        task->state = 1;
    case 1:
        task->timer = 0x1E;
        task->state = 2;
    case 2:
        timer = task->timer;
        if (timer != 0) {
            timer--;
        }
        task->timer = timer;
        if ((u8)timer == 0) {
            task->state = 3;
        }
        break;

    case 3:
        ready = 0;
        if (ship_rank_panel_flag_set() == 0 && ship_rank_panel_in_modes_13_16() == 0) {
            ready = 1;
        }
        if (ready == 0) {
            break;
        }
        count = 0;
        base = ship_party_record();
        if (base != 0) {
            count = 0;
            if ((s8)base[0] >= 0) {
                count = 1;
                if ((s8)base[1] >= 0) {
                    count = 2;
                    if ((s8)base[2] >= 0) {
                        count = 3;
                        if ((s8)base[3] >= 0) {
                            count = 4;
                        }
                    }
                }
            }
        }
        if (task->slot_a != 0 && task->slot_b != 0) {
            ship_command_records_decode(task->slot_a, count, high_b, high_a);
            ship_command_records_decode(task->slot_b, count, high_b + count, high_a + count);
            if (high_b != 0 && high_a != 0) {
                ship_rank_panel_cache_words(high_b);
                ship_rank_panel_set_selection_block(high_a);
            }
            ship_rank_panel_set_mode(0xD);
        }
        task->state = 4;
        break;

    case 4:
        ready = 0;
        if (ship_rank_panel_flag_set() == 0 && ship_rank_panel_in_modes_13_16() == 0) {
            ready = 1;
        }
        if (ready != 0) {
            task->state = 5;
        }
        break;

    case 5:
        task->timer = 0x1E;
        task->state = 6;
    case 6:
        timer = task->timer;
        if (timer != 0) {
            timer--;
        }
        task->timer = timer;
        if ((u8)timer == 0) {
            task->state = 7;
        }
        break;

    case 7:
        ready = 0;
        if (ship_rank_panel_flag_set() == 0 && ship_rank_panel_in_modes_13_16() == 0) {
            ready = 1;
        }
        if (ready == 0) {
            break;
        }
        count = 0;
        base = ship_party_record();
        if (base != 0) {
            count = 0;
            if ((s8)base[0] >= 0) {
                count = 1;
                if ((s8)base[1] >= 0) {
                    count = 2;
                    if ((s8)base[2] >= 0) {
                        count = 3;
                        if ((s8)base[3] >= 0) {
                            count = 4;
                        }
                    }
                }
            }
        }
        call_state.slot = task->slot_a;
        call_state.doubled_count = count * 2;
        if (call_state.slot != 0) {
            if (call_state.slot != 0) {
                ship_command_records_decode(call_state.slot, call_state.doubled_count,
                            low_a, low_b);
                if (low_a != 0 && low_b != 0) {
                    ship_rank_panel_cache_words(low_a);
                    ship_rank_panel_set_selection_block(low_b);
                }
            }
            ship_rank_panel_set_mode(0xD);
        }
        task->state = 8;
        break;

    case 8:
        ready = 0;
        if (ship_rank_panel_flag_set() == 0 && ship_rank_panel_in_modes_13_16() == 0) {
            ready = 1;
        }
        if (ready != 0) {
            task->state = 1;
        }
        break;

    case 9:
        break;
    }
}

/* --- 0x801358A0: test whether a command can be placed in a party row --- */

static inline s32 valid_member(s8 *stats, s32 member) {
    s32 valid = 0;
    if (stats != 0 && member >= 0 && member < 5 && stats[member * 0x22 + 0x74] >= 0)
        valid = 1;
    return valid;
}
static inline s32 party_count(void) {
    s32 count = 0;
    s8 *party = ship_party_record();
    if (party != 0) {
        for (count = 0; count < 4; count++) {
            if (party[count] < 0) break;
        }
    }
    return count;
}
static inline s32 member_level(s32 member) {
    s32 found;
    s32 level;
    s8 *stats;
    stats = ship_party_record() + 0x238;
    level = 4;
    found = valid_member(stats, member);
    if (found != 0) level = stats[member * 0x22 + 0x74];
    return level;
}
static inline s32 find_member(s32 first, s32 last, s32 member) {
    s32 result = -1;
    if (first >= -4 && last < 4) {
        for (result = first; result <= last; result++) {
            if (((s8 *)&ship_command_window)[0x14 + result * 5] == 4 &&
                member == ((s8 *)&ship_command_window)[0x16 + result * 5]) break;
        }
    }
    return result;
}
static inline s32 already_used(s32 member) {
    s32 used = 1;
    s32 count = party_count();
    s32 index = -1;
    if (count > 0 && count <= 4) index = find_member(0, count - 1, member);
    if (index >= 0 && index == count) used = 0;
    return used;
}
static inline s32 previous_use(s32 count, s32 member) {
    s32 index = 0;
    if (count > 0 && count <= 4) index = find_member(-count, -1, member);
    return index;
}
static inline s32 is_second_kind(s32 index) {
    s32 found = 0;
    s32 count = party_count();
    if (index >= 0 && index < count && ship_weighted_record_slot_base()[index].kind == 2) found = 1;
    return found;
}
/*
 * ship_command_row_available: test whether a command can be placed in a party row.
 *
 * Game: rejects an index beyond the count, an occupied row marker or bit 4 of ship_command_row_level_rules; kind 4
 *   also needs a valid member, as the decompiled source. The command window is the table of 5-byte
 *   entries (kind, row, value, extra, last) at ship_command_window +0x14, slots -4 to 3.
 * In: as the decompiled source.
 * Out: 1 or 0.
 * Side effects: none.
 * Confirmed: read from the decompiled source; not traced in a run
 */
s32 ship_command_row_available(s32 target, s32 row, s32 kind, s32 member, s32 count) {
    s32 result = 0;
    if (target >= 0 && target < count && ((s8 *)&ship_command_window)[0x14 + target * 5] < 0 &&
        (ship_command_row_level_rules(target, row, count) & 4) == 0) {
        if (kind != 4) {
            result = 1;
        } else if (valid_member(ship_party_record() + 0x238, member) && !already_used(member)) {
            switch (member_level(member)) {
            case 1: {
                s32 index = previous_use(count, member);
                if (index < 0 && target <= ((s8 *)&ship_command_window)[0x18 + index * 5]) break;
                result = 1;
                break;
            }
            case 3:
                if (is_second_kind(target)) result = 1;
                break;
            default:
                result = 1;
                break;
            }
        }
    }
    return result;
}

/*
 * skies_ship_round_button (port; --battle-buttons): places a command in the round whose button
 * was pressed.
 * In: member, the grid's row; round, the one chosen now; first and last, the rounds the command
 *   covers now; from and to, the rounds that can be chosen, for the last round of a cannon that
 *   takes one (kind -1), else any this turn that ship_command_row_available allows for the kind
 *   and its value.
 * Out: the round, new or as it was.
 * Side effects: a round that can be chosen is chosen as the stick and A would: the pad's pressed
 *   word is left with A alone, for the caller to confirm with. One that can't be buzzes. Tells
 *   skies_battle_buttons_rounds which rounds have a button.
 * Confirmed: runs of battle 524 (me524a), 2026-12-22 and 23, the command window's slots logged.
 *   Four members (session 37's save): left, down, up and right gave rounds 1 to 4 (frames 2,840,
 *   2,940, 3,040, 3,140); a secondary cannon went to 3 to 4 (up, right), 1 to 3 (left, up) and 4 to 6
 *   (right, left), a torpedo to 1 and 2, or 4 and 5; a taken round buzzed once. Three (session
 *   43's): left, down, right gave 1 to 3 and up buzzed. A spell, an item, a crew command, a main
 *   cannon and the special cannon's one C! round were run with the buttons in another order.
 */
static s32 skies_ship_round_button(s32 member, s32 round, s32 first, s32 last, s32 from, s32 to, s32 kind, s32 value)
{
    const s32 turn = party_count();
    u32 open = 0;
    s32 chosen;
    s32 i;

    if (!skies_battle_buttons()) {
        return round;
    }
    for (i = from; i <= to && i < 8; i++) {
        if (kind < 0 || ship_command_row_available(i, member, kind, value, to + 1) != 0) {
            open |= 1u << i;
        }
    }
    chosen = skies_battle_buttons_round(&pad_record_table[0]->pressed, turn, open);
    if (chosen >= 0) {
        pad_record_table[0]->pressed = 0x100;
        return chosen;
    }
    if (chosen == -2) { /* SKIES_ROUND_REFUSED */
        sound_effect_play(0xF, 1, 3);
    }
    skies_battle_buttons_rounds(member, first, last, turn, open);
    return round;
}

/* --- 0x80135BE8: adjust a multi-row selection's end with the pad --- */

static inline s32 member_allowance(s32 slot)
{
    s32 found;
    s32 allowance;
    s8 *stats;

    stats = (s8 *)(ship_party_record() + 0x238);
    allowance = -1;
    found = 0;
    if (stats != 0 && slot >= 0 && slot < 5 && stats[slot * 0x22 + 0x74] >= 0) {
        found = 1;
    }
    if (found != 0) {
        allowance = stats[slot * 0x22 + 0x7E];
    }
    return allowance;
}

static inline s32 ship_command_selection_adjust_endpoint_party_count(void)
{
    s32 count = 0;
    s8 *party = (s8 *)ship_party_record();

    if (party != 0) {
        for (count = 0; count < 4; count++) {
            if (party[count] < 0) {
                break;
            }
        }
    }
    return count;
}

/*
 * ship_command_selection_adjust_endpoint: adjust a multi-row selection's end with the pad.
 *
 * Game: counts the party, clears slots 1 and 3 on the start and current rows, redraws the column
 *   and moves the endpoint by pad bits 1 and 2.
 * In: as the decompiled source.
 * Out: as the decompiled source.
 * Side effects: writes the window cells.
 * Confirmed: read from the decompiled source; not traced in a run
 */
int ship_command_selection_adjust_endpoint(int first, int row, int column, int fallback)
{
    ShipChoiceGridSetSlotAndRowCommand mark_result;
    ShipChoiceGridSetSlotAndRowCommand clear_initial_first;
    ShipChoiceGridSetSlotAndRowCommand clear_initial_last;
    ShipChoiceGridSetSlotAndRowCommand clear_current_first;
    ShipChoiceGridSetSlotAndRowCommand clear_current_last;
    ShipChoiceGridSetSlotAndRowCommand mark_initial;
    int value;
    int flags;
    int mode;
    int count;
    int limit;
    int delta;

    count = ship_command_selection_adjust_endpoint_party_count();

    clear_initial_first.row = row;
    clear_initial_first.column = column;
    clear_initial_first.slot = 1;
    clear_initial_first.row_value = -1;
    clear_initial_first.value = -1;
    ship_choice_grid_set_slot_and_row(&clear_initial_first);

    clear_initial_last.row = row;
    clear_initial_last.column = column;
    clear_initial_last.slot = 3;
    clear_initial_last.row_value = -1;
    clear_initial_last.value = -1;
    ship_choice_grid_set_slot_and_row(&clear_initial_last);

    clear_current_first.row = fallback;
    clear_current_first.column = column;
    clear_current_first.slot = 1;
    clear_current_first.row_value = -1;
    clear_current_first.value = -1;
    ship_choice_grid_set_slot_and_row(&clear_current_first);

    clear_current_last.row = fallback;
    clear_current_last.column = column;
    clear_current_last.slot = 3;
    clear_current_last.row_value = -1;
    clear_current_last.value = -1;
    ship_choice_grid_set_slot_and_row(&clear_current_last);

    ship_command_column_replay(column, count);

    /* skies: --battle-buttons: a round's own button. The shot lands after it is fired, within
     * its reach and the two turns the grid shows. */
    value = member_allowance(first) + row;
    limit = count * 2 - 1;
    fallback = skies_ship_round_button(column, fallback, row, fallback, row + 1, value < limit ? value : limit, -1, 0);

    flags = pad_record_table[0]->pressed;
    mode = 0;
    if ((flags & 1) != 0) {
        mode = -1;
    }
    if ((flags & 2) != 0) {
        mode++;
    }

    value = member_allowance(first);
    count = ship_command_selection_adjust_endpoint_party_count();
    limit = count * 2;

    if (row + 1 < 0 || value - 1 < 0 || limit <= 0) {
        first = fallback;
    } else {
        first = limit - 1;
        if (value + row < first) {
            first = value + row;
        }
        delta = fallback + mode;
        delta = delta > 0 ? delta : 0;
        if (delta < first) {
            first = delta;
        }
        if (first < row + 1 || first >= limit) {
            first = fallback;
        }
    }

    if (first != fallback) {
        sound_effect_play(0xF, 1, 0);
    }

    mark_initial.row = row;
    mark_initial.column = column;
    mark_initial.slot = 1;
    mark_initial.row_value = 2;
    mark_initial.value = 0xD;
    ship_choice_grid_set_slot_and_row(&mark_initial);

    mark_result.row = first;
    mark_result.column = column;
    mark_result.slot = 3;
    mark_result.row_value = 0;
    mark_result.value = 0xC;
    ship_choice_grid_set_slot_and_row(&mark_result);

    return first;
}

/* --- 0x80135EBC: move the target cursor --- */

static inline void mark_current(ShipChoiceGridSetSlotAndRowCommand *command, int row_wide, int column)
{ s8 row = (s8)row_wide; /* skies: narrowed on entry, as on PowerPC */
    command->row = row;
    command->column = column;
    command->slot = 1;
    command->row_value = 0;
    command->value = 0xD;
    ship_choice_grid_set_slot_and_row(command);
}

/*
 * Clears the row markers of the current and next party rows, then steps the
 * current row from controller input (same search as ship_party_row_cursor_step's
 * find_target, with the party counts written as loops in this function) and
 * marks the new row.
 */
/*
 * ship_target_cursor_move: move the target cursor.
 *
 * Game: clears the four target commands, refreshes the target flags and steps the target by the
 *   pad, clamped to the party.
 * In: the state.
 * Out: none.
 * Side effects: writes the state and cells.
 * Confirmed: the decompiled source, which titles it so; not traced in a run
 */
void ship_target_cursor_move(ShipTargetCursorMoveState *state)
{
    ShipChoiceGridSetSlotAndRowCommand final_command;
    ShipChoiceGridSetSlotAndRowCommand first_command;
    ShipChoiceGridSetSlotAndRowCommand second_command;
    ShipChoiceGridSetSlotAndRowCommand third_command;
    ShipChoiceGridSetSlotAndRowCommand fourth_command;
    s32 current;
    s32 column;
    s32 next;
    s32 count;
    s32 mode;
    s32 row;
    s32 direction;
    s32 selected;
    s32 candidate;
    s32 step;
    s8 *party;
    s32 member_count;

    if (state == 0) {
        return;
    }

    count = 0;
    party = (s8 *)ship_party_record();
    if (party != 0) {
        for (count = 0; count < 4; count++) {
            if (party[count] < 0) {
                break;
            }
        }
    }

    column = state->mode;
    current = state->current;
    next = state->next;

    first_command.row = current;
    first_command.column = column;
    first_command.slot = 1;
    first_command.row_value = -1;
    first_command.value = -1;
    ship_choice_grid_set_slot_and_row(&first_command);

    second_command.row = current;
    second_command.column = column;
    second_command.slot = 3;
    second_command.row_value = -1;
    second_command.value = -1;
    ship_choice_grid_set_slot_and_row(&second_command);

    third_command.row = next;
    third_command.column = column;
    third_command.slot = 1;
    third_command.row_value = -1;
    third_command.value = -1;
    ship_choice_grid_set_slot_and_row(&third_command);

    fourth_command.row = next;
    fourth_command.column = column;
    fourth_command.slot = 3;
    fourth_command.row_value = -1;
    fourth_command.value = -1;
    ship_choice_grid_set_slot_and_row(&fourth_command);

    ship_command_column_replay(state->mode, count);
    state->current = skies_ship_round_button(state->mode, state->current, state->current, state->current, 0, count - 1, 4,
                                             state->row); /* skies: --battle-buttons */

    row = state->row;
    mode = state->mode;
    current = state->current;
    direction = 0;
    if ((pad_record_table[0]->pressed & 1) != 0) {
        direction = -1;
    }
    if ((pad_record_table[0]->pressed & 2) != 0) {
        direction++;
    }

    member_count = 0;
    party = (s8 *)ship_party_record();
    if (party != 0) {
        for (member_count = 0; member_count < 4; member_count++) {
            if (party[member_count] < 0) {
                break;
            }
        }
    }

    if (member_count <= 0) {
        selected = current;
    } else {
        selected = current + direction;
        selected = selected > 0 ? selected : 0;
        candidate = member_count - 1;
        if (selected < candidate) candidate = selected;
        step = direction > -1 ? direction : -1;
        step = step < 1 ? step : 1;
        if (step != 0) {
            while (candidate >= 0 && candidate < member_count &&
                   ship_command_row_available(candidate, mode, 4, row, member_count) == 0) {
                candidate += step;
            }
        }
        candidate = candidate > -1 ? candidate : -1;
        selected = member_count;
        if (candidate < selected) selected = candidate;
    }

    if (selected < 0 || selected >= member_count) {
        selected = current;
    }
    if (selected != current) {
        sound_effect_play(0xF, 1, 0);
    }

    state->current = selected;
    state->next = state->current + 1;
    ship_rank_panel_set_selection(state->current);

    mark_current(&final_command, state->current, state->mode);
}

/* --- 0x801361B8: initialise a pair of slot columns over a row range --- */

/*
 * ship_command_columns_init_range: initialise a pair of slot columns over a row range.
 *
 * Game: writes sentinels to slots 1 and 3 from row to the last row, computes the resulting row
 *   (ship_command_adjust_value_by_pad) and clears the unused rows.
 * In: as the decompiled source.
 * Out: as the decompiled source.
 * Side effects: writes the window cells.
 * Confirmed: read from the decompiled source; not traced in a run
 */
int ship_command_columns_init_range(int first, int row, int column, int last_row, int mode) {
    ShipChoiceGridSetSlotAndRowCommand fourth_command;
    ShipChoiceGridSetSlotAndRowCommand first_command;
    ShipChoiceGridSetSlotAndRowCommand second_command;
    ShipChoiceGridSetSlotAndRowCommand third_command;
    int result;
    int value;
    int current;

    for (current = row; current <= last_row; current++) {
        first_command.row = current;
        first_command.column = column;
        first_command.slot = 1;
        first_command.row_value = -1;
        first_command.value = -1;
        ship_choice_grid_set_slot_and_row(&first_command);

        second_command.row = current;
        second_command.column = column;
        second_command.slot = 3;
        second_command.row_value = -1;
        second_command.value = -1;
        ship_choice_grid_set_slot_and_row(&second_command);
    }

    if (skies_battle_buttons()) { /* skies: a round's own button, for the last it fires in */
        s32 to = row;
        while (to < 7 && ship_command_bound_selection(first, row, to + 1, 0, mode) == to + 1) {
            to++;
        }
        last_row = skies_ship_round_button(column, last_row, row, last_row, row, to, -1, 0);
    }
    result = ship_command_adjust_value_by_pad(first, row, last_row, mode);

    third_command.row = row;
    third_command.column = column;
    third_command.slot = 1;
    third_command.row_value = 2;
    third_command.value = 1;
    ship_choice_grid_set_slot_and_row(&third_command);

    switch (result - row) {
    case 0:
        value = 0x12;
        break;
    case 1:
        value = 0x13;
        break;
    case 2:
        value = 0x14;
        break;
    case 3:
        value = 0x15;
        break;
    default:
        value = 0x12;
        break;
    }

    fourth_command.row = row;
    fourth_command.column = column;
    fourth_command.slot = 3;
    fourth_command.row_value = 2;
    fourth_command.value = value;
    ship_choice_grid_set_slot_and_row(&fourth_command);

    {
        int next;
        for (next = row + 1; next <= result; next++) {
            ship_choice_grid_set_cell_value((s8)next, (s8)column, 0);
        }
    }

    return result;
}

/* --- 0x80136320: move the target cursor (menu variant) --- */

/* Item-menu cursor state: rows cursor_08..last_09 of column_02 are marked. */

static inline void set_mark(ShipChoiceGridSetSlotAndRowCommand *command, int row_wide, s32 column, int slot_wide, int value_wide, int row_value_wide)
{ s8 row = (s8)row_wide; s8 slot = (s8)slot_wide; s8 value = (s8)value_wide; s8 row_value = (s8)row_value_wide; /* skies: narrowed on entry, as on PowerPC */
    command->row = row;
    command->column = (s8)column;
    command->slot = slot;
    command->row_value = row_value;
    command->value = value;
    ship_choice_grid_set_slot_and_row(command);
}

/* Clear the marks of the selected rows, step the cursor in the input direction to
   the next row ship_command_row_available accepts (twin of ship_party_row_cursor_step), and mark the new row. */
/*
 * ship_target_cursor_move_variant: move the target cursor (menu variant).
 *
 * Game: the twin of ship_party_row_cursor_step: counts the party, refreshes the targets and steps by the pad.
 * In: the menu.
 * Out: none.
 * Side effects: writes the menu and cells.
 * Confirmed: the decompiled source, which titles it so; not traced in a run
 */
void ship_target_cursor_move_variant(ShipTargetCursorMoveVariantMenu *menu)
{
    ShipChoiceGridSetSlotAndRowCommand mark;
    ShipChoiceGridSetSlotAndRowCommand clear_first;
    ShipChoiceGridSetSlotAndRowCommand clear_last;
    s32 row;
    s32 column;
    s32 last;
    s32 count;
    s32 direction;
    s32 target;
    s32 limit;
    s32 clamped;
    s32 step;
    s32 result;
    s32 cursor;
    s32 cursor_column;
    s32 kind;
    s32 members;
    s8 *party;

    if (menu == 0) {
        return;
    }

    count = 0;
    party = ship_party_record();
    if (party != 0) {
        for (count = 0; count < 4; count++) {
            if (party[count] < 0) {
                break;
            }
        }
    }
    last = menu->last_09;
    column = menu->column_02;
    for (row = menu->cursor_08; row <= last; row++) {
        set_mark(&clear_first, row, column, 1, -1, -1);
        set_mark(&clear_last, row, column, 3, -1, -1);
    }
    ship_command_column_replay(menu->column_02, count);
    menu->cursor_08 = skies_ship_round_button(menu->column_02, menu->cursor_08, menu->cursor_08, menu->cursor_08, 0, count - 1,
                                              4, menu->kind_04); /* skies: --battle-buttons */

    kind = menu->kind_04;
    cursor_column = menu->column_02;
    cursor = menu->cursor_08;
    direction = 0;
    if ((pad_record_table[0]->pressed & 1) != 0) {
        direction = -1;
    }
    if ((pad_record_table[0]->pressed & 2) != 0) {
        direction++;
    }
    members = 0;
    party = ship_party_record();
    if (party != 0) {
        for (members = 0; members < 4; members++) {
            if (party[members] < 0) {
                break;
            }
        }
    }
    if (members <= 0) {
        result = cursor;
    } else {
        target = cursor + direction;
        target = (target > 0) ? target : 0;
        limit = members - 1;
        if (target < limit) {
            limit = target;
        }
        clamped = -1;
        if (direction > -1) {
            clamped = direction;
        }
        step = (clamped < 1) ? clamped : 1;
        if (step != 0) {
            while (limit >= 0 && limit < members &&
                   ship_command_row_available(limit, cursor_column, 4, kind, members) == 0) {
                limit += step;
            }
        }
        clamped = -1;
        if (limit > -1) {
            clamped = limit;
        }
        result = members;
        if (clamped < members) {
            result = clamped;
        }
    }
    if (result < 0 || result >= members) {
        result = cursor;
    }
    if (result != cursor) {
        sound_effect_play(0xF, 1, 0);
    }
    menu->cursor_08 = (s8)result;
    menu->last_09 = menu->cursor_08;
    ship_rank_panel_set_selection(menu->cursor_08);
    set_mark(&mark, menu->cursor_08, menu->column_02, 1, 1, 0);
}

/* --- 0x801365D8: step a party row cursor and redraw the markers --- */

static inline s32 ship_party_row_cursor_step_party_count(void)
{
    s32 count;
    s8 *party;
    count = 0;
    party = (s8 *)ship_party_record();

    if (party != 0) {
        for (count = 0; count < 4; count++) {
            if (party[count] < 0) {
                break;
            }
        }
    }
    return count;
}

static inline int find_target(int current, int column, int kind, int member, int direction)
{
    int candidate;
    int result;
    int count;
    int value;
    count = ship_party_row_cursor_step_party_count();
    if (count <= 0) {
        result = current;
    } else {
        value = current + direction;
        value = value > 0 ? value : 0;
        candidate = count - 1;
        if (value < candidate) {
            candidate = value;
        }
        value = direction > -1 ? direction : -1;
        direction = 1;
        if (value < direction) {
            direction = value;
        }
        if (direction != 0) {
            while (candidate >= 0 && candidate < count &&
                   ship_command_row_available(candidate, column, kind, member, count) == 0) {
                candidate += direction;
            }
        }
        value = candidate > -1 ? candidate : -1;
        result = count;
        if (value < result) {
            result = value;
        }
    }
    if (result < 0 || result >= count) {
        result = current;
    }
    return result;
}

static inline int input_direction(void)
{
    int flags;
    int direction;
    flags = pad_record_table[0]->pressed;
    direction = 0;
    if (flags & 1) {
        direction = -1;
    }
    if (flags & 2) {
        direction++;
    }
    return direction;
}

/*
 * ship_party_row_cursor_step: step a party row cursor and redraw the markers.
 *
 * Game: the per-frame step of the slot pickers.
 * In: as the decompiled source.
 * Out: as the decompiled source.
 * Side effects: writes the cells.
 * Confirmed: read from the decompiled source; not traced in a run
 */
int ship_party_row_cursor_step(int current, int column, int kind, int member, int marker)
{
    ShipChoiceGridSetSlotAndRowCommand mark_result;
    ShipChoiceGridSetSlotAndRowCommand clear_first;
    ShipChoiceGridSetSlotAndRowCommand clear_last;
    int result;
    int count;

    count = ship_party_row_cursor_step_party_count();
    clear_first.row = current;
    clear_first.column = column;
    clear_first.slot = 1;
    clear_first.row_value = -1;
    clear_first.value = -1;
    ship_choice_grid_set_slot_and_row(&clear_first);
    clear_last.row = current;
    clear_last.column = column;
    clear_last.slot = 3;
    clear_last.row_value = -1;
    clear_last.value = -1;
    ship_choice_grid_set_slot_and_row(&clear_last);
    ship_command_column_replay(column, count);
    current = skies_ship_round_button(column, current, current, current, 0, count - 1, kind, member); /* skies: --battle-buttons */
    result = find_target(current, column, kind, member, input_direction());
    if (result != current) {
        sound_effect_play(15, 1, 0);
    }
    ship_rank_panel_set_selection((s8)result);
    mark_result.row = result;
    mark_result.column = column;
    mark_result.slot = 1;
    mark_result.row_value = 0;
    mark_result.value = marker;
    ship_choice_grid_set_slot_and_row(&mark_result);
    return result;
}

/* --- 0x80136848: move a party slot's kind-4 command into a reserve slot --- */

/* Accepted ship_command_slot_clear body: clear slot `slot` (-4..3) to -1. */
static inline void clear_slot(s32 target) {
    s32 offset;
    s32 value;

    if (target < -4) {
        return;
    }

    if (target >= 4) {
        return;
    }

    offset = target * 5;
    value = -1;
    ((s8 *)&ship_command_window)[offset + 0x14] = value;
    ((s8 *)&ship_command_window)[offset + 0x15] = value;
    ((s8 *)&ship_command_window)[offset + 0x16] = value;
    ((s8 *)&ship_command_window)[offset + 0x17] = value;
    ((s8 *)&ship_command_window)[offset + 0x18] = value;
}

/* Copy the 5-byte slot `index` (0..3) into slot `target` (-4..-1) and shift its
   last field by `delta` unless it is unset (-1). */
static inline void move_slot(s32 index, s32 target, s32 delta) {
    s32 from;
    s32 to;
    s8 *count;
    s8 *source;
    s8 *destination;

    if (index >= 0 && index < 4 && target >= -4 && target < 0) {
        from = (index + 4) * 5;
        to = (target + 4) * 5;
        source = &((s8 *)&ship_command_window)[from];
        destination = &((s8 *)&ship_command_window)[to];
        *(u32 *)destination = *(u32 *)source;
        destination[4] = source[4];
        count = destination + 4;
        if (destination[4] != -1) {
            *count += delta;
        }
    }
}

/*
 * ship_party_slot_move_to_reserve: move a party slot's kind-4 command into a reserve slot.
 *
 * Game: for index 0 to 3 and target -4 to -1, as the decompiled source. The command window is the table
 *   of 5-byte entries (kind, row, value, extra, last) at ship_command_window +0x14, slots -4 to 3.
 * In: index, target.
 * Out: as the decompiled source.
 * Side effects: writes the window.
 * Confirmed: the decompiled source, which titles it so; not traced in a run
 */
void ship_party_slot_move_to_reserve(s32 index, s32 target)
{
    s32 member;
    s32 level;
    s32 delta;

    if (index >= 0 && index < 4 && target >= -4 && target < 0) {
        if (((s8 *)&ship_command_window)[0x14 + index * 5] != 4) {
            clear_slot(target);
        } else {
            member = ((s8 *)&ship_command_window)[0x16 + index * 5];
            level = member_level(member);
            delta = target - index;
            if (((s8 *)&ship_command_window)[0x18 + index * 5] == -1 ||
                ((s8 *)&ship_command_window)[0x18 + index * 5] - delta < 0 ||
                (level != 1 && level != 2)) {
                clear_slot(target);
            } else {
                move_slot(index, target, delta);
            }
        }
    }
}

/* --- 0x80136A28: record a command in the window --- */

/*
 * ship_command_record_placement: record a command in the window.
 *
 * Game: picks the first free party slot, asks ship_command_row_available and on success writes kind, row, value,
 *   extra and last into the column's entry, marks the display cell and refreshes. The command
 *   window is the table of 5-byte entries (kind, row, value, extra, last) at ship_command_window +0x14,
 *   slots -4 to 3.
 * In: row, column, kind, value, extra, last.
 * Out: as the decompiled source.
 * Side effects: writes the window.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_command_record_placement(s32 row, s32 column, s32 kind, s32 value, s32 extra, s32 last)
{
    s32 slot = 0;
    u8 *state;
    s32 offset;

    state = ship_party_record();
    if (state != 0) {
        for (slot = 0; slot < 4; slot++) {
            if ((s8)state[slot] < 0) {
                break;
            }
        }
    }
    if (ship_command_row_available(column, row, kind, value, slot) != 0) {
        offset = column * 5;
        ((s8 *)&ship_command_window)[offset + 0x14] = kind;
        ((s8 *)&ship_command_window)[offset + 0x15] = row;
        ((s8 *)&ship_command_window)[offset + 0x16] = value;
        ((s8 *)&ship_command_window)[offset + 0x17] = extra;
        ((s8 *)&ship_command_window)[offset + 0x18] = last;
    }
    ship_choice_grid_set_cell_value(column, row, 2);
    ship_command_window_mark_target_cells();
}

/* --- 0x80136B10: copy the party selection bytes --- */

/*
 * ship_party_selection_copy: copy the party selection bytes.
 *
 * Game: copies up to four non-negative bytes of the party record, filling the rest with -1.
 * In: output, source.
 * Out: the count.
 * Side effects: writes the output.
 * Confirmed: read from the decompiled source; not traced in a run
 */
int ship_party_selection_copy(s8 *output)
{
    int result = 0;
    s8 *source = (s8 *)ship_party_record();
    if (output != 0 && source != 0) {
        int index;
        for (index = 0; index < 4; index++) {
            int value = source[index];
            if (value < 0) break;
            output[index] = value;
        }
        result = index;
        while (index < 4) {
            output[index] = -1;
            index++;
        }
    }
    return result;
}

/* --- 0x80136C14: decide whether a listed option can be chosen with the budget --- */

static inline s32 list_spell(s8 *list, s32 index)
{
    s32 result = 22;
    s32 valid = index >= 0 && index < 6;

    if (valid) {
        result = list[index];
    }
    return result;
}

static inline s32 valid_spell(s32 id)
{
    return id >= 0 && id < 22;
}

static inline s32 spell_learned(s32 id)
{
    s32 learned = 0;
    u8 *stats = ship_party_record() + 0x238;

    if (stats != 0 && valid_spell(id)) {
        learned = *(u32 *)(stats + 0x58) & (1 << id);
        learned = learned != 0;
    }
    return learned;
}

static inline s32 spell_enabled(CrewRecord *spell)
{
    s32 enabled = 0;

    if (spell != 0 && spell->ship_effect >= 0) {
        enabled = 1;
    }
    return enabled;
}

static inline s32 spell_cost(CrewRecord *spell)
{
    s32 cost = 100;

    if (spell != 0) {
        cost = spell->ship_sp;
    }
    return cost;
}

static inline s32 ship_option_can_choose_party_count(void)
{
    s32 count = 0;
    s8 *party = (s8 *)ship_party_record();

    if (party != 0) {
        for (count = 0; count < 4; count++) {
            if (party[count] < 0) {
                break;
            }
        }
    }
    return count;
}

static inline s32 find_caster(s32 first, s32 last, s32 id)
{
    s32 result = -1;

    if (first >= -4 && last < 4) {
        for (result = first; result <= last; result++) {
            if (((s8 *)&ship_command_window)[0x14 + result * 5] == 7 &&
                id == ((s8 *)&ship_command_window)[0x16 + result * 5]) {
                break;
            }
        }
    }
    return result;
}

static inline s32 spell_queued(s32 id)
{
    s32 queued = 1;
    s32 count = ship_option_can_choose_party_count();
    s32 index = -1;

    if (count > 0 && count <= 4) {
        index = find_caster(0, count - 1, id);
    }
    if (index >= 0 && index == count) {
        queued = 0;
    }
    return queued;
}

static inline s32 spell_usable(s8 *list, s32 index)
{
    s32 usable = 0;
    s32 id = list_spell(list, index);

    if (valid_spell(id)) {
        if (spell_learned(id)) {
            usable = 1;
        }
    }
    return usable;
}

static inline s32 spell_available(s8 *list, s32 index)
{
    s32 enabled = 0;
    CrewRecord *table = crew_records;
    s32 id = list_spell(list, index);

    if (valid_spell(id)) {
        if (spell_enabled(table + id)) {
            enabled = 1;
        }
    }
    return enabled;
}

static inline s32 spell_blocked(s32 id)
{
    s32 blocked = 1;
    u8 *stats = ship_party_record() + 0x238;

    if (stats != 0) {
        if (valid_spell(id)) {
            if (spell_learned(id)) {
                if ((*(u32 *)(stats + 0x5C) & (1 << id)) == 0) {
                    if (!spell_queued(id)) {
                        blocked = 0;
                    }
                }
            }
        }
    }
    return blocked;
}

static inline s32 list_blocked(s8 *list, s32 index)
{
    s32 blocked = 1;
    s32 id = list_spell(list, index);

    if (valid_spell(id)) {
        if (!spell_blocked(id)) {
            blocked = 0;
        }
    }
    return blocked;
}

static inline s32 list_cost(s8 *list, s32 index)
{
    CrewRecord *table = crew_records;
    s32 cost = 100;
    s32 id = list_spell(list, index);

    if (valid_spell(id)) {
        cost = spell_cost(table + id);
    }
    return cost;
}

/*
 * ship_option_can_choose: decide whether a listed option can be chosen with the budget.
 *
 * Game: sets the row enable flags ship_option_page_publish shows. The options are the 22 entries of
 *   crew_records (0x24 bytes: enabled +0x16, cost +0x17), owned by the mask at party stats +0x58.
 * In: slots, index, context.
 * Out: 1 or 0.
 * Side effects: none.
 * Confirmed: read from the decompiled source; not traced in a run
 */
s32 ship_option_can_choose(s8 *list, s32 index, s32 budget)
{
    s32 result = 0;

    if (list != 0) {
        if (spell_usable(list, index)) {
            if (spell_available(list, index)) {
                if (!list_blocked(list, index)) {
                    if (budget >= list_cost(list, index)) {
                        result = 1;
                    }
                }
            }
        }
    }
    return result;
}

/* --- 0x80136FDC: record a kind-7 command for a listed option --- */

/*
 * ship_option_record_placement: record a kind-7 command for a listed option.
 *
 * Game: takes values[index] for index 0 to 5 (default 0x16) and calls ship_command_record_placement with kind 7 when
 *   valid.
 * In: as the decompiled source.
 * Out: none.
 * Side effects: writes the window.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_option_record_placement(void *first, void *second, s8 *values, int index) {
    int value = 0x16;
    int in_range = 0;

    if (index >= 0 && index < 6) {
        in_range = 1;
    }

    if (in_range != 0) {
        value = values[index];
    }

    in_range = 0;
    if (value >= 0 && value < 0x16) {
        in_range = 1;
    }

    if (in_range != 0) {
        ((void (*)(void *, void *, int, int, int, int))ship_command_record_placement)(first, second, 7, value, -1, -1);
    }
}

/* --- 0x80137058: select a listed option and run the target navigation --- */

/*
 * ship_option_select_and_navigate: select a listed option and run the target navigation.
 *
 * Game: looks the option up (default 0x16) and delegates.
 * In: as the decompiled source.
 * Out: the selected row.
 * Side effects: none.
 * Confirmed: read from the decompiled source; not traced in a run
 */
int ship_option_select_and_navigate(int current, int column, s8 *values, int index) {
    int value = 0x16;
    int in_range = 0;

    if (index >= 0 && index < 6) {
        in_range = 1;
    }

    if (in_range != 0) {
        value = values[index];
    }

    return ship_party_row_cursor_step(current, column, 7, value, 0xE);
}

/* --- 0x801370B0: navigate the option menu --- */

static inline s32 ship_option_menu_navigate_item_enabled(s32 index)
{
    ShipOptionMenuNavigateQuery query;
    s32 valid;

    query.enabled = 0;
    query.state = ship_party_record() + 0x238;
    if (query.state != 0) {
        valid = 0;
        if (index >= 0 && index < 0x16) {
            valid = 1;
        }
        if (valid != 0) {
            query.enabled = ((*(u32 *)(query.state + 0x58) & (1 << index)) != 0);
        }
    }
    return query.enabled;
}

static inline s32 wrap_slot(s32 cursor)
{
    if (cursor < 0) {
        cursor = 5;
    }
    if (cursor > 5) {
        cursor = 0;
    }
    return cursor;
}

static inline s32 find_slot(ShipOptionMenuNavigateMenu *menu, s32 cursor, s32 step)
{
    s32 i;

    for (i = 0; i < 6; i++) {
        if (menu->slots_10[cursor] >= 0) {
            break;
        }
        cursor = wrap_slot(cursor + step);
    }
    return cursor;
}

static inline s32 next_cursor(ShipOptionMenuNavigateMenu *menu)
{
    s32 direction;
    s32 cursor;
    s32 step;

    direction = 0;
    cursor = menu->cursor_07;
    if ((((ShipOptionMenuNavigateRecord *)&pad_inputs)[active_pad_index].buttons_0C & 8) != 0) {
        direction = -1;
    }
    if ((((ShipOptionMenuNavigateRecord *)&pad_inputs)[active_pad_index].buttons_0C & 4) != 0) {
        direction++;
    }
    cursor = wrap_slot(cursor + direction);
    step = direction > -1 ? direction : -1;
    step = step < 1 ? step : 1;
    if (step != 0) {
        cursor = find_slot(menu, cursor, step);
    }
    return cursor;
}

static inline s32 next_page(ShipOptionMenuNavigateMenu *menu)
{
    s32 direction;
    s32 current;
    s32 count;
    s32 index;
    s32 page;
    s32 pages;
    s32 last;

    direction = 0;
    current = menu->page_06;
    if ((((ShipOptionMenuNavigateRecord *)&pad_inputs)[active_pad_index].buttons_0C & 1) != 0) {
        direction = -1;
    }
    if ((((ShipOptionMenuNavigateRecord *)&pad_inputs)[active_pad_index].buttons_0C & 2) != 0) {
        direction++;
    }
    count = 0;
    index = 0;
    page = current + direction;
    pages = 1;
    for (; index < 0x16; index++) {
        if (ship_option_menu_navigate_item_enabled(index) != 0) {
            count++;
        }
    }
    if (count != 0) {
        pages = (count + 5) / 6;
    }
    last = pages - 1;
    if (page < 0) {
        page = last;
    }
    if (page > last) {
        page = 0;
    }
    return page;
}

/*
 * ship_option_menu_navigate: navigate the option menu.
 *
 * Game: left and right step the cursor with wrap over six slots to the next non-empty one, as the
 *   decompiled source; state 2 of ship_command_menu_option.
 * In: the menu.
 * Out: none.
 * Side effects: writes the menu.
 * Confirmed: the decompiled source, which titles it so; not traced in a run
 */
void ship_option_menu_navigate(ShipOptionMenuNavigateMenu *menu)
{
    s32 cursor;
    s32 page;

    if (menu == 0) {
        return;
    }
    cursor = next_cursor(menu);
    ship_battle_list_set_highlighted_row(cursor);
    if (menu->cursor_07 != cursor) {
        if (menu != 0) {
            menu->flag_0A = 0;
        }
        ship_name_caption_set_hidden(1);
        menu->cursor_07 = cursor;
        sound_effect_play(0xF, 1, 0);
        return;
    }
    page = next_page(menu);
    if (menu->page_06 != page) {
        menu->page_06 = page;
        ship_option_page_collect(menu->slots_10, menu->page_06);
        cursor = find_slot(menu, wrap_slot(menu->cursor_07), -1);
        menu->cursor_07 = cursor;
        ship_option_page_publish(menu->value_16, menu->page_06, menu->slots_10);
        if (menu != 0) {
            menu->flag_0A = 0;
        }
        ship_name_caption_set_hidden(1);
        sound_effect_play(0xF, 1, 0);
    }
}

/* --- 0x80137414: collect one six-entry page of owned options --- */

/*
 * ship_option_page_collect: collect one six-entry page of owned options.
 *
 * Game: skips page * 6 set bits of the 22-bit mask and writes the next six indices, -1 for the
 *   rest.
 * In: output, page.
 * Out: the count.
 * Side effects: writes the output.
 * Confirmed: read from the decompiled source; not traced in a run
 */
s32 ship_option_page_collect(s8 *output, s32 page)
{
    s32 remaining;
    s32 index;
    s32 count;
    s32 valid;
    s32 result = 0;

    if (output != 0) {
        remaining = page * 6;
        index = 0;
        while (index < 0x16 && remaining > 0) {
            ShipOptionMenuNavigateQuery query;

            query.enabled = 0;
            query.state = ship_party_record() + 0x238;
            if (query.state != 0) {
                valid = 0;
                if (index >= 0 && index < 0x16) {
                    valid = 1;
                }
                if (valid != 0) {
                    query.enabled =
                        ((*(u32 *)(query.state + 0x58) & (1 << index)) != 0);
                }
            }
            if (query.enabled != 0) {
                remaining--;
            }
            index++;
        }

        count = 0;
        while (index < 0x16 && count < 6) {
            ShipOptionMenuNavigateQuery query;

            query.enabled = 0;
            query.state = ship_party_record() + 0x238;
            if (query.state != 0) {
                valid = 0;
                if (index >= 0 && index < 0x16) {
                    valid = 1;
                }
                if (valid != 0) {
                    query.enabled =
                        ((*(u32 *)(query.state + 0x58) & (1 << index)) != 0);
                }
            }
            if (query.enabled != 0) {
                output[count] = index;
                count++;
            }
            index++;
        }

        result = count;
        while (count < 6) {
            output[count] = -1;
            count++;
        }
    }

    return result;
}

/* --- 0x801375A0: publish the six option rows --- */

static inline void initialize(CrewRecord **entries, s8 *values, s8 *types, s8 *flags) {
    s32 i;
    if (entries == 0)
        return;
    if (values == 0)
        return;
    if (types == 0)
        return;
    if (flags == 0)
        return;
    for (i = 0; i < 6; i++) {
        entries[i] = 0;
        values[i] = -1;
        types[i] = -1;
        flags[i] = 0;
    }
}
static inline s32 get_slot(s8 *slots, s32 index) {
    s32 result = 22;
    s32 valid = index >= 0 && index < 6;
    if (valid)
        result = slots[index];
    return result;
}
static inline s32 valid_entry(s32 index) { return index >= 0 && index < 22; }
static inline s32 get_value(CrewRecord *entry) {
    s32 value = 100;
    if (entry)
        value = entry->ship_sp;
    return value;
}
static inline s32 get_mask(s8 *flags) {
    s32 mask = 0;
    s32 i;
    if (flags != 0) {
        for (i = 5; i >= 0; i--) {
            mask <<= 1;
            mask |= flags[i];
        }
    }
    return mask;
}
/*
 * ship_option_page_publish: publish the six option rows.
 *
 * Game: fills descriptor, cost, type 12 and availability (ship_option_can_choose) for each slot. The options
 *   are the 22 entries of crew_records (0x24 bytes: enabled +0x16, cost +0x17), owned by the mask
 *   at party stats +0x58.
 * In: as the decompiled source.
 * Out: none.
 * Side effects: writes the menu rows.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_option_page_publish(s32 context, int page_wide, s8 *slots) { s8 page = (s8)page_wide; /* skies: narrowed on entry, as on PowerPC */
    CrewRecord *entries[6];
    s8 values[6];
    s8 types[6];
    s8 flags[6];
    s32 i, mask;
    CrewRecord *table = crew_records;
    initialize(entries, values, types, flags);
    for (i = 0; i < 6; i++) {
        s32 index = get_slot(slots, i);
        if (valid_entry(index)) {
            CrewRecord *entry = &table[index];
            entries[i] = entry;
            values[i] = get_value(entry);
            types[i] = 12;
            flags[i] = ship_option_can_choose(slots, i, context) != 0;
        }
    }
    mask = get_mask(flags);
    ship_battle_list_copy_row_entries((void **)entries);
    ship_battle_list_copy_row_values(values);
    ship_battle_list_copy_row_icons(types);
    ship_battle_list_set_row_mask((s8)mask);
    ship_battle_list_set_byte_08(page);
}

/* --- 0x801377C0: command menu for the 22 listed options --- */

static inline s32 option_at(s8 *values, s32 index)
{
    s32 value;
    s32 valid;

    value = 0x16;
    valid = 0;
    if (index >= 0 && index < 6) {
        valid = 1;
    }
    if (valid != 0) {
        value = values[index];
    }
    return value;
}

static inline s32 option_valid(s32 value)
{
    s32 valid;

    valid = 0;
    if (value >= 0 && value < 0x16) {
        valid = 1;
    }
    return valid;
}

static inline s32 option_owned(s32 value)
{
    ShipCommandMenuOptionAvailability *availability;
    s32 owned;

    owned = 0;
    availability = (ShipCommandMenuOptionAvailability *)(ship_party_record() + 0x238);
    if (availability != 0) {
        if (option_valid(value) != 0) {
            owned = (availability->mask & (1 << value)) != 0;
        }
    }
    return owned;
}

static inline s32 owned_count(void)
{
    s32 count;
    s32 index;

    count = 0;
    index = count;
    do {
        if (option_owned(index) != 0) {
            count++;
        }
        index++;
    } while (index < 0x16);
    return count;
}

static inline s32 page_count(void)
{
    s32 count;
    s32 pages;

    pages = 1;
    count = owned_count();
    if (count != 0) {
        pages = (count + 5) / 6;
    }
    return pages;
}

static inline s32 selection_owned(ShipCommandMenuOptionMenuState *data)
{
    s32 available;
    s32 value;

    available = 0;
    value = option_at(data->values, data->selection);
    if (option_valid(value) != 0) {
        if (option_owned(value) != 0) {
            available = 1;
        }
    }
    return available;
}

static inline s32 definition_cost(CrewRecord *definition)
{
    s32 cost;

    cost = 0x64;
    if (definition != 0) {
        cost = definition->ship_sp;
    }
    return cost;
}

static inline s32 selection_cost(ShipCommandMenuOptionMenuState *data)
{
    CrewRecord *definitions;
    s32 cost;
    s32 value;

    definitions = crew_records;
    cost = 0x64;
    value = option_at(data->values, data->selection);
    if (option_valid(value) != 0) {
        cost = definition_cost(&definitions[value]);
    }
    return cost;
}

static inline s32 ship_command_menu_option_party_count(void)
{
    s32 count;
    u8 *party;

    count = 0;
    party = ship_party_record();
    if (party != 0) {
        for (count = 0; count < 4; count++) {
            if ((s8)party[count] < 0) {
                break;
            }
        }
    }
    return count;
}

static inline s32 party_size(void)
{
    return ship_command_menu_option_party_count();
}

static inline void hide_details(ShipCommandMenuOptionMenuState *data)
{
    if (data != 0) {
        data->active = 0;
    }
    ship_name_caption_set_hidden(1);
}

static inline void show_details(ShipCommandMenuOptionMenuState *data)
{
    s32 slot;
    s32 side;
    s32 value;
    void *name;

    name = 0;
    if (data != 0) {
        slot = data->selection;
        side = slot >= 3;
        if (selection_owned(data) != 0) {
            value = option_at(data->values, data->selection);
            if (option_valid(value) != 0) {
                name = crew_help_texts[value];
            }
        }
        if (name == 0) {
            name = &(*(u8 *)&ship_blank_name_text);
        }
        ((void (*)(s32))ship_name_caption_set_side)((s8)side);
        ship_name_caption_set_text(name);
    }
    if (data != 0) {
        data->active = 1;
    }
    ship_name_caption_set_hidden(0);
}

static inline s32 close_details(ShipCommandMenuOptionMenuState *data)
{
    s32 closed;

    closed = 0;
    if ((pad_record_table[0]->pressed & 0xF0F) != 0) {
        hide_details(data);
        sound_effect_play(0xF, 1, 7);
        closed = 1;
    }
    return closed;
}

static inline s32 first_target(ShipCommandMenuOptionMenuState *data, s32 option)
{
    s32 count;
    s32 player;
    s32 slot;
    s32 value;

    player = data->player;
    count = ship_command_menu_option_party_count();
    for (slot = 0; slot >= 0 && slot < count &&
                   ship_command_row_available(slot, player, 7, option, count) == 0;
         slot++) {
    }
    value = slot > -1 ? slot : -1;
    value = value < count ? value : count;
    if (value < 0 || value >= count) {
        value = -1;
    }
    return value;
}

static inline void set_first_target(ShipCommandMenuOptionMenuState *data, s32 option)
{
    data->opponent = first_target(data, option);
}

static inline void show_list(ShipCommandMenuOptionMenuState *data)
{
    s32 selected;
    s32 page;
    s32 amount;

    selected = data->selection;
    page = data->page;
    amount = data->amount;
    ship_battle_list_set_kind(3);
    ship_battle_list_set_flag_07((s8)page_count());
    ship_battle_list_set_flag_31(1);
    ((void (*)(s32))ship_battle_list_set_highlighted_row)(selected);
    ship_battle_list_set_sprite_mask(0);
    ship_battle_list_set_selected_tab(0);
    ship_option_page_publish(amount, page, data->values);
}

static inline void reset_targets(ShipCommandMenuOptionMenuState *data, s32 count)
{
    ShipCommandMenuOptionSelectionRequest secondary;
    ShipCommandMenuOptionSelectionRequest primary;

    if (data != 0) {
        s32 player;
        s32 opponent;

        player = data->player;
        opponent = data->opponent;
        primary.value = opponent;
        primary.player = player;
        primary.mode = 1;
        primary.second = -1;
        primary.first = -1;
        ship_choice_grid_set_slot_and_row(&primary);
        secondary.value = opponent;
        secondary.player = player;
        secondary.mode = 3;
        secondary.second = -1;
        secondary.first = -1;
        ship_choice_grid_set_slot_and_row(&secondary);
        ship_command_column_replay(data->player, count);
        hide_details(data);
    }
}

static inline void clear_targets(ShipCommandMenuOptionMenuState *data)
{
    s32 count;

    count = party_size();
    reset_targets(data, count);
}

/*
 * ship_command_menu_option: command menu for the 22 listed options.
 *
 * Game: a seven-state machine, update handler 7 of ship_command_update_handlers: fills the page, navigates,
 *   confirms and records the kind-7 command. The options are the 22 entries of crew_records (0x24
 *   bytes: enabled +0x16, cost +0x17), owned by the mask at party stats +0x58.
 * In: the page record.
 * Out: 0 while running, else as the decompiled source.
 * Side effects: writes the menu and window.
 * Confirmed: the decompiled source, which titles it so; not traced in a run
 */
s32 ship_command_menu_option(ShipCommandMenuOptionMenuState *data)
{
    PadRecord *input;
    s32 option;
    s32 result;
    s32 cost;

    result = 0;

    switch (data->state) {
    case 0:
        data->state = 1;
    case 1:
        ship_option_page_collect(data->values, data->page);
        show_list(data);
        ship_battle_list_set_hidden(0);
        ship_rank_panel_set_selection(-1);
        hide_details(data);
        data->state = 2;

    case 2:
        ship_option_menu_navigate(data);
        input = pad_record_table[0];
        if ((input->pressed & 0x200) != 0) {
            ship_battle_list_set_hidden(1);
            hide_details(data);
            sound_effect_play(0xF, 1, 7);
            result = 1;
        } else if ((input->pressed & 0x100) != 0) {
            if (ship_option_can_choose(data->values, data->selection, data->amount) == 0) {
                sound_effect_play(0xF, 1, 3);
            } else {
                ship_grid_panel_set_byte_02(0);
                ship_status_gauge_set_target(data->amount - selection_cost(data));
                sound_effect_play(0xF, 1, 2);
                data->state = 4;
            }
        } else if ((input->pressed & 0x400) != 0) {
            if (selection_owned(data) != 0) {
                show_details(data);
                sound_effect_play(0xF, 1, 6);
                data->state = 3;
            }
        }
        break;

    case 3:
        if (close_details(data) != 0) {
            data->state = 2;
        }
        break;

    case 4:
        option = option_at(data->values, data->selection);
        set_first_target(data, option);
        data->state = 5;

    case 5:
        data->opponent = ship_option_select_and_navigate(data->opponent, data->player,
                                     data->values, data->selection);
        input = pad_record_table[0];
        if ((input->pressed & 0x200) != 0) {
            ship_status_gauge_set_target(data->amount);
            clear_targets(data);
            ship_rank_panel_set_selection(-1);
            ship_grid_panel_set_byte_02(1);
            sound_effect_play(0xF, 1, 7);
            data->state = 1;
        } else if ((input->pressed & 0x100) != 0) {
            if (ship_option_can_choose(data->values, data->selection, data->amount) == 0) {
                sound_effect_play(0xF, 1, 3);
            } else {
                ((void (*)(s32, s32, s8 *, s32))ship_option_record_placement)(data->player, data->opponent, data->values,
                            data->selection);
                ship_rank_panel_set_selection(-1);
                ship_grid_panel_set_byte_02(1);
                sound_effect_play(0xF, 1, 2);
                data->state = 6;
            }
        }
        break;

    case 6:
        ship_battle_list_set_hidden(1);
        cost = selection_cost(data);
        if (data != 0 && cost > 0 && cost != 0x64) {
            data->amount -= cost;
            data->costs[data->player] = cost;
            ship_status_gauge_set_target(data->amount);
        }
        hide_details(data);
        result = 2;
        break;
    }

    return result;
}

/* --- 0x801380D4: command-page enter handler 7 --- */

/* Command-page enter handler, ship_command_page_handlers[7]: reset the page step byte
   +1 and return 2. */
/*
 * ship_command_page_enter_7: command-page enter handler 7.
 *
 * Game: entry 7 of ship_command_page_handlers: clears the page's step byte (+1) and returns 2.
 * In: the page.
 * Out: 2.
 * Side effects: writes the page.
 * Confirmed: read from the decompiled source; not traced in a run
 */
int ship_command_page_enter_7(unsigned char *page) {
    page[1] = 0;
    return 2;
}

/* --- 0x801380E4: record a kind-6 command --- */

/* Record a kind-6 command entry through ship_command_record_placement (entry column, byte 1 =
   row). */
/*
 * ship_command_record_kind6: record a kind-6 command.
 *
 * Game: calls ship_command_record_placement(row, column, 6, -1, -1, -1).
 * In: row, column.
 * Out: none.
 * Side effects: writes the window.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_command_record_kind6(int row, int column) {
    ship_command_record_placement(row, column, 6, -1, -1, -1);
}

/* --- 0x80138114: command menu: pick a party slot (kind 6) --- */

static inline s32 first_free_slot(ShipCommandMenuPickSlotKind6Menu *menu)
{
    s32 count;
    s32 slot;
    s32 column;
    s32 value;
    u8 *party;

    column = menu->column_02;
    count = 0;
    party = ship_party_record();
    if (party != 0) {
        for (count = 0; count < 4; count++) {
            if ((s8)party[count] < 0) {
                break;
            }
        }
    }
    for (slot = 0; slot >= 0 && slot < count && ship_command_row_available(slot, column, 6, 0, count) == 0; slot++) {
    }
    value = slot > -1 ? slot : -1;
    value = value < count ? value : count;
    if (value < 0 || value >= count) {
        value = -1;
    }
    return value;
}

/*
 * ship_command_menu_pick_slot_kind6: command menu: pick a party slot (kind 6).
 *
 * Game: a three-state picker, update handler 5: steps the row cursor and records the kind-6
 *   command on confirm.
 * In: the page record.
 * Out: 0 while active, 1 on confirm, 2 when finished.
 * Side effects: writes the menu and window.
 * Confirmed: the decompiled source, which titles it so; not traced in a run
 */
s32 ship_command_menu_pick_slot_kind6(ShipCommandMenuPickSlotKind6Menu *menu)
{
    s32 result;
    ShipChoiceGridSetSlotAndRowCommand clear_first;
    ShipChoiceGridSetSlotAndRowCommand clear_last;

    result = 0;
    switch (menu->state_01) {
    case 0:
        menu->selected_08 = first_free_slot(menu);
        ship_grid_panel_set_byte_02(0);
        menu->state_01 = 1;
    case 1:
        menu->selected_08 = ship_party_row_cursor_step(menu->selected_08, menu->column_02, 6, 0, 0xB);
        if (pad_record_table[0]->pressed & 0x200) {
            s32 count;
            u8 *party;

            count = 0;
            party = ship_party_record();
            if (party != 0) {
                for (count = 0; count < 4; count++) {
                    if ((s8)party[count] < 0) {
                        break;
                    }
                }
            }
            if (menu != 0) {
                s32 selected;
                s32 column;

                column = menu->column_02;
                selected = menu->selected_08;
                clear_first.row = selected;
                clear_first.column = column;
                clear_first.slot = 1;
                clear_first.row_value = -1;
                clear_first.value = -1;
                ship_choice_grid_set_slot_and_row(&clear_first);
                clear_last.row = selected;
                clear_last.column = column;
                clear_last.slot = 3;
                clear_last.row_value = -1;
                clear_last.value = -1;
                ship_choice_grid_set_slot_and_row(&clear_last);
                ship_command_column_replay(menu->column_02, count);
                if (menu != 0) {
                    menu->flag_0A = 0;
                }
                ship_name_caption_set_hidden(1);
            }
            ship_rank_panel_set_selection(-1);
            ship_grid_panel_set_byte_02(1);
            sound_effect_play(0xF, 1, 7);
            result = 1;
        } else if (pad_record_table[0]->pressed & 0x100) {
            ship_command_record_kind6(menu->column_02, menu->selected_08);
            ship_rank_panel_set_selection(-1);
            ship_grid_panel_set_byte_02(1);
            sound_effect_play(0xF, 1, 2);
            menu->state_01 = 2;
        }
        break;
    case 2:
        result = 2;
        break;
    }
    return result;
}

/* --- 0x801383DC: command-page enter handler 5 --- */

/* Command-page enter handler, ship_command_page_handlers[5]: reset the page step byte
   +1 and return 2. */
/*
 * ship_command_page_enter_5: command-page enter handler 5.
 *
 * Game: entry 5 of ship_command_page_handlers: clears the page's step byte (+1) and returns 2.
 * In: the page.
 * Out: 2.
 * Side effects: writes the page.
 * Confirmed: read from the decompiled source; not traced in a run
 */
int ship_command_page_enter_5(unsigned char *page) {
    page[1] = 0;
    return 2;
}

/* --- 0x801383EC: record a kind-5 command --- */

/* Record a kind-5 command entry through ship_command_record_placement, with extra as byte 3. */
/*
 * ship_command_record_kind5: record a kind-5 command.
 *
 * Game: calls ship_command_record_placement(row, column, 5, -1, extra, -1); the skill menu uses it.
 * In: row, column, extra.
 * Out: none.
 * Side effects: writes the window.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_command_record_kind5(int row, int column, int extra) {
    ship_command_record_placement(row, column, 5, -1, extra, -1);
}

/* --- 0x8013841C: step the party grid cursor --- */

static inline s8 *member_mask(s32 member)
{
    s8 *mask = 0;

    if (member >= 0 && member < 4) {
        mask = (s8 *)(ship_party_record() + member * 0x1C + 0x1C6);
    }
    return mask;
}

static inline void move_column(ShipPartyGridCursorStepCursor *cursor, u32 repeat)
{
    s32 column_step;
    s32 column;
    s32 offset;
    s32 count;
    s32 member_2;
    s32 j;
    s32 member;
    s8 *mask;
    s32 found_2;
    s32 slot_2;
    s32 new_row;
    s32 k;
    s32 base;
    u8 out[6];

    base = cursor->column_05;
    member = cursor->member_02;
    column_step = 0;
    if (repeat & 1) {
        column_step = -1;
    }
    if (repeat & 2) {
        column_step += 1;
    }
    column = base + column_step;
    if (column < 0) {
        column = 5;
    }
    if (column > 5) {
        column = 0;
    }
    column_step = (column_step > -1) ? column_step : -1;
    column_step = (column_step < 1) ? column_step : 1;
    if (column_step != 0) {
        for (j = 0, offset = member * 0x1C; j < 6; j++) {
            count = 0;
            mask = 0;
            if (member >= 0 && member < 4) {
                mask = (s8 *)(ship_party_record() + offset + 0x1C6);
            }
            if (mask != 0) {
                count = ship_skill_collect_learned_sorted(out, mask, column);
            }
            if (count > 0) {
                break;
            }
            column += column_step;
            if (column < 0) {
                column = 5;
            }
            if (column > 5) {
                column = 0;
            }
        }
    }
    if (cursor->column_05 == column) {
        return;
    }
    cursor->column_05 = column;
    ((void (*)(s8))ship_battle_list_set_selected_tab)(cursor->column_05);
    member_2 = cursor->member_02;
    mask = member_mask(member_2);
    if (mask != 0) {
        ship_skill_collect_learned_sorted((u8 *)cursor->slots_10, mask, cursor->column_05);
    }
    new_row = cursor->row_07;
    if (new_row < 0) {
        new_row = 5;
    }
    if (new_row > 5) {
        new_row = 0;
    }
    for (k = 0; k < 6; k++) {
        slot_2 = cursor->slots_10[new_row];
        found_2 = 0;
        if (slot_2 >= 0 && slot_2 < 0x24) {
            found_2 = 1;
        }
        if (found_2) {
            break;
        }
        new_row--;
        if (new_row < 0) {
            new_row = 5;
        }
        if (new_row > 5) {
            new_row = 0;
        }
    }
    cursor->row_07 = new_row;
    ship_battle_list_set_highlighted_row(cursor->row_07);
    ship_skill_menu_build_rows(cursor->member_02, cursor->value_16, cursor->slots_10);
    if (cursor != 0) {
        cursor->dirty_0A = 0;
    }
    ship_name_caption_set_hidden(1);
    sound_effect_play(0xF, 1, 0);
}

/*
 * ship_party_grid_cursor_step: step the party grid cursor.
 *
 * Game: pad bits 8 and 4 step the row within 0 to 5 with wrap, the others the column, as the
 *   decompiled source.
 * In: the cursor.
 * Out: none.
 * Side effects: writes the cursor.
 * Confirmed: the decompiled source, which titles it so; not traced in a run
 */
void ship_party_grid_cursor_step(ShipPartyGridCursorStepCursor *cursor, s32 unused, s32 unused2)
{
    s32 found;
    s32 t;
    s32 slot;
    s32 row_step;
    s32 i;
    u32 repeat;
    s32 current;
    s32 row;

    if (cursor == 0) {
        return;
    }
    repeat = ((ShipPartyGridCursorStepInput *)&pad_inputs)[active_pad_index].repeat_0C;
    current = cursor->row_07;
    row_step = 0;
    if (repeat & 8) {
        row_step = -1;
    }
    if (repeat & 4) {
        row_step += 1;
    }
    row = current + row_step;
    if (row < 0) {
        row = 5;
    }
    if (row > 5) {
        row = 0;
    }
    t = (row_step > -1) ? row_step : -1;
    row_step = (t < 1) ? t : 1;
    if (row_step != 0) {
        for (i = 0; i < 6; i++) {
            slot = cursor->slots_10[row];
            found = 0;
            if (slot >= 0 && slot < 0x24) {
                found = 1;
            }
            if (found) {
                break;
            }
            row += row_step;
            if (row < 0) {
                row = 5;
            }
            if (row > 5) {
                row = 0;
            }
        }
    }
    if (current != row) {
        cursor->row_07 = row;
        ship_battle_list_set_highlighted_row((s8)row);
        if (cursor != 0) {
            cursor->dirty_0A = 0;
        }
        ship_name_caption_set_hidden(1);
        sound_effect_play(0xF, 1, 0);
        return;
    }

    move_column(cursor, repeat);
}

/* --- 0x80138848: map six local states to a second domain --- */

/*
 * ship_state_map_six: map six local states to a second domain.
 *
 * Game: 0 to 5 give 4, 3, 6, 5, 7 and 8; others -1.
 * In: the state.
 * Out: the mapped state.
 * Side effects: none.
 * Confirmed: read from the decompiled source; not traced in a run
 */
int ship_state_map_six(int value) {
    int result = -1;

    switch (value) {
    case 0:
        result = 4;
        break;
    case 1:
        result = 3;
        break;
    case 2:
        result = 6;
        break;
    case 3:
        result = 5;
        break;
    case 4:
        result = 7;
        break;
    case 5:
        result = 8;
        break;
    }

    return result;
}

/* --- 0x801388B4: validate a six-value state --- */

/*
 * ship_state_validate_six: validate a six-value state.
 *
 * Game: 0 to 5 pass through; others give -1.
 * In: the state.
 * Out: the state or -1.
 * Side effects: none.
 * Confirmed: read from the decompiled source; not traced in a run
 */
int ship_state_validate_six(int value) {
    int result = -1;

    switch (value) {
    case 0:
        result = 0;
        break;
    case 1:
        result = 1;
        break;
    case 2:
        result = 2;
        break;
    case 3:
        result = 3;
        break;
    case 4:
        result = 4;
        break;
    case 5:
        result = 5;
        break;
    }

    return result;
}

/* --- 0x80138920: sort comparator: ascending cost --- */

/* qsort comparator for ship_skill_collect_learned_sorted: ascending by the s16 cost at +2. */
/*
 * ship_skill_compare_cost: sort comparator: ascending cost.
 *
 * Game: compares the s16 at +2 of two 4-byte (id, cost) entries.
 * In: a, b.
 * Out: the difference.
 * Side effects: none.
 * Confirmed: read from the decompiled source; not traced in a run
 */
s32 ship_skill_compare_cost(ShipSkillCompareCostUnk *left, ShipSkillCompareCostUnk *right) {
    s32 rhs = right->value;
    s32 lhs = left->value;

    return lhs - rhs;
}

/* --- 0x80138930: collect up to six learned skills of a kind, sorted by cost --- */

/*
 * ship_skill_collect_learned_sorted: collect up to six learned skills of a kind, sorted by cost.
 *
 * Game: tests ids 0 to 0x23 against the owner's learned bitmap (+0x0F) and the kind byte of
 *   magic_records, then sorts the (id, cost) pairs.
 * In: as the decompiled source.
 * Out: the count.
 * Side effects: writes the list.
 * Confirmed: read from the decompiled source; not traced in a run
 */
s32 ship_skill_collect_learned_sorted(u8 *out, s8 *mask, s32 kind)
{
    ShipSkillCollectLearnedSortedEntry list[6];
    ShipSkillCollectLearnedSortedEntry *entry;
    s32 count;
    s32 i;
    s32 found;
    MagicRecord *skill;

    count = 0;
    skill = magic_records;
    if (out != 0 && mask != 0) {
        entry = list;
        for (i = 0, found = 0; i < 0x24 && found < 6; i++) {
            if ((mask[0xF + i / 8] & (1 << (i % 8))) != 0 && kind == skill[i].element) {
                entry->index_00 = i;
                found++;
                entry->value_02 = skill[i].value_12;
                entry++;
            }
        }
        count = found;
        for (; found < 6; found++) {
            list[found].index_00 = 0x24;
            list[found].value_02 = 0x2710;
        }
        game_qsort(list, 6, 4, ship_skill_compare_cost);
        out[0] = list[0].index_00;
        out[1] = list[1].index_00;
        out[2] = list[2].index_00;
        out[3] = list[3].index_00;
        out[4] = list[4].index_00;
        out[5] = list[5].index_00;
    }
    return count;
}

/* --- 0x80138ADC: build the skill menu's six rows --- */

static inline void ship_skill_menu_build_rows_initialize(MagicRecord **entries, s8 *levels, s8 *values, s8 *flags) {
    s32 i;
    if (entries == 0)
        return;
    if (levels == 0)
        return;
    if (values == 0)
        return;
    if (flags == 0)
        return;
    for (i = 0; i < 6; i++) {
        entries[i] = 0;
        levels[i] = -1;
        values[i] = -1;
        flags[i] = 0;
    }
}

static inline s32 ship_skill_menu_build_rows_get_slot(s8 *slots, s32 index) {
    s32 result = 0x24;
    s32 valid = index >= 0 && index < 6;
    if (valid)
        result = slots[index];
    return result;
}

static inline s32 ship_skill_menu_build_rows_valid_entry(s32 index) { return index >= 0 && index < 0x24; }

static inline ShipSkillMenuBuildRowsSlot *get_items(void) {
    ShipSkillMenuBuildRowsSlot *items = 0;
    u8 *base = ship_party_record();
    if (base != 0) items = (ShipSkillMenuBuildRowsSlot *)(base + 0x14E);
    return items;
}

static inline s32 has_special(void) {
    s32 found = 0;
    ShipSkillMenuBuildRowsSlot *items = get_items();
    s32 i;
    if (items != 0) {
        for (i = 0; i < 30; i++) {
            if (items[i].id == 0x1FD && items[i].count > 0) {
                found = 1;
                break;
            }
        }
    }
    return found;
}

static inline s32 valid_item(s32 index) {
    s32 valid = 0;
    if (index >= 0 && index < 0x24) valid = 1;
    return valid;
}

static inline s32 allowed_entry(MagicRecord *entries, s32 index) {
    s32 enabled = 0;
    if (valid_item(index)) {
        if (entries[index].usable & 1) enabled = 1;
    }
    return enabled;
}

static inline s32 blocked_kind(MagicRecord *entries, s32 index) {
    s32 blocked = 0;
    switch (entries[index].effect) {
    case 0:
    case 12:
    case 26:
        blocked = 1;
        break;
    }
    return blocked;
}

static inline s32 usable_entry(s32 index, s32 special) {
    s32 usable = 0;
    MagicRecord *entries = magic_records;
    if (allowed_entry(entries, index)) {
        if (special != 0 || blocked_kind(entries, index) == 0) {
            usable = 1;
        }
    }
    return usable;
}

/*
 * ship_skill_menu_build_rows: build the skill menu's six rows.
 *
 * Game: fills entry pointers, levels, values and flags; first looks for item 0x1FD in the 30-slot
 *   list, then the skills.
 * In: context (unused), sign, slots.
 * Out: none.
 * Side effects: writes the rows.
 * Confirmed: the decompiled source, which titles it so; not traced in a run
 */
void ship_skill_menu_build_rows(s32 context, s32 sign, s8 *slots) {
    s32 i;
    MagicRecord *entries[6];
    s8 levels[6];
    s8 values[6];
    s8 flags[6];
    s32 mask;
    MagicRecord *table = magic_records;
    s32 special = has_special();
    ship_skill_menu_build_rows_initialize(entries, levels, values, flags);
    for (i = 0; i < 6; i++) {
        s32 index = ship_skill_menu_build_rows_get_slot(slots, i);
        if (ship_skill_menu_build_rows_valid_entry(index)) {
            entries[i] = &table[index];
            values[i] = ship_state_validate_six(table[index].element);
            if (usable_entry(index, special) != 0) {
                levels[i] = table[index].ship_sp;
                flags[i] = levels[i] <= sign;
            }
        }
    }
    mask = get_mask(flags);
    ship_battle_list_copy_row_entries((void **)entries);
    ship_battle_list_copy_row_values(levels);
    ship_battle_list_copy_row_icons(values);
    ship_battle_list_set_row_mask((s8)mask);
}

/* --- 0x80138E80: command menu (skill) --- */

static inline u8 *player_record(s32 player)
{
    u8 *record = 0;
    if (player >= 0 && player < 4) {
        record = ship_party_record() + player * 0x1C + 0x1C6;
    }
    return record;
}

static inline s32 ship_command_menu_skill_party_count(void)
{
    s32 count = 0;
    u8 *party = ship_party_record();
    if (party != 0) {
        for (count = 0; count < 4; count++) {
            if ((s8)party[count] < 0) {
                break;
            }
        }
    }
    return count;
}

static inline s32 ship_command_menu_skill_first_target(SkillMenu *menu)
{
    s32 count;
    s32 column;
    s32 slot;
    s32 value;

    column = menu->player_02;
    count = ship_command_menu_skill_party_count();
    for (slot = 0; slot >= 0 && slot < count && ship_command_row_available(slot, column, 5, -1, count) == 0; slot++) {
    }
    value = slot > -1 ? slot : -1;
    value = value < count ? value : count;
    if (value < 0 || value >= count) {
        value = -1;
    }
    return value;
}

static inline s32 search_page(s8 *found, s32 player, s32 start, s32 step)
{
    s32 i;
    s32 count;
    u8 *record;
    s32 page = start;

    for (i = 0; i < 6; i++) {
        count = 0;
        record = player_record(player);
        if (record != 0) {
            count = ship_skill_collect_learned_sorted(found, record, page);
        }
        if (count > 0) {
            break;
        }
        page += step;
        if (page < 0) {
            page = 5;
        }
        if (page > 5) {
            page = 0;
        }
    }
    return page;
}

static inline s32 first_page(s8 *found, s32 player)
{
    return search_page(found, player, 0, 1);
}

static inline void set_page(SkillMenu *menu, s32 page)
{
    menu->page_05 = page;
}

static inline void set_first_page(SkillMenu *menu, s8 *found, s32 player)
{
    set_page(menu, first_page(found, player));
}

static inline void load_skills(SkillMenu *menu)
{
    u8 *record = player_record(menu->player_02);
    if (record != 0) {
        ship_skill_collect_learned_sorted(menu->skills_10, record, menu->page_05);
    }
}

static inline s32 page_mask(s8 *scan, s32 player)
{
    s32 mask = 0;
    u8 *record = player_record(player);
    if (record != 0) {
        s32 kind;
        for (kind = 5; kind >= 0; kind--) {
            mask <<= 1;
            mask |= ship_skill_collect_learned_sorted(scan, record, kind) > 0;
        }
    }
    return mask;
}

static inline s32 valid_slot(s32 slot)
{
    s32 valid = 0;
    if (slot >= 0 && slot < 6) {
        valid = 1;
    }
    return valid;
}

static inline s32 valid_skill(s32 skill)
{
    s32 valid = 0;
    if (skill >= 0 && skill < 0x24) {
        valid = 1;
    }
    return valid;
}

static inline s32 selected_skill(SkillMenu *menu)
{
    s32 slot = menu->selection_07;
    s32 skill = 0x24;
    if (valid_slot(slot)) {
        skill = menu->skills_10[slot];
    }
    return skill;
}

static inline s32 skill_cost(s32 skill)
{
    MagicRecord *defs = magic_records;
    s32 cost = 100;
    if (valid_skill(skill)) {
        cost = defs[skill].ship_sp;
    }
    return cost;
}

static inline s32 has_field_item(void)
{
    s32 found = 0;
    Item *items = 0;
    u8 *base = ship_party_record();
    s32 i;
    if (base != 0) {
        items = (Item *)(base + 0x14E);
    }
    if (items != 0) {
        for (i = 0; i < 30; i++) {
            if (items[i].id == 0x1FD && items[i].count > 0) {
                found = 1;
                break;
            }
        }
    }
    return found;
}

static inline s32 restricted_kind(s32 kind)
{
    s32 restricted = 0;
    switch (kind) {
    case 0:
    case 0xC:
    case 0x1A:
        restricted = 1;
        break;
    }
    return restricted;
}

static inline s32 skill_usable(s32 skill, s32 item)
{
    MagicRecord *defs = magic_records;
    s32 enabled;
    s32 usable;
    usable = 0;
    enabled = 0;
    if (valid_skill(skill)) {
        if (defs[skill].usable & 1) {
            enabled = 1;
        }
    }
    if (enabled) {
        if (item || !restricted_kind(defs[skill].effect)) {
            usable = 1;
        }
    }
    return usable;
}

static inline s32 has_selection(SkillMenu *menu)
{
    s32 found = 0;
    if (valid_skill(selected_skill(menu))) {
        found = 1;
    }
    return found;
}

static inline void set_active(SkillMenu *menu, s32 active)
{
    if (menu != 0) {
        menu->active_0A = active;
    }
    ship_name_caption_set_hidden(!active);
}

static inline void show_skill_name(SkillMenu *menu)
{
    char *text = 0;
    if (menu != 0) {
        s32 slot = menu->selection_07;
        s32 flag = slot >= 3;
        if (has_selection(menu)) {
            s32 skill = selected_skill(menu);
            if (valid_skill(skill)) {
                text = item_category4_help_texts[skill];
            }
        }
        if (text == 0) {
            text = ship_blank_name_text;
        }
        ship_name_caption_set_side(flag);
        ship_name_caption_set_text(text);
    }
}

static inline s32 close_pressed(SkillMenu *menu)
{
    s32 closed = 0;
    if (pad_record_table[0]->pressed & 0xF0F) {
        set_active(menu, 0);
        sound_effect_play(0xF, 1, 7);
        closed = 1;
    }
    return closed;
}

static inline void ship_command_menu_skill_show_list(SkillMenu *menu, s8 *scan)
{
    s32 points;
    s32 selection;
    s32 page;
    s32 player;
    selection = menu->selection_07;
    page = menu->page_05;
    player = menu->player_02;
    points = menu->points_16;
    ship_battle_list_set_kind(0);
    ship_battle_list_set_flag_07(1);
    ship_battle_list_set_byte_08(0);
    ((void (*)(s32))ship_battle_list_set_highlighted_row)(selection);
    ((void (*)(s16))ship_battle_list_set_sprite_mask)(page_mask(scan, player));
    ship_battle_list_set_selected_tab(page);
    ship_battle_list_set_header_cursor(1);
    ship_skill_menu_build_rows(player, points, menu->skills_10);
}

static inline void use_skill(SkillMenu *menu, s32 skill)
{
    s32 item = has_field_item();
    if (!skill_usable(skill, item)) {
        sound_effect_play(0xF, 1, 3);
    } else {
        ship_command_record_kind5(menu->player_02, menu->target_08, skill);
        ship_rank_panel_set_selection(-1);
        ship_grid_panel_set_byte_02(1);
        sound_effect_play(0xF, 1, 2);
        menu->state_01 = 6;
    }
}

static inline void ship_command_menu_skill_set_first_target(SkillMenu *menu)
{
    menu->target_08 = ship_command_menu_skill_first_target(menu);
}

s32 ship_command_menu_skill(SkillMenu *menu)
{
    s32 result;
    s8 scan[6];
    s8 found[6];
    ShipChoiceGridSetSlotAndRowCommand clear_first;
    ShipChoiceGridSetSlotAndRowCommand clear_last;

    result = 0;
    switch (menu->state_01) {
    case 0:
        set_first_page(menu, found, menu->player_02);
        menu->state_01 = 1;
    case 1: {
        load_skills(menu);
        ship_command_menu_skill_show_list(menu, scan);
        ship_battle_list_set_hidden(0);
        ship_rank_panel_set_selection(-1);
        set_active(menu, 0);
        menu->state_01 = 2;
    }
    case 2: {
        u32 flags;

        ((void (*)(SkillMenu *))ship_party_grid_cursor_step)(menu);
        flags = pad_record_table[0]->pressed;
        if (flags & 0x200) {
            ship_battle_list_set_hidden(1);
            set_active(menu, 0);
            sound_effect_play(0xF, 1, 7);
            result = 1;
        } else if (flags & 0x100) {
            s32 skill = selected_skill(menu);
            s32 cost = skill_cost(skill);
            if (!skill_usable(skill, has_field_item()) || menu->points_16 < cost) {
                sound_effect_play(0xF, 1, 3);
            } else {
                ship_status_gauge_set_target(menu->points_16 - cost);
                ship_grid_panel_set_byte_02(0);
                menu->state_01 = 4;
                set_active(menu, 0);
                sound_effect_play(0xF, 1, 2);
            }
        } else if (flags & 0x400) {
            if (has_selection(menu)) {
                show_skill_name(menu);
                set_active(menu, 1);
                sound_effect_play(0xF, 1, 6);
                menu->state_01 = 3;
            }
        }
        break;
    }
    case 3:
        if (close_pressed(menu)) {
            menu->state_01 = 2;
        }
        break;
    case 4:
        ship_command_menu_skill_set_first_target(menu);
        menu->state_01 = 5;
    case 5: {
        u32 flags;

        menu->target_08 = ship_party_row_cursor_step(menu->target_08, menu->player_02, 5, -1,
                                      ship_state_map_six(menu->page_05));
        flags = pad_record_table[0]->pressed;
        if (flags & 0x200) {
            s32 count;
            u8 *party;

            ship_status_gauge_set_target(menu->points_16);
            count = 0;
            party = ship_party_record();
            if (party != 0) {
                for (count = 0; count < 4; count++) {
                    if ((s8)party[count] < 0) {
                        break;
                    }
                }
            }
            if (menu != 0) {
                s32 selected;
                s32 column;

                column = menu->player_02;
                selected = menu->target_08;
                clear_first.row = selected;
                clear_first.column = column;
                clear_first.slot = 1;
                clear_first.row_value = -1;
                clear_first.value = -1;
                ship_choice_grid_set_slot_and_row(&clear_first);
                clear_last.row = selected;
                clear_last.column = column;
                clear_last.slot = 3;
                clear_last.row_value = -1;
                clear_last.value = -1;
                ship_choice_grid_set_slot_and_row(&clear_last);
                ship_command_column_replay(menu->player_02, count);
                set_active(menu, 0);
            }
            ship_rank_panel_set_selection(-1);
            ship_grid_panel_set_byte_02(1);
            sound_effect_play(0xF, 1, 7);
            menu->state_01 = 1;
        } else if (flags & 0x100) {
            s32 skill = selected_skill(menu);
            use_skill(menu, skill);
        }
        break;
    }
    case 6: {
        s32 cost;

        ship_battle_list_set_hidden(1);
        cost = skill_cost(selected_skill(menu));
        if (menu != 0 && cost > 0 && cost != 100) {
            menu->points_16 -= cost;
            menu->costs_18[menu->player_02] = cost;
            ship_status_gauge_set_target(menu->points_16);
        }
        set_active(menu, 0);
        result = 2;
        break;
    }
    }
    return result;
}

/* --- 0x80139A94: command-page enter handler 4 --- */

/* Command-page enter handler, ship_command_page_handlers[4]: reset the page step byte
   +1 and return 2. */
/*
 * ship_command_page_enter_4: command-page enter handler 4.
 *
 * Game: entry 4 of ship_command_page_handlers: clears the page's step byte (+1) and returns 2.
 * In: the page.
 * Out: 2.
 * Side effects: writes the page.
 * Confirmed: read from the decompiled source; not traced in a run
 */
s32 ship_command_page_enter_4(ShipCommandPageEnter4Unk *page) {
    page->value = 0;

    return 2;
}

/* --- 0x80139AA4: command menu: choose the special move's target column --- */

static inline s32 ship_command_menu_special_target_party_size(void)
{
    return party_count();
}

static inline s32 ship_command_menu_special_target_valid_slot(s8 *slots, s32 slot)
{
    s32 valid = 0;
    if (slots != 0 && slot >= 0 && slot < 5 && slots[slot * 34 + 116] >= 0)
        valid = 1;
    return valid;
}

static inline s32 slot_mode(s32 slot)
{
    s32 found;
    s32 mode;
    s8 *slots;
    slots = ship_party_record() + 0x238;
    mode = 4;
    found = ship_command_menu_special_target_valid_slot(slots, slot);
    if (found != 0) mode = slots[slot * 34 + 116];
    return mode;
}

static inline s32 record_cost(s8 *record)
{
    s32 cost = 100;
    if (record != 0) cost = record[31] + record[32];
    return cost;
}

static inline s32 slot_cost(s32 slot)
{
    s32 cost = 100;
    s8 *state = ship_party_record();
    if (ship_command_menu_special_target_valid_slot(state + 0x238, slot))
        cost = record_cost(state + 0x298 + slot * 34);
    return cost;
}

static inline s32 ship_command_menu_special_target_first_free_slot(Payload *payload)
{
    s32 slot;
    s32 column;
    s32 i;
    s32 count;
    s32 value;

    slot = payload->slot;
    column = payload->column;
    count = party_count();
    for (i = 0; i >= 0 && i < count && ship_command_row_available(i, column, 4, slot, count) == 0; i++) {
    }
    value = i > -1 ? i : -1;
    value = value < count ? value : count;
    if (value < 0 || value >= count) {
        value = -1;
    }
    return value;
}

static inline void set_first_slot(Payload *payload)
{
    payload->selected = ship_command_menu_special_target_first_free_slot(payload);
}

static inline s32 kind_two(s32 index)
{
    s32 result = 0;
    s32 count = ship_command_menu_special_target_party_size();
    if (index >= 0 && index < count && ((SelectionKind * (*)(void))ship_weighted_record_slot_base)()[index].kind == 2)
        result = 1;
    return result;
}

static inline s32 flags_clear(s32 flags)
{
    s32 clear = 0;
    if (flags == 0) clear = 1;
    return clear;
}

static inline s32 flags_set(s32 flags)
{
    s32 set = 0;
    if (!flags_clear(flags)) set = 1;
    return set;
}

static inline void mark_member(s32 i, s32 column)
{
    s32 flags = ship_command_row_level_rules(i, column, ship_command_menu_special_target_party_size());
    if (flags_clear(flags & 12)) ship_choice_grid_set_slot(i, column, 16);
    else if (flags_set(flags & 12)) ship_choice_grid_set_slot(i, column, 17);
}
static inline void prepare_column(Payload *payload)
{
    s32 count;
    s32 column;
    s32 i;

    count = ship_command_menu_special_target_party_size();
    column = payload->column;
    for (i = 0; i < count; i++) {
        if (!kind_two(i)) mark_member(i, column);
    }
}

static inline s32 navigation_limit(void)
{
    s32 limit;
    s32 expanded;
    s8 *slots;

    limit = 15;
    expanded = 0;
    slots = ship_party_record() + 0x238;
    if (slots != 0 && slots[17] >= 2) expanded = 1;
    if (expanded) limit = 25;
    return limit;
}

static inline void update_selection(Payload *payload)
{
    payload->selected = ship_party_row_cursor_step(payload->selected, payload->column, 4,
                                   payload->slot, navigation_limit());
}

static inline void clear_markers(Payload *payload)
{
    ShipChoiceGridSetSlotAndRowCommand clear_last;
    ShipChoiceGridSetSlotAndRowCommand clear_first;
    s32 column;
    s32 selected;

    column = payload->column;
    selected = payload->selected;
    clear_first.row = selected;
    clear_first.column = column;
    clear_first.slot = 1;
    clear_first.row_value = -1;
    clear_first.value = -1;
    ship_choice_grid_set_slot_and_row(&clear_first);
    clear_last.row = selected;
    clear_last.column = column;
    clear_last.slot = 3;
    clear_last.row_value = -1;
    clear_last.value = -1;
    ship_choice_grid_set_slot_and_row(&clear_last);
}

static inline void clear_column(Payload *payload)
{
    s32 last;
    s32 column;
    s32 i;

    last = ship_command_menu_special_target_party_size() - 1;
    column = payload->column;
    for (i = 0; i <= last; i++) {
        s32 flags = ship_command_cell_flags(i, column) & 3;
        if (flags_clear(flags))
            ship_choice_grid_set_slot(i, column, -1);
    }
}

static inline void restore_selection(Payload *payload)
{
    s32 count = ship_command_menu_special_target_party_size();
    ship_rank_panel_set_selection(-1);
    ship_grid_panel_set_byte_02(1);
    if (payload != 0) {
        ship_status_gauge_set_target(payload->total);
        ship_command_column_replay(payload->column, count);
    }
}

static inline void apply_cost(Payload *payload, s32 cost)
{
    if (payload != 0 && cost > 0 && cost != 100) {
        payload->total -= cost;
        payload->costs[payload->column] = cost;
        ship_status_gauge_set_target(payload->total);
    }
}

static inline void finish_selection(Payload *payload)
{
    if (payload != 0) payload->active = 0;
    ship_name_caption_set_hidden(1);
}

static inline void commit_selection(Payload *payload)
{
    s32 cost, last, span, navigation;

    ship_battle_list_set_hidden(1);
    cost = slot_cost(payload->slot);
    if (slot_mode(payload->slot) == 1) {
        last = payload->last;
        span = payload->selected;
        navigation = ship_command_menu_special_target_party_size() - 1;
        if (last > navigation) last = navigation;
        span = last - span + 1;
        if (span < 0) span = 0;
        cost *= span;
    }
    apply_cost(payload, cost);
    finish_selection(payload);
}

static inline void charge_preview(Payload *payload)
{
    s32 previous_total;
    s32 slot;

    payload->slot = 4;
    ship_grid_panel_set_byte_02(0);
    previous_total = payload->total;
    slot = payload->slot;
    ship_status_gauge_set_target(previous_total - slot_cost(slot));
    payload->state = 1;
}

/*
 * ship_command_menu_special_target: command menu: choose the special move's target column.
 *
 * Game: update handler 6: states 0 and 1 prepare the column and state 2 navigates the rows, as the
 *   decompiled source.
 * In: the payload.
 * Out: as the decompiled source.
 * Side effects: writes the menu and window.
 * Confirmed: the decompiled source, which titles it so; not traced in a run
 */
s32 ship_command_menu_special_target(Payload *payload)
{
    s32 result;
    u32 pressed;

    result = 0;
    switch (payload->state) {
    case 0:
        charge_preview(payload);
    case 1:
        set_first_slot(payload);
        prepare_column(payload);
        payload->state = 2;
    case 2:
        update_selection(payload);
        pressed = pad_record_table[0]->pressed;
        if (pressed & 0x200) {
            clear_markers(payload);
            clear_column(payload);
            restore_selection(payload);
            sound_effect_play(15, 1, 7);
            result = 1;
        } else if (pressed & 0x100) {
            ship_command_record_kind4_range(payload->column, payload->selected, payload->slot, -1);
            clear_column(payload);
            ship_rank_panel_set_selection(-1);
            ship_grid_panel_set_byte_02(1);
            sound_effect_play(15, 1, 2);
            payload->state = 3;
        }
        break;
    case 3:
        commit_selection(payload);
        result = 2;
        break;
    }
    return result;
}

/* --- 0x8013A310: command-page enter handler 6 --- */

/* Command-page enter handler, ship_command_page_handlers[6]: reset the page step byte
   +1 and return 2. */
/*
 * ship_command_page_enter_6: command-page enter handler 6.
 *
 * Game: entry 6 of ship_command_page_handlers: clears the page's step byte (+1) and returns 2.
 * In: the page.
 * Out: 2.
 * Side effects: writes the page.
 * Confirmed: read from the decompiled source; not traced in a run
 */
s32 ship_command_page_enter_6(ShipCommandPageEnter4Unk *page) {
    page->value = 0;

    return 2;
}

/* --- 0x8013A320: clear one command entry --- */

/* Type-4 entry of the clear table ship_command_type_callbacks: set command entry entry_index (five
   bytes at ship_command_window + 0x14 + entry_index * 5) to -1. */
/*
 * ship_command_entry_clear: clear one command entry.
 *
 * Game: sets the five bytes of entry index (-4 to 3) to -1; the type-4 entry of the clear table
 *   ship_command_type_callbacks. The command window is the table of 5-byte entries (kind, row, value, extra,
 *   last) at ship_command_window +0x14, slots -4 to 3.
 * In: index.
 * Out: none.
 * Side effects: writes the window.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_command_entry_clear(s32 entry_index) {
    s32 offset;
    s32 value;

    /* retail also accepts -4..-1; the dispatcher only passes 0..3 */
    if (entry_index < -4) {
        return;
    }

    if (entry_index >= 4) {
        return;
    }

    offset = entry_index * 5;
    value = -1;
    ((s8 *)&ship_command_window)[offset + 0x14] = value;
    ((s8 *)&ship_command_window)[offset + 0x15] = value;
    ((s8 *)&ship_command_window)[offset + 0x16] = value;
    ((s8 *)&ship_command_window)[offset + 0x17] = value;
    ((s8 *)&ship_command_window)[offset + 0x18] = value;
}

/* --- 0x8013A35C: record a kind-4 command and its row range --- */

/*
 * ship_command_record_kind4_range: record a kind-4 command and its row range.
 *
 * Game: calls ship_command_record_placement with kind 4 and emits the slot-1 and slot-3 cells for the rows by the
 *   controller's mode.
 * In: as the decompiled source.
 * Out: none.
 * Side effects: writes the window.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_command_record_kind4_range(int first, int second, int value, int mode)
{
    s8 *state;
    int state_mode;
    int valid;
    int command_value;
    ShipChoiceGridSetSlotAndRowCommand mode1_second_command;
    ShipChoiceGridSetSlotAndRowCommand mode2_second_command;
    ShipChoiceGridSetSlotAndRowCommand mode1_first_command;
    ShipChoiceGridSetSlotAndRowCommand mode2_first_command;

    ship_command_record_placement(first, second, 4, value, -1, mode);
    state = (s8 *)(ship_party_record() + 0x238);
    state_mode = 4;
    valid = 0;
    if (state != 0 && value >= 0 && value < 5 &&
        state[value * 0x22 + 0x74] >= 0) {
        valid = 1;
    }
    if (valid != 0) {
        state_mode = state[value * 0x22 + 0x74];
    }

    switch (state_mode) {
    case 1:
        mode1_first_command.row = second;
        mode1_first_command.column = first;
        mode1_first_command.slot = 1;
        mode1_first_command.row_value = 2;
        mode1_first_command.value = 1;
        ship_choice_grid_set_slot_and_row(&mode1_first_command);

        switch (mode - second) {
        case 0:
            command_value = 0x12;
            break;
        case 1:
            command_value = 0x13;
            break;
        case 2:
            command_value = 0x14;
            break;
        case 3:
            command_value = 0x15;
            break;
        default:
            command_value = 0x12;
            break;
        }

        mode1_second_command.row = second;
        mode1_second_command.column = first;
        mode1_second_command.slot = 3;
        mode1_second_command.row_value = 2;
        mode1_second_command.value = command_value;
        ship_choice_grid_set_slot_and_row(&mode1_second_command);

        for (second++; second <= mode; second++) {
            ship_choice_grid_set_cell_value((s8)second, (s8)first, 2);
        }
        break;
    case 2:
        mode2_first_command.row = second;
        mode2_first_command.column = first;
        mode2_first_command.slot = 1;
        mode2_first_command.row_value = 2;
        mode2_first_command.value = 0xD;
        ship_choice_grid_set_slot_and_row(&mode2_first_command);

        mode2_second_command.row = mode;
        mode2_second_command.column = first;
        mode2_second_command.slot = 3;
        mode2_second_command.row_value = 2;
        mode2_second_command.value = 0xC;
        ship_choice_grid_set_slot_and_row(&mode2_second_command);
        break;
    }
}

/* --- 0x8013A538: bound a selection index for a member slot --- */

/* Byte +0x7E of a valid party member's stats block, or -1. */

static inline s32 row_cost(s8 *row)
{
    s32 cost = 100;

    if (row != 0) {
        cost = row[0x1F] + row[0x20];
    }
    return cost;
}

/* Per-row cost from a valid party member's +0x298 record, else 100. */
static inline s32 member_cost(s32 slot)
{
    s32 found;
    s32 cost;
    s8 *base;
    s8 *stats;

    cost = 100;
    base = (s8 *)ship_party_record();
    stats = base + 0x238;
    found = 0;
    if (stats != 0 && slot >= 0 && slot < 5 && stats[slot * 0x22 + 0x74] >= 0) {
        found = 1;
    }
    if (found != 0) {
        cost = row_cost(base + slot * 0x22 + 0x298);
    }
    return cost;
}

static inline s32 ship_command_bound_selection_party_count(void)
{
    s32 count = 0;
    s8 *party = (s8 *)ship_party_record();

    if (party != 0) {
        for (count = 0; count < 4; count++) {
            if (party[count] < 0) {
                break;
            }
        }
    }
    return count;
}

/*
 * ship_command_bound_selection: bound a selection index for a member slot.
 *
 * Game: uses the slot's allowance byte (+0x7E of its stats row), the per-row cost and the party
 *   count.
 * In: as the decompiled source.
 * Out: the bounded index.
 * Side effects: none.
 * Confirmed: read from the decompiled source; not traced in a run
 */
s32 ship_command_bound_selection(s32 slot, s32 start, s32 value, s32 adjustment, s32 budget)
{
    s32 allowance;
    s32 cost;
    s32 count;
    s32 limit;
    s32 result;
    s32 sum;
    s32 clamped;
    s32 rows;
    s32 unit;
    s32 funds;

    allowance = member_allowance(slot);
    cost = member_cost(slot);
    count = ship_command_bound_selection_party_count();

    limit = count * 2;
    if (start < 0 || allowance < 0 || limit <= 0) {
        result = value;
    } else {
        result = limit - 1;
        if (start + allowance < result) {
            result = start + allowance;
        }
        sum = value + adjustment;
        sum = sum > 0 ? sum : 0;
        if (sum < result) {
            result = sum;
        }
        if (result < start || result >= limit) {
            result = value;
        }
    }

    count = ship_command_bound_selection_party_count();
    clamped = result;
    if (result > count - 1) {
        clamped = count - 1;
    }
    rows = clamped - start + 1;
    if (rows < 0) {
        rows = 0;
    }
    /* Branchless clamps of negative amounts to zero. */
    funds = budget & ~(budget >> 31);
    unit = cost & ~(cost >> 31);
    if (unit * rows > funds) {
        result = start + funds / unit - 1;
    }
    return result;
}

/* --- 0x8013A794: adjust a bounded value with the pad and report a change --- */

/*
 * ship_command_adjust_value_by_pad: adjust a bounded value with the pad and report a change.
 *
 * Game: takes -1 or +1 from the pad flags, recomputes and notifies when the value changed.
 * In: as the decompiled source.
 * Out: as the decompiled source.
 * Side effects: none.
 * Confirmed: read from the decompiled source; not traced in a run
 */
int ship_command_adjust_value_by_pad(int first, int second, int value, int mode) {
    int adjustment = 0;
    int result;

    if ((pad_record_table[0]->pressed & 1) != 0) {
        adjustment = -1;
    }
    if ((pad_record_table[0]->pressed & 2) != 0) {
        adjustment++;
    }

    result = ship_command_bound_selection(first, second, value, adjustment, mode);
    if (result != value) {
        sound_effect_play(15, 1, 0);
    }

    return result;
}

/* --- 0x8013A818: show a party member's name label --- */

/*
 * ship_party_member_show_name: show a party member's name label.
 *
 * Game: reads the member's slot, looks for a valid stat row and shows the name from ship_part_descriptions.
 * In: the member record.
 * Out: none.
 * Side effects: writes the label.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_party_member_show_name(ShipPartyMemberShowNameMember *member)
{
    ShipPartyMemberShowNameRow *rows;
    s32 flag;
    s32 slot;
    char *text = 0;
    u8 *stats;
    s32 found;
    s32 index;

    rows = (ShipPartyMemberShowNameRow *)(ship_party_record() + 0x298);
    if (member != 0 && rows != 0) {
        slot = member->slot_04;
        flag = slot >= 3;
        stats = ship_party_record() + 0x238;
        found = 0;
        if (stats != 0 && slot >= 0 && slot < 5 && (s8)stats[slot * 0x22 + 0x74] >= 0) {
            found = 1;
        }
        if (found != 0) {
            index = rows[member->slot_04].id_12 - 0x190;
            text = ship_part_descriptions[index];
        }
        if (text == 0) {
            text = ship_blank_name_text;
        }
        ship_name_caption_set_side(flag);
        ship_name_caption_set_text(text);
    }
}

/* --- 0x8013A8FC: fills the battle menu's member lists --- */

static inline s32 ship_menu_fill_member_lists_party_count(void)
{
    s32 count = 0;
    ShipMenuFillMemberListsParty *party = ((ShipMenuFillMemberListsParty * (*)(void))ship_party_record)();
    if (party != 0) {
        for (count = 0; count < 4; count++) {
            if (party->order_000[count] < 0) {
                break;
            }
        }
    }
    return count;
}

static inline s32 member_selected(s32 index)
{
    s32 selected = 0;
    s32 count = ship_menu_fill_member_lists_party_count();
    if (index >= 0 && index < count && ((ShipMenuFillMemberListsRecord * (*)(void))ship_weighted_record_slot_base)()[index].state_00 == 2) {
        selected = 1;
    }
    return selected;
}

static inline s32 any_selected(void)
{
    s32 count = ship_menu_fill_member_lists_party_count();
    s32 found = 0;
    s32 i;
    for (i = 0; i < count; i++) {
        if (member_selected(i)) {
            found = 1;
            break;
        }
    }
    return found;
}

static inline void ship_menu_fill_member_lists_initialize(ShipMenuFillMemberListsMember **entries, s8 *values, s8 *types, s8 *flags)
{
    s32 i;
    if (entries == 0) {
        return;
    }
    if (values == 0) {
        return;
    }
    if (types == 0) {
        return;
    }
    if (flags == 0) {
        return;
    }
    for (i = 0; i < 6; i++) {
        entries[i] = 0;
        values[i] = -1;
        types[i] = -1;
        flags[i] = 0;
    }
}

static inline s32 member_valid(ShipMenuFillMemberListsRoster *roster, s32 index)
{
    s32 valid = 0;
    if (roster != 0 && index >= 0 && index < 5 && roster->members_60[index].kind_14 >= 0) {
        valid = 1;
    }
    return valid;
}

static inline s32 member_kind(ShipMenuFillMemberListsRoster *roster, s32 index)
{
    s32 kind = 4;
    if (member_valid(roster, index)) {
        kind = roster->members_60[index].kind_14;
    }
    return kind;
}

static inline s32 ship_menu_fill_member_lists_get_value(ShipMenuFillMemberListsMember *member)
{
    s32 value = 100;
    if (member) {
        value = member->level_1F + member->bonus_20;
    }
    return value;
}

static inline s32 rank_ready(void)
{
    s32 ready = 0;
    ShipMenuFillMemberListsRoster *roster = &((ShipMenuFillMemberListsParty * (*)(void))ship_party_record)()->roster_238;
    if (roster != 0 && roster->rank_11 >= 2) {
        ready = 1;
    }
    return ready;
}

static inline s32 ship_menu_fill_member_lists_already_used(s32 member) {
    s32 used = 1;
    s32 count = ship_menu_fill_member_lists_party_count();
    s32 index = -1;
    if (count > 0 && count <= 4) index = find_member(0, count - 1, member);
    if (index >= 0 && index == count) used = 0;
    return used;
}

static inline s32 ship_menu_fill_member_lists_get_mask(s8 *flags)
{
    s32 mask = 0;
    s32 i;
    if (flags != 0) {
        for (i = 3; i >= 0; i--) {
            mask <<= 1;
            mask |= flags[i];
        }
    }
    return mask;
}

/* Fills the battle menu's member lists: for each of the first four valid roster members, its entry, value
 * (level + bonus), icon type by member kind (kind 3 depends on the roster rank) and whether it is selectable
 * (value within `limit`, not already used this turn, and for kind 3 only while a party slot is in state 2). */
void ship_menu_fill_member_lists(s32 limit)
{
    s32 i;
    s8 values[6];
    s8 types[6];
    s8 flags[6];
    ShipMenuFillMemberListsMember *members;
    ShipMenuFillMemberListsMember *member;
    s32 found;
    ShipMenuFillMemberListsMember *entries[6];
    ShipMenuFillMemberListsRoster *roster;
    ShipMenuFillMemberListsParty *party;
    s32 mask;
    s32 type;

    party = ((ShipMenuFillMemberListsParty * (*)(void))ship_party_record)();
    roster = &party->roster_238;
    members = party->roster_238.members_60;
    found = any_selected();

    ship_menu_fill_member_lists_initialize(entries, values, types, flags);
    for (i = 0; i < 4; i++) {
        if (member_valid(roster, i)) {
            member = &members[i];
            entries[i] = member;
            values[i] = ship_menu_fill_member_lists_get_value(member);
            type = -1;
            switch (member->kind_14) {
            case 0:
                type = 8;
                break;
            case 1:
                type = 9;
                break;
            case 2:
                type = 10;
                break;
            case 3:
                if (rank_ready()) {
                    type = 13;
                } else {
                    type = 11;
                }
                break;
            }
            types[i] = type;
            flags[i] = 0;
            if (values[i] <= limit) {
                if (!ship_menu_fill_member_lists_already_used(i)) {
                    switch (member_kind(roster, i)) {
                    case 3:
                        if (found) {
                            flags[i] = 1;
                        }
                        break;
                    default:
                        flags[i] = 1;
                        break;
                    }
                }
            }
        }
    }
    mask = ship_menu_fill_member_lists_get_mask(flags);
    ship_battle_list_copy_row_entries((void **)entries);
    ship_battle_list_copy_row_values(values);
    ship_battle_list_copy_row_icons(types);
    ship_battle_list_set_row_mask((s8)mask);
}

/* --- 0x8013AD9C: command menu (special move) --- */

static inline s32 ship_command_menu_special_move_party_count(void)
{
    s32 count = 0;
    ShipMenuFillMemberListsParty *party = ((ShipMenuFillMemberListsParty * (*)(void))ship_party_record)();
    if (party != 0) {
        for (count = 0; count < 4; count++) {
            if (party->order_000[count] < 0) {
                break;
            }
        }
    }
    return count;
}

static inline s32 ship_command_menu_special_move_member_kind(s32 index)
{
    s32 kind;
    ShipMenuFillMemberListsRoster *roster;

    roster = &((ShipMenuFillMemberListsParty * (*)(void))ship_party_record)()->roster_238;
    kind = 4;
    if (member_valid(roster, index)) {
        kind = roster->members_60[index].kind_14;
    }
    return kind;
}

static inline s32 ship_command_menu_special_move_get_value(ShipMenuFillMemberListsMember *member)
{
    s32 value = 100;
    if (member) {
        value = member->level_1F + member->bonus_20;
    }
    return value;
}

static inline s32 ship_command_menu_special_move_member_cost(s32 index)
{
    s32 cost = 100;
    ShipMenuFillMemberListsParty *party = ((ShipMenuFillMemberListsParty * (*)(void))ship_party_record)();
    if (member_valid(&party->roster_238, index)) {
        cost = ship_command_menu_special_move_get_value(&party->roster_238.members_60[index]);
    }
    return cost;
}

static inline s32 ship_command_menu_special_move_find_member(s32 first, s32 last, s32 member)
{
    s32 result = -1;
    if (first >= -4 && last < 4) {
        for (result = first; result <= last; result++) {
            if (((s8 *)&ship_command_window)[0x14 + result * 5] == 4 &&
                member == ((s8 *)&ship_command_window)[0x16 + result * 5]) {
                break;
            }
        }
    }
    return result;
}

static inline s32 ship_command_menu_special_move_already_used(s32 member)
{
    s32 used = 1;
    s32 count = ship_command_menu_special_move_party_count();
    s32 index = -1;
    if (count > 0 && count <= 4) {
        s32 last = count - 1;
        if (last < 4) {
            for (index = 0; index <= last; index++) {
                if (((s8 *)&ship_command_window)[0x14 + index * 5] == 4 && member == ((s8 *)&ship_command_window)[0x16 + index * 5]) {
                    break;
                }
            }
        }
    }
    if (index >= 0 && index == count) {
        used = 0;
    }
    return used;
}

static inline s32 linked_index(s32 count, s32 member)
{
    s32 index = 0;
    if (count > 0 && count <= 4) {
        index = ship_command_menu_special_move_find_member(-count, -1, member);
    }
    return index;
}

static inline s32 ship_command_menu_special_move_member_selected(s32 index)
{
    s32 selected = 0;
    s32 count = ship_command_menu_special_move_party_count();
    if (index >= 0 && index < count && ((ShipMenuFillMemberListsRecord * (*)(void))ship_weighted_record_slot_base)()[index].state_00 == 2) {
        selected = 1;
    }
    return selected;
}

static inline s32 menu_kind(Menu *menu)
{
    return ship_command_menu_special_move_member_kind(menu->slot_04);
}

static inline s32 menu_member_valid(Menu *menu)
{
    return member_valid(&((ShipMenuFillMemberListsParty * (*)(void))ship_party_record)()->roster_238, menu->slot_04);
}

static inline s32 slot_valid(s32 slot)
{
    s32 valid = 0;
    s32 count = ship_command_menu_special_move_party_count();
    if (slot >= 0 && slot < count) {
        valid = 1;
    }
    return valid;
}

static inline s32 search_free_slot(Menu *menu)
{
    s32 count;
    s32 slot;
    s32 value;
    s32 member;
    s32 column;
    ShipMenuFillMemberListsParty *party;

    member = menu->slot_04;
    count = 0;
    column = menu->column_02;
    party = ((ShipMenuFillMemberListsParty * (*)(void))ship_party_record)();
    if (party != 0) {
        for (count = 0; count < 4; count++) {
            if (party->order_000[count] < 0) {
                break;
            }
        }
    }
    for (slot = 0; slot >= 0 && slot < count && ship_command_row_available(slot, column, 4, member, count) == 0; slot++) {
    }
    value = slot > -1 ? slot : -1;
    value = value < count ? value : count;
    if (value < 0 || value >= count) {
        value = -1;
    }
    return value;
}

static inline s32 ship_command_menu_special_move_first_free_slot(Menu *menu)
{
    return search_free_slot(menu);
}

static inline s32 selected_rounds(Menu *menu)
{
    s32 last = menu->last_09;
    s32 first = menu->first_08;
    s32 count = ship_command_menu_special_move_party_count();
    s32 rounds;
    if (last > count - 1) {
        last = count - 1;
    }
    rounds = last - first + 1;
    if (rounds < 0) {
        rounds = 0;
    }
    return rounds;
}

static inline s32 is_clear(s32 flags)
{
    s32 clear = 0;
    if ((flags & 0xC) == 0) {
        clear = 1;
    }
    return clear;
}

static inline s32 is_set(s32 flags)
{
    s32 set = 0;
    if (!is_clear(flags)) {
        set = 1;
    }
    return set;
}

static inline s32 is_marked(s32 flags)
{
    s32 marked = 0;
    if ((flags & 0x12) != 0) {
        marked = 1;
    }
    return marked;
}

static inline s32 is_free(s32 flags)
{
    s32 free = 0;
    if (is_marked(flags) && is_clear(flags)) {
        free = 1;
    }
    return free;
}

static inline s32 is_taken(s32 flags)
{
    s32 taken = 0;
    if (is_marked(flags) && !is_clear(flags)) {
        taken = 1;
    }
    return taken;
}

static inline s32 is_empty(s32 flags)
{
    s32 empty = 0;
    if ((flags & 3) == 0) {
        empty = 1;
    }
    return empty;
}

static inline void set_help(Menu *menu, s32 hidden)
{
    if (menu != 0) {
        menu->help_0A = hidden;
    }
}

static inline void clear_row(s32 row, s32 column)
{
    ShipChoiceGridSetSlotAndRowCommand last;
    ShipChoiceGridSetSlotAndRowCommand first;

    first.row = row;
    first.column = column;
    first.slot = 1;
    first.row_value = -1;
    first.value = -1;
    ship_choice_grid_set_slot_and_row(&first);
    last.row = row;
    last.column = column;
    last.slot = 3;
    last.row_value = -1;
    last.value = -1;
    ship_choice_grid_set_slot_and_row(&last);
}

static inline void send_command(int row_wide, s32 column, s32 slot, s32 value, s32 row_value)
{ s8 row = (s8)row_wide; /* skies: narrowed on entry, as on PowerPC */
    ShipChoiceGridSetSlotAndRowCommand command;

    command.row = row;
    command.column = column;
    command.slot = slot;
    command.row_value = row_value;
    command.value = value;
    ship_choice_grid_set_slot_and_row(&command);
}

static inline void mark_start(int row_wide, s32 column, s32 value)
{ s8 row = (s8)row_wide; /* skies: narrowed on entry, as on PowerPC */
    send_command(row, column, 1, value, 2);
}

static inline void clear_pair(s32 first, s32 last, s32 column)
{
    clear_row(first, column);
    clear_row(last, column);
}

static inline void reset_menu(Menu *menu)
{
    s32 count = ship_command_menu_special_move_party_count();
    ship_rank_panel_set_selection(-1);
    ship_grid_panel_set_byte_02(1);
    if (menu != 0) {
        ship_status_gauge_set_target(menu->points_16);
        ship_command_column_replay(menu->column_02, count);
    }
}

static inline void clear_rows(Menu *menu)
{
    s32 last = menu->last_09;
    s32 column = menu->column_02;
    s32 i;
    for (i = menu->first_08; i <= last; i++) {
        clear_row(i, column);
    }
}

static inline void release_rows(s32 column, s32 last)
{
    s32 i;
    for (i = 0; i <= last; i++) {
        if (is_empty(ship_command_cell_flags(i, column))) {
            ship_choice_grid_set_slot(i, column, -1);
        }
    }
}

static inline void mark_rows(Menu *menu)
{
    s32 count = ship_command_menu_special_move_party_count();
    s32 column = menu->column_02;
    s32 i;
    s32 flags;
    for (i = menu->first_08; i <= count * 2 - 1; i++) {
        flags = ship_command_cell_flags(i, column);
        if (is_free(flags)) {
            ship_choice_grid_set_slot(i, column, 0x10);
        } else if (is_taken(flags)) {
            ship_choice_grid_set_slot(i, column, 0x11);
        }
    }
}

static inline void mark_row(s32 row, s32 column)
{
    s32 flags = ship_command_row_level_rules(row, column, ship_command_menu_special_move_party_count());
    if (is_clear(flags)) {
        ship_choice_grid_set_slot(row, column, 0x10);
    } else if (is_set(flags)) {
        ship_choice_grid_set_slot(row, column, 0x11);
    }
}

static inline void mark_linked_rows(s32 index, s32 column)
{
    s32 i;
    s32 last = ((s8 *)&ship_command_window)[0x18 + index * 5];
    for (i = 0; i <= last; i++) {
        mark_row(i, column);
    }
}

static inline s32 is_usable(s32 slot)
{
    s32 usable = 0;

    if (member_valid(&((ShipMenuFillMemberListsParty * (*)(void))ship_party_record)()->roster_238, slot)) {
        if (!ship_command_menu_special_move_already_used(slot)) {
            usable = 1;
        }
    }
    return usable;
}

static inline s32 is_affordable(s32 slot, s32 points)
{
    s32 affordable = 0;

    if (points >= ship_command_menu_special_move_member_cost(slot)) {
        affordable = 1;
    }
    return affordable;
}

static inline s32 can_use(Menu *menu)
{
    s32 points = menu->points_16;
    s32 slot = menu->slot_04;
    s32 ok = 0;

    if (is_usable(slot) && is_affordable(slot, points)) {
        ok = 1;
    }
    return ok;
}

static inline s32 close_help(Menu *menu, u32 mask)
{
    s32 closed = 0;
    if (pad_record_table[0]->pressed & mask) {
        set_help(menu, 0);
        ship_name_caption_set_hidden(1);
        sound_effect_play(0xF, 1, 7);
        closed = 1;
    }
    return closed;
}

static inline void preview_cost(s32 slot, s32 points)
{
    ship_status_gauge_set_target(points - ship_command_menu_special_move_member_cost(slot));
}

static inline void preview_rounds(s32 points, Menu *menu)
{
    s32 rounds = selected_rounds(menu);
    s32 slot = menu->slot_04;
    ship_status_gauge_set_target(points - rounds * ship_command_menu_special_move_member_cost(slot));
}

static inline void start_selection(Menu *menu, s32 state)
{
    ship_grid_panel_set_byte_02(0);
    preview_cost(menu->slot_04, menu->points_16);
    sound_effect_play(0xF, 1, 2);
    menu->state_01 = state;
}

static inline s32 total_cost(Menu *menu)
{
    s32 cost = ship_command_menu_special_move_member_cost(menu->slot_04);
    if (ship_command_menu_special_move_member_kind(menu->slot_04) == 1) {
        cost *= selected_rounds(menu);
    }
    return cost;
}

static inline s32 ship_command_menu_special_move_input_direction(void)
{
    s32 direction = 0;
    u32 flags = pad_inputs[active_pad_index].directionFlags;
    if ((flags & 8) != 0) {
        direction = -1;
    }
    if ((flags & 4) != 0) {
        direction++;
    }
    return direction;
}

static inline s32 ship_command_menu_special_move_wrap_slot(s32 slot)
{
    if (slot < 0) {
        slot = 3;
    }
    if (slot > 3) {
        slot = 0;
    }
    return slot;
}

static inline s32 next_member(s32 slot, s32 direction)
{
    s32 index;
    s32 i;
    s32 step;

    index = ship_command_menu_special_move_wrap_slot(slot + direction);
    step = direction > -1 ? direction : -1;
    step = step < 1 ? step : 1;
    if (step != 0) {
        for (i = 0; i < 4; i++) {
            ShipMenuFillMemberListsRoster *roster = &((ShipMenuFillMemberListsParty * (*)(void))ship_party_record)()->roster_238;
            if (member_valid(roster, index)) {
                break;
            }
            index = ship_command_menu_special_move_wrap_slot(index + step);
        }
    }
    return index;
}

static inline void move_cursor(Menu *menu)
{
    if (menu != 0) {
        s32 slot = menu->slot_04;
        s32 index = next_member(slot, ship_command_menu_special_move_input_direction());

        ship_battle_list_set_highlighted_row(index);
        if (menu->slot_04 != index) {
            menu->slot_04 = index;
            set_help(menu, 0);
            ship_name_caption_set_hidden(1);
            sound_effect_play(0xF, 1, 0);
        }
    }
}

static inline s32 ship_command_menu_special_move_party_size(void)
{
    return ship_command_menu_special_move_party_count();
}

static inline void mark_unselected(Menu *menu)
{
    s32 count = ship_command_menu_special_move_party_size();
    s32 column = menu->column_02;
    s32 i;

    for (i = 0; i < count; i++) {
        if (!ship_command_menu_special_move_member_selected(i)) {
            mark_row(i, column);
        }
    }
}

static inline s32 round_limit(void)
{
    s32 limit = 0xF;
    if (rank_ready()) {
        limit = 0x19;
    }
    return limit;
}

static inline void mark_linked(Menu *menu)
{
    s32 count;
    s32 slot;
    s32 column;
    s32 index;

    count = ship_command_menu_special_move_party_count();
    slot = menu->slot_04;
    column = menu->column_02;
    if (ship_command_menu_special_move_member_kind(slot) == 1) {
        index = linked_index(count, slot);
        if (index < 0) {
            mark_linked_rows(index, column);
        }
    }
}

s32 ship_command_menu_special_move(Menu *menu)
{
    s32 result;

    result = 0;
    switch (menu->state_01) {
    case 0:
        menu->state_01 = 1;
    case 1: {
        s32 slot = menu->slot_04;
        s32 points = menu->points_16;
        ship_battle_list_set_kind(2);
        ship_battle_list_set_flag_07(1);
        ship_battle_list_set_byte_08(0);
        ship_battle_list_set_highlighted_row(slot);
        ship_battle_list_set_sprite_mask(0);
        ship_battle_list_set_selected_tab(0);
        ship_menu_fill_member_lists(points);
        ship_battle_list_set_header_cursor(0);
        ship_battle_list_set_hidden(0);
        ship_rank_panel_set_selection(-1);
        set_help(menu, 0);
        ship_name_caption_set_hidden(1);
        menu->state_01 = 2;
    }
    case 2:
        move_cursor(menu);
        if (pad_record_table[0]->pressed & 0x200) {
            ship_battle_list_set_hidden(1);
            set_help(menu, 0);
            ship_name_caption_set_hidden(1);
            sound_effect_play(0xF, 1, 7);
            result = 1;
        } else if (pad_record_table[0]->pressed & 0x100) {
            if (!can_use(menu)) {
                sound_effect_play(0xF, 1, 3);
            } else if (ship_command_menu_special_move_first_free_slot(menu) < 0) {
                ship_name_caption_set_side(menu->slot_04 >= 3);
                ship_name_caption_set_text((char *)skies_language_string(ship_menu_strings)); /* skies: language */
                set_help(menu, 1);
                ship_name_caption_set_hidden(0);
                sound_effect_play(0xF, 1, 3);
                menu->state_01 = 4;
            } else {
                set_help(menu, 0);
                ship_name_caption_set_hidden(1);
                switch (menu_kind(menu)) {
                case 0:
                    start_selection(menu, 5);
                    break;
                case 1:
                    start_selection(menu, 7);
                    break;
                case 2:
                    if (slot_valid(ship_command_menu_special_move_first_free_slot(menu)) == 0) {
                        sound_effect_play(0xF, 1, 3);
                    } else {
                        start_selection(menu, 10);
                    }
                    break;
                case 3:
                    start_selection(menu, 13);
                    break;
                }
            }
        } else if (pad_record_table[0]->pressed & 0x400) {
            if (menu_member_valid(menu)) {
                ship_party_member_show_name(menu);
                set_help(menu, 1);
                ship_name_caption_set_hidden(0);
                sound_effect_play(0xF, 1, 6);
                menu->state_01 = 3;
            }
        }
        break;
    case 3:
        if (close_help(menu, 0xF0F)) {
            menu->state_01 = 2;
        }
        break;
    case 4:
        if (close_help(menu, 0xF00)) {
            menu->state_01 = 2;
        }
        break;
    case 5:
        menu->first_08 = ship_command_menu_special_move_first_free_slot(menu);
        menu->state_01 = 6;
    case 6:
        menu->first_08 = ((s8 (*)(s32, s32, s32, s32, s32))ship_party_row_cursor_step)(menu->first_08, menu->column_02, 4, menu->slot_04, 0);
        if (pad_record_table[0]->pressed & 0x200) {
            clear_row(menu->first_08, menu->column_02);
            reset_menu(menu);
            sound_effect_play(0xF, 1, 7);
            menu->state_01 = 1;
        } else if (pad_record_table[0]->pressed & 0x100) {
            ship_command_record_kind4_range(menu->column_02, menu->first_08, menu->slot_04, -1);
            ship_rank_panel_set_selection(-1);
            ship_grid_panel_set_byte_02(1);
            sound_effect_play(0xF, 1, 2);
            menu->state_01 = 15;
        }
        break;
    case 7:
        menu->first_08 = ship_command_menu_special_move_first_free_slot(menu);
        menu->last_09 = menu->first_08;
        mark_linked(menu);
        menu->state_01 = 8;
    case 8:
        ship_target_cursor_move_variant(menu);
        if (pad_record_table[0]->pressed & 0x200) {
            clear_rows(menu);
            release_rows(menu->column_02, menu->first_08 - 1);
            reset_menu(menu);
            sound_effect_play(0xF, 1, 7);
            menu->state_01 = 1;
        } else if (pad_record_table[0]->pressed & 0x100) {
            s32 value;
            s32 i;
            s32 column = menu->column_02;
            s32 first = menu->first_08;
            s32 last = menu->last_09;

            mark_start(first, column, 1);
            switch (last - first) {
            case 0:
                value = 0x12;
                break;
            case 1:
                value = 0x13;
                break;
            case 2:
                value = 0x14;
                break;
            case 3:
                value = 0x15;
                break;
            default:
                value = 0x12;
                break;
            }
            send_command(first, column, 3, value, 2);
            for (i = first + 1; i <= last; i++) {
                ship_choice_grid_set_cell_value(i, column, 0);
            }
            ship_command_clamp_target_range(menu->slot_04, menu->first_08, menu->column_02, menu->points_16);
            sound_effect_play(0xF, 1, 2);
            menu->state_01 = 9;
        }
        break;
    case 9:
        menu->last_09 = ((s8 (*)(s32, s32, s32, s32, s32))ship_command_columns_init_range)(menu->slot_04, menu->first_08, menu->column_02, menu->last_09, menu->points_16);
        preview_rounds(menu->points_16, menu);
        if (pad_record_table[0]->pressed & 0x200) {
            clear_rows(menu);
            send_command(menu->first_08, menu->column_02, 1, 1, 0);
            mark_rows(menu);
            ship_command_column_replay(menu->column_02, ship_command_menu_special_move_party_count());
            preview_cost(menu->slot_04, menu->points_16);
            sound_effect_play(0xF, 1, 7);
            menu->state_01 = 8;
        } else if (pad_record_table[0]->pressed & 0x100) {
            ship_command_record_kind4_range(menu->column_02, menu->first_08, menu->slot_04, menu->last_09);
            release_rows(menu->column_02, menu->first_08 - 1);
            ship_rank_panel_set_selection(-1);
            ship_grid_panel_set_byte_02(1);
            sound_effect_play(0xF, 1, 2);
            menu->state_01 = 15;
        }
        break;
    case 10:
        menu->first_08 = ship_command_menu_special_move_first_free_slot(menu);
        menu->last_09 = menu->first_08 + 1;
        menu->state_01 = 11;
    case 11:
        ship_target_cursor_move(menu);
        if (pad_record_table[0]->pressed & 0x200) {
            s32 first;
            s32 column;
            s32 last;

            column = menu->column_02;
            first = menu->first_08;
            last = menu->last_09;
            clear_pair(first, last, column);
            reset_menu(menu);
            sound_effect_play(0xF, 1, 7);
            menu->state_01 = 1;
        } else if (pad_record_table[0]->pressed & 0x100) {
            if (!slot_valid(menu->first_08)) {
                sound_effect_play(0xF, 1, 3);
            } else {
                s32 column = menu->column_02;
                s32 last = menu->last_09;

                mark_start(menu->first_08, column, 0xD);
                send_command(last, column, 3, 0xC, 0);
                ship_command_clamp_target_range(menu->slot_04, menu->first_08, menu->column_02, menu->points_16);
                sound_effect_play(0xF, 1, 2);
                menu->state_01 = 12;
            }
        }
        break;
    case 12:
        menu->last_09 = ((s8 (*)(s32, s32, s32, s32))ship_command_selection_adjust_endpoint)(menu->slot_04, menu->first_08, menu->column_02, menu->last_09);
        if (pad_record_table[0]->pressed & 0x200) {
            s32 first;
            s32 column;
            s32 last;

            column = menu->column_02;
            first = menu->first_08;
            last = menu->last_09;

            clear_pair(first, last, column);
            send_command(menu->first_08, menu->column_02, 1, 0xD, 0);
            mark_rows(menu);
            ship_command_column_replay(menu->column_02, ship_command_menu_special_move_party_count());
            sound_effect_play(0xF, 1, 7);
            menu->state_01 = 11;
        } else if (pad_record_table[0]->pressed & 0x100) {
            ship_command_record_kind4_range(menu->column_02, menu->first_08, menu->slot_04, menu->last_09);
            ship_rank_panel_set_selection(-1);
            ship_grid_panel_set_byte_02(1);
            sound_effect_play(0xF, 1, 2);
            menu->state_01 = 15;
        }
        break;
    case 13: {
        menu->first_08 = ship_command_menu_special_move_first_free_slot(menu);
        mark_unselected(menu);
        menu->state_01 = 14;
    }
    case 14: {
        menu->first_08 = ((s8 (*)(s32, s32, s32, s32, s32))ship_party_row_cursor_step)(menu->first_08, menu->column_02, 4, menu->slot_04, round_limit());
        if (pad_record_table[0]->pressed & 0x200) {
            clear_row(menu->first_08, menu->column_02);
            release_rows(menu->column_02, ship_command_menu_special_move_party_count() - 1);
            reset_menu(menu);
            sound_effect_play(0xF, 1, 7);
            menu->state_01 = 1;
        } else if (pad_record_table[0]->pressed & 0x100) {
            ship_command_record_kind4_range(menu->column_02, menu->first_08, menu->slot_04, -1);
            release_rows(menu->column_02, ship_command_menu_special_move_party_count() - 1);
            ship_rank_panel_set_selection(-1);
            ship_grid_panel_set_byte_02(1);
            sound_effect_play(0xF, 1, 2);
            menu->state_01 = 15;
        }
        break;
    }
    case 15: {
        s32 cost;

        ship_battle_list_set_hidden(1);
        cost = total_cost(menu);
        if (menu != 0 && cost > 0 && cost != 100) {
            menu->points_16 -= cost;
            menu->spent_18[menu->column_02] = cost;
            ship_status_gauge_set_target(menu->points_16);
        }
        set_help(menu, 0);
        ship_name_caption_set_hidden(1);
        result = 2;
        break;
    }
    }
    ((ShipMenuFillMemberListsParty * (*)(void))ship_party_record)();
    return result;
}

/* --- 0x8013D3F0: command-page enter handler 3 --- */

/* Command-page enter handler, ship_command_page_handlers[3]: reset the page step byte
   +1 and return 2. */
/*
 * ship_command_page_enter_3: command-page enter handler 3.
 *
 * Game: entry 3 of ship_command_page_handlers: clears the page's step byte (+1) and returns 2.
 * In: the page.
 * Out: 2.
 * Side effects: writes the page.
 * Confirmed: read from the decompiled source; not traced in a run
 */
s32 ship_command_page_enter_3(ShipCommandPageEnter4Unk *page) {
    page->value = 0;

    return 2;
}

/* --- 0x8013D400: record a kind-3 command --- */

/* Record a kind-3 command entry through ship_command_record_placement (entry column, byte 1 =
   row). */
/*
 * ship_command_record_kind3: record a kind-3 command.
 *
 * Game: calls ship_command_record_placement(row, column, 3, -1, -1, -1).
 * In: row, column.
 * Out: none.
 * Side effects: writes the window.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_command_record_kind3(int row, int column) {
    ship_command_record_placement(row, column, 3, -1, -1, -1);
}

/* --- 0x8013D430: command menu: pick a party slot (kind 3) --- */

static inline s32 ship_command_menu_pick_slot_kind3_first_free_slot(ShipCommandMenuPickSlotKind3Menu *menu)
{
    s32 count;
    s32 slot;
    s32 column;
    s32 value;
    u8 *party;

    column = menu->column_02;
    count = 0;
    party = ship_party_record();
    if (party != 0) {
        for (count = 0; count < 4; count++) {
            if ((s8)party[count] < 0) {
                break;
            }
        }
    }
    for (slot = 0; slot >= 0 && slot < count && ship_command_row_available(slot, column, 3, 0, count) == 0; slot++) {
    }
    value = slot > -1 ? slot : -1;
    value = value < count ? value : count;
    if (value < 0 || value >= count) {
        value = -1;
    }
    return value;
}

/*
 * ship_command_menu_pick_slot_kind3: command menu: pick a party slot (kind 3).
 *
 * Game: the kind-3 twin of ship_command_menu_pick_slot_kind6 with a sound id at +0x16; update handler 2.
 * In: the page record.
 * Out: 0, 1 or 2.
 * Side effects: writes the menu and window.
 * Confirmed: the decompiled source, which titles it so; not traced in a run
 */
s32 ship_command_menu_pick_slot_kind3(ShipCommandMenuPickSlotKind3Menu *menu)
{
    s32 result;
    ShipChoiceGridSetSlotAndRowCommand clear_first;
    ShipChoiceGridSetSlotAndRowCommand clear_last;

    result = 0;
    switch (menu->state_01) {
    case 0:
        menu->selected_08 = ship_command_menu_pick_slot_kind3_first_free_slot(menu);
        ship_grid_panel_set_byte_02(0);
        ship_status_gauge_set_target(menu->sound_16);
        menu->state_01 = 1;
    case 1:
        menu->selected_08 = ship_party_row_cursor_step(menu->selected_08, menu->column_02, 3, 0, 2);
        if (pad_record_table[0]->pressed & 0x200) {
            s32 count;
            u8 *party;

            ship_status_gauge_set_target(menu->sound_16);
            count = 0;
            party = ship_party_record();
            if (party != 0) {
                for (count = 0; count < 4; count++) {
                    if ((s8)party[count] < 0) {
                        break;
                    }
                }
            }
            if (menu != 0) {
                s32 selected;
                s32 column;

                column = menu->column_02;
                selected = menu->selected_08;
                clear_first.row = selected;
                clear_first.column = column;
                clear_first.slot = 1;
                clear_first.row_value = -1;
                clear_first.value = -1;
                ship_choice_grid_set_slot_and_row(&clear_first);
                clear_last.row = selected;
                clear_last.column = column;
                clear_last.slot = 3;
                clear_last.row_value = -1;
                clear_last.value = -1;
                ship_choice_grid_set_slot_and_row(&clear_last);
                ship_command_column_replay(menu->column_02, count);
                if (menu != 0) {
                    menu->flag_0A = 0;
                }
                ship_name_caption_set_hidden(1);
            }
            ship_rank_panel_set_selection(-1);
            ship_grid_panel_set_byte_02(1);
            sound_effect_play(0xF, 1, 7);
            result = 1;
        } else if (pad_record_table[0]->pressed & 0x100) {
            ship_command_record_kind3(menu->column_02, menu->selected_08);
            ship_rank_panel_set_selection(-1);
            ship_grid_panel_set_byte_02(1);
            sound_effect_play(0xF, 1, 2);
            menu->state_01 = 2;
        }
        break;
    case 2:
        result = 2;
        break;
    }
    return result;
}

/* --- 0x8013D708: command-page enter handler 2 --- */

/* Command-page enter handler, ship_command_page_handlers[2]: reset the page step byte
   +1 and return 2. */
/*
 * ship_command_page_enter_2: command-page enter handler 2.
 *
 * Game: entry 2 of ship_command_page_handlers: clears the page's step byte (+1) and returns 2.
 * In: the page.
 * Out: 2.
 * Side effects: writes the page.
 * Confirmed: read from the decompiled source; not traced in a run
 */
s32 ship_command_page_enter_2(ShipCommandPageEnter4Unk *page) {
    page->value = 0;

    return 2;
}

/* --- 0x8013D718: test whether a list entry can still be used --- */

static inline s32 capacity(s32 mode) {
    s32 count = 0;
    switch (mode) {
    case 0:
        count = 30;
        break;
    case 1:
        count = 80;
        break;
    }
    return count;
}
static inline s32 ship_item_usable_index_party_count(void) {
    s32 count = 0;
    s8 *party = ship_party_record();
    if (party != 0) {
        for (count = 0; count < 4; count++)
            if (party[count] < 0)
                break;
    }
    return count;
}
static inline s32 available(s32 mode, Item *items, s32 index) {
    s32 count = 0;
    if (items != 0) {
        s32 party = ship_item_usable_index_party_count();
        s32 category = -1;
        s32 i;
        switch (mode) {
        case 0:
            category = 1;
            break;
        case 1:
            category = 2;
            break;
        }
        if (party > 0 && party <= 4 && category != -1) {
            for (i = 0; i < party; i++) {
                if (((s8 *)&ship_command_window)[0x14 + i * 5] == category &&
                    ((s8 *)&ship_command_window)[0x16 + i * 5] == index)
                    count++;
            }
        }
        count = items[index].count - count;
    }
    return count;
}
static inline s32 allowed_first(s32 id) {
    s32 enabled = 0;
    if (id >= 0x1E0 && id <= 0x1FD) {
        if (ship_item_records[(u32)(id - 0x1E0)].usable & 1)
            enabled = 1;
    }
    return enabled;
}
static inline s32 allowed_second(s32 id) {
    s32 enabled = 0;
    if (id >= 0xF0 && id <= 0x13F) {
        if (item_records[(u32)(id - 0xF0)].usable & 1)
            enabled = 1;
    }
    return enabled;
}
/*
 * ship_item_usable_index: test whether a list entry can still be used.
 *
 * Game: takes off the amounts the party members already reserved and checks the id range and
 *   descriptor flag. Mode 0 is the 30-entry list at party +0x14E, mode 1 the 80-entry list at
 *   +0xE.
 * In: as the decompiled source.
 * Out: the id, or negative.
 * Side effects: none.
 * Confirmed: the decompiled source, which titles it so; not traced in a run
 */
s32 ship_item_usable_index(s32 mode, Item *items, s32 index) {
    s32 result = -1;
    s32 limit = capacity(mode);
    if (items != 0 && index >= 0 && index < limit) {
        if (available(mode, items, index) > 0) {
            s32 id = items[index].id;
            switch (mode) {
            case 0:
                if (allowed_first(id))
                    result = id;
                break;
            case 1:
                if (allowed_second(id))
                    result = id;
                break;
            }
        }
    }
    return result;
}

/* --- 0x8013D938: record a command for the item chosen from a six-entry page --- */

static inline void place_selected_item(void *column, void *row, s32 kind, s8 *values, s32 index)
{
    s8 *table;
    s32 result;
    s32 found;
    s8 *state;
    s32 mode;
    s32 value;

    found = 0;
    table = 0;
    result = -1;

    switch (kind) {
    case 0:
        state = ship_party_record();
        if (state != 0) {
            table = state + 0x14E;
        }
        break;
    case 1:
        state = ship_party_record();
        if (state != 0) {
            table = state + 0xE;
        }
        break;
    }
    if (table != 0 && values != 0 && index >= 0 && index < 6) {
        result = ship_item_usable_index(kind, table, values[index]);
    }
    if (result >= 0) {
        found = 1;
    }
    if (found) {
        value = values[index];
        mode = -1;
        switch (kind) {
        case 0:
            mode = 1;
            break;
        case 1:
            mode = 2;
            break;
        }
        if (mode != -1) {
            ((void (*)(void *, void *, s32, s32, s32, s32))ship_command_record_placement)(column, row, mode, value, -1, -1);
        }
    }
}

/*
 * ship_item_record_placement: record a command for the item chosen from a six-entry page.
 *
 * Game: resolves values[index] through ship_item_usable_index and records it with ship_command_record_placement.
 * In: as the decompiled source.
 * Out: none.
 * Side effects: writes the window.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_item_record_placement(void *column, void *row, s32 kind, s8 *values, s32 index)
{
    place_selected_item(column, row, kind, values, index);
}

/* --- 0x8013DA50: find a list mode that has usable entries --- */

/*
 * ship_item_list_mode_find_usable: find a list mode that has usable entries.
 *
 * Game: wraps the value to 0 or 1 and tries at most two candidates in the direction.
 * In: mode, direction.
 * Out: the mode.
 * Side effects: none.
 * Confirmed: read from the decompiled source; not traced in a run
 */
s32 ship_item_list_mode_find_usable(s32 value, s32 step) {
    s32 temp = value;
    s32 direction;
    s32 count;
    s32 i;

    if (temp < 0) {
        temp = 1;
    }
    if (temp > 1) {
        temp = 0;
    }
    value = temp;

    direction = -1;
    if (step > -1) {
        direction = step;
    }

    count = 1;
    if (direction < 1) {
        count = direction;
    }

    if (count != 0) {
        i = 0;
        while (i < 2) {
            if (ship_item_count_usable(value) > 0) {
                break;
            }
            temp = value + count;
            if (temp < 0) {
                temp = 1;
            }
            if (temp > 1) {
                temp = 0;
            }
            value = temp;
            i++;
        }
    }

    return value;
}

/* --- 0x8013DB0C: step the list mode with the pad --- */

/* Step the inventory list mode (0..1) with pad direction bits 1/2 through
   ship_item_list_mode_find_usable. Retail callers read ship_item_list_mode_find_usable's result from r3 as the
   return value, although this is declared void. */
/*
 * ship_item_list_mode_step: step the list mode with the pad.
 *
 * Game: pad bit 1 gives -1 and bit 2 +1, through ship_item_list_mode_find_usable.
 * In: mode.
 * Out: the new mode.
 * Side effects: none.
 * Confirmed: read from code. Retail tail-calls ship_item_list_mode_find_usable and its caller
 *   reads the result from r3; the copy was declared void until the function trace build showed
 *   such functions (the development notes, "Host runtime and aurora"; 2026-11-16).
 */
s32 ship_item_list_mode_step(s32 value) {
    ShipCommandMenuSpecialMoveInput *inputs;
    s32 direction;
    u32 flags;

    inputs = pad_inputs;
    direction = 0;
    flags = inputs[active_pad_index].directionFlags;
    /* bit 1: -1; bit 2: +1; both: 0 */
    if ((flags & 1) != 0) {
        direction = -1;
    }
    if ((flags & 2) != 0) {
        direction++;
    }
    return ship_item_list_mode_find_usable(value + direction, direction);
}

/* --- 0x8013DB64: pick the first usable list mode --- */

/* Pick the first usable inventory list mode, ship_item_list_mode_find_usable(0, 1). Its retail
   caller ship_command_menu_item reads the result from r3. */
/*
 * ship_item_list_mode_first_usable: pick the first usable list mode.
 *
 * Game: returns ship_item_list_mode_find_usable(0, 1).
 * In: none.
 * Out: the mode.
 * Side effects: none.
 * Confirmed: read from code; as ship_item_list_mode_step (retail's tail call, 2026-11-16).
 */
s32 ship_item_list_mode_first_usable(void) {
    return ship_item_list_mode_find_usable(0, 1);
}

/* --- 0x8013DB8C: wrap a page index into the mode's page count --- */

/*
 * ship_item_page_wrap: wrap a page index into the mode's page count.
 *
 * Game: negative gives the last page and beyond the last gives 0.
 * In: mode, page, direction.
 * Out: the page.
 * Side effects: none.
 * Confirmed: read from the decompiled source; not traced in a run
 */
int ship_item_page_wrap(int mode, int index) {
    int count = ship_item_page_count(mode);
    int result = index;

    if (index < 0) {
        result = count - 1;
    }
    if (result > count - 1) {
        result = 0;
    }
    return result;
}

/* --- 0x8013DBDC: step the page with the pad --- */

/* Step the inventory page with pad direction bits 1/2, wrapped by
   ship_item_page_wrap to the page count of the mode. */
/*
 * ship_item_page_step: step the page with the pad.
 *
 * Game: adds the pad direction and wraps through ship_item_page_wrap.
 * In: mode, page.
 * Out: the page.
 * Side effects: none.
 * Confirmed: read from the decompiled source; not traced in a run
 */
s32 ship_item_page_step(s32 first, s32 value) {
    s32 direction;
    u32 flags;
    ShipCommandMenuSpecialMoveInput *inputs;

    inputs = pad_inputs;
    flags = inputs[active_pad_index].directionFlags;
    direction = 0;
    if ((flags & 1) != 0) {
        direction = -1;
    }
    if ((flags & 2) != 0) {
        direction++;
    }
    /* ship_item_page_wrap reads only its first two arguments */
    return ((s32 (*)(s32, s32, s32))ship_item_page_wrap)(first, value + direction, direction);
}

/* --- 0x8013DC34: step the item menu's cursor --- */

static inline s32 menu_find_slot(ShipItemMenuCursorStepMenu *menu, s32 cursor, s32 direction)
{
    s32 step;
    s32 i;

    if (cursor < -1) {
        cursor = 5;
    }
    if (cursor > 5) {
        cursor = -1;
    }
    step = direction > -1 ? direction : -1;
    step = step < 1 ? step : 1;
    if (step != 0) {
        for (i = 0; i < 7; i++) {
            if (cursor < 0 || menu->slots_10[cursor] >= 0) {
                break;
            }
            cursor += step;
            if (cursor < -1) {
                cursor = 5;
            }
            if (cursor > 5) {
                cursor = -1;
            }
        }
    }
    return cursor;
}

/*
 * ship_item_menu_cursor_step: step the item menu's cursor.
 *
 * Game: pad bits 8 and 4 move the cursor over -1 to 5 with wrap, skipping empty slots and changing
 *   page or mode at the ends.
 * In: the menu.
 * Out: none.
 * Side effects: writes the menu.
 * Confirmed: the decompiled source, which titles it so; not traced in a run
 */
void ship_item_menu_cursor_step(ShipItemMenuCursorStepMenu *menu)
{
    s32 cursor;
    s32 base;
    s32 direction;
    u32 flags;
    s32 page;
    s32 mode;

    if (menu == 0) {
        return;
    }
    flags = pad_inputs[active_pad_index].directionFlags;
    base = menu->cursor_07;
    direction = 0;
    if ((flags & 8) != 0) {
        direction = -1;
    }
    if ((flags & 4) != 0) {
        direction++;
    }
    cursor = menu_find_slot(menu, base + direction, direction);
    ship_battle_list_set_highlighted_row(cursor);
    if (menu->cursor_07 != cursor) {
        if (menu != 0) {
            menu->flag_0A = 0;
        }
        ship_name_caption_set_hidden(1);
        ((void (*)(s8))ship_battle_list_set_header_cursor)(cursor < 0);
        ((void (*)(s8))ship_battle_list_set_flag_31)(cursor >= 0);
        sound_effect_play(0xF, 1, 0);
    } else if (cursor >= 0) {
        page = ship_item_page_step(menu->mode_05, menu->page_06);
        if (menu->page_06 != page) {
            menu->page_06 = page;
            ship_item_page_collect(menu->slots_10, menu->mode_05, menu->page_06);
            cursor = menu_find_slot(menu, menu->cursor_07, -1);
            ship_battle_list_set_highlighted_row(cursor);
            ship_item_menu_build_rows(menu->mode_05, menu->page_06, menu->slots_10);
            if (menu != 0) {
                menu->flag_0A = 0;
            }
            ship_name_caption_set_hidden(1);
            sound_effect_play(0xF, 1, 0);
        }
    } else {
        mode = ship_item_list_mode_step(menu->mode_05);
        if (menu->mode_05 != mode) {
            menu->mode_05 = mode;
            menu->page_06 = 0;
            ((void (*)(s8))ship_battle_list_set_selected_tab)(menu->mode_05 + 6);
            ship_item_page_collect(menu->slots_10, menu->mode_05, menu->page_06);
            ship_item_menu_build_rows(menu->mode_05, menu->page_06, menu->slots_10);
            sound_effect_play(0xF, 1, 0);
        }
    }
    menu->cursor_07 = cursor;
}

/* --- 0x8013DEFC: list one page of usable entries --- */

/*
 * ship_item_page_collect: list one page of usable entries.
 *
 * Game: skips page * 6 usable entries and writes up to six indices. Mode 0 is the 30-entry list at
 *   party +0x14E, mode 1 the 80-entry list at +0xE.
 * In: output, mode, page.
 * Out: the count.
 * Side effects: writes the output.
 * Confirmed: the decompiled source, which titles it so; not traced in a run
 */
s32 ship_item_page_collect(s8 *output, s32 mode, s32 page) {
    s8 *dest;
    s32 limit;
    s32 found;
    s32 valid;
    s32 skip;
    Item *items;
    s32 i;
    s8 *base;
    s32 count;
    count = 0;
    items = 0;
    switch (mode) {
    case 0:
        base = ship_party_record();
        if (base != 0) items = (Item *)(base + 0x14E);
        break;
    case 1:
        base = ship_party_record();
        if (base != 0) items = (Item *)(base + 0xE);
        break;
    }
    if (items != 0 && output != 0) {
        limit = capacity(mode);
        skip = page * 6;
        for (i = 0; i < limit && skip > 0; i++) {
            found = 0;
            if (items != 0 && ship_item_usable_index(mode, items, i) >= 0)
                found = 1;
            if (found)
                skip--;
        }
        dest = output;
        for (count = 0; i < limit && count < 6; i++) {
            valid = 0;
            if (items != 0) {
                if (ship_item_usable_index(mode, items, i) >= 0)
                    valid = 1;
            }
            if (valid) {
                *dest = i;
                count++;
                dest++;
            }
        }
        for (i = count; i < 6; i++)
            output[i] = -1;
    }
    return count;
}

/* --- 0x8013E0BC: build the item menu's six rows --- */

static inline s32 ship_item_menu_build_rows_party_count(void) {
    s32 count = 0;
    s8 *party = ship_party_record();
    if (party != 0) {
        for (count = 0; count < 4; count++)
            if (party[count] < 0)
                break;
    }
    return count;
}
static inline s32 ship_item_menu_build_rows_available(s32 mode, Item *items, s32 index) {
    s32 count = 0;
    if (items != 0) {
        s32 party = ship_item_menu_build_rows_party_count();
        s32 category = -1;
        s32 i;
        switch (mode) {
        case 0:
            category = 1;
            break;
        case 1:
            category = 2;
            break;
        }
        if (party > 0 && party <= 4 && category != -1) {
            for (i = 0; i < party; i++) {
                if (((s8 *)&ship_command_window)[0x14 + i * 5] == category &&
                    ((s8 *)&ship_command_window)[0x16 + i * 5] == index)
                    count++;
            }
        }
        count = items[index].count - count;
    }
    return count;
}
static inline void ship_item_menu_build_rows_initialize(ItemRecord **entries, s8 *values, s8 *types, s8 *flags) {
    s32 i;
    if (entries == 0)
        return;
    if (values == 0)
        return;
    if (types == 0)
        return;
    if (flags == 0)
        return;
    for (i = 0; i < 6; i++) {
        entries[i] = 0;
        values[i] = -1;
        types[i] = -1;
        flags[i] = 0;
    }
}
static inline Item *ship_item_menu_build_rows_get_items(s32 mode) {
    Item *items = 0;
    s8 *base;
    switch (mode) {
    case 0:
        base = ship_party_record();
        if (base != 0) items = (Item *)(base + 0x14E);
        break;
    case 1:
        base = ship_party_record();
        if (base != 0) items = (Item *)(base + 0xE);
        break;
    }
    return items;
}
static inline s32 get_type(s32 mode) {
    s32 type = -1;
    switch (mode) {
    case 0: type = 6; break;
    case 1: type = 7; break;
    }
    return type;
}
/*
 * ship_item_menu_build_rows: build the item menu's six rows.
 *
 * Game: fills descriptors, amounts, categories and availability. Mode 0 is the 30-entry list at
 *   party +0x14E, mode 1 the 80-entry list at +0xE.
 * In: as the decompiled source.
 * Out: none.
 * Side effects: writes the rows.
 * Confirmed: the decompiled source, which titles it so; not traced in a run
 */
void ship_item_menu_build_rows(s32 mode, int page_wide, s8 *slots) { s8 page = (s8)page_wide; /* skies: narrowed on entry, as on PowerPC */
    ItemRecord *entries[6];
    s8 amounts[6];
    s8 types[6];
    s8 flags[6];
    Item *items;
    s32 i, mask;
    ship_item_menu_build_rows_initialize(entries, amounts, types, flags);
    items = ship_item_menu_build_rows_get_items(mode);
    if (items != 0) {
        for (i = 0; i < 6; i++) {
            s32 index = slots[i];
            s32 id = ship_item_usable_index(mode, items, index);
            if (id >= 0) {
                switch (mode) {
                case 0: entries[i] = &ship_item_records[id - 0x1E0]; break;
                case 1: entries[i] = (ItemRecord *)&item_records[id - 0xF0]; break;
                }
                types[i] = get_type(mode);
                amounts[i] = ship_item_menu_build_rows_available(mode, items, index);
                flags[i] = 1;
            }
        }
    }
    mask = get_mask(flags);
    ship_battle_list_copy_row_entries((void **)entries);
    ship_battle_list_copy_row_values(amounts);
    ship_battle_list_copy_row_icons(types);
    ship_battle_list_set_row_mask((s8)mask);
    ship_battle_list_set_flag_07((s8)ship_item_page_count(mode));
    ship_battle_list_set_byte_08(page);
}

/* --- 0x8013E42C: count the pages of a list --- */

static inline s32 ship_item_page_count_party_count(void) {
    s32 count = 0;
    s8 *party = ship_party_record();
    if (party != 0) {
        for (count = 0; count < 4; count++)
            if (party[count] < 0)
                break;
    }
    return count;
}
static inline s32 ship_item_page_count_available(s32 mode, Item *items, s32 index) {
    s32 count = 0;
    if (items != 0) {
        s32 party = ship_item_page_count_party_count();
        s32 category = -1;
        s32 i;
        switch (mode) {
        case 0:
            category = 1;
            break;
        case 1:
            category = 2;
            break;
        }
        if (party > 0 && party <= 4 && category != -1) {
            for (i = 0; i < party; i++) {
                if (((s8 *)&ship_command_window)[0x14 + i * 5] == category &&
                    ((s8 *)&ship_command_window)[0x16 + i * 5] == index)
                    count++;
            }
        }
        count = items[index].count - count;
    }
    return count;
}
/* Counts the usable entries of a 30-slot (mode 0) or 80-slot (mode 1) list. */
static inline s32 count_first(void) {
    Item *items;
    s32 total;
    s32 index;
    s8 *base;
    s16 *ids;

    total = 0;
    items = 0;
    base = ship_party_record();
    if (base != 0)
        items = (Item *)(base + 0x14E);
    if (items != 0) {
        ids = (s16 *)items;
        for (index = 0; index < 30; index++) {
            if (ship_item_page_count_available(0, items, index) > 0 && allowed_first(ids[index * 2]))
                total++;
        }
    }
    return total;
}
static inline s32 count_second(void) {
    s32 total;
    s32 index;
    Item *items;
    s8 *base;
    s16 *ids;

    total = 0;
    items = 0;
    base = ship_party_record();
    if (base != 0)
        items = (Item *)(base + 0xE);
    if (items != 0) {
        ids = (s16 *)items;
        for (index = 0; index < 80; index++) {
            if (ship_item_page_count_available(1, items, index) > 0 && allowed_second(ids[index * 2]))
                total++;
        }
    }
    return total;
}
/*
 * ship_item_page_count: count the pages of a list.
 *
 * Game: (usable + 5) / 6, at least 1. Mode 0 is the 30-entry list at party +0x14E, mode 1 the
 *   80-entry list at +0xE.
 * In: mode.
 * Out: the pages.
 * Side effects: none.
 * Confirmed: read from the decompiled source; not traced in a run
 */
s32 ship_item_page_count(s32 mode) {
    s32 pages = 1;
    s32 total = 0;
    switch (mode) {
    case 0:
        total = count_first();
        break;
    case 1:
        total = count_second();
        break;
    }
    if (total != 0)
        pages = (total + 5) / 6;
    return pages;
}

/* --- 0x8013E730: count the usable entries of a list --- */

static inline s32 ship_item_count_usable_party_count(void) {
    s32 count = 0;
    s8 *party = ship_party_record();
    if (party != 0) {
        for (count = 0; count < 4; count++)
            if (party[count] < 0)
                break;
    }
    return count;
}
static inline s32 ship_item_count_usable_available(s32 mode, Item *items, s32 index) {
    s32 count = 0;
    if (items != 0) {
        s32 party = ship_item_count_usable_party_count();
        s32 category = -1;
        s32 i;
        switch (mode) {
        case 0:
            category = 1;
            break;
        case 1:
            category = 2;
            break;
        }
        if (party > 0 && party <= 4 && category != -1) {
            for (i = 0; i < party; i++) {
                if (((s8 *)&ship_command_window)[0x14 + i * 5] == category &&
                    ((s8 *)&ship_command_window)[0x16 + i * 5] == index)
                    count++;
            }
        }
        count = items[index].count - count;
    }
    return count;
}
/* Counts the usable entries of a 30-slot (mode 0) or 80-slot (mode 1) list. */
static inline s32 ship_item_count_usable_count_first(void) {
    Item *items;
    s32 total;
    s32 index;
    s8 *base;
    s16 *ids;

    total = 0;
    items = 0;
    base = ship_party_record();
    if (base != 0)
        items = (Item *)(base + 0x14E);
    if (items != 0) {
        ids = (s16 *)items;
        for (index = 0; index < 30; index++) {
            if (ship_item_count_usable_available(0, items, index) > 0 && allowed_first(ids[index * 2]))
                total++;
        }
    }
    return total;
}
static inline s32 ship_item_count_usable_count_second(void) {
    s32 total;
    s32 index;
    Item *items;
    s8 *base;
    s16 *ids;

    total = 0;
    items = 0;
    base = ship_party_record();
    if (base != 0)
        items = (Item *)(base + 0xE);
    if (items != 0) {
        ids = (s16 *)items;
        for (index = 0; index < 80; index++) {
            if (ship_item_count_usable_available(1, items, index) > 0 && allowed_second(ids[index * 2]))
                total++;
        }
    }
    return total;
}
/*
 * ship_item_count_usable: count the usable entries of a list.
 *
 * Game: an entry counts when its remaining amount is positive and its descriptor flag bit 1 is
 *   set. Mode 0 is the 30-entry list at party +0x14E, mode 1 the 80-entry list at +0xE.
 * In: mode.
 * Out: the count.
 * Side effects: none.
 * Confirmed: read from the decompiled source; not traced in a run
 */
s32 ship_item_count_usable(s32 mode) {
    s32 result = 0;
    switch (mode) {
    case 0:
        result = ship_item_count_usable_count_first();
        break;
    case 1:
        result = ship_item_count_usable_count_second();
        break;
    }
    return result;
}

/* --- 0x8013EA10: flag which lists have a usable entry --- */

static inline s32 ship_item_lists_available_flags_party_count(void) {
    s32 count = 0;
    s8 *party = ship_party_record();
    if (party != 0) {
        for (count = 0; count < 4; count++)
            if (party[count] < 0)
                break;
    }
    return count;
}
static inline s32 ship_item_lists_available_flags_available(s32 mode, Item *items, s32 index) {
    s32 count = 0;
    if (items != 0) {
        s32 party = ship_item_lists_available_flags_party_count();
        s32 category = -1;
        s32 i;
        switch (mode) {
        case 0:
            category = 1;
            break;
        case 1:
            category = 2;
            break;
        }
        if (party > 0 && party <= 4 && category != -1) {
            for (i = 0; i < party; i++) {
                if (((s8 *)&ship_command_window)[0x14 + i * 5] == category &&
                    ((s8 *)&ship_command_window)[0x16 + i * 5] == index)
                    count++;
            }
        }
        count = items[index].count - count;
    }
    return count;
}
static inline s32 ship_item_lists_available_flags_count_first(void) {
    s32 total;
    s32 index;
    Item *items;
    s8 *base;
    s16 *ids;

    total = 0;
    items = 0;
    base = ship_party_record();
    if (base != 0)
        items = (Item *)(base + 0x14E);
    if (items != 0) {
        ids = (s16 *)items;
        for (index = 0; index < 30; index++) {
            if (ship_item_lists_available_flags_available(0, items, index) > 0 && allowed_first(ids[index * 2]))
                total++;
        }
    }
    return total;
}
static inline s32 ship_item_lists_available_flags_count_second(void) {
    Item *items;
    s32 total;
    s32 index;
    s8 *base;
    s16 *ids;

    total = 0;
    items = 0;
    base = ship_party_record();
    if (base != 0)
        items = (Item *)(base + 0xE);
    if (items != 0) {
        ids = (s16 *)items;
        for (index = 0; index < 80; index++) {
            if (ship_item_lists_available_flags_available(1, items, index) > 0 && allowed_second(ids[index * 2]))
                total++;
        }
    }
    return total;
}
/*
 * ship_item_lists_available_flags: flag which lists have a usable entry.
 *
 * Game: bit 0x80 for the 80-entry list and 0x40 for the 30-entry list.
 * In: none.
 * Out: the flags.
 * Side effects: none.
 * Confirmed: read from the decompiled source; not traced in a run
 */
s32 ship_item_lists_available_flags(void) {
    s32 flags;

    flags = ship_item_lists_available_flags_count_second() > 0 ? 0x80 : 0;
    flags |= ship_item_lists_available_flags_count_first() > 0 ? 0x40 : 0;
    return flags;
}

/* --- 0x8013ECF4: publish the item menu's state and run one update --- */

/*
 * ship_item_menu_publish: publish the item menu's state and run one update.
 *
 * Game: stores the selectors and the availability flags through the UI helpers.
 * In: as the decompiled source.
 * Out: none.
 * Side effects: writes the menu state.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_item_menu_publish(s32 mode, s32 page, s32 cursor_row, void *slots) {
    ship_battle_list_set_kind(1);
    ((void (*)(s32))ship_battle_list_set_highlighted_row)((s8)cursor_row);
    ship_battle_list_set_sprite_mask((s16)ship_item_lists_available_flags());
    ship_battle_list_set_selected_tab((s8)(mode + 6));
    ship_battle_list_set_header_cursor((s8)((unsigned int)cursor_row >> 31));
    ship_battle_list_set_flag_31((s8)(1 ^ ((unsigned int)cursor_row >> 31)));
    ship_item_menu_build_rows(mode, page, slots);
    ship_battle_list_set_hidden(0);
}

/* --- 0x8013ED9C: command menu: choose an item and its target --- */

static inline s32 ship_command_menu_item_party_count(void) {
    s32 count = 0;
    s8 *party = ship_party_record();
    if (party != 0) {
        for (count = 0; count < 4; count++)
            if (party[count] < 0)
                break;
    }
    return count;
}

static inline s32 ship_command_menu_item_party_size(void) {
    return ship_command_menu_item_party_count();
}

static inline Item *ship_command_menu_item_get_items(s32 mode) {
    Item *items = 0;
    s8 *base;
    switch (mode) {
    case 0:
        base = ship_party_record();
        if (base != 0) items = (Item *)(base + 0x14E);
        break;
    case 1:
        base = ship_party_record();
        if (base != 0) items = (Item *)(base + 0xE);
        break;
    }
    return items;
}

static inline s32 slot_item(s32 mode, s8 *slots, s32 index) {
    s32 id = -1;
    Item *items = ship_command_menu_item_get_items(mode);
    if (items != 0 && slots != 0 && index >= 0 && index < 6)
        id = ship_item_usable_index(mode, items, slots[index]);
    return id;
}

static inline void ship_command_menu_item_set_active(ShipCommandMenuItemMenu *menu, s32 active) {
    if (menu != 0)
        menu->flag_0A = active;
    ship_name_caption_set_hidden(!active);
}

static inline s32 get_kind(s32 mode) {
    s32 kind = -1;
    switch (mode) {
    case 0: kind = 1; break;
    case 1: kind = 2; break;
    }
    return kind;
}

static inline s32 get_limit(s32 mode) {
    s32 limit = -1;
    switch (mode) {
    case 0: limit = 9; break;
    case 1: limit = 10; break;
    }
    return limit;
}

static inline s32 first_free(s32 column, s32 kind, s32 count) {
    s32 slot;
    for (slot = 0; slot >= 0 && slot < count && ship_command_row_available(slot, column, kind, 0, count) == 0; slot++) {
    }
    return slot;
}

static inline s32 ship_command_menu_item_first_free_slot(ShipCommandMenuItemMenu *menu, s32 kind) {
    s32 count;
    s32 slot;
    s32 column;
    s32 value;

    column = menu->column_02;
    count = ship_command_menu_item_party_size();
    slot = first_free(column, kind, count);
    value = slot > -1 ? slot : -1;
    value = value < count ? value : count;
    if (value < 0 || value >= count) {
        value = -1;
    }
    return value;
}

static inline s32 item_ok(s32 mode, s8 *slots, s32 index) {
    s32 found = 0;
    if (slot_item(mode, slots, index) >= 0)
        found = 1;
    return found;
}

static inline s32 has_item(s32 mode, s8 *slots, s32 cursor) {
    s32 found = 0;
    if (cursor >= 0) {
        if (item_ok(mode, slots, cursor))
            found = 1;
    }
    return found;
}

static inline void show_description(s32 mode, s8 *slots, s32 cursor) {
    char *text = 0;
    s32 page = 3 <= cursor;
    s32 id = slot_item(mode, slots, cursor);
    if (id >= 0) {
        switch (mode) {
        case 0: text = ship_item_descriptions[(u32)(id - 0x1E0)]; break;
        case 1: text = item_descriptions[(u32)(id - 0xF0)]; break;
        }
    }
    ship_name_caption_set_side(page);
    if (text == 0)
        text = ship_blank_name_text;
    ship_name_caption_set_text(text);
}

static inline void describe(ShipCommandMenuItemMenu *menu) {
    if (menu != 0)
        show_description(menu->mode_05, menu->slots_10, menu->cursor_07);
}

static inline s32 close_description(ShipCommandMenuItemMenu *menu) {
    s32 closed = 0;
    if (pad_record_table[0]->pressed & 0xF0F) {
        ship_command_menu_item_set_active(menu, 0);
        sound_effect_play(0xF, 1, 7);
        closed = 1;
    }
    return closed;
}

static inline void clear_cells(s32 column, s32 selected) {
    ShipChoiceGridSetSlotAndRowCommand clear_last;
    ShipChoiceGridSetSlotAndRowCommand clear_first;

    clear_first.row = selected;
    clear_first.column = column;
    clear_first.slot = 1;
    clear_first.value = clear_first.row_value = -1;
    ship_choice_grid_set_slot_and_row(&clear_first);
    clear_last.row = selected;
    clear_last.column = column;
    clear_last.slot = 3;
    clear_last.value = clear_last.row_value = -1;
    ship_choice_grid_set_slot_and_row(&clear_last);
}

static inline void clear_selection(ShipCommandMenuItemMenu *menu, s32 count) {
    if (menu != 0) {
        s32 column = menu->column_02;
        clear_cells(column, menu->selected_08);
        ship_command_column_replay(menu->column_02, count);
        ship_command_menu_item_set_active(menu, 0);
    }
}

/*
 * ship_command_menu_item: command menu: choose an item and its target.
 *
 * Game: a seven-state machine, update handler 1 of ship_command_update_handlers.
 * In: the menu.
 * Out: 0 while running, 1 on cancel, 2 after state 6.
 * Side effects: writes the menu and window.
 * Confirmed: the decompiled source, which titles it so; not traced in a run
 */
s32 ship_command_menu_item(ShipCommandMenuItemMenu *menu) {
    s32 result;
    result = 0;
    switch (menu->state_01) {
    case 0:
        menu->mode_05 = ship_item_list_mode_first_usable();
        menu->page_06 = 0;
        menu->cursor_07 = -1;
        menu->state_01 = 1;
    case 1:
        ship_item_page_collect(menu->slots_10, menu->mode_05, menu->page_06);
        ship_item_menu_publish(menu->mode_05, menu->page_06, menu->cursor_07, menu->slots_10);
        ship_rank_panel_set_selection(-1);
        ship_command_menu_item_set_active(menu, 0);
        menu->state_01 = 2;
    case 2:
        ship_item_menu_cursor_step(menu);
        if (pad_record_table[0]->pressed & 0x200) {
            ship_battle_list_set_hidden(1);
            ship_command_menu_item_set_active(menu, 0);
            sound_effect_play(0xF, 1, 7);
            result = 1;
        } else if (pad_record_table[0]->pressed & 0x100) {
            if (!item_ok(menu->mode_05, menu->slots_10, menu->cursor_07)) {
                sound_effect_play(0xF, 1, 3);
            } else {
                ship_command_menu_item_set_active(menu, 0);
                ship_grid_panel_set_byte_02(0);
                sound_effect_play(0xF, 1, 2);
                menu->state_01 = 4;
            }
        } else if (pad_record_table[0]->pressed & 0x400) {
            if (has_item(menu->mode_05, menu->slots_10, menu->cursor_07)) {
                describe(menu);
                ship_command_menu_item_set_active(menu, 1);
                sound_effect_play(0xF, 1, 6);
                menu->state_01 = 3;
            }
        }
        break;
    case 3:
        if (close_description(menu)) {
            menu->state_01 = 2;
        }
        break;
    case 4:
        menu->selected_08 = ship_command_menu_item_first_free_slot(menu, get_kind(menu->mode_05));
        menu->state_01 = 5;
    case 5:
        menu->selected_08 = ship_party_row_cursor_step(menu->selected_08, menu->column_02, get_kind(menu->mode_05), 0,
                                        get_limit(menu->mode_05));
        if (pad_record_table[0]->pressed & 0x200) {
            clear_selection(menu, ship_command_menu_item_party_size());
            ship_rank_panel_set_selection(-1);
            ship_grid_panel_set_byte_02(1);
            sound_effect_play(0xF, 1, 7);
            menu->state_01 = 1;
        } else if (pad_record_table[0]->pressed & 0x100) {
            if (!item_ok(menu->mode_05, menu->slots_10, menu->cursor_07)) {
                sound_effect_play(0xF, 1, 3);
            } else {
                ((void (*)(s32, s32, s32, s8 *, s32))ship_item_record_placement)(menu->column_02, menu->selected_08, menu->mode_05, menu->slots_10,
                            menu->cursor_07);
                ship_rank_panel_set_selection(-1);
                ship_grid_panel_set_byte_02(1);
                ship_command_menu_item_set_active(menu, 0);
                sound_effect_play(0xF, 1, 2);
                menu->state_01 = 6;
            }
        }
        break;
    case 6:
        ship_battle_list_set_hidden(1);
        ship_command_menu_item_set_active(menu, 0);
        result = 2;
        break;
    }
    return result;
}

/* --- 0x8013F624: command-page enter handler 1 --- */

/*
 * Kind-1 init callback (ship_command_page_handlers[1]): clears the entry's byte 1.
 * The caller (ship_command_entry_menu) ignores the returned 2; ship_command_page_enter_0 is identical.
 */
/*
 * ship_command_page_enter_1: command-page enter handler 1.
 *
 * Game: entry 1 of ship_command_page_handlers: clears byte +1 and returns 2.
 * In: the page.
 * Out: 2.
 * Side effects: writes the page.
 * Confirmed: read from the decompiled source; not traced in a run
 */
s32 ship_command_page_enter_1(ShipCommandPageEnter4Unk *page) {
    page->value = 0;

    return 2;
}

/* --- 0x8013F634: record a kind-0 command --- */

/* Places a kind-0 entry with value/extra/last -1 through ship_command_record_placement. */
/*
 * ship_command_record_kind0: record a kind-0 command.
 *
 * Game: calls ship_command_record_placement(row, column, 0, -1, -1, -1).
 * In: row, column.
 * Out: none.
 * Side effects: writes the window.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_command_record_kind0(int row, int column) {
    ship_command_record_placement(row, column, 0, -1, -1, -1);
}

/* --- 0x8013F664: command-page update handler 0 --- */

/*
 * Kind-0 update callback (ship_command_update_handlers[0]): maps the entry's byte 1
 * to a step result: 1 -> 2, 0 -> 1, anything else -> 0.
 */
/*
 * ship_command_page_update_0: command-page update handler 0.
 *
 * Game: returns 2 when the page's byte +1 is 1, 1 when it is 0, else 0.
 * In: the page.
 * Out: 0, 1 or 2.
 * Side effects: none.
 * Confirmed: read from the decompiled source; not traced in a run
 */
s32 ship_command_page_update_0(ShipCommandPageUpdate0Unk *page) {
    s32 value = page->value;
    s32 result = 0;

    /* 1 -> 2, 0 -> 1, otherwise 0 */
    if (value != 1) {
        if (value < 1) {
            if (value >= 0) {
                result = 1;
            }
        }
    } else {
        result = 2;
    }

    return result;
}

/* --- 0x8013F694: command-page enter handler 0 --- */

/*
 * Kind-0 init callback (ship_command_page_handlers[0]): clears the entry's byte 1.
 * Same body as ship_command_page_enter_1; the returned 2 is ignored by the caller.
 */
/*
 * ship_command_page_enter_0: command-page enter handler 0.
 *
 * Game: entry 0 of ship_command_page_handlers: clears byte +1 and returns 2.
 * In: the page.
 * Out: 2.
 * Side effects: writes the page.
 * Confirmed: read from the decompiled source; not traced in a run
 */
s32 ship_command_page_enter_0(ShipCommandPageEnter4Unk *page) {
    page->value = 0;

    return 2;
}

/* --- 0x8013F6A4: clear one command slot --- */

/*
 * Clears slot record -4..3 of the 5-byte table at ship_command_window + 0x14
 * to all -1. Also the slot-type callback in ship_command_type_callbacks (all but entry 4).
 */
/*
 * ship_command_slot_clear: clear one command slot.
 *
 * Game: sets the five bytes of slot -4 to 3 to -1. The command window is the table of 5-byte
 *   entries (kind, row, value, extra, last) at ship_command_window +0x14, slots -4 to 3.
 * In: the slot.
 * Out: none.
 * Side effects: writes the window.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_command_slot_clear(s32 slot) {
    s32 offset;
    s32 value;

    if (slot < -4) {
        return;
    }

    if (slot >= 4) {
        return;
    }

    offset = slot * 5;
    value = -1;
    ((s8 *)&ship_command_window)[offset + 0x14] = value;
    ((s8 *)&ship_command_window)[offset + 0x15] = value;
    ((s8 *)&ship_command_window)[offset + 0x16] = value;
    ((s8 *)&ship_command_window)[offset + 0x17] = value;
    ((s8 *)&ship_command_window)[offset + 0x18] = value;
}

/* --- 0x8013F6E0: apply a column's command, then reset and replay the column --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
static inline int count_columns(void) {
 int count=0;s8 *table=ship_party_record();
 if(table)for(count=0;count<4;count++)if(table[count]<0)break;
 return count;
}
static inline int find_column(int column,int count) {
 int index=count;
 if(count>0 && count<=4)for(index=0;index<count;index++)if(((s8 *)&ship_command_window)[index*5+0x15]==column)break;
 return index;
}
static inline void reset_column(u8 *state) {
 Command command;int rows;int slot;int column;int row;rows=count_columns()*2;column=*(s8 *)(state+2);
  for(row=0;row<rows;row++)for(slot=0;slot<4;slot++) {
   command.row=row;command.column=column;command.slot=slot;
   command.value=command.row_value=-1;
   ship_choice_grid_set_slot_and_row(&command);
  }
 }
/*
 * ship_command_column_apply_and_replay: apply a column's command, then reset and replay the column.
 *
 * Game: called by the countdown step ship_command_column_countdown_step.
 * In: the state.
 * Out: none.
 * Side effects: writes the window.
 * Confirmed: the decompiled source, which titles it so; not traced in a run
 */
void ship_command_column_apply_and_replay(u8 *state) {
 int count=count_columns();
 int index=find_column(*(s8 *)(state+2),count);
 if(index<count) {
  int type=((s8 *)&ship_command_window)[index*5+0x14];
  if(type>=0 && type<8) {void (*callback)(int)=ship_command_type_callbacks[type];if(callback)callback(index);}
  if(state) {
   *(s16 *)(state+0x16)+=((s16 *)(state+0x18))[*(s8 *)(state+2)];
   ((s16 *)(state+0x18))[*(s8 *)(state+2)]=0;
   ship_status_gauge_set_target(*(s16 *)(state+0x16));
  }
 }
 reset_column(state);
 ship_command_window_clear_empty_cells();
 ship_command_column_replay(*(s8 *)(state+2),count);
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x8013F8F8: work out which of the eight commands are available --- */

static inline s32 first_available(s32 row) {
    s32 found = 0;
    if ((*(u32 *)(((u8 *)&event_flag_bits) + 0xFC) & 0x80000000U) == 0 &&
        row >= 0 && row < 4) {
        s8 *party = ship_party_record();
        if (party[row] == 0) found = 1;
    }
    return found;
}
static inline s32 ship_command_availability_mask_find_target(s32 row, s32 count) {
    s32 index = 0;
    s32 result;
    while (index >= 0 && index < count && !ship_command_row_available(index,row,3,0,count)) index++;
    result = index > -1 ? index : -1;
    result = result < count ? result : count;
    if (result < 0 || result >= count) result = -1;
    return result;
}
static inline s32 target_available(s32 row) {
    s32 found = 0;
    s32 count = party_count();
    if (ship_command_availability_mask_find_target(row,count) >= 0) found = 1;
    return found;
}
static inline s32 valid_selection(s32 selection) {
    s32 found = 0;
    if (selection >= 0) found = 1;
    return found;
}
static inline s8 *row_record(s32 row) {
    s8 *record = 0;
    if (row >= 0 && row < 4) record = ship_party_record() + row * 0x1C + 0x1C6;
    return record;
}
static inline s32 has_skill(s32 row) {
    u8 indices[6];
    s32 found = 0;
    s8 *record = row_record(row);
    s32 kind;
    if (record != 0) {
        for (kind = 0; kind < 6; kind++) {
            if (ship_skill_collect_learned_sorted(indices,record,kind) > 0) {
                found = 1;
                break;
            }
        }
    }
    return found;
}
static inline s32 row_resource(s32 row) {
    s32 value = 0;
    s8 *record = row_record(row);
    if (record != 0) value = record[0xE];
    return value;
}
/*
 * ship_command_availability_mask: work out which of the eight commands are available.
 *
 * Game: starts from all eight bits and clears those whose conditions fail, as the decompiled source.
 * In: as the decompiled source.
 * Out: the mask.
 * Side effects: none.
 * Confirmed: the decompiled source, which titles it so; not traced in a run
 */
void ship_command_availability_mask(s32 row, s32 selection) {
    u32 mask = 0xFF;
    if (!first_available(row)) mask &= ~1U;
    if (!target_available(row)) {
        mask &= ~0xFEU;
    } else {
        if (!ship_slots_either_positive()) mask &= ~2U;
        if (!valid_selection(selection)) mask &= ~4U;
        if (!has_skill(row) || row_resource(row) < 1) mask &= ~0x10U;
        if (!ship_value_meets_threshold(selection)) mask &= ~0x40U;
    }
    ship_command_wheel_set_mask((s8)mask);
}

/* --- 0x8013FB48: replay a column's pending commands --- */

/* One 5-byte entry of the command window: eight slots centred on logical index 4. */

/* Mode byte of party member `value` (4 when the member is invalid). */
static inline int selected_mode(int value) {
    int valid;
    int mode;
    s8 *state;

    state = (s8 *)(ship_party_record() + 0x238);
    mode = 4;
    valid = 0;
    if (state != 0 && value >= 0 && value < 5 && state[value * 0x22 + 0x74] >= 0) {
        valid = 1;
    }
    if (valid) {
        mode = state[value * 0x22 + 0x74];
    }
    return mode;
}

static inline void replay_command(int column, int mode, int limit) {
    int command_value;
    int row;
    ShipChoiceGridSetSlotAndRowCommand second;
    ShipChoiceGridSetSlotAndRowCommand first;

    switch (mode) {
    case 1:
        if (limit >= 0) {
            switch (limit) {
            case 0: command_value = 0x16; break;
            case 1: command_value = 0x17; break;
            case 2: command_value = 0x18; break;
            default: command_value = 0x16; break;
            }
            first.row = 0;
            first.column = column;
            first.slot = 2;
            first.row_value = 2;
            first.value = command_value;
            ship_choice_grid_set_slot_and_row(&first);
            for (row = 1; row <= limit; row++) {
                ship_choice_grid_set_cell_value((s8)row, (s8)column, 2);
            }
        }
        break;
    case 2:
        if (limit >= 0) {
            second.row = limit;
            second.column = column;
            second.slot = 2;
            second.row_value = 2;
            second.value = 0xC;
            ship_choice_grid_set_slot_and_row(&second);
        }
        break;
    }
}

/*
 * ship_command_column_replay: replay a column's pending commands.
 *
 * Game: walks the count slots of the column and re-issues each member's command cells.
 * In: column, count.
 * Out: none.
 * Side effects: writes the cells.
 * Confirmed: the decompiled source, which titles it so; not traced in a run
 */
void ship_command_column_replay(int column, int count) {
    int i;
    int value;
    int mode;
    int limit;

    for (i = -count; i < 0; i++) {
        if (ship_command_window[i + 4].row == 4 && column == ship_command_window[i + 4].column) {
            value = ship_command_window[i + 4].slot;
            mode = selected_mode(value);
            limit = ship_command_window[i + 4].row_value;
            replay_command(column, mode, limit);
        }
    }
}

/* --- 0x8013FCF0: report which level rules a row's kind-4 commands satisfy --- */

static inline s32 ship_command_row_level_rules_level(s32 slot)
{
    s32 found;
    s32 level;
    s8 *stats;

    stats = (s8 *)(ship_party_record() + 0x238);
    level = 4;
    found = 0;
    if (stats != 0 && slot >= 0 && slot < 5 && stats[slot * 0x22 + 0x74] >= 0) {
        found = 1;
    }
    if (found != 0) {
        level = stats[slot * 0x22 + 0x74];
    }
    return level;
}

/*
 * ship_command_row_level_rules: report which level rules a row's kind-4 commands satisfy.
 *
 * Game: walks the entries from -count to min(target, count). The command window is the table of
 *   5-byte entries (kind, row, value, extra, last) at ship_command_window +0x14, slots -4 to 3.
 * In: as the decompiled source.
 * Out: the rule bits.
 * Side effects: none.
 * Confirmed: read from the decompiled source; not traced in a run
 */
s32 ship_command_row_level_rules(s32 target, s32 row, s32 count)
{
    s32 limit;
    s8 *record;
    s32 result = 0;
    s32 i;

    limit = target;
    if (target > count) {
        limit = count;
    }
    i = -count;
    record = ((s8 *)&ship_command_window) + i * 5;
    for (; i < limit; record += 5, i++) {
        if (record[0x14] == 4 && row == record[0x15]) {
            s32 slot;
            s32 level;
            s32 value;

            slot = record[0x16];
            level = ship_command_row_level_rules_level(slot);
            value = record[0x18];
            switch (level) {
            case 1:
                if (target <= value) {
                    result |= 4;
                }
                break;
            case 2:
                if (target == value) {
                    result |= 8;
                }
                break;
            }
        }
    }
    return result;
}

/* --- 0x8013FE10: classify a cell for a requested mode --- */

/*
 * ship_command_cell_flags: classify a cell for a requested mode.
 *
 * Game: 1 for an active record of the mode, 2 for another active record, 0x10 beyond the party.
 * In: as the decompiled source.
 * Out: the flags.
 * Side effects: none.
 * Confirmed: read from the decompiled source; not traced in a run
 */
s32 ship_command_cell_flags(s32 index, s32 mode)
{
    s32 count = 0;
    s32 result = 0;
    s8 *table;

    table = ship_party_record();
    if (table != 0) {
        count = 0;
        if (table[0] >= 0) {
            count = 1;
            if (table[1] >= 0) {
                count = 2;
                if (table[2] >= 0) {
                    count = 3;
                    if (table[3] >= 0) {
                        count = 4;
                    }
                }
            }
        }
    }

    if (index >= 0 && index < count &&
        ((s8 *)&ship_command_window)[index * 5 + 0x14] != -1 &&
        ((s8 *)&ship_command_window)[index * 5 + 0x15] == mode) {
        result = 1;
    } else {
        if (index >= 0 && index < count) {
            if (((s8 *)&ship_command_window)[index * 5 + 0x14] != -1) {
                result = 2;
                goto call_flags;
            }
        }

        if (index < count) {
            goto call_flags;
        }
        result = 0x10;

call_flags:
        {
            result |= ship_command_row_level_rules(index, mode, count);
        }
    }
    return result;
}

/* --- 0x8013FF50: clamp a command's target range and redraw the rows --- */

static inline s32 ship_command_clamp_target_range_party_count(void)
{
    s32 count = 0;
    s8 *party = (s8 *)ship_party_record();

    if (party != 0) {
        for (count = 0; count < 4; count++) {
            if (party[count] < 0) {
                break;
            }
        }
    }
    return count;
}

static inline s32 ship_command_clamp_target_range_member_level(s32 slot)
{
    s32 found;
    s32 level;
    s8 *stats;

    stats = (s8 *)(ship_party_record() + 0x238);
    level = 4;
    found = 0;
    if (stats != 0 && slot >= 0 && slot < 5 && stats[slot * 0x22 + 0x74] >= 0) {
        found = 1;
    }
    if (found != 0) {
        level = stats[slot * 0x22 + 0x74];
    }
    return level;
}

/*
 * ship_command_clamp_target_range: clamp a command's target range and redraw the rows.
 *
 * Game: end is party count * 2 - 1, then bounded by the member's level rules.
 * In: as the decompiled source.
 * Out: as the decompiled source.
 * Side effects: writes the cells.
 * Confirmed: the decompiled source, which titles it so; not traced in a run
 */
void ship_command_clamp_target_range(s32 slot, s32 start, s32 column, s32 budget)
{
    s32 end;
    s32 allowance;
    s8 *record;
    s32 count;
    s32 result;
    s32 limit;
    s32 sum;
    s32 last;

    count = ship_command_clamp_target_range_party_count();
    end = count * 2 - 1;
    switch (ship_command_clamp_target_range_member_level(slot)) {
    case 1:
        end = ship_command_bound_selection(slot, start, end, 0, budget);
        break;
    case 2: {
        s8 *stats;
        s32 found;

        stats = (s8 *)(ship_party_record() + 0x238);
        allowance = -1;
        found = 0;
        if (stats != 0 && slot >= 0 && slot < 5 && stats[slot * 0x22 + 0x74] >= 0) {
            found = 1;
        }
        if (found != 0) {
            allowance = stats[slot * 0x22 + 0x7E];
        }
        count = ship_command_clamp_target_range_party_count();
        limit = count * 2;
        if (start + 1 < 0 || allowance - 1 < 0 || limit <= 0) {
            result = end;
        } else {
            result = limit - 1;
            if (allowance + start < result) {
                result = allowance + start;
            }
            sum = end > 0 ? end : 0;
            if (sum < result) {
                result = sum;
            }
            if (result < start + 1 || result >= limit) {
                result = end;
            }
        }
        end = result;
        break;
    }
    }

    count = ship_command_clamp_target_range_party_count();
    last = end;
    if (end > count - 1) {
        last = count - 1;
    }
    start++;
    record = ((s8 *)&ship_command_window) + start * 5;
    for (; start <= last; record += 5, start++) {
        if (record[0x14] != -1 && column != record[0x15]) {
            ship_choice_grid_set_slot((s8)start, (s8)column, 0x11);
        }
    }
    for (; start <= end; start++) {
        ship_choice_grid_set_slot((s8)start, (s8)column, 0x11);
    }
}

/* --- 0x80140264: clear the empty cells of the party columns --- */

static inline s32 ship_command_window_clear_empty_cells_party_size(void) { return party_count(); }
static inline s32 party_columns(void) { return party_count() * 2; }
static inline void ship_command_window_clear_empty_cells_clear_column(s32 column, s32 rows)
{
    s32 row;
    s32 empty;
    s32 value;
    for (row = 0; row <= rows; row++) {
        value = ship_command_cell_flags(column, row);
        empty = 0;
        if ((value & 3) == 0) empty = 1;
        if (empty != 0) ship_choice_grid_set_slot(column, row, -1);
    }
}
static inline void clear_empty_columns(void)
{
    s32 rows;
    s32 column;
    s32 count;
    s32 columns;
    count = ship_command_window_clear_empty_cells_party_size();
    columns = party_columns();
    rows = party_count() - 1;
    for (column = 0; column < count; column++) {
        if (((s8 *)&ship_command_window)[column * 5 + 0x14] == -1) ship_command_window_clear_empty_cells_clear_column(column, rows);
    }
    for (; column < columns; column++) ship_command_window_clear_empty_cells_clear_column(column, rows);
    ship_command_window_mark_target_cells();
}
/*
 * ship_command_window_clear_empty_cells: clear the empty cells of the party columns.
 *
 * Game: for each party column clears the cells without a command.
 * In: none.
 * Out: none.
 * Side effects: writes the cells.
 * Confirmed: the decompiled source, which titles it so; not traced in a run
 */
void ship_command_window_clear_empty_cells(void) { clear_empty_columns(); }

/* --- 0x80140460: mark the selectable and blocked target cells --- */

static inline s32 ship_command_window_mark_target_cells_party_count(void)
{
    s32 count = 0;
    s8 *party = ship_party_record();

    if (party != 0) {
        for (count = 0; count < 4; count++) {
            if (party[count] < 0) {
                break;
            }
        }
    }
    return count;
}

static inline s32 ship_command_window_mark_target_cells_party_size(void) { return ship_command_window_mark_target_cells_party_count(); }
static inline s32 ship_command_window_mark_target_cells_party_columns(void) { return ship_command_window_mark_target_cells_party_count() * 2; }

static inline s32 is_listed(s32 flags)
{
    s32 result = 0;

    if (flags & 0x12) {
        result = 1;
    }
    return result;
}

static inline s32 is_open(s32 flags)
{
    s32 result = 0;

    if ((flags & 0xC) == 0) {
        result = 1;
    }
    return result;
}

static inline s32 is_selectable(s32 flags)
{
    s32 result = 0;

    if (is_listed(flags) && is_open(flags)) {
        result = 1;
    }
    return result;
}

static inline s32 is_blocked(s32 flags)
{
    s32 result = 0;

    if (is_listed(flags) && !is_open(flags)) {
        result = 1;
    }
    return result;
}

static inline void mark_slot(s32 row, s32 column)
{
    s32 flags = ship_command_cell_flags(row, column);

    if (is_selectable(flags)) {
        ship_choice_grid_set_slot(row, column, 0x10);
    } else if (is_blocked(flags)) {
        ship_choice_grid_set_slot(row, column, 0x11);
    }
}

static inline void ship_command_window_mark_target_cells_mark_row(s32 row, s32 last)
{
    s32 column;

    for (column = 0; column <= last; column++) {
        mark_slot(row, column);
    }
}

/*
 * ship_command_window_mark_target_cells: mark the selectable and blocked target cells.
 *
 * Game: for every row with a command and the rest up to party count * 2 sets each cell's flags
 *   from ship_command_cell_flags.
 * In: none.
 * Out: none.
 * Side effects: writes the cells.
 * Confirmed: the decompiled source, which titles it so; not traced in a run
 */
void ship_command_window_mark_target_cells(void)
{
    s32 count;
    s32 last;
    s32 row;
    s32 limit;

    count = ship_command_window_mark_target_cells_party_size();
    limit = ship_command_window_mark_target_cells_party_columns();
    last = ship_command_window_mark_target_cells_party_count() - 1;
    for (row = 0; row < count; row++) {
        if (((s8 *)&ship_command_window)[row * 5 + 0x14] == -1) {
            continue;
        }
        ship_command_window_mark_target_cells_mark_row(row, last);
    }
    for (; row < limit; row++) {
        ship_command_window_mark_target_cells_mark_row(row, last);
    }
}

/* --- 0x80140750: initialise the command window --- */

/*
 * ship_command_window_init: initialise the command window.
 *
 * Game: records the row count, writes -1 across the grid, clears empty cells and replays each
 *   column.
 * In: as the decompiled source.
 * Out: none.
 * Side effects: writes the window.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_command_window_init(s32 column_count, s32 row_count)
{
    ShipChoiceGridSetSlotAndRowCommand command;
    s32 column, index, slot, row;

    ship_grid_panel_set_mode((s8)row_count);
    for (row = 0; row < row_count; row++) {
        for (column = 0; column < column_count; column++) {
            for (slot = 0; slot < 4; slot++) {
                command.row = (s8)column;
                command.column = (s8)row;
                command.slot = (s8)slot;
                command.row_value = -1;
                command.value = -1;
                ship_choice_grid_set_slot_and_row(&command);
            }
        }
    }
    ship_command_window_clear_empty_cells();
    for (index = 0; index < row_count; index++) {
        ship_command_column_replay(index, column_count);
    }
}

/* --- 0x80140800: open the menu at the first free slot --- */

/*
 * ship_command_menu_open_at_first_free: open the menu at the first free slot.
 *
 * Game: puts the cursor on the first free slot (row twice its index), refreshes the current record
 *   and runs the four column setups.
 * In: as the decompiled source.
 * Out: none.
 * Side effects: writes the menu.
 * Confirmed: the decompiled source, which titles it so; not traced in a run
 */
void ship_command_menu_open_at_first_free(s32 kind)
{
    u8 buffer[8];
    s32 row;
    s32 free_slot;
    u8 *slots;
    s32 slot;
    u8 *state;

    state = ship_party_record();
    slot = 0;
    slots = ship_party_record();
    if (slots != 0) {
        for (slot = 0; slot < 4; slot++) {
            if ((s8)slots[slot] < 0) {
                break;
            }
        }
    }
    row = slot * 2;
    free_slot = 0;
    slots = ship_party_record();
    if (slots != 0) {
        for (free_slot = 0; free_slot < 4; free_slot++) {
            if ((s8)slots[free_slot] < 0) {
                break;
            }
        }
    }
    ship_command_window_init(row, free_slot);
    if (state != 0) {
        ((void (*)(u8 *, u8 *))ship_party_selection_copy)(buffer, state);
        ship_choice_grid_copy_kinds(buffer);
    }
    ship_grid_panel_set_selected_choice(kind);
    ship_grid_panel_set_byte_03(kind);
    ship_grid_panel_set_byte_02(1);
    ship_choice_grid_show_or_hide(0);
}

/* --- 0x8014093C: decode up to eight type and value records --- */

/*
 * ship_command_records_decode: decode up to eight type and value records.
 *
 * Game: copies each value and maps type 2 to mode 2 or 3 by the party record.
 * In: as the decompiled source.
 * Out: as the decompiled source.
 * Side effects: writes the outputs.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_command_records_decode(void *records, s32 count, u32 *kinds_out, u32 *values_out)
{
    s32 enabled;
    ShipCommandRecordsDecodeRecord *record;
    u32 *out0;
    u32 *out1;
    s32 index;
    s32 type;
    s32 value;
    u8 *state;

    if (records == 0) {
        return;
    }
    if (kinds_out == 0) {
        return;
    }
    if (values_out == 0) {
        return;
    }
    if (count <= 0) {
        return;
    }
    if (count > 8) {
        return;
    }

    record = (ShipCommandRecordsDecodeRecord *)records;
    out0 = kinds_out;
    out1 = values_out;
    index = 0;
    while (index < count) {
        type = record->type;
        if (type == 2) {
            enabled = 0;
            state = ship_party_record() + 0x238;
            if (state != 0 && ((s8 *)state)[0x11] >= 2) {
                enabled = 1;
            }
            if (enabled != 0) {
                *out0 = 3;
            } else {
                *out0 = 2;
            }
        } else {
            *out0 = type;
        }
        value = record->value;
        record++;
        out0++;
        index++;
        *out1 = value;
        out1++;
    }
}

/* --- 0x80140A14: open a party column's menu page --- */

/*
 * Departure from the decomp: the stats
 * record (party record +0x238) is passed to ship_menu_panel_set_stats_record as a pointer, which stores its
 * guest address in the menu panel's payload; the decomp cast it to s32, truncating the
 * host pointer.
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * Configures the shared menu widgets from the menu record and the party record, then
 * fills the column's item slots (decomp behaviour otherwise unchanged).
 */

/* Caller-side view: the party stats bytes read below are signed. */
/* Caller-side views: retail sign-extends these flag arguments (accepted callees take int). */

static inline int valid_flag(int index) {
    int valid;

    valid = 0;
    if (index >= 0 && index < 22) {
        valid = 1;
    }
    return valid;
}

static inline int flag_enabled(int index) {
    int result;
    s8 *stats;

    result = 0;
    stats = ship_party_record() + 0x238;
    if (stats != 0 && valid_flag(index)) {
        result = (*(u32 *)(stats + 0x58) & (1u << index)) != 0;
    }
    return result;
}

static inline int count_flags(void) {
    int count;
    int i;

    count = 0;
    for (i = 0; i < 22; i++) {
        if (flag_enabled(i)) {
            count++;
        }
    }
    return count;
}

static inline int has_flags(void) {
    int result;
    s8 *stats;

    result = 0;
    stats = ship_party_record() + 0x238;
    if (stats != 0 && stats[0x11] >= 2) {
        if (count_flags() > 0) {
            result = 1;
        }
    }
    return result;
}

static inline int valid_special(s8 *stats) {
    int valid;

    valid = 0;
    if (stats != 0 && stats[0xFC] >= 0) {
        valid = 1;
    }
    return valid;
}

static inline int special_kind(void) {
    int kind;
    s8 *stats;

    stats = ship_party_record() + 0x238;
    kind = 4;
    if (valid_special(stats)) {
        kind = stats[0xFC];
    }
    return kind;
}

static inline int is_special(void) {
    int result;

    result = 0;
    if (valid_special(ship_party_record() + 0x238)) {
        if (special_kind() == 3) {
            result = 1;
        }
    }
    return result;
}

static inline int members_ready(int ok) {
    s8 *stats;

    stats = ship_party_record() + 0x238;
    if (stats != 0 && stats[0x11] >= 2) {
        ok = 1;
    }
    return ok;
}

static inline int multiple_members(void) {
    int result;

    result = 0;
    if (members_ready(result)) {
        result = 1;
    }
    return result;
}

static inline void fill_items(ShipPartyColumnOpenPageItems *items)
{
    if (items != 0) {
        items->first = -1;
        items->second = -1;
        items->third = -1;
        if (ship_status_counter_positive(0, 0, 3) != 0) {
            items->first = 0;
        }
        if (ship_status_counter_positive(0, 0, 8) != 0) {
            items->first = 1;
        }
        if (ship_status_counter_positive(0, 0, 2) != 0) {
            items->second = 2;
        }
        if (ship_status_counter_positive(0, 0, 0xC) != 0) {
            items->third = 3;
        }
    }
}

void ship_party_column_open_page(ShipPartyColumnOpenPageMenu *menu)
{
    s8 *state;
    s32 column;
    s32 sound;
    s32 offset;
    ShipPartyColumnOpenPageItems items;

    state = (s8 *)ship_party_record();
    column = menu->column_02;
    sound = menu->sound_16;
    ship_status_gauge_set_maximum(*(s16 *)(state + 6));
    ship_status_gauge_set_current(sound);
    ship_status_gauge_set_target(sound);
    ship_status_hud_set_state(1);
    ship_status_hud_set_hide(0);
    ship_command_wheel_set_mode(0);
    ship_command_wheel_reset();
    ship_command_wheel_set_entry7_enable(has_flags());

    ship_command_wheel_set_entry6_enable(is_special());
    ship_command_wheel_set_entry6_variant(multiple_members());
    ship_command_availability_mask(column, sound);
    ship_command_wheel_set_hidden(0);
    ship_battle_list_set_hidden(1);
    ship_name_caption_set_hidden(1);
    ship_command_menu_open_at_first_free(column);
    offset = column * 0x1C;
    ship_menu_panel_set_byte_02(state[offset + 0x1D1]);
    ship_menu_panel_set_byte_04(state[offset + 0x1D2]);
    ship_menu_panel_set_word2(state[offset + 0x1D4]);
    ship_menu_panel_set_word3(state[offset + 0x1D3]);
    ship_menu_panel_set_word4(*(s32 *)(state + 0x250));
    ship_menu_panel_set_word5(*(s32 *)(state + 0x24C));
    ship_menu_panel_set_stats_record(state + 0x238);
    fill_items(&items);
    ship_menu_panel_store_item_codes(&items);
    ship_menu_panel_set_step(0x11);
    ship_menu_panel_set_hidden(0);
}

/* --- 0x80140D04: test whether party member 4 can use its second kind --- */

static inline s32 has_level(s32 member, s32 level) {
    s32 result = 0;
    if (valid_member(ship_party_record() + 0x238, member) && member_level(member) == level)
        result = 1;
    return result;
}
static inline s32 can_select(s32 member) {
    s32 result = 0;
    if (valid_member(ship_party_record() + 0x238, member) && !already_used(member)) result = 1;
    return result;
}
static inline s32 any_second_kind(s32 count) {
    s32 i;
    s32 found = 0;
    for (i = 0; i < count; i++) {
        if (is_second_kind(i)) {
            found = 1;
            break;
        }
    }
    return found;
}
/*
 * ship_member4_second_kind_available: test whether party member 4 can use its second kind.
 *
 * Game: true when member 4 is at level 3, can still be selected and a party slot holds a kind-2
 *   entry.
 * In: none.
 * Out: 1 or 0.
 * Side effects: none.
 * Confirmed: the decompiled source, which titles it so; not traced in a run
 */
s32 ship_member4_second_kind_available(void) {
    s32 result = 0;
    s32 count = party_count();
    if (has_level(4, 3) && can_select(4) && any_second_kind(count)) result = 1;
    return result;
}

/* --- 0x80140FBC: test a value against the active state's threshold --- */

/*
 * ship_value_meets_threshold: test a value against the active state's threshold.
 *
 * Game: the threshold defaults to 100 or comes from two control bytes.
 * In: the value.
 * Out: 1 or 0.
 * Side effects: none.
 * Confirmed: read from the decompiled source; not traced in a run
 */
s32 ship_value_meets_threshold(s32 value) {
    s32 success;
    s32 threshold;
    s32 result = 0;
    u8 *state;
    s8 *control;
    s32 enabled;

    if (ship_member4_second_kind_available() != 0) {
        success = 0;
        threshold = 0x64;
        state = ship_party_record();
        control = (s8 *)(state + 0x238);
        enabled = 0;
        if (control != 0 && control[0xFC] >= 0) {
            enabled = 1;
        }
        if (enabled != 0) {
            threshold = 0x64;
            control = (s8 *)(state + 0x320);
            if (control != 0) {
                threshold = control[0x1F] + control[0x20];
            }
        }
        if (value >= threshold) {
            success = 1;
        }
        if (success != 0) {
            result = 1;
        }
    }

    return result;
}

/* --- 0x80141078: test whether either of two slots has a positive status --- */

/*
 * ship_slots_either_positive: test whether either of two slots has a positive status.
 *
 * Game: tests them in order.
 * In: two indices.
 * Out: 1 or 0.
 * Side effects: none.
 * Confirmed: read from the decompiled source; not traced in a run
 */
int ship_slots_either_positive(void) {
    int result = 0;
    int index;

    for (index = 0; index < 2; index++) {
        if (ship_item_count_usable(index) > 0) {
            result = 1;
            break;
        }
    }

    return result;
}

/* --- 0x801410D4: clamp a move of the command list's cursor --- */

/* Caller-side view: the party stats bytes read below are signed. */

/* Highest selectable row: 7 with any unlocked flag, 6 for special kind 3, else 5. */
static inline int maximum_selection(void) {
    if (has_flags()) {
        return 7;
    }
    if (is_special()) {
        return 6;
    }
    return 5;
}

/* Moves a list cursor: step is clamped to -1..1, the row to 0..maximum; at row 6 (the
 * optional flag row) the step is applied once more unless the special kind is 3. */
/*
 * ship_command_list_clamp_cursor: clamp a move of the command list's cursor.
 *
 * Game: the last row is 7, 6 or less by the party's unlocked flags.
 * In: as the decompiled source.
 * Out: the new row.
 * Side effects: none.
 * Confirmed: read from the decompiled source; not traced in a run
 */
s32 ship_command_list_clamp_cursor(s32 count, s32 step)
{
    s32 limit;
    s32 clamped;

    limit = maximum_selection();
    clamped = step > -1 ? step : -1;
    step = clamped < 1 ? clamped : 1;
    clamped = count > 0 ? count : 0;
    count = clamped < limit ? clamped : limit;
    if (step != 0 && count == 6 && !is_special()) {
        count += step;
    }
    clamped = count > 0 ? count : 0;
    return clamped < limit ? clamped : limit;
}

/* --- 0x80141314: list cursor step from the active pad's d-pad word (+0x0C) --- */

/*
 * List cursor step from the active pad's d-pad word (+0x0C): up -1 /
 * down +1, falling back to left -1 / right +1; clamped by ship_command_list_clamp_cursor.
 */
s32 ship_list_cursor_step(s32 value) {
    ShipCommandMenuSpecialMoveInput *inputs;
    s32 direction;
    u32 flags;

    inputs = pad_inputs;
    direction = 0;
    flags = inputs[active_pad_index].directionFlags;
    /* up */
    if ((flags & 8) != 0) {
        direction = -1;
    }
    /* down */
    if ((flags & 4) != 0) {
        direction++;
    }
    if (direction == 0) {
        direction = 0;
        /* left */
        if ((flags & 1) != 0) {
            direction = -1;
        }
        /* right */
        if ((flags & 2) != 0) {
            direction++;
        }
    }
    return ship_command_list_clamp_cursor(value + direction, direction);
}

/* --- 0x80141390: step the command list's cursor --- */

/* Caller-side view: the party stats bytes read below are signed. */

/* Highest selectable row: 7 with any unlocked flag, 6 for special kind 3, else 5. */

/*
 * ship_command_list_cursor_step: step the command list's cursor.
 *
 * Game: moves, scrolls on a change, stops at the ends and reports cancel or confirm.
 * In: as the decompiled source.
 * Out: as the decompiled source.
 * Side effects: writes the list state.
 * Confirmed: read from the decompiled source; not traced in a run
 */
int ship_command_list_cursor_step(ShipCommandListCursorStepState *state) {
    int result;

    result = 9;
    if (skies_battle_buttons()) {
        /* skies: a command's own button is the wheel turned to it, any number of places, and A. */
        int command = skies_battle_buttons_ship_command(ship_command_wheel_is_in_mode() == 0, &pad_record_table[0]->pressed,
                                                        &pad_inputs[active_pad_index].directionFlags);

        skies_battle_buttons_extras(state->member_02 > 0, 0);
        if (command >= 0) {
            const int gear = skies_battle_buttons_ship_gear(command);
            if (gear == 0) {
                return 9; /* no special cannon, or no crew command, yet */
            }
            /* Short of spirit, the special cannon's refusal below says so; with no round for it, it only buzzes. */
            if (gear == 1 && (command != 6 || ship_member4_second_kind_available() == 0)) {
                sound_effect_play(15, 1, 3);
                return 9;
            }
            if (command != state->selection_03) {
                ship_command_wheel_set_rotation_step((s8)(state->selection_03 - command));
                ship_command_wheel_set_mode_second(3);
                state->selection_03 = command;
                state->moving_0B = 1;
            }
            return command;
        }
    }
    if (ship_command_wheel_is_in_mode() == 0) {
        int previous;

        previous = state->selection_03;
        state->selection_03 = ship_list_cursor_step(previous);
        if (state->selection_03 != previous) {
            ship_command_wheel_set_rotation_step((s8)(previous - state->selection_03));
            ship_command_wheel_set_mode_second(3);
            state->moving_0B = 1;
            sound_effect_play(15, 1, 15);
        } else {
            int maximum;

            maximum = maximum_selection();
            if (state->moving_0B == 1 &&
                (state->selection_03 == 0 || maximum == state->selection_03 ||
                 (pad_record_table[0]->held & 15) == 0)) {
                ((void (*)(int))ship_command_wheel_set_mode)(1);
                state->moving_0B = 0;
            }
            if (pad_record_table[0]->pressed & 0x200) {
                result = 8;
            } else if (pad_record_table[0]->pressed & 0x100) {
                result = state->selection_03;
            }
        }
    }
    return result;
}

/* --- 0x801415C4: count a column state down and replay --- */

/*
 * ship_command_column_countdown_step: count a column state down and replay.
 *
 * Game: while the byte at +2 is positive calls ship_command_column_apply_and_replay and sends the follow-up event.
 * In: the state.
 * Out: none.
 * Side effects: writes the state.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_command_column_countdown_step(ShipCommandColumnCountdownStepState *state) {
    if (state != 0 && state->count_02 > 0) {
        state->count_02--;
        ship_command_column_apply_and_replay(state);
        sound_effect_play(15, 1, 7);
    }
}

/* --- 0x80141610: command entry menu: each member enters a command for the coming rounds --- */

/*
 * Departure from the decomp (its audited nonmatching source, port/nonmatching): the stats record
 * (party record +0x238) is passed to ship_menu_panel_set_stats_record as a pointer, which stores its guest
 * address in the menu panel's payload; the port source cast it to s32, truncating the
 * host pointer. ship_status_gauge_set_mode is declared with its parameter (int mode), which the port
 * source left unprototyped.
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * The menu state ship_battle_menu keeps its retail layout (config/data_layouts.json), as
 * the command handlers it calls through ship_command_page_handlers and ship_command_update_handlers read it
 * (ship_command_menu_special_move's points at +0x16, ship_command_menu_skill's skills at +0x10): its task at +0x0C is a
 * guest address. With the decomp's 8-byte pointer the points sat at host +0x1E, so the
 * ship battle's weapon menu read 0 spirit and refused every cannon.
 *
 * Behaviour otherwise as the port source below describes.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

/* ship_command_entry_menu: written from the decomp's audited source of 2026-10-02, which had the exact retail size
 * and differed from retail in 18 instruction rows, all register choices. The decomp has since matched the
 * function byte for byte under GC/1.3.2 (skiesrebuilt-direct 642fa18, src/matching). The match
 * changed which registers the compiler picks and nothing the function does, so this copy needed no change
 * (compared 2026-11-21).
 */

/* Party record table entry (4 bytes), as in ship_party_menu_rows. */

/* Retail passes the sign-extended command byte; the accepted definition takes a
   pointer, so this caller did not see its prototype. */

static inline s32 ship_command_entry_menu_party_count(void)
{
    s32 count = 0;
    s8 *party = ship_party_record();

    if (party != 0) {
        for (count = 0; count < 4; count++) {
            if (party[count] < 0) {
                break;
            }
        }
    }
    return count;
}

static inline s32 ship_command_entry_menu_party_size(void) { return ship_command_entry_menu_party_count(); }

static inline s32 party_rows(void)
{
    s32 count = 0;
    s8 *party = ship_party_record();

    if (party != 0) {
        for (count = 0; count < 4; count++) {
            if (party[count] < 0) {
                break;
            }
        }
    }
    return count * 2;
}

static inline s32 ship_command_entry_menu_valid_member(s8 *stats, s32 member)
{
    s32 valid = 0;

    if (stats != 0 && member >= 0 && member < 5 && stats[member * 0x22 + 0x74] >= 0) {
        valid = 1;
    }
    return valid;
}

static inline s32 ship_command_entry_menu_member_level(s32 member)
{
    s32 found;
    s32 level;
    s8 *stats;

    stats = ship_party_record() + 0x238;
    level = 4;
    found = ship_command_entry_menu_valid_member(stats, member);
    if (found != 0) {
        level = stats[member * 0x22 + 0x74];
    }
    return level;
}

static inline s32 entry_cost(s8 *entry)
{
    s32 cost = 100;

    if (entry != 0) {
        cost = entry[0x1F] + entry[0x20];
    }
    return cost;
}

static inline s32 ship_command_entry_menu_member_cost(s32 member)
{
    s32 cost = 100;
    s8 *party = ship_party_record();

    if (ship_command_entry_menu_valid_member(party + 0x238, member)) {
        cost = entry_cost(party + member * 0x22 + 0x298);
    }
    return cost;
}

static inline void ship_command_entry_menu_clear_slot(s32 index)
{
    if (index >= -4 && index < 4) {
        ((s8 *)&ship_command_window)[0x14 + index * 5] = -1;
        ((s8 *)&ship_command_window)[0x15 + index * 5] = -1;
        ((s8 *)&ship_command_window)[0x16 + index * 5] = -1;
        ((s8 *)&ship_command_window)[0x17 + index * 5] = -1;
        ((s8 *)&ship_command_window)[0x18 + index * 5] = -1;
    }
}

static inline void place_members(s32 count)
{
    s32 i;
    s32 offset;

    for (i = 0, offset = -count; i < count; i++, offset++) {
        ship_party_slot_move_to_reserve(i, offset);
    }
}

static inline s32 first_slot(void)
{
    s32 first;
    s32 count;
    s8 *party;

    first = 0;
    if (ship_turn_counter == 0) {
        first = -4;
    } else {
        count = 0;
        party = ship_party_record();
        if (party != 0) {
            for (count = 0; count < 4; count++) {
                if (party[count] < 0) {
                    break;
                }
            }
        }
        place_members(count);
    }
    return first;
}

static inline void clear_slots(s32 first)
{
    for (; first < 4; first++) {
        ship_command_entry_menu_clear_slot(first);
    }
}

static inline void reset_points(ShipBattleMenu *menu)
{
    s8 *party;
    s32 i;
    s32 member;
    s32 total;
    s32 level;
    s32 uses;

    if (menu != 0) {
        menu->member = 0;
        menu->value_18 = 0;
        menu->value_1a = 0;
        menu->value_1c = 0;
        menu->value_1e = 0;
        party = ship_party_record();
        i = -ship_command_entry_menu_party_count();
        total = 0;
        for (; i < 0; i++) {
            if (((s8 *)&ship_command_window)[0x14 + i * 5] == 4) {
                member = ((s8 *)&ship_command_window)[0x16 + i * 5];
                level = ship_command_entry_menu_member_level(member);
                uses = ((s8 *)&ship_command_window)[0x18 + i * 5];

                switch (level) {
                case 1:
                    if (uses >= 0) {
                        total += (uses + 1) * ship_command_entry_menu_member_cost(member);
                    }
                    break;
                }
            }
        }
        menu->points = *(s16 *)(party + 8) - total;
        menu->points = menu->points < 0 ? 0 : menu->points;
    }
}

static inline PartyEntry *current_entry(void)
{
    PartyEntry *entry = 0;

    if (ship_menu_selection_second >= 0) {
        entry = &ship_scene_buffer[ship_menu_selection_second];
    }
    return entry;
}

static inline void end_task(ShipCommandEntryMenuTask *task)
{
    if (task != 0) {
        task->list_24 = 0;
        task->entry_28 = 0;
        task->flags_18 |= 0x40;
    }
}

static inline void release_task(ShipBattleMenu *menu)
{
    if (menu != 0 && menu->task != 0) {
        end_task((ShipCommandEntryMenuTask *)HOST(menu->task));
        menu->task = 0;
    }
}

static inline void bind_task(ShipCommandEntryMenuTask *task, void *list, void *entry)
{
    if (task != 0) {
        task->list_24 = list;
        task->entry_28 = entry;
    }
}

static inline void attach_task(ShipBattleMenu *menu)
{
    void *list = ship_weighted_record_slot_base();
    PartyEntry *entry = current_entry();

    if (menu != 0 && list != 0 && entry != 0) {
        if (menu->task == 0) {
            ShipCommandEntryMenuTask *task = task_create_payload_after_current(window_task_layer, ship_resource_transfer_task, 8);
            menu->task = GUEST(task);
            if (task != 0) {
                task->state_19 = 0;
            }
        }
        if (menu->task != 0) {
            bind_task((ShipCommandEntryMenuTask *)HOST(menu->task), list, entry);
        }
    }
}

static inline s32 list_idle(void)
{
    s32 idle = 0;

    if (ship_rank_panel_flag_set() == 0 && ship_rank_panel_in_modes_13_16() == 0) {
        idle = 1;
    }
    return idle;
}

static inline void show_rows(u32 *first, u32 *second)
{
    if (first != 0 && second != 0) {
        ship_rank_panel_cache_words(first);
        ship_rank_panel_set_selection_block(second);
    }
}

static inline void open_list(s32 rows)
{
    u32 first[8];
    u32 second[8];
    void *list = ship_weighted_record_slot_base();

    if (list != 0) {
        ship_command_records_decode(list, rows, first, second);
        show_rows(first, second);
    }
    if (ship_turn_counter == 0) {
        ship_rank_panel_recolour_and_publish();
        ((void (*)(u8))ship_rank_panel_set_mode)(0);
    } else {
        ((void (*)(u8))ship_rank_panel_set_mode)(10);
    }
}

static inline void refresh_points(ShipBattleMenu *menu)
{
    if (menu != 0) {
        ship_command_availability_mask(menu->member, menu->points);
    }
}

static inline s32 ship_command_entry_menu_first_target(s32 column, s32 kind, s32 value)
{
    s32 count;
    s32 slot;
    s32 result;

    count = ship_command_entry_menu_party_count();
    for (slot = 0; slot >= 0 && slot < count && ship_command_row_available(slot, column, kind, value, count) == 0; slot++) {
    }
    result = slot > -1 ? slot : -1;
    result = result < count ? result : count;
    if (result < 0 || result >= count) {
        result = -1;
    }
    return result;
}

static inline s32 ship_command_entry_menu_target_available(s32 column)
{
    s32 found = 0;
    s32 count;
    s32 slot;
    s32 result;

    count = ship_command_entry_menu_party_count();
    for (slot = 0; slot >= 0 && slot < count && ship_command_row_available(slot, column, 3, 0, count) == 0; slot++) {
    }
    result = slot > -1 ? slot : -1;
    result = result < count ? result : count;
    if (result < 0 || result >= count) {
        result = -1;
    }
    if (result >= 0) {
        found = 1;
    }
    return found;
}

static inline s32 has_target(ShipBattleMenu *menu)
{
    return ship_command_entry_menu_target_available(menu->member);
}

static inline s32 can_guard(ShipBattleMenu *menu)
{
    s32 member;
    s32 result = 0;
    s32 free;

    if (menu != 0) {
        member = menu->member;
        free = 0;
        if (!(event_flag_bits.flags_fc & 0x80000000) && member >= 0 && member < 4) {
            s8 *party = ship_party_record();

            if (party[member] == 0) {
                free = 1;
            }
        }
        if (free) {
            result = 1;
        }
    }
    return result;
}

static inline s32 has_points(ShipBattleMenu *menu)
{
    s32 result = 0;

    if (menu != 0 && menu->points >= 0) {
        result = 1;
    }
    return result;
}

static inline s32 enough_points(ShipBattleMenu *menu)
{
    s32 points = menu->points;
    s32 ok = 0;
    s32 cost = 100;
    s8 *party = ship_party_record();
    s8 *entry;

    if (ship_command_entry_menu_valid_member(party + 0x238, 4)) {
        cost = 100;
        entry = party + 0x320;
        if (entry != 0) {
            cost = entry[0x1F] + entry[0x20];
        }
    }
    if (points >= cost) {
        ok = 1;
    }
    return ok;
}

static inline s8 *member_entry(s32 member)
{
    s8 *entry = 0;

    if (member >= 0 && member < 4) {
        entry = ship_party_record() + member * 0x1C + 0x1C6;
    }
    return entry;
}

static inline s32 ship_command_entry_menu_has_item(ShipBattleMenu *menu)
{
    u8 buffer[8];
    s32 found = 0;
    s8 *entry;
    s32 i;

    if (menu != 0) {
        entry = member_entry(menu->member);
        if (entry != 0) {
            for (i = 0; i < 6; i++) {
                if (ship_skill_collect_learned_sorted(buffer, entry, i) > 0) {
                    found = 1;
                    break;
                }
            }
        }
    }
    return found;
}

static inline s32 item_count(ShipBattleMenu *menu)
{
    s32 count = 0;
    s8 *entry = member_entry(menu->member);

    if (entry != 0) {
        count = entry[0xE];
    }
    return count;
}

static inline void accept_command(ShipBattleMenu *menu)
{
    ship_status_gauge_set_mode(menu->command);
    ship_status_hud_set_state(2);
    ((u8 * (*)(s32, s8, s8))sound_effect_play)(15, 1, 2);
    menu->state = 8;
}

static inline void set_message(ShipBattleMenu *menu, int value_wide)
{
    s8 value = (s8)value_wide; /* skies: narrowed on entry, as on PowerPC */
    if (menu != 0) {
        menu->message = value;
    }
}

static inline void show_message(ShipBattleMenu *menu, char *text)
{
    ((void (*)(int))ship_name_caption_set_side)(0);
    ship_name_caption_set_text(text);
    set_message(menu, 1);
    ship_name_caption_set_hidden(0);
}

static inline s32 message_closed(ShipBattleMenu *menu)
{
    s32 closed = 0;

    if (pad_record_table[0]->pressed & 0xF00) {
        set_message(menu, closed);
        ship_name_caption_set_hidden(1);
        ((u8 * (*)(s32, s8, s8))sound_effect_play)(15, 1, 7);
        closed = 1;
    }
    return closed;
}

static inline s32 special_kind3(void)
{
    s32 result = 0;

    if (ship_command_entry_menu_valid_member(ship_party_record() + 0x238, 4)) {
        if (ship_command_entry_menu_member_level(4) == 3) {
            result = 1;
        }
    }
    return result;
}

static inline s32 ship_command_entry_menu_multiple_members(void)
{
    s32 result = 0;
    s8 *stats = ship_party_record() + 0x238;

    if (stats != 0 && stats[0x11] >= 2) {
        result = 1;
    }
    return result;
}

static inline s8 run_command(ShipBattleMenu *menu)
{
    s32 result = 3;

    if (menu->command >= 0 && menu->command < 8 && ship_command_update_handlers[menu->command] != 0) {
        result = ship_command_update_handlers[menu->command](menu);
    }
    return result;
}

static inline void show_status(ShipBattleMenu *menu)
{
    s8 *party;
    s8 *stats;
    s8 *entry;
    s32 member;
    ShipPartyColumnOpenPageItems items;

    member = menu->member;
    party = ship_party_record();
    stats = party + 0x238;
    entry = party + member * 0x1C + 0x1C6;
    ship_menu_panel_set_byte_02(entry[0xB]);
    ship_menu_panel_set_byte_04(entry[0xC]);
    ship_menu_panel_set_word2(entry[0xE]);
    ship_menu_panel_set_word3(entry[0xD]);
    ship_menu_panel_set_word4(*(s32 *)(stats + 0x18));
    ship_menu_panel_set_word5(*(s32 *)(stats + 0x14));
    ship_menu_panel_set_stats_record(stats);
    fill_items(&items);
    ship_menu_panel_store_item_codes(&items);
    ship_menu_panel_set_step(0x11);
}

/* ship_command_entry_menu: ship-battle command entry menu
 *
 * Game: the per-frame update of the ship-battle menu where each party member in turn
 *   enters a command for the coming rounds. It opens the party list and the command
 *   window, shows the current member's status and the spirit points left, takes the
 *   choice from the command cursor (ship_command_list_cursor_step) and hands it to that command's own
 *   open and update handlers (ship_command_page_handlers, ship_command_update_handlers), then moves to the next
 *   member, or back one on cancel. It refuses a command the round cannot take, with the
 *   error sound (15, 1, 3) or a message box: no rounds left for this member, weapon not
 *   usable this turn, or not enough spirit points for the special cannon (15 for the
 *   Harpoon Cannon, 20 for the Moon Stone Cannon when member 4 is at level 3 and its
 *   stat byte +0x11 is at least 2). Guard (command 0) and the last member's entry end
 *   the menu and start the round display.
 * In: none. Works on the menu record ship_battle_menu (state +0, current member +2, chosen
 *   command +3, six page bytes +4..+9, message flag +0xA, task +0xC, remaining spirit
 *   points s16 +0x16), the request word ship_party_menu_caller, the command grid ship_command_window
 *   (5-byte cells from +0x14), the party's points (s16 at party +8), the selection pair
 *   ship_menu_selection_first/ship_menu_selection_second and the pad (0x800 in state 7, any of 0xF00 to dismiss a
 *   message).
 * Out: none.
 * Side effects: advances the 17-state byte. State 0 clears the free rows of the grid
 *   (placing the party first through ship_party_slot_move_to_reserve when ship_turn_counter is set) and works out
 *   the remaining points: the party's points minus (uses + 1) * cost for every entered
 *   kind-4 cell of a level-1 member, clamped at 0. Opens, sizes and closes the list and
 *   windows; attaches the list task (task_create_payload_after_current with ship_resource_transfer_task, priority 8) and
 *   releases it; records a guard (ship_command_record_kind0) and a choice (ship_status_gauge_set_mode); sets HUD
 *   states 0x12 and 0x16 (ship_fade_overlay_set_state); restores flag bit 31 of event_flag_bits +0x84 from
 *   ship_menu_flag_saved. State 16 answers the request (*ship_party_menu_caller = 1), moves the selection
 *   pair into ship_menu_published_first/ship_menu_published_second and resets the menu record (ship_menu_record_reset).
 * Confirmed: read from code only (decompiled source). The
 *   decomp matched this function byte for byte on 2026-11-14 (skiesrebuilt-direct PR #2,
 *   commit 642fa187); this copy is the earlier source, which differed from retail in 18
 *   register choices and performs the same operations in the same order. The exact
 *   source replaces it when the decomp pin moves. Ship battles in port runs pass
 *   through this menu, but no run was made to check it specifically.
 */
void ship_command_entry_menu(void)
{
    ShipBattleMenu *menu;
    s32 rows;
    s32 count;
    s32 ready;

    menu = &ship_battle_menu;
    switch (menu->state) {
    case 0:
        if ((*(s32 * *)&ship_party_menu_caller) != 0) {
            clear_slots(first_slot());
            reset_points(menu);
            menu->command = 3;
            menu->flag_0b = 0;
            ((void (*)(u8))ship_fade_overlay_set_state)(0x12);
            ship_command_menu_open_at_first_free(menu->member);
            if (menu->task != 0 && current_entry() == 0) {
                release_task(menu);
            }
            count = ship_command_entry_menu_party_count();
            rows = party_rows();
            ship_rank_panel_set_row_count(count);
            ((void (*)(u8))ship_rank_panel_set_byte0)(0);
            ((void (*)(s8))ship_rank_panel_set_selection)(-1);
            ready = 0;
            if (!ship_rank_panel_flag_set() && !ship_rank_panel_in_modes_13_16()) {
                ready = 1;
            }
            if (!ready) {
                menu->state = 1;
            } else {
                open_list(rows);
                menu->state = 2;
            }
        }
        break;
    case 1:
        if (list_idle()) {
            open_list(ship_command_entry_menu_party_size() * 2);
            menu->state = 2;
        }
        break;
    case 2:
        if (ship_rank_panel_flag_set() == 0) {
            if (current_entry() != 0 && menu != 0) {
                attach_task(menu);
            }
            menu->state = 3;
        }
        break;
    case 3:
        ship_party_column_open_page(menu);
        ship_display_slots_rebuild();
        menu->state = 4;
    case 4:
        menu->command = 3;
        menu->flag_0b = 0;
        show_status(menu);
        ship_grid_panel_set_selected_choice(menu->member);
        ship_grid_panel_set_byte_03(menu->member);
        ship_command_wheel_reset();
        refresh_points(menu);
        if (!has_target(menu)) {
            menu->state = 10;
            break;
        }
        ship_command_wheel_set_mode_second(5);
        menu->state = 5;
    case 5:
        if (ship_command_wheel_is_in_mode() == 0) {
            menu->state = 6;
        }
        break;
    case 6: {
        s8 choice = ship_command_list_cursor_step(menu);

        switch (choice) {
        case 0:
            if (!can_guard(menu)) {
                ((u8 * (*)(s32, s8, s8))sound_effect_play)(15, 1, 3);
            } else {
                ship_command_record_kind0(menu->member, 0);
                ((u8 * (*)(s32, s8, s8))sound_effect_play)(15, 1, 2);
                menu->state = 16;
            }
            break;
        case 1:
            if (!has_target(menu) || ship_slots_either_positive() == 0) {
                ((u8 * (*)(s32, s8, s8))sound_effect_play)(15, 1, 3);
            } else {
                accept_command(menu);
            }
            break;
        case 2:
            if (!has_target(menu) || !has_points(menu)) {
                ((u8 * (*)(s32, s8, s8))sound_effect_play)(15, 1, 3);
            } else {
                accept_command(menu);
            }
            break;
        case 4:
            if (!has_target(menu) || !ship_command_entry_menu_has_item(menu) || item_count(menu) < 1) {
                ((u8 * (*)(s32, s8, s8))sound_effect_play)(15, 1, 3);
            } else {
                accept_command(menu);
            }
            break;
        case 6:
            if (ship_member4_second_kind_available() == 0) {
                ((u8 * (*)(s32, s8, s8))sound_effect_play)(15, 1, 3);
            } else if (ship_command_entry_menu_first_target(menu->member, 4, 4) < 0) {
                ((u8 * (*)(s32, s8, s8))sound_effect_play)(15, 1, 3);
                menu->state = 12;
            } else if (!enough_points(menu)) {
                ((u8 * (*)(s32, s8, s8))sound_effect_play)(15, 1, 3);
                menu->state = 14;
            } else {
                accept_command(menu);
            }
            break;
        case 3:
        case 5:
        case 7:
            if (!has_target(menu)) {
                ((u8 * (*)(s32, s8, s8))sound_effect_play)(15, 1, 3);
            } else {
                accept_command(menu);
            }
            break;
        case 8:
            if (menu->member > 0) {
                ship_command_column_countdown_step(menu);
                menu->state = 4;
            }
            break;
        case 9:
            break;
        }
        break;
    }
    case 7:
        if (pad_record_table[0]->pressed & 0x800) {
            lbl_80346F61 = 0;
            if (ship_menu_flag_saved == 0) {
                event_flag_bits.flags_84 &= 0x7FFFFFFF;
            } else {
                event_flag_bits.flags_84 |= 0x80000000;
            }
            player_control_locked = 1;
            field_menu_allowed = 0;
            ship_summary_refresh_records();
            ship_party_column_open_page(menu);
            menu->state = 4;
        }
        break;
    case 8:
        if (menu->command >= 0 && menu->command < 8 && ship_command_page_handlers[menu->command] != 0) {
            menu->page_04 = 0;
            menu->page_05 = 0;
            menu->page_06 = 0;
            menu->page_07 = 0;
            menu->page_08 = 0;
            menu->page_09 = 0;
            menu->message = 0;
            menu->flag_0b = 0;
            ship_command_page_handlers[menu->command](menu);
        }
        menu->state++;
        break;
    case 9: {
        s8 result;
        s32 next;

        result = run_command(menu);
        next = menu->state;
        switch (result) {
        case 1:
            next = 6;
            break;
        case 2:
            menu->member++;
            if (menu->member < ship_command_entry_menu_party_count()) {
                next = 4;
            } else {
                next = 16;
            }
            break;
        case 0:
            break;
        }
        menu->state = next;
        if (menu->state != 9) {
            ship_status_hud_set_state(1);
            ((void (*)(s8))ship_rank_panel_set_selection)(-1);
            ship_grid_panel_set_byte_02(1);
        }
        break;
    }
    case 10:
        show_message(menu, (char *)skies_language_text_at(0x802B3458,
            "There are no rounds left to enter commands.\nPlease redo the other character's commands.")); /* skies: language */
        menu->state = 11;
    case 11:
        if (message_closed(menu)) {
            if (menu->member > 0) {
                ship_command_column_countdown_step(menu);
            }
            menu->state = 4;
        }
        break;
    case 12:
        show_message(menu, (char *)skies_language_text_at(0x802B34B0,
            "There are no rounds during this turn in which\nthis weapon can be used.")); /* skies: language */
        menu->state = 13;
    case 13:
        if (message_closed(menu)) {
            menu->state = 6;
        }
        break;
    case 14: {
        char *text = (char *)skies_language_text_at(0x802B34F8, /* skies: language */
            "15 Spirit Points are required to fire the\nHarpoon Cannon.");

        ((void (*)(int))ship_name_caption_set_side)(0);
        if (special_kind3() && ship_command_entry_menu_multiple_members()) {
            text = (char *)skies_language_text_at(0x802B3534, /* skies: language */
                "20 Spirit Points are required to fire the\nMoon Stone Cannon.");
        }
        ship_name_caption_set_text(text);
        set_message(menu, 1);
        ship_name_caption_set_hidden(0);
        menu->state = 15;
    }
    case 15:
        if (message_closed(menu)) {
            menu->state = 6;
        }
        break;
    case 16:
        if ((*(s32 * *)&ship_party_menu_caller) != 0) {
            *(*(s32 * *)&ship_party_menu_caller) = 1;
            (*(s32 * *)&ship_party_menu_caller) = 0;
        }
        ship_status_hud_set_state(1);
        ship_status_hud_set_hide(1);
        ship_command_wheel_set_hidden(1);
        ship_battle_list_set_hidden(1);
        ((void (*)(u8))ship_rank_panel_set_byte0)(1);
        ship_choice_grid_show_or_hide(1);
        ship_menu_panel_set_hidden(1);
        release_task(menu);
        ship_menu_published_first = ship_menu_selection_first;
        ship_menu_published_second = ship_menu_selection_second;
        ship_menu_selection_first = -1;
        ship_menu_selection_second = -1;
        ship_display_slots_hide_all();
        ((void (*)(u8))ship_fade_overlay_set_state)(0x16);
        ship_menu_record_reset();
        break;
    }
}

/* --- 0x80142C78: drop the party menu's list task --- */

/*
 * Departure from the decomp: the task
 * ship_command_entry_menu starts with ship_resource_transfer_task (its guest address at ship_battle_menu +0x0C) has the host header
 * (task.h), where ship_command_entry_menu binds the list and the entry as pointers in slots 0 and 1
 * at host +0x28 and +0x30 and clears them there; the decomp's u32 at +0x24 and +0x28
 * cleared the header's unused word and half of slot 0, and left slot 1.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009 (task header).
 *
 * Turns the list's cursor on (ship_rank_panel_set_byte0), then clears the task's two slots, marks it
 * for removal (flags +0x18 |= 0x40) and drops it from the menu state.
 */

/* The menu state keeps its retail layout (config/data_layouts.json): the task at +0x0C
 * is a guest address. */

void ship_party_menu_drop_list_task(void) {
    ShipBattleMenu *state;
    SkiesTask *resource;

    ship_rank_panel_set_byte0(1);
    state = &ship_battle_menu;
    if (state != 0) {
        resource = (SkiesTask *)HOST(state->task);
        if (resource != 0) {
            if (resource != 0) {
                resource->slots[0] = 0;
                resource->slots[1] = 0;
                resource->flags |= 0x40;
            }
            state->task = 0;
        }
    }
}

/* --- 0x80142CD8: the battle menu's party rows --- */

/*
 * Departure from the decomp: the menu
 * state ship_battle_menu keeps its retail layout (config/data_layouts.json), which the
 * command handlers read at retail offsets, so its task at +0x0C is a guest address
 * (guest.h), where the decomp declared an 8-byte pointer.
 * Port rule: preserve retail ABI and data assumptions.
 *
 * Otherwise the transformed decomp source.
 */

/* Party record table entry (4 bytes). */

/* Task state driven by ship_resource_transfer_task (same layout as its ShipResourceTransferTaskState). */

static inline PartyEntry *get_record(s32 index) {
    PartyEntry *record = 0;
    if (index >= 0) record = &ship_scene_buffer[index];
    return record;
}

static inline s32 ship_party_menu_rows_party_rows(void) {
    s32 count = 0;
    s8 *party = (s8 *)ship_party_record();
    if (party != 0) {
        for (count = 0; count < 4; count++) {
            if (party[count] < 0) break;
        }
    }
    return count * 2;
}

static inline void submit(u32 *types, u32 *values) {
    if (types == 0) return;
    if (values == 0) return;
    ship_rank_panel_cache_words(types);
    ship_rank_panel_set_selection_block(values);
}

static inline void bind_slots(PartyRowTask *task, PartyEntry *first, PartyEntry *second) {
    if (task != 0) {
        task->slot_a = first;
        task->slot_b = second;
    }
}

static inline void ship_party_menu_rows_attach_task(ShipBattleMenu *owner, PartyEntry *first, PartyEntry *second) {
    PartyRowTask *task;
    if (owner == 0) return;
    if (first == 0) return;
    if (second == 0) return;
    if (owner->task == 0) {
        task = task_create_payload_after_current(window_task_layer, ship_resource_transfer_task, 8);
        owner->task = GUEST(task);
        if (task != 0) task->state = 0;
    }
    task = (PartyRowTask *)HOST(owner->task);
    if (task != 0) bind_slots(task, first, second);
}

void ship_party_menu_rows(void) {
    u32 values[8];
    u32 types[8];
    s32 rows;
    s32 count;
    s32 ready;
    s8 *party;
    PartyEntry *first;
    PartyEntry *second;

    count = 0;
    party = (s8 *)ship_party_record();
    if (party != 0) {
        for (count = 0; count < 4; count++) {
            if (party[count] < 0) break;
        }
    }
    rows = ship_party_menu_rows_party_rows();

    ((void (*)(int))ship_rank_panel_set_row_count)(count);
    ship_rank_panel_set_byte0(0);
    ship_rank_panel_set_selection(-1);
    ready = 0;
    if (!ship_rank_panel_flag_set() && !ship_rank_panel_in_modes_13_16()) ready = 1;
    if (ready) {
        first = get_record(ship_menu_published_first);
        if (first != 0) {
            ship_command_records_decode(first, rows, types, values);
            submit(types, values);
        }
        ship_rank_panel_recolour_and_publish();
        ship_rank_panel_set_mode(0);
    }
    /* Retail tests the owner's address before building the records (an
     * always-true guard it executes; kept as recovered redundant flow). */
    if (&ship_battle_menu != 0) {
        first = 0;
        if (ship_menu_published_first >= 0) first = &ship_scene_buffer[ship_menu_published_first];
        second = 0;
        if (ship_menu_published_second >= 0) second = &ship_scene_buffer[ship_menu_published_second];
        ship_party_menu_rows_attach_task(&ship_battle_menu, first, second);
    }
}

/* --- 0x80142F04: publish a state pair and its previous copy --- */

/*
 * ship_state_pair_publish: publish a state pair and its previous copy.
 *
 * Game: stores the two words as current and previous.
 * In: two words.
 * Out: none.
 * Side effects: writes four globals.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_state_pair_publish(u32 first, u32 second) {
    (*(u32 *)&ship_menu_selection_first) = first;
    (*(u32 *)&ship_menu_selection_second) = second;
    (*(u32 *)&ship_menu_published_first) = first;
    (*(u32 *)&ship_menu_published_second) = second;
}

/* --- 0x80142F18: menu record reset --- */

void ship_menu_record_reset(void) {
    u8 *state;

    state = ((u8 *)&ship_battle_menu);
    state[0x00] = 0;
    (*(u8 *)&lbl_80346F61) = 0;
    state[0x01] = 0;
    state[0x02] = 0;
    state[0x03] = 0;
    state[0x04] = 0;
    state[0x05] = 0;
    state[0x06] = 0;
    state[0x07] = 0;
    state[0x08] = 0;
    state[0x09] = 0;
    state[0x0A] = 0;
    state[0x0B] = 0;
    state[0x10] = 0;
    state[0x11] = 0;
    state[0x12] = 0;
    state[0x13] = 0;
    state[0x14] = 0;
    state[0x15] = 0;
    *(u16 *)&state[0x16] = 0;
    *(u16 *)&state[0x18] = 0;
    *(u16 *)&state[0x1A] = 0;
    *(u16 *)&state[0x1C] = 0;
    *(u16 *)&state[0x1E] = 0;
    (*(u8 *)&ship_menu_flag_saved) = 0;
}

/* --- 0x80142F88: close the party menu --- */

/*
 * Departure from the decomp: the list task ship_command_entry_menu
 * starts with ship_resource_transfer_task (its guest address at ship_battle_menu +0x0C) has the host header (task.h), where
 * ship_command_entry_menu binds the list and the entry as pointers in slots 0 and 1 at host +0x28
 * and +0x30 and clears them there; the decomp's u32 at +0x24 and +0x28 cleared the
 * header's unused word and half of slot 0, and left slot 1.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009 (task header).
 *
 * If a caller handle is set (ship_party_menu_caller), sets it to -1 and drops it, restores the
 * menu panels (the ship_status_hud_set_state .. ship_fade_overlay_set_state calls), drops the list task as
 * ship_party_menu_drop_list_task does, moves the current selection to the previous one, clears the current
 * and resets the state (ship_menu_record_reset).
 */

/* The menu state keeps its retail layout (config/data_layouts.json): the task at +0x0C
 * is a guest address. */

void ship_party_menu_close(void) {
    ShipBattleMenu *state;
    SkiesTask *resource;

    if (ship_party_menu_caller != 0) {
        ship_party_menu_caller->state_00 = -1;
        ship_party_menu_caller = 0;
        ship_status_hud_set_state(1);
        ship_status_hud_set_hide(1);
        ship_command_wheel_set_hidden(1);
        ship_battle_list_set_hidden(1);
        ship_rank_panel_set_byte0(1);
        ship_choice_grid_show_or_hide(1);
        ((void (*)(s32))ship_menu_panel_set_hidden)(1);
        ship_display_slots_hide_all();
        ship_fade_overlay_set_state(22);

        state = &ship_battle_menu;
        if (state != 0) {
            resource = (SkiesTask *)HOST(state->task);
            if (resource != 0) {
                if (resource != 0) {
                    resource->slots[0] = 0;
                    resource->slots[1] = 0;
                    resource->flags |= 0x40;
                }
                state->task = 0;
            }
        }

        ship_menu_published_first = ship_menu_selection_first;
        ship_menu_published_second = ship_menu_selection_second;
        ship_menu_selection_first = -1;
        ship_menu_selection_second = -1;
        ship_menu_record_reset();
    }
}

/* --- 0x80143060: open the party menu for a caller --- */

/*
 * Departure from the decomp: the
 * list task ship_command_entry_menu starts with ship_resource_transfer_task (ship_battle_menu +0x0C) has the host
 * header (task.h), where ship_command_entry_menu binds the list and the entry as pointers in slots
 * 0 and 1 at host +0x28 and +0x30 and clears them there; the decomp's u32 at +0x24 and
 * +0x28 cleared the header's unused word and half of slot 0, and left slot 1.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009 (task header).
 *
 * Closes a pending caller first as ship_party_menu_close does, then takes the handle as the
 * caller (ship_party_menu_caller), sets its state word to 0 and resets the state (ship_menu_record_reset).
 */

/* The menu state keeps its retail layout (config/data_layouts.json): the task at +0x0C
 * is a guest address. */

void ship_party_menu_open(ShipPartyMenuCloseHandle *handle) {
    ShipBattleMenu *state;
    SkiesTask *resource;

    if (ship_party_menu_caller != 0) {
        if (ship_party_menu_caller != 0) {
            ship_party_menu_caller->state_00 = -1;
            ship_party_menu_caller = 0;
            ship_status_hud_set_state(1);
            ship_status_hud_set_hide(1);
            ship_command_wheel_set_hidden(1);
            ship_battle_list_set_hidden(1);
            ship_rank_panel_set_byte0(1);
            ship_choice_grid_show_or_hide(1);
            ((void (*)(s32))ship_menu_panel_set_hidden)(1);
            ship_display_slots_hide_all();
            ship_fade_overlay_set_state(22);

            state = &ship_battle_menu;
            if (state != 0) {
                resource = (SkiesTask *)HOST(state->task);
                if (resource != 0) {
                    if (resource != 0) {
                        resource->slots[0] = 0;
                        resource->slots[1] = 0;
                        resource->flags |= 0x40;
                    }
                    state->task = 0;
                }
            }

            ship_menu_published_first = ship_menu_selection_first;
            ship_menu_published_second = ship_menu_selection_second;
            ship_menu_selection_first = -1;
            ship_menu_selection_second = -1;
            ship_menu_record_reset();
        }
    }

    ship_party_menu_caller = handle;
    handle->state_00 = 0;
    ship_menu_record_reset();
}

/* --- 0x80143158: reset the party menu --- */

/*
 * Departure from the decomp: the handle
 * ship_party_menu_caller is a pointer global (ship_party_menu_close and ship_party_menu_open declare it
 * `ShipPartyMenuCloseHandle *`; host layout), so it is cleared as a pointer instead of through
 * the low half of an int. The state ship_battle_menu keeps its retail layout
 * (config/data_layouts.json), so its task at +0x0C, a guest address, is cleared as the
 * word it is.
 * Port rule: preserve retail ABI and data assumptions.
 *
 * Drops the handle and the menu's task, sets the four globals
 * ship_menu_published_second .. ship_menu_selection_first to -1 and resets the state (ship_menu_record_reset).
 */

void ship_party_menu_reset(void) {
    (*(void * *)&ship_party_menu_caller) = 0;
    ship_menu_selection_first = -1;
    ship_battle_menu.task = 0;
    ship_menu_selection_second = -1;
    ship_menu_published_first = -1;
    ship_menu_published_second = -1;
    ship_menu_record_reset();
}

/* --- 0x801431A0: ship bonus condition 7: event flag 0x42D --- */

/* Ship-bonus condition 7 (ship_bonus_conditions): event flag bit 0x42D is set. */
/*
 * ship_bonus_condition_flag_42d: ship bonus condition 7: event flag 0x42D.
 *
 * Game: returns flag_425_test(8) != 0; entry 7 of ship_bonus_conditions.
 * In: none.
 * Out: 1 or 0.
 * Side effects: none.
 * Confirmed: read from the decompiled source; not traced in a run
 */
int ship_bonus_condition_flag_42d(void) {
    /* flag bit 0x425 + 8 */
    return flag_425_test(8) != 0;
}

/* --- 0x801431D0: ship bonus condition 6: event flag 0x42E --- */

/* Ship-bonus condition 6 (ship_bonus_conditions): event flag bit 0x42E is set. */
/*
 * ship_bonus_condition_flag_42e: ship bonus condition 6: event flag 0x42E.
 *
 * Game: returns flag_425_test(9) != 0.
 * In: none.
 * Out: 1 or 0.
 * Side effects: none.
 * Confirmed: read from the decompiled source; not traced in a run
 */
int ship_bonus_condition_flag_42e(void) {
    /* flag bit 0x425 + 9 */
    return flag_425_test(9) != 0;
}

/* --- 0x80143200: has the party's ship reached its threshold --- */

/*
 * Departure from the decomp: the ship-battle table ship_battle_table keeps its retail layout
 * (ship_table.h), so its side pointer at +0x20 is a guest address, read through HOST().
 * The decomp loads `*(u8 **)(table + 0x20)`, eight bytes over both side words.
 * Port rule: preserve retail ABI and data assumptions; decision 0008 (see
 * the development notes).
 *
 * Returns 1 when the party ship's +0x18 value is at least lbl_8034A698 times its +0x14
 * maximum, else 0.
 */

int ship_party_reached_threshold(void) {
    u8* ptr = SHIP_TABLE_SIDE_20(ship_battle_table);
    s32 limit = *(s32*)(ptr + 0x14);
    s32 value = *(s32*)(ptr + 0x18);
    u32 result;

    result = (double)value >= 0.7 * (double)limit;
    return (u32)__cntlzw((u32)((u32)__cntlzw(result) >> 5)) >> 5;
}

/* --- 0x80143274: ship bonus condition 4: one in two --- */

/*
 * Ship-bonus condition 4 (ship_bonus_conditions): 50% chance, 1 when the
 * random number is even.
 */
/*
 * ship_bonus_condition_one_in_2: ship bonus condition 4: one in two.
 *
 * Game: true when the random number is even.
 * In: none.
 * Out: 1 or 0.
 * Side effects: draws a random number.
 * Confirmed: read from the decompiled source; not traced in a run
 */
int ship_bonus_condition_one_in_2(void) {
    return (game_rand() & 1) ^ 1;
}

/* --- 0x8014329C: ship bonus condition: one in five --- */

/*
 * ship_bonus_condition_one_in_5: ship bonus condition: one in five.
 *
 * Game: true when the random number divides by 5.
 * In: none.
 * Out: 1 or 0.
 * Side effects: draws a random number.
 * Confirmed: read from the decompiled source; not traced in a run
 */
int ship_bonus_condition_one_in_5(void) {
    return game_rand() % 5 == 0;
}

/* --- 0x801432E4: ship bonus condition: one in ten --- */

/*
 * ship_bonus_condition_one_in_10: ship bonus condition: one in ten.
 *
 * Game: true when the random number divides by 10.
 * In: none.
 * Out: 1 or 0.
 * Side effects: draws a random number.
 * Confirmed: read from the decompiled source; not traced in a run
 */
int ship_bonus_condition_one_in_10(void) {
    return game_rand() % 10 == 0;
}

/* --- 0x8014332C: ship bonus condition: one in a hundred --- */

/*
 * ship_bonus_condition_one_in_100: ship bonus condition: one in a hundred.
 *
 * Game: true when the random number divides by 100.
 * In: none.
 * Out: 1 or 0.
 * Side effects: draws a random number.
 * Confirmed: read from the decompiled source; not traced in a run
 */
int ship_bonus_condition_one_in_100(void) {
    return game_rand() % 100 == 0;
}

/* --- 0x80143374: ship bonus condition 0: always --- */

/* Ship-bonus condition 0 (ship_bonus_conditions): always true. */
/*
 * ship_bonus_condition_always: ship bonus condition 0: always.
 *
 * Game: returns 1.
 * In: none.
 * Out: 1.
 * Side effects: none.
 * Confirmed: read from the decompiled source; not traced in a run
 */
int ship_bonus_condition_always(void) {
    return 1;
}

/* --- 0x8014337C: apply a played card to a player's slot --- */

/* ship_side_records is defined `u8 *ship_side_records(void)`: it ignores the argument
   and returns its record-array base, which this caller discards. */

/*
 * ship_apply_played_card: apply a played card to a player's slot.
 *
 * Game: resolves the card of the slot and updates the player's record, as the decompiled source. The
 *   match table is ship_battle_table (card blocks at slot * 0x3E + 0x52, side flags at +0x29 and
 *   +0x2A).
 * In: as the decompiled source.
 * Out: none.
 * Side effects: writes the table.
 * Confirmed: the decompiled source, which titles it so; not traced in a run
 */
void ship_apply_played_card(s32 slot)
{
    s32 i;
    ShipTableCard *card;
    ShipTableScore *scores;
    ShipTablePlay *record;

    card = &ship_battle_table->rows[slot].sides[1];
    ((void (*)(s32))ship_side_records)(slot);
    scores = &ship_battle_table->scores_124[slot];
    switch (card->kind_00) {
    case 3:
        card->flags_0E |= 2;
        break;
    case 4:
        switch (card->type_05) {
        case 1:
            for (i = slot; i <= card->target_08; i++) {
                ship_enemy_cannon_shot(card, i, slot);
            }
            break;
        case 2:
            ship_enemy_cannon_shot(card, card->target_08, slot);
            break;
        case 0:
        case 3:
            ship_enemy_cannon_shot(card, slot, slot);
            break;
        }
        break;
    case 5:
        record = &scores->plays[slot];
        record->kind_00 = card->kind_00;
        record->side_01 = card->byte_01;
        record->byte_02 = card->slot_02;
        record->byte_03 = card->element_03;
        record->byte_04 = card->type_05;
        record->byte_05 = card->index_06;
        record->byte_06 = card->byte_09;
        record->value_08 = card->value_0C;
        record->value_0A = card->value_14;
        record->state_07 = 1;
        if (ship_battle_table->party_effects & 4) {
            if (magic_records[card->value_0C].ship_usable == 0) {
                record->state_07 = 0;
            }
        } else if (ship_battle_table->enemy_status & 8) {
            record->state_07 = 0;
        } else {
            if (ship_battle_table->rows[slot].value_06 == 0xFF) {
                record->state_07 = 0;
            }
        }
        break;
    case 6:
        break;
    }
    for (i = 0; i < 8; i++) {
        ship_command_records_process_64_75(&scores->plays[i], slot);
        scores->value_0C += scores->plays[i].value_0C;
    }
}

/* --- 0x8014359C: the enemy's cannon shot against the round's bars --- */

void ship_enemy_cannon_shot(ShipTableCard *input, s32 outer, s32 inner)
{
    ShipTablePlay *output;
    s32 limit;

    output = &ship_battle_table->scores_124[outer].plays[inner];

    output->kind_00 = input->kind_00;
    output->side_01 = input->byte_01;
    output->byte_02 = input->slot_02;
    output->byte_03 = input->element_03;
    output->byte_04 = input->type_05;
    output->byte_05 = input->index_06;
    output->byte_06 = input->byte_09;
    output->value_08 = input->value_0C;
    output->value_0A = input->value_14;

    if (ship_battle_table->rows[inner].result == 2) {
        limit = (s32)ship_route_entry->value_3C;
    } else {
        limit = (s32)ship_route_entry->value_40;
    }

    switch (input->type_05) {
    case 1:
        if (limit & 1) {
            output->state_07 = 4;
        } else if (ship_roll_card_miss(output, outer) != 0) {
            ship_roll_table_percentage(output, outer);
        }
        break;
    case 0:
        if (limit & 2) {
            output->state_07 = 4;
        } else if (ship_roll_card_miss(output, outer) != 0) {
            ship_roll_table_percentage(output, outer);
        }
        break;
    case 2:
        if (ship_roll_card_miss(output, outer) != 0) {
            ship_roll_table_percentage(output, outer);
        }
        break;
    case 3:
    default:
        output->state_07 = 1;
        break;
    }
}

/* --- 0x80143734: fill the enemy's play record from its AI rule --- */

/*
 * Departure from the decomp: the ship-battle table ship_battle_table keeps its retail layout (ship_table.h), so
 * its side pointer at +0x24 is a guest address, read through HOST(), and the count byte
 * is retail +0x28. The decomp declares +0x24 as a host pointer, which aligned to host
 * +0x28 and moved `count_28` to host +0x30; it agreed only with ship_battle_create_table's host view.
 * ship_ai_evaluate_rule is declared with its definition's two parameters (`s16 *ship_ai_evaluate_rule(s32
 * slot, s32 target)`); the decomp passes only the play index, and retail's r4 still held
 * this function's `slot` at the call (`mr r27, r4` before `bl ship_ai_evaluate_rule`), so the
 * target passed is `slot`.
 * Port rule: preserve retail ABI and data assumptions; decision 0008 (see
 * the development notes).
 *
 * Maps the rule result's kind 0/1/2/3 to card kind 4/5/6/3 (else -1), copies its owner,
 * skill and target, takes byte +0x11 of the enemy's record and its owner unit's +0x74
 * byte (0x22-byte units), compacts the slot's score blocks (count_28 of them), then
 * sets the card's +0x09 kind and +0x14 cost by card kind.
 *
 * The port's addition (decision 0023, docs/enemy-scripts.md): with --scripts, the play
 * comes from the route's Lua script when it has one for this turn and round
 * (skies_ship_script_play), which asks the same rule tests through
 * ship_ai_evaluate_rule; otherwise from the disc's rule. With --check-scripts the Lua
 * runs in the rule's shadow and skies_ship_script_disc_chose compares the two plays.
 * Without either option nothing changes.
 */

/* skies: --scripts and --check-scripts (src/features/scripting/ship_hook.c) */
extern s16 *skies_ship_script_play(s32 turn, s32 round);
extern void skies_ship_script_disc_chose(s32 turn, s32 round, const s16 *play);

void ship_enemy_fill_play_record(s8 *card, s32 slot)
{
    ShipEnemyFillPlayRecordResult *result;
    ShipTableScore *scores;
    s32 i;
    s32 count;

    /* skies: --scripts, the route's Lua script plays the round; --check-scripts compares
     * it with the disc's rule (src/features/scripting/ship_hook.c, decision 0023) */
    result = (ShipEnemyFillPlayRecordResult *)skies_ship_script_play(ship_rule_turn, slot);
    if (result == 0) {
        result = (ShipEnemyFillPlayRecordResult *)ship_ai_evaluate_rule(ship_rule_turn, slot);
        skies_ship_script_disc_chose(ship_rule_turn, slot, (s16 *)result);
    }
    switch (result->kind_00) {
    case 0:
        card[0] = 4;
        break;
    case 1:
        card[0] = 5;
        break;
    case 2:
        card[0] = 6;
        break;
    case 3:
        card[0] = 3;
        break;
    default:
        card[0] = -1;
        break;
    }
    *(s16 *)(card + 6) = result->owner_02;
    *(s16 *)(card + 0x0C) = result->skill_04;
    count = ship_battle_table->count_28;
    card[8] = result->target_06 + slot;
    card[1] = 1;
    card[3] = ((u8 *)HOST(ship_battle_table->enemy_ship))[0x11];
    card[5] = ((u8 *)HOST(ship_battle_table->enemy_ship))[*(s16 *)(card + 6) * 0x22 + 0x74];
    card[4] = 0;
    *(s16 *)(card + 0x14) = 0;
    scores = &ship_battle_table->scores_124[slot];
    for (i = 0; i < count; i++) {
        scores->plays[i] = scores->plays[i + count];
        words_clear_block(&scores->plays[i + count], 0x10);
    }
    switch (card[0]) {
    case 0:
    case 3:
        break;
    case 4:
        card[9] = ((u8 *)HOST(ship_battle_table->enemy_ship))[*(s16 *)(card + 6) * 0x22 + 0x75];
        *(s16 *)(card + 0x14) = 0x6B;
        break;
    case 5:
        card[9] = magic_records[*(s16 *)(card + 0x0C)].element;
        *(s16 *)(card + 0x14) = magic_records[*(s16 *)(card + 0x0C)].ship_effect;
        break;
    default:
        card[9] = 6;
        break;
    }
}

/* --- 0x80143928: play the party's card in a slot --- */

/*
 * Departure from the decomp: the
 * ship-battle table ship_battle_table keeps its retail layout (ship_table.h), so its side
 * pointers at +0x20/+0x24 are guest addresses, read through HOST(), and the side flag
 * bytes are the retail +0x29/+0x2A that the card effect handlers set. The decomp's table
 * view declares the sides as host pointers, which put the flags at host +0x31/+0x32,
 * while its raw status view at +0x2C read inside ship_battle_create_table's host pointer at +0x28.
 * Port rule: preserve retail ABI and data assumptions; decision 0008 (see
 * the development notes).
 *
 * Charges the party's +0x08 value to the card, then by card kind: kind 6 charges the
 * slot's cost plus the class bonus, 3 marks the card, 4 records unit attacks through
 * ship_record_party_attack, 0 runs the clash (ship_roll_run_away on both sides) and either sets the busy
 * state or marks the remaining cards, and 1/2/5/7 fill the slot's score entry, spend the
 * weapon, spell, item or special and apply the battle limits. It then halves the cost
 * under flag 0x20, adds the extra, copies the cost and scores all eight entries through
 * ship_command_records_process_64_75.
 */

void ship_party_play_card(s32 slot)
{
    ShipPartyPlayCardParty *party;
    ShipTableCard *card;
    ShipTableScore *block;
    s32 limit;
    s32 extra;
    s32 i;
    ShipTablePlay *output;
    ShipBattleTable *table;
    s32 cost;
    ShipPartyPlayCardSlot *slots;

    extra = 0;
    card = &ship_battle_table->rows[slot].sides[0];
    party = ship_party_record();
    card->cost_10 = party->value_08;
    table = ship_battle_table;
    block = &ship_battle_table->scores_5A4[slot];

    switch (card->kind_00) {
    case 6:
        cost = ship_battle_table->scores_124[slot].value_02;
        extra = ((ShipPartyPlayCardClass *)&party_derived_stats)[card->element_03].bonus_06 * 2;
        if (party->value_06 < party->value_08 + cost + extra) {
            extra = party->value_06 - party->value_08 - cost;
        }
        break;
    case 3:
        card->flags_0E |= 2;
        break;
    case 4:
        switch (card->type_05) {
        case 1:
            for (i = slot; i <= card->target_08; i++) {
                ship_record_party_attack(card, i, slot);
            }
            break;
        case 2:
            ship_record_party_attack(card, card->target_08, slot);
            break;
        case 0:
        case 3:
            ship_record_party_attack(card, slot, slot);
            break;
        }
        break;
    case 0:
        ship_roll_run_away(&ship_battle_table->scores_124[slot].plays[slot], HOST(table->party_ship), HOST(table->enemy_ship));
        if ((s8)ship_battle_table->scores_124[slot].plays[slot].state_07 == 1) {
            ship_battle_table->phase = 2;
            ship_card_play_kind = 2;
        } else {
            card->flags_0E |= 2;
            i = slot;
            while (i < 4) {
                ship_battle_table->rows[i].sides[0].kind_00 = 3;
                i++;
            }
        }
        break;
    case 1:
    case 2:
    case 5:
    case 7:
        output = &block->plays[slot];
        output->state_07 = 1;
        output->kind_00 = card->kind_00;
        output->side_01 = card->byte_01;
        output->byte_02 = card->slot_02;
        output->byte_03 = card->element_03;
        output->byte_04 = card->type_05;
        output->byte_05 = card->index_06;
        output->byte_06 = card->byte_09;
        output->value_08 = card->value_0C;
        output->value_0A = card->value_14;

        if (ship_battle_table->rows[slot].result == 1) {
            limit = (s32)ship_route_entry->value_34;
        } else {
            limit = (s32)ship_route_entry->value_38;
        }

        switch (card->kind_00) {
        case 5:
            ship_battle_table->scores_124[slot].value_02 -= magic_records[card->value_0C].ship_sp;
            party->uses_1D4[card->slot_02].count_00--;
            if ((limit & 2) && (magic_records[card->value_0C].ship_effect == 0x6A ||
                                magic_records[card->value_0C].ship_effect == 0x6B ||
                                magic_records[card->value_0C].ship_effect == 0x74)) {
                output->state_07 = 4;
            } else if (ship_battle_table->enemy_effects & 4) {
                if (magic_records[card->value_0C].ship_usable == 0) {
                    output->state_07 = 0;
                }
            } else if (ship_battle_table->party_status & 8) {
                output->state_07 = 0;
            } else {
                if (ship_battle_table->rows[slot].value_08 == 0xFF) {
                    output->state_07 = 0;
                }
            }
            break;
        case 1: {
            s32 index = output->value_08 - 0x1E0;
            if (((ShipPartyPlayCardSpell *)&ship_item_records)[index].chance_14 > game_rand() % 100) {
                slots = party->spells_14E;
                i = 0;
                do {
                    if (card->value_0C == slots[i].id_00) {
                        slots[i].count_02--;
                        if (slots[i].count_02 <= 0) {
                            slots[i].id_00 = -1;
                        }
                        break;
                    }
                    i++;
                } while (i < 0x1E);
            }
            if ((limit & 2) && (((ShipPartyPlayCardSpell *)&ship_item_records)[index].kind_12 == 0x6A ||
                                ((ShipPartyPlayCardSpell *)&ship_item_records)[index].kind_12 == 0x6B ||
                                ((ShipPartyPlayCardSpell *)&ship_item_records)[index].kind_12 == 0x74)) {
                output->state_07 = 4;
            }
            break;
        }
        case 2: {
            s32 index = output->value_08 - 0xF0;
            if (item_records[index].value_14 > game_rand() % 100) {
                slots = party->items_00E;
                i = 0;
                do {
                    if (card->value_0C == slots[i].id_00) {
                        slots[i].count_02--;
                        if (slots[i].count_02 <= 0) {
                            slots[i].id_00 = -1;
                        }
                        break;
                    }
                    i++;
                } while (i < 0x50);
            }
            break;
        }
        case 7:
            ship_battle_table->scores_124[slot].value_02 -= (s32)crew_records[card->value_0C].ship_sp;
            ((ShipPartyPlayCardTarget *)HOST(ship_battle_table->party_ship))->flags_5C |= 1 << card->value_0C;
            break;
        }
        break;
    }

    if (ship_battle_table->party_effects & 0x20) {
        ship_battle_table->scores_124[slot].value_02 /= 2;
    }
    ship_battle_table->scores_124[slot].value_02 += extra;
    ship_battle_table->rows[slot].sides[0].value_12 = ship_battle_table->rows[slot].sides[0].cost_10;
    for (i = 0; i < 8; i++) {
        ship_command_records_process_64_75(&block->plays[i], slot);
        block->value_0C += block->plays[i].value_0C;
    }
}

/* --- 0x80143FA4: record a party unit's attack in a score block --- */

/*
 * Departure from the decomp: the ship-battle table ship_battle_table keeps its retail layout (ship_table.h), so
 * its side pointer at +0x20 is a guest address, read through HOST(). The decomp loads
 * `*(u8 **)(state + 0x20)`, eight bytes over both side words, and its row status at raw
 * +0x2C sat inside ship_battle_create_table's host pointer at +0x28.
 * Port rule: preserve retail ABI and data assumptions; decision 0008 (see
 * the development notes).
 *
 * Copies the input card into the 0x10-byte score entry `inner` of outer's 0x90-byte
 * record at +0x5A4, subtracts byte +0x7F of the party ship's 0x22-byte unit entry from
 * the +0x126 halfword of the inner (type 2) or outer record, then resolves the entry by
 * type through ship_roll_card_miss/ship_roll_table_percentage unless the battle limit bars it (state 4).
 */

void ship_record_party_attack(ShipTableCard *input, s32 outer, s32 inner)
{
    ShipTablePlay *output;
    s32 value;
    s32 limit;

    output = &ship_battle_table->scores_5A4[outer].plays[inner];

    output->kind_00 = input->kind_00;
    output->side_01 = input->byte_01;
    output->byte_02 = input->slot_02;
    output->byte_03 = input->element_03;
    output->byte_04 = input->type_05;
    output->value_08 = input->value_0C;
    output->byte_06 = input->byte_09;
    output->byte_05 = input->index_06;
    output->value_0A = input->value_14;

    value = -((s8) *((u8 *)SHIP_TABLE_SIDE_20(ship_battle_table) + input->index_06 * 0x22 + 0x7F));
    if (input->type_05 == 2) {
        ship_battle_table->scores_124[inner].value_02 += value;
    } else {
        ship_battle_table->scores_124[outer].value_02 += value;
    }

    if (ship_battle_table->rows[inner].result == 1) {
        limit = (s32)ship_route_entry->value_34;
    } else {
        limit = (s32)ship_route_entry->value_38;
    }

    switch (input->type_05) {
    case 1:
        if (limit & 1) {
            output->state_07 = 4;
        } else if (ship_roll_card_miss(output, outer) != 0) {
            ship_roll_table_percentage(output, outer);
        }
        break;
    case 0:
        if (limit & 2) {
            output->state_07 = 4;
        } else if (ship_roll_card_miss(output, outer) != 0) {
            ship_roll_table_percentage(output, outer);
        }
        break;
    case 2:
        if (ship_roll_card_miss(output, outer) != 0) {
            ship_roll_table_percentage(output, outer);
        }
        break;
    case 3:
        output->state_07 = 1;
        break;
    }
}

/* --- 0x8014419C: apply a slot's score to the hulls and spirit --- */

/*
 * Departure from the decomp: the
 * ship-battle table ship_battle_table keeps its retail layout (ship_table.h), so its side
 * pointers at +0x20/+0x24 are guest addresses, read through HOST(), and the 0x3E-byte
 * rows' +0x2E status halfword (`rows[slot].status_2E`) is retail +0x2E. The decomp
 * declares the sides as host pointers, which moved `slots_2E` and the score records
 * after it by eight bytes, and `rows[0].status_2E = 2` wrote into the second host
 * pointer.
 * Port rule: preserve retail ABI and data assumptions; decision 0008 (see
 * the development notes).
 *
 * Moves the slot's gain and loss between the two ships' +0x18 hull values (and the
 * party's +0x08 value) by side and clamps them to their +0x14 maxima. A party ship at 0
 * sets the row status 2 and phase 3 and returns 2; an enemy at 0 with a nonzero +0x3A
 * row byte sets status 1, loads the next ship's values and bonuses (phase 1) and
 * returns 1; otherwise it returns 0.
 */

static inline void apply_ship(const EnemyShip *ship)
{
    s32 i;
    s32 id;

    ship_battle_table->phase = 1;
    ship_card_play_kind = 1;
    ship_battle_table->money = ship->gold;
    ship_battle_table->experience = ship->experience;
    for (i = 0; i < 3; i++) {
        ship_battle_table->drops[i].id = -1;
        id = ship->drops[i].id;
        if (id != -1 && id < 8 && ship_bonus_conditions[id]() != 0) {
            ship_battle_table->drops[i].id = ship->drops[i].count;
            ship_battle_table->drops[i].count = 1;
        }
    }
}

/*
 * ship_apply_slot_score: applies a ship-battle slot's score to both ships' hulls and the spirit.
 *
 * Game: in a ship battle, moves the hulls and the crew's spirit as each turn phase's shots
 *   land. The HP that sinks a ship is the crew entry value (ship_crew_subtract_hit), not this hull.
 * In: slot, the phase slot; side; the ship-battle table ship_battle_table (party side +0x20,
 *   enemy +0x24: current +0x18, maximum +0x14).
 * Out: 2 when the party's ship is at 0, 1 when the enemy is at 0 and a next ship follows
 *   (its values loaded), else 0.
 * Side effects: writes both hulls and the party's +0x08, clamps them, sets the row status
 *   and the phase.
 * Confirmed: the first easy ship battles held these hulls and Little Jack's HP still fell
 *   (PR #91; the development notes, "The HP that counts"; docs/game/ship-
 *   battles.md, "A turn"; docs/cheats.md).
 */
s32 ship_apply_slot_score(s32 slot, s32 side)
{
    s32 index;
    ShipApplySlotScoreGauge *player;
    ShipApplySlotScoreGauge *enemy;
    ShipApplySlotScoreParty *party;

    player = (ShipApplySlotScoreGauge *)HOST(ship_battle_table->party_ship);
    enemy = (ShipApplySlotScoreGauge *)HOST(ship_battle_table->enemy_ship);
    if (side == 0) {
        player->current_18 += ship_battle_table->scores_124[slot].value_08;
        enemy->current_18 -= ship_battle_table->scores_5A4[slot].value_0C;
        party = ship_party_record();
        party->current_08 += ship_battle_table->scores_124[slot].value_02;
        if (party->current_08 > party->max_06) {
            party->current_08 = party->max_06;
        }
        if (party->current_08 < 0) {
            party->current_08 = 0;
        }
    } else {
        player->current_18 -= ship_battle_table->scores_124[slot].value_0C;
        enemy->current_18 += ship_battle_table->scores_5A4[slot].value_08;
    }
    if (player->current_18 > player->max_14) {
        player->current_18 = player->max_14;
    }
    if (player->current_18 <= 0) {
        player->current_18 = 0;
        ship_battle_table->rows[slot].status = 2;
        ship_card_play_kind = 3;
        ship_battle_table->phase = 3;
        return 2;
    }
    if (enemy->current_18 > enemy->max_14) {
        enemy->current_18 = enemy->max_14;
    }
    if (ship_battle_table->rows[slot].sides[0].kind_00 != 0 && enemy->current_18 <= 0) {
        index = ship_battle_table->rows[slot].sides[1].element_03;
        enemy->current_18 = 0;
        ship_battle_table->rows[slot].status = 1;
        apply_ship(&ship_templates[index]);
        return 1;
    }
    return 0;
}

/* --- 0x80144400: deal a slot's next card --- */

/*
 * Departure from the decomp: the ship-battle
 * table ship_battle_table keeps its retail layout (ship_table.h), so its side pointer at +0x20
 * is a guest address, read through HOST(), and the count byte is retail +0x28. The decomp
 * declares +0x20 as a host pointer, which covers +0x20..+0x27, so its `count_28` read the
 * low byte of ship_battle_create_table's host pointer at +0x28.
 * Port rule: preserve retail ABI and data assumptions; decision 0008 (see
 * the development notes).
 *
 * Fills the card from the slot's seed in ship_command_window (kind, slot, index, id, last),
 * takes its type from the party ship's +0x74 unit list, compacts the slot's score blocks
 * (count_28 of them) and clears its two words, then sets the card's +0x09 kind and +0x14
 * cost by card kind from the unit, weapon, spell, item or special tables.
 */

void ship_deal_next_card(ShipTableCard *card, s32 slot)
{
    ShipDealNextCardParty *party;
    s32 i;
    ShipTableScore *record;
    s32 count;
    const ShipDealNextCardSpell *spell;
    const ItemRecord *item;

    party = ship_party_record();
    card->kind_00 = (*(ShipDealNextCardSeedTable *)&ship_command_window).seeds_14[slot].kind_00;
    card->byte_01 = 0;
    card->slot_02 = (*(ShipDealNextCardSeedTable *)&ship_command_window).seeds_14[slot].slot_01;
    card->element_03 = (*(ShipDealNextCardSlotTable *)&game_progress).values_328[card->slot_02];
    card->index_06 = (*(ShipDealNextCardSeedTable *)&ship_command_window).seeds_14[slot].index_02;
    card->value_0C = (*(ShipDealNextCardSeedTable *)&ship_command_window).seeds_14[slot].id_03;
    card->target_08 = (*(ShipDealNextCardSeedTable *)&ship_command_window).seeds_14[slot].last_04;
    card->type_05 = ((ShipDealNextCardGauge *)HOST(ship_battle_table->party_ship))->units_74[card->index_06].type_00;
    card->value_14 = 0;

    record = &ship_battle_table->scores_124[slot];
    count = ship_battle_table->count_28;
    for (i = 0; i < count; i++) {
        record->plays[i] = record->plays[i + count];
        words_clear_block(&record->plays[i + count], sizeof(ShipTablePlay));
    }
    record->value_08 = 0;
    record->value_0C = 0;

    switch (card->kind_00) {
    case 0:
    case 3:
        break;
    case 4:
        card->byte_09 = ((ShipDealNextCardGauge *)HOST(ship_battle_table->party_ship))->units_74[card->index_06].kind_01;
        card->value_14 = 0x6B;
        break;
    case 5:
        card->byte_09 = magic_records[card->value_0C].element;
        card->value_14 = magic_records[card->value_0C].ship_effect;
        break;
    case 1:
        card->value_0C = party->spells_14E[card->index_06].id_00;
        spell = ((const ShipDealNextCardSpell *)&ship_item_records);
        spell += card->value_0C - 0x1E0;
        card->byte_09 = spell->kind_1E;
        card->value_14 = spell->cost_12;
        break;
    case 2:
        card->value_0C = party->items_00E[card->index_06].id_00;
        item = item_records;
        item += card->value_0C - 0xF0;
        card->byte_09 = item->value_1E;
        card->value_14 = item->effect;
        break;
    case 7:
        card->value_0C = card->index_06;
        card->byte_09 = crew_records[card->value_0C].value_1E;
        card->value_14 = crew_records[card->value_0C].ship_effect;
        break;
    default:
        card->byte_09 = 6;
        break;
    }
}

/* --- 0x80144680: pull the pending records into the live slots --- */

/*
 * ship_round_pull_pending_records: pull the pending records into the live slots.
 *
 * Game: at the start of a round copies each pending record down, clears the copy and runs the
 *   per-slot refresh.
 * In: none.
 * Out: none.
 * Side effects: writes the table.
 * Confirmed: the decompiled source, which titles it so; not traced in a run
 */
void ship_round_pull_pending_records(void)
{
    s32 i;
    s32 count;

    lbl_80346F78 = 0;
    count = ship_battle_table->count_28;
    for (i = 0; i < count; i++) {
        ship_battle_table->scores_124[i] = ship_battle_table->scores_124[i + count];
        words_clear_block(&ship_battle_table->scores_124[i + count], 0x90);
        ship_deal_next_card(&ship_battle_table->rows[i].sides[0], i);
        ship_battle_table->scores_5A4[i] = ship_battle_table->scores_5A4[i + count];
        words_clear_block(&ship_battle_table->scores_5A4[i + count], 0x90);
        ship_enemy_fill_play_record((s8 *)&ship_battle_table->rows[i].sides[1], i);
    }
}

/* --- 0x801447A0: end a ship-battle round --- */

/*
 * Departure from the decomp: the ship-battle
 * table ship_battle_table keeps its retail layout (ship_table.h), so its side pointers at
 * +0x20/+0x24 are guest addresses, read through HOST(), and the side flag bytes are the
 * retail +0x29/+0x2A that the card effect handlers (ship_card_effect_boost_gauge, ship_card_effect_side_flag_40 and the
 * others) set. The decomp declares the sides as host pointers, which moved the flags to
 * host +0x31/+0x32.
 * Port rule: preserve retail ABI and data assumptions; decision 0008 (see
 * the development notes).
 *
 * Adds the party's +0x0C gain to its +0x08 value (twice under flag 0x40), capped at
 * +0x06; undoes ship_card_effect_boost_gauge's boost on each side whose flag bit 0 is set (dividing the
 * gauge values by 1.5); runs ship_timed_effects_step on both sides and clears both flag bytes.
 */

static inline void weaken_gauge(ShipBattleEndRoundGauge *gauge)
{
    s32 i;

    gauge->attack_1C = (s16)(gauge->attack_1C / 1.5);
    gauge->defense_20 = (s16)(gauge->defense_20 / 1.5);
    gauge->speed_40 = (s16)(gauge->speed_40 / 1.5);
    for (i = 0; i < 5; i++) {
        gauge->entries_76[i].value_00 = (s16)(gauge->entries_76[i].value_00 / 1.5);
        if (gauge->entries_76[i].extra_04 != -1) {
            gauge->entries_76[i].extra_04 = (s16)(gauge->entries_76[i].extra_04 / 1.5);
        }
    }
}

void ship_battle_end_round(void)
{
    ShipBattleEndRoundParty *party;
    u8 *block;
    u8 flags;

    party = ship_party_record();
    block = ship_side_records();
    flags = ship_battle_table->party_effects;
    party->current_08 += party->gain_0C;
    if (flags & 0x40) {
        party->current_08 += party->gain_0C;
    }
    if (party->current_08 > party->max_06) {
        party->current_08 = party->max_06;
    }
    if (ship_battle_table->party_effects & 1) {
        weaken_gauge((ShipBattleEndRoundGauge *)HOST(ship_battle_table->party_ship));
    }
    if (ship_battle_table->enemy_effects & 1) {
        weaken_gauge((ShipBattleEndRoundGauge *)HOST(ship_battle_table->enemy_ship));
    }
    ship_timed_effects_step((u8 *)party + 0x238, 0);
    ship_timed_effects_step(block, 1);
    ship_battle_table->party_effects = 0;
    ship_battle_table->enemy_effects = 0;
}

/* --- 0x80144A7C: count down the four timed effect groups --- */

/*
 * ship_timed_effects_step: count down the four timed effect groups.
 *
 * Game: decrements the timers at +0x50 to +0x56 and clears each group's flag at zero.
 * In: as the decompiled source.
 * Out: none.
 * Side effects: writes the record.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_timed_effects_step(ShipTimedEffectsStepState *state, int mode)
{
    s16 *flags;

    if (mode == 0) {
        flags = &ship_battle_table->party_status;
    } else {
        flags = &ship_battle_table->enemy_status;
    }

    if (state->timer_50 > 0) {
        state->timer_50 -= 1;
        if (state->timer_50 == 0) {
            *flags &= ~0x1;
            state->value_1C -= state->delta_1E;
            state->delta_1E = 0;
            state->value_76 -= state->delta_78;
            state->delta_78 = 0;
            state->value_98 -= state->delta_9A;
            state->delta_9A = 0;
            state->value_BA -= state->delta_BC;
            state->delta_BC = 0;
            state->value_DC -= state->delta_DE;
            state->delta_DE = 0;
            state->value_FE -= state->delta_100;
            state->delta_100 = 0;
        }
    }

    if (state->timer_52 > 0) {
        state->timer_52 -= 1;
        if (state->timer_52 == 0) {
            *flags &= ~0x2;
            state->value_24 -= state->delta_26;
            state->delta_26 = 0;
        }
    }

    if (state->timer_54 > 0) {
        state->timer_54 -= 1;
        if (state->timer_54 == 0) {
            *flags &= ~0x4;
            state->value_1C -= state->delta_1E;
            state->delta_1E = 0;
            state->value_20 -= state->delta_22;
            state->delta_22 = 0;
            state->value_40 -= state->delta_42;
            state->delta_42 = 0;
            state->value_76 -= state->delta_78;
            state->delta_78 = 0;
            state->value_7A -= state->delta_7C;
            state->delta_7C = 0;
            state->value_98 -= state->delta_9A;
            state->delta_9A = 0;
            state->value_9C -= state->delta_9E;
            state->delta_9E = 0;
            state->value_BA -= state->delta_BC;
            state->delta_BC = 0;
            state->value_BE -= state->delta_C0;
            state->delta_C0 = 0;
            state->value_DC -= state->delta_DE;
            state->delta_DE = 0;
            state->value_E0 -= state->delta_E2;
            state->delta_E2 = 0;
            state->value_FE -= state->delta_100;
            state->delta_100 = 0;
            state->value_102 -= state->delta_104;
            state->delta_104 = 0;
        }
    }

    if (state->timer_56 > 0) {
        state->timer_56 -= 1;
        if (state->timer_56 == 0) {
            *flags &= ~0x8;
        }
    }
}

/* --- 0x80144CE4: resolve one slot after a play --- */

/*
 * ship_resolve_slot_after_play: resolve one slot after a play.
 *
 * Game: when the table is not busy scores the slot's card through ship_card_score_clash and stores
 *   the result and flags. The match table is ship_battle_table (card blocks at slot * 0x3E + 0x52,
 *   side flags at +0x29 and +0x2A).
 * In: as the decompiled source.
 * Out: none.
 * Side effects: writes the table.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_resolve_slot_after_play(s32 slot, s32 side)
{
    ShipTableRow *card;
    ShipTableRow *entry;
    s32 result;

    if (ship_battle_table->phase != 0) {
        return;
    }
    if (side == 0) {
        card = &ship_battle_table->rows[slot];
        ship_battle_table->rows[slot].result = ship_card_score_clash(card);
        if (card->sides[1].kind_00 == 3) {
            card->sides[1].flags_0E |= 2;
        }
        if (card->sides[0].kind_00 == 3) {
            card->sides[0].flags_0E |= 2;
        }
        entry = &ship_battle_table->rows[slot];
        if (entry->result == 1) {
            entry->sides[0].byte_16 = ship_battle_table->party_status;
            entry->sides[1].byte_16 = ship_battle_table->enemy_status;
            ship_party_play_card(slot);
            result = 0;
        } else {
            entry->sides[1].byte_16 = ship_battle_table->enemy_status;
            entry->sides[0].byte_16 = ship_battle_table->party_status;
            ship_apply_played_card(slot);
            result = 1;
        }
        ship_record_select_binary_mode(slot, 0);
    } else {
        entry = &ship_battle_table->rows[slot];
        if (entry->result == 1) {
            ship_apply_played_card(slot);
            result = 1;
            entry->sides[1].byte_17 = ship_battle_table->enemy_status;
            entry->sides[0].byte_17 = ship_battle_table->party_status;
        } else {
            ship_party_play_card(slot);
            result = 0;
            entry->sides[0].byte_17 = ship_battle_table->party_status;
            entry->sides[1].byte_17 = ship_battle_table->enemy_status;
        }
        ship_record_select_binary_mode(slot, 1);
    }
    ship_apply_slot_score(slot, result);
}

/* --- 0x80144E5C: empty update callback of the clock --- */

/* Empty update callback called by ship_battle_clock_step. */
/*
 * ship_clock_update_callback_empty: empty update callback of the clock.
 *
 * Game: ship_battle_clock_step calls it; does nothing.
 * In: none.
 * Out: none.
 * Side effects: none.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_clock_update_callback_empty(void) {
}

/* --- 0x80144E60: apply a ship battle's result --- */

static inline void reset_items(void)
{
    s32 i;

    for (i = 0; i < 3; i++) {
        battle_result.items[i].id = -1;
        battle_result.items[i].count = 0;
    }
}

static inline void copy_saved(u8 *saved)
{
    words_copy_block(((u8 *)&game_progress) + 0x714, saved + 0xE, 0x140);
    words_copy_block(((u8 *)&game_progress) + 0x994, saved + 0x14E, 0x78);
}

static inline void grant_items(void)
{
    s16 id;
    s32 i;
    s32 j;
    s8 *count;

    for (i = 0; i < 3; i++) {
        id = battle_result.items[i].id;
        if (id != -1) {
            count = &battle_result.items[i].count;
            for (j = 0; j < *count; j++) {
                inventory_add_item(id);
            }
        }
    }
}

/*
 * ship_battle_apply_result: apply a ship battle's result.
 *
 * Game: by the state's mode: mode 1 (a won ship battle) gives each crew member the
 *   experience divided among them, plus 1, adds the money to the party's gold and grants
 *   the drops; the other modes as the decompiled source.
 * In: the state (ship_battle_table: experience, money, drops).
 * Out: none.
 * Side effects: writes the party and results (battle_result: the experience and money the
 *   results screen shows). On the host, the experience each member gets and the money are
 *   scaled by the rate settings (src/features/cheats/rates.c), unchanged at 1x.
 * Confirmed: the decompiled source, which titles it so; the rate hooks: a run on
 *   the Mac (docs/cheats.md, "Rates")
 */
void ship_battle_apply_result(void)
{
    u8 *saved;
    s32 count;
    s32 k;

    saved = ship_party_record();
    switch (ship_battle_table->phase) {
    case 1: {
        s16 drop_id;
        s32 i;
        s32 gain;
        CharacterRecord *member;
        RewardMember *out;
        RewardMember *before;
        s32 j;
        s32 money;

        count = 0;
        for (k = 0; k < 4; k++) {
            battle_result.members[k].id = -1;
            if ((s8)saved[k] != -1) {
                count++;
            }
        }
        gain = ship_battle_table->experience / count + 1;
        /* skies: rates: each member's experience and the money, scaled by the rate
         * settings (unchanged at 1x, rates.c). */
        gain = skies_rates_exp(gain);
        battle_result.experience = gain;
        battle_result.unused = 0;
        money = skies_rates_gold(ship_battle_table->money);
        battle_result.money = money;
        *(s32 *)(((u8 *)&game_progress) + 0x34C) += money;
        reset_items();
        for (k = 0; k < 4; k++) {
            drop_id = ship_battle_table->drops[k].id;

            if (drop_id != -1) {
                for (j = 0; j < 3; j++) {
                    if (battle_result.items[j].id == drop_id) {
                        battle_result.items[j].count += ship_battle_table->drops[k].count;
                        j = 10;
                        break;
                    }
                }
                if (j != 10) {
                    for (j = 0; j < 3; j++) {
                        if (battle_result.items[j].id == -1) {
                            battle_result.items[j].id = drop_id;
                            battle_result.items[j].count = ship_battle_table->drops[k].count;
                            break;
                        }
                    }
                }
            }
        }
        battle_result.mode = 2;
        battle_result.experience_table = growth_tables;
        before = arena_allocate_tracked(sizeof(battle_result.members));
        ship_summary_write_back_party();
        for (i = 0; i < 4; i++) {
            s32 id = *(s8 *)(((u8 *)&game_progress) + 0x328 + i);

            if (id == -1) {
                break;
            }
            member = (CharacterRecord *)(((u8 *)&game_progress) + id * 0x5C);
            out = &battle_result.members[i];
            out->id = id;
            out->active = 1;
            out->level = member->level;
            out->experience = member->exp;
            out->reference = *(s32 *)(((u8 *)&party_derived_stats) + id * 0x78 + 0x18);
            before[i].stats[0] = member->stats_3A[0];
            before[i].stats[1] = member->stats_3A[1];
            before[i].stats[2] = member->stats_3A[2];
            before[i].stats[3] = member->stats_3A[3];
            before[i].stats[4] = member->stats_3A[4];
            before[i].stats[5] = member->max_hp;
            before[i].stats[8] = member->max_mp;
            before[i].stats[7] = member->max_spirit;
            before[i].stats[6] = member->spirit;
            party_member_set_experience(id, member->exp + gain);
            out->stats[0] = member->stats_3A[0] - before[i].stats[0];
            out->stats[1] = member->stats_3A[1] - before[i].stats[1];
            out->stats[2] = member->stats_3A[2] - before[i].stats[2];
            out->stats[3] = member->stats_3A[3] - before[i].stats[3];
            out->stats[4] = member->stats_3A[4] - before[i].stats[4];
            out->stats[5] = member->max_hp - before[i].stats[5];
            out->stats[8] = member->max_mp - before[i].stats[8];
            out->stats[7] = member->max_spirit - before[i].stats[7];
            out->stats[6] = member->spirit - before[i].stats[6];
        }
        arena_free_list0_clone(before);
        party_refresh_summary();
        copy_saved(saved);
        grant_items();
        break;
    }
    case 3:
    case 4:
        break;
    default: {
        s32 i;

        count = 0;
        for (k = 0; k < 4; k++) {
            battle_result.members[k].id = -1;
            if ((s8)saved[k] != -1) {
                count++;
            }
        }
        battle_result.experience = 0;
        battle_result.unused = 0;
        battle_result.money = 0;
        reset_items();
        battle_result.mode = 2;
        battle_result.experience_table = growth_tables;
        ship_summary_write_back_party();
        for (i = 0; i < 4; i++) {
            s32 id = *(s8 *)(((u8 *)&game_progress) + 0x328 + i);
            CharacterRecord *member;
            RewardMember *out;

            if (id == -1) {
                break;
            }
            member = (CharacterRecord *)(((u8 *)&game_progress) + id * 0x5C);
            out = &battle_result.members[i];
            out->id = id;
            out->active = 1;
            out->level = member->level;
            out->experience = member->exp;
            out->reference = *(s32 *)(((u8 *)&party_derived_stats) + id * 0x78 + 0x18);
            out->level = member->level;
            out->stats[0] = 0;
            out->stats[1] = 0;
            out->stats[2] = 0;
            out->stats[3] = 0;
            out->stats[4] = 0;
            out->stats[5] = 0;
            out->stats[8] = 0;
            out->stats[7] = 0;
            out->stats[6] = 0;
        }
        copy_saved(saved);
        break;
    }
    }
    arena_free_list0_clone(ship_battle_table);
}

/* --- 0x801453D0: create the ship-battle table --- */

/*
 * Departure from the decomp: the 0xAB4-byte
 * table ship_battle_table keeps its retail layout (ship_table.h), because about 45 decomp
 * units read it at raw retail offsets. The decomp declares its two side pointers as
 * `u8 *` at +0x20/+0x24, so on the host they filled +0x20..+0x2F and `setting_28` landed
 * at +0x30, where the count byte at retail +0x28 (ship_deal_next_card, ship_round_pull_pending_records, ship_ai_evaluate_rule)
 * read the low byte of the second pointer. They are guest addresses here, and the
 * setting is stored at +0x28.
 * Port rule: preserve retail ABI and data assumptions; decision 0008 (see
 * the development notes).
 *
 * Allocates the table, copies byte +0x2D4 of party_derived_stats into +0x28, clears the
 * phase, the two words at +0x18/+0x1C and the four bonus pairs, points the sides at
 * the party's ship (party record +0x238) and the enemy's, and clears the battle state
 * ship_card_play_kind. On the host it then tells --easy-battles the ship battle has started.
 */

/*
 * ship_battle_create_table: creates the ship-battle table when a ship battle starts.
 *
 * Game: the start of each ship battle (route 500 and up); the first, against the
 *   Blackbeard, sets it up three times, once per phase.
 * In: none used; the party record (+0x238, the party's ship) and party_derived_stats +0x2D4.
 * Out: nothing.
 * Side effects: allocates the 0xAB4-byte table ship_battle_table (retail layout), points +0x20 and
 *   +0x24 at the two ships, clears the battle state ship_card_play_kind; on the host tells
 *   --easy-battles a ship battle started.
 * Confirmed: the first ship battle plays through to Baltor's last line in the port (PR #85,
 *   #91; docs/game/ship-battles.md, "Starting one"; docs/cheats.md, "Easy battles").
 */
void ship_battle_create_table(void *unused)
{
    ship_battle_table = arena_allocate_counted_flagged_list0(1, SHIP_TABLE_SIZE);
    ship_battle_table->count_28 = ((u8 *)&party_derived_stats)[0x2D4];
    ship_battle_table->phase = 0;
    ship_battle_table->experience = 0;
    ship_battle_table->money = 0;
    ship_battle_table->drops[0].id = -1;
    ship_battle_table->drops[0].count = 0;
    ship_battle_table->drops[1].id = -1;
    ship_battle_table->drops[1].count = 0;
    ship_battle_table->drops[2].id = -1;
    ship_battle_table->drops[2].count = 0;
    ship_battle_table->drops[3].id = -1;
    ship_battle_table->drops[3].count = 0;
    {
        u8 *values = ship_party_record();
        u8 *other = ship_side_records();

        ship_battle_table->party_ship = GUEST(values + 0x238);
        ship_battle_table->enemy_ship = GUEST(other);
    }
    ship_card_play_kind = 0;
    skies_easy_battles_ship_set_up(); /* host: --easy-battles (src/features/cheats/easy_battles.c) */
}

/* --- 0x8014549C: build the selected side's entry list --- */

static inline void copy_entry(ShipTablePlay *dst, const ShipTablePlay *src) {
    dst->kind_00 = src->kind_00;
    dst->side_01 = src->side_01;
    dst->byte_02 = src->byte_02;
    dst->byte_03 = src->byte_03;
    dst->byte_04 = src->byte_04;
    dst->byte_05 = src->byte_05;
    dst->byte_06 = src->byte_06;
    dst->value_08 = src->value_08;
    dst->state_07 = src->state_07;
    dst->value_0A = src->value_0A;
    dst->value_0C = src->value_0C;
}

/*
 * ship_side_entry_list_build: build the selected side's entry list.
 *
 * Game: picks one of the two selected records and treats the two 144-byte lists as own and
 *   opposite side by mode.
 * In: as the decompiled source.
 * Out: none.
 * Side effects: writes the list.
 * Confirmed: the decompiled source, which titles it so; not traced in a run
 */
void ship_side_entry_list_build(s32 index, s32 mode)
{
    ShipTableCard *selected;
    ShipTableScore *dst;
    ShipTableScore *source;
    ShipTableScore *other;
    s32 count;
    s32 i;

    count = 0;
    dst = &ship_battle_table->score_A24;
    if (mode == 0) {
        selected = &ship_battle_table->rows[index].sides[0];
        source = &ship_battle_table->scores_124[index];
        other = &ship_battle_table->scores_5A4[index];
    } else {
        selected = &ship_battle_table->rows[index].sides[1];
        source = &ship_battle_table->scores_5A4[index];
        other = &ship_battle_table->scores_124[index];
    }

    switch ((s8)selected->kind_00) {
    case 0:
        dst->plays[0].kind_00 = selected->kind_00;
        count = 1;
        dst->plays[0].side_01 = selected->byte_01;
        dst->plays[0].byte_02 = selected->slot_02;
        dst->plays[0].byte_03 = selected->element_03;
        dst->plays[0].byte_04 = selected->type_05;
        dst->plays[0].byte_05 = selected->index_06;
        dst->plays[0].byte_06 = selected->byte_09;
        dst->plays[0].value_08 = selected->value_0C;
        dst->plays[0].value_0A = selected->value_14;
        dst->plays[0].value_0C = 0;
        dst->plays[0].state_07 = source->plays[0].state_07;
        break;
    case -1:
    case 3:
    case 6:
        dst->plays[0].kind_00 = selected->kind_00;
        count = 1;
        dst->plays[0].side_01 = selected->byte_01;
        dst->plays[0].byte_02 = selected->slot_02;
        dst->plays[0].byte_03 = selected->element_03;
        dst->plays[0].byte_04 = selected->type_05;
        dst->plays[0].byte_05 = selected->index_06;
        dst->plays[0].byte_06 = selected->byte_09;
        dst->plays[0].value_08 = selected->value_0C;
        dst->plays[0].value_0A = selected->value_14;
        dst->plays[0].value_0C = 0;
        break;
    case 4:
        if (selected->type_05 == 2) {
            dst->plays[0].kind_00 = selected->kind_00;
            count = 1;
            dst->plays[0].side_01 = selected->byte_01;
            dst->plays[0].byte_02 = selected->slot_02;
            dst->plays[0].byte_03 = selected->element_03;
            dst->plays[0].byte_04 = selected->type_05;
            dst->plays[0].byte_05 = selected->index_06;
            dst->plays[0].byte_06 = selected->byte_09;
            dst->plays[0].value_08 = selected->value_0C;
            dst->plays[0].value_0A = selected->value_14;
            dst->plays[0].value_0C = 0;
            dst->plays[0].state_07 = 3;
        }
        break;
    case 1:
    case 2:
    case 5:
        break;
    }

    for (i = 0; i < 8; i++) {
        if ((s8)other->plays[i].kind_00 != 0) {
            if (i == index) {
                switch ((s8)selected->kind_00) {
                case -1: case 3: case 6: break;
                default:
                    copy_entry(&dst->plays[count], &other->plays[i]);
                    count++;
                    break;
                }
            } else {
                copy_entry(&dst->plays[count], &other->plays[i]);
                count++;
            }
        }
    }

    {
        Values *values = ship_party_record();
        dst->count_00 = count;
        dst->value_02 = source->value_02;
        if (dst->value_02 > values->total - values->spent) {
            dst->value_02 = values->total - values->spent;
        }
        dst->value_08 = source->value_08;
        dst->value_0C = other->value_0C;
    }
}

/* --- 0x801457C4: select a two-way mode for an indexed record --- */

/*
 * ship_record_select_binary_mode: select a two-way mode for an indexed record.
 *
 * Game: reads the record state, optionally reversed, and sets the mode.
 * In: as the decompiled source.
 * Out: none.
 * Side effects: writes the record.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_record_select_binary_mode(int index, int reverse) {
    if (reverse == 0) {
        if (ship_battle_table->rows[index].result == 1) {
            ship_side_entry_list_build(index, 0);
        } else {
            ship_side_entry_list_build(index, 1);
        }
    } else {
        if (ship_battle_table->rows[index].result == 1) {
            ship_side_entry_list_build(index, 1);
        } else {
            ship_side_entry_list_build(index, 0);
        }
    }
}

/* --- 0x80145844: evaluate a battle AI rule --- */

/*
 * Departure from the decomp: the ship-battle
 * table ship_battle_table keeps its retail layout (ship_table.h), so its side pointers at
 * +0x20/+0x24 are guest addresses, read through HOST(). The decomp's second view of the
 * table (`ShipAiEvaluateRuleParty`) declares them host pointers at +0x20/+0x28, which only
 * agreed with ship_battle_create_table's host view; its first view already has the count at +0x28 and
 * the 0x3E-byte card rows at +0x2C.
 * Port rule: preserve retail ABI and data assumptions; decision 0008 (see
 * the development notes).
 *
 * Selects rules[slot][target] from the loaded AI rule blob ship_ai_rules (row 0 when the
 * blob starts with the -2 marker), tests the rule by kind (a side's hull percentage, the
 * party level, a random roll, card elements, ids and states, the attacker count) and
 * returns the rule's pass or fail values.
 */

extern int skies_ship_rules_row(const void *rules, int row); /* src/formats/battle_data.c */

static inline s32 element_kind(s32 value)
{
    s32 kind;

    switch (value) {
    case 0:
        kind = 4;
        break;
    case 1:
        kind = 5;
        break;
    case 2:
        kind = 6;
        break;
    case 3:
        kind = 3;
        break;
    default:
        kind = -1;
        break;
    }
    return kind;
}

/*
 * ship_ai_evaluate_rule: pick the enemy ship's play for one round.
 *
 * Game: decides what the enemy ship does in a round of a ship-battle turn (cannon, magic,
 *   focus or guard, with which weapon), from the route's rule file.
 * In: slot, the turn (ship_rule_turn); target, the round; the rules ship_ai_rules (in host
 *   order, ship_route_file_load); the ship-battle table ship_battle_table.
 * Out: the rule's pass or fail play, four s16: {kind, weapon unit, skill, rounds ahead}.
 * Side effects: kind 3 draws a random number (game_rand).
 * Confirmed: session 37's Vigoro battle (2026-11-17, docs/game/ship-battles.md): r530a.tec's
 *   rule [0][0] gives {cannon, unit 3, -1, 0}; read big-endian it gave unit 0x300. Route 520
 *   (session 34) picks turn 2 of r520a.tec's two rows: Dolphin read the arena after the file
 *   (cannon | none | cannon | cannon), which the port now reads from load_rules' tail.
 *
 * Departure from the decomp: the turn row goes through skies_ship_rules_row, which logs a
 * row past the end of the file and keeps a row inside the buffer load_rules allocates.
 * porting rules: "Retail bugs the port must handle" (no entry for this one;
 * docs/game/ship-battles.md, "Turn rows past the end of the file").
 */
s16 *ship_ai_evaluate_rule(s32 slot, s32 target)
{
    ShipAiEvaluateRuleRule (*rules)[4];
    ShipAiEvaluateRuleRule *rule;
    ShipBattleTable *table;
    ShipApplySlotScoreGauge *member;
    s32 matched;
    s32 value;
    s32 kind;
    s32 count;
    s32 i;
    s32 random;

    matched = 0;
    rules = ship_ai_rules;
    /* skies: a turn row past the file reads the tail load_rules gives it, as retail read
     * its arena there (route 520), and is logged; a row past even that is kept inside it */
    rule = &rules[skies_ship_rules_row(rules, slot)][target];
    for (i = 0; i <= slot; i++) {
        if (rules[0][0].kind_00 == -2) {
            rule = &rules[0][target];
            break;
        }
    }
    value = rule->value_02;
    switch (rule->kind_00) {
    case -1:
        matched = 1;
        break;
    case 0:
        member = (ShipApplySlotScoreGauge *)HOST(ship_battle_table->party_ship);
        if (member->current_18 * 100 / member->max_14 <= value) {
            matched = 1;
        }
        break;
    case 1:
        member = (ShipApplySlotScoreGauge *)HOST(ship_battle_table->enemy_ship);
        if (member->current_18 * 100 / member->max_14 <= value) {
            matched = 1;
        }
        break;
    case 2:
        if (((ShipAiEvaluateRuleStats * (*)(void))ship_party_record)()->level_08 <= value) {
            matched = 1;
        }
        break;
    case 3:
        random = game_rand();
        if (random % 100 <= value) {
            matched = 1;
        }
        break;
    case 4:
        kind = element_kind(value);
        if (target != 0 && ship_battle_table->rows[target - 1].sides[1].kind_00 == kind) {
            matched = 1;
        }
        break;
    case 5:
        kind = element_kind(value);
        if ((s8)ship_battle_table->rows[target].sides[0].kind_00 == kind) {
            matched = 1;
        }
        break;
    case 6:
        table = ship_battle_table;
        count = table->count_28;
        for (i = 0; i < count; i++) {
            if (table->rows[i].sides[0].value_14 == 0x68) {
                matched = 1;
                break;
            }
        }
        break;
    case 7:
        table = ship_battle_table;
        count = table->count_28;
        for (i = 0; i < count; i++) {
            if (table->rows[i].sides[0].type_05 == 3) {
                matched = 1;
                break;
            }
        }
        break;
    case 8:
        i = count = 0;
        table = ship_battle_table;
        for (; i <= target; i++) {
            if (table->rows[i].sides[0].value_14 == 0x6B) {
                if (table->rows[i].sides[0].kind_00 == 4) {
                    switch (table->rows[i].sides[0].type_05) {
                    case 0:
                    case 3:
                        if (i == target) {
                            count++;
                        }
                        continue;
                    case 1:
                        if (table->rows[i].sides[0].target_08 >= target) {
                            count++;
                        }
                        continue;
                    case 2:
                        if (table->rows[i].sides[0].target_08 == target) {
                            count++;
                        }
                        continue;
                    default:
                        continue;
                    }
                }
                if (i == target) {
                    count++;
                }
            }
        }
        if (count >= 3) {
            matched = 1;
        }
        break;
    case 9:
        table = ship_battle_table;
        if (table->rows[target].sides[0].type_05 == 3) {
            matched = 1;
            break;
        }
        i = count = 0;
        for (; i <= target; i++) {
            if (table->rows[i].sides[0].value_14 == 0x6B) {
                if (table->rows[i].sides[0].kind_00 == 4) {
                    switch (table->rows[i].sides[0].type_05) {
                    case 0:
                    case 3:
                        if (i == target) {
                            count++;
                        }
                        continue;
                    case 1:
                        if (table->rows[i].sides[0].target_08 >= target) {
                            count++;
                        }
                        continue;
                    case 2:
                        if (table->rows[i].sides[0].target_08 == target) {
                            count++;
                        }
                        continue;
                    default:
                        continue;
                    }
                }
                if (i == target) {
                    count++;
                }
            }
        }
        if (count >= 2) {
            matched = 1;
        }
        break;
    }
    if (matched == 1) {
        return rule->pass_04;
    }
    return rule->fail_0C;
}

/* --- 0x80145CA4: test whether a status counter is positive --- */

/* Returns 1 when the status counter selected by `kind` (2/3/8/12 ->
   +0x52/+0x50/+0x54/+0x56) of the chosen record is positive. */
/*
 * ship_status_counter_positive: test whether a status counter is positive.
 *
 * Game: picks the party stats (mode 0) or a side record and maps kinds 2, 3, 8 and 12 to their
 *   halfwords.
 * In: as the decompiled source.
 * Out: 1 or 0.
 * Side effects: none.
 * Confirmed: read from the decompiled source; not traced in a run
 */
int ship_status_counter_positive(int mode, int index, int kind)
{
    int result = 0;
    ShipStatusCounterPositiveRecord *record;

    if (mode == 0) {
        record = (ShipStatusCounterPositiveRecord *)(ship_party_record() + 0x238);
    } else {
        record = (ShipStatusCounterPositiveRecord *)(ship_side_records() + index * 0x10C);
    }

    switch (kind) {
    case 2:
        if (record->field_52 > 0) {
            result = 1;
        }
        break;
    case 3:
        if (record->field_50 > 0) {
            result = 1;
        }
        break;
    case 8:
        if (record->field_54 > 0) {
            result = 1;
        }
        break;
    case 0x0C:
        if (record->field_56 > 0) {
            result = 1;
        }
        break;
    }

    return result;
}

/* --- 0x80145D84: the roll to run from a ship battle --- */

int ship_roll_run_away(ShipTablePlay *result, Value *first, Value *second) {
    int threshold;
    int value;

    threshold = 0x50 - second->value_24 + first->value_24;
    value = game_rand() % 100;
    if (threshold >= value) {
        result->state_07 = 1;
        return 1;
    }
    result->state_07 = 0;
    return 0;
}

/* --- 0x80145E0C: roll whether a card action misses --- */

/*
 * Departure from the decomp: the
 * ship-battle table ship_battle_table keeps its retail layout (ship_table.h), so its side
 * pointers at +0x20/+0x24 are guest addresses, read through HOST(), and the 0x3E-byte
 * card rows start at retail +0x2C, where ship_resolve_slot_after_play and the other row readers find them.
 * The decomp declares the sides as host pointers, which moved `slots_2C` to host +0x34.
 * Port rule: preserve retail ABI and data assumptions; decision 0008 (see
 * the development notes).
 *
 * Side 0 takes the party ship's skill rate (+0x7A of its 0x22-byte entry) against the
 * enemy's +0x40 defense and the row's +0x08 power; side 1 takes the enemy art's rate
 * (ship_templates) against the party ship's defense and the row's +0x06 power. A rate of
 * -1, or a random roll above the power-scaled chance, marks the action (+0x07 = 1) and
 * returns 1; otherwise it clears the mark and returns 0.
 */

/* Combatant stats; 0x22-byte skill entries start at +0x76 (rate at entry +4). */

s32 ship_roll_card_miss(ShipTablePlay *action, s32 index)
{
    s32 power;
    s32 rate;
    s32 defense;
    s32 chance;

    if (action->side_01 == 0) {
        rate = *(s16 *)((u8 *)HOST(ship_battle_table->party_ship) + action->byte_05 * 0x22 + 0x7A);
        defense = ((ShipRollCardMissStats *)HOST(ship_battle_table->enemy_ship))->defense_40;
        power = ship_battle_table->rows[index].value_08;
    } else {
        rate = ship_templates[action->byte_03].weapons[action->byte_05].hit;
        defense = ((ShipRollCardMissStats *)HOST(ship_battle_table->party_ship))->defense_40;
        power = ship_battle_table->rows[index].value_06;
    }
    if (rate == -1) {
        action->state_07 = 1;
        return 1;
    }
    chance = (100 - rate + defense) / 2;
    power = power * chance;
    if (game_rand() % 100 > power / 10) {
        action->state_07 = 1;
        return 1;
    }
    action->state_07 = 0;
    return 0;
}

/* --- 0x80145F50: roll a table percentage for a record and mark it --- */

/*
 * ship_roll_table_percentage: roll a table percentage for a record and mark it.
 *
 * Game: rolls 0 to 99 against the threshold of the record's mode and writes the state on success.
 * In: as the decompiled source.
 * Out: as the decompiled source.
 * Side effects: writes the record; draws a random number.
 * Confirmed: read from the decompiled source; not traced in a run
 */
int ship_roll_table_percentage(s8 *card, int index) {
    int threshold;
    int value;

    value = game_rand() % 100;
    if (card[1] == 0) {
        u8 *entry = ((u8 *)&game_progress);

        entry += card[3] * 0x5C;
        threshold = *(s16 *)(entry + 0x40);
    } else {
        const u8 *entry = ((const u8 *)&ship_templates);

        entry += card[3] * 0x78;
        threshold = *(const s16 *)(entry + 0x20);
    }

    if (value <= threshold) {
        card[7] = 2;
        return 1;
    }
    return 0;
}

/* --- 0x80146000: process the command records 0x64 to 0x75 --- */

/*
 * ship_command_records_process_64_75: process the command records 0x64 to 0x75.
 *
 * Game: remaps codes 0x23 and 0x30, checks the mode flag, gates through ship_roll_card_miss and
 *   applies the percentage thresholds.
 * In: as the decompiled source.
 * Out: none.
 * Side effects: writes the records.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_command_records_process_64_75(s8 *record, s32 index) {
    s32 code;
    s32 dispatch_index;
    s32 limit;
    s32 percent;
    s32 threshold;
    u8 *state;
    s8 subtype;
    s16 state_kind;

    code = *(s16 *)(record + 0x0A);
    switch (code) {
    case 0x23:
        code = 0x67;
        break;
    case 0x30:
        code = 0x75;
        break;
    }

    if (code >= 0x64 && code < 0x76) {
        switch (record[0]) {
        case 5:
            if (record[1] == 0) {
                state = (u8 *)&ship_battle_table->party_status;
            } else {
                state = (u8 *)&ship_battle_table->enemy_status;
            }
            if ((*(s16 *)state) & 8) {
                record[7] = 0;
                return;
            }
            break;
        case 4:
            subtype = record[4];
            if (subtype != 2 && subtype != 1) {
                break;
            }

            state_kind = ship_battle_table->rows[index].result;
            if (record[1] == 0) {
                if (state_kind == 1) {
                    limit = (s32)ship_route_entry->value_34;
                } else {
                    limit = (s32)ship_route_entry->value_38;
                }
            } else {
                if (state_kind == 2) {
                    limit = (s32)ship_route_entry->value_3C;
                } else {
                    limit = (s32)ship_route_entry->value_40;
                }
            }

            if (subtype == 2) {
                if (ship_roll_card_miss(record, index) != 0) {
                    percent = game_rand() % 100;
                    if (record[1] == 0) {
                        threshold = ((s16 (*)[0x2E])&game_progress)[(s8)record[3]][0x20];
                    } else {
                        threshold = ship_templates[(s8)record[3]].will;
                    }
                    if (percent <= threshold) {
                        record[7] = 2;
                    }
                }
            } else {
                if (limit & 1) {
                    record[7] = 4;
                    return;
                }
                if (ship_roll_card_miss(record, index) != 0) {
                    percent = game_rand() % 100;
                    if (record[1] == 0) {
                        threshold = ((s16 (*)[0x2E])&game_progress)[(s8)record[3]][0x20];
                    } else {
                        threshold = ship_templates[(s8)record[3]].will;
                    }
                    if (percent <= threshold) {
                        record[7] = 2;
                    }
                }
            }
            break;
        }

        dispatch_index = code - 0x64;
        card_effect_handlers[dispatch_index](record, index);
    }
}

/* --- 0x801462D0: apply a selector's amount to a state entry --- */

/*
 * ship_card_apply_selector_amount: apply a selector's amount to a state entry.
 *
 * Game: picks the entry by the selector's index, takes the amount of kinds 1, 2, 5 and 7 from
 *   their tables and clamps the byte.
 * In: as the decompiled source.
 * Out: none.
 * Side effects: writes the entry.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_card_apply_selector_amount(s8 *selector) {
    s32 amount;
    s8 *entry;
    u8 *state;

    state = ship_party_record();
    entry = (s8 *)(state + ((s32)selector[2] * 0x1C) + 0x1C6);

    switch (selector[0]) {
    case 5:
        amount = magic_records[*(s16 *)(selector + 8)].ship_power;
        break;
    case 1:
        amount = ((s16 *)&ship_item_records)[(*(s16 *)(selector + 8) * 0x12) - 0x21B2];
        break;
    case 2:
        amount = item_records[*(s16 *)(selector + 8) - 0xF0].power;
        break;
    case 7:
        amount = crew_records[*(s16 *)(selector + 8)].power;
        break;
    }

    entry[0x0E] += amount;
    if (entry[0x0E] > entry[0x0D]) {
        entry[0x0E] = entry[0x0D];
    }
}

/* --- 0x801463E4: card effect handler 14: set side flag 0x40 --- */

/*
 * Card effect handler 14 (card_effect_handlers): sets flag 0x40 on the card's
 * side (+0x29 player / +0x2A enemy); ship_battle_end_round doubles crew gain on it.
 */
/*
 * ship_card_effect_side_flag_40: card effect handler 14: set side flag 0x40.
 *
 * Game: sets the bit in the flag byte of the card's side. The match table is ship_battle_table (card
 *   blocks at slot * 0x3E + 0x52, side flags at +0x29 and +0x2A).
 * In: the card.
 * Out: none.
 * Side effects: writes the table.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_card_effect_side_flag_40(void* object) {
    if ((signed char)((unsigned char*)object)[1] == 0) {
        ship_battle_table->party_effects |= 0x40;
    } else {
        ship_battle_table->enemy_effects |= 0x40;
    }
}

/* --- 0x80146418: card effect handler 13: set side flag 0x20 --- */

/*
 * Card effect handler 13 (card_effect_handlers): sets flag 0x20 on the card's
 * side (+0x29 player / +0x2A enemy).
 */
/*
 * ship_card_effect_side_flag_20: card effect handler 13: set side flag 0x20.
 *
 * Game: sets the bit in the flag byte of the card's side. The match table is ship_battle_table (card
 *   blocks at slot * 0x3E + 0x52, side flags at +0x29 and +0x2A).
 * In: the card.
 * Out: none.
 * Side effects: writes the table.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_card_effect_side_flag_20(void* object) {
    if ((signed char)((unsigned char*)object)[1] == 0) {
        ship_battle_table->party_effects |= 0x20;
    } else {
        ship_battle_table->enemy_effects |= 0x20;
    }
}

/* --- 0x8014644C: card effect handler 12: set side flag 0x10 --- */

/*
 * Card effect handler 12 (card_effect_handlers): sets flag 0x10 on the card's
 * side (+0x29 player / +0x2A enemy).
 */
/*
 * ship_card_effect_side_flag_10: card effect handler 12: set side flag 0x10.
 *
 * Game: sets the bit in the flag byte of the card's side. The match table is ship_battle_table (card
 *   blocks at slot * 0x3E + 0x52, side flags at +0x29 and +0x2A).
 * In: the card.
 * Out: none.
 * Side effects: writes the table.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_card_effect_side_flag_10(void* object) {
    if ((signed char)((unsigned char*)object)[1] == 0) {
        ship_battle_table->party_effects |= 0x10;
    } else {
        ship_battle_table->enemy_effects |= 0x10;
    }
}

/* --- 0x80146480: card effect handler 11: set side flag 0x08 --- */

/*
 * Card effect handler 11 (card_effect_handlers): sets flag 0x08 on the card's
 * side (+0x29 player / +0x2A enemy); ship_card_score_clash reads the player bit.
 */
/*
 * ship_card_effect_side_flag_08: card effect handler 11: set side flag 0x08.
 *
 * Game: sets the bit in the flag byte of the card's side. The match table is ship_battle_table (card
 *   blocks at slot * 0x3E + 0x52, side flags at +0x29 and +0x2A).
 * In: the card.
 * Out: none.
 * Side effects: writes the table.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_card_effect_side_flag_08(void* object) {
    if ((signed char)((unsigned char*)object)[1] == 0) {
        ship_battle_table->party_effects |= 8;
    } else {
        ship_battle_table->enemy_effects |= 8;
    }
}

/* --- 0x801464B4: card effect handler 10: set side flag 0x04 unless the card state is 0 or 4 --- */

/*
 * Card effect handler 10 (card_effect_handlers): unless the card state (byte 7)
 * is 0 or 4, sets flag 0x04 on the card's side (+0x29 / +0x2A).
 */
/*
 * ship_card_effect_side_flag_04: card effect handler 10: set side flag 0x04 unless the card state is 0 or 4.
 *
 * Game: sets the bit in the flag byte of the card's side. The match table is ship_battle_table (card
 *   blocks at slot * 0x3E + 0x52, side flags at +0x29 and +0x2A).
 * In: the card.
 * Out: none.
 * Side effects: writes the table.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_card_effect_side_flag_04(s8* card) {
    s8 value = card[7];

    /* card state byte 7 */
    if (value == 0) {
        return;
    }
    if (value == 4) {
        return;
    }

    if (card[1] == 0) {
        ship_battle_table->party_effects |= 4;
    } else {
        ship_battle_table->enemy_effects |= 4;
    }
}

/* --- 0x80146500: card effect handler 9: set side flag 0x02 unless the card state is 0 or 4 --- */

/*
 * Card effect handler 9 (card_effect_handlers): unless the card state (byte 7)
 * is 0 or 4, sets flag 0x02 on the card's side; ship_card_effect_accumulate_damage skips damage
 * against a side with this flag.
 */
/*
 * ship_card_effect_side_flag_02: card effect handler 9: set side flag 0x02 unless the card state is 0 or 4.
 *
 * Game: sets the bit in the flag byte of the card's side. The match table is ship_battle_table (card
 *   blocks at slot * 0x3E + 0x52, side flags at +0x29 and +0x2A).
 * In: the card.
 * Out: none.
 * Side effects: writes the table.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_card_effect_side_flag_02(s8* card) {
    s8 value = card[7];

    /* card state byte 7 */
    if (value == 0) {
        return;
    }
    if (value == 4) {
        return;
    }

    if (card[1] == 0) {
        ship_battle_table->party_effects |= 2;
    } else {
        ship_battle_table->enemy_effects |= 2;
    }
}

/* --- 0x8014654C: card effect handler 8: boost a side's gauge by half --- */

#define SHIP_CARD_EFFECT_BOOST_GAUGE_SCALE_FIELD(base, index)                   \
    do {                                           \
        s32 value = (base)[index];                 \
        s32 adjusted = (u32)value >> 31;           \
        adjusted += value;                         \
        (base)[index] = value + (adjusted >> 1);   \
    } while (0)

/*
 * Departure from the decomp: the ship-battle table ship_battle_table keeps its retail layout (ship_table.h),
 * so its side pointers at +0x20/+0x24 are guest addresses, read through HOST(), and the
 * side flag bytes it sets are the retail +0x29/+0x2A that ship_battle_end_round and ship_card_effect_accumulate_damage
 * read. The decomp loads `*(s16 **)(table + 0x24)`, eight bytes from the second side
 * word into the count and flag bytes at +0x28, a torn pointer, and under the host view
 * the flag bytes sat inside the second side pointer.
 * Port rule: preserve retail ABI and data assumptions; decision 0008 (see
 * the development notes).
 *
 * Card effect handler 8 (card_effect_handlers): once per round (flag bit 0), multiplies 13
 * gauge halfwords of the card's side by 1.5; ship_battle_end_round divides them back at round
 * end. Byte 7 reports whether it applied.
 */

void ship_card_effect_boost_gauge(s8* card) {
    s32 flag;
    s16* values;

    card[7] = 0;

    if (card[1] == 0) {
        flag = ship_battle_table->party_effects;
        if (flag & 1) {
            return;
        }

        /* player side: boost applied this round */
        ship_battle_table->party_effects = flag | 1;
        values = (s16*)SHIP_TABLE_SIDE_20(ship_battle_table);
        card[7] = 1;
        /* +0x1C, +0x20, +0x40, then value/extra of five 0x22-byte entries */
        SHIP_CARD_EFFECT_BOOST_GAUGE_SCALE_FIELD(values, 0x0E);
        SHIP_CARD_EFFECT_BOOST_GAUGE_SCALE_FIELD(values, 0x10);
        SHIP_CARD_EFFECT_BOOST_GAUGE_SCALE_FIELD(values, 0x20);
        SHIP_CARD_EFFECT_BOOST_GAUGE_SCALE_FIELD(values, 0x3B);
        SHIP_CARD_EFFECT_BOOST_GAUGE_SCALE_FIELD(values, 0x3D);
        SHIP_CARD_EFFECT_BOOST_GAUGE_SCALE_FIELD(values, 0x4C);
        SHIP_CARD_EFFECT_BOOST_GAUGE_SCALE_FIELD(values, 0x4E);
        SHIP_CARD_EFFECT_BOOST_GAUGE_SCALE_FIELD(values, 0x5D);
        SHIP_CARD_EFFECT_BOOST_GAUGE_SCALE_FIELD(values, 0x5F);
        SHIP_CARD_EFFECT_BOOST_GAUGE_SCALE_FIELD(values, 0x6E);
        SHIP_CARD_EFFECT_BOOST_GAUGE_SCALE_FIELD(values, 0x70);
        SHIP_CARD_EFFECT_BOOST_GAUGE_SCALE_FIELD(values, 0x7F);
        SHIP_CARD_EFFECT_BOOST_GAUGE_SCALE_FIELD(values, 0x81);
        return;
    }

    flag = ship_battle_table->enemy_effects;
    if (flag & 1) {
        return;
    }

    /* enemy side */
    ship_battle_table->enemy_effects = flag | 1;
    values = (s16*)SHIP_TABLE_SIDE_24(ship_battle_table);
    card[7] = 1;
    SHIP_CARD_EFFECT_BOOST_GAUGE_SCALE_FIELD(values, 0x0E);
    SHIP_CARD_EFFECT_BOOST_GAUGE_SCALE_FIELD(values, 0x10);
    SHIP_CARD_EFFECT_BOOST_GAUGE_SCALE_FIELD(values, 0x20);
    SHIP_CARD_EFFECT_BOOST_GAUGE_SCALE_FIELD(values, 0x3B);
    SHIP_CARD_EFFECT_BOOST_GAUGE_SCALE_FIELD(values, 0x3D);
    SHIP_CARD_EFFECT_BOOST_GAUGE_SCALE_FIELD(values, 0x4C);
    SHIP_CARD_EFFECT_BOOST_GAUGE_SCALE_FIELD(values, 0x4E);
    SHIP_CARD_EFFECT_BOOST_GAUGE_SCALE_FIELD(values, 0x5D);
    SHIP_CARD_EFFECT_BOOST_GAUGE_SCALE_FIELD(values, 0x5F);
    SHIP_CARD_EFFECT_BOOST_GAUGE_SCALE_FIELD(values, 0x6E);
    SHIP_CARD_EFFECT_BOOST_GAUGE_SCALE_FIELD(values, 0x70);
    SHIP_CARD_EFFECT_BOOST_GAUGE_SCALE_FIELD(values, 0x7F);
    SHIP_CARD_EFFECT_BOOST_GAUGE_SCALE_FIELD(values, 0x81);
}

/* --- 0x80146828: card effect: accumulate a card's damage --- */

/*
 * Departure from the decomp: the ship-battle table ship_battle_table keeps its retail layout (ship_table.h), so its side
 * pointers at +0x20/+0x24 are guest addresses, read through HOST(), the side flag bytes
 * are the retail +0x29/+0x2A that ship_card_effect_side_flag_02 sets, and the 0x3E-byte card rows start at
 * retail +0x2C. The decomp declares the sides as host pointers, which moved the flags to
 * host +0x31/+0x32 and `slots_2C` to host +0x34.
 * Port rule: preserve retail ABI and data assumptions; decision 0008 (see
 * the development notes).
 *
 * Picks the acting and the other side's stats by the selector's side, then by card kind
 * derives the power, the defense and the damage category (skills, spells, items and
 * specials), and adds ten times ship_card_damage_roll's roll to the selector's +0x0C total.
 */

void ship_card_effect_accumulate_damage(s8 *selector, s32 index)
{
    ShipCardEffectAccumulateDamageStats *self;
    ShipCardEffectAccumulateDamageStats *other;
    s8 side;
    s32 element;
    s32 power;
    s32 defense;
    s32 category;
    s32 id;

    /* Other categories leave power, defense and category unassigned; see
       */
    ship_party_record();
    side = selector[1];
    if (side == 0) {
        self = (ShipCardEffectAccumulateDamageStats *)HOST(ship_battle_table->party_ship);
        other = (ShipCardEffectAccumulateDamageStats *)HOST(ship_battle_table->enemy_ship);
        element = ship_battle_table->rows[index].sides[1].element_03;
    } else {
        self = (ShipCardEffectAccumulateDamageStats *)HOST(ship_battle_table->enemy_ship);
        other = (ShipCardEffectAccumulateDamageStats *)HOST(ship_battle_table->party_ship);
        element = ship_battle_table->rows[index].sides[0].element_03;
    }

    switch (selector[0]) {
    case 4:
        if (selector[7] == 0) {
            return;
        }
        if (selector[7] == 4) {
            return;
        }
        if (side == 0) {
            if (selector[4] == 1 &&
                ship_battle_table->rows[index].sides[0].value_12 <
                    self->skills_76[selector[5]].cost_09) {
                selector[7] = 4;
                return;
            }
            if (selector[4] != 2) {
                ship_battle_table->rows[index].sides[0].value_12 -=
                    self->skills_76[selector[5]].cost_09;
            }
            if (ship_battle_table->enemy_effects & 2) {
                return;
            }
            power = self->skills_76[selector[5]].power_00;
            if (selector[4] != 1 && selector[4] != 2) {
                power += ((ShipCardEffectAccumulateDamageMember *)&party_derived_stats)[selector[3]].attack_bonus_48;
            }
            category = selector[6];
            defense = other->defense_1C;
        } else {
            if (ship_battle_table->party_effects & 2) {
                return;
            }
            category = selector[6];
            power = ship_templates[selector[3]].weapons[selector[5]].attack;
            defense = other->defense_1C;
            defense += ((ShipCardEffectAccumulateDamageMember *)&party_derived_stats)[element].defense_bonus_4C;
        }
        if (selector[7] == 2) {
            defense = 0;
        }
        break;
    case 5:
        if (selector[7] == 0) {
            return;
        }
        if (selector[7] == 4) {
            return;
        }
        if (side == 0) {
            defense = other->spirit_20;
            category = magic_records[*(s16 *)(selector + 8)].element;
            power = magic_records[*(s16 *)(selector + 8)].ship_power;
            power += ((ShipCardEffectAccumulateDamageMember *)&party_derived_stats)[selector[3]].magic_bonus_4A;
        } else {
            power = magic_records[*(s16 *)(selector + 8)].ship_power;
            power += self->power_44;
            category = magic_records[*(s16 *)(selector + 8)].element;
            defense = other->spirit_20;
            defense += ((ShipCardEffectAccumulateDamageMember *)&party_derived_stats)[element].defense_bonus_4C;
        }
        break;
    case 1:
        if (selector[7] == 4) {
            return;
        }
        id = *(s16 *)(selector + 8) - 0x1E0;
        power = ((ShipCardEffectAccumulateDamageEffect *)&ship_item_records)[id].power_1C;
        category = ((ShipCardEffectAccumulateDamageEffect *)&ship_item_records)[id].category_1E;
        if (((ShipCardEffectAccumulateDamageEffect *)&ship_item_records)[id].magic_1F != 0) {
            defense = other->spirit_20;
        } else {
            defense = other->defense_1C;
        }
        break;
    case 7:
        id = *(s16 *)(selector + 8);
        power = crew_records[id].power;
        category = crew_records[id].value_1E;
        if (crew_records[id].value_1F != 0) {
            defense = other->spirit_20;
        } else {
            defense = other->defense_1C;
        }
        break;
    case 2:
        if (selector[7] == 4) {
            return;
        }
        id = *(s16 *)(selector + 8) - 0xF0;
        power = item_records[id].power;
        category = item_records[id].value_1E;
        if (item_records[id].value_1F != 0) {
            defense = other->spirit_20;
        } else {
            defense = other->defense_1C;
        }
        break;
    }

    *(s32 *)(selector + 0xC) += ship_card_damage_roll(power, defense, category, index, selector) * 10;
}

/* --- 0x80146BF4: card damage roll --- */

/*
 * Departure from the decomp: the ship-battle table
 * ship_battle_table keeps its retail layout (ship_table.h), so its side pointers at
 * +0x20/+0x24 are guest addresses, read through HOST(). The decomp loads
 * `*(CategoryStats **)(table + 0x24)`, eight bytes from the second side word into the
 * count and flag bytes at +0x28, a torn pointer.
 * Port rule: preserve retail ABI and data assumptions; decision 0008 (see
 * the development notes).
 *
 * Rolls a card's damage from 2 * first - second (at least 0), the slot's factor
 * (+0x38 or +0x36 of its 0x3E-byte row) and two random draws, scales it by the other
 * side's modifier for `category` (side record +0x28, six halfwords) and by
 * lbl_8034A6D0 when the slot's kind byte (+0x52 or +0x3A) is 3.
 */

s32 ship_card_damage_roll(s32 first,s32 second,s32 category,s32 index,s8 *selector) {
    s32 base=first*2-second;
    s32 special=0;
    s32 factor;
    CategoryStats *record;
    ShipTableRow *entry;
    float amount;
    s32 value;
    if (base<0) base=0;
    if (selector[1]==0) {
        record=(CategoryStats *)SHIP_TABLE_SIDE_24(ship_battle_table);
        entry=&ship_battle_table->rows[index];
        factor=entry->value_0C;
        if ((s32)(u8)entry->sides[1].kind_00==3) special=1;
    } else {
        record=(CategoryStats *)SHIP_TABLE_SIDE_20(ship_battle_table);
        entry=&ship_battle_table->rows[index];
        factor=entry->value_0A;
        if ((s32)(u8)entry->sides[0].kind_00==3) special=1;
    }
    amount=(float)base;
    amount*=(float)factor;
    amount/=10.0f;
    value=(s32)(0.05*(amount*(3.0517578e-5f*game_rand())));
    amount*=0.975;
    value+=amount;
    if ((game_rand() & 7)==0) value++;
    if (category<0) category=0;
    amount=(float)value;
    if (category<6) {
        amount*=record->modifiers[category];
        amount/=10.0f;
    }
    if (special) amount*=0.5f;
    return (s32)amount;
}

/* --- 0x80146DE4: apply a signed delta to an indexed shared record --- */

/*
 * ship_record_apply_extent_delta: apply a signed delta to an indexed shared record.
 *
 * Game: subtracts the measured value from the party record's halfword, as the decompiled source.
 * In: as the decompiled source.
 * Out: none.
 * Side effects: writes the record.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_record_apply_extent_delta(void *unused, int index) {
    u8 *values = ship_party_record();

    ship_battle_table->scores_124[index].value_02 +=
        *(s16 *)(values + 6) - *(s16 *)(values + 8);
}

/* --- 0x80146E34: add a selector's amount to a runtime record --- */

/*
 * ship_record_add_selector_amount: add a selector's amount to a runtime record.
 *
 * Game: kinds 1, 2, 5 and 7 take the amount from their tables; others keep the caller's.
 * In: as the decompiled source.
 * Out: none.
 * Side effects: writes the record.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_record_add_selector_amount(s8* selector, s32 index, s32 amount) {
    switch (selector[0]) {
    case 5:
        amount = magic_records[*(s16 *)(selector + 8)].ship_power;
        break;
    case 1:
        amount = ((s16 *)&ship_item_records)[(*(s16 *)(selector + 8) * 0x12) - 0x21B2];
        break;
    case 2:
        amount = item_records[*(s16 *)(selector + 8) - 0xF0].power;
        break;
    case 7:
        amount = crew_records[*(s16 *)(selector + 8)].power;
        break;
    }

    ship_battle_table->scores_124[index].value_02 += amount;
}

/* --- 0x80146EF4: pick a table destination for a selector --- */

/*
 * ship_selector_table_destination: pick a table destination for a selector.
 *
 * Game: dispatches among the four selector tables.
 * In: as the decompiled source.
 * Out: the destination.
 * Side effects: none.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_selector_table_destination(s8 *selector, s32 index) {
    ShipTableScore *dest;
    s32 value;

    if (selector[1] == 0) {
        dest = &ship_battle_table->scores_124[index];
    } else {
        dest = &ship_battle_table->scores_5A4[index];
    }

    value = (s32)(__UINTPTR_TYPE__)selector;
    switch (selector[0]) {
        case 5:
            value = magic_records[*(s16 *)(selector + 8)].ship_power;
            break;
        case 1:
            value = ((s16 *)&ship_item_records)[(*(s16 *)(selector + 8) * 0x12) - 0x21B2];
            break;
        case 2:
            value = item_records[*(s16 *)(selector + 8) - 0xF0].power;
            break;
        case 7:
            value = crew_records[*(s16 *)(selector + 8)].power;
            break;
    }

    dest->value_08 = value * 10;
}

/* --- 0x80146FD4: card effect handler 1: store a side's deficit --- */

/*
 * Departure from the decomp: the ship-battle table ship_battle_table keeps its retail layout (ship_table.h),
 * so its side pointers at +0x20/+0x24 are guest addresses, read through HOST(). The
 * decomp loads `*(u8 **)(base + 0x24)`, eight bytes from the second side word into the
 * count and flag bytes at +0x28, a torn pointer.
 * Port rule: preserve retail ABI and data assumptions; decision 0008 (see
 * the development notes).
 *
 * Card effect handler 1 (card_effect_handlers): stores the side's +0x14 - +0x18 difference into
 * word +8 of its indexed 0x90-byte record.
 */

void ship_card_effect_store_deficit(s8* selector, s32 index) {
    ShipTableScore* dest;
    u8* source;
    s32 value;

    if (selector[1] == 0) {
        source = SHIP_TABLE_SIDE_20(ship_battle_table);
        dest = &ship_battle_table->scores_124[index];
    } else {
        source = SHIP_TABLE_SIDE_24(ship_battle_table);
        dest = &ship_battle_table->scores_5A4[index];
    }

    /* retail's uninitialised amount: the card pointer left in r3 */
    value = (s32)(__INTPTR_TYPE__)selector;
    switch (selector[0]) {
        case 1:
        case 2:
        case 5:
        case 7:
            /* deficit */
            value = *(s32*)(source + 0x14) - *(s32*)(source + 0x18);
            break;
    }

    dest->value_08 = value;
}

/* --- 0x80147054: apply a card's +0x56 stat to its target side --- */

/*
 * Departure from the decomp: the ship-battle table ship_battle_table keeps its retail layout (ship_table.h), so
 * its side pointers at +0x20/+0x24 are guest addresses, read through HOST(). The decomp
 * declares them host pointers at +0x20/+0x28.
 * Port rule: preserve retail ABI and data assumptions; decision 0008 (see
 * the development notes).
 *
 * Target 0 picks the +0x24 side and the +0x02 flags, any other the +0x20 side and the
 * +0x00 flags; kinds 5 and 1 raise the side's +0x56 stat to the card's level (rejecting
 * the play when it is already higher) and set flag bit 8.
 */

void ship_card_apply_stat(ShipCardApplyStatAction *action)
{
    ShipBattleTable *row;
    ShipCardApplyStatSide *side;
    s16 *flags;
    s32 index;

    if (action->target_01 == 0) {
        row = ship_battle_table;
        side = (ShipCardApplyStatSide *)HOST(row->enemy_ship);
        flags = &row->enemy_status;
    } else {
        row = ship_battle_table;
        side = (ShipCardApplyStatSide *)HOST(row->party_ship);
        flags = &row->party_status;
    }
    switch (action->kind_00) {
    case 2:
    default:
        return;
    case 3:
    case 4:
    case 7:
        break;
    case 5:
        if (action->state_07 == 0) {
            return;
        }
        if (action->state_07 == 4) {
            return;
        }
        if (side->stat_56 > magic_records[action->id_08].ship_rounds_29) {
            action->state_07 = 0;
            return;
        }
        action->state_07 = 1;
        side->stat_56 = magic_records[action->id_08].ship_rounds_29;
        *flags |= 8;
        return;
    case 1:
        index = action->id_08 - 0x1E0;
        if (side->stat_56 > ((const ShipCardApplyStatSkill *)&ship_item_records)[index].level_13) {
            action->state_07 = 0;
            return;
        }
        action->state_07 = 1;
        side->stat_56 = ((const ShipCardApplyStatSkill *)&ship_item_records)[index].level_13;
        *flags |= 8;
        return;
    }
}

/* --- 0x80147184: apply a spirit-cost card play --- */

/*
 * Departure from the decomp: the
 * ship-battle table ship_battle_table keeps its retail layout (ship_table.h), so its side
 * pointers at +0x20/+0x24 are guest addresses, read through HOST(). The decomp declares
 * them host pointers at +0x20/+0x28.
 * Port rule: preserve retail ABI and data assumptions; decision 0008 (see
 * the development notes).
 *
 * The card's +0x01 side selects the +0x20/+0x24 player and the +0x00/+0x02 side flags;
 * kinds 5, 1 and 7 check the player's lock and spirit against the card's cost, boost the
 * six stat pairs by half when the spirit is 0, then store the cost as the spirit and set
 * flag bit 1.
 */

static inline void ship_card_apply_spirit_cost_boost(ShipCardApplySpiritCostPlayer *player)
{
    player->hpBoost_1E = player->hp_1C / 2;
    player->hp_1C = player->hp_1C + player->hpBoost_1E;
    player->attackBoost_78 = player->attack_76 / 2;
    player->attack_76 = player->attack_76 + player->attackBoost_78;
    player->defenseBoost_9A = player->defense_98 / 2;
    player->defense_98 = player->defense_98 + player->defenseBoost_9A;
    player->magicBoost_BC = player->magic_BA / 2;
    player->magic_BA = player->magic_BA + player->magicBoost_BC;
    player->speedBoost_DE = player->speed_DC / 2;
    player->speed_DC = player->speed_DC + player->speedBoost_DE;
    player->luckBoost_100 = player->luck_FE / 2;
    player->luck_FE = player->luck_FE + player->luckBoost_100;
}

void ship_card_apply_spirit_cost(s8 *card)
{
    ShipCardApplySpiritCostPlayer *player;
    s16 *flags;
    s32 item;

    if (card[1] == 0) {
        player = (ShipCardApplySpiritCostPlayer *)HOST(ship_battle_table->party_ship);
        flags = &ship_battle_table->party_status;
    } else {
        player = (ShipCardApplySpiritCostPlayer *)HOST(ship_battle_table->enemy_ship);
        flags = &ship_battle_table->enemy_status;
    }
    if (*flags & 4) {
        card[7] = 0;
        return;
    }
    switch (card[0]) {
    case 2:
        break;
    case 5:
        if (player->lock_54 > 0) {
            card[7] = 0;
            return;
        }
        if (player->spirit_50 > magic_records[*(s16 *)(card + 8)].ship_rounds_29) {
            card[7] = 0;
            return;
        }
        if (player->spirit_50 == 0) {
            ship_card_apply_spirit_cost_boost(player);
        }
        player->spirit_50 = magic_records[*(s16 *)(card + 8)].ship_rounds_29;
        *flags |= 1;
        card[7] = 1;
        return;
    case 1:
        item = *(s16 *)(card + 8) - 0x1E0;
        if (player->lock_54 > 0) {
            card[7] = 0;
            return;
        }
        if (player->spirit_50 > ((s8 *)&ship_item_records)[item * 0x24 + 0x13]) {
            card[7] = 0;
            return;
        }
        if (player->spirit_50 == 0) {
            ship_card_apply_spirit_cost_boost(player);
        }
        player->spirit_50 = ((s8 *)&ship_item_records)[item * 0x24 + 0x13];
        *flags |= 1;
        card[7] = 1;
        return;
    case 7:
        if (player->lock_54 > 0) {
            card[7] = 0;
            return;
        }
        if (player->spirit_50 > crew_records[*(s16 *)(card + 8)].value_18) {
            card[7] = 0;
            return;
        }
        if (player->spirit_50 == 0) {
            ship_card_apply_spirit_cost_boost(player);
        }
        player->spirit_50 = crew_records[*(s16 *)(card + 8)].value_18;
        *flags |= 1;
        card[7] = 1;
        return;
    }
}

/* --- 0x80147600: apply a pool-doubling card play --- */

/*
 * Departure from the decomp: the
 * ship-battle table ship_battle_table keeps its retail layout (ship_table.h), so its side
 * pointers at +0x20/+0x24 are guest addresses, read through HOST(). The decomp declares
 * them host pointers at +0x20/+0x28.
 * Port rule: preserve retail ABI and data assumptions; decision 0008 (see
 * the development notes).
 *
 * The card's +0x01 side selects the +0x20/+0x24 player and the +0x00/+0x02 side flags;
 * kinds 5 and 1 check the player's block and last cost against the card's cost, double
 * the +0x24 pool into the +0x26 reserve when the reserve is empty, store the cost and set
 * flag bit 2.
 */

void ship_card_apply_pool_doubling(ShipCardApplyPoolDoublingCard *card)
{
    ShipCardApplyPoolDoublingPlayer *player;
    s16 *flags;
    s32 index;

    if (card->side_01 == 0) {
        player = (ShipCardApplyPoolDoublingPlayer *)HOST(ship_battle_table->party_ship);
        flags = &ship_battle_table->party_status;
    } else {
        player = (ShipCardApplyPoolDoublingPlayer *)HOST(ship_battle_table->enemy_ship);
        flags = &ship_battle_table->enemy_status;
    }
    if (*flags & 4) {
        card->playable_07 = 0;
        return;
    }
    switch (card->kind_00) {
    case 5:
        if (player->blocked_54 > 0) {
            card->playable_07 = 0;
            return;
        }
        if (player->last_52 > magic_records[card->id_08].ship_rounds_29) {
            card->playable_07 = 0;
            return;
        }
        if (player->reserve_26 <= 0) {
            player->reserve_26 = player->pool_24;
            player->pool_24 = player->pool_24 + player->reserve_26;
        }
        card->playable_07 = 1;
        player->last_52 = magic_records[card->id_08].ship_rounds_29;
        *flags |= 2;
        return;
    case 1:
        index = card->id_08 - 0x1E0;
        if (player->blocked_54 > 0) {
            card->playable_07 = 0;
            return;
        }
        if (player->last_52 > ((ShipCardApplyPoolDoublingSpell *)&ship_item_records)[index].cost_13) {
            card->playable_07 = 0;
            return;
        }
        if (player->reserve_26 <= 0) {
            player->reserve_26 = player->pool_24;
            player->pool_24 = player->pool_24 + player->reserve_26;
        }
        player->last_52 = ((ShipCardApplyPoolDoublingSpell *)&ship_item_records)[index].cost_13;
        *flags |= 2;
        card->playable_07 = 1;
        return;
    case 2:
    case 7:
        break;
    }
}

/* --- 0x801477A8: apply a weakening card play --- */

#define SHIP_CARD_APPLY_WEAKENING_SCALE_FIELD(base, value_field, delta_field) \
    do { \
        (base)->delta_field = -(base)->value_field / 4; \
        (base)->value_field += (base)->delta_field; \
    } while (0)

/*
 * Departure from the decomp: the
 * ship-battle table ship_battle_table keeps its retail layout (ship_table.h), so its side
 * pointers at +0x20/+0x24 are guest addresses, read through HOST(). The decomp declares
 * them host pointers at +0x20/+0x28.
 * Port rule: preserve retail ABI and data assumptions; decision 0008 (see
 * the development notes).
 *
 * Card kinds 5 and 1 check the opposing side's +0x54 timer against the card's cost; when
 * the timer is 0 they cut thirteen stat values by a quarter into their delta halfwords,
 * then store the cost as the timer, clear the +0x50/+0x52 timers and flag bits 0-1, and
 * set flag bit 4.
 */

void ship_card_apply_weakening(s8 *record)
{
    ShipCardApplyWeakeningValues *values;
    s16 *flags;
    s32 limit;
    const s8 *entry;

    if (record[1] == 0) {
        values = (ShipCardApplyWeakeningValues *)HOST(ship_battle_table->enemy_ship);
        flags = &ship_battle_table->enemy_status;
    } else {
        values = (ShipCardApplyWeakeningValues *)HOST(ship_battle_table->party_ship);
        flags = &ship_battle_table->party_status;
    }

    switch (record[0]) {
    case 5:
        if (record[7] == 0) {
            return;
        }
        if (record[7] == 4) {
            return;
        }
        limit = magic_records[*(s16 *)(record + 8)].ship_rounds_29;
        if (values->timer_54 > limit) {
            record[7] = 0;
            return;
        }
        if (values->timer_54 == 0) {
            SHIP_CARD_APPLY_WEAKENING_SCALE_FIELD(values, value_1C, delta_1E);
            SHIP_CARD_APPLY_WEAKENING_SCALE_FIELD(values, value_20, delta_22);
            SHIP_CARD_APPLY_WEAKENING_SCALE_FIELD(values, value_40, delta_42);
            SHIP_CARD_APPLY_WEAKENING_SCALE_FIELD(values, value_76, delta_78);
            SHIP_CARD_APPLY_WEAKENING_SCALE_FIELD(values, value_7A, delta_7C);
            SHIP_CARD_APPLY_WEAKENING_SCALE_FIELD(values, value_98, delta_9A);
            SHIP_CARD_APPLY_WEAKENING_SCALE_FIELD(values, value_9C, delta_9E);
            SHIP_CARD_APPLY_WEAKENING_SCALE_FIELD(values, value_BA, delta_BC);
            SHIP_CARD_APPLY_WEAKENING_SCALE_FIELD(values, value_BE, delta_C0);
            SHIP_CARD_APPLY_WEAKENING_SCALE_FIELD(values, value_DC, delta_DE);
            SHIP_CARD_APPLY_WEAKENING_SCALE_FIELD(values, value_E0, delta_E2);
            SHIP_CARD_APPLY_WEAKENING_SCALE_FIELD(values, value_FE, delta_100);
            SHIP_CARD_APPLY_WEAKENING_SCALE_FIELD(values, value_102, delta_104);
        }
        record[7] = 1;
        values->timer_54 = magic_records[*(s16 *)(record + 8)].ship_rounds_29;
        *flags &= ~3;
        values->timer_52 = 0;
        values->timer_50 = 0;
        *flags |= 4;
        return;
    case 1:
        entry = ((const s8 *)&ship_item_records);
        entry += (*(s16 *)(record + 8) - 0x1E0) * 0x24;
        limit = *(entry += 0x13);
        if (values->timer_54 > limit) {
            record[7] = 0;
            return;
        }
        if (values->timer_54 == 0) {
            SHIP_CARD_APPLY_WEAKENING_SCALE_FIELD(values, value_1C, delta_1E);
            SHIP_CARD_APPLY_WEAKENING_SCALE_FIELD(values, value_20, delta_22);
            SHIP_CARD_APPLY_WEAKENING_SCALE_FIELD(values, value_40, delta_42);
            SHIP_CARD_APPLY_WEAKENING_SCALE_FIELD(values, value_76, delta_78);
            SHIP_CARD_APPLY_WEAKENING_SCALE_FIELD(values, value_7A, delta_7C);
            SHIP_CARD_APPLY_WEAKENING_SCALE_FIELD(values, value_98, delta_9A);
            SHIP_CARD_APPLY_WEAKENING_SCALE_FIELD(values, value_9C, delta_9E);
            SHIP_CARD_APPLY_WEAKENING_SCALE_FIELD(values, value_BA, delta_BC);
            SHIP_CARD_APPLY_WEAKENING_SCALE_FIELD(values, value_BE, delta_C0);
            SHIP_CARD_APPLY_WEAKENING_SCALE_FIELD(values, value_DC, delta_DE);
            SHIP_CARD_APPLY_WEAKENING_SCALE_FIELD(values, value_E0, delta_E2);
            SHIP_CARD_APPLY_WEAKENING_SCALE_FIELD(values, value_FE, delta_100);
            SHIP_CARD_APPLY_WEAKENING_SCALE_FIELD(values, value_102, delta_104);
        }
        record[7] = 1;
        values->timer_54 = *entry;
        *flags &= ~3;
        values->timer_52 = 0;
        values->timer_50 = 0;
        *flags |= 4;
        return;
    case 2:
    case 7:
        return;
    default:
        return;
    }
}

/* --- 0x80147CC4: empty card effect handler 15 --- */

/* Card effect handler 15 (card_effect_handlers): no effect. */
/*
 * ship_card_effect_15_empty: empty card effect handler 15.
 *
 * Game: entry 15 of card_effect_handlers; does nothing.
 * In: none.
 * Out: none.
 * Side effects: none.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_card_effect_15_empty(void) {
}

/* --- 0x80147CC8: score a card clash --- */

/*
 * Departure from the decomp: the ship-battle table
 * ship_battle_table keeps its retail layout (ship_table.h), so its side pointers at
 * +0x20/+0x24 are guest addresses, read through HOST(), and the flag byte is retail
 * +0x29, the byte ship_card_effect_side_flag_08 sets. The decomp declares the sides as host pointers,
 * which put `flags_29` at host +0x31.
 * Port rule: preserve retail ABI and data assumptions; decision 0008 (see
 * the development notes).
 *
 * Kind 1 and 2 objects return their own result; otherwise flag bit 8 of +0x29 wins
 * outright, else the two sides' +0x24 strengths plus random draws decide (1 or 2).
 *
 * The decomp writes both draws in one comparison, `left + rand % range >= right +
 * rand % range`, whose operand order C leaves open. CodeWarrior drew the right side's
 * first (0x80147D4C's result is added to the right strength, r31; 0x80147D60's to the
 * left, r30); clang draws the left's first, so each side got the other's number and a
 * clash could go the other way from the same random state. The draws are now taken in
 * retail's order, one statement each: this is what retail does, not a departure.
 *
 * Game: decides one round's clash between the party's card and the enemy's (who acts
 *   first and whose bars apply): result 1 the party (left), 2 the enemy (right).
 * In: object->kind_04 (1 or 2 a fixed result); ship_battle_table's side flags (+0x29 bit
 *   0x08: the party wins) and side pointers (+0x20 party, +0x24 enemy), each side's s16
 *   strength at +0x24.
 * Out: 1 or 2.
 * Side effects: two game_rand() calls in the contested case (right side's first).
 * Confirmed: route 509 against Dolphin, 2026-11-18: the same deal rolls at
 *   the same chain calls, and round 1's order still differed (Little Jack's Main Cannon
 *   first in the port, the Chameleon's Type D Torpedo first in Dolphin); the retail asm
 *   (auto_01_80147CC8_text.s) against the port's arm64 code
 *   (docs/game/ship-battles.md, "The clash's two draws").
 */

s16 ship_card_score_clash(ShipTableRow *object)
{
    ShipBattleTable *row;
    s32 result;
    s32 left;
    s32 right;
    s32 right_draw;
    s32 left_draw;
    s16 range;

    switch (object->value_04) {
    case 1:
        result = 1;
        break;
    case 2:
        result = 2;
        break;
    case 0:
    default:
        row = ship_battle_table;
        if (row->party_effects & 0x8) {
            result = 1;
        } else {
            left = ((ShipCardScoreClashSide *)HOST(row->party_ship))->strength_24;
            right = ((ShipCardScoreClashSide *)HOST(row->enemy_ship))->strength_24;
            range = (left + right) / 4 + 1;
            right_draw = game_rand() % range; /* retail draws the right side's first */
            left_draw = game_rand() % range;
            if (left + left_draw >= right + right_draw) {
                result = 1;
            } else {
                result = 2;
            }
        }
        break;
    }
    return result;
}

/* --- 0x80147DA8: forward to the state pair publish --- */

/*
 * ship_state_pair_publish_forward: forward to the state pair publish.
 *
 * Game: calls ship_state_pair_publish(first, second).
 * In: two words.
 * Out: none.
 * Side effects: as the callee.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_state_pair_publish_forward(u32 first, u32 second) {
    ship_state_pair_publish(first, second);
}

/* --- 0x80147DC8: empty two-argument script command --- */

/* Empty script command (script_op_ship_empty_two_args passes two decoded values). */
/*
 * ship_script_command_empty_two_args: empty two-argument script command.
 *
 * Game: does nothing.
 * In: none.
 * Out: none.
 * Side effects: none.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_script_command_empty_two_args(void) {
}

/* --- 0x80147DCC: warp to a named route with selection 40000 --- */

/*
 * ship_route_warp_to_name: warp to a named route with selection 40000.
 *
 * Game: calls warp_request_by_name(name) and script_set_variable15(40000).
 * In: the route name.
 * Out: none.
 * Side effects: schedules a warp.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_route_warp_to_name(const char *route_name) {
    warp_request_by_name(route_name);
    script_set_variable15(40000);
}

/* --- 0x80147DF8: warp to the event script me099a.sct --- */

/*
 * Script command (script_op_warp_me099a): schedules a route warp to "me099a.sct"
 * and publishes selection value 40000.
 */
/*
 * ship_route_warp_me099a: warp to the event script me099a.sct.
 *
 * Game: calls warp_request_by_name("me099a.sct") and script_set_variable15(40000).
 * In: none.
 * Out: none.
 * Side effects: schedules a warp.
 * Confirmed: the decompiled source, which titles it so; not traced in a run
 */
void ship_route_warp_me099a(void) {
    warp_request_by_name(ship_route_warp_name);
    script_set_variable15(40000);
}

/* --- 0x80147E2C: prepare and start a route warp --- */

/* main_mode_states: one s32 state per main mode (main_mode_enter clears [index]);
   +0x0C is the mode-3 title front-end state, +0x18 the mode-6 state. */

/*
 * ship_route_warp_start: prepare and start a route warp.
 *
 * Game: formats the route name and starts the transition with the shared menu selection.
 * In: as the decompiled source.
 * Out: none.
 * Side effects: schedules a warp.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_route_warp_start(char *route_name) {
    warp_save_player_pose();
    fn_8025CB24(ship_route_warp_name, ship_route_strings,
                party_route.route_id_04,
                party_route.route_letter_08);
    warp_request_stage_unparsed(route_name);
    ship_route_warp_pending = 1;
    main_mode_states.mode6_state_18 = 0xC;
}

/* --- 0x80147EA4: empty one-argument script command (first) --- */

/* Empty script command (script_op_ship_empty_a passes one decoded value). */
/*
 * ship_script_command_empty_a: empty one-argument script command (first).
 *
 * Game: does nothing.
 * In: none.
 * Out: none.
 * Side effects: none.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_script_command_empty_a(void) {
}

/* --- 0x80147EA8: empty one-argument script command (second) --- */

/* Empty script command (script_op_ship_empty_b passes one decoded value). */
/*
 * ship_script_command_empty_b: empty one-argument script command (second).
 *
 * Game: does nothing.
 * In: none.
 * Out: none.
 * Side effects: none.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_script_command_empty_b(void) {
}

/* --- 0x80147EAC: ship view figures --- */

/*
 * Departure from the decomp: the
 * looked-up crew entry's value is retail +0x08, host +0x0C after its 8-byte task
 * pointer (crew_entry.h); the decomp's 8-byte pad read the flags halfwords instead.
 * Port rule: preserve retail ABI and data assumptions.
 *
 * Otherwise the transformed decomp source.
 */

/*
 * ship_view_figures: loads a ship's figures into the ship-battle view block.
 *
 * Game: copies a ship's HP (its crew entry value, the HP the screen shows), hull and
 *   stats into field_script_state for the ship battle; for the party's ship (id 0 or 0xFFFF)
 *   also the crew's spirit. What the block feeds is inferred from the fields only.
 * In: ship_id, the ship actor's id (0 for Little Jack, 9000 for the Blackbeard). Reads the
 *   party record (ship_party_record: spirit s16 +0x08, ship at +0x238) or the enemy ship slots
 *   (ship_side_records, 0x10C bytes each), and the crew entry (ship_crew_entry_find) value at retail
 *   +0x08.
 * Out: nothing.
 * Side effects: writes field_script_state +0x15D8..+0x1610.
 * Confirmed: the Blackbeard replay's first turn: it read the flags halfwords for the
 *   value until crew_entry.h named the host entry (PR #91;
 *   the development notes "The first turn").
 */
void ship_view_figures(s32 ship_id) {
    s32 slot;
    u8 *selected;
    CrewEntry *entry;
    ShipViewFiguresFound *found;

    if (ship_id == 0 || ship_id == 0xFFFF) {
        u8 *base;
        s32 initial_value;

        base = ship_party_record();
        initial_value = (s16)*(s16 *)(base + 0x8);
        selected = base + 0x238;
        field_script_state.field_160C = initial_value;
        field_script_state.field_1610 = ship_card_kind_result_code(0, ship_id);
    } else {
        slot = -1;
        {
            s32 i;

            for (i = 0; i < ship_crew_entry_count; i++) {
                entry = &ship_crew_entries[i];
                if (ship_id == entry->task_00->actor_24->id_17A) {
                    slot = entry->index_10;
                }
            }
        }

        if (slot == -1) {
            debug_print_compiled_out(ship_view_figures_message, ship_id);
        }

        selected = ship_side_records() + slot * 0x10C;
        field_script_state.field_160C = 0;
        field_script_state.field_1610 = ship_card_kind_result_code(1, ship_id);
    }

    found = ship_crew_entry_find(ship_id);
    field_script_state.field_15D8 = found->value_08;
    field_script_state.field_15DC = *(s32 *)(selected + 0x14);
    field_script_state.field_15E0 = *(s16 *)(selected + 0x76);
    field_script_state.field_15E4 = *(s16 *)(selected + 0x98);
    field_script_state.field_15E8 = *(s16 *)(selected + 0xBA);
    field_script_state.field_15EC = *(s16 *)(selected + 0xDC);
    field_script_state.field_15F0 = *(s16 *)(selected + 0x7A);
    field_script_state.field_15F4 = *(s16 *)(selected + 0x9C);
    field_script_state.field_15F8 = *(s16 *)(selected + 0xBE);
    field_script_state.field_15FC = *(s16 *)(selected + 0xE0);
    field_script_state.field_1600 = *(s16 *)(selected + 0x1C);
    field_script_state.field_1604 = *(s16 *)(selected + 0x20);
    field_script_state.field_1608 = *(s16 *)(selected + 0x24);
}

/* --- 0x80148024: map a slot card's kind to a result code --- */

/*
 * Maps the kind of slot ship_route_entry_index's card on the given side to the
 * result code ship_view_figures stores; 0 while ship_party_menu_active is set.
 */
/*
 * ship_card_kind_result_code: map a slot card's kind to a result code.
 *
 * Game: returns 0 when ship_party_menu_active is 1, else by the card as the decompiled source.
 * In: side, id.
 * Out: the code.
 * Side effects: none.
 * Confirmed: the decompiled source, which titles it so; not traced in a run
 */
s32 ship_card_kind_result_code(s32 side, s32 ship_id) {
    s32 mode;
    s32 result;

    if (ship_party_menu_active == 1) {
        return 0;
    }

    if (side != 0) {
        ShipRouteRecord *entry = ship_route_entry;
        if (entry == 0) {
            return 0;
        }
        if (entry->ship_id != ship_id) {
            return 0;
        }
    }

    mode = ship_match_row_byte_3a_or_52(side, ship_route_entry_index);
    result = 0;
    switch (mode) {
    case 4:
        /* {6, 7, 8, 9} by the card's sub-kind byte */
        result = ship_card_kind_results[ship_match_row_byte_3f_or_57(side, ship_route_entry_index)];
        break;
    case 5:
        result = 3;
        break;
    case 1:
    case 2:
        result = 4;
        break;
    case 3:
    case 6:
        result = 2;
        break;
    case 0:
        result = 5;
        break;
    case 7:
        result = 10;
        break;
    }

    return result;
}

/* --- 0x80148108: script command: clear the scene controller's +8 flag --- */

/* Script command (script_op_ship_scene_controller_clear_flag): clears the scene controller's +8 flag. */
/*
 * ship_scene_controller_clear_flag: script command: clear the scene controller's +8 flag.
 *
 * Game: stores 0 at ship_scene_camera +0x24 +8 when the controller exists.
 * In: none.
 * Out: none.
 * Side effects: writes the controller.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_scene_controller_clear_flag(void) {
    ShipSceneControllerClearFlagState *state = ship_scene_camera;

    if (state != 0) {
        ((ShipSceneControllerClearFlagChild *)TASK_SLOT0(state))->value = 0;
    }
}

/* --- 0x80148124: script command: set the scene controller's +8 flag and start request 0 --- */

/*
 * Script command (script_op_ship_scene_controller_set_flag): sets the scene controller's +8 flag and
 * starts request kind 0.
 */
/*
 * ship_scene_controller_set_flag_and_request: script command: set the scene controller's +8 flag and start request 0.
 *
 * Game: stores 1 and calls camera_view_request_start(0).
 * In: none.
 * Out: none.
 * Side effects: writes the controller.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_scene_controller_set_flag_and_request(void) {
    ShipSceneControllerClearFlagState *state = ship_scene_camera;

    if (state != 0) {
        ((ShipSceneControllerClearFlagChild *)TASK_SLOT0(state))->value = 1;
    }

    camera_view_request_start(0);
}

/* --- 0x80148160: store the shared float as an integer in the battle state --- */

/*
 * ship_state_store_float_as_int: store the shared float as an integer in the battle state.
 *
 * Game: converts ship_battle_clock and writes it at field_script_state +0x1614.
 * In: none.
 * Out: none.
 * Side effects: writes field_script_state.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_state_store_float_as_int(void) {
    (*(FieldScriptState *)&field_script_state).value_1614 = (s32)ship_battle_clock;
}

/* --- 0x80148188: empty one-argument script command (third) --- */

/* Empty script command (script_op_ship_empty_c passes one decoded value). */
/*
 * ship_script_command_empty_c: empty one-argument script command (third).
 *
 * Game: does nothing.
 * In: none.
 * Out: none.
 * Side effects: none.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_script_command_empty_c(void) {
}

/* --- 0x8014818C: empty (u16, s32) script command --- */

/* Empty script command (script_op_ship_empty_pair passes a u16 id and a value). */
/*
 * ship_script_command_empty_pair: empty (u16, s32) script command.
 *
 * Game: does nothing.
 * In: none.
 * Out: none.
 * Side effects: none.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_script_command_empty_pair(void) {
}

/* --- 0x80148190: script command: pause the clock --- */

/*
 * ship_clock_pause: script command: pause the clock.
 *
 * Game: sets the clock step ship_battle_clock_rate to 0.0.
 * In: none.
 * Out: none.
 * Side effects: writes ship_battle_clock_rate.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_clock_pause(void) {
    ship_weighted_clock_pause();
}

/* --- 0x801481B0: script command: resume the clock --- */

/* Script command (script_op_ship_clock_resume): resets ship_battle_clock_rate to 1.0 via ship_weighted_clock_run. */
/*
 * ship_clock_resume: script command: resume the clock.
 *
 * Game: sets the clock step ship_battle_clock_rate to 1.0.
 * In: none.
 * Out: none.
 * Side effects: writes ship_battle_clock_rate.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_clock_resume(void) {
    ship_weighted_clock_run();
}

/* --- 0x801481D0: script command: open the party menu once --- */

/*
 * Script command (script_op_ship_party_menu_enter): when no handle is installed, installs
 * ship_party_menu_handle as the handle and raises ship_party_menu_active / ship_orders_pending.
 */
/*
 * ship_party_menu_enter_once: script command: open the party menu once.
 *
 * Game: only without an installed handle and with ship_party_menu_active at 0: opens the party menu for
 *   ship_party_menu_handle, as the decompiled source.
 * In: none.
 * Out: none.
 * Side effects: writes the menu state.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_party_menu_enter_once(void) {
    if ((*(void * *)&ship_party_menu_caller) == 0 && ship_party_menu_active == 0) {
        ship_party_menu_open(&ship_party_menu_handle);
        script_byte_variables.flag_102 = 0;
        ship_party_menu_active = 1;
        ship_orders_pending = 1;
    }
}

/* --- 0x80148228: bind the scene controller's camera-path ships --- */

/*
 * Departure from the decomp: the ships' objects are actors (0x270-byte payloads), which keep their retail
 * layout (Decision 0009): the motion (+0xE8) and field record (+0x1C8) slots are guest
 * addresses; the record's name stays at its +0x24. Task slot 0 (the ship's object, the
 * controller's inner block) is at host +0x28, as the host header (task.h) has it.
 * The inner block (the camera task's 0x70-byte block, ship_scripted_camera) keeps its retail
 * layout, so its two ship slots at +0x00 and +0x04 hold guest addresses.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header and actor layout).
 */

/*
 * Script command (script_op_ship_bind_camera_path_ships, ship_association_reapply): binds the camera-path object
 * path_id (checked against "sb_croot") into the scene controller; the
 * first_id slot always ends cleared. 0x7FFFFFFF means "argument omitted".
 */
void ship_scene_bind_camera_path_ships(unsigned int ship_id_a, unsigned int ship_id_b) {
    char *base = ship_route_strings;
    ShipSceneBindCameraPathShipsShip *ship;

    if (ship_id_b != 0x7FFFFFFFU) {
        ship = field_record_spawned_object(ship_id_b);
        (*(ShipSceneBindCameraPathShipsState * *)&ship_scene_camera)->inner->ship_b = GUEST(ship);
        if (ship == 0) {
            /* "Camera Path Is Not Found %d"; the report is a stub and ship stays null */
            debug_print_compiled_out(base + 0x34, ship_id_b);
        }

        /* base + 0x50 = "sb_croot" */
        if (fn_8025EF88(((ShipSceneBindCameraPathShipsPath *)HOST(((ShipSceneBindCameraPathShipsShip *)HOST((*(ShipSceneBindCameraPathShipsState * *)&ship_scene_camera)->inner->ship_b))->data->path))->name, base + 0x50) != 0) {
            /* "Not Camera Path %d - %s" */
            debug_print_compiled_out(base + 0x5C, ship_id_b, ((ShipSceneBindCameraPathShipsPath *)HOST(((ShipSceneBindCameraPathShipsShip *)HOST((*(ShipSceneBindCameraPathShipsState * *)&ship_scene_camera)->inner->ship_b))->data->path))->name);
        }

        if (((ShipSceneBindCameraPathShipsShip *)HOST((*(ShipSceneBindCameraPathShipsState * *)&ship_scene_camera)->inner->ship_b))->data->motion == 0) {
            /* "Camera Path Motion Is Nothing %d" */
            debug_print_compiled_out(base + 0x74, ship_id_b);
        }
    } else {
        (*(ShipSceneBindCameraPathShipsState * *)&ship_scene_camera)->inner->ship_b = 0;
    }

    if (ship_id_a != 0x7FFFFFFFU) {
        ship = field_record_spawned_object(ship_id_a);
        (*(ShipSceneBindCameraPathShipsState * *)&ship_scene_camera)->inner->ship_a = GUEST(ship);
        /* retail clears the slot when the lookup succeeds */
        if (ship != 0) {
            (*(ShipSceneBindCameraPathShipsState * *)&ship_scene_camera)->inner->ship_a = 0;
        }
    }
}

/* --- 0x8014836C: link a ship to the route of another, or make it the scene controller's camera ship --- */

/*
 * Departure from the decomp: the decomp declares the logger debug_print_compiled_out
 * twice, as (char *format, u16 value, ...) for the first two diagnostics and as
 * (char *format, ...) for the third. On PowerPC both put the value in r4; on Apple
 * arm64 a variadic argument goes on the stack, so one prototype would read a register
 * nobody set. Here every call uses the
 * definition's (char *format, ...) prototype, which the other overrides share, and
 * passes retail's values: the id narrowed to u16 (promoted to int) for the first two,
 * the raw second id for the third.
 * The ships' objects are actors (0x270-byte payloads), which keep their retail layout
 * (Decision 0009): the motion (+0xE8) and aux block (+0x1E4) slots are guest addresses
 * (guest.h), where the decomp's 8-byte pointers put the aux slot at host +0x1E8. The
 * aux block keeps its retail words (ship_battle_setup_sides stores its +0x10 partner as a guest
 * address, ship_record_reset reads its rows), so the linked ship stored at its +0x84 is a
 * guest address too. Task slot 0 (the ship's actor, the controller's inner block) is at
 * host +0x28, as the host header (task.h) has it. The controller's inner block (the
 * camera task's 0x70-byte block, ship_scripted_camera) keeps its retail layout, so its two ship
 * slots at +0x00 and +0x04 hold guest addresses. ship_entry_register_value is declared with its
 * definition's (int id, void *value).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header and actor layout); Decision 0013.
 *
 * Retail dereferences a missing ship after logging it (the logger is empty); this
 * keeps that, as ship_scene_bind_camera_path_ships does.
 */

void ship_link_to_route(u32 first_id, u32 second_id)
{
    char *base = ship_route_strings;
    ShipLinkToRouteShip *linked_ship;
    ShipLinkToRouteShip *ship;

    linked_ship = field_record_spawned_object(second_id);
    if (linked_ship == 0) {
        debug_print_compiled_out(base + 0x98, (u16)first_id);
    }

    if ((u16)first_id != 0xFFFE) {
        ship = field_record_spawned_object((u16)first_id);
        if (ship == 0) {
            debug_print_compiled_out(base + 0xB0, (u16)first_id);
        }
        ((ShipLinkToRouteAux *)HOST(ship->data->aux))->linked_ship = GUEST(linked_ship);
        ship_entry_register_value((u16)first_id, linked_ship->data);
    } else {
        (*(ShipSceneBindCameraPathShipsState * *)&ship_scene_camera)->inner->ship_b = GUEST(linked_ship);
        (*(ShipSceneBindCameraPathShipsState * *)&ship_scene_camera)->inner->ship_a = 0;
        if (((ShipLinkToRouteShip *)HOST((*(ShipSceneBindCameraPathShipsState * *)&ship_scene_camera)->inner->ship_b))->data->motion == 0) {
            debug_print_compiled_out(base + 0x74, second_id);
        }
    }
}

/* --- 0x80148464: copy eight decoded byte pairs into the halfword table --- */

/*
 * ship_script_copy_byte_pairs: copy eight decoded byte pairs into the halfword table.
 *
 * Game: writes ship_scene_buffer from the index; logs when the index passes 0xEF8.
 * In: as the decompiled source.
 * Out: none.
 * Side effects: writes the table.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_script_copy_byte_pairs(ShipScriptCopyBytePairsValues *values)
{
    s32 i;

    if (values->index > 0xEF8) {
        debug_print_compiled_out(ship_script_byte_pairs_error);
    }

    for (i = 0; i < 8; i++) {
        (*(ShipScriptCopyBytePairsEntry * *)&ship_scene_buffer)[values->index + i].first = values->second[i];
        (*(ShipScriptCopyBytePairsEntry * *)&ship_scene_buffer)[values->index + i].second = values->first[i];
    }
}

/* --- 0x80148640: commit the pending route selection --- */

/*
 * Departure from the decomp: the route table
 * ship_route_table has host layout (entries of two s32 and a record pointer, 16 host
 * bytes; ship_route_segment_end, ship_route_selection_begin), so the selected entry is indexed at that stride
 * instead of the decomp's 12-byte byte record, which on the host pointed
 * ship_selected_route into the middle of an earlier entry.
 * Port rule: preserve retail ABI and data assumptions.
 *
 * When an index is pending (ship_route_pending) and ship_weighted_state_boundary_test allows it, copies it to
 * ship_rule_turn, points ship_selected_route at its entry, resets the selection (ship_weighted_clock_reset),
 * adds ship_round_counter into ship_rounds_elapsed and clears it, clears two shared bytes, runs
 * ship_clock_route_entry and ship_lane_building and drops the pending index.
 */

/* ship_route_segment_end's layout: retail 12 bytes, host 16. */

void ship_route_commit_selection(void) {
    if (ship_route_pending != -1 && ship_weighted_state_boundary_test() != 0) {
        ship_rule_turn = ship_route_pending;
        ship_selected_route = &ship_route_table[ship_route_pending];
        ship_weighted_clock_reset();
        ship_rounds_elapsed += ship_round_counter;
        ship_round_counter = 0;
        ((u8 *)&script_byte_variables)[0x101] = 0;
        ((u8 *)&script_byte_variables)[0x100] = 0;
        ship_clock_route_entry();
        ship_route_pending = -1;
        ship_lane_building();
    }
}

/* --- 0x801486CC: begin applying a decoded selection --- */

/*
 * ship_route_selection_begin: begin applying a decoded selection.
 *
 * Game: initialises the active state record when none is selected.
 * In: as the decompiled source.
 * Out: none.
 * Side effects: writes the selection globals.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_route_selection_begin(s32 value) {
    ship_association_reapply(value);
    if (ship_route_table[value].records == 0) {
        debug_print_compiled_out(ship_route_selection_message, value);
    }

    ship_route_pending = value;
    if (ship_selected_route == 0) {
        ship_rule_turn = value;
        ship_selected_route = &ship_route_table[value];
        ship_weighted_clock_reset();
        ship_rounds_elapsed += ship_round_counter;
        ship_round_counter = 0;
        ((u8 *)&script_byte_variables)[0x101] = 0;
        ((u8 *)&script_byte_variables)[0x100] = 0;
        ship_clock_route_entry();
        ship_route_pending = -1;
        ship_lane_building();
    }
}

/* --- 0x80148790: the script places the enemy's action on a round --- */

#define SHIP_SCRIPT_PLACE_ENEMY_ACTION_RECORD(index) (&ship_route_table[ship_pending_route].records[index])

void ship_script_place_enemy_action(s32 index, s32 kind, s32 mode, s32 value, s32 extent)
{
    char *strings;
    s32 column;

    strings = ship_route_strings;
    if (ship_pending_route == -1) {
        debug_print_compiled_out(strings + 0x124);
    }
    column = index % ship_rounds_per_turn;
    if ((u32)index >= ship_round_limit) {
        debug_print_compiled_out(strings + 0x168);
    }
    if (SHIP_SCRIPT_PLACE_ENEMY_ACTION_RECORD(index)->kind_48 != -1) {
        debug_print_compiled_out(strings + 0x190, ship_pending_route, index);
    }
    if (kind == 0) {
        if (mode < 0) {
            debug_print_compiled_out(strings + 0x1C4, ship_pending_route, index);
        }
        if (mode == 1) {
            if (extent < 0) {
                extent = 1;
            } else if (extent + column > ship_rounds_per_turn) {
                extent = ship_rounds_per_turn - column;
            }
        } else if (mode == 2) {
            if (extent < column) {
                extent = column;
            } else if (extent >= ship_rounds_per_turn) {
                extent = ship_rounds_per_turn - 1;
            }
        }
    }
    if (kind == 0) {
        kind = 4;
    } else if (kind == 1) {
        kind = 5;
    } else if (kind == 2) {
        kind = 6;
    } else if (kind == 3) {
        kind = 3;
    }
    SHIP_SCRIPT_PLACE_ENEMY_ACTION_RECORD(index)->kind_48 = kind;
    SHIP_SCRIPT_PLACE_ENEMY_ACTION_RECORD(index)->mode_4C = mode;
    SHIP_SCRIPT_PLACE_ENEMY_ACTION_RECORD(index)->value_50 = value;
    SHIP_SCRIPT_PLACE_ENEMY_ACTION_RECORD(index)->extent_54 = extent;
}

/* --- 0x80148954: publish one decoded parameter record into the active table --- */

/*
 * ship_script_publish_parameter_record: publish one decoded parameter record into the active table.
 *
 * Game: narrows the words and calls the publication helper.
 * In: as the decompiled source.
 * Out: none.
 * Side effects: writes the table.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_script_publish_parameter_record(ShipScriptPublishParameterRecordValues *values)
{
    u32 record_index;
    s32 delta;
    s32 value_08;
    s32 value_0c;
    s32 value_10;
    s32 value_14;
    s32 value_18;
    s32 value_1c;
    u16 value_20;
    u16 value_24;
    u16 value_26;
    u16 value_28;
    u16 value_2a;
    char *message;

    message = ship_route_strings;
    record_index = values->record_index & 0xFFFF;
    value_20 = (u16)values->value_20;
    delta = values->delta;
    value_08 = values->value_08;
    value_0c = values->value_0c;
    value_10 = values->value_10;
    value_14 = values->value_14;
    value_18 = values->value_18;
    value_1c = values->value_1c;
    value_24 = values->value_24;
    value_26 = values->value_26;
    value_28 = values->value_28;
    value_2a = values->value_2a;

    if (ship_pending_route == -1) {
        debug_print_compiled_out(message + 0x1F4);
    }
    if (record_index >= 4) {
        debug_print_compiled_out(message + 0x234);
    }

    if (ship_route_table[ship_pending_route].records[record_index].index != -1) {
        debug_print_compiled_out(message + 0x254, ship_pending_route, record_index);
    }

    ship_route_table[ship_pending_route].records[record_index].index = record_index;
    ship_route_table[ship_pending_route].records[record_index].duration = delta;
    ship_route_table[ship_pending_route].records[record_index].start = value_08;
    ship_route_table[ship_pending_route].records[record_index].value_0C = value_0c;
    ship_route_table[ship_pending_route].records[record_index].value_10 = value_10;
    ship_route_table[ship_pending_route].records[record_index].value_14 = value_14;
    ship_route_table[ship_pending_route].records[record_index].value_18 = value_18;
    ship_route_table[ship_pending_route].records[record_index].value_1C = value_1c;
    ship_route_table[ship_pending_route].records[record_index].ship_id = (s32)value_20;
    ship_route_table[ship_pending_route].records[record_index].value_24 = value_24;
    ship_route_table[ship_pending_route].records[record_index].value_28 = value_26;
    ship_route_table[ship_pending_route].records[record_index].value_2C = value_28;
    ship_route_table[ship_pending_route].records[record_index].value_30 = value_2a;
    ship_route_table[ship_pending_route].records[record_index].value_34 = values->value_2c;
    ship_route_table[ship_pending_route].records[record_index].value_38 = values->value_30;
    ship_route_table[ship_pending_route].records[record_index].value_3C = values->value_34;
    ship_route_table[ship_pending_route].records[record_index].value_40 = values->value_38;
    ship_route_table[ship_pending_route].records[record_index].value_44 = values->value_3c;
    ship_route_table[ship_pending_route].records[record_index].value_46 = values->value_3e;

    ship_route_table[ship_pending_route].count += 1;
    ship_route_table[ship_pending_route].total += delta;
    ship_table_record_refresh_bytes(ship_pending_route, record_index);
}

/* --- 0x80148BE8: route entries allocation --- */

void ship_route_entries_allocate(s32 index)
{
    s32 i;

    if (ship_pending_route != index) {
        debug_print_compiled_out(ship_route_entries_error, index);
    }
    ship_route_table[index].records = arena_allocate_or_move_list0(ship_route_table[index].records, ship_route_table[index].count * 0x58);
    for (i = 0; i < ship_route_table[index].count; i++) {
        if (((s32 *)ship_route_table[index].records)[i * 0x16] == -1) {
            debug_print_compiled_out(ship_route_entries_error2, index);
        }
    }
    ship_pending_route = -1;
}

/* --- 0x80148CAC: give a table entry a fresh 0x160-byte state record --- */

/*
 * ship_route_entry_init_state: give a table entry a fresh 0x160-byte state record.
 *
 * Game: reports an already selected or out-of-range index, else allocates and clears the record.
 * In: as the decompiled source.
 * Out: none.
 * Side effects: allocates.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_route_entry_init_state(s32 value) {
    char *message = ship_route_strings;

    if (ship_pending_route != -1) {
        debug_print_compiled_out(message + 0x2F4, value);
    }
    if (value < 0 || value >= 0x20) {
        debug_print_compiled_out(message + 0x334, value);
    }

    if (ship_route_table[value].records != 0) {
        debug_print_compiled_out(message + 0x368, value);
    }

    ship_pending_route = value;
    ship_route_table[value].records = arena_allocate_counted_flagged_list0(1, 0x160);
    (*(s32 *)&ship_round_limit) = 4;
    ship_route_table[value].total = 0;
    ship_route_table[value].records[0].index = -1;
    ship_route_table[value].records[0].kind_48 = -1;
    ship_route_table[value].records[1].index = -1;
    ship_route_table[value].records[1].kind_48 = -1;
    ship_route_table[value].records[2].index = -1;
    ship_route_table[value].records[2].kind_48 = -1;
    ship_route_table[value].records[3].index = -1;
    ship_route_table[value].records[3].kind_48 = -1;
    ship_route_entry_count += 1;
}

/* --- 0x80148DDC: frees the ship_scene_buffer buffer (allocated by ship_route_scene_reset_globals) --- */

/*
 * Frees the ship_scene_buffer buffer (allocated by ship_route_scene_reset_globals); the pointer
 * is left dangling.
 */
void ship_route_entries_free(void) {
    if ((*(void* *)&ship_scene_buffer) != 0) {
        arena_free_list0_clone((*(void* *)&ship_scene_buffer));
    }
}

/* --- 0x80148E08: reset the route scene's globals --- */

/*
 * Departure from the decomp: the
 * current route ship_selected_route is a pointer global (ship_weighted_record_slot_base, ship_clock_route_entry,
 * ship_route_selection_begin and the others declare it a pointer to a route table entry; host
 * layout), so it is cleared as a pointer instead of through the low half of an s32.
 * Port rule: preserve retail ABI and data assumptions.
 *
 * Drops the pending index and the current route, clears ship_party_menu_active and allocates the
 * 0xF00-word buffer ship_scene_buffer.
 */

/* Resets scene globals and allocates the ship_scene_buffer buffer. */
void ship_route_scene_reset_globals(void) {
    ship_route_pending = -1;
    ship_party_menu_active = 0;
    (*(void * *)&ship_scene_buffer) = arena_allocate_counted_flagged_list0(0xF00, 4);
    ship_selected_route = 0;
}

/* --- 0x80148E4C: unlinks a node from its owner list and clears its first word --- */

/* Unlinks a node from its owner list and clears its first word. */
void ship_node_unlink_and_clear(void *obj) {
    ship_node_unlink(obj);
    *(u32 *)obj = 0;
}

/* --- 0x80148E80: unlinks a node (owner +8, prev +0x10, next +0x14) from its owner's list --- */

/*
 * Unlinks a node (owner +8, prev +0x10, next +0x14) from its owner's list.
 * Owner +4 tracks the node with no next, +0x0C the node with no prev.
 */
void ship_node_unlink(LinkNode *node) {
    LinkNode *prev = node->prev;
    LinkOwner *owner = node->owner;
    LinkNode *next = node->next;

    if (next != 0) {
        next->prev = prev;
    } else if (owner != 0) {
        /* no next: prev becomes the owner's last node */
        owner->head = prev;
    }

    if (prev != 0) {
        prev->next = next;
    }

    if (owner != 0 && prev == 0) {
        /* no prev: next becomes the owner's first node */
        owner->tail = next;
    }

    node->owner = 0;
    node->prev = 0;
    node->next = 0;
}

/* --- 0x80148EDC: destroys a node and the chain below it (child +4), deepest first --- */

/*
 * Destroys a node and the chain below it (child +4), deepest first:
 * each node is unlinked (ship_node_unlink_and_clear) and freed (arena_free_list0_clone). The eight
 * spelled-out levels mirror retail's inlined recursion.
 */
void ship_node_destroy_chain(CleanupNode *obj) {
    CleanupNode *node1;
    CleanupNode *node2;
    CleanupNode *node3;
    CleanupNode *node4;
    CleanupNode *node5;
    CleanupNode *node6;
    CleanupNode *node7;
    CleanupNode *node8;
    CleanupNode *next;

    if (obj != 0) {
        node1 = obj->child;
        if (node1 != 0) {
            if (node1 != 0) {
                node2 = node1->child;
                if (node2 != 0) {
                    if (node2 != 0) {
                        node3 = node2->child;
                        if (node3 != 0) {
                            if (node3 != 0) {
                                node4 = node3->child;
                                if (node4 != 0) {
                                    if (node4 != 0) {
                                        node5 = node4->child;
                                        if (node5 != 0) {
                                            if (node5 != 0) {
                                                node6 = node5->child;
                                                if (node6 != 0) {
                                                    if (node6 != 0) {
                                                        node7 = node6->child;
                                                        if (node7 != 0) {
                                                            if (node7 != 0) {
                                                                node8 = node7->child;
                                                                if (node8 != 0) {
                                                                    if (node8 != 0) {
                                                                        next = node8->child;
                                                                        if (next != 0) {
                                                                            ship_node_destroy_chain(next);
                                                                            node8->child = 0;
                                                                        }
                                                                        ship_node_unlink_and_clear(node8);
                                                                        arena_free_list0_clone(node8);
                                                                    }
                                                                    node7->child = 0;
                                                                }
                                                                ship_node_unlink_and_clear(node7);
                                                                arena_free_list0_clone(node7);
                                                            }
                                                            node6->child = 0;
                                                        }
                                                        ship_node_unlink_and_clear(node6);
                                                        arena_free_list0_clone(node6);
                                                    }
                                                    node5->child = 0;
                                                }
                                                ship_node_unlink_and_clear(node5);
                                                arena_free_list0_clone(node5);
                                            }
                                            node4->child = 0;
                                        }
                                        ship_node_unlink_and_clear(node4);
                                        arena_free_list0_clone(node4);
                                    }
                                    node3->child = 0;
                                }
                                ship_node_unlink_and_clear(node3);
                                arena_free_list0_clone(node3);
                            }
                            node2->child = 0;
                        }
                        ship_node_unlink_and_clear(node2);
                        arena_free_list0_clone(node2);
                    }
                    node1->child = 0;
                }
                ship_node_unlink_and_clear(node1);
                arena_free_list0_clone(node1);
            }
            obj->child = 0;
        }
        ship_node_unlink_and_clear(obj);
        arena_free_list0_clone(obj);
    }
}

/* --- 0x80149070: release the shared 500-slot table --- */

/*
 * Departure from the decomp: the
 * table ship_shared_table is 500 four-byte words (ship_shared_table_allocate allocates 0x1F4 * 4 and
 * clears 0x7D0 bytes), so its entries are guest addresses (guest.h), read through
 * HOST(). The decomp walks it at a 4-byte stride with `void *` loads and stores, so on
 * the host each read took two words and the last store wrote four bytes past the block.
 * Retail references the table only from ship_shared_table_allocate, ship_shared_table_release and ship_shared_table_release_finished, so
 * no code stores an entry and every slot stays 0.
 * Port rule: preserve retail ABI and data assumptions; decision 0008 (see
 * the development notes).
 *
 * Releases every non-null entry through ship_node_destroy_chain and clears it, frees the table and
 * clears the table pointer.
 */

void ship_shared_table_release(void) {
    GuestPtr zero;
    LoopClearState state;

    state.count = 0;
    zero = (GuestPtr)state.count;
    state.offset = state.count;
    do {
        if (ship_shared_table != 0) {
            GuestPtr obj = *(GuestPtr *)((char *)ship_shared_table + state.offset);
            if (obj != 0) {
                ship_node_destroy_chain(HOST(obj));
            }
            *(GuestPtr *)((char *)ship_shared_table + state.offset) = zero;
        }
        state.count++;
        state.offset += 4;
    } while (state.count < 0x1F4);

    arena_free_list0_clone(ship_shared_table);
    ship_shared_table = 0;
}

/* --- 0x801490F4: allocate the shared 500-entry table --- */

/*
 * ship_shared_table_allocate: allocate the shared 500-entry table.
 *
 * Game: allocates 500 four-byte elements into ship_shared_table and clears them.
 * In: none.
 * Out: none.
 * Side effects: allocates.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_shared_table_allocate(void) {
    void *allocation = arena_allocate_counted_flagged_list0(0x1F4, 4);

    (*(void * *)&ship_shared_table) = allocation;
    memset(allocation, 0, 0x7D0);
}

/* --- 0x8014912C: release finished entries of the shared 500-slot table --- */

/*
 * Departure from the decomp: the table ship_shared_table is 500 four-byte words (ship_shared_table_allocate
 * allocates 0x1F4 * 4 and clears 0x7D0 bytes), so its entries are guest addresses
 * (guest.h), read through HOST(). The decomp indexes it as `void *[500]`, so on the
 * host it read and cleared twice the block's size, and any nonzero word past the block
 * went to ship_node_destroy_chain as a node. Retail references the table only from ship_shared_table_allocate,
 * ship_shared_table_release and ship_shared_table_release_finished, so no code stores an entry and every slot stays 0.
 * Port rule: preserve retail ABI and data assumptions; decision 0008 (see
 * the development notes).
 *
 * Walks the 500 slots; for every non-null slot whose field_index_get(i * 100) query
 * returns null, re-checks the table and the slot, releases the entry through
 * ship_node_destroy_chain and clears the slot. A null table returns at once.
 */

void ship_shared_table_release_finished(void)
{
    u32 i;
    s32 k;

    if (ship_shared_table == 0) {
        return;
    }
    for (i = 0; i < 500; i++) {
        if (ship_shared_table[i] != 0 && field_index_get(i * 100) == 0) {
            k = i;
            if (ship_shared_table != 0) {
                if (ship_shared_table[k] != 0) {
                    ship_node_destroy_chain(HOST(ship_shared_table[k]));
                }
                ship_shared_table[k] = 0;
            }
        }
    }
}

/* --- 0x801491CC: sequence task state machine --- */

/*
 * Departure from the decomp: the field
 * message queue field_message_queue keeps its retail 0x10-byte records of four u32 words,
 * so the posted object at +0x0C is a guest address (guest.h), as script_command_post_object posts
 * it, instead of a pointer that would make the record 0x18 bytes on a 64-bit host.
 * The kind-9 object keeps its retail header: +0x00 the state word and +0x04 the task
 * record's index, which script_command_parse stores there and script_task_destruct takes as an s32;
 * the decomp's `void *` would read +0x08 on the host. The child is the task's actor
 * (its 0x270-byte payload, task slot 0 at host +0x28 as task.h has it), which keeps
 * its retail layout: its field record (+0x1C8) and owner (+0x1CC) slots are guest
 * addresses, and so is the record's parameter list (+0x10, model_data.h).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header and actor layout).
 *
 * Initializes the route and the maximum sequence bound, creates the sequence
 * resources and falls through to setup. State 1 polls the kind-9 record (marking its
 * object finished and destroying its task for statuses below 3), advancing to state
 * 2 or resetting child routes by status. State 2 advances the sequence; states 3 and
 * 0xFE stay dormant; states 4 and 0xFF reset child routes and release the resources.
 */

static inline void initialize_sequence_bounds(FieldActor *child) {
    ShipSequenceTaskList *list;
    ShipSequenceTaskEntry *entry;
    u32 max;
    s32 limit;
    s32 i;

    max = 0;
    child->delay = 0;
    list = (ShipSequenceTaskList *)HOST(((ShipSequenceTaskGroup *)HOST(child->input))->list_10);
    entry = list->entries;
    limit = list->count - 1;
    i = 1;
    for (; i < limit; i += 2) {
        if (entry->index > max) {
            max = entry->index;
        }
        entry++;
    }
    child->timer_1FE_u16 = max + 1;
}

static inline s32 query_state(FieldActor *child) {
    ShipSequenceTaskGroup *group;
    ShipSequenceTaskRecord *record;
    ShipSequenceTaskRecordPayload *payload;
    s32 result;
    if (child == 0)
        goto fail;
    group = (ShipSequenceTaskGroup *)HOST(child->input);
    if (group == 0)
        goto fail;
    record = field_record_find_lowest(9, group->value_04 & 0xFFFF);
    if (record == 0)
        goto fail;
    payload = (ShipSequenceTaskRecordPayload *)HOST(record->payload_0C);
    payload->mode_00 = 2;
    result = record->packed_08 >> 16;
    if (result < 3)
        script_task_destruct(payload->value_04);
    return result;
fail:
    return 0;
}
void ship_sequence_task(ShipSequenceTaskObject *object) {
    ShipSequenceTaskObject *self = object;
    FieldActor *child = self->child_24;
    switch (self->state_19) {
    case 0:
        initialize_sequence_bounds(self->child_24);
        ship_actor_create_script_state(self);
        child->marker_26C = 1;
        self->state_19 = 1;
    case 1: {
        s32 state = query_state(child);
        if (state != 0) {
            switch (state) {
            case 1:
                self->state_19 = 2;
                break;
            case 2:
                ship_sequence_start_ships(child);
                break;
            }
        }
        break;
    }
    case 2:
        if (ship_sequence_advance_ships(child, 0) == 0)
            self->state_19 = 1;
        if (query_state(child) == 2) {
            ship_sequence_start_ships(child);
            self->state_19 = 1;
        }
        break;
    case 3:
    case 0xFE:
        break;
    case 4:
    case 0xFF:
        ship_sequence_start_ships(child);
        actor_script_state_free(child);
        self->flags_18 |= 0x40;
        break;
    }
}

/* --- 0x801493EC: create an actor's script state, the "sb_geff" twin of actor_script_state_create --- */

#define SOURCE(owner) ((ShipActorCreateScriptStateSource *)HOST((owner)->source_1C8))

#define RESOURCE(word) ((ShipActorCreateScriptStateResource *)HOST(word))

/*
 * Departure from the decomp: the actor (a 0x270-byte payload) and its script
 * state (0x320 bytes, allocated here) keep their retail layout, so the actor's model
 * (+0xE4), collision (+0x1B8), field record (+0x1C8) and state (+0x1D8) slots and
 * the state's task (+0x04), resource (+0x84/+0x88/+0x8C) and callback (+0x260) slots
 * hold guest addresses (guest.h). The task goes in as its guest address; the
 * callbacks are copied from actor_message_table, whose words are the default handlers'
 * retail addresses (config/data_layouts.json), so they need no conversion. The
 * record keeps its retail layout (model_data.h): its texture list (+0x20) is a guest
 * address. The resources are Ninja objects of the model file (ninja_tree_find_material_key finds
 * them), which keep their retail layout (collision_list_from_tree, collision_list_build_attach): the child link
 * at +0x2C is a guest address, read through HOST(). Task slot 0 is at host +0x28, as
 * the host header (task.h) has it.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header and actor layout).
 *
 * The same steps as actor_script_state_create (with its own "sb_geff" error text), except that
 * it leaves the state's +0x78 bytes as they are.
 */

s32 ship_actor_create_script_state(SkiesTask *task)
{
    ShipActorCreateScriptStateOwner *owner;
    ShipActorCreateScriptStateData *data;
    u16 id;
    s16 value;
    s32 i;

    owner = ((ShipActorCreateScriptStateOwner *)TASK_SLOT0(task));
    if (owner->data_1D8 != 0) {
        debug_print_compiled_out("ERROR:sb_geff_scptTskInit twice call!! #%d (%s)", owner->id_17A, SOURCE(owner)->name_24);
    }
    if (owner->data_1D8 == 0) {
        owner->data_1D8 = GUEST(arena_allocate_counted_list0(1, 800));
        if (owner->data_1D8 == 0) {
            return 0;
        }
    }
    data = (ShipActorCreateScriptStateData *)HOST(owner->data_1D8);
    data->owner_04 = GUEST(task);
    for (i = 0; i < 47; i++) {
        data->callbacks_260[i] = actor_message_table[i].primary;
    }
    data->callbacks_260[47] = 0;
    data->word_08 = 0;
    data->word_90 = 0;
    data->half_18 = -1;
    data->flags_00 &= ~0x100U;
    data->flags_00 &= ~0x8U;
    data->flags_00 &= ~0x2U;
    data->flags_00 &= ~0x80U;
    data->word_178 = 0;
    data->word_180 = 0;
    data->word_17C = 0;
    if (owner->source_1C8 != 0) {
        if ((owner->id_17A >= 3000 && owner->id_17A <= 3999) || (owner->id_17A >= 0xC3B4 && owner->id_17A <= 50999) || fn_8025EF88("man", SOURCE(owner)->name_24) == 0) {
            data->flags_00 |= 0x80;
            data->scale_19C = 1.0f;
        }
    }
    data->half_1E = -1;
    data->word_6C = 0;
    data->word_70 = 1;
    data->word_74 = 0;
    if (SOURCE(owner)->resource_20 != 0) {
        texture_cache_register_list(HOST(SOURCE(owner)->resource_20));
    }
    if (owner->route_1B8 != 0) {
        id = ((ShipActorCreateScriptStateRoute *)HOST(owner->route_1B8))->id_2A;
        if (id == 0xFFFF) {
            id = owner->id_17A;
        }
    } else {
        id = owner->id_17A;
    }
    data->kind_10 = gate_id_block(id);
    data->half_14 = gate_id_hundreds(id);
    data->half_16 = route_id_tens_digit(id);
    data->half_0E = 0;
    if (route_gate_id_valid(id) != 0) {
        data->flags_00 |= 0x40;
    } else {
        data->flags_00 &= ~0x40U;
    }
    if ((data->flags_00 & 0x40) != 0) {
        value = 0;
        if (data->kind_10 == 1) {
            value = 3;
        }
        data->half_0E = value;
    }
    data->flags_00 |= 0x10;
    data->resource_84 = GUEST(ninja_tree_find_material_key(model_chunk_skip_known_header(HOST(owner->value_E4)), 0xFF0000));
    data->resource_88 = GUEST(ninja_tree_find_material_key(model_chunk_skip_known_header(HOST(owner->value_E4)), 0xFF00));
    data->resource_8C = GUEST(ninja_tree_find_material_key(model_chunk_skip_known_header(HOST(owner->value_E4)), 0xFF));
    data->word_E0 = 0;
    data->word_12C = 0;
    data->word_94 = 0;
    data->word_124 = 0;
    data->word_170 = 0;
    data->word_D8 = 0;
    data->half_0C = 0;
    words_clear_block(data->block_1A4, 0xBC);
    if (data->resource_84 != 0 && RESOURCE(data->resource_84)->model_2C != 0) {
        data->x_48 = ((ShipActorCreateScriptStateModel *)HOST(RESOURCE(data->resource_84)->model_2C))->x_14;
        data->y_4C = ((ShipActorCreateScriptStateModel *)HOST(RESOURCE(data->resource_84)->model_2C))->y_18;
        data->z_50 = ((ShipActorCreateScriptStateModel *)HOST(RESOURCE(data->resource_84)->model_2C))->z_1C;
    }
    return 1;
}

/* --- 0x801497CC: start the ships of the current sequence step --- */

/*
 * Departure from the decomp: the owner and the ships' objects are actors (0x270-byte payloads), which keep
 * their retail layout (Decision 0009): the owner's field record (+0x1C8) and the
 * objects' script state (+0x1D8) are guest addresses, and so is the record's parameter
 * list (+0x10, model_data.h). The route base (+0x1DC) is a u32 id that the decomp adds
 * through a `u8 *`; it is added as a u32. A ship's task keeps slot 0 at host +0x28
 * (task.h).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header and actor layout).
 *
 * Clears the current step and, for each (resource, route) entry of the record's
 * parameter list, looks up the ship by route base plus resource id; a ship whose
 * object is ready (+0x26C == 1) and accepts the start (attached_child_state_code) is marked handled
 * (+0x1FB) and moved to state 1.
 */

void ship_sequence_start_ships(ShipSequenceStartShipsOwner *owner)
{
    ShipSequenceStartShipsList *list;
    ShipSequenceStartShipsShip *ship;
    u8 one;
    s32 limit;
    ShipSequenceStartShipsEntry *entry;
    s32 i;
    u32 route_base;

    list = (ShipSequenceStartShipsList *)HOST(((ShipSequenceStartShipsGroup *)HOST(owner->group_1C8))->list_10);
    if (list != 0) {
        route_base = owner->route_base_1DC;
        entry = list->entries;
        limit = list->count;
        limit--;
        owner->current_1FC = 0;
        one = 1;
        i = 1;
        for (; i < limit; entry++, i += 2) {
            ship = field_record_spawned_object(route_base + entry->resource_id);
            if (ship != 0) {
                if (ship->resource_24->ready_26C == 1 &&
                    attached_child_state_code(ship->resource_24) == 1) {
                    ship->resource_24->handled_1FB = one;
                    ship->state_19 = one;
                }
            }
        }
    }
}

/* --- 0x80149870: advance the ships of the current sequence step --- */

/*
 * Departure from the decomp: the owner is an actor (a 0x270-byte payload), which keeps its retail layout
 * (Decision 0009): its field record (+0x1C8) is a guest address, and so is the
 * record's parameter list (+0x10, model_data.h). The route base (+0x1DC) is a u32 id
 * that the decomp adds through a `u8 *`; it is added as a u32. A ship's task keeps
 * slot 0 at host +0x28 (task.h).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header and actor layout).
 *
 * For each (resource, route) entry of the record's parameter list on the current step,
 * a ship whose object is ready (+0x26C == 1) in state 1 is marked handled (+0x1FA) and
 * moved to state 2. At the last step (+0x1FE) wraps to 0 and returns whether the
 * list's state word is 0; otherwise advances the step and returns 1.
 */

s32 ship_sequence_advance_ships(ShipSequenceAdvanceShipsOwner *owner, s32 unused1) {
    s32 limit;
    ShipSequenceStartShipsEntry *entry;
    u32 route_base;
    ShipSequenceStartShipsList *list;
    s32 i;
    ShipSequenceAdvanceShipsShip *ship;
    ShipSequenceAdvanceShipsResource *resource;
    u32 active;

    list = (ShipSequenceStartShipsList *)HOST(((ShipSequenceStartShipsGroup *)HOST(owner->group_1C8))->list_10);
    if (list == 0) {
        return 0;
    }

    entry = list->entries;
    route_base = owner->route_base_1DC;
    i = 1;
    limit = list->count - 1;
    for (; i < limit; entry++, i += 2) {
        u32 offset = entry->resource_id;

        if (offset != 0 && owner->current_1FC == entry->route_id) {
            ship = field_record_spawned_object(route_base + offset);
            if (ship != 0) {
                resource = ship->resource_24;
                active = (u32)__cntlzw(1 - resource->ready_26C) >> 5;
                if (active && ship->state_19 == 1) {
                    resource->handled_1FA = 1;
                    ship->state_19 = 2;
                }
            }
        }
    }

    if (owner->current_1FC == owner->limit_1FE) {
        owner->current_1FC = 0;
        return list->state == 0;
    }

    owner->current_1FC++;
    return 1;
}
