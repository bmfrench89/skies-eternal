/*
 * level_up_panels: the result screen's level-up queue panels.
 */

#include "guest.h"
#include "sprite.h"
#include "widescreen_pin.h" /* skies: --widescreen edge pins */
#include "panel_record.h"
#include "pad_record.h"
#include "magic_record.h"
#include "character_record.h"
#include "game_progress.h"
#include "battle_result.h"

extern const char *skies_language_string(const char *us);

extern const char *skies_language_text_at(unsigned int address, const char *us);
extern int skies_language_european(void);

typedef signed char s8;

typedef unsigned char u8;
typedef signed short s16;
typedef unsigned short u16;
typedef signed int s32;
typedef unsigned int u32;
typedef float f32;

typedef struct BattleResultsStepMember {
    s16 id_00;
    s8 level_02;
    u8 pad_03;
} BattleResultsStepMember;

typedef struct BattleResultsStepStatus {
    u8 pending_00;
    u8 pad_01;
    u8 mode_02;
    u8 pad_03[0x14];
    u8 learned_17;
    u8 pad_18[0x2A];
} BattleResultsStepStatus;

typedef struct BattleResultsStepSlot {
    s16 current_00;
    s8 shown_02[6];
    s16 widgets_08[6];
} BattleResultsStepSlot;

typedef struct BattleResultsStepPanel {
    s16 flags_00;
    u8 pad_02[0x02];
    u32 color_04;
    u32 color_08;
    u32 color_0c;
    s16 value_10;
    s16 value_12;
    s16 value_14;
    s16 value_16;
} BattleResultsStepPanel;

typedef struct BattleResultsStepWidget {
    u8 pad_00[0x04];
    f32 x_04;
    f32 y_08;
    u8 pad_0c[0x38];
    s16 value_44;
    u8 pad_46[0x26];
} BattleResultsStepWidget;

typedef struct BattleResultsStepGrowth {
    s16 value_00;
    s16 value_02;
    u8 pad_04[0x04];
    u8 active_08;
    u8 list_09[99];
    u8 flag_6c;
    u8 flag_6d;
} BattleResultsStepGrowth;

typedef struct BattleResultsStepEvent {
    u8 pad_00[0x04];
    s16 type_04;
    s16 value_06;
    s16 flags_08;
    s16 value_0a;
} BattleResultsStepEvent;

typedef struct BattleResultsStepScreen {
    u32 escaped_00;
    u32 state_04;
    u32 done_08;
    s32 count_0c;
    s32 exp_10;
    s32 gold_14;
    s32 total_18;
    s32 remaining_1c;
    s32 bonus_20;
    s32 shown_24;
    BattleResultsStepMember members_28[3];
    s8 pending_34[4];
    s8 mode_38[4];
    u8 pad_3c[0x04];
    s32 timer_40;
    s32 added_44;
    s32 value_48;
    f32 fade_4c;
    u8 pad_050[0x170];
    BattleResultsStepStatus status_1c0[4];
    BattleResultsStepSlot slots_2c8[4];
    u8 pad_318[0x58];
    BattleResultsStepPanel panels_370[22];
    BattleResultsStepWidget widgets_580[22];
    BattleResultsStepGrowth growth_ec8[4];
    u8 pad_1080[0x470];
    s16 event_index_14f0;
    s16 levelled_14f2;
    u8 pad_14f4[0x44];
    BattleResultsStepEvent events_1538[16];
} BattleResultsStepScreen;

typedef struct BattleResultsDrawMemberRowsMember {
    u8 pad_00[4];
    u16 param_04;
    u16 param_06;
    u16 param_08;
    u16 param_0A;
    u16 param_0C;
    u16 param_0E;
    u16 param_10;
    u16 param_12;
    u16 param_14;
    u8 pad_16[4];
    s8 pair_1A[2];
    s8 pair_1C[2];
    s8 queue_1E[0x24];
} BattleResultsDrawMemberRowsMember;

typedef struct BattleResultsDrawMemberRowsEntry {
    s16 side_00;
    s8 shown_02[2];
    s16 kind_04[2];
    s16 index_08[2];
    f32 value_0C[2];
} BattleResultsDrawMemberRowsEntry;

typedef struct BattleResultsDrawMemberRowsRecord {
    u8 pad_00[4];
    s32 total_04;
    s32 next_08;
} BattleResultsDrawMemberRowsRecord;

typedef struct BattleResultsDrawMemberRowsState {
    u8 pad_00[0x0C];
    s32 count_0C;
    u8 pad_10[0x40];
    BattleResultsDrawMemberRowsRecord records_50[4];
    u8 targets_80[4][0x38];
    u8 pad_160[0x60];
    BattleResultsDrawMemberRowsMember members_1C0[4];
    BattleResultsDrawMemberRowsEntry entries_2C8[4];
} BattleResultsDrawMemberRowsState;

typedef struct LevelUpFlagPendingStats {
    s8 job_00;
    u8 bonus_01;
    u8 pad_02[2];
    s32 exp_04;
    s32 next_08;
} LevelUpFlagPendingStats;

typedef struct LevelUpFlagPendingMember {
    u8 active_00;
    u8 pad_01[0x41];
} LevelUpFlagPendingMember;

typedef struct LevelUpFlagPendingStatus {
    u8 flag_00;
    u8 slots_01[0x6D];
} LevelUpFlagPendingStatus;

typedef struct LevelUpFlagPendingEvent {
    u8 pad_00[4];
    s16 kind_04;
    s16 value_06;
    s16 flags_08;
    s16 active_0A;
} LevelUpFlagPendingEvent;

typedef struct LevelUpFlagPendingGrowth {
    s32 progress_00[6];
    s16 step_18[6];
    s8 count_24[6];
    s16 total_2A[6];
    u8 pad_36[2];
} LevelUpFlagPendingGrowth;

typedef struct LevelUpFlagPendingState {
    u8 pad_00[0xC];
    s32 count_0C;
    u8 pad_10[4];
    s32 delay_14;
    u8 pad_18[0x1C];
    s8 levels_34[4];
    u8 pad_38[0x18];
    LevelUpFlagPendingStats stats_50[4];
    LevelUpFlagPendingGrowth growth_80[4];
    u8 pad_160[0x60];
    LevelUpFlagPendingMember members_1C0[4];
    u8 pad_2C8[0xC08];
    LevelUpFlagPendingStatus status_ED0[4];
    u8 pad_1088[0x46A];
    s16 pending_14F2;
    u8 pad_14F4[0x44];
    LevelUpFlagPendingEvent events_1538[16];
} LevelUpFlagPendingState;

typedef struct LevelUpFlagPendingTables {
    s32 exp_000[6][99];
    s16 growth_948[6][6][6];
} LevelUpFlagPendingTables;

typedef struct BattleResultsAwardExperienceStatus {
    u8 flag_00;
    u8 pad_01[0x6D];
} BattleResultsAwardExperienceStatus;

typedef struct BattleResultsAwardExperienceEvent {
    u8 pad_00[4];
    s16 kind_04;
    s16 value_06;
    s16 flags_08;
    s16 field_0A;
} BattleResultsAwardExperienceEvent;

typedef struct BattleResultsAwardExperienceState {
    u8 pad_00[4];
    s32 phase_04;
    u8 pad_08[4];
    s32 count_0C;
    s32 gain_10;
    u8 pad_14[0x20];
    s8 levels_34[4];
    u8 pad_38[0x18];
    LevelUpFlagPendingStats stats_50[4];
    u8 pad_80[0x140];
    LevelUpFlagPendingMember members_1C0[4];
    u8 pad_2C8[0xC08];
    BattleResultsAwardExperienceStatus status_ED0[4];
    u8 pad_1088[0x46A];
    s16 pending_14F2;
    u8 pad_14F4[0x44];
    BattleResultsAwardExperienceEvent events_1538[16];
} BattleResultsAwardExperienceState;

typedef struct LevelUpFlagPendingTwinState {
    u8 pad_00[0xC];
    s32 count_0C;
    s32 delay_10;
    u8 pad_14[0x20];
    s8 levels_34[4];
    u8 pad_38[0x18];
    LevelUpFlagPendingStats stats_50[4];
    u8 pad_80[0x140];
    LevelUpFlagPendingMember members_1C0[4];
    u8 pad_2C8[0xC08];
    BattleResultsAwardExperienceStatus status_ED0[4];
    u8 pad_1088[0x46A];
    s16 pending_14F2;
    u8 pad_14F4[0x44];
    LevelUpFlagPendingEvent events_1538[16];
} LevelUpFlagPendingTwinState;

typedef struct BattleResultsUpdateMemberPanelsMember {
    u8 active_00;
    u8 pad_01;
    u8 flags_02;
    u8 pad_03[0x14];
    u8 pending_17;
    u8 cursor_18;
    u8 toggle_19;
    s8 pairs_1A[4];
    s8 queue_1E[0x24];
} BattleResultsUpdateMemberPanelsMember;

typedef struct BattleResultsUpdateMemberPanelsObject {
    u8 pad_00[4];
    f32 x_04;
    f32 y_08;
    u8 pad_0C[0x60];
} BattleResultsUpdateMemberPanelsObject;

typedef struct BattleResultsUpdateMemberPanelsState {
    u8 pad_00[0x0C];
    s32 count_0C;
    u8 pad_10[0x1B0];
    BattleResultsUpdateMemberPanelsMember members_1C0[4];
    BattleResultsDrawMemberRowsEntry entries_2C8[4];
    u8 pad_318[0x10];
    f32 first_328[4];
    f32 second_338[4];
    u8 pad_348[0x238];
    BattleResultsUpdateMemberPanelsObject objects_580[0x16];
    u8 pad_EC8[0x628];
    s16 head_14F0;
    u8 pad_14F2[0x46];
    BattleResultsAwardExperienceEvent events_1538[15];
} BattleResultsUpdateMemberPanelsState;

typedef struct BattleResultsAdvanceLevelUpQueueRecord {
    s16 flags_00;
    u8 pad_02[2];
    u32 value_04;
    u32 value_08;
    u32 value_0C;
    s16 field_10;
    s16 field_12;
    s16 field_14;
    s16 field_16;
} BattleResultsAdvanceLevelUpQueueRecord;

typedef struct BattleResultsAdvanceLevelUpQueueQueue {
    s16 busy_00[2];
    u8 pad_04[4];
    s8 shift_08;
    s8 slots_09[99];
    s8 current_6C[2];
} BattleResultsAdvanceLevelUpQueueQueue;

typedef struct BattleResultsAdvanceLevelUpQueueState {
    u8 pad_00[4];
    u32 phase_04;
    u8 pad_08[4];
    s32 count_0C;
    u8 pad_10[0x24];
    s8 levels_34[4];
    s8 pending_38[4];
    u8 pad_3C[0x14];
    LevelUpFlagPendingStats stats_50[4];
    u8 pad_80[0x2C8];
    f32 first_348[4];
    f32 second_358[4];
    u8 pad_368[8];
    BattleResultsAdvanceLevelUpQueueRecord records_370[21];
    u8 pad_568[0x18];
    BattleResultsUpdateMemberPanelsObject objects_580[0x16];
    BattleResultsAdvanceLevelUpQueueQueue queues_EC8[4];
    BattleResultsDrawMemberRowsEntry entries_1080[4];
} BattleResultsAdvanceLevelUpQueueState;

typedef struct Fade {
    s16 flags; u16 pad2; u32 value, start, end;
    s16 duration, field12, field14, field16;
} Fade;

typedef struct Movement { u8 pad[4]; float x,y; u8 rest[0x60]; } Movement;

typedef struct Event { u8 pad[4]; s16 kind,value,flags,fieldA; } Event;

typedef struct Group { s16 active[2], phase[2]; u8 rest[102]; } Group;

typedef struct Entry { s16 side; u8 shown[2]; s16 first[2],second[2]; float value[2]; } Entry;

typedef struct State {
    u8 pad0[4]; u32 mode; u8 pad8[0x368];
    Fade fades[22]; Movement objects[22]; Group groups[4];
    Entry entries[4]; Fade entry_fades[8]; Movement entry_objects[8];
    s16 head; u8 pad14F2[0x46]; Event events[15]; u8 pad15EC[12];
    u8 resources[4];
} State;

typedef struct ResourceData { u8 pad[0x14]; u32 color; } ResourceData;

typedef struct LevelUpQueueDrawRecord {
    s16 flags_00;
    u8 pad_02[2];
    u32 value_04;
    u32 color_08;
    u32 value_0C;
    s16 field_10;
    s16 field_12;
    s16 field_14;
    s16 field_16;
} LevelUpQueueDrawRecord;

typedef struct LevelUpQueueDrawState {
    u8 pad_000[0x370];
    LevelUpQueueDrawRecord records_370[21];
    u8 pad_568[0x18];
    BattleResultsUpdateMemberPanelsObject objects_580[0x16];
    BattleResultsAdvanceLevelUpQueueQueue queues_EC8[4];
    BattleResultsDrawMemberRowsEntry entries_1080[4];
    LevelUpQueueDrawRecord records_10D0[8];
    BattleResultsUpdateMemberPanelsObject objects_1190[10];
    u8 pad_15C8[0x30];
    u8 table_15F8[1];
} LevelUpQueueDrawState;

typedef struct BattleResultsDrawItemRowFade {
    u8 pad_00[0x18];
} BattleResultsDrawItemRowFade;

typedef struct BattleResultsDrawItemRowCursor {
    u8 pad_00[0x04];
    f32 x_04;
    f32 y_08;
    u8 pad_0C[0x60];
} BattleResultsDrawItemRowCursor;

typedef struct BattleResultsDrawItemRowResource {
    s32 flags_00;
    s32 value_04;
    u32 width_08;
    s32 value_0C;
    s16 value_10;
    s16 value_12;
    f32 x_14;
    f32 y_18;
} BattleResultsDrawItemRowResource;

typedef struct BattleResultsDrawItemRowScreen {
    u8 pad_000[0x370];
    BattleResultsDrawItemRowFade fades_370[4];
    u8 pad_3D0[0x580 - 0x3D0];
    BattleResultsDrawItemRowCursor cursors_580[4];
    u8 pad_730[0x15F8 - 0x730];
    u8 table_15F8[1];
} BattleResultsDrawItemRowScreen;

typedef struct BattleResultsDrawBonusRowFade {
    u8 pad_00[0x08];
    s32 colour_08;
    u8 pad_0C[0x0C];
} BattleResultsDrawBonusRowFade;

typedef struct BattleResultsDrawBonusRowScreen {
    u8 pad_000[0x04];
    u32 mode_004;
    u8 pad_008[0x2C8 - 0x08];
    BattleResultsDrawMemberRowsEntry entries_2C8[4];
    u8 pad_318[0x370 - 0x318];
    BattleResultsDrawBonusRowFade fades_370[4];
    u8 pad_3D0[0x580 - 0x3D0];
    BattleResultsDrawItemRowCursor cursors_580[4];
    u8 pad_730[0x15F8 - 0x730];
    u8 table_15F8[1];
} BattleResultsDrawBonusRowScreen;

typedef struct BattleResultsDrawBonusRowPoint {
    s32 x;
    s32 y;
} BattleResultsDrawBonusRowPoint;

typedef struct BattleResultsDrawBonusRowValues {
    s32 values_00[6];
    s16 flags_18[6];
} BattleResultsDrawBonusRowValues;

typedef struct BattleResultsDrawStatRowState {
    u8 pad_000[0x370];
    BattleResultsDrawItemRowFade fades_370[4];
    u8 pad_3D0[0x580 - 0x3D0];
    BattleResultsDrawItemRowCursor anchors_580[4];
    u8 pad_730[0x15F8 - 0x730];
    u8 table_15F8[1];
} BattleResultsDrawStatRowState;

typedef struct BattleResultsDrawStatRowCell {
    s16 x;
    s16 y;
} BattleResultsDrawStatRowCell;

typedef struct BattleResultsDrawExperienceRowSprite {
    u8 pad_00[8];
    u32 width_08;
    u8 pad_0C[8];
    f32 x_14;
    f32 y_18;
} BattleResultsDrawExperienceRowSprite;

typedef struct BattleResultsDrawExperienceRowState {
    u8 pad_0000[0x370];
    BattleResultsDrawItemRowFade fades_0370[0x16];
    BattleResultsUpdateMemberPanelsObject payloads_0580[0x16];
    u8 pad_0EC8[0x730];
    u8 sprites_15F8[4];
} BattleResultsDrawExperienceRowState;

typedef struct BattleResultsDrawPartyPanelCursor {
    u8 pad_00[0x04];
    f32 x_04;
    f32 y_08;
} BattleResultsDrawPartyPanelCursor;

typedef struct BattleResultsDrawPartyPanelResource {
    s32 flags_00;
    s32 value_04;
    u32 height_08;
    s32 value_0C;
    s16 value_10;
    s16 value_12;
    f32 x_14;
    f32 y_18;
} BattleResultsDrawPartyPanelResource;

typedef struct BattleResultsDrawPartyPanelItem {
    u8 pad_00[0x12];
    s8 icon_12;
    u8 pad_13[0x11];
} BattleResultsDrawPartyPanelItem;

typedef struct BattleResultsDrawPartyPanelScreen {
    u8 pad_000[0x28];
    BattleResultsStepMember members_28[3];
    u8 pad_034[0x338];
    f32 top_36C;
    u8 pad_370[0x1F8];
    u8 fade_568[0x8F4];
    BattleResultsDrawPartyPanelCursor cursor_E5C[1];
    u8 pad_E68[0x790];
    u8 table_15F8[1];
} BattleResultsDrawPartyPanelScreen;

typedef struct BattleResultsDrawLevelRowsRow {
    u8 name_00;
    u8 level_01;
    u8 pad_02[0x0A];
} BattleResultsDrawLevelRowsRow;

typedef struct BattleResultsDrawLevelRowsScreen {
    u8 pad_000[0x0C];
    s32 count_00C;
    u8 pad_010[0x40];
    BattleResultsDrawLevelRowsRow rows_050[4];
    u8 pad_080[0x318 - 0x80];
    f32 top_318[4];
    u8 pad_328[0x370 - 0x328];
    BattleResultsDrawBonusRowFade fades_370[4];
    u8 pad_3D0[0x580 - 0x3D0];
    BattleResultsDrawItemRowCursor cursors_580[4];
    u8 pad_730[0x15F8 - 0x730];
    u8 table_15F8[1];
} BattleResultsDrawLevelRowsScreen;

typedef struct BattleResultsDrawNumberPanelScreen {
    u8 pad_000[0x04];
    u32 mode_004;
    u32 flag_008;
    u8 pad_00C[0x04];
    s32 count_010;
    s32 count_014;
    u8 pad_018[0x350];
    f32 top_368;
    u8 pad_36C[0x1E4];
    u8 fade_550[0x08];
    s32 highlight_558;
    u8 pad_55C[0x894];
    BattleResultsDrawPartyPanelCursor cursor_DF0;
    u8 pad_DFC[0x7FC];
    u8 table_15F8[1];
} BattleResultsDrawNumberPanelScreen;

typedef struct ColourFadeRecordStepFade {
    s16 flags_00;
    s16 pad_02;
    u32 start_04;
    u32 current_08;
    u32 end_0C;
    s16 duration_10;
    s16 counter_12;
    s16 phase_14;
    s16 delay_16;
} ColourFadeRecordStepFade;

typedef struct BattleResultsSoundsStepRecent {
    s16 id_00;
    s16 age_02;
} BattleResultsSoundsStepRecent;

typedef struct BattleResultsSoundsStepRequest {
    u32 handle_00;
    s16 type_04;
    s16 delay_06;
    s16 flags_08;
    s16 repeat_0A;
} BattleResultsSoundsStepRequest;

typedef struct BattleResultsSoundsStepSound {
    u8 pad_00[0x14F4];
    s16 count_14F4;
    BattleResultsSoundsStepRecent recent_14F6[16];
    u8 pad_1536[2];
    BattleResultsSoundsStepRequest requests_1538[16];
} BattleResultsSoundsStepSound;

_Static_assert(sizeof(LevelUpQueueDrawRecord) == 0x18, "a fade record is 0x18 retail bytes");
_Static_assert(__builtin_offsetof(LevelUpQueueDrawState, records_10D0) == 0x10D0, "the second fade records are retail +0x10D0");
_Static_assert(__builtin_offsetof(LevelUpQueueDrawState, table_15F8) == 0x15F8, "the sprite resource is retail +0x15F8");

extern const u32 battle_results_item_icons[6];
extern const char battle_results_magic_suffix[];
extern const char battle_results_draw_experience_row_text1[11];
extern const BattleResultsDrawPartyPanelItem ship_cannon_records[];
extern BattleResult battle_result;
extern BattleResultsStepScreen *battle_results_state;
extern s32 battle_results_run_state;
extern const char battle_results_draw_experience_row_text2[5];
extern const char battle_results_draw_experience_row_text3[8];

extern void panel_record_finish_animation(BattleResultsStepWidget *widget);
extern void panel_record_step(PanelRecord *record);
extern void panel_record_set_animation_state(BattleResultsStepWidget *widget, s32 duration, int delay);
extern s32 panel_record_is_animating(BattleResultsStepWidget *widget);
extern void panel_record_start_two_axis(BattleResultsStepWidget *widget, s32 duration, s32 mode, f32 first, f32 second);
extern void sprite_group_draw_quads_state2_default(SpriteGroup *resource, s32 state_flags, s32 mode, s32 flags, f32 value0, f32 value1, f32 value2, f32 value3);
extern SpriteGroup *sprite_file_find_group(void *, int);
extern void text_queue_number(int x, int y, s32 value, s32 format);
extern void text_queue_at_position(s16 x, s16 y, const char *text);
extern void text_style_set_depth(f32 value);
extern f32 text_style_get_depth(void);
extern void text_style_set_colour(s32 value);
extern void text_colour_stack_pop(s32 value);
extern void text_colour_stack_push(void);
extern const char *item_data_row(int item);
extern s32 item_category(int item);
extern void sound_request_stop_by_id(u32 handle);
extern u32 sound_effect_play(s32 priority, int index, int variant);
extern char *fn_8025F0B0(char *dst, const char *src);
extern char *fn_8025F120(char *dst, const char *src);

void battle_results_step(void);
void battle_results_draw_member_rows(void);
s32 level_up_flag_pending(s32 count);
void battle_results_award_experience(void);
s32 level_up_flag_pending_twin(s32 count);
s32 battle_results_update_member_panels(s32 kind, s32 duration, s32 selector);
void battle_results_advance_level_up_queue(void);
void results_gauge_phases(int arg);
void level_up_queue_draw(int row_wide, BattleResultsDrawMemberRowsEntry *entry, int side_wide);
void battle_results_draw_item_row(int row_wide, s32 first_item, s32 second_item, s32 slot, f32 depth);
void battle_results_draw_bonus_row(int row_wide, BattleResultsDrawBonusRowValues *values, int slot_wide, f32 depth);
void battle_results_draw_stat_row(f32 depth, int kind_wide, int row_wide, s32 value0, s32 value1, s32 value2, s32 value3, s32 slot);
void battle_results_draw_experience_row(int row_wide, s32 total, s32 next, int slot_wide, f32 scale);
void battle_results_draw_party_panel(void);
void battle_results_draw_level_rows(void);
void battle_results_draw_number_panel(s32 first, u32 second, s32 third);
void battle_results_draw_parchment(int use_second_group_wide);
void colour_fade_record_step(ColourFadeRecordStepFade *fade);
void battle_results_sounds_step(void);

/* --- 0x800E4644: one frame of the battle results screen --- */

static inline BattleResultsStepWidget *battle_results_step_slot_widget(BattleResultsStepScreen *screen, int i_wide)
{ s16 i = (s16)i_wide; /* skies: narrowed on entry, as on PowerPC */
    return &screen->widgets_580[screen->slots_2c8[i].widgets_08[screen->slots_2c8[i].current_00]];
}

static inline BattleResultsStepPanel *battle_results_step_slot_panel(BattleResultsStepScreen *screen, int i_wide)
{ s16 i = (s16)i_wide; /* skies: narrowed on entry, as on PowerPC */
    return &screen->panels_370[screen->slots_2c8[i].widgets_08[screen->slots_2c8[i].current_00]];
}

static inline s16 battle_results_step_current(BattleResultsStepScreen *screen, int i_wide)
{ s16 i = (s16)i_wide; /* skies: narrowed on entry, as on PowerPC */
    return screen->slots_2c8[i].current_00;
}

static inline void battle_results_step_push_event(int type_wide, int value_wide)
{ s16 type = (s16)type_wide; s16 value = (s16)value_wide; /* skies: narrowed on entry, as on PowerPC */
    s16 index = battle_results_state->event_index_14f0;
    BattleResultsStepEvent *event;

    if (index < 0xE) {
        battle_results_state->event_index_14f0 = index + 1;
    } else {
        battle_results_state->event_index_14f0 = 0;
    }
    event = &battle_results_state->events_1538[index];
    event->type_04 = type;
    event->value_06 = value;
    event->flags_08 = 0;
    event->flags_08 |= 1;
    event->value_0a = 0;
}

static inline s16 battle_results_step_count_busy(void)
{
    s16 busy = 0;
    s16 i;

    for (i = 0; i < battle_results_state->count_0c; i++) {
        if (panel_record_is_animating(battle_results_step_slot_widget(battle_results_state, i)) == 1) {
            busy++;
        }
    }
    return busy;
}

static inline void battle_results_step_fade_panel(BattleResultsStepPanel *panel, int duration_wide, u32 start, u32 end)
{ s16 duration = (s16)duration_wide; /* skies: narrowed on entry, as on PowerPC */
    panel->value_10 = duration;
    panel->value_16 = 0;
    panel->value_12 = 0;
    panel->value_14 = 0;
    panel->color_08 = start;
    panel->color_04 = start;
    panel->color_0c = end;
    panel->flags_00 |= 2;
    panel->flags_00 &= ~0x38;
}

static inline void battle_results_step_show_panel(BattleResultsStepPanel *panel)
{
    panel->flags_00 |= 0x30;
    panel->flags_00 &= ~0x8000;
}

static inline void battle_results_step_show_slot(BattleResultsStepScreen *screen, int i_wide)
{ s16 i = (s16)i_wide; /* skies: narrowed on entry, as on PowerPC */
    BattleResultsStepPanel *panel = &screen->panels_370[screen->slots_2c8[i].widgets_08[screen->slots_2c8[i].current_00]];

    panel->flags_00 |= 0x30;
    panel->flags_00 &= ~0x8000;
}

static inline void battle_results_step_hide_slot(BattleResultsStepScreen *screen, int i_wide)
{ s16 i = (s16)i_wide; /* skies: narrowed on entry, as on PowerPC */
    BattleResultsStepPanel *panel = &screen->panels_370[screen->slots_2c8[i].widgets_08[screen->slots_2c8[i].current_00]];

    panel->flags_00 &= ~0x10;
    panel->flags_00 &= ~0x8000;
}

static inline s16 battle_results_step_any_member(BattleResultsStepScreen *screen)
{
    s16 i;

    for (i = 0; i < 3; i++) {
        if (screen->members_28[i].id_00 >= 0) {
            return 1;
        }
    }
    return 0;
}

static inline void battle_results_step_clear_widgets(void)
{
    s16 i;

    for (i = 0; i < 22; i++) {
        if (i < 12 || i >= 20) {
            battle_results_state->widgets_580[i].value_44 = 0;
            battle_results_state->panels_370[i].value_16 = 0;
        }
    }
}

static inline void battle_results_step_clear_status_widgets(void)
{
    s16 i;

    for (i = 12; i < 20; i++) {
        battle_results_state->widgets_580[i].value_44 = 0;
        battle_results_state->panels_370[i].value_16 = 0;
    }
}

static inline void battle_results_step_clear_events(void)
{
    s16 i;

    for (i = 0; i < 16; i++) {
        battle_results_state->events_1538[i].value_06 = 0;
    }
}

static inline s16 battle_results_step_count_pending(void)
{
    s16 i;
    s16 pending;

    for (i = pending = 0; i < battle_results_state->count_0c; i++) {
        if (battle_results_state->pending_34[i] != 0 || battle_results_state->mode_38[i] != 0 || battle_results_state->growth_ec8[i].value_00 != 0 ||
            battle_results_state->growth_ec8[i].value_02 != 0) {
            pending++;
        }
    }
    return pending;
}

static inline s16 battle_results_step_count_modes(BattleResultsStepScreen *screen)
{
    s16 count;
    s16 i;

    for (i = count = 0; i < screen->count_0c; i++) {
        if (screen->status_1c0[i].mode_02 != 0) {
            count++;
        }
    }
    return count;
}

static inline s16 battle_results_step_step_shown(s32 step)
{
    if (battle_results_state->total_18 - battle_results_state->shown_24 >= step) {
        battle_results_state->shown_24 += step;
    } else {
        battle_results_state->shown_24 = battle_results_state->total_18;
        return 0;
    }
    return 1;
}

static inline s16 battle_results_step_slot_widget_index(BattleResultsStepScreen *screen, int i_wide)
{ s16 i = (s16)i_wide; /* skies: narrowed on entry, as on PowerPC */
    return screen->slots_2c8[i].widgets_08[screen->slots_2c8[i].current_00];
}

static inline void battle_results_step_show_pending_slots(void)
{
    BattleResultsStepWidget *widget;
    s32 channel;

    for (channel = 0; channel < battle_results_state->count_0c; channel++) {
        if (battle_results_state->status_1c0[channel].pending_00 != 0) {
            s16 id;

            widget = battle_results_step_slot_widget(battle_results_state, channel);
            widget->x_04 = 320.0f;
            widget->y_08 = 0.0f;
            panel_record_start_two_axis(widget, 6, -1, 0.0f, 0.0f);
            panel_record_set_animation_state(widget, 0xF, channel);
            battle_results_state->slots_2c8[channel].shown_02[battle_results_step_current(battle_results_state, channel)] = 1;
            id = channel + 6;
            battle_results_step_push_event(6, id);
        } else {
            widget = battle_results_step_slot_widget(battle_results_state, channel);
            widget->x_04 = 320.0f;
            widget->y_08 = 0.0f;
            panel_record_start_two_axis(widget, 1, -1, 320.0f, 0.0f);
            panel_record_set_animation_state(widget, 0xF, 0);
        }
    }
}

static inline void battle_results_step_reset_growth(void)
{
    s32 j;
    s32 k;

    for (j = 0; j < battle_results_state->count_0c; j++) {
        battle_results_state->growth_ec8[j].active_08 = 1;
        for (k = 0; k < 99; k++) {
            battle_results_state->growth_ec8[j].list_09[k] = 0;
        }
        battle_results_state->growth_ec8[j].flag_6c = 0;
        battle_results_state->growth_ec8[j].flag_6d = 0;
    }
}

static inline void battle_results_step_flag_events(void)
{
    s16 k;

    for (k = 0; k < 16; k++) {
        if (battle_results_state->events_1538[k].type_04 == 0x19) {
            battle_results_state->events_1538[k].flags_08 |= 8;
        }
    }
}

static inline s16 battle_results_step_count_learned(void)
{
    s16 i;
    s16 count;

    for (i = count = 0; i < battle_results_state->count_0c; i++) {
        if (battle_results_state->status_1c0[i].learned_17 != 0) {
            count++;
        }
    }
    return count;
}

static inline void battle_results_step_close_summary(void)
{
    BattleResultsStepWidget *summary;

    if (battle_results_step_any_member(battle_results_state)) {
        summary = &battle_results_state->widgets_580[21];
        summary->x_04 = 0.0f;
        summary->y_08 = 0.0f;
        panel_record_start_two_axis(summary, 8, -1, 0.0f, 120.0f);
        panel_record_set_animation_state(summary, 0xF, 0);
        battle_results_step_push_event(4, 0);
    }
}

static inline void battle_results_step_close_title(void)
{
    BattleResultsStepWidget *title = &battle_results_state->widgets_580[20];

    title->x_04 = 0.0f;
    title->y_08 = 0.0f;
    panel_record_start_two_axis(title, 8, -1, 0.0f, -120.0f);
    panel_record_set_animation_state(title, 0xF, 0);
    battle_results_step_push_event(6, 0);
}

static inline void battle_results_step_close_slot(int i_wide, int delay_wide)
{ s16 i = (s16)i_wide; s16 delay = (s16)delay_wide; /* skies: narrowed on entry, as on PowerPC */
    BattleResultsStepWidget *widget = &battle_results_state->widgets_580[battle_results_step_slot_widget_index(battle_results_state, i)];

    widget->x_04 = 0.0f;
    widget->y_08 = 0.0f;
    panel_record_start_two_axis(widget, 6, -1, 320.0f, 0.0f);
    panel_record_set_animation_state(widget, 0xF, delay);
    battle_results_step_push_event(4, i + 7);
}

/*
 * battle_results_step: one frame of the battle results screen.
 *
 * Game: the screen after a battle: a state machine of fifteen states that slides the windows in,
 *   counts up experience and gold, shows each member's gains and level ups and the items won,
 *   waits for the button and fades out. Each frame it also pumps the screen's sounds and draws
 *   the parchment, the party panel and the rows.
 * In: the results screen block (battle_results_state).
 * Out: none.
 * Side effects: writes the block and the party's records; draws; plays sounds; moves the driver
 *   state (battle_results_run_state) on at the end.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void battle_results_step(void)
{
    BattleResultsStepWidget *widget;
    s16 i;
    s16 result;

    switch (battle_results_state->state_04) {
    case 0:
        if (battle_results_state->remaining_1c <= 0 && battle_results_state->added_44 == 0) {
            battle_results_state->timer_40 += 0x41;
            battle_results_state->added_44 = 1;
        }
        if (pad_record_table[0]->pressed & 0x100) {
            battle_results_state->timer_40 = 0x55;
        }
        if (battle_results_state->timer_40 >= 0x55) {
            for (i = 0; i < 22; i++) {
                battle_results_state->panels_370[i].flags_00 |= 8;
                panel_record_finish_animation(&battle_results_state->widgets_580[i]);
            }
            battle_results_state->state_04 = 1;
            battle_results_state->fade_4c = 1.0f;
        }
        if (battle_results_state->fade_4c < 1.0f) {
            battle_results_state->fade_4c += 0.1f;
        }
        battle_results_state->timer_40++;
        break;
    case 1:
        if (battle_results_state->total_18 <= 0) {
            battle_results_state->state_04 = 3;
            battle_results_state->levelled_14f2 = 0;
        } else {
            s16 idle = 1;

            for (i = 0; i < battle_results_state->count_0c; i++) {
                if (panel_record_is_animating(&battle_results_state->widgets_580[i]) == 1) {
                    idle = 0;
                }
            }
            if (idle == 1) {
                BattleResultsStepEvent *event;

                battle_results_state->state_04 = 2;
                battle_results_state->levelled_14f2 = 1;
                event = &battle_results_state->events_1538[15];
                event->type_04 = 0x19;
                event->value_06 = 0;
                event->flags_08 = 2;
                event->value_0a = 1;
                battle_results_step_fade_panel(&battle_results_state->panels_370[20], 0xF, 0xFF160800, 0xFF16FF00);
                battle_results_step_show_panel(&battle_results_state->panels_370[20]);
            }
        }
        break;
    case 2: {

        if (pad_record_table[0]->pressed & 0x100) {
            result = battle_results_step_step_shown(battle_results_state->total_18);
        } else {
            result = battle_results_step_step_shown(0xE);
        }
        if (!result) {
            battle_results_step_show_pending_slots();
            battle_results_state->state_04 = 3;
            if (battle_results_state->levelled_14f2 == 1) {
                battle_results_step_flag_events();
                battle_results_state->levelled_14f2 = 0;
                battle_results_step_push_event(0x18, 0);
            }
        }
        break;
    }
    case 3:
        if (battle_results_step_count_busy() == 0) {
            for (i = 0; i < battle_results_state->count_0c; i++) {
                battle_results_step_fade_panel(battle_results_step_slot_panel(battle_results_state, i), 0xF, 0xFF160800, 0xFF16FF00);
                battle_results_step_show_slot(battle_results_state, i);
            }
            battle_results_step_fade_panel(&battle_results_state->panels_370[20], 0xF, 0xFF160800, 0xFF16FF00);
            battle_results_step_show_panel(&battle_results_state->panels_370[20]);
            battle_results_state->timer_40 = 0;
            battle_results_state->fade_4c = 1.0f;
            battle_results_state->state_04 = 4;
            battle_results_state->timer_40 = 0;
            if (battle_results_state->remaining_1c <= 0) {
                if (battle_results_state->bonus_20 <= 0) {
                    battle_results_state->state_04 = 0xD;
                }
                battle_results_state->added_44 = 0;
            }
        }
        break;
    case 4:
        if (pad_record_table[0]->pressed & 0x100) {
            battle_results_award_experience();
            for (i = 0; i < battle_results_state->count_0c; i++) {
                battle_results_step_hide_slot(battle_results_state, i);
            }
        } else if (battle_results_state->timer_40 >= 0x1E) {
            result = level_up_flag_pending_twin(0xE);
            if (result == 0) {
                battle_results_state->state_04 = 5;
                battle_results_state->timer_40 = 0;
                for (i = 0; i < battle_results_state->count_0c; i++) {
                    battle_results_step_hide_slot(battle_results_state, i);
                }
            }
        } else {
            battle_results_state->timer_40++;
        }
        break;
    case 5:
        if (battle_results_step_count_pending() == 0) {
            if (battle_results_step_count_modes(battle_results_state) != 0) {
                battle_results_update_member_panels(2, 8, 0x3C);
            }
            battle_results_state->state_04 = 6;
        }
        break;
    case 6:
    case 7:
    case 8:
        if (pad_record_table[0]->pressed & 0x100) {
            battle_results_step_clear_widgets();
            battle_results_step_clear_events();
        }
        if (battle_results_step_count_busy() == 0) {
            for (i = result = 0; i < battle_results_state->count_0c; i++) {
                if (battle_results_state->status_1c0[i].mode_02 != 0) {
                    result++;
                }
            }
            if (result != 0) {
                battle_results_state->state_04 = 6;
                battle_results_update_member_panels(2, 8, 0x3C);
            } else {
                if (battle_results_state->escaped_00 == 0 && battle_results_state->gold_14 != 0) {
                    battle_results_update_member_panels(5, 8, 0x3C);
                    battle_results_state->timer_40 = 0;
                    battle_results_state->state_04 = 9;
                    battle_results_state->mode_38[0] = 3;
                    battle_results_state->mode_38[1] = 3;
                    battle_results_state->mode_38[2] = 3;
                    battle_results_state->mode_38[3] = 3;
                } else {
                    if (battle_results_step_any_member(battle_results_state)) {
                        widget = &battle_results_state->widgets_580[21];
                        widget->x_04 = 0.0f;
                        widget->y_08 = 120.0f;
                        panel_record_start_two_axis(widget, 8, -1, 0.0f, 0.0f);
                        panel_record_set_animation_state(widget, 0xF, 0x3C);
                        battle_results_step_push_event(6, 0x3F);
                        battle_results_step_push_event(0xB, 0x44);
                        battle_results_state->state_04 = 0xC;
                        battle_results_state->mode_38[0] = 3;
                        battle_results_state->mode_38[1] = 3;
                        battle_results_state->mode_38[2] = 3;
                        battle_results_state->mode_38[3] = 3;
                    } else {
                        battle_results_state->state_04 = 0xD;
                        battle_results_state->timer_40 = 0;
                    }
                }
                battle_results_state->done_08 = 0;
            }
        }
        break;
    case 9:
        if (pad_record_table[0]->pressed & 0x100) {
            battle_results_step_clear_widgets();
            battle_results_step_clear_status_widgets();
            battle_results_step_clear_events();
        }
        if (battle_results_state->done_08 != 0) {
            if (pad_record_table[0]->pressed & 0x100) {
                level_up_flag_pending(battle_results_state->gold_14);
                battle_results_state->state_04 = 10;
                for (i = 0; i < battle_results_state->count_0c; i++) {
                    battle_results_step_hide_slot(battle_results_state, i);
                }
            } else if (battle_results_state->timer_40 >= 0x1E) {
                result = level_up_flag_pending(1);
                if (result == 0) {
                    if (battle_results_step_count_learned() != 0) {
                        battle_results_state->state_04 = 10;
                        for (i = 0; i < battle_results_state->count_0c; i++) {
                            battle_results_step_hide_slot(battle_results_state, i);
                        }
                    } else {
                        if (battle_results_step_any_member(battle_results_state)) {
                            widget = &battle_results_state->widgets_580[21];
                            widget->x_04 = 0.0f;
                            widget->y_08 = 120.0f;
                            panel_record_start_two_axis(widget, 8, -1, 0.0f, 0.0f);
                            panel_record_set_animation_state(widget, 0xF, 0x3C);
                            battle_results_step_push_event(6, 0x3F);
                            battle_results_step_push_event(0xB, 0x44);
                            battle_results_state->state_04 = 0xC;
                            battle_results_state->mode_38[0] = 3;
                            battle_results_state->mode_38[1] = 3;
                            battle_results_state->mode_38[2] = 3;
                            battle_results_state->mode_38[3] = 3;
                        } else {
                            battle_results_state->state_04 = 0xD;
                            battle_results_state->timer_40 = 0;
                        }
                    }
                }
            } else {
                battle_results_state->timer_40++;
            }
        } else if (battle_results_step_count_busy() == 0) {
            battle_results_state->done_08 = 1;
            for (i = 0; i < battle_results_state->count_0c; i++) {
                battle_results_step_fade_panel(battle_results_step_slot_panel(battle_results_state, i), 0xF, 0xFF160800, 0xFF16FF00);
                battle_results_step_show_slot(battle_results_state, i);
            }
            battle_results_step_fade_panel(&battle_results_state->panels_370[20], 0xF, 0xFF160800, 0xFF16FF00);
            battle_results_step_show_panel(&battle_results_state->panels_370[20]);
            battle_results_step_reset_growth();
        }
        break;
    case 10:
        if (battle_results_step_count_pending() == 0) {
            if (battle_results_step_count_learned() != 0) {
                battle_results_update_member_panels(6, 8, 0x3C);
                battle_results_state->state_04 = 0xB;
            } else {
                if (battle_results_step_any_member(battle_results_state)) {
                    widget = &battle_results_state->widgets_580[21];
                    widget->x_04 = 0.0f;
                    widget->y_08 = 120.0f;
                    panel_record_start_two_axis(widget, 8, -1, 0.0f, 0.0f);
                    panel_record_set_animation_state(widget, 0xF, 0x3C);
                    battle_results_step_push_event(6, 0x3F);
                    battle_results_step_push_event(0xB, 0x44);
                    battle_results_state->state_04 = 0xC;
                    battle_results_state->mode_38[0] = 3;
                    battle_results_state->mode_38[1] = 3;
                    battle_results_state->mode_38[2] = 3;
                    battle_results_state->mode_38[3] = 3;
                } else {
                    battle_results_state->state_04 = 0xD;
                    battle_results_state->timer_40 = 0;
                }
            }
        }
        break;
    case 11:
        if (pad_record_table[0]->pressed & 0x100) {
            battle_results_step_clear_widgets();
            battle_results_step_clear_events();
        }
        if (battle_results_step_count_busy() == 0) {
            if (battle_results_step_count_learned() != 0) {
                battle_results_state->state_04 = 0xB;
                battle_results_update_member_panels(6, 8, 0x3C);
            } else {
                if (battle_results_step_any_member(battle_results_state)) {
                    widget = &battle_results_state->widgets_580[21];
                    widget->x_04 = 0.0f;
                    widget->y_08 = 120.0f;
                    panel_record_start_two_axis(widget, 8, -1, 0.0f, 0.0f);
                    panel_record_set_animation_state(widget, 0xF, 0x3C);
                    battle_results_step_push_event(6, 0x3F);
                    battle_results_step_push_event(0xB, 0x44);
                    battle_results_state->state_04 = 0xC;
                    battle_results_state->mode_38[0] = 3;
                    battle_results_state->mode_38[1] = 3;
                    battle_results_state->mode_38[2] = 3;
                    battle_results_state->mode_38[3] = 3;
                } else {
                    battle_results_state->state_04 = 0xD;
                    battle_results_state->timer_40 = 0;
                }
                battle_results_state->done_08 = 0;
            }
        }
        break;
    case 12:
        if (pad_record_table[0]->pressed & 0x100) {
            battle_results_step_clear_widgets();
            battle_results_step_clear_status_widgets();
            battle_results_step_clear_events();
        }
        if (panel_record_is_animating(&battle_results_state->widgets_580[21]) == 0) {
            battle_results_state->state_04 = 0xD;
            battle_results_state->timer_40 = 0;
        }
        break;
    case 13:
        if (pad_record_table[0]->pressed & 0x100) {
            s16 delay;

            battle_results_step_close_summary();
            battle_results_step_close_title();
            for (i = 0; i < battle_results_state->count_0c; i++) {
                widget = &battle_results_state->widgets_580[i];
                widget->x_04 = 0.0f;
                widget->y_08 = 0.0f;
                panel_record_start_two_axis(widget, 6, -1, -320.0f, 0.0f);
                delay = i + 1;
                panel_record_set_animation_state(widget, 0xF, delay);
                battle_results_step_push_event(4, i + 7);
                if (battle_results_state->slots_2c8[i].shown_02[battle_results_state->slots_2c8[i].current_00] != 0) {
                    battle_results_step_close_slot(i, delay);
                }
            }
            battle_results_state->mode_38[0] = 2;
            battle_results_state->mode_38[1] = 2;
            battle_results_state->mode_38[2] = 2;
            battle_results_state->mode_38[3] = 2;
            battle_results_state->state_04 = 0xE;
            battle_results_state->timer_40 = 0;
        } else {
            battle_results_state->timer_40++;
        }
        break;
    case 14:
        if (pad_record_table[0]->pressed & 0x100) {
            battle_results_state->timer_40 = 0x28;
        }
        if (battle_results_state->timer_40 >= 0x12) {
            battle_results_run_state = 2;
            battle_results_state->fade_4c = 0.0f;
        }
        if (battle_results_state->timer_40 >= 8 && battle_results_state->fade_4c > 0.0f) {
            battle_results_state->fade_4c -= 0.1f;
        }
        battle_results_state->timer_40++;
        break;
    }
    if (battle_results_state->fade_4c > 1.0f) {
        battle_results_state->fade_4c = 1.0f;
    }
    battle_results_draw_parchment(battle_results_state->value_48);
    battle_results_draw_number_panel(battle_results_state->exp_10, battle_results_state->gold_14, battle_results_state->shown_24);
    battle_results_draw_level_rows();
    battle_results_draw_party_panel();
    battle_results_advance_level_up_queue();
    battle_results_draw_member_rows();
    battle_results_draw_level_rows();
    battle_results_sounds_step();
}

/* --- 0x800E6554: draw each member's two result rows --- */

/* Defined with an s16 row; this call site passes the member index unnarrowed. */

static inline void update_entry(f32 value, s32 i, s32 kind, s32 index, BattleResultsDrawMemberRowsMember *member)
{
    s32 whole;

    whole = (s32)value;
    switch (kind) {
    case 1:
        battle_results_draw_experience_row(i, (*(BattleResultsDrawMemberRowsState * *)&battle_results_state)->records_50[i].total_04, (*(BattleResultsDrawMemberRowsState * *)&battle_results_state)->records_50[i].next_08, index, value);
        break;
    case 2:
        battle_results_draw_stat_row((f32)(s16)whole, 2, i, member->param_04, member->param_06, member->param_08,
                    member->param_14, index);
        break;
    case 3:
        battle_results_draw_stat_row((f32)(s16)whole, 3, i, member->param_0A, member->param_0C, member->param_0E,
                    -1, index);
        break;
    case 4:
        battle_results_draw_stat_row((f32)(s16)whole, 4, i, member->param_10, -1, member->param_12, -1, index);
        break;
    case 5:
        ((void (*)(s32, void *, s32, f32))battle_results_draw_bonus_row)(i, (*(BattleResultsDrawMemberRowsState * *)&battle_results_state)->targets_80[i], index, (f32)(s16)whole);
        break;
    case 6:
        battle_results_draw_item_row(i, member->pair_1A[0], member->pair_1A[1], index, (f32)(s16)whole);
        break;
    case 7:
        battle_results_draw_item_row(i, member->pair_1C[0], member->pair_1C[1], index, (f32)(s16)whole);
        break;
    }
}

/*
 * battle_results_draw_member_rows: draw each member's two result rows.
 *
 * Game: for every member on the screen draws the two status slots by their kind: 1 the experience
 *   row, 2 to 4 a stat row, 5 the bonus row, 6 and 7 item rows.
 * In: the base row (16-bit); the results screen block (battle_results_state).
 * Out: none.
 * Side effects: draws. With --widescreen the rows are drawn at the wide frame's right
 *   side (skies_widescreen_pin; port only, off by default): at 4:3 they reach the right
 *   edge, beside the party's rows at the left.
 * Confirmed: read from the code and the decompiled source; the right pin from
 *   captures of the opening's two results screens (exp, level-up stats, elements) at 4:3,
 *   16:9, 21:9 and 32:9 (2026-11-24, docs/widescreen.md).
 */
void battle_results_draw_member_rows(void)
{
    s32 k;
    s32 i;
    BattleResultsDrawMemberRowsEntry *entry;
    BattleResultsDrawMemberRowsMember *member;
    const int skies_pin = skies_widescreen_pin(SKIES_PIN_RIGHT); /* skies: --widescreen edge pin */

    for (i = 0; (s16)i < (*(BattleResultsDrawMemberRowsState * *)&battle_results_state)->count_0C; i++) {
        entry = &(*(BattleResultsDrawMemberRowsState * *)&battle_results_state)->entries_2C8[i];
        member = &(*(BattleResultsDrawMemberRowsState * *)&battle_results_state)->members_1C0[i];
        for (k = 0; (s16)k < 2; k++) {
            update_entry(entry->value_0C[k], i, entry->kind_04[k], entry->index_08[k], member);
        }
    }
    skies_widescreen_pin(skies_pin);
}

/* --- 0x800E67C0: flags every pending level-up event once the countdown has run out --- */

/* Flags every pending level-up event once the countdown has run out. */
static inline void flag_events(void)
{
    s16 k;

    for (k = 0; k < 16; k++) {
        if ((*(LevelUpFlagPendingState * *)&battle_results_state)->events_1538[k].kind_04 == 0x19) {
            (*(LevelUpFlagPendingState * *)&battle_results_state)->events_1538[k].flags_08 |= 8;
        }
    }
}

s32 level_up_flag_pending(s32 count)
{
    BattleResult *config = &(*(BattleResult *)&battle_result);

    for (; count > 0; count--) {
        s32 j;

        if ((*(LevelUpFlagPendingState * *)&battle_results_state)->delay_14 > 0) {
            (*(LevelUpFlagPendingState * *)&battle_results_state)->delay_14--;
            if ((*(LevelUpFlagPendingState * *)&battle_results_state)->pending_14F2 == 0) {
                LevelUpFlagPendingState *state = (*(LevelUpFlagPendingState * *)&battle_results_state);

                state->events_1538[15].kind_04 = 0x19;
                state->events_1538[15].value_06 = 0;
                state->events_1538[15].flags_08 = 2;
                state->events_1538[15].active_0A = 1;
                (*(LevelUpFlagPendingState * *)&battle_results_state)->pending_14F2 = 1;
            }

            for (j = 0; j < (*(LevelUpFlagPendingState * *)&battle_results_state)->count_0C; j++) {
                s32 k;
                s32 *progress;
                s16 *step;
                s8 *count;
                s16 *total;

                if ((*(LevelUpFlagPendingState * *)&battle_results_state)->members_1C0[j].active_00 == 0) {
                    continue;
                }
                for (k = 0, progress = (*(LevelUpFlagPendingState * *)&battle_results_state)->growth_80[j].progress_00,
                     step = (*(LevelUpFlagPendingState * *)&battle_results_state)->growth_80[j].step_18,
                     count = (*(LevelUpFlagPendingState * *)&battle_results_state)->growth_80[j].count_24,
                     total = (*(LevelUpFlagPendingState * *)&battle_results_state)->growth_80[j].total_2A;
                     k < 6; k++, progress++, step++, count++, total++) {
                    s8 reached;
                    s32 remaining;

                    if (*step == 0 || *progress <= 0) {
                        continue;
                    }
                    *total += *step;
                    if (*progress > *step) {
                        *progress -= *step;
                        continue;
                    }
                    (*count)++;
                    reached = *count;
                    if (reached == 6 || *count == 0) {
                        remaining = -1;
                    } else {
                        LevelUpFlagPendingTables *tables = ((LevelUpFlagPendingTables *)config->field_1C_20);
                        s8 job = (*(LevelUpFlagPendingState * *)&battle_results_state)->stats_50[(s16)j].job_00;

                        remaining = tables->growth_948[job][(s8)k][reached] -
                                    tables->growth_948[job][(s8)k][(s8)(*count - 1)];
                    }
                    *progress = remaining - (*step - *progress);
                    (*(LevelUpFlagPendingState * *)&battle_results_state)->status_ED0[j].flag_00 = 1;
                    (*(LevelUpFlagPendingState * *)&battle_results_state)->status_ED0[j].slots_01[(*(LevelUpFlagPendingState * *)&battle_results_state)->levels_34[j]] = k;
                    (*(LevelUpFlagPendingState * *)&battle_results_state)->levels_34[j]++;
                }
            }
        }
    }

    if ((*(LevelUpFlagPendingState * *)&battle_results_state)->delay_14 <= 0) {
        (*(LevelUpFlagPendingState * *)&battle_results_state)->delay_14 = 0;
        if ((*(LevelUpFlagPendingState * *)&battle_results_state)->pending_14F2 == 1) {
            flag_events();
            (*(LevelUpFlagPendingState * *)&battle_results_state)->pending_14F2 = 0;
        }
        return 0;
    }
    return 1;
}

/* --- 0x800E6A48: give the members the battle's experience --- */

static inline void level_up(s32 i, int new_level_wide)
{ s8 new_level = (s8)new_level_wide; /* skies: narrowed on entry, as on PowerPC */
    s8 current;
    s8 gain;

    current = (*(BattleResultsAwardExperienceState * *)&battle_results_state)->stats_50[i].bonus_01 + (*(BattleResultsAwardExperienceState * *)&battle_results_state)->levels_34[i];
    if (new_level <= current) {
        gain = 0;
    } else {
        gain = new_level - current;
    }
    (*(BattleResultsAwardExperienceState * *)&battle_results_state)->status_ED0[i].flag_00 = 0;
    (*(BattleResultsAwardExperienceState * *)&battle_results_state)->levels_34[i] += gain;
}

/*
 * battle_results_award_experience: give the members the battle's experience.
 *
 * Game: for each active member adds the pending experience up to 99,999,999, and while the total
 *   reaches the next level in the member's growth table (battle_result) raises the level and
 *   records the gain; works out the experience still needed for the next level.
 * In: the results screen block (battle_results_state).
 * Out: none.
 * Side effects: writes the block (levels, gains, experience to next).
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void battle_results_award_experience(void)
{
    BattleResult *config = &battle_result;
    s32 i;
    s32 *table;
    s32 level;
    s8 new_level;

    for (i = 0; i < (*(BattleResultsAwardExperienceState * *)&battle_results_state)->count_0C; i++) {
        if ((*(BattleResultsAwardExperienceState * *)&battle_results_state)->members_1C0[i].active_00 == 0) {
            continue;
        }

        (*(BattleResultsAwardExperienceState * *)&battle_results_state)->stats_50[i].exp_04 += (*(BattleResultsAwardExperienceState * *)&battle_results_state)->gain_10;
        if ((*(BattleResultsAwardExperienceState * *)&battle_results_state)->stats_50[i].exp_04 > 99999999) {
            (*(BattleResultsAwardExperienceState * *)&battle_results_state)->stats_50[i].exp_04 = 99999999;
        }

        table = ((s32 (*)[99])config->field_1C_20)[(*(BattleResultsAwardExperienceState * *)&battle_results_state)->stats_50[i].job_00];
        for (level = 0; level < 99; level++) {
            if (table[level] > (*(BattleResultsAwardExperienceState * *)&battle_results_state)->stats_50[i].exp_04) {
                (*(BattleResultsAwardExperienceState * *)&battle_results_state)->stats_50[i].next_08 =
                    table[level] - (*(BattleResultsAwardExperienceState * *)&battle_results_state)->stats_50[i].exp_04;
                new_level = level;
                break;
            }
        }
        if (level >= 99) {
            (*(BattleResultsAwardExperienceState * *)&battle_results_state)->stats_50[i].next_08 = -1;
            new_level = 99;
        }

        level_up(i, new_level);
    }

    (*(BattleResultsAwardExperienceState * *)&battle_results_state)->gain_10 = 0;
    (*(BattleResultsAwardExperienceState * *)&battle_results_state)->phase_04 = 5;
    if ((*(BattleResultsAwardExperienceState * *)&battle_results_state)->pending_14F2 == 1) {
        flag_events();
        (*(BattleResultsAwardExperienceState * *)&battle_results_state)->pending_14F2 = 0;
    }
}

/* --- 0x800E6C2C: flags every pending level-up event once the countdown has run out --- */

/* Flags every pending level-up event once the countdown has run out. */

s32 level_up_flag_pending_twin(s32 count)
{
    s32 i;
    BattleResult *config = &battle_result;

    for (i = 0; i < count; i++) {
        s32 j;

        if ((*(LevelUpFlagPendingTwinState * *)&battle_results_state)->delay_10 > 0) {
            (*(LevelUpFlagPendingTwinState * *)&battle_results_state)->delay_10--;
            if ((*(LevelUpFlagPendingTwinState * *)&battle_results_state)->pending_14F2 == 0) {
                LevelUpFlagPendingTwinState *state = (*(LevelUpFlagPendingTwinState * *)&battle_results_state);

                state->events_1538[15].kind_04 = 0x19;
                state->events_1538[15].value_06 = 0;
                state->events_1538[15].flags_08 = 2;
                state->events_1538[15].active_0A = 1;
                (*(LevelUpFlagPendingTwinState * *)&battle_results_state)->pending_14F2 = 1;
            }

            for (j = 0; j < (*(LevelUpFlagPendingTwinState * *)&battle_results_state)->count_0C; j++) {
                if ((*(LevelUpFlagPendingTwinState * *)&battle_results_state)->members_1C0[j].active_00 != 0) {
                    s8 level;

                    (*(LevelUpFlagPendingTwinState * *)&battle_results_state)->stats_50[j].exp_04++;
                    if ((*(LevelUpFlagPendingTwinState * *)&battle_results_state)->stats_50[j].exp_04 > 99999999) {
                        (*(LevelUpFlagPendingTwinState * *)&battle_results_state)->stats_50[j].exp_04 = 99999999;
                    }

                    level = (*(LevelUpFlagPendingTwinState * *)&battle_results_state)->stats_50[j].bonus_01 + (*(LevelUpFlagPendingTwinState * *)&battle_results_state)->levels_34[j];
                    if (level < 99) {
                        if ((*(LevelUpFlagPendingTwinState * *)&battle_results_state)->stats_50[j].next_08 > 1) {
                            (*(LevelUpFlagPendingTwinState * *)&battle_results_state)->status_ED0[j].flag_00 = 0;
                            (*(LevelUpFlagPendingTwinState * *)&battle_results_state)->stats_50[j].next_08--;
                        } else {
                            s32 next = (s8)(level + 1);
                            s32 remaining;

                            if (next == 99 || (s8)(level + 1) == 0) {
                                remaining = -1;
                            } else {
                                s32 *table = ((s32 (*)[99])config->field_1C_20)[(*(LevelUpFlagPendingTwinState * *)&battle_results_state)->stats_50[(s16)j].job_00];

                                remaining = table[next] - table[level];
                            }
                            (*(LevelUpFlagPendingTwinState * *)&battle_results_state)->stats_50[j].next_08 = remaining;
                            (*(LevelUpFlagPendingTwinState * *)&battle_results_state)->levels_34[j]++;
                        }
                    }
                }
            }
        }
    }

    if ((*(LevelUpFlagPendingTwinState * *)&battle_results_state)->delay_10 <= 0) {
        (*(LevelUpFlagPendingTwinState * *)&battle_results_state)->delay_10 = 0;
        if ((*(LevelUpFlagPendingTwinState * *)&battle_results_state)->pending_14F2 == 1) {
            flag_events();
            (*(LevelUpFlagPendingTwinState * *)&battle_results_state)->pending_14F2 = 0;
        }
        return 0;
    }
    return 1;
}

/* --- 0x800E6E58: refresh the members' result panels --- */

static inline void move_object(s32 index, f32 x, f32 y, f32 target_x, f32 target_y, int length_wide,
                               int which_wide)
{ u16 length = (u16)length_wide; u16 which = (u16)which_wide; /* skies: narrowed on entry, as on PowerPC */
    BattleResultsUpdateMemberPanelsObject *object;

    object = &(*(BattleResultsUpdateMemberPanelsState * *)&battle_results_state)->objects_580[index];
    object->x_04 = x;
    object->y_08 = y;
    panel_record_start_two_axis(object, length, -1, target_x, target_y);
    panel_record_set_animation_state(object, 0xF, which);
}

/*
 * battle_results_update_member_panels: refresh the members' result panels.
 *
 * Game: for each member steps the panel entries by kind (sliding, counting, waiting) and counts
 *   the entries added this frame.
 * In: the entry kind, the slide duration and a selector.
 * Out: the count of entries added.
 * Side effects: writes the block.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s32 battle_results_update_member_panels(s32 kind, s32 duration, s32 selector)
{
    u16 length;
    u16 which;
    s32 total;
    s16 slot;
    s32 added;
    s32 i;
    s16 add;
    s16 show;
    s32 mode;
    BattleResultsDrawMemberRowsEntry *entry;
    BattleResultsUpdateMemberPanelsState *state;
    BattleResultsUpdateMemberPanelsMember *member;
    BattleResultsAwardExperienceEvent *event;
    s16 side;
    s16 head;
    s32 index;
    BattleResultsDrawMemberRowsEntry *current;
    u8 flags;
    u8 toggle;

    /* The callees take the durations as u16; the sum is stored as a s16 event
     * value. `mode` keeps its previous value for kinds outside 1..7 (retail). */
    added = 0;
    length = duration;
    which = selector;
    total = duration + selector;
    /* `slot` is the s16 view of the counter used for the display indices. */
    for (i = 0; (slot = i) < (*(BattleResultsUpdateMemberPanelsState * *)&battle_results_state)->count_0C; i++) {
        state = (*(BattleResultsUpdateMemberPanelsState * *)&battle_results_state);
        entry = &state->entries_2C8[i];
        add = 1;
        show = 1;
        switch (kind) {
        case 1:
            mode = kind;
            break;
        case 2:
        case 3:
        case 4:
            flags = state->members_1C0[i].flags_02;
            if (flags & 1) {
                state->members_1C0[i].flags_02 = flags & ~1;
                mode = kind;
            } else if (flags & 2) {
                state->members_1C0[i].flags_02 = flags & ~2;
                mode = 3;
            } else if (flags & 4) {
                state->members_1C0[i].flags_02 = flags & ~4;
                mode = 4;
            } else {
                add = 0;
            }
            break;
        case 5:
            if (state->members_1C0[i].active_00 == 0) {
                add = 0;
            }
            mode = kind;
            break;
        case 6:
        case 7:
            member = &state->members_1C0[i];
            if (member->pending_17 != 0) {
                if (member->pending_17 >= 2) {
                    member->pairs_1A[member->toggle_19 * 2] = member->queue_1E[member->cursor_18];
                    member->pairs_1A[member->toggle_19 * 2 + 1] = member->queue_1E[member->cursor_18 + 1];
                    member->pending_17 -= 2;
                    member->cursor_18 += 2;
                } else {
                    member->pairs_1A[member->toggle_19 * 2] = member->queue_1E[member->cursor_18];
                    member->pairs_1A[member->toggle_19 * 2 + 1] = -1;
                    member->pending_17 -= 1;
                    member->cursor_18 += 1;
                }
                toggle = member->toggle_19;
                member->toggle_19 = toggle ^ 1;
                mode = kind + toggle;
            } else {
                add = 0;
                if (entry->kind_04[state->entries_2C8[i].side_00] != 5) {
                    show = 0;
                }
            }
            break;
        }
        if (show) {
            side = (*(BattleResultsUpdateMemberPanelsState * *)&battle_results_state)->entries_2C8[i].side_00;
            if (entry->shown_02[side] != 0) {
                move_object((*(BattleResultsUpdateMemberPanelsState * *)&battle_results_state)->entries_2C8[i].index_08[side], 0.0f, 0.0f,
                            320.0f, 0.0f, length, which);
                entry->shown_02[(*(BattleResultsUpdateMemberPanelsState * *)&battle_results_state)->entries_2C8[i].side_00] = 0;
            }
        }
        if (add) {
            current = &(*(BattleResultsUpdateMemberPanelsState * *)&battle_results_state)->entries_2C8[i];
            index = slot + 8;
            current->value_0C[current->side_00] = (*(BattleResultsUpdateMemberPanelsState * *)&battle_results_state)->second_338[i];
            current->side_00 ^= 1;
            if (current->side_00 == 0) {
                index = slot + 4;
            }
            current->index_08[current->side_00] = index;
            current->kind_04[current->side_00] = mode;
            current->value_0C[current->side_00] = (*(BattleResultsUpdateMemberPanelsState * *)&battle_results_state)->first_328[i];
            move_object((*(BattleResultsUpdateMemberPanelsState * *)&battle_results_state)->entries_2C8[i].index_08[(*(BattleResultsUpdateMemberPanelsState * *)&battle_results_state)->entries_2C8[i].side_00],
                        320.0f, 0.0f, 0.0f, 0.0f, length, which);
            added++;
            entry->shown_02[(*(BattleResultsUpdateMemberPanelsState * *)&battle_results_state)->entries_2C8[i].side_00] = 1;
            head = (*(BattleResultsUpdateMemberPanelsState * *)&battle_results_state)->head_14F0;
            if (head < 14) {
                (*(BattleResultsUpdateMemberPanelsState * *)&battle_results_state)->head_14F0 = head + 1;
            } else {
                (*(BattleResultsUpdateMemberPanelsState * *)&battle_results_state)->head_14F0 = 0;
            }
            event = &(*(BattleResultsUpdateMemberPanelsState * *)&battle_results_state)->events_1538[head];
            event->kind_04 = 4;
            event->value_06 = total;
            event->flags_08 = 0;
            event->flags_08 |= 1;
            event->field_0A = 0;
        }
    }
    return added;
}

/* --- 0x800E7240: advance each member's queue of level-up rows --- */

static inline void reset_record(BattleResultsAdvanceLevelUpQueueRecord *record, u32 value, u32 last)
{
    record->field_10 = 1;
    record->field_16 = 0;
    record->field_12 = 0;
    record->field_14 = 0;
    record->value_08 = value;
    record->value_04 = value;
    record->value_0C = last;
    record->flags_00 |= 2;
    record->flags_00 &= ~0x38;
}

static inline void push_level(s32 i, int slot_wide, s32 member)
{ s16 slot = (s16)slot_wide; /* skies: narrowed on entry, as on PowerPC */
    s32 k;
    BattleResultsDrawMemberRowsEntry *entry;

    entry = &(*(BattleResultsAdvanceLevelUpQueueState * *)&battle_results_state)->entries_1080[i];
    entry->value_0C[entry->side_00] = (*(BattleResultsAdvanceLevelUpQueueState * *)&battle_results_state)->second_358[i];
    entry->side_00 ^= 1;
    entry->index_08[entry->side_00] = entry->side_00 == 0 ? slot + 12 : slot + 16;
    entry->kind_04[entry->side_00] = entry->side_00 == 0 ? slot : slot + 4;
    entry->value_0C[entry->side_00] = (*(BattleResultsAdvanceLevelUpQueueState * *)&battle_results_state)->first_348[i];
    entry->shown_02[0] = 1;
    reset_record(&(*(BattleResultsAdvanceLevelUpQueueState * *)&battle_results_state)->records_370[entry->index_08[entry->side_00]], 0xFF16C800,
                 0xFF160800);
    (*(BattleResultsAdvanceLevelUpQueueState * *)&battle_results_state)->queues_EC8[i].current_6C[(*(BattleResultsAdvanceLevelUpQueueState * *)&battle_results_state)->entries_1080[i].side_00] =
        (*(BattleResultsAdvanceLevelUpQueueState * *)&battle_results_state)->queues_EC8[i].slots_09[0];
    if ((*(BattleResultsAdvanceLevelUpQueueState * *)&battle_results_state)->queues_EC8[i].shift_08 != 0) {
        for (k = 0; k < 98; k++) {
            (*(BattleResultsAdvanceLevelUpQueueState * *)&battle_results_state)->queues_EC8[i].slots_09[k] = (*(BattleResultsAdvanceLevelUpQueueState * *)&battle_results_state)->queues_EC8[i].slots_09[k + 1];
            (*(BattleResultsAdvanceLevelUpQueueState * *)&battle_results_state)->queues_EC8[i].slots_09[k + 1] = 0;
        }
    } else {
        (*(BattleResultsAdvanceLevelUpQueueState * *)&battle_results_state)->queues_EC8[i].slots_09[0]++;
    }
    (*(BattleResultsAdvanceLevelUpQueueState * *)&battle_results_state)->queues_EC8[i].busy_00[(*(BattleResultsAdvanceLevelUpQueueState * *)&battle_results_state)->entries_1080[i].side_00] = 1;
    (*(BattleResultsAdvanceLevelUpQueueState * *)&battle_results_state)->levels_34[member]--;
    if ((*(BattleResultsAdvanceLevelUpQueueState * *)&battle_results_state)->phase_04 < 9) {
        if ((*(BattleResultsAdvanceLevelUpQueueState * *)&battle_results_state)->stats_50[i].bonus_01 < 99) {
            (*(BattleResultsAdvanceLevelUpQueueState * *)&battle_results_state)->stats_50[i].bonus_01++;
        } else {
            (*(BattleResultsAdvanceLevelUpQueueState * *)&battle_results_state)->queues_EC8[i].busy_00[0] = 0;
            (*(BattleResultsAdvanceLevelUpQueueState * *)&battle_results_state)->queues_EC8[i].busy_00[1] = 0;
            (*(BattleResultsAdvanceLevelUpQueueState * *)&battle_results_state)->levels_34[member] = 0;
        }
    }
}

/*
 * battle_results_advance_level_up_queue: advance each member's queue of level-up rows.
 *
 * Game: moves every member to the next queued row (stat gains, learned moves, items) when the
 *   current one has been shown, and starts its slide.
 * In: the results screen block (battle_results_state).
 * Out: none.
 * Side effects: writes the block; requests sounds.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void battle_results_advance_level_up_queue(void)
{
    s16 slot;
    s16 index;
    s32 i;

    for (i = 0; (slot = i) < (*(BattleResultsAdvanceLevelUpQueueState * *)&battle_results_state)->count_0C; i++) {
        if ((*(BattleResultsAdvanceLevelUpQueueState * *)&battle_results_state)->phase_04 >= 4) {
            results_gauge_phases(i);
        }
        if ((*(BattleResultsAdvanceLevelUpQueueState * *)&battle_results_state)->queues_EC8[i].busy_00[(*(BattleResultsAdvanceLevelUpQueueState * *)&battle_results_state)->entries_1080[i].side_00] != 0) {
            continue;
        }
        index = i;
        if ((*(BattleResultsAdvanceLevelUpQueueState * *)&battle_results_state)->levels_34[index] > 0) {
            push_level(i, slot, index);
        } else if ((*(BattleResultsAdvanceLevelUpQueueState * *)&battle_results_state)->pending_38[index] > 0) {
            switch ((*(BattleResultsAdvanceLevelUpQueueState * *)&battle_results_state)->pending_38[index]) {
            case 1:
                if ((*(BattleResultsAdvanceLevelUpQueueState * *)&battle_results_state)->entries_1080[i].shown_02[0] != 0) {
                    move_object(slot + 12, 0.0f, 0.0f, 520.0f,
                                0.0f, 8, 0);
                    move_object(slot + 16, 0.0f, 0.0f, 520.0f,
                                0.0f, 8, 0);
                }
                reset_record(&(*(BattleResultsAdvanceLevelUpQueueState * *)&battle_results_state)->records_370[i], 0x160800, 0x160800);
                (*(BattleResultsAdvanceLevelUpQueueState * *)&battle_results_state)->entries_1080[i].shown_02[0] = 0;
                break;
            case 2:
                if ((*(BattleResultsAdvanceLevelUpQueueState * *)&battle_results_state)->entries_1080[i].shown_02[0] != 0) {
                    move_object(slot + 12, 0.0f, 0.0f, -320.0f,
                                0.0f, 6, slot);
                    move_object(slot + 16, 0.0f, 0.0f, -320.0f,
                                0.0f, 6, slot);
                }
                reset_record(&(*(BattleResultsAdvanceLevelUpQueueState * *)&battle_results_state)->records_370[i], 0x160800, 0x160800);
                (*(BattleResultsAdvanceLevelUpQueueState * *)&battle_results_state)->entries_1080[i].shown_02[0] = 0;
                break;
            case 3:
                if ((*(BattleResultsAdvanceLevelUpQueueState * *)&battle_results_state)->entries_1080[i].shown_02[0] != 0) {
                    move_object(slot + 12, 0.0f, 0.0f, 520.0f,
                                0.0f, 8, 0x3C);
                    move_object(slot + 16, 0.0f, 0.0f, 520.0f,
                                0.0f, 8, 0x3C);
                }
                reset_record(&(*(BattleResultsAdvanceLevelUpQueueState * *)&battle_results_state)->records_370[i], 0x160800, 0x160800);
                (*(BattleResultsAdvanceLevelUpQueueState * *)&battle_results_state)->entries_1080[i].shown_02[0] = 0;
                break;
            }
            (*(BattleResultsAdvanceLevelUpQueueState * *)&battle_results_state)->pending_38[index] = 0;
        }
    }
}

/* --- 0x800E7934: results gauge phases --- */

/*
 * Departure from the decomp: the sprite group sprite_file_find_group returns is game data at retail layout
 * (src/game/include/sprite.h), so its entries word (+0x04) is a guest address, read through
 * HOST(); the decomp's view declared it a host pointer, which reads 8 bytes at +0x08.
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * For each side of a gauge slot that is active, runs its phase: 0 starts the movement
 * and the result fade (or queues event 26 past mode 9), 3 fades and moves the entry, 5
 * and 18 fade the entry's colour in and out from the group's first entry colour, 22
 * ends it; then lays out the entry (level_up_queue_draw).
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

static inline void fade(Fade *f, int duration_wide,u32 start,u32 end)
{
    s16 duration = (s16)duration_wide; /* skies: narrowed on entry, as on PowerPC */
    f->duration=duration;
    f->field16=0; f->field12=0; f->field14=0;
    f->start=start; f->value=start; f->end=end;
    f->flags|=2; f->flags&=~0x38;
}
static inline void event(int kind_wide)
{
    s16 kind = (s16)kind_wide; /* skies: narrowed on entry, as on PowerPC */
    s16 head=(*(State * *)&battle_results_state)->head;
    Event *e;
    if(head<14) (*(State * *)&battle_results_state)->head=head+1;
    else (*(State * *)&battle_results_state)->head=0;
    e=&(*(State * *)&battle_results_state)->events[head];
    e->kind=kind; e->value=0; e->flags=0; e->flags|=1; e->fieldA=0;
}
static inline void move(Movement *m,float x,float y,float tx,float ty,int length_wide)
{
    u16 length = (u16)length_wide; /* skies: narrowed on entry, as on PowerPC */
    m->x=x; m->y=y;
    ((void (*)(void *, u16, s16, float, float))panel_record_start_two_axis)(m,length,-1,tx,ty);
    ((void (*)(void *, u16, u16))panel_record_set_animation_state)(m,15,0);
}
/*
 * results_gauge_phases: steps a battle results-screen gauge's fade and movement phases.
 *
 * Game: animates the results screen's gauges after a battle (experience and level-up
 *   entries): starts their movement and fade, fades their colour in and out, ends them.
 * In: arg, the gauge slot. Reads the sprite group sprite_file_find_group returns (retail layout).
 * Out: nothing.
 * Side effects: moves and recolours the slot's sprite entries, queues event 26 past mode
 *   9, lays the entry out (level_up_queue_draw).
 * Confirmed: in a run, the second battle's results screen crashed here once level-ups
 *   worked (it had drawn tinted red before), reading the group's entries word as a host
 *   pointer; the survey that followed fixed 27 more sprite-group readers (PR #27;
 *   the development notes "Fixing data opens code paths").
 */
void results_gauge_phases(int arg)
{
    SpriteGroup *resource=sprite_file_find_group((*(State * *)&battle_results_state)->resources,20);
    s16 slot=arg;
    s16 side;
    for(side=0;side<2;side++) {
        s16 active=(*(State * *)&battle_results_state)->groups[slot].active[side];
        s16 second=(*(State * *)&battle_results_state)->entries[slot].second[side];
        s16 first=(*(State * *)&battle_results_state)->entries[slot].first[side];
        u32 color;
        Fade *f;
        if(active) {
            switch((*(State * *)&battle_results_state)->groups[slot].phase[side]) {
            case 0:
                move(&(*(State * *)&battle_results_state)->objects[second],-240.0f,0.0f,0.0f,0.0f,3);
                if((*(State * *)&battle_results_state)->mode<9) {
                    event(16);
                    if(!((*(State * *)&battle_results_state)->fades[slot].flags&0x30)) {
                        fade(&(*(State * *)&battle_results_state)->fades[slot],15,0xFF16FF00,0x0016FF00);
                        f=&(*(State * *)&battle_results_state)->fades[slot];
                        f->flags|=0x30;
                        f->flags&=~0x8000;
                    }
                } else event(26);
                break;
            case 3:
                fade(&(*(State * *)&battle_results_state)->fades[second],7,0xFF160800,0xFF16C800);
                move(&(*(State * *)&battle_results_state)->entry_objects[first],0.0f,0.0f,0.0f,-16.0f,15);
                break;
            case 5:
                color=((ResourceData *)HOST(resource->entries_04))->color;
                fade(&(*(State * *)&battle_results_state)->entry_fades[first],2,color,color|0xFF000000);
                break;
            case 18:
                fade(&(*(State * *)&battle_results_state)->entry_fades[first],2,
                     ((ResourceData *)HOST(resource->entries_04))->color|0xFF000000,((ResourceData *)HOST(resource->entries_04))->color&0xFFFFFF);
                break;
            case 22:
                (*(State * *)&battle_results_state)->groups[slot].active[side]=0;
                (*(State * *)&battle_results_state)->groups[slot].phase[side]=-1;
                break;
            }
            (*(State * *)&battle_results_state)->groups[slot].phase[side]++;
        }
        ((void (*)(int, Entry *, s16))level_up_queue_draw)(arg,&(*(State * *)&battle_results_state)->entries[slot],side);
    }
}

/* --- 0x800E7D0C: member level-up queue panel draw --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Departure from the decomp: the
 * result screen block battle_results_state (0x1610 bytes, battle_results_allocate) keeps its retail
 * layout, as its other twenty units declare it and battle_results_allocate allocates it, so the
 * 0x18-byte fade records at +0x370 and +0x10D0 keep their retail stride: their word
 * +0x08 is the packed ARGB colour colour_fade_record_step steps (u32, not a pointer), which the
 * host view had grown to 0x20 bytes and moved every later field past the 0x1610-byte
 * block. The sprite group from sprite_file_find_group is the retail-layout group of sprite.h:
 * its entries word (+0x04) is a guest address, entry 0's colour is +0x14 and the
 * origin +0x14/+0x18.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008.
 *
 * Draws one row of the level-up queue: the frame, the two coloured bars (the primary
 * and secondary fade records' current colours swapped into the parts' tints) and,
 * by the queue's shift and current entry, either the plain frame, the icon of the
 * current entry or its 1-based number in two shades.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

static inline f32 draw_part(s32 id, f32 x, f32 y, f32 depth)
{
    SpriteGroup *resource;

    resource = sprite_file_find_group((*(LevelUpQueueDrawState * *)&battle_results_state)->table_15F8, id);
    resource->origin_x_14 = x;
    resource->origin_y_18 = y;
    sprite_group_draw_quads_state2_default(resource, 0, 0, 1, depth, 0.0f, 1.0f, 1.0f);
    return depth + 0.05f * (f32)resource->count_08;
}

static inline f32 draw_swapped(s32 id, f32 x, f32 y, f32 depth, u32 color, s32 mode)
{
    SpriteGroup *resource;
    SpriteEntry *entry;
    u32 saved;

    resource = sprite_file_find_group((*(LevelUpQueueDrawState * *)&battle_results_state)->table_15F8, id);
    entry = (SpriteEntry *)HOST(resource->entries_04);
    saved = entry->color_14;
    resource->origin_x_14 = x;
    resource->origin_y_18 = y;
    entry->color_14 = color;
    sprite_group_draw_quads_state2_default(resource, 0, mode, 1, depth, 0.0f, 1.0f, 1.0f);
    entry->color_14 = saved;
    return depth + 0.05f * (f32)resource->count_08;
}

static inline void draw_number(int x_wide, int y_wide, s32 value)
{
    s16 x = (s16)x_wide; s16 y = (s16)y_wide; /* skies: narrowed on entry, as on PowerPC */
    const char *digits[10] = {
        "\x82\x4F", "\x82\x50", "\x82\x51", "\x82\x52", "\x82\x53",
        "\x82\x54", "\x82\x55", "\x82\x56", "\x82\x57", "\x82\x58",
    };

    if (value < 10) {
        text_queue_at_position(x, y, skies_language_text_at(0x80349750 + 4 * value, digits[value])); /* skies: language */
    } else {
        text_queue_number(x, y, value, 0xC002);
    }
}

/*
 * level_up_queue_draw: one member's level-up queue marker on the results screen.
 *
 * Game: the frame and bars (and the current entry's icon or number) of a member's queue
 *   of level-up rows, laid out from the row's panel record (results_gauge_phases).
 * In: row_wide: the member's row; entry: its slots; side_wide: which of the two.
 * Out: nothing.
 * Side effects: steps both fade records and panel records; draws; queues the number's
 *   text. With --widescreen the marker goes with the panel it sits on: the wide frame's
 *   left side when it is in the screen's left half, the right side otherwise
 *   (skies_widescreen_pin; port only, off by default).
 * Confirmed: read from the code and the decompiled source; its side from
 *   captures of the opening's level-ups at 4:3, 16:9, 21:9 and 32:9 (2026-11-24,
 *   docs/widescreen.md).
 */
void level_up_queue_draw(int row_wide, BattleResultsDrawMemberRowsEntry *entry, int side_wide)
{
    s16 row = (s16)row_wide; s16 side = (s16)side_wide; /* skies: narrowed on entry, as on PowerPC */
    s32 icons[6] = { 0x20, 0x21, 0x23, 0x22, 0x24, 0x25 };
    LevelUpQueueDrawRecord *primary_record;
    LevelUpQueueDrawRecord *secondary_record;
    BattleResultsUpdateMemberPanelsObject *primary;
    BattleResultsUpdateMemberPanelsObject *secondary;
    s16 primary_index;
    s16 secondary_index;
    s16 x;
    s16 y;
    f32 depth;
    f32 saved;
    u32 color;

    primary_index = entry->index_08[side];
    secondary_index = entry->kind_04[side];
    primary_record = &(*(LevelUpQueueDrawState * *)&battle_results_state)->records_370[primary_index];
    secondary_record = &(*(LevelUpQueueDrawState * *)&battle_results_state)->records_10D0[secondary_index];
    colour_fade_record_step(primary_record);
    colour_fade_record_step(secondary_record);
    primary = &(*(LevelUpQueueDrawState * *)&battle_results_state)->objects_580[primary_index];
    secondary = &(*(LevelUpQueueDrawState * *)&battle_results_state)->objects_1190[secondary_index];
    panel_record_step(primary);
    panel_record_step(secondary);
    x = primary->x_04;
    y = primary->y_08;
    depth = entry->value_0C[side];
    /* skies: --widescreen, with the panel it sits on */
    const int skies_pin = skies_widescreen_pin(x + 0x92 < 320 ? SKIES_PIN_LEFT : SKIES_PIN_RIGHT);

    if ((*(LevelUpQueueDrawState * *)&battle_results_state)->queues_EC8[row].shift_08 == 0 &&
        (*(LevelUpQueueDrawState * *)&battle_results_state)->queues_EC8[row].current_6C[side] == 0) {
        depth = draw_part(0x12, x + 0xAC, row * 0x40 + 0x78 + y, depth);
        color = primary_record->color_08;
        depth = draw_swapped(0x13, x + 0xAC, row * 0x40 + 0x78 + y, depth,
                             color, 0);
        color = secondary_record->color_08;
        depth = draw_swapped(0x14, x + 0xAC + (s16)secondary->x_04 + 2,
                             row * 0x40 + 0x78 + y + (s16)secondary->y_08 + 0x13, depth,
                             color, 1);
        draw_part(0x15, x + 0xAC, row * 0x40 + 0x78 + y, depth);
    } else if ((*(LevelUpQueueDrawState * *)&battle_results_state)->queues_EC8[row].shift_08 != 0) {
        depth = draw_part(0x3B, x + 0x92, row * 0x40 + 0x78 + y, depth);
        color = primary_record->color_08;
        depth = draw_swapped(0x3C, x + 0x92, row * 0x40 + 0x78 + y, depth,
                             color, 0);
        color = secondary_record->color_08;
        depth = draw_swapped(0x3D, x + 0x92 + (s16)secondary->x_04,
                             row * 0x40 + 0x78 + y + (s16)secondary->y_08 + 0x13, depth,
                             color, 1);
        depth = draw_part(0x3E, x + 0x92, row * 0x40 + 0x78 + y, depth);
        draw_part(icons[(*(LevelUpQueueDrawState * *)&battle_results_state)->queues_EC8[row].current_6C[side]], x + 0x98,
                  row * 0x40 + 0x76 + y, depth);
    } else {
        depth = draw_part(0x37, x + 0x92, row * 0x40 + 0x78 + y, depth);
        color = primary_record->color_08;
        depth = draw_swapped(0x38, x + 0x92, row * 0x40 + 0x78 + y, depth,
                             color, 0);
        color = secondary_record->color_08;
        depth = draw_swapped(0x39, x + 0x92 + (s16)secondary->x_04,
                             row * 0x40 + 0x78 + y + (s16)secondary->y_08 + 0x13, depth,
                             color, 1);
        depth = draw_part(0x3A, x + 0x92, row * 0x40 + 0x78 + y, depth);
        saved = text_style_get_depth();
        depth += 1.25f;
        text_style_set_depth(depth);
        text_colour_stack_push();
        text_style_set_colour(0xFF160800);
        draw_number(x + 0x98, row * 0x40 + 0x76 + y,
                    (*(LevelUpQueueDrawState * *)&battle_results_state)->queues_EC8[row].current_6C[side] + 1);
        depth += 1.25f;
        text_style_set_depth(depth);
        text_style_set_colour(0xFF16FF00);
        draw_number(x + 0x97, row * 0x40 + 0x75 + y,
                    (*(LevelUpQueueDrawState * *)&battle_results_state)->queues_EC8[row].current_6C[side] + 1);
        text_colour_stack_pop(1);
        text_style_set_depth(saved);
    }
    skies_widescreen_pin(skies_pin);
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x800E88FC: draw a result row of two items --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */

/* Same sprite-draw helper as battle_results_draw_level_rows: place resource `id` at (x, y), draw it at
 * depth `value` and return the depth advanced by 0.05 per unit of its width. */
static inline f32 battle_results_draw_item_row_draw(s32 id, s32 x, s32 y, f32 value)
{
    BattleResultsDrawItemRowResource *resource;

    resource = sprite_file_find_group((*(BattleResultsDrawItemRowScreen * *)&battle_results_state)->table_15F8, id);
    resource->x_14 = (f32)x;
    resource->y_18 = (f32)y;
    sprite_group_draw_quads_state2_default(resource, 0, 0, 1, value, 0.0f, 1.0f, 1.0f);
    return value + 0.05f * (f32)resource->width_08;
}

/*
 * battle_results_draw_item_row: draw a result row of two items.
 *
 * Game: draws the row's two item icons and names at the row's position and fade.
 * In: the row and its position.
 * Out: none.
 * Side effects: draws.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void battle_results_draw_item_row(int row_wide, s32 first_item, s32 second_item, s32 slot, f32 depth)
{ s16 row = (s16)row_wide; /* skies: narrowed on entry, as on PowerPC */
    char text[0x18];
    u32 icons[6];
    BattleResultsDrawItemRowCursor *cursor;
    f32 saved;
    s16 x;
    s16 y;
    s16 i;
    s32 item;

    icons[0] = battle_results_item_icons[0];
    icons[1] = battle_results_item_icons[1];
    icons[2] = battle_results_item_icons[2];
    icons[3] = battle_results_item_icons[3];
    icons[4] = battle_results_item_icons[4];
    icons[5] = battle_results_item_icons[5];
    saved = text_style_get_depth();
    text_colour_stack_push();
    text_style_set_colour(0xFF160800);

    colour_fade_record_step(&(*(BattleResultsDrawItemRowScreen * *)&battle_results_state)->fades_370[slot]);
    cursor = &(*(BattleResultsDrawItemRowScreen * *)&battle_results_state)->cursors_580[slot];
    panel_record_step(cursor);

    x = cursor->x_04;
    y = cursor->y_08;
    depth = battle_results_draw_item_row_draw(9, x + 0x148, y + (row * 64 + 0x58), depth);
    depth = battle_results_draw_item_row_draw(0x16, x + 0x148, y + (row * 64 + 0x58), depth);

    for (i = 0; i < 2; i++) {
        item = first_item;
        if (i != 0) {
            item = second_item;
        }
        if (item < 0) {
            continue;
        }
        depth = battle_results_draw_item_row_draw(icons[magic_records[item].element], x + 0x158, y + (row * 64 + i * 0x18 + 0x5E), depth);
        text_style_set_depth(depth);
        fn_8025F120(text, magic_records[item].name);
        fn_8025F0B0(text, battle_results_magic_suffix);
        text_queue_at_position(x + 0x170, y + (row * 64 + i * 0x18 + 0x5E), text);
        depth += 1.25f;
    }

    text_style_set_depth(saved);
    text_colour_stack_pop(1);
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x800E8C6C: draw the bonus result row --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */

/* Same sprite-draw helper as battle_results_draw_item_row/battle_results_draw_level_rows: place resource `id` at (x, y), draw it at
 * depth `value` and return the depth advanced by 0.05 per unit of its width. */
static inline f32 battle_results_draw_bonus_row_draw(s32 id, s32 x, s32 y, f32 value)
{
    BattleResultsDrawItemRowResource *resource;

    resource = sprite_file_find_group((*(BattleResultsDrawBonusRowScreen * *)&battle_results_state)->table_15F8, id);
    resource->x_14 = (f32)x;
    resource->y_18 = (f32)y;
    sprite_group_draw_quads_state2_default(resource, 0, 0, 1, value, 0.0f, 1.0f, 1.0f);
    return value + 0.05f * (f32)resource->width_08;
}

/*
 * battle_results_draw_bonus_row: draw the bonus result row.
 *
 * Game: draws six values with their labels; a value that does not apply shows as "----".
 * In: the row and its position.
 * Out: none.
 * Side effects: draws.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void battle_results_draw_bonus_row(int row_wide, BattleResultsDrawBonusRowValues *values, int slot_wide, f32 depth)
{ s16 row = (s16)row_wide; s16 slot = (s16)slot_wide; /* skies: narrowed on entry, as on PowerPC */
    s16 row_offset;
    s16 x;
    s16 y;
    s16 i;
    s16 text_x;
    s16 text_y;
    s32 *value;
    s16 *flag;
    BattleResultsDrawItemRowCursor *cursor;
    f32 saved;
    f32 current;
    f32 highlight;
    BattleResultsDrawBonusRowPoint points[6] = { { 0x17D, 0x5E }, { 0x1DD, 0x5E }, { 0x23D, 0x5E },
                                  { 0x17D, 0x76 }, { 0x1DD, 0x76 }, { 0x23D, 0x76 } };

    saved = text_style_get_depth();
    text_colour_stack_push();
    text_style_set_colour(0xFF160800);
    colour_fade_record_step(&(*(BattleResultsDrawBonusRowScreen * *)&battle_results_state)->fades_370[slot]);
    cursor = &(*(BattleResultsDrawBonusRowScreen * *)&battle_results_state)->cursors_580[slot];
    panel_record_step(cursor);
    x = cursor->x_04;
    y = cursor->y_08;
    row_offset = row * 64;
    current = battle_results_draw_bonus_row_draw(9, x + 0x148, row_offset + 0x58 + y, depth);
    current = battle_results_draw_bonus_row_draw(0x17, x + 0x148, row_offset + 0x58 + y, current);
    highlight = current + 1.25f;
    text_style_set_depth(current);

    value = values->values_00;
    flag = values->flags_18;
    for (i = 0; i < 6; i++, value++, flag++) {
        text_x = x + points[i].x;
        text_y = y + (row_offset + points[i].y);
        text_style_set_colour(0xFF160800);
        if (*value > 0) {
            if (*flag >= 0) {
                text_style_set_depth(current);
                text_queue_number(text_x, text_y, *value, 0xC004);
                current += 0.1f;
                if (*flag > 0) {
                    if ((*(BattleResultsDrawBonusRowScreen * *)&battle_results_state)->mode_004 == 9) {
                        /* Colour of the fade selected by this row's current side. */
                        text_style_set_colour((*(BattleResultsDrawBonusRowScreen * *)&battle_results_state)->fades_370[(*(BattleResultsDrawBonusRowScreen * *)&battle_results_state)->entries_2C8[row]
                                        .index_08[(*(BattleResultsDrawBonusRowScreen * *)&battle_results_state)->entries_2C8[row].side_00]].colour_08);
                    } else {
                        text_style_set_colour(0xFF16FF00);
                    }
                    text_style_set_depth(highlight);
                    text_queue_number((s16)(text_x - 1), (s16)(text_y - 1), *value, 0xC004);
                    highlight += 0.1f;
                }
            }
        } else {
            text_style_set_depth(current);
            text_queue_at_position(text_x, text_y, "----");
            current += 0.1f;
        }
    }
    text_colour_stack_pop(1);
    text_style_set_depth(saved);
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x800E9044: draw a result row of stat gains --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */

/*
 * battle_results_draw_stat_row: draw a result row of stat gains.
 *
 * Game: draws four stat names each with its "+" gain.
 * In: the row and its position.
 * Out: none.
 * Side effects: draws.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void battle_results_draw_stat_row(f32 depth, int kind_wide, int row_wide, s32 value0, s32 value1, s32 value2, s32 value3, s32 slot)
{ s16 kind = (s16)kind_wide; s16 row = (s16)row_wide; /* skies: narrowed on entry, as on PowerPC */
    s32 values[4];
    BattleResultsDrawStatRowCell cells[4] = { { 0x1A0, 0x5E }, { 0x224, 0x5E }, { 0x1A0, 0x76 }, { 0x224, 0x76 } };
    s16 row_offset;
    BattleResultsDrawStatRowCell *cell;
    s32 x;
    s32 *value;
    s32 y;
    s32 origin_y;
    s16 base_x;
    s16 base_y;
    SpriteGroup *sprite;
    BattleResultsDrawItemRowCursor *anchor;
    s32 *entry;
    BattleResultsDrawStatRowCell *pos;
    s32 row_y;
    s16 i;
    f32 saved_depth;
    f32 text_depth;

    values[0] = value0;
    values[1] = value1;
    values[2] = value2;
    values[3] = value3;

    saved_depth = text_style_get_depth();
    text_colour_stack_push();
    text_style_set_colour(0xFF160800);
    colour_fade_record_step(&(*(BattleResultsDrawStatRowState * *)&battle_results_state)->fades_370[slot]);
    anchor = &(*(BattleResultsDrawStatRowState * *)&battle_results_state)->anchors_580[slot];
    panel_record_step(anchor);
    base_x = (s16)anchor->x_04;
    base_y = (s16)anchor->y_08;

    sprite = (SpriteGroup *)sprite_file_find_group((*(BattleResultsDrawStatRowState * *)&battle_results_state)->table_15F8, 9);
    row_offset = row * 64;
    x = base_x + 0x148;
    sprite->origin_x_14 = (f32)x;
    origin_y = base_y;
    y = row_offset + 0x58 + origin_y;
    sprite->origin_y_18 = (f32)y;
    ((void (*)(void *, void *, void *, void *, f32, f32, f32, f32))sprite_group_draw_quads_state2_default)(sprite, 0, 0, (void *)1, depth, 0.0f, 1.0f, 1.0f);
    depth += 0.05f * (f32)sprite->count_08;

    switch (kind) {
    case 2:
        sprite = (SpriteGroup *)sprite_file_find_group((*(BattleResultsDrawStatRowState * *)&battle_results_state)->table_15F8, 0xD);
        break;
    case 3:
        sprite = (SpriteGroup *)sprite_file_find_group((*(BattleResultsDrawStatRowState * *)&battle_results_state)->table_15F8, 0xE);
        break;
    case 4:
        sprite = (SpriteGroup *)sprite_file_find_group((*(BattleResultsDrawStatRowState * *)&battle_results_state)->table_15F8, 0xC);
        break;
    default:
        sprite = (SpriteGroup *)sprite_file_find_group((*(BattleResultsDrawStatRowState * *)&battle_results_state)->table_15F8, 0xC);
        break;
    }
    sprite->origin_x_14 = (f32)x;
    sprite->origin_y_18 = (f32)y;
    ((void (*)(void *, void *, void *, void *, f32, f32, f32, f32))sprite_group_draw_quads_state2_default)(sprite, 0, 0, (void *)1, depth, 0.0f, 1.0f, 1.0f);
    depth += 0.05f * (f32)sprite->count_08;

    text_depth = depth;
    text_style_set_depth(text_depth);
    row_y = row_offset + origin_y;
    value = values;
    cell = cells;
    entry = value;
    pos = cell;
    for (i = 0; i < 4; entry++, pos++, i++) {
        if (*entry >= 0) {
            pos->x += base_x;
            pos->y += row_y;
            if (*entry < 1000) {
                ((void (*)(s32, s32, const char *))text_queue_at_position)(pos->x, pos->y, "+");
            }
            ((void (*)(s32, s32, s32, s32))text_queue_number)((s16)(pos->x + 2), pos->y, *entry, 0xC004);
        }
    }
    text_depth += 10.0f;
    text_style_set_depth(text_depth);
    text_style_set_colour(0xFF16FF00);
    for (i = 0; i < 4; value++, cell++, i++) {
        if (*value > 0) {
            cell->x -= 1;
            cell->y -= 1;
            if (*value < 1000) {
                ((void (*)(s32, s32, const char *))text_queue_at_position)(cell->x, cell->y, "+");
            }
            ((void (*)(s32, s32, s32, s32))text_queue_number)((s16)(cell->x + 2), cell->y, *value, 0xC004);
        }
    }
    text_style_set_depth(saved_depth);
    text_colour_stack_pop(1);
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x800E9424: draw the experience result row --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */

/*
 * battle_results_draw_experience_row: draw the experience result row.
 *
 * Game: draws "Total Exp." and "Next" with their numbers.
 * In: the row and its position.
 * Out: none.
 * Side effects: draws.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void battle_results_draw_experience_row(int row_wide, s32 total, s32 next, int slot_wide, f32 scale)
{ s16 row = (s16)row_wide; s16 slot = (s16)slot_wide; /* skies: narrowed on entry, as on PowerPC */
    f32 saved;
    BattleResultsDrawExperienceRowSprite *sprite;
    s16 x;
    s16 y;
    s16 line;
    s32 text_y1;
    s32 text_y2;
    s16 text_x;
    s16 num_x;
    s16 num_y;
    BattleResultsUpdateMemberPanelsObject *payload;

    saved = text_style_get_depth();
    text_colour_stack_push();
    text_style_set_colour(0xFF160800);
    colour_fade_record_step(&(*(BattleResultsDrawExperienceRowState * *)&battle_results_state)->fades_0370[slot]);
    payload = &(*(BattleResultsDrawExperienceRowState * *)&battle_results_state)->payloads_0580[slot];
    panel_record_step(payload);
    x = payload->x_04;
    y = payload->y_08;
    sprite = sprite_file_find_group((*(BattleResultsDrawExperienceRowState * *)&battle_results_state)->sprites_15F8, 9);
    sprite->x_14 = (f32)(x + 0x148);
    sprite->y_18 = (f32)(y + (row * 64 + 0x58));
    sprite_group_draw_quads_state2_default(sprite, 0, 0, 1, scale, 0.0f, 1.0f, 1.0f);
    scale = 0.05f * (f32)sprite->width_08 + scale;
    sprite = sprite_file_find_group((*(BattleResultsDrawExperienceRowState * *)&battle_results_state)->sprites_15F8, 0x16);
    sprite->x_14 = (f32)(x + 0x148);
    sprite->y_18 = (f32)(y + (row * 64 + 0x58));
    sprite_group_draw_quads_state2_default(sprite, 0, 0, 1, scale, 0.0f, 1.0f, 1.0f);
    text_style_set_depth(0.05f * (f32)sprite->width_08 + scale);
    line = row * 64;
    text_x = x + 0x160;
    text_y1 = y + (line + 0x5E);
    ((void (*)(s16, s32, const char *))text_queue_at_position)(text_x, (s16)text_y1, skies_language_string(battle_results_draw_experience_row_text1)); /* skies: language */
    text_y2 = y + (line + 0x76);
    ((void (*)(s16, s32, const char *))text_queue_at_position)(text_x, (s16)text_y2, skies_language_string(battle_results_draw_experience_row_text2)); /* skies: language */
    text_queue_number((s16)(x + 0x1F8), (s16)text_y1, total, 0xC008);
    num_x = x + 0x204;
    num_y = text_y2;
    if (next >= 0) {
        text_queue_number(num_x, num_y, next, 0xC007);
    } else {
        ((void (*)(s16, s32, const char *))text_queue_at_position)(num_x, num_y, battle_results_draw_experience_row_text3);
    }
    text_colour_stack_pop(1);
    text_style_set_depth(saved);
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x800E96C0: draw the results screen's party panel --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */

/*
 * battle_results_draw_party_panel: draw the results screen's party panel.
 *
 * Game: draws three entries, each a member's icon, name and level.
 * In: the panel and its position.
 * Out: none.
 * Side effects: draws.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void battle_results_draw_party_panel(void)
{
    s32 handles[18] = { 0x1E, 0x2D, 0x1F, 0x1E, 0x30, 0x31, 0x36, 0x35, 0x27, 0x28, 0x29, 0x2A, 0x2B, 0x2C, 0x31, 0x32, 0x33, 0x34 };
    s16 x;
    s16 y;
    s32 row;
    s16 i;
    BattleResultsStepMember *member;
    BattleResultsDrawPartyPanelResource *resource;
    BattleResultsDrawPartyPanelCursor *cursor;
    f32 saved;
    f32 value;
    s16 slot;
    s8 icon;

    saved = text_style_get_depth();
    colour_fade_record_step((*(BattleResultsDrawPartyPanelScreen * *)&battle_results_state)->fade_568);
    cursor = (*(BattleResultsDrawPartyPanelScreen * *)&battle_results_state)->cursor_E5C;
    panel_record_step(cursor);
    x = cursor->x_04;
    y = cursor->y_08;
    text_colour_stack_push();
    text_style_set_colour(0xFF160800);

    value = (*(BattleResultsDrawPartyPanelScreen * *)&battle_results_state)->top_36C;
    resource = sprite_file_find_group((*(BattleResultsDrawPartyPanelScreen * *)&battle_results_state)->table_15F8, 8);
    resource->x_14 = (f32)(x + 0x9E);
    resource->y_18 = (f32)(y + 0x168);
    sprite_group_draw_quads_state2_default(resource, 0, 0, 1, value, 0.0f, 1.0f, 1.0f);
    value += 0.05f * (f32)resource->height_08;

    resource = sprite_file_find_group((*(BattleResultsDrawPartyPanelScreen * *)&battle_results_state)->table_15F8, 10);
    resource->x_14 = (f32)(x + 0x9E);
    resource->y_18 = (f32)(y + 0x168);
    sprite_group_draw_quads_state2_default(resource, 0, 0, 1, value, 0.0f, 1.0f, 1.0f);
    value += 0.05f * (f32)resource->height_08;

    for (i = 0; i < 3; i++) {
        member = &(*(BattleResultsDrawPartyPanelScreen * *)&battle_results_state)->members_28[i];
        if (member->id_00 >= 0) {
            slot = item_category(member->id_00);
            if (slot == 0) {
                if (member->id_00 == 0x47 || member->id_00 == 0x49) {
                    slot = 8;
                } else if (member->id_00 == 0x48) {
                    slot = 9;
                } else if (member->id_00 < 0x10) {
                    slot = 8;
                } else if (member->id_00 < 0x20) {
                    slot = 9;
                } else if (member->id_00 < 0x30) {
                    slot = 10;
                } else if (member->id_00 < 0x3A) {
                    slot = 11;
                } else if (member->id_00 < 0x40) {
                    slot = 12;
                } else if (member->id_00 >= 0x4A) {
                    /* skies: mods. The disc's unused records (0x4A to 0x4F), which a mod's tables
                     * can make a weapon: its wielder's icon, from the record's member byte (+0x11,
                     * as the menus use), in place of Gilder's. */
                    s8 who = ((const s8 *)item_data_row(member->id_00))[0x11];
                    slot = who >= 0 && who <= 5 ? 8 + who : 13;
                } else {
                    slot = 13;
                }
            } else if (slot == 5) {
                icon = ship_cannon_records[member->id_00 - 0x190].icon_12;
                switch (icon) {
                case 1:
                    slot = 15;
                    break;
                case 2:
                    slot = 16;
                    break;
                case 3:
                    slot = 17;
                    break;
                case 0:
                default:
                    slot = 14;
                    break;
                }
            }
            resource = sprite_file_find_group((*(BattleResultsDrawPartyPanelScreen * *)&battle_results_state)->table_15F8, handles[slot]);
            row = y;
            row += 0x173 + i * 0x19;
            resource->x_14 = (f32)(x + 0xD8);
            resource->y_18 = (f32)row;
            sprite_group_draw_quads_state2_default(resource, 0, 0, 1, value, 0.0f, 1.0f, 1.0f);
            value += 0.05f * (f32)resource->height_08;
            text_style_set_depth(value);
            text_queue_at_position(x + 0xF0, row, item_data_row(member->id_00));
            text_queue_at_position(x + 0x1B0, row, skies_language_text_at(0x803497E0, "\x82\x77")); /* skies: language */
            text_queue_number((s16)(x + 0x1C6), (s16)row, member->level_02, 0xC002);
            value += 0.8f;
        }
    }
    text_colour_stack_pop(1);
    text_style_set_depth(saved);
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x800E9B04: draw the members' "Lv" rows --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */

static inline f32 battle_results_draw_level_rows_draw(s32 id, s32 x, s32 y, f32 value)
{
    BattleResultsDrawItemRowResource *resource;

    resource = sprite_file_find_group((*(BattleResultsDrawLevelRowsScreen * *)&battle_results_state)->table_15F8, id);
    resource->x_14 = (f32)x;
    resource->y_18 = (f32)y;
    sprite_group_draw_quads_state2_default(resource, 0, 0, 1, value, 0.0f, 1.0f, 1.0f);
    return value + 0.05f * (f32)resource->width_08;
}

/*
 * battle_results_draw_level_rows: draw the members' "Lv" rows.
 *
 * Game: draws each member's row at the left of the results screen: its frame, face,
 *   name, "Lv" label and level number, with the row's fade.
 * In: the rows and their position.
 * Out: none.
 * Side effects: draws. With --widescreen the rows are drawn at the wide frame's left side
 *   (skies_widescreen_pin; port only, off by default): at 4:3 they start at the left edge.
 * Confirmed: read from the code and the decompiled source; the left pin from
 *   captures of the opening's two results screens at 4:3, 16:9, 21:9 and 32:9
 *   (2026-11-24, docs/widescreen.md).
 */
void battle_results_draw_level_rows(void)
{
    s16 i;
    BattleResultsDrawItemRowCursor *cursor;
    BattleResultsDrawBonusRowFade *fade;
    s16 x;
    s16 y;
    char member;
    f32 saved;
    f32 value;
    const int skies_pin = skies_widescreen_pin(SKIES_PIN_LEFT); /* skies: --widescreen edge pin */

    saved = text_style_get_depth();
    for (i = 0; i < (*(BattleResultsDrawLevelRowsScreen * *)&battle_results_state)->count_00C; i++) {
        member = (*(BattleResultsDrawLevelRowsScreen * *)&battle_results_state)->rows_050[i].name_00;
        text_colour_stack_push();
        text_style_set_colour(0xFF160800);
        fade = &(*(BattleResultsDrawLevelRowsScreen * *)&battle_results_state)->fades_370[i];
        colour_fade_record_step(fade);
        cursor = &(*(BattleResultsDrawLevelRowsScreen * *)&battle_results_state)->cursors_580[i];
        panel_record_step(cursor);
        x = cursor->x_04;
        y = cursor->y_08;
        value = (*(BattleResultsDrawLevelRowsScreen * *)&battle_results_state)->top_318[i];

        value = battle_results_draw_level_rows_draw(15, x - 8, y + (i * 64 + 0x58), value);
        value = battle_results_draw_level_rows_draw(16, x - 8, y + (i * 64 + 0x58), value);
        value = battle_results_draw_level_rows_draw(17, x - 8, y + (i * 64 + 0x58), value);
        value = battle_results_draw_level_rows_draw(member + 24, x + 16, y + (i * 64 + 0x56), value);

        text_style_set_depth(value);
        text_queue_at_position(x + 0x4E, y + (i * 64 + 0x5E), (const char *)&((CharacterRecord *)&game_progress)[member]);
        /* skies: language: the European game starts the label 12 pixels further left
         * (0x800EA38C), as its French "Niv" is wider than "Lv". */
        text_queue_at_position(x + (skies_language_european() ? 0xCC : 0xD8), y + (i * 64 + 0x5E),
                               skies_language_text_at(0x803497E8, "Lv"));
        text_queue_number((s16)(x + 0xF0), (s16)(y + (i * 64 + 0x5E)), (*(BattleResultsDrawLevelRowsScreen * *)&battle_results_state)->rows_050[i].level_01, 0xC002);
        text_style_set_depth(value + 1.25f);
        text_style_set_colour(fade->colour_08);
        text_queue_number((s16)(x + 0xEF), (s16)(y + (i * 64 + 0x5D)), (*(BattleResultsDrawLevelRowsScreen * *)&battle_results_state)->rows_050[i].level_01, 0xC002);
        text_colour_stack_pop(1);
    }
    text_style_set_depth(saved);
    skies_widescreen_pin(skies_pin);
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x800E9F28: draw the results screen's three-number panel --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */

/*
 * battle_results_draw_number_panel: draw the results screen's three-number panel.
 *
 * Game: draws the panel with three numbers (experience, gold and one more) and highlights the one
 *   being counted.
 * In: the three numbers.
 * Out: none.
 * Side effects: draws.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void battle_results_draw_number_panel(s32 first, u32 second, s32 third)
{
    BattleResultsDrawPartyPanelCursor *cursor;
    s16 x;
    s16 y;
    BattleResultsDrawItemRowResource *resource;
    f32 value;
    f32 saved;
    f32 top;

    colour_fade_record_step((*(BattleResultsDrawNumberPanelScreen * *)&battle_results_state)->fade_550);
    cursor = &(*(BattleResultsDrawNumberPanelScreen * *)&battle_results_state)->cursor_DF0;
    panel_record_step(cursor);
    x = cursor->x_04;
    y = cursor->y_08;

    top = (*(BattleResultsDrawNumberPanelScreen * *)&battle_results_state)->top_368;
    resource = sprite_file_find_group((*(BattleResultsDrawNumberPanelScreen * *)&battle_results_state)->table_15F8, 6);
    resource->x_14 = (f32)(x + 0x47);
    /* retail widens y once (extsh r31) and reuses it for both draws and the text rows */
    resource->y_18 = (f32)(s32)y;
    sprite_group_draw_quads_state2_default(resource, 0, 0, 1, top, 0.0f, 1.0f, 1.0f);
    value = top + 0.05f * (f32)resource->width_08;

    resource = sprite_file_find_group((*(BattleResultsDrawNumberPanelScreen * *)&battle_results_state)->table_15F8, 7);
    resource->x_14 = (f32)(x + 0x47);
    resource->y_18 = (f32)(s32)y;
    sprite_group_draw_quads_state2_default(resource, 0, 0, 1, value, 0.0f, 1.0f, 1.0f);
    value += 0.05f * (f32)resource->width_08;

    saved = text_style_get_depth();
    text_colour_stack_push();
    text_style_set_depth(value);
    text_style_set_colour(0xFF160800);
    text_queue_number((s16)(x + 0x97), (s16)(y + 0x24), first, 0xC008);
    text_queue_number((s16)(x + 0x176), (s16)(y + 0x24), second, 0xC004);
    text_queue_number((s16)(x + 0x1AF), (s16)(y + 0x24), third, 0xC008);
    text_style_set_depth(value + 1.25f);

    if ((*(BattleResultsDrawNumberPanelScreen * *)&battle_results_state)->count_010 > 0 && (*(BattleResultsDrawNumberPanelScreen * *)&battle_results_state)->mode_004 > 2) {
        text_style_set_colour((*(BattleResultsDrawNumberPanelScreen * *)&battle_results_state)->highlight_558);
        text_queue_number((s16)(x + 0x96), (s16)(y + 0x23), first, 0xC008);
    }
    if ((*(BattleResultsDrawNumberPanelScreen * *)&battle_results_state)->mode_004 == 9 && (*(BattleResultsDrawNumberPanelScreen * *)&battle_results_state)->count_014 > 0 && (*(BattleResultsDrawNumberPanelScreen * *)&battle_results_state)->flag_008 != 0) {
        text_style_set_colour((*(BattleResultsDrawNumberPanelScreen * *)&battle_results_state)->highlight_558);
        text_queue_number((s16)(x + 0x175), (s16)(y + 0x23), second, 0xC004);
    }
    if ((*(BattleResultsDrawNumberPanelScreen * *)&battle_results_state)->mode_004 == 2) {
        text_style_set_colour((*(BattleResultsDrawNumberPanelScreen * *)&battle_results_state)->highlight_558);
        text_queue_number((s16)(x + 0x1AE), (s16)(y + 0x23), third, 0xC008);
    }
    text_colour_stack_pop(1);
    text_style_set_depth(saved);
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x800EA244: draw the battle results' parchment --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */

/*
 * battle_results_draw_parchment: draw the battle results' parchment.
 * Game: the backdrop of the results screen after a battle (experience, gold, level ups).
 * In: use_second_group: which of sprite groups 1 and 2 to draw (nonzero: 2). Reads the results
 *   screen (battle_results_state): its sprite resource at +0x15F8 and the fade speed at +0x4C.
 * Out: nothing.
 * Side effects: draws the resource's sprite groups 0 (the 64x64 paper tiles), 1 or 2
 *   (the compass, which fills a 4x4 hole in the tiles), 3, 4, 5 and 0x0B (borders,
 *   corners, side borders) through sprite_group_draw_quads_state2_default, each a depth step (lbl_803497AC per
 *   sprite) nearer. With --widescreen the paper (tiles and compass; a compass kept at
 *   its width would leave gaps at its sides) and the border rows stretch across the
 *   wide frame, and the side borders move to its sides (skies_widescreen_backdrop;
 *   port only, off by default).
 * Confirmed: the groups' quads from --widescreen runs' draw logs on the opening's
 *   results screen (frame 29300: group 0 is 54 tiles and nothing else; then a 256x256
 *   compass at x 192 to 448, 80x25 and 64x32 border pieces, 32x32 corners, 32x64 and
 *   40x480 side borders); docs/widescreen.md.
 */
extern void skies_widescreen_backdrop(int mode);

void battle_results_draw_parchment(int use_second_group_wide)
{ s16 use_second_group = (s16)use_second_group_wide; /* skies: narrowed on entry, as on PowerPC */
    SpriteGroup *resource;
    f32 value;
    f32 speed;

    value = -10000.0f;
    speed = *(f32 *)((*(u8 * *)&battle_results_state) + 0x4C);

    resource = (SpriteGroup *)sprite_file_find_group((*(u8 * *)&battle_results_state) + 0x15F8, 0);
    skies_widescreen_backdrop(1);
    ((void (*)(void *, void *, void *, void *, f32, f32, f32, f32))sprite_group_draw_quads_state2_default)(resource, 0, 0, 0, -10000.0f, 0.0f, speed, 1.0f);
    value += 0.05f * (f32)resource->count_08;

    if (use_second_group != 0) {
        resource = (SpriteGroup *)sprite_file_find_group((*(u8 * *)&battle_results_state) + 0x15F8, 2);
    } else {
        resource = (SpriteGroup *)sprite_file_find_group((*(u8 * *)&battle_results_state) + 0x15F8, 1);
    }
    ((void (*)(void *, void *, void *, void *, f32, f32, f32, f32))sprite_group_draw_quads_state2_default)(resource, 0, 0, 0, value, 0.0f, speed, 1.0f);
    skies_widescreen_backdrop(2);
    value += 0.05f * (f32)resource->count_08;

    resource = (SpriteGroup *)sprite_file_find_group((*(u8 * *)&battle_results_state) + 0x15F8, 3);
    ((void (*)(void *, void *, void *, void *, f32, f32, f32, f32))sprite_group_draw_quads_state2_default)(resource, 0, (void *)1, (void *)1,
                value, 0.0f, speed, 1.0f);
    value += 0.05f * (f32)resource->count_08;

    resource = (SpriteGroup *)sprite_file_find_group((*(u8 * *)&battle_results_state) + 0x15F8, 4);
    ((void (*)(void *, void *, void *, void *, f32, f32, f32, f32))sprite_group_draw_quads_state2_default)(resource, 0, 0, 0, value, 0.0f, speed, 1.0f);
    value += 0.05f * (f32)resource->count_08;

    resource = (SpriteGroup *)sprite_file_find_group((*(u8 * *)&battle_results_state) + 0x15F8, 5);
    ((void (*)(void *, void *, void *, void *, f32, f32, f32, f32))sprite_group_draw_quads_state2_default)(resource, 0, 0, (void *)1,
                value, 0.0f, speed, 1.0f);
    value += 0.05f * (f32)resource->count_08;

    resource = (SpriteGroup *)sprite_file_find_group((*(u8 * *)&battle_results_state) + 0x15F8, 0x0B);
    ((void (*)(void *, void *, void *, void *, f32, f32, f32, f32))sprite_group_draw_quads_state2_default)(resource, 0, 0, (void *)1,
                value, 0.0f, 1.0f, 1.0f);
    skies_widescreen_backdrop(0);
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x800EA4A8: step a colour fade record --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */

/*
 * colour_fade_record_step: step a colour fade record.
 *
 * Game: moves a packed ARGB colour from its start to its end over a duration, after a delay; flag
 *   8 jumps to the end, 0x10 repeats, 0x20 with it plays back and forth; flag 0x80 pauses and
 *   flag 2 marks it running. Used by every row of the results screen.
 * In: the 0x18-byte fade record.
 * Out: none.
 * Side effects: writes the record.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void colour_fade_record_step(ColourFadeRecordStepFade *fade)
{
    u32 start;
    u32 end;
    s16 duration;
    s16 counter;
    s32 sb, sg, sr, sa;
    s32 eb, eg, er, ea;
    f32 db, dg, dr, da;
    f32 fr, fg, fb, fa;
    u32 a, r, g, b;

    if (fade->flags_00 & 0x80) {
        return;
    }
    if (!(fade->flags_00 & 0x2)) {
        return;
    }
    if (fade->flags_00 & 0x8) {
        fade->current_08 = fade->end_0C;
        fade->duration_10 = 0;
        fade->flags_00 &= ~0x3A;
    } else if (fade->delay_16 == 0) {
        start = fade->start_04;
        end = fade->end_0C;
        sb = start & 0xFF;
        sg = (start >> 8) & 0xFF;
        sr = (start >> 16) & 0xFF;
        sa = start >> 24;
        eb = end & 0xFF;
        eg = (end >> 8) & 0xFF;
        er = (end >> 16) & 0xFF;
        ea = end >> 24;
        duration = fade->duration_10;
        counter = fade->counter_12;
        fb = (f32)sb;
        fg = (f32)sg;
        fr = (f32)sr;
        fa = (f32)sa;
        db = (fb - (f32)eb) / (f32)duration;
        dg = (fg - (f32)eg) / (f32)duration;
        dr = (fr - (f32)er) / (f32)duration;
        da = (fa - (f32)ea) / (f32)duration;
        if (duration - 1 >= counter) {
            a = (s32)(fa - da * (f32)fade->phase_14) & 0xFF;
            r = (s32)(fr - dr * (f32)fade->phase_14) & 0xFF;
            g = (s32)(fg - dg * (f32)fade->phase_14) & 0xFF;
            b = (s32)(fb - db * (f32)fade->phase_14) & 0xFF;
            if (duration >= counter && (fade->flags_00 & 0x20) && (fade->flags_00 & 0x8000)) {
                fade->phase_14--;
            } else {
                fade->phase_14++;
            }
            fade->current_08 = (a << 24) | (r << 16) | (g << 8) | b;
            fade->counter_12++;
        } else if (fade->flags_00 & 0x10) {
            if (fade->flags_00 & 0x20) {
                fade->flags_00 ^= 0x8000;
            } else {
                fade->current_08 = start;
                fade->phase_14 = 0;
            }
            fade->counter_12 = 0;
        } else {
            fade->current_08 = end;
            fade->duration_10 = 0;
            fade->flags_00 &= ~0x2;
        }
    } else {
        fade->delay_16--;
    }
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x800EA79C: play the results screen's queued sounds --- */

static inline u32 battle_results_sounds_step_play(s32 priority, int type)
{
    BattleResultsSoundsStepSound *sound;
    s16 k;

    sound = (*(BattleResultsSoundsStepSound * *)&battle_results_state);
    for (k = 0; k < 16; k++) {
        if (sound->recent_14F6[k].id_00 == type) {
            return 0;
        }
    }
    sound->recent_14F6[sound->count_14F4].id_00 = type;
    (*(BattleResultsSoundsStepSound * *)&battle_results_state)->count_14F4++;
    return sound_effect_play(priority, 1, (s8)type);
}

/*
 * battle_results_sounds_step: play the results screen's queued sounds.
 *
 * Game: ages a list of the 16 most recent sounds so the same one is not started twice within two
 *   frames, then for each of 16 requests counts its delay down and plays it once (flags 1, 2),
 *   repeating (4) or stops it (8).
 * In: the results screen block (battle_results_state).
 * Out: none.
 * Side effects: plays and stops sounds; writes the block.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void battle_results_sounds_step(void)
{
    s16 i;
    s16 played;
    s32 priority;
    BattleResultsSoundsStepRequest *request;

    (*(BattleResultsSoundsStepSound * *)&battle_results_state)->count_14F4 = 0;
    for (i = 0; i < 16; i++) {
        if ((*(BattleResultsSoundsStepSound * *)&battle_results_state)->recent_14F6[i].id_00 != -1) {
            if ((*(BattleResultsSoundsStepSound * *)&battle_results_state)->recent_14F6[i].age_02 >= 2) {
                (*(BattleResultsSoundsStepSound * *)&battle_results_state)->recent_14F6[i].id_00 = -1;
                (*(BattleResultsSoundsStepSound * *)&battle_results_state)->recent_14F6[i].age_02 = 0;
            } else {
                (*(BattleResultsSoundsStepSound * *)&battle_results_state)->recent_14F6[i].age_02++;
            }
        }
    }
    for (i = 0; i < 16; i++) {
        request = &(*(BattleResultsSoundsStepSound * *)&battle_results_state)->requests_1538[i];
        played = 0;
        if (request->type_04 >= 0) {
            if (request->delay_06 <= 0) {
                switch (request->type_04) {
                case 25:
                    priority = 1;
                    break;
                case 4:
                case 6:
                case 8:
                case 10:
                case 12:
                case 14:
                case 16:
                case 18:
                case 20:
                case 22:
                case 24:
                default:
                    priority = 8;
                    break;
                }
                if (request->flags_08 & 1) {
                    request->handle_00 = battle_results_sounds_step_play(priority, request->type_04);
                    played = 1;
                    request->flags_08 &= ~1;
                    request->type_04 = -1;
                }
                if (request->flags_08 & 2) {
                    request->handle_00 = battle_results_sounds_step_play(priority, request->type_04);
                    played = 1;
                    request->flags_08 &= ~2;
                }
                if (request->flags_08 & 4) {
                    request->handle_00 = battle_results_sounds_step_play(priority, request->type_04);
                    request->delay_06 = request->repeat_0A;
                }
                if (request->handle_00 == 0) {
                    request->type_04 = -1;
                    request->flags_08 = 0;
                    request->delay_06 = 0;
                    request->repeat_0A = 0;
                }
            } else {
                request->delay_06--;
            }
        }
        if (played == 0 && request->flags_08 == 8) {
            sound_request_stop_by_id((*(BattleResultsSoundsStepSound * *)&battle_results_state)->requests_1538[i].handle_00);
            request->flags_08 &= ~0xB;
            request->type_04 = -1;
        }
    }
}
