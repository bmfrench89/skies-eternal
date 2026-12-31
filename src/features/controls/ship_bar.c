/*
 * The battle bar between ships (docs/controls.md, "The battle bar"): --battle-bar's cards for the
 * ship's guns and tiles for the crew's other commands, and the game's own turn grid worked by
 * clicking a round, or by dragging the command onto it. A port feature with no console counterpart.
 *
 * As on foot (battle_bar.c, which has the hand and the presses), it only decides: the wheel, the
 * lists and the round pickers run on undrawn, but for the grid, and get presses of controller 1.
 */

#include "battle_bar_parts.h"
#include "battle_buttons.h"

#include "../../game/include/battle_access.h"
#include "../../game/include/battle_bar_art.h"
#include "../../game/include/ship_access.h"
#include "platform.h"

#include <dolphin/pad.h>

#include <math.h>
#include <stdio.h>
#include <string.h>

/* The tiles, by their place on the wheel; the guns have cards of their own in place of Attack. */
const int skies_ship_bar_tile_command[BAR_TILES] = {SHIP_WHEEL_GUARD, SHIP_WHEEL_ITEMS,   SHIP_WHEEL_MAGIC, SHIP_WHEEL_FOCUS,
                                                    SHIP_WHEEL_CREW,  SHIP_WHEEL_SPECIAL, SHIP_WHEEL_RUN};

#define TOP_EDGE 350.0f /* the bar's upper edge */
#define GUN_HIGH 48.0f
#define TILE_HIGH 60.0f
#define LIST_ROWS 4
#define FINGER_ROWS 3
#define LIST_WIDE 236.0f

/* The game's turn grid (ship_grid_panel_draw_cells): a square for each round and member. */
#define GRID_X 250.0f
#define GRID_Y 109.0f
#define GRID_CELL 25.0f
#define GRID_TOP 72.0f  /* with the rounds' colours over it */
#define GRID_FOOT 214.0f

static ShipMenuView menu;
static int closing; /* a message was clicked: its box shuts */
static int stale;   /* the game's round picker is up for an order that has been given up */

/* --- what the order is ------------------------------------------------------------------------ */

static int is_list(int place) {
    return place == SHIP_WHEEL_ITEMS || place == SHIP_WHEEL_MAGIC || place == SHIP_WHEEL_CREW;
}

/* The card a command becomes. */
static int card_of(int place, int id) {
    switch (place) {
    case SHIP_WHEEL_ITEMS:
        return id >= 0x1E0 ? SHIP_CARD_SHIP_ITEM : SHIP_CARD_ITEM;
    case SHIP_WHEEL_GUARD:
        return SHIP_CARD_GUARD;
    case SHIP_WHEEL_MAGIC:
        return SHIP_CARD_MAGIC;
    case SHIP_WHEEL_FOCUS:
        return SHIP_CARD_FOCUS;
    case SHIP_WHEEL_CREW:
        return SHIP_CARD_CREW;
    case SHIP_WHEEL_RUN:
        return SHIP_CARD_RUN;
    default:
        return SHIP_CARD_CANNON;
    }
}

static int gun_of(void) {
    return skies_bar_goal.kind == SHIP_WHEEL_SPECIAL ? SHIP_CANNON_SPECIAL
           : skies_bar_goal.kind == SHIP_WHEEL_ATTACK ? skies_bar_goal.id : -1;
}

/* The first and last round a gun that runs on, or lands later, can go to from `first`. */
static int last_rounds(int first, int *from) {
    const int gun = gun_of();
    *from = first + (ship_cannon_kind(gun) == SHIP_CANNON_TORPEDO);
    return ship_last_round(gun, first);
}

static void find_rounds(void) {
    const int rounds = ship_rounds(), gun = gun_of();
    int i, from = 0, to = rounds - 1;

    if (skies_bar.stage == BAR_LAST) {
        to = last_rounds(skies_bar_goal.round, &from);
    }
    for (i = 0; i < BAR_ROUNDS; i++) {
        const float x = GRID_X + GRID_CELL * (float)i;
        skies_bar.round[i] = (BarRect){x, GRID_TOP, GRID_CELL, GRID_FOOT - GRID_TOP};
        skies_bar.cell[i] = (BarRect){x, GRID_Y + GRID_CELL * (float)menu.member, GRID_CELL, GRID_CELL};
        skies_bar.round_open[i] =
            !skies_bar_goal.settled && i >= from && i <= to &&
            (skies_bar.stage == BAR_LAST ||
             (skies_bar.stage == BAR_ROUND && ship_round_open(menu.member, card_of(skies_bar_goal.kind, skies_bar_goal.id), gun, i)));
    }
}

static int round_at(float x, float y) {
    int i;
    for (i = 0; i < BAR_ROUNDS; i++) {
        if (skies_bar_inside(&skies_bar.round[i], x, y)) {
            return i;
        }
    }
    return -1;
}

static int gun_at(float x, float y) {
    int i;
    for (i = 0; i < BAR_GUNS; i++) {
        if (skies_bar.gun_there[i] && skies_bar_inside(&skies_bar.gun[i], x, y)) {
            return i;
        }
    }
    return -1;
}

/* --- what is on the bar ------------------------------------------------------------------------- */

static void lay_out(void) {
    const float half = 320.0f * fminf(fmaxf(skies_widescreen_factor(), 1.0f), 1.75f);
    const float width = 2.0f * half - 16.0f;
    const float gun = (width - BAR_GAP * (BAR_GUNS - 1)) / BAR_GUNS, tile = (width - BAR_GAP * (BAR_TILES - 1)) / BAR_TILES;
    int i;

    skies_bar.left = 320.0f - half;
    skies_bar.right = 320.0f + half;
    skies_bar.top = TOP_EDGE;
    for (i = 0; i < BAR_GUNS; i++) {
        skies_bar.gun[i] = (BarRect){skies_bar.left + 8.0f + (gun + BAR_GAP) * (float)i, TOP_EDGE + 8.0f, gun, GUN_HIGH};
    }
    for (i = 0; i < BAR_TILES; i++) {
        skies_bar.tile[i] = (BarRect){skies_bar.left + 8.0f + (tile + BAR_GAP) * (float)i, TOP_EDGE + 8.0f + GUN_HIGH + BAR_GAP,
                                      tile, TILE_HIGH};
    }
    skies_bar.back_box = (BarRect){skies_bar.left + 8.0f, TOP_EDGE - 50.0f, 74.0f, 44.0f};
    skies_bar.list = (BarRect){0.0f, 0.0f, 0.0f, 0.0f};
    if (skies_bar.stage == BAR_LISTED) { /* at the right, clear of the ship's panel */
        skies_bar_lay_list(skies_bar.right, TOP_EDGE - 6.0f, LIST_WIDE, skies_bar_rows_shown(LIST_ROWS, FINGER_ROWS));
    }
}

/* The open list, whole: the ship's items and then the bag's, the spells by colour, the crew. */
static void fill_list(void) {
    int ids[80];
    int count, i, kind, element;

    skies_bar_clear_rows();
    switch (skies_bar_goal.kind) {
    case SHIP_WHEEL_ITEMS:
        for (kind = SHIP_CARD_SHIP_ITEM; kind <= SHIP_CARD_ITEM; kind++) {
            count = ship_item_ids(kind, ids, 80);
            for (i = 0; i < count; i++) {
                skies_bar_add_row(ids[i], 1, -1, ship_item_left(kind, ids[i]), ship_command_name(kind, ids[i]));
            }
        }
        break;
    case SHIP_WHEEL_MAGIC:
        for (element = 0; element < 6; element++) {
            for (i = 0; i < 0x24; i++) {
                if (ship_magic_element(i) == element && ship_magic_known(menu.member, i)) {
                    skies_bar_add_row(i, ship_can_magic(menu.member, i) >= 0, element, ship_magic_cost(i),
                                      ship_command_name(SHIP_CARD_MAGIC, i));
                }
            }
        }
        break;
    case SHIP_WHEEL_CREW:
        for (i = 0; i < SHIP_CREW_COUNT; i++) {
            if (ship_crew_known(i)) {
                skies_bar_add_row(i, ship_can_crew(i) >= 0, -1, ship_crew_cost(i), ship_command_name(SHIP_CARD_CREW, i));
            }
        }
        break;
    default:
        break;
    }
}

/* The words beside the grid: what is being placed, with what a round of it costs, and what it does. */
static void describe(void) {
    const int place = skies_bar_goal.kind;
    const int row = skies_bar.row_hot >= 0 ? skies_bar.row_hot : skies_bar.row_on;
    int id = skies_bar_goal.id, cost = -1;
    const char *help = NULL, *name = NULL;
    char words[48];

    skies_bar.order[0] = skies_bar.help[0] = '\0';
    if (skies_bar.stage == BAR_LISTED) {
        id = row >= 0 && row < skies_bar.rows ? skies_bar.entry[row].id : -1;
        help = id >= 0 ? ship_command_help(card_of(place, id), id) : NULL;
    } else if (skies_bar.stage != BAR_TOP && !skies_bar_goal.settled) {
        const int gun = gun_of();
        if (gun >= 0) {
            id = gun;
            cost = ship_cannon_cost(gun);
        } else if (place == SHIP_WHEEL_MAGIC) {
            cost = ship_magic_cost(id);
        } else if (place == SHIP_WHEEL_CREW) {
            cost = ship_crew_cost(id);
        }
        name = id >= 0 ? ship_command_name(card_of(place, id), id) : NULL;
        help = id >= 0 ? ship_command_help(card_of(place, id), id) : NULL;
        if (name != NULL) {
            skies_game_text_utf8(name, words, sizeof(words));
        } else {
            snprintf(words, sizeof(words), "%s", skies_ship_word(place));
        }
        if (cost >= 0) {
            snprintf(skies_bar.order, sizeof(skies_bar.order), "%s  %d", words, cost);
        } else {
            snprintf(skies_bar.order, sizeof(skies_bar.order), "%s", words);
        }
    }
    if (help != NULL) {
        skies_game_text_utf8(help, skies_bar.help, sizeof(skies_bar.help));
    }
}

static void point(void) {
    const float x = skies_bar_x, y = skies_bar_y;
    const int on_list = skies_bar.stage == BAR_LISTED && skies_bar_inside(&skies_bar.list, x, y);
    const int free = !skies_bar.touch && !on_list;
    const int round = on_list ? -1 : round_at(x, y); /* a finger too, while it drags a gun over the grid */

    skies_bar_point_rows();
    skies_bar.tile_hot = free ? skies_bar_tile_at(x, y) : -1;
    skies_bar.gun_hot = free ? gun_at(x, y) : -1;
    skies_bar.back_hot = free && skies_bar.back && skies_bar_inside(&skies_bar.back_box, x, y);
    skies_bar.round_hot = round >= 0 && skies_bar.round_open[round] ? round : -1;
}

static int up(void) {
    return ship_battle_running() && ship_menu_view(&menu) && menu.state >= 4 && menu.state <= 15 && menu.member >= 0 &&
           menu.member < SHIP_MEMBERS;
}

static int rest(void) { return menu.ready; }

static void refresh(void) {
    int i;

    skies_bar.ship = 1;
    skies_bar.sides = 0;
    skies_bar.shown = skies_bar_rows_shown(LIST_ROWS, FINGER_ROWS);
    skies_bar.weapon = skies_bar.weapon_hot = 0;
    skies_bar.target_hot = -1;
    skies_bar.message = menu.menu == SHIP_MENU_MESSAGE;
    if (menu.member != skies_bar.member || (skies_bar.message && skies_bar_goal.kind >= 0)) {
        skies_bar.member = menu.member;
        skies_bar_start_again();
    }
    if (!skies_bar.message) {
        closing = 0;
    }
    if (menu.menu != SHIP_MENU_ROUND && menu.menu != SHIP_MENU_LAST_ROUND) {
        stale = 0;
    }
    if (menu.state == 5 || (menu.menu == SHIP_MENU_WHEEL && menu.ready)) { /* as the wheel opens; before a command's cost comes off */
        for (i = 0; i < BAR_TILES; i++) {
            const int gear = ship_wheel_gear(skies_ship_bar_tile_command[i]);
            skies_bar.tile_there[i] = gear != 0;
            skies_bar.tile_ready[i] = gear == 2;
        }
        for (i = 0; i < BAR_GUNS; i++) {
            const char *name = ship_command_name(SHIP_CARD_CANNON, i);
            skies_bar.gun_there[i] = name != NULL;
            skies_bar.gun_ready[i] = ship_can_cannon(menu.member, i) >= 0;
            skies_bar.gun_kind[i] = ship_cannon_kind(i);
            skies_bar.gun_cost[i] = ship_cannon_cost(i);
            skies_game_text_utf8(name != NULL ? name : "", skies_bar.gun_name[i], sizeof(skies_bar.gun_name[i]));
        }
    }
    skies_bar.back = !skies_bar_goal.settled && !skies_bar.message && (skies_bar.stage != BAR_TOP || menu.member > 0);
    if (skies_bar.stage == BAR_LISTED && menu.menu != SHIP_MENU_ROUND) {
        fill_list();
    }
    skies_bar_scroll();
    lay_out();
    find_rounds();
    point();
    describe();
}

/* --- what a click does -------------------------------------------------------------------------- */

static void buzz(void) { battle_menu_sound(3); }

/* Gives the order up: if the game is already asking for its round, it has to come out of there. */
static void drop_order(void) {
    skies_bar_start_again();
    stale = 1;
}

static void go_back(void) {
    if (skies_bar.stage == BAR_LAST) {
        skies_bar.stage = BAR_ROUND;
        skies_bar_goal.round = skies_bar.round_from = -1;
    } else if (skies_bar.stage == BAR_ROUND && is_list(skies_bar_goal.kind)) {
        skies_bar.stage = BAR_LISTED;
        skies_bar_goal.id = -1;
        stale = 1;
    } else if (skies_bar.stage != BAR_TOP) {
        drop_order();
    } else if (skies_bar.back) {
        skies_bar_back_asked = 1;
    }
}

static void pick_tile(int tile) {
    const int place = skies_ship_bar_tile_command[tile];
    const int again = skies_bar.stage != BAR_TOP && skies_bar.tile_on == tile;

    if (!skies_bar.tile_ready[tile] && (place != SHIP_WHEEL_SPECIAL || !ship_special_answers())) {
        buzz();
        return;
    }
    drop_order();
    if (again) {
        return;
    }
    skies_bar.tile_on = tile;
    skies_bar_goal.kind = place;
    if (is_list(place)) {
        skies_bar.stage = BAR_LISTED;
    } else if (place == SHIP_WHEEL_RUN) {
        skies_bar_goal.settled = 1;
    } else {
        skies_bar.stage = BAR_ROUND;
        if (place == SHIP_WHEEL_SPECIAL) {
            int i, open = 0;
            find_rounds();
            for (i = 0; i < BAR_ROUNDS; i++) {
                open |= skies_bar.round_open[i];
            }
            skies_bar_goal.settled = !skies_bar.tile_ready[tile] || !open; /* the game says what it lacks */
        }
    }
}

static void pick_gun(int gun) {
    const int again = skies_bar.stage != BAR_TOP && skies_bar.gun_on == gun;

    if (!skies_bar.gun_ready[gun]) {
        buzz();
        return;
    }
    drop_order();
    if (again) {
        return;
    }
    skies_bar.gun_on = gun;
    skies_bar_goal.kind = SHIP_WHEEL_ATTACK;
    skies_bar_goal.id = gun;
    skies_bar.stage = BAR_ROUND;
}

static void pick_row(int row) {
    skies_bar.row_on = row;
    if (!skies_bar.entry[row].active) {
        buzz();
        return;
    }
    skies_bar_goal.id = skies_bar.entry[row].id;
    skies_bar.stage = BAR_ROUND;
}

static void pick_round(int round) {
    const int kind = ship_cannon_kind(gun_of());

    if (round < 0 || round >= BAR_ROUNDS || !skies_bar.round_open[round]) {
        buzz();
        return;
    }
    if (skies_bar.stage == BAR_LAST) {
        skies_bar_goal.last = round;
        skies_bar_goal.settled = 1;
        return;
    }
    skies_bar_goal.round = round;
    if (kind == SHIP_CANNON_SECONDARY || kind == SHIP_CANNON_TORPEDO) { /* and how far it goes on */
        int from;
        const int to = last_rounds(round, &from);
        if (to > from) {
            skies_bar.stage = BAR_LAST;
            skies_bar.round_from = round;
            return;
        }
        skies_bar_goal.last = from;
    }
    skies_bar_goal.settled = 1;
}

static void take_tap(const BarTap *t) {
    const int choosing = skies_bar.stage == BAR_ROUND || skies_bar.stage == BAR_LAST;
    int i;

    if (skies_bar.message) {
        closing = t->kind != TAP_DROP;
        return;
    }
    if (skies_bar_goal.settled || skies_bar_back_asked) {
        return; /* the last order is still on its way */
    }
    switch (t->kind) {
    case TAP_BACK:
        go_back();
        return;
    case TAP_DROP:
        i = skies_bar.stage == BAR_ROUND || (choosing && t->touch) ? round_at(t->x, t->y) : -1;
        if (i >= 0) {
            pick_round(i);
        }
        return;
    case TAP_NUMBER:
        if (choosing) {
            pick_round(t->number);
        } else if (skies_bar.stage == BAR_LISTED) {
            if (t->number < skies_bar.shown && skies_bar.first + t->number < skies_bar.rows) {
                pick_row(skies_bar.first + t->number);
            }
        } else if (t->number < BAR_GUNS) {
            if (skies_bar.gun_there[t->number]) {
                pick_gun(t->number);
            }
        } else if (t->number - BAR_GUNS < BAR_TILES && skies_bar.tile_there[t->number - BAR_GUNS]) {
            pick_tile(t->number - BAR_GUNS);
        }
        return;
    default:
        break;
    }
    if (skies_bar.stage == BAR_LISTED && skies_bar_inside(&skies_bar.list, t->x, t->y)) {
        i = skies_bar_row_at(t->x, t->y);
        if (i >= 0) {
            pick_row(i);
        }
    } else if (skies_bar.back && skies_bar_inside(&skies_bar.back_box, t->x, t->y)) {
        go_back();
    } else if ((i = gun_at(t->x, t->y)) >= 0) {
        pick_gun(i);
    } else if ((i = skies_bar_tile_at(t->x, t->y)) >= 0) {
        pick_tile(i);
    } else if (choosing && (i = round_at(t->x, t->y)) >= 0) {
        pick_round(i);
    } else if (skies_bar.stage == BAR_LISTED && t->y < skies_bar.top) {
        go_back(); /* a click beside the list shuts it */
    }
}

/* A gun, or a command that needs nothing but its round. A finger down on the grid slides to the round it
 * is after, which is narrow for one, and picks where it lifts. */
static int carries(float x, float y) {
    const int gun = gun_at(x, y), tile = skies_bar_tile_at(x, y);
    const int place = tile >= 0 ? skies_ship_bar_tile_command[tile] : -1;
    if ((skies_bar.stage == BAR_ROUND || skies_bar.stage == BAR_LAST) && round_at(x, y) >= 0) {
        return 2;
    }
    if (gun >= 0) {
        return skies_bar.gun_ready[gun] && skies_bar.gun_on != gun;
    }
    return (place == SHIP_WHEEL_GUARD || place == SHIP_WHEEL_FOCUS || place == SHIP_WHEEL_SPECIAL) &&
           skies_bar.tile_ready[tile] && skies_bar.tile_on != tile;
}

/* --- to the game's own menus ----------------------------------------------------------------------- */

/* A step from the cursor at `now` to `want` on the stick, which no option gives another meaning; A there. */
static int towards(int want, int now, int less, int more, int *stick) {
    if (want == now) {
        return PAD_BUTTON_A;
    }
    *stick = want < now ? less : more;
    return 0;
}

static int to_entry(int *stick, int *pages) {
    int i;
    for (i = 0; i < 6; i++) {
        if (menu.ids[i] == skies_bar_goal.id) {
            return towards(i, menu.cursor, STICK_UP, STICK_DOWN, stick);
        }
    }
    if (++*pages > 24) {
        return skies_bar_lost("not listed");
    }
    *stick = menu.cursor < 0 ? STICK_DOWN : STICK_RIGHT;
    return 0;
}

/* A round picker's cursor goes to the round chosen, else along with the pointer. */
static int to_round(int chosen, int now, int *stick) {
    const int want = chosen >= 0 ? chosen : skies_bar.round_hot;
    const int press = want < 0 ? 0 : towards(want, now, STICK_LEFT, STICK_RIGHT, stick);
    return chosen >= 0 ? press : 0;
}

static int next_press(int *stick) {
    static int pages;
    const BarGoal *goal = &skies_bar_goal;
    int tab;

    if (menu.menu == SHIP_MENU_MESSAGE) {
        return closing ? PAD_BUTTON_A : 0;
    }
    if (menu.menu == SHIP_MENU_WHEEL) {
        pages = 0;
        if (skies_bar_back_asked) {
            return skies_battle_buttons() ? PAD_BUTTON_LEFT : PAD_BUTTON_B;
        }
        return goal->kind < 0 ? 0 : towards(goal->kind, menu.command, STICK_UP, STICK_DOWN, stick);
    }
    if (stale || goal->kind != menu.command) {
        return PAD_BUTTON_B;
    }
    switch (menu.menu) {
    case SHIP_MENU_CANNONS:
        return goal->id < 0 ? PAD_BUTTON_B : towards(goal->id, menu.cursor, STICK_UP, STICK_DOWN, stick);
    case SHIP_MENU_MAGIC:
        if (goal->id < 0) {
            return 0;
        }
        if (menu.tab != ship_magic_element(goal->id)) {
            *stick = STICK_RIGHT;
            return ++pages > 24 ? skies_bar_lost("no such colour") : 0;
        }
        return to_entry(stick, &pages);
    case SHIP_MENU_ITEMS:
        if (goal->id < 0) {
            return 0;
        }
        tab = card_of(SHIP_WHEEL_ITEMS, goal->id) == SHIP_CARD_SHIP_ITEM ? 0 : 1;
        if (menu.tab != tab) { /* the row over the list changes it */
            *stick = menu.cursor >= 0 ? STICK_UP : STICK_RIGHT;
            return ++pages > 24 ? skies_bar_lost("no such list") : 0;
        }
        return to_entry(stick, &pages);
    case SHIP_MENU_CREW:
        return goal->id < 0 ? 0 : to_entry(stick, &pages);
    case SHIP_MENU_ROUND:
        return to_round(goal->round, menu.round, stick);
    case SHIP_MENU_LAST_ROUND:
        return goal->round < 0 ? PAD_BUTTON_B : to_round(goal->last, menu.last, stick);
    default:
        return 0;
    }
}

static unsigned int mark(void) {
    const int parts[] = {menu.menu, menu.state, menu.step,  menu.member, menu.command,
                         menu.cursor, menu.tab, menu.page, menu.round,  menu.last};
    return skies_bar_mark(parts, (int)(sizeof(parts) / sizeof(parts[0])));
}

/* --- what the game draws of it ---------------------------------------------------------------------- */

static void gather(void) {
    static const int icons[] = {0x54, 0x55, 0x61}; /* ship_battle_list_draw_rows, by the gun's kind */
    int i;

    if (skies_bar.message) {
        return; /* the game's own box is there */
    }
    for (i = 0; i < BAR_GUNS; i++) {
        const BarRect box = skies_bar.gun[i];
        const int ready = skies_bar.gun_ready[i], kind = skies_bar.gun_kind[i];
        if (skies_bar.gun_there[i]) {
            skies_bar_art(BAR_ART_ICON, icons[kind >= 0 && kind < 3 ? kind : 0], (BarRect){box.x + 4.0f, box.y, 32.0f, box.h},
                          ready || i == skies_bar.gun_on ? 1.0f : 0.35f);
        }
    }
    for (i = 0; i < BAR_TILES; i++) {
        const BarRect box = skies_bar.tile[i];
        const int ready = skies_bar.tile_ready[i];
        if (skies_bar.tile_there[i]) {
            skies_bar_art(BAR_ART_GEAR, skies_ship_bar_tile_command[i], (BarRect){box.x, box.y + 3.0f, box.w, 40.0f}, ready ? 1.0f : 0.35f);
        }
    }
    if (skies_bar.held.w > 0.0f && skies_bar.gun_on >= 0) {
        const int kind = skies_bar.gun_kind[skies_bar.gun_on];
        skies_bar_held_art(BAR_ART_ICON, icons[kind >= 0 && kind < 3 ? kind : 0]);
    } else if (skies_bar.held.w > 0.0f && skies_bar.tile_on >= 0) {
        skies_bar_held_art(BAR_ART_GEAR, skies_ship_bar_tile_command[skies_bar.tile_on]);
    }
}

const BarBattle skies_ship_bar = {up, rest, refresh, take_tap, carries, next_press, mark, gather};
