/*
 * The battle bar (docs/controls.md, "The battle bar"): --battle-bar gives battles a
 * layout made for a mouse or a finger: here those on foot, in ship_bar.c those between ships. A port feature with no console counterpart, off by default.
 *
 * Every command is a tile along the bottom of the screen, beside the party; the whole field stays
 * in view above them; and an enemy is attacked by clicking it. Magic, S-Move and Items open one
 * list that scrolls, and the choice is then clicked onto whoever gets it.
 *
 * The bar only decides. The game's own wheel, lists and target cursor still run underneath,
 * undrawn, and what was clicked reaches them as presses of controller 1 (walk, below), each
 * waiting for the menu to answer the one before, as the bot's do (src/devtools/battle_driver.c).
 * So the rules, the costs, the sounds and the random chain are the console's, and a --record-pad
 * recording made with the bar replays without it.
 *
 * A controller's button or stick, or a key that stands for one, brings the console's layout back
 * where the menus stand; the mouse or a finger brings the bar. The bar stays away in live battles,
 * in Japanese, and while a script, a replay or one of the port's own menus has the pad.
 */

#include "battle_bar_parts.h"

#include "../../game/include/battle_access.h"
#include "../../game/include/battle_bar_art.h"
#include "../../game/include/ship_access.h"
#include "../language/language.h"
#include "platform.h"

#include <dolphin/pad.h>

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MODULE "skies::battlebar"

int skies_live_battle_enabled(void); /* live_battle.c */

/* The tiles in reading order, by their place on the wheel: Attack, Magic, S-Move, Items, Guard,
 * Focus, Run. */
const int skies_bar_tile_command[BAR_TILES] = {BATTLE_COMMAND_ATTACK, BATTLE_COMMAND_MAGIC, BATTLE_COMMAND_SMOVE,
                                               BATTLE_COMMAND_ITEM,   BATTLE_COMMAND_GUARD, BATTLE_COMMAND_FOCUS,
                                               BATTLE_COMMAND_RUN};

static int enabled;
static int by_pointer = 1;  /* the mouse or a finger was used last, not a controller */
static int showing;         /* the bar stands in for the wheel */
static int swallow;         /* the press that brought the wheel back: not the wheel's own yet */
float skies_bar_x = -1000.0f, skies_bar_y = -1000.0f;
static float mouse_moved;   /* how far, while the wheel is up */
BattleBar skies_bar;
static const BarBattle *battle; /* the kind of battle the bar is up in */

#define TAPS 8
#define ROW_HIGH (skies_bar.touch ? 40.0f : 30.0f) /* a thumb's, or a pointer's */
#define FINGER_ROWS 5
static BarTap taps[TAPS];
static int tap_count;
static float wheel_turned; /* rows, down the list */
static float drag_first, drag_x, drag_y;
static int dragging, dragged;
static int finger_down, mouse_down, carrying;
static int answer; /* clicked with no menu up */
static int clicks_left, click_wait; /* of the script's */
static int quiet; /* a battle played on the bar by touch: the pad on the screen stays away between turns */
static int ours; /* the last read would have given it a battle's menus, had they been up */

BarGoal skies_bar_goal = {-1, -1, -1, -1, -1, 0};
int skies_bar_back_asked;
static BattleMenuView foot; /* the menus of a battle on foot, as this read found them */
static int weapon_asked;
static int stale; /* the game's target cursor is up for an order that has been given up */

/* The press in hand. */
static struct {
    unsigned int mark; /* the menus as it went down */
    int waiting, age, misses;
    unsigned short button;
    int stick;
} press;
enum { PLACE_AUTO, PLACE_BOTTOM, PLACE_SIDES };
static int place; /* where the commands go on foot */

#define PRESS_HELD 3   /* reads it is held at most */
#define PRESS_LIMIT 12 /* and waited for */
#define PRESS_MISSES 6

/* --- the option ---------------------------------------------------------------------- */

void skies_bar_start_again(void) {
    skies_bar_goal = (BarGoal){-1, -1, -1, -1, -1, 0};
    skies_bar_back_asked = weapon_asked = 0;
    stale = 1;
    skies_bar.stage = BAR_TOP;
    skies_bar.rows = skies_bar.first = 0;
    skies_bar.row_on = skies_bar.row_hot = skies_bar.tile_on = -1;
    skies_bar.gun_on = skies_bar.round_from = -1;
    press.waiting = press.misses = 0;
}

void skies_battle_bar_enable(int on) {
    enabled = on;
    showing = ours = quiet = 0;
    skies_bar_start_again();
    if (on) {
        skies_log(SKIES_LOG_INFO, MODULE, "battles have a bar for the mouse and touch");
    }
}

/*
 * skies_battle_bar_place_set (port; --battle-bar-place).
 * Game: none.
 * In: auto, bottom or sides.
 * Out: 0, with nothing changed, for any other name.
 * Side effects: where a battle on foot has the commands from its next pad read on.
 */
int skies_battle_bar_place_set(const char *name) {
    static const char *const names[] = {"auto", "bottom", "sides"};
    int i;
    for (i = 0; i < 3; i++) {
        if (strcmp(name, names[i]) == 0) {
            place = i;
            return 1;
        }
    }
    return 0;
}

int skies_battle_bar(void) { return enabled; }
int skies_battle_bar_active(void) { return showing; }
/* Whether the touch controls' pad stays undrawn: over the bar, and while the turn then plays. */
int skies_battle_bar_hides_pad(void) { return showing || quiet; }
/* A finger while the turn plays. Out: 1 when all it does is to bring that pad back. */
int skies_bar_wake_pad(void) {
    const int was = quiet && !showing;
    quiet = showing && quiet;
    return was;
}
/* Whether the wheel stays undrawn: also in the frame the menus open in, before the read that finds them. */
int skies_battle_bar_hides_wheel(void) { return showing || ours; }
const BattleBar *skies_battle_bar_shown(void) { return showing ? &skies_bar : NULL; }

/* --- the hand, from the window's events (battle_bar_events.c) ------------------------------- */

static void tap(BarTap one) {
    if (tap_count < TAPS) {
        taps[tap_count++] = one;
    }
}

int skies_bar_inside(const BarRect *r, float x, float y) {
    return x >= r->x && x < r->x + r->w && y >= r->y && y < r->y + r->h;
}

/* The pointer is in use. Out: whether the bar was up already: what brings it back only does that. */
static int take_over(int touch) {
    by_pointer = 1;
    skies_bar.touch = touch;
    return showing;
}

void skies_bar_mouse_moved(float x, float y, float far) {
    skies_bar_x = x;
    skies_bar_y = y;
    if (by_pointer) {
        skies_bar.touch = 0;
    } else if ((mouse_moved += far) > 24.0f) {
        take_over(0); /* moved, not nudged */
    }
}

void skies_bar_mouse_pressed(float x, float y, int right) {
    skies_bar_x = x;
    skies_bar_y = y;
    if (take_over(0)) {
        if (!right) {
            drag_x = x;
            drag_y = y;
            mouse_down = 1;
        }
        tap((BarTap){right ? TAP_BACK : TAP_POINT, x, y, 0, 0});
    } else if (!right) {
        answer = 1;
    }
}

/* Let go away from where it went down: what was picked up there is put down here. */
void skies_bar_mouse_released(float x, float y) {
    if (mouse_down && showing && fabsf(x - drag_x) + fabsf(y - drag_y) > 16.0f) {
        tap((BarTap){TAP_DROP, x, y, 0, 0});
    }
    mouse_down = 0;
}

void skies_bar_wheel(float rows) {
    if (showing) {
        wheel_turned += rows;
    }
}

int skies_bar_finger_down(float x, float y) {
    if (!take_over(1)) {
        return 0;
    }
    skies_bar_x = drag_x = x;
    skies_bar_y = drag_y = y;
    drag_first = (float)skies_bar.first;
    dragging = skies_bar.stage == BAR_LISTED && skies_bar_inside(&skies_bar.list, x, y);
    dragged = carrying = 0;
    finger_down = 1;
    return 1;
}

/* A finger moves the list by dragging it, and carries a command that needs a place to it; any other
 * that strays from where it landed is no tap. */
void skies_bar_finger_moved(float x, float y) {
    if (!finger_down) {
        return;
    }
    skies_bar_x = x;
    skies_bar_y = y;
    if (fabsf(y - drag_y) > 10.0f || fabsf(x - drag_x) > 14.0f) {
        const int carried = !dragged && !dragging && showing ? battle->carries(drag_x, drag_y) : 0;
        if (carried) {
            carrying = 1;
        }
        if (carried == 1) {
            tap((BarTap){TAP_POINT, drag_x, drag_y, 1, 0});
        }
        dragged = 1;
    }
    if (dragging && dragged) {
        wheel_turned = drag_first + (drag_y - y) / ROW_HIGH - (float)skies_bar.first;
    }
}

void skies_bar_finger_up(int lifted) {
    if (finger_down && showing && !dragged && lifted) {
        tap((BarTap){TAP_POINT, drag_x, drag_y, 1, 0});
    } else if (finger_down && showing && carrying && lifted) {
        tap((BarTap){TAP_DROP, skies_bar_x, skies_bar_y, 1, 0});
    }
    finger_down = dragging = carrying = 0;
    skies_bar_x = skies_bar_y = -1000.0f; /* a finger that has left points at nothing */
}

void skies_bar_number(int number) { tap((BarTap){TAP_NUMBER, 0.0f, 0.0f, 0, number}); }
void skies_bar_back(void) { tap((BarTap){TAP_BACK, 0.0f, 0.0f, 0, 0}); }

void skies_bar_controller(void) {
    if (showing) {
        swallow = 1;
        skies_bar_start_again();
    }
    by_pointer = quiet = 0;
    mouse_moved = 0.0f;
}

/* --- the camera ------------------------------------------------------------------------ */

#define BAR_TOP_EDGE 394.0f /* the bar's upper edge */
#define SIDE_FOOT 470.0f    /* with the commands at the sides: the columns' lower edge */
#define SIDE_IN 14.0f       /* ... how far in from the picture's side they stand */
#define SIDE_PARTY 124.0f   /* ... and how wide they are: the party's boxes, two tiles, the list */
#define SIDE_TILE 58.0f
#define SIDE_LIST 222.0f
#define SIDE_STEP 68.0f     /* from one box to the next below it */
#define FIELD_TOP 96.0f     /* the Spirit gauge's lower one */
#define CAMERA_RISE 0.44f   /* how far it looks down, a turn's radians */
#define CAMERA_SIDE 0.42f   /* and how far round from behind the party, so nobody hides the enemies */
#define CAMERA_NEAR 40.0f
#define CAMERA_FAR 175.0f

static struct {
    int set;
    float eye[3], look[3];
    float at[BAR_SLOTS][3]; /* everyone, as it was framed: x, z, height */
    int there[BAR_SLOTS];
    float left, right, foot; /* where it had them stand */
} view;

static float safe_left, safe_right;

/* Where the commands go and what that leaves the fighters: at the sides of a picture wide enough, by itself
 * for a finger on one as wide as a phone's (18:9 and up). */
static void place_bar(void) {
    const float half = 320.0f * fminf(fmaxf(skies_widescreen_factor(), 1.0f), 1.75f);

    skies_bar.left = 320.0f - half;
    skies_bar.right = 320.0f + half;
    skies_bar.sides = place == PLACE_SIDES ? half > 420.0f : place == PLACE_AUTO && skies_bar.touch && half > 470.0f;
    skies_bar.top = skies_bar.sides ? 480.0f : BAR_TOP_EDGE;
    skies_bar.field_left = skies_bar.left;
    skies_bar.field_right = skies_bar.right;
    if (skies_bar.sides) {
        skies_bar_safe_sides(&safe_left, &safe_right);
        skies_bar.field_left += safe_left + SIDE_IN + SIDE_PARTY + 6.0f;
        skies_bar.field_right -= safe_right + SIDE_IN + SIDE_TILE * 2.0f + 6.0f + 6.0f;
    }
}

/* A point's place in the picture, as slopes from its middle: to the right and up. 0 behind the eye. */
static int seen_at(const float eye[3], const float look[3], float x, float y, float z, float *right, float *up) {
    const float fx = look[0] - eye[0], fy = look[1] - eye[1], fz = look[2] - eye[2];
    const float flat = sqrtf(fx * fx + fz * fz), length = sqrtf(flat * flat + fy * fy);
    float along, depth;
    x -= eye[0];
    y -= eye[1];
    z -= eye[2];
    if (flat < 0.001f) {
        return 0;
    }
    along = (x * fx + z * fz) / flat;
    depth = (along * flat + y * fy) / length;
    if (depth < 1.0f) {
        return 0;
    }
    *right = (z * fx - x * fz) / flat / depth;
    *up = (y * flat - along * fy) / length / depth;
    return 1;
}

/* How much of the fighters is behind one another, an enemy counting twice: 0 when all are in the clear. */
static float hidden(void) {
    float right[BAR_SLOTS], foot[BAR_SLOTS], head[BAR_SLOTS], away[BAR_SLOTS], sum = 0.0f;
    int i, k;

    for (i = 0; i < BAR_SLOTS; i++) {
        const float *at = view.at[i];
        away[i] = !view.there[i] || !seen_at(view.eye, view.look, at[0], at[2], at[1], &right[i], &head[i]) ||
                          !seen_at(view.eye, view.look, at[0], 0.0f, at[1], &right[i], &foot[i])
                      ? 0.0f
                      : hypotf(at[0] - view.eye[0], at[1] - view.eye[2]);
    }
    for (i = 0; i < BAR_SLOTS; i++) {
        for (k = 0; k < BAR_SLOTS; k++) {
            if (away[i] > 0.0f && away[k] > 0.0f && away[k] < away[i]) { /* k stands nearer the eye */
                const float wide = 4.0f / away[i] + 4.0f / away[k];
                const float across = 1.0f - fabsf(right[i] - right[k]) / wide;
                const float high = (fminf(head[i], head[k]) - fmaxf(foot[i], foot[k])) / (head[i] - foot[i]);
                if (across > 0.0f && high > 0.0f) {
                    sum += across * high * (i < BATTLE_PARTY_SLOTS ? 1.0f : 2.0f);
                }
            }
        }
    }
    return sum;
}

/* Stands the camera `turn` round from behind the party, as near as has everyone in the picture above
 * the bar, or between the columns, from head to foot. 0 with a side of the battle empty. */
static int frame_from(float turn) {
    float party[2] = {0.0f, 0.0f}, enemies[2] = {0.0f, 0.0f}, low[2] = {1e6f, 1e6f}, high[2] = {-1e6f, -1e6f};
    float across, up, yaw, near_side, far_side, top, foot, distance;
    int ours = 0, theirs = 0, i, k;

    for (i = 0; i < BAR_SLOTS; i++) {
        float *sum = i < BATTLE_PARTY_SLOTS ? party : enemies;
        if (!view.there[i]) {
            continue;
        }
        for (k = 0; k < 2; k++) {
            sum[k] += view.at[i][k];
            low[k] = fminf(low[k], view.at[i][k]);
            high[k] = fmaxf(high[k], view.at[i][k]);
        }
        *(i < BATTLE_PARTY_SLOTS ? &ours : &theirs) += 1;
    }
    if (ours == 0 || theirs == 0) {
        return 0;
    }
    yaw = atan2f(enemies[0] / (float)theirs - party[0] / (float)ours,
                 enemies[1] / (float)theirs - party[1] / (float)ours) + turn;
    battle_picture_slopes(&across, &up);
    if (skies_bar.sides) {
        near_side = across * (skies_bar.field_left + 6.0f - 320.0f) / 320.0f;
        far_side = across * (skies_bar.field_right - 6.0f - 320.0f) / 320.0f;
    } else {
        far_side = across * skies_widescreen_factor() * 0.92f;
        near_side = -far_side;
    }
    top = up * (240.0f - FIELD_TOP) / 240.0f;
    foot = up * (240.0f - (skies_bar.top - 8.0f)) / 240.0f;

    for (distance = CAMERA_NEAR;; distance += 3.0f) {
        float pitch = CAMERA_RISE, shift = 0.0f;
        float least[2], most[2];
        int pass;
        for (pass = 0; pass < 4; pass++) {
            const float middle[2] = {(low[0] + high[0]) * 0.5f, (low[1] + high[1]) * 0.5f};
            view.eye[0] = middle[0] - sinf(yaw) * cosf(CAMERA_RISE) * distance - cosf(yaw) * shift;
            view.eye[1] = sinf(CAMERA_RISE) * distance;
            view.eye[2] = middle[1] - cosf(yaw) * cosf(CAMERA_RISE) * distance + sinf(yaw) * shift;
            view.look[0] = view.eye[0] + sinf(yaw) * cosf(pitch) * distance;
            view.look[1] = view.eye[1] - sinf(pitch) * distance;
            view.look[2] = view.eye[2] + cosf(yaw) * cosf(pitch) * distance;
            least[0] = least[1] = 1e6f;
            most[0] = most[1] = -1e6f;
            for (i = 0; i < BAR_SLOTS * 2; i++) {
                const float *at = view.at[i / 2];
                float r, u;
                if (!view.there[i / 2]) {
                    continue;
                }
                if (!seen_at(view.eye, view.look, at[0], i & 1 ? at[2] : 0.0f, at[1], &r, &u)) {
                    most[0] = 1e6f; /* behind it: further back */
                    continue;
                }
                least[0] = fminf(least[0], r - 5.0f / distance);
                most[0] = fmaxf(most[0], r + 5.0f / distance);
                least[1] = fminf(least[1], u);
                if (skies_bar.sides && !(i & 1) && /* the boots reach nearer the camera than the middle, with no bar over them */
                    seen_at(view.eye, view.look, at[0] - sinf(yaw) * 6.0f, 0.0f, at[1] - cosf(yaw) * 6.0f, &r, &u)) {
                    least[1] = fminf(least[1], u);
                }
                most[1] = fmaxf(most[1], u);
            }
            if (most[0] > 1e5f) {
                break;
            }
            if (pass < 3) {
                pitch -= atanf((least[1] + most[1]) * 0.5f) - atanf((top + foot) * 0.5f);
                shift += (least[0] + most[0] - near_side - far_side) * 0.5f * distance;
            }
        }
        if ((most[0] <= far_side && least[0] >= near_side && most[1] <= top && least[1] >= foot) || distance >= CAMERA_FAR) {
            return 1;
        }
    }
}

/* Behind the party and to one side; from the other, or further round, when someone standing close to
 * an enemy would hide it (the opening's second round: Vyse in front of the soldier he has struck). */
static void frame_field(void) {
    static const float turns[] = {CAMERA_SIDE, -CAMERA_SIDE, 0.75f, -0.75f, 1.05f, -1.05f};
    float least = 1e6f, best = CAMERA_SIDE;
    size_t i;

    for (i = 0; i < sizeof(turns) / sizeof(turns[0]) && least > 0.05f; i++) {
        float covered;
        if (!frame_from(turns[i])) {
            view.set = 0;
            return;
        }
        covered = hidden();
        if (covered < least - 0.05f) {
            least = covered;
            best = turns[i];
        }
    }
    view.set = frame_from(best);
}

/* Frames the field when the bar comes up, and again when someone has moved or gone or it has another shape. */
static void watch_field(void) {
    int i, changed = !view.set || view.left != skies_bar.field_left || view.right != skies_bar.field_right ||
                     view.foot != skies_bar.top;
    for (i = 0; i < BAR_SLOTS; i++) {
        float x = 0.0f, z = 0.0f;
        const int there = battle_slot_present(i) && battle_slot_position(i, &x, &z);
        if (there != view.there[i] || (there && fabsf(x - view.at[i][0]) + fabsf(z - view.at[i][1]) > 1.0f)) {
            changed = 1;
            view.there[i] = there;
            view.at[i][0] = x;
            view.at[i][1] = z;
        }
        if (changed && there) {
            view.at[i][2] = fminf(fmaxf(battle_slot_height(i), 6.0f), 45.0f);
        }
    }
    if (changed) {
        view.left = skies_bar.field_left;
        view.right = skies_bar.field_right;
        view.foot = skies_bar.top;
        frame_field();
    }
}

/*
 * skies_battle_bar_camera (port; --battle-bar, called by battle_camera_apply_view_with_shake as the
 * battle camera is put into the view).
 * Game: none.
 * In: the eye and look-at the battle's camera chose.
 * Out: 1 when it replaced them with one that has the whole field above the bar; 0, leaving them
 *   alone, while the bar isn't up.
 * Side effects: none. The game's own cameras run on underneath, so what waits for them, and the
 *   random chain they draw from, are as ever.
 */
int skies_battle_bar_camera(float *eye, float *look) {
    if (!showing || !view.set) {
        return 0;
    }
    memcpy(eye, view.eye, sizeof(view.eye));
    memcpy(look, view.look, sizeof(view.look));
    return 1;
}

/* --- what is on the bar ------------------------------------------------------------------ */

#define TILE_HIGH 62.0f
#define LIST_WIDE 236.0f

/* The party down the left side and the commands down the right, by the thumbs; a list has the commands' place. */
static void lay_sides(void) {
    const float right = skies_bar.right - safe_right - SIDE_IN, left = right - SIDE_TILE * 2.0f - 6.0f;
    const float top = SIDE_FOOT - SIDE_STEP * 3.0f - TILE_HIGH;
    float y = SIDE_FOOT - TILE_HIGH;
    int i;

    for (i = BAR_PARTY - 1; i >= 0; i--) {
        skies_bar.party[i] = (BarRect){skies_bar.left + safe_left + SIDE_IN, y, SIDE_PARTY, TILE_HIGH};
        y -= skies_bar.party_there[i] ? SIDE_STEP : 0.0f;
    }
    skies_bar.tile[0] = (BarRect){left, top, right - left, TILE_HIGH};
    for (i = 1; i < BAR_TILES; i++) {
        skies_bar.tile[i] = (BarRect){(i & 1) ? left : right - SIDE_TILE, top + SIDE_STEP * (float)((i + 1) / 2), SIDE_TILE, TILE_HIGH};
    }
    skies_bar.weapon_box = (BarRect){left, top - 48.0f, right - left, 42.0f};
    skies_bar.back_box = (BarRect){left, top - (skies_bar.weapon ? 96.0f : 48.0f), 90.0f, 42.0f};
    skies_bar.list = (BarRect){0.0f, 0.0f, 0.0f, 0.0f};
    if (skies_bar.stage == BAR_LISTED) {
        skies_bar_lay_list(right - SIDE_LIST, SIDE_FOOT, SIDE_LIST, skies_bar_rows_shown(BAR_ROWS, FINGER_ROWS));
        skies_bar.back_box.x = skies_bar.list.x;
        skies_bar.back_box.y = skies_bar.list.y - 48.0f;
    }
}

static void lay_out(void) {
    const float width = skies_bar.right - skies_bar.left;
    const float tile = fminf(fmaxf((width - 640.0f) * 0.035f + 44.0f, 44.0f), 54.0f);
    const float tiles = tile * BAR_TILES + BAR_GAP * (BAR_TILES - 1);
    const float top = BAR_TOP_EDGE + 12.0f;
    const float party = fminf((width - tiles - 26.0f - 3.0f * BAR_GAP) / BAR_PARTY, 132.0f);
    int i;

    if (skies_bar.sides) {
        lay_sides();
        return;
    }
    for (i = 0; i < BAR_TILES; i++) {
        skies_bar.tile[i] = (BarRect){skies_bar.right - 8.0f - tiles + (tile + BAR_GAP) * (float)i, top, tile, TILE_HIGH};
    }
    for (i = 0; i < BAR_PARTY; i++) {
        skies_bar.party[i] = (BarRect){skies_bar.left + 8.0f + (party + BAR_GAP) * (float)i, top, party, TILE_HIGH};
    }
    skies_bar.back_box = (BarRect){skies_bar.left + 8.0f, BAR_TOP_EDGE - 50.0f, 74.0f, 44.0f};
    skies_bar.weapon_box = (BarRect){skies_bar.right - 8.0f - 90.0f, BAR_TOP_EDGE - 50.0f, 90.0f, 44.0f};
    skies_bar.list = (BarRect){0.0f, 0.0f, 0.0f, 0.0f};
    if (skies_bar.stage == BAR_LISTED) {
        /* at the right edge: over its tile it stood before the enemy, who is near the middle */
        skies_bar_lay_list(skies_bar.right, BAR_TOP_EDGE - 6.0f, LIST_WIDE, skies_bar_rows_shown(BAR_ROWS, FINGER_ROWS));
    }
}

/* The open list's panel and rows, its lower edge at `foot`, with room for `most` rows. */
void skies_bar_lay_list(float x, float foot, float wide, int most) {
    const int shown = skies_bar.rows < most ? skies_bar.rows : most;
    const float high = ROW_HIGH * (float)(shown > 0 ? shown : 1) + 50.0f;
    int i;
    x = fminf(x, skies_bar.right - 8.0f - wide);
    skies_bar.shown = most;
    skies_bar.list = (BarRect){x, foot - high, wide, high};
    for (i = 0; i < BAR_ROWS; i++) {
        skies_bar.row[i] = (BarRect){x + 6.0f, skies_bar.list.y + 6.0f + ROW_HIGH * (float)i, wide - 12.0f, ROW_HIGH};
    }
}

void skies_bar_clear_rows(void) { skies_bar.rows = 0; }

void skies_bar_add_row(int id, int active, int element, int number, const char *name) {
    if (skies_bar.rows < BAR_LIST) {
        BarRow *row = &skies_bar.entry[skies_bar.rows++];
        row->id = id;
        row->active = active;
        row->element = element;
        row->number = number;
        skies_game_text_utf8(name != NULL ? name : "", row->name, sizeof(row->name));
    }
}

/* The open list, whole: the game's own shows a page or a colour of it at a time. */
static void fill_list(const BattleMenuView *menu) {
    const int who = battle_party_character(skies_bar.member);
    BattleMoveAbout about;
    int id, element, i;

    skies_bar.rows = 0;
    switch (skies_bar_goal.kind) {
    case BATTLE_COMMAND_MAGIC:
        for (element = 0; element < 6; element++) {
            for (id = 0; id < 0x24; id++) {
                if (battle_move_element(id) == element && battle_move_known(who, id)) {
                    battle_move_about(id, &about);
                    skies_bar_add_row(id, battle_move_payable(skies_bar.member, id) == 1, element, about.spirit, battle_move_name(id));
                }
            }
        }
        break;
    case BATTLE_COMMAND_SMOVE:
        for (id = 0x24; id < 0x3C; id++) {
            if (battle_move_known(who, id)) {
                battle_move_about(id, &about);
                skies_bar_add_row(id, battle_move_payable(skies_bar.member, id) == 1, -1, about.spirit, battle_move_name(id));
            }
        }
        break;
    case BATTLE_COMMAND_ITEM: {
        int ids[BAR_LIST];
        const int count = battle_item_ids(ids, BAR_LIST);
        for (i = 0; i < count; i++) {
            skies_bar_add_row(ids[i], 1, -1, battle_item_count(ids[i]), battle_move_name(ids[i]));
        }
        break;
    }
    case BATTLE_COMMAND_SPECIAL: /* two rows of their own, once their menu is open */
        for (i = 0; menu->menu == BATTLE_MENU_SPECIAL && i < menu->count && i < 8; i++) {
            skies_bar_add_row(menu->ids[i], menu->active[i], -1, -1, battle_menu_row_name(i));
        }
        break;
    default:
        break;
    }
}

static void list_help(void) {
    const int row = skies_bar.row_hot >= 0 ? skies_bar.row_hot : skies_bar.row_on;
    const char *help = NULL;
    if (row >= 0 && row < skies_bar.rows) {
        help = skies_bar_goal.kind == BATTLE_COMMAND_SPECIAL ? battle_menu_row_help(row) : battle_move_help(skies_bar.entry[row].id);
    }
    skies_bar.help[0] = '\0';
    if (help != NULL) {
        skies_game_text_utf8(help, skies_bar.help, sizeof(skies_bar.help));
    }
}

/* Who a spell, S-move or item is aimed at: an enemy, one of the party, or nobody in particular. */
enum { AIM_NOBODY, AIM_ENEMY, AIM_PARTY };
static int aim_of(int kind, int id) {
    BattleMoveAbout about;
    if (kind == BATTLE_COMMAND_ATTACK) {
        return AIM_ENEMY;
    }
    if (kind == BATTLE_COMMAND_SPECIAL || !battle_move_about(id, &about)) {
        return AIM_NOBODY;
    }
    if (about.target == 3 || (about.target >= 0x20 && about.target < 0x40)) {
        return AIM_ENEMY;
    }
    return about.target == 1 || (about.target >= 0x60 && about.target <= 0xC7) ? AIM_PARTY : AIM_NOBODY;
}

/* Who can be picked now, and where they stand in the picture. */
static void find_targets(const BattleMenuView *menu) {
    const int cursor = menu->menu == BATTLE_MENU_ENEMY || menu->menu == BATTLE_MENU_PARTY;
    const int aim = skies_bar.stage == BAR_AIMING ? aim_of(skies_bar_goal.kind, skies_bar_goal.id) : skies_bar.stage == BAR_TOP ? AIM_ENEMY : AIM_NOBODY;
    float across, up;
    int i, k;

    battle_picture_slopes(&across, &up);
    for (i = 0; i < BAR_SLOTS; i++) {
        float right, foot, head;
        skies_bar.target[i] = aim != AIM_NOBODY && !skies_bar_goal.settled && (i >= BATTLE_PARTY_SLOTS) == (aim == AIM_ENEMY) &&
                        (i < BATTLE_PARTY_SLOTS ? battle_party_character(i) >= 0 : battle_slot_present(i));
        if (skies_bar.target[i] && skies_bar.stage == BAR_AIMING && cursor && menu->ready) {
            /* the game's own list has the last word (the fallen, for a Risan) */
            for (k = 0; k < menu->count && k < 8 && menu->ids[k] != i; k++) {
            }
            skies_bar.target[i] = k < menu->count && k < 8;
        }
        skies_bar.target_there[i] = view.set && view.there[i] &&
                              seen_at(view.eye, view.look, view.at[i][0], 0.0f, view.at[i][1], &right, &foot) &&
                              seen_at(view.eye, view.look, view.at[i][0], view.at[i][2], view.at[i][1], &right, &head);
        if (skies_bar.target_there[i]) {
            skies_bar.target_x[i] = 320.0f + 320.0f * right / across;
            skies_bar.target_foot[i] = 240.0f - 240.0f * foot / up;
            skies_bar.target_top[i] = 240.0f - 240.0f * head / up;
            skies_bar.target_r[i] = fminf(fmaxf((skies_bar.target_foot[i] - skies_bar.target_top[i]) * 0.5f, 14.0f), 60.0f);
        }
    }
}

/* The fighter at a place in the picture: the nearest that can be picked, a finger reaching further. */
static int target_at(float x, float y) {
    float best = skies_bar.touch ? 26.0f : 12.0f;
    int i, found = -1;
    for (i = 0; i < BAR_PARTY; i++) {
        if (skies_bar.target[i] && skies_bar.party_there[i] && skies_bar_inside(&skies_bar.party[i], x, y)) {
            return i;
        }
    }
    if (y >= skies_bar.top || (skies_bar.sides && (x < skies_bar.field_left || x > skies_bar.field_right))) {
        return -1;
    }
    for (i = 0; i < BAR_SLOTS; i++) {
        float dx, dy, away;
        if (!skies_bar.target[i] || !skies_bar.target_there[i]) {
            continue;
        }
        dx = fmaxf(fabsf(x - skies_bar.target_x[i]) - skies_bar.target_r[i] * 0.7f, 0.0f);
        dy = y < skies_bar.target_top[i] ? skies_bar.target_top[i] - y : y > skies_bar.target_foot[i] ? y - skies_bar.target_foot[i] : 0.0f;
        away = sqrtf(dx * dx + dy * dy) + fabsf(x - skies_bar.target_x[i]) * 0.01f; /* on two at once: the nearer middle */
        if (away < best) {
            best = away;
            found = i;
        }
    }
    return found;
}

int skies_bar_row_at(float x, float y) {
    int i;
    for (i = 0; skies_bar.stage == BAR_LISTED && i < skies_bar.shown; i++) {
        if (skies_bar.first + i < skies_bar.rows && skies_bar_inside(&skies_bar.row[i], x, y)) {
            return skies_bar.first + i;
        }
    }
    return -1;
}

int skies_bar_tile_at(float x, float y) {
    int i;
    if (skies_bar.sides && skies_bar.stage == BAR_LISTED) {
        return -1; /* the list is there */
    }
    for (i = 0; i < BAR_TILES; i++) {
        if (skies_bar.tile_there[i] && skies_bar_inside(&skies_bar.tile[i], x, y)) {
            return i;
        }
    }
    return -1;
}

void skies_bar_point_rows(void) {
    skies_bar.row_hot = !skies_bar.touch || (finger_down && !dragged) ? skies_bar_row_at(skies_bar_x, skies_bar_y) : -1;
}

/* What the pointer is over. A finger points at nothing: what it touches, it picks. */
static void point(void) {
    const int on_list = skies_bar.stage == BAR_LISTED && skies_bar_inside(&skies_bar.list, skies_bar_x, skies_bar_y);
    const int free = !skies_bar.touch && !on_list;
    skies_bar_point_rows();
    skies_bar.tile_hot = free ? skies_bar_tile_at(skies_bar_x, skies_bar_y) : -1;
    skies_bar.back_hot = free && skies_bar.back && skies_bar_inside(&skies_bar.back_box, skies_bar_x, skies_bar_y);
    skies_bar.weapon_hot = free && skies_bar.weapon && skies_bar_inside(&skies_bar.weapon_box, skies_bar_x, skies_bar_y);
    skies_bar.target_hot = free && !skies_bar.back_hot && !skies_bar.weapon_hot ? target_at(skies_bar_x, skies_bar_y) : -1;
}

/* --- what a click does -------------------------------------------------------------------- */

static void buzz(void) { battle_menu_sound(3); }

static void go_back(void) {
    if (skies_bar.stage == BAR_AIMING && skies_bar_goal.kind != BATTLE_COMMAND_ATTACK) {
        skies_bar_goal.id = -1;
        skies_bar.stage = BAR_LISTED;
        stale = 1;
    } else if (skies_bar.stage != BAR_TOP) {
        skies_bar_start_again();
    } else if (skies_bar.back) {
        skies_bar_back_asked = 1;
    }
}

static void pick_tile(int tile) {
    const int command = skies_bar_tile_command[tile];
    const int again = skies_bar.stage != BAR_TOP && skies_bar.tile_on == tile;
    if (!skies_bar.tile_ready[tile]) {
        buzz();
        return;
    }
    skies_bar_start_again();
    if (again) {
        return; /* the open tile shuts itself */
    }
    skies_bar.tile_on = tile;
    skies_bar_goal.kind = command == BATTLE_COMMAND_RUN && skies_bar.special ? BATTLE_COMMAND_SPECIAL : command;
    switch (skies_bar_goal.kind) {
    case BATTLE_COMMAND_ATTACK:
        skies_bar.stage = BAR_AIMING;
        break;
    case BATTLE_COMMAND_MAGIC:
    case BATTLE_COMMAND_SMOVE:
    case BATTLE_COMMAND_ITEM:
    case BATTLE_COMMAND_SPECIAL:
        skies_bar.stage = BAR_LISTED;
        break;
    default: /* Guard, Focus, Run */
        skies_bar_goal.settled = 1;
        break;
    }
}

/* A row: with somebody to aim at, on to that; else a click gives the order, and a finger's first
 * tap only shows what the row does. */
static void pick_row(int row, int touch) {
    if (!skies_bar.entry[row].active) {
        skies_bar.row_on = row;
        buzz();
        return;
    }
    if (aim_of(skies_bar_goal.kind, skies_bar.entry[row].id) != AIM_NOBODY) {
        skies_bar.stage = BAR_AIMING;
    } else if (touch && skies_bar.row_on != row) {
        skies_bar.row_on = row;
        return;
    } else {
        skies_bar_goal.settled = 1;
    }
    skies_bar.row_on = row;
    skies_bar_goal.id = skies_bar.entry[row].id;
}

static void pick_target(int slot) {
    if (skies_bar_goal.kind < 0) {
        skies_bar_goal.kind = BATTLE_COMMAND_ATTACK; /* an enemy clicked with nothing else chosen */
    }
    skies_bar_goal.target = slot;
    skies_bar_goal.settled = 1;
}

static void foot_take_tap(const BarTap *t) {
    int i;
    if (skies_bar_goal.settled || skies_bar_back_asked) {
        return; /* the last order is still on its way */
    }
    if (t->kind == TAP_BACK) {
        go_back();
        return;
    }
    if (t->kind == TAP_DROP) { /* a command, a spell or an item dragged onto somebody */
        i = skies_bar.stage == BAR_AIMING ? target_at(t->x, t->y) : -1;
        if (i >= 0) {
            pick_target(i);
        }
        return;
    }
    if (t->kind == TAP_NUMBER) {
        if (skies_bar.stage == BAR_TOP && t->number < BAR_TILES) {
            pick_tile(t->number);
        } else if (skies_bar.stage == BAR_LISTED && t->number < skies_bar.shown && skies_bar.first + t->number < skies_bar.rows) {
            pick_row(skies_bar.first + t->number, 0);
        } else if (skies_bar.stage == BAR_AIMING) {
            int left = t->number;
            for (i = 0; i < BAR_SLOTS; i++) {
                if (skies_bar.target[i] && left-- == 0) {
                    pick_target(i);
                    break;
                }
            }
        }
        return;
    }
    if (skies_bar.stage == BAR_LISTED && skies_bar_inside(&skies_bar.list, t->x, t->y)) {
        i = skies_bar_row_at(t->x, t->y);
        if (i >= 0) {
            pick_row(i, t->touch);
        }
    } else if (skies_bar.back && skies_bar_inside(&skies_bar.back_box, t->x, t->y)) {
        go_back();
    } else if (skies_bar.weapon && skies_bar_inside(&skies_bar.weapon_box, t->x, t->y)) {
        weapon_asked = 1;
    } else if ((i = skies_bar_tile_at(t->x, t->y)) >= 0) {
        pick_tile(i);
    } else if ((i = target_at(t->x, t->y)) >= 0) {
        pick_target(i);
    } else if (skies_bar.stage == BAR_LISTED && t->y < skies_bar.top) {
        go_back(); /* a click beside the list shuts it */
    }
}

/* The Attack tile, onto an enemy. */
static int foot_carries(float x, float y) {
    const int tile = skies_bar_tile_at(x, y);
    return tile >= 0 && skies_bar_tile_command[tile] == BATTLE_COMMAND_ATTACK;
}

/* --- to the game's own menus ---------------------------------------------------------------- */

static int entry_of(const BattleMenuView *menu, int id) {
    int i;
    for (i = 0; i < menu->count && i < 8; i++) {
        if (menu->ids[i] == id) {
            return i;
        }
    }
    return -1;
}

int skies_bar_lost(const char *why) {
    skies_log(SKIES_LOG_WARNING, MODULE, "command %d, %d for slot %d: %s", skies_bar_goal.kind, skies_bar_goal.id, skies_bar_goal.target, why);
    skies_bar_start_again();
    buzz();
    return 0;
}

/* The press that takes the game's menus a step nearer to the goal, and no further than it is known:
 * 0 when they are there. */
static int foot_next_press(int *stick) {
    const BattleMenuView *menu = &foot;
    static int pages;
    int kind, at, slice;

    switch (menu->menu) {
    case BATTLE_MENU_RING:
        pages = 0;
        if (skies_bar_back_asked) {
            return skies_battle_buttons() ? PAD_BUTTON_LEFT : PAD_BUTTON_B;
        }
        if (weapon_asked && skies_bar_goal.kind < 0) {
            weapon_asked = 0;
            return skies_battle_buttons() ? PAD_BUTTON_RIGHT : PAD_BUTTON_Y;
        }
        if (skies_bar_goal.kind < 0) {
            return 0;
        }
        slice = skies_bar_goal.kind == BATTLE_COMMAND_SPECIAL ? BATTLE_COMMAND_RUN : skies_bar_goal.kind;
        if ((menu->available & (1 << slice)) == 0) {
            return skies_bar_lost("not on the wheel");
        }
        if (menu->cursor == slice) {
            return PAD_BUTTON_A;
        }
        *stick = menu->cursor < slice ? STICK_LEFT : STICK_RIGHT; /* left is towards Run, right towards Focus */
        return 0;
    case BATTLE_MENU_MAGIC:
        kind = BATTLE_COMMAND_MAGIC;
        break;
    case BATTLE_MENU_SMOVE:
        kind = BATTLE_COMMAND_SMOVE;
        break;
    case BATTLE_MENU_SPECIAL:
        kind = BATTLE_COMMAND_SPECIAL;
        break;
    case BATTLE_MENU_ITEMS:
        kind = BATTLE_COMMAND_ITEM;
        break;
    case BATTLE_MENU_ENEMY:
    case BATTLE_MENU_PARTY:
        if (stale || skies_bar_goal.kind != battle_command_kind(menu->member) || (skies_bar_goal.kind != BATTLE_COMMAND_ATTACK && skies_bar_goal.id < 0)) {
            return PAD_BUTTON_B;
        }
        slice = skies_bar_goal.target >= 0 ? skies_bar_goal.target : skies_bar.target_hot; /* the cursor goes along with the pointer */
        at = slice >= 0 ? entry_of(menu, slice) : -1;
        if (at < 0) {
            if (skies_bar_goal.settled && skies_bar_goal.target >= 0) {
                return skies_bar_lost("not among the targets");
            }
            return skies_bar_goal.settled ? PAD_BUTTON_A : 0;
        }
        if (at != menu->cursor) {
            const int down = (at - menu->cursor + menu->count) % menu->count;
            return down * 2 <= menu->count ? PAD_BUTTON_DOWN : PAD_BUTTON_UP;
        }
        return skies_bar_goal.settled ? PAD_BUTTON_A : 0;
    default:
        return PAD_BUTTON_B; /* the weapon's colours: the bar has its own */
    }
    if (skies_bar_goal.kind != kind) {
        return PAD_BUTTON_B;
    }
    if (skies_bar_goal.id < 0) {
        return 0; /* the list is open; nothing is picked yet */
    }
    if (kind == BATTLE_COMMAND_MAGIC && menu->category != battle_move_element(skies_bar_goal.id)) {
        return PAD_BUTTON_RIGHT;
    }
    if (kind == BATTLE_COMMAND_ITEM) {
        if (menu->category != 9) {
            return (menu->available & 1) == 0 ? skies_bar_lost("no items") : menu->state == 3 ? PAD_BUTTON_B : PAD_BUTTON_RIGHT;
        }
        if (menu->state == 2) {
            return PAD_BUTTON_A;
        }
        if (entry_of(menu, skies_bar_goal.id) < 0) {
            return menu->pages > 1 && ++pages < 24 ? PAD_BUTTON_RIGHT : skies_bar_lost("not listed");
        }
    }
    at = entry_of(menu, skies_bar_goal.id);
    if (at < 0) {
        return skies_bar_lost("not listed");
    }
    if (at == menu->cursor && !menu->active[at]) {
        return skies_bar_lost("can't be used");
    }
    return at > menu->cursor ? PAD_BUTTON_DOWN : at < menu->cursor ? PAD_BUTTON_UP : PAD_BUTTON_A;
}

/* What a press changes: any of it moving is the menus' answer. */
unsigned int skies_bar_mark(const int *parts, int count) {
    unsigned int hash = 2166136261u;
    int i;
    for (i = 0; i < count; i++) {
        hash = (hash ^ (unsigned int)parts[i]) * 16777619u;
    }
    return hash;
}

static unsigned int foot_mark(void) {
    const int parts[] = {foot.menu, foot.state,    foot.member, foot.cursor,
                         foot.category, foot.page, battle_phase_step(), battle_weapon_colour(foot.member)};
    return skies_bar_mark(parts, (int)(sizeof(parts) / sizeof(parts[0])));
}

/* This read's press: one at a time, let go once the menus have answered it. */
static void walk(PADStatus *pad) {
    const unsigned int now = battle->mark();
    int stick = STICK_NONE, button;

    if (press.waiting) {
        press.age++;
        if (now != press.mark) {
            press.waiting = press.misses = 0;
            return; /* a read with nothing held, so the next press is a new one */
        }
        if (press.age >= PRESS_LIMIT) {
            press.waiting = 0;
            if (++press.misses >= PRESS_MISSES) {
                press.misses = 0;
                skies_bar_lost("the menu takes no press");
            }
            return;
        }
        if (press.age >= PRESS_HELD) {
            return;
        }
    } else {
        if (!battle->rest()) {
            return;
        }
        button = battle->next_press(&stick);
        if (button == 0 && stick == STICK_NONE) {
            return;
        }
        press.waiting = 1;
        press.age = 0;
        press.mark = now;
        press.button = (unsigned short)button;
        press.stick = stick;
    }
    pad->button = press.button;
    pad->stickX = press.stick == STICK_LEFT ? -127 : press.stick == STICK_RIGHT ? 127 : 0;
    pad->stickY = press.stick == STICK_DOWN ? -127 : press.stick == STICK_UP ? 127 : 0;
}

/* --- what the game draws of it --------------------------------------------------------------- */

static BattleBarArt pictures[96];
static int picture_count;
int skies_bar_own_icons = 1;

void skies_bar_art(int kind, int id, BarRect at, float bright) {
    if (skies_bar_own_icons && (kind == BAR_ART_ICON || kind == BAR_ART_GEAR)) {
        return;
    }
    if (picture_count < (int)(sizeof(pictures) / sizeof(pictures[0]))) {
        pictures[picture_count++] = (BattleBarArt){kind, id, at.x, at.y, at.w, at.h, bright, 0};
    }
}

void skies_bar_held_art(int kind, int id) {
    const int before = picture_count;
    skies_bar_art(kind, id, skies_bar.held, 0.8f);
    if (picture_count > before) {
        pictures[before].held = 1;
    }
}

static void foot_gather(void) {
    int i, k;

    for (i = 0; i < BAR_PARTY; i++) {
        const BarRect box = skies_bar.party[i];
        const int ailments = battle_slot_ailments(i);
        float x = box.x + 28.0f;
        if (!skies_bar.party_there[i]) {
            continue;
        }
        skies_bar_art(BAR_ART_PORTRAIT, battle_party_character(i), (BarRect){box.x + 4.0f, box.y + 4.0f, 21.0f, 21.0f},
            battle_slot_present(i) ? 1.0f : 0.4f);
        for (k = 0; k < 11 && x + 12.0f <= box.x + box.w; k++) {
            if (ailments & (1 << k)) {
                skies_bar_art(BAR_ART_AILMENT, k, (BarRect){x, box.y + 17.0f, 11.0f, 11.0f}, 1.0f);
                x += 12.0f;
            }
        }
    }
    for (i = 0; i < BAR_TILES && !(skies_bar.sides && skies_bar.stage == BAR_LISTED); i++) {
        const BarRect box = skies_bar.tile[i];
        skies_bar_art(BAR_ART_GEAR, skies_bar_tile_command[i], (BarRect){box.x, box.y + 4.0f, box.w, 40.0f},
            skies_bar.tile_ready[i] ? 1.0f : 0.35f);
    }
    if (skies_bar.held.w > 0.0f && skies_bar.tile_on >= 0) {
        skies_bar_held_art(BAR_ART_GEAR, skies_bar_tile_command[skies_bar.tile_on]);
    }
}

int skies_battle_bar_art(int index, BattleBarArt *out) {
    if (!showing || index < 0 || index >= picture_count) {
        return 0;
    }
    *out = pictures[index];
    return 1;
}

/* --- each read of the pad ---------------------------------------------------------------------- */

static void script(void);

/* The bar can be up: it is on, the mouse or a finger was used last, and the pad is the player's. */
static int wanted(int free) {
    static int scripted = -1;

    if (scripted < 0) {
        const char *steps = getenv("SKIES_BATTLE_BAR");
        scripted = steps != NULL && *steps != '\0'; /* takes over from the --press or replay that got to the battle */
    }
    return enabled && ((by_pointer && free) || scripted) && !skies_live_battle_enabled() && !skies_language_japanese();
}

/* How many rows a list has room for: fewer by touch, which has them taller. */
int skies_bar_rows_shown(int most, int by_finger) { return skies_bar.touch ? by_finger : most; }

/* The wheel or a drag has turned the list. */
void skies_bar_scroll(void) {
    const int last = skies_bar.rows > skies_bar.shown ? skies_bar.rows - skies_bar.shown : 0;
    const int rows = (int)wheel_turned;
    if (wheel_turned != 0.0f) {
        skies_bar.first = skies_bar.first + rows < 0 ? 0 : skies_bar.first + rows > last ? last : skies_bar.first + rows;
        wheel_turned = dragging || skies_bar.stage != BAR_LISTED ? 0.0f : wheel_turned - (float)rows;
    }
}

static void foot_refresh(void) {
    const BattleMenuView *menu = &foot;
    const int stones = battle_colours_owned();
    int i;

    if (menu->member != skies_bar.member) {
        skies_bar.member = menu->member;
        skies_bar_start_again();
    }
    if (menu->menu != BATTLE_MENU_ENEMY && menu->menu != BATTLE_MENU_PARTY) {
        stale = 0;
    }
    skies_bar.ship = skies_bar.message = 0;
    skies_bar.shown = skies_bar_rows_shown(BAR_ROWS, FINGER_ROWS);
    if (menu->menu == BATTLE_MENU_RING && menu->available != 0) {
        for (i = 0; i < BAR_TILES; i++) {
            skies_bar.tile_there[i] = 1;
            skies_bar.tile_ready[i] = (menu->available & (1 << skies_bar_tile_command[i])) != 0;
        }
        i = 0;
        if (battle_item_ids(&i, 1) == 0) { /* the wheel offers an empty list */
            skies_bar.tile_ready[3] = 0;
        }
        skies_bar.special = battle_special_ready();
    }
    for (i = 0; i < BAR_PARTY; i++) {
        skies_bar.party_there[i] = battle_party_character(i) >= 0 && battle_slot_mp(i) >= 0;
    }
    skies_bar.back = skies_bar.stage != BAR_TOP;
    for (i = 0; i < skies_bar.member; i++) {
        skies_bar.back |= battle_slot_able(i);
    }
    skies_bar.back &= !skies_bar_goal.settled;
    skies_bar.weapon = skies_bar.stage == BAR_TOP && !skies_bar_goal.settled && (stones & (stones - 1)) != 0;
    skies_bar.colour = battle_weapon_colour(skies_bar.member);
    if (skies_bar.stage == BAR_LISTED && (skies_bar_goal.kind == BATTLE_COMMAND_SPECIAL || menu->menu != BATTLE_MENU_ENEMY)) {
        fill_list(menu); /* a cost already taken for an aimed spell comes back first */
    }
    skies_bar_scroll();
    place_bar();
    watch_field();
    lay_out();
    find_targets(menu);
    point();
    list_help();
}

/* The wheel, a list or a target cursor is up in a battle on foot. */
static int foot_up(void) {
    return battle_running() && battle_phase() == BATTLE_PHASE_CHOOSE && battle_menu_view(&foot) &&
           foot.menu != BATTLE_MENU_NONE && foot.member >= 0 && foot.member < BATTLE_PARTY_SLOTS;
}

static int foot_rest(void) { return foot.ready; }

static const BarBattle foot_bar = {foot_up,         foot_rest, foot_refresh, foot_take_tap, foot_carries,
                                   foot_next_press, foot_mark, foot_gather};

static const BarBattle *battle_now(void) {
    return foot_up() ? &foot_bar : skies_ship_bar.up() ? &skies_ship_bar : NULL;
}

/* A command being dragged to its place has its picture along: on the pointer, or over the finger, which
 * would hide it. Only where letting go would put it down (TAP_DROP). */
static void carry(void) {
    const int moved = mouse_down && fabsf(skies_bar_x - drag_x) + fabsf(skies_bar_y - drag_y) > 16.0f;
    const int placing = skies_bar.stage == BAR_AIMING || skies_bar.stage == BAR_ROUND || (skies_bar.stage == BAR_LAST && carrying);

    skies_bar.held = (BarRect){0.0f, 0.0f, 0.0f, 0.0f};
    if ((carrying || moved) && placing && !skies_bar_goal.settled && !skies_bar.message) {
        skies_bar.held = (BarRect){skies_bar_x - 18.0f, skies_bar_y - (skies_bar.touch ? 52.0f : 18.0f), 36.0f, 36.0f};
    }
}

/*
 * skies_battle_bar_pad (port; --battle-bar, called by PADRead before a recording keeps the read).
 * Game: none.
 * In: pad, controller 1 as read; free, 0 while a script, a replay or a menu of the port's has it.
 * Out: none.
 * Side effects: while the bar is up, works out what the clicks since the last read mean, and puts
 *   the press that brings the game's menus nearer to it in the pad in place of what is held. The
 *   press that brought the console's layout back is kept from the menus until it is let go.
 * Confirmed: tests/host/battle_bar_tests.c.
 */
void skies_battle_bar_pad(struct PADStatus *pad, int free) {
    const BarBattle *now;
    int i;

    if (!enabled) {
        return;
    }
    if (swallow) {
        if (pad->button == 0 && abs(pad->stickX) < 40 && abs(pad->stickY) < 40) {
            swallow = 0;
        }
        pad->button = 0;
        pad->stickX = pad->stickY = 0;
    }
    ours = wanted(free);
    now = ours ? battle_now() : NULL;
    if (now == NULL || now != battle) {
        if (showing) {
            skies_bar_start_again();
            finger_down = mouse_down = carrying = 0;
        }
        showing = 0;
        view.set = 0;
        skies_bar.member = -1;
        tap_count = 0;
        wheel_turned = 0.0f;
        battle = now;
        if (now == NULL) {
            quiet = quiet && (battle_running() || ship_battle_running());
            if (clicks_left > 0 && ++click_wait % 40 == 0) {
                clicks_left--;
                answer = 1;
            }
            /* A message, or the results after the battle: a click there is A. */
            if (ours && answer && (battle_mode_on() || ship_battle_running())) {
                pad->button |= PAD_BUTTON_A;
                pad->err = PAD_ERR_NONE;
            }
            answer = 0;
            return;
        }
    }
    showing = 1;
    answer = 0; /* it brought the bar back */
    quiet = skies_bar.touch;
    battle->refresh();
    script();
    if (battle->rest() || skies_bar.stage != BAR_TOP) {
        for (i = 0; i < tap_count; i++) {
            battle->take_tap(&taps[i]);
            battle->refresh();
        }
        tap_count = 0;
    }
    pad->button = 0;
    pad->stickX = pad->stickY = pad->substickX = pad->substickY = 0;
    pad->triggerLeft = pad->triggerRight = pad->analogA = pad->analogB = 0;
    pad->err = PAD_ERR_NONE;
    walk(pad);
    picture_count = 0;
    carry();
    battle->gather();
}

/* For tests with nobody at the mouse: SKIES_BATTLE_BAR="tile:1;row:0;slot:4;wait:30;back;turn:3", a
 * step each time the menus are at rest, tapped where the thing is on the screen. "touch" makes the
 * taps a finger's from there on; "point:<slot>", "over:<tile>" and "above:<round>" leave the pointer
 * there. "click:9" clicks as often from there on while no menu is up, the results screens too, a click
 * every 40 reads. A ship battle's are "gun:2;round:0", or "gun:2;hold:1;drop:0" for a drag held over
 * another round on its way. */
static void script(void) {
    static const char *next;
    static int begun, wait, touch;
    char word[16] = "";
    int number = 0, used = 0;
    const BarRect *at = NULL;

    if (!begun) {
        begun = 1;
        next = getenv("SKIES_BATTLE_BAR");
    }
    if (next == NULL || *next == '\0' || !battle->rest() || press.waiting || tap_count != 0 || skies_bar_goal.settled || skies_bar_back_asked) {
        return;
    }
    if (wait > 0) {
        wait--;
        return;
    }
    if (sscanf(next, "%15[a-z]%n", word, &used) < 1) {
        next = NULL;
        return;
    }
    next += used;
    if (*next == ':') {
        number = (int)strtol(next + 1, (char **)&next, 10);
    }
    next += *next == ';';
    skies_log(SKIES_LOG_INFO, MODULE, "script: %s %d (slot %d, stage %d)", word, number, skies_bar.member, skies_bar.stage);
    wait = 6;
    if (strcmp(word, "wait") == 0) {
        wait = number;
    } else if (strcmp(word, "touch") == 0) {
        skies_bar.touch = touch = 1;
    } else if (strcmp(word, "click") == 0) {
        clicks_left = number;
    } else if (strcmp(word, "back") == 0) {
        tap((BarTap){TAP_BACK, 0.0f, 0.0f, 0, 0});
    } else if (strcmp(word, "key") == 0) {
        tap((BarTap){TAP_NUMBER, 0.0f, 0.0f, 0, number});
    } else if (strcmp(word, "turn") == 0) {
        wheel_turned = (float)number;
    } else if ((strcmp(word, "slot") == 0 || strcmp(word, "point") == 0) && number >= 0 && number < BAR_SLOTS) {
        skies_bar_x = skies_bar.target_x[number];
        skies_bar_y = (skies_bar.target_top[number] + skies_bar.target_foot[number]) * 0.5f;
        if (word[0] == 's') {
            tap((BarTap){TAP_POINT, skies_bar_x, skies_bar_y, touch, 0});
        }
    } else if ((strcmp(word, "tile") == 0 || strcmp(word, "over") == 0) && number >= 0 && number < BAR_TILES) {
        at = &skies_bar.tile[number];
    } else if (strcmp(word, "row") == 0 && number >= 0 && number < skies_bar.shown) {
        at = &skies_bar.row[number];
    } else if (strcmp(word, "party") == 0 && number >= 0 && number < BAR_PARTY) {
        at = &skies_bar.party[number];
    } else if (strcmp(word, "weapon") == 0) {
        at = &skies_bar.weapon_box;
    } else if (strcmp(word, "gun") == 0 && number >= 0 && number < BAR_GUNS) {
        at = &skies_bar.gun[number];
    } else if ((strcmp(word, "round") == 0 || strcmp(word, "drop") == 0 || strcmp(word, "above") == 0 ||
                strcmp(word, "hold") == 0) && number >= 0 &&
               number < BAR_ROUNDS) {
        at = &skies_bar.cell[number];
    }
    if (at != NULL) {
        skies_bar_x = at->x + at->w * 0.5f;
        skies_bar_y = at->y + at->h * 0.5f;
        carrying = word[0] == 'h';
        if (word[0] != 'o' && word[0] != 'a' && word[0] != 'h') {
            tap((BarTap){word[0] == 'd' ? TAP_DROP : TAP_POINT, skies_bar_x, skies_bar_y, touch, 0});
        }
    }
}
