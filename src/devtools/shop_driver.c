/*
 * The shop driver (docs/bot.md, "Shopping"): buys what the route's `buy ITEM COUNT` lines ask
 * for. A merchant's script opens the shop (`interact`, then the `choose` that says buy); the
 * pilot (pilot.c) hands it over while a buy line is next, one line at a time, and the driver
 * leaves by B once there is none.
 *
 * It reads the shop (shop_access.h) and confirms each press by what it changed (press.h): Buy,
 * the item's page and row, how many, A. COUNT is how many the bag should hold afterwards, so a
 * line that is already met buys nothing. Asked for more than the gold or the bag allows, it
 * takes what it can and says so. Goods the shop does not have fail the run: the route is at
 * the wrong counter.
 */

#include "../game/include/shop_access.h"
#include "bot.h"
#include "bridge.h"
#include "platform.h"
#include "press.h"

#define MODULE "skies::shop"
#define LOST_LIMIT 1800 /* frames of the shop with nothing taking input */

void skies_events_note(const char *format, ...) SKIES_PRINTF(1, 2);

static SkiesPress press;
static unsigned int ready_frame, last_frame;
static int buying, owned_before; /* the item of the line in hand, and how many there were */

int skies_shop_driver_open(void) {
    ShopView view;
    return shop_view(&view);
}

/* The next press towards `most` more of `item`; `item` 0 leaves the shop. */
static u16 next_press(const ShopView *view, int item, int most, const char **why) {
    int page, row;
    switch (view->where) {
    case SHOP_VIEW_FIRST:
        if (item == 0) {
            return PAD_BUTTON_B;
        }
        return view->choice == 0 ? PAD_BUTTON_A : PAD_BUTTON_UP;
    case SHOP_VIEW_LIST:
        if (item == 0) {
            return PAD_BUTTON_B;
        }
        if (!shop_view_goods(item, &page, &row)) {
            *why = "the shop does not sell what the buy line asks for";
            return 0;
        }
        if (view->page != page) {
            return PAD_BUTTON_RIGHT;
        }
        return view->row < row ? PAD_BUTTON_DOWN : view->row > row ? PAD_BUTTON_UP : PAD_BUTTON_A;
    case SHOP_VIEW_COUNT:
        if (item == 0 || view->item != item) {
            return PAD_BUTTON_B;
        }
        return view->count + 10 <= most  ? PAD_BUTTON_RIGHT
               : view->count < most ? PAD_BUTTON_UP
               : view->count > most ? PAD_BUTTON_DOWN
                                    : PAD_BUTTON_A;
    case SHOP_VIEW_WEAR: /* `equip` dresses the party. B only takes back a fitting; up from the first row is the last */
        return view->row == SHOP_WEAR_DONE ? PAD_BUTTON_A : PAD_BUTTON_UP;
    }
    return 0;
}

/* The shop's buttons for this frame, towards a bag with `until` of `item` (0 to leave). `done`
 * is set once the line is met, or as far as it can be; `why` when the run should fail. */
unsigned short skies_shop_driver_buttons(unsigned int frame, int item, int until, int *done, const char **why) {
    ShopView view;
    unsigned int mark;
    u16 button;
    int owned, more = 0;
    if (!shop_view(&view)) {
        return 0;
    }
    if (frame - last_frame > 1) { /* the shop has only now opened */
        ready_frame = frame;
        press.pressing = 0;
        buying = 0;
    }
    last_frame = frame;
    if (view.where != SHOP_VIEW_WAITS) {
        ready_frame = frame;
    } else if (frame - ready_frame > LOST_LIMIT) {
        *why = "the shop took no input for 1800 frames";
        return 0;
    }
    if (item != 0) {
        owned = shop_view_owned(item);
        if (buying != item) {
            buying = item;
            owned_before = owned;
        }
        more = until - owned;
        if (more > shop_view_most(item)) {
            more = shop_view_most(item);
        }
        if (more <= 0 && view.where == SHOP_VIEW_LIST) { /* paid, and back at the goods */
            skies_events_note("bought %d %d", item, owned - owned_before);
            skies_log(owned < until ? SKIES_LOG_WARNING : SKIES_LOG_INFO, MODULE,
                      "frame %u: bought %d of item %d; the bag holds %d of the %d asked for", frame, owned - owned_before,
                      item, owned, until);
            buying = 0;
            *done = 1;
            return 0;
        }
    }
    {
        const int parts[] = {view.where, view.state, view.choice, view.page, view.row, view.item, view.count};
        mark = skies_press_mark(parts, (int)(sizeof(parts) / sizeof(parts[0])));
    }
    switch (skies_press_step(&press, frame, mark, &button)) {
    case SKIES_PRESS_HELD:
        return button;
    case SKIES_PRESS_MISSED:
        skies_events_note("shop missed %04x %04x", view.state, press.button);
        skies_log(SKIES_LOG_WARNING, MODULE, "frame %u: the shop (state 0x%04X) did not take button %04x", frame, view.state,
                  press.button);
        if (press.in_a_row > SKIES_PRESS_MISS_LIMIT) {
            *why = "the shop took no press";
        }
        return 0;
    case SKIES_PRESS_FREE:
        break;
    }
    if (view.where == SHOP_VIEW_WAITS) {
        return 0;
    }
    button = next_press(&view, item, more, why);
    return button != 0 ? skies_press_begin(&press, frame, mark, button) : 0;
}
