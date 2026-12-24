/*
 * The menu screens' shared objects at their retail layouts (decision 0012): the
 * screen table menu_screen_table, the 0xC0-byte node payload and its draw state at +0x74.
 * Port rule: preserve retail ABI and data assumptions; Decision 0008 (guest
 * addresses) and Decision 0009 (task header).
 *
 * - A menu node is a payload-less task (task_set_task, task.h) whose slot 0 (host +0x28)
 *   holds its payload, a 0xC0-byte heap block (arena_allocate_tracked(0xC0) in the 29 creators
 *   field_menu_create_node_32 .. field_menu_create_member_nodes). The creators and the helpers fill it by retail offset;
 *   the readers' views declared 8-byte pointers at +0x7C/+0x80/+0x94 .. +0xBC, which put
 *   +0xBC at host 0xC0..0xE0, past the block. It keeps retail layout:
 *     +0x00 s32 mode, +0x04 s32 node id (the creators' table index),
 *     +0x08 the box record (0x6C bytes of floats and counters: panel_record_step, panel_record_update_corners,
 *           panel_record_set_position), no addresses,
 *     +0x74 the draw state (MenuDraw, 0x48 bytes),
 *     +0xBC the kind's own record (a heap block, or 0), a guest address.
 * - The draw state is set up by label_node_setup_style's helpers, party_panel_setup_typed_state, party_panel_setup_state_by_variant,
 *   command_row_setup_three_layer_state, ship_status_setup_state_by_mode, ship_status_setup_line_state and the others; menu_draw_state_allocate_layers allocates its three
 *   layers. +0x08 and +0x0C are the draw mode and render-state flags that the kinds pass
 *   to sprite_group_draw_quads_state2_default/sprite_group_emit_menu_fourth (the decomp declares some as `void *`): 32-bit scalars.
 *   Each layer has a word array and a pair array (heap blocks, guest addresses) and a
 *   count; a word holds the guest address of a sprite group (sprite_file_find_group's result,
 *   sprite.h), as does +0x44.
 * - The screen table menu_screen_table (0x360 bytes of .bss) is read by about 200 units at
 *   retail offsets through three incompatible views: raw byte offsets (`lbl + 0xD8`),
 *   pointer arrays indexed by retail word (`lbl[0x99]`, host 8 bytes per word) and
 *   structs with the nodes at +0x10 (host 8 bytes per node). It keeps retail layout
 *   (config/data_layouts.json): +0x00/+0x04/+0x08 are the party descriptor (field_menu_fill_party_descriptor:
 *   the member indices game_progress + 0x328, the ship game_progress + 0x1568 and the
 *   record party_derived_stats + 0x2DC), +0x0C the party count, +0x10 + 4 * id node `id`, and
 *   +0x2F4 .. +0x35F the screens' state words (scalars). The descriptor and node words are
 *   guest addresses.
 */

#ifndef SKIES_OVERRIDE_MENU_PAYLOAD_H
#define SKIES_OVERRIDE_MENU_PAYLOAD_H

#include "guest.h"
#include "task.h"
#include "panel_record.h"

/* menu_screen_table: node `id` is retail +0x10 + 4 * id; word k of the table is retail +4k. */
#define MENU_NODE_COUNT 0xB9

typedef struct MenuScreen {
    GuestPtr members_00;            /* s8 party member indices */
    GuestPtr ship_04;               /* the ship record */
    GuestPtr record_08;             /* the party record */
    signed char count_0C;           /* party member count */
    unsigned char pad_0D[3];
    GuestPtr nodes_10[MENU_NODE_COUNT]; /* SkiesTask *, by node id */
    unsigned char state_2F4[0x360 - 0x2F4]; /* the screens' state words */
} MenuScreen;

_Static_assert(__builtin_offsetof(MenuScreen, count_0C) == 0x0C, "the party count is retail +0x0C");
_Static_assert(__builtin_offsetof(MenuScreen, nodes_10) == 0x10, "node 0 is retail +0x10");
_Static_assert(__builtin_offsetof(MenuScreen, state_2F4) == 0x2F4, "the state words start at retail +0x2F4");
_Static_assert(sizeof(MenuScreen) == 0x360, "menu_screen_table keeps its retail 0x360 bytes");

extern MenuScreen menu_screen_table;

/* The table as the decomp's raw views address it: retail byte offsets. */
#define MENU_BYTES ((unsigned char *)&menu_screen_table)
/* Word k (retail +4k), as the decomp's pointer-array views index it (`menu_screen_table[k]`). */
#define MENU_WORD(k) (((GuestPtr *)(void *)&menu_screen_table)[k])
/* The address word at retail byte offset `offset`, as a host pointer. */
#define MENU_AT(offset) HOST(*(GuestPtr *)(void *)(MENU_BYTES + (offset)))
/* Node `id` (retail +0x10 + 4 * id). */
#define MENU_NODE(id) ((SkiesTask *)HOST(menu_screen_table.nodes_10[id]))

/* Where a layer's sprite group sits, from the window's top-right corner
   (menu_node_draw_sprite_layers adds it to panel.top_right_x/y). */
typedef struct MenuPair {
    float x;
    float y;
} MenuPair;

/* One layer of a draw state: `count` sprite groups and their offsets. */
typedef struct MenuLayer {
    GuestPtr groups;                /* u32[count]: guest addresses of sprite groups */
    GuestPtr offsets;               /* MenuPair[count] */
    signed char count;
    unsigned char pad_09[3];
} MenuLayer;

/* The draw state at payload +0x74 (menu_draw_state_allocate_layers names the layers first,
   third, second). menu_node_draw_sprite_layers draws the group at the window's bottom-right
   corner, then the third layer, the first and the second, 10 depth units apart from depth. */
typedef struct MenuDraw {
    float depth;                    /* the text and sprite depth (z) the node draws at */
    float auxiliary_04;
    unsigned int mode;              /* payload +0x7C, sprite_group_draw_quads_state2_default's mode */
    unsigned int render_flags;      /* payload +0x80, ORed into the draw context's render state */
    float field_10;
    float field_14;
    float alpha;                 /* alpha + alpha_offset is the alpha the sprites draw with */
    float alpha_offset;
    MenuLayer first;                /* payload +0x94 */
    MenuLayer third;                /* payload +0xA0 */
    MenuLayer second;               /* payload +0xAC */
    GuestPtr group;                 /* payload +0xB8: a sprite group */
} MenuDraw;

typedef struct MenuPayload {
    int shown;                      /* +0x00: 1 while the node draws (its callback draws only then) */
    int id;                         /* +0x04: the node's index in menu_screen_table */
    PanelRecord panel;              /* +0x08: the window's animation (panel_record.h) */
    MenuDraw draw;                  /* +0x74: the draw state */
    GuestPtr kind_data;             /* +0xBC: the kind's own record (a heap block, or 0) */
} MenuPayload;

_Static_assert(sizeof(MenuLayer) == 0x0C, "a draw layer is 0x0C bytes");
_Static_assert(__builtin_offsetof(MenuDraw, mode) == 0x08, "the draw mode is retail +0x08");
_Static_assert(__builtin_offsetof(MenuDraw, first) == 0x20, "the first layer is retail +0x20");
_Static_assert(__builtin_offsetof(MenuDraw, third) == 0x2C, "the third layer is retail +0x2C");
_Static_assert(__builtin_offsetof(MenuDraw, second) == 0x38, "the second layer is retail +0x38");
_Static_assert(__builtin_offsetof(MenuDraw, group) == 0x44, "the draw group is retail +0x44");
_Static_assert(sizeof(MenuDraw) == 0x48, "the draw state keeps its retail 0x48 bytes");
_Static_assert(__builtin_offsetof(MenuPayload, draw) == 0x74, "the draw state is payload +0x74");
_Static_assert(__builtin_offsetof(MenuPayload, kind_data) == 0xBC, "the kind's record is payload +0xBC");
_Static_assert(sizeof(MenuPayload) == 0xC0, "the menu payload keeps its retail 0xC0 bytes");

/* A node's payload: its task's slot 0 (retail +0x24, host +0x28). */
#define MENU_PAYLOAD(node) ((MenuPayload *)((SkiesTask *)(void *)(node))->slots[0])
/* The same, as the bytes the decomp read it by (retail offsets). */
#define MENU_PAYLOAD_BYTES(node) ((unsigned char *)((SkiesTask *)(void *)(node))->slots[0])

#endif
