/*
 * skies_scene.h: the retained scene (Skies Eternal 2.0, the development notes).
 *
 * The scene layer is written in Rust (src/scene, decision 0054). This header is its whole
 * interface: plain C, so the engine's C draw functions record into it and the C drawing
 * code draws from it without either side knowing the other's language.
 *
 * Each tick the engine records one item for each call of an engine draw function that
 * game code made: what drew it (its identity), the view it was drawn under, and the state
 * the draw reads, as tagged byte sections. The scene keeps the tick's items in order, and
 * the tick before's for matching by identity. skies_scene_draw_pending hands the items
 * recorded since the last call back to C, in order, to be drawn. skies_scene_pairs says, when
 * the tick has closed, which item of the tick before each of its items is.
 *
 * All calls come from the game's thread.
 */

#ifndef SKIES_SCENE_H
#define SKIES_SCENE_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define SKIES_SCENE_NO_VIEW 0xFFFFFFFFu
#define SKIES_SCENE_NO_ITEM 0xFFFFFFFFu
#define SKIES_SCENE_KINDS 64u

/* What a section of an item's state holds. The scene stores the bytes as given; the kinds
 * are for the counts (how much of each kind of engine state an item has to carry). */
typedef enum SkiesSceneSectionKind {
    SKIES_SCENE_SECTION_ARGS = 0,     /* the draw function's arguments */
    SKIES_SCENE_SECTION_RECORD = 1,   /* the object record it draws from (an actor's payload) */
    SKIES_SCENE_SECTION_MATRIX = 2,   /* the matrix stack under the draw */
    SKIES_SCENE_SECTION_LIGHTS = 3,   /* the two light banks */
    SKIES_SCENE_SECTION_FOG = 4,      /* fog and the near and far planes */
    SKIES_SCENE_SECTION_MATERIAL = 5, /* texture list, material and blend overrides, LOD */
    SKIES_SCENE_SECTION_CONTEXT = 6,  /* the draw context stack and the render flags */
    SKIES_SCENE_SECTION_OTHER = 7,
    SKIES_SCENE_SECTION_KINDS = 8
} SkiesSceneSectionKind;

/* What drew an item. Two items with the same identity in consecutive ticks are the same
 * thing drawn twice; where one identity draws several items in a tick, they pair by where
 * they are (skies_scene_pairs). */
typedef struct SkiesSceneIdentity {
    uint64_t task;     /* the task drawing: a number no other task has had, 0 outside the task pass */
    uint64_t callback; /* that task's callback */
    uint64_t site;     /* where the engine draw function was called from (a return address) */
    uint64_t model;    /* the record or model drawn (a guest address where it has one) */
} SkiesSceneIdentity;

typedef struct SkiesSceneItemDesc {
    uint32_t kind; /* which engine draw function (the C side's numbering, below SKIES_SCENE_KINDS) */
    uint32_t view; /* skies_scene_view's index of the view it was drawn under, or SKIES_SCENE_NO_VIEW */
    SkiesSceneIdentity id;
    uint64_t owner;  /* the caller's own, given back with the item: the scene never reads it */
    float at[4][3];  /* four points of the item, the same four each tick, in the space of its view (as
                        given when it has none): where it is, which way it is turned, how large it is */
    uint32_t placed; /* 1 when `at` is given */
} SkiesSceneItemDesc;

typedef struct SkiesSceneSection {
    uint32_t kind; /* SkiesSceneSectionKind */
    uint32_t size; /* bytes */
    const void *bytes;
} SkiesSceneSection;

/* An item handed to a draw callback. The section bytes are the scene's copies, aligned to
 * 16 bytes, valid until the callback returns. */
typedef struct SkiesSceneItem {
    uint32_t index; /* the item's place in its tick */
    uint32_t section_count;
    const SkiesSceneItemDesc *desc;
    const SkiesSceneSection *sections;
} SkiesSceneItem;

typedef void (*SkiesSceneDrawFn)(const SkiesSceneItem *item, void *user);

typedef struct SkiesSceneStats {
    uint32_t ticks;             /* ticks closed */
    uint32_t items;             /* items in the last closed tick */
    uint32_t views;             /* views it marked */
    uint32_t flushes;           /* skies_scene_draw_pending calls that drew something in it */
    uint64_t bytes;             /* bytes its items carry: descriptions and sections */
    uint64_t section_bytes[SKIES_SCENE_SECTION_KINDS]; /* of which in each kind of section */
    uint32_t section_max[SKIES_SCENE_SECTION_KINDS];   /* the largest one section of each kind, any tick */
    uint32_t matched;           /* its items whose identity was in the tick before */
    uint32_t new_items;         /* its items whose identity was not */
    uint32_t gone;              /* the tick before's items with no counterpart in it */
    uint32_t section_changed[SKIES_SCENE_SECTION_KINDS]; /* matched items whose section of each kind changed */
    uint32_t refused;           /* records refused (made while drawing, or with no tick open), any tick */
    uint32_t items_max;         /* the most items in one tick */
    uint64_t bytes_max;         /* the most bytes in one tick */
    uint64_t items_total;       /* over all closed ticks */
    uint64_t bytes_total;
    uint64_t matched_total;
    uint64_t new_total;
    uint64_t gone_total;
    uint32_t kind_items[SKIES_SCENE_KINDS]; /* the last closed tick's items by kind */
    uint64_t kind_bytes[SKIES_SCENE_KINDS]; /* and their bytes */
} SkiesSceneStats;

/* Opens a tick: the open tick's items become the tick before's (if it was closed), and
 * the new tick starts empty. `tick` is the frame count, for the log. */
void skies_scene_tick_begin(uint32_t tick);

/* Closes the open tick. `pairs` matches its items with the tick before's by identity (skies_scene_pairs);
 * `counts` counts it (skies_scene_stats, but for how many ticks closed), and matches them for that. */
void skies_scene_tick_end(int pairs, int counts);

/* Whether a tick is open. */
int skies_scene_tick_open(void);

/* Notes a view (world to view, 3x4 row major) the game looked through; returns its index
 * in the tick, the one items drawn under it carry. The same view twice in a row is one. */
uint32_t skies_scene_view(const float *view);

/* Records an item: its description and `count` sections, copied. Returns its index, or
 * SKIES_SCENE_NO_ITEM when refused (no tick open, or inside a draw callback). */
uint32_t skies_scene_record(const SkiesSceneItemDesc *desc, const SkiesSceneSection *sections, uint32_t count);

/* Hands every item recorded since the last call to `draw`, in order. Returns how many. */
uint32_t skies_scene_draw_pending(SkiesSceneDrawFn draw, void *user);

/* Hands the open tick's items of these numbers to `draw`, in that order, drawn before or not: for what is to be
 * drawn after something else than its place says. Returns how many. */
uint32_t skies_scene_draw_items(const uint32_t *items, uint32_t count, SkiesSceneDrawFn draw, void *user);

/* Items recorded and not yet drawn. */
uint32_t skies_scene_pending(void);

/* Which item of the tick before each item of the last closed tick is: previous[i] for item i,
 * or SKIES_SCENE_NO_ITEM when it is new (every item, when the tick before recorded nothing).
 * Returns how many items there are, 0 when it closed without pairing, and writes nothing when `room`
 * is less. */
uint32_t skies_scene_pairs(uint32_t *previous, uint32_t room);

/* The counts so far. */
void skies_scene_stats(SkiesSceneStats *out);

/* Forgets both ticks (a scene change the identities should not cross). */
void skies_scene_reset(void);

#ifdef __cplusplus
}
#endif

#endif /* SKIES_SCENE_H */
