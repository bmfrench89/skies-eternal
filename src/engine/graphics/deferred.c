/*
 * deferred: the deferred display-list arena, its depth-sorted lists, and the
 * field's recorded model lists (see deferred_draw.h).
 *
 * 0x801D0B50 to 0x801D1434: the arena cursor, filing a recorded list under a depth
 * key (deferred_register_list), opening a recording (deferred_open_recording_mode3, deferred_open_recording), replaying the
 * sorted lists (deferred_replay_sorted), the per-frame reset and the arena's set-up and release.
 * 0x801D1714 and 0x801D184C: up to 0x40 model draws recorded into the arena and kept
 * in deferred_field_lists, replayed in one pass over the frame; 0x801D1A40 and 0x801D1A94
 * forget them.
 *
 * Departures from the decomp cite porting rules, "ABI and data assumptions to
 * preserve now".
 */

#include "deferred_draw.h"
#include "look_hooks.h"
#include "scene_hooks.h"

typedef signed short s16;

typedef signed int s32;
typedef unsigned int u32;
typedef float f32;
typedef unsigned char u8;
typedef signed char s8;

typedef struct SortListEnds {
    GuestPtr field_00;
    GuestPtr field_04;
    int field_08;
    float field_0C;
    GuestPtr field_10;
    GuestPtr field_14;
    int field_18;
    float field_1C;
    GuestPtr field_20;
    GuestPtr field_24;
    int field_28;
    float field_2C;
} SortListEnds;

_Static_assert(sizeof(SortListEnds) == 0x30, "three 0x10-byte sort nodes");

extern GuestPtr deferred_list_heads[];
extern f32 deferred_model_color[];
extern void *deferred_field_lists[];
extern u8 event_flag_bits[];
extern const f32 route127b_filter_tint;
extern const f32 route116e_filter_tint;
extern s32 draw_pass;
extern u32 lbl_80347270;
extern s32 deferred_field_list_count;
extern int main_mode;
extern int reset_in_progress;
extern int deferred_heap;
extern u8 *video_next_framebuffer;
extern char deferred_debug_text;

extern void heap_free(int heap_index, void *ptr);
extern void *heap_allocate_zeroed(int heap_index, u32 size);
extern void fog_turn_off_twin(void);
extern void fade_layer_apply_fog(void);
extern void draw_context_choose_layer_path(void);
extern void boot_set_depth_state_and_quad(void);
extern void fn_8024DE18(void);
extern void fn_8024DE74(void);
extern void light_bank1_to_view_space(void);
extern void cull_set_near_far(u32 value, f32 x, f32 y);
extern void light_bank2_to_view_space(void);
extern int debug_text_print_formatted(int position, char *format, ...);
extern void render_matrix_pop(void);
extern void render_matrix_push(void);
extern void display_list_play_block(void *header);
extern u32 display_list_close_recording(void);
extern void display_list_open_recording(void *destination, u32 length, int mode);
extern void display_list_open_first_recording(void *destination, u32 length, int mode);
extern void screen_filter_apply(f32 x, f32 y, f32 z);
extern void screen_filter_clear_and_copy(void);
extern void screen_filter_set_buffers(u8 *start, u8 *end, s32 mode);
extern void screen_filter_set_inverted(s32 mode);
extern void shadow_volume_draw_tree(void *object);
extern void *memset(void *dest, int value, u32 size);


/* --- 0x801D0B50: advance the display-list arena cursor --- */

/*
 * Departure from the decomp: the arena base deferred_arena_base and the cursor deferred_cursor are pointers, as the arena
 * setup (deferred_setup_arena) and the recorders (deferred_register_list, scene_render_layered_pass) declare them. The
 * decomp declares them int, which on a 64-bit host cuts the cursor to 32 bits.
 */

/*
 * Commits `size` bytes of the deferred display-list arena after a list
 * was recorded at the cursor: advances the used total and the cursor and
 * raises the high-water mark. No check against the arena size.
 */
void deferred_arena_advance(int size) {
    if (deferred_arena_exists != 0) {
        /* used total; the cursor is base + total */
        int cursor = (int)deferred_arena_used + size;

        deferred_arena_used = cursor;
        deferred_cursor = (char *)deferred_arena_base + cursor;
        if (deferred_arena_peak_used < cursor) {
            deferred_arena_peak_used = cursor;
        }
    }
}

/* --- 0x801D0B88: free bytes of the arena --- */

/*
 * Returns the free bytes of the display-list arena (size 0x16FE00 minus
 * the used total), or 0 when the arena was not allocated.
 */
int deferred_arena_free_bytes(void) {
    int result = 0;

    if (deferred_arena_exists != 0) {
        result = (int)deferred_arena_size - (int)deferred_arena_used;
    }

    return result;
}

/* --- 0x801D0BA8: current display-list arena cursor --- */

/*
 * Departure from the decomp: the
 * cursor deferred_cursor is a pointer and is returned as one, as its caller deferred_record_model
 * declares it. The decomp declares the cursor and the result int, which on a 64-bit
 * host cuts the cursor to 32 bits.
 */

/*
 * Returns the display-list arena cursor, or 0 when the arena was not
 * allocated.
 */
void *deferred_arena_cursor(void) {
    void *result = 0;

    if (deferred_arena_exists != 0) {
        result = deferred_cursor;
    }

    return result;
}

/* --- 0x801D0BC0: register a recorded display list in a key-sorted per-category list --- */

/* skies: the object the list about to be filed draws (draw_command.c's file_object_by_depth), 0 none. */
extern void skies_frame_rate_list_filed(const void *object);
const void *skies_filed_object;

/* port: lists that wait for the real clouds (look_hooks.h). */
int skies_list_after_clouds;
static struct {
    void *list;
    f32 key;
    int rank; /* a battle's go by the order of the lists first */
} late_lists[1024];
static int late_count;
/* port: by sort node, whether none of its list's draws writes depth (skies_list_writes_no_depth). */
static u8 list_no_depth[0x400];

/*
 * Departure from the decomp: the sort nodes keep their retail 0x10-byte layout,
 * since deferred_setup_arena sizes the pool for 0x400 of them, deferred_reset_arena and this unit
 * index it by retail stride and deferred_replay_sorted walks it at retail offsets. Their two
 * links and the list address therefore hold guest addresses (guest.h) instead of
 * pointers. The pool base, arena base and cursor stay host pointers.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 */

static inline SortNode *find_slot(SortNode *head, f32 key)
{
    SortNode *after;
    SortNode *next;
    SortNode *node;

    if (head->key_0C < key) {
        after = head;
        do {
            next = (SortNode *)HOST(after->next_00);
            if (next->next_00 != 0) {
                if (next->key_0C > key && key > after->key_0C) {
                    return after;
                }
            } else {
                return after;
            }
            after = next;
        } while (next != 0);
        return 0;
    } else {
        node = head;
        do {
            after = (SortNode *)HOST(node->prev_04);
            if (after != 0) {
                if (node->key_0C > key && key > after->key_0C) {
                    return after;
                }
            } else {
                return node;
            }
            node = after;
        } while (after != 0);
        return 0;
    }
}

void deferred_register_list(s32 slot, f32 key)
{
    SortNode *head;
    SortNode *after;
    SortNode *next;
    SortNode *node;
    u32 size;
    u32 remainder;
    s32 unaligned;
    int total;
    int waits = skies_list_after_clouds, rank = 0; /* port */

    skies_list_after_clouds = 0;
    unaligned = 0;
    size = display_list_close_recording();
    draw_pass = 1;
    if (size == 0) {
        return;
    }
    skies_frame_rate_list_filed(skies_filed_object); /* skies: --fps names what it draws (draw_names.h) */
    skies_filed_object = 0;
    remainder = size & 0x1F;
    if (size <= 0x20 || remainder != 0) {
        unaligned = 1;
        size += remainder;
    }
    if (skies_scene_posing != 0) { /* port: a pose between two ticks (scene_hooks.h): nothing is filed */
        if (!unaligned) {
            skies_scene_pose_list(deferred_cursor);
        }
        return;
    }
    head = &deferred_node_pool[slot * 3 + 1];
    after = find_slot(head, key);
    if (waits == 0 && slot != 9 && main_mode == 7 && skies_effects_wait() && skies_list_over_clouds()) {
        static const u8 order[10] = {1, 0, 5, 2, 3, 4, 6, 7, 8, 9}; /* deferred_replay_sorted's, by list */
        waits = 1;
        rank = order[slot];
    }
    if (waits != 0 && !unaligned && late_count < (int)(sizeof(late_lists) / sizeof(late_lists[0]))) {
        /* port: it keeps its place in the arena, but waits (skies_late_lists_draw) */
        late_lists[late_count].list = deferred_cursor;
        late_lists[late_count].rank = rank;
        late_lists[late_count++].key = key;
        after = 0;
    }
    if (after != 0) {
        node = &deferred_node_pool[deferred_nodes_used];
        next = (SortNode *)HOST(after->next_00);
        after->next_00 = GUEST(node);
        next->prev_04 = GUEST(node);
        node->next_00 = GUEST(next);
        node->prev_04 = GUEST(after);
        node->key_0C = key;
        list_no_depth[deferred_nodes_used] = (u8)skies_list_writes_no_depth(); /* port */
        if (unaligned) {
            node->address_08 = 0;
        } else {
            node->address_08 = GUEST(deferred_cursor);
        }
    }
    total = deferred_arena_used + size;
    deferred_arena_used = total;
    deferred_cursor = (char *)deferred_arena_base + total;
    deferred_nodes_used++;
    if (deferred_arena_peak_used < total) {
        deferred_arena_peak_used = total;
    }
    if (deferred_nodes_peak < deferred_nodes_used) {
        deferred_nodes_peak = deferred_nodes_used;
    }
}

/* --- 0x801D0D70: file the last recorded list under a key, when there is room --- */

void deferred_file_last_list(s32 category, f32 value) {
    if (deferred_nodes_used < 0x400) {
        u32 arena_end = deferred_arena_size;
        u32 arena_cursor = deferred_arena_used;

        if (arena_end > arena_cursor &&
            deferred_arena_exists != 0 &&
            deferred_sorting_on != 0) {
            deferred_register_list(category, 10000.0f + value);
        }
    }
}

/* --- 0x801D0DCC: open a display-list recording at the arena cursor, mode 3 --- */

/*
 * Departure from the decomp: the arena size deferred_arena_size and the used total deferred_arena_used are
 * 32-bit byte counts, as every other unit declares them, and display_list_open_first_recording takes the
 * length as one, as display_list_open_recording does. The decomp declares the counts `u8 *` (which on
 * a 64-bit host reads 8 bytes from each) and passes the length as a pointer. The
 * cursor deferred_cursor stays a host pointer.
 *
 * Runs only when the node count deferred_nodes_used is below 0x400, the arena has room, the
 * arena exists and deferred sorting is on. With a buffer (the cursor, null when the
 * abort flag reset_in_progress is set) it calls display_list_open_first_recording(cursor, arena size, 3) for the
 * first recording since the arena reset, or display_list_open_recording(cursor, remaining, 3) after
 * it, between fn_8024DE18 and fn_8024DE74; a null buffer calls
 * display_list_open_first_recording(0, remaining, 3). It then calls draw_context_choose_layer_path.
 */

void deferred_open_recording_mode3(void) {
    u8 *destination;
    u32 length;

    if (deferred_nodes_used < 0x400) {
        if (deferred_arena_size > deferred_arena_used &&
            deferred_arena_exists != 0 &&
            deferred_sorting_on != 0) {
            length = (u32)(deferred_arena_size - deferred_arena_used);
            destination = (u8 *)deferred_cursor;
            if (reset_in_progress != 0) {
                destination = 0;
            }

            if (destination != 0) {
                fn_8024DE18();
                if (deferred_list_recorded == 0) {
                    display_list_open_first_recording(destination, deferred_arena_size, 3);
                    deferred_list_recorded = 1;
                } else {
                    display_list_open_recording(destination, length, 3);
                }
                fn_8024DE74();
            } else {
                display_list_open_first_recording(destination, length, 3);
            }
            draw_context_choose_layer_path();
        }
    }
}

/* --- 0x801D0EA4: sort by camera distance --- */

/*
 * Restores depth-key mode 0 (sort deferred objects by squared camera
 * distance) while deferred sorting is enabled.
 */
void deferred_sort_by_distance(void) {
    if (deferred_sorting_on != 0) {
        deferred_depth_key_mode = 0;
    }
}

/* --- 0x801D0EBC: sort as nearest --- */

/*
 * Selects depth-key mode 2 (constant near key, so objects draw last in
 * the back-to-front lists) while deferred sorting is enabled.
 */
void deferred_sort_as_nearest(void) {
    if (deferred_sorting_on != 0) {
        deferred_depth_key_mode = 2;
    }
}

/* --- 0x801D0ED4: open a display-list recording in the arena --- */

/*
 * Departure from the decomp: the length and mode are 32-bit integers, as the caller deferred_record_model passes
 * them and display_list_open_first_recording/display_list_open_recording take them, and the arena size deferred_arena_size is a
 * 32-bit byte count, as every other unit declares it. The decomp declares all three
 * `void *`, which on a 64-bit host reads 8 bytes from the size word and takes the
 * caller's 32-bit arguments as full registers.
 */

/*
 * Opens a GX display-list recording ("NGDL") at `header` in the deferred
 * arena. The first recording since the arena reset invalidates the whole
 * arena size (deferred_arena_size); later ones use `size`. A null or aborted
 * buffer only publishes the mode. Same as scene_render_layered_pass's stream helper.
 */
void deferred_open_recording(void *header, s32 size, s32 mode) {
    /* abort flag: record nothing */
    if (reset_in_progress != 0) {
        header = 0;
    }

    if (header != 0) {
        fn_8024DE18();
        /* first recording since deferred_reset_arena reset the arena */
        if (deferred_list_recorded == 0) {
            display_list_open_first_recording(header, deferred_arena_size, mode);
            deferred_list_recorded = 1;
        } else {
            display_list_open_recording(header, size, mode);
        }
        fn_8024DE74();
    } else {
        display_list_open_first_recording(header, size, mode);
    }
}

/* --- 0x801D0F80: replay the depth-sorted deferred display lists --- */

/*
 * Departure from the decomp: the ten list heads deferred_list_heads and the sort nodes keep their retail layout
 * (4-byte words, 0x10-byte nodes in the pool deferred_setup_arena sizes for 0x400 of them), so
 * a head, a node's links and its recorded list address hold guest addresses
 * (guest.h). display_list_play_block gets the NGDL header as a host pointer; retail passes the
 * word itself.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 */

/* Calls (draws) each recorded display list of one category and clears it; display_list_play_block does not free. */
#define RELEASE_LIST(slot)                        \
    node = HOST(deferred_list_heads[(slot)]);            \
    while (node != 0) {                           \
        if (node->address_08 != 0 && wait && list_no_depth[node - deferred_node_pool]) { \
            held = 1; /* port: after the clouds */ \
        } else if (node->address_08 != 0) {      \
            fn_8024DE18();                        \
            display_list_play_block(HOST(node->address_08)); \
            node->address_08 = 0;                \
        }                                         \
        node = HOST(node->prev_04);               \
    }

/*
 * Replays the depth-sorted deferred display lists once per frame. Each
 * category list is walked far to near and every recorded list is called
 * (display_list_play_block) and cleared. Order: 1, scene lists (deferred_replay_field_lists), 0, 3,
 * 4, 5, 2, 6, 7, 8, then 9 with a screen-quad setup before each list.
 *
 * Port: under the 2.0 scene path (SKIES_SCENE, decision 0054) every draw the scene still holds
 * is drawn first (skies_scene_barrier_before_lists), since it may record into these lists.
 * In a battle under the real clouds, and on map 247, what writes no depth is left until after them (skies_scene_draw_late): behind
 * list 8, as the quad before a list of 9 writes depth all over the picture.
 * In a room the real clouds are laid after the scene lists (skies_real_clouds_before_sorted). Under the open sky, in a tick without a shadow
 * volume, the clouds are still to come here, and the lists that write no depth are played after them (skies_lists_wait_for_clouds).
 */
void deferred_replay_sorted(void) {
    SortNode *node;
    int wait = 0, held = 0; /* port */

    if (skies_scene_live != 0) {
        skies_scene_barrier_before_lists(); /* port: the scene's waiting draws may record into these lists (decision 0054) */
    }

    /* arena allocated and not aborting */
    if (deferred_arena_exists != 0 && reset_in_progress == 0) {
        if (main_mode == 6) {
            fade_layer_apply_fog();
        }

        light_bank1_to_view_space();
        light_bank2_to_view_space();
        RELEASE_LIST(1);

        if (main_mode == 6) {
            fog_turn_off_twin();
        }

        deferred_replay_field_lists();
        skies_real_clouds_before_sorted(); /* port: in a room the clouds go under the glass, with or without shadows */

        if (main_mode == 6) {
            fade_layer_apply_fog();
        }

        wait = skies_lists_wait_for_clouds(); /* port */
        RELEASE_LIST(0);
        RELEASE_LIST(3);
        RELEASE_LIST(4);
        RELEASE_LIST(5);
        RELEASE_LIST(2);
        RELEASE_LIST(6);
        RELEASE_LIST(7);
        RELEASE_LIST(8);
        if (held) { /* port: the clouds, and then what they would have painted over, in the same order */
            wait = 0;
            skies_clouds_now();
            RELEASE_LIST(0);
            RELEASE_LIST(3);
            RELEASE_LIST(4);
            RELEASE_LIST(5);
            RELEASE_LIST(2);
            RELEASE_LIST(6);
            RELEASE_LIST(7);
            RELEASE_LIST(8);
        }

        skies_scene_draw_late(); /* port: a battle's glows and trails, after the clouds, by the depth of the scene still */
        if (skies_effects_wait()) {
            skies_late_lists_draw(); /* port: and those among the lists, when nothing else waited */
        }

        /* category 9: boot_set_depth_state_and_quad GX setup before every list */
        node = HOST(deferred_list_heads[9]);
        while (node != 0) {
            if (node->address_08 != 0) {
                boot_set_depth_state_and_quad();
                fn_8024DE18();
                display_list_play_block(HOST(node->address_08));
                node->address_08 = 0;
            }
            node = HOST(node->prev_04);
        }

        if (main_mode == 6) {
            fog_turn_off_twin();
        }
    }
    skies_scene_draw_late(); /* port: when no list was played */
}

/*
 * skies_late_lists_draw (port; from task_run_deferred_queue, after the world map's last sorted lists of the scene and before
 *   its panels).
 * Game: none. On the world map the sorted lists are replayed before the frame's first 2D draw, where the real clouds go over
 *   the scene. The clouds paint over open sky, and with it what stood before the sky without depth: the plumes of the
 *   player's engines and the streaks off its wing tips, whose lists therefore wait (deferred_register_list). So it is with the
 *   fire and the smoke of the Blackbeard as it sails off burning, in a field (map 33; skies_strip_waits).
 * In: none.
 * Out: none.
 * Side effects: when lists wait, draws the clouds now, a few draws early, and then those lists, the farthest first. What is
 *   filed later in the tick is sorted as ever.
 * Confirmed: the order of draws at tick 2700 by Valua, and that both plumes and streaks are blended strips without depth
 *   (Mac, 2026-12-26, 047c65b4). With the wait, both are where the plain game has them at 2640 to 2750, clear and in a
 *   storm, and in the pictures between ticks at 120 fps; without the looks 100 pictures are unchanged (2da5b555).
 */
void skies_late_lists_draw(void) {
    int i, j;

    skies_strips_wait = 0;
    if (late_count == 0) {
        return;
    }
    skies_clouds_now();
    for (i = 0; i < late_count; i++) {
        int next = -1;
        for (j = 0; j < late_count; j++) {
            if (late_lists[j].list != 0 && (next < 0 || late_lists[j].rank < late_lists[next].rank ||
                                            (late_lists[j].rank == late_lists[next].rank && late_lists[j].key > late_lists[next].key))) {
                next = j;
            }
        }
        fn_8024DE18();
        display_list_play_block(late_lists[next].list);
        late_lists[next].list = 0;
    }
    late_count = 0;
}

/* --- 0x801D1268: per-frame reset of the flags and the arena --- */

/*
 * Per-frame reset: restores the render-flag word to 0x80000 (no
 * override) and empties the display-list arena and its sort lists.
 */
void deferred_frame_reset(void) {
    if (deferred_arena_exists != 0) {
        scene_render_flags = 0x80000;
        deferred_reset_arena();
    }
}

/* --- 0x801D129C: reset the display-list arena and its sort lists --- */

/*
 * Departure from the decomp: the ten list heads deferred_list_heads and the sort nodes keep their retail layout
 * (4-byte words; 0x10-byte nodes in the 0x4000-byte pool, indexed by retail stride
 * here and in deferred_register_list), so a head and a node's links hold guest addresses
 * (guest.h) instead of pointers. The used total deferred_arena_used is a 32-bit byte count,
 * as every other unit declares it; the decomp's `void *` would store 8 bytes. The pool
 * base, arena base and cursor stay host pointers.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * Resets the cursor to the arena base and the used total to 0, clears the node pool
 * and builds, for each of the deferred_category_count (10) categories, three linked sentinel
 * nodes with the far, middle and near keys, recording the first in deferred_list_heads.
 * Then it resets the depth-key mode and the first-recording flag and calls
 * deferred_forget_model_lists and debug_text_print_formatted.
 */

void deferred_reset_arena(void) {
    unsigned int i;
    void *arena;
    void *initial_cursor;
    SortListEnds *entry;

    arena = deferred_node_pool;
    initial_cursor = deferred_arena_base;
    deferred_cursor = initial_cursor;
    deferred_arena_used = 0;
    late_count = 0; /* port */
    memset(arena, 0, 0x4000);
    deferred_nodes_used = 0;

    for (i = 0; i < deferred_category_count; i++) {
        entry = (SortListEnds *)((char *)deferred_node_pool + (deferred_nodes_used << 4));
        deferred_list_heads[i] = GUEST(entry);
        entry->field_08 = 0;
        entry->field_00 = 0;
        entry->field_04 = GUEST((char *)entry + 0x10);
        entry->field_0C = 1410065400.0f;
        entry->field_18 = 0;
        entry->field_10 = GUEST(entry);
        entry->field_14 = GUEST((char *)entry + 0x20);
        entry->field_1C = 900000000.0f;
        entry->field_28 = 0;
        entry->field_20 = GUEST((char *)entry + 0x10);
        entry->field_24 = 0;
        entry->field_2C = 0.0f;
        deferred_nodes_used += 3;
    }

    deferred_depth_key_mode = 0;
    deferred_list_recorded = 0;
    deferred_forget_model_lists();
    debug_text_print_formatted(0x2D, &deferred_debug_text);
}

/* --- 0x801D13C0: switch deferred sorting on when the arena exists --- */

/*
 * Enables deferred sorting exactly when the display-list arena exists
 * and returns that flag.
 */
int deferred_enable_sorting(void) {
    int value = deferred_arena_exists;
    /* (-v | v) >> 31 is v != 0 */
    int result = (unsigned int)(-value | value) >> 31;

    deferred_sorting_on = result;
    return result;
}

/* --- 0x801D13D8: free the arena --- */

/*
 * Frees the display-list arena and its 0x4000-byte node pool to heap
 * deferred_heap and marks the arena absent (pointers are left as is).
 */
void deferred_free_arena(void) {
    if (deferred_arena_exists != 0) {
        deferred_arena_exists = 0;
        heap_free(deferred_heap, deferred_arena_base);
        heap_free(deferred_heap, deferred_node_pool);
    }
}

/* --- 0x801D1420: reset the alpha threshold --- */

/*
 * Resets the alpha threshold byte to its default 0x80 (passed to
 * material_set_draw_parameters as the compare reference in the 0x8000-flag draw path).
 */
void deferred_reset_alpha_threshold(void) {
    draw_alpha_threshold = 0x80;
}

/* --- 0x801D142C: set the alpha threshold --- */

/* Sets the alpha threshold byte used by the 0x8000-flag draw path. */
void deferred_set_alpha_threshold(int threshold_wide) { unsigned char threshold = (unsigned char)threshold_wide; /* skies: narrowed on entry, as on PowerPC */
    draw_alpha_threshold = threshold;
}

/* --- 0x801D1434: set up the deferred display-list arena --- */

/*
 * Departure from the decomp: aurora records display lists in its own, longer encoding, and a field's lists reach
 * about 0.5 MB each against the retail arena of 0x16FE00 bytes, so the arena is four
 * times its retail size, in the display-list heap game_boot enlarges to match.
 *
 * Allocates the 0x4000-byte list table and the arena from the display-list heap
 * (deferred_heap), enables recording when both exist, and resets the arena's counters
 * and the ten list slots.
 */

static inline void clear_words(s32 *table, s32 count)
{
    s32 i;

    for (i = 0; i < count; i++) {
        table[i] = 0;
    }
}

void deferred_setup_arena(void)
{
    deferred_arena_size = 0x16FE00 * 4; /* DISPLAY_LIST_SCALE in src/game/system/fn_801DC62C.c */
    deferred_node_pool = heap_allocate_zeroed(deferred_heap, 0x4000);
    if (deferred_node_pool != 0) {
        deferred_arena_base = heap_allocate_zeroed(deferred_heap, deferred_arena_size);
        if (deferred_arena_base != 0) {
            deferred_arena_exists = 1;
        } else {
            deferred_arena_exists = 0;
        }
    }
    deferred_nodes_used = 0;
    deferred_nodes_peak = 0;
    deferred_category_count = 10;
    clear_words((s32 *)deferred_list_heads, 10);
    deferred_arena_peak_used = 0;
    scene_render_flags = 0;
    scene_render_flags_extra = 0;
    draw_alpha_threshold = 0x80;
    deferred_sorting_on = 0;
}

/* --- 0x801D1714: replay the field's recorded display lists --- */

/* display_list_play_block draws a recorded ("NGDL") display list. */

void deferred_replay_field_lists(void)
{
    s32 i;

    if (deferred_field_list_count == 0) {
        return;
    }
    screen_filter_set_buffers(video_next_framebuffer, video_next_framebuffer + 0x4B000, 1);
    screen_filter_clear_and_copy();
    for (i = 0; i < deferred_field_list_count; i++) {
        if (deferred_field_lists[i] != 0) {
            display_list_play_block(deferred_field_lists[i]);
            deferred_field_lists[i] = 0;
        }
    }
    if (party_route.number == 0x7F && party_route.letter == 0x62) {
        screen_filter_set_inverted(0);
        screen_filter_apply(route127b_filter_tint, route127b_filter_tint, route127b_filter_tint);
    } else if (party_route.number == 0x74 && party_route.letter == 0x65 && (*(u32 *)(event_flag_bits + 0x88) & 0x2000)) {
        screen_filter_set_inverted(0);
        screen_filter_apply(route116e_filter_tint, route116e_filter_tint, route116e_filter_tint);
    } else {
        screen_filter_set_inverted(1);
        screen_filter_apply(0.8f, 0.8f, 0.8f);
    }
    deferred_field_list_count = 0;
}

/* --- 0x801D184C: record a model's draw into a deferred display list --- */

/*
 * Departure from the decomp: the model handle is a guest address (the actor's +0xE4 word,
 * decision 0009), turned into the host pointer shadow_volume_draw_tree draws; retail then reuses
 * the argument for the recorded list's size, which gets a variable of its own.
 * Decision 0008.
 *
 * Does nothing on route 0xEF 'a' (resetting the list count) or with 0x40 lists
 * recorded. Otherwise sets the route's depth range, and with an arena cursor and
 * state records the model's draw (deferred_open_recording, shadow_volume_draw_tree, display_list_close_recording); a non-empty
 * list is kept in deferred_field_lists with its colour vector, and the arena advances by its
 * size. Restores the default range.
 */

void deferred_record_model(GuestPtr handle, f32 *vector) {
    s32 size;
    void *list; /* display-list arena cursor the list is recorded into */
    s32 state;
    s32 success = 0;
    s32 route = party_route.number;

    if (route == 0xEF && party_route.letter == 'a') {
        deferred_field_list_count = 0;
        return;
    }
    if (deferred_field_list_count >= 0x40) {
        return;
    }

    if (route >= 0x1F4 && route <= 0x257) {
        cull_set_near_far(1, -2.0f, -30000.0f);
    } else if (route == 0xCC && party_route.letter == 'a') {
        cull_set_near_far(1, -2.0f, -30000.0f);
    } else if (route == 0x0D && party_route.letter == 'b') {
        cull_set_near_far(1, -2.0f, -115.0f);
    } else if (route == 0x0D && party_route.letter == 'e') {
        cull_set_near_far(1, -2.0f, -115.0f);
    } else {
        cull_set_near_far(1, -2.0f, -300.0f);
    }

    list = deferred_arena_cursor();
    state = deferred_arena_free_bytes();
    if (list != 0 && state != 0) {
        render_matrix_push();
        light_bank1_to_view_space();
        light_bank2_to_view_space();
        deferred_open_recording(list, state, 1);
        shadow_volume_draw_tree(HOST(handle));
        size = (s32)display_list_close_recording();
        render_matrix_pop();
        draw_pass = 1;
        if (size != 0) {
            success = 1;
        }
        if (success != 0) {
            deferred_field_lists[deferred_field_list_count] = list;
            deferred_arena_advance(size);
            deferred_field_list_count += 1;
            deferred_model_color[0] = vector[0];
            deferred_model_color[1] = vector[1];
            deferred_model_color[2] = vector[2];
            deferred_model_color[3] = vector[3];
        }
    }

    cull_set_near_far(0, -2.0f, -300.0f);
}

/* --- 0x801D1A40: forget the recorded model lists, colour vector to its default --- */

/* The recorded model lists hold 0x40 pointers: 0x100 bytes in retail, twice that here. */
#define MODEL_LIST_BYTES (0x40 * sizeof(void *))

/*
 * Game: forgets the model draws deferred_record_model recorded (the lists deferred_replay_field_lists replays),
 *   called from the deferred arena's reset deferred_reset_arena.
 * In: nothing.
 * Out: nothing.
 * Side effects: lbl_80347270 and the list count deferred_field_list_count to 0, the 0x40 list
 *   pointers deferred_field_lists to null, the colour vector deferred_model_color (four floats) to
 *   lbl_8034BD74.
 * Departure from the decomp: retail clears 0x100 bytes, the size of 0x40 4-byte
 *   pointers; with 8-byte pointers that left the upper 0x20 entries as they were
 *   (never read, since the count is 0 and a recording overwrites its entry, but not
 *   what the function says). Port rule: preserve retail ABI and data assumptions.
 * Confirmed: read from the code and config/retail_data.json (deferred_field_lists: 256 bytes
 *   in retail, 512 on the host); not yet seen in a run.
 */
void deferred_forget_model_lists(void) {
    unsigned int count = 3;
    f32 *cursor;

    lbl_80347270 = 0;
    deferred_field_list_count = 0;
    memset(deferred_field_lists, 0, MODEL_LIST_BYTES);

    cursor = deferred_model_color;
    while (count != 0) {
        *cursor++ = 0.0f;
        --count;
    }
    *cursor = 0.0f;
}

/* --- 0x801D1A94: the same reset, as another caller's copy --- */

/*
 * Game: the same reset as deferred_forget_model_lists, called once at start-up (game_boot).
 * In, Out, Side effects, Departure from the decomp, Confirmed: as deferred_forget_model_lists.
 */
void deferred_forget_model_lists_copy(void)
{
    u32 count = 1;
    f32 *cursor;

    lbl_80347270 = 0;
    deferred_field_list_count = 0;
    memset(deferred_field_lists, 0, MODEL_LIST_BYTES);

    cursor = deferred_model_color;
    while (count != 0) {
        *cursor++ = 0.0f;
        --count;
    }
    *cursor++ = 0.0f;
    cursor[0] = 0.0f;
    cursor[1] = 0.0f;
}
