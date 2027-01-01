/*
 * message_window: the dialog box.
 *
 * One task (message_window_task_step, made by message_window_create_task) owns the window. The field posts it
 * "kind 5" messages: text to show, a list to choose from, or fade timings. The text is
 * parsed into a list of nodes (runs of characters, and control nodes for the backslash
 * codes: pauses, the speaker's name, colours, sizes, the end of a page). The task shows
 * the nodes a few characters at a time, waits for the confirm button, scrolls, and
 * fades the window in and out; message_window_draw draws it each frame through the text queue
 * (text.h).
 *
 * The functions are in retail address order (0x8010B258 to 0x8010D4F4) and still carry
 * their address names. A comment that begins "Override for" says what the port changed
 * from the decomp's source.
 */

#include "guest.h"
#include "task.h"
#include "text.h"
#include "pad_record.h"
#include "coloured_vertex.h"
#include "../../features/dialogue/auto_advance.h"

typedef signed short s16;
typedef signed int s32;
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef float f32;
typedef signed char s8;

/*
 * One node of the window's text: a run of characters in one style, or a control node
 * (flags_14 nonzero). A host object: its two links are host pointers, so its fields sit
 * 8 bytes later than their retail offsets, which the names keep.
 */
typedef struct MessageNode {
    struct MessageNode *next_00;
    u32 *owner_04;        /* the posted object's status word: set to 1 when its text starts, 2 when it ends */
    u32 color_08;         /* 0xAARRGGBB */
    f32 scale_x_0C;
    f32 scale_y_10;
    u16 flags_14;         /* 0: text. 0x40 pause, 0x80 end, 0x100/0x800 box shape, 0x200 page, 0x400 speaker,
                             0x1000 no skip, 0x2000/0x4000 first and last node of a message */
    s16 size_16;          /* a text node's per-character delay; a pause node's frames */
    s16 span_18;          /* characters in the run */
    u8 text_1A[2];
} MessageNode;

_Static_assert(__builtin_offsetof(MessageNode, color_08) == 0x10, "the colour follows two host pointers");
_Static_assert(__builtin_offsetof(MessageNode, span_18) == 0x20, "span at host +0x20");
_Static_assert(__builtin_offsetof(MessageNode, text_1A) == 0x22, "text at host +0x22");

/*
 * The window's state: the 0xB8-byte block in the task's slot 0. A host object from
 * +0x40 on (the node list's head and tail are host pointers, which moves what follows
 * them); before that its retail layout, with the selection object as a guest address.
 */
typedef struct MessageWindow {
    u16 flags_00;         /* 1 box, 2 text, 4 speaker's name, 8 marker, 0x10 selection or timed, 0x20 skip, ... */
    s16 phase_02;
    f32 fade_04;          /* 0..1: the window's fade */
    f32 text_fade_08;     /* 0..1: the text's fade while a page scrolls away */
    u32 box_color_0C;     /* 0xAARRGGBB; default 0xA00A0A0A */
    s16 x_10;
    s16 y_12;
    s16 fade_in_14;       /* frames */
    s16 fade_out_16;      /* frames */
    u16 angle_18;         /* the marker's pulse */
    s16 timer_1A;
    s16 selection_1C;
    s16 drawn_selection_1E;
    s16 selections_20;
    s16 selection_delay_22;
    GuestPtr selection_object_24;
    f32 highlight_28;
    f32 highlight_step_2C;
    s16 x_offset_30;
    s16 y_offset_32;
    u8 pad_34[2];
    s16 total_36;         /* characters and control nodes queued */
    s16 cursor_38;        /* how many of them are shown */
    s16 delay_3A;
    s16 size_3C;          /* the size_16 new nodes get */
    s16 count_3E;         /* nodes in the list */
    MessageNode *head_40;
    MessageNode *tail_44;
    u32 color_48;         /* the colour, and the scales, new nodes get */
    f32 scale_x_4C;
    f32 scale_y_50;
    u16 name_length_54;
    char name_56[0x30];   /* the speaker's name */
} MessageWindow;

_Static_assert(__builtin_offsetof(MessageWindow, cursor_38) == 0x38, "the cursor is at +0x38");
_Static_assert(__builtin_offsetof(MessageWindow, head_40) == 0x40, "the node list is at +0x40");
_Static_assert(__builtin_offsetof(MessageWindow, color_48) == 0x50, "colour at host +0x50");
_Static_assert(__builtin_offsetof(MessageWindow, name_length_54) == 0x5C &&
                   __builtin_offsetof(MessageWindow, name_56) == 0x5E,
               "the speaker's name at host +0x5C/+0x5E, after the node list's host pointers");

/* A record of the field message queue (retail layout): its kind and the posted object. */
typedef struct MessageEvent {
    u8 pad_00[8];
    u32 type_08;
    GuestPtr payload_0C;
} MessageEvent;

_Static_assert(sizeof(MessageEvent) == 0x10, "a queue record is 0x10 bytes");

/* A posted kind-5 object (retail layout). */
typedef struct MessagePayload {
    u8 pad_00[8];
    u32 field_08;         /* status 0: the text (a guest address); status 1: the number of choices, then the choice */
    GuestPtr text_0C;     /* status 1: the text */
} MessagePayload;

/* Where the parser is in a message's text. */
typedef struct MessageCursor {
    u8 *cursor_00;
} MessageCursor;

/* The render-state record draw_context_copy_current fills and draw_context_push applies. */
typedef struct RenderState {
    u32 words[10];
} RenderState;

typedef struct GameRuntime {
    char pad_00[0x84];
    u32 flags_84;
} GameRuntime;

/* A controller's buttons and sticks, as this source reads them. */
typedef struct PadSticks {
    char pad_00[0x02];
    s8 field_02;
    s8 field_03;
    char pad_04[0x08];
} PadSticks;

/* The window to draw this frame (each step of the task sets it; message_window_draw takes it),
 * and a copy of the task's state for message_window_is_showing. */
extern MessageWindow *message_window_to_draw;
extern void *skies_events_window_block; /* src/devtools/events.c */
extern s16 dialog_window_state;
extern void *window_task_layer;            /* the layer the window's task is made under */
extern GameRuntime event_flag_bits;
extern PadSticks pad_button_hold_frames[];
extern s32 active_pad_index;              /* the controller in use */
extern const s8 text_backslash_codes[];       /* the letters of the backslash codes */
extern const char message_window_take_posted_message1[];
extern const char message_window_take_posted_message2[];
extern const char message_window_task_step_text[];

extern void *field_record_find_lowest(s32 kind, s32 id);
extern void draw_context_copy_current(RenderState *state);
extern void draw_context_push(RenderState *state);
extern void draw_context_pop(s32 destination);
extern f32 screen_depth_map_range(f32 value);
extern void debug_print_compiled_out(const char *format, ...);
extern void arena_free_list0_clone(void *allocation);
extern void *arena_allocate_tracked(s32 size);
extern void sound_effect_play(s32 priority, s32 index_wide, s32 variant_wide);
extern void task_call_callback(SkiesTask *task);
extern SkiesTask *task_create_after_parent(SkiesTask *parent, void *callback);
extern u32 fn_8025A1A4(f32 value);
extern void primitive_coloured_strip_2d(ColouredVertex *vertices, s32 count, s32 mode);
extern f32 angle_sine_16bit(s32 angle);
extern void render_set_blend_side(s32 side, s32 kind);
extern void *memcpy(void *destination, const void *source, u32 length);

/* --lip-sync (src/features/dialogue/lip_sync.c, docs/lip-sync.md): a port addition. */
extern int skies_lip_sync_enabled;
extern void skies_lip_sync_note(const char *speaker, int talking, unsigned int character);

/* --dialogue-log (src/features/dialogue/dialogue_log.cpp, docs/dialogue-log.md): a port addition. */
extern int skies_dialogue_log_enabled(void);
extern int skies_pad_replaying(void);

/*
 * skies: language (decision 0046). The European executable puts the dialogue box 24 pixels
 * higher: y 0x160 where the US puts 0x178, in its message_window_free_nodes (0x8010BDF0),
 * message_window_apply_control_node (0x8010C748) and message_window_reset_state (0x8010DABC).
 * Its lines run longer and often take four lines, which at the US height sit on the box's
 * bottom edge and the continue marker (a French run against Dolphin, 2026-12-14).
 */
extern int skies_language_text_encoding(void);
#define MESSAGE_WINDOW_LOW_Y (skies_language_text_encoding() != 0 ? 0x160 : 0x178)
/* Only the text moves: the European executable adds the 24 pixels back to the continue
 * marker (60.0 + y becomes 84.0 + y, its draw_continue_marker 0x8010CFDC) and to the
 * backdrop's height (128.0 becomes 152.0, its draw_backdrop 0x8010D1A0), so the marker and
 * the dark band's bottom edge stay where the US ones are. */
#define MESSAGE_WINDOW_MARKER_Y (skies_language_text_encoding() != 0 ? 84.0f : 60.0f)
#define MESSAGE_WINDOW_BACKDROP_HEIGHT (skies_language_text_encoding() != 0 ? 152.0f : 128.0f)
/*
 * skies: language (decision 0048). The Japanese executable starts the lower dialogue box's
 * text at x 0x44 where the US starts it at 0x20 (its message_window_free_nodes 0x8010B76C,
 * message_window_apply_control_node 0x8010C0C4, message_window_reset_state 0x8010D438), types
 * a character every 2 frames where the US types one a frame (the same three, its
 * message_window_parse_message 0x8010BBB8 in its three default restores, and
 * message_window_show_up_to 0x8010C28C), and draws the choice highlight 0x1F8 wide where the
 * US draws it 0x240 (its message_window_draw_selection_bar 0x8010C3E4), to end where the
 * box does with the text moved right. Two smaller differences stay US: the speaker-name copy
 * (JP 0x14 bytes, US 0x30) and the block message_window_create_task allocates for the window
 * (JP 0x80 bytes, US 0xB8, the window's state with its speaker-name buffer at +0x56): the US
 * sizes hold the Japanese ones.
 */
extern int skies_language_japanese(void);
#define MESSAGE_WINDOW_LOW_X (skies_language_japanese() ? 0x44 : 0x20)
#define MESSAGE_WINDOW_DELAY (skies_language_japanese() ? 2 : 1)
#define MESSAGE_WINDOW_SELECTION_WIDTH (skies_language_japanese() ? 0x1F8 : 0x240)
extern void skies_dialogue_log_begin(int choice);
extern void skies_dialogue_log_speaker(const char *name);
extern void skies_dialogue_log_text(const char *text);
extern void skies_dialogue_log_end(void);
static void dialogue_log_note(MessageWindow *state, s32 choice);

s32 message_window_take_posted(MessageWindow *state, MessageEvent *event);
u32 message_window_read_character(MessageCursor *state);
s16 message_window_drop_shown_nodes(void *state, s32 amount);
void message_window_free_nodes(MessageWindow *state);
MessageNode *message_window_append_text_node(void *state, s32 length);
u32 message_window_parse_colour(MessageCursor *state);
s32 message_window_parse_number(MessageCursor *state);
void message_window_parse_speaker(MessageWindow *state, MessageCursor *cursor);
void message_window_parse_message(MessageWindow *state, u8 *text);
void message_window_apply_control_node(MessageWindow *state, MessageNode *node);
u16 message_window_show_up_to(MessageWindow *state, int count_wide);
void message_window_highlight_line(MessageNode *node, s32 slots, int amount_wide);
void message_window_draw_selection_bar(f32 alpha, MessageWindow *object);
void message_window_draw_text(f32 alpha, s32 x, s32 y, MessageNode *text, int limit_wide);
void message_window_draw_fading_rect(u32 color, f32 x, f32 y, f32 width, f32 height, f32 depth);
void message_window_draw_filled_rect(u32 color, f32 x, f32 y, f32 width, f32 height, f32 depth);
void message_window_draw_continue_marker(MessageWindow *marker, f32 fade);
void message_window_draw_backdrop(MessageWindow *state, f32 alpha);
s32 message_window_state_move_selection(MessageWindow *window);
s32 message_window_state_wait(MessageWindow *object);
s32 message_window_state_reveal_text(MessageWindow *object);
int message_window_reset_state(MessageWindow *state);
void message_window_task_step(SkiesTask *object);

/* --- 0x8010B258: take one posted message --- */

/*
 * Override for src/matching/fn_8010B258.c (message window: take one kind-5 message):
 * the field message queue field_message_queue keeps its retail 0x10-byte records of four
 * u32 words, so the posted object at +0x0C is a guest address (guest.h), as
 * script_command_post_object posts it, instead of a pointer that would make the record 0x18 bytes
 * on a 64-bit host. The kind-5 objects keep their retail layout (0x0C bytes for
 * status 0, 0x10 for status 1), so the text a status-0 object carries at +0x08 and a
 * status-1 object at +0x0C is a guest address too, as the producers (script_cmd_sennin,
 * script_cmd_message_payload and their siblings, route_object_message_transition) store it; the decomp passes the +0x08
 * word to message_window_parse_message through a cast that truncates a host pointer. The disabled
 * diagnostics (debug_print_compiled_out does nothing) get the raw word. The window state keeps the
 * selection object at +0x24 as a guest address too: an 8-byte pointer there moved the
 * cursor onto the node list head at +0x40, where the window's other units have it.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * Status 0 queues a text node and an end node for the object's text (message_window_append_text_node,
 * message_window_parse_message), raises flag 2, moves the cursor to the first stop and returns 3.
 * Status 1 queues the selection text, seeds the selection (count from +0x08, which
 * it clears) and returns 6. Statuses 2 and 3 store the object's +0x04 halfword and
 * return 2 or 7 when the window is in the matching phase, else -1. Allocation
 * failures log and return 8.
 */

s32 message_window_take_posted(MessageWindow *state, MessageEvent *event) {
    MessageNode *node;
    MessagePayload *payload;
    s32 result = 8;
    s32 type = (s32)(event->type_08 >> 16);

    switch (type) {
    case 0:
        payload = (MessagePayload *)HOST(event->payload_0C);
        if (payload == 0) {
            break;
        }
        node = message_window_append_text_node(state, 0);
        if (node != 0) {
            node->flags_14 |= 0x2000;
            state->total_36++;
        }
        if (node != 0) {
            node->owner_04 = (u32 *)payload;
            message_window_parse_message(state, HOST(payload->field_08));

            node = message_window_append_text_node(state, 0);
            if (node != 0) {
                node->flags_14 |= 0x4000;
                state->total_36++;
            }
            if (node != 0) {
                node->owner_04 = (u32 *)payload;
                state->flags_00 |= 2;
                if (state->cursor_38 == 0) {
                    while (message_window_show_up_to(state, (s16)(state->cursor_38 + 1)) != 0) {
                        state->cursor_38++;
                    }
                }
                switch (state->phase_02) {
                case 0:
                    state->phase_02 = 1;
                    break;
                case 1:
                    state->phase_02 = 1;
                    break;
                default:
                    break;
                }
                if (skies_dialogue_log_enabled()) {
                    dialogue_log_note(state, 0); /* skies: --dialogue-log, a port addition */
                }
                result = 3;
            } else {
                debug_print_compiled_out(message_window_take_posted_message1, payload->field_08);
            }
        } else {
            debug_print_compiled_out(message_window_take_posted_message2, payload->field_08);
        }
        break;

    case 1:
        payload = (MessagePayload *)HOST(event->payload_0C);
        if (payload == 0) {
            break;
        }
        node = message_window_append_text_node(state, 0);
        if (node != 0) {
            node->flags_14 |= 0x2000;
            state->total_36++;
        }
        if (node != 0) {
            node->owner_04 = (u32 *)payload;
            message_window_parse_message(state, HOST(payload->text_0C));

            node = message_window_append_text_node(state, 0);
            if (node != 0) {
                node->flags_14 |= 0x4000;
                state->total_36++;
            }
            if (node != 0) {
                message_window_highlight_line(state->head_40, 0, (s16)(state->total_36 - 1));
                state->selections_20 = (s16)payload->field_08;
                state->selection_1C = 0;
                state->drawn_selection_1E = -1;
                state->selection_object_24 = GUEST(payload);
                state->selection_delay_22 = 15;
                payload->field_08 = 0;
                node->owner_04 = (u32 *)payload;
                do {
                    state->cursor_38++;
                    message_window_show_up_to(state, state->cursor_38);
                } while (state->total_36 - 1 > state->cursor_38);
                state->flags_00 |= 0x10;
                state->flags_00 &= (u16)~8;
                if (skies_dialogue_log_enabled()) {
                    dialogue_log_note(state, 1); /* skies: --dialogue-log, a port addition */
                }
                result = 6;
            } else {
                debug_print_compiled_out(message_window_take_posted_message1, payload->field_08);
            }
        } else {
            debug_print_compiled_out(message_window_take_posted_message2, payload->field_08);
        }
        break;

    case 2:
        payload = (MessagePayload *)HOST(event->payload_0C);
        state->fade_in_14 = (s16)*(u32 *)((u8 *)payload + 4);
        if ((state->flags_00 & 1) == 0 && 0.0f == state->fade_04) {
            result = 2;
        } else {
            result = -1;
        }
        break;

    case 3:
        payload = (MessagePayload *)HOST(event->payload_0C);
        state->fade_out_16 = (s16)*(u32 *)((u8 *)payload + 4);
        if ((state->flags_00 & 1) != 0 && 1.0f == state->fade_04) {
            result = 7;
        } else {
            result = -1;
        }
        break;
    }

    return result;
}

/*
 * dialogue_log_note (port; --dialogue-log, docs/dialogue-log.md).
 * Game: none; the message the window has just taken, as the log's lines.
 * In: state (the window, its node list just extended by message_window_take_posted), choice
 *   (1 for a selection box). The message runs from the list's last message-start node
 *   (flags 0x2000) to its end node (0x4000): text nodes (flags 0) hold their characters, a
 *   speaker node (0x400) the name, a page node (0x200) ends a page.
 * Out: none.
 * Side effects: none in the game; hands the nodes' text to the log (dialogue_log.cpp).
 * Confirmed: Mac runs, 2026-12-13 (docs/dialogue-log.md).
 */
static void dialogue_log_note(MessageWindow *state, s32 choice)
{
    MessageNode *node;
    MessageNode *start = 0;

    for (node = state->head_40; node != 0; node = node->next_00) {
        if ((node->flags_14 & 0x2000) != 0) {
            start = node;
        }
    }
    if (start == 0) {
        return;
    }
    skies_dialogue_log_begin(choice);
    for (node = start->next_00; node != 0 && (node->flags_14 & 0x4000) == 0; node = node->next_00) {
        if (node->flags_14 == 0) {
            skies_dialogue_log_text((const char *)node->text_1A);
        } else if ((node->flags_14 & 0x400) != 0) {
            skies_dialogue_log_speaker(node->span_18 != 0 ? (const char *)node->text_1A : "");
        } else if ((node->flags_14 & 0x200) != 0) {
            skies_dialogue_log_text("\n");
        }
    }
    skies_dialogue_log_end();
}

/* --- 0x8010B5AC: read one character or backslash code --- */

u32 message_window_read_character(MessageCursor *state) {
    u16 value;
    u16 code;
    u16 next;
    u8 *saved;
    u32 i;

    value = text_read_character_code(&state->cursor_00);
    if (value == 0x5C) {
        saved = state->cursor_00;
        code = text_read_character_code(&state->cursor_00);
        if (code == 0x6E) {
            return 10;
        }

        for (i = 0; i < 11; i++) {
            if (text_backslash_codes[i] == code) {
                return 0x80000000 | i;
            }
        }

        if (code == 0x77) {
            next = text_read_character_code(&state->cursor_00);
            if (next == 0x63) {
                return 0x8000000B;
            }
            if (next == 0x6F) {
                return 0x8000000C;
            }
        }

        state->cursor_00 = saved;
        return 0x5C;
    } else {
        return value;
    }
}

/* --- 0x8010B68C: drop shown nodes from the head of the list --- */

typedef struct MessageWindowFrom36 {
    s16 field_36;
    s16 field_38;
    s16 field_3A;
    s16 field_3C;
    s16 count_3E;
} MessageWindowFrom36;

#define WINDOW_FROM_36(state) ((MessageWindowFrom36 *)((u8 *)(state) + 0x36))

typedef struct MessageWindowFrom40 {
    MessageNode *head_40;
    MessageNode *tail_44;
} MessageWindowFrom40;

#define WINDOW_FROM_40(state) ((MessageWindowFrom40 *)((u8 *)(state) + 0x40))

s16 message_window_drop_shown_nodes(void *state, s32 amount) {
    MessageNode *node;
    MessageNode *current;
    s32 remaining;

    remaining = amount;
    if (WINDOW_FROM_36(state)->count_3E != 0) {
        node = WINDOW_FROM_40(state)->head_40;
        while (node != 0 && (s16)remaining > 0) {
            current = node;
            node = current->next_00;
            if (current->flags_14 != 0) {
                if (current->owner_04 != 0) {
                    if (*(u32 *)current->owner_04 == 1) {
                        *(u32 *)current->owner_04 = 2;
                    }
                }
                remaining--;
                WINDOW_FROM_36(state)->count_3E--;
                arena_free_list0_clone(current);
            } else if ((s16)remaining >= current->span_18) {
                remaining -= current->span_18;
                WINDOW_FROM_36(state)->count_3E--;
                arena_free_list0_clone(current);
            } else {
                node = current;
                break;
            }
        }
        WINDOW_FROM_40(state)->head_40 = node;
    }
    WINDOW_FROM_36(state)->field_36 -= (s16)(amount - remaining);
    return amount - remaining;
}

/* --- 0x8010B78C: free the nodes and reset the window --- */

/*
 * message_window_free_nodes: frees the window's text nodes and resets it.
 *
 * Game: clears the dialogue box between messages.
 * In: state, the window.
 * Out: nothing.
 * Side effects: frees every node; resets the counters, the typing delay (MESSAGE_WINDOW_DELAY)
 *   and the lower box's position (MESSAGE_WINDOW_LOW_X, MESSAGE_WINDOW_LOW_Y).
 * Confirmed: read from code; the Japanese values from its 0x8010B76C (decision 0048).
 */

void message_window_free_nodes(MessageWindow *state) {
    MessageNode *node;
    MessageNode *current;

    if (state->count_3E != 0) {
        node = state->head_40;
        while (node != 0) {
            current = node;
            node = current->next_00;
            if (current->owner_04 != 0) {
                if (*current->owner_04 == 1) {
                    *current->owner_04 = 2;
                }
            }
            arena_free_list0_clone(current);
        }
        state->count_3E = 0;
        state->tail_44 = 0;
        state->head_40 = 0;
    }
    state->color_48 = 0xFFC0C0C0;
    state->size_3C = MESSAGE_WINDOW_DELAY;
    state->scale_x_4C = 1.0f;
    state->scale_y_50 = 1.0f;
    state->flags_00 = 0;
    state->x_10 = MESSAGE_WINDOW_LOW_X;
    state->y_12 = MESSAGE_WINDOW_LOW_Y;
    state->phase_02 = 0;
    state->fade_in_14 = 10;
    state->fade_out_16 = 10;
    state->x_offset_30 = 0;
    state->y_offset_32 = -24;
    state->fade_04 = 0.0f;
    state->total_36 = 0;
    state->cursor_38 = 0;
    state->name_56[0] = 0;
    state->name_length_54 = 0;
    state->delay_3A = 0;
}

/* --- 0x8010B88C: append a text node to the message window --- */

/*
 * Override for src/matching/fn_8010B88C.c (append a text node to the message window):
 * the node is a host object that every unit of the window describes the same way,
 * with host pointers for its two links and the text after the header (message_window_parse_message and
 * message_window_parse_speaker write it at text_1A). Retail sizes it as its 0x1A-byte header plus the
 * text, rounded to 4; the host header is 8 bytes longer, so the size grows by the
 * difference and the text keeps its room. The window state's list tail is read where
 * the window's other units put it on the host (head +0x40, tail +0x48, colour +0x50).
 * Port rule: preserve retail ABI and data assumptions.
 *
 * Allocates a node for `length` text bytes, copies the window's colour, scale and
 * line settings into it, clears its flags, span and links and appends it to the
 * window's list (+0x40 head, +0x44 tail, +0x3E count). Returns the node, or 0.
 */

typedef struct MessageWindowFrom38 {
    u8 pad_38[4];
    s16 field_3C;
    s16 field_3E;
    MessageNode *head_40;
    MessageNode *tail_44;
    u32 color_48;
    f32 field_4C;
    f32 field_50;
} MessageWindowFrom38;

/* Based at +0x38 so the list pointers land where the window's other units have them
 * on the host (head +0x40, tail +0x48, colour +0x50); based at +0x3C, the pointers'
 * alignment moved them 4 bytes later. */
#define WINDOW_FROM_38(state) ((MessageWindowFrom38 *)((u8 *)(state) + 0x38))

MessageNode *message_window_append_text_node(void *state, s32 length) {
    MessageNode *node;
    s32 size;

    length--;
    if (length < 0) {
        length = 0;
    }
    /* Retail's node is a 0x1A-byte header and the text; the host header is larger. */
    size = ((length + 31) / 4) * 4 - 0x1A + (s32)__builtin_offsetof(MessageNode, text_1A);
    node = arena_allocate_tracked(size);
    if (node != 0) {
        node->color_08 = WINDOW_FROM_38(state)->color_48;
        node->scale_x_0C = WINDOW_FROM_38(state)->field_4C;
        node->scale_y_10 = WINDOW_FROM_38(state)->field_50;
        node->size_16 = WINDOW_FROM_38(state)->field_3C;
        node->flags_14 = 0;
        node->span_18 = 0;
        node->next_00 = 0;
        node->owner_04 = 0;

        if (WINDOW_FROM_38(state)->field_3E != 0) {
            WINDOW_FROM_38(state)->tail_44->next_00 = node;
            WINDOW_FROM_38(state)->tail_44 = node;
        } else {
            WINDOW_FROM_38(state)->tail_44 = node;
            WINDOW_FROM_38(state)->head_40 = node;
        }
        WINDOW_FROM_38(state)->field_3E++;
    }
    return node;
}

/* --- 0x8010B940: parse a colour argument --- */

u32 message_window_parse_colour(MessageCursor *state) {
    u8 *saved;
    u16 code;
    u32 color;
    u8 component;

    saved = state->cursor_00;
    code = text_read_character_code(&state->cursor_00);
    if (code == '(') {
        color = 0;
        component = 0;
        do {
            code = text_read_character_code(&state->cursor_00);
            if (code == ')') {
                if (saved + 2 == state->cursor_00) {
                    color = 0xFFC0C0C0;
                } else {
                    color <<= 8;
                    color |= 0xFF000000 | component;
                }
                return color;
            }
            if (code == ',') {
                color <<= 8;
                color |= component;
                component = 0;
            } else if (code < '0' || code > '9') {
                break;
            } else {
                component = component * 10 + (u8)(code - '0');
            }
        } while (code != 0);
    }

    state->cursor_00 = saved;
    return 0;
}

/* --- 0x8010BA34: parse a number argument --- */

s32 message_window_parse_number(MessageCursor *state) {
    u8 *saved;
    u16 code;
    s32 value;

    saved = state->cursor_00;
    code = text_read_character_code(&state->cursor_00);
    if (code == '(') {
        value = 0;
        do {
            code = text_read_character_code(&state->cursor_00);
            if (code == ')') {
                if (saved + 2 == state->cursor_00) {
                    value = -1;
                }
                return value;
            }
            if (code < '0' || code > '9') {
                break;
            }
            value = (code - '0') + value * 10;
        } while (code != 0);
    }

    state->cursor_00 = saved;
    return -2;
}

/* --- 0x8010BAE0: parse the speaker's name --- */

void message_window_parse_speaker(MessageWindow *state, MessageCursor *cursor) {
    u8 *saved;
    u16 code;
    int length;
    s16 count;
    MessageNode *node;

    saved = cursor->cursor_00;
    code = text_read_character_code(&cursor->cursor_00);
    if (code == '(') {
        count = 0;
        length = 0;
        do {
            code = text_read_character_code(&cursor->cursor_00);
            if (code == ')') {
                node = message_window_append_text_node(state, length);
                if (node == 0) {
                    return;
                }
                if (length != 0) {
                    memcpy(node->text_1A, saved + 1, length);
                    node->text_1A[length] = 0;
                }
                node->span_18 = count;
                node->scale_x_0C = 1.0f;
                node->scale_y_10 = 1.0f;
                node->flags_14 = 0x400;
                state->total_36++;
                return;
            }
            if (code >= 0x100) {
                length += 2;
                count++;
            } else if (code >= 0x20) {
                length++;
                count++;
            } else {
                length++;
            }
        } while (code != 0);
    }
    cursor->cursor_00 = saved;
}

/* --- 0x8010BBD8: parse a message into nodes --- */

/* Reuses the open tail node when it is still a plain text node, else opens a new one. */
static inline MessageNode *message_window_parse_message_open(MessageWindow *state)
{
    MessageNode *node;

    if (state->count_3E != 0) {
        node = state->tail_44;
        if ((node->flags_14 & ~0x900) != 0 && !(node->flags_14 & 0x400) && node->owner_04 == 0) {
            return node;
        }
        return message_window_append_text_node(state, 0);
    }
    return message_window_append_text_node(state, 0);
}

void message_window_parse_message(MessageWindow *state, u8 *text)
{
    MessageCursor cursor;
    u8 *start;
    u8 *end;
    s32 count;
    s32 chars;
    u32 code;
    MessageNode *node;
    s32 value;
    u32 color;

    cursor.cursor_00 = text;
    do {
        start = cursor.cursor_00;
        count = 0;
        chars = 0;
        do {
            end = cursor.cursor_00;
            code = message_window_read_character(&cursor);
            if (!(code & 0x80000000) && code != 0) {
                if (code >= 0x100) {
                count += 2;
                chars++;
            } else if (code >= 0x20) {
                count++;
                chars++;
            } else {
                node = message_window_append_text_node(state, count + 1);
                if (node != 0) {
                    node->span_18 = chars;
                    memcpy(node->text_1A, start, end - start);
                    node->text_1A[count] = code;
                    node->text_1A[count + 1] = 0;
                    state->total_36 += chars;
                }
                break;
                }
            } else {
                if (count != 0) {
                    node = message_window_append_text_node(state, count);
                    if (node != 0) {
                        node->span_18 = chars;
                        memcpy(node->text_1A, start, count);
                        node->text_1A[count] = 0;
                        state->total_36 += chars;
                    }
                }
                if (code == 0) {
                    break;
                }
                switch (code ^ 0x80000000) {
                case 0:
                    node = message_window_parse_message_open(state);
                    if (node != 0) {
                        node->flags_14 |= 0x40;
                        state->total_36++;
                    }
                    value = message_window_parse_number(&cursor);
                    if (node != 0) {
                        node->size_16 = (value < 0) ? 0x14 : value;
                    }
                    state->scale_x_4C = 1.0f;
                    state->scale_y_50 = 1.0f;
                    break;
                case 1:
                    state->scale_x_4C = 2.0f;
                    state->scale_y_50 = 2.0f;
                    break;
                case 2:
                    node = message_window_parse_message_open(state);
                    if (node != 0) {
                        node->flags_14 |= 0x80;
                        state->total_36++;
                    }
                    state->color_48 = 0xFFC0C0C0;
                    state->size_3C = MESSAGE_WINDOW_DELAY;
                    state->scale_x_4C = 1.0f;
                    state->scale_y_50 = 1.0f;
                    break;
                case 3:
                    node = message_window_append_text_node(state, 0);
                    if (node != 0) {
                        node->flags_14 |= 0x100;
                        state->total_36++;
                    }
                    break;
                case 4:
                    node = message_window_parse_message_open(state);
                    if (node != 0) {
                        node->flags_14 |= 0x200;
                        state->total_36++;
                    }
                    state->scale_x_4C = 1.0f;
                    state->scale_y_50 = 1.0f;
                    break;
                case 5:
                    message_window_parse_speaker(state, &cursor);
                    break;
                case 6:
                    color = message_window_parse_colour(&cursor);
                    if (color != 0) {
                        state->color_48 = color;
                    } else {
                        cursor.cursor_00 = start + 1;
                    }
                    break;
                case 7:
                    state->color_48 = 0xFFC0C0C0;
                    state->size_3C = MESSAGE_WINDOW_DELAY;
                    state->scale_x_4C = 1.0f;
                    state->scale_y_50 = 1.0f;
                    break;
                case 8:
                    value = message_window_parse_number(&cursor);
                    if (value >= 0) {
                        state->size_3C = value;
                    } else if (value == -1) {
                        state->size_3C = MESSAGE_WINDOW_DELAY;
                    } else {
                        cursor.cursor_00 = start + count + 1;
                    }
                    break;
                case 9:
                    node = message_window_append_text_node(state, 0);
                    if (node != 0) {
                        node->flags_14 |= 0x800;
                        state->total_36++;
                    }
                    break;
                case 10:
                    node = message_window_parse_message_open(state);
                    if (node != 0) {
                        node->flags_14 |= 0x1000;
                        state->total_36++;
                    }
                    break;
                case 11:
                    value = message_window_parse_number(&cursor);
                    if (value >= 0) {
                        state->fade_out_16 = value;
                    } else if (value == -1) {
                        state->fade_out_16 = 0x0A;
                    } else {
                        cursor.cursor_00 = start + count + 1;
                    }
                    break;
                case 12:
                    value = message_window_parse_number(&cursor);
                    if (value >= 0) {
                        state->fade_in_14 = value;
                    } else if (value == -1) {
                        state->fade_in_14 = 0x0A;
                    } else {
                        cursor.cursor_00 = start + count + 1;
                    }
                    break;
                }
                break;
            }
        } while (code != 0);
    } while (code != 0);
}

/* --- 0x8010C0E4: apply a control node; take the speaker's name --- */

/*
 * Override for src/matching/fn_8010C0E4.c (message window: take a node's speaker
 * name): the window state keeps its text node list's head and tail at +0x40 as host
 * pointers (message_window_reset_state, message_window_task_step, message_window_free_nodes), which moves the name's length and
 * text from retail +0x54/+0x56 to host +0x5C/+0x5E. The decomp's padding left them at
 * the retail offsets, where message_window_draw does not look: the speaker's name lost its
 * first four bytes.
 * Port rule: preserve retail ABI and data assumptions.
 */

/*
 * message_window_apply_control_node: message window: takes a text node's speaker name.
 *
 * Game: the speaker's name above a dialog box.
 * In: state (the window state), node (the text node with the name).
 * Out: nothing.
 * Side effects: copies the name's length and text into the window state at host +0x5C/+0x5E,
 *   where message_window_draw draws it.
 * Confirmed: New Game's dialog boxes cut off the speaker's first four characters until the
 *   name moved to the host offsets (PR #12; the development notes "Reconcile every view of a
 *   shared object").
 */
void message_window_apply_control_node(MessageWindow *state, MessageNode *node) {
    u16 flags;
    u32 *value;
    char *end;

    flags = node->flags_14;
    if ((flags & 0x6000) != 0) {
        value = node->owner_04;
        if (value != 0) {
            if ((flags & 0x2000) != 0) {
                *value = 1;
            } else {
                *value = 2;
            }
            node->owner_04 = 0;
        }
        return;
    }

    if ((flags & 0x2C0) != 0) {
        if ((flags & 0x80) != 0) {
            state->flags_00 |= 0x88;
            state->flags_00 &= (u16)~0x240;
        } else if ((flags & 0x200) != 0) {
            state->flags_00 |= 0x208;
            state->flags_00 &= (u16)~0x40;
        } else {
            state->flags_00 |= 0x40;
            state->timer_1A = node->size_16;
        }
    }

    if ((flags & 0x900) != 0) {
        if ((flags & 0x100) != 0) {
            state->flags_00 |= 0x100;
            state->flags_00 &= (u16)~0x8800;
            state->x_10 = MESSAGE_WINDOW_LOW_X;
            state->y_12 = MESSAGE_WINDOW_LOW_Y;
        } else {
            state->flags_00 |= 0x8800;
            state->flags_00 &= (u16)~0x100;
            state->x_10 = 0x14;
            state->y_12 = 0x24;
        }
    }

    if ((flags & 0x400) != 0) {
        if (node->span_18 != 0) {
            state->flags_00 |= 4;
            end = (char *)text_copy_shift_jis((u8 *)state->name_56, node->text_1A, 0x30);
            *end = 0;
            state->name_length_54 = text_string_length(state->name_56);
            state->y_offset_32 = 0;
        } else {
            state->flags_00 &= (u16)~4;
            state->name_56[0] = 0;
            state->name_length_54 = 0;
            state->y_offset_32 = -0x18;
        }
    }

    if ((flags & 0x1000) != 0) {
        state->flags_00 |= 0x1000;
        state->flags_00 &= (u16)~0x20;
    }
}

/* --- 0x8010C2AC: show up to a position, applying the node there --- */

/*
 * message_window_show_up_to: reveals the message up to a character.
 *
 * Game: the typewriter effect: each step shows one more character.
 * In: state, the window; count_wide, how many characters to show.
 * Out: the control flags of the node reached, or 0; sets the delay to the next character.
 * Side effects: applies a control node it reaches (message_window_apply_control_node); the
 *   delay delay_3A, the default MESSAGE_WINDOW_DELAY when no node sets one.
 * Confirmed: read from code; the Japanese default 2 from its 0x8010C28C (decision 0048).
 */

u16 message_window_show_up_to(MessageWindow *state, int count_wide) { s16 count = (s16)count_wide; /* skies: narrowed on entry, as on PowerPC */
    MessageNode *node;
    s16 result;

    if (state->total_36 < count) {
        return 0;
    }

    node = state->head_40;
    result = MESSAGE_WINDOW_DELAY;
    while (node != 0 && count > 0) {
        result = node->size_16;
        if (count == 1) {
            if (node->flags_14 != 0) {
                message_window_apply_control_node(state, node);
                state->delay_3A = result;
                return node->flags_14;
            }
            break;
        }

        if (node->flags_14 == 0) {
            count -= node->span_18;
        } else {
            count--;
        }
        node = node->next_00;
    }

    if (state->delay_3A <= 0) {
        state->delay_3A = result;
    }
    return 0;
}

/* --- 0x8010C384: highlight the selected line --- */

/*
 * Override for src/matching/fn_8010C384.c (message window: highlight the selected
 * line): the text node is the host object the window's other units describe, with two
 * 8-byte links before the colour (message_window_append_text_node, message_window_parse_message); the decomp's 4-byte pad
 * for the second link put the colour over its upper half, and message_window_free_nodes then read
 * the colour as that link.
 * Port rule: preserve retail ABI and data assumptions.
 *
 * Skips `amount` lines of active nodes, then colours the next plain-text nodes: the
 * `slots`-th yellow (0xFFC0C021), the others grey (0xFFC0C0C0).
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

void message_window_highlight_line(MessageNode *node, s32 slots, int amount_wide) {
    s16 amount = (s16)amount_wide; /* skies: narrowed on entry, as on PowerPC */
    s32 remaining;

    remaining = amount;
    while (node != 0) {
        if (node->flags_14 == 0) {
            break;
        }
        node = node->next_00;
        remaining--;
    }

    while (node != 0 && remaining > 0) {
        if (node->flags_14 == 0) {
            if (slots == 0) {
                node->color_08 = 0xFFC0C021;
            } else {
                node->color_08 = 0xFFC0C0C0;
            }
            remaining -= node->span_18;
            slots--;
        } else {
            remaining--;
        }
        node = node->next_00;
    }
}

/* --- 0x8010C404: draw the selection bar --- */

/* Whole-body inline wrapper: the retail FPR colouring of the x1 / 24 + y temporaries only
 * appears when the body is inlined into the exported function. */
static inline void message_window_draw_selection_bar_body(f32 alpha, MessageWindow *object)
{
    ColouredVertex vertices[4];
    u32 color;
    u32 red;
    u32 white;
    u32 r;
    u32 g;
    u32 b;
    u32 a;
    f32 depth;
    f32 y;
    f32 x1;

    render_set_blend_side(0, 8);
    render_set_blend_side(1, 8);
    if (0.0f == alpha) {
        color = 0;
    } else {
        red = fn_8025A1A4(255.0f * alpha);
        white = fn_8025A1A4(64.0f * alpha);
        r = red > 0xFF ? 0xFF : red;
        g = white > 0xFF ? 0xFF : white;
        b = white > 0xFF ? 0xFF : white;
        a = white > 0xFF ? 0xFF : white;
        color = (r << 24) | (g << 16) | (b << 8) | a;
    }
    depth = screen_depth_map_range(-1.021f);
    vertices[0].position.x = (f32)object->x_10;
    y = (f32)(object->y_12 + object->y_offset_32 + object->selection_1C * 0x18);
    vertices[0].position.y = y;
    vertices[0].position.z = depth;
    vertices[0].color = color;
    vertices[1].position.x = (f32)object->x_10;
    vertices[1].position.y = 24.0f + y;
    vertices[1].position.z = depth;
    vertices[1].color = color;
    x1 = (f32)(object->x_10 + MESSAGE_WINDOW_SELECTION_WIDTH);
    vertices[2].position.x = x1;
    vertices[2].position.y = y;
    vertices[2].position.z = depth;
    vertices[2].color = color;
    vertices[3].position.x = x1;
    vertices[3].position.y = 24.0f + y;
    vertices[3].position.z = depth;
    vertices[3].color = color;
    primitive_coloured_strip_2d(vertices, 4, 1);
}

void message_window_draw_selection_bar(f32 alpha, MessageWindow *object)
{
    message_window_draw_selection_bar_body(alpha, object);
}

/* --- 0x8010C5BC: draw message window text --- */

/*
 * Override for src/matching/fn_8010C5BC.c (draw a run of message window text): the
 * text node is the host object the window's other units build (message_window_append_text_node,
 * message_window_parse_message, message_window_parse_speaker), whose second word is a pointer and so 8 bytes on the
 * host. The decomp declares it u32, which put every later field 4 bytes early: the
 * node's text was read from its fifth byte (a speaker's name lost its first
 * characters) and its length as the skip flag (the body text vanished).
 * Port rule: preserve retail ABI and data assumptions.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

/* The limit is narrowed to 16 bits at every call, as retail does (extsh after the text address). */

static inline void apply_style(TextRecord *draw, MessageNode *node, f32 alpha)
{
    if (draw != 0) {
        draw->style_00.pen_04.scale_x = node->scale_x_0C;
        draw->style_00.pen_04.scale_y = node->scale_y_10;
        if (1.0f == alpha) {
            draw->style_00.color_00 = node->color_08;
        } else {
            u32 color = node->color_08;
            draw->style_00.color_00 = (fn_8025A1A4((f32)color * alpha) & 0xFF000000) | (color & 0xFFFFFF);
        }
        draw->style_00.pen_04.depth = -1.02f;
    }
}

/*
 * message_window_draw_text: draws a run of message window text.
 *
 * Game: the body text and speaker names in dialog boxes.
 * In: alpha, x, y, text (a host text node), limit_wide (narrowed on entry).
 * Out: nothing.
 * Side effects: queues the glyph draws with the node's colour faded by alpha.
 * Confirmed: with the node's pointer declared u32 it read the text 4 bytes early (names lost
 *   their first characters) and the length as the skip flag (body text vanished); fixed in PR #12
 *   (the development notes "Reconcile every view of a shared object").
 */
void message_window_draw_text(f32 alpha, s32 x, s32 y, MessageNode *text, int limit_wide)
{
    s16 limit = (s16)limit_wide; /* skies: narrowed on entry, as on PowerPC */
    s32 remaining;
    TextRecord *draw;
    MessageNode *node;

    if (0.0f == alpha) {
        return;
    }
    node = text;
    remaining = limit;
    while (node != 0) {
        if (node->flags_14 == 0) {
            break;
        }
        node = node->next_00;
        remaining--;
    }
    if (node == 0) {
        return;
    }
    if (2.0f != node->scale_x_0C) {
        draw = text_queue_limited(x, y, (const char *)node->text_1A, (s16)remaining);
    } else {
        draw = text_queue_limited((s16)(x + 12), (s16)(y + 12), (const char *)node->text_1A, (s16)remaining);
    }
    apply_style(draw, node, alpha);
    remaining -= node->span_18;
    node = node->next_00;
    while (node != 0 && remaining > 0) {
        if (node->flags_14 == 0) {
            draw = text_queue_at_pen((const char *)node->text_1A, (s16)remaining);
            apply_style(draw, node, alpha);
            remaining -= node->span_18;
        } else {
            remaining--;
        }
        node = node->next_00;
    }
}

/* --- 0x8010C7A0: draw a rectangle fading to clear at its top --- */

void message_window_draw_fading_rect(u32 color, f32 x, f32 y, f32 width, f32 height, f32 depth) {
    ColouredVertex vertices[4];
    f32 z;
    f32 x1;
    f32 y1;
    u32 color_a;

    z = screen_depth_map_range(depth);
    y1 = y + height;
    color_a = color & 0x00FFFFFF;
    x1 = x + width;

    vertices[0].position.x = x;
    vertices[0].position.y = y;
    vertices[0].position.z = z;
    vertices[0].color = color_a;

    vertices[1].position.x = x;
    vertices[1].position.y = y1;
    vertices[1].position.z = z;
    vertices[1].color = color;

    vertices[2].position.x = x1;
    vertices[2].position.y = y;
    vertices[2].position.z = z;
    vertices[2].color = color_a;

    vertices[3].position.x = x1;
    vertices[3].position.y = y1;
    vertices[3].position.z = z;
    vertices[3].color = color;

    primitive_coloured_strip_2d(vertices, 4, 1);
}

/* --- 0x8010C87C: draw a filled rectangle --- */

void message_window_draw_filled_rect(u32 color, f32 x, f32 y, f32 width, f32 height, f32 depth) {
    ColouredVertex vertices[4];
    f32 z;
    f32 x1;
    f32 y1;
    int mode;
    u32 fill_color;
    u32 alpha;

    fill_color = color;
    mode = 1;
    color &= 0xFF000000;
    alpha = color;
    if (alpha == 0) {
        return;
    }

    if (color == 0xFF000000) {
        mode = 0;
    }
    z = screen_depth_map_range(depth);
    y1 = y + height;
    x1 = x + width;

    vertices[0].position.x = x;
    vertices[0].position.y = y;
    vertices[0].position.z = z;
    vertices[0].color = fill_color;

    vertices[1].position.x = x;
    vertices[1].position.y = y1;
    vertices[1].position.z = z;
    vertices[1].color = fill_color;

    vertices[2].position.x = x1;
    vertices[2].position.y = y;
    vertices[2].position.z = z;
    vertices[2].color = fill_color;

    vertices[3].position.x = x1;
    vertices[3].position.y = y1;
    vertices[3].position.z = z;
    vertices[3].color = fill_color;

    primitive_coloured_strip_2d(vertices, 4, mode);
}

/* --- 0x8010C978: draw the pulsing continue marker --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */

void message_window_draw_continue_marker(MessageWindow *marker, f32 fade)
{
    ColouredVertex vertices[3];
    s32 mode;
    f32 z;
    f32 pulse;
    f32 x;
    f32 y;
    u32 alpha;
    u32 bright;
    u32 dim;
    u32 top;
    u32 bottom;

    mode = 1;
    if (0.0f >= fade || !(marker->flags_00 & 0x8)) {
        return;
    }
    if (1.0f == fade) {
        mode = 0;
    }
    z = screen_depth_map_range(-1.022f);
    marker->angle_18 += 0x1000;
    pulse = angle_sine_16bit(marker->angle_18);
    bright = (s32)(50.0f * pulse + 200.0f);
    alpha = (s32)(255.0f * fade);
    top = (alpha << 24) | ((bright << 16) & 0xFF0000) | ((bright << 8) & 0xFF00) | (bright & 0xFF);
    x = 576.0f + (f32)marker->x_10;
    y = MESSAGE_WINDOW_MARKER_Y + (f32)marker->y_12; /* skies: language */
    dim = (s32)(93.0f * pulse + 157.0f);
    bottom = (alpha << 24) | ((dim & 0xFF) << 16) | ((dim & 0xFF) << 8) | (dim & 0xFF);
    vertices[0].position.x = x;
    vertices[0].position.y = y;
    vertices[0].position.z = z;
    vertices[0].color = top;
    vertices[1].position.x = 12.0f + x;
    vertices[1].position.y = y;
    vertices[1].position.z = z;
    vertices[1].color = top;
    vertices[2].position.x = 6.0f + x;
    vertices[2].position.y = 12.0f + y;
    vertices[2].position.z = z;
    vertices[2].color = bottom;
    render_set_blend_side(0, 8);
    render_set_blend_side(1, 6);
    primitive_coloured_strip_2d(vertices, 3, mode);
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x8010CB3C: text window backdrop rectangle --- */

/*
 * Override for src/matching/fn_8010CB3C.c (draw a text window's backdrop rectangle,
 * faded by `alpha`): the colour is a packed ARGB word, and retail scales its alpha
 * through byte 0 of the word, the most significant byte on the console. On a
 * little-endian host byte 0 is blue, so a fading backdrop kept its alpha and lost its
 * blue; this version scales the word's most significant byte.
 * Port rule: preserve retail ABI and data assumptions (endianness); "Packed
 * color conversion and equality contracts".
 */

/*
 * message_window_draw_backdrop: draws a text window's backdrop rectangle, faded by `alpha`.
 *
 * Game: the backdrop behind a text window as the window fades in or out.
 * In: the window state (packed ARGB colour, flags, y at +0x12); alpha.
 * Out: nothing.
 * Side effects: returns without drawing when alpha is at or below the low limit; below the
 *   high limit scales the colour's alpha byte; draws one rectangle (flag 0x800,
 *   message_window_draw_filled_rect) or a rectangle and a strip under it (message_window_draw_filled_rect, message_window_draw_fading_rect).
 * Confirmed: read from code; found by the caller sweep from the quad emitters in the third
 *   round of the colour hunt (on the host the fade had scaled blue);
 *   the development notes.
 */
void message_window_draw_backdrop(MessageWindow *state, f32 alpha) {
    u32 color;
    u8 scaled;
    f32 y;

    color = state->box_color_0C;
    if (1.0f > alpha) {
        if (0.0f < alpha) {
            /* skies: byte 0 on the console is the word's most significant byte */
            scaled = (u8)(color >> 24) * alpha;
            color = (color & 0x00FFFFFFu) | (u32)scaled << 24;
        } else {
            return;
        }
    }

    render_set_blend_side(0, 8);
    render_set_blend_side(1, 6);

    if ((state->flags_00 & 0x800) != 0) {
        message_window_draw_filled_rect(color, 0.0f, 0.0f, 640.0f,
                    480.0f, -1.023f);
    } else {
        y = (f32)state->y_12 - 24.0f;
        message_window_draw_filled_rect(color, 0.0f, y, 640.0f, MESSAGE_WINDOW_BACKDROP_HEIGHT, /* skies: language */
                    -1.023f);
        y -= 8.0f;
        message_window_draw_fading_rect(color, 0.0f, y, 640.0f, 8.0f,
                    -1.023f);
    }
}

/* --- 0x8010CC74: draw the message window --- */

/*
 * Override for src/matching/fn_8010CC74.c (draw the message window): two host fixes.
 * The window state keeps its node list's head and tail at +0x40 as host pointers, so
 * the speaker's name length and text sit at host +0x5C/+0x5E, where message_window_apply_control_node
 * writes them; the decomp's padding read them 4 bytes early. The name's fade alpha
 * goes into the most significant byte of the record's packed 0xAARRGGBB colour,
 * which retail writes as byte 0 and a little-endian host would put in blue.
 * Port rule: preserve retail ABI and data assumptions;
 * "Packed color conversion and equality contracts".
 */

/*
 * message_window_draw: draws the message window.
 *
 * Game: the dialog box, with the speaker's name fading in.
 * In: none; the window state (node list at +0x40, name at host +0x5C/+0x5E).
 * Out: s32 from the window's state (not traced).
 * Side effects: draws the box, text and name; the name's fade alpha goes into the top byte of its
 *   packed 0xAARRGGBB colour.
 * Confirmed: read the name 4 bytes early, cutting it off (PR #12), and wrote the alpha into blue
 *   on a little-endian host (the same fault as the journal card's text, the development notes
 *   "Reconcile every view of a shared object").
 */
s32 message_window_draw(void) {
    MessageWindow *object;
    RenderState context;
    TextRecord *node;
    f32 value;
    f32 factor;

    s32 result = 0;
    if ((object = message_window_to_draw) == 0) {
        goto done;
    }
    draw_context_copy_current(&context);
    context.words[0] &= 0xFFFFEBFF;
    context.words[9] = 0;
    draw_context_push(&context);
    message_window_to_draw = 0;

    if (((event_flag_bits.flags_84 >> 29) & 1) != 0) {
        if ((object->flags_00 & 1) != 0 &&
            (event_flag_bits.flags_84 & 0x40000000) == 0) {
            message_window_draw_continue_marker(object, object->fade_04);
            result = 1;
        }
    } else {
        if ((object->flags_00 & 1) != 0) {
            message_window_draw_backdrop(object, object->fade_04);
            message_window_draw_continue_marker(object, object->fade_04);
            result = 1;
        }

        if ((object->flags_00 & 2) != 0) {
            factor = object->fade_04 * object->text_fade_08;
            if (object->cursor_38 != 0) {
                message_window_draw_text(factor,
                            (s16)(object->x_10 + object->x_offset_30),
                            (s16)(object->y_12 + object->y_offset_32),
                            object->head_40, object->cursor_38);
            }
            result = 1;
        }

        if ((object->flags_00 & 4) != 0) {
            value = object->fade_04;
            if (0.0f >= value) {
                goto text_done;
            }
            if ((s16)object->name_length_54 == 0) {
                goto text_done;
            }
            node = text_queue_at_position((s16)(object->x_10 - 0x18),
                               (s16)(object->y_12 - 0x18), object->name_56);
            if (node != 0) {
                node->style_00.pen_04.depth = -1.02f;
                /* skies: the alpha is the packed word's most significant byte
                 * (byte 0 on the GameCube). */
                node->style_00.color_00 = 0x00C0C0C0u | ((u32)(u8)(255.0f * value) << 24);
            }
    text_done:
            result = 1;
        }

    }

    if ((object->flags_00 & 0x10) != 0) {
        if (object->drawn_selection_1E != object->selection_1C) {
            object->drawn_selection_1E = object->selection_1C;
            object->highlight_28 = 0.7f;
            object->highlight_step_2C = 0.010000001f;
        } else {
            object->highlight_28 += object->highlight_step_2C;
            if (0.0f > object->highlight_step_2C) {
                if (0.7f > object->highlight_28) {
                    object->highlight_28 = 0.7f;
                    object->highlight_step_2C = 0.010000001f;
                }
            } else if (1.0f < object->highlight_28) {
                object->highlight_28 = 1.0f;
                object->highlight_step_2C = -0.010000001f;
            }
        }
        message_window_draw_selection_bar(object->highlight_28, object);
        result = 1;
    }

    draw_context_pop(0);
done:
    return result;
}

/* --- 0x8010CED4: is the window showing? --- */

/*
 * Return 1 while the dialog window is showing: mirrored dialog state
 * dialog_window_state in 2..7 (fade-in through fade-out of message_window_task_step).
 */
s32 message_window_is_showing(void) {
    s16 value = dialog_window_state;

    if (value >= 2 && value < 8) {
        return 1;
    }

    return 0;
}

/* --- 0x8010CEF8: create the window's task --- */

/*
 * Create the dialog window task: a 0xB8-byte dialog block on a task in
 * window_task_layer stepped by message_window_task_step, then run its first step.
 */
SkiesTask* message_window_create_task(void) {
    SkiesTask* node;
    void* payload;

    message_window_to_draw = 0;
    payload = arena_allocate_tracked(0xB8);
    if (payload != 0) {
        node = task_create_after_parent(window_task_layer, (void *)message_window_task_step);
        if (node != 0) {
            node->slots[0] = payload;
            dialog_window_state = 0;
        } else {
            arena_free_list0_clone(payload);
        }
    }
    /* Retail: node is uninitialised here when the block allocation failed. */
    task_call_callback(node);
    return node;
}

/* --- 0x8010CF78: state 6: move the selection --- */

/*
 * Override for src/matching/fn_8010CF78.c (message window: move the selection): the
 * window state keeps its selection object at +0x24 as a 4-byte guest address
 * (message_window_take_posted stores it), so the cursor (+0x38) and the node list (+0x40) stay where
 * the window's other units have them; the decomp's 8-byte pointer moved both by 8.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008.
 */

s32 message_window_state_move_selection(MessageWindow *window) {
    s32 result = 6;
    s32 index;
    u32 flags;

    if ((pad_record_table[active_pad_index]->pressed & 0xC) != 0 && window->selection_delay_22 != 0) {
        window->selection_delay_22 = 1;
    }

    if (window->selection_delay_22 <= 0) {
        index = active_pad_index;
        flags = pad_record_table[index]->pressed;
        if ((flags & 0xC) != 0 || pad_button_hold_frames[index].field_03 > 0xF ||
            pad_button_hold_frames[index].field_02 > 0xF) {
            if ((flags & 8) != 0 || pad_button_hold_frames[index].field_03 > 0xF) {
                window->selection_1C--;
                if (window->selection_1C < 0) {
                    window->selection_1C = window->selections_20 - 1;
                }
            } else {
                window->selection_1C++;
                if (window->selections_20 <= window->selection_1C) {
                    window->selection_1C = 0;
                }
            }

            message_window_highlight_line(window->head_40, window->selection_1C, window->cursor_38);
            ((MessagePayload *)HOST(window->selection_object_24))->field_08 = window->selection_1C;
            sound_effect_play(1, 1, 0);
        }

        if ((pad_record_table[active_pad_index]->pressed & 0x100) != 0) {
            window->timer_1A = 2;
            result = 4;
            sound_effect_play(1, 1, 2);
        }
    } else {
        window->selection_delay_22--;
    }

    message_window_to_draw = window;
    return result;
}

/*
 * auto_dialogue_confirm (port; --auto-dialogue, docs/auto-dialogue.md).
 * Game: none; message_window_state_wait asks it after the confirm button.
 * In: the window, waiting on a finished page.
 * Out: 1 when the page turns by itself now.
 * Side effects: those of skies_auto_dialogue_wait (src/features/dialogue/auto_advance.c).
 * Counts only the text on this page: the cursor also steps over speaker and control nodes, and the
 * queue may already hold the following pages. A Japanese or Chinese character holds about what two
 * letters do, and the game types those at half the speed (MESSAGE_WINDOW_DELAY), so it counts twice.
 * Confirmed: me103a, 30 ticks and one a character (two in Japanese), 2027-01-01.
 */
static int auto_dialogue_confirm(const MessageWindow *window)
{
    int remaining = window->cursor_38;
    unsigned int characters = 0;
    if (!skies_auto_dialogue_enabled() && !skies_pad_replaying()) {
        return 0;
    }
    for (const MessageNode *node = window->head_40; node && remaining > 0; node = node->next_00) {
        if (node->flags_14 == 0) {
            int shown = node->span_18 < remaining ? node->span_18 : remaining;
            characters += shown;
            remaining -= shown;
        } else {
            --remaining;
        }
    }
    return skies_auto_dialogue_wait(window->flags_00, skies_language_japanese() ? 2 * characters : characters);
}

/* --- 0x8010D12C: state 4: wait for a timer or the confirm button --- */

/*
 * Dialog state 4 (message_window_task_step): wait for a timer or a confirm input and return
 * the next dialog state (4 = stay, 5 = next lines, 7 = close, 8 = missing end
 * code); always records the dialog in message_window_to_draw.
 */
s32 message_window_state_wait(MessageWindow *object)
{
    s32 result = 4;

    /* Timed advance to the next entry. */
    if ((object->flags_00 & 0x10) != 0) {
        object->timer_1A--;
        if (object->timer_1A <= 0) {
            object->cursor_38++;
            message_window_show_up_to(object, object->cursor_38);
            object->flags_00 &= (u16)~0x10;

            if ((object->flags_00 & 0x80) != 0) {
                result = 7;
            } else if ((object->flags_00 & 0x200) != 0) {
                result = 5;
            } else {
                result = 8;
            }
        }
    } else {
        if ((object->flags_00 & 0x40) == 0) {
            /* Confirm button (0x100, medium) or runtime flag 0x40000000. */
            if ((pad_record_table[active_pad_index]->pressed & 0x100) == 0 &&
                (event_flag_bits.flags_84 & 0x40000000) == 0 &&
                !auto_dialogue_confirm(object)) {
                goto done;
            }

            if ((object->flags_00 & 0x80) != 0) {
                result = 7;
            } else if ((object->flags_00 & 0x200) != 0) {
                result = 5;
            } else {
                result = 8;
            }

            object->flags_00 &= (u16)~0x1008;
            /* Confirm sound. */
            sound_effect_play(1, 1, 1);
        } else {
            object->timer_1A--;
            if (object->timer_1A <= 0) {
                result = 5;
                object->flags_00 &= (u16)~0x40;
            }
        }
    }

done:
    if (result != 4) {
        skies_auto_dialogue_reset();
    }
    message_window_to_draw = object;
    return result;
}

/* --- 0x8010D280: state 3: take messages and reveal text --- */

s32 message_window_state_reveal_text(MessageWindow *object)
{
    s32 result = 3;

    switch (object->phase_02) {
    case 0:
        {
            MessageEvent *event;
            if ((event = field_record_find_lowest(5, 0)) != 0) {
                result = message_window_take_posted(object, event);
                if ((s8)result < 0) {
                    result = 3;
                }
            } else {
                result = 3;
            }
        }
        break;
    case 1:
        if ((object->flags_00 & 0x1000) == 0) {
            if ((pad_record_table[active_pad_index]->pressed & 0x300) != 0) {
                object->flags_00 |= 0x20;
            }
        }

        if (object->cursor_38 < object->total_36) {
            if ((object->flags_00 & 0x20) != 0) {
                do {
                    object->cursor_38++;
                    {
                        u16 status = (u16)message_window_show_up_to(object, object->cursor_38);
                        if ((status & 0x12C0) != 0) {
                            goto done;
                        }
                    }
                } while (object->total_36 > object->cursor_38);
            } else {
                object->delay_3A--;
                if (object->delay_3A <= 0) {
                    s32 mask = -0x2C1;

                    object->cursor_38++;
                    {
                        u16 status;
                        do {
                            status = (u16)(message_window_show_up_to(object, object->cursor_38) & mask);
                            if (status != 0) {
                                object->cursor_38++;
                            }
                        } while (status != 0);
                    }

                    if (object->total_36 < object->cursor_38) {
                        object->cursor_38 = object->total_36;
                    }
                }
            }
        } else {
            switch (object->phase_02) {
            case 0:
                object->phase_02 = 0;
                break;
            case 1:
                object->phase_02 = 0;
                break;
            default:
                break;
            }
        }
        break;
    default:
        break;
    }

done:
    if ((s8)result == 3 && (object->flags_00 & 0x48) != 0) {
        result = 4;
    }
    message_window_to_draw = object;
    return result;
}

/* --- 0x8010D458: reset the message window state --- */

/*
 * Override for src/matching/fn_8010D458.c (reset the message window state): the
 * window's other units (message_window_drop_shown_nodes, message_window_free_nodes, message_window_append_text_node, message_window_parse_message,
 * message_window_task_step, ...) keep the text node list's head and tail at +0x40 as host
 * pointers, so the colour and scale words follow at host +0x50; the decomp's u32 view
 * cleared only half of the head, left the tail and wrote the colour into it.
 * Port rule: preserve retail ABI and data assumptions.
 *
 * Clears the node list and counters, sets the default colours (0xFFC0C0C0 text,
 * 0xA00A0A0A box), scales, margins and line spacing, and returns 1.
 */

int message_window_reset_state(MessageWindow *state) {
    skies_auto_dialogue_reset();
    state->count_3E = 0;
    state->total_36 = 0;
    state->cursor_38 = 0;
    state->tail_44 = 0;
    state->head_40 = 0;
    state->color_48 = 0xFFC0C0C0;
    state->size_3C = MESSAGE_WINDOW_DELAY;
    state->scale_x_4C = 1.0f;
    state->scale_y_50 = 1.0f;
    state->flags_00 = 0;
    state->x_10 = MESSAGE_WINDOW_LOW_X;
    state->y_12 = MESSAGE_WINDOW_LOW_Y;
    state->phase_02 = 0;
    state->fade_in_14 = 10;
    state->fade_out_16 = 10;
    state->x_offset_30 = 0;
    state->y_offset_32 = -24;
    state->fade_04 = 0.0f;
    state->text_fade_08 = 1.0f;
    state->total_36 = 0;
    state->cursor_38 = 0;
    state->name_56[0] = 0;
    state->name_length_54 = 0;
    state->delay_3A = 0;
    state->box_color_0C = 0xA00A0A0A;
    return 1;
}

/* --- 0x8010D4F4: the window task's step --- */

/*
 * --lip-sync (a port addition, docs/lip-sync.md): tells the lip sync whose line this is,
 * whether its characters are still being revealed (state 3 revealing, phase 1, before the
 * end, not held by a pause or the continue marker), and the last character shown, found by
 * walking the nodes as message_window_show_up_to counts them (a text node's characters, one position for
 * a control node).
 */
static void lip_sync_note(MessageWindow *state, s32 result)
{
    s32 talking = result == 3 && state->phase_02 == 1 && state->cursor_38 < state->total_36 &&
                  (state->flags_00 & 0x48) == 0;
    u32 character = 0;
    MessageNode *node = state->head_40;
    s32 count = state->cursor_38;

    while (node != 0 && count > 0) {
        if (node->flags_14 == 0) {
            if (count <= node->span_18) {
                u8 *cursor = node->text_1A;
                while (count-- > 0) {
                    character = text_read_character_code(&cursor);
                }
                break;
            }
            count -= node->span_18;
        } else {
            count--;
        }
        node = node->next_00;
    }
    skies_lip_sync_note((state->flags_00 & 4) != 0 ? state->name_56 : "", talking, character);
}

/* Dialog task state step: 0/0xFE initialise (message_window_reset_state), 1 bind the message
   record, 2 and 7 fade the window in/out over field_14/field_16 frames, 3/4/6
   run message_window_state_reveal_text/message_window_state_wait/message_window_state_move_selection, 5 steps the line counter, 8 draws
   the Shift-JIS debug message "message window cannot finish!! add an end
   code", and any other state frees the linked resources and the dialog. The
   state is mirrored to dialog_window_state. */
void message_window_task_step(SkiesTask *object)
{
    MessageWindow *state = object->slots[0];
    s32 result;
    MessageNode *node;
    MessageNode *current;
    u32 *resource;

    switch (object->state) {
    case 0:
    case 0xFE:
        result = message_window_reset_state(state);
        object->state = (u8)result;
        object->priority = -1.023f;
        break;
    case 1:
        message_window_to_draw = state;
        {
            void *record = field_record_find_lowest(5, 0);

            if (record != 0) {
                if ((s8)message_window_take_posted(state, record) < 0) {
                    result = 1;
                } else {
                    state->flags_00 |= 3;
                    result = 2;
                }
            } else {
                result = 1;
            }
        }
        object->state = (u8)result;
        break;
    case 2:
        if (state->fade_in_14 != 0) {
            state->fade_04 += 1.0f / state->fade_in_14;
            if (1.0f <= state->fade_04) {
                state->fade_04 = 1.0f;
                if ((state->flags_00 & 0x10) == 0) {
                    result = 3;
                } else {
                    result = 6;
                }
            } else {
                result = 2;
            }
        } else {
            state->fade_04 = 1.0f;
            result = 3;
        }
        message_window_to_draw = state;
        object->state = (u8)result;
        break;
    case 3:
        result = message_window_state_reveal_text(state);
        object->state = (u8)result;
        if (skies_lip_sync_enabled) {
            lip_sync_note(state, result); /* skies: --lip-sync, a port addition */
        }
        break;
    case 4:
        result = message_window_state_wait(state);
        object->state = (u8)result;
        break;
    case 5:
    {
        s16 count;

        state->text_fade_08 -= 0.25f;
        result = 5;
        if (0.0f > state->text_fade_08) {
            count = state->cursor_38;
            state->cursor_38 -= message_window_drop_shown_nodes(state, count);
            state->flags_00 &= (u16)~0x20;
            state->flags_00 |= 2;
            if (state->cursor_38 == 0) {
                while (message_window_show_up_to(state, (s16)(state->cursor_38 + 1)) != 0) {
                    state->cursor_38++;
                }
            }
            switch (state->phase_02) {
            case 0:
                state->phase_02 = 1;
                break;
            case 1:
                state->phase_02 = 1;
                break;
            default:
                break;
            }
            state->text_fade_08 = 1.0f;
            result = 3;
        }
        message_window_to_draw = state;
        object->state = (u8)result;
        break;
    }
    case 6:
        result = message_window_state_move_selection(state);
        object->state = (u8)result;
        break;
    case 7:
        if (state->fade_out_16 != 0) {
            state->fade_04 -= 1.0f / state->fade_out_16;
            if (0.0f >= state->fade_04) {
                message_window_free_nodes(state);
                result = 1;
            } else {
                result = 7;
            }
        } else {
            message_window_free_nodes(state);
            result = 1;
        }
        message_window_to_draw = state;
        object->state = (u8)result;
        break;
    case 8:
    {
        text_style_set_scales(1.0f, 2.0f);
        {
            s16 x = state->x_10;
            s16 y = state->y_12;

            text_queue_at_position(x, y, message_window_task_step_text);
        }
        text_style_set_scales(1.0f, 1.0f);
        object->state = 8;
        break;
    }
    default:
        if (state->count_3E != 0) {
            node = state->head_40;
            while (node != 0) {
                current = node;
                node = current->next_00;
                resource = current->owner_04;
                if (resource != 0 && *resource == 1) {
                    *resource = 2;
                }
                arena_free_list0_clone(current);
            }
            state->count_3E = 0;
            state->tail_44 = 0;
            state->head_40 = 0;
        }
        arena_free_list0_clone(state);
        object->slots[0] = 0;
        object->flags |= 0x40;
        break;
    }

    dialog_window_state = object->state;
    skies_events_window_block = object->slots[0]; /* skies: --trace-events (the draw clears message_window_to_draw) */
}
