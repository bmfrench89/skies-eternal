/*
 * --battle-bar (src/features/controls/battle_bar.c): what a click, a tap or a key orders, and that the
 * presses it becomes reach that order through the game's menus, played here by a small copy of
 * them (the wheel, the lists by page and colour, the target cursors).
 */

#include "../../src/features/controls/battle_bar.c"

#include <stdarg.h>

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

static int no_ship(void) { return 0; }
const BarBattle skies_ship_bar = {.up = no_ship}; /* tests/host/ship_bar_tests.c */

/* --- the battle: Vyse, Aika and Fina against three --- */

static int buttons_option, japanese, live, phase = BATTLE_PHASE_CHOOSE, special, buzzes;
static int member, menu = BATTLE_MENU_RING, state = 3, cursor = 3, category, page, settle, colour, bag = 11;
static int command_kind[4], command_id[4], command_target[4], ordered;
static const int elements[] = {3, 3, 0, 0, 4, 4, 1, 1}; /* spells 0 to 7 */
static const float places[BAR_SLOTS][2] = {{-20, -30}, {0, -35}, {20, -30}, {0, 0}, {-25, 30}, {0, 35}, {30, 25}};

int skies_battle_buttons(void) { return buttons_option; }
int skies_language_japanese(void) { return japanese; }
int skies_live_battle_enabled(void) { return live; }
static float wide = 4.0f / 3.0f, hole;
float skies_widescreen_factor(void) { return wide; }
void skies_bar_safe_sides(float *left, float *right) {
    *left = hole;
    *right = 0.0f;
}
void skies_game_text_utf8(const char *text, char *out, size_t size) { snprintf(out, size, "%s", text); }
void battle_menu_sound(int variant) { buzzes += variant == 3; }
static int fighting = 1;
static int in_mode = 1;
int battle_running(void) { return fighting; }
int battle_mode_on(void) { return in_mode; }
int ship_battle_running(void) { return 0; }
int battle_phase(void) { return phase; }
int battle_phase_step(void) { return 2; }
int battle_party_character(int position) { return position >= 0 && position < 3 ? position : -1; }
int battle_slot_present(int slot) { return slot == 0 || slot == 1 || slot == 2 || (slot >= 4 && slot <= 6); }
int battle_slot_able(int slot) { return battle_slot_present(slot); }
int battle_slot_mp(int slot) { return slot < 3 ? 9 : -1; }
int battle_slot_ailments(int slot) { return slot == 1 ? 3 : 0; }
int battle_special_ready(void) { return special; }
int battle_colours_owned(void) { return 3; }
int battle_weapon_colour(int slot) { return slot == 0 ? colour : 0; }
int battle_command_kind(int slot) { return command_kind[slot]; }
int battle_move_element(int id) { return id >= 0 && id < 8 ? elements[id] : -1; }
int battle_move_known(int who, int id) { return who == 0 && (id < 8 || id == 0x24 || id == 0x25); }
int battle_move_payable(int slot, int id) { return slot == 0 && id != 7; }
const char *battle_move_name(int id) { return id >= 0xF0 ? "Sacri Crystal" : id >= 0x24 ? "Cutlass Fury" : "Pyri"; }
const char *battle_move_help(int id) { return id >= 0xF0 ? "Restores 500 HP to one ally." : "Fire damage to enemies in an area."; }
const char *battle_menu_row_name(int row) { return row == 0 ? "Blue Rogues" : "Prophecy"; }
const char *battle_menu_row_help(int row) { return row == 0 ? "All enemies." : "Everyone."; }
int battle_item_count(int id) { return id - 0xEF; }
float battle_slot_height(int slot) { return slot == 5 ? 20.0f : 12.0f; }
int battle_item_ids(int *ids, int maximum) {
    int i;
    for (i = 0; i < bag && i < maximum; i++) {
        ids[i] = 0xF0 + i;
    }
    return i;
}
int battle_move_about(int id, BattleMoveAbout *about) {
    memset(about, 0, sizeof(*about));
    about->spirit = 4;
    about->target = id >= 0xF0 ? 1 : id == 0x25 ? 4 : id == 2 ? 1 : 0x21;
    return 1;
}
int battle_slot_position(int slot, float *x, float *z) {
    *x = places[slot][0];
    *z = places[slot][1];
    return battle_slot_present(slot);
}
void battle_picture_slopes(float *across, float *up) {
    *across = 0.525f;
    *up = 0.433f;
}

static int list_count(void) {
    return menu == BATTLE_MENU_ITEMS ? (bag - page * 6 > 6 ? 6 : bag - page * 6)
           : menu == BATTLE_MENU_ENEMY || menu == BATTLE_MENU_PARTY ? 3 : 2;
}

static int list_id(int row) {
    int id, left = row;
    switch (menu) {
    case BATTLE_MENU_ITEMS: return 0xF0 + page * 6 + row;
    case BATTLE_MENU_ENEMY: return 4 + row;
    case BATTLE_MENU_PARTY: return row;
    case BATTLE_MENU_SMOVE: return 0x24 + row;
    case BATTLE_MENU_SPECIAL: return 0x3C + row;
    default:
        for (id = 0; id < 8; id++) {
            if (elements[id] == category && left-- == 0) {
                return id;
            }
        }
        return -1;
    }
}

int battle_menu_view(BattleMenuView *view) {
    int i;
    memset(view, 0, sizeof(*view));
    view->menu = menu;
    view->state = state;
    view->ready = settle == 0;
    view->member = member;
    view->cursor = settle && menu == BATTLE_MENU_RING ? -1 : cursor;
    view->category = category;
    view->page = page;
    view->pages = 2;
    view->available = menu == BATTLE_MENU_RING ? (member == 0 ? 0x7F : 0x7D) : menu == BATTLE_MENU_ITEMS ? 1 : 0x1B;
    view->count = menu == BATTLE_MENU_RING ? 7 : list_count();
    for (i = 0; menu != BATTLE_MENU_RING && i < view->count; i++) {
        view->ids[i] = list_id(i);
        view->active[i] = view->ids[i] != 7;
    }
    return phase == BATTLE_PHASE_CHOOSE;
}

static void open_menu(int which, int now, int at) {
    menu = which;
    state = now;
    cursor = at;
    settle = 3;
}

static void done(void) {
    command_target[member] = menu == BATTLE_MENU_ENEMY || menu == BATTLE_MENU_PARTY ? list_id(cursor) : -1;
    ordered++;
    member++;
    if (member == 3) {
        member = 0;
        phase = BATTLE_PHASE_ORDER;
    }
    open_menu(BATTLE_MENU_RING, 3, 3);
}

/* The game's menus, a read of the pad later. */
static void game(const PADStatus *pad) {
    static unsigned int before;
    static int back_to;
    unsigned int now = pad->button, edges;
    now |= pad->stickX < -60 ? PAD_BUTTON_LEFT : pad->stickX > 60 ? PAD_BUTTON_RIGHT : 0;
    edges = now & ~before;
    before = now;
    if (settle > 0) {
        settle--;
        return;
    }
    if (phase != BATTLE_PHASE_CHOOSE || edges == 0) {
        return;
    }
    switch (menu) {
    case BATTLE_MENU_RING:
        if (edges & PAD_BUTTON_LEFT && cursor < 6) {
            cursor++, settle = 3;
        } else if (edges & PAD_BUTTON_RIGHT && cursor > 0) {
            cursor--, settle = 3;
        } else if (edges & PAD_BUTTON_Y) {
            colour ^= 1;
        } else if (edges & PAD_BUTTON_B && member > 0) {
            member--;
            open_menu(BATTLE_MENU_RING, 3, 3);
        } else if (edges & PAD_BUTTON_A) {
            command_kind[member] = cursor == 6 && special ? 8 : cursor;
            command_id[member] = -1;
            back_to = BATTLE_MENU_RING;
            page = 0;
            switch (cursor) {
            case 1: category = 0; open_menu(BATTLE_MENU_MAGIC, 2, 0); break;
            case 2: open_menu(BATTLE_MENU_SMOVE, 2, 0); break;
            case 3: open_menu(BATTLE_MENU_ENEMY, 2, 0); break;
            case 5: category = 9; open_menu(BATTLE_MENU_ITEMS, 2, -1); break;
            case 6: if (special) { open_menu(BATTLE_MENU_SPECIAL, 2, 0); } else { done(); } break;
            default: done(); break;
            }
        }
        break;
    case BATTLE_MENU_ENEMY:
    case BATTLE_MENU_PARTY:
        if (edges & PAD_BUTTON_DOWN) {
            cursor = (cursor + 1) % 3;
        } else if (edges & PAD_BUTTON_UP) {
            cursor = (cursor + 2) % 3;
        } else if (edges & PAD_BUTTON_B) {
            open_menu(back_to, back_to == BATTLE_MENU_ITEMS || back_to == BATTLE_MENU_RING ? 3 : 2, back_to == BATTLE_MENU_RING ? 3 : 0);
        } else if (edges & PAD_BUTTON_A) {
            done();
        }
        break;
    default:
        if (menu == BATTLE_MENU_ITEMS && state == 2) {
            if (edges & PAD_BUTTON_A) {
                state = 3, cursor = 0;
            } else if (edges & PAD_BUTTON_B) {
                open_menu(BATTLE_MENU_RING, 3, 5);
            }
        } else if (edges & PAD_BUTTON_DOWN) {
            cursor = (cursor + 1) % list_count();
        } else if (edges & PAD_BUTTON_UP) {
            cursor = (cursor + list_count() - 1) % list_count();
        } else if (edges & PAD_BUTTON_RIGHT) {
            if (menu == BATTLE_MENU_ITEMS) {
                page ^= 1;
                cursor = 0;
            } else if (menu == BATTLE_MENU_MAGIC) {
                do {
                    category = (category + 1) % 6;
                } while ((0x1B & (1 << category)) == 0);
                cursor = 0;
            }
        } else if (edges & PAD_BUTTON_B) {
            if (menu == BATTLE_MENU_ITEMS) {
                state = 2, cursor = -1;
            } else {
                open_menu(BATTLE_MENU_RING, 3, 3);
            }
        } else if (edges & PAD_BUTTON_A) {
            BattleMoveAbout about;
            command_id[member] = list_id(cursor);
            battle_move_about(command_id[member], &about);
            back_to = menu;
            if (menu == BATTLE_MENU_SPECIAL || about.target == 4) {
                done();
            } else {
                open_menu(about.target == 1 ? BATTLE_MENU_PARTY : BATTLE_MENU_ENEMY, 2, 0);
            }
        }
        break;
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

static void new_battle(void) {
    phase = BATTLE_PHASE_ORDER;
    run(3);
    phase = BATTLE_PHASE_CHOOSE;
    member = 0;
    memset(command_id, -1, sizeof(command_id));
    open_menu(BATTLE_MENU_RING, 3, 3);
    run(6);
}

static void click(const BarRect *box) { skies_bar_mouse_pressed(box->x + box->w / 2, box->y + box->h / 2, 0); }
static void click_slot(int slot) {
    skies_bar_mouse_pressed(skies_bar.target_x[slot], (skies_bar.target_top[slot] + skies_bar.target_foot[slot]) / 2, 0);
}
static void touch_box(const BarRect *box) {
    skies_bar_finger_down(box->x + box->w / 2, box->y + box->h / 2);
    skies_bar_finger_up(1);
}

static int apart(const BarRect *a, const BarRect *b) {
    return a->x + a->w <= b->x || b->x + b->w <= a->x || a->y + a->h <= b->y || b->y + b->h <= a->y;
}

/* What is on the bar now: all of it in the picture and none of it over another. */
static int nothing_overlaps(void) {
    BarRect boxes[BAR_TILES + BAR_PARTY + 3];
    int count = 0, i, k;
    for (i = 0; i < BAR_TILES && !(skies_bar.sides && skies_bar.stage == BAR_LISTED); i++) {
        boxes[count++] = skies_bar.tile[i];
    }
    for (i = 0; i < BAR_PARTY; i++) {
        if (skies_bar.party_there[i]) {
            boxes[count++] = skies_bar.party[i];
        }
    }
    if (skies_bar.back) {
        boxes[count++] = skies_bar.back_box;
    }
    if (skies_bar.weapon) {
        boxes[count++] = skies_bar.weapon_box;
    }
    if (skies_bar.stage == BAR_LISTED) {
        boxes[count++] = skies_bar.list;
    }
    for (i = 0; i < count; i++) {
        if (boxes[i].x < skies_bar.left || boxes[i].x + boxes[i].w > skies_bar.right || boxes[i].y < 96.0f ||
            boxes[i].y + boxes[i].h > 480.0f) {
            return 0;
        }
        for (k = 0; k < i; k++) {
            if (!apart(&boxes[i], &boxes[k])) {
                return 0;
            }
        }
    }
    return 1;
}

static int ordered_was(int slot, int kind, int id, int target) {
    const int same = command_kind[slot] == kind && command_id[slot] == id && command_target[slot] == target;
    if (!same) {
        printf("slot %d: %d %d at %d, not %d %d at %d\n", slot, command_kind[slot], command_id[slot], command_target[slot],
               kind, id, target);
    }
    return same;
}

int main(void) {
    int i, taken;

    trace = getenv("TRACE") != NULL;
    new_battle();
    CHECK(!skies_battle_bar_active()); /* off by default */
    skies_battle_bar_enable(1);
    new_battle();
    CHECK(skies_battle_bar_active());

    /* Everyone is in the picture, above the bar and below the gauge. */
    for (i = 0; i < BAR_SLOTS; i++) {
        if (battle_slot_present(i)) {
            CHECK(skies_bar.target_there[i] && skies_bar.target_x[i] > skies_bar.left && skies_bar.target_x[i] < skies_bar.right);
            CHECK(skies_bar.target_top[i] > 80.0f && skies_bar.target_foot[i] < skies_bar.top);
        }
    }
    CHECK(skies_bar.party[2].x + skies_bar.party[2].w < skies_bar.tile[0].x && skies_bar.tile[6].x + skies_bar.tile[6].w <= skies_bar.right);
    CHECK(skies_bar.tile[0].w >= 44.0f && skies_bar.tile[0].h >= 44.0f); /* a finger's */

    click_slot(5); /* one click attacks */
    CHECK((taken = run(60)) > 0 && ordered_was(0, BATTLE_COMMAND_ATTACK, -1, 5));
    if (trace) {
        printf("attack: %d reads\n", taken);
    }
    run(6);
    CHECK(skies_bar.member == 1 && skies_bar.stage == BAR_TOP && skies_bar.back);
    click(&skies_bar.tile[4]); /* Guard */
    CHECK(run(60) && ordered_was(1, BATTLE_COMMAND_GUARD, -1, -1));
    run(6);
    skies_bar_mouse_pressed(0.0f, 200.0f, 1); /* the right button: back to the member before */
    run(12);
    CHECK(member == 1 && skies_bar.member == 1);
    click(&skies_bar.tile[1]); /* no magic: refused */
    buzzes = 0;
    run(10);
    CHECK(buzzes == 1 && skies_bar.stage == BAR_TOP && menu == BATTLE_MENU_RING);

    /* An item from the second page onto Fina's box. */
    new_battle();
    click(&skies_bar.tile[3]);
    run(4);
    CHECK(skies_bar.stage == BAR_LISTED && skies_bar.rows == 11 && skies_bar.first == 0);
    skies_bar_wheel(3.0f);
    run(2);
    CHECK(skies_bar.first == 3);
    skies_bar_wheel(9.0f);
    run(2);
    CHECK(skies_bar.first == 4); /* no further than the end */
    click(&skies_bar.row[5]);
    run(30);
    CHECK(skies_bar.stage == BAR_AIMING && menu == BATTLE_MENU_PARTY);
    click(&skies_bar.party[2]);
    CHECK((taken = run(120)) > 0 && ordered_was(0, BATTLE_COMMAND_ITEM, 0xF9, 2));

    /* Magic by a finger; the game's cursor does not move until something is touched. */
    new_battle();
    touch_box(&skies_bar.tile[1]);
    run(20);
    CHECK(skies_bar.touch && skies_bar.stage == BAR_LISTED && skies_bar.rows == 8 && menu == BATTLE_MENU_MAGIC);
    CHECK(skies_bar.shown == 5 && skies_bar.row[0].h >= 40.0f); /* a thumb's */
    CHECK(skies_bar.entry[0].element == 0 && skies_bar.entry[7].element == 4 && !skies_bar.entry[3].active);
    touch_box(&skies_bar.row[3]); /* can't be paid */
    run(4);
    CHECK(skies_bar.stage == BAR_LISTED);
    skies_bar_finger_down(skies_bar.row[4].x + 20.0f, skies_bar.row[4].y + 15.0f); /* a drag scrolls, and picks nothing */
    skies_bar_finger_moved(skies_bar.row[4].x + 20.0f, skies_bar.row[4].y - 30.0f);
    run(2);
    skies_bar_finger_up(1);
    run(2);
    CHECK(skies_bar.stage == BAR_LISTED && skies_bar.first == 1);
    touch_box(&skies_bar.row[3]); /* the 5th: element 3's first */
    run(40);
    CHECK(skies_bar.stage == BAR_AIMING && menu == BATTLE_MENU_ENEMY && skies_bar_goal.id == 0);
    skies_bar_back();
    run(20);
    CHECK(skies_bar.stage == BAR_LISTED && menu == BATTLE_MENU_MAGIC);
    touch_box(&skies_bar.row[3]);
    run(40);
    skies_bar_finger_down(skies_bar.target_x[6] + 12.0f, skies_bar.target_top[6] - 8.0f); /* a near miss is close enough */
    skies_bar_finger_up(1);
    CHECK(run(60) && ordered_was(0, BATTLE_COMMAND_MAGIC, 0, 6));

    /* While that turn plays the touch controls' pad stays away, until a finger asks for it or the battle ends. */
    phase++;
    run(2);
    CHECK(!skies_battle_bar_active() && skies_battle_bar_hides_pad());
    CHECK(skies_bar_wake_pad() && !skies_battle_bar_hides_pad() && !skies_bar_wake_pad());
    phase--;
    run(2);
    CHECK(skies_battle_bar_active() && skies_battle_bar_hides_pad() && !skies_bar_wake_pad());
    phase++;
    fighting = 0;
    run(2);
    CHECK(!skies_battle_bar_hides_pad());
    /* On the results screens a click is A, for one read; elsewhere it is nothing. */
    {
        PADStatus pad;
        for (i = 0; i < 3; i++) {
            in_mode = i < 2;
            skies_bar_mouse_pressed(300.0f, 200.0f, i == 1); /* the right button is not */
            memset(&pad, 0, sizeof(pad));
            skies_battle_bar_pad(&pad, 1);
            CHECK(pad.button == (i == 0 ? PAD_BUTTON_A : 0));
            memset(&pad, 0, sizeof(pad));
            skies_battle_bar_pad(&pad, 1);
            CHECK(pad.button == 0);
        }
        in_mode = 1;
    }
    fighting = 1;
    phase--;

    /* The Attack tile dragged onto an enemy, by a finger and by the mouse. */
    new_battle();
    skies_bar_finger_down(skies_bar.tile[0].x + 20.0f, skies_bar.tile[0].y + 20.0f);
    skies_bar_finger_moved(skies_bar.target_x[4], skies_bar.target_foot[4] - 5.0f);
    run(3);
    CHECK(skies_bar.stage == BAR_AIMING);
    CHECK(skies_bar.held.w > 0.0f && skies_bar.held.y + skies_bar.held.h < skies_bar.target_foot[4] - 5.0f); /* its picture, over the finger */
    skies_bar_finger_up(1);
    CHECK(run(60) && ordered_was(0, BATTLE_COMMAND_ATTACK, -1, 4));
    new_battle();
    click(&skies_bar.tile[0]);
    CHECK(skies_bar.held.w == 0.0f); /* held, not moved */
    skies_bar_mouse_moved(skies_bar.target_x[6], skies_bar.target_foot[6] - 5.0f, 100.0f);
    run(3);
    CHECK(skies_bar_inside(&skies_bar.held, skies_bar.target_x[6], skies_bar.target_foot[6] - 5.0f));
    skies_bar_mouse_released(skies_bar.target_x[6], skies_bar.target_foot[6] - 5.0f);
    CHECK(run(60) && ordered_was(0, BATTLE_COMMAND_ATTACK, -1, 6));

    /* An S-move at everyone: a click gives it, a finger asks twice. */
    new_battle();
    click(&skies_bar.tile[2]);
    run(4);
    click(&skies_bar.row[1]);
    CHECK(run(60) && ordered_was(0, BATTLE_COMMAND_SMOVE, 0x25, -1));
    new_battle();
    touch_box(&skies_bar.tile[2]);
    run(4);
    touch_box(&skies_bar.row[1]);
    CHECK(run(40) == 0 && skies_bar.row_on == 1 && skies_bar.help[0] != '\0');
    touch_box(&skies_bar.row[1]);
    CHECK(run(60) && ordered_was(0, BATTLE_COMMAND_SMOVE, 0x25, -1));

    /* The special commands in Run's place, by key; the weapon's colour. */
    special = 1;
    new_battle();
    skies_bar_number(6);
    run(40);
    CHECK(skies_bar.special && skies_bar.stage == BAR_LISTED && skies_bar.rows == 2);
    skies_bar_number(1);
    CHECK(run(60) && ordered_was(0, 8, 0x3D, -1));
    special = 0;
    new_battle();
    CHECK(skies_bar.weapon);
    click(&skies_bar.weapon_box);
    run(10);
    CHECK(colour == 1 && skies_bar.colour == 1 && menu == BATTLE_MENU_RING);

    /* A change of mind goes back out of the game's menus too. */
    click(&skies_bar.tile[3]);
    run(20);
    click(&skies_bar.tile[4]);
    CHECK(run(80) && ordered_was(0, BATTLE_COMMAND_GUARD, -1, -1));

    /* A controller brings the wheel back, its press kept from the menus; the mouse brings the bar. */
    new_battle();
    {
        PADStatus pad = {0};
        pad.button = PAD_BUTTON_A;
        skies_bar_controller();
        skies_battle_bar_pad(&pad, 1);
        CHECK(!skies_battle_bar_active() && pad.button == 0);
        pad.button = 0;
        skies_battle_bar_pad(&pad, 1);
        pad.button = PAD_BUTTON_A;
        skies_battle_bar_pad(&pad, 1);
        CHECK(pad.button == PAD_BUTTON_A);
        skies_bar_mouse_moved(300.0f, 200.0f, 5.0f);
        skies_battle_bar_pad(&pad, 1);
        CHECK(!skies_battle_bar_active());
        skies_bar_mouse_pressed(skies_bar.target_x[5], skies_bar.target_foot[5], 0);
        CHECK(run(30) == 0 && skies_battle_bar_active()); /* that click only brought it */
        skies_battle_bar_pad(&pad, 0);
        CHECK(!skies_battle_bar_active() && pad.button == PAD_BUTTON_A); /* a script or a replay has the pad */
    }
    live = 1;
    run(1);
    CHECK(!skies_battle_bar_active());
    live = 0;

    /* The commands at the sides, for a finger on a screen as wide as a phone's. */
    wide = 5.0f / 3.0f;
    new_battle();
    CHECK(!skies_bar.sides && skies_bar.top < 480.0f); /* the mouse was used last */
    touch_box(&skies_bar.weapon_box);
    run(6);
    CHECK(skies_bar.sides && nothing_overlaps());
    for (i = 0; i < 7; i++) {
        CHECK(!skies_bar.target_there[i] || (skies_bar.target_x[i] > skies_bar.field_left && skies_bar.target_x[i] < skies_bar.field_right &&
                                             skies_bar.target_top[i] > 90.0f && skies_bar.target_foot[i] < 480.0f));
    }
    new_battle();
    touch_box(&skies_bar.tile[1]);
    run(20);
    CHECK(skies_bar.stage == BAR_LISTED && nothing_overlaps());
    touch_box(&skies_bar.row[0]);
    run(20);
    CHECK(skies_bar.stage == BAR_AIMING && nothing_overlaps());
    touch_box(&skies_bar.party[2]); /* a spell for a friend */
    CHECK(run(120) && ordered_was(0, BATTLE_COMMAND_MAGIC, 2, 2));
    new_battle();
    touch_box(&skies_bar.tile[0]);
    run(20);
    skies_bar_finger_down(skies_bar.target_x[5], skies_bar.target_foot[5] - 5.0f);
    skies_bar_finger_up(1);
    CHECK(run(120) && ordered_was(0, BATTLE_COMMAND_ATTACK, -1, 5));
    new_battle();
    touch_box(&skies_bar.tile[1]);
    run(20);
    touch_box(&skies_bar.back_box);
    run(20);
    CHECK(skies_bar.stage == BAR_TOP);
    {
        const float before = skies_bar.party[0].x, field = skies_bar.field_left;
        hole = 30.0f;
        run(2);
        CHECK(skies_bar.party[0].x == before + 30.0f && skies_bar.field_left == field + 30.0f && nothing_overlaps());
        hole = 0.0f;
    }
    CHECK(skies_battle_bar_place_set("bottom") && !skies_battle_bar_place_set("left"));
    run(2);
    CHECK(!skies_bar.sides && nothing_overlaps());
    wide = 4.0f / 3.0f;
    skies_battle_bar_place_set("sides");
    run(2);
    CHECK(skies_bar.sides && nothing_overlaps());
    wide = 1.0f;
    run(2);
    CHECK(!skies_bar.sides); /* no room */

    if (failures == 0) {
        printf("battle bar tests passed\n");
    }
    return failures != 0;
}
