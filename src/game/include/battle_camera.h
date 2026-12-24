/*
 * The battle camera: its globals battle_camera_globals (0x244 bytes of .bss, zeroed by
 * battle_field_state_reset) and the 0x17C-byte work area of a camera action, the payload of
 * battle_command_system_camera_task, of which the globals keep a copy at +0x88.
 *
 * Both keep their retail layout (config/data_layouts.json, battle_camera_globals): the
 * camera bodies, the action's owner and its command record are guest addresses
 * (decision 0008).
 */

#ifndef SKIES_BATTLE_CAMERA_H
#define SKIES_BATTLE_CAMERA_H

#include "vec3f.h"

/* A position, direction or rotation as three floats. */
typedef Vec3f BattleVec3;

/*
 * A camera action's work area (battle_command_sample_start and
 * battle_command_system_camera_start allocate it zeroed and store the owner and the
 * command record). Each action reads its own fields: most keep offset names, because two
 * actions use the same bytes for different things (battle_camera_action_glide_to_target
 * steps a rotation at +0xB0 where battle_camera_action_orbit_then_cut keeps three speeds).
 */
typedef struct BattleCameraBody {
    unsigned char pad_000[0x20];
    BattleVec3 vector_20;
    BattleVec3 vector_2C;
    BattleVec3 vector_38;
    unsigned char pad_044[0x24];
    unsigned int flags_68;
    unsigned int flags_6C;
    short frame_70;          /* the action's frame counter */
    unsigned short pad_072;
    unsigned int owner;      /* guest address: the actor or context the action follows */
    unsigned char pad_078[4];
    signed char indices_7C[8];
    float value_84;
    float distance;
    BattleVec3 vector_8C;
    BattleVec3 vector_98;
    BattleVec3 vector_A4;
    BattleVec3 vector_B0;
    unsigned char pad_0BC[0x18];
    float angle_degrees;
    float value_D8;
    float value_DC;
    float value_E0;
    float value_E4;
    BattleVec3 vector_E8;
    BattleVec3 vector_F4;
    BattleVec3 vector_100;
    short countdown_10C;
    short phase;             /* the action's step */
    short saved_mode;
    short id_112;
    unsigned char pad_114[0x60];
    signed char kind_174;
    signed char kind_175;
    unsigned char pad_176[2];
    unsigned int action;     /* guest address: the command record that started the action */
} BattleCameraBody;

_Static_assert(sizeof(BattleCameraBody) == 0x17C, "the camera body is 0x17C retail bytes");
_Static_assert(__builtin_offsetof(BattleCameraBody, owner) == 0x74, "retail +0x74");
_Static_assert(__builtin_offsetof(BattleCameraBody, phase) == 0x10E, "retail +0x10E");
_Static_assert(__builtin_offsetof(BattleCameraBody, action) == 0x178, "retail +0x178");

/*
 * battle_camera_globals. The evidence for each field is config/data_layouts.json's
 * battle_camera_globals entry.
 */
typedef struct BattleCameraGlobals {
    float matrix[3][4];          /* +0x00: the camera matrix (battle_motion_matrix_apply_for_handle) */
    unsigned char pad_030[0x10];
    unsigned int primary;        /* +0x40: the primary camera body, a guest address */
    unsigned int secondary;      /* +0x44: the secondary camera body, a guest address */
    unsigned int flags;          /* +0x48 */
    BattleVec3 eye;              /* +0x4C (battle_camera_apply_view_with_shake) */
    BattleVec3 target;           /* +0x58 */
    int angles[3];               /* +0x64 */
    BattleVec3 shake_offset;     /* +0x70 (battle_camera_shake_set_offset) */
    float yaw;                   /* +0x7C (battle_camera_shake_set_angles) */
    float pitch;                 /* +0x80 */
    unsigned char pad_084[4];
    BattleCameraBody body;       /* +0x88: a copy of the camera action's work area */
    signed char modes[10];       /* +0x204 (battle_mode_history_and_colours) */
    unsigned char pad_20E[2];
    unsigned int saved_flags[10]; /* +0x210 */
    signed char actors[10];      /* +0x238 */
    unsigned char pad_242[2];
} BattleCameraGlobals;

_Static_assert(sizeof(BattleCameraGlobals) == 0x244, "battle_camera_globals is 0x244 retail bytes");
_Static_assert(__builtin_offsetof(BattleCameraGlobals, body) == 0x88, "retail +0x88");
_Static_assert(__builtin_offsetof(BattleCameraGlobals, saved_flags) == 0x210, "retail +0x210");

#endif
