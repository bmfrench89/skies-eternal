/*
 * shop_panels: the shop and list panels: backdrop, discovery list, item lists and detail, stat comparison, the bounty poster.
 */

#include "guest.h"
#include "widescreen_pin.h" /* skies: --widescreen edge pins */
#include "shop_state.h"
#include "task.h"
#include "resource_root.h"
#include "panel_record.h"
#include "game_progress.h"
#include "vec3f.h"
#include "sprite.h"

typedef signed short s16;

typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef signed int s32;
typedef float f32;
typedef signed char s8;

typedef struct ShopCreateBackdropTaskChild {
    char pad_00[4];
    char field_04;
} ShopCreateBackdropTaskChild;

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
} Object;

typedef struct ShopLabelWindowTaskPayload24 {
    u8 mode;
} ShopLabelWindowTaskPayload24;

typedef struct ShopLabelWindowTaskPayload28 {
    f32 field_00;
    f32 field_04;
    f32 field_08;
    char pad_0c[0x4a];
    u16 field_56;
} ShopLabelWindowTaskPayload28;

typedef struct ShopLabelWindowTaskRecord {
    char pad_00[0x18];
    u8 flags18;
    u8 state19;
    char pad_1a[0xa];
    ShopLabelWindowTaskPayload24 *payload24;
    ShopLabelWindowTaskPayload28 *payload28;
} ShopLabelWindowTaskRecord;

typedef struct ShopLabelWindowCreatePayload24 {
    u8 field_00;
} ShopLabelWindowCreatePayload24;

typedef struct ShopLabelWindowCreatePayload28 {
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
    f32 field_38;
    u8 pad_3c[0x04];
    u8 field_40;
} ShopLabelWindowCreatePayload28;

typedef struct ShopLabelWindowCreateTask {
    u8 pad_00[0x24];
    ShopLabelWindowCreatePayload24 *payload_24;
    ShopLabelWindowCreatePayload28 *payload_28;
    u32 field_2c;
} ShopLabelWindowCreateTask;

typedef struct ShopIconWindowTaskPayload28 {
    f32 field_00;
    f32 field_04;
    f32 field_08;
} ShopIconWindowTaskPayload28;

typedef struct ShopIconWindowTaskTask {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 state_19;
    u8 pad_1a[0x0a];
    ShopLabelWindowTaskPayload24 *payload_24;
    ShopIconWindowTaskPayload28 *payload_28;
} ShopIconWindowTaskTask;

typedef struct DiscoveryDetailWindowTaskPayload28 {
    f32 field_00;
    f32 field_04;
    f32 field_08;
    u8 pad_0c[0x18];
    f32 field_24;
    f32 field_28;
    f32 field_2c;
    u8 pad_30[0x04];
    f32 field_34;
    f32 field_38;
    u8 pad_3c[0x10];
    void *field_4c;
} DiscoveryDetailWindowTaskPayload28;

typedef struct DiscoveryDetailWindowTaskTask {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 state_19;
    u8 pad_1a[0x0a];
    ShopLabelWindowTaskPayload24 *payload_24;
    DiscoveryDetailWindowTaskPayload28 *payload_28;
    s32 field_2c;
} DiscoveryDetailWindowTaskTask;

typedef struct DiscoveryDetailCreateWindowTaskPayload28 {
    f32 field_00;
    f32 field_04;
    f32 field_08;
    f32 field_0c;
    f32 field_10;
    u8 pad_14[0x08];
    f32 field_1c;
    f32 field_20;
    f32 field_24;
    f32 field_28;
    f32 field_2c;
    u8 pad_30[0x04];
    f32 field_34;
    f32 field_38;
    u8 pad_3c[0x04];
    u8 field_40;
    u8 pad_41[0x0b];
    void *field_4c;
} DiscoveryDetailCreateWindowTaskPayload28;

typedef struct DiscoveryDetailCreateWindowTaskTask {
    u8 pad_00[0x24];
    ShopLabelWindowTaskPayload24 *payload_24;
    DiscoveryDetailCreateWindowTaskPayload28 *payload_28;
    u32 field_2c;
} DiscoveryDetailCreateWindowTaskTask;

typedef struct DiscoveryDetailCreateWindowTaskEntry {
    GuestPtr field_00;
    GuestPtr field_04;
    GuestPtr field_08;
    u8 pad_0c[0x1c];
} DiscoveryDetailCreateWindowTaskEntry;

typedef struct ShopWantedListWindowTaskPayload30 {
    f32 field_00;
    f32 field_04;
    f32 field_08;
    f32 field_0c;
    f32 field_10;
    u16 field_14;
    u8 pad_16[0x02];
    u16 field_18;
    u16 field_1a;
    u8 pad_1c[0x02];
    u8 field_1e;
    u8 field_1f;
} ShopWantedListWindowTaskPayload30;

typedef struct ShopWantedListWindowTaskTask {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 state_19;
    u8 pad_1a[0x0a];
    ShopLabelWindowTaskPayload24 *payload_24;
    ShopLabelWindowCreatePayload28 *payload_28;
    u32 field_2c;
    ShopWantedListWindowTaskPayload30 *payload_30;
} ShopWantedListWindowTaskTask;

typedef struct DiscoveryListWindowTaskPayload38 {
    f32 field_00;
    f32 field_04;
    u16 field_08;
} DiscoveryListWindowTaskPayload38;

typedef struct DiscoveryListWindowTaskTask {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 state_19;
    u8 pad_1a[0x0a];
    ShopLabelWindowTaskPayload24 *payload_24;
    ShopLabelWindowCreatePayload28 *payload_28;
    u32 field_2c;
    ShopWantedListWindowTaskPayload30 *payload_30;
    u8 pad_34[0x04];
    DiscoveryListWindowTaskPayload38 *payload_38;
} DiscoveryListWindowTaskTask;

typedef struct DiscoveryListWindowTaskState {
    u8 pad_00[0x04];
    u16 field_04;
    u16 field_06;
} DiscoveryListWindowTaskState;

typedef struct DiscoveryListDrawPagePayload24 {
    u8 pad_00[0x08];
    u32 field_08;
} DiscoveryListDrawPagePayload24;

typedef struct DiscoveryListDrawPagePayload28 {
    f32 field_00;
    f32 x_04;
    f32 y_08;
} DiscoveryListDrawPagePayload28;

typedef struct DiscoveryListDrawPagePayload30 {
    u8 pad_00[0x18];
    u16 page_18;
} DiscoveryListDrawPagePayload30;

typedef struct DiscoveryListDrawPageTask {
    u8 pad_00[0x24];
    DiscoveryListDrawPagePayload24 *payload_24;
    DiscoveryListDrawPagePayload28 *payload_28;
    u8 pad_2c[0x04];
    DiscoveryListDrawPagePayload30 *payload_30;
} DiscoveryListDrawPageTask;

typedef struct DiscoveryListDrawPageSlot {
    s8 kind_00;
    s8 flag_01;
    s16 index_02;
    u8 pad_04[0x02];
} DiscoveryListDrawPageSlot;

typedef struct DiscoveryListDrawPageState {
    u8 pad_00[0x06];
    u16 count_06;
    DiscoveryListDrawPageSlot slots_08[1];
} DiscoveryListDrawPageState;

typedef struct DiscoveryListDrawPageEntry {
    u8 pad_00[0x04];
    GuestPtr text_04;
    u8 pad_08[0x20];
} DiscoveryListDrawPageEntry;

typedef struct ShopWantedListWindowCreatePayload24 {
    u8 field_00;
    u8 pad_01[0x07];
    u32 field_08;
} ShopWantedListWindowCreatePayload24;

typedef struct ShopWantedListWindowCreatePayload30 {
    u8 pad_00[0x18];
    u16 field_18;
    u16 field_1a;
    u8 pad_1c[0x02];
    u8 field_1e;
    u8 field_1f;
} ShopWantedListWindowCreatePayload30;

typedef struct ShopWantedListWindowCreateTask {
    u8 pad_00[0x24];
    ShopWantedListWindowCreatePayload24 *payload_24;
    ShopLabelWindowCreatePayload28 *payload_28;
    u32 field_2c;
    ShopWantedListWindowCreatePayload30 *payload_30;
    u8 pad_34[0x04];
    void *payload_38;
} ShopWantedListWindowCreateTask;

typedef struct ShopEquipmentComparisonTaskPayload24 {
    u8 mode;
    u8 pad_01[0x0f];
    u32 field_10;
} ShopEquipmentComparisonTaskPayload24;

typedef struct ShopEquipmentComparisonTaskPayload28 {
    f32 field_00;
    u8 pad_04[0x20];
    f32 field_24;
    u8 pad_28[0x0c];
    f32 field_34;
    u8 pad_38[0x1c];
    u16 field_54;
} ShopEquipmentComparisonTaskPayload28;

typedef struct ShopEquipmentComparisonTaskObject {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 state_19;
    u8 pad_1a[0x0a];
    ShopEquipmentComparisonTaskPayload24 *payload_24;
    ShopEquipmentComparisonTaskPayload28 *payload_28;
    ShopEquipmentComparisonTaskPayload28 *payload_2c;
} ShopEquipmentComparisonTaskObject;

typedef struct ShopEquipmentComparisonTaskTableEntry {
    void *field_00;
    void *field_04;
} ShopEquipmentComparisonTaskTableEntry;

typedef struct ShopEquipmentComparisonCreatePayload28 {
    f32 field_00;
    f32 field_04;
    f32 field_08;
    f32 field_0c;
    f32 field_10;
    u8 pad_14[0x1c];
    f32 field_30;
    f32 field_34;
    f32 field_38;
    u8 pad_3c[0x04];
    u8 field_40;
    u8 pad_41[0x11];
    u16 field_52;
    u16 field_54;
    u16 field_56;
} ShopEquipmentComparisonCreatePayload28;

typedef struct ShopEquipmentComparisonCreateTask {
    u8 pad_00[0x24];
    ShopLabelWindowTaskPayload24 *payload_24;
    ShopEquipmentComparisonCreatePayload28 *payload_28;
    ShopEquipmentComparisonCreatePayload28 *payload_2c;
} ShopEquipmentComparisonCreateTask;

typedef struct ShopDrawEquipmentComparisonStats {
    s16 id;
    s16 category;
    s16 element;
    s16 values[8];
    s16 tail;
} ShopDrawEquipmentComparisonStats;

typedef struct ShopDrawEquipmentComparisonMemberBlock {
    ShopDrawEquipmentComparisonStats stats;
    u32 colors[7];
} ShopDrawEquipmentComparisonMemberBlock;

typedef struct ShopDrawEquipmentComparisonMember {
    u8 pad_00[0x04];
    ShopDrawEquipmentComparisonStats equip[2];
    ShopDrawEquipmentComparisonMemberBlock blocks[2];
} ShopDrawEquipmentComparisonMember;

typedef struct ShopDrawEquipmentComparisonShipBlock {
    ShopDrawEquipmentComparisonStats stats;
    u32 colors[8];
    u8 pad_38[0x04];
} ShopDrawEquipmentComparisonShipBlock;

typedef struct ShopDrawEquipmentComparisonShip {
    ShopDrawEquipmentComparisonShipBlock blocks[2];
    ShopDrawEquipmentComparisonStats equip[2];
} ShopDrawEquipmentComparisonShip;

typedef struct ShopDrawEquipmentComparisonRoster {
    ShopDrawEquipmentComparisonMember members[4];
    ShopDrawEquipmentComparisonShip ships[1];
} ShopDrawEquipmentComparisonRoster;

typedef struct ShopDrawEquipmentComparisonPayload24 {
    u8 pad_00[0x08];
    u32 blink_08;
    u32 timer_0c;
    u32 compare_10;
} ShopDrawEquipmentComparisonPayload24;

typedef struct ShopDrawEquipmentComparisonPayload28 {
    f32 field_00;
    f32 x_04;
    f32 y_08;
    u8 pad_0c[0x18];
    f32 cursor_24;
    f32 cursor_28;
    u8 pad_2c[0x28];
    u16 page_54;
    u16 member_56;
} ShopDrawEquipmentComparisonPayload28;

typedef struct ShopDrawEquipmentComparisonPayload2C {
    u8 pad_00[0x04];
    f32 x_04;
    f32 y_08;
    u8 pad_0c[0x28];
    f32 alpha_34;
} ShopDrawEquipmentComparisonPayload2C;

typedef struct ShopDrawEquipmentComparisonTask {
    u8 pad_00[0x24];
    ShopDrawEquipmentComparisonPayload24 *payload_24;
    ShopDrawEquipmentComparisonPayload28 *payload_28;
    ShopDrawEquipmentComparisonPayload2C *payload_2c;
} ShopDrawEquipmentComparisonTask;

typedef struct MenuItem {
    u16 table;
    u16 index;
    f32 x;
    f32 y;
    f32 z;
    u16 slot;
    u16 flags;
} MenuItem;

typedef struct Position {
    f32 x;
    f32 y;
} Position;

typedef struct ShopDrawTitledModeBoxTask ShopDrawTitledModeBoxTask;
typedef struct ShopDrawTitledModeBoxPayload24 {
    u8 mode;
    char pad_01[0x47];
    void (*callback)(ShopDrawTitledModeBoxTask *);
} ShopDrawTitledModeBoxPayload24;

typedef struct ShopDrawTitledModeBoxPayload28 {
    f32 field_00;
    char pad_04[0x20];
    f32 field_24;
    f32 field_28;
    f32 field_2c;
    f32 field_30;
    f32 field_34;
    char pad_38[0x1c];
    u16 field_54;
} ShopDrawTitledModeBoxPayload28;

typedef struct ShopDrawTitledModeBoxTask {
    char pad_00[0x18];
    u8 flags18;
    u8 state19;
    char pad_1a[0xa];
    ShopDrawTitledModeBoxPayload24 *payload24;
    ShopDrawTitledModeBoxPayload28 *payload28;
} ShopDrawTitledModeBoxTask;

typedef struct ShopDrawTitledModeBoxTableEntry {
    GuestPtr field_00;
    unsigned int field_04;
} ShopDrawTitledModeBoxTableEntry;

typedef struct ShopTitledModeBoxCreatePayload24 {
    u8 mode;
    char pad_01[0x47];
    void (*callback_48)(void);
} ShopTitledModeBoxCreatePayload24;

typedef struct ShopTitledModeBoxCreatePayload28 {
    f32 field_00;
    f32 field_04;
    f32 field_08;
    f32 field_0c;
    f32 field_10;
    char pad_14[0x20];
    f32 field_34;
    f32 field_38;
    char pad_3c[0x4];
    u8 field_40;
    char pad_41[0x11];
    u16 field_52;
    u16 field_54;
    u16 field_56;
} ShopTitledModeBoxCreatePayload28;

typedef struct ShopTitledModeBoxCreateRecord {
    char pad_00[0x24];
    ShopTitledModeBoxCreatePayload24 *payload24;
    ShopTitledModeBoxCreatePayload28 *payload28;
    s32 field_2c;
} ShopTitledModeBoxCreateRecord;

typedef struct ShopDrawShipItemStatsStats {
    s16 id;
    s16 category;
    s16 unknown;
    s16 values[8];
    s16 tail;
} ShopDrawShipItemStatsStats;

typedef struct ShopDrawShipItemStatsPayload28 {
    f32 field_00;
    u8 pad_04[0x20];
    f32 x_24;
    f32 y_28;
    u8 pad_2c[8];
    f32 alpha_34;
    u8 pad_38[0x1e];
    u16 member_56;
} ShopDrawShipItemStatsPayload28;

typedef struct ShopDrawSelectionPanelTask ShopDrawSelectionPanelTask;
typedef struct ShopDrawSelectionPanelPayload24 {
    u8 mode;
    char pad_01[5];
    u16 selection;
    char pad_08[0x40];
    void (*callback)(ShopDrawSelectionPanelTask *);
} ShopDrawSelectionPanelPayload24;

typedef struct ShopDrawSelectionPanelTask {
    char pad_00[0x18];
    u8 flags18;
    u8 state19;
    char pad_1a[0xa];
    ShopDrawSelectionPanelPayload24 *payload24;
    ShopDrawTitledModeBoxPayload28 *payload28;
} ShopDrawSelectionPanelTask;

typedef struct ShopSelectionPanelCreatePayload24 {
    u8 field_00;
    u8 pad_01[0x05];
    u16 field_06;
    u8 pad_08[0x40];
    void (*field_48)(void);
} ShopSelectionPanelCreatePayload24;

typedef struct ShopSelectionPanelCreatePayload28 {
    f32 field_00;
    f32 field_04;
    f32 field_08;
    f32 field_0c;
    f32 field_10;
    u8 pad_14[0x20];
    f32 field_34;
    f32 field_38;
    u8 pad_3c[0x04];
    u8 field_40;
    u8 pad_41[0x0b];
    void *field_4c;
    u8 pad_50[0x02];
    u16 field_52;
    u16 field_54;
} ShopSelectionPanelCreatePayload28;

typedef struct ShopSelectionPanelCreateTask {
    u8 pad_00[0x24];
    ShopSelectionPanelCreatePayload24 *payload24;
    ShopSelectionPanelCreatePayload28 *payload28;
    s32 field_2c;
} ShopSelectionPanelCreateTask;

typedef struct ShopSelectionPanelCreateTable {
    u8 pad_00[0x18];
    void *field_18;
} ShopSelectionPanelCreateTable;

typedef struct ShopCreateMemberStatusPanelPayload24 {
    u8 field_00;
    u8 pad_01[0x05];
    s16 field_06;
    u8 pad_08[0x40];
    void (*draw_48)(void *);
} ShopCreateMemberStatusPanelPayload24;

typedef struct ShopCreateMemberStatusPanelPayload28 {
    f32 field_00;
    f32 field_04;
    f32 field_08;
    f32 field_0c;
    f32 field_10;
    u8 pad_14[0x20];
    f32 field_34;
    f32 field_38;
    u8 pad_3c[0x04];
    u8 field_40;
    u8 pad_41[0x0b];
    void *name_4c;
    u8 pad_50[0x02];
    u16 field_52;
    u16 kind_54;
    u16 member_56;
} ShopCreateMemberStatusPanelPayload28;

typedef struct ShopCreateMemberStatusPanelTask {
    u8 pad_00[0x24];
    ShopCreateMemberStatusPanelPayload24 *payload24;
    ShopCreateMemberStatusPanelPayload28 *payload28;
} ShopCreateMemberStatusPanelTask;

typedef struct ShopCreateMemberStatusPanelAlphaTask {
    u8 pad_00[0x24];
    ShopCreateMemberStatusPanelPayload24 *payload24;
    ShopCreateMemberStatusPanelPayload28 *payload28;
    void *field_2c;
} ShopCreateMemberStatusPanelAlphaTask;

typedef struct ShopDrawMemberLevelHpMpPayload28 {
    u8 pad_00[0x24];
    f32 x_24;
    f32 y_28;
    u8 pad_2c[0x20];
    void *name_4c;
    u8 pad_50[4];
    u16 kind_54;
    u16 member_56;
} ShopDrawMemberLevelHpMpPayload28;

typedef struct ShopDrawPanelCaptionPayload {
    unsigned char pad_00[0x24];
    f32 field_24;
    f32 field_28;
    unsigned char pad_2c[0x20];
    void *field_4c;
} ShopDrawPanelCaptionPayload;

typedef struct ShopDrawOptionListPanelPayload28 {
    f32 field_00;
    u8 pad_04[0x20];
    f32 field_24;
    f32 field_28;
    f32 field_2c;
    u8 pad_30[4];
    f32 field_34;
    f32 field_38;
} ShopDrawOptionListPanelPayload28;

typedef struct ShopDrawOptionListPanelPayload30 {
    u8 pad_00[0x18];
    u16 field_18;
} ShopDrawOptionListPanelPayload30;

typedef struct ShopDrawOptionListPanelTask {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 state_19;
    u8 pad_1a[0x0a];
    ShopLabelWindowTaskPayload24 *payload_24;
    ShopDrawOptionListPanelPayload28 *payload_28;
    u8 pad_2c[4];
    ShopDrawOptionListPanelPayload30 *payload_30;
    u8 pad_34[4];
    DiscoveryListWindowTaskPayload38 *payload_38;
} ShopDrawOptionListPanelTask;

typedef struct MenuPoolList {
    GuestPtr items;
    s32 count;
} MenuPoolList;

typedef struct ShopOptionListPanelCreatePayload28 {
    f32 field_00;
    f32 field_04;
    f32 field_08;
    f32 field_0c;
    f32 field_10;
    u8 pad_14[0x20];
    f32 field_34;
    f32 field_38;
    u8 pad_3c[0x04];
    u8 field_40;
    u8 pad_41[0x11];
    u16 field_52;
    u16 field_54;
} ShopOptionListPanelCreatePayload28;

typedef struct ShopOptionListPanelCreatePayload38 {
    u8 pad_00[0x08];
    u16 field_08;
    u16 field_0a;
} ShopOptionListPanelCreatePayload38;

typedef struct ShopOptionListPanelCreateTask {
    u8 pad_00[0x24];
    ShopLabelWindowTaskPayload24 *payload24;
    ShopOptionListPanelCreatePayload28 *payload28;
    void *field_2c;
    void *payload30;
    u8 pad_34[0x04];
    ShopOptionListPanelCreatePayload38 *payload38;
} ShopOptionListPanelCreateTask;

typedef struct ShopItemCountLineTaskPayload28 {
    f32 field_00;
    f32 field_04;
    f32 field_08;
    u8 pad_0c[0x40];
    void *field_4c;
} ShopItemCountLineTaskPayload28;

typedef struct ShopItemCountLineTaskTask {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 state_19;
    u8 pad_1a[0x0a];
    ShopLabelWindowTaskPayload24 *payload_24;
    ShopItemCountLineTaskPayload28 *payload_28;
} ShopItemCountLineTaskTask;

typedef struct ShopItemCountLineCreatePayload28 {
    f32 field_00;
    f32 field_04;
    f32 field_08;
    f32 field_0c;
    f32 field_10;
    u8 pad_14[0x20];
    f32 field_34;
    f32 field_38;
    u8 pad_3c[0x10];
    void *field_4c;
    u8 pad_50[0x2];
    u16 field_52;
    u16 field_54;
} ShopItemCountLineCreatePayload28;

typedef struct ShopItemCountLineCreateTask {
    u8 pad_00[0x24];
    ShopLabelWindowTaskPayload24 *payload24;
    ShopItemCountLineCreatePayload28 *payload28;
    void *field_2c;
} ShopItemCountLineCreateTask;

typedef struct Payload24 {
    u8 mode_00;
} Payload24;

typedef struct Payload28 {
    f32 scale_00;
    f32 x_04;
    f32 y_08;
    f32 target_x_0C;
    f32 target_y_10;
    u8 pad_14[0x20];
    f32 field_34;
    f32 field_38;
    u8 pad_3C[0x16];
    u16 display_mode_52;
    u16 variant_54;
    u8 pad_56[0x16];
} Payload28;

typedef struct Task {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 state_19;
    u8 pad_1A[0x0A];
    Payload24 *payload_24;
    Payload28 *payload_28;
    void *field_2C;
} Task;

typedef struct StateA {
    s16 id;
    s16 category;
    s16 value_04;
    s16 values[7];
} StateA;

typedef struct StateB {
    s16 id;
    s16 category;
    s16 field_04;
    s16 field_06;
    s16 field_08;
    s16 field_0A;
    s16 field_0C;
    s16 field_0E;
    s16 field_10;
    s16 field_12;
    s16 field_14;
    s16 field_16;
} StateB;

typedef struct ShopItemDetailPanelCreatePayload28 ShopItemDetailPanelCreatePayload28;
typedef struct ShopItemDetailPanelCreateTask {
    u8 pad_00[0x24];
    ShopLabelWindowTaskPayload24 *payload24;
    ShopItemDetailPanelCreatePayload28 *payload28;
    void *field_2c;
} ShopItemDetailPanelCreateTask;

typedef struct ShopItemDetailPanelCreatePayload28 {
    f32 field_00;
    f32 field_04;
    f32 field_08;
    f32 field_0c;
    f32 field_10;
    u8 pad_14[0x20];
    f32 field_34;
    f32 field_38;
    u8 pad_3c[0x16];
    u16 field_52;
    u16 field_54;
} ShopItemDetailPanelCreatePayload28;

typedef struct ShopDrawFiveRowPanelPayload28 {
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
    f32 field_38;
} ShopDrawFiveRowPanelPayload28;

typedef struct ShopDrawFiveRowPanelPayload30 {
    f32 field_00;
    f32 field_04;
    f32 field_08;
    f32 field_0c;
    f32 field_10;
    u16 field_14;
    u8 pad_16[0x02];
    u16 field_18;
    u16 field_1a;
    u16 field_1c;
    u8 field_1e;
    u8 field_1f;
} ShopDrawFiveRowPanelPayload30;

typedef struct ShopDrawFiveRowPanelPayload38 {
    f32 field_00;
    f32 field_04;
    u16 field_08;
    u16 field_0a;
    u16 field_0c;
    u16 field_0e;
    u16 field_10;
    u16 field_12;
    u16 field_14;
    u16 field_16;
} ShopDrawFiveRowPanelPayload38;

typedef struct ShopDrawFiveRowPanelTask {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 state_19;
    u8 pad_1a[0x0a];
    ShopLabelWindowTaskPayload24 *payload_24;
    ShopDrawFiveRowPanelPayload28 *payload_28;
    u32 field_2c;
    ShopDrawFiveRowPanelPayload30 *payload_30;
    u8 pad_34[0x04];
    ShopDrawFiveRowPanelPayload38 *payload_38;
} ShopDrawFiveRowPanelTask;

typedef struct ShopDrawItemListPageLayout {
    f32 alpha_00;
    f32 x_04;
    f32 y_08;
    u8 pad_0C[0x10];
    f32 offset_x_1C;
    f32 offset_y_20;
    u8 pad_24[0x32];
    u16 hide_56;
} ShopDrawItemListPageLayout;

typedef struct ShopDrawItemListPageCursor {
    u8 pad_00[0x18];
    u16 page_18;
    u8 pad_1A[2];
    u16 kind_1C;
} ShopDrawItemListPageCursor;

typedef struct ShopDrawItemListPageRecord {
    s16 id_00;
    s8 level_02;
} ShopDrawItemListPageRecord;

typedef struct ShopDrawItemListPageTask {
    u8 pad_00[0x30];
    ShopDrawItemListPageLayout *layout_28;
    u8 pad_2C[4];
    ShopDrawItemListPageCursor *cursor_30;
} ShopDrawItemListPageTask;

typedef struct ShopCreateItemListPanelPayload28 {
    f32 field_00;
    f32 field_04;
    f32 field_08;
    f32 field_0c;
    f32 field_10;
    f32 field_14;
    f32 field_18;
    f32 field_1c;
    f32 field_20;
    f32 field_24;
    f32 field_28;
    f32 field_2c;
    f32 field_30;
    f32 field_34;
    f32 field_38;
    f32 field_3c;
    u8 field_40;
    u8 field_41;
    u8 field_42;
    u8 field_43;
    u8 field_44;
    u8 field_45;
    u8 field_46;
    u8 field_47;
    u8 field_48;
    u8 field_49;
    u8 field_4a;
    u8 field_4b;
    u8 field_4c;
    u8 field_4d;
    u8 field_4e;
    u8 field_4f;
    u8 field_50;
    u8 field_51;
    u8 field_52;
    u8 field_53;
    u16 field_54;
    u16 field_56;
} ShopCreateItemListPanelPayload28;

typedef struct ShopCreateItemListPanelPayload30 {
    u32 field_00;
    u32 field_04;
    u32 field_08;
    u32 field_0c;
    u32 field_10;
    u32 field_14;
    u16 field_18;
    u16 field_1a;
    u16 field_1c;
    u8 field_1e;
    u8 field_1f;
} ShopCreateItemListPanelPayload30;

typedef struct ShopCreateItemListPanelTask {
    void *callback_00;
    struct ShopCreateItemListPanelTask *parent_08;
    void *link_10;
    u8 flags_18;
    u8 state_19;
    u8 field_1a;
    u8 child_count_1b;
    u32 field_1c;
    f32 value_20;
    u32 unused_24;
    ShopLabelWindowTaskPayload24 *payload24;
    ShopCreateItemListPanelPayload28 *payload28;
    void *field_2c;
    ShopCreateItemListPanelPayload30 *payload30;
    void *field_34;
    ShopDrawFiveRowPanelPayload38 *payload38;
} ShopCreateItemListPanelTask;

typedef struct ShopDrawPricePanelPayload28 {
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
    f32 field_38;
    u8 pad_3c[0x10];
    void *field_4c;
} ShopDrawPricePanelPayload28;

typedef struct ShopDrawPricePanelTask {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 state_19;
    u8 pad_1a[0x0a];
    ShopLabelWindowTaskPayload24 *payload24;
    ShopDrawPricePanelPayload28 *payload28;
} ShopDrawPricePanelTask;

typedef struct ShopPricePanelCreatePayload28 {
    f32 field_00;
    f32 field_04;
    f32 field_08;
    f32 field_0c;
    f32 field_10;
    u8 pad_14[0x20];
    f32 field_34;
    f32 field_38;
    u8 pad_3c[0x10];
    void *field_4c;
    u8 pad_50[0x04];
    u16 field_54;
} ShopPricePanelCreatePayload28;

typedef struct ShopPricePanelCreateTask {
    u8 pad_00[0x24];
    ShopLabelWindowTaskPayload24 *payload24;
    ShopPricePanelCreatePayload28 *payload28;
    void *field_2c;
} ShopPricePanelCreateTask;

typedef struct ShopStatComparisonTaskPayload24 {
    u8 mode;
    u8 field_01;
    u8 field_02;
    u8 field_03;
    u16 field_04;
    u16 field_06;
    u32 field_08;
    u32 field_0c;
    u32 field_10;
} ShopStatComparisonTaskPayload24;

typedef struct ShopStatComparisonTaskPayload28 {
    u32 field_00;
    u32 field_04;
    u32 field_08;
    u32 field_0c;
    u32 field_10;
    u32 field_14;
    u32 field_18;
    u32 field_1c;
    u32 field_20;
    u32 field_24;
    u32 field_28;
    u32 field_2c;
    u32 field_30;
    u32 field_34;
    u32 field_38;
    u32 field_3c;
    u32 field_40;
    u32 field_44;
    u32 field_48;
    u16 field_4c;
    u16 field_4e;
    u16 field_50;
    u16 field_52;
    u16 field_54;
    u16 field_56;
} ShopStatComparisonTaskPayload28;

typedef struct ShopStatComparisonTaskRecord {
    u32 field_00;
    u32 field_04;
    u32 field_08;
    u32 field_0c;
    u32 field_10;
    u32 field_14;
    u8 flags18;
    u8 state19;
    u8 field_1a[0x0a];
    ShopStatComparisonTaskPayload24 *payload24;
    ShopStatComparisonTaskPayload28 *payload28;
} ShopStatComparisonTaskRecord;

typedef struct MenuPayload {
    f32 scale_00;
    u8 pad_04[0x20];
    f32 x_24;
    f32 y_28;
    f32 origin_2C[2];
    f32 alpha_34;
    u8 pad_38[0x1A];
    u16 mode_52;
    u16 field_54;
    u16 id_56;
} MenuPayload;

typedef struct MenuData {
    u8 pad_00[8];
    u32 last_id_08;
    u8 pad_0C[4];
    s32 mode_10;
} MenuData;

typedef struct MenuTask {
    u8 pad_00[0x24];
    MenuData *data_24;
    MenuPayload *payload_28;
} MenuTask;

typedef struct Stats {
    s16 id;
    s16 category;
    s16 value_04;
    s16 values[8];
    s16 tail;
} Stats;

typedef struct PartyStatus {
    u8 pad_00[0x34];
    Stats current_34;
    u32 colors_4C[7];
    Stats next_68;
    u8 pad_80[0x1C];
} PartyStatus;

typedef struct GameConfig {
    u8 pad_00[6];
    s8 mode_06;
    u8 pad_07[0x119];
} GameConfig;

typedef struct ShopDrawComparisonSlotsPayload {
    u8 pad_00[0x24];
    f32 x_24;
    f32 y_28;
    u8 pad_2C[8];
    f32 alpha_34;
    u8 pad_38[0x1E];
    u16 selector_56;
} ShopDrawComparisonSlotsPayload;

typedef struct ShopDrawComparisonSlotsRow {
    u8 pad_00[8];
    s16 value_08;
    s16 value_0A;
    u8 pad_0C[2];
    s16 value_0E;
    u8 pad_10[4];
    s16 value_14;
    u8 pad_16[0x92];
} ShopDrawComparisonSlotsRow;

typedef struct Payload {
    u8 pad0[0x24];
    float x, y;
    u8 pad2C[8];
    float alpha;
    u8 pad38[0x1E];
    u16 selector;
} Payload;

typedef struct ShopDrawShipCannonStatRowsStats {
    u8 pad_00[6];
    s16 values[10];
    u8 pad_1A[0x8E];
} ShopDrawShipCannonStatRowsStats;

typedef struct ShopDrawShipCannonStatRowsPayload {
    u8 pad0[0x24];
    float x;
    float y;
    u8 pad2C[8];
    float alpha;
    u8 pad38[0x1E];
    u16 selector;
    u8 pad58[0x290];
    ShopDrawShipCannonStatRowsStats stats[4];
} ShopDrawShipCannonStatRowsPayload;

typedef struct ShopDrawShipPartDeltasStats {
    s16 id_00;
    s16 category_02;
    s16 unknown_04;
    s16 values_06[8];
    s16 tail_16;
} ShopDrawShipPartDeltasStats;

typedef struct ShopStatComparisonCreatePayload24 {
    u8 mode;
    u8 pad_01[3];
    u16 field_04;
    u8 pad_06[2];
    s32 field_08;
    s32 field_0c;
    s32 field_10;
} ShopStatComparisonCreatePayload24;

typedef struct ShopStatComparisonCreatePayload28 {
    f32 field_00;
    f32 field_04;
    f32 field_08;
    f32 field_0c;
    f32 field_10;
    u8 pad_14[0x20];
    f32 field_34;
    f32 field_38;
    u8 pad_3c[4];
    u8 field_40;
    u8 pad_41[0x11];
    u16 field_52;
    u16 field_54;
} ShopStatComparisonCreatePayload28;

typedef struct ShopStatComparisonCreateTask {
    u8 pad_00[0x24];
    ShopStatComparisonCreatePayload24 *payload24;
    ShopStatComparisonCreatePayload28 *payload28;
    ShopStatComparisonCreatePayload28 *payload2c;
    u8 pad_30[0x0c];
    void *payload3c;
} ShopStatComparisonCreateTask;

typedef struct ShopStatComparisonSetItemPayload24 {
    u8 pad_00[0x10];
    s32 field_10;
} ShopStatComparisonSetItemPayload24;

typedef struct ShopStatComparisonSetItemPayload28 {
    u8 pad_00[0x52];
    u16 field_52;
    u8 pad_54[2];
    u16 field_56;
} ShopStatComparisonSetItemPayload28;

typedef struct ShopStatComparisonSetItemState {
    u8 pad_00[0x24];
    ShopStatComparisonSetItemPayload24 *payload24;
    ShopStatComparisonSetItemPayload28 *payload28;
} ShopStatComparisonSetItemState;

typedef struct ShopPagedItemListTaskWindow {
    f32 depth_00;
    f32 x_04;
    f32 y_08;
    u8 pad_0C[0x10];
    f32 width_1C;
    f32 height_20;
} ShopPagedItemListTaskWindow;

typedef struct ShopPagedItemListTaskCursor {
    f32 x_00;
    f32 y_04;
    f32 offset_x_08;
    f32 offset_y_0C;
    f32 scale_10;
    u16 phase_14;
    u8 pad_16[2];
    u16 page_18;
    u8 pad_1A[4];
    u8 frame_1E;
    u8 flags_1F;
} ShopPagedItemListTaskCursor;

typedef struct ShopPagedItemListTaskTask {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 state_19;
    u8 pad_1A[0xA];
    Payload24 *mode_24;
    ShopPagedItemListTaskWindow *window_28;
    u8 pad_2C[4];
    ShopPagedItemListTaskCursor *cursor_30;
    u8 pad_34[4];
    Position *anchor_38;
} ShopPagedItemListTaskTask;

typedef struct ShopPagedItemListTaskItem {
    s8 disabled_00;
    u8 pad_01;
    s16 id_02;
    u8 pad_04[2];
} ShopPagedItemListTaskItem;

typedef struct ShopPagedItemListTaskList {
    u8 pad_00[8];
    ShopPagedItemListTaskItem items_08[][6];
} ShopPagedItemListTaskList;

typedef struct MenuPanelDrawAnchorMarkerPayload38 {
    f32 field_00;
    f32 field_04;
    u16 field_08;
    u16 field_0a;
    u16 field_0c;
    u16 field_0e;
    u32 field_10;
    f32 field_14;
} MenuPanelDrawAnchorMarkerPayload38;

typedef struct MenuPanelDrawAnchorMarkerTask {
    u8 pad_00[0x30];
    ShopCreateItemListPanelPayload28 *payload28;
    u8 pad_2c[0x14];
    MenuPanelDrawAnchorMarkerPayload38 *payload38;
} MenuPanelDrawAnchorMarkerTask;

typedef struct MenuPanelDrawAnchorMarkerEntry {
    void *field_00;
    u16 field_04;
    u16 field_06;
    u8 field_08[8];
} MenuPanelDrawAnchorMarkerEntry;

typedef struct ShopEquipmentDetailWindowTaskPayload28 {
    f32 field_00;
    f32 field_04;
} ShopEquipmentDetailWindowTaskPayload28;

typedef struct ShopEquipmentDetailWindowTaskTask {
    char pad_00[0x18];
    u8 flags18;
    u8 state19;
    char pad_1a[0xa];
    ShopLabelWindowTaskPayload24 *payload24;
    ShopEquipmentDetailWindowTaskPayload28 *payload28;
} ShopEquipmentDetailWindowTaskTask;

typedef struct ShopTextWindowTaskPayload28 {
    f32 field_00;
    f32 field_04;
    f32 field_08;
    char pad_0c[0x40];
    void *field_4c;
} ShopTextWindowTaskPayload28;

typedef struct ShopTextWindowTaskTask {
    char pad_00[0x18];
    u8 flags18;
    u8 state19;
    char pad_1a[0xa];
    ShopLabelWindowTaskPayload24 *payload24;
    ShopTextWindowTaskPayload28 *payload28;
} ShopTextWindowTaskTask;

typedef struct MenuDrawCursorTriangleVertex {
    f32 x;
    f32 y;
    f32 z;
    u32 color;
} MenuDrawCursorTriangleVertex;

typedef struct MenuDrawCursorTriangleTriangle {
    MenuDrawCursorTriangleVertex vertices[3];
} MenuDrawCursorTriangleTriangle;

typedef struct MenuDrawCursorTrianglePosition {
    u8 pad_00[4];
    f32 x_04;
    f32 y_08;
} MenuDrawCursorTrianglePosition;

typedef struct ShopEquipmentDetailWindowCreatePayload28 {
    f32 field_00;
    f32 field_04;
    f32 field_08;
    f32 field_0c;
    f32 field_10;
    char pad_14[0x8];
    f32 field_1c;
    f32 field_20;
    char pad_24[0x10];
    f32 field_34;
    char pad_38[0x8];
    u8 field_40;
} ShopEquipmentDetailWindowCreatePayload28;

typedef struct ShopEquipmentDetailWindowCreateTask {
    char pad_00[0x18];
    u8 flags18;
    u8 state19;
    char pad_1a[0xa];
    ShopLabelWindowTaskPayload24 *payload24;
    ShopEquipmentDetailWindowCreatePayload28 *payload28;
    s32 field_2c;
} ShopEquipmentDetailWindowCreateTask;

typedef struct ShopTextWindowCreatePayload28 {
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
} ShopTextWindowCreatePayload28;

typedef struct ShopTextWindowCreateTask {
    u8 pad_00[0x24];
    ShopLabelWindowTaskPayload24 *payload24;
    ShopTextWindowCreatePayload28 *payload28;
    s32 field_2c;
} ShopTextWindowCreateTask;

typedef struct ShopSetDescriptionTextTarget {
    char pad_0[0x4c];
    void *value;
} ShopSetDescriptionTextTarget;

typedef struct ShopSetDescriptionTextNode {
    char pad_0[0x30];
    ShopSetDescriptionTextTarget *target;
} ShopSetDescriptionTextNode;

typedef struct ShopDescriptionWindowTaskPair {
    void *data;
    void *extra;
} ShopDescriptionWindowTaskPair;

typedef struct ShopDescriptionWindowTaskDataEntry {
    void *data;
    f32 offset;
} ShopDescriptionWindowTaskDataEntry;

typedef struct ShopDescriptionWindowTaskPayload28 {
    f32 field_00;
    char pad_04[0x20];
    f32 field_24;
    f32 field_28;
    f32 field_2c;
    f32 field_30;
    f32 field_34;
    char pad_38[0x14];
    void *field_4c;
    char pad_50[0x4];
    u16 field_54;
    u16 field_56;
} ShopDescriptionWindowTaskPayload28;

typedef struct ShopDescriptionWindowTaskRecord {
    char pad_00[0x18];
    u8 flags18;
    u8 state19;
    char pad_1a[0xa];
    ShopLabelWindowTaskPayload24 *payload24;
    ShopDescriptionWindowTaskPayload28 *payload28;
} ShopDescriptionWindowTaskRecord;

typedef struct ShopDescriptionWindowCreatePayload28 {
    f32 field_00;
    f32 field_04;
    f32 field_08;
    f32 field_0c;
    f32 field_10;
    char pad_14[0x8];
    f32 field_1c;
    f32 field_20;
    char pad_24[0x10];
    f32 field_34;
    char pad_38[0x8];
    u8 field_40;
    char pad_41[0xb];
    void *field_4c;
    char pad_50[0x4];
    u16 field_54;
    u16 field_56;
} ShopDescriptionWindowCreatePayload28;

typedef struct ShopDescriptionWindowCreateRecord {
    char pad_00[0x18];
    u8 flags18;
    u8 state19;
    char pad_1a[0xa];
    ShopLabelWindowTaskPayload24 *payload24;
    ShopDescriptionWindowCreatePayload28 *payload28;
    s32 field_2c;
} ShopDescriptionWindowCreateRecord;

typedef struct ShopCreateDetailWindowPayload28 {
    f32 field_00;
    f32 field_04;
    f32 field_08;
    f32 field_0c;
    f32 field_10;
    char unknown_14[0x8];
    f32 field_1c;
    f32 field_20;
    f32 field_24;
    f32 field_28;
    f32 field_2c;
    f32 field_30;
    f32 field_34;
    char unknown_38[0x8];
    u8 field_40;
    char unknown_41[0xb];
    void *field_4c;
    char unknown_50[0x4];
    u16 field_54;
    u16 field_56;
} ShopCreateDetailWindowPayload28;

typedef struct ShopCreateDetailWindowRecord {
    char unknown_00[0x18];
    u8 flags18;
    u8 state19;
    char unknown_1a[0xa];
    ShopLabelWindowTaskPayload24 *payload24;
    ShopCreateDetailWindowPayload28 *payload28;
    s32 field_2c;
} ShopCreateDetailWindowRecord;

typedef struct ShopCreateDetailWindowEntry {
    char unknown_00[0x4];
    void *field_04;
    char unknown_08[0x60];
} ShopCreateDetailWindowEntry;

typedef struct ShopCreateDetailWindowMessages {
    void *detail_00;
    void *available_04;
    void *ranked_08;
    void *low_0C;
} ShopCreateDetailWindowMessages;

typedef struct ShopGoldWindowTaskPayload28 {
    f32 field_00;
    f32 field_04;
    f32 field_08;
    f32 field_0c;
    f32 field_10;
    char unknown_14[0x8];
    f32 field_1c;
    f32 field_20;
    f32 field_24;
    f32 field_28;
    f32 field_2c;
    f32 field_30;
    f32 field_34;
    char unknown_38[0x8];
    u8 field_40;
    char unknown_41[0xb];
    void *field_4c;
    char unknown_50[4];
    u16 field_54;
    u16 field_56;
} ShopGoldWindowTaskPayload28;

typedef struct ShopGoldWindowTaskRecord {
    char unknown_00[0x18];
    u8 flags18;
    u8 state19;
    char unknown_1a[0xa];
    ShopLabelWindowTaskPayload24 *payload24;
    ShopGoldWindowTaskPayload28 *payload28;
    s32 field_2c;
} ShopGoldWindowTaskRecord;

typedef struct Context {
    float depth;
    char pad4[0x34];
    float scale;
} Context;

typedef struct Item0 {
    char pad0[0x11];
    s8 icon;
    char pad12[0xE];
} Item0;

typedef struct Item5 {
    char pad0[0x12];
    s8 icon;
    char pad13[0x11];
} Item5;

typedef struct Packet {
    void *resource;
    float depth,alpha,scale;
    void *draw;
    int mode;
    u16 flags;
} Packet;

typedef struct ShopDrawEquipmentDetailTextTask {
    char pad_00[0x30];
    ShopLabelWindowTaskPayload28 *payload28;
} ShopDrawEquipmentDetailTextTask;

typedef struct ShopPanelDrawIndexedVariantPair {
    void *first;
    void *second;
} ShopPanelDrawIndexedVariantPair;

typedef struct MenuDrawEightEntryColumnFlags {
    u32 pad_00;
    u32 flags_04;
    u8 pad_08[0x10];
    u32 flags_18;
    u32 flags_1C;
    u8 pad_20[0x10];
    u32 flags_30;
    u8 pad_34[0x134];
    u32 flags_168;
    u32 pad_16C;
    u32 flags_170;
} MenuDrawEightEntryColumnFlags;

typedef struct MenuDrawEightEntryColumnOptions {
    u8 pad_00[0x64];
    s8 seen_64[5];
    s8 level_69;
} MenuDrawEightEntryColumnOptions;

typedef struct MenuDrawEightEntryColumnPosition {
    f32 pad_00;
    f32 x_04;
    f32 y_08;
} MenuDrawEightEntryColumnPosition;

typedef struct MenuDrawEightEntryColumnMenu {
    u8 pad_00[0x30];
    MenuDrawEightEntryColumnPosition *position_28;
} MenuDrawEightEntryColumnMenu;

_Static_assert(__builtin_offsetof(Object, flags) == 0x18, "task flags are at host +0x18 (task.h)");
_Static_assert(sizeof(DiscoveryDetailCreateWindowTaskEntry) == 0x28, "a discovery entry is 0x28 retail bytes");
_Static_assert(__builtin_offsetof(DiscoveryListDrawPageTask, payload_30) == 0x40, "the task's slot 3 is host +0x40 (task.h)");
_Static_assert(sizeof(DiscoveryListDrawPageEntry) == 0x28, "a discovery entry is 0x28 retail bytes");
_Static_assert(sizeof(MenuItem) == 0x14, "a menu item keeps its retail 0x14 bytes");
_Static_assert(sizeof(ShopDrawEquipmentComparisonMember) == 0x9C, "a roster member is 0x9C retail bytes");
_Static_assert(__builtin_offsetof(ShopDrawEquipmentComparisonRoster, ships) == 0x270, "the roster's ship is retail +0x270");
_Static_assert(__builtin_offsetof(ShopDrawEquipmentComparisonTask, payload_24) == 0x28, "payload 0 is task slot 0 (task.h)");
_Static_assert(__builtin_offsetof(ShopDrawEquipmentComparisonTask, payload_2c) == 0x38, "payload 2 is task slot 2 (task.h)");
_Static_assert(sizeof(ShopDrawTitledModeBoxTableEntry) == 8, "an item list pair keeps its retail 8 bytes");
_Static_assert(__builtin_offsetof(ShopDrawShipItemStatsPayload28, alpha_34) == 0x34, "alpha is the record's +0x34");
_Static_assert(__builtin_offsetof(ShopDrawShipItemStatsPayload28, member_56) == 0x56, "the member index is the record's +0x56");
_Static_assert(sizeof(ShopDrawTitledModeBoxTableEntry) == 8, "an entry keeps its retail 8 bytes");
_Static_assert(__builtin_offsetof(ShopCreateMemberStatusPanelTask, payload24) == __builtin_offsetof(SkiesTask, slots[0]), "the menu block is task slot 0 (task.h)");
_Static_assert(__builtin_offsetof(ShopCreateMemberStatusPanelTask, payload28) == __builtin_offsetof(SkiesTask, slots[1]), "the panel block is task slot 1 (task.h)");
_Static_assert(__builtin_offsetof(ShopCreateMemberStatusPanelAlphaTask, payload24) == __builtin_offsetof(SkiesTask, slots[0]), "the menu block is task slot 0 (task.h)");
_Static_assert(__builtin_offsetof(ShopCreateMemberStatusPanelAlphaTask, payload28) == __builtin_offsetof(SkiesTask, slots[1]), "the panel block is task slot 1 (task.h)");
_Static_assert(__builtin_offsetof(ShopCreateMemberStatusPanelAlphaTask, field_2c) == __builtin_offsetof(SkiesTask, slots[2]), "retail +0x2C is task slot 2 (task.h)");
_Static_assert(sizeof(MenuPoolList) == 8, "a pool list keeps its retail 8 bytes");
_Static_assert(__builtin_offsetof(ShopDrawOptionListPanelTask, payload_24) == 0x28, "payload 0 is task slot 0");
_Static_assert(__builtin_offsetof(ShopDrawOptionListPanelTask, payload_28) == 0x30, "payload 1 is task slot 1");
_Static_assert(__builtin_offsetof(ShopDrawOptionListPanelTask, payload_30) == 0x40, "payload 3 is task slot 3");
_Static_assert(__builtin_offsetof(ShopDrawOptionListPanelTask, payload_38) == 0x50, "payload 5 is task slot 5");
_Static_assert(__builtin_offsetof(Task, payload_24) == 0x28, "payload 0 is task slot 0 (task.h)");
_Static_assert(__builtin_offsetof(Task, payload_28) == 0x30, "payload 1 is task slot 1 (task.h)");
_Static_assert(__builtin_offsetof(Payload28, display_mode_52) == 0x52, "the display mode is retail +0x52");
_Static_assert(sizeof(StateA) == 0x14 && sizeof(StateB) == 0x18, "the detail records shop_fill_equipment_stats and shop_fill_ship_part_stats fill");
_Static_assert(__builtin_offsetof(ShopDrawItemListPageTask, layout_28) == __builtin_offsetof(SkiesTask, slots[1]), "the layout is task slot 1 (task.h)");
_Static_assert(__builtin_offsetof(ShopDrawItemListPageTask, cursor_30) == __builtin_offsetof(SkiesTask, slots[3]), "the cursor is task slot 3 (task.h)");
_Static_assert(__builtin_offsetof(ShopCreateItemListPanelTask, flags_18) == 0x18, "task flags are at host +0x18 (task.h)");
_Static_assert(__builtin_offsetof(ShopCreateItemListPanelTask, payload24) == 0x28, "task slot 0 is at host +0x28 (task.h)");
_Static_assert(__builtin_offsetof(ShopCreateItemListPanelTask, payload38) == 0x50, "task slot 5 is at host +0x50 (task.h)");
_Static_assert(__builtin_offsetof(ShopDrawPricePanelTask, payload24) == __builtin_offsetof(SkiesTask, slots[0]), "the menu block is task slot 0 (task.h)");
_Static_assert(__builtin_offsetof(ShopDrawPricePanelTask, payload28) == __builtin_offsetof(SkiesTask, slots[1]), "the panel block is task slot 1 (task.h)");
_Static_assert(__builtin_offsetof(ShopDrawComparisonSlotsPayload, selector_56) == 0x56, "the selected id is the record's +0x56");
_Static_assert(sizeof(ShopDrawComparisonSlotsRow) == 0xA8, "a row is 0xA8 bytes");
_Static_assert(sizeof(MenuDrawCursorTriangleVertex) == 0x10, "a coloured vertex is 16 bytes");
_Static_assert(__builtin_offsetof(ShopSetDescriptionTextNode, target) == __builtin_offsetof(SkiesTask, slots[1]), "a child's visual is task slot 1 (task.h)");
_Static_assert(__builtin_offsetof(ShopCreateDetailWindowRecord, payload24) == 0x28, "the mode block is task slot 0 (task.h)");
_Static_assert(__builtin_offsetof(ShopCreateDetailWindowRecord, payload28) == 0x30, "the window record is task slot 1 (task.h)");
_Static_assert(sizeof(ShopCreateDetailWindowEntry) == 0x70, "a shop record is 0x70 host bytes");
_Static_assert(sizeof(ShopCreateDetailWindowMessages) == 0x20, "a message record is four host pointers, as in shop_item_exchange_menu");
_Static_assert(__builtin_offsetof(ShopLabelWindowTaskPayload28, field_56) == 0x56, "the selected item is the panel's +0x56");
_Static_assert(__builtin_offsetof(ShopDrawEquipmentDetailTextTask, payload28) == 0x30, "the panel record is task slot 1 (task.h)");

extern char shop_panel_constants[];
extern char shop_list_cursor_sprite[];
extern const u16 item_category_icon_sprites[];
extern const u16 weapon_icon_sprites[];
extern char shop_label_window_sprites[];
extern char shop_gold_window_sprites[];
extern char shop_description_window_sprite[];
extern ShopDescriptionWindowTaskPair shop_description_sprite_lists[];
extern char shop_text_window_sprites[];
extern char shop_price_panel_sprites[];
extern char discovery_list_window_sprites[];
extern char wanted_list_window_sprites[];
extern MenuPanelDrawAnchorMarkerEntry menu_anchor_marker_lists[];
extern char shop_item_count_sprites[];
extern char shop_mode_box_title_sprite[];
extern ShopDrawTitledModeBoxTableEntry shop_mode_box_sprite_lists[];
extern ShopEquipmentComparisonTaskTableEntry equipment_comparison_sprites_a[];
extern ShopEquipmentComparisonTaskTableEntry equipment_comparison_sprites_b[];
extern char discovery_detail_sprites[];
extern char discovery_detail_second_sprite[];
extern char shop_icon_window_sprites[];
extern const s16 ship_part_stat_offsets[][4];
extern const s16 ship_item_stat_offsets[][4];
extern const f32 lbl_802B8EDC[];
extern const Position shop_mode_box_positions[];
extern const f32 equipment_comparison_first_rows[];
extern const f32 equipment_comparison_second_rows[];
extern char wanted_unnamed_text[];
#include "language_text.h"
extern char shop_panel_draw_indexed_variant_text[];
extern char wanted_blank_name_text[];
extern const Item0 weapon_records[];
extern const Item5 ship_cannon_records[];
extern ShopSelectionPanelCreateTable selection_panel_record;
extern char *wanted_names[];
extern void *wanted_poster_numbers[];
extern ShopPanelDrawIndexedVariantPair indexed_variant_texts[];
extern ShopDescriptionWindowTaskDataEntry shop_mode_buttons[];
extern void *shop_panel_texts[];
extern ShopCreateDetailWindowEntry shop_records[];
extern ShopCreateDetailWindowMessages exchange_messages[];
extern DiscoveryDetailCreateWindowTaskEntry discovery_entries[];
extern char party_derived_stats[];
extern s8 script_byte_variables[];
extern MenuDrawEightEntryColumnFlags event_flag_bits;
extern void *shop_label_texts[];
extern u32 shop_detail_item;
extern SkiesTask *shop_screen_task;
extern u16 shop_number;
extern u8 shop_kind;
extern int reset_in_progress;
extern const u16 cannon_icon_sprites[4];
extern char equipment_detail_label1[5];
extern char stat_decrease_mark[2];
extern char stat_increase_mark[2];
extern char member_panel_level_text[];
extern char member_panel_hp_text[];
extern char member_panel_mp_text[];
extern char shop_draw_item_list_page_text[];
extern char equipment_detail_label2[7];

extern u32 item_sell_price(s32 id);
extern s32 shop_transaction_cursor_item(void *root);
extern s32 shop_has_items(void);
extern u16 shop_item_count_by_category(u32 value);
extern u16 shop_equipped_count(s32 id);
extern s32 discovery_entry_text(u16 index, u16 kind);
extern void *discovery_choose_description(u16 index);
extern s32 discovery_rank_for_level(s16 value);
extern void *menu_sound_play(int index);
extern int menu_input_fires(void *manager, int slot);
extern s32 shop_row_has_equipped(s16 id, u8 member);
extern s16 ship_slot_part_status(s16,s32);
extern void shop_preview_ship_part(s32 id, int slot);
extern void shop_preview_member_equipment(s32 id, u16 member);
extern char *item_data_row_or_blank(int id);
extern s32 shop_fill_ship_part_stats(ShopDrawShipItemStatsStats *stats, s32 id);
extern s32 shop_fill_equipment_stats(StateA *state, s32 id);
extern void panel_record_finish_animation(ShopStatComparisonSetItemPayload28 *payload);
extern void panel_record_step(ShopLabelWindowTaskPayload28 *payload);
extern void panel_record_set_animation_state(PanelRecord *record, int state, int delay);
extern s32 panel_record_is_animating(ShopStatComparisonSetItemPayload28 *payload);
extern void panel_record_update_corners(ShopLabelWindowCreatePayload28 *payload);
extern void panel_record_start_transition(PanelRecord *record, s32 duration, s32 sound, f32 target);
extern void panel_record_reset_to_lower(ShopLabelWindowCreatePayload28 *payload);
extern void panel_record_reset_to_upper(ShopCreateDetailWindowPayload28 *payload);
extern void panel_record_empty_stub(ShopLabelWindowTaskRecord *self);
extern void menu_draw_mode_number(s32 value, u32 format, f32 x, f32 y);
extern void menu_draw_number_sprites(f32 rgb, f32 *origin, u32 flags, int count_wide, u32 value);
extern void menu_draw_sprite_with_texture_table(f32 first, f32 second, f32 value);
extern void menu_sprites_draw_list_at_origin(Draw *);
extern void menu_sprites_draw_placed_list(void *renderer, void *entries, s32 unused, f32 dx, f32 dy, f32 dz, void *offset, int index_wide);
extern void menu_sprites_draw_run( void *renderer, void *items, void *count, void *origin, f32 z, f32 scale_x, f32 scale_y);
extern void menu_sprites_draw_list_state(void *,void *,int,float,float,float,float,float);
extern void menu_sprites_draw_list_at_state(Draw *, float *);
extern SpriteGroup *sprite_file_find_group(void *, int);
extern f32 screen_depth_map_range(f32 value);
extern ShopCreateBackdropTaskChild *arena_allocate_counted_flagged_list0(int heap, int size);
extern void *text_queue_number(s32 x, s32 y, u32 value, u32 packed);
extern void *text_queue_at_position(s32 x, s32 y, const char *text);
extern void *text_queue_fitted(s32 x, s32 y, const char *text, s32 letters); /* skies: language */
extern void text_style_set_depth(f32 saved);
extern f32 text_style_get_depth(void);
extern void text_style_set_colour(s32 color);
extern void text_colour_stack_pop(s32 amount);
extern void text_colour_stack_push(void);
extern s32 equipment_check_usable(s32 member, s32 id);
extern s32 inventory_owned_count(s32 id);
extern s32 item_base_price(s32 id);
extern void *item_data_row(int value);
extern s32 item_category(int id);
extern s8 moon_stones_owned_mask(void);
extern SkiesTask *task_create_at_head(void *, void (*)(SkiesTask *));
extern ShopLabelWindowCreateTask *task_create_after_parent( void *owner, void (*callback)(ShopLabelWindowCreateTask *) );
extern char *fn_8025F120(char *dst, const char *src);
extern void primitive_coloured_strip_2d(const MenuDrawCursorTriangleVertex *vertices, s32 count, s32 enabled);
extern f32 angle_cosine_16bit(s32 angle);
extern f32 angle_sine_16bit(int value);

SkiesTask *shop_create_backdrop_task(void *parent);
void shop_backdrop_task(Object *object);
void shop_label_window_task(ShopLabelWindowTaskRecord *self);
ShopLabelWindowCreateTask *shop_label_window_create(void *owner);
void shop_icon_window_task(ShopIconWindowTaskTask *self);
ShopLabelWindowCreateTask *shop_icon_window_create(void *owner);
void discovery_detail_window_task(DiscoveryDetailWindowTaskTask *self);
DiscoveryDetailCreateWindowTaskTask *discovery_detail_create_window_task(void *owner);
void shop_wanted_list_window_task(ShopWantedListWindowTaskTask *self);
void discovery_list_window_task(DiscoveryListWindowTaskTask *self);
void discovery_list_draw_page(DiscoveryListDrawPageTask *self);
ShopWantedListWindowCreateTask *shop_wanted_list_window_create(void *owner, int value_wide);
ShopWantedListWindowCreateTask *discovery_list_window_create(void *owner, int value_wide);
void shop_equipment_comparison_task(ShopEquipmentComparisonTaskObject *self);
ShopEquipmentComparisonCreateTask *shop_equipment_comparison_create(void *owner, int mode_wide, int selector_wide);
void shop_draw_equipment_comparison(ShopDrawEquipmentComparisonTask *self);
void shop_draw_titled_mode_box(ShopDrawTitledModeBoxTask *self);
ShopTitledModeBoxCreateRecord *shop_titled_mode_box_create(void *owner, int index_wide, int flag_wide, f32 value);
void shop_draw_ship_item_stats(SkiesTask *self);
void shop_draw_ship_part_stats(SkiesTask *self);
void shop_draw_selection_panel(ShopDrawSelectionPanelTask *self);
ShopSelectionPanelCreateTask *shop_selection_panel_create(void *owner);
ShopCreateMemberStatusPanelTask *shop_create_member_status_panel(void *owner, int kind_wide, int member_wide);
ShopCreateMemberStatusPanelAlphaTask *shop_create_member_status_panel_alpha(void *owner, int kind_wide, int member_wide, f32 value);
void shop_draw_member_level_hp_mp(SkiesTask *self);
void shop_draw_panel_caption(SkiesTask *self);
void shop_draw_option_list_panel(ShopDrawOptionListPanelTask *self);
ShopOptionListPanelCreateTask *shop_option_list_panel_create(ShopOptionListPanelCreateTask *parent);
void shop_item_count_line_task(ShopItemCountLineTaskTask *self);
ShopItemCountLineCreateTask *shop_item_count_line_create(ShopItemCountLineCreateTask *parent);
void shop_item_detail_panel(Task *task);
ShopItemDetailPanelCreateTask *shop_item_detail_panel_create(ShopItemDetailPanelCreateTask *parent);
void shop_draw_five_row_panel(ShopDrawFiveRowPanelTask *self);
void shop_draw_item_list_page(ShopDrawItemListPageTask *task);
ShopCreateItemListPanelTask *shop_create_item_list_panel(ShopCreateItemListPanelTask *parent);
void shop_draw_price_panel(ShopDrawPricePanelTask *self);
ShopPricePanelCreateTask *shop_price_panel_create(ShopPricePanelCreateTask *parent, int selector_wide);
void shop_stat_comparison_task(ShopStatComparisonTaskRecord *self);
void shop_stat_comparison_page(MenuTask *task);
void shop_draw_comparison_slots(SkiesTask *owner);
void shop_draw_ship_accessory_rows(SkiesTask *task);
void shop_draw_ship_cannon_stat_rows(SkiesTask *task);
void shop_draw_ship_cannon_rows(SkiesTask *task);
void shop_draw_ship_part_deltas(s32 x, s32 y, int current_wide, int candidate_wide);
ShopStatComparisonCreateTask *shop_stat_comparison_create(ShopStatComparisonCreateTask *parent);
void shop_point_detail_window_at_item(SkiesTask *self, int value_wide);
void shop_stat_comparison_set_item(ShopStatComparisonSetItemState *self, int value_wide);
s32 shop_comparison_kind(int value_wide);
void shop_paged_item_list_task(ShopPagedItemListTaskTask *self);
ShopCreateItemListPanelTask *shop_create_selection_panel(ShopCreateItemListPanelTask *parent);
void menu_panel_draw_anchor_marker(MenuPanelDrawAnchorMarkerTask *self);
void shop_equipment_detail_window_task(ShopEquipmentDetailWindowTaskTask *self);
void shop_text_window_task(ShopTextWindowTaskTask *self);
void menu_draw_cursor_triangle(SkiesTask *object);
ShopEquipmentDetailWindowCreateTask *shop_equipment_detail_window_create(void *owner, f32 value);
ShopTextWindowCreateTask *shop_text_window_create(void *parent, f32 value);
void shop_set_description_text(void *value);
void shop_description_window_task(ShopDescriptionWindowTaskRecord *self);
ShopDescriptionWindowCreateRecord *shop_description_window_create(void *owner, int index_wide, f32 value);
void shop_detail_window_task(ShopTextWindowTaskTask *self);
ShopCreateDetailWindowRecord *shop_create_detail_window(void *owner);
void shop_gold_window_task(ShopGoldWindowTaskRecord *self);
ShopGoldWindowTaskRecord *shop_gold_window_create(void *parent);
void menu_draw_item_icon(Context *context, float *xy, int id, int mode, int dx, int dy, float alpha);
void shop_draw_equipment_detail_text(ShopDrawEquipmentDetailTextTask *task);
void shop_panel_draw_indexed_variant(int x_wide, int y_wide, int index_wide);
void wanted_list_draw_poster_text(int x_wide, int y_wide, s32 bounty_x, s32 bounty_y, int index_wide);
void menu_draw_eight_entry_column(MenuDrawEightEntryColumnMenu *menu);

/* --- 0x801AB9D0: creates the tiled backdrop task (callback shop_backdrop_task) with a 6-byte payload --- */

/* Creates the tiled backdrop task (callback shop_backdrop_task) with a 6-byte
 * payload.
 */
SkiesTask *shop_create_backdrop_task(void *parent) {
    SkiesTask *obj = task_create_at_head(parent, shop_backdrop_task);

    TASK_SLOT0(obj) = arena_allocate_counted_flagged_list0(1, 6);
    ((ShopCreateBackdropTaskChild *)TASK_SLOT0(obj))->field_04 = *(s16 *)(party_derived_stats + 0x2D0);
    return obj;
}

/* --- 0x801ABA30: tiled backdrop task callback --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Departure from the decomp: the lists it
 * draws are sprite groups sprite_file_find_group returns, at retail layout (src/game/include/sprite.h), so
 * their texture and entries words (+0x00, +0x04) are 32-bit guest addresses; the decomp's
 * view declared them pointers, which moved the entry count it reads to host +0x10. The
 * task's flags and state are read at host +0x18/+0x19 (SkiesTask, task.h), where the
 * decomp's `u8 padc[12]` after the 8-byte parent pointer put them at +0x1C/+0x1D.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008; Decision 0009.
 *
 * See the comment above the function.
 */

/*
 * shop_backdrop_task: the menus' parchment backdrop task.
 * Game: the parchment behind the shop (and the menus built on it), drawn every frame
 *   while the menu is open.
 * In: object: the task (phase, flags; its parent's flags). Reads the menu resource
 *   root (menu_resource_root): slot 6's sprite group 0 (one 64x64 paper tile), slot 5 and
 *   slot 7's groups 0 to 3 (the borders, corners and ruled lines), slot 8's group 13.
 * Out: nothing.
 * Side effects: draws the tile 80 times in a 10x8 grid from (0, 0) at 64-pixel steps
 *   (menu_sprites_draw_list_at_state, one list each), then the overlay groups (menu_sprites_draw_list_at_origin), each a step of
 *   lbl_8034B87C nearer; sets flag 0x40 when its parent has, and on shutdown (phase
 *   255, or the global reset_in_progress). With --widescreen the tiles and border rows
 *   stretch across the wide frame and the side borders move to its sides
 *   (skies_widescreen_backdrop).
 * Confirmed: the grid and the overlays' sizes from a --widescreen run's draw log in the
 *   shop (frame 3900: 80 one-tile lists; 16x32 to 64x32 border pieces at y 13 to 45 and
 *   435 to 467, 2-high ruled lines, 32x32 corners, a 256x256 compass); docs/widescreen.md.
 */
extern void skies_widescreen_backdrop(int mode);
void shop_backdrop_task(Object *object) {
  /* global shutdown request */
  if (reset_in_progress)
    object->phase = 255;
  switch (object->phase) {
  case 0:
  case 254: {
    float depth = -10100.0f;
    Draw draw;
    int y, x;
    draw.list = sprite_file_find_group((*(ResourceRoot *)&menu_resource_root).slots[6], 0);
    draw.z = -10100.0f;
    draw.rgb = draw.alpha = 1.0f;
    draw.resource = (*(ResourceRoot *)&menu_resource_root).slots[3];
    draw.flags = 1;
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
        menu_sprites_draw_list_at_state(&draw, position);
        depth += 0.05f;
      }
    }
    skies_widescreen_backdrop(2);
    draw.list = sprite_file_find_group((*(ResourceRoot *)&menu_resource_root).slots[5], 0);
    depth += 0.05f;
    draw.z = depth;
    draw.flags = 3;
    draw.resource = (*(ResourceRoot *)&menu_resource_root).slots[3];
    menu_sprites_draw_list_at_origin(&draw);
    draw.flags = 1;
    draw.resource = (*(ResourceRoot *)&menu_resource_root).slots[2];
    draw.list = sprite_file_find_group((*(ResourceRoot *)&menu_resource_root).slots[7], 0);
    depth += 0.05f;
    draw.z = depth;
    menu_sprites_draw_list_at_origin(&draw);
    depth += 0.05f * (float)sprite_file_find_group((*(ResourceRoot *)&menu_resource_root).slots[7], 0)->count_08;
    draw.z = depth;
    draw.list = sprite_file_find_group((*(ResourceRoot *)&menu_resource_root).slots[7], 3);
    menu_sprites_draw_list_at_origin(&draw);
    depth += 0.05f * (float)sprite_file_find_group((*(ResourceRoot *)&menu_resource_root).slots[7], 3)->count_08;
    draw.z = depth;
    draw.list = sprite_file_find_group((*(ResourceRoot *)&menu_resource_root).slots[7], 1);
    menu_sprites_draw_list_at_origin(&draw);
    draw.z = depth +
             0.05f * (float)sprite_file_find_group((*(ResourceRoot *)&menu_resource_root).slots[7], 1)->count_08;
    draw.list = sprite_file_find_group((*(ResourceRoot *)&menu_resource_root).slots[7], 2);
    menu_sprites_draw_list_at_origin(&draw);
    draw.resource = (*(ResourceRoot *)&menu_resource_root).slots[2];
    draw.list = sprite_file_find_group((*(ResourceRoot *)&menu_resource_root).slots[8], 13);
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

/* --- 0x801ABD40: draw a shop label window --- */

/*
 * shop_label_window_task: draw a shop label window.
 *
 * Game: a small shop window holding one label, chosen by the panel's selector from shop_label_texts.
 * In: self (the window task: mode record at +0x24, panel record at +0x28). States 0 and 0xFE draw
 *   unless the mode is 1; state 0xFF ends the task.
 * Out: none.
 * Side effects: steps the panel record (panel_record_step) and queues the window's sprites and text; on
 *   state 0xFF sets task flag 0x40.
 * Confirmed: read from the code and the decompiled source; not traced
 *   in a run
 */
void shop_label_window_task(ShopLabelWindowTaskRecord *self) {
    f32 saved;
    s32 x;
    s32 y;

    if (reset_in_progress != 0) {
        self->state19 = 0xff;
    }

    switch (self->state19) {
    case 0:
    case 0xfe:
        if (self->payload24->mode == 1) {
            break;
        }

        panel_record_step(self->payload28);
        menu_sprites_draw_run(
            ((char *)&menu_resource_root) + 8,
            shop_label_window_sprites,
            (void *)4,
            &self->payload28->field_04,
            self->payload28->field_00,
            1.0f,
            1.0f);

        saved = text_style_get_depth();
        text_style_set_depth(-4027.5f);
        text_colour_stack_push();
        text_style_set_colour(0xff201008);
        x = (s32)(24.0f + self->payload28->field_04);
        y = (s32)(20.0f + self->payload28->field_08);
        text_queue_at_position(x, y, shop_label_texts[self->payload28->field_56]);
        text_colour_stack_pop(1);
        text_style_set_depth(saved);
        break;
    case 0xff:
        panel_record_empty_stub(self);
        self->flags18 |= 0x40;
        break;
    }
}

/* --- 0x801ABE90: create a shop label window --- */

/*
 * shop_label_window_create: create a shop label window.
 *
 * Game: opens the small label window of the exchange and buy menus.
 * In: owner (the parent task).
 * Out: the new task.
 * Side effects: creates a task after the parent with shop_label_window_task as its function, allocates its
 *   records (0x58 and 0x6C bytes) and seeds the panel's position, target and depth.
 * Confirmed: read from the code and the decompiled source; not traced
 *   in a run
 */
ShopLabelWindowCreateTask *shop_label_window_create(void *owner) {
    ShopLabelWindowCreateTask *task = task_create_after_parent(owner, shop_label_window_task);

    task->payload_24 = arena_allocate_counted_flagged_list0(1, 0x58);
    task->payload_28 = arena_allocate_counted_flagged_list0(1, 0x6c);
    task->payload_28->field_40 = 0;
    task->payload_24->field_00 = 0;
    task->payload_28->field_04 = -260.0f;
    task->payload_28->field_0c = -260.0f;
    task->payload_28->field_08 = 324.0f;
    task->payload_28->field_10 = 324.0f;
    task->payload_28->field_1c = 0.0f;
    task->payload_28->field_20 = 0.0f;
    task->payload_28->field_38 = 1.0f;
    task->payload_28->field_34 = 1.0f;
    task->payload_28->field_00 = -4250.0f;
    task->field_2c = 0;
    panel_record_reset_to_lower(task->payload_28);
    panel_record_update_corners(task->payload_28);

    return task;
}

/* --- 0x801ABF70: draw a shop icon window --- */

/*
 * shop_icon_window_task: draw a shop icon window.
 *
 * Game: a small shop window holding one sprite.
 * In: self (the window task: mode record at +0x24, panel record at +0x28). States 0 and 0xFE draw
 *   unless the mode is 1; state 0xFF ends the task.
 * Out: none.
 * Side effects: steps the panel record (panel_record_step) and queues the window's sprites and text; on
 *   state 0xFF sets task flag 0x40.
 * Confirmed: read from the code and the decompiled source; not traced
 *   in a run
 */
void shop_icon_window_task(ShopIconWindowTaskTask *self) {
    f32 saved;

    switch (self->state_19) {
    case 0:
    case 0xfe:
        if (self->payload_24->mode == 1) {
            break;
        }

        panel_record_step(self->payload_28);
        menu_sprites_draw_run(
            ((char *)&menu_resource_root) + 8,
            shop_icon_window_sprites,
            (void *)4,
            &self->payload_28->field_04,
            self->payload_28->field_00,
            1.0f,
            1.0f);

        menu_draw_sprite_with_texture_table(
            19.0f + self->payload_28->field_04,
            17.0f + self->payload_28->field_08,
            -27.5f + self->payload_28->field_00);

        saved = text_style_get_depth();
        text_colour_stack_push();
        text_style_set_colour(0xff201008);
        text_style_set_depth(-27.5f + self->payload_28->field_00);
        text_colour_stack_pop(1);
        text_style_set_depth(saved);
        break;
    case 0xff:
        ((void (*)(void))panel_record_empty_stub)();
        self->flags_18 |= 0x40;
        break;
    }
}

/* --- 0x801AC094: create a shop icon window --- */

/*
 * shop_icon_window_create: create a shop icon window.
 *
 * Game: opens the icon window of the buy menu.
 * In: owner (the parent task).
 * Out: the new task.
 * Side effects: creates a task after the parent with shop_icon_window_task as its function, allocates its
 *   records (0x58 and 0x6C bytes) and seeds the panel's position, target and depth.
 * Confirmed: read from the code and the decompiled source; not traced
 *   in a run
 */
ShopLabelWindowCreateTask *shop_icon_window_create(void *owner) {
    ShopLabelWindowCreateTask *task = task_create_after_parent(owner, shop_icon_window_task);

    task->payload_24 = arena_allocate_counted_flagged_list0(1, 0x58);
    task->payload_28 = arena_allocate_counted_flagged_list0(1, 0x6c);
    task->payload_28->field_40 = 0;
    task->payload_24->field_00 = 0;
    task->payload_28->field_04 = 640.0f;
    task->payload_28->field_0c = 640.0f;
    task->payload_28->field_08 = 84.0f;
    task->payload_28->field_10 = 84.0f;
    task->payload_28->field_1c = 0.0f;
    task->payload_28->field_20 = 0.0f;
    task->payload_28->field_38 = 1.0f;
    task->payload_28->field_34 = 1.0f;
    task->payload_28->field_00 = -4350.0f;
    task->field_2c = 0;
    panel_record_reset_to_lower(task->payload_28);

    return task;
}

/* --- 0x801AC16C: draw the discovery detail window --- */

/*
 * discovery_detail_window_task: draw the discovery detail window.
 *
 * Game: the two boxes of a discovery's detail view and its text.
 * In: self (the window task: mode record at +0x24, panel record at +0x28). States 0 and 0xFE draw
 *   unless the mode is 1; state 0xFF ends the task.
 * Out: none.
 * Side effects: steps the panel record (panel_record_step) and queues the window's sprites and text; on
 *   state 0xFF sets task flag 0x40.
 * Confirmed: read from the code and the decompiled source; not traced
 *   in a run
 */
void discovery_detail_window_task(DiscoveryDetailWindowTaskTask *self) {
    DiscoveryDetailWindowTaskPayload28 *payload;
    f32 saved;
    s32 x;
    s32 y;

    switch (self->state_19) {
    case 0:
    case 0xfe:
        if (self->payload_24->mode == 1) {
            break;
        }

        panel_record_step(self->payload_28);
        panel_record_update_corners(self->payload_28);

        payload = self->payload_28;
        menu_sprites_draw_run(
            ((char *)&menu_resource_root) + 8,
            discovery_detail_sprites,
            (void *)3,
            &payload->field_24,
            payload->field_00,
            1.0f,
            1.0f);

        payload = self->payload_28;
        menu_sprites_draw_run(
            ((char *)&menu_resource_root) + 8,
            discovery_detail_second_sprite,
            (void *)1,
            &payload->field_2c,
            payload->field_00,
            1.0f,
            1.0f);

        saved = text_style_get_depth();
        text_colour_stack_push();
        text_style_set_colour(0xff201008);
        text_style_set_depth(-27.5f + self->payload_28->field_00);
        payload = self->payload_28;
        if (payload->field_4c != 0) {
            x = (s32)(24.0f + payload->field_24);
            y = (s32)(20.0f + payload->field_28);
            text_queue_at_position(x, y, payload->field_4c);
        }
        text_colour_stack_pop(1);
        text_style_set_depth(saved);
        break;
    case 0xff:
        ((void (*)(void))panel_record_empty_stub)();
        self->flags_18 |= 0x40;
        break;
    }
}

/* --- 0x801AC2E4: create the discovery detail window task --- */

/*
 * Departure from the decomp: the
 * discovery table discovery_entries keeps its retail layout (config/data_layouts.json): 89
 * 0x28-byte entries whose text words +0x00/+0x04/+0x08 are guest addresses, read through
 * HOST(); the decomp's 8-byte pointers read the table at a 0x30 stride. The window keeps
 * the host pointer in its own record (+0x4C of the 0x6C-byte block, as this unit's view
 * lays it out).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008.
 *
 * Creates the task under `owner` with a 1-byte mode block and a 0x6C-byte window record,
 * picks the selected discovery's text by its category (discovery_rank_for_level: 0 the +0x00 text, 1
 * the +0x08 text, 2 the +0x04 text, else none), clears the mode and flag bytes, fills the
 * window's position and size floats and initialises its box (panel_record_reset_to_lower, panel_record_update_corners).
 */

DiscoveryDetailCreateWindowTaskTask *discovery_detail_create_window_task(void *owner) {
    DiscoveryDetailCreateWindowTaskTask *task = task_create_after_parent(owner, discovery_detail_window_task);
    s8 category;

    task->payload_24 = arena_allocate_counted_flagged_list0(1, 0x58);
    task->payload_28 = arena_allocate_counted_flagged_list0(1, 0x6c);

    category = (s8)discovery_rank_for_level(
        (s16)SHOP_STATE(shop_screen_task)->item_06
    );
    switch (category) {
    case 0:
        task->payload_28->field_4c =
            HOST(discovery_entries[SHOP_STATE(shop_screen_task)->item_06].field_00);
        break;
    case 1:
        task->payload_28->field_4c =
            HOST(discovery_entries[SHOP_STATE(shop_screen_task)->item_06].field_08);
        break;
    case 2:
        task->payload_28->field_4c =
            HOST(discovery_entries[SHOP_STATE(shop_screen_task)->item_06].field_04);
        break;
    default:
        task->payload_28->field_4c = 0;
        break;
    }

    task->payload_28->field_40 = 0;
    task->payload_24->mode = 0;
    task->payload_28->field_04 = -348.0f;
    task->payload_28->field_0c = -348.0f;
    task->payload_28->field_08 = 36.0f;
    task->payload_28->field_10 = 36.0f;
    task->payload_28->field_1c = 0.0f;
    task->payload_28->field_20 = 0.0f;
    task->payload_28->field_38 = 1.0f;
    task->payload_28->field_34 = 1.0f;
    task->payload_28->field_00 = -4300.0f;
    task->field_2c = 0;
    panel_record_reset_to_lower(task->payload_28);
    panel_record_update_corners(task->payload_28);

    return task;
}

/* --- 0x801AC48C: draw the wanted list window --- */

/*
 * shop_wanted_list_window_task: draw the wanted list window.
 *
 * Game: the list window of the wanted list: its box, a cursor that bobs on a cosine, and the
 *   eight-entry column (menu_draw_eight_entry_column).
 * In: self (the window task: mode record at +0x24, panel record at +0x28). States 0 and 0xFE draw
 *   unless the mode is 1; state 0xFF ends the task.
 * Out: none.
 * Side effects: steps the panel record (panel_record_step) and queues the window's sprites and text; on
 *   state 0xFF sets task flag 0x40.
 * Confirmed: read from the code and the decompiled source; not traced
 *   in a run
 */
#pragma STDC FP_CONTRACT ON /* skies: on */
void shop_wanted_list_window_task(ShopWantedListWindowTaskTask *self) {
    ShopWantedListWindowTaskPayload30 *state;
    ShopLabelWindowCreatePayload28 *payload;
    void *renderer;
    f32 saved;

    switch (self->state_19) {
    case 0:
    case 0xfe:
        if (self->payload_24->mode == 1) {
            break;
        }

        panel_record_step(self->payload_28);
        renderer = ((char *)&menu_resource_root) + 8;
        menu_sprites_draw_run(
            renderer,
            wanted_list_window_sprites,
            (void *)4,
            &self->payload_28->field_04,
            self->payload_28->field_00,
            1.0f,
            1.0f);

        shop_detail_item = self->payload_30->field_1a;
        self->payload_30->field_0c = (f32)(self->payload_30->field_1a * 0x18);

        payload = self->payload_28;
        state = self->payload_30;
        if ((state->field_1f & 1) != 0 && state->field_1e != 0xff) {
            f32 sine = 0.0f;

                if ((state->field_1f & 2) != 0) {
                    state->field_00 = payload->field_04 + state->field_08;
                    state->field_04 = payload->field_08 + state->field_0c;
                    state->field_10 = 0.3f *
                                      angle_cosine_16bit(state->field_14) + 1.0f;
                    state->field_14 += 0x800;
                    sine = state->field_10;
                }

                menu_sprites_draw_placed_list(
                    renderer,
                    shop_list_cursor_sprite,
                    1,
                    payload->field_00,
                    sine,
                    1.0f,
                    state,
                    state->field_1e);
        }

        saved = text_style_get_depth();
        text_colour_stack_push();
        text_style_set_colour(0xff201008);
        menu_draw_eight_entry_column(self);
        text_style_set_depth(-27.5f + self->payload_28->field_00);
        text_colour_stack_pop(1);
        text_style_set_depth(saved);
        break;
    case 0xff:
        ((void (*)(void))panel_record_empty_stub)();
        self->flags_18 |= 0x40;
        break;
    }
}
#pragma STDC FP_CONTRACT DEFAULT /* skies: reset */

/* --- 0x801AC678: discovery list window task --- */

#pragma STDC FP_CONTRACT ON /* skies: on */
void discovery_list_window_task(DiscoveryListWindowTaskTask *self) {
    ShopWantedListWindowTaskPayload30 *state;
    ShopLabelWindowCreatePayload28 *payload;
    void *renderer;
    f32 saved;

    switch (self->state_19) {
    case 0:
    case 0xfe:
        if (self->payload_24->mode == 1) {
            break;
        }

        panel_record_step(self->payload_28);
        renderer = ((char *)&menu_resource_root) + 8;
        menu_sprites_draw_run(
            renderer,
            discovery_list_window_sprites,
            (void *)4,
            &self->payload_28->field_04,
            self->payload_28->field_00,
            1.0f,
            1.0f);

        if (((DiscoveryListWindowTaskState *)shop_screen_task->slots[2])->field_06 != 0) {
            state = self->payload_30;
            payload = self->payload_28;
            if ((state->field_1f & 1) != 0 && state->field_1e != 0xff) {
                f32 sine = 0.0f;

                if ((state->field_1f & 2) != 0) {
                    state->field_00 = payload->field_04 + state->field_08;
                    state->field_04 = payload->field_08 + state->field_0c;
                    state->field_10 = 0.3f *
                                      angle_cosine_16bit(state->field_14) +
                                      1.0f;
                    state->field_14 += 0x800;
                    sine = state->field_10;
                }

                menu_sprites_draw_placed_list(
                    renderer,
                    shop_list_cursor_sprite,
                    1,
                    payload->field_00,
                    sine,
                    1.0f,
                    state,
                    state->field_1e);
            }
        }

        if (((DiscoveryListWindowTaskState *)shop_screen_task->slots[2])->field_04 != 0) {
            self->payload_38->field_08 = 2;
            self->payload_38->field_00 = self->payload_28->field_04;
            self->payload_38->field_04 = self->payload_28->field_08;
            menu_panel_draw_anchor_marker(self);
        }

        saved = text_style_get_depth();
        text_colour_stack_push();
        discovery_list_draw_page(self);
        text_style_set_depth(-27.5f + self->payload_28->field_00);
        text_colour_stack_pop(1);
        text_style_set_depth(saved);
        break;
    case 0xff:
        ((void (*)(void))panel_record_empty_stub)();
        self->flags_18 |= 0x40;
        break;
    }
}
#pragma STDC FP_CONTRACT DEFAULT /* skies: reset */

/* --- 0x801AC87C: draw a discovery list page --- */

/*
 * Departure from the decomp: the discovery
 * table discovery_entries keeps its retail layout (config/data_layouts.json): 89 0x28-byte
 * entries whose text words +0x00/+0x04/+0x08 are guest addresses, read through HOST();
 * the decomp's 8-byte pointer read the table at a 0x30 stride. The discovery root
 * shop_screen_task is a task (shop_screen_create_task, task.h), so its slot 2 (the list state, retail
 * +0x2C) is host +0x38, where the decomp's `u8 pad_00[0x2c]` view read host +0x30 (slot
 * 1); this unit's own task view already puts slots 0, 1 and 3 at host +0x28, +0x30 and
 * +0x40.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header).
 *
 * Prints the empty-list message (shop_panel_texts[12]) when the list is empty; otherwise the
 * six rows of the current page: with mode word +0x08 clear, each discovery's text from
 * discovery_choose_description (dimmed in 0x40201008 when flagged or of kind 3) and its
 * discovery_entry_text(index, 0) number; with it set, the table's +0x04 text and
 * discovery_entry_text(index, 1).
 */

/*
 * discovery_list_draw_page: draws one page (six rows) of the discovery list.
 *
 * Game: inferred the menu page listing the discoveries found, each with its number; not yet
 *   confirmed in a run.
 * In: self, the page task (slot 0 mode block, +0x08 picks which text and number to show; slot
 *   1 position; slot 3 cursor, page at +0x18); the discovery root shop_screen_task's slot 2 list
 *   (count +0x06, six-byte rows {kind, flag, index} from +0x08, built by discovery_list_build_sorted or
 *   discovery_list_build_sorted_stage); the discovery table discovery_entries (0x28-byte entries, text words as guest
 *   addresses).
 * Out: nothing.
 * Side effects: text draws only (dimmed 0x40201008 for flagged rows or kind 3); prints
 *   shop_panel_texts[12] when the list is empty.
 * Confirmed: read from code. Its slot 2 read at host +0x38 is the reference the decomp units
 *   discovery_list_window_task, shop_paged_item_list_task, discovery_list_build_sorted and discovery_list_build_sorted_stage were wrong against until the task
 *   header views (PR #54, the development notes).
 */
void discovery_list_draw_page(DiscoveryListDrawPageTask *self)
{
    s32 index;
    s32 i;

    if (self->payload_24->field_08 == 0) {
        if (((DiscoveryListDrawPageState *)shop_screen_task->slots[2])->count_06 == 0) {
            text_style_set_colour(0xff201008);
            text_queue_at_position((s32)(40.0f + self->payload_28->x_04),
                        (s32)(12.0f + self->payload_28->y_08), shop_panel_texts[11]);
        } else {
            for (i = 0; i < 6; i++) {
                index = ((DiscoveryListDrawPageState *)shop_screen_task->slots[2])->slots_08[i + self->payload_30->page_18 * 6].index_02;
                if (index != -1) {
                    if (((DiscoveryListDrawPageState *)shop_screen_task->slots[2])->slots_08[i + self->payload_30->page_18 * 6].flag_01 != 0 ||
                        ((DiscoveryListDrawPageState *)shop_screen_task->slots[2])->slots_08[i + self->payload_30->page_18 * 6].kind_00 == 3) {
                        text_style_set_colour(0x40201008);
                    } else {
                        text_style_set_colour(0xff201008);
                    }
                    text_queue_at_position((s32)(16.0f + self->payload_28->x_04),
                                (s32)((12.0f + self->payload_28->y_08) + (f32)(i * 0x18)),
                                discovery_choose_description(index));
                    text_queue_number((s32)(288.0f + self->payload_28->x_04),
                                (s32)((12.0f + self->payload_28->y_08) + (f32)(i * 0x18)),
                                discovery_entry_text(index, 0), 0xc008);
                }
            }
        }
    } else {
        if (((DiscoveryListDrawPageState *)shop_screen_task->slots[2])->count_06 == 0) {
            text_style_set_colour(0xff201008);
            text_queue_at_position((s32)(40.0f + self->payload_28->x_04),
                        (s32)(12.0f + self->payload_28->y_08), shop_panel_texts[12]);
        } else {
            text_style_set_colour(0xff201008);
            for (i = 0; i < 6; i++) {
                index = ((DiscoveryListDrawPageState *)shop_screen_task->slots[2])->slots_08[i + self->payload_30->page_18 * 6].index_02;
                if (index != -1) {
                    text_queue_at_position((s32)(16.0f + self->payload_28->x_04),
                                (s32)((12.0f + self->payload_28->y_08) + (f32)(i * 0x18)),
                                HOST(((DiscoveryListDrawPageEntry *)&discovery_entries)[index].text_04));
                    text_queue_number((s32)(288.0f + self->payload_28->x_04),
                                (s32)((12.0f + self->payload_28->y_08) + (f32)(i * 0x18)),
                                discovery_entry_text(index, 1), 0xc008);
                }
            }
        }
    }
}

/* --- 0x801ACC00: create the wanted list window --- */

/*
 * shop_wanted_list_window_create: create the wanted list window.
 *
 * Game: opens the wanted list's list window.
 * In: owner, value (stored in the mode record at +8).
 * Out: the new task.
 * Side effects: creates a task after the parent with shop_wanted_list_window_task as its function, allocates its
 *   records (0x58, 0x6C, 0x20 and 0x18 bytes) and seeds the panel's position, target and depth.
 * Confirmed: read from the code and the decompiled source; not traced
 *   in a run
 */
ShopWantedListWindowCreateTask *shop_wanted_list_window_create(void *owner, int value_wide) { u16 value = (u16)value_wide; /* skies: narrowed on entry, as on PowerPC */
    ShopWantedListWindowCreateTask *task = task_create_after_parent(owner, shop_wanted_list_window_task);

    task->payload_24 = arena_allocate_counted_flagged_list0(1, 0x58);
    task->payload_28 = arena_allocate_counted_flagged_list0(1, 0x6c);
    task->payload_30 = arena_allocate_counted_flagged_list0(1, 0x20);
    task->payload_38 = arena_allocate_counted_flagged_list0(1, 0x18);
    task->field_2c = 0;
    task->payload_24->field_08 = value;
    task->payload_30->field_1e = 4;
    task->payload_30->field_1f = 3;
    task->payload_30->field_18 = 0;
    task->payload_30->field_1a = 0;
    task->payload_28->field_40 = 0;
    task->payload_24->field_00 = 0;
    task->payload_28->field_04 = 648.0f;
    task->payload_28->field_0c = 648.0f;
    task->payload_28->field_08 = 38.0f;
    task->payload_28->field_10 = 38.0f;
    task->payload_28->field_1c = 0.0f;
    task->payload_28->field_20 = 0.0f;
    task->payload_28->field_38 = 1.0f;
    task->payload_28->field_34 = 1.0f;
    task->payload_28->field_00 = -4500.0f;
    panel_record_reset_to_lower(task->payload_28);

    return task;
}

/* --- 0x801ACD38: create the discovery list window --- */

/*
 * discovery_list_window_create: create the discovery list window.
 *
 * Game: opens the discovery list's window in the exchange and buy menus.
 * In: owner, value (stored in the mode record at +8).
 * Out: the new task.
 * Side effects: creates a task after the parent with discovery_list_window_task as its function,
 *   allocates its records (0x58, 0x6C, 0x20 and 0x18 bytes) and seeds the panel's position,
 *   target and depth.
 * Confirmed: read from the code and the decompiled source; not traced
 *   in a run
 */
ShopWantedListWindowCreateTask *discovery_list_window_create(void *owner, int value_wide) { u16 value = (u16)value_wide; /* skies: narrowed on entry, as on PowerPC */
    ShopWantedListWindowCreateTask *task = task_create_after_parent(owner, discovery_list_window_task);

    task->payload_24 = arena_allocate_counted_flagged_list0(1, 0x58);
    task->payload_28 = arena_allocate_counted_flagged_list0(1, 0x6c);
    task->payload_30 = arena_allocate_counted_flagged_list0(1, 0x20);
    task->payload_38 = arena_allocate_counted_flagged_list0(1, 0x18);
    task->field_2c = 0;
    task->payload_24->field_08 = value;
    task->payload_30->field_1e = 4;
    task->payload_30->field_1f = 3;
    task->payload_30->field_18 = 0;
    task->payload_30->field_1a = 0;
    task->payload_28->field_40 = 0;
    task->payload_24->field_00 = 0;
    task->payload_28->field_04 = 648.0f;
    task->payload_28->field_0c = 648.0f;
    task->payload_28->field_08 = 38.0f;
    task->payload_28->field_10 = 38.0f;
    task->payload_28->field_1c = 0.0f;
    task->payload_28->field_20 = 0.0f;
    task->payload_28->field_38 = 1.0f;
    task->payload_28->field_34 = 1.0f;
    task->payload_28->field_00 = -4500.0f;
    panel_record_reset_to_lower(task->payload_28);

    return task;
}

/* --- 0x801ACE70: draw the equipment comparison windows --- */

/*
 * shop_equipment_comparison_task: draw the equipment comparison windows.
 *
 * Game: the pair of windows that compare a piece of equipment across the party
 *   (shop_draw_equipment_comparison); in mode 1 the page button flips between two pages with a
 *   sound.
 * In: self (the window task: mode record at +0x24, panel record at +0x28). States 0 and 0xFE draw
 *   unless the mode is 1; state 0xFF ends the task.
 * Out: none.
 * Side effects: steps the panel record (panel_record_step) and queues the window's sprites and text; on
 *   state 0xFF sets task flag 0x40.
 *   With --widescreen it is drawn at the wide frame's right side: the equipment comparison
 *   windows at the right (skies_widescreen_pin; port only, off by default).
 * Confirmed: read from the code and the decompiled source; not traced
 *   in a run;
 *   the right pin from the 2026-11-15 trace of the s35 replay's ship parts shop
 *   (docs/widescreen.md, "Edge pinning: who draws what"); not yet seen pinned in a capture.
 */
void shop_equipment_comparison_task(ShopEquipmentComparisonTaskObject *self) {
    const int skies_pin = skies_widescreen_pin(SKIES_PIN_RIGHT); /* skies: --widescreen edge pin */
    ShopEquipmentComparisonTaskPayload28 *payload;
    f32 saved;

    switch (self->state_19) {
    case 0:
    case 0xfe:
        if (self->payload_24->mode == 1) {
            break;
        }

        panel_record_step(self->payload_28);
        panel_record_step(self->payload_2c);
        panel_record_update_corners(self->payload_28);
        panel_record_update_corners(self->payload_2c);

        payload = self->payload_28;
        menu_sprites_draw_run(
            ((char *)&menu_resource_root) + 8,
            equipment_comparison_sprites_a[payload->field_54].field_00,
            equipment_comparison_sprites_a[payload->field_54].field_04,
            &payload->field_24,
            payload->field_00,
            payload->field_34,
            1.0f);

        payload = self->payload_2c;
        menu_sprites_draw_run(
            ((char *)&menu_resource_root) + 8,
            equipment_comparison_sprites_b[payload->field_54].field_00,
            equipment_comparison_sprites_b[payload->field_54].field_04,
            &payload->field_24,
            payload->field_00,
            payload->field_34,
            1.0f);

        saved = text_style_get_depth();
        text_colour_stack_push();
        shop_draw_equipment_comparison(self);
        text_colour_stack_pop(1);
        text_style_set_depth(saved);

        switch ((int)self->payload_28->field_54) {
        case 1:
            if (menu_input_fires(0, 10) != 0) {
                self->payload_24->field_10 += 1;
                self->payload_24->field_10 =
                    self->payload_24->field_10 & 1;
                menu_sound_play(4);
            }
            break;
        }
        break;
    case 0xff:
        ((void (*)(void))panel_record_empty_stub)();
        self->flags_18 |= 0x40;
        break;
    }
    skies_widescreen_pin(skies_pin);
}

/* --- 0x801AD00C: create the equipment comparison windows --- */

/*
 * shop_equipment_comparison_create: create the equipment comparison windows.
 *
 * Game: opens the pair of comparison windows for a purchase.
 * In: owner, mode, selector (the item).
 * Out: the new task.
 * Side effects: creates a task after the parent with shop_equipment_comparison_task as its function, allocates its
 *   records (0x58 and two of 0x6C bytes) and seeds the panel's position, target and depth.
 * Confirmed: read from the code and the decompiled source; not traced
 *   in a run
 */
ShopEquipmentComparisonCreateTask *shop_equipment_comparison_create(void *owner, int mode_wide, int selector_wide) { u8 mode = (u8)mode_wide; u16 selector = (u16)selector_wide; /* skies: narrowed on entry, as on PowerPC */
    ShopEquipmentComparisonCreateTask *task = task_create_after_parent(owner, shop_equipment_comparison_task);
    u8 index = mode;

    task->payload_24 = arena_allocate_counted_flagged_list0(1, 0x58);
    task->payload_28 = arena_allocate_counted_flagged_list0(1, 0x6c);
    task->payload_28->field_40 = 0;
    task->payload_28->field_04 = 648.0f;
    task->payload_28->field_0c = 648.0f;
    task->payload_28->field_08 = equipment_comparison_first_rows[index];
    task->payload_28->field_10 = equipment_comparison_first_rows[index];
    panel_record_reset_to_lower(task->payload_28);

    task->payload_28->field_00 = (mode == 0)
                                     ? -4600.0f
                                     : -4700.0f;
    task->payload_28->field_34 = (mode & 1) == 0
                                     ? 0.7f
                                     : 1.0f;
    task->payload_28->field_38 = 1.0f;
    task->payload_28->field_52 = 1;
    task->payload_28->field_54 = mode;
    task->payload_28->field_56 = selector;

    task->payload_2c = arena_allocate_counted_flagged_list0(1, 0x6c);
    task->payload_2c->field_40 = 0;
    task->payload_2c->field_04 = 648.0f;
    task->payload_2c->field_0c = 648.0f;
    task->payload_2c->field_08 = equipment_comparison_second_rows[index];
    task->payload_2c->field_10 = equipment_comparison_second_rows[index];
    panel_record_reset_to_lower(task->payload_2c);

    task->payload_2c->field_00 = (mode == 0)
                                     ? -4650.0f
                                     : -4750.0f;
    task->payload_2c->field_34 = (mode & 1) == 0
                                     ? 0.7f
                                     : 1.0f;
    task->payload_2c->field_38 = 1.0f;
    task->payload_2c->field_52 = 1;
    task->payload_2c->field_54 = mode;

    task->payload_24->mode = 0;
    return task;
}

/* --- 0x801AD1D4: draw the equipment comparison pages of the shop screen --- */

#define TEXT_AT(x, y, text) text_queue_at_position((s16)(s32)(x), (s16)(s32)(y), (text))

#define NUMBER_AT(x, y, value, packed) text_queue_number((s16)(s32)(x), (s16)(s32)(y), (value), (packed))

#define STAT_AT(x, y, value, format) menu_draw_mode_number((value), (format), (x), (y))

#define menu_items_0728 ((const MenuItem *)(shop_panel_constants + 0x728))

#define menu_items_0750 ((const MenuItem *)(shop_panel_constants + 0x750))

#define menu_colors_241C ((const u32 *)(shop_panel_constants + 0x241C))

#define stat_positions_2434 ((const Position *)(shop_panel_constants + 0x2434))

#define stat_columns_24A4 ((const s16 (*)[4])(shop_panel_constants + 0x24A4))

#define stat_columns_24B4 ((const s16 (*)[4])(shop_panel_constants + 0x24B4))

#define SHOP_ROSTER ((ShopDrawEquipmentComparisonRoster *)shop_screen_task->slots[1])

#define SHOP_FLAG(m) (((const u8 *)SHOP_STATE(shop_screen_task))[0x0C + (m)])

#define SHOP_MEMBER_NAME(m) ((const char *)HOST(SHOP_STATE(shop_screen_task)->party_38[m].source_00))

#define SHOP_SHIP_NAME ((const char *)HOST(SHOP_STATE(shop_screen_task)->ship_name_C8))

/*
 * Departure from the decomp: the decomp unit includes a header generated from the retail image
 * (generated/menu_rodata.h) for its share of the menu pool shop_panel_constants; the port has
 * no such header, so the unit was a trap. Here the pool is read in the retail image at
 * the unit's own offsets: the cursor and arrow items (+0x728, +0x750) and the stat
 * columns (+0x24A4, +0x24B4) are swapped as their declared types, the element colours
 * (+0x241C) and the stat positions (+0x2434) as words by a curated layout
 * (config/data_layouts.json lbl_802B8E20). The pool holds no pointer this unit reads.
 * The shop state (shop_screen_task's slot 0) keeps retail layout (src/game/include/shop_state.h):
 * the decomp's view declared each party slot's name as `char *`, putting the slots at
 * a 0x28 host stride and the ship's name (its entries[4]) past +0xC8; the names are
 * read through HOST() from the slots' and the ship's guest addresses instead. The
 * roster (slot 1) is pointer-free and keeps its retail layout.
 * text_queue_at_position and text_queue_number are declared with their definitions' s32 positions and
 * narrowed to s16 at the call, as the decomp's prototypes did; menu_draw_mode_number is declared
 * in its definition's parameter order; item_data_row_or_blank takes its id as int.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008; Decision 0012; Decision 0013.
 */

/* 0x14-byte positioned menu item (menu_sprites_draw_run / menu_sprites_draw_placed_list records). */

/* text_queue_at_position and text_queue_number take their positions as s32 (src/engine/text/fn_801E2EE4.c,
 * src/engine/text/fn_801E2B4C.c); the decomp's s16 prototypes narrowed them at the call, as
 * TEXT_AT and NUMBER_AT do (a float position converted to an int first, as fctiwz). */
/* menu_draw_mode_number's definition takes its int parameters first (src/matching/fn_801C3AEC.c);
 * the decomp declared the floats first, which is the same call on PowerPC. */

/* The menu pool shop_panel_constants in the retail image (the decomp's generated
 * menu_rodata.h copies it): the cursor items (+0x728, two) and the arrow item (+0x750),
 * halfwords and words as MenuItem declares them; the element colours (+0x241C) and the
 * stat positions (+0x2434), curated as words (config/data_layouts.json lbl_802B8E20);
 * the stat columns (+0x24A4, +0x24B4), halfwords. */

/* The shop screen task shop_screen_task: slot 0 the shop state at retail layout
 * (shop_state.h), slot 1 the comparison roster (pointer-free, retail layout). The
 * decomp's view of the state declared each party slot's name as `char *`, which put
 * the slots at a 0x28 host stride; here the names are the slots' guest addresses. */
/* Retail +0x0C + m: the member's comparison flag. */
/* Party slot m's name (its member record starts with it). */
/* The ship's name (the decomp's entries[4]). */

/* Draws a stat value in its comparison colour. */
static inline void DrawTintedStat(f32 x, f32 y, s32 value, u32 color)
{
    text_style_set_colour(color);
    STAT_AT(x, y, value, 0xc004);
}

/* Draws a plain number in its comparison colour. */
static inline void DrawTintedNumber(int x_wide, int y_wide, s32 value, u32 color)
{
    s16 x = (s16)x_wide;
    s16 y = (s16)y_wide;

    text_style_set_colour(color);
    NUMBER_AT(x, y, value, 0xc001);
}

/* Draws a member stat row: all seven values at the lower offset row. */
static inline void DrawMemberStats(const ShopDrawEquipmentComparisonStats *stats, f32 x, f32 y)
{
    STAT_AT(x + stat_positions_2434[7].x, y + stat_positions_2434[7].y, stats->values[0], 0xc004);
    STAT_AT(x + stat_positions_2434[8].x, y + stat_positions_2434[8].y, stats->values[1], 0xc004);
    STAT_AT(x + stat_positions_2434[9].x, y + stat_positions_2434[9].y, stats->values[2], 0xc004);
    STAT_AT(x + stat_positions_2434[10].x, y + stat_positions_2434[10].y, stats->values[3], 0xc004);
    STAT_AT(x + stat_positions_2434[11].x, y + stat_positions_2434[11].y, stats->values[4], 0xc004);
    STAT_AT(x + stat_positions_2434[12].x, y + stat_positions_2434[12].y, stats->values[5], 0xc004);
    STAT_AT(x + stat_positions_2434[13].x, y + stat_positions_2434[13].y, stats->values[6], 0xc004);
}

/* Draws the seven stat values of one block tinted by the other block's colours. */
static inline void DrawMemberTinted(const ShopDrawEquipmentComparisonMember *member, s32 shown, s32 tint, int x_wide, int y_wide)
{
    s16 x = (s16)x_wide;
    s16 y = (s16)y_wide;

    DrawTintedStat(x + stat_positions_2434[7].x, y + stat_positions_2434[7].y, member->blocks[shown].stats.values[0], member->blocks[tint].colors[0]);
    DrawTintedStat(x + stat_positions_2434[8].x, y + stat_positions_2434[8].y, member->blocks[shown].stats.values[1], member->blocks[tint].colors[1]);
    DrawTintedStat(x + stat_positions_2434[9].x, y + stat_positions_2434[9].y, member->blocks[shown].stats.values[2], member->blocks[tint].colors[2]);
    DrawTintedStat(x + stat_positions_2434[10].x, y + stat_positions_2434[10].y, member->blocks[shown].stats.values[3], member->blocks[tint].colors[3]);
    DrawTintedStat(x + stat_positions_2434[11].x, y + stat_positions_2434[11].y, member->blocks[shown].stats.values[4], member->blocks[tint].colors[4]);
    DrawTintedStat(x + stat_positions_2434[12].x, y + stat_positions_2434[12].y, member->blocks[shown].stats.values[5], member->blocks[tint].colors[5]);
    DrawTintedStat(x + stat_positions_2434[13].x, y + stat_positions_2434[13].y, member->blocks[shown].stats.values[6], member->blocks[tint].colors[6]);
    text_style_set_colour(0xff201008);
}

/* Draws one signed stat difference ("+n" green, "-n" red); a zero difference is skipped. */
static inline void DrawStatDiff(int ix_wide, int iy_wide, int value_wide)
{
    s16 ix = (s16)ix_wide;
    s16 iy = (s16)iy_wide;
    s16 value = (s16)value_wide;

    if (value != 0) {
        if (value < 0) {
            text_style_set_colour(0xffa00000);
            TEXT_AT(ix, iy, stat_decrease_mark);
            NUMBER_AT(ix, iy, (u16)-value, 0xc004);
        } else {
            text_style_set_colour(0xff00a000);
            TEXT_AT(ix, iy, stat_increase_mark);
            NUMBER_AT(ix, iy, value, 0xc004);
        }
    }
}

/* Draws the seven stat differences of a member comparison. */
static inline void DrawMemberDiffs(s16 *diffs, int x_wide, int y_wide)
{
    s16 x = (s16)x_wide;
    s16 y = (s16)y_wide;
    s16 k;

    text_colour_stack_push();
    for (k = 0; k < 7; k++) {
        DrawStatDiff(x + stat_positions_2434[k + 7].x, y + stat_positions_2434[k + 7].y, diffs[k]);
    }
    text_colour_stack_pop(1);
}

/* Ship stat row: values 1, 2, 4 and 7 in the ship column layout. */
static inline void DrawShipStats(const ShopDrawEquipmentComparisonStats *stats, int x_wide, int y_wide)
{
    s16 x = (s16)x_wide;
    s16 y = (s16)y_wide;

    NUMBER_AT(x + stat_columns_24B4[1][0], y, stats->values[1], 0xc004);
    NUMBER_AT(x + stat_columns_24B4[1][1], y, stats->values[2], 0xc004);
    NUMBER_AT(x + stat_columns_24B4[1][2], y, stats->values[4], 0xc004);
    NUMBER_AT(x + stat_columns_24B4[1][3], y, stats->values[7], 0xc004);
}

/* Ship equipment row: values 0, 3, 5 and 6 in the equipment column layout. */
static inline void DrawShipEquipStats(const ShopDrawEquipmentComparisonStats *stats, int x_wide, int y_wide)
{
    s16 x = (s16)x_wide;
    s16 y = (s16)y_wide;

    NUMBER_AT(x + stat_columns_24A4[1][0], y, stats->values[0], 0xc004);
    NUMBER_AT(x + stat_columns_24A4[1][1], y, stats->values[3], 0xc004);
    NUMBER_AT(x + stat_columns_24A4[1][2], y, stats->values[5], 0xc004);
    NUMBER_AT(x + stat_columns_24A4[1][3], y, stats->values[6], 0xc001);
}

/* Draws a ship stat row tinted by the other block's colours. */
static inline void DrawShipTinted(const ShopDrawEquipmentComparisonShip *ship, s32 shown, s32 tint, int x_wide, int y_wide)
{
    s16 x = (s16)x_wide;
    s16 y = (s16)y_wide;

    DrawTintedStat(x + stat_columns_24B4[1][0], y, ship->blocks[shown].stats.values[1], ship->blocks[tint].colors[1]);
    DrawTintedStat(x + stat_columns_24B4[1][1], y, ship->blocks[shown].stats.values[2], ship->blocks[tint].colors[2]);
    DrawTintedStat(x + stat_columns_24B4[1][2], y, ship->blocks[shown].stats.values[4], ship->blocks[tint].colors[4]);
    DrawTintedStat(x + stat_columns_24B4[1][3], y, ship->blocks[shown].stats.values[7], ship->blocks[tint].colors[7]);
}

/* Draws the second equipment row tinted by the first block's colours. */
static inline void DrawShipEquipTinted(const ShopDrawEquipmentComparisonShip *ship, int x_wide, int y_wide)
{
    s16 x = (s16)x_wide;
    s16 y = (s16)y_wide;

    DrawTintedStat(x + stat_columns_24A4[1][0], y, ship->equip[1].values[0], ship->blocks[0].colors[0]);
    DrawTintedStat(x + stat_columns_24A4[1][1], y, ship->equip[1].values[3], ship->blocks[0].colors[3]);
    DrawTintedStat(x + stat_columns_24A4[1][2], y, ship->equip[1].values[5], ship->blocks[0].colors[5]);
    DrawTintedNumber(x + stat_columns_24A4[1][3], y, ship->equip[1].values[6], ship->blocks[0].colors[6]);
}

/* Blinking selection cursor shared by the pages that accept input. */
static inline void DrawCursor(ShopDrawEquipmentComparisonTask *self)
{
    f32 arrow[2];

    ((s32 (*)(void *, const void *, s32, f32 *, f32, f32, f32))menu_sprites_draw_run)(((char *)&menu_resource_root) + 8, menu_items_0728, 2, &self->payload_28->cursor_24,
                -4550.0f, 1.0f, 1.0f);
    if (self->payload_24->timer_0c <= 24) {
        arrow[0] = self->payload_28->cursor_24;
        arrow[1] = self->payload_28->cursor_28 + self->payload_24->blink_08;
        ((s32 (*)(void *, const void *, s32, f32 *, f32, f32, f32))menu_sprites_draw_run)(((char *)&menu_resource_root) + 8, menu_items_0750, 1, arrow, -4550.0f, 1.0f, 1.0f);
    }
    self->payload_24->timer_0c++;
    if (self->payload_24->timer_0c >= 30) {
        self->payload_24->timer_0c = 0;
    }
    self->payload_24->blink_08 = self->payload_24->timer_0c >> 1;
}

void shop_draw_equipment_comparison(ShopDrawEquipmentComparisonTask *self)
{
    s16 diffs0[7];
    s16 diffs1[7];
    ShopDrawEquipmentComparisonPayload2C *p2c;
    ShopDrawEquipmentComparisonMember *member;
    ShopDrawEquipmentComparisonShip *ships;
    ShopDrawEquipmentComparisonShip *ship;
    s16 x;
    s16 y;
    s16 sy;

    text_style_set_depth(-27.5f + self->payload_28->field_00);

    switch (self->payload_28->page_54) {
    case 0:
        text_style_set_colour(0xff201008);
        TEXT_AT(44.0f + self->payload_28->x_04, 5.0f + self->payload_28->y_08,
                    SHOP_MEMBER_NAME(self->payload_28->member_56));
        if (SHOP_FLAG(self->payload_28->member_56) == 0) {
            DrawMemberStats(&SHOP_ROSTER->members[self->payload_28->member_56].blocks[0].stats,
                            self->payload_28->x_04 - 14.0f, 31.0f + self->payload_28->y_08);
        } else if (self->payload_24->compare_10 == 1) {
            member = &SHOP_ROSTER->members[self->payload_28->member_56];
            DrawMemberTinted(member, 0, 1,
                             self->payload_28->x_04 - 14.0f,
                             31.0f + self->payload_28->y_08);
        } else {
            member = &SHOP_ROSTER->members[self->payload_28->member_56];
            diffs0[0] = member->blocks[0].stats.values[0] - member->blocks[1].stats.values[0];
            diffs0[1] = member->blocks[0].stats.values[1] - member->blocks[1].stats.values[1];
            diffs0[2] = member->blocks[0].stats.values[2] - member->blocks[1].stats.values[2];
            diffs0[3] = member->blocks[0].stats.values[3] - member->blocks[1].stats.values[3];
            diffs0[4] = member->blocks[0].stats.values[4] - member->blocks[1].stats.values[4];
            diffs0[5] = member->blocks[0].stats.values[5] - member->blocks[1].stats.values[5];
            diffs0[6] = member->blocks[0].stats.values[6] - member->blocks[1].stats.values[6];
            DrawMemberDiffs(diffs0, self->payload_28->x_04 - 14.0f,
                            31.0f + self->payload_28->y_08);
        }
        text_style_set_colour(0xff201008);
        if (SHOP_ROSTER->members[self->payload_28->member_56].equip[0].id == -1) {
            TEXT_AT(44.0f + self->payload_2c->x_04,
                        5.0f + self->payload_2c->y_08, ((char * *)&shop_panel_texts)[0]);
        } else {
            p2c = self->payload_2c;
            TEXT_AT(44.0f + p2c->x_04, 5.0f + p2c->y_08,
                        item_data_row_or_blank(SHOP_ROSTER->members[self->payload_28->member_56].equip[0].id));
            member = &SHOP_ROSTER->members[self->payload_28->member_56];
            menu_draw_item_icon(self->payload_2c, &self->payload_2c->x_04, member->equip[0].id,
                        menu_colors_241C[member->blocks[0].stats.element], 10, 6, self->payload_2c->alpha_34);
        }
        DrawMemberStats(&SHOP_ROSTER->members[self->payload_28->member_56].equip[0],
                        self->payload_2c->x_04 - 14.0f, 31.0f + self->payload_2c->y_08);
        break;
    case 1:
        text_style_set_colour(0xff201008);
        TEXT_AT(44.0f + self->payload_28->x_04, 5.0f + self->payload_28->y_08,
                    SHOP_MEMBER_NAME(self->payload_28->member_56));
        if (SHOP_FLAG(self->payload_28->member_56) == 0) {
            if (self->payload_24->compare_10 == 1) {
                y = 31.0f + self->payload_28->y_08;
                x = self->payload_28->x_04 - 14.0f;
                member = &SHOP_ROSTER->members[self->payload_28->member_56];
                DrawMemberTinted(member, 1, 0, x, y);
            } else {
                member = &SHOP_ROSTER->members[self->payload_28->member_56];
                diffs1[0] = member->blocks[1].stats.values[0] - member->blocks[0].stats.values[0];
                diffs1[1] = member->blocks[1].stats.values[1] - member->blocks[0].stats.values[1];
                diffs1[2] = member->blocks[1].stats.values[2] - member->blocks[0].stats.values[2];
                diffs1[3] = member->blocks[1].stats.values[3] - member->blocks[0].stats.values[3];
                diffs1[4] = member->blocks[1].stats.values[4] - member->blocks[0].stats.values[4];
                diffs1[5] = member->blocks[1].stats.values[5] - member->blocks[0].stats.values[5];
                diffs1[6] = member->blocks[1].stats.values[6] - member->blocks[0].stats.values[6];
                DrawMemberDiffs(diffs1, self->payload_28->x_04 - 14.0f,
                                31.0f + self->payload_28->y_08);
            }
            menu_draw_item_icon(self->payload_2c, &self->payload_2c->x_04,
                        SHOP_ROSTER->members[self->payload_28->member_56].equip[1].id, -1, 10, 6,
                        self->payload_2c->alpha_34);
        } else {
            DrawMemberStats(&SHOP_ROSTER->members[self->payload_28->member_56].blocks[1].stats,
                            self->payload_28->x_04 - 14.0f, 31.0f + self->payload_28->y_08);
            member = &SHOP_ROSTER->members[self->payload_28->member_56];
            menu_draw_item_icon(self->payload_2c, &self->payload_2c->x_04, member->equip[0].id,
                        menu_colors_241C[member->blocks[1].stats.element], 10, 6, self->payload_2c->alpha_34);
        }
        text_style_set_colour(0xff201008);
        if (SHOP_ROSTER->members[self->payload_28->member_56].equip[1].id == -1) {
            TEXT_AT(44.0f + self->payload_2c->x_04,
                        5.0f + self->payload_2c->y_08, ((char * *)&shop_panel_texts)[0]);
        } else {
            p2c = self->payload_2c;
            TEXT_AT(44.0f + p2c->x_04, 5.0f + p2c->y_08,
                        item_data_row_or_blank(SHOP_ROSTER->members[self->payload_28->member_56].equip[1].id));
        }
        DrawMemberStats(&SHOP_ROSTER->members[self->payload_28->member_56].equip[1],
                        self->payload_2c->x_04 - 14.0f, 31.0f + self->payload_2c->y_08);
        DrawCursor(self);
        break;
    case 2:
        text_style_set_colour(0xff201008);
        TEXT_AT(38.0f + self->payload_28->x_04, 5.0f + self->payload_28->y_08,
                    SHOP_SHIP_NAME);
        if (SHOP_FLAG(self->payload_28->member_56) == 0) {
            DrawShipStats(&SHOP_ROSTER->ships[self->payload_28->member_56].blocks[0].stats, self->payload_28->x_04 - 10.0f, 31.0f + self->payload_28->y_08);
        } else {
            x = (s32)(self->payload_28->x_04 - 10.0f);
            
            ships = SHOP_ROSTER->ships;
            ship = &ships[self->payload_28->member_56];
            DrawShipTinted(ship, 0, 1, x, 31.0f + self->payload_28->y_08);
        }
        text_style_set_colour(0xff201008);
        menu_draw_item_icon(self->payload_2c, &self->payload_2c->x_04,
                    SHOP_ROSTER->ships[self->payload_28->member_56].equip[0].id, -1, 7, 6,
                    self->payload_2c->alpha_34);
        p2c = self->payload_2c;
        TEXT_AT(38.0f + p2c->x_04, 5.0f + p2c->y_08,
                    item_data_row_or_blank(SHOP_ROSTER->ships[self->payload_28->member_56].equip[0].id));
        DrawShipEquipStats(&SHOP_ROSTER->ships[self->payload_28->member_56].equip[0], self->payload_2c->x_04 - 13.0f, 31.0f + self->payload_2c->y_08);
        break;
    case 3:
        text_style_set_colour(0xff201008);
        TEXT_AT(38.0f + self->payload_28->x_04, 5.0f + self->payload_28->y_08,
                    SHOP_SHIP_NAME);
        if (SHOP_FLAG(self->payload_28->member_56) == 0) {
            x = (s32)(self->payload_28->x_04 - 10.0f);
            
            ships = SHOP_ROSTER->ships;
            ship = &ships[self->payload_28->member_56];
            DrawShipTinted(ship, 1, 0, x, 31.0f + self->payload_28->y_08);
        } else {
            DrawShipStats(&SHOP_ROSTER->ships[self->payload_28->member_56].blocks[1].stats, self->payload_28->x_04 - 10.0f, 31.0f + self->payload_28->y_08);
        }
        text_style_set_colour(0xff201008);
        menu_draw_item_icon(self->payload_2c, &self->payload_2c->x_04,
                    SHOP_ROSTER->ships[self->payload_28->member_56].equip[1].id, -1, 7, 6,
                    self->payload_2c->alpha_34);
        p2c = self->payload_2c;
        TEXT_AT(38.0f + p2c->x_04, 5.0f + p2c->y_08,
                    item_data_row_or_blank(SHOP_ROSTER->ships[self->payload_28->member_56].equip[1].id));
        sy = 31.0f + self->payload_2c->y_08;
        x = (s32)(self->payload_2c->x_04 - 10.0f);
        ships = SHOP_ROSTER->ships;
        ship = &ships[self->payload_28->member_56];
        DrawShipEquipTinted(ship, x, sy);
        DrawCursor(self);
        break;
    case 4:
        text_style_set_colour(0xff201008);
        TEXT_AT(38.0f + self->payload_28->x_04, 5.0f + self->payload_28->y_08,
                    SHOP_SHIP_NAME);
        if (SHOP_FLAG(self->payload_28->member_56) == 0) {
            DrawShipStats(&SHOP_ROSTER->ships[self->payload_28->member_56].blocks[0].stats, self->payload_28->x_04 - 10.0f, 31.0f + self->payload_28->y_08);
        } else {
            x = (s32)(self->payload_28->x_04 - 10.0f);
            
            ships = SHOP_ROSTER->ships;
            ship = &ships[self->payload_28->member_56];
            DrawShipTinted(ship, 0, 1, x, 31.0f + self->payload_28->y_08);
        }
        text_style_set_colour(0xff201008);
        menu_draw_item_icon(self->payload_2c, &self->payload_2c->x_04,
                    SHOP_ROSTER->ships[self->payload_28->member_56].equip[0].id, -1, 7, 6,
                    self->payload_2c->alpha_34);
        p2c = self->payload_2c;
        TEXT_AT(38.0f + p2c->x_04, 5.0f + p2c->y_08,
                    item_data_row_or_blank(SHOP_ROSTER->ships[self->payload_28->member_56].equip[0].id));
        DrawShipStats(&SHOP_ROSTER->ships[self->payload_28->member_56].equip[0], self->payload_2c->x_04 - 10.0f, 31.0f + self->payload_2c->y_08);
        break;
    case 5:
        text_style_set_colour(0xff201008);
        TEXT_AT(38.0f + self->payload_28->x_04, 5.0f + self->payload_28->y_08,
                    SHOP_SHIP_NAME);
        if (SHOP_FLAG(self->payload_28->member_56) == 0) {
            x = (s32)(self->payload_28->x_04 - 10.0f);
            
            ships = SHOP_ROSTER->ships;
            ship = &ships[self->payload_28->member_56];
            DrawShipTinted(ship, 1, 0, x, 31.0f + self->payload_28->y_08);
        } else {
            DrawShipStats(&SHOP_ROSTER->ships[self->payload_28->member_56].blocks[1].stats, self->payload_28->x_04 - 10.0f, 31.0f + self->payload_28->y_08);
        }
        text_style_set_colour(0xff201008);
        menu_draw_item_icon(self->payload_2c, &self->payload_2c->x_04,
                    SHOP_ROSTER->ships[self->payload_28->member_56].equip[1].id, -1, 7, 6,
                    self->payload_2c->alpha_34);
        p2c = self->payload_2c;
        TEXT_AT(38.0f + p2c->x_04, 5.0f + p2c->y_08,
                    item_data_row_or_blank(SHOP_ROSTER->ships[self->payload_28->member_56].equip[1].id));
        DrawShipStats(&SHOP_ROSTER->ships[self->payload_28->member_56].equip[1], self->payload_2c->x_04 - 10.0f, 31.0f + self->payload_2c->y_08);
        DrawCursor(self);
        break;
    }
}

/* --- 0x801AFAA4: draw a titled menu box with a mode list --- */

/*
 * Departure from the decomp: the item lists shop_mode_box_sprite_lists keep retail layout in the retail image, two {item list,
 * count} pairs of 32-bit words whose list words are retail addresses, which are guest
 * addresses (config/data_layouts.json); the decomp's `{ void *; void *; }` read them
 * as 8-byte host pointers. They are read as GuestPtr and u32 and converted with
 * HOST(). menu_sprites_draw_run is declared with its definition's parameter list, in its order
 * (entries, items, count, origin, z, scales), as porting rules asks of a host build.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008; Decision 0012.
 *
 * States 0/0xFE (unless the menu's mode is 1) refresh the box's layout (panel_record_step,
 * panel_record_update_corners), draw the item list of the box's mode (+0x54) scaled by its +0x34 and
 * the frame item shop_mode_box_title_sprite, then run the box's draw callback (mode block +0x48)
 * when it has one; state 0xFF calls panel_record_empty_stub and sets the kill flag.
 */

/* A mode's items: an item list (guest address) and its count, retail layout. */

/*
 * shop_draw_titled_mode_box: a titled menu box with a mode list.
 *
 * Game: a shop's titled box with its list of modes, at the left.
 * In: self (the box task).
 * Out: nothing.
 * Side effects: steps the panel record and draws the box, its title and the mode list; state
 *   0xFF sets the kill flag.
 *   With --widescreen it is drawn at the wide frame's left side: the titled mode box at the
 *   left (skies_widescreen_pin; port only, off by default).
 * Confirmed: read from the code and the decompiled source; the
 *   left pin from the 2026-11-15 trace of the s35 replay's ship parts shop
 *   (docs/widescreen.md, "Edge pinning: who draws what"); not yet seen pinned in a
 *   capture.
 */
void shop_draw_titled_mode_box(ShopDrawTitledModeBoxTask *self) {
    const int skies_pin = skies_widescreen_pin(SKIES_PIN_LEFT); /* skies: --widescreen edge pin */
    void (*callback)(ShopDrawTitledModeBoxTask *);
    f32 saved;

    switch (self->state19) {
    case 0:
    case 0xfe:
        if (self->payload24->mode == 1) {
            break;
        }

        panel_record_step(self->payload28);
        panel_record_update_corners(self->payload28);

        ((s32 (*)(void *, const void *, s32, f32 *, f32, f32, f32))menu_sprites_draw_run)(
            ((char *)&menu_resource_root) + 8,
            HOST(shop_mode_box_sprite_lists[self->payload28->field_54].field_00),
            (s32)shop_mode_box_sprite_lists[self->payload28->field_54].field_04,
            &self->payload28->field_24,
            self->payload28->field_00,
            self->payload28->field_34,
            1.0f);

        ((s32 (*)(void *, const void *, s32, f32 *, f32, f32, f32))menu_sprites_draw_run)(
            ((char *)&menu_resource_root) + 8,
            shop_mode_box_title_sprite,
            1,
            &self->payload28->field_2c,
            self->payload28->field_00,
            1.0f,
            1.0f);

        callback = self->payload24->callback;
        if (callback != 0) {
            saved = text_style_get_depth();
            text_colour_stack_push();
            callback(self);
            text_colour_stack_pop(1);
            text_style_set_depth(saved);
        }
        break;
    case 0xff:
        ((void (*)(void))panel_record_empty_stub)();
        self->flags18 |= 0x40;
        break;
    }
    skies_widescreen_pin(skies_pin);
}

/* --- 0x801AFBE8: create a titled stat box --- */

/*
 * shop_titled_mode_box_create: create a titled stat box.
 *
 * Game: opens the box that shows a ship part's or ship item's numbers (shop_draw_ship_part_stats,
 *   or shop_draw_ship_item_stats when flag is set).
 * In: owner, index (the position row of shop_mode_box_positions), flag, value (the fade).
 * Out: the new task.
 * Side effects: creates a task after the parent with shop_draw_titled_mode_box as its function,
 *   allocates its records (0x58 and 0x6C bytes) and seeds the panel's position, target and depth.
 * Confirmed: read from the code and the decompiled source; not traced
 *   in a run
 */
ShopTitledModeBoxCreateRecord *shop_titled_mode_box_create(void *owner, int index_wide, int flag_wide, f32 value) { u16 index = (u16)index_wide; u16 flag = (u16)flag_wide; /* skies: narrowed on entry, as on PowerPC */
    ShopTitledModeBoxCreateRecord *self;

    self = task_create_after_parent(owner, shop_draw_titled_mode_box);
    self->payload24 = arena_allocate_counted_flagged_list0(1, 0x58);
    self->payload28 = arena_allocate_counted_flagged_list0(1, 0x6c);
    self->payload28->field_38 = 1.0f;
    self->field_2c = 0;
    self->payload28->field_56 = index;
    self->payload28->field_54 = flag;
    self->payload28->field_40 = 0;
    self->payload28->field_34 = value;
    self->payload24->mode = 0;
    self->payload28->field_04 = -348.0f;
    self->payload28->field_0c = -348.0f;
    self->payload28->field_08 = shop_mode_box_positions[index].x;
    self->payload28->field_10 = shop_mode_box_positions[index].x;
    self->payload28->field_00 = shop_mode_box_positions[index].y;
    self->payload28->field_52 = 1;
    if (flag != 0) {
        self->payload24->callback_48 = shop_draw_ship_item_stats;
    } else {
        self->payload24->callback_48 = shop_draw_ship_part_stats;
    }
    panel_record_reset_to_lower(self->payload28);

    return self;
}

/* --- 0x801AFD34: draw a ship item's name and stats in a selection panel --- */

#define SHOP_DRAW_SHIP_ITEM_STATS_PAYLOAD28(task) ((ShopDrawShipItemStatsPayload28 *)(task)->slots[1])

/*
 * Departure from the decomp: the panel is a task with the host header (task.h), and the draw
 * callback gets the task itself (src/game/menus/fn_801AFAA4.c, `callback(self)`). Its
 * window record is slot 1 (retail +0x28, host +0x30), where shop_draw_titled_mode_box reads it as
 * payload28. The decomp declared `u8 pad[0x28]; Payload28 *`, which on the host is
 * slot 0 (+0x28), the panel's 0x58-byte mode block: the position, alpha and member
 * index were read from it.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008; Decision 0012.
 *
 * Takes the item id from the ship's item slots (game_progress + 0x158A, indexed by the
 * record's +0x56), draws its icon (menu_draw_item_icon), and its name (item_data_row_or_blank) or the
 * empty-slot text shop_panel_texts[0], then four of its stats (shop_fill_ship_part_stats: values 1, 2, 4,
 * 7) at the columns of ship_item_stat_offsets[1].
 *
 * The callees are declared with their definitions' parameter lists; the x column the
 * decomp passed through an s16 prototype is narrowed to s16 at the call, as the
 * PowerPC caller did (Port rule: preserve retail ABI and data assumptions;
 * Decision 0013).
 */

/* The panel's window record (arena_allocate_counted_flagged_list0(1, 0x6C)); scalars only. */

/* The window record: task slot 1 (retail +0x28, host +0x30; task.h). */

void shop_draw_ship_item_stats(SkiesTask *self) {
    ShopDrawShipItemStatsStats stats;
    ShopDrawShipItemStatsPayload28 *payload;
    s16 id = ((s16 *)(((u8 *)&game_progress) + 0x158A))[SHOP_DRAW_SHIP_ITEM_STATS_PAYLOAD28(self)->member_56];
    s16 x;
    s32 y;

    text_style_set_colour(0xff201008);
    text_style_set_depth(-27.5f + SHOP_DRAW_SHIP_ITEM_STATS_PAYLOAD28(self)->field_00);
    shop_fill_ship_part_stats(&stats, id);
    menu_draw_item_icon(SHOP_DRAW_SHIP_ITEM_STATS_PAYLOAD28(self), &SHOP_DRAW_SHIP_ITEM_STATS_PAYLOAD28(self)->x_24, id, -1, 0x14, 6, SHOP_DRAW_SHIP_ITEM_STATS_PAYLOAD28(self)->alpha_34);
    if (id != -1) {
        payload = SHOP_DRAW_SHIP_ITEM_STATS_PAYLOAD28(self);
        text_queue_at_position((s32)(50.0f + payload->x_24), (s32)(5.0f + payload->y_28), item_data_row_or_blank(id));
        y = (s32)(31.0f + SHOP_DRAW_SHIP_ITEM_STATS_PAYLOAD28(self)->y_28);
        x = (s32)(SHOP_DRAW_SHIP_ITEM_STATS_PAYLOAD28(self)->x_24 - 2.0f);
        text_queue_number((s16)(x + ship_item_stat_offsets[1][0]), y, stats.values[1], 0xc004);
        text_queue_number((s16)(x + ship_item_stat_offsets[1][1]), y, stats.values[2], 0xc004);
        text_queue_number((s16)(x + ship_item_stat_offsets[1][2]), y, stats.values[4], 0xc004);
        text_queue_number((s16)(x + ship_item_stat_offsets[1][3]), y, stats.values[7], 0xc004);
    } else {
        text_queue_at_position((s32)(50.0f + SHOP_DRAW_SHIP_ITEM_STATS_PAYLOAD28(self)->x_24), (s32)(5.0f + SHOP_DRAW_SHIP_ITEM_STATS_PAYLOAD28(self)->y_28),
                    shop_panel_texts[0]);
        y = (s32)(31.0f + SHOP_DRAW_SHIP_ITEM_STATS_PAYLOAD28(self)->y_28);
        x = (s32)(SHOP_DRAW_SHIP_ITEM_STATS_PAYLOAD28(self)->x_24 - 2.0f);
        text_queue_number((s16)(x + ship_item_stat_offsets[1][0]), y, stats.values[1], 0xc004);
        text_queue_number((s16)(x + ship_item_stat_offsets[1][1]), y, stats.values[2], 0xc004);
        text_queue_number((s16)(x + ship_item_stat_offsets[1][2]), y, stats.values[4], 0xc004);
        text_queue_number((s16)(x + ship_item_stat_offsets[1][3]), y, stats.values[7], 0xc004);
    }
}

/* --- 0x801B0014: draw a ship part's name and stats in a selection panel --- */

#define SHOP_DRAW_SHIP_PART_STATS_PAYLOAD28(task) ((ShopDrawShipItemStatsPayload28 *)(task)->slots[1])

/*
 * Departure from the decomp: the panel is a task with the host header (task.h), and the draw
 * callback gets the task itself (src/game/menus/fn_801AFAA4.c, `callback(self)`). Its
 * window record is slot 1 (retail +0x28, host +0x30), where shop_draw_titled_mode_box reads it as
 * payload28. The decomp declared `u8 pad[0x28]; Payload28 *`, which on the host is
 * slot 0 (+0x28), the panel's 0x58-byte mode block: the position, alpha and member
 * index were read from it.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008; Decision 0012.
 *
 * Takes the part id from the ship's part slots (game_progress + 0x1580, indexed by the
 * record's +0x56), draws its icon (menu_draw_item_icon), and its name (item_data_row_or_blank) or the
 * empty-slot text shop_panel_texts[0], then four of its stats (shop_fill_ship_part_stats: values 0, 3, 5,
 * 6) at the columns of ship_part_stat_offsets[1].
 *
 * The callees are declared with their definitions' parameter lists; the x column the
 * decomp passed through an s16 prototype is narrowed to s16 at the call, as the
 * PowerPC caller did (Port rule: preserve retail ABI and data assumptions;
 * Decision 0013).
 */

/* The panel's window record (arena_allocate_counted_flagged_list0(1, 0x6C)); scalars only. */

/* The window record: task slot 1 (retail +0x28, host +0x30; task.h). */

void shop_draw_ship_part_stats(SkiesTask *self) {
    ShopDrawShipItemStatsStats stats;
    ShopDrawShipItemStatsPayload28 *payload;
    s16 id = ((s16 *)(((u8 *)&game_progress) + 0x1580))[SHOP_DRAW_SHIP_PART_STATS_PAYLOAD28(self)->member_56];
    s16 x;
    s32 y;

    text_style_set_colour(0xff201008);
    text_style_set_depth(-27.5f + SHOP_DRAW_SHIP_PART_STATS_PAYLOAD28(self)->field_00);
    shop_fill_ship_part_stats(&stats, id);
    menu_draw_item_icon(SHOP_DRAW_SHIP_PART_STATS_PAYLOAD28(self), &SHOP_DRAW_SHIP_PART_STATS_PAYLOAD28(self)->x_24, id, -1, 0x14, 6, SHOP_DRAW_SHIP_PART_STATS_PAYLOAD28(self)->alpha_34);
    if (id != -1) {
        payload = SHOP_DRAW_SHIP_PART_STATS_PAYLOAD28(self);
        text_queue_at_position((s32)(50.0f + payload->x_24), (s32)(5.0f + payload->y_28), item_data_row_or_blank(id));
        y = (s32)(31.0f + SHOP_DRAW_SHIP_PART_STATS_PAYLOAD28(self)->y_28);
        x = (s32)(SHOP_DRAW_SHIP_PART_STATS_PAYLOAD28(self)->x_24 - 2.0f);
        text_queue_number((s16)(x + ship_part_stat_offsets[1][0]), y, stats.values[0], 0xc004);
        text_queue_number((s16)(x + ship_part_stat_offsets[1][1]), y, stats.values[3], 0xc004);
        text_queue_number((s16)(x + ship_part_stat_offsets[1][2]), y, stats.values[5], 0xc004);
        text_queue_number((s16)(x + ship_part_stat_offsets[1][3]), y, stats.values[6], 0xc001);
    } else {
        text_queue_at_position((s32)(50.0f + SHOP_DRAW_SHIP_PART_STATS_PAYLOAD28(self)->x_24), (s32)(5.0f + SHOP_DRAW_SHIP_PART_STATS_PAYLOAD28(self)->y_28),
                    shop_panel_texts[0]);
        y = (s32)(31.0f + SHOP_DRAW_SHIP_PART_STATS_PAYLOAD28(self)->y_28);
        x = (s32)(SHOP_DRAW_SHIP_PART_STATS_PAYLOAD28(self)->x_24 - 2.0f);
        text_queue_number((s16)(x + ship_part_stat_offsets[1][0]), y, stats.values[0], 0xc004);
        text_queue_number((s16)(x + ship_part_stat_offsets[1][1]), y, stats.values[3], 0xc004);
        text_queue_number((s16)(x + ship_part_stat_offsets[1][2]), y, stats.values[5], 0xc004);
        text_queue_number((s16)(x + ship_part_stat_offsets[1][3]), y, stats.values[6], 0xc001);
    }
}

/* --- 0x801B02F4: draw a selection panel --- */

/*
 * Departure from the decomp: the item
 * list table at shop_panel_constants + 0xE7C (the tail of lbl_802B7888) keeps retail layout in
 * the retail image, {item list, count} pairs of 32-bit words whose list words are
 * retail addresses, which are guest addresses (config/data_layouts.json); the decomp's
 * `ShopDrawTitledModeBoxTableEntry { void *; void *; }` read them as 8-byte host pointers at a
 * 16-byte stride. They are read as GuestPtr and u32 and converted with HOST().
 * menu_sprites_draw_run is declared with its definition's parameter list, in its order (entries,
 * items, count, origin, z, scales), as porting rules asks of a host build.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008; Decision 0012.
 *
 * States 0/0xFE (unless the menu's mode is 1) refresh the panel's layout (panel_record_step,
 * panel_record_update_corners), draw the selection's entry (pool +0xDE4, menu_sprites_draw_placed_list), the
 * selection's item list (pool +0xE7C) and the frame item (pool +0xD94), then run
 * the menu's callback with the text state saved; state 0xFF calls panel_record_empty_stub and sets
 * the kill flag.
 */

/* An item list (guest address) and its count, retail layout. */

/*
 * shop_draw_selection_panel: a selection panel.
 *
 * Game: the ship part shop's selection panel at the left: its box and the part's name and
 *   stats.
 * In: self (the panel task).
 * Out: nothing.
 * Side effects: steps the panel record and draws the box and its rows; state 0xFF sets the
 *   kill flag.
 *   With --widescreen it is drawn at the wide frame's left side: the ship part selection
 *   panel at the left (skies_widescreen_pin; port only, off by default).
 * Confirmed: read from the code and the decompiled source; the
 *   left pin from the 2026-11-15 trace of the s35 replay's ship parts shop
 *   (docs/widescreen.md, "Edge pinning: who draws what"); not yet seen pinned in a
 *   capture.
 */
void shop_draw_selection_panel(ShopDrawSelectionPanelTask *self) {
    const int skies_pin = skies_widescreen_pin(SKIES_PIN_LEFT); /* skies: --widescreen edge pin */
    void (*callback)(ShopDrawSelectionPanelTask *);
    f32 saved;
    char *resources = shop_panel_constants;
    ShopDrawTitledModeBoxTableEntry *entries;
    ShopDrawSelectionPanelPayload24 *menu;
    ShopDrawTitledModeBoxPayload28 *panel;

    switch (self->state19) {
    case 0:
    case 0xfe:
        if (self->payload24->mode == 1) {
            break;
        }

        panel_record_step(self->payload28);
        panel_record_update_corners(self->payload28);

        menu_sprites_draw_placed_list(((char *)&menu_resource_root) + 8, resources + 0xDE4, 1,
            self->payload28->field_00, self->payload28->field_34, 1.0f,
            &self->payload28->field_24, self->payload24->selection);

        entries = (ShopDrawTitledModeBoxTableEntry *)(resources + 0xE7C);
        menu = self->payload24;
        panel = self->payload28;
        ((s32 (*)(void *, const void *, s32, f32 *, f32, f32, f32))menu_sprites_draw_run)(
            ((char *)&menu_resource_root) + 8,
            HOST(entries[menu->selection].field_00),
            (s32)entries[menu->selection].field_04,
            &panel->field_24,
            panel->field_00,
            panel->field_34,
            1.0f);

        ((s32 (*)(void *, const void *, s32, f32 *, f32, f32, f32))menu_sprites_draw_run)(
            ((char *)&menu_resource_root) + 8,
            resources + 0xD94,
            1,
            &self->payload28->field_2c,
            self->payload28->field_00,
            1.0f,
            1.0f);

        callback = self->payload24->callback;
        if (callback != 0) {
            saved = text_style_get_depth();
            text_colour_stack_push();
            callback(self);
            text_colour_stack_pop(1);
            text_style_set_depth(saved);
        }
        break;
    case 0xff:
        panel_record_empty_stub(self);
        self->flags18 |= 0x40;
        break;
    }
    skies_widescreen_pin(skies_pin);
}

/* --- 0x801B0470: create the selection panel --- */

/*
 * shop_selection_panel_create: create the selection panel.
 *
 * Game: opens the shop's selection panel with its caption (shop_draw_panel_caption).
 * In: owner (the parent task).
 * Out: the new task.
 * Side effects: creates a task after the parent with shop_draw_selection_panel as its function,
 *   allocates its records (0x58 and 0x6C bytes) and seeds the panel's position, target and depth.
 * Confirmed: read from the code and the decompiled source; not traced
 *   in a run
 */
ShopSelectionPanelCreateTask *shop_selection_panel_create(void *owner) {
    ShopSelectionPanelCreateTask *task;

    task = task_create_after_parent(owner, shop_draw_selection_panel);
    task->payload24 = arena_allocate_counted_flagged_list0(1, 0x58);
    task->payload28 = arena_allocate_counted_flagged_list0(1, 0x6c);
    task->payload28->field_38 = 1.0f;
    task->payload28->field_34 = 1.0f;
    task->payload28->field_54 = 4;
    task->payload24->field_06 = 6;
    task->field_2c = 0;
    task->payload24->field_48 = shop_draw_panel_caption;
    task->payload28->field_40 = 0;
    task->payload24->field_00 = 0;
    task->payload28->field_04 = -348.0f;
    task->payload28->field_0c = -348.0f;
    task->payload28->field_08 = 356.0f;
    task->payload28->field_10 = 356.0f;
    task->payload28->field_00 = -4150.0f;
    task->payload28->field_52 = 1;
    task->payload28->field_4c = selection_panel_record.field_18;
    panel_record_reset_to_lower(task->payload28);

    return task;
}

/* --- 0x801B057C: create a party member's status panel --- */

/*
 * Departure from the decomp: the
 * shop screen state (slot 0 of the screen task shop_screen_create_task creates, 0x2C0 bytes) keeps
 * its retail layout (shop_state.h), with the party slots at +0x38 at a 0x24 stride, as
 * shop_copy_party_member writes them and shop_buy_and_equip_menu, shop_draw_member_level_hp_mp and shop_equipped_count read them. The
 * decomp's slot began with a `void *` name, which made it 0x28 host bytes, read the
 * name as 8 bytes and the member index at host +8. The slot's first word is the guest
 * address of the member's record in game_progress, its name first (guest.h), read
 * through HOST(); the panel keeps the name as a host pointer for shop_draw_member_level_hp_mp.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008; Decision 0012.
 *
 * Creates a panel task under `owner` drawn by shop_draw_selection_panel with the member text callback
 * shop_draw_member_level_hp_mp, gives it a 0x58-byte menu block and a 0x6C-byte panel block, sets the
 * panel's scale, placement (shop_mode_box_positions[kind]), kind, member, portrait (the slot's
 * member index) and name, resets its animation (panel_record_reset_to_lower) and returns it.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

ShopCreateMemberStatusPanelTask *shop_create_member_status_panel(void *owner, int kind_wide, int member_wide) { u16 kind = (u16)kind_wide; u16 member = (u16)member_wide; /* skies: narrowed on entry, as on PowerPC */
    ShopCreateMemberStatusPanelTask *task;

    task = task_create_after_parent(owner, shop_draw_selection_panel);
    task->payload24 = arena_allocate_counted_flagged_list0(1, 0x58);
    task->payload28 = arena_allocate_counted_flagged_list0(1, 0x6c);
    task->payload28->field_38 = 1.0f;
    task->payload28->field_34 = 1.0f;
    task->payload28->member_56 = member;
    task->payload28->kind_54 = kind;
    task->payload24->field_06 = SHOP_STATE(shop_screen_task)->party_38[member].member_04;
    task->payload24->draw_48 = shop_draw_member_level_hp_mp;
    task->payload28->field_40 = 0;
    task->payload24->field_00 = 0;
    task->payload28->field_04 = -348.0f;
    task->payload28->field_0c = -348.0f;
    task->payload28->field_08 = shop_mode_box_positions[kind].x;
    task->payload28->field_10 = shop_mode_box_positions[kind].x;
    task->payload28->field_00 = shop_mode_box_positions[kind].y;
    task->payload28->field_52 = 1;
    task->payload28->name_4c = HOST(SHOP_STATE(shop_screen_task)->party_38[member].source_00);
    panel_record_reset_to_lower(task->payload28);
    return task;
}

/* --- 0x801B06CC: create a party member's status panel with a given alpha --- */

/*
 * Departure from the decomp: the shop screen state (slot 0 of the screen task shop_screen_create_task creates,
 * 0x2C0 bytes) keeps its retail layout (shop_state.h), with the party slots at +0x38 at
 * a 0x24 stride, as shop_copy_party_member writes them and shop_buy_and_equip_menu, shop_draw_member_level_hp_mp and
 * shop_equipped_count read them. The decomp's slot began with a `void *` name, which made it
 * 0x28 host bytes, read the name as 8 bytes and the member index at host +8. The slot's
 * first word is the guest address of the member's record in game_progress, its name
 * first (guest.h), read through HOST(); the panel keeps the name as a host pointer for
 * shop_draw_member_level_hp_mp. The new task's retail +0x2C is its slot 2 (task.h), cleared as a whole
 * host slot where the decomp's `s32` cleared half of it.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008; Decision 0012.
 *
 * As shop_create_member_status_panel, but the panel's alpha (+0x34) is `value` and the task's slot 2 is
 * cleared: creates a panel task under `owner` drawn by shop_draw_selection_panel with the member text
 * callback shop_draw_member_level_hp_mp, sets the panel's placement (shop_mode_box_positions[kind]), kind, member,
 * portrait (the slot's member index) and name, resets its animation (panel_record_reset_to_lower) and
 * returns it.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

ShopCreateMemberStatusPanelAlphaTask *shop_create_member_status_panel_alpha(void *owner, int kind_wide, int member_wide, f32 value) { u16 kind = (u16)kind_wide; u16 member = (u16)member_wide; /* skies: narrowed on entry, as on PowerPC */
    ShopCreateMemberStatusPanelAlphaTask *task;

    task = task_create_after_parent(owner, shop_draw_selection_panel);
    task->payload24 = arena_allocate_counted_flagged_list0(1, 0x58);
    task->payload28 = arena_allocate_counted_flagged_list0(1, 0x6c);
    task->payload28->field_38 = 1.0f;
    task->field_2c = 0;
    task->payload28->member_56 = member;
    task->payload28->kind_54 = kind;
    task->payload24->field_06 = SHOP_STATE(shop_screen_task)->party_38[member].member_04;
    task->payload24->draw_48 = shop_draw_member_level_hp_mp;
    task->payload28->field_40 = 0;
    task->payload28->field_34 = value;
    task->payload24->field_00 = 0;
    task->payload28->field_04 = -348.0f;
    task->payload28->field_0c = -348.0f;
    task->payload28->field_08 = shop_mode_box_positions[kind].x;
    task->payload28->field_10 = shop_mode_box_positions[kind].x;
    task->payload28->field_00 = shop_mode_box_positions[kind].y;
    task->payload28->field_52 = 1;
    task->payload28->name_4c = HOST(SHOP_STATE(shop_screen_task)->party_38[member].source_00);
    panel_record_reset_to_lower(task->payload28);
    return task;
}

/* --- 0x801B0838: draw a party member's level, HP and MP in a selection panel --- */

#define SHOP_DRAW_MEMBER_LEVEL_HP_MP_PAYLOAD28(task) ((ShopDrawMemberLevelHpMpPayload28 *)(task)->slots[1])

/*
 * Departure from the decomp: the panel is a task with the host header (task.h), and the draw
 * callback gets the task itself (src/game/menus/fn_801B02F4.c, `callback(self)`). Its
 * window record is slot 1 (retail +0x28, host +0x30), where shop_draw_selection_panel reads it as
 * payload28 and the creators shop_create_member_status_panel and shop_create_member_status_panel_alpha store it. The decomp declared
 * `u8 pad[0x28]; Payload28 *`, which on the host is slot 0 (+0x28), the panel's 0x58-byte
 * mode block: the position, name, kind and member index were read from it.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008; Decision 0012.
 *
 * Draws the member's name (record +0x4C) and the three labels, then, unless the panel's
 * kind (+0x54) is 4, the member's level, HP, MP, max HP and max MP from the shop state's
 * party slots (shop_screen_task slot 0, +0x3C at the retail 0x24 stride).
 *
 * The window record is the creators' view of it (shop_create_member_status_panel, shop_create_member_status_panel_alpha): the name is
 * a host pointer, so the fields after it sit where their compiled view puts them.
 */

/* The panel's window record (arena_allocate_counted_flagged_list0(1, 0x6C)), as its creators declare it. */

/* A party slot of the shop state (retail layout, 0x24 bytes; the name word at +0x00). */

/* The shop screen task: its state is slot 0 (host +0x28; task.h). */

/* The window record: task slot 1 (retail +0x28, host +0x30; task.h). */

/*
 * Game: a party member's box in the shop: the name, level, HP and MP.
 * In: the panel task (its window record in slot 1, the shop's state in slot 0).
 * Out: nothing. Side effects: draws text in colour 0xFF201008.
 * Confirmed: the hideout shop in us, fr, de and es runs; French's label place read from the
 *   European executable (0x801B1F74).
 */
void shop_draw_member_level_hp_mp(SkiesTask *self) {
    text_style_set_colour(0xff201008);
    text_queue_at_position((s32)(86.0f + SHOP_DRAW_MEMBER_LEVEL_HP_MP_PAYLOAD28(self)->x_24), (s32)(6.0f + SHOP_DRAW_MEMBER_LEVEL_HP_MP_PAYLOAD28(self)->y_28),
                SHOP_DRAW_MEMBER_LEVEL_HP_MP_PAYLOAD28(self)->name_4c);
    /* skies: language: the European executable (0x801B1F74) makes room for French's
     * three-letter "Niv" (decision 0049). */
    text_queue_at_position((s32)((skies_language_script_value() == SKIES_SCRIPT_FRENCH ? 212.0f : 224.0f) + SHOP_DRAW_MEMBER_LEVEL_HP_MP_PAYLOAD28(self)->x_24),
                (s32)(6.0f + SHOP_DRAW_MEMBER_LEVEL_HP_MP_PAYLOAD28(self)->y_28), member_panel_level_text);
    text_queue_at_position((s32)(86.0f + SHOP_DRAW_MEMBER_LEVEL_HP_MP_PAYLOAD28(self)->x_24), (s32)(30.0f + SHOP_DRAW_MEMBER_LEVEL_HP_MP_PAYLOAD28(self)->y_28),
                member_panel_hp_text);
    text_queue_at_position((s32)(224.0f + SHOP_DRAW_MEMBER_LEVEL_HP_MP_PAYLOAD28(self)->x_24), (s32)(30.0f + SHOP_DRAW_MEMBER_LEVEL_HP_MP_PAYLOAD28(self)->y_28),
                skies_language_string(member_panel_mp_text)); /* skies: language */
    if (SHOP_DRAW_MEMBER_LEVEL_HP_MP_PAYLOAD28(self)->kind_54 != 4) {
        text_queue_number((s32)(248.0f + SHOP_DRAW_MEMBER_LEVEL_HP_MP_PAYLOAD28(self)->x_24), (s32)(6.0f + SHOP_DRAW_MEMBER_LEVEL_HP_MP_PAYLOAD28(self)->y_28),
                    SHOP_STATE(shop_screen_task)->party_38[SHOP_DRAW_MEMBER_LEVEL_HP_MP_PAYLOAD28(self)->member_56].level_05, 0xc002);
        text_queue_number((s32)(248.0f + SHOP_DRAW_MEMBER_LEVEL_HP_MP_PAYLOAD28(self)->x_24), (s32)(30.0f + SHOP_DRAW_MEMBER_LEVEL_HP_MP_PAYLOAD28(self)->y_28),
                    SHOP_STATE(shop_screen_task)->party_38[SHOP_DRAW_MEMBER_LEVEL_HP_MP_PAYLOAD28(self)->member_56].mp_06, 0xc002);
        text_queue_number((s32)(284.0f + SHOP_DRAW_MEMBER_LEVEL_HP_MP_PAYLOAD28(self)->x_24), (s32)(30.0f + SHOP_DRAW_MEMBER_LEVEL_HP_MP_PAYLOAD28(self)->y_28),
                    SHOP_STATE(shop_screen_task)->party_38[SHOP_DRAW_MEMBER_LEVEL_HP_MP_PAYLOAD28(self)->member_56].mp_max_07, 0xc002);
        text_queue_number((s32)(110.0f + SHOP_DRAW_MEMBER_LEVEL_HP_MP_PAYLOAD28(self)->x_24), (s32)(30.0f + SHOP_DRAW_MEMBER_LEVEL_HP_MP_PAYLOAD28(self)->y_28),
                    SHOP_STATE(shop_screen_task)->party_38[SHOP_DRAW_MEMBER_LEVEL_HP_MP_PAYLOAD28(self)->member_56].hp_10, 0xc004);
        text_queue_number((s32)(170.0f + SHOP_DRAW_MEMBER_LEVEL_HP_MP_PAYLOAD28(self)->x_24), (s32)(30.0f + SHOP_DRAW_MEMBER_LEVEL_HP_MP_PAYLOAD28(self)->y_28),
                    SHOP_STATE(shop_screen_task)->party_38[SHOP_DRAW_MEMBER_LEVEL_HP_MP_PAYLOAD28(self)->member_56].hp_max_12, 0xc004);
    }
}

/* --- 0x801B0B2C: draw a selection panel's caption --- */

/*
 * Departure from the decomp: the panel
 * is a task with the host header (task.h), and the draw callback gets the task itself
 * (src/game/menus/fn_801B02F4.c, `callback(self)`; shop_selection_panel_create installs it). Its window
 * record is slot 1 (retail +0x28, host +0x30), where shop_draw_selection_panel reads it as payload28
 * and shop_selection_panel_create stores it. The decomp declared `u8 pad[0x28]; Payload *`, which on
 * the host is slot 0 (+0x28), the panel's 0x58-byte mode block: the position and the
 * text pointer were read from it.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008; Decision 0012.
 *
 * Draws the record's text (+0x4C, which shop_selection_panel_create sets from selection_panel_record) at the
 * record's position plus (lbl_8034B96C, lbl_8034B8B0).
 *
 * The window record is its creator's view of it (shop_selection_panel_create): the text is a host
 * pointer.
 */

void shop_draw_panel_caption(SkiesTask *self) {
    ShopDrawPanelCaptionPayload *payload;

    text_style_set_colour(0xff201008);
    payload = self->slots[1]; /* skies: slot 1, host +0x30 (task.h) */
    text_queue_at_position(
        (s32)(104.0f + payload->field_24),
        (s32)(17.0f + payload->field_28),
        payload->field_4c);
}

/* --- 0x801B0B9C: draw the option-list panel --- */

#define menu_items_0FDC ((const MenuItem *)(shop_panel_constants + 0xFDC))

#define menu_lists_1108 ((const MenuPoolList *)(shop_panel_constants + 0x1108))

#define menu_items_1138 ((const MenuItem *)(shop_panel_constants + 0x1138))

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Departure from the decomp: the decomp unit includes a header generated from the retail image (generated/menu_rodata.h) for
 * its share of the menu pool shop_panel_constants; the port has no such header, so the unit
 * was a trap. Here the pool is read in the retail image at the unit's own offsets: the
 * option lists at +0x1108 hold guest addresses (HOST()), the header and closing items
 * (+0xFDC, +0x1138) and the items the lists name are swapped as their declared types.
 * panel_record_empty_stub is declared as defined, taking nothing.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008; Decision 0012.
 */

/* 0x14-byte positioned menu item (menu_sprites_draw_run / menu_sprites_draw_placed_list records). */

/* The menu pool shop_panel_constants in the retail image (the decomp's generated
 * menu_rodata.h copies it): the header items (+0xFDC, three, two drawn), the six
 * option lists (+0x1108, {guest address, count} words, naming the item layouts at
 * +0x1018 .. +0x1108) and the closing item (+0x1138); the item layouts are swapped as
 * MenuItem declares them, halfwords and words. */

/* The decomp's task view lands on the host slots (task.h): slot k at host +0x28 + 8k. */

static inline f32 entry_row(ShopDrawOptionListPanelTask *self, ShopDrawOptionListPanelPayload28 *payload, u32 index) {
    if (index == self->payload_30->field_18) {
        return payload->field_34;
    }
    return payload->field_34 - 0.5f;
}

/* Option list panel: draws the header items, then each of the six option lists
 * whose bit is set in moon_stones_owned_mask's mask (unselected rows at field_34 - 0.5).
 * No visible list draws a notice text; two or more place the row cursor. */
void shop_draw_option_list_panel(ShopDrawOptionListPanelTask *self) {
    f32 saved;
    const MenuPoolList *entry;
    u32 index;
    u32 count;
    s32 mask;

    switch (self->state_19) {
    case 0:
    case 0xfe:
        if (self->payload_24->mode == 1) {
            break;
        }
        panel_record_step(self->payload_28);
        panel_record_update_corners(self->payload_28);
        saved = text_style_get_depth();
        text_colour_stack_push();
        text_style_set_colour(0xff201008);
        ((s32 (*)(void *, const MenuItem *, s32, f32 *, f32, f32, f32))menu_sprites_draw_run)(((char *)&menu_resource_root) + 8, menu_items_0FDC, 2, &self->payload_28->field_24,
                    self->payload_28->field_00, self->payload_28->field_34, 1.0f);

        mask = moon_stones_owned_mask();
        entry = menu_lists_1108;
        index = count = 0;
        /* retail 801B0C58: addi r28,r31,0x1108; slwi r0,r26,3; add r28,r28,r0 */
        entry += index;
        do {
            if (mask & (1 << index)) {
                ((s32 (*)(void *, const MenuItem *, s32, f32 *, f32, f32, f32))menu_sprites_draw_run)(((char *)&menu_resource_root) + 8, HOST(entry->items), entry->count,
                            &self->payload_28->field_24, self->payload_28->field_00,
                            entry_row(self, self->payload_28, index),
                            self->payload_28->field_38);
                count++;
            }
            entry++;
        } while (++index < 6);

        if (count == 0) {
            text_queue_at_position((s32)(24.0f + (8.0f + self->payload_28->field_24)),
                        (s32)(17.0f + self->payload_28->field_28),
                        shop_panel_texts[8]);
        } else if (count >= 2) {
            self->payload_38->field_08 = 3;
            self->payload_38->field_00 =
                self->payload_28->field_24 + (f32)(self->payload_30->field_18 * 0x30);
            self->payload_38->field_04 = self->payload_28->field_28;
            menu_panel_draw_anchor_marker(self);
        }

        ((s32 (*)(void *, const MenuItem *, s32, f32 *, f32, f32, f32))menu_sprites_draw_run)(((char *)&menu_resource_root) + 8, menu_items_1138, 1, &self->payload_28->field_2c,
                    self->payload_28->field_00, 1.0f, 1.0f);
        text_colour_stack_pop(1);
        text_style_set_depth(saved);
        break;
    case 0xff:
        ((void (*)(void))panel_record_empty_stub)();
        self->flags_18 |= 0x40;
        break;
    }
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x801B0DF8: create the option list panel --- */

/*
 * shop_option_list_panel_create: create the option list panel.
 *
 * Game: opens the shop's list of options.
 * In: parent.
 * Out: the new task.
 * Side effects: creates a task after the parent with shop_draw_option_list_panel as its function,
 *   allocates its records (0x58, 0x6C, 0x20 and 0x18 bytes) and seeds the panel's position,
 *   target and depth.
 * Confirmed: read from the code and the decompiled source; not traced
 *   in a run
 */
ShopOptionListPanelCreateTask *shop_option_list_panel_create(ShopOptionListPanelCreateTask *parent) {
    ShopOptionListPanelCreateTask *task;

    task = task_create_after_parent(parent, shop_draw_option_list_panel);
    task->payload24 = arena_allocate_counted_flagged_list0(1, 0x58);
    task->payload28 = arena_allocate_counted_flagged_list0(1, 0x6c);
    task->payload30 = arena_allocate_counted_flagged_list0(1, 0x20);
    task->payload38 = arena_allocate_counted_flagged_list0(1, 0x18);
    task->field_2c = 0;
    task->payload38->field_08 = 3;
    task->payload38->field_0a = 0;
    task->payload28->field_38 = 1.0f;
    task->payload28->field_34 = 1.0f;
    task->payload28->field_38 = 1.0f;
    task->payload28->field_34 = 1.0f;
    task->payload28->field_00 = -4300.0f;
    task->payload28->field_40 = 0;
    task->payload28->field_54 = 0;
    task->payload28->field_52 = 0;
    task->payload24->mode = 0;
    task->payload28->field_04 = -348.0f;
    task->payload28->field_0c = -348.0f;
    task->payload28->field_08 = 164.0f;
    task->payload28->field_10 = 164.0f;
    panel_record_reset_to_lower(task->payload28);
    task->payload38->field_0a = 1;

    return task;
}

/* --- 0x801B0F1C: draw the purchased item line --- */

/*
 * shop_item_count_line_task: draw the purchased item line.
 *
 * Game: one line showing the item being bought: its icon, its name and how many.
 * In: self (the window task: mode record at +0x24, panel record at +0x28). States 0 and 0xFE draw
 *   unless the mode is 1; state 0xFF ends the task.
 * Out: none.
 * Side effects: steps the panel record (panel_record_step) and queues the window's sprites and text; on
 *   state 0xFF sets task flag 0x40.
 *   With --widescreen it is drawn at the wide frame's left side: the ship part shop's
 *   purchased item line at the left (skies_widescreen_pin; port only, off by default).
 * Confirmed: read from the code and the decompiled source; not traced
 *   in a run;
 *   the left pin from the 2026-11-15 trace of the s35 replay's ship parts shop
 *   (docs/widescreen.md, "Edge pinning: who draws what"); not yet seen pinned in a capture.
 */
void shop_item_count_line_task(ShopItemCountLineTaskTask *self) {
    const int skies_pin = skies_widescreen_pin(SKIES_PIN_LEFT); /* skies: --widescreen edge pin */
    ShopItemCountLineTaskPayload28 *payload;
    f32 saved;

    switch (self->state_19) {
    case 0:
    case 0xfe:
        if (self->payload_24->mode == 1) {
            break;
        }

        panel_record_step(self->payload_28);
        saved = text_style_get_depth();
        text_colour_stack_push();
        text_style_set_colour(0xff201008);
        menu_sprites_draw_run(
            ((char *)&menu_resource_root) + 8,
            shop_item_count_sprites,
            (void *)4,
            &self->payload_28->field_04,
            self->payload_28->field_00,
            1.0f,
            1.0f);

        ((void (*)(void *, f32 *, int, int, s16, s16, f32))menu_draw_item_icon)(
            self->payload_28,
            &self->payload_28->field_04,
            (s16)SHOP_STATE(shop_screen_task)->item_06,
            -1,
            0x18,
            0x14,
            1.0f);

        text_style_set_depth(-27.5f + self->payload_28->field_00);
        text_queue_at_position(
            (s32)(55.0f + self->payload_28->field_04),
            (s32)(20.0f + self->payload_28->field_08),
            self->payload_28->field_4c);
        payload = self->payload_28;
        text_queue_at_position(
            (s32)(264.0f + payload->field_04),
            (s32)(20.0f + payload->field_08),
            shop_draw_item_list_page_text);
        text_queue_number(
            (s32)(288.0f + self->payload_28->field_04),
            (s32)(20.0f + self->payload_28->field_08),
            SHOP_STATE(shop_screen_task)->free_09,
            0xC002);
        text_colour_stack_pop(1);
        text_style_set_depth(saved);
        break;
    case 0xff:
        ((void (*)(void))panel_record_empty_stub)();
        self->flags_18 |= 0x40;
        break;
    }
    skies_widescreen_pin(skies_pin);
}

/* --- 0x801B1104: create the purchased item line --- */

/*
 * shop_item_count_line_create: create the purchased item line.
 *
 * Game: opens the line that shows the item being bought and its count.
 * In: parent.
 * Out: the new task.
 * Side effects: creates a task after the parent with shop_item_count_line_task as its function, allocates its
 *   records (0x58 and 0x6C bytes) and seeds the panel's position, target and depth.
 * Confirmed: read from the code and the decompiled source; not traced
 *   in a run
 */
ShopItemCountLineCreateTask *shop_item_count_line_create(ShopItemCountLineCreateTask *parent) {
    ShopItemCountLineCreateTask *task;

    task = task_create_after_parent(parent, shop_item_count_line_task);
    task->payload24 = arena_allocate_counted_flagged_list0(1, 0x58);
    task->payload28 = arena_allocate_counted_flagged_list0(1, 0x6c);
    task->payload28->field_38 = 1.0f;
    task->payload28->field_34 = 1.0f;
    task->field_2c = 0;
    task->payload28->field_54 = 0;
    task->payload24->mode = 0;
    task->payload28->field_04 = -348.0f;
    task->payload28->field_0c = -348.0f;
    task->payload28->field_08 = 36.0f;
    task->payload28->field_10 = 36.0f;
    task->payload28->field_00 = -4050.0f;
    task->payload28->field_52 = 0;
    task->payload28->field_4c = item_data_row(
        (s16)SHOP_STATE(shop_screen_task)->item_06
    );
    panel_record_reset_to_lower(task->payload28);

    return task;
}

/* --- 0x801B11EC: shop screen item detail panel --- */

#define menu_lists_0CE8 ((const MenuPoolList *)(shop_panel_constants + 0xCE8))

/*
 * Departure from the decomp: the decomp unit includes a header generated from the retail image
 * (generated/menu_rodata.h) for its share of the menu pool shop_panel_constants; the port has
 * no such header, so the unit was a trap. Here the pool is read in the retail image at
 * the unit's own offsets: the display modes' item lists at +0xCE8 hold guest
 * addresses (HOST()), the stat positions at +0x2434 are swapped as words by a curated
 * layout (config/data_layouts.json lbl_802B8E20), the item layouts and the stat
 * columns as their declared types.
 * text_queue_number is declared with its definition's s32 position, the stat rows narrowing
 * x to s16 at the call as the decomp's prototype did (the header's call, unprototyped
 * in the decomp, passes the int as it is); panel_record_empty_stub is declared as defined, taking
 * nothing; item_category, item_data_row and shop_fill_ship_part_stats take their ids as int.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008; Decision 0012; Decision 0013.
 */

/* 0x14-byte positioned menu item (menu_sprites_draw_run / menu_sprites_draw_placed_list records). */

/* The menu pool shop_panel_constants in the retail image (the decomp's generated
 * menu_rodata.h copies it): the display modes' item lists (+0xCE8, four {guest
 * address, count} words, naming the item layouts at +0xD08 .. +0xE70, halfwords and
 * words as MenuItem declares them), the stat positions (+0x2434, curated as words:
 * config/data_layouts.json lbl_802B8E20) and the stat columns (+0x24A4, +0x24B4,
 * halfwords). */

/* text_queue_number takes its position as s32 (src/engine/text/fn_801E2B4C.c); the decomp's
 * prototype narrowed x to s16 at the stat rows, done here with a cast. */

static inline void put_text(void *text, Payload28 *payload, f32 dx, f32 dy)
{
    text_queue_at_position((s32)(dx + payload->x_04), (s32)(dy + payload->y_08), text);
}

static inline void draw_header(Task *task, int id_wide)
{
    s16 id = (s16)id_wide;

    menu_draw_item_icon(task->payload_28, &task->payload_28->x_04, id,
                -1, 8, 6, 1.0f);
    if (id != -1) {
        put_text(item_data_row(id), task->payload_28, 42.0f, 6.0f);
    }
    put_text(shop_draw_item_list_page_text, task->payload_28, 248.0f, 6.0f);
    /* The converted int goes unnarrowed (retail has no extsh here). */
    text_queue_number((s32)(20.0f + (248.0f + task->payload_28->x_04)),
                (s32)(6.0f + task->payload_28->y_08),
                (s8)inventory_owned_count(id), 0xC002);
}

static inline void draw_value(StateA *state, s32 i, f32 bx, f32 by)
{
    const Position *p = &stat_positions_2434[i + 7];
    menu_draw_mode_number(state->values[i], 0xC004, bx + p->x, by + p->y);
}

/*
 * shop_item_detail_panel: draws the shop screen's item detail panel.
 *
 * Game: the panel under the shop's item list (Sell, and the item header on the other pages):
 *   the selected item's name and icon and, by display mode, seven values (mode 0) or four
 *   stat numbers (modes 1 and 2); mode 3 shows only the header.
 * In: task (state +0x19, flags +0x18, payload +0x24 mode byte, payload +0x28 panel record:
 *   scale +0x00, x/y +0x04/+0x08, display mode +0x52); the selected item id from the shop
 *   task shop_screen_task (shop_transaction_cursor_item); the menu pool shop_panel_constants (item lists +0xCE8, stat
 *   positions +0x2434, stat columns +0x24A4/+0x24B4); reset_in_progress forces state 0xFF.
 * Out: nothing.
 * Side effects: draws text and numbers; saves and restores the text scale; state 0xFF
 *   releases the panel (panel_record_empty_stub) and sets task flag 0x40.
 *   With --widescreen it is drawn at the wide frame's right side: the selected item's tag
 *   (name and count) at the right (skies_widescreen_pin; port only, off by default).
 * Confirmed: Sell in Erinn's shop on Pirate Isle stopped on this unit's trap until it was
 *   ported; then Buy and Sell matched Dolphin to a mean pixel difference of 1.3 to 2.8 over
 *   14 captures (PR #88; the development notes "Check config/units.json for trap units";
 *   docs/game/shops.md). Display-mode meanings read from code.;
 *   the right pin from captures of Erinn's shop (Buy and Sell; shop replay 3540-4690) at
 *   4:3, 16:9, 21:9 and 32:9 (2026-11-24, docs/widescreen.md).
 */
void shop_item_detail_panel(Task *task)
{
    const int skies_pin = skies_widescreen_pin(SKIES_PIN_RIGHT); /* skies: --widescreen edge pin */
    f32 base_x;
    StateA state_a;
    StateB state_b;
    f32 base_y;
    f32 saved;
    s16 id;
    Payload28 *payload;

    if (reset_in_progress != 0) {
        task->state_19 = 0xFF;
    }

    switch (task->state_19) {
    case 0:
    case 1:
    case 0xFE:
        if (task->payload_24->mode_00 == 1) {
            break;
        }
        panel_record_step(task->payload_28);
        saved = text_style_get_depth();
        text_colour_stack_push();
        text_style_set_colour(0xFF201008);
        ((s32 (*)(void *, const MenuItem *, s32, void *, f32, f32, f32))menu_sprites_draw_run)(((u8 *)&menu_resource_root) + 8,
                    HOST(menu_lists_0CE8[task->payload_28->display_mode_52].items),
                    menu_lists_0CE8[task->payload_28->display_mode_52].count,
                    &task->payload_28->x_04, task->payload_28->scale_00,
                    1.0f, 1.0f);
        text_style_set_depth(-27.5f + task->payload_28->scale_00);
        id = (s16)shop_transaction_cursor_item((*(void * *)&shop_screen_task));
        switch (item_category(id)) {
        case 4:
            break;
        case 0:
        case 1:
        case 2:
        case 3:
        case 7:
            shop_fill_equipment_stats(&state_a, id);
            break;
        case 5:
        case 6:
            shop_fill_ship_part_stats(&state_b, id);
            break;
        }
        text_style_set_colour(0xFF201008);

        switch (task->payload_28->display_mode_52) {
        case 0:
            draw_header(task, id);
            payload = task->payload_28;
            base_y = 30.0f + payload->y_08;
            base_x = payload->x_04 - 14.0f;
            draw_value(&state_a, 0, base_x, base_y);
            draw_value(&state_a, 1, base_x, base_y);
            draw_value(&state_a, 2, base_x, base_y);
            draw_value(&state_a, 3, base_x, base_y);
            draw_value(&state_a, 4, base_x, base_y);
            draw_value(&state_a, 5, base_x, base_y);
            draw_value(&state_a, 6, base_x, base_y);
            break;
        case 2:
            draw_header(task, id);
            {
                s32 y;
                s16 x;

                payload = task->payload_28;
                y = 30.0f + payload->y_08;
                x = payload->x_04 - 14.0f;
                text_queue_number((s16)(x + stat_columns_24A4[1][0]), y, state_b.field_06, 0xC004);
                text_queue_number((s16)(x + stat_columns_24A4[1][1]), y, state_b.field_0C, 0xC004);
                text_queue_number((s16)(x + stat_columns_24A4[1][2]), y, state_b.field_10, 0xC004);
                text_queue_number((s16)(x + stat_columns_24A4[1][3]), y, state_b.field_12, 0xC001);
            }
            break;
        case 1:
            draw_header(task, id);
            {
                s32 y;
                s16 x;

                payload = task->payload_28;
                y = 30.0f + payload->y_08;
                x = payload->x_04 - 14.0f;
                text_queue_number((s16)(x + stat_columns_24B4[1][0]), y, state_b.field_08, 0xC004);
                text_queue_number((s16)(x + stat_columns_24B4[1][1]), y, state_b.field_0A, 0xC004);
                text_queue_number((s16)(x + stat_columns_24B4[1][2]), y, state_b.field_0E, 0xC004);
                text_queue_number((s16)(x + stat_columns_24B4[1][3]), y, state_b.field_14, 0xC004);
            }
            break;
        case 3:
            draw_header(task, id);
            break;
        }
        text_colour_stack_pop(1);
        text_style_set_depth(saved);
        break;
    case 0xFF:
        ((void (*)(void))panel_record_empty_stub)();
        task->flags_18 |= 0x40;
        break;
    }
    skies_widescreen_pin(skies_pin);
}

/* --- 0x801B1A78: create the item detail panel --- */

/*
 * shop_item_detail_panel_create: create the item detail panel.
 *
 * Game: opens the panel that describes the item under the cursor.
 * In: parent.
 * Out: the new task.
 * Side effects: creates a task after the parent with shop_item_detail_panel as its function,
 *   allocates its records (0x58 and 0x6C bytes) and seeds the panel's position, target and depth.
 * Confirmed: read from the code and the decompiled source; not traced
 *   in a run
 */
ShopItemDetailPanelCreateTask *shop_item_detail_panel_create(ShopItemDetailPanelCreateTask *parent) {
    ShopItemDetailPanelCreateTask *task;

    task = task_create_after_parent(parent, shop_item_detail_panel);
    task->payload24 = arena_allocate_counted_flagged_list0(1, 0x58);
    task->payload28 = arena_allocate_counted_flagged_list0(1, 0x6c);
    task->field_2c = 0;
    task->payload24->mode = 0;
    task->payload28->field_04 = 648.0f;
    task->payload28->field_0c = 648.0f;
    task->payload28->field_08 = 282.0f;
    task->payload28->field_10 = 282.0f;
    task->payload28->field_54 = 0;
    task->payload28->field_52 = 0;
    task->payload28->field_38 = 1.0f;
    task->payload28->field_34 = 1.0f;
    task->payload28->field_00 = -4400.0f;
    return task;
}

/* --- 0x801B1B3C: draw a five-row selection panel --- */







#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Departure from the decomp: the
 * item list table at shop_panel_constants + 0x8EC (the tail of lbl_802B72C8) keeps retail
 * layout in the retail image, five {item list, count} pairs of 32-bit words whose list
 * words are retail addresses, which are guest addresses (config/data_layouts.json);
 * the decomp's `ShopDrawTitledModeBoxTableEntry { void *; void *; }` read them as 8-byte host pointers
 * at a 16-byte stride. They are read as GuestPtr and u32 and converted with HOST().
 * menu_sprites_draw_run is declared with its definition's parameter list, in its order (entries,
 * items, count, origin, z, scales), as porting rules asks of a host build.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008; Decision 0012.
 *
 * States 0/1/0xFE (unless the menu's mode is 1) refresh the panel's layout
 * (panel_record_step), draw its three frame items (pool +0x7D4) and, when shop_has_items says
 * the rows are shown, the selected row's item list and the first two items of every
 * other row shop_item_count_by_category allows (pool +0x8EC), each 0.25 further back, else the single
 * item at pool +0x8D8.
 * State 0 points the cursor (payload +0x38) at the selected row, state 1 at the
 * panel and draws the pulsing marker entry (pool +0x4C, menu_sprites_draw_placed_list); then the
 * panel's helpers menu_panel_draw_anchor_marker and shop_draw_item_list_page run. State 0xFF calls panel_record_empty_stub and
 * sets the kill flag.
 */

/* An item list (guest address) and its count, retail layout. */

/*
 * shop_draw_five_row_panel: a five-row selection panel.
 *
 * Game: the Sell list at the top right: its window, five rows of the party's items and the
 *   page marker.
 * In: self (the panel task).
 * Out: nothing.
 * Side effects: steps the panel record and draws the window, the rows
 *   (shop_draw_item_list_page) and the anchor marker; state 0xFF sets the kill
 *   flag.
 *   With --widescreen it is drawn at the wide frame's right side: the Sell list at the top
 *   right, with its page marker (skies_widescreen_pin; port only, off by default).
 * Confirmed: read from the code and the decompiled source; the
 *   right pin from captures of Erinn's shop (Buy and Sell; shop replay 3540-4690)
 *   at 4:3, 16:9, 21:9 and 32:9 (2026-11-24, docs/widescreen.md).
 */
void shop_draw_five_row_panel(ShopDrawFiveRowPanelTask *self) {
    const int skies_pin = skies_widescreen_pin(SKIES_PIN_RIGHT); /* skies: --widescreen edge pin */
    ShopDrawFiveRowPanelPayload30 *state;
    ShopDrawFiveRowPanelPayload28 *payload;
    void *renderer;
    const char *base;
    const ShopDrawTitledModeBoxTableEntry *entries;
    const ShopDrawTitledModeBoxTableEntry *loop_entries;
    f32 row_spacing;
    f32 row_position;
    s32 index;

    base = shop_panel_constants;

    if (reset_in_progress != 0) {
        self->state_19 = 0xff;
    }

    switch (self->state_19) {
    case 0:
    case 1:
    case 0xfe:
        if (self->payload_24->mode == 1) {
            break;
        }

        panel_record_step(self->payload_28);
        renderer = ((char *)&menu_resource_root) + 8;
        ((s32 (*)(void *, const void *, s32, f32 *, f32, f32, f32))menu_sprites_draw_run)(
            renderer,
            base + 0x7d4,
            3,
            &self->payload_28->field_04,
            self->payload_28->field_00,
            1.0f,
            1.0f);

        row_position = self->payload_28->field_00 + -42.75f;
        if (shop_has_items() != 0) {
            state = self->payload_30;
            entries = (const ShopDrawTitledModeBoxTableEntry *)(base + 0x8ec);
            ((s32 (*)(void *, const void *, s32, f32 *, f32, f32, f32))menu_sprites_draw_run)(
                renderer,
                HOST(entries[state->field_1c].field_00),
                (s32)entries[state->field_1c].field_04,
                &self->payload_28->field_04,
                row_position,
                1.0f,
                1.0f);

            row_spacing = 0.25f;
            loop_entries = (const ShopDrawTitledModeBoxTableEntry *)(base + 0x8ec);
            row_position -= row_spacing;
            for (index = 0; index < 5; index++) {
                if (self->payload_30->field_1c != index && shop_item_count_by_category((u16)index) != 0) {
                    ((s32 (*)(void *, const void *, s32, f32 *, f32, f32, f32))menu_sprites_draw_run)(
                        renderer,
                        HOST(loop_entries->field_00),
                        2,
                        &self->payload_28->field_04,
                        row_position,
                        0.7f,
                        1.0f);
                    row_position -= row_spacing;
                }
                loop_entries++;
            }
        } else {
            ((s32 (*)(void *, const void *, s32, f32 *, f32, f32, f32))menu_sprites_draw_run)(
                renderer,
                base + 0x8d8,
                1,
                &self->payload_28->field_04,
                row_position,
                1.0f,
                1.0f);
        }

        switch (self->state_19) {
        case 0:
            if (shop_has_items() != 0) {
                if (self->payload_38->field_0a == 0) {
                    self->payload_38->field_0a = 1;
                }
                self->payload_38->field_08 = 1;
                self->payload_38->field_00 =
                    self->payload_28->field_04 + self->payload_28->field_1c +
                    (f32)(self->payload_30->field_1c * 0x30);
                self->payload_38->field_04 =
                    self->payload_28->field_08 + self->payload_28->field_20;
            } else {
                self->payload_38->field_0a = 0;
            }
            break;
        case 1:
            self->payload_38->field_08 = 2;
            self->payload_38->field_00 = self->payload_28->field_04;
            self->payload_38->field_04 = self->payload_28->field_08;
            payload = self->payload_28;
            state = self->payload_30;
            if ((state->field_1f & 1) != 0 && state->field_1e != 0xff) {
                f32 angle = 0.0f;
                if ((state->field_1f & 2) != 0) {
                    state->field_00 = payload->field_04 + state->field_08;
                    state->field_04 = payload->field_08 + state->field_0c;
                    state->field_10 = 0.3f *
                                      angle_cosine_16bit(state->field_14) +
                                      1.0f;
                    state->field_14 += 0x800;
                    angle = state->field_10;
                }
                menu_sprites_draw_placed_list(
                    renderer,
                    base + 0x4c,
                    1,
                    payload->field_00,
                    angle,
                    1.0f,
                    state,
                    state->field_1e);
            }
            break;
        }

        menu_panel_draw_anchor_marker(self);
        shop_draw_item_list_page(self);
        break;
    case 0xff:
        panel_record_empty_stub(self);
        self->flags_18 |= 0x40;
        break;
    }
    skies_widescreen_pin(skies_pin);
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x801B1EA0: draw a page of the shop item lists --- */

#define RECORD(word) ((ShopDrawItemListPageRecord *)HOST(word))

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Departure from the decomp: the
 * shop screen task's item lists (its slot 3, a 0x6CC-byte block shop_screen_create_task allocates)
 * keep their retail layout (shop_state.h), five groups of a u32 count and 0x50 words at
 * a 0x144 stride, as shop_item_transaction_menu, shop_step_item_category, shop_has_items and shop_item_count_by_category read them.
 * The decomp's group held 8-byte record pointers, a 0x288 host stride, so every group
 * after the first and every entry was read at the wrong place. A list word is the guest
 * address of an item record in game_progress (guest.h), stored by shop_list_sellable_items and
 * shop_list_buy_back_items with GUEST() and read through HOST(). menu_draw_item_icon is declared with its
 * definition's int parameters (Decision 0013).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008; Decision 0012.
 *
 * When shop_has_items says any list has items, draws up to six entries of the cursor's page
 * from the list of its category (lists 3, 0, 1, 2, 4 by category): each item's icon
 * (menu_draw_item_icon), dimmed when it sells for nothing, its name, its price when it has one
 * and, unless the layout hides it, the copies not in use. An empty list returns early,
 * without restoring the text state. With no items at all, draws the message
 * shop_panel_texts[7].
 */

/* An item record, named by a list word (guest.h). */

/*
 * shop_draw_item_list_page: draws a page of the shop screen's item lists (up to six rows).
 *
 * Game: inferred the Sell screen's rows (the party's items by category, with price and count;
 *   docs/game/shops.md); fixed before any route reached it.
 * In: task, the list window (slot 1 layout, +0x56 nonzero hides the count; slot 3 cursor,
 *   page +0x18, category +0x1C); the shop screen shop_screen_task's slot 3 item lists (five groups of a u32
 *   count and 0x50 guest-address words, 0x144 apart; category 0..4 picks list 3, 0, 1, 2, 4).
 * Out: nothing.
 * Side effects: draws icons, names, prices and counts 24 pixels apart; with no items at all
 *   draws shop_panel_texts[7]. Keeps the retail early return on an empty list, which skips
 *   restoring the text state. The
 *   per-file scheduling option only reproduces retail instruction order.
 * Confirmed: read from code; the 8-byte record pointers were found by the never-run audit and
 *   fixed in PR #85 (docs/coverage.md, "Auditing what hasn't run"); earlier, PR #54's task
 *   header views fixed the decomp unit's slot reads.
 */
void shop_draw_item_list_page(ShopDrawItemListPageTask *task)
{
    u32 shown;
    GuestPtr *entry;
    s32 row;
    u32 offset;
    u32 i;
    u32 count;
    s32 remaining;
    u32 known;
    s16 id;
    GuestPtr *list;
    ShopDrawItemListPageLayout *layout;
    ShopDrawItemListPageRecord *record;
    u32 rest;
    u32 first;
    f32 saved;
    void *name;
    f32 y;

    saved = text_style_get_depth();
    text_colour_stack_push();
    text_style_set_colour(0xFF201008);
    text_style_set_depth(-27.5f + task->layout_28->alpha_00);
    if (shop_has_items() != 0) {
        switch (task->cursor_30->kind_1C) {
        case 0:
            count = SHOP_ITEM_LISTS(shop_screen_task)->lists[3].count_00;
            list = SHOP_ITEM_LISTS(shop_screen_task)->lists[3].items_04;
            break;
        case 1:
            count = SHOP_ITEM_LISTS(shop_screen_task)->lists[0].count_00;
            list = SHOP_ITEM_LISTS(shop_screen_task)->lists[0].items_04;
            break;
        case 2:
            count = SHOP_ITEM_LISTS(shop_screen_task)->lists[1].count_00;
            list = SHOP_ITEM_LISTS(shop_screen_task)->lists[1].items_04;
            break;
        case 3:
            count = SHOP_ITEM_LISTS(shop_screen_task)->lists[2].count_00;
            list = SHOP_ITEM_LISTS(shop_screen_task)->lists[2].items_04;
            break;
        case 4:
            count = SHOP_ITEM_LISTS(shop_screen_task)->lists[4].count_00;
            list = SHOP_ITEM_LISTS(shop_screen_task)->lists[4].items_04;
            break;
        }
        if (count == 0) {
            return;
        }
        rest = count % 6;
        shown = 6;
        first = task->cursor_30->page_18 * 6;
        if (count < (task->cursor_30->page_18 + 1) * 6) {
            shown = rest;
        }
        entry = &list[first];
        i = 0;
        row = 12;
        offset = 0;
        for (; i < shown; row += 24, offset += 24, i++, entry++) {
            text_style_set_depth(-27.5f + task->layout_28->alpha_00 + (f32)i * 5.0f);
            record = RECORD(*entry);
            id = record->id_00;
            if (id != -1) {
                known = item_sell_price((u16)id);
                remaining = RECORD(*entry)->level_02 - shop_equipped_count(RECORD(*entry)->id_00);
                layout = task->layout_28;
                menu_draw_item_icon(layout, &layout->x_04, id, -1, 16, row, known == 0 ? 0.7f : 1.0f);
                if (known) {
                    text_style_set_colour(0xFF201008);
                } else {
                    text_style_set_colour(0x40201008);
                }
                layout = task->layout_28;
                name = item_data_row_or_blank(id);
                y = 12.0f + (layout->y_08 - layout->offset_y_20);
                text_queue_fitted((s32)(42.0f + (layout->x_04 + layout->offset_x_1C)), (s32)(y + (f32)offset), name, 18); /* skies: language */
                if (known) {
                    text_queue_number((s32)(236.0f + task->layout_28->x_04),
                                (s32)(12.0f + task->layout_28->y_08 + (f32)offset), known, 0xC008);
                }
                layout = task->layout_28;
                if (layout->hide_56 == 0) {
                    text_queue_at_position((s32)(336.0f + layout->x_04), (s32)(12.0f + layout->y_08 + (f32)offset), shop_draw_item_list_page_text);
                    text_queue_number((s32)(360.0f + task->layout_28->x_04),
                                (s32)(12.0f + task->layout_28->y_08 + (f32)offset), remaining, 0xC002);
                }
            }
        }
    } else {
        layout = task->layout_28;
        text_queue_at_position((s32)(42.0f + (layout->x_04 + layout->offset_x_1C)),
                    (s32)(12.0f + (layout->y_08 - layout->offset_y_20)), shop_panel_texts[7]);
    }
    text_colour_stack_pop(1);
    text_style_set_depth(saved);
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x801B2310: create the shop item-list panel --- */

/*
 * Departure from the decomp: the
 * task header is the host SkiesTask (task.h). The decomp's retail header (next +0x04,
 * size +0x10, index +0x14 as words) put the flags at host +0x28 and slots 0..5 at
 * +0x38..+0x60, the last over the scheduler's size and index words, while shop_draw_five_row_panel
 * reads slot k at host +0x28 + 8k; here they are there.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009.
 *
 * Creates an shop_draw_five_row_panel task under the parent with its mode (0x58), window (0x6C),
 * cursor (0x20) and anchor (0x18) blocks in slots 0, 1, 3 and 5, clears its selection
 * state and lays out the window (panel_record_reset_to_lower).
 */

/* The task header (task.h): flags +0x18, slot k at host +0x28 + 8k. */

/*
 * shop_create_item_list_panel: creates the shop screen's item-list panel task (callback shop_draw_five_row_panel).
 *
 * Game: inferred the window that lists the shop screen's items by category (shop_draw_five_row_panel draws
 *   through shop_draw_item_list_page); not confirmed in a run.
 * In: parent, the task to create it under.
 * Out: the new task.
 * Side effects: allocates its mode (0x58), window (0x6C), cursor (0x20) and anchor (0x18)
 *   blocks into slots 0, 1, 3 and 5, clears the selection state and lays out the window
 *   (panel_record_reset_to_lower).
 * Confirmed: the two-width layout pass found the decomp writing these slots over the
 *   scheduler's words; override since the milestone 2
 *   import (PR #44). Read from code.
 */
ShopCreateItemListPanelTask *shop_create_item_list_panel(ShopCreateItemListPanelTask *parent) {
    ShopCreateItemListPanelTask *task;

    task = task_create_after_parent(parent, shop_draw_five_row_panel);
    task->payload24 = arena_allocate_counted_flagged_list0(1, 0x58);
    task->payload28 = arena_allocate_counted_flagged_list0(1, 0x6c);
    task->payload30 = arena_allocate_counted_flagged_list0(1, 0x20);
    task->payload38 = arena_allocate_counted_flagged_list0(1, 0x18);
    task->payload28->field_38 = 1.0f;
    task->payload28->field_34 = 1.0f;
    task->payload38->field_0a = 0;
    task->field_2c = 0;
    task->payload30->field_1e = 0;
    task->payload30->field_1c = 0;
    task->payload30->field_18 = 0;
    task->payload30->field_1a = 0;
    task->payload30->field_1f = 3;
    task->payload28->field_54 = 0;
    task->payload28->field_56 = 0;
    task->payload24->mode = 0;
    task->payload28->field_04 = 648.0f;
    task->payload28->field_0c = 648.0f;
    task->payload28->field_08 = 100.0f;
    task->payload28->field_10 = 100.0f;
    task->payload28->field_00 = -4500.0f;
    panel_record_reset_to_lower(task->payload28);

    return task;
}

/* --- 0x801B2430: draw the shop's price panel --- */












/*
 * Departure from the decomp: the shop
 * screen state (slot 0 of the screen task shop_screen_create_task creates, 0x2C0 bytes) keeps its
 * retail layout (shop_state.h), where +0x11C and +0x120 are the u32 price and balance
 * shop_buy_and_equip_menu and shop_item_transaction_menu keep. The decomp declared them `void *`, which on the host
 * put them at +0x120 and +0x128 and read 8 bytes each; they are read as u32 at their
 * retail offsets. menu_draw_number_sprites (draw a number) and menu_sprites_draw_run are declared with their
 * definitions' parameter lists, in their order (menu_draw_number_sprites: alpha, origin, flags,
 * count, value), as porting rules asks of a host build.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008; Decision 0012.
 *
 * States 0/0xFE (unless the menu's mode is 1) refresh the panel's layout (panel_record_step),
 * draw its four frame items (shop_price_panel_sprites), the panel's text (+0x4C) and the message
 * shop_panel_texts[5], then the price and the balance in eight digits each; state 0xFF (or
 * any state while reset_in_progress is set) calls panel_record_empty_stub and sets the kill flag.
 */

/*
 * shop_draw_price_panel: the shop's price panel.
 *
 * Game: the price panel at the left during Buy and Sell: its frame, the message and the
 *   price and balance.
 * In: self (the panel task: mode record at +0x24, panel record at +0x28).
 * Out: nothing.
 * Side effects: unless the mode is 1 steps the panel record and queues its frame items and
 *   text; state 0xFF (or any while reset_in_progress is set) sets the kill flag.
 *   With --widescreen it is drawn at the wide frame's left side: the price panel (Gold, the
 *   price, Total) at the left (skies_widescreen_pin; port only, off by default).
 * Confirmed: read from the code and the decompiled source; the
 *   left pin from captures of Erinn's shop (Buy and Sell; shop replay 3540-4690) at
 *   4:3, 16:9, 21:9 and 32:9 (2026-11-24, docs/widescreen.md).
 */
void shop_draw_price_panel(ShopDrawPricePanelTask *self) {
    const int skies_pin = skies_widescreen_pin(SKIES_PIN_LEFT); /* skies: --widescreen edge pin */
    f32 saved;
    Vec3f vector;

    if (reset_in_progress != 0) {
        self->state_19 = 0xff;
    }

    switch (self->state_19) {
    case 0:
    case 0xfe:
        if (self->payload24->mode == 1) {
            break;
        }

        panel_record_step(self->payload28);
        ((s32 (*)(void *, const void *, s32, f32 *, f32, f32, f32))menu_sprites_draw_run)(
            ((char *)&menu_resource_root) + 8,
            shop_price_panel_sprites,
            4,
            &self->payload28->field_04,
            self->payload28->field_00,
            1.0f,
            1.0f);

        saved = text_style_get_depth();
        text_colour_stack_push();
        text_style_set_colour(0xff201008);
        text_style_set_depth(-27.5f + self->payload28->field_00);
        text_queue_at_position(
            (s32)(20.0f + self->payload28->field_04),
            (s32)(5.0f + self->payload28->field_08),
            self->payload28->field_4c);
        text_queue_at_position(
            (s32)(20.0f + self->payload28->field_04),
            (s32)(32.0f + self->payload28->field_08),
            shop_panel_texts[5]);
        text_colour_stack_pop(1);

        vector.x = self->payload28->field_04 + self->payload28->field_1c +
                   97.0f + 84.0f;
        vector.y = self->payload28->field_08 - self->payload28->field_20 +
                   7.0f;
        vector.z = self->payload28->field_00 + -32.0f;
        menu_draw_number_sprites(self->payload28->field_34, &vector.x, 0, 8,
                    SHOP_STATE(shop_screen_task)->price_11C);

        vector.y = self->payload28->field_08 - self->payload28->field_20 +
                   34.0f;
        vector.z = self->payload28->field_00 + -31.5f;
        menu_draw_number_sprites(self->payload28->field_34, &vector.x, 0, 8,
                    SHOP_STATE(shop_screen_task)->balance_120);

        text_style_set_depth(saved);
        break;
    case 0xff:
        panel_record_empty_stub(self);
        self->flags_18 |= 0x40;
        break;
    }
    skies_widescreen_pin(skies_pin);
}

/* --- 0x801B2678: create the price panel --- */

/*
 * shop_price_panel_create: create the price panel.
 *
 * Game: opens the panel that shows a price, with one of two captions.
 * In: parent, selector (0 or not: the caption).
 * Out: the new task.
 * Side effects: creates a task after the parent with shop_draw_price_panel as its function,
 *   allocates its records (0x58 and 0x6C bytes) and seeds the panel's position, target and depth.
 * Confirmed: read from the code and the decompiled source; not traced
 *   in a run
 */
ShopPricePanelCreateTask *shop_price_panel_create(ShopPricePanelCreateTask *parent, int selector_wide) { u16 selector = (u16)selector_wide; /* skies: narrowed on entry, as on PowerPC */
    ShopPricePanelCreateTask *task;

    task = task_create_after_parent(parent, shop_draw_price_panel);
    task->payload24 = arena_allocate_counted_flagged_list0(1, 0x58);
    task->payload28 = arena_allocate_counted_flagged_list0(1, 0x6c);
    task->payload28->field_00 = -4400.0f;
    task->payload28->field_38 = 1.0f;
    task->payload28->field_34 = 1.0f;
    task->field_2c = 0;
    task->payload28->field_54 = 0;
    task->payload24->mode = 0;
    task->payload28->field_04 = -240.0f;
    task->payload28->field_0c = -240.0f;
    task->payload28->field_08 = 206.0f;
    task->payload28->field_10 = 206.0f;
    if (selector == 0) {
        task->payload28->field_4c = shop_panel_texts[3];
    } else {
        task->payload28->field_4c = shop_panel_texts[4];
    }
    panel_record_reset_to_lower(task->payload28);
    return task;
}

/* --- 0x801B277C: draw the stat comparison window --- */

/*
 * shop_stat_comparison_task: draw the stat comparison window.
 *
 * Game: the window that compares stats for the item under the cursor (shop_stat_comparison_page);
 *   the page button cycles three pages for equipment and two for ship parts, with a sound.
 * In: self (the window task: mode record at +0x24, panel record at +0x28). States 0 and 0xFE draw
 *   unless the mode is 1; state 0xFF ends the task.
 * Out: none.
 * Side effects: steps the panel record (panel_record_step) and queues the window's sprites and text; on
 *   state 0xFF sets task flag 0x40.
 *   With --widescreen it is drawn at the wide frame's left side: the comparison panel (what
 *   the party owns or would gain) at the left (skies_widescreen_pin; port only, off by
 *   default).
 * Confirmed: read from the code and the decompiled source; not traced
 *   in a run;
 *   the left pin from captures of Erinn's shop (Buy and Sell; shop replay 3540-4690) at 4:3,
 *   16:9, 21:9 and 32:9 (2026-11-24, docs/widescreen.md).
 */
void shop_stat_comparison_task(ShopStatComparisonTaskRecord *self) {
    const int skies_pin = skies_widescreen_pin(SKIES_PIN_LEFT); /* skies: --widescreen edge pin */
    skies_widescreen_pin_whole(1); /* skies: its shadow, 640 wide, goes with it */
    if (reset_in_progress != 0) {
        self->state19 = 0xff;
    }

    switch (self->state19) {
    case 0:
    case 0xfe:
        if (self->payload24->mode == 1) {
            break;
        }

        panel_record_update_corners(self->payload28);
        panel_record_step(self->payload28);

        if (self->payload28->field_52 != 4) {
            shop_stat_comparison_page(self);
        }

        if (self->payload28->field_52 == 0) {
            if (menu_input_fires(0, 10) != 0) {
                self->payload24->field_10 += 1;
                if (self->payload24->field_10 == 3) {
                    self->payload24->field_10 = 0;
                }
                menu_sound_play(4);
            }
        } else if (self->payload28->field_52 == 1 ||
                   self->payload28->field_52 == 2) {
            if (menu_input_fires(0, 10) != 0) {
                self->payload24->field_10 += 1;
                self->payload24->field_10 =
                    (self->payload24->field_10 & 1) != 0;
                menu_sound_play(4);
            }
        }
        break;
    case 0xff:
        panel_record_empty_stub(self);
        self->flags18 |= 0x40;
        break;
    }
    skies_widescreen_pin_whole(0);
    skies_widescreen_pin(skies_pin);
}

/* --- 0x801B28D4: shop screen stat comparison page --- */

#define menu_lists_0764 ((const MenuPoolList *)(shop_panel_constants + 0x764))

#define menu_items_0784 ((const MenuItem *)(shop_panel_constants + 0x784))

/*
 * Departure from the decomp: the decomp unit includes a header generated from the
 * retail image (generated/menu_rodata.h) for its share of the menu pool shop_panel_constants;
 * the port has no such header, so the unit was a trap and the shop's Buy screen
 * stopped on it. Here the pool is read in the retail image at the unit's own offsets:
 * the cursor lists at +0x764 hold guest addresses (HOST()), the stat positions at
 * +0x2434 are swapped as words by a curated layout (config/data_layouts.json
 * lbl_802B8E20), the rest are swapped as their declared types.
 * The shop state (task slot 0) keeps retail layout (src/game/include/shop_state.h): a party
 * slot is 0x24 bytes with the member's name as a guest address, where the decomp's
 * `char *name_00` made it 0x28 with the id 4 bytes late.
 * item_data_row_or_blank, text_queue_at_position and text_queue_number take their 16-bit parameters as int.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008; Decision 0012; Decision 0013.
 */

/* The menu pool shop_panel_constants in the retail image: the cursor lists (+0x764, four
 * {guest address, count} words), the arrow item (+0x784), the stat positions (+0x2434,
 * curated as words: config/data_layouts.json lbl_802B8E20) and the ship columns
 * (+0x24A4, +0x24B4, halfwords). */

/* shop_fill_equipment_stats / shop_fill_ship_part_stats stat block (0x18 bytes). */

static inline s32 is_restricted(void)
{
    switch ((*(GameConfig *)&script_byte_variables).mode_06) {
    case 0:
    case 1:
    case 2:
    case 3:
    case 4:
    case 12:
        return 1;
    }
    if (game_progress.ship_1568 == -1) {
        return 1;
    }
    return 0;
}

static inline void draw_stats(Stats *stats, f32 x, f32 y)
{
    menu_draw_mode_number(stats->values[0], 0xC004, x + stat_positions_2434[0].x, y + stat_positions_2434[0].y);
    menu_draw_mode_number(stats->values[1], 0xC004, x + stat_positions_2434[1].x, y + stat_positions_2434[1].y);
    menu_draw_mode_number(stats->values[2], 0xC004, x + stat_positions_2434[2].x, y + stat_positions_2434[2].y);
    menu_draw_mode_number(stats->values[3], 0xC004, x + stat_positions_2434[3].x, y + stat_positions_2434[3].y);
    menu_draw_mode_number(stats->values[4], 0xC004, x + stat_positions_2434[4].x, y + stat_positions_2434[4].y);
    menu_draw_mode_number(stats->values[5], 0xC004, x + stat_positions_2434[5].x, y + stat_positions_2434[5].y);
    menu_draw_mode_number(stats->values[6], 0xC004, x + stat_positions_2434[6].x, y + stat_positions_2434[6].y);
}

/* One value in its comparison colour (the colour is loaded last, at the call). */
static inline void draw_coloured_stat(f32 x, f32 y, s32 value, u32 color)
{
    text_style_set_colour(color);
    menu_draw_mode_number(value, 0xC004, x, y);
}

/* The seven next-level values, each tinted with its own colour. */
static inline void draw_next_stats(Stats *next, u32 *colors, int x_wide, int y_wide)
{
    s16 x = (s16)x_wide; /* skies: narrowed on entry, as on PowerPC */
    s16 y = (s16)y_wide; /* skies: narrowed on entry, as on PowerPC */
    const Position *pos = stat_positions_2434;

    draw_coloured_stat(x + pos[0].x, y + pos[0].y, next->values[0], colors[0]);
    draw_coloured_stat(x + pos[1].x, y + pos[1].y, next->values[1], colors[1]);
    draw_coloured_stat(x + pos[2].x, y + pos[2].y, next->values[2], colors[2]);
    draw_coloured_stat(x + pos[3].x, y + pos[3].y, next->values[3], colors[3]);
    draw_coloured_stat(x + pos[4].x, y + pos[4].y, next->values[4], colors[4]);
    draw_coloured_stat(x + pos[5].x, y + pos[5].y, next->values[5], colors[5]);
    draw_coloured_stat(x + pos[6].x, y + pos[6].y, next->values[6], colors[6]);
    text_style_set_colour(0xFF201008);
}

static inline void draw_stat_change(int x_wide, int y_wide, int change_wide)
{
    s16 x = (s16)x_wide; /* skies: narrowed on entry, as on PowerPC */
    s16 y = (s16)y_wide; /* skies: narrowed on entry, as on PowerPC */
    s16 change = (s16)change_wide; /* skies: narrowed on entry, as on PowerPC */
    if (change != 0) {
        if (change < 0) {
            text_style_set_colour(0xFFA00000);
            text_queue_at_position(x, y, stat_decrease_mark);
            text_queue_number(x, y, (u16)-change, 0xC004);
        } else {
            text_style_set_colour(0xFF00A000);
            text_queue_at_position(x, y, stat_increase_mark);
            text_queue_number(x, y, change, 0xC004);
        }
    }
}

/* Signed per-stat differences at the stat positions. */
static inline void draw_changes(s16 *changes, int x_wide, int y_wide)
{
    s16 x = (s16)x_wide; /* skies: narrowed on entry, as on PowerPC */
    s16 y = (s16)y_wide; /* skies: narrowed on entry, as on PowerPC */
    s16 k;

    text_colour_stack_push();
    for (k = 0; k < 7; k++) {
        draw_stat_change(x + stat_positions_2434[k].x, y + stat_positions_2434[k].y, changes[k]);
    }
    text_colour_stack_pop(1);
}

static inline void draw_stat_changes(PartyStatus *status, int x_wide, int y_wide)
{
    s16 x = (s16)x_wide; /* skies: narrowed on entry, as on PowerPC */
    s16 y = (s16)y_wide; /* skies: narrowed on entry, as on PowerPC */
    s16 changes[7];

    changes[0] = status->next_68.values[0] - status->current_34.values[0];
    changes[1] = status->next_68.values[1] - status->current_34.values[1];
    changes[2] = status->next_68.values[2] - status->current_34.values[2];
    changes[3] = status->next_68.values[3] - status->current_34.values[3];
    changes[4] = status->next_68.values[4] - status->current_34.values[4];
    changes[5] = status->next_68.values[5] - status->current_34.values[5];
    changes[6] = status->next_68.values[6] - status->current_34.values[6];
    draw_changes(changes, x, y);
}

static inline void draw_weapon_stats(Stats *stats, int x_wide, int y_wide)
{
    s16 x = (s16)x_wide; /* skies: narrowed on entry, as on PowerPC */
    s16 y = (s16)y_wide; /* skies: narrowed on entry, as on PowerPC */
    text_queue_number(x + stat_columns_24A4[0][0], y, stats->values[0], 0xC004);
    text_queue_number(x + stat_columns_24A4[0][1], y, stats->values[3], 0xC004);
    text_queue_number(x + stat_columns_24A4[0][2], y, stats->values[5], 0xC004);
    text_queue_number(x + stat_columns_24A4[0][3], y, stats->values[6], 0xC001);
}

static inline void draw_armor_stats(Stats *stats, int x_wide, int y_wide)
{
    s16 x = (s16)x_wide; /* skies: narrowed on entry, as on PowerPC */
    s16 y = (s16)y_wide; /* skies: narrowed on entry, as on PowerPC */
    text_queue_number(x + stat_columns_24B4[0][0], y, stats->values[1], 0xC004);
    text_queue_number(x + stat_columns_24B4[0][1], y, stats->values[2], 0xC004);
    text_queue_number(x + stat_columns_24B4[0][2], y, stats->values[4], 0xC004);
    text_queue_number(x + stat_columns_24B4[0][3], y, stats->values[7], 0xC004);
}

/*
 * shop_stat_comparison_page: draws the shop screen's stat comparison page.
 *
 * Game: on Buy, for a piece of equipment, compares it with what each party member wears:
 *   per-stat differences in red ("-n") and green ("+n"), or the next-level values, and greys
 *   out (alpha 0.7) members who can't use it; for ship weapons and armour it shows the ship's
 *   columns instead, or a restriction label when there is no ship.
 * In: task (payload slot 0 the shop state, src/game/include/shop_state.h: party slots of 0x24 bytes
 *   with the member's name as a guest address; display mode +0x52; the per-member mode at
 *   +0x10 of the second block); the menu pool shop_panel_constants (cursor lists +0x764, stat
 *   positions +0x2434, colours +0x241C, stat columns +0x24A4/+0x24B4).
 * Out: nothing.
 * Side effects: draws the page; refreshes the per-member stat cache when the item changes
 *   (shop_preview_member_equipment); saves and restores the text scale and colour mode.
 * Confirmed: the first shop's Buy list (Erinn's, Pirate Isle) stopped on this unit's trap;
 *   once ported, Buy and Sell matched Dolphin over 14 captures (PR #88; docs/game/shops.md;
 *   docs/coverage.md "Trap units"; the development notes "Check config/units.json for trap
 *   units"). The red/green and next-level modes are read from code, not all seen in a run.
 */
void shop_stat_comparison_page(MenuTask *task)
{
    MenuPayload *p;
    f32 saved;
    Stats item;
    Stats ship;
    u32 i;

    p = task->payload_28;
    saved = text_style_get_depth();
    text_colour_stack_push();
    text_style_set_colour(0xFF201008);
    ((s32 (*)(void *, const MenuItem *, s32, f32 *, f32, f32, f32))menu_sprites_draw_run)(((u8 *)&menu_resource_root) + 8, HOST(menu_lists_0764[p->mode_52].items),
                menu_lists_0764[p->mode_52].count, &p->x_24, p->scale_00, 1.0f, 1.0f);
    ((void (*)(void *, const MenuItem *, s32, f32, f32, f32, f32 *, u16))menu_sprites_draw_placed_list)(((u8 *)&menu_resource_root) + 8, menu_items_0784, 1, p->scale_00, p->alpha_34, 1.0f,
                p->origin_2C, p->mode_52);
    text_style_set_depth(-27.5f + p->scale_00);
    text_queue_at_position(44.0f + p->x_24, 4.0f + p->y_28,
                item_data_row_or_blank(p->id_56));
    /* skies: language: the European executable (0x801B4178) starts the "Owned" label further
     * left in every language, so Spanish's "En posesión" clears the count (decision 0049). */
    text_queue_at_position((skies_language_european() ? 66.0f : 86.0f) + p->x_24, 31.0f + p->y_28,
                shop_panel_texts[6]);
    text_queue_number(206.0f + p->x_24, 31.0f + p->y_28,
                ((s8 (*)(s32))inventory_owned_count)((s16)p->id_56), 0xC002);

    switch (p->mode_52) {
    case 0:
        ((void (*)(MenuPayload *, f32 *, int, s32, s32, s16, f32))menu_draw_item_icon)(p, &p->x_24, (s16)p->id_56, -1, 0x12, 4, p->alpha_34);
        ((s32 (*)(Stats *, s32))shop_fill_equipment_stats)(&item, (s16)p->id_56);
        text_style_set_colour(0xFF201008);
        draw_stats(&item, p->x_24, 31.0f + p->y_28);
        if (p->id_56 != task->data_24->last_id_08) {
            task->data_24->last_id_08 = p->id_56;
            for (i = 0; i < SHOP_STATE(shop_screen_task)->count_35; i++) {
                shop_preview_member_equipment((s16)p->id_56, i);
            }
        }
        for (i = 0; i < SHOP_STATE(shop_screen_task)->count_35; i++) {
            switch (task->data_24->mode_10) {
            case 0:
                if (equipment_check_usable(SHOP_STATE(shop_screen_task)->party_38[i].member_04, (s16)p->id_56)) {
                    text_style_set_colour(0xFF201008);
                    text_queue_at_position(64.0f + p->x_24,
                                60.0f + p->y_28 + i * 25,
                                (char *)HOST(SHOP_STATE(shop_screen_task)->party_38[i].source_00));
                    if (((PartyStatus *)shop_screen_task->slots[1])[i].current_34.id == -1) {
                        draw_stat_changes(&((PartyStatus *)shop_screen_task->slots[1])[i], p->x_24,
                                          60.0f + p->y_28 + i * 25);
                    } else if (shop_row_has_equipped(p->id_56, i)) {
                        text_queue_at_position(288.0f + p->x_24,
                                    60.0f + p->y_28 + i * 25, shop_panel_texts[2]);
                    } else {
                        draw_stat_changes(&((PartyStatus *)shop_screen_task->slots[1])[i], p->x_24,
                                          60.0f + p->y_28 + i * 25);
                    }
                } else {
                    text_style_set_colour(0x40201008);
                    text_queue_at_position(64.0f + p->x_24,
                                60.0f + p->y_28 + i * 25,
                                (char *)HOST(SHOP_STATE(shop_screen_task)->party_38[i].source_00));
                    text_queue_at_position(288.0f + p->x_24,
                                60.0f + p->y_28 + i * 25, shop_panel_texts[1]);
                }
                break;
            case 1:
                if (equipment_check_usable(SHOP_STATE(shop_screen_task)->party_38[i].member_04, (s16)p->id_56)) {
                    text_style_set_colour(0xFF201008);
                    text_queue_at_position(64.0f + p->x_24,
                                60.0f + p->y_28 + i * 25,
                                (char *)HOST(SHOP_STATE(shop_screen_task)->party_38[i].source_00));
                    if (((PartyStatus *)shop_screen_task->slots[1])[i].current_34.id == -1) {
                        draw_next_stats(&((PartyStatus *)shop_screen_task->slots[1])[i].next_68,
                                        ((PartyStatus *)shop_screen_task->slots[1])[i].colors_4C, p->x_24,
                                        60.0f + p->y_28 + i * 25);
                    } else if (shop_row_has_equipped(p->id_56, i)) {
                        text_queue_at_position(288.0f + p->x_24,
                                    60.0f + p->y_28 + i * 25, shop_panel_texts[2]);
                    } else {
                        draw_next_stats(&((PartyStatus *)shop_screen_task->slots[1])[i].next_68,
                                        ((PartyStatus *)shop_screen_task->slots[1])[i].colors_4C, p->x_24,
                                        60.0f + p->y_28 + i * 25);
                    }
                } else {
                    text_style_set_colour(0x40201008);
                    text_queue_at_position(64.0f + p->x_24,
                                60.0f + p->y_28 + i * 25,
                                (char *)HOST(SHOP_STATE(shop_screen_task)->party_38[i].source_00));
                    text_queue_at_position(288.0f + p->x_24,
                                60.0f + p->y_28 + i * 25, shop_panel_texts[1]);
                }
                break;
            case 2:
                if (equipment_check_usable(SHOP_STATE(shop_screen_task)->party_38[i].member_04, (s16)p->id_56)) {
                    text_style_set_colour(0xFF201008);
                    ((void (*)(MenuPayload *, f32 *, int, s32, s32, s16, f32))menu_draw_item_icon)(p, &p->x_24, ((PartyStatus *)shop_screen_task->slots[1])[i].current_34.id, -1, 0x12,
                                60 + i * 25, p->alpha_34);
                    text_queue_at_position(44.0f + p->x_24,
                                60.0f + p->y_28 + i * 25,
                                item_data_row_or_blank(((PartyStatus *)shop_screen_task->slots[1])[i].current_34.id));
                    if (shop_row_has_equipped(p->id_56, i)) {
                        text_queue_at_position(44.0f + p->x_24,
                                    60.0f + p->y_28 + i * 25,
                                    item_data_row_or_blank(((PartyStatus *)shop_screen_task->slots[1])[i].current_34.id));
                        text_queue_at_position(288.0f + p->x_24,
                                    60.0f + p->y_28 + i * 25, shop_panel_texts[2]);
                    } else {
                        ((s32 (*)(Stats *, s32))shop_fill_equipment_stats)(&item, ((PartyStatus *)shop_screen_task->slots[1])[i].current_34.id);
                        text_style_set_colour(0xFF201008);
                        draw_stats(&item, p->x_24, 60.0f + p->y_28 + i * 25);
                    }
                } else {
                    text_style_set_colour(0x40201008);
                    text_queue_at_position(44.0f + p->x_24,
                                60.0f + p->y_28 + i * 25,
                                item_data_row_or_blank(((PartyStatus *)shop_screen_task->slots[1])[i].current_34.id));
                    ((void (*)(MenuPayload *, f32 *, int, s32, s32, s16, f32))menu_draw_item_icon)(p, &p->x_24, ((PartyStatus *)shop_screen_task->slots[1])[i].current_34.id, -1, 0x12,
                                60 + i * 25, 0.7 * p->alpha_34);
                    text_queue_at_position(288.0f + p->x_24,
                                60.0f + p->y_28 + i * 25, shop_panel_texts[1]);
                }
                break;
            }
        }
        break;
    case 2:
        text_style_set_colour(0xFF201008);
        ((s32 (*)(Stats *, int))shop_fill_ship_part_stats)(&ship, (s16)p->id_56);
        draw_weapon_stats(&ship, p->x_24, 31.0f + p->y_28);
        ((void (*)(MenuPayload *, f32 *, int, s32, s32, s16, f32))menu_draw_item_icon)(p, &p->x_24, (s16)p->id_56, -1, 0x10, 4, p->alpha_34);
        if (is_restricted()) {
            text_queue_at_position(64.0f + p->x_24, 60.0f + p->y_28,
                        shop_panel_texts[10]);
        } else {
            switch (task->data_24->mode_10) {
            case 0:
                shop_draw_ship_cannon_rows(task);
                break;
            case 1:
                shop_draw_ship_cannon_stat_rows(task);
                break;
            }
        }
        break;
    case 1:
        text_style_set_colour(0xFF201008);
        ((s32 (*)(Stats *, int))shop_fill_ship_part_stats)(&ship, (s16)p->id_56);
        draw_armor_stats(&ship, p->x_24, 31.0f + p->y_28);
        ((void (*)(MenuPayload *, f32 *, int, s32, s32, s16, f32))menu_draw_item_icon)(p, &p->x_24, (s16)p->id_56, -1, 0x10, 4, p->alpha_34);
        if (is_restricted()) {
            text_queue_at_position(64.0f + p->x_24, 60.0f + p->y_28,
                        shop_panel_texts[10]);
        } else {
            switch (task->data_24->mode_10) {
            case 0:
                shop_draw_ship_accessory_rows(task);
                break;
            case 1:
                shop_draw_comparison_slots(task);
                break;
            }
        }
        break;
    case 3:
        ((void (*)(MenuPayload *, f32 *, int, s32, s32, s16, f32))menu_draw_item_icon)(p, &p->x_24, (s16)p->id_56, -1, 0x10, 4, p->alpha_34);
        break;
    }
    text_colour_stack_pop(1);
    text_style_set_depth(saved);
}

/* --- 0x801B42F8: draw the equipment comparison screen's three slots --- */

/*
 * Departure from the decomp: shop_stat_comparison_page calls it with its own task (MenuTask{pad 0x24; data_24;
 * payload_28}), a task with the host header (task.h) whose window record is slot 1
 * (retail +0x28, host +0x30). The decomp declared `u8 pad[0x28]; Payload *`, which on
 * the host is slot 0 (+0x28), the menu's data block: the position, alpha and selected
 * id were read from it. Its siblings shop_draw_ship_accessory_rows, shop_draw_ship_cannon_stat_rows and shop_draw_ship_cannon_rows declare
 * `pad 0x24; data; payload` and already read slot 1.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008; Decision 0012.
 *
 * Updates the three slots' stats for the selected id (shop_preview_ship_part), then for each of
 * the ids at halfwords 0x85..0x87 of shop_screen_task's slot 0 draws the marker text
 * shop_panel_texts[2] when it is the selected id, else its four stats (slot 1, rows of
 * 0xA8 bytes from +0x2E8), then its name (item_data_row) and icon (menu_draw_item_icon); an
 * empty slot draws shop_panel_texts[0] and its stats.
 *
 * The callees are declared with their definitions' parameter lists; the values the
 * decomp passed through s16 prototypes are narrowed at the call, as the PowerPC caller
 * did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

/* The menu's window record (task slot 1); scalars only. */

/* The shop task: its data is slot 0 (host +0x28), its rows slot 1 (host +0x30). */

/* IDs occupy the first short of each ten-byte row in the current task. */
static inline s16 get_id(s32 index)
{
    return ((s16 *)((u8 *)SHOP_STATE(shop_screen_task)))[index];
}

static inline void draw_values(ShopDrawComparisonSlotsPayload *p, s32 i)
{
    s16 x;
    s32 y;
    ShopDrawComparisonSlotsRow *row;

    x = p->x_24;
    y = (s32)(60.0f + p->y_28 + (f32)(i * 24));
    row = (ShopDrawComparisonSlotsRow *)(((u8 *)shop_screen_task->slots[1]) + i * 0xA8 + 0x2E8);
    text_queue_number((s16)(x + ((const s16 *)&ship_item_stat_offsets)[0]), y, row->value_08, 0xC004);
    text_queue_number((s16)(x + ((const s16 *)&ship_item_stat_offsets)[1]), y, row->value_0A, 0xC004);
    text_queue_number((s16)(x + ((const s16 *)&ship_item_stat_offsets)[2]), y, row->value_0E, 0xC004);
    text_queue_number((s16)(x + ((const s16 *)&ship_item_stat_offsets)[3]), y, row->value_14, 0xC004);
}

void shop_draw_comparison_slots(SkiesTask *owner)
{
    ShopDrawComparisonSlotsPayload *p = owner->slots[1]; /* skies: slot 1, host +0x30 (task.h) */
    s32 i;
    s16 id;

    for (i = 0; i < 3; i++) {
        shop_preview_ship_part((s16)p->selector_56, (u16)i);
    }
    for (i = 0; i < 3; i++) {
        id = get_id(i + 0x85);
        if (id != -1) {
            if (id == p->selector_56) {
                text_style_set_colour(0x40201008);
                text_queue_at_position((s32)(260.0f + p->x_24), (s32)(60.0f + p->y_28 + (f32)(i * 25)), shop_panel_texts[2]);
            } else {
                text_style_set_colour(0xFF201008);
                draw_values(p, i);
            }
            text_queue_at_position((s32)(44.0f + p->x_24), (s32)(60.0f + p->y_28 + (f32)(i * 25)),
                        item_data_row(get_id(i + 0x85)));
            menu_draw_item_icon(p, &p->x_24, get_id(i + 0x85), -1, 16, (s16)(60 + i * 25), p->alpha_34);
        } else {
            text_style_set_colour(0xFF201008);
            text_queue_at_position((s32)(44.0f + p->x_24), (s32)(60.0f + p->y_28 + (f32)(i * 25)), shop_panel_texts[0]);
            draw_values(p, i);
        }
    }
}

/* --- 0x801B46EC: draw the ship's three accessory rows --- */

/* IDs occupy the first short of each ten-byte row in the current task. */
static inline s16 shop_draw_ship_accessory_rows_get_id(int index)
{
    return ((s16 *)((u8 *)SHOP_STATE(shop_screen_task)))[index];
}

/*
 * shop_draw_ship_accessory_rows: draw the ship's three accessory rows.
 *
 * Game: the shop's ship page: one row per accessory slot with the fitted accessory's icon and
 *   name, or the empty label; beside it the stat changes the candidate would bring, or a mark
 *   when the slot already holds the candidate.
 * In: task (the panel: position, the candidate id, the fade). Reads the three accessory ids of the
 *   shop state.
 * Out: none.
 * Side effects: queues text and icons.
 * Confirmed: read from the code and the decompiled source; not traced
 *   in a run
 */
void shop_draw_ship_accessory_rows(SkiesTask *task)
{
    Payload *p = ((Payload *)task->slots[1]);
    int i;
    s16 id;

    for (i = 0; i < 3; i++) {
        id = shop_draw_ship_accessory_rows_get_id(i + 0x85);
        if (id != -1) {
            if (id == p->selector) {
                text_style_set_colour(0x40201008);
                text_queue_at_position((int)(260.0f + p->x),
                            (int)(60.0f + p->y + (float)(i * 25)),
                            shop_panel_texts[2]);
            } else {
                text_style_set_colour(0xFF201008);
                shop_draw_ship_part_deltas((int)p->x,
                    (int)(60.0f + p->y + (float)(i * 24)),
                    p->selector, (u16)shop_draw_ship_accessory_rows_get_id(i + 0x85));
            }
            text_queue_at_position((int)(44.0f + p->x),
                        (int)(60.0f + p->y + (float)(i * 25)),
                        item_data_row(shop_draw_ship_accessory_rows_get_id(i + 0x85)));
            ((void (*)(Payload *, float *, int, int, int, s16, float))menu_draw_item_icon)(p, &p->x, shop_draw_ship_accessory_rows_get_id(i + 0x85), -1, 16,
                        (s16)(60 + i * 25), p->alpha);
        } else {
            text_style_set_colour(0xFF201008);
            text_queue_at_position((int)(44.0f + p->x),
                        (int)(60.0f + p->y + (float)(i * 25)),
                        shop_panel_texts[0]);
            shop_draw_ship_part_deltas((int)p->x,
                (int)(60.0f + p->y + (float)(i * 24)),
                p->selector, (u16)shop_draw_ship_accessory_rows_get_id(i + 0x85));
        }
    }
}

/* --- 0x801B49B0: draw the ship's four cannon rows with their stats --- */

/* IDs occupy the first short of each ten-byte row in the current task. */
static inline s16 shop_draw_ship_cannon_stat_rows_get_id(int index)
{
    return ((s16 *)((u8 *)SHOP_STATE(shop_screen_task)))[index];
}

static inline void shop_draw_ship_cannon_stat_rows_draw_stats(ShopDrawShipCannonStatRowsStats *stats, int x_wide, int y)
{ s16 x = (s16)x_wide; /* skies: narrowed on entry, as on PowerPC */
    ((void (*)(int, int, int, int))text_queue_number)((s16)(x + ship_part_stat_offsets[0][0]), y, stats->values[0], 0xC004);
    ((void (*)(int, int, int, int))text_queue_number)((s16)(x + ship_part_stat_offsets[0][1]), y, stats->values[3], 0xC004);
    ((void (*)(int, int, int, int))text_queue_number)((s16)(x + ship_part_stat_offsets[0][2]), y, stats->values[5], 0xC004);
    ((void (*)(int, int, int, int))text_queue_number)((s16)(x + ship_part_stat_offsets[0][3]), y, stats->values[6], 0xC001);
}

/*
 * shop_draw_ship_cannon_stat_rows: draw the ship's four cannon rows with their stats.
 *
 * Game: the shop's ship page for a cannon: previews the candidate in each of the four cannon slots
 *   (shop_preview_ship_part), then draws each slot's cannon with four of its numbers, or dimmed with a label
 *   when the slot cannot take the candidate or already holds it.
 * In: task (the panel).
 * Out: none.
 * Side effects: runs the previews; queues text and icons.
 * Confirmed: read from the code and the decompiled source; not traced
 *   in a run
 */
void shop_draw_ship_cannon_stat_rows(SkiesTask *task)
{
    ShopDrawShipCannonStatRowsPayload *p = ((ShopDrawShipCannonStatRowsPayload *)task->slots[1]);
    int i;
    int label;
    u32 color;
    float alpha;

    for (i = 0; i < 4; i++) {
        ((void (*)(s32, int))shop_preview_ship_part)((s16)p->selector, (u16)i);
    }
    for (i = 0; i < 4; i++) {
        switch (ship_slot_part_status((s16)i, (s16)p->selector)) {
        case 0:
            color = 0xFF201008;
            label = -1;
            alpha = p->alpha;
            text_style_set_colour(color);
            shop_draw_ship_cannon_stat_rows_draw_stats(&((ShopDrawShipCannonStatRowsPayload *)shop_screen_task->slots[1])->stats[i], (s16)p->x,
                       (int)(60.0f + p->y + (float)(i * 24)));
            break;
        case 1:
            color = 0x40201008;
            label = 2;
            alpha = 0.7f * p->alpha;
            break;
        case 2:
            color = 0x40201008;
            label = 1;
            alpha = 0.7f * p->alpha;
            break;
        }
        text_style_set_colour(color);
        ((void (*)(ShopDrawShipCannonStatRowsPayload *, float *, int, int, int, s16, float))menu_draw_item_icon)(p, &p->x, shop_draw_ship_cannon_stat_rows_get_id(i * 5 + 0x6C), -1, 16,
                    (s16)(60 + i * 25), alpha);
        text_queue_at_position((int)(44.0f + p->x),
                    (int)(60.0f + p->y + (float)(i * 25)),
                    item_data_row(shop_draw_ship_cannon_stat_rows_get_id(i * 5 + 0x6C)));
        if (label != -1) {
            text_queue_at_position((int)(236.0f + p->x),
                        (int)(60.0f + p->y + (float)(i * 25)),
                        shop_panel_texts[label]);
        }
    }
}

/* --- 0x801B4CF0: draw the ship's four cannon rows --- */

/* IDs occupy the first short of each ten-byte row in the current task. */
static inline s16 shop_draw_ship_cannon_rows_get_id(int index)
{
    return ((s16 *)((u8 *)SHOP_STATE(shop_screen_task)))[index];
}

/*
 * shop_draw_ship_cannon_rows: draw the ship's four cannon rows.
 *
 * Game: as shop_draw_ship_cannon_stat_rows, but beside each usable slot it draws the stat changes (shop_draw_ship_part_deltas)
 *   instead of the numbers.
 * In: task (the panel).
 * Out: none.
 * Side effects: queues text and icons.
 * Confirmed: read from the code and the decompiled source; not traced
 *   in a run
 */
void shop_draw_ship_cannon_rows(SkiesTask *task)
{
    Payload *p = ((Payload *)task->slots[1]);
    int i;
    int label;
    u32 color;
    float alpha;

    for (i = 0; i < 4; i++) {
        switch (ship_slot_part_status((s16)i, (s16)p->selector)) {
        case 0:
            color = 0xFF201008;
            label = -1;
            alpha = p->alpha;
            shop_draw_ship_part_deltas((int)p->x,
                (int)(60.0f + p->y + (float)(i * 24)),
                p->selector, (u16)shop_draw_ship_cannon_rows_get_id(i * 5 + 0x6C));
            break;
        case 1:
            color = 0x40201008;
            label = 2;
            alpha = 0.7f * p->alpha;
            break;
        case 2:
            color = 0x40201008;
            label = 1;
            alpha = 0.7f * p->alpha;
            break;
        }
        text_style_set_colour(color);
        ((void (*)(Payload *, float *, int, int, int, s16, float))menu_draw_item_icon)(p, &p->x, shop_draw_ship_cannon_rows_get_id(i * 5 + 0x6C), -1, 16,
                    (s16)(60 + i * 25), alpha);
        text_queue_at_position((int)(44.0f + p->x),
                    (int)(60.0f + p->y + (float)(i * 25)),
                    item_data_row(shop_draw_ship_cannon_rows_get_id(i * 5 + 0x6C)));
        if (label != -1) {
            text_queue_at_position((int)(236.0f + p->x),
                        (int)(60.0f + p->y + (float)(i * 25)),
                        shop_panel_texts[label]);
        }
    }
}

/* --- 0x801B4F78: draw the stat changes between two ship parts --- */

static inline void draw_delta(int x_wide, s32 offset, s32 y, int delta_wide, s32 format)
{ s16 x = (s16)x_wide; s16 delta = (s16)delta_wide; /* skies: narrowed on entry, as on PowerPC */
    if (delta != 0) {
        if (delta < 0) {
            text_style_set_colour(0xFFA00000);
            ((void (*)(s16, s32, const char *))text_queue_at_position)(x + offset, y, stat_decrease_mark);
            ((void (*)(int, s32, s32, s32))text_queue_number)((s16)(x + offset), y, (u16)-delta, format);
        } else {
            text_style_set_colour(0xFF00A000);
            ((void (*)(s16, s32, const char *))text_queue_at_position)(x + offset, y, stat_increase_mark);
            ((void (*)(int, s32, s32, s32))text_queue_number)((s16)(x + offset), y, delta, format);
        }
    }
}

/*
 * shop_draw_ship_part_deltas: draw the stat changes between two ship parts.
 *
 * Game: the red minus and green plus numbers beside a ship slot: four differences for a cannon,
 *   four for an accessory.
 * In: x, y, current (the fitted part), candidate.
 * Out: none.
 * Side effects: fills two stat records (shop_fill_ship_part_stats) and queues the non-zero differences.
 * Confirmed: read from the code and the decompiled source; not traced
 *   in a run
 */
void shop_draw_ship_part_deltas(s32 x, s32 y, int current_wide, int candidate_wide)
{ s16 current = (s16)current_wide; s16 candidate = (s16)candidate_wide; /* skies: narrowed on entry, as on PowerPC */
    ShopDrawShipPartDeltasStats after;
    ShopDrawShipPartDeltasStats before;
    s16 delta_0;
    s16 delta_1;
    s16 delta_2;
    s16 delta_3;
    s16 delta_4;
    s16 delta_5;
    s16 delta_6;
    s16 delta_7;
    s32 kind;
    s32 id;

    id = current;
    shop_fill_ship_part_stats(&before, id);
    shop_fill_ship_part_stats(&after, candidate);
    delta_0 = before.values_06[0] - after.values_06[0];
    delta_1 = before.values_06[1] - after.values_06[1];
    delta_2 = before.values_06[2] - after.values_06[2];
    delta_3 = before.values_06[3] - after.values_06[3];
    delta_4 = before.values_06[4] - after.values_06[4];
    delta_5 = after.values_06[5] - before.values_06[5];
    delta_6 = before.values_06[6] - after.values_06[6];
    delta_7 = before.values_06[7] - after.values_06[7];
    text_colour_stack_push();
    kind = item_category(id);
    switch (kind) {
    case 5:
        draw_delta(x, 0xF0, y, delta_0, 0xC004);
        draw_delta(x, 0x126, y, delta_3, 0xC004);
        draw_delta(x, 0x15C, y, delta_5, 0xC004);
        draw_delta(x, 0x1A4, y, delta_6, 0xC002);
        break;
    case 6:
        draw_delta(x, 0xF0, y, delta_1, 0xC004);
        draw_delta(x, 0x126, y, delta_2, 0xC004);
        draw_delta(x, 0x15C, y, delta_4, 0xC004);
        draw_delta(x, 0x192, y, delta_7, 0xC004);
        break;
    }
    text_colour_stack_pop(1);
}

/* --- 0x801B54D4: create the stat comparison window --- */

/*
 * shop_stat_comparison_create: create the stat comparison window.
 *
 * Game: opens the stat comparison window, empty until an item is set (shop_stat_comparison_set_item).
 * In: parent.
 * Out: the new task.
 * Side effects: creates a task after the parent with shop_stat_comparison_task as its function, allocates its
 *   records (0x58, two of 0x6C and 0x9C bytes) and seeds the panel's position, target and depth.
 * Confirmed: read from the code and the decompiled source; not traced
 *   in a run
 */
ShopStatComparisonCreateTask *shop_stat_comparison_create(ShopStatComparisonCreateTask *parent) {
    ShopStatComparisonCreateTask *task;

    task = task_create_after_parent(parent, shop_stat_comparison_task);
    task->payload24 = arena_allocate_counted_flagged_list0(1, 0x58);
    task->payload28 = arena_allocate_counted_flagged_list0(1, 0x6c);
    task->payload2c = arena_allocate_counted_flagged_list0(1, 0x6c);
    task->payload3c = arena_allocate_counted_flagged_list0(1, 0x9c);

    task->payload24->mode = 0;
    task->payload24->field_04 = 0;
    task->payload2c->field_54 = 0;
    task->payload28->field_54 = 0;
    task->payload2c->field_52 = 4;
    task->payload28->field_52 = 4;
    task->payload28->field_00 = -4700.0f;
    task->payload2c->field_00 = -4750.0f;
    task->payload2c->field_40 = 0;
    task->payload28->field_40 = 0;
    task->payload2c->field_34 = 1.0f;
    task->payload2c->field_38 = 1.0f;
    task->payload28->field_34 = 1.0f;
    task->payload28->field_38 = 1.0f;
    task->payload2c->field_04 = -624.0f;
    task->payload2c->field_0c = -624.0f;
    task->payload28->field_04 = -624.0f;
    task->payload28->field_0c = -624.0f;
    task->payload2c->field_08 = 212.0f;
    task->payload2c->field_10 = 212.0f;
    task->payload28->field_08 = 212.0f;
    task->payload28->field_10 = 212.0f;
    panel_record_reset_to_lower(task->payload28);

    task->payload24->field_08 = -1;
    task->payload24->field_0c = 0;
    task->payload24->field_10 = 0;

    return task;
}

/* --- 0x801B5644: point the shop item-detail window at an item --- */

/*
 * Departure from the decomp: the widget is a task with the host header (task.h), and its window record is
 * in slot 1 (retail +0x28, host +0x30), where shop_stat_comparison_create puts it and the shop menu
 * (src/game/menus/fn_801A6BDC.c, ShopWidget frame_28) reads it. The decomp declared
 * `char pad[0x28]; Payload *`, which on the host is slot 0 (+0x28), the widget's mode
 * block: the transition and the category and item went there.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009.
 *
 * Starts the window's two transitions (panel_record_start_transition, panel_record_set_animation_state), resets its scale, and
 * stores the item's category (from item_category's class: 0-2 -> 0, 6 -> 1, 5 -> 2,
 * 3/4/7 -> 3, else 4) at +0x52 and the item at +0x56.
 *
 * Its 16-bit parameter is taken as int and narrowed on entry, as the PowerPC callee did
 * (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

/*
 * shop_point_detail_window_at_item: points the shop's item-detail window at an item and starts its transitions.
 *
 * Game: inferred the panel under the shop list that shows the selected item's name, count and
 *   description (docs/game/shops.md).
 * In: self, the detail widget task (window record in slot 1); value_wide, the item id (s16).
 * Out: nothing.
 * Side effects: starts the window's two transitions (panel_record_start_transition, panel_record_set_animation_state), resets its
 *   scale, stores the item's category (from item_category's class) at +0x52 and the item at +0x56.
 * Confirmed: the decomp read the window from slot 0 (the mode block); found by the byte-order
 *   sweep, fixed in PR #43. Read from code.
 */
void shop_point_detail_window_at_item(SkiesTask *self, int value_wide) {
    u16 value = (u16)value_wide; /* skies: narrowed on entry, as on PowerPC (decision 0013) */
    u8 *window = self->slots[1]; /* skies: slot 1, host +0x30 (task.h) */
    u8 category;

    panel_record_start_transition(window, 6, -1, -8.0f);
    panel_record_set_animation_state(window, 0xF, 0);
    *(f32 *)(window + 0x00) = -4700.0f;

    switch ((s16)((s32 (*)(s16))item_category)((s16)value)) {
    case 0:
    case 1:
    case 2:
        category = 0;
        break;
    case 5:
        category = 2;
        break;
    case 6:
        category = 1;
        break;
    case 3:
    case 4:
    case 7:
        category = 3;
        break;
    default:
        category = 4;
        break;
    }

    *(u16 *)(window + 0x52) = category;
    *(u16 *)(window + 0x56) = value;
}

/* --- 0x801B571C: point the stat comparison window at an item --- */

/*
 * shop_stat_comparison_set_item: point the stat comparison window at an item.
 *
 * Game: when the cursor moves to another item the comparison window changes kind: 0 equipment, 1
 *   ship accessory, 2 ship cannon, 3 items, 4 nothing.
 * In: self (the window task), value (the item id).
 * Out: none.
 * Side effects: restarts the panel's animation if one is running, resets the page when the kind
 *   changes, stores the kind and the id.
 * Confirmed: read from the code and the decompiled source; not traced
 *   in a run
 */
void shop_stat_comparison_set_item(ShopStatComparisonSetItemState *self, int value_wide) { u16 value = (u16)value_wide; /* skies: narrowed on entry, as on PowerPC */
    u8 category;

    if (panel_record_is_animating(self->payload28) != 0) {
        panel_record_finish_animation(self->payload28);
    }

    switch (((s16 (*)(int))item_category)((s16)value)) {
    case 0:
    case 1:
    case 2:
        category = 0;
        break;
    case 5:
        category = 2;
        break;
    case 6:
        category = 1;
        break;
    case 3:
    case 4:
    case 7:
        category = 3;
        break;
    default:
        category = 4;
        break;
    }

    if (self->payload28->field_52 != category) {
        self->payload24->field_10 = 0;
    }

    switch (((s16 (*)(int))item_category)((s16)value)) {
    case 0:
    case 1:
    case 2:
        category = 0;
        break;
    case 5:
        category = 2;
        break;
    case 6:
        category = 1;
        break;
    case 3:
    case 4:
    case 7:
        category = 3;
        break;
    default:
        category = 4;
        break;
    }

    self->payload28->field_52 = category;
    self->payload28->field_56 = value;
}

/* --- 0x801B5868: the comparison kind of an item --- */

/*
 * shop_comparison_kind: the comparison kind of an item.
 *
 * Game: which comparison an item gets: 0 weapons, armor and accessories; 1 ship accessories; 2
 *   ship cannons; 3 items, key items and ship items; 4 anything else.
 * In: value (the item id).
 * Out: the kind.
 * Side effects: none.
 * Confirmed: read from the code and the decompiled source; not traced
 *   in a run
 */
s32 shop_comparison_kind(int value_wide) { s16 value = (s16)value_wide; /* skies: narrowed on entry, as on PowerPC */
    switch ((s16)item_category(value)) {
    case 0:
    case 1:
    case 2:
        return 0;
    case 5:
        return 2;
    case 6:
        return 1;
    case 3:
    case 4:
    case 7:
        return 3;
    default:
        return 4;
    }
}

/* --- 0x801B58E0: paged item-list window task --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */

static inline void draw_window_cursor(ShopPagedItemListTaskTask *self)
{
    char *frame;
    ShopPagedItemListTaskWindow *window;
    ShopPagedItemListTaskCursor *cursor;
        panel_record_step(self->window_28);
        frame = ((char *)&menu_resource_root) + 8;
        ((s32 (*)(void *, void *, s32, void *, f32, f32, f32))menu_sprites_draw_run)(frame, discovery_list_window_sprites, 4, &self->window_28->x_04,
                    self->window_28->depth_00, 1.0f, 1.0f);
        cursor = self->cursor_30;
        window = self->window_28;
        if ((cursor->flags_1F & 1) && cursor->frame_1E != 0xFF) {
            f32 scale = 0.0f;

            if (cursor->flags_1F & 2) {
                cursor->x_00 = window->x_04 + cursor->offset_x_08;
                cursor->y_04 = window->y_08 + cursor->offset_y_0C;
                cursor->scale_10 = 0.3f * angle_cosine_16bit(cursor->phase_14) + 1.0f;
                cursor->phase_14 += 0x800;
                scale = cursor->scale_10;
            }
            menu_sprites_draw_placed_list(frame, shop_list_cursor_sprite, 1, window->depth_00, scale, 1.0f,
                        cursor, cursor->frame_1E);
        }
}

/*
 * shop_paged_item_list_task: the shop's paged item list.
 *
 * Game: the Buy list at the top right: its window, the page's rows and the page marker over
 *   it.
 * In: self (the list task).
 * Out: nothing.
 * Side effects: steps the panel record and draws the window and the current page (and the
 *   anchor marker); state 0xFF sets the kill flag.
 *   With --widescreen it is drawn at the wide frame's right side: the Buy list at the top
 *   right, with its page marker (skies_widescreen_pin; port only, off by default).
 * Confirmed: read from the code and the decompiled source; the
 *   right pin from captures of Erinn's shop (Buy and Sell; shop replay 3540-4690)
 *   at 4:3, 16:9, 21:9 and 32:9 (2026-11-24, docs/widescreen.md).
 */
void shop_paged_item_list_task(ShopPagedItemListTaskTask *self)
{
    const int skies_pin = skies_widescreen_pin(SKIES_PIN_RIGHT); /* skies: --widescreen edge pin */
    f32 saved;
    u32 i;
    ShopPagedItemListTaskItem *item;
    ShopPagedItemListTaskWindow *text;

    if (reset_in_progress != 0) {
        self->state_19 = 0xFF;
    }
    switch (self->state_19) {
    case 0:
    case 0xFE:
        if (self->mode_24->mode_00 == 1) {
            break;
        }
        draw_window_cursor(self);
        self->anchor_38->x = self->window_28->x_04;
        self->anchor_38->y = self->window_28->y_08;
        menu_panel_draw_anchor_marker(self);
        saved = text_style_get_depth();
        text_colour_stack_push();
        text_style_set_colour(0xFF201008);
        text_style_set_depth(-27.5f + self->window_28->depth_00);
        item = ((ShopPagedItemListTaskList *)shop_screen_task->slots[2])->items_08[self->cursor_30->page_18];
        for (i = 0; i < 6; i++) {
            if (item->id_02 != -1) {
                if (item->disabled_00 == 0) {
                    text_style_set_colour(0xFF201008);
                } else {
                    text_style_set_colour(0x40201008);
                }
                menu_draw_item_icon(self->window_28, &self->window_28->x_04, item->id_02, -1, 16, (s16)(i * 24 + 12),
                            item->disabled_00 == 0 ? 1.0f : 0.6f);
                if (item->id_02 != -1) {
                    text = self->window_28;
                    text_queue_at_position((s32)(42.0f + (text->x_04 + text->width_1C)),
                                (s32)(12.0f + (text->y_08 - text->height_20) + (f32)(i * 24)),
                                item_data_row(item->id_02));
                }
                text = self->window_28;
                text_queue_number((s32)(236.0f + (text->x_04 + text->width_1C)),
                            (s32)(12.0f + (text->y_08 - text->height_20) + (f32)(i * 24)),
                            (u16)item_base_price(item->id_02), 0xC008);
            }
            item++;
        }
        text_colour_stack_pop(1);
        text_style_set_depth(saved);
        break;
    case 0xFF:
        panel_record_empty_stub(self);
        self->flags_18 |= 0x40;
        break;
    }
    skies_widescreen_pin(skies_pin);
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x801B5C4C: create a shop selection panel --- */

/*
 * Departure from the decomp: the task
 * header is the host SkiesTask (task.h). The decomp's retail header (next +0x04, size
 * +0x10, index +0x14 as words) put the flags at host +0x28 and slots 0..5 at
 * +0x38..+0x60, the last over the scheduler's size and index words, while shop_paged_item_list_task
 * reads slot k at host +0x28 + 8k; here they are there.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009.
 *
 * Creates an shop_paged_item_list_task task under the parent with its mode (0x58), window (0x6C),
 * cursor (0x20) and anchor (0x18) blocks in slots 0, 1, 3 and 5, clears its selection
 * state and lays out the window (panel_record_reset_to_lower).
 */

/* The task header (task.h): flags +0x18, slot k at host +0x28 + 8k. */

/*
 * shop_create_selection_panel: creates a shop selection panel task (callback shop_paged_item_list_task).
 *
 * Game: inferred a paged item-list window of the shop screen (shop_paged_item_list_task draws six rows with
 *   icon, name and count); not confirmed in a run.
 * In: parent, the task to create it under.
 * Out: the new task.
 * Side effects: allocates its mode (0x58), window (0x6C), cursor (0x20) and anchor (0x18)
 *   blocks into slots 0, 1, 3 and 5, clears the selection state and lays out the window
 *   (panel_record_reset_to_lower).
 * Confirmed: the two-width layout pass found the decomp writing these slots over the
 *   scheduler's words; override since the milestone 2
 *   import (PR #44). Read from code.
 */
ShopCreateItemListPanelTask *shop_create_selection_panel(ShopCreateItemListPanelTask *parent) {
    ShopCreateItemListPanelTask *task;

    task = task_create_after_parent(parent, shop_paged_item_list_task);
    task->payload24 = arena_allocate_counted_flagged_list0(1, 0x58);
    task->payload28 = arena_allocate_counted_flagged_list0(1, 0x6c);
    task->payload30 = arena_allocate_counted_flagged_list0(1, 0x20);
    task->payload38 = arena_allocate_counted_flagged_list0(1, 0x18);
    task->field_2c = 0;
    task->payload38->field_08 = 0;
    task->payload38->field_0a = 0;
    task->payload30->field_1e = 0;
    task->payload30->field_1f = 3;
    task->payload28->field_40 = 0;
    task->payload24->mode = 0;
    task->payload28->field_04 = 648.0f;
    task->payload28->field_0c = 648.0f;
    task->payload28->field_08 = 38.0f;
    task->payload28->field_10 = 38.0f;
    task->payload28->field_1c = 0.0f;
    task->payload28->field_20 = 0.0f;
    task->payload28->field_38 = 1.0f;
    task->payload28->field_34 = 1.0f;
    task->payload28->field_00 = -4500.0f;
    panel_record_reset_to_lower(task->payload28);

    return task;
}

/* --- 0x801B5D68: animate and draw a menu panel's anchor marker --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */

void menu_panel_draw_anchor_marker(MenuPanelDrawAnchorMarkerTask *self) {
    if (self->payload38 == 0) {
        return;
    }

    switch (self->payload38->field_0a) {
    case 0:
        self->payload38->field_10 = 0;
        self->payload38->field_0c = 0;
        self->payload38->field_14 = 1.0f;
        return;
    case 1:
        self->payload38->field_14 = 1.0f;
        self->payload38->field_0a = 2;
        self->payload38->field_0c = 0;
    case 2:
        if (menu_anchor_marker_lists[self->payload38->field_08].field_06 != 0) {
            self->payload38->field_14 = 1.0f -
                0.7f * angle_sine_16bit(self->payload38->field_0c);
            self->payload38->field_0c += 0x400;
            self->payload38->field_0c &= 0x7f00;
        }

        menu_sprites_draw_run(
            ((char *)&menu_resource_root) + 8,
            menu_anchor_marker_lists[self->payload38->field_08].field_00,
            (void *)2,
            self->payload38,
            -32.5f + self->payload28->field_00,
            1.0f,
            self->payload38->field_14);
    default:
        return;
    }
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x801B5EA8: draw the equipment detail window --- */

/*
 * shop_equipment_detail_window_task: draw the equipment detail window.
 *
 * Game: a window with the detail text of a piece of equipment (shop_draw_equipment_detail_text).
 * In: self (the window task: mode record at +0x24, panel record at +0x28). States 0 and 0xFE draw
 *   unless the mode is 1; state 0xFF ends the task.
 * Out: none.
 * Side effects: steps the panel record (panel_record_step) and queues the window's sprites and text; on
 *   state 0xFF sets task flag 0x40.
 * Confirmed: read from the code and the decompiled source; not traced
 *   in a run
 */
void shop_equipment_detail_window_task(ShopEquipmentDetailWindowTaskTask *self) {
    f32 saved;

    switch (self->state19) {
    case 0:
    case 0xfe:
        if (self->payload24->mode == 1) {
            break;
        }

        panel_record_step(self->payload28);
        menu_sprites_draw_run(
            ((char *)&menu_resource_root) + 8,
            shop_text_window_sprites,
            (void *)2,
            &self->payload28->field_04,
            self->payload28->field_00,
            1.0f,
            1.0f);

        saved = text_style_get_depth();
        text_colour_stack_push();
        text_style_set_colour(0xff201008);
        shop_draw_equipment_detail_text(self);
        text_style_set_depth(-27.5f + self->payload28->field_00);
        text_colour_stack_pop(1);
        text_style_set_depth(saved);
        break;
    case 0xff:
        panel_record_empty_stub(self);
        self->flags18 |= 0x40;
        break;
    }
}

/* --- 0x801B5FA8: draw a shop text window --- */

/*
 * shop_text_window_task: draw a shop text window.
 *
 * Game: a plain window with an optional line of text.
 * In: self (the window task: mode record at +0x24, panel record at +0x28). States 0 and 0xFE draw
 *   unless the mode is 1; state 0xFF ends the task.
 * Out: none.
 * Side effects: steps the panel record (panel_record_step) and queues the window's sprites and text; on
 *   state 0xFF sets task flag 0x40. With --widescreen the shop's description box, which runs
 *   from near the left edge off the right one at 4:3, spans the wide frame's bottom and its
 *   text moves with the box's left end (SHOP_BOX_SPAN_LEFT; port only, off by default).
 * Confirmed: read from the code and the decompiled source; the span
 *   from captures of Erinn's shop (Buy and Sell, the box sliding in and out; shop replay
 *   3540-4690) at 4:3, 16:9, 21:9 and 32:9 (2026-11-24, docs/widescreen.md).
 */
/* skies: --widescreen (docs/widescreen.md), the box's vertices left of SHOP_BOX_SPAN_LEFT go
 * with the left pin, those right of SHOP_BOX_SPAN_RIGHT with the right pin, the middle
 * stretches between (as the save screen's message box). */
#define SHOP_BOX_SPAN_LEFT 64.0f
#define SHOP_BOX_SPAN_RIGHT 576.0f

void shop_text_window_task(ShopTextWindowTaskTask *self) {
    f32 saved;
    int skies_pin;

    switch (self->state19) {
    case 0:
    case 0xfe:
        if (self->payload24->mode == 1) {
            break;
        }

        panel_record_step(self->payload28);
        saved = text_style_get_depth();
        text_colour_stack_push();
        text_style_set_colour(0xff201008);
        /* skies: --widescreen, the box spans the bottom (SHOP_BOX_SPAN_LEFT) */
        skies_pin = skies_widescreen_pin_span(SHOP_BOX_SPAN_LEFT, SHOP_BOX_SPAN_RIGHT);
        menu_sprites_draw_run(
            ((char *)&menu_resource_root) + 8,
            shop_text_window_sprites,
            (void *)2,
            &self->payload28->field_04,
            self->payload28->field_00,
            1.0f,
            1.0f);
        skies_widescreen_pin_ride(self->payload28->field_04); /* skies: the text rides the box's left end */

        if (self->payload28->field_4c != 0) {
            text_style_set_depth(-27.5f + self->payload28->field_00);
            text_queue_at_position(
                (s32)(18.0f + self->payload28->field_04),
                (s32)(12.0f + self->payload28->field_08),
                self->payload28->field_4c);
            text_style_set_depth(saved);
        }

        text_colour_stack_pop(1);
        skies_widescreen_pin(skies_pin);
        break;
    case 0xff:
        panel_record_empty_stub(self);
        self->flags18 |= 0x40;
        break;
    }
}

/* --- 0x801B60E8: draw the cursor triangle beside a widget --- */

/*
 * Departure from the decomp: its callers pass a widget task with the host header (task.h) (src/game/menus/fn_801B9B48.c,
 * the panel; src/game/menus/fn_801BA9CC.c, object_214), whose window record is slot 1
 * (retail +0x28, host +0x30; shop_item_exchange_menu's Widget visual, statically asserted at +0x30).
 * The decomp declared `u8 pad[0x28]; Position *`, which on the host is slot 0 (+0x28),
 * the widget's visible flag block: the triangle was placed from its bytes.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008; Decision 0012.
 *
 * Builds the triangle (0,0), (24,0), (12,20) in 0xFF201008, moves it by (282, 64) plus
 * the record's position (+0x04, +0x08) at the depth screen_depth_map_range(-0.1) returns, and
 * draws it with primitive_coloured_strip_2d.
 */

/* The widget's window record (task slot 1); scalars only. */

/*
 * menu_draw_cursor_triangle: the cursor triangle on a shop text window.
 *
 * Game: the small down-pointing triangle the exchange menus show on their text window (a
 *   shop_text_window_task box) while they wait for a press.
 * In: object: the window's task (its record in slot 1).
 * Out: nothing.
 * Side effects: draws the triangle. With --widescreen it moves as the text window's box
 *   does where it sits (the box spans the bottom, SHOP_BOX_SPAN_LEFT; port only, off by
 *   default).
 * Confirmed: read from the code and the decompiled source; its callers pass shop text windows
 *   (shop_exchange.c). Not seen in a capture: no recorded session opens an exchange menu.
 */
void menu_draw_cursor_triangle(SkiesTask *object)
{
    MenuDrawCursorTriangleTriangle triangle = {
        {
            { 0.0f, 0.0f, 0.0f, 0xFF201008 },
            { 24.0f, 0.0f, 0.0f, 0xFF201008 },
            { 12.0f, 20.0f, 0.0f, 0xFF201008 },
        },
    };
    MenuDrawCursorTrianglePosition *position;
    f32 depth;
    s32 i;
    int skies_pin;

    depth = screen_depth_map_range(-0.1f);
    position = object->slots[1]; /* skies: slot 1, host +0x30 (task.h) */
    for (i = 0; i < 3; i++) {
        MenuDrawCursorTriangleVertex *vertex = &triangle.vertices[i];

        vertex->x = vertex->x + 18.0f + 264.0f + position->x_04;
        vertex->y = vertex->y + 16.0f + 48.0f + position->y_08;
        vertex->z = depth;
    }
    /* skies: --widescreen, the triangle rides the text window's box, which spans the bottom */
    skies_pin = skies_widescreen_pin_span(SHOP_BOX_SPAN_LEFT, SHOP_BOX_SPAN_RIGHT);
    skies_widescreen_pin_ride(triangle.vertices[0].x + 12.0f);
    primitive_coloured_strip_2d(triangle.vertices, 3, 0);
    skies_widescreen_pin(skies_pin);
}

/* --- 0x801B6240: create the equipment detail window --- */

/*
 * shop_equipment_detail_window_create: create the equipment detail window.
 *
 * Game: opens the equipment detail window of the wanted list choice.
 * In: owner, value (the depth).
 * Out: the new task.
 * Side effects: creates a task after the parent with shop_equipment_detail_window_task as its function, allocates its
 *   records (0x58 and 0x6C bytes) and seeds the panel's position, target and depth.
 * Confirmed: read from the code and the decompiled source; not traced
 *   in a run
 */
ShopEquipmentDetailWindowCreateTask *shop_equipment_detail_window_create(void *owner, f32 value) {
    ShopEquipmentDetailWindowCreateTask *task;

    task = task_create_after_parent(owner, shop_equipment_detail_window_task);
    task->payload24 = arena_allocate_counted_flagged_list0(1, 0x58);
    task->payload28 = arena_allocate_counted_flagged_list0(1, 0x6c);
    task->field_2c = 0;
    task->payload24->mode = 0;
    task->payload28->field_40 = 0;
    task->payload28->field_04 = 640.0f;
    task->payload28->field_0c = 640.0f;
    task->payload28->field_08 = 480.0f;
    task->payload28->field_10 = 480.0f;
    task->payload28->field_1c = 0.0f;
    task->payload28->field_20 = 0.0f;
    task->payload28->field_34 = 1.0f;
    task->payload28->field_00 = value;
    panel_record_reset_to_lower(task->payload28);

    return task;
}

/* --- 0x801B6320: create a shop text window --- */

/*
 * shop_text_window_create: create a shop text window.
 *
 * Game: opens the plain text window the shop menus put their descriptions in.
 * In: parent, value (the depth).
 * Out: the new task.
 * Side effects: creates a task after the parent with shop_text_window_task as its function, allocates its
 *   records (0x58 and 0x6C bytes) and seeds the panel's position, target and depth.
 * Confirmed: read from the code and the decompiled source; not traced
 *   in a run
 */
ShopTextWindowCreateTask *shop_text_window_create(void *parent, f32 value) {
    ShopTextWindowCreateTask *task;

    task = task_create_after_parent(parent, shop_text_window_task);
    task->payload24 = arena_allocate_counted_flagged_list0(1, 0x58);
    task->payload28 = arena_allocate_counted_flagged_list0(1, 0x6c);
    task->field_2c = 0;
    task->payload24->mode = 0;

    task->payload28->field_40 = 0;
    task->payload28->field_04 = 640.0f;
    task->payload28->field_0c = 640.0f;
    task->payload28->field_08 = 480.0f;
    task->payload28->field_10 = 480.0f;
    task->payload28->field_1c = 0.0f;
    task->payload28->field_20 = 0.0f;
    task->payload28->field_34 = 1.0f;
    task->payload28->field_00 = value;
    panel_record_reset_to_lower(task->payload28);

    return task;
}

/* --- 0x801B6400: set the shop's description text --- */

/*
 * Departure from the decomp: the shop
 * screen state (slot 0 of the screen task shop_screen_create_task creates, 0x2C0 bytes) keeps its
 * retail layout, so its child task words (+0x1F8 + 4 * i) hold guest addresses
 * (guest.h; tasks live in MEM1), read through HOST(); the decomp's view read 8 bytes at
 * host +0x218. The description window is a task with the host header (task.h), whose
 * visual is slot 1 (retail +0x28, host +0x30); the decomp's view read host +0x28, slot
 * 0. The text slot keeps the decomp's declaration, which the window's creator
 * shop_text_window_create and its draw shop_text_window_task share (host +0x50).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008; Decision 0009; Decision 0012.
 *
 * When the description window (state word +0x214) exists, sets the text pointer its
 * draw (shop_text_window_task) shows.
 */

/* A child task (task.h): its visual is slot 1, retail +0x28, host +0x30. */

/* Sets the text pointer drawn by the description window (shop_description_window_task)
 * when that window exists.
 */
void shop_set_description_text(void *value) {
    ShopSetDescriptionTextNode *node = HOST(SHOP_STATE(shop_screen_task)->tasks_1F8[7]);

    if (node == 0) {
        return;
    }

    node->target->value = value;
}

/* --- 0x801B6420: description window task callback --- */

/*
 * Departure from the decomp: the
 * window table shop_mode_buttons has host layout (shop_description_window_create declares its six entries as a
 * text pointer and an f32 offset, 16 host bytes each), so the offset is read through
 * that layout. The decomp's view of two f32 read it at +0x04 with an 8-byte stride,
 * which on the host is the text pointer's high half or the next entry.
 * Port rule: preserve retail ABI and data assumptions.
 *
 * Unless the window is hidden (mode 1), animates its panel record, draws its two frame
 * items and its text at the entry's x offset; state 0xFF finishes the task.
 */

/* shop_description_window_create's layout: the text pointer, then the x offset (retail 8 bytes, host 16). */

/* Description window task callback: animates its panel record, draws the
 * frame items and the text pointer at +0x4C; state 0xFF finishes the task.
 */
/*
 * shop_description_window_task: a shop mode button.
 *
 * Game: one of the shop's mode buttons (Buy, Sell, Exit; indexes 0-5 of shop_mode_buttons) at the
 *   left: its frame, icon and label.
 * In: self (the button task: mode record at +0x24, panel record at +0x28, index at +0x56).
 * Out: nothing.
 * Side effects: unless the mode is 1 steps the panel record and its corners and queues the
 *   frame and the label; state 0xFF sets task flag 0x40.
 *   With --widescreen it is drawn at the wide frame's left side: the mode buttons (Buy,
 *   Sell, Exit) down the left side (skies_widescreen_pin; port only, off by default).
 * Confirmed: read from the code and the decompiled source; the
 *   left pin from captures of Erinn's shop (Buy and Sell; shop replay 3540-4690) at
 *   4:3, 16:9, 21:9 and 32:9 (2026-11-24, docs/widescreen.md).
 */
void shop_description_window_task(ShopDescriptionWindowTaskRecord *self) {
    const int skies_pin = skies_widescreen_pin(SKIES_PIN_LEFT); /* skies: --widescreen edge pin */
    ShopDescriptionWindowTaskPayload28 *payload;
    f32 saved;
    s32 x;
    s32 y;

    if (reset_in_progress != 0) {
        self->state19 = 0xff;
    }

    switch (self->state19) {
    case 0:
    case 0xfe:
        /* mode 1: window hidden */
        if (self->payload24->mode == 1) {
            break;
        }

        panel_record_step(self->payload28);
        panel_record_update_corners(self->payload28);

        payload = self->payload28;
        menu_sprites_draw_run(
            ((char *)&menu_resource_root) + 8,
            shop_description_sprite_lists[payload->field_54].data,
            shop_description_sprite_lists[payload->field_54].extra,
            &payload->field_24,
            payload->field_00,
            payload->field_34,
            1.0f);

        payload = self->payload28;
        menu_sprites_draw_run(
            ((char *)&menu_resource_root) + 8,
            shop_description_window_sprite,
            (void *)1,
            &payload->field_2c,
            payload->field_00,
            1.0f,
            1.0f);

        saved = text_style_get_depth();
        text_colour_stack_push();
        text_style_set_colour(0xff201008);
        text_style_set_depth(-27.5f + self->payload28->field_00);

        payload = self->payload28;
        x = (s32)(payload->field_24 + shop_mode_buttons[payload->field_56].offset);
        y = (s32)(17.0f + payload->field_28);
        text_queue_at_position(x, y, payload->field_4c);
        text_colour_stack_pop(1);
        text_style_set_depth(saved);
        break;
    case 0xff:
        panel_record_empty_stub(self);
        self->flags18 |= 0x40;
        break;
    }
    skies_widescreen_pin(skies_pin);
}

/* --- 0x801B65CC: create a shop description window --- */

/*
 * shop_description_window_create: create a shop description window.
 *
 * Game: opens one of the shop's description windows, with its text from shop_mode_buttons.
 * In: owner, index (which window), value (its vertical position).
 * Out: the new task.
 * Side effects: creates a task after the parent with shop_description_window_task as its function,
 *   allocates its records (0x58 and 0x6C bytes) and seeds the panel's position, target and depth.
 * Confirmed: read from the code and the decompiled source; not traced
 *   in a run
 */
ShopDescriptionWindowCreateRecord *shop_description_window_create(void *owner, int index_wide, f32 value) { u16 index = (u16)index_wide; /* skies: narrowed on entry, as on PowerPC */
    ShopDescriptionWindowCreateRecord *self;

    self = task_create_after_parent(owner, shop_description_window_task);
    self->payload24 = arena_allocate_counted_flagged_list0(1, 0x58);
    self->payload28 = arena_allocate_counted_flagged_list0(1, 0x6c);
    self->field_2c = 0;
    self->field_2c = 0;
    self->payload28->field_54 = index;
    self->payload24->mode = 0;
    self->payload28->field_40 = 1;
    self->payload28->field_04 = -260.0f;
    self->payload28->field_0c = -260.0f;
    self->payload28->field_08 = value;
    self->payload28->field_10 = value;
    self->payload28->field_00 = lbl_802B8EDC[index];
    self->payload28->field_1c = 0.0f;
    self->payload28->field_20 = 0.0f;
    self->payload28->field_34 = 1.0f;
    self->payload28->field_4c = shop_mode_buttons[index].data;
    self->payload28->field_56 = index;
    panel_record_reset_to_lower(self->payload28);

    return self;
}

/* --- 0x801B66F8: draw the shop detail window --- */

/*
 * shop_detail_window_task: draw the shop detail window.
 *
 * Game: the detail window's box and its one text.
 * In: self (the window task: mode record at +0x24, panel record at +0x28). States 0 and 0xFE draw
 *   unless the mode is 1; state 0xFF ends the task.
 * Out: none.
 * Side effects: steps the panel record (panel_record_step) and queues the window's sprites and text; on
 *   state 0xFF sets task flag 0x40.
 *   With --widescreen it is drawn at the wide frame's left side: the shop's title box
 *   ("Erinn's Items") at the top left (skies_widescreen_pin; port only, off by default).
 * Confirmed: read from the code and the decompiled source; not traced
 *   in a run;
 *   the left pin from captures of Erinn's shop (Buy and Sell; shop replay 3540-4690) at 4:3,
 *   16:9, 21:9 and 32:9 (2026-11-24, docs/widescreen.md).
 */
void shop_detail_window_task(ShopTextWindowTaskTask *self) {
    const int skies_pin = skies_widescreen_pin(SKIES_PIN_LEFT); /* skies: --widescreen edge pin */
    f32 saved;
    s32 x;
    s32 y;

    if (reset_in_progress != 0) {
        self->state19 = 0xff;
    }

    switch (self->state19) {
    case 0:
    case 0xfe:
        if (self->payload24->mode == 1) {
            break;
        }

        panel_record_step(self->payload28);
        menu_sprites_draw_run(
            ((char *)&menu_resource_root) + 8,
            shop_label_window_sprites,
            (void *)4,
            &self->payload28->field_04,
            self->payload28->field_00,
            1.0f,
            1.0f);

        saved = text_style_get_depth();
        text_style_set_depth(-4027.5f);
        text_colour_stack_push();
        text_style_set_colour(0xff201008);
        x = (s32)(20.0f + self->payload28->field_04);
        y = (s32)(20.0f + self->payload28->field_08);
        text_queue_at_position(x, y, self->payload28->field_4c);
        text_colour_stack_pop(1);
        text_style_set_depth(saved);
        break;
    case 0xff:
        panel_record_empty_stub(self);
        self->flags18 |= 0x40;
        break;
    }
    skies_widescreen_pin(skies_pin);
}

/* --- 0x801B6838: create the shop's detail window --- */

/*
 * Departure from the decomp: the
 * exchange-shop message table exchange_messages is four 0x10-byte retail records of four
 * text words each (symbols.txt: 0x40 bytes). shop_item_exchange_menu reads words 1-3 of a record
 * (its Messages: available, ranked, low); this unit reads word 0. The decomp's view
 * here, `{ void *; char[0xC]; }`, declares only word 0 as a pointer, and since it is
 * the one that generated the table's host layout (config/retail_data.json: "conflicts
 * with Messages[]"), the loader converted word 0 alone at a 24-byte host stride and
 * left words 1-3 as disc bytes, which shop_item_exchange_menu reads as pointers at a 32-byte stride.
 * The record is declared here as shop_item_exchange_menu declares it, four pointers (0x20 host
 * bytes), so the two views agree and the loader converts every word.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008; Decision 0012.
 *
 * Creates the window task (task_create_after_parent, callback shop_detail_window_task) with a 0x58-byte mode
 * block and a 0x6C-byte window record, seeds the record's position, scales and
 * endpoints, sets its text (+0x4C) from the shop table shop_records (normal shops) or
 * word 0 of exchange_messages (exchange shops, shop_kind set), resets the window
 * (panel_record_reset_to_upper) and returns the task.
 */

/* A shop record of shop_records (config/data_layouts.json: the pointer at host +0x08,
 * a 0x70-byte host stride). */

/* A record of exchange_messages: four text pointers, as shop_item_exchange_menu's Messages. */

ShopCreateDetailWindowRecord *shop_create_detail_window(void *owner) {
    ShopCreateDetailWindowRecord *self;

    self = task_create_after_parent(owner, (void *)shop_detail_window_task);
    self->payload24 = arena_allocate_counted_flagged_list0(1, 0x58);
    self->payload28 = arena_allocate_counted_flagged_list0(1, 0x6c);
    self->payload24->mode = 0;
    self->payload28->field_40 = 0;
    self->payload28->field_00 = -4000.0f;
    self->payload28->field_04 = -260.0f;
    self->payload28->field_0c = -260.0f;
    self->payload28->field_08 = 36.0f;
    self->payload28->field_10 = 36.0f;
    self->payload28->field_1c = 0.0f;
    self->payload28->field_20 = 0.0f;
    self->payload28->field_34 = 1.0f;

    if (shop_kind == 0) {
        self->payload28->field_4c = shop_records[shop_number].field_04;
    } else {
        self->payload28->field_4c = exchange_messages[shop_number].detail_00;
    }

    panel_record_reset_to_upper(self->payload28);
    return self;
}

/* --- 0x801B6950: draw the shop's gold window --- */

/*
 * shop_gold_window_task: draw the shop's gold window.
 *
 * Game: the window that shows the party's gold (game_progress +0x34C) under its caption.
 * In: self (the window task: mode record at +0x24, panel record at +0x28). States 0 and 0xFE draw
 *   unless the mode is 1; state 0xFF ends the task.
 * Out: none.
 * Side effects: steps the panel record (panel_record_step) and queues the window's sprites and text; on
 *   state 0xFF sets task flag 0x40.
 *   With --widescreen it is drawn at the wide frame's left side: the gold window under the
 *   title box (skies_widescreen_pin; port only, off by default).
 * Confirmed: read from the code and the decompiled source; not traced
 *   in a run;
 *   the left pin from captures of Erinn's shop (Buy and Sell; shop replay 3540-4690) at 4:3,
 *   16:9, 21:9 and 32:9 (2026-11-24, docs/widescreen.md).
 */
void shop_gold_window_task(ShopGoldWindowTaskRecord *self) {
    const int skies_pin = skies_widescreen_pin(SKIES_PIN_LEFT); /* skies: --widescreen edge pin */
    Vec3f vector;
    f32 saved;

    if (reset_in_progress != 0) {
        self->state19 = 0xff;
    }

    switch (self->state19) {
    case 0:
    case 0xfe:
        if (self->payload24->mode == 1) {
            break;
        }

        panel_record_step(self->payload28);
        menu_sprites_draw_run(
            ((char *)&menu_resource_root) + 8,
            shop_gold_window_sprites,
            (void *)4,
            &self->payload28->field_04,
            self->payload28->field_00,
            1.0f,
            1.0f);

        saved = text_style_get_depth();
        text_style_set_depth(-4427.5f);
        text_colour_stack_push();
        text_style_set_colour(0xff201008);
        text_queue_at_position(
            (s32)(20.0f + self->payload28->field_04),
            (s32)(10.0f + self->payload28->field_08),
            shop_panel_texts[9]);
        text_colour_stack_pop(1);
        text_style_set_depth(saved);

        vector.x = 182.0f + self->payload28->field_04;
        vector.y = 14.0f + self->payload28->field_08;
        vector.z = -4432.5f;
        ((void (*)(f32, Vec3f *, s32, s32, void *))menu_draw_number_sprites)(self->payload28->field_34, &vector, 0, 8,
                    *(void **)(((u8 *)&game_progress) + 0x34c));
        break;
    case 0xff:
        panel_record_empty_stub(self);
        self->flags18 |= 0x40;
        break;
    }
    skies_widescreen_pin(skies_pin);
}

/* --- 0x801B6AE8: create the shop's gold window --- */

/*
 * shop_gold_window_create: create the shop's gold window.
 *
 * Game: opens the gold window when the shop screen starts.
 * In: parent (the parent).
 * Out: the new task.
 * Side effects: creates a task after the parent with shop_gold_window_task as its function, allocates its
 *   records (0x58 and 0x6C bytes) and seeds the panel's position, target and depth.
 * Confirmed: read from the code and the decompiled source; not traced
 *   in a run
 */
ShopGoldWindowTaskRecord *shop_gold_window_create(void *parent) {
    ShopGoldWindowTaskRecord *self;

    self = task_create_after_parent(parent, shop_gold_window_task);
    self->payload24 = arena_allocate_counted_flagged_list0(1, 0x58);
    self->payload28 = arena_allocate_counted_flagged_list0(1, 0x6c);
    self->payload24->mode = 0;

    self->payload28->field_40 = 0;
    self->payload28->field_00 = -4400.0f;
    self->payload28->field_04 = -260.0f;
    self->payload28->field_0c = -260.0f;
    self->payload28->field_08 = 100.0f;
    self->payload28->field_10 = 100.0f;
    self->payload28->field_1c = 0.0f;
    self->payload28->field_20 = 0.0f;
    self->payload28->field_34 = 1.0f;
    panel_record_reset_to_upper(self->payload28);
    return self;
}

/* --- 0x801B6BB4: draw an item's icon --- */

/*
 * Departure from the decomp: the resource root
 * menu_resource_root is ten host pointers (resource_root.h), so the texture list is root
 * word 3 and the sprite resource root word 5, where the decomp's padded view read host
 * +0x0C and +0x14 (inside words 1 and 2).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008.
 *
 * A -1 id draws nothing. Categories 0 and 5 (item_category) draw the icon group of the
 * id's record (weapon_records, ship_cannon_records) at the position plus the offset through
 * menu_sprites_draw_list_at_state; any other category draws its category's group through menu_sprites_draw_list_state.
 */

void menu_draw_item_icon(Context *context, float *xy, int id, int mode, int dx, int dy, float alpha)
{
 Packet packet;
 float position[2];
 int category;
    if ((s16)id  ==  -1) return;
 category = item_category(id);
    switch (category) {
 case 0:
    position[0] = xy[0] + (s16)dx;
    position[1] = xy[1] + (s16)dy;
    packet.alpha = alpha;
    packet.scale = context->scale;
    packet.draw = RESOURCE_ROOT_WORD(0x0C);
    packet.depth = -32.5f + context->depth;
    packet.mode = mode;
    packet.flags = 13;
    packet.resource = sprite_file_find_group(RESOURCE_ROOT_WORD(0x14),weapon_icon_sprites[weapon_records[(s16)id].icon]);
    menu_sprites_draw_list_at_state(&packet,position);
    break;
 case 5:
    position[0] = xy[0] + (s16)dx;
    position[1] = xy[1] + (s16)dy;
    packet.alpha = alpha;
    packet.scale = context->scale;
    packet.draw = RESOURCE_ROOT_WORD(0x0C);
    packet.depth = -32.5f + context->depth;
    packet.mode = mode;
    packet.flags = 13;
    packet.resource = sprite_file_find_group(RESOURCE_ROOT_WORD(0x14),cannon_icon_sprites[ship_cannon_records[(s16)id-0x190].icon]);
    menu_sprites_draw_list_at_state(&packet,position);
    break;
 default:
    menu_sprites_draw_list_state(sprite_file_find_group(RESOURCE_ROOT_WORD(0x14),item_category_icon_sprites[category]),RESOURCE_ROOT_WORD(0x0C),1,xy[0] + (s16)dx,xy[1] + (s16)dy,-32.5f + context->depth,alpha,context->scale);
    break;
 }
}

/* --- 0x801B6E5C: draw the equipment detail text panel --- */

#define STRINGS_COUNT 8

/*
 * Departure from the decomp: the
 * decomp reads its three tables through one view of selection_panel_record, `{pad[0x1C];
 * strings[8]; resources[8]; attachments[8]}`, so in retail they are the words after
 * the 0x1C-byte selection_panel_record: wanted_names (0x40 bytes: the strings, then the
 * resources) and wanted_poster_numbers (0x20 bytes: the attachments) (symbols.txt). On the host
 * those are three objects laid out on their own (config/retail_data.json: selection_panel_record
 * is 0x20 host bytes, wanted_names sixteen host pointers, wanted_poster_numbers eight), so the
 * view read past the end of selection_panel_record. The tables are read from the symbols that
 * hold them, as wanted_list_draw_poster_text and menu_draw_eight_entry_column read them.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008; Decision 0012.
 *
 * Stores the selected item (shop_detail_item) at the panel's +0x56 and switches on its
 * class byte (script_byte_variables + 0x64): class 0 draws nothing; classes 1-3 copy the item's
 * name (class 3 with index 5 copies wanted_unnamed_text instead) and draw the resource, the
 * name, two labels and the attachment number at fixed panel offsets.
 *
 * The task view keeps the transform's slot 1 (host +0x30; task.h). The table helpers
 * take an int index and narrow it on entry, as the PowerPC callee did (porting rules:
 * "ABI and data assumptions to preserve now"; Decision 0013).
 */

/* Retail selection_panel_record + 0x1C: the item strings, then the resources (8 each). */

static inline const char *table_string(int index_wide)
{ u16 index = (u16)index_wide; /* skies: narrowed on entry, as on PowerPC */
    return wanted_names[index];
}

static inline void *table_resource(int index_wide)
{ u16 index = (u16)index_wide; /* skies: narrowed on entry, as on PowerPC */
    return wanted_names[STRINGS_COUNT + index];
}

static inline void *table_attachment(int index_wide)
{ u16 index = (u16)index_wide; /* skies: narrowed on entry, as on PowerPC */
    return wanted_poster_numbers[index];
}

/*
 * shop_draw_equipment_detail_text: draws the equipment detail text panel for the selected item.
 *
 * Game: probably a Wanted List bounty's detail line: wanted_names holds the eight
 *   bounties' names ("Baltor the Black Bearded" ...) then their one-line descriptions,
 *   the tables wanted_list_draw_poster_text draws the guild's list from (lldb read, 2026-10-12). Not yet
 *   seen called in a run.
 * In: task (panel record in slot 1); the selected item shop_detail_item; its class byte
 *   script_byte_variables + 0x64; the tables wanted_names (8 strings, then 8 resources) and
 *   wanted_poster_numbers (8 attachments).
 * Out: nothing.
 * Side effects: stores the selected item at the panel's +0x56; draws text and the resource.
 * Confirmed: read from code; found by the never-run audit and fixed in PR #85 (docs/coverage.md):
 *   the decomp read all three tables past the end of selection_panel_record on the host.
 */
void shop_draw_equipment_detail_text(ShopDrawEquipmentDetailTextTask *task) {
    char data[0x40]; /* skies: language: 0x20 in the decomp; a translation's name can be 48 letters (region_text.c) */
    f32 label_x = 16.0f;
    f32 bounty_x = 24.0f;
    f32 gold_x = 8.0f;

    /* skies: language: the European executable (0x801B87D4) moves the bounty right and places
     * its label by the language (decision 0049). */
    if (skies_language_european()) {
        static const f32 label_places[4] = {40.0f, 52.0f, 0.0f, 16.0f}; /* by skies_language_script_value */
        label_x = label_places[skies_language_script_value()];
        bounty_x = 60.0f;
        gold_x = 44.0f;
    }

    task->payload28->field_56 = shop_detail_item;

    switch (script_byte_variables[task->payload28->field_56 + 0x64]) {
    case 0:
        break;
    case 1:
    case 2:
        fn_8025F120(
            data,
            table_string((u16)task->payload28->field_56));

        text_queue_at_position(
            (s32)(16.0f + task->payload28->field_04),
            (s32)(36.0f + task->payload28->field_08),
            table_resource((u16)task->payload28->field_56));

        text_queue_at_position(
            (s32)(16.0f + task->payload28->field_04),
            (s32)(12.0f + task->payload28->field_08),
            data);

        text_queue_at_position(
            (s32)(320.0f + (label_x + task->payload28->field_04)),
            (s32)(12.0f + task->payload28->field_08),
            skies_language_string(equipment_detail_label2)); /* skies: language */

        text_queue_number(
            (s32)(384.0f + (bounty_x + task->payload28->field_04)),
            (s32)(12.0f + task->payload28->field_08),
            (u32)(__UINTPTR_TYPE__)table_attachment((u16)task->payload28->field_56),
            0xC005);

        text_queue_at_position(
            (s32)(464.0f + (gold_x + task->payload28->field_04)),
            (s32)(12.0f + task->payload28->field_08),
            equipment_detail_label1);
        break;
    case 3:
        if (task->payload28->field_56 != 5) {
            fn_8025F120(
                data,
                table_string((u16)task->payload28->field_56));
        } else {
            fn_8025F120(data, (char *)skies_language_string(wanted_unnamed_text)); /* skies: language */
        }

        text_queue_at_position(
            (s32)(16.0f + task->payload28->field_04),
            (s32)(36.0f + task->payload28->field_08),
            table_resource((u16)task->payload28->field_56));

        text_queue_at_position(
            (s32)(16.0f + task->payload28->field_04),
            (s32)(12.0f + task->payload28->field_08),
            data);

        text_queue_at_position(
            (s32)(320.0f + (label_x + task->payload28->field_04)),
            (s32)(12.0f + task->payload28->field_08),
            skies_language_string(equipment_detail_label2)); /* skies: language */

        text_queue_number(
            (s32)(384.0f + (bounty_x + task->payload28->field_04)),
            (s32)(12.0f + task->payload28->field_08),
            (u32)(__UINTPTR_TYPE__)table_attachment((u16)task->payload28->field_56),
            0xC005);

        text_queue_at_position(
            (s32)(464.0f + (gold_x + task->payload28->field_04)),
            (s32)(12.0f + task->payload28->field_08),
            equipment_detail_label1);
        break;
    }
}

/* --- 0x801B71E8: draw one indexed entry in the variant its mode selects --- */

/*
 * shop_panel_draw_indexed_variant: draw an indexed entry's text by its state byte.
 *
 * Game: draws one of two texts of indexed_variant_texts[index] by the byte script_byte_variables[0x64 + index] (1 or
 *   2 the first, 3 the second, else a fallback string); the mural screen's header and the shop's
 *   command list call it. What the entries are is not worked out, so the function has no name
 *   yet.
 * In: x, y, index.
 * Out: none.
 * Side effects: queues the text.
 * Confirmed: read from the code and the decompiled source; not traced
 *   in a run
 */
/*
 * shop_panel_draw_indexed_variant: draw one indexed entry in the variant its mode selects.
 *
 * Game: reads the mode byte script_byte_variables[index + 0x64]: modes 1 and 2 draw the first pointer of
 *   the entry's pair, mode 3 the second, others shop_panel_draw_indexed_variant_text; what the entries are is not yet
 *   known.
 * In: x, y, index (16-bit).
 * Out: none.
 * Side effects: draws.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void shop_panel_draw_indexed_variant(int x_wide, int y_wide, int index_wide)
{ s16 x = (s16)x_wide; s16 y = (s16)y_wide; s16 index = (s16)index_wide; /* skies: narrowed on entry, as on PowerPC */
    switch (script_byte_variables[index + 0x64]) {
    case 1:
    case 2:
        ((void (*)(s16, s16, void *))text_queue_at_position)(x, y, indexed_variant_texts[index].first);
        break;
    case 3:
        ((void (*)(s16, s16, void *))text_queue_at_position)(x, y, indexed_variant_texts[index].second);
        break;
    default:
        ((void (*)(s16, s16, void *))text_queue_at_position)(x, y, shop_panel_draw_indexed_variant_text);
        break;
    }
}

/* --- 0x801B7274: draw a Wanted List bounty poster's name and bounty --- */

/*
 * Departure from the decomp: the name is copied into a 0x14-byte stack buffer, and the US names are
 * longer than that. "Baltor the Black Bearded" is 24 characters (25 bytes with its
 * terminator), "Rupee of the Larso Clan" 23, "Vyse the Fallen Pirate" 22 and "Daikokuya
 * the Wealthy" 21. Retail overruns the buffer into the rest of its stack frame
 * without visible harm; on the host the overrun hits the stack protector's canary,
 * and the game aborts as a poster opens. The buffer is 0x20
 * bytes here, as in its siblings shop_draw_equipment_detail_text and menu_draw_eight_entry_column, which copy the same
 * names. What is drawn is unchanged: text_queue_at_position copies the whole string either way.
 * porting rules: "Retail bugs the port must handle";
 * the development notes.
 */

/*
 * wanted_list_draw_poster_text: draws the header line of a bounty's poster on the guild's Wanted List.
 *
 * Game: pressing A on a Wanted List entry (a Sailors' Guild office, here Maramba's)
 *   opens the bounty's poster; this draws its header, "Baltor the Black Bearded" then
 *   "1000 Gold", or "????????" while the bounty is unknown. The list itself is drawn by
 *   menu_draw_eight_entry_column. mural_screen_draw_header calls it too.
 * In: x_wide, y_wide (narrowed) where the name goes; bounty_x, bounty_y where the bounty goes;
 *   index_wide (narrowed) the bounty, 0 to 7. Reads the bounty's state byte at
 *   script_byte_variables + 0x64 + index: 0 unknown, 1 or 2 known, 3 known (Vyse's bounty, index 5,
 *   shows wanted_unnamed_text, "Vize the Legend", instead); wanted_names the names;
 *   wanted_poster_numbers the bounties in gold.
 * Out: nothing.
 * Side effects: queues the name as text (text_queue_at_position) and the bounty as a number
 *   (text_queue_number, style 0xC005).
 * Confirmed: Endymion's pad19 (2026-10-11) aborted in __stack_chk_fail here, called from
 *   shop_draw_command_list_panel for index 0, as the poster for the list's first entry opened (Baltor,
 *   1000 Gold, in the replay's capture after the fix); an lldb read of wanted_names gave the names and their lengths above. With
 *   the 0x20-byte buffer the replay runs on.
 */
void wanted_list_draw_poster_text(int x_wide, int y_wide, s32 bounty_x, s32 bounty_y, int index_wide)
{ s16 x = (s16)x_wide; s16 y = (s16)y_wide; s16 index = (s16)index_wide; /* skies: narrowed on entry, as on PowerPC */
    char data[0x40]; /* skies: retail's 0x14 can't hold the longest US name (above), nor 0x20 a translation's */

    switch (script_byte_variables[index + 0x64]) {
    case 0:
        fn_8025F120(data, wanted_blank_name_text);
        break;
    case 1:
    case 2:
        fn_8025F120(data, wanted_names[index]);
        break;
    case 3:
        if (index != 5) {
            fn_8025F120(data, wanted_names[index]);
        } else {
            fn_8025F120(data, (char *)skies_language_string(wanted_unnamed_text)); /* skies: language */
        }
        break;
    }

    ((void (*)(s16, s16, char *))text_queue_at_position)(x, y, data);
    ((void (*)(s32, s32, void *, s32))text_queue_number)(bounty_x, bounty_y, wanted_poster_numbers[index], 0xC005);
}

/* --- 0x801B737C: draw the eight-entry menu column --- */

void menu_draw_eight_entry_column(MenuDrawEightEntryColumnMenu *menu)
{
    char name[0x40]; /* skies: language: 0x20 in the decomp, as in wanted_list_draw_poster_text */
    s32 i;
    s32 enabled;

    for (i = 0; i < 8; i++) {
        enabled = 0;
        switch (i) {
        case 0:
            fn_8025F120(name, wanted_names[i]);
            enabled = 1;
            break;
        case 1:
            if (event_flag_bits.flags_04 & 0x10000000) {
                fn_8025F120(name, wanted_names[i]);
                enabled = 1;
            }
            break;
        case 2:
            if (event_flag_bits.flags_18 & 0x100) {
                fn_8025F120(name, wanted_names[i]);
                enabled = 1;
            }
            break;
        case 3:
            if (event_flag_bits.flags_1C & 0x04000000) {
                fn_8025F120(name, wanted_names[i]);
                enabled = 1;
            }
            break;
        case 4:
            if (event_flag_bits.flags_168 & 0x40000000) {
                fn_8025F120(name, wanted_names[i]);
                enabled = 1;
            }
            break;
        case 5:
            if ((event_flag_bits.flags_30 & 0x10000) || (*(MenuDrawEightEntryColumnOptions *)&script_byte_variables).level_69 > 0) {
                enabled = 1;
                if ((*(MenuDrawEightEntryColumnOptions *)&script_byte_variables).level_69 > 1) {
                    fn_8025F120(name, (char *)skies_language_string(wanted_unnamed_text)); /* skies: language */
                } else {
                    fn_8025F120(name, wanted_names[i]);
                }
            }
            break;
        case 6:
            if (event_flag_bits.flags_170 & 0x80) {
                fn_8025F120(name, wanted_names[i]);
                enabled = 1;
            }
            break;
        case 7:
            if (event_flag_bits.flags_30 & 0x01000000) {
                fn_8025F120(name, wanted_names[i]);
                enabled = 1;
            }
            break;
        }
        if (enabled == 0) {
            text_style_set_colour(0x40201008);
            text_queue_at_position((s32)(16.0f + menu->position_28->x_04),
                        (s32)((12.0f + menu->position_28->y_08) + (f32)(i * 0x18)), wanted_blank_name_text);
            text_style_set_colour(0xFF201008);
        } else {
            text_queue_at_position((s32)(16.0f + menu->position_28->x_04),
                        (s32)((12.0f + menu->position_28->y_08) + (f32)(i * 0x18)), name);
        }
        if ((*(MenuDrawEightEntryColumnOptions *)&script_byte_variables).seen_64[i] == 0 && enabled == 1) {
            (*(MenuDrawEightEntryColumnOptions *)&script_byte_variables).seen_64[i] = 1;
        }
    }
}
