/*
 * arena: the tracked arena, the game heap's allocations kept on three lists.
 *
 * Every allocation has a hidden 32-byte node before its payload (its size, a tag,
 * which list it is on, the links) and is on one of three lists whose heads are the
 * words of arena_list_heads: list zero for ordinary allocations (arena_allocate_tracked,
 * arena_allocate_list0, freed by arena_free_list0_clone), list one for the keyed stage blocks
 * (arena_find_or_allocate_stage_block finds or allocates one), list two for a counted kind (arena_allocate_list2,
 * arena_free_list2). arena_allocate_node allocates and links a node and arena_free_tracked frees one;
 * arena_resize_tracked and arena_resize_any_list resize; arena_move_to_list moves an allocation to another
 * list; arena_free_all_list1, arena_free_all_list0 and arena_free_all_list0_clone free a whole list, which is how a
 * stage's memory is given back at once.
 */

#include "guest.h"

extern int skies_task_list_freed; /* task.h */

typedef signed char s8;

typedef unsigned int u32;
typedef unsigned char u8;
typedef signed int s32;
typedef unsigned short u16;

typedef struct ArenaResizeTrackedArenaNode {
    GuestPtr value_00;
    u32 size_04;
    char pad_08[8];
    u32 field_10;
    GuestPtr previous_14;
    GuestPtr next_18;
    char pad_1C;
    s8 state_1D[2];
    unsigned char allocator_1F;
} ArenaResizeTrackedArenaNode;

typedef struct ArenaResizeAnyListArenaNode {
    GuestPtr value_00;
    u32 size_04;
    char pad_08[0x10];
    GuestPtr next_18;
    char pad_1C[4];
} ArenaResizeAnyListArenaNode;

typedef struct ArenaFreeTrackedArenaNode {
    char pad_00[4];
    u32 size_04;
    char pad_08[0x0C];
    GuestPtr previous_14;
    GuestPtr next_18;
    u8 pad_1C;
    s8 state_1D;
    char marker_1E[1];
    s8 allocator_1F;
} ArenaFreeTrackedArenaNode;

typedef struct ArenaAllocateNodeArenaNode {
    GuestPtr value_00;
    u32 size_04;
    char pad_08[4];
    int tag_0C;
    char pad_10[4];
    GuestPtr previous_14;
    GuestPtr next_18;
    char pad_1C;
    s8 state_1D[2];
    s8 allocator_1F;
} ArenaAllocateNodeArenaNode;

typedef struct ArenaFindOrAllocateStageBlockNode {
    GuestPtr data_00;
    u32 size_04;
    char pad_08[0x04];
    u32 key_0C;
    char pad_10[0x08];
    GuestPtr next_18;
    char pad_1C[4];
} ArenaFindOrAllocateStageBlockNode;

typedef struct ArenaFreeAllList1Node {
    GuestPtr value_00;
    char pad_04[0x14];
    GuestPtr next_18;
    char pad_1C[4];
} ArenaFreeAllList1Node;

typedef struct ArenaMoveToListNode {
    GuestPtr item_00;
    char pad_04[0x0C];
    u32 list_10;
    GuestPtr previous_14;
    GuestPtr next_18;
    char pad_1C[4];
} ArenaMoveToListNode;

_Static_assert(sizeof(ArenaResizeTrackedArenaNode) == 0x20, "arena node header is 0x20 bytes");
_Static_assert(sizeof(ArenaResizeAnyListArenaNode) == 0x20, "arena node header is 0x20 bytes");
_Static_assert(sizeof(ArenaFreeTrackedArenaNode) == 0x20, "arena node header is 0x20 bytes");
_Static_assert(sizeof(ArenaAllocateNodeArenaNode) == 0x20, "arena node header is 0x20 bytes");
_Static_assert(sizeof(ArenaFindOrAllocateStageBlockNode) == 0x20, "arena node header is 0x20 bytes");
_Static_assert(sizeof(ArenaFreeAllList1Node) == 0x20, "arena node header is 0x20 bytes");
_Static_assert(sizeof(ArenaMoveToListNode) == 0x20, "arena node header is 0x20 bytes");

extern char arena_resize_any_list_message[];
extern char arena_free_tracked_message[];
extern char arena_free_list2_message[];
extern char arena_free_list0_message[];
extern char arena_free_list0_clone_message[];
extern char stage_block_key_message[];
extern char arena_find_or_allocate_stage_block_message[];
extern GuestPtr arena_list_heads[];
extern volatile int heap_current_index;
extern unsigned int stage_block_found;
extern int arena_heap;
extern u32 arena_tracked_live_count;
extern int heap_best_fit;
extern int arena_fallback_heap_active;
extern int arena_fallback_taken;
extern void *arena_last_freed_payload;
extern int lbl_803476F4;
extern int lbl_803476F8;
extern u32 arena_byte_total;
extern u32 arena_list2_live_count;

extern void *heap_shrink_allocation(int allocator, void *allocation, u32 size);
extern void heap_free(int allocator, void *allocation);
extern void *heap_allocate_zeroed(int allocator, u32 size);
extern void debug_print_compiled_out(const char *format, ...);
extern int words_blocks_equal(const char *left, const char *right, u32 count);
extern void fn_8025F0DC(void *destination, const void *source, u32 count);
extern void block_copy_32_byte_blocks(void *destination, const void *source, u32 blocks);

void *arena_resize_tracked(GuestPtr *head, void *value, u32 size, int mode);
void *arena_resize_any_list(void *value, u32 size);
u32 *arena_allocate_or_resize_list0(void *value, u32 size);
u32 *arena_allocate_or_move_list0(void *value, u32 size);
void arena_free_tracked(GuestPtr *head, void *value);
void arena_free_list2(void *value);
void arena_free_list0(void *value);
void arena_free_list0_clone(void *value);
int arena_stage_block_was_allocated(void);
void *arena_allocate_node(GuestPtr *head, int tag, u32 count, u32 size);
void *arena_allocate_counted_list0(int value, u32 size);
void *arena_allocate_counted_flagged_list0(int value, u32 size);
void *arena_find_or_allocate_stage_block(int kind_wide, int letter_wide, int index_wide, s32 size);
u32 *arena_allocate_list2(u32 size);
void *arena_allocate_list0(u32 size);
void *arena_allocate_tracked(u32 size);
void arena_free_all_list1(void);
void arena_free_all_list0(void);
void arena_free_all_list0_clone(void);
void arena_move_to_list(u32 list, void *item);
void arena_clear_list_heads(void);
void arena_reset(void);

/* --- 0x801E1138: resize a tracked arena allocation --- */

/*
 * Departure from the decomp: the
 * 32-byte hidden header before each payload keeps its retail layout, so its value_00,
 * previous_14 and next_18 slots and the list head hold guest addresses (guest.h)
 * instead of pointers, which would move the links past the header on a 64-bit host.
 * Callers across the game read the header words at retail offsets from the payload,
 * and the list heads are the retail words of arena_list_heads.
 * Port rule: preserve retail ABI and data assumptions.
 *
 * Rounds the size up to 32 bytes and returns the payload unchanged when it already has
 * that size. Otherwise it updates the arena byte total, tries to resize the node in
 * place under the allocator recorded in header byte 0x1F, and on failure allocates a
 * new node (retrying through the alternate allocator) and marks it live. It relinks
 * the new node in the old one's place, copies value, size and field_10, and when the
 * node moved copies the payload in 32-byte blocks, poisons the old marker and frees
 * the old node.
 */

/* Recovered volatile qualifier. */
__declspec(section ".sdata2") extern const char arena_allocated_mark[];
__declspec(section ".sdata2") extern const char arena_resized_mark[];

static inline int current_heap(void) {
    return heap_current_index;
}

void *arena_resize_tracked(GuestPtr *head, void *value, u32 size, int mode) {
    int fresh_allocator;
    int saved_allocator;
    int retry_allocator;
    ArenaResizeTrackedArenaNode *allocation;
    u32 allocation_size;
    ArenaResizeTrackedArenaNode *node;
    ArenaResizeTrackedArenaNode *old;
    int moved;
    u32 aligned;
    u32 copy_size;

    if (value == 0) {
        return 0;
    }
    old = (ArenaResizeTrackedArenaNode *)((char *)value - 0x20);
    aligned = (size + 0x1F) & ~0x1FU;
    if (aligned == old->size_04) {
        return value;
    }
    arena_byte_total += aligned - old->size_04;

    saved_allocator = heap_current_index;
    if ((int)old->allocator_1F == 1) {
        heap_current_index = arena_heap;
    }
    allocation_size = aligned + 0x20;
    node = heap_shrink_allocation(current_heap(), old, allocation_size);
    if (node != 0) {
        heap_current_index = saved_allocator;
        moved = 0;
    } else {
        heap_current_index = saved_allocator;
        fresh_allocator = heap_current_index;
        if (arena_fallback_heap_active == 1) {
            heap_current_index = arena_heap;
        }
        moved = 1;
        allocation = heap_allocate_zeroed(current_heap(), allocation_size);
        if (allocation != 0) {
            node = allocation;
        } else {
            if (arena_fallback_heap_active == 1) {
                arena_fallback_heap_active = 0;
                allocation = heap_allocate_zeroed(current_heap(), allocation_size);
                arena_fallback_heap_active = 1;
            } else {
                retry_allocator = heap_current_index;
                arena_fallback_heap_active = 1;
                heap_current_index = arena_heap;
                allocation = heap_allocate_zeroed(current_heap(), allocation_size);
                if (arena_fallback_taken != 1) {
                    allocation->allocator_1F = 0;
                    if (arena_fallback_heap_active == 1) {
                        allocation->allocator_1F = 1;
                        heap_current_index = retry_allocator;
                    }
                }
                arena_fallback_heap_active = 0;
                arena_fallback_taken = 1;
            }
            node = allocation;
        }
        fn_8025F0DC(node->state_1D, arena_allocated_mark, 3);
        if (arena_fallback_taken == 1) {
            arena_fallback_taken = 0;
        } else {
            node->allocator_1F = 0;
            if (arena_fallback_heap_active == 1) {
                node->allocator_1F = 1;
                heap_current_index = fresh_allocator;
            }
        }
    }

    if (old->previous_14 != 0) {
        ((ArenaResizeTrackedArenaNode *)HOST(old->previous_14))->next_18 = GUEST(node);
    } else {
        *head = GUEST(node);
    }
    if (old->next_18 != 0) {
        ((ArenaResizeTrackedArenaNode *)HOST(old->next_18))->previous_14 = GUEST(node);
    }
    node->previous_14 = old->previous_14;
    node->next_18 = old->next_18;
    node->value_00 = GUEST((char *)node + 0x20);
    node->size_04 = aligned;
    node->field_10 = old->field_10;
    if (!moved) {
        return HOST(node->value_00);
    }

    copy_size = old->size_04;
    if (node->size_04 < copy_size) {
        copy_size = node->size_04;
    }
    block_copy_32_byte_blocks(HOST(node->value_00), HOST(old->value_00), (copy_size + 0x1F) >> 5);
    saved_allocator = heap_current_index;
    if ((int)old->allocator_1F == 1) {
        heap_current_index = arena_heap;
    }
    fn_8025F0DC(old->state_1D, arena_resized_mark, 2);
    heap_free(current_heap(), old);
    heap_current_index = saved_allocator;
    return HOST(node->value_00);
}

/* --- 0x801E13B0: resize an allocation from whichever arena list owns it --- */

/*
 * Departure from the decomp: the three list heads in arena_list_heads are retail 4-byte words and the
 * 32-byte hidden header keeps its retail layout, so the heads and the header's
 * value_00 and next_18 slots hold guest addresses (guest.h) instead of pointers, which
 * would double the heads and move the link past the header on a 64-bit host.
 * Port rule: preserve retail ABI and data assumptions.
 *
 * Searches list two, then zero, then one for a node whose value is the given payload
 * and whose recorded size is nonzero, reports a diagnostic when none does, and resizes
 * the payload through arena_resize_tracked on the owning list's head with mode one.
 */

static inline ArenaResizeAnyListArenaNode *find_node(GuestPtr head, void *value) {
    ArenaResizeAnyListArenaNode *node = HOST(head);

    while (node != 0) {
        if (HOST(node->value_00) == value) {
            break;
        }
        node = HOST(node->next_18);
    }
    return node;
}

void *arena_resize_any_list(void *value, u32 size) {
    ArenaResizeAnyListArenaNode *node;
    u32 node_size;
    int arena_index;

    node = find_node(arena_list_heads[2], value);
    node_size = node == 0 ? 0 : node->size_04;
    if (node_size != 0) {
        arena_index = 2;
    } else {
        node = find_node(arena_list_heads[0], value);
        node_size = node == 0 ? 0 : node->size_04;
        if (node_size != 0) {
            arena_index = 0;
        } else {
            node = find_node(arena_list_heads[1], value);
            node_size = node == 0 ? 0 : node->size_04;
            if (node_size != 0) {
                arena_index = 1;
            } else {
                arena_index = -1;
            }
        }
    }

    if (arena_index == -1) {
        debug_print_compiled_out(arena_resize_any_list_message);
    }

    return arena_resize_tracked(&arena_list_heads[arena_index], value, size, 1);
}

/* --- 0x801E150C: allocate on list zero, or resize an allocation there --- */

u32 *arena_allocate_or_resize_list0(void *value, u32 size) {
    u32 *result;

    if (value != 0) {
        return arena_resize_tracked(arena_list_heads, value, size, 0);
    }

    if (size == 0) {
        size = 0x20;
    }
    heap_best_fit = 1;
    result = arena_allocate_node(arena_list_heads, -1, 1, size);
    result[-4] = 0;
    heap_best_fit = 0;
    return result;
}

/* --- 0x801E1584: allocate on list zero, or resize an allocation and move it --- */

u32 *arena_allocate_or_move_list0(void *value, u32 size) {
    u32 *result;

    if (value != 0) {
        return arena_resize_tracked(arena_list_heads, value, size, 1);
    }

    if (size == 0) {
        size = 0x20;
    }
    heap_best_fit = 1;
    result = arena_allocate_node(arena_list_heads, -1, 1, size);
    result[-4] = 0;
    heap_best_fit = 0;
    return result;
}

/* --- 0x801E15FC: free a tracked-arena allocation --- */

/*
 * Departure from the decomp: the 32-byte hidden header before each payload keeps its retail layout,
 * so its previous_14 and next_18 slots and the list head hold guest addresses
 * (guest.h) instead of pointers, which would move the links past the header on a
 * 64-bit host. Callers across the game read the header words at retail offsets from
 * the payload, and the list heads are the retail words of arena_list_heads.
 * Port rule: preserve retail ABI and data assumptions.
 *
 * Records the payload in arena_last_freed_payload and decrements the live-operation counter; a
 * null payload stops there. Otherwise it checks the header marker, ignores a node
 * whose state is neither 'M' nor 'R', unlinks the node from its doubly linked list,
 * subtracts its size from the arena byte total, switches to the alternate allocator
 * when header byte 0x1F says so, poisons the state marker and frees the node.
 */

__declspec(section ".sdata2") extern const char arena_live_marker[];
__declspec(section ".sdata2") extern const char arena_freed_mark[];

/*
 * arena_free_tracked: unlinks and frees a tracked-arena allocation.
 *
 * Game: frees game files and objects allocated in the tracked arena (arena_allocate_tracked), e.g. a
 *   scene's model file a script command unloads.
 * In: head, the arena's list head (a guest word of arena_list_heads); value, the payload.
 * Out: nothing.
 * Side effects: records the payload in arena_last_freed_payload, decrements the live-operation counter,
 *   unlinks the 32-byte header, subtracts the size (u32 at header +0x04) from the arena total,
 *   poisons the state marker and frees the block.
 * Confirmed: an ASan run's free log and a release run under lldb named it as the free of
 *   a028ea07.mld at frame 30937 (the development notes, PR #46).
 */
void arena_free_tracked(GuestPtr *head, void *value) {
    ArenaFreeTrackedArenaNode *node;
    int saved_allocator;

    arena_last_freed_payload = value;
    arena_tracked_live_count--;
    if (value == 0) {
        return;
    }

    node = (ArenaFreeTrackedArenaNode *)((char *)value - 0x20);
    if (words_blocks_equal(node->marker_1E, arena_live_marker, 1) != 1) {
        debug_print_compiled_out(arena_free_tracked_message);
    }

    if (node->state_1D != 'M' && node->state_1D != 'R') {
        return;
    }

    if (node->previous_14 == 0) {
        *head = node->next_18;
        if (node->next_18 != 0) {
            ((ArenaFreeTrackedArenaNode *)HOST(node->next_18))->previous_14 = 0;
        }
    } else {
        ((ArenaFreeTrackedArenaNode *)HOST(node->previous_14))->next_18 = node->next_18;
    }
    if (node->next_18 != 0) {
        ((ArenaFreeTrackedArenaNode *)HOST(node->next_18))->previous_14 = node->previous_14;
    }

    arena_byte_total -= node->size_04;
    saved_allocator = heap_current_index;
    if (node->allocator_1F == 1) {
        heap_current_index = arena_heap;
    }
    fn_8025F0DC(&node->state_1D, arena_freed_mark, 2);
    heap_free(heap_current_index, node);
    heap_current_index = saved_allocator;
}

/* --- 0x801E1718: free an allocation of list two --- */

void arena_free_list2(void *value) {
    if (value != 0) {
        if (((u32 *)value)[-4] != 2) {
            debug_print_compiled_out(arena_free_list2_message, value);
        }
        arena_free_tracked(&arena_list_heads[2], value);
        arena_list2_live_count--;
    }
}

/* --- 0x801E1784: free an allocation of list zero --- */

void arena_free_list0(void *value) {
    if (value != 0) {
        if (((u32 *)value)[-4] != 0) {
            debug_print_compiled_out(arena_free_list0_message, value);
        }
        arena_free_tracked(arena_list_heads, value);
    }
}

/* --- 0x801E17E0: free an allocation of list zero (a retail clone of arena_free_list0) --- */

void arena_free_list0_clone(void *value) {
    if (value != 0) {
        if (((u32 *)value)[-4] != 0) {
            debug_print_compiled_out(arena_free_list0_clone_message, value);
        }
        arena_free_tracked(arena_list_heads, value);
    }
}

/* --- 0x801E183C: whether the last stage block lookup allocated one --- */

/*
 * Returns 1 when the last arena_find_or_allocate_stage_block stage-block lookup had to allocate a
 * new block, 0 when the block already existed (stage_block_found = found flag).
 */
int arena_stage_block_was_allocated(void) {
    return !(int)stage_block_found;
}

/* --- 0x801E184C: allocate and link a tracked arena node --- */

/*
 * Departure from the decomp: the 32-byte hidden header before each payload keeps its retail layout, so its
 * value_00, previous_14 and next_18 slots and the list head hold guest addresses
 * (guest.h) instead of pointers, which would move the links past the header on a
 * 64-bit host. Callers across the game read the header words at retail offsets from
 * the payload, and the list heads are the retail words of arena_list_heads.
 * Port rule: preserve retail ABI and data assumptions.
 *
 * Counts the operation, multiplies the size by a nonzero count and rounds it up to
 * 32 bytes, then allocates the header plus payload, switching to or retrying through
 * the alternate allocator and recording the choice in header byte 0x1F. It stores the
 * tag and the live marker, zeroes a counted payload in 32-byte blocks, pushes the node
 * at the head of the list, records its size, adds it to the arena byte total and
 * returns the payload at node + 0x20.
 */

__declspec(section ".sdata2") extern const char arena_allocated_mark[];

void *arena_allocate_node(GuestPtr *head, int tag, u32 count, u32 size) {
    ArenaAllocateNodeArenaNode *node;
    int retry_allocator;
    u32 allocation_size;
    ArenaAllocateNodeArenaNode *allocation;
    int saved_allocator;

    arena_tracked_live_count++;
    if (count != 0) {
        size *= count;
    }
    size = (size + 0x1F) & ~0x1F;

    saved_allocator = heap_current_index;
    if (arena_fallback_heap_active == 1) {
        heap_current_index = arena_heap;
    }

    allocation_size = size + 0x20;
    allocation = heap_allocate_zeroed(heap_current_index, allocation_size);
    if (allocation != 0) {
        node = allocation;
    } else {
        if (arena_fallback_heap_active == 1) {
            arena_fallback_heap_active = 0;
            allocation = heap_allocate_zeroed(heap_current_index, allocation_size);
            arena_fallback_heap_active = 1;
        } else {
            retry_allocator = heap_current_index;

            arena_fallback_heap_active = 1;
            heap_current_index = arena_heap;
            allocation = heap_allocate_zeroed(heap_current_index, allocation_size);
            if (arena_fallback_taken != 1) {
                allocation->allocator_1F = 0;
                if (arena_fallback_heap_active == 1) {
                    allocation->allocator_1F = 1;
                    heap_current_index = retry_allocator;
                }
            }
            arena_fallback_heap_active = 0;
            arena_fallback_taken = 1;
        }
        node = allocation;
    }

    node->tag_0C = tag;
    fn_8025F0DC(node->state_1D, arena_allocated_mark, 2);
    node->value_00 = GUEST((char *)node + 0x20);

    if (count != 0) {
        u32 *cursor = HOST(node->value_00);
        u32 blocks = size >> 5;
        u32 i;
        u32 j;

        for (i = 0; i < blocks; i++) {
            for (j = 0; j < 8; j++) {
                *cursor++ = 0;
            }
        }
    }

    if (*head != 0) {
        ((ArenaAllocateNodeArenaNode *)HOST(*head))->previous_14 = GUEST(node);
    }
    node->previous_14 = 0;
    node->next_18 = *head;
    *head = GUEST(node);
    node->size_04 = size;
    arena_byte_total += size;

    if (arena_fallback_taken == 1) {
        arena_fallback_taken = 0;
    } else {
        node->allocator_1F = 0;
        if (arena_fallback_heap_active == 1) {
            node->allocator_1F = 1;
            heap_current_index = saved_allocator;
        }
    }

    return HOST(node->value_00);
}

/* --- 0x801E1A2C: allocate on list zero with a count --- */

void *arena_allocate_counted_list0(int value, u32 size) {
    u32 *result;

    if (size == 0) {
        size = 0x20;
    }

    result = arena_allocate_node(arena_list_heads, -1, value, size);
    result[-4] = 0;
    return result;
}

/* --- 0x801E1A74: allocate on list zero with a count, the allocator flag set --- */

void *arena_allocate_counted_flagged_list0(int value, u32 size) {
    u32 *result;

    if (size == 0) {
        size = 0x20;
    }

    heap_best_fit = 1;
    result = arena_allocate_node(arena_list_heads, -1, value, size);
    result[-4] = 0;
    heap_best_fit = 0;
    return result;
}

/* --- 0x801E1AC8: find or allocate a keyed stage block in arena list one --- */

/*
 * Departure from the decomp: the three list heads in arena_list_heads are retail 4-byte words and
 * the 32-byte hidden header keeps its retail layout, so the heads and the header's
 * data_00 and next_18 slots hold guest addresses (guest.h) instead of pointers, which
 * would put list one at +0x08 and move the link past the header on a 64-bit host.
 * Port rule: preserve retail ABI and data assumptions.
 *
 * Builds a key from the kind, letter and index and searches list one for it. A found
 * block is returned (or 0 with a diagnostic when its recorded size differs from the
 * rounded request) and stage_block_found is set to 1; otherwise stage_block_found is cleared and
 * a new block is allocated on list one with the key as its tag and header word +0x10
 * set to 1.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

static inline ArenaFindOrAllocateStageBlockNode *find_stage_block(GuestPtr head, u32 key)
{
    ArenaFindOrAllocateStageBlockNode *node = HOST(head);

    if (key + 0x10000 == 0xFFFF) {
        debug_print_compiled_out(stage_block_key_message);
    }
    if (node != 0) {
        do {
            if (key == node->key_0C) {
                return node;
            }
            node = HOST(node->next_18);
        } while (node != 0);
    }
    return 0;
}

void *arena_find_or_allocate_stage_block(int kind_wide, int letter_wide, int index_wide, s32 size)
{
    /* skies: narrowed on entry, as on PowerPC */
    u16 kind = (u16)kind_wide;
    s8 letter = (s8)letter_wide;
    u16 index = (u16)index_wide;
    GuestPtr *slot;
    ArenaFindOrAllocateStageBlockNode *node;
    u32 key;
    void *data;

    if (size == 0) {
        size = 0x20;
    }
    key = ((u32)kind << 21) | (((letter - 'a') & 0x1F) << 16) | index;
    slot = &arena_list_heads[1];
    node = find_stage_block(*slot, key);
    if (node != 0) {
        data = HOST(node->data_00);
        if (((size + 0x1F) & ~0x1F) != node->size_04) {
            debug_print_compiled_out(arena_find_or_allocate_stage_block_message, (u32)kind, letter, index);
            data = 0;
        }
        stage_block_found = 1;
        return data;
    }
    stage_block_found = 0;
    data = arena_allocate_node(slot, key, 0, size);
    *(s32 *)((char *)data - 0x10) = 1;
    return data;
}

/* --- 0x801E1BDC: allocate on list two --- */

u32 *arena_allocate_list2(u32 size) {
    u32 *result;

    if (size == 0) {
        size = 0x20;
    }

    result = arena_allocate_node(&arena_list_heads[2], -1, 0, size);
    result[-4] = 2;
    arena_list2_live_count++;
    return result;
}

/* --- 0x801E1C34: allocate on list zero --- */

void *arena_allocate_list0(u32 size) {
    u32 *result;

    if (size == 0) {
        size = 0x20;
    }

    result = arena_allocate_node(arena_list_heads, -1, 0, size);
    result[-4] = 0;
    return result;
}

/* --- 0x801E1C7C: allocate from the tracked arena --- */

void *arena_allocate_tracked(u32 size) {
    u32 *result;

    if (size == 0) {
        size = 0x20;
    }

    heap_best_fit = 1;
    result = arena_allocate_node(arena_list_heads, -1, 0, size);
    result[-4] = 0;
    heap_best_fit = 0;
    return result;
}

/* --- 0x801E1CCC: free every allocation on arena list one --- */

/*
 * Departure from the decomp: the list heads in arena_list_heads are retail 4-byte words and the
 * 32-byte hidden header keeps its retail layout, so the head and the header's
 * value_00 and next_18 slots hold guest addresses (guest.h). Retail reads them as
 * 4-byte pointers; on a 64-bit host the decomp's node struct would put the link past
 * the header, and the u32 head cannot be cast to a pointer.
 * Port rule: preserve retail ABI and data assumptions.
 *
 * Walks the list from the head word at arena_list_heads +0x04, saving each node's next
 * link before freeing its payload through arena_free_tracked, then clears the head.
 */

void arena_free_all_list1(void) {
    ArenaFreeAllList1Node *next;
    GuestPtr *head = &arena_list_heads[1];
    ArenaFreeAllList1Node *node = HOST(*head);

    while (node != 0) {
        next = HOST(node->next_18);
        arena_free_tracked(head, HOST(node->value_00));
        node = next;
    }
    *head = 0;
}

/* --- 0x801E1D30: free every allocation on arena list zero --- */

/*
 * Departure from the decomp: the list heads in arena_list_heads are retail 4-byte words and the
 * 32-byte hidden header keeps its retail layout, so the head and the header's
 * value_00 and next_18 slots hold guest addresses (guest.h). Retail reads them as
 * 4-byte pointers; on a 64-bit host the decomp's node struct would put the link past
 * the header, and the u32 head cannot be cast to a pointer.
 * Port rule: preserve retail ABI and data assumptions.
 *
 * Walks the list from the head word at arena_list_heads +0x00, saving each node's next
 * link before freeing its payload through arena_free_tracked, then clears the head.
 */

void arena_free_all_list0(void) {
    ArenaFreeAllList1Node *node = HOST(arena_list_heads[0]);

    while (node != 0) {
        ArenaFreeAllList1Node *next = HOST(node->next_18);
        arena_free_tracked(&arena_list_heads[0], HOST(node->value_00));
        node = next;
    }
    arena_list_heads[0] = 0;
    skies_task_list_freed = 1; /* skies: the tasks were on it (task.h) */
}

/* --- 0x801E1D94: free every allocation on arena list zero (a retail clone of arena_free_all_list0) --- */

/*
 * Departure from the decomp: the list heads in arena_list_heads are retail 4-byte words and the
 * 32-byte hidden header keeps its retail layout, so the head and the header's
 * value_00 and next_18 slots hold guest addresses (guest.h). Retail reads them as
 * 4-byte pointers; on a 64-bit host the decomp's node struct would put the link past
 * the header, and the u32 head cannot be cast to a pointer.
 * Port rule: preserve retail ABI and data assumptions.
 *
 * Walks the list from the head word at arena_list_heads +0x00, saving each node's next
 * link before freeing its payload through arena_free_tracked, then clears the head.
 */

void arena_free_all_list0_clone(void) {
    ArenaFreeAllList1Node *node = HOST(arena_list_heads[0]);

    while (node != 0) {
        ArenaFreeAllList1Node *next = HOST(node->next_18);
        arena_free_tracked(&arena_list_heads[0], HOST(node->value_00));
        node = next;
    }
    arena_list_heads[0] = 0;
    skies_task_list_freed = 1; /* skies: the tasks were on it (task.h) */
}

/* --- 0x801E1DF8: move an allocation to another arena list --- */

/*
 * Departure from the decomp: the three list heads in arena_list_heads are retail 4-byte words and the 32-byte hidden
 * header keeps its retail layout, so the heads and the header's item_00, previous_14
 * and next_18 slots hold guest addresses (guest.h) instead of pointers, which would
 * double the heads and move the links past the header on a 64-bit host.
 * Port rule: preserve retail ABI and data assumptions.
 *
 * Searches the lists other than the target for the node whose value is the given
 * payload. It counts a node taken from list two in arena_list2_live_count, unlinks the node,
 * records the target list in header word +0x10 and pushes the node at the head of
 * the target list. A payload found on no other list is left alone.
 */

void arena_move_to_list(u32 list, void *item)
{
    u32 i;
    ArenaMoveToListNode *node;
    GuestPtr *head;

    for (i = 0; i < 3; i++) {
        if (list == i) {
            continue;
        }
        for (node = HOST(arena_list_heads[i]); node != 0; node = HOST(node->next_18)) {
            if (HOST(node->item_00) == item) {
                if (i == 2) {
                    arena_list2_live_count++;
                }
                head = &arena_list_heads[i];
                if (node->previous_14 == 0) {
                    *head = node->next_18;
                    if (node->next_18 != 0) {
                        ((ArenaMoveToListNode *)HOST(node->next_18))->previous_14 = 0;
                    }
                } else {
                    ((ArenaMoveToListNode *)HOST(node->previous_14))->next_18 = node->next_18;
                }
                if (node->next_18 != 0) {
                    ((ArenaMoveToListNode *)HOST(node->next_18))->previous_14 = node->previous_14;
                }
                node->list_10 = list;
                if (arena_list_heads[list] != 0) {
                    ((ArenaMoveToListNode *)HOST(arena_list_heads[list]))->previous_14 = GUEST(node);
                }
                node->previous_14 = 0;
                node->next_18 = arena_list_heads[list];
                arena_list_heads[list] = GUEST(node);
                return;
            }
        }
    }
}

/* --- 0x801E1EE4: clear the list heads at shutdown --- */

/*
 * Shutdown clear of the three arena list heads (arena_list_heads[0..2]) and the
 * arena byte total arena_byte_total; arena_reset is the full reset.
 */
void arena_clear_list_heads(void) {
    int zero = 0;

    arena_list_heads[0] = zero;
    lbl_803476F8 = zero;
    arena_list_heads[1] = zero;
    arena_list_heads[2] = zero;
    lbl_803476F4 = zero;
    arena_byte_total = zero;
}

/* --- 0x801E1F08: reset the arena --- */

/*
 * Full arena reset: list heads, byte total, list-2 live count
 * (arena_list2_live_count) and allocator state heap_best_fit..EC. Called by game_reset_every_system.
 */
void arena_reset(void) {
    int zero = 0;

    arena_list_heads[0] = zero;
    lbl_803476F8 = zero;
    arena_list_heads[1] = zero;
    arena_list_heads[2] = zero;
    lbl_803476F4 = zero;
    arena_byte_total = zero;
    arena_list2_live_count = zero;
    arena_fallback_heap_active = zero;
    arena_fallback_taken = zero;
    heap_best_fit = zero;
}
