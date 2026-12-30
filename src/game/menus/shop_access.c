/*
 * shop_access: the shop's view for the regression bot (shop_access.h), as card_access.c is the
 * save menu's. Not a retail function; it reads the shop screen task (shop_state.h) and writes
 * nothing of the game's.
 */

#include "../../features/scripting/mod_rules.h"
#include "game_progress.h"
#include "shop_access.h"
#include "shop_state.h"

typedef signed char s8;
typedef unsigned char u8;
typedef signed short s16;
typedef unsigned short u16;
typedef signed int s32;
typedef unsigned int u32;

#define LIST_WIDGET 8  /* the child task that draws the goods, */
#define CURSOR_SLOT 3  /* and its slot with the cursor (list_windows.c, ShopWidget) */
#define ROWS 6
#define ENTRIES 48

/* The task's state while each screen runs (shop_screen_task_step). */
enum { SCREEN_FIRST = 5, SCREEN_BUY = 6, SCREEN_SELL = 7 };

#define KINDS 5
#define SHIP_CANNON 5 /* item_category, */
#define SHIP_ACCESSORY 6
#define CANNON_PLACES 4
#define ACCESSORY_PLACES 3

/* The goods, slot 2 of the screen task (list_windows.c, ShopList). */
typedef struct ShopGoods {
    u8 pad_00[4];
    u16 page_count_04;
    u16 count_06;
    struct {
        s8 sold_out_00;
        s8 kind_01;
        s16 item_02;
        u8 pad_04[2];
    } entries_08[ENTRIES];
} ShopGoods;

typedef struct ShopGoodsCursor {
    u8 pad_00[0x18];
    u16 page_18;
    u16 row_1A;
    u16 kind_1C; /* Sell */
} ShopGoodsCursor;

extern SkiesTask *shop_screen_task;
extern u32 shop_screen_open;
extern u8 shop_kind; /* 1 for the Sailors' Guild, whose screens are others */

s32 item_base_price(s32 item_id);
s32 inventory_owned_count(s32 item_id);
s32 item_category(s32 item_id);
u16 shop_equipped_count(s32 id);
s32 shop_transaction_cursor_item(void *object);

/* The cursor of the list on screen, the goods or the bag; 0 before there is one. */
static const ShopGoodsCursor *cursor_of(const ShopState *shop) {
    const SkiesTask *list = HOST(shop->tasks_1F8[LIST_WIDGET]);
    return list != 0 ? list->slots[CURSOR_SLOT] : 0;
}

int shop_view(ShopView *view) {
    const ShopState *shop;
    const ShopGoodsCursor *cursor;

    if (shop_screen_open == 0 || shop_screen_task == 0 || shop_kind != 0 || shop_screen_task->slots[0] == 0) {
        return 0;
    }
    shop = SHOP_STATE(shop_screen_task);
    view->where = SHOP_VIEW_WAITS;
    view->state = shop_screen_task->state << 8;
    view->choice = shop->unknown_000[1];
    view->page = view->row = view->kind = view->ship = 0;
    view->item = shop->item_06;
    view->count = shop->quantity_04;
    if (shop_screen_task->state == SCREEN_FIRST) {
        view->state |= shop->unknown_000[2];
        if (shop->unknown_000[2] == 3) {
            view->where = SHOP_VIEW_FIRST;
        }
    } else if (shop_screen_task->state == SCREEN_BUY) {
        view->state |= shop->mode_03;
        switch (shop->mode_03) {
        case 3:
            cursor = cursor_of(shop);
            if (cursor != 0) {
                view->page = cursor->page_18;
                view->row = cursor->row_1A;
                view->where = SHOP_VIEW_LIST;
            }
            break;
        case 5:
            view->where = SHOP_VIEW_COUNT;
            break;
        case 12: /* one member, several, a ship */
        case 16:
        case 20:
            view->ship = shop->mode_03 == 20;
            view->row = shop->member_0A;
            view->where = SHOP_VIEW_WEAR;
            break;
        }
    } else if (shop_screen_task->state == SCREEN_SELL) { /* shop_item_transaction_menu */
        view->state |= shop->mode_03;
        cursor = cursor_of(shop);
        if (cursor != 0 && (shop->mode_03 == 3 || shop->mode_03 == 6 || shop->mode_03 == 9)) {
            view->kind = cursor->kind_1C;
            view->page = cursor->page_18;
            view->row = cursor->row_1A;
            view->item = shop_transaction_cursor_item(shop_screen_task); /* +0x06 is a frame late */
            view->where = shop->mode_03 == 3 ? SHOP_VIEW_KINDS : shop->mode_03 == 6 ? SHOP_VIEW_BAG : SHOP_VIEW_SOLD;
        }
    }
    return 1;
}

int shop_view_goods(int item, int *page, int *row) {
    const ShopGoods *goods = shop_screen_task->slots[2];
    int i;

    for (i = 0; i < goods->page_count_04 * ROWS && i < ENTRIES; i++) {
        if (goods->entries_08[i].item_02 == item && goods->entries_08[i].sold_out_00 == 0) {
            *page = i / ROWS;
            *row = i % ROWS;
            return 1;
        }
    }
    return 0;
}

int shop_view_owned(int item) {
    return inventory_owned_count(item);
}

/* The limits of shop_buy_count_step. */
int shop_view_most(int item) {
    u32 price = (u16)item_base_price(item);
    u32 most = (u32)(skies_rule_shop_hold_limit() - shop_view_owned(item));
    u32 gold = *(const u32 *)((const u8 *)&game_progress + 0x34C);

    if ((s32)most <= 0) {
        return 0;
    }
    return (int)(price != 0 && gold / price < most ? gold / price : most);
}

int shop_view_gold(void) {
    return (int)game_progress.gold;
}

/* The lists by kind are groups 3, 0, 1, 2 and 4 (shop_transaction_cursor_item). */
int shop_view_for_sale(int item, int *kind, int *page, int *row) {
    static const u8 group_of_kind[KINDS] = {3, 0, 1, 2, 4};
    int k;
    u32 i;

    for (k = 0; k < KINDS; k++) {
        const ShopItemList *list = &SHOP_ITEM_LISTS(shop_screen_task)->lists[group_of_kind[k]];
        for (i = 0; i < list->count_00 && i < sizeof(list->items_04) / sizeof(list->items_04[0]); i++) {
            const s16 *cell = HOST(list->items_04[i]);
            if (cell != 0 && *cell == item) {
                *kind = k;
                *page = (int)i / ROWS;
                *row = (int)i % ROWS;
                return 1;
            }
        }
    }
    return 0;
}

/* As shop_sell_count_step counts them. */
int shop_view_spare(int item) {
    int spare = shop_view_owned(item) - shop_equipped_count(item);
    return spare > 0 ? spare : 0;
}

int shop_view_fitted(int item, int place) {
    if (item_category(item) == SHIP_CANNON && place >= 0 && place < CANNON_PLACES) {
        return game_progress.ship_parts[place];
    }
    if (item_category(item) == SHIP_ACCESSORY && place >= 0 && place < ACCESSORY_PLACES) {
        return game_progress.ship_items_158A[place];
    }
    return -1;
}
