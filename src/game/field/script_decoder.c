/*
 * script_decoder: the script command decoder and its one-call opcodes..
 */

#include "float_convert.h"
#include "guest.h"

typedef unsigned char u8;
typedef unsigned int u32;
typedef int s32;
typedef float f32;
typedef unsigned short u16;

typedef struct ScriptOpShipPartyMenuDropListState {
    u8 pad_00[0x1C];
    GuestPtr cursor_1C;
} ScriptOpShipPartyMenuDropListState;

typedef struct DecodedValues {
    s32 integers[5];
    f32 scalars[20];
} DecodedValues;

typedef struct ScriptOpShipCopyBytePairsDecodedValues {
    s32 value;
    u8 first[8];
    u8 second[8];
} ScriptOpShipCopyBytePairsDecodedValues;

typedef struct ScriptOpShipParameterRecordDecodedValues {
    u32 first;
    s32 integers[7];
    u32 second;
    u16 shorts[4];
    f32 scalars[4];
    u16 trailing[2];
} ScriptOpShipParameterRecordDecodedValues;

_Static_assert(sizeof(ScriptOpShipPartyMenuDropListState) == 0x20, "the task record cursor is at +0x1C");

extern void ship_party_menu_drop_list_task(u8* cursor);
extern void ship_party_menu_rows(u8* cursor);
extern void ship_state_pair_publish_forward(s32 first, s32 second);
extern void ship_script_command_empty_two_args(s32 first, s32 second);
extern void ship_route_warp_to_name(u8 *payload);
extern void ship_route_warp_me099a(u8* cursor);
extern void ship_route_warp_start(u8 *cursor);
extern void ship_script_command_empty_a(s32 value);
extern void ship_script_command_empty_b(s32 value);
extern void ship_view_figures(s32 value);
extern void ship_scene_controller_clear_flag(u8* cursor);
extern void ship_scene_controller_set_flag_and_request(u8* cursor);
extern void ship_state_store_float_as_int(u8* cursor);
extern void ship_script_command_empty_c(s32 value);
extern void ship_script_command_empty_pair(u16 first, s32 second);
extern void ship_clock_pause(u8* cursor);
extern void ship_clock_resume(u8* cursor);
extern void ship_party_menu_enter_once(u8* cursor);
extern void ship_scene_bind_camera_path_ships(u32 first, s32 second);
extern void ship_link_to_route(u16 first, s32 second);
extern void ship_script_copy_byte_pairs(void *values);
extern void ship_route_selection_begin(s32 value);
extern void ship_script_place_enemy_action(s32 first, s32 second, s32 third, s32 fourth, s32 fifth);
extern void ship_script_publish_parameter_record(void *values);
extern void ship_route_entries_allocate(s32 value);
extern void ship_route_entry_init_state(s32 value);
extern void ship_script_store_association(s32 *values);
extern void ship_script_configure_camera_table(s32 *values);
extern void ship_script_register_auto_camera(s32 *values);
extern void ship_script_configure_basic_camera(void *values);
extern void ship_script_float_command_dispatch(u8 *values);
extern f32 script_eval_expression(u8 **cursor);

s32 script_op_ship_float_command(u32 message, u8 *state);
int script_op_ship_party_menu_drop_list(u32 message, ScriptOpShipPartyMenuDropListState* state);
int script_op_refresh_party_row(u32 message, ScriptOpShipPartyMenuDropListState* state);
s32 script_op_ship_state_pair(u32 message, u8 *state);
s32 script_op_ship_auto_camera(u32 flags, u8 *state);
s32 script_op_ship_association(u32 flags, u8 *state);
s32 script_op_ship_basic_camera(u32 flags, u8 *state);
s32 script_op_ship_camera_table(u32 flags, u8 *state);
s32 script_op_ship_route_warp_to_name(u32 flags, u8 *state);
int script_op_warp_me099a(u32 message, ScriptOpShipPartyMenuDropListState* state);
int script_op_ship_route_warp_start(u32 message, ScriptOpShipPartyMenuDropListState *state);
int script_op_ship_scene_controller_clear_flag(u32 message, ScriptOpShipPartyMenuDropListState* state);
int script_op_ship_scene_controller_set_flag(u32 message, ScriptOpShipPartyMenuDropListState* state);
int script_op_ship_store_float_as_int(u32 message, ScriptOpShipPartyMenuDropListState* state);
s32 script_op_ship_empty_c(u32 flags, u8 *state);
s32 script_op_ship_empty_pair(u32 flags, u8 *state);
s32 script_op_ship_empty_two_args(u32 flags, u8 *state);
s32 script_op_ship_empty_a(u32 flags, ScriptOpShipPartyMenuDropListState* state);
s32 script_op_ship_empty_b(u32 flags, ScriptOpShipPartyMenuDropListState* state);
s32 script_op_ship_view_figures(u32 flags, ScriptOpShipPartyMenuDropListState* state);
s32 script_op_ship_route_selection_begin(u32 flags, ScriptOpShipPartyMenuDropListState* state);
s32 script_op_ship_route_entries_allocate(u32 flags, ScriptOpShipPartyMenuDropListState* state);
s32 script_op_ship_route_entry_init_state(u32 flags, ScriptOpShipPartyMenuDropListState* state);
int script_op_ship_clock_pause(u32 message, ScriptOpShipPartyMenuDropListState* state);
int script_op_ship_clock_resume(u32 message, ScriptOpShipPartyMenuDropListState* state);
int script_op_ship_party_menu_enter(u32 message, ScriptOpShipPartyMenuDropListState* state);
s32 script_op_ship_place_enemy_action(u32 flags, u8 *state);
s32 script_op_ship_bind_camera_path_ships(u32 flags, u8 *state);
s32 script_op_ship_link_to_route(u32 flags, u8 *state);
s32 script_op_ship_copy_byte_pairs(u32 flags, u8 *state);
s32 script_op_ship_parameter_record(u32 message, u8 *state);

/* --- 0x802137D0: script command: a counted run of floats for the ship float commands --- */

/*
 * Departure from the decomp: the task record keeps
 * its retail 0x34-byte layout (field_script_runtime_init allocates 0x180 of them in 0x4E00 bytes),
 * so its cursor at +0x1C is a guest address (guest.h), as in script_command_parse's override;
 * the decomp reads the slot as a host pointer, which takes the cursor and the next
 * word as one address.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On the parse message (bit 0) it reads the command's operands after the command
 * word, stores the cursor back and hands the operands to ship_script_float_command_dispatch.
 */

/*
 * script_op_ship_float_command: script command: a counted run of floats for the ship float commands.
 *
 * Game: decodes the count and the floats and calls ship_script_float_command_dispatch. A decoder of the field script
 *   interpreter: it reads its arguments from the script cursor and calls the ship battle function
 *   once.
 * In: the completion flags, the script state (cursor).
 * Out: whether the script continues.
 * Side effects: advances the cursor; as the callee.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s32 script_op_ship_float_command(u32 message, u8 *state)
{
    GuestPtr *state_cursor = (GuestPtr *)(state + 0x1C);

    /* Bit 0 of the message word is the parse message. */
    if ((message & 1) != 0) {
        u8 *cursor = HOST(*state_cursor);
        u8 *values;
        s32 i;
        s32 count;

        values = (cursor += 4);
        cursor += 4;
        count = *(s32 *)values;

        for (i = 0; i < count; i++) {
            if (3.4028235e38f == *(f32 *)cursor) {
                cursor += 4;
            } else {
                script_eval_expression(&cursor);
            }
        }

        ship_script_float_command_dispatch(values);
        *state_cursor = GUEST(cursor);
        return 0;
    }
    return 1;
}

/* --- 0x802138A0: script command: opcode 0xFF: drop the party menu's list task --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout (field_script_runtime_init allocates
 * 0x180 of them in 0x4E00 bytes), so its cursor at +0x1C is a guest address
 * (guest.h), as in script_command_parse's override; the decomp's `u8 *` member would move to
 * +0x20 on a 64-bit host.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it steps the cursor past the opcode word, calls ship_party_menu_drop_list_task with
 * the old cursor (which it ignores) and returns 0, inserting no record. Otherwise it
 * returns 1.
 */

/* Script opcode 0xFF (script_opcode_table handler): consume the opcode word and run
 * ship_party_menu_drop_list_task once; the old cursor it receives is ignored. */
/*
 * script_op_ship_party_menu_drop_list: script command: opcode 0xFF: drop the party menu's list task.
 *
 * Game: calls ship_party_menu_drop_list_task. A decoder of the field script interpreter: it reads
 *   its arguments from the script cursor and calls the ship battle function once.
 * In: the completion flags, the script state (cursor).
 * Out: whether the script continues.
 * Side effects: advances the cursor; as the callee.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
int script_op_ship_party_menu_drop_list(u32 message, ScriptOpShipPartyMenuDropListState* state) {
    u8* cursor;

    /* Bit 0 of the message word is the parse message; returning 0 inserts no record. */
    if (message & 1) {
        cursor = (u8 *)HOST(state->cursor_1C);
        state->cursor_1C = GUEST(cursor + 4);
        ship_party_menu_drop_list_task(cursor);
        return 0;
    }
    return 1;
}

/* --- 0x802138E0: script opcode 0xFE: refresh the party row panel once --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout (field_script_runtime_init
 * allocates 0x180 of them in 0x4E00 bytes), so its cursor at +0x1C is a guest
 * address (guest.h), as in script_command_parse's override; the decomp's `u8 *` member would
 * move to +0x20 on a 64-bit host.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it steps the cursor past the opcode word, calls ship_party_menu_rows with
 * the old cursor (which it ignores) and returns 0, inserting no record. Otherwise it
 * returns 1.
 */

/* Script opcode 0xFE (script_opcode_table handler): consume the opcode word and run
 * ship_party_menu_rows (party row panel refresh) once; the old cursor it receives is ignored. */
int script_op_refresh_party_row(u32 message, ScriptOpShipPartyMenuDropListState* state) {
    u8* cursor;

    /* Bit 0 of the message word is the parse message; returning 0 inserts no record. */
    if (message & 1) {
        cursor = (u8 *)HOST(state->cursor_1C);
        state->cursor_1C = GUEST(cursor + 4);
        ship_party_menu_rows(cursor);
        return 0;
    }
    return 1;
}

/* --- 0x80213920: script command: two integers for the state pair --- */

/*
 * Departure from the decomp: the task record keeps
 * its retail 0x34-byte layout (field_script_runtime_init allocates 0x180 of them in 0x4E00 bytes),
 * so its cursor at +0x1C is a guest address (guest.h), as in script_command_parse's override;
 * the decomp reads the slot as a host pointer, which takes the cursor and the next
 * word as one address.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On the parse message (bit 0) it reads the command's operands after the command
 * word, stores the cursor back and hands the operands to ship_state_pair_publish_forward.
 */

/*
 * script_op_ship_state_pair: script command: two integers for the state pair.
 *
 * Game: calls ship_state_pair_publish_forward(first, second). A decoder of the field script interpreter: it reads its
 *   arguments from the script cursor and calls the ship battle function once.
 * In: the completion flags, the script state (cursor).
 * Out: whether the script continues.
 * Side effects: advances the cursor; as the callee.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s32 script_op_ship_state_pair(u32 message, u8 *state)
{
    GuestPtr *state_cursor = (GuestPtr *)(state + 0x1C);

    /* Bit 0 of the message word is the parse message. */
    if ((message & 1) != 0) {
        u8 *cursor = HOST(*state_cursor);
        s32 first;
        s32 second;

        cursor += 4;
        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            first = 0x7FFFFFFF;
        } else {
            first = ppc_fctiwz(script_eval_expression(&cursor));
        }

        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            second = 0x7FFFFFFF;
        } else {
            second = ppc_fctiwz(script_eval_expression(&cursor));
        }

        ship_state_pair_publish_forward(first, second);
        *state_cursor = GUEST(cursor);
        return 0;
    }
    return 1;
}

/* --- 0x802139F8: script command: a 14-integer auto-camera record --- */

/*
 * Departure from the decomp: the task record keeps
 * its retail 0x34-byte layout (field_script_runtime_init allocates 0x180 of them in 0x4E00 bytes),
 * so its cursor at +0x1C is a guest address (guest.h), as in script_command_parse's override;
 * the decomp reads the slot as a host pointer, which takes the cursor and the next
 * word as one address.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On the parse message (bit 0) it reads the command's operands after the command
 * word, stores the cursor back and hands the operands to ship_script_register_auto_camera.
 */

static inline s32 ReadInteger(u8 **cursor)
{
    if (3.4028235e38f == *(f32 *)*cursor) {
        *cursor += 4;
        return 0x7FFFFFFF;
    }
    return ppc_fctiwz(script_eval_expression(cursor));
}

/*
 * script_op_ship_auto_camera: script command: a 14-integer auto-camera record.
 *
 * Game: calls ship_script_register_auto_camera with the decoded block. A decoder of the field script interpreter: it
 *   reads its arguments from the script cursor and calls the ship battle function once.
 * In: the completion flags, the script state (cursor).
 * Out: whether the script continues.
 * Side effects: advances the cursor; as the callee.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s32 script_op_ship_auto_camera(u32 flags, u8 *state)
{
    GuestPtr *state_cursor = (GuestPtr *)(state + 0x1C);

    if ((flags & 1) != 0) {
        u8 *cursor = HOST(*state_cursor);
        s32 values[14];

        cursor += 4;
        values[0] = ReadInteger(&cursor);
        values[1] = ReadInteger(&cursor);
        values[2] = ReadInteger(&cursor);
        values[3] = ReadInteger(&cursor);
        values[4] = ReadInteger(&cursor);
        values[5] = ReadInteger(&cursor);
        values[6] = ReadInteger(&cursor);
        values[7] = ReadInteger(&cursor);
        values[8] = ReadInteger(&cursor);
        values[9] = ReadInteger(&cursor);
        values[10] = ReadInteger(&cursor);
        values[11] = ReadInteger(&cursor);
        values[12] = ReadInteger(&cursor);
        values[13] = ReadInteger(&cursor);

        *state_cursor = GUEST(cursor);
        ship_script_register_auto_camera(values);
        return 0;
    }
    return 1;
}

/* --- 0x80213DD0: script command: a seven-integer association record --- */

/*
 * Departure from the decomp: the task record keeps
 * its retail 0x34-byte layout (field_script_runtime_init allocates 0x180 of them in 0x4E00 bytes),
 * so its cursor at +0x1C is a guest address (guest.h), as in script_command_parse's override;
 * the decomp reads the slot as a host pointer, which takes the cursor and the next
 * word as one address.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On the parse message (bit 0) it reads the command's operands after the command
 * word, stores the cursor back and hands the operands to ship_script_store_association.
 */

/*
 * script_op_ship_association: script command: a seven-integer association record.
 *
 * Game: calls ship_script_store_association with the decoded block. A decoder of the field script interpreter: it
 *   reads its arguments from the script cursor and calls the ship battle function once.
 * In: the completion flags, the script state (cursor).
 * Out: whether the script continues.
 * Side effects: advances the cursor; as the callee.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s32 script_op_ship_association(u32 flags, u8 *state)
{
    GuestPtr *state_cursor = (GuestPtr *)(state + 0x1C);

    if ((flags & 1) != 0) {
        u8 *cursor = HOST(*state_cursor);
        s32 values[7];

        cursor += 4;
        values[0] = ReadInteger(&cursor);
        values[1] = ReadInteger(&cursor);
        values[2] = ReadInteger(&cursor);
        values[3] = ReadInteger(&cursor);
        values[4] = ReadInteger(&cursor);
        values[5] = ReadInteger(&cursor);
        values[6] = ReadInteger(&cursor);

        *state_cursor = GUEST(cursor);
        ship_script_store_association(values);
        return 0;
    }
    return 1;
}

/* --- 0x80213FE8: script command: a basic-camera slot of five integers and twenty floats --- */

/*
 * Departure from the decomp: the task record keeps
 * its retail 0x34-byte layout (field_script_runtime_init allocates 0x180 of them in 0x4E00 bytes),
 * so its cursor at +0x1C is a guest address (guest.h), as in script_command_parse's override;
 * the decomp reads the slot as a host pointer, which takes the cursor and the next
 * word as one address.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On the parse message (bit 0) it reads the command's operands after the command
 * word, stores the cursor back and hands the operands to ship_script_configure_basic_camera.
 */

/*
 * script_op_ship_basic_camera: script command: a basic-camera slot of five integers and twenty floats.
 *
 * Game: calls ship_script_configure_basic_camera with the decoded block. A decoder of the field script interpreter: it
 *   reads its arguments from the script cursor and calls the ship battle function once.
 * In: the completion flags, the script state (cursor).
 * Out: whether the script continues.
 * Side effects: advances the cursor; as the callee.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s32 script_op_ship_basic_camera(u32 flags, u8 *state)
{
    GuestPtr *state_cursor = (GuestPtr *)(state + 0x1C);

    if ((flags & 1) != 0) {
        u8 *cursor = HOST(*state_cursor);
        DecodedValues values;

        cursor += 4;
        values.integers[0] = ReadInteger(&cursor);
        values.integers[1] = ReadInteger(&cursor);
        values.integers[2] = ReadInteger(&cursor);
        values.integers[3] = ReadInteger(&cursor);
        values.integers[4] = ReadInteger(&cursor);
        values.scalars[0] = script_eval_expression(&cursor);
        values.scalars[1] = script_eval_expression(&cursor);
        values.scalars[2] = script_eval_expression(&cursor);
        values.scalars[3] = script_eval_expression(&cursor);
        values.scalars[4] = script_eval_expression(&cursor);
        values.scalars[5] = script_eval_expression(&cursor);
        values.scalars[6] = script_eval_expression(&cursor);
        values.scalars[7] = script_eval_expression(&cursor);
        values.scalars[8] = script_eval_expression(&cursor);
        values.scalars[9] = script_eval_expression(&cursor);
        values.scalars[10] = script_eval_expression(&cursor);
        values.scalars[11] = script_eval_expression(&cursor);
        values.scalars[12] = script_eval_expression(&cursor);
        values.scalars[13] = script_eval_expression(&cursor);
        values.scalars[14] = script_eval_expression(&cursor);
        values.scalars[15] = script_eval_expression(&cursor);
        values.scalars[16] = script_eval_expression(&cursor);
        values.scalars[17] = script_eval_expression(&cursor);
        values.scalars[18] = script_eval_expression(&cursor);
        values.scalars[19] = script_eval_expression(&cursor);

        *state_cursor = GUEST(cursor);
        ship_script_configure_basic_camera(&values);
        return 0;
    }
    return 1;
}

/* --- 0x80214270: script command: a 25-integer camera table entry --- */

/*
 * Departure from the decomp: the task record keeps
 * its retail 0x34-byte layout (field_script_runtime_init allocates 0x180 of them in 0x4E00 bytes),
 * so its cursor at +0x1C is a guest address (guest.h), as in script_command_parse's override;
 * the decomp reads the slot as a host pointer, which takes the cursor and the next
 * word as one address.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On the parse message (bit 0) it reads the command's operands after the command
 * word, stores the cursor back and hands the operands to ship_script_configure_camera_table.
 */

/*
 * script_op_ship_camera_table: script command: a 25-integer camera table entry.
 *
 * Game: calls ship_script_configure_camera_table with the decoded block. A decoder of the field script interpreter: it
 *   reads its arguments from the script cursor and calls the ship battle function once.
 * In: the completion flags, the script state (cursor).
 * Out: whether the script continues.
 * Side effects: advances the cursor; as the callee.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s32 script_op_ship_camera_table(u32 flags, u8 *state)
{
    GuestPtr *state_cursor = (GuestPtr *)(state + 0x1C);

    if ((flags & 1) != 0) {
        u8 *cursor = HOST(*state_cursor);
        s32 values[25];

        cursor += 4;
        values[0] = ReadInteger(&cursor);
        values[1] = ReadInteger(&cursor);
        values[2] = ReadInteger(&cursor);
        values[3] = ReadInteger(&cursor);
        values[4] = ReadInteger(&cursor);
        values[5] = ReadInteger(&cursor);
        values[6] = ReadInteger(&cursor);
        values[7] = ReadInteger(&cursor);
        values[8] = ReadInteger(&cursor);
        values[9] = ReadInteger(&cursor);
        values[10] = ReadInteger(&cursor);
        values[11] = ReadInteger(&cursor);
        values[12] = ReadInteger(&cursor);
        values[13] = ReadInteger(&cursor);
        values[14] = ReadInteger(&cursor);
        values[15] = ReadInteger(&cursor);
        values[16] = ReadInteger(&cursor);
        values[17] = ReadInteger(&cursor);
        values[18] = ReadInteger(&cursor);
        values[19] = ReadInteger(&cursor);
        values[20] = ReadInteger(&cursor);
        values[21] = ReadInteger(&cursor);
        values[22] = ReadInteger(&cursor);
        values[23] = ReadInteger(&cursor);
        values[24] = ReadInteger(&cursor);

        *state_cursor = GUEST(cursor);
        ship_script_configure_camera_table(values);
        return 0;
    }
    return 1;
}

/* --- 0x80214908: script command: warp to a named route --- */

/*
 * Departure from the decomp: the task record keeps
 * its retail 0x34-byte layout (field_script_runtime_init allocates 0x180 of them in 0x4E00 bytes),
 * so its cursor at +0x1C is a guest address (guest.h), as in script_command_parse's override;
 * the decomp reads the slot as a host pointer, which takes the cursor and the next
 * word as one address.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On the parse message (bit 0) it reads the command's operands after the command
 * word, stores the cursor back and hands the operands to ship_route_warp_to_name.
 */

/*
 * script_op_ship_route_warp_to_name: script command: warp to a named route.
 *
 * Game: passes a script-relative string to ship_route_warp_to_name. A decoder of the field script interpreter:
 *   it reads its arguments from the script cursor and calls the ship battle function once.
 * In: the completion flags, the script state (cursor).
 * Out: whether the script continues.
 * Side effects: advances the cursor; as the callee.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s32 script_op_ship_route_warp_to_name(u32 flags, u8 *state) {
    GuestPtr *cursor = (GuestPtr *)(state + 0x1C);

    if ((flags & 1) != 0) {
        u8 *record = HOST(*cursor);
        u8 *offset_field = record + 4;
        u32 payload_offset = *(u32 *)(record + 4);

        *cursor = GUEST(offset_field + 4);
        ship_route_warp_to_name(offset_field + payload_offset);
        return 0;
    }
    return 1;
}

/* --- 0x80214954: script opcode 0xD3: warp to me099a.sct --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout (field_script_runtime_init allocates 0x180 of
 * them in 0x4E00 bytes), so its cursor at +0x1C is a guest address (guest.h), as in
 * script_command_parse's override; the decomp's `u8 *` member would move to +0x20 on a 64-bit
 * host.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it steps the cursor past the opcode word, calls ship_route_warp_me099a with
 * the old cursor (which it ignores) and returns 0, inserting no record. Otherwise it
 * returns 1.
 */

/* Script opcode 0xD3 (script_opcode_table handler): consume the opcode word and run
 * ship_route_warp_me099a (warp to me099a.sct) once; the old cursor it receives is ignored. */
int script_op_warp_me099a(u32 message, ScriptOpShipPartyMenuDropListState* state) {
    u8* cursor;

    /* Bit 0 of the message word is the parse message; returning 0 inserts no record. */
    if (message & 1) {
        cursor = (u8 *)HOST(state->cursor_1C);
        state->cursor_1C = GUEST(cursor + 4);
        ship_route_warp_me099a(cursor);
        return 0;
    }
    return 1;
}

/* --- 0x80214994: script command: start a route warp --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout
 * (field_script_runtime_init allocates 0x180 of them in 0x4E00 bytes), so its cursor at +0x1C is a
 * guest address (guest.h), as in script_command_parse's override; the decomp's `u8 *` member
 * would move to +0x20 on a 64-bit host. The relative offset is added as an s32:
 * retail adds the u32 to a 32-bit address, where a backward offset wraps; on a
 * 64-bit host the zero-extended u32 would move 4 GiB on.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it reads the offset word after the opcode, steps the cursor past
 * both words, passes the offset word's address plus the offset to ship_route_warp_start and
 * returns 0, inserting no record. Otherwise it returns 1.
 */

/*
 * script_op_ship_route_warp_start: script command: start a route warp.
 *
 * Game: passes a script-relative string to ship_route_warp_start. A decoder of the field script interpreter:
 *   it reads its arguments from the script cursor and calls the ship battle function once.
 * In: the completion flags, the script state (cursor).
 * Out: whether the script continues.
 * Side effects: advances the cursor; as the callee.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
int script_op_ship_route_warp_start(u32 message, ScriptOpShipPartyMenuDropListState *state) {
    u8 *cursor;
    u8 *payload;
    u32 offset;

    /* Bit 0 of the message word is the parse message. */
    if (message & 1) {
        cursor = (u8 *)HOST(state->cursor_1C);
        payload = cursor + 4;
        offset = *(u32 *)(cursor + 4);
        state->cursor_1C = GUEST(payload + 4);
        ship_route_warp_start(payload + (s32)offset);
        return 0;
    }
    return 1;
}

/* --- 0x802149E0: script command: opcode 0xD1: clear the scene controller's flag --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout (field_script_runtime_init allocates
 * 0x180 of them in 0x4E00 bytes), so its cursor at +0x1C is a guest address
 * (guest.h), as in script_command_parse's override; the decomp's `u8 *` member would move to
 * +0x20 on a 64-bit host.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it steps the cursor past the opcode word, calls ship_scene_controller_clear_flag with
 * the old cursor (which it ignores) and returns 0, inserting no record. Otherwise it
 * returns 1.
 */

/* Script opcode 0xD1 (script_opcode_table handler): consume the opcode word and run
 * ship_scene_controller_clear_flag once; the old cursor it receives is ignored. */
/*
 * script_op_ship_scene_controller_clear_flag: script command: opcode 0xD1: clear the scene controller's flag.
 *
 * Game: calls ship_scene_controller_clear_flag. A decoder of the field script interpreter: it reads its arguments from
 *   the script cursor and calls the ship battle function once.
 * In: the completion flags, the script state (cursor).
 * Out: whether the script continues.
 * Side effects: advances the cursor; as the callee.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
int script_op_ship_scene_controller_clear_flag(u32 message, ScriptOpShipPartyMenuDropListState* state) {
    u8* cursor;

    /* Bit 0 of the message word is the parse message; returning 0 inserts no record. */
    if (message & 1) {
        cursor = (u8 *)HOST(state->cursor_1C);
        state->cursor_1C = GUEST(cursor + 4);
        ship_scene_controller_clear_flag(cursor);
        return 0;
    }
    return 1;
}

/* --- 0x80214A20: script command: opcode 0xD0: set the scene controller's flag and start request 0 --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout (field_script_runtime_init allocates
 * 0x180 of them in 0x4E00 bytes), so its cursor at +0x1C is a guest address
 * (guest.h), as in script_command_parse's override; the decomp's `u8 *` member would move to
 * +0x20 on a 64-bit host.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it steps the cursor past the opcode word, calls ship_scene_controller_set_flag_and_request with
 * the old cursor (which it ignores) and returns 0, inserting no record. Otherwise it
 * returns 1.
 */

/* Script opcode 0xD0 (script_opcode_table handler): consume the opcode word and run
 * ship_scene_controller_set_flag_and_request once; the old cursor it receives is ignored. */
/*
 * script_op_ship_scene_controller_set_flag: script command: opcode 0xD0: set the scene controller's flag and start request 0.
 *
 * Game: calls ship_scene_controller_set_flag_and_request. A decoder of the field script interpreter: it reads its arguments from
 *   the script cursor and calls the ship battle function once.
 * In: the completion flags, the script state (cursor).
 * Out: whether the script continues.
 * Side effects: advances the cursor; as the callee.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
int script_op_ship_scene_controller_set_flag(u32 message, ScriptOpShipPartyMenuDropListState* state) {
    u8* cursor;

    /* Bit 0 of the message word is the parse message; returning 0 inserts no record. */
    if (message & 1) {
        cursor = (u8 *)HOST(state->cursor_1C);
        state->cursor_1C = GUEST(cursor + 4);
        ship_scene_controller_set_flag_and_request(cursor);
        return 0;
    }
    return 1;
}

/* --- 0x80214A60: script command: opcode 0xCE: store the shared float as an integer --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout (field_script_runtime_init allocates
 * 0x180 of them in 0x4E00 bytes), so its cursor at +0x1C is a guest address
 * (guest.h), as in script_command_parse's override; the decomp's `u8 *` member would move to
 * +0x20 on a 64-bit host.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it steps the cursor past the opcode word, calls ship_state_store_float_as_int with
 * the old cursor (which it ignores) and returns 0, inserting no record. Otherwise it
 * returns 1.
 */

/* Script opcode 0xCE (script_opcode_table handler): consume the opcode word and run
 * ship_state_store_float_as_int once; the old cursor it receives is ignored. */
/*
 * script_op_ship_store_float_as_int: script command: opcode 0xCE: store the shared float as an integer.
 *
 * Game: calls ship_state_store_float_as_int. A decoder of the field script interpreter: it reads its arguments from
 *   the script cursor and calls the ship battle function once.
 * In: the completion flags, the script state (cursor).
 * Out: whether the script continues.
 * Side effects: advances the cursor; as the callee.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
int script_op_ship_store_float_as_int(u32 message, ScriptOpShipPartyMenuDropListState* state) {
    u8* cursor;

    /* Bit 0 of the message word is the parse message; returning 0 inserts no record. */
    if (message & 1) {
        cursor = (u8 *)HOST(state->cursor_1C);
        state->cursor_1C = GUEST(cursor + 4);
        ship_state_store_float_as_int(cursor);
        return 0;
    }
    return 1;
}

/* --- 0x80214AA0: script command: one integer for an empty ship command --- */

/*
 * Departure from the decomp: the task record keeps
 * its retail 0x34-byte layout (field_script_runtime_init allocates 0x180 of them in 0x4E00 bytes),
 * so its cursor at +0x1C is a guest address (guest.h), as in script_command_parse's override;
 * the decomp reads the slot as a host pointer, which takes the cursor and the next
 * word as one address.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On the parse message (bit 0) it reads the command's operands after the command
 * word, stores the cursor back and hands the operands to ship_script_command_empty_c.
 */

/*
 * script_op_ship_empty_c: script command: one integer for an empty ship command.
 *
 * Game: calls ship_script_command_empty_c, which does nothing. A decoder of the field script interpreter: it reads
 *   its arguments from the script cursor and calls the ship battle function once.
 * In: the completion flags, the script state (cursor).
 * Out: whether the script continues.
 * Side effects: advances the cursor; as the callee.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s32 script_op_ship_empty_c(u32 flags, u8 *state) {
    GuestPtr *state_cursor = (GuestPtr *)(state + 0x1C);

    if ((flags & 1) != 0) {
        u8 *cursor = HOST(*state_cursor);
        s32 value;

        cursor += 4;
        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        *state_cursor = GUEST(cursor);
        ship_script_command_empty_c(value);
    }
    return 0;
}

/* --- 0x80214B28: script command: an id and an integer for an empty ship command --- */

/*
 * Departure from the decomp: the task record keeps
 * its retail 0x34-byte layout (field_script_runtime_init allocates 0x180 of them in 0x4E00 bytes),
 * so its cursor at +0x1C is a guest address (guest.h), as in script_command_parse's override;
 * the decomp reads the slot as a host pointer, which takes the cursor and the next
 * word as one address.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On the parse message (bit 0) it reads the command's operands after the command
 * word, stores the cursor back and hands the operands to ship_script_command_empty_pair.
 */

/*
 * script_op_ship_empty_pair: script command: an id and an integer for an empty ship command.
 *
 * Game: calls ship_script_command_empty_pair, which does nothing. A decoder of the field script interpreter: it reads
 *   its arguments from the script cursor and calls the ship battle function once.
 * In: the completion flags, the script state (cursor).
 * Out: whether the script continues.
 * Side effects: advances the cursor; as the callee.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s32 script_op_ship_empty_pair(u32 flags, u8 *state) {
    GuestPtr *state_cursor = (GuestPtr *)(state + 0x1C);

    if ((flags & 1) != 0) {
        u8 *cursor = HOST(*state_cursor);
        s32 decoded_first;
        u16 first;
        s32 second;

        cursor += 4;
        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            decoded_first = 0x7FFFFFFF;
        } else {
            decoded_first = ppc_fctiwz(script_eval_expression(&cursor));
        }
        first = decoded_first;

        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            second = 0x7FFFFFFF;
        } else {
            second = ppc_fctiwz(script_eval_expression(&cursor));
        }

        *state_cursor = GUEST(cursor);
        ship_script_command_empty_pair(first, second);
        return 0;
    }
    return 1;
}

/* --- 0x80214C04: script command: two optional integers for an empty ship command --- */

/*
 * Departure from the decomp: the task record keeps
 * its retail 0x34-byte layout (field_script_runtime_init allocates 0x180 of them in 0x4E00 bytes),
 * so its cursor at +0x1C is a guest address (guest.h), as in script_command_parse's override;
 * the decomp reads the slot as a host pointer, which takes the cursor and the next
 * word as one address.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On the parse message (bit 0) it reads the command's operands after the command
 * word, stores the cursor back and hands the operands to ship_script_command_empty_two_args.
 */

/*
 * script_op_ship_empty_two_args: script command: two optional integers for an empty ship command.
 *
 * Game: calls ship_script_command_empty_two_args, which does nothing. A decoder of the field script interpreter: it reads
 *   its arguments from the script cursor and calls the ship battle function once.
 * In: the completion flags, the script state (cursor).
 * Out: whether the script continues.
 * Side effects: advances the cursor; as the callee.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s32 script_op_ship_empty_two_args(u32 flags, u8 *state) {
    GuestPtr *state_cursor = (GuestPtr *)(state + 0x1C);

    if ((flags & 1) != 0) {
        u8 *cursor = HOST(*state_cursor);
        s32 first;
        s32 second;

        cursor += 4;
        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            first = 0x7FFFFFFF;
        } else {
            first = ppc_fctiwz(script_eval_expression(&cursor));
        }

        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            second = 0x7FFFFFFF;
        } else {
            second = ppc_fctiwz(script_eval_expression(&cursor));
        }

        *state_cursor = GUEST(cursor);
        ship_script_command_empty_two_args(first, second);
        return 0;
    }
    return 1;
}

/* --- 0x80214CDC: script command: opcode 0xC1: one integer for an empty ship command --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout (field_script_runtime_init
 * allocates 0x180 of them in 0x4E00 bytes), so its cursor at +0x1C is a guest
 * address (guest.h), as in script_command_parse's override; the decomp casts the u32 to a
 * pointer, which truncates a host address.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it reads an integer (the lbl_8034C388 sentinel float means
 * 0x7FFFFFFF, otherwise an expression, script_eval_expression) and stores the cursor, passes
 * the value to ship_script_command_empty_a (an empty function) and returns 0, inserting no record.
 * Otherwise it returns 1.
 */

/* Script opcode 0xC1 (script_opcode_table handler): read one optional integer and pass it
 * to ship_script_command_empty_a (an empty function). */
/*
 * script_op_ship_empty_a: script command: opcode 0xC1: one integer for an empty ship command.
 *
 * Game: calls ship_script_command_empty_a, which does nothing. A decoder of the field script interpreter: it reads
 *   its arguments from the script cursor and calls the ship battle function once.
 * In: the completion flags, the script state (cursor).
 * Out: whether the script continues.
 * Side effects: advances the cursor; as the callee.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s32 script_op_ship_empty_a(u32 flags, ScriptOpShipPartyMenuDropListState* state) {
    u8* cursor;
    s32 value;

    if (flags & 1) {
        cursor = (u8 *)HOST(state->cursor_1C);
        cursor += 4;
        if (3.4028235e38f == *(f32*)cursor) {
            cursor += 4;
            /* FLT_MAX in the operand stream means "no value". */
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        state->cursor_1C = GUEST(cursor);
        ship_script_command_empty_a(value);
        return 0;
    }

    return 1;
}

/* --- 0x80214D6C: script command: opcode 0xC0: one integer for an empty ship command --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout (field_script_runtime_init
 * allocates 0x180 of them in 0x4E00 bytes), so its cursor at +0x1C is a guest
 * address (guest.h), as in script_command_parse's override; the decomp casts the u32 to a
 * pointer, which truncates a host address.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it reads an integer (the lbl_8034C388 sentinel float means
 * 0x7FFFFFFF, otherwise an expression, script_eval_expression) and stores the cursor, passes
 * the value to ship_script_command_empty_b (an empty function) and returns 0, inserting no record.
 * Otherwise it returns 1.
 */

/* Script opcode 0xC0 (script_opcode_table handler): read one optional integer and pass it
 * to ship_script_command_empty_b (an empty function). */
/*
 * script_op_ship_empty_b: script command: opcode 0xC0: one integer for an empty ship command.
 *
 * Game: calls ship_script_command_empty_b, which does nothing. A decoder of the field script interpreter: it reads
 *   its arguments from the script cursor and calls the ship battle function once.
 * In: the completion flags, the script state (cursor).
 * Out: whether the script continues.
 * Side effects: advances the cursor; as the callee.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s32 script_op_ship_empty_b(u32 flags, ScriptOpShipPartyMenuDropListState* state) {
    u8* cursor;
    s32 value;

    if (flags & 1) {
        cursor = (u8 *)HOST(state->cursor_1C);
        cursor += 4;
        if (3.4028235e38f == *(f32*)cursor) {
            cursor += 4;
            /* FLT_MAX in the operand stream means "no value". */
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        state->cursor_1C = GUEST(cursor);
        ship_script_command_empty_b(value);
        return 0;
    }

    return 1;
}

/* --- 0x80214DFC: script command: opcode 0xBF: an object id for ship_view_figures --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout (field_script_runtime_init
 * allocates 0x180 of them in 0x4E00 bytes), so its cursor at +0x1C is a guest
 * address (guest.h), as in script_command_parse's override; the decomp casts the u32 to a
 * pointer, which truncates a host address.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it reads an integer (the lbl_8034C388 sentinel float means
 * 0x7FFFFFFF, otherwise an expression, script_eval_expression) and stores the cursor, passes
 * the value to ship_view_figures and returns 0, inserting no record. Otherwise it returns
 * 1.
 */

/* Script opcode 0xBF (script_opcode_table handler): read one optional integer and pass it
 * to ship_view_figures (battle data block for an object id). */
/*
 * script_op_ship_view_figures: script command: opcode 0xBF: an object id for ship_view_figures.
 *
 * Game: calls ship_view_figures. A decoder of the field script interpreter: it reads its arguments
 *   from the script cursor and calls the ship battle function once.
 * In: the completion flags, the script state (cursor).
 * Out: whether the script continues.
 * Side effects: advances the cursor; as the callee.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s32 script_op_ship_view_figures(u32 flags, ScriptOpShipPartyMenuDropListState* state) {
    u8* cursor;
    s32 value;

    if (flags & 1) {
        cursor = (u8 *)HOST(state->cursor_1C);
        cursor += 4;
        if (3.4028235e38f == *(f32*)cursor) {
            cursor += 4;
            /* FLT_MAX in the operand stream means "no value". */
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        state->cursor_1C = GUEST(cursor);
        ship_view_figures(value);
        return 0;
    }

    return 1;
}

/* --- 0x80214E8C: script command: opcode 0xAE: begin a route selection --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout (field_script_runtime_init
 * allocates 0x180 of them in 0x4E00 bytes), so its cursor at +0x1C is a guest
 * address (guest.h), as in script_command_parse's override; the decomp casts the u32 to a
 * pointer, which truncates a host address.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it reads an integer (the lbl_8034C388 sentinel float means
 * 0x7FFFFFFF, otherwise an expression, script_eval_expression) and stores the cursor, passes
 * the value to ship_route_selection_begin and returns 0, inserting no record. Otherwise it returns
 * 1.
 */

/* Script opcode 0xAE (script_opcode_table handler): read one optional integer and pass it
 * to ship_route_selection_begin. */
/*
 * script_op_ship_route_selection_begin: script command: opcode 0xAE: begin a route selection.
 *
 * Game: calls ship_route_selection_begin with the integer. A decoder of the field script interpreter: it reads
 *   its arguments from the script cursor and calls the ship battle function once.
 * In: the completion flags, the script state (cursor).
 * Out: whether the script continues.
 * Side effects: advances the cursor; as the callee.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s32 script_op_ship_route_selection_begin(u32 flags, ScriptOpShipPartyMenuDropListState* state) {
    u8* cursor;
    s32 value;

    if (flags & 1) {
        cursor = (u8 *)HOST(state->cursor_1C);
        cursor += 4;
        if (3.4028235e38f == *(f32*)cursor) {
            cursor += 4;
            /* FLT_MAX in the operand stream means "no value". */
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        state->cursor_1C = GUEST(cursor);
        ship_route_selection_begin(value);
        return 0;
    }

    return 1;
}

/* --- 0x80214F1C: script command: opcode 0xAD: allocate the route entries --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout (field_script_runtime_init
 * allocates 0x180 of them in 0x4E00 bytes), so its cursor at +0x1C is a guest
 * address (guest.h), as in script_command_parse's override; the decomp casts the u32 to a
 * pointer, which truncates a host address.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it reads an integer (the lbl_8034C388 sentinel float means
 * 0x7FFFFFFF, otherwise an expression, script_eval_expression) and stores the cursor, passes
 * the value to ship_route_entries_allocate and returns 0, inserting no record. Otherwise it returns
 * 1.
 */

/* Script opcode 0xAD (script_opcode_table handler): read one optional integer and pass it
 * to ship_route_entries_allocate. */
/*
 * script_op_ship_route_entries_allocate: script command: opcode 0xAD: allocate the route entries.
 *
 * Game: calls ship_route_entries_allocate with the integer. A decoder of the field script
 *   interpreter: it reads its arguments from the script cursor and calls the ship battle function
 *   once.
 * In: the completion flags, the script state (cursor).
 * Out: whether the script continues.
 * Side effects: advances the cursor; as the callee.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s32 script_op_ship_route_entries_allocate(u32 flags, ScriptOpShipPartyMenuDropListState* state) {
    u8* cursor;
    s32 value;

    if (flags & 1) {
        cursor = (u8 *)HOST(state->cursor_1C);
        cursor += 4;
        if (3.4028235e38f == *(f32*)cursor) {
            cursor += 4;
            /* FLT_MAX in the operand stream means "no value". */
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        state->cursor_1C = GUEST(cursor);
        ship_route_entries_allocate(value);
        return 0;
    }

    return 1;
}

/* --- 0x80214FAC: script command: opcode 0xAC: give a route entry its state record --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout (field_script_runtime_init
 * allocates 0x180 of them in 0x4E00 bytes), so its cursor at +0x1C is a guest
 * address (guest.h), as in script_command_parse's override; the decomp casts the u32 to a
 * pointer, which truncates a host address.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it reads an integer (the lbl_8034C388 sentinel float means
 * 0x7FFFFFFF, otherwise an expression, script_eval_expression) and stores the cursor, passes
 * the value to ship_route_entry_init_state and returns 0, inserting no record. Otherwise it returns
 * 1.
 */

/* Script opcode 0xAC (script_opcode_table handler): read one optional integer and pass it
 * to ship_route_entry_init_state. */
/*
 * script_op_ship_route_entry_init_state: script command: opcode 0xAC: give a route entry its state record.
 *
 * Game: calls ship_route_entry_init_state with the integer. A decoder of the field script interpreter: it reads
 *   its arguments from the script cursor and calls the ship battle function once.
 * In: the completion flags, the script state (cursor).
 * Out: whether the script continues.
 * Side effects: advances the cursor; as the callee.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s32 script_op_ship_route_entry_init_state(u32 flags, ScriptOpShipPartyMenuDropListState* state) {
    u8* cursor;
    s32 value;

    if (flags & 1) {
        cursor = (u8 *)HOST(state->cursor_1C);
        cursor += 4;
        if (3.4028235e38f == *(f32*)cursor) {
            cursor += 4;
            /* FLT_MAX in the operand stream means "no value". */
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        state->cursor_1C = GUEST(cursor);
        ship_route_entry_init_state(value);
        return 0;
    }

    return 1;
}

/* --- 0x8021503C: script command: opcode 0xAB: pause the ship battle clock --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout (field_script_runtime_init allocates
 * 0x180 of them in 0x4E00 bytes), so its cursor at +0x1C is a guest address
 * (guest.h), as in script_command_parse's override; the decomp's `u8 *` member would move to
 * +0x20 on a 64-bit host.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it steps the cursor past the opcode word, calls ship_clock_pause with
 * the old cursor (which it ignores) and returns 0, inserting no record. Otherwise it
 * returns 1.
 */

/* Script opcode 0xAB (script_opcode_table handler): consume the opcode word and run
 * ship_clock_pause once; the old cursor it receives is ignored. */
/*
 * script_op_ship_clock_pause: script command: opcode 0xAB: pause the ship battle clock.
 *
 * Game: calls ship_clock_pause. A decoder of the field script interpreter: it reads its arguments from
 *   the script cursor and calls the ship battle function once.
 * In: the completion flags, the script state (cursor).
 * Out: whether the script continues.
 * Side effects: advances the cursor; as the callee.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
int script_op_ship_clock_pause(u32 message, ScriptOpShipPartyMenuDropListState* state) {
    u8* cursor;

    /* Bit 0 of the message word is the parse message; returning 0 inserts no record. */
    if (message & 1) {
        cursor = (u8 *)HOST(state->cursor_1C);
        state->cursor_1C = GUEST(cursor + 4);
        ship_clock_pause(cursor);
        return 0;
    }
    return 1;
}

/* --- 0x8021507C: script command: opcode 0xAA: resume the ship battle clock --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout (field_script_runtime_init allocates
 * 0x180 of them in 0x4E00 bytes), so its cursor at +0x1C is a guest address
 * (guest.h), as in script_command_parse's override; the decomp's `u8 *` member would move to
 * +0x20 on a 64-bit host.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it steps the cursor past the opcode word, calls ship_clock_resume with
 * the old cursor (which it ignores) and returns 0, inserting no record. Otherwise it
 * returns 1.
 */

/* Script opcode 0xAA (script_opcode_table handler): consume the opcode word and run
 * ship_clock_resume once; the old cursor it receives is ignored. */
/*
 * script_op_ship_clock_resume: script command: opcode 0xAA: resume the ship battle clock.
 *
 * Game: calls ship_clock_resume. A decoder of the field script interpreter: it reads its arguments from
 *   the script cursor and calls the ship battle function once.
 * In: the completion flags, the script state (cursor).
 * Out: whether the script continues.
 * Side effects: advances the cursor; as the callee.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
int script_op_ship_clock_resume(u32 message, ScriptOpShipPartyMenuDropListState* state) {
    u8* cursor;

    /* Bit 0 of the message word is the parse message; returning 0 inserts no record. */
    if (message & 1) {
        cursor = (u8 *)HOST(state->cursor_1C);
        state->cursor_1C = GUEST(cursor + 4);
        ship_clock_resume(cursor);
        return 0;
    }
    return 1;
}

/* --- 0x802150BC: script command: opcode 0xA7: open the party menu once --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout (field_script_runtime_init allocates
 * 0x180 of them in 0x4E00 bytes), so its cursor at +0x1C is a guest address
 * (guest.h), as in script_command_parse's override; the decomp's `u8 *` member would move to
 * +0x20 on a 64-bit host.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it steps the cursor past the opcode word, calls ship_party_menu_enter_once with
 * the old cursor (which it ignores) and returns 0, inserting no record. Otherwise it
 * returns 1.
 */

/* Script opcode 0xA7 (script_opcode_table handler): consume the opcode word and run
 * ship_party_menu_enter_once once; the old cursor it receives is ignored. */
/*
 * script_op_ship_party_menu_enter: script command: opcode 0xA7: open the party menu once.
 *
 * Game: calls ship_party_menu_enter_once. A decoder of the field script interpreter: it reads its arguments from
 *   the script cursor and calls the ship battle function once.
 * In: the completion flags, the script state (cursor).
 * Out: whether the script continues.
 * Side effects: advances the cursor; as the callee.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
int script_op_ship_party_menu_enter(u32 message, ScriptOpShipPartyMenuDropListState* state) {
    u8* cursor;

    /* Bit 0 of the message word is the parse message; returning 0 inserts no record. */
    if (message & 1) {
        cursor = (u8 *)HOST(state->cursor_1C);
        state->cursor_1C = GUEST(cursor + 4);
        ship_party_menu_enter_once(cursor);
        return 0;
    }
    return 1;
}

/* --- 0x802150FC: script command: five integers for an enemy action --- */

/*
 * Departure from the decomp: the task record keeps
 * its retail 0x34-byte layout (field_script_runtime_init allocates 0x180 of them in 0x4E00 bytes),
 * so its cursor at +0x1C is a guest address (guest.h), as in script_command_parse's override;
 * the decomp reads the slot as a host pointer, which takes the cursor and the next
 * word as one address.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On the parse message (bit 0) it reads the command's operands after the command
 * word, stores the cursor back and hands the operands to ship_script_place_enemy_action.
 */

/*
 * script_op_ship_place_enemy_action: script command: five integers for an enemy action.
 *
 * Game: calls ship_script_place_enemy_action. A decoder of the field script interpreter: it reads
 *   its arguments from the script cursor and calls the ship battle function once.
 * In: the completion flags, the script state (cursor).
 * Out: whether the script continues.
 * Side effects: advances the cursor; as the callee.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s32 script_op_ship_place_enemy_action(u32 flags, u8 *state)
{
    GuestPtr *state_cursor = (GuestPtr *)(state + 0x1C);

    if ((flags & 1) != 0) {
        u8 *cursor = HOST(*state_cursor);
        s32 first;
        s32 second;
        s32 third;
        s32 fourth;
        s32 fifth;

        cursor += 4;
        first = ReadInteger(&cursor);
        second = ReadInteger(&cursor);
        third = ReadInteger(&cursor);
        fourth = ReadInteger(&cursor);
        fifth = ReadInteger(&cursor);
        *state_cursor = GUEST(cursor);
        ship_script_place_enemy_action(first, second, third, fourth, fifth);
        return 0;
    }
    return 1;
}

/* --- 0x8021528C: script command: bind the camera path's ships --- */

/*
 * Departure from the decomp: the task record keeps
 * its retail 0x34-byte layout (field_script_runtime_init allocates 0x180 of them in 0x4E00 bytes),
 * so its cursor at +0x1C is a guest address (guest.h), as in script_command_parse's override;
 * the decomp reads the slot as a host pointer, which takes the cursor and the next
 * word as one address.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On the parse message (bit 0) it reads the command's operands after the command
 * word, stores the cursor back and hands the operands to ship_scene_bind_camera_path_ships.
 */

/*
 * script_op_ship_bind_camera_path_ships: script command: bind the camera path's ships.
 *
 * Game: calls ship_scene_bind_camera_path_ships. A decoder of the field script interpreter: it
 *   reads its arguments from the script cursor and calls the ship battle function once.
 * In: the completion flags, the script state (cursor).
 * Out: whether the script continues.
 * Side effects: advances the cursor; as the callee.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s32 script_op_ship_bind_camera_path_ships(u32 flags, u8 *state)
{
    GuestPtr *state_cursor = (GuestPtr *)(state + 0x1C);

    if ((flags & 1) != 0) {
        u8 *cursor = HOST(*state_cursor);
        u32 first;
        s32 second;

        cursor += 4;
        first = ReadInteger(&cursor);
        second = ReadInteger(&cursor);
        *state_cursor = GUEST(cursor);
        ship_scene_bind_camera_path_ships(first, second);
        return 0;
    }
    return 1;
}

/* --- 0x80215368: script command: link a ship to a route --- */

/*
 * Departure from the decomp: the task record keeps
 * its retail 0x34-byte layout (field_script_runtime_init allocates 0x180 of them in 0x4E00 bytes),
 * so its cursor at +0x1C is a guest address (guest.h), as in script_command_parse's override;
 * the decomp reads the slot as a host pointer, which takes the cursor and the next
 * word as one address.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On the parse message (bit 0) it reads the command's operands after the command
 * word, stores the cursor back and hands the operands to ship_link_to_route.
 */

/*
 * script_op_ship_link_to_route: script command: link a ship to a route.
 *
 * Game: calls ship_link_to_route. A decoder of the field script interpreter: it reads its
 *   arguments from the script cursor and calls the ship battle function once.
 * In: the completion flags, the script state (cursor).
 * Out: whether the script continues.
 * Side effects: advances the cursor; as the callee.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s32 script_op_ship_link_to_route(u32 flags, u8 *state)
{
    GuestPtr *state_cursor = (GuestPtr *)(state + 0x1C);

    if ((flags & 1) != 0) {
        u8 *cursor = HOST(*state_cursor);
        u16 first;
        s32 second;

        cursor += 4;
        first = (u16)ReadInteger(&cursor);
        second = ReadInteger(&cursor);
        *state_cursor = GUEST(cursor);
        ship_link_to_route(first, second);
        return 0;
    }
    return 1;
}

/* --- 0x80215444: script command: eight byte pairs for the halfword table --- */

/*
 * Departure from the decomp: the task record keeps
 * its retail 0x34-byte layout (field_script_runtime_init allocates 0x180 of them in 0x4E00 bytes),
 * so its cursor at +0x1C is a guest address (guest.h), as in script_command_parse's override;
 * the decomp reads the slot as a host pointer, which takes the cursor and the next
 * word as one address.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On the parse message (bit 0) it reads the command's operands after the command
 * word, stores the cursor back and hands the operands to ship_script_copy_byte_pairs.
 */

/*
 * script_op_ship_copy_byte_pairs: script command: eight byte pairs for the halfword table.
 *
 * Game: calls ship_script_copy_byte_pairs. A decoder of the field script interpreter: it reads its arguments from
 *   the script cursor and calls the ship battle function once.
 * In: the completion flags, the script state (cursor).
 * Out: whether the script continues.
 * Side effects: advances the cursor; as the callee.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s32 script_op_ship_copy_byte_pairs(u32 flags, u8 *state)
{
    GuestPtr *state_cursor = (GuestPtr *)(state + 0x1C);

    if ((flags & 1) != 0) {
        u8 *cursor = HOST(*state_cursor);
        ScriptOpShipCopyBytePairsDecodedValues values;
        s32 i;

        cursor += 4;
        values.value = ReadInteger(&cursor);
        for (i = 0; i < 8; i++) {
            values.first[i] = (u8)ReadInteger(&cursor);
            values.second[i] = (u8)ReadInteger(&cursor);
        }

        *state_cursor = GUEST(cursor);
        ship_script_copy_byte_pairs(&values);
        return 0;
    }
    return 1;
}

/* --- 0x80215590: script command: a fixed-layout parameter record --- */

/*
 * Departure from the decomp: the task record keeps
 * its retail 0x34-byte layout (field_script_runtime_init allocates 0x180 of them in 0x4E00 bytes),
 * so its cursor at +0x1C is a guest address (guest.h), as in script_command_parse's override;
 * the decomp reads the slot as a host pointer, which takes the cursor and the next
 * word as one address.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On the parse message (bit 0) it reads the command's operands after the command
 * word, stores the cursor back and hands the operands to ship_script_publish_parameter_record.
 */

/*
 * script_op_ship_parameter_record: script command: a fixed-layout parameter record.
 *
 * Game: decodes the mixed integers and floats and calls ship_script_publish_parameter_record. A decoder of the field script
 *   interpreter: it reads its arguments from the script cursor and calls the ship battle function
 *   once.
 * In: the completion flags, the script state (cursor).
 * Out: whether the script continues.
 * Side effects: advances the cursor; as the callee.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s32 script_op_ship_parameter_record(u32 message, u8 *state)
{
    GuestPtr *state_cursor = (GuestPtr *)(state + 0x1C);

    /* Bit 0 of the message word is the parse message. */
    if ((message & 1) != 0) {
        u8 *cursor = HOST(*state_cursor);
        ScriptOpShipParameterRecordDecodedValues values;

        cursor += 4;
        values.first = (u16)ReadInteger(&cursor);
        values.integers[0] = ReadInteger(&cursor);
        values.integers[1] = ReadInteger(&cursor);
        values.integers[2] = ReadInteger(&cursor);
        values.integers[3] = ReadInteger(&cursor);
        values.integers[4] = ReadInteger(&cursor);
        values.integers[5] = ReadInteger(&cursor);
        values.integers[6] = ReadInteger(&cursor);
        values.second = (u16)ReadInteger(&cursor);
        values.shorts[0] = (u16)ReadInteger(&cursor);
        values.shorts[1] = (u16)ReadInteger(&cursor);
        values.shorts[2] = (u16)ReadInteger(&cursor);
        values.shorts[3] = (u16)ReadInteger(&cursor);
        values.scalars[0] = script_eval_expression(&cursor);
        values.scalars[1] = script_eval_expression(&cursor);
        values.scalars[2] = script_eval_expression(&cursor);
        values.scalars[3] = script_eval_expression(&cursor);
        values.trailing[0] = (u16)ReadInteger(&cursor);
        values.trailing[1] = (u16)ReadInteger(&cursor);

        *state_cursor = GUEST(cursor);
        ship_script_publish_parameter_record(&values);
        return 0;
    }
    return 1;
}
