/*
 * save_menu_display: the save menu's backdrop, display tasks and resident files.
 */

#include "guest.h"
#include "resource_root.h"
#include "card_menu.h"
#include "widescreen_pin.h" /* skies: --widescreen edge pins */
#include "panel_record.h"
#include "sprite.h"
#include "coloured_vertex.h"

typedef unsigned char u8;

typedef unsigned short u16;
typedef unsigned int u32;
typedef float f32;
typedef signed int s32;
typedef signed short s16;
typedef signed char s8;

typedef struct CardMenuBuildSaveImageResource CardMenuBuildSaveImageResource;

typedef struct Draw {
  SpriteGroup *list;
  float z, rgb, alpha;
  void *resource;
  u32 color_source;
  u16 flags;
} Draw;

typedef struct Object {
  u8 pad0[8];
  struct Object *parent;
  u8 pad10[8];
  u8 flags, phase;
  u8 pad1a[10];
  void *payload;
} Object;

typedef struct SaveDisplayFadeCreateObject {
    u8 pad_00[0x19];
    u8 field_19;
    u8 pad_1A[0x0A];
    float *value_24;
} SaveDisplayFadeCreateObject;

typedef struct SaveDisplayFadeTaskParentPayload {
    u8 pad_00[0x18];
    f32 field_18;
} SaveDisplayFadeTaskParentPayload;

typedef struct SaveDisplayFadeTaskObject {
    u8 pad_00[0x08];
    SkiesTask *parent_08;
    u8 pad_0c[0x8];
    u8 flags_18;
    u8 state_19;
    u8 pad_1a[0x0a];
    f32 *value_24;
} SaveDisplayFadeTaskObject;

typedef struct SaveDisplayCreateTaskValue24 {
    u8 field_00;
} SaveDisplayCreateTaskValue24;

typedef struct SaveDisplayCreateTaskValue28 {
    f32 value_00;
    f32 value_04;
    f32 value_08;
    f32 value_0C;
    f32 value_10;
    u8 pad_14[0x08];
    f32 value_1C;
    f32 value_20;
    u8 pad_24[0x10];
    f32 value_34;
    u8 pad_38[0x08];
    u8 field_40;
    u8 pad_41[0x13];
    u16 field_54;
} SaveDisplayCreateTaskValue28;

typedef struct SaveDisplayCreateTaskObject {
    u8 pad_00[0x24];
    SaveDisplayCreateTaskValue24 *value_24;
    SaveDisplayCreateTaskValue28 *value_28;
} SaveDisplayCreateTaskObject;

typedef struct SaveDisplayFrameTaskParentPayload {
    u8 pad_00[0x1c];
    f32 field_1c;
} SaveDisplayFrameTaskParentPayload;

typedef struct SaveDisplayFrameTaskPayload24 {
    u8 mode;
} SaveDisplayFrameTaskPayload24;

typedef struct SaveDisplayFrameTaskPayload28 {
    f32 field_00;
    f32 field_04;
    f32 field_08;
    u8 pad_0c[0x10];
    f32 field_1c;
    f32 field_20;
    u8 pad_24[0x04];
    f32 field_28;
    u8 pad_2c[0x08];
    f32 field_34;
    u8 pad_38[0x1c];
    u16 field_54;
} SaveDisplayFrameTaskPayload28;

typedef struct SaveDisplayFrameTaskObject {
    u8 pad_00[0x08];
    SkiesTask *parent_08;
    u8 pad_10[0x08];
    u8 flags_18;
    u8 state_19;
    u8 pad_1a[0x0a];
    SaveDisplayFrameTaskPayload24 *payload_24;
    SaveDisplayFrameTaskPayload28 *payload_28;
} SaveDisplayFrameTaskObject;

typedef struct SaveDisplayFrameTaskResourceEntry {
    GuestPtr field_00;
    u32 field_04;
} SaveDisplayFrameTaskResourceEntry;

typedef struct SaveDisplayFrameTaskEvent {
    void *resource;
    void *owner;
    u32 field_08;
    f32 field_0c;
    f32 field_10;
    f32 field_14;
    f32 field_18;
    f32 field_1c;
    f32 field_20;
    f32 field_24;
    u16 field_28;
    u16 field_2a;
} SaveDisplayFrameTaskEvent;

typedef struct SaveDisplayCreateSiblingTaskPayload28 {
    f32 field_00;
    f32 field_04;
    f32 field_08;
    f32 field_0c;
    f32 field_10;
    unsigned char pad_14[0x08];
    f32 field_1c;
    f32 field_20;
    unsigned char pad_24[0x10];
    f32 field_34;
    unsigned char pad_38[0x08];
    u8 field_40;
    unsigned char pad_41[0x0B];
    void *field_4c;
} SaveDisplayCreateSiblingTaskPayload28;

typedef struct SaveDisplayCreateSiblingTaskObject {
    unsigned char pad_00[0x24];
    SaveDisplayCreateTaskValue24 *payload_24;
    SaveDisplayCreateSiblingTaskPayload28 *payload_28;
} SaveDisplayCreateSiblingTaskObject;

typedef struct SaveDisplayTextWindowTaskPayload28 {
    f32 field_00;
    f32 field_04;
    f32 field_08;
    u8 pad_0c[0x28];
    f32 field_34;
    u8 pad_38[0x14];
    void *field_4c;
} SaveDisplayTextWindowTaskPayload28;

typedef struct SaveDisplayTextWindowTaskObject {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 state_19;
    u8 pad_1a[0x0a];
    SaveDisplayFrameTaskPayload24 *payload_24;
    SaveDisplayTextWindowTaskPayload28 *payload_28;
} SaveDisplayTextWindowTaskObject;

typedef struct SaveDisplaySlotRowCreatePayload28 {
    f32 field_00;
    f32 field_04;
    f32 field_08;
    f32 field_0c;
    f32 field_10;
    u8 pad_14[0x20];
    f32 field_34;
    u8 pad_38[0x08];
    u8 field_40;
    u8 pad_41[0x13];
    u16 field_54;
} SaveDisplaySlotRowCreatePayload28;

typedef struct SaveDisplaySlotRowCreateTask {
    u8 pad_00[0x24];
    SaveDisplayCreateTaskValue24 *payload_24;
    SaveDisplaySlotRowCreatePayload28 *payload_28;
} SaveDisplaySlotRowCreateTask;

typedef struct SaveDisplaySlotRowCreateEntry {
    f32 field_00;
    f32 field_04;
    f32 field_08;
    f32 field_0c;
    f32 field_10;
    f32 field_14;
} SaveDisplaySlotRowCreateEntry;

typedef struct SaveDisplayDrawSixItemRowPayload24 {
    u8 field_00;
    u8 pad_01[6];
    u8 field_07;
} SaveDisplayDrawSixItemRowPayload24;

typedef struct SaveDisplayDrawSixItemRowParentPayload {
    u8 pad_00[0x07];
    u8 field_07;
    u8 pad_08[0x10];
    f32 field_18;
} SaveDisplayDrawSixItemRowParentPayload;

typedef struct SaveDisplayDrawSixItemRowObject {
    u8 pad_00[0x08];
    SkiesTask *parent;
    u8 pad_10[0x08];
    u8 flags_18;
    u8 state_19;
    u8 pad_1a[0x0a];
    SaveDisplayDrawSixItemRowPayload24 *payload_24;
    SaveDisplaySlotRowCreatePayload28 *payload_28;
} SaveDisplayDrawSixItemRowObject;

typedef struct SaveDisplayDrawSlotRowTextPayload {
    f32 field_00;
    f32 field_04;
    f32 field_08;
    u8 pad_0c[0x28];
    f32 field_34;
    u8 pad_38[0x1c];
    u16 field_54;
} SaveDisplayDrawSlotRowTextPayload;

typedef struct SaveDisplayDrawSlotRowTextObject {
    u8 pad_00[0x08];
    SkiesTask *parent;
    u8 pad_0c[0x1c];
    SaveDisplayDrawSlotRowTextPayload *payload_28;
} SaveDisplayDrawSlotRowTextObject;

typedef struct SaveDisplayDrawSlotStatusPayload28 {
    f32 field_00;
    f32 field_04;
    f32 field_08;
    u8 pad_0c[0x28];
    f32 field_34;
    u8 pad_38[0x1c];
    u16 field_54; /* the row, as save_display_draw_slot_row_text reads it */
} SaveDisplayDrawSlotStatusPayload28;

typedef struct SaveDisplayDrawSlotStatusParentPayload {
    u8 pad_00[0x18];
    f32 scale;
} SaveDisplayDrawSlotStatusParentPayload;

typedef struct SaveDisplayDrawSlotStatusObject {
    u8 pad_00[0x08];
    SkiesTask *parent;
    u8 pad_0c[0x18];
    SaveDisplayFrameTaskPayload24 *payload_24;
    SaveDisplayDrawSlotStatusPayload28 *payload_28;
} SaveDisplayDrawSlotStatusObject;

typedef struct SaveDisplayDrawSlotStatusEntry {
    u8 pad_00[0x04];
    u16 resource_mode;
    u16 icon_index;
    u32 elapsed;
    s16 value;
    s8 markers[4];
} SaveDisplayDrawSlotStatusEntry;

typedef struct Event {
    void *list;
    f32 z;
    f32 rgb;
    f32 alpha;
    void *resource;
    u32 color;
    u16 flags;
} Event;

typedef struct SaveDisplayCreateTitledBoxTaskPayload28 {
    f32 field_00;
    f32 field_04;
    f32 field_08;
    f32 field_0c;
    f32 field_10;
    u8 pad_14[0x20];
    f32 field_34;
    u8 pad_38[0x08];
    u8 field_40;
    u8 pad_41[0x0B];
    const char *field_4c;
    u8 pad_50[0x18];
} SaveDisplayCreateTitledBoxTaskPayload28;

typedef struct SaveDisplayCreateTitledBoxTaskObject {
    u8 pad_00[0x24];
    SaveDisplayCreateTaskValue24 *payload_24;
    SaveDisplayCreateTitledBoxTaskPayload28 *payload_28;
} SaveDisplayCreateTitledBoxTaskObject;

typedef struct SaveDisplayDrawTitledBoxPayload28 {
    f32 field_00;
    f32 field_04; /* the box's x (panel record) */
    unsigned char pad_08[0x1c];
    f32 field_24;
    f32 field_28;
    f32 field_2c;
    f32 field_30;
    f32 field_34;
    unsigned char pad_38[0x14];
    void *field_4c;
} SaveDisplayDrawTitledBoxPayload28;

typedef struct SaveDisplayDrawTitledBoxRecord {
    unsigned char pad_00[0x08];
    SkiesTask *parent_08;
    unsigned char pad_10[0x08];
    u8 flags_18;
    u8 state_19;
    unsigned char pad_1a[0x0a];
    SaveDisplayFrameTaskPayload24 *payload_24;
    SaveDisplayDrawTitledBoxPayload28 *payload_28;
} SaveDisplayDrawTitledBoxRecord;

typedef struct SaveDisplayCreateChoiceBoxTaskPayload28 {
    f32 field_00;
    f32 field_04;
    f32 field_08;
    f32 field_0c;
    f32 field_10;
    u8 pad_14[0x20];
    f32 field_34;
    u8 pad_38[0x08];
    u8 field_40;
    u8 pad_41[0x0B];
    const char *field_4c;
    u8 pad_50[0x04];
    u16 field_54;
} SaveDisplayCreateChoiceBoxTaskPayload28;

typedef struct SaveDisplayCreateChoiceBoxTaskObject {
    u8 pad_00[0x24];
    SaveDisplayCreateTaskValue24 *payload_24;
    SaveDisplayCreateChoiceBoxTaskPayload28 *payload_28;
} SaveDisplayCreateChoiceBoxTaskObject;

typedef struct SaveDisplayDrawChoiceBoxPayload28 {
    f32 field_00;
    f32 width;
    unsigned char pad_08[0x1c];
    f32 field_24;
    f32 field_28;
    f32 field_2c;
    f32 field_30;
    f32 field_34;
    unsigned char pad_38[0x14];
    void *field_4c;
    u8 pad_50[4];
    unsigned short selector;
} SaveDisplayDrawChoiceBoxPayload28;

typedef struct SaveDisplayDrawChoiceBoxRecord {
    unsigned char pad_00[0x08];
    SkiesTask *parent_08;
    unsigned char pad_10[0x08];
    u8 flags_18;
    u8 state_19;
    unsigned char pad_1a[0x0a];
    SaveDisplayFrameTaskPayload24 *payload_24;
    SaveDisplayDrawChoiceBoxPayload28 *payload_28;
} SaveDisplayDrawChoiceBoxRecord;

typedef struct DrawChoice { GuestPtr resource; u32 count; } DrawChoice;

typedef struct SaveDisplayCreateThreeItemTaskPayload28 {
    f32 field_00;
    f32 field_04;
    f32 field_08;
    f32 field_0c;
    f32 field_10;
    u8 pad_14[0x08];
    f32 field_1c;
    f32 field_20;
    u8 pad_24[0x10];
    f32 field_34;
    u8 pad_38[0x08];
    u8 field_40;
    u8 pad_41[0x0B];
    const char *field_4c;
    u8 pad_50[0x04];
    u16 field_54;
} SaveDisplayCreateThreeItemTaskPayload28;

typedef struct SaveDisplayCreateThreeItemTaskObject {
    u8 pad_00[0x24];
    SaveDisplayCreateTaskValue24 *payload_24;
    SaveDisplayCreateThreeItemTaskPayload28 *payload_28;
} SaveDisplayCreateThreeItemTaskObject;

typedef struct SaveDisplayDrawThreeItemBoxPayload28 {
    f32 field_00;
    f32 field_04;
    f32 field_08;
    f32 field_0c;
    f32 field_10;
    u8 pad_14[0x20];
    f32 field_34;
    u8 pad_38[0x08];
    u8 field_40;
    u8 pad_41[0x0B];
    void *field_4c;
    u8 pad_50[0x04];
    unsigned short field_54;
} SaveDisplayDrawThreeItemBoxPayload28;

typedef struct SaveDisplayDrawThreeItemBoxObject {
    u8 pad_00[0x08];
    SkiesTask *parent_08;
    u8 pad_10[0x08];
    u8 flags_18;
    u8 state_19;
    u8 pad_1a[0x0A];
    SaveDisplayFrameTaskPayload24 *payload_24;
    SaveDisplayDrawThreeItemBoxPayload28 *payload_28;
} SaveDisplayDrawThreeItemBoxObject;

typedef struct CardMenuSetHelpTextRecord {
    u8 pad_00[0x4C];
    void *text_4c;
} CardMenuSetHelpTextRecord;

typedef struct CardMenuFinishAnimationsResource {
    char pad_00[0x30];
    void *inner_28;
} CardMenuFinishAnimationsResource;

typedef struct CardMenuFinishAnimationsOwner {
    char pad_00[0x24];
    CardMenu *inner_24;
} CardMenuFinishAnimationsOwner;

typedef struct CardMenuCloseDisplayInner {
    char pad_00[0x20C];
    GuestPtr slots_20C[16];
} CardMenuCloseDisplayInner;

typedef struct CardMenuCloseDisplayOwner {
    char pad_00[0x24];
    CardMenuCloseDisplayInner *inner_24;
} CardMenuCloseDisplayOwner;

typedef struct SaveDisplayDrawBlinkingCursorTriangle {
    ColouredVertex vertices[3];
} SaveDisplayDrawBlinkingCursorTriangle;

typedef struct SaveDisplayDrawBlinkingCursorInner {
    u8 pad_00[0x44];
    u32 ticks_44;
} SaveDisplayDrawBlinkingCursorInner;

typedef struct SaveDisplayDrawBlinkingCursorPosition {
    f32 field_00;
    f32 x_04;
    f32 y_08;
} SaveDisplayDrawBlinkingCursorPosition;

typedef struct SaveDisplayDrawBlinkingCursorObject {
    u8 pad_00[0x24];
    SaveDisplayDrawBlinkingCursorInner *inner_24;
    SaveDisplayDrawBlinkingCursorPosition *position_28;
} SaveDisplayDrawBlinkingCursorObject;

typedef struct CardMenuFreeLocationFileInner {
    char pad_00[0x204];
    GuestPtr resource_204;
} CardMenuFreeLocationFileInner;

typedef struct CardMenuFreeLocationFileOwner {
    char pad_00[0x24];
    CardMenuFreeLocationFileInner *inner_24;
} CardMenuFreeLocationFileOwner;

typedef struct CardMenuLoadLocationFileInner {
    char pad_00[0x10];
    u16 value_10;
    char pad_12[0x1F2];
    GuestPtr resource_204;
} CardMenuLoadLocationFileInner;

typedef struct CardMenuLoadLocationFileOwner {
    char pad_00[0x24];
    CardMenuLoadLocationFileInner *inner_24;
} CardMenuLoadLocationFileOwner;

typedef struct CardMenuBuildSaveImageInner {
    char pad_000[0x10];
    u16 value_010;
    char pad_012[0x1C6];
    int flag_1D8;
    u16 value_1DC;
    u16 value_1DE;
    int value_1E0;
    u16 value_1E4;
    u8 bytes_1E6[4];
} CardMenuBuildSaveImageInner;

typedef struct CardMenuBuildSaveImageOwner {
    char pad_00[0x24];
    CardMenuBuildSaveImageInner *inner_24;
    CardMenuBuildSaveImageResource *resource_28;
} CardMenuBuildSaveImageOwner;

_Static_assert(__builtin_offsetof(Object, flags) == 0x18, "task flags are at host +0x18 (task.h)");
_Static_assert(__builtin_offsetof(Object, payload) == 0x28, "task slot 0 is at host +0x28 (task.h)");
_Static_assert(__builtin_offsetof(SaveDisplayFrameTaskObject, flags_18) == 0x18, "task flags are at host +0x18 (task.h)");
_Static_assert(__builtin_offsetof(SaveDisplayFrameTaskObject, payload_24) == 0x28, "task slot 0 is at host +0x28 (task.h)");
_Static_assert(sizeof(SaveDisplayFrameTaskResourceEntry) == 8, "an item list pair keeps its retail 8 bytes");
_Static_assert(__builtin_offsetof(SaveDisplayDrawSixItemRowObject, flags_18) == 0x18, "task flags are at host +0x18 (task.h)");
_Static_assert(__builtin_offsetof(SaveDisplayDrawSixItemRowObject, payload_24) == 0x28, "task slot 0 is at host +0x28 (task.h)");
_Static_assert(__builtin_offsetof(SaveDisplayDrawTitledBoxRecord, flags_18) == 0x18, "task flags are at host +0x18 (task.h)");
_Static_assert(__builtin_offsetof(SaveDisplayDrawTitledBoxRecord, payload_24) == 0x28, "task slot 0 is at host +0x28 (task.h)");
_Static_assert(sizeof(DrawChoice) == 8, "a choice keeps its retail 8 bytes");
_Static_assert(__builtin_offsetof(SaveDisplayDrawThreeItemBoxObject, flags_18) == 0x18, "task flags are at host +0x18 (task.h)");
_Static_assert(__builtin_offsetof(SaveDisplayDrawThreeItemBoxObject, payload_24) == 0x28, "task slot 0 is at host +0x28 (task.h)");
_Static_assert(__builtin_offsetof(CardMenuSetHelpTextRecord, text_4c) == 0x50,
               "the text pointer is where save_display_text_window_task's view reads it on the host");
_Static_assert(__builtin_offsetof(CardMenuFinishAnimationsResource, inner_28) == __builtin_offsetof(SkiesTask, slots[1]),
               "a display's panel record is its task's slot 1 (task.h)");
_Static_assert(__builtin_offsetof(CardMenuFinishAnimationsOwner, inner_24) == __builtin_offsetof(SkiesTask, slots[0]),
               "the payload is task slot 0 (task.h)");
_Static_assert(__builtin_offsetof(CardMenuCloseDisplayInner, slots_20C) == __builtin_offsetof(CardMenu, displays_20C),
               "display k is retail +0x20C + 4k (card_menu.h)");
_Static_assert(__builtin_offsetof(CardMenuCloseDisplayOwner, inner_24) == __builtin_offsetof(SkiesTask, slots[0]),
               "the payload is task slot 0 (task.h)");
_Static_assert(__builtin_offsetof(CardMenuFreeLocationFileInner, resource_204) == __builtin_offsetof(CardMenu, file_204),
               "the location file is retail +0x204 (card_menu.h)");
_Static_assert(__builtin_offsetof(CardMenuFreeLocationFileOwner, inner_24) == __builtin_offsetof(SkiesTask, slots[0]),
               "the payload is task slot 0 (task.h)");
_Static_assert(__builtin_offsetof(CardMenuLoadLocationFileInner, resource_204) == __builtin_offsetof(CardMenu, file_204),
               "the location file is retail +0x204 (card_menu.h)");
_Static_assert(__builtin_offsetof(CardMenuLoadLocationFileOwner, inner_24) == __builtin_offsetof(SkiesTask, slots[0]),
               "the payload is task slot 0 (task.h)");

extern char save_text_window_sprites[];
/* --save-files (src/features/saves/save_files.c, decision 0032). */
extern int skies_save_files;
extern const char *skies_save_files_page_label(void);
extern unsigned int skies_save_files_row_number(unsigned int slot);
extern s8 *skies_save_files_place(unsigned int slot, s8 *name); /* --auto-save, a place of the port's own */
typedef struct SaveDisplayDrawSlotRowTextVec2f { f32 x; f32 y; } SaveDisplayDrawSlotRowTextVec2f;
extern void menu_sprites_draw_placed_glyph(void *owners, void *entries, int index, f32 from_x, f32 to_x, f32 dx,
                                           f32 dy, f32 dz, SaveDisplayDrawSlotRowTextVec2f *offset);
extern char save_three_item_box_sprites[];
extern char save_titled_box_title_sprites[];
extern char save_titled_box_frame_sprite[];
extern char save_slot_row_sprites[];
extern char save_file_number_sprites[];
extern SaveDisplayFrameTaskResourceEntry save_frame_sprite_lists[];
extern GuestPtr card_menu_help_texts[];
extern const SaveDisplayDrawBlinkingCursorTriangle save_cursor_triangle;
extern const SaveDisplaySlotRowCreateEntry save_slot_row_layouts[];
extern u16 save_slot_status_sprites[];
extern char card_menu_load_location_file_path[];
extern char save_menu_load_shared_resources_path[];
extern void *save_place_names[];
extern char save_slot_messages[];
extern u8 save_help_messages[][2];
extern s8 script_byte_variables[];
extern const char save_box_help_text0[];
extern const char save_box_help_text1[];
extern const char save_choice_text_upper[];
extern const char save_choice_text_lower[];
extern const char save_title_text_upper[];
extern const char save_title_text_lower[];
/* skies: language (decision 0048): Japanese text the executable map moved (language.h). */
extern const char *skies_language_string(const char *us);
extern int reset_in_progress;

extern int worldmap_region_code_at_player(void *resource);
extern int memory_card_probe_status(int selector);
extern CardMenuBuildSaveImageResource *save_build_image_from_game(void);
extern void panel_record_finish_animation(PanelRecord *record);
extern void panel_record_step(SaveDisplayFrameTaskPayload28 *payload);
extern int panel_record_is_animating(SaveDisplaySlotRowCreatePayload28 *payload);
extern void panel_record_update_corners(SaveDisplayDrawTitledBoxPayload28 *record);
extern void panel_record_reset_to_lower(SaveDisplayCreateTitledBoxTaskPayload28 *payload);
extern void menu_draw_number_sprites_at(void *resource, s32 group, s32 value, f32 x, f32 y, f32 z, f32 scale);
extern void menu_sprites_draw_list_at_origin(Draw *);
extern void menu_sprites_draw_placed_list(void *renderer, void *entries, s32 unused, f32 dx, f32 dy, f32 dz, void *offset, int index_wide);
extern s32 menu_sprites_draw_run(void *entries, void *items, s32 count, f32 *origin, f32 z, f32 scale_x, f32 scale_y);
extern void menu_sprites_draw_models_at(void *resource, void *group, s32 count, f32 x, f32 y, f32 z, f32 scale, f32 color);
extern void menu_sprites_draw_list_scaled_rotated(SaveDisplayFrameTaskEvent *event);
extern void menu_sprites_draw_list_at(Draw *, float *);
extern void menu_resource_root_release(void* object);
extern void menu_resource_root_load(void* descriptor);
extern void *file_load_whole(void *descriptor);
extern SpriteGroup *sprite_file_find_group(void *, int);
extern f32 screen_depth_map_range(f32 depth);
extern void arena_free_list0_clone(void *resource);
extern void *arena_allocate_counted_flagged_list0(u32 count, u32 size);
extern void text_queue_at_position(s32 x, s32 y, void *text);
extern void text_style_set_depth(f32 value);
extern f32 text_style_get_depth(void);
extern void text_style_set_colour(s32 color);
extern void text_colour_stack_pop(s32 amount);
extern void text_colour_stack_push(void);
extern void task_release(void *resource);
extern SaveDisplayFadeCreateObject *task_create_after_parent(void *owner, void (*callback)(void));
extern void primitive_coloured_strip_2d(ColouredVertex *vertices, u32 count, u32 mode);

void save_display_backdrop_task(Object *object);
SaveDisplayFadeCreateObject *save_display_fade_create(void *owner, u32 mode);
void save_display_fade_task(SaveDisplayFadeTaskObject *self);
SaveDisplayCreateTaskObject *save_display_create_task(void *owner);
void save_display_frame_task(SaveDisplayFrameTaskObject *self);
SaveDisplayCreateSiblingTaskObject *save_display_create_sibling_task(void *owner);
void save_display_text_window_task(SaveDisplayTextWindowTaskObject *self);
SaveDisplaySlotRowCreateTask *save_display_slot_row_create(void *owner, int value_wide);
void save_display_draw_six_item_row(SaveDisplayDrawSixItemRowObject *self);
void save_display_draw_slot_row_text(SaveDisplayDrawSlotRowTextObject *self);
void save_display_draw_slot_status(SaveDisplayDrawSlotStatusObject *object, SaveDisplayDrawSlotStatusEntry *status);
SaveDisplayCreateTitledBoxTaskObject *save_display_create_titled_box_task(void *owner, int selector_wide);
void save_display_draw_titled_box(SaveDisplayDrawTitledBoxRecord *self);
SaveDisplayCreateChoiceBoxTaskObject *save_display_create_choice_box_task(void *owner, int selector_wide);
void save_display_draw_choice_box(SaveDisplayDrawChoiceBoxRecord *self);
SaveDisplayCreateThreeItemTaskObject *save_display_create_three_item_task(void *owner, int selector_wide);
void save_display_draw_three_item_box(SaveDisplayDrawThreeItemBoxObject *self);
void card_menu_set_help_text(void *object, int index_wide);
void card_menu_finish_animations(CardMenuFinishAnimationsOwner *owner);
int card_menu_any_display_animating(CardMenuFinishAnimationsOwner *owner);
void card_menu_close_displays(CardMenuFinishAnimationsOwner *owner);
void card_menu_close_display(CardMenuCloseDisplayOwner *owner, int index_wide);
void save_display_draw_blinking_cursor(SaveDisplayDrawBlinkingCursorObject *object);
void card_menu_free_location_file(CardMenuFreeLocationFileOwner *owner);
void card_menu_load_location_file(CardMenuLoadLocationFileOwner *owner);
void card_menu_build_save_image(CardMenuBuildSaveImageOwner *owner);
void save_menu_release_shared_resources(void* object);
void save_menu_load_shared_resources(void);
int memory_card_map_status(int value);
u8 save_menu_help_message_index(s32 column, s32 row_index);

/* --- 0x801A4B40: tiled menu backdrop task --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Departure from the decomp: the task's flags
 * and state are read at host +0x18/+0x19 (SkiesTask, task.h), where the decomp's `u8
 * padc[12]` after the 8-byte parent pointer put them at +0x1C/+0x1D.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009.
 *
 * save_display_backdrop_task: the save menu's parchment backdrop task.
 * Game: the parchment behind the save and load screens, drawn every frame while one is
 *   open.
 * In: object: the task (phase; its parent's flags, and the tint at its payload +0x18).
 *   Reads the menu resource root (menu_resource_root): slot 6's sprite group 0 (one 64x64
 *   paper tile), slot 5 and slot 7's groups 0 to 3 (the borders, corners and ruled
 *   lines), slot 8's group 0.
 * Out: nothing.
 * Side effects: states 0/0xFE draw the tile 80 times in a 10x8 grid from (0, 0) at
 *   64-pixel steps (menu_sprites_draw_list_at), tinted by the parent's payload +0x18, then the overlay
 *   lists (menu_sprites_draw_list_at_origin), and set the kill flag once the parent is killed; the global
 *   shutdown request (reset_in_progress) and state 0xFF set it at once. With --widescreen
 *   the tiles and border rows stretch across the wide frame and the side borders move
 *   to its sides (skies_widescreen_backdrop; port only, off by default).
 * Confirmed: the same grid and overlay groups as the shop's backdrop task shop_backdrop_task
 *   (shop_panels.c), read from the source; the save screen of a --widescreen s35 replay
 *   (frames 2000 and 2100) fills the wide frame; docs/widescreen.md.
 */
extern void skies_widescreen_backdrop(int mode);

void save_display_backdrop_task(Object *object) {
  if (reset_in_progress)
    object->phase = 255;
  switch (object->phase) {
  case 0:
  case 254: {
    float depth = -9990.0f;
    Draw draw;
    int y, x;
    draw.list = sprite_file_find_group((*(ResourceRoot *)&menu_resource_root).slots[6], 0);
    draw.z = -9990.0f;
    draw.alpha = 1.0f;
    draw.rgb = *(float *)((u8 *)object->parent->payload + 0x18);
    draw.resource = (*(ResourceRoot *)&menu_resource_root).slots[3];
    draw.flags = 0;
    draw.color_source = 0;
    /* --widescreen: the tiles stretch across the wide frame, the overlays follow it
     * (skies_widescreen_backdrop, docs/widescreen.md); port only, off by default. */
    skies_widescreen_backdrop(1);
    for (y = 0; y < 8; y++) {
      for (x = 0; x < 10; x++) {
        float position[2];
        draw.z = depth;
        position[0] = (float)(x * 64);
        position[1] = (float)(y * 64);
        menu_sprites_draw_list_at(&draw, position);
        depth += 0.05f;
      }
    }
    skies_widescreen_backdrop(2);
    draw.list = sprite_file_find_group((*(ResourceRoot *)&menu_resource_root).slots[5], 0);
    draw.z = -9980.0f;
    draw.flags = 3;
    draw.resource = (*(ResourceRoot *)&menu_resource_root).slots[3];
    menu_sprites_draw_list_at_origin(&draw);
    draw.flags = 1;
    draw.resource = (*(ResourceRoot *)&menu_resource_root).slots[2];
    draw.list = sprite_file_find_group((*(ResourceRoot *)&menu_resource_root).slots[7], 0);
    draw.z = -9970.0f;
    menu_sprites_draw_list_at_origin(&draw);
    draw.list = sprite_file_find_group((*(ResourceRoot *)&menu_resource_root).slots[7], 3);
    draw.z = -9960.0f;
    menu_sprites_draw_list_at_origin(&draw);
    draw.list = sprite_file_find_group((*(ResourceRoot *)&menu_resource_root).slots[7], 1);
    draw.z = -9950.0f;
    menu_sprites_draw_list_at_origin(&draw);
    draw.list = sprite_file_find_group((*(ResourceRoot *)&menu_resource_root).slots[7], 2);
    draw.z = -9940.0f;
    menu_sprites_draw_list_at_origin(&draw);
    draw.resource = (*(ResourceRoot *)&menu_resource_root).slots[2];
    draw.list = sprite_file_find_group((*(ResourceRoot *)&menu_resource_root).slots[8], 0);
    menu_sprites_draw_list_at_origin(&draw);
    skies_widescreen_backdrop(0);
    if (object->parent->flags & 0x40)
      object->flags |= 0x40;
    break;
  }
  case 255:
    object->flags |= 0x40;
    break;
  }
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x801A4DCC: start a fade of the save display --- */

/*
 * save_display_fade_create: start a fade of the save display.
 *
 * Game: starts the task that fades the card menu's slot rows out (mode 0) or in (mode 1).
 * In: owner (the card menu task), mode.
 * Out: the new task.
 * Side effects: creates a task after the parent running save_display_fade_task, with one float (the step,
 *   lbl_8034B6D8) and its state set to the mode.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
SaveDisplayFadeCreateObject *save_display_fade_create(void *owner, u32 mode)
{
    SaveDisplayFadeCreateObject *object = task_create_after_parent(owner, save_display_fade_task);

    object->value_24 = arena_allocate_counted_flagged_list0(1, 4);
    if ((u16)mode == 0) {
        *object->value_24 = 0.1f;
        object->field_19 = 0;
    } else {
        *object->value_24 = 0.1f;
        object->field_19 = 1;
    }

    return object;
}

/* --- 0x801A4E58: fade the save display --- */

/*
 * save_display_fade_task: fade the save display.
 *
 * Game: each frame moves the card menu's fade level (the parent's record +0x18, which scales the
 *   slot rows' alpha) down to lbl_8034B6DC in state 0, or up to lbl_8034B6B4 in state 1, then
 *   ends.
 * In: self (the fade task; its step at +0x24).
 * Out: none.
 * Side effects: writes the parent record's +0x18; at the limit, or with no parent, goes to state
 *   0xFF and sets task flag 0x40.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void save_display_fade_task(SaveDisplayFadeTaskObject *self) {
    SkiesTask *parent = self->parent_08;

    if (parent == 0) {
        self->state_19 = 0xff;
    }

    switch (self->state_19) {
    case 0:
    case 0xfe:
        {
        ((SaveDisplayFadeTaskParentPayload *)TASK_SLOT0(parent))->field_18 =
            ((SaveDisplayFadeTaskParentPayload *)TASK_SLOT0(parent))->field_18 - *self->value_24;
        if (((SaveDisplayFadeTaskParentPayload *)TASK_SLOT0(parent))->field_18 <= 0.4f) {
            ((SaveDisplayFadeTaskParentPayload *)TASK_SLOT0(parent))->field_18 = 0.4f;
            self->state_19 = 0xff;
        }
        break;
        }
    case 1:
        {
        ((SaveDisplayFadeTaskParentPayload *)TASK_SLOT0(parent))->field_18 =
            ((SaveDisplayFadeTaskParentPayload *)TASK_SLOT0(parent))->field_18 + *self->value_24;
        if (((SaveDisplayFadeTaskParentPayload *)TASK_SLOT0(parent))->field_18 >= 1.0f) {
            ((SaveDisplayFadeTaskParentPayload *)TASK_SLOT0(parent))->field_18 = 1.0f;
            self->state_19 = 0xff;
        }
        break;
        }
    case 0xff:
        self->flags_18 |= 0x40;
        break;
    }
}

/* --- 0x801A4F30: create a save menu display task --- */

SaveDisplayCreateTaskObject *save_display_create_task(void *owner) {
    SaveDisplayCreateTaskObject *object = task_create_after_parent(owner, save_display_frame_task);

    object->value_24 = arena_allocate_counted_flagged_list0(1, 0x58);
    object->value_28 = arena_allocate_counted_flagged_list0(1, 0x6C);
    object->value_28->field_54 = 0;
    object->value_24->field_00 = 0;
    object->value_28->field_40 = 0;
    object->value_28->value_00 = -4050.0f;
    object->value_28->value_04 = -330.0f;
    object->value_28->value_0C = -330.0f;
    object->value_28->value_08 = 160.0f;
    object->value_28->value_10 = 160.0f;
    object->value_28->value_1C = 1.0f;
    object->value_28->value_20 = 0.0f;
    object->value_28->value_34 = 1.0f;

    return object;
}

/* --- 0x801A4FFC: menu frame task callback --- */

/*
 * Departure from the decomp: the
 * resource root menu_resource_root is ten host pointers (resource_root.h), so the texture list
 * is root word 2 and the sprite resource root word 8, where the decomp's padded view
 * read host +0x08 (word 1) and host +0x20 (word 4). The frame's entry list passed to
 * menu_sprites_draw_run is the root's retail address + 8, as every other caller passes it
 * (RESOURCE_ROOT_AT), where the decomp passed the host address of its view's +0x08.
 * menu_sprites_draw_run is declared with its own parameter list, in its order (entries, items,
 * count, origin, z, scales); the decomp's list put the origin last, which only the
 * PowerPC and the System V / AAPCS64 split of integer and float registers forgive.
 * The item lists save_frame_sprite_lists keep retail layout in the retail image, two {item list,
 * count} pairs of 32-bit words whose list words are retail addresses, which are guest
 * addresses (config/data_layouts.json); the decomp's `{ void *; void *; }` read them as
 * 8-byte host pointers. They are read as GuestPtr and u32 and converted with HOST().
 * The task's flags and state are read at host +0x18/+0x19 (SkiesTask, task.h), where
 * the decomp's `u8 pad_0c[0x0c]` after the 8-byte parent pointer put them at
 * +0x1C/+0x1D.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008; Decision 0009.
 *
 * States 0/1 set the frame's +0x1C to 30 x the parent's +0x1C (back to state 0 once
 * that reaches 1), refresh its layout (panel_record_step), draw its item list (save_frame_sprite_lists
 * by the frame's mode) and draw sprite 0x1D at the frame's offset with that scale,
 * coloured 0xFF0080FF (flags 9) when the mode is not 0 (menu_sprites_draw_list_scaled_rotated); state 0xFF
 * sets the kill flag.
 *
 * save_display_frame_task: the save menu's frame.
 * Game: the save and load screens' progress bar, between the memory card and the console,
 *   which slides in from off the left side to the middle of the screen (x 160 to 480).
 * In: self: the task (state; the frame's layout at payload_28; the parent's scale).
 * Out: nothing.
 * Side effects: as above. With --widescreen it slides in from the wide frame's left side
 *   and stops in the frame's middle (save_display_bar_pin; port only, off by default).
 * Confirmed: read from the code and the decompiled source; the bar's place and slide from the
 *   s35 replay's load and save on the Mac at 16:9 and 21:9 (equal space each side), and at
 *   4:3, where the captures match a build without the move (2026-12-30, docs/widescreen.md).
 */

/* --widescreen (port only, off by default): the x the bar waits at off the left side, and
 * the x it stops at, where it is centred in the 640-wide screen. */
#define SAVE_BAR_PARKED_X -330.0f
#define SAVE_BAR_CENTRED_X 160.0f

/* skies: pins the bar, at screen x `at`, by a move that runs from the left pin's where it
 * waits to none where it stops, so it comes from the wide frame's side and ends in its
 * middle; returns the pin set before, for skies_widescreen_pin to restore. */
static int save_display_bar_pin(f32 at)
{
    const int previous = skies_widescreen_pin(SKIES_PIN_LEFT);
    f32 left = (SAVE_BAR_CENTRED_X - at) / (SAVE_BAR_CENTRED_X - SAVE_BAR_PARKED_X);

    if (left < 0.0f) {
        left = 0.0f;
    } else if (left > 1.0f) {
        left = 1.0f;
    }
    skies_widescreen_pin_by(left * skies_widescreen_pin_shift(at, at));
    return previous;
}

/* A mode's items: an item list (guest address) and its count, retail layout. */

void save_display_frame_task(SaveDisplayFrameTaskObject *self) {
    SkiesTask *parent = self->parent_08;
    SaveDisplayFrameTaskEvent event;
    int skies_pin;

    switch (self->state_19) {
    case 0:
    case 1:
        self->payload_28->field_1c =
            30.0f * ((SaveDisplayFrameTaskParentPayload *)TASK_SLOT0(parent))->field_1c;
        if (((SaveDisplayFrameTaskParentPayload *)TASK_SLOT0(parent))->field_1c >= 1.0f) {
            self->state_19 = 0;
        }

        panel_record_step(self->payload_28);
        skies_pin = save_display_bar_pin(self->payload_28->field_04); /* skies: --widescreen */
        menu_sprites_draw_run(
            RESOURCE_ROOT_AT(0x08),
            HOST(save_frame_sprite_lists[self->payload_28->field_54].field_00),
            (s32)save_frame_sprite_lists[self->payload_28->field_54].field_04,
            &self->payload_28->field_04,
            self->payload_28->field_00,
            self->payload_28->field_34,
            1.0f);

        if (self->payload_28->field_54 != 0) {
            event.field_08 = 0xff0080ff;
            event.field_28 = 9;
        } else {
            event.field_08 = 0;
            event.field_28 = 1;
        }
        event.resource = sprite_file_find_group(RESOURCE_ROOT_WORD(0x20), 0x1d);
        event.owner = RESOURCE_ROOT_WORD(0x08);
        event.field_0c = 52.0f + self->payload_28->field_04;
        event.field_10 = 19.0f + self->payload_28->field_08;
        event.field_14 = -32.5f + self->payload_28->field_00;
        event.field_18 = 1.0f;
        event.field_1c = 1.0f;
        event.field_20 = self->payload_28->field_1c;
        event.field_24 = 1.0f;
        event.field_2a = 0;
        menu_sprites_draw_list_scaled_rotated(&event);
        skies_widescreen_pin(skies_pin);
        break;
    case 0xfe:
        break;
    case 0xff:
        self->flags_18 |= 0x40;
        break;
    }
}

/* --- 0x801A51A8: create a save menu display task (sibling) --- */

SaveDisplayCreateSiblingTaskObject *save_display_create_sibling_task(void *owner) {
    SaveDisplayCreateSiblingTaskObject *object = task_create_after_parent(owner, save_display_text_window_task);

    object->payload_24 = arena_allocate_counted_flagged_list0(1, 0x58);
    object->payload_28 = arena_allocate_counted_flagged_list0(1, 0x6c);
    object->payload_24->field_00 = 0;
    object->payload_28->field_40 = 0;
    object->payload_28->field_00 = -4000.0f;
    object->payload_28->field_04 = 640.0f;
    object->payload_28->field_0c = 640.0f;
    object->payload_28->field_08 = 480.0f;
    object->payload_28->field_10 = 480.0f;
    object->payload_28->field_1c = 0.0f;
    object->payload_28->field_20 = 0.0f;
    object->payload_28->field_34 = 1.0f;
    object->payload_28->field_4c = 0;

    return object;
}

/* --- 0x801A5274: draw the save display's text window --- */

/*
 * --widescreen (port only, off by default; docs/widescreen.md): the save screen's message
 * box runs from near the left edge off the right one at 4:3, so in a wide frame it spans
 * the bottom: its vertices left of SAVE_BOX_SPAN_LEFT go with the left pin, those right
 * of SAVE_BOX_SPAN_RIGHT with the right pin, and the middle stretches between. Its text
 * and the blinking cursor on it move as the box does where they sit
 * (save_display_box_pin), unstretched.
 */
#define SAVE_BOX_SPAN_LEFT 64.0f
#define SAVE_BOX_SPAN_RIGHT 576.0f

/* skies: pins what is drawn next to move with the message box at screen x `at` (the
 * box's pin is a span: skies_widescreen_pin_ride gives its move there); returns the pin
 * set before, for skies_widescreen_pin to restore. */
static int save_display_box_pin(f32 at)
{
    const int previous = skies_widescreen_pin_span(SAVE_BOX_SPAN_LEFT, SAVE_BOX_SPAN_RIGHT);

    skies_widescreen_pin_ride(at);
    return previous;
}

/*
 * save_display_text_window_task: draw the save display's text window.
 *
 * Game: the card menu's help window: its box and, when it has one, its line of text (the panel
 *   record's +0x4C).
 * In: self (mode record at +0x24, panel record at +0x28).
 * Out: none.
 * Side effects: steps the panel record and queues the box and the text unless the mode is 1; state
 *   0xFF sets task flag 0x40. With --widescreen the box spans the wide frame's bottom and the
 *   text moves with its left end (SAVE_BOX_SPAN_LEFT; port only, off by default).
 * Confirmed: read from the code and the decompiled source; the span from captures of
 *   the title Load and in-game Save screens, card mode and --save-files, sliding in and out, at
 *   4:3, 16:9, 21:9 and 32:9 (2026-11-24, docs/widescreen.md).
 */
void save_display_text_window_task(SaveDisplayTextWindowTaskObject *self) {
    SaveDisplayTextWindowTaskPayload28 *payload;
    f32 x;
    f32 y;
    f32 saved;
    int skies_pin;

    switch (self->state_19) {
    case 0:
    case 0xfe:
        if (self->payload_24->mode == 1) {
            break;
        }

        panel_record_step(self->payload_28);
        /* skies: --widescreen, the box spans the bottom (SAVE_BOX_SPAN_LEFT) */
        skies_pin = skies_widescreen_pin_span(SAVE_BOX_SPAN_LEFT, SAVE_BOX_SPAN_RIGHT);
        payload = self->payload_28;
        ((void (*)(void *, void *, void *, void *, f32, f32, f32))menu_sprites_draw_run)(
            ((char *)&menu_resource_root) + 8,
            save_text_window_sprites,
            (void *)2,
            &payload->field_04,
            payload->field_00,
            payload->field_34,
            1.0f);

        saved = text_style_get_depth();
        payload = self->payload_28;
        y = 12.0f + payload->field_08;
        x = 18.0f + payload->field_04;
        save_display_box_pin(payload->field_04); /* skies: the text rides the box's left end */
        if (payload->field_4c != 0) {
            text_colour_stack_push();
            text_style_set_colour(0xff201008);
            text_style_set_depth(-27.5f + self->payload_28->field_00);
            text_queue_at_position((s32)x, (s32)y, self->payload_28->field_4c);
            text_colour_stack_pop(1);
        }
        text_style_set_depth(saved);
        skies_widescreen_pin(skies_pin);
        break;
    case 0xff:
        self->flags_18 |= 0x40;
        break;
    }
}

/* --- 0x801A53D4: create a save slot row --- */

/*
 * save_display_slot_row_create: create a save slot row.
 *
 * Game: opens one row of the save file list, placed from row "value" of save_slot_row_layouts.
 * In: owner (the card menu task), value (the row).
 * Out: the new task.
 * Side effects: creates a task after the parent running save_display_draw_six_item_row, allocates
 *   its records (0x58 and 0x6C bytes) and seeds the panel's position, target, depth and scale.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
SaveDisplaySlotRowCreateTask *save_display_slot_row_create(void *owner, int value_wide) { u16 value = (u16)value_wide; /* skies: narrowed on entry, as on PowerPC */
    SaveDisplaySlotRowCreateTask *task = task_create_after_parent(owner, save_display_draw_six_item_row);

    task->payload_24 = arena_allocate_counted_flagged_list0(1, 0x58);
    task->payload_28 = arena_allocate_counted_flagged_list0(1, 0x6c);
    task->payload_24->field_00 = 0;
    task->payload_28->field_40 = 0;
    task->payload_28->field_54 = value;
    task->payload_28->field_00 = save_slot_row_layouts[value].field_10;
    task->payload_28->field_0c = task->payload_28->field_04 = save_slot_row_layouts[value].field_00;
    task->payload_28->field_10 = task->payload_28->field_08 = save_slot_row_layouts[value].field_04;
    task->payload_28->field_34 = save_slot_row_layouts[value].field_14;
    return task;
}

/* --- 0x801A54AC: draw a six-item menu row --- */

/*
 * Departure from the decomp: the task's flags
 * and state are read at host +0x18/+0x19 (SkiesTask, task.h), where the decomp's `u8
 * pad_0c[0x0c]` after the 8-byte parent pointer put them at +0x1C/+0x1D. menu_sprites_draw_run
 * is declared with its definition's parameter list, in its order (entries, items,
 * count, origin, z, scales), as porting rules asks of a host build.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009.
 *
 * States 0/0xFE (unless the menu's mode is 1) refresh the row's layout (panel_record_step)
 * and, while its +0x08 is inside the visible band, draw the six items save_slot_row_sprites at
 * full brightness when panel_record_is_animating is 0 and the row's selector matches the parent's
 * +0x07, dimmed otherwise, scaled by the parent's +0x18, then the row's text
 * (save_display_draw_slot_row_text); state 0xFF sets the kill flag.
 *
 * save_display_draw_six_item_row: one row of the save file list.
 * Game: a file of the save and load screens' list at the right: its box, number, place,
 *   level, play time and party faces.
 * In: self: the row task (its layout at payload_28; the menu at parent).
 * Out: nothing.
 * Side effects: as above. With --widescreen the row is drawn at the wide frame's right
 *   side, its text and faces with it (skies_widescreen_pin; port only, off by default).
 * Confirmed: the right pin from captures of the title Load and in-game Save screens, card
 *   mode and --save-files, at 4:3, 16:9, 21:9 and 32:9 (2026-11-24, docs/widescreen.md).
 */

void save_display_draw_six_item_row(SaveDisplayDrawSixItemRowObject *self) {
    SkiesTask *parent = self->parent;
    f32 saved;
    const int skies_pin = skies_widescreen_pin(SKIES_PIN_RIGHT); /* skies: --widescreen edge pin */

    switch (self->state_19) {
    case 0:
    case 0xfe:
        if (self->payload_24->field_00 == 1) {
            break;
        }

        panel_record_step(self->payload_28);
        if (-132.0f < self->payload_28->field_08 &&
            self->payload_28->field_08 < 370.0f) {
            if (panel_record_is_animating(self->payload_28) == 0 &&
                self->payload_28->field_54 == ((SaveDisplayDrawSixItemRowParentPayload *)TASK_SLOT0(parent))->field_07) {
                self->payload_28->field_34 = 1.0f;
            } else {
                self->payload_28->field_34 = 0.5f;
            }

            menu_sprites_draw_run(
                ((char *)&menu_resource_root) + 8,
                save_slot_row_sprites,
                6,
                &self->payload_28->field_04,
                self->payload_28->field_00,
                self->payload_28->field_34 * ((SaveDisplayDrawSixItemRowParentPayload *)TASK_SLOT0(self->parent))->field_18,
                1.0f);
            text_colour_stack_push();
            saved = text_style_get_depth();
            save_display_draw_slot_row_text(self);
            text_style_set_depth(saved);
            text_colour_stack_pop(1);
        }
        break;
    case 0xff:
        self->flags_18 |= 0x40;
        break;
    }
    skies_widescreen_pin(skies_pin);
}

/* --- 0x801A5600: draw a save slot row's box and text --- */

/*
 * --save-files (decision 0032): a row's file number past the card's seven (#08 to #98).
 * Retail's numbers are sprite groups 3 to 13 of the menu's sprite file (kind 3, the rows
 * of save_file_number_sprites, #01 to #11), each three quads cut from one digit sheet: '#' at x 0,
 * the tens at x 16 and the units at x 32. The quads of any number are among them, so
 * the number is drawn quad by quad from those groups (menu_sprites_draw_placed_glyph),
 * in retail's place and colour: '#' from #01, the tens from the units of #0t (#01's 0
 * for none), the units from #0u's (#10's for 0, #01's for 1).
 */
static int save_files_units_row(int digit)
{
    return digit == 0 ? 9 : digit - 1; /* the row of #0d (#10 for 0) */
}

static void save_files_draw_row_number(SaveDisplayDrawSlotRowTextObject *self, int number)
{
    void *owners = ((char *)&menu_resource_root) + 8;
    f32 depth = self->payload_28->field_00;
    f32 shade = self->payload_28->field_34 * ((SaveDisplayFadeTaskParentPayload *)TASK_SLOT0(self->parent))->field_18;
    SaveDisplayDrawSlotRowTextVec2f *at = (SaveDisplayDrawSlotRowTextVec2f *)&self->payload_28->field_04;
    int tens = number / 10;

    menu_sprites_draw_placed_glyph(owners, save_file_number_sprites, 0, 0.0f, 0.0f, depth, shade, 1.0f, at);
    if (tens == 0) {
        menu_sprites_draw_placed_glyph(owners, save_file_number_sprites, 0, 16.0f, 16.0f, depth, shade, 1.0f, at);
    } else {
        menu_sprites_draw_placed_glyph(owners, save_file_number_sprites, save_files_units_row(tens), 32.0f, 16.0f, depth,
                                       shade, 1.0f, at);
    }
    menu_sprites_draw_placed_glyph(owners, save_file_number_sprites, save_files_units_row(number % 10), 32.0f, 32.0f, depth,
                                   shade, 1.0f, at);
}

/*
 * save_display_draw_slot_row_text: draw a save slot row's box and text.
 *
 * Game: one row of the save file list: its box, then by the slot's status word (0x2C bytes per
 *   slot from the menu record +0x20) "New file" or a no-data line (0, by whether the menu is
 *   saving or loading), the file's details (1, save_display_draw_slot_status), or one of the
 *   error lines of save_slot_messages (2, 3, 4; the corrupt file line among them).
 *   The row's number (#01 to #07) is sprite group 3 + row of the sprite file (kind 3, through
 *   save_file_number_sprites). With --save-files (decision 0032), past the first page it is the file's own
 *   number, #08 to #98, built from the same glyphs (save_files_draw_row_number); the automatic
 *   saves' page (--auto-save) counts from #01 again.
 * In: self (the row task).
 * Out: none.
 * Side effects: queues the box, faded by the menu's fade level, and the text.
 * Confirmed: in runs with --save-files (2026-11-20): #01-#07 on page 1, #08-#98 on later
 *   pages, captures in docs/saves.md; otherwise read from the code and the decompiled source
 */
void save_display_draw_slot_row_text(SaveDisplayDrawSlotRowTextObject *self) {
    char *messages = save_slot_messages;
    s32 *entry;
    SkiesTask *parent = self->parent;
    SaveDisplayFadeTaskParentPayload *parent_payload;

    entry = (s32 *)((u8 *)((SaveDisplayFadeTaskParentPayload *)TASK_SLOT0(parent)) + self->payload_28->field_54 * 0x2c + 0x20);

    text_style_set_depth(-27.5f + self->payload_28->field_00);
    text_style_set_colour(0xff201008);
    parent_payload = ((SaveDisplayFadeTaskParentPayload *)TASK_SLOT0(self->parent));
    if (skies_save_files_row_number(self->payload_28->field_54) > 7) {
        /* skies: --save-files (decision 0032), the files past the card's seven */
        save_files_draw_row_number(self, skies_save_files_row_number(self->payload_28->field_54));
    } else {
    menu_sprites_draw_placed_list(
        ((char *)&menu_resource_root) + 8,
        save_file_number_sprites,
        1,
        self->payload_28->field_00,
        self->payload_28->field_34 * parent_payload->field_18,
        1.0f,
        &self->payload_28->field_04,
        self->payload_28->field_54);
    }

    switch (*entry) {
    case 0:
        if (((u8 *)((SaveDisplayFadeTaskParentPayload *)TASK_SLOT0(parent)))[1] == 0) {
            text_queue_at_position(
                (s32)(8.0f + self->payload_28->field_04),
                (s32)(27.0f + self->payload_28->field_08),
                skies_language_string(messages + 0x38)); /* skies: language */
        } else {
            text_queue_at_position(
                (s32)(8.0f + self->payload_28->field_04),
                (s32)(27.0f + self->payload_28->field_08),
                skies_language_string(messages + 0x8c)); /* skies: language */
        }
        break;
    case 1:
        save_display_draw_slot_status(self, entry);
        break;
    case 2:
        text_queue_at_position(
            (s32)(8.0f + self->payload_28->field_04),
            (s32)(27.0f + self->payload_28->field_08),
            skies_language_string(messages + 0x44)); /* skies: language */
        break;
    case 3:
        if (((u8 *)((SaveDisplayFadeTaskParentPayload *)TASK_SLOT0(parent)))[1] == 0) {
            text_queue_at_position(
                (s32)(8.0f + self->payload_28->field_04),
                (s32)(27.0f + self->payload_28->field_08),
                skies_language_string(messages + 0x5c)); /* skies: language */
        } else {
            text_queue_at_position(
                (s32)(8.0f + self->payload_28->field_04),
                (s32)(27.0f + self->payload_28->field_08),
                skies_language_string(messages + 0x8c)); /* skies: language */
        }
        break;
    case 4:
        text_queue_at_position(
            (s32)(8.0f + self->payload_28->field_04),
            (s32)(27.0f + self->payload_28->field_08),
            skies_language_string(messages + 0x74)); /* skies: language */
        break;
    }
}

/* --- 0x801A58A0: draw a save slot's status row --- */

/*
 * Departure from the decomp: the resource
 * root menu_resource_root is ten host pointers (resource_root.h), so the words the decomp
 * read at raw retail offsets are root slots: the frame's sprite resource is word 8
 * (+0x20), its texture list word 2 (+0x08), the markers' texture list word 3 (+0x0C)
 * and their sprite resource word 5 (+0x14). On the host the raw offsets read inside
 * words 4, 1, 1 and 2.
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * On the automatic saves' page (--auto-save, docs/saves.md) the place's name is the scene's own,
 * since no save point left one.
 *
 * Draws the entry's text icon, its frame (group 0x1E + bit 0 of the resource mode,
 * menu_sprites_draw_models_at), its value, the play time as hours:minutes (saturating at 9999:59) and
 * each of its four markers that is not -1, with its backing group 5.
 */

void save_display_draw_slot_status(SaveDisplayDrawSlotStatusObject *object, SaveDisplayDrawSlotStatusEntry *status) {
    SaveDisplayDrawSlotStatusPayload28 *payload;
    Event event;
    f32 position[2];
    s32 i;

    text_queue_at_position(
        (s32)(8.0f + object->payload_28->field_04),
        (s32)(27.0f + object->payload_28->field_08),
        skies_save_files_place(object->payload_28->field_54, save_place_names[status->icon_index])); /* skies: --auto-save */

    payload = object->payload_28;

    menu_sprites_draw_models_at(
        sprite_file_find_group(RESOURCE_ROOT_WORD(0x20),
                    (status->resource_mode & 1) + 0x1e),
        RESOURCE_ROOT_WORD(0x08),
        1,
        6.0f + payload->field_04,
        51.0f + payload->field_08,
        -31.5f + payload->field_00,
        payload->field_34 * ((SaveDisplayDrawSlotStatusParentPayload *)TASK_SLOT0(object->parent))->scale,
        1.0f);

    payload = object->payload_28;
    menu_draw_number_sprites_at(
        (void *)2,
        2,
        status->value,
        12.0f + (27.0f + payload->field_04),
        71.0f + payload->field_08,
        -32.1f + payload->field_00,
        payload->field_34 * ((SaveDisplayDrawSlotStatusParentPayload *)TASK_SLOT0(object->parent))->scale);

    {
        u32 hours;
        u32 minutes;

        /* 0x225432B = 9999 * 3600 + 59: the display saturates at 9999:59 */
        if (status->elapsed >= 0x225432b) {
            hours = 9999;
            minutes = 59;
        } else {
            minutes = status->elapsed / 60;
            hours = minutes / 60;
            minutes = minutes - hours * 60;
        }

        payload = object->payload_28;
        menu_draw_number_sprites_at(
            (void *)2,
            5,
            hours,
            36.0f + (60.0f + payload->field_04),
            71.0f + payload->field_08,
            -32.0f + payload->field_00,
            payload->field_34 * ((SaveDisplayDrawSlotStatusParentPayload *)TASK_SLOT0(object->parent))->scale);

        payload = object->payload_28;
        menu_draw_number_sprites_at(
            (void *)0x8002,
            2,
            minutes,
            24.0f + (105.0f + payload->field_04),
            71.0f + payload->field_08,
            -31.8f + payload->field_00,
            payload->field_34 * ((SaveDisplayDrawSlotStatusParentPayload *)TASK_SLOT0(object->parent))->scale);
    }

    payload = object->payload_28;
    position[1] = 58.0f + payload->field_08;
    position[0] = 144.0f + payload->field_04;
    event.rgb = payload->field_34 * ((SaveDisplayDrawSlotStatusParentPayload *)TASK_SLOT0(object->parent))->scale;
    event.alpha = 1.0f;
    event.z = -32.5f + payload->field_00;
    {
        event.resource = RESOURCE_ROOT_WORD(0x0C);
        event.flags = 5;
        event.color = -1;
        for (i = 0; i < 4; i++) {
            s8 marker = status->markers[i];
            if (marker != -1) {
                event.list = sprite_file_find_group(
                    RESOURCE_ROOT_WORD(0x14),
                    save_slot_status_sprites[marker]);
                menu_sprites_draw_list_at(&event, position);

                event.z -= 0.1f;
                event.list = sprite_file_find_group(
                    RESOURCE_ROOT_WORD(0x14), 5);
                menu_sprites_draw_list_at(&event, position);

                event.z -= 0.05f;
                position[0] += 40.0f;
            }
        }
    }
}

/* --- 0x801A5BE8: create the save menu display task run by save_display_draw_titled_box --- */

SaveDisplayCreateTitledBoxTaskObject *save_display_create_titled_box_task(void *owner, int selector_wide) { u16 selector = (u16)selector_wide; /* skies: narrowed on entry, as on PowerPC */
    SaveDisplayCreateTitledBoxTaskObject *object = task_create_after_parent(owner, save_display_draw_titled_box);

    object->payload_24 = arena_allocate_counted_flagged_list0(1, 0x58);
    object->payload_28 = arena_allocate_counted_flagged_list0(1, 0x6c);
    object->payload_24->field_00 = 0;
    object->payload_28->field_40 = 1;

    if (selector == 0) {
        object->payload_28->field_00 = -4250.0f;
        object->payload_28->field_04 = -240.0f;
        object->payload_28->field_0c = -240.0f;
        object->payload_28->field_08 = 228.0f;
        object->payload_28->field_10 = 228.0f;
        object->payload_28->field_4c = (void *)skies_language_string(save_title_text_upper); /* skies: language */
    } else {
        object->payload_28->field_00 = -4300.0f;
        object->payload_28->field_04 = -240.0f;
        object->payload_28->field_0c = -240.0f;
        object->payload_28->field_08 = 292.0f;
        object->payload_28->field_10 = 292.0f;
        object->payload_28->field_4c = (void *)skies_language_string(save_title_text_lower); /* skies: language */
    }

    object->payload_28->field_34 = 1.0f;
    panel_record_reset_to_lower(object->payload_28);
    return object;
}

/* --- 0x801A5D08: draw a titled menu box --- */

/*
 * Departure from the decomp: the task's flags
 * and state are read at host +0x18/+0x19 (SkiesTask, task.h), where the decomp's
 * `unsigned char pad_0c[0x0c]` after the 8-byte parent pointer put them at
 * +0x1C/+0x1D. menu_sprites_draw_run is declared with its definition's parameter list, in its
 * order (entries, items, count, origin, z, scales), as porting rules asks of a host
 * build.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009.
 *
 * save_display_draw_titled_box: the save menu's titled box task.
 * Game: the Yes and No boxes of the save and load screens (two tasks, selector 0 at
 *   y 224 and 1 at y 292), which slide in from the left to rest at x 4 (Yes) and -8
 *   (No), their left ends off the screen, and back out to wait at x -240
 *   (lbl_8034B768), their shadows reaching 11 pixels onto the screen, on the backdrop's
 *   dark torn edge.
 * In: self: the task (state; the menu's mode at payload_24; the box's layout at
 *   payload_28: its x at +0x04; the title scale at the parent's +0x24 -> +0x18).
 * Out: nothing.
 * Side effects: states 0/0xFE (unless the menu's mode is 1) refresh the box's layout
 *   (panel_record_step, panel_record_update_corners), draw the frame item save_titled_box_frame_sprite and the three title
 *   items save_titled_box_title_sprites scaled by the parent's +0x18, then the box's help text; state
 *   0xFF sets the kill flag. With --widescreen the box is drawn at the wide frame's left
 *   side (skies_widescreen_pin), cut at its edge as at 4:3; while it waits at x -240, its
 *   art reaching onto the screen moves out with the backdrop's pinned border
 *   (skies_widescreen_offside), which is the frame's side even when the pin stops short
 *   of it (--hud-aspect). Port only, off by default.
 * Confirmed: the s35 replay's save screen (frame 2100): the box's shadow, x -240..11,
 *   is drawn through menu_sprites_draw_run from here (a backtrace of the quads at the old edge);
 *   docs/widescreen.md. The Yes/No boxes and their x (a log of +0x04 and +0x24 each
 *   frame, title Load and in-game Save, 2026-11-23): resting at 4 and -8, the No box's
 *   left end x -8..8 and shadow -8..10; waiting at -240.
 */
extern void skies_widescreen_offside(int on);

void save_display_draw_titled_box(SaveDisplayDrawTitledBoxRecord *self) {
    SaveDisplayDrawTitledBoxPayload28 *payload;
    f32 x;
    f32 y;
    f32 saved;
    const int skies_pin = skies_widescreen_pin(SKIES_PIN_LEFT); /* skies: --widescreen edge pin */

    switch (self->state_19) {
    case 0:
    case 0xfe:
        if (self->payload_24->mode == 1) {
            break;
        }

        panel_record_step(self->payload_28);
        panel_record_update_corners(self->payload_28);

        /* --widescreen: parked off the left (resting at the x it waits at between uses,
         * where save_display_create_titled_box_task put it), the box stays on the
         * backdrop's torn edge (skies_widescreen_offside, docs/widescreen.md); on the
         * screen or sliding, it is cut at the 4:3 edge as at 4:3. Port only, off by
         * default. */
        skies_widescreen_offside(self->payload_28->field_04 == -240.0f);
        payload = self->payload_28;
        menu_sprites_draw_run(
            ((char *)&menu_resource_root) + 8,
            save_titled_box_frame_sprite,
            1,
            &payload->field_2c,
            payload->field_00,
            1.0f,
            1.0f);

        payload = self->payload_28;
        menu_sprites_draw_run(
            ((char *)&menu_resource_root) + 8,
            save_titled_box_title_sprites,
            3,
            &payload->field_24,
            payload->field_00,
            payload->field_34 * ((SaveDisplayFadeTaskParentPayload *)TASK_SLOT0(self->parent_08))->field_18,
            1.0f);

        saved = text_style_get_depth();
        payload = self->payload_28;
        y = 19.0f + payload->field_28;
        x = 74.0f + payload->field_24;
        if (payload->field_4c != 0) {
            text_colour_stack_push();
            text_style_set_colour(0xff201008);
            text_style_set_depth(-27.5f + self->payload_28->field_00);
            text_queue_at_position((s32)x, (s32)y, self->payload_28->field_4c);
            text_colour_stack_pop(1);
        }
        text_style_set_depth(saved);
        skies_widescreen_offside(0);
        break;
    case 0xff:
        self->flags_18 |= 0x40;
        break;
    }
    skies_widescreen_pin(skies_pin);
}

/* --- 0x801A5EB4: create the save menu display task run by save_display_draw_choice_box --- */

SaveDisplayCreateChoiceBoxTaskObject *save_display_create_choice_box_task(void *owner, int selector_wide) { u16 selector = (u16)selector_wide; /* skies: narrowed on entry, as on PowerPC */
    SaveDisplayCreateChoiceBoxTaskObject *object = task_create_after_parent(owner, save_display_draw_choice_box);

    object->payload_24 = arena_allocate_counted_flagged_list0(1, 0x58);
    object->payload_28 = arena_allocate_counted_flagged_list0(1, 0x6c);
    object->payload_24->field_00 = 0;
    object->payload_28->field_40 = 0;
    object->payload_28->field_54 = selector;

    if (selector == 0) {
        object->payload_28->field_00 = -4200.0f;
        object->payload_28->field_04 = -340.0f;
        object->payload_28->field_0c = -340.0f;
        object->payload_28->field_08 = 100.0f;
        object->payload_28->field_10 = 100.0f;
        object->payload_28->field_4c = (void *)skies_language_string(save_choice_text_upper); /* skies: language */
    } else {
        object->payload_28->field_00 = -4150.0f;
        object->payload_28->field_04 = -340.0f;
        object->payload_28->field_0c = -340.0f;
        object->payload_28->field_08 = 164.0f;
        object->payload_28->field_10 = 164.0f;
        object->payload_28->field_4c = (void *)skies_language_string(save_choice_text_lower); /* skies: language */
    }

    object->payload_28->field_34 = 1.0f;
    panel_record_reset_to_lower(object->payload_28);
    return object;
}

/* --- 0x801A5FD8: draw a battle command choice box --- */

/*
 * Departure from the decomp: the
 * choice table at save_text_window_sprites + 0x12C (the tail of lbl_802B4B04) keeps retail layout
 * in the retail image, four {item list, count} pairs of 32-bit words whose list words
 * are retail addresses, which are guest addresses (config/data_layouts.json); the
 * decomp's `DrawChoice { void *; void *; }` read them as 8-byte host pointers. They
 * are read as GuestPtr and u32 and converted with HOST(). The task's flags and state
 * are read at host +0x18/+0x19 (SkiesTask), where the decomp's `u8 pad_0c[0x0c]` after
 * the 8-byte parent pointer put them at +0x1C/+0x1D. menu_sprites_draw_run is declared with its
 * definition's parameter list, in its order (entries, items, count, origin, z,
 * scales), as porting rules asks of a host build.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008; Decision 0012.
 *
 * States 0/0xFE (unless the menu's mode is 1) refresh the box's layout (panel_record_step,
 * panel_record_update_corners) and, once its width passes the threshold, draw the frame item (pool
 * +0xA0), the three title items (pool +0x64) and the selector's choice for whether its
 * command is available (memory_card_probe_status 0 or 5), dimmed when it is not, then its help text
 * at (90, 19) from the box; state 0xFF sets the kill flag.
 *
 * These are the card screen's "Slot A" and "Slot B" buttons (displays 3 and 4, selector 0
 * and 1). With --save-files (decision 0032) slot B's button is never drawn (it still steps,
 * so the menu's wait for its slide ends as in card mode) and slot A's keeps its panel but
 * names the list's page, "Page 2/14", where "Slot A" was, without the card icon.
 *
 * save_display_draw_choice_box: a card slot button.
 * Game: the save and load screens' Slot A and Slot B buttons at the left (with
 *   --save-files, the page box).
 * In: self: the button task (its layout and selector at payload_28).
 * Out: nothing.
 * Side effects: as above. With --widescreen the button is drawn at the wide frame's left
 *   side, its text with it (skies_widescreen_pin; port only, off by default).
 * Confirmed: the left pin from captures of the title Load and in-game Save screens, card
 *   mode and --save-files, at 4:3, 16:9, 21:9 and 32:9 (2026-11-24, docs/widescreen.md).
 */

/* The task header (task.h): flags +0x18, state +0x19, slots from host +0x28. */

/* A choice: an item list (guest address) and its count, retail layout. */

void save_display_draw_choice_box(SaveDisplayDrawChoiceBoxRecord *self) {
    SaveDisplayDrawChoiceBoxPayload28 *payload;
    f32 x;
    f32 y;
    f32 saved;
    char *resources = save_text_window_sprites;
    void *renderer;
    DrawChoice (*choices)[2];
    f32 *position;
    s32 status;
    unsigned int enabled;
    const int skies_pin = skies_widescreen_pin(SKIES_PIN_LEFT); /* skies: --widescreen edge pin */

    switch (self->state_19) {
    case 0:
    case 0xfe:
        if (self->payload_24->mode == 1) {
            break;
        }

        panel_record_step(self->payload_28);
        panel_record_update_corners(self->payload_28);

        payload = self->payload_28;
        if (skies_save_files && payload->selector != 0) {
            break; /* skies: --save-files, no slot B button (decision 0032) */
        }
        if (payload->width > -320.0f) {
            renderer = ((char *)&menu_resource_root) + 8;
            menu_sprites_draw_run(renderer, resources + 0xA0, 1, &payload->field_2c, payload->field_00, 1.0f,
                        1.0f);

            payload = self->payload_28;
            menu_sprites_draw_run(renderer, resources + 0x64, 3, &payload->field_24, payload->field_00,
                        payload->field_34 * ((SaveDisplayFadeTaskParentPayload *)TASK_SLOT0(self->parent_08))->field_18, 1.0f);

            if (skies_save_files) {
                /* skies: --save-files (decision 0032): slot A's button names the list's
                 * page instead of the card. */
                payload = self->payload_28;
                saved = text_style_get_depth();
                text_colour_stack_push();
                text_style_set_colour(0xff201008);
                text_style_set_depth(-27.5f + payload->field_00);
                text_queue_at_position((s32)(90.0f + payload->field_24), (s32)(19.0f + payload->field_28),
                                       (void *)skies_save_files_page_label());
                text_colour_stack_pop(1);
                text_style_set_depth(saved);
                break;
            }
            status = memory_card_probe_status(self->payload_28->selector);
            if (status == 0 || status == 5) {
                enabled = 1;
                self->payload_28->field_34 = 1.0f;
            } else {
                enabled = 0;
                self->payload_28->field_34 = 0.7f;
            }
            {
                SaveDisplayDrawChoiceBoxPayload28 *current = self->payload_28;

                choices = (DrawChoice (*)[2])(resources + 0x12C);
                position = &current->field_24;
                menu_sprites_draw_run(renderer, HOST(choices[current->selector][enabled].resource),
                            (s32)choices[current->selector][enabled].count, position, current->field_00,
                            ((SaveDisplayFadeTaskParentPayload *)TASK_SLOT0(self->parent_08))->field_18 *
                                (enabled ? current->field_34 : 0.7f * current->field_34),
                            1.0f);
            }

            saved = text_style_get_depth();
            payload = self->payload_28;
            y = 19.0f + payload->field_28;
            x = 90.0f + payload->field_24;
            if (payload->field_4c != 0) {
                text_colour_stack_push();
                text_style_set_colour(0xff201008);
                text_style_set_depth(-27.5f + self->payload_28->field_00);
                text_queue_at_position((s32)x, (s32)y, self->payload_28->field_4c);
                text_colour_stack_pop(1);
            }
            text_style_set_depth(saved);
        }
        break;
    case 0xff:
        self->flags_18 |= 0x40;
        break;
    }
    skies_widescreen_pin(skies_pin);
}

/* --- 0x801A6244: create the save menu display task run by save_display_draw_three_item_box --- */

SaveDisplayCreateThreeItemTaskObject *save_display_create_three_item_task(void *owner, int selector_wide) { u16 selector = (u16)selector_wide; /* skies: narrowed on entry, as on PowerPC */
    SaveDisplayCreateThreeItemTaskObject *object = task_create_after_parent(owner, save_display_draw_three_item_box);

    object->payload_24 = arena_allocate_counted_flagged_list0(1, 0x58);
    object->payload_28 = arena_allocate_counted_flagged_list0(1, 0x6c);
    object->payload_24->field_00 = 0;
    object->payload_28->field_40 = 0;
    object->payload_28->field_00 = -4100.0f;
    object->payload_28->field_04 = -340.0f;
    object->payload_28->field_0c = -340.0f;
    object->payload_28->field_08 = 36.0f;
    object->payload_28->field_10 = 36.0f;
    object->payload_28->field_1c = 105.0f;
    object->payload_28->field_20 = 18.0f;
    object->payload_28->field_34 = 1.0f;
    object->payload_28->field_54 = selector;

    if (selector == 0) {
        object->payload_28->field_4c = (void *)skies_language_string(save_box_help_text0); /* skies: language */
    } else {
        object->payload_28->field_4c = save_box_help_text1;
    }

    return object;
}

/* --- 0x801A6344: draw a three-item menu box --- */

/*
 * Departure from the decomp: the task's
 * flags and state are read at host +0x18/+0x19 (SkiesTask, task.h), where the decomp's
 * `u8 pad_0c[0x0C]` after the 8-byte parent pointer put them at +0x1C/+0x1D.
 * menu_sprites_draw_run is declared with its definition's parameter list, in its order (entries,
 * items, count, origin, z, scales), as porting rules asks of a host build.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009.
 *
 * States 0/0xFE (unless the menu's mode is 1) refresh the box's layout (panel_record_step),
 * draw the three items save_three_item_box_sprites scaled by the parent's +0x18 and the box's help
 * text; state 0xFF sets the kill flag.
 *
 * save_display_draw_three_item_box: the save menu's title box.
 * Game: the "Save" or "Load" box at the top left of the save and load screens.
 * In: self: the box task (its layout and text at payload_28; the parent's scale).
 * Out: nothing.
 * Side effects: as above. With --widescreen the box is drawn at the wide frame's left
 *   side, its text with it (skies_widescreen_pin; port only, off by default).
 * Confirmed: the left pin from captures of the title Load and in-game Save screens, card
 *   mode and --save-files, at 4:3, 16:9, 21:9 and 32:9 (2026-11-24, docs/widescreen.md).
 */

void save_display_draw_three_item_box(SaveDisplayDrawThreeItemBoxObject *self) {
    SaveDisplayDrawThreeItemBoxPayload28 *payload;
    f32 x;
    f32 y;
    f32 saved;
    const int skies_pin = skies_widescreen_pin(SKIES_PIN_LEFT); /* skies: --widescreen edge pin */

    switch (self->state_19) {
    case 0:
    case 0xfe:
        if (self->payload_24->mode == 1) {
            break;
        }

        panel_record_step(self->payload_28);
        payload = self->payload_28;
        menu_sprites_draw_run(
            ((char *)&menu_resource_root) + 8,
            save_three_item_box_sprites,
            3,
            &payload->field_04,
            payload->field_00,
            payload->field_34 * ((SaveDisplayFadeTaskParentPayload *)TASK_SLOT0(self->parent_08))->field_18,
            1.0f);

        saved = text_style_get_depth();
        y = 18.0f + self->payload_28->field_08;
        x = 105.0f + self->payload_28->field_04;
        if (self->payload_28->field_4c != 0) {
            text_colour_stack_push();
            text_style_set_colour(0xff201008);
            text_style_set_depth(-27.5f + self->payload_28->field_00);
            text_queue_at_position(
                (s32)x,
                (s32)y,
                self->payload_28->field_4c);
            text_colour_stack_pop(1);
        }
        text_style_set_depth(saved);
        break;
    case 0xff:
        self->flags_18 |= 0x40;
        break;
    }
    skies_widescreen_pin(skies_pin);
}

/* --- 0x801A64B4: set the card menu's help text --- */

/*
 * Departure from the decomp: the menu's
 * payload is task slot 0, at host +0x28 (task.h), where the decomp read eight bytes at
 * retail +0x24; the help window is display 0, a guest address at the payload's retail
 * +0x20C (card_menu.h) read through HOST(), where the decomp read an 8-byte pointer
 * over displays 0 and 1. The window's record (its task's slot 1, retail +0x28) is the
 * 0x6C-byte record save_display_create_sibling_task allocates, whose text pointer save_display_text_window_task reads as a
 * host pointer at host +0x50 (`u8 pad_38[0x14]; void *field_4c`); the decomp stored the
 * table's 32-bit retail address at +0x4C. The message table card_menu_help_texts keeps retail
 * layout, 32-bit words holding retail addresses, which are guest addresses
 * (config/retail_data.json swaps it as words), so the entry is converted with HOST()
 * and stored as that host pointer. Entry 0 is 0 and stays NULL.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 (guest addresses), Decision 0009 (task header) and Decision 0016
 * (card menu payload).
 *
 * Sets the help window's text to message card_menu_help_texts[index] when the window exists.
 */

/* The help window's record (save_display_create_sibling_task, save_display_text_window_task): its text at retail +0x4C. */

void card_menu_set_help_text(void *object, int index_wide) {
    unsigned char index = (unsigned char)index_wide; /* narrowed on entry, as on PowerPC */
    CardMenu *state = CARD_MENU(object);

    if (state->displays_20C[0] != 0) {
        CardMenuSetHelpTextRecord *output = CARD_MENU_DISPLAY_VALUE(state, 0);
        output->text_4c = HOST(card_menu_help_texts[index]);
    }
}

/* --- 0x801A64E0: finish the card menu displays' animations --- */

/*
 * Departure from the decomp: the sixteen displays are guest addresses at the payload's retail
 * +0x20C + 4k (card_menu.h), read through HOST(); the decomp's loop read an 8-byte
 * pointer at each 4-byte step, two words at a time. A display's panel record is
 * its task's slot 1 (retail +0x28), at host +0x30 (task.h), where the decomp's
 * `char pad_00[0x28]` view read slot 0; the menu's payload is task slot 0.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 (guest addresses), Decision 0009 (task header) and Decision 0016
 * (card menu payload).
 *
 * Finishes the current animation (panel_record_finish_animation) of each display that exists and has a
 * record.
 */

void card_menu_finish_animations(CardMenuFinishAnimationsOwner *owner) {
    int index;

    for (index = 0; index < 16; index++) {
        CardMenuFinishAnimationsResource *resource = HOST(owner->inner_24->displays_20C[index]);

        if (resource != 0 && resource->inner_28 != 0) {
            panel_record_finish_animation(resource->inner_28);
        }
    }
}

/* --- 0x801A6554: is any card menu display animating --- */

/*
 * Departure from the decomp: the
 * sixteen displays are guest addresses at the payload's retail +0x20C + 4k
 * (card_menu.h), read through HOST(); the decomp's loop read an 8-byte pointer at
 * each 4-byte step, two words at a time. A display's panel record is its task's
 * slot 1 (retail +0x28), at host +0x30 (task.h), where the decomp's `char pad_00[0x28]`
 * view read slot 0; the menu's payload is task slot 0.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 (guest addresses), Decision 0009 (task header) and Decision 0016
 * (card menu payload).
 *
 * Returns 1 as soon as panel_record_is_animating is nonzero for an existing display's record, else 0.
 */

int card_menu_any_display_animating(CardMenuFinishAnimationsOwner *owner) {
    int index;

    for (index = 0; index < 16; index++) {
        CardMenuFinishAnimationsResource *resource = HOST(owner->inner_24->displays_20C[index]);

        if (resource != 0 && panel_record_is_animating(resource->inner_28) != 0) {
            return 1;
        }
    }
    return 0;
}

/* --- 0x801A65D4: close every card menu display --- */

/*
 * Departure from the decomp: the sixteen
 * displays are guest addresses at the payload's retail +0x20C + 4k (card_menu.h), read
 * through HOST() and cleared to 0; the decomp's view declared them 8-byte pointers,
 * which read and cleared host +0x210..+0x28F, past the displays over the scan task, the
 * flags, the descriptor and the results and off the 0x270-byte block. The menu's
 * payload is task slot 0, at host +0x28 (task.h), where the decomp's `char
 * pad_00[0x24]` view already put it.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 (guest addresses), Decision 0009 (task header) and Decision 0016
 * (card menu payload).
 *
 * Releases each display task that exists (task_release) and clears its word.
 */

void card_menu_close_displays(CardMenuFinishAnimationsOwner *owner) {
    int index;

    for (index = 0; index < 16; index++) {
        void *resource = HOST(owner->inner_24->displays_20C[(unsigned short)index]);

        if (resource != 0) {
            task_release(resource);
            owner->inner_24->displays_20C[(unsigned short)index] = 0;
        }
    }
}

/* --- 0x801A6650: close one card menu display --- */

/*
 * Departure from the decomp: display k is
 * a guest address at the payload's retail +0x20C + 4k (card_menu.h), read through
 * HOST() and cleared to 0; the decomp's view declared the displays 8-byte pointers at
 * an 8-byte stride from host +0x210. The menu's payload is task slot 0, at host +0x28
 * (task.h), where the decomp's `char pad_00[0x24]` view already put it.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 (guest addresses), Decision 0009 (task header) and Decision 0016
 * (card menu payload); Decision 0013 (8- and 16-bit parameters).
 *
 * Releases display `index`'s task when it exists (task_release) and clears its word.
 */

void card_menu_close_display(CardMenuCloseDisplayOwner *owner, int index_wide) {
    unsigned short index = (unsigned short)index_wide; /* narrowed on entry, as on PowerPC */
    void *resource = HOST(owner->inner_24->slots_20C[index]);

    if (resource != 0) {
        task_release(resource);
        owner->inner_24->slots_20C[index] = 0;
    }
}

/* --- 0x801A66AC: draw the blinking cursor of a save display --- */

/*
 * save_display_draw_blinking_cursor: draw the blinking cursor of a save display.
 *
 * Game: the small triangle that blinks on a card menu window waiting for a button: drawn for 8
 *   frames, hidden for 8.
 * In: object (a display task, or null for nothing).
 * Out: none.
 * Side effects: increments the display's tick counter (record +0x44) and, on the visible half,
 *   queues the triangle of save_cursor_triangle moved to the panel's position. With --widescreen the
 *   triangle moves as the message box does where it sits (save_display_box_pin; port only,
 *   off by default).
 * Confirmed: read from the code and the decompiled source; the move from captures of
 *   the in-game Save screen's "Saving completed" at 16:9 and 21:9 (2026-11-24).
 */
void save_display_draw_blinking_cursor(SaveDisplayDrawBlinkingCursorObject *object)
{
    SaveDisplayDrawBlinkingCursorTriangle triangle = save_cursor_triangle;

    if (object != 0) {
        if ((++object->inner_24->ticks_44 & 8) == 0) {
            u32 i;
            ColouredVertex *vertex;
            f32 sum;

            vertex = triangle.vertices;
            for (i = 0; i < 3; i++, vertex++) {
                sum = 264.0f + (18.0f + vertex->position.x);
                vertex->position.x = sum + object->position_28->x_04;
                sum = 48.0f + (16.0f + vertex->position.y);
                vertex->position.y = sum + object->position_28->y_08;
                vertex->position.z = screen_depth_map_range(-0.1f);
            }
            /* skies: --widescreen, on the message box where it sits (save_display_box_pin) */
            const int skies_pin = save_display_box_pin(triangle.vertices[0].position.x);

            primitive_coloured_strip_2d(triangle.vertices, 3, 0);
            skies_widescreen_pin(skies_pin);
        }
    }
}

/* --- 0x801A6824: free the card menu's location file --- */

/*
 * Departure from the decomp: the
 * file is held in the payload's retail +0x204 word as a guest address (card_menu.h,
 * stored by card_menu_load_location_file) and read through HOST(); the decomp's view read an 8-byte
 * host pointer over +0x204..+0x20B, the file and backdrop words, and cleared both.
 * The payload is task slot 0, at host +0x28 (task.h), where the decomp's `char
 * pad_00[0x24]` view already put it.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 (guest addresses), Decision 0009 (task header) and Decision 0016
 * (card menu payload).
 *
 * When the payload holds a file, frees it (arena_free_list0_clone) and clears the word.
 */

void card_menu_free_location_file(CardMenuFreeLocationFileOwner *owner) {
    void *resource = HOST(owner->inner_24->resource_204);

    if (resource != 0) {
        arena_free_list0_clone(resource);
        owner->inner_24->resource_204 = 0;
    }
}

/* --- 0x801A686C: load the card menu's location file --- */

/*
 * Departure from the decomp: the
 * file file_load_whole returns is stored in the payload's retail +0x204 word as a guest
 * address (card_menu.h) and read back through HOST(); the decomp's view stored an
 * 8-byte host pointer over +0x204..+0x20B, the file and backdrop words. The payload
 * is task slot 0, at host +0x28 (task.h), where the decomp's `char pad_00[0x24]` view
 * already put it.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 (guest addresses), Decision 0009 (task header) and Decision 0016
 * (card menu payload).
 *
 * Loads the file card_menu_load_location_file_path names (file_load_whole) into the payload's +0x204 and, when
 * it loaded, sets the location (+0x10) to the map cell code worldmap_region_code_at_player looks up in it.
 */

void card_menu_load_location_file(CardMenuLoadLocationFileOwner *owner) {
    owner->inner_24->resource_204 = GUEST(file_load_whole(card_menu_load_location_file_path));
    if (owner->inner_24->resource_204 != 0) {
        owner->inner_24->value_10 = worldmap_region_code_at_player(HOST(owner->inner_24->resource_204));
    }
}

/* --- 0x801A68C4: build the save image for the card menu --- */

/*
 * card_menu_build_save_image: build the save image for the card menu.
 *
 * Game: when the card menu opens for saving, builds the save image from the running game
 *   (save_build_image_from_game) and copies what the list shows about it into the menu record:
 *   the location id, the byte script_byte_variables +0x32, the play time word, a level byte and four more
 *   bytes.
 * In: owner (the card menu task).
 * Out: none.
 * Side effects: stores the image at task +0x28 and fills the menu record's +0x1D8..+0x1E9; clears
 *   the image's word +0x31EC.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void card_menu_build_save_image(CardMenuBuildSaveImageOwner *owner) {
    owner->resource_28 = save_build_image_from_game();
    *(u16 *)((char *)owner->resource_28 + 0x31E8) = owner->inner_24->value_010;
    *(u16 *)((char *)owner->resource_28 + 0x31EA) = script_byte_variables[0x32];
    owner->inner_24->value_1E0 = 0;
    *(int *)((char *)owner->resource_28 + 0x31EC) = 0;
    owner->inner_24->flag_1D8 = 1;
    owner->inner_24->value_1DC =
        *(u16 *)((char *)owner->resource_28 + 0x31EA);
    owner->inner_24->value_1DE = owner->inner_24->value_010;
    owner->inner_24->value_1E0 =
        *(int *)((char *)owner->resource_28 + 0x31EC);
    owner->inner_24->value_1E4 =
        *(s8 *)((char *)owner->resource_28 + 0x1B);
    owner->inner_24->bytes_1E6[0] = *((u8 *)owner->resource_28 + 0x338);
    owner->inner_24->bytes_1E6[1] = *((u8 *)owner->resource_28 + 0x339);
    owner->inner_24->bytes_1E6[2] = *((u8 *)owner->resource_28 + 0x33A);
    owner->inner_24->bytes_1E6[3] = *((u8 *)owner->resource_28 + 0x33B);
}

/* --- 0x801A69BC: releases the save-menu shared resource set (menu_resource_root_release; argument unused) --- */

/* Releases the save-menu shared resource set (menu_resource_root_release; argument unused). */
void save_menu_release_shared_resources(void* object) {
    menu_resource_root_release(object);
}

/* --- 0x801A69DC: loads the save-menu shared resources from "/field/save_hrs.mll" --- */

/* Loads the save-menu shared resources from "/field/save_hrs.mll". */
void save_menu_load_shared_resources(void) {
    menu_resource_root_load(save_menu_load_shared_resources_path);
}

/* --- 0x801A6A04: map a card library result to the menu's status --- */

/*
 * memory_card_map_status: map a card library result to the menu's status.
 *
 * Game: turns a GameCube card library result into the status the card menu works with: ready and
 *   busy (0, -1) give 0, wrong device (-2) gives 5, no card (-3) gives 1, an I/O error (-5) gives
 *   4, broken or wrongly encoded (-6, -13) give 2, anything else 8.
 * In: value (the card library result).
 * Out: the status.
 * Side effects: none.
 * Confirmed: read from the code and the decompiled source; not traced in a run; the
 *   meaning of the result codes is the SDK's
 */
int memory_card_map_status(int value) {
    switch (value) {
    case -1:
    case 0:
        return 0;
    case -2:
        return 5;
    case -3:
        return 1;
    case -5:
        return 4;
    case -13:
    case -6:
        return 2;
    default:
        return 8;
    }
}

/* --- 0x801A6A58: maps a card status class (row 0-8) and screen column to a save-menu help message index --- */

/* Maps a card status class (row 0-8) and screen column to a save-menu help
 * message index; out-of-range statuses give 0x29.
 */
u8 save_menu_help_message_index(s32 column, s32 row_index) {
    if (row_index >= 0 && row_index < 9) {
        u8* row = save_help_messages[row_index];
        return row[column];
    }
    return 0x29;
}
