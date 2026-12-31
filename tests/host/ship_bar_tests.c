/*
 * --battle-bar between ships (src/features/controls/ship_bar.c): what a click, a drag or a key orders,
 * and that the presses it becomes reach that order through the ship battle's menus, played here by
 * a small copy of them (the wheel, the guns, the lists by page and tab, the round pickers).
 */

#include "../../src/features/controls/battle_bar_parts.h"
#include "../../src/game/include/battle_access.h"
#include "../../src/game/include/ship_access.h"
#include "platform.h"

#include <dolphin/pad.h>

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int failures, trace;

#define CHECK(condition)                                                                                               \
    do {                                                                                                               \
        if (!(condition)) {                                                                                            \
            printf("line %d: %s\n", __LINE__, #condition);                                                             \
            failures++;                                                                                                \
        }                                                                                                              \
    } while (0)

void skies_log(SkiesLogLevel level, const char *module, const char *format, ...) {
    va_list list;
    (void)level;
    if (trace) {
        va_start(list, format);
        printf("%s: ", module);
        vprintf(format, list);
        printf("\n");
        va_end(list);
    }
}

/* --- not a battle on foot --- */

int battle_running(void) { return 0; }
int battle_mode_on(void) { return 0; }
int battle_phase(void) { return 0; }
int battle_phase_step(void) { return 0; }
int battle_menu_view(BattleMenuView *view) { return view == NULL; }
int battle_party_character(int position) { return position; }
int battle_slot_present(int slot) { return slot < 0; }
int battle_slot_able(int slot) { return slot < 0; }
int battle_slot_mp(int slot) { return slot; }
int battle_slot_ailments(int slot) { return slot; }
int battle_special_ready(void) { return 0; }
int battle_colours_owned(void) { return 0; }
int battle_weapon_colour(int slot) { return slot; }
int battle_command_kind(int slot) { return slot; }
int battle_move_element(int id) { return id; }
int battle_move_known(int who, int id) { return who == id; }
int battle_move_payable(int slot, int id) { return slot == id; }
const char *battle_move_name(int id) { return id ? "" : NULL; }
const char *battle_move_help(int id) { return id ? "" : NULL; }
const char *battle_menu_row_name(int row) { return row ? "" : NULL; }
const char *battle_menu_row_help(int row) { return row ? "" : NULL; }
int battle_item_count(int id) { return id; }
int battle_item_ids(int *ids, int maximum) { return ids == NULL ? maximum : 0; }
int battle_move_about(int id, BattleMoveAbout *about) { return about == NULL && id; }
float battle_slot_height(int slot) { return (float)slot; }
int battle_slot_position(int slot, float *x, float *z) { return x == z && slot; }
void battle_picture_slopes(float *across, float *up) { *across = *up = 1.0f; }

/* --- the ship battle: four at the guns --- */

static int buttons_option, buzzes, playing = 1, special = 2, special_silent;
static int member, state = 6, step, command = 3, gun, tab, page, cursor, round_now, last_now, settle;
static int ordered, spirit = 30;
typedef struct Card { int kind, who, id, last; } Card;
static Card grid[8];
static const int gun_kinds[] = {SHIP_CANNON_MAIN, SHIP_CANNON_SECONDARY, SHIP_CANNON_TORPEDO, SHIP_CANNON_MAIN, SHIP_CANNON_KIND_SPECIAL};
static const int elements[] = {3, 3, 0, 0, 4}; /* spells 0 to 4 */

int skies_battle_buttons(void) { return buttons_option; }
int skies_language_japanese(void) { return 0; }
int skies_live_battle_enabled(void) { return 0; }
float skies_widescreen_factor(void) { return 1.0f; }
void skies_bar_safe_sides(float *left, float *right) { *left = *right = 0.0f; }
void skies_game_text_utf8(const char *text, char *out, size_t size) { snprintf(out, size, "%s", text); }
void battle_menu_sound(int variant) { buzzes += variant == 3; }
const char *skies_ship_word(int place) { return place == SHIP_WHEEL_GUARD ? "Guard" : "Focus"; }

int ship_battle_running(void) { return playing; }
int ship_rounds(void) { return 4; }
int ship_cannon_kind(int cannon) { return cannon >= 0 && cannon < 5 ? gun_kinds[cannon] : -1; }
int ship_cannon_cost(int cannon) { return 4 + cannon; }
int ship_magic_element(int spell) { return spell < 5 ? elements[spell] : 5; }
int ship_magic_known(int who, int spell) { return who == 0 && spell < 5; }
int ship_magic_cost(int spell) { return spell == 4 ? 99 : 5; }
int ship_can_magic(int who, int spell) { return ship_magic_known(who, spell) && ship_magic_cost(spell) <= spirit ? 5 : -1; }
int ship_crew_known(int id) { return id < 9; }
int ship_crew_cost(int id) { return id; }
int ship_can_crew(int id) { return id == 2 ? -1 : id; }
int ship_item_left(int kind, int id) { return kind + id; }
int ship_special_answers(void) { return !special_silent; }
int ship_wheel_gear(int place) { return place == SHIP_WHEEL_SPECIAL ? special : place == SHIP_WHEEL_RUN ? 1 : 2; }
const char *ship_command_name(int kind, int id) { return id < 0 ? NULL : kind == SHIP_CARD_CANNON ? "Main Cannon" : "Thing"; }
const char *ship_command_help(int kind, int id) { return id < 0 || kind < 0 ? NULL : "What it does."; }

static int fired(int cannon) {
    int i;
    for (i = 0; i < 4; i++) {
        if (grid[i].kind == SHIP_CARD_CANNON && grid[i].id == cannon) {
            return 1;
        }
    }
    return 0;
}
int ship_round_open(int who, int kind, int id, int round) {
    (void)who;
    return round >= 0 && round < 4 && grid[round].kind < 0 && (kind != SHIP_CARD_CANNON || !fired(id)) &&
           (kind != SHIP_CARD_CANNON || id != SHIP_CANNON_SPECIAL || round == 2);
}
int ship_can_cannon(int who, int cannon) {
    int i;
    for (i = 0; i < 4 && !ship_round_open(who, SHIP_CARD_CANNON, cannon, i); i++) {
    }
    return i < 4 ? ship_cannon_cost(cannon) : -1;
}
int ship_last_round(int cannon, int first) {
    return gun_kinds[cannon] == SHIP_CANNON_SECONDARY || gun_kinds[cannon] == SHIP_CANNON_TORPEDO ? first + 3 : first;
}
int ship_item_ids(int kind, int *ids, int maximum) { /* eight of the ship's and three of the bag's */
    int i, count = kind == SHIP_CARD_SHIP_ITEM ? 8 : 3;
    for (i = 0; i < count && i < maximum; i++) {
        ids[i] = (kind == SHIP_CARD_SHIP_ITEM ? 0x1E0 : 0xF0) + i;
    }
    return count;
}

static int entry(int row) {
    int i, left = row + page * 6, count = tab == 0 ? 8 : 3;
    switch (command) {
    case SHIP_WHEEL_ITEMS:
        return left < count ? (tab == 0 ? 0x1E0 : 0xF0) + left : -1;
    case SHIP_WHEEL_CREW:
        return left < 9 ? left : -1;
    case SHIP_WHEEL_MAGIC:
        for (i = 0; i < 5; i++) {
            if (elements[i] == tab && left-- == 0) {
                return i;
            }
        }
    }
    return -1;
}

enum { PAGE_LIST = 2, PAGE_ROUND = 5, PAGE_LAST = 6 };
int ship_menu_view(ShipMenuView *view) {
    int i;
    memset(view, 0, sizeof(*view));
    view->state = state;
    view->step = step;
    view->member = member;
    view->command = command;
    view->cursor = command == SHIP_WHEEL_ATTACK && step == PAGE_LIST ? gun : cursor;
    view->tab = tab;
    view->page = page;
    view->round = round_now;
    view->last = last_now;
    for (i = 0; i < 6; i++) {
        view->ids[i] = state == 9 && step == PAGE_LIST ? entry(i) : -1;
    }
    if (state == 6) {
        view->menu = SHIP_MENU_WHEEL;
        view->ready = settle == 0;
    } else if (state == 13) {
        view->menu = SHIP_MENU_MESSAGE;
        view->ready = 1;
    } else if (state == 9 && step == PAGE_LIST) {
        view->menu = command == SHIP_WHEEL_ATTACK  ? SHIP_MENU_CANNONS
                     : command == SHIP_WHEEL_MAGIC ? SHIP_MENU_MAGIC
                     : command == SHIP_WHEEL_ITEMS ? SHIP_MENU_ITEMS : SHIP_MENU_CREW;
        view->ready = 1;
    } else if (state == 9) {
        view->menu = step == PAGE_ROUND ? SHIP_MENU_ROUND : step == PAGE_LAST ? SHIP_MENU_LAST_ROUND : SHIP_MENU_NONE;
        view->ready = view->menu != SHIP_MENU_NONE;
    }
    return playing;
}

static int card(void) {
    static const int cards[] = {SHIP_CARD_RUN, SHIP_CARD_SHIP_ITEM, SHIP_CARD_GUARD, SHIP_CARD_CANNON,
                                SHIP_CARD_MAGIC, SHIP_CARD_FOCUS, SHIP_CARD_CANNON, SHIP_CARD_CREW};
    return command == SHIP_WHEEL_ITEMS && tab ? SHIP_CARD_ITEM : cards[command];
}

static int open_from(int from, int way) {
    int i;
    const int id = command == SHIP_WHEEL_SPECIAL ? 4 : gun;
    for (i = from; i >= 0 && i < 4; i += way) {
        if (ship_round_open(member, card(), id, i)) {
            return i;
        }
    }
    return -1;
}

static void to_wheel(void) {
    state = 6;
    step = 0;
    settle = 3;
}

static void done(void) {
    grid[round_now] = (Card){card(), member, card() == SHIP_CARD_CANNON ? (command == SHIP_WHEEL_SPECIAL ? 4 : gun)
                                             : step == PAGE_ROUND ? entry(cursor) : -1, last_now};
    ordered++;
    member++;
    command = SHIP_WHEEL_ATTACK;
    to_wheel();
}

static void game(const PADStatus *pad) {
    static unsigned int before;
    unsigned int now = pad->button, edges;
    int to;
    now |= pad->stickX < -60 ? PAD_BUTTON_LEFT : pad->stickX > 60 ? PAD_BUTTON_RIGHT : 0;
    now |= pad->stickY < -60 ? PAD_BUTTON_DOWN : pad->stickY > 60 ? PAD_BUTTON_UP : 0;
    edges = now & ~before;
    before = now;
    if (settle > 0) {
        settle--;
        return;
    }
    if (state == 9 && step == 4) {
        step = PAGE_ROUND;
        round_now = open_from(0, 1);
        last_now = -1;
        return;
    }
    if (edges == 0) {
        return;
    }
    if (state == 13) {
        if (edges & PAD_BUTTON_A) {
            to_wheel();
        }
    } else if (state == 6) {
        if (edges & PAD_BUTTON_UP && command > 0) {
            command--, settle = 3;
            command -= command == SHIP_WHEEL_SPECIAL && special == 0;
        } else if (edges & PAD_BUTTON_DOWN && command < 7) {
            command++, settle = 3;
            command += command == SHIP_WHEEL_SPECIAL && special == 0;
        } else if (edges & PAD_BUTTON_B && member > 0) {
            int i;
            member--;
            for (i = 0; i < 4; i++) {
                if (grid[i].who == member) {
                    grid[i].kind = -1;
                }
            }
            command = SHIP_WHEEL_ATTACK;
            to_wheel();
        } else if (edges & PAD_BUTTON_A) {
            if (command == SHIP_WHEEL_SPECIAL && special == 1) {
                state = 13;
                return;
            }
            state = 9;
            gun = tab = page = cursor = 0;
            step = command == SHIP_WHEEL_GUARD || command == SHIP_WHEEL_FOCUS || command == SHIP_WHEEL_SPECIAL ? 4 : PAGE_LIST;
        }
    } else if (step == PAGE_LIST) {
        if (edges & PAD_BUTTON_B) {
            to_wheel();
        } else if (edges & PAD_BUTTON_A) {
            step = cursor >= 0 ? 4 : PAGE_LIST;
        } else if (command == SHIP_WHEEL_ATTACK) {
            gun = (gun + (edges & PAD_BUTTON_DOWN ? 1 : edges & PAD_BUTTON_UP ? 3 : 0)) % 4;
        } else if (edges & PAD_BUTTON_DOWN) {
            cursor = entry(cursor + 1) >= 0 ? cursor + 1 : command == SHIP_WHEEL_ITEMS ? -1 : 0;
        } else if (edges & PAD_BUTTON_UP) {
            cursor = cursor > (command == SHIP_WHEEL_ITEMS ? -1 : 0) ? cursor - 1 : cursor;
        } else if (edges & PAD_BUTTON_RIGHT) {
            if (command == SHIP_WHEEL_MAGIC) {
                do {
                    tab = (tab + 1) % 6;
                } while (entry(0) < 0);
                cursor = 0;
            } else if (cursor < 0) {
                tab ^= 1;
                page = 0;
            } else {
                page++;
                if (entry(0) < 0) {
                    page = 0;
                }
                cursor = 0;
            }
        }
    } else if (step == PAGE_ROUND) {
        if (edges & (PAD_BUTTON_LEFT | PAD_BUTTON_RIGHT)) {
            to = edges & PAD_BUTTON_LEFT ? open_from(round_now - 1, -1) : open_from(round_now + 1, 1);
            round_now = to >= 0 ? to : round_now;
        } else if (edges & PAD_BUTTON_B) {
            if (command == SHIP_WHEEL_GUARD || command == SHIP_WHEEL_FOCUS || command == SHIP_WHEEL_SPECIAL) {
                to_wheel();
            } else {
                step = PAGE_LIST;
            }
        } else if (edges & PAD_BUTTON_A) {
            if (command == SHIP_WHEEL_ATTACK && (gun == 1 || gun == 2)) {
                step = PAGE_LAST;
                last_now = round_now + (gun == 2);
            } else {
                done();
            }
        }
    } else if (step == PAGE_LAST) {
        if (edges & PAD_BUTTON_LEFT && last_now > round_now + (gun == 2)) {
            last_now--;
        } else if (edges & PAD_BUTTON_RIGHT && last_now < round_now + 3) {
            last_now++;
        } else if (edges & PAD_BUTTON_B) {
            step = PAGE_ROUND;
        } else if (edges & PAD_BUTTON_A) {
            done();
        }
    }
}

static int run(int reads) {
    int i, before = ordered;
    PADStatus pad;
    for (i = 0; i < reads && (ordered == before || i == 0); i++) {
        memset(&pad, 0, sizeof(pad));
        skies_battle_bar_pad(&pad, 1);
        game(&pad);
    }
    return ordered > before ? i : 0;
}

static void new_turn(void) {
    int i;
    playing = 0;
    run(2);
    playing = 1;
    for (i = 0; i < 8; i++) {
        grid[i] = (Card){-1, -1, -1, -1};
    }
    member = 0;
    command = SHIP_WHEEL_ATTACK;
    to_wheel();
    run(6);
}

static void click(const BarRect *box) { skies_bar_mouse_pressed(box->x + box->w / 2, box->y + box->h / 2, 0); }
static void click_round(int round) { click(&skies_bar.cell[round]); }

static int dealt(int round, int kind, int who, int id, int last) {
    const Card *c = &grid[round];
    const int same = c->kind == kind && c->who == who && c->id == id && c->last == last;
    if (!same) {
        printf("round %d: %d of %d, %d to %d\n", round, c->kind, c->who, c->id, c->last);
    }
    return same;
}

static void slide(void) {
    /* A finger down on the grid picks nothing until it lifts, and then the round it has slid to. */
    new_turn();
    skies_bar_finger_down(skies_bar.gun[0].x + 30.0f, skies_bar.gun[0].y + 20.0f);
    skies_bar_finger_up(1);
    run(8);
    CHECK(skies_bar.stage == BAR_ROUND && skies_bar.touch);
    skies_bar_finger_down(skies_bar.cell[0].x + 12.0f, skies_bar.cell[0].y + 40.0f);
    skies_bar_finger_moved(skies_bar.cell[2].x + 12.0f, skies_bar.cell[2].y + 44.0f);
    CHECK(run(20) == 0);
    CHECK(skies_bar.round_hot == 2 && skies_bar_goal.round < 0);
    skies_bar_finger_up(1);
    CHECK(run(40) && dealt(2, SHIP_CARD_CANNON, 0, 0, -1));
}

static void turn(void) {
    int i;

    /* A gun and then its round; the last gun dragged onto one. */
    new_turn();
    CHECK(skies_battle_bar_active() && skies_bar.ship && !skies_bar.back);
    for (i = 0; i < BAR_GUNS; i++) {
        CHECK(skies_bar.gun_there[i] && skies_bar.gun_ready[i] && skies_bar.gun[i].h >= 44.0f);
    }
    CHECK(skies_bar.gun[3].x + skies_bar.gun[3].w <= skies_bar.right && skies_bar.tile[6].y + skies_bar.tile[6].h <= 480.0f);
    click(&skies_bar.gun[0]);
    run(20);
    CHECK(skies_bar.stage == BAR_ROUND && step == PAGE_ROUND && skies_bar.round_open[1] && !skies_bar.round_open[4]);
    CHECK(skies_bar.order[0] != '\0' && skies_bar.help[0] != '\0');
    skies_bar_mouse_moved(skies_bar.cell[3].x + 9.0f, 100.0f, 1.0f); /* the game's cursor goes along */
    run(20);
    CHECK(round_now == 3 && ordered == 0);
    click_round(1);
    CHECK(run(40) && dealt(1, SHIP_CARD_CANNON, 0, 0, -1));
    run(6);
    CHECK(skies_bar.member == 1 && skies_bar.back && !skies_bar.gun_ready[0]);
    buzzes = 0;
    click(&skies_bar.gun[0]); /* fired already */
    run(3);
    CHECK(buzzes == 1 && skies_bar.stage == BAR_TOP);
    skies_bar_finger_down(skies_bar.gun[3].x + 30.0f, skies_bar.gun[3].y + 20.0f);
    skies_bar_finger_moved(skies_bar.gun[3].x, skies_bar.gun[3].y - 100.0f);
    run(8);
    CHECK(skies_bar.stage == BAR_ROUND && skies_bar.gun_on == 3);
    skies_bar_finger_moved(skies_bar.cell[0].x + 12.0f, skies_bar.cell[0].y + 40.0f);
    run(20);
    CHECK(skies_bar.round_hot == 0);
    CHECK(skies_bar.held.w > 0.0f && skies_bar.held.x < skies_bar.cell[0].x + 12.0f); /* the gun's picture is along */
    skies_bar_finger_up(1);
    CHECK(run(40) && dealt(0, SHIP_CARD_CANNON, 1, 3, -1));

    /* A secondary gun runs on, by keys; a round that is taken buzzes. */
    run(6);
    skies_bar_number(1);
    run(20);
    CHECK(skies_bar.stage == BAR_ROUND && skies_bar_goal.id == 1);
    buzzes = 0;
    skies_bar_number(0);
    run(3);
    CHECK(buzzes == 1 && skies_bar.stage == BAR_ROUND);
    skies_bar_number(2);
    run(20);
    CHECK(skies_bar.stage == BAR_LAST && step == PAGE_LAST && skies_bar.round_open[5] && !skies_bar.round_open[6]);
    skies_bar_back(); /* another first round after all */
    run(20);
    CHECK(skies_bar.stage == BAR_ROUND && step == PAGE_ROUND);
    skies_bar_number(2);
    run(1);
    skies_bar_number(4);
    CHECK(run(60) && dealt(2, SHIP_CARD_CANNON, 2, 1, 4));

    /* Back to the member before, and a torpedo, which lands later. */
    run(6);
    CHECK(skies_bar.member == 3);
    skies_bar_mouse_pressed(300.0f, 300.0f, 1);
    run(20);
    CHECK(member == 2 && grid[2].kind < 0 && skies_bar.member == 2);
    click(&skies_bar.gun[2]);
    run(2);
    click_round(3);
    run(20);
    CHECK(skies_bar.stage == BAR_LAST && !skies_bar.round_open[3] && skies_bar.round_open[4]);
    click_round(5);
    CHECK(run(60) && dealt(3, SHIP_CARD_CANNON, 2, 2, 5));

    /* Lists: an item from the second tab, a spell of another colour, a crew member on the second page. */
    new_turn();
    click(&skies_bar.tile[1]);
    run(20);
    CHECK(skies_bar.stage == BAR_LISTED && skies_bar.rows == 11 && skies_bar.shown == 4 && skies_bar.list.y > 150.0f);
    skies_bar_wheel(20.0f);
    run(2);
    CHECK(skies_bar.first == 7);
    click(&skies_bar.row[2]);
    run(60);
    CHECK(skies_bar.stage == BAR_ROUND && step == PAGE_ROUND);
    skies_bar_back(); /* back in the list, another at once */
    run(1);
    click(&skies_bar.row[3]);
    run(1);
    click_round(3);
    CHECK(run(120) && dealt(3, SHIP_CARD_ITEM, 0, 0xF2, -1));
    new_turn();
    click(&skies_bar.tile[2]);
    run(4);
    buzzes = 0;
    skies_bar_wheel(9.0f);
    run(2);
    click(&skies_bar.row[3]); /* can't be paid */
    run(2);
    CHECK(buzzes == 1 && skies_bar.stage == BAR_LISTED);
    click(&skies_bar.row[2]);
    run(2);
    click_round(0);
    CHECK(run(120) && dealt(0, SHIP_CARD_MAGIC, 0, 1, -1));
    run(6);
    CHECK(skies_bar_tile_at(skies_bar.tile[4].x + 5.0f, skies_bar.tile[4].y + 5.0f) == 4);
    click(&skies_bar.tile[4]);
    run(4);
    skies_bar_wheel(9.0f);
    run(2);
    click(&skies_bar.row[3]);
    run(2);
    click_round(1);
    CHECK(run(120) && dealt(1, SHIP_CARD_CREW, 1, 8, -1));

    /* A change of mind while the game asks for the first gun's round. */
    run(6);
    click(&skies_bar.gun[0]);
    run(20);
    click(&skies_bar.gun[3]);
    run(1);
    click_round(3);
    CHECK(run(80) && dealt(3, SHIP_CARD_CANNON, 2, 3, -1));

    /* The special cannon in its one round; without the Spirit the game's message is up until a click. */
    run(6);
    click(&skies_bar.tile[5]);
    run(30);
    CHECK(skies_bar.round_open[2] && !skies_bar.round_open[3]);
    click_round(2);
    CHECK(run(40) && dealt(2, SHIP_CARD_CANNON, 3, 4, -1));
    special = 1;
    new_turn();
    click(&skies_bar.tile[5]);
    run(40);
    CHECK(state == 13 && skies_bar.message && skies_battle_bar_active());
    run(10);
    CHECK(state == 13);
    skies_bar_mouse_pressed(300.0f, 100.0f, 0);
    run(12);
    CHECK(state == 6 && skies_bar.stage == BAR_TOP && !skies_bar.message);
    /* With no round for it this turn the game would only buzz: the bar does, once, and presses nothing. */
    special_silent = 1;
    new_turn();
    run(6);
    buzzes = 0;
    click(&skies_bar.tile[5]);
    run(40);
    CHECK(buzzes == 1 && state == 6 && command == SHIP_WHEEL_ATTACK && skies_bar.stage == BAR_TOP && skies_bar.tile_on < 0);
    special_silent = 0;
    special = 0;
    run(2);
    CHECK(!skies_bar.tile_there[5]);
    click(&skies_bar.tile[4]); /* past the gear that isn't there */
    run(40);
    CHECK(command == SHIP_WHEEL_CREW && step == PAGE_LIST);
    special = 2;
}

int main(void) {
    trace = getenv("TRACE") != NULL;
    skies_battle_bar_enable(1);
    ordered = 0;
    turn();
    slide();
    ordered = 0;
    if (failures == 0) {
        printf("ship bar tests passed\n");
    }
    return failures != 0;
}
