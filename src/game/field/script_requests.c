/*
 * script_requests: type-6 objects and the task records queued for them..
 */

#include "guest.h"
#include "vec3f.h"
#include "field_actor.h"
#include "field_script_state.h"

typedef unsigned char u8;
typedef signed short s16;
typedef signed int s32;
typedef unsigned short u16;
typedef unsigned int u32;
typedef float f32;

typedef struct ScriptObjectQueueTag0aObject {
    u32 state;
    u8 unknown_04[0x10];
    u32 enabled;
    u16 identifier;
    u16 field_1A;
    Vec3f position;
    u32 field_28;
    u32 field_2C;
    u32 field_30;
    f32 amount;
    u8 unknown_38[0x0C];
} ScriptObjectQueueTag0aObject;

typedef struct ScriptObjectQueueTag0aRecord {
    s32 active;
    u32 field_04;
    u32 handle;
    GuestPtr object_0C;
    u16 field_10;
    u16 field_12;
    u32 field_14;
    u32 field_18;
    GuestPtr field_1C;
    u32 type;
    u32 identifier;
    u32 taggedId;
    GuestPtr object_2C;
    GuestPtr object_30;
} ScriptObjectQueueTag0aRecord;

typedef struct ScriptObjectQueueTag0aEntityState {
    u32 field_00;
    u32 field_04;
    GuestPtr activeObject;
} ScriptObjectQueueTag0aEntityState;

typedef struct ScriptObjectQueueTag0aLookup {
    u8 unknown_00[0x24];
    FieldActor *entity;
} ScriptObjectQueueTag0aLookup;

typedef struct ScriptObjectQueueTag20Object {
    u32 state;
    u8 unknown_04[0x14];
    u16 identifier;
    u16 field_1A;
    u32 field_1C;
    u32 field_20;
    f32 amount;
    f32 value;
    u32 field_2C;
    u8 unknown_30[0x14];
} ScriptObjectQueueTag20Object;

typedef struct ScriptObjectQueueTag12Object {
    u32 state;
    u8 unknown_04[0x14];
    u16 identifier;
    u16 field_1A;
    u32 field_1C;
    u32 field_20;
    f32 amount;
    u8 unknown_28[0x1C];
} ScriptObjectQueueTag12Object;

typedef struct ScriptObjectQueueTag03Object {
    u32 state;
    u8 unknown_04[0x14];
    u16 identifier;
    u16 field_1A;
    u32 field_1C;
    u8 unknown_20[0x24];
} ScriptObjectQueueTag03Object;

typedef struct ScriptPrerequisiteQueueRecord {
    s32 active;
    u32 field_04;
    u32 field_08;
    GuestPtr object;
    u16 field_10;
    u16 field_12;
    u32 field_14;
    u32 field_18;
    u32 field_1C;
    u32 field_20;
    u32 field_24;
    u32 field_28;
    u32 field_2C;
    u32 field_30;
} ScriptPrerequisiteQueueRecord;

typedef struct ScriptObjectQueueTag22Object {
    u32 field_00;
    u32 field_04;
    u16 field_08;
    u16 field_0A;
    u32 field_0C;
    u32 field_10;
    u32 field_14;
    u16 identifier;
    u16 field_1A;
    s32 field_1C;
    f32 first;
    f32 second;
    f32 third;
    u32 field_2C;
    u32 field_30;
    u32 field_34;
    s32 field_38;
    s32 field_3C;
    u32 field_40;
} ScriptObjectQueueTag22Object;

typedef struct ScriptObjectQueueTag22Lookup {
    u8 unknown_00[0x24];
    FieldActor* entity;
} ScriptObjectQueueTag22Lookup;

typedef struct ScriptMessageShowTextRecord {
    u32 field_00;
    u8 pad_04[0x0C];
    unsigned short field_10;
    u8 pad_12[0x06];
    u32 field_18;
    GuestPtr field_1C;
    u8 pad_20[0x10];
    GuestPtr field_30;
} ScriptMessageShowTextRecord;

typedef struct ScriptMessageShowTextObject {
    u32 field_00;
    u32 field_04;
    GuestPtr field_08;
} ScriptMessageShowTextObject;

_Static_assert(sizeof(ScriptObjectQueueTag0aObject) == 0x44, "the posted object is 0x44 bytes");
_Static_assert(sizeof(ScriptObjectQueueTag0aRecord) == 0x34, "a task record is 0x34 bytes");
_Static_assert(__builtin_offsetof(ScriptObjectQueueTag0aEntityState, activeObject) == 0x08, "script state target is retail +0x08");
_Static_assert(__builtin_offsetof(ScriptObjectQueueTag0aLookup, entity) == 0x28, "task slot 0 is at host +0x28 (task.h)");
_Static_assert(sizeof(ScriptObjectQueueTag20Object) == 0x44, "the posted object is 0x44 bytes");
_Static_assert(__builtin_offsetof(ScriptObjectQueueTag0aEntityState, activeObject) == 0x08, "script state target actor is retail +0x08");
_Static_assert(__builtin_offsetof(ScriptObjectQueueTag0aLookup, entity) == 0x28, "task slot 0 is host +0x28 (task.h)");
_Static_assert(sizeof(ScriptObjectQueueTag12Object) == 0x44, "the posted object is 0x44 bytes");
_Static_assert(sizeof(ScriptObjectQueueTag03Object) == 0x44, "the posted object is 0x44 bytes");
_Static_assert(sizeof(ScriptPrerequisiteQueueRecord) == 0x34, "a task record is 0x34 bytes");
_Static_assert(sizeof(ScriptObjectQueueTag22Object) == 0x44, "the posted object is 0x44 bytes");
_Static_assert(__builtin_offsetof(ScriptObjectQueueTag22Lookup, entity) == 0x28, "task slot 0 is host +0x28 (task.h)");
_Static_assert(sizeof(ScriptMessageShowTextRecord) == 0x34, "a task record is 0x34 bytes");
_Static_assert(sizeof(ScriptMessageShowTextObject) == 0xC, "the posted block is 0xC bytes");

extern char script_object_queue_tag22_message[];
extern FieldScriptState field_script_state;
extern char script_message_text_copy[];
extern FieldActor *player_actor;

extern ScriptObjectQueueTag0aLookup *field_index_spawned_object(u32 identifier);
extern void debug_print_compiled_out(char* format, ...);
extern ScriptObjectQueueTag0aObject *arena_allocate_counted_list0(u32 count, u32 size);
extern void *script_slot_object_post(ScriptObjectQueueTag0aRecord *record, u32 identifier);
extern void script_task_record_insert(ScriptObjectQueueTag0aRecord *record);
extern void script_command_post_object(ScriptObjectQueueTag0aRecord *record, u32 type, u32 identifier, u32 tag, u32 instance, ScriptObjectQueueTag0aObject *object);
extern void script_command_post_object_unlinked(ScriptMessageShowTextRecord *record, u32 type, u32 identifier, u32 tag, s16 value, ScriptMessageShowTextObject *object);
extern void fn_8025F120(char *dest, const char *source);

s32 script_object_queue_tag0a(u32 identifier, const Vec3f *position, u32 field_28, u32 field_2C, u32 field_30, s32 amount);
s32 script_object_queue_tag20(u32 identifier, u32 field_1C, u32 field_20, s32 amount, u32 field_2C, f32 value);
s32 script_object_queue_tag12(u32 identifier, u32 field_1C, u32 field_20, s32 amount);
s32 script_object_queue_tag13(u32 identifier, u32 field_1C, u32 field_20, s32 amount);
s32 script_object_queue_tag03(u32 identifier, u32 field_1C);
s32 script_prerequisite_queue(u32 identifier);
s32 script_object_queue_tag22(u32 identifier, s32 field_1C, s32 field_38, s32 field_3C, f32 first, f32 second, f32 third);
int script_message_show_text(const char *source);

/* --- 0x8020F998: create a positioned type-6 object, tag 0xA, and queue a task record for it, after a prerequisite record when the entity has no active object --- */

/*
 * Departure from the decomp: the task records it prepares keep their retail 0x34-byte
 * layout (field_script_runtime_init allocates 0x180 of them in 0x4E00 bytes, and script_task_record_insert
 * copies these stack records into one), so the object linked at +0x0C, +0x2C and
 * +0x30 and the cursor at +0x1C are guest addresses (guest.h), as in script_command_post_object's
 * override, and the post result at +0x08 is field_message_post's u32 answer; the decomp's
 * pointers would make the record 0x48 bytes and the copy would keep only part of it.
 * The entity (a 0x270-byte actor payload) keeps its retail layout (Decision 0009), so
 * its script state slot (+0x1D8) and the state's active object (+0x08) hold guest
 * addresses, read through HOST(); the task field_index_spawned_object returns keeps its actor in
 * slot 0, at host +0x28 (task.h), where the declaration puts it.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * Resolves the entity (player_actor for identifier 0xFFFF, else the field_index_spawned_object
 * lookup's +0x24; a missing lookup skips to creation). When the entity has no
 * active object it queues a prerequisite record (script_slot_object_post, queue tag 0x1A). It
 * then allocates the 0x44-byte object (0 on failure), stores the identifier, the
 * position, the +0x28..+0x30 words and the amount divided by lbl_8034C2C4, clears
 * its state and enables it (+0x14), posts it as type 6 tag 0xA (script_command_post_object), sets
 * the record's queue tag 0x24, active, cursor 0 and +0x10 0, inserts it
 * (script_task_record_insert) and returns 1.
 */

s32 script_object_queue_tag0a(u32 identifier, const Vec3f *position,
                u32 field_28, u32 field_2C, u32 field_30, s32 amount)
{
    ScriptObjectQueueTag0aRecord record;
    ScriptObjectQueueTag0aRecord prerequisite;
    ScriptObjectQueueTag0aObject *object;
    FieldActor *entity;

    if ((u16)identifier == 0xFFFF) {
        entity = player_actor;
    } else {
        ScriptObjectQueueTag0aLookup *lookup = field_index_spawned_object(identifier);

        if (lookup == 0) {
            goto create_object;
        }
        entity = lookup->entity;
    }

    if (entity != 0 && ((ScriptObjectQueueTag0aEntityState *)HOST(entity->node_1D8))->activeObject == 0) {
        if (script_slot_object_post(&prerequisite, (u16)identifier) != 0) {
            prerequisite.field_18 = 0x1A;
            prerequisite.active = 1;
            prerequisite.field_1C = 0;
            prerequisite.field_10 = 0;
            script_task_record_insert(&prerequisite);
        }
    }

create_object:
    object = arena_allocate_counted_list0(1, sizeof(ScriptObjectQueueTag0aObject));
    if (object == 0) {
        return 0;
    }

    record.object_30 = GUEST(object);
    object->identifier = identifier;
    object->position.x = position->x;
    object->position.y = position->y;
    object->position.z = position->z;
    object->field_28 = field_28;
    object->field_2C = field_2C;
    object->field_30 = field_30;
    object->amount = (f32)amount / 100.0f;
    object->state = 0;
    object->enabled = 1;
    script_command_post_object(&record, 6, object->identifier, 0xA,
                field_script_state.next_id, object);
    record.field_18 = 0x24;
    record.active = 1;
    record.field_1C = 0;
    record.field_10 = 0;
    script_task_record_insert(&record);
    return 1;
}

/* --- 0x8020FB10: create a type-6 object, tag 0x20, and queue a task record for it, after a prerequisite record when the entity has no active object --- */

/*
 * Departure from the decomp: the task records it prepares keep their retail 0x34-byte layout
 * (field_script_runtime_init allocates 0x180 of them in 0x4E00 bytes, and script_task_record_insert copies these
 * stack records into one), so the object linked at +0x0C, +0x2C and +0x30 and the
 * cursor at +0x1C are guest addresses (guest.h), as in script_command_post_object's override, and
 * the post result at +0x08 is field_message_post's u32 answer; the decomp's pointers would
 * make the record 0x48 bytes and the copy would keep only part of it.
 * The entity is an actor (0x270-byte payload, retail layout), so its script state
 * slot (+0x1D8) and the state's target actor (+0x08) are guest addresses too; the
 * lookup is the actor's task, whose slot 0 is a host pointer at +0x28 (task.h).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * Resolves the entity (player_actor for identifier 0xFFFF, else the field_index_spawned_object
 * lookup's +0x24; a missing lookup skips to creation). When the entity has no
 * active object it queues a prerequisite record (script_slot_object_post, queue tag 0x1A). It
 * then allocates the 0x44-byte object (0 on failure), stores the identifier, the
 * +0x1C and +0x20 words, the amount divided by lbl_8034C2C4, the value and the
 * +0x2C word, clears its state, posts it as type 6 tag 0x20 (script_command_post_object), sets the
 * record's queue tag 0x1D, active, cursor 0 and +0x10 0, inserts it (script_task_record_insert)
 * and returns 1.
 */

s32 script_object_queue_tag20(u32 identifier, u32 field_1C, u32 field_20,
                s32 amount, u32 field_2C, f32 value)
{
    ScriptObjectQueueTag0aRecord record;
    ScriptObjectQueueTag0aRecord prerequisite;
    ScriptObjectQueueTag20Object *object;
    FieldActor *entity;

    if ((u16)identifier == 0xFFFF) {
        entity = player_actor;
    } else {
        ScriptObjectQueueTag0aLookup *lookup = field_index_spawned_object(identifier);

        if (lookup == 0) {
            goto create_object;
        }
        entity = lookup->entity;
    }

    if (entity != 0 && ((ScriptObjectQueueTag0aEntityState *)HOST(entity->node_1D8))->activeObject == 0) {
        if (script_slot_object_post(&prerequisite, (u16)identifier) != 0) {
            prerequisite.field_18 = 0x1A;
            prerequisite.active = 1;
            prerequisite.field_1C = 0;
            prerequisite.field_10 = 0;
            script_task_record_insert(&prerequisite);
        }
    }

create_object:
    object = arena_allocate_counted_list0(1, sizeof(ScriptObjectQueueTag20Object));
    if (object == 0) {
        return 0;
    }

    record.object_30 = GUEST(object);
    object->identifier = identifier;
    object->field_1C = field_1C;
    object->field_20 = field_20;
    object->amount = (f32)amount / 100.0f;
    object->value = value;
    object->field_2C = field_2C;
    object->state = 0;
    script_command_post_object(&record, 6, object->identifier, 0x20,
                field_script_state.next_id, object);
    record.field_18 = 0x1D;
    record.active = 1;
    record.field_1C = 0;
    record.field_10 = 0;
    script_task_record_insert(&record);
    return 1;
}

/* --- 0x8020FC7C: create a type-6 object, tag 0x12, and queue a task record for it, after a prerequisite record when the entity has no active object --- */

/*
 * Departure from the decomp: the task records it prepares keep their retail 0x34-byte layout
 * (field_script_runtime_init allocates 0x180 of them in 0x4E00 bytes, and script_task_record_insert copies these
 * stack records into one), so the object linked at +0x0C, +0x2C and +0x30 and the
 * cursor at +0x1C are guest addresses (guest.h), as in script_command_post_object's override, and
 * the post result at +0x08 is field_message_post's u32 answer; the decomp's pointers would
 * make the record 0x48 bytes and the copy would keep only part of it.
 * The entity is an actor (0x270-byte payload, retail layout), so its script state
 * slot (+0x1D8) and the state's target actor (+0x08) are guest addresses too; the
 * lookup is the actor's task, whose slot 0 is a host pointer at +0x28 (task.h).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * Resolves the entity (player_actor for identifier 0xFFFF, else the field_index_spawned_object
 * lookup's +0x24; a missing lookup skips to creation). When the entity has no
 * active object it queues a prerequisite record (script_slot_object_post, queue tag 0x1A). It
 * then allocates the 0x44-byte object (0 on failure), stores the identifier, the
 * +0x1C and +0x20 words and the amount divided by lbl_8034C2C4, clears its state,
 * posts it as type 6 tag 0x12 (script_command_post_object), sets the record's queue tag 0x1C,
 * active, cursor 0 and +0x10 0, inserts it (script_task_record_insert) and returns 1.
 */

s32 script_object_queue_tag12(u32 identifier, u32 field_1C, u32 field_20, s32 amount)
{
    ScriptObjectQueueTag0aRecord record;
    ScriptObjectQueueTag0aRecord prerequisite;
    ScriptObjectQueueTag12Object *object;
    FieldActor *entity;

    if ((u16)identifier == 0xFFFF) {
        entity = player_actor;
    } else {
        ScriptObjectQueueTag0aLookup *lookup = field_index_spawned_object(identifier);

        if (lookup == 0) {
            goto create_object;
        }
        entity = lookup->entity;
    }

    if (entity != 0 && ((ScriptObjectQueueTag0aEntityState *)HOST(entity->node_1D8))->activeObject == 0) {
        if (script_slot_object_post(&prerequisite, (u16)identifier) != 0) {
            prerequisite.field_18 = 0x1A;
            prerequisite.active = 1;
            prerequisite.field_1C = 0;
            prerequisite.field_10 = 0;
            script_task_record_insert(&prerequisite);
        }
    }

create_object:
    object = arena_allocate_counted_list0(1, sizeof(ScriptObjectQueueTag12Object));
    if (object == 0) {
        return 0;
    }

    record.object_30 = GUEST(object);
    object->identifier = identifier;
    object->field_1C = field_1C;
    object->field_20 = field_20;
    object->amount = (f32)amount / 100.0f;
    object->state = 0;
    script_command_post_object(&record, 6, object->identifier, 0x12,
                field_script_state.next_id, object);
    record.field_18 = 0x1C;
    record.active = 1;
    record.field_1C = 0;
    record.field_10 = 0;
    script_task_record_insert(&record);
    return 1;
}

/* --- 0x8020FDE0: create a type-6 object, tag 0x13, and queue a task record for it, after a prerequisite record when the entity has no active object --- */

/*
 * Departure from the decomp: the task records it prepares keep their retail 0x34-byte layout
 * (field_script_runtime_init allocates 0x180 of them in 0x4E00 bytes, and script_task_record_insert copies these
 * stack records into one), so the object linked at +0x0C, +0x2C and +0x30 and the
 * cursor at +0x1C are guest addresses (guest.h), as in script_command_post_object's override, and
 * the post result at +0x08 is field_message_post's u32 answer; the decomp's pointers would
 * make the record 0x48 bytes and the copy would keep only part of it.
 * The entity is an actor (0x270-byte payload, retail layout), so its script state
 * slot (+0x1D8) and the state's target actor (+0x08) are guest addresses too; the
 * lookup is the actor's task, whose slot 0 is a host pointer at +0x28 (task.h).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * Resolves the entity (player_actor for identifier 0xFFFF, else the field_index_spawned_object
 * lookup's +0x24; a missing lookup skips to creation). When the entity has no
 * active object it queues a prerequisite record (script_slot_object_post, queue tag 0x1A). It
 * then allocates the 0x44-byte object (0 on failure), stores the identifier, the
 * +0x1C and +0x20 words and the amount divided by lbl_8034C2C4, clears its state,
 * posts it as type 6 tag 0x13 (script_command_post_object), sets the record's queue tag 0x1D,
 * active, cursor 0 and +0x10 0, inserts it (script_task_record_insert) and returns 1.
 */

s32 script_object_queue_tag13(u32 identifier, u32 field_1C, u32 field_20, s32 amount)
{
    ScriptObjectQueueTag0aRecord record;
    ScriptObjectQueueTag0aRecord prerequisite;
    ScriptObjectQueueTag12Object *object;
    FieldActor *entity;

    if ((u16)identifier == 0xFFFF) {
        entity = player_actor;
    } else {
        ScriptObjectQueueTag0aLookup *lookup = field_index_spawned_object(identifier);

        if (lookup == 0) {
            goto create_object;
        }
        entity = lookup->entity;
    }

    if (entity != 0 && ((ScriptObjectQueueTag0aEntityState *)HOST(entity->node_1D8))->activeObject == 0) {
        if (script_slot_object_post(&prerequisite, (u16)identifier) != 0) {
            prerequisite.field_18 = 0x1A;
            prerequisite.active = 1;
            prerequisite.field_1C = 0;
            prerequisite.field_10 = 0;
            script_task_record_insert(&prerequisite);
        }
    }

create_object:
    object = arena_allocate_counted_list0(1, sizeof(ScriptObjectQueueTag12Object));
    if (object == 0) {
        return 0;
    }

    record.object_30 = GUEST(object);
    object->identifier = identifier;
    object->field_1C = field_1C;
    object->field_20 = field_20;
    object->amount = (f32)amount / 100.0f;
    object->state = 0;
    script_command_post_object(&record, 6, object->identifier, 0x13,
                field_script_state.next_id, object);
    record.field_18 = 0x1D;
    record.active = 1;
    record.field_1C = 0;
    record.field_10 = 0;
    script_task_record_insert(&record);
    return 1;
}

/* --- 0x8020FF44: create a type-6 object, tag 3, and queue a task record for it, after a prerequisite record when the entity has no active object --- */

/*
 * Departure from the decomp: the task records it prepares keep their retail 0x34-byte layout
 * (field_script_runtime_init allocates 0x180 of them in 0x4E00 bytes, and script_task_record_insert copies these
 * stack records into one), so the object linked at +0x0C, +0x2C and +0x30 and the
 * cursor at +0x1C are guest addresses (guest.h), as in script_command_post_object's override, and
 * the post result at +0x08 is field_message_post's u32 answer; the decomp's pointers would
 * make the record 0x48 bytes and the copy would keep only part of it.
 * The entity is an actor (0x270-byte payload, retail layout), so its script state
 * slot (+0x1D8) and the state's target actor (+0x08) are guest addresses too; the
 * lookup is the actor's task, whose slot 0 is a host pointer at +0x28 (task.h).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * Resolves the entity (player_actor for identifier 0xFFFF, else the field_index_spawned_object
 * lookup's +0x24; a missing lookup skips to creation). When the entity has no
 * active object it queues a prerequisite record (script_slot_object_post, queue tag 0x1A). It
 * then allocates the 0x44-byte object (0 on failure), stores the identifier and the
 * +0x1C word, clears its state, posts it as type 6 tag 3 (script_command_post_object), sets the
 * record's queue tag 0x61, active, cursor 0 and +0x10 0, inserts it (script_task_record_insert)
 * and returns 1.
 */

s32 script_object_queue_tag03(u32 identifier, u32 field_1C)
{
    ScriptObjectQueueTag0aRecord record;
    ScriptObjectQueueTag0aRecord prerequisite;
    ScriptObjectQueueTag03Object *object;
    FieldActor *entity;

    if ((u16)identifier == 0xFFFF) {
        entity = player_actor;
    } else {
        ScriptObjectQueueTag0aLookup *lookup = field_index_spawned_object(identifier);

        if (lookup == 0) {
            goto create_object;
        }
        entity = lookup->entity;
    }

    if (entity != 0 && ((ScriptObjectQueueTag0aEntityState *)HOST(entity->node_1D8))->activeObject == 0) {
        if (script_slot_object_post(&prerequisite, (u16)identifier) != 0) {
            prerequisite.field_18 = 0x1A;
            prerequisite.active = 1;
            prerequisite.field_1C = 0;
            prerequisite.field_10 = 0;
            script_task_record_insert(&prerequisite);
        }
    }

create_object:
    object = arena_allocate_counted_list0(1, sizeof(ScriptObjectQueueTag03Object));
    if (object == 0) {
        return 0;
    }

    record.object_30 = GUEST(object);
    object->identifier = identifier;
    object->field_1C = field_1C;
    object->state = 0;
    script_command_post_object(&record, 6, object->identifier, 3,
                field_script_state.next_id, object);
    record.field_18 = 0x61;
    record.active = 1;
    record.field_1C = 0;
    record.field_10 = 0;
    script_task_record_insert(&record);
    return 1;
}

/* --- 0x80210064: queue a prerequisite task record for an identifier --- */

/*
 * Departure from the decomp: the task record it prepares keeps its retail 0x34-byte layout
 * (field_script_runtime_init allocates 0x180 of them in 0x4E00 bytes, and script_task_record_insert copies this
 * stack record into one), so the object script_slot_object_post links at +0x0C is a guest
 * address (guest.h), as in script_slot_object_post's override; the decomp's `void *` makes the
 * record 0x38 bytes and moves every later field, so the copy would read the queue
 * tag, cursor and post words 4 bytes off.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * Creates the slot-resolved type-6 object and posts it into the record (script_slot_object_post,
 * identifier truncated to 16 bits); returns 0 when that fails. Otherwise it sets the
 * record's queue tag 0x1A, active, cursor 0 and +0x10 0, inserts it (script_task_record_insert)
 * and returns 1.
 */

s32 script_prerequisite_queue(u32 identifier) {
    ScriptPrerequisiteQueueRecord record;

    if (((void* (*)(ScriptPrerequisiteQueueRecord *, u32))script_slot_object_post)(&record, (u16)identifier) == 0) {
        return 0;
    }

    record.field_18 = 0x1A;
    record.active = 1;
    record.field_1C = 0;
    record.field_10 = 0;
    script_task_record_insert(&record);
    return 1;
}

/* --- 0x802100C8: create a type-6 object, tag 0x22, and queue a task record for it, after a prerequisite record when the entity has no active object --- */

/*
 * Departure from the decomp: the task records it prepares keep their retail 0x34-byte layout
 * (field_script_runtime_init allocates 0x180 of them in 0x4E00 bytes, and script_task_record_insert copies these
 * stack records into one), so the object linked at +0x0C, +0x2C and +0x30 and the
 * cursor at +0x1C are guest addresses (guest.h), as in script_command_post_object's override, and
 * the post result at +0x08 is field_message_post's u32 answer; the decomp's pointers would
 * make the record 0x48 bytes and the copy would keep only part of it. Retail only
 * logs a failed allocation (script_object_queue_tag22_message) and goes on to write through the null
 * object; the override keeps that.
 * The entity is an actor (0x270-byte payload, retail layout), so its script state
 * slot (+0x1D8) and the state's target actor (+0x08) are guest addresses too; the
 * lookup is the actor's task, whose slot 0 is a host pointer at +0x28 (task.h).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * Resolves the entity (player_actor for identifier 0xFFFF, else the field_index_spawned_object
 * lookup's +0x24; a missing lookup skips to creation). When the entity has no
 * active object it queues a prerequisite record (script_slot_object_post, queue tag 0x1A). It
 * then allocates the 0x44-byte object, stores the identifier, the sign-extended
 * halfwords at +0x1C, +0x38 and +0x3C (0x7FFFFFFF in +0x1C or +0x38 becomes 0) and
 * three floats at +0x20..+0x28, clears its state, posts it as type 6 tag 0x22
 * (script_command_post_object), sets the record's queue tag 0x86, active, cursor 0 and +0x10 0,
 * inserts it (script_task_record_insert) and returns 1.
 */

s32 script_object_queue_tag22(u32 identifier, s32 field_1C, s32 field_38, s32 field_3C,
                f32 first, f32 second, f32 third) {
    ScriptObjectQueueTag0aRecord record;
    ScriptObjectQueueTag0aRecord oldRecord;
    ScriptObjectQueueTag22Object* object;
    FieldActor* entity;
    u16 shortIdentifier;

    shortIdentifier = (u16)identifier;
    if (shortIdentifier == 0xFFFF) {
        entity = player_actor;
    } else {
        ScriptObjectQueueTag22Lookup* lookup = field_index_spawned_object(shortIdentifier);

        if (lookup == 0) {
            goto create_object;
        }
        entity = lookup->entity;
    }

    if (entity != 0 && ((ScriptObjectQueueTag0aEntityState *)HOST(entity->node_1D8))->activeObject == 0) {
        if (((void* (*)(ScriptObjectQueueTag0aRecord *, u32))script_slot_object_post)(&oldRecord, shortIdentifier) != 0) {
            oldRecord.field_18 = 0x1A;
            oldRecord.active = 1;
            oldRecord.field_1C = 0;
            oldRecord.field_10 = 0;
            script_task_record_insert(&oldRecord);
        }
    }

create_object:
    object = arena_allocate_counted_list0(1, sizeof(ScriptObjectQueueTag22Object));
    if (object == 0) {
        debug_print_compiled_out(script_object_queue_tag22_message);
    }

    record.object_30 = GUEST(object);
    object->identifier = identifier;
    object->field_1C = (s16)field_1C;
    object->first = first;
    object->second = second;
    object->third = third;
    object->field_38 = (s16)field_38;
    object->field_3C = (s16)field_3C;

    if (object->field_38 == 0x7FFFFFFF) {
        object->field_38 = 0;
    }
    if (object->field_1C == 0x7FFFFFFF) {
        object->field_1C = 0;
    }
    object->field_00 = 0;

    script_command_post_object(&record, 6, object->identifier, 0x22,
                field_script_state.next_id, object);
    record.field_18 = 0x86;
    record.active = 1;
    record.field_1C = 0;
    record.field_10 = 0;
    script_task_record_insert(&record);
    return 1;
}

/* --- 0x8021026C: show a text as a script message: copy it, post it as a type-5 block and queue a task record for it --- */

/*
 * Departure from the decomp: the task record keeps
 * its retail 0x34-byte layout (field_script_runtime_init allocates 0x180 of them in 0x4E00 bytes,
 * and script_task_record_insert copies this stack record into one), so the block at +0x30 is a
 * guest address (guest.h), as in script_command_parse's override; the decomp's pointer makes
 * the record 0x38 bytes and the copy would keep only its low half. The posted block
 * is a 0xC-byte heap allocation that the receiver reads, so its text pointer at
 * +0x08 is a guest address as well (script_message_text_copy is retail .bss, so it reads as its
 * retail address), as in script_cmd_sennin's override; a host pointer would not fit in the
 * block.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * Returns 0 for a null text. Otherwise it copies the text into script_message_text_copy
 * (fn_8025F120), allocates the 0xC-byte block (0 on failure), links it at record
 * +0x30, clears its state and points it at the copy, posts it as type 5
 * (script_command_post_object_unlinked), sets the record's queue tag 0x18, active, cursor 0 and +0x10 0,
 * inserts it (script_task_record_insert), sets the busy word at field_script_state+0x15C8 and returns 1.
 */

int script_message_show_text(const char *source)
{
    ScriptMessageShowTextRecord record;
    ScriptMessageShowTextObject *object;

    if (source == 0) {
        return 0;
    }

    fn_8025F120(script_message_text_copy, source);
    object = arena_allocate_counted_list0(1, 0x0C);
    if (object == 0) {
        return 0;
    }

    record.field_30 = GUEST(object);
    object->field_00 = 0;
    object->field_08 = GUEST(script_message_text_copy);
    script_command_post_object_unlinked(&record, 5, 0, 0, (*(FieldScriptState *)&field_script_state).next_id, object);
    record.field_18 = 0x18;
    record.field_00 = 1;
    record.field_1C = 0;
    record.field_10 = 0;
    script_task_record_insert(&record);
    (*(FieldScriptState *)&field_script_state).paused_u32 = 1;
    return 1;
}
