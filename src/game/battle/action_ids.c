/*
 * action_ids: animation and action id lookups, and the match group filter..
 */

#include "battle_resource.h"
#include "battle_object.h"
#include "task.h"
#include "guest.h"
#include "battle_files.h"
#include "battle_globals.h"

typedef signed short s16;
typedef signed int s32;
typedef unsigned int u32;
typedef unsigned char u8;
typedef signed char s8;
typedef float f32;

typedef struct MatchEntry {
    s16 unk0;
    s16 unk2;
    char pad4[0xC];
} MatchEntry;

typedef struct MatchNode {
    s16 unk0;
    s16 unk2;
    s16 start;
    s16 end;
    struct MatchNode* child;
    struct MatchNode* next;
} MatchNode;

typedef struct ObjectState {
    char pad0[0xF0];
    u32 flags;
} ObjectState;

typedef struct ObjectInner {
    char pad0[0x4C];
    ObjectState* state;
} ObjectInner;

typedef struct Node {
    s16 first00;
    s16 second02;
    int field04;
    struct Node *next08;
} Node;

typedef struct BattleMatchDispatchWithSelectorsMatchEntry BattleMatchDispatchWithSelectorsMatchEntry;

typedef struct BattleMatchDispatchWithSelectorsMatchNode {
    s16 unk0;
    s16 unk2;
    s16 start;
    s16 end;
    struct BattleMatchDispatchWithSelectorsMatchNode *child;
    struct BattleMatchDispatchWithSelectorsMatchNode *next;
} BattleMatchDispatchWithSelectorsMatchNode;

typedef struct BattleMatchDispatchWithSelectorsObjectState {
    u8 pad0[0x06];
    s16 field_06;
    s16 field_08;
} BattleMatchDispatchWithSelectorsObjectState;

typedef struct BattleMatchDispatchWithSelectorsObjectInner {
    u8 pad0[0x4C];
    BattleMatchDispatchWithSelectorsObjectState *state;
} BattleMatchDispatchWithSelectorsObjectInner;

typedef struct BattleMatchBuildTreeNode {
    s16 unk0;
    s16 unk2;
    s16 unk4;
    s16 unk6;
    struct BattleMatchBuildTreeNode* child;
    struct BattleMatchBuildTreeNode* next;
} BattleMatchBuildTreeNode;

typedef struct BattleMatchListPredicateNode {
    s16 first00;
    s16 second02;
    s16 start04;
    s16 end06;
    struct BattleMatchListPredicateNode *next08;
} BattleMatchListPredicateNode;

typedef struct Entry {
    s16 first00;
    s16 second02;
    char unknown04[8];
    unsigned int payload0C /* guest address: void * */;
} Entry;

typedef struct BattleCommandIsOfferedActor {
    u8 player_id;
    u8 pad_01[0xeb];
    u32 flags_ec;
    u8 pad_f0[0x74];
    f32 speed_164;
} BattleCommandIsOfferedActor;

typedef struct BattleCommandIsOfferedState {
    u8 pad_00[0x4c];
    BattleCommandIsOfferedActor *actor;
} BattleCommandIsOfferedState;

typedef struct BattleMatchDispatchPairEntry {
    s16 first_00;
    s16 second_02;
    u8 pad_04[0x0C];
} BattleMatchDispatchPairEntry;

typedef struct BattleMatchTableFindPayload {
    s16 first;
    s16 pad02;
    s16 second;
} BattleMatchTableFindPayload;

typedef struct BattleMatchTableFindRecord {
    s16 first;
    s16 second;
    char pad04[8];
    unsigned int payload /* guest address: BattleMatchTableFindPayload * */;
} BattleMatchTableFindRecord;

typedef struct BattleActionCollectCandidatesFlags {
    u8 pad0[0x50];
    u32 flags;
} BattleActionCollectCandidatesFlags;

typedef struct BattleActionCollectCandidatesInner {
    u8 pad0[0x38];
    void* field_30;
} BattleActionCollectCandidatesInner;

typedef struct BattleActionCollectCandidatesState {
    u8 pad0[0x10];
    GuestPtr field_10;
    u8 pad14[0x38];
    BattleActionCollectCandidatesFlags* field_4C;
} BattleActionCollectCandidatesState;

typedef struct BattleActionCollectCandidatesEntry {
    int key;
    void* link;
    u8 pad8[0x10];
    int sentinel;
} BattleActionCollectCandidatesEntry;

typedef struct BattleResourceRegisterModelsPayload {
    s16 first;
    u8 pad2[2];
    s16 second;
    u8 pad6[2];
    int id;
} BattleResourceRegisterModelsPayload;

typedef struct BattleResourceLoadCommonTablesEntry {
    u8 data[0x10];
} BattleResourceLoadCommonTablesEntry;

typedef struct BattleResourceLoadCommonTablesResource {
    u8 pad_00[0x10];
    BattleResourceLoadCommonTablesEntry entries_10[1];
} BattleResourceLoadCommonTablesResource;

typedef struct BattleResourceLoadCommonTablesResourcePair {
    void *owner;
    BattleResourceLoadCommonTablesResource *resource;
} BattleResourceLoadCommonTablesResourcePair;

_Static_assert(__builtin_offsetof(BattleActionCollectCandidatesInner, field_30) == __builtin_offsetof(BattleResourceNode, table_38), "BattleResourceNode");
_Static_assert(__builtin_offsetof(BattleActionCollectCandidatesState, field_4C) == 0x50, "the battle state is host +0x50");

extern const char battle_std_path_format[];
extern BattleGlobals battle_state;
extern s32 current_battle_phase;
extern void *battle_debug_root;
extern const char battle_std_path_start[];
extern const char battle_std_path_suffix[];

extern s32 battle_slot_status_bits(int player_id, s32 mask);
extern s8 battle_actor_classify_state_record(BattleCommandIsOfferedActor *actor);
extern int battle_character_action_archive_exists(SkiesTask* owner, s16 second, s16 third);
extern int battle_actor_route_result_flags(SkiesTask* owner, BattleActionCollectCandidatesInner* inner);
extern void battle_character_create_object(s16* input);
extern int battle_actor_route_available(s16 action_wide, s16 slot_wide, SkiesTask* owner);
extern void battle_resource_release_payloads(BattleResourceEntry *entries);
extern void battle_resource_load_table_file(char *path, void *out, int flags);
extern int battle_entry_status_or_create(BattleResourceEntry *entry);
extern s16 records16_count_through_sentinel(BattleResourceEntry *entries);
extern s32 battle_match_dispatch_group3_handler(s32 key, MatchEntry* entry, SkiesTask* context);
extern s32 battle_command_dispatch_group5(s32 key, MatchEntry* entry, SkiesTask* context);
extern int battle_kind_sub_match(int, int, int, int);
extern void battle_string_strip_extension(char *str);
extern int arena_allocate_filled(void ** out, int size, u8 value);
extern void battle_start_character_archive_loader(SkiesTask* owner, s16 first_value_wide, s16 second_value_wide);
extern void* battle_resource_node_find_by_id(int identifier);
extern void battle_stage_node_create_kind5(s16* task);
extern void battle_stage_node_create_kind4(s16* task);
extern void battle_stage_lights_start_from_record(s16* task);
extern void battle_stage_load_entry_records(s16* header);
extern void arena_free_list0_clone(BattleMatchDispatchWithSelectorsMatchNode *node);
extern BattleResourceEntry *arena_allocate_tracked(int size);
extern BattleResourceLoadCommonTablesResource *aram_cache_read_back(s32 resource_index);
extern void fn_8025CB24(char *dst, const char *fmt, ...);
extern void fn_8025F0B0(char *dst, const char *src);
extern void fn_8025F120(char *dst, const char *src);
extern void *memcpy(void *dest, const void *src, u32 count);

s16 battle_action_id_range_group(int value_wide);
s32 battle_match_dispatch_entry_table(void* owner, void* entries);
s32 battle_match_dispatch_entries(SkiesTask* context, MatchEntry* entries, MatchNode* node);
s16 battle_match_dispatch_resource_tables(void *object, int first, int second, void *third, Node *list);
s16 battle_match_dispatch_list_nodes(void *object, int first, int second, void *third, void *list);
int battle_match_dispatch_temporary_selectors(void *owner, int kind, int sub_kind, void *entries);
s32 battle_match_dispatch_with_selectors(SkiesTask *context, int a_wide, int b_wide, BattleMatchDispatchWithSelectorsMatchEntry *entries, BattleMatchDispatchWithSelectorsMatchNode *node, int mode_wide);
BattleMatchBuildTreeNode* battle_match_build_tree(BattleResourceEntry* entries);
void* battle_match_build_node(void* entry, int kind_wide, int sub_kind_wide);
int battle_match_find_next_run(BattleResourceEntry* entries, int kind_wide, int sub_kind_wide, s16* first, s16* second, int start);
int battle_match_list_predicate(Entry *object, int first, int second, int third_wide, int fourth_wide, int kind_wide, BattleMatchListPredicateNode *list);
void battle_match_dispatch_entries_temporary(void* actor, int action_wide, int slot_wide, int kind, int sub_kind, void* entries);
s32 battle_command_is_offered(s32 action, SkiesTask *obj);
void battle_match_set_group_filter(int group_mask_wide);
s32 battle_match_dispatch_pair(void *context, BattleMatchDispatchPairEntry *entries, s32 first, int second_wide);
int battle_match_table_find( BattleMatchTableFindRecord* records, int first, int second, int filterFirst_wide, int filterSecond_wide, int mode_wide, BattleMatchTableFindRecord** out );
int battle_match_table_count( BattleMatchTableFindRecord* records, int first, int second, int filterFirst_wide, int filterSecond_wide );
int battle_record_dispatch_packed_key(int packed_key, s16* record);
void battle_record_dispatch_unless_negative(s16* record);
int battle_action_collect_candidates(SkiesTask* owner, BattleActionCollectCandidatesEntry* entries, int action_wide, int slot_wide);
void battle_resource_register_models( BattleRegistryEntry* entries, int action_wide, int slot_wide, BattleResourceEntry* table );
int battle_resource_register_id(BattleRegistryEntry *entries, int key, int payload);
BattleResourceEntry *battle_resource_unpack_table(BattleResourceEntry *old_entries, BattleResourceEntry *entries, void *owner);
void battle_resource_load_common_tables(void);
void battle_std_table_load(s8 *path_part, const char *suffix_src, void *context);
void battle_resource_free_table(BattleResourceEntry *record);
void battle_resource_attach_dispatch_pair(void *value, BattleStdRecord *record);

/* --- 0x80008274: maps an animation/action id in 0x9E..0xFE to the first id of its range group --- */

/* Maps an animation/action id in 0x9E..0xFE to the first id of its range
   group. Other values are returned unchanged. */
s16 battle_action_id_range_group(int value_wide) { s16 value = (s16)value_wide; /* skies: narrowed on entry, as on PowerPC */
    s16 ranges[23][2] = {
        {0x009e, 0x00a2},
        {0x00a3, 0x00a7},
        {0x00a8, 0x00ac},
        {0x00ad, 0x00b1},
        {0x00b2, 0x00b6},
        {0x00b7, 0x00bb},
        {0x00bc, 0x00c0},
        {0x00c1, 0x00c5},
        {0x00c6, 0x00ca},
        {0x00cb, 0x00cf},
        {0x00d0, 0x00d4},
        {0x00d5, 0x00d9},
        {0x00da, 0x00de},
        {0x00df, 0x00e3},
        {0x00e4, 0x00e8},
        {0x00e9, 0x00ed},
        {0x00ee, 0x00f2},
        {0x00f3, 0x00f6},
        {0x00f7, 0x00f8},
        {0x00f9, 0x00fa},
        {0x00fb, 0x00fc},
        {0x00fd, 0x00fe},
        {-1, -1},
    };
    s32 current = value;

    if (current >= 0x9e) {
        goto scan;
    }
    goto done;

done:
    return value;

scan:
    {
        s16 (*range)[2] = ranges;
        s32 index = 0;

        while ((*range)[0] != -1) {
            if (current >= (*range)[0] && current <= (*range)[1]) {
                return ranges[index][0];
            }
            range++;
            index++;
        }
    }

    return value;
}

/* Matching-only storage: pads the unit's .rodata to the retail 0x60 bytes. */
const s32 battle_action_id_range_group_rodata_padding = 0;

/* --- 0x80008308: runs the battle match dispatch over a whole entry table (no node) --- */

/* Runs the battle match dispatch over a whole entry table (no node). */
s32 battle_match_dispatch_entry_table(void* owner, void* entries) {
    return battle_match_dispatch_entries(owner, entries, 0);
}

/* --- 0x8000832C: dispatch a table of keyed match entries --- */

/* Walks 16-byte match entries (the whole table or one node's range),
   dispatches each accepted (second << 16 | first) key through the
   availability check and keyed callbacks, and counts nonzero results. */
/*
 * battle_match_dispatch_entries: dispatch a table of keyed match entries.
 *
 * Game: walks 16-byte entries, dispatches each accepted packed key and counts those that reported
 *   non-zero.
 * In: context, entries, node.
 * Out: the count.
 * Side effects: as the handlers.
 * Confirmed: the decompiled source, which titles it so; not traced in a run
 */
s32 battle_match_dispatch_entries(SkiesTask* context, MatchEntry* entries, MatchNode* node) {
    MatchEntry* entry;
    s32 count;
    s32 index;

    count = 0;
    index = 0;

    if (node != 0) {
        index = node->start;
    }

    if (entries != 0) {
        entry = &entries[(s16)index];

        while (1) {
            s32 first = entry->unk0;
            s32 second = entry->unk2;
            s32 accept;
            s16 filter;
            ObjectState* state;

            if ((s16)first < 0) {
                break;
            }

            /* Group filter set by battle_match_set_group_filter. */
            filter = battle_state.match_group_filter;
            state = ((ObjectInner *)TASK_SLOT0(context))->state;

            if (filter != 0 && second != filter) {
                switch (first) {
                case 0x36:
                    accept = 1;
                    break;
                default:
                    accept = 0;
                    break;
                }
            } else {
                s32 filter_key;

                /* With actor flag 0x8000, the keys below are rejected. */
                if ((state->flags & 0x8000) == 0) {
                    goto flag_accept;
                }

                filter_key = (second << 16) | first;

                switch (filter_key) {
                case 0x30009:
                case 0x3001F:
                case 0x3002A:
                case 0x30036:
                case 0x3003B:
                case 0x30042:
                case 0x30058:
                    accept = 0;
                    goto accept_done;
                default:
                    break;
                }

flag_accept:
                accept = 1;
            }

accept_done:
            if (accept != 0) {
                s32 found;
                s32 key = (second << 16) | first;

                found = 0;
                /* battle_command_is_offered: battle command availability. */
                if (battle_command_is_offered(key, context) == 0) {
                    found = 0;
                } else {
                    switch (key) {
                    case 0x30007:
                    case 0x30032:
                    case 0x30041:
                    case 0x3004E:
                        break;
                    default:
                        /* Keyed callback table lookup. */
                        found = battle_match_dispatch_group3_handler(key, entry, context);
                        break;
                    }
                }

                if (found == 0) {
                    found = battle_command_dispatch_group5(key, entry, context);
                }

                if (found != 0) {
                    count++;
                }
            }

            entry++;
            index++;

            if (node != 0) {
                if ((s16)index >= node->end) {
                    break;
                }
            }
        }
    }

    return count;
}

/* --- 0x80008530: match-list dispatch over resource tables --- */

/*
 * Departure from the decomp: the third argument is a resource entry table that
 * battle_match_dispatch_entries and battle_match_dispatch_with_selectors dereference, and the decomp passes it through an `int`,
 * which cannot hold a host pointer. It is a `void *` here and in both prototypes;
 * callers pass host pointers (they convert the guest addresses kept in retail slots,
 * such as the battle globals' entry tables at battle_state + 0x0C/+0x10, with HOST()).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008; Decision 0010.
 *
 * A null list returns battle_match_dispatch_with_selectors(object, first, second, table, 0, 0). Otherwise tests
 * each node's selector pair against (first, second) with battle_kind_sub_match, dispatches the
 * matching ones through battle_match_dispatch_entries(object, table, node) and returns the summed s16
 * result.
 */

/*
 * battle_match_dispatch_resource_tables: runs a match list's nodes against a selector pair (battle resource dispatch).
 *
 * Game: not established; it serves the battle's resource entry tables (the battle globals'
 *   battle_state +0x0C/+0x10, converted with HOST() by its callers).
 * In: object, first and second (the selector pair), third (a resource entry table, a host
 *   pointer), list (the match nodes: selector pair at +0x00/+0x02, next at +0x08).
 * Out: the summed s16 results of battle_match_dispatch_entries for the matching nodes, or battle_match_dispatch_with_selectors's result
 *   when the list is null.
 * Side effects: whatever battle_match_dispatch_entries and battle_match_dispatch_with_selectors do with each node.
 * Confirmed: read from code. The table must stay a pointer: the decomp passes it as an int,
 *   which compiles to the same arm64 code but not the same IR, and x64 does not keep an int's
 *   upper half, so this override did not retire (PR #54;
 *   the development notes "Same instructions, not the same code").
 */
s16 battle_match_dispatch_resource_tables(void *object, int first, int second, void *third, Node *list) {
    Node *node = list;
    int value;
    s16 result = 0;

    if (list == 0) {
        return ((s16 (*)(void *, int, int, void *, Node *, int))battle_match_dispatch_with_selectors)(object, first, second, third, 0, 0);
    }

    while (node != 0) {
        if (((int (*)(s16, s16, int, int))battle_kind_sub_match)(node->first00, node->second02, first, second) != 0) {
            if (node != 0) {
                value = (s16)battle_match_dispatch_entries(object, third, node);
            } else {
                value = battle_match_dispatch_entries(object, third, 0);
            }
            result += value;
        }
        node = node->next08;
    }

    return result;
}

/* --- 0x800085EC: dispatch the matching nodes of a match list --- */

/*
 * Departure from the decomp: the third argument is a resource entry table that battle_match_dispatch_with_selectors dereferences, and the
 * decomp passes it through an `int`, which cannot hold a host pointer. It is a `void *`
 * here and in the battle_match_dispatch_with_selectors prototype; callers pass host pointers (they convert the
 * guest addresses kept in retail slots, such as the battle globals' entry tables at
 * battle_state + 0x0C/+0x10, with HOST()). The match list stays a host pointer.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008; Decision 0010.
 *
 * A null list returns battle_match_dispatch_with_selectors(object, first, second, table, 0, 0). Otherwise tests
 * each node's selector pair against (first, second) with battle_kind_sub_match, dispatches the
 * matching ones through battle_match_dispatch_with_selectors with mode 0 and returns the summed s16 result.
 */

s16 battle_match_dispatch_list_nodes(void *object, int first, int second, void *third, void *list) {
    Node *node = list;
    s16 result = 0;

    if (list == 0) {
        return ((s16 (*)(void *, int, int, void *, Node *, int))battle_match_dispatch_with_selectors)(object, first, second, third, 0, 0);
    }

    while (node != 0) {
        if (((int (*)(s16, s16, int, int))battle_kind_sub_match)(node->first00, node->second02, first, second) != 0) {
            result += ((s16 (*)(void *, int, int, void *, Node *, int))battle_match_dispatch_with_selectors)(object, first, second, third, node, 0);
        }
        node = node->next08;
    }

    return result;
}

/* --- 0x80008694: match dispatch under a temporary selector pair, no node --- */

/*
 * Departure from the decomp: the entry table that battle_match_dispatch_with_selectors dereferences is passed through an `int`
 * in the decomp, which cannot hold a host pointer; it is a `void *` here and in the
 * battle_match_dispatch_with_selectors prototype, as the callers (battle_command_timed_actor_selection_task, battle_cut_partner_task) already declare it,
 * and the null node is a null pointer.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0010.
 *
 * Returns battle_match_dispatch_with_selectors(context, a, b, entries, NULL, 0).
 */

/* Match dispatch with a temporary selector pair (a, b), no node, mode 0. */
int battle_match_dispatch_temporary_selectors(void *owner, int kind, int sub_kind, void *entries) {
    return battle_match_dispatch_with_selectors(owner, kind, sub_kind, entries, 0, 0);
}

/* --- 0x800086BC: dispatch match entries under a temporary selector pair --- */

static inline s32 run_match(SkiesTask *context, BattleMatchDispatchWithSelectorsMatchEntry *entries, BattleMatchDispatchWithSelectorsMatchNode *node) {
    if (node != 0) {
        return (s16)battle_match_dispatch_entries(context, entries, node);
    } else {
        return battle_match_dispatch_entries(context, entries, 0);
    }
}

/*
 * battle_match_dispatch_with_selectors: dispatch match entries under a temporary selector pair.
 *
 * Game: sets the object's state pair (+0x06, +0x08) to a and b, runs battle_match_dispatch_entries and restores the
 *   pair.
 * In: as the decompiled source.
 * Out: the count.
 * Side effects: as the handlers.
 * Confirmed: the decompiled source, which titles it so; not traced in a run
 */
s32 battle_match_dispatch_with_selectors(SkiesTask *context, int a_wide, int b_wide, BattleMatchDispatchWithSelectorsMatchEntry *entries, BattleMatchDispatchWithSelectorsMatchNode *node, int mode_wide) { s16 a = (s16)a_wide; s16 b = (s16)b_wide; u8 mode = (u8)mode_wide; /* skies: narrowed on entry, as on PowerPC */
    BattleMatchDispatchWithSelectorsObjectState *state;
    s16 saved_a;
    s16 saved_b;
    s32 result;
    BattleMatchDispatchWithSelectorsMatchNode *list;
    BattleMatchDispatchWithSelectorsMatchNode *cursor;

    if (entries == 0) {
        return 0;
    }
    state = ((BattleMatchDispatchWithSelectorsObjectInner *)TASK_SLOT0(context))->state;
    saved_a = state->field_06;
    saved_b = state->field_08;
    state->field_06 = a;
    state->field_08 = b;
    if (node != 0) {
        result = run_match(context, entries, node);
    } else {
        switch (mode) {
        case 1:
            list = battle_match_build_node(entries, a, b);
            if (list != 0) {
                result = run_match(context, entries, list);
                cursor = list;
                while (cursor != 0) {
                    if (cursor->child == 0) {
                        break;
                    }
                    cursor = cursor->child;
                }
                while (cursor != 0) {
                    list = cursor->next;
                    arena_free_list0_clone(cursor);
                    cursor = list;
                }
            } else {
                result = battle_match_dispatch_entries(context, entries, 0);
            }
            break;
        default:
            result = battle_match_dispatch_entries(context, entries, 0);
            break;
        }
    }
    state->field_06 = saved_a;
    state->field_08 = saved_b;
    return result;
}

/* --- 0x80008800: build the match tree over a resource table --- */

/*
 * Departure from the decomp: the entries keep their retail layout (battle_resource.h, BattleResourceEntry), so the
 * payload whose first halfwords are the key pair is the guest address at +0xC (the host
 * would read a pointer at +0x10 with a 0x18 stride); the tree's nodes are host records
 * private to the match functions (battle_match_dispatch_entries reads them), allocated at their sizeof
 * instead of 0x10.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008; Decision 0010.
 *
 * Splits the table into runs of entries whose payload key pair (payload s16 [0] and
 * [2]) matches (battle_match_find_next_run) and returns a list of nodes {key pair, first, second,
 * forward link, back link}; a table that is null or starts with the terminator returns
 * null.
 */

BattleMatchBuildTreeNode* battle_match_build_tree(BattleResourceEntry* entries) {
    BattleMatchBuildTreeNode* root = 0;
    BattleMatchBuildTreeNode* tail = 0;
    int index;
    s16 first;
    s16 second;
    s16* points;

    if (entries != 0) {
        if (entries->id_00 < 0) {
            return 0;
        }

        points = HOST(entries->payload_0C);
        index = ((int (*)(BattleResourceEntry *, s16, s16, s16 *, s16 *, int))battle_match_find_next_run)(entries, points[0], points[2], &first, &second, 0);

        while ((s16)index != 0) {
            if (root == 0) {
                /* Zeroed allocation; spins forever on failure. */
                arena_allocate_filled((void **)&root, sizeof(BattleMatchBuildTreeNode), 0);
                tail = root;
            } else {
                arena_allocate_filled((void **)&tail->child, sizeof(BattleMatchBuildTreeNode), 0);
                {
                    BattleMatchBuildTreeNode* previous = tail;
                    tail = tail->child;
                    tail->next = previous;
                }
            }

            tail->unk0 = points[0];
            tail->unk2 = points[2];
            tail->unk4 = first;
            tail->unk6 = second;

            {
                int entry_value = entries[(s16)index].id_00;
                if ((s16)entry_value < 0) {
                    break;
                }
            }

            points = HOST(entries[(s16)index].payload_0C);
            index = ((int (*)(BattleResourceEntry *, s16, s16, s16 *, s16 *, int))battle_match_find_next_run)(entries, points[0], points[2], &first, &second, index);
        }

        return root;
    }

    return 0;
}

/* --- 0x80008938: build a single match node for one key pair --- */

/*
 * Departure from the decomp: the node is a host record of the match functions, `{4 x s16; child; next}`
 * as battle_match_build_tree builds it and battle_match_dispatch_entries and battle_match_dispatch_with_selectors read it, 0x18 bytes on the
 * host; the decomp allocated the retail 0x10, which the host's links overrun. It is
 * allocated at its sizeof.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0010.
 *
 * Finds the first run of entries matching (a, b) with battle_match_find_next_run from index 0. On a
 * match it allocates a zeroed node, writes {a, b, first, second} and returns it; a null
 * table or no match returns null.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

/* Builds one run node {a, b, first, second} for the first run of
   entries matching (a, b). Returns null when nothing matches. */
void* battle_match_build_node(void* entry, int kind_wide, int sub_kind_wide) {
    s16 kind = (s16)kind_wide; s16 sub_kind = (s16)sub_kind_wide; /* skies: narrowed on entry, as on PowerPC */
    void* out = 0;
    s16 first;
    s16 second;

    if (entry != 0) {
        if ((s16)((int (*)(void *, s16, s16, s16 *, s16 *, int))battle_match_find_next_run)(entry, kind, sub_kind, &first, &second, 0) != 0) {
            if (arena_allocate_filled(&out, sizeof(MatchNode), 0) != 0) {
                ((s16*)out)[0] = kind;
                ((s16*)out)[1] = sub_kind;
                ((s16*)out)[2] = first;
                ((s16*)out)[3] = second;
                return out;
            } else {
                return 0;
            }
        } else {
            return 0;
        }
    }

    return 0;
}

/* --- 0x800089F0: find the next run of matching entries --- */

/*
 * Departure from the decomp: the
 * entries keep their retail layout (battle_resource.h, BattleResourceEntry), so they are
 * 0x10 bytes and the payload holding the key pair is the guest address at +0xC (the host
 * would read a pointer at +0x10 with a 0x18 stride).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008; Decision 0010.
 *
 * From `start`, finds the first run of entries whose payload key pair (s16 [0] and [2])
 * matches (kind, sub_kind) under battle_kind_sub_match: sets *first and *second and returns the index
 * after the run, or 0 when nothing matches before the terminator.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

int battle_match_find_next_run(BattleResourceEntry* entries, int kind_wide, int sub_kind_wide, s16* first, s16* second, int start) {
    s16 kind = (s16)kind_wide; s16 sub_kind = (s16)sub_kind_wide; /* skies: narrowed on entry, as on PowerPC */
    BattleResourceEntry* entry = &entries[(s16)start];
    int found = 0;
    int index = start;

    *first = start;

    while (1) {
        s16* points;

        if (entry->id_00 < 0) {
            *second = index;
            break;
        }

        points = HOST(entry->payload_0C);
        if (((int (*)(s16, s16, s16, s16))battle_kind_sub_match)(points[0], points[2], kind, sub_kind) != 0) {
            if (found == 0) {
                *first = index;
                found = 1;
            }
        } else if (found == 1) {
            *second = index;
            return index;
        }

        entry++;
        index++;
    }

    return found ? index : 0;
}

/* --- 0x80008AB4: walk an entry list with a kind-selected predicate --- */

/*
 * battle_match_list_predicate: walk an entry list with a kind-selected predicate.
 *
 * Game: with an empty list falls to battle_match_table_find; otherwise tests each node by mode as the decomp
 *   note.
 * In: as the decompiled source.
 * Out: 1 or 0.
 * Side effects: none.
 * Confirmed: read from the decompiled source; not traced in a run
 */
int battle_match_list_predicate(Entry *object, int first, int second, int third_wide, int fourth_wide, int kind_wide, BattleMatchListPredicateNode *list) { s16 third = (s16)third_wide; s16 fourth = (s16)fourth_wide; s8 kind = (s8)kind_wide; /* skies: narrowed on entry, as on PowerPC */
    /* Retail mode 1 forwards slot uninitialised: mode is fixed per call, so no mode 2 scan assigns it first. */
    int mode;
    int result;
    BattleMatchListPredicateNode *node;
    s16 slot;
    Entry *out;

    node = list;
    result = 0;
    if (list == 0) {
        return battle_match_table_find(object, first, second, third, fourth, kind, &out);
    }
    mode = kind;

    for (; node != 0; node = node->next08) {
        switch (mode) {
        case 0:
            if (battle_kind_sub_match(node->first00, node->second02, first, second) != 0) {
                return 1;
            }
            break;
        case 1:
            return battle_match_table_find(object, first, second, third, fourth, slot, &out);
        case 2: {
            result = 0;
            if (battle_kind_sub_match(node->first00, node->second02, first, second) != 0) {
                int end;
                s16 index;

                end = node->end06;

                for (index = node->start04; index < end; index++) {
                    Entry *entry = &object[index];

                    slot = entry->second02;
                    if ((((u32)slot << 16) | entry->first00) == (((u32)fourth << 16) | (s16)third)) {
                        return 1;
                    }
                }
            }
            break;
        }
        }
    }

    return result;
}

/* --- 0x80008C00: run the entry dispatch with a temporary selector pair --- */

/*
 * Departure from the decomp: the battle actor is a task whose slot 0 (its battle object) is at
 * host +0x28, as the host header (task.h) has it, where the decomp reads retail +0x24.
 * The battle object keeps its state as a host pointer at +0x50, where the decomp
 * reads retail +0x4C (battle_object.h). The entry table `entries` is a host pointer,
 * which the decomp carries through an int (callers pass the node's resource table).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009 (task header); Decision 0010.
 *
 * See the comment above the function.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

/* Runs battle_match_dispatch_pair over `entries` while the actor's selector pair
   (state +0x6/+0x8) is temporarily set to (action, slot). */
void battle_match_dispatch_entries_temporary(void* actor, int action_wide, int slot_wide, int kind, int sub_kind, void* entries) {
    s16 action = (s16)action_wide; s16 slot = (s16)slot_wide; /* skies: narrowed on entry, as on PowerPC */
    void* inner = ((SkiesTask*)actor)->slots[0];
    s16* values = (s16*)BATTLE_OBJECT_STATE(inner);
    s16 old6 = values[3];
    s16 old8 = values[4];

    values[3] = action;
    values[4] = slot;
    battle_match_dispatch_pair(actor, entries, kind, sub_kind);
    values[3] = old6;
    values[4] = old8;
}

/* --- 0x80008C68: test whether a battle command id is offered to an actor --- */

/*
 * battle_command_is_offered: test whether a battle command id is offered to an actor.
 *
 * Game: checks the actor's status bits, the battle mode and the owner as the decompiled source.
 * In: key, context.
 * Out: 1 or 0.
 * Side effects: none.
 * Confirmed: the decompiled source, which titles it so; not traced in a run
 */
s32 battle_command_is_offered(s32 action, SkiesTask *obj) {
    BattleCommandIsOfferedActor *actor = ((BattleCommandIsOfferedState *)TASK_SLOT0(obj))->actor;

    if ((s8)actor->player_id >= 12) {
        return 1;
    }
    if (battle_actor_classify_state_record(actor) == 2) {
        switch (action) {
        case 0x3000e:
            return 0;
        }
    }
    if ((actor->flags_ec & 8) != 0) {
        switch (action) {
        case 0x30055:
            return 0;
        }
    }
    if ((actor->flags_ec & 0x100000) != 0) {
        switch (action) {
        case 0x30036:
            return actor->speed_164 > -1.0f;
        case 0x30004:
            return 1;
        case 0x3000e:
            if (battle_debug_root != 0) {
                return 1;
            }
            if (battle_slot_status_bits(actor->player_id, 0x800) != 0) {
                return 0;
            }
            break;
        }
        return 0;
    }
    if (battle_slot_status_bits(actor->player_id, 0x800) != 0 && current_battle_phase != 7) {
        switch (action) {
        case 0x3000e:
            return 0;
        }
    }
    return 1;
}

/* --- 0x80008DE4: sets the global match group filter (battle_state + 0xF0) read by battle_match_dispatch_entries --- */

/* Sets the global match group filter (battle_state + 0xF0) read by
   battle_match_dispatch_entries. */
void battle_match_set_group_filter(int group_mask_wide) { unsigned short group_mask = (unsigned short)group_mask_wide; /* skies: narrowed on entry, as on PowerPC */
    /* Halfword index 0x78 is byte offset 0xF0. */
    ((unsigned short *)&battle_state)[0x78] = group_mask;
}

/* --- 0x80008DF4: dispatch the match entries equal to a pair --- */

/*
 * battle_match_dispatch_pair: dispatch the match entries equal to a pair.
 *
 * Game: for every entry equal to (first, second) asks battle_command_is_offered and resolves the key through the
 *   group-3 and group-5 dispatchers.
 * In: as the decompiled source.
 * Out: as the decompiled source.
 * Side effects: as the handlers.
 * Confirmed: read from the decompiled source; not traced in a run
 */
s32 battle_match_dispatch_pair(void *context, BattleMatchDispatchPairEntry *entries, s32 first, int second_wide)
{ s16 second = (s16)second_wide; /* skies: narrowed on entry, as on PowerPC */
    s16 target;
    s32 found;
    BattleMatchDispatchPairEntry *entry;
    u32 key;
    s16 id;
    s16 kind;
    s32 count;

    count = 0;
    if (entries != 0) {
        entry = entries;
        target = first;
        for (;;) {
            id = entry->first_00;
            kind = entry->second_02;
            if (id < 0) {
                break;
            }
            if (id == target && kind == second) {
                key = (kind << 16) | id;
                found = 0;
                if (battle_command_is_offered(key, context) == 0) {
                    found = 0;
                } else {
                    switch (key) {
                    case 0x30007:
                    case 0x30032:
                    case 0x30041:
                    case 0x3004E:
                        break;
                    default:
                        found = battle_match_dispatch_group3_handler(key, entry, context);
                        break;
                    }
                }
                if (found == 0) {
                    found = battle_command_dispatch_group5(key, entry, context);
                }
                if (found != 0) {
                    count++;
                }
            }
            entry++;
        }
    }
    return count;
}

/* --- 0x80008F08: find the first matching entry of a pair table --- */

/*
 * battle_match_table_find: find the first matching entry of a pair table.
 *
 * Game: matches by packed key, by the kind and sub predicate, or both.
 * In: as the decompiled source.
 * Out: as the decompiled source.
 * Side effects: none.
 * Confirmed: read from the decompiled source; not traced in a run
 */
int battle_match_table_find(
    BattleMatchTableFindRecord* records,
    int first,
    int second,
    int filterFirst_wide,
    int filterSecond_wide,
    int mode_wide,
    BattleMatchTableFindRecord** out
) { s16 filterFirst = (s16)filterFirst_wide; s16 filterSecond = (s16)filterSecond_wide; s8 mode = (s8)mode_wide; /* skies: narrowed on entry, as on PowerPC */
    BattleMatchTableFindRecord* record;
    int localMode;
    BattleMatchTableFindPayload* payload;
    u32 filterKey;
    u32 recordKey;
    int matched = 0;
    s16 index;

    if (records != 0) {
        localMode = mode;
        record = records;
        filterKey = (filterSecond << 16) | (s16)filterFirst;
        index = 0;

        while (1) {
            s16 recordFirst = record->first;
            s16 recordSecond = record->second;

            if (recordFirst < 0) {
                break;
            }

            payload = ((BattleMatchTableFindPayload *)skies_host_address(record->payload));
            switch (localMode) {
            case 0:
                if (battle_kind_sub_match(
                        payload->first,
                        payload->second,
                        first,
                        second
                    ) != 0) {
                    matched = 1;
                }
                break;
            case 1:
                recordKey = (recordSecond << 16) | recordFirst;
                if (recordKey == filterKey) {
                    matched = 1;
                }
                break;
            case 2:
                if (battle_kind_sub_match(
                        payload->first,
                        payload->second,
                        first,
                        second
                    ) != 0) {
                    recordKey = (recordSecond << 16) | recordFirst;
                    if (recordKey == filterKey) {
                        matched = 1;
                    }
                }
                break;
            }

            if (matched != 0) {
                *out = records + index;
                return 1;
            }

            record++;
            index++;
        }
    }

    return 0;
}

/* --- 0x80009030: count the matching entries of a pair table --- */

/*
 * battle_match_table_count: count the matching entries of a pair table.
 *
 * Game: uses each entry's payload pair as the kind and sub predicate input.
 * In: as the decompiled source.
 * Out: the count.
 * Side effects: none.
 * Confirmed: read from the decompiled source; not traced in a run
 */
int battle_match_table_count(
    BattleMatchTableFindRecord* records,
    int first,
    int second,
    int filterFirst_wide,
    int filterSecond_wide
) { s16 filterFirst = (s16)filterFirst_wide; s16 filterSecond = (s16)filterSecond_wide; /* skies: narrowed on entry, as on PowerPC */
    BattleMatchTableFindRecord* record;
    unsigned int filterKey;
    int count = 0;
    int filterEnabled = 0;

    if (filterFirst >= 0) {
        if (filterSecond >= 0) {
            filterEnabled = 1;
        }
    }

    if (records != 0) {
        record = records;
        filterKey = (filterSecond << 16) | (s16)filterFirst;

        while (1) {
            s16 recordFirst = record->first;
            s16 recordSecond = record->second;

            if (recordFirst < 0) {
                break;
            }

            if (battle_kind_sub_match(
                    ((BattleMatchTableFindPayload *)skies_host_address(record->payload))->first,
                    ((BattleMatchTableFindPayload *)skies_host_address(record->payload))->second,
                    first,
                    second
                ) != 0) {
                unsigned int key = (recordSecond << 16) | recordFirst;

                switch (key) {
                case 0x30041:
                    break;
                default:
                    if (filterEnabled == 0 || key == filterKey) {
                        count++;
                    }
                    break;
                }
            }

            record++;
        }
    }

    return count;
}

/* --- 0x800090F8: dispatches a packed record key to its handler --- */

/* Dispatches a packed record key to its handler. Returns 0 for
   unknown keys. */
int battle_record_dispatch_packed_key(int packed_key, s16* record) {
    int ret = 1;

    switch (packed_key) {
    case 0:
        battle_stage_load_entry_records(record);
        break;
    case 1:
        battle_stage_lights_start_from_record(record);
        break;
    case 2:
        battle_stage_node_create_kind4(record);
        break;
    case 3:
        battle_stage_node_create_kind5(record);
        break;
    /* Key 4 is accepted with no action. */
    case 4:
        break;
    case 0x10000:
        battle_character_create_object(record);
        break;
    default:
        ret = 0;
        break;
    }

    return ret;
}

/* --- 0x800091A4: dispatches a record by its packed (second << 16 | first) key unless the first halfword is negative --- */

/* Dispatches a record by its packed (second << 16 | first) key unless
   the first halfword is negative. */
void battle_record_dispatch_unless_negative(s16* record) {
    s16 first = record[0];
    s16 second = record[1];

    if (first >= 0) {
        battle_record_dispatch_packed_key((second << 16) | first, record);
    }
}

/* --- 0x800091E0: collect the candidate records for an action --- */

/*
 * Departure from the decomp: the battle globals battle_state keep their retail layout
 * (src/game/include/battle_globals.h). The decomp reads them as a `void *` table, so its
 * indexes 3 and 4 meant retail +0x0C and +0x10 but read
 * host +0x18/+0x20; they are 32-bit guest addresses (guest.h) of the damage.std and
 * common.std entry tables, read as a GuestPtr table at the same indexes and converted
 * with HOST(). The battle object's first 0x4C bytes keep the retail model reference
 * (decision 0010), so its model node at +0x10 is a guest address too; its state pointer
 * is at host +0x50. The registry entries keep the view the decomp declares. The model
 * node is the host BattleResourceNode (battle_resource.h): its name (retail +0x0C) is
 * at host +0x10 and its resource table (retail +0x30) at host +0x38.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008; Decision 0010.
 *
 * Clears the list, flags the actor 0x800000 while battle_actor_route_result_flags fails, and collects the
 * records for (action, slot) from the model's table (kind 0x1D also slot + 300), then,
 * for a valid actor, from the common.std and damage.std tables (+100), and kind 0x15
 * when battle_actor_route_available allows. Returns 1 when records exist, the actor is valid and
 * battle_character_action_archive_exists declines; when it accepts, starts battle_start_character_archive_loader and links each record to
 * itself.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

/* battle_state as 32-bit words: [3] is retail +0x0C, [4] retail +0x10. */

/* Rebuilds the candidate record list for (action, slot) from the owner's
   and global descriptor tables. Returns 1 only when records exist, the
   state check passes and battle_character_action_archive_exists declines; otherwise returns 0. */
int battle_action_collect_candidates(SkiesTask* owner, BattleActionCollectCandidatesEntry* entries, int action_wide, int slot_wide) {
    s16 action = (s16)action_wide; s16 slot = (s16)slot_wide; /* skies: narrowed on entry, as on PowerPC */
    BattleActionCollectCandidatesState* state = ((BattleActionCollectCandidatesState *)TASK_SLOT0(owner));
    BattleActionCollectCandidatesInner* inner = (BattleActionCollectCandidatesInner*)HOST(state->field_10);
    void* table = inner->field_30;
    BattleActionCollectCandidatesFlags* flags = state->field_4C;
    int has_state;
    s16 count = 0;
    BattleActionCollectCandidatesEntry* entry;

    entries->key = -1;
    has_state = battle_actor_route_result_flags(owner, inner);

    if (has_state == 0) {
        /* Flag 0x800000 is set while battle_actor_route_result_flags fails. */
        flags->flags |= 0x800000;
    } else {
        flags->flags &= ~0x800000;
    }

    ((void (*)(BattleActionCollectCandidatesEntry *, s16, s16, void *))battle_resource_register_models)(entries, action, slot, table);

    switch (action) {
    case 0x1D:
        /* Kind 0x1D also collects value + 300. */
        ((void (*)(BattleActionCollectCandidatesEntry *, s16, s16, void *))battle_resource_register_models)(entries, action, (s16)(slot + 0x12C), table);
        break;
    }

    if (has_state != 0) {
        ((void (*)(BattleActionCollectCandidatesEntry *, s16, s16, void *))battle_resource_register_models)(entries, action, slot, HOST(((GuestPtr *)&battle_state)[4]));
    }

    if (has_state != 0) {
        ((void (*)(BattleActionCollectCandidatesEntry *, s16, s16, void *))battle_resource_register_models)(entries, action, slot, HOST(((GuestPtr *)&battle_state)[3]));
        ((void (*)(BattleActionCollectCandidatesEntry *, s16, s16, void *))battle_resource_register_models)(entries, action, (s16)(slot + 0x64), HOST(((GuestPtr *)&battle_state)[3]));
    }

    if (battle_actor_route_available(action, slot, owner) != 0) {
        ((void (*)(BattleActionCollectCandidatesEntry *, s16, s16, void *))battle_resource_register_models)(entries, 0x15, -1, HOST(((GuestPtr *)&battle_state)[4]));
    }

    entry = entries;
    while (entry->key > 0) {
        count++;
        entry++;
    }

    if (count == 0) {
        return 0;
    }

    if (has_state == 0) {
        return 0;
    }

    has_state = battle_character_action_archive_exists(owner, action, slot);
    if (has_state != 0) {
        battle_start_character_archive_loader(owner, action, slot);
    }

    if (has_state != 0) {
        entry = entries;
        while (entry->key > 0) {
            /* Marks each record with its own +0x4 address. */
            entry->link = &entry->link;
            entry++;
        }
        return 0;
    }

    return 1;
}

/* --- 0x800093C0: register the models a resource table's commands name --- */

/*
 * Departure from the decomp: the registry holds the host entries of battle_resource.h, walked at
 * their host stride (the decomp's pointer-free view has the retail 0x1C), and the
 * resource table keeps its retail layout (BattleResourceEntry), so each command's
 * payload is the guest address at +0xC (the host would read a pointer at +0x10 with a
 * 0x18 stride). The table comes from battle_action_collect_candidates as a host pointer.
 * Port rule: preserve retail ABI and data assumptions;
 * "Recovered 2026-09-27 (batch 11)" (battle_resource_register_id's terminator; the same scan);
 * Decision 0008; Decision 0010.
 *
 * For each group-3 entry of `table` whose payload names a model (+0x08, nonzero) and
 * whose key pair (+0x00, +0x04) matches (action, slot) under battle_kind_sub_match: unless the id is
 * a 99xxxxx one or battle_resource_node_find_by_id finds its model loaded, appends the id to the registry
 * (no payload, owner -1, then the terminator) when it is not listed and fewer than 128
 * entries are in use.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

void battle_resource_register_models(
    BattleRegistryEntry* entries,
    int action_wide,
    int slot_wide,
    BattleResourceEntry* table
) {
    s16 action = (s16)action_wide; s16 slot = (s16)slot_wide; /* skies: narrowed on entry, as on PowerPC */
    BattleResourceEntry* descriptor;
    BattleRegistryEntry* current;
    s16 index = 0;
    s16 first;
    s16 kind;
    int is_special;
    int id;

    if (table == 0) {
        goto done;
    } else {
        descriptor = table;

    loop_top:
        first = descriptor->id_00;
        kind = descriptor->kind_02;
        if (first < 0) {
            goto done;
        }

        switch (kind) {
        case 3:
            goto kind_body;
        default:
            goto next_descriptor;
        }

    kind_body:
        {
            BattleResourceRegisterModelsPayload* payload;

            payload = HOST(descriptor->payload_0C);
            if (payload->id == 0) {
                goto next_descriptor;
            }

            if (((int (*)(s16, s16, s16, s16))battle_kind_sub_match)(action, slot, payload->first, payload->second) == 0) {
                goto next_descriptor;
            }

            id = payload->id;
            switch (id / 100000) {
            case 99:
                is_special = 0;
                break;
            default:
                is_special = 1;
                break;
            }

            if (is_special != 0) {
                index = 0;
                if (battle_resource_node_find_by_id(id) == 0) {
                    goto scan_start;
                } else {
                    goto next_descriptor;
                }

                goto scan_check;

            scan_next:
                if (id == current->key_00) {
                    goto next_descriptor;
                }

                index++;
                current++;
                if (index >= 0x80) {
                    goto next_descriptor;
                }

            scan_check:
                if (current->key_00 > 0) {
                    goto scan_next;
                }

                current = &entries[index];
                current->key_00 = id;
                current->payload_08 = 0;
                current->owner_20 = -1;
                entries[index + 1].key_00 = -1;
            } else {
                goto next_descriptor;
            }
        }

    next_descriptor:
        descriptor++;
        goto loop_top;
        goto done;

    done:
        return;
    }

scan_start:
    current = entries;
    goto scan_check;
}

/* --- 0x80009500: register a resource id in the registry --- */

/*
 * Departure from the decomp: the
 * registry holds the host entries of battle_resource.h, which the decomp's view
 * (`{int key; int unk4; u8 pad8[0x10]; void *payload}`) does not match on the host; the
 * value stored at retail +0x18 is an owner id (battle_register_character_models, battle_cupil_models_register pass s32 keys,
 * battle_e99_resources_register an s32 cast to a pointer, battle_register_character_models -1), so it is an int. The terminator
 * after entry 0x7F lands in the registry's 0x81st entry (battle_resource_allocate_lists sizes it so).
 * porting rules: "Recovered 2026-09-27 (batch 11)" (battle_resource_register_id: the terminator at
 * index + 1); "ABI and data assumptions to preserve now";
 * Decision 0010.
 *
 * Returns 0 when battle_resource_node_find_by_id already finds the id's model loaded, when an entry has this
 * key, or when 128 entries are in use. Otherwise the first free entry takes the key, no
 * payload and the owner, the next entry becomes the terminator, and 1 is returned.
 */

int battle_resource_register_id(BattleRegistryEntry *entries, int key, int payload) {
    BattleRegistryEntry *current;
    s16 index = 0;

    if (battle_resource_node_find_by_id(key) != 0) {
        return 0;
    }

    current = entries;
    while (current->key_00 > 0) {
        if (key == current->key_00) {
            return 0;
        }
        index++;
        current++;
        if (index >= 0x80) {
            return 0;
        }
    }

    entries[index].key_00 = key;
    entries[index].payload_08 = 0;
    entries[index].owner_20 = payload;
    /* Terminator after the new record; the registry has 0x81 entries. */
    entries[index + 1].key_00 = -1;
    return 1;
}

/* --- 0x800095D0: unpack a resource table from ARAM --- */

/*
 * Departure from the decomp: the table
 * is put into host byte order first (battle_files.h; plan section 5.3), here where the
 * fresh ARAM copy of damage.std / common.std (battle_resource_load_common_tables, banks 5 and 6) arrives, and
 * the entries keep their retail layout (battle_resource.h, BattleResourceEntry): the
 * +0xC word is a file-relative offset in the source and the guest address of the new
 * payload (battle_command_allocate_payload / battle_command_allocate_payload_second store it) in the copy, read with HOST().
 * porting rules: "Recovered 2026-09-27 (batch 11)" (battle_resource_unpack_table: record +0xC holds an
 * offset or a pointer in a u32); "ABI and data assumptions to preserve now" (see
 * the development notes); Decision 0008; Decision 0010.
 *
 * Releases the old table's payloads (battle_resource_release_payloads) and the old table. Counts the source
 * entries up to and including the terminator (records16_count_through_sentinel), allocates a table of that
 * many 16-byte entries, copies each entry, allocates its payload by key
 * (battle_entry_status_or_create: battle_command_allocate_payload, then battle_command_allocate_payload_second) and copies the payload bytes from the
 * source. Frees the source block (`owner` when given, else `entries`) and returns the
 * new table.
 */

BattleResourceEntry *battle_resource_unpack_table(BattleResourceEntry *old_entries, BattleResourceEntry *entries, void *owner) {
    BattleResourceEntry *src;
    BattleResourceEntry *dst;
    BattleResourceEntry *out;
    s16 count;
    s16 index;
    u32 length;

    /* The table runs to the end of its block: the owner's, less the header before it. */
    length = 0;
    if (owner != 0 && battle_block_length(owner) > (u32)((u8 *)entries - (u8 *)owner)) {
        length = battle_block_length(owner) - (u32)((u8 *)entries - (u8 *)owner);
    } else if (owner == 0) {
        length = battle_block_length(entries);
    }
    skies_battle_entries_to_host(entries, length);

    if (old_entries != 0) {
        battle_resource_release_payloads(old_entries);
        arena_free_list0_clone(old_entries);
    }

    count = records16_count_through_sentinel(entries);
    out = arena_allocate_tracked(count * 0x10);

    dst = out;
    src = entries;
    index = 0;
    while (index < count) {
        *dst = *src;

        if (battle_entry_status_or_create(dst) != 0) {
            /* The source +0xC is a file-relative offset; the destination +0xC is the new payload. */
            memcpy(HOST(dst->payload_0C), (u8 *)entries + src->payload_0C, dst->size_08);
        }

        src++;
        dst++;
        index++;
    }

    if (owner != 0) {
        arena_free_list0_clone(owner);
    } else {
        arena_free_list0_clone(entries);
    }

    return out;
}

/* --- 0x800096BC: load the damage.std and common.std resource tables from ARAM --- */

/*
 * Departure from the decomp: the battle globals battle_state keep their retail layout
 * (src/game/include/battle_globals.h), so the two entry tables at +0x0C/+0x10 and their match
 * trees at +0x180/+0x184 are guest addresses (guest.h); declared as pointers they moved
 * the trees to host +0x190. They are converted at each use; the loaders and the tree
 * builder take host pointers.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008; Decision 0010.
 *
 * Reads ARAM resource 5, rebuilds the entry table at +0x0C from it (battle_resource_unpack_table, which
 * releases the old table) and builds its match tree at +0x180 (battle_match_build_tree); then the
 * same for resource 6 into +0x10 and +0x184.
 */

void battle_resource_load_common_tables(void) {
    BattleResourceLoadCommonTablesResourcePair pair;

    pair.owner = aram_cache_read_back(5);
    pair.resource = pair.owner;
    battle_state.damage_entries = GUEST(((BattleResourceLoadCommonTablesEntry * (*)(BattleResourceLoadCommonTablesEntry *, BattleResourceLoadCommonTablesEntry *, void *, BattleResourceLoadCommonTablesResource *))battle_resource_unpack_table)(
        (BattleResourceLoadCommonTablesEntry *)HOST(battle_state.damage_entries),
        pair.resource->entries_10,
        pair.owner,
        pair.resource));
    battle_state.damage_match_tree = GUEST(((void * (*)(BattleResourceLoadCommonTablesEntry *))battle_match_build_tree)((BattleResourceLoadCommonTablesEntry *)HOST(battle_state.damage_entries)));

    pair.owner = aram_cache_read_back(6);
    pair.resource = pair.owner;
    battle_state.common_entries = GUEST(((BattleResourceLoadCommonTablesEntry * (*)(BattleResourceLoadCommonTablesEntry *, BattleResourceLoadCommonTablesEntry *, void *, BattleResourceLoadCommonTablesResource *))battle_resource_unpack_table)(
        (BattleResourceLoadCommonTablesEntry *)HOST(battle_state.common_entries),
        pair.resource->entries_10,
        pair.owner,
        pair.resource));
    battle_state.common_match_tree = GUEST(((void * (*)(BattleResourceLoadCommonTablesEntry *))battle_match_build_tree)((BattleResourceLoadCommonTablesEntry *)HOST(battle_state.common_entries)));
}

/* --- 0x80009750: build a .STD path and load its entry table --- */

/* Builds "/<path><suffix>.STD" (or "<path><suffix>.STD" for an absolute
   path), with the suffix cut at its first '.', and loads that table
   through battle_resource_load_table_file in merge mode. */
/*
 * battle_std_table_load: build a .STD path and load its entry table.
 *
 * Game: strips the suffix at the first dot, composes the path and calls
 *   battle_resource_load_table_file(path, arg, 1).
 * In: path part, suffix source, argument.
 * Out: none.
 * Side effects: loads a file.
 * Confirmed: the decompiled source, which titles it so; not traced in a run
 */
void battle_std_table_load(s8 *path_part, const char *suffix_src, void *context) {
    char suffix[0x40];
    char path[0x80];

    fn_8025F120(suffix, suffix_src);
    battle_string_strip_extension(suffix);

    if (path_part[0] != '/') {
        /* battle_std_path_start = "/", battle_std_path_suffix = ".STD". */
        fn_8025F120(path, battle_std_path_start);
        fn_8025F0B0(path, (const char *)path_part);
        fn_8025F0B0(path, suffix);
        fn_8025F0B0(path, battle_std_path_suffix);
    } else {
        /* "%s%s.STD" */
        fn_8025CB24(path, battle_std_path_format, path_part, suffix);
    }

    battle_resource_load_table_file(path, context, 1);
}

/* --- 0x80009800: free a resource table --- */

/*
 * Departure from the decomp: the entries keep
 * their retail layout (battle_resource.h, BattleResourceEntry), so the payload is the
 * guest address at +0xC instead of a pointer, which the host would read at +0x10 with
 * a 0x18 stride.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008; Decision 0010.
 *
 * Frees every entry's payload (+0xC, when set) up to the negative-id terminator, then
 * the table.
 */

void battle_resource_free_table(BattleResourceEntry *record) {
    BattleResourceEntry *current = record;

    for (;;) {
        if (current->id_00 < 0) {
            break;
        }
        if (current->payload_0C != 0) {
            arena_free_list0_clone(HOST(current->payload_0C));
        }
        current++;
    }

    arena_free_list0_clone(record);
}

/* --- 0x80009860: attach the dispatch pair to a .std record --- */

/*
 * Departure from the decomp: the record keeps its retail layout (battle_resource.h, BattleStdRecord; it becomes
 * entry 0 of the node's resource table), so the value at +0x04 is a guest address
 * instead of a pointer, which the host would store at +0x08 over the record count. The
 * callers pass a BattleStdCall they allocated in MEM1, where retail passes a stack
 * address.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008; Decision 0010.
 *
 * Stores `value` in the record unless the record's first halfword is negative.
 */

void battle_resource_attach_dispatch_pair(void *value, BattleStdRecord *record) {
    if (record->key_lo_00 < 0) {
        return;
    }

    record->call_04 = GUEST(value);
}
