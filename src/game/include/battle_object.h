/*
 * The battle object and the battle state (docs/decisions/0010-battle-objects-and-data.md).
 *
 * A battle object is the slot-0 payload of a battle task. Its creators (battle_character_create_object,
 * battle_effect_character_create, and the stage, command and effect creators that build the same shape)
 * allocate 0x58 retail bytes: a 0x4C-byte model reference, a pointer at +0x4C and an
 * 8-byte tail. About 336 decomp views declare `u8 pad[0x4C]; State *state;`, which the
 * host compiles to a pointer at +0x50, so the object keeps that host shape:
 *   +0x00..+0x4B  the retail model reference (battle_model_reference_fill), pointers as guest addresses
 *   +0x4C         unused (alignment)
 *   +0x50         HOST pointer: the battle state (or the kind's own record)
 *   +0x58         the retail tail, retail +0x50..+0x57
 * and is allocated at sizeof(BattleObject). Overrides that read raw retail +0x4C read
 * +0x50, and raw retail +0x50/+0x54 read +0x58/+0x5C. The other battle task payloads of
 * the same retail shape (words up to +0x4B, a pointer at +0x4C, a tail) keep this host
 * shape too: the stage objects (battle_stage_object_create, battle_stage_state) and the group-3 command
 * payloads (fn_80038xxx..fn_8003Dxxx and their callbacks). Their own words below +0x4C
 * are 4-byte slots, so a pointer there is a guest address.
 *
 * The battle state is 0x29C bytes (arena_allocate_filled(.., 0x29C)) in retail layout; every
 * pointer member is a guest address (decision 0008). Fields named here are the ones
 * the decomp's views agree on; the slots are listed with what they hold. The other
 * +0x4C pointees (command child records, the stage objects' 0x54-byte extra record)
 * also keep retail layout with guest addresses, so their creators' retail sizes hold.
 *
 * Port rule: preserve retail ABI and data assumptions.
 */

#ifndef SKIES_OVERRIDE_BATTLE_OBJECT_H
#define SKIES_OVERRIDE_BATTLE_OBJECT_H

#include "guest.h"
#include "vec3f.h"

/*
 * battle_model_reference_fill's output, 0x4C bytes. Its creators memset it, set the scale to 1 and
 * fill the slots from the registry node (battle_resource_node_find_or_load_empty) and its model entry
 * (battle_model_record_first_chunk_item). Kinds that are not models (stage objects, command payloads) keep
 * their own words in the same 4-byte slots; any pointer among them is a guest address.
 */
typedef struct BattleModelRef {
    GuestPtr model;          /* the entry's model (NJS object) */
    unsigned int word_04;
    GuestPtr textures;       /* the entry's texture resource, or the container's */
    unsigned int word_0C;       /* stage objects: auxiliary record (a guest address) */
    GuestPtr resource_node;         /* the registry node (BattleResourceNode, battle_resource_node_find_or_load_empty) */
    short model_node_count;             /* node count (battle_tree_count_nodes) */
    short id_16;
    unsigned char bytes_18[4];
    union { Vec3f position; float position_xyz[3]; };             /* a character's place in the battle's world; other kinds keep their own words here */
    union { int rotation[3]; unsigned int rotation_words[3]; };            /* 16-bit turns about x, y and z; [1] is the facing */
    union { float scale[3]; Vec3f scale_vector; };
    unsigned int textures_loaded;     /* texture_cache_register_list's s32 status for resource_08's textures */
    union { unsigned int word_44; unsigned char mode_44; };
    GuestPtr secondary_48;      /* mode 3: the container's resource */
} BattleModelRef;

typedef struct BattleState BattleState;

typedef struct BattleObject {
    BattleModelRef ref;      /* retail +0x00 */
    unsigned int unused_4C;
    BattleState *state;      /* retail +0x4C, a host pointer */
    unsigned char tail_58[8];   /* retail +0x50 */
} BattleObject;

/* The battle state, retail layout. A member named for its offset is not understood yet. */
struct BattleState {
    union { signed char slot; unsigned char slot_unsigned; };  /* the character's slot: its index in battle_slots and battle_members (or the parent's kind) */
    unsigned char byte_01;
    short id_02;
    union { signed char secondary_04; unsigned char secondary_04_unsigned; };  /* secondary id (battle_object_copy_registry_position) */
    unsigned char byte_05;
    short event;                  /* the event the character is in (2 idle, 6 walking, 0x0B hit reaction); battle_access.c */
    short event_alternate;                  /* the event's alternate: what events 0x18, 0x19, 0x1D and 0x1E are done with, else -1 */
    short saved_event;                  /* the event kept while flag 0x100000 of +0xEC is set (battle_actor_choose_and_queue_command) */
    short target_0C;                    /* the event and alternate whose files were asked for */
    short target_0E;
    short stored_10;
    short event_step;                   /* the step of the event's handler; 0 when an event starts */
    short event_14;
    short alternate_16;
    short scripted_event;               /* the event and alternate taken while flag 0x40000000 of +0xEC is set */
    short scripted_event_alternate;
    short previous_event;               /* the event before the current one */
    unsigned char bytes_1E[0x2];
    short value_20;
    unsigned char bytes_22[0x2];
    short value_24;
    short value_26;
    unsigned char bytes_28[0xA];
    short value_32;
    short value_34;
    unsigned char bytes_36[0x2];
    int value_38;
    short values_3C[3];
    signed char state_42;
    unsigned char bytes_43[0x1];
    unsigned int member_status;         /* copied from the slot's battle member's status */
    signed char reaction_waits_for;     /* the slot a hit reaction waits for (battle_slot_reaction_waits_for) */
    unsigned char bytes_49[0x1];
    short value_4A;
    short value_4C;
    unsigned char bytes_4E[0x2];
    unsigned int flags_50;
    unsigned char bytes_54[0x6];
    union { unsigned char byte_5A; signed char byte_5A_signed; };
    unsigned char bytes_5B[0x1];
    GuestPtr clip;                    /* the motion's clip record */
    GuestPtr blend;                    /* the clip blended with it, or 0 */
    short value_64;
    unsigned char bytes_66[0x2];
    float frame;                        /* the motion's frame (battle_character_draw_for_record) */
    float pose_step;                    /* what the frame gains a draw between the two inline poses */
    int motion_done;                    /* set when the motion reaches its last frame */
    unsigned int pose_74[4];            /* inline poses drawn in place of a clip */
    unsigned int pose_84[4];
    unsigned char bytes_94[0x48];
    GuestPtr records;                /* the .std motion records (0x18 stride) */
    GuestPtr event_handler;               /* the event's handler, a retail function address */
    short record_index;                 /* the motion record in use */
    short record_E6;
    short previous_record_index;        /* the motion record before it */
    short drawn_record_index;           /* the record the last draw was given */
    unsigned int flags_EC;
    unsigned int flags_F0;
    unsigned int flags_F4;
    unsigned char bytes_F8[0xC];
    float move_step[3];                 /* what a move adds to the place a tick (battle_actor_move_finished) */
    float move_target[3];               /* and the place it stops at: x and z are read there, not y */
    float yaw;                          /* degrees, stepped toward yaw_target by yaw_step (battle_cut_lead_task) */
    float yaw_target;
    float yaw_step;
    float value_128;
    float value_12C;
    float value_130;
    unsigned int action_ended;          /* set when the character's action ends, cleared when one starts */
    short timer_138;
    unsigned char bytes_13A[0x2];
    Vec3f position_13C;                 /* what battle_character_copy_position gives */
    unsigned char bytes_148[0xC];
    GuestPtr model;                 /* the model's node tree */
    GuestPtr resource_158;
    float height;                       /* battle_character_height_above_position */
    float value_160;
    float fade;                         /* 0 drawn in full, down to -1 not drawn (battle_character_push_draw_context) */
    unsigned char bytes_168[0x8];
    unsigned int flags_170;
    unsigned int flags_174;
    unsigned int flags_178;
    unsigned char bytes_17C[0x60];
    GuestPtr owner_1DC;                 /* the parent / owner task (battle_state +0x08) */
    GuestPtr tasks_1E0[3];              /* child tasks (battle_attachment_model_task) */
    unsigned int flags_1EC;
    unsigned int flags_1F0;
    GuestPtr model_1F4;
    short value_1F8;
    unsigned char bytes_1FA[0x2];
    GuestPtr matrix_1FC;
    unsigned char bytes_200[0x4];
    short value_204;
    unsigned char bytes_206[0x2];
    float value_208;
    short queued_event;                 /* the event, alternate and file pair queued for the turn's owner */
    short queued_event_alternate;
    short queued_target_210;
    short queued_target_212;
    unsigned char bytes_214[0x4];
    GuestPtr destination_218;
    unsigned char bytes_21C[0xC];
    GuestPtr resource_228;
    unsigned char bytes_22C[0x54];
    int angles_280[3];                  /* s32 rotation angles (battle_character_draw_second_pass) */
    unsigned char bytes_28C[0x4];
    GuestPtr records_290;               /* battle_command_set_pose_task */
    short slot_294;
    unsigned char bytes_296[0x2];
    GuestPtr list_298;
};

#define BATTLE_STATE_SIZE 0x29C

_Static_assert(sizeof(BattleModelRef) == 0x4C, "the model reference is 0x4C retail bytes");
_Static_assert(__builtin_offsetof(BattleModelRef, resource_node) == 0x10, "handle at +0x10");
_Static_assert(__builtin_offsetof(BattleModelRef, position) == 0x1C, "position at +0x1C");
_Static_assert(__builtin_offsetof(BattleModelRef, rotation) == 0x28, "rotation at +0x28");
_Static_assert(__builtin_offsetof(BattleModelRef, scale) == 0x34, "scale at +0x34");
_Static_assert(__builtin_offsetof(BattleModelRef, textures_loaded) == 0x40, "texture status at +0x40");
_Static_assert(__builtin_offsetof(BattleModelRef, secondary_48) == 0x48, "secondary at +0x48");
_Static_assert(sizeof(BattleObject) == 0x60, "the host battle object is 0x60 bytes");
_Static_assert(__builtin_offsetof(BattleObject, state) == 0x50, "`u8 pad[0x4C]; State *` lands at +0x50");
_Static_assert(__builtin_offsetof(BattleObject, tail_58) == 0x58, "the retail tail follows the state");
_Static_assert(sizeof(BattleState) == BATTLE_STATE_SIZE, "the battle state is 0x29C retail bytes");

_Static_assert(__builtin_offsetof(BattleState, slot) == 0x0, "state +0x0");
_Static_assert(__builtin_offsetof(BattleState, byte_01) == 0x1, "state +0x1");
_Static_assert(__builtin_offsetof(BattleState, id_02) == 0x2, "state +0x2");
_Static_assert(__builtin_offsetof(BattleState, secondary_04) == 0x4, "state +0x4");
_Static_assert(__builtin_offsetof(BattleState, byte_05) == 0x5, "state +0x5");
_Static_assert(__builtin_offsetof(BattleState, event) == 0x6, "state +0x6");
_Static_assert(__builtin_offsetof(BattleState, event_alternate) == 0x8, "state +0x8");
_Static_assert(__builtin_offsetof(BattleState, saved_event) == 0xA, "state +0xA");
_Static_assert(__builtin_offsetof(BattleState, target_0C) == 0xC, "state +0xC");
_Static_assert(__builtin_offsetof(BattleState, target_0E) == 0xE, "state +0xE");
_Static_assert(__builtin_offsetof(BattleState, stored_10) == 0x10, "state +0x10");
_Static_assert(__builtin_offsetof(BattleState, event_step) == 0x12, "state +0x12");
_Static_assert(__builtin_offsetof(BattleState, event_14) == 0x14, "state +0x14");
_Static_assert(__builtin_offsetof(BattleState, alternate_16) == 0x16, "state +0x16");
_Static_assert(__builtin_offsetof(BattleState, scripted_event) == 0x18, "state +0x18");
_Static_assert(__builtin_offsetof(BattleState, scripted_event_alternate) == 0x1A, "state +0x1A");
_Static_assert(__builtin_offsetof(BattleState, previous_event) == 0x1C, "state +0x1C");
_Static_assert(__builtin_offsetof(BattleState, value_20) == 0x20, "state +0x20");
_Static_assert(__builtin_offsetof(BattleState, value_24) == 0x24, "state +0x24");
_Static_assert(__builtin_offsetof(BattleState, value_26) == 0x26, "state +0x26");
_Static_assert(__builtin_offsetof(BattleState, value_32) == 0x32, "state +0x32");
_Static_assert(__builtin_offsetof(BattleState, value_34) == 0x34, "state +0x34");
_Static_assert(__builtin_offsetof(BattleState, value_38) == 0x38, "state +0x38");
_Static_assert(__builtin_offsetof(BattleState, values_3C) == 0x3C, "state +0x3C");
_Static_assert(__builtin_offsetof(BattleState, state_42) == 0x42, "state +0x42");
_Static_assert(__builtin_offsetof(BattleState, member_status) == 0x44, "state +0x44");
_Static_assert(__builtin_offsetof(BattleState, reaction_waits_for) == 0x48, "state +0x48");
_Static_assert(__builtin_offsetof(BattleState, value_4A) == 0x4A, "state +0x4A");
_Static_assert(__builtin_offsetof(BattleState, value_4C) == 0x4C, "state +0x4C");
_Static_assert(__builtin_offsetof(BattleState, flags_50) == 0x50, "state +0x50");
_Static_assert(__builtin_offsetof(BattleState, byte_5A) == 0x5A, "state +0x5A");
_Static_assert(__builtin_offsetof(BattleState, clip) == 0x5C, "state +0x5C");
_Static_assert(__builtin_offsetof(BattleState, blend) == 0x60, "state +0x60");
_Static_assert(__builtin_offsetof(BattleState, value_64) == 0x64, "state +0x64");
_Static_assert(__builtin_offsetof(BattleState, frame) == 0x68, "state +0x68");
_Static_assert(__builtin_offsetof(BattleState, pose_step) == 0x6C, "state +0x6C");
_Static_assert(__builtin_offsetof(BattleState, motion_done) == 0x70, "state +0x70");
_Static_assert(__builtin_offsetof(BattleState, pose_74) == 0x74, "state +0x74");
_Static_assert(__builtin_offsetof(BattleState, pose_84) == 0x84, "state +0x84");
_Static_assert(__builtin_offsetof(BattleState, records) == 0xDC, "state +0xDC");
_Static_assert(__builtin_offsetof(BattleState, event_handler) == 0xE0, "state +0xE0");
_Static_assert(__builtin_offsetof(BattleState, record_index) == 0xE4, "state +0xE4");
_Static_assert(__builtin_offsetof(BattleState, record_E6) == 0xE6, "state +0xE6");
_Static_assert(__builtin_offsetof(BattleState, previous_record_index) == 0xE8, "state +0xE8");
_Static_assert(__builtin_offsetof(BattleState, drawn_record_index) == 0xEA, "state +0xEA");
_Static_assert(__builtin_offsetof(BattleState, flags_EC) == 0xEC, "state +0xEC");
_Static_assert(__builtin_offsetof(BattleState, flags_F0) == 0xF0, "state +0xF0");
_Static_assert(__builtin_offsetof(BattleState, flags_F4) == 0xF4, "state +0xF4");
_Static_assert(__builtin_offsetof(BattleState, move_step) == 0x104, "state +0x104");
_Static_assert(__builtin_offsetof(BattleState, move_target) == 0x110, "state +0x110");
_Static_assert(__builtin_offsetof(BattleState, yaw) == 0x11C, "state +0x11C");
_Static_assert(__builtin_offsetof(BattleState, yaw_target) == 0x120, "state +0x120");
_Static_assert(__builtin_offsetof(BattleState, yaw_step) == 0x124, "state +0x124");
_Static_assert(__builtin_offsetof(BattleState, value_128) == 0x128, "state +0x128");
_Static_assert(__builtin_offsetof(BattleState, value_12C) == 0x12C, "state +0x12C");
_Static_assert(__builtin_offsetof(BattleState, value_130) == 0x130, "state +0x130");
_Static_assert(__builtin_offsetof(BattleState, action_ended) == 0x134, "state +0x134");
_Static_assert(__builtin_offsetof(BattleState, timer_138) == 0x138, "state +0x138");
_Static_assert(__builtin_offsetof(BattleState, position_13C) == 0x13C, "state +0x13C");
_Static_assert(__builtin_offsetof(BattleState, model) == 0x154, "state +0x154");
_Static_assert(__builtin_offsetof(BattleState, resource_158) == 0x158, "state +0x158");
_Static_assert(__builtin_offsetof(BattleState, height) == 0x15C, "state +0x15C");
_Static_assert(__builtin_offsetof(BattleState, value_160) == 0x160, "state +0x160");
_Static_assert(__builtin_offsetof(BattleState, fade) == 0x164, "state +0x164");
_Static_assert(__builtin_offsetof(BattleState, flags_170) == 0x170, "state +0x170");
_Static_assert(__builtin_offsetof(BattleState, flags_174) == 0x174, "state +0x174");
_Static_assert(__builtin_offsetof(BattleState, flags_178) == 0x178, "state +0x178");
_Static_assert(__builtin_offsetof(BattleState, owner_1DC) == 0x1DC, "state +0x1DC");
_Static_assert(__builtin_offsetof(BattleState, tasks_1E0) == 0x1E0, "state +0x1E0");
_Static_assert(__builtin_offsetof(BattleState, flags_1EC) == 0x1EC, "state +0x1EC");
_Static_assert(__builtin_offsetof(BattleState, flags_1F0) == 0x1F0, "state +0x1F0");
_Static_assert(__builtin_offsetof(BattleState, model_1F4) == 0x1F4, "state +0x1F4");
_Static_assert(__builtin_offsetof(BattleState, value_1F8) == 0x1F8, "state +0x1F8");
_Static_assert(__builtin_offsetof(BattleState, matrix_1FC) == 0x1FC, "state +0x1FC");
_Static_assert(__builtin_offsetof(BattleState, value_204) == 0x204, "state +0x204");
_Static_assert(__builtin_offsetof(BattleState, value_208) == 0x208, "state +0x208");
_Static_assert(__builtin_offsetof(BattleState, queued_event) == 0x20C, "state +0x20C");
_Static_assert(__builtin_offsetof(BattleState, queued_event_alternate) == 0x20E, "state +0x20E");
_Static_assert(__builtin_offsetof(BattleState, queued_target_210) == 0x210, "state +0x210");
_Static_assert(__builtin_offsetof(BattleState, queued_target_212) == 0x212, "state +0x212");
_Static_assert(__builtin_offsetof(BattleState, destination_218) == 0x218, "state +0x218");
_Static_assert(__builtin_offsetof(BattleState, resource_228) == 0x228, "state +0x228");
_Static_assert(__builtin_offsetof(BattleState, angles_280) == 0x280, "state +0x280");
_Static_assert(__builtin_offsetof(BattleState, records_290) == 0x290, "state +0x290");
_Static_assert(__builtin_offsetof(BattleState, slot_294) == 0x294, "state +0x294");
_Static_assert(__builtin_offsetof(BattleState, list_298) == 0x298, "state +0x298");

/* The state of a battle object (host pointer at +0x50). */
#define BATTLE_OBJECT_STATE(object) (((BattleObject *)(object))->state)

#endif
