/*
 * script_tasks: selecting a script entry by name, the script task and its destructor..
 */

#include "guest.h"
#include "field_script_state.h"

typedef unsigned char u8;
typedef signed int s32;
typedef unsigned int u32;
typedef float f32;
typedef signed short s16;
typedef unsigned short u16;
typedef signed char s8;

typedef struct ScriptFadeOverlayDrawGlobal {
    u8 pad_0000[0xC5C];
    s32 enabled;
    u32 flags;
    float value;
} ScriptFadeOverlayDrawGlobal;

typedef struct ScriptFadeQuadDrawRecord {
    f32 first;
    f32 second;
    f32 depth;
    u32 flags;
} ScriptFadeQuadDrawRecord;

typedef struct ScriptEntrySelectNameEntry {
    u32 packedOffset;
    char name[0x10];
} ScriptEntrySelectNameEntry;

typedef struct ScriptEntryTestNumberGlobal {
    GuestPtr base;
    GuestPtr selected;
    u8 pad_0008[0x818];
    GuestPtr entries;
    u32 entryCount;
} ScriptEntryTestNumberGlobal;

typedef struct ScriptObjectPostTag0dObject {
    u32 field_00;
    u8 pad_04[4];
    u16 field_08;
    u8 pad_0A[2];
    u32 field_0C;
    u32 field_10;
    u8 pad_14[4];
    u16 identifier;
    u8 pad_1A[0x2A];
} ScriptObjectPostTag0dObject;

typedef struct ScriptObjectPostTag0dDestination {
    u8 pad_00[8];
    u32 handle;
    GuestPtr object_0C;
    u8 pad_10[0x10];
    u32 type;
    u32 identifier;
    u32 taggedId;
    GuestPtr object_2C;
    GuestPtr object_30;
} ScriptObjectPostTag0dDestination;

typedef struct ScriptSlotObjectPostObject {
    u32 field_00;
    u8 pad_04[4];
    u16 field_08;
    u8 pad_0A[2];
    u32 field_0C;
    u32 field_10;
    u8 pad_14[4];
    u16 identifier;
    u8 pad_1A[2];
    u32 slot;
    u8 pad_20[0x24];
} ScriptSlotObjectPostObject;

typedef struct ScptTaskRecord {
    s32 active;
    u8 pad_04[4];
    s32 mode;
    u8 pad_0C[0x0C];
    u32 callbackIndex;
    u8 pad_1C[4];
    u32 type;
    u32 identifier;
    u32 value;
    u8 pad_2C[4];
    GuestPtr object;
} ScptTaskRecord;

typedef struct ScptTaskCallbackEntry {
    u32 flags;
    u16 kind;
    u8 pad_06[2];
    s16 (*handler)(s32 message, ScptTaskRecord *record);
} ScptTaskCallbackEntry;

typedef struct ScptTaskTarget {
    u8 pad_00[0x168];
    u16 state;
} ScptTaskTarget;

typedef struct ScptTaskLink {
    u8 pad_00[8];
    GuestPtr target;
} ScptTaskLink;

typedef struct ScptEntity {
    u8 pad_00[0x1D8];
    GuestPtr link;
} ScptEntity;

typedef struct ScptTaskLookup {
    u8 pad_00[0x24];
    ScptEntity *entity;
} ScptTaskLookup;

typedef struct ScriptTasksDestroyBulkRecord {
    s32 active;
    u8 pad_04[0x14];
    u32 callbackIndex;
    u8 pad_1C[0x18];
} ScriptTasksDestroyBulkRecord;

typedef struct ScriptTasksDestroyBulkCallbackEntry {
    u32 flags;
    u16 kind;
    u8 pad_06[2];
    void *handler;
} ScriptTasksDestroyBulkCallbackEntry;

typedef struct ScriptTaskDestructByIdRecord {
    s32 active;
    u8 pad_04[0x1C];
    u32 type;
    u32 identifier;
    u32 value;
    u8 pad_2C[4];
    GuestPtr object;
} ScriptTaskDestructByIdRecord;

typedef struct ScriptTasksDestroyKindRecord {
    s32 active;
    u8 pad_04[0x14];
    u32 callbackIndex;
    u8 pad_1C[4];
    u32 type;
    u32 identifier;
    u8 pad_28[0x0C];
} ScriptTasksDestroyKindRecord;

typedef struct ScriptTasksDestroyKindLookup {
    u8 pad_00[0x24];
    void *entity;
} ScriptTasksDestroyKindLookup;

typedef struct ScriptTaskRecordInsertObject {
    u32 field_00;
    u32 recordIndex;
} ScriptTaskRecordInsertObject;

typedef struct ScriptTaskRecordInsertRecord {
    s32 active;
    u32 field_04;
    u32 field_08;
    GuestPtr object;
    u32 field_10;
    u32 recordIndex;
    u32 field_18;
    u32 field_1C;
    u32 field_20;
    u32 field_24;
    u32 field_28;
    u32 field_2C;
    u32 field_30;
} ScriptTaskRecordInsertRecord;

typedef struct ScriptCommandPostObjectObject {
    u8 pad_00[8];
    u16 field_08;
    u8 pad_0A[2];
    u32 field_0C;
    u32 field_10;
} ScriptCommandPostObjectObject;

typedef struct ScriptCommandPostObjectDestination {
    u8 pad_00[8];
    u32 handle;
    GuestPtr object_0C;
    u8 pad_10[0x10];
    u32 type;
    u32 identifier;
    u32 taggedId;
    GuestPtr object_2C;
    u8 pad_30[4];
} ScriptCommandPostObjectDestination;

typedef struct ScriptCommandPostObjectUnlinkedObject ScriptCommandPostObjectUnlinkedObject;

typedef struct ScriptCommandParseRecord {
    s32 active;
    s32 flags;
    u32 field_08;
    GuestPtr link;
    s16 recordIndex;
    u16 field_12;
    u32 field_14;
    u32 type;
    GuestPtr cursor;
    u32 field_20;
    u32 field_24;
    u32 field_28;
    u32 field_2C;
    u32 field_30;
} ScriptCommandParseRecord;

typedef s16 (*ScriptCommandParseDecoder)(s32 mode, ScriptCommandParseRecord *record);

typedef struct ScriptCommandParseDescriptor {
    s32 flags;
    u16 field_04;
    u16 field_06;
    ScriptCommandParseDecoder decode;
} ScriptCommandParseDescriptor;

typedef struct Entry { s32 value_0; GuestPtr payload_4; } Entry;

typedef struct TrackKey {
    f32 x0, y0, z0;
    f32 z1, x2, y2;
    u32 duration;
    f32 x1, y1;
} TrackKey;

typedef struct TrackGlobals {
    u8 pad_000[0xC68];
    s32 enabled[7];
    u16 count[8];
    s32 elapsed[7];
    s32 total[7];
    TrackKey keys[7][8];
    s32 flickerMode[7];
    u8 flickerSteadiness[7]; /* clamped to 100 */
    s32 fixedStartMode[7];
    f32 fixedStart[7][3];
} TrackGlobals;

typedef struct ScriptRumbleAdvanceKey {
    u8 first_00;
    s8 second_01;
    u16 duration_02;
} ScriptRumbleAdvanceKey;

typedef struct ScriptRumbleAdvanceTarget {
    u8 pad_00[0x02];
    u8 first_02;
    u8 second_03;
} ScriptRumbleAdvanceTarget;

typedef struct ScriptRumbleAdvanceState {
    u8 pad_000[0x828];
    s32 handle_828;
    s32 status_82C;
    u8 pad_830[0x08];
    u32 limit_838;
    u32 frame_83C;
    u8 pad_840[0x02];
    u16 step_842;
    u32 loops_844;
    u8 keys_848[0x400];
    ScriptRumbleAdvanceTarget target_C48;
} ScriptRumbleAdvanceState;

_Static_assert(sizeof(ScriptEntrySelectNameEntry) == 0x14, "an entry is 0x14 bytes");
_Static_assert(sizeof(ScriptEntryTestNumberGlobal) == 0x828, "the entry count is field_script_state+0x824");
_Static_assert(sizeof(ScriptObjectPostTag0dObject) == 0x44, "the posted object is 0x44 bytes");
_Static_assert(sizeof(ScriptObjectPostTag0dDestination) == 0x34, "a task record is 0x34 bytes");
_Static_assert(sizeof(ScriptSlotObjectPostObject) == 0x44, "the posted object is 0x44 bytes");
_Static_assert(sizeof(ScptTaskRecord) == 0x34, "a task record is 0x34 bytes");
_Static_assert(sizeof(ScptTaskTarget) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(ScptTaskLink, target) == 0x08, "script state target is retail +0x08");
_Static_assert(sizeof(ScptTaskLink) <= 0x320, "the script state is 0x320 bytes");
_Static_assert(__builtin_offsetof(ScptEntity, link) == 0x1D8, "actor script state slot is retail +0x1D8");
_Static_assert(sizeof(ScptEntity) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(ScptTaskTarget, state) == 0x168, "actor +0x168 keeps its retail offset");
_Static_assert(__builtin_offsetof(ScptTaskLink, target) == 0x08, "script state target actor is retail +0x08");
_Static_assert(__builtin_offsetof(ScptTaskLookup, entity) == 0x28, "task slot 0 is host +0x28 (task.h)");
_Static_assert(sizeof(ScriptTasksDestroyBulkRecord) == 0x34, "a task record is 0x34 bytes");
_Static_assert(sizeof(ScriptTaskDestructByIdRecord) == 0x34, "a task record is 0x34 bytes");
_Static_assert(sizeof(ScriptTasksDestroyKindRecord) == 0x34, "a task record is 0x34 bytes");
_Static_assert(sizeof(ScriptTaskRecordInsertRecord) == 0x34, "a task record is 0x34 bytes");
_Static_assert(sizeof(ScriptCommandPostObjectDestination) == 0x34, "a task record is 0x34 bytes");
_Static_assert(sizeof(ScriptCommandParseRecord) == 0x34, "a task record is 0x34 bytes");
_Static_assert(sizeof(Entry) == 8, "a lazy entry is 8 bytes");
_Static_assert(sizeof(ScriptRumbleAdvanceState) == 0xC4C, "the rumble target is field_script_state+0xC48");

extern char script_slot_object_post_message1[];
extern char script_slot_object_post_message2[];
extern char script_record_free_message[];
extern char script_task_destruct_message[];
extern ScptTaskCallbackEntry script_opcode_table[];
extern FieldScriptState field_script_state;
extern void skies_widescreen_script_command(unsigned int opcode, const void *start, const void *end); /* src/features/graphics/widescreen.c */
extern ScptEntity *player_actor;
extern const char script_entry_select_number_format[];

extern int field_record_remove(u32 kind, u32 id, u32 value);
extern int field_message_post(u32 type, u32 identifier, u32 taggedId, u32 object);
extern ScptTaskLookup *field_index_spawned_object(u32 identifier);
extern void *actor_find_by_id(u32 id);
extern void rumble_stop_and_clear(s32 handle);
extern void rumble_apply_packet(s32 handle, ScriptRumbleAdvanceTarget *target);
extern void scene_light_set_numbered(s32 track, s32 identifier, f32 x0, f32 y0, f32 z0, f32 x1, f32 y1, f32 z1, f32 x2, f32 y2);
extern void scene_light_set_directional(s32 identifier, f32 first, f32 second, f32 third, f32 fourth, f32 fifth, f32 sixth);
extern void scene_light_set_colour(s32 identifier, f32 first, f32 second, f32 third);
extern void scene_light_set_point(s32 identifier, f32 first, f32 second, f32 third, f32 fourth, f32 fifth, f32 sixth, f32 seventh, f32 eighth);
extern f32 screen_depth_map_range(f32 value);
extern void debug_print_compiled_out(char *format, ...);
extern void arena_free_list0(void *object);
extern void *arena_allocate_counted_list0(u32 count, u32 size);
extern f32 script_eval_expression(u8 **cursor);
extern s16 script_slot_find_by_id(u32 identifier);
extern s16 script_slot_reserve(u32 identifier);
extern s32 fn_8025CB24(char *destination, const char *format, ...);
extern s32 game_rand(void);
extern s32 fn_8025EF88(const char *left, const char *right);
extern void primitive_draw_coloured_strip_2d(ScriptFadeQuadDrawRecord *records, s32 count);
extern void primitive_end_coloured_strip_2d(void);
extern void primitive_begin_coloured_strip_2d(s32 value);
extern void render_set_blend_side(s32 index, s32 value);
extern s32 strlen(const char *text);

void script_fade_overlay_draw(void);
void script_fade_quad_draw(u32 *flags, f32 value, f32 first0, f32 first1, f32 second0, f32 second1);
void *script_entry_select_name(const char *name);
void *script_entry_select_number(u32 value);
extern void skies_quick_door_entry(unsigned int number);
extern void skies_event_entry(unsigned int number);
s32 script_entry_test_number(u32 value);
ScriptObjectPostTag0dObject *script_object_post_tag0d(ScriptObjectPostTag0dDestination *destination, u32 identifier);
ScriptSlotObjectPostObject *script_slot_object_post(ScriptObjectPostTag0dDestination *destination, u32 identifier);
void script_task_destruct_detach(s32 index, ScptEntity *owner);
void script_task_destruct(s32 index);
void script_tasks_destroy_bulk(void *unused);
void script_task_destruct_by_id(u32 identifier);
void script_tasks_destroy_kind(u32 identifier, s32 kind);
int script_task_record_insert(ScriptTaskRecordInsertRecord *source);
void script_command_post_object(ScriptCommandPostObjectDestination *destination, u32 type, u32 identifier, u32 tag, u32 instance, ScriptCommandPostObjectObject *object);
void script_command_post_object_unlinked(ScriptCommandPostObjectDestination *destination, u32 type, u32 identifier, u32 tag, u32 instance, ScriptCommandPostObjectUnlinkedObject *object);
int script_task_uses_callback(u32 callbackIndex);
s32 script_command_parse(GuestPtr *cursor, s32 continueParsing);
s32 script_call_queue_deferred(s32 value, void *payload);
void script_light_tracks_step(void);
void script_rumble_advance(void);

/* --- 0x80210338: draw the script fade overlay when it shows --- */

/*
 * script_fade_overlay_draw: draw the script fade overlay when it shows.
 *
 * Game: draws the overlay when it is enabled and its colour has any alpha.
 * In: none.
 * Out: none.
 * Side effects: draws (script_fade_quad_draw).
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void script_fade_overlay_draw(void)
{
    if ((*(ScriptFadeOverlayDrawGlobal *)&field_script_state).enabled != 0 &&
        ((*(ScriptFadeOverlayDrawGlobal *)&field_script_state).flags & 0xFF000000) != 0) {
        script_fade_quad_draw(&(*(ScriptFadeOverlayDrawGlobal *)&field_script_state).flags, (*(ScriptFadeOverlayDrawGlobal *)&field_script_state).value,
                    0.0f, 640.0f, 0.0f,
                    480.0f);
    }
}

/* --- 0x80210390: draw a coloured quad across the screen --- */

/*
 * script_fade_quad_draw: draw a coloured quad across the screen.
 *
 * Game: draws a four-corner coloured strip between two pairs of bounds at a depth, with blend
 *   sides 8 and 6.
 * In: colour pointer, depth value, x bounds, y bounds.
 * Out: none.
 * Side effects: draws.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void script_fade_quad_draw(u32 *flags, f32 value, f32 first0, f32 first1,
                 f32 second0, f32 second1)
{
    ScriptFadeQuadDrawRecord records[4];
    f32 depth = screen_depth_map_range(value);

    records[0].first = first0;
    records[0].second = second0;
    records[0].depth = depth;
    records[0].flags = *flags;

    records[1].first = first1;
    records[1].second = second0;
    records[1].depth = depth;
    records[1].flags = *flags;

    records[2].first = first0;
    records[2].second = second1;
    records[2].depth = depth;
    records[2].flags = *flags;

    records[3].first = first1;
    records[3].second = second1;
    records[3].depth = depth;
    records[3].flags = *flags;

    render_set_blend_side(0, 8);
    render_set_blend_side(1, 6);
    primitive_begin_coloured_strip_2d(1);
    primitive_draw_coloured_strip_2d(records, 4);
    primitive_end_coloured_strip_2d();
}

/* --- 0x80210450: select the script entry named by a string --- */

/*
 * Departure from the decomp: the field engine's state
 * field_script_state keeps its retail 0x1920-byte layout, since 173 units read it at
 * retail offsets (config/data_layouts.json), so the script image at +0x00, the
 * current cursor at +0x04 and the entry table at +0x820 hold guest addresses
 * (guest.h) instead of pointers that would move every later field on a 64-bit host.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * Once per scene (the guard word at +0x1874) it looks the name up in the entry
 * table by exact name and length and, when found, makes the entry's code the current
 * cursor at +0x04 and returns it; otherwise, or when already done, it returns 0.
 */

static inline void *FindEntry(const char *name)
{
    s32 nameLength;
    u32 byteOffset;
    u32 index;

    if (name == 0) {
        return 0;
    }

    nameLength = strlen(name);
    index = 0;
    byteOffset = index;
    while (index < (*(FieldScriptState *)&field_script_state).entryCount) {
        if (fn_8025EF88(name,
                        (char *)HOST((*(FieldScriptState *)&field_script_state).entries) + byteOffset + 4) == 0) {
            s32 entryLength =
                strlen((char *)HOST((*(FieldScriptState *)&field_script_state).entries) + byteOffset + 4);

            if (entryLength == nameLength) {
                return (u8 *)HOST((*(FieldScriptState *)&field_script_state).base) +
                       (((ScriptEntrySelectNameEntry *)HOST((*(FieldScriptState *)&field_script_state).entries))[index].packedOffset &
                        0xFFFFFFFC);
            }
        }
        byteOffset += sizeof(ScriptEntrySelectNameEntry);
        index++;
    }

    return 0;
}

void *script_entry_select_name(const char *name)
{
    void *result;

    if ((*(FieldScriptState *)&field_script_state).initialized_s32 == 1) {
        return 0;
    }

    (*(FieldScriptState *)&field_script_state).initialized_s32 = 1;
    result = FindEntry(name);
    if (result == 0) {
        return 0;
    }

    (*(FieldScriptState *)&field_script_state).selected = GUEST(result);
    return result;
}

/* --- 0x80210550: select the script entry named by a number --- */

/*
 * Departure from the decomp: the field engine's state
 * field_script_state keeps its retail 0x1920-byte layout, since 173 units read it at
 * retail offsets (config/data_layouts.json), so the script image at +0x00, the
 * current cursor at +0x04 and the entry table at +0x820 hold guest addresses
 * (guest.h) instead of pointers that would move every later field on a 64-bit host.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * Once per scene (the guard word at +0x1874) it formats the value with
 * script_entry_select_number_format, looks that name up in the entry table by exact name and length and,
 * when found, makes the entry's code the current cursor at +0x04 and returns it;
 * otherwise, or when already done, it returns 0.
 */

/*
 * script_entry_select_number: start the numbered script entry the player triggered.
 *
 * Game: what the player sets off: an object's A press (route_actor_moves, ship_routes, the
 *   nearest target of player_change), an exit volume (salout_handler_task) or a route marker
 *   start the area script's entry "M%05d" for the object's or route's id. Doors are M04xxx
 *   entries and exits M06xxx in the areas looked at (docs/game/moving-around.md).
 * In: value, the entry's number; the field script state field_script_state.
 * Out: the entry's code (host pointer), or 0 when there is none or an entry is already running.
 * Side effects: marks the entry started (+0x1874) and makes it the cursor (+0x04). With
 *   --quick-doors, tells skies_quick_door_entry, which fast-forwards the entry when the script
 *   says it is a door or an exit. Tells skies_event_entry, which counts the start for the pilot
 *   and writes it to --trace-events (docs/routes.md).
 * Confirmed: --quick-doors runs on the opening route and session 36 (docs/quick-move.md).
 */

void *script_entry_select_number(u32 value)
{
    char name[0x18];
    void *result;

    if ((*(FieldScriptState *)&field_script_state).initialized_s32 == 1) {
        return 0;
    }

    fn_8025CB24(name, script_entry_select_number_format, value);
    (*(FieldScriptState *)&field_script_state).initialized_s32 = 1;
    result = FindEntry(name);
    if (result == 0) {
        return 0;
    }

    (*(FieldScriptState *)&field_script_state).selected = GUEST(result);
    skies_quick_door_entry(value); /* skies: --quick-doors (src/features/quickmove) */
    skies_event_entry(value); /* skies: --trace-events and the pilot (src/devtools/events.c) */
    return result;
}

/* --- 0x8021067C: test a numbered script entry --- */

/*
 * Departure from the decomp: the field engine's state
 * field_script_state keeps its retail 0x1920-byte layout, since 173 units read it at
 * retail offsets (config/data_layouts.json), so the script image at +0x00, the
 * current cursor at +0x04 and the entry table at +0x820 hold guest addresses
 * (guest.h) instead of pointers that would move every later field on a 64-bit host.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * Formats the value with script_entry_select_number_format and looks that name up in the entry table
 * by exact name and length. It returns 0 when there is none, otherwise it decodes the
 * entry's first operand (script_eval_expression) and returns 1 unless that is the sentinel
 * lbl_8034C2C8.
 */

s32 script_entry_test_number(u32 value)
{
    u8 *cursor;
    char name[0x14];
    f32 decoded;
    s32 result;

    fn_8025CB24(name, script_entry_select_number_format, value);
    cursor = FindEntry(name);
    if (cursor == 0) {
        return 0;
    }

    cursor += 4;
    result = 0;
    decoded = script_eval_expression(&cursor);
    if (decoded != 0.0f) {
        result = 1;
    }
    return result;
}

/* --- 0x802107A4: create a type-6 object and post it into a task record, tag 0xD --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout
 * (field_script_runtime_init allocates 0x180 of them in 0x4E00 bytes, and script_task_record_insert copies a
 * prepared record into one), so the object it links at +0x0C, +0x2C and +0x30 is a
 * guest address (guest.h), as in script_command_post_object's override, instead of a pointer that
 * would move every later field on a 64-bit host. +0x08 is the u32 that field_message_post
 * returns (1 posted, 0 queue full), which the handlers only test against 0; the
 * decomp's `void *` return would read undefined upper bits. The message queue keeps
 * its retail 0x10-byte records, so the object is posted as its guest address in the
 * u32 word +0x0C that field_message_post declares. The object itself has no pointer members
 * and keeps its 0x44-byte layout; the function still returns it as a host pointer.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * Allocates the 0x44-byte object and returns null, leaving the record alone, when
 * that fails. Otherwise it links the object at +0x30, stores the identifier and
 * clears its state and +0x08/+0x0C/+0x10, posts (6, identifier, tag 0xD | instance,
 * object) through field_message_post, fills the record (+0x08 result, +0x20..+0x2C post
 * words, +0x0C link), increments field_script_state's instance counter and returns the
 * object.
 */

ScriptObjectPostTag0dObject *script_object_post_tag0d(ScriptObjectPostTag0dDestination *destination,
                              u32 identifier)
{
    u32 taggedId;
    ScriptObjectPostTag0dObject *object;

    object = arena_allocate_counted_list0(1, 0x44);

    if (object == 0) {
        return 0;
    }

    destination->object_30 = GUEST(object);
    object->identifier = identifier;
    object->field_00 = 0;
    taggedId = (u16)field_script_state.next_id | 0x000D0000;
    object->field_08 = 0;
    object->field_0C = 0;
    object->field_10 = 0;

    destination->handle =
        field_message_post(6, identifier, taggedId, GUEST(object));
    destination->type = 6;
    destination->identifier = (u16)identifier;
    destination->taggedId = taggedId;
    destination->object_2C = GUEST(object);
    destination->object_0C = GUEST(object);
    field_script_state.next_id++;
    return object;
}

/* --- 0x80210860: create a slot-resolved type-6 object and post it into a task record, tag 2 --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte
 * layout (field_script_runtime_init allocates 0x180 of them in 0x4E00 bytes, and script_task_record_insert
 * copies a prepared record into one), so the object it links at +0x0C, +0x2C and
 * +0x30 is a guest address (guest.h), as in script_command_post_object's override, instead of a
 * pointer that would move every later field on a 64-bit host. +0x08 is the u32 that
 * field_message_post returns (1 posted, 0 queue full), which the handlers only test against
 * 0; the decomp's `void *` return would read undefined upper bits. The message queue
 * keeps its retail 0x10-byte records, so the object is posted as its guest address
 * in the u32 word +0x0C that field_message_post declares. The object itself has no pointer
 * members and keeps its 0x44-byte layout; the function still returns it as a host
 * pointer.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * Allocates the 0x44-byte object (null on failure), links it at +0x30, stores the
 * identifier and clears its state, then resolves its entry slot with script_slot_reserve
 * (a slot above 0x100 logs but is kept), falling back to script_slot_find_by_id. With a slot it
 * stores the slot halfword at +0x1C, clears the object's +0x08/+0x0C/+0x10, posts
 * (6, identifier, tag 2 | instance, object) through field_message_post, fills the record
 * (+0x08 result, +0x20..+0x2C post words, +0x0C link) and increments field_script_state's
 * instance counter; with neither it logs and returns the partly set-up object.
 *
 * Game: asks an actor's script to take hold (type 6, tag 2) before it is given something to
 *   do, such as the walk onto one of Rixis's platforms (script_object_queue_path_follow).
 * In: the task record to prepare; the actor's 16-bit id as a u32 with its upper half clear
 *   (0xFFFF is the player). The id is posted whole, so a caller trims it, (u16)identifier,
 *   and declares the parameter u32: declared u16, Windows leaves the upper half undefined
 *   and the player's request went to 0xFFFFFFFF, which no script reads.
 * Out: the object, or null when the arena is full.
 * Side effects: the record, a script slot, a message on the field queue and the instance counter.
 * Confirmed: the released 2.0.1 on a Windows PC, 2026-12-29: at both platforms the frozen game
 *   held a tag 2 message for 0xFFFFFFFF and the walk (tag 6) for 0xFFFF behind it. With the
 *   callers trimming the id, the same PC boards both on the Mac's frames (4538 and 2347).
 */

ScriptSlotObjectPostObject *script_slot_object_post(ScriptObjectPostTag0dDestination *destination,
                              u32 identifier)
{
    ScriptSlotObjectPostObject *object;
    u32 taggedId;
    s32 slot;

    object = arena_allocate_counted_list0(1, 0x44);
    if (object != 0) {
        destination->object_30 = GUEST(object);
        object->identifier = identifier;
        object->field_00 = 0;
        slot = script_slot_reserve(identifier);
        if (slot != -1) {
            if (slot > 0x100) {
                debug_print_compiled_out(script_slot_object_post_message1, identifier);
            }
            object->slot = (u16)slot;
            taggedId = (u16)field_script_state.next_id | 0x00020000;
            object->field_08 = 0;
            object->field_0C = 0;
            object->field_10 = 0;
            destination->handle =
                field_message_post(6, identifier, taggedId, GUEST(object));
            destination->type = 6;
            destination->identifier = (u16)identifier;
            destination->taggedId = taggedId;
            destination->object_2C = GUEST(object);
            destination->object_0C = GUEST(object);
            field_script_state.next_id++;
        } else {
            slot = script_slot_find_by_id(identifier);
            if (slot != -1) {
                object->slot = (u16)slot;
                taggedId = (u16)field_script_state.next_id | 0x00020000;
                object->field_08 = 0;
                object->field_0C = 0;
                object->field_10 = 0;
                destination->handle =
                    field_message_post(6, identifier, taggedId, GUEST(object));
                destination->type = 6;
                destination->identifier = (u16)identifier;
                destination->taggedId = taggedId;
                destination->object_2C = GUEST(object);
                destination->object_0C = GUEST(object);
                field_script_state.next_id++;
            } else {
                debug_print_compiled_out(script_slot_object_post_message2);
            }
        }
    }
    return object;
}

/* --- 0x802109E8: script task destruct with owner detach --- */

#define LINK(owner) ((ScptTaskLink *)HOST((owner)->link))

/*
 * Departure from the decomp: the field engine's state field_script_state keeps its retail 0x1920-byte layout
 * (config/data_layouts.json), so the task-record array at +0x10 is a guest address
 * (guest.h). The records keep their retail 0x34-byte layout too, since field_script_runtime_init
 * allocates 0x180 of them in 0x4E00 bytes and every unit indexes them at that
 * stride; their object at +0x30 is a guest address as well. The owner (a 0x270-byte
 * actor payload) and its script state (owner +0x1D8, 0x320 bytes) keep their retail
 * layout, so the state slot and the state's target (+0x08) are guest addresses too,
 * read through HOST().
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * Sends message 8 to the record's callback (script_opcode_table[callbackIndex].handler)
 * and stops unless it answers 1. For a mode-1 record it clears the state of the
 * owner's link target when every pointer is non-null. It then releases the record:
 * clears its type/value pair through field_record_remove when either is set, clears the
 * active flag, frees the object (arena_free_list0) and decrements the active count when it
 * is at least 1. Indices from 0x100 up only log script_record_free_message, as in retail.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

/* "scptDestruct": release one script record slot. */
static inline void DestructRecord(int index_wide)
{
    u16 index = (u16)index_wide; /* skies: narrowed on entry, as on PowerPC */
    if (index < 0x100) {
        ScptTaskRecord *record = &((ScptTaskRecord *)HOST((*(FieldScriptState *)&field_script_state).records))[index];

        if (record->type != 0 || record->value != 0) {
            field_record_remove(record->type, record->identifier, record->value);
            record->value = 0;
            record->type = 0;
        }
        record->active = 0;
        if (record->object != 0) {
            arena_free_list0(HOST(record->object));
            record->object = 0;
        }
        if ((*(FieldScriptState *)&field_script_state).mode_0A >= 1) {
            (*(FieldScriptState *)&field_script_state).mode_0A--;
        }
    } else {
        debug_print_compiled_out(script_record_free_message, index);
    }
}

/* Send message 8 to the task, detach the owner's target, release the slot. */
void script_task_destruct_detach(s32 index, ScptEntity *owner)
{
    if (script_opcode_table[((ScptTaskRecord *)HOST((*(FieldScriptState *)&field_script_state).records))[index].callbackIndex]
            .handler(8, &((ScptTaskRecord *)HOST((*(FieldScriptState *)&field_script_state).records))[index]) != 1) {
        return;
    }
    if (((ScptTaskRecord *)HOST((*(FieldScriptState *)&field_script_state).records))[index].mode == 1 && owner != 0 &&
        owner->link != 0 && LINK(owner)->target != 0) {
        ((ScptTaskTarget *)HOST(LINK(owner)->target))->state = 0;
    }
    DestructRecord(index);
}

/* --- 0x80210B44: script task destruct, "scptTskDestruct" --- */

/*
 * Departure from the decomp: the field engine's state field_script_state keeps its retail 0x1920-byte layout
 * (config/data_layouts.json), so the task-record array at +0x10 is a guest address
 * (guest.h). The records keep their retail 0x34-byte layout too, since field_script_runtime_init
 * allocates 0x180 of them in 0x4E00 bytes and every unit indexes them at that
 * stride; their object at +0x30 is a guest address as well.
 * The entity is an actor (0x270-byte payload, retail layout), so its script state
 * slot (+0x1D8) and the state's target actor (+0x08) are guest addresses; the
 * lookup is the actor's task, whose slot 0 is a host pointer at +0x28 (task.h).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * Sends message 8 to the record's callback (script_opcode_table[callbackIndex].handler)
 * and stops unless it answers 1. For a mode-1 record it resolves the entity
 * (player_actor for identifier 0xFFFF, else the field_index_spawned_object lookup, logging
 * script_task_destruct_message when that fails) and clears its link target's state when every pointer
 * is non-null. It then releases the record: clears its type/value pair through
 * field_record_remove when either is set, clears the active flag, frees the object
 * (arena_free_list0) and decrements the active count when it is at least 1. Indices from
 * 0x100 up only log script_record_free_message, as in retail.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

/* "scptDestruct": release one script record slot. */

/* "scptTskDestruct": send message 8 to the task, detach its entity, release it. */
void script_task_destruct(s32 index)
{
    ScptEntity *entity;
    ScptTaskLookup *lookup;

    if (script_opcode_table[((ScptTaskRecord *)HOST((*(FieldScriptState *)&field_script_state).records))[index].callbackIndex]
            .handler(8, &((ScptTaskRecord *)HOST((*(FieldScriptState *)&field_script_state).records))[index]) != 1) {
        return;
    }
    if (((ScptTaskRecord *)HOST((*(FieldScriptState *)&field_script_state).records))[index].mode == 1) {
        if ((u16)((ScptTaskRecord *)HOST((*(FieldScriptState *)&field_script_state).records))[index].identifier == 0xFFFF) {
            entity = player_actor;
        } else {
            lookup = field_index_spawned_object(((ScptTaskRecord *)HOST((*(FieldScriptState *)&field_script_state).records))[index].identifier);
            if (lookup != 0) {
                entity = lookup->entity;
            } else {
                debug_print_compiled_out(script_task_destruct_message,
                            ((ScptTaskRecord *)HOST((*(FieldScriptState *)&field_script_state).records))[index].identifier);
            }
        }
        if (entity != 0 && entity->link != 0 &&
            ((ScptTaskLink *)HOST(entity->link))->target != 0) {
            ((ScptTaskTarget *)HOST(((ScptTaskLink *)HOST(entity->link))->target))->state = 0;
        }
    }
    DestructRecord(index);
}

/* --- 0x80210CE4: destroy every task of the bulk-destruction kind --- */

/*
 * Departure from the decomp: the field engine's state field_script_state keeps its retail 0x1920-byte layout
 * (config/data_layouts.json), so the task-record array at +0x10 is a guest address
 * (guest.h). The records keep their retail 0x34-byte layout too, since field_script_runtime_init
 * allocates 0x180 of them in 0x4E00 bytes and every unit indexes them at that
 * stride. The callback table script_opcode_table has its host layout (16-byte entries
 * with a host handler pointer, config/retail_data.json), so its entry is declared
 * with the handler instead of the 12-byte retail shape.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * Scans the 0x180 records and, for each active one whose callback descriptor kind is
 * 0xFFFE, destroys it with script_task_destruct.
 */

void script_tasks_destroy_bulk(void *unused)
{
    u32 byteOffset;
    s32 index;

    byteOffset = 0;
    index = 0;
    do {
        ScriptTasksDestroyBulkRecord *record =
            (ScriptTasksDestroyBulkRecord *)((u8 *)HOST((*(FieldScriptState *)&field_script_state).records) + byteOffset);

        if (record->active == 1 &&
            ((ScriptTasksDestroyBulkCallbackEntry *)&script_opcode_table)[record->callbackIndex].kind == 0xFFFE) {
            script_task_destruct(index);
        }
        index++;
        byteOffset += sizeof(ScriptTasksDestroyBulkRecord);
    } while (index < 0x180);
}

/* --- 0x80210D7C: script task destruct by identifier --- */

/*
 * Departure from the decomp: the field engine's state field_script_state keeps its retail 0x1920-byte layout
 * (config/data_layouts.json), so the task-record array at +0x10 is a guest address
 * (guest.h). The records keep their retail 0x34-byte layout too, since field_script_runtime_init
 * allocates 0x180 of them in 0x4E00 bytes and every unit indexes them at that
 * stride; their object at +0x30 is a guest address as well.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * When the record array exists and actor_find_by_id((u16)identifier) is non-zero, scans
 * the 0x180 records and releases each one of type 6 or 9 whose u16 identifier
 * matches: clears its type/value pair through field_record_remove when either is set, clears
 * the active flag, frees the object (arena_free_list0) and decrements the active count
 * when it is at least 1. Indices from 0x100 up only log script_record_free_message, as in retail.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

/* "scptDestruct": release one script record slot. */
static inline void ScriptTaskDestructByIdDestructRecord(int index_wide)
{
    u16 index = (u16)index_wide; /* skies: narrowed on entry, as on PowerPC */
    if (index < 0x100) {
        ScriptTaskDestructByIdRecord *record = &((ScriptTaskDestructByIdRecord *)HOST((*(FieldScriptState *)&field_script_state).records))[index];

        if (record->type != 0 || record->value != 0) {
            field_record_remove(record->type, record->identifier, record->value);
            record->value = 0;
            record->type = 0;
        }
        record->active = 0;
        if (record->object != 0) {
            arena_free_list0(HOST(record->object));
            record->object = 0;
        }
        if ((*(FieldScriptState *)&field_script_state).mode_0A >= 1) {
            (*(FieldScriptState *)&field_script_state).mode_0A--;
        }
    } else {
        debug_print_compiled_out(script_record_free_message, index);
    }
}

void script_task_destruct_by_id(u32 identifier)
{
    u32 byteOffset;
    s32 index;

    if ((*(FieldScriptState *)&field_script_state).records != 0 && actor_find_by_id((u16)identifier) != 0) {
        index = 0;
        byteOffset = 0;
        do {
            ScriptTaskDestructByIdRecord *record =
                (ScriptTaskDestructByIdRecord *)((u8 *)HOST((*(FieldScriptState *)&field_script_state).records) + byteOffset);

            if ((record->type == 6 || record->type == 9) &&
                (u16)identifier == (u16)record->identifier) {
                ScriptTaskDestructByIdDestructRecord(index);
            }
            index++;
            byteOffset += sizeof(ScriptTaskDestructByIdRecord);
        } while (index < 0x180);
    }
}

/* --- 0x80210EA4: destroy an entity's tasks of one callback kind --- */

/*
 * Departure from the decomp: the field engine's state field_script_state keeps its retail 0x1920-byte layout
 * (config/data_layouts.json), so the task-record array at +0x10 is a guest address
 * (guest.h). The records keep their retail 0x34-byte layout too, since field_script_runtime_init
 * allocates 0x180 of them in 0x4E00 bytes and every unit indexes them at that
 * stride. The callback table script_opcode_table has its host layout (16-byte entries
 * with a host handler pointer, config/retail_data.json), so its entry is declared
 * with the handler instead of the 12-byte retail shape.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * Resolves the entity (player_actor for identifier 0xFFFF, else the field_index_spawned_object
 * lookup) and, when there is one, destroys with script_task_destruct every record of type 6
 * or 9 whose u16 identifier matches and whose callback descriptor has the given kind.
 */

void script_tasks_destroy_kind(u32 identifier, s32 kind)
{
    u32 byteOffset;
    void *entity;
    s32 index;

    if ((u16)identifier == 0xFFFF) {
        entity = (*(void * *)&player_actor);
    } else {
        ScriptTasksDestroyKindLookup *lookup = field_index_spawned_object(identifier);

        if (lookup != 0) {
            entity = lookup->entity;
        }
    }

    if (entity != 0) {
        FieldScriptState *global = &(*(FieldScriptState *)&field_script_state);

        index = 0;
        byteOffset = 0;
        do {
            ScriptTasksDestroyKindRecord *record =
                (ScriptTasksDestroyKindRecord *)((u8 *)HOST(global->records) +
                                     byteOffset);

            if ((record->type == 6 || record->type == 9) &&
                (u16)identifier == (u16)record->identifier &&
                ((ScriptTasksDestroyBulkCallbackEntry *)&script_opcode_table)[record->callbackIndex].kind == kind) {
                script_task_destruct(index);
            }
            index++;
            byteOffset += sizeof(ScriptTasksDestroyKindRecord);
        } while (index < 0x180);
    }
}

/* --- 0x80210F74: insert a script task record --- */

/*
 * Departure from the decomp: the field engine's state field_script_state keeps its retail 0x1920-byte layout
 * (config/data_layouts.json), so the task-record array at +0x10 is a guest address
 * (guest.h). The records keep their retail 0x34-byte layout too, since field_script_runtime_init
 * allocates 0x180 of them in 0x4E00 bytes and every unit indexes them at that
 * stride; their linked object at +0x0C is a guest address as well.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * Copies the 0x34-byte source record into the first inactive slot of the 0x180,
 * stores the slot index at +0x14 and in the linked object's +0x04, counts the record
 * and returns 1; it returns 0 when every slot is active.
 */

/*
 * script_task_record_insert: inserts a prepared script task record into the field script runtime.
 *
 * Game: starts a script task (an event's command running over several frames).
 * In: source, a 0x34-byte record; the runtime field_script_state's record array (+0x10, 0x180 slots).
 * Out: 1, or 0 when every slot is active.
 * Side effects: copies the record into the first inactive slot, stores the slot index at
 *   +0x14 and in the linked object's +0x04, counts the record.
 * Confirmed: it copied a record with type 0 and a null cursor built by script_request_queue's old view
 *   (the Pirate's Grave crash, PR #71, the development notes). Read from code.
 */
int script_task_record_insert(ScriptTaskRecordInsertRecord *source)
{
    s32 index;

    for (index = 0; index < 0x180; index++) {
        if (((ScriptTaskRecordInsertRecord *)HOST((*(FieldScriptState *)&field_script_state).records))[index].active == 0) {
            ((ScriptTaskRecordInsertRecord *)HOST((*(FieldScriptState *)&field_script_state).records))[index] = *source;
            ((ScriptTaskRecordInsertRecord *)HOST((*(FieldScriptState *)&field_script_state).records))[index].recordIndex = index;
            (*(FieldScriptState *)&field_script_state).mode_0A++;
            if (source->object != 0) {
                ((ScriptTaskRecordInsertObject *)HOST(source->object))->recordIndex = index;
            }
            return 1;
        }
    }
    return 0;
}

/* --- 0x80211058: post a script command's object and fill its task record --- */

/*
 * Departure from the decomp: the task record keeps its retail 0x34-byte layout (field_script_runtime_init
 * allocates 0x180 of them in 0x4E00 bytes), so the object it links at +0x0C and
 * +0x2C is a guest address (guest.h), as in script_command_parse's override, instead of a
 * pointer that would move every later field on a 64-bit host. +0x08 is the u32 that
 * field_message_post returns (1 posted, 0 queue full), which the handlers only test against
 * 0; the decomp's `void *` return would read undefined upper bits. The message queue
 * keeps its retail 0x10-byte records, so the object is posted as its guest address
 * in the u32 word +0x0C that field_message_post declares.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * Packs the tag into the high half of the instance value, clears the object's
 * transient fields (+0x08 halfword, +0x0C and +0x10 words), posts (type,
 * identifier, packed instance, object) through field_message_post, stores the result at
 * +0x08 and the post words at +0x20..+0x2C (identifier truncated to 16 bits),
 * mirrors the object at +0x0C and increments field_script_state's instance counter.
 */

void script_command_post_object(ScriptCommandPostObjectDestination *destination, u32 type,
                 u32 identifier, u32 tag, u32 instance,
                 ScriptCommandPostObjectObject *object)
{
    instance = (tag << 16) | (u16)instance;
    object->field_08 = 0;
    object->field_0C = 0;
    object->field_10 = 0;
    destination->handle =
        field_message_post(type, identifier, instance, GUEST(object));
    destination->type = type;
    destination->identifier = (u16)identifier;
    destination->taggedId = instance;
    destination->object_2C = GUEST(object);
    destination->object_0C = GUEST(object);
    field_script_state.next_id++;
}

/* --- 0x802110E8: post a script command's object and fill its task record, leaving the link clear --- */

/*
 * Departure from the decomp: the task record keeps its retail
 * 0x34-byte layout (field_script_runtime_init allocates 0x180 of them in 0x4E00 bytes), so the
 * object at +0x2C and the link at +0x0C are guest addresses (guest.h), as in
 * script_command_parse's override, instead of pointers that would move every later field on
 * a 64-bit host. +0x08 is the u32 that field_message_post returns (1 posted, 0 queue
 * full), which the handlers only test against 0; the decomp's `void *` return would
 * read undefined upper bits. The message queue keeps its retail 0x10-byte records,
 * so the object is posted as its guest address in the u32 word +0x0C that
 * field_message_post declares.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * Clears the link at +0x0C, packs the tag into the high half of the instance value,
 * posts (type, identifier, packed instance, object) through field_message_post, stores the
 * result at +0x08 and the post words at +0x20..+0x2C (identifier truncated to 16
 * bits) and increments field_script_state's instance counter.
 */

void script_command_post_object_unlinked(ScriptCommandPostObjectDestination *destination, u32 type,
                 u32 identifier, u32 tag, u32 instance,
                 ScriptCommandPostObjectUnlinkedObject *object)
{
    destination->object_0C = 0;
    instance = (tag << 16) | (u16)instance;
    destination->handle =
        field_message_post(type, identifier, instance, GUEST(object));
    destination->type = type;
    destination->identifier = (u16)identifier;
    destination->taggedId = instance;
    destination->object_2C = GUEST(object);
    field_script_state.next_id++;
}

/* --- 0x8021116C: test whether an active task uses a callback --- */

/*
 * Departure from the decomp: the field engine's state field_script_state keeps its retail 0x1920-byte layout
 * (config/data_layouts.json), so the task-record array at +0x10 is a guest address
 * (guest.h). The records keep their retail 0x34-byte layout too, since field_script_runtime_init
 * allocates 0x180 of them in 0x4E00 bytes and every unit indexes them at that
 * stride.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * Returns 1 at the first active record of the 0x180 whose callback index equals the
 * argument, else 0.
 */

int script_task_uses_callback(u32 callbackIndex)
{
    u32 index;

    for (index = 0; index < 0x180; index++) {
        if (((ScriptTasksDestroyBulkRecord *)HOST((*(FieldScriptState *)&field_script_state).records))[index].active != 0 &&
            ((ScriptTasksDestroyBulkRecord *)HOST((*(FieldScriptState *)&field_script_state).records))[index].callbackIndex == callbackIndex) {
            return 1;
        }
    }
    return 0;
}

/* --- 0x80211298: parse one script command into a task record --- */

/*
 * Departure from the decomp: the field engine's state field_script_state keeps its retail 0x1920-byte layout
 * (config/data_layouts.json), so the task-record array at +0x10 is a guest address
 * (guest.h), and the records keep their retail 0x34-byte layout (field_script_runtime_init
 * allocates 0x180 of them in 0x4E00 bytes), so a record's link at +0x0C and cursor
 * at +0x1C are guest addresses too. The cursor argument is the address of a 4-byte
 * cursor slot (field_script_state+0x04 from field_script_runtime_tick and field_script_runtime_reset, a lazy-buffer
 * entry from field_script_runtime_tick), so it is a GuestPtr * and the slot holds a guest address.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * Returns 1 at once when more than 0x180 records are active. Otherwise it starts a
 * record at the cursor; a leading 0xD word marks a continued command (skipped, flags
 * 1). A command word above 0x10000 is byte-swapped in place. The word selects the
 * descriptor in script_opcode_table, whose flags and kind go into the record before its
 * decoder parses the command (message 1); the cursor follows the decoder. A decoder
 * answer of 1 inserts the record into the first free slot (index at +0x14, back-link
 * in the linked object, active count). A continued command parses the next one
 * unless continueParsing is set. It always returns 1.
 * Port: after the decoder, --cutscene-bars hears of the command and the words it parsed
 * (skies_widescreen_script_command), which start a cutscene shot when it moves the camera.
 */

static inline void InsertRecord(ScriptCommandParseRecord *source)
{
    s32 index;

    for (index = 0; index < 0x180; index++) {
        if (((ScriptCommandParseRecord *)HOST((*(FieldScriptState *)&field_script_state).records))[index].active == 0) {
            ((ScriptCommandParseRecord *)HOST((*(FieldScriptState *)&field_script_state).records))[index] = *source;
            ((ScriptCommandParseRecord *)HOST((*(FieldScriptState *)&field_script_state).records))[index].field_14 = index;
            (*(FieldScriptState *)&field_script_state).mode_0A++;
            if (source->link != 0) {
                ((ScriptTaskRecordInsertObject *)HOST(source->link))->recordIndex = index;
            }
            break;
        }
    }
}

s32 script_command_parse(GuestPtr *cursor, s32 continueParsing)
{
    ScriptCommandParseRecord record;
    s16 decoded;
    u32 *position;

    if ((*(FieldScriptState *)&field_script_state).mode_0A > 0x180) {
        return 1;
    }

    record.cursor = *cursor;
    record.field_30 = 0;
    record.flags = 0;
    record.field_08 = 0;
    record.link = 0;
    record.field_28 = 0;
    record.field_20 = 0;

    position = (u32 *)HOST(*cursor);
    if (*position == 0xD) {
        position++;
        *cursor = GUEST(position);
        record.cursor = *cursor;
        record.flags = 1;
    }

    if (*position > 0x10000) {
        u32 value = *position;
        *position = ((value >> 24) & 0xFF) |
                   ((value >> 8) & 0xFF00) |
                   ((value << 8) & 0xFF0000) |
                   ((value << 24) & 0xFF000000);
    }

    record.type = *position;
    record.flags |= ((ScriptCommandParseDescriptor *)&script_opcode_table)[record.type].flags;
    record.field_12 = ((ScriptCommandParseDescriptor *)&script_opcode_table)[record.type].field_04;
    decoded = ((ScriptCommandParseDescriptor *)&script_opcode_table)[record.type].decode(1, &record);
    /* Port: --cutscene-bars (src/features/graphics/widescreen.c): a camera command starts a
     * cutscene shot, known by the script and the words the command parsed. */
    skies_widescreen_script_command(record.type, position, HOST(record.cursor));
    *cursor = record.cursor;

    if (decoded == 1) {
        record.active = 1;
        record.recordIndex = 0;
        InsertRecord(&record);
    }

    if (continueParsing == 0 && record.flags != 0) {
        script_command_parse(cursor, continueParsing);
    }
    return 1;
}

/* --- 0x802114AC: queue a deferred script call in the lazy buffer --- */

/*
 * Departure from the decomp: the field engine's state field_script_state keeps its retail 0x1920-byte layout
 * (config/data_layouts.json), so the lazy buffer at +0x14 is a guest address
 * (guest.h). Its 0x180 entries keep their retail 8-byte layout, since field_script_runtime_init
 * allocates them in 0xC00 bytes and field_script_runtime_tick walks them at that stride, so the
 * script cursor each one holds is a guest address too.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * Stores the delay and the script cursor in the first entry without a cursor and
 * returns 1, or returns 0 when all 0x180 are in use.
 */

s32 script_call_queue_deferred(s32 value, void *payload)
{
    s32 index;
    for (index = 0; index < 0x180; index++) {
        if (((Entry *)HOST((*(FieldScriptState *)&field_script_state).pending_14))[index].payload_4 == 0) {
            ((Entry *)HOST((*(FieldScriptState *)&field_script_state).pending_14))[index].value_0 = value;
            ((Entry *)HOST((*(FieldScriptState *)&field_script_state).pending_14))[index].payload_4 = GUEST(payload);
            return 1;
        }
    }
    return 0;
}

/* --- 0x80211504: step the script's light key tracks --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/* One interpolation key; `duration` is the time to reach the next key. */

/*
 * Parameter tracks 0..6 in field_script_state (layout shared with accepted script_cmd_camera_track_select).
 * flickerMode/flickerSteadiness: when the mode is 1, the last three outputs are
 * reduced by a random fraction scaled by (100 - steadiness)%.
 * fixedStartMode/fixedStart: when the mode is 1, the first three outputs of a
 * selectable track come from fixedStart instead of the keys.
 */

/* Advances each active parameter track by one tick and applies its interpolated values. */
/*
 * script_light_tracks_step: step the script's light key tracks.
 *
 * Game: advances the key tracks of field_script_state by one frame: tracks 0 to 6 cover the point light,
 *   the light colour with its flicker, the directional light and the numbered lights 1 to 3.
 *   field_script_runtime_tick calls it.
 * In: none.
 * Out: none.
 * Side effects: writes the tracks and the lights.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void script_light_tracks_step(void)
{
    s32 track;
    s32 next;
    s32 remaining;
    s32 cur;
    f32 t;
    f32 x0;
    f32 y0;
    f32 z0;
    f32 x1;
    f32 y1;
    f32 z1;
    f32 x2;
    f32 y2;

    if ((*(TrackGlobals *)&field_script_state).enabled[0] != 0 && (*(TrackGlobals *)&field_script_state).count[0] != 0) {
        remaining = (*(TrackGlobals *)&field_script_state).elapsed[0];
        for (cur = 0; cur <= (*(TrackGlobals *)&field_script_state).count[0]; cur++) {
            if (remaining < (*(TrackGlobals *)&field_script_state).keys[0][cur].duration) {
                break;
            }
            remaining -= (*(TrackGlobals *)&field_script_state).keys[0][cur].duration;
        }
        if (cur == (*(TrackGlobals *)&field_script_state).count[0]) {
            cur = 1;
        }
        next = (cur == (*(TrackGlobals *)&field_script_state).count[0] - 1) ? 1 : (cur + 1) % (*(TrackGlobals *)&field_script_state).count[0];
        t = (f32)remaining / (f32)(*(TrackGlobals *)&field_script_state).keys[0][cur].duration;
        x0 = t * ((*(TrackGlobals *)&field_script_state).keys[0][next].x0 - (*(TrackGlobals *)&field_script_state).keys[0][cur].x0) + (*(TrackGlobals *)&field_script_state).keys[0][cur].x0;
        y0 = t * ((*(TrackGlobals *)&field_script_state).keys[0][next].y0 - (*(TrackGlobals *)&field_script_state).keys[0][cur].y0) + (*(TrackGlobals *)&field_script_state).keys[0][cur].y0;
        z0 = t * ((*(TrackGlobals *)&field_script_state).keys[0][next].z0 - (*(TrackGlobals *)&field_script_state).keys[0][cur].z0) + (*(TrackGlobals *)&field_script_state).keys[0][cur].z0;
        x1 = t * ((*(TrackGlobals *)&field_script_state).keys[0][next].x1 - (*(TrackGlobals *)&field_script_state).keys[0][cur].x1) + (*(TrackGlobals *)&field_script_state).keys[0][cur].x1;
        y1 = t * ((*(TrackGlobals *)&field_script_state).keys[0][next].y1 - (*(TrackGlobals *)&field_script_state).keys[0][cur].y1) + (*(TrackGlobals *)&field_script_state).keys[0][cur].y1;
        z1 = t * ((*(TrackGlobals *)&field_script_state).keys[0][next].z1 - (*(TrackGlobals *)&field_script_state).keys[0][cur].z1) + (*(TrackGlobals *)&field_script_state).keys[0][cur].z1;
        x2 = t * ((*(TrackGlobals *)&field_script_state).keys[0][next].x2 - (*(TrackGlobals *)&field_script_state).keys[0][cur].x2) + (*(TrackGlobals *)&field_script_state).keys[0][cur].x2;
        y2 = t * ((*(TrackGlobals *)&field_script_state).keys[0][next].y2 - (*(TrackGlobals *)&field_script_state).keys[0][cur].y2) + (*(TrackGlobals *)&field_script_state).keys[0][cur].y2;
        scene_light_set_point(1, x0, y0, z0, x1, y1, z1, x2, y2);
        (*(TrackGlobals *)&field_script_state).elapsed[0]++;
        if ((*(TrackGlobals *)&field_script_state).elapsed[0] == (*(TrackGlobals *)&field_script_state).total[0]) {
            (*(TrackGlobals *)&field_script_state).elapsed[0] = (*(TrackGlobals *)&field_script_state).keys[0][0].duration + 1;
        }
    }

    if ((*(TrackGlobals *)&field_script_state).enabled[1] != 0 && (*(TrackGlobals *)&field_script_state).count[1] != 0) {
        remaining = (*(TrackGlobals *)&field_script_state).elapsed[1];
        for (cur = 0; cur <= (*(TrackGlobals *)&field_script_state).count[1]; cur++) {
            if (remaining < (*(TrackGlobals *)&field_script_state).keys[1][cur].duration) {
                break;
            }
            remaining -= (*(TrackGlobals *)&field_script_state).keys[1][cur].duration;
        }
        if (cur == (*(TrackGlobals *)&field_script_state).count[1]) {
            cur = 1;
        }
        next = (cur == (*(TrackGlobals *)&field_script_state).count[1] - 1) ? 1 : (cur + 1) % (*(TrackGlobals *)&field_script_state).count[1];
        t = (f32)remaining / (f32)(*(TrackGlobals *)&field_script_state).keys[1][cur].duration;
        z1 = t * ((*(TrackGlobals *)&field_script_state).keys[1][next].z1 - (*(TrackGlobals *)&field_script_state).keys[1][cur].z1) + (*(TrackGlobals *)&field_script_state).keys[1][cur].z1;
        x2 = t * ((*(TrackGlobals *)&field_script_state).keys[1][next].x2 - (*(TrackGlobals *)&field_script_state).keys[1][cur].x2) + (*(TrackGlobals *)&field_script_state).keys[1][cur].x2;
        y2 = t * ((*(TrackGlobals *)&field_script_state).keys[1][next].y2 - (*(TrackGlobals *)&field_script_state).keys[1][cur].y2) + (*(TrackGlobals *)&field_script_state).keys[1][cur].y2;
        if ((*(TrackGlobals *)&field_script_state).flickerMode[1] == 1) {
            s32 steadiness = (*(TrackGlobals *)&field_script_state).flickerSteadiness[1];
            f32 flicker;
            if (steadiness > 100) {
                steadiness = 100;
            }
            flicker = 0.01f * ((f32)(100 - steadiness) * ((1.0f / 32768.0f) * (f32)game_rand()));
            z1 -= z1 * flicker;
            x2 -= x2 * flicker;
            y2 -= y2 * flicker;
        }
        scene_light_set_colour(1, z1, x2, y2);
        (*(TrackGlobals *)&field_script_state).elapsed[1]++;
        if ((*(TrackGlobals *)&field_script_state).elapsed[1] == (*(TrackGlobals *)&field_script_state).total[1]) {
            (*(TrackGlobals *)&field_script_state).elapsed[1] = (*(TrackGlobals *)&field_script_state).keys[1][0].duration + 1;
        }
    }

    if ((*(TrackGlobals *)&field_script_state).enabled[2] != 0 && (*(TrackGlobals *)&field_script_state).count[2] != 0) {
        remaining = (*(TrackGlobals *)&field_script_state).elapsed[2];
        for (cur = 0; cur <= (*(TrackGlobals *)&field_script_state).count[2]; cur++) {
            if (remaining < (*(TrackGlobals *)&field_script_state).keys[2][cur].duration) {
                break;
            }
            remaining -= (*(TrackGlobals *)&field_script_state).keys[2][cur].duration;
        }
        if (cur == (*(TrackGlobals *)&field_script_state).count[2]) {
            cur = 1;
        }
        next = (cur == (*(TrackGlobals *)&field_script_state).count[2] - 1) ? 1 : (cur + 1) % (*(TrackGlobals *)&field_script_state).count[2];
        t = (f32)remaining / (f32)(*(TrackGlobals *)&field_script_state).keys[2][cur].duration;
        x0 = t * ((*(TrackGlobals *)&field_script_state).keys[2][next].x0 - (*(TrackGlobals *)&field_script_state).keys[2][cur].x0) + (*(TrackGlobals *)&field_script_state).keys[2][cur].x0;
        y0 = t * ((*(TrackGlobals *)&field_script_state).keys[2][next].y0 - (*(TrackGlobals *)&field_script_state).keys[2][cur].y0) + (*(TrackGlobals *)&field_script_state).keys[2][cur].y0;
        z0 = t * ((*(TrackGlobals *)&field_script_state).keys[2][next].z0 - (*(TrackGlobals *)&field_script_state).keys[2][cur].z0) + (*(TrackGlobals *)&field_script_state).keys[2][cur].z0;
        z1 = t * ((*(TrackGlobals *)&field_script_state).keys[2][next].z1 - (*(TrackGlobals *)&field_script_state).keys[2][cur].z1) + (*(TrackGlobals *)&field_script_state).keys[2][cur].z1;
        x2 = t * ((*(TrackGlobals *)&field_script_state).keys[2][next].x2 - (*(TrackGlobals *)&field_script_state).keys[2][cur].x2) + (*(TrackGlobals *)&field_script_state).keys[2][cur].x2;
        y2 = t * ((*(TrackGlobals *)&field_script_state).keys[2][next].y2 - (*(TrackGlobals *)&field_script_state).keys[2][cur].y2) + (*(TrackGlobals *)&field_script_state).keys[2][cur].y2;
        if ((*(TrackGlobals *)&field_script_state).flickerMode[2] == 1) {
            s32 steadiness = (*(TrackGlobals *)&field_script_state).flickerSteadiness[2];
            f32 flicker;
            if (steadiness > 100) {
                steadiness = 100;
            }
            flicker = 0.01f * ((f32)(100 - steadiness) * ((1.0f / 32768.0f) * (f32)game_rand()));
            z1 -= z1 * flicker;
            x2 -= x2 * flicker;
            y2 -= y2 * flicker;
        }
        scene_light_set_directional(1, x0, y0, z0, z1, x2, y2);
        (*(TrackGlobals *)&field_script_state).elapsed[2]++;
        if ((*(TrackGlobals *)&field_script_state).elapsed[2] == (*(TrackGlobals *)&field_script_state).total[2]) {
            (*(TrackGlobals *)&field_script_state).elapsed[2] = (*(TrackGlobals *)&field_script_state).keys[2][0].duration + 1;
        }
    }

    {
        for (track = 1; track <= 3; track++) {
            if ((*(TrackGlobals *)&field_script_state).enabled[track + 3] == 0 || (*(TrackGlobals *)&field_script_state).count[track + 3] == 0) {
                continue;
            }
            remaining = (*(TrackGlobals *)&field_script_state).elapsed[track + 3];
            for (cur = 0; cur < (*(TrackGlobals *)&field_script_state).count[track + 3]; cur++) {
                if (remaining <= (*(TrackGlobals *)&field_script_state).keys[track + 3][cur].duration) {
                    break;
                }
                remaining -= (*(TrackGlobals *)&field_script_state).keys[track + 3][cur].duration;
            }
            if (cur == (*(TrackGlobals *)&field_script_state).count[track + 3]) {
                cur = 1;
            }
            next = (cur == (*(TrackGlobals *)&field_script_state).count[track + 3] - 1) ? 1 : (cur + 1) % (*(TrackGlobals *)&field_script_state).count[track + 3];
            t = (f32)remaining / (f32)(*(TrackGlobals *)&field_script_state).keys[track + 3][cur].duration;
            if ((*(TrackGlobals *)&field_script_state).fixedStartMode[track + 3] == 1) {
                x0 = (*(TrackGlobals *)&field_script_state).fixedStart[track + 3][0];
                y0 = (*(TrackGlobals *)&field_script_state).fixedStart[track + 3][1];
                z0 = (*(TrackGlobals *)&field_script_state).fixedStart[track + 3][2];
            } else {
                x0 = t * ((*(TrackGlobals *)&field_script_state).keys[track + 3][next].x0 - (*(TrackGlobals *)&field_script_state).keys[track + 3][cur].x0) + (*(TrackGlobals *)&field_script_state).keys[track + 3][cur].x0;
                y0 = t * ((*(TrackGlobals *)&field_script_state).keys[track + 3][next].y0 - (*(TrackGlobals *)&field_script_state).keys[track + 3][cur].y0) + (*(TrackGlobals *)&field_script_state).keys[track + 3][cur].y0;
                z0 = t * ((*(TrackGlobals *)&field_script_state).keys[track + 3][next].z0 - (*(TrackGlobals *)&field_script_state).keys[track + 3][cur].z0) + (*(TrackGlobals *)&field_script_state).keys[track + 3][cur].z0;
            }
            x1 = t * ((*(TrackGlobals *)&field_script_state).keys[track + 3][next].x1 - (*(TrackGlobals *)&field_script_state).keys[track + 3][cur].x1) + (*(TrackGlobals *)&field_script_state).keys[track + 3][cur].x1;
            y1 = t * ((*(TrackGlobals *)&field_script_state).keys[track + 3][next].y1 - (*(TrackGlobals *)&field_script_state).keys[track + 3][cur].y1) + (*(TrackGlobals *)&field_script_state).keys[track + 3][cur].y1;
            z1 = t * ((*(TrackGlobals *)&field_script_state).keys[track + 3][next].z1 - (*(TrackGlobals *)&field_script_state).keys[track + 3][cur].z1) + (*(TrackGlobals *)&field_script_state).keys[track + 3][cur].z1;
            x2 = t * ((*(TrackGlobals *)&field_script_state).keys[track + 3][next].x2 - (*(TrackGlobals *)&field_script_state).keys[track + 3][cur].x2) + (*(TrackGlobals *)&field_script_state).keys[track + 3][cur].x2;
            y2 = t * ((*(TrackGlobals *)&field_script_state).keys[track + 3][next].y2 - (*(TrackGlobals *)&field_script_state).keys[track + 3][cur].y2) + (*(TrackGlobals *)&field_script_state).keys[track + 3][cur].y2;
            if ((*(TrackGlobals *)&field_script_state).flickerMode[track + 3] == 1) {
                s32 steadiness = (*(TrackGlobals *)&field_script_state).flickerSteadiness[track + 3];
                f32 flicker;
                if (steadiness > 100) {
                    steadiness = 100;
                }
                flicker = 0.01f * ((f32)(100 - steadiness) * ((1.0f / 32768.0f) * (f32)game_rand()));
                z1 -= z1 * flicker;
                x2 -= x2 * flicker;
                y2 -= y2 * flicker;
            }
            scene_light_set_numbered(track, 1, x0, y0, z0, x1, y1, z1, x2, y2);
            (*(TrackGlobals *)&field_script_state).elapsed[track + 3]++;
            if ((*(TrackGlobals *)&field_script_state).elapsed[track + 3] >= (*(TrackGlobals *)&field_script_state).total[track + 3]) {
                (*(TrackGlobals *)&field_script_state).elapsed[track + 3] = (*(TrackGlobals *)&field_script_state).keys[track + 3][0].duration + 1;
            }
        }
    }
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x80211D90: advance the scripted rumble sequence --- */

/*
 * Departure from the decomp: the word at field_script_state+0x828 is the pad channel handle (active_pad_index or -1, an
 * s32 in field_script_runtime_tick, field_script_runtime_reset and script_cmd_load_pair_table), so it is an s32 here and in the
 * rumble_apply_packet / rumble_stop_and_clear prototypes, as their other callers declare them, instead
 * of a pointer that would move every later field on a 64-bit host (field_script_state
 * keeps its retail layout, config/data_layouts.json).
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * Copies the current key's two bytes (4-byte keys at +0x848: u8, s8, u16 duration)
 * into the target at +0xC48 and counts the frame. While the frame is not a multiple
 * of duration + 1 it re-applies the target (rumble_apply_packet). Otherwise it steps to the
 * next key; an end key (duration 0) with a zero second byte restarts the sequence,
 * one with a non-zero byte counts a loop and, at the loop limit, stops the motor
 * (rumble_stop_and_clear) and sets the status at +0x82C to 4. It then applies the target and
 * restarts the frame count.
 */

void script_rumble_advance(void)
{
    ScriptRumbleAdvanceState *state;
    u32 frame;
    u32 offset;
    u32 step;
    u8 *durations;
    u8 *seconds;

    state = &(*(ScriptRumbleAdvanceState *)&field_script_state);
    durations = state->keys_848 + 2;
    seconds = state->keys_848 + 1;
    step = state->step_842;
    offset = step * 4;
    state->target_C48.first_02 = state->keys_848[offset];
    state->target_C48.second_03 = seconds[offset];
    frame = ++state->frame_83C;
    if (frame % (*(u16 *)&durations[offset] + 1) != 0) {
        rumble_apply_packet(state->handle_828, &state->target_C48);
        return;
    }
    step++;
    state->step_842 = step;
    offset = (u16)step * 4;
    if (*(u16 *)&durations[offset] == 0) {
        if ((s8)seconds[offset] == 0) {
            state->step_842 = 0;
            rumble_apply_packet(state->handle_828, &state->target_C48);
            state->frame_83C = 0;
            return;
        }
        state->loops_844++;
        if (state->loops_844 >= state->limit_838) {
            rumble_stop_and_clear(state->handle_828);
            (*(ScriptRumbleAdvanceState *)&field_script_state).status_82C = 4;
            return;
        }
        state->step_842 = 0;
    }
    rumble_apply_packet((*(ScriptRumbleAdvanceState *)&field_script_state).handle_828, &(*(ScriptRumbleAdvanceState *)&field_script_state).target_C48);
    state->frame_83C = 0;
}
