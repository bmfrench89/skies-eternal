/*
 * shop_screen: the wanted list and discovery lists, the shop screen task and its party slots.
 */

#include "guest.h"
#include "task.h"
#include "shop_state.h"
#include "panel_record.h"
#include "pad_record.h"
#include "character_record.h"
#include "game_progress.h"
#include "discovery_archive.h"

typedef int s32;

typedef signed int s32;
typedef signed char s8;
typedef signed short s16;
typedef unsigned char u8;
typedef unsigned int u32;
typedef unsigned short u16;
typedef float f32;

typedef struct WantedListReleaseResourcesRecord {
    unsigned char pad_00[0x20];
    GuestPtr textures_20;
} WantedListReleaseResourcesRecord;

typedef struct WantedListReleaseResourcesModel {
    unsigned char pad_00[4];
    GuestPtr records_04; /* WantedListReleaseResourcesRecord[] */
} WantedListReleaseResourcesModel;

typedef struct DiscoveryListBuildSortedItem {
    s8 stage_00;
    s8 pad_01;
    s16 index_02;
    s16 order_04;
} DiscoveryListBuildSortedItem;

typedef struct DiscoveryListBuildSortedEntry {
    u8 pad_00[0x0E];
    u8 low_0E;
    u8 high_0F;
    u8 pad_10[0x14];
    s32 order_24;
} DiscoveryListBuildSortedEntry;

typedef struct DiscoveryListBuildSortedBuffer {
    u8 head_00[8];
    DiscoveryListBuildSortedItem items_08[1];
} DiscoveryListBuildSortedBuffer;

typedef struct DiscoveryListBuildSortedOwner {
    u8 pad_00[0x34];
    DiscoveryListBuildSortedBuffer *buffer_2C;
} DiscoveryListBuildSortedOwner;

typedef struct DiscoveryListBuildSortedStageItem {
    s8 stage_00;
    s8 flag_01;
    s16 index_02;
    s16 order_04;
} DiscoveryListBuildSortedStageItem;

typedef struct DiscoveryListBuildSortedStageBuffer {
    u32 level_00;
    s16 rows_04;
    s16 count_06;
    DiscoveryListBuildSortedStageItem items_08[1];
} DiscoveryListBuildSortedStageBuffer;

typedef struct DiscoveryListBuildSortedStageOwner {
    u8 pad_00[0x34];
    DiscoveryListBuildSortedStageBuffer *buffer_2C;
} DiscoveryListBuildSortedStageOwner;

typedef struct DiscoveryEntryTextEntry {
    u8 pad_00[0x0E];
    u8 low_0E;
    u8 high_0F;
    s32 text_10;
    s32 text_14;
    s32 text_18;
    s32 text_1C;
    s32 text_20;
    u8 pad_24[4];
} DiscoveryEntryTextEntry;

typedef struct DiscoveryChooseDescriptionEntry {
    GuestPtr base_00;
    GuestPtr unlocked_04;
    GuestPtr ranked_08;
    u8 pad_0C[2];
    u8 threshold_0E;
    u8 threshold_0F;
    u8 pad_10[0x18];
} DiscoveryChooseDescriptionEntry;

typedef struct DiscoveryItemFillRankEntry {
    u8 pad_00[0x0E];
    u8 threshold_0E;
    u8 threshold_0F;
    u32 cost_10;
    u32 cost_14;
    u8 pad_18[0x10];
} DiscoveryItemFillRankEntry;

typedef struct DiscoveryItemFillRankItem {
    s8 rank_00;
    u8 available_01;
    s16 id_02;
} DiscoveryItemFillRankItem;

typedef struct DiscoveryFlagsRefreshEntry {
    u8 pad_00[0x0C];
    u16 required_0C;
    u8 threshold_0E;
    u8 threshold_0F;
    u8 pad_10[0x18];
} DiscoveryFlagsRefreshEntry;

typedef struct DiscoveryRankForLevelRow {
    char pad_00[0x0E];
    u8 upper_0E;
    u8 lower_0F;
    char pad_10[0x18];
} DiscoveryRankForLevelRow;

typedef struct ShopScreenTaskStepData {
    u8 field_00;
    u8 field_01;
    u8 field_02;
    u8 pad_03[3];
    u16 field_06;
    u32 pad_08[0x45];
    u32 field_11c;
    u32 field_120;
    u8 pad_124[8];
    u8 field_12c;
    u8 pad_12d[0xc7];
    GuestPtr field_1f4; /* tasks from here on */
    GuestPtr field_1f8;
    GuestPtr field_1fc;
    u32 field_200;
    GuestPtr field_204;
    GuestPtr field_208;
    GuestPtr field_20c;
    GuestPtr field_210;
} ShopScreenTaskStepData;

typedef struct ShopScreenTaskStepRecord {
    u8 pad_00[0x14];
    s32 field_14;
    u8 flags18;
    u8 state19;
    u8 pad_1a[2];
    s32 field_1c;
    u8 pad_20[4];
    void *field_24;
} ShopScreenTaskStepRecord;

typedef struct ShopScreenCreateTaskPayload2C {
    u32 field_00;
    u16 field_04;
    u16 field_06;
} ShopScreenCreateTaskPayload2C;

typedef struct ShopScreenFourChoiceMenuResource {
    u8 pad_00[0x40];
    u8 active_40;
} ShopScreenFourChoiceMenuResource;

typedef struct ShopScreenFourChoiceMenuResourceWrap {
    u8 pad_00[0x30];
    ShopScreenFourChoiceMenuResource *resource_28;
} ShopScreenFourChoiceMenuResourceWrap;

typedef struct ShopScreenFourChoiceMenuData {
    u8 field_00;
    u8 selection_01;
    u8 state_02;
    u8 field_03;
    u8 pad_04[0x1F4];
    GuestPtr resource_1F8; /* ShopScreenFourChoiceMenuResourceWrap */
    GuestPtr resource_1FC; /* ShopScreenFourChoiceMenuResourceWrap */
    u32 field_200;
    GuestPtr resource_204; /* ShopScreenFourChoiceMenuResourceWrap */
    GuestPtr resource_208; /* ShopScreenFourChoiceMenuResourceWrap */
    GuestPtr resource_20C; /* ShopScreenFourChoiceMenuResourceWrap */
    GuestPtr resource_210; /* ShopScreenFourChoiceMenuResourceWrap */
} ShopScreenFourChoiceMenuData;

typedef struct ShopScreenFourChoiceMenuOwner {
    u8 pad_00[0x19];
    u8 outer_state_19;
    u8 pad_1A[0x0A];
    ShopScreenFourChoiceMenuData *data_24;
} ShopScreenFourChoiceMenuOwner;

typedef struct ShopScreenThreeChoiceMenuData {
    u8 field_00;
    u8 selection_01;
    u8 state_02;
    u8 field_03;
    u8 pad_04[0x1F4];
    GuestPtr resource_1F8; /* ShopScreenFourChoiceMenuResourceWrap */
    GuestPtr resource_1FC; /* ShopScreenFourChoiceMenuResourceWrap */
    u32 field_200;
    GuestPtr resource_204; /* ShopScreenFourChoiceMenuResourceWrap */
    GuestPtr resource_208; /* ShopScreenFourChoiceMenuResourceWrap */
    GuestPtr resource_20C; /* ShopScreenFourChoiceMenuResourceWrap */
} ShopScreenThreeChoiceMenuData;

typedef struct ShopScreenThreeChoiceMenuOwner {
    u8 pad_00[0x19];
    u8 outer_state_19;
    u8 pad_1A[0x0A];
    ShopScreenThreeChoiceMenuData *data_24;
} ShopScreenThreeChoiceMenuOwner;

typedef struct ShopCounterSetStepState {
    u8 pad_00[0x11C];
    u32 value;
    u32 pad_120;
    u32 step;
} ShopCounterSetStepState;

typedef struct ResourcePair {
    s8 first;
    u8 second;
} ResourcePair;

typedef struct Settings {
    char pad_00[0x2D4];
    u8 count_2D4;
} Settings;

typedef struct ShipSlotPartStatusGear {
    u8 pad_00[0x11];
    s8 mask_11;
    u8 pad_12[0x16];
} ShipSlotPartStatusGear;

typedef struct ShipSlotPartStatusShipPart {
    u8 pad_00[0x11];
    s8 mask_11;
    u8 slot_12;
    u8 pad_13[0x11];
} ShipSlotPartStatusShipPart;

typedef struct ShipCannonSlotKindEntry {
    u8 pad_00[0x12];
    s8 value_12;
    u8 pad_13[0x11];
} ShipCannonSlotKindEntry;

typedef struct ShopPreviewShipPartStats {
    s16 id_00;
    s16 category_02;
    s16 unknown_04;
    s16 values_06[9];
} ShopPreviewShipPartStats;

typedef struct ShopPreviewShipPartWork {
    ShopPreviewShipPartStats current_00;
    u32 current_colors_18[9];
    ShopPreviewShipPartStats next_3C;
    u32 next_colors_54[9];
    ShopPreviewShipPartStats scratch_78;
    ShopPreviewShipPartStats scratch_90;
} ShopPreviewShipPartWork;

typedef struct ShopPreviewShipPartMenu {
    u8 pad_000[0x270];
    ShopPreviewShipPartWork works_270[4];
} ShopPreviewShipPartMenu;

typedef struct ShopPreviewShipPartParty {
    u8 pad_0000[0x1580];
    s16 weapons_1580[5];
    s16 accessories_158A[4];
} ShopPreviewShipPartParty;

typedef struct SourceEntry {
    s16 value_00;
    s16 value_02;
    u8 value_04;
    u8 value_05;
} SourceEntry;

typedef struct SettingsTable {
    u8 pad_00[4];
    s16 value_04;
    s16 value_06;
    s16 value_08;
    u8 pad_0A[0x10];
    s16 value_1A;
    s16 value_1C;
    u8 pad_1E[6];
    SourceEntry entries[5];
} SettingsTable;

typedef struct InputState {
    u8 value_00;
    u8 pad_01;
    u8 value_02;
    u8 pad_03[0x11];
    u32 value_14;
    s16 first_18[5];
    s16 second_22[3];
} InputState;

typedef struct ShopPreviewMemberEquipmentItemState {
    s16 id;
    s16 category;
    s16 value_4;
    s16 values[7];
    u8 pad_14[4];
} ShopPreviewMemberEquipmentItemState;

typedef struct ShopPreviewMemberEquipmentOutput {
    u8 index;
    u8 pad_01[3];
    ShopPreviewMemberEquipmentItemState primary;
    ShopPreviewMemberEquipmentItemState secondary;
    s16 selected_id;
    u8 pad_36[2];
    s16 special;
    s16 current[7];
    u8 pad_48[4];
    u32 forward_colors[7];
    s16 object_id;
    u8 pad_6A[2];
    s16 sentinel;
    s16 baseline[7];
    u8 pad_7C[4];
    u32 reverse_colors[7];
} ShopPreviewMemberEquipmentOutput;

typedef struct Stats {
      s16 id, category, unknown;
      s16 values[8];
      s16 tail;
} Stats;

typedef struct Item {
      char pad0[0x18];
      s8 field18, field19;
      char pad1A[0xA];
} Item;

typedef struct ShopFillEquipmentStatsState {
    s16 id;
    s16 category;
    s16 value_4;
    s16 values[7];
} ShopFillEquipmentStatsState;

typedef struct ResourceState {
    u8 pad_00[0x46];
    u16 state_46;
} ResourceState;

typedef struct ShopAnyChildVisualActiveState {
    u8 pad_000[0x1F8];
    GuestPtr tasks_1F8[19];
} ShopAnyChildVisualActiveState;

_Static_assert(__builtin_offsetof(WantedListReleaseResourcesModel, records_04) == 0x04, "the model file's records word is +0x04 (model_data.h)");
_Static_assert(__builtin_offsetof(WantedListReleaseResourcesRecord, textures_20) == 0x20, "a record's texture list is +0x20 (model_data.h)");
_Static_assert(__builtin_offsetof(ShopScreenTaskStepData, field_12c) == 0x12C, "the state keeps retail layout (shop_screen_create_task)");
_Static_assert(__builtin_offsetof(ShopScreenTaskStepData, field_1f4) == 0x1F4, "the first task word is +0x1F4");
_Static_assert(__builtin_offsetof(ShopScreenTaskStepData, field_210) == 0x210, "task word 6 is +0x210");
_Static_assert(__builtin_offsetof(ShopScreenFourChoiceMenuResourceWrap, resource_28) == __builtin_offsetof(SkiesTask, slots[1]), "a child's visual is task slot 1 (task.h)");
_Static_assert(__builtin_offsetof(ShopScreenFourChoiceMenuData, resource_1F8) == 0x1F8, "the state's task words start at +0x1F8");
_Static_assert(__builtin_offsetof(ShopScreenFourChoiceMenuData, resource_210) == 0x210, "the last task word this menu uses");
_Static_assert(__builtin_offsetof(ShopScreenThreeChoiceMenuData, resource_1F8) == 0x1F8, "the state's task words start at +0x1F8");
_Static_assert(__builtin_offsetof(ShopScreenThreeChoiceMenuData, resource_20C) == 0x20C, "the last task word this menu uses");
_Static_assert(__builtin_offsetof(InputState, second_22) == 0x22, "the save data keeps retail layout");
_Static_assert(__builtin_offsetof(ShopAnyChildVisualActiveState, tasks_1F8) == 0x1F8, "the state's task words start at +0x1F8");

extern char wanted_list_load_archive_path[];
extern char shop_screen_task_step_path[];
extern u32 menu_input_buttons[];
extern ResourcePair panel_slide_sounds[];
extern char shop_copy_party_member_message[];
extern char shop_preview_ship_part_message[];
extern const char shop_preview_member_equipment_message[];
extern ShipSlotPartStatusShipPart ship_cannon_records[];
extern ShipSlotPartStatusGear ship_accessory_records[];
extern DiscoveryListBuildSortedEntry discovery_entries[];
extern unsigned char lbl_802EE634[];
extern u16 menu_repeat_timers[];
extern u8 party_derived_stats[];
extern u32 event_flag_bits[];
extern void *wanted_list_sprites2;
extern void *wanted_list_sprites;
extern void *wanted_list_archive;
extern WantedListReleaseResourcesModel *wanted_list_sprite_model;
extern SkiesTask *shop_screen_task;
extern void *shop_voice_handle;
extern u16 shop_number;
extern u8 discovery_price_stage;
extern u8 shop_kind;
extern u32 shop_screen_open;
extern s32 screen_fading;
extern const u8 lbl_8034BAC0[];

extern void shop_buy_and_equip_menu(ShopScreenTaskStepRecord *owner);
extern void *shop_create_backdrop_task(void *owner);
extern void *shop_description_window_create(void *owner, s32 index, f32 value);
extern void *shop_create_detail_window(void *owner);
extern void *shop_gold_window_create(void *owner);
extern void shop_item_transaction_menu(ShopScreenTaskStepRecord *owner);
extern void shop_item_exchange_menu(ShopScreenTaskStepRecord *owner);
extern void shop_buy_menu_task(ShopScreenTaskStepRecord *owner);
extern void shop_wanted_poster_view(ShopScreenTaskStepRecord *owner);
extern void shop_wanted_list_choice(ShopScreenTaskStepRecord *owner);
extern void panel_record_finish_animation(PanelRecord *record);
extern void panel_record_set_animation_state(ShopScreenFourChoiceMenuResource *resource, s32 command, s32 subcode);
extern s32 panel_record_is_animating(ShopScreenFourChoiceMenuResource *resource);
extern void panel_record_start_transition(ShopScreenFourChoiceMenuResource *resource, s32 command, s32 subcode, f32 value);
extern void panel_record_start_y_move(ShopScreenFourChoiceMenuResource *resource, s32 command, s32 subcode, f32 value);
extern void shop_release_child_task_slot(void *owner, u16 index);
extern void menu_texture_table_set(void);
extern void menu_texture_table_release(void);
extern void menu_resource_root_release(void);
extern void menu_resource_root_load(void *descriptor);
extern void menu_restore_field_view(void);
extern void menu_save_field_view(void);
extern void fade_start_from_black(f32 value);
extern void fade_start_to_black(f32 value);
extern void sprite_file_release_table(void *state);
extern void sprite_file_index(void *resource, void *file);
extern WantedListReleaseResourcesModel *model_load_register_textures(void *resource);
extern void debug_print_compiled_out(const char *format, ...);
extern void words_copy_block(void *dst, void *src, s32 size);
extern DiscoveryArchive *arena_allocate_or_move_list0(DiscoveryArchive *archive, s32 size);
extern void arena_free_list0_clone(void *value);
extern void *arena_allocate_counted_flagged_list0(s32 heap, s32 size);
extern void *arena_allocate_tracked(s32 size);
extern s32 archive_total_size(DiscoveryArchive *archive);
extern s32 archive_member_size(DiscoveryArchive *archive, s32 index);
extern void *archive_member_data(DiscoveryArchive *archive, s32 index);
extern DiscoveryArchive *archive_load_whole(char *path);
extern s16 inventory_item_value_by_kind(int,int);
extern s32 equipment_check_usable(s32 index, s16 id);
extern s8 inventory_owned_count(s32 id);
extern s8 item_category_list_length(int value);
extern void *item_data_row(int id);
extern s32 item_category(int id);
extern void party_member_set_accessory(s32 entry_id, int id);
extern void party_member_set_armor(s32 entry_id, int id);
extern void party_member_set_weapon(s32 entry_id, int id);
extern void sound_sequences_apply_levels(void);
extern void sound_sequences_scale_master(s32 value);
extern void music_resume_set_aside_copy(void);
extern void sound_slots_pause(void);
extern void sound_request_stop_by_id(void *resource);
extern void *sound_effect_play(int first, int enabled, int second);
extern void ship_stats_selectors_apply_shared(void);
extern SkiesTask *task_create_after_parent( void *owner, void (*callback)(SkiesTask *) );
extern void task_set_index_limit(s32 value);
extern void texture_cache_release_list(void *table, s32 force);
extern void texture_cache_register_list(void *model);

void wanted_list_release_resources(void);
void wanted_list_load_archive(void);
s32 discovery_list_build_sorted(DiscoveryListBuildSortedOwner *owner, DiscoveryListBuildSortedItem *list, s32 start);
void discovery_list_build_sorted_stage(DiscoveryListBuildSortedStageOwner *owner);
s32 discovery_entry_text(int index_wide, int kind_wide);
void *discovery_choose_description(s32 id);
void discovery_item_fill_rank(DiscoveryItemFillRankItem *item, int mode_wide);
void discovery_flags_refresh(void);
s32 discovery_rank_for_level(int index_wide);
void shop_screen_task_step(ShopScreenTaskStepRecord *self);
void menu_root_create_mode1(void *owner, s32 value, int mode_wide);
void menu_root_create_mode0(void* object, void* value);
SkiesTask *shop_screen_create_task(void *owner, s32 first, s32 value, s32 third);
void shop_screen_four_choice_menu(ShopScreenFourChoiceMenuOwner *owner);
void shop_screen_three_choice_menu(ShopScreenThreeChoiceMenuOwner *owner);
void shop_counter_set_step(SkiesTask *object);
void menu_sound_play_replacing(int index_wide);
void *menu_sound_play(int index_wide);
void menu_input_repeat_reset(void);
int menu_input_fires(int controller, int input);
void shop_row_equip_item(s32 id, int index_wide);
s32 shop_row_has_equipped(s32 id, int index_wide);
u8 shop_first_row_able_to_equip(int id_wide);
u8 shop_count_rows_able_to_equip(int id_wide);
u8 inventory_spare_count(s32 id);
void shop_store_item_free_count(int id);
void inventory_remove_count(int id_wide, s32 mode);
void inventory_add_count(int id_wide, s32 mode);
void shop_init_entry_table(void);
void shop_copy_party_member(int index_wide);
s32 ship_slot_part_status(s32 member, s32 id);
int ship_cannon_slot_kind(int id);
void shop_preview_ship_part(s32 id, int slot_wide);
void shop_copy_ship(void);
void shop_preview_member_equipment(s32 object_id, s32 raw_index);
void shop_row_set_weapon_element(int index_wide, int value_wide);
u8 shop_row_weapon_element(int index_wide);
void *item_data_row_or_blank(int id_wide);
int shop_fill_ship_part_stats(Stats *state,int id);
int shop_fill_equipment_stats(ShopFillEquipmentStatsState *state, s32 id);
int shop_any_child_visual_active(SkiesTask *owner);
void shop_release_child_visuals(SkiesTask *owner);

/* --- 0x801BD5A4: release the wanted-list resources --- */

#define WANTED_LIST_RELEASE_RESOURCES_MODEL_TEXTURES(model) HOST(((WantedListReleaseResourcesRecord *)HOST(((WantedListReleaseResourcesModel *)(model))->records_04))->textures_20)

/*
 * Departure from the decomp: the model file
 * wanted_list_sprite_model (model_load_register_textures) keeps its retail layout with guest addresses (model_data.h),
 * so its records word (+0x04) and the first record's texture list (+0x20) are read
 * through HOST(); the decomp's view read 8 bytes at host +0x08 and +0x20.
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * Releases and frees the two sprite resources (wanted_list_sprites2, wanted_list_sprites), releases
 * the model file's textures (texture_cache_release_list, mode 0) and frees it, and frees the archive,
 * clearing each one that was set.
 */

/* A model file's first record (model_data.h): the texture list at +0x20. */

/* A model file's header (model_data.h): the records at +0x04. */

/* The texture list of a model file's first record. */

/* Wanted-list teardown: releases the two entry wrappers, the loaded model
 * resource and the trimmed archive loaded by wanted_list_load_archive.
 */
void wanted_list_release_resources(void) {
    if (wanted_list_sprites2 != 0) {
        sprite_file_release_table(wanted_list_sprites2);
        arena_free_list0_clone(wanted_list_sprites2);
        wanted_list_sprites2 = 0;
    }

    if (wanted_list_sprites != 0) {
        sprite_file_release_table(wanted_list_sprites);
        arena_free_list0_clone(wanted_list_sprites);
        wanted_list_sprites = 0;
    }

    if (wanted_list_sprite_model != 0) {
        texture_cache_release_list(WANTED_LIST_RELEASE_RESOURCES_MODEL_TEXTURES(wanted_list_sprite_model), 0);
        arena_free_list0_clone(wanted_list_sprite_model);
        wanted_list_sprite_model = 0;
    }

    if (wanted_list_archive != 0) {
        arena_free_list0_clone(wanted_list_archive);
        wanted_list_archive = 0;
    }
}

/* --- 0x801BD644: load the wanted-list archive --- */

#define WANTED_LIST_LOAD_ARCHIVE_MODEL_TEXTURES(model) HOST(((WantedListReleaseResourcesRecord *)HOST(((WantedListReleaseResourcesModel *)(model))->records_04))->textures_20)

/*
 * Departure from the decomp: the model file
 * wanted_list_sprite_model (model_load_register_textures) keeps its retail layout with guest addresses (model_data.h),
 * so its records word (+0x04) and the first record's texture list (+0x20) are read
 * through HOST(); the decomp's view read 8 bytes at host +0x08 and +0x20. Archive entry 0
 * is kept as a pointer, where the decomp passed it through an s32, truncating it.
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * Opens "/field/wanted.mll" (wanted_list_archive), copies its entry 2 into a new block,
 * shrinks the archive by that size, registers and relocates the copy as a model file
 * (wanted_list_sprite_model), registers its first record's textures and indexes archive entries 0
 * and 1 into new 0x14-byte sprite resources (wanted_list_sprites, wanted_list_sprites2).
 */

/* A model file's first record (model_data.h): the texture list at +0x20. */

/* A model file's header (model_data.h): the records at +0x04. */

/* The texture list of a model file's first record. */

/* Loads "/field/wanted.mll": copies entry 2 into a relocatable model
 * resource, trims the archive and wraps entries 0 and 1.
 */
void wanted_list_load_archive(void) {
    DiscoveryArchive *archive;
    void *copy;
    void *entry;
    void *first_entry;
    s32 first;
    s32 end;

    archive = archive_load_whole(wanted_list_load_archive_path);
    (*(DiscoveryArchive * *)&wanted_list_archive) = archive;

    /* size of entry 2 */
    first = archive_member_size(archive, 2);
    end = archive_total_size((*(DiscoveryArchive * *)&wanted_list_archive));

    copy = arena_allocate_tracked(first);
    entry = archive_member_data((*(DiscoveryArchive * *)&wanted_list_archive), 2);
    words_copy_block(copy, entry, first);

    (*(DiscoveryArchive * *)&wanted_list_archive) = arena_allocate_or_move_list0((*(DiscoveryArchive * *)&wanted_list_archive), end - first);

    wanted_list_sprite_model = model_load_register_textures(copy);
    texture_cache_register_list(WANTED_LIST_LOAD_ARCHIVE_MODEL_TEXTURES(wanted_list_sprite_model));

    wanted_list_sprites = arena_allocate_tracked(0x14);
    first_entry = archive_member_data((*(DiscoveryArchive * *)&wanted_list_archive), 0);
    sprite_file_index(wanted_list_sprites, first_entry);

    wanted_list_sprites2 = arena_allocate_tracked(0x14);
    entry = archive_member_data((*(DiscoveryArchive * *)&wanted_list_archive), 1);
    sprite_file_index(wanted_list_sprites2, entry);
}

/* --- 0x801BD748: build the sorted discovery list --- */

static inline s32 discovery_list_build_sorted_flag(u32 bit)
{
    u32 set;

    set = event_flag_bits[bit >> 5] & (1U << (bit & 0x1F));
    set = (u32)(-set | set) >> 31;
    return set;
}

static inline s8 discovery_list_build_sorted_stage_local(int index_wide)
{ s16 index = (s16)index_wide; /* skies: narrowed on entry, as on PowerPC */
    u8 level;
    s32 stage;

    level = discovery_price_stage;
    if (index == -1) {
        return -1;
    }
    if (level >= 0x18) {
        return -1;
    }
    stage = 0;
    if (level >= discovery_entries[index].low_0E) {
        stage = 2;
    } else if (level >= discovery_entries[index].high_0F) {
        stage = 1;
    }
    return stage;
}

s32 discovery_list_build_sorted(DiscoveryListBuildSortedOwner *owner, DiscoveryListBuildSortedItem *list, s32 start)
{
    s32 i;
    s32 count;
    s32 a;
    s32 b;
    s16 index;
    s32 stage;
    s16 order;

    for (i = 0; i < 88; i++) {
        list[i].index_02 = -1;
        list[i].stage_00 = -1;
        list[i].pad_01 = 0;
        list[i].order_04 = 0;
    }
    count = i = 0;
    for (; i < 0x58; i++) {
        if (discovery_list_build_sorted_flag(0xC62 + i)) {
            continue;
        }
        if (discovery_list_build_sorted_flag(0xB54 + i) != 1) {
            continue;
        }
        list[count].index_02 = i;
        list[count].stage_00 = discovery_list_build_sorted_stage_local(i);
        list[count].order_04 = discovery_entries[i].order_24;
        count++;
    }
    for (a = 0; a < count; a++) {
        for (b = a + 1; b < count; b++) {
            if (list[b].order_04 < list[a].order_04) {
                stage = list[b].stage_00;
                index = list[b].index_02;
                order = list[b].order_04;
                list[b].order_04 = list[a].order_04;
                list[b].stage_00 = list[a].stage_00;
                list[b].index_02 = list[a].index_02;
                list[a].order_04 = order;
                list[a].stage_00 = stage;
                list[a].index_02 = index;
            }
        }
    }
    for (i = 0; i < count; i++, start++) {
        owner->buffer_2C->items_08[start].index_02 = list[i].index_02;
        owner->buffer_2C->items_08[start].stage_00 = list[i].stage_00;
        owner->buffer_2C->items_08[start].order_04 = list[i].order_04;
    }
    return start;
}

/* --- 0x801BDAC8: build the sorted discovery list (stage mode) --- */

static inline s32 discovery_list_build_sorted_stage_flag(u32 bit)
{
    u32 set;

    set = event_flag_bits[bit >> 5] & (1U << (bit & 0x1F));
    set = (u32)(-set | set) >> 31;
    return set;
}

static inline s8 discovery_list_build_sorted_stage_stage(int index_wide)
{ s16 index = (s16)index_wide; /* skies: narrowed on entry, as on PowerPC */
    u8 level;
    s32 stage;

    level = discovery_price_stage;
    if (index == -1) {
        return -1;
    }
    if (level >= 0x18) {
        return -1;
    }
    stage = 0;
    if (level >= discovery_entries[index].low_0E) {
        stage = 2;
    } else if (level >= discovery_entries[index].high_0F) {
        stage = 1;
    }
    return stage;
}

void discovery_list_build_sorted_stage(DiscoveryListBuildSortedStageOwner *owner)
{
    s32 a;
    s32 i;
    s32 count;
    s32 total;
    DiscoveryListBuildSortedStageItem *list;
    s32 b;
    s16 index;
    s16 order;

    list = arena_allocate_counted_flagged_list0(1, 0x21C);
    for (i = 0; i < 90; i++) {
        list[i].index_02 = owner->buffer_2C->items_08[i].index_02 = -1;
        list[i].stage_00 = owner->buffer_2C->items_08[i].stage_00 = -1;
        list[i].flag_01 = owner->buffer_2C->items_08[i].flag_01 = 0;
        list[i].order_04 = owner->buffer_2C->items_08[i].order_04 = 0;
    }
    owner->buffer_2C->level_00 = shop_number;
    total = 0;
    count = 0;
    owner->buffer_2C->count_06 = owner->buffer_2C->rows_04 = i = 0;
    for (; i < 0x58; i++) {
        if ((discovery_list_build_sorted_stage_stage(i) == 0 && discovery_list_build_sorted_stage_flag(0xC62 + i)) || discovery_list_build_sorted_stage_stage(i) == 2 ||
            discovery_list_build_sorted_stage_stage(i) == 1) {
            list[count].index_02 = i;
            list[count].order_04 = discovery_entries[i].order_24;
            count++;
        }
    }
    for (a = 0; a < count; a++) {
        for (b = a + 1; b < count; b++) {
            if (list[b].order_04 < list[a].order_04) {
                index = list[b].index_02;
                order = list[b].order_04;
                list[b].order_04 = list[a].order_04;
                list[b].index_02 = list[a].index_02;
                list[a].order_04 = order;
                list[a].index_02 = index;
            }
        }
    }
    for (i = 0; i < count; i++, total++) {
        owner->buffer_2C->items_08[total].index_02 = list[i].index_02;
        owner->buffer_2C->items_08[total].order_04 = list[i].order_04;
        discovery_item_fill_rank(&owner->buffer_2C->items_08[total], 0);
    }
    owner->buffer_2C->items_08[total].flag_01 = -1;
    owner->buffer_2C->items_08[total].index_02 = -1;
    owner->buffer_2C->items_08[total].stage_00 = -1;
    owner->buffer_2C->count_06 = total;
    owner->buffer_2C->rows_04 = total / 6 + ((total % 6) != 0);
    arena_free_list0_clone(list);
}

/* --- 0x801BDEF4: the text of a discovery entry for its state --- */

static inline s32 discovery_entry_text_flag(u32 bit)
{
    u32 set;

    set = event_flag_bits[bit >> 5] & (1U << (bit & 0x1F));
    set = (u32)(-set | set) >> 31;
    return set;
}

static inline s8 discovery_entry_text_stage(int index_wide)
{ s16 index = (s16)index_wide; /* skies: narrowed on entry, as on PowerPC */
    u8 level;
    s32 stage;

    level = discovery_price_stage;
    if (index == -1) {
        return -1;
    }
    if (level >= 0x18) {
        return -1;
    }
    stage = 0;
    if (level >= ((DiscoveryEntryTextEntry *)&discovery_entries)[index].low_0E) {
        stage = 2;
    } else if (level >= ((DiscoveryEntryTextEntry *)&discovery_entries)[index].high_0F) {
        stage = 1;
    }
    return stage;
}

/*
 * discovery_entry_text: the text of a discovery entry for its state.
 *
 * Game: which of a discovery record's five texts a list shows: with the entry's flag 0xBAE + index
 *   (or, for kind 0, 0xC62 + index) set it is the first text of the kind; otherwise the text for
 *   the entry's rank against the level byte discovery_price_stage: -1 for index -1 or a level of 0x18 and
 *   above, 2 once the level reaches the record's byte +0x0E, 1 once it reaches +0x0F, else 0.
 * In: index (a record of discovery_entries), kind (0 or not: two families of texts, +0x10/+0x14 and
 *   +0x18/+0x1C/+0x20).
 * Out: the text word, or 0.
 * Side effects: none.
 * Confirmed: read from the code and the decompiled source; not traced
 *   in a run; what the level byte counts is not worked out
 */
s32 discovery_entry_text(int index_wide, int kind_wide)
{ u16 index = (u16)index_wide; u16 kind = (u16)kind_wide; /* skies: narrowed on entry, as on PowerPC */
    if (kind == 0) {
        if (discovery_entry_text_flag(0xBAE + index)) {
            return ((DiscoveryEntryTextEntry *)&discovery_entries)[index].text_10;
        }
        if (discovery_entry_text_flag(0xC62 + index)) {
            return ((DiscoveryEntryTextEntry *)&discovery_entries)[index].text_10;
        }
        switch (discovery_entry_text_stage(index)) {
        case 0:
        case 1:
            return ((DiscoveryEntryTextEntry *)&discovery_entries)[index].text_14;
        case 2:
            return ((DiscoveryEntryTextEntry *)&discovery_entries)[index].text_10;
        }
    } else {
        if (discovery_entry_text_flag(0xBAE + index)) {
            return ((DiscoveryEntryTextEntry *)&discovery_entries)[index].text_18;
        }
        switch (discovery_entry_text_stage(index)) {
        case 0:
            return ((DiscoveryEntryTextEntry *)&discovery_entries)[index].text_20;
        case 1:
            return ((DiscoveryEntryTextEntry *)&discovery_entries)[index].text_1C;
        case 2:
            return ((DiscoveryEntryTextEntry *)&discovery_entries)[index].text_1C;
        }
    }
    return 0;
}

/* --- 0x801BE17C: choose a discovery's description text --- */

/*
 * Departure from the decomp: the
 * discovery table discovery_entries keeps its retail layout (config/data_layouts.json): 89
 * 0x28-byte entries whose text words +0x00/+0x04/+0x08 are guest addresses, read through
 * HOST(), returned as host pointers; the decomp's 8-byte pointers read the table at a
 * 0x30 stride and moved the rank thresholds.
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * Returns the entry's +0x04 text when event flag 0xBAE + id or 0xC62 + id is set;
 * otherwise, by the rank for the current level (discovery_price_stage against the thresholds
 * +0x0E/+0x0F, -1 from level 0x18 or for id -1), +0x00 for rank 0 and +0x08 for ranks
 * 1 and 2, or 0.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

static inline s32 discovery_choose_description_flag(u32 bit)
{
    s32 active = event_flag_bits[bit >> 5] & (1 << (bit & 0x1F));
    return (u32)(-active | active) >> 31;
}

static inline s32 discovery_choose_description_rank(int id_wide)
{
    s16 id = (s16)id_wide; /* skies: narrowed on entry, as on PowerPC */
    u8 level = discovery_price_stage;
    s8 result;

    if (id == -1) {
        return -1;
    }
    if (level >= 0x18) {
        return -1;
    }
    result = 0;
    if (level >= ((DiscoveryChooseDescriptionEntry *)&discovery_entries)[id].threshold_0E) {
        result = 2;
    } else if (level >= ((DiscoveryChooseDescriptionEntry *)&discovery_entries)[id].threshold_0F) {
        result = 1;
    }
    return result;
}
void *discovery_choose_description(s32 id)
{
    u16 index = (u16)id;
    s8 rank;

    if (discovery_choose_description_flag(index + 0xBAE)) {
        return HOST(((DiscoveryChooseDescriptionEntry *)&discovery_entries)[index].unlocked_04);
    }
    if (discovery_choose_description_flag(index + 0xC62)) {
        return HOST(((DiscoveryChooseDescriptionEntry *)&discovery_entries)[index].unlocked_04);
    }
    rank = discovery_choose_description_rank((s16)id);
    switch (rank) {
    case 0:
        return HOST(((DiscoveryChooseDescriptionEntry *)&discovery_entries)[(u16)id].base_00);
    case 1:
        return HOST(((DiscoveryChooseDescriptionEntry *)&discovery_entries)[(u16)id].ranked_08);
    case 2:
        return HOST(((DiscoveryChooseDescriptionEntry *)&discovery_entries)[(u16)id].ranked_08);
    }
    return 0;
}

/* --- 0x801BE2F0: fill a discovery list item's rank and price state --- */

static inline s32 discovery_item_fill_rank_flag(u32 bit)
{
    s32 active = event_flag_bits[bit >> 5] & (1 << (bit & 0x1F));
    return (u32)(-active | active) >> 31;
}

static inline s32 discovery_item_fill_rank_rank(int id_wide)
{ s16 id = (s16)id_wide; /* skies: narrowed on entry, as on PowerPC */
    u8 level = discovery_price_stage;
    s8 result;

    if (id == -1) {
        return -1;
    }
    if (level >= 0x18) {
        return -1;
    }
    result = 0;
    if (level >= ((DiscoveryItemFillRankEntry *)&discovery_entries)[id].threshold_0E) {
        result = 2;
    } else if (level >= ((DiscoveryItemFillRankEntry *)&discovery_entries)[id].threshold_0F) {
        result = 1;
    }
    return result;
}

/*
 * discovery_item_fill_rank: fill a discovery list item's rank and price state.
 *
 * Game: for the ranked discovery list: stores the item's rank, and in mode 0 whether its line is
 *   marked: rank 0 always; ranks 1 and 2 when flag 0xC08 + id or 0xC62 + id is set or the party's
 *   gold (game_progress +0x34C) is below the record's cost for that rank (+0x14, +0x10).
 * In: item (rank at +0, mark at +1, id at +2), mode.
 * Out: none.
 * Side effects: writes the rank and the mark (0 in any other mode).
 * Confirmed: read from the code and the decompiled source; not traced
 *   in a run
 */
void discovery_item_fill_rank(DiscoveryItemFillRankItem *item, int mode_wide)
{ u8 mode = (u8)mode_wide; /* skies: narrowed on entry, as on PowerPC */
    s8 rank;
    u32 required;

    rank = discovery_item_fill_rank_rank(item->id_02);
    item->rank_00 = rank;
    if (mode == 0) {
        switch (rank) {
        case 0:
            item->available_01 = 1;
            return;
        case 1:
            required = ((DiscoveryItemFillRankEntry *)&discovery_entries)[item->id_02].cost_14;
            goto check;
        case 2:
            required = ((DiscoveryItemFillRankEntry *)&discovery_entries)[item->id_02].cost_10;
        check:
            if (discovery_item_fill_rank_flag(item->id_02 + 0xC08) || discovery_item_fill_rank_flag(item->id_02 + 0xC62)) {
                item->available_01 = 1;
                return;
            }
            if (*(u32 *)(((u8 *)&game_progress) + 0x34C) >= required) {
                item->available_01 = 0;
                return;
            }
            item->available_01 = 1;
            return;
        }
    } else {
        item->available_01 = 0;
    }
}

/* --- 0x801BE468: refresh the discovery flags for the current level --- */

static inline s32 discovery_flags_refresh_flag(u32 bit)
{
    u32 mask = 1 << (bit & 0x1F);
    s32 active = mask & event_flag_bits[bit >> 5];
    return (u32)(-active | active) >> 31;
}

static inline void discovery_flags_refresh_set(u32 bit)
{
    event_flag_bits[bit >> 5] |= 1 << (bit & 0x1F);
}

static inline void discovery_flags_refresh_clear(u32 bit)
{
    event_flag_bits[bit >> 5] &= ~(1 << (bit & 0x1F));
}

static inline s32 discovery_flags_refresh_rank(int id_wide, int level_wide)
{ s16 id = (s16)id_wide; u8 level = (u8)level_wide; /* skies: narrowed on entry, as on PowerPC */
    s8 rank;
    DiscoveryFlagsRefreshEntry *entry;

    if (id == -1) {
        return -1;
    }
    if (level >= 0x18) {
        return -1;
    }
    entry = &((DiscoveryFlagsRefreshEntry *)&discovery_entries)[id];
    rank = 0;
    if (level >= entry->threshold_0E) {
        rank = 2;
    } else if (level >= entry->threshold_0F) {
        rank = 1;
    }
    return rank;
}

static inline void discovery_flags_refresh_release(int level_wide)
{ u8 level = (u8)level_wide; /* skies: narrowed on entry, as on PowerPC */
    s32 i;
    s8 rank;
    u32 bit;

    for (i = 0; i < 0x58; i++) {
        rank = discovery_flags_refresh_rank((s16)i, level);
        if (rank == 2) {
            bit = i + 0x8A2;
            if (discovery_flags_refresh_flag(bit)) {
                discovery_flags_refresh_clear(i + 0xC08);
                discovery_flags_refresh_clear(bit);
            }
        }
    }
}

/*
 * discovery_flags_refresh: refresh the discovery flags for the current level.
 *
 * Game: run by the shop screen's task: for every discovery of rank 2 whose flag 0x8A2 + i is set,
 *   clears that flag and 0xC08 + i; then, unless bit 0x00400000 of flag word 0x20 is set, sets or
 *   clears 0xBAE + i by whether the level byte has reached the record's halfword +0x0C, for
 *   entries whose 0xC62 + i is clear.
 * In: none. Reads discovery_price_stage and the 88 records of discovery_entries.
 * Out: none.
 * Side effects: writes game flags 0x8A2, 0xC08 and 0xBAE + i.
 * Confirmed: read from the code and the decompiled source; not traced
 *   in a run; what the level byte and these flag families mean in the game is not worked out
 */
void discovery_flags_refresh(void)
{
    u8 level = discovery_price_stage;
    s32 i;
    u16 required;

    discovery_flags_refresh_release(level);
    if (event_flag_bits[0x20] & 0x00400000) {
        return;
    }
    for (i = 0; i < 0x58; i++) {
        required = ((DiscoveryFlagsRefreshEntry *)&discovery_entries)[i].required_0C;
        if (!discovery_flags_refresh_flag(i + 0xC62)) {
            if (level >= required) {
                discovery_flags_refresh_set(i + 0xBAE);
            } else {
                discovery_flags_refresh_clear(i + 0xBAE);
            }
        }
    }
}

/* --- 0x801BE608: a discovery entry's rank for the current level --- */

static inline s32 row_level_rank(int index_wide)
{ s16 index = (s16)index_wide; /* skies: narrowed on entry, as on PowerPC */
    u8 level = discovery_price_stage;
    s8 result;

    if (index == -1) {
        return -1;
    }
    if (level >= 0x18) {
        return -1;
    }
    result = 0;
    if (level >= ((DiscoveryRankForLevelRow *)&discovery_entries)[index].upper_0E) {
        result = 2;
    } else if (level >= ((DiscoveryRankForLevelRow *)&discovery_entries)[index].lower_0F) {
        result = 1;
    }
    return result;
}

/*
 * discovery_rank_for_level: a discovery entry's rank for the current level.
 *
 * Game: the entry's rank against the level byte discovery_price_stage: -1 for index -1 or a level of 0x18
 *   and above, 2 once the level reaches the record's byte +0x0E, 1 once it reaches +0x0F, else 0.
 * In: index.
 * Out: the rank.
 * Side effects: none.
 * Confirmed: read from the code and the decompiled source; not traced
 *   in a run
 */
s32 discovery_rank_for_level(int index_wide)
{ s16 index = (s16)index_wide; /* skies: narrowed on entry, as on PowerPC */
    return row_level_rank(index);
}

/* --- 0x801BE670: the shop screen task's step --- */

/*
 * Departure from the decomp: the screen
 * state (slot 0, allocated at its retail 0x2C0 bytes by shop_screen_create_task) keeps its retail
 * layout, so its task words (+0x1F4, and the 19 child words from +0x1F8) hold guest
 * addresses (guest.h; tasks live in MEM1), stored with GUEST() and read through HOST();
 * the decomp's view declared 8-byte pointers from host +0x1F8. The scheduler index the
 * screen limits the scheduler to is the task's index, which the host header (task.h)
 * keeps at +0x64; the decomp read retail +0x14, the high half of a link pointer on the
 * host. shop_screen_task, the screen task, is declared a pointer, where the decomp's `u32`
 * store of 0 cleared only its low half.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008; Decision 0009; Decision 0012.
 *
 * States 0-3 fade out, wait for the loader, limit the scheduler to the task's index,
 * load the shop resources (menu_resource_root_load) and create the +0x1F4 child (shop_create_backdrop_task); state
 * 4 creates the children for the shop kind shop_kind (0 and 1; 2 goes to state 12);
 * states 5-11 run the sub-screens; 12 and 13 release the 19 children, end the +0x1F4
 * child, release the shop resources and lift the scheduler limit; 0xFF ends the task
 * and clears shop_screen_task and shop_screen_open.
 */

void shop_screen_task_step(ShopScreenTaskStepRecord *self) {
    u32 index;

    switch (self->state19) {
    case 0:
    case 0xfe:
        self->state19 = 1;
        menu_input_repeat_reset();
        fade_start_to_black(8.0f);
        sound_sequences_scale_master(-0x1f);
        break;
    case 1:
        if (screen_fading != 0) {
            break;
        }
        menu_save_field_view();
        self->state19 = 2;
        break;
    case 2:
        task_set_index_limit(((SkiesTask *)self)->index);
        self->state19 = 3;
        break;
    case 3:
        menu_resource_root_load(shop_screen_task_step_path);
        menu_texture_table_set();
        self->field_1c = 0;
        ((ShopScreenTaskStepData *)self->field_24)->field_12c = 0;
        ((ShopScreenTaskStepData *)self->field_24)->field_11c = 0;
        ((ShopScreenTaskStepData *)self->field_24)->field_120 = 0;
        ((ShopScreenTaskStepData *)self->field_24)->field_1f4 = GUEST(shop_create_backdrop_task(self));
        sound_slots_pause();
        fade_start_from_black(8.0f);
        self->state19 = 4;
        break;
    case 4:
        if (screen_fading != 0) {
            break;
        }
        switch (shop_kind) {
        case 0:
            self->state19 = 5;
            ((ShopScreenTaskStepData *)self->field_24)->field_1f8 = GUEST(shop_create_detail_window(self));
            ((ShopScreenTaskStepData *)self->field_24)->field_1fc = GUEST(shop_gold_window_create(self));
            ((ShopScreenTaskStepData *)self->field_24)->field_204 = GUEST(shop_description_window_create(self, 0, 148.0f));
            ((ShopScreenTaskStepData *)self->field_24)->field_208 = GUEST(shop_description_window_create(self, 1, 212.0f));
            ((ShopScreenTaskStepData *)self->field_24)->field_20c = GUEST(shop_description_window_create(self, 2, 276.0f));
            ((ShopScreenTaskStepData *)self->field_24)->field_01 = 0;
            ((ShopScreenTaskStepData *)self->field_24)->field_02 = 0;
            ((ShopScreenTaskStepData *)self->field_24)->field_06 = 0x50;
            break;
        case 1:
            self->state19 = 5;
            ((ShopScreenTaskStepData *)self->field_24)->field_1f8 = GUEST(shop_create_detail_window(self));
            ((ShopScreenTaskStepData *)self->field_24)->field_1fc = GUEST(shop_gold_window_create(self));
            ((ShopScreenTaskStepData *)self->field_24)->field_204 = GUEST(shop_description_window_create(self, 3, 148.0f));
            ((ShopScreenTaskStepData *)self->field_24)->field_208 = GUEST(shop_description_window_create(self, 4, 212.0f));
            ((ShopScreenTaskStepData *)self->field_24)->field_20c = GUEST(shop_description_window_create(self, 5, 276.0f));
            ((ShopScreenTaskStepData *)self->field_24)->field_210 = GUEST(shop_description_window_create(self, 2, 340.0f));
            ((ShopScreenTaskStepData *)self->field_24)->field_01 = 0;
            ((ShopScreenTaskStepData *)self->field_24)->field_02 = 0;
            ((ShopScreenTaskStepData *)self->field_24)->field_06 = 0x50;
            discovery_flags_refresh();
            break;
        case 2:
            self->state19 = 0xc;
            break;
        }
        break;
    case 5:
        if (shop_kind == 0) {
            shop_screen_three_choice_menu(self);
        } else if (shop_kind == 1) {
            shop_screen_four_choice_menu(self);
        }
        break;
    case 6:
        shop_buy_and_equip_menu(self);
        break;
    case 7:
        shop_item_transaction_menu(self);
        break;
    case 8:
        shop_buy_menu_task(self);
        break;
    case 9:
        shop_item_exchange_menu(self);
        break;
    case 10:
        shop_wanted_list_choice(self);
        break;
    case 11:
        shop_wanted_poster_view(self);
        break;
    case 12:
        fade_start_to_black(8.0f);
        for (index = 0; index < 0x13; index++) {
            shop_release_child_task_slot(self, (u16)index);
        }
        self->state19 = 0xd;
        break;
    case 13:
        if (screen_fading != 0) {
            break;
        }
        for (index = 0; index < 0x13; index++) {
            shop_release_child_task_slot(self, (u16)index);
        }
        ((SkiesTask *)HOST(((ShopScreenTaskStepData *)self->field_24)->field_1f4))->flags |= 0x40;
        ((ShopScreenTaskStepData *)self->field_24)->field_1f4 = 0;
        menu_restore_field_view();
        sound_sequences_apply_levels();
        menu_resource_root_release();
        menu_texture_table_release();
        task_set_index_limit(0x7fffffff);
        fade_start_from_black(8.0f);
        self->state19 = 0xff;
        break;
    case 0xff:
        music_resume_set_aside_copy();
        if (screen_fading == 0) {
            self->flags18 |= 0x40;
            (*(void * *)&shop_screen_task) = 0;
            shop_screen_open = 0;
        }
        break;
    }
}

/* --- 0x801BEA70: creates the shared menu root in mode 1 --- */

/* Creates the shared menu root in mode 1: records mode (0 when above
 * 0x17) and passes value, replaced by 0 when above 3, to shop_screen_create_task.
 */
void menu_root_create_mode1(void *owner, s32 value, int mode_wide) { u8 mode = (u8)mode_wide; /* skies: narrowed on entry, as on PowerPC */
    if (mode <= 0x17) {
        discovery_price_stage = mode;
    } else {
        discovery_price_stage = 0;
    }

    /* lbl_8034BAC0 = 4; unsigned compare, negatives also become 0 */
    if (value > *(const u32 *)lbl_8034BAC0 - 1) {
        shop_screen_create_task(owner, 1, 0, 0);
    } else {
        shop_screen_create_task(owner, 1, value, 0);
    }
}

/* --- 0x801BEAE4: creates the shared menu root in mode 0 with the caller's value --- */

/* Creates the shared menu root in mode 0 with the caller's value. */
void menu_root_create_mode0(void* object, void* value) {
    ((void (*)(void *, int, void *, int))shop_screen_create_task)(object, 0, value, 0);
}

/* --- 0x801BEB10: create the shop screen task --- */

SkiesTask *shop_screen_create_task(void *owner, s32 first, s32 value, s32 third) {
    u32 i;

    (*(s32 *)&shop_screen_open) = 1;
    (*(SkiesTask * *)&shop_screen_task) = task_create_after_parent(owner, shop_screen_task_step);
    shop_screen_task->slots[0] = arena_allocate_counted_flagged_list0(1, 0x2c0);
    shop_screen_task->slots[2] = arena_allocate_counted_flagged_list0(1, 0x224);
    shop_screen_task->slots[3] = arena_allocate_counted_flagged_list0(1, 0x6cc);
    shop_screen_task->slots[1] = arena_allocate_counted_flagged_list0(1, 0x5b8);

    ((ShopScreenCreateTaskPayload2C *)shop_screen_task->slots[2])->field_00 = 0;
    ((ShopScreenCreateTaskPayload2C *)shop_screen_task->slots[2])->field_04 = 0;
    ((ShopScreenCreateTaskPayload2C *)shop_screen_task->slots[2])->field_06 = 0;
    for (i = 0; i < 19; i++) {
        SHOP_STATE(shop_screen_task)->tasks_1F8[i] = 0;
    }

    SHOP_STATE(shop_screen_task)->unknown_128 = (u8)third;
    shop_kind = (u8)first;
    shop_number = (u16)value;
    return (*(SkiesTask * *)&shop_screen_task);
}

/* --- 0x801BECA8: the shop screen's four-choice menu --- */

#define SHOP_SCREEN_FOUR_CHOICE_MENU_RESOURCE(shop_screen_four_choice_menu_data, member) (((ShopScreenFourChoiceMenuResourceWrap *)HOST((shop_screen_four_choice_menu_data)->member))->resource_28)

#define shop_screen_four_choice_menu_data (owner->data_24)

/*
 * Departure from the decomp: the screen
 * state (slot 0 of the screen task shop_screen_create_task creates, 0x2C0 bytes) keeps its retail
 * layout, so its child task words (+0x1F8 + 4 * i) hold guest addresses (guest.h;
 * tasks live in MEM1), read through HOST(); the decomp's view declared 8-byte pointers
 * from host +0x1F8. A child is a task with the host header (task.h), whose visual is
 * slot 1 (retail +0x28, host +0x30); the decomp's view read host +0x28, slot 0.
 * porting rules: "ABI and shop_screen_four_choice_menu_data assumptions to preserve now";
 * Decision 0008; Decision 0009; Decision 0012.
 *
 * Opens the menu's children with their tweens, moves the selection over the four
 * entries, and on a choice closes the menu and moves the screen task to the chosen
 * sub-screen (or back out on cancel).
 */

/* A child task (task.h): its visual is slot 1, retail +0x28, host +0x30. */

void shop_screen_four_choice_menu(ShopScreenFourChoiceMenuOwner *owner)
{
    u16 command;

    switch (shop_screen_four_choice_menu_data->state_02) {
    case 0:
        panel_record_start_transition(SHOP_SCREEN_FOUR_CHOICE_MENU_RESOURCE(shop_screen_four_choice_menu_data, resource_1F8), 6, 4, -8.0f);
        panel_record_set_animation_state(SHOP_SCREEN_FOUR_CHOICE_MENU_RESOURCE(shop_screen_four_choice_menu_data, resource_1F8), 15, 0);
        panel_record_start_transition(SHOP_SCREEN_FOUR_CHOICE_MENU_RESOURCE(shop_screen_four_choice_menu_data, resource_1FC), 6, 4, -8.0f);
        panel_record_set_animation_state(SHOP_SCREEN_FOUR_CHOICE_MENU_RESOURCE(shop_screen_four_choice_menu_data, resource_1FC), 15, 2);
        panel_record_start_transition(SHOP_SCREEN_FOUR_CHOICE_MENU_RESOURCE(shop_screen_four_choice_menu_data, resource_204), 6, 4, -8.0f);
        panel_record_set_animation_state(SHOP_SCREEN_FOUR_CHOICE_MENU_RESOURCE(shop_screen_four_choice_menu_data, resource_204), 15, 4);
        panel_record_start_transition(SHOP_SCREEN_FOUR_CHOICE_MENU_RESOURCE(shop_screen_four_choice_menu_data, resource_208), 6, 4, -8.0f);
        panel_record_set_animation_state(SHOP_SCREEN_FOUR_CHOICE_MENU_RESOURCE(shop_screen_four_choice_menu_data, resource_208), 15, 6);
        panel_record_start_transition(SHOP_SCREEN_FOUR_CHOICE_MENU_RESOURCE(shop_screen_four_choice_menu_data, resource_20C), 6, 4, -8.0f);
        panel_record_set_animation_state(SHOP_SCREEN_FOUR_CHOICE_MENU_RESOURCE(shop_screen_four_choice_menu_data, resource_20C), 15, 8);
        panel_record_start_transition(SHOP_SCREEN_FOUR_CHOICE_MENU_RESOURCE(shop_screen_four_choice_menu_data, resource_210), 6, 4, -8.0f);
        panel_record_set_animation_state(SHOP_SCREEN_FOUR_CHOICE_MENU_RESOURCE(shop_screen_four_choice_menu_data, resource_210), 15, 10);
        shop_screen_four_choice_menu_data->state_02 = 1;
        break;

    case 1:
        if (panel_record_is_animating(SHOP_SCREEN_FOUR_CHOICE_MENU_RESOURCE(shop_screen_four_choice_menu_data, resource_210)) != 0) {
            goto case_1_waiting;
        }
case_1_ready:
        panel_record_set_animation_state(SHOP_SCREEN_FOUR_CHOICE_MENU_RESOURCE(shop_screen_four_choice_menu_data, resource_1F8), 20, 0);
        panel_record_set_animation_state(SHOP_SCREEN_FOUR_CHOICE_MENU_RESOURCE(shop_screen_four_choice_menu_data, resource_1FC), 20, 0);
        panel_record_set_animation_state(SHOP_SCREEN_FOUR_CHOICE_MENU_RESOURCE(shop_screen_four_choice_menu_data, resource_204), 21, 0);
        shop_screen_four_choice_menu_data->state_02 = 2;
        shop_screen_four_choice_menu_data->selection_01 = 0;
        break;
case_1_waiting:
        if ((pad_record_table[0]->pressed & 0x100) == 0) {
            break;
        }
        shop_release_child_visuals(owner);
        goto case_1_ready;

    case 2:
        if (panel_record_is_animating(SHOP_SCREEN_FOUR_CHOICE_MENU_RESOURCE(shop_screen_four_choice_menu_data, resource_204)) == 0 &&
            panel_record_is_animating(SHOP_SCREEN_FOUR_CHOICE_MENU_RESOURCE(shop_screen_four_choice_menu_data, resource_208)) == 0 &&
            panel_record_is_animating(SHOP_SCREEN_FOUR_CHOICE_MENU_RESOURCE(shop_screen_four_choice_menu_data, resource_20C)) == 0 &&
            panel_record_is_animating(SHOP_SCREEN_FOUR_CHOICE_MENU_RESOURCE(shop_screen_four_choice_menu_data, resource_210)) == 0) {
            shop_screen_four_choice_menu_data->state_02 = 3;
            break;
        }
        if ((pad_record_table[0]->held & 8) != 0 &&
            (pad_record_table[0]->held & 4) != 0) {
            shop_release_child_visuals(owner);
            shop_screen_four_choice_menu_data->state_02 = 3;
        }
        break;

    case 3:
        if (menu_input_fires(0, 1) != 0) {
            shop_screen_four_choice_menu_data->state_02 = 10;
            menu_sound_play(5);
            break;
        }
        if (menu_input_fires(0, 4) != 0) {
            if (shop_screen_four_choice_menu_data->selection_01 == 0) {
                shop_screen_four_choice_menu_data->selection_01 = 4;
            }
            shop_screen_four_choice_menu_data->selection_01--;
            goto selection_changed;
        }
        if (menu_input_fires(0, 5) != 0) {
            shop_screen_four_choice_menu_data->selection_01++;
            if (shop_screen_four_choice_menu_data->selection_01 == 4) {
                shop_screen_four_choice_menu_data->selection_01 = 0;
            }
            goto selection_changed;
        }
        goto confirm_selection;

selection_changed:
        menu_sound_play(4);
        command = 20;
        if (shop_screen_four_choice_menu_data->selection_01 == 0) {
            command = 21;
        }
        panel_record_set_animation_state(SHOP_SCREEN_FOUR_CHOICE_MENU_RESOURCE(shop_screen_four_choice_menu_data, resource_204), command, 0);
        command = 20;
        if (shop_screen_four_choice_menu_data->selection_01 == 1) {
            command = 21;
        }
        panel_record_set_animation_state(SHOP_SCREEN_FOUR_CHOICE_MENU_RESOURCE(shop_screen_four_choice_menu_data, resource_208), command, 0);
        command = 20;
        if (shop_screen_four_choice_menu_data->selection_01 == 2) {
            command = 21;
        }
        panel_record_set_animation_state(SHOP_SCREEN_FOUR_CHOICE_MENU_RESOURCE(shop_screen_four_choice_menu_data, resource_20C), command, 0);
        command = 20;
        if (shop_screen_four_choice_menu_data->selection_01 == 3) {
            command = 21;
        }
        panel_record_set_animation_state(SHOP_SCREEN_FOUR_CHOICE_MENU_RESOURCE(shop_screen_four_choice_menu_data, resource_210), command, 0);
        break;

confirm_selection:
        if ((pad_record_table[0]->pressed & 0x100) == 0) {
            break;
        }
        shop_release_child_visuals(owner);
        menu_sound_play_replacing(2);
        switch (shop_screen_four_choice_menu_data->selection_01) {
        case 0:
            panel_record_start_y_move(SHOP_SCREEN_FOUR_CHOICE_MENU_RESOURCE(shop_screen_four_choice_menu_data, resource_1FC), 6, 4, 164.0f);
            panel_record_set_animation_state(SHOP_SCREEN_FOUR_CHOICE_MENU_RESOURCE(shop_screen_four_choice_menu_data, resource_1FC), 15, 0);
            panel_record_start_y_move(SHOP_SCREEN_FOUR_CHOICE_MENU_RESOURCE(shop_screen_four_choice_menu_data, resource_204), 6, -1, 100.0f);
            panel_record_set_animation_state(SHOP_SCREEN_FOUR_CHOICE_MENU_RESOURCE(shop_screen_four_choice_menu_data, resource_204), 15, 0);
            panel_record_start_transition(SHOP_SCREEN_FOUR_CHOICE_MENU_RESOURCE(shop_screen_four_choice_menu_data, resource_208), 6, -1, -260.0f);
            panel_record_set_animation_state(SHOP_SCREEN_FOUR_CHOICE_MENU_RESOURCE(shop_screen_four_choice_menu_data, resource_208), 15, 0);
            panel_record_start_transition(SHOP_SCREEN_FOUR_CHOICE_MENU_RESOURCE(shop_screen_four_choice_menu_data, resource_20C), 6, 4, -260.0f);
            panel_record_set_animation_state(SHOP_SCREEN_FOUR_CHOICE_MENU_RESOURCE(shop_screen_four_choice_menu_data, resource_20C), 15, 1);
            panel_record_start_transition(SHOP_SCREEN_FOUR_CHOICE_MENU_RESOURCE(shop_screen_four_choice_menu_data, resource_210), 6, 4, -260.0f);
            panel_record_set_animation_state(SHOP_SCREEN_FOUR_CHOICE_MENU_RESOURCE(shop_screen_four_choice_menu_data, resource_210), 15, 2);
            shop_screen_four_choice_menu_data->field_03 = 0;
            shop_screen_four_choice_menu_data->state_02 = 4;
            break;
        case 1:
            panel_record_start_y_move(SHOP_SCREEN_FOUR_CHOICE_MENU_RESOURCE(shop_screen_four_choice_menu_data, resource_1FC), 6, 4, 164.0f);
            panel_record_set_animation_state(SHOP_SCREEN_FOUR_CHOICE_MENU_RESOURCE(shop_screen_four_choice_menu_data, resource_1FC), 15, 0);
            panel_record_start_y_move(SHOP_SCREEN_FOUR_CHOICE_MENU_RESOURCE(shop_screen_four_choice_menu_data, resource_208), 6, -1, 100.0f);
            panel_record_set_animation_state(SHOP_SCREEN_FOUR_CHOICE_MENU_RESOURCE(shop_screen_four_choice_menu_data, resource_208), 15, 0);
            panel_record_start_transition(SHOP_SCREEN_FOUR_CHOICE_MENU_RESOURCE(shop_screen_four_choice_menu_data, resource_204), 6, -1, -260.0f);
            panel_record_set_animation_state(SHOP_SCREEN_FOUR_CHOICE_MENU_RESOURCE(shop_screen_four_choice_menu_data, resource_204), 15, 0);
            panel_record_start_transition(SHOP_SCREEN_FOUR_CHOICE_MENU_RESOURCE(shop_screen_four_choice_menu_data, resource_20C), 6, 4, -260.0f);
            panel_record_set_animation_state(SHOP_SCREEN_FOUR_CHOICE_MENU_RESOURCE(shop_screen_four_choice_menu_data, resource_20C), 15, 1);
            panel_record_start_transition(SHOP_SCREEN_FOUR_CHOICE_MENU_RESOURCE(shop_screen_four_choice_menu_data, resource_210), 6, 4, -260.0f);
            panel_record_set_animation_state(SHOP_SCREEN_FOUR_CHOICE_MENU_RESOURCE(shop_screen_four_choice_menu_data, resource_210), 15, 2);
            shop_screen_four_choice_menu_data->field_03 = 0;
            shop_screen_four_choice_menu_data->state_02 = 6;
            break;
        case 2:
            panel_record_start_transition(SHOP_SCREEN_FOUR_CHOICE_MENU_RESOURCE(shop_screen_four_choice_menu_data, resource_1FC), 6, 4, -260.0f);
            panel_record_set_animation_state(SHOP_SCREEN_FOUR_CHOICE_MENU_RESOURCE(shop_screen_four_choice_menu_data, resource_1FC), 15, 0);
            panel_record_start_transition(SHOP_SCREEN_FOUR_CHOICE_MENU_RESOURCE(shop_screen_four_choice_menu_data, resource_204), 6, -1, -260.0f);
            panel_record_set_animation_state(SHOP_SCREEN_FOUR_CHOICE_MENU_RESOURCE(shop_screen_four_choice_menu_data, resource_204), 15, 0);
            panel_record_start_transition(SHOP_SCREEN_FOUR_CHOICE_MENU_RESOURCE(shop_screen_four_choice_menu_data, resource_208), 6, 4, -260.0f);
            panel_record_set_animation_state(SHOP_SCREEN_FOUR_CHOICE_MENU_RESOURCE(shop_screen_four_choice_menu_data, resource_208), 15, 0);
            panel_record_start_y_move(SHOP_SCREEN_FOUR_CHOICE_MENU_RESOURCE(shop_screen_four_choice_menu_data, resource_20C), 6, -1, 100.0f);
            panel_record_set_animation_state(SHOP_SCREEN_FOUR_CHOICE_MENU_RESOURCE(shop_screen_four_choice_menu_data, resource_20C), 15, 1);
            panel_record_start_transition(SHOP_SCREEN_FOUR_CHOICE_MENU_RESOURCE(shop_screen_four_choice_menu_data, resource_210), 6, 4, -260.0f);
            panel_record_set_animation_state(SHOP_SCREEN_FOUR_CHOICE_MENU_RESOURCE(shop_screen_four_choice_menu_data, resource_210), 15, 2);
            shop_screen_four_choice_menu_data->field_03 = 0;
            shop_screen_four_choice_menu_data->state_02 = 8;
            break;
        case 3:
            shop_screen_four_choice_menu_data->state_02 = 10;
            break;
        }
        break;

    case 8:
        if (panel_record_is_animating(SHOP_SCREEN_FOUR_CHOICE_MENU_RESOURCE(shop_screen_four_choice_menu_data, resource_1FC)) == 0) {
            shop_screen_four_choice_menu_data->state_02 = 9;
            SHOP_SCREEN_FOUR_CHOICE_MENU_RESOURCE(shop_screen_four_choice_menu_data, resource_20C)->active_40 = 0;
            panel_record_set_animation_state(SHOP_SCREEN_FOUR_CHOICE_MENU_RESOURCE(shop_screen_four_choice_menu_data, resource_20C), 20, 0);
        }
        break;

    case 9:
        owner->outer_state_19 = 10;
        shop_screen_four_choice_menu_data->state_02 = 17;
        break;

    case 4:
        if (panel_record_is_animating(SHOP_SCREEN_FOUR_CHOICE_MENU_RESOURCE(shop_screen_four_choice_menu_data, resource_1FC)) == 0) {
            shop_screen_four_choice_menu_data->state_02 = 5;
            SHOP_SCREEN_FOUR_CHOICE_MENU_RESOURCE(shop_screen_four_choice_menu_data, resource_204)->active_40 = 0;
            panel_record_set_animation_state(SHOP_SCREEN_FOUR_CHOICE_MENU_RESOURCE(shop_screen_four_choice_menu_data, resource_204), 20, 0);
        }
        break;

    case 5:
        owner->outer_state_19 = 8;
        shop_screen_four_choice_menu_data->state_02 = 13;
        break;

    case 6:
        if (panel_record_is_animating(SHOP_SCREEN_FOUR_CHOICE_MENU_RESOURCE(shop_screen_four_choice_menu_data, resource_1FC)) == 0) {
            shop_screen_four_choice_menu_data->state_02 = 7;
            SHOP_SCREEN_FOUR_CHOICE_MENU_RESOURCE(shop_screen_four_choice_menu_data, resource_208)->active_40 = 0;
            panel_record_set_animation_state(SHOP_SCREEN_FOUR_CHOICE_MENU_RESOURCE(shop_screen_four_choice_menu_data, resource_208), 20, 0);
        }
        break;

    case 7:
        owner->outer_state_19 = 9;
        shop_screen_four_choice_menu_data->state_02 = 15;
        break;

    case 10:
        panel_record_set_animation_state(SHOP_SCREEN_FOUR_CHOICE_MENU_RESOURCE(shop_screen_four_choice_menu_data, resource_1F8), 21, 0);
        panel_record_set_animation_state(SHOP_SCREEN_FOUR_CHOICE_MENU_RESOURCE(shop_screen_four_choice_menu_data, resource_1FC), 21, 0);
        panel_record_set_animation_state(SHOP_SCREEN_FOUR_CHOICE_MENU_RESOURCE(shop_screen_four_choice_menu_data, resource_204), 20, 0);
        panel_record_set_animation_state(SHOP_SCREEN_FOUR_CHOICE_MENU_RESOURCE(shop_screen_four_choice_menu_data, resource_208), 20, 0);
        panel_record_set_animation_state(SHOP_SCREEN_FOUR_CHOICE_MENU_RESOURCE(shop_screen_four_choice_menu_data, resource_20C), 20, 0);
        panel_record_set_animation_state(SHOP_SCREEN_FOUR_CHOICE_MENU_RESOURCE(shop_screen_four_choice_menu_data, resource_210), 20, 0);
        shop_screen_four_choice_menu_data->state_02 = 11;
        break;

    case 11:
        if (panel_record_is_animating(SHOP_SCREEN_FOUR_CHOICE_MENU_RESOURCE(shop_screen_four_choice_menu_data, resource_1F8)) == 0) {
            panel_record_start_transition(SHOP_SCREEN_FOUR_CHOICE_MENU_RESOURCE(shop_screen_four_choice_menu_data, resource_1F8), 6, 5, -260.0f);
            panel_record_set_animation_state(SHOP_SCREEN_FOUR_CHOICE_MENU_RESOURCE(shop_screen_four_choice_menu_data, resource_1F8), 15, 0);
            panel_record_start_transition(SHOP_SCREEN_FOUR_CHOICE_MENU_RESOURCE(shop_screen_four_choice_menu_data, resource_1FC), 6, 5, -260.0f);
            panel_record_set_animation_state(SHOP_SCREEN_FOUR_CHOICE_MENU_RESOURCE(shop_screen_four_choice_menu_data, resource_1FC), 15, 2);
            panel_record_start_transition(SHOP_SCREEN_FOUR_CHOICE_MENU_RESOURCE(shop_screen_four_choice_menu_data, resource_204), 6, 5, -260.0f);
            panel_record_set_animation_state(SHOP_SCREEN_FOUR_CHOICE_MENU_RESOURCE(shop_screen_four_choice_menu_data, resource_204), 15, 4);
            panel_record_start_transition(SHOP_SCREEN_FOUR_CHOICE_MENU_RESOURCE(shop_screen_four_choice_menu_data, resource_208), 6, 5, -260.0f);
            panel_record_set_animation_state(SHOP_SCREEN_FOUR_CHOICE_MENU_RESOURCE(shop_screen_four_choice_menu_data, resource_208), 15, 6);
            panel_record_start_transition(SHOP_SCREEN_FOUR_CHOICE_MENU_RESOURCE(shop_screen_four_choice_menu_data, resource_20C), 6, 5, -260.0f);
            panel_record_set_animation_state(SHOP_SCREEN_FOUR_CHOICE_MENU_RESOURCE(shop_screen_four_choice_menu_data, resource_20C), 15, 8);
            panel_record_start_transition(SHOP_SCREEN_FOUR_CHOICE_MENU_RESOURCE(shop_screen_four_choice_menu_data, resource_210), 6, 5, -260.0f);
            panel_record_set_animation_state(SHOP_SCREEN_FOUR_CHOICE_MENU_RESOURCE(shop_screen_four_choice_menu_data, resource_210), 15, 10);
            shop_screen_four_choice_menu_data->state_02 = 12;
        } else if (menu_input_fires(0, 1) != 0) {
            shop_release_child_visuals(owner);
            shop_screen_four_choice_menu_data->state_02 = 12;
        }
        break;

    case 12:
        if (panel_record_is_animating(SHOP_SCREEN_FOUR_CHOICE_MENU_RESOURCE(shop_screen_four_choice_menu_data, resource_210)) == 0) {
            owner->outer_state_19 = 12;
        }
        break;

    case 17:
        SHOP_SCREEN_FOUR_CHOICE_MENU_RESOURCE(shop_screen_four_choice_menu_data, resource_20C)->active_40 = 1;
        panel_record_set_animation_state(SHOP_SCREEN_FOUR_CHOICE_MENU_RESOURCE(shop_screen_four_choice_menu_data, resource_20C), 21, 0);
        shop_screen_four_choice_menu_data->state_02 = 18;
        /* fall through */
    case 18:
        if (panel_record_is_animating(SHOP_SCREEN_FOUR_CHOICE_MENU_RESOURCE(shop_screen_four_choice_menu_data, resource_20C)) != 0) {
            break;
        }
        panel_record_start_transition(SHOP_SCREEN_FOUR_CHOICE_MENU_RESOURCE(shop_screen_four_choice_menu_data, resource_1FC), 6, 5, -8.0f);
        panel_record_set_animation_state(SHOP_SCREEN_FOUR_CHOICE_MENU_RESOURCE(shop_screen_four_choice_menu_data, resource_1FC), 15, 0);
        panel_record_start_y_move(SHOP_SCREEN_FOUR_CHOICE_MENU_RESOURCE(shop_screen_four_choice_menu_data, resource_20C), 6, -1, 276.0f);
        panel_record_set_animation_state(SHOP_SCREEN_FOUR_CHOICE_MENU_RESOURCE(shop_screen_four_choice_menu_data, resource_20C), 15, 0);
        panel_record_start_transition(SHOP_SCREEN_FOUR_CHOICE_MENU_RESOURCE(shop_screen_four_choice_menu_data, resource_208), 6, -1, -8.0f);
        panel_record_set_animation_state(SHOP_SCREEN_FOUR_CHOICE_MENU_RESOURCE(shop_screen_four_choice_menu_data, resource_208), 15, 0);
        panel_record_start_transition(SHOP_SCREEN_FOUR_CHOICE_MENU_RESOURCE(shop_screen_four_choice_menu_data, resource_204), 6, 5, -8.0f);
        panel_record_set_animation_state(SHOP_SCREEN_FOUR_CHOICE_MENU_RESOURCE(shop_screen_four_choice_menu_data, resource_204), 15, 1);
        panel_record_start_transition(SHOP_SCREEN_FOUR_CHOICE_MENU_RESOURCE(shop_screen_four_choice_menu_data, resource_210), 6, 5, -8.0f);
        panel_record_set_animation_state(SHOP_SCREEN_FOUR_CHOICE_MENU_RESOURCE(shop_screen_four_choice_menu_data, resource_210), 15, 2);
        shop_screen_four_choice_menu_data->state_02 = 19;
        break;

    case 13:
        SHOP_SCREEN_FOUR_CHOICE_MENU_RESOURCE(shop_screen_four_choice_menu_data, resource_204)->active_40 = 1;
        panel_record_set_animation_state(SHOP_SCREEN_FOUR_CHOICE_MENU_RESOURCE(shop_screen_four_choice_menu_data, resource_204), 21, 0);
        shop_screen_four_choice_menu_data->state_02 = 14;
        /* fall through */
    case 14:
        if (panel_record_is_animating(SHOP_SCREEN_FOUR_CHOICE_MENU_RESOURCE(shop_screen_four_choice_menu_data, resource_204)) != 0) {
            break;
        }
        panel_record_start_y_move(SHOP_SCREEN_FOUR_CHOICE_MENU_RESOURCE(shop_screen_four_choice_menu_data, resource_1FC), 6, 5, 100.0f);
        panel_record_set_animation_state(SHOP_SCREEN_FOUR_CHOICE_MENU_RESOURCE(shop_screen_four_choice_menu_data, resource_1FC), 15, 0);
        panel_record_start_y_move(SHOP_SCREEN_FOUR_CHOICE_MENU_RESOURCE(shop_screen_four_choice_menu_data, resource_204), 6, -1, 148.0f);
        panel_record_set_animation_state(SHOP_SCREEN_FOUR_CHOICE_MENU_RESOURCE(shop_screen_four_choice_menu_data, resource_204), 15, 0);
        panel_record_start_transition(SHOP_SCREEN_FOUR_CHOICE_MENU_RESOURCE(shop_screen_four_choice_menu_data, resource_208), 6, -1, -8.0f);
        panel_record_set_animation_state(SHOP_SCREEN_FOUR_CHOICE_MENU_RESOURCE(shop_screen_four_choice_menu_data, resource_208), 15, 0);
        panel_record_start_transition(SHOP_SCREEN_FOUR_CHOICE_MENU_RESOURCE(shop_screen_four_choice_menu_data, resource_20C), 6, 5, -8.0f);
        panel_record_set_animation_state(SHOP_SCREEN_FOUR_CHOICE_MENU_RESOURCE(shop_screen_four_choice_menu_data, resource_20C), 15, 1);
        panel_record_start_transition(SHOP_SCREEN_FOUR_CHOICE_MENU_RESOURCE(shop_screen_four_choice_menu_data, resource_210), 6, 5, -8.0f);
        panel_record_set_animation_state(SHOP_SCREEN_FOUR_CHOICE_MENU_RESOURCE(shop_screen_four_choice_menu_data, resource_210), 15, 2);
        shop_screen_four_choice_menu_data->state_02 = 19;
        break;

    case 15:
        SHOP_SCREEN_FOUR_CHOICE_MENU_RESOURCE(shop_screen_four_choice_menu_data, resource_208)->active_40 = 1;
        panel_record_set_animation_state(SHOP_SCREEN_FOUR_CHOICE_MENU_RESOURCE(shop_screen_four_choice_menu_data, resource_208), 21, 0);
        shop_screen_four_choice_menu_data->state_02 = 16;
        /* fall through */
    case 16:
        if (panel_record_is_animating(SHOP_SCREEN_FOUR_CHOICE_MENU_RESOURCE(shop_screen_four_choice_menu_data, resource_208)) != 0) {
            break;
        }
        panel_record_start_y_move(SHOP_SCREEN_FOUR_CHOICE_MENU_RESOURCE(shop_screen_four_choice_menu_data, resource_1FC), 6, 5, 100.0f);
        panel_record_set_animation_state(SHOP_SCREEN_FOUR_CHOICE_MENU_RESOURCE(shop_screen_four_choice_menu_data, resource_1FC), 15, 0);
        panel_record_start_y_move(SHOP_SCREEN_FOUR_CHOICE_MENU_RESOURCE(shop_screen_four_choice_menu_data, resource_208), 6, -1, 212.0f);
        panel_record_set_animation_state(SHOP_SCREEN_FOUR_CHOICE_MENU_RESOURCE(shop_screen_four_choice_menu_data, resource_208), 15, 0);
        panel_record_start_transition(SHOP_SCREEN_FOUR_CHOICE_MENU_RESOURCE(shop_screen_four_choice_menu_data, resource_204), 6, -1, -8.0f);
        panel_record_set_animation_state(SHOP_SCREEN_FOUR_CHOICE_MENU_RESOURCE(shop_screen_four_choice_menu_data, resource_204), 15, 0);
        panel_record_start_transition(SHOP_SCREEN_FOUR_CHOICE_MENU_RESOURCE(shop_screen_four_choice_menu_data, resource_20C), 6, 5, -8.0f);
        panel_record_set_animation_state(SHOP_SCREEN_FOUR_CHOICE_MENU_RESOURCE(shop_screen_four_choice_menu_data, resource_20C), 15, 1);
        panel_record_start_transition(SHOP_SCREEN_FOUR_CHOICE_MENU_RESOURCE(shop_screen_four_choice_menu_data, resource_210), 6, 5, -8.0f);
        panel_record_set_animation_state(SHOP_SCREEN_FOUR_CHOICE_MENU_RESOURCE(shop_screen_four_choice_menu_data, resource_210), 15, 2);
        shop_screen_four_choice_menu_data->state_02 = 19;
        break;

    case 19:
        if (menu_input_fires(0, 1) != 0) {
            shop_release_child_visuals(owner);
            shop_screen_four_choice_menu_data->state_02 = 3;
        } else if (panel_record_is_animating(SHOP_SCREEN_FOUR_CHOICE_MENU_RESOURCE(shop_screen_four_choice_menu_data, resource_208)) == 0) {
            shop_screen_four_choice_menu_data->state_02 = 3;
        }
        break;
    }
}

#undef shop_screen_four_choice_menu_data

/* --- 0x801BFC84: the shop screen's three-choice menu --- */

#define SHOP_SCREEN_THREE_CHOICE_MENU_RESOURCE(shop_screen_three_choice_menu_data, member) (((ShopScreenFourChoiceMenuResourceWrap *)HOST((shop_screen_three_choice_menu_data)->member))->resource_28)

#define shop_screen_three_choice_menu_data (owner->data_24)

/*
 * Departure from the decomp: the screen
 * state (slot 0 of the screen task shop_screen_create_task creates, 0x2C0 bytes) keeps its retail
 * layout, so its child task words (+0x1F8 + 4 * i) hold guest addresses (guest.h;
 * tasks live in MEM1), read through HOST(); the decomp's view declared 8-byte pointers
 * from host +0x1F8. A child is a task with the host header (task.h), whose visual is
 * slot 1 (retail +0x28, host +0x30); the decomp's view read host +0x28, slot 0.
 * porting rules: "ABI and shop_screen_three_choice_menu_data assumptions to preserve now";
 * Decision 0008; Decision 0009; Decision 0012.
 *
 * Opens the menu's children with their tweens, moves the selection over the three
 * entries, and on a choice closes the menu and moves the screen task to the chosen
 * sub-screen (or back out on cancel).
 */

/* A child task (task.h): its visual is slot 1, retail +0x28, host +0x30. */

void shop_screen_three_choice_menu(ShopScreenThreeChoiceMenuOwner *owner)
{
    u16 command;

    switch (shop_screen_three_choice_menu_data->state_02) {
    case 0:
        panel_record_start_transition(SHOP_SCREEN_THREE_CHOICE_MENU_RESOURCE(shop_screen_three_choice_menu_data, resource_1F8), 6, 4, -8.0f);
        panel_record_set_animation_state(SHOP_SCREEN_THREE_CHOICE_MENU_RESOURCE(shop_screen_three_choice_menu_data, resource_1F8), 15, 0);
        panel_record_start_transition(SHOP_SCREEN_THREE_CHOICE_MENU_RESOURCE(shop_screen_three_choice_menu_data, resource_1FC), 6, 4, -8.0f);
        panel_record_set_animation_state(SHOP_SCREEN_THREE_CHOICE_MENU_RESOURCE(shop_screen_three_choice_menu_data, resource_1FC), 15, 2);
        panel_record_start_transition(SHOP_SCREEN_THREE_CHOICE_MENU_RESOURCE(shop_screen_three_choice_menu_data, resource_204), 6, 4, -8.0f);
        panel_record_set_animation_state(SHOP_SCREEN_THREE_CHOICE_MENU_RESOURCE(shop_screen_three_choice_menu_data, resource_204), 15, 4);
        panel_record_start_transition(SHOP_SCREEN_THREE_CHOICE_MENU_RESOURCE(shop_screen_three_choice_menu_data, resource_208), 6, 4, -8.0f);
        panel_record_set_animation_state(SHOP_SCREEN_THREE_CHOICE_MENU_RESOURCE(shop_screen_three_choice_menu_data, resource_208), 15, 6);
        panel_record_start_transition(SHOP_SCREEN_THREE_CHOICE_MENU_RESOURCE(shop_screen_three_choice_menu_data, resource_20C), 6, 4, -8.0f);
        panel_record_set_animation_state(SHOP_SCREEN_THREE_CHOICE_MENU_RESOURCE(shop_screen_three_choice_menu_data, resource_20C), 15, 8);
        shop_screen_three_choice_menu_data->state_02 = 1;
        break;

    case 1:
        if (panel_record_is_animating(SHOP_SCREEN_THREE_CHOICE_MENU_RESOURCE(shop_screen_three_choice_menu_data, resource_20C)) != 0) {
            goto case_1_waiting;
        }
case_1_ready:
        panel_record_set_animation_state(SHOP_SCREEN_THREE_CHOICE_MENU_RESOURCE(shop_screen_three_choice_menu_data, resource_1F8), 20, 0);
        panel_record_set_animation_state(SHOP_SCREEN_THREE_CHOICE_MENU_RESOURCE(shop_screen_three_choice_menu_data, resource_1FC), 20, 0);
        panel_record_set_animation_state(SHOP_SCREEN_THREE_CHOICE_MENU_RESOURCE(shop_screen_three_choice_menu_data, resource_204), 21, 0);
        shop_screen_three_choice_menu_data->state_02 = 2;
        shop_screen_three_choice_menu_data->selection_01 = 0;
        break;
case_1_waiting:
        if ((pad_record_table[0]->pressed & 0x100) == 0) {
            break;
        }
        shop_release_child_visuals(owner);
        goto case_1_ready;

    case 2:
        if (panel_record_is_animating(SHOP_SCREEN_THREE_CHOICE_MENU_RESOURCE(shop_screen_three_choice_menu_data, resource_204)) == 0 &&
            panel_record_is_animating(SHOP_SCREEN_THREE_CHOICE_MENU_RESOURCE(shop_screen_three_choice_menu_data, resource_208)) == 0 &&
            panel_record_is_animating(SHOP_SCREEN_THREE_CHOICE_MENU_RESOURCE(shop_screen_three_choice_menu_data, resource_20C)) == 0) {
            shop_screen_three_choice_menu_data->state_02 = 3;
            break;
        }
        if ((pad_record_table[0]->held & 8) != 0 &&
            (pad_record_table[0]->held & 4) != 0) {
            shop_release_child_visuals(owner);
            shop_screen_three_choice_menu_data->state_02 = 3;
        }
        break;

    case 3:
        if (menu_input_fires(0, 1) != 0) {
            shop_screen_three_choice_menu_data->state_02 = 10;
            menu_sound_play(5);
            break;
        }
        if (menu_input_fires(0, 4) != 0) {
            if (shop_screen_three_choice_menu_data->selection_01 == 0) {
                shop_screen_three_choice_menu_data->selection_01 = 3;
            }
            shop_screen_three_choice_menu_data->selection_01--;
            goto selection_changed;
        }
        if (menu_input_fires(0, 5) != 0) {
            shop_screen_three_choice_menu_data->selection_01++;
            if (shop_screen_three_choice_menu_data->selection_01 == 3) {
                shop_screen_three_choice_menu_data->selection_01 = 0;
            }
            goto selection_changed;
        }
        goto confirm_selection;

selection_changed:
        menu_sound_play(4);
        command = 20;
        if (shop_screen_three_choice_menu_data->selection_01 == 0) {
            command = 21;
        }
        panel_record_set_animation_state(SHOP_SCREEN_THREE_CHOICE_MENU_RESOURCE(shop_screen_three_choice_menu_data, resource_204), command, 0);
        command = 20;
        if (shop_screen_three_choice_menu_data->selection_01 == 1) {
            command = 21;
        }
        panel_record_set_animation_state(SHOP_SCREEN_THREE_CHOICE_MENU_RESOURCE(shop_screen_three_choice_menu_data, resource_208), command, 0);
        command = 20;
        if (shop_screen_three_choice_menu_data->selection_01 == 2) {
            command = 21;
        }
        panel_record_set_animation_state(SHOP_SCREEN_THREE_CHOICE_MENU_RESOURCE(shop_screen_three_choice_menu_data, resource_20C), command, 0);
        break;

confirm_selection:
        if ((pad_record_table[0]->pressed & 0x100) == 0) {
            break;
        }
        shop_release_child_visuals(owner);
        menu_sound_play_replacing(2);
        switch (shop_screen_three_choice_menu_data->selection_01) {
        case 0:
            panel_record_start_y_move(SHOP_SCREEN_THREE_CHOICE_MENU_RESOURCE(shop_screen_three_choice_menu_data, resource_1FC), 6, 4, 164.0f);
            panel_record_set_animation_state(SHOP_SCREEN_THREE_CHOICE_MENU_RESOURCE(shop_screen_three_choice_menu_data, resource_1FC), 15, 0);
            panel_record_start_y_move(SHOP_SCREEN_THREE_CHOICE_MENU_RESOURCE(shop_screen_three_choice_menu_data, resource_204), 6, -1, 100.0f);
            panel_record_set_animation_state(SHOP_SCREEN_THREE_CHOICE_MENU_RESOURCE(shop_screen_three_choice_menu_data, resource_204), 15, 0);
            panel_record_start_transition(SHOP_SCREEN_THREE_CHOICE_MENU_RESOURCE(shop_screen_three_choice_menu_data, resource_208), 6, -1, -260.0f);
            panel_record_set_animation_state(SHOP_SCREEN_THREE_CHOICE_MENU_RESOURCE(shop_screen_three_choice_menu_data, resource_208), 15, 0);
            panel_record_start_transition(SHOP_SCREEN_THREE_CHOICE_MENU_RESOURCE(shop_screen_three_choice_menu_data, resource_20C), 6, 4, -260.0f);
            panel_record_set_animation_state(SHOP_SCREEN_THREE_CHOICE_MENU_RESOURCE(shop_screen_three_choice_menu_data, resource_20C), 15, 2);
            shop_screen_three_choice_menu_data->field_03 = 0;
            shop_screen_three_choice_menu_data->state_02 = 4;
            break;
        case 1:
            panel_record_start_y_move(SHOP_SCREEN_THREE_CHOICE_MENU_RESOURCE(shop_screen_three_choice_menu_data, resource_1FC), 6, 4, 164.0f);
            panel_record_set_animation_state(SHOP_SCREEN_THREE_CHOICE_MENU_RESOURCE(shop_screen_three_choice_menu_data, resource_1FC), 15, 0);
            panel_record_start_y_move(SHOP_SCREEN_THREE_CHOICE_MENU_RESOURCE(shop_screen_three_choice_menu_data, resource_208), 6, -1, 100.0f);
            panel_record_set_animation_state(SHOP_SCREEN_THREE_CHOICE_MENU_RESOURCE(shop_screen_three_choice_menu_data, resource_208), 15, 0);
            panel_record_start_transition(SHOP_SCREEN_THREE_CHOICE_MENU_RESOURCE(shop_screen_three_choice_menu_data, resource_204), 6, -1, -260.0f);
            panel_record_set_animation_state(SHOP_SCREEN_THREE_CHOICE_MENU_RESOURCE(shop_screen_three_choice_menu_data, resource_204), 15, 0);
            panel_record_start_transition(SHOP_SCREEN_THREE_CHOICE_MENU_RESOURCE(shop_screen_three_choice_menu_data, resource_20C), 6, 4, -260.0f);
            panel_record_set_animation_state(SHOP_SCREEN_THREE_CHOICE_MENU_RESOURCE(shop_screen_three_choice_menu_data, resource_20C), 15, 2);
            shop_screen_three_choice_menu_data->field_03 = 0;
            shop_screen_three_choice_menu_data->state_02 = 6;
            break;
        case 2:
            shop_screen_three_choice_menu_data->state_02 = 10;
            break;
        }
        break;

    case 4:
        if (panel_record_is_animating(SHOP_SCREEN_THREE_CHOICE_MENU_RESOURCE(shop_screen_three_choice_menu_data, resource_1FC)) == 0) {
            shop_screen_three_choice_menu_data->state_02 = 5;
            SHOP_SCREEN_THREE_CHOICE_MENU_RESOURCE(shop_screen_three_choice_menu_data, resource_204)->active_40 = 0;
            panel_record_set_animation_state(SHOP_SCREEN_THREE_CHOICE_MENU_RESOURCE(shop_screen_three_choice_menu_data, resource_204), 20, 0);
        }
        break;

    case 5:
        if (shop_kind == 0) {
            owner->outer_state_19 = 6;
        } else {
            owner->outer_state_19 = 8;
        }
        shop_screen_three_choice_menu_data->state_02 = 13;
        break;

    case 6:
        if (panel_record_is_animating(SHOP_SCREEN_THREE_CHOICE_MENU_RESOURCE(shop_screen_three_choice_menu_data, resource_1FC)) == 0) {
            shop_screen_three_choice_menu_data->state_02 = 7;
            SHOP_SCREEN_THREE_CHOICE_MENU_RESOURCE(shop_screen_three_choice_menu_data, resource_208)->active_40 = 0;
            panel_record_set_animation_state(SHOP_SCREEN_THREE_CHOICE_MENU_RESOURCE(shop_screen_three_choice_menu_data, resource_208), 20, 0);
        }
        break;

    case 7:
        if (shop_kind == 0) {
            owner->outer_state_19 = 7;
        } else {
            owner->outer_state_19 = 9;
        }
        shop_screen_three_choice_menu_data->state_02 = 15;
        break;

    case 8:
    case 9:
        break;

    case 10:
        panel_record_set_animation_state(SHOP_SCREEN_THREE_CHOICE_MENU_RESOURCE(shop_screen_three_choice_menu_data, resource_1F8), 21, 0);
        panel_record_set_animation_state(SHOP_SCREEN_THREE_CHOICE_MENU_RESOURCE(shop_screen_three_choice_menu_data, resource_1FC), 21, 0);
        panel_record_set_animation_state(SHOP_SCREEN_THREE_CHOICE_MENU_RESOURCE(shop_screen_three_choice_menu_data, resource_204), 20, 0);
        panel_record_set_animation_state(SHOP_SCREEN_THREE_CHOICE_MENU_RESOURCE(shop_screen_three_choice_menu_data, resource_208), 20, 0);
        panel_record_set_animation_state(SHOP_SCREEN_THREE_CHOICE_MENU_RESOURCE(shop_screen_three_choice_menu_data, resource_20C), 20, 0);
        shop_screen_three_choice_menu_data->state_02 = 11;
        break;

    case 11:
        if (panel_record_is_animating(SHOP_SCREEN_THREE_CHOICE_MENU_RESOURCE(shop_screen_three_choice_menu_data, resource_1F8)) == 0) {
            panel_record_start_transition(SHOP_SCREEN_THREE_CHOICE_MENU_RESOURCE(shop_screen_three_choice_menu_data, resource_1F8), 6, 5, -260.0f);
            panel_record_set_animation_state(SHOP_SCREEN_THREE_CHOICE_MENU_RESOURCE(shop_screen_three_choice_menu_data, resource_1F8), 15, 0);
            panel_record_start_transition(SHOP_SCREEN_THREE_CHOICE_MENU_RESOURCE(shop_screen_three_choice_menu_data, resource_1FC), 6, 5, -260.0f);
            panel_record_set_animation_state(SHOP_SCREEN_THREE_CHOICE_MENU_RESOURCE(shop_screen_three_choice_menu_data, resource_1FC), 15, 2);
            panel_record_start_transition(SHOP_SCREEN_THREE_CHOICE_MENU_RESOURCE(shop_screen_three_choice_menu_data, resource_204), 6, 5, -260.0f);
            panel_record_set_animation_state(SHOP_SCREEN_THREE_CHOICE_MENU_RESOURCE(shop_screen_three_choice_menu_data, resource_204), 15, 4);
            panel_record_start_transition(SHOP_SCREEN_THREE_CHOICE_MENU_RESOURCE(shop_screen_three_choice_menu_data, resource_208), 6, 5, -260.0f);
            panel_record_set_animation_state(SHOP_SCREEN_THREE_CHOICE_MENU_RESOURCE(shop_screen_three_choice_menu_data, resource_208), 15, 6);
            panel_record_start_transition(SHOP_SCREEN_THREE_CHOICE_MENU_RESOURCE(shop_screen_three_choice_menu_data, resource_20C), 6, 5, -260.0f);
            panel_record_set_animation_state(SHOP_SCREEN_THREE_CHOICE_MENU_RESOURCE(shop_screen_three_choice_menu_data, resource_20C), 15, 8);
            shop_screen_three_choice_menu_data->state_02 = 12;
        } else if (menu_input_fires(0, 1) != 0) {
            shop_release_child_visuals(owner);
            shop_screen_three_choice_menu_data->state_02 = 12;
        }
        break;

    case 12:
        if (panel_record_is_animating(SHOP_SCREEN_THREE_CHOICE_MENU_RESOURCE(shop_screen_three_choice_menu_data, resource_20C)) == 0) {
            owner->outer_state_19 = 12;
        }
        break;

    case 13:
        SHOP_SCREEN_THREE_CHOICE_MENU_RESOURCE(shop_screen_three_choice_menu_data, resource_204)->active_40 = 1;
        panel_record_set_animation_state(SHOP_SCREEN_THREE_CHOICE_MENU_RESOURCE(shop_screen_three_choice_menu_data, resource_204), 21, 0);
        shop_screen_three_choice_menu_data->state_02 = 14;
        /* fall through */
    case 14:
        if (panel_record_is_animating(SHOP_SCREEN_THREE_CHOICE_MENU_RESOURCE(shop_screen_three_choice_menu_data, resource_204)) != 0) {
            break;
        }
        panel_record_start_y_move(SHOP_SCREEN_THREE_CHOICE_MENU_RESOURCE(shop_screen_three_choice_menu_data, resource_1FC), 6, 5, 100.0f);
        panel_record_set_animation_state(SHOP_SCREEN_THREE_CHOICE_MENU_RESOURCE(shop_screen_three_choice_menu_data, resource_1FC), 15, 0);
        panel_record_start_y_move(SHOP_SCREEN_THREE_CHOICE_MENU_RESOURCE(shop_screen_three_choice_menu_data, resource_204), 6, -1, 148.0f);
        panel_record_set_animation_state(SHOP_SCREEN_THREE_CHOICE_MENU_RESOURCE(shop_screen_three_choice_menu_data, resource_204), 15, 0);
        panel_record_start_transition(SHOP_SCREEN_THREE_CHOICE_MENU_RESOURCE(shop_screen_three_choice_menu_data, resource_208), 6, -1, -8.0f);
        panel_record_set_animation_state(SHOP_SCREEN_THREE_CHOICE_MENU_RESOURCE(shop_screen_three_choice_menu_data, resource_208), 15, 0);
        panel_record_start_transition(SHOP_SCREEN_THREE_CHOICE_MENU_RESOURCE(shop_screen_three_choice_menu_data, resource_20C), 6, 5, -8.0f);
        panel_record_set_animation_state(SHOP_SCREEN_THREE_CHOICE_MENU_RESOURCE(shop_screen_three_choice_menu_data, resource_20C), 15, 2);
        shop_screen_three_choice_menu_data->state_02 = 19;
        break;

    case 15:
        SHOP_SCREEN_THREE_CHOICE_MENU_RESOURCE(shop_screen_three_choice_menu_data, resource_208)->active_40 = 1;
        panel_record_set_animation_state(SHOP_SCREEN_THREE_CHOICE_MENU_RESOURCE(shop_screen_three_choice_menu_data, resource_208), 21, 0);
        shop_screen_three_choice_menu_data->state_02 = 16;
        /* fall through */
    case 16:
        if (panel_record_is_animating(SHOP_SCREEN_THREE_CHOICE_MENU_RESOURCE(shop_screen_three_choice_menu_data, resource_208)) != 0) {
            break;
        }
        panel_record_start_y_move(SHOP_SCREEN_THREE_CHOICE_MENU_RESOURCE(shop_screen_three_choice_menu_data, resource_1FC), 6, 5, 100.0f);
        panel_record_set_animation_state(SHOP_SCREEN_THREE_CHOICE_MENU_RESOURCE(shop_screen_three_choice_menu_data, resource_1FC), 15, 0);
        panel_record_start_y_move(SHOP_SCREEN_THREE_CHOICE_MENU_RESOURCE(shop_screen_three_choice_menu_data, resource_208), 6, -1, 212.0f);
        panel_record_set_animation_state(SHOP_SCREEN_THREE_CHOICE_MENU_RESOURCE(shop_screen_three_choice_menu_data, resource_208), 15, 0);
        panel_record_start_transition(SHOP_SCREEN_THREE_CHOICE_MENU_RESOURCE(shop_screen_three_choice_menu_data, resource_204), 6, -1, -8.0f);
        panel_record_set_animation_state(SHOP_SCREEN_THREE_CHOICE_MENU_RESOURCE(shop_screen_three_choice_menu_data, resource_204), 15, 0);
        panel_record_start_transition(SHOP_SCREEN_THREE_CHOICE_MENU_RESOURCE(shop_screen_three_choice_menu_data, resource_20C), 6, 5, -8.0f);
        panel_record_set_animation_state(SHOP_SCREEN_THREE_CHOICE_MENU_RESOURCE(shop_screen_three_choice_menu_data, resource_20C), 15, 2);
        shop_screen_three_choice_menu_data->state_02 = 19;
        break;

    case 17:
    case 18:
        break;

    case 19:
        if (menu_input_fires(0, 1) != 0) {
            shop_release_child_visuals(owner);
            shop_screen_three_choice_menu_data->state_02 = 3;
        } else if (panel_record_is_animating(SHOP_SCREEN_THREE_CHOICE_MENU_RESOURCE(shop_screen_three_choice_menu_data, resource_208)) == 0) {
            shop_screen_three_choice_menu_data->state_02 = 3;
        }
        break;
    }
}

#undef shop_screen_three_choice_menu_data

/* --- 0x801C0814: set a counter's step from its value --- */

/*
 * shop_counter_set_step: set a counter's step from its value.
 *
 * Game: the amount a held direction changes a number by in the shop: 1 up to 50, 5 up to 100, then
 *   a tenth of the magnitude (10, 100, ... 100000 above a million).
 * In: object (a task whose state at +0x24 holds the value).
 * Out: none.
 * Side effects: writes the state's step.
 * Confirmed: read from the code and the decompiled source; not traced
 *   in a run
 */
void shop_counter_set_step(SkiesTask *object)
{
    ShopCounterSetStepState *state = ((ShopCounterSetStepState *)TASK_SLOT0(object));
    u32 value = state->value;

    if (value > 1000000) {
        state->step = 100000;
        return;
    }
    if (value > 100000) {
        state->step = 10000;
        return;
    }
    if (value > 10000) {
        state->step = 1000;
        return;
    }
    if (value > 1000) {
        state->step = 100;
        return;
    }
    if (value > 100) {
        state->step = 10;
        return;
    }
    if (value > 50) {
        state->step = 5;
        return;
    }
    state->step = 1;
}

/* --- 0x801C08B4: play a menu voice line, stopping the one before --- */

/*
 * menu_sound_play_replacing: play a menu voice line, stopping the one before.
 *
 * Game: the shops and menus play short sounds from a 27-entry table (panel_slide_sounds: bank and
 *   number); this keeps one at a time.
 * In: index (0 to 26; -1 or out of range plays nothing).
 * Out: none.
 * Side effects: stops the sound whose handle is in shop_voice_handle (sound_request_stop_by_id), plays
 *   the new one (sound_effect_play) and stores its handle.
 * Confirmed: read from the code and the decompiled source; not traced
 *   in a run
 */
void menu_sound_play_replacing(int index_wide) { s16 index = (s16)index_wide; /* skies: narrowed on entry, as on PowerPC */
    void *resource;

    if (shop_voice_handle != 0) {
        if (shop_voice_handle != 0) {
            sound_request_stop_by_id(shop_voice_handle);
        }
        shop_voice_handle = 0;
    }

    if (index >= 27 || index == -1) {
        resource = 0;
    } else {
        resource = sound_effect_play(panel_slide_sounds[index].first, 1,
                               (s8)panel_slide_sounds[index].second);
    }

    shop_voice_handle = resource;
}

/* --- 0x801C0944: play a menu sound from the table --- */

/*
 * menu_sound_play: play a menu sound from the table.
 *
 * Game: plays one of the 27 menu sounds of panel_slide_sounds without tracking it.
 * In: index (0 to 26).
 * Out: the sound handle, or null for -1 or out of range.
 * Side effects: sound_effect_play.
 * Confirmed: read from the code and the decompiled source; not traced
 *   in a run
 */
void *menu_sound_play(int index_wide) { s16 index = (s16)index_wide; /* skies: narrowed on entry, as on PowerPC */
    void *resource;

    if (index >= 27 || index == -1) {
        resource = 0;
    } else {
        resource = sound_effect_play(panel_slide_sounds[index].first, 1,
                               (s8)panel_slide_sounds[index].second);
    }

    return resource;
}

/* --- 0x801C09A4: clear the menus' input repeat counters --- */

/*
 * menu_input_repeat_reset: clear the menus' input repeat counters.
 *
 * Game: called when a menu screen starts so that no held button carries over.
 * In: none.
 * Out: none.
 * Side effects: zeroes the 18 halfwords of menu_repeat_timers.
 * Confirmed: read from the code and the decompiled source; not traced
 *   in a run
 */
void menu_input_repeat_reset(void)
{
    menu_repeat_timers[0] = 0;
    menu_repeat_timers[1] = 0;
    menu_repeat_timers[2] = 0;
    menu_repeat_timers[3] = 0;
    menu_repeat_timers[4] = 0;
    menu_repeat_timers[5] = 0;
    menu_repeat_timers[6] = 0;
    menu_repeat_timers[7] = 0;
    menu_repeat_timers[8] = 0;
    menu_repeat_timers[9] = 0;
    menu_repeat_timers[10] = 0;
    menu_repeat_timers[11] = 0;
    menu_repeat_timers[12] = 0;
    menu_repeat_timers[13] = 0;
    menu_repeat_timers[14] = 0;
    menu_repeat_timers[15] = 0;
    menu_repeat_timers[16] = 0;
    menu_repeat_timers[17] = 0;
}

/* --- 0x801C09F8: whether a menu input fires this frame, with auto-repeat --- */

/*
 * menu_input_fires: whether a menu input fires this frame, with auto-repeat.
 *
 * Game: how held directions repeat in the menus: an input fires on the frame it is first pressed,
 *   then after 10 frames, then every 2.
 * In: controller, input (0 to 17, an index into the button masks menu_input_buttons). Reads the
 *   controller record (pad_record_table).
 * Out: 1 when the input fires, else 0.
 * Side effects: updates the input's counter in menu_repeat_timers.
 * Confirmed: read from the code and the decompiled source; not traced
 *   in a run
 */
int menu_input_fires(int controller, int input) {
    switch (input) {
    case 0:
    case 1:
    case 2:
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
    case 15:
    case 16:
    case 17:
        if ((pad_record_table[controller]->held & menu_input_buttons[input]) != 0) {
            if ((pad_record_table[controller]->pressed & menu_input_buttons[input]) != 0) {
                menu_repeat_timers[input] = 10;
                return 1;
            } else {
                if (menu_repeat_timers[input] != 0) {
                    menu_repeat_timers[input]--;
                    return 0;
                }

                menu_repeat_timers[input] = 2;
                return 1;
            }
        } else {
            menu_repeat_timers[input] = 0;
        }
        break;
    default:
        break;
    }

    return 0;
}

/* --- 0x801C0AB4: equip an item on one of the shop's party rows --- */

/*
 * shop_row_equip_item: equip an item on one of the shop's party rows.
 *
 * Game: puts a weapon, armor or accessory on the member shown in a row of the shop.
 * In: id (the item), index (the row of the shop state's party table).
 * Out: none.
 * Side effects: party_member_set_weapon, party_member_set_armor or party_member_set_accessory by
 *   the item's category.
 * Confirmed: read from the code and the decompiled source; not traced
 *   in a run
 */
void shop_row_equip_item(s32 id, int index_wide)
{ u8 index = (u8)index_wide; /* skies: narrowed on entry, as on PowerPC */
    s16 object_id = id;
    s8 entry_id;

    switch (item_category(object_id)) {
    case 0:
        entry_id = SHOP_STATE(shop_screen_task)->party_38[index].member_04;
        party_member_set_weapon(entry_id, object_id);
        break;
    case 1:
        entry_id = SHOP_STATE(shop_screen_task)->party_38[index].member_04;
        party_member_set_armor(entry_id, object_id);
        break;
    case 2:
        entry_id = SHOP_STATE(shop_screen_task)->party_38[index].member_04;
        party_member_set_accessory(entry_id, object_id);
        break;
    }
}

/* --- 0x801C0B88: whether a shop party row has an item equipped --- */

/*
 * shop_row_has_equipped: whether a shop party row has an item equipped.
 *
 * Game: whether the member or ship row already wears or carries this item.
 * In: id, index (the row).
 * Out: 1 if the id is one of the row's equipped ids, else 0.
 * Side effects: none.
 * Confirmed: read from the code and the decompiled source; not traced
 *   in a run
 */
s32 shop_row_has_equipped(s32 id, int index_wide)
{ u8 index = (u8)index_wide; /* skies: narrowed on entry, as on PowerPC */
    s32 value = (s16)id;
    ShopState *entries = SHOP_STATE(shop_screen_task);

    if (value == entries->party_38[index].equipment_0A[0]) {
        return 1;
    }
    if (value == entries->party_38[index].equipment_0A[1]) {
        return 1;
    }
    if (value == entries->party_38[index].equipment_0A[2]) {
        return 1;
    }
    if (value == entries->parts_D8[index].id_00) {
        return 1;
    }
    return value == entries->accessories_10A[index];
}

/* --- 0x801C0C14: the first shop party row that can equip an item --- */

/*
 * shop_first_row_able_to_equip: the first shop party row that can equip an item.
 *
 * Game: where the cursor starts when the shop asks who should equip a purchase.
 * In: id.
 * Out: the row index, or 0 when nobody can.
 * Side effects: none.
 * Confirmed: read from the code and the decompiled source; not traced
 *   in a run
 */
u8 shop_first_row_able_to_equip(int id_wide)
{ s16 id = (s16)id_wide; /* skies: narrowed on entry, as on PowerPC */
    s32 offset;
    u32 index;

    offset = 0;
    index = 0;
    do {
        if (equipment_check_usable(
                *(s8 *)(((u8 *)SHOP_STATE(shop_screen_task)) + offset + 0x3C), id) != 0) {
            return index;
        }
        index++;
        offset += 0x24;
    } while (index < ((u8 *)SHOP_STATE(shop_screen_task))[0x35]);

    return 0;
}

/* --- 0x801C0CA0: how many shop party rows can equip an item --- */

/*
 * shop_count_rows_able_to_equip: how many shop party rows can equip an item.
 *
 * Game: whether anyone at all can use a purchase.
 * In: id.
 * Out: the count.
 * Side effects: none.
 * Confirmed: read from the code and the decompiled source; not traced
 *   in a run
 */
u8 shop_count_rows_able_to_equip(int id_wide)
{ s16 id = (s16)id_wide; /* skies: narrowed on entry, as on PowerPC */
    u32 index;
    u32 matches;

    index = matches = 0;
    do {
        if (equipment_check_usable(
                *(s8 *)(((u8 *)SHOP_STATE(shop_screen_task)) + index * 0x24 + 0x3C),
                id) != 0) {
            matches++;
        }
        index++;
    } while (index < ((u8 *)SHOP_STATE(shop_screen_task))[0x35]);

    return matches;
}

/* --- 0x801C0D34: how many spare copies of an item the party has --- */

static inline s32 equipped_count(s32 id, s32 offset)
{
    s32 count = 0;
    u32 i;
    s8 *slot;
    s8 *member;

    slot = ((s8 *)&game_progress);
    for (i = 0; i < (s8)party_derived_stats[0x2D4]; slot++, i++) {
        member = ((s8 *)&game_progress) + slot[0x328] * 0x5C;
        if ((s16)id == *(s16 *)(member + offset)) {
            count++;
        }
    }
    return count;
}

/*
 * inventory_spare_count: how many spare copies of an item the party has.
 *
 * Game: the number a shop can buy from you: what is owned minus what the party members wear, or
 *   for ship parts minus what the shop's ship copy has fitted.
 * In: id (-1 gives 0).
 * Out: the spare count.
 * Side effects: none.
 * Confirmed: read from the code and the decompiled source; not traced
 *   in a run
 */
u8 inventory_spare_count(s32 id)
{
    u32 count;
    u32 i;

    if ((s16)id == -1) {
        return 0;
    }
    count = inventory_owned_count(id);
    switch (item_category(id)) {
    case 0:
        count -= equipped_count(id, 0x10);
        break;
    case 1:
        count -= equipped_count(id, 0x12);
        break;
    case 2:
        count -= equipped_count(id, 0x14);
        break;
    case 5:
        if (count != 0) {
            for (i = 0; i < 4; i++) {
                if (count == 0) {
                    break;
                }
                if (SHOP_STATE(shop_screen_task)->parts_D8[i].id_00 == (s16)id) {
                    count--;
                }
            }
        }
        break;
    case 6:
        for (i = 0; i < 3; i++) {
            if (count == 0) {
                break;
            }
            if (SHOP_STATE(shop_screen_task)->accessories_10A[i] == (s16)id) {
                count--;
            }
        }
        break;
    }
    return count;
}

/* --- 0x801C0FBC: store the selected item's free count in the shop state --- */

/*
 * Departure from the decomp: the shop screen task has the host task header (task.h), so its state is
 * slot 0 at host +0x28; the decomp read a pointer at the raw retail offset +0x24, which
 * on the host takes the header's unused word and half of the slot, and wrote through
 * that. The state keeps its retail layout (shop_state.h); its +0x09 is the byte
 * shop_buy_and_equip_menu reads as usable_09.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008; Decision 0012.
 *
 * Stores inventory_spare_count(id), the item's count less the copies in use, in the state's +0x09.
 */

void shop_store_item_free_count(int id) {
    unsigned char value = inventory_spare_count(id);
    ShopState *nested = SHOP_STATE(shop_screen_task);
    nested->free_09 = value;
}

/* --- 0x801C0FE8: take a number of an item out of the inventory --- */

/*
 * inventory_remove_count: take a number of an item out of the inventory.
 *
 * Game: lowers the count of an item in its category list and frees the entry when none is left.
 * In: id, mode (how many).
 * Out: none.
 * Side effects: writes the list entry in game_progress.
 * Confirmed: read from the code and the decompiled source; not traced
 *   in a run
 */
void inventory_remove_count(int id_wide, s32 mode)
{ s16 id = (s16)id_wide; /* skies: narrowed on entry, as on PowerPC */
    InventoryCell *cursor;
    s32 i;
    InventoryCell *entries;
    s32 count;

    switch (item_category(id)) {
    case 0:
        count = 0x50;
        entries = (InventoryCell *)(((u8 *)&game_progress) + 0x354);
        break;
    case 1:
        count = 0x50;
        entries = (InventoryCell *)(((u8 *)&game_progress) + 0x494);
        break;
    case 2:
        count = 0x50;
        entries = (InventoryCell *)(((u8 *)&game_progress) + 0x5D4);
        break;
    case 3:
        count = 0x50;
        entries = (InventoryCell *)(((u8 *)&game_progress) + 0x714);
        break;
    case 4:
        count = 0x50;
        entries = (InventoryCell *)(((u8 *)&game_progress) + 0x854);
        break;
    case 5:
        count = 0x28;
        entries = (InventoryCell *)(((u8 *)&game_progress) + 0xA0C);
        break;
    case 6:
        count = 0x28;
        entries = (InventoryCell *)(((u8 *)&game_progress) + 0xAAC);
        break;
    case 7:
        count = 0x1E;
        entries = (InventoryCell *)(((u8 *)&game_progress) + 0x994);
        break;
    }

    cursor = entries;
    i = 0;
    do {
        if (id == cursor->id) {
            *(u8 *)&entries[i].count -= mode; /* the count as the unsigned byte retail adjusts */
            if ((s8)entries[i].count <= 0) {
                entries[i].id = -1;
                entries[i].count = 0;
            }
            return;
        }
        i++;
        cursor++;
    } while (i < count);
}

/* --- 0x801C1148: add a number of an item to the inventory --- */

/*
 * inventory_add_count: add a number of an item to the inventory.
 *
 * Game: raises the count of an item (to at most 99), or puts it in the first free entry of its
 *   category list.
 * In: id, mode (how many).
 * Out: none.
 * Side effects: writes the list entry in game_progress.
 * Confirmed: read from the code and the decompiled source; not traced
 *   in a run
 */
void inventory_add_count(int id_wide, s32 mode)
{ s16 id = (s16)id_wide; /* skies: narrowed on entry, as on PowerPC */
    InventoryCell *cursor;
    s32 i;
    InventoryCell *entries;
    s32 count;

    count = item_category_list_length(id);
    switch (item_category(id)) {
    case 0:
        entries = (InventoryCell *)(((u8 *)&game_progress) + 0x354);
        break;
    case 1:
        entries = (InventoryCell *)(((u8 *)&game_progress) + 0x494);
        break;
    case 2:
        entries = (InventoryCell *)(((u8 *)&game_progress) + 0x5D4);
        break;
    case 3:
        entries = (InventoryCell *)(((u8 *)&game_progress) + 0x714);
        break;
    case 4:
        entries = (InventoryCell *)(((u8 *)&game_progress) + 0x854);
        break;
    case 5:
        entries = (InventoryCell *)(((u8 *)&game_progress) + 0xA0C);
        break;
    case 6:
        entries = (InventoryCell *)(((u8 *)&game_progress) + 0xAAC);
        break;
    case 7:
        entries = (InventoryCell *)(((u8 *)&game_progress) + 0x994);
        break;
    }

    cursor = entries;
    i = 0;
    do {
        if (id == cursor->id) {
            *(u8 *)&entries[i].count += mode; /* the count as the unsigned byte retail adjusts */
            if ((s8)entries[i].count >= 99) {
                entries[i].count = 99;
            }
            return;
        }
        i++;
        cursor++;
    } while (i < count);

    i = 0;
    cursor = entries;
    do {
        if (cursor->id == -1) {
            entries[i].id = id;
            entries[i].count = mode;
            return;
        }
        i++;
        cursor++;
    } while (i < count);
}

/* --- 0x801C12C8: initializes the shared entry table from the current settings --- */

/* Initializes the shared entry table from the current settings. */

void shop_init_entry_table(void) {
    unsigned int i;

    SHOP_STATE(shop_screen_task)->count_35 = (*(Settings *)&party_derived_stats).count_2D4;
    SHOP_STATE(shop_screen_task)->party_38[3].member_04 = -1;
    SHOP_STATE(shop_screen_task)->party_38[2].member_04 = -1;
    SHOP_STATE(shop_screen_task)->party_38[1].member_04 = -1;
    SHOP_STATE(shop_screen_task)->party_38[0].member_04 = -1;

    for (i = 0; i < SHOP_STATE(shop_screen_task)->count_35; i++) {
        shop_copy_party_member((u8)i);
    }

    shop_copy_ship();
}

/* --- 0x801C1364: copy a party member into the shop's party slot --- */

/*
 * Departure from the decomp: the shop screen state (slot 0 of the screen task shop_screen_create_task creates, 0x2C0
 * bytes) keeps its retail layout (shop_state.h), with the party slots at +0x38 at a 0x24
 * stride, where shop_buy_and_equip_menu, shop_draw_member_level_hp_mp, shop_equipped_count, shop_row_equip_item and shop_row_set_weapon_element read
 * them. The decomp's slot begins with a `u8 *` to the member's record, which made it
 * 0x28 host bytes and moved every field after it by 4, so the member index and the stats
 * went where nobody reads them. The record word holds a guest address (guest.h; the
 * record is retail data in game_progress), stored with GUEST().
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008; Decision 0012.
 *
 * Takes the party member at position `index` (game_progress +0x328), and stores in its
 * slot the member index, its record and the record's level, MP, max MP, byte +0x0F, HP,
 * max HP and three equipped items (weapon, armor, accessory), and seven stats from its
 * growth record in party_derived_stats (0x78 stride). An index
 * of 4 or more is reported (debug_print_compiled_out) and used anyway.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

void shop_copy_party_member(int index_wide)
{ u8 index = (u8)index_wide; /* skies: narrowed on entry, as on PowerPC */
    s8 member;
    u8 *stats;
    u8 *growth;

    if (index >= 4) {
        debug_print_compiled_out(shop_copy_party_member_message, index);
    }
    member = ((u8 *)&game_progress)[0x328 + index];
    SHOP_STATE(shop_screen_task)->party_38[index].member_04 = member;
    stats = ((u8 *)&game_progress) + member * 0x5C;
    growth = party_derived_stats + member * 0x78;
    SHOP_STATE(shop_screen_task)->party_38[index].source_00 = GUEST(stats);
    SHOP_STATE(shop_screen_task)->party_38[index].level_05 = stats[0x0B];
    SHOP_STATE(shop_screen_task)->party_38[index].mp_06 = stats[0x0D];
    SHOP_STATE(shop_screen_task)->party_38[index].mp_max_07 = stats[0x0E];
    SHOP_STATE(shop_screen_task)->party_38[index].hp_10 = *(s16 *)(stats + 0x18);
    SHOP_STATE(shop_screen_task)->party_38[index].hp_max_12 = *(s16 *)(stats + 0x1A);
    SHOP_STATE(shop_screen_task)->party_38[index].unknown_08 = stats[0x0F];
    SHOP_STATE(shop_screen_task)->party_38[index].equipment_0A[0] = *(s16 *)(stats + 0x10);
    SHOP_STATE(shop_screen_task)->party_38[index].equipment_0A[1] = *(s16 *)(stats + 0x12);
    SHOP_STATE(shop_screen_task)->party_38[index].equipment_0A[2] = *(s16 *)(stats + 0x14);
    SHOP_STATE(shop_screen_task)->party_38[index].stats_14[0] = *(s16 *)(growth + 0x52);
    SHOP_STATE(shop_screen_task)->party_38[index].stats_14[1] = *(s16 *)(growth + 0x54);
    SHOP_STATE(shop_screen_task)->party_38[index].stats_14[2] = *(s16 *)(growth + 0x4A);
    SHOP_STATE(shop_screen_task)->party_38[index].stats_14[3] = *(s16 *)(growth + 0x56);
    SHOP_STATE(shop_screen_task)->party_38[index].stats_14[4] = *(s16 *)(growth + 0x58);
    SHOP_STATE(shop_screen_task)->party_38[index].stats_14[5] = *(s16 *)(growth + 0x5A);
    SHOP_STATE(shop_screen_task)->party_38[index].stats_14[6] = *(s16 *)(growth + 0x50);
}

/* --- 0x801C153C: whether a ship slot holds a part --- */

#define CLASS_ALLOWED(mask, shift) ((((1 << (shift)) & (mask)) != 0 ? 1 : 0) != 0)

/*
 * ship_slot_part_status: whether a ship slot holds a part.
 *
 * Game: for the shop's ship page: whether the ship's cannon or accessory slot already holds this
 *   part.
 * In: member (the slot), id.
 * Out: 1 if the slot holds the id (or, for slot 4, the part is of slot kind 3); 0 if not; 2 when
 *   there is no ship, the ship cannot fit it, or the id is not a ship part.
 * Side effects: none.
 * Confirmed: read from the code and the decompiled source; not traced
 *   in a run
 */
s32 ship_slot_part_status(s32 member, s32 id)
{
    s32 category = item_category(id);
    s32 ship;

    ((s32 (*)(s32))inventory_owned_count)(id);
    ship = game_progress.ship_1568;

    switch (category) {
    case 5:
        if (ship == -1) {
            return 2;
        }
        if (CLASS_ALLOWED(ship_cannon_records[(s16)(id - 0x190)].mask_11, 5 - ship)) {
            if ((s16)member == 4) {
                if ((s32)ship_cannon_records[(s16)(id - 0x190)].slot_12 == 3) {
                    return 1;
                }
            } else if ((s32)ship_cannon_records[(s16)(id - 0x190)].slot_12 != 3) {
                return (s16)(game_progress.ship_parts[(s16)member] == (s16)id);
            }
        }
        break;
    case 6:
        if (ship == -1) {
            return 2;
        }
        ship = 5 - ship;
        if ((1 << ship) & ship_accessory_records[(s16)(id - 0x1B8)].mask_11) {
            return (s16)(game_progress.ship_items_158A[(s16)member] == (s16)id);
        }
        break;
    case 1:
    case 2:
        break;
    }
    return 2;
}

/* --- 0x801C16D0: a ship cannon's slot kind --- */

/*
 * ship_cannon_slot_kind: a ship cannon's slot kind.
 *
 * Game: which kind of cannon slot a cannon goes in (3 is the special slot).
 * In: id.
 * Out: byte +0x12 of the cannon row (ship_cannon_records), or -1 when the id is not a ship cannon.
 * Side effects: none.
 * Confirmed: read from the code and the decompiled source; not traced
 *   in a run
 */
int ship_cannon_slot_kind(int id)
{
    if (item_category(id) != 5) {
        return -1;
    }
    return ((ShipCannonSlotKindEntry *)&ship_cannon_records)[(s16)id - 0x190].value_12;
}

/* --- 0x801C1728: preview a ship part against the one fitted --- */

static inline s32 shop_preview_ship_part_kind(s32 id)
{
    if ((s16)id == -1) {
        return -1;
    }
    return item_category(id);
}

static inline void shop_preview_ship_part_common(ShopPreviewShipPartStats *stats)
{
    stats->values_06[4] = SHOP_STATE(shop_screen_task)->value_112;
    stats->values_06[1] = SHOP_STATE(shop_screen_task)->value_CE;
    stats->values_06[2] = SHOP_STATE(shop_screen_task)->value_D0;
    stats->values_06[7] = SHOP_STATE(shop_screen_task)->value_114;
    stats->values_06[8] = SHOP_STATE(shop_screen_task)->value_116;
}

static inline void shop_preview_ship_part_weapon_stats(ShopPreviewShipPartStats *stats, int slot_wide)
{ u8 slot = (u8)slot_wide; /* skies: narrowed on entry, as on PowerPC */
    stats->values_06[0] = SHOP_STATE(shop_screen_task)->parts_D8[slot].value_04;
    stats->values_06[3] = SHOP_STATE(shop_screen_task)->parts_D8[slot].value_06;
    stats->values_06[6] = SHOP_STATE(shop_screen_task)->parts_D8[slot].value_08;
    stats->values_06[5] = SHOP_STATE(shop_screen_task)->parts_D8[slot].value_09;
    shop_preview_ship_part_common(stats);
}

static inline void shop_preview_ship_part_accessory_stats(ShopPreviewShipPartStats *stats)
{
    stats->values_06[5] = 0;
    stats->values_06[6] = 0;
    stats->values_06[3] = 0;
    stats->values_06[0] = 0;
    shop_preview_ship_part_common(stats);
}

static inline u32 shop_preview_ship_part_color(int value_wide, int other_wide)
{ s16 value = (s16)value_wide; s16 other = (s16)other_wide; /* skies: narrowed on entry, as on PowerPC */
    u32 color;

    if (value == other) {
        color = 0xFF201008;
    } else if (value < other) {
        color = 0xFF00A000;
    } else {
        color = 0xFFA00000;
    }
    return color;
}

static inline s16 shop_preview_ship_part_weapon_id(int index_wide)
{ u16 index = (u16)index_wide; /* skies: narrowed on entry, as on PowerPC */
    return SHOP_STATE(shop_screen_task)->parts_D8[index].id_00;
}

static inline s16 shop_preview_ship_part_accessory_id(int index_wide)
{ u16 index = (u16)index_wide; /* skies: narrowed on entry, as on PowerPC */
    return SHOP_STATE(shop_screen_task)->accessories_10A[index];
}

/*
 * shop_preview_ship_part: preview a ship part against the one fitted.
 *
 * Game: the shop's comparison for ship parts: works out the ship's numbers with the part now
 *   fitted and with the candidate fitted in its place, and colours each number (green better, red
 *   worse).
 * In: id (the candidate), slot (0 to 3).
 * Out: none.
 * Side effects: fits the candidate in the ship record for the length of the call, recomputing
 *   through ship_stats_selectors_apply_shared and shop_copy_ship, then restores the old part; fills the slot's two stat
 *   sets and colour tables in the shop state.
 * Confirmed: read from the code and the decompiled source; not traced
 *   in a run
 */
void shop_preview_ship_part(s32 id, int slot_wide)
{ u16 slot = (u16)slot_wide; /* skies: narrowed on entry, as on PowerPC */
    u16 index;
    s16 previous;
    ShopPreviewShipPartWork *work;

    if (slot >= 4) {
        debug_print_compiled_out(shop_preview_ship_part_message, slot);
    }
    index = slot;
    work = &((ShopPreviewShipPartMenu *)shop_screen_task->slots[1])->works_270[index];
    switch (shop_preview_ship_part_kind(id)) {
    case 5:
        previous = shop_preview_ship_part_weapon_id(index);
        shop_fill_ship_part_stats(&work->scratch_78, shop_preview_ship_part_weapon_id(index));
        shop_preview_ship_part_weapon_stats(&work->current_00, slot);
        (*(ShopPreviewShipPartParty *)&game_progress).weapons_1580[index] = id;
        ship_stats_selectors_apply_shared();
        shop_copy_ship();
        shop_fill_ship_part_stats(&work->scratch_90, id);
        shop_preview_ship_part_weapon_stats(&work->next_3C, slot);
        (*(ShopPreviewShipPartParty *)&game_progress).weapons_1580[index] = previous;
        ship_stats_selectors_apply_shared();
        shop_copy_ship();
        break;
    case 6:
        previous = shop_preview_ship_part_accessory_id(index);
        shop_fill_ship_part_stats(&work->scratch_78, shop_preview_ship_part_accessory_id(index));
        shop_preview_ship_part_accessory_stats(&work->current_00);
        (*(ShopPreviewShipPartParty *)&game_progress).accessories_158A[index] = id;
        ship_stats_selectors_apply_shared();
        shop_copy_ship();
        shop_fill_ship_part_stats(&work->scratch_90, id);
        shop_preview_ship_part_accessory_stats(&work->next_3C);
        (*(ShopPreviewShipPartParty *)&game_progress).accessories_158A[index] = previous;
        ship_stats_selectors_apply_shared();
        shop_copy_ship();
        break;
    default:
        shop_fill_ship_part_stats(&work->scratch_78, -1);
        shop_fill_ship_part_stats(&work->scratch_90, -1);
        break;
    }
    work->current_colors_18[0] = shop_preview_ship_part_color(work->current_00.values_06[0], work->next_3C.values_06[0]);
    work->current_colors_18[1] = shop_preview_ship_part_color(work->current_00.values_06[1], work->next_3C.values_06[1]);
    work->current_colors_18[2] = shop_preview_ship_part_color(work->current_00.values_06[2], work->next_3C.values_06[2]);
    work->current_colors_18[3] = shop_preview_ship_part_color(work->current_00.values_06[3], work->next_3C.values_06[3]);
    work->current_colors_18[4] = shop_preview_ship_part_color(work->current_00.values_06[4], work->next_3C.values_06[4]);
    work->current_colors_18[5] = shop_preview_ship_part_color(work->next_3C.values_06[5], work->current_00.values_06[5]);
    work->current_colors_18[6] = shop_preview_ship_part_color(work->current_00.values_06[6], work->next_3C.values_06[6]);
    work->current_colors_18[7] = shop_preview_ship_part_color(work->current_00.values_06[7], work->next_3C.values_06[7]);
    work->current_colors_18[8] = shop_preview_ship_part_color(work->current_00.values_06[8], work->next_3C.values_06[8]);
    work->next_colors_54[0] = shop_preview_ship_part_color(work->next_3C.values_06[0], work->current_00.values_06[0]);
    work->next_colors_54[1] = shop_preview_ship_part_color(work->next_3C.values_06[1], work->current_00.values_06[1]);
    work->next_colors_54[2] = shop_preview_ship_part_color(work->next_3C.values_06[2], work->current_00.values_06[2]);
    work->next_colors_54[3] = shop_preview_ship_part_color(work->next_3C.values_06[3], work->current_00.values_06[3]);
    work->next_colors_54[4] = shop_preview_ship_part_color(work->next_3C.values_06[4], work->current_00.values_06[4]);
    work->next_colors_54[5] = shop_preview_ship_part_color(work->current_00.values_06[5], work->next_3C.values_06[5]);
    work->next_colors_54[6] = shop_preview_ship_part_color(work->next_3C.values_06[6], work->current_00.values_06[6]);
    work->next_colors_54[7] = shop_preview_ship_part_color(work->next_3C.values_06[7], work->current_00.values_06[7]);
    work->next_colors_54[8] = shop_preview_ship_part_color(work->next_3C.values_06[8], work->current_00.values_06[8]);
}

/* --- 0x801C1E48: copy the ship into the shop state --- */

/*
 * Departure from the decomp: the shop
 * screen state (slot 0 of the screen task shop_screen_create_task creates, 0x2C0 bytes) keeps its
 * retail layout (shop_state.h), where shop_preview_ship_part reads the ship's stats at
 * +0xCE/+0xD0/+0x112..+0x116, and shop_buy_and_equip_menu, shop_equipped_count, inventory_spare_count and shop_preview_ship_part
 * its parts at +0xD8 and its equipment at +0x10A. The decomp declared the name word at +0xC8 a `u8 *`,
 * which on the host moved every field after it by 4. The word holds a guest address
 * (guest.h; the name is retail data in game_progress), stored with GUEST().
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008; Decision 0012.
 *
 * Copies the ship from the save data (game_progress +0x1568: its index, name, a word,
 * five part ids and three equipment ids) and from the ship table (party_derived_stats +0x2DC:
 * the five parts' values and four stats) into the state.
 */

void shop_copy_ship(void)
{
    InputState *input = (InputState *)(((u8 *)&game_progress) + 0x1568);
    SettingsTable *settings = (SettingsTable *)(party_derived_stats + 0x2DC);
    int i;

    SHOP_STATE(shop_screen_task)->value_CC = input->value_00;
    SHOP_STATE(shop_screen_task)->ship_name_C8 = GUEST(&input->value_02);
    SHOP_STATE(shop_screen_task)->value_D4 = input->value_14;

    for (i = 0; i < 5; i++) {
        SHOP_STATE(shop_screen_task)->parts_D8[i].id_00 = input->first_18[i];
        SHOP_STATE(shop_screen_task)->parts_D8[i].value_02 = 0;
        SHOP_STATE(shop_screen_task)->parts_D8[i].value_04 = settings->entries[i].value_00;
        SHOP_STATE(shop_screen_task)->parts_D8[i].value_06 = settings->entries[i].value_02;
        SHOP_STATE(shop_screen_task)->parts_D8[i].value_08 = settings->entries[i].value_04;
        SHOP_STATE(shop_screen_task)->parts_D8[i].value_09 = settings->entries[i].value_05;
    }

    SHOP_STATE(shop_screen_task)->accessories_10A[0] = input->second_22[0];
    SHOP_STATE(shop_screen_task)->accessories_10A[1] = input->second_22[1];
    SHOP_STATE(shop_screen_task)->accessories_10A[2] = input->second_22[2];
    SHOP_STATE(shop_screen_task)->value_CE = settings->value_04;
    SHOP_STATE(shop_screen_task)->value_D0 = settings->value_06;
    SHOP_STATE(shop_screen_task)->value_112 = settings->value_1A;
    SHOP_STATE(shop_screen_task)->value_114 = settings->value_08;
    SHOP_STATE(shop_screen_task)->value_116 = settings->value_1C;
}

/* --- 0x801C1FC0: preview a piece of equipment on a party row --- */

#define ENTITY_ROW(index_value)                                               \
    (SHOP_STATE(shop_screen_task)->party_38[(index_value)])

#define COPY_ENTITY_STATS(destination)                                        \
    do {                                                                      \
        (destination)[0] = ENTITY_ROW(index).stats_14[0];                        \
        (destination)[1] = ENTITY_ROW(index).stats_14[1];                        \
        (destination)[2] = ENTITY_ROW(index).stats_14[2];                        \
        (destination)[3] = ENTITY_ROW(index).stats_14[3];                        \
        (destination)[4] = ENTITY_ROW(index).stats_14[4];                        \
        (destination)[5] = ENTITY_ROW(index).stats_14[5];                        \
        (destination)[6] = ENTITY_ROW(index).stats_14[6];                        \
    } while (0)

#define HANDLE_CATEGORY(selected_index, setter)                               \
    do {                                                                      \
        shop_fill_equipment_stats(&output->secondary, -1);                                  \
        selected = ENTITY_ROW(index).equipment_0A[(selected_index)];              \
        shop_fill_equipment_stats(&output->primary, selected);                              \
        output->selected_id = selected;                                       \
        COPY_ENTITY_STATS(output->current);                                   \
        if ((selected_index) == 0) {                                          \
            output->special = *(s8 *)(                                       \
                ((u8 *)&game_progress) +                                               \
                ((u16)(s8)ENTITY_ROW((u8)raw_index).member_04 * 0x5C) + 0x0F);      \
        } else {                                                              \
            output->special = -1;                                             \
        }                                                                     \
        if (((s32 (*)(s32, s32))equipment_check_usable)(ENTITY_ROW(index).member_04, object_id) != 0 ||              \
            (s16)object_id == -1) {                                           \
            setter(ENTITY_ROW(index).member_04, object_id);                          \
            shop_copy_party_member((u8)raw_index);                                       \
            output->object_id = object_id;                                    \
            COPY_ENTITY_STATS(output->baseline);                              \
            output->sentinel = -1;                                            \
            setter(ENTITY_ROW(index).member_04, selected);                           \
            shop_copy_party_member((u8)raw_index);                                       \
            if (((s32 (*)(s32, s32))equipment_check_usable)(ENTITY_ROW(index).member_04, object_id) != 0) {          \
                shop_fill_equipment_stats(&output->secondary, object_id);                   \
            }                                                                 \
        }                                                                     \
    } while (0)

#define WRITE_COLOR(destination, left_value, right_value)                     \
    do {                                                                      \
        u32 color;                                                            \
        s16 color_left;                                                       \
        s16 color_right;                                                      \
        color_right = (right_value);                                          \
        color_left = (left_value);                                            \
        if (((s32 (*)(s32, s32))equipment_check_usable)(ENTITY_ROW(index).member_04, object_id) == 0) {              \
            color = 0x40201008;                                               \
        } else if (color_left == color_right) {                               \
            color = 0xFF201008;                                               \
        } else if (color_left < color_right) {                                \
            color = 0xFF00A000;                                               \
        } else {                                                              \
            color = 0xFFA00000;                                               \
        }                                                                     \
        (destination) = color;                                                \
    } while (0)

/*
 * shop_preview_member_equipment: preview a piece of equipment on a party row.
 *
 * Game: the shop's comparison for weapons, armor and accessories: the member's seven stats as they
 *   are and with the candidate, coloured green or red, dimmed when the member cannot use it.
 * In: object_id (the candidate, or -1), raw_index (the row, 0 to 3).
 * Out: none.
 * Side effects: equips the candidate for the length of the call (the category's setter and
 *   shop_copy_party_member) and restores the old piece; fills the row's output record.
 * Confirmed: read from the code and the decompiled source; not traced
 *   in a run
 */
void shop_preview_member_equipment(s32 object_id, s32 raw_index)
{
    s32 selected;
    ShopPreviewMemberEquipmentOutput *output;
    u16 index;
    s32 category;

    if ((u16)raw_index >= 4) {
        debug_print_compiled_out(shop_preview_member_equipment_message, (u16)raw_index);
    }

    index = (u16)raw_index;
    output = &((ShopPreviewMemberEquipmentOutput *)shop_screen_task->slots[1])[index];
    output->index = (u8)raw_index;

    if ((s16)object_id == -1) {
        category = -1;
    } else {
        category = item_category(object_id);
    }

    switch (category) {
    case 0:
        HANDLE_CATEGORY(0, party_member_set_weapon);
        break;
    case 1:
        HANDLE_CATEGORY(1, party_member_set_armor);
        break;
    case 2:
        HANDLE_CATEGORY(2, party_member_set_accessory);
        break;
    case 5:
    case 6:
        break;
    case 3:
    case 4:
    default:
        shop_fill_equipment_stats(&output->secondary, -1);
        shop_fill_equipment_stats(&output->primary, -1);
        break;
    }

    WRITE_COLOR(output->forward_colors[0], output->current[0],
                output->baseline[0]);
    WRITE_COLOR(output->forward_colors[1], output->current[1],
                output->baseline[1]);
    WRITE_COLOR(output->forward_colors[2], output->current[2],
                output->baseline[2]);
    WRITE_COLOR(output->forward_colors[3], output->current[3],
                output->baseline[3]);
    WRITE_COLOR(output->forward_colors[4], output->current[4],
                output->baseline[4]);
    WRITE_COLOR(output->forward_colors[5], output->current[5],
                output->baseline[5]);
    WRITE_COLOR(output->forward_colors[6], output->current[6],
                output->baseline[6]);

    WRITE_COLOR(output->reverse_colors[0], output->baseline[0],
                output->current[0]);
    WRITE_COLOR(output->reverse_colors[1], output->baseline[1],
                output->current[1]);
    WRITE_COLOR(output->reverse_colors[2], output->baseline[2],
                output->current[2]);
    WRITE_COLOR(output->reverse_colors[3], output->baseline[3],
                output->current[3]);
    WRITE_COLOR(output->reverse_colors[4], output->baseline[4],
                output->current[4]);
    WRITE_COLOR(output->reverse_colors[5], output->baseline[5],
                output->current[5]);
    WRITE_COLOR(output->reverse_colors[6], output->baseline[6],
                output->current[6]);
}

/* --- 0x801C2C4C: set the weapon element of a shop party row's member --- */

/*
 * shop_row_set_weapon_element: set the weapon element of a shop party row's member.
 *
 * Game: a member's weapon colour is byte +0x0F of their record; the shop changes it when a weapon
 *   is bought and equipped.
 * In: index (the row), value (the element).
 * Out: none.
 * Side effects: writes the byte.
 * Confirmed: read from the code and the decompiled source; not traced
 *   in a run; the byte is the weapon element the battle reads and writes back
 *   (docs/game/battles.md)
 */
void shop_row_set_weapon_element(int index_wide, int value_wide) { u8 index = (u8)index_wide; u8 value = (u8)value_wide; /* skies: narrowed on entry, as on PowerPC */
    u16 row = SHOP_STATE(shop_screen_task)->party_38[index].member_04;
    *(u8 *)(((u8 *)&game_progress) + row * 0x5C + 0x0F) = value;
}

/* --- 0x801C2C84: the weapon element of a shop party row's member --- */

/*
 * shop_row_weapon_element: the weapon element of a shop party row's member.
 *
 * Game: reads the member's weapon colour byte (+0x0F).
 * In: index (the row).
 * Out: the element.
 * Side effects: none.
 * Confirmed: read from the code and the decompiled source; not traced
 *   in a run
 */
u8 shop_row_weapon_element(int index_wide) { u8 index = (u8)index_wide; /* skies: narrowed on entry, as on PowerPC */
    CharacterRecord *record = (CharacterRecord *)((u8 *)((CharacterRecord *)&game_progress) +
        ((u16)SHOP_STATE(shop_screen_task)->party_38[index].member_04 * 0x5C));
    return record->weapon_element;
}

/* --- 0x801C2CBC: an item's data row, or the blank row for no item --- */

/*
 * item_data_row_or_blank: an item's data row, or the blank row for no item.
 *
 * Game: lets the shop draw an empty slot like any item.
 * In: id.
 * Out: item_data_row(id), or the blank row lbl_802EE634 for -1.
 * Side effects: none.
 * Confirmed: read from the code and the decompiled source; not traced
 *   in a run
 */
void *item_data_row_or_blank(int id_wide) { s16 id = (s16)id_wide; /* skies: narrowed on entry, as on PowerPC */
    if (id != -1) {
        return item_data_row(id);
    }
    return lbl_802EE634;
}

/* --- 0x801C2CF4: fill a ship part's stat record --- */

/*
 * shop_fill_ship_part_stats: fill a ship part's stat record.
 *
 * Game: the eight numbers the shop shows for a ship cannon or accessory.
 * In: state (the 24-byte record), id.
 * Out: 1; 0 for -1 or a key item, with the record cleared.
 * Side effects: fills the record through inventory_item_value_by_kind and two bytes of the cannon
 *   row.
 * Confirmed: read from the code and the decompiled source; not traced
 *   in a run
 */
int shop_fill_ship_part_stats(Stats *state,int id)
{
    int category;
    if((s16)id==-1)goto invalid;
    category=item_category(id);
    switch(category) {
    case 4:
    default:
    invalid:
    state->category=-1;
    state->id=id;
    state->values[7]=0;
    state->values[6]=0;
    state->values[5]=0;
    state->values[4]=0;
    state->values[3]=0;
    state->values[2]=0;
    state->values[1]=0;
    state->values[0]=0;
    return 0;
    case 5:
    case 6:
    state->category=category;
    state->id=id;
    state->values[0]=inventory_item_value_by_kind(id,0x10);
    state->values[3]=inventory_item_value_by_kind(id,0x13);
    state->values[1]=inventory_item_value_by_kind(id,2);
    state->values[2]=inventory_item_value_by_kind(id,3);
    state->values[4]=inventory_item_value_by_kind(id,6);
    state->values[5]=((const Item *)&ship_cannon_records)[(s16)id-0x190].field19;
    state->values[6]=((const Item *)&ship_cannon_records)[(s16)id-0x190].field18;
    state->values[7]=inventory_item_value_by_kind(id,4);
    state->tail=0;
    break;
    case 0:case 1:case 2:case 3:case 7:
    state->category=category;
    state->id=id;
    break;
    }
    return 1;
}

/* --- 0x801C2E48: fill a piece of equipment's stat record --- */

/*
 * shop_fill_equipment_stats: fill a piece of equipment's stat record.
 *
 * Game: the seven numbers the shop shows for a weapon, armor or accessory.
 * In: state, id.
 * Out: 1; 0 for -1 or a key item, with the record cleared.
 * Side effects: fills the record through inventory_item_value_by_kind.
 * Confirmed: read from the code and the decompiled source; not traced
 *   in a run
 */
int shop_fill_equipment_stats(ShopFillEquipmentStatsState *state, s32 id) {
    s32 category;

    if ((s16)id == -1) {
        goto invalid;
    }

    category = item_category(id);
    switch (category) {
    case 4:
    default:
    invalid:
        state->category = -1;
        state->id = id;
        state->value_4 = -1;
        state->values[6] = 0;
        state->values[5] = 0;
        state->values[4] = 0;
        state->values[3] = 0;
        state->values[2] = 0;
        state->values[1] = 0;
        state->values[0] = 0;
        return 0;
    case 0:
    case 1:
    case 2:
        state->category = category;
        state->id = id;
        state->value_4 = -1;
        state->values[0] = inventory_item_value_by_kind(id, 0x10);
        state->values[1] = inventory_item_value_by_kind(id, 0x11);
        state->values[2] = inventory_item_value_by_kind(id, 0x01);
        state->values[3] = inventory_item_value_by_kind(id, 0x12);
        state->values[4] = inventory_item_value_by_kind(id, 0x13);
        state->values[5] = inventory_item_value_by_kind(id, 0x14);
        state->values[6] = inventory_item_value_by_kind(id, 0x04);
        break;
    case 3:
        state->category = category;
        state->id = id;
        break;
    case 5:
    case 6:
        state->category = category;
        state->id = id;
        break;
    case 7:
        state->category = category;
        state->id = id;
        break;
    }

    return 1;
}

/* --- 0x801C2FA0: whether any shop screen child's visual is active --- */

/*
 * Departure from the decomp: the state (slot 0 of the screen task shop_screen_create_task creates) keeps its retail
 * layout, so its 19 task words at +0x1F8 + 4 * i hold guest addresses (guest.h), read
 * through HOST(); the decomp read 8 bytes at each 4-byte step. Each child is a task with
 * the host header (task.h): retail +0x28 and +0x2C are slots 1 and 2, where the decomp
 * read 8 bytes at host +0x28 (slot 0) and +0x2C.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008; Decision 0009; Decision 0012.
 *
 * Returns 1 when a child task's slot 1 or slot 2 object has a non-zero +0x46 halfword,
 * else 0.
 */

static inline int ResourceActive(void *resource) {
    if (resource == 0) {
        return 0;
    }
    if (((ResourceState *)resource)->state_46 == 0) {
        return 0;
    }
    return 1;
}

int shop_any_child_visual_active(SkiesTask *owner) {
    ShopAnyChildVisualActiveState *table = (ShopAnyChildVisualActiveState *)owner->slots[0];
    int index;

    for (index = 0; index < 19; index++) {
        SkiesTask *entry = HOST(table->tasks_1F8[index]);
        void *resource;

        if (entry != 0) {
            resource = entry->slots[1];
            if (resource != 0 && ResourceActive(resource)) {
                return 1;
            }

            resource = entry->slots[2];
            if (resource != 0 && ResourceActive(resource)) {
                return 1;
            }
        }
    }

    return 0;
}

/* --- 0x801C3050: release the visuals of the shop screen's child tasks --- */

/*
 * Departure from the decomp: the state (slot 0 of the screen task shop_screen_create_task creates) keeps its
 * retail layout, so its 19 task words at +0x1F8 + 4 * i hold guest addresses (guest.h),
 * read through HOST(); the decomp read 8 bytes at each 4-byte step. Each child is a task
 * with the host header (task.h): retail +0x28 and +0x2C are slots 1 and 2, where the
 * decomp's view read host +0x28 (slot 0) and +0x30.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008; Decision 0009; Decision 0012.
 *
 * For each of the 19 child tasks present, releases its slot 1 and slot 2 objects
 * (panel_record_finish_animation) when set.
 */

void shop_release_child_visuals(SkiesTask *owner) {
    ShopAnyChildVisualActiveState *table = (ShopAnyChildVisualActiveState *)owner->slots[0];
    int index;

    for (index = 0; index < 19; index++) {
        SkiesTask *entry = HOST(table->tasks_1F8[index]);

        if (entry != 0) {
            if (entry->slots[1] != 0) {
                panel_record_finish_animation(entry->slots[1]);
            }

            entry = HOST(table->tasks_1F8[index]);
            if (entry->slots[2] != 0) {
                panel_record_finish_animation(entry->slots[2]);
            }
        }
    }
}
