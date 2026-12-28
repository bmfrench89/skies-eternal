/*
 * scene_reach: how far an animated thing can go from where it is drawn (Skies Eternal 2.0).
 *
 * The game draws its characters wherever they are, behind the camera too: only models that carry the
 * cull flag are tested, one by one, and by a radius that is often wrong. The scene can leave such an
 * item out (unseen=1, scene.c), but must know before the draw that none of it would show, and where
 * its limbs are is known only by walking the motion, which is a good part of the draw.
 *
 * So this file gives a ball that holds the item in any pose: from the places the motion's keys give
 * each node (the furthest key, whatever the frame), the lengths along each chain of nodes added up as
 * if the limb were stretched out straight, and the vertices of the model at its end. Angles do not
 * matter to it. It is wider than the thing, never narrower, so an item it says is out of sight is.
 *
 * The keys are read once a second (the nodes' own places every time, since the game writes those).
 */

#ifdef SKIES_SCENE_RUST

#include "scene_reach.h"

#include <math.h>
#include <stdint.h>
#include <string.h>

#include "../../game/include/guest.h"

extern void *model_chunk_skip_known_header(void *object);

enum {
    NODES_MOST = 512,  /* of one motion; a tree with more is not told */
    MOTIONS_KEPT = 256,
    KEYS_MOST = 0x4000,
    READ_AGAIN = 30    /* ticks */
};

/* The motion's type bits (motion_setup_active_record). */
enum { HAS_PLACE = 1, HAS_ANGLES = 2 | 0x20 | 0x2000, HAS_SCALE = 4, HAS_OTHER = 8 | 0x40 };

/* A motion's header, past the file's (motion.c). */
typedef struct MotionHeader {
    uint32_t nodes;
    uint32_t frame_count;
    uint16_t type;
    uint16_t interpolation; /* channels a node; 0xC0: splines */
} MotionHeader;

typedef struct VectorKey {
    uint32_t frame;
    float value[3];
} VectorKey;

/* The furthest a motion takes each node; -1 for a channel the node has no keys in. */
typedef struct Kept {
    const MotionHeader *motion;
    MotionHeader header;
    unsigned int tick;
    int nodes;        /* read so far */
    float from, to;   /* the frames the keys answer for: past the last one a reader goes on along the line */
    int known;
    float place[NODES_MOST], scale[NODES_MOST];
} Kept;

/* The most a value between keys can exceed the largest of them: a spline's four weights add up to 1.25 without
 * their signs, half way between two keys (motion_f32_vector_spline_at). */
static const float SPLINE_MOST = 1.25f;

static float length3(const float *v) { return sqrtf(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]); }
static float largest3(const float *v) { return fmaxf(fabsf(v[0]), fmaxf(fabsf(v[1]), fabsf(v[2]))); }

/* The largest value of one channel of one node (`size` of it), -1 when it has no keys. */
static float channel_most(Kept *kept, const uint32_t *record, unsigned int channels, unsigned int channel,
                          float (*size)(const float *)) {
    const VectorKey *keys;
    const uint32_t count = record[channels + channel];
    float most = 0.0f;
    if (record[channel] == 0) {
        return -1.0f;
    }
    keys = (const VectorKey *)HOST(record[channel]);
    if (count == 0 || count > KEYS_MOST) {
        kept->known = 0;
        return -1.0f;
    }
    for (uint32_t i = 0; i < count; i++) {
        most = fmaxf(most, size(keys[i].value));
    }
    if (!(most < 1e9f)) {
        kept->known = 0;
    }
    if (count > 1) {
        kept->from = fmaxf(kept->from, (float)keys[0].frame);
        kept->to = fminf(kept->to, (float)keys[count - 1].frame + 1.0f);
    }
    return (kept->header.interpolation & 0xC0) != 0 ? most * SPLINE_MOST : most;
}

/* What `motion` (from past its file header) does to its first `nodes` nodes; NULL when it can't be told. */
static const Kept *motion_reach(const void *file, int nodes, unsigned int tick) {
    static Kept kept_motions[MOTIONS_KEPT];
    const MotionHeader *motion = (const MotionHeader *)model_chunk_skip_known_header((void *)file);
    Kept *kept;
    if (motion == NULL || nodes > NODES_MOST) {
        return NULL;
    }
    kept = &kept_motions[(unsigned int)(((uintptr_t)motion >> 2) * 2654435761u >> 20) % MOTIONS_KEPT];
    if (kept->motion != motion || memcmp(&kept->header, motion, sizeof(*motion)) != 0 || kept->nodes < nodes ||
        tick - kept->tick >= READ_AGAIN) {
        const unsigned int channels = motion->interpolation & ~0xC0u;
        const unsigned int scale_at = ((motion->type & HAS_PLACE) != 0) + ((motion->type & HAS_ANGLES) != 0);
        const uint32_t *record;
        kept->motion = motion;
        kept->header = *motion;
        kept->tick = tick;
        kept->nodes = nodes;
        kept->from = 0.0f;
        kept->to = INFINITY;
        kept->known = motion->nodes != 0 && channels <= 8 && (motion->type & HAS_OTHER) == 0 &&
                      scale_at + ((motion->type & HAS_SCALE) != 0) <= channels;
        record = kept->known ? (const uint32_t *)HOST(motion->nodes) : NULL;
        for (int i = 0; i < nodes && kept->known; i++, record += channels * 2) {
            kept->place[i] = (motion->type & HAS_PLACE) != 0 ? channel_most(kept, record, channels, 0, length3) : -1.0f;
            kept->scale[i] =
                (motion->type & HAS_SCALE) != 0 ? channel_most(kept, record, channels, scale_at, largest3) : -1.0f;
        }
    }
    return kept->known ? kept : NULL;
}

/*
 * skies_scene_motion_travels (port; the scene path, poses=1).
 * Game: some motions carry the character: climbing a ladder (player_ladder_climb), Vyse goes a rung up inside the
 *   motion, and as it starts over the game moves the place it is drawn at up by the same rung.
 * In: a motion, from its file header.
 * Out: 1 when its first node that moves ends somewhere else than it starts: from its last key to its first, over one
 *   frame, it would go more than four times as far as in a frame of the motion, and far enough to see.
 * Side effects: none.
 * Confirmed: the opening, s35 and ja-battle at 60, 2026-12-25. Of the 32,767 times a motion started over, these are
 *   the climb of a ladder up (8.2 units in 23 frames, 8 back) and down, a motion of s35 that goes 414 units down in 63
 *   frames (tick 8467) and one that ends a unit off (tick 12479). The ordinary loops that come nearest go back 2.9 times
 *   a frame's way, and 0.28 units. In the opening's climb the picture at the rung changes and no other.
 */
int skies_scene_motion_travels(const void *file) {
    const MotionHeader *motion = (const MotionHeader *)model_chunk_skip_known_header((void *)file);
    const VectorKey *keys;
    const uint32_t *record;
    uint32_t count;
    float way = 0.0f, back[3];
    if (motion == NULL || motion->nodes == 0 || (motion->type & HAS_PLACE) == 0) {
        return 0;
    }
    record = (const uint32_t *)HOST(motion->nodes);
    count = record[motion->interpolation & ~0xC0u];
    if (record[0] == 0 || count < 2 || count > KEYS_MOST) {
        return 0;
    }
    keys = (const VectorKey *)HOST(record[0]);
    if (keys[count - 1].frame <= keys[0].frame) {
        return 0;
    }
    for (uint32_t i = 0; i < count; i++) {
        const VectorKey *const to = &keys[(i + 1) % count];
        for (int k = 0; k < 3; k++) {
            back[k] = to->value[k] - keys[i].value[k];
        }
        if (i + 1 < count) {
            way += length3(back);
        }
    }
    /* Two keys at one place may differ in their last bits: by 0.0001 in a motion of s35 (tick 54169). */
    return length3(back) > fmaxf(4.0f * way / (float)(keys[count - 1].frame - keys[0].frame), 0.01f);
}

/* The nodes that take a motion's channels, in the walk's order (motion_walk_tree); more than NODES_MOST when the tree
 * is too large or too deep. */
static int count_nodes(const NjObject *node, int depth) {
    int count = 0;
    for (; node != NULL && count <= NODES_MOST; node = node->next != 0 ? (const NjObject *)HOST(node->next) : NULL) {
        count += (node->flags & 0x40) == 0;
        if (node->child != 0) {
            count += depth < NODES_MOST ? count_nodes((const NjObject *)HOST(node->child), depth + 1) : NODES_MOST + 1;
        }
    }
    return count;
}

/* The furthest any of `node`, its siblings and all below them goes from their parent; `at` counts the nodes that
 * took a channel. -1 when a model can't be read. */
static float nodes_reach(const NjObject *node, const Kept *const motions[2], int *at) {
    float furthest = 0.0f;
    for (; node != NULL; node = node->next != 0 ? (const NjObject *)HOST(node->next) : NULL) {
        const float own_place = length3(node->pos), own_scale = largest3(node->scale);
        float place = 0.0f, scale = 0.0f, reach = 0.0f;
        const int moved = (node->flags & 0x40) == 0;
        for (int i = 0; i < 2; i++) { /* two motions blended lie between the two */
            const Kept *const motion = moved ? motions[i] : NULL;
            if (i == 1 && motions[1] == NULL) {
                break;
            }
            place = fmaxf(place, motion != NULL && motion->place[*at] >= 0.0f ? motion->place[*at] : own_place);
            scale = fmaxf(scale, motion != NULL && motion->scale[*at] >= 0.0f ? motion->scale[*at] : own_scale);
        }
        *at += moved;
        if (node->model != 0) {
            reach = skies_scene_model_reach((const NjChunkModel *)HOST(node->model));
        }
        if (node->child != 0) {
            const float below = nodes_reach((const NjObject *)HOST(node->child), motions, at);
            reach = reach < 0.0f || below < 0.0f ? -1.0f : fmaxf(reach, below);
        }
        if (reach < 0.0f) {
            return -1.0f;
        }
        furthest = fmaxf(furthest, place + scale * reach);
    }
    return furthest;
}

/*
 * skies_scene_tree_reach (port; the scene path, unseen=).
 * Game: motion_walk_tree and motion_walk_tree_linked pose a tree node by node, each under its parent, from the
 *   motion's next record for it (motion_resolve_node).
 * In: the tree, its motions and the frames they are at.
 * Out: the radius of a ball round the tree's origin that holds every vertex; -1 when it can't be told: a motion
 *   asked before its first key or a frame past its last, where a reader goes on along the line; a shape motion, which
 *   moves vertices; two motions blended outside of the two; a channel or a list this does not read.
 * Side effects: none on the game.
 * Confirmed: unseen=check over the 29 replay sessions (2026-12-24): of 2,711,527 items told a ball, no node lay outside it.
 */
float skies_scene_tree_reach(const NjObject *tree, const SkiesPoseMoment *moment, unsigned int tick) {
    const Kept *motions[2] = {NULL, NULL};
    const int linked = moment->clocks > 1;
    const int shape = linked ? 2 : 1; /* where the moment has shape motions (moment_of) */
    int nodes, at = 0;
    if (tree == NULL || moment->motion[shape] != NULL || (linked && moment->motion[3] != NULL)) {
        return -1.0f;
    }
    if (linked) {
        const float weight = moment->clock[moment->clocks - 1].at;
        if (!(weight >= 0.0f && weight <= 1.0f)) {
            return -1.0f;
        }
    }
    nodes = count_nodes(tree, 0);
    if (nodes > NODES_MOST) {
        return -1.0f;
    }
    for (int i = 0; i <= linked; i++) {
        const float frame = moment->clock[i].at;
        motions[i] = moment->motion[i] != NULL ? motion_reach(moment->motion[i], nodes, tick) : NULL;
        if (motions[i] == NULL || !(frame >= motions[i]->from && frame <= motions[i]->to)) {
            return -1.0f;
        }
    }
    /* Both can live in one slot: the second then took the first's place. */
    if (linked && motions[0] == motions[1] && moment->motion[0] != moment->motion[1]) {
        return -1.0f;
    }
    return nodes_reach(tree, motions, &at);
}

#endif
