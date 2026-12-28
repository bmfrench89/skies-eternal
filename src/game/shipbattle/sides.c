/*
 * sides: the ship battle gauge window, applying a side's damage, and setting up the two sides..
 */

#include "guest.h"
#include "language_text.h"
#include "ship_table.h"
#include "task.h"
#include "crew_entry.h"
#include "battle_data.h"
#include "loader.h"
#include "widescreen_pin.h" /* skies: --widescreen edge pins */
#include "ship_route.h"
#include "magic_record.h"
#include "item_record.h"
#include "crew_record.h"
#include "field_actor.h"
#include "textured_vertex.h"
#include "sprite.h"

typedef signed short s16;
typedef unsigned int u32;
typedef unsigned int skies_size_t;
typedef unsigned char u8;
typedef unsigned short u16;
typedef float f32;
typedef signed char s8;
typedef signed int s32;

typedef struct ShipGaugeWindowCreateInput {
    int field_00;
    int field_04;
    s16 slot;
    int field_0c;
    int field_10;
} ShipGaugeWindowCreateInput;

typedef struct ShipGaugeWindowCreateState {
    u32 flags;
    int field_04;
    int field_08;
    float field_0c;
    s16 slot_10;
    s16 field_12;
    char pad_14[0x4];
    int field_18;
    char pad_1c[0x4];
    float field_20;
    char pad_24[0x4];
    int field_28;
    int field_2c;
    int field_30;
    int field_34;
    char pad_38[0x12];
    s16 field_4a;
    char pad_4c[0x22];
    s16 field_6e;
    char pad_70[0x2];
    s16 field_72;
    GuestPtr field_74;
    char pad_78[0x3c];
    s16 slot_b4;
    char pad_b6[0x22];
    s16 slot_d8;
    char pad_da[0x22];
    s16 slot_fc;
    char pad_fe[0x22];
    s16 slot_120;
    char pad_122[0x22];
    s16 slot_144;
    char pad_146[0x22];
    s16 slot_168;
    char pad_16a[0x22];
    s16 slot_18c;
    char pad_18e[0x22];
    s16 slot_1b0;
    char pad_1b2[0x22];
    s16 slot_1d4;
    char pad_1d6[0x1e];
    SkiesTask *owner;    /* retail +0x1F4 */
    char tail_200[0x10];        /* retail +0x1F8..+0x203 */
} ShipGaugeWindowCreateState;

typedef struct ShipGaugeWindowRunPayload {
    u32 flags;
    int field_04;
    char pad_08[0x04];
    float field_0C;
    s16 field_10;
    s16 field_12;
    char pad_14[0x5E];
    s16 field_72;
    GuestPtr field_74;
    char pad_78[0x10];
    float field_88;
    float field_8C;
    char pad_90[0x08];
    GuestPtr field_98;
    char pad_9C[0x14C];
    float field_1E8;
    s16 field_1EC;
    char pad_1EE[0x0A];
    void *owner_1F8;            /* retail +0x1F4 */
    char pad_200[0x04];         /* retail +0x1F8 */
    s16 field_1FC;              /* retail +0x1FC */
} ShipGaugeWindowRunPayload;

typedef struct ResourceModel {
    unsigned char pad_00[0x20];
    GuestPtr model_20;
} ResourceModel;

typedef struct ShipGaugeSlotFadeStepState {
    char pad_00[0x04];
    int field_04;
    char pad_08[0x3C];
    s16 field_44;
    s16 field_46;
    s16 field_48;
    char pad_4A[0x24];
    s16 field_6E;
    char pad_70[0x4E];
    u8 field_BE;
    char pad_BF[0x23];
    u8 field_E2;
    char pad_E3[0x23];
    u8 field_106;
    char pad_107[0x23];
    u8 field_12A;
    char pad_12B[0x23];
    u8 field_14E;
    char pad_14F[0x23];
    u8 field_172;
    char pad_173[0x23];
    u8 field_196;
    char pad_197[0x23];
    u8 field_1BA;
    char pad_1BB[0x35];
    u8 field_1F0;
} ShipGaugeSlotFadeStepState;

typedef struct ShipGaugeSlotValueStepState {
    char pad_00[0x04];
    int field_04;
    char pad_08[0x0A];
    s16 field_12;
    int field_14;
    int field_18;
    char pad_1C[0x04];
    float field_20;
    float field_24;
    int field_28;
    int field_2C;
    char pad_30[0x04];
    int field_34;
    char pad_38[0x40];
    char field_78[0x16C];
    float field_1E4;
    char pad_1E8[0x06];
    s16 field_1EE;
} ShipGaugeSlotValueStepState;

typedef struct ShipGaugePayloadUpdateState {
    char pad_00[0x0C];
    float value_0C;
} ShipGaugePayloadUpdateState;

typedef struct ShipGaugePayloadUpdatePayload {
    char pad_00[0x10];
    s16 index_10;
    s16 state_12;
} ShipGaugePayloadUpdatePayload;

typedef struct ShipGaugePayloadBuildRecordsRecord {
    char pad_00[0x1A];
    s16 state_1A;
    char pad_1C[0x02];
    s16 mode_1E;
    char pad_20[0x02];
    u8 value_22;
} ShipGaugePayloadBuildRecordsRecord;

typedef struct ShipGaugePayloadBuildRecordsPayload {
    char pad_00[0x12];
    s16 state_12;
    char pad_14[0x28];
    u16 flags_3C;
    u16 flags_3E;
    u16 flags_40;
    char pad_42[0x2A];
    s16 value_6C;
    char pad_6E[0x2E];
} ShipGaugePayloadBuildRecordsPayload;

typedef struct ShipGaugeWindowDrawPortraitsContext {
    u32 words[10];
} ShipGaugeWindowDrawPortraitsContext;

typedef struct ShipGaugeWindowDrawPortraitsPayload {
    char pad_00[0x10];
    s16 field_10;
    char pad_12[0x60];
    s16 field_72;
    GuestPtr resource_74;
    char pad_78[0x178];
    u8 alpha_1f0;
} ShipGaugeWindowDrawPortraitsPayload;

typedef struct ShipListRefreshNameRowsCard {
    s8 kind_00;
    u8 pad_01[0x0F];
} ShipListRefreshNameRowsCard;

typedef struct ShipListRefreshNameRowsList {
    s16 count_00;
    u8 pad_02[0x0E];
    ShipListRefreshNameRowsCard cards_10[8];
} ShipListRefreshNameRowsList;

typedef struct ShipSideClassifyCardEntry {
    s8 kind_00;
    u8 pad_01[3];
    s8 sub_04;
    u8 pad_05[2];
    s8 flag_07;
    s16 id_08;
    u8 pad_0A[2];
    s32 value_0C;
} ShipSideClassifyCardEntry;

typedef struct ShipSideClassifyCardOwner {
    u8 pad_00[8];
    s32 value_08;
} ShipSideClassifyCardOwner;

typedef struct ResourceRecord
{
    void *object;
    u16 flags;
    u16 field6;
    int value, maximum, index;
} ResourceRecord;

typedef struct ResourceAmountEntry
{
    u8 rest[0x18];
    int pending;
} ResourceAmountEntry;

typedef struct ShipCommandSummaryFromListSlot {
    s32 value;
    u8 pad_04[0x18];
} ShipCommandSummaryFromListSlot;

typedef struct ShipCommandSummaryFromListResult {
    s32 result_00;
    s32 flag_04;
    s32 kind_08;
    u8 pad_0C[8];
    ShipCommandSummaryFromListSlot slots_14[4];
} ShipCommandSummaryFromListResult;

typedef struct ShipCommandSummaryFromListEntry {
    u8 pad_00[0x10];
    s8 kind_10;
    u8 pad_11[3];
    s8 sub_14;
    u8 pad_15;
    s8 value_16;
    s8 flag_17;
    s16 id_18;
} ShipCommandSummaryFromListEntry;

typedef struct ShipCommandSummaryFromListList {
    s16 count_00;
} ShipCommandSummaryFromListList;

typedef struct Entry {
    s8 type, side;
    char pad_02[2];
    s8 selector;
    char pad_05;
    s8 value;
    s8 attribute;
    s16 id;
    char pad_0A[6];
} Entry;

typedef struct Packet { s16 count; char pad_02[14]; Entry entries[1]; } Packet;

typedef struct Slot { int enabled, index, value, kind, locked; int unknown[2]; } Slot;

typedef struct Output { int category, index, value; int unknown[2]; Slot slots[4]; } Output;

typedef struct Globals { char pad_00[0x10E]; u8 locked; s8 first, second; } Globals;

/* The ship-battle command .data pool, host layout (config/data_layouts.json): the head,
 * ship_command_pool_head, is four party record indices (by crew index) and the item,
 * status and action name strings; the tail, ship_command_pool_tail, maps the ids
 * 0x1EA..0x1FA to card kinds and names each command kind. */
typedef struct ShipCommandPoolHead {
    s32 kind_index_00[4];               /* the party record index of each crew member, for ship_status_counter_positive */
    const char *item_names_10[25];
    const char *status_names_74[9];
    const char *action_names_98[3];
} ShipCommandPoolHead;

typedef struct ShipCommandPoolTail {
    s8 map_1EA_00[17];
    const char *fixed_names_14[9];
} ShipCommandPoolTail;

typedef struct TransitionEntry {
    s32 words[7];
} TransitionEntry;

typedef struct TransitionState {
    s32 enabled_00;
    s32 enabled_04;
    s32 state_08;
    u8 pad_0C[8];
    TransitionEntry entries[4];
} TransitionState;

typedef struct TransitionOwner {
    u8 pad_00[0x1E4];
    GuestPtr transition_1E4;
} TransitionOwner;

typedef struct TransitionObject {
    u8 pad_00[0x24];
    TransitionOwner *owner_24;
} TransitionObject;

typedef struct ShipCutInTimelineStepSlot {
    s32 active_00;
    u8 pad_04[0x18];
} ShipCutInTimelineStepSlot;

typedef struct ShipCutInTimelineStepSide {
    u8 pad_00[0x28];
    ShipCutInTimelineStepSlot slots_28[4];
} ShipCutInTimelineStepSide;

typedef struct ShipBattleSetupSidesActor {
    u8 pad_00[0x10];
    GuestPtr partner_10;
} ShipBattleSetupSidesActor;

typedef struct ShipBattleSetupSidesModel {
    u8 pad_00[0x1E4];
    GuestPtr actor_1E4;
} ShipBattleSetupSidesModel;

typedef struct ShipBattleSetupSidesObject {
    u8 pad_00[0x24];
    ShipBattleSetupSidesModel *model_24;
} ShipBattleSetupSidesObject;

typedef CrewEntry ResourceInfo;

typedef struct ShipRouteFileLoadFormatState {
    unsigned char pad_00[4];
    u32 value_04;
    s8 value_08;
} ShipRouteFileLoadFormatState;

typedef struct ShipRouteObjectSubmitNested {
    char pad_00[8];
    unsigned int object_08 /* guest address: void * */;
} ShipRouteObjectSubmitNested;

typedef struct ShipRouteObjectSubmitOwner {
    char pad_000[0x1D8];
    unsigned int nested_1D8 /* guest address: ShipRouteObjectSubmitNested * */;
} ShipRouteObjectSubmitOwner;

typedef struct ShipRouteSelectPointerRouteState {
    char pad_000[0x260];
    unsigned int route_260 /* guest address: void * */;
} ShipRouteSelectPointerRouteState;

typedef struct ShipScriptCommand27SetFlag10Owner {
    char pad_00[0x1d8];
    unsigned int state /* guest address: u32 * */;
} ShipScriptCommand27SetFlag10Owner;

typedef struct ShipScriptCommand10SelectAnimationOwner {
    char pad_00[0x1d8];
    GuestPtr state;
} ShipScriptCommand10SelectAnimationOwner;

_Static_assert(__builtin_offsetof(ShipGaugeWindowCreateState, slot_1d4) == 0x1D4, "the items keep retail layout");
_Static_assert(__builtin_offsetof(ShipGaugeWindowCreateState, owner) == 0x1F8, "battle_status_window_create_or_reset's host owner");
_Static_assert(sizeof(ShipGaugeWindowCreateState) == 0x210, "battle_status_window_create_or_reset's host window size");
_Static_assert(__builtin_offsetof(ShipGaugeWindowRunPayload, field_98) == 0x98, "retail +0x98");
_Static_assert(__builtin_offsetof(ShipGaugeWindowRunPayload, field_1E8) == 0x1E8, "retail +0x1E8");
_Static_assert(__builtin_offsetof(ShipGaugeWindowRunPayload, owner_1F8) == 0x1F8, "battle_status_window_create_or_reset's host owner");
_Static_assert(__builtin_offsetof(ShipGaugeWindowRunPayload, field_1FC) == 0x204, "retail +0x1FC after the host owner");
_Static_assert(__builtin_offsetof(ResourceModel, model_20) == 0x20, "a record's texture list is +0x20 (model_data.h)");
_Static_assert(__builtin_offsetof(ShipGaugeWindowDrawPortraitsPayload, alpha_1f0) == 0x1F0, "retail +0x1F0");
_Static_assert(__builtin_offsetof(ShipSideClassifyCardEntry, value_0C) == 0x0C, "the card's value word is retail +0x0C");
_Static_assert(sizeof(ShipSideClassifyCardEntry) == 0x10, "cards are 0x10 bytes (ship_list_refresh_name_rows)");
_Static_assert(__builtin_offsetof(ShipSideClassifyCardOwner, value_08) == 0x08, "the entry's value word is retail +0x08");
_Static_assert(sizeof(Entry) == 0x10, "a packet entry is 0x10 retail bytes");
_Static_assert(__builtin_offsetof(Packet, entries) == 0x10, "packet entries from +0x10");
_Static_assert(sizeof(Output) == 0x84, "the output is the aux block's 0x84 retail bytes");
_Static_assert(sizeof(ShipCommandPoolHead) == 312, "ship_command_pool_head's host size (config/data_layouts.json)");
_Static_assert(sizeof(ShipCommandPoolTail) == 96, "ship_command_pool_tail's host size (config/data_layouts.json)");
_Static_assert(sizeof(TransitionState) == 0x84, "the transition block's retail words (ship_command_packet_decode's view)");
_Static_assert(__builtin_offsetof(TransitionOwner, transition_1E4) == 0x1E4, "actor aux slot is retail +0x1E4");
_Static_assert(sizeof(TransitionOwner) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(TransitionObject, owner_24) == 0x28, "task slot 0 is at host +0x28 (task.h)");
_Static_assert(__builtin_offsetof(ShipBattleSetupSidesActor, partner_10) == 0x10, "aux block partner word is retail +0x10");
_Static_assert(__builtin_offsetof(ShipBattleSetupSidesModel, actor_1E4) == 0x1E4, "actor aux slot is retail +0x1E4");
_Static_assert(sizeof(ShipBattleSetupSidesModel) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(ShipBattleSetupSidesObject, model_24) == 0x28, "task slot 0 is at host +0x28 (task.h)");
_Static_assert(__builtin_offsetof(ShipScriptCommand10SelectAnimationOwner, state) == 0x1D8, "actor script state slot is retail +0x1D8");
_Static_assert(sizeof(ShipScriptCommand10SelectAnimationOwner) <= 0x270, "the actor payload is 0x270 bytes");

extern char ship_shared_model_file[];
extern char ship_side_card_error[];
extern char ship_transition_error[];
extern char ship_route_file_format[];
extern const u8 ship_item_records[];
extern void *ship_gauge_texture_names[];
extern ShipCommandPoolHead ship_command_pool_head;
extern s32 ship_entry_row_values[];
extern s8 ship_card_kinds[];
extern ShipCommandPoolTail ship_command_pool_tail;
extern void *ship_route_pointers[6];
extern void *ship_gauge_window_tasks[];
extern ShipGaugeWindowCreateState *ship_display_slots[];
extern char ship_list_name_rows[][0x18];
extern ShipTableScore ship_side_entries[];
extern CrewEntry ship_crew_entries[];
extern Globals script_byte_variables;
extern u32 event_flag_bits[];
extern ShipRouteFileLoadFormatState party_route;
extern void *ship_gauge_texture_file;
extern void *ship_battle_model;
extern void *ship_gauge_texture_list;
extern void *ship_gauge_textures;
extern s32 ship_transition_result;
extern s32 ship_name_rows_revealed;
extern s32 ship_name_rows_shown;
extern s32 ship_crew_hit_applied;
extern void* ship_ai_rules;
extern s32 ship_cut_in_started;
extern void *ship_side_aux_blocks[2];
extern ShipBattleSetupSidesObject *ship_side_objects[];
extern s32 ship_enemy_side_index;
extern s32 ship_party_side_index;
extern s32 ship_scoring_side;
extern s32 ship_acting_side;
extern ShipBattleTable *ship_battle_table;
extern s32 ship_round_running;
extern int ship_crew_entry_count;
extern ShipRouteRecord *ship_route_entry;
extern void *ship_selected_route;
extern int enemy_ship_id;
extern int party_ship_id;
extern int ship_route_entry_index;
extern s32 ship_view_side;
extern s32 ship_rounds_per_turn;
extern f32 ship_battle_clock_rate;
extern f32 ship_battle_clock;
extern char *field_directory;
extern SkiesTask *task_layer4;
extern const char ship_gauge_slot_value_step_format1[];
extern const char ship_gauge_slot_value_step_format2[];

extern void *field_record_spawned_object(u32 key);
extern s32 message_window_is_showing(void);
extern ResourceRecord *ship_crew_entry_find(int);
extern void *ship_status_gauge_get_mode(void);
extern void ship_status_gauge_start_animation(void);
extern void ship_status_gauge_set_target(s32 value);
extern void ship_status_gauge_set_current(s32 value);
extern void ship_status_gauge_set_maximum(s32 value);
extern void ship_status_hud_set_hide(s32 value);
extern void ship_party_slot_set_value(int index_wide, void *value);
extern void ship_party_slot_set_category(int slot, int kind);
extern void ship_party_slot_set_hidden(int slot, s32 hidden);
extern void ship_party_slot_set_label(int slot, void *value);
extern void ship_party_panel_set_hidden(s32 mode);
extern void ship_party_panel_request_shutdown(void);
extern u8 *ship_side_records(void);
extern u8 *ship_party_record(void);
extern void ship_round_pull_pending_records(void);
extern void ship_resolve_slot_after_play(s32 table, s32 side);
extern void ship_battle_apply_result(void* object);
extern void ship_battle_create_table(void* object);
extern int ship_status_counter_positive(int, int, int);
extern void ship_battle_start_hook_empty(void);
extern void ship_display_slot_set_target(s16, int);
extern void ship_display_slot_flash_or_remove_bits(s16, u16, int);
extern void ship_display_slot_add_status(s16, int);
extern void ship_display_slot_start_fade(s16, int, int, int);
extern void ship_display_slot_set_mode(s16, s16);
extern void ship_display_slot_hide(int slot);
extern void ship_display_slot_show(s16);
extern void actor_apply_animation_offset(void* object);
extern int draw_context_pop(int mode);
extern int draw_context_push(const ShipGaugeWindowDrawPortraitsContext *context);
extern void draw_context_init_default(ShipGaugeWindowDrawPortraitsContext *context);
extern void *file_load_whole(const char *text);
extern int file_exists_on_disc(const char *text);
extern SkiesLoader *loader_open_sync(const char *path);
extern s32 loader_load_sync(SkiesLoader *loader);
extern void loader_release(SkiesLoader *loader);
extern SpriteModel *model_load_with_textures(char *name);
extern f32 screen_depth_map_range(f32 value);
extern void debug_print_compiled_out(char *format, ...);
extern void *words_copy_block(u8 *destination, u8 *source, u32 count);
extern void arena_free_list0_clone(void *resource);
extern void *arena_allocate_tracked(skies_size_t size);
extern void route_object_draw_with_textures(void* object);
extern void route_update_detailed_draw_and_animate(void* object);
extern void route_update_detailed_draw_and_advance(void* object);
extern void route_update_simple_draw_and_animate(void* object);
extern void route_object_restart_frame_animation(void* route, s16 index_wide);
extern void route_object_draw_plain_wrapped(void* object);
extern void status_window_draw_layout(ShipGaugeWindowRunPayload *payload, void *model, s16 index);
extern void status_window_select_texture(void *table, s16 index);
extern int status_window_find_texture_by_prefix(void *table, const signed char *name);
extern void task_run_scheduler_pass(void);
extern SkiesTask *task_set_task(SkiesTask *manager, void (*callback)(SkiesTask *));
extern void texture_cache_release_list(void *resource, int mode);
extern void texture_cache_register_list(void *resource);
extern int fn_8025CB24(char *destination, const char *format, ...);
extern int fn_8025EF88(const char *, const char *);
extern double fn_802623AC(double value);
extern void primitive_textured_strip_2d(TexturedVertex *packet, int mode, int flags);
extern void render_texture_select_list(void *resource);
extern void *memset(void *dest, int value, skies_size_t count);

void ship_gauge_window_create(ShipGaugeWindowCreateInput *input);
void ship_gauge_window_run(SkiesTask *object);
void ship_gauge_window_effect_callback(void *object);
void ship_gauge_windows_shutdown(void);
void ship_shared_model_load(void);
void ship_gauge_slot_fade_step(SkiesTask *object);
void ship_gauge_slot_value_step(SkiesTask *object);
u8 ship_gauge_payload_update(SkiesTask *object);
u8 ship_gauge_payload_build_records(ShipGaugePayloadBuildRecordsPayload *payload, int mode);
void ship_gauge_window_draw_portraits(ShipGaugeWindowDrawPortraitsPayload *payload);
void ship_list_refresh_name_rows(s32 mode, s32 index, ShipListRefreshNameRowsList *list, s32 flag);
s32 ship_side_classify_card(s32 slot, ShipSideClassifyCardOwner *owner, ShipSideClassifyCardEntry *entry);
void string_centre_in_field(int width, char *destination, char *source);
void *ship_command_card_display_record(s32 side, s8 *card);
void ship_crew_subtract_hit(int mode);
void ship_side_apply_amount_and_status(int mode);
void ship_crew_status_flags(int selector);
void ship_display_slots_hide_all(void);
void ship_display_slots_rebuild(void);
void ship_cut_in_update_dispatch(void);
s32 ship_id_1e4_to_index(u32 identifier);
s32 ship_state_map_sparse(s32 value);
void ship_command_summary_from_list(ShipCommandSummaryFromListResult *out, ShipCommandSummaryFromListList *list);
void ship_command_packet_decode(Output *out, Packet *packet);
void ship_command_transition_step(s32 mode);
s32 ship_cut_in_timeline_step(s32 frame);
void ship_battle_setup_sides(void);
int ship_match_row_byte_3f_or_57(int selector, int index);
int ship_match_row_byte_3a_or_52(int side, int row_index);
void ship_side_entries_to_table(void);
void ship_subsystem_update_two_stages(void);
void ship_route_file_free(void);
void ship_route_file_load(void);
void ship_battle_distribute_results(void* object);
void ship_battle_allocate_state(void* object);
int ship_route_object_submit(ShipRouteObjectSubmitOwner* owner);
int ship_route_animation_start_first(ShipRouteObjectSubmitOwner* owner);
int ship_route_animation_start_second(ShipRouteObjectSubmitOwner* owner);
int ship_route_object_update_a(ShipRouteObjectSubmitOwner* owner);
int ship_route_object_update_b(ShipRouteObjectSubmitOwner* owner);
int ship_route_object_update_c(ShipRouteObjectSubmitOwner* owner);
void ship_route_select_pointer(FieldActor *owner, int route_id);
int ship_script_command_27_set_flag_10(ShipScriptCommand27SetFlag10Owner* owner, void* event);
int ship_script_command_10_select_animation(ShipScriptCommand10SelectAnimationOwner* owner, void* event);

/* --- 0x80158708: create a field status window, the ship battle gauge --- */

/*
 * Departure from the decomp: the window has the battle status window's host shape (battle_status_window_create_or_reset),
 * which status_window_draw_layout, ship_gauge_window_run and the effect tasks read: retail layout up to
 * +0x1F4, the owner task a host pointer at +0x1F8 (retail +0x1F4) and retail
 * +0x1F8..+0x203 at host +0x200..+0x20B, so it is allocated and cleared at sizeof
 * (0x210) instead of 0x204; the effect timer the effects write at host +0x204 was past
 * the retail size. The texture list (+0x74) is a guest address (decision 0008), as
 * the caller's input word already is (ship_route_entries_register copies it from ship_route_records).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008; Decision 0009 (task header).
 *
 * For a slot without a window: creates its task (ship_gauge_window_effect_callback) and window and records
 * the window in ship_display_slots; then sets the owner, the defaults, the gauge's maximum
 * and value (through float), the texture list and index and the slot in its nine
 * item records. For a slot that already has a window the task stays null and its
 * slot 0 is read through it, as in the decomp; ship_route_entries_register clears ship_display_slots first
 * (ship_shared_model_load).
 */

void ship_gauge_window_create(ShipGaugeWindowCreateInput *input) {
    SkiesTask *object = 0;
    ShipGaugeWindowCreateState *state;
    int value;
    float float_value;
    int int_value;
    float initial_float;

    if (ship_display_slots[input->slot] == 0) {
        object = task_set_task(task_layer4, ship_gauge_window_effect_callback);
        TASK_SLOT0(object) = arena_allocate_tracked(sizeof(ShipGaugeWindowCreateState));
        memset(((void *)TASK_SLOT0(object)), 0, sizeof(ShipGaugeWindowCreateState));
        ship_display_slots[input->slot] = ((void *)TASK_SLOT0(object));
    }

    state = ((void *)TASK_SLOT0(object));
    initial_float = -1.1f;
    state->owner = object;
    state->field_4a = 1;
    state->field_08 = 1;
    state->slot_10 = input->slot;
    state->field_04 = 0;
    state->field_12 = 1;
    state->field_0c = initial_float;
    state->field_6e = 0xff;
    state->field_2c = input->field_0c;

    value = input->field_10;
    state->field_30 = value;
    float_value = (float)value;
    int_value = (int)float_value;
    state->field_20 = float_value;
    state->field_28 = int_value;
    state->field_34 = int_value;
    state->field_18 = 0;
    state->field_74 = (GuestPtr)input->field_00;
    state->field_72 = input->field_04;
    state->slot_b4 = input->slot;
    state->slot_d8 = input->slot;
    state->slot_fc = input->slot;
    state->slot_120 = input->slot;
    state->slot_144 = input->slot;
    state->slot_168 = input->slot;
    state->slot_18c = input->slot;
    state->slot_1b0 = input->slot;
    state->slot_1d4 = input->slot;
}

/* --- 0x8015887C: run a field status window: the ship battle gauge that ship_gauge_window_create creates --- */

/*
 * Departure from the decomp: the window has the battle status window's host
 * shape (battle_status_window_create_or_reset), which status_window_draw_layout and the effect tasks read: retail layout up
 * to +0x1F4, so its texture list (+0x74) and the copy status_window_draw_layout draws (+0x98) are
 * guest addresses (decision 0008) copied as words, and the effect timer retail +0x1FC
 * is at host +0x204, behind the host owner pointer at +0x1F8; the decomp's `void *`
 * members moved +0x88 and every later field. The window is the task's slot 0 (host
 * +0x28, task.h).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008; Decision 0009 (task header).
 *
 * Counts the effect timer down while flag 0x200000 is set and clears flags 0x3FE00000
 * when it runs out; with the field's texture list (ship_battle_model) updates the highlight
 * (ship_gauge_payload_update) and the gauge (ship_gauge_slot_value_step); places the window (+0x88/+0x8C) by its
 * slot; and while visible fades it (ship_gauge_slot_fade_step), copies its height, texture list and
 * texture index for drawing and, with the list, draws it (status_window_draw_layout, ship_gauge_window_draw_portraits).
 *
 * ship_gauge_window_run: run a ship battle status window.
 * Game: the enemy ship's tag in a ship battle (its name and HP gauge, with a picture),
 *   on the side of the screen the enemy is on.
 * In: object, the window's task.
 * Out: nothing.
 * Side effects: as above. With --widescreen the window is drawn at the side of the
 *   wide frame it is on (left of x 320 or not; skies_widescreen_pin; port only, off by
 *   default).
 * Confirmed: the s35 replay's ship battles (frames 30665, right; 41806, left) at 4:3,
 *   16:9 and 21:9; docs/widescreen.md "Edge pinning".
 */

void ship_gauge_window_run(SkiesTask *object)
{
    ShipGaugeWindowRunPayload *payload = ((ShipGaugeWindowRunPayload *)TASK_SLOT0(object));
    int has_resource = 1;

    if (ship_battle_model == 0) {
        has_resource = 0;
    }

    if ((payload->flags & 0x00200000) != 0) {
        payload->field_1FC--;
        if (payload->field_1FC < 0) {
            payload->flags &= 0xC01FFFFF;
        }
    }

    if (has_resource != 0) {
        ship_gauge_payload_update(object);
    }

    if (payload->field_10 == 0) {
        payload->field_88 = 42.0f;
        payload->field_8C = 114.0f;
    } else {
        payload->field_88 = 502.0f;
        payload->field_8C = (float)(payload->field_10 * 40 + 74);
    }

    /* skies: --widescreen edge pin: the window to the side of the screen it is on */
    const int skies_pin = skies_widescreen_pin(payload->field_88 < 320.0f ? SKIES_PIN_LEFT : SKIES_PIN_RIGHT);

    if (has_resource != 0) {
        ship_gauge_slot_value_step(object);
    }

    if (payload->field_04 == 1) {
        ship_gauge_slot_fade_step(object);
        payload->field_1E8 = payload->field_0C;

        if (has_resource != 0) {
            payload->field_98 = payload->field_74;
            payload->field_1EC = payload->field_72;
            status_window_draw_layout(payload, ship_gauge_textures, payload->field_12);
            ship_gauge_window_draw_portraits(payload);
        }
    }
    skies_widescreen_pin(skies_pin);
}

/* --- 0x801589BC: the ship_gauge_window_create effect task's callback --- */

/*
 * Departure from the decomp: the task's slot 0 (its window) is at host +0x28, as the host header
 * (task.h) has it, where the decomp reads retail +0x24; the state (+0x19) and flag
 * (+0x18) bytes keep their retail offsets. The payload is the field status window
 * ship_gauge_window_create creates, in the battle status window's host shape (battle_status_window_create_or_reset): retail
 * layout up to +0x1F4, so its texture list (+0x74) is a guest address (decision 0008),
 * read as 32 bits and handed on as a host pointer; read as an 8-byte pointer it took
 * the window's text (+0x78) as its high half.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008; Decision 0009 (task header).
 *
 * State 0 registers the payload's texture list (+0x74, texture_cache_register_list) and moves to 1;
 * 1 runs the effect (ship_gauge_window_run). State 2 releases the list (texture_cache_release_list) and moves
 * to 3; 3 kills the task and clears its slot in ship_gauge_window_tasks.
 */

void ship_gauge_window_effect_callback(void *object) {
    u8 state;
    u8 *payload;

    state = ((SkiesTask *)object)->state;
    payload = (u8 *)((SkiesTask *)object)->slots[0];

    switch (state) {
    case 0:
        if (*(GuestPtr *)(payload + 0x74) != 0) {
            texture_cache_register_list(HOST(*(GuestPtr *)(payload + 0x74)));
        }
        ((SkiesTask *)object)->state = 1;
    case 1:
        ship_gauge_window_run(object);
        break;
    case 2:
        if (*(GuestPtr *)(payload + 0x74) != 0) {
            texture_cache_release_list(HOST(*(GuestPtr *)(payload + 0x74)), 1);
        }
        ((SkiesTask *)object)->state = 3;
    case 3: {
        s16 slot = *(s16 *)(payload + 0x10);

        ((SkiesTask *)object)->flags |= 0x40;
        ship_gauge_window_tasks[slot] = 0;
        break;
    }
    }
}

/* --- 0x80158A80: move the eight gauge objects to cleanup and release the shared model --- */

/*
 * ship_gauge_windows_shutdown: move the eight gauge objects to cleanup and release the shared model.
 *
 * Game: clears ship_battle_model and ship_gauge_textures, marks each object of ship_gauge_window_tasks state 2 and
 *   releases the resources.
 * In: none.
 * Out: none.
 * Side effects: writes the objects.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_gauge_windows_shutdown(void) {
    int i;

    ship_battle_model = 0;
    ship_gauge_textures = 0;
    ship_party_panel_request_shutdown();

    for (i = 0; i < 8; i++) {
        if (ship_gauge_window_tasks[i] != 0) {
            *((u8 *)ship_gauge_window_tasks[i] + 0x19) = 2;
        }
    }

    task_run_scheduler_pass();
    task_run_scheduler_pass();
    task_run_scheduler_pass();
    task_run_scheduler_pass();
    task_run_scheduler_pass();
    task_run_scheduler_pass();

    if (ship_gauge_texture_file != 0) {
        texture_cache_release_list(ship_gauge_texture_list, 1);
        ship_gauge_texture_list = 0;
        arena_free_list0_clone(ship_gauge_texture_file);
        ship_gauge_texture_file = 0;
    }
}

/* --- 0x80158B7C: load the shared model and clear the eight subsystem slots --- */

/*
 * Departure from the decomp: the model file model_load_with_textures returns keeps its retail layout with
 * guest addresses (model_data.h), so its records word (+0x04) and the first record's
 * texture list (+0x20) are read through HOST(); the decomp's view read 8 bytes at host
 * +0x08 and +0x20. ship_gauge_texture_list and ship_gauge_textures keep the texture list as a host
 * pointer, as their readers (ship_gauge_windows_shutdown, ship_gauge_window_run, ship_gauge_window_draw_portraits) take it.
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * Loads ship_shared_model_file into ship_gauge_texture_file and ship_battle_model, stores its first record's
 * texture list in ship_gauge_texture_list and ship_gauge_textures, registers the textures
 * (texture_cache_register_list) and clears the eight pointers of ship_display_slots.
 */

/* A model file's first record (model_data.h): the texture list at +0x20. */

/* A model file's header (model_data.h): the records at +0x04. */

void ship_shared_model_load(void) {
    SpriteModel *resource = model_load_with_textures(ship_shared_model_file);
    void *model;

    (*(SpriteModel * *)&ship_gauge_texture_file) = resource;
    (*(SpriteModel * *)&ship_battle_model) = resource;

    model = HOST(((ResourceModel *)HOST(resource->records_04))->model_20);
    ship_gauge_texture_list = model;
    ship_gauge_textures = model;
    texture_cache_register_list(model);

    ((void * *)&ship_display_slots)[0] = 0;
    ((void * *)&ship_display_slots)[1] = 0;
    ((void * *)&ship_display_slots)[2] = 0;
    ((void * *)&ship_display_slots)[3] = 0;
    ((void * *)&ship_display_slots)[4] = 0;
    ((void * *)&ship_display_slots)[5] = 0;
    ((void * *)&ship_display_slots)[6] = 0;
    ((void * *)&ship_display_slots)[7] = 0;
}

/* --- 0x80158BE8: advance a slot's fade and copy it to its channels --- */

/*
 * ship_gauge_slot_fade_step: advance a slot's fade and copy it to its channels.
 *
 * Game: steps the transition value and mirrors its byte across the slot's animation channels.
 * In: the object.
 * Out: none.
 * Side effects: writes the slot.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_gauge_slot_fade_step(SkiesTask *object)
{
    ShipGaugeSlotFadeStepState *state = ((ShipGaugeSlotFadeStepState *)TASK_SLOT0(object));

    if (state->field_44 == 0) {
        state->field_1F0 = 0xFF;
        return;
    } else if (state->field_48 > 0) {
        state->field_48--;
        if (state->field_44 == 1) {
            state->field_1F0 = 0;
        } else {
            state->field_1F0 = 0xFF;
        }
    } else if (state->field_44 == 1) {
        float amount = (float)fn_802623AC((float)(0x100 / state->field_46));
        state->field_6E = (s16)((float)state->field_6E + amount);
        if (state->field_6E >= 0xFF) {
            state->field_6E = 0xFF;
            state->field_44 = 0;
        }
    } else {
        float amount = (float)fn_802623AC((float)(0x100 / state->field_46));
        state->field_6E = (s16)((float)state->field_6E - amount);
        if (state->field_6E <= 0) {
            state->field_6E = 0;
            state->field_44 = 0;
            state->field_04 = 0;
        }
    }

    state->field_1F0 = (u8)state->field_6E;
    state->field_BE = (u8)state->field_6E;
    state->field_E2 = (u8)state->field_6E;
    state->field_106 = (u8)state->field_6E;
    state->field_12A = (u8)state->field_6E;
    state->field_14E = (u8)state->field_6E;
    state->field_172 = (u8)state->field_6E;
    state->field_196 = (u8)state->field_6E;
    state->field_1BA = (u8)state->field_6E;

    return;
}

/* --- 0x80158DB4: advance a slot's value toward its target and publish it --- */

/*
 * ship_gauge_slot_value_step: advance a slot's value toward its target and publish it.
 *
 * Game: steps the integer target, formats the mode text and publishes the normalised float.
 * In: the object.
 * Out: none.
 * Side effects: writes the slot.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_gauge_slot_value_step(SkiesTask *object)
{
    ShipGaugeSlotValueStepState *state = ((ShipGaugeSlotValueStepState *)TASK_SLOT0(object));

    if (state->field_28 != state->field_34) {
        if (state->field_18 == 0) {
            if (state->field_28 > state->field_34) {
                state->field_18 = 1;
            } else if (state->field_28 < state->field_34) {
                state->field_18 = 2;
            }

            {
                int delta = state->field_28 - state->field_34;
                float abs_delta;

                state->field_28 = state->field_34;
                abs_delta = __fabs((float)delta);
                state->field_24 = (float)(int)abs_delta / 20.0f;
            }
        }
    }

    switch (state->field_12) {
    case 3:
    case 4:
    case 6:
    case 8:
        if ((state->field_12 == 6 || state->field_12 == 8) && state->field_14 == 0) {
            fn_8025CB24(state->field_78, ship_gauge_slot_value_step_format1);
        } else {
            fn_8025CB24(state->field_78, ship_gauge_slot_value_step_format2, state->field_14);
        }
        goto update_value;
    case 10:
        goto mode_ten;
    case 5:
    case 7:
    case 9:
    default:
        goto default_mode;
    }

update_value:
    if (state->field_04 == 1) {
        if (state->field_18 == 1) {
            state->field_20 -= state->field_24;
            if (state->field_20 <= (float)state->field_34) {
                state->field_20 = (float)state->field_34;
                state->field_18 = 0;
            }
        } else if (state->field_18 == 2) {
            state->field_20 += state->field_24;
            if (state->field_20 >= (float)state->field_34) {
                state->field_20 = (float)state->field_34;
                state->field_18 = 0;
            }
        }
    }

    goto normalize;

mode_ten:
    fn_8025CB24(state->field_78, ship_gauge_slot_value_step_format2, state->field_14);
    state->field_1EE = 3;
    goto normalize;

default_mode:
    fn_8025CB24(state->field_78, ship_gauge_slot_value_step_format1);

normalize:
    state->field_1E4 = state->field_20 / (float)state->field_2C;
}

/* --- 0x80159020: advance one payload and publish its state value --- */

/*
 * ship_gauge_payload_update: advance one payload and publish its state value.
 *
 * Game: state 9 rebuilds with mode 0; otherwise mode 1, returning 0 for states 5, 3, 7 and 10.
 * In: the payload.
 * Out: as the decompiled source.
 * Side effects: writes the payload.
 * Confirmed: read from the decompiled source; not traced in a run
 */
u8 ship_gauge_payload_update(SkiesTask *object)
{
    ShipGaugePayloadUpdatePayload *payload = ((ShipGaugePayloadUpdatePayload *)TASK_SLOT0(object));
    ShipGaugePayloadUpdateState *state;
    u8 result;

    if (payload->state_12 != 9) {
        result = ship_gauge_payload_build_records(payload, 1);

        if (payload->state_12 == 5 || payload->state_12 == 3 ||
            payload->state_12 == 7 || payload->state_12 == 10) {
            return 0;
        }

        if (result) {
            state = ((ShipGaugePayloadUpdateState * *)&ship_display_slots)[payload->index_10];

            if (state != 0) {
                state->value_0C = -2.0f;
            }
        } else {
            state = ((ShipGaugePayloadUpdateState * *)&ship_display_slots)[payload->index_10];

            if (state != 0) {
                state->value_0C = -1.1f;
            }
        }

        return result;
    } else {
        ship_gauge_payload_build_records(payload, 0);
        return 0;
    }
}

/* --- 0x801590F4: build the payload's record list --- */

#define EMIT_RECORD(bit) \
    if ((flags & (1 << (bit))) != 0) { \
        record[count].state_1A = (bit); \
        if ((payload->flags_40 & (1 << (bit))) != 0) { \
            record[count].value_22 = (u8)payload->value_6C; \
            record[count].mode_1E = 2; \
        } else { \
            record[count].value_22 = 0xFF; \
            record[count].mode_1E = value; \
        } \
        count++; \
        if (count >= 8) { \
            return 8; \
        } \
    }

/*
 * ship_gauge_payload_build_records: build the payload's record list.
 *
 * Game: mode 0 emits the terminal state 11; other modes emit the flagged states 0 to 10 with their
 *   attribute mask and value.
 * In: payload, mode.
 * Out: none.
 * Side effects: writes the list at +0x9C.
 * Confirmed: read from the decompiled source; not traced in a run
 */
u8 ship_gauge_payload_build_records(ShipGaugePayloadBuildRecordsPayload *payload, int mode)
{
    ShipGaugePayloadBuildRecordsRecord *record = (ShipGaugePayloadBuildRecordsRecord *)((char *)payload + 0x9C);
    int value = 0;
    u8 count = 0;
    u16 flags;

    if (mode != 0) {
        if (payload->state_12 != 4 && payload->state_12 != 5) {
            flags = payload->flags_3C;
        } else {
            flags = payload->flags_3E;
            if (flags != 0) {
                value = 1;
            }
        }
        EMIT_RECORD(0)
        EMIT_RECORD(1)
        EMIT_RECORD(2)
        EMIT_RECORD(3)
        EMIT_RECORD(4)
        EMIT_RECORD(5)
        EMIT_RECORD(6)
        EMIT_RECORD(7)
        EMIT_RECORD(8)
        EMIT_RECORD(9)
        EMIT_RECORD(10)
    } else {
        record->state_1A = 11;
        record->value_22 = 0xFF;
        record->mode_1E = 3;
        count = 1;
    }

    {
        u8 i;
        for (i = count; i < 8; i++) {
            record[i].state_1A = -1;
        }
    }

    if (payload->value_6C <= 0) {
        payload->flags_40 = 0;
    }
    return count;
}

/* --- 0x80159610: draw a field status window's portrait quads --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Departure from the decomp: the window has the battle status window's host shape (battle_status_window_create_or_reset, see
 * ship_gauge_window_run), retail layout up to +0x1F4, so its texture list (+0x74) is a guest
 * address (decision 0008), handed on as a host pointer, and the alpha keeps retail
 * +0x1F0; the decomp's `void *` moved the alpha to host +0x1F8.
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * Inside a pushed render context, draws two quads placed by the window's slot: the
 * window's texture (its list and index, or the field list's ship_gauge_texture_names[2]), then
 * the field list's ship_gauge_texture_names[3] tinted 0xDCDCDC, both at the window's alpha.
 */

#pragma STDC FP_CONTRACT ON /* retail: #pragma fp_contract on (decision 0013) */
void ship_gauge_window_draw_portraits(ShipGaugeWindowDrawPortraitsPayload *payload)
{
    ShipGaugeWindowDrawPortraitsContext context;
    TexturedVertex packet;
    f32 first_plus;
    f32 second_plus;
    f32 first;
    f32 second;
    u32 color;
    s16 name_index;
    u8 name_index8;
    f32 alpha;
    f32 value_a978;
    f32 value_a974;

    draw_context_init_default(&context);
    if (draw_context_push(&context) == 0) {
        return;
    }

    if (payload->field_10 == 0) {
        first = 10.0f;
        first_plus = 114.0f;
    } else {
        first = 598.0f;
        first_plus = 40.0f * (f32)payload->field_10 + 74.0f;
    }

    second = 32.0f + first;
    second_plus = 32.0f + first_plus;

    if (payload->resource_74 != 0) {
        render_texture_select_list(HOST(payload->resource_74));
        status_window_select_texture(HOST(payload->resource_74), payload->field_72);
    } else {
        render_texture_select_list(ship_gauge_textures);
        name_index = (s16)status_window_find_texture_by_prefix(ship_gauge_textures, (const signed char *)ship_gauge_texture_names[2]);
        status_window_select_texture(ship_gauge_textures, name_index);
    }

    alpha = screen_depth_map_range(-2.0f);
    value_a974 = 0.0f;
    value_a978 = 0.5019608f;
    color = (u32)payload->alpha_1f0 | 0xFFFFFF00;
    packet.x_00 = first;
    packet.y_04 = first_plus;
    packet.u_0C = value_a974;
    packet.v_10 = value_a974;
    packet.x1 = first;
    packet.y1 = second_plus;
    packet.u1 = value_a974;
    packet.v1 = value_a978;
    packet.x2 = second;
    packet.y2 = first_plus;
    packet.u2 = value_a978;
    packet.v2 = value_a974;
    packet.x3 = second;
    packet.y3 = second_plus;
    packet.u3 = value_a978;
    packet.v3 = value_a978;
    packet.depth = alpha;
    packet.color = color;
    packet.depth1 = alpha;
    packet.color1 = color;
    packet.depth2 = alpha;
    packet.color2 = color;
    packet.depth3 = alpha;
    packet.color3 = color;
    primitive_textured_strip_2d(&packet, 4, 1);

    render_texture_select_list(ship_gauge_textures);
    name_index8 = (u8)status_window_find_texture_by_prefix(ship_gauge_textures, (const signed char *)ship_gauge_texture_names[3]);
    status_window_select_texture(ship_gauge_textures, (s16)name_index8);
    alpha = screen_depth_map_range(-1.5f);
    color = (u32)payload->alpha_1f0 | 0xDCDCDC00;
    packet.depth = alpha;
    packet.v1 = 1.0f;
    packet.u2 = 1.0f;
    packet.u3 = 1.0f;
    packet.v3 = 1.0f;
    packet.color = color;
    packet.depth1 = alpha;
    packet.color1 = color;
    packet.depth2 = alpha;
    packet.color2 = color;
    packet.depth3 = alpha;
    packet.color3 = color;
    primitive_textured_strip_2d(&packet, 4, 1);
    draw_context_pop(0);
}
#pragma STDC FP_CONTRACT DEFAULT /* retail: #pragma fp_contract reset (decision 0013) */
#pragma STDC FP_CONTRACT OFF

/* --- 0x8015983C: refresh a list's name rows --- */

/* Four 0x18-byte name buffers shared by both sides. */

/*
 * ship_list_refresh_name_rows: refresh a list's name rows.
 *
 * Game: for each card from the last slot down formats and shows the name (mode 1) or hides the
 *   row, as the decompiled source.
 * In: mode, index, list, flag.
 * Out: none.
 * Side effects: writes the rows.
 * Confirmed: the decompiled source, which titles it so; not traced in a run
 */
void ship_list_refresh_name_rows(s32 mode, s32 index, ShipListRefreshNameRowsList *list, s32 flag)
{
    char (*names)[0x18] = ship_list_name_rows;
    s32 slot;
    s32 i = 0;
    ShipListRefreshNameRowsCard *card = list->cards_10;
    s8 kind;
    char *name;
    s32 width;

    slot = list->count_00 + index * 4;
    slot = slot - 1;

    while (i < list->count_00) {
        if (mode == 1) {
            ship_party_panel_set_hidden(0);
            name = ship_command_card_display_record(index, card);
            width = 0x10;
            if (skies_language_fan_text()) {
                /* skies: language (decision 0058): a longer name whole, as far as the row holds it;
                 * ship_party_panel_task narrows its letters. */
                name = (char *)skies_language_string(name);
                for (width = 0; width < (s32)sizeof(names[i]) - 1 && name[width] != '\0';) {
                    width++;
                }
                if (width < 0x10) {
                    width = 0x10;
                }
            }
            string_centre_in_field(width, names[i], name);
            ship_party_slot_set_hidden(slot, 0);
            ship_party_slot_set_label(slot, names[i]);
            kind = ((s8 (*)(int, ShipListRefreshNameRowsList *, ShipListRefreshNameRowsCard *))ship_side_classify_card)((s8)slot, list, card);
            if ((kind == 2 || kind == 0) && flag == 0) {
                kind = -1;
            }
            ship_party_slot_set_category(slot, kind);
        } else {
            ship_party_panel_set_hidden(1);
            ship_party_slot_set_hidden(slot, 1);
        }
        card++;
        slot--;
        i++;
    }
}

/* --- 0x80159948: classify a side's card for the battle panel --- */

/*
 * Departure from the decomp: the side entries ship_side_entries[2] (0x90 bytes each; ship_battle_setup_sides copies them
 * from the ship-battle table's +0xA24) keep their retail layout, with 0x10-byte cards
 * from +0x10 (ship_list_refresh_name_rows steps a card at a time). The decomp declares the card's +0x0C
 * word and the entry's +0x08 word as `void *`, so on the host the card's value was read
 * eight bytes from +0x10, inside the next card, and the entry's from +0x08 over its +0x0C
 * busy word (ship_cut_in_timeline_step). Both are numbers (ship_party_slot_set_value stores the value as the party
 * slot's s32, drawn by ship_party_slot_marker_draw), read here as 32-bit words and passed in
 * ship_party_slot_set_value's `void *` parameter, whose low 32 bits it stores.
 * Port rule: preserve retail ABI and data assumptions; decision 0008 (see
 * the development notes).
 *
 * By card kind (4, 5, 1, 2, 7) and the card's +0x07 state, returns 0, 1 or -1, or
 * sets the panel slot's value from the card's +0x0C word (returning 2) or the entry's
 * +0x08 word (returning 3).
 */

static inline s32 flag_result(int flag_wide)
{ s8 flag = (s8)flag_wide; /* skies: narrowed on entry, as on PowerPC */
    if (flag == 0) {
        return 0;
    }
    if (flag == 4) {
        return 1;
    }
    return -1;
}

s32 ship_side_classify_card(s32 slot, ShipSideClassifyCardOwner *owner, ShipSideClassifyCardEntry *entry)
{
    s8 flag;
    s8 sub;
    s16 id;
    s32 result;
    u32 index;
    s32 kind;

    if (entry->kind_00 == 4) {
        flag = entry->flag_07;
        if (flag == 0) {
            return 0;
        }
        if (flag == 4) {
            return 1;
        }
        if (flag != 3) {
            ship_party_slot_set_value(slot, (void *)(__INTPTR_TYPE__)entry->value_0C);
            return 2;
        }
        sub = entry->sub_04;
        if (sub != 2) {
            debug_print_compiled_out(ship_side_card_error, sub);
        }
        return -1;
    }
    if (entry->kind_00 == 5) {
        result = ship_state_map_sparse(entry->id_08);
        if (result == 1) {
            flag = entry->flag_07;
            if (flag == 0) {
                return 0;
            }
            if (flag == 4) {
                return 1;
            }
            if (entry->id_08 == 4 || entry->id_08 == 5 || entry->id_08 == 2) {
                return -1;
            }
            ship_party_slot_set_value(slot, (void *)(__INTPTR_TYPE__)entry->value_0C);
            return 2;
        }
        if (result == 0xB || result == 0xC || result == 0xD) {
            return flag_result(entry->flag_07);
        }
        ship_party_slot_set_value(slot, (void *)(__INTPTR_TYPE__)owner->value_08);
        return 3;
    }
    if (entry->kind_00 == 1) {
        result = ship_id_1e4_to_index(entry->id_08);
        if (result != -1 || entry->id_08 == 0x1E0 || entry->id_08 == 0x1E1 || entry->id_08 == 0x1E2 || entry->id_08 == 0x1E3) {
            flag = entry->flag_07;
            if (flag == 0) {
                return 0;
            }
            if (flag == 4) {
                return 1;
            }
            ship_party_slot_set_value(slot, (void *)(__INTPTR_TYPE__)entry->value_0C);
            return 2;
        }
        index = entry->id_08 - 0x1EA;
        if (index >= 0x11) {
            kind = 1;
        } else {
            kind = ((s8 *)&ship_command_pool_tail)[index];
        }
        if (kind == 7 || (u32)(kind - 8) <= 1 || kind == 0xA) {
            ship_party_slot_set_value(slot, (void *)(__INTPTR_TYPE__)owner->value_08);
            return 3;
        }
        if (kind == 0xB || kind == 0xC || kind == 0xD) {
            if (entry->flag_07 == 0) {
                return 0;
            }
        }
        return -1;
    }
    if (entry->kind_00 == 2) {
        return -1;
    }
    if (entry->kind_00 == 7) {
        index = entry->id_08;
        index -= 7;
        if (index >= 0xF) {
            kind = 1;
        } else {
            kind = ship_card_kinds[index];
        }
        if (kind == 0xA) {
            ship_party_slot_set_value(slot, (void *)(__INTPTR_TYPE__)owner->value_08);
            return 3;
        }
        if (kind == 0xB) {
            if (entry->flag_07 == 0) {
                return 0;
            }
        }
        return -1;
    }
    return -1;
}

/* --- 0x80159C50: centre a string in a fixed-width field --- */

/*
 * string_centre_in_field: centre a string in a fixed-width field.
 *
 * Game: pads with half the spare width in spaces and copies the source.
 * In: destination, source, width.
 * Out: none.
 * Side effects: writes the destination.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void string_centre_in_field(int width, char *destination, char *source)
{
    int length = 0;
    int scan;
    int diff;
    int padding;
    int index;
    int output;

    for (scan = 0; scan < width + 1; scan++) {
        if (source[scan] == '\0') {
            break;
        }
        length++;
    }

    diff = width - length;
    padding = diff / 2;

    for (index = 0; index < padding; index++) {
        destination[index] = ' ';
    }

    output = index;
    for (; output < width && *source != '\0'; output++, source++) {
        destination[output] = *source;
    }

    destination[output] = '\0';
}

/* --- 0x80159D48: the display record of a battle command card --- */

/*
 * Departure from the decomp: the decomp read the ship-battle command pool through one void ** at retail
 * word offsets from ship_command_pool_head (status names at word 0x1D, action names at 0x26,
 * the fixed names at 0x35, which is ship_command_pool_tail + 0x14). On the host the pool's
 * symbols are laid out on their own with host pointers (config/data_layouts.json),
 * so the names are read by element from ship_command_pool_head's and ship_command_pool_tail's host
 * layouts.
 * Port rule: preserve retail ABI and data assumptions.
 *
 * Returns the card kind's fixed name (kind -1 reads as 8) when it has one; otherwise
 * kind 4 returns a 0x22-byte slot of the side's record or of the other record, kinds
 * 5, 7, 1 and 2 a record of magic_records, crew_records, ship_item_records or item_records
 * by the card's id, kind 6 the action name and kind 8 the status name for the clamped
 * id (recording the raw id in script_byte_variables + 0x113).
 */

/* The ship-battle command pool's head and tail (config/data_layouts.json): the
 * names are host pointers, so the tables are indexed by element. */

/* ship_side_records is defined `u8 *ship_side_records(void)`: it ignores the argument
   passed here and returns the base of its four 0x10C-byte records. */

void *ship_command_card_display_record(s32 side, s8 *card)
{
    u8 *records;
    u8 *other;
    s32 kind;
    s16 index;
    s16 raw;
    void *result;

    records = ((u8 * (*)(s32))ship_side_records)(side);
    other = ship_party_record();
    kind = card[0];
    if (kind == -1) {
        kind = 8;
    }
    result = ship_command_pool_tail.fixed_names_14[kind];
    if (result == 0) {
        if (kind == 4) {
            if (side == 1) {
                result = records + card[2] * 0x10C + card[5] * 0x22 + 0x60;
            } else {
                result = other + card[5] * 0x22 + 0x298;
            }
        } else if (kind == 5) {
            result = (void *)&magic_records[*(s16 *)(card + 8)];
        } else if (kind == 7) {
            result = (void *)&crew_records[*(s16 *)(card + 8)];
        } else if (kind == 1) {
            result = (void *)(ship_item_records + (*(s16 *)(card + 8) - 0x1E0) * 0x24);
        } else if (kind == 2) {
            result = (void *)&item_records[*(s16 *)(card + 8) - 0xF0];
        } else if (kind == 6) {
            index = *(s16 *)(card + 8);
            if (index < 0) {
                index = 0;
            } else if ((u32)index >= 3) {
                index = 2;
            }
            result = ship_command_pool_head.action_names_98[index];
        } else if (kind == 8) {
            raw = *(s16 *)(card + 8);
            index = raw;
            if (raw < 0) {
                index = 0;
            } else if ((u32)raw >= 9) {
                index = 8;
            }
            ((u8 *)&script_byte_variables)[0x113] = raw;
            result = ship_command_pool_head.status_names_74[index];
        }
    }
    return result;
}

/* --- 0x80159F28: subtract a hit from a ship's crew entry HP --- */

/*
 * Applies the side entry's damage (+0x0C) to a ship record, rebuilds its
 * status masks from counter kinds 2/3/8/12 and updates the ship's display slot.
 * Damage counterpart of ship_side_apply_amount_and_status.
 */
void ship_crew_subtract_hit(int mode)
{
    int amount, result;
    int slot, effect;
    ResourceRecord *record;
    ResourceAmountEntry *entry;
    u8 *base;
    u16 set, keep, clear;

    /* Side entry whose byte +0x11 equals mode, else entry 1 (0x90 bytes each). */
    base = ((u8 *)&ship_side_entries) + 0x90;
    if ((signed char)((u8 *)&ship_side_entries)[0x11] == mode)
        base = ((u8 *)&ship_side_entries);
    set = keep = clear = 0;
    if (mode == 0)
    {
        amount = -*(int *)(base + 0xC);
        record = ship_crew_entry_find(enemy_ship_id);
        entry = (ResourceAmountEntry *)(ship_side_records() + record->index * 0x10C);
        result = ship_status_counter_positive(1, ship_command_pool_head.kind_index_00[record->index], 2);
        if (result != 0)
            keep |= 0x400;
        if (result == 0)
            clear |= 0x400;
        result = ship_status_counter_positive(1, ship_command_pool_head.kind_index_00[record->index], 3);
        if (result != 0)
            keep |= 0x200;
        if (result == 0)
            clear |= 0x200;
        result = ship_status_counter_positive(1, ship_command_pool_head.kind_index_00[record->index], 8);
        if (result != 0)
            set |= 0x80;
        if (result == 0)
            clear |= 0x80;
        result = ship_status_counter_positive(1, ship_command_pool_head.kind_index_00[record->index], 12);
        if (result != 0)
            set |= 0x20;
        if (result == 0)
            /* Retail quirk: clears 0x80, not 0x20 (mode 1 uses 0x20). */
            clear |= 0x80;
        slot = 1;
    }
    else
    {
        amount = -*(int *)(base + 0xC);
        record = ship_crew_entry_find(party_ship_id);
        entry = (ResourceAmountEntry *)(ship_party_record() + 0x238);
        result = ship_status_counter_positive(0, 0, 2);
        if (result != 0)
            keep |= 0x400;
        if (result == 0)
            clear |= 0x400;
        result = ship_status_counter_positive(0, 0, 3);
        if (result != 0)
            keep |= 0x200;
        if (result == 0)
            clear |= 0x200;
        result = ship_status_counter_positive(0, 0, 8);
        if (result != 0)
            set |= 0x80;
        if (result == 0)
            clear |= 0x80;
        result = ship_status_counter_positive(0, 0, 12);
        if (result != 0)
            set |= 0x20;
        if (result == 0)
            clear |= 0x20;
        slot = 0;
    }
    if ((record->value += amount) < 0)
        record->value = 0;
    if (record->value <= 0 || entry->pending <= 0)
        entry->pending = 0;
    if (amount < 0 || set != (record->flags & 0xA0))
    {
        /* Effect code: 4 damage + status change, 3 damage, 5 status change, 1 none. */
        if (amount < 0 && set != (record->flags & 0xA0))
            effect = 4;
        else if (amount < 0 && set == (record->flags & 0xA0))
            effect = 3;
        else if (amount >= 0 && set != (record->flags & 0xA0))
            effect = 5;
        else
            effect = 1;
        if ((set & 0x80) != 0 && (set & 0x80) != (record->flags & 0x80))
        {
            ship_display_slot_add_status((s16)slot, 0x80);
            ship_display_slot_flash_or_remove_bits((s16)slot, clear, 0);
            record->flags &= keep;
            record->flags |= set;
        }
        else if ((set & 0x20) != 0 && (set & 0x20) != (record->flags & 0x20))
        {
            ship_display_slot_add_status((s16)slot, 0x20);
            ship_display_slot_flash_or_remove_bits((s16)slot, clear, 0);
            record->flags &= keep;
            record->flags |= set;
        }
        else
        {
            ship_display_slot_flash_or_remove_bits((s16)slot, clear, 0);
            record->flags &= keep;
            record->flags |= set;
            ship_display_slot_add_status((s16)slot, record->flags);
        }
        if (!(*(u32 *)(((u8 *)&event_flag_bits) + 0x88) & 0x40000000))
        {
            ship_display_slot_set_mode((s16)slot, (s16)effect);
            ship_display_slot_set_target((s16)slot, amount);
            ship_display_slot_show((s16)slot);
            ship_display_slot_start_fade((s16)slot, 2, 10, 60);
        }
    }
}

/* --- 0x8015A36C: add an amount to a side's resource and update its status effects --- */

/* The amount fields occupy 0x90-byte records in two groups. */
/*
 * ship_side_apply_amount_and_status: add an amount to a side's resource and update its status effects.
 *
 * Game: picks the resource and 0x90-byte amount record by mode, queries conditions 2, 3, 8 and 12,
 *   builds the status masks and clamps the value.
 * In: as the decompiled source.
 * Out: none.
 * Side effects: writes the side records.
 * Confirmed: the decompiled source, which titles it so; not traced in a run
 */
void ship_side_apply_amount_and_status(int mode)
{
    int amount, result;
    int slot, effect;
    ResourceRecord *record;
    u16 set, keep, clear;
    /* Initialize all status masks together before querying either mode. */
    set = keep = clear = 0;
    if (mode == 0)
    {
        amount = ship_battle_table->scores_124[ship_route_entry_index].value_08;
        record = ship_crew_entry_find(party_ship_id);
        ship_party_record();
        result = ship_status_counter_positive(0, 0, 2);
        if (result != 0)
            set |= 0x400;
        if (result == 0)
            clear |= 0x400;
        result = ship_status_counter_positive(0, 0, 3);
        if (result != 0)
            set |= 0x200;
        if (result == 0)
            clear |= 0x200;
        result = ship_status_counter_positive(0, 0, 8);
        if (result != 0)
            keep |= 0x80;
        if (result == 0)
            clear |= 0x80;
        result = ship_status_counter_positive(0, 0, 12);
        if (result != 0)
            keep |= 0x20;
        if (result == 0)
            clear |= 0x20;
        slot = 0;
    }
    else
    {
        amount = ship_battle_table->scores_5A4[ship_route_entry_index].value_08;
        record = ship_crew_entry_find(enemy_ship_id);
        ship_side_records();
        result = ship_status_counter_positive(1, ship_command_pool_head.kind_index_00[record->index], 2);
        if (result != 0)
            set |= 0x400;
        if (result == 0)
            clear |= 0x400;
        result = ship_status_counter_positive(1, ship_command_pool_head.kind_index_00[record->index], 3);
        if (result != 0)
            set |= 0x200;
        if (result == 0)
            clear |= 0x200;
        result = ship_status_counter_positive(1, ship_command_pool_head.kind_index_00[record->index], 8);
        if (result != 0)
            keep |= 0x80;
        if (result == 0)
            clear |= 0x80;
        result = ship_status_counter_positive(1, ship_command_pool_head.kind_index_00[record->index], 12);
        if (result != 0)
            keep |= 0x20;
        if (result == 0)
            clear |= 0x20;
        slot = 1;
    }
    if ((record->value += amount) > record->maximum)
        record->value = record->maximum;
    if (amount > 0 || set != (record->flags & 0x600))
    {
        if (amount > 0 && set != (record->flags & 0x600))
            effect = 4;
        else if (amount > 0 && set == (record->flags & 0x600))
            effect = 3;
        else if (amount <= 0 && set != (record->flags & 0x600))
            effect = 5;
        else
            effect = 1;
        if ((set & 0x400) != 0 && (set & 0x400) != (record->flags & 0x400))
        {
            ship_display_slot_add_status((s16)slot, 0x400);
            ship_display_slot_flash_or_remove_bits((s16)slot, clear, 0);
            record->flags &= keep;
            record->flags |= set;
        }
        else if ((set & 0x200) != 0 && (set & 0x200) != (record->flags & 0x200))
        {
            ship_display_slot_add_status((s16)slot, 0x200);
            ship_display_slot_flash_or_remove_bits((s16)slot, clear, 0);
            record->flags &= keep;
            record->flags |= set;
        }
        else
        {
            ship_display_slot_flash_or_remove_bits((s16)slot, clear, 0);
            record->flags &= keep;
            record->flags |= set;
            ship_display_slot_add_status((s16)slot, record->flags);
        }
        if (!(*(u32 *)(((u8 *)&event_flag_bits) + 0x88) & 0x40000000))
        {
            ship_display_slot_set_mode((s16)slot, (s16)effect);
            ship_display_slot_set_target((s16)slot, amount);
            ship_display_slot_show((s16)slot);
            ship_display_slot_start_fade((s16)slot, 2, 10, 60);
        }
    }
}

/* --- 0x8015A780: crew status flags --- */

/*
 * Departure from the decomp: the decomp
 * stores the flags as a halfword at the looked-up crew entry's retail +0x04, which on
 * the host is the upper half of the entry's 8-byte task pointer (crew_entry.h). The
 * first ship battle's first turn zeroed it, and the next lookup (ship_crew_entry_find) crashed
 * on the torn pointer. The flags go to the entry's flags field.
 * Port rule: preserve retail ABI and data assumptions.
 *
 * Otherwise the transformed decomp source.
 */

/*
 * ship_crew_status_flags: sets a ship's crew status flags from the ship-battle table.
 *
 * Game: in a ship battle, turns the status bits of slot ship_route_entry_index of ship_battle_table
 *   (+0x50 for the party, +0x68 for the enemy) into the ship's crew entry flags (0x400,
 *   0x200, 0x80, 0x20); what each bit shows is not traced.
 * In: selector, 0 for the party's ship (party_ship_id), else the enemy's (enemy_ship_id);
 *   reads the side index ship_route_entry_index.
 * Out: nothing.
 * Side effects: writes the crew entry's flags (ship_crew_entry_find's entry).
 * Confirmed: the Blackbeard replay's first turn: the retail halfword store at +0x04 tore
 *   the entry's host task pointer and the next lookup faulted at 0x92742508 (PR #91;
 *   the development notes "The first turn").
 */
void ship_crew_status_flags(int selector)
{
    s8 value;
    u16 flags = 0;
    CrewEntry *state;
    int index = ship_route_entry_index;

    if (selector == 0) {
        value = ship_battle_table->rows[index].sides[0].byte_16;
    } else {
        value = ship_battle_table->rows[index].sides[1].byte_16;
    }

    if (selector == 0) {
        state = ship_crew_entry_find(party_ship_id);
    } else {
        state = ship_crew_entry_find(enemy_ship_id);
    }

    if (value & 0x2) {
        flags |= 0x400;
    }
    if (value & 0x1) {
        flags |= 0x200;
    }
    if (value & 0x4) {
        flags |= 0x80;
    }
    if (value & 0x8) {
        flags |= 0x20;
    }

    state->flags_04 = flags;
}

/* --- 0x8015A844: hides every display slot (count ship_crew_entry_count) --- */

/*
 * Hides every display slot (count ship_crew_entry_count).
 */
void ship_display_slots_hide_all(void) {
    int slot = 0;

    while (slot < ship_crew_entry_count) {
        ship_display_slot_hide((s16)slot);
        slot++;
    }
}

/* --- 0x8015A888: rebuild the ship status display slots --- */

/*
 * Departure from the decomp: the decomp read ship_command_pool_head as void *[] and passed an element to ship_status_counter_positive's
 * int index. The table's first four words are those s32 indices and the names after
 * them are host pointers (config/data_layouts.json), so the index is read as the
 * s32 it is and ship_status_counter_positive is declared as it is defined.
 * Port rule: preserve retail ABI and data assumptions.
 *
 * For each ship_crew_entries entry, an inactive owner only makes the four discarded
 * ship_status_counter_positive(0, 0, kind) queries; an active one queries status kinds 2, 3, 8 and 0xC
 * for its party record (flags 0x400, 0x200, 0x80, 0x20) and takes the next display
 * slot (ship_display_slot_add_status, ship_display_slot_set_mode, ship_display_slot_show).
 */

/* The ship-battle command pool's head (config/data_layouts.json); the names after
 * the indices are host pointers. */

void ship_display_slots_rebuild(void)
{
    s32 i;
    s32 count;
    u16 flags;
    s32 slot;

    count = 0;
    for (i = 0; i < ship_crew_entry_count; i++) {
        flags = 0;
        if (ship_crew_entries[i].task_00->actor_24->id_17A == 0) {
            ship_status_counter_positive(0, 0, 2);
            ship_status_counter_positive(0, 0, 3);
            ship_status_counter_positive(0, 0, 8);
            ship_status_counter_positive(0, 0, 0xC);
        } else {
            if (ship_status_counter_positive(1, ship_command_pool_head.kind_index_00[ship_crew_entries[i].index_10], 2) != 0) {
                flags |= 0x400;
            }
            if (ship_status_counter_positive(1, ship_command_pool_head.kind_index_00[ship_crew_entries[i].index_10], 3) != 0) {
                flags |= 0x200;
            }
            if (ship_status_counter_positive(1, ship_command_pool_head.kind_index_00[ship_crew_entries[i].index_10], 8) != 0) {
                flags |= 0x80;
            }
            if (ship_status_counter_positive(1, ship_command_pool_head.kind_index_00[ship_crew_entries[i].index_10], 0xC) != 0) {
                flags |= 0x20;
            }
            slot = count + 1;
            count++;
            ship_display_slot_add_status(slot, flags);
            ((void (*)(s16, s32))ship_display_slot_set_mode)(slot, 1);
            ship_display_slot_show(slot);
        }
    }
}

/* --- 0x8015AA18: run one of two cut-in update paths --- */

/*
 * ship_cut_in_update_dispatch: run one of two cut-in update paths.
 *
 * Game: by resource availability and two global floats, as the decompiled source.
 * In: none.
 * Out: none.
 * Side effects: writes the state.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_cut_in_update_dispatch(void)
{
    s32 action;
    if (ship_selected_route == 0 || 0.0f == ship_battle_clock_rate) {
        if (message_window_is_showing() == 1) {
            ship_party_panel_set_hidden(1);
        }
    } else if ((action = ship_cut_in_timeline_step((s32)ship_battle_clock)) != 0) {
        ship_command_transition_step(action);
    }
}

/* --- 0x8015AA88: map ids 0x1E4 to 0x1E9 to internal indices --- */

/*
 * ship_id_1e4_to_index: map ids 0x1E4 to 0x1E9 to internal indices.
 *
 * Game: gives 23, 26, 2, 32, 4 and 20; others -1.
 * In: the id.
 * Out: the index.
 * Side effects: none.
 * Confirmed: read from the decompiled source; not traced in a run
 */
s32 ship_id_1e4_to_index(u32 identifier)
{
    s32 result = -1;

    if (identifier == 0x1E4) {
        result = 0x17;
    } else if (identifier == 0x1E5) {
        result = 0x1A;
    } else if (identifier == 0x1E6) {
        result = 2;
    } else if (identifier == 0x1E7) {
        result = 0x20;
    } else if (identifier == 0x1E8) {
        result = 4;
    } else if (identifier == 0x1E9) {
        result = 0x14;
    }

    return result;
}

/* --- 0x8015AAF0: map seven input states to output states --- */

/*
 * ship_state_map_sparse: map seven input states to output states.
 *
 * Game: 6 to 9 give 7 to 10; 0, 1 and 13 give 11, 12 and 13; others 1.
 * In: the state.
 * Out: the mapped state.
 * Side effects: none.
 * Confirmed: read from the decompiled source; not traced in a run
 */
s32 ship_state_map_sparse(s32 value)
{
    s32 result = 1;

    if (value == 6) {
        result = 7;
    } else if (value == 7) {
        result = 8;
    } else if (value == 8) {
        result = 9;
    } else if (value == 9) {
        result = 10;
    } else if (value == 0) {
        result = 11;
    } else if (value == 1) {
        result = 12;
    } else if (value == 13) {
        result = 13;
    }

    return result;
}

/* --- 0x8015AB68: fill a command summary from an action list --- */

/*
 * ship_command_summary_from_list: fill a command summary from an action list.
 *
 * Game: reads the 0x10-byte entries and fills the result, flag, kind and four 0x1C-byte slots.
 * In: summary, list.
 * Out: none.
 * Side effects: writes the summary.
 * Confirmed: the decompiled source, which titles it so; not traced in a run
 */
void ship_command_summary_from_list(ShipCommandSummaryFromListResult *out, ShipCommandSummaryFromListList *list)
{
    ShipCommandSummaryFromListEntry *entry;
    s32 i;
    ShipCommandSummaryFromListSlot *slots;
    s8 sub;
    s32 result;
    u32 index;
    u32 id;

    out->result_00 = 1;
    slots = out->slots_14;
    out->flag_04 = 1;
    out->kind_08 = 6;
    for (i = list->count_00 - 1, entry = (ShipCommandSummaryFromListEntry *)((s8 (*)[0x10])list + i); i >= 0; entry = (ShipCommandSummaryFromListEntry *)((s8 (*)[0x10])entry - 1), i--) {
        switch (entry->kind_10) {
        case 4:
            sub = entry->sub_14;
            if (sub == 0 || sub == 1) {
                if (entry->flag_17 != 4) {
                    slots[sub != 0].value = 2;
                }
            } else if (sub == 2) {
                if (entry->flag_17 == 3) {
                    slots[2].value = 2;
                } else {
                    slots[3].value = 3;
                }
            }
            break;
        case 5:
            out->result_00 = ship_state_map_sparse(entry->id_18);
            out->flag_04 = 1;
            out->kind_08 = entry->value_16;
            if (out->result_00 == 1 && entry->flag_17 != 4 && entry->flag_17 != 0) {
                slots[0].value = 2;
            }
            break;
        case 3:
            out->result_00 = 2;
            break;
        case 6:
            out->result_00 = 1;
            break;
        case 1:
            index = entry->id_18;
            index -= 0x1EA;
            if (index >= 0x11) {
                result = 1;
            } else {
                result = ((s8 *)&ship_command_pool_tail)[index];
            }
            out->result_00 = result;
            out->flag_04 = 1;
            out->kind_08 = entry->value_16;
            if (out->result_00 == 1 && entry->flag_17 != 4) {
                slots[0].value = 2;
            }
            break;
        case 2:
            id = entry->id_18;
            result = 0xF;
            if (id == 0xF4) {
                result = 0x12;
            } else if (id == 0xF5) {
                result = 0x13;
            } else if (id == 0xF6) {
                result = 0xF;
            }
            out->result_00 = result;
            out->flag_04 = 1;
            out->kind_08 = entry->value_16;
            break;
        case 7:
            index = entry->id_18;
            index -= 7;
            if (index >= 0xF) {
                result = 1;
            } else {
                result = ship_card_kinds[index];
            }
            out->result_00 = result;
            out->flag_04 = 1;
            out->kind_08 = entry->value_16;
            break;
        }
    }
}

/* --- 0x8015ADCC: decode a ship-battle command packet --- */

#define item_names ship_command_pool_head.item_names_10

#define map_7 ship_card_kinds

#define map_1EA ship_command_pool_tail.map_1EA_00

/*
 * Departure from the decomp. The
 * decomp unit includes a header generated from the retail image
 * (generated/battle_command_data.h) for the ship-battle command .data pool
 * 0x802E6F58..0x802E7050; the port has no such header, so the unit was a trap and the
 * first ship battle would stop on it. Here the pool's objects are read by label: on the
 * host ship_command_pool_head and ship_command_pool_tail are laid out on their own with the name tables
 * as host pointers (config/data_layouts.json), so the 25 item names are ship_command_pool_head's
 * elements from host +0x10 (as src/game/shipbattle/fn_80159D48.c reads its status and action
 * names) and map_1EA is ship_command_pool_tail's bytes; map_7 is ship_card_kinds's bytes in the
 * retail image (as src/game/shipbattle/fn_80159948.c reads both maps).
 * The packet (a side entry of ship_side_entries) and the output (the side's aux block in
 * ship_side_aux_blocks) keep retail layout and hold no pointers.
 * set_kind takes its 8-bit attribute as int and narrows it on entry.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0005 (retail data loaded from the disc, laid out by declared type);
 * Decision 0013.
 *
 * Walks the packet's entries from last to first and fills the command output and its
 * four slots: defaults category 1, index 1, value 6, and clears the shared lock byte in
 * script_byte_variables. Type 4 enables slot 0/1 or 2/3; type 5 is category 4 with the entry's
 * kind (ship_state_map_sparse) and records the id by side; type 1 is category 5 through map_1EA;
 * types 5 and 1 resolve an item's name index in item_names; types 3/6 set index 2 or
 * category 3; type 2 maps the special ids; type 7 is category 6 through map_7.
 */

/* The ship-battle command pool's head and tail, at their host layouts
 * (config/data_layouts.json): the names are host pointers. */

static inline int find_name_in(const char *const *names, const char *name) {
    u32 i;
    for (i = 0; i < 25; i++) {
        if (fn_8025EF88(names[i], name) == 0) return i;
    }
    return -1;
}
static inline int find_name(const char *const *names, s32 id) {
    return find_name_in(names, magic_records[id].name);
}
static inline void set_kind(Slot *slot, int attribute_wide) {
    s8 attribute = (s8)attribute_wide;
    if (attribute == 1) {
        slot->kind = 3;
        slot->locked = 1;
        script_byte_variables.locked = 1;
    } else if (attribute == 2) {
        slot->kind = 6;
        slot->locked = 1;
        script_byte_variables.locked = 1;
    } else {
        slot->kind = 7;
        slot->locked = 0;
    }
}
static inline int special_id(u32 id) {
    int result = 15;
    if (id == 0xF4) result = 18;
    else if (id == 0xF5) result = 19;
    else if (id == 0xF6) result = 15;
    return result;
}
static inline void select_item(Slot *slot, Entry *entry) {
    slot->enabled = 1;
    slot->index = find_name(item_names, entry->id);
    if (slot->index == -1) {
        slot->index = find_name(item_names, ship_id_1e4_to_index(entry->id));
    }
    slot->value = entry->value;
    set_kind(slot, entry->attribute);
}
static inline int kind_1EA(u32 id) {
    if ((id -= 0x1EA) >= 17) return 1;
    return map_1EA[id];
}
static inline int kind_7(u32 id) {
    if ((id -= 7) >= 15) return 1;
    return map_7[id];
}
void ship_command_packet_decode(Output *out, Packet *packet) {
    int i;
    Slot *slots = out->slots;
    out->category = 1;
    out->index = 1;
    out->value = 6;
    script_byte_variables.locked = 0;
    for (i = packet->count - 1; i >= 0; i--) {
        Entry *entry = &packet->entries[i];
        switch (entry->type) {
        case 4:
            if (entry->selector == 0 || entry->selector == 1) {
                Slot *slot;
                if (entry->attribute == 4) break;
                slot = &slots[entry->selector != 0];
                if (slot->locked == 1) break;
                slot->enabled = 1;
                slot->index = -1;
                slot->value = 6;
                set_kind(slot, entry->attribute);
            } else if (entry->selector == 2) {
                if (entry->attribute == 3) {
                    slots[2].enabled = 1;
                    slots[2].index = -1;
                    slots[2].value = 6;
                    slots[2].kind = 7;
                    slots[2].locked = 0;
                } else {
                    Slot *slot = &slots[3];
                    if (slot->locked == 1) break;
                    slot->enabled = 0;
                    slot->index = -1;
                    slot->value = 6;
                    set_kind(slot, entry->attribute);
                }
            }
            break;
        case 5:
            out->category = 4;
            out->index = ship_state_map_sparse(entry->id);
            out->value = entry->value;
            if (entry->side == 0) script_byte_variables.first = entry->id;
            else script_byte_variables.second = entry->id;
            if (entry->attribute != 4 && entry->attribute != 0 && out->index == 1) {
                select_item(slots, entry);
            }
            break;
        case 3: out->index = 2; break;
        case 6: out->category = 3; break;
        case 1:
            {
                out->category = 5;
                out->index = kind_1EA(entry->id);
                out->value = entry->value;
                if (entry->attribute != 4 && out->index == 1) {
                    select_item(slots, entry);
                }
            }
            break;
        case 2:
            out->category = 5;
            out->index = special_id(entry->id);
            out->value = entry->value;
            break;
        case 7:
            {
                out->category = 6;
                out->index = kind_7(entry->id);
                out->value = entry->value;
            }
            break;
        }
    }
}

/* --- 0x8015B358: step the ship-battle command transition --- */

/*
 * Departure from the decomp: the actor (a 0x270-byte payload, slot 0 of the task field_record_spawned_object returns) keeps its
 * retail layout, so its aux slot (+0x1E4) holds a guest address (guest.h), read through
 * HOST(), as ship_record_init reads it. The decomp read an 8-byte pointer at host +0x1E8.
 * The task's slot 0 is at host +0x28 (task.h), where the decomp's pointer after a 0x24
 * pad already lands.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header and actor layout).
 *
 * Mode 1 resets both sides' transition blocks (the record's object and object 0); modes
 * 2 and 4 prepare the active side's transition (ship_status_gauge_set_maximum and its siblings), update
 * the detailed-command display bytes and start that side's commands (ship_command_packet_decode);
 * modes 3 and 5 finish them (ship_command_summary_from_list). While a transition is pending, starts the
 * gauge once its mode reads 0.
 */

static inline s32 primary_code(s32 index, s32 selector)
{
    if (selector == 0) {
        return ship_battle_table->rows[index].sides[0].type_05;
    }
    return ship_battle_table->rows[index].sides[1].type_05;
}

static inline s32 secondary_code(s32 index, s32 selector)
{
    if (selector == 0) {
        return ship_battle_table->rows[index].sides[0].kind_00;
    }
    return ship_battle_table->rows[index].sides[1].kind_00;
}

static inline s32 selected_value(s32 index, s32 selector)
{
    if (selector == 0) {
        return ship_battle_table->rows[index].sides[0].index_06;
    }
    {
        return ship_battle_table->rows[index].sides[1].index_06;
    }
}

static inline void prepare_transition(s32 *result)
{
    s32 first;
    s32 second;

    ship_status_gauge_set_maximum(*(s16 *)(ship_party_record() + 6));
    first = ship_battle_table->rows[ship_route_entry_index].sides[0].cost_10;
    ship_status_gauge_set_current(first);
    second = ship_battle_table->scores_124[ship_route_entry_index].value_02;
    ship_status_gauge_set_target(first + second);
    if (second != 0 || secondary_code(ship_route_entry_index, ship_party_side_index) == 6) {
        ship_status_gauge_start_animation();
        ship_status_hud_set_hide(0);
        *result = 1;
    } else {
        *result = 0;
    }
}

static inline void update_detailed_ui(s32 index, s32 selector, s32 expected_side)
{
    if (primary_code(index, selector) == 3 &&
        secondary_code(index, selector) == 4) {
        ((u8 *)&script_byte_variables)[0x10C] = (u8)selected_value(index, selector);
        if (ship_acting_side == expected_side) {
            ((u8 *)&script_byte_variables)[0x10A] = 1;
        } else {
            ((u8 *)&script_byte_variables)[0x10A] = 3;
        }
    }
}

void ship_command_transition_step(s32 mode)
{
    s32 active;
    s32 i;
    s32 j;

    switch (mode) {
    case 1: {
        TransitionObject *objects[2];
        TransitionState *states[2];

        ship_transition_result = 0;
        ((u8 *)&script_byte_variables)[0x109] = 0;
        objects[0] = field_record_spawned_object(ship_route_entry->ship_id);
        if (objects[0] == 0) {
            debug_print_compiled_out(ship_transition_error, ship_route_entry->ship_id);
        }
        states[0] = (TransitionState *)HOST(objects[0]->owner_24->transition_1E4);
        objects[1] = field_record_spawned_object(0);
        if (objects[1] == 0) {
            debug_print_compiled_out(ship_transition_error, 0);
        }
        states[1] = (TransitionState *)HOST(objects[1]->owner_24->transition_1E4);

        for (i = 0; i < 2; i++) {
            states[i]->enabled_00 = 1;
            states[i]->enabled_04 = 1;
            states[i]->state_08 = 0;
            for (j = 0; j < 4; j++) {
                states[i]->entries[j].words[0] = 0;
                states[i]->entries[j].words[2] = 0;
                states[i]->entries[j].words[1] = 0;
                states[i]->entries[j].words[3] = 0;
                states[i]->entries[j].words[4] = 0;
                states[i]->entries[j].words[5] = 0;
                states[i]->entries[j].words[6] = 0;
            }
        }
        break;
    }

    case 2: {
        s32 result;

        if (ship_acting_side == 0) {
            if (ship_side_entries[ship_acting_side].value_02 == 0 &&
                secondary_code(ship_route_entry_index, ship_party_side_index) != 6) {
                result = 0;
            } else {
                prepare_transition(&result);
            }
            ship_transition_result = result;
            ((u8 *)&script_byte_variables)[0x109] = 1;
        } else {
            ((u8 *)&script_byte_variables)[0x109] = 3;
        }

        update_detailed_ui(ship_route_entry_index, ship_party_side_index, 0);
        ship_command_packet_decode(ship_side_aux_blocks[0], &ship_side_entries[0]);
        break;
    }

    case 3:
        if (ship_acting_side == 0) {
            ((u8 *)&script_byte_variables)[0x109] = 2;
        } else {
            ((u8 *)&script_byte_variables)[0x109] = 4;
        }
        if (primary_code(ship_route_entry_index, ship_party_side_index) == 3 &&
            secondary_code(ship_route_entry_index, ship_party_side_index) == 4) {
            if (ship_acting_side == 0) {
                ((u8 *)&script_byte_variables)[0x10A] = 2;
            } else {
                ((u8 *)&script_byte_variables)[0x10A] = 4;
            }
        }
        ship_command_summary_from_list(ship_side_aux_blocks[0], &ship_side_entries[0]);
        break;

    case 4: {
        s32 result;

        if (ship_acting_side == 1) {
            if (ship_side_entries[ship_acting_side].value_02 == 0 &&
                secondary_code(ship_route_entry_index, ship_party_side_index) != 6) {
                result = 0;
            } else {
                prepare_transition(&result);
            }
            ship_transition_result = result;
            ((u8 *)&script_byte_variables)[0x109] = 1;
        } else {
            ((u8 *)&script_byte_variables)[0x109] = 3;
        }

        update_detailed_ui(ship_route_entry_index, ship_enemy_side_index, 1);
        ship_command_packet_decode(ship_side_aux_blocks[1], &ship_side_entries[1]);
        break;
    }

    case 5:
        if (ship_acting_side == 1) {
            ((u8 *)&script_byte_variables)[0x109] = 2;
        } else {
            ((u8 *)&script_byte_variables)[0x109] = 4;
        }
        if (primary_code(ship_route_entry_index, ship_enemy_side_index) == 3 &&
            secondary_code(ship_route_entry_index, ship_enemy_side_index) == 4) {
            if (ship_acting_side == 1) {
                ((u8 *)&script_byte_variables)[0x10A] = 2;
            } else {
                ((u8 *)&script_byte_variables)[0x10A] = 4;
            }
        }
        ship_command_summary_from_list(ship_side_aux_blocks[1], &ship_side_entries[1]);
        break;
    }

    if (ship_transition_result == 1) {
        active = (s32)(__INTPTR_TYPE__)ship_status_gauge_get_mode();
        if (active == 0) {
            ship_status_hud_set_hide(1);
        }
        ship_transition_result = active;
    }
}

/* --- 0x8015BB58: step the two-sided cut-in timeline --- */

static inline s32 any_slot_active(ShipCutInTimelineStepSide *side)
{
    s32 active = 0;

    if (side->slots_28[0].active_00 != 0) {
        active = 1;
    } else if (side->slots_28[1].active_00 != 0) {
        active = 1;
    } else if (side->slots_28[2].active_00 != 0) {
        active = 1;
    } else if (side->slots_28[3].active_00 != 0) {
        active = 1;
    }
    return active;
}

/* Advances a two-sided battle cut-in timeline by frame and returns the phase
   entered on this frame (1 start, 2 intro, 3 first side, 4 middle, 5 second
   side, 0 otherwise). During each side's window it holds the cut-in for 60
   frames (hurrying after 30 frames, on any active slot or story bit 0 of word
   0x3A), and once the side finishes (near its end or when a slot or the story
   bit demands it) clears the bit, sets script_byte_variables[0x109] to 6/5 and calls
   ship_crew_subtract_hit once. */
/*
 * ship_cut_in_timeline_step: step the two-sided cut-in timeline.
 *
 * Game: advances the player and enemy timeline by frame number and reports the phase entered.
 * In: as the decompiled source.
 * Out: the phase.
 * Side effects: writes the side slots.
 * Confirmed: the decompiled source, which titles it so; not traced in a run
 */
s32 ship_cut_in_timeline_step(s32 frame)
{
    s32 phase = 0;

    if (frame >= ship_route_entry->start && frame < ship_route_entry->value_0C) {
        if (frame == ship_route_entry->start) {
            phase = 1;
        }
        if (ship_round_running == 1 && ship_cut_in_started == 0) {
            ship_battle_setup_sides();
            ship_cut_in_started = 1;
            ship_battle_start_hook_empty();
        }
    } else if (frame >= ship_route_entry->value_0C && frame < ship_route_entry->value_10) {
        ship_crew_hit_applied = 0;
        ship_name_rows_shown = 0;
        ship_name_rows_revealed = 0;
        if (frame == ship_route_entry->value_0C) {
            phase = 2;
        }
    } else if (frame >= ship_route_entry->value_10 && frame < ship_route_entry->value_14) {
        if (frame >= ship_route_entry->value_10 && frame < ship_route_entry->value_10 + 60 && message_window_is_showing() != 1) {
            if (any_slot_active(((ShipCutInTimelineStepSide * *)&ship_side_aux_blocks)[1]) == 1 || (event_flag_bits[0x3A] & 1) ||
                frame >= ship_route_entry->value_10 + 30) {
                ship_name_rows_revealed = 1;
            }
            ship_list_refresh_name_rows(1, ship_party_side_index, &ship_side_entries[0], ship_name_rows_revealed);
            ship_name_rows_shown = 1;
        } else if (ship_name_rows_shown == 1) {
            ship_list_refresh_name_rows(0, ship_party_side_index, &ship_side_entries[0], 0);
            ship_name_rows_shown = 0;
        }
        if ((((f32)frame >= (f32)ship_route_entry->value_14 - ship_battle_clock_rate - 10.0f && ship_side_entries[0].value_0C != 0) ||
             any_slot_active(((ShipCutInTimelineStepSide * *)&ship_side_aux_blocks)[0]) == 1 || (event_flag_bits[0x3A] & 1)) &&
            ship_crew_hit_applied == 0) {
            event_flag_bits[0x3A] &= 0xFFFFFFFE;
            if (ship_party_side_index == 0) {
                ((u8 *)&script_byte_variables)[0x109] = 6;
            } else {
                ((u8 *)&script_byte_variables)[0x109] = 5;
            }
            ship_crew_subtract_hit(ship_party_side_index);
            ship_crew_hit_applied = 1;
        }
        if (frame == ship_route_entry->value_10) {
            ship_side_apply_amount_and_status(ship_party_side_index);
        }
        if (frame == ship_route_entry->value_10) {
            phase = 3;
        }
    } else if (frame >= ship_route_entry->value_14 && frame < ship_route_entry->value_18) {
        if (frame == ship_route_entry->value_18 - 1) {
            ship_display_slot_hide(0);
            ship_display_slot_hide(1);
        }
        ship_crew_hit_applied = 0;
        ship_name_rows_shown = 0;
        ship_name_rows_revealed = 0;
        if (frame == ship_route_entry->value_14) {
            phase = 4;
        }
    } else if (frame >= ship_route_entry->value_18 &&
               frame < ship_route_entry->start + ship_route_entry->duration - 2) {
        if (frame >= ship_route_entry->value_18 && frame < ship_route_entry->value_18 + 60 && message_window_is_showing() != 1) {
            if (any_slot_active(((ShipCutInTimelineStepSide * *)&ship_side_aux_blocks)[1]) == 1 || (event_flag_bits[0x3A] & 1) ||
                frame >= ship_route_entry->value_18 + 30) {
                ship_name_rows_revealed = 1;
            }
            ship_list_refresh_name_rows(1, ship_enemy_side_index, &ship_side_entries[1], ship_name_rows_revealed);
            ship_name_rows_shown = 1;
        } else if (ship_name_rows_shown == 1) {
            ship_list_refresh_name_rows(0, ship_enemy_side_index, &ship_side_entries[1], 0);
            ship_name_rows_shown = 0;
        }
        if ((((f32)frame >= (f32)(ship_route_entry->start + ship_route_entry->duration) - 10.0f - ship_battle_clock_rate &&
              ship_side_entries[1].value_0C != 0) ||
             any_slot_active(((ShipCutInTimelineStepSide * *)&ship_side_aux_blocks)[1]) == 1 || (event_flag_bits[0x3A] & 1)) &&
            ship_crew_hit_applied == 0) {
            event_flag_bits[0x3A] &= 0xFFFFFFFE;
            if (ship_enemy_side_index == 0) {
                ((u8 *)&script_byte_variables)[0x109] = 6;
            } else {
                ((u8 *)&script_byte_variables)[0x109] = 5;
            }
            ship_crew_subtract_hit(ship_enemy_side_index);
            ship_crew_hit_applied = 1;
        }
        if (frame == ship_route_entry->value_18) {
            ship_side_apply_amount_and_status(ship_enemy_side_index);
        }
        if (frame == ship_route_entry->value_18) {
            phase = 5;
        }
    } else if ((f32)frame == (f32)(ship_route_entry->start + ship_route_entry->duration) - 1.0f) {
        ship_cut_in_started = 0;
        phase = 0;
    }
    return phase;
}

/* --- 0x8015C1E4: set up the two sides of a ship battle --- */

/*
 * Departure from the decomp: each
 * side's actor (a 0x270-byte payload, slot 0 of the task field_record_spawned_object returns) keeps its
 * retail layout, so its aux slot (+0x1E4) holds a guest address (guest.h), read through
 * HOST(), as ship_record_init reads it; the decomp read an 8-byte pointer at host +0x1E8.
 * The aux block keeps its retail words (ship_command_transition_step, ship_command_packet_decode), so the partner task
 * stored at its +0x10 is a guest address too: the decomp's 8-byte store ran into +0x14,
 * the first slot's word that ship_command_transition_step clears. ship_side_aux_blocks and ship_side_objects are host
 * pointer arrays (config/retail_data.json). The task's slot 0 is at host +0x28
 * (task.h), where the decomp's pointer after a 0x24 pad already lands.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header and actor layout).
 *
 * Loads both sides' records (ship_resolve_slot_after_play) into ship_side_entries, sets them up (ship_crew_status_flags)
 * and picks the player side and opponent by the first slot's side byte; marks the
 * player's first empty slot (kind 8, noting a held item), stores both sides' scores
 * (capped at 255) in the display bytes, then finds each side's object (field_record_spawned_object: the
 * opponent's record id, or 0 for the player's), keeps their aux blocks in ship_side_aux_blocks
 * and makes each block's partner the other side's object.
 */

void ship_battle_setup_sides(void)
{
    ShipTableScore *player;
    ShipTablePlay *slots;
    s32 first;
    s32 second;
    s32 count;
    s32 i;
    s32 value;
    ShipBattleSetupSidesObject *object;

    ship_resolve_slot_after_play(ship_route_entry_index, 0);
    words_copy_block((u8 *)&ship_side_entries[0], (u8 *)&ship_battle_table->score_A24, 0x90);
    ship_resolve_slot_after_play(ship_route_entry_index, 1);
    words_copy_block((u8 *)&ship_side_entries[1], (u8 *)&ship_battle_table->score_A24, 0x90);
    ship_crew_status_flags(0);
    ship_crew_status_flags(1);
    if (ship_side_entries[0].plays[0].side_01 == 0) {
        ship_acting_side = 0;
        ship_scoring_side = 1;
        ship_party_side_index = 0;
        ship_enemy_side_index = 1;
        first = 0;
        second = ship_route_entry->ship_id;
        ship_view_side = 0;
    } else {
        ship_acting_side = 1;
        ship_scoring_side = 0;
        ship_party_side_index = 1;
        ship_enemy_side_index = 0;
        first = ship_route_entry->ship_id;
        second = 0;
        ship_view_side = 1;
    }
    player = &ship_side_entries[ship_acting_side];
    count = player->count_00;
    slots = player->plays;
    for (i = 0; i < count; i++) {
        if (slots[i].kind_00 == 0) {
            if (slots[i].state_07 != 0) {
                ((s8 *)&script_byte_variables)[0x10D] = 1;
                slots[i].kind_00 = 8;
            } else {
                slots[i].kind_00 = 8;
            }
            break;
        }
    }
    value = ship_side_entries[ship_acting_side].value_0C / 100;
    if (value > 0xFF) {
        value = 0xFF;
    }
    ((s8 *)&script_byte_variables)[0x111] = (u8)value;
    value = ship_side_entries[ship_scoring_side].value_0C / 100;
    if (value > 0xFF) {
        value = 0xFF;
    }
    /* unsigned level byte (0..255) into the s8-declared shared table; retail keeps
       the lookup key copy below this store */
    ((s8 *)&script_byte_variables)[0x112] = (u8)value;
    object = field_record_spawned_object(first);
    ship_side_objects[0] = object;
    if (object == 0) {
        debug_print_compiled_out(ship_transition_error, first);
    }
    ((ShipBattleSetupSidesActor * *)&ship_side_aux_blocks)[0] = (ShipBattleSetupSidesActor *)HOST(ship_side_objects[0]->model_24->actor_1E4);
    object = field_record_spawned_object(second);
    ship_side_objects[1] = object;
    if (object == 0) {
        debug_print_compiled_out(ship_transition_error, second);
    }
    ((ShipBattleSetupSidesActor * *)&ship_side_aux_blocks)[1] = (ShipBattleSetupSidesActor *)HOST(ship_side_objects[1]->model_24->actor_1E4);
    ((ShipBattleSetupSidesActor * *)&ship_side_aux_blocks)[0]->partner_10 = GUEST(ship_side_objects[1]);
    ((ShipBattleSetupSidesActor * *)&ship_side_aux_blocks)[1]->partner_10 = GUEST(ship_side_objects[0]);
}

/* --- 0x8015C468: read one of two bytes of a match row --- */

/*
 * ship_match_row_byte_3f_or_57: read one of two bytes of a match row.
 *
 * Game: returns the signed byte at +0x3F (selector 0) or +0x57 of ship_battle_table[row * 0x3E].
 * In: selector, row.
 * Out: the byte.
 * Side effects: none.
 * Confirmed: read from the decompiled source; not traced in a run
 */
int ship_match_row_byte_3f_or_57(int selector, int index) {
    if (selector == 0) {
        return ship_battle_table->rows[index].sides[0].type_05;
    }

    return ship_battle_table->rows[index].sides[1].type_05;
}

/* --- 0x8015C4A0: read one of two bytes of a match row (display table) --- */

/*
 * Returns a signed byte of route row `row_index` in the 0x3E-stride table
 * ship_battle_table: +0x3A for selector 0, else +0x52 (sibling ship_match_row_byte_3f_or_57).
 */
/*
 * ship_match_row_byte_3a_or_52: read one of two bytes of a match row (display table).
 *
 * Game: returns the signed byte at +0x3A (selector 0) or +0x52.
 * In: selector, row.
 * Out: the byte.
 * Side effects: none.
 * Confirmed: read from the decompiled source; not traced in a run
 */
int ship_match_row_byte_3a_or_52(int side, int row_index) {
    if (side == 0) {
        return ship_battle_table->rows[row_index].sides[0].kind_00;
    }

    return ship_battle_table->rows[row_index].sides[1].kind_00;
}

/* --- 0x8015C4D8: side entries to table --- */

/*
 * Departure from the decomp: the looked-up crew entry's command index is retail +0x10, host +0x14 after
 * its 8-byte task pointer (crew_entry.h); the decomp's 0x10-byte pad read the maximum
 * instead.
 * Port rule: preserve retail ABI and data assumptions.
 *
 * Otherwise the transformed decomp source.
 */

/*
 * ship_side_entries_to_table: copies the side entries into the ship-battle table.
 *
 * Game: as a ship-battle turn is set up, fills each side slot of ship_battle_table (0x3E bytes
 *   each) from the source entries: the crew entry's command index mapped through
 *   ship_command_pool_head, a halfword from ship_entry_row_values and four values, plus the optional
 *   special entry.
 * In: none. Reads ship_route_entry (source entries), the count ship_rounds_per_turn and the crew
 *   entries (ship_crew_entry_find, command index at retail +0x10).
 * Out: nothing.
 * Side effects: writes ship_battle_table +0x30..+0x5E per slot.
 * Confirmed: read from code; the Blackbeard replay's first turn led to its fix (it read the
 *   maximum instead of the command index) (PR #91; the development notes
 *   "The first turn").
 */
void ship_side_entries_to_table(void)
{
    ShipRouteRecord *entry;
    s32 i;

    i = 0;
    entry = ship_route_entry;

    while (i < ship_rounds_per_turn) {
        ResourceInfo *resource = ship_crew_entry_find(entry->ship_id);

        ship_battle_table->rows[i].sides[1].slot_02 = ship_command_pool_head.kind_index_00[resource->index_10];
        ship_battle_table->rows[i].value_04 = ship_entry_row_values[entry->value_1C];
        ship_battle_table->rows[i].value_06 = entry->value_24;
        ship_battle_table->rows[i].value_08 = entry->value_2C;
        ship_battle_table->rows[i].value_0A = entry->value_28;
        ship_battle_table->rows[i].value_0C = entry->value_30;

        if (entry->kind_48 != -1) {
            ship_battle_table->rows[i].sides[1].kind_00 = entry->kind_48;
            ship_battle_table->rows[i].sides[1].index_06 = entry->mode_4C;
            ship_battle_table->rows[i].sides[1].value_0C = entry->value_50;
            ship_battle_table->rows[i].sides[1].target_08 = entry->extent_54;
        }

        entry++;
        i++;
    }
}

/* --- 0x8015C5F4: run the two-stage subsystem update --- */

/*
 * ship_subsystem_update_two_stages: run the two-stage subsystem update.
 *
 * Game: calls both stages in order.
 * In: none.
 * Out: none.
 * Side effects: as the stages.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_subsystem_update_two_stages(void) {
    ship_side_entries_to_table();
    ship_round_pull_pending_records();
}

/* --- 0x8015C618: frees and clears the resource ship_route_file_load published in ship_ai_rules --- */

/*
 * Frees and clears the resource ship_route_file_load published in ship_ai_rules.
 */
void ship_route_file_free(void) {
    arena_free_list0_clone(ship_ai_rules);
    ship_ai_rules = 0;
}

/* --- 0x8015C644: load the current route's file --- */

/*
 * Departure from the decomp: the
 * field directory field_directory is passed to fn_8025CB24's %s as the char * it is
 * (config/retail_data.json lays it out as a host pointer), where the decomp passed
 * 4 bytes as a u32.
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * Departure from the decomp: the file is big-endian halfwords, and is put in host order
 * as it loads (skies_ship_rules_to_host, src/formats/battle_data.c), as every disc file the
 * game reads by width is. Until then ship_ai_evaluate_rule read every rule byte-swapped.
 * Port rule: preserve retail ABI and data assumptions ("Endianness and serialized
 * data"); the development notes section 5.3, "Byte order of disc data".
 *
 * Departure from the decomp: the buffer is allocated with room after the file, which is
 * given the bytes retail's arena had there (skies_ship_rules_retail_tail,
 * src/formats/battle_data.c), because a route's script can pick a turn row the file
 * doesn't have and ship_ai_evaluate_rule then reads past the file (route 520).
 * porting rules: "Retail bugs the port must handle" (no entry for this one;
 * docs/game/ship-battles.md, "Turn rows past the end of the file").
 */

/* file_load_whole (load a whole file), then the rules into host order. The bytes the
 * loader wrote: the decompressed length of an AKLZ file, the file's length otherwise. */
static void *load_rules(const char *path)
{
    SkiesLoader *loader;
    void *buffer;
    u32 length;
    u32 aligned;

    loader = loader_open_sync(path);
    if (loader == 0) {
        return 0;
    }
    /* skies: room for what retail reads past the file (skies_ship_rules_retail_tail) */
    aligned = loader->aligned;
    buffer = arena_allocate_tracked(aligned + skies_ship_rules_tail_size());
    if (buffer == 0) {
        loader_release(loader);
        return 0;
    }
    loader->buffer = buffer;
    loader_load_sync(loader);
    length = (u32)(loader->compressed != 0 ? loader->count : loader->total);
    if (length > aligned) {
        length = aligned;
    }
    loader_release(loader);
    skies_ship_rules_to_host(buffer, length);
    skies_ship_rules_retail_tail(buffer, length, aligned);
    return buffer;
}

/*
 * ship_route_file_load: load the ship-battle route's enemy AI rules.
 *
 * Game: as a ship battle's route starts, loads what the enemy ship plays each round of
 *   each turn (field/r%03d%c.tec, e.g. r530a.tec for Vigoro's Draco, route 530).
 * In: the field directory field_directory, the route number and letter (party_route +4, +8).
 * Out: none.
 * Side effects: ship_ai_rules = the rules in host order (ship_ai_evaluate_rule reads them),
 *   when file_exists_on_disc finds the file; otherwise it is left as it was.
 * Confirmed: session 37's Vigoro battle (2026-11-17): read big-endian, rule [0][0]'s play
 *   {cannon, weapon unit 3} came out as unit 0x300, so the enemy's round-1 card had
 *   sub-kind -1 and fired nothing; ship_battle_setup_sides then took the party's Moonstone
 *   Cannon list as the enemy's side (a blank move name, the MC's 17,270 dealt to the party)
 *   and the next round replayed it. The bytes from the disc's r530a.tec, decoded.
 */
void ship_route_file_load(void) {
    char text[0x20];

    fn_8025CB24(text, ship_route_file_format, field_directory,
                party_route.value_04, party_route.value_08);
    if (file_exists_on_disc(text) == 1) {
        ship_ai_rules = load_rules(text);
    }
}

/* --- 0x8015C6A8: runs the battle result distribution ship_battle_apply_result (which takes no arguments) --- */

/*
 * Runs the battle result distribution ship_battle_apply_result (which takes no arguments).
 */
void ship_battle_distribute_results(void* object) {
    ship_battle_apply_result(object);
}

/* --- 0x8015C6C8: clears the cut-in start flag ship_cut_in_started and allocates the shared battle state through ship_battle_create_table --- */

/*
 * Clears the cut-in start flag ship_cut_in_started and allocates the shared
 * battle state through ship_battle_create_table.
 */
void ship_battle_allocate_state(void* object) {
    ship_cut_in_started = 0;
    ship_battle_create_table(object);
}

/* --- 0x8015C6F0: submit the nested route object when it exists --- */

/*
 * ship_route_object_submit: submit the nested route object when it exists.
 *
 * Game: returns 0 when the owner, its +0x1D8 pointer or that object's +8 pointer is null;
 *   otherwise calls actor_apply_animation_offset and returns 1.
 * In: the owner (and the callee's arguments).
 * Out: 1 when it ran.
 * Side effects: as the callee.
 * Confirmed: read from the decompiled source; not traced in a run
 */
int ship_route_object_submit(ShipRouteObjectSubmitOwner* owner) {
    if (owner != 0 && owner->nested_1D8 != 0 &&
        ((ShipRouteObjectSubmitNested *)skies_host_address(owner->nested_1D8))->object_08 != 0) {
        actor_apply_animation_offset(((void *)skies_host_address(((ShipRouteObjectSubmitNested *)skies_host_address(owner->nested_1D8))->object_08)));
        return 1;
    }
    return 0;
}

/* --- 0x8015C73C: start the first route-animation mode when it exists --- */

/*
 * ship_route_animation_start_first: start the first route-animation mode when it exists.
 *
 * Game: returns 0 when the owner, its +0x1D8 pointer or that object's +8 pointer is null;
 *   otherwise calls route_update_detailed_draw_and_animate and returns 1.
 * In: the owner (and the callee's arguments).
 * Out: 1 when it ran.
 * Side effects: as the callee.
 * Confirmed: read from the decompiled source; not traced in a run
 */
int ship_route_animation_start_first(ShipRouteObjectSubmitOwner* owner) {
    if (owner != 0 && owner->nested_1D8 != 0 &&
        ((ShipRouteObjectSubmitNested *)skies_host_address(owner->nested_1D8))->object_08 != 0) {
        route_update_detailed_draw_and_animate(((void *)skies_host_address(((ShipRouteObjectSubmitNested *)skies_host_address(owner->nested_1D8))->object_08)));
        return 1;
    }
    return 0;
}

/* --- 0x8015C788: start the second route-animation mode when it exists --- */

/*
 * ship_route_animation_start_second: start the second route-animation mode when it exists.
 *
 * Game: returns 0 when the owner, its +0x1D8 pointer or that object's +8 pointer is null;
 *   otherwise calls route_update_detailed_draw_and_advance and returns 1.
 * In: the owner (and the callee's arguments).
 * Out: 1 when it ran.
 * Side effects: as the callee.
 * Confirmed: read from the decompiled source; not traced in a run
 */
int ship_route_animation_start_second(ShipRouteObjectSubmitOwner* owner) {
    if (owner != 0 && owner->nested_1D8 != 0 &&
        ((ShipRouteObjectSubmitNested *)skies_host_address(owner->nested_1D8))->object_08 != 0) {
        route_update_detailed_draw_and_advance(((void *)skies_host_address(((ShipRouteObjectSubmitNested *)skies_host_address(owner->nested_1D8))->object_08)));
        return 1;
    }
    return 0;
}

/* --- 0x8015C7D4: apply the nested route update when it exists --- */

/*
 * ship_route_object_update_a: apply the nested route update when it exists.
 *
 * Game: returns 0 when the owner, its +0x1D8 pointer or that object's +8 pointer is null;
 *   otherwise calls route_object_draw_with_textures and returns 1.
 * In: the owner (and the callee's arguments).
 * Out: 1 when it ran.
 * Side effects: as the callee.
 * Confirmed: read from the decompiled source; not traced in a run
 */
int ship_route_object_update_a(ShipRouteObjectSubmitOwner* owner) {
    if (owner != 0 && owner->nested_1D8 != 0 &&
        ((ShipRouteObjectSubmitNested *)skies_host_address(owner->nested_1D8))->object_08 != 0) {
        route_object_draw_with_textures(((void *)skies_host_address(((ShipRouteObjectSubmitNested *)skies_host_address(owner->nested_1D8))->object_08)));
        return 1;
    }
    return 0;
}

/* --- 0x8015C820: apply the next nested route update when it exists --- */

/*
 * ship_route_object_update_b: apply the next nested route update when it exists.
 *
 * Game: returns 0 when the owner, its +0x1D8 pointer or that object's +8 pointer is null;
 *   otherwise calls route_update_simple_draw_and_animate and returns 1.
 * In: the owner (and the callee's arguments).
 * Out: 1 when it ran.
 * Side effects: as the callee.
 * Confirmed: read from the decompiled source; not traced in a run
 */
int ship_route_object_update_b(ShipRouteObjectSubmitOwner* owner) {
    if (owner != 0 && owner->nested_1D8 != 0 &&
        ((ShipRouteObjectSubmitNested *)skies_host_address(owner->nested_1D8))->object_08 != 0) {
        route_update_simple_draw_and_animate(((void *)skies_host_address(((ShipRouteObjectSubmitNested *)skies_host_address(owner->nested_1D8))->object_08)));
        return 1;
    }
    return 0;
}

/* --- 0x8015C86C: apply the last nested route update when it exists --- */

/*
 * ship_route_object_update_c: apply the last nested route update when it exists.
 *
 * Game: returns 0 when the owner, its +0x1D8 pointer or that object's +8 pointer is null;
 *   otherwise calls route_object_draw_plain_wrapped and returns 1.
 * In: the owner (and the callee's arguments).
 * Out: 1 when it ran.
 * Side effects: as the callee.
 * Confirmed: read from the decompiled source; not traced in a run
 */
int ship_route_object_update_c(ShipRouteObjectSubmitOwner* owner) {
    if (owner != 0 && owner->nested_1D8 != 0 &&
        ((ShipRouteObjectSubmitNested *)skies_host_address(owner->nested_1D8))->object_08 != 0) {
        route_object_draw_plain_wrapped(((void *)skies_host_address(((ShipRouteObjectSubmitNested *)skies_host_address(owner->nested_1D8))->object_08)));
        return 1;
    }
    return 0;
}

/* --- 0x8015C8B8: select one of six route pointers for an owner --- */

/*
 * ship_route_select_pointer: select one of six route pointers for an owner.
 *
 * Game: stores ship_route_pointers[id] in the nested state when it exists and the id is below 6.
 * In: owner, id.
 * Out: none.
 * Side effects: writes the state.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_route_select_pointer(FieldActor *owner, int route_id) {
    ShipRouteSelectPointerRouteState *state = ((ShipRouteSelectPointerRouteState *)skies_host_address(owner->node_1D8));
    void *route;

    if (state == 0) {
        return;
    }
    if (route_id >= 6) {
        return;
    }

    if (route_id < 0) {
        route = 0;
    } else {
        route = ship_route_pointers[route_id];
    }
    state->route_260 = skies_guest_address(route);
}

/* --- 0x8015C8F4: script command 0x27: set or clear state flag 0x10 --- */

/*
 * Script command 0x27 (actor_message_table): sets state flag 0x10 when the argument
 * is non-zero, else clears it. Flag 0x10 stops script_actor_step from copying the
 * actor's +0x1C into its target. Finishes at once.
 */
/*
 * ship_script_command_27_set_flag_10: script command 0x27: set or clear state flag 0x10.
 *
 * Game: the handler for kind 0x27 of actor_message_table.
 * In: actor, message.
 * Out: 0.
 * Side effects: writes the state.
 * Confirmed: the decompiled source, which titles it so; not traced in a run
 */
int ship_script_command_27_set_flag_10(ShipScriptCommand27SetFlag10Owner* owner, void* event) {
    u32* flags = ((u32 *)skies_host_address(owner->state));

    if (*(u32*)((char*)event + 0x1c) != 0) {
        flags[0] |= 0x10;
    } else {
        flags[0] &= ~0x10U;
    }

    return 0;
}

/* --- 0x8015C928: script command 0x10: select the target's animation-table entry --- */

/*
 * Departure from the decomp: the actor (a 0x270-byte payload) and its
 * script state (actor +0x1D8, 0x320 bytes) keep their retail layout, so the state
 * slot and the state's words are 4-byte guest addresses (guest.h); the decomp's
 * `void **` view put state[2] at host +0x10. The target (state +0x08, another actor)
 * goes to route_object_restart_frame_animation as its host pointer.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * Selects entry `argument` of the target's animation value table (route_object_restart_frame_animation).
 * Finishes at once.
 */

/*
 * ship_script_command_10_select_animation: the handler of script kind 0x10, which script command 0x64 ("TextChange",
 * script_cmd_text_change; a texture change) posts.
 *
 * Game: flips a field actor between the texture sets of its frame-table animation: the
 *   index picks which slice of the actor's texture list (or which grid point of a scrolling
 *   texture) route_object_draw_scroll_slot_motion draws it with. Only route actors set up with a frame table
 *   (route data kind 0xD or more, route_following_task -> route_object_start_texture_animation) have one; the party and the
 *   NPCs of the opening's event scenes do not, and faces change another way (script_cmd_copy_model_vector).
 * In: owner, the actor (script state +0x1D8, whose +0x08 is the target actor); event, the
 *   posted 0x44-byte object, the index at +0x1C.
 * Out: 0, so the command finishes at once.
 * Side effects: restarts the target's frame-table animation at that index (route_object_restart_frame_animation).
 * Confirmed: read from code; the lip sync survey (2026-11-15) traced the opening route's
 *   event scenes and saw no command 0x64 posted and no frame table on any actor
 *   (docs/game/faces.md).
 */
/*
 * ship_script_command_10_select_animation: script command 0x10: select the target's animation-table entry.
 *
 * Game: calls route_object_restart_frame_animation(target, (s16)message +0x1C).
 * In: actor, message.
 * Out: 0.
 * Side effects: as the callee.
 * Confirmed: the decompiled source, which titles it so; not traced in a run
 */
int ship_script_command_10_select_animation(ShipScriptCommand10SelectAnimationOwner* owner, void* event) {
    GuestPtr* state = (GuestPtr*)HOST(owner->state);
    int value = *(int*)((char*)event + 0x1c);

    route_object_restart_frame_animation(HOST(state[2]), (s16)value);
    return 0;
}
