/*
 * party_hud: the party status panel and the HP/MP gauges..
 */

#include "guest.h"
#include "sprite.h"
#include "task.h"
#include "widescreen_pin.h" /* skies: --widescreen edge pins */
#include "battle_data.h"
#include "battle_party.h"
#include "magic_record.h"
#include "item_record.h"
#include "game_progress.h"
#include "vec3f.h"
#include "party_gauge_animator.h"
#include "battle_bar_art.h" /* skies: --battle-bar */
#include "language_text.h" /* skies: language */

typedef signed char s8;
typedef unsigned char u8;
typedef signed int s32;
typedef unsigned int u32;
typedef float f32;
typedef signed short s16;
typedef unsigned short u16;
typedef double f64;

typedef struct BattleStatusPanelTaskOwner {
    s8 *kinds_00;
} BattleStatusPanelTaskOwner;

typedef struct BattleStatusPanelTaskTask {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 state_19;
    u8 pad_1A[0x6];
    f32 depth_20;
    BattleStatusPanelTaskOwner *owner_24;
    void **handles_28;
} BattleStatusPanelTaskTask;

typedef struct SpritePart {
    u8 pad_00[4];
    f32 base_y;
    u8 pad_08[4];
    f32 y;
    u8 pad_10[4];
    u32 color_14;
} SpritePart;

typedef struct Resource {
    u32 field_00;
    GuestPtr part; /* SpritePart[] */
    u32 field_08;
    f32 field_0C;
    f32 field_10;
    f32 x;
    f32 y;
} Resource;

typedef Resource Sprite;

typedef struct StatusRecord {
    s16 field_00;
    s16 number_02;
    s16 current_04;
    s16 maximum_06;
    s16 current_08;
    s16 maximum_0A;
    s16 status_0C;
} StatusRecord;

typedef void (*Callback)(void);

typedef struct DigitResource {
    unsigned char fields_00[0x14];
    float x;
    float y;
} DigitResource;

typedef struct BattleMenuDisplayTaskConfig {
    s8 value_00;
    s8 type_01;
    u8 value_02;
    s8 index_03;
    u8 value_04[2];
    s8 mode_06;
    u8 flags_07;
} BattleMenuDisplayTaskConfig;

typedef struct BattleMenuDisplayTaskTask {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 state_19;
    u8 pad_1A[6];
    float value_20;
    BattleMenuDisplayTaskConfig **config_24;
    void **resources_28;
} BattleMenuDisplayTaskTask;

typedef struct BattleMenuDrawWindowAnim {
    u8 pad_00[0x14];
    u32 color_14;
} BattleMenuDrawWindowAnim;

typedef struct BattleMenuDrawWindowIcon {
    u8 pad_00[4];
    GuestPtr anim_04;
    u8 pad_08[0xC];
    f32 x_14;
    f32 y_18;
} BattleMenuDrawWindowIcon;

typedef struct BattleMenuDrawWindowRow {
    s8 state_00;
    s8 value_01;
    u8 pad_02[2];
    s16 id_04;
    u8 pad_06[2];
    GuestPtr text_08;
    GuestPtr help_0C;
} BattleMenuDrawWindowRow;

typedef struct BattleMenuDrawWindowPage {
    s8 count_00;
    s8 kind_01;
    s8 enabled_02;
    s8 cursor_03;
    u8 pad_04;
    s8 page_count_05;
    u8 pad_06[2];
    BattleMenuDrawWindowRow rows_08[1];
} BattleMenuDrawWindowPage;

typedef struct BattleMenuDrawWindowWork {
    BattleMenuDrawWindowPage *page_00;
} BattleMenuDrawWindowWork;

typedef struct BattleMenuDrawWindowTask {
    u8 pad_00[0x24];
    BattleMenuDrawWindowWork *work_24;
    BattleMenuDrawWindowIcon **icons_28;
} BattleMenuDrawWindowTask;

typedef struct BattleMenuDrawRowsRow {
    s8 state_00;
    s8 value_01;
    u8 pad_02[2];
    s16 id_04;
    u8 pad_06[2];
    GuestPtr text_08;
    u8 pad_0C[4];
} BattleMenuDrawRowsRow;

typedef struct BattleMenuDrawRowsPage {
    s8 count_00;
    s8 kind_01;
    u8 pad_02[6];
    BattleMenuDrawRowsRow rows_08[1];
} BattleMenuDrawRowsPage;

typedef struct BattleMenuDrawRowsWork {
    BattleMenuDrawRowsPage *page_00;
} BattleMenuDrawRowsWork;

typedef struct BattleMenuDrawRowsTask {
    u8 pad_00[0x24];
    BattleMenuDrawRowsWork *work_24;
} BattleMenuDrawRowsTask;

typedef struct BattleMenuDrawRowsAnim {
    u8 pad_00[0x14];
    s32 frame_14;
} BattleMenuDrawRowsAnim;

typedef f32 Mtx44[4][4];

typedef struct Text {
    u8 pad_00[4];
    GuestPtr style_04;
    u8 pad_08[0xC];
    f32 x_14;
    f32 y_18;
} Text;

typedef struct Menu {
    s8 *flags_00;
    s8 count_04;
    s8 selection_05;
    s8 event_06;
    s8 highlight_07;
    s8 mode_08;
    s8 arrows_09;
} Menu;

typedef struct Screen {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 phase_19;
    u8 pad_1A[6];
    f32 timer_20;
    Menu **menu_24;
    Text **texts_28;
} Screen;

typedef struct BattleWheelMenuHelpTextsRecord {
    s8 *flags_00;
    u8 count_04;
    s8 field_05;
    u8 pad_06[2];
    s8 field_08;
} BattleWheelMenuHelpTextsRecord;

typedef struct TitleTextStepText {
    u8 pad_00[0x14];
    f32 value_14;
    f32 value_18;
} TitleTextStepText;

typedef struct TitleTextStepEntry {
    s8 *flags_00;
    s8 count_04;
} TitleTextStepEntry;

typedef struct TitleTextStepMenu {
    TitleTextStepEntry *entry_00;
} TitleTextStepMenu;

typedef struct TitleTextStepScreen {
    u8 pad_00[0x24];
    TitleTextStepMenu *menu_24;
    TitleTextStepText **texts_28;
} TitleTextStepScreen;

typedef struct TitleTextRadialLayoutEntry {
    u8 pad_00[0x14];
    f32 x_14;
    f32 y_18;
} TitleTextRadialLayoutEntry;

typedef struct BattleGaugeHudTaskAnim {
    u8 pad_00[4];
    f32 base_04;
    u8 pad_08[4];
    f32 value_0C;
    u8 pad_10[4];
    u32 color_14;
} BattleGaugeHudTaskAnim;

typedef struct BattleGaugeHudTaskWork {
    BattleMenuDrawWindowIcon *items[21];
} BattleGaugeHudTaskWork;

typedef struct BattleGaugeHudTaskTask {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 state_19;
    u8 pad_1A[6];
    f32 value_20;
    BattleGaugeHudTaskWork *work_24;
} BattleGaugeHudTaskTask;

typedef struct BattleGaugeHudTaskMessage {
    u8 pad_00[0xB];
    char text_0B[1];
} BattleGaugeHudTaskMessage;

typedef struct BattleFrameCounterPhaseEntry {
    u8 pad_00[4];
    s16 kind_04;
    s16 index_06;
    u8 pad_08[2];
    s8 active_0A;
} BattleFrameCounterPhaseEntry;

typedef struct BattleGaugeAnimateValueState {
    s32 state;
    f32 field_04;
    f32 field_08;
    f32 field_0c;
    f32 field_10;
} BattleGaugeAnimateValueState;

typedef struct BattleGaugeRequestShutdownState {
    u8 pad0[0x19];
    u8 state;
} BattleGaugeRequestShutdownState;

typedef struct BattleStatusWindowTestMaskObj {
    char pad0[0x3C];
    u16 flags3C;
} BattleStatusWindowTestMaskObj;

typedef struct BattleSlotActivityModeObj {
    s32 flags;
    s32 active;
    char pad8[0x3C];
    s16 value44;
} BattleSlotActivityModeObj;

typedef struct BattleStatusWindowSetPendingStepObj {
    s32 flags;
    char pad4[0xE];
    s16 state;
    s32 value14;
    char pad18[0x1D6];
    s16 mode1EE;
} BattleStatusWindowSetPendingStepObj;

typedef struct BattleStatusWindowClearOrLatchMaskObj {
    s32 flags;
    char pad4[0xE];
    s16 state;
    char pad14[0x28];
    u16 flags3C;
    char pad3E[2];
    u16 flags40;
    char pad42[0x2A];
    s16 value6C;
} BattleStatusWindowClearOrLatchMaskObj;

typedef struct BattleStatusWindowSettersObj {
    s32 flags;
    s32 active;
    char pad8[0xA];
    s16 state;
    char pad14[0xC];
    float value20;
    char pad24[4];
    s32 value28;
    char pad2C[0x10];
    u16 flags3C;
    u16 flags3E;
    char pad40[4];
    s16 mode44;
    s16 value46;
    s16 value48;
    char pad4A[0x24];
    s16 value6E;
    char pad70[0x184];
    void *owner;
} BattleStatusWindowSettersObj;

typedef struct BattleStatusWindowSetActivityOwner {
    char pad0[0x19];
    char active19;
} BattleStatusWindowSetActivityOwner;

typedef struct BattleStatusWindowCreateOrResetSlot {
    char pad0[4];
    s16 index;
    char pad6[0x1E];
} BattleStatusWindowCreateOrResetSlot;

typedef struct BattleStatusWindowCreateOrResetObj {
    s32 flags;
    s32 active;
    s32 value8;
    float valueC;
    s16 index;
    s16 value12;
    char pad14[4];
    s32 value18;
    s32 value1C;
    float value20;
    char pad24[4];
    s32 value28;
    s32 value2C;
    char pad30[0x1A];
    s16 value4A;
    char pad4C[0x1C];
    float value68;
    char pad6C[2];
    s16 value6E;
    s16 other_count;
    s16 value72;
    GuestPtr value74;
    char pad78[0x38];
    BattleStatusWindowCreateOrResetSlot slots[9];
    void *owner;
    s16 kind;
    char pad1FA[0xA];
} BattleStatusWindowCreateOrResetObj;

typedef struct BattleStatusWindowCreateOrResetOwner {
    char pad0[0x19];
    u8 active19;
    char pad1A[0xA];
    BattleStatusWindowCreateOrResetObj *obj;
} BattleStatusWindowCreateOrResetOwner;

_Static_assert(sizeof(Resource) == 0x1C, "a sprite group is 0x1C retail bytes (sprite.h)");
_Static_assert(__builtin_offsetof(BattleMenuDisplayTaskTask, config_24) == 0x28, "task slot 0 at host +0x28 (task.h)");
_Static_assert(__builtin_offsetof(BattleMenuDisplayTaskTask, resources_28) == 0x30, "task slot 1 at host +0x30 (task.h)");
_Static_assert(sizeof(BattleMenuDrawWindowIcon) == 0x1C, "a sprite group is 0x1C retail bytes (sprite.h)");
_Static_assert(__builtin_offsetof(BattleMenuDrawWindowIcon, anim_04) == 0x04, "entries word at retail +0x04");
_Static_assert(sizeof(BattleMenuDrawWindowRow) == 0x10, "a menu entry is 0x10 retail bytes");
_Static_assert(__builtin_offsetof(BattleMenuDrawWindowRow, text_08) == 0x08, "entry record at retail +0x08");
_Static_assert(__builtin_offsetof(BattleMenuDrawWindowRow, help_0C) == 0x0C, "entry text at retail +0x0C");
_Static_assert(sizeof(BattleMenuDrawRowsRow) == 0x10, "a menu entry is 0x10 retail bytes");
_Static_assert(__builtin_offsetof(BattleMenuDrawRowsRow, text_08) == 0x08, "entry record/text at retail +0x08");
_Static_assert(sizeof(Text) == 0x1C, "a sprite group is 0x1C retail bytes (sprite.h)");
_Static_assert(__builtin_offsetof(Text, style_04) == 0x04, "entries word at retail +0x04");
_Static_assert(__builtin_offsetof(BattleWheelMenuHelpTextsRecord, field_05) == 0x09, "selection at host +0x09, as battle_command_menu_task and battle_wheel_menu_task put it");
_Static_assert(__builtin_offsetof(BattleWheelMenuHelpTextsRecord, field_08) == 0x0C, "mode at host +0x0C, as battle_command_menu_task and battle_wheel_menu_task put it");
_Static_assert(__builtin_offsetof(BattleStatusWindowSettersObj, owner) == 0x1F8, "battle_status_window_create_or_reset's host owner");
_Static_assert(__builtin_offsetof(BattleStatusWindowCreateOrResetObj, slots) == 0xB0, "the slots keep retail +0xB0");
_Static_assert(__builtin_offsetof(BattleStatusWindowCreateOrResetObj, owner) == 0x1F8, "the owner is where battle_name_label_place and battle_status_window_setters read it");
_Static_assert(__builtin_offsetof(BattleStatusWindowCreateOrResetObj, kind) == 0x200, "the kind follows the host owner");
_Static_assert(__builtin_offsetof(BattleStatusWindowCreateOrResetOwner, obj) == __builtin_offsetof(SkiesTask, slots),
               "the window is slot 0 of the host task header");

extern f32 battle_wheel_angles[7];
extern f32 battle_title_text_layout[];
extern PartyGaugeAnimator party_gauge_animator;
extern BattleStatusWindowTestMaskObj *battle_status_windows[];
extern s16 battle_slot_characters[];
extern u8 *battle_members[];
extern void *portrait_model_file;
extern s8 battle_menu_resource_count;
extern s32 ring_status_panel_view;
extern s32 battle_status_panel_count;
extern f32 battle_menu_icon_brightness;
extern s32 battle_menu_window_frames;
extern s32 battle_menu_tab_column;
extern s32 battle_menu_row_count;
extern s32 battle_menu_loop_index;
extern char *battle_menu_text;
extern s32 lbl_80346AEC;
extern s32 battle_menu_help_shown;
extern float battle_menu_highlight_blink;
extern s8 battle_menu_highlight_blink_direction;
extern s8 battle_menu_scroll_direction;
extern u16 battle_menu_help_y;
extern u16 battle_menu_help_x;
extern u16 battle_menu_tab_highlight_y;
extern u16 battle_menu_tab_highlight_x;
extern u16 battle_menu_tab_frame_y;
extern u16 battle_menu_tab_frame_x;
extern u16 battle_menu_count_y;
extern u16 battle_menu_count_x;
extern u16 battle_menu_row_text_y;
extern u16 battle_menu_row_text_x;
extern u16 battle_menu_cursor_y;
extern u16 battle_menu_cursor_x;
extern s8 battle_wheel_menu_mode;
extern f32 battle_wheel_label_fade_in;
extern f32 battle_wheel_label_fade;
extern f32 battle_wheel_tilt;
extern f32 battle_wheel_help_fade_in;
extern f32 battle_wheel_help_fade;
extern f32 battle_wheel_blink;
extern f32 battle_wheel_angle;
extern s32 battle_wheel_label_flash;
extern s32 battle_wheel_blink_direction;
extern s32 battle_wheel_rebuild_step;
extern s32 battle_wheel_turn_frames;
extern s32 battle_wheel_turn_direction;
extern f32 battle_wheel_tilt_turn;
extern Screen *battle_wheel_screen;
extern s32 battle_wheel_turn_from;
extern s32 battle_title_text_frames;
extern f32 battle_title_text_fade;
extern f32 battle_gauge_blink;
extern f32 battle_gauge_dial_angle;
extern s32 battle_gauge_redraw;
extern s32 battle_gauge_blink_direction;
extern s32 battle_gauge_last_member;
extern s32 battle_gauge_dial_turn;
extern s32 battle_gauge_kind;
extern s32 battle_gauge_mode;
extern s32 battle_frame_counter;
extern f32 battle_gauge_shown_value;
extern f32 battle_gauge_value_step;
extern f32 battle_gauge_target_value;
extern f32 battle_gauge_value_difference;
extern s32 battle_gauge_stepping;
extern s32 battle_gauge_wait_frames;
extern s32 battle_gauge_animating;
extern s32 battle_wheel_title_done;
extern s32 battle_wheel_title_state;
extern unsigned char *battle_menu_display_task_ptr;
extern unsigned char *battle_wheel_menu_task_ptr;
extern void *party_gauge_hud_task;
extern s32 battle_party_left_to_act;
extern s32 battle_selected_slot;
extern s32 current_battle_phase;
extern BattleParty *party_spirit;
extern void *battle_debug_root;
extern void* task_layer4;
extern void *battle_menu_sprites;
extern void *party_window_sprites;

extern void battle_portrait_request_shutdown(void);
extern void battle_portrait_create_task(void *owner);
extern void *battle_member_find_secondary_texture(s8 index, s16 *result_out);
extern float battle_character_height_above_position(u8 index, float *position);
extern void battle_status_window_task(void *);
extern void arena_allocate_filled(void *out, s32 size, s32 value_wide);
extern s32 battle_selected_command_state(void);
extern int battle_party_panel_drawing(void); /* skies: --live-battles hud (battle_access.c) */
extern int skies_live_battle_gauge_phase(int phase); /* skies: --live-battles hud (src/features/live_battle) */
/* skies: --battle-buttons (src/features/controls/battle_buttons.c) */
extern int skies_battle_buttons(void);
extern void skies_battle_buttons_spin(int steps);
extern int skies_battle_buttons_spin_frame(void);
extern void skies_battle_buttons_wheel(const float *x, const float *y, const signed char *ready, int selection, float shift);
extern BattleGaugeHudTaskMessage *battle_log_message_step(void);
extern void sprite_arena_release(void *handle);
extern void *sprite_copy_draw_context_head(void *resource);
extern void sprite_group_emit_party_window(void *sprite, u32 state_flags, u32 state_mode, f32 display_value, f32 value1, f32 value2, f32 value3);
extern void sprite_group_emit_battle_menu(void *icon, u32 state_flags, u32 state_mode, f32 value0, f32 value1, f32 value2, f32 value3);
extern void sprite_group_emit_party_window_scaled(void *sprite, f32 scale_x, f32 scale_y, f32 depth, f32 bright);
extern void sprite_fill_box(void *record, int colour, float depth, float x, float y, float width, float height);
extern f32 sprite_draw_flat_shape(void *record);
extern void packed_colour_scale_bytes(u32 packed_color, u8 *color, f32 x, f32 y);
extern void *sprite_file_find_group(void *pool, s32 index);
extern void *arena_allocate_tracked(u32 size);
extern void text_queue_number(s32 x, s32 y, s32 value, s32 format);
extern void *text_queue_at_position(s32 x, s32 y, const char *text);
extern void *text_add_debug_line(s16 x, s16 y, const char *format, ...);
extern void text_style_set_depth(f32 value);
extern f32 text_style_get_depth(void);
extern void text_style_set_colour(u32 color);
extern void text_colour_stack_pop(s32 mode);
extern void text_colour_stack_push(void);
extern u8 *sound_effect_play(s32 priority, int index, int variant);
extern SkiesTask* task_set_task(void* parent, void (*callback)(void*));
extern void render_matrix_transform_point(Mtx44 matrix, Vec3f *input, Vec3f *output);
extern void render_matrix_rotate_about_axis(Mtx44 matrix, Vec3f *axis, s32 angle);
extern void render_matrix_set_identity(Mtx44 matrix);
extern void *memset(void *, int, unsigned int);

void battle_status_panel_task(BattleStatusPanelTaskTask *task);
void battle_status_draw_member_row(u8 *records, Sprite **sprites, int row_wide, int column_wide);
void battle_menu_display_request_release(void);
void battle_menu_display_create_task(void *value);
void battle_hud_draw_number4(int value_wide, float x, float y);
void *battle_hud_digit_resource(int value);
void battle_menu_display_task(BattleMenuDisplayTaskTask *task);
void battle_menu_draw_window(BattleMenuDrawWindowTask *task);
void battle_menu_draw_rows(BattleMenuDrawRowsTask *task);
void battle_element_icon_colour(SpriteGroup *owner);
void battle_wheel_menu_request_release(void);
void battle_wheel_menu_create_task(void* menu);
void battle_wheel_menu_task(Screen *screen);
void battle_wheel_menu_help_texts(SkiesTask *state, void **out0, void **out2, void **out1, int selector);
s32 title_text_step(TitleTextStepScreen *screen, s32 *state);
void title_text_rebuild_for_mode(TitleTextStepText **texts, s32 count, s32 mode);
void title_text_radial_layout(TitleTextRadialLayoutEntry **entries, s32 count, f32 *angles);
void battle_gauge_hud_task(BattleGaugeHudTaskTask *task);
s32 battle_frame_counter_phase(void);
void battle_gauge_step_animator(void);
void battle_gauge_request_snap(void);
f32 battle_gauge_animate_value(BattleGaugeAnimateValueState *animator);
void battle_gauge_request_shutdown(void);
void battle_gauge_create_tasks(void);
int battle_status_window_test_mask(int index_wide, int mask_wide);
s16 battle_slot_activity_mode(int index_wide);
void battle_status_window_set_pending_step(int index_wide, s32 value);
void battle_status_window_clear_or_latch_mask(int index_wide, int mask_wide, s32 mode);
void battle_status_window_setters(int index_wide, int mask_wide);
void battle_status_window_set_activity(int index_wide, int mode_wide, s32 value1, s32 value2);
void battle_status_window_set_state(int index_wide, int state_wide);
void battle_status_window_clear_all_activity(void);
void battle_status_window_clear_activity(int index_wide);
void battle_status_window_mark_active(int index_wide);
s32 battle_status_window_exists(int index_wide);
void battle_status_window_create_or_reset(int index_wide);

/* --- 0x80022F74: party status panel task --- */

/*
 * Departure from the decomp: its sprite table
 * is an array of host pointers (sprite_copy_draw_context_head results) private to this task and
 * battle_status_draw_member_row, so it is allocated at 28 host pointers per member instead of retail's
 * 0x70 bytes (28 words), which the host table overran.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009 (task header).
 *
 * Counts the party members in game_progress+0x328 (up to four, ending at -1), copies 28
 * sprite groups of party_window_sprites per member (the frame, the member's portrait and name,
 * the gauges and the 11 status icons); each frame, unless battle_party_left_to_act is set, draws
 * the selected member's row (kind 0) or every member's (battle_status_draw_member_row); on close frees
 * the copies.
 * Port: while --live-battles with SKIES_LIVE=hud keeps its own boxes up
 * (battle_party_panel_drawing), state 1 records the view (ring_status_panel_view) and draws nothing,
 * so the ring's box and the kept boxes never overlap (docs/live-battles.md, "Keeping the
 * HUD up"; confirmed on the session 35 deck battle, 2026-12-07).
 */

void battle_status_panel_task(BattleStatusPanelTaskTask *task) {
    s8 *kinds;
    s32 count;
    s32 i;
    s32 kind;
    s32 selected;
    void *portrait;
    void *name;

    kinds = task->owner_24->kinds_00;
    switch (task->state_19) {
    case 0:
    case 0xFE:
        for (i = 0, kind = 0; kind != -1 && i < 4; i++) {
            kind = (s8)((u8 *)&game_progress)[0x328 + i];
        }
        count = i;
        if (kind == -1) {
            count = i - 1;
        }
        battle_status_panel_count = count;
        task->handles_28 = arena_allocate_tracked(count * 28 * sizeof(*task->handles_28));
        for (i = 0; i < battle_status_panel_count; i++) {
            task->handles_28[i * 28] = sprite_copy_draw_context_head(sprite_file_find_group(party_window_sprites, 0));
            switch ((s8)((u8 *)&game_progress)[0x328 + i]) {
            case 0:
                portrait = sprite_file_find_group(party_window_sprites, 0x22);
                name = sprite_file_find_group(party_window_sprites, 1);
                break;
            case 1:
                portrait = sprite_file_find_group(party_window_sprites, 0x23);
                name = sprite_file_find_group(party_window_sprites, 2);
                break;
            case 2:
                portrait = sprite_file_find_group(party_window_sprites, 0x24);
                name = sprite_file_find_group(party_window_sprites, 3);
                break;
            case 3:
                portrait = sprite_file_find_group(party_window_sprites, 0x25);
                name = sprite_file_find_group(party_window_sprites, 4);
                break;
            case 4:
                portrait = sprite_file_find_group(party_window_sprites, 0x26);
                name = sprite_file_find_group(party_window_sprites, 5);
                break;
            case 5:
                portrait = sprite_file_find_group(party_window_sprites, 0x27);
                name = sprite_file_find_group(party_window_sprites, 6);
                break;
            case -1:
            case 6:
                portrait = sprite_file_find_group(party_window_sprites, 0x22);
                name = sprite_file_find_group(party_window_sprites, 1);
                break;
            }
            task->handles_28[i * 28 + 1] = sprite_copy_draw_context_head(portrait);
            task->handles_28[i * 28 + 2] = sprite_copy_draw_context_head(name);
            task->handles_28[i * 28 + 3] = sprite_copy_draw_context_head(sprite_file_find_group(party_window_sprites, 0x14));
            task->handles_28[i * 28 + 4] = sprite_copy_draw_context_head(sprite_file_find_group(party_window_sprites, 0x12));
            task->handles_28[i * 28 + 5] = sprite_copy_draw_context_head(sprite_file_find_group(party_window_sprites, 0x13));
            task->handles_28[i * 28 + 6] = sprite_copy_draw_context_head(sprite_file_find_group(party_window_sprites, 0x1F));
            task->handles_28[i * 28 + 7] = sprite_copy_draw_context_head(sprite_file_find_group(party_window_sprites, 7));
            task->handles_28[i * 28 + 8] = sprite_copy_draw_context_head(sprite_file_find_group(party_window_sprites, 8));
            task->handles_28[i * 28 + 9] = sprite_copy_draw_context_head(sprite_file_find_group(party_window_sprites, 9));
            task->handles_28[i * 28 + 10] = sprite_copy_draw_context_head(sprite_file_find_group(party_window_sprites, 10));
            task->handles_28[i * 28 + 11] = sprite_copy_draw_context_head(sprite_file_find_group(party_window_sprites, 11));
            task->handles_28[i * 28 + 12] = sprite_copy_draw_context_head(sprite_file_find_group(party_window_sprites, 12));
            task->handles_28[i * 28 + 13] = sprite_copy_draw_context_head(sprite_file_find_group(party_window_sprites, 13));
            task->handles_28[i * 28 + 14] = sprite_copy_draw_context_head(sprite_file_find_group(party_window_sprites, 14));
            task->handles_28[i * 28 + 15] = sprite_copy_draw_context_head(sprite_file_find_group(party_window_sprites, 15));
            task->handles_28[i * 28 + 16] = sprite_copy_draw_context_head(sprite_file_find_group(party_window_sprites, 16));
            task->handles_28[i * 28 + 17] = sprite_copy_draw_context_head(sprite_file_find_group(party_window_sprites, 0x15));
            task->handles_28[i * 28 + 18] = sprite_copy_draw_context_head(sprite_file_find_group(party_window_sprites, 0x16));
            task->handles_28[i * 28 + 19] = sprite_copy_draw_context_head(sprite_file_find_group(party_window_sprites, 0x17));
            task->handles_28[i * 28 + 20] = sprite_copy_draw_context_head(sprite_file_find_group(party_window_sprites, 0x18));
            task->handles_28[i * 28 + 21] = sprite_copy_draw_context_head(sprite_file_find_group(party_window_sprites, 0x19));
            task->handles_28[i * 28 + 22] = sprite_copy_draw_context_head(sprite_file_find_group(party_window_sprites, 0x1A));
            task->handles_28[i * 28 + 23] = sprite_copy_draw_context_head(sprite_file_find_group(party_window_sprites, 0x1B));
            task->handles_28[i * 28 + 24] = sprite_copy_draw_context_head(sprite_file_find_group(party_window_sprites, 0x1C));
            task->handles_28[i * 28 + 25] = sprite_copy_draw_context_head(sprite_file_find_group(party_window_sprites, 0x1D));
            task->handles_28[i * 28 + 26] = sprite_copy_draw_context_head(sprite_file_find_group(party_window_sprites, 0x1E));
            task->handles_28[i * 28 + 27] = sprite_copy_draw_context_head(sprite_file_find_group(party_window_sprites, 0x20));
        }
        ring_status_panel_view = 0;
        task->depth_20 = -1.3f;
        task->state_19 = 1;
        break;
    case 1:
        if (battle_party_left_to_act != 0) {
            break;
        }
        kind = kinds[0];
        selected = battle_selected_slot;
        ring_status_panel_view = kind;
        if (skies_battle_bar_active()) {
            break; /* skies: --battle-bar has everyone's box along the bottom (port only) */
        }
        if (battle_party_panel_drawing()) {
            /* skies: SKIES_LIVE=hud draws the boxes itself through a live battle (port only). */
            break;
        }
        if (kind == 0) {
            ((void (*)(s8 *, void **, s8, s8))battle_status_draw_member_row)(kinds, task->handles_28, (s8)selected, 0);
            break;
        }
        for (i = 0; i < battle_status_panel_count; i++) {
            ((void (*)(s8 *, void **, s8, s8))battle_status_draw_member_row)(kinds, task->handles_28, i, i);
        }
        break;
    case 2:
        for (i = 0; i < battle_status_panel_count * 28; i++) {
            sprite_arena_release(task->handles_28[i]);
            task->handles_28[i] = 0;
        }
        task->state_19 = 0xFF;
        break;
    case 0xFF:
        task->flags_18 |= 0x40;
        break;
    }
}

/* --- 0x8002356C: draw a party member's status row --- */

#define PART(resource) ((SpritePart *)HOST((resource)->part))

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Departure from the decomp: the
 * sprite groups keep their retail layout (sprite.h): sprite_file_index_from_aram makes a group's
 * entries word (+0x04) a guest address, read through HOST(), and the origin stays at
 * +0x14/+0x18 (the decomp's view put the pointer in 8 bytes and the origin at
 * +0x1C/+0x20).
 * Port rule: preserve retail ABI and data assumptions; "battle_status_draw_member_row party status
 * row views"; Decision 0008.
 *
 * Draws the row's seven frame sprites (sprites[row * 28 ..], shifted by the column),
 * the member's number, HP and MP values; sets the gauge group 0x21 of party_window_sprites to
 * the HP ratio (its first entry's +0x0C from +0x04) and colour (packed_colour_scale_bytes, then a
 * yellow-to-red or green ramp) and draws it; colours the name group 0x28 by the byte
 * at row+14; and draws up to 11 status icons in a 4-wide grid from the row's flags.
 * Each temporary offset is undone after the draw.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

/* Party status panel renderer. The record views below all address the same
 * retail 14-byte row; ordinary inline accessors preserve its two stat groups. */

static inline StatusRecord *get_record(u8 *records, s32 offset) {
    return (StatusRecord *)(records + offset);
}

static inline s32 get_column_offset(int column_wide) {
    s8 column = (s8)column_wide; /* skies: narrowed on entry, as on PowerPC */
    return column * 150;
}

/*
 * battle_status_draw_member_row: draw a party member's status box.
 * Game: the status box of the member whose turn it is in a field battle, at the left
 *   under the spirit gauge: name, level, HP and MP, status icons.
 * In: records (the party's 14-byte status rows), sprites, row, column.
 * Out: nothing.
 * Side effects: draws the box as above. With --widescreen it is drawn at the wide
 *   frame's left side (skies_widescreen_pin; port only, off by default).
 * Confirmed: the opening replay's first battle (frames 9049-9440) at 4:3, 16:9 and
 *   21:9; docs/widescreen.md "Edge pinning".
 */
void battle_status_draw_member_row(u8 *records, Sprite **sprites, int row_wide, int column_wide) {
    const int skies_pin = skies_widescreen_pin(SKIES_PIN_LEFT); /* skies: --widescreen edge pin */
    s8 row = (s8)row_wide; s8 column = (s8)column_wide; /* skies: narrowed on entry, as on PowerPC */
    Sprite **entry;
    s32 limit;
    s32 row_base = row * 28;
    StatusRecord *ratio_record;
    s32 column_offset = get_column_offset(column);
    s32 i;
    s32 enabled_index;
    s32 y_offset;
    s32 x_offset;
    u8 color[4];
    StatusRecord *record;
    Sprite *sprite;
    Resource *resource;
    f32 display_value;
    f32 amount;

    entry = sprites + row_base;
    limit = row_base + 7;
    for (i = row_base; i < limit; i++) {
        sprite = *entry;
        sprite->x += (f32)column_offset;
        sprite_group_emit_party_window(sprite, 0, 0,
                    -1.3f + 0.0001f * (f32)(i - row_base),
                    0.0f, 1.0f, 1.0f);
        sprite->x -= (f32)column_offset;
        entry++;
    }

    /* The sprite-row index is dead; the next phase uses the record byte offset. */
    row_base = row * 14;
    record = (StatusRecord *)(records + row_base);
    ((void (*)(s16, f32, f32))battle_hud_draw_number4)(record->number_02,
                56.0f + (f32)column_offset, 153.0f);

    /* Retail re-derives this address after the number draw (0x800236A0). */
    record = (StatusRecord *)(records + row_base);
    display_value = 143.0f + (f32)column_offset;
    ((void (*)(s16, f32, f32))battle_hud_draw_number4)(record->maximum_06, display_value, 172.0f);
    ((void (*)(s16, f32, f32))battle_hud_draw_number4)(-1, 96.0f + (f32)column_offset, 172.0f);
    ratio_record = (StatusRecord *)(records + row_base);
    ((void (*)(s16, f32, f32))battle_hud_draw_number4)(ratio_record->current_04, 85.0f + (f32)column_offset,
                172.0f);
    ((void (*)(s16, f32, f32))battle_hud_draw_number4)(get_record(records, row_base)->maximum_0A, display_value,
                153.0f);
    ((void (*)(s16, f32, f32))battle_hud_draw_number4)(-1, 122.0f + (f32)column_offset, 153.0f);
    ((void (*)(s16, f32, f32))battle_hud_draw_number4)(get_record(records, row_base)->current_08,
                111.0f + (f32)column_offset, 153.0f);
    display_value = (f32)ratio_record->current_04 / (f32)record->maximum_06;
    resource = sprite_file_find_group(party_window_sprites, 0x21);
    PART(resource)->y =
        PART(resource)->base_y + 80.0f * display_value;
    packed_colour_scale_bytes(PART(resource)->color_14, color, 1.0f,
                1.0f);

    if (display_value > 0.5f) {
        color[0] = 250;
        color[1] = (s32)(376.0f * (amount = 1.0f - display_value)) + 32;
        color[2] = 250 - (s32)(100.0f * amount);
        color[3] = 32;
    } else {
        color[0] = 250;
        color[1] = (s32)(30.0f *
                         (amount = 1.0f - 2.0f * display_value)) + 220;
        color[2] = 200 - (s32)(168.0f * amount);
        color[3] = 32;
    }

    PART(resource)->color_14 =
        ((u32)color[0] << 24) + ((u32)color[1] << 16) +
        ((u32)color[2] << 8) + color[3];
    resource->x += (f32)column_offset;
    display_value = -1.2f + 0.01f * (f32)row;
    sprite_group_emit_party_window(resource, 0, 1, display_value,
                0.0f, 1.0f, 1.0f);
    resource->x -= (f32)column_offset;

    resource = sprite_file_find_group(party_window_sprites, 0x28);
    switch ((s8)records[row_base + 14]) {
    case 0:
        PART(resource)->color_14 = 0xFF20FF0A;
        break;
    case 1:
        PART(resource)->color_14 = 0xFFFF4020;
        break;
    case 2:
        PART(resource)->color_14 = 0xFFC800FF;
        break;
    case 3:
        PART(resource)->color_14 = 0xFF0096FF;
        break;
    case 4:
        PART(resource)->color_14 = 0xFFFFC800;
        break;
    case 5:
        PART(resource)->color_14 = 0xFFDCDCDC;
        break;
    default:
        PART(resource)->color_14 = 0xFFDCDCDC;
        break;
    }
    resource->x += (f32)column_offset;
    sprite_group_emit_party_window(resource, 0, 0, display_value, 0.0f,
                1.0f, 1.0f);
    resource->x -= (f32)column_offset;

    for (i = 0, enabled_index = 0; i < 11; i++) {
        s16 flags = ((StatusRecord *)(records + row_base))->status_0C;
        if (flags & (1 << i)) {
            switch (i) {
            case 0: resource = sprite_file_find_group(party_window_sprites, 0x15); break;
            case 1: resource = sprite_file_find_group(party_window_sprites, 0x16); break;
            case 2: resource = sprite_file_find_group(party_window_sprites, 0x1A); break;
            case 3: resource = sprite_file_find_group(party_window_sprites, 0x18); break;
            case 4: resource = sprite_file_find_group(party_window_sprites, 0x19); break;
            case 5: resource = sprite_file_find_group(party_window_sprites, 0x1B); break;
            case 6: resource = sprite_file_find_group(party_window_sprites, 0x17); break;
            case 7: resource = sprite_file_find_group(party_window_sprites, 0x1E); break;
            case 8: resource = sprite_file_find_group(party_window_sprites, 0x20); break;
            case 9: resource = sprite_file_find_group(party_window_sprites, 0x1C); break;
            case 10: resource = sprite_file_find_group(party_window_sprites, 0x1D); break;
            }

            {
                s32 cell_x = (enabled_index % 4) * 30;
                x_offset = cell_x + column_offset;
            }
            resource->x += (f32)x_offset;
            y_offset = (enabled_index / 4) * 26;
            resource->y += (f32)y_offset;
            sprite_group_emit_party_window(resource, 0, 0, -1.2998999f,
                        0.0f, 1.0f, 1.0f);
            resource->x -= (f32)x_offset;
            resource->y -= (f32)y_offset;
            enabled_index++;
        }
    }
    skies_widescreen_pin(skies_pin);
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x80023D04: requests release (state 2) of the category-selection resource task battle_menu_display_task --- */

/* Requests release (state 2) of the category-selection resource task
   battle_menu_display_task. */
void battle_menu_display_request_release(void) {
    /* +0x19: task state */
    battle_menu_display_task_ptr[0x19] = 2;
}

/* --- 0x80023D14: create the battle menu display task --- */

/*
 * Departure from the decomp: the
 * one-word payload holds the menu data pointer the callers pass (battle_menu_task_choose_category_entry,
 * battle_skill_category_menu_task, battle_skill_menu_task, battle_special_menu_task declare the parameter `void *` / `State *`;
 * the display units battle_menu_display_task, battle_menu_draw_window and battle_menu_draw_rows read it as a pointer).
 * The decomp takes it as an int and stores it in a 4-byte block, which cuts a host
 * pointer, so the parameter is a pointer and the block is sizeof(void *). Signature
 * change: `void battle_menu_display_create_task(void *value)`; every caller already passes a pointer.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009 (task header).
 *
 * Creates the menu display task (battle_menu_display_task) under task_layer4 in battle_menu_display_task_ptr with
 * a one-pointer payload at slot 0 holding `value`.
 */

/* Creates the category-selection resource task (battle_menu_display_task) under
   task_layer4 with a one-word payload at +0x24 holding `value` (callers
   pass a configuration pointer). */
void battle_menu_display_create_task(void *value) {
    (*(SkiesTask* *)&battle_menu_display_task_ptr) = ((SkiesTask* (*)(void *, Callback))task_set_task)(task_layer4, battle_menu_display_task);
    TASK_SLOT0(*(SkiesTask* *)&battle_menu_display_task_ptr) = arena_allocate_tracked(sizeof(void *));
    *((void **)TASK_SLOT0(*(SkiesTask* *)&battle_menu_display_task_ptr)) = value;
}

/* --- 0x80023D6C: draw up to four digits of a value --- */

/*
 * battle_hud_draw_number4: draw up to four digits of a value.
 *
 * Game: splits thousands, hundreds, tens and ones and draws them without leading zeros, with the
 *   digit resources of battle_hud_digit_resource.
 * In: as the decompiled source.
 * Out: none.
 * Side effects: draws.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void battle_hud_draw_number4(int value_wide, float x, float y) { s16 value = (s16)value_wide; /* skies: narrowed on entry, as on PowerPC */
    s16 thousands = value / 1000 % 10;
    s16 hundreds = value / 100 % 10;
    s16 tens = value / 10 % 10;
    s16 ones = value % 10;
    int leading = 1;
    DigitResource *resource;
    if (thousands > 0) {
        leading = 0;
        resource = battle_hud_digit_resource(thousands);
        resource->x = -36.0f + x;
        resource->y = y;
        sprite_group_emit_party_window(resource, 0, 0, -1.1999f, 0.0f,
                      1.0f, 1.0f);
    }
    if (hundreds > 0) {
        leading = 0;
        resource = battle_hud_digit_resource(hundreds);
        resource->x = -24.0f + x;
        resource->y = y;
        sprite_group_emit_party_window(resource, 0, 0, -1.1999f, 0.0f,
                      1.0f, 1.0f);
    } else if (leading != 1) {
        resource = battle_hud_digit_resource(hundreds);
        resource->x = -24.0f + x;
        resource->y = y;
        sprite_group_emit_party_window(resource, 0, 0, -1.1999f, 0.0f,
                      1.0f, 1.0f);
    }
    if (tens > 0) {
        resource = battle_hud_digit_resource(tens);
        resource->x = -12.0f + x;
        resource->y = y;
        sprite_group_emit_party_window(resource, 0, 0, -1.1999f, 0.0f,
                      1.0f, 1.0f);
    } else if (leading != 1) {
        resource = battle_hud_digit_resource(tens);
        resource->x = -12.0f + x;
        resource->y = y;
        sprite_group_emit_party_window(resource, 0, 0, -1.1999f, 0.0f,
                      1.0f, 1.0f);
    }
        resource = battle_hud_digit_resource(ones);
        resource->x = x;
        resource->y = y;
        sprite_group_emit_party_window(resource, 0, 0, -1.1999f, 0.0f,
                      1.0f, 1.0f);
}

/* --- 0x80023FEC: pick the HUD resource for a digit selector --- */

/*
 * battle_hud_digit_resource: pick the HUD resource for a digit selector.
 *
 * Game: dispatches the signed selector to one of the indexed resources of party_window_sprites.
 * In: the selector (16-bit).
 * Out: as the decompiled source.
 * Side effects: none.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void *battle_hud_digit_resource(int value) {
    switch ((s16)value) {
    case 0:
        return sprite_file_find_group(party_window_sprites, 7);
    case 1:
        return sprite_file_find_group(party_window_sprites, 8);
    case 2:
        return sprite_file_find_group(party_window_sprites, 9);
    case 3:
        return sprite_file_find_group(party_window_sprites, 0xA);
    case 4:
        return sprite_file_find_group(party_window_sprites, 0xB);
    case 5:
        return sprite_file_find_group(party_window_sprites, 0xC);
    case 6:
        return sprite_file_find_group(party_window_sprites, 0xD);
    case 7:
        return sprite_file_find_group(party_window_sprites, 0xE);
    case 8:
        return sprite_file_find_group(party_window_sprites, 0xF);
    case 9:
        return sprite_file_find_group(party_window_sprites, 0x10);
    case -1:
        return sprite_file_find_group(party_window_sprites, 0x11);
    default:
        return sprite_file_find_group(party_window_sprites, 7);
    }
}

/* --- 0x800240EC: battle menu display task --- */

/*
 * Departure from the decomp: the icon table
 * at slot 1 is an array of host pointers (sprite_copy_draw_context_head results) private to this task
 * and battle_menu_draw_window/battle_menu_draw_rows, so it is allocated at its count of host pointers (2, 7
 * or 5) instead of retail's 4-byte words (8, 0x1C, 0x14), which would overrun on the
 * host. Slot 0 is the one-pointer payload of battle_menu_display_create_task (a host pointer to the menu
 * data).
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0009 (task header).
 *
 * Initialises the display for the menu's type (icon set, layout globals), then each
 * frame follows the menu's cursor and page scroll; on close it releases the icons and
 * finishes the task.
 */

void battle_menu_display_task(BattleMenuDisplayTaskTask *task) {
    BattleMenuDisplayTaskConfig *config;
    s32 type;
    s32 state = task->state_19;

    switch (state) {
    case 0:
        goto initialize;
    case 0xFE:
        goto initialize;
    case 1:
        goto tick;
    case 2:
        goto cleanup;
    case 0xFF:
        goto terminal;
    default:
        goto done;
    }

initialize:
        battle_menu_help_shown = 0;
        lbl_80346AEC = 0;
        config = *task->config_24;
        type = config->type_01;
        if (type == 2)
            goto type2;
        if (type < 2) {
            if (type == 0)
                goto type0;
            if (type >= 0)
                goto type1;
            goto common_type;
        }
        if (type >= 0xF)
            goto common_type;
        if (type >= 9)
            goto type5;
        goto type7;

type0:
            battle_menu_resource_count = 2;
            task->resources_28 = arena_allocate_tracked(2 * sizeof(void *));
            task->resources_28[1] = sprite_copy_draw_context_head(sprite_file_find_group(battle_menu_sprites, 0x2F));
            battle_menu_cursor_x = 0x115;
            battle_menu_cursor_y = 0x12A;
            battle_menu_row_text_x = 0x144;
            battle_menu_row_text_y = 0x12D;
            battle_menu_count_x = 0x21C;
            battle_menu_count_y = 0x12D;
            goto common_type;
type1:
            battle_menu_resource_count = 2;
            task->resources_28 = arena_allocate_tracked(2 * sizeof(void *));
            task->resources_28[1] = sprite_copy_draw_context_head(sprite_file_find_group(battle_menu_sprites, 0x2F));
            battle_menu_cursor_x = 0x115;
            battle_menu_cursor_y = 0x12A;
            battle_menu_row_text_x = 0x144;
            battle_menu_row_text_y = 0x12D;
            battle_menu_count_x = 0x21C;
            battle_menu_count_y = 0x12D;
            goto common_type;
type2:
            battle_menu_resource_count = 2;
            task->resources_28 = arena_allocate_tracked(2 * sizeof(void *));
            task->resources_28[1] = sprite_copy_draw_context_head(sprite_file_find_group(battle_menu_sprites, 0x2E));
            battle_menu_cursor_x = 0x115;
            battle_menu_cursor_y = 0x12A;
            battle_menu_row_text_x = 0x144;
            battle_menu_row_text_y = 0x12D;
            battle_menu_count_x = 0x21C;
            battle_menu_count_y = 0x12D;
            goto common_type;
type7:
                battle_menu_resource_count = 7;
                task->resources_28 = arena_allocate_tracked(7 * sizeof(void *));
                task->resources_28[1] = sprite_copy_draw_context_head(sprite_file_find_group(battle_menu_sprites, 0x3E));
                task->resources_28[2] = sprite_copy_draw_context_head(sprite_file_find_group(battle_menu_sprites, 0x3F));
                task->resources_28[3] = sprite_copy_draw_context_head(sprite_file_find_group(battle_menu_sprites, 0x40));
                task->resources_28[4] = sprite_copy_draw_context_head(sprite_file_find_group(battle_menu_sprites, 0x41));
                task->resources_28[5] = sprite_copy_draw_context_head(sprite_file_find_group(battle_menu_sprites, 0x42));
                task->resources_28[6] = sprite_copy_draw_context_head(sprite_file_find_group(battle_menu_sprites, 0x43));
                battle_menu_cursor_x = 0x115;
                battle_menu_cursor_y = 0x12A;
                battle_menu_row_text_x = 0x144;
                battle_menu_row_text_y = 0x12D;
                battle_menu_count_x = 0x21C;
                battle_menu_count_y = 0x12D;
                battle_menu_tab_frame_x = 0x113;
                battle_menu_tab_frame_y = 0x111;
                battle_menu_tab_highlight_x = 0x10E;
                battle_menu_tab_highlight_y = 0x10B;
            goto common_type;
type5:
                battle_menu_resource_count = 5;
                task->resources_28 = arena_allocate_tracked(5 * sizeof(void *));
                task->resources_28[1] = sprite_copy_draw_context_head(sprite_file_find_group(battle_menu_sprites, 0x44));
                task->resources_28[2] = sprite_copy_draw_context_head(sprite_file_find_group(battle_menu_sprites, 0x45));
                task->resources_28[3] = sprite_copy_draw_context_head(sprite_file_find_group(battle_menu_sprites, 0x4B));
                task->resources_28[4] = sprite_copy_draw_context_head(sprite_file_find_group(battle_menu_sprites, 0x4C));
                battle_menu_cursor_x = 0x115;
                battle_menu_cursor_y = 0x12A;
                battle_menu_row_text_x = 0x144;
                battle_menu_row_text_y = 0x12D;
                battle_menu_count_x = 0x21C;
                battle_menu_count_y = 0x12D;
                battle_menu_tab_frame_x = 0x113;
                battle_menu_tab_frame_y = 0x111;
                battle_menu_tab_highlight_x = 0x10E;
                battle_menu_tab_highlight_y = 0x10B;
common_type:
        battle_menu_highlight_blink_direction = 1;
        battle_menu_highlight_blink = 0.0f;
        task->resources_28[0] = sprite_copy_draw_context_head(sprite_file_find_group(battle_menu_sprites, 0x3B));
        battle_menu_help_x = 0x20;
        battle_menu_help_y = 0x18D;
        battle_menu_scroll_direction = 0;
        task->state_19 = 1;
        task->value_20 = -1.3f;
        goto done;
tick:
        if (battle_party_left_to_act == 0) {
            battle_menu_window_frames = 0;
            config = *task->config_24;
            battle_menu_help_shown = (config->flags_07 >> 1) & 1;
            if (battle_menu_highlight_blink > 1.0 || 0.0 > battle_menu_highlight_blink)
                battle_menu_highlight_blink_direction *= -1;
            battle_menu_highlight_blink += (float)(s8)battle_menu_highlight_blink_direction / 15.0f;
            if ((*task->config_24)->flags_07 & 1) {
                switch ((*task->config_24)->mode_06) {
                case 0:
                    battle_menu_scroll_direction = 0;
                    break;
                case 1:
                    battle_menu_scroll_direction = -1;
                    (*task->config_24)->index_03--;
                    if ((*task->config_24)->index_03 < 0)
                        (*task->config_24)->index_03 = (*task->config_24)->value_00 - 1;
                    break;
                case 2:
                    battle_menu_scroll_direction = 1;
                    (*task->config_24)->index_03++;
                    if ((*task->config_24)->index_03 >= (*task->config_24)->value_00)
                        (*task->config_24)->index_03 = 0;
                    break;
                }
                battle_menu_draw_window(task);
            }
        }
        goto done;
cleanup:
        battle_menu_loop_index = 0;
        while (battle_menu_loop_index < battle_menu_resource_count) {
            sprite_arena_release(task->resources_28[battle_menu_loop_index]);
            task->resources_28[battle_menu_loop_index] = 0;
            battle_menu_loop_index++;
        }
        battle_menu_resource_count = 0;
        task->state_19 = -1;
        goto done;
terminal:
        task->flags_18 |= 0x40;
done:
        return;
}

/* --- 0x8002468C: draw the battle menu window --- */

#define BATTLE_MENU_DRAW_WINDOW_ENTRY0(sprite) ((BattleMenuDrawWindowAnim *)HOST((sprite)->anim_04))

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Departure from the decomp: the battle
 * menu data keeps its retail layout: its creators (battle_skill_menu_task, battle_special_menu_task,
 * battle_item_menu_task, battle_menu_task_choose_member, battle_menu_task_choose_category_entry ...) allocate 0x88 bytes, an 8-byte header
 * and eight 0x10-byte entries, which the scalar views index at that stride, so the
 * two address words of an entry (+0x08 the record, +0x0C the text) are guest
 * addresses (guest.h). The row help text (+0x0C) is read through HOST().
 * The icons are sprite groups (sprite.h), 0x1C retail bytes copied from the sprite
 * file by sprite_copy_draw_context_head, so their entries word (+0x04) is a guest address, read through
 * HOST(), and the origin stays at +0x14/+0x18.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008.
 *
 * Draws the battle menu window: frame and icons, the rows (battle_menu_draw_rows) and the help
 * line of the row under the cursor.
 */

void battle_menu_draw_window(BattleMenuDrawWindowTask *task)
{
    BattleMenuDrawWindowIcon *frame;
    BattleMenuDrawWindowIcon *badge;
    BattleMenuDrawWindowIcon *icon;
    f32 scale;

    if (skies_battle_bar_active()) {
        return; /* skies: --battle-bar draws a list of its own (port only) */
    }
    switch (task->work_24->page_00->kind_01) {
    case 0:
    case 1:
    case 2:
        battle_menu_row_count = task->work_24->page_00->count_00;
        if (battle_menu_row_count > 0) {
            sprite_arena_release(task->icons_28[1]);
            task->icons_28[1] = 0;
            switch (battle_menu_row_count) {
            case 1:
                task->icons_28[1] = sprite_copy_draw_context_head(sprite_file_find_group(battle_menu_sprites, 0x2D));
                break;
            case 2:
                task->icons_28[1] = sprite_copy_draw_context_head(sprite_file_find_group(battle_menu_sprites, 0x2E));
                break;
            case 3:
                task->icons_28[1] = sprite_copy_draw_context_head(sprite_file_find_group(battle_menu_sprites, 0x2F));
                break;
            case 4:
                task->icons_28[1] = sprite_copy_draw_context_head(sprite_file_find_group(battle_menu_sprites, 0x30));
                break;
            case 5:
                task->icons_28[1] = sprite_copy_draw_context_head(sprite_file_find_group(battle_menu_sprites, 0x31));
                break;
            default:
                task->icons_28[1] = sprite_copy_draw_context_head(sprite_file_find_group(battle_menu_sprites, 0x31));
                break;
            }
            sprite_group_emit_battle_menu(task->icons_28[1], 0, 0, 0.001f * (f32)battle_menu_loop_index + -1.199f,
                        0.0f, 1.0f, 1.0f);
        }
        break;
    case 3:
    case 4:
    case 5:
    case 6:
    case 7:
    case 8:
    case 9:
    case 10:
    case 11:
    case 12:
    case 13:
    case 14:
    default:
        frame = sprite_file_find_group(battle_menu_sprites, 0x22);
        icon = sprite_file_find_group(battle_menu_sprites, 0x21);
        switch (task->work_24->page_00->kind_01) {
        case 4:
            BATTLE_MENU_DRAW_WINDOW_ENTRY0(icon)->color_14 = 0xC8400000;
            break;
        case 6:
            BATTLE_MENU_DRAW_WINDOW_ENTRY0(icon)->color_14 = 0xC8000040;
            break;
        case 7:
            BATTLE_MENU_DRAW_WINDOW_ENTRY0(icon)->color_14 = 0xC82A2000;
            break;
        case 3:
            BATTLE_MENU_DRAW_WINDOW_ENTRY0(icon)->color_14 = 0xC8004000;
            break;
        case 5:
            BATTLE_MENU_DRAW_WINDOW_ENTRY0(icon)->color_14 = 0xC820002A;
            break;
        case 8:
            BATTLE_MENU_DRAW_WINDOW_ENTRY0(icon)->color_14 = 0xDC101820;
            break;
        case 9:
        case 10:
        case 11:
        case 12:
        case 13:
        case 14:
        default:
            BATTLE_MENU_DRAW_WINDOW_ENTRY0(icon)->color_14 = 0xC8101010;
            break;
        }
        sprite_group_emit_battle_menu(icon, 0, 0, -1.191f, 0.0f, 1.0f, 1.0f);
        sprite_group_emit_battle_menu(frame, 0, 0, -1.191f, 0.0f, 1.0f, 1.0f);
        break;
    }

    scale = text_style_get_depth();
    text_style_set_depth(-1.0899f);
    battle_menu_draw_rows(task);
    text_style_set_depth(scale);

    switch (task->work_24->page_00->kind_01) {
    case 3:
    case 4:
    case 5:
    case 6:
    case 7:
    case 8:
    case 9:
    case 10:
    case 11:
    case 12:
    case 13:
    case 14:
        for (battle_menu_loop_index = 0; battle_menu_loop_index < battle_menu_resource_count; battle_menu_loop_index++) {
            switch (task->work_24->page_00->kind_01) {
            case 3:
            case 4:
            case 5:
            case 6:
            case 7:
            case 8:
                battle_menu_tab_column = task->work_24->page_00->kind_01 - 3;
                if (battle_menu_loop_index != 0 &&
                    (task->work_24->page_00->enabled_02 & (1 << (battle_menu_loop_index - 1)))) {
                    battle_menu_window_frames++;
                    if (battle_menu_loop_index == task->work_24->page_00->kind_01 - 2) {
                        sprite_group_emit_battle_menu(task->icons_28[battle_menu_loop_index], 0, 0, -1.188f,
                                    0.0f, 1.0f, 1.0f);
                    } else {
                        sprite_group_emit_battle_menu(task->icons_28[battle_menu_loop_index], 0, 0,
                                    0.001f * (f32)battle_menu_loop_index + -1.199f,
                                    0.0f, 0.5f, 1.0f);
                    }
                }
                break;
            case 9:
            case 10:
            case 11:
            case 12:
            case 13:
            case 14:
                switch ((s8)((u8 *)&game_progress)[battle_selected_slot + 0x328]) {
                case 0:
                    badge = sprite_file_find_group(battle_menu_sprites, 0x45);
                    break;
                case 1:
                    badge = sprite_file_find_group(battle_menu_sprites, 0x46);
                    break;
                case 2:
                    badge = sprite_file_find_group(battle_menu_sprites, 0x47);
                    break;
                case 3:
                    badge = sprite_file_find_group(battle_menu_sprites, 0x48);
                    break;
                case 4:
                    badge = sprite_file_find_group(battle_menu_sprites, 0x49);
                    break;
                case 5:
                    badge = sprite_file_find_group(battle_menu_sprites, 0x4A);
                    break;
                case -1:
                case 6:
                    badge = sprite_file_find_group(battle_menu_sprites, 0x45);
                    break;
                }
                sprite_arena_release(task->icons_28[2]);
                task->icons_28[2] = sprite_copy_draw_context_head(badge);
                battle_menu_tab_column = task->work_24->page_00->kind_01 - 9;
                if (battle_menu_loop_index != 0 &&
                    (task->work_24->page_00->enabled_02 & (1 << (battle_menu_loop_index - 1)))) {
                    if (battle_menu_loop_index == task->work_24->page_00->kind_01 - 8) {
                        sprite_group_emit_battle_menu(task->icons_28[battle_menu_loop_index], 0, 0, -1.188f,
                                    0.0f, 1.0f, 1.0f);
                    } else {
                        sprite_group_emit_battle_menu(task->icons_28[battle_menu_loop_index], 0, 0,
                                    0.001f * (f32)battle_menu_loop_index + -1.199f,
                                    0.0f, 0.5f, 1.0f);
                    }
                }
                break;
            }
        }
        switch (task->work_24->page_00->kind_01) {
        case 3:
        case 4:
        case 5:
        case 6:
        case 7:
        case 8:
            if (battle_menu_window_frames > 1) {
                icon = sprite_file_find_group(battle_menu_sprites, 0x5C);
                icon->x_14 = (f32)((*(s16 *)&battle_menu_tab_frame_x) + battle_menu_tab_column * 0x30);
                icon->y_18 = (f32)(*(s16 *)&battle_menu_tab_frame_y);
                sprite_group_emit_battle_menu(icon, 0, 0, -1.09f, 0.0f, 1.0f, 1.0f);
                icon = sprite_file_find_group(battle_menu_sprites, 0x5D);
                icon->x_14 = (f32)((*(s16 *)&battle_menu_tab_highlight_x) + battle_menu_tab_column * 0x30);
                icon->y_18 = (f32)(*(s16 *)&battle_menu_tab_highlight_y);
                sprite_group_emit_battle_menu(icon, 0, 1, -1.07f, 0.0f, 1.0f, battle_menu_highlight_blink);
            }
            break;
        case 9:
        case 10:
        case 11:
        case 12:
        case 13:
        case 14:
            if (task->work_24->page_00->cursor_03 == -1) {
                icon = sprite_file_find_group(battle_menu_sprites, 0x5C);
                icon->x_14 = (f32)((*(s16 *)&battle_menu_tab_frame_x) + battle_menu_tab_column * 0x30);
                icon->y_18 = (f32)(*(s16 *)&battle_menu_tab_frame_y);
                sprite_group_emit_battle_menu(icon, 0, 0, -1.09f, 0.0f, 1.0f, 1.0f);
                icon = sprite_file_find_group(battle_menu_sprites, 0x5D);
                icon->x_14 = (f32)((*(s16 *)&battle_menu_tab_highlight_x) + battle_menu_tab_column * 0x30);
                icon->y_18 = (f32)(*(s16 *)&battle_menu_tab_highlight_y);
                sprite_group_emit_battle_menu(icon, 0, 1, -1.07f, 0.0f, 1.0f, battle_menu_highlight_blink);
            }
            break;
        }
        break;
    case 0:
    case 1:
    case 2:
        break;
    }

    if (task->work_24->page_00->cursor_03 != -1) {
        icon = sprite_file_find_group(battle_menu_sprites, 0x5E);
        icon->x_14 = (f32)(*(s16 *)&battle_menu_cursor_x);
        icon->y_18 = (f32)((*(s16 *)&battle_menu_cursor_y) + task->work_24->page_00->cursor_03 * 0x18);
        sprite_group_emit_battle_menu(icon, 0, 1, -1.09f, 0.0f, 1.0f, 1.0f);
        if (task->work_24->page_00->page_count_05 > 1) {
            icon = sprite_file_find_group(battle_menu_sprites, 0x3A);
            sprite_group_emit_battle_menu(icon, 0, 0, -1.09f, 0.0f, 1.0f, 1.0f);
            icon = sprite_file_find_group(battle_menu_sprites, 0x3C);
            sprite_group_emit_battle_menu(icon, 0, 1, -1.08f, 0.0f, 1.0f, 1.0f);
            icon = sprite_file_find_group(battle_menu_sprites, 0x3D);
            sprite_group_emit_battle_menu(icon, 0, 1, -1.07f, 0.0f, 1.0f, battle_menu_highlight_blink);
        }
    }

    if (battle_menu_help_shown == 1) {
        BattleMenuDrawWindowIcon *cursor;
        f32 text_scale;

        cursor = task->icons_28[0];
        if (task->work_24->page_00->cursor_03 > 2) {
            cursor->y_18 = -108.0f + ((BattleMenuDrawWindowIcon *)sprite_file_find_group(battle_menu_sprites, 0x3B))->y_18;
        } else {
            cursor->y_18 = ((BattleMenuDrawWindowIcon *)sprite_file_find_group(battle_menu_sprites, 0x3B))->y_18;
        }
        sprite_group_emit_battle_menu(cursor, 0, 0, -1.0500001f, 0.0f, 1.0f, 1.0f);
        text_scale = text_style_get_depth();
        text_style_set_depth(-1.0499f);
        battle_menu_text = (char *)HOST(task->work_24->page_00->rows_08[task->work_24->page_00->cursor_03].help_0C);
        if (task->work_24->page_00->cursor_03 > 2) {
            text_queue_at_position((*(s16 *)&battle_menu_help_x), -108.0f + (f32)(*(s16 *)&battle_menu_help_y), battle_menu_text);
        } else {
            text_queue_at_position((*(s16 *)&battle_menu_help_x), (*(s16 *)&battle_menu_help_y), battle_menu_text);
        }
        text_style_set_depth(text_scale);
    }
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x800250F4: draw the battle menu rows --- */

#define BATTLE_MENU_DRAW_ROWS_ENTRY0(sprite) ((BattleMenuDrawRowsAnim *)HOST((sprite)->anim_04))

/*
 * Departure from the decomp: the battle
 * menu data keeps its retail layout: its creators (battle_skill_menu_task, battle_special_menu_task,
 * battle_item_menu_task, battle_menu_task_choose_member, battle_menu_task_choose_category_entry ...) allocate 0x88 bytes, an 8-byte header
 * and eight 0x10-byte entries, which the scalar views index at that stride, so the
 * two address words of an entry (+0x08 the record, +0x0C the text) are guest
 * addresses (guest.h). The row text (+0x08) is read through HOST().
 * The icons are sprite groups (sprite.h), 0x1C retail bytes copied from the sprite
 * file by sprite_copy_draw_context_head, so their entries word (+0x04) is a guest address, read through
 * HOST(), and the origin stays at +0x14/+0x18.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008.
 *
 * Draws each row of the shown menu page: the row's text in the colour of its state,
 * its value or marker, and the cursor and selection icons.
 */

void battle_menu_draw_rows(BattleMenuDrawRowsTask *task)
{
    BattleMenuDrawWindowIcon *icon;
    s32 i;

    for (i = 0; i < task->work_24->page_00->count_00; i++) {
        battle_menu_text = (char *)HOST(task->work_24->page_00->rows_08[i].text_08);
        switch (task->work_24->page_00->rows_08[i].state_00) {
        case 1:
            ((void * (*)(s16, s16, const char *))text_queue_at_position)((*(s16 *)&battle_menu_row_text_x), (s16)((*(s16 *)&battle_menu_row_text_y) + i * 0x18), battle_menu_text);
            if (task->work_24->page_00->rows_08[i].value_01 == -1) {
                ((void * (*)(s16, s16, const char *))text_queue_at_position)((*(s16 *)&battle_menu_count_x), (s16)((*(s16 *)&battle_menu_count_y) + i * 0x18), "E");
            } else if (task->work_24->page_00->rows_08[i].value_01 != -2) {
                text_add_debug_line((*(s16 *)&battle_menu_count_x), (s16)((*(s16 *)&battle_menu_count_y) + i * 0x18), "%2d",
                            task->work_24->page_00->rows_08[i].value_01);
            }
            battle_menu_icon_brightness = 1.0f;
            break;
        case 0:
            text_colour_stack_push();
            text_style_set_colour(0xFF606060);
            ((void * (*)(s16, s16, const char *))text_queue_at_position)((*(s16 *)&battle_menu_row_text_x), (s16)((*(s16 *)&battle_menu_row_text_y) + i * 0x18), battle_menu_text);
            if (task->work_24->page_00->rows_08[i].value_01 == -1) {
                ((void * (*)(s16, s16, const char *))text_queue_at_position)((*(s16 *)&battle_menu_count_x), (s16)((*(s16 *)&battle_menu_count_y) + i * 0x18), skies_language_wide_character("\x82\x64")); /* skies: language */
            } else if (task->work_24->page_00->rows_08[i].value_01 != -2) {
                text_add_debug_line((*(s16 *)&battle_menu_count_x), (s16)((*(s16 *)&battle_menu_count_y) + i * 0x18), "%2d",
                            task->work_24->page_00->rows_08[i].value_01);
            }
            text_colour_stack_pop(1);
            battle_menu_icon_brightness = 0.5f;
            break;
        }

        switch (task->work_24->page_00->kind_01) {
        case 4:
            icon = sprite_file_find_group(battle_menu_sprites, 0x4E);
            break;
        case 6:
            icon = sprite_file_find_group(battle_menu_sprites, 0x50);
            break;
        case 7:
            icon = sprite_file_find_group(battle_menu_sprites, 0x51);
            break;
        case 3:
            icon = sprite_file_find_group(battle_menu_sprites, 0x4D);
            break;
        case 5:
            icon = sprite_file_find_group(battle_menu_sprites, 0x4F);
            break;
        case 8:
            icon = sprite_file_find_group(battle_menu_sprites, 0x52);
            break;
        case 0:
        case 10:
            switch ((s8)((u8 *)&game_progress)[battle_selected_slot + 0x328]) {
            case 0:
                icon = sprite_file_find_group(battle_menu_sprites, 0x53);
                break;
            case 1:
                icon = sprite_file_find_group(battle_menu_sprites, 0x54);
                break;
            case 2:
                icon = sprite_file_find_group(battle_menu_sprites, 0x55);
                break;
            case 3:
                icon = sprite_file_find_group(battle_menu_sprites, 0x56);
                break;
            case 4:
                icon = sprite_file_find_group(battle_menu_sprites, 0x57);
                break;
            case 5:
                icon = sprite_file_find_group(battle_menu_sprites, 0x58);
                break;
            case -1:
            case 6:
                icon = sprite_file_find_group(battle_menu_sprites, 0x53);
                break;
            }
            if (task->work_24->page_00->rows_08[i].id_04 == *(s16 *)(battle_members[battle_selected_slot] + 0xB6) &&
                task->work_24->page_00->kind_01 == 10) {
                battle_element_icon_colour(icon);
            } else {
                BATTLE_MENU_DRAW_ROWS_ENTRY0(icon)->frame_14 = -1;
            }
            break;
        case 11:
            icon = sprite_file_find_group(battle_menu_sprites, 0x5A);
            break;
        case 12:
            icon = sprite_file_find_group(battle_menu_sprites, 0x5B);
            break;
        case 9:
            icon = sprite_file_find_group(battle_menu_sprites, 0x59);
            break;
        case 13:
        case 14:
        default:
            icon = sprite_file_find_group(battle_menu_sprites, 0x59);
            break;
        }
        icon->x_14 = 284.0f;
        icon->y_18 = (f32)(i * 0x18 + 0x12D);
        sprite_group_emit_battle_menu(icon, 0, 0, -1.188f, 0.0f, battle_menu_icon_brightness, 1.0f);
    }
}

/* --- 0x80025518: element icon colour --- */

/*
 * Departure from the decomp: the icon is a sprite group in retail layout (sprite.h), as its
 * caller battle_menu_draw_rows reads it, so its entries word (+0x04) is a guest address and the
 * first entry's colour is at +0x14 of it. The decomp read the word as an 8-byte
 * pointer; the first random battle on Shrine Island faulted on it, on the item menu.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * Picks the colour for the selected member's element (member +0x100: green, red,
 * purple, blue, yellow, silver; white otherwise) and sets it on the icon's first entry.
 */

/*
 * battle_element_icon_colour: colours a battle menu icon by the selected member's element.
 *
 * Game: tints the battle menu's element icon for the member choosing a command: green,
 *   red, purple, blue, yellow or silver by element, white otherwise.
 * In: owner, the icon's sprite group (retail layout, entries word at +0x04); reads the
 *   selection battle_selected_slot and the member's element at +0x100.
 * Out: nothing.
 * Side effects: writes the colour at +0x14 of the group's first entry.
 * Confirmed: an --autopilot soak of five random battles crashed here on the item menu
 *   until the entries word was read as a guest address (PR #78; the development notes
 *   "A soak test finds what a route doesn't").
 */
void battle_element_icon_colour(SpriteGroup *owner)
{
    void *selected = ((void * *)&battle_members)[(*(u32 *)&battle_selected_slot)];
    s8 mode = *(s8 *)((u8 *)selected + 0x100);
    u32 color;

    switch (mode) {
    case 0:
        color = 0xFF20FF0A;
        break;
    case 1:
        color = 0xFFFF4020;
        break;
    case 2:
        color = 0xFFC800FF;
        break;
    case 3:
        color = 0xFF0096FF;
        break;
    case 4:
        color = 0xFFFFC800;
        break;
    case 5:
        color = 0xFFDCDCDC;
        break;
    default:
        color = 0xFFFFFFFF;
        break;
    }

    ((SpriteEntry *)HOST(owner->entries_04))->color_14 = color;
}

/* --- 0x800255BC: requests release (phase 5) of the seven-option wheel menu task battle_wheel_menu_task --- */

/* Requests release (phase 5) of the seven-option wheel menu task battle_wheel_menu_task. */
void battle_wheel_menu_request_release(void) {
    /* +0x19: task phase; 5 frees the texts, 2 is the confirmation wait */
    battle_wheel_menu_task_ptr[0x19] = 5;
}

/* --- 0x800255CC: create the wheel menu display task --- */

/*
 * Departure from the decomp: the
 * one-pointer payload holds a host pointer (the menu record), so the block is
 * sizeof(void *) instead of retail's 4 bytes, which the 8-byte store overran.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0009 (task header).
 *
 * Creates the seven-option wheel menu task (battle_wheel_menu_task) under task_layer4 in
 * battle_wheel_menu_task_ptr with a one-pointer payload at slot 0 holding menu (the menu).
 */

/* Creates the seven-option wheel menu task (battle_wheel_menu_task) under task_layer4
   with a one-pointer payload at +0x24 holding menu (the menu). */
void battle_wheel_menu_create_task(void* menu) {
    (*(SkiesTask* *)&battle_wheel_menu_task_ptr) = task_set_task(task_layer4, battle_wheel_menu_task);
    TASK_SLOT0(*(SkiesTask* *)&battle_wheel_menu_task_ptr) = arena_allocate_tracked(sizeof(void *));
    *(void**)((void *)TASK_SLOT0(*(SkiesTask* *)&battle_wheel_menu_task_ptr)) = menu;
}

/* --- 0x80025624: battle wheel menu display task --- */

#define BATTLE_WHEEL_MENU_TASK_ENTRY0(sprite) ((BattleMenuDrawWindowAnim *)HOST((sprite)->style_04))

#define LOAD_TEXT(id) sprite_copy_draw_context_head(sprite_file_find_group(battle_menu_sprites, (id)))

#define MENU (*screen->menu_24)

/*
 * Departure from the decomp: retail
 * drops the help text object when its pointer is above 0x8CFFFFFF (not a console RAM
 * address) before releasing it; host objects have no console address and the u32 cast
 * compared the low half of a host pointer, which could drop (and leak) a valid text,
 * so the check is not made: every text here comes from sprite_copy_draw_context_head.
 * The icons are sprite groups (sprite.h), 0x1C retail bytes copied from the sprite
 * file by sprite_copy_draw_context_head, so their entries word (+0x04) is a guest address, read through
 * HOST(), and the origin stays at +0x14/+0x18.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0009 (task header).
 *
 * Loads the wheel's 22 texts, then each frame animates the seven options toward the
 * selection, updates the help text of the selected command (battle_wheel_menu_help_texts, sprite_copy_draw_context_head)
 * and draws the wheel; on close releases the texts.
 */

/* battle_wheel_menu_task: GC/1.3, -opt nocse,nodeadstore, fp_contract via pragma.
 * Exact size 0x14FC, 0 differ. */

/*
 * battle_wheel_spin (port; --battle-buttons): turns the wheel to a command chosen by its own
 * button, any number of places on, in the frames one place takes.
 * In: the wheel's texts; steps, the places to turn in all (back, when negative): a third of
 *   the turn is made here, as battle_wheel_menu_task's own turn makes a third of a place.
 * Side effects: moves the seven gears about the wheel's middle, and turns their icons and the
 *   ring with them.
 */
static void battle_wheel_spin(Text **texts, int steps)
{
    Mtx44 matrix;
    Vec3f point;
    Vec3f rotated;
    Vec3f axis;
    s32 i;

    axis.x = 0.0f;
    axis.y = 0.0f;
    axis.z = 1.0f;
    battle_wheel_angle += 60.0f * (f32)steps;
    for (i = 0; i < 7; i++) {
        point.x = (19.0f + texts[i]->x_14) - 102.0f;
        point.y = (19.0f + texts[i]->y_18) - 381.0f;
        point.z = 0.0f;
        render_matrix_set_identity(matrix);
        render_matrix_rotate_about_axis(matrix, &axis, steps * 0x71C);
        render_matrix_transform_point(matrix, &point, &rotated);
        texts[i]->x_14 = 102.0f + (rotated.x - 19.0f);
        texts[i]->y_18 = 381.0f + (rotated.y - 19.0f);
        battle_wheel_angles[i] = (f32)(s32)(182.04445f * (battle_wheel_angle - 180.0f * (f32)(i + 1)));
    }
    battle_wheel_tilt = (battle_wheel_angle / 6.0f) / 2.0f;
    battle_wheel_tilt_turn = (f32)(s32)(182.04445f * ((-15.0f * battle_wheel_tilt) / 15.0f));
}

/* The port's --battle-buttons draws each command's button on its gear: where they are now. */
static void battle_wheel_report(Text **texts, Menu *menu)
{
    f32 x[7];
    f32 y[7];
    s32 i;

    for (i = 0; i < 7; i++) {
        x[i] = 19.0f + texts[i]->x_14;
        y[i] = 19.0f + texts[i]->y_18;
    }
    skies_battle_buttons_wheel(x, y, menu->flags_00, menu->selection_05, skies_widescreen_pin_shift(0.0f, 200.0f));
}

/* A wheel's sprite, which stays undrawn while the port's --battle-bar shows the commands instead: the
 * wheel turns on underneath. */
static void battle_wheel_emit(void *icon, u32 state_flags, u32 state_mode, f32 depth, f32 angle, f32 rgb, f32 alpha)
{
    if (!skies_battle_bar_hides_wheel()) {
        sprite_group_emit_battle_menu(icon, state_flags, state_mode, depth, angle, rgb, alpha);
    }
}

/* A one-picture group of the party window's drawn into a rectangle. */
static void battle_bar_draw_fitted(SpriteGroup *group, const BattleBarArt *art, f32 depth)
{
    const SpriteEntry *entry;
    f32 x;
    f32 y;

    if (group == 0 || group->entries_04 == 0 || group->count_08 < 1) {
        return;
    }
    entry = (const SpriteEntry *)HOST(group->entries_04);
    if (entry->x1_0C <= entry->x0_04 || entry->y1_10 <= entry->y0_08) {
        return;
    }
    x = group->origin_x_14;
    y = group->origin_y_18;
    group->origin_x_14 = art->x - entry->x0_04;
    group->origin_y_18 = art->y - entry->y0_08;
    sprite_group_emit_party_window_scaled(group, art->w / (entry->x1_0C - entry->x0_04),
                                          art->h / (entry->y1_10 - entry->y0_08), depth, art->bright);
    group->origin_x_14 = x;
    group->origin_y_18 = y;
}

/*
 * battle_bar_draw (port; --battle-bar): the bar, in place of the wheel: its pieces and words
 *   (skies_battle_bar_paint), and between them the game's own pictures.
 * In: the wheel's texts, whose first seven are the commands' gears; skies_battle_bar_art.
 * Side effects: draws them where the bar has them, past the 4:3 screen's sides in a wide picture.
 */
static void battle_bar_draw(Text **texts)
{
    /* The status icons' groups, by the bit battle_status_draw_member_row draws them for. */
    static const u8 ailments[11] = {0x15, 0x16, 0x1A, 0x18, 0x19, 0x1B, 0x17, 0x1E, 0x20, 0x1C, 0x1D};
    const int pin = skies_widescreen_pin(SKIES_PIN_STAY);
    BattleBarArt art;
    int i;

    skies_battle_bar_paint(BAR_PAINT_UNDER, -1.28f);
    for (i = 0; skies_battle_bar_art(i, &art); i++) {
        const f32 depth = -1.275f + 0.0002f * (f32)i;

        switch (art.kind) {
        case BAR_ART_GEAR: {
            Text *gear = art.id >= 0 && art.id < 7 ? texts[art.id] : 0;
            if (gear != 0) {
                const f32 x = gear->x_14;
                const f32 y = gear->y_18;
                gear->x_14 = art.x + art.w * 0.5f - 19.0f;
                gear->y_18 = art.y + art.h * 0.5f - 19.0f;
                sprite_group_emit_battle_menu(gear, 0, 0, depth, 0.0f, art.bright, 1.0f);
                gear->x_14 = x;
                gear->y_18 = y;
            }
            break;
        }
        case BAR_ART_PORTRAIT:
            if (art.id >= 0 && art.id < 6) {
                battle_bar_draw_fitted(sprite_file_find_group(party_window_sprites, 0x22 + art.id), &art, depth);
            }
            break;
        case BAR_ART_AILMENT:
            if (art.id >= 0 && art.id < 11) {
                battle_bar_draw_fitted(sprite_file_find_group(party_window_sprites, ailments[art.id]), &art, depth);
            }
            break;
        }
    }
    skies_battle_bar_paint(BAR_PAINT_OVER, -1.255f);
    skies_widescreen_pin(pin);
}

#pragma STDC FP_CONTRACT ON /* retail: #pragma fp_contract on (decision 0013) */

/*
 * battle_wheel_menu_task: the field battle's command wheel task.
 * Game: the command wheel at the bottom left of a field battle (Attack, Magic, ...),
 *   its turning options and help text.
 * In: screen (phase_19; the menu at menu_24; texts_28).
 * Out: nothing.
 * Side effects: loads, animates, draws and frees the wheel, as above. With
 *   --widescreen it is drawn at the wide frame's left side (skies_widescreen_pin;
 *   port only, off by default). With --battle-buttons it also turns several places at once
 *   and reports its gears (port only, off by default). While --battle-bar has the commands
 *   it turns undrawn, and draws the bar (battle_bar_draw; port only).
 * Confirmed: the opening replay's first battle (frames 9049-9440) at 4:3, 16:9 and
 *   21:9; docs/widescreen.md "Edge pinning".
 */
void battle_wheel_menu_task(Screen *screen)
{
    const int skies_pin = skies_widescreen_pin(SKIES_PIN_LEFT); /* skies: --widescreen edge pin */
    Mtx44 matrix;
    Vec3f point;
    Vec3f rotated;
    Vec3f axis;
    Text *text;
    Text *next;
    Text *cursor;
    s32 i;
    f32 angle;
    f32 alpha;
    f32 one;
    f32 blink;
    f32 previous;
    f32 level;
    s32 target;
    s32 direction;
    u8 shade;
    Menu *menu;

    if (skies_battle_bar_active() && screen->phase_19 >= 2 && screen->phase_19 <= 4) {
        battle_bar_draw(screen->texts_28); /* skies: --battle-bar */
    }
    switch (screen->phase_19) {
    case 0:
    case 0xFE:
        battle_wheel_screen = screen;
        screen->texts_28 = arena_allocate_tracked(22 * sizeof(Text *));
        screen->texts_28[0] = LOAD_TEXT(0x0D);
        screen->texts_28[1] = LOAD_TEXT(0x0F);
        screen->texts_28[2] = LOAD_TEXT(0x11);
        screen->texts_28[3] = LOAD_TEXT(0x0B);
        screen->texts_28[4] = LOAD_TEXT(0x0C);
        screen->texts_28[5] = LOAD_TEXT(0x0E);
        screen->texts_28[6] = LOAD_TEXT(0x10);
        screen->texts_28[7] = LOAD_TEXT(0x34);
        screen->texts_28[8] = LOAD_TEXT(0x36);
        screen->texts_28[9] = LOAD_TEXT(0x38);
        screen->texts_28[10] = LOAD_TEXT(0x32);
        screen->texts_28[11] = LOAD_TEXT(0x33);
        screen->texts_28[12] = LOAD_TEXT(0x35);
        screen->texts_28[13] = LOAD_TEXT(0x37);
        screen->texts_28[14] = LOAD_TEXT(0x15);
        screen->texts_28[17] = LOAD_TEXT(0x15);
        screen->texts_28[15] = LOAD_TEXT(0x1F);
        screen->texts_28[16] = LOAD_TEXT(0x20);
        screen->texts_28[18] = LOAD_TEXT(0x0A);
        screen->texts_28[19] = LOAD_TEXT(0x09);
        screen->texts_28[20] = LOAD_TEXT(0x1D);
        screen->texts_28[21] = LOAD_TEXT(0x1E);
        title_text_radial_layout(screen->texts_28, MENU->count_04, battle_wheel_angles);
        battle_wheel_turn_direction = 0;
        skies_battle_buttons_spin(0); /* skies: laid out afresh */
        battle_wheel_turn_frames = 0;
        battle_wheel_turn_from = 0;
        battle_wheel_menu_mode = MENU->mode_08;
        battle_wheel_blink = 0.0f;
        battle_wheel_help_fade = 1.0f;
        battle_wheel_help_fade_in = 1.0f;
        battle_wheel_blink_direction = 1;
        battle_wheel_label_fade = 1.0f;
        battle_wheel_label_fade_in = 1.0f;
        battle_wheel_angle = 0.0f;
        battle_wheel_tilt = 0.0f;
        battle_wheel_rebuild_step = 0;
        battle_wheel_tilt_turn = 0.0f;
        battle_wheel_label_flash = 0;
        battle_wheel_title_state = 0;
        battle_wheel_title_done = 0;
        screen->timer_20 = -1.3f;
        screen->phase_19 = 4;
        break;
    case 1:
        break;
    case 2:
        if (title_text_step(screen, &battle_wheel_title_state) == 1) {
            MENU->selection_05 = 3;
            screen->phase_19 = 4;
            battle_wheel_title_done = 1;
        }
        break;
    case 3:
        if (battle_wheel_screen != screen) {
            battle_wheel_screen = 0;
        }
        battle_wheel_rebuild_step++;
        title_text_rebuild_for_mode(screen->texts_28, MENU->count_04, battle_wheel_rebuild_step);
        title_text_radial_layout(screen->texts_28, MENU->count_04, battle_wheel_angles);
        if (battle_wheel_rebuild_step == 2) {
            for (i = 0; i < 7; i++) {
                sprite_arena_release(screen->texts_28[i]);
                screen->texts_28[i] = 0;
            }
            screen->texts_28[0] = LOAD_TEXT(0x0D);
            screen->texts_28[1] = LOAD_TEXT(0x0F);
            screen->texts_28[2] = LOAD_TEXT(0x11);
            screen->texts_28[3] = LOAD_TEXT(0x0B);
            screen->texts_28[4] = LOAD_TEXT(0x0C);
            screen->texts_28[5] = LOAD_TEXT(0x0E);
            if (battle_wheel_title_done == 1 && MENU->mode_08 == 0) {
                screen->texts_28[6] = LOAD_TEXT(0x12);
            } else {
                screen->texts_28[6] = LOAD_TEXT(0x10);
            }
            title_text_radial_layout(screen->texts_28, MENU->count_04, battle_wheel_angles);
            screen->phase_19 = 4;
        }
        break;
    case 4:
        if (battle_party_left_to_act == 0) {
            if (battle_wheel_title_state == 0 && MENU->flags_00[6] == 2) {
                MENU->selection_05 = -1;
                screen->phase_19 = 2;
                MENU->event_06 = 0;
            }
            menu = *screen->menu_24;
            if (battle_wheel_menu_mode != menu->mode_08) {
                skies_battle_buttons_spin(0); /* skies: laid out afresh for the next member */
                battle_wheel_angle = 0.0f;
                battle_wheel_tilt = 0.0f;
                screen->phase_19 = 3;
                battle_wheel_rebuild_step = 0;
                if (battle_wheel_title_done == 1) {
                    if (MENU->mode_08 != 0) {
                        sprite_arena_release(screen->texts_28[6]);
                        screen->texts_28[6] = LOAD_TEXT(0x10);
                        sprite_arena_release(screen->texts_28[13]);
                        screen->texts_28[13] = LOAD_TEXT(0x37);
                    } else {
                        sprite_arena_release(screen->texts_28[6]);
                        screen->texts_28[6] = LOAD_TEXT(0x12);
                        sprite_arena_release(screen->texts_28[13]);
                        screen->texts_28[13] = LOAD_TEXT(0x39);
                    }
                }
                title_text_rebuild_for_mode(screen->texts_28, MENU->count_04, battle_wheel_rebuild_step);
                title_text_radial_layout(screen->texts_28, MENU->count_04, battle_wheel_angles);
                for (i = 0; i < 7; i++) {
                    text = screen->texts_28[i];
                    if (MENU->flags_00[i] == 0) {
                        battle_wheel_emit(text, 0, 0, 0.001f * (f32)i + (-1.2f), battle_wheel_angles[i], 0.5f, 1.0f);
                    } else {
                        battle_wheel_emit(text, 0, 0, 0.001f * (f32)i + (-1.2f), battle_wheel_angles[i], 1.0f, 1.0f);
                    }
                }
                battle_wheel_emit(screen->texts_28[20], 0, 0, -1.1880001f, 0.0f, 1.0f, 1.0f);
                battle_wheel_emit(screen->texts_28[21], 0, 0, -1.1880001f, 0.0f, 1.0f, 1.0f);
                battle_wheel_emit(screen->texts_28[19], 0, 0, 0.001f * (f32)i + (-1.2f), 0.0f, 1.0f, 1.0f);
                battle_wheel_emit(screen->texts_28[18], 0, 0, 0.001f * (f32)(i + 1) + (-1.2f), 0.0f, 1.0f, 1.0f);
                battle_wheel_menu_mode = MENU->mode_08;
                { skies_widescreen_pin(skies_pin); return; }
            }

            switch (menu->event_06) {
            case 0:
                break;
            case 1:
                battle_wheel_turn_direction = -1;
                battle_wheel_turn_frames = 3;
                battle_wheel_turn_from = MENU->selection_05;
                break;
            case 2:
                battle_wheel_turn_direction = 1;
                battle_wheel_turn_frames = 3;
                battle_wheel_turn_from = MENU->selection_05;
                break;
            }

            { /* skies: --battle-buttons, a command chosen by its own button */
                const int skies_steps = skies_battle_buttons_spin_frame();
                if (skies_steps != 0) {
                    battle_wheel_spin(screen->texts_28, skies_steps);
                }
            }
            if (battle_wheel_turn_direction != 0) {
                battle_wheel_turn_frames--;
                axis.x = 0.0f;
                axis.y = 0.0f;
                axis.z = 1.0f;
                for (i = 0; i < MENU->count_04; i++) {
                    point.x = (19.0f + screen->texts_28[i]->x_14) - 102.0f;
                    point.y = (19.0f + screen->texts_28[i]->y_18) - 381.0f;
                    point.z = 0.0f;
                    render_matrix_set_identity(matrix);
                    render_matrix_rotate_about_axis(matrix, &axis, -battle_wheel_turn_direction * -0x71C);
                    render_matrix_transform_point(matrix, &point, &rotated);
                    screen->texts_28[i]->x_14 = 102.0f + (rotated.x - 19.0f);
                    screen->texts_28[i]->y_18 = 381.0f + (rotated.y - 19.0f);
                }
                direction = battle_wheel_turn_direction;
                angle = battle_wheel_angle += 60.0f * (f32)direction;
                battle_wheel_angles[0] = (f32)(s32)(182.04445f * (angle + (-180.0f)));
                battle_wheel_angles[1] = (f32)(s32)(182.04445f * (angle + (-360.0f)));
                battle_wheel_angles[2] = (f32)(s32)(182.04445f * (angle + (-540.0f)));
                battle_wheel_angles[3] = (f32)(s32)(182.04445f * (angle + (-720.0f)));
                battle_wheel_angles[4] = (f32)(s32)(182.04445f * (angle + (-900.0f)));
                battle_wheel_angles[5] = (f32)(s32)(182.04445f * (angle + (-1080.0f)));
                battle_wheel_angles[6] = (f32)(s32)(182.04445f * (angle + (-1260.0f)));
                if (30.0f + angle <= 180.0f || 0.0f <= angle - 30.0f) {
                    if ((s32)angle == 0) {
                        battle_wheel_angle = 0.0f;
                    }
                    if ((s32)battle_wheel_angle == -121) {
                        battle_wheel_angle = 180.0f;
                    }
                }
                if (battle_wheel_turn_frames <= 0) {
                    MENU->selection_05 = battle_wheel_turn_from + direction;
                    if (MENU->selection_05 < 0) {
                        MENU->selection_05 = 6;
                    }
                    if (MENU->selection_05 >= 7) {
                        MENU->selection_05 = 0;
                    }
                    battle_wheel_turn_direction = 0;
                } else {
                    MENU->selection_05 = -1;
                }
                battle_wheel_tilt = (battle_wheel_angle / 6.0f) / 2.0f;
                battle_wheel_tilt_turn = (f32)(s32)(182.04445f * ((-15.0f * battle_wheel_tilt) / 15.0f));
            }

            cursor = 0;
            next = 0;
            text = 0;
            battle_wheel_menu_help_texts(screen, &text, &next, &cursor, battle_wheel_turn_direction);
            sprite_arena_release(screen->texts_28[14]);
            screen->texts_28[14] = 0;
            if (text == 0) {
                text = 0;
            }
            screen->texts_28[14] = sprite_copy_draw_context_head(text);
            if (battle_wheel_turn_direction != 0) {
                if (next == 0) {
                    next = 0;
                }
                sprite_arena_release(screen->texts_28[17]);
                screen->texts_28[17] = 0;
                screen->texts_28[17] = sprite_copy_draw_context_head(next);
            }

            for (i = 0; i < 7; i++) {
                text = screen->texts_28[i];
                if (MENU->flags_00[i] == 0) {
                    battle_wheel_emit(text, 0, 0, 0.001f * (f32)i + (-1.2f), battle_wheel_angles[i], 0.5f, 1.0f);
                } else {
                    battle_wheel_emit(text, 0, 0, 0.001f * (f32)i + (-1.2f), battle_wheel_angles[i], 1.0f, 1.0f);
                }
            }
            text = screen->texts_28[20];
            battle_wheel_emit(text, 0, 0, -1.1880001f, 0.0f, 1.0f, 1.0f);
            text = screen->texts_28[21];
            battle_wheel_emit(text, 0, 0, -1.1880001f, 0.0f, 1.0f, 1.0f);
            text = screen->texts_28[19];
            battle_wheel_emit(text, 0, 0, 0.001f * (f32)i + (-1.2f), battle_wheel_tilt_turn, 1.0f, 1.0f);
            text = screen->texts_28[18];
            battle_wheel_emit(text, 0, 0, 0.001f * (f32)(i + 1) + (-1.2f), 0.0f, 1.0f, 1.0f);

            if (MENU->selection_05 != -1) {
                alpha = 1.0f;
                battle_wheel_label_fade = alpha;
                text = screen->texts_28[MENU->selection_05 + 7];
                if (MENU->highlight_07 != 0) {
                    BATTLE_WHEEL_MENU_TASK_ENTRY0(text)->color_14 = 0xFFC8C8C8;
                    battle_wheel_emit(text, 0, 0, 0.001f * (f32)(i + 2) + (-1.2f), 0.0f, alpha, alpha);
                    battle_wheel_label_flash = 0;
                } else {
                    if (battle_wheel_label_flash >= 0 && battle_wheel_label_flash < 3) {
                        u8 red, green, blue, opacity;

                        shade = (3 - battle_wheel_label_flash) * 21 + 0xC0;
                        red = shade;
                        green = shade;
                        blue = 0xC0;
                        opacity = 0xFF;
                        BATTLE_WHEEL_MENU_TASK_ENTRY0(text)->color_14 = (opacity << 24) + (red << 16) + (green << 8) + blue;
                        battle_wheel_emit(text, 0, 0, 0.001f * (f32)(i + 2) + (-1.2f), 0.0f, alpha, alpha);
                    } else {
                        BATTLE_WHEEL_MENU_TASK_ENTRY0(text)->color_14 = 0xFFC8C8C8;
                        battle_wheel_emit(text, 0, 0, 0.001f * (f32)(i + 2) + (-1.2f), 0.0f, 1.0f, 1.0f);
                        battle_wheel_label_flash = 4;
                    }
                    battle_wheel_label_flash++;
                }
            } else {
                one = 1.0f;
                previous = battle_wheel_label_fade;
                level = previous - 0.33333334f;
                battle_wheel_label_flash = 0;
                battle_wheel_label_fade = level;
                battle_wheel_label_fade_in = one - level;
                if (MENU->selection_05 == -1) {
                    if (MENU->flags_00[battle_wheel_turn_from] == 0) {
                        alpha = 0.5f;
                    } else {
                        alpha = one;
                    }
                } else {
                    battle_wheel_label_fade = one;
                    alpha = 0.5f;
                }
                text = cursor;
                BATTLE_WHEEL_MENU_TASK_ENTRY0(cursor)->color_14 = 0xFFC8C8C8;
                battle_wheel_emit(text, 0, 0, 0.001f * (f32)(i + 2) + (-1.2f), 0.0f, alpha, level);
            }

            if (MENU->selection_05 == -1 || MENU->flags_00[MENU->selection_05] == 0) {
                one = 1.0f;
                battle_wheel_help_fade -= 0.33333334f;
                battle_wheel_help_fade_in = one - battle_wheel_help_fade;
                if (MENU->selection_05 == -1) {
                    if (MENU->flags_00[battle_wheel_turn_from] == 0) {
                        alpha = 0.5f;
                    } else {
                        alpha = one;
                    }
                } else {
                    battle_wheel_help_fade = one;
                    alpha = 0.5f;
                }
            } else {
                alpha = 1.0f;
                battle_wheel_help_fade = alpha;
            }
            battle_wheel_emit(screen->texts_28[14], 0, 0, 0.001f * (f32)(i + 3) + (-1.2f), 0.0f, alpha, battle_wheel_help_fade);

            if (battle_wheel_turn_direction != 0) {
                target = battle_wheel_turn_from + battle_wheel_turn_direction;
                if (target < 0) {
                    target += 7;
                } else if (target > 6) {
                    target -= 7;
                }
                if (MENU->flags_00[target] == 0) {
                    alpha = 0.5f;
                } else {
                    alpha = 1.0f;
                }
                battle_wheel_emit(screen->texts_28[17], 0, 0, 0.001f * (f32)(i + 4) + (-1.2f), 0.0f, alpha, battle_wheel_help_fade_in);
            }

            if (MENU->arrows_09 == 1) {
                switch (battle_wheel_turn_direction) {
                case 0:
                    blink = battle_wheel_blink;
                    if (blink > 1.0 || 0.0 > blink) {
                        battle_wheel_blink_direction *= -1;
                    }
                    battle_wheel_emit(screen->texts_28[15], 0, 1, -1.09f, 0.0f, 1.0f, blink);
                    battle_wheel_emit(screen->texts_28[16], 0, 1, -1.09f, 0.0f, 1.0f, battle_wheel_blink);
                    battle_wheel_blink += (f32)battle_wheel_blink_direction / 15.0f;
                    break;
                case 1:
                    battle_wheel_blink_direction = 1;
                    battle_wheel_blink = 1.0f;
                    battle_wheel_emit(screen->texts_28[16], 0, 1, -1.09f, 0.0f, 1.0f, battle_wheel_blink);
                    battle_wheel_blink = 0.0f;
                    break;
                case -1:
                    battle_wheel_blink_direction = 1;
                    battle_wheel_blink = 1.0f;
                    battle_wheel_emit(screen->texts_28[15], 0, 1, -1.09f, 0.0f, 1.0f, battle_wheel_blink);
                    battle_wheel_blink = 0.0f;
                    break;
                }
            } else {
                battle_wheel_blink_direction = -1;
                battle_wheel_blink = 0.0f;
            }
            battle_wheel_menu_mode = MENU->mode_08;
            if (skies_battle_buttons()) {
                battle_wheel_report(screen->texts_28, MENU); /* skies: --battle-buttons */
            }
        }
        if (current_battle_phase == 4) {
            battle_wheel_title_state = 0;
            battle_wheel_title_done = 0;
        }
        break;
    case 5:
        for (i = 0; i < 22; i++) {
            sprite_arena_release(screen->texts_28[i]);
        }
        screen->phase_19 = 0xFF;
        break;
    case 0xFF:
        screen->flags_18 |= 0x40;
        break;
    }
    skies_widescreen_pin(skies_pin);
}
#pragma STDC FP_CONTRACT DEFAULT /* skies: reset */

/* --- 0x80026B20: battle command wheel help texts --- */

/*
 * Departure from the decomp: the command menu
 * record is read through the host view that battle_command_menu_task allocates and battle_wheel_menu_task and
 * title_text_step read (availability pointer first, 0x10 host bytes) instead of retail byte
 * offsets, which read the selection from the pointer's upper bytes (0) and the
 * mode from the count; with the selection read as 0 the next-option text was never
 * chosen and battle_wheel_menu_task copied a null sprite group.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0009 (task header).
 *
 * Picks the selected command's help text (out0) and, while the wheel turns, the
 * caption (out1) and the help text of the option it turns to (out2).
 */

/* The command menu record (battle_command_menu_task): host layout, its availability pointer first,
 * so retail's +0x05 (selection) and +0x08 (mode) are at host +0x09 and +0x0C. */

/*
 * battle_wheel_menu_help_texts: picks the help texts the battle command wheel shows.
 *
 * Game: the text under the command wheel in battle: the selected command's help and, while
 *   the wheel turns, the next command's caption and help.
 * In: state (+0x24 names the command menu record: selection at host +0x09, mode at host
 *   +0x0C); the three text slots; selector, the turn direction (1 or -1); battle_wheel_turn_from (the
 *   option being turned from) and battle_wheel_title_done.
 * Out: nothing.
 * Side effects: stores text handles sprite_file_find_group(battle_menu_sprites, id) into the slots (help ids
 *   0x15..0x1C, captions 0x32..0x39).
 * Confirmed: read from code. Read at retail offsets the selection came out 0 and the mode 7,
 *   and battle_wheel_menu_task copied a null sprite group (the development notes, "A host-layout
 *   record read through one raw-offset view reads plausible values").
 */
void battle_wheel_menu_help_texts(SkiesTask *state, void **out0, void **out2,
                 void **out1, int selector) {
    switch ((*((BattleWheelMenuHelpTextsRecord **)TASK_SLOT0(state)))->field_05) {
    case 3:
        *out0 = sprite_file_find_group(battle_menu_sprites, 0x15);
        break;
    case 4:
        *out0 = sprite_file_find_group(battle_menu_sprites, 0x16);
        break;
    case 0:
        *out0 = sprite_file_find_group(battle_menu_sprites, 0x17);
        break;
    case 1:
        *out0 = sprite_file_find_group(battle_menu_sprites, 0x19);
        break;
    case 6:
        if (battle_wheel_title_done == 1 && (*((BattleWheelMenuHelpTextsRecord **)TASK_SLOT0(state)))->field_08 == 0) {
            *out0 = sprite_file_find_group(battle_menu_sprites, 0x1C);
        } else {
            *out0 = sprite_file_find_group(battle_menu_sprites, 0x1A);
        }
        break;
    case 5:
        *out0 = sprite_file_find_group(battle_menu_sprites, 0x18);
        break;
    case 2:
        *out0 = sprite_file_find_group(battle_menu_sprites, 0x1B);
        break;
    case -1:
    case 7:
    case 8:
    case 9:
    case 10:
    case 11:
    case 12:
    default:
        switch (battle_wheel_turn_from) {
        case 3:
            *out0 = sprite_file_find_group(battle_menu_sprites, 0x15);
            *out1 = sprite_file_find_group(battle_menu_sprites, 0x32);
            if (selector == 1) {
                *out2 = sprite_file_find_group(battle_menu_sprites, 0x16);
            } else if (selector == -1) {
                *out2 = sprite_file_find_group(battle_menu_sprites, 0x1B);
            }
            break;
        case 4:
            *out0 = sprite_file_find_group(battle_menu_sprites, 0x16);
            *out1 = sprite_file_find_group(battle_menu_sprites, 0x33);
            if (selector == 1) {
                *out2 = sprite_file_find_group(battle_menu_sprites, 0x18);
            } else if (selector == -1) {
                *out2 = sprite_file_find_group(battle_menu_sprites, 0x15);
            }
            break;
        case 0:
            *out0 = sprite_file_find_group(battle_menu_sprites, 0x17);
            *out1 = sprite_file_find_group(battle_menu_sprites, 0x34);
            if (selector == 1) {
                *out2 = sprite_file_find_group(battle_menu_sprites, 0x19);
            } else if (selector == -1) {
                if (battle_wheel_title_done == 1 && (*((BattleWheelMenuHelpTextsRecord **)TASK_SLOT0(state)))->field_08 == 0) {
                    *out2 = sprite_file_find_group(battle_menu_sprites, 0x1C);
                } else {
                    *out2 = sprite_file_find_group(battle_menu_sprites, 0x1A);
                }
            }
            break;
        case 1:
            *out0 = sprite_file_find_group(battle_menu_sprites, 0x19);
            *out1 = sprite_file_find_group(battle_menu_sprites, 0x36);
            if (selector == 1) {
                *out2 = sprite_file_find_group(battle_menu_sprites, 0x1B);
            } else if (selector == -1) {
                *out2 = sprite_file_find_group(battle_menu_sprites, 0x17);
            }
            break;
        case 6:
            if (battle_wheel_title_done == 1 && (*((BattleWheelMenuHelpTextsRecord **)TASK_SLOT0(state)))->field_08 == 0) {
                *out0 = sprite_file_find_group(battle_menu_sprites, 0x1C);
            } else {
                *out0 = sprite_file_find_group(battle_menu_sprites, 0x1A);
            }
            if (battle_wheel_title_done == 1 && (*((BattleWheelMenuHelpTextsRecord **)TASK_SLOT0(state)))->field_08 == 0) {
                *out1 = sprite_file_find_group(battle_menu_sprites, 0x39);
            } else {
                *out1 = sprite_file_find_group(battle_menu_sprites, 0x37);
            }
            if (selector == 1) {
                *out2 = sprite_file_find_group(battle_menu_sprites, 0x17);
            } else if (selector == -1) {
                *out2 = sprite_file_find_group(battle_menu_sprites, 0x18);
            }
            break;
        case 5:
            *out0 = sprite_file_find_group(battle_menu_sprites, 0x18);
            *out1 = sprite_file_find_group(battle_menu_sprites, 0x35);
            if (selector == 1) {
                if (battle_wheel_title_done == 1 && (*((BattleWheelMenuHelpTextsRecord **)TASK_SLOT0(state)))->field_08 == 0) {
                    *out2 = sprite_file_find_group(battle_menu_sprites, 0x1A);
                } else {
                    *out2 = sprite_file_find_group(battle_menu_sprites, 0x1C);
                }
            } else if (selector == -1) {
                *out2 = sprite_file_find_group(battle_menu_sprites, 0x16);
            }
            break;
        case 2:
            *out0 = sprite_file_find_group(battle_menu_sprites, 0x1B);
            *out1 = sprite_file_find_group(battle_menu_sprites, 0x38);
            if (selector == 1) {
                *out2 = sprite_file_find_group(battle_menu_sprites, 0x15);
            } else if (selector == -1) {
                *out2 = sprite_file_find_group(battle_menu_sprites, 0x19);
            }
            break;
        case 7:
        case 8:
        case 9:
        case 10:
        case 11:
        case 12:
        default:
            *out0 = sprite_file_find_group(battle_menu_sprites, 0x15);
            *out1 = sprite_file_find_group(battle_menu_sprites, 0x32);
            if (selector == 1) {
                *out2 = sprite_file_find_group(battle_menu_sprites, 0x19);
            } else if (selector == -1) {
                *out2 = sprite_file_find_group(battle_menu_sprites, 0x16);
            }
            break;
        }
        break;
    }
}

/* --- 0x80026FEC: step the title and loading screen text --- */

#pragma STDC FP_CONTRACT ON /* skies: on */

/*
 * title_text_step: step the title and loading screen text.
 *
 * Game: drives the text state machine and lays out and draws the seven rows and four fixed texts.
 * In: as the decompiled source.
 * Out: none.
 * Side effects: draws.
 * Confirmed: the decompiled source, which titles it so; not traced in a run
 */
s32 title_text_step(TitleTextStepScreen *screen, s32 *state)
{
    s32 result = 0;
    s32 i;
    TitleTextStepText *text;

    switch (*state) {
    case 0:
        battle_title_text_frames = 0;
        for (i = 0; i < 7; i++) {
            sprite_arena_release(screen->texts_28[i]);
        }
        screen->texts_28[0] = sprite_copy_draw_context_head(((TitleTextStepText * (*)(void *, u32))sprite_file_find_group)(battle_menu_sprites, 0x0D));
        screen->texts_28[1] = sprite_copy_draw_context_head(((TitleTextStepText * (*)(void *, u32))sprite_file_find_group)(battle_menu_sprites, 0x0F));
        screen->texts_28[2] = sprite_copy_draw_context_head(((TitleTextStepText * (*)(void *, u32))sprite_file_find_group)(battle_menu_sprites, 0x11));
        screen->texts_28[3] = sprite_copy_draw_context_head(((TitleTextStepText * (*)(void *, u32))sprite_file_find_group)(battle_menu_sprites, 0x0B));
        screen->texts_28[4] = sprite_copy_draw_context_head(((TitleTextStepText * (*)(void *, u32))sprite_file_find_group)(battle_menu_sprites, 0x0C));
        screen->texts_28[5] = sprite_copy_draw_context_head(((TitleTextStepText * (*)(void *, u32))sprite_file_find_group)(battle_menu_sprites, 0x0E));
        screen->texts_28[6] = sprite_copy_draw_context_head(((TitleTextStepText * (*)(void *, u32))sprite_file_find_group)(battle_menu_sprites, 0x10));
        battle_title_text_fade = 0.0f;
        *state = 1;
        break;
    case 1:
        sprite_arena_release(screen->texts_28[6]);
        screen->texts_28[6] = sprite_copy_draw_context_head(((TitleTextStepText * (*)(void *, u32))sprite_file_find_group)(battle_menu_sprites, 0x13));
        *state = 2;
        battle_title_text_fade += 0.1f;
        break;
    case 2:
        sprite_arena_release(screen->texts_28[6]);
        screen->texts_28[6] = sprite_copy_draw_context_head(((TitleTextStepText * (*)(void *, u32))sprite_file_find_group)(battle_menu_sprites, 0x14));
        battle_title_text_frames++;
        if (battle_title_text_frames > 10) {
            *state = 4;
        } else {
            *state = 3;
        }
        battle_title_text_fade += 0.1f;
        break;
    case 3:
        sprite_arena_release(screen->texts_28[6]);
        screen->texts_28[6] = sprite_copy_draw_context_head(((TitleTextStepText * (*)(void *, u32))sprite_file_find_group)(battle_menu_sprites, 0x08));
        screen->texts_28[6]->value_14 = ((TitleTextStepText * (*)(void *, u32))sprite_file_find_group)(battle_menu_sprites, 0x10)->value_14;
        screen->texts_28[6]->value_18 = ((TitleTextStepText * (*)(void *, u32))sprite_file_find_group)(battle_menu_sprites, 0x10)->value_18;
        *state = 1;
        battle_title_text_fade += 0.1f;
        break;
    case 4:
        sound_effect_play(0, 7, 0x35);
        sprite_arena_release(screen->texts_28[6]);
        screen->texts_28[6] = sprite_copy_draw_context_head(((TitleTextStepText * (*)(void *, u32))sprite_file_find_group)(battle_menu_sprites, 0x12));
        sprite_arena_release(screen->texts_28[13]);
        screen->texts_28[13] = sprite_copy_draw_context_head(((TitleTextStepText * (*)(void *, u32))sprite_file_find_group)(battle_menu_sprites, 0x39));
        result = 1;
        battle_title_text_fade += 0.1f;
        break;
    default:
        result = 1;
        break;
    }

    title_text_radial_layout(screen->texts_28, screen->menu_24->entry_00->count_04, battle_title_text_layout);
    for (i = 0; i < 7; i++) {
        text = screen->texts_28[i];
        if (screen->menu_24->entry_00->flags_00[i] == 0) {
            battle_wheel_emit(text, 0, 0, 0.001f * (f32)i + (-1.2f), battle_title_text_layout[i], 0.5f, 1.0f);
        } else {
            battle_wheel_emit(text, 0, 0, 0.001f * (f32)i + (-1.2f), battle_title_text_layout[i], 1.0f, 1.0f);
        }
    }
    battle_wheel_emit(screen->texts_28[20], 0, 0, -1.1880001f, 0.0f, 1.0f, 1.0f);
    battle_wheel_emit(screen->texts_28[21], 0, 0, -1.1880001f, 0.0f, 1.0f, 1.0f);
    battle_wheel_emit(screen->texts_28[19], 0, 0, 0.001f * (f32)i + (-1.2f), 0.0f, 1.0f, 1.0f);
    battle_wheel_emit(screen->texts_28[18], 0, 0, 0.001f * (f32)(i + 1) + (-1.2f), 0.0f, 1.0f, 1.0f);
    return result;
}
#pragma STDC FP_CONTRACT DEFAULT /* skies: reset */

/* --- 0x80027484: rebuild the title screen texts for modes 1 and 2 --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */

/*
 * title_text_rebuild_for_mode: rebuild the title screen texts for modes 1 and 2.
 *
 * Game: rebuilds the first count text handles from string 0x13 or 0x14, lays them out and draws.
 * In: as the decompiled source.
 * Out: none.
 * Side effects: draws.
 * Confirmed: the decompiled source, which titles it so; not traced in a run
 */
void title_text_rebuild_for_mode(TitleTextStepText **texts, s32 count, s32 mode) {
    f32 offsets[8];
    s32 i;

    switch (mode) {
    case 0:
    case 3:
        break;
    case 1:
        for (i = 0; i < count; i++) {
            sprite_arena_release(texts[i]);
            texts[i] = 0;
            texts[i] = sprite_copy_draw_context_head(sprite_file_find_group(battle_menu_sprites, 0x13));
        }
        title_text_radial_layout(texts, count, offsets);
        for (i = 0; i < 7; i++) {
            battle_wheel_emit(texts[i], 0, 0, 0.001f * (f32)i + (-1.2f), 0.0f, 1.0f, 1.0f);
        }
        battle_wheel_emit(texts[20], 0, 0, -1.1880001f, 0.0f, 1.0f, 1.0f);
        battle_wheel_emit(texts[21], 0, 0, -1.1880001f, 0.0f, 1.0f, 1.0f);
        battle_wheel_emit(texts[19], 0, 0, 0.001f * (f32)i + (-1.2f), 0.0f, 1.0f, 1.0f);
        battle_wheel_emit(texts[18], 0, 0, 0.001f * (f32)(i + 1) + (-1.2f), 0.0f, 1.0f, 1.0f);
    break;
    case 2:
        for (i = 0; i < count; i++) {
            sprite_arena_release(texts[i]);
            texts[i] = 0;
            texts[i] = sprite_copy_draw_context_head(sprite_file_find_group(battle_menu_sprites, 0x14));
        }
        title_text_radial_layout(texts, count, offsets);
        for (i = 0; i < 7; i++) {
            battle_wheel_emit(texts[i], 0, 0, 0.001f * (f32)i + (-1.2f), 0.0f, 1.0f, 1.0f);
        }
        battle_wheel_emit(texts[20], 0, 0, -1.1880001f, 0.0f, 1.0f, 1.0f);
        battle_wheel_emit(texts[21], 0, 0, -1.1880001f, 0.0f, 1.0f, 1.0f);
        battle_wheel_emit(texts[19], 0, 0, 0.001f * (f32)i + (-1.2f), 0.0f, 1.0f, 1.0f);
        battle_wheel_emit(texts[18], 0, 0, 0.001f * (f32)(i + 1) + (-1.2f), 0.0f, 1.0f, 1.0f);
    break;
    }
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x800277F4: lay the title texts out on an arc --- */

#define ANGLE(degrees) (182.04445f * (degrees))

#define STORE_ANGLE(index, degrees) \
    angle = ANGLE(degrees); \
    angles[index] = (f32)(s32)angle

static inline s32 title_text_radial_layout_units(f64 angle)
{
    return (s32)angle;
}

/*
 * title_text_radial_layout: lay the title texts out on an arc.
 *
 * Game: places the first count texts around the reference position, publishes seven row offsets
 *   and spins the texts three times by 30 degrees about (102, 381).
 * In: as the decompiled source.
 * Out: none.
 * Side effects: writes the layout.
 * Confirmed: the decompiled source, which titles it so; not traced in a run
 */
void title_text_radial_layout(TitleTextRadialLayoutEntry **entries, s32 count, f32 *angles)
{
    Mtx44 matrix;
    Vec3f source;
    Vec3f result;
    Vec3f axis;
    s32 i;
    s32 pass;
    f32 angle;
    s32 last;

    axis.x = 0.0f;
    axis.y = 0.0f;
    axis.z = 1.0f;
    for (i = 0; i < count; i++) {
        source.x = 67.0f;
        source.y = -46.0f;
        source.z = 0.0f;
        render_matrix_set_identity(matrix);
        render_matrix_rotate_about_axis(matrix, &axis, (s32)ANGLE(-30.0f * (f32)i));
        render_matrix_transform_point(matrix, &source, &result);
        entries[i]->x_14 = (result.x - source.x) + ((TitleTextRadialLayoutEntry * (*)(void *, s32))sprite_file_find_group)(battle_menu_sprites, 0xB)->x_14;
        entries[i]->y_18 = (result.y - source.y) + ((TitleTextRadialLayoutEntry * (*)(void *, s32))sprite_file_find_group)(battle_menu_sprites, 0xB)->y_18;
    }

    STORE_ANGLE(0, 0.0f);
    STORE_ANGLE(1, -180.0f);
    STORE_ANGLE(2, -360.0f);
    STORE_ANGLE(3, -540.0f);
    STORE_ANGLE(4, -720.0f);
    STORE_ANGLE(5, -900.0f);
    STORE_ANGLE(6, -1080.0f);

    for (pass = 0; pass < 3; pass++) {
        axis.x = 0.0f;
        axis.y = 0.0f;
        axis.z = 1.0f;
        for (i = 0; i < count; i++) {
            source.x = (19.0f + entries[i]->x_14) - 102.0f;
            source.y = (19.0f + entries[i]->y_18) - 381.0f;
            source.z = 0.0f;
            render_matrix_set_identity(matrix);
            render_matrix_rotate_about_axis(matrix, &axis, (s32)ANGLE(30.0f));
            render_matrix_transform_point(matrix, &source, &result);
            entries[i]->x_14 = 102.0f + (result.x - 19.0f);
            entries[i]->y_18 = 381.0f + (result.y - 19.0f);
        }
        STORE_ANGLE(0, -180.0f);
        STORE_ANGLE(1, -360.0f);
        STORE_ANGLE(2, -540.0f);
        STORE_ANGLE(3, -720.0f);
        STORE_ANGLE(4, -900.0f);
        STORE_ANGLE(5, -1080.0f);
        angle = ANGLE(-1260.0f);
        last = title_text_radial_layout_units(angle);
        angles[6] = (f32)last;
    }
}

/* --- 0x80027C04: party HP/MP gauge HUD task --- */

#define BATTLE_GAUGE_HUD_TASK_ENTRY0(sprite) ((BattleGaugeHudTaskAnim *)HOST((sprite)->anim_04))

/*
 * Departure from the decomp: its sprite
 * table (BattleGaugeHudTaskWork, 21 host pointers) is private to this task, so it is
 * allocated at sizeof(BattleGaugeHudTaskWork) instead of retail's 0x4C bytes (19 words),
 * which the host table overran. The task global party_gauge_hud_task is a task pointer
 * (battle_gauge_create_tasks stores task_set_task's result; config/retail_data.json lays it out as a
 * host pointer), so it is declared as one and cleared whole.
 * The icons are sprite groups (sprite.h), 0x1C retail bytes copied from the sprite
 * file by sprite_copy_draw_context_head, so their entries word (+0x04) is a guest address, read through
 * HOST(), and the origin stays at +0x14/+0x18.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0009 (task header).
 *
 * Loads the HUD sprites, then each frame draws every party member's portrait frame,
 * HP and MP gauges and numbers and the shared gauge; state 3 releases the sprites,
 * and 0xFF finishes the task and clears party_gauge_hud_task.
 */

#pragma STDC FP_CONTRACT ON /* retail: #pragma fp_contract on (decision 0013) */

/*
 * battle_gauge_hud_task: the field battle's spirit gauge task.
 * Game: the spirit gauge across the top of a field battle: the turning orb with the
 *   SP count and "/total", the bar with its fill and end cap, and the message that
 *   takes its place.
 * In: task (state_19; its sprites in work_24); the party's SP (party_spirit,
 *   party_gauge_animator).
 * Out: nothing.
 * Side effects: loads, draws and frees the gauge's sprites, as above. With
 *   --widescreen the gauge spans the wide frame: the orb and the bar's left end move
 *   to the left side, the cap to the right, and the bar stretches between them
 *   (skies_widescreen_pin_span over 128..600; port only, off by default); the
 *   message (the action's name in a banner, "Attack") stays centred. In a live battle
 *   with SKIES_LIVE=hud the gauge also shows where the game would show nothing
 *   (skies_live_battle_gauge_phase; port only, off by default).
 * Confirmed: the opening replay's first battle (frames 9048-9440) at 4:3, 16:9 and
 *   21:9; docs/widescreen.md "Edge pinning". The live hud: the deck battle of session
 *   35 (2026-12-07, docs/live-battles.md "Keeping the HUD up").
 */
void battle_gauge_hud_task(BattleGaugeHudTaskTask *task)
{
    const int skies_pin = skies_widescreen_pin_span(128.0f, 600.0f); /* skies: --widescreen edge pin */
    /* Stack-local 4x4 matrix, as in accepted point_back_along_rotation and map_cells_mark_visited; the
       matrix helpers use only its first three rows. */
    f32 matrix[4][4];
    Vec3f point;
    Vec3f out;
    Vec3f axis;
    s32 total;
    s32 count;
    s32 kind;
    s32 fill;
    s32 mode;
    s32 tens;
    s32 n; /* ones digit; the same local is the case-3 teardown index */
    u32 color;
    s32 i;
    u8 alpha;
    u8 red;
    u8 green;
    u8 blue;
    f32 over;
    f32 under;
    f32 value;
    f32 angle;
    f32 turn;
    f32 ratio;
    BattleMenuDrawWindowIcon *sprite; /* dial sprite, then the bar sprite */
    BattleGaugeHudTaskAnim *bar_anim;
    BattleMenuDrawWindowIcon *digit;
    s32 member;

    total = party_spirit->limit;
    count = party_spirit->display;
    switch (task->state_19) {
    case 0:
    case 0xFE:
        task->work_24 = arena_allocate_tracked(sizeof(BattleGaugeHudTaskWork));
        task->work_24->items[0] = sprite_copy_draw_context_head(sprite_file_find_group(battle_menu_sprites, 8));
        task->work_24->items[1] = sprite_copy_draw_context_head(sprite_file_find_group(battle_menu_sprites, 0));
        task->work_24->items[2] = sprite_copy_draw_context_head(sprite_file_find_group(battle_menu_sprites, 1));
        task->work_24->items[3] = sprite_copy_draw_context_head(sprite_file_find_group(battle_menu_sprites, 2));
        task->work_24->items[4] = sprite_copy_draw_context_head(sprite_file_find_group(battle_menu_sprites, 3));
        task->work_24->items[5] = sprite_copy_draw_context_head(sprite_file_find_group(battle_menu_sprites, 5));
        task->work_24->items[6] = sprite_copy_draw_context_head(sprite_file_find_group(battle_menu_sprites, 6));
        task->work_24->items[7] = sprite_copy_draw_context_head(sprite_file_find_group(battle_menu_sprites, 7));
        task->work_24->items[8] = sprite_copy_draw_context_head(sprite_file_find_group(battle_menu_sprites, 7));
        task->work_24->items[9] = sprite_copy_draw_context_head(sprite_file_find_group(battle_menu_sprites, 8));
        task->work_24->items[10] = sprite_copy_draw_context_head(sprite_file_find_group(battle_menu_sprites, 4));
        task->work_24->items[11] = sprite_copy_draw_context_head(sprite_file_find_group(battle_menu_sprites, 0x23));
        task->work_24->items[12] = sprite_copy_draw_context_head(sprite_file_find_group(battle_menu_sprites, 0x24));
        task->work_24->items[13] = sprite_copy_draw_context_head(sprite_file_find_group(battle_menu_sprites, 0x25));
        task->work_24->items[14] = sprite_copy_draw_context_head(sprite_file_find_group(battle_menu_sprites, 0x26));
        task->work_24->items[15] = sprite_copy_draw_context_head(sprite_file_find_group(battle_menu_sprites, 0x27));
        task->work_24->items[16] = sprite_copy_draw_context_head(sprite_file_find_group(battle_menu_sprites, 0x28));
        task->work_24->items[17] = sprite_copy_draw_context_head(sprite_file_find_group(battle_menu_sprites, 0x29));
        task->work_24->items[18] = sprite_copy_draw_context_head(sprite_file_find_group(battle_menu_sprites, 0x2A));
        task->work_24->items[19] = sprite_copy_draw_context_head(sprite_file_find_group(battle_menu_sprites, 0x2B));
        task->work_24->items[20] = sprite_copy_draw_context_head(sprite_file_find_group(battle_menu_sprites, 0x2C));
        i = 0;
        member = 0;
        while (member != -1 && i < 4) {
            member = (s8)((u8 *)&game_progress)[0x328 + i];
            i++;
        }
        battle_gauge_last_member = member == -1 ? i - 1 : i;
        battle_gauge_blink_direction = -1;
        battle_gauge_redraw = 1;
        party_gauge_animator.state_00 = 0;
        party_gauge_animator.total = party_spirit->limit;
        party_gauge_animator.value_08 = party_spirit->current;
        party_gauge_animator.count = party_spirit->display;
        task->value_20 = -1.3f;
        /* fall through */
    case 1:
        battle_gauge_blink = 1.0f;
        battle_gauge_dial_angle = -121.4f;
        battle_gauge_dial_turn = 0;
        task->work_24->items[0]->x_14 = 84.0f;
        task->work_24->items[0]->y_18 = 37.0f;
        battle_gauge_mode = battle_party_left_to_act;
        battle_gauge_kind = -1;
        task->state_19 = 2;
        break;
    case 2:
        value = party_spirit->current;
        mode = battle_party_left_to_act;
        /* skies: SKIES_LIVE=hud keeps the gauge up through a live battle's actions; the
         * phase is battle_frame_counter_phase's otherwise (port only, off by default). */
        switch (skies_live_battle_gauge_phase(battle_frame_counter_phase())) {
        case 0:
            value = battle_gauge_animate_value(&party_gauge_animator);
            battle_gauge_redraw = 1;
            break;
        case 1:
            battle_gauge_redraw = 0;
            break;
        case 2:
            value = battle_gauge_animate_value(&party_gauge_animator);
            battle_gauge_redraw = 1;
            break;
        case 3: {
            BattleGaugeHudTaskMessage *message = battle_log_message_step();
            f32 scale = text_style_get_depth();
            /* skies: --widescreen: the action banner under the gauge stays centred */
            const int skies_gauge_pin = skies_widescreen_pin(SKIES_PIN_NONE);

            text_style_set_depth(-1.199f);
            text_queue_at_position(0xE0, 0x27, message->text_0B);
            text_style_set_depth(scale);
            sprite_group_emit_battle_menu(sprite_file_find_group(battle_menu_sprites, 0x67), 0, 0, -1.2f, 0.0f, 1.0f, 1.0f);
            skies_widescreen_pin(skies_gauge_pin);
            battle_gauge_redraw = 0;
            break;
        }
        case 4:
            value = battle_gauge_animate_value(&party_gauge_animator);
            battle_gauge_redraw = 1;
            break;
        default:
            battle_gauge_redraw = 1;
            break;
        }

        kind = battle_selected_command_state();
        if (battle_gauge_kind != kind) {
            sprite_arena_release(task->work_24->items[9]);
            task->work_24->items[9] = 0;
            switch (kind) {
            case 3:
                task->work_24->items[9] = sprite_copy_draw_context_head(sprite_file_find_group(battle_menu_sprites, 0xB));
                break;
            case 1:
                task->work_24->items[9] = sprite_copy_draw_context_head(sprite_file_find_group(battle_menu_sprites, 0xF));
                break;
            case 4:
                task->work_24->items[9] = sprite_copy_draw_context_head(sprite_file_find_group(battle_menu_sprites, 0xC));
                break;
            case 5:
                task->work_24->items[9] = sprite_copy_draw_context_head(sprite_file_find_group(battle_menu_sprites, 0xE));
                break;
            case 0:
                task->work_24->items[9] = sprite_copy_draw_context_head(sprite_file_find_group(battle_menu_sprites, 0xD));
                break;
            case 6:
                if (battle_wheel_title_done == 1 && battle_selected_slot == 0) {
                    task->work_24->items[9] = sprite_copy_draw_context_head(sprite_file_find_group(battle_menu_sprites, 0x12));
                } else {
                    task->work_24->items[9] = sprite_copy_draw_context_head(sprite_file_find_group(battle_menu_sprites, 0x10));
                }
                break;
            case 2:
                task->work_24->items[9] = sprite_copy_draw_context_head(sprite_file_find_group(battle_menu_sprites, 0x11));
                break;
            case 7:
            case 8:
            case 9:
            case 10:
            case 11:
            case 12:
            default:
                task->work_24->items[9] = sprite_copy_draw_context_head(sprite_file_find_group(battle_menu_sprites, 0xB));
                break;
            }
        }
        battle_gauge_kind = kind;

        if (battle_gauge_mode != mode) {
            if (mode == 1) {
                battle_gauge_dial_turn = -1;
                battle_gauge_dial_angle = -121.4f;
                task->work_24->items[0]->x_14 = 84.0f;
                task->work_24->items[0]->y_18 = 37.0f;
            } else {
                battle_gauge_dial_turn = 1;
            }
        }

        sprite = task->work_24->items[0];
        axis.x = 0.0f;
        axis.y = 0.0f;
        axis.z = 1.0f;
        point.x = (19.0f + sprite->x_14) - 51.0f;
        point.y = (19.0f + sprite->y_18) - 57.0f;
        point.z = 0.0f;
        ((void (*)(void *))render_matrix_set_identity)(matrix);
        ((void (*)(void *, Vec3f *, s32))render_matrix_rotate_about_axis)(matrix, &axis, battle_gauge_dial_turn * -0xA4F);
        ((void (*)(void *, Vec3f *, Vec3f *))render_matrix_transform_point)(matrix, &point, &out);
        sprite->x_14 = 51.0f + (out.x - 19.0f);
        sprite->y_18 = 57.0f + (out.y - 19.0f);
        angle = -40.466667f * (f32)battle_gauge_dial_turn + battle_gauge_dial_angle;
        battle_gauge_dial_angle = angle;
        turn = (s32)(182.04445f * angle);
        if (-20.233334f + angle <= -121.4f || 0.0f <= angle - -20.233334f) {
            battle_gauge_dial_turn = 0;
            if ((s32)angle == 0) {
                battle_gauge_dial_angle = 0.0f;
            }
            if ((s32)battle_gauge_dial_angle == -121) {
                battle_gauge_kind = -1;
                battle_gauge_dial_angle = -121.4f;
            }
        }
        battle_gauge_mode = mode;

        fill = 500.0f * value / (f32)total;
        BATTLE_GAUGE_HUD_TASK_ENTRY0(task->work_24->items[4])->value_0C =
            BATTLE_GAUGE_HUD_TASK_ENTRY0(task->work_24->items[4])->base_04 + (f32)fill;
        task->work_24->items[9]->x_14 = task->work_24->items[0]->x_14;
        task->work_24->items[9]->y_18 = task->work_24->items[0]->y_18;
        if (battle_gauge_redraw == 1) {
            sprite_group_emit_battle_menu(task->work_24->items[9], 0, 0, -1.199f, turn, 1.0f, 1.0f);
            over = 500.0f * (f32)(s32)((f32)count - value);
            under = 500.0f * (value - (f32)(s32)(value - (f32)count));
            for (i = 0; i < 10; i++) {
                if (i != 9 && i != 0) {
                    if (i == 4) {
                        if (battle_gauge_last_member > battle_selected_slot) {
                            sprite = task->work_24->items[10];
                            bar_anim = BATTLE_GAUGE_HUD_TASK_ENTRY0(sprite);
                            sprite->x_14 = (f32)fill + ((BattleMenuDrawWindowIcon *)sprite_file_find_group(battle_menu_sprites, 3))->x_14;
                            fill = over / (f32)total;
                            bar_anim->value_0C = bar_anim->base_04 + (f32)fill;
                            if (fill < 0) {
                                bar_anim->color_14 = 0xB4FF6400;
                                if (battle_gauge_redraw == 1) {
                                    sprite_group_emit_battle_menu(task->work_24->items[10], 0, 1, -1.189f, 0.0f,
                                                1.0f, 1.0f);
                                }
                                fill = under / (f32)total;
                                BATTLE_GAUGE_HUD_TASK_ENTRY0(task->work_24->items[4])->value_0C =
                                    BATTLE_GAUGE_HUD_TASK_ENTRY0(task->work_24->items[4])->base_04 + (f32)fill;
                            }
                        }
                        sprite_group_emit_battle_menu(task->work_24->items[i], 0, 1, 0.001f * (f32)(i + 1) + -1.2f,
                                    0.0f, 1.0f, 1.0f);
                    } else {
                        sprite_group_emit_battle_menu(task->work_24->items[i], 0, 0, 0.001f * (f32)(i + 1) + -1.2f,
                                    0.0f, 1.0f, 1.0f);
                    }
                }
            }
        }

        if (battle_gauge_last_member > battle_selected_slot && count != (s32)value) {
            tens = count / 10;
            n = count % 10;
            if (battle_gauge_blink > 1.0 || 0.0 > battle_gauge_blink) {
                battle_gauge_blink_direction *= -1;
            }
            ratio = (f32)count / (f32)total;
            if (ratio > 0.5f) {
                alpha = 0xFA;
                blue = 0x20;
                red = (s32)(376.0f * (1.0f - ratio)) + 0x20;
                green = 0xFA - (s32)(100.0f * (1.0f - ratio));
            } else {
                alpha = 0xFA;
                blue = 0x20;
                red = (s32)(30.0f * -(2.0f * ratio - 1.0f)) + 0xDC;
                green = 200 - (s32)(168.0f * -(2.0f * ratio - 1.0f));
            }
            color = ((u32)alpha << 24) + ((u32)red << 16) + ((u32)green << 8) + blue;
            battle_gauge_blink += (f32)battle_gauge_blink_direction / 15.0f;
        } else {
            s32 whole;

            battle_gauge_blink = 1.0f;
            whole = value;
            ratio = value / (f32)total;
            battle_gauge_blink_direction = -1;
            tens = whole / 10;
            n = whole % 10;
            if (ratio > 0.5f) {
                alpha = 0xFA;
                blue = 0x20;
                red = (s32)(376.0f * (1.0f - ratio)) + 0x20;
                green = 0xFA - (s32)(100.0f * (1.0f - ratio));
            } else {
                alpha = 0xFA;
                blue = 0x20;
                red = (s32)(30.0f * -(2.0f * ratio - 1.0f)) + 0xDC;
                green = 200 - (s32)(168.0f * -(2.0f * ratio - 1.0f));
            }
            color = ((u32)alpha << 24) + ((u32)red << 16) + ((u32)green << 8) + blue;
        }
        if (tens != 0) {
            BattleMenuDrawWindowIcon *base = sprite_file_find_group(battle_menu_sprites, 0x23);

            digit = task->work_24->items[11 + tens];
            digit->x_14 = base->x_14;
            BATTLE_GAUGE_HUD_TASK_ENTRY0(task->work_24->items[11 + tens])->color_14 = color;
            if (battle_gauge_redraw == 1) {
                sprite_group_emit_battle_menu(task->work_24->items[11 + tens], 0, 0, -1.189f, 0.0f, 1.0f,
                            battle_gauge_blink);
            }
        }
        task->work_24->items[11 + n]->x_14 =
            16.0f + ((BattleMenuDrawWindowIcon *)sprite_file_find_group(battle_menu_sprites, 0x23))->x_14;
        BATTLE_GAUGE_HUD_TASK_ENTRY0(task->work_24->items[11 + n])->color_14 = color;
        if (battle_gauge_redraw == 1) {
            f32 scale;

            sprite_group_emit_battle_menu(task->work_24->items[11 + n], 0, 0, -1.189f, 0.0f, 1.0f, battle_gauge_blink);
            scale = text_style_get_depth();
            text_style_set_depth(-1.188f);
            text_queue_at_position(0x45, 0x28, "/");
            text_queue_number(0x51, 0x28, total, 0xC002);
            text_style_set_depth(scale);
        }
        break;
    case 3:
        for (n = 0; n < 0x13; n++) {
            sprite_arena_release(task->work_24->items[n]);
            task->work_24->items[n] = 0;
        }
        task->state_19 = 0xFF;
        /* fall through */
    case 0xFF:
        task->flags_18 |= 0x40;
        party_gauge_hud_task = 0;
        break;
    }
    skies_widescreen_pin(skies_pin);
}
#pragma STDC FP_CONTRACT DEFAULT /* skies: reset */

/* --- 0x80028B90: phase of a frame counter --- */

/* Phase of a frame counter: first below 39, second below 78 (or limit), third after. */
static inline s32 phase(s32 counter, s32 limit, s32 first, s32 second, s32 third)
{
    if (counter >= 0 && counter < 39) {
        return first;
    }
    if (counter >= 39 && counter < limit) {
        return second;
    }
    return third;
}

s32 battle_frame_counter_phase(void)
{
    BattleFrameCounterPhaseEntry *entry;
    s32 counter;

    switch (current_battle_phase) {
    case 1:
        return 0;
    case 4:
        entry = battle_log_message_step();
        if (entry == 0) {
            battle_frame_counter = 0;
            return 1;
        }
        counter = ++battle_frame_counter;
        if (entry->active_0A == 1) {
            switch (entry->kind_04) {
            case 9:
                return phase(counter, 78, 3, 2, 2);
            case 13:
                switch (item_records[entry->index_06].effect) {
                case 0x22:
                case 0x23:
                    return phase(counter, 78, 3, 2, 2);
                default:
                    if (battle_frame_counter >= 0 && battle_frame_counter < 78) {
                        return 3;
                    }
                    return 3;
                }
            case 12:
                switch (magic_records[entry->index_06].effect) {
                case 0x29:
                    return phase(counter, 117, 3, 3, 2);
                default:
                    return phase(counter, 78, 2, 4, 3);
                }
            default:
                return phase(battle_frame_counter, 78, 2, 4, 3);
            }
        }
        if (counter >= 0 && counter < 78) {
            return 3;
        }
        return 3;
    default:
        return 1;
    }
}

/* --- 0x80028DE4: steps the shared gauge animator party_gauge_animator (battle_gauge_animate_value) --- */

/* Steps the shared gauge animator party_gauge_animator (battle_gauge_animate_value); the float
   result is unused. */
void battle_gauge_step_animator(void) {
    battle_gauge_animate_value(((char *)&party_gauge_animator));
}

/* --- 0x80028E0C: requests a snap of the HUD gauge animation --- */

/*
 * Requests a snap of the HUD gauge animation: state 1 (running) -> 2,
 * which battle_gauge_animate_value handles by settling the display on the current value.
 */
void battle_gauge_request_snap(void) {
    if (((int *)&party_gauge_animator)[0] == 1) {
        ((int *)&party_gauge_animator)[0] = 2;
    }
}

/* --- 0x80028E28: animates the HUD gauge's displayed value toward the current value (stats +0x8) and returns it --- */

/*
 * Animates the HUD gauge's displayed value toward the current value
 * (stats +0x8) and returns it. State 0 initialises, 1 tracks/animates over
 * about 39 calls per change, 2 settles immediately (set by battle_gauge_request_snap).
 */
f32 battle_gauge_animate_value(BattleGaugeAnimateValueState *animator) {
    BattleParty *stats;
    f32 current;
    f32 step;
    f32 target;
    s32 target_int;
    f32 target_float;
    f32 difference;

    stats = party_spirit;
    animator->field_04 = stats->limit;
    stats = party_spirit;
    animator->field_08 = stats->current;
    stats = party_spirit;
    animator->field_0c = stats->display;

    switch (animator->state) {
    /* Initialise: display = settled = current value. */
    case 0:
        battle_gauge_animating = 0;
        battle_gauge_wait_frames = 0;
        battle_gauge_stepping = 0;
        battle_gauge_shown_value = animator->field_08;
        battle_gauge_target_value = animator->field_08;
        animator->state = 1;
        break;
    /* Track: detect a change, then step the display toward the current value. */
    case 1:
        target_int = (target = battle_gauge_target_value);
        target_float = target_int;
        /* Changed: step = (settled - current) / 39.0 (lbl_803484A4). */
        if (animator->field_08 != target_float) {
            difference = target - animator->field_08;
            battle_gauge_animating = 1;
            battle_gauge_value_difference = difference;
            battle_gauge_value_step = difference / 39.0f;
        }
        if (battle_gauge_animating == 1) {
            battle_gauge_wait_frames++;
        }
        /* Animation starts on the second call after a change. */
        if (battle_gauge_wait_frames > 1) {
            battle_gauge_stepping = 1;
        }
        if (battle_gauge_stepping == 1) {
            current = battle_gauge_shown_value - (step = battle_gauge_value_step);
            battle_gauge_shown_value = current;
            /* lbl_80348340 is 0.0: a positive step counts the display down. */
            if (step > 0.0f) {
                if (current <= animator->field_08) {
                    battle_gauge_value_step = 0.0f;
                    battle_gauge_target_value = animator->field_08;
                    battle_gauge_shown_value = animator->field_08;
                    battle_gauge_stepping = 0;
                    battle_gauge_wait_frames = 0;
                }
            } else {
                if (current >= animator->field_08) {
                    battle_gauge_value_step = 0.0f;
                    battle_gauge_target_value = animator->field_08;
                    battle_gauge_shown_value = animator->field_08;
                    battle_gauge_stepping = 0;
                    battle_gauge_wait_frames = 0;
                }
            }
        } else {
            battle_gauge_animating = 0;
        }
        break;
    /* Snap requested by battle_gauge_request_snap: settle immediately. */
    case 2:
        battle_gauge_value_step = 0.0f;
        battle_gauge_target_value = animator->field_08;
        battle_gauge_shown_value = animator->field_08;
        battle_gauge_stepping = 0;
        battle_gauge_wait_frames = 0;
        animator->state = 1;
        break;
    }

    animator->field_10 = battle_gauge_shown_value;
    return battle_gauge_shown_value;
}

/* --- 0x8002903C: requests shutdown of the HUD gauge task (state 3) and the party portrait task --- */

/*
 * Requests shutdown of the HUD gauge task (state 3) and the party
 * portrait task. Does nothing when the gauge task does not exist.
 */
void battle_gauge_request_shutdown(void) {
    BattleGaugeRequestShutdownState *state = (*(BattleGaugeRequestShutdownState * *)&party_gauge_hud_task);

    if (state != 0) {
        state->state = 3;
        battle_portrait_request_shutdown();
    }
}

/* --- 0x80029070: creates the party HP/MP gauge HUD task (battle_gauge_hud_task) and the party portrait model task --- */

/*
 * Creates the party HP/MP gauge HUD task (battle_gauge_hud_task) and the party
 * portrait model task.
 */
void battle_gauge_create_tasks(void) {
    party_gauge_hud_task = task_set_task(task_layer4, battle_gauge_hud_task);
    battle_portrait_create_task(portrait_model_file);
}

/* --- 0x800290A8: test mask bits of a status window --- */

/*
 * Returns whether actor slot `index` exists and has any `mask` bit set in
 * +0x3C. The disabled flag 0x40000000 is not checked.
 */
/*
 * battle_status_window_test_mask: test mask bits of a status window.
 *
 * Game: true when the window battle_status_windows[index] exists and mask & its +0x3C word is non-zero.
 * In: index (16-bit), mask (16-bit).
 * Out: 1 or 0.
 * Side effects: none.
 * Confirmed: read from the decompiled source; not traced in a run
 */
int battle_status_window_test_mask(int index_wide, int mask_wide) { s16 index = (s16)index_wide; u16 mask = (u16)mask_wide; /* skies: narrowed on entry, as on PowerPC */
    BattleStatusWindowTestMaskObj *obj = battle_status_windows[index];

    if (obj == 0) {
        return 0;
    }

    return (mask & obj->flags3C) != 0;
}

/* --- 0x800290E8: returns an actor slot's activity mode --- */

/*
 * Returns an actor slot's activity mode: -1 if empty or inactive, +0x44 if
 * non-zero, 3 if any of five status flag bits is set, else 0.
 */
s16 battle_slot_activity_mode(int index_wide) { s16 index = (s16)index_wide; /* skies: narrowed on entry, as on PowerPC */
    BattleSlotActivityModeObj *obj = ((BattleSlotActivityModeObj * *)&battle_status_windows)[index];
    s16 value;
    s32 flags;

    if (obj == 0) {
        return -1;
    }
    if (obj->active == 0) {
        return -1;
    }

    value = obj->value44;
    if (value != 0) {
        return value;
    }

    flags = obj->flags;
    if ((flags & 0x10000000) || (flags & 0x04000000) || (flags & 0x01000000) ||
        (flags & 0x00400000) || (flags & 0x00200000)) {
        return 3;
    }

    return 0;
}

/* --- 0x80029168: set a status window's pending sign and step --- */

/*
 * Departure from the decomp: battle_status_windows is an array of host pointers to the windows, so it is indexed
 * by element instead of by a retail 4-byte stride (`index * 4` bytes from the table
 * read the wrong slot, or half of one, for any index but 0).
 * Port rule: preserve retail ABI and data assumptions.
 *
 * Stores the sign of `value` as a mode in +0x1EE (0 zero, 1 negative, 2 positive) and
 * its magnitude in +0x14; states 3/4/6/8/10 also set flag 0x800000.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

/*
 * Stores the sign of `value` as a mode in +0x1EE (0 zero, 1 negative,
 * 2 positive) and its magnitude in +0x14; states 3/4/6/8/10 also set
 * flag 0x800000.
 */
void battle_status_window_set_pending_step(int index_wide, s32 value) {
    s16 index = (s16)index_wide; /* skies: narrowed on entry, as on PowerPC */
    BattleStatusWindowSetPendingStepObj **table = ((BattleStatusWindowSetPendingStepObj * *)&battle_status_windows);
    BattleStatusWindowSetPendingStepObj *obj = table[index];
    float abs_value;

    if (obj == 0) {
        return;
    }
    /* 0x40000000: slot disabled. */
    if (obj->flags & 0x40000000) {
        return;
    }

    if (value == 0) {
        obj->mode1EE = 0;
    } else {
        if (value < 0) {
            obj->mode1EE = 1;
        } else if (value > 0) {
            obj->mode1EE = 2;
        }
    }

    abs_value = __fabs((float)value);
    obj = table[index];
    obj->value14 = (s32)abs_value;

    obj = table[index];
    switch (obj->state) {
    case 3:
    case 4:
    case 6:
    case 8:
    case 10:
        obj->flags |= 0x800000;
        break;
    }
}

/* --- 0x8002923C: clear or latch mask bits on a status window --- */

/*
 * Mode 1 in states 1/2/6/8 latches the `mask` bits present in +0x3C into
 * +0x40 and flags the slot; every other case clears `mask` from +0x3C.
 */
/*
 * battle_status_window_clear_or_latch_mask: clear or latch mask bits on a status window.
 *
 * Game: mode 1 in states 1, 2, 6 and 8 latches the bits; otherwise clears them, as the decomp
 *   note.
 * In: index, mask (16-bit), mode.
 * Out: none.
 * Side effects: writes the window.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void battle_status_window_clear_or_latch_mask(int index_wide, int mask_wide, s32 mode) { s16 index = (s16)index_wide; u16 mask = (u16)mask_wide; /* skies: narrowed on entry, as on PowerPC */
    BattleStatusWindowClearOrLatchMaskObj *obj = ((BattleStatusWindowClearOrLatchMaskObj * *)&battle_status_windows)[index];

    if (obj == 0) {
        return;
    }
    /* 0x40000000: slot disabled. */
    if (obj->flags & 0x40000000) {
        return;
    }

    if (mode == 1) {
        switch (obj->state) {
        case 1:
        case 2:
        case 6:
        case 8:
            mask &= obj->flags3C;
            if (mask == 0) {
                return;
            }

            obj->flags40 |= mask;
            obj = ((BattleStatusWindowClearOrLatchMaskObj * *)&battle_status_windows)[index];
            obj->value6C = 0xFF;
            obj = ((BattleStatusWindowClearOrLatchMaskObj * *)&battle_status_windows)[index];
            obj->flags |= 0x08000000;
            return;
        default:
            obj->flags3C &= ~mask;
            return;
        }
    }

    obj->flags3C &= ~mask;
}

/* --- 0x800292F8: the status windows' flag, activity and state setters --- */

/*
 * Departure from the decomp: battle_status_windows is an array of host pointers to the windows, so
 * battle_status_window_clear_activity and battle_status_window_mark_active index it by element instead of by a retail 4-byte
 * stride (`index * 4` bytes from the table read the wrong slot, or half of one, for
 * any index but 0). The window view is battle_status_window_create_or_reset's host window: its owner task
 * compiles to host +0x1F8 here, as there.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009.
 *
 * battle_status_window_setters sets a mask in a window's blink words, battle_status_window_set_activity starts or ends its
 * fade, battle_status_window_set_state sets its state, battle_status_window_clear_all_activity and battle_status_window_clear_activity clear the activity of
 * every window or one, battle_status_window_mark_active marks one active and battle_status_window_exists tests a slot.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

/*
 * Sets `mask` in an actor slot's +0x3E and +0x3C (and flag 0x20000000 in
 * states 4/5); the setter counterpart of battle_status_window_clear_or_latch_mask.
 */
void battle_status_window_setters(int index_wide, int mask_wide) {
    s16 index = (s16)index_wide; u16 mask = (u16)mask_wide; /* skies: narrowed on entry, as on PowerPC */
    BattleStatusWindowSettersObj *obj = ((BattleStatusWindowSettersObj * *)&battle_status_windows)[index];

    if (obj == 0) {
        return;
    }
    /* 0x40000000: slot disabled. */
    if (obj->flags & 0x40000000) {
        return;
    }

    switch (obj->state) {
    case 4:
    case 5:
        obj->flags |= 0x20000000;
        break;
    }

    obj = ((BattleStatusWindowSettersObj * *)&battle_status_windows)[index];
    obj->flags3E |= mask;
    obj = ((BattleStatusWindowSettersObj * *)&battle_status_windows)[index];
    obj->flags3C |= mask;
}

/* --- 0x80029364: start or end a status window's activity --- */

/*
 * battle_status_window_set_activity: start or end a status window's activity.
 *
 * Game: mode 1 starts the activity (active 1, mode word 1, +0x6E to 0) if it is not active; mode 2
 *   ends it (mode word 2, +0x6E to 0xFF) if it is; mode 3 first flags the window 0x40000000 when
 *   active, or else sets its owner task's byte +0x19, then does as mode 2. Both store the two
 *   values at +0x46 and +0x48. looks up the window in battle_status_windows; does nothing for an empty
 *   slot or one flagged 0x40000000 (disabled).
 * In: the slot (16-bit), the mode (signed 8-bit), two values.
 * Out: none.
 * Side effects: writes the window, and for mode 3 its owner.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void battle_status_window_set_activity(int index_wide, int mode_wide, s32 value1, s32 value2) {
    /* skies: narrowed on entry, as on PowerPC */
    s16 index = (s16)index_wide;
    signed char mode = (signed char)mode_wide;
    BattleStatusWindowSettersObj *obj = ((BattleStatusWindowSettersObj * *)&battle_status_windows)[index];

    if (obj == 0) {
        return;
    }
    if (obj->flags & 0x40000000) {
        return;
    }

    switch (mode) {
    case 1:
        if (obj->active != 0) {
            return;
        }
        obj->active = 1;
        obj->mode44 = 1;
        obj->value6E = 0;
        obj->value46 = value1;
        obj->value48 = value2;
        return;
    case 3:
        if (obj->active == 1) {
            obj->flags |= 0x40000000;
        } else {
            ((BattleStatusWindowSetActivityOwner *)obj->owner)->active19 = 1;
        }
    case 2:
        if (obj->active != 1) {
            return;
        }
        obj->mode44 = 2;
        obj->value6E = 0xFF;
        obj->value46 = value1;
        obj->value48 = value2;
        return;
    default:
        return;
    }
}

/* --- 0x8002942C: set a status window's state --- */

/*
 * battle_status_window_set_state: set a status window's state.
 *
 * Game: stores the state; state 2 copies the member record's +0x14 value into the window's cached
 *   integer and float when it differs and battle_debug_root is clear, and state 9 sets flag
 *   0x02000000. looks up the window in battle_status_windows; does nothing for an empty slot or one
 *   flagged 0x40000000 (disabled).
 * In: the slot, the state (both 16-bit).
 * Out: none.
 * Side effects: writes the window.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void battle_status_window_set_state(int index_wide, int state_wide) {
    s16 index = (s16)index_wide; s16 state = (s16)state_wide; /* skies: narrowed on entry, as on PowerPC */
    BattleStatusWindowSettersObj *obj = ((BattleStatusWindowSettersObj * *)&battle_status_windows)[index];

    if (obj == 0) {
        return;
    }
    if (obj->flags & 0x40000000) {
        return;
    }

    obj->state = state;
    switch (state) {
    case 2:
        if (battle_debug_root == 0) {
            s32 value = ((SkiesBattleMember * *)&battle_members)[index]->hp;
            obj = ((BattleStatusWindowSettersObj * *)&battle_status_windows)[index];
            if (obj->value28 != value) {
                obj->value28 = value;
                obj = ((BattleStatusWindowSettersObj * *)&battle_status_windows)[index];
                obj->value20 = (float)value;
            }
        }
        break;
    case 9:
        obj = ((BattleStatusWindowSettersObj * *)&battle_status_windows)[index];
        obj->flags |= 0x02000000;
        break;
    }
}

/* --- 0x800294E8: clear the activity of all twelve status windows --- */

/*
 * battle_status_window_clear_all_activity: clear the activity of all twelve status windows.
 *
 * Game: clears active, the blink word +0x3E, the mode word +0x44 and +0x6E of every window that
 *   exists and is not disabled.
 * In: none.
 * Out: none.
 * Side effects: writes the windows.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void battle_status_window_clear_all_activity(void) {
    s32 i;

    for (i = 0; i < 12; i++) {
        BattleStatusWindowSettersObj *obj = ((BattleStatusWindowSettersObj * *)&battle_status_windows)[i];

        if (obj != 0 && !(obj->flags & 0x40000000)) {
            obj->active = 0;
            obj = ((BattleStatusWindowSettersObj * *)&battle_status_windows)[i];
            obj->flags3E = 0;
            obj = ((BattleStatusWindowSettersObj * *)&battle_status_windows)[i];
            obj->mode44 = 0;
            obj = ((BattleStatusWindowSettersObj * *)&battle_status_windows)[i];
            obj->value6E = 0;
        }
    }
}

/* --- 0x800295E0: clear one status window's activity --- */

/*
 * battle_status_window_clear_activity: clear one status window's activity.
 *
 * Game: clears active, the blink word +0x3E, the mode word +0x44 and +0x6E. looks up the window in
 *   battle_status_windows; does nothing for an empty slot or one flagged 0x40000000 (disabled).
 * In: the slot (16-bit).
 * Out: none.
 * Side effects: writes the window.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void battle_status_window_clear_activity(int index_wide) {
    s16 index = (s16)index_wide; /* skies: narrowed on entry, as on PowerPC */
    BattleStatusWindowSettersObj *obj;
    BattleStatusWindowSettersObj **table = ((BattleStatusWindowSettersObj * *)&battle_status_windows);

    obj = table[index];
    if (obj == 0) {
        return;
    }
    if (obj->flags & 0x40000000) {
        return;
    }
    obj->active = 0;
    table[index]->flags3E = 0;
    table[index]->mode44 = 0;
    table[index]->value6E = 0;
}

/* --- 0x8002962C: mark one status window active --- */

/*
 * battle_status_window_mark_active: mark one status window active.
 *
 * Game: sets active to 1, +0x6E to 0xFF and the mode word to 0. looks up the window in
 *   battle_status_windows; does nothing for an empty slot or one flagged 0x40000000 (disabled).
 * In: the slot (16-bit).
 * Out: none.
 * Side effects: writes the window.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void battle_status_window_mark_active(int index_wide) {
    s16 index = (s16)index_wide; /* skies: narrowed on entry, as on PowerPC */
    BattleStatusWindowSettersObj *obj;
    BattleStatusWindowSettersObj **table = ((BattleStatusWindowSettersObj * *)&battle_status_windows);

    obj = table[index];
    if (obj == 0) {
        return;
    }
    if (obj->flags & 0x40000000) {
        return;
    }
    obj->active = 1;
    table[index]->value6E = 0xFF;
    table[index]->mode44 = 0;
}

/* --- 0x80029678: whether a status window slot is occupied --- */

/*
 * battle_status_window_exists: whether a status window slot is occupied.
 *
 * Game: tests the slot of battle_status_windows.
 * In: the slot (16-bit).
 * Out: 1 or 0.
 * Side effects: none.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s32 battle_status_window_exists(int index_wide) {
    s16 index = (s16)index_wide; /* skies: narrowed on entry, as on PowerPC */
    return ((BattleStatusWindowSettersObj * *)&battle_status_windows)[index] != 0;
}

/* --- 0x8002969C: create or reset a member's battle status window --- */

/*
 * Departure from the decomp: the window keeps battle_member_find_secondary_texture's texture list (a host pointer) at retail
 * +0x74, where the host would align an 8-byte pointer to +0x78 and move the slots,
 * the owner and the kind past the 0x204 retail bytes; it is a guest address here
 * (decision 0008), so the slots keep retail +0xB0. The owner task (retail +0x1F4)
 * stays a host pointer, at host +0x1F8 where the other views of the window
 * (battle_name_label_place, battle_status_window_setters) put it, so the kind (retail +0x1F8) is at host +0x200 and
 * the retail tail +0x1FA..+0x203 at host +0x202..+0x20B: the window is allocated and
 * cleared at sizeof (0x210) instead of 0x204. Readers of +0x74 (battle_status_window_task, from its
 * C reference) read it with HOST().
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008; Decision 0009 (task header); Decision 0010.
 *
 * Allocates a status-window task (battle_status_window_task) and its window for an empty slot of
 * battle_status_windows, or clears the slot's window and reopens its task. Sets the window's
 * defaults, its gauge values from the member (battle_members) or 0xFF when battle_debug_root
 * is set, its texture list (battle_member_find_secondary_texture), its kind (party, enemy below 0x80, other),
 * the member index in its nine slots and the count of the other open windows.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

static inline void count_other_objects(BattleStatusWindowCreateOrResetObj *obj, int index_wide) {
    s16 index = (s16)index_wide; /* skies: narrowed on entry, as on PowerPC */
    s32 i;
    s32 self = index;
    BattleStatusWindowCreateOrResetObj **table;

    obj->other_count = 0;
    for (i = 0, table = ((BattleStatusWindowCreateOrResetObj * *)&battle_status_windows); i < 12; table++, i++) {
        if (i != self && *table != 0) {
            obj->other_count++;
        }
    }
}

void battle_status_window_create_or_reset(int index_wide) {
    s16 index = (s16)index_wide; /* skies: narrowed on entry, as on PowerPC */
    BattleStatusWindowCreateOrResetOwner *owner;
    BattleStatusWindowCreateOrResetObj *obj;
    float position[4];

    if (((BattleStatusWindowCreateOrResetObj * *)&battle_status_windows)[index] == 0) {
        owner = task_set_task(task_layer4, battle_status_window_task);
        arena_allocate_filled(&owner->obj, sizeof(BattleStatusWindowCreateOrResetObj), 0);
        ((BattleStatusWindowCreateOrResetObj * *)&battle_status_windows)[index] = owner->obj;
    } else {
        owner = ((BattleStatusWindowCreateOrResetObj * *)&battle_status_windows)[index]->owner;
        memset(owner->obj, 0, sizeof(BattleStatusWindowCreateOrResetObj));
        owner->active19 = 0;
    }

    obj = owner->obj;
    obj->owner = owner;
    obj->value4A = 0;
    obj->value8 = 1;
    obj->index = index;
    obj->active = 0;
    obj->value12 = 1;
    obj->valueC = -1.1f;
    obj->value6E = 0xFF;
    obj->flags &= ~0x40000000;

    if (battle_debug_root == 0) {
        obj->value2C = ((SkiesBattleMember * *)&battle_members)[index]->hp_max;
        obj->value28 = ((SkiesBattleMember * *)&battle_members)[index]->hp;
        obj->value20 = (float)((SkiesBattleMember * *)&battle_members)[index]->hp;
        obj->value68 = battle_character_height_above_position(index, position);
    } else {
        obj->value2C = 0xFF;
        obj->value28 = 0xFF;
        obj->value20 = 255.0f;
        obj->value68 = 10.0f;
    }

    obj->value18 = 0;
    obj->value1C = 0;
    obj->value74 = GUEST(battle_member_find_secondary_texture(index, &obj->value72));

    if (index < 4) {
        obj->kind = 1;
    } else if (battle_slot_characters[index] < 0x80) {
        obj->kind = 2;
    } else {
        obj->kind = 3;
    }

    obj->slots[0].index = index;
    obj->slots[1].index = index;
    obj->slots[2].index = index;
    obj->slots[3].index = index;
    obj->slots[4].index = index;
    obj->slots[5].index = index;
    obj->slots[6].index = index;
    obj->slots[7].index = index;
    obj->slots[8].index = index;

    count_other_objects(obj, index);
}
