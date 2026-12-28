/*
 * scene_pose: where an animated thing is half way between two ticks (Skies Eternal 2.0).
 *
 * A picture between two ticks blends each vertex from its place in one to its place in the
 * other, along a line. A swung arm does not go along a line: half way, the line cuts the corner,
 * and the arm shrinks. The scene knows more than the two ticks' vertices: it holds the draw call,
 * with the motion and the frame number it was posed at, and a motion can be asked for any frame.
 * So the scene draws such an item twice (draw_item, scene.c): once posed half way, which is only
 * kept (aurora_replay_pose), and once as the tick has it, and the pictures go through both.
 *
 * This file says what "half way" is. For each item it keeps the motions and frame numbers, and
 * the places and angles its tree's nodes have of their own (the game turns heads and opens
 * mouths by writing those), and next tick finds the same item by its identity. A frame number
 * that went back went round the motion's end; one that jumped, or another motion, has no half
 * way, and the item blends as before. So does one whose motion carries it along (a climbed rung)
 * in the tick the motion starts over: the game then moves the item's own place by as much, and half
 * way the one would count twice or not at all.
 *
 * A sword is an item of its own, with no motion: the game draws it through a matrix it read from
 * the hand. Nothing in its draw says so, but its place on the hand does, which is the same in
 * both ticks while both move. So the hands are noted as their characters are drawn, and an item
 * that kept its place on one goes where the pose has that hand.
 *
 * Used only with --fps; SKIES_SCENE=poses=0 leaves it out.
 */

#ifdef SKIES_SCENE_RUST

#include "scene_pose.h"
#include "scene_reach.h"

#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include <aurora/gfx.h>

#include "../../game/include/guest.h"
#include "../../game/include/scene_hooks.h"
#include "../../host/platform.h"

enum {
    NODES_MOST = 512,  /* of one tree; the rest keep the tick's own */
    SEARCH_MOST = 4096, /* items kept a tick */
    HANDS_MOST = 128,  /* noted a tick */
    NEAR_MOST = 512    /* items near a hand kept a tick */
};
static const float FURTHEST = 8.0f; /* frames a tick; more is a jump */

/* A node's own transform, as a motion without that channel leaves it. */
typedef struct NodePlace {
    float pos[3];
    int32_t angles[3];
    float scale[3];
} NodePlace;

typedef struct Posed {
    SkiesSceneIdentity id;
    uint32_t kind;
    uint32_t nth; /* of the items of this identity in the tick */
    SkiesPoseMoment moment;
    float step[SKIES_POSE_CLOCKS]; /* how far each clock went in the tick, 0 not known */
    uint32_t nodes, node_count;    /* in the tick's places */
    uint32_t turns;                /* its first in the tick's turns (turns=1) */
    float size;                    /* on the screen, a part of the picture's height; 0 not known */
} Posed;

/* A node things are hung on, as its character was drawn. Matrices are model to view, 3 rows of 4. */
typedef struct Hand {
    const void *node;
    uint32_t carrier; /* the character's item */
    uint32_t nth;     /* of the node's in the tick: a character can be drawn twice */
    float reach;      /* squared: from the character's own place to the hand */
    float now[12], half[12];
    float on_now[12], on_half[12]; /* the same on the character's own place */
    int has_now, has_half;
} Hand;

/* An item that was drawn near a hand. */
typedef struct Near {
    SkiesSceneIdentity id;
    uint32_t kind, nth;
    float matrix[12];
} Near;

/* A node's rotation, x, y, z, w (turns=1). */
typedef struct Turn {
    const void *node;
    float rotation[4];
} Turn;

typedef struct Tick {
    unsigned int number;
    int known;
    Posed *items;
    uint32_t count, room;
    NodePlace *places;
    uint32_t place_count, place_room;
    Hand hands[HANDS_MOST];
    uint32_t hand_count;
    Near near[NEAR_MOST];
    uint32_t near_count;
    Turn *turns;
    uint32_t turn_count, turn_room;
} Tick;

static Tick ticks[2];
static Tick *now_tick = &ticks[0], *last_tick = &ticks[1];
static uint32_t search_from; /* the last tick's item after the one found last: the order hardly changes */

/* The nodes changed for the pose, and what they held. */
static struct {
    NjObject *node;
    NodePlace was;
} moved[NODES_MOST];
static unsigned moved_count;
static int64_t to_size = -1; /* the tick's item skies_pose_size is for, -1 none */

static struct {
    unsigned long long posed, still, fresh, other_motion, jumped, wrapped, travelled, nodes, hands, near, held, small, unseen;
    unsigned long long strayed; /* hands (judge_turn) */
    float strayed_most;         /* radians */
    unsigned int strayed_tick;
} counts;

static void judge_turn(const Hand *hand);

/* turns=1: the rotations of the item's pose, in the order its nodes were walked; how many of them its tick's own draw
 * has come to; and where the item's begin in the last tick's. */
static Turn half_turns[NODES_MOST];
static unsigned half_turn_count, half_turn_at;
static uint32_t turns_were;
static struct {
    unsigned long long judged, off;
    float most;
    unsigned int most_tick;
} turns;

static int room_for(void **block, uint32_t *room, uint32_t need, size_t size) {
    uint32_t wanted = *room != 0 ? *room : 64;
    void *grown;
    if (need <= *room) {
        return 1;
    }
    while (wanted < need) {
        wanted *= 2;
    }
    grown = realloc(*block, wanted * size);
    if (grown == NULL) {
        return 0;
    }
    *block = grown;
    *room = wanted;
    return 1;
}

void skies_pose_tick_begin(unsigned int tick) {
    Tick *const spare = last_tick;
    for (uint32_t i = 0; i < now_tick->hand_count; i++) {
        judge_turn(&now_tick->hands[i]);
    }
    last_tick = now_tick;
    now_tick = spare;
    now_tick->number = tick;
    now_tick->known = 1;
    now_tick->count = now_tick->place_count = now_tick->hand_count = now_tick->near_count = 0;
    now_tick->turn_count = 0;
    half_turn_count = half_turn_at = 0;
    search_from = 0;
}

void skies_pose_forget(void) {
    for (int i = 0; i < 2; i++) {
        ticks[i].known = 0;
        ticks[i].count = ticks[i].hand_count = ticks[i].near_count = ticks[i].turn_count = 0;
    }
}

static NodePlace place_of(const NjObject *node) {
    NodePlace place;
    memcpy(place.pos, node->pos, sizeof(place.pos));
    memcpy(place.angles, node->rot.angles, sizeof(place.angles));
    memcpy(place.scale, node->scale, sizeof(place.scale));
    return place;
}

/* The tree's nodes in the order the engine walks them, at most NODES_MOST. */
static unsigned list_nodes(NjObject *tree, NjObject **out) {
    NjObject *later[NODES_MOST];
    unsigned count = 0, waiting = 0;
    if (tree != NULL) {
        later[waiting++] = tree;
    }
    while (waiting != 0 && count < NODES_MOST) {
        NjObject *node = later[--waiting];
        out[count++] = node;
        if (node->next != 0 && waiting < NODES_MOST) {
            later[waiting++] = (NjObject *)HOST(node->next);
        }
        if (node->child != 0 && waiting < NODES_MOST) {
            later[waiting++] = (NjObject *)HOST(node->child);
        }
    }
    return count;
}

/* The same thing but for the place its draw was called from. battle_model_dispatch_animation draws a solid character
 * with one call and a see-through one with another. */
static int same_but_site(const SkiesSceneIdentity *a, const SkiesSceneIdentity *b) {
    return a->task != 0 && a->model != 0 && a->task == b->task && a->callback == b->callback && a->model == b->model &&
           a->site >> 48 == b->site >> 48; /* the part of the task that drew it (skies_scene_take_model) */
}

static const Posed *find_last(const Posed *now) {
    if (!last_tick->known || last_tick->number + 1 != now_tick->number) {
        return NULL;
    }
    for (uint32_t i = 0; i < last_tick->count; i++) {
        const uint32_t at = (search_from + i) % last_tick->count;
        const Posed *p = &last_tick->items[at];
        if (p->nth == now->nth && p->kind == now->kind && memcmp(&p->id, &now->id, sizeof(p->id)) == 0) {
            search_from = at + 1;
            return p;
        }
    }
    /* It may have turned see-through, or solid again, when there is only one like it in each tick. */
    const Posed *like = NULL;
    for (uint32_t i = 0; i < now_tick->count; i++) {
        if (now_tick->items[i].kind == now->kind && same_but_site(&now_tick->items[i].id, &now->id)) {
            return NULL;
        }
    }
    for (uint32_t i = 0; i < last_tick->count; i++) {
        const Posed *p = &last_tick->items[i];
        if (p->kind == now->kind && same_but_site(&p->id, &now->id)) {
            if (like != NULL) {
                return NULL;
            }
            like = p;
        }
    }
    return like;
}

/* Half way from `was` to `now` on one clock: 0 when it jumped. *step is how far it went. */
static int half_clock(float was, float now, float length, float last_step, float *half, float *step) {
    const float straight = now - was;
    *step = straight;
    *half = was + straight * 0.5f;
    if (length <= 0.0f || straight == 0.0f) { /* a weight, or a clock that stands */
        return 1;
    }
    if (fabsf(straight) <= FURTHEST && (last_step == 0.0f ? straight > 0.0f : straight * last_step > 0.0f)) {
        return 1;
    }
    if (last_step == 0.0f || straight * last_step > 0.0f) {
        return 0;
    }
    /* Round the end. A motion's last key leads back to its first over one frame more
     * (motion_find_keys_32bit), so it repeats after `length` frames, or after one less when the
     * game skips that one: whichever the last step says. */
    float best = 0.0f, best_round = 0.0f;
    for (int i = 0; i < 2; i++) {
        const float round = length - (float)i;
        const float went = straight + (last_step > 0.0f ? round : -round);
        if (i == 0 || fabsf(went - last_step) < fabsf(best - last_step)) {
            best = went;
            best_round = round;
        }
    }
    if (fabsf(best - last_step) > 0.75f * fabsf(last_step) + 0.01f) {
        return 0;
    }
    *step = best;
    *half = was + best * 0.5f;
    if (*half >= best_round) {
        *half -= best_round;
    } else if (*half < 0.0f) {
        *half += best_round;
    }
    counts.wrapped++;
    return 1;
}

/* An angle half way, the short way round; one that turned a quarter or more was set, not turned. */
static int32_t half_angle(int32_t was, int32_t now) {
    const int32_t turned = (int16_t)(uint16_t)((uint32_t)now - (uint32_t)was);
    return turned > -0x4000 && turned < 0x4000 ? now - turned / 2 : now;
}

static void move_nodes(NjObject *const *nodes, unsigned count, const NodePlace *was) {
    for (unsigned i = 0; i < count; i++) {
        NjObject *node = nodes[i];
        const NodePlace now = place_of(node);
        NodePlace half = now;
        if (memcmp(&now, &was[i], sizeof(now)) == 0) {
            continue;
        }
        for (int k = 0; k < 3; k++) {
            half.pos[k] = 0.5f * (was[i].pos[k] + now.pos[k]);
            half.scale[k] = 0.5f * (was[i].scale[k] + now.scale[k]);
            if ((node->flags & 0x400) == 0) { /* not a quaternion */
                half.angles[k] = half_angle(was[i].angles[k], now.angles[k]);
            }
        }
        moved[moved_count].node = node;
        moved[moved_count++].was = now;
        memcpy(node->pos, half.pos, sizeof(half.pos));
        memcpy(node->rot.angles, half.angles, sizeof(half.angles));
        memcpy(node->scale, half.scale, sizeof(half.scale));
        counts.nodes++;
    }
}

int skies_pose_half(const SkiesSceneItemDesc *desc, NjObject *tree, const SkiesPoseMoment *now, float small,
                    SkiesPoseMoment *half) {
    NjObject *nodes[NODES_MOST];
    Posed posed;
    const Posed *last;
    int moving = 0;
    moved_count = 0;
    half_turn_count = half_turn_at = 0;
    to_size = -1;
    if (now_tick->count >= SEARCH_MOST ||
        !room_for((void **)&now_tick->items, &now_tick->room, now_tick->count + 1, sizeof(Posed))) {
        return 0;
    }
    memset(&posed, 0, sizeof(posed));
    posed.id = desc->id;
    posed.kind = desc->kind;
    posed.moment = *now;
    for (uint32_t i = 0; i < now_tick->count; i++) {
        const Posed *p = &now_tick->items[i];
        posed.nth += p->kind == posed.kind && memcmp(&p->id, &posed.id, sizeof(p->id)) == 0;
    }
    posed.turns = now_tick->turn_count;
    posed.node_count = list_nodes(tree, nodes);
    posed.nodes = now_tick->place_count;
    if (room_for((void **)&now_tick->places, &now_tick->place_room, now_tick->place_count + posed.node_count,
                 sizeof(NodePlace))) {
        for (unsigned i = 0; i < posed.node_count; i++) {
            now_tick->places[now_tick->place_count++] = place_of(nodes[i]);
        }
    } else {
        posed.node_count = 0;
    }

    last = find_last(&posed);
    *half = *now;
    if (last == NULL) {
        counts.fresh++;
    } else if (last->moment.clocks != now->clocks ||
               memcmp(last->moment.motion, now->motion, sizeof(now->motion)) != 0) {
        counts.other_motion++;
        last = NULL;
    } else {
        for (int i = 0; i < now->clocks; i++) {
            if (!half_clock(last->moment.clock[i].at, now->clock[i].at, now->clock[i].length, last->step[i],
                            &half->clock[i].at, &posed.step[i])) {
                /* A first step back may be a jump, so it has no half way, but it is kept: a second one
                 * the same way is a motion played backwards (battle_cut_character_task). */
                if (last->step[i] != 0.0f || fabsf(posed.step[i]) > FURTHEST) {
                    posed.step[i] = 0.0f;
                }
                moving = -1;
            } else if (i < 2 && now->motion[i] != NULL && posed.step[i] != now->clock[i].at - last->moment.clock[i].at &&
                       skies_scene_motion_travels(now->motion[i])) {
                counts.travelled++;
                moving = -1;
            } else if (moving >= 0 && posed.step[i] != 0.0f) {
                moving = 1;
            }
            if (posed.step[i] == 0.0f && last->moment.clock[i].at == now->clock[i].at) {
                posed.step[i] = last->step[i]; /* standing a tick is no change of pace */
            }
        }
        counts.jumped += moving < 0;
        counts.still += moving == 0;
    }
    if (last != NULL && moving > 0 && last->size > 0.0f && last->size < small) {
        counts.small += last->size > SKIES_POSE_UNSEEN;
        counts.unseen += last->size <= SKIES_POSE_UNSEEN;
        moving = 0;
    }
    half->step = 0.0f;
    for (int i = 0; i < now->clocks; i++) {
        const float step = fabsf(posed.step[i]);
        if (now->clock[i].length > 0.0f && step > 0.0f && (half->step == 0.0f || step < half->step)) {
            half->step = step;
        }
    }
    if (last != NULL && moving > 0) {
        turns_were = last->turns;
        counts.posed++;
        if (last->node_count == posed.node_count) {
            move_nodes(nodes, posed.node_count, last_tick->places + last->nodes);
        }
    }
    to_size = now_tick->count;
    now_tick->items[now_tick->count++] = posed;
    return last != NULL && moving > 0;
}

void skies_pose_size(float size) {
    if (to_size >= 0 && to_size < now_tick->count) {
        now_tick->items[to_size].size = size;
    }
    to_size = -1;
}

void skies_pose_done(void) {
    while (moved_count != 0) {
        const NodePlace *was = &moved[--moved_count].was;
        NjObject *node = moved[moved_count].node;
        memcpy(node->pos, was->pos, sizeof(was->pos));
        memcpy(node->rot.angles, was->angles, sizeof(was->angles));
        memcpy(node->scale, was->scale, sizeof(was->scale));
    }
}

/* ---- things that hang on a hand ---- */

static void multiply(const float *a, const float *b, float *out) {
    for (int r = 0; r < 3; r++) {
        for (int c = 0; c < 4; c++) {
            out[r * 4 + c] = a[r * 4] * b[c] + a[r * 4 + 1] * b[4 + c] + a[r * 4 + 2] * b[8 + c] +
                             (c == 3 ? a[r * 4 + 3] : 0.0f);
        }
    }
}

/* What takes `from` to `to`: to = from * place. 0 when `from` is flat. */
static int place_on(const float *from, const float *to, float *place) {
    const double a = from[0], b = from[1], c = from[2], d = from[4], e = from[5], f = from[6], g = from[8], h = from[9],
                 i = from[10];
    const double inverse[9] = {e * i - f * h, c * h - b * i, b * f - c * e, f * g - d * i, a * i - c * g,
                               c * d - a * f, d * h - e * g, b * g - a * h, a * e - b * d};
    const double size = a * inverse[0] + b * inverse[3] + c * inverse[6];
    if (fabs(size) < 1e-12) {
        return 0;
    }
    for (int col = 0; col < 4; col++) {
        double to_col[3];
        for (int r = 0; r < 3; r++) {
            to_col[r] = (double)to[r * 4 + col] - (col == 3 ? (double)from[r * 4 + 3] : 0.0);
        }
        for (int r = 0; r < 3; r++) {
            place[r * 4 + col] = (float)((inverse[r * 3] * to_col[0] + inverse[r * 3 + 1] * to_col[1] +
                                          inverse[r * 3 + 2] * to_col[2]) / size);
        }
    }
    return 1;
}

static float apart(const float *a, const float *b) { /* squared, between two matrices' places */
    const float x = a[3] - b[3], y = a[7] - b[7], z = a[11] - b[11];
    return x * x + y * y + z * z;
}

/* Whether two places on a hand are one, but for what single precision loses in the two ticks'
 * views: a 500th in turn and size, a 500th of the hand's own reach (squared, in the hand's units) in place. */
static int same_place(const float *a, const float *b, float reach) {
    for (int r = 0; r < 3; r++) {
        float row = 0.0f;
        for (int c = 0; c < 3; c++) {
            row = fmaxf(row, fmaxf(fabsf(a[r * 4 + c]), fabsf(b[r * 4 + c])));
        }
        for (int c = 0; c < 3; c++) {
            if (fabsf(a[r * 4 + c] - b[r * 4 + c]) > 0.002f * row + 1e-5f) {
                return 0;
            }
        }
    }
    return apart(a, b) <= 0.002f * 0.002f * reach;
}

/* The turn between two places, in radians, their sizes left out. */
static float turned(const float *a, const float *b) {
    float sum = 0.0f;
    for (int c = 0; c < 3; c++) {
        float dot = 0.0f, aa = 0.0f, bb = 0.0f;
        for (int r = 0; r < 3; r++) {
            dot += a[r * 4 + c] * b[r * 4 + c];
            aa += a[r * 4 + c] * a[r * 4 + c];
            bb += b[r * 4 + c] * b[r * 4 + c];
        }
        sum += aa > 0.0f && bb > 0.0f ? dot / sqrtf(aa * bb) : 1.0f;
    }
    return acosf(fmaxf(-1.0f, fminf(1.0f, 0.5f * (sum - 1.0f))));
}

/* Counts a hand whose pose is not on its way: turned from this tick's by more than three quarters of what the hand
 * turned in the tick, and a tenth of a radian. Whatever it holds would be seen to swing out for one picture, so the
 * count is 0 in a good run. */
static void judge_turn(const Hand *hand) {
    if (!hand->has_now || !hand->has_half || !last_tick->known || last_tick->number + 1 != now_tick->number) {
        return;
    }
    for (uint32_t i = 0; i < last_tick->hand_count; i++) {
        const Hand *was = &last_tick->hands[i];
        if (was->node == hand->node && was->nth == hand->nth && was->has_now) {
            const float off = turned(hand->on_half, hand->on_now) - 0.75f * turned(was->on_now, hand->on_now) - 0.1f;
            if (off > 0.0f) {
                counts.strayed++;
                if (off > counts.strayed_most) {
                    counts.strayed_most = off;
                    counts.strayed_tick = now_tick->number;
                }
            }
            return;
        }
    }
}

/*
 * skies_pose_hand, skies_pose_held (port; the scene path, poses=1).
 * Game: a battle hangs weapons and effects on nodes of its characters (battle_motion_matrix_push):
 *   it copies the node's matrix as the character is drawn and draws the weapon through it later
 *   in the tick.
 * In: skies_pose_hand: such a node, the character's item and matrix, and the matrix the node is
 *   drawn under, in the pose or in the tick. The last of several passes counts, as in the game.
 *   skies_pose_held: an item about to be drawn and its matrix.
 * Out: skies_pose_held: the character's item when the item has kept its place on such a node
 *   since the last tick, 0 otherwise. `posed`: whether the node has a pose, and then `held` is the
 *   item's matrix on the posed node. Of two nodes it kept its place on, one with a pose, then the
 *   nearer.
 * Side effects: keeps the hands and the items near them for the next tick.
 * Confirmed: s35-sail ticks 15700 to 16300 and ja-battle ticks 8800 to 10449 (2026-12-24):
 *   weapons (battle_attachment_model_task) were held 8,198 times, and never missed for their place;
 *   in 190 more no hand near them had been noted the tick before.
 */
void skies_pose_hand(const void *node, unsigned int carrier, const float *carrier_matrix, const float *matrix, int posed) {
    Hand *hand = NULL;
    uint32_t nth = 0;
    for (uint32_t i = 0; i < now_tick->hand_count; i++) {
        if (now_tick->hands[i].node == node) {
            if (now_tick->hands[i].carrier == carrier) {
                hand = &now_tick->hands[i];
                break;
            }
            nth++;
        }
    }
    if (hand == NULL) {
        if (now_tick->hand_count == HANDS_MOST) {
            return;
        }
        hand = &now_tick->hands[now_tick->hand_count++];
        hand->node = node;
        hand->carrier = carrier;
        hand->nth = nth;
        hand->has_now = hand->has_half = 0;
        counts.hands++;
    }
    if (posed) {
        memcpy(hand->half, matrix, sizeof(hand->half));
        hand->has_half = place_on(carrier_matrix, matrix, hand->on_half);
    } else {
        memcpy(hand->now, matrix, sizeof(hand->now));
        hand->reach = apart(matrix, carrier_matrix);
        hand->has_now = place_on(carrier_matrix, matrix, hand->on_now);
    }
}

unsigned int skies_pose_held(const SkiesSceneItemDesc *desc, unsigned int item, const float *matrix, float *held, int *posed) {
    const Near *last = NULL;
    Near *near;
    const Hand *best = NULL;
    float nearest = 0.0f;
    int is_near = 0;
    *posed = 0;
    for (uint32_t i = 0; i < now_tick->hand_count && !is_near; i++) {
        const Hand *hand = &now_tick->hands[i];
        is_near = hand->has_now && hand->carrier != item && apart(hand->now, matrix) <= hand->reach;
    }
    if (!is_near || now_tick->near_count == NEAR_MOST) {
        return 0;
    }
    near = &now_tick->near[now_tick->near_count];
    memset(near, 0, sizeof(*near));
    near->id = desc->id;
    near->kind = desc->kind;
    memcpy(near->matrix, matrix, sizeof(near->matrix));
    for (uint32_t i = 0; i < now_tick->near_count; i++) {
        const Near *n = &now_tick->near[i];
        near->nth += n->kind == near->kind && memcmp(&n->id, &near->id, sizeof(n->id)) == 0;
    }
    now_tick->near_count++;
    counts.near++;
    if (!last_tick->known || last_tick->number + 1 != now_tick->number) {
        return 0;
    }
    for (uint32_t i = 0; i < last_tick->near_count && last == NULL; i++) {
        const Near *n = &last_tick->near[i];
        if (n->nth == near->nth && n->kind == near->kind && memcmp(&n->id, &near->id, sizeof(n->id)) == 0) {
            last = n;
        }
    }
    if (last == NULL) { /* one like it in each tick, drawn by another call (find_last) */
        int now_like = 0, last_like = 0;
        for (uint32_t i = 0; i < now_tick->near_count; i++) {
            now_like += now_tick->near[i].kind == near->kind && same_but_site(&now_tick->near[i].id, &near->id);
        }
        for (uint32_t i = 0; i < last_tick->near_count; i++) {
            const Near *n = &last_tick->near[i];
            if (n->kind == near->kind && same_but_site(&n->id, &near->id)) {
                last_like++;
                last = n;
            }
        }
        if (now_like != 1 || last_like != 1) {
            return 0;
        }
    }
    for (uint32_t i = 0; i < now_tick->hand_count; i++) {
        const Hand *hand = &now_tick->hands[i];
        float distance, size = 0.0f;
        if (!hand->has_now || hand->carrier == item || (*posed && !hand->has_half)) {
            continue;
        }
        distance = apart(hand->now, matrix);
        if (distance > hand->reach || (best != NULL && *posed == hand->has_half && distance >= nearest)) {
            continue;
        }
        for (int k = 0; k < 12; k++) {
            size += k % 4 != 3 ? hand->now[k] * hand->now[k] / 3.0f : 0.0f; /* the node's scale, squared */
        }
        for (uint32_t j = 0; j < last_tick->hand_count; j++) {
            const Hand *was = &last_tick->hands[j];
            float place[12], place_was[12];
            if (was->node != hand->node || was->nth != hand->nth || !was->has_now) {
                continue;
            }
            if (place_on(hand->now, matrix, place) && place_on(was->now, last->matrix, place_was) &&
                same_place(place, place_was, hand->reach / size)) {
                if (hand->has_half) {
                    multiply(hand->half, place, held);
                }
                *posed = hand->has_half;
                best = hand;
                nearest = distance;
            }
            break;
        }
    }
    if (best == NULL) {
        return 0;
    }
    counts.held += (unsigned)*posed;
    return best->carrier;
}

static float dot4(const float *a, const float *b) {
    return a[0] * b[0] + a[1] * b[1] + a[2] * b[2] + a[3] * b[3];
}

/* The angle between two rotations, given their product (dot4). */
static float angle_of(float dot) {
    return 2.0f * acosf(fminf(1.0f, fabsf(dot)));
}

/* How far a rotation is from the way between two others, in radians: from every turn about the axis that leads from
 * one to the other, whichever way round, and past this tick's by more than three quarters of the turn. */
static float off_the_way(const float *was, const float *half, const float *now) {
    const float turn = angle_of(dot4(was, now));
    const float beyond = angle_of(dot4(half, now)) - 0.75f * turn;
    float across[4], along = dot4(was, now), length, on;
    for (int i = 0; i < 4; i++) {
        across[i] = now[i] - along * was[i];
    }
    length = sqrtf(dot4(across, across));
    if (length < 0.005f) {
        return beyond;
    }
    along = dot4(half, was);
    on = dot4(half, across) / length;
    return fmaxf(beyond, angle_of(sqrtf(along * along + on * on)));
}

/*
 * skies_pose_turned (port; the scene path, SKIES_SCENE=turns=1).
 * Game: motion_resolve_node, as it gives a node's rotation, for an item's pose and then for its own draw.
 * In: the node and its rotation (skies_scene_posing says which of the two).
 * Out: none.
 * Side effects: keeps the tick's rotations; counts and logs a node whose half-way rotation is more than a quarter of
 *   a radian from the way between the ticks (off_the_way). A swing that turns back at a key between them may be.
 * Confirmed: Eternes' ice (moves0145, tick 16569, 2026-12-25): the shards that lay on their sides.
 */
void skies_pose_turned(const void *node, const float *rotation) {
    Turn *turn;
    if (skies_scene_posing) {
        if (half_turn_count < NODES_MOST) {
            turn = &half_turns[half_turn_count++];
            turn->node = node;
            memcpy(turn->rotation, rotation, sizeof(turn->rotation));
        }
        return;
    }
    if (!room_for((void **)&now_tick->turns, &now_tick->turn_room, now_tick->turn_count + 1, sizeof(Turn))) {
        return;
    }
    turn = &now_tick->turns[now_tick->turn_count++];
    turn->node = node;
    memcpy(turn->rotation, rotation, sizeof(turn->rotation));
    if (half_turn_at >= half_turn_count || half_turns[half_turn_at].node != node) {
        return;
    }
    const Turn *const half = &half_turns[half_turn_at++];
    if (!last_tick->known || last_tick->number + 1 != now_tick->number) {
        return;
    }
    const uint32_t at = turns_were + half_turn_at - 1; /* the item walked the same nodes in the same order */
    if (at >= last_tick->turn_count || last_tick->turns[at].node != node) {
        return;
    }
    const float off = off_the_way(last_tick->turns[at].rotation, half->rotation, rotation);
    turns.judged++;
    if (off > 0.25f) {
        turns.off++;
        if (off > turns.most) {
            turns.most = off;
            turns.most_tick = now_tick->number;
        }
        skies_log(SKIES_LOG_INFO, "skies::scene", "turns: tick %u, node %u of %u posed %.2f off its way (it turned %.2f)",
                  now_tick->number, half_turn_at, half_turn_count, off,
                  angle_of(dot4(last_tick->turns[at].rotation, rotation)));
    }
}

void skies_pose_log(void) {
    if (skies_scene_turned != NULL) {
        skies_log(SKIES_LOG_INFO, "skies::scene", "turns: %llu nodes judged, %llu off their way (the most by %.2f, tick %u)",
                  turns.judged, turns.off, turns.most, turns.most_tick);
        memset(&turns, 0, sizeof(turns));
    }
    skies_log(SKIES_LOG_INFO, "skies::scene",
              "poses: %llu items posed half way (%llu went round their motion's end; %llu nodes moved by the game); not: "
              "%llu out of sight, %llu too small to matter, %llu stood still, %llu new, %llu in another motion, %llu jumped (%llu as a motion that carries them started over); the last tick's draws with a pose %u, taken "
              "through one in all pictures so far %u; %llu hands noted, %llu items near one, %llu held by one; %llu "
              "posed off their turn (the most by %.2f, tick %u)",
              counts.posed, counts.wrapped, counts.nodes, counts.unseen, counts.small, counts.still, counts.fresh, counts.other_motion, counts.jumped, counts.travelled,
              aurora_replay_stats()->posedDraws, aurora_replay_stats()->drawsPosed, counts.hands, counts.near,
              counts.held, counts.strayed, counts.strayed_most, counts.strayed_tick);
    memset(&counts, 0, sizeof(counts));
}

#endif /* SKIES_SCENE_RUST */
