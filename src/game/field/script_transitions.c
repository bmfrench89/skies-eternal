/*
 * script_transitions: script commands that start screen transitions and sound effects..
 */

#include "float_convert.h"
#include "guest.h"
#include "field_actor.h"
#include "field_script_state.h"
#include "script_fade_wave.h"

typedef unsigned char u8;
typedef unsigned short u16;
typedef signed short s16;
typedef signed int s32;
typedef unsigned int u32;
typedef float f32;
typedef double f64;
typedef signed char s8;

typedef struct State {
    u8 pad[0x1C];
    GuestPtr cursor;
} State;

typedef struct ScriptCmdPostParamBlockBlock {
    u32 field_00;
    u8 pad_04[0x14];
    u16 field_18;
    u8 pad_1A[2];
    f32 field_1C;
    f32 field_20;
    f32 field_24;
    f32 field_28;
    f32 field_2C;
    f32 field_30;
    u32 field_34;
} ScriptCmdPostParamBlockBlock;

typedef struct ScriptCmdPostParamBlockState {
    u8 pad_00[0x8];
    s32 field_08;
    u8 pad_0C[0x4];
    s16 count_10;
    u8 pad_12[0xA];
    GuestPtr cursor_1C;
    u32 field_20;
    u32 field_24;
    u32 field_28;
    u32 field_2C;
    GuestPtr block_30;
} ScriptCmdPostParamBlockState;

typedef struct ScriptCmdMv3RouteObject {
    u32 state;
    u8 pad_04[0x14];
    u16 identifier;
    u8 pad_1A[2];
    u32 count;
    u8 *entries;
    void *path_24;
} ScriptCmdMv3RouteObject;

typedef struct ScriptCmdMv3RouteRecord {
    u8 pad_00[0x24];
    FieldActor *actor_24;
} ScriptCmdMv3RouteRecord;

typedef struct ScriptCmdMv3RouteState {
    u8 pad_00[8];
    s32 handle;
    u8 pad_0C[4];
    s16 retry_count;
    u8 pad_12[0xA];
    GuestPtr cursor;
    u32 handle_arg0;
    u32 handle_arg1;
    u32 handle_arg2;
    u32 handle_arg3;
    GuestPtr object;
} ScriptCmdMv3RouteState;

typedef struct ScriptCmdPostTag25Object {
    u32 state;
    u8 pad_04[0x14];
    u16 field_18;
    u8 pad_1A[2];
    u32 field_1C;
    u32 field_20;
    f32 field_24;
    f32 field_28;
    u32 field_2C;
} ScriptCmdPostTag25Object;

typedef struct CommandObject {
    u32 state;
    u8 pad_04[0x14];
    u16 identifier;
    u8 pad_1A[2];
    s32 first_value;
    s32 second_value;
    f32 first_float;
    f32 second_float;
    s32 third_value;
} CommandObject;

typedef struct ParserState {
    u8 pad_00[0x8];
    s32 handle;
    u8 pad_0C[0x4];
    s16 retry_count;
    u8 pad_12[0xA];
    GuestPtr cursor;
    u32 handle_arg0;
    u32 handle_arg1;
    u32 handle_arg2;
    u32 handle_arg3;
    GuestPtr object;
} ParserState;

typedef struct ScriptCmdPostType6Tag1aBlock {
    u32 field_00;
    u8 pad_04[0x14];
    u16 field_18;
    u16 field_1A;
} ScriptCmdPostType6Tag1aBlock;

typedef struct ScriptCmdPostType6Tag19Object {
    u32 state;
    u8 pad_04[0x14];
    u16 field_18;
    u16 field_1A;
    u32 field_1C;
    f32 field_20;
    f32 field_24;
    f32 field_28;
    f32 field_2C;
    f32 field_30;
    f32 field_34;
} ScriptCmdPostType6Tag19Object;

typedef struct ScriptCmdTransitionFadeParserState {
    u8 pad_00[0x1C];
    GuestPtr cursor_1C;
} ScriptCmdTransitionFadeParserState;

typedef struct ScriptCmdDispatchPrefixedState {
    u8 pad_00[0x1c];
    GuestPtr cursor_1C;
} ScriptCmdDispatchPrefixedState;

typedef struct ScriptCmdJumpToActorPayload ScriptCmdJumpToActorPayload;
typedef struct ScriptCmdJumpToActorObject {
    u32 state;
    u8 pad_04[0x14];
    u16 identifier;
    u8 pad_1A[2];
    u32 field_1C;
    u8 pad_20[0x14];
    void *resource_34;
    ScriptCmdJumpToActorPayload *payload_38;
    u8 pad_3C[8];
} ScriptCmdJumpToActorObject;

typedef struct ScriptCmdJumpToActorPayload {
    f32 field_00;
    f32 field_04;
    f32 field_08;
    u8 pad_0C[0xC];
    f32 field_18;
    s32 field_1C;
    s32 field_20;
    f32 field_24;
    s32 field_28;
    s32 field_2C;
    f32 field_30;
    f32 field_34;
    f32 field_38;
    u8 pad_3C[0xC];
    f32 field_48;
    s32 field_4C;
    s32 field_50;
    f32 field_54;
    s32 field_58;
    s32 field_5C;
    f32 field_60;
    f32 field_64;
    f32 field_68;
    u8 pad_6C[0xC];
    f32 field_78;
    s32 field_7C;
    s32 field_80;
    f32 field_84;
    s32 field_88;
    s32 field_8C;
} ScriptCmdJumpToActorPayload;

typedef struct ScriptCmdRoutePathTag17Node {
    u8 pad_00[8];
    GuestPtr target_08;
} ScriptCmdRoutePathTag17Node;

typedef struct ScriptCmdPostType6Tag12Block {
    u32 field_00;
    u8 data_04[0x14];
    u16 field_18;
    u8 data_1A[2];
    s32 field_1C;
    s32 field_20;
    f32 field_24;
} ScriptCmdPostType6Tag12Block;

typedef struct ScriptCmdPostType6Tag12State {
    u8 data_00[0x8];
    s32 field_08;
    u8 data_0C[0x4];
    s16 field_10;
    u8 data_12[0xA];
    GuestPtr cursor_1C;
    u32 field_20;
    u32 field_24;
    u32 field_28;
    u32 field_2C;
    GuestPtr block_30;
} ScriptCmdPostType6Tag12State;

typedef struct ScriptCmdPostType6Tag14Block {
    u32 field_00;
    u8 pad_04[0x14];
    u16 field_18;
    u8 pad_1A[2];
    s32 field_1C;
    s32 field_20;
    f32 field_24;
} ScriptCmdPostType6Tag14Block;

typedef struct ScriptCmdPostType6Tag13Block {
    u32 state;
    u8 pad_04[0x14];
    u16 identifier;
    u8 pad_1A[2];
    s32 field_1C;
    s32 field_20;
    f32 field_24;
} ScriptCmdPostType6Tag13Block;

typedef struct ScriptCmdPostType6Tag13State {
    u8 pad_00[0x8];
    s32 handle;
    u8 pad_0C[0x4];
    s16 retry_count;
    u8 pad_12[0xA];
    GuestPtr cursor;
    u32 handle_arg0;
    u32 handle_arg1;
    u32 handle_arg2;
    u32 handle_arg3;
    GuestPtr block;
} ScriptCmdPostType6Tag13State;

typedef struct ScriptCmdPostType6Tag0bBlock {
    u32 state;
    u8 pad_04[0x14];
    u16 identifier;
    u8 pad_1A[2];
    f32 value_1C;
    f32 value_20;
    f32 value_24;
    u32 value_28;
    u32 value_2C;
    u32 value_30;
    f32 value_34;
} ScriptCmdPostType6Tag0bBlock;

typedef struct ScriptCmdPostType6Tag0aObject {
    u32 state;
    u8 pad_04[0x14];
    u16 identifier;
    u8 pad_1A[2];
    f32 field_1C;
    f32 field_20;
    f32 field_24;
    s32 field_28;
    s32 field_2C;
    s32 field_30;
    f32 field_34;
} ScriptCmdPostType6Tag0aObject;

typedef struct ScriptCmdParseRouteObjectObject {
    u32 state;
    u8 pad_04[0x14];
    u16 identifier;
    u8 pad_1A[2];
    u32 count;
    u8 *entries;
} ScriptCmdParseRouteObjectObject;

_Static_assert(sizeof(State) == 0x20, "the task record cursor is at +0x1C");
_Static_assert(sizeof(ScriptCmdPostParamBlockState) == 0x34, "a task record is 0x34 bytes");
_Static_assert(__builtin_offsetof(ScriptCmdMv3RouteRecord, actor_24) == 0x28, "task slot 0 is at host +0x28 (task.h)");
_Static_assert(sizeof(ScriptCmdMv3RouteState) == 0x34, "a task record is 0x34 bytes");
_Static_assert(sizeof(ScriptCmdMv3RouteObject) <= 0x44, "the command object fits its 0x44-byte block");
_Static_assert(sizeof(ParserState) == 0x34, "a task record is 0x34 bytes");
_Static_assert(sizeof(ScriptCmdTransitionFadeParserState) == 0x20, "the task record cursor is at +0x1C");
_Static_assert(sizeof(ScriptCmdDispatchPrefixedState) == 0x20, "the task record cursor is at +0x1C");
_Static_assert(__builtin_offsetof(ScriptCmdRoutePathTag17Node, target_08) == 0x08, "script state target is retail +0x08");
_Static_assert(sizeof(ScriptCmdPostType6Tag12State) == 0x34, "a task record is 0x34 bytes");
_Static_assert(sizeof(ScriptCmdPostType6Tag13State) == 0x34, "a task record is 0x34 bytes");

extern char script_transition_messages[];
extern char script_cmd_post_tag25_message1[];
extern char script_cmd_post_tag25_message2[];
extern char script_cmd_post_type6_tag20_message1[];
extern char script_cmd_post_type6_tag20_message2[];
extern char script_cmd_post_type6_tag1a_message1[];
extern char script_cmd_post_type6_tag1a_message2[];
extern char script_cmd_post_type6_tag19_message1[];
extern char script_cmd_post_type6_tag19_message2[];
extern char script_cmd_post_type6_tag12_message1[];
extern char script_cmd_post_type6_tag12_message2[];
extern char script_cmd_post_type6_tag14_message1[];
extern char script_cmd_post_type6_tag14_message2[];
extern char script_cmd_post_type6_tag13_message1[];
extern char script_cmd_post_type6_tag13_message2[];
extern char script_cmd_post_type6_tag0b_message1[];
extern char script_cmd_post_type6_tag0b_message2[];
extern char script_cmd_post_type6_tag0a_message1[];
extern char script_cmd_post_type6_tag0a_message2[];
extern ScriptFadeWave script_fade_wave;
extern FieldScriptState field_script_state;
extern char *sound_file_path_prefix;
extern FieldActor *player_actor;
extern s32 vsyncs_per_frame;
extern const char script_sound_path_suffix[];
extern const char script_bpms_path_suffix[];
extern const char script_bsms_path_suffix[];

extern void screen_transition_start_grid(float depth, float x, float y, float time, float z, int mode, signed char variant);
extern void *screen_transition_start_wave(float depth, float x, float y, float time, float first, signed char kind, signed char flagged);
extern void *field_record_find_first(u32 kind, u32 identifier);
extern int field_message_post(u32, u32, u32, u32);
extern void fade_wave_secondary_start(s32 value, s32 count, f32 start, f32 end);
extern void fade_wave_primary_start(s32 value, s32 count, f32 start, f32 end);
extern ScriptCmdMv3RouteRecord *field_index_spawned_object(u32 key);
extern void script_path_snap_ground(s32 count, void *records, FieldActor *target);
extern void *spline_path_build(s32 count, void *records, f32 *initial);
extern void spline_path_free(void *path);
extern void *spline_path_build_twin(s32 count, void *records, f32 *initial);
extern void positional_sfx_start(s32 first, s8 second, s8 third, s8 fourth, u16 fifth, u8 sixth, f32 value0, f32 value1, f32 value2, f32 value3);
extern void sfx_task_stop_sequence(s32 value);
extern void panned_sfx_start(s32 first, s32 second, s32 third, s32 fourth, s32 fifth, u8 sixth, f32 first_float, f32 second_float, f32 third_float, f32 fourth_float);
extern void plain_sfx_start(s32 first, s8 second, s8 third, s32 fourth, f32 fifth, f32 sixth, f32 seventh);
extern void debug_print_compiled_out(char *format, ...);
extern void arena_free_list0(void *resource);
extern ScriptCmdPostParamBlockBlock *arena_allocate_counted_list0(s32 heap, u32 size);
extern float script_eval_expression(u8 **cursor);
extern void script_command_post_object(ScriptCmdPostParamBlockState *state, u32 type, u32 identifier, u32 tag, u32 instance, ScriptCmdPostParamBlockBlock *block);
extern void effect_intensity_start(s32 mode, f32 value);
extern void sound_handle_stop_fading(u32 object, s32 mode);
extern void sound_request_stop_by_id(s32 value);
extern void sound_slots_stop(u8 *cursor);
extern void audio_manager_stream_shutdown(u8 *cursor);
extern void *sound_effect_play_wrapper(s32 first, s32 second, int third);
extern void *sound_effect_play(s32 value, s8 first, s8 second);
extern void music_queue_request(s32 owner, s32 kind_wide, s32 mode_wide);
extern void sound_manager_empty_stub(void *resource, u32 type, s32 value);
extern void sound_bank_load_and_wait(void *path);
extern char *fn_8025F0B0(char *dst, const char *src);
extern char *fn_8025F120(char *dst, const char *src);
extern double fn_8026216C(double value);
extern __SIZE_TYPE__ strlen(const char *str);

int script_cmd_screen_transition(unsigned int flags, State *state);
s32 script_cmd_post_param_block(u32 flags, ScriptCmdPostParamBlockState *state);
s32 script_cmd_mv3_route(u32 flags, ScriptCmdMv3RouteState *state);
s32 script_cmd_post_tag25(u32 flags, ScriptCmdMv3RouteState *state);
s32 script_cmd_load_route_path(u32 flags, ScriptCmdMv3RouteState *state);
s32 script_cmd_post_type6_tag20(u32 flags, ParserState *state);
s32 script_cmd_post_type6_tag1a(u32 flags, ScriptCmdPostParamBlockState *state);
s32 script_cmd_post_type6_tag19(u32 flags, ScriptCmdMv3RouteState *state);
s32 script_cmd_transition_fade(u32 flags, ScriptCmdTransitionFadeParserState *state);
s16 script_cmd_transition_three_value(u32 flags, ScriptCmdTransitionFadeParserState *state);
int script_cmd_streams_shutdown(u32 flags, ScriptCmdTransitionFadeParserState *state);
int script_cmd_release_playback(u32 flags, ScriptCmdTransitionFadeParserState *state);
s32 script_cmd_stop_sound_request(u32 flags, ScriptCmdTransitionFadeParserState* state);
s16 script_cmd_sound_effect(u32 flags, ScriptCmdTransitionFadeParserState *state);
s16 script_cmd_stop_sound_request_from3(u32 flags, ScriptCmdTransitionFadeParserState* state);
s32 script_cmd_remove_linked_entry(u32 flags, ScriptCmdTransitionFadeParserState* state);
s32 script_cmd_positional_sfx(u32 flags, ScriptCmdTransitionFadeParserState *state);
s16 script_cmd_panned_sfx(u32 flags, ScriptCmdTransitionFadeParserState *state);
s32 script_cmd_plain_sfx(u32 flags, ScriptCmdTransitionFadeParserState *state);
s16 script_cmd_sound_effect_priority(u32 flags, ScriptCmdTransitionFadeParserState *state);
s32 script_cmd_dispatch_prefixed(u32 flags, ScriptCmdDispatchPrefixedState *state);
s32 script_cmd_convert_duration(u32 flags, ScriptCmdTransitionFadeParserState *state);
s16 script_cmd_music_request(u32 flags, ScriptCmdTransitionFadeParserState *state);
s16 script_cmd_dispatch_bpms_bsms(u32 flags, ScriptCmdTransitionFadeParserState *state);
s32 script_cmd_jump_to_actor(u32 flags, ScriptCmdMv3RouteState *state);
s32 script_cmd_route_path_tag17(u32 flags, ScriptCmdMv3RouteState *state);
s32 script_cmd_route_path_b(u32 flags, ScriptCmdMv3RouteState *state);
s32 script_cmd_route_path_c(u32 flags, ScriptCmdMv3RouteState *state);
s32 script_cmd_post_type6_tag12(u32 flags, ScriptCmdPostType6Tag12State *state);
s32 script_cmd_post_type6_tag14(u32 flags, ScriptCmdPostParamBlockState *state);
extern void skies_quick_door_command(int command);
s32 script_cmd_post_type6_tag13(u32 flags, ScriptCmdPostType6Tag13State *state);
s32 script_cmd_post_type6_tag0b(u32 flags, ScriptCmdPostType6Tag13State *state);
s32 script_cmd_post_type6_tag0a(u32 flags, ScriptCmdMv3RouteState *state);
s32 script_cmd_parse_route_object(u32 flags, ScriptCmdMv3RouteState *state);
s32 script_cmd_route_path_tag6(u32 flags, ScriptCmdMv3RouteState *state);

/* --- 0x801F7D2C: script command: start a screen transition --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout (field_script_runtime_init
 * allocates 0x180 of them in 0x4E00 bytes), so its cursor at +0x1C is a guest
 * address (guest.h), as in script_command_parse's override; the decomp declares it u8 *,
 * which moves the field on a 64-bit host.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it reads, after the command word, a kind, a first value, second
 * and third floats, a duration and a variant (kind, first, duration and variant are
 * sentinel-aware integers; kind and variant keep their signed low byte, so the
 * decomp's default check on the variant, which can never fire, is left out). A default
 * duration becomes lbl_8034C1A4 for kinds 0..3 and lbl_8034C1A8 otherwise. It stores
 * the cursor, then kinds 0..3 start screen_transition_start_wave and kinds 4/5 screen_transition_start_grid. It returns
 * flag bit 3.
 */

int script_cmd_screen_transition(unsigned int flags, State *state)
{
    u16 flag_bits = flags;
    u8 *cursor;
    int value;
    signed char kind;
    signed char variant;
    unsigned int duration;
    float second;
    float third;
    float first;
    float time;

    if (flags & 1) {
        cursor = (u8 *)HOST(state->cursor) + 4;
        if (3.4028235e38f == *(float *)cursor) {
            cursor += 4;
            value = 0x7fffffff;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        kind = (signed char)value;
        if (3.4028235e38f == *(float *)cursor) {
            cursor += 4;
            value = 0x7fffffff;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        first = value;
        second = script_eval_expression(&cursor);
        third = script_eval_expression(&cursor);
        if (3.4028235e38f == *(float *)cursor) {
            cursor += 4;
            value = 0x7fffffff;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        duration = value;
        if (3.4028235e38f == *(float *)cursor) {
            cursor += 4;
            value = 0x7fffffff;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        variant = (signed char)value;
        if (duration == 0x7fffffff) {
            switch (kind) {
            case 0:
            case 1:
            case 2:
            case 3:
                time = 120.0f;
                break;
            default:
                time = 10.0f;
                break;
            }
        } else {
            time = duration;
        }
        /* Retail's `variant == 0x7fffffff` default check is dropped: it compares
         * a signed char, so it can never fire. */
        state->cursor = GUEST(cursor);
        switch (kind) {
        case 0:
        case 1:
        case 2:
        case 3:
            screen_transition_start_wave(0.49f, second, third, time, first, kind, variant);
            break;
        case 4:
        case 5:
            screen_transition_start_grid(0.49f, 0.0f, third, time, 0.0f, 4, variant);
            break;
        }
    }
    return (short)((flag_bits >> 3) & 1);
}

/* --- 0x801F7F98: script command: post a parameter block --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout (field_script_runtime_init allocates 0x180 of
 * them in 0x4E00 bytes), so its cursor at +0x1C and the posted block it keeps at
 * +0x30 are guest addresses (guest.h), as in script_command_parse's override; the decomp casts
 * the u32 cursor to a pointer, which truncates a host address, and declares +0x20..
 * +0x30 pointers, which move every later field on a 64-bit host. The post words at
 * +0x20..+0x2C are u32 (type, identifier, tagged id and the object's guest address)
 * and go back to field_message_post as its definition declares them; +0x08 keeps its 0/1
 * answer.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it allocates the 0x44-byte block, reads a sentinel-aware
 * identifier (+0x18), six floats (+0x1C..+0x30) and a sentinel-aware value (+0x34),
 * stores the cursor and posts the block through script_command_post_object (type 6, tag 0x2E). On
 * update (flag 2) it retries the post while +0x08 is 0, counting at +0x10, or returns
 * 0 once the block reaches state 2. Otherwise it returns 1.
 */

s32 script_cmd_post_param_block(u32 flags, ScriptCmdPostParamBlockState *state) {
    u8 *cursor;
    ScriptCmdPostParamBlockBlock *block;
    s32 value;
    u16 flag_bits;

    flag_bits = (u16)flags;

    if (flags & 1) {
        cursor = (u8 *)HOST(state->cursor_1C);
        cursor += 4;
        block = arena_allocate_counted_list0(1, 0x44);
        state->block_30 = GUEST(block);

        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7fffffff;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        block->field_18 = (u16)value;

        block->field_1C = script_eval_expression(&cursor);
        block->field_20 = script_eval_expression(&cursor);
        block->field_24 = script_eval_expression(&cursor);
        block->field_28 = script_eval_expression(&cursor);
        block->field_2C = script_eval_expression(&cursor);
        block->field_30 = script_eval_expression(&cursor);

        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7fffffff;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        block->field_34 = value;
        state->cursor_1C = GUEST(cursor);
        block->field_00 = 0;
        script_command_post_object(state, 6, block->field_18, 0x2e,
                    (*(FieldScriptState *)&field_script_state).next_id, block);
    }

    if (flag_bits & 2) {
        block = (ScriptCmdPostParamBlockBlock *)HOST(state->block_30);
        if (state->field_08 == 0) {
            state->field_08 = field_message_post(state->field_20, state->field_24,
                                          state->field_28, state->field_2C);
            state->count_10++;
        } else if (block->field_00 == 2) {
            return 0;
        }
    }

    if (flag_bits & 8) {
        return 1;
    }
    return 1;
}

/* --- 0x801F8158: script command MV3 (actor route) --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout
 * (field_script_runtime_init allocates 0x180 of them in 0x4E00 bytes), so its cursor at +0x1C and
 * the posted object it keeps at +0x30 are guest addresses (guest.h), as in
 * script_command_parse's override; the decomp casts the u32 cursor to a pointer, which
 * truncates a host address, and declares +0x20..+0x30 pointers, which move every
 * later field on a 64-bit host. The post words at +0x20..+0x2C are u32 (type,
 * identifier, tagged id and the object's guest address) and go back to field_message_post
 * as its definition declares them; +0x08 keeps its 0/1 answer. The object is a heap
 * block and keeps its entries and path as host pointers.
 * The actor (a 0x270-byte payload) keeps its retail layout (Decision 0009), so its
 * script state slot (+0x1D8) and the state's target (+0x08) hold guest addresses,
 * read through HOST(); the task field_index_spawned_object returns keeps its actor in slot 0, at
 * host +0x28 (task.h), where the declaration puts it.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * On parse (flag 1) it allocates the 0x44-byte object, reads a sentinel-aware
 * identifier, a count and count 0x30-byte entries (seven floats, sentinel-aware ints
 * at +0x20 and +0x28) and stores the cursor. It resolves the actor (identifier 0xFFFF
 * uses player_actor, otherwise field_index_spawned_object's record, returning 0 when there is none);
 * when the actor has a node, it projects the entries onto the target with their
 * heights saved, builds the path through spline_path_build (a null path returns 0) and
 * restores the heights and target position. With flag 4 an existing field_record_find_first(6,
 * id) entry frees the object and returns 0; otherwise it posts the object through
 * script_command_post_object (type 6, tag 0x26). On update (flag 2) it retries the post while +0x08
 * is 0 (warning on the fifth retry), or releases the path and entries and returns 0
 * once the object reaches state 2. Destruct (flag 8) releases them and returns 1.
 */

/*
 * script_cmd_mv3_route: script command "MV3": posts a seven-float route for an actor to follow.
 *
 * Game: moves a field actor along a scripted path in an event.
 * In: flags (1 parse, 2 update, 4 refuse a repeat, 8 destruct); state, the 0x34-byte script
 *   task record (cursor +0x1C and object +0x30 as guest addresses).
 * Out: 1 while running or destructed, 0 when finished or refused.
 * Side effects: allocates the 0x44-byte object and its 0x30-byte entries; projects them onto
 *   the target and builds the path (spline_path_build); posts it (script_command_post_object, type 6, tag 0x26);
 *   releases the path and entries when done.
 * Confirmed: read from code; named in the development notes as an
 *   override the layout transform could not retire (it retypes its post words; PR #60).
 */
s32 script_cmd_mv3_route(u32 flags, ScriptCmdMv3RouteState *state) {
    u32 offset;
    u16 flag_bits;
    ScriptCmdMv3RouteObject *object;
    u8 *entries;
    u32 i;
    u8 *cursor;
    s32 value;
    ScriptCmdMv3RouteRecord *lookup;
    GuestPtr *node;
    void *path;
    FieldActor *actor;
    s32 k;
    f32 *heights;
    FieldActor *target;
    f32 saved_x;
    f32 saved_y;
    f32 saved_z;

    flag_bits = (u16)flags;

    if (flags & 1) {
        cursor = (u8 *)HOST(state->cursor);
        cursor += 4;
        object = arena_allocate_counted_list0(1, 0x44);
        if (object == 0) {
            debug_print_compiled_out("scptMV3: malloc failed");
        }
        state->object = GUEST(object);

        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7fffffff;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        object->identifier = value;
        {
            u32 *word = (u32 *)cursor;

            cursor += 4;
            object->count = *word;
        }
        object->path_24 = 0;
        entries = arena_allocate_counted_list0(1, object->count * 0x30);
        if (entries == 0) {
            debug_print_compiled_out("scptMV3 Node: malloc failed");
        }
        object->entries = entries;

        for (i = 0, offset = 0; i < object->count; offset += 0x30, i++) {
            *(f32 *)(object->entries + offset) = script_eval_expression(&cursor);
            *(f32 *)(object->entries + offset + 0x4) = script_eval_expression(&cursor);
            *(f32 *)(object->entries + offset + 0x8) = script_eval_expression(&cursor);
            *(f32 *)(object->entries + offset + 0xC) = script_eval_expression(&cursor);
            *(f32 *)(object->entries + offset + 0x10) = script_eval_expression(&cursor);
            *(f32 *)(object->entries + offset + 0x14) = script_eval_expression(&cursor);
            *(f32 *)(object->entries + offset + 0x18) = script_eval_expression(&cursor);

            if (3.4028235e38f == *(f32 *)cursor) {
                cursor += 4;
                value = 0x7fffffff;
            } else {
                value = ppc_fctiwz(script_eval_expression(&cursor));
            }
            *(s32 *)(object->entries + offset + 0x20) = value;

            if (3.4028235e38f == *(f32 *)cursor) {
                cursor += 4;
                value = 0x7fffffff;
            } else {
                value = ppc_fctiwz(script_eval_expression(&cursor));
            }
            *(s32 *)(object->entries + offset + 0x28) = value;
        }
        state->cursor = GUEST(cursor);

        if (object->identifier == 0xFFFF) {
            actor = player_actor;
        } else {
            lookup = field_index_spawned_object(object->identifier);
            if (lookup == 0) {
                return 0;
            }
            actor = lookup->actor_24;
        }
        node = (GuestPtr *)HOST(actor->node_1D8);
        if (node != 0) {
            target = (FieldActor *)HOST(node[2]);
            if (target == 0) {
                target = (FieldActor *)actor;
            }
            saved_x = target->position.x;
            saved_y = target->position.y;
            saved_z = target->position.z;
            heights = arena_allocate_counted_list0(1, object->count * 4);
            for (k = 0; k < object->count; k++) {
                heights[k] = *(f32 *)(object->entries + k * 0x30 + 0x4);
            }
            script_path_snap_ground(object->count, object->entries, target);
            path = spline_path_build(object->count, object->entries, &target->position.x);
            object->path_24 = path;
            if (path == 0) {
                return 0;
            }
            for (i = 0; i < object->count; i++) {
                *(f32 *)(object->entries + i * 0x30 + 0x4) = heights[i];
            }
            if (heights != 0) {
                arena_free_list0(heights);
            }
            target->position.x = saved_x;
            target->position.y = saved_y;
            target->position.z = saved_z;
        }

        if (flag_bits & 4) {
            if (field_record_find_first(6, object->identifier) != 0) {
                arena_free_list0(entries);
                arena_free_list0(object);
                return 0;
            }
        }

        object->state = 0;
        script_command_post_object(state, 6, object->identifier, 0x26, field_script_state.next_id, object);
    }

    if (flag_bits & 2) {
        ScriptCmdMv3RouteObject *current = (ScriptCmdMv3RouteObject *)HOST(state->object);

        if (state->handle == 0) {
            state->handle = field_message_post(state->handle_arg0, state->handle_arg1,
                                        state->handle_arg2, state->handle_arg3);
            state->retry_count++;
            if (state->retry_count == 5) {
                debug_print_compiled_out("scptMV3: message post time out");
            }
        } else if (current->state == 2) {
            spline_path_free(current->path_24);
            if (current->entries != 0) {
                arena_free_list0(current->entries);
                current->entries = 0;
            }
            return 0;
        }
    }

    if (flag_bits & 8) {
        ScriptCmdMv3RouteObject *current = (ScriptCmdMv3RouteObject *)HOST(state->object);

        if (current->path_24 != 0) {
            spline_path_free(current->path_24);
        }
        if (current->entries != 0) {
            arena_free_list0(current->entries);
            current->entries = 0;
        }
        return 1;
    }

    return 1;
}

/* --- 0x801F8608: script command: post a tag-0x25 parameter object --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout (field_script_runtime_init
 * allocates 0x180 of them in 0x4E00 bytes), so its cursor at +0x1C and the posted
 * object it keeps at +0x30 are guest addresses (guest.h), as in script_command_parse's
 * override; the decomp declares +0x1C..+0x30 pointers, which move every later field
 * on a 64-bit host. The post words at +0x20..+0x2C are u32 (type, identifier, tagged
 * id and the object's guest address) and go back to field_message_post as its definition
 * declares them; +0x08 keeps its 0/1 answer.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it allocates the 0x44-byte object, reads three sentinel-aware
 * integers (+0x18, +0x1C, +0x20), two floats (+0x24, +0x28; a FLT_MAX +0x28 becomes
 * lbl_8034C1B0) and two sentinel-aware integers packed as low and high halves of
 * +0x2C (a sentinel low half becomes 0), posts the object through script_command_post_object
 * (type 6, tag 0x25) and stores the cursor. On update (flag 2) it retries the post
 * while +0x08 is 0 (warning on the fifth retry), or returns 0 once the object
 * reaches state 2. Otherwise it returns 1.
 */

s32 script_cmd_post_tag25(u32 flags, ScriptCmdMv3RouteState *state)
{
    u16 flag_bits;
    u8 *cursor;
    ScriptCmdPostTag25Object *object;
    s32 value;
    u16 high;

    flag_bits = (u16)flags;

    if (flags & 1) {
        cursor = (u8 *)HOST(state->cursor);
        object = arena_allocate_counted_list0(1, 0x44);
        if (object == 0) {
            debug_print_compiled_out(script_cmd_post_tag25_message1);
        }
        state->object = GUEST(object);
        cursor += 4;

        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7fffffff;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        object->field_18 = (u16)value;

        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7fffffff;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        object->field_1C = value;

        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7fffffff;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        object->field_20 = value;

        object->field_24 = script_eval_expression(&cursor);
        object->field_28 = script_eval_expression(&cursor);

        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7fffffff;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        object->field_2C = value;

        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7fffffff;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        high = (u16)value;

        if (3.4028235e38f == object->field_28) {
            object->field_28 = 0.0f;
        }
        if (object->field_2C == 0x7fffffff) {
            object->field_2C = 0;
        }
        object->field_2C = (u16)object->field_2C;
        object->field_2C |= (u32)high << 16;

        object->state = 0;
        script_command_post_object(state, 6, object->field_18, 0x25,
                    field_script_state.next_id, object);
        state->cursor = GUEST(cursor);
    }

    if (flag_bits & 2) {
        object = (ScriptCmdPostTag25Object *)HOST(state->object);
        if (state->handle == 0) {
            state->handle = field_message_post(state->handle_arg0, state->handle_arg1,
                                        state->handle_arg2, state->handle_arg3);
            state->retry_count++;
            if (state->retry_count == 5) {
                debug_print_compiled_out(script_cmd_post_tag25_message2);
            }
        } else if (object->state == 2) {
            return 0;
        }
    }

    if (flag_bits & 8) {
        return 1;
    }
    return 1;
}

/* --- 0x801F88D4: script command: load route nodes and build a path --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout (field_script_runtime_init allocates
 * 0x180 of them in 0x4E00 bytes), so its cursor at +0x1C and the command object at
 * +0x30 are guest addresses (guest.h), as in script_command_parse's override; the decomp casts
 * the u32 cursor to a pointer, which truncates a host address.
 * The post words at +0x20..+0x2C (type, identifier, tagged id, and the object as a
 * guest address, written by script_command_post_object) are u32 and go back to field_message_post
 * unchanged; the queue result at +0x08 stays an s32. The decomp's pointer-width
 * members would move every later field on a 64-bit host.
 * The command object is the handler's own heap block and keeps the decomp's host
 * layout (node entries and path pointers at +0x20 and +0x28, inside its 0x44 bytes).
 * The actor (a 0x270-byte payload) keeps its retail layout (Decision 0009), so its
 * script state slot (+0x1D8) and the state's target (+0x08) hold guest addresses,
 * read through HOST(); the task field_index_spawned_object returns keeps its actor in slot 0, at
 * host +0x28 (task.h), where the declaration puts it.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * On parse (flag 1) it allocates the 0x44-byte command object, reads the optional
 * identifier (sentinel lbl_8034C1A0 means 0x7FFFFFFF) and the node count, allocates
 * count x 0x30 node entries and reads six floats per node, 0x7FFFFFFF at +0x28 and a
 * seventh float at +0x18. It resolves the actor (player_actor for 0xFFFF, else
 * field_index_spawned_object(id)->+0x24; a null lookup returns 0) and, when the actor has a +0x1D8
 * node, builds the path through script_path_snap_ground and spline_path_build with the node heights and
 * the target position saved and restored (a null path returns 0). With flag 4 a
 * duplicate identifier (field_record_find_first) frees the blocks and returns 0; otherwise it
 * posts the object (script_command_post_object, type 6, tag 0x21). Flag 2 re-posts until the queue
 * takes it (a diagnostic on the fifth try) and, once the object reaches state 2,
 * releases the path and entries and returns 0. Flag 8 releases them and returns 1.
 */

s32 script_cmd_load_route_path(u32 flags, ScriptCmdMv3RouteState *state) {
    u32 offset;
    u16 flag_bits;
    ScriptCmdMv3RouteObject *object;
    u8 *entries;
    char *messages;
    u8 *cursor;
    s32 value;
    ScriptCmdMv3RouteRecord *lookup;
    GuestPtr *node;
    void *path;
    FieldActor *actor;
    FieldActor *target;
    u32 i;
    f32 saved_x;
    f32 saved_y;
    f32 saved_z;

    flag_bits = (u16)flags;
    messages = script_transition_messages;

    if (flags & 1) {
        cursor = (u8 *)HOST(state->cursor);
        cursor += 4;
        object = arena_allocate_counted_list0(1, 0x44);
        if (object == 0) {
            debug_print_compiled_out(messages + 0x90);
        }
        state->object = GUEST(object);

        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7fffffff;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        object->identifier = value;
        {
            u32 *word = (u32 *)cursor;

            cursor += 4;
            object->count = *word;
        }
        object->path_24 = 0;
        entries = arena_allocate_counted_list0(1, object->count * 0x30);
        if (entries == 0) {
            debug_print_compiled_out(messages + 0xA8);
        }
        object->entries = entries;

        for (i = 0, offset = 0; i < object->count; offset += 0x30, i++) {
            *(f32 *)(object->entries + offset) = script_eval_expression(&cursor);
            *(f32 *)(object->entries + offset + 0x4) = script_eval_expression(&cursor);
            *(f32 *)(object->entries + offset + 0x8) = script_eval_expression(&cursor);
            *(f32 *)(object->entries + offset + 0xC) = script_eval_expression(&cursor);
            *(f32 *)(object->entries + offset + 0x10) = script_eval_expression(&cursor);
            *(f32 *)(object->entries + offset + 0x14) = script_eval_expression(&cursor);
            *(s32 *)(object->entries + offset + 0x28) = 0x7fffffff;
            *(f32 *)(object->entries + offset + 0x18) = script_eval_expression(&cursor);
        }
        state->cursor = GUEST(cursor);

        if (object->identifier == 0xFFFF) {
            actor = player_actor;
        } else {
            lookup = field_index_spawned_object(object->identifier);
            if (lookup == 0) {
                return 0;
            }
            actor = lookup->actor_24;
        }
        node = (GuestPtr *)HOST(actor->node_1D8);
        if (node != 0) {
            target = (FieldActor *)HOST(node[2]);
            if (target == 0) {
                target = (FieldActor *)actor;
            }
            saved_x = target->position.x;
            saved_y = target->position.y;
            saved_z = target->position.z;
            {
                /* Scratch copy of each node's +0x4 height while the path is built. */
                f32 *heights;
                s32 k;

                heights = arena_allocate_counted_list0(1, object->count * 4);
                for (k = 0; k < object->count; k++) {
                    heights[k] = *(f32 *)(object->entries + k * 0x30 + 0x4);
                }
                script_path_snap_ground(object->count, object->entries, target);
                path = spline_path_build(object->count, object->entries, &target->position.x);
                object->path_24 = path;
                if (path == 0) {
                    return 0;
                }
                for (i = 0; i < object->count; i++) {
                    *(f32 *)(object->entries + i * 0x30 + 0x4) = heights[i];
                }
                if (heights != 0) {
                    arena_free_list0(heights);
                }
            }
            target->position.x = saved_x;
            target->position.y = saved_y;
            target->position.z = saved_z;
        }

        if (flag_bits & 4) {
            if (field_record_find_first(6, object->identifier) != 0) {
                arena_free_list0(entries);
                arena_free_list0(object);
                return 0;
            }
        }

        object->state = 0;
        script_command_post_object(state, 6, object->identifier, 0x21, field_script_state.next_id, object);
    }

    if (flag_bits & 2) {
        ScriptCmdMv3RouteObject *current = (ScriptCmdMv3RouteObject *)HOST(state->object);

        if (state->handle == 0) {
            state->handle = field_message_post(state->handle_arg0, state->handle_arg1,
                                        state->handle_arg2, state->handle_arg3);
            state->retry_count++;
            if (state->retry_count == 5) {
                debug_print_compiled_out(messages + 0xC4);
            }
        } else if (current->state == 2) {
            spline_path_free(current->path_24);
            if (current->entries != 0) {
                arena_free_list0(current->entries);
                current->entries = 0;
            }
            return 0;
        }
    }

    if (flag_bits & 8) {
        ScriptCmdMv3RouteObject *current = (ScriptCmdMv3RouteObject *)HOST(state->object);

        if (current->path_24 != 0) {
            spline_path_free(current->path_24);
        }
        if (current->entries != 0) {
            arena_free_list0(current->entries);
            current->entries = 0;
        }
        return 1;
    }

    return 1;
}

/* --- 0x801F8D0C: script command: post a type-6 object with tag 0x20 --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout (field_script_runtime_init allocates
 * 0x180 of them in 0x4E00 bytes), so its cursor at +0x1C and the command object at
 * +0x30 are guest addresses (guest.h), as in script_command_parse's override.
 * The post words at +0x20..+0x2C (type, identifier, tagged id, and the object as a
 * guest address, written by script_command_post_object) are u32 and go back to field_message_post
 * unchanged; the queue result at +0x08 stays an s32. The decomp's pointer-width
 * members would move every later field on a 64-bit host.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it allocates the 0x44-byte command object and reads an
 * identifier, two sentinel-aware integers, two floats and a final sentinel-aware
 * integer (sentinel lbl_8034C1A0 means 0x7FFFFFFF). A sentinel second float becomes
 * lbl_8034C1B0 and a missing final integer 0. It posts the object (script_command_post_object, type
 * 6, tag 0x20) and commits the cursor. Flag 2 re-posts until the queue takes it (a
 * diagnostic on the fifth try) and returns 0 once the object reaches state 2. It
 * returns 1 otherwise.
 */

s32 script_cmd_post_type6_tag20(u32 flags, ParserState *state)
{
    u16 masked_flags;
    u8 *cursor;
    CommandObject *object;
    s32 value;
    f32 second_float;

    masked_flags = (u16)flags;
    if (flags & 1) {
        cursor = (u8 *)HOST(state->cursor);
        object = arena_allocate_counted_list0(1, 0x44);
        if (object == 0) {
            debug_print_compiled_out(script_cmd_post_type6_tag20_message1);
        }
        state->object = GUEST(object);
        cursor += 4;

        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        object->identifier = (u16)value;

        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        object->first_value = value;

        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        object->second_value = value;

        object->first_float = script_eval_expression(&cursor);
        object->second_float = script_eval_expression(&cursor);

        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        object->third_value = value;

        second_float = object->second_float;
        if (3.4028235e38f == second_float) {
            object->second_float = 0.0f;
        }
        if (object->third_value == 0x7FFFFFFF) {
            object->third_value = 0;
        }
        object->state = 0;
        script_command_post_object(state, 6, object->identifier, 0x20,
                    (*(FieldScriptState *)&field_script_state).next_id, object);
        state->cursor = GUEST(cursor);
    }

    if (masked_flags & 2) {
        object = (CommandObject *)HOST(state->object);
        if (state->handle == 0) {
            state->handle = field_message_post(state->handle_arg0, state->handle_arg1,
                                        state->handle_arg2, state->handle_arg3);
            state->retry_count++;
            if (state->retry_count == 5) {
                debug_print_compiled_out(script_cmd_post_type6_tag20_message2);
            }
        } else if (object->state == 2) {
            return 0;
        }
    }

    if (masked_flags & 8) {
        return 1;
    }
    return 1;
}

/* --- 0x801F8F7C: script command: post a type-6 object with tag 0x1A --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout (field_script_runtime_init allocates
 * 0x180 of them in 0x4E00 bytes), so its cursor at +0x1C and the command block at
 * +0x30 are guest addresses (guest.h), as in script_command_parse's override.
 * The post words at +0x20..+0x2C (type, identifier, tagged id, and the object as a
 * guest address, written by script_command_post_object) are u32 and go back to field_message_post
 * unchanged; the queue result at +0x08 stays an s32. The decomp's pointer-width
 * members would move every later field on a 64-bit host.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it allocates the 0x44-byte command block, reads two
 * sentinel-aware identifiers into +0x18 and +0x1A (sentinel lbl_8034C1A0 means
 * 0x7FFFFFFF), commits the cursor and posts the block (script_command_post_object, type 6, tag
 * 0x1A). Flag 2 re-posts until the queue takes it (a diagnostic on the fifth try) and
 * returns 0 once the block reaches state 2. It returns 1 otherwise.
 */

s32 script_cmd_post_type6_tag1a(u32 flags, ScriptCmdPostParamBlockState *state)
{
    u16 flag_bits;
    u8 *cursor;
    ScriptCmdPostType6Tag1aBlock *block;
    s32 value;

    flag_bits = (u16)flags;
    if (flags & 1) {
        cursor = (u8 *)HOST(state->cursor_1C) + 4;
        block = arena_allocate_counted_list0(1, 0x44);
        if (block == 0) {
            debug_print_compiled_out(script_cmd_post_type6_tag1a_message1);
        }
        state->block_30 = GUEST(block);

        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7fffffff;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        block->field_18 = (u16)value;

        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7fffffff;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        block->field_1A = (u16)value;
        state->cursor_1C = GUEST(cursor);
        block->field_00 = 0;
        script_command_post_object(state, 6, block->field_1A, 0x1A,
                    (*(FieldScriptState *)&field_script_state).next_id, block);
    }

    if (flag_bits & 2) {
        block = (ScriptCmdPostType6Tag1aBlock *)HOST(state->block_30);
        if (state->field_08 == 0) {
            state->field_08 = field_message_post(state->field_20, state->field_24,
                                          state->field_28, state->field_2C);
            state->count_10++;
            if (state->count_10 == 5) {
                debug_print_compiled_out(script_cmd_post_type6_tag1a_message2);
            }
        } else if (block->field_00 == 2) {
            return 0;
        }
    }

    if (flag_bits & 8) {
        return 1;
    }
    return 1;
}

/* --- 0x801F9120: script command: post a type-6 object with tag 0x19 --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout (field_script_runtime_init allocates
 * 0x180 of them in 0x4E00 bytes), so its cursor at +0x1C and the command object at
 * +0x30 are guest addresses (guest.h), as in script_command_parse's override.
 * The post words at +0x20..+0x2C (type, identifier, tagged id, and the object as a
 * guest address, written by script_command_post_object) are u32 and go back to field_message_post
 * unchanged; the queue result at +0x08 stays an s32. The decomp's pointer-width
 * members would move every later field on a 64-bit host.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it allocates the 0x44-byte command object, reads three
 * sentinel-aware integers into +0x18, +0x1C and +0x1A (sentinel lbl_8034C1A0 means
 * 0x7FFFFFFF) and six floats into +0x20..+0x34, commits the cursor and posts the
 * object (script_command_post_object, type 6, tag 0x19). Flag 2 re-posts until the queue takes it (a
 * diagnostic on the fifth try) and returns 0 once the object reaches state 2. It
 * returns 1 otherwise.
 */

s32 script_cmd_post_type6_tag19(u32 flags, ScriptCmdMv3RouteState *state)
{
    u16 flag_bits;
    u8 *cursor;
    ScriptCmdPostType6Tag19Object *object;
    s32 value;

    flag_bits = (u16)flags;

    if (flags & 1) {
        cursor = (u8 *)HOST(state->cursor) + 4;
        object = arena_allocate_counted_list0(1, 0x44);
        if (object == 0) {
            debug_print_compiled_out(script_cmd_post_type6_tag19_message1);
        }
        state->object = GUEST(object);

        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7fffffff;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        object->field_18 = (u16)value;

        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7fffffff;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        object->field_1C = value;

        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7fffffff;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        object->field_1A = (u16)value;

        object->field_20 = script_eval_expression(&cursor);
        object->field_24 = script_eval_expression(&cursor);
        object->field_28 = script_eval_expression(&cursor);
        object->field_2C = script_eval_expression(&cursor);
        object->field_30 = script_eval_expression(&cursor);
        object->field_34 = script_eval_expression(&cursor);
        state->cursor = GUEST(cursor);

        object->state = 0;
        script_command_post_object(state, 6, object->field_1A, 0x19,
                    field_script_state.next_id, object);
    }

    if (flag_bits & 2) {
        object = (ScriptCmdPostType6Tag19Object *)HOST(state->object);
        if (state->handle == 0) {
            state->handle = field_message_post(state->handle_arg0, state->handle_arg1,
                                        state->handle_arg2, state->handle_arg3);
            state->retry_count++;
            if (state->retry_count == 5) {
                debug_print_compiled_out(script_cmd_post_type6_tag19_message2);
            }
        } else if (object->state == 2) {
            return 0;
        }
    }

    if (flag_bits & 8) {
        return 1;
    }
    return 1;
}

/* --- 0x801F934C: script command: fade the transition to a value --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout (field_script_runtime_init allocates
 * 0x180 of them in 0x4E00 bytes), so its cursor at +0x1C is a guest address (guest.h),
 * as in script_command_parse's override; the decomp declares it u8 *, which moves it to +0x20
 * on a 64-bit host.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it reads one sentinel-aware value (sentinel lbl_8034C1A0 means
 * 0x7FFFFFFF, otherwise script_eval_expression evaluates an expression) and commits the cursor.
 * It calls fade_wave_secondary_start when the fade state script_fade_wave is active, else fade_wave_primary_start,
 * with the stored start, lbl_8034C1B0 and the stored count, then publishes the value
 * through effect_intensity_start(2, value). It returns 1 for flag 8, otherwise 0.
 */

s32 script_cmd_transition_fade(u32 flags, ScriptCmdTransitionFadeParserState *state) {
    u8 *cursor;
    s32 value;
    u16 masked_flags = flags;

    if (flags & 1) {
        cursor = (u8 *)HOST(state->cursor_1C) + 4;
        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7fffffff;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        state->cursor_1C = GUEST(cursor);
        if (script_fade_wave.active) {
            fade_wave_secondary_start(value, script_fade_wave.count, script_fade_wave.start, 0.0f);
        } else {
            fade_wave_primary_start(value, script_fade_wave.count, script_fade_wave.start, 0.0f);
        }
        effect_intensity_start(2, (f32)value);
    }

    if (masked_flags & 8) {
        return 1;
    }
    return 0;
}

/* --- 0x801F9454: script command: start a three-value transition --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout (field_script_runtime_init
 * allocates 0x180 of them in 0x4E00 bytes), so its cursor at +0x1C is a guest address
 * (guest.h), as in script_command_parse's override; the decomp declares it u8 *, which moves it
 * to +0x20 on a 64-bit host.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it reads a sentinel-aware first integer, a float and a
 * sentinel-aware third integer (sentinel lbl_8034C1A0 means 0x7FFFFFFF, otherwise
 * script_eval_expression evaluates an expression), stores the float and the third value in
 * script_fade_wave and commits the cursor. A nonzero first value selects fade_wave_secondary_start and
 * mode 1, zero selects fade_wave_primary_start and mode 0; it then publishes the stored float
 * through effect_intensity_start(1, value). It returns 1 for flag 8, otherwise 0.
 */

s16 script_cmd_transition_three_value(u32 flags, ScriptCmdTransitionFadeParserState *state) {
    u8 *cursor;
    s32 first;
    s32 third;
    f32 value;
    u16 masked_flags = flags;

    if (flags & 1) {
        cursor = (u8 *)HOST(state->cursor_1C) + 4;
        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            first = 0x7FFFFFFF;
        } else {
            first = ppc_fctiwz(script_eval_expression(&cursor));
        }

        value = script_eval_expression(&cursor);
        (*(ScriptFadeWave *)&script_fade_wave).start = value;

        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            third = 0x7FFFFFFF;
        } else {
            third = ppc_fctiwz(script_eval_expression(&cursor));
        }

        (*(ScriptFadeWave *)&script_fade_wave).count = third;
        state->cursor_1C = GUEST(cursor);
        if (first != 0) {
            fade_wave_secondary_start(1, third, 0.0f, value);
            (*(ScriptFadeWave *)&script_fade_wave).active = 1;
        } else {
            fade_wave_primary_start(1, third, 0.0f, value);
            (*(ScriptFadeWave *)&script_fade_wave).active = 0;
        }
        effect_intensity_start(1, (*(ScriptFadeWave *)&script_fade_wave).start);
    }

    if (masked_flags & 8) {
        return 1;
    }
    return 0;
}

/* --- 0x801F95C0: script command: shut down sound streams --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout (field_script_runtime_init allocates 0x180 of
 * them in 0x4E00 bytes), so its cursor at +0x1C is a guest address (guest.h), as in
 * script_command_parse's override; the decomp declares it u8 *, which moves it to +0x20 on a
 * 64-bit host.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it steps the cursor past the opcode word and calls audio_manager_stream_shutdown,
 * the audio manager's stream shutdown, which takes no arguments (the cursor it is
 * passed is ignored). It returns 1 for flag 8, otherwise 0.
 */

int script_cmd_streams_shutdown(u32 flags, ScriptCmdTransitionFadeParserState *state)
{
    u8 *cursor;
    u16 value = flags;
    if (value & 1) {
        cursor = (u8 *)HOST(state->cursor_1C);
        state->cursor_1C = GUEST(cursor + 4);
        audio_manager_stream_shutdown(cursor);
    }
    if (value & 8) return 1;
    return 0;
}

/* --- 0x801F9614: script command: release the playback slots --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout (field_script_runtime_init allocates
 * 0x180 of them in 0x4E00 bytes), so its cursor at +0x1C is a guest address (guest.h),
 * as in script_command_parse's override; the decomp declares it u8 *, which moves it to +0x20
 * on a 64-bit host.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it steps the cursor past the opcode word and calls sound_slots_stop,
 * which releases every non-active handle in the six playback slots and takes no
 * arguments (the cursor it is passed is ignored). It returns 1 for flag 8, otherwise
 * 0.
 */

int script_cmd_release_playback(u32 flags, ScriptCmdTransitionFadeParserState *state)
{
    u8 *cursor;
    u16 value = flags;
    if (value & 1) {
        cursor = (u8 *)HOST(state->cursor_1C);
        state->cursor_1C = GUEST(cursor + 4);
        sound_slots_stop(cursor);
    }
    if (value & 8) return 1;
    return 0;
}

/* --- 0x801F9668: script command 0x66: stop a sound request by id --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout (field_script_runtime_init
 * allocates 0x180 of them in 0x4E00 bytes), so its cursor at +0x1C is a guest address
 * (guest.h), as in script_command_parse's override; the decomp casts the u32 to a pointer,
 * which truncates a host address.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it reads one sentinel-aware integer (sentinel lbl_8034C1A0 means
 * 0x7FFFFFFF, otherwise script_eval_expression evaluates an expression), commits the cursor and
 * calls sound_request_stop_by_id(value), a routine of the sound/stream module. It returns 1 for
 * flag 8, otherwise 0.
 */

/*
 * Script command handler (descriptor script_opcode_table[0x66], flags 1): message 1 = parse
 * (script_command_parse), 2 = per-tick update (field_script_runtime_tick), 8 = destruct gate.
 * Decodes one integer and passes it to the sound/stream routine sound_request_stop_by_id.
 */
/*
 * script_cmd_stop_sound_request: script command 0x66: stop a sound request by id.
 *
 * Game: reads one integer and calls sound_request_stop_by_id.
 * In: the command flags (1 parse, 2 run, 4 reject a duplicate, 8 finish), the script state (cursor
 *   at +0x1C).
 * Out: 1 when finished or still running, by the flags.
 * Side effects: advances the cursor.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s32 script_cmd_stop_sound_request(u32 flags, ScriptCmdTransitionFadeParserState* state) {
    u16 masked_flags = flags;
    u8* cursor;
    s32 value;

    if (flags & 1) {
        cursor = (u8*)HOST(state->cursor_1C) + 4;
        if (3.4028235e38f == *(f32*)cursor) {
            cursor += 4;
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        state->cursor_1C = GUEST(cursor);
        sound_request_stop_by_id(value);
    }

    if (masked_flags & 8) {
        return 1;
    }
    return 0;
}

/* --- 0x801F9708: script command: start a sound effect --- */

/*
 * Departure from the decomp: the
 * effect handle at field_script_state+0x157C is the 32-bit id + 0x100 that
 * sound_effect_play returns in a pointer-width value, so the slot is a u32 instead of a
 * pointer, which would also overwrite the word at +0x1580 on a 64-bit host
 * (field_script_state keeps its retail layout, config/data_layouts.json). The task
 * record's cursor at +0x1C is a guest address (guest.h): the records keep their
 * retail 0x34-byte layout (field_script_runtime_init allocates 0x180 of them in 0x4E00 bytes).
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) decodes three sentinel-aware operands (priority, effect index,
 * variant), commits the cursor and starts the effect through sound_effect_play_wrapper, keeping a
 * non-null handle at +0x157C. Returns 1 for the destruct message (flag 8).
 */

/*
 * Script command handler (descriptor script_opcode_table[0x42], flags 0): message 1 = parse
 * (script_command_parse), 2 = per-tick update (field_script_runtime_tick), 8 = destruct gate.
 * Starts a sound effect (sound_effect_play_wrapper -> sound_effect_play) from three operands and
 * keeps a non-null handle at field_script_state + 0x157C.
 */
s16 script_cmd_sound_effect(u32 flags, ScriptCmdTransitionFadeParserState *state) {
    u8 *cursor;
    s32 first;
    s8 second;
    s8 third;
    s32 value;
    void *result;
    u16 masked_flags = flags;

    if (flags & 1) {
        cursor = (u8 *)HOST(state->cursor_1C) + 4;
        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        first = value;

        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        second = (s8)value;

        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        third = (s8)value;

        state->cursor_1C = GUEST(cursor);
        if ((result = sound_effect_play_wrapper(first, second, third)) != 0) { /* priority, index, variant */
            (*(FieldScriptState *)&field_script_state).wait_handle = (u32)(__UINTPTR_TYPE__)result;
        }
    }

    if (masked_flags & 8) {
        return 1;
    }
    return 0;
}

/* --- 0x801F984C: script command: stop a sound request whose id is 3 or more --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout (field_script_runtime_init
 * allocates 0x180 of them in 0x4E00 bytes), so its cursor at +0x1C is a guest address
 * (guest.h), as in script_command_parse's override; the decomp casts the u32 to a pointer,
 * which truncates a host address.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it reads one sentinel-aware integer (sentinel lbl_8034C1A0 means
 * 0x7FFFFFFF, otherwise script_eval_expression evaluates an expression), commits the cursor and
 * calls sound_request_stop_by_id(value) when the value is at least 3 as an unsigned compare. It
 * returns 1 for flag 8, otherwise 0.
 */

/*
 * script_cmd_stop_sound_request_from3: script command: stop a sound request whose id is 3 or more.
 *
 * Game: reads one integer and calls sound_request_stop_by_id when it is at least 3.
 * In: the command flags (1 parse, 2 run, 4 reject a duplicate, 8 finish), the script state (cursor
 *   at +0x1C).
 * Out: 1 when finished or still running, by the flags.
 * Side effects: advances the cursor.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s16 script_cmd_stop_sound_request_from3(u32 flags, ScriptCmdTransitionFadeParserState* state)
{
    u16 masked_flags = flags;
    u8* cursor;
    s32 value;

    if (flags & 1) {
        cursor = (u8*)HOST(state->cursor_1C) + 4;
        if (3.4028235e38f == *(f32*)cursor) {
            cursor += 4;
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        state->cursor_1C = GUEST(cursor);
        if ((u32)value >= 3) {
            sound_request_stop_by_id((u32)value);
        }
    }

    if (masked_flags & 8) {
        return 1;
    }
    return 0;
}

/* --- 0x801F98E8: script command 0xCB: remove the linked entry owned by a script value --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout
 * (field_script_runtime_init allocates 0x180 of them in 0x4E00 bytes), so its cursor at +0x1C is a
 * guest address (guest.h), as in script_command_parse's override; the decomp casts the u32 to a
 * pointer, which truncates a host address.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it reads one sentinel-aware integer (sentinel lbl_8034C1A0 means
 * 0x7FFFFFFF, otherwise script_eval_expression evaluates an expression), commits the cursor and
 * calls sfx_task_stop_sequence(value), which removes the first entry of the sound_emitter_list list
 * whose owner equals it. It returns 1 for flag 8, otherwise 0.
 */

/*
 * Script command handler (descriptor script_opcode_table[0xCB], flags 0): message 1 = parse
 * (script_command_parse), 2 = per-tick update (field_script_runtime_tick), 8 = destruct gate.
 * Passes one decoded integer to sfx_task_stop_sequence, which removes the first linked
 * entry whose owner equals it.
 */
s32 script_cmd_remove_linked_entry(u32 flags, ScriptCmdTransitionFadeParserState* state) {
    u16 masked_flags = flags;
    u8* cursor;
    s32 value;

    if (flags & 1) {
        cursor = (u8*)HOST(state->cursor_1C) + 4;
        if (3.4028235e38f == *(f32*)cursor) {
            cursor += 4;
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        state->cursor_1C = GUEST(cursor);
        sfx_task_stop_sequence(value);
    }

    if (masked_flags & 8) {
        return 1;
    }
    return 0;
}

/* --- 0x801F9988: script command: start a positional sound --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout (field_script_runtime_init
 * allocates 0x180 of them in 0x4E00 bytes), so its cursor at +0x1C is a guest address
 * (guest.h), as in script_command_parse's override; the decomp casts the u32 to a pointer,
 * which truncates a host address.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it reads a sentinel-aware identifier, three floats, a
 * sentinel-aware byte, a fourth float and four more sentinel-aware integers (sentinel
 * lbl_8034C1A0 means 0x7FFFFFFF, otherwise script_eval_expression evaluates an expression). The
 * last becomes 0 when missing, else one more than its value, as a byte. It commits the
 * cursor and calls positional_sfx_start with the retail argument order. It returns 1 for flag
 * 8, otherwise 0.
 */

/*
 * script_cmd_positional_sfx: script command: start a positional sound.
 *
 * Game: reads ids, four floats and an optional index and calls positional_sfx_start.
 * In: the command flags (1 parse, 2 run, 4 reject a duplicate, 8 finish), the script state (cursor
 *   at +0x1C).
 * Out: 1 when finished or still running, by the flags.
 * Side effects: advances the cursor.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s32 script_cmd_positional_sfx(u32 flags, ScriptCmdTransitionFadeParserState *state) {
    u8 *cursor;
    u16 masked_flags = flags;
    u16 first;
    s32 fifth;
    s8 third;
    s8 fourth;
    s8 second;
    s32 value;
    f32 value0;
    f32 value1;
    f32 value2;
    f32 value3;
    u8 sixth;

    if (flags & 1) {
        cursor = (u8 *)HOST(state->cursor_1C) + 4;
        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        first = (u16)value;

        value0 = script_eval_expression(&cursor);
        value1 = script_eval_expression(&cursor);
        value2 = script_eval_expression(&cursor);

        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        second = (s8)value;

        value3 = script_eval_expression(&cursor);

        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        fifth = value;

        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        third = (s8)value;

        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        fourth = (s8)value;

        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }

        sixth = (u8)((value == 0x7FFFFFFF) ? 0 : value + 1);
        state->cursor_1C = GUEST(cursor);
        positional_sfx_start(fifth, third, fourth, second, first, sixth,
                    value0, value1, value2, value3);
    }

    if (masked_flags & 8) {
        return 1;
    }
    return 0;
}

/* --- 0x801F9C18: script command: start a panned sound --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout (field_script_runtime_init
 * allocates 0x180 of them in 0x4E00 bytes), so its cursor at +0x1C is a guest address
 * (guest.h), as in script_command_parse's override; the decomp declares it u8 *, which moves it
 * to +0x20 on a 64-bit host.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it reads a sentinel-aware identifier, three floats, a
 * sentinel-aware byte, a fourth float and four more sentinel-aware integers (sentinel
 * lbl_8034C1A0 means 0x7FFFFFFF, otherwise script_eval_expression evaluates an expression). The
 * last becomes 0 when missing, else one more than its value. It commits the cursor and
 * calls panned_sfx_start with the retail argument order. It returns 1 for flag 8, otherwise
 * 0.
 */

/*
 * script_cmd_panned_sfx: script command: start a panned sound.
 *
 * Game: reads the same fields as script_cmd_positional_sfx and calls panned_sfx_start.
 * In: the command flags (1 parse, 2 run, 4 reject a duplicate, 8 finish), the script state (cursor
 *   at +0x1C).
 * Out: 1 when finished or still running, by the flags.
 * Side effects: advances the cursor.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s16 script_cmd_panned_sfx(u32 flags, ScriptCmdTransitionFadeParserState *state) {
    u16 masked_flags = flags;
    u8 *cursor;
    s32 value;
    u16 first;
    s32 third;
    s8 fourth;
    s8 fifth;
    s8 second;
    f32 first_float;
    f32 second_float;
    f32 third_float;
    f32 fourth_float;
    s32 sixth;

    if (flags & 1) {
        cursor = (u8 *)HOST(state->cursor_1C) + 4;
        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        first = (u16)value;

        first_float = script_eval_expression(&cursor);
        second_float = script_eval_expression(&cursor);
        third_float = script_eval_expression(&cursor);

        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        second = (s8)value;

        fourth_float = script_eval_expression(&cursor);

        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        third = value;

        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        fourth = (s8)value;

        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        fifth = (s8)value;

        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        sixth = value;

        if (sixth == 0x7FFFFFFF) {
            sixth = 0;
        } else {
            sixth += 1;
        }

        state->cursor_1C = GUEST(cursor);
        panned_sfx_start(third, fourth, fifth, second,
                    first, sixth, first_float, second_float, third_float, fourth_float);
    }

    if (masked_flags & 8) {
        return 1;
    }
    return 0;
}

/* --- 0x801F9EA8: script command: start a sound with seven parameters --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout (field_script_runtime_init
 * allocates 0x180 of them in 0x4E00 bytes), so its cursor at +0x1C is a guest address
 * (guest.h), as in script_command_parse's override; the decomp declares it u8 *, which moves it
 * to +0x20 on a 64-bit host.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it reads four sentinel-aware integers (sentinel lbl_8034C1A0 means
 * 0x7FFFFFFF, otherwise script_eval_expression evaluates an expression), narrowing the second and
 * third to bytes, then three floats, commits the cursor and calls plain_sfx_start with
 * them. It returns 1 for flag 8, otherwise 0.
 */

/*
 * script_cmd_plain_sfx: script command: start a sound with seven parameters.
 *
 * Game: reads four integers and three floats and calls plain_sfx_start.
 * In: the command flags (1 parse, 2 run, 4 reject a duplicate, 8 finish), the script state (cursor
 *   at +0x1C).
 * Out: 1 when finished or still running, by the flags.
 * Side effects: advances the cursor.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s32 script_cmd_plain_sfx(u32 flags, ScriptCmdTransitionFadeParserState *state)
{
    u8 *cursor;
    s32 first;
    s8 second;
    s8 third;
    s32 fourth;
    s32 value;
    f32 fifth;
    f32 sixth;
    f32 seventh;
    u16 masked_flags = flags;

    if (flags & 1) {
        cursor = (u8 *)HOST(state->cursor_1C) + 4;
        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7fffffff;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        first = value;

        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7fffffff;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        second = (s8)value;

        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7fffffff;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        third = (s8)value;

        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7fffffff;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        fourth = value;

        fifth = script_eval_expression(&cursor);
        sixth = script_eval_expression(&cursor);
        seventh = script_eval_expression(&cursor);
        state->cursor_1C = GUEST(cursor);
        plain_sfx_start(first, second, third, fourth, fifth, sixth, seventh);
    }

    if (masked_flags & 8) {
        return 1;
    }
    return 0;
}

/* --- 0x801FA060: script command: start a sound effect with a priority level --- */

/*
 * Departure from the decomp: the
 * effect handle at field_script_state+0x157C is the 32-bit id + 0x100 that
 * sound_effect_play returns in a pointer-width value, so the slot is a u32 instead of a
 * pointer, which would also overwrite the word at +0x1580 on a 64-bit host
 * (field_script_state keeps its retail layout, config/data_layouts.json). The task
 * record's cursor at +0x1C is a guest address (guest.h): the records keep their
 * retail 0x34-byte layout (field_script_runtime_init allocates 0x180 of them in 0x4E00 bytes).
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) decodes the level, effect index and variant (a fourth operand is
 * decoded and dropped), commits the cursor, turns the level into the priority
 * 16 - level (0 for a level of 0 or below, 1 for 16 and above) and starts it through
 * sound_effect_play, keeping a non-null handle at +0x157C. Returns 1 for the destruct
 * message (flag 8).
 */

s16 script_cmd_sound_effect_priority(u32 flags, ScriptCmdTransitionFadeParserState *state)
{
    u8 *cursor;
    s32 first_value;
    s32 value;
    s8 first;
    s8 second;
    void *result;
    u16 masked_flags = flags;

    if (flags & 1) {
        cursor = (u8 *)HOST(state->cursor_1C) + 4;
        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            first_value = 0x7FFFFFFF;
        } else {
            first_value = ppc_fctiwz(script_eval_expression(&cursor));
        }

        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        first = (s8)value;

        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        second = (s8)value;

        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
        } else {
            script_eval_expression(&cursor);
        }

        state->cursor_1C = GUEST(cursor);
        first_value = 0x10 - first_value;
        if (first_value >= 0x10) {
            first_value = 0;
        } else if (first_value < 1) {
            first_value = 1;
        }
        result = sound_effect_play(first_value, first, second);
        if (result != 0) {
            (*(FieldScriptState *)&field_script_state).wait_handle = (u32)(__UINTPTR_TYPE__)result;
        }
    }

    return (s16)((masked_flags >> 3) & 1);
}

/* --- 0x801FA1D0: script command: dispatch a named resource under the path prefix --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout
 * (field_script_runtime_init allocates 0x180 of them in 0x4E00 bytes), so its cursor at +0x1C is a
 * guest address (guest.h), as in script_command_parse's override; the decomp casts the u32 to a
 * pointer, which truncates a host address. The body's string offset is relative to its
 * own word and is added as an s32: retail adds the u32 to a 32-bit address, where a
 * backward offset wraps; on a 64-bit host the zero-extended u32 would move the pointer
 * 4 GiB on. strlen returns the host size type.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it reads the name at the offset word's address plus the offset,
 * steps the cursor past the word, allocates prefix + name + 5 bytes, builds
 * sound_file_path_prefix + name + the script_sound_path_suffix suffix, dispatches it through sound_bank_load_and_wait and
 * frees it. It returns the flag-8 bit.
 */

s32 script_cmd_dispatch_prefixed(u32 flags, ScriptCmdDispatchPrefixedState *state)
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
        sound_bank_load_and_wait(path);
        if (path != 0) {
            arena_free_list0(path);
        }
    }

    return (s16)((masked_flags >> 3) & 1);
}

/* --- 0x801FA290: script command: convert a duration to the runtime timing unit --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout (field_script_runtime_init
 * allocates 0x180 of them in 0x4E00 bytes), so its cursor at +0x1C is a guest address
 * (guest.h), as in script_command_parse's override; the decomp casts the u32 to a pointer,
 * which truncates a host address.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it reads one sentinel-aware duration (sentinel lbl_8034C1A0 means
 * 0x7FFFFFFF, otherwise script_eval_expression evaluates an expression) as an s16 clamped to at
 * least 1, scales it by lbl_8034C1C8 and vsyncs_per_frame, rounds through fn_8026216C,
 * passes the result to sound_handle_stop_fading(1, result) and commits the cursor. It returns 1 for
 * flag 8, otherwise 0.
 */

s32 script_cmd_convert_duration(u32 flags, ScriptCmdTransitionFadeParserState *state) {
    u16 masked_flags = flags;
    u8 *cursor;
    s32 value;
    s16 duration;
    f32 result;

    if (flags & 1) {
        cursor = (u8 *)HOST(state->cursor_1C) + 4;
        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        duration = (s16)value;
        if (duration <= 0) {
            duration = 1;
        }
        result = fn_8026216C(
            16.666666f * (f32)vsyncs_per_frame * (f32)duration);
        sound_handle_stop_fading(1, (s32)result);
        state->cursor_1C = GUEST(cursor);
    }

    if (masked_flags & 8) {
        return 1;
    }
    return 0;
}

/* --- 0x801FA398: script command: queue a music request --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout (field_script_runtime_init
 * allocates 0x180 of them in 0x4E00 bytes), so its cursor at +0x1C is a guest address
 * (guest.h), as in script_command_parse's override; the decomp declares it u8 *, which moves it
 * to +0x20 on a 64-bit host.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it reads two sentinel-aware selectors (sentinel lbl_8034C1A0 means
 * 0x7FFFFFFF, otherwise script_eval_expression evaluates an expression) as bytes, consumes a
 * third operand, commits the cursor and calls music_queue_request(0, first, second). It
 * returns 1 for flag 8, otherwise 0.
 */

/*
 * script_cmd_music_request: script command: queue a music request.
 *
 * Game: reads two byte selectors, skips a third value and calls music_queue_request(0, first,
 *   second).
 * In: the command flags (1 parse, 2 run, 4 reject a duplicate, 8 finish), the script state (cursor
 *   at +0x1C).
 * Out: 1 when finished or still running, by the flags.
 * Side effects: advances the cursor.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s16 script_cmd_music_request(u32 flags, ScriptCmdTransitionFadeParserState *state) {
    u16 masked_flags = flags;
    u8 *cursor;
    s8 first;
    s8 second;
    s32 value;

    if (flags & 1) {
        cursor = (u8 *)HOST(state->cursor_1C) + 4;
        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        first = (s8)value;

        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        second = (s8)value;

        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
        } else {
            script_eval_expression(&cursor);
        }

        state->cursor_1C = GUEST(cursor);
        music_queue_request(0, first, second);
    }

    if (masked_flags & 8) {
        return 1;
    }
    return 0;
}

/* --- 0x801FA4C0: script command: dispatch the BPMS and BSMS resources of a name --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout (field_script_runtime_init
 * allocates 0x180 of them in 0x4E00 bytes), so its cursor at +0x1C is a guest address
 * (guest.h), as in script_command_parse's override; the decomp declares it u8 *, which moves it
 * to +0x20 on a 64-bit host. The body's string offset is relative to its own word and
 * is added as an s32: retail adds the u32 to a 32-bit address, where a backward offset
 * wraps; on a 64-bit host the zero-extended u32 would move the pointer 4 GiB on.
 * strlen returns the host size type instead of the decomp's unsigned long typedef.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it reads a sentinel-aware value (sentinel lbl_8034C1A0 means
 * 0x7FFFFFFF, otherwise script_eval_expression evaluates an expression) and the name at the
 * following offset word's address plus the offset, and steps the cursor past the word.
 * It builds sound_file_path_prefix + name + script_bpms_path_suffix and sound_file_path_prefix + name + script_bsms_path_suffix,
 * dispatches them through sound_manager_empty_stub as types 'BPMS' and 'BSMS' with the value, and
 * frees both. It returns the flag-8 bit.
 */

s16 script_cmd_dispatch_bpms_bsms(u32 flags, ScriptCmdTransitionFadeParserState *state) {
    s32 value;
    char *path;
    u8 *cursor;
    u8 *entry;
    void *first;
    void *second;
    u16 masked_flags = flags;

    if (flags & 1) {
        cursor = (u8 *)HOST(state->cursor_1C) + 4;
        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7fffffff;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }

        entry = cursor;
        path = (char *)(entry + (s32)*(u32 *)entry);
        cursor = entry + 4;
        state->cursor_1C = GUEST(cursor);

        first = arena_allocate_counted_list0(
            1, strlen(sound_file_path_prefix) + strlen(path) + 5);
        fn_8025F120(first, sound_file_path_prefix);
        fn_8025F0B0(first, path);
        fn_8025F0B0(first, script_bpms_path_suffix);

        second = arena_allocate_counted_list0(
            1, strlen(sound_file_path_prefix) + strlen(path) + 4);
        fn_8025F120(second, sound_file_path_prefix);
        fn_8025F0B0(second, path);
        fn_8025F0B0(second, script_bsms_path_suffix);

        sound_manager_empty_stub(first, 0x42504D53, value);
        sound_manager_empty_stub(second, 0x42534D53, value);

        if (first != 0) {
            arena_free_list0(first);
        }
        if (second != 0) {
            arena_free_list0(second);
        }
    }

    return (s16)((masked_flags >> 3) & 1);
}

/* --- 0x801FA630: script command: post a jump to an actor --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte
 * layout (field_script_runtime_init allocates 0x180 of them in 0x4E00 bytes), so its cursor at +0x1C
 * and the command object at +0x30 are guest addresses (guest.h), as in script_command_parse's
 * override; the decomp casts the u32 cursor to a pointer, which truncates a host
 * address. The post words at +0x20..+0x2C (type, identifier, tagged id, and the object
 * as a guest address, written by script_command_post_object) are u32 and go back to field_message_post
 * unchanged; the queue result at +0x08 stays an s32. The decomp's pointer-width
 * members would move every later field on a 64-bit host. The command object is the
 * handler's own heap block and keeps the decomp's host layout, whose resource and
 * payload pointers end past retail's 0x44 bytes (at +0x38 and +0x40), so the block is
 * allocated at its host size.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) it allocates the command object, reads the sentinel-aware
 * identifier (sentinel lbl_8034C1A0 means 0x7FFFFFFF, otherwise script_eval_expression evaluates
 * an expression), sets +0x1C to 1, allocates the 0x30-byte resource block and the
 * 0x90-byte payload (the second diagnostic tests the resource, as on the console) and
 * fills the payload from sentinel-aware integers and floats in the retail order. It
 * commits the cursor. With flag 4 a duplicate identifier (field_record_find_first) frees the three
 * blocks and returns 0; otherwise it posts the object (script_command_post_object, type 6, tag 0x18).
 * Flag 2 re-posts until the queue takes it (a diagnostic on the fifth try) and, once
 * the object reaches state 2, frees the resource and payload and returns 0. Flag 8
 * frees them and returns 1.
 */

/*
 * script_cmd_jump_to_actor: script command that posts a jump to an actor (type-6 object, tag 0x18).
 *
 * Game: scripted jumps along an arc, such as Vyse's rope slide; the handler
 *   script_cmd_jump_arc flies the actor from the 0x90-byte payload's height and destination.
 * In: flags (1 parse, 2 update, 4 post, 8 teardown); state, the script task record (retail
 *   0x34-byte layout: queue result +0x08, cursor +0x1C, post words +0x20..+0x2C, command
 *   object +0x30). The script supplies the identifier and the payload's integers and floats.
 * Out: 0 when a duplicate is dropped or the jump has finished (object state 2); 1 after a
 *   teardown; otherwise 1 (still running).
 * Side effects: allocates the command object, a 0x30-byte resource block and the 0x90-byte
 *   payload (every field a 4-byte word at its retail offset); posts and re-posts it
 *   (script_command_post_object, field_message_post; a diagnostic on the fifth try); frees the blocks when done.
 * Confirmed: in a port run Vyse's rope slide drew nowhere: this parser filled the payload at
 *   retail offsets while the handler script_cmd_jump_arc read the flag words at +0x2C and +0x5C as
 *   pointers, so the height and destination came 4 to 8 bytes late and the arc's pow() gave
 *   NaN; found by diffing the payloads (by PR #44, where the history starts;
 *   the development notes "A script command's parser and its handler must agree on the
 *   payload's widths").
 */
s32 script_cmd_jump_to_actor(u32 flags, ScriptCmdMv3RouteState *state) {
    u16 flag_bits;
    ScriptCmdJumpToActorObject *object;
    void *resource;
    ScriptCmdJumpToActorPayload *payload;
    u8 *cursor;
    s32 value;
    char *message_base;

    message_base = script_transition_messages;
    flag_bits = (u16)flags;

    if (flags & 1) {
        cursor = (u8 *)HOST(state->cursor);
        cursor += 4;
        object = arena_allocate_counted_list0(1, sizeof(ScriptCmdJumpToActorObject)); /* 0x44 on the console */
        if (object == 0) {
            debug_print_compiled_out(message_base + 0x1A8);
        }
        state->object = GUEST(object);

        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        object->identifier = value;
        object->field_1C = 1;

        resource = arena_allocate_counted_list0(1, 0x30);
        if (resource == 0) {
            debug_print_compiled_out(message_base + 0x1C0);
        }
        object->resource_34 = resource;

        payload = arena_allocate_counted_list0(1, 0x90);
        if (resource == 0) {
            debug_print_compiled_out(message_base + 0x1DC);
        }
        object->payload_38 = payload;

        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        object->payload_38->field_58 = value;
        object->payload_38->field_00 = script_eval_expression(&cursor);
        object->payload_38->field_04 = script_eval_expression(&cursor);
        object->payload_38->field_08 = script_eval_expression(&cursor);
        object->payload_38->field_18 = 3.4028235e38f;

        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        object->payload_38->field_1C = value;

        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        object->payload_38->field_20 = value;
        object->payload_38->field_24 = script_eval_expression(&cursor);

        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        object->payload_38->field_28 = value;
        object->payload_38->field_2C = 1;
        object->payload_38->field_30 = 3.4028235e38f;
        object->payload_38->field_34 = script_eval_expression(&cursor);
        object->payload_38->field_38 = 3.4028235e38f;
        object->payload_38->field_48 = 3.4028235e38f;

        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        object->payload_38->field_4C = value;

        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        object->payload_38->field_50 = value;
        object->payload_38->field_54 = script_eval_expression(&cursor);
        object->payload_38->field_5C = 1;
        object->payload_38->field_60 = script_eval_expression(&cursor);
        object->payload_38->field_64 = script_eval_expression(&cursor);
        object->payload_38->field_68 = script_eval_expression(&cursor);
        object->payload_38->field_78 = 3.4028235e38f;

        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        object->payload_38->field_7C = value;

        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        object->payload_38->field_80 = value;
        object->payload_38->field_84 = script_eval_expression(&cursor);

        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        object->payload_38->field_88 = value;
        object->payload_38->field_8C = 1;
        state->cursor = GUEST(cursor);

        if (flag_bits & 4) {
            if (field_record_find_first(6, object->identifier) != 0) {
                arena_free_list0(resource);
                arena_free_list0(payload);
                arena_free_list0(object);
                return 0;
            }
        }

        object->state = 0;
        script_command_post_object(state, 6, object->identifier, 0x18,
                    field_script_state.next_id, object);
    }

    if (flag_bits & 2) {
        ScriptCmdJumpToActorObject *current = (ScriptCmdJumpToActorObject *)HOST(state->object);

        if (state->handle == 0) {
            state->handle = field_message_post(state->handle_arg0, state->handle_arg1,
                                        state->handle_arg2, state->handle_arg3);
            state->retry_count++;
            if (state->retry_count == 5) {
                debug_print_compiled_out(message_base + 0x1FC);
            }
        } else if (current->state == 2) {
            if (current->resource_34 != 0) {
                arena_free_list0(current->resource_34);
                current->resource_34 = 0;
            }
            if (current->payload_38 != 0) {
                arena_free_list0(current->payload_38);
                current->payload_38 = 0;
            }
            return 0;
        }
    }

    if (flag_bits & 8) {
        object = (ScriptCmdJumpToActorObject *)HOST(state->object);
        if (object->resource_34 != 0) {
            arena_free_list0(object->resource_34);
            object->resource_34 = 0;
        }
        if (object->payload_38 != 0) {
            arena_free_list0(object->payload_38);
            object->payload_38 = 0;
        }
        return 1;
    }

    return 1;
}

/* --- 0x801FABDC: script command: lay a path onto an actor (tag 0x17) --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout
 * (field_script_runtime_init allocates 0x180 of them in 0x4E00 bytes), so its cursor at +0x1C is
 * a guest address (guest.h), as in script_command_parse's override; the decomp casts the u32
 * to a pointer, which truncates a host address. The route object at +0x30 is a
 * guest address too, and the re-post words at +0x20..+0x2C are the u32 words
 * field_message_post queues (type, identifier, tagged id and the object's guest address,
 * stored by script_command_post_object): the decomp declares them pointers, which on a 64-bit host
 * moves the object past the record's end.
 * The actor (a 0x270-byte payload) keeps its retail layout (Decision 0009), so its
 * script state slot (+0x1D8) and the state's target (+0x08) hold guest addresses,
 * read through HOST(); the task field_index_spawned_object returns keeps its actor in slot 0, at
 * host +0x28 (task.h), where the declaration puts it.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * On parse (flag 1) allocates the 0x44-byte route object, reads the optional
 * identifier, the entry count and count x 0x30-byte entries (four floats, optional
 * ints, a float; lbl_8034C1B0 in the first three floats becomes lbl_8034C1DC), then
 * resolves the actor (identifier 0xFFFF: player_actor, else the field_index_spawned_object
 * record's +0x24 actor). When the actor has a +0x1D8 node it projects the entries
 * onto the node's target (or the actor) with script_path_snap_ground, builds the path with
 * spline_path_build and restores the entry heights and the target position. Flag 4 with
 * an existing field_record_find_first(6, id) entry frees both buffers and returns 0; otherwise
 * the object registers through script_command_post_object (type 6, tag 0x17). Flag 2 re-posts
 * while the queue handle is 0 (diagnostic on the fifth retry) or, at object state
 * 2, releases the path (spline_path_free) and the entries and returns 0. Flag 8 releases
 * them and returns 1.
 */

/*
 * script_cmd_route_path_tag17: script command: lay a path onto an actor (tag 0x17).
 *
 * Game: parses a list of path points, snaps them to the ground by the actor, builds the spline and
 *   posts it as a type 6 object with tag 0x17; frees it when the object finishes.
 * In: the command flags (1 parse, 2 run, 4 reject a duplicate, 8 finish), the script state (cursor
 *   at +0x1C).
 * Out: 1 when finished or still running, by the flags.
 * Side effects: allocates; posts an object.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s32 script_cmd_route_path_tag17(u32 flags, ScriptCmdMv3RouteState *state) {
    u32 offset;
    u16 flag_bits;
    ScriptCmdMv3RouteObject *object;
    u8 *entries;
    u32 i;
    char *messages;
    u8 *cursor;
    s32 value;
    ScriptCmdMv3RouteRecord *lookup;
    ScriptCmdRoutePathTag17Node *node;
    FieldActor *actor;
    s32 k;
    f32 *heights;
    FieldActor *target;
    f32 saved_x;
    f32 saved_y;
    f32 saved_z;

    flag_bits = (u16)flags;
    messages = script_transition_messages;

    if (flags & 1) {
        cursor = (u8 *)HOST(state->cursor);
        cursor += 4;
        object = arena_allocate_counted_list0(1, 0x44);
        if (object == 0) {
            debug_print_compiled_out(messages + 0x21C);
        }
        state->object = GUEST(object);

        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7fffffff;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        object->identifier = value;
        {
            u32 *word = (u32 *)cursor;

            cursor += 4;
            object->count = *word;
        }
        object->path_24 = 0;
        entries = arena_allocate_counted_list0(1, object->count * 0x30);
        if (entries == 0) {
            debug_print_compiled_out(messages + 0x234);
        }
        object->entries = entries;

        for (i = 0, offset = 0; i < object->count; offset += 0x30, i++) {
            *(f32 *)(object->entries + offset) = script_eval_expression(&cursor);
            *(f32 *)(object->entries + offset + 0x4) = script_eval_expression(&cursor);
            *(f32 *)(object->entries + offset + 0x8) = script_eval_expression(&cursor);
            *(f32 *)(object->entries + offset + 0x18) = script_eval_expression(&cursor);

            if (3.4028235e38f == *(f32 *)cursor) {
                cursor += 4;
                value = 0x7fffffff;
            } else {
                value = ppc_fctiwz(script_eval_expression(&cursor));
            }
            *(s32 *)(object->entries + offset + 0x1C) = value;

            if (3.4028235e38f == *(f32 *)cursor) {
                cursor += 4;
                value = 0x7fffffff;
            } else {
                value = ppc_fctiwz(script_eval_expression(&cursor));
            }
            *(s32 *)(object->entries + offset + 0x20) = value;
            *(f32 *)(object->entries + offset + 0x24) = script_eval_expression(&cursor);

            if (3.4028235e38f == *(f32 *)cursor) {
                cursor += 4;
                value = 0x7fffffff;
            } else {
                value = ppc_fctiwz(script_eval_expression(&cursor));
            }
            *(s32 *)(object->entries + offset + 0x28) = value;

            if (3.4028235e38f == *(f32 *)cursor) {
                cursor += 4;
                value = 0x7fffffff;
            } else {
                value = ppc_fctiwz(script_eval_expression(&cursor));
            }
            *(s32 *)(object->entries + offset + 0x2C) = value;

            if (0.0f == *(f32 *)(object->entries + offset)) {
                *(f32 *)(object->entries + offset) = 1e-5f;
            }
            if (0.0f == *(f32 *)(object->entries + offset + 0x4)) {
                *(f32 *)(object->entries + offset + 0x4) = 1e-5f;
            }
            if (0.0f == *(f32 *)(object->entries + offset + 0x8)) {
                *(f32 *)(object->entries + offset + 0x8) = 1e-5f;
            }
        }
        state->cursor = GUEST(cursor);

        if (object->identifier == 0xFFFF) {
            actor = player_actor;
        } else {
            lookup = field_index_spawned_object(object->identifier);
            actor = lookup->actor_24;
        }
        node = (ScriptCmdRoutePathTag17Node *)HOST(actor->node_1D8);
        if (node != 0) {
            target = (FieldActor *)HOST(node->target_08);
            if (target == 0) {
                target = (FieldActor *)actor;
            }
            saved_x = target->position.x;
            saved_y = target->position.y;
            saved_z = target->position.z;
            heights = arena_allocate_counted_list0(1, object->count * 4);
            for (k = 0; k < object->count; k++) {
                heights[k] = *(f32 *)(object->entries + k * 0x30 + 0x4);
            }
            script_path_snap_ground(object->count, object->entries, target);
            object->path_24 = spline_path_build(object->count, object->entries, &target->position.x);
            for (i = 0; i < object->count; i++) {
                *(f32 *)(object->entries + i * 0x30 + 0x4) = heights[i];
            }
            if (heights != 0) {
                arena_free_list0(heights);
            }
            target->position.x = saved_x;
            target->position.y = saved_y;
            target->position.z = saved_z;
        }

        if (flag_bits & 4) {
            if (field_record_find_first(6, object->identifier) != 0) {
                arena_free_list0(entries);
                arena_free_list0(object);
                return 0;
            }
        }

        object->state = 0;
        script_command_post_object(state, 6, object->identifier, 0x17, field_script_state.next_id, object);
    }

    if (flag_bits & 2) {
        ScriptCmdMv3RouteObject *current = (ScriptCmdMv3RouteObject *)HOST(state->object);

        if (state->handle == 0) {
            state->handle = field_message_post(state->handle_arg0, state->handle_arg1,
                                        state->handle_arg2, state->handle_arg3);
            state->retry_count++;
            if (state->retry_count == 5) {
                debug_print_compiled_out(messages + 0x254);
            }
        } else if (current->state == 2) {
            spline_path_free(current->path_24);
            if (current->entries != 0) {
                arena_free_list0(current->entries);
                current->entries = 0;
            }
            return 0;
        }
    }

    if (flag_bits & 8) {
        ScriptCmdMv3RouteObject *current = (ScriptCmdMv3RouteObject *)HOST(state->object);

        if (current->path_24 != 0) {
            spline_path_free(current->path_24);
        }
        if (current->entries != 0) {
            arena_free_list0(current->entries);
            current->entries = 0;
        }
        return 1;
    }

    return 1;
}

/* --- 0x801FB120: script command: lay a path onto an actor (second form) --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout
 * (field_script_runtime_init allocates 0x180 of them in 0x4E00 bytes), so its cursor at +0x1C is
 * a guest address (guest.h), as in script_command_parse's override; the decomp casts the u32
 * to a pointer, which truncates a host address. The route object at +0x30 is a
 * guest address too, and the re-post words at +0x20..+0x2C are the u32 words
 * field_message_post queues (type, identifier, tagged id and the object's guest address,
 * stored by script_command_post_object): the decomp declares them pointers, which on a 64-bit host
 * moves the object past the record's end.
 * The actor (a 0x270-byte payload) keeps its retail layout (Decision 0009), so its
 * script state slot (+0x1D8) and the state's target (+0x08) hold guest addresses,
 * read through HOST(); the task field_index_spawned_object returns keeps its actor in slot 0, at
 * host +0x28 (task.h), where the declaration puts it.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * On parse (flag 1) allocates the 0x44-byte route object, reads the optional
 * identifier, the entry count and count x 0x30-byte entries (four floats, optional
 * ints, a float; lbl_8034C1B0 in the first three floats becomes lbl_8034C1DC), then
 * resolves the actor (identifier 0xFFFF: player_actor, else the field_index_spawned_object
 * record's +0x24 actor). When the actor has a +0x1D8 node it projects the entries
 * onto the node's target (or the actor) with script_path_snap_ground, builds the path with
 * spline_path_build_twin and restores the entry heights and the target position. Flag 4 with
 * an existing field_record_find_first(6, id) entry frees both buffers and returns 0; otherwise
 * the object registers through script_command_post_object (type 6, tag 0x16). Flag 2 re-posts
 * while the queue handle is 0 (diagnostic on the fifth retry) or, at object state
 * 2, releases the path (spline_path_free) and the entries and returns 0. Flag 8 releases
 * them and returns 1.
 */

/*
 * script_cmd_route_path_b: script command: lay a path onto an actor (second form).
 *
 * Game: as script_cmd_route_path_tag17 with its own tag.
 * In: the command flags (1 parse, 2 run, 4 reject a duplicate, 8 finish), the script state (cursor
 *   at +0x1C).
 * Out: 1 when finished or still running, by the flags.
 * Side effects: allocates; posts an object.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s32 script_cmd_route_path_b(u32 flags, ScriptCmdMv3RouteState *state) {
    u32 offset;
    u16 flag_bits;
    ScriptCmdMv3RouteObject *object;
    u8 *entries;
    u32 i;
    char *messages;
    u8 *cursor;
    s32 value;
    ScriptCmdMv3RouteRecord *lookup;
    ScriptCmdRoutePathTag17Node *node;
    FieldActor *actor;
    s32 k;
    f32 *heights;
    FieldActor *target;
    f32 saved_x;
    f32 saved_y;
    f32 saved_z;

    flag_bits = (u16)flags;
    messages = script_transition_messages;

    if (flags & 1) {
        cursor = (u8 *)HOST(state->cursor);
        cursor += 4;
        object = arena_allocate_counted_list0(1, 0x44);
        if (object == 0) {
            debug_print_compiled_out(messages + 0x274);
        }
        state->object = GUEST(object);

        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7fffffff;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        object->identifier = value;
        {
            u32 *word = (u32 *)cursor;

            cursor += 4;
            object->count = *word;
        }
        object->path_24 = 0;
        entries = arena_allocate_counted_list0(1, object->count * 0x30);
        if (entries == 0) {
            debug_print_compiled_out(messages + 0x28C);
        }
        object->entries = entries;

        for (i = 0, offset = 0; i < object->count; offset += 0x30, i++) {
            *(f32 *)(object->entries + offset) = script_eval_expression(&cursor);
            *(f32 *)(object->entries + offset + 0x4) = script_eval_expression(&cursor);
            *(f32 *)(object->entries + offset + 0x8) = script_eval_expression(&cursor);
            *(f32 *)(object->entries + offset + 0x18) = script_eval_expression(&cursor);

            if (3.4028235e38f == *(f32 *)cursor) {
                cursor += 4;
                value = 0x7fffffff;
            } else {
                value = ppc_fctiwz(script_eval_expression(&cursor));
            }
            *(s32 *)(object->entries + offset + 0x1C) = value;

            if (3.4028235e38f == *(f32 *)cursor) {
                cursor += 4;
                value = 0x7fffffff;
            } else {
                value = ppc_fctiwz(script_eval_expression(&cursor));
            }
            *(s32 *)(object->entries + offset + 0x20) = value;
            *(f32 *)(object->entries + offset + 0x24) = script_eval_expression(&cursor);

            if (3.4028235e38f == *(f32 *)cursor) {
                cursor += 4;
                value = 0x7fffffff;
            } else {
                value = ppc_fctiwz(script_eval_expression(&cursor));
            }
            *(s32 *)(object->entries + offset + 0x28) = value;

            if (3.4028235e38f == *(f32 *)cursor) {
                cursor += 4;
                value = 0x7fffffff;
            } else {
                value = ppc_fctiwz(script_eval_expression(&cursor));
            }
            *(s32 *)(object->entries + offset + 0x2C) = value;

            if (0.0f == *(f32 *)(object->entries + offset)) {
                *(f32 *)(object->entries + offset) = 1e-5f;
            }
            if (0.0f == *(f32 *)(object->entries + offset + 0x4)) {
                *(f32 *)(object->entries + offset + 0x4) = 1e-5f;
            }
            if (0.0f == *(f32 *)(object->entries + offset + 0x8)) {
                *(f32 *)(object->entries + offset + 0x8) = 1e-5f;
            }
        }
        state->cursor = GUEST(cursor);

        if (object->identifier == 0xFFFF) {
            actor = player_actor;
        } else {
            lookup = field_index_spawned_object(object->identifier);
            actor = lookup->actor_24;
        }
        node = (ScriptCmdRoutePathTag17Node *)HOST(actor->node_1D8);
        if (node != 0) {
            target = (FieldActor *)HOST(node->target_08);
            if (target == 0) {
                target = (FieldActor *)actor;
            }
            saved_x = target->position.x;
            saved_y = target->position.y;
            saved_z = target->position.z;
            heights = arena_allocate_counted_list0(1, object->count * 4);
            for (k = 0; k < object->count; k++) {
                heights[k] = *(f32 *)(object->entries + k * 0x30 + 0x4);
            }
            script_path_snap_ground(object->count, object->entries, target);
            object->path_24 = spline_path_build_twin(object->count, object->entries, &target->position.x);
            for (i = 0; i < object->count; i++) {
                *(f32 *)(object->entries + i * 0x30 + 0x4) = heights[i];
            }
            if (heights != 0) {
                arena_free_list0(heights);
            }
            target->position.x = saved_x;
            target->position.y = saved_y;
            target->position.z = saved_z;
        }

        if (flag_bits & 4) {
            if (field_record_find_first(6, object->identifier) != 0) {
                arena_free_list0(entries);
                arena_free_list0(object);
                return 0;
            }
        }

        object->state = 0;
        script_command_post_object(state, 6, object->identifier, 0x16, field_script_state.next_id, object);
    }

    if (flag_bits & 2) {
        ScriptCmdMv3RouteObject *current = (ScriptCmdMv3RouteObject *)HOST(state->object);

        if (state->handle == 0) {
            state->handle = field_message_post(state->handle_arg0, state->handle_arg1,
                                        state->handle_arg2, state->handle_arg3);
            state->retry_count++;
            if (state->retry_count == 5) {
                debug_print_compiled_out(messages + 0x2A8);
            }
        } else if (current->state == 2) {
            spline_path_free(current->path_24);
            if (current->entries != 0) {
                arena_free_list0(current->entries);
                current->entries = 0;
            }
            return 0;
        }
    }

    if (flag_bits & 8) {
        ScriptCmdMv3RouteObject *current = (ScriptCmdMv3RouteObject *)HOST(state->object);

        if (current->path_24 != 0) {
            spline_path_free(current->path_24);
        }
        if (current->entries != 0) {
            arena_free_list0(current->entries);
            current->entries = 0;
        }
        return 1;
    }

    return 1;
}

/* --- 0x801FB664: script command: lay a path onto an actor (third form) --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout
 * (field_script_runtime_init allocates 0x180 of them in 0x4E00 bytes), so its cursor at +0x1C is
 * a guest address (guest.h), as in script_command_parse's override; the decomp casts the u32
 * to a pointer, which truncates a host address. The route object at +0x30 is a
 * guest address too, and the re-post words at +0x20..+0x2C are the u32 words
 * field_message_post queues (type, identifier, tagged id and the object's guest address,
 * stored by script_command_post_object): the decomp declares them pointers, which on a 64-bit host
 * moves the object past the record's end.
 * The actor (a 0x270-byte payload) keeps its retail layout (Decision 0009), so its
 * script state slot (+0x1D8) and the state's target (+0x08) hold guest addresses,
 * read through HOST(); the task field_index_spawned_object returns keeps its actor in slot 0, at
 * host +0x28 (task.h), where the declaration puts it.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * On parse (flag 1) allocates the 0x44-byte route object, reads the optional
 * identifier, the entry count and count x 0x30-byte entries (four floats, optional
 * ints, a float; lbl_8034C1B0 in the first three floats becomes lbl_8034C1DC), then
 * resolves the actor (identifier 0xFFFF: player_actor, else the field_index_spawned_object
 * record's +0x24 actor). When the actor has a +0x1D8 node it projects the entries
 * onto the node's target (or the actor) with script_path_snap_ground, builds the path with
 * spline_path_build and restores the entry heights and the target position. Flag 4 with
 * an existing field_record_find_first(6, id) entry frees both buffers and returns 0; otherwise
 * the object registers through script_command_post_object (type 6, tag 0x15). Flag 2 re-posts
 * while the queue handle is 0 (diagnostic on the fifth retry) or, at object state
 * 2, releases the path (spline_path_free) and the entries and returns 0. Flag 8 releases
 * them and returns 1.
 */

/*
 * script_cmd_route_path_c: script command: lay a path onto an actor (third form).
 *
 * Game: as script_cmd_route_path_tag17 with its own tag.
 * In: the command flags (1 parse, 2 run, 4 reject a duplicate, 8 finish), the script state (cursor
 *   at +0x1C).
 * Out: 1 when finished or still running, by the flags.
 * Side effects: allocates; posts an object.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s32 script_cmd_route_path_c(u32 flags, ScriptCmdMv3RouteState *state) {
    u32 offset;
    u16 flag_bits;
    ScriptCmdMv3RouteObject *object;
    u8 *entries;
    u32 i;
    char *messages;
    u8 *cursor;
    s32 value;
    ScriptCmdMv3RouteRecord *lookup;
    ScriptCmdRoutePathTag17Node *node;
    FieldActor *actor;
    s32 k;
    f32 *heights;
    FieldActor *target;
    f32 saved_x;
    f32 saved_y;
    f32 saved_z;

    flag_bits = (u16)flags;
    messages = script_transition_messages;

    if (flags & 1) {
        cursor = (u8 *)HOST(state->cursor);
        cursor += 4;
        object = arena_allocate_counted_list0(1, 0x44);
        if (object == 0) {
            debug_print_compiled_out(messages + 0x2C8);
        }
        state->object = GUEST(object);

        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7fffffff;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        object->identifier = value;
        {
            u32 *word = (u32 *)cursor;

            cursor += 4;
            object->count = *word;
        }
        object->path_24 = 0;
        entries = arena_allocate_counted_list0(1, object->count * 0x30);
        if (entries == 0) {
            debug_print_compiled_out(messages + 0x2E0);
        }
        object->entries = entries;

        for (i = 0, offset = 0; i < object->count; offset += 0x30, i++) {
            *(f32 *)(object->entries + offset) = script_eval_expression(&cursor);
            *(f32 *)(object->entries + offset + 0x4) = script_eval_expression(&cursor);
            *(f32 *)(object->entries + offset + 0x8) = script_eval_expression(&cursor);
            *(f32 *)(object->entries + offset + 0x18) = script_eval_expression(&cursor);

            if (3.4028235e38f == *(f32 *)cursor) {
                cursor += 4;
                value = 0x7fffffff;
            } else {
                value = ppc_fctiwz(script_eval_expression(&cursor));
            }
            *(s32 *)(object->entries + offset + 0x1C) = value;

            if (3.4028235e38f == *(f32 *)cursor) {
                cursor += 4;
                value = 0x7fffffff;
            } else {
                value = ppc_fctiwz(script_eval_expression(&cursor));
            }
            *(s32 *)(object->entries + offset + 0x20) = value;
            *(f32 *)(object->entries + offset + 0x24) = script_eval_expression(&cursor);

            if (3.4028235e38f == *(f32 *)cursor) {
                cursor += 4;
                value = 0x7fffffff;
            } else {
                value = ppc_fctiwz(script_eval_expression(&cursor));
            }
            *(s32 *)(object->entries + offset + 0x28) = value;

            if (3.4028235e38f == *(f32 *)cursor) {
                cursor += 4;
                value = 0x7fffffff;
            } else {
                value = ppc_fctiwz(script_eval_expression(&cursor));
            }
            *(s32 *)(object->entries + offset + 0x2C) = value;

            if (0.0f == *(f32 *)(object->entries + offset)) {
                *(f32 *)(object->entries + offset) = 1e-5f;
            }
            if (0.0f == *(f32 *)(object->entries + offset + 0x4)) {
                *(f32 *)(object->entries + offset + 0x4) = 1e-5f;
            }
            if (0.0f == *(f32 *)(object->entries + offset + 0x8)) {
                *(f32 *)(object->entries + offset + 0x8) = 1e-5f;
            }
        }
        state->cursor = GUEST(cursor);

        if (object->identifier == 0xFFFF) {
            actor = player_actor;
        } else {
            lookup = field_index_spawned_object(object->identifier);
            actor = lookup->actor_24;
        }
        node = (ScriptCmdRoutePathTag17Node *)HOST(actor->node_1D8);
        if (node != 0) {
            target = (FieldActor *)HOST(node->target_08);
            if (target == 0) {
                target = (FieldActor *)actor;
            }
            saved_x = target->position.x;
            saved_y = target->position.y;
            saved_z = target->position.z;
            heights = arena_allocate_counted_list0(1, object->count * 4);
            for (k = 0; k < object->count; k++) {
                heights[k] = *(f32 *)(object->entries + k * 0x30 + 0x4);
            }
            script_path_snap_ground(object->count, object->entries, target);
            object->path_24 = spline_path_build(object->count, object->entries, &target->position.x);
            for (i = 0; i < object->count; i++) {
                *(f32 *)(object->entries + i * 0x30 + 0x4) = heights[i];
            }
            if (heights != 0) {
                arena_free_list0(heights);
            }
            target->position.x = saved_x;
            target->position.y = saved_y;
            target->position.z = saved_z;
        }

        if (flag_bits & 4) {
            if (field_record_find_first(6, object->identifier) != 0) {
                arena_free_list0(entries);
                arena_free_list0(object);
                return 0;
            }
        }

        object->state = 0;
        script_command_post_object(state, 6, object->identifier, 0x15, field_script_state.next_id, object);
    }

    if (flag_bits & 2) {
        ScriptCmdMv3RouteObject *current = (ScriptCmdMv3RouteObject *)HOST(state->object);

        if (state->handle == 0) {
            state->handle = field_message_post(state->handle_arg0, state->handle_arg1,
                                        state->handle_arg2, state->handle_arg3);
            state->retry_count++;
            if (state->retry_count == 5) {
                debug_print_compiled_out(messages + 0x2FC);
            }
        } else if (current->state == 2) {
            spline_path_free(current->path_24);
            if (current->entries != 0) {
                arena_free_list0(current->entries);
                current->entries = 0;
            }
            return 0;
        }
    }

    if (flag_bits & 8) {
        ScriptCmdMv3RouteObject *current = (ScriptCmdMv3RouteObject *)HOST(state->object);

        if (current->path_24 != 0) {
            spline_path_free(current->path_24);
        }
        if (current->entries != 0) {
            arena_free_list0(current->entries);
            current->entries = 0;
        }
        return 1;
    }

    return 1;
}

/* --- 0x801FBBA8: script command: post a type 6 object with tag 0x12 --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte
 * layout (field_script_runtime_init allocates 0x180 of them in 0x4E00 bytes), so its cursor at
 * +0x1C is a guest address (guest.h), as in script_command_parse's override; the decomp
 * declares the cursor u8 *, which moves every later field on a 64-bit host. The
 * block at +0x30 is a guest address too, and the re-post words at +0x20..+0x2C are
 * the u32 words field_message_post queues (type, identifier, tagged id and the block's
 * guest address, stored by script_command_post_object): the decomp declares them pointers, which
 * on a 64-bit host moves the block past the record's end.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) allocates the 0x44-byte block, skips the command word, decodes
 * three sentinel-aware integers (lbl_8034C1A0 means 0x7FFFFFFF) into
 * +0x18/+0x1C/+0x20 and a float into +0x24, clears the block state and registers it
 * through script_command_post_object (type 6, tag 0x12), then stores the advanced cursor. Flag 2
 * re-posts the record's words through field_message_post while the queue handle at +0x08
 * is 0 (diagnostic on the fifth retry) and returns 0 once the block reaches state
 * 2; the other paths return 1.
 */

/*
 * script_cmd_post_type6_tag12: script command: post a type 6 object with tag 0x12.
 *
 * Game: reads three integers and a float into a 0x44-byte block and posts it; on run retries the
 *   post until it is taken.
 * In: the command flags (1 parse, 2 run, 4 reject a duplicate, 8 finish), the script state (cursor
 *   at +0x1C).
 * Out: 1 when finished or still running, by the flags.
 * Side effects: allocates; posts an object.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s32 script_cmd_post_type6_tag12(u32 flags, ScriptCmdPostType6Tag12State *state)
{
    u32 masked_flags;
    ScriptCmdPostType6Tag12Block *block;
    u8 *cursor;
    s32 value;

    masked_flags = flags & 0xffff;
    if (flags & 1) {
        cursor = (u8 *)HOST(state->cursor_1C);
        block = arena_allocate_counted_list0(1, 0x44);
        if (block == 0) {
            debug_print_compiled_out(script_cmd_post_type6_tag12_message1);
        }
        state->block_30 = GUEST(block);
        cursor += 4;

        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7fffffff;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        block->field_18 = (u16)value;

        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7fffffff;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        block->field_1C = value;

        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7fffffff;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        block->field_20 = value;
        block->field_24 = script_eval_expression(&cursor);
        block->field_00 = 0;
        script_command_post_object(state, 6, block->field_18, 0x12,
                    (*(FieldScriptState *)&field_script_state).next_id, block);
        state->cursor_1C = GUEST(cursor);
    }

    if (masked_flags & 2) {
        block = (ScriptCmdPostType6Tag12Block *)HOST(state->block_30);
        if (state->field_08 == 0) {
            state->field_08 = field_message_post(state->field_20, state->field_24,
                                          state->field_28, state->field_2C);
            state->field_10++;
            if (state->field_10 == 5) {
                debug_print_compiled_out(script_cmd_post_type6_tag12_message2);
            }
        } else if (block->field_00 == 2) {
            return 0;
        }
    }

    if (masked_flags & 8) {
        return 1;
    }
    return 1;
}

/* --- 0x801FBD9C: script command: post a type 6 object with tag 0x14 --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte
 * layout (field_script_runtime_init allocates 0x180 of them in 0x4E00 bytes), so its cursor at
 * +0x1C is a guest address (guest.h), as in script_command_parse's override; the decomp
 * casts the u32 to a pointer, which truncates a host address. The block at +0x30 is
 * a guest address too, and the re-post words at +0x20..+0x2C are the u32 words
 * field_message_post queues (type, identifier, tagged id and the block's guest address,
 * stored by script_command_post_object): the decomp declares them pointers, which on a 64-bit host
 * moves the block past the record's end.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) allocates the 0x44-byte block, skips the command word, decodes
 * three sentinel-aware integers (lbl_8034C1A0 means 0x7FFFFFFF) into
 * +0x18/+0x1C/+0x20 and a float into +0x24, clears the block state and registers it
 * through script_command_post_object (type 6, tag 0x14), then stores the advanced cursor. Flag 2
 * re-posts the record's words through field_message_post while the queue handle at +0x08
 * is 0 (diagnostic on the fifth retry) and returns 0 once the block reaches state
 * 2; the other paths return 1.
 */

/*
 * script_cmd_post_type6_tag14: script command: post a type 6 object with tag 0x14.
 *
 * Game: as script_cmd_post_type6_tag12.
 * In: the command flags (1 parse, 2 run, 4 reject a duplicate, 8 finish), the script state (cursor
 *   at +0x1C).
 * Out: 1 when finished or still running, by the flags.
 * Side effects: allocates; posts an object.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s32 script_cmd_post_type6_tag14(u32 flags, ScriptCmdPostParamBlockState *state) {
    u16 flag_bits;
    u8 *cursor;
    ScriptCmdPostType6Tag14Block *block;
    s32 value;

    flag_bits = (u16)flags;

    if (flags & 1) {
        cursor = (u8 *)HOST(state->cursor_1C);
        block = arena_allocate_counted_list0(1, 0x44);
        if (block == 0) {
            debug_print_compiled_out(script_cmd_post_type6_tag14_message1);
        }
        state->block_30 = GUEST(block);
        cursor += 4;

        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7fffffff;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        block->field_18 = (u16)value;

        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7fffffff;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        block->field_1C = value;

        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7fffffff;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        block->field_20 = value;

        block->field_24 = script_eval_expression(&cursor);
        block->field_00 = 0;
        script_command_post_object(state, 6, block->field_18, 0x14,
                    (*(FieldScriptState *)&field_script_state).next_id, block);
        state->cursor_1C = GUEST(cursor);
        skies_quick_door_command(0); /* skies: --quick-doors, the door swings (src/features/quickmove) */
    }

    if (flag_bits & 2) {
        block = (ScriptCmdPostType6Tag14Block *)HOST(state->block_30);
        if (state->field_08 == 0) {
            state->field_08 = field_message_post(state->field_20, state->field_24,
                                          state->field_28, state->field_2C);
            state->count_10++;
            if (state->count_10 == 5) {
                debug_print_compiled_out(script_cmd_post_type6_tag14_message2);
            }
        } else if (block->field_00 == 2) {
            return 0;
        }
    }

    if (flag_bits & 8) {
        return 1;
    }
    return 1;
}

/* --- 0x801FBF90: script command: post a type 6 object with tag 0x13 --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte
 * layout (field_script_runtime_init allocates 0x180 of them in 0x4E00 bytes), so its cursor at
 * +0x1C is a guest address (guest.h), as in script_command_parse's override; the decomp
 * declares the cursor u8 *, which moves every later field on a 64-bit host. The
 * block at +0x30 is a guest address too, and the re-post words at +0x20..+0x2C are
 * the u32 words field_message_post queues (type, identifier, tagged id and the block's
 * guest address, stored by script_command_post_object): the decomp declares them pointers, which
 * on a 64-bit host moves the block past the record's end.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) allocates the 0x44-byte block, skips the command word, decodes
 * three sentinel-aware integers (lbl_8034C1A0 means 0x7FFFFFFF) into
 * +0x18/+0x1C/+0x20 and a float into +0x24, clears the block state and registers it
 * through script_command_post_object (type 6, tag 0x13), then stores the advanced cursor. Flag 2
 * re-posts the record's words through field_message_post while the queue handle at +0x08
 * is 0 (diagnostic on the fifth retry) and returns 0 once the block reaches state
 * 2; the other paths return 1.
 */

/*
 * script_cmd_post_type6_tag13: script command: post a type 6 object with tag 0x13.
 *
 * Game: as script_cmd_post_type6_tag12.
 * In: the command flags (1 parse, 2 run, 4 reject a duplicate, 8 finish), the script state (cursor
 *   at +0x1C).
 * Out: 1 when finished or still running, by the flags.
 * Side effects: allocates; posts an object.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s32 script_cmd_post_type6_tag13(u32 flags, ScriptCmdPostType6Tag13State *state) {
    u16 flag_bits;
    ScriptCmdPostType6Tag13Block *block;
    u8 *cursor;
    s32 value;

    flag_bits = (u16)flags;

    if (flags & 1) {
        cursor = (u8 *)HOST(state->cursor);
        block = arena_allocate_counted_list0(1, 0x44);
        if (block == 0) {
            debug_print_compiled_out(script_cmd_post_type6_tag13_message1);
        }
        state->block = GUEST(block);

        cursor += 4;
        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7fffffff;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        block->identifier = (u16)value;

        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7fffffff;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        block->field_1C = value;

        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7fffffff;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        block->field_20 = value;
        block->field_24 = script_eval_expression(&cursor);
        block->state = 0;
        script_command_post_object(state, 6, block->identifier, 0x13,
                    (*(FieldScriptState *)&field_script_state).next_id, block);
        state->cursor = GUEST(cursor);
    }

    if (flag_bits & 2) {
        block = (ScriptCmdPostType6Tag13Block *)HOST(state->block);
        if (state->handle == 0) {
            state->handle = field_message_post(state->handle_arg0, state->handle_arg1,
                                        state->handle_arg2, state->handle_arg3);
            state->retry_count++;
            if (state->retry_count == 5) {
                debug_print_compiled_out(script_cmd_post_type6_tag13_message2);
            }
        } else if (block->state == 2) {
            return 0;
        }
    }

    if (flag_bits & 8) {
        return 1;
    }
    return 1;
}

/* --- 0x801FC184: script command: post a type 6 object with a position, tag 0x0B --- */

/*
 * Departure from the decomp: the task record keeps its retail
 * 0x34-byte layout (field_script_runtime_init allocates 0x180 of them in 0x4E00 bytes), so its
 * cursor at +0x1C is a guest address (guest.h), as in script_command_parse's override; the
 * decomp casts the u32 to a pointer, which truncates a host address. The block at
 * +0x30 is a guest address too, and the re-post words at +0x20..+0x2C are the u32
 * words field_message_post queues (type, identifier, tagged id and the block's guest
 * address, stored by script_command_post_object): the decomp declares them pointers, which on a
 * 64-bit host moves the block past the record's end.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) allocates the 0x44-byte block and decodes the optional
 * identifier, three floats (+0x1C..+0x24), three sentinel-aware integers
 * (+0x28..+0x30) and a float (+0x34), then stores the advanced cursor. Flag 4 with
 * an existing field_record_find_first(6, id) entry frees the block and returns 0; otherwise the
 * block registers through script_command_post_object (type 6, tag 0xB). Flag 2 re-posts the
 * record's words through field_message_post while the queue handle at +0x08 is 0
 * (diagnostic on the fifth retry) and returns 0 once the block reaches state 2; the
 * other paths return 1.
 */

/*
 * script_cmd_post_type6_tag0b: script command: post a type 6 object with a position, tag 0x0B.
 *
 * Game: reads an id, a position, three integers and a float, may reject a duplicate id, and posts
 *   the block.
 * In: the command flags (1 parse, 2 run, 4 reject a duplicate, 8 finish), the script state (cursor
 *   at +0x1C).
 * Out: 1 when finished or still running, by the flags.
 * Side effects: allocates; posts an object.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s32 script_cmd_post_type6_tag0b(u32 flags, ScriptCmdPostType6Tag13State *state) {
    u16 flag_bits;
    ScriptCmdPostType6Tag0bBlock *block;
    u8 *cursor;
    s32 value;

    flag_bits = (u16)flags;

    if (flags & 1) {
        cursor = (u8 *)HOST(state->cursor);
        cursor += 4;
        block = arena_allocate_counted_list0(1, 0x44);
        if (block == 0) {
            debug_print_compiled_out(script_cmd_post_type6_tag0b_message1);
        }
        state->block = GUEST(block);

        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        block->identifier = (u16)value;

        block->value_1C = script_eval_expression(&cursor);
        block->value_20 = script_eval_expression(&cursor);
        block->value_24 = script_eval_expression(&cursor);

        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        block->value_28 = value;

        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        block->value_2C = value;

        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7FFFFFFF;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        block->value_30 = value;

        block->value_34 = script_eval_expression(&cursor);
        state->cursor = GUEST(cursor);

        if (flag_bits & 4) {
            if (field_record_find_first(6, block->identifier) != 0) {
                arena_free_list0(block);
                return 0;
            }
        }

        block->state = 0;
        script_command_post_object(state, 6, block->identifier, 0xB,
                    (*(FieldScriptState *)&field_script_state).next_id, block);
    }

    if (flag_bits & 2) {
        ScriptCmdPostType6Tag0bBlock *current = (ScriptCmdPostType6Tag0bBlock *)HOST(state->block);

        if (state->handle == 0) {
            state->handle = field_message_post(state->handle_arg0, state->handle_arg1,
                                        state->handle_arg2, state->handle_arg3);
            state->retry_count++;
            if (state->retry_count == 5) {
                debug_print_compiled_out(script_cmd_post_type6_tag0b_message2);
            }
        } else if (current->state == 2) {
            return 0;
        }
    }

    if (flag_bits & 8) {
        return 1;
    }
    return 1;
}

/* --- 0x801FC408: script command: post a type 6 object with a position, tag 0x0A --- */

/*
 * Departure from the decomp: the task record keeps its retail
 * 0x34-byte layout (field_script_runtime_init allocates 0x180 of them in 0x4E00 bytes), so its
 * cursor at +0x1C is a guest address (guest.h), as in script_command_parse's override; the
 * decomp casts the u32 to a pointer, which truncates a host address. The block at
 * +0x30 is a guest address too, and the re-post words at +0x20..+0x2C are the u32
 * words field_message_post queues (type, identifier, tagged id and the block's guest
 * address, stored by script_command_post_object): the decomp declares them pointers, which on a
 * 64-bit host moves the block past the record's end.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) allocates the 0x44-byte block and decodes the optional
 * identifier, three floats (+0x1C..+0x24), three sentinel-aware integers
 * (+0x28..+0x30) and a float (+0x34), then stores the advanced cursor. Flag 4 with
 * an existing field_record_find_first(6, id) entry frees the block and returns 0; otherwise the
 * block registers through script_command_post_object (type 6, tag 0xA). Flag 2 re-posts the
 * record's words through field_message_post while the queue handle at +0x08 is 0
 * (diagnostic on the fifth retry) and returns 0 once the block reaches state 2; the
 * other paths return 1.
 */

/*
 * script_cmd_post_type6_tag0a: script command: post a type 6 object with a position, tag 0x0A.
 *
 * Game: as script_cmd_post_type6_tag0b.
 * In: the command flags (1 parse, 2 run, 4 reject a duplicate, 8 finish), the script state (cursor
 *   at +0x1C).
 * Out: 1 when finished or still running, by the flags.
 * Side effects: allocates; posts an object.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s32 script_cmd_post_type6_tag0a(u32 flags, ScriptCmdMv3RouteState *state) {
    u16 flag_bits;
    ScriptCmdPostType6Tag0aObject *object;
    u8 *cursor;
    s32 value;

    flag_bits = (u16)flags;

    if (flags & 1) {
        cursor = (u8 *)HOST(state->cursor);
        cursor += 4;
        object = arena_allocate_counted_list0(1, 0x44);
        if (object == 0) {
            debug_print_compiled_out(script_cmd_post_type6_tag0a_message1);
        }
        state->object = GUEST(object);

        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7fffffff;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        object->identifier = value;
        object->field_1C = script_eval_expression(&cursor);
        object->field_20 = script_eval_expression(&cursor);
        object->field_24 = script_eval_expression(&cursor);

        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7fffffff;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        object->field_28 = value;

        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7fffffff;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        object->field_2C = value;

        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7fffffff;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        object->field_30 = value;
        object->field_34 = script_eval_expression(&cursor);
        state->cursor = GUEST(cursor);

        if (flag_bits & 4) {
            if (field_record_find_first(6, object->identifier) != 0) {
                arena_free_list0(object);
                return 0;
            }
        }

        object->state = 0;
        script_command_post_object(state, 6, object->identifier, 0xA,
                    field_script_state.next_id, object);
    }

    if (flag_bits & 2) {
        ScriptCmdPostType6Tag0aObject *current = (ScriptCmdPostType6Tag0aObject *)HOST(state->object);

        if (state->handle == 0) {
            state->handle = field_message_post(state->handle_arg0, state->handle_arg1,
                                        state->handle_arg2, state->handle_arg3);
            state->retry_count++;
            if (state->retry_count == 5) {
                debug_print_compiled_out(script_cmd_post_type6_tag0a_message2);
            }
        } else if (current->state == 2) {
            return 0;
        }
    }

    if (flag_bits & 8) {
        return 1;
    }

    return 1;
}

/* --- 0x801FC68C: script command: parse a route object --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout (field_script_runtime_init allocates 0x180 of
 * them in 0x4E00 bytes), so its cursor at +0x1C is a guest address (guest.h), as in
 * script_command_parse's override; the decomp casts the u32 to a pointer, which truncates a
 * host address. The route object at +0x30 is a guest address too, and the re-post
 * words at +0x20..+0x2C are the u32 words field_message_post queues (type, identifier,
 * tagged id and the object's guest address, stored by script_command_post_object): the decomp
 * declares them pointers, which on a 64-bit host moves the object past the record's
 * end.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * On parse (flag 1) allocates the 0x44-byte object (diagnostic script_transition_messages+0x460),
 * reads the optional identifier, the entry count and count x 0x30-byte entries
 * (diagnostic +0x478): four floats (+0x0/+0x4/+0x8/+0x18), two optional ints
 * (+0x1C/+0x20), a float (+0x24) and two optional ints (+0x28/+0x2C), with
 * lbl_8034C1B0 in the first three floats replaced by lbl_8034C1DC. Flag 4 with an
 * existing field_record_find_first(6, id) entry frees both buffers and returns 0; otherwise the
 * object registers through script_command_post_object (type 6, tag 7). Flag 2 re-posts while the
 * queue handle is 0 (diagnostic +0x494 on the fifth retry) or, at object state 2,
 * frees the entries and returns 0. Flag 8 frees the entries and returns 1.
 */

s32 script_cmd_parse_route_object(u32 flags, ScriptCmdMv3RouteState *state) {
    u32 offset;
    u16 flag_bits;
    ScriptCmdParseRouteObjectObject *object;
    u8 *entries;
    u32 i;
    char *messages;
    u8 *cursor;
    s32 value;

    flag_bits = (u16)flags;
    messages = script_transition_messages;

    if (flags & 1) {
        cursor = (u8 *)HOST(state->cursor);
        cursor += 4;
        object = arena_allocate_counted_list0(1, 0x44);
        if (object == 0) {
            debug_print_compiled_out(messages + 0x460);
        }
        state->object = GUEST(object);

        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7fffffff;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        object->identifier = value;
        {
            u32 *word = (u32 *)cursor;

            cursor += 4;
            object->count = *word;
        }
        entries = arena_allocate_counted_list0(1, object->count * 0x30);
        if (entries == 0) {
            debug_print_compiled_out(messages + 0x478);
        }
        object->entries = entries;

        for (i = 0, offset = 0; i < object->count; offset += 0x30, i++) {
            *(f32 *)(object->entries + offset) = script_eval_expression(&cursor);
            *(f32 *)(object->entries + offset + 0x4) = script_eval_expression(&cursor);
            *(f32 *)(object->entries + offset + 0x8) = script_eval_expression(&cursor);
            *(f32 *)(object->entries + offset + 0x18) = script_eval_expression(&cursor);

            if (3.4028235e38f == *(f32 *)cursor) {
                cursor += 4;
                value = 0x7fffffff;
            } else {
                value = ppc_fctiwz(script_eval_expression(&cursor));
            }
            *(s32 *)(object->entries + offset + 0x1C) = value;

            if (3.4028235e38f == *(f32 *)cursor) {
                cursor += 4;
                value = 0x7fffffff;
            } else {
                value = ppc_fctiwz(script_eval_expression(&cursor));
            }
            *(s32 *)(object->entries + offset + 0x20) = value;
            *(f32 *)(object->entries + offset + 0x24) = script_eval_expression(&cursor);

            if (3.4028235e38f == *(f32 *)cursor) {
                cursor += 4;
                value = 0x7fffffff;
            } else {
                value = ppc_fctiwz(script_eval_expression(&cursor));
            }
            *(s32 *)(object->entries + offset + 0x28) = value;

            if (3.4028235e38f == *(f32 *)cursor) {
                cursor += 4;
                value = 0x7fffffff;
            } else {
                value = ppc_fctiwz(script_eval_expression(&cursor));
            }
            *(s32 *)(object->entries + offset + 0x2C) = value;

            if (0.0f == *(f32 *)(object->entries + offset)) {
                *(f32 *)(object->entries + offset) = 1e-5f;
            }
            if (0.0f == *(f32 *)(object->entries + offset + 0x4)) {
                *(f32 *)(object->entries + offset + 0x4) = 1e-5f;
            }
            if (0.0f == *(f32 *)(object->entries + offset + 0x8)) {
                *(f32 *)(object->entries + offset + 0x8) = 1e-5f;
            }
        }
        state->cursor = GUEST(cursor);

        if (flag_bits & 4) {
            if (field_record_find_first(6, object->identifier) != 0) {
                if (entries != 0) {
                    arena_free_list0(entries);
                }
                if (object != 0) {
                    arena_free_list0(object);
                }
                return 0;
            }
        }

        object->state = 0;
        script_command_post_object(state, 6, object->identifier, 7, field_script_state.next_id, object);
    }

    if (flag_bits & 2) {
        ScriptCmdParseRouteObjectObject *current = (ScriptCmdParseRouteObjectObject *)HOST(state->object);

        if (state->handle == 0) {
            state->handle = field_message_post(state->handle_arg0, state->handle_arg1,
                                        state->handle_arg2, state->handle_arg3);
            state->retry_count++;
            if (state->retry_count == 5) {
                debug_print_compiled_out(messages + 0x494);
            }
        } else if (current->state == 2) {
            if (current->entries != 0) {
                arena_free_list0(current->entries);
                current->entries = 0;
            }
            return 0;
        }
    }

    if (flag_bits & 8) {
        ScriptCmdParseRouteObjectObject *current = (ScriptCmdParseRouteObjectObject *)HOST(state->object);

        if (current->entries != 0) {
            arena_free_list0(current->entries);
            current->entries = 0;
        }
        return 1;
    }

    return 1;
}

/* --- 0x801FCAAC: script command: lay a path onto an actor (tag 6) --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout
 * (field_script_runtime_init allocates 0x180 of them in 0x4E00 bytes), so its cursor at +0x1C is
 * a guest address (guest.h), as in script_command_parse's override; the decomp casts the u32
 * to a pointer, which truncates a host address. The route object at +0x30 is a
 * guest address too, and the re-post words at +0x20..+0x2C are the u32 words
 * field_message_post queues (type, identifier, tagged id and the object's guest address,
 * stored by script_command_post_object): the decomp declares them pointers, which on a 64-bit host
 * moves the object past the record's end.
 * The actor (a 0x270-byte payload) keeps its retail layout (Decision 0009), so its
 * script state slot (+0x1D8) and the state's target (+0x08) hold guest addresses,
 * read through HOST(); the task field_index_spawned_object returns keeps its actor in slot 0, at
 * host +0x28 (task.h), where the declaration puts it.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * On parse (flag 1) allocates the 0x44-byte route object, reads the optional
 * identifier, the entry count and count x 0x30-byte entries (four floats, optional
 * ints, a float; lbl_8034C1B0 in the first three floats becomes lbl_8034C1DC), then
 * resolves the actor (identifier 0xFFFF: player_actor, else the field_index_spawned_object
 * record's +0x24 actor). When the actor has a +0x1D8 node it projects the entries
 * onto the node's target (or the actor) with script_path_snap_ground, builds the path with
 * spline_path_build_twin and restores the entry heights and the target position. Flag 4 with
 * an existing field_record_find_first(6, id) entry frees both buffers and returns 0; otherwise
 * the object registers through script_command_post_object (type 6, tag 6). Flag 2 re-posts while
 * the queue handle is 0 (diagnostic on the fifth retry) or, at object state 2,
 * releases the path (spline_path_free) and the entries and returns 0. Flag 8 releases
 * them and returns 1.
 */

/*
 * script_cmd_route_path_tag6: script command: lay a path onto an actor (tag 6).
 *
 * Game: as script_cmd_route_path_tag17, building with spline_path_build_twin and posting tag 6.
 * In: the command flags (1 parse, 2 run, 4 reject a duplicate, 8 finish), the script state (cursor
 *   at +0x1C).
 * Out: 1 when finished or still running, by the flags.
 * Side effects: allocates; posts an object.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
s32 script_cmd_route_path_tag6(u32 flags, ScriptCmdMv3RouteState *state) {
    u32 offset;
    u16 flag_bits;
    ScriptCmdMv3RouteObject *object;
    u8 *entries;
    u32 i;
    char *messages;
    u8 *cursor;
    s32 value;
    ScriptCmdMv3RouteRecord *lookup;
    ScriptCmdRoutePathTag17Node *node;
    FieldActor *actor;
    s32 k;
    f32 *heights;
    FieldActor *target;
    f32 saved_x;
    f32 saved_y;
    f32 saved_z;

    flag_bits = (u16)flags;
    messages = script_transition_messages;

    if (flags & 1) {
        cursor = (u8 *)HOST(state->cursor);
        cursor += 4;
        object = arena_allocate_counted_list0(1, 0x44);
        if (object == 0) {
            debug_print_compiled_out(messages + 0x4B4);
        }
        state->object = GUEST(object);

        if (3.4028235e38f == *(f32 *)cursor) {
            cursor += 4;
            value = 0x7fffffff;
        } else {
            value = ppc_fctiwz(script_eval_expression(&cursor));
        }
        object->identifier = value;
        {
            u32 *word = (u32 *)cursor;

            cursor += 4;
            object->count = *word;
        }
        object->path_24 = 0;
        entries = arena_allocate_counted_list0(1, object->count * 0x30);
        if (entries == 0) {
            debug_print_compiled_out(messages + 0x4CC);
        }
        object->entries = entries;

        for (i = 0, offset = 0; i < object->count; offset += 0x30, i++) {
            *(f32 *)(object->entries + offset) = script_eval_expression(&cursor);
            *(f32 *)(object->entries + offset + 0x4) = script_eval_expression(&cursor);
            *(f32 *)(object->entries + offset + 0x8) = script_eval_expression(&cursor);
            *(f32 *)(object->entries + offset + 0x18) = script_eval_expression(&cursor);

            if (3.4028235e38f == *(f32 *)cursor) {
                cursor += 4;
                value = 0x7fffffff;
            } else {
                value = ppc_fctiwz(script_eval_expression(&cursor));
            }
            *(s32 *)(object->entries + offset + 0x1C) = value;

            if (3.4028235e38f == *(f32 *)cursor) {
                cursor += 4;
                value = 0x7fffffff;
            } else {
                value = ppc_fctiwz(script_eval_expression(&cursor));
            }
            *(s32 *)(object->entries + offset + 0x20) = value;
            *(f32 *)(object->entries + offset + 0x24) = script_eval_expression(&cursor);

            if (3.4028235e38f == *(f32 *)cursor) {
                cursor += 4;
                value = 0x7fffffff;
            } else {
                value = ppc_fctiwz(script_eval_expression(&cursor));
            }
            *(s32 *)(object->entries + offset + 0x28) = value;

            if (3.4028235e38f == *(f32 *)cursor) {
                cursor += 4;
                value = 0x7fffffff;
            } else {
                value = ppc_fctiwz(script_eval_expression(&cursor));
            }
            *(s32 *)(object->entries + offset + 0x2C) = value;

            if (0.0f == *(f32 *)(object->entries + offset)) {
                *(f32 *)(object->entries + offset) = 1e-5f;
            }
            if (0.0f == *(f32 *)(object->entries + offset + 0x4)) {
                *(f32 *)(object->entries + offset + 0x4) = 1e-5f;
            }
            if (0.0f == *(f32 *)(object->entries + offset + 0x8)) {
                *(f32 *)(object->entries + offset + 0x8) = 1e-5f;
            }
        }
        state->cursor = GUEST(cursor);

        if (object->identifier == 0xFFFF) {
            actor = player_actor;
        } else {
            lookup = field_index_spawned_object(object->identifier);
            actor = lookup->actor_24;
        }
        node = (ScriptCmdRoutePathTag17Node *)HOST(actor->node_1D8);
        if (node != 0) {
            target = (FieldActor *)HOST(node->target_08);
            if (target == 0) {
                target = (FieldActor *)actor;
            }
            saved_x = target->position.x;
            saved_y = target->position.y;
            saved_z = target->position.z;
            heights = arena_allocate_counted_list0(1, object->count * 4);
            for (k = 0; k < object->count; k++) {
                heights[k] = *(f32 *)(object->entries + k * 0x30 + 0x4);
            }
            script_path_snap_ground(object->count, object->entries, target);
            object->path_24 = spline_path_build_twin(object->count, object->entries, &target->position.x);
            for (i = 0; i < object->count; i++) {
                *(f32 *)(object->entries + i * 0x30 + 0x4) = heights[i];
            }
            if (heights != 0) {
                arena_free_list0(heights);
            }
            target->position.x = saved_x;
            target->position.y = saved_y;
            target->position.z = saved_z;
        }

        if (flag_bits & 4) {
            if (field_record_find_first(6, object->identifier) != 0) {
                arena_free_list0(entries);
                arena_free_list0(object);
                return 0;
            }
        }

        object->state = 0;
        script_command_post_object(state, 6, object->identifier, 6, field_script_state.next_id, object);
    }

    if (flag_bits & 2) {
        ScriptCmdMv3RouteObject *current = (ScriptCmdMv3RouteObject *)HOST(state->object);

        if (state->handle == 0) {
            state->handle = field_message_post(state->handle_arg0, state->handle_arg1,
                                        state->handle_arg2, state->handle_arg3);
            state->retry_count++;
            if (state->retry_count == 5) {
                debug_print_compiled_out(messages + 0x4E8);
            }
        } else if (current->state == 2) {
            spline_path_free(current->path_24);
            if (current->entries != 0) {
                arena_free_list0(current->entries);
                current->entries = 0;
            }
            return 0;
        }
    }

    if (flag_bits & 8) {
        ScriptCmdMv3RouteObject *current = (ScriptCmdMv3RouteObject *)HOST(state->object);

        if (current->path_24 != 0) {
            spline_path_free(current->path_24);
        }
        if (current->entries != 0) {
            arena_free_list0(current->entries);
            current->entries = 0;
        }
        return 1;
    }

    return 1;
}
