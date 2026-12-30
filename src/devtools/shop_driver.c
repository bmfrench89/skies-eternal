/*
 * The shop driver (docs/bot.md, "Shopping"): does what the route's `buy ITEM COUNT [PLACE]` and
 * `sell ITEM COUNT` lines ask for. A merchant's script opens the shop (`interact`, then the
 * `choose` that says buy and sell); the pilot (pilot.c) hands it over while such a line is next, one
 * line at a time, and the driver leaves by B once there is none.
 *
 * It reads the shop (shop_access.h) and confirms each press by what it changed (press.h): Buy or
 * Sell, the item's page and row, how many, A. COUNT is how many the bag should hold afterwards, so a
 * line that is already met does nothing. Asked for more than the gold or the bag allows, or to sell
 * what is worn, it does what it can and says so. Goods the shop does not have or take fail the run:
 * the route is at the wrong counter, or the bag is another. With a PLACE, a ship part just bought is
 * fitted there from the "equip it now?" screen; anything else is declined there.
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
static int trading, owned_before, gold_before, fitted_before; /* the item of the line in hand, and what there was */

int skies_shop_driver_open(void) {
    ShopView view;
    return shop_view(&view);
}

/* What Sell takes to `most` fewer of the line's item. */
static u16 next_sale(const ShopView *view, const SkiesShopLine *line, int most, const char **why) {
    int kind, page, row;
    if (view->where == SHOP_VIEW_SOLD) {
        if (view->item != line->item) {
            return PAD_BUTTON_B;
        }
        return view->count + 10 <= most ? PAD_BUTTON_RIGHT
               : view->count < most     ? PAD_BUTTON_UP
               : view->count > most     ? PAD_BUTTON_DOWN
                                        : PAD_BUTTON_A;
    }
    if (!shop_view_for_sale(line->item, &kind, &page, &row)) {
        *why = "the shop does not take what the sell line asks for";
        return 0;
    }
    if (view->where == SHOP_VIEW_KINDS) {
        return view->kind != kind ? PAD_BUTTON_RIGHT : PAD_BUTTON_A;
    }
    return view->kind != kind   ? PAD_BUTTON_B
           : view->page != page ? PAD_BUTTON_RIGHT
           : view->row < row    ? PAD_BUTTON_DOWN
           : view->row > row    ? PAD_BUTTON_UP
                                : PAD_BUTTON_A;
}

/* The next press towards `most` more (or, for a sale, fewer) of the line's item; NULL leaves the shop. */
static u16 next_press(const ShopView *view, const SkiesShopLine *line, int most, const char **why) {
    int page, row;
    switch (view->where) {
    case SHOP_VIEW_FIRST:
        if (line == NULL) {
            return PAD_BUTTON_B;
        }
        return view->choice == line->sell ? PAD_BUTTON_A : view->choice < line->sell ? PAD_BUTTON_DOWN : PAD_BUTTON_UP;
    case SHOP_VIEW_KINDS:
    case SHOP_VIEW_BAG:
    case SHOP_VIEW_SOLD:
        return line == NULL || !line->sell ? PAD_BUTTON_B : next_sale(view, line, most, why);
    case SHOP_VIEW_LIST:
        if (line == NULL || line->sell) {
            return PAD_BUTTON_B;
        }
        if (!shop_view_goods(line->item, &page, &row)) {
            *why = "the shop does not sell what the buy line asks for";
            return 0;
        }
        if (view->page != page) {
            return PAD_BUTTON_RIGHT;
        }
        return view->row < row ? PAD_BUTTON_DOWN : view->row > row ? PAD_BUTTON_UP : PAD_BUTTON_A;
    case SHOP_VIEW_COUNT:
        if (line == NULL || line->sell || view->item != line->item) {
            return PAD_BUTTON_B;
        }
        return view->count + 10 <= most  ? PAD_BUTTON_RIGHT
               : view->count < most ? PAD_BUTTON_UP
               : view->count > most ? PAD_BUTTON_DOWN
                                    : PAD_BUTTON_A;
    case SHOP_VIEW_WEAR: /* `equip` dresses the party. B only takes back a fitting; up from the first row is the last */
        if (line != NULL && view->ship && line->place > 0 && shop_view_fitted(line->item, line->place - 1) != line->item) {
            return view->row == line->place - 1 ? PAD_BUTTON_A : view->row == SHOP_WEAR_DONE ? PAD_BUTTON_DOWN
                   : view->row < line->place - 1 ? PAD_BUTTON_DOWN : PAD_BUTTON_UP;
        }
        return view->row == SHOP_WEAR_DONE ? PAD_BUTTON_A : PAD_BUTTON_UP;
    }
    return 0;
}

/* The line is met, or as far as it can be, and the shop is back at its list. */
static void finish(unsigned int frame, const SkiesShopLine *line, const char **why) {
    const int owned = shop_view_owned(line->item), gold = shop_view_gold();
    const int traded = line->sell ? owned_before - owned : owned - owned_before;
    const char *did = line->sell ? "sold" : "bought";
    skies_events_note("%s %d %d", did, line->item, traded);
    skies_events_note("gold %d to %d", gold_before, gold);
    skies_log((line->sell ? owned > line->until : owned < line->until) ? SKIES_LOG_WARNING : SKIES_LOG_INFO, MODULE,
              "frame %u: %s %d of item %d; the bag holds %d of the %d asked for; gold %d to %d", frame, did, traded,
              line->item, owned, line->until, gold_before, gold);
    if (line->place > 0) {
        const int fitted = shop_view_fitted(line->item, line->place - 1);
        skies_events_note("fitted %d in %d for %d", fitted, line->place, fitted_before);
        if (fitted != line->item) {
            *why = "the part is not in the ship's place the buy line names (only what the line buys is fitted)";
        }
    }
}

/* The shop's buttons for this frame, towards a bag as the line asks (NULL to leave). `done`
 * is set once the line is met, or as far as it can be; `why` when the run should fail. */
unsigned short skies_shop_driver_buttons(unsigned int frame, const SkiesShopLine *line, int *done, const char **why) {
    ShopView view;
    unsigned int mark;
    u16 button;
    int more = 0;
    if (!shop_view(&view)) {
        return 0;
    }
    if (frame - last_frame > 1) { /* the shop has only now opened */
        ready_frame = frame;
        press.pressing = 0;
        trading = 0;
    }
    last_frame = frame;
    if (view.where != SHOP_VIEW_WAITS) {
        ready_frame = frame;
    } else if (frame - ready_frame > LOST_LIMIT) {
        *why = "the shop took no input for 1800 frames";
        return 0;
    }
    if (line != NULL) {
        const int owned = shop_view_owned(line->item);
        const int most = line->sell ? shop_view_spare(line->item) : shop_view_most(line->item);
        if (trading != line->item) {
            trading = line->item;
            owned_before = owned;
            gold_before = shop_view_gold();
            fitted_before = shop_view_fitted(line->item, line->place - 1);
        }
        more = line->sell ? owned - line->until : line->until - owned;
        if (more > most) {
            more = most;
        }
        if (more <= 0 && view.where == (line->sell ? SHOP_VIEW_KINDS : SHOP_VIEW_LIST)) { /* paid, and back at the list */
            finish(frame, line, why);
            trading = 0;
            *done = 1;
            return 0;
        }
    }
    {
        const int place = line != NULL && view.where == SHOP_VIEW_WEAR ? shop_view_fitted(line->item, line->place - 1) : 0;
        const int parts[] = {view.where, view.state, view.choice, view.kind, view.page, view.row, view.item, view.count, place};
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
    button = next_press(&view, line, more, why);
    return button != 0 ? skies_press_begin(&press, frame, mark, button) : 0;
}
