/*
 * The healing driver (docs/bot.md, "Healing between fights"): opens the field menu, brings
 * the party near full with the best cure it has, a spell or an item at a time, and backs
 * out. The pilot (pilot.c) starts it for a `heal` line, or on its own under `healing N`. For
 * `equip` and `equipping 1` it first dresses the party: whoever has an empty place, or a weaker
 * weapon or armor than one in the bag, puts the better piece on. For `feed` and `feeding 1` it feeds
 * the Moonberries in the bag to whoever learns the most from them. For `repair` it uses ship items on
 * the ship, and for `fit` it puts a part the party owns in one of the ship's places.
 *
 * It keeps no plan: each frame it reads the menu, the best gear and the best cure as they are now
 * (field_menu_access.h), and presses what brings the menu one step nearer to it, or B when
 * the open screen is not on the way. Each press is confirmed by what it changed (press.h),
 * the party's HP and MP included.
 */

#include "../game/include/field_menu_access.h"
#include "bot.h"
#include "bridge.h"
#include "platform.h"
#include "press.h"

#define MODULE "skies::heal"
#define LOST_LIMIT 1800 /* frames of the menu taking no input: opening it takes about a hundred */
#define OPEN_MISSES 3   /* presses the closed menu may leave unanswered */
#define CURE_LIMIT 60   /* spells and items in one visit */
#define GEAR_LIMIT 24   /* pieces put on in one visit */
#define SHIP_ROW 4      /* the party screen's row for the ship, after the four members */

void skies_events_note(const char *format, ...) SKIES_PRINTF(1, 2);

static SkiesPress press;
static int was_open, refused_at, digest, before, ship_before, cures, gear_digest, pieces, fed, fed_before;
static unsigned int ready_frame;

int skies_heal_driver_open(void) {
    FieldMenuView view;
    return field_menu_view(&view) && view.open;
}

/* HP first, then MP, then the ship's HP. */
static int next_cure(SkiesMenuWork work, FieldMenuCure *cure) {
    cure->tab = FIELD_MENU_TAB_ITEMS;
    return field_menu_best_cure(work.percent, cure) || field_menu_best_refill(work.mp, cure) ||
           field_menu_best_repair(work.ship, cure);
}

static int any(SkiesMenuWork work) {
    FieldMenuCure cure;
    FieldMenuGear gear;
    FieldMenuFeed feed;
    FieldMenuPart part;
    return (work.part && field_menu_fit(work.part, work.place, &part)) || (work.gear && field_menu_better_gear(&gear)) || (work.feed && field_menu_next_feed(&feed)) || next_cure(work, &cure);
}

/* Whether the work waits for the menu alone: it cannot open now (a scene that let go of the player
 * is still fading in, say), and has not been given up on this map. */
int skies_heal_driver_waits(SkiesMenuWork work) {
    return refused_at != skies_sense_route_word() + 1 && !field_menu_can_open() && any(work);
}

/* Whether there is something to put on, or someone to heal and a cure, and a way to do it. */
int skies_heal_driver_wants(SkiesMenuWork work) {
    return refused_at != skies_sense_route_word() + 1 && field_menu_can_open() && any(work);
}

/* One step nearer to a piece of gear. */
static u16 next_gear_press(const FieldMenuView *view, const FieldMenuGear *gear) {
    switch (view->screen) {
    case FIELD_MENU_PARTY:
        return view->member != gear->member ? PAD_BUTTON_DOWN : PAD_BUTTON_A;
    case FIELD_MENU_MEMBER:
        return view->member != gear->member          ? PAD_BUTTON_B
               : view->kind != FIELD_MENU_KIND_GEAR ? PAD_BUTTON_DOWN
                                                     : PAD_BUTTON_A;
    case FIELD_MENU_GEAR:
        return view->member != gear->member ? PAD_BUTTON_B : view->gear != gear->gear ? PAD_BUTTON_DOWN : PAD_BUTTON_A;
    case FIELD_MENU_GEAR_LIST:
        if (view->member != gear->member || view->gear != gear->gear) {
            return PAD_BUTTON_B;
        }
        if (view->in_element) { /* the weapon is taken: A keeps the Moon Stone it is on */
            return view->gear_page == gear->page && view->gear_row == gear->row ? PAD_BUTTON_A : PAD_BUTTON_B;
        }
        return view->gear_page != gear->page ? PAD_BUTTON_RIGHT
               : view->gear_row < gear->row  ? PAD_BUTTON_DOWN
               : view->gear_row > gear->row  ? PAD_BUTTON_UP
                                             : PAD_BUTTON_A;
    }
    return PAD_BUTTON_B;
}

/* One step nearer to a part of the ship. A on a place opens what it could have, and there A fits it. */
static u16 next_part_press(const FieldMenuView *view, const FieldMenuPart *part) {
    int there = view->ship_tab == part->tab && view->ship_place == part->place;
    switch (view->screen) {
    case FIELD_MENU_PARTY:
        return view->member != SHIP_ROW ? PAD_BUTTON_DOWN : PAD_BUTTON_A;
    case FIELD_MENU_SHIP:
        return view->ship_tab != part->tab ? PAD_BUTTON_RIGHT : !there ? PAD_BUTTON_DOWN : PAD_BUTTON_A;
    case FIELD_MENU_PARTS:
        return !there                         ? PAD_BUTTON_B
               : view->part_page != part->page ? PAD_BUTTON_RIGHT
               : view->part_row < part->row    ? PAD_BUTTON_DOWN
               : view->part_row > part->row    ? PAD_BUTTON_UP
                                               : PAD_BUTTON_A;
    }
    return PAD_BUTTON_B;
}

/* One step nearer to feeding: the screen has the member's S-moves, and A on the next one asks first. */
static u16 next_feed_press(const FieldMenuView *view, const FieldMenuFeed *feed) {
    switch (view->screen) {
    case FIELD_MENU_PARTY:
        return view->member != feed->member ? PAD_BUTTON_DOWN : PAD_BUTTON_A;
    case FIELD_MENU_MEMBER:
        return view->member != feed->member             ? PAD_BUTTON_B
               : view->kind != FIELD_MENU_KIND_SMOVES ? PAD_BUTTON_DOWN
                                                       : PAD_BUTTON_A;
    case FIELD_MENU_SMOVES:
        return view->member != feed->member   ? PAD_BUTTON_B
               : view->feeding               ? (view->feed_no ? PAD_BUTTON_UP : PAD_BUTTON_A)
               : view->smove_row < feed->row ? PAD_BUTTON_DOWN
               : view->smove_row > feed->row ? PAD_BUTTON_UP
                                             : PAD_BUTTON_A;
    }
    return PAD_BUTTON_B;
}

static u16 next_press(const FieldMenuView *view, const FieldMenuCure *cure) {
    int magic;
    if (cure == NULL) {
        return PAD_BUTTON_B;
    }
    magic = cure->kind == FIELD_MENU_KIND_MAGIC;
    switch (view->screen) {
    case FIELD_MENU_PARTY:
        return magic && view->member != cure->caster ? PAD_BUTTON_DOWN : !magic && view->member != 0 ? PAD_BUTTON_UP : PAD_BUTTON_A;
    case FIELD_MENU_MEMBER:
        return magic && view->member != cure->caster ? PAD_BUTTON_B : view->kind != cure->kind ? PAD_BUTTON_DOWN : PAD_BUTTON_A;
    case FIELD_MENU_MAGIC:
        return !magic || view->member != cure->caster ? PAD_BUTTON_B
               : view->element != cure->element       ? PAD_BUTTON_RIGHT
               : view->spell_row != cure->row         ? PAD_BUTTON_DOWN
                                                      : PAD_BUTTON_A;
    case FIELD_MENU_ITEMS:
        if (magic) {
            return PAD_BUTTON_B;
        }
        if (view->item_tab != cure->tab) {
            return view->in_rows ? PAD_BUTTON_B : view->item_tab < cure->tab ? PAD_BUTTON_RIGHT : PAD_BUTTON_LEFT;
        }
        return !view->in_rows                 ? PAD_BUTTON_A
               : view->item_page != cure->page ? PAD_BUTTON_RIGHT
               : view->item_row < cure->row    ? PAD_BUTTON_DOWN
               : view->item_row > cure->row    ? PAD_BUTTON_UP
                                               : PAD_BUTTON_A;
    case FIELD_MENU_TARGET:
        if (view->kind != cure->kind ||
            (magic ? view->member != cure->caster || view->element != cure->element || view->spell_row != cure->row
                   : view->item_tab != cure->tab || view->item_page != cure->page || view->item_row != cure->row)) {
            return PAD_BUTTON_B; /* another cure is the best now */
        }
        return cure->all || view->target == cure->target ? PAD_BUTTON_A : PAD_BUTTON_DOWN;
    }
    return PAD_BUTTON_B;
}

/* The buttons for this frame, closed menu or open, until the work is done. `why` is set when the
 * run should fail. */
unsigned short skies_heal_driver_buttons(unsigned int frame, SkiesMenuWork work, const char **why) {
    FieldMenuView view;
    FieldMenuCure cure;
    FieldMenuGear gear;
    FieldMenuFeed feed;
    FieldMenuPart part;
    unsigned int mark;
    u16 button;
    int now, wearing;
    if (!field_menu_view(&view)) {
        return 0;
    }
    now = field_menu_party_digest();
    wearing = field_menu_gear_digest();
    if (view.open != was_open) {
        was_open = view.open;
        ready_frame = frame;
        if (view.open) {
            before = field_menu_lowest_hp();
            ship_before = field_menu_ship_hp();
            digest = now;
            gear_digest = wearing;
            cures = pieces = 0;
            fed = fed_before = field_menu_fed();
        }
    }
    if (view.open && field_menu_fed() != fed) {
        fed = field_menu_fed();
        digest = now;
    } else if (view.open && wearing != gear_digest) { /* a piece can change the most HP and MP too */
        gear_digest = wearing;
        digest = now;
        pieces++;
    } else if (view.open && now != digest) {
        digest = now;
        cures++;
    }
    if (!view.open) {
        const int parts[] = {0};
        view.ready = field_menu_can_open();
        mark = skies_press_mark(parts, 1);
    } else {
        const int parts[] = {1, view.ready, view.screen, view.member, view.kind, view.element, view.spell_row,
                             view.item_tab, view.item_page, view.item_row, view.in_rows, view.target,
                             view.gear, view.gear_page, view.gear_row, view.in_element, view.smove_row, view.feeding,
                             view.feed_no, view.ship_tab, view.ship_place, view.part_page, view.part_row, fed, wearing, now};
        mark = skies_press_mark(parts, (int)(sizeof(parts) / sizeof(parts[0])));
    }
    if (view.ready) {
        ready_frame = frame;
    } else if (frame - ready_frame > LOST_LIMIT) {
        *why = "the field menu took no input for 1800 frames";
        return 0;
    }
    switch (skies_press_step(&press, frame, mark, &button)) {
    case SKIES_PRESS_HELD:
        return button;
    case SKIES_PRESS_MISSED:
        skies_events_note("heal missed %d %04x", view.open ? view.screen : -1, press.button);
        skies_log(SKIES_LOG_WARNING, MODULE, "frame %u: the field menu (screen %d) did not take button %04x", frame,
                  view.open ? view.screen : -1, press.button);
        if (!view.open && press.in_a_row >= OPEN_MISSES) {
            skies_log(SKIES_LOG_WARNING, MODULE, "frame %u: no field menu opens here; going on without it", frame);
            refused_at = skies_sense_route_word() + 1; /* until the map changes */
            press.in_a_row = 0;
        } else if (press.in_a_row > SKIES_PRESS_MISS_LIMIT) {
            *why = "the field menu took no press";
        }
        return 0;
    case SKIES_PRESS_FREE:
        break;
    }
    if (!view.ready) {
        return 0;
    }
    if (!view.open) {
        return skies_press_begin(&press, frame, mark, PAD_BUTTON_X);
    }
    if (work.part && pieces < GEAR_LIMIT && field_menu_fit(work.part, work.place, &part)) {
        button = next_part_press(&view, &part);
        if (view.screen == FIELD_MENU_PARTS && button == PAD_BUTTON_A) {
            skies_events_note("fit %d in %d for %d", work.part, work.place + 1, field_menu_fitted(work.part, work.place));
        }
        return skies_press_begin(&press, frame, mark, button);
    }
    if (work.gear && pieces < GEAR_LIMIT && field_menu_better_gear(&gear)) {
        button = next_gear_press(&view, &gear);
        if (view.screen == FIELD_MENU_GEAR_LIST && button == PAD_BUTTON_A && (gear.gear != FIELD_MENU_WEAPON || view.in_element)) {
            skies_events_note("equip %d on %d for %d", gear.id, gear.member, gear.old);
        }
        return skies_press_begin(&press, frame, mark, button);
    }
    if (work.feed && field_menu_next_feed(&feed)) {
        button = next_feed_press(&view, &feed);
        if (view.screen == FIELD_MENU_SMOVES && view.feeding && button == PAD_BUTTON_A) {
            skies_events_note("feed %d to %d for %d", feed.cost, feed.member, feed.id);
        }
        return skies_press_begin(&press, frame, mark, button);
    }
    now = cures < CURE_LIMIT && next_cure(work, &cure);
    button = next_press(&view, now ? &cure : NULL);
    if (view.screen == FIELD_MENU_TARGET && button == PAD_BUTTON_A) {
        skies_events_note("%s %s %d by %d on %d for %d", cure.tab == FIELD_MENU_TAB_SHIP ? "repair" : "heal", cure.kind == FIELD_MENU_KIND_MAGIC ? "spell" : "item", cure.id,
                          cure.kind == FIELD_MENU_KIND_MAGIC ? cure.caster : -1, cure.all ? -1 : cure.target, cure.amount);
    } else if (view.screen == FIELD_MENU_PARTY && button == PAD_BUTTON_B) {
        if (pieces > 0) {
            skies_events_note("equipped %d", pieces);
            skies_log(SKIES_LOG_INFO, MODULE, "frame %u: put on %d better pieces of gear", frame, pieces);
        }
        if (fed > fed_before) {
            skies_events_note("fed %d", fed - fed_before);
            skies_log(SKIES_LOG_INFO, MODULE, "frame %u: fed the party %d Moonberries", frame, fed - fed_before);
        }
        if (field_menu_ship_hp() > ship_before) {
            skies_events_note("repaired %d%% to %d%%", ship_before, field_menu_ship_hp());
            skies_log(SKIES_LOG_INFO, MODULE, "frame %u: repaired the ship from %d%% to %d%% of full HP", frame, ship_before,
                      field_menu_ship_hp());
        }
        if (cures > 0) {
            skies_events_note("healed %d%% to %d%% with %d", before, field_menu_lowest_hp(), cures);
            skies_log(SKIES_LOG_INFO, MODULE, "frame %u: healed, the worst off from %d%% to %d%% of full HP (%d spells and items)",
                      frame, before, field_menu_lowest_hp(), cures);
        }
    }
    return skies_press_begin(&press, frame, mark, button);
}
