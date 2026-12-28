/*
 * memory_card: the memory-card module: probing, formatting, the save image, reading and writing the save.
 */

#include "card_menu.h"
#include "CARDTypes.h"
#include "guest.h"
#include "game_progress.h"
#include "eight_byte_entry.h"

typedef signed char s8;

typedef signed int s32;
typedef unsigned int u32;
typedef float f32;
typedef unsigned char u8;
typedef unsigned short u16;
typedef signed short s16;

typedef void (*MemoryCardMountAndCheckCallback)(void);

typedef struct {
  void *slot[2];
} MemoryCardMountAndCheckResourceTable;

typedef struct {
    s32 slots[2];
} StateSlots;

typedef struct {
    void *slots[2];
} ResourceSlots;

typedef struct MemoryCardPollBothSlotsSlotState {
    s32 *status_slot;
    s32 *state_slot;
    void **resource_slot;
} MemoryCardPollBothSlotsSlotState;

typedef struct {
    void* slot0;
    void* slot1;
} MemoryCardSlot1DetachedResourceSlots;

typedef struct {
    s32 slot0;
    s32 slot1;
} FlagSlots;

typedef struct {
    unsigned char pad00[0x1C];
    f32 ratio;
} SaveObjectSetProgressPayload;

typedef struct {
    unsigned char pad00[0x24];
    SaveObjectSetProgressPayload* payload;
} SaveObjectSetProgressObject;

typedef struct {
  int unknown0, blocks, free_slots, count, channel;
  u8 slot, limit;
  u16 completed, total;
  u8 flag1a, flag1b, pad1c[8];
} State;

typedef struct {
  u8 pad0[8];
  SkiesTask *owner;
  u8 pad10[8];
  u8 flags, phase;
  u8 pad1a[10];
  State *state;
  u8 *buffer;
} Task;

typedef struct {
  u8 prefix[0x1B];
  s8 level;
  u8 pad1c[0x31C];
  u8 party[4];
  u8 pad33c[0x2EAC];
  u16 second, first;
  u32 time;
  u16 unknown31f0;
  CardMenuDate saved;
  u16 unknown31fa;
  u32 checksum;
} SaveHeader;

typedef struct {
  u32 words[5];
} CardInfo;

typedef struct SourceState {
    u8 pad_00;
    u8 extended;
    u8 pad_02[2];
    u8 mode;
    u8 pad_05[0xD];
    u16 value_12;
    u32 field_14;
    u8 pad_18[0x238];
    int field_250;
} SourceState;

typedef struct NewState {
    u8 pad_00[0xC];
    u32 field_0C;
    u32 mode_10;
    u8 pad_14;
    u8 index_15;
    u16 field_16;
    u16 field_18;
} NewState;

typedef struct NewObject {
    u8 pad_00[0x24];
    NewState *state;
    void *field_28;
} NewObject;

typedef struct {
  char pad_00[0x28];
  char game[4];
  char company[2];
  char pad_2E[2];
  u32 field_30;
  char pad_34[4];
  u32 field_38;
} FileHeader;

typedef struct MemoryCardPrivateStateEntry {
    u8 pad_00[0x0C];
    s32 offset_0C;
    s32 flags_10;
    u8 pad_14[0x3C];
} MemoryCardPrivateStateEntry;

typedef struct MemoryCardPrivateStateFileInfo {
    s32 channel;
    s32 file_number;
    u8 pad_08[0x0C];
} MemoryCardPrivateStateFileInfo;

typedef struct MemoryCardPrivateStateData {
    u8 pad_00[0x01];
    u8 mode_01;
    u8 pad_02[0x264 - 0x02];
    s32 base_264;
} MemoryCardPrivateStateData;

typedef struct MemoryCardWriteSaveImage {
    u8 pad_00[8];
    GuestPtr data_08;
} MemoryCardWriteSaveImage;

typedef struct MemoryCardWriteSaveProgress {
    u8 pad_00[0x0C];
    u32 transferred_0C;
    u32 total_10;
    u8 pad_14[0x3C];
} MemoryCardWriteSaveProgress;

typedef struct MemoryCardWriteSaveStat {
    u8 pad_00[0x2E];
    u8 bannerFormat;
    u8 pad_2F;
    u32 iconAddr;
    u16 iconFormat;
    u16 iconSpeed;
    u32 commentAddr;
    u8 pad_3C[0x30];
} MemoryCardWriteSaveStat;

typedef struct MemoryCardWriteSaveDescriptor {
    u8 *buffer_00;
    char name_04[0x18];
} MemoryCardWriteSaveDescriptor;

typedef SkiesTask MemoryCardWriteSaveObject;

typedef struct {
    char pad[0x268];
    int value;
} MemoryCardClearSavePhaseUnkInner;

typedef struct {
    char pad[0x24];
    MemoryCardClearSavePhaseUnkInner *inner;
} MemoryCardClearSavePhaseUnk;

typedef struct MemoryCardStartReadDescriptor {
    void *buffer_00;
    char name_04[0x10];
    s32 mode_14;
    s32 channel_18;
    u8 pad_1C[0x0C];
} MemoryCardStartReadDescriptor;

typedef struct MemoryCardStartReadProgress {
    u8 pad_00[0x50];
} MemoryCardStartReadProgress;

typedef struct {
    void *inner;
} MemoryCardFreeDescriptorBufferUnk;

typedef struct SaveBufferPrepareWriteState {
  void *allocation;
  char name[0x10];
  u32 mode;
  int channel;
  u32 reserved;
  u16 header_halfword;
  u8 header_bytes[6];
} SaveBufferPrepareWriteState;

typedef struct SavedSelection {
  u16 first;
  u8 values[6];
  u8 trailing[4];
} SavedSelection;

typedef struct SaveBuildImageFromGameResource {
    u8 pad_00[0x10];
    u8 field_10[0x16A0];
    u32 field_16B0;
    u8 field_16B4;
    u8 pad_16B5[0x33];
    f32 field_16E8;
    f32 field_16EC;
    f32 field_16F0;
    u32 field_16F4;
    u32 field_16F8;
    u32 field_16FC;
    u8 pad_1700[0x04];
    f32 field_1704;
    f32 field_1708;
    f32 field_170C;
    u32 field_1710;
    u32 field_1714;
    u32 field_1718;
    u8 pad_171C[0xC54];
    u8 field_2370[0xD58];
    u8 field_30C8[0x120];
    u8 pad_31E8[0x02];
    s16 field_31EA;
} SaveBuildImageFromGameResource;

typedef struct SaveBuildImageFromGameRouteState {
    u8 pad_00[0x04];
    u32 field_04;
    u8 field_08;
} SaveBuildImageFromGameRouteState;

typedef struct SaveBuildImageFromGameTransform {
    u8 pad_00[0x38];
    f32 field_38;
    f32 field_3C;
    f32 field_40;
    u32 field_44;
    u32 field_48;
    u32 field_4C;
    u8 pad_50[0x04];
    f32 field_54;
    f32 field_58;
    f32 field_5C;
    u32 field_60;
    u32 field_64;
    u32 field_68;
} SaveBuildImageFromGameTransform;

typedef struct {
    unsigned char pad_0[0xC];
    int field_C;
    int field_10;
    unsigned char pad_14[0x3C];
} MemoryCardClearTransferCountersRecord;

typedef struct {
    void *slot0;
    void *slot1;
} SaveMenuTeardownResourceSlots;

typedef struct Loader {
    unsigned char pad_00[0x54];
    u32 size_54;
} Loader;

typedef struct { int slot0; int slot1; } ChannelFlags;

typedef struct SaveMenuRelocateTplFile {
    u32 version;
    u32 count;
    GuestPtr records;
} SaveMenuRelocateTplFile;

typedef struct SaveMenuRelocateTplRecord {
    GuestPtr texture;
    GuestPtr palette;
} SaveMenuRelocateTplRecord;

_Static_assert(__builtin_offsetof(Task, flags) == 0x18, "task flags are at host +0x18 (task.h)");
_Static_assert(__builtin_offsetof(Task, state) == 0x28, "task slot 0 is at host +0x28 (task.h)");
_Static_assert(__builtin_offsetof(SourceState, field_250) == __builtin_offsetof(CardMenu, complete_250),
               "the scan-complete flag is the s32 at retail +0x250 (card_menu.h)");
_Static_assert(__builtin_offsetof(NewObject, state) == __builtin_offsetof(SkiesTask, slots[0]),
               "the scan record is task slot 0 (task.h)");
_Static_assert(__builtin_offsetof(NewObject, field_28) == __builtin_offsetof(SkiesTask, slots[1]),
               "the scan buffer is task slot 1 (task.h)");

extern char save_file_name_base[];
extern const char save_comment_text[];
extern const char memory_card_banner_path[];
extern const char memory_card_icon_path[];
extern const char save_menu_source_name[];
extern const char save_menu_tpl_message[];
extern s8 *const save_place_names[];
extern u8 character_records[];
extern u8 ship_presets[];
extern char save_image_signature[];
extern FileHeader save_card_status;
extern MemoryCardPrivateStateFileInfo save_card_file;
extern char save_file_name[];
extern u8 save_header_selection[0x0C];
extern u8 card_transfer_descriptor[];
extern MemoryCardPrivateStateEntry card_channel_records[];
extern int saved_pose_values[];
extern float saved_pose_coords[];
extern u8 field_persistent_state[];
extern u8 script_byte_variables[];
extern u8 event_flag_bits[];
extern u8 party_route[];
extern unsigned char tpl_file_cache[];
extern int heap_current_index;
extern void *memory_card_icon_tpl;
extern void *memory_card_banner_tpl;
extern StateSlots card_poll_states;
extern u32 card_poll_mask;
extern u8 card_channel_busy[2];
extern s32 card_format_state;
extern s32 card_mounted[2];
extern void *card_work_areas[];
extern s16 saved_pose_floors[2];
extern int saved_pose_valid[2];
extern int card_write_in_progress;
extern int field_stage_requested;
extern unsigned char display_cache_initialized;
extern s8 memory_card_format_slot_label_format[8];
extern char memory_card_has_skies_save_format[6];
extern const char restored_name_text[1];
extern int skies_retail_card_pacing;
extern void skies_new_game_plus_note_slot(int slot, const u8 *image); /* --new-game-plus */
/* --save-files (src/features/saves/save_files.c, decision 0032): the list's page decides
 * the file number of each row. */
extern int skies_save_files;
extern unsigned int skies_save_files_number(unsigned int slot);
extern void skies_save_files_choose_page(s32 channel);

extern void heap_free(s32 heap, void *block);
extern void *heap_allocate_zeroed(int heap_index, u32 size);
extern void save_display_backdrop_task(SkiesTask *object);
extern s32 memory_card_map_status(s32 status);
extern void flags_clear_not_kept_by_save(void);
extern void disc_change_to_saved_directory(void);
extern int file_load_into_buffer_waiting(Loader *loader, void *buffer, int size);
extern void stepped_loader_release_forward(Loader *loader);
extern Loader *file_open_forward(const char *path);
extern void boot_report_fatal_error(const char *file, int line, const char *format, ...);
extern void reset_button_track(void);
extern void words_copy_block(void *, const void *, int);
extern void arena_free_list0_clone(void *resource);
extern void *arena_allocate_counted_flagged_list0(u32 count, u32 size);
extern void *arena_allocate_tracked(s32 size);
extern void party_refresh_summary(void);
extern void script_set_variable15(int);
extern void ship_stats_selectors_apply_shared(void);
extern SkiesTask *task_create_at_head( void *parent, void (*callback)(SkiesTask *) );
extern NewObject *task_create_after_parent(SkiesTask *owner, void (*callback)(void));
extern void play_time_set(void *);
extern s32 fn_80245960(s32 index);
extern s32 fn_80245990(s32 index, s32 *out0, s32 *out1);
extern s32 fn_802470A8(s32 channel);
extern s32 fn_802480AC(s32 index, s32 *out, s32 arg2);
extern s32 fn_80248708(s32, void *, void *);
extern void fn_80248DCC(s32 index, void *resource, MemoryCardMountAndCheckCallback callback, s32 arg3);
extern s32 fn_80249008(s32 index);
extern s32 fn_80249850(s32 index, CARDCallback callback);
extern int fn_80249B18(int, char *, CardInfo *);
extern int fn_80249C90(CardInfo *);
extern s32 fn_80249E1C(s32 channel, const char *name, s32 size, MemoryCardPrivateStateFileInfo *file_info, void *callback);
extern s32 fn_8024A324(MemoryCardPrivateStateFileInfo *file_info, void *buffer, s32 length, s32 offset, void *callback);
extern int fn_8024A46C(CardInfo *, void *, int, int);
extern s32 fn_8024A6D4(MemoryCardPrivateStateFileInfo *file_info, void *buffer, s32 length, s32 offset, void *callback);
extern s32 fn_8024A88C(s32 channel, const char *name, void *callback);
extern s32 fn_8024AB94(s32 arg0, s32 arg1, FileHeader *arg2);
extern s32 fn_8024AE34(s32 channel, s32 file_number, void *stat);
extern s32 fn_8024B18C(s32 channel, s32 file_number, s32 attributes);
extern EightByteEntry *tpl_get_image(void *resource, s32 index);
extern void tpl_release_palette(void *record);
extern void *fn_80252EB8(void *owner, const char *path, void *resource, void (*callback)(int));
extern void *fn_80252FF0(void *owner, const char *path);
extern void fn_8025CB24(s8 *destination, s8 *format, ...);
extern void *fn_8025ED74(FileHeader *arg0, char *arg1);
extern int fn_8025EF88(const void *, const void *);
extern void fn_8025F0B0(char *, const char *);
extern void fn_8025F120(char *, const char *);
extern void *memcpy(void *, const void *, u32);
extern void *memset(void *destination, int value, u32 size);
extern s32 strlen(const s8 *text);

void memory_card_format_slot_label(s32 slot, s32 index, s8 *out, s32 width);
s32 memory_card_mount_and_check(s32 index, s32 *out);
s32 memory_card_format_step(s32 index, s32 *result);
void memory_card_reset_format_state(void);
void memory_card_format_done_stub(int channel, int result);
s32 memory_card_probe_status(s32 channel);
s32 memory_card_poll_both_slots(s32 *out_changed);
void memory_card_reset_poll_state(void);
void memory_card_slot1_detached(void);
void memory_card_slot0_detached(void);
void save_object_set_progress(SaveObjectSetProgressObject* object, u32 numerator, u32 denominator);
void memory_card_scan_slot(Task *task);
NewObject *memory_card_create_scan_task(SkiesTask *owner);
s32 memory_card_service_channel(void);
void memory_card_unmount_both(void);
void memory_card_clear_channel_flags(void);
int memory_card_has_skies_save(void *channel);
s32 memory_card_find_skies_save(s32 channel, char *file_name, s32 *exists_out);
void save_file_name_for_index(int index_wide, char* path);
s32 memory_card_private_state(s32 channel, SkiesTask *object);
s32 memory_card_write_save(MemoryCardWriteSaveObject *object, s32 *output);
void memory_card_clear_save_phase(MemoryCardClearSavePhaseUnk *task);
s32 memory_card_start_read(MemoryCardWriteSaveObject *object);
void memory_card_free_descriptor_buffer(MemoryCardFreeDescriptorBufferUnk *owner);
void *save_buffer_prepare_write(void *data, int channel, const char *path);
void save_restore_game_from_image(u8 *state);
extern void skies_load_where_saved_arm(const u8 *image);
extern void skies_unplaced_load_arm(void);
extern void skies_load_where_saved_stamp(u8 *image);
extern void skies_dialogue_log_stamp(u8 *image);         /* --dialogue-log (docs/dialogue-log.md) */
extern void skies_dialogue_log_restore(const u8 *image);
extern void skies_load_missing_room(void);               /* src/features/saves/missing_room.c */
extern int skies_new_game_plus_take(const u8 *image);    /* New Game+ (docs/new-game-plus.md) */
extern void skies_new_game_plus_stamp(u8 *image);
extern void skies_new_game_plus_restore(const u8 *image);
SaveBuildImageFromGameResource *save_build_image_from_game(void);
u32 save_checksum_words(const u32* data, u32 size);
void memory_card_clear_transfer_counters(int index);
void save_menu_teardown(void);
void save_menu_load_resident_files(void *menu);
void save_menu_release_resident_callback(void *block);
void save_menu_relocate_tpl(SaveMenuRelocateTplFile *texture_palette);
SkiesTask *save_display_backdrop_create(void *parent);

/* --- 0x801A2424: format a memory card slot's label --- */

/*
 * memory_card_format_slot_label: format a memory card slot's label.
 *
 * Game: the "#n name" line of a card slot: the name comes from save_place_names, cut to fit the width.
 * In: slot, index (the name), out, width.
 * Out: none.
 * Side effects: writes the string.
 * Confirmed: read from the code and the decompiled source; not
 *   traced in a run
 */
void memory_card_format_slot_label(s32 slot, s32 index, s8 *out, s32 width)
{
    s8 *name;
    s8 *cursor;
    s32 length;
    s32 remaining;
    s32 i;

    name = save_place_names[index];

    length = strlen(name);
    remaining = width - 4;
    if (length < remaining) {
        fn_8025CB24(out, memory_card_format_slot_label_format, slot, name);
    } else {
        out[0] = '#';
        out[1] = slot + '0';
        out[2] = ' ';
        cursor = out + 3;
        for (i = 3; i < remaining - 1; i++, name++, cursor++) {
            if (*name == 0) {
                break;
            }
            *cursor = *name;
        }
        *cursor = 0;
    }
}

/* --- 0x801A2500: mount a memory card and check it --- */

static inline void unmount_channel(s32 index) {
  if ((*(MemoryCardMountAndCheckResourceTable *)&card_work_areas).slot[index]) {
    s32 unmount_status;
    reset_button_track();
    unmount_status = fn_80249008(index);
    if (unmount_status == 0 || unmount_status == -3) {
      arena_free_list0_clone((*(MemoryCardMountAndCheckResourceTable *)&card_work_areas).slot[index]);
      (*(MemoryCardMountAndCheckResourceTable *)&card_work_areas).slot[index] = 0;
    }
  }
}
static inline s32 wait_status(s32 index) {
  s32 status;
  do {
    reset_button_track();
    status = fn_80245960(index);
  } while (status == -1);
  return status;
}
/*
 * memory_card_mount_and_check: mount a memory card and check it.
 *
 * Game: makes a card ready for file work: mounts it (allocating its 0xA000-byte work area) and
 *   runs the card check.
 * In: index (the slot), out (receives the last status, may be null).
 * Out: 1 when the card is mounted and sound, else 0 (the card is unmounted and the work area
 *   freed).
 * Side effects: sets card_mounted[index] on success.
 * Confirmed: read from the code and the decompiled source; not
 *   traced in a run
 */
s32 memory_card_mount_and_check(s32 index, s32 *out) {
  s32 stack_result, status, result;
  if (!(*(MemoryCardMountAndCheckResourceTable *)&card_work_areas).slot[index])
    (*(MemoryCardMountAndCheckResourceTable *)&card_work_areas).slot[index] = arena_allocate_tracked(0xA000);
  fn_80248DCC(index, (*(MemoryCardMountAndCheckResourceTable *)&card_work_areas).slot[index],
              index == 0 ? memory_card_slot0_detached : memory_card_slot1_detached, 0);
  status = wait_status(index);
  switch (status) {
  case 0:
  case -6:
    fn_802480AC(index, &stack_result, 0);
    if ((status = wait_status(index)) != 0) {
      unmount_channel(index);
      result = 0;
    } else {
      card_mounted[index] = 1;
      result = 1;
    }
    break;
  default:
    unmount_channel(index);
    result = 0;
    break;
  }
  if (out)
    *out = status;
  return result;
}

/* --- 0x801A2670: step the memory card format --- */

/*
 * memory_card_format_step: step the memory card format.
 *
 * Game: the format screen's state machine (card_format_state): mount, start the format, wait for it.
 * In: index (the slot), result (receives the status when done).
 * Out: 1 when finished, else 0.
 * Side effects: advances card_format_state; unmounts the card at the end.
 * Confirmed: read from the code and the decompiled source; not
 *   traced in a run
 */
s32 memory_card_format_step(s32 index, s32 *result) {
  s32 status;
  s32 callback_status;
  s32 success = 0;
  switch (card_format_state) {
  case 0:
    if (!(*(MemoryCardMountAndCheckResourceTable *)&card_work_areas).slot[index])
      (*(MemoryCardMountAndCheckResourceTable *)&card_work_areas).slot[index] = arena_allocate_tracked(0xA000);
    fn_80248DCC(index, (*(MemoryCardMountAndCheckResourceTable *)&card_work_areas).slot[index],
                index == 0 ? memory_card_slot0_detached : memory_card_slot1_detached, 0);
    status = wait_status(index);
    switch (status) {
    case 0:
    case -6:
    case -13:
      card_format_state = 1;
      break;
    default:
      *result = status;
      success = 1;
      break;
    }
    break;
  case 1:
    if ((callback_status = fn_80249850(index, memory_card_format_done_stub)) == 0 ||
        callback_status == -1) {
      card_format_state = 2;
    } else {
      unmount_channel(index);
      *result = callback_status;
      success = 1;
    }
    break;
  case 2:
    status = fn_80245960(index);
    if (status == -1)
      break;
    if (status == 0) {
      unmount_channel(index);
      *result = 0;
      success = 1;
    } else {
      unmount_channel(index);
      *result = status;
      success = 1;
    }
    break;
  default:
    *result = -128;
    success = 1;
    break;
  }
  return success;
}

/* --- 0x801A289C: resets the memory-card format state machine (memory_card_format_step) to state 0 --- */

/* Resets the memory-card format state machine (memory_card_format_step) to state 0. */
void memory_card_reset_format_state(void) {
    card_format_state = 0;
}

/* --- 0x801A28A8: the format callback, which does nothing --- */

/*
 * memory_card_format_done_stub: the format callback, which does nothing.
 *
 * Game: the completion callback handed to the card format; the state machine polls instead.
 * In: channel, result.
 * Out: none.
 * Side effects: none.
 * Confirmed: read from the code and the decompiled source; not
 *   traced in a run
 */
void memory_card_format_done_stub(int channel, int result) {}

/* --- 0x801A28AC: a memory card slot's probe status --- */

/*
 * memory_card_probe_status: a memory card slot's probe status.
 *
 * Game: asks whether a card is in a slot and maps the answer to the save menu's status codes.
 * In: channel (the slot).
 * Out: the mapped status (memory_card_map_status).
 * Side effects: tracks the reset button while it waits.
 * Confirmed: read from the code and the decompiled source; not
 *   traced in a run
 */
s32 memory_card_probe_status(s32 channel) {
    s32 status;
    reset_button_track();

    while ((status = fn_80248708(channel, 0, 0)) == -1) {
    }

    return memory_card_map_status(status);
}

/* --- 0x801A28F4: poll both memory card slots --- */

static inline s32 choose_status(const s32 *status, s32 *selected)
{
    s32 result = status[0];
    s32 other;
    *selected = 0;
    if (result == 0 || (other = status[1]) == 0)
        return 0;
    if (result == 4) {
        if (other != 1) {
            *selected = 1;
            result = other;
        } else {
            return result;
        }
    } else if (other == 4) {
        switch (result) {
        case 1:
            *selected = 1;
            result = other;
            break;
        default:
            break;
        }
    } else {
        switch (result) {
        case 1:
            if (other != 1) {
                *selected = 1;
                result = other;
            }
            break;
        default:
            break;
        }
    }
    return result;
}

/*
 * memory_card_poll_both_slots: poll both memory card slots.
 *
 * Game: the storage screen's check of both slots: absent (1), needs formatting (2), busy (5), no
 *   room without or with a Skies save (6, 7), or usable (0); then picks the slot to report.
 * In: out_changed (receives the chosen slot).
 * Out: the chosen slot's status.
 * Side effects: mounts and unmounts each newly seen card; keeps the per-slot states in
 *   card_poll_states and the seen mask in card_poll_mask.
 * Confirmed: read from the code and the decompiled source; not
 *   traced in a run
 */
s32 memory_card_poll_both_slots(s32 *out_changed)
{
    s32 poll0;
    s32 poll1;
    s32 out0;
    s32 wait_value;
    s32 out1;
    s32 ret;
    s32 status[2];
    u32 mask;
    s32 index;
    u32 pending_mask;
    MemoryCardPollBothSlotsSlotState slots;

    pending_mask = 0;
    index = 0;
    slots.status_slot = &status[0];
    slots.state_slot = &card_poll_states.slots[0];
    slots.resource_slot = &(*(ResourceSlots *)&card_work_areas).slots[0];

    while (index < 2) {
        s32 result;

        mask = 1U << index;
        *slots.status_slot = 0;
        reset_button_track();
        do {
            result = fn_80248708(index, &poll0, &poll1);
        } while (result == -1);

        if (result != 0) {
            switch (result) {
            case -3:
                *slots.status_slot = 1;
                card_poll_mask &= ~mask;
                break;
            case -2:
                *slots.status_slot = 5;
                card_poll_mask |= mask;
                break;
            default:
                *slots.status_slot = *slots.state_slot;
                break;
            }
        } else if ((card_poll_mask & mask) != 0) {
            *slots.status_slot = *slots.state_slot;
        } else {
            *slots.resource_slot = arena_allocate_tracked(0xA000);
            ((void (*)(s32, void *, void (*)(void), s32))fn_80248DCC)(index, *slots.resource_slot, index == 0 ? memory_card_slot0_detached : memory_card_slot1_detached, 0);

            do {
                reset_button_track();
                result = fn_80245960(index);
            } while (result == -1);

            if (result == 0) {
                pending_mask |= mask;
            } else if (result == -6 || result == -13) {
                pending_mask |= mask;
                *slots.status_slot = 2;
            } else {
                *slots.status_slot = memory_card_map_status(result);
            }

            if (result == 0 || result == -6) {
                fn_802480AC(index, &out0, 0);
                do {
                    reset_button_track();
                    result = fn_80245960(index);
                } while (result == -1);

                if (out0 != 0 && result == 0) {
                    *slots.status_slot = 0;
                }
                if (result != 0) {
                    *slots.status_slot = memory_card_map_status(result);
                } else {
                    s32 frames;

                    do {
                        result = fn_80245990(index, &out1, &wait_value);
                    } while (result == -1);

                    if (result == 0) {
                        if (wait_value <= 0) {
                            frames = 0;
                        } else {
                            frames = out1 / 0x6000;
                            if (frames > 7) {
                                frames = 7;
                            }
                        }
                    } else {
                        frames = 0;
                    }

                    result = ((s32 (*)(s32))memory_card_has_skies_save)(index);
                    if (frames == 0) {
                        if (result != 0) {
                            *slots.status_slot = 7;
                        } else {
                            *slots.status_slot = 6;
                        }
                    }
                }
            }

            if ((pending_mask & mask) != 0) {
                reset_button_track();
                fn_80249008(index);
            }
            arena_free_list0_clone(*slots.resource_slot);
            *slots.resource_slot = 0;
            *slots.state_slot = *slots.status_slot;
            card_poll_mask |= mask;
        }

        index++;
        slots.status_slot++;
        slots.state_slot++;
        slots.resource_slot++;
    }

    ret = choose_status(status, out_changed);

    card_poll_states.slots[0] = status[0];
    card_poll_states.slots[1] = status[1];
    return ret;
}

/* --- 0x801A2C40: reset the memory card poll state --- */

/*
 * memory_card_reset_poll_state: reset the memory card poll state.
 *
 * Game: forgets what the last poll saw, so the next one mounts the cards again.
 * In: none.
 * Out: none.
 * Side effects: clears card_poll_mask and sets slot 0's state to 1.
 * Confirmed: read from the code and the decompiled source; not
 *   traced in a run
 */
void memory_card_reset_poll_state(void) {
    (*(s32 *)&card_poll_mask) = 0;
    ((s32 *)&card_poll_states)[0] = 1;
    ((s32 *)&card_poll_states)[0] = 1;
}

/* --- 0x801A2C58: memory-card slot 1 detach callback --- */

/* Memory-card slot 1 detach callback: unmounts and frees the channel's
 * work area when unmount reports 0 or -3, then clears the channel word.
 */
void memory_card_slot1_detached(void) {
    if ((*(MemoryCardSlot1DetachedResourceSlots *)&card_work_areas).slot1 != 0) {
        s32 status;

        reset_button_track();
        status = fn_80249008(1);
        /* ready / no card */
        if (status == 0 || status == -3) {
            arena_free_list0_clone((*(MemoryCardSlot1DetachedResourceSlots *)&card_work_areas).slot1);
            (*(MemoryCardSlot1DetachedResourceSlots *)&card_work_areas).slot1 = 0;
        }
    }

    (*(FlagSlots *)&card_mounted).slot1 = 0;
}

/* --- 0x801A2CC4: memory-card slot 0 detach callback --- */

/* Memory-card slot 0 detach callback: unmounts and frees the channel's
 * work area when unmount reports 0 or -3, then clears the channel word.
 */
void memory_card_slot0_detached(void) {
    if ((*(void* *)&card_work_areas) != 0) {
        s32 status;

        reset_button_track();
        status = fn_80249008(0);
        /* ready / no card */
        if (status == 0 || status == -3) {
            arena_free_list0_clone((*(void* *)&card_work_areas));
            (*(void* *)&card_work_areas) = 0;
        }
    }

    (*(s32 *)&card_mounted) = 0;
}

/* --- 0x801A2D20: store a save transfer's progress --- */

/* Stores numerator / denominator (the card transfer progress fraction) in
 * the save object's payload at +0x1C.
 */
/*
 * save_object_set_progress: store a save transfer's progress.
 *
 * Game: the progress bar of a card read or write.
 * In: object, numerator (bytes moved), denominator (bytes in all).
 * Out: none.
 * Side effects: writes the fraction at +0x1C of the object's payload.
 * Confirmed: read from the code and the decompiled source; not
 *   traced in a run
 */
void save_object_set_progress(SaveObjectSetProgressObject* object, u32 numerator, u32 denominator) {
    ((SaveObjectSetProgressPayload *)TASK_SLOT0(object))->ratio = (f32)numerator / (f32)denominator;
}

/* --- 0x801A2D60: save menu memory-card slot scan --- */

/*
 * Departure from the decomp: the
 * task's flags and state are read at host +0x18/+0x19 (SkiesTask, task.h), where the
 * decomp's `u8 padc[12]` after the 8-byte owner pointer put them at +0x1C/+0x1D.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009.
 *
 * Mounts the card (memory_card_mount_and_check), counts free slots from the free space, then for each
 * slot opens its file, reads the save header block into a 24 KiB buffer and records
 * the slot's status, party, level, time and name in the owner's state when its
 * checksum and signature match; state 4 unmounts and publishes the count, and 0xFF
 * frees the buffer and sets the kill flag. The per-slot steps run in one frame on
 * the host (see memory_card_scan_slot below).
 */

static inline u32 checksum(const void *buffer, u32 bytes) {
  const u32 *data;
  u32 sum, i;
  if (!buffer)
    return 0;
  data = buffer;
  bytes >>= 2;
  sum = 0;
  for (i = 0; i < bytes; i++)
    sum ^= *data++;
  return sum;
}
static inline void memory_card_scan_slot_unmount_channel(int channel) {
  if (card_work_areas[channel]) {
    int status;
    reset_button_track();
    status = fn_80249008(channel);
    if (status == 0 || status == -3) {
      arena_free_list0_clone(card_work_areas[channel]);
      card_work_areas[channel] = 0;
    }
  }
}
static void scan_step(Task *task) {
  SaveHeader *data;

  SkiesTask *owner = task->owner;
  CardMenu *menu = CARD_MENU(owner);
  int *result = &menu->result_25C[task->state->channel];
  int error, exists, files, bytes;
  char suffix[8];
  CardInfo info;
  if (task->phase > 254 && card_mounted[task->state->channel] == 0) {
    *result = 1;
    task->phase = 4;
  }
  switch (task->phase) {
  case 0:
  case 254: {
    int free_slots, query_result, channel;
    card_write_in_progress = 1;
    task->state->slot = 0;
    if (memory_card_mount_and_check(task->state->channel, &error) == 0) {
      *result = memory_card_map_status(error);
      task->state->free_slots = 0;
      task->phase = 4;
      break;
    }
    skies_save_files_choose_page(task->state->channel); /* skies: --save-files, the newest save's page */
    task->state->count = 0;
    CARD_MENU(owner)->count_14 = 0;
    channel = task->state->channel;
    do {
      query_result = fn_80245990(channel, &bytes, &files);
    } while (query_result == -1);
    if (query_result == 0) {
      if (files <= 0)
        free_slots = 0;
      else {
        free_slots = bytes / 24576;
        if (free_slots > 7)
          free_slots = 7;
      }
    } else
      free_slots = 0;
    task->state->free_slots = free_slots;
    *result = 0;
    task->phase = 1;
    break;
  }
  case 1:
    fn_8025CB24(suffix, memory_card_has_skies_save_format, skies_save_files_number(task->state->slot)); /* skies: --save-files page */
    fn_8025F120(save_file_name, save_file_name_base);
    fn_8025F0B0(save_file_name, suffix);
    error = memory_card_find_skies_save(task->state->channel, save_file_name, &exists);
    if (error == 0) {
      if (exists) {
        CARD_MENU(owner)->slots_20[task->state->slot].status_00 = 2;
        task->state->count++;
        goto next_slot;
      } else {
        task->state->count++;
        task->phase = 2;
        break;
      }
    } else if (error == -4) {
      if (task->state->free_slots > 0) {
        CARD_MENU(owner)->slots_20[task->state->slot].status_00 = 0;
        task->state->count++;
        task->state->free_slots--;
      } else
        CARD_MENU(owner)->slots_20[task->state->slot].status_00 = 3;
    next_slot:
      task->state->slot++;
      task->state->completed++;
      if (task->state->slot >= task->state->limit) {
        task->state->flag1a = 0;
        task->state->flag1b = 0;
        task->phase = 4;
      }
      break;
    } else {
      *result = memory_card_map_status(error);
      task->phase = 4;
      break;
    }

  case 2:
    task->state->blocks = 3;
    CARD_MENU(owner)->slots_20[task->state->slot].status_00 = 1;
    task->buffer = arena_allocate_tracked(24576);
    do {
      error = fn_80249B18(task->state->channel, save_file_name, &info);
    } while (error == -1);
    if (error == 0) {
      do {
        error = fn_8024A46C(&info, task->buffer, task->state->blocks << 13, 0);
      } while (error == -1);
      fn_80249C90(&info);
    }
    if (error != 0) {
      task->state->count = 0;
      CARD_MENU(owner)->count_14 = 0;
      task->phase = 4;
      *result = 1;
    } else
      task->phase = 3;
    break;
  case 3: {
    data = (SaveHeader *)(task->buffer + 0x1440);
    if (data->checksum != checksum((u32 *)data, 0x31FC)) {
      CARD_MENU(owner)->slots_20[task->state->slot].status_00 = 2;
    } else if (fn_8025EF88(data, save_image_signature) != 0) {
      CARD_MENU(owner)->slots_20[task->state->slot].status_00 = 4;
    } else {
      CARD_MENU(owner)->slots_20[task->state->slot].status_00 = 1;
      CARD_MENU(owner)->slots_20[task->state->slot].value_04 = data->first;
      CARD_MENU(owner)->slots_20[task->state->slot].location_06 = data->second;
      CARD_MENU(owner)->slots_20[task->state->slot].time_08 = data->time;
      CARD_MENU(owner)->slots_20[task->state->slot].level_0C = data->level;
      CARD_MENU(owner)->slots_20[task->state->slot].party_0E[0] = data->party[0];
      CARD_MENU(owner)->slots_20[task->state->slot].party_0E[1] = data->party[1];
      CARD_MENU(owner)->slots_20[task->state->slot].party_0E[2] = data->party[2];
      CARD_MENU(owner)->slots_20[task->state->slot].party_0E[3] = data->party[3];
      memcpy(&CARD_MENU(owner)->slots_20[task->state->slot].saved_12, &data->saved, 8);
      /* skies: the save's route, for the name a mod gives it (skies_save_place_name) */
      CARD_MENU(owner)->slots_20[task->state->slot].route_1A = (unsigned short)*(u32 *)((u8 *)data + 0x16B0);
      skies_new_game_plus_note_slot(task->state->slot, (const u8 *)data); /* skies: --new-game-plus */
    }
    arena_free_list0_clone(task->buffer);
    task->buffer = 0;
    task->phase = 1;
    goto next_slot;
  }
  case 4: {
    memory_card_scan_slot_unmount_channel(task->state->channel);
    CARD_MENU(owner)->count_14 = task->state->count;
    CARD_MENU(owner)->complete_250 = 1;
    card_write_in_progress = 0;
  }
  case 255:
    if (task->buffer) {
      arena_free_list0_clone(task->buffer);
      task->buffer = 0;
    }
    task->flags |= 0x40;
    return;
  }
  CARD_MENU(owner)->progress_1C =
      (float)task->state->completed / (float)task->state->total;
}

/*
 * memory_card_scan_slot: the save menu's memory-card slot scan ("Collecting file information").
 *
 * Game: runs while the save/load screen shows its "Collecting file information" bar; fills
 *   the list of the card's seven SA_LEGENDS.00n slots (empty, saved, unusable) with each
 *   save's party, level, play time and name for the file list. With --save-files
 *   (decision 0032) the seven rows are the list page's files, SA_LEGENDS.(7p+0..6), and
 *   the menu's first scan picks the page (skies_save_files_choose_page).
 * In: task (flags +0x18, phase +0x19, owner +0x08, scan state slot 0 +0x28, read buffer
 *   +0x30); the owner's state (+0x24) holds the slot table; the card channel in the scan
 *   state; card_mounted/card_work_areas (per-channel mount flag and work area).
 * Out: nothing.
 * Side effects: mounts and unmounts the card (memory_card_mount_and_check, fn_80249008); per slot, looks
 *   the file up (memory_card_find_skies_save), opens it and reads three 8 KiB blocks into a 24 KiB buffer;
 *   checks the XOR of 0x31FC bytes at buffer +0x1440 and the save signature, then writes
 *   the slot's status (0 free, 1 valid, 2 damaged: bad checksum or icon/comment address
 *   unset, 3 no room, 4 signature mismatch), party,
 *   level, time and name into the owner's state; writes the count, a completion flag and
 *   the progress fraction there; sets card_write_in_progress (card busy) for the scan; phase 4/0xFF
 *   frees the buffer and sets the task's kill flag 0x40.
 * Confirmed: card saves and loads in port runs, read from code (PR #46,
 *   docs/decisions/0016-memory-card-saves.md); the one-frame scan below (PR #77,
 *   docs/saves.md "Faster card screens"); seen under task_run_scheduler_pass in the save screen's
 *   console-write hang (PR #91, the development notes "Running and verifying").
 *
 * Retail runs one step of the scan a frame: three for a slot with a file (open and
 * read, check), one for an empty slot, while a card's latency kept each step busy for
 * several. On the host every step completes at once, so the per-slot steps (phases 1
 * to 3) run back to back in one frame, and "Collecting file information" lasts two
 * frames instead of up to 23. The reads, checks and the state they record are the
 * same, in the same order. --retail-card-pacing keeps retail's step a frame, for runs
 * compared with Dolphin frame for frame: the menu draws random numbers while it waits,
 * so a shorter scan changes everything random after it.
 */
void memory_card_scan_slot(Task *task) {
  int steps = 0;

  do {
    scan_step(task);
  } while (!skies_retail_card_pacing && task->phase >= 1 && task->phase <= 3 && (task->flags & 0x40) == 0 &&
           ++steps < 64);
}

/* --- 0x801A343C: create the memory card scan task --- */

/*
 * Departure from the decomp: the
 * owner's scan-complete flag at retail +0x250 is cleared as the 32-bit word memory_card_scan_slot
 * and the menu states read (card_menu.h), where the decomp's `void *field_250` view
 * cleared eight bytes, over +0x250..+0x257. The owner's payload and the new task's
 * record are task slot 0, at host +0x28 (task.h), where the decomp's `u8 pad_00[0x24]`
 * views already put them; the new task's slot 1 is host +0x30.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009 (task header) and Decision 0016 (card menu payload).
 *
 * Creates the scan task (task_create_after_parent with callback memory_card_scan_slot) under the menu, gives
 * it a 0x24-byte record for the menu's channel (+0x04) with 7 slots to scan, clears
 * the counts on both sides, sets the menu's +0x12 to 7 and the task's total to 8, or
 * 10 when the menu's +0x01 is set, and returns it.
 */

NewObject *memory_card_create_scan_task(SkiesTask *owner) {
    NewObject *object;

    object = task_create_after_parent(owner, memory_card_scan_slot);
    object->state = arena_allocate_tracked(0x24);
    object->field_28 = 0;

    object->state->mode_10 = ((SourceState *)TASK_SLOT0(owner))->mode;
    object->state->index_15 = 7;
    ((SourceState *)TASK_SLOT0(owner))->value_12 = 7;
    object->state->field_0C = 0;
    ((SourceState *)TASK_SLOT0(owner))->field_14 = 0;
    ((SourceState *)TASK_SLOT0(owner))->field_250 = 0;
    object->state->field_16 = 0;

    if (((SourceState *)TASK_SLOT0(owner))->extended == 0) {
        object->state->field_18 = object->state->index_15 + 1;
    } else {
        object->state->field_18 = object->state->index_15 + 3;
    }
    return object;
}

/* --- 0x801A3510: card channel service / save-present check --- */

s32 memory_card_service_channel(void) {
    u8 *flag = card_channel_busy;
    void **resource;
    u8 *first_flag;
    s32 index;
    s32 result;
    s32 continue_loop;

    for (continue_loop = 1, index = 0, first_flag = flag,
         result = 0, resource = card_work_areas;
         continue_loop != 0;
         flag++, resource++, index++) {
        s32 status;

        status = fn_80248708(index, 0, 0);
        if (status == -1) {
            *flag |= 0x20;
        } else if (status == 0) {
            if ((*flag & 1) != 0) {
                *flag &= ~0x20;
                if ((*flag & 2) != 0) {
                    result = 1;
                }
            } else if ((*flag & 8) != 0) {
                if (((s32 (*)(s32))memory_card_has_skies_save)(index) != 0) {
                    *flag |= 2;
                }
                reset_button_track();
                fn_80249008(index);
                if (*resource != 0) {
                    arena_free_list0_clone(*resource);
                    *resource = 0;
                }
                *flag |= 1;
                *flag &= ~0x20;
            } else if ((*flag & 4) != 0) {
                status = fn_80245960(index);
                if (status == 0) {
                    *flag &= ~4;
                    *flag |= 8;
                } else if (status != -1) {
                    *flag |= 0x10;
                    *flag |= 1;
                    *flag &= ~0x20;
                }
            } else if ((*flag & 0x10) == 0) {
                void *callback;

                callback = index == 0 ? memory_card_slot0_detached : memory_card_slot1_detached;
                if (*resource == 0) {
                    *resource = arena_allocate_tracked(0xA000);
                }
                ((s32 (*)(s32, void *, void *, void *))fn_80248DCC)(index, *resource, callback, 0);
                *flag |= 0x24;
            }
        } else {
            *flag = 0;
        }

        if (index == 0) {
            if ((*flag & 0x20) != 0) {
                continue_loop = 0;
                if ((first_flag[1] & 1) != 0 &&
                    (first_flag[1] & 2) != 0) {
                    result = 1;
                }
            }
        } else {
            continue_loop = 0;
        }
    }
    return result;
}

/* --- 0x801A372C: unmount both memory cards --- */

/*
 * memory_card_unmount_both: unmount both memory cards.
 *
 * Game: releases the cards and their work areas when the title screen moves on.
 * In: none.
 * Out: none.
 * Side effects: unmounts each slot that has a work area and frees it when the unmount succeeds.
 * Confirmed: read from the code and the decompiled source; not
 *   traced in a run
 */
void memory_card_unmount_both(void) {
    if ((*(MemoryCardSlot1DetachedResourceSlots *)&card_work_areas).slot0 != 0) {
        s32 status;

        reset_button_track();
        status = fn_80249008(0);
        if (status == 0 || status == -3) {
            arena_free_list0_clone((*(MemoryCardSlot1DetachedResourceSlots *)&card_work_areas).slot0);
            (*(MemoryCardSlot1DetachedResourceSlots *)&card_work_areas).slot0 = 0;
        }
    }

    if ((*(MemoryCardSlot1DetachedResourceSlots *)&card_work_areas).slot1 != 0) {
        s32 status;

        reset_button_track();
        status = fn_80249008(1);
        if (status == 0 || status == -3) {
            arena_free_list0_clone((*(MemoryCardSlot1DetachedResourceSlots *)&card_work_areas).slot1);
            (*(MemoryCardSlot1DetachedResourceSlots *)&card_work_areas).slot1 = 0;
        }
    }
}

/* --- 0x801A37C4: clears both memory-card channel flag bytes (see memory_card_service_channel) --- */

/* Clears both memory-card channel flag bytes (see memory_card_service_channel). */
void memory_card_clear_channel_flags(void) {
    card_channel_busy[1] = 0;
    card_channel_busy[0] = 0;
}

/* --- 0x801A37D8: does a card hold any Skies save --- */

/* Returns 1 when the card in channel's channel holds any of the save files
 * SA_LEGENDS.000 .. SA_LEGENDS.006; stops early on errors other than
 * "no such file". With --save-files (decision 0032) any SA_LEGENDS file counts, the
 * pages past the first included: one directory pass asks for the name's prefix.
 */
int memory_card_has_skies_save(void *channel) {
    char path[0x28];
    char name[8];
    int i;
    int found;
    int stop;

    if (skies_save_files) { /* skies: --save-files, every page's files */
        fn_8025F120(path, save_file_name_base);
        fn_8025F0B0(path, ".");
        return ((int (*)(void *, char *, void *))memory_card_find_skies_save)(channel, path, 0) == 0;
    }
    i = 0;
    found = 0;
    stop = 0;
    while (i < 7 && stop == 0) {
        int result;

        /* ".%03d" appended to "SA_LEGENDS" */
        fn_8025CB24(name, memory_card_has_skies_save_format, (u16)i);
        fn_8025F120(path, save_file_name_base);
        fn_8025F0B0(path, name);
        result = ((int (*)(void *, char *, void *))memory_card_find_skies_save)(channel, path, 0);
        if (result == 0) {
            stop = 1;
            found = 1;
        /* -4: file not found, try the next number */
        } else if (result != -4) {
            stop = 1;
        }
        i++;
    }
    return found;
}

/* --- 0x801A388C: find a Skies save in the card directory --- */

/*
 * Departure from the decomp: the status's game code and maker (+0x28 "GEAE", +0x2C "8P") are characters, which the
 * decomp compared as one big-endian word and halfword (0x47454145, 0x3850). On the
 * little-endian host those reads give 0x45414547 and 0x5038, so no entry matched, the
 * title screen never saw a save and left Continue disabled (memory_card_service_channel, title_menu_input).
 * They are compared as the characters they are, which is what retail's big-endian
 * loads compared.
 * porting rules: "Particle callback resource and render contracts (battle_command_rising_particles_task)", whose
 * memory-card paragraphs make the GEAE/8P identifier a save-discovery contract;
 * Decision 0016 (memory card saves).
 *
 * Visits directory entries 0 to 126 (retrying while the card is busy), skips missing
 * ones (-4, -10), stops on any other error and returns it, and returns 0 for the first
 * entry of this game whose file name contains `file_name`, reporting in *exists_out whether its
 * icon or comment address is unset. Returns -4 when none matches.
 */

/*
 * memory_card_find_skies_save: finds a Skies save file in a memory card's directory.
 *
 * Game: decides whether the card holds a save: the title screen enables Continue only
 *   when it finds one (through memory_card_service_channel -> memory_card_has_skies_save), and the save menu's slot scan
 *   (memory_card_scan_slot) asks it about each SA_LEGENDS.00n name.
 * In: channel, the card channel; file_name, the file name (or part of it) to look for; exists_out, optional
 *   out flag. Reads each directory entry's status into save_card_status (game code +0x28,
 *   maker +0x2C, icon and comment addresses +0x30/+0x38).
 * Out: 0 for the first entry with game "GEAE", maker "8P" and a name containing file_name;
 *   -4 when none matches; any other card error as returned. On a match *exists_out = 1 when the
 *   icon or comment address is 0xFFFFFFFF (the scan then marks the slot damaged).
 * Side effects: overwrites save_card_status; polls reset_button_track while the card is busy.
 * Confirmed: in port runs: before the fix Continue stayed greyed out with a valid save on
 *   the card, after it Continue comes up preselected (PR #46; the development notes
 *   "A greyed-out choice that ignores the pad"; docs/decisions/0016-memory-card-saves.md).
 *   Its 127 status calls were the stack of the save screen's console hang (PR #91).
 */

s32 memory_card_find_skies_save(s32 channel, char *file_name, s32 *exists_out) {
  s32 index = 0;
  s32 result;
  s32 keepGoing = 1;

  result = -4;

  while (index < 0x7f && keepGoing != 0) {
    s32 status;

    do {
      reset_button_track();
      status = fn_8024AB94(channel, index, &save_card_status);
    } while (status == -1);

    switch (status) {
    case -4:
    case -10:
      break;
    case 0:
      if (save_card_status.game[0] == 'G' && save_card_status.game[1] == 'E' && save_card_status.game[2] == 'A' &&
          save_card_status.game[3] == 'E' && save_card_status.company[0] == '8' && save_card_status.company[1] == 'P') {
        if (fn_8025ED74(&save_card_status, file_name) != 0) {
          if (exists_out != 0) {
            s32 invalid = 0;

            if (save_card_status.field_30 == -1 || save_card_status.field_38 == -1) {
              invalid = 1;
            }
            *exists_out = invalid != 0;
          }
          result = 0;
          keepGoing = 0;
        }
      }
      break;
    default:
      result = status;
      keepGoing = 0;
      break;
    }
    index++;
  }
  return result;
}

/* --- 0x801A39B4: build a save file name from its index --- */

/*
 * save_file_name_for_index: build a save file name from its index.
 *
 * Game: a save's file name on the card: the base name save_file_name_base followed by the formatted
 *   index.
 * In: index, path (the destination).
 * Out: none.
 * Side effects: writes the string.
 * Confirmed: read from the code and the decompiled source; not
 *   traced in a run
 */
void save_file_name_for_index(int index_wide, char* path) { u16 index = (u16)index_wide; /* skies: narrowed on entry, as on PowerPC */
    char name[8];

    fn_8025CB24(name, memory_card_has_skies_save_format, index);
    fn_8025F120(path, save_file_name_base);
    fn_8025F0B0(path, name);
}

/* --- 0x801A3A10: the memory-card module's private state --- */

/* The memory-card module's private state: the directory-entry buffer
 * (0x6C), the open file info, three further records of the unit and the two
 * per-channel entries, addressed from one section base in retail
 * (translation-unit-local objects). */

/* Matching-only emission-order aid: the unit's earlier functions touch these
 * objects in address order before the entries this function uses first; the
 * function selector drops this helper's text. */
void *memory_card_private_state_state(s32 which)
{
    switch (which) {
    case 0:
        return ((u8 *)&save_card_status);
    case 1:
        return &save_card_file;
    case 2:
        return ((u8 *)&save_file_name);
    case 3:
        return save_header_selection;
    case 4:
        return card_transfer_descriptor;
    default:
        return card_channel_records;
    }
}

s32 memory_card_private_state(s32 channel, SkiesTask *object)
{
    s32 result;
    s32 status;
    MemoryCardPrivateStateEntry *entry = &card_channel_records[channel];

    entry->flags_10 = 0x6000;
    if (((MemoryCardPrivateStateData *)TASK_SLOT0(object))->mode_01 == 0) {
        entry->flags_10 += 0x2000;
    }
    entry->offset_0C = fn_802470A8(channel) - ((MemoryCardPrivateStateData *)TASK_SLOT0(object))->base_264;
    result = fn_80245960(channel);
    if (result == 0) {
        if (((MemoryCardPrivateStateData *)TASK_SLOT0(object))->mode_01 == 0) {
            do {
                result = fn_8024AE34(channel, save_card_file.file_number, ((u8 *)&save_card_status));
            } while (result == -1);
        }
        fn_80249C90(&save_card_file);
        if (card_work_areas[channel] != 0) {
            reset_button_track();
            status = fn_80249008(channel);
            if (status == 0 || status == -3) {
                arena_free_list0_clone(card_work_areas[channel]);
                card_work_areas[channel] = 0;
            }
        }
    }
    return result;
}

/* --- 0x801A3B30: write the save file to the card --- */

#define STATE(object) CARD_MENU(object)

#define DESCRIPTOR(object) ((MemoryCardWriteSaveDescriptor *)HOST(STATE(object)->descriptor_258))

#define CARD_STAT_BANNER_MASK 0x03

#define CARD_STAT_ANIM_MASK 0x04

#define CARD_STAT_ICON_MASK 0x03

#define CARD_STAT_SPEED_MASK 0x03

#define CARDSetBannerFormat(stat, f) \
    ((stat)->bannerFormat = (u8)(((stat)->bannerFormat & ~CARD_STAT_BANNER_MASK) | (f)))

#define CARDSetIconAnim(stat, f) \
    ((stat)->bannerFormat = (u8)(((stat)->bannerFormat & ~CARD_STAT_ANIM_MASK) | (f)))

#define CARDSetIconFormat(stat, n, f) \
    ((stat)->iconFormat = (u16)(((stat)->iconFormat & ~(CARD_STAT_ICON_MASK << (2 * (n)))) | ((f) << (2 * (n)))))

#define CARDSetIconSpeed(stat, n, f) \
    ((stat)->iconSpeed = (u16)(((stat)->iconSpeed & ~(CARD_STAT_SPEED_MASK << (2 * (n)))) | ((f) << (2 * (n)))))

#define CARDSetIconAddress(stat, addr) ((stat)->iconAddr = (u32)(addr))

#define CARDSetCommentAddress(stat, addr) ((stat)->commentAddr = (u32)(addr))

/*
 * Departure from the decomp: the menu's
 * payload keeps retail layout (card_menu.h), so the transfer descriptor at +0x258 is a
 * guest address, and the bytes transferred at the start (+0x264) and the phase (+0x268)
 * are read at their retail offsets; the decomp's view put an 8-byte descriptor pointer
 * there, which moved both four bytes on. The banner and icon files keep their retail
 * layout (save_menu_relocate_tpl): their image table and their image and palette records hold
 * guest addresses, and their pixel and palette bytes stay in disc order, which is what
 * retail writes to the card. The payload is task slot 0 (host +0x28, task.h).
 * Port rule: preserve retail ABI and data assumptions;
 * "The memory-card scan callback memory_card_scan_slot ..." (the save format); Decision 0008
 * (guest addresses), Decision 0009 (task header) and Decision 0016 (memory card saves).
 *
 * Phase 0 mounts and checks the channel (memory_card_mount_and_check) and goes to 1 to replace an
 * existing save (mode +0x09 == 2) or to 3; 1 and 2 delete the old file; 3 and 4 create
 * a 0x6000-byte file (retail goes on to the poll even after a create error); 5 reads its
 * status and sets its attributes; 6 writes the comment (the game's name and the slot's
 * line, memory_card_format_slot_label), the banner and its palette at +0x40/+0xC40 and the icon and its
 * palette at +0xE40/+0x1240 into the buffer, and the status's icon and comment fields;
 * 7 writes the 0x6000-byte buffer (the port's CARDWriteAsync adapter puts the save image
 * at +0x1440 in retail byte order, src/sdk/card.c); 8 finishes the transfer as
 * memory_card_private_state does, updates the progress and reports. Cleanup unmounts the channel.
 * Returns whether it has finished, with the last status in *output.
 */

/* A TPL image or palette record (retail layout): its data at +0x08, a guest address. */

/* A TPL image table entry: the image record and its palette record, guest addresses. */

/* The memory-card module's state (owned by the memory_card_private_state unit, shared with it). */

static inline void memory_card_write_save_unmount_channel(s32 channel)
{
    if (card_work_areas[channel]) {
        s32 status;

        reset_button_track();
        status = fn_80249008(channel);
        if (status == 0 || status == -3) {
            arena_free_list0_clone(card_work_areas[channel]);
            card_work_areas[channel] = 0;
        }
    }
}

static inline void set_metadata(MemoryCardWriteSaveStat *stat)
{
    CARDSetCommentAddress(stat, 0);
    CARDSetIconAddress(stat, 0x40);
    CARDSetBannerFormat(stat, 1);
    CARDSetIconAnim(stat, 0);
    CARDSetIconFormat(stat, 0, 1);
    CARDSetIconSpeed(stat, 0, 3);
    CARDSetIconSpeed(stat, 1, 0);
}

static inline s32 fetch_status(s32 channel)
{
    s32 result;
    s32 file_number = save_card_file.file_number;

    do {
        reset_button_track();
        result = fn_8024AB94(channel, file_number, &(*(MemoryCardWriteSaveStat *)&save_card_status));
    } while (result == -1);
    return result;
}

/* Same steps as memory_card_private_state, inlined here as in retail. */
static inline s32 finish_transfer(s32 channel, MemoryCardWriteSaveObject *object)
{
    s32 result;
    s32 status;
    MemoryCardWriteSaveProgress *entry = &((MemoryCardWriteSaveProgress *)&card_channel_records)[channel];

    entry->total_10 = 0x6000;
    if (!STATE(object)->mode_01) {
        entry->total_10 += 0x2000;
    }
    entry->transferred_0C = fn_802470A8(channel) - STATE(object)->transferred_264;
    result = fn_80245960(channel);
    if (result == 0) {
        if (!STATE(object)->mode_01) {
            do {
                result = fn_8024AE34(channel, save_card_file.file_number, &(*(MemoryCardWriteSaveStat *)&save_card_status));
            } while (result == -1);
        }
        fn_80249C90(&save_card_file);
        if (card_work_areas[channel]) {
            reset_button_track();
            status = fn_80249008(channel);
            if (status == 0 || status == -3) {
                arena_free_list0_clone(card_work_areas[channel]);
                card_work_areas[channel] = 0;
            }
        }
    }
    return result;
}

static s32 save_step(MemoryCardWriteSaveObject *object, s32 *output)
{
    s32 status;
    u8 *buffer;
    s32 channel;
    s32 done;
    s32 cleanup;

    done = 0;
    cleanup = 0;
    buffer = DESCRIPTOR(object)->buffer_00;
    channel = STATE(object)->channel_04;

    switch (STATE(object)->phase_268) {
    case 0:
        if (!memory_card_mount_and_check(channel, &status)) {
            done = 1;
        } else {
            STATE(object)->phase_268 = STATE(object)->busy_09 == 2 ? 1 : 3;
        }
        break;

    case 1:
        status = fn_8024A88C(channel, DESCRIPTOR(object)->name_04, 0);
        if (status == 0 || status == -1) {
            STATE(object)->phase_268 = 2;
        } else {
            done = 1;
            cleanup = 1;
        }
        break;

    case 2:
        status = fn_80245960(channel);
        if (status == 0) {
            STATE(object)->phase_268 = 3;
        } else if (status != -1) {
            done = 1;
            cleanup = 1;
        }
        break;

    case 3:
        status = fn_80249E1C(channel, DESCRIPTOR(object)->name_04, 0x6000,
                             &save_card_file, 0);
        if (status == 0 || status == -1) {
            STATE(object)->phase_268 = 4;
        } else {
            done = 1;
            cleanup = 1;
        }
        /* Retail continues directly into polling, including after a create error. */

    case 4:
        status = fn_80245960(channel);
        if (status == 0) {
            STATE(object)->phase_268 = 5;
        } else if (status != -1) {
            done = 1;
            cleanup = 1;
        }
        break;

    case 5:
        status = fetch_status(channel);
        if (status != 0) {
            done = 1;
            cleanup = 1;
        }
        do {
            status = fn_8024B18C(channel, save_card_file.file_number, 4);
        } while (status == -1);
        if (status == 0) {
            STATE(object)->phase_268 = 6;
        } else {
            done = 1;
            cleanup = 1;
        }
        break;

    case 6: {
        EightByteEntry *palette;

        fn_8025F120(buffer, save_comment_text);
        memory_card_format_slot_label(STATE(object)->slot_07 + 1, *(u16 *)(buffer + 0x4628), buffer + 0x20, 0x20);
        if (memory_card_banner_tpl) {
            palette = tpl_get_image(memory_card_banner_tpl, 0);
            memcpy(buffer + 0x40, HOST(((MemoryCardWriteSaveImage *)HOST(palette->first_00))->data_08), 0xC00);
            memcpy(buffer + 0xC40, HOST(((MemoryCardWriteSaveImage *)HOST(palette->second_04))->data_08), 0x200);
        }
        if (memory_card_icon_tpl) {
            palette = tpl_get_image(memory_card_icon_tpl, 0);
            memcpy(buffer + 0xE40, HOST(((MemoryCardWriteSaveImage *)HOST(palette->first_00))->data_08), 0x400);
            memcpy(buffer + 0x1240, HOST(((MemoryCardWriteSaveImage *)HOST(palette->second_04))->data_08), 0x200);
            set_metadata(&(*(MemoryCardWriteSaveStat *)&save_card_status));
        }
        STATE(object)->phase_268 = 7;
        break;
    }

    case 7:
        STATE(object)->transferred_264 = fn_802470A8(channel);
        status = fn_8024A6D4(&save_card_file, buffer, 0x6000, 0, 0);
        if (status != -1 && status != 0) {
            done = 1;
            cleanup = 1;
        } else {
            STATE(object)->phase_268 = 8;
        }
        break;

    case 8:
        status = finish_transfer(channel, object);
        STATE(object)->progress_1C =
            (f32)((MemoryCardWriteSaveProgress *)&card_channel_records)[channel].transferred_0C / (f32)((MemoryCardWriteSaveProgress *)&card_channel_records)[channel].total_10;
        if (status == 0) {
            STATE(object)->phase_268 = 9;
            done = 1;
            cleanup = 1;
        } else if (status != -1) {
            done = 1;
            cleanup = 1;
        }
        break;
    }

    if (cleanup) {
        memory_card_write_save_unmount_channel(channel);
    }
    if (output) {
        *output = status;
    }
    return done;
}

/*
 * memory_card_write_save: writes the save file to the memory card (the save menu's "Saving" step).
 *
 * Game: runs after the player picks a slot and answers Yes, up to "Saving completed"; it
 *   writes SA_LEGENDS.00n (0x6000 bytes: comment, banner, icon, then the game's image at
 *   +0x1440), deleting the slot's old save first when overwriting.
 * In: object, the card menu's retail-layout payload (channel +0x4, slot +0x7, mode +0x9:
 *   2 = overwrite, transfer descriptor +0x258, phase +0x268); output, optional status out.
 * Out: 1 once the save has finished or failed, 0 while it is still running; *output gets
 *   the last card status (0 on success).
 * Side effects: mounts/unmounts the card, deletes, creates and writes the file, sets its
 *   status (banner, icon, comment offsets and formats); writes the progress fraction at
 *   +0x1C and the phase (9 on success).
 * Confirmed: port runs save and load on the routes in docs/saves.md (opening-antonio-save),
 *   the files load in retail's format (PR #46, docs/decisions/0016-memory-card-saves.md);
 *   the one-frame save (PR #77, docs/saves.md "Faster card screens"): only the directory
 *   entry's time stamp differs from the one-step-a-frame build.
 *
 * Retail runs one step of the save a frame (mount, check, create or open, write,
 * close), each a card operation with latency of its own. On the host each completes
 * at once, so the steps run back to back until the save reports done, and the
 * "Saving" bar lasts one frame instead of about nine. The card sees the same calls in
 * the same order. --retail-card-pacing keeps retail's step a frame (see memory_card_scan_slot).
 */
s32 memory_card_write_save(MemoryCardWriteSaveObject *object, s32 *output)
{
    s32 steps = 0;
    s32 done;

    do {
        done = save_step(object, output);
    } while (!done && !skies_retail_card_pacing && ++steps < 32);
    return done;
}

/* --- 0x801A4060: clears the save state record's phase word (+0x268, see memory_card_write_save) --- */

/* Clears the save state record's phase word (+0x268, see memory_card_write_save). */
void memory_card_clear_save_phase(MemoryCardClearSavePhaseUnk *task) {
    ((MemoryCardClearSavePhaseUnkInner *)TASK_SLOT0(task))->value = 0;
}

/* --- 0x801A4070: start reading a save file --- */

/*
 * Departure from the decomp: the menu's
 * payload keeps retail layout (card_menu.h), so the descriptor it publishes at +0x258
 * is a guest address and the bytes transferred at the start are stored at +0x264,
 * where the decomp's view had an 8-byte descriptor pointer that moved them to host
 * +0x268. The payload is task slot 0 (host +0x28, task.h). The module's objects are the
 * shared ones the memory_card_private_state unit owns (the decomp declared them local to the unit for
 * matching), and the read's callback is declared a pointer, as CARDReadAsync takes it.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 (guest addresses), Decision 0009 (task header) and Decision 0016
 * (memory card saves).
 *
 * Builds the slot's file name (the prefix save_file_name_base and the slot number, offset by the
 * list's page under --save-files, decision 0032), fills the
 * descriptor card_transfer_descriptor (mode 3, the channel, the name and a new 0x6000-byte buffer)
 * and publishes it, mounts and checks the channel (memory_card_mount_and_check), opens the file
 * (retrying while busy), records the bytes transferred so far and starts the 0x6000-byte
 * read (the port's CARDReadAsync adapter puts the save image at +0x1440 back in host
 * byte order, src/sdk/card.c). Returns 1 when the read has started, else 0.
 */

/* The memory-card module's state (owned by the memory_card_private_state unit, shared with it). */

s32 memory_card_start_read(MemoryCardWriteSaveObject *object)
{
    s32 status;
    char suffix[12];

    STATE(object)->descriptor_258 = 0;
    fn_8025CB24(suffix, memory_card_has_skies_save_format, skies_save_files_number(STATE(object)->slot_07)); /* skies: --save-files page */
    fn_8025F120(save_file_name, save_file_name_base);
    fn_8025F0B0(save_file_name, suffix);
    (*(MemoryCardStartReadDescriptor *)&card_transfer_descriptor).mode_14 = 3;
    (*(MemoryCardStartReadDescriptor *)&card_transfer_descriptor).channel_18 = STATE(object)->channel_04;
    fn_8025F120((*(MemoryCardStartReadDescriptor *)&card_transfer_descriptor).name_04, save_file_name);
    (*(MemoryCardStartReadDescriptor *)&card_transfer_descriptor).buffer_00 = arena_allocate_tracked(0x6000);
    STATE(object)->descriptor_258 = GUEST(&(*(MemoryCardStartReadDescriptor *)&card_transfer_descriptor));
    if (((s32 (*)(int, s32 *))memory_card_mount_and_check)(STATE(object)->channel_04, &status) == 0) {
        return 0;
    }
    do {
        status = ((s32 (*)(int, char *, MemoryCardPrivateStateFileInfo *))fn_80249B18)(STATE(object)->channel_04, save_file_name, &save_card_file);
    } while (status == -1);
    if (status != 0) {
        return 0;
    }
    STATE(object)->transferred_264 = ((s32 (*)(int))fn_802470A8)(STATE(object)->channel_04);
    status = fn_8024A324(&save_card_file, (*(MemoryCardStartReadDescriptor *)&card_transfer_descriptor).buffer_00, 0x6000, 0, (void *)0);
    if (status != -1 && status != 0) {
        return 0;
    }
    return 1;
}

/* --- 0x801A41C0: frees the descriptor's data buffer (first word) if present --- */

/* Frees the descriptor's data buffer (first word) if present; the pointer
 * is not cleared.
 */
void memory_card_free_descriptor_buffer(MemoryCardFreeDescriptorBufferUnk *owner) {
    void *inner = owner->inner;

    if (inner != 0) {
        arena_free_list0_clone(inner);
    }
}

/* --- 0x801A41EC: prepare the save buffer for writing --- */

static inline u32 checksum_words(const void *buffer, u32 bytes) {
  const u32 *data;
  u32 sum, i;
  if (!buffer)
    return 0;
  data = buffer;
  bytes >>= 2;
  sum = 0;
  for (i = 0; i < bytes; i++)
    sum ^= *data++;
  return sum;
}
/*
 * save_buffer_prepare_write: prepare the save buffer for writing.
 *
 * Game: before a save is written: stamps the slot header into the save data, stores the XOR
 *   checksum of its 0x31FC bytes after them, and copies the 0x3200 bytes into a zeroed
 *   0x6000-byte card file image at +0x1440.
 * In: data (the save data), channel, path (the file name).
 * Out: the write descriptor card_transfer_descriptor, or null when the image cannot be allocated.
 * Side effects: fills the descriptor (name, channel, mode 3, the image).
 * Confirmed: read from the code and the decompiled source; not
 *   traced in a run
 */
void *save_buffer_prepare_write(void *data, int channel, const char *path) {
  SaveBufferPrepareWriteState *state;
  u32 checksum;

  state = &(*(SaveBufferPrepareWriteState *)&card_transfer_descriptor);

  state->header_halfword = (*(SavedSelection *)&save_header_selection).first;
  state->header_bytes[0] = (*(SavedSelection *)&save_header_selection).values[0];
  state->header_bytes[1] = (*(SavedSelection *)&save_header_selection).values[1];
  state->header_bytes[2] = (*(SavedSelection *)&save_header_selection).values[2];
  state->header_bytes[3] = (*(SavedSelection *)&save_header_selection).values[3];
  state->header_bytes[4] = (*(SavedSelection *)&save_header_selection).values[4];
  state->header_bytes[5] = (*(SavedSelection *)&save_header_selection).values[5];
  fn_8025F120(state->name, path);

  state->channel = channel;
  state->reserved = 0;
  memcpy((u8 *)data + 0x31F2, &(*(SavedSelection *)&save_header_selection), 10);

  checksum = checksum_words(data, 0x31FC);
  *(u32 *)((u8 *)data + 0x31FC) = checksum;

  state->mode = 3;
  state->allocation = arena_allocate_tracked(0x6000);
  if (state->allocation == 0) {
    return 0;
  }
  memset(state->allocation, 0, 0x6000);
  memcpy((u8 *)state->allocation + 0x1440, data, 0x3200);
  return state;
}

/* --- 0x801A4354: restore the game from a loaded save image --- */

/*
 * save_restore_game_from_image: restore the game from a loaded save image.
 *
 * Game: puts a loaded save back into the running game: party, inventory and progress, event
 *   flags, the current route and the player's saved pose. Where the player then stands is the
 *   loading scene's choice: the variable 15 it sets to 20000 sends each scene's start script
 *   down its load branch, which places the player at the scene's own spot (often its save
 *   point; Alfonso's ship, route 101b, always its red save room, in Dolphin as in the port).
 *   The pose goes into the route-warp records (saved_pose_coords), which only command 0x9C reads,
 *   and the scripts' 0x9C runs on the 10000 branch (back from a battle), not on 20000.
 * In: state, the 0x3200-byte save image (host order; the card layer converts it). Reads +0x10
 *   (0x16A0-byte block), +0x16B0/+0x16B4 (route), +0x16E8..+0x171C (two poses: position
 *   floats, rotation words, a halfword each), +0x2370 (0xD58 bytes of event flags), +0x30C8
 *   (0x120 bytes), +0x31EC.
 * Out: nothing.
 * Side effects: writes game_progress, party_route (both route words and the byte at +8),
 *   field_persistent_state +0x38..+0x68, saved_pose_coords[6], saved_pose_values[6], saved_pose_floors[2] (from the
 *   halfwords at +0x1700 and +0x171C, which save_build_image_from_game never writes),
 *   saved_pose_valid[2] = 1, event_flag_bits, script_byte_variables; rebuilds the six character names and,
 *   when the index at +0x1568 is set, the name at +0x156A from the string tables; calls the
 *   refresh routines; sets field_stage_requested = 1 and variable 15 to 20000. With
 *   --load-where-saved (decision 0033), arms the placement from the image
 *   (src/features/saves/load_where_saved.c). When New Game+ was picked on the title, writes
 *   nothing: the feature keeps the image's party instead (docs/new-game-plus.md).
 * Confirmed: port runs and Dolphin loading the same save (PR #46,
 *   the development notes, decisions 0017 and 0033); called by the load step
 *   card_menu_wait_read_and_restore after the checksum passes (read from code).
 */
void save_restore_game_from_image(u8 *state) {
    int i;
    if (skies_new_game_plus_take(state)) { /* skies: --new-game-plus takes the party and leaves the rest */
        return;
    }
    play_time_set(*(void **)(state + 0x31EC));
    words_copy_block(((u8 *)&game_progress), state + 0x10, 0x16A0);
    *(int *)(party_route + 0) = *(int *)(party_route + 4) = *(int *)(state + 0x16B0);
    party_route[8] = state[0x16B4];
    for (i = 0; i < 6; i++)
        fn_8025F120(((u8 *)&game_progress) + i * 0x5C, character_records + i * 0x98);
    if (*(s8 *)(((u8 *)&game_progress) + 0x1568) >= 0)
        fn_8025F120(((u8 *)&game_progress) + 0x156A,
                    ship_presets + *(s8 *)(((u8 *)&game_progress) + 0x1568) * 0x64);
    fn_8025F120(((u8 *)&game_progress) + 0x331, restored_name_text);
    *(float *)(field_persistent_state + 0x38) = *(float *)(state + 0x16E8);
    *(float *)(field_persistent_state + 0x3C) = *(float *)(state + 0x16EC);
    *(float *)(field_persistent_state + 0x40) = *(float *)(state + 0x16F0);
    *(int *)(field_persistent_state + 0x44) = *(int *)(state + 0x16F4);
    *(int *)(field_persistent_state + 0x48) = *(int *)(state + 0x16F8);
    *(int *)(field_persistent_state + 0x4C) = *(int *)(state + 0x16FC);
    *(float *)(field_persistent_state + 0x54) = *(float *)(state + 0x1704);
    *(float *)(field_persistent_state + 0x58) = *(float *)(state + 0x1708);
    *(float *)(field_persistent_state + 0x5C) = *(float *)(state + 0x170C);
    *(int *)(field_persistent_state + 0x60) = *(int *)(state + 0x1710);
    *(int *)(field_persistent_state + 0x64) = *(int *)(state + 0x1714);
    *(int *)(field_persistent_state + 0x68) = *(int *)(state + 0x1718);
    saved_pose_valid[0] = 1;
    saved_pose_coords[0] = *(float *)(state + 0x16E8);
    saved_pose_coords[1] = *(float *)(state + 0x16EC);
    saved_pose_coords[2] = *(float *)(state + 0x16F0);
    saved_pose_values[0] = *(int *)(state + 0x16F4);
    saved_pose_values[1] = *(int *)(state + 0x16F8);
    saved_pose_values[2] = *(int *)(state + 0x16FC);
    saved_pose_floors[0] = *(s16 *)(state + 0x1700);
    saved_pose_valid[1] = 1;
    saved_pose_coords[3] = *(float *)(state + 0x1704);
    saved_pose_coords[4] = *(float *)(state + 0x1708);
    saved_pose_coords[5] = *(float *)(state + 0x170C);
    saved_pose_values[3] = *(int *)(state + 0x1710);
    saved_pose_values[4] = *(int *)(state + 0x1714);
    saved_pose_values[5] = *(int *)(state + 0x1718);
    saved_pose_floors[1] = *(s16 *)(state + 0x171C);
    words_copy_block(event_flag_bits, state + 0x2370, 0xD58);
    words_copy_block(script_byte_variables, state + 0x30C8, 0x120);
    flags_clear_not_kept_by_save();
    party_refresh_summary();
    ship_stats_selectors_apply_shared();
    field_stage_requested = 1;
    script_set_variable15(20000);
    skies_load_where_saved_arm(state); /* skies: --load-where-saved (decision 0033) */
    skies_unplaced_load_arm(); /* skies: a scene with no way to load (docs/saves.md) */
    skies_dialogue_log_restore(state); /* skies: --dialogue-log, the save's own log */
    skies_load_missing_room();         /* skies: a save in a room no file holds (a mod's, off) */
    skies_new_game_plus_restore(state); /* skies: New Game+, the save's tag at +0x2340 */
}

/* --- 0x801A456C: build the save image from the game's state --- */

/*
 * save_build_image_from_game: build the save image from the game's state.
 *
 * Game: makes what a save records: allocates the 0x3200-byte image that goes at +0x1440 of
 *   SA_LEGENDS.00n and copies the game's state into it (the inverse of
 *   save_restore_game_from_image). +0x1700..+0x236F stay zero: retail reads +0x1700 and
 *   +0x171C back but writes neither, and nothing reads or writes +0x1720..+0x236F.
 * In: none. Reads save_image_signature (16-byte signature), game_progress (0x16A0 bytes: party,
 *   inventory, progress), party_route (route), field_persistent_state +0x38..+0x68 (the player's pose),
 *   event_flag_bits (0xD58 bytes, event flag words), script_byte_variables (0x120 bytes) and a signed
 *   configuration byte.
 * Out: the allocated image.
 * Side effects: one 0x3200-byte allocation. With --load-where-saved (decision 0033), writes
 *   the ground under the player at +0x1700 and the camera and the scene's colour at +0x1720
 *   (src/features/saves/load_where_saved.c). With --dialogue-log, writes "DLG1" and the id of
 *   the save's dialogue log at +0x2360 (src/features/dialogue/dialogue_log.cpp). In a New
 *   Game+, writes "NGP1", its count and its carried characters at +0x2340
 *   (src/features/newgameplus/new_game_plus.c).
 * Confirmed: a port save on Alfonso's ship (frame 25771) compared byte for byte with Dolphin's
 *   memory at the same state (PR #46, the development notes): the image is
 *   written in host order and src/formats/save_data.c's width map converts it to retail order
 *   at the card. +0x1700..+0x236F zero in every port and Dolphin save read (2026-11-20).
 */
SaveBuildImageFromGameResource *save_build_image_from_game(void) {
    SaveBuildImageFromGameResource *resource;

    resource = arena_allocate_counted_flagged_list0(1, 0x3200);
    words_copy_block(resource, ((u8 *)&save_image_signature), 0x10);
    resource->field_31EA = ((s8 *)&script_byte_variables)[0x32];
    words_copy_block(resource->field_10, ((u8 *)&game_progress), 0x16A0);
    resource->field_16B0 = (*(SaveBuildImageFromGameRouteState *)&party_route).field_04;
    resource->field_16B4 = (*(SaveBuildImageFromGameRouteState *)&party_route).field_08;
    resource->field_16E8 = (*(SaveBuildImageFromGameTransform *)&field_persistent_state).field_38;
    resource->field_16EC = (*(SaveBuildImageFromGameTransform *)&field_persistent_state).field_3C;
    resource->field_16F0 = (*(SaveBuildImageFromGameTransform *)&field_persistent_state).field_40;
    resource->field_16F4 = (*(SaveBuildImageFromGameTransform *)&field_persistent_state).field_44;
    resource->field_16F8 = (*(SaveBuildImageFromGameTransform *)&field_persistent_state).field_48;
    resource->field_16FC = (*(SaveBuildImageFromGameTransform *)&field_persistent_state).field_4C;
    resource->field_1704 = (*(SaveBuildImageFromGameTransform *)&field_persistent_state).field_54;
    resource->field_1708 = (*(SaveBuildImageFromGameTransform *)&field_persistent_state).field_58;
    resource->field_170C = (*(SaveBuildImageFromGameTransform *)&field_persistent_state).field_5C;
    resource->field_1710 = (*(SaveBuildImageFromGameTransform *)&field_persistent_state).field_60;
    resource->field_1714 = (*(SaveBuildImageFromGameTransform *)&field_persistent_state).field_64;
    resource->field_1718 = (*(SaveBuildImageFromGameTransform *)&field_persistent_state).field_68;
    words_copy_block(resource->field_2370, event_flag_bits, 0xD58);
    words_copy_block(resource->field_30C8, ((s8 *)&script_byte_variables), 0x120);
    skies_load_where_saved_stamp((u8 *)resource); /* skies: --load-where-saved (decision 0033) */
    skies_dialogue_log_stamp((u8 *)resource); /* skies: --dialogue-log, the log's tag at +0x2360 */
    skies_new_game_plus_stamp((u8 *)resource); /* skies: New Game+, its tag at +0x2340 */

    return resource;
}

/* --- 0x801A4684: the XOR checksum of a save region --- */

/*
 * save_checksum_words: the XOR checksum of a save region.
 *
 * Game: the check word a save carries: every 32-bit word of the region XORed together.
 * In: data, size (in bytes).
 * Out: the checksum; 0 for a null pointer.
 * Side effects: none.
 * Confirmed: read from the code and the decompiled source; not
 *   traced in a run
 */
u32 save_checksum_words(const u32* data, u32 size) {
    u32 checksum;
    u32 i;

    if (data == 0) {
        return 0;
    }

    size >>= 2;
    checksum = 0;
    for (i = 0; i < size; i++) {
        checksum ^= *data++;
    }
    return checksum;
}

/* --- 0x801A471C: clear a card transfer's counters --- */

/*
 * memory_card_clear_transfer_counters: clear a card transfer's counters.
 *
 * Game: zeroes the bytes-moved and total words of a transfer record (card_channel_records, 0x50 bytes
 *   each).
 * In: index.
 * Out: none.
 * Side effects: writes +0x0C and +0x10.
 * Confirmed: read from the code and the decompiled source; not
 *   traced in a run
 */
void memory_card_clear_transfer_counters(int index) {
    MemoryCardClearTransferCountersRecord *record = &((MemoryCardClearTransferCountersRecord *)&card_channel_records)[index];

    record->field_C = 0;
    record->field_10 = 0;
}

/* --- 0x801A473C: save-menu teardown --- */

/* Save-menu teardown: frees both memory-card work areas (without
 * unmounting) and releases the two resident files loaded by save_menu_load_resident_files.
 */
void save_menu_teardown(void) {
    void **slot = &(*(SaveMenuTeardownResourceSlots *)&card_work_areas).slot0;
    s32 i;

    for (i = 0; i < 2; i++, slot++) {
        if (*slot != 0) {
            arena_free_list0_clone(*slot);
            *slot = 0;
        }
    }

    if (memory_card_banner_tpl != 0) {
        tpl_release_palette(&memory_card_banner_tpl);
        memory_card_banner_tpl = 0;
    }

    if (memory_card_icon_tpl != 0) {
        tpl_release_palette(&memory_card_icon_tpl);
        memory_card_icon_tpl = 0;
    }
}

/* --- 0x801A47D8: load the save menu's resident files --- */

static inline void load_resident(void **slot, const char *name)
{
    void (*callback)(int) = save_menu_release_resident_callback;
    Loader *loader;
    u32 size;
    int status;

    if (display_cache_initialized != 0) {
        *slot = fn_80252FF0(tpl_file_cache, name);
    }
    if (*slot == 0) {
        disc_change_to_saved_directory();
        loader = file_open_forward(name);
        size = loader->size_54;
        *slot = heap_allocate_zeroed(heap_current_index, (size + 0x1F) & ~0x1F);
        do {
            status = file_load_into_buffer_waiting(loader, *slot, size);
        } while (status <= 0);
        stepped_loader_release_forward(loader);
        save_menu_relocate_tpl(*slot);
        if (display_cache_initialized != 0) {
            fn_80252EB8(tpl_file_cache, name, *slot, callback);
            fn_80252FF0(tpl_file_cache, name);
        }
    }
}

void save_menu_load_resident_files(void *menu)
{
    (*(SaveMenuTeardownResourceSlots *)&card_work_areas).slot0 = 0;
    (*(ChannelFlags *)&card_mounted).slot0 = 0;
    (*(SaveMenuTeardownResourceSlots *)&card_work_areas).slot1 = 0;
    (*(ChannelFlags *)&card_mounted).slot1 = 0;

    load_resident(&memory_card_banner_tpl, memory_card_banner_path);
    load_resident(&memory_card_icon_tpl, memory_card_icon_path);
}

/* --- 0x801A49B8: DS-cache release callback for the resident save-menu files --- */

/*
 * Departure from the decomp: the block is a pointer. Retail takes it as an int,
 * which loses the upper half on a 64-bit host.
 * Port rule: preserve retail ABI and data assumptions.
 *
 * Frees the block to the heap whose index is heap_current_index.
 */

void save_menu_release_resident_callback(void *block)
{
    heap_free(heap_current_index, block);
}

/* --- 0x801A49E0: relocate a loaded TPL texture file: the memory card's banner and icon, save_menu_load_resident_files --- */

/*
 * Departure from the decomp: the file keeps its retail layout and its
 * pixel and palette bytes stay in disc order, since the save writer only copies them
 * into the card file (memory_card_write_save), where retail writes the same bytes. The decomp
 * turned each 32-bit offset into a pointer stored back into the same 32-bit word, which
 * cuts a host pointer, and read the header's big-endian words in host order. Here the
 * words it relocates are read big-endian and become guest addresses in host order: the
 * header's count and image table, each table entry's image and palette records, and
 * each record's data word (+0x08).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 (guest addresses) and Decision 0016 (memory card saves).
 *
 * Reports a file whose magic is not 0x0020AF30 (boot_report_fatal_error) and relocates it anyway.
 * The table is relocated on every call; a record's data only once, marked by its flag
 * byte (+0x23 for an image, +0x02 for a palette).
 */

static u32 big_endian(const void *word) {
    const u8 *bytes = word;
    return (u32)bytes[0] << 24 | (u32)bytes[1] << 16 | (u32)bytes[2] << 8 | bytes[3];
}

/* Relocates a record's data word once; `flag` marks it done. */
static void relocate_data(u8 *file, u8 *object, u8 *flag) {
    if (*flag == 0) {
        *(GuestPtr *)(object + 0x08) = GUEST(file + big_endian(object + 0x08));
        *flag = 1;
    }
}

void save_menu_relocate_tpl(SaveMenuRelocateTplFile *texture_palette) {
    u8 *file = (u8 *)texture_palette;
    SaveMenuRelocateTplRecord *records;
    u16 i;

    texture_palette->version = big_endian(&texture_palette->version);
    texture_palette->count = big_endian(&texture_palette->count);
    /* bad version is only reported; relocation continues */
    if (texture_palette->version != 0x20AF30) {
        boot_report_fatal_error(save_menu_source_name, 353, save_menu_tpl_message);
    }

    texture_palette->records = GUEST(file + big_endian(&texture_palette->records));
    records = HOST(texture_palette->records);
    for (i = 0; i < texture_palette->count; i++) {
        u32 offset;

        offset = big_endian(&records[i].texture);
        if (offset != 0) {
            u8 *object = file + offset;
            records[i].texture = GUEST(object);
            relocate_data(file, object, object + 0x23);
        }

        offset = big_endian(&records[i].palette);
        if (offset != 0) {
            u8 *object = file + offset;
            records[i].palette = GUEST(object);
            relocate_data(file, object, object + 0x02);
        }
    }
}

/* --- 0x801A4AF4: create the save display's backdrop task --- */

/*
 * save_display_backdrop_create: create the save display's backdrop task.
 *
 * Game: opens the backdrop behind the save and load screens.
 * In: parent.
 * Out: the new task.
 * Side effects: creates save_display_backdrop_task at the head of the parent's children with a
 *   6-byte record.
 * Confirmed: read from the code and the decompiled source; not
 *   traced in a run
 */
SkiesTask *save_display_backdrop_create(void *parent) {
    SkiesTask *object = task_create_at_head(parent, save_display_backdrop_task);

    TASK_SLOT0(object) = arena_allocate_counted_flagged_list0(1, 6);
    return object;
}
