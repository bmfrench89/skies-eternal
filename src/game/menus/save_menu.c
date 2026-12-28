/*
 * save_menu: the card (save) menu's task and its handlers.
 */

#include "card_menu.h"
#include "resource_root.h"
#include "widescreen_pin.h" /* skies: --widescreen edge pins */
#include "panel_record.h"
#include "pad_record.h"
#include "save_menu_global.h"

typedef unsigned char u8;

typedef unsigned int u32;
typedef signed int s32;
typedef float f32;
typedef unsigned short u16;
typedef signed short s16;
struct CardMenuAnyDisplayAnimatingOwner;

typedef struct CardMenuTaskObject {
    u8 pad_00[0x19];
    u8 state_19;
} CardMenuTaskObject;

typedef void (*CardMenuTaskHandler)(CardMenuTaskObject *object);

typedef struct CardMenuStateCloseData {
    u8 field_00;
    u8 field_01;
    u8 pad_02[8];
    u8 field_0A;
} CardMenuStateCloseData;

typedef struct CardMenuStateCloseObject {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 pad_19[0x0B];
    CardMenuStateCloseData *data_24;
} CardMenuStateCloseObject;

typedef struct CardMenuStateCloseGlobal {
    u8 pad_00[0x84];
    u32 flags_84;
} CardMenuStateCloseGlobal;

typedef struct CardMenuStateFadeOutObject {
    u8 padding_00[0x19];
    u8 state_19;
} CardMenuStateFadeOutObject;

typedef struct CardMenuStateWaitDisplaysState {
    u8 pad0[0x19];
    u8 state;
} CardMenuStateWaitDisplaysState;

typedef struct CardMenuStartDisplayMovesDisplayLoopState {
    int index;
} CardMenuStartDisplayMovesDisplayLoopState;

typedef struct CardMenuWaitAOrBObject {
    u8 pad_00[0x19];
    u8 state;
} CardMenuWaitAOrBObject;

typedef struct CardMenuStateFormattingChild {
    unsigned char pad_00[0x04];
    u8 index_04;
} CardMenuStateFormattingChild;

typedef struct CardMenuStateFormattingRecord {
    unsigned char pad_00[0x19];
    u8 state_19;
    unsigned char pad_1a[0x0a];
    CardMenuStateFormattingChild *child_24;
} CardMenuStateFormattingRecord;

typedef struct CardMenuTimedMessageInterpolator {
    u8 pad_00[0x28];
    void *value_28;
} CardMenuTimedMessageInterpolator;

typedef struct CardMenuReturnFromSlotListObject {
    u8 pad_00[0x19];
    u8 state_19;
    u8 pad_1A[0x0A];
    CardMenu *payload_24;
} CardMenuReturnFromSlotListObject;

typedef struct CardMenuWaitReadAndRestoreResource {
    void *inner;
} CardMenuWaitReadAndRestoreResource;

typedef struct ChildState {
    u8 pad_00;
    u8 mode;
} ChildState;

typedef struct Actor {
    u8 pad_00[0x19];
    u8 state;
    u8 pad_1A[0xA];
    ChildState *child;
} Actor;

typedef struct CardMenuConfirmSaveOrLoadTarget {
    u8 pad_00[0x54];
    u16 field_54;
} CardMenuConfirmSaveOrLoadTarget;

typedef struct CardMenuConfirmSaveOrLoadObject {
    u8 pad_00[0x19];
    u8 state_19;
    u8 pad_1A[0x0A];
    CardMenu *payload_24;
    void *field_28;
} CardMenuConfirmSaveOrLoadObject;

typedef struct CardMenuOpenQuestionActor {
    u8 pad_00[0x19];
    u8 state;
    u8 pad_1A[0xA];
    CardMenu *child;
} CardMenuOpenQuestionActor;

typedef struct CardMenuProbeWhenSettledPayload {
    u8 pad_00[4];
    u8 mode_04;
    u8 pad_05[4];
    u8 state_09;
    u8 pad_0A[0x0E];
    f32 value_18;
    u8 pad_1C[0x1F4];
    GuestPtr interpolator_210;
    u8 pad_214[0x48];
    int slot_25C[16];
} CardMenuProbeWhenSettledPayload;

typedef struct CardMenuProbeWhenSettledObject {
    u8 pad_00[0x19];
    u8 state_19;
    u8 pad_1A[0x0A];
    CardMenuProbeWhenSettledPayload *payload_24;
} CardMenuProbeWhenSettledObject;

typedef struct TableEntry {
    u8 resource;
    u8 pad_01[2];
    u8 value;
    u8 pad_04[2];
} TableEntry;

typedef struct SelectionRecord {
    u8 pad_00;
    u8 selection_mode;
    u8 pad_02[2];
    u8 current_mode;
    u8 pad_05[2];
    u8 selected;
    u8 action;
    u8 state;
    u8 pad_0A[0x16];
    int kind;
    u8 pad_24[8];
} SelectionRecord;

typedef struct SavedSelection {
    u16 first;
    u8 values[6];
    u8 pad_08[4];
} SavedSelection;

typedef struct Payload {
    SelectionRecord record;
    u8 pad_02C[0x1B4];
    int selection_resource;
    u8 pad_1E4[6];
    SavedSelection saved;
    u8 pad_1F6[0x16];
    GuestPtr resources[20];
    int slots[16];
} Payload;

typedef struct OwnerData {
    u8 pad_0000[0x31EC];
    int selection_resource;
} OwnerData;

typedef struct Object {
    u8 pad_00[0x19];
    u8 state;
    u8 pad_1A[0x0A];
    Payload *payload;
    OwnerData *owner;
} Object;

typedef struct CardMenuActOnScanState {
    u8 pad_00[1];
    u8 state_01;
    u8 pad_02[2];
    u8 mode_04;
    u8 pad_05[4];
    u8 state_09;
    u8 pad_0A[0x0A];
    int field_14;
    u8 pad_18[0x1F8];
    GuestPtr interpolator_210;
    u8 pad_214[0x3C];
    int field_250;
    u8 pad_254[8];
    int slot_25C[4];
    u8 field_26C;
} CardMenuActOnScanState;

typedef struct CardMenuActOnScanObject {
    u8 pad_00[0x19];
    u8 state_19;
    u8 pad_1A[0x0A];
    CardMenuActOnScanState *state;
} CardMenuActOnScanObject;

typedef struct CardMenuProbeThenScanPayload {
    u8 pad_00[4];
    u8 mode_04;
    u8 state_05;
    u8 state_06;
    u8 state_07;
    u8 pad_08;
    u8 state_09;
    u8 pad_0A[0x0E];
    f32 value_18;
    u8 pad_1C[0x1F4];
    GuestPtr interpolator_210;
    u8 pad_214[0x38];
    GuestPtr field_24C;
    u8 pad_250[0x0C];
    int slot_25C[16];
} CardMenuProbeThenScanPayload;

typedef struct CardMenuProbeThenScanObject {
    u8 pad_00[0x19];
    u8 state_19;
    u8 pad_1A[0x0A];
    CardMenuProbeThenScanPayload *payload_24;
} CardMenuProbeThenScanObject;

typedef struct SaveMenuCardProbePayload {
    u8 pad_00[4];
    u8 mode_04;
    u8 pad_05[4];
    u8 state_09;
    u8 pad_0A[0x0E];
    f32 value_18;
    f32 value_1C;
    u8 pad_20[0x1F0];
    GuestPtr interpolator_210;
    u8 pad_214[8];
    GuestPtr interpolator_21C;
    u8 pad_220[0x3C];
    int slot_25C[16];
} SaveMenuCardProbePayload;

typedef struct SaveMenuCardProbeObject {
    u8 pad_00[0x19];
    u8 state_19;
    u8 pad_1A[0x0A];
    SaveMenuCardProbePayload *payload_24;
} SaveMenuCardProbeObject;

typedef struct CardMenuChooseChannelInner {
    u8 mode;
    u8 type;
    u8 state;
    u8 previous_state;
    u8 cursor;
    u8 pad_05[0x13];
    f32 value_18;
    u8 pad_1C[0x1FC];
    GuestPtr left_218;
    GuestPtr right_21C;
    u8 pad_220[0x3C];
    s32 resource_a;
    s32 resource_b;
} CardMenuChooseChannelInner;

typedef struct CardMenuChooseChannelObject {
    u8 pad_00[0x19];
    u8 state_19;
    u8 pad_1A[0x0A];
    CardMenuChooseChannelInner *inner_24;
} CardMenuChooseChannelObject;

typedef struct CardMenuStateProbeCardsInner {
    u8 mode;
    u8 type;
    u8 state;
    u8 previous_state;
    u8 pad_04[0x258];
    s32 resource_a;
    s32 resource_b;
} CardMenuStateProbeCardsInner;

typedef struct CardMenuStateProbeCardsObject {
    u8 pad_00[0x19];
    u8 state_19;
    u8 pad_1A[0x0A];
    CardMenuStateProbeCardsInner *inner_24;
} CardMenuStateProbeCardsObject;

typedef struct CardMenuBuildChannelScreenRecord {
    u8 pad_00[0x04];
    f32 field_04;
    f32 field_08;
    f32 field_0c;
    f32 field_10;
    f32 field_14;
    f32 field_18;
    u8 pad_1c[0x26];
    u16 field_42;
    u8 pad_44[0x04];
    u16 field_48;
} CardMenuBuildChannelScreenRecord;

typedef struct CardMenuBuildChannelScreenInner {
    u8 mode;
    u8 type;
    u8 state;
    u8 previous_state;
    u8 command;
    u8 pad_05[0x207];
    GuestPtr resource_20c;
    GuestPtr resource_210;
    GuestPtr resource_214;
    GuestPtr resource_218;
    GuestPtr resource_21c;
    u8 pad_220[0x3c];
    s32 resource_a;
    s32 resource_b;
} CardMenuBuildChannelScreenInner;

typedef struct CardMenuBuildChannelScreenObject {
    u8 pad_00[0x19];
    u8 state_19;
    u8 pad_1a[0x0a];
    CardMenuBuildChannelScreenInner *inner_24;
} CardMenuBuildChannelScreenObject;

typedef struct CardMenuStateLoadResourcesInner {
    u8 command;
    u8 mode;
    u8 pad_02[0x0E];
    u16 value_10;
    u8 pad_12[0x1F6];
    GuestPtr resource_208;
} CardMenuStateLoadResourcesInner;

typedef struct CardMenuStateLoadResourcesObject {
    u8 pad_00[0x19];
    u8 state_19;
    u8 pad_1A[0x0A];
    CardMenuStateLoadResourcesInner *inner_24;
    void *resource_28;
} CardMenuStateLoadResourcesObject;

typedef struct Record {
    f32 origin;
    f32 x;
    f32 y;
} Record;

typedef struct Resource {
    u8 pad_00[0x30];
    Record *record;
} Resource;

typedef struct Slot {
    int status;
    u8 pad_04[0x28];
} Slot;

typedef struct State {
    u8 command;
    u8 mode;
    u8 state;
    u8 previous;
    u8 pending;
    u8 selection;
    u8 first;
    u8 absolute;
    u8 pad_08[0x18];
    Slot slots[7];
    u8 pad_154[0xD4];
    GuestPtr resources[7]; /* Resource, displays 7..13 */
} State;

typedef struct Task {
    u8 pad_00[0x19];
    u8 mode;
    u8 pad_1A[0xA];
    State *state;
} Task;

typedef struct CardMenuShowSlotRowsValue {
    u8 pad_00[0x08];
    f32 x_08;
    u8 pad_0C[0x04];
    f32 y_10;
} CardMenuShowSlotRowsValue;

typedef struct CardMenuShowSlotRowsPart {
    u8 pad_00[0x30];
    CardMenuShowSlotRowsValue *value_28;
} CardMenuShowSlotRowsPart;

typedef struct CardMenuShowSlotRowsPayload {
    u8 pad_00[0x06];
    u8 count_06; /* the first visible slot (card_menu.h list_first_06) */
    u8 selected_07;
    u8 pad_08[0x204];
    GuestPtr parts_20C[20]; /* CardMenuShowSlotRowsPart, the display tasks (retail's view: 20 words) */
} CardMenuShowSlotRowsPayload;

typedef struct CardMenuShowSlotRowsObject {
    u8 pad_00[0x24];
    CardMenuShowSlotRowsPayload *payload_24;
} CardMenuShowSlotRowsObject;

typedef struct DateStamp {
    u16 year;
    u8 month, day, hours, minutes, seconds, day_of_week, reserved;
} DateStamp;

typedef struct CardMenuDrawModeSpritesInner {
    u8 pad_00[6];
    u8 mode;
    u8 pad_07[0x11];
    f32 field_18;
} CardMenuDrawModeSpritesInner;

typedef struct CardMenuDrawModeSpritesEvent {
    void *resource;
    void *owner;
    u32 extra;
    f32 field_0C;
    f32 field_10;
    f32 field_14;
    f32 field_18;
    f32 field_1C;
    f32 field_20;
    f32 field_24;
    u16 field_28;
    u16 field_2A;
} CardMenuDrawModeSpritesEvent;

_Static_assert(__builtin_offsetof(CardMenuReturnFromSlotListObject, state_19) == __builtin_offsetof(SkiesTask, state),
               "the task state is host +0x19");
_Static_assert(__builtin_offsetof(CardMenuReturnFromSlotListObject, payload_24) == __builtin_offsetof(SkiesTask, slots),
               "the payload is task slot 0, host +0x28");
_Static_assert(__builtin_offsetof(CardMenuConfirmSaveOrLoadObject, state_19) == __builtin_offsetof(SkiesTask, state),
               "the task state is host +0x19");
_Static_assert(__builtin_offsetof(CardMenuConfirmSaveOrLoadObject, payload_24) == __builtin_offsetof(SkiesTask, slots),
               "the card_menu_confirm_save_or_load_payload is task slot 0, host +0x28");
_Static_assert(__builtin_offsetof(CardMenuConfirmSaveOrLoadObject, field_28) == __builtin_offsetof(SkiesTask, slots) + 8,
               "the image is task slot 1, host +0x30");
_Static_assert(__builtin_offsetof(CardMenuOpenQuestionActor, state) == __builtin_offsetof(SkiesTask, state),
               "the task state is host +0x19");
_Static_assert(__builtin_offsetof(CardMenuOpenQuestionActor, child) == __builtin_offsetof(SkiesTask, slots),
               "the payload is task slot 0, host +0x28");
_Static_assert(__builtin_offsetof(CardMenuProbeWhenSettledPayload, value_18) == 0x18, "the window scale is retail +0x18");
_Static_assert(__builtin_offsetof(CardMenuProbeWhenSettledPayload, interpolator_210) == 0x210, "display 1 is retail +0x210");
_Static_assert(__builtin_offsetof(CardMenuProbeWhenSettledPayload, slot_25C) == 0x25C, "the channel results are retail +0x25C");
_Static_assert(__builtin_offsetof(CardMenuProbeWhenSettledObject, payload_24) == __builtin_offsetof(SkiesTask, slots), "the payload is task slot 0");
_Static_assert(sizeof(SelectionRecord) == 0x2C, "a slot record is 0x2C bytes");
_Static_assert(__builtin_offsetof(SelectionRecord, kind) == 0x20, "a slot record's kind is +0x20");
_Static_assert(sizeof(SavedSelection) == 0x0C, "save_header_selection is 0x0C bytes");
_Static_assert(__builtin_offsetof(Payload, selection_resource) == 0x1E0, "the play time is retail +0x1E0");
_Static_assert(__builtin_offsetof(Payload, saved) == 0x1EA, "the saved selection is retail +0x1EA");
_Static_assert(__builtin_offsetof(Payload, resources) == 0x20C, "the task words start at retail +0x20C");
_Static_assert(__builtin_offsetof(Payload, slots) == 0x25C, "the channel results are retail +0x25C");
_Static_assert(__builtin_offsetof(Object, payload) == __builtin_offsetof(SkiesTask, slots), "the payload is task slot 0");
_Static_assert(__builtin_offsetof(Object, owner) == __builtin_offsetof(SkiesTask, slots) + 8, "the save image is task slot 1");
_Static_assert(__builtin_offsetof(CardMenuActOnScanState, field_14) == 0x14, "the slot count is retail +0x14");
_Static_assert(__builtin_offsetof(CardMenuActOnScanState, interpolator_210) == 0x210, "display 1 is retail +0x210");
_Static_assert(__builtin_offsetof(CardMenuActOnScanState, field_250) == 0x250, "the scan flag is retail +0x250");
_Static_assert(__builtin_offsetof(CardMenuActOnScanState, slot_25C) == 0x25C, "the channel results are retail +0x25C");
_Static_assert(__builtin_offsetof(CardMenuActOnScanState, field_26C) == 0x26C, "the byte is retail +0x26C");
_Static_assert(__builtin_offsetof(CardMenuActOnScanObject, state) == __builtin_offsetof(SkiesTask, slots), "the payload is task slot 0");
_Static_assert(__builtin_offsetof(CardMenuProbeThenScanPayload, value_18) == 0x18, "the window scale is retail +0x18");
_Static_assert(__builtin_offsetof(CardMenuProbeThenScanPayload, interpolator_210) == 0x210, "display 1 is retail +0x210");
_Static_assert(__builtin_offsetof(CardMenuProbeThenScanPayload, field_24C) == 0x24C, "the scan task is retail +0x24C");
_Static_assert(__builtin_offsetof(CardMenuProbeThenScanPayload, slot_25C) == 0x25C, "the channel results are retail +0x25C");
_Static_assert(__builtin_offsetof(CardMenuProbeThenScanObject, payload_24) == __builtin_offsetof(SkiesTask, slots), "the payload is task slot 0");
_Static_assert(__builtin_offsetof(SaveMenuCardProbePayload, value_1C) == 0x1C, "the progress is retail +0x1C");
_Static_assert(__builtin_offsetof(SaveMenuCardProbePayload, interpolator_210) == 0x210, "display 1 is retail +0x210");
_Static_assert(__builtin_offsetof(SaveMenuCardProbePayload, interpolator_21C) == 0x21C, "display 4 is retail +0x21C");
_Static_assert(__builtin_offsetof(SaveMenuCardProbePayload, slot_25C) == 0x25C, "the channel results are retail +0x25C");
_Static_assert(__builtin_offsetof(SaveMenuCardProbeObject, payload_24) == __builtin_offsetof(SkiesTask, slots), "the payload is task slot 0");
_Static_assert(__builtin_offsetof(CardMenuChooseChannelInner, value_18) == 0x18, "the window scale is retail +0x18");
_Static_assert(__builtin_offsetof(CardMenuChooseChannelInner, left_218) == 0x218, "display 3 is retail +0x218");
_Static_assert(__builtin_offsetof(CardMenuChooseChannelInner, right_21C) == 0x21C, "display 4 is retail +0x21C");
_Static_assert(__builtin_offsetof(CardMenuChooseChannelInner, resource_a) == 0x25C, "channel 0's result is retail +0x25C");
_Static_assert(__builtin_offsetof(CardMenuChooseChannelInner, resource_b) == 0x260, "channel 1's result is retail +0x260");
_Static_assert(__builtin_offsetof(CardMenuChooseChannelObject, inner_24) == __builtin_offsetof(SkiesTask, slots), "the payload is task slot 0");
_Static_assert(__builtin_offsetof(CardMenuBuildChannelScreenInner, resource_20c) == 0x20C, "display 0 is retail +0x20C");
_Static_assert(__builtin_offsetof(CardMenuBuildChannelScreenInner, resource_21c) == 0x21C, "display 4 is retail +0x21C");
_Static_assert(__builtin_offsetof(CardMenuBuildChannelScreenInner, resource_a) == 0x25C, "channel 0's result is retail +0x25C");
_Static_assert(__builtin_offsetof(CardMenuBuildChannelScreenInner, resource_b) == 0x260, "channel 1's result is retail +0x260");
_Static_assert(__builtin_offsetof(CardMenuBuildChannelScreenObject, inner_24) == __builtin_offsetof(SkiesTask, slots), "the payload is task slot 0");
_Static_assert(__builtin_offsetof(CardMenuStateLoadResourcesInner, resource_208) == __builtin_offsetof(CardMenu, backdrop_208),
               "the backdrop task is retail +0x208 (card_menu.h)");
_Static_assert(__builtin_offsetof(CardMenuStateLoadResourcesObject, inner_24) == __builtin_offsetof(SkiesTask, slots[0]),
               "the payload is task slot 0 (task.h)");
_Static_assert(__builtin_offsetof(Resource, record) == __builtin_offsetof(SkiesTask, slots[1]),
               "a row's panel record is its task's slot 1 (task.h)");
_Static_assert(__builtin_offsetof(State, slots) == __builtin_offsetof(CardMenu, slots_20),
               "the slot records are retail +0x20 (card_menu.h)");
_Static_assert(__builtin_offsetof(State, resources) == __builtin_offsetof(CardMenu, displays_20C[7]),
               "the rows are displays 7..13, retail +0x228 (card_menu.h)");
_Static_assert(__builtin_offsetof(Task, state) == __builtin_offsetof(SkiesTask, slots[0]),
               "the payload is task slot 0 (task.h)");
_Static_assert(__builtin_offsetof(CardMenuShowSlotRowsPart, value_28) == __builtin_offsetof(SkiesTask, slots[1]),
               "a row's panel record is its task's slot 1 (task.h)");
_Static_assert(__builtin_offsetof(CardMenuShowSlotRowsPayload, parts_20C) == __builtin_offsetof(CardMenu, displays_20C),
               "display k is retail +0x20C + 4k (card_menu.h)");
_Static_assert(__builtin_offsetof(CardMenuShowSlotRowsObject, payload_24) == __builtin_offsetof(SkiesTask, slots[0]),
               "the payload is task slot 0 (task.h)");
_Static_assert(__builtin_offsetof(CardMenuDrawModeSpritesEvent, field_0C) == 0x14, "the event's floats follow a 32-bit colour source (menu_sprites_draw_list_scaled_rotated)");

extern const f32 card_menu_slot_row_positions[];
extern const u8 card_menu_slot_row_moves[][6];
extern CardMenuTaskHandler card_menu_states[];
extern char save_file_name[];
extern SavedSelection save_header_selection;
extern SaveMenuGlobal card_channel_records;
extern CardMenuStateCloseGlobal event_flag_bits;
extern u32 card_menu_result;
extern s32 screen_fading;
extern void *default_texture_list;
extern s32 card_write_in_progress;
extern int reset_in_progress;
extern s32 lbl_803475E0;

extern void date_stamp_now(SavedSelection *selection);
extern int date_stamp_compare(DateStamp *, DateStamp *);
extern s32 memory_card_format_step(int index, s32 *result);
extern void memory_card_reset_format_state(void);
extern int memory_card_probe_status(int mode);
extern void save_object_set_progress(CardMenuReturnFromSlotListObject *object, u32 numerator, u32 denominator);
extern void *memory_card_create_scan_task(CardMenuProbeThenScanObject *object);
extern void save_file_name_for_index(u16 index, char *path);
/* --save-files (src/features/saves/save_files.c, decision 0032): no card question, and
 * L and R turn the save list's pages. */
extern int skies_save_files;
extern unsigned int skies_save_files_number(unsigned int slot);
extern int skies_new_game_plus_refuses(int slot); /* --new-game-plus (docs/new-game-plus.md) */
extern void skies_save_files_menu_opened(void);
extern void skies_event_save_menu(int location); /* skies: --trace-events (src/devtools/events.c) */
extern void card_menu_note(SkiesTask *task); /* skies: the menu the pilot reads (card_access.c) */
extern int skies_save_files_list_shown(void);
extern void skies_save_files_set_list_shown(void);
extern int skies_save_files_flip(void);
extern void memory_card_scan_slot(SkiesTask *task);
extern void skies_card_menu_trace_state(int state);
extern s32 memory_card_private_state(int mode, CardMenuReturnFromSlotListObject *object);
extern int memory_card_write_save(CardMenuTaskObject *object, s32 *result);
extern void memory_card_clear_save_phase(CardMenuReturnFromSlotListObject *object);
extern int memory_card_start_read(CardMenuReturnFromSlotListObject *object);
extern void memory_card_free_descriptor_buffer(void *resource);
extern void *save_buffer_prepare_write(void *object, int index, char *path);
extern void save_restore_game_from_image(void *data);
extern s32 save_checksum_words(const void *data, u32 size);
extern void memory_card_clear_transfer_counters(int index);
extern void save_menu_teardown(CardMenuStateCloseObject *object);
extern void save_menu_load_resident_files(CardMenuStateLoadResourcesInner *inner);
extern void *save_display_backdrop_create(CardMenuStateLoadResourcesObject *object);
extern void save_display_fade_create(CardMenuWaitAOrBObject *object, int mode);
extern SkiesTask *save_display_create_task(CardMenuBuildChannelScreenObject *owner);
extern SkiesTask *save_display_create_sibling_task(CardMenuBuildChannelScreenObject *owner);
extern CardMenuShowSlotRowsPart *save_display_slot_row_create(CardMenuShowSlotRowsObject *object, int kind);
extern void *save_display_create_titled_box_task(CardMenuTaskObject *owner, u16 selector);
extern SkiesTask *save_display_create_choice_box_task(CardMenuBuildChannelScreenObject *owner, u16 selector);
extern SkiesTask *save_display_create_three_item_task(CardMenuBuildChannelScreenObject *owner, u16 selector);
extern void card_menu_set_help_text(void *object, int index);
extern void card_menu_finish_animations(CardMenuStateWaitDisplaysState*);
extern int card_menu_any_display_animating(struct CardMenuAnyDisplayAnimatingOwner *owner);
extern void card_menu_close_displays(CardMenuTaskObject *object);
extern void card_menu_close_display(Actor *actor, int slot);
extern void save_display_draw_blinking_cursor(void *resource);
extern void card_menu_free_location_file(CardMenuStateCloseObject *object);
extern void card_menu_load_location_file(CardMenuStateLoadResourcesObject *object);
extern void card_menu_build_save_image(CardMenuStateLoadResourcesObject *object);
extern void save_menu_release_shared_resources(void);
extern void save_menu_load_shared_resources(void);
extern s32 memory_card_map_status(s32 value);
extern u8 save_menu_help_message_index(int mode, int resource);
extern int menu_sound_play(int value);
extern void menu_input_repeat_reset(void);
extern int menu_input_fires(int group, int value);
extern void panel_record_finish_animation(PanelRecord *record);
extern void panel_record_set_animation_state(PanelRecord *record, u16 state, u16 delay);
extern void panel_record_start_two_axis(PanelRecord *record, u16 duration, u16 sound, f32 target_x, f32 target_y);
extern int panel_record_start_if_target_changed(PanelRecord *record, u16 duration, u16 sound, f32 target);
extern void panel_record_start_transition(PanelRecord *record, u16 duration, u16 sound, f32 target);
extern void panel_record_start_y_move(PanelRecord *record, int duration, int sound, f32 target);
extern void menu_sprites_draw_list_scaled_rotated(CardMenuDrawModeSpritesEvent *event);
extern void menu_restore_field_view(void);
extern void menu_save_field_view(void);
extern void fade_start_from_black(f32 value);
extern void fade_start_to_black(f32 value);
extern void fade_set_black_now(void);
extern void fade_restart_with_idle_dimmer(void);
extern void *sprite_file_find_group(void *table, u32 index);
extern void words_copy_block(void *source, void *destination, s32 size);
extern CardMenu *arena_allocate_counted_flagged_list0(s32 count, s32 size);
extern SkiesTask *task_create_after_parent(SkiesTask *parent, void (*callback)(SkiesTask *task));
extern void capture_release_texture(CardMenuStateCloseData *data);
extern void capture_find_or_setup_texture(s32 value);
extern int play_time_read(void);

void card_menu_task(CardMenuTaskObject *object);
void card_menu_state_close(CardMenuStateCloseObject *object);
void card_menu_drop_backdrop_and_close(CardMenuTaskObject *object);
void card_menu_state_fade_out(CardMenuStateFadeOutObject *object);
void card_menu_state_wait_displays(CardMenuStateWaitDisplaysState* state);
void card_menu_start_display_moves(CardMenuTaskObject *object);
void card_menu_wait_a_or_b(CardMenuWaitAOrBObject *object);
void card_menu_state_formatting(CardMenuStateFormattingRecord *self);
void card_menu_format_question(CardMenuTaskObject *actor);
void card_menu_open_question_handler(CardMenuTaskObject *actor);
void card_menu_slot_list(CardMenuTaskObject *object);
void card_menu_state_settle_then_choose(CardMenuTaskObject *self);
void card_menu_timed_message(CardMenuTaskObject *object);
void card_menu_wait_save_written(CardMenuTaskObject *object);
void card_menu_return_from_slot_list(CardMenuReturnFromSlotListObject *object);
void card_menu_wait_read_and_restore(CardMenuReturnFromSlotListObject *object);
void card_menu_start_load_or_write(CardMenuReturnFromSlotListObject *object);
void card_menu_state_close_lists_then_choose(Actor *actor);
void card_menu_confirm_save_or_load(CardMenuConfirmSaveOrLoadObject *object);
void card_menu_open_question(CardMenuOpenQuestionActor *actor);
void card_menu_close_question(CardMenuOpenQuestionActor *actor);
void card_menu_move_displays_by_channel(CardMenuOpenQuestionActor *actor);
void card_menu_wait_message_until_a(CardMenuReturnFromSlotListObject *object);
void card_menu_probe_when_settled(CardMenuProbeWhenSettledObject *object);
void card_menu_probe_then_slot_choice(Object *object);
void card_menu_probe_until_settled(CardMenuProbeWhenSettledObject *object);
void card_menu_act_on_scan(CardMenuActOnScanObject *object);
void card_menu_probe_then_scan(CardMenuProbeThenScanObject *object);
void save_menu_card_probe(SaveMenuCardProbeObject *object);
void card_menu_choose_channel(CardMenuChooseChannelObject *object);
void card_menu_state_probe_cards(CardMenuStateProbeCardsObject *object);
void card_menu_build_channel_screen(CardMenuBuildChannelScreenObject *object);
void card_menu_state_load_resources(CardMenuStateLoadResourcesObject *object);
void save_menu_state0(void *object);
void card_menu_move_slot_cursor(Task *task, int mode_wide);
void card_menu_show_slot_rows(CardMenuShowSlotRowsObject *object, int mode_wide);
void card_menu_file_list_entry(SkiesTask *task);
void card_menu_draw_mode_sprites(SkiesTask *object);
void card_menu_highlight_slot_buttons(SkiesTask *object);
SkiesTask *card_menu_open_to_save(SkiesTask *parent, int value_10_wide);
SkiesTask *card_menu_open_to_load(SkiesTask *owner, s32 value);

/* --- 0x8019E248: run the card menu --- */

/*
 * card_menu_task: run the card menu.
 *
 * Game: the task of the save and load menu: runs the handler of its current state from
 *   card_menu_states (33 handlers, mapped in docs/saves.md). The menu-wide close flag
 *   reset_in_progress forces state 0x1F (close). SKIES_CARD_MENU_TRACE=1 logs each state change
 *   (skies_card_menu_trace_state, src/features/saves/save_files.c).
 * In: object (the card menu task).
 * Out: none.
 * Side effects: whatever the state handler does.
 * Confirmed: traced in runs (2026-11-20, SKIES_CARD_MENU_TRACE): a card-mode save walks
 *   0-1-2-3-4-5-6-7-8-9, 0x0E-0x0F-0x11-0x14-0x15-0x16-8-9, then B 0x0C-0x0D-4, B 0x1C-0x1D-0x1E-0x1F-0x20
 */
void card_menu_task(CardMenuTaskObject *object) {
    if (reset_in_progress != 0) {
        object->state_19 = 0x1F;
    }

    skies_card_menu_trace_state(object->state_19); /* skies: SKIES_CARD_MENU_TRACE */
    card_menu_states[object->state_19](object);
}

/* --- 0x8019E294: card menu state: close --- */

/* These two declarations are the reverse of the definitions
   (`void save_menu_teardown(void)`, `void save_menu_release_shared_resources(void *object)`); harmless,
   since save_menu_release_shared_resources only forwards its argument to menu_resource_root_release, which does
   not use it. */

/*
 * card_menu_state_close: card menu state: close.
 *
 * Game: the menu's last state: tears the menu down and tells the game how it ended. One entry of
 *   the card menu state table card_menu_states.
 * In: self (the card menu task).
 * Out: none.
 * Side effects: runs save_menu_teardown and save_menu_release_shared_resources; sets the result
 *   card_menu_result (1 after saving, 2 after loading or a cancel) and, for a load that succeeded,
 *   clears the top bit of event_flag_bits +0x84; after a save frees the location file and restores
 *   the field view (menu_restore_field_view); sets task flag 0x40.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void card_menu_state_close(CardMenuStateCloseObject *object)
{
    CardMenuStateCloseData *data;

    card_menu_note(0); /* skies: the pilot's save driver */
    save_menu_teardown(object);
    save_menu_release_shared_resources();
    data = object->data_24;
    if (data->field_01 == 1) {
        if (data->field_00 == 0) {
            capture_release_texture(data);
        }
        data = object->data_24;
        if (data->field_0A == 1) {
            card_menu_result = data->field_0A;
            event_flag_bits.flags_84 =
                (event_flag_bits.flags_84 << 1) >> 1;
        } else {
            card_menu_result = 2;
        }
    } else {
        card_menu_free_location_file(object);
        card_menu_result = 1;
        menu_restore_field_view();
    }
    object->flags_18 |= 0x40;
}

/* --- 0x8019E33C: card menu handler that drops the backdrop and closes --- */

/*
 * Departure from the decomp: the menu's payload is task slot 0 at host +0x28 (task.h) and keeps
 * retail layout (card_menu.h), so the backdrop task at retail +0x208 is a guest
 * address, where the decomp's view read an 8-byte host pointer there. It is read with
 * HOST() and cleared to 0.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 (guest addresses), Decision 0009 (task header) and Decision 0016 (card
 * menu payload).
 *
 * While screen_fading is zero it sets the kill flag (0x40 at +0x18) of the backdrop task,
 * if there is one, and clears the menu's reference to it, then releases the sixteen
 * display tasks (card_menu_close_displays) and moves the menu to state 0x20. While screen_fading is
 * nonzero it does nothing.
 */

void card_menu_drop_backdrop_and_close(CardMenuTaskObject *object) {
    if (screen_fading == 0) {
        SkiesTask *resource = (SkiesTask *)HOST(CARD_MENU(object)->backdrop_208);

        if (resource != 0) {
            resource->flags |= 0x40;
            CARD_MENU(object)->backdrop_208 = 0;
        }

        card_menu_close_displays(object);
        object->state_19 = 0x20;
    }
}

/* --- 0x8019E3A8: card menu state: fade out --- */

/*
 * card_menu_state_fade_out: card menu state: fade out.
 *
 * Game: starts the fade to black and moves to the close state. One entry of the card menu state
 *   table card_menu_states.
 * In: self (the card menu task).
 * Out: none.
 * Side effects: fade_start_to_black(lbl_8034B638); state 0x1F.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void card_menu_state_fade_out(CardMenuStateFadeOutObject *object) {
    fade_start_to_black(8.0f);
    object->state_19 = 0x1F;
}

/* --- 0x8019E3E0: card menu state: wait for the windows to settle --- */

/*
 * card_menu_state_wait_displays: card menu state: wait for the windows to settle.
 *
 * Game: waits until no window is animating, or the player presses the 0x200 button to skip, then
 *   moves to state 0x1E. One entry of the card menu state table card_menu_states.
 * In: self (the card menu task).
 * Out: none.
 * Side effects: may finish the animations at once (card_menu_finish_animations); writes the state.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void card_menu_state_wait_displays(CardMenuStateWaitDisplaysState* state) {
    if (card_menu_any_display_animating((struct CardMenuAnyDisplayAnimatingOwner *)state) == 0) {
        state->state = 0x1E;
        return;
    }

    if (pad_record_table[0]->pressed & 0x200) {
        card_menu_finish_animations(state);
        state->state = 0x1E;
    }
}

/* --- 0x8019E448: card menu handler that starts the display moves --- */

/*
 * Departure from the decomp: the menu's payload is task slot 0 at host +0x28 (task.h) and keeps retail
 * layout (card_menu.h), so the display tasks at retail +0x20C + 4k are guest
 * addresses, where the decomp's view read 8-byte host pointers, display k at host
 * +0x210 + 8k (aligned up from +0x20C). Each is read with HOST() and its panel record (its
 * slot 1, retail +0x28, host +0x30) handed to the display helpers (CARD_MENU_DISPLAY_VALUE).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 (guest addresses), Decision 0009 (task header) and Decision 0016 (card
 * menu payload).
 *
 * Once card_menu_any_display_animating reports nothing busy, it moves display 0 (panel_record_start_two_axis, duration 6)
 * and marks it 0x0F/0; for each of the seven rows of card_menu_slot_row_moves whose display (column
 * 0) exists it starts a move (panel_record_start_if_target_changed) and, when that starts, marks it 0x0F with
 * the row's column 3. Displays 2 and 3 get the same with marks 4 and 2, display 4 a
 * move through panel_record_start_transition and mark 0. The menu moves to state 0x1D.
 */

void card_menu_start_display_moves(CardMenuTaskObject *object) {
    if (card_menu_any_display_animating(object) == 0) {
        CardMenu *menu = CARD_MENU(object);
        CardMenuStartDisplayMovesDisplayLoopState display;
        const u8 (*table)[6];

        panel_record_start_two_axis(CARD_MENU_DISPLAY_VALUE(menu, 0), 6, 5,
                    640.0f, 480.0f);
        ((void (*)(void *, u16, s16))panel_record_set_animation_state)(CARD_MENU_DISPLAY_VALUE(menu, 0), 0x0F, 0);

        display.index = 0;
        table = card_menu_slot_row_moves;
        for (; display.index < 7; display.index++) {
            if (menu->displays_20C[table[display.index][0]] != 0 &&
                panel_record_start_if_target_changed(
                    CARD_MENU_DISPLAY_VALUE(menu, table[display.index][0]),
                    6, 5, 676.0f) != 0) {
                ((void (*)(void *, u16, s16))panel_record_set_animation_state)(
                    CARD_MENU_DISPLAY_VALUE(menu, table[display.index][0]),
                    0x0F, table[display.index][3]);
            }
        }

        if (panel_record_start_if_target_changed(CARD_MENU_DISPLAY_VALUE(menu, 2), 6, 5,
                        -340.0f) != 0) {
            ((void (*)(void *, u16, s16))panel_record_set_animation_state)(CARD_MENU_DISPLAY_VALUE(menu, 2), 0x0F, 4);
        }
        if (panel_record_start_if_target_changed(CARD_MENU_DISPLAY_VALUE(menu, 3), 6, 5,
                        -340.0f) != 0) {
            ((void (*)(void *, u16, s16))panel_record_set_animation_state)(CARD_MENU_DISPLAY_VALUE(menu, 3), 0x0F, 2);
        }
        ((void (*)(void *, u16, s16, f32))panel_record_start_transition)(CARD_MENU_DISPLAY_VALUE(menu, 4), 6, -1,
                    -340.0f);
        ((void (*)(void *, u16, s16))panel_record_set_animation_state)(CARD_MENU_DISPLAY_VALUE(menu, 4), 0x0F, 0);
        object->state_19 = 0x1D;
    }
}

/* --- 0x8019E5F0: card menu handler that waits for A or B --- */

/*
 * Departure from the decomp: the menu's payload is task slot 0 at host +0x28 (task.h) and keeps retail layout
 * (card_menu.h), so display 0 at retail +0x20C is a guest address, where the decomp's
 * view read an 8-byte host pointer at +0x210 (aligned up from +0x20C). It is read with
 * HOST() and the task itself handed to save_display_draw_blinking_cursor.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 (guest addresses), Decision 0009 (task header) and Decision 0016 (card
 * menu payload).
 *
 * Every frame it draws the blinking triangle at display 0 (save_display_draw_blinking_cursor); when
 * controller 0 has A or B (0x100 or 0x200) pressed it calls save_display_fade_create(object, 1) and
 * moves the menu to state 12.
 */

void card_menu_wait_a_or_b(CardMenuWaitAOrBObject *object)
{
    save_display_draw_blinking_cursor(CARD_MENU_DISPLAY(CARD_MENU(object), 0));

    if ((pad_record_table[0]->pressed & 0x300) != 0) {
        save_display_fade_create(object, 1);
        object->state = 12;
    }
}

/* --- 0x8019E650: card menu state: formatting --- */

/*
 * card_menu_state_formatting: card menu state: formatting.
 *
 * Game: steps the card format and reports how it ended: a success message (0x17) with the fade
 *   back in, or "no card" (0x18) or the slot's failure message (0x19 + slot). One entry of the
 *   card menu state table card_menu_states.
 * In: self (the card menu task).
 * Out: none.
 * Side effects: steps memory_card_format_step; when it finishes sets the help text, plays sound
 *   0x15 or 3 and moves to state 0x1B.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void card_menu_state_formatting(CardMenuStateFormattingRecord *self) {
    s32 result;
    u8 slot;

    if (memory_card_format_step(self->child_24->index_04, &result) != 0) {
        if (result == 0) {
            save_display_fade_create(self, 1);
            card_menu_set_help_text(self, 0x17);
            menu_sound_play(0x15);
        } else {
            if (result == -3) {
                slot = 0x18;
            } else {
                slot = (u8)(self->child_24->index_04 + 0x19);
            }
            card_menu_set_help_text(self, slot);
            menu_sound_play(3);
        }
        self->state_19 = 0x1b;
    }
}

/* --- 0x8019E6F8: card menu handler for the format yes/no question --- */

/*
 * Departure from the decomp: the menu's payload is task slot 0 at host +0x28 (task.h) and keeps retail
 * layout (card_menu.h), so displays 5 and 6 at retail +0x220/+0x224 are guest
 * addresses, where the decomp's view read 8-byte host pointers at +0x220 and +0x228
 * and the results per channel at +0x264. Each display is read with HOST() and its
 * panel record (its slot 1, retail +0x28)
 * handed to the display helpers (CARD_MENU_DISPLAY_VALUE); the
 * results are read at retail +0x25C (result_25C).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 (guest addresses), Decision 0009 (task header) and Decision 0016 (card
 * menu payload).
 *
 * When memory_card_probe_status reports 1 for the menu's channel (+0x04), it records 1 as that
 * channel's result, closes the yes/no pair (displays 5 and 6, marks 0x1A/2 and 0x1A/0),
 * plays sound 3, shows message 4 and moves to state 0x17. Otherwise a press that
 * menu_input_fires(0, 4) or (0, 5) reports flips the cursor (+0x08) and re-marks the pair
 * 0x14/0x15 with sound 4; B moves to state 0x0C; A closes the pair with sound 2 and,
 * on Yes (cursor 0), resets the format state (memory_card_reset_format_state), calls save_display_fade_create(actor,
 * 0), shows message 0x16 and moves to state 0x1A, and on No moves to state 0x0C.
 */

void card_menu_format_question(CardMenuTaskObject *actor)
{
    CardMenu *menu = CARD_MENU(actor);
    int done = 0;
    int result = memory_card_probe_status(menu->channel_04);

    if (result == 1) {
        menu->result_25C[menu->channel_04] = result;
        panel_record_start_transition(CARD_MENU_DISPLAY_VALUE(menu, 5), 6, 5, -240.0f);
        panel_record_set_animation_state(CARD_MENU_DISPLAY_VALUE(menu, 5), 0x1A, 2);
        panel_record_start_transition(CARD_MENU_DISPLAY_VALUE(menu, 6), 6, 5, -240.0f);
        panel_record_set_animation_state(CARD_MENU_DISPLAY_VALUE(menu, 6), 0x1A, 0);
        menu_sound_play(3);
        card_menu_set_help_text(actor, 4);
        actor->state_19 = 0x17;
        return;
    }

    if (menu_input_fires(0, 4) != 0 || menu_input_fires(0, 5) != 0) {
        result = 0x14;
        menu->cursor_08++;
        menu->cursor_08 &= 1;
        if (menu->cursor_08 == 0) {
            result = 0x15;
        }
        panel_record_set_animation_state(CARD_MENU_DISPLAY_VALUE(menu, 5), result, 0);

        result = 0x14;
        if (menu->cursor_08 == 1) {
            result = 0x15;
        }
        panel_record_set_animation_state(CARD_MENU_DISPLAY_VALUE(menu, 6), result, 0);
        menu_sound_play(4);
    } else {
        if (pad_record_table[0]->pressed & 0x200) {
            done = 1;
        } else if (pad_record_table[0]->pressed & 0x100) {
            panel_record_start_transition(CARD_MENU_DISPLAY_VALUE(menu, 5), 6, 5, -240.0f);
            panel_record_set_animation_state(CARD_MENU_DISPLAY_VALUE(menu, 5), 0x1A, 2);
            panel_record_start_transition(CARD_MENU_DISPLAY_VALUE(menu, 6), 6, 5, -240.0f);
            panel_record_set_animation_state(CARD_MENU_DISPLAY_VALUE(menu, 6), 0x1A, 0);
            menu_sound_play(2);
            if (menu->cursor_08 == 0) {
                memory_card_reset_format_state();
                save_display_fade_create(actor, 0);
                card_menu_set_help_text(actor, 0x16);
                actor->state_19 = 0x1A;
                return;
            }
            done = 1;
        }
    }

    if (done != 0) {
        actor->state_19 = 0x0C;
    }
}

/* --- 0x8019E96C: card menu handler that opens a yes/no question --- */

/*
 * Departure from the decomp: the menu's payload is task slot 0 at host +0x28 (task.h) and keeps
 * retail layout (card_menu.h), so displays 5 and 6 at retail +0x220/+0x224 are guest
 * addresses, where the decomp's view read 8-byte host pointers at +0x220 and +0x228
 * and the results per channel at +0x264. Each display is read with HOST() and its
 * panel record (its slot 1, retail +0x28)
 * handed to the display helpers (CARD_MENU_DISPLAY_VALUE); the
 * results are read at retail +0x25C (result_25C).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 (guest addresses), Decision 0009 (task header) and Decision 0016 (card
 * menu payload).
 *
 * When memory_card_probe_status reports 1 for the menu's channel (+0x04), it records 1 as that
 * channel's result, closes displays 5 and 6 (marks 0x1A/2 and 0x1A/0), plays sound 3,
 * shows message 4 and moves to state 0x17. Otherwise, once card_menu_any_display_animating reports nothing
 * busy or A (0x100) is pressed, it calls card_menu_finish_animations, marks displays 5 and 6 0x15 or
 * 0x14 by the cursor (+0x08) and moves to state 0x19.
 */

void card_menu_open_question_handler(CardMenuTaskObject *actor) {
    CardMenu *menu = CARD_MENU(actor);
    int result;
    int value;

    result = memory_card_probe_status(menu->channel_04);
    if (result == 1) {
        menu->result_25C[menu->channel_04] = result;
        panel_record_start_transition(CARD_MENU_DISPLAY_VALUE(menu, 5), 6, 5,
                    -240.0f);
        ((void (*)(void *, u16, short))panel_record_set_animation_state)(CARD_MENU_DISPLAY_VALUE(menu, 5), 0x1A, 2);
        panel_record_start_transition(CARD_MENU_DISPLAY_VALUE(menu, 6), 6, 5,
                    -240.0f);
        ((void (*)(void *, u16, short))panel_record_set_animation_state)(CARD_MENU_DISPLAY_VALUE(menu, 6), 0x1A, 0);
        menu_sound_play(3);
        ((void (*)(CardMenuTaskObject *, u8))card_menu_set_help_text)(actor, 4);
        actor->state_19 = 0x17;
        return;
    }

    if (card_menu_any_display_animating(actor) != 0 &&
        (pad_record_table[0]->pressed & 0x100) == 0) {
        return;
    }

    card_menu_finish_animations(actor);

    value = 0x14;
    if (menu->cursor_08 == 0) {
        value = 0x15;
    }
    ((void (*)(void *, u16, short))panel_record_set_animation_state)(CARD_MENU_DISPLAY_VALUE(menu, 5), value, 0);

    value = 0x14;
    if (menu->cursor_08 == 1) {
        value = 0x15;
    }
    ((void (*)(void *, u16, short))panel_record_set_animation_state)(CARD_MENU_DISPLAY_VALUE(menu, 6), value, 0);
    actor->state_19 = 0x19;
}

/* --- 0x8019EAD4: card menu handler on the slot list --- */

#define UPDATE_DISPLAY(index)                                                \
    do {                                                                     \
        if (menu->displays_20C[((const u8 *)&card_menu_slot_row_moves)[(index) * 6]] != 0 &&            \
            panel_record_start_if_target_changed(CARD_MENU_DISPLAY_VALUE(                             \
                            menu, ((const u8 *)&card_menu_slot_row_moves)[(index) * 6]),                \
                        6, 5, 676.0f) != 0) {                           \
            panel_record_set_animation_state(CARD_MENU_DISPLAY_VALUE(                             \
                            menu, ((const u8 *)&card_menu_slot_row_moves)[(index) * 6]),                \
                        0x0F, ((const u8 *)&card_menu_slot_row_moves)[(index) * 6 + 3]);                 \
        }                                                                    \
    } while (0)

/*
 * Departure from the decomp: the
 * menu's payload is task slot 0 at host +0x28 (task.h) and keeps retail layout
 * (card_menu.h), so the display tasks at retail +0x20C + 4k are guest addresses, where
 * the decomp's view read seven 8-byte host pointers, display k at host +0x210 + 8k
 * (aligned up from +0x20C), and the results per channel at host +0x27C. Displays are
 * read with HOST() and their panel records (slot 1, retail +0x28) handed to the display helpers
 * (CARD_MENU_DISPLAY_VALUE); display 0 itself goes to save_display_draw_blinking_cursor. The display tasks
 * save_display_create_titled_box_task creates are stored as GUEST() addresses. The results are read at retail
 * +0x25C (result_25C).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 (guest addresses), Decision 0009 (task header) and Decision 0016 (card
 * menu payload).
 *
 * Once card_menu_any_display_animating reports nothing busy: when the menu's channel (+0x04) has no result
 * 1 yet and memory_card_probe_status now reports 1, it records it, plays sound 3 and shows message
 * 4. It draws the blinking triangle at display 0 (save_display_draw_blinking_cursor). On A or B (0x300) it
 * starts the moves of the card_menu_slot_row_moves rows' displays, calls save_display_fade_create(object, 1)
 * and moves display 1 (mark 0x0F/0); then, when the channel's result is 2, it plays
 * sound 2, moves the rows' displays again except the selected slot's (+0x07), clears
 * the cursor (+0x08), creates displays 5 and 6 if missing (save_display_create_titled_box_task selectors 0 and
 * 1), moves them (marks 0x0F/0 and 0x0F/2), sets the cursor to 1, shows message 0x32
 * and moves to state 0x18; with another result it moves to state 0x0C. Without A or B,
 * flag 0x400 moves to state 0x1E.
 */

void card_menu_slot_list(CardMenuTaskObject *object) {
    CardMenu *menu;
    CardMenuStartDisplayMovesDisplayLoopState display;
    int result;

    if (card_menu_any_display_animating(object) != 0) {
        return;
    }

    menu = CARD_MENU(object);
    if (menu->result_25C[menu->channel_04] != 1 &&
        (result = memory_card_probe_status(menu->channel_04)) == 1) {
        menu->result_25C[menu->channel_04] = result;
        menu_sound_play(3);
        card_menu_set_help_text(object, 4);
    }

    save_display_draw_blinking_cursor(CARD_MENU_DISPLAY(menu, 0));

    if ((pad_record_table[0]->pressed & 0x300) != 0) {
        for (display.index = 0; display.index < 7; display.index++) {
            UPDATE_DISPLAY(display.index);
        }

        save_display_fade_create(object, 1);
        panel_record_start_if_target_changed(CARD_MENU_DISPLAY_VALUE(menu, 1), 6, 4, -330.0f);
        panel_record_set_animation_state(CARD_MENU_DISPLAY_VALUE(menu, 1), 0x0F, 0);

        if (menu->result_25C[menu->channel_04] == 2) {
            CardMenuStartDisplayMovesDisplayLoopState secondary_display;

            menu_sound_play(2);
            for (secondary_display.index = 0; secondary_display.index < 7;
                 secondary_display.index++) {
                if (secondary_display.index != menu->slot_07) {
                    UPDATE_DISPLAY(secondary_display.index);
                }
            }

            menu->cursor_08 = 0;
            if (menu->displays_20C[5] == 0) {
                menu->displays_20C[5] = GUEST(save_display_create_titled_box_task(object, 0));
            }
            if (menu->displays_20C[6] == 0) {
                menu->displays_20C[6] = GUEST(save_display_create_titled_box_task(object, 1));
            }
            panel_record_start_transition(CARD_MENU_DISPLAY_VALUE(menu, 5), 6, 4, -8.0f);
            panel_record_set_animation_state(CARD_MENU_DISPLAY_VALUE(menu, 5), 0x0F, 0);
            panel_record_start_transition(CARD_MENU_DISPLAY_VALUE(menu, 6), 6, 4, -8.0f);
            panel_record_set_animation_state(CARD_MENU_DISPLAY_VALUE(menu, 6), 0x0F, 2);
            menu->cursor_08 = 1;
            card_menu_set_help_text(object, 0x32);
            object->state_19 = 0x18;
        } else {
            object->state_19 = 0x0C;
        }
    } else if ((pad_record_table[0]->pressed & 0x400) != 0) {
        object->state_19 = 0x1E;
    }
}

#undef UPDATE_DISPLAY

/* --- 0x8019EDEC: card menu state: settle, then ask which card --- */

/*
 * card_menu_state_settle_then_choose: card menu state: settle, then ask which card.
 *
 * Game: waits for the windows to settle (or the skip button), then shows help text 5 and moves to
 *   state 8. One entry of the card menu state table card_menu_states.
 * In: self (the card menu task).
 * Out: none.
 * Side effects: sets the help text and the state.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void card_menu_state_settle_then_choose(CardMenuTaskObject *self) {
    if (card_menu_any_display_animating(self) == 0 || (pad_record_table[0]->pressed & 0x200) != 0) {
        card_menu_set_help_text(self, 5);
        self->state_19 = 8;
    }
}

/* --- 0x8019EE4C: card menu handler that shows a timed message while it polls the card --- */

/*
 * Departure from the decomp: the menu's payload is task slot 0 at host +0x28
 * (task.h) and keeps retail layout (card_menu.h), so display 1 at retail +0x210 is a
 * guest address, where the decomp's view read an 8-byte host pointer there (displays 1
 * and 2 together) and the results per channel at host +0x260. The display is read with
 * HOST() and its panel record (slot 1, retail +0x28) handed to the display helpers
 * (CARD_MENU_DISPLAY_VALUE); the results are read at retail +0x25C (result_25C).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 (guest addresses), Decision 0009 (task header) and Decision 0016 (card
 * menu payload).
 *
 * Once card_menu_any_display_animating reports nothing busy it counts the menu's +0x0C down; at zero, or on
 * A or B (0x300), it calls card_menu_show_slot_rows(object, 1) and save_display_fade_create(object, 1), moves
 * display 1 (mark 0x0F/0) and sets state 0x16, while flag 0x400 sets state 0x1E. Then
 * it stores memory_card_probe_status's report as the channel's (+0x04) result; a nonzero one clears
 * the busy flag (+0x09), calls save_display_fade_create(object, 1) unless +0x18 equals
 * lbl_8034B658, moves display 1 again, shows the message save_menu_help_message_index maps the result
 * to, plays sound 3 and sets state 0x0B.
 */

void card_menu_timed_message(CardMenuTaskObject *object) {
    CardMenu *menu;
    u8 index;

    if (card_menu_any_display_animating(object) != 0) {
        return;
    }

    menu = CARD_MENU(object);
    if (menu->counter_0C != 0) {
        menu->counter_0C--;
    }

    if (menu->counter_0C == 0 ||
        (pad_record_table[0]->pressed & 0x300) != 0) {
        ((int (*)(CardMenuTaskObject *, u32))card_menu_show_slot_rows)(object, 1);
        save_display_fade_create(object, 1);
        panel_record_start_if_target_changed(CARD_MENU_DISPLAY_VALUE(menu, 1), 6, 4, -330.0f);
        panel_record_set_animation_state(CARD_MENU_DISPLAY_VALUE(menu, 1), 0x0F, 0);
        object->state_19 = 0x16;
    } else if ((pad_record_table[0]->pressed & 0x400) != 0) {
        object->state_19 = 0x1E;
    }

    menu->result_25C[menu->channel_04] = memory_card_probe_status(menu->channel_04);

    if (menu->result_25C[menu->channel_04] == 0) {
        return;
    }

    menu->busy_09 = 0;
    if (1.0f != menu->value_18) {
        save_display_fade_create(object, 1);
    }
    panel_record_start_if_target_changed(CARD_MENU_DISPLAY_VALUE(menu, 1), 6, 4, -330.0f);
    panel_record_set_animation_state(CARD_MENU_DISPLAY_VALUE(menu, 1), 0x0F, 0);
    index = save_menu_help_message_index(menu->channel_04, menu->result_25C[menu->channel_04]);
    card_menu_set_help_text(object, index);
    menu_sound_play(3);
    object->state_19 = 0x0B;
}

/* --- 0x8019EFF8: card menu handler that waits for a save to finish writing --- */

/*
 * Departure from the decomp: the menu's payload is task slot 0 at host +0x28 (task.h) and keeps
 * retail layout (card_menu.h), so displays 1, 5 and 6 at retail +0x210/+0x220/+0x224
 * and the transfer descriptor at retail +0x258 are guest addresses, where the decomp's
 * view read 8-byte host pointers at +0x210, +0x228, +0x230 and +0x268. The displays
 * are read with HOST() and their panel records (slot 1, retail +0x28) handed to the display helpers
 * (CARD_MENU_DISPLAY_VALUE); the descriptor is read with HOST() and cleared to 0. The
 * slot records (+0x20, 0x2C bytes each) and the work record (+0x1D8) were already at
 * retail offsets and are read as CardMenuSlot.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 (guest addresses), Decision 0009 (task header) and Decision 0016 (card
 * menu payload).
 *
 * Once memory_card_write_save reports the write done: on result 0 it copies the work record over
 * the selected slot's record (+0x07; words_copy_block takes the destination first), marks
 * that slot 1 (a save), clears the busy flag (+0x09), frees the descriptor's buffer
 * (memory_card_free_descriptor_buffer) and drops the descriptor, shows message 0x0A with sound 0x0D, moves
 * display 1 (mark 0x0F/0), calls save_display_fade_create(object, 1), closes displays 5 and 6
 * (marks 0x1A/2 and 0x1A/0), clears card_write_in_progress and lbl_803475E0, sets the counter
 * (+0x0C) to 10 and moves to state 0x15. On another result than -1 it marks the slot 2
 * (damaged), does the same release with message 9 and sound 3, moves and closes the
 * displays (save_display_fade_create after them), clears the two globals and moves to state 0x17.
 * On -1 it does nothing.
 */

void card_menu_wait_save_written(CardMenuTaskObject *object) {
    CardMenu *menu;
    s32 result;

    if (memory_card_write_save(object, &result) == 0) {
        return;
    }

    menu = CARD_MENU(object);
    if (result == 0) {
        words_copy_block(&menu->slots_20[menu->slot_07].status_00,
                    &menu->work_1D8, 0x2C);
        menu->slots_20[menu->slot_07].status_00 = 1;
        menu->busy_09 = 0;
        memory_card_free_descriptor_buffer(HOST(menu->descriptor_258));
        menu->descriptor_258 = 0;
        card_menu_set_help_text(object, 0x0A);
        menu_sound_play(0x0D);
        panel_record_start_if_target_changed(CARD_MENU_DISPLAY_VALUE(menu, 1), 6, 4, -330.0f);
        panel_record_set_animation_state(CARD_MENU_DISPLAY_VALUE(menu, 1), 0x0F, 0);
        save_display_fade_create(object, 1);
        panel_record_start_transition(CARD_MENU_DISPLAY_VALUE(menu, 5), 6, 5, -240.0f);
        panel_record_set_animation_state(CARD_MENU_DISPLAY_VALUE(menu, 5), 0x1A, 2);
        panel_record_start_transition(CARD_MENU_DISPLAY_VALUE(menu, 6), 6, 5, -240.0f);
        panel_record_set_animation_state(CARD_MENU_DISPLAY_VALUE(menu, 6), 0x1A, 0);
        card_write_in_progress = 0;
        lbl_803475E0 = 0;
        menu->counter_0C = 0x0A;
        object->state_19 = 0x15;
    } else if (result != -1) {
        menu->slots_20[menu->slot_07].status_00 = 2;
        menu->busy_09 = 0;
        memory_card_free_descriptor_buffer(HOST(menu->descriptor_258));
        menu->descriptor_258 = 0;
        card_menu_set_help_text(object, 9);
        menu_sound_play(3);
        panel_record_start_if_target_changed(CARD_MENU_DISPLAY_VALUE(menu, 1), 6, 4, -330.0f);
        panel_record_set_animation_state(CARD_MENU_DISPLAY_VALUE(menu, 1), 0x0F, 0);
        panel_record_start_transition(CARD_MENU_DISPLAY_VALUE(menu, 5), 6, 5, -240.0f);
        panel_record_set_animation_state(CARD_MENU_DISPLAY_VALUE(menu, 5), 0x1A, 2);
        panel_record_start_transition(CARD_MENU_DISPLAY_VALUE(menu, 6), 6, 5, -240.0f);
        panel_record_set_animation_state(CARD_MENU_DISPLAY_VALUE(menu, 6), 0x1A, 0);
        save_display_fade_create(object, 1);
        card_write_in_progress = 0;
        lbl_803475E0 = 0;
        object->state_19 = 0x17;
    }
}

/* --- 0x8019F28C: card menu: return from the slot list after a countdown or A/B --- */

/*
 * Departure from the decomp: the payload keeps retail layout (card_menu.h), so display
 * tasks 1, 3 and 4 and the slot rows are guest addresses at retail +0x210/+0x218/+0x21C
 * and +0x20C + 4k, where the decomp's array of sixteen 8-byte pointers, aligned to host
 * +0x210, read them at +0x218/+0x228/+0x230 and +0x210 + 8k. Each display's panel
 * record (its slot 1, retail +0x28) is read through CARD_MENU_DISPLAY_VALUE.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 (guest addresses), Decision 0009 (task header) and Decision 0016 (card
 * menu payload).
 *
 * Unless a display is still animating (card_menu_any_display_animating), it counts the payload's +0x0C down
 * and returns while it is not 0 and neither A nor B (0x300) is pressed. Then it clears
 * the counter, calls save_display_fade_create(1), moves display 1 (panel_record_start_if_target_changed), moves every slot
 * row of card_menu_slot_row_moves but the selected one (+0x07) that has a display, moves displays
 * 3 and 4 (panel_record_start_transition), sets each one's panel state (panel_record_set_animation_state) and goes to state
 * 0x1C.
 */

void card_menu_return_from_slot_list(CardMenuReturnFromSlotListObject *object) {
    CardMenuStartDisplayMovesDisplayLoopState display;
    const u8 (*table)[6];

    if (card_menu_any_display_animating(object) != 0) {
        return;
    }

    if (object->payload_24->counter_0C != 0) {
        object->payload_24->counter_0C--;
    }

    if (object->payload_24->counter_0C != 0 &&
        (pad_record_table[0]->pressed & 0x300) == 0) {
        return;
    }

    object->payload_24->counter_0C = 0;
    save_display_fade_create(object, 1);

    panel_record_start_if_target_changed(CARD_MENU_DISPLAY_VALUE(object->payload_24, 1), 6, 4,
                -330.0f);
    panel_record_set_animation_state(CARD_MENU_DISPLAY_VALUE(object->payload_24, 1), 0x0F, 0);

    display.index = 0;
    table = card_menu_slot_row_moves;
    for (; display.index < 7; display.index++) {
        if (display.index != object->payload_24->slot_07) {
            if (object->payload_24->displays_20C[table[display.index][0]] != 0 &&
                panel_record_start_if_target_changed(
                    CARD_MENU_DISPLAY_VALUE(object->payload_24, table[display.index][0]),
                    6, 5, 676.0f) != 0) {
                panel_record_set_animation_state(
                    CARD_MENU_DISPLAY_VALUE(object->payload_24, table[display.index][0]),
                    0x0F, table[display.index][3]);
            }
        }
    }

    ((void (*)(void *, u16, s16, f32))panel_record_start_transition)(CARD_MENU_DISPLAY_VALUE(object->payload_24, 3), 6, 5,
                -340.0f);
    panel_record_set_animation_state(CARD_MENU_DISPLAY_VALUE(object->payload_24, 3), 0x0F, 2);
    ((void (*)(void *, u16, s16, f32))panel_record_start_transition)(CARD_MENU_DISPLAY_VALUE(object->payload_24, 4), 6, -1,
                -340.0f);
    panel_record_set_animation_state(CARD_MENU_DISPLAY_VALUE(object->payload_24, 4), 0x0F, 0);
    object->state_19 = 0x1C;
}

/* --- 0x8019F44C: card menu: wait for a save file read, then check and restore it --- */

/*
 * Departure from the decomp: the payload keeps retail layout (card_menu.h), so displays 1,
 * 5 and 6 are guest addresses at retail +0x210/+0x220/+0x224, the transfer descriptor
 * a guest address at +0x258 and the per-channel result words at +0x25C, where the
 * decomp's view of 8-byte pointers read them at host +0x210 (eight bytes, taking +0x214
 * as the high half), +0x228, +0x230 and +0x268, and the results at +0x270, past the
 * 0x270-byte block. Each display's panel record (its slot 1, retail +0x28) is read
 * through CARD_MENU_DISPLAY_VALUE. The descriptor is card_transfer_descriptor at its host layout
 * (save_buffer_prepare_write's struct), so HOST() of +0x258 is passed to memory_card_free_descriptor_buffer and its first
 * member, the allocation, is a host pointer. The image arrives in host order (the card
 * layer converts it), so the checksum and save_restore_game_from_image read it unchanged. The decomp
 * called panel_record_start_if_target_changed without a prototype, which passes its f32 as a double: the
 * PowerPC callee reads the same FPR either way, but on the host it would read the low
 * half of the double. It is declared as the other card menu units declare it.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 (guest addresses), Decision 0009 (task header) and Decision 0016 (card
 * menu payload).
 *
 * It polls the transfer on channel +0x04 (memory_card_private_state) and stores its progress from
 * card_channel_records[channel] +0x0C/+0x10 (save_object_set_progress). When the read is done (0) it
 * checksums the 0x31FC bytes at the allocation + 0x1440 (save_checksum_words) against the word
 * after them. On a match it restores the save (save_restore_game_from_image), sets the loaded flag
 * (+0x0A) and the counter (+0x0C = 10), moves displays 5 and 6 out, frees the
 * allocation (memory_card_free_descriptor_buffer), clears the descriptor and goes to state 0x13. On a mismatch
 * it records result 3 and marks the selected slot (+0x07) damaged (2); on another
 * error (not -1, still busy) it records memory_card_map_status's code. Both failures clear the
 * busy
 * flag (+0x09), free the allocation, clear the descriptor, show message 0x28, move
 * displays 1, 5 and 6 back, call save_display_fade_create(1), clear card_write_in_progress/lbl_803475E0 and
 * go to state 0x17.
 */

/* save_buffer_prepare_write's descriptor (card_transfer_descriptor) at its host layout: the allocation first. */

void card_menu_wait_read_and_restore(CardMenuReturnFromSlotListObject *object) {
    int finish = 0;
    int special = 0;
    int result;

    result = memory_card_private_state(object->payload_24->channel_04, object);
    save_object_set_progress(object,
                *(u32 *)(((u8 *)&card_channel_records) +
                         object->payload_24->channel_04 * 0x50 + 0x0C),
                *(u32 *)(((u8 *)&card_channel_records) +
                         object->payload_24->channel_04 * 0x50 + 0x10));

    if (result == 0) {
        u8 *base = (u8 *)((CardMenuWaitReadAndRestoreResource *)HOST(object->payload_24->descriptor_258))->inner +
                   0x1440;
        u32 checksum = save_checksum_words(base, 0x31FC);

        if (checksum != *(u32 *)(base + 0x31FC)) {
            finish = 1;
            special = 1;
            object->payload_24->result_25C[
                object->payload_24->channel_04] = 3;
        } else {
            save_restore_game_from_image(base);
            object->payload_24->loaded_0A = 1;
            object->payload_24->counter_0C = 10;
            ((void (*)(CardMenuReturnFromSlotListObject *, u8))card_menu_set_help_text)(object, 0x10);
            menu_sound_play(0x0D);
            panel_record_start_transition(CARD_MENU_DISPLAY_VALUE(object->payload_24, 5), 6, 5,
                        -240.0f);
            panel_record_set_animation_state(CARD_MENU_DISPLAY_VALUE(object->payload_24, 5), 0x1A, 2);
            panel_record_start_transition(CARD_MENU_DISPLAY_VALUE(object->payload_24, 6), 6, 5,
                        -240.0f);
            panel_record_set_animation_state(CARD_MENU_DISPLAY_VALUE(object->payload_24, 6), 0x1A, 0);
            memory_card_free_descriptor_buffer(HOST(object->payload_24->descriptor_258));
            object->payload_24->descriptor_258 = 0;
            object->state_19 = 0x13;
        }
    } else if (result != -1) {
        finish = 1;
        special = 0;
        object->payload_24->result_25C[
            object->payload_24->channel_04] = memory_card_map_status(result);
    }

    if (finish != 0) {
        if (special != 0) {
            object->payload_24->slots_20[object->payload_24->slot_07].status_00 = 2;
        }
        object->payload_24->busy_09 = 0;
        memory_card_free_descriptor_buffer(HOST(object->payload_24->descriptor_258));
        object->payload_24->descriptor_258 = 0;
        ((void (*)(CardMenuReturnFromSlotListObject *, u8))card_menu_set_help_text)(object, 0x28);
        menu_sound_play(3);
        panel_record_start_if_target_changed(CARD_MENU_DISPLAY_VALUE(object->payload_24, 1), 6, 4,
                    -330.0f);
        panel_record_set_animation_state(CARD_MENU_DISPLAY_VALUE(object->payload_24, 1), 0x0F, 0);
        panel_record_start_transition(CARD_MENU_DISPLAY_VALUE(object->payload_24, 5), 6, 5,
                    -240.0f);
        panel_record_set_animation_state(CARD_MENU_DISPLAY_VALUE(object->payload_24, 5), 0x1A, 2);
        panel_record_start_transition(CARD_MENU_DISPLAY_VALUE(object->payload_24, 6), 6, 5,
                    -240.0f);
        panel_record_set_animation_state(CARD_MENU_DISPLAY_VALUE(object->payload_24, 6), 0x1A, 0);
        save_display_fade_create(object, 1);
        card_write_in_progress = 0;
        lbl_803475E0 = 0;
        object->state_19 = 0x17;
    }
}

/* --- 0x8019F730: card menu: start a load, or the save's write phase --- */

/*
 * Departure from the decomp: the payload keeps retail layout (card_menu.h), so displays 1, 5 and 6
 * are guest addresses at retail +0x210/+0x220/+0x224 and the transfer descriptor a
 * guest address at +0x258, where the decomp's view of 8-byte pointers read them at host
 * +0x210 (eight bytes, taking +0x214 as the high half), +0x228, +0x230 and +0x268. Each
 * display's panel record (its slot 1, retail +0x28) is read through
 * CARD_MENU_DISPLAY_VALUE. The descriptor is card_transfer_descriptor at its host layout, so
 * HOST() of +0x258 is
 * passed to memory_card_free_descriptor_buffer.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 (guest addresses), Decision 0009 (task header) and Decision 0016 (card
 * menu payload).
 *
 * Once no display is animating (card_menu_any_display_animating): in load mode (+0x01 == 1) it starts the
 * file read (memory_card_start_read) and goes to state 0x12; if that fails (0) it clears the busy
 * flag (+0x09), frees the descriptor's allocation (memory_card_free_descriptor_buffer), clears the descriptor,
 * shows message 0x28, moves displays 1, 5 and 6 back, calls save_display_fade_create(1), clears
 * card_write_in_progress/lbl_803475E0 and goes to state 0x17. In save mode it clears the write
 * phase (memory_card_clear_save_phase) and goes to state 0x14.
 */

/* save_buffer_prepare_write's descriptor (card_transfer_descriptor) at its host layout: the allocation first. */

void card_menu_start_load_or_write(CardMenuReturnFromSlotListObject *object) {
    if (card_menu_any_display_animating(object) == 0) {
        if (object->payload_24->mode_01 == 1) {
            if (memory_card_start_read(object) == 0) {
                object->payload_24->busy_09 = 0;
                memory_card_free_descriptor_buffer(HOST(object->payload_24->descriptor_258));
                object->payload_24->descriptor_258 = 0;
                ((void (*)(CardMenuReturnFromSlotListObject *, u8))card_menu_set_help_text)(object, 0x28);
                menu_sound_play(3);
                panel_record_start_if_target_changed(CARD_MENU_DISPLAY_VALUE(object->payload_24, 1),
                            6, 4, -330.0f);
                panel_record_set_animation_state(CARD_MENU_DISPLAY_VALUE(object->payload_24, 1),
                            0x0F, 0);
                panel_record_start_transition(CARD_MENU_DISPLAY_VALUE(object->payload_24, 5),
                            6, 5, -240.0f);
                panel_record_set_animation_state(CARD_MENU_DISPLAY_VALUE(object->payload_24, 5),
                            0x1A, 2);
                panel_record_start_transition(CARD_MENU_DISPLAY_VALUE(object->payload_24, 6),
                            6, 5, -240.0f);
                panel_record_set_animation_state(CARD_MENU_DISPLAY_VALUE(object->payload_24, 6),
                            0x1A, 0);
                save_display_fade_create(object, 1);
                (*(u32 *)&card_write_in_progress) = 0;
                (*(u32 *)&lbl_803475E0) = 0;
                object->state_19 = 0x17;
            } else {
                object->state_19 = 0x12;
            }
        } else {
            memory_card_clear_save_phase(object);
            object->state_19 = 0x14;
        }
    }
}

/* --- 0x8019F898: card menu state: close the lists, then ask which card --- */

/*
 * card_menu_state_close_lists_then_choose: card menu state: close the lists, then ask which card.
 *
 * Game: waits for the windows to settle (or the skip button), closes displays 5 and 6, shows help
 *   text 5 (12 when loading) and moves to state 8. One entry of the card menu state table
 *   card_menu_states.
 * In: self (the card menu task).
 * Out: none.
 * Side effects: finishes the animations, closes two displays, sets the help text and the state.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void card_menu_state_close_lists_then_choose(Actor *actor) {
    if (card_menu_any_display_animating(actor) == 0 || (pad_record_table[0]->pressed & 0x200) != 0) {
        card_menu_finish_animations(actor);
        card_menu_close_display(actor, 5);
        card_menu_close_display(actor, 6);
        card_menu_set_help_text(actor, actor->child->mode == 1 ? 12 : 5);
        actor->state = 8;
    }
}

/* --- 0x8019F930: card menu: the yes/no confirmation before a save or load --- */

#define card_menu_confirm_save_or_load_payload (object->payload_24)

#define DISPLAY_VALUE(k) CARD_MENU_DISPLAY_VALUE(object->payload_24, k)

/*
 * Departure from the decomp: the card_menu_confirm_save_or_load_payload keeps retail layout (card_menu.h), so displays 1, 5 and 6
 * are guest addresses at retail +0x210/+0x220/+0x224, the transfer descriptor a guest
 * address at +0x258 and the per-channel result words at +0x25C, where the decomp's view
 * of 8-byte pointers read them at host +0x210 (eight bytes, taking +0x214 as the high
 * half), +0x228, +0x230 and +0x268, and the results at +0x270, past the 0x270-byte
 * block. Each display's panel record (its slot 1, retail +0x28) is read through
 * CARD_MENU_DISPLAY_VALUE; display 1's state byte is its task's +0x19 (SkiesTask). The
 * descriptor save_buffer_prepare_write returns (card_transfer_descriptor, a host pointer) is stored with GUEST().
 * The image to save is task slot 1 (host +0x30, CARD_MENU_IMAGE), where the decomp's
 * task view already put it.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 (guest addresses), Decision 0009 (task header) and Decision 0016 (card
 * menu card_menu_confirm_save_or_load_payload).
 *
 * Input 4 or 5 on pad 0 (menu_input_fires) toggles the cursor (+0x08) and redraws displays 5
 * and 6 (0x14/0x15). B (0x200), or A (0x100) on No (+0x08 == 1), closes the question
 * (displays 5 and 6 out, card_menu_show_slot_rows(1), the busy flag +0x09 cleared when saving) and
 * goes to state 0x10. A on Yes moves display 1 in, sets its panel record's +0x54 (1
 * loading, 0 saving), sets the progress (+0x1C) and goes to state 0x11; when loading it
 * shows message 0x25, when saving it builds the file name (save_file_name_for_index), checksums the
 * image and copies it into the descriptor's new allocation (save_buffer_prepare_write), resets the
 * channel's transfer record (memory_card_clear_transfer_counters), shows message 8 and sets
 * card_write_in_progress/lbl_803475E0. X (0x400) goes to state 0x1E. Then it stores the channel's
 * card status (memory_card_probe_status) in its result slot; a nonzero status clears the busy flag,
 * moves display 1 back, shows the message save_menu_help_message_index picks and goes to state 0x0B.
 */

/* A display task's slot 1 (the panel record panel_record_set_animation_state and friends animate). */

void card_menu_confirm_save_or_load(CardMenuConfirmSaveOrLoadObject *object) {
    u8 index;
    u32 value;

    if (menu_input_fires(0, 4) != 0 || menu_input_fires(0, 5) != 0) {

        {
            CardMenu *display_payload = object->payload_24;

            value = 0x14;
            display_payload->cursor_08++;
            object->payload_24->cursor_08 &= 1;
            display_payload = object->payload_24;
            if (display_payload->cursor_08 == 0) {
                value = 0x15;
            }
            panel_record_set_animation_state(CARD_MENU_DISPLAY_VALUE(display_payload, 5),
                        value, 0);
        }
        value = 0x14;
        if (card_menu_confirm_save_or_load_payload->cursor_08 == 1) {
            value = 0x15;
        }
        panel_record_set_animation_state(CARD_MENU_DISPLAY_VALUE(card_menu_confirm_save_or_load_payload, 6), value, 0);
        menu_sound_play(4);
    } else {
        if ((pad_record_table[0]->pressed & 0x200) != 0) {
        state10:
                panel_record_start_transition(DISPLAY_VALUE(5),
                            6, 5, -240.0f);
                panel_record_set_animation_state(
                    DISPLAY_VALUE(5), 0x1A, 2);
                panel_record_start_transition(DISPLAY_VALUE(6),
                            6, 5, -240.0f);
                panel_record_set_animation_state(
                    DISPLAY_VALUE(6), 0x1A, 0);
                card_menu_show_slot_rows(object, 1);
                if (object->payload_24->mode_01 == 0) {
                    object->payload_24->busy_09 = 0;
                }
                object->state_19 = 0x10;
            } else if ((pad_record_table[0]->pressed & 0x100) != 0) {
                if (object->payload_24->cursor_08 == 1) {
                    menu_sound_play(2);
                    goto state10;
                }
                if (object->payload_24->mode_01 == 1) {
                    panel_record_start_transition(
                        DISPLAY_VALUE(6), 6, 5,
                        -240.0f);
                    panel_record_set_animation_state(
                        DISPLAY_VALUE(6), 0x1A,
                        0);
                    panel_record_set_animation_state(
                        DISPLAY_VALUE(5), 0x18,
                        0);
                    save_display_fade_create(object, 0);
                    CARD_MENU_DISPLAY(object->payload_24, 1)->state = 1;
                    ((CardMenuConfirmSaveOrLoadTarget *)DISPLAY_VALUE(1))->field_54 =
                        1;
                    object->payload_24->progress_1C = 0.0f;
                    panel_record_start_transition(
                        DISPLAY_VALUE(1), 6, 4,
                        160.0f);
                    panel_record_set_animation_state(
                        DISPLAY_VALUE(1), 0x0F,
                        0);
                    card_menu_set_help_text(object, 0x25);
                } else {
                    menu_sound_play(2);
                    panel_record_start_transition(
                        DISPLAY_VALUE(6), 6, 5,
                        -240.0f);
                    panel_record_set_animation_state(
                        DISPLAY_VALUE(6), 0x1A,
                        0);
                    panel_record_set_animation_state(
                        DISPLAY_VALUE(5), 0x18,
                        0);
                    {
                        CardMenu *resource_payload = object->payload_24;
                        save_file_name_for_index(skies_save_files_number(resource_payload->slot_07),
                                    save_file_name); /* skies: --save-files page */
                    }
                    object->payload_24->descriptor_258 = GUEST(save_buffer_prepare_write(
                        object->field_28, (u8)object->payload_24->channel_04,
                        save_file_name));
                    memory_card_clear_transfer_counters(object->payload_24->channel_04);
                    save_display_fade_create(object, 0);
                    CARD_MENU_DISPLAY(object->payload_24, 1)->state = 1;
                    ((CardMenuConfirmSaveOrLoadTarget *)DISPLAY_VALUE(1))->field_54 =
                        0;
                    object->payload_24->progress_1C = 0.0f;
                    panel_record_start_transition(
                        DISPLAY_VALUE(1), 6, 4,
                        160.0f);
                    panel_record_set_animation_state(
                        DISPLAY_VALUE(1), 0x0F,
                        0);
                    card_menu_set_help_text(object, 8);
                    (*(u32 *)&card_write_in_progress) = 1;
                    (*(u32 *)&lbl_803475E0) = 1;
                }
            state11:
                object->state_19 = 0x11;
            } else if ((pad_record_table[0]->pressed & 0x400) != 0) {
                object->state_19 = 0x1E;
            }
    }

    object->payload_24->result_25C[object->payload_24->channel_04] =
        memory_card_probe_status(object->payload_24->channel_04);
    if (object->payload_24->result_25C[object->payload_24->channel_04] != 0) {
        object->payload_24->busy_09 = 0;
        if (1.0f != object->payload_24->value_18) {
            save_display_fade_create(object, 1);
        }
        panel_record_start_if_target_changed(DISPLAY_VALUE(1), 6, 4,
                    -330.0f);
        panel_record_set_animation_state(DISPLAY_VALUE(1), 0x0F, 0);
        index = save_menu_help_message_index(
            object->payload_24->channel_04,
            object->payload_24->result_25C[object->payload_24->channel_04]);
        card_menu_set_help_text(object, index);
        menu_sound_play(3);
        object->state_19 = 0x0B;
    }
}

/* --- 0x8019FDB0: card menu: open the yes/no question --- */

/*
 * Departure from the decomp: the
 * payload keeps retail layout (card_menu.h), so displays 5 and 6 are guest addresses at
 * retail +0x220/+0x224, where the decomp's view of 8-byte pointers read eight bytes at
 * host +0x220 (taking +0x224 as the high half) and display 7 at +0x228. Each display's
 * panel record (its slot 1, retail +0x28) is read through CARD_MENU_DISPLAY_VALUE.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 (guest addresses), Decision 0009 (task header) and Decision 0016 (card
 * menu payload).
 *
 * Once no display is animating (card_menu_any_display_animating), or on A (0x100), it finishes the
 * displays'
 * animations (card_menu_finish_animations), draws display 5 as 0x15 when the cursor (+0x08) is 0 and
 * display 6 as 0x15 when it is 1 (0x14 otherwise) and goes to state 0x0F.
 */

void card_menu_open_question(CardMenuOpenQuestionActor *actor) {
    int value;

    if (card_menu_any_display_animating(actor) == 0 || (pad_record_table[0]->pressed & 0x100) != 0) {
        card_menu_finish_animations(actor);

        value = 0x14;
        if (actor->child->cursor_08 == 0) {
            value = 0x15;
        }
        ((void (*)(void *, u16, short))panel_record_set_animation_state)(CARD_MENU_DISPLAY_VALUE(actor->child, 5), value, 0);

        value = 0x14;
        if (actor->child->cursor_08 == 1) {
            value = 0x15;
        }
        ((void (*)(void *, u16, short))panel_record_set_animation_state)(CARD_MENU_DISPLAY_VALUE(actor->child, 6), value, 0);
        actor->state = 0xF;
    }
}

/* --- 0x8019FE64: card menu: close the yes/no question and the slot rows --- */

/*
 * Departure from the decomp: the payload keeps retail layout (card_menu.h), so displays 5 and 7 are
 * guest addresses at retail +0x220/+0x228, where the decomp's view of 8-byte pointers
 * from +0x218 tested eight bytes at host +0x228 (displays 7 and 8) and +0x238 (displays
 * 11 and 12). Only whether they are set is tested; card_menu_close_display releases the slots.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 (guest addresses), Decision 0009 (task header) and Decision 0016 (card
 * menu payload).
 *
 * Once no display is animating (card_menu_any_display_animating), or on A (0x100) after finishing the
 * displays' animations (card_menu_finish_animations), it releases displays 5 and 6 when display 5 is set
 * and displays 7 to 13 when display 7 is set (card_menu_close_display), and goes to state 4.
 */

void card_menu_close_question(CardMenuOpenQuestionActor *actor) {
    int update = 0;
    int slot;

    if (card_menu_any_display_animating(actor) == 0) {
        update = 1;
    } else if ((pad_record_table[0]->pressed & 0x100) != 0) {
        card_menu_finish_animations(actor);
        update = 1;
    }

    if (update != 0) {
        if (actor->child->displays_20C[5] != 0) {
            ((void (*)(CardMenuOpenQuestionActor *, u16))card_menu_close_display)(actor, 5);
            ((void (*)(CardMenuOpenQuestionActor *, u16))card_menu_close_display)(actor, 6);
        }

        if (actor->child->displays_20C[7] != 0) {
            for (slot = 0; slot < 7; slot++) {
                ((void (*)(CardMenuOpenQuestionActor *, u16))card_menu_close_display)(actor, slot + 7);
            }
        }
        actor->state = 4;
    }
}

/* --- 0x8019FF38: card menu: move displays 3 and 4 by the channel --- */

/*
 * Departure from the decomp: the payload keeps retail layout (card_menu.h), so displays 3 and 4 are
 * guest
 * addresses at retail +0x218/+0x21C, where the decomp's view of 8-byte pointers read
 * eight bytes at host +0x218 (taking +0x21C as the high half) and display 5 at +0x220.
 * Each display's panel record (its slot 1, retail +0x28) is read through
 * CARD_MENU_DISPLAY_VALUE.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 (guest addresses), Decision 0009 (task header) and Decision 0016 (card
 * menu payload).
 *
 * For channel (+0x04) 0 it moves display 4 (panel_record_start_transition) and sets its panel state 0x0F;
 * for channel 1 it moves display 3 and sets its state 0x0F/3, moves display 4 on the
 * other axis (panel_record_start_y_move) and sets its state 0x0F. Either way it goes to state 0x0D;
 * a channel of 2 or more does nothing.
 */

void card_menu_move_displays_by_channel(CardMenuOpenQuestionActor *actor) {
    CardMenu *child = actor->child;

    if (child->channel_04 < 2) {
        if (child->channel_04 == 0) {
            panel_record_start_transition(CARD_MENU_DISPLAY_VALUE(child, 4), 6, 5, -8.0f);
            ((void (*)(void *, u16, short))panel_record_set_animation_state)(CARD_MENU_DISPLAY_VALUE(actor->child, 4), 0xF, 0);
        } else {
            panel_record_start_transition(CARD_MENU_DISPLAY_VALUE(child, 3), 6, 5, -8.0f);
            ((void (*)(void *, u16, short))panel_record_set_animation_state)(CARD_MENU_DISPLAY_VALUE(actor->child, 3), 0xF, 3);
            panel_record_start_y_move(CARD_MENU_DISPLAY_VALUE(actor->child, 4), 3, -1, 164.0f);
            ((void (*)(void *, u16, short))panel_record_set_animation_state)(CARD_MENU_DISPLAY_VALUE(actor->child, 4), 0xF, 0);
        }
        actor->state = 0xD;
    }
}

/* --- 0x801A0018: card menu: wait on a card message until A --- */

/*
 * Departure from the decomp: the payload keeps retail layout (card_menu.h), so display k is a guest address at
 * retail +0x20C + 4k and the per-channel result words at +0x25C, where the decomp's
 * array of sixteen 8-byte pointers, aligned to host +0x210, read display k at +0x210 +
 * 8k and the results at +0x2A0, past the 0x270-byte block. Display 0 itself goes to
 * save_display_draw_blinking_cursor (CARD_MENU_DISPLAY); the others' panel record (its slot 1, retail +0x28)
 * is read through CARD_MENU_DISPLAY_VALUE. The +0x18 float and +0x26C
 * byte were already read at their retail offsets.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 (guest addresses), Decision 0009 (task header) and Decision 0016 (card
 * menu payload).
 *
 * It draws display 0's blinking marker (save_display_draw_blinking_cursor). While the channel's (+0x04)
 * result is not 1 it polls the card (memory_card_probe_status) and, once that returns 1, records it,
 * shows message 4 and clears the pending message (+0x26C). On A (0x100): a pending
 * message is shown and cleared and the state stays; otherwise it calls save_display_fade_create(1)
 * unless +0x18 is lbl_8034B658, moves displays 5 and 6 out when display 5 is set, moves
 * every slot row of card_menu_slot_row_moves that has a display when display 7 is set, and goes to
 * state 0x0C.
 */

void card_menu_wait_message_until_a(CardMenuReturnFromSlotListObject *object) {
    CardMenuStartDisplayMovesDisplayLoopState display;
    const u8 (*table)[6];
    int result;

    save_display_draw_blinking_cursor(CARD_MENU_DISPLAY(object->payload_24, 0));

    if (object->payload_24->result_25C[object->payload_24->channel_04] != 1) {
        result = memory_card_probe_status(object->payload_24->channel_04);
        if (result == 1) {
            object->payload_24->result_25C[object->payload_24->channel_04] = result;
            menu_sound_play(3);
            card_menu_set_help_text(object, 4);
            *(u8 *)((u8 *)object->payload_24 + 0x26C) = 0;
        }
    }

    if ((pad_record_table[0]->pressed & 0x100) != 0) {
        if (*(u8 *)((u8 *)object->payload_24 + 0x26C) != 0) {
            card_menu_set_help_text(object,
                        *(u8 *)((u8 *)object->payload_24 + 0x26C));
            *(u8 *)((u8 *)object->payload_24 + 0x26C) = 0;
            return;
        } else {
            if (1.0f != *(f32 *)((u8 *)object->payload_24 + 0x18)) {
                save_display_fade_create(object, 1);
            }

            if (object->payload_24->displays_20C[5] != 0) {
                panel_record_start_transition(CARD_MENU_DISPLAY_VALUE(object->payload_24, 5), 6,
                            5, -240.0f);
                panel_record_set_animation_state(CARD_MENU_DISPLAY_VALUE(object->payload_24, 5), 0x1A,
                            2);
                panel_record_start_transition(CARD_MENU_DISPLAY_VALUE(object->payload_24, 6), 6,
                            5, -240.0f);
                panel_record_set_animation_state(CARD_MENU_DISPLAY_VALUE(object->payload_24, 6), 0x1A,
                            0);
            }

            if (object->payload_24->displays_20C[7] != 0) {
                display.index = 0;
                table = card_menu_slot_row_moves;
                for (; display.index < 7; display.index++) {
                    if (object->payload_24->displays_20C[table[display.index][0]] != 0 &&
                        panel_record_start_if_target_changed(
                            CARD_MENU_DISPLAY_VALUE(object->payload_24,
                                                    table[display.index][0]),
                            6, 5, 676.0f) != 0) {
                        panel_record_set_animation_state(
                            CARD_MENU_DISPLAY_VALUE(object->payload_24,
                                                    table[display.index][0]),
                            0x0F, table[display.index][3]);
                    }
                }
            }
        }
        object->state_19 = 0x0C;
    }
}

/* --- 0x801A0214: card menu: probe the channel's card once the panels settle --- */

#define DISPLAY_RECORD(guest) (((SkiesTask *)HOST(guest))->slots[1])

/*
 * Departure from the decomp: the payload keeps its retail layout (card_menu.h), so display task
 * 1 at retail +0x210 and displays 7 to 13 at +0x20C + 4 * (i + 7) are guest addresses
 * (guest.h), read through HOST(), where the decomp read 8-byte pointers and its view put
 * the channel results (+0x25C) at host +0x260. Each display task has the host header
 * (task.h); its panel record is slot 1 (retail +0x28, host +0x30, set by save_display_create_task
 * and its siblings), where the decomp's `u8 pad[0x28]; void *value_28` read slot 0 at
 * host +0x28.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 (guest addresses), Decision 0009 (task header) and Decision 0016 (card
 * menu payload).
 *
 * Returns while a display's panel is still animating (card_menu_any_display_animating) and neither input 4
 * nor 5 is pressed (menu_input_fires). Otherwise it hides the panels of displays 7 to 13
 * (panel_record_finish_animation), moves to state 9 and probes the card in the current channel (+0x04,
 * memory_card_probe_status), keeping the status in that channel's +0x25C word. A non-zero status
 * clears +0x09, calls save_display_fade_create(1) when +0x18 is not lbl_8034B658, animates display
 * 1's panel (panel_record_start_if_target_changed, panel_record_set_animation_state), shows the help message for the status
 * (save_menu_help_message_index, card_menu_set_help_text), calls menu_sound_play(3) and moves to state 0x0B.
 */

/* A display task's panel record: slot 1, retail +0x28. */

void card_menu_probe_when_settled(CardMenuProbeWhenSettledObject *object) {
    int i;
    u8 index;

    if (card_menu_any_display_animating(object) != 0 && ((int (*)(void *, int))menu_input_fires)(0, 4) == 0 &&
        ((int (*)(void *, int))menu_input_fires)(0, 5) == 0) {
        return;
    }

    for (i = 0; i < 7; i++) {
        GuestPtr *display =
            (GuestPtr *)((u8 *)object->payload_24 + 0x20C + (i + 7) * 4);

        if (*display != 0 && DISPLAY_RECORD(*display) != 0) {
            panel_record_finish_animation(DISPLAY_RECORD(*display));
        }
    }

    object->state_19 = 9;
    object->payload_24->slot_25C[object->payload_24->mode_04] =
        memory_card_probe_status(object->payload_24->mode_04);

    if (object->payload_24->slot_25C[object->payload_24->mode_04] != 0) {
        object->payload_24->state_09 = 0;
        if (1.0f != object->payload_24->value_18) {
            save_display_fade_create(object, 1);
        }
        panel_record_start_if_target_changed(DISPLAY_RECORD(object->payload_24->interpolator_210), 6, 4,
                    -330.0f);
        panel_record_set_animation_state(DISPLAY_RECORD(object->payload_24->interpolator_210), 0xF, 0);
        index = save_menu_help_message_index(
            object->payload_24->mode_04,
            object->payload_24->slot_25C[object->payload_24->mode_04]);
        card_menu_set_help_text(object, index);
        menu_sound_play(3);
        object->state_19 = 0x0B;
    }
}

/* --- 0x801A038C: card menu: probe the channel's card, then take a slot choice --- */

#define CARD_MENU_PROBE_THEN_SLOT_CHOICE_REMOVE_EXTRA_RESOURCES() \
    do { \
        CardMenuStartDisplayMovesDisplayLoopState remove; \
        remove.index = 0; \
        for (; remove.index < 7; remove.index++) { \
            int resource_index = remove.index + 7; \
            if (object->payload->resources[resource_index] != 0 && \
                DISPLAY_RECORD(object->payload->resources[resource_index]) != 0) { \
                panel_record_finish_animation(DISPLAY_RECORD(object->payload->resources[resource_index])); \
            } \
        } \
    } while (0)

#define CARD_MENU_PROBE_THEN_SLOT_CHOICE_ANIMATE_TABLE(skip_selected) \
    do { \
        CardMenuStartDisplayMovesDisplayLoopState display; \
        const u8 (*table)[6]; \
        display.index = 0; \
        table = card_menu_slot_row_moves; \
        for (; display.index < 7; display.index++) { \
            if (!(skip_selected) || \
                display.index != object->payload->record.selected) { \
                if (object->payload->resources[table[display.index][0]] != 0 && \
                    panel_record_start_if_target_changed( \
                        DISPLAY_RECORD(object->payload->resources[table[display.index][0]]), \
                        6, 5, 676.0f) != 0) { \
                    panel_record_set_animation_state( \
                        DISPLAY_RECORD(object->payload->resources[table[display.index][0]]), \
                        0x0F, table[display.index][3]); \
                } \
            } \
        } \
    } while (0)

#define CARD_MENU_PROBE_THEN_SLOT_CHOICE_START_SELECTION(action_value, state_value) \
    do { \
        object->payload->record.action = (action_value); \
        card_menu_set_help_text(object, (state_value)); \
        menu_sound_play(2); \
        object->state = 0x0E; \
    } while (0)

#define CARD_MENU_PROBE_THEN_SLOT_CHOICE_ENSURE_SELECTION_RESOURCES() \
    do { \
        if (object->payload->resources[5] == 0) { \
            object->payload->resources[5] = GUEST(((SkiesTask * (*)(Object *, u32))save_display_create_titled_box_task)(object, 0)); \
        } \
        if (object->payload->resources[6] == 0) { \
            object->payload->resources[6] = GUEST(((SkiesTask * (*)(Object *, u32))save_display_create_titled_box_task)(object, 1)); \
        } \
        panel_record_start_transition(DISPLAY_RECORD(object->payload->resources[5]), 6, 4, \
                    -8.0f); \
        panel_record_set_animation_state(DISPLAY_RECORD(object->payload->resources[5]), 0x0F, 0); \
        panel_record_start_transition(DISPLAY_RECORD(object->payload->resources[6]), 6, 4, \
                    -8.0f); \
        panel_record_set_animation_state(DISPLAY_RECORD(object->payload->resources[6]), 0x0F, 2); \
    } while (0)

/*
 * Departure from the decomp: the payload keeps its retail layout (card_menu.h), so its display
 * task words at retail +0x20C + 4 * k are guest addresses (guest.h), read through HOST()
 * and stored with GUEST(); the decomp's `Resource *resources[20]` put them at host
 * +0x210 in 8-byte steps (display 1 at host +0x218, displays 5 and 6 at +0x238/+0x240)
 * and its channel results at host +0x2B0. Each display task has the host header
 * (task.h); its panel record is slot 1 (retail +0x28, host +0x30, set by save_display_create_titled_box_task and
 * its siblings), where the decomp's `u8 pad[0x28]; void *value` read slot 0 at host
 * +0x28. The save image (task slot 1, host +0x30) and its play-time word at +0x31EC,
 * save_header_selection (.bss, a u16 and six bytes) and its copy at payload +0x1EA, the play time
 * at +0x1E0 and the slot records at +0x20 (0x2C bytes, kind at +0x20) hold no pointers
 * and keep their widths.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 (guest addresses), Decision 0009 (task header) and Decision 0016 (card
 * menu payload).
 *
 * It probes the card in the current channel (+0x04, memory_card_probe_status) into that channel's
 * +0x25C word. A non-zero status clears +0x09, calls save_display_fade_create(1) when +0x18 is not
 * lbl_8034B658, animates display 1's panel, shows the help message for the status
 * (save_menu_help_message_index, card_menu_set_help_text), calls menu_sound_play(3) and moves to state 0x0B. Otherwise
 * it moves the cursor (card_menu_draw_mode_sprites) and reads the pad flags. 0x200 hides the panels of
 * displays 7 to 13, sends the seven slot panels out (card_menu_slot_row_moves) and moves to state
 * 0x0C. 0x100 hides displays 7 to 13; when loading (+0x01 == 1) it accepts only a slot
 * holding a save (kind 1), and when saving it copies save_header_selection (date_stamp_now) to
 * +0x1EA, stores the play time (play_time_read) in the payload and the image, and accepts
 * by the slot's kind (0 as a new save, 1/2/4 as an overwrite; 3 is refused). An
 * accepted slot sends the other slot panels out, creates displays 5 and 6 if they are
 * missing (save_display_create_titled_box_task), shows them and moves to state 0x0E; a refused one calls
 * menu_sound_play(3). 0x400 moves to state 0x1E; no flag calls card_menu_move_slot_cursor(0x0A).
 *
 * With --save-files (decision 0032) it first notes that the list is up (card_menu_choose_channel
 * then reads B as leaving the menu), and with no flag L or R (or left and right) turns the
 * list's page: the page's files are scanned at once (save_files_scan_page) and the rows show
 * them, the cursor staying on its row.
 */

/* A display task's panel record: slot 1, retail +0x28. */

/*
 * --save-files (decision 0032): the list's new page is scanned at once, by the scan task
 * the list opened with (memory_card_create_scan_task, memory_card_scan_slot), run to its
 * end here; the rows draw from the slot records it rewrites, so they change in place.
 */
static void save_files_scan_page(Object *object)
{
    SkiesTask *scan = memory_card_create_scan_task((CardMenuProbeThenScanObject *)object);
    int steps;

    object->payload->resources[16] = GUEST(scan);
    for (steps = 0; steps < 64 && (scan->flags & 0x40) == 0; steps++) {
        memory_card_scan_slot(scan);
    }
}

void card_menu_probe_then_slot_choice(Object *object)
{
    int result;
    u8 index;

    if (skies_save_files) {
        skies_save_files_set_list_shown(); /* skies: --save-files, B now leaves the menu */
    }

    object->payload->slots[object->payload->record.current_mode] =
        memory_card_probe_status(object->payload->record.current_mode);

    if (object->payload->slots[object->payload->record.current_mode] != 0) {
        object->payload->record.state = 0;
        if (1.0f != *(f32 *)((u8 *)object->payload + 0x18)) {
            save_display_fade_create(object, 1);
        }
        panel_record_start_if_target_changed(DISPLAY_RECORD(object->payload->resources[1]), 6, 4,
                    -330.0f);
        panel_record_set_animation_state(DISPLAY_RECORD(object->payload->resources[1]), 0x0F, 0);
        index = save_menu_help_message_index(
            object->payload->record.current_mode,
            object->payload->slots[object->payload->record.current_mode]);
        card_menu_set_help_text(object, index);
        menu_sound_play(3);
        object->state = 0x0B;
        result = 0;
    } else {
        result = 1;
    }

    if (result != 0) {
        card_menu_draw_mode_sprites(object);

        if ((pad_record_table[0]->pressed & 0x200) != 0) {
            CARD_MENU_PROBE_THEN_SLOT_CHOICE_REMOVE_EXTRA_RESOURCES();
            CARD_MENU_PROBE_THEN_SLOT_CHOICE_ANIMATE_TABLE(0);
            object->state = 0x0C;
        } else if ((pad_record_table[0]->pressed & 0x100) != 0) {
            CARD_MENU_PROBE_THEN_SLOT_CHOICE_REMOVE_EXTRA_RESOURCES();

            if (object->payload->record.selection_mode == 1) {
                int kind;
                SelectionRecord *records = (SelectionRecord *)object->payload;
                kind = records[records->selected].kind;
                if (kind == 1 && skies_new_game_plus_refuses(records->selected)) {
                    kind = 0; /* skies: --new-game-plus, a save from before the story's end */
                }
                if (kind == 1) {
                    CARD_MENU_PROBE_THEN_SLOT_CHOICE_ANIMATE_TABLE(1);
                    menu_sound_play(2);
                    card_menu_set_help_text(object, 0x0E);
                    object->payload->record.action = 0;
                    CARD_MENU_PROBE_THEN_SLOT_CHOICE_ENSURE_SELECTION_RESOURCES();
                    object->state = 0x0E;
                } else {
                    menu_sound_play(3);
                }
            } else {
                int kind;
                int selection_resource;
                date_stamp_now(&save_header_selection);
                object->payload->saved.first = save_header_selection.first;
                object->payload->saved.values[0] = save_header_selection.values[0];
                object->payload->saved.values[1] = save_header_selection.values[1];
                object->payload->saved.values[2] = save_header_selection.values[2];
                object->payload->saved.values[3] = save_header_selection.values[3];
                object->payload->saved.values[4] = save_header_selection.values[4];
                object->payload->saved.values[5] = save_header_selection.values[5];
                selection_resource = play_time_read();
                object->payload->selection_resource = selection_resource;
                object->owner->selection_resource = selection_resource;

                {
                    SelectionRecord *records =
                        (SelectionRecord *)object->payload;
                    kind = records[records->selected].kind;
                }
                switch (kind) {
                case 0:
                    CARD_MENU_PROBE_THEN_SLOT_CHOICE_ANIMATE_TABLE(1);
                    object->payload->record.action = 0;
                    CARD_MENU_PROBE_THEN_SLOT_CHOICE_ENSURE_SELECTION_RESOURCES();
                    object->payload->record.state = 1;
                    card_menu_set_help_text(object, 6);
                    menu_sound_play(2);
                    object->state = 0x0E;
                    break;
                case 1:
                case 2:
                case 4:
                    CARD_MENU_PROBE_THEN_SLOT_CHOICE_ANIMATE_TABLE(1);
                    object->payload->record.action = 0;
                    CARD_MENU_PROBE_THEN_SLOT_CHOICE_ENSURE_SELECTION_RESOURCES();
                    object->payload->record.state = 2;
                    card_menu_set_help_text(object, 7);
                    menu_sound_play(2);
                    object->state = 0x0E;
                    break;
                case 3:
                    menu_sound_play(3);
                    break;
                }
            }
        } else if ((pad_record_table[0]->pressed & 0x400) != 0) {
            object->state = 0x1E;
        } else {
            if (skies_save_files_flip()) { /* skies: --save-files, L and R turn the page */
                save_files_scan_page(object);
                menu_sound_play(4);
            }
            ((void (*)(Object *, u8))card_menu_move_slot_cursor)(object, 0x0A);
        }
    }
}

/* --- 0x801A0B18: card menu: probe the channel's card until the panels settle --- */

/*
 * Departure from the decomp: the payload keeps its retail layout (card_menu.h), so display task
 * 1 at retail +0x210 is a guest address (guest.h), read through HOST(), where the decomp
 * read an 8-byte pointer and its view put the channel results (+0x25C) at host +0x260.
 * The display task has the host header (task.h); its panel record is slot 1 (retail
 * +0x28, host +0x30, set by save_display_create_task), where the decomp's `u8 pad[0x28]; void
 * *value_28` read slot 0 at host +0x28.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 (guest addresses), Decision 0009 (task header) and Decision 0016 (card
 * menu payload).
 *
 * It probes the card in the current channel (+0x04, memory_card_probe_status) into that channel's
 * +0x25C word. A non-zero status clears +0x09, calls save_display_fade_create(1) when +0x18 is not
 * lbl_8034B658, animates display 1's panel (panel_record_start_if_target_changed, panel_record_set_animation_state), shows the help
 * message for the status (save_menu_help_message_index, card_menu_set_help_text), calls menu_sound_play(3) and moves to
 * state 0x0B. A zero status moves to state 9 once no display's panel is animating
 * (card_menu_any_display_animating).
 */

/* A display task's panel record: slot 1, retail +0x28. */

void card_menu_probe_until_settled(CardMenuProbeWhenSettledObject *object) {
    int result;
    u8 index;

    object->payload_24->slot_25C[object->payload_24->mode_04] =
        memory_card_probe_status(object->payload_24->mode_04);

    if (object->payload_24->slot_25C[object->payload_24->mode_04] != 0) {
        object->payload_24->state_09 = 0;
        if (1.0f != object->payload_24->value_18) {
            save_display_fade_create(object, 1);
        }
        panel_record_start_if_target_changed(DISPLAY_RECORD(object->payload_24->interpolator_210), 6, 4,
                    -330.0f);
        panel_record_set_animation_state(DISPLAY_RECORD(object->payload_24->interpolator_210), 0xF, 0);
        index = save_menu_help_message_index(
            object->payload_24->mode_04,
            object->payload_24->slot_25C[object->payload_24->mode_04]);
        card_menu_set_help_text(object, index);
        menu_sound_play(3);
        object->state_19 = 0x0B;
        result = 0;
    } else {
        result = 1;
    }

    if (result != 0 && card_menu_any_display_animating(object) == 0) {
        object->state_19 = 9;
    }
}

/* --- 0x801A0C3C: card menu: act on the finished card scan --- */

/*
 * Departure from the decomp: the payload keeps its retail layout (card_menu.h). Its +0x14 is the s32 count of
 * slots found, which the decomp declared `void *` and so read eight bytes at host +0x18
 * (the window scale and progress floats); display task 1 at retail +0x210 is a guest
 * address (guest.h), read through HOST(), where the decomp read an 8-byte pointer at
 * host +0x218 and then the scan flag +0x250, the channel results +0x25C and the byte
 * +0x26C at host +0x25C, +0x268 and +0x278. The display task has the host header
 * (task.h); its panel record is slot 1 (retail +0x28, host +0x30, set by save_display_create_task),
 * where the decomp's `u8 pad[0x28]; void *value_28` read slot 0 at host +0x28.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 (guest addresses), Decision 0009 (task header) and Decision 0016 (card
 * menu payload).
 *
 * Once the scan is complete (+0x250) it takes one of four ways, each of which animates
 * display 1's panel (panel_record_start_if_target_changed, panel_record_set_animation_state) and calls save_display_fade_create(1). A non-zero
 * status in the current channel's +0x25C word calls menu_sound_play(3), shows the help
 * message for it (save_menu_help_message_index, card_menu_set_help_text) and moves to state 0x17. Loading (+0x01 ==
 * 1) runs card_menu_file_list_entry and card_menu_show_slot_rows(0), clears +0x09 and moves to state 8; saving with
 * slots found (+0x14) shows message 5, runs card_menu_show_slot_rows(0), clears +0x09 and moves to
 * state 8. Otherwise it sets the channel's status to 6, shows its message, sets +0x26C
 * to 3, calls menu_sound_play(3) and moves to state 0x0B.
 */

/* A display task's panel record: slot 1, retail +0x28. */

void card_menu_act_on_scan(CardMenuActOnScanObject *object) {
    int index;

    if (object->state->field_250 != 0) {
        if (object->state->slot_25C[object->state->mode_04] != 0) {
            menu_sound_play(3);
            panel_record_start_if_target_changed(DISPLAY_RECORD(object->state->interpolator_210), 6, 4,
                        -330.0f);
            panel_record_set_animation_state(DISPLAY_RECORD(object->state->interpolator_210), 0xF, 0);
            save_display_fade_create(object, 1);
            index = save_menu_help_message_index(
                object->state->mode_04,
                object->state->slot_25C[object->state->mode_04]);
            card_menu_set_help_text(object, index);
            object->state_19 = 0x17;
        } else if (object->state->state_01 == 1) {
            card_menu_file_list_entry(object);
            card_menu_show_slot_rows(object, 0);
            save_display_fade_create(object, 1);
            panel_record_start_if_target_changed(DISPLAY_RECORD(object->state->interpolator_210), 6, 4,
                        -330.0f);
            panel_record_set_animation_state(DISPLAY_RECORD(object->state->interpolator_210), 0xF, 0);
            object->state->state_09 = 0;
            object->state_19 = 8;
        } else if (object->state->field_14 != 0) {
            card_menu_set_help_text(object, 5);
            card_menu_show_slot_rows(object, 0);
            object->state->state_09 = 0;
            save_display_fade_create(object, 1);
            panel_record_start_if_target_changed(DISPLAY_RECORD(object->state->interpolator_210), 6, 4,
                        -330.0f);
            panel_record_set_animation_state(DISPLAY_RECORD(object->state->interpolator_210), 0xF, 0);
            object->state_19 = 8;
        } else {
            object->state->slot_25C[object->state->mode_04] = 6;
            card_menu_set_help_text(
                object,
                save_menu_help_message_index(object->state->mode_04,
                            object->state->slot_25C[object->state->mode_04]));
            object->state->field_26C = 3;
            menu_sound_play(3);
            save_display_fade_create(object, 1);
            panel_record_start_if_target_changed(DISPLAY_RECORD(object->state->interpolator_210), 6, 4,
                        -330.0f);
            panel_record_set_animation_state(DISPLAY_RECORD(object->state->interpolator_210), 0xF, 0);
            object->state_19 = 0x0B;
        }
    }
}

/* --- 0x801A0E7C: card menu: probe the channel's card, then start the scan --- */

/*
 * Departure from the decomp: the payload keeps its retail layout (card_menu.h), so display task 1
 * at retail +0x210 and the scan task at +0x24C are guest addresses (guest.h), read
 * through HOST() and stored with GUEST(); the decomp read eight bytes for display 1,
 * stored the scan task's eight bytes at host +0x250 (over the scan-complete flag) and
 * put the channel results (+0x25C) at host +0x264. The display task has the host header
 * (task.h); its panel record is slot 1 (retail +0x28, host +0x30, set by save_display_create_task),
 * where the decomp's `u8 pad[0x28]; void *value_28` read slot 0 at host +0x28.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 (guest addresses), Decision 0009 (task header) and Decision 0016 (card
 * menu payload).
 *
 * It probes the card in the current channel (+0x04, memory_card_probe_status) into that channel's
 * +0x25C word. A non-zero status clears +0x09, calls save_display_fade_create(1) when +0x18 is not
 * lbl_8034B658, animates display 1's panel (panel_record_start_if_target_changed, panel_record_set_animation_state), shows the help
 * message for the status (save_menu_help_message_index, card_menu_set_help_text), calls menu_sound_play(3) and moves to
 * state 0x0B. A zero status, once no display's panel is animating (card_menu_any_display_animating), shows
 * message 0x11, clears +0x05 to +0x07, starts the card scan task (memory_card_create_scan_task) into
 * +0x24C and moves to state 7.
 */

/* A display task's panel record: slot 1, retail +0x28. */

void card_menu_probe_then_scan(CardMenuProbeThenScanObject *object) {
    int result;
    u8 index;

    object->payload_24->slot_25C[object->payload_24->mode_04] =
        memory_card_probe_status(object->payload_24->mode_04);

    if (object->payload_24->slot_25C[object->payload_24->mode_04] != 0) {
        object->payload_24->state_09 = 0;
        if (1.0f != object->payload_24->value_18) {
            save_display_fade_create(object, 1);
        }
        panel_record_start_if_target_changed(DISPLAY_RECORD(object->payload_24->interpolator_210), 6, 4,
                    -330.0f);
        panel_record_set_animation_state(DISPLAY_RECORD(object->payload_24->interpolator_210), 0xF, 0);
        index = save_menu_help_message_index(
            object->payload_24->mode_04,
            object->payload_24->slot_25C[object->payload_24->mode_04]);
        card_menu_set_help_text(object, index);
        menu_sound_play(3);
        object->state_19 = 0x0B;
        result = 0;
    } else {
        result = 1;
    }

    if (result != 0 && card_menu_any_display_animating(object) == 0) {
        card_menu_set_help_text(object, 0x11);
        object->payload_24->state_07 = 0;
        object->payload_24->state_05 = 0;
        object->payload_24->state_06 = 0;
        object->payload_24->field_24C = GUEST(memory_card_create_scan_task(object));
        object->state_19 = 7;
    }
}

/* --- 0x801A0FD8: save menu card probe --- */

/*
 * Departure from the decomp: the payload keeps its retail layout (card_menu.h), so display
 * tasks 1 and 4 at retail +0x210 and +0x21C are guest addresses (guest.h), read through
 * HOST(), where the decomp read 8-byte pointers at host +0x210 and +0x220 (the words
 * of displays 5 and 6) and put the channel results (+0x25C) at host +0x264. Each
 * display task has the host header (task.h): its state stays at +0x19 and its panel
 * record is slot 1 (retail +0x28, host +0x30, set by save_display_create_task and its siblings),
 * where the decomp's view read slot 0 at host +0x28; the record's +0x54 halfword is the
 * frame mode save_display_create_task clears and save_display_frame_task reads. panel_record_start_y_move is declared with its
 * own parameter list, in its order (target, duration, target id, value); the decomp's
 * list put the float before the last integer, which only the PowerPC and the System V /
 * AAPCS64 split of integer and float registers forgive. The call passes the same
 * values (duration 3, target id 4).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 (guest addresses), Decision 0009 (task header) and Decision 0016 (card
 * menu payload).
 *
 * It probes the card in the current channel (+0x04, memory_card_probe_status) into that channel's
 * +0x25C word. A non-zero status clears +0x09, calls save_display_fade_create(1) when +0x18 is not
 * lbl_8034B658, animates display 1's panel (panel_record_start_if_target_changed, panel_record_set_animation_state), shows the help
 * message for the status (save_menu_help_message_index, card_menu_set_help_text), calls menu_sound_play(3) and moves to
 * state 0x0B. A zero status, once no display's panel is animating (card_menu_any_display_animating) and the
 * channel is 0 or 1, moves display 4's panel (panel_record_start_y_move) when the channel is 1, puts
 * display 1 in state 1 with its panel's +0x54 set to 1, sets +0x1C to lbl_8034B65C,
 * moves display 1's panel (panel_record_start_transition), calls save_display_fade_create(0) and moves to state 6.
 */

/* A display task's panel record: slot 1, retail +0x28. */

/*
 * save_menu_card_probe: save menu: probes the channel's memory card, then opens the slot list.
 *
 * Game: the save/load screen checking the card in the chosen slot before listing its files.
 * In: object (the card menu payload, retail layout: channel +0x04, display tasks at +0x210 and
 *   +0x21C, results at +0x25C).
 * Out: nothing.
 * Side effects: probes the card (memory_card_probe_status); on an error shows the help message and goes to
 *   state 0x0B; otherwise animates display 1's panel (and display 4's for channel 1) and goes to
 *   state 6.
 * Confirmed: read from code; its panel record is slot 1 (host +0x30), a mistake three of four
 *   override batches made and the fourth caught (PR #46; the development notes
 *   "Slot 1 taken for slot 0").
 */
void save_menu_card_probe(SaveMenuCardProbeObject *object) {
    int result;
    u8 index;

    object->payload_24->slot_25C[object->payload_24->mode_04] =
        memory_card_probe_status(object->payload_24->mode_04);

    if (object->payload_24->slot_25C[object->payload_24->mode_04] != 0) {
        object->payload_24->state_09 = 0;
        if (1.0f != object->payload_24->value_18) {
            save_display_fade_create(object, 1);
        }
        panel_record_start_if_target_changed(DISPLAY_RECORD(object->payload_24->interpolator_210), 6, 4,
                    -330.0f);
        panel_record_set_animation_state(DISPLAY_RECORD(object->payload_24->interpolator_210), 0xF, 0);
        index = save_menu_help_message_index(
            object->payload_24->mode_04,
            object->payload_24->slot_25C[object->payload_24->mode_04]);
        card_menu_set_help_text(object, index);
        menu_sound_play(3);
        object->state_19 = 0x0B;
        result = 0;
    } else {
        result = 1;
    }

    if (result != 0 && card_menu_any_display_animating(object) == 0 &&
        object->payload_24->mode_04 < 2) {
        if (object->payload_24->mode_04 == 1) {
            ((void (*)(void *, u16, u16, f32))panel_record_start_y_move)(DISPLAY_RECORD(object->payload_24->interpolator_21C), 3,
                        4, 100.0f);
            panel_record_set_animation_state(DISPLAY_RECORD(object->payload_24->interpolator_21C), 0xF,
                        0);
        }
        ((SkiesTask *)HOST(object->payload_24->interpolator_210))->state = 1;
        ((CardMenuConfirmSaveOrLoadTarget *)DISPLAY_RECORD(object->payload_24->interpolator_210))
            ->field_54 = 1;
        object->payload_24->value_1C = 0.0f;
        panel_record_start_transition(DISPLAY_RECORD(object->payload_24->interpolator_210), 6, 4,
                    160.0f);
        panel_record_set_animation_state(DISPLAY_RECORD(object->payload_24->interpolator_210), 0xF, 0);
        save_display_fade_create(object, 0);
        object->state_19 = 6;
    }
}

/* --- 0x801A11B0: card menu: choose a card channel --- */

/*
 * Departure from the decomp: the
 * payload keeps its retail layout (card_menu.h), so display tasks 3 and 4 at retail
 * +0x218 and +0x21C are guest addresses (guest.h), read through HOST(), where the
 * decomp read 8-byte pointers at host +0x218 and +0x220 and then the channel results
 * +0x25C/+0x260 at host +0x264/+0x268. Each display task has the host header (task.h);
 * its panel record is slot 1 (retail +0x28, host +0x30, set by save_display_create_choice_box_task), where the
 * decomp's `u8 pad[0x28]; void *handle_28` read slot 0 at host +0x28.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 (guest addresses), Decision 0009 (task header) and Decision 0016 (card
 * menu payload).
 *
 * It calls save_display_fade_create(1) when +0x18 is not lbl_8034B658 and returns while a display's
 * panel is animating (card_menu_any_display_animating). When card_channel_records's +0x14 and +0x64 are both 0 it
 * probes both channels (memory_card_probe_status) into +0x25C/+0x260, keeps the previous count in
 * +0x03 and counts the channels whose status is not 1 into +0x02. Input 4 or 5
 * (menu_input_fires) toggles the cursor (+0x04) with menu_sound_play(4) when both channels
 * count, and returns. Pad flag 0x100 calls menu_sound_play(3) when no channel counts;
 * with the cursor on a channel it calls menu_sound_play(2), marks that channel's panel
 * (panel_record_set_animation_state 0x14), sends the other out (panel_record_start_transition, panel_record_set_animation_state), shows message
 * 0x11 and moves to state 5; with the cursor at 2 it does what 0x200 does: marks both
 * panels and moves to state 0x1C. 0x400 moves to state 0x1E. With no flag it runs
 * card_menu_highlight_slot_buttons and shows message 1 (saving) or 11 (loading) when a channel counts, else
 * 4.
 *
 * With --save-files (decision 0032) the port answers for the player: slot A on the
 * first visit, as if A were pressed on it, and B once its list has been shown, so B on
 * the list leaves the menu instead of asking for a card again.
 */

/* A display task's panel record: slot 1, retail +0x28. */

static inline u8 select_value(CardMenuChooseChannelInner *inner)
{
    u8 value = 11;

    if (inner->type == 0) {
        value = 1;
    }
    return value;
}

void card_menu_choose_channel(CardMenuChooseChannelObject *object)
{
    int value;
    u32 flags;

    if (1.0f != object->inner_24->value_18) {
        save_display_fade_create(object, 1);
    }
    if (card_menu_any_display_animating(object) != 0) {
        return;
    }
    if (card_channel_records.field_14 == 0 && card_channel_records.field_64 == 0) {
        object->inner_24->resource_a = memory_card_probe_status(0);
        object->inner_24->resource_b = memory_card_probe_status(1);
        object->inner_24->previous_state = object->inner_24->state;
        object->inner_24->state = 0;
        if (object->inner_24->resource_a != 1) {
            object->inner_24->state++;
        }
        if (object->inner_24->resource_b != 1) {
            object->inner_24->state++;
        }
    }
    if (skies_save_files) {
        /* skies: --save-files (decision 0032) answers the card question itself: slot A,
         * as A on its button would, and B when the player comes back from its list, which
         * closes the menu as B on this screen does. */
        object->inner_24->cursor = 0;
        flags = skies_save_files_list_shown() ? 0x200 : 0x100;
    } else {
    if (((int (*)(void *, int))menu_input_fires)(0, 4) != 0 || ((int (*)(void *, int))menu_input_fires)(0, 5) != 0) {
        if (object->inner_24->state == 2) {
            menu_sound_play(4);
            object->inner_24->cursor++;
            object->inner_24->cursor &= 1;
        }
        return;
    }
    flags = pad_record_table[0]->pressed;
    }
    if ((flags & 0x100) != 0) {
        if (object->inner_24->state == 0) {
            menu_sound_play(3);
            return;
        }
        if (object->inner_24->cursor != 2) {
            menu_sound_play(2);
            if (object->inner_24->cursor == 0) {
                ((void (*)(void *, int, int))panel_record_set_animation_state)(DISPLAY_RECORD(object->inner_24->left_218), 0x14, 0);
                panel_record_start_transition(DISPLAY_RECORD(object->inner_24->right_21C), 6, 5, -340.0f);
                ((void (*)(void *, int, int))panel_record_set_animation_state)(DISPLAY_RECORD(object->inner_24->right_21C), 0xF, 0);
            } else {
                panel_record_start_transition(DISPLAY_RECORD(object->inner_24->left_218), 6, 5, -340.0f);
                ((void (*)(void *, int, int))panel_record_set_animation_state)(DISPLAY_RECORD(object->inner_24->left_218), 0xF, 0);
                ((void (*)(void *, int, int))panel_record_set_animation_state)(DISPLAY_RECORD(object->inner_24->right_21C), 0x14, 0);
            }
            card_menu_set_help_text(object, 0x11);
            object->state_19 = 5;
            return;
        }
        goto close_menu;
    }
    if ((flags & 0x200) != 0) {
    close_menu:
        ((void (*)(void *, int, int))panel_record_set_animation_state)(DISPLAY_RECORD(object->inner_24->left_218), 0x14, 0);
        ((void (*)(void *, int, int))panel_record_set_animation_state)(DISPLAY_RECORD(object->inner_24->right_21C), 0x14, 0);
        object->state_19 = 0x1C;
        return;
    }
    if ((flags & 0x400) != 0) {
        object->state_19 = 0x1E;
        return;
    }
    card_menu_highlight_slot_buttons(object);
    if (object->inner_24->state != 0) {
        value = select_value(object->inner_24);
    } else {
        value = 4;
    }
    card_menu_set_help_text(object, value);
}

/* --- 0x801A1494: card menu state: look for memory cards --- */

static inline int card_menu_state_probe_cards_select_value(CardMenuStateProbeCardsInner *inner) {
    int value = 11;

    if (inner->type == 0) {
        value = 1;
    }
    return value;
}

/*
 * card_menu_state_probe_cards: card menu state: look for memory cards.
 *
 * Game: while the card library is idle, probes both slots and counts those that are not "no card";
 *   shows "no card" help (4) when there are none, otherwise help 1 or 11. Moves to state 4 once
 *   the windows settle or A is pressed, or to state 30 on the 0x400 button. One entry of the card
 *   menu state table card_menu_states.
 * In: self (the card menu task).
 * Out: none.
 * Side effects: calls memory_card_probe_status for both slots, writes the menu record's probe
 *   results and count, sets the help text and the state.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void card_menu_state_probe_cards(CardMenuStateProbeCardsObject *object) {
    int value;

    if (card_menu_any_display_animating(object) == 0 || (pad_record_table[0]->pressed & 0x100) != 0) {
        card_menu_finish_animations(object);
        object->state_19 = 4;
    } else if ((pad_record_table[0]->pressed & 0x400) != 0) {
        object->state_19 = 30;
    }

    if (card_channel_records.field_14 == 0 && card_channel_records.field_64 == 0) {
        object->inner_24->resource_a = ((s32 (*)(int))memory_card_probe_status)(0);
        object->inner_24->resource_b = ((s32 (*)(int))memory_card_probe_status)(1);

        object->inner_24->previous_state = object->inner_24->state;
        object->inner_24->state = 0;
        if (object->inner_24->resource_a != 1) {
            object->inner_24->state++;
        }
        if (object->inner_24->resource_b != 1) {
            object->inner_24->state++;
        }
    }

    if (object->inner_24->state != 0) {
        value = card_menu_state_probe_cards_select_value(object->inner_24);
    } else {
        value = 4;
    }
    card_menu_set_help_text(object, value);
}

/* --- 0x801A15CC: card menu: build the channel screen --- */

/*
 * Departure from the decomp: the
 * payload keeps its retail layout (card_menu.h), so display tasks 0 to 4 at retail
 * +0x20C to +0x21C are guest addresses (guest.h), stored with GUEST() and read through
 * HOST(); the decomp's five 8-byte pointers started at host +0x210 and ran to +0x238,
 * which put the channel results +0x25C/+0x260 at host +0x274/+0x278, past the 0x270-byte
 * block. Each display task has the host header (task.h); its panel record is slot 1
 * (retail +0x28, host +0x30, set by save_display_create_sibling_task, save_display_create_three_item_task, save_display_create_choice_box_task and
 * save_display_create_task), where the decomp's `u8 pad[0x28]; Record *record_28` read slot 0 at
 * host +0x28. The creators are declared to return the task (SkiesTask).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 (guest addresses), Decision 0009 (task header) and Decision 0016 (card
 * menu payload).
 *
 * When screen_fading is 0 it creates display 0 (save_display_create_sibling_task) and moves its panel in
 * (panel_record_start_two_axis, panel_record_set_animation_state), display 2 (save_display_create_three_item_task, by whether +0x01 is 1), and
 * displays 3 and 4 for the two channels (save_display_create_choice_box_task), moving each panel in
 * (panel_record_start_transition, panel_record_set_animation_state), then display 1 (save_display_create_task). When card_channel_records's +0x14
 * and +0x64 are both 0 it probes both channels (memory_card_probe_status) into +0x25C/+0x260, keeps
 * the previous count in +0x03 and counts the channels whose status is not 1 into +0x02.
 * The cursor (+0x04) starts on the first channel whose status is 0, else 2 with
 * message 4; otherwise the message is 1 (saving) or 11 (loading). It shows the message
 * (card_menu_set_help_text) and moves to state 3.
 */

/* A display task's panel record: slot 1, retail +0x28. */

void card_menu_build_channel_screen(CardMenuBuildChannelScreenObject *object) {
    int action;

    if (screen_fading == 0) {
        object->inner_24->resource_20c = GUEST(save_display_create_sibling_task(object));
        panel_record_start_two_axis(DISPLAY_RECORD(object->inner_24->resource_20c), 6, 4,
                    24.0f, 384.0f);
        ((void (*)(s16 *, s16, s16))panel_record_set_animation_state)((s16 *)DISPLAY_RECORD(object->inner_24->resource_20c), 15, 0);

        object->inner_24->resource_214 = GUEST(save_display_create_three_item_task(object, object->inner_24->type == 1));
        ((void (*)(CardMenuBuildChannelScreenRecord *, u16, s16, f32))panel_record_start_transition)(DISPLAY_RECORD(object->inner_24->resource_214), 6, -1,
                    -8.0f);
        ((void (*)(s16 *, s16, s16))panel_record_set_animation_state)((s16 *)DISPLAY_RECORD(object->inner_24->resource_214), 15, 0);

        object->inner_24->resource_218 = GUEST(save_display_create_choice_box_task(object, 0));
        ((void (*)(CardMenuBuildChannelScreenRecord *, u16, s16, f32))panel_record_start_transition)(DISPLAY_RECORD(object->inner_24->resource_218), 6, 4, -8.0f);
        ((void (*)(s16 *, s16, s16))panel_record_set_animation_state)((s16 *)DISPLAY_RECORD(object->inner_24->resource_218), 15, 2);

        object->inner_24->resource_21c = GUEST(save_display_create_choice_box_task(object, 1));
        ((void (*)(CardMenuBuildChannelScreenRecord *, u16, s16, f32))panel_record_start_transition)(DISPLAY_RECORD(object->inner_24->resource_21c), 6, 4, -8.0f);
        ((void (*)(s16 *, s16, s16))panel_record_set_animation_state)((s16 *)DISPLAY_RECORD(object->inner_24->resource_21c), 15, 4);

        object->inner_24->resource_210 = GUEST(save_display_create_task(object));

        if ((*(SaveMenuGlobal *)&card_channel_records).field_14 == 0 && (*(SaveMenuGlobal *)&card_channel_records).field_64 == 0) {
            object->inner_24->resource_a = ((s32 (*)(s32))memory_card_probe_status)(0);
            object->inner_24->resource_b = ((s32 (*)(s32))memory_card_probe_status)(1);
            object->inner_24->previous_state = object->inner_24->state;
            object->inner_24->state = 0;
            if (object->inner_24->resource_a != 1) {
                object->inner_24->state++;
            }
            if (object->inner_24->resource_b != 1) {
                object->inner_24->state++;
            }
        }

        action = object->inner_24->type == 0 ? 1 : 11;
        if (object->inner_24->resource_a == 0) {
            object->inner_24->command = 0;
        } else if (object->inner_24->resource_b == 0) {
            object->inner_24->command = 1;
        } else {
            object->inner_24->command = 2;
            action = 4;
        }
        card_menu_set_help_text(object, action);
        object->state_19 = 3;
    }
}

/* --- 0x801A1834: card menu state 1: load the menu's resources and open it --- */

/*
 * Departure from the decomp: the backdrop task save_display_backdrop_create returns is stored in the
 * payload's retail +0x208 word as a guest address (card_menu.h), where the decomp's
 * view stored an 8-byte host pointer over +0x208..+0x20F, the backdrop word and
 * display 0. The payload is task slot 0, at host +0x28 (task.h), where the decomp's
 * `u8 pad_1A[0x0A]; Inner *inner_24` already put it.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 (guest addresses), Decision 0009 (task header) and Decision 0016
 * (card menu payload).
 *
 * In load mode it waits while the fade flag screen_fading is set. It loads the menu's
 * resident files (save_menu_load_resident_files), calls capture_find_or_setup_texture(0) in load mode when the payload's
 * +0x00 is 0, and calls save_menu_load_shared_resources. In save mode it loads the location file
 * (card_menu_load_location_file) when the location (+0x10) is 60 or above and builds the save image
 * (card_menu_build_save_image). Then it creates the backdrop task, restarts the fades (menu_input_repeat_reset,
 * fade_restart_with_idle_dimmer, fade_set_black_now, then a fade from black, fade_start_from_black) and moves to state 2.
 */

void card_menu_state_load_resources(CardMenuStateLoadResourcesObject *object) {
    CardMenuStateLoadResourcesInner *inner = object->inner_24;

    if (inner->mode == 1 && screen_fading != 0) {
        return;
    }

    save_menu_load_resident_files(inner);

    inner = object->inner_24;
    if (inner->mode == 1 && inner->command == 0) {
        capture_find_or_setup_texture(0);
    }

    save_menu_load_shared_resources();

    inner = object->inner_24;
    if (inner->mode == 0) {
        if (inner->value_10 >= 60) {
            card_menu_load_location_file(object);
        }
        card_menu_build_save_image(object);
    }

    object->inner_24->resource_208 = GUEST(save_display_backdrop_create(object));
    menu_input_repeat_reset();
    fade_restart_with_idle_dimmer();
    fade_set_black_now();
    fade_start_from_black(8.0f);
    object->state_19 = 2;
}

/* --- 0x801A18FC: save menu state 0 --- */

/*
 * Departure from the decomp: the menu's payload is
 * task slot 0, at host +0x28 (task.h), where the decomp read eight bytes at its retail
 * +0x24 and crashed on the half-pointer. The payload keeps retail layout (card_menu.h).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009 (task header) and Decision 0016 (card menu payload).
 *
 * Opened from the title screen (mode 1) it starts the fade-in (fade_start_to_black); otherwise
 * it pauses the field (menu_save_field_view) and sets the payload's +0x02 to 0xFF. Either way the
 * menu moves to state 1.
 */

/*
 * save_menu_state0: save menu (the card menu) state 0.
 *
 * Game: the first frame of the save/load screen: from the title screen (mode 1) it starts the
 *   fade-in; from the field it pauses the field.
 * In: object (the menu task; slot 0 at host +0x28 is the 0x270-byte payload).
 * Out: nothing.
 * Side effects: fade_start_to_black fade or menu_save_field_view pause with payload +0x02 = 0xFF; state 1.
 * Confirmed: the save menu crashed as it opened (SIGSEGV here reading the payload at retail
 *   +0x24), found from the macOS crash report; fixed in PR #46 (the development notes;
 *   the development notes "A run that dies without a log line").
 */
void save_menu_state0(void *object) {
    CardMenu *menu = CARD_MENU(object);

    if (menu->mode_01 == 1) {
        fade_start_to_black(8.0f);
    } else {
        menu_save_field_view();
        CARD_MENU(object)->unknown_02 = 0xFF;
    }

    ((SkiesTask *)object)->state = 1;
}

/* --- 0x801A1958: move the card menu's slot cursor --- */

#define ROW(task, i) ((Resource *)HOST((task)->state->resources[i]))

/*
 * Departure from the decomp: the seven
 * visible slot rows are displays 7..13 of the payload (card_menu.h), guest addresses
 * at retail +0x228 + 4i read through HOST(); the decomp's view declared them 8-byte
 * pointers at an 8-byte stride from host +0x228, reading two words as one pointer and
 * running past the displays. A row's panel record is its task's slot 1 (retail
 * +0x28), at host +0x30 (task.h), where the decomp's `u8 pad_00[0x28]` view read slot
 * 0. The menu's payload is task slot 0, where `u8 pad_1A[0xA]; State *state` put it.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 (guest addresses), Decision 0009 (task header) and Decision 0016
 * (card menu payload); Decision 0013 (8- and 16-bit parameters).
 *
 * Up and down (menu_input_fires inputs 4 and 5) move the cursor (+0x05) among three rows
 * and, at an edge, scroll the list (+0x06, 0..4) by one row height: each row eases to
 * its new y over 6 frames (panel_record_start_y_move) and replays animation 15 (panel_record_set_animation_state); a
 * scroll sets the task's state to `mode`. Each move plays sound 4 (menu_sound_play). It
 * then stores the selected slot (+0x07) and sets the help text (card_menu_set_help_text): in load
 * mode (+0x01 is 1) 13 for a slot of status 2 or 4 and 12 otherwise, else 5.
 */

/* Row i's task. */

/* Caller-side prototypes as retail compiles them: the target id is passed
 * sign-extended (-1) and the action unmasked; the callees read the low bits. */

/* Shift the seven visible rows down by one row height. */
static inline void scroll_rows_up(Task *task)
{
    int i;

    for (i = 0; i < 7; ++i) {
        Record *record = ROW(task, i)->record;

        ((void (*)(Record *, u16, s16, f32))panel_record_start_y_move)(record, 6, -1, 110.0f + record->y);
        ((void (*)(Record *, s16, s16))panel_record_set_animation_state)(ROW(task, i)->record, 15, 0);
    }
}

/* Shift the seven visible rows up by one row height. */
static inline void scroll_rows_down(Task *task)
{
    int i;

    for (i = 0; i < 7; ++i) {
        Record *record = ROW(task, i)->record;

        ((void (*)(Record *, u16, s16, f32))panel_record_start_y_move)(record, 6, -1, record->y - 110.0f);
        ((void (*)(Record *, s16, s16))panel_record_set_animation_state)(ROW(task, i)->record, 15, 0);
    }
}

void card_menu_move_slot_cursor(Task *task, int mode_wide)
{
    u8 mode = (u8)mode_wide; /* narrowed on entry, as on PowerPC */
    int action;

    if (menu_input_fires(0, 4)) {
        if (task->state->selection == 0) {
            if (task->state->first != 0) {
                --task->state->first;
                scroll_rows_up(task);
                ((void * (*)(s16))menu_sound_play)(4);
                task->mode = mode;
            }
        } else {
            ((void * (*)(s16))menu_sound_play)(4);
            --task->state->selection;
        }
    } else if (menu_input_fires(0, 5)) {
        if (task->state->selection == 2) {
            if (task->state->first != 4) {
                ++task->state->first;
                scroll_rows_down(task);
                ((void * (*)(s16))menu_sound_play)(4);
                task->mode = mode;
            }
        } else {
            ((void * (*)(s16))menu_sound_play)(4);
            ++task->state->selection;
        }
    }

    task->state->absolute = task->state->selection + task->state->first;
    if (task->state->mode == 1) {
        switch (task->state->slots[task->state->absolute].status) {
        case 2:
        case 4:
            action = 13;
            break;
        default:
            action = 12;
            break;
        }
    } else {
        action = 5;
    }
    card_menu_set_help_text(task, action);
}

/* --- 0x801A1B98: show the card menu's slot rows --- */

#define PART(object, k) ((CardMenuShowSlotRowsPart *)HOST((object)->payload_24->parts_20C[k]))

/*
 * Departure from the decomp: the rows
 * are display tasks the payload names by retail word (card_menu.h): display k is a
 * guest address at retail +0x20C + 4k, stored with GUEST() when save_display_slot_row_create creates it
 * and read through HOST(); the decomp's view declared them 8-byte pointers at an
 * 8-byte stride from host +0x210, past the payload's words. A row's panel record
 * is its task's slot 1 (retail +0x28), at host +0x30 (task.h), where the decomp's
 * `u8 pad_00[0x28]` view read slot 0. The menu's payload is task slot 0.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 (guest addresses), Decision 0009 (task header) and Decision 0016
 * (card menu payload); Decision 0013 (8- and 16-bit parameters).
 *
 * For each of the seven rows in card_menu_slot_row_moves (display index, kind, then animations),
 * creates the row's task (save_display_slot_row_create) when its display is empty, placing it at
 * card_menu_slot_row_positions shifted by 4 - the first visible slot (+0x06; the top visible
 * row is always at card_menu_slot_row_positions[4]); then eases it in over 6 frames
 * (panel_record_start_transition) and plays its animation: column 2 for mode 0, column 4 otherwise,
 * where the selected row (+0x07) is skipped.
 */

/* Display k's task. */

void card_menu_show_slot_rows(CardMenuShowSlotRowsObject *object, int mode_wide)
{
    u8 mode = (u8)mode_wide; /* narrowed on entry, as on PowerPC */
    int offset = 4 - object->payload_24->count_06;

    if (mode == 0) {
        const f32 *position = card_menu_slot_row_positions + offset;
        int i;
        for (i = 0; i < 7; i++) {
            if (object->payload_24->parts_20C[card_menu_slot_row_moves[i][0]] == 0) {
                object->payload_24->parts_20C[card_menu_slot_row_moves[i][0]] = GUEST(save_display_slot_row_create(object, (u8)card_menu_slot_row_moves[i][1]));
                PART(object, card_menu_slot_row_moves[i][0])->value_28->x_08 = PART(object, card_menu_slot_row_moves[i][0])->value_28->y_10 = position[i];
            }
            ((void (*)(CardMenuShowSlotRowsValue *, u16, s16, f32))panel_record_start_transition)(PART(object, card_menu_slot_row_moves[i][0])->value_28, 6, 4, 336.0f);
            panel_record_set_animation_state(PART(object, card_menu_slot_row_moves[i][0])->value_28, 15, card_menu_slot_row_moves[i][2]);
        }
    } else {
        const f32 *position = card_menu_slot_row_positions + offset;
        int i;
        for (i = 0; i < 7; i++) {
            if (i != object->payload_24->selected_07) {
                if (object->payload_24->parts_20C[card_menu_slot_row_moves[i][0]] == 0) {
                    object->payload_24->parts_20C[card_menu_slot_row_moves[i][0]] = GUEST(save_display_slot_row_create(object, (u8)card_menu_slot_row_moves[i][1]));
                    PART(object, card_menu_slot_row_moves[i][0])->value_28->x_08 = PART(object, card_menu_slot_row_moves[i][0])->value_28->y_10 = position[i];
                }
                ((void (*)(CardMenuShowSlotRowsValue *, u16, s16, f32))panel_record_start_transition)(PART(object, card_menu_slot_row_moves[i][0])->value_28, 6, 4, 336.0f);
                panel_record_set_animation_state(PART(object, card_menu_slot_row_moves[i][0])->value_28, 15, card_menu_slot_row_moves[i][4]);
            }
        }
    }
}

/* --- 0x801A1DB4: one save-file entry of the file list (0x2C bytes) --- */

/* One save-file entry of the file list (0x2C bytes). */

void card_menu_file_list_entry(SkiesTask *task) {
    DateStamp latest;
    DateStamp candidate;
    int i;
    int selected = 0;

    CARD_MENU(task)->list_first_06 = 0;
    CARD_MENU(task)->list_cursor_05 = 0;
    CARD_MENU(task)->slot_07 = 0;
    latest.year = 0;
    latest.month = latest.day = latest.hours = latest.minutes = latest.seconds = latest.day_of_week =
        latest.reserved = 0;
    for (i = 0; i < 7; i++) {
        CardMenuSlot *record = &CARD_MENU(task)->slots_20[i];
        if (record->status_00 == 1) {
            candidate.year = record->saved_12.year;
            candidate.month = record->saved_12.month;
            candidate.day = record->saved_12.day;
            candidate.hours = record->saved_12.hours;
            candidate.minutes = record->saved_12.minutes;
            candidate.seconds = record->saved_12.seconds;
            candidate.day_of_week = record->saved_12.day_of_week;
            candidate.reserved = 0;
            if (date_stamp_compare(&candidate, &latest) >= 0) {
                latest = candidate;
                selected = i;
            }
        }
    }
    /* Three rows are visible: the newest save opens as the top row, the list scrolled to it
     * (the rows above it are parked a row height above the window), until the list's end,
     * where the cursor moves down instead. */
    switch (selected) {
    case 0:
    default:
        CARD_MENU(task)->list_first_06 = 0;
        CARD_MENU(task)->list_cursor_05 = 0;
        break;
    case 1:
        CARD_MENU(task)->list_first_06 = 1;
        CARD_MENU(task)->list_cursor_05 = 0;
        break;
    case 2:
        CARD_MENU(task)->list_first_06 = 2;
        CARD_MENU(task)->list_cursor_05 = 0;
        break;
    case 3:
        CARD_MENU(task)->list_first_06 = 3;
        CARD_MENU(task)->list_cursor_05 = 0;
        break;
    case 4:
        CARD_MENU(task)->list_first_06 = 4;
        CARD_MENU(task)->list_cursor_05 = 0;
        break;
    case 5:
        CARD_MENU(task)->list_first_06 = 4;
        CARD_MENU(task)->list_cursor_05 = 1;
        break;
    case 6:
        CARD_MENU(task)->list_first_06 = 4;
        CARD_MENU(task)->list_cursor_05 = 2;
        break;
    }
    CARD_MENU(task)->slot_07 = CARD_MENU(task)->list_first_06 + CARD_MENU(task)->list_cursor_05;
}

/* --- 0x801A1FBC: draw two mode-dependent sprites --- */

/*
 * Departure from the decomp: the
 * resource root menu_resource_root is ten host pointers (resource_root.h), so the texture
 * list is root word 3 and the sprite resource root word 5, where the decomp's padded
 * view read host +0x0C and +0x14 (inside words 1 and 2). The event's third word is
 * menu_sprites_draw_list_scaled_rotated's 32-bit colour source, which the decomp declared a pointer, putting the
 * floats after it 4 bytes later than menu_sprites_draw_list_scaled_rotated reads them.
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * Draws group 0x0F unless the inner mode is 0 and group 0x10 unless it is 4, each at
 * its fixed position with the inner +0x18 as alpha, through menu_sprites_draw_list_scaled_rotated with the
 * root's texture list. The colour source is left unset, as in retail: flags 1 do not
 * read it.
 *
 * card_menu_draw_mode_sprites: the save file list's scroll arrows.
 * Game: the up and down arrows above and below the save and load screens' file list at
 *   the right, each shown while the list can scroll that way (mode 0: at the top, 4: at
 *   the bottom).
 * In: object: the card menu task (mode and fade at inner_24).
 * Out: nothing.
 * Side effects: as above. With --widescreen they are drawn at the wide frame's right side
 *   with the list (skies_widescreen_pin; port only, off by default).
 * Confirmed: the arrows' place in captures of the title Load and in-game Save screens
 *   (s35 replay 600-720, --save-files) at 4:3, 16:9 and 21:9 (2026-11-24).
 */

void card_menu_draw_mode_sprites(SkiesTask *object) {
    CardMenuDrawModeSpritesEvent event;
    f32 zero;
    const int skies_pin = skies_widescreen_pin(SKIES_PIN_RIGHT); /* skies: --widescreen edge pin */

    zero = 1.0f;
    event.owner = RESOURCE_ROOT_WORD(0x0C);
    event.field_18 = zero;
    event.field_1C = ((CardMenuDrawModeSpritesInner *)TASK_SLOT0(object))->field_18;
    event.field_20 = zero;
    event.field_24 = zero;
    event.field_28 = 1;

    if (((CardMenuDrawModeSpritesInner *)TASK_SLOT0(object))->mode != 0) {
        event.resource = sprite_file_find_group(RESOURCE_ROOT_WORD(0x14), 0x0F);
        event.field_0C = 480.0f;
        event.field_10 = 40.0f;
        event.field_14 = -4400.0f;
        event.field_2A = 1;
        menu_sprites_draw_list_scaled_rotated(&event);
    }

    if (((CardMenuDrawModeSpritesInner *)TASK_SLOT0(object))->mode != 4) {
        event.resource = sprite_file_find_group(RESOURCE_ROOT_WORD(0x14), 0x10);
        event.field_0C = 480.0f;
        event.field_10 = 360.0f;
        event.field_14 = -4399.9f;
        event.field_2A = 1;
        menu_sprites_draw_list_scaled_rotated(&event);
    }
    skies_widescreen_pin(skies_pin);
}

/* --- 0x801A20AC: highlight the memory card slot buttons --- */

#define BUTTON_NODE(word) (((SkiesTask *)HOST(word))->slots[1])

/*
 * Departure from the decomp: the payload keeps retail layout (card_menu.h), so the slot A and B buttons are
 * displays 3 and 4, guest addresses at retail +0x218/+0x21C read through HOST(), and
 * the channel results are read at +0x25C/+0x260. The decomp's view declared the
 * buttons 8-byte pointers, which read half of +0x218..+0x21F as one pointer and moved
 * the results to host +0x264/+0x268 (the transfer count and write phase).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 (guest addresses), Decision 0009 (task header) and Decision 0016
 * (card menu payload).
 *
 * From cursor (+0x04) 2, each channel whose result is not 1 is flagged and takes the
 * cursor (B first, then A). Otherwise A is flagged when its result is not 1, else the
 * cursor goes to B when B's result is not 1; then B is flagged when its result is not
 * 1, else the cursor goes to A when A's is not 1. Each button's panel record (its task's
 * slot 1, retail +0x28) gets 0x15 from panel_record_set_animation_state when it is flagged and under the cursor, 0x14
 * otherwise.
 */

/* A button's display: slot 0 of the task a payload word names (task.h). */

static inline s32 select_icon(int state_wide, int wanted_wide)
{
    u8 state = (u8)state_wide;
    u8 wanted = (u8)wanted_wide;
    s32 icon = 0x14;

    if (state == wanted) {
        icon = 0x15;
    }
    return icon;
}

void card_menu_highlight_slot_buttons(SkiesTask *object)
{
    s32 second = 0;
    s32 first = 0;
    CardMenu *data;
    void *node;
    u16 icon;

    data = CARD_MENU(object);
    if (data->channel_04 == 2) {
        if (data->result_25C[1] != 1) {
            data->channel_04 = 1;
            second = 1;
        }
        data = CARD_MENU(object);
        if (data->result_25C[0] != 1) {
            data->channel_04 = 0;
            first = 1;
        }
    } else {
        if (data->result_25C[0] != 1) {
            first = 1;
        } else if (data->result_25C[1] != 1) {
            data->channel_04 = 1;
        }
        data = CARD_MENU(object);
        if (data->result_25C[1] != 1) {
            second = 1;
        } else if (data->result_25C[0] != 1) {
            data->channel_04 = 0;
        }
    }
    data = CARD_MENU(object);
    node = BUTTON_NODE(data->displays_20C[3]);
    if (first != 0) {
        icon = select_icon(data->channel_04, 0);
    } else {
        icon = 0x14;
    }
    ((void (*)(void *, u16, s32))panel_record_set_animation_state)(node, icon, 0);
    data = CARD_MENU(object);
    node = BUTTON_NODE(data->displays_20C[4]);
    if (second != 0) {
        icon = select_icon(data->channel_04, 1);
    } else {
        icon = 0x14;
    }
    ((void (*)(void *, u16, s32))panel_record_set_animation_state)(node, icon, 0);
}

/* --- 0x801A21F8: open the memory-card menu to save --- */

/*
 * Departure from the decomp: the
 * payload keeps retail layout (card_menu.h), so its sixteen display slots are 4-byte
 * guest-address words at +0x20C .. +0x248. The decomp's view declared them `void *`
 * after an 8-byte-aligned gap, so on the host its clears wrote 0x80 bytes from +0x210,
 * past the 0x270-byte block. The payload is task slot 0 (host +0x28, task.h).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 (guest addresses), Decision 0009 (task header) and Decision 0016 (card
 * menu payload).
 *
 * Clears the completion flag card_menu_result, creates the menu task (card_menu_task) under
 * `parent` with a cleared 0x270-byte payload in save mode (+0x01 = 0), +0x18 = 1.0, the
 * location to record (+0x10) and no display tasks, and returns it. ship_field_to_battle_transition_task calls it
 * when a save point's script or the world map's menu asks to save.
 */

SkiesTask *card_menu_open_to_save(SkiesTask *parent, int value_10_wide) {
    u16 value_10 = (u16)value_10_wide;
    SkiesTask *task;
    CardMenu *menu;
    s32 i;

    card_menu_result = 0;
    skies_save_files_menu_opened(); /* skies: --save-files, the newest save's page */
    skies_event_save_menu(value_10); /* skies: --trace-events */
    task = task_create_after_parent(parent, card_menu_task);
    task->slots[0] = arena_allocate_counted_flagged_list0(1, 0x270);
    menu = CARD_MENU(task);
    menu->mode_01 = 0;
    menu->value_18 = 1.0f;
    menu->location_10 = value_10;
    for (i = 0; i < 16; i++) {
        menu->displays_20C[i] = 0;
    }
    menu->opened_00 = 0;
    card_menu_note(task); /* skies: the pilot's save driver */
    return task;
}

/* --- 0x801A2304: open the memory-card menu to load, from the title screen --- */

/*
 * Departure from the decomp: the payload keeps retail layout (card_menu.h), so its sixteen display
 * slots are 4-byte guest-address words at +0x20C .. +0x248. The decomp's view declared
 * them `void *`, so on the host its clears wrote 0x80 bytes from +0x210, past the
 * 0x270-byte block. The payload is task slot 0 (host +0x28, task.h).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 (guest addresses), Decision 0009 (task header) and Decision 0016 (card
 * menu payload).
 *
 * Clears the completion flag card_menu_result and returns NULL while the menu's resources
 * (default_texture_list) are not loaded. Otherwise creates the menu task (card_menu_task) under
 * `owner` with a cleared 0x270-byte payload in load mode (+0x01 = 1), +0x18 = 1.0, no
 * display tasks, +0x0A clear and `value`'s low byte at +0x00, and returns it.
 */

SkiesTask *card_menu_open_to_load(SkiesTask *owner, s32 value) {
    void *previous;
    SkiesTask *object;
    CardMenu *menu;
    s32 i;

    previous = default_texture_list;
    (*(s32 *)&card_menu_result) = 0;
    if (previous == 0) {
        return 0;
    }

    skies_save_files_menu_opened(); /* skies: --save-files, the newest save's page */
    object = task_create_after_parent(owner, card_menu_task);
    object->slots[0] = arena_allocate_counted_flagged_list0(1, 0x270);
    menu = CARD_MENU(object);
    menu->mode_01 = 1;
    menu->value_18 = 1.0f;
    for (i = 0; i < 16; i++) {
        menu->displays_20C[i] = 0;
    }
    menu->loaded_0A = 0;
    menu->opened_00 = (u8)value;
    return object;
}
