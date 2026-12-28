/*
 * script_flow: script commands that wait, call and return, and the particle-effect request..
 */

#include "float_convert.h"
#include "guest.h"
#include "loader.h"
#include "script_data.h"
#include "magic_record.h"
#include "item_record.h"
#include "game_progress.h"
#include "vec3f.h"
#include "field_puzzle_message_block.h"
#include "field_actor.h"
#include "task.h"

typedef signed char s8;
typedef unsigned char u8;
typedef signed short s16;
typedef signed int s32;
typedef unsigned int u32;
typedef float f32;
typedef unsigned short u16;

typedef struct ScriptCmdParticleRequestSub {
    char pad_00[0x1C];
    GuestPtr field_1C; /* vertices */
    GuestPtr field_20; /* particles */
    char pad_24[0x64];
} ScriptCmdParticleRequestSub;

typedef struct ScriptCmdParticleRequestState {
    char pad_00[0x8];
    s32 field_08;
    char pad_0C[0x4];
    s16 retry;
    char pad_12[0xA];
    unsigned int cursor /* guest address: u8 * */;
    s32 field_20;
    s32 field_24;
    s32 field_28;
    s32 field_2C;
    unsigned int obj /* guest address: ScriptCmdParticleRequestObj * */;
} ScriptCmdParticleRequestState;

typedef struct ScriptCmdWaitTicksState {
    char pad_0[0x4];
    s32 field_04;
    char pad_8[0x14];
    GuestPtr cursor;
} ScriptCmdWaitTicksState;

typedef struct ScriptCmdRegisterPayloadState {
    char pad_0[0x1c];
    GuestPtr cursor;
} ScriptCmdRegisterPayloadState;

typedef struct ParserState {
    u8 pad_00[0x1C];
    GuestPtr cursor_1C;
} ParserState;

typedef struct ScriptCmdEndTickState {
    u8 pad_00[4];
    int field_04;
    u8 pad_08[0x14];
    GuestPtr cursor_1C;
} ScriptCmdEndTickState;

typedef struct ScriptCmdReturnParserState {
    u32 fields_00[7];
    u32 cursor;
} ScriptCmdReturnParserState;

typedef struct ScriptCmdReturnBattleRouteState {
    unsigned char pad_0000[0xA];
    s16 field_000A;
    unsigned char pad_000C[0x1868];
    u32 field_1874;
    unsigned char pad_1878[2];
    s16 return_depth_187A;
    u32 return_cursors[0x21];
} ScriptCmdReturnBattleRouteState;

typedef struct BattleRouteState {
    u8 pad_0000[0x187A];
    s16 return_depth_187A;
    GuestPtr return_cursors_187C[0x21];
} BattleRouteState;

typedef struct ScriptCmdGotoStream {
    u8 padding_00[0x1C];
    GuestPtr cursor_1C;
} ScriptCmdGotoStream;

typedef struct ScriptCmdSetRouteFloatBattleRouteState {
    u8 pad_0000[0x1674];
    f32 values_1674[1];
} ScriptCmdSetRouteFloatBattleRouteState;

typedef struct ScriptCmdSetBattleSettingBattleRouteState {
    u8 pad_0000[0x1544];
    s32 values_1544[2];
} ScriptCmdSetBattleSettingBattleRouteState;

typedef struct StreamState {
    unsigned char pad[0x1C];
    GuestPtr cursor;
} StreamState;

typedef struct ScriptVariables {
    u8 pad_0000[0x1544];
    s32 values_1544[0x4C];
    f32 values_1674[1];
} ScriptVariables;

typedef struct ScriptSlotFindByIdEntry {
    s32 active;
    s32 identifier;
} ScriptSlotFindByIdEntry;

typedef struct ScriptSlotFindByIdGlobal {
    u8 pad_00[0x18];
    ScriptSlotFindByIdEntry entries[0x100];
} ScriptSlotFindByIdGlobal;

typedef struct ScriptSlotReserveGlobal {
    u8 pad_00[0x18];
    ScriptSlotFindByIdEntry slots[0x100];
} ScriptSlotReserveGlobal;

typedef struct FieldScriptSceneTeardownScene {
    GuestPtr model_00;
    u8 pad_04[4];
    s16 cursor_08;
    s16 cursor_0A;
    u8 pad_0C[4];
    GuestPtr model_10;
    u8 pad_14[0x820 - 0x14];
    GuestPtr model_820;
    s32 state_824;
    u8 pad_828[0x1548 - 0x828];
    s32 level_1548;
    u8 pad_154C[0x18];
    s32 zero_1564;
    s32 zero_1568;
    s32 mask_156C;
    s32 zero_1570;
    s32 zero_1574;
    s32 zero_1578;
    u8 pad_157C[0x15D0 - 0x157C];
    s32 mask_15D0;
    u8 pad_15D4[0x191C - 0x15D4];
    s32 flag_191C;
} FieldScriptSceneTeardownScene;

typedef struct FieldScriptSceneTeardownRuntime {
    u8 pad_00[0x80];
    u32 flags_80;
    u32 flags_84;
    u32 flags_88;
    u8 pad_8C[0xE8 - 0x8C];
    s32 counters_E8[6];
} FieldScriptSceneTeardownRuntime;

typedef struct FieldScriptSceneTeardownState {
    u8 pad_00[0x80];
    u8 slots_80[128];
} FieldScriptSceneTeardownState;

typedef struct ScriptCameraPathFreePair {
    void *first;
    void *second;
} ScriptCameraPathFreePair;

typedef struct ScriptCameraPathFreeObject {
    u32 count;
    u32 field_04;
    void *field_08;
    void **field_0C;
    ScriptCameraPathFreePair *field_10;
    void **field_14;
    ScriptCameraPathFreePair *field_18;
    void *field_1C;
} ScriptCameraPathFreeObject;

typedef struct ScriptCameraPathAdvancePair {
    Vec3f *vectors[2];
} ScriptCameraPathAdvancePair;

typedef struct ScriptCameraPathAdvanceState {
    u32 count;
    u32 index;
    s32 *times;
    Vec3f **first;
    ScriptCameraPathAdvancePair *second;
    Vec3f **third;
    ScriptCameraPathAdvancePair *fourth;
    f32 *angles;
} ScriptCameraPathAdvanceState;

typedef struct ScriptCameraPathAdvanceGlobal {
    u8 pad_0000[0x18FC];
    Vec3f vector_18FC;
    s32 angles_1908[3];
    GuestPtr state_1914;
    s32 time_1918;
} ScriptCameraPathAdvanceGlobal;

typedef struct FieldScriptRuntimeInitPair {
    s32 field_00;
    s32 field_04;
} FieldScriptRuntimeInitPair;

typedef struct FieldScriptRuntimeInitGlobal {
    u32 field_00;
    GuestPtr field_04;
    u8 pad_08[2];
    u16 field_0A;
    u32 field_0C;
    GuestPtr field_10;
    GuestPtr field_14;
    FieldScriptRuntimeInitPair slots[0x100];
    u32 field_818;
    u8 pad_81C[0x1058];
    u32 field_1874;
    u16 field_1878;
    u16 field_187A;
    u8 pad_187C_tail[0x98];
    GuestPtr field_1914;
} FieldScriptRuntimeInitGlobal;

typedef struct ScriptSetVariable15BattleRouteState {
    u8 pad_0000[0x1580];
    s32 field_1580;
} ScriptSetVariable15BattleRouteState;

typedef struct State {
    u8 pad_00[4];
    u32 status;
    u8 pad_08[0x14];
    GuestPtr cursor_1C;
    u8 pad_20[0x10];
    GuestPtr name;
} State;

typedef struct ScriptCmdDispatchResourceState {
    u8 pad_00[0x1c];
    GuestPtr cursor_1C;
} ScriptCmdDispatchResourceState;

_Static_assert(sizeof(ScriptCmdParticleRequestSub) == 0x88, "the effect state is 0x88 retail bytes");
_Static_assert(sizeof(ScriptCmdWaitTicksState) == 0x20, "the task record cursor is at +0x1C");
_Static_assert(sizeof(ScriptCmdRegisterPayloadState) == 0x20, "the task record cursor is at +0x1C");
_Static_assert(sizeof(ParserState) == 0x20, "the task record cursor is at +0x1C");
_Static_assert(sizeof(ScriptCmdEndTickState) == 0x20, "the task record cursor is at +0x1C");
_Static_assert(sizeof(BattleRouteState) == 0x1900, "the return stack ends at field_script_state+0x1900");
_Static_assert(sizeof(ScriptCmdGotoStream) == 0x20, "the task record cursor is at +0x1C");
_Static_assert(sizeof(StreamState) == 0x20, "the task record cursor is at +0x1C");
_Static_assert(sizeof(FieldScriptSceneTeardownScene) == 0x1920, "field_script_state is 0x1920 bytes");
_Static_assert(sizeof(ScriptCameraPathAdvanceGlobal) == 0x191C, "the camera fields end at field_script_state+0x191C");
_Static_assert(sizeof(FieldScriptRuntimeInitGlobal) == 0x1918, "the runtime fields end at field_script_state+0x1918");
_Static_assert(sizeof(State) == 0x34, "a task record is 0x34 bytes");
_Static_assert(sizeof(ScriptCmdDispatchResourceState) == 0x20, "the task record cursor is at +0x1C");

extern char growth_file_name[];
extern char particle_request_messages[];
extern char field_script_runtime_init_message[];
extern const char script_cmd_call_message[];
extern char script_cmd_undefined_message[];
extern char script_stack_message[];
extern char field_script_load_message1[];
extern char field_script_load_message2[];
extern u8 ship_item_records[];
extern u8 party_derived_stats[];
extern s16 field_script_state[];
extern FieldScriptSceneTeardownState script_byte_variables;
extern u32 event_flag_bits[];
extern u8 growth_file[];
extern char *sound_file_path_prefix;
extern s32 field_left_for_stage;
extern void* growth_tables;
extern s32 script_wait_tick_count;
extern s32 script_wait_tick_elapsed;
extern s32 discovery_particle_count;
extern const char script_sound_path_suffix[];

extern int __cntlzw(u32 value);
extern void screen_transition_release(u8 *cursor);
extern void screen_transition_release_and_clear(void);
extern s32 field_message_post(s32 field0, s32 field4, s32 field8, s32 fieldC);
extern void* file_load_whole(const char* path);
extern void file_load_into_buffer_waiting(void *object, void *buffer, u32 size);
extern void stepped_loader_release_forward(void *object);
extern u8 *file_open_forward(const char *path);
extern void debug_print_compiled_out(const char *format, ...);
extern void words_copy_block(void* dst, const void* src, s32 size);
extern void words_clear_block(void *buffer, u32 size);
extern void arena_free_list0(void *ptr);
extern void arena_free_list0_clone(void* resource);
extern void *arena_allocate_counted_list0(s32 count, s32 size);
extern void party_work_out_vyse_title(void);
extern void party_refresh_summary(void);
extern void party_member_reset_from_growth(s32 index);
extern void inventory_take_item(int value);
extern void inventory_add_item(int value);
extern void inventory_add_to_list(s32 item_id_wide, s32 mode);
extern void inventory_take_category0(int value_wide);
extern void inventory_add_category0(s32 value_wide);
extern void party_store_reset(void* ptr);
extern void growth_tables_load(void);
extern s32 party_use_from_menu(s32 slot, s32 first, s32 kind, s32 value, s32 all);
extern s32 ship_item_apply_effect(s32 value, s32 kind);
extern s32 party_member_record(s32 index, s32 value, int kind_wide);
extern void party_member_apply_item_restore(s32 unused0, s32 member, s32 magic_index);
extern s32 inventory_query_compare_priority(void* lhs, void* rhs);
extern void* party_member_exp_to_next_level(s32 slot);
extern void cupil_change_form(s32 command);
extern s32 inventory_owned_count(s32 item_id);
extern s32 moonberry_owned_count(void);
extern s32 resource_group_ids_all_status_one(s32 group_index);
extern void script_command_post_object(ScriptCmdParticleRequestState *state, s32 type, s32 identifier, s32 tag, s32 next_id, FieldPuzzleMessageBlock *obj);
extern s32 script_call_queue_deferred(s32 value, u8 *payload);
extern void script_rumble_state_reset(void);
extern void bezier_cubic_evaluate(f32 first, f32 second, Vec3f *a, Vec3f *b, Vec3f *c, Vec3f *d, Vec3f *out);
extern void points_to_rotation(Vec3f *first, Vec3f *second, s32 *out);
extern int sound_track_none_loading(void *unused_path);
extern void sound_track_start_loading(void *path);
extern void audio_stream_pump_queue(const char *path);
extern void ship_stats_selectors_apply_shared(void);
extern void ship_stats_entry_state_reset(void);
extern u32 fn_8025A1A4(f32 value);
extern s32 game_rand(void);
extern void fn_8025F0B0(char *dst, const char *src);
extern void fn_8025F120(char *dst, const char *src);
extern void *memcpy(void *destination, const void *source, u32 size);
extern void *memset(void *destination, s32 value, u32 size);
extern __SIZE_TYPE__ strlen(const char *str);

s32 script_cmd_particle_request(u32 flags, ScriptCmdParticleRequestState *state);
s32 script_cmd_wait_ticks(u32 flags, ScriptCmdWaitTicksState *state);
s32 script_cmd_register_payload(u32 flags, ScriptCmdRegisterPayloadState *state);
int script_cmd_16_stub(void);
s32 script_cmd_take_item(s32 unused0, u8* script_task);
s32 script_cmd_add_item(s32 unused0, u8* script_task);
s32 script_cmd_flag_toggle(u32 unused, ParserState* state);
s32 script_cmd_flag_clear(u32 unused, ParserState* state);
s32 script_cmd_flag_set(u32 unused, ParserState* state);
int script_cmd_end_tick(void* unused, ScriptCmdEndTickState* state);
int script_cmd_return(void *unused, ScriptCmdReturnParserState *state);
int script_cmd_call(void* unused, ParserState* state);
int script_cmd_goto(void *unused, ScriptCmdGotoStream *stream);
s32 script_cmd_set_route_float(u32 unused, ParserState* state);
s32 script_cmd_set_battle_setting(u32 unused, ParserState* state);
s32 script_cmd_set_indexed_byte(u32 unused, ParserState* state);
s32 script_cmd_switch(u32 unused, ParserState* state);
s32 script_cmd_if(u32 unused, ParserState* state);
int script_cmd_skip_to_marker(void* unused, StreamState* state);
int script_cmd_undefined(void);
f32 script_eval_expression(u8 **cursor);
s16 script_slot_find_by_id(s32 identifier);
s16 script_slot_reserve(s32 identifier);
s32 field_script_load(const char *path);
s32 field_script_scene_teardown(void);
void script_camera_path_free(void);
void script_camera_path_advance(void);
s32 field_script_runtime_init(void);
void script_set_variable15(s32 value);
s32 script_cmd_wait_resource(u32 flags, State *state);
s32 script_cmd_dispatch_resource(u32 flags, ScriptCmdDispatchResourceState *state);
int script_cmd_release_transition(u32 flags, ParserState *state);

/* --- 0x801F5468: script command 175: particle-effect request --- */

/*
 * Departure from the decomp: the request block (0x44 bytes) and its work record (0x88 bytes, the effect state
 * discovery_particle_task runs, src/game/include/effect_state.h) keep their retail layout, so the block's
 * +0x1C and the work record's +0x1C and +0x20 (its vertex and particle arrays) are guest
 * addresses (guest.h), as discovery_card_start_particles stores them. The decomp's host pointers put them
 * at other offsets than discovery_particle_task's family read them. Otherwise the decomp unit
 * through its transforms (the task record at retail layout).
 * Port rule: preserve retail ABI and data assumptions; decision 0008 (see
 * the development notes).
 */

/*
 * script_cmd_particle_request: script command 175: posts a particle-effect request and waits for it.
 *
 * Game: runs the same particle effect as the discovery card's (the sparks around a found
 *   landmark, docs/game/world-map.md "Discoveries"): discovery_card_start_particles inserts a type-175 task
 *   record, which this handler then services. Which other scripts use the command is not
 *   recorded.
 * In: flags (1 setup, 2 update, 8 teardown; low 16 bits); state, the script task record
 *   (retail 0x34-byte layout: handle +0x08, retry count +0x10, cursor +0x1C, arguments
 *   +0x20..+0x2C, request block +0x30, guest addresses). The script supplies a count
 *   (FLT_MAX sentinel = 0x7FFFFFFF) and one more value it skips.
 * Out: 0 once the request reports kind 2 (done) and its buffers are freed; 1 otherwise, and
 *   1 after a teardown.
 * Side effects: setup allocates the 0x44-byte request, its 0x88-byte effect state
 *   (src/game/include/effect_state.h) and the vertex and particle arrays (discovery_particle_count x 0x40 and
 *   x 0x58), and prepares a type-6 request with tag 0x28 (script_command_post_object); update creates the
 *   handle (field_message_post, asserting after five retries); done or teardown frees the buffers.
 * Confirmed: the discovery effect's family crashed in discovery_particles_spawn on the first discovery
 *   (the Pirate's Grave) in Endymion's world-map session; after the effect state went to
 *   retail layout the event plays frame-aligned with Dolphin from the same save (PR #71;
 *   the development notes "Play the game to find crashes no route reaches").
 */
s32 script_cmd_particle_request(u32 flags, ScriptCmdParticleRequestState *state) {
    u32 local_flags;
    FieldPuzzleMessageBlock *obj;
    s32 value;
    u16 count;
    ScriptCmdParticleRequestSub *sub;
    u8 *cursor;
    char *strings;
    void *alloc;

    local_flags = flags & 0xffff;
    strings = particle_request_messages;
    obj = ((FieldPuzzleMessageBlock *)skies_host_address(state->obj));

    if (local_flags & 1) {
        cursor = ((u8 *)skies_host_address(state->cursor)) + 4;
        obj = arena_allocate_counted_list0(1, 0x44);
        if (obj == 0) {
            debug_print_compiled_out(strings + 0x44, strings + 0x5C, 0x6D);
        }
        state->obj = skies_guest_address(obj);

        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7fffffff;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        obj->identifier = value;
        count = obj->identifier;

        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
        } else {
            script_eval_expression(&cursor);
        }
        state->cursor = skies_guest_address(cursor);

        sub = arena_allocate_counted_list0(1, 0x88);
        if (sub == 0) {
            debug_print_compiled_out(strings + 0x44, strings + 0x5C, 0x7C);
        }
        alloc = arena_allocate_counted_list0(1, discovery_particle_count * 0x58);
        sub->field_20 = skies_guest_address(alloc);
        if (alloc == 0) {
            debug_print_compiled_out(strings + 0x44, strings + 0x5C, 0x7F);
        }
        alloc = arena_allocate_counted_list0(1, discovery_particle_count << 6);
        sub->field_1C = skies_guest_address(alloc);
        if (alloc == 0) {
            debug_print_compiled_out(strings + 0x44, strings + 0x5C, 0x82);
        }
        obj->sub = skies_guest_address(sub);
        script_command_post_object(state, 6, count, 0x28, field_script_state[4], obj);
    }

    if (local_flags & 2) {
        if (state->field_08 == 0) {
            state->field_08 = field_message_post(state->field_20, state->field_24, state->field_28, state->field_2C);
            if (state->retry++ >= 5) {
                debug_print_compiled_out(strings + 0x6C, strings + 0x5C, 0x98);
            }
        } else if (obj->field_00 == 2) {
            sub = (ScriptCmdParticleRequestSub *)skies_host_address(obj->sub);
            if (sub->field_1C != 0) {
                arena_free_list0(skies_host_address(sub->field_1C));
                sub->field_1C = 0;
            }
            if (sub->field_20 != 0) {
                arena_free_list0(skies_host_address(sub->field_20));
                sub->field_20 = 0;
            }
            if (sub != 0) {
                arena_free_list0(sub);
            }
            return 0;
        }
    }

    if (local_flags & 8) {
        sub = (ScriptCmdParticleRequestSub *)skies_host_address(obj->sub);
        if (sub->field_1C != 0) {
            arena_free_list0(skies_host_address(sub->field_1C));
            sub->field_1C = 0;
        }
        if (sub->field_20 != 0) {
            arena_free_list0(skies_host_address(sub->field_20));
            sub->field_20 = 0;
        }
        if (sub != 0) {
            arena_free_list0(sub);
        }
        return 1;
    }

    return 1;
}

/* --- 0x801F570C: script command 0x10: wait a number of ticks --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout (field_script_runtime_init allocates
 * 0x180 of them in 0x4E00 bytes), so its cursor at +0x1C is a guest address
 * (guest.h), as in script_command_parse's override; the decomp casts the u32 cursor to a
 * pointer, which truncates a host address.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it reads the sentinel-aware count after the command word into
 * script_wait_tick_count, clears the record flags word (+0x04, making the record blocking) and
 * stores the cursor; a count of at most 0 returns 0, otherwise the counter
 * script_wait_tick_elapsed restarts at 0. Each tick (flag 2) counts script_wait_tick_elapsed up and returns 0
 * once it reaches the count; destruct (flag 8) returns 0. Otherwise it returns 1.
 */

/*
 * Script command handler (descriptor script_opcode_table[0x10], flags 1): message 1 = parse
 * (script_command_parse), 2 = per-tick update (field_script_runtime_tick), 8 = destruct gate.
 * Waits N ticks: stores N in script_wait_tick_count and clears the record flags
 * (blocking); each tick counts script_wait_tick_elapsed up and finishes at N.
 */
s32 script_cmd_wait_ticks(u32 flags, ScriptCmdWaitTicksState *state) {
    u32 local_flags;
    u8 *cursor;
    s32 count;

    local_flags = flags & 0xffff;

    if (local_flags & 1) {
        cursor = (u8 *)HOST(state->cursor);
        cursor += 4;
        if (3.4028235e38f == *(f32 *)cursor) { /* FLT_MAX sentinel = operand omitted */
            cursor += 4;
            count = 0x7fffffff;
        } else {
            count = ppc_fctiwz(script_eval_expression(&cursor));
        }

        script_wait_tick_count = count;
        state->field_04 = 0; /* record flags word: 0 = blocks further parsing */
        state->cursor = GUEST(cursor);

        if (script_wait_tick_count <= 0) {
            return 0;
        }
        script_wait_tick_elapsed = 0;
    }

    if (local_flags & 2) {
        script_wait_tick_elapsed++;
        if (script_wait_tick_elapsed >= script_wait_tick_count) {
            return 0;
        }
    }

    if (local_flags & 8) {
        return 0;
    }

    return 1;
}

/* --- 0x801F57F8: script command 0x81: register an inline payload in the lazy buffer --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout
 * (field_script_runtime_init allocates 0x180 of them in 0x4E00 bytes), so its cursor at +0x1C is a
 * guest address (guest.h), as in script_command_parse's override; the decomp casts the u32
 * cursor to a pointer, which truncates a host address. The payload goes to
 * script_call_queue_deferred as a host pointer; its override stores the guest address.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it reads a sentinel-aware value after the command word, then a
 * byte count and the payload, skips the payload padded to whole words (at least one
 * trailing byte), stores the cursor and registers the value and payload in the
 * 0x180-entry lazy buffer, logging field_script_runtime_init_message when it is full. Returns 0.
 */

/*
 * Script command handler (descriptor script_opcode_table[0x81], flags 0): message 1 = parse
 * (script_command_parse), 2 = per-tick update (field_script_runtime_tick), 8 = destruct gate.
 * Reads a value and an inline byte payload, then registers them in the
 * 0x180-entry lazy buffer (script_call_queue_deferred); logs "scptWWW: No Empty LazyBuffer".
 */
s32 script_cmd_register_payload(u32 flags, ScriptCmdRegisterPayloadState *state) {
    u8 *cursor;
    s32 value;
    u32 count;
    u8 *payload;

    if (flags & 1) {
        cursor = (u8 *)HOST(state->cursor) + 4;
        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7fffffff;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }

        count = *(u32 *)cursor;
        payload = cursor + 4;
        cursor += ((count >> 2) + 1) << 2; /* padded to whole words */
        state->cursor = GUEST(cursor);
        if (script_call_queue_deferred(value, payload) == 0) {
            debug_print_compiled_out(field_script_runtime_init_message);
        }
    }

    return 0;
}

/* --- 0x801F58B0: script command 0x16: a stub that answers 1 --- */

/*
 * Script command 0x16 stub (script_opcode_table[0x16], flags 1): answers 1 to every
 * message without consuming the command word.
 */
/*
 * script_cmd_16_stub: script command 0x16: a stub that answers 1.
 *
 * Game: answers 1 to every message without consuming the command word.
 * In: none.
 * Out: 1.
 * Side effects: none.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
int script_cmd_16_stub(void) {
    return 1;
}

/* --- 0x801F58B8: script command: take an item from the party --- */

/*
 * Departure from the decomp: the
 * task record keeps its retail 0x34-byte layout, so its cursor (+0x1C) is a guest
 * address into the script body, read with HOST() and stored with GUEST(); the decomp
 * read and wrote 8 bytes there.
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * Reads the operand after the opcode word (the sentinel lbl_8034C168 stands for
 * 0x7FFFFFFF, else an expression), advances the cursor, passes the value to
 * inventory_take_item and returns 0.
 */

/*
 * script_cmd_take_item: script command: take an item from the party.
 *
 * Game: reads an item id and calls inventory_take_item.
 * In: unused0 (unused), script_task (the script task record).
 * Out: 0.
 * Side effects: removes the item; steps the cursor.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s32 script_cmd_take_item(s32 unused0, u8* script_task) {
    u8* cursor;
    f32 sentinel;
    s32 value;

    sentinel = 3.4028235e38f;
    cursor = (u8*)HOST(*(GuestPtr*)(script_task + 0x1C));
    cursor += 4;
    if (sentinel == *(f32*)cursor) {
        cursor += 4;
        value = 0x7FFFFFFF;
    } else {
        value = script_eval_expression(&cursor);
    }
    *(GuestPtr*)(script_task + 0x1C) = GUEST(cursor);
    inventory_take_item((s16)value);
    return 0;
}

/* --- 0x801F593C: script command: give the party an item --- */

/*
 * Departure from the decomp: the
 * task record keeps its retail 0x34-byte layout, so its cursor (+0x1C) is a guest
 * address into the script body, read with HOST() and stored with GUEST(); the decomp
 * read and wrote 8 bytes there.
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * Reads the operand after the opcode word (the sentinel lbl_8034C168 stands for
 * 0x7FFFFFFF, else an expression), advances the cursor, passes the value to
 * inventory_add_item and returns 0.
 */

/*
 * script_cmd_add_item: script command: give the party an item.
 *
 * Game: reads an item id and calls inventory_add_item.
 * In: unused0 (unused), script_task (the script task record).
 * Out: 0.
 * Side effects: adds the item; steps the cursor.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s32 script_cmd_add_item(s32 unused0, u8* script_task) {
    u8* cursor;
    f32 sentinel;
    s32 value;

    sentinel = 3.4028235e38f;
    cursor = (u8*)HOST(*(GuestPtr*)(script_task + 0x1C));
    cursor += 4;
    if (sentinel == *(f32*)cursor) {
        cursor += 4;
        value = 0x7FFFFFFF;
    } else {
        value = script_eval_expression(&cursor);
    }
    *(GuestPtr*)(script_task + 0x1C) = GUEST(cursor);
    inventory_add_item((s16)value);
    return 0;
}

/* --- The port's addition: script command party_learn (opcode 0x10A) --- */

/*
 * script_cmd_party_learn: script command: teach a member a spell or S-move outright.
 *
 * Game: none; the port's addition for the mods (docs/modding/field-scripts.md, "The port's
 *   commands"; docs/new-moves.md part 4), so a script can give an S-move as a prize. It runs
 *   from opcode 0x10A, the first past the disc's table (skies_script_descriptor), with the
 *   descriptor flags add_item has (1: the script goes on in the same tick).
 * In: arg0 (unused), arg1 (the script task record). Two operands, as add_item's: the member
 *   (party.vyse to party.gilder, 30000 to 30005, or 0 to 5) and the magic table id (0 to 63).
 * Out: 0.
 * Side effects: sets the id's bit of the member's learned bitset (+0x2C of the record, read by
 *   party_member_has_learned); steps the cursor. A member or id out of range changes nothing
 *   and is logged.
 * Confirmed: new code; the Sky Sanctum mod's Legend's Trial uses it
 */
s32 script_cmd_party_learn(s32 arg0, u8* arg1) {
    extern void skies_log(int level, const char *module, const char *format, ...);
    u8* cursor;
    s32 values[2];
    s32 i;
    s32 member;
    s32 id;

    cursor = (u8*)HOST(*(GuestPtr*)(arg1 + 0x1C));
    cursor += 4;
    for (i = 0; i < 2; i++) {
        if (3.4028235e38f == *(f32*)cursor) {
            cursor += 4;
            values[i] = 0x7FFFFFFF;
        } else {
            values[i] = ppc_fctiwz(script_eval_expression(&cursor));
        }
    }
    *(GuestPtr*)(arg1 + 0x1C) = GUEST(cursor);

    member = values[0] >= 30000 ? values[0] - 30000 : values[0];
    id = values[1];
    if (member < 0 || member > 5 || id < 0 || id >= 64) {
        skies_log(2, "skies::scripts", "party_learn(%d, %d): no such member or id (members 0 to 5 or "
                  "party.vyse to party.gilder, ids 0 to 63); nothing learned", values[0], values[1]);
        return 0;
    }
    game_progress.characters[member].learned[id / 8] |= (u8)(1 << (id % 8));
    skies_log(1, "skies::scripts", "party_learn: member %d learns magic table id %d", member, id);
    return 0;
}

/* --- The port's addition: script command object_shown (opcode 0x10B) --- */

/*
 * script_cmd_object_shown: script command: show or hide a map object at once.
 *
 * Game: none; the port's addition for the mods (docs/modding/field-scripts.md, "The port's
 *   commands"): a lantern that burns once its flag is set, a wall that is gone. The game hides
 *   an object by its fade value (FieldActor.fade, -1 hidden to 0 shown), which its fade
 *   commands run over a number of frames; this sets either end. A field map's objects are
 *   there before its script's init() runs (field_mode_machine, state 7), so init() can set a
 *   room up from its flags.
 *   The floor the player stands on has a list of what is drawn from it, too: a disc town's does
 *   not know the people of a mod's file, and 2 shows them from every floor
 *   (record_show_everywhere).
 * In: arg0 (unused), arg1 (the script task record). Two operands, as add_item's: the object's
 *   key, and 1 to show it, 0 to hide it or 2 to show it from every floor.
 * Out: 0.
 * Side effects: writes the object's fade; steps the cursor. The object's floor and touch
 *   volumes stay as they are. A key no object has changes nothing and is logged.
 * Confirmed: new code; the Twin Dragon Pagoda's Lantern Corridor uses it, the Crewless Ship uses 2
 */
s32 script_cmd_object_shown(s32 arg0, u8* arg1) {
    extern void skies_log(int level, const char *module, const char *format, ...);
    extern void *field_index_spawned_object(u32 key);
    extern void record_show_everywhere(FieldActor *object);
    u8* cursor;
    s32 values[2];
    s32 i;
    void *task;
    FieldActor *object;

    cursor = (u8*)HOST(*(GuestPtr*)(arg1 + 0x1C));
    cursor += 4;
    for (i = 0; i < 2; i++) {
        if (3.4028235e38f == *(f32*)cursor) {
            cursor += 4;
            values[i] = 0x7FFFFFFF;
        } else {
            values[i] = ppc_fctiwz(script_eval_expression(&cursor));
        }
    }
    *(GuestPtr*)(arg1 + 0x1C) = GUEST(cursor);

    task = values[0] > 0 && values[0] < 0x10000 ? field_index_spawned_object((u32)values[0]) : 0;
    object = task != 0 ? (FieldActor *)TASK_SLOT0(task) : 0;
    if (object == 0) {
        skies_log(2, "skies::scripts", "object_shown(%d, %d): no object with that key here", values[0], values[1]);
        return 0;
    }
    object->fade = values[1] != 0 ? 0.0f : -1.0f;
    if (values[1] == 2) {
        record_show_everywhere(object);
    }
    return 0;
}

/* --- The port's addition: script command player_push (opcode 0x10C) --- */

/* The seven operands of a player_push, as a script's variables stand now; one left out is 0. */
static u8 *player_push_operands(u8 *cursor, f32 *values) {
    s32 i;

    for (i = 0; i < 7; i++) {
        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            values[i] = 0.0f;
        } else {
            values[i] = script_eval_expression(&cursor);
        }
    }
    return cursor;
}

/*
 * script_cmd_player_push: script command: a wind or a current that moves the player.
 *
 * Game: none; the port's addition for the mods (docs/modding/field-scripts.md, "The port's
 *   commands"). It runs beside the script for as many frames as it is told, so how often the
 *   script comes round does not change how strong it is. The player stays on the floor by the
 *   game's own test (floor_probe_sample_points, with the two footprint points, as
 *   player_floor_test_dispatch asks it), so a push ends where a step would. Where the whole push
 *   finds no floor its x and z parts are tried alone, so the player slides along an edge.
 * In: flags (message 1 = parse, 2 = a frame, 8 = destruct), arg1 (the script task record).
 *   Seven operands: the push east and south each frame, the box the player must stand in (two
 *   corners, in any order) and the number of frames.
 * Out: 1 while it goes on, else 0.
 * Side effects: steps the cursor; each frame, the player's position and the floor they stand on.
 *   Without a player, with the player elsewhere, or while flag 0x43F keeps the player from
 *   moving, that frame changes nothing. The record's words +0x24 (frames left) and +0x2C (its
 *   operands, a guest address) are this command's own: a record is not looked up by +0x24
 *   unless +0x20 names a target.
 * Confirmed: new code; the Twin Dragon Pagoda's Outer Gallery uses it
 */
s32 script_cmd_player_push(s32 flags, u8* arg1) {
    extern u8 *player_actor;
    extern u8 player_floor_probe_offsets[];
    extern s32 floor_probe_sample_points(s32 mode, void *position, void *offsets, void *collision);
    static const f32 parts[3][2] = {{1.0f, 1.0f}, {1.0f, 0.0f}, {0.0f, 1.0f}};
    f32 values[7];
    f32 probe[9];       /* the actor's pose, 0x24 bytes at +0x38: its place, then its angles */
    f32 *pose;
    GuestPtr collision;
    s32 i;

    if (flags & 1) {
        u8 *cursor = (u8 *)HOST(*(GuestPtr *)(arg1 + 0x1C)) + 4;
        *(GuestPtr *)(arg1 + 0x2C) = GUEST(cursor);
        *(GuestPtr *)(arg1 + 0x1C) = GUEST(player_push_operands(cursor, values));
        *(s32 *)(arg1 + 0x24) = ppc_fctiwz(values[6]);
        return *(s32 *)(arg1 + 0x24) > 0;
    }
    if (!(flags & 2)) {
        return 0;
    }
    *(s32 *)(arg1 + 0x24) -= 1;
    player_push_operands((u8 *)HOST(*(GuestPtr *)(arg1 + 0x2C)), values);
    if (player_actor == 0 || (event_flag_bits[0x43F >> 5] & (1U << (0x43F & 0x1F))) != 0) {
        return *(s32 *)(arg1 + 0x24) > 0;
    }
    pose = (f32 *)(player_actor + 0x38);
    collision = *(GuestPtr *)(player_actor + 0x1B8);
    if (collision == 0 || (pose[0] < values[2]) == (pose[0] < values[4]) ||
        (pose[2] < values[3]) == (pose[2] < values[5])) {
        return *(s32 *)(arg1 + 0x24) > 0;
    }
    for (i = 0; i < 3; i++) {
        memcpy(probe, pose, sizeof(probe));
        probe[0] += values[0] * parts[i][0];
        probe[2] += values[1] * parts[i][1];
        if ((probe[0] != pose[0] || probe[2] != pose[2]) &&
            floor_probe_sample_points(3, probe, player_floor_probe_offsets, HOST(collision)) == 0) {
            memcpy(pose, probe, 3 * sizeof(f32));
            break;
        }
    }
    return *(s32 *)(arg1 + 0x24) > 0;
}

/* --- 0x801F59C0: script command 0x13: toggle a game flag bit --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout (field_script_runtime_init allocates
 * 0x180 of them in 0x4E00 bytes), so its cursor at +0x1C is a guest address
 * (guest.h), as in script_command_parse's override; the decomp casts the u32 cursor to a
 * pointer, which truncates a host address.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * It does not test the message. It skips the command word and reads one operand
 * (the FLT_MAX sentinel gives 0x7FFFFFFF, otherwise script_eval_expression), stores the cursor,
 * then toggles bit `bit & 31` of word `bit >> 5` of event_flag_bits. The index is not
 * range-checked, as on the console. Returns 0.
 */

/*
 * Script command handler (descriptor script_opcode_table[0x13], flags 1): message 1 = parse
 * (script_command_parse), 2 = per-tick update (field_script_runtime_tick), 8 = destruct gate.
 * Toggles game flag `bit` in event_flag_bits. The index is not range-checked.
 */
s32 script_cmd_flag_toggle(u32 unused, ParserState* state) {
    u8* cursor;
    f32 sentinel;
    s32 bit;

    sentinel = 3.4028235e38f;
    cursor = (u8*)HOST(state->cursor_1C);
    cursor += 4;
    if (sentinel == *(f32*)cursor) {
        cursor += 4;
        bit = 0x7FFFFFFF; /* sentinel (FLT_MAX) operand */
    } else {
        bit = ppc_fctiwz(script_eval_expression(&cursor));
    }

    state->cursor_1C = GUEST(cursor);
    if (event_flag_bits[(u32)bit >> 5] & (1U << (bit & 0x1F))) {
        event_flag_bits[(u32)bit >> 5] &= ~(1U << (bit & 0x1F));
    } else {
        event_flag_bits[(u32)bit >> 5] |= 1U << (bit & 0x1F);
    }
    return 0;
}

/* --- 0x801F5A74: script command 0x12: clear a game flag bit --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout (field_script_runtime_init allocates
 * 0x180 of them in 0x4E00 bytes), so its cursor at +0x1C is a guest address
 * (guest.h), as in script_command_parse's override; the decomp casts the u32 cursor to a
 * pointer, which truncates a host address.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * The same operand decode as script_cmd_flag_toggle (sentinel-aware, after the command word);
 * it stores the cursor, clears bit `bit` of event_flag_bits (not range-checked, as on
 * the console) and returns 0.
 */

/*
 * Script command handler (descriptor script_opcode_table[0x12], flags 1): message 1 = parse
 * (script_command_parse), 2 = per-tick update (field_script_runtime_tick), 8 = destruct gate.
 * Clears game flag `bit` in event_flag_bits. The index is not range-checked.
 */
s32 script_cmd_flag_clear(u32 unused, ParserState* state) {
    u8* cursor;
    f32 sentinel;
    s32 bit;

    sentinel = 3.4028235e38f;
    cursor = (u8*)HOST(state->cursor_1C);
    cursor += 4;
    if (sentinel == *(f32*)cursor) {
        cursor += 4;
        bit = 0x7FFFFFFF;
    } else {
        bit = ppc_fctiwz(script_eval_expression(&cursor));
    }

    state->cursor_1C = GUEST(cursor);
    event_flag_bits[(u32)bit >> 5] &= ~(1U << (bit & 0x1F));
    return 0;
}

/* --- 0x801F5B14: script command 0x11: set a game flag bit --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout (field_script_runtime_init allocates
 * 0x180 of them in 0x4E00 bytes), so its cursor at +0x1C is a guest address
 * (guest.h), as in script_command_parse's override; the decomp casts the u32 cursor to a
 * pointer, which truncates a host address.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * The same operand decode as script_cmd_flag_toggle (sentinel-aware, after the command word);
 * it stores the cursor, sets bit `bit` of event_flag_bits (not range-checked, as on the
 * console) and returns 0.
 */

/*
 * Script command handler (descriptor script_opcode_table[0x11], flags 1): message 1 = parse
 * (script_command_parse), 2 = per-tick update (field_script_runtime_tick), 8 = destruct gate.
 * Sets game flag `bit` in event_flag_bits. The index is not range-checked.
 */
s32 script_cmd_flag_set(u32 unused, ParserState* state) {
    u8* cursor;
    f32 sentinel;
    s32 bit;

    sentinel = 3.4028235e38f;
    cursor = (u8*)HOST(state->cursor_1C);
    cursor += 4;
    if (sentinel == *(f32*)cursor) {
        cursor += 4;
        bit = 0x7FFFFFFF;
    } else {
        bit = ppc_fctiwz(script_eval_expression(&cursor));
    }

    state->cursor_1C = GUEST(cursor);
    event_flag_bits[(u32)bit >> 5] |= 1U << (bit & 0x1F);
    return 0;
}

/* --- 0x801F5BB4: script command 0x0F: end this tick's command chain --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout (field_script_runtime_init
 * allocates 0x180 of them in 0x4E00 bytes), so its cursor at +0x1C is a guest
 * address (guest.h), as in script_command_parse's override; the decomp declares it u8 *,
 * which moves the field on a 64-bit host.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * Clears the record flags word (+0x04), steps the cursor past the command word and
 * returns 0: script_command_parse then neither inserts a record nor parses the next command,
 * so the script resumes on the next tick (a one-tick yield).
 */

/*
 * Script command handler (descriptor script_opcode_table[0x0F], flags 0): message 1 = parse
 * (script_command_parse), 2 = per-tick update (field_script_runtime_tick), 8 = destruct gate.
 * Clears the record flags and consumes the command word, which ends this
 * tick's command chain (a one-tick yield).
 */
int script_cmd_end_tick(void* unused, ScriptCmdEndTickState* state) {
    u8* cursor = (u8*)HOST(state->cursor_1C);

    state->field_04 = 0; /* record flags word */
    state->cursor_1C = GUEST(cursor + 4);
    return 0;
}

/* --- 0x801F5BD0: script command: return from a call --- */

/*
 * script_cmd_return: script command: return from a call.
 *
 * Game: pops the cursor script_cmd_call saved (the stack at field_script_state, depth at +0x187A); with
 *   nothing saved it ends the script (clears +0x1874) unless more than one is running.
 * In: unused, state (the script task record).
 * Out: 0 to go on, 1 to hold.
 * Side effects: writes the cursor and the call depth.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
int script_cmd_return(void *unused, ScriptCmdReturnParserState *state)
{
    ScriptCmdReturnBattleRouteState *route = &(*(ScriptCmdReturnBattleRouteState *)&field_script_state);
    u32 cursor = state->cursor;

    if (route->return_depth_187A <= 0) {
        if (route->field_000A <= 1) {
            route->field_1874 = 0;
            state->cursor = cursor;
            return 0;
        }
        return 1;
    }

    {
        s32 depth = route->return_depth_187A;

        route->return_depth_187A = depth - 1;
        state->cursor = route->return_cursors[depth];
    }
    return 0;
}

/* --- 0x801F5C30: script call: push a return cursor --- */

/*
 * Departure from the decomp: the
 * return stack at field_script_state+0x187C keeps its retail 0x21 four-byte slots, since
 * field_script_state keeps its retail layout (config/data_layouts.json) and script_cmd_return,
 * script_cmd_grant_pickup and script_cmd_award_fixed_item copy those slots as u32 words; each slot holds the
 * cursor's guest address (guest.h). The task record's cursor at +0x1C is a guest
 * address for the same reason: the records keep their retail 0x34-byte layout
 * (field_script_runtime_init allocates 0x180 of them in 0x4E00 bytes).
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * Warns through debug_print_compiled_out when the stack already holds 32 entries, pushes the
 * address after the command's two words and jumps the cursor past the inline block
 * whose word-aligned length follows the command word.
 */

int script_cmd_call(void* unused, ParserState* state)
{
    u8* cursor;

    cursor = (u8 *)HOST(state->cursor_1C);
    if ((*(BattleRouteState *)&field_script_state).return_depth_187A >= 0x20) {
        debug_print_compiled_out(script_cmd_call_message);
    }

    (*(BattleRouteState *)&field_script_state).return_cursors_187C[++(*(BattleRouteState *)&field_script_state).return_depth_187A] =
        GUEST(cursor + 8);

    cursor += 4;
    cursor += (int)(*(unsigned int*)cursor & ~3U); /* signed: backward jumps (a u32 add wraps only at 32 bits) */
    state->cursor_1C = GUEST(cursor);
    return 0;
}

/* --- 0x801F5CCC: script opcode 0xA: goto --- */

/*
 * Departure from the decomp: the jump
 * offset is added to the cursor as an s32. Retail adds the u32 to a 32-bit address,
 * where a backward jump wraps; on a 64-bit host the zero-extended u32 would move
 * the cursor 4 GiB on.
 * The task record keeps its retail 0x34-byte layout, so its cursor at +0x1C is a
 * guest address (guest.h), as in script_command_parse's override.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * Reads the offset after the opcode word. An offset between 0x10000 and 0xFFFF0000
 * is taken for a little-endian one and swapped in place first (which also mangles a
 * backward jump of more than 64 KiB, as on the console). The cursor moves to the
 * offset's address plus the offset with its low two bits cleared. Returns 0.
 */

int script_cmd_goto(void *unused, ScriptCmdGotoStream *stream) {
    u8 *cursor;
    u32 value;

    (void)unused;
    cursor = (u8 *)HOST(stream->cursor_1C);
    cursor += 4;
    value = *(u32 *)cursor;
    if (value > 0x10000 && value < 0xFFFF0000) {
        __stwbrx(value, cursor, 0);
    }
    value = *(u32 *)cursor;
    cursor += (s32)(value & ~3U);
    stream->cursor_1C = GUEST(cursor);
    return 0;
}

/* --- 0x801F5D08: script command: set an indexed route float --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout (field_script_runtime_init allocates
 * 0x180 of them in 0x4E00 bytes), so its cursor at +0x1C is a guest address
 * (guest.h), as in script_command_parse's override; the decomp declares it u8 *, which moves
 * the field on a 64-bit host.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * Steps past the command word, takes the next word minus tag base 0x40000000 as a
 * signed-halfword index, decodes one float through script_eval_expression into
 * field_script_state+0x1674 + index * 4, stores the cursor and returns 0.
 */

s32 script_cmd_set_route_float(u32 unused, ParserState* state)
{
    u8* cursor;
    s16 index;

    cursor = (u8*)HOST(state->cursor_1C);
    cursor += 4;
    index = (s16)(*(u32*)cursor - 0x40000000);
    (*(ScriptCmdSetRouteFloatBattleRouteState *)&field_script_state).values_1674[index] = script_eval_expression(&cursor);
    state->cursor_1C = GUEST(cursor);

    return 0;
}

/* --- 0x801F5D7C: script command: set an indexed battle setting --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout (field_script_runtime_init allocates
 * 0x180 of them in 0x4E00 bytes), so its cursor at +0x1C is a guest address
 * (guest.h), as in script_command_parse's override; the decomp declares it u8 *, which moves
 * the field on a 64-bit host.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * Steps past the command word, takes the next word minus tag base 0x50000000 as a
 * signed-halfword slot and stores the sentinel-aware value at field_script_state+0x1544 +
 * slot * 4. Slot 1 is clamped to 0..255, copied as a halfword to game_progress+0x348
 * and followed by party_work_out_vyse_title; slot 0 is clamped to 0..99999999 and copied to
 * game_progress+0x34C. It stores the cursor and returns 0.
 */

s32 script_cmd_set_battle_setting(u32 unused, ParserState* state)
{
    u8* cursor;
    f32 encoded;
    s16 index;

    cursor = (u8*)HOST(state->cursor_1C);
    cursor += 4;
    encoded = *(f32*)cursor;
    index = (s16)(*(u32*)cursor - 0x50000000);

    (*(ScriptCmdSetBattleSettingBattleRouteState *)&field_script_state).values_1544[index] =
        3.4028235e38f == encoded
            ? (cursor += 4, 0x7FFFFFFF)
            : ppc_fctiwz(script_eval_expression(&cursor));

    switch (index) {
    case 1:
        if ((*(ScriptCmdSetBattleSettingBattleRouteState *)&field_script_state).values_1544[index] > 255) {
            (*(ScriptCmdSetBattleSettingBattleRouteState *)&field_script_state).values_1544[index] = 255;
        } else if ((*(ScriptCmdSetBattleSettingBattleRouteState *)&field_script_state).values_1544[index] < 0) {
            (*(ScriptCmdSetBattleSettingBattleRouteState *)&field_script_state).values_1544[index] = 0;
        }
        game_progress.title_rating = (*(ScriptCmdSetBattleSettingBattleRouteState *)&field_script_state).values_1544[index];
        party_work_out_vyse_title();
        break;
    case 0:
        if ((*(ScriptCmdSetBattleSettingBattleRouteState *)&field_script_state).values_1544[index] > 99999999) {
            (*(ScriptCmdSetBattleSettingBattleRouteState *)&field_script_state).values_1544[index] = 99999999;
        } else if ((*(ScriptCmdSetBattleSettingBattleRouteState *)&field_script_state).values_1544[index] < 0) {
            (*(ScriptCmdSetBattleSettingBattleRouteState *)&field_script_state).values_1544[index] = 0;
        }
        game_progress.gold = (*(ScriptCmdSetBattleSettingBattleRouteState *)&field_script_state).values_1544[index];
        break;
    }

    state->cursor_1C = GUEST(cursor);
    return 0;
}

/* --- 0x801F5EB4: script command: set an indexed byte --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout (field_script_runtime_init allocates 0x180 of
 * them in 0x4E00 bytes), so its cursor at +0x1C is a guest address (guest.h), as in
 * script_command_parse's override; the decomp declares it u8 *, which moves the field on a
 * 64-bit host.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * Steps past the command word, takes the next word minus tag base 0x10000000 as a
 * signed-halfword index, reads the sentinel-aware value there (FLT_MAX gives
 * 0x7FFFFFFF, otherwise script_eval_expression truncated to an integer), stores its low byte at
 * script_byte_variables[index], stores the cursor and returns 0.
 */

s32 script_cmd_set_indexed_byte(u32 unused, ParserState* state)
{
    u8* cursor;
    f32 encoded;
    s16 index;
    s32 value;

    cursor = (u8*)HOST(state->cursor_1C);
    cursor += 4;
    encoded = *(f32*)cursor;
    index = (s16)(*(u32*)cursor - 0x10000000);

    if (3.4028235e38f == encoded) {
        cursor += 4;
        value = 0x7FFFFFFF;
    } else {
        value = ppc_fctiwz(script_eval_expression(&cursor));
    }

    ((u8 *)&script_byte_variables)[index] = value;
    state->cursor_1C = GUEST(cursor);

    return 0;
}

/* --- 0x801F5F50: script opcode 3: switch --- */

/*
 * Departure from the decomp: the jump
 * offset is added to the cursor as an s32. Retail adds the u32 to a 32-bit address,
 * where a backward jump wraps; on a 64-bit host the zero-extended u32 would move
 * the cursor 4 GiB on.
 * The task record keeps its retail 0x34-byte layout, so its cursor at +0x1C is a
 * guest address (guest.h), as in script_command_parse's override.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * Evaluates the key expression after the opcode word (script_eval_expression, converted to an
 * integer by fn_8025A1A4), then scans the count-prefixed {tag, offset} table: the
 * first tag equal to the key moves the cursor to the offset's address plus the
 * masked offset and returns; a tag of -1 records its target as the fallback (and the
 * scan goes on from there, as on the console); other entries are skipped. Without a
 * match the cursor moves to the fallback, else past the table. Returns 0.
 */

/* skies: a loaded scene with no branch for a load (src/features/saves/unplaced_load.c) */
extern void skies_unplaced_load_compared(u32 left, u32 right);
extern void skies_unplaced_load_branch(const u32 *expression, u32 key);
extern void skies_unplaced_load_no_branch(const u32 *expression, const u32 *table, u32 count, u32 key);

s32 script_cmd_switch(u32 unused, ParserState* state)
{
    const u32 *expression = (const u32 *)((u8 *)HOST(state->cursor_1C) + 4);
    u8* cursor;
    u8* count_cursor;
    u8* fallback;
    u32 target;
    u32 count;
    u32 i;

    fallback = 0;
    cursor = (u8*)HOST(state->cursor_1C);
    cursor += 4;
    target = fn_8025A1A4(script_eval_expression(&cursor));

    count_cursor = cursor;
    cursor = count_cursor + 4;
    count = *(u32*)count_cursor;

    for (i = 0; i < count; i++) {
        u32 tag = *(u32*)cursor;

        if (tag == 0xFFFFFFFF) {
            cursor += 4;
            cursor += (s32)(*(u32*)cursor & ~3U);
            fallback = cursor;
        } else if (target == tag) {
            cursor += 4;
            cursor += (s32)(*(u32*)cursor & ~3U);
            skies_unplaced_load_branch(expression, target);
            state->cursor_1C = GUEST(cursor);
            return 0;
        } else {
            cursor += 8;
        }
    }

    skies_unplaced_load_no_branch(expression, (const u32 *)(count_cursor + 4), count, target);
    state->cursor_1C = GUEST(fallback != 0 ? fallback : cursor);
    return 0;
}

/* --- 0x801F6044: script opcode 0: if --- */

/*
 * Departure from the decomp: the jump
 * offset is added to the cursor as an s32. Retail adds the u32 to a 32-bit address,
 * where a backward jump wraps; on a 64-bit host the zero-extended u32 would move
 * the cursor 4 GiB on.
 * The task record keeps its retail 0x34-byte layout, so its cursor at +0x1C is a
 * guest address (guest.h), as in script_command_parse's override.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * Evaluates the expression after the opcode word (script_eval_expression). When it equals
 * lbl_8034C16C (0.0f) the cursor moves to the offset word's address plus the masked
 * offset; otherwise it steps over the offset word. Returns 0.
 */

s32 script_cmd_if(u32 unused, ParserState* state)
{
    u8* cursor;
    f32 value;

    cursor = (u8*)HOST(state->cursor_1C);
    cursor += 4;
    value = script_eval_expression(&cursor);

    if (0.0f == value) {
        cursor += (s32)(*(u32*)cursor & ~3U);
        state->cursor_1C = GUEST(cursor);
        return 0;
    }

    cursor += 4;
    state->cursor_1C = GUEST(cursor);
    return 0;
}

/* --- 0x801F60C4: script command 0x09: skip to the word after the next 0x1D marker --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout
 * (field_script_runtime_init allocates 0x180 of them in 0x4E00 bytes), so its cursor at +0x1C is a
 * guest address (guest.h), as in script_command_parse's override; the decomp declares it
 * unsigned int *, which moves the field on a 64-bit host.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * It does not test the message. Starting one word after the command, it scans the
 * (host-order) words until one equals 0x1D, with no bound, as on the console; the
 * cursor moves to the word after it. Returns 0.
 */

/*
 * Script command handler (descriptor script_opcode_table[0x09], flags 1): message 1 = parse
 * (script_command_parse), 2 = per-tick update (field_script_runtime_tick), 8 = destruct gate.
 * Skips forward to the word after the next 0x1D marker (unbounded scan).
 */
int script_cmd_skip_to_marker(void* unused, StreamState* state) {
    unsigned int* cursor = (unsigned int*)HOST(state->cursor) + 1;
    while (*cursor != 0x1D) {
        cursor++;
    }
    state->cursor = GUEST(cursor + 1);
    return 0;
}

/* --- 0x801F60F0: handler for undefined script codes 0x01/0x02/0x04/0x08/0x0D/0x0E/0xB6/0xBD/ 0xC8 --- */

/*
 * Handler for undefined script codes 0x01/0x02/0x04/0x08/0x0D/0x0E/0xB6/0xBD/
 * 0xC8: logs "scptSTUB: code error!" and does not consume the command word.
 */
int script_cmd_undefined(void) {
    debug_print_compiled_out(script_cmd_undefined_message);
    return 0;
}

/* --- 0x801F6120: evaluate a script expression ("scptAnarize") --- */

/* script_eval_expression script expression evaluator ("scptAnarize"). 0 differ (GC/1.3, -use_lmw_stmw on). */

static inline int check_stack(int depth)
{
    if ((u32)depth >= 31) {
        debug_print_compiled_out(script_stack_message);
    }
    return depth;
}

/*
 * script_eval_expression: evaluate a script expression ("scptAnarize").
 *
 * Game: every script operand goes through this: a small stack machine over 32-bit tokens, ended by
 *   token 0x1D. Tokens 0 to 22 are operators on the top two values (comparisons, bitwise and
 *   logical and/or, assignment, multiply, divide, remainder, add, subtract); other tokens push a
 *   value by their top bits: 0x50 a named variable (0 gold, 1 the word before it, 2 to 7 each
 *   character's HP, 0x4A a level byte, the rest the float variables at field_script_state +0x1544),
 *   0x40 a variable of the table at +0x1674, 0x20 a game flag, 0x10 a byte of script_byte_variables, 0x08
 *   an immediate (16 bits and a fraction byte), 0x04 a float in the next word. A bare float
 *   sentinel or 0x7FFFFFFF/0x7FFFFFFE stands for "no value" and returns the sentinel. Comparisons
 *   use 16 unsigned bits when either side is variable 0x0F.
 * In: cursor (the address of the read pointer).
 * Out: the value left at the bottom of the stack. An expression with nothing in it (a 0x1D alone)
 *   returns the last evaluated one's result: see the departure below.
 * Side effects: advances *cursor past the expression; keeps the value stack for the next call.
 * Confirmed: the blank expression by a run against Dolphin (Antonio's walk, me101c.sct, 2026-12-23);
 *   the rest read from the code and the decompiled source
 *
 * Departure from the decomp: the value stack is static. Retail reads values[0] (its r1+0x28)
 * without having written it when the expression is blank. A command calls this for each of its
 * operands from one stack depth, so the slot still holds the operand before it (a "none" operand
 * writes nothing), and nothing the commands call in between reaches that deep. 31 operands on the
 * disc are blank and each follows an evaluated one in its own command; the scripts rely on it: the
 * loop flag of Antonio's walk is blank after a 1. An automatic array is zero-filled by the port's
 * build, which made it 0.
 * the development notes, "A blank script operand repeats the one before it".
 */
f32 script_eval_expression(u8 **cursor)
{
    static f32 values[32];
    u8 tags[32];
    int top;
    f32 result;
    u32 left16;
    s16 depth = 0;
    u32 token;
    u32 index;

    if (3.4028235e38f == *(f32 *)*cursor || 1.1754944e-38f == *(f32 *)*cursor) {
        result = *(f32 *)*cursor;
        *cursor += 4;
        return result;
    }
    if (*(u32 *)*cursor == 0x7FFFFFFF || *(u32 *)*cursor == 0x7FFFFFFE) {
        *cursor += 4;
        return 3.4028235e38f;
    }
    words_clear_block(tags, 32);
    while (*(u32 *)*cursor != 0x1D) {
        top = check_stack(depth);
        token = *(u32 *)*cursor;
        switch (token) {
        case 0:
            if (tags[top - 2] == 1 || tags[top - 1] == 1) {
                left16 = (u16)ppc_fp2unsigned(values[top - 2]);
                result = left16 < (u32)(u16)ppc_fp2unsigned(values[top - 1]);
            } else {
                result = values[top - 2] < values[top - 1];
            }
            tags[top - 2] = 0;
            values[top - 2] = result;
            depth--;
            break;
        case 1:
            if (tags[top - 2] == 1 || tags[top - 1] == 1) {
                left16 = (u16)ppc_fp2unsigned(values[top - 2]);
                result = left16 <= (u32)(u16)ppc_fp2unsigned(values[top - 1]);
            } else {
                result = values[top - 2] <= values[top - 1];
            }
            tags[top - 2] = 0;
            values[top - 2] = result;
            depth--;
            break;
        case 2:
            if (tags[top - 2] == 1 || tags[top - 1] == 1) {
                left16 = (u16)ppc_fp2unsigned(values[top - 2]);
                result = left16 > (u32)(u16)ppc_fp2unsigned(values[top - 1]);
            } else {
                result = values[top - 2] > values[top - 1];
            }
            tags[top - 2] = 0;
            values[top - 2] = result;
            depth--;
            break;
        case 3:
            if (tags[top - 2] == 1 || tags[top - 1] == 1) {
                left16 = (u16)ppc_fp2unsigned(values[top - 2]);
                result = left16 >= (u32)(u16)ppc_fp2unsigned(values[top - 1]);
            } else {
                result = values[top - 2] >= values[top - 1];
            }
            tags[top - 2] = 0;
            values[top - 2] = result;
            depth--;
            break;
        case 4:
            if (tags[top - 2] == 1 || tags[top - 1] == 1) {
                left16 = (u16)ppc_fp2unsigned(values[top - 2]);
                result = left16 == (u32)(u16)ppc_fp2unsigned(values[top - 1]);
                skies_unplaced_load_compared(left16, (u16)ppc_fp2unsigned(values[top - 1]));
            } else {
                result = values[top - 2] == values[top - 1];
            }
            tags[top - 2] = 0;
            values[top - 2] = result;
            depth--;
            break;
        case 5:
            if (tags[top - 2] == 1 || tags[top - 1] == 1) {
                left16 = (u16)ppc_fp2unsigned(values[top - 2]);
                result = left16 != (u32)(u16)ppc_fp2unsigned(values[top - 1]);
                skies_unplaced_load_compared(left16, (u16)ppc_fp2unsigned(values[top - 1]));
            } else {
                result = values[top - 2] != values[top - 1];
            }
            tags[top - 2] = 0;
            values[top - 2] = result;
            depth--;
            break;
        case 6:
        case 16:
            result = ppc_fp2unsigned(values[top - 2]) & ppc_fp2unsigned(values[top - 1]);
            tags[top - 2] = 0;
            values[top - 2] = result;
            depth--;
            break;
        case 7:
        case 17:
            result = ppc_fp2unsigned(values[top - 2]) | ppc_fp2unsigned(values[top - 1]);
            tags[top - 2] = 0;
            values[top - 2] = result;
            depth--;
            break;
        case 8:
            values[top - 2] = values[top - 2] && values[top - 1];
            tags[top - 2] = 0;
            depth--;
            break;
        case 9:
            values[top - 2] = values[top - 2] || values[top - 1];
            tags[top - 2] = 0;
            depth--;
            break;
        case 10:
            values[top - 2] = values[top - 1];
            tags[top - 2] = 0;
            break;
        case 11:
        case 18:
            tags[top - 2] = 0;
            values[top - 2] = values[top - 2] * values[top - 1];
            depth--;
            break;
        case 12:
        case 19:
            tags[top - 2] = 0;
            values[top - 2] = values[top - 2] / values[top - 1];
            depth--;
            break;
        case 13:
        case 20:
            result = ppc_fp2unsigned(values[top - 2]) % ppc_fp2unsigned(values[top - 1]);
            tags[top - 2] = 0;
            values[top - 2] = result;
            depth--;
            break;
        case 14:
        case 21:
            tags[top - 2] = 0;
            values[top - 2] = values[top - 2] + values[top - 1];
            depth--;
            break;
        case 15:
        case 22:
            tags[top - 2] = 0;
            values[top - 2] = values[top - 2] - values[top - 1];
            depth--;
            break;
        default:
            if (token >= 0x50000000) {
                tags[depth] = 0;
                index = *(u32 *)*cursor & 0xFFFFFF;
                switch (index) {
                case 0x18:
                case 0x19:
                case 0x1A:
                case 0x1B:
                case 0x1C:
                case 0x1D:
                case 0x1E:
                case 0x1F:
                case 0x20:
                    values[depth++] = *(f32 *)&(*(ScriptVariables *)&field_script_state).values_1544[index];
                    break;
                case 0:
                    values[depth++] = game_progress.gold;
                    break;
                case 1:
                    values[depth++] = game_progress.title_rating;
                    break;
                case 2:
                    values[depth++] = game_progress.characters[0].hp;
                    break;
                case 3:
                    values[depth++] = game_progress.characters[1].hp;
                    break;
                case 4:
                    values[depth++] = game_progress.characters[2].hp;
                    break;
                case 5:
                    values[depth++] = game_progress.characters[3].hp;
                    break;
                case 6:
                    values[depth++] = game_progress.characters[4].hp;
                    break;
                case 7:
                    values[depth++] = game_progress.characters[5].hp;
                    break;
                case 74:
                    values[depth++] = game_progress.characters[0].level;
                    break;
                case 0xF:
                    tags[depth] = 1;
                default:
                    values[depth++] = (*(ScriptVariables *)&field_script_state).values_1544[*(u32 *)*cursor & 0xFFFFFF];
                    break;
                }
            } else if (token >= 0x40000000) {
                tags[depth] = 0;
                values[depth++] = (*(ScriptVariables *)&field_script_state).values_1674[*(u32 *)*cursor & 0xFFFFFF];
            } else if (token >= 0x20000000) {
                tags[depth] = 0;
                token = *(u32 *)*cursor;
                values[depth++] = (event_flag_bits[(token & 0xFFFFFF) >> 5] & (1U << (token & 31))) != 0;
            } else if (token >= 0x10000000) {
                tags[depth] = 0;
                values[depth++] = ((u8 *)&script_byte_variables)[*(u32 *)*cursor & 0xFFFFFF];
            } else if (token >= 0x08000000) {
                tags[depth] = 0;
                values[depth++] = (f32)(s16)((token >> 8) & 0xFFFF) + (f32)(token & 0xFF) / 255.0f;
            } else if (token >= 0x04000000) {
                *cursor += 4;
                tags[depth] = 0;
                values[depth++] = *(f32 *)*cursor;
            }
            break;
        }
        *cursor += 4;
    }
    if (*(u32 *)*cursor == 0x1D) {
        *cursor += 4;
    }
    return values[0];
}

/* --- 0x801F6EC8: find the script object slot holding an id --- */

/*
 * script_slot_find_by_id: find the script object slot holding an id.
 *
 * Game: scans the 256 script object slots (field_script_state +0x18).
 * In: identifier.
 * Out: the slot index, or -1.
 * Side effects: none.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s16 script_slot_find_by_id(s32 identifier)
{
    s32 index;

    for (index = 0; index < 0x100; index++) {
        if ((*(ScriptSlotFindByIdGlobal *)&field_script_state).entries[index].identifier == identifier) {
            return (s16)index;
        }
    }

    return -1;
}

/* --- 0x801F6FC8: reserve a script object slot for an id --- */

/*
 * script_slot_reserve: reserve a script object slot for an id.
 *
 * Game: takes the first free slot of the 256 unless an active slot already has the id.
 * In: identifier.
 * Out: the slot index, or -1 when the id is in use or no slot is free.
 * Side effects: marks the slot active and stores the id.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s16 script_slot_reserve(s32 identifier)
{
    s32 index;

    for (index = 0; index < 0x100; index++) {
        if ((*(ScriptSlotReserveGlobal *)&field_script_state).slots[index].active != 0 &&
            (*(ScriptSlotReserveGlobal *)&field_script_state).slots[index].identifier == identifier) {
            return -1;
        }
    }

    for (index = 0; index < 0x100; index++) {
        if ((*(ScriptSlotReserveGlobal *)&field_script_state).slots[index].active == 0) {
            (*(ScriptSlotReserveGlobal *)&field_script_state).slots[index].active = 1;
            (*(ScriptSlotReserveGlobal *)&field_script_state).slots[index].identifier = identifier;
            return (s16)index;
        }
    }

    return -1;
}

/* --- 0x801F7158: load a field script and install its entry table and body --- */

/*
 * Departure from the decomp: the file is put into host byte order first, once, before anything
 * is copied (script_data.h; plan section 5.3), with its length taken from the loader
 * record (loader.h). field_script_state keeps its retail layout, so the body (+0x0), cursor
 * (+0x4) and entry table (+0x820) slots hold guest addresses (guest.h) instead of
 * pointers. Retail's body copy reads 4 bytes past the end of the staging block, which
 * the host does not: it copies what the block holds and zeroes that last word, which
 * nothing reads (it lies past the end of the file). arena_allocate_counted_list0's first argument is the
 * value it keeps in the block header (1 here), not a heap.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008; plan section 5.3.
 *
 * With --scripts, a script that has Lua loads from it instead (decision 0024): the disc's
 * file is still read, then skies_field_script_compiled's bytes, in the disc's format, take
 * the staging block's place, in a block of their own rounded size.
 * With --quick-moonfish or --cigar, skies_field_script_patched's bytes then take their place
 * the same way for Doc's feeding scene (docs/quick-move.md) or Gilder's introduction
 * (docs/restorations.md), as they do for a script a mod adds to (events/add/,
 * docs/modding/field-scripts.md). With Japanese, skies_field_script_language's
 * bytes (the US script with the Japanese disc's text, decision 0048) come between the two.
 *
 * Releases the previous body, then reads the package named `path` into a staging block
 * of its rounded size (a size of 0 is reported). The count at +8 goes to +0x824; when
 * it is non-zero, the count 0x14-byte entries after the 0xC-byte header are copied to a
 * block at +0x820, else +0x820 is cleared. The rest of the staging block is copied to
 * a new body block (a failed allocation is reported) whose address is both +0x0 and
 * the cursor +0x4, and the end word 0xC is appended. The staging block is freed.
 * Returns 1, or 0 when the file cannot be opened.
 */

/* The bytes the loader wrote: the decompressed length of an AKLZ file (the decoder's
 * output count), the file's length otherwise; never more than the block. */
static u32 loaded_length(SkiesLoader *loader, u32 block)
{
    u32 length = (u32)(loader->compressed != 0 ? loader->count : loader->total);

    return length < block ? length : block;
}

s32 field_script_load(const char *path)
{
    u8 *object;
    u32 size;
    u32 aligned_size;
    u8 *cursor;
    void *resource;
    u32 table_size;
    u8 *body;
    unsigned int length;
    void *compiled;

    audio_stream_pump_queue(path);
    /* Port: --cutscene-bars (src/features/graphics/widescreen.c): the script whose camera
     * shots are matched against the list. */
    skies_widescreen_script(path);

    if (*(GuestPtr *)(((u8 *)&field_script_state) + 0) != 0) {
        arena_free_list0(HOST(*(GuestPtr *)(((u8 *)&field_script_state) + 0)));
        *(GuestPtr *)(((u8 *)&field_script_state) + 0) = 0;
    }

    object = file_open_forward(path);
    if (object != 0) {
        size = *(u32 *)(object + 0x54);
        if (size == 0) {
            debug_print_compiled_out(field_script_load_message1);
        }

        aligned_size = (size + 0x1F) & ~0x1F;
        cursor = arena_allocate_counted_list0(1, aligned_size);
        file_load_into_buffer_waiting(object, cursor, aligned_size);
        length = loaded_length((SkiesLoader *)object, aligned_size);
        stepped_loader_release_forward(object);
        /* --scripts: the script's Lua, compiled, in place of the disc's bytes (decision
         * 0024, field_hook.c); the disc's file was still read, so the load takes as long. */
        compiled = skies_field_script_compiled(path, &length);
        if (compiled != 0) {
            arena_free_list0(cursor);
            aligned_size = (length + 0x1F) & ~0x1F;
            cursor = arena_allocate_counted_list0(1, aligned_size);
            memset(cursor, 0, aligned_size);
            memcpy(cursor, compiled, length);
        }
        /* skies: language. With Japanese (decision 0048), the Japanese disc's text in place
         * of the script's messages, placed the same way (field_hook.c). */
        compiled = skies_field_script_language(path, cursor, &length);
        if (compiled != 0) {
            arena_free_list0(cursor);
            aligned_size = (length + 0x1F) & ~0x1F;
            cursor = arena_allocate_counted_list0(1, aligned_size);
            memset(cursor, 0, aligned_size);
            memcpy(cursor, compiled, length);
        }
        /* --quick-moonfish, --cigar: a built-in change to the bytes about to load (Doc's
         * feeding scene, docs/quick-move.md; Gilder's introduction, docs/restorations.md),
         * and the mods' additions to a script (docs/modding/field-scripts.md), placed the
         * same way. */
        compiled = skies_field_script_patched(path, cursor, &length);
        if (compiled != 0) {
            arena_free_list0(cursor);
            aligned_size = (length + 0x1F) & ~0x1F;
            cursor = arena_allocate_counted_list0(1, aligned_size);
            memset(cursor, 0, aligned_size);
            memcpy(cursor, compiled, length);
        }
        resource = cursor;
        skies_script_file_to_host(cursor, length);

        *(u32 *)(((u8 *)&field_script_state) + 0x824) = *(u32 *)(cursor + 8);
        cursor += 0xC;

        if (*(u32 *)(((u8 *)&field_script_state) + 0x824) != 0) {
            *(GuestPtr *)(((u8 *)&field_script_state) + 0x820) = GUEST(arena_allocate_counted_list0(
                1, *(u32 *)(((u8 *)&field_script_state) + 0x824) * 0x14));
            table_size = *(u32 *)(((u8 *)&field_script_state) + 0x824) * 0x14;
            memcpy(HOST(*(GuestPtr *)(((u8 *)&field_script_state) + 0x820)), cursor, table_size);
            cursor += table_size;
        } else {
            *(GuestPtr *)(((u8 *)&field_script_state) + 0x820) = 0;
        }

        aligned_size -= (*(u32 *)(((u8 *)&field_script_state) + 0x824) * 0x14 + 8);
        body = arena_allocate_counted_list0(1, ((aligned_size >> 2) + 1) << 2);
        *(GuestPtr *)(((u8 *)&field_script_state) + 0) = GUEST(body);
        if (*(GuestPtr *)(((u8 *)&field_script_state) + 0) == 0) {
            debug_print_compiled_out(field_script_load_message2);
        }

        /* Retail copies aligned_size bytes, the last 4 of them from past the block. */
        memcpy(body, cursor, aligned_size - 4);
        memset(body + aligned_size - 4, 0, 4);
        *(GuestPtr *)(((u8 *)&field_script_state) + 4) = *(GuestPtr *)(((u8 *)&field_script_state) + 0);
        *(u32 *)(body + (aligned_size & ~3)) = 0xC;

        if (resource != 0) {
            skies_script_file_released(resource);
            arena_free_list0(resource);
        }
        return 1;
    }
    return 0;
}

/* --- 0x801F72F8: tear down the field script scene --- */

/*
 * Departure from the decomp: the
 * field engine's state field_script_state keeps its retail 0x1920-byte layout, since 173
 * units read it at retail offsets (config/data_layouts.json), so the script image at
 * +0x00, the task records at +0x10 and the entry table at +0x820 are guest addresses
 * (guest.h) instead of pointers that would move every later field on a 64-bit host.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * Runs the scene resets screen_transition_release_and_clear, script_rumble_state_reset and script_camera_path_free and clears the
 * flag at +0x191C. It frees the three heap blocks at +0x00, +0x820 and +0x10
 * (arena_free_list0) and clears their slots, the state word and both cursor halfwords,
 * then copies the level from game_progress. When field_left_for_stage is set it also resets
 * the script masks and counters and the 128 slot bytes of script_byte_variables.
 */

s32 field_script_scene_teardown(void)
{
    u32 i;
    u8 *slots;

    screen_transition_release_and_clear();
    script_rumble_state_reset();
    script_camera_path_free();
    (*(FieldScriptSceneTeardownScene *)&field_script_state).flag_191C = 0;
    if ((*(FieldScriptSceneTeardownScene *)&field_script_state).model_00 != 0) {
        arena_free_list0(HOST((*(FieldScriptSceneTeardownScene *)&field_script_state).model_00));
        (*(FieldScriptSceneTeardownScene *)&field_script_state).model_00 = 0;
    }
    if ((*(FieldScriptSceneTeardownScene *)&field_script_state).model_820 != 0) {
        arena_free_list0(HOST((*(FieldScriptSceneTeardownScene *)&field_script_state).model_820));
        (*(FieldScriptSceneTeardownScene *)&field_script_state).model_820 = 0;
    }
    (*(FieldScriptSceneTeardownScene *)&field_script_state).state_824 = 0;
    (*(FieldScriptSceneTeardownScene *)&field_script_state).cursor_08 = 0;
    (*(FieldScriptSceneTeardownScene *)&field_script_state).cursor_0A = 0;
    if ((*(FieldScriptSceneTeardownScene *)&field_script_state).model_10 != 0) {
        arena_free_list0(HOST((*(FieldScriptSceneTeardownScene *)&field_script_state).model_10));
        (*(FieldScriptSceneTeardownScene *)&field_script_state).model_10 = 0;
    }
    (*(FieldScriptSceneTeardownScene *)&field_script_state).level_1548 = game_progress.title_rating;
    if (field_left_for_stage != 0) {
        (*(FieldScriptSceneTeardownScene *)&field_script_state).mask_156C = 0xFFFF;
        (*(FieldScriptSceneTeardownScene *)&field_script_state).mask_15D0 = 0xFFFE;
        (*(FieldScriptSceneTeardownScene *)&field_script_state).zero_1578 = 0;
        (*(FieldScriptSceneTeardownScene *)&field_script_state).zero_1574 = 0;
        (*(FieldScriptSceneTeardownScene *)&field_script_state).zero_1570 = 0;
        (*(FieldScriptSceneTeardownScene *)&field_script_state).zero_1568 = 0;
        (*(FieldScriptSceneTeardownScene *)&field_script_state).zero_1564 = 0;
        (*(FieldScriptSceneTeardownRuntime *)&event_flag_bits).counters_E8[0] = 0;
        (*(FieldScriptSceneTeardownRuntime *)&event_flag_bits).counters_E8[1] = 0;
        (*(FieldScriptSceneTeardownRuntime *)&event_flag_bits).counters_E8[2] = 0;
        (*(FieldScriptSceneTeardownRuntime *)&event_flag_bits).counters_E8[3] = 0;
        (*(FieldScriptSceneTeardownRuntime *)&event_flag_bits).counters_E8[4] = 0;
        (*(FieldScriptSceneTeardownRuntime *)&event_flag_bits).counters_E8[5] = 0;
        (*(FieldScriptSceneTeardownRuntime *)&event_flag_bits).flags_80 &= 0xFFFFFFFD;
        (*(FieldScriptSceneTeardownRuntime *)&event_flag_bits).flags_84 &= ~0x80000000;
        (*(FieldScriptSceneTeardownRuntime *)&event_flag_bits).flags_88 &= 0xFFFFFFFE;
        (*(FieldScriptSceneTeardownRuntime *)&event_flag_bits).flags_88 &= 0xFFFFFFFD;
        (*(FieldScriptSceneTeardownRuntime *)&event_flag_bits).flags_88 &= ~0x80000000;
        (*(FieldScriptSceneTeardownRuntime *)&event_flag_bits).flags_88 &= 0xFFFFFFFB;
        (*(FieldScriptSceneTeardownRuntime *)&event_flag_bits).flags_88 &= 0xFFFFDFFF;
        (*(FieldScriptSceneTeardownRuntime *)&event_flag_bits).flags_88 &= 0xFFFDFFFF;
        slots = script_byte_variables.slots_80;
        for (i = 0; i < 128; i++) {
            *slots++ = 0;
        }
    }
    return 1;
}

/* --- 0x801F7500: free the scripted camera path --- */

/*
 * Departure from the decomp: the path
 * slot at field_script_state+0x1914 holds a guest address (guest.h), since field_script_state
 * keeps its retail 0x1920-byte layout (config/data_layouts.json). The path itself is
 * a heap block script_cmd_camera_path_build allocates at its host size, with host pointers that
 * script_camera_path_advance and bezier_handles_from_points read in place, so its word at +0x04 (the current
 * node, which script_cmd_camera_path_build and script_camera_path_advance declare as a u32) is a u32 here too
 * instead of a pointer that would move every later member.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * When a path is installed, frees each node's position, target and their control
 * points, the per-node value array, the four pointer arrays, the duration array and
 * the path itself (arena_free_list0), clearing each slot, and clears the path-ready word
 * at +0x15CC.
 */

void script_camera_path_free(void)
{
    ScriptCameraPathFreeObject *object =
        (ScriptCameraPathFreeObject *)HOST(*(GuestPtr *)(((u8 *)&field_script_state) + 0x1914));
    u32 index;

    if (object != 0) {
        if (object->field_0C[0] != 0) {
            arena_free_list0(object->field_0C[0]);
            object->field_0C[0] = 0;
        }
        if (object->field_14[0] != 0) {
            arena_free_list0(object->field_14[0]);
            object->field_14[0] = 0;
        }

        for (index = 0; index < object->count - 1; index++) {
            if (object->field_0C[index + 1] != 0) {
                arena_free_list0(object->field_0C[index + 1]);
                object->field_0C[index + 1] = 0;
            }
            if (object->field_14[index + 1] != 0) {
                arena_free_list0(object->field_14[index + 1]);
                object->field_14[index + 1] = 0;
            }
            if (object->field_10[index].first != 0) {
                arena_free_list0(object->field_10[index].first);
                object->field_10[index].first = 0;
            }
            if (object->field_10[index].second != 0) {
                arena_free_list0(object->field_10[index].second);
                object->field_10[index].second = 0;
            }
            if (object->field_18[index].first != 0) {
                arena_free_list0(object->field_18[index].first);
                object->field_18[index].first = 0;
            }
            if (object->field_18[index].second != 0) {
                arena_free_list0(object->field_18[index].second);
                object->field_18[index].second = 0;
            }
        }

        if (object->field_1C != 0) {
            arena_free_list0(object->field_1C);
            object->field_1C = 0;
        }
        if (object->field_0C != 0) {
            arena_free_list0(object->field_0C);
            object->field_0C = 0;
        }
        if (object->field_14 != 0) {
            arena_free_list0(object->field_14);
            object->field_14 = 0;
        }
        if (object->field_10 != 0) {
            arena_free_list0(object->field_10);
            object->field_10 = 0;
        }
        if (object->field_18 != 0) {
            arena_free_list0(object->field_18);
            object->field_18 = 0;
        }
        if (object->field_08 != 0) {
            arena_free_list0(object->field_08);
            object->field_08 = 0;
        }
        if (*(GuestPtr *)(((u8 *)&field_script_state) + 0x1914) != 0) {
            arena_free_list0(HOST(*(GuestPtr *)(((u8 *)&field_script_state) + 0x1914)));
            *(GuestPtr *)(((u8 *)&field_script_state) + 0x1914) = 0;
        }
        *(s32 *)(((u8 *)&field_script_state) + 0x15CC) = 0;
    }
}

/* --- 0x801F773C: advance the scripted camera along its path --- */

/*
 * Departure from the decomp: the path slot at field_script_state+0x1914 holds a guest address (guest.h), since
 * field_script_state keeps its retail 0x1920-byte layout (config/data_layouts.json) and a
 * pointer there would move the frame counter at +0x1918. The path is a heap block
 * script_cmd_camera_path_build builds at its host size, so its own members stay host pointers.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * With a path installed: when the frame counter reaches the current node's duration
 * it restarts the counter and moves to the next node, wrapping to node 1 before the
 * two closing nodes. It interpolates the camera position (bezier_cubic_evaluate) into +0x18FC
 * and a look-at point from the node targets and their control points, turns the pair
 * into angles at +0x1908 (points_to_rotation), interpolates the roll into the third angle,
 * and counts the frame.
 */

#pragma STDC FP_CONTRACT ON /* retail: #pragma fp_contract on (decision 0013) */
void script_camera_path_advance(void)
{
    ScriptCameraPathAdvanceGlobal *global;
    ScriptCameraPathAdvanceState *state;
    Vec3f local;

    global = &(*(ScriptCameraPathAdvanceGlobal *)&field_script_state);
    state = (ScriptCameraPathAdvanceState *)HOST(global->state_1914);
    if (state == 0) {
        return;
    }

    if (global->time_1918 == state->times[state->index]) {
        global->time_1918 = 0;
        state->index++;
        if (state->index >= state->count - 2) {
            state->index = 1;
        }
    }

    bezier_cubic_evaluate((f32)global->time_1918,
                (f32)state->times[state->index],
                state->first[state->index],
                state->second[state->index].vectors[0],
                state->second[state->index].vectors[1],
                state->first[state->index + 1],
                &(*(ScriptCameraPathAdvanceGlobal *)&field_script_state).vector_18FC);
    bezier_cubic_evaluate((f32)global->time_1918,
                (f32)state->times[state->index],
                state->third[state->index],
                state->fourth[state->index].vectors[0],
                state->fourth[state->index].vectors[1],
                state->third[state->index + 1],
                &local);
    points_to_rotation(&local, &(*(ScriptCameraPathAdvanceGlobal *)&field_script_state).vector_18FC,
                (*(ScriptCameraPathAdvanceGlobal *)&field_script_state).angles_1908);

    (*(ScriptCameraPathAdvanceGlobal *)&field_script_state).angles_1908[2] =
        (s32)(182.04445f *
              (state->angles[state->index] +
               (((f32)global->time_1918 - 0.0f) /
                ((f32)state->times[state->index] - 0.0f) *
                (state->angles[state->index + 1] -
                 state->angles[state->index]))));
    global->time_1918++;
}
#pragma STDC FP_CONTRACT DEFAULT /* retail: #pragma fp_contract reset (decision 0013) */

/* --- 0x801F7958: initialise the field script runtime --- */

/*
 * Departure from the decomp: the
 * field engine's state field_script_state keeps its retail 0x1920-byte layout, since 173
 * units read it at retail offsets (config/data_layouts.json), so the current script
 * cursor at +0x04, the task records at +0x10, the lazy buffer at +0x14 and the camera
 * path at +0x1914 hold guest addresses (guest.h) instead of pointers that would move
 * every later field on a 64-bit host. The cursor starts at the end-of-script word at
 * +0x818, whose guest address is its retail address. The two allocations keep their
 * retail sizes: 0x180 task records of 0x34 bytes and 0x180 lazy entries of 8 bytes,
 * which is why those records keep retail layout as well.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * Stores the end-of-script word 0xC at +0x818 and points the cursor at it, clears the
 * return-stack depth and the word at +0x1874 and sets the stack limit 0x20, clears the
 * path slot and the active-task count, allocates and zeroes the 0x4E00-byte record
 * array (warning when one was already allocated) and the 0xC00-byte lazy buffer
 * (warning on failure) from heap 1, and clears the 256 variable pairs at +0x18.
 */

s32 field_script_runtime_init(void)
{
    s32 index;
    FieldScriptRuntimeInitGlobal *state;
    char *strings = field_script_runtime_init_message;

    (*(FieldScriptRuntimeInitGlobal *)&field_script_state).field_818 = 0xC;
    (*(FieldScriptRuntimeInitGlobal *)&field_script_state).field_00 = 0;
    (*(FieldScriptRuntimeInitGlobal *)&field_script_state).field_04 = GUEST(&(*(FieldScriptRuntimeInitGlobal *)&field_script_state).field_818);
    (*(FieldScriptRuntimeInitGlobal *)&field_script_state).field_1874 = 0;
    (*(FieldScriptRuntimeInitGlobal *)&field_script_state).field_187A = 0;
    (*(FieldScriptRuntimeInitGlobal *)&field_script_state).field_1878 = 0x20;
    (*(FieldScriptRuntimeInitGlobal *)&field_script_state).field_1914 = 0;
    (*(FieldScriptRuntimeInitGlobal *)&field_script_state).field_0A = 0;

    if ((*(FieldScriptRuntimeInitGlobal *)&field_script_state).field_10 != 0) {
        debug_print_compiled_out(strings + 0xA4);
    }

    (*(FieldScriptRuntimeInitGlobal *)&field_script_state).field_0C = 0x180;
    (*(FieldScriptRuntimeInitGlobal *)&field_script_state).field_10 = GUEST(arena_allocate_counted_list0(1, 0x4E00));
    if ((*(FieldScriptRuntimeInitGlobal *)&field_script_state).field_10 == 0) {
        debug_print_compiled_out(strings + 0xC8);
    }

    (*(FieldScriptRuntimeInitGlobal *)&field_script_state).field_14 = GUEST(arena_allocate_counted_list0(1, 0xC00));
    if ((*(FieldScriptRuntimeInitGlobal *)&field_script_state).field_14 == 0) {
        debug_print_compiled_out(strings + 0xE8);
    }

    memset(HOST((*(FieldScriptRuntimeInitGlobal *)&field_script_state).field_10), 0, 0x4E00);
    memset(HOST((*(FieldScriptRuntimeInitGlobal *)&field_script_state).field_14), 0, 0xC00);

    state = &(*(FieldScriptRuntimeInitGlobal *)&field_script_state);
    for (index = 0; index < 0x100; index++) {
        state->slots[index].field_04 = 0;
        state->slots[index].field_00 = 0;
    }

    return 1;
}

/* --- 0x801F7B04: set script variable 15 --- */

/*
 * script_set_variable15: set script variable 15.
 *
 * Game: writes the script variable at field_script_state +0x1580, the one the expression evaluator
 *   compares as 16 unsigned bits. The warp, stage and save code set it.
 * In: value.
 * Out: none.
 * Side effects: writes the variable.
 * Confirmed: read from the code and the decompiled source; not traced in a run; what the
 *   scripts use it for has not been seen in a run
 */
void script_set_variable15(s32 value) {
    (*(ScriptSetVariable15BattleRouteState *)&field_script_state).field_1580 = value;
}

/* --- 0x801F7B14: script command: wait for a named resource --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout (field_script_runtime_init
 * allocates 0x180 of them in 0x4E00 bytes), so its cursor at +0x1C and the name it
 * keeps at +0x30 are guest addresses (guest.h), as in script_command_parse's override; the
 * decomp casts the u32 cursor to a pointer, which truncates a host address, and
 * declares +0x30 char *, an 8-byte field on the host. The name offset is added to
 * the cursor as an s32, as in script_cmd_goto's override: a zero-extended u32 would move
 * a 64-bit pointer 4 GiB on. strlen takes the host size_t.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it reads the relative name offset at cursor+4, steps the cursor
 * by 8, clears +0x04 and keeps the name at +0x30. On update (flag 2) it builds the
 * path prefix sound_file_path_prefix + name + script_sound_path_suffix in a heap block and passes it to
 * sound_track_none_loading; a nonzero answer clears the name, frees the path and returns 0,
 * otherwise it frees the path. It then returns 1 exactly when flag bit 3 is clear.
 * As on the console, the allocation is not checked before the string operations.
 */

s32 script_cmd_wait_resource(u32 flags, State *state)
{
    u16 masked_flags;
    u8 *base;
    u8 *cursor;
    u32 offset;
    char *name;
    char *path;

    masked_flags = flags;
    if (flags & 1) {
        base = (u8 *)HOST(state->cursor_1C);
        cursor = base + 4;
        offset = *(u32 *)(base + 4);
        name = (char *)(cursor + (s32)offset);
        state->cursor_1C = GUEST(cursor + 4);

        state->status = 0;
        state->name = GUEST(name);
    }
    if (masked_flags & 2) {
        path = arena_allocate_counted_list0(
            1, strlen(sound_file_path_prefix) + strlen((char *)HOST(state->name)) + 5);
        fn_8025F120(path, sound_file_path_prefix);
        fn_8025F0B0(path, (char *)HOST(state->name));
        fn_8025F0B0(path, script_sound_path_suffix);
        if (sound_track_none_loading(path) != 0) {
            state->name = 0;
            if (path != 0) {
                arena_free_list0(path);
            }
            return 0;
        }
        if (path != 0) {
            arena_free_list0(path);
        }
    }

    /* The script completion predicate is one when bit 3 is clear. */
    return (u32)__cntlzw(masked_flags & 8) >> 5;
}

/* --- 0x801F7C18: script command: dispatch a named resource --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout (field_script_runtime_init
 * allocates 0x180 of them in 0x4E00 bytes), so its cursor at +0x1C is a guest
 * address (guest.h), as in script_command_parse's override; the decomp casts the u32 cursor
 * to a pointer, which truncates a host address. The name offset is added to the
 * cursor as an s32, as in script_cmd_goto's override: a zero-extended u32 would move a
 * 64-bit pointer 4 GiB on. strlen takes the host size_t.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it reads the relative name offset at cursor+4 and steps the
 * cursor by 8, builds the path prefix sound_file_path_prefix + name + script_sound_path_suffix in a heap
 * block, passes it to sound_track_start_loading and frees it. It returns flag bit 3.
 */

s32 script_cmd_dispatch_resource(u32 flags, ScriptCmdDispatchResourceState *state)
{
    u16 masked_flags;
    u8 *base;
    u8 *cursor;
    u32 offset;
    char *name;
    char *path;

    masked_flags = flags;
    if (flags & 1) {
        base = (u8 *)HOST(state->cursor_1C);
        cursor = base + 4;
        offset = *(u32 *)(base + 4);
        name = (char *)(cursor + (s32)offset);
        state->cursor_1C = GUEST(cursor + 4);

        path = arena_allocate_counted_list0(
            1, strlen(sound_file_path_prefix) + strlen(name) + 5);
        fn_8025F120(path, sound_file_path_prefix);
        fn_8025F0B0(path, name);
        fn_8025F0B0(path, script_sound_path_suffix);
        sound_track_start_loading(path);
        if (path != 0) {
            arena_free_list0(path);
        }
    }

    return (s16)((masked_flags >> 3) & 1);
}

/* --- 0x801F7CD8: script command: release the screen transition's buffers --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout
 * (field_script_runtime_init allocates 0x180 of them in 0x4E00 bytes), so its cursor at +0x1C is a
 * guest address (guest.h), as in script_command_parse's override; the decomp declares it
 * u8 *, which moves the field on a 64-bit host.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it steps the cursor past the command word and calls screen_transition_release
 * (which ignores the cursor it is passed). It returns 1 for the destruct message
 * (flag 8), otherwise 0.
 */

int script_cmd_release_transition(u32 flags, ParserState *state)
{
    u8 *cursor;
    u16 value = flags;
    if (value & 1) {
        cursor = (u8 *)HOST(state->cursor_1C);
        state->cursor_1C = GUEST(cursor + 4);
        screen_transition_release(cursor);
    }
    if (value & 8) return 1;
    return 0;
}
