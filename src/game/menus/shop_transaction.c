/*
 * shop_transaction: the shop's item transaction menu.
 */

#include "guest.h"
#include "task.h"
#include "shop_state.h"
#include "pad_record.h"
#include "game_progress.h"

typedef signed char s8;

typedef signed short s16;
typedef signed int s32;
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef float f32;

typedef struct ShopItemTransactionMenuVisual {
    u8 pad_00[0x52];
    u16 field_52;
    u8 pad_54[0x02];
    s16 field_56;
} ShopItemTransactionMenuVisual;

typedef struct ShopItemTransactionMenuCursor {
    u8 pad_00[0x14];
    s16 field_14;
    u8 pad_16[0x02];
    u16 page_18;
    u16 row_1a;
    u16 category_1c;
    u8 mode_1e;
} ShopItemTransactionMenuCursor;

typedef struct ShopItemTransactionMenuExtra {
    u8 pad_00[0x0A];
    u16 field_0a;
    u16 field_0c;
} ShopItemTransactionMenuExtra;

typedef struct ShopItemTransactionMenuObject {
    u8 pad_00[0x19];
    u8 field_19;
    u8 pad_1a[0x0A];
    u8 *flag_24;
    ShopItemTransactionMenuVisual *visual_28;
    u8 pad_2c[0x04];
    ShopItemTransactionMenuCursor *cursor_30;
    u8 pad_34[0x04];
    ShopItemTransactionMenuExtra *extra_38;
} ShopItemTransactionMenuObject;

typedef struct ShopItemTransactionMenuItemList {
    u32 count;
    u32 items[0x50];
} ShopItemTransactionMenuItemList;

typedef struct ShopItemTransactionMenuLists {
    ShopItemTransactionMenuItemList lists[5];
} ShopItemTransactionMenuLists;

typedef struct ShopItemTransactionMenuTables {
    u8 pad_000[0x34C];
    s32 bonus_34c;
    u8 pad_350[0x04];
    u32 tables_354[4][0x50];
} ShopItemTransactionMenuTables;

typedef struct ShopPayOutPendingGoldState {
    u8 pad_000[0x11C];
    s32 pending_11C;
    u8 pad_120[4];
    u32 limit_124;
} ShopPayOutPendingGoldState;

typedef struct ValueTable {
    GuestPtr words[0x6CC / 4];
} ValueTable;

typedef struct ShopListSellableItemsItem {
    s16 id_00;
    s8 needed_02;
    s8 pad_03;
} ShopListSellableItemsItem;

_Static_assert(__builtin_offsetof(ShopItemTransactionMenuObject, visual_28) == 0x30, "a child's visual is task slot 1 (task.h)");
_Static_assert(__builtin_offsetof(ShopItemTransactionMenuObject, extra_38) == 0x50, "a child's +0x38 is task slot 5 (task.h)");
_Static_assert(sizeof(ShopListSellableItemsItem) == 4, "an item record is 4 retail bytes");

extern SkiesTask *shop_screen_task;

extern void list_window_draw_quantity_label(SkiesTask *root, u32 mode, f32 y);
extern void list_cursor_reset_display_position(ShopItemTransactionMenuObject *object);
extern ShopItemTransactionMenuObject *shop_item_detail_panel_create(SkiesTask *root);
extern ShopItemTransactionMenuObject *shop_create_item_list_panel(SkiesTask *root);
extern ShopItemTransactionMenuObject *shop_price_panel_create(SkiesTask *root, u16 selector);
extern s32 shop_comparison_kind(s32 value);
extern ShopItemTransactionMenuObject *shop_text_window_create(SkiesTask *root, f32 value);
extern void shop_set_description_text(void *value);
extern void shop_counter_set_step(SkiesTask *root);
extern void menu_sound_play_replacing(s32 sound);
extern void *menu_sound_play(s32 sound);
extern void menu_input_repeat_reset(void);
extern s32 menu_input_fires(s32 pad, s32 button);
extern void inventory_remove_count(s16 id, s32 mode);
extern void shop_init_entry_table(void);
extern s32 shop_any_child_visual_active(SkiesTask *root);
extern void shop_release_child_visuals(SkiesTask *root);
extern void panel_record_set_animation_state(ShopItemTransactionMenuVisual *visual, u16 duration, u16 selector);
extern s32 panel_record_is_animating(ShopItemTransactionMenuVisual *visual);
extern void panel_record_start_two_axis(ShopItemTransactionMenuVisual *visual, u16 duration, s16 target, f32 x, f32 y);
extern void panel_record_start_transition(ShopItemTransactionMenuVisual *visual, u16 duration, s16 target, f32 value);
extern void shop_release_child_task_slot(SkiesTask *root, s32 index);
extern s32 inventory_owned_count(s32 value);
extern s32 item_price_scale(s32 value);
extern s32 item_base_price(s32 value);
extern u32 item_description_text(s32 value);
extern s32 item_category(s32 id);

void shop_item_transaction_menu(SkiesTask *root);
void shop_pay_out_pending_gold(SkiesTask *object);
s32 shop_sell_count_step(s32 mode, s16 *count, int key_wide);
u32 item_sell_price(int value);
void shop_step_item_category(u8 *object, u32 arg);
s32 shop_transaction_cursor_item(void *object);
s32 shop_has_items(void);
u16 shop_item_count_by_category(u32 item_id);
s32 shop_list_buy_back_items(GuestPtr *out);
s32 shop_list_sellable_items(ShopListSellableItemsItem *items, GuestPtr *out, u32 count);
u16 shop_equipped_count(s32 id);

/* --- 0x801B7624: the shop's item transaction menu --- */

#define OBJECT(word) ((ShopItemTransactionMenuObject *)HOST(word))

/*
 * Departure from the decomp: the
 * screen state (slot 0 of the screen task shop_screen_create_task creates, 0x2C0 bytes) keeps its
 * retail layout, so its child task words (+0x1F8 + 4 * i) hold guest addresses
 * (guest.h; tasks live in MEM1), stored with GUEST() and read through HOST(); the
 * decomp's view declared 8-byte pointers, putting the words at host +0x200 .. +0x238.
 * The children are tasks with the host header (task.h), whose slots the decomp's child
 * view already reads. The screen task's item lists are its slot 3 (retail +0x30, host
 * +0x40), where the decomp's view read host +0x38, slot 2. The description text
 * item_description_text returns is a guest address (its override); it goes to the description
 * window (shop_set_description_text) as a host pointer, through HOST(), where the decomp cast the
 * word to a pointer.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008; Decision 0009; Decision 0012.
 *
 * An 18-state machine on the state's mode (+0x03): it builds the five item lists,
 * creates and opens the menu's children, moves the cursor over the categories and
 * items, runs the sale or exchange of the chosen item and closes and tears the menu
 * down.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

/* A child task named by a state word. */

static inline u16 shop_item_transaction_menu_item_count(int category_wide)
{
    u16 category = (u16)category_wide; /* skies: narrowed on entry, as on PowerPC */
    u16 count;

    switch (category) {
    case 0:
        count = ((ShopItemTransactionMenuLists *)SHOP_ITEM_LISTS(shop_screen_task))->lists[3].count;
        break;
    case 1:
        count = ((ShopItemTransactionMenuLists *)SHOP_ITEM_LISTS(shop_screen_task))->lists[0].count;
        break;
    case 2:
        count = ((ShopItemTransactionMenuLists *)SHOP_ITEM_LISTS(shop_screen_task))->lists[1].count;
        break;
    case 3:
        count = ((ShopItemTransactionMenuLists *)SHOP_ITEM_LISTS(shop_screen_task))->lists[2].count;
        break;
    case 4:
        count = ((ShopItemTransactionMenuLists *)SHOP_ITEM_LISTS(shop_screen_task))->lists[4].count;
        break;
    default:
        count = 0;
        break;
    }
    return count;
}

static inline u16 shop_item_transaction_menu_page_count(int category_wide)
{
    u16 category = (u16)category_wide; /* skies: narrowed on entry, as on PowerPC */
    u16 count = shop_item_transaction_menu_item_count(category);
    s32 pages = count / 6;

    return pages + (count - pages * 6 != 0);
}

static inline u32 shop_item_transaction_menu_total_items(void)
{
    u32 total;

    total = ((ShopItemTransactionMenuLists *)SHOP_ITEM_LISTS(shop_screen_task))->lists[3].count;
    total += ((ShopItemTransactionMenuLists *)SHOP_ITEM_LISTS(shop_screen_task))->lists[0].count;
    total += ((ShopItemTransactionMenuLists *)SHOP_ITEM_LISTS(shop_screen_task))->lists[1].count;
    total += ((ShopItemTransactionMenuLists *)SHOP_ITEM_LISTS(shop_screen_task))->lists[2].count;
    total += ((ShopItemTransactionMenuLists *)SHOP_ITEM_LISTS(shop_screen_task))->lists[4].count;
    return total;
}

static inline void shop_item_transaction_menu_load_lists(SkiesTask *root)
{
    ((ShopItemTransactionMenuLists *)root->slots[3])->lists[3].count = shop_list_sellable_items((*(ShopItemTransactionMenuTables *)&game_progress).tables_354[3], ((ShopItemTransactionMenuLists *)root->slots[3])->lists[3].items, 0x50);
    ((ShopItemTransactionMenuLists *)root->slots[3])->lists[0].count = shop_list_sellable_items((*(ShopItemTransactionMenuTables *)&game_progress).tables_354[0], ((ShopItemTransactionMenuLists *)root->slots[3])->lists[0].items, 0x50);
    ((ShopItemTransactionMenuLists *)root->slots[3])->lists[1].count = shop_list_sellable_items((*(ShopItemTransactionMenuTables *)&game_progress).tables_354[1], ((ShopItemTransactionMenuLists *)root->slots[3])->lists[1].items, 0x50);
    ((ShopItemTransactionMenuLists *)root->slots[3])->lists[2].count = shop_list_sellable_items((*(ShopItemTransactionMenuTables *)&game_progress).tables_354[2], ((ShopItemTransactionMenuLists *)root->slots[3])->lists[2].items, 0x50);
    ((ShopItemTransactionMenuLists *)root->slots[3])->lists[4].count = shop_list_buy_back_items(((ShopItemTransactionMenuLists *)root->slots[3])->lists[4].items);
}

static inline void shop_item_transaction_menu_update_money(SkiesTask *root)
{
    SHOP_STATE(shop_screen_task)->price_11C = ((u32 (*)(s32, s16 *, u16))shop_sell_count_step)(0, &SHOP_STATE(root)->quantity_04, shop_transaction_cursor_item(root));
    SHOP_STATE(shop_screen_task)->balance_120 = SHOP_STATE(shop_screen_task)->price_11C + (*(ShopItemTransactionMenuTables *)&game_progress).bonus_34c;
    if (SHOP_STATE(shop_screen_task)->balance_120 >= 99999999) {
        SHOP_STATE(shop_screen_task)->balance_120 = 999999999;
    }
}

void shop_item_transaction_menu(SkiesTask *root)
{
    ShopItemTransactionMenuObject *list;
    u16 count;
    u16 page;
    ShopItemTransactionMenuObject *browser;
    u16 row;

    switch (SHOP_STATE(root)->mode_03) {
    case 0:
        *OBJECT(SHOP_STATE(root)->tasks_1F8[3])->flag_24 = 1;
        *OBJECT(SHOP_STATE(root)->tasks_1F8[5])->flag_24 = 1;
        SHOP_STATE(root)->tasks_1F8[7] = GUEST(shop_text_window_create(root, -4450.0f));
        SHOP_STATE(root)->tasks_1F8[8] = GUEST(shop_create_item_list_panel(root));
        SHOP_STATE(root)->tasks_1F8[9] = GUEST(shop_item_detail_panel_create(root));
        SHOP_STATE(root)->mode_03 = 1;
        SHOP_STATE(root)->tasks_1F8[2] = GUEST(shop_price_panel_create(root, 1));
        *OBJECT(SHOP_STATE(root)->tasks_1F8[2])->flag_24 = 1;
        menu_input_repeat_reset();
        shop_init_entry_table();
        shop_item_transaction_menu_load_lists(root);
        break;
    case 1:
        panel_record_start_two_axis(OBJECT(SHOP_STATE(root)->tasks_1F8[7])->visual_28, 6, 4, 24.0f, 384.0f);
        panel_record_set_animation_state(OBJECT(SHOP_STATE(root)->tasks_1F8[7])->visual_28, 15, 0);
        panel_record_start_transition(OBJECT(SHOP_STATE(root)->tasks_1F8[8])->visual_28, 6, 4, 240.0f);
        panel_record_set_animation_state(OBJECT(SHOP_STATE(root)->tasks_1F8[8])->visual_28, 15, 0);
        SHOP_STATE(root)->mode_03 = 2;
        shop_step_item_category(root, 0);
        break;
    case 2:
        if (shop_any_child_visual_active(root) == 0 || menu_input_fires(0, 2) != 0) {
            shop_release_child_visuals(root);
            SHOP_STATE(root)->mode_03 = 3;
            OBJECT(SHOP_STATE(root)->tasks_1F8[8])->extra_38->field_0a = 1;
        }
        break;
    case 3:
        browser = OBJECT(SHOP_STATE(root)->tasks_1F8[8]);
        if (menu_input_fires(0, 1) != 0) {
            SHOP_STATE(root)->mode_03 = 15;
            OBJECT(SHOP_STATE(root)->tasks_1F8[8])->extra_38->field_0a = 0;
            break;
        }
        if (menu_input_fires(0, 6) != 0) {
            if (shop_item_transaction_menu_total_items() != 0) {
                count = browser->cursor_30->category_1c;
                shop_step_item_category(root, 3);
                if (count != browser->cursor_30->category_1c) {
                    menu_sound_play(4);
                }
            }
            break;
        }
        if (menu_input_fires(0, 7) != 0) {
            if (shop_item_transaction_menu_total_items() != 0) {
                count = browser->cursor_30->category_1c;
                shop_step_item_category(root, 2);
                if (count != browser->cursor_30->category_1c) {
                    menu_sound_play(4);
                }
            }
            break;
        }
        if (menu_input_fires(0, 4) != 0) {
            ShopItemTransactionMenuCursor *cursor = OBJECT(SHOP_STATE(root)->tasks_1F8[8])->cursor_30;
            u16 last;

            if (shop_item_transaction_menu_item_count(cursor->category_1c) == 0) {
                break;
            }
            count = shop_item_transaction_menu_item_count(cursor->category_1c);
            if (count >= (cursor->page_18 + 1) * 6) {
                last = 6;
            } else {
                last = count % 6;
            }
            browser->cursor_30->row_1a = last - 1;
        } else if (menu_input_fires(0, 5) != 0) {
            if (shop_item_transaction_menu_item_count(OBJECT(SHOP_STATE(root)->tasks_1F8[8])->cursor_30->category_1c) == 0) {
                break;
            }
            browser->cursor_30->row_1a = 0;
        } else {
            if ((pad_record_table[0]->pressed & 0x100) == 0) {
                break;
            }
            if (shop_item_transaction_menu_total_items() == 0) {
                SHOP_STATE(root)->mode_03 = 15;
                OBJECT(SHOP_STATE(root)->tasks_1F8[8])->extra_38->field_0a = 0;
                break;
            }
            if (shop_item_transaction_menu_item_count(OBJECT(SHOP_STATE(root)->tasks_1F8[8])->cursor_30->category_1c) == 0) {
                goto no_items;
            }
            menu_sound_play_replacing(2);
        }
        SHOP_STATE(root)->mode_03 = 4;
        OBJECT(SHOP_STATE(root)->tasks_1F8[9])->visual_28->field_52 = (u8)shop_comparison_kind(shop_transaction_cursor_item(root));
        break;
    no_items:
        menu_sound_play_replacing(3);
        break;
    case 4:
        panel_record_start_transition(OBJECT(SHOP_STATE(root)->tasks_1F8[9])->visual_28, 3, 4, 328.0f);
        panel_record_set_animation_state(OBJECT(SHOP_STATE(root)->tasks_1F8[9])->visual_28, 15, 0);
        SHOP_STATE(root)->mode_03 = 5;
        list_cursor_reset_display_position(OBJECT(SHOP_STATE(root)->tasks_1F8[8]));
        break;
    case 5:
        if (shop_any_child_visual_active(root) == 0 || (pad_record_table[0]->pressed & 0x100) != 0) {
            ShopItemTransactionMenuObject *object;

            shop_release_child_visuals(root);
            SHOP_STATE(root)->mode_03 = 6;
            OBJECT(SHOP_STATE(root)->tasks_1F8[8])->field_19 = 1;
            object = OBJECT(SHOP_STATE(root)->tasks_1F8[8]);
            object->extra_38->field_0a = shop_item_transaction_menu_page_count(object->cursor_30->category_1c) > 1;
            OBJECT(SHOP_STATE(root)->tasks_1F8[8])->cursor_30->mode_1e = 2;
        }
        break;
    case 6:
        list = OBJECT(SHOP_STATE(root)->tasks_1F8[8]);
        row = list->cursor_30->row_1a;
        page = list->cursor_30->page_18;
        if (menu_input_fires(0, 1) != 0) {
            panel_record_start_transition(OBJECT(SHOP_STATE(root)->tasks_1F8[9])->visual_28, 3, 5, 648.0f);
            panel_record_set_animation_state(OBJECT(SHOP_STATE(root)->tasks_1F8[9])->visual_28, 15, 0);
            shop_set_description_text(0);
            SHOP_STATE(root)->mode_03 = 7;
            break;
        }
        if (menu_input_fires(0, 4) != 0) {
            if (list->cursor_30->row_1a == 0) {
                panel_record_start_transition(OBJECT(SHOP_STATE(root)->tasks_1F8[9])->visual_28, 3, 5, 648.0f);
                panel_record_set_animation_state(OBJECT(SHOP_STATE(root)->tasks_1F8[9])->visual_28, 15, 0);
                shop_set_description_text(0);
                SHOP_STATE(root)->mode_03 = 7;
                break;
            }
            list->cursor_30->row_1a--;
            goto moved;
        }
        if (menu_input_fires(0, 5) != 0) {
            ShopItemTransactionMenuCursor *cursor = OBJECT(SHOP_STATE(root)->tasks_1F8[8])->cursor_30;
            u16 last;

            count = shop_item_transaction_menu_item_count(cursor->category_1c);
            if (count >= (cursor->page_18 + 1) * 6) {
                last = 6;
            } else {
                last = count % 6;
            }
            if (list->cursor_30->row_1a == last - 1) {
                panel_record_start_transition(OBJECT(SHOP_STATE(root)->tasks_1F8[9])->visual_28, 3, 5, 648.0f);
                panel_record_set_animation_state(OBJECT(SHOP_STATE(root)->tasks_1F8[9])->visual_28, 15, 0);
                shop_set_description_text(0);
                SHOP_STATE(root)->mode_03 = 7;
                break;
            }
            list->cursor_30->row_1a++;
        moved:
            list->cursor_30->field_14 = 0;
            if (list->cursor_30->row_1a != row) {
                menu_sound_play(4);
            }
        } else if (menu_input_fires(0, 6) != 0) {
            ShopItemTransactionMenuCursor *cursor = list->cursor_30;

            if (cursor->page_18 == 0) {
                cursor->page_18 = shop_item_transaction_menu_page_count(OBJECT(SHOP_STATE(root)->tasks_1F8[8])->cursor_30->category_1c) - 1;
            } else {
                cursor->page_18--;
            }
            if (page != list->cursor_30->page_18) {
                menu_sound_play(4);
                list->cursor_30->field_14 = 0;
                list->cursor_30->row_1a = 0;
                list->extra_38->field_0c = 0;
            }
        } else if (menu_input_fires(0, 7) != 0) {
            if (shop_item_transaction_menu_page_count(OBJECT(SHOP_STATE(root)->tasks_1F8[8])->cursor_30->category_1c) == 1) {
                break;
            }
            list->cursor_30->page_18++;
            if (list->cursor_30->page_18 >
                shop_item_transaction_menu_page_count(OBJECT(SHOP_STATE(root)->tasks_1F8[8])->cursor_30->category_1c) - 1) {
                list->cursor_30->page_18 = 0;
                list->cursor_30->row_1a = 0;
            }
            if (page != list->cursor_30->page_18) {
                menu_sound_play(4);
                list->cursor_30->field_14 = 0;
                list->cursor_30->row_1a = 0;
                list->extra_38->field_0c = 0;
            }
        } else if ((pad_record_table[0]->pressed & 0x100) != 0) {
            SHOP_STATE(root)->quantity_04 = 1;
            if ((s32)((u32 (*)(s32, s16 *, u16))shop_sell_count_step)(0, &SHOP_STATE(root)->quantity_04, shop_transaction_cursor_item(root)) != -1) {
                *OBJECT(SHOP_STATE(root)->tasks_1F8[2])->flag_24 = 0;
                panel_record_start_transition(OBJECT(SHOP_STATE(root)->tasks_1F8[2])->visual_28, 6, 4, -8.0f);
                panel_record_set_animation_state(OBJECT(SHOP_STATE(root)->tasks_1F8[2])->visual_28, 15, 3);
                shop_item_transaction_menu_update_money(root);
                SHOP_STATE(root)->mode_03 = 8;
                OBJECT(SHOP_STATE(root)->tasks_1F8[8])->extra_38->field_0a = 0;
                menu_sound_play_replacing(2);
            } else {
                menu_sound_play_replacing(3);
            }
        }
        OBJECT(SHOP_STATE(root)->tasks_1F8[9])->visual_28->field_52 = (u8)shop_comparison_kind(shop_transaction_cursor_item(root));
        list_cursor_reset_display_position(list);
        if ((s16)shop_transaction_cursor_item(root) != -1) {
            shop_set_description_text(HOST(item_description_text(shop_transaction_cursor_item(root))));
        } else {
            shop_set_description_text(0);
        }
        break;
    case 7:
        if (panel_record_is_animating(OBJECT(SHOP_STATE(root)->tasks_1F8[9])->visual_28) == 0 || menu_input_fires(0, 1) != 0) {
            shop_release_child_visuals(root);
            SHOP_STATE(root)->mode_03 = 3;
            OBJECT(SHOP_STATE(root)->tasks_1F8[8])->extra_38->field_0a = 1;
            OBJECT(SHOP_STATE(root)->tasks_1F8[8])->field_19 = 0;
        }
        break;
    case 8:
        if (shop_any_child_visual_active(root) == 0 || (pad_record_table[0]->pressed & 0x100) != 0) {
            shop_release_child_visuals(root);
            SHOP_STATE(root)->mode_03 = 9;
            OBJECT(SHOP_STATE(root)->tasks_1F8[8])->cursor_30->mode_1e = 3;
            OBJECT(SHOP_STATE(root)->tasks_1F8[8])->visual_28->field_56 = 1;
        }
        break;
    case 9:
        if (menu_input_fires(0, 1) != 0) {
            OBJECT(SHOP_STATE(root)->tasks_1F8[8])->cursor_30->mode_1e = 2;
            panel_record_start_transition(OBJECT(SHOP_STATE(root)->tasks_1F8[2])->visual_28, 6, 5, -240.0f);
            panel_record_set_animation_state(OBJECT(SHOP_STATE(root)->tasks_1F8[2])->visual_28, 15, 0);
            SHOP_STATE(root)->mode_03 = 10;
            SHOP_STATE(root)->quantity_04 = 1;
            break;
        }
        if (menu_input_fires(0, 4) != 0) {
            ((u32 (*)(s32, s16 *, u16))shop_sell_count_step)(8, &SHOP_STATE(root)->quantity_04, shop_transaction_cursor_item(root));
        } else if (menu_input_fires(0, 5) != 0) {
            ((u32 (*)(s32, s16 *, u16))shop_sell_count_step)(4, &SHOP_STATE(root)->quantity_04, shop_transaction_cursor_item(root));
        } else if (menu_input_fires(0, 6) != 0) {
            ((u32 (*)(s32, s16 *, u16))shop_sell_count_step)(1, &SHOP_STATE(root)->quantity_04, shop_transaction_cursor_item(root));
        } else if (menu_input_fires(0, 7) != 0) {
            ((u32 (*)(s32, s16 *, u16))shop_sell_count_step)(2, &SHOP_STATE(root)->quantity_04, shop_transaction_cursor_item(root));
        } else {
            if ((pad_record_table[0]->pressed & 0x100) != 0) {
                SHOP_STATE(root)->mode_03 = 11;
                OBJECT(SHOP_STATE(root)->tasks_1F8[8])->cursor_30->mode_1e = 0xFF;
                panel_record_start_transition(OBJECT(SHOP_STATE(root)->tasks_1F8[9])->visual_28, 6, 5, 648.0f);
                panel_record_set_animation_state(OBJECT(SHOP_STATE(root)->tasks_1F8[9])->visual_28, 15, 0);
                menu_sound_play(2);
                menu_sound_play_replacing(0x19);
                shop_counter_set_step(root);
            }
        }
        SHOP_STATE(root)->item_06 = shop_transaction_cursor_item(root);
        shop_item_transaction_menu_update_money(root);
        list_window_draw_quantity_label(root, 8, (f32)(OBJECT(SHOP_STATE(root)->tasks_1F8[8])->cursor_30->row_1a * 0x18 + 0xC));
        break;
    case 10:
        if (shop_any_child_visual_active(root) == 0 || menu_input_fires(0, 1) != 0) {
            ShopItemTransactionMenuObject *object;

            shop_release_child_visuals(root);
            object = OBJECT(SHOP_STATE(root)->tasks_1F8[8]);
            object->extra_38->field_0a = shop_item_transaction_menu_page_count(object->cursor_30->category_1c) > 1;
            *OBJECT(SHOP_STATE(root)->tasks_1F8[2])->flag_24 = 1;
            SHOP_STATE(root)->mode_03 = 6;
            OBJECT(SHOP_STATE(root)->tasks_1F8[8])->visual_28->field_56 = 0;
        }
        break;
    case 11:
        shop_pay_out_pending_gold(root);
        if (SHOP_STATE(root)->price_11C == 0) {
            if (panel_record_is_animating(OBJECT(SHOP_STATE(root)->tasks_1F8[9])->visual_28) != 0) {
                shop_release_child_visuals(root);
            }
            inventory_remove_count(SHOP_STATE(root)->item_06, SHOP_STATE(root)->quantity_04 & 0xFF);
            shop_item_transaction_menu_load_lists(root);
            if ((s16)shop_transaction_cursor_item(root) == -1) {
                ShopItemTransactionMenuCursor *cursor = OBJECT(SHOP_STATE(root)->tasks_1F8[8])->cursor_30;

                if (cursor->row_1a == 0) {
                    if (cursor->page_18 != 0) {
                        cursor->page_18--;
                    }
                } else {
                    cursor->row_1a--;
                }
            }
            shop_set_description_text(0);
            shop_step_item_category(root, 1);
            SHOP_STATE(root)->mode_03 = 12;
            menu_sound_play_replacing(0x18);
            SHOP_STATE(root)->unknown_124 = 0;
        }
        break;
    case 12:
        SHOP_STATE(root)->mode_03 = 13;
        break;
    case 13:
        panel_record_start_transition(OBJECT(SHOP_STATE(root)->tasks_1F8[2])->visual_28, 6, 5, -240.0f);
        panel_record_set_animation_state(OBJECT(SHOP_STATE(root)->tasks_1F8[2])->visual_28, 15, 0);
        panel_record_start_transition(OBJECT(SHOP_STATE(root)->tasks_1F8[9])->visual_28, 6, 5, 648.0f);
        panel_record_set_animation_state(OBJECT(SHOP_STATE(root)->tasks_1F8[9])->visual_28, 15, 0);
        SHOP_STATE(root)->mode_03 = 14;
        SHOP_STATE(root)->quantity_04 = 1;
        break;
    case 14:
        if (shop_any_child_visual_active(root) == 0) {
            *OBJECT(SHOP_STATE(root)->tasks_1F8[2])->flag_24 = 1;
            OBJECT(SHOP_STATE(root)->tasks_1F8[8])->extra_38->field_0a = 1;
            OBJECT(SHOP_STATE(root)->tasks_1F8[8])->field_19 = 0;
            SHOP_STATE(root)->mode_03 = 3;
            OBJECT(SHOP_STATE(root)->tasks_1F8[8])->visual_28->field_56 = 0;
        }
        break;
    case 15:
        panel_record_start_two_axis(OBJECT(SHOP_STATE(root)->tasks_1F8[7])->visual_28, 6, 5, 640.0f, 480.0f);
        panel_record_set_animation_state(OBJECT(SHOP_STATE(root)->tasks_1F8[7])->visual_28, 15, 0);
        panel_record_start_transition(OBJECT(SHOP_STATE(root)->tasks_1F8[8])->visual_28, 6, 5, 648.0f);
        panel_record_set_animation_state(OBJECT(SHOP_STATE(root)->tasks_1F8[8])->visual_28, 15, 0);
        SHOP_STATE(root)->mode_03 = 16;
        break;
    case 16:
        if (shop_any_child_visual_active(root) == 0 || menu_input_fires(0, 1) != 0) {
            shop_release_child_visuals(root);
            shop_release_child_task_slot(root, 9);
            shop_release_child_task_slot(root, 7);
            shop_release_child_task_slot(root, 8);
            shop_release_child_task_slot(root, 2);
            *OBJECT(SHOP_STATE(root)->tasks_1F8[3])->flag_24 = 0;
            *OBJECT(SHOP_STATE(root)->tasks_1F8[5])->flag_24 = 0;
            SHOP_STATE(root)->mode_03 = 17;
        }
        break;
    case 17:
        root->state = 5;
        break;
    }
}

/* --- 0x801B8E68: pay the pending gold into the party's purse --- */

static inline u32 get_pending(ShopPayOutPendingGoldState *state)
{
    return state->pending_11C;
}

/*
 * shop_pay_out_pending_gold: pay the pending gold into the party's purse.
 *
 * Game: moves the gold a sale has earned (the shop record's +0x11C) into the party's gold, capped
 *   at 99,999,999: all at once while the 0x100 button is held, otherwise at most the record's
 *   +0x124 per call, so the total counts up.
 * In: object (the shop task; its record at +0x24).
 * Out: none.
 * Side effects: adds to the gold (game_progress +0x34C) and lowers the pending amount.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void shop_pay_out_pending_gold(SkiesTask *object)
{
    u32 pending;
    u32 limit;
    s32 threshold = 0x05F5E0FF;

    pending = get_pending(((ShopPayOutPendingGoldState *)TASK_SLOT0(object)));
    if (pending == 0) {
        return;
    }

    if ((pad_record_table[0]->pressed & 0x100) != 0) {
        *(s32 *)(((u8 *)&game_progress) + 0x34C) += pending;
        ((ShopPayOutPendingGoldState *)TASK_SLOT0(object))->pending_11C = 0;
        if (*(s32 *)(((u8 *)&game_progress) + 0x34C) >= threshold) {
            *(s32 *)(((u8 *)&game_progress) + 0x34C) = threshold;
        }
        return;
    }

    limit = ((ShopPayOutPendingGoldState *)TASK_SLOT0(object))->limit_124;
    if (pending <= limit) {
        *(s32 *)(((u8 *)&game_progress) + 0x34C) += pending;
        ((ShopPayOutPendingGoldState *)TASK_SLOT0(object))->pending_11C = 0;
        if (*(s32 *)(((u8 *)&game_progress) + 0x34C) >= threshold) {
            *(s32 *)(((u8 *)&game_progress) + 0x34C) = threshold;
        }
        return;
    }

    ((ShopPayOutPendingGoldState *)TASK_SLOT0(object))->pending_11C = pending - limit;
    *(s32 *)(((u8 *)&game_progress) + 0x34C) += ((ShopPayOutPendingGoldState *)TASK_SLOT0(object))->limit_124;
    if (*(s32 *)(((u8 *)&game_progress) + 0x34C) >= threshold) {
        *(s32 *)(((u8 *)&game_progress) + 0x34C) = threshold;
    }
}

/* --- 0x801B8F48: step the sell count --- */

/*
 * shop_sell_count_step: step the sell count.
 *
 * Game: changes how many of an item the player is selling: modes 4 and 8 step by one, 1 and 2 by
 *   ten, kept between 1 and the number owned less the number equipped; plays the cursor sound
 *   when it changes.
 * In: mode (the direction), count, key (the item).
 * Out: the total the sale pays (unit price times the count), or -1 when the item sells for
 *   nothing.
 * Side effects: writes *count; menu_sound_play(0).
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s32 shop_sell_count_step(s32 mode, s16 *count, int key_wide) { s16 key = (s16)key_wide; /* skies: narrowed on entry, as on PowerPC */
    u8 price;
    u32 unit;
    s16 current;
    s32 upper;

    price = item_price_scale(key);
    if (price == 0) {
        unit = 0;
    } else {
        unit = ((u32)price * (u16)item_base_price(key)) / 100u;
    }
    if (unit == 0) {
        return -1;
    }

    upper = (s8)inventory_owned_count(key) - (u16)shop_equipped_count(key);
    current = *count;
    switch (mode) {
    case 4:
        if (current > 1) {
            *count = current - 1;
        }
        break;
    case 8:
        if ((u32)current < (u32)upper) {
            *count = current + 1;
        }
        break;
    case 1:
        if ((u32)(upper + 1) < 10) {
            *count = 1;
        } else {
            if (current < 10) {
                *count = 1;
            } else {
                *count = current - 10;
            }
            if (*count == 0) {
                *count = 1;
            }
        }
        break;
    case 2:
        if ((u32)(upper + 1) < 10) {
            *count = upper;
        } else {
            *count = current + 10;
            if ((u32)*count >= (u32)(upper + 1)) {
                *count = upper;
            }
            if (*count == 0) {
                *count = 1;
            }
        }
        break;
    }

    if ((u32)current != (u32)*count) {
        menu_sound_play(0);
    }
    return unit * (u16)*count;
}

/* --- 0x801B90E4: an item's selling price --- */

/*
 * item_sell_price: an item's selling price.
 *
 * Game: what a shop pays for an item: its base price times its price scale percent, over 100.
 * In: value (the item id).
 * Out: the price, 0 when the scale is 0.
 * Side effects: none.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
u32 item_sell_price(int value)
{
    u8 scale;
    u16 factor;

    value = (s16)value;
    scale = ((int (*)(s32))item_price_scale)((s16)value);

    if (scale == 0) {
        return 0;
    }

    factor = ((int (*)(s32))item_base_price)((s16)value);
    return ((u32)scale * factor) / 100;
}

/* --- 0x801B914C: step the shop item category --- */

#define TASK_SLOT(task, n) ((u8 *)((SkiesTask *)(void *)(task))->slots[n])

#define STATE_TASK(state, offset) ((u8 *)HOST(*(GuestPtr *)(void *)((state) + (offset))))

/*
 * Departure from the decomp: the shop screen task and its children have the host task header (task.h), so their
 * slots are read through SkiesTask: the screen's state (slot 0), the item list child's
 * cursor (slot 3) and pager (slot 5), and the screen's item lists (slot 3, host +0x40);
 * the decomp read them at their retail offsets +0x24, +0x30, +0x38 and host +0x30. The
 * state keeps its retail layout (shop_screen_create_task), so the list child's word (+0x218) is a
 * guest address, read through HOST(); the decomp read 8 bytes there.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008; Decision 0009; Decision 0012.
 *
 * Direction 0 resets the category to 0, 2 advances it (wrapping at 5) and 3 steps it
 * back; 0, 1 and 2 then skip forward over categories whose item list is empty (lists 3,
 * 0, 1, 2, 4 by category), 3 backward, at most five times. When the category changed,
 * the page, the row and the pager's +0x0C are reset.
 */

/* The shop screen task (task.h): the item lists are slot 3, retail +0x30, host +0x40. */

/* Task slot n of a task (task.h): retail +0x24 + 4n, host +0x28 + 8n. */
/* The child task named by the shop state's word at retail offset `offset` (guest.h). */

/*
 * shop_step_item_category: steps the shop screen's item category, skipping empty ones.
 *
 * Game: inferred the category switch of the shop's item lists (five categories); not
 *   confirmed in a run.
 * In: object, the shop screen's root task (slot 0 state; its +0x218 word names the item list
 *   child, whose slot 3 cursor holds the category at +0x1C); arg, the direction (0 reset to
 *   the first, 1 keep, 2 next, 3 previous; 0-2 then skip forward over empty lists, 3 back);
 *   shop_screen_task's slot 3 item list counts.
 * Out: nothing.
 * Side effects: writes the category; when it changed, resets the page, the row and the pager's
 *   +0x0C (slot 5).
 * Confirmed: read from code; its slot 3 read at host +0x40 is the reference shop_has_items and
 *   shop_item_count_by_category were wrong against (PR #54, the development notes).
 *   Called from shop_item_transaction_menu.
 */
void shop_step_item_category(u8 *object, u32 arg)
{
    u8 *owner = TASK_SLOT(object, 0);
    u8 *state = STATE_TASK(owner, 0x218);
    u8 *descriptor = TASK_SLOT(state, 3);
    u16 mode = *(u16 *)(descriptor + 0x1C);
    int direction = (u8)arg;
    u16 value;
    int i;

    switch (direction) {
    case 0:
        *(u16 *)(descriptor + 0x1C) = 0;
        goto forward;
    case 2:
        if (*(u16 *)(descriptor + 0x1C) == 4) {
            *(u16 *)(descriptor + 0x1C) = 0;
        } else {
            *(u16 *)(descriptor + 0x1C) += 1;
        }
    case 1:
forward:
        for (i = 0; i < 5; i++) {
            descriptor = TASK_SLOT(STATE_TASK(TASK_SLOT(object, 0), 0x218), 3);
            switch (*(u16 *)(descriptor + 0x1C)) {
            case 0: value = ((u32 *)SHOP_ITEM_LISTS(shop_screen_task))[0xF3]; break;
            case 1: value = ((u32 *)SHOP_ITEM_LISTS(shop_screen_task))[0]; break;
            case 2: value = ((u32 *)SHOP_ITEM_LISTS(shop_screen_task))[0x51]; break;
            case 3: value = ((u32 *)SHOP_ITEM_LISTS(shop_screen_task))[0xA2]; break;
            case 4: value = ((u32 *)SHOP_ITEM_LISTS(shop_screen_task))[0x144]; break;
            default: value = 0; break;
            }
            if (value == 0) {
                descriptor = TASK_SLOT(state, 3);
                *(u16 *)(descriptor + 0x1C) += 1;
                descriptor = TASK_SLOT(state, 3);
                if (*(u16 *)(descriptor + 0x1C) == 5) {
                    *(u16 *)(descriptor + 0x1C) = 0;
                }
            } else {
                break;
            }
        }
        descriptor = TASK_SLOT(state, 3);
        if ((int)mode != (int)*(u16 *)(descriptor + 0x1C)) {
            *(u16 *)(descriptor + 0x18) = 0;
            descriptor = TASK_SLOT(state, 3);
            *(u16 *)(descriptor + 0x1A) = 0;
            *(u16 *)(TASK_SLOT(state, 5) + 0x0C) = 0;
        }
forward_return:
        return;
    case 3:
        goto backward_setup;
    default:
        goto forward_return;
    }

backward_setup:
    if (mode == 0) {
        descriptor = TASK_SLOT(state, 3);
        *(u16 *)(descriptor + 0x1C) = 5;
    }
    descriptor = TASK_SLOT(state, 3);
    *(u16 *)(descriptor + 0x1C) -= 1;
    for (i = 0; i < 5; i++) {
        descriptor = TASK_SLOT(STATE_TASK(TASK_SLOT(object, 0), 0x218), 3);
        switch (*(u16 *)(descriptor + 0x1C)) {
        case 0: value = ((u32 *)SHOP_ITEM_LISTS(shop_screen_task))[0xF3]; break;
        case 1: value = ((u32 *)SHOP_ITEM_LISTS(shop_screen_task))[0]; break;
        case 2: value = ((u32 *)SHOP_ITEM_LISTS(shop_screen_task))[0x51]; break;
        case 3: value = ((u32 *)SHOP_ITEM_LISTS(shop_screen_task))[0xA2]; break;
        case 4: value = ((u32 *)SHOP_ITEM_LISTS(shop_screen_task))[0x144]; break;
        default: value = 0; break;
        }
        if (value == 0) {
            descriptor = TASK_SLOT(state, 3);
            if (*(u16 *)(descriptor + 0x1C) == 0) {
                *(u16 *)(descriptor + 0x1C) = 5;
            }
            descriptor = TASK_SLOT(state, 3);
            *(u16 *)(descriptor + 0x1C) -= 1;
        } else {
            break;
        }
    }

    descriptor = TASK_SLOT(state, 3);
    if ((int)mode != (int)*(u16 *)(descriptor + 0x1C)) {
        *(u16 *)(descriptor + 0x18) = 0;
        descriptor = TASK_SLOT(state, 3);
        *(u16 *)(descriptor + 0x1A) = 0;
        *(u16 *)(TASK_SLOT(state, 5) + 0x0C) = 0;
    }
}

/* --- 0x801B93E8: the item id under the transaction menu's cursor --- */

/*
 * Departure from the decomp: the shop screen task and its children have the host task header (task.h), so
 * their slots are read through SkiesTask: the screen's state (slot 0), the item list
 * child's cursor (slot 3) and the screen's item lists (slot 3, host +0x40); the decomp
 * read them at their retail offsets +0x24 and +0x30 and at host +0x30. The state keeps
 * its retail layout (shop_screen_create_task), so the list child's word (+0x218) is a guest
 * address, read through HOST(); the decomp read 8 bytes there. The item lists hold
 * guest addresses in 32-bit words (shop_state.h); the decomp read them as 8-byte
 * pointers at an 8-byte stride.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008; Decision 0009; Decision 0012.
 *
 * Returns the id of the item at the cursor's page * 6 + row in the list of its
 * category, or -1 when there is none.
 */

/* The item lists (src/game/include/shop_state.h): five groups of a count word and 80 item
 * words, 0x51 words apart; each item word is the guest address of the item's id
 * (shop_list_sellable_items, shop_list_buy_back_items store them with GUEST()). The decomp named the groups by
 * the transaction mode that reads them: modes 1, 2, 3, 0, 4 read groups 0 to 4. */

/* The shop screen task (task.h): the item lists are slot 3, retail +0x30, host +0x40. */

/* Task slot n of a task (task.h): retail +0x24 + 4n, host +0x28 + 8n. */
/* The child task named by the shop state's word at retail offset `offset` (guest.h). */

s32 shop_transaction_cursor_item(void *object)
{
    u8 *owner;
    u8 *descriptor;
    ValueTable *table;
    s16 *value;
    u16 index;
    u16 mode;
    s32 result = -1;

    owner = TASK_SLOT(object, 0);
    owner = STATE_TASK(owner, 0x218);
    descriptor = TASK_SLOT(owner, 3);
    mode = *(u16 *)(descriptor + 0x1C);
    index = (u16)(*(u16 *)(descriptor + 0x18) * 6 +
                  *(u16 *)(descriptor + 0x1A));

    switch (mode) {
    case 0:
    case 1:
    case 2:
    case 3:
    case 4: {
        static const u8 group_of_mode[5] = {3, 0, 1, 2, 4};
        GuestPtr word;

        table = ((ValueTable *)SHOP_ITEM_LISTS(shop_screen_task));
        word = table->words[1 + 0x51 * group_of_mode[mode] + index];
        value = (s16 *)HOST(word);
        if (value != 0) {
            result = *value;
        }
        break;
    }
    default:
        break;
    }

    return result;
}

/* --- 0x801B94F0: does the shop screen have any items --- */

/* Returns 1 when the sum of the five menu counters (first word of each
 * 0x144-byte record at root +0x30) is nonzero.
 */
s32 shop_has_items(void) {
    s32 *values = ((s32 *)SHOP_ITEM_LISTS(shop_screen_task));
    s32 sum = values[0xF3];

    sum += values[0x00];
    sum += values[0x51];
    sum += values[0xA2];
    sum += values[0x144];

    return (s32)(((u32)(-sum) | (u32)sum) >> 31);
}

/* --- 0x801B952C: shop item list count by category --- */

/* Returns the low 16 bits of one of the five menu counters by selector
 * (0..4); other selectors give 0.
 */
u16 shop_item_count_by_category(u32 item_id) {
    switch ((u16)item_id) {
    case 0:
        return ((u32 *)SHOP_ITEM_LISTS(shop_screen_task))[0xF3];
    case 1:
        return ((u32 *)SHOP_ITEM_LISTS(shop_screen_task))[0];
    case 2:
        return ((u32 *)SHOP_ITEM_LISTS(shop_screen_task))[0x51];
    case 3:
        return ((u32 *)SHOP_ITEM_LISTS(shop_screen_task))[0xA2];
    case 4:
        return ((u32 *)SHOP_ITEM_LISTS(shop_screen_task))[0x144];
    default:
        return 0;
    }
}

/* --- 0x801B95C8: list the items the shop can buy back --- */

/*
 * Departure from the decomp: the
 * list it fills is group 4 of the shop screen task's item lists (slot 3,
 * shop_state.h), which keep their retail layout: a u32 count and 32-bit words, as
 * shop_item_transaction_menu passes them (`u32 items[0x50]`) and shop_draw_item_list_page, shop_step_item_category, shop_has_items
 * and shop_item_count_by_category read them. The decomp stored 110 8-byte host pointers, 0x370 bytes
 * from group 4's words, past the end of the 0x6CC-byte block (shop_screen_create_task); retail's
 * 110 words end exactly at it. A word holds the guest address of the item record
 * (guest.h; the records are retail data in game_progress), stored with GUEST().
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008; Decision 0012.
 *
 * Clears the 110-word list and appends every occupied item of the 0xA0C and 0xAAC
 * groups (40 slots each) that has a non-zero sale value and more copies held than
 * shop_equipped_count reports in use, then every occupied item of the 0x994 group (30 slots)
 * with a non-zero sale value. Returns the number appended.
 */

/*
 * Body of the accepted same-unit function item_sell_price (scale * factor / 100),
 * which retail inlines at each of the three uses below.
 */
static inline u32 item_sell_value(int value)
{
    u8 scale;
    u16 factor;

    value = (s16)value;
    scale = item_price_scale(value);

    if (scale == 0) {
        return 0;
    }

    factor = item_base_price(value);
    return ((u32)scale * factor) / 100;
}

/*
 * Clears the 110-entry list and appends every occupied item of the 0xA0C and
 * 0xAAC groups (40 slots each) that has a non-zero value and more copies held
 * than shop_equipped_count reports in use, then every occupied item of the 0x994 group
 * (30 slots) with a non-zero value. Returns the number of entries written.
 */
s32 shop_list_buy_back_items(GuestPtr *out)
{
    u32 n;
    GuestPtr *p;
    u32 i;
    InventoryCell *items0;
    InventoryCell *items1;
    InventoryCell *items2;
    s32 found;

    p = out;
    for (n = 0; n < 110; n++) {
        *p++ = 0;
    }
    found = 0;
    items0 = game_progress.cells_A0C;
    for (i = 0; i < 40; items0++, i++) {
        if (items0->id == -1) {
            continue;
        }
        if (item_sell_value((u16)items0->id) != 0 && items0->count - shop_equipped_count(items0->id) > 0) {
            *out++ = GUEST(items0);
            found++;
        }
    }
    items1 = game_progress.cells_AAC;
    for (i = 0; i < 40; items1++, i++) {
        if (items1->id == -1) {
            continue;
        }
        if (item_sell_value((u16)items1->id) != 0 && items1->count - shop_equipped_count(items1->id) > 0) {
            *out++ = GUEST(items1);
            found++;
        }
    }
    items2 = game_progress.cells_994;
    for (i = 0; i < 30; items2++, i++) {
        if (items2->id == -1) {
            continue;
        }
        if (item_sell_value((u16)items2->id) != 0) {
            *out++ = GUEST(items2);
            found++;
        }
    }
    return found;
}

/* --- 0x801B9810: list the sellable items of an item table --- */

/*
 * Departure from the decomp: the list it fills is a group of the shop screen task's item lists (slot 3,
 * shop_state.h), which keep their retail layout: a u32 count and 0x50 32-bit words, as
 * shop_item_transaction_menu passes them (`u32 items[0x50]`) and shop_draw_item_list_page, shop_step_item_category, shop_has_items
 * and shop_item_count_by_category read them. The decomp stored 8-byte host pointers, which overran the
 * group into the next one. A word holds the guest address of the item record (guest.h;
 * the tables are retail data in game_progress), stored with GUEST(). Its callees are
 * declared with their definitions' s32 parameters (Decision 0013).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008; Decision 0012.
 *
 * Clears `count` words of the list, then appends every occupied item of the table that
 * has more copies held than shop_equipped_count reports in use and a non-zero sale value
 * (scale * factor / 100), and returns the number appended.
 */

s32 shop_list_sellable_items(ShopListSellableItemsItem *items, GuestPtr *out, u32 count)
{
    u32 n;
    GuestPtr *p;
    u32 i;
    s32 found;
    s16 id;
    u32 kind;
    u32 value;

    p = out;
    for (n = 0; n < count; n++) {
        *p++ = 0;
    }
    for (i = 0, found = 0; i < count; items++, i++) {
        if (items->id_00 == -1) {
            continue;
        }
        if (items->needed_02 - (u16)shop_equipped_count(items->id_00) <= 0) {
            continue;
        }
        id = (u16)items->id_00;
        kind = (u8)item_price_scale(id);
        if (kind == 0) {
            value = 0;
        } else {
            value = ((u16)item_base_price(id) * kind) / 100;
        }
        if (value != 0) {
            *out++ = GUEST(items);
            found++;
        }
    }
    return found;
}

/* --- 0x801B995C: count how many of an item are equipped --- */

/*
 * shop_equipped_count: count how many of an item are equipped.
 *
 * Game: how many copies of an item the party is using, from the shop's copy of the party: weapons,
 *   armour and accessories over the party slots, ship cannons over the four cannon slots, ship
 *   accessories over the three accessory slots.
 * In: id (the item).
 * Out: the count (0 for other kinds).
 * Side effects: none.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
u16 shop_equipped_count(s32 id)
{
    s32 count;
    u32 i;

    switch (item_category(id)) {
    case 0:
        count = 0;
        for (i = 0; i < SHOP_STATE(shop_screen_task)->count_35; i++) {
            if (SHOP_STATE(shop_screen_task)->party_38[i].equipment_0A[0] == (s16)id) {
                count++;
            }
        }
        break;
    case 1:
        count = 0;
        for (i = 0; i < SHOP_STATE(shop_screen_task)->count_35; i++) {
            if (SHOP_STATE(shop_screen_task)->party_38[i].equipment_0A[1] == (s16)id) {
                count++;
            }
        }
        break;
    case 2:
        count = 0;
        for (i = 0; i < SHOP_STATE(shop_screen_task)->count_35; i++) {
            if (SHOP_STATE(shop_screen_task)->party_38[i].equipment_0A[2] == (s16)id) {
                count++;
            }
        }
        break;
    case 5:
        count = 0;
        for (i = 0; i < 4; i++) {
            if (SHOP_STATE(shop_screen_task)->parts_D8[i].id_00 == (s16)id) {
                count++;
            }
        }
        break;
    case 6:
        count = 0;
        for (i = 0; i < 3; i++) {
            if (SHOP_STATE(shop_screen_task)->accessories_10A[i] == (s16)id) {
                count++;
            }
        }
        break;
    default:
        count = 0;
        break;
    }
    return count;
}
