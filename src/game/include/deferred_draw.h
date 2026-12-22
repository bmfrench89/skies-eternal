/*
 * The deferred display-list arena (engine/graphics, deferred.c) and the render
 * flags the scene pass (draw_command.c) draws under.
 *
 * With the arena present and deferred sorting on, the scene pass records a draw
 * command as a display list at the arena cursor instead of drawing it, and files it
 * in one of ten category lists under a depth key; deferred_replay_sorted replays the lists in
 * key order later in the frame, and deferred_frame_reset empties the arena each frame.
 */

#ifndef SKIES_DEFERRED_DRAW_H
#define SKIES_DEFERRED_DRAW_H

#include "guest.h"

/* The route (the area the party is in): its number and its letter (116f, 17a). */
typedef struct RouteName {
    signed int number;
    unsigned char pad_04[4];
    signed char letter;
} RouteName;

extern RouteName party_route;

/*
 * A node of a category's sorted list. The pool keeps its retail 0x10-byte layout
 * (deferred_setup_arena sizes it for 0x400 nodes and every reader indexes it by that stride),
 * so the links and the list address are guest addresses (decision 0008).
 */
typedef struct SortNode {
    GuestPtr next_00;
    GuestPtr prev_04;
    GuestPtr address_08;    /* the recorded display list */
    float key_0C;
} SortNode;

_Static_assert(sizeof(SortNode) == 0x10, "a sort node is 0x10 bytes");

extern unsigned char draw_alpha_threshold;  /* alpha threshold of the 0x8000-flag draw path */
extern signed int deferred_arena_exists;     /* the arena exists */
extern signed int deferred_sorting_on;     /* deferred sorting is on */
extern signed int deferred_arena_peak_used;
extern signed int deferred_depth_key_mode;     /* depth-key mode: 0 by distance, 1 far, 2 near */
extern unsigned int deferred_arena_size;   /* arena size in bytes */
extern signed int deferred_list_recorded;     /* a list was recorded since the arena was reset */
extern signed int scene_render_flags;     /* the render-flag word; 0x80000 is no override */
extern signed int scene_render_flags_extra;     /* extra render flags for low-byte requests */
extern unsigned int deferred_category_count;   /* number of category lists (10) */
extern signed short deferred_nodes_peak;
extern signed short deferred_nodes_used;   /* sort nodes in use */
extern unsigned int deferred_arena_used;   /* arena bytes used */
extern void *deferred_cursor;          /* arena cursor: base + used */
extern SortNode *deferred_node_pool;      /* the node pool */
extern void *deferred_arena_base;          /* arena base */

void deferred_arena_advance(int size);
int deferred_arena_free_bytes(void);
void *deferred_arena_cursor(void);
void deferred_register_list(signed int slot, float key);
void deferred_file_last_list(signed int category, float value);
void deferred_open_recording_mode3(void);
void deferred_sort_by_distance(void);
void deferred_sort_as_nearest(void);
void deferred_open_recording(void *header, signed int size, signed int mode);
void deferred_replay_sorted(void);
void deferred_frame_reset(void);
void deferred_reset_arena(void);
int deferred_enable_sorting(void);
void deferred_free_arena(void);
void deferred_reset_alpha_threshold(void);
void deferred_set_alpha_threshold(int threshold_wide);
void deferred_setup_arena(void);
void deferred_replay_field_lists(void);
void deferred_record_model(GuestPtr handle, float *vector);
void deferred_forget_model_lists(void);
void deferred_forget_model_lists_copy(void);

#endif
