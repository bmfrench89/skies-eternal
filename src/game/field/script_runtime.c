/*
 * script_runtime: the field script runtime's per-frame tick and the shared effect intensity..
 */

#include "guest.h"
#include "vec3f.h"
#include "field_script_state.h"
#include "script_data.h"

typedef unsigned char u8;
typedef signed short s16;
typedef signed int s32;
typedef float f32;
typedef unsigned int u32;
typedef unsigned short u16;

typedef struct Record {
    s32 active, flags;
    u32 field08;
    GuestPtr link;
    s16 index;
    u16 field12;
    u32 field14, type;
    GuestPtr cursor;
    u32 resource, identifier, resource2, field2c;
    GuestPtr object;
} Record;

typedef struct Pending {
    s32 ticks;
    GuestPtr cursor;
} Pending;

typedef struct Entry {
    u32 offset;
    char name[16];
} Entry;

typedef struct Global {
    GuestPtr base;
    GuestPtr cursor;
    s16 field08, count;
    u32 field0c;
    GuestPtr records;
    GuestPtr pending;
    u8 pad18[0x808];
    GuestPtr entries;
    u32 entryCount;
    s32 handle, mode;
    f32 amount;
    s32 integer;
    u8 pad838[0x410];
    u8 enabled0, enabled1, modeByte, timer, extra;
    u8 padc4d[0xb53];
    u32 packed0, packed1;
    u8 pad17a8[0xd2];
    s16 wait;
    u8 pad187c[0x80];
    Vec3f position;
    u8 context[8];
    s32 sceneValue;
} Global;

typedef struct Descriptor {
    s32 flags;
    u16 kind;
    u8 pad_06[2];
    s16 (*decode)(s32, Record *);
} Descriptor;

typedef struct SceneInput {
    s16 id, type;
    u8 pad04[0x24];
    s32 field28;
    f32 value;
    u8 pad30[0x10];
} SceneInput;

typedef struct ScriptEntry { u32 packedOffset; char name[16]; } ScriptEntry;

typedef struct ScriptPair { s32 field_00; s32 field_04; } ScriptPair;

typedef struct ScriptGlobal {
    GuestPtr base;
    GuestPtr selected;
    u16 field_0008;
    u16 field_000A;
    u8 pad_000C[0xC];
    ScriptPair slots[0x100];
    u32 fallback;
    u8 pad_081C[0x4];
    GuestPtr entries;
    u32 entryCount;
    s32 handle;
    s32 field_082C;
    f32 field_0830;
    s32 field_0834;
    u8 pad_0838[0x10];
    u8 buffer_0848[0x400];
    u8 field_0C48;
    u8 field_0C49;
    u8 field_0C4A;
    u8 field_0C4B;
    u8 field_0C4C;
    u8 pad_0C4D[0xF];
    u32 field_0C5C;
    u8 pad_0C60[0x8];
    u32 field_0C68;
    u32 field_0C6C;
    u32 field_0C70;
    u32 field_0C74;
    u32 field_0C78;
    u32 field_0C7C;
    u32 field_0C80;
    u8 pad_0C84[0x828];
    u32 field_14AC;
    u32 field_14B0;
    u32 field_14B4;
    u32 field_14B8;
    u32 field_14BC;
    u32 field_14C0;
    u32 field_14C4;
    u8 pad_14C8[0xA4];
    u32 field_156C;
    u8 pad_1570[0x60];
    u32 field_15D0;
    u8 pad_15D4[0x2A0];
    u32 field_1874;
    u8 pad_1878[0x2];
    s16 field_187A;
} ScriptGlobal;

_Static_assert(sizeof(Record) == 0x34, "a task record is 0x34 bytes");
_Static_assert(sizeof(Pending) == 8, "a lazy entry is 8 bytes");
_Static_assert(sizeof(Entry) == 0x14, "an entry is 0x14 bytes");
_Static_assert(sizeof(Global) == 0x1914, "the scene value is field_script_state+0x1910");
_Static_assert(sizeof(ScriptEntry) == 0x14, "an entry is 0x14 bytes");
_Static_assert(sizeof(ScriptGlobal) == 0x187C, "the return depth is field_script_state+0x187A");

extern const char script_record_free_message[];
extern const char field_script_runtime_reset_message[];
extern Descriptor script_opcode_table[];
extern FieldScriptState field_script_state;
extern struct { u8 pad[0x4e]; u8 bytes[8]; } script_byte_variables;
extern struct { u8 pad[0x88]; u32 flags; } event_flag_bits;
extern struct { u8 pad[0x50]; f32 value; } live_camera;
extern s32 save_requested;
extern s32 field_menu_open;
extern void* active_pad_index;
extern s32 reset_in_progress;
extern const char script_loop_entry_name[];
extern const char script_start_entry_name[5];

extern s32 camera_kind_current(void);
extern void actor_pose_cache_clear(void);
extern void screen_transition_reset(void);
extern void field_record_remove(u32, u32, u32);
extern void rumble_stop_and_clear(s32 handle);
extern void rumble_apply_packet(s32, void *);
extern s32 rumble_channel_available(s32 handle);
extern void debug_print_compiled_out(const char *, ...);
extern void arena_free_list0(void *);
extern void script_camera_path_free(void);
extern void script_camera_path_advance(void);
extern void event_flags_count_set(void);
extern s32 script_command_parse(GuestPtr *, s32);
extern void script_light_tracks_step(void);
extern void script_rumble_advance(void);
extern s32 camera_submit_request(Vec3f *, void *, const SceneInput *);
extern s32 fn_8025EF88(const char *, const char *);
extern void *memset(void *destination, s32 value, u32 size);
extern s32 strlen(const char *);

void effect_intensity_start(int mode_wide, f32 amount);
int rumble_default_channel(void);
void script_rumble_state_reset(void);
void field_script_runtime_tick(void);
void field_script_runtime_reset(void);

/* --- 0x80211EB0: start or update the shared effect-intensity state in field_script_state (ticked by field_script_runtime_tick) --- */

/* Start or update the shared effect-intensity state in field_script_state (ticked by
 * field_script_runtime_tick): mode 1 quantises the amount to 1..7 (or keeps a sub-one amount
 * with a fixed magnitude byte), mode 2 stores the decay length. */
void effect_intensity_start(int mode_wide, f32 amount)
{ s16 mode = (s16)mode_wide; /* skies: narrowed on entry, as on PowerPC */
    s32 handle;

    if (rumble_channel_available((*(s32 *)&active_pad_index)) != 0) {
        handle = (*(s32 *)&active_pad_index);
    } else {
        handle = -1;
    }
    field_script_state.handle = handle;

    /* Mode 3 (script_rumble_advance keyframe sequence) is not overridden by mode 1. */
    if (field_script_state.mode == 3 && mode == 1) {
        return;
    }

    field_script_state.mode = mode;
    if (mode == 1) {
        /* Byte +0xC4B; its consumer is not identified. */
        field_script_state.timer = 30;
        if (amount >= 7.0f) {
            field_script_state.amount = 7.0f;
        } else if (amount >= 6.0f) {
            field_script_state.amount = 6.0f;
        } else if (amount >= 5.0f) {
            field_script_state.amount = 5.0f;
        } else if (amount >= 4.0f) {
            field_script_state.amount = 4.0f;
        } else if (amount >= 3.0f) {
            field_script_state.amount = 3.0f;
        } else if (amount >= 2.0f) {
            field_script_state.amount = 2.0f;
        } else if (amount >= 1.0f) {
            field_script_state.amount = 1.0f;
        } else if (amount >= 0.5f) {
            field_script_state.amount = amount;
            /* 0.5 <= amount < 1: raw amount, magnitude byte 7. */
            field_script_state.mode_byte = 7;
            field_script_state.timer = 59;
        } else {
            field_script_state.amount = amount;
            field_script_state.mode_byte = 1;
            field_script_state.timer = 59;
        }
    } else if (mode == 2) {
        /* Mode 2: number of ticks over which field_script_runtime_tick decays the amount. */
        field_script_state.integer = (s32)amount;
    }
}

/* --- 0x80212050: the default rumble channel, or -1 --- */

/* Return active_pad_index when rumble_channel_available accepts it, otherwise -1. rumble_channel_available only
 * accepts 0, so the result is 0 or -1 in practice. */
/*
 * rumble_default_channel: the default rumble channel, or -1.
 *
 * Game: returns active_pad_index when rumble_channel_available accepts it (only channel 0 in
 *   practice).
 * In: none.
 * Out: the channel or -1.
 * Side effects: none.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
int rumble_default_channel(void) {
    int result = ((int (*)(void *))rumble_channel_available)(active_pad_index);
    int output = -1;
    if (result != 0) {
        output = (int)(__UINTPTR_TYPE__)active_pad_index;
    }
    return output;
}

/* --- 0x80212084: reset the scripts' rumble state --- */

/*
 * script_rumble_state_reset: reset the scripts' rumble state.
 *
 * Game: when a scripted scene is torn down: picks the rumble channel, clears the 0x400-byte rumble
 *   buffer and the counters in field_script_state (+0x82C..+0xC4C), stops the motor and enables the two
 *   switches.
 * In: none.
 * Out: none.
 * Side effects: writes the rumble state; rumble_stop_and_clear.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void script_rumble_state_reset(void)
{
    FieldScriptState *global;
    s32 handle;

    if (rumble_channel_available((*(s32 *)&active_pad_index)) != 0) {
        handle = (*(s32 *)&active_pad_index);
    } else {
        handle = -1;
    }
    global = &(*(FieldScriptState *)&field_script_state);
    global->handle = handle;
    memset(global->buffer, 0, 0x400);
    rumble_stop_and_clear(global->handle);
    (*(FieldScriptState *)&field_script_state).amount = (*(FieldScriptState *)&field_script_state).mode = 0;
    (*(FieldScriptState *)&field_script_state).integer = 0;
    (*(FieldScriptState *)&field_script_state).enabled = 1;
    (*(FieldScriptState *)&field_script_state).enabled_C49 = 1;
    (*(FieldScriptState *)&field_script_state).extra = 0;
    (*(FieldScriptState *)&field_script_state).timer = 0;
    (*(FieldScriptState *)&field_script_state).mode_byte = 0;
}

/* --- 0x80212130: field script runtime tick --- */

/*
 * Departure from the decomp: the field engine's state field_script_state keeps its retail 0x1920-byte layout,
 * since 173 units read it at retail offsets (config/data_layouts.json), so the script
 * image at +0x00, the current cursor at +0x04, the task records at +0x10, the lazy
 * buffer at +0x14 and the entry table at +0x820 hold guest addresses (guest.h)
 * instead of pointers that would move every later field on a 64-bit host. The task
 * records (0x180 x 0x34 bytes in field_script_runtime_init's 0x4E00) and lazy entries (0x180 x 8
 * in 0xC00) keep their retail layout, so their link, cursor and object words are
 * guest addresses too, and script_command_parse takes the address of a 4-byte cursor slot.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * Skips the frame while any of the three pause flags is set. Otherwise it advances
 * the camera path (script_camera_path_advance); at the end-of-script word with an empty return
 * stack it jumps the cursor to the entry named script_loop_entry_name. When no blocking task is active
 * it parses the next commands (script_command_parse). It counts down the lazy buffer and
 * parses each entry whose delay ran out, runs every active task's per-frame message
 * 2 and releases the tasks that answer 0, refreshes the pad channel handle and runs
 * the rumble modes (fade by amount or time, the keyed sequence script_rumble_advance, stop).
 * It copies the two packed words into script_byte_variables+0x4E, ticks the tracks
 * (script_light_tracks_step) and feeds the scene value and camera position to camera_submit_request.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

static inline u32 *FindEntry(const char *name)
{
    s32 nameLength;
    u32 byteOffset;
    u32 index;
    if (name == 0)
        return 0;
    nameLength = strlen(name);
    index = 0;
    byteOffset = index;
    while (index < (*(Global *)&field_script_state).entryCount) {
        if (fn_8025EF88(name, (char *)HOST((*(Global *)&field_script_state).entries) + byteOffset + 4) == 0) {
            s32 entryLength = strlen((char *)HOST((*(Global *)&field_script_state).entries) + byteOffset + 4);
            if (entryLength == nameLength)
                return (u32 *)((u8 *)HOST((*(Global *)&field_script_state).base) + (((Entry *)HOST((*(Global *)&field_script_state).entries))[index].offset & 0xfffffffc));
        }
        byteOffset += sizeof(Entry);
        index++;
    }
    return 0;
}
static inline void RemoveRecord(int index_wide)
{
    u16 index = (u16)index_wide; /* skies: narrowed on entry, as on PowerPC */
    if (index < 0x100) {
        Record *record = &((Record *)HOST((*(Global *)&field_script_state).records))[index];
        if (record->resource != 0 || record->resource2 != 0) {
            field_record_remove(record->resource, record->identifier, record->resource2);
            record->resource2 = 0;
            record->resource = 0;
        }
        record->active = 0;
        if (record->object != 0) {
            arena_free_list0(HOST(record->object));
            record->object = 0;
        }
        if ((*(Global *)&field_script_state).count >= 1)
            (*(Global *)&field_script_state).count--;
    } else
        debug_print_compiled_out(script_record_free_message, index);
}
static inline void AdvanceIfReady(GuestPtr *cursor)
{
    Record *record = (Record *)HOST((*(Global *)&field_script_state).records);
    s32 i;
    for (i = 0; i < 0x180; record++, i++) {
        if (record->flags == 0 && record->active != 0)
            return;
    }
    script_command_parse(cursor, 0);
}
static inline s32 IsDefaultScene(s32 scene)
{
    s32 result = 1;
    if (!((u8)(scene + 1) <= 1))
        result = 0;
    return result;
}
static inline s32 CurrentHandle(void)
{
    s32 result = rumble_channel_available((*(s32 *)&active_pad_index));
    s32 output = -1;
    if (result != 0)
        output = (*(s32 *)&active_pad_index);
    return output;
}
static inline void DecodeRecords(void)
{
    s32 i;
    for (i = 0; i < 0x180; i++) {
        Record *record = &((Record *)HOST((*(Global *)&field_script_state).records))[i];
        if (record->active != 0) {
            /* skies: a command of the port's own can run on too (skies_script_descriptor, script_data.h) */
            const Descriptor *descriptor = (const Descriptor *)skies_script_descriptor(record->type);
            if (descriptor == 0) {
                descriptor = &script_opcode_table[record->type];
            }
            if (descriptor->decode(2, record) == 0)
                RemoveRecord((u16)i);
        }
    }
}
static inline void TickPending(void)
{
    s32 i;
    u32 offset;
    for (i = 0, offset = 0; i < 0x180; i++, offset += sizeof(Pending)) {
        if (((Pending *)((u8 *)HOST((*(Global *)&field_script_state).pending) + offset))->cursor != 0) {
            if (((Pending *)((u8 *)HOST((*(Global *)&field_script_state).pending) + offset))->ticks == 0) {
                script_command_parse((GuestPtr *)((u8 *)HOST((*(Global *)&field_script_state).pending) + offset + 4), 1);
                ((Pending *)((u8 *)HOST((*(Global *)&field_script_state).pending) + offset))->cursor = 0;
            }
            ((Pending *)((u8 *)HOST((*(Global *)&field_script_state).pending) + offset))->ticks--;
        }
    }
}
/*
 * field_script_runtime_tick: the field script runtime's per-frame tick.
 *
 * Game: runs the field's event scripts every frame: parsing commands, the running script
 *   tasks, the delayed commands, the controller rumble and the camera path.
 * In: none (the runtime state field_script_state, retail layout; its three pause flags).
 * Out: nothing.
 * Side effects: advances the camera path (script_camera_path_advance); parses commands (script_command_parse); runs
 *   each active task's message 2 and releases those answering 0; runs rumble modes; copies two
 *   packed words into script_byte_variables + 0x4E; ticks tracks (script_light_tracks_step); feeds camera_submit_request.
 * Confirmed: ran the script `if` on script_request_queue's malformed record and faulted reading address 4
 *   at the first discovery (PR #71, the development notes). Inferred to run on every field
 *   route.
 */
void field_script_runtime_tick(void)
{
    u32 *entry;
    SceneInput input;
    if (field_menu_open == 1 || save_requested == 1 || reset_in_progress == 1)
        return;
    script_camera_path_advance();
    if (*(u32 *)HOST((*(Global *)&field_script_state).cursor) == 12 && (*(Global *)&field_script_state).wait == 0) {
        entry = FindEntry(script_loop_entry_name);
        if (entry != 0)
            (*(Global *)&field_script_state).cursor = GUEST(entry);
    }
    AdvanceIfReady(&(*(Global *)&field_script_state).cursor);
    TickPending();
    DecodeRecords();
    (*(Global *)&field_script_state).handle = CurrentHandle();
    if (event_flag_bits.flags & 0x10) {
        switch ((*(Global *)&field_script_state).mode) {
        case 0:
            break;
        case 1:
            if ((*(Global *)&field_script_state).amount < 1.0f)
                (*(Global *)&field_script_state).modeByte *= -1;
            else
                (*(Global *)&field_script_state).modeByte = (s32)(*(Global *)&field_script_state).amount;
            rumble_apply_packet((*(Global *)&field_script_state).handle, &(*(Global *)&field_script_state).enabled0);
            break;
        case 2:
            if ((f32)(*(Global *)&field_script_state).integer <= 0.01f)
                (*(Global *)&field_script_state).mode = 4;
            else {
                (*(Global *)&field_script_state).amount -= (*(Global *)&field_script_state).amount * (1.0f / (f32)(*(Global *)&field_script_state).integer);
                (*(Global *)&field_script_state).modeByte = (s32)(*(Global *)&field_script_state).amount;
                rumble_apply_packet((*(Global *)&field_script_state).handle, &(*(Global *)&field_script_state).enabled0);
                if ((*(Global *)&field_script_state).amount < 0.1f)
                    (*(Global *)&field_script_state).mode = 4;
            }
            break;
        case 3:
            script_rumble_advance();
            break;
        case 4:
            rumble_stop_and_clear((*(Global *)&field_script_state).handle);
            (*(Global *)&field_script_state).mode = 0;
            break;
        }
    }
    {
        u32 a = (*(Global *)&field_script_state).packed0;
        u8 *bytes = script_byte_variables.bytes;
        bytes[0] = a;
        bytes[1] = a >> 8;
        bytes[2] = a >> 16;
        bytes[3] = a >> 24;
        bytes[4] = (*(Global *)&field_script_state).packed1;
        bytes[5] = (*(Global *)&field_script_state).packed1 >> 8;
        bytes[6] = (*(Global *)&field_script_state).packed1 >> 16;
        bytes[7] = (*(Global *)&field_script_state).packed1 >> 24;
    }
    script_light_tracks_step();
    {
        s32 scene = camera_kind_current();
        input.value = live_camera.value;
        input.type = 2;
        input.id = IsDefaultScene(scene) ? 2 : 5;
    }
    input.field28 = (*(Global *)&field_script_state).sceneValue;
    camera_submit_request(&(*(Global *)&field_script_state).position, (*(Global *)&field_script_state).context, &input);
}

/* --- 0x802126C8: reset the field script runtime for a new scene --- */

/*
 * Departure from the decomp: the field engine's state field_script_state keeps its retail 0x1920-byte layout,
 * since 173 units read it at retail offsets (config/data_layouts.json), so the script
 * image at +0x00, the current cursor at +0x04 and the entry table at +0x820 hold
 * guest addresses (guest.h) instead of pointers that would move every later field on
 * a 64-bit host. The cursor falls back to the end-of-script word at +0x818, whose
 * guest address is its retail address, and script_command_parse takes the address of the
 * 4-byte cursor slot.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * Runs the three subsystem resets (actor_pose_cache_clear, screen_transition_reset, event_flags_count_set), clears the
 * script counters and sets the pad channel handle (active_pad_index when rumble_channel_available
 * accepts it, else -1) twice, as retail does. It clears the rumble keys and stops the
 * motor, resets the rumble and message state, frees the camera path (script_camera_path_free),
 * clears the track and timer words, resets the two masks and script_byte_variables+0x11 and
 * clears the 256 variable pairs. It then points the cursor at the entry named
 * script_start_entry_name (logging field_script_runtime_reset_message when it is missing) and runs its commands up to
 * the end-of-script word (script_command_parse), and leaves the cursor there when an entry
 * named script_loop_entry_name exists, else on the end-of-script word at +0x818.
 */

static inline void *FieldScriptRuntimeResetFindEntry(const char *name)
{
    s32 nameLength;
    u32 index;

    if (name == 0) {
        return 0;
    }

    nameLength = strlen(name);
    for (index = 0; index < (*(ScriptGlobal *)&field_script_state).entryCount; index++) {
        if (fn_8025EF88(name, ((ScriptEntry *)HOST((*(ScriptGlobal *)&field_script_state).entries))[index].name) == 0) {
            s32 entryLength = strlen(((ScriptEntry *)HOST((*(ScriptGlobal *)&field_script_state).entries))[index].name);

            if (entryLength == nameLength) {
                return (u8 *)HOST((*(ScriptGlobal *)&field_script_state).base) +
                       (((ScriptEntry *)HOST((*(ScriptGlobal *)&field_script_state).entries))[index].packedOffset &
                        0xFFFFFFFC);
            }
        }
    }

    return 0;
}

static inline u32 *SkipToMarker(GuestPtr *cursor)
{
    u32 *position;

    for (;;) {
        position = (u32 *)HOST(*cursor);
        if (*position == 0xC && (*(ScriptGlobal *)&field_script_state).field_187A == 0) {
            break;
        }
        script_command_parse(cursor, 1);
    }
    return position;
}

void field_script_runtime_reset(void)
{
    void *resource;
    s32 i;
    s32 handle;

    actor_pose_cache_clear();
    screen_transition_reset();
    event_flags_count_set();

    (*(ScriptGlobal *)&field_script_state).field_0008 = 0;
    (*(ScriptGlobal *)&field_script_state).field_000A = 0;
    (*(ScriptGlobal *)&field_script_state).field_0C5C = 0;

    if (rumble_channel_available((*(s32 *)&active_pad_index)) != 0) {
        handle = (*(s32 *)&active_pad_index);
    } else {
        handle = -1;
    }
    (*(ScriptGlobal *)&field_script_state).handle = handle;

    if (rumble_channel_available((*(s32 *)&active_pad_index)) != 0) {
        handle = (*(s32 *)&active_pad_index);
    } else {
        handle = -1;
    }

    (*(ScriptGlobal *)&field_script_state).handle = handle;
    memset((*(ScriptGlobal *)&field_script_state).buffer_0848, 0, 0x400);
    rumble_stop_and_clear((*(ScriptGlobal *)&field_script_state).handle);

    (*(ScriptGlobal *)&field_script_state).field_0830 = (*(ScriptGlobal *)&field_script_state).field_082C = 0;
    (*(ScriptGlobal *)&field_script_state).field_0834 = 0;
    (*(ScriptGlobal *)&field_script_state).field_0C48 = 1;
    (*(ScriptGlobal *)&field_script_state).field_0C49 = 1;
    (*(ScriptGlobal *)&field_script_state).field_0C4C = 0;
    (*(ScriptGlobal *)&field_script_state).field_0C4B = 0;
    (*(ScriptGlobal *)&field_script_state).field_0C4A = 0;

    script_camera_path_free();

    (*(ScriptGlobal *)&field_script_state).field_0C80 = 0;
    (*(ScriptGlobal *)&field_script_state).field_0C7C = 0;
    (*(ScriptGlobal *)&field_script_state).field_0C78 = 0;
    (*(ScriptGlobal *)&field_script_state).field_0C74 = 0;
    (*(ScriptGlobal *)&field_script_state).field_0C70 = 0;
    (*(ScriptGlobal *)&field_script_state).field_0C6C = 0;
    (*(ScriptGlobal *)&field_script_state).field_0C68 = 0;
    (*(ScriptGlobal *)&field_script_state).field_14C4 = 0;
    (*(ScriptGlobal *)&field_script_state).field_14C0 = 0;
    (*(ScriptGlobal *)&field_script_state).field_14BC = 0;
    (*(ScriptGlobal *)&field_script_state).field_14B8 = 0;
    (*(ScriptGlobal *)&field_script_state).field_14B4 = 0;
    (*(ScriptGlobal *)&field_script_state).field_14B0 = 0;
    (*(ScriptGlobal *)&field_script_state).field_14AC = 0;
    (*(ScriptGlobal *)&field_script_state).field_156C = 0xFFFF;
    (*(ScriptGlobal *)&field_script_state).field_15D0 = 0xFFFE;
    ((u8 *)&script_byte_variables)[0x11] = 0;

    resource = FieldScriptRuntimeResetFindEntry(script_start_entry_name);
    if (resource == 0) {
        debug_print_compiled_out(field_script_runtime_reset_message);
    }

    for (i = 0; i < 0x100; i++) {
        (*(ScriptGlobal *)&field_script_state).slots[i].field_00 = 0;
        (*(ScriptGlobal *)&field_script_state).slots[i].field_04 = 0;
    }
    (*(ScriptGlobal *)&field_script_state).field_1874 = 0;
    (*(ScriptGlobal *)&field_script_state).selected = GUEST(resource);

    resource = SkipToMarker(&(*(ScriptGlobal *)&field_script_state).selected);
    (*(ScriptGlobal *)&field_script_state).selected = GUEST(FieldScriptRuntimeResetFindEntry(script_loop_entry_name) == 0
                                      ? (void *)&(*(ScriptGlobal *)&field_script_state).fallback
                                      : resource);
}
