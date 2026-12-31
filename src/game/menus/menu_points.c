/*
 * menu_points: what a click in the field menu, a shop, the save menu or the title points at, and the
 * next button toward it (menu_points.h). Not a retail function: it reads the menus' own records, as
 * field_menu_access.c, shop_access.c and card_access.c do for the bot, and writes nothing of the
 * game's.
 *
 * Every place comes from what the menus draw with: a field-menu node's window (PanelRecord), a list's
 * six rows of 24 units, the arrows a screen puts over a window that turns, and the shop's and the
 * save menu's panels.
 */

#include "menu_points.h"
#include "card_access.h"
#include "card_menu.h"
#include "field_menu_access.h"
#include "game_progress.h"
#include "menu_page.h"
#include "menu_payload.h"
#include "panel_record.h"
#include "shop_access.h"
#include "shop_state.h"
#include "sprite.h"
#include "task.h"

/* The pad's buttons (dolphin/pad.h, which the game's sources do without). */
enum {
    PAD_BUTTON_LEFT = 0x0001,
    PAD_BUTTON_RIGHT = 0x0002,
    PAD_BUTTON_DOWN = 0x0004,
    PAD_BUTTON_UP = 0x0008,
    PAD_TRIGGER_R = 0x0020,
    PAD_TRIGGER_L = 0x0040,
    PAD_BUTTON_A = 0x0100,
    PAD_BUTTON_B = 0x0200
};

extern unsigned char menu_page_records[];
extern int inventory_query_row_count(int member, int category, int mode, int page);
extern int inventory_query_page_count(int member, int category, int mode, int page);
extern void *field_menu_build_current_query(void *query);
extern int equipment_page_count_pages(void);
extern int field_menu_list_node_8d_or_8f(void);
extern int field_menu_list_node_8e_or_90(void);
extern int field_menu_list_mode_is_1(void);
extern int field_menu_list_columns(void);
extern int field_menu_list_entry_found(int column, int row, int columns);
extern int skies_save_files; /* --save-files: the save menu's list has pages */
extern int card_menu_any_display_animating(SkiesTask *task);
extern const unsigned char card_menu_slot_row_moves[][6]; /* a file's display is the first */
extern int field_menu_open;
extern SkiesTask *shop_screen_task;
extern unsigned int shop_screen_open;
extern SkiesTask *title_menu_task;
extern unsigned char title_menu_sprite1[], title_menu_sprite4[]; /* "New Game" and "Continue" */
extern unsigned char title_menu_sprite2[], title_menu_sprite3[]; /* and the hand beside each */
extern int skies_new_game_plus_offered(void);
extern int title_menu_selected(void);
extern int title_menu_enabled(int line);

/* The field menu's screens that field_menu_access.h has no name for. */
enum {
    SCREEN_JOURNAL_MENU = 2, /* what the party screen's last line opens */
    SCREEN_CREW = 13,
    SCREEN_CREW_MEMBER = 14,
    SCREEN_JOURNAL = 15,
    SCREEN_JOURNAL_LIST = 16,
    SCREEN_JOURNAL_ENTRY = 17,
    SCREEN_SETTINGS = 18,
    SCREEN_MURALS = 19
};

/* The parts of a menu a spot can be. */
enum {
    PART_NONE,
    PART_LINE,   /* a line: up or down to it, then A */
    PART_TAB,    /* a tab: left or right to it */
    PART_CHOICE, /* a setting's line and value: to both, then A */
    PART_CELL,   /* the journal's list: a line of one of the page's two columns */
    PART_SPREAD, /* and the page beside it */
    PART_KIND,   /* what Sell lists: B out of the list, then right to it */
    PART_BUTTON  /* one press, whatever the cursor is on */
};

#define ROW_HEIGHT 24.0f
#define ROWS 6
#define WINDOW_PITCH 64.0f /* the field menu's windows, one under another */
#define SLOT_HEIGHT 80.0f /* a piece of gear's window: they stand 88 apart (three_slot_page_place_windows) */
#define WINDOW_WIDTH 320.0f
#define SETTING_WIDTH 360.0f
#define CREW_TOP 155.0f /* the crew's posts, in a window 480 wide */
#define CREW_WIDTH 480.0f
#define LIST_X 328.0f /* the field menu's lists: their windows stand at (328, 204) */
#define LIST_FIRST_ROW 216.0f
#define LIST_END 360.0f
#define TAB_WIDTH 48.0f
#define TABS_X 335.0f
#define ARROWS_ABOVE 28.0f /* the arrows over a window that turns, */
#define ARROWS_BELOW 10.0f /* which reach this far into it */
#define ARROW_LEFT 38.0f   /* and where they are across it */
#define ARROW_RIGHT 283.0f
#define ARROW_SPAN 20.0f
#define JOURNAL_ARROW_RIGHT 578.0f

static int inside(const MenuPoint *at, float shift, float left, float top, float right, float bottom) {
    const float x = at->x + shift;
    return x >= left && x < right && at->y >= top && at->y < bottom;
}

static const MenuPageRecord *page(int screen) {
    return (const MenuPageRecord *)(const void *)menu_page_records + screen;
}

/* A shown node's window, 0 for none. */
static const PanelRecord *window(int node) {
    const MenuPayload *payload;
    if (menu_screen_table.nodes_10[node] == 0) {
        return 0;
    }
    payload = MENU_PAYLOAD(MENU_NODE(node));
    return payload != 0 && payload->shown == 1 ? &payload->panel : 0;
}

static int in_box(const MenuPoint *at, int node, float width, float height) {
    const PanelRecord *w = window(node);
    return w != 0 && inside(at, 0.0f, w->top_right_x, w->top_right_y, w->top_right_x + width, w->top_right_y + height);
}

static int in_window(const MenuPoint *at, int node, float width) {
    return in_box(at, node, width, WINDOW_PITCH);
}

/* The arrows over a window: the button of the one at a place, 0 off them. `apart` is the right one's place. */
static int arrows(const MenuPoint *at, int node, float apart, int left, int right) {
    const PanelRecord *w = window(node);
    float across;

    if (w == 0 || at->y < w->top_right_y - ARROWS_ABOVE || at->y >= w->top_right_y + ARROWS_BELOW) {
        return 0;
    }
    across = at->x - w->top_right_x;
    return across >= ARROW_LEFT - ARROW_SPAN && across < ARROW_LEFT + ARROW_SPAN ? left
           : across >= apart - ARROW_SPAN && across < apart + ARROW_SPAN        ? right
                                                                                 : 0;
}

static int spot_is(MenuSpot *spot, int part, int index) {
    spot->part = part;
    spot->index = index;
    spot->button = 0;
    return 1;
}

static int spot_button(MenuSpot *spot, int button) {
    spot->part = PART_BUTTON;
    spot->index = 0;
    spot->button = (unsigned short)button;
    return button != 0;
}

/* ---- the field menu ---- */

static int member(void) {
    return game_progress.party[page(FIELD_MENU_PARTY)->lists[0].selected];
}

/* The menus' query (inventory_query_run): six rows. */
typedef struct MenuQuery {
    unsigned char head_00[0x10];
    struct {
        signed char shown_00;
        unsigned char pad_01[3];
        short targets_04; /* 1 one of the party, 2 all of it (item_use_screen_input) */
        unsigned char pad_06[0x0E];
    } rows_10[ROWS];
} MenuQuery;

/* The lines of the list on a screen's right, and in `pages` how many pages it has. */
static int list_lines(int screen, int *pages) {
    const MenuPageRecord *now = page(screen);
    MenuQuery smoves;
    int category, mode, who = member(), lines;

    *pages = 1;
    switch (screen) {
    case FIELD_MENU_ITEMS:
        category = now->lists[1].selected;
        mode = 0;
        break;
    case FIELD_MENU_MAGIC:
        category = now->lists[1].selected;
        mode = 1;
        break;
    case FIELD_MENU_GEAR_LIST:
        category = page(FIELD_MENU_GEAR)->lists[0].selected + 1;
        mode = 3;
        break;
    case FIELD_MENU_PARTS:
        who = page(FIELD_MENU_SHIP)->lists[0].selected;
        category = page(FIELD_MENU_SHIP)->lists[2].selected + 6;
        mode = 4;
        break;
    case FIELD_MENU_SMOVES: {
        extern void inventory_query_run(void *query, int member, int category, int selected, int mode);
        inventory_query_run(&smoves, who, 0, 0, 2);
        for (lines = 0; lines < ROWS && smoves.rows_10[lines].shown_00 != 0; lines++) {
        }
        return lines;
    }
    default:
        return 0;
    }
    *pages = screen == FIELD_MENU_PARTS ? equipment_page_count_pages()
                                        : inventory_query_page_count(who, category, mode, now->lists[4].selected);
    return inventory_query_row_count(who, category, mode, now->lists[4].selected);
}

/* The list on the right: its lines, and the arrows under them. */
static int list_at(const MenuPoint *at, int screen, MenuSpot *spot) {
    int pages, row;
    const int lines = list_lines(screen, &pages);

    if (at->x < LIST_X || at->y < LIST_FIRST_ROW) {
        return 0;
    }
    row = (int)((at->y - LIST_FIRST_ROW) / ROW_HEIGHT);
    if (row < lines && row < ROWS) {
        return spot_is(spot, PART_LINE, row);
    }
    if (screen == FIELD_MENU_ITEMS && page(screen)->mode == 0) {
        return 0; /* on the tabs, where left and right turn those, it draws no arrows (selection_editor_place_markers) */
    }
    if (pages > 1 && at->y >= LIST_END && at->y < LIST_END + ARROWS_ABOVE) {
        return spot_button(spot, at->x < LIST_X + WINDOW_WIDTH * 0.5f ? PAD_BUTTON_LEFT : PAD_BUTTON_RIGHT);
    }
    return 0;
}

/* A row of tabs 48 units apart: the one at a place, or -1. */
static int tab_at(const MenuPoint *at, float left, float top, unsigned int enabled) {
    const int tab = (int)((at->x - left) / TAB_WIDTH);
    return at->x >= left && at->y >= top && at->y < top + TAB_WIDTH && tab < 8 && (enabled & (1u << tab)) ? tab : -1;
}

/* A screen's windows, one a line: the first one's node, and how many. */
static int windows_of(int screen, int *first) {
    switch (screen) {
    case FIELD_MENU_PARTY:
        *first = 0;
        return 6;
    case FIELD_MENU_TARGET:
        *first = 0;
        return 5;
    case SCREEN_JOURNAL_MENU:
        *first = 0x1A;
        return 5;
    case FIELD_MENU_MEMBER:
        *first = 0x1F;
        return 4;
    case FIELD_MENU_GEAR:
        *first = 0x5A;
        return 3;
    case FIELD_MENU_SHIP:
        *first = page(screen)->lists[2].selected == 0 ? 0x7A : 0x7F;
        return page(screen)->lists[2].selected == 0 ? 5 : 3;
    case SCREEN_CREW_MEMBER:
        *first = 0x85;
        return 2;
    case SCREEN_JOURNAL:
        *first = 0x87;
        return 2;
    case SCREEN_SETTINGS:
        *first = 0x91;
        return 3;
    default:
        return 0;
    }
}

/* Whether the thing being used is for one of the party (the target screen), not all of it. */
static int one_target(void) {
    MenuQuery query;
    const int *cursor = field_menu_build_current_query(&query);
    return query.rows_10[cursor[1]].targets_04 == 1;
}

static int field_turning(int screen) {
    const int mode = page(screen)->mode;
    return screen == SCREEN_CREW_MEMBER ? mode == 6
           : screen == SCREEN_JOURNAL_LIST || screen == SCREEN_JOURNAL_ENTRY ? mode != 6 : 0;
}

static int field_at(const MenuPoint *at, int screen, MenuSpot *spot) {
    const MenuPageRecord *now = page(screen);
    int first, i, button = 0;
    const int count = windows_of(screen, &first);

    /* The arrows over the member's window turn to the next one, as L and R do. */
    if (menu_screen_table.count_0C > 1 &&
        (screen == FIELD_MENU_MEMBER || screen == FIELD_MENU_MAGIC || screen == FIELD_MENU_GEAR ||
         (screen == FIELD_MENU_SMOVES && now->mode != 5))) {
        button = arrows(at, page(FIELD_MENU_PARTY)->lists[0].selected, ARROW_RIGHT, PAD_TRIGGER_L, PAD_TRIGGER_R);
    } else if (screen == SCREEN_CREW_MEMBER) {
        button = arrows(at, 0x85, ARROW_RIGHT, PAD_TRIGGER_L, PAD_TRIGGER_R);
    } else if (screen == SCREEN_JOURNAL_ENTRY) {
        button = arrows(at, field_menu_list_node_8e_or_90(), JOURNAL_ARROW_RIGHT, PAD_TRIGGER_L, PAD_TRIGGER_R);
    } else if (screen == FIELD_MENU_PARTY) {
        button = arrows(at, 6 + now->lists[4].selected, ARROW_RIGHT, PAD_BUTTON_LEFT, PAD_BUTTON_RIGHT);
    } else if (screen == FIELD_MENU_SHIP) {
        button = arrows(at, first, ARROW_RIGHT, PAD_BUTTON_LEFT, PAD_BUTTON_RIGHT);
    }
    if (button == 0 && screen == FIELD_MENU_MEMBER) { /* its three pages of figures, on the right */
        static const unsigned char pages[] = {0x23, 0x27, 0x2C};
        button = now->lists[4].selected < 3 ? arrows(at, pages[now->lists[4].selected], ARROW_RIGHT, PAD_BUTTON_LEFT, PAD_BUTTON_RIGHT) : 0;
    }
    if (button != 0) {
        return spot_button(spot, button);
    }

    for (i = 0; i < count; i++) {
        if (!in_box(at, first + i, screen == SCREEN_SETTINGS ? SETTING_WIDTH : WINDOW_WIDTH,
                    screen == FIELD_MENU_GEAR ? SLOT_HEIGHT : WINDOW_PITCH) &&
            !(screen == SCREEN_CREW_MEMBER && in_window(at, 0x83 + i, WINDOW_WIDTH))) {
            continue;
        }
        if (screen == FIELD_MENU_TARGET && !one_target()) {
            return spot_button(spot, PAD_BUTTON_A);
        }
        /* The gear page sets no mask: its three are always open (three_slot_page_input). */
        if (screen != FIELD_MENU_GEAR && !(now->lists[0].enabled & (1u << i))) {
            return 0;
        }
        if (screen == SCREEN_SETTINGS) { /* the values are drawn at 146 and 258 of the line */
            const float into = at->x - window(first + i)->top_right_x;
            return into < 136.0f ? 0 : spot_is(spot, PART_CHOICE, i * 2 + (into >= 248.0f));
        }
        return spot_is(spot, PART_LINE, i);
    }

    switch (screen) {
    case FIELD_MENU_SMOVES:
        if (now->mode == 5) { /* feed them? */
            return in_window(at, 0x9B, WINDOW_WIDTH) ? spot_is(spot, PART_LINE, 0) : in_window(at, 0x9C, WINDOW_WIDTH) ? spot_is(spot, PART_LINE, 1) : 0;
        }
        return list_at(at, screen, spot);
    case FIELD_MENU_ITEMS:
    case FIELD_MENU_MAGIC:
        i = tab_at(at, TABS_X, LIST_FIRST_ROW - TAB_WIDTH, now->lists[1].enabled);
        return i >= 0 ? spot_is(spot, PART_TAB, i) : list_at(at, screen, spot);
    case FIELD_MENU_GEAR_LIST:
        if (now->mode == 0) { /* the weapon is chosen; which Moon Stone goes with it */
            const PanelRecord *w = window(0x5F);
            i = w != 0 ? tab_at(at, w->top_right_x + 15.0f, w->top_right_y, now->lists[1].enabled) : -1;
            return i >= 0 ? spot_is(spot, PART_TAB, i) : 0;
        }
        return list_at(at, screen, spot);
    case FIELD_MENU_PARTS:
        return list_at(at, screen, spot);
    case SCREEN_CREW: /* eleven posts, a line each */
        i = (int)((at->y - CREW_TOP) / ROW_HEIGHT);
        return at->y >= CREW_TOP && at->x < CREW_WIDTH && i < 11 && (now->lists[0].enabled & (1u << i)) ? spot_is(spot, PART_LINE, i) : 0;
    case SCREEN_JOURNAL_LIST: {
        const float top = field_menu_list_mode_is_1() ? 131.0f : 155.0f;
        const int column = (now->lists[4].selected & ~1) + (at->x >= 268.0f);
        if (at->x < 26.0f || at->x >= 504.0f) {
            if (at->x >= 540.0f) {
                return 0; /* past the window */
            }
            spot->from = now->lists[4].selected >> 1;
            return spot_is(spot, PART_SPREAD, at->x >= 504.0f);
        }
        i = (int)((at->y - top) / ROW_HEIGHT);
        return at->y >= top && (now->lists[0].enabled & (1u << i)) && (now->lists[4].enabled & (1u << column)) &&
                       field_menu_list_entry_found(column, i, field_menu_list_columns())
                   ? spot_is(spot, PART_CELL, column * 16 + i)
                   : 0;
    }
    case SCREEN_MURALS:
        return spot_button(spot, at->x < 320.0f ? PAD_TRIGGER_L : PAD_TRIGGER_R);
    }
    return 0;
}

static int toward(int now, int then, int less, int more) {
    return now < then ? more : now > then ? less : 0;
}

static int field_toward(const MenuSpot *spot) {
    const int screen = spot->screen;
    const MenuPageRecord *now = page(screen);
    int step;

    switch (spot->part) {
    case PART_LINE:
        if (screen == FIELD_MENU_SMOVES && now->mode == 5) {
            step = toward(now->lists[1].selected, spot->index, PAD_BUTTON_UP, PAD_BUTTON_DOWN);
            return step != 0 ? step : PAD_BUTTON_A | MENU_SPOT_LAST;
        }
        if (screen == FIELD_MENU_ITEMS && now->mode == 0) {
            return PAD_BUTTON_DOWN; /* from the tabs into the list */
        }
        step = toward(now->lists[0].selected, spot->index, PAD_BUTTON_UP, PAD_BUTTON_DOWN);
        return step != 0 ? step : PAD_BUTTON_A | MENU_SPOT_LAST;
    case PART_TAB:
        if (screen == FIELD_MENU_ITEMS && now->mode == 1) {
            return PAD_BUTTON_B; /* from the list back to the tabs */
        }
        step = toward(now->lists[1].selected, spot->index, PAD_BUTTON_LEFT, PAD_BUTTON_RIGHT);
        if (step != 0) {
            return step;
        }
        return screen == FIELD_MENU_GEAR_LIST ? PAD_BUTTON_A | MENU_SPOT_LAST : MENU_SPOT_LAST;
    case PART_CHOICE:
        step = toward(now->lists[0].selected, spot->index >> 1, PAD_BUTTON_UP, PAD_BUTTON_DOWN);
        step = step != 0 ? step : toward(now->lists[4].selected, spot->index & 1, PAD_BUTTON_LEFT, PAD_BUTTON_RIGHT);
        return step != 0 ? step : PAD_BUTTON_A | MENU_SPOT_LAST;
    case PART_CELL:
        step = toward(now->lists[4].selected, spot->index >> 4, PAD_BUTTON_LEFT, PAD_BUTTON_RIGHT);
        step = step != 0 ? step : toward(now->lists[0].selected, spot->index & 15, PAD_BUTTON_UP, PAD_BUTTON_DOWN);
        return step != 0 ? step : PAD_BUTTON_A | MENU_SPOT_LAST;
    case PART_SPREAD:
        return now->lists[4].selected >> 1 != spot->from ? MENU_SPOT_LAST : spot->index ? PAD_BUTTON_RIGHT : PAD_BUTTON_LEFT;
    }
    return MENU_SPOT_LOST;
}

/* ---- the shops (docs/game/shops.md) ---- */

/* The shop screen task's states (shop_screen_task_step), */
enum {
    SHOP_CHOICES = 5, /* Buy, Sell, Exit, or the Sailors' Guild's four */
    SHOP_BUY = 6,
    SHOP_SELL = 7,
    SHOP_DISCOVERIES = 8, /* the Guild's list */
    SHOP_EXCHANGE = 9,
    SHOP_WANTED = 10,
    SHOP_POSTER = 11
};

/* and the child tasks a click can land on. */
enum { CHILD_PRICE = 2, CHILD_CHOICE = 3, CHILD_LIST = 8, CHILD_WEAR = 14, CHILD_WEAR_DONE = 18 };

#define SHOP_WINDOW_WIDTH 252.0f /* the windows on the left, */
#define SHOP_WEAR_WIDTH 330.0f   /* and those of who wears what */
#define SHOP_LIST_ROW 12.0f      /* the list's first row, from its window */
#define SHOP_KINDS 5
#define SHOP_KINDS_X 55.0f      /* and the tabs over it */
#define WANTED_ROWS 8

typedef struct ShopCursor { /* the list's (shop_access.c) */
    unsigned char pad_00[0x18];
    unsigned short page, row, kind;
} ShopCursor;

typedef struct ShopStock { /* slot 2: what Buy, the discoveries and the exchange list */
    unsigned char pad_00[4];
    unsigned short pages, count;
    struct {
        signed char gone, kind;
        short item;
        short order;
    } entries[1];
} ShopStock;

static const PanelRecord *shop_panel(int child) {
    const SkiesTask *task = HOST(SHOP_STATE(shop_screen_task)->tasks_1F8[child]);
    return task != 0 ? task->slots[1] : 0;
}

static const ShopCursor *shop_cursor(void) {
    const SkiesTask *list = HOST(SHOP_STATE(shop_screen_task)->tasks_1F8[CHILD_LIST]);
    return list != 0 ? list->slots[3] : 0;
}

/* The bag's lists by kind are groups 3, 0, 1, 2 and 4 (shop_draw_item_list_page). */
static int bag_count(int kind) {
    static const unsigned char group[SHOP_KINDS] = {3, 0, 1, 2, 4};
    return (int)SHOP_ITEM_LISTS(shop_screen_task)->lists[group[kind]].count_00;
}

/* What takes input now, as shop_view has it for the item shops; the Guild's screens are read here. */
static int shop_where(void) {
    const ShopState *shop = SHOP_STATE(shop_screen_task);
    ShopView view;

    switch (shop_screen_task->state) {
    case SHOP_CHOICES:
        return shop->unknown_000[2] == 3 ? SHOP_VIEW_FIRST : SHOP_VIEW_WAITS;
    case SHOP_BUY:
    case SHOP_SELL:
        return shop_view(&view) ? view.where : SHOP_VIEW_WAITS;
    case SHOP_DISCOVERIES:
    case SHOP_EXCHANGE:
    case SHOP_WANTED:
        return shop->mode_03 == 2 ? SHOP_VIEW_LIST : shop->mode_03 > 2 ? SHOP_VIEW_COUNT : SHOP_VIEW_WAITS;
    case SHOP_POSTER:
        return shop->mode_03 == 2 ? SHOP_VIEW_COUNT : SHOP_VIEW_WAITS;
    default:
        return SHOP_VIEW_WAITS;
    }
}

/* The windows against the left edge. */
static int in_left(const MenuPoint *at, int child, float width) {
    const PanelRecord *w = shop_panel(child);
    return w != 0 && inside(at, at->out, w->x, w->y, w->x + width, w->y + WINDOW_PITCH);
}

/* The list's row at a place, whether it holds anything or not; -1 off it. */
static int shop_row(const MenuPoint *at, int rows) {
    const PanelRecord *w = shop_panel(CHILD_LIST);
    if (w == 0 || !inside(at, -at->out, w->x, w->y + SHOP_LIST_ROW, w->x + 400.0f + 2.0f * at->out,
                          w->y + SHOP_LIST_ROW + ROW_HEIGHT * (float)rows)) {
        return -1;
    }
    return (int)((at->y - w->y - SHOP_LIST_ROW) / ROW_HEIGHT);
}

static int shop_at(const MenuPoint *at, MenuSpot *spot) {
    const int state = shop_screen_task->state, where = shop_where();
    const PanelRecord *list = shop_panel(CHILD_LIST);
    const ShopCursor *cursor = shop_cursor();
    int i, count;

    switch (where) {
    case SHOP_VIEW_FIRST:
        for (i = 0; i < 4; i++) {
            if (in_left(at, CHILD_CHOICE + i, SHOP_WINDOW_WIDTH)) {
                return spot_is(spot, PART_LINE, i);
            }
        }
        return 0;
    case SHOP_VIEW_LIST:
    case SHOP_VIEW_KINDS:
    case SHOP_VIEW_BAG:
        if (list == 0 || cursor == 0) {
            return 0;
        }
        i = shop_row(at, state == SHOP_WANTED ? WANTED_ROWS : ROWS);
        if (state == SHOP_SELL) {
            const int tab = (int)((at->x - at->out - list->x - SHOP_KINDS_X) / TAB_WIDTH);
            if (at->x - at->out >= list->x + SHOP_KINDS_X && at->y < list->y && at->y >= list->y - TAB_WIDTH &&
                tab < SHOP_KINDS && bag_count(tab) != 0) {
                return spot_is(spot, PART_KIND, tab);
            }
            count = bag_count(cursor->kind);
            /* From the kinds, A goes into the list at its first page. */
            count -= where == SHOP_VIEW_KINDS ? 0 : cursor->page * ROWS;
        } else if (state == SHOP_WANTED) {
            count = WANTED_ROWS;
        } else {
            const ShopStock *stock = shop_screen_task->slots[2];
            count = i >= 0 && stock->entries[cursor->page * ROWS + i].item != -1 ? ROWS : 0;
        }
        if (i >= 0) {
            return i < count ? spot_is(spot, PART_LINE, i) : 0;
        }
        /* The arrows under the list. */
        if (state != SHOP_WANTED && where != SHOP_VIEW_KINDS && at->x - at->out >= list->x &&
            at->y >= list->y + SHOP_LIST_ROW + ROW_HEIGHT * ROWS &&
            at->y < list->y + SHOP_LIST_ROW + ROW_HEIGHT * ROWS + ARROWS_ABOVE) {
            return spot_button(spot, at->x < (list->x + 640.0f) * 0.5f + at->out ? PAD_BUTTON_LEFT : PAD_BUTTON_RIGHT);
        }
        return 0;
    case SHOP_VIEW_COUNT:
    case SHOP_VIEW_SOLD:
        if (state == SHOP_POSTER) {
            return spot_button(spot, at->x < 320.0f ? PAD_TRIGGER_L : PAD_TRIGGER_R);
        }
        if (state != SHOP_BUY && state != SHOP_SELL) {
            return spot_button(spot, PAD_BUTTON_A); /* a price to take, or words to read */
        }
        /* The price or the line that is lit agrees; another line does nothing, since A would buy the lit one. */
        return in_left(at, CHILD_PRICE, SHOP_WINDOW_WIDTH) || (cursor != 0 && shop_row(at, ROWS) == cursor->row)
                   ? spot_button(spot, PAD_BUTTON_A)
                   : 0;
    case SHOP_VIEW_WEAR:
        for (i = 0; i < SHOP_WEAR_DONE; i++) {
            if (in_left(at, CHILD_WEAR + i, SHOP_WEAR_WIDTH)) {
                return spot_is(spot, PART_LINE, i);
            }
        }
        return in_left(at, CHILD_WEAR_DONE, SHOP_WEAR_WIDTH) ? spot_is(spot, PART_LINE, SHOP_WEAR_DONE) : 0;
    }
    return 0;
}

static int shop_toward(const MenuSpot *spot) {
    const ShopState *shop = SHOP_STATE(shop_screen_task);
    const ShopCursor *cursor = shop_cursor();
    const int where = shop_where();
    int now, step;

    if (spot->part == PART_KIND) {
        if (where == SHOP_VIEW_BAG) {
            return PAD_BUTTON_B; /* out of the list, to the kinds */
        }
        step = where == SHOP_VIEW_KINDS && cursor != 0 ? toward(cursor->kind, spot->index, PAD_BUTTON_LEFT, PAD_BUTTON_RIGHT)
                                                      : MENU_SPOT_LOST;
        return step != 0 ? step : MENU_SPOT_LAST;
    }
    switch (where) {
    case SHOP_VIEW_KINDS:
        return PAD_BUTTON_A; /* into the list */
    case SHOP_VIEW_FIRST:
        now = shop->unknown_000[1];
        break;
    case SHOP_VIEW_LIST:
    case SHOP_VIEW_BAG:
        if (cursor == 0) {
            return MENU_SPOT_LOST;
        }
        now = cursor->row;
        break;
    case SHOP_VIEW_WEAR:
        now = shop->member_0A;
        break;
    default:
        return MENU_SPOT_LOST;
    }
    step = toward(now, spot->index, PAD_BUTTON_UP, PAD_BUTTON_DOWN);
    return step != 0 ? step : PAD_BUTTON_A | MENU_SPOT_LAST;
}

/* ---- the save menu (docs/saves.md) ---- */

#define CARD_FILES 7
#define CARD_ROW_TOP 0.0f /* a file's place, from its panel */
#define CARD_ROW_HEIGHT 104.0f
#define CARD_LIST_TOP 46.0f
#define CARD_LIST_END 372.0f
#define CARD_WINDOW_WIDTH 320.0f
#define CARD_PAGE_TOP 100.0f /* --save-files' "Page 1/14", where the console says which card */
#define CARD_PAGE_END 158.0f
enum { DISPLAY_CARD_A = 3, DISPLAY_YES = 5 };

static const PanelRecord *card_panel(int display) {
    const CardMenu *menu = CARD_MENU(card_menu_up());
    return menu->displays_20C[display] != 0 ? CARD_MENU_DISPLAY_VALUE(menu, display) : 0;
}

/* Two windows one over the other: which one a place is on. */
static int card_pair(const MenuPoint *at, int display, MenuSpot *spot) {
    int i;
    for (i = 0; i < 2; i++) {
        const PanelRecord *w = card_panel(display + i);
        if (w != 0 && inside(at, at->out, w->x, w->y, w->x + CARD_WINDOW_WIDTH, w->y + WINDOW_PITCH)) {
            return spot_is(spot, PART_LINE, i);
        }
    }
    return 0;
}

static int card_at(const MenuPoint *at, MenuSpot *spot) {
    int i;

    switch (card_menu_up()->state) {
    case CARD_STATE_CHOOSE_CARD:
        return card_pair(at, DISPLAY_CARD_A, spot);
    case CARD_STATE_YES_NO:
    case CARD_STATE_FORMAT_YES_NO:
        return card_pair(at, DISPLAY_YES, spot);
    case CARD_STATE_FILES:
        /* Its left half turns back a page, its right half on. */
        if (skies_save_files && inside(at, at->out, 0.0f, CARD_PAGE_TOP, CARD_WINDOW_WIDTH, CARD_PAGE_END)) {
            return spot_button(spot, at->x + at->out < CARD_WINDOW_WIDTH * 0.5f ? PAD_BUTTON_LEFT : PAD_BUTTON_RIGHT);
        }
        for (i = 0; at->y >= CARD_LIST_TOP && at->y < CARD_LIST_END && i < CARD_FILES; i++) {
            const PanelRecord *w = card_panel(card_menu_slot_row_moves[i][0]);
            if (w != 0 && inside(at, -at->out, w->x, w->y + CARD_ROW_TOP, 640.0f, w->y + CARD_ROW_TOP + CARD_ROW_HEIGHT)) {
                return spot_is(spot, PART_LINE, i);
            }
        }
        return 0;
    case CARD_STATE_CARD_MESSAGE:
    case CARD_STATE_SAVED:
    case CARD_STATE_WRITE_FAILED:
    case CARD_STATE_MESSAGE:
        return spot_button(spot, PAD_BUTTON_A);
    }
    return 0;
}

static int card_toward(const MenuSpot *spot) {
    const CardMenu *menu = CARD_MENU(card_menu_up());
    int step;

    switch (spot->screen) {
    case CARD_STATE_CHOOSE_CARD:
        step = toward(menu->channel_04, spot->index, PAD_BUTTON_UP, PAD_BUTTON_DOWN);
        break;
    case CARD_STATE_YES_NO:
    case CARD_STATE_FORMAT_YES_NO:
        step = toward(menu->cursor_08, spot->index, PAD_BUTTON_UP, PAD_BUTTON_DOWN);
        break;
    case CARD_STATE_FILES:
        step = toward(menu->slot_07, spot->index, PAD_BUTTON_UP, PAD_BUTTON_DOWN);
        break;
    default:
        return MENU_SPOT_LOST;
    }
    return step != 0 ? step : PAD_BUTTON_A | MENU_SPOT_LAST;
}

/* ---- the title's lines ---- */

#define TITLE_TAKES_INPUT 5 /* title_menu_step's state */
#define TITLE_ROOM 8.0f     /* round a line's letters */
#define TITLE_HAND 48.0f

static int on_letters(const MenuPoint *at, const unsigned char *group, float down) {
    const SpriteGroup *letters = (const SpriteGroup *)(const void *)group;
    const SpriteEntry *entries = HOST(letters->entries_04);
    unsigned int i;

    for (i = 0; i < letters->count_08; i++) {
        const float x = letters->origin_x_14, y = letters->origin_y_18 + down;
        if (inside(at, 0.0f, x + entries[i].x0_04 - TITLE_HAND, y + entries[i].y0_08 - TITLE_ROOM,
                   x + entries[i].x1_0C + TITLE_ROOM, y + entries[i].y1_10 + TITLE_ROOM)) {
            return 1;
        }
    }
    return 0;
}

static float hand_top(const unsigned char *group) {
    const SpriteGroup *hand = (const SpriteGroup *)(const void *)group;
    return hand->origin_y_18 + ((const SpriteEntry *)HOST(hand->entries_04))->y0_08;
}

static int title_at(const MenuPoint *at, MenuSpot *spot) {
    /* "New Game+" is two rows under "New Game" (title_line.c). */
    const float rows = 2.0f * (hand_top(title_menu_sprite3) - hand_top(title_menu_sprite2));
    const int line = on_letters(at, title_menu_sprite1, 0.0f)                                      ? 0
                     : on_letters(at, title_menu_sprite4, 0.0f)                                    ? 1
                     : skies_new_game_plus_offered() && on_letters(at, title_menu_sprite1, rows) ? 2
                                                                                                   : -1;
    return line >= 0 && title_menu_enabled(line) ? spot_is(spot, PART_LINE, line) : 0;
}

/* ---- all of them ---- */

/*
 * menu_points_open (port; menu_click.c, --mouse-camera).
 * Game: none; which of the game's own menus is up.
 * In: none.
 * Out: MENU_*: the save menu over the others, since it opens over the title.
 * Side effects: none.
 * Confirmed: docs/controls.md, "A click".
 */
int menu_points_open(void) {
    if (card_menu_up() != 0) {
        return MENU_CARD;
    }
    if (shop_screen_open != 0 && shop_screen_task != 0 && shop_screen_task->slots[0] != 0) {
        return MENU_SHOP;
    }
    if (field_menu_open != 0) {
        return MENU_FIELD;
    }
    return title_menu_task != 0 ? MENU_TITLE : MENU_NONE;
}

static int screen_of(int menu) {
    FieldMenuView view;
    switch (menu) {
    case MENU_FIELD:
        return field_menu_view(&view) ? view.screen : -1;
    case MENU_SHOP:
        return shop_screen_task->state;
    case MENU_CARD:
        return card_menu_up()->state;
    default:
        return 0;
    }
}

/*
 * menu_points_ready (port; menu_click.c).
 * Game: none.
 * In: none.
 * Out: whether the menu that is up takes a button now: no window of it is sliding.
 * Side effects: none.
 * Confirmed: docs/controls.md, "A click".
 */
int menu_points_ready(void) {
    FieldMenuView view;
    switch (menu_points_open()) {
    case MENU_FIELD:
        return field_menu_view(&view) && view.ready && !field_turning(view.screen);
    case MENU_SHOP:
        return shop_where() != SHOP_VIEW_WAITS;
    case MENU_CARD:
        return card_menu_up()->state > 3 && card_menu_up()->state < 0x1C && !card_menu_any_display_animating(card_menu_up());
    case MENU_TITLE:
        return title_menu_task->state == TITLE_TAKES_INPUT;
    default:
        return 0;
    }
}

/*
 * menu_points_at (port; menu_click.c).
 * Game: none.
 * In: a place on the screen.
 * Out: 1 and what is there, or 0.
 * Side effects: none.
 * Confirmed: docs/controls.md, "A click".
 */
int menu_points_at(const MenuPoint *at, MenuSpot *spot) {
    if (!menu_points_ready()) {
        return 0;
    }
    spot->menu = menu_points_open();
    spot->screen = screen_of(spot->menu);
    spot->part = PART_NONE;
    spot->index = spot->from = 0;
    spot->button = 0;
    switch (spot->menu) {
    case MENU_FIELD:
        return field_at(at, spot->screen, spot);
    case MENU_SHOP:
        return shop_at(at, spot);
    case MENU_CARD:
        return card_at(at, spot);
    default:
        return title_at(at, spot);
    }
}

/*
 * menu_points_toward (port; menu_click.c).
 * Game: none.
 * In: a spot menu_points_at gave.
 * Out: the button to press next toward it, with MENU_SPOT_LAST when it is the last (alone when nothing is
 *   left to press); 0 while the menu takes none; MENU_SPOT_LOST when it has gone elsewhere.
 * Side effects: none.
 * Confirmed: docs/controls.md, "A click".
 */
int menu_points_toward(const MenuSpot *spot) {
    int step;

    if (menu_points_open() != spot->menu || screen_of(spot->menu) != spot->screen) {
        return MENU_SPOT_LOST;
    }
    if (!menu_points_ready()) {
        return 0;
    }
    if (spot->part == PART_BUTTON) {
        return spot->button | MENU_SPOT_LAST;
    }
    switch (spot->menu) {
    case MENU_FIELD:
        return field_toward(spot);
    case MENU_SHOP:
        return shop_toward(spot);
    case MENU_CARD:
        return card_toward(spot);
    default:
        step = toward(title_menu_selected(), spot->index, PAD_BUTTON_UP, PAD_BUTTON_DOWN);
        return step != 0 ? step : PAD_BUTTON_A | MENU_SPOT_LAST;
    }
}
