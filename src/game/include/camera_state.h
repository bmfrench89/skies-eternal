/*
 * The field camera's state, field_camera_state (0x330 bytes of .bss), at its retail layout.
 * Its units disagree about the record (config/retail_data.json lists conflicts with
 * CameraLookModeEnterGate, FieldCameraTaskCreateState and CameraSetEnabledState): field_camera_task_create clears +0x108 and
 * +0x128 as 32-bit words and the mode handlers index it by retail offsets, while the
 * camera task field_camera_task, its initialiser camera_state_init and several handlers declare
 * pointers there, which on the host move every later field and run past the 0x330
 * bytes. The record keeps retail layout, and the words that hold addresses are guest
 * addresses (decision 0008):
 *   +0x0EC the gaze task (field_record_spawned_object, a MEM1 task; camera_gaze_point),
 *   +0x108 the main collision volume list (collision_list_new_capsule; camera_state_init),
 *   +0x110, +0x11C mode 7's two path chunks (entries of a field record's chunk list,
 *          which are guest addresses in the file already; camera_kind7_setup, camera_kind7_update_paths),
 *   +0x128 the marker collision volume list (collision_list_new_sphere; camera_state_init).
 * +0x74 is an angle and +0x10C camera_input_step's s32 input step, not addresses. The
 * camera task reaches the record through its slot 0 (task.h), a host pointer.
 * Port rule: preserve retail ABI and data assumptions; Decision 0008.
 */

#ifndef SKIES_CAMERA_STATE_H
#define SKIES_CAMERA_STATE_H

#include "guest.h"

typedef struct SkiesCameraState {
    short kind_00;
    short flags_02;
    unsigned char pad_04[0xE8 - 0x04];
    unsigned int gaze_id_E8;
    GuestPtr gaze_EC;               /* the gaze task */
    unsigned char pad_F0[0x108 - 0xF0];
    GuestPtr resource_108;          /* main collision volume list */
    int input_10C;                  /* camera_input_step's input step */
    GuestPtr path_110;              /* mode 7 path chunk */
    float frame_114;
    float frame_step_118;
    GuestPtr path_11C;              /* mode 7 offset path chunk */
    float frame_120;
    float frame_step_124;
    GuestPtr marker_128;            /* marker collision volume list */
    short motion_12C;
    unsigned char pad_12E[0x330 - 0x12E];
} SkiesCameraState;

_Static_assert(__builtin_offsetof(SkiesCameraState, gaze_EC) == 0xEC, "the gaze task is retail +0xEC");
_Static_assert(__builtin_offsetof(SkiesCameraState, resource_108) == 0x108, "the main resource is retail +0x108");
_Static_assert(__builtin_offsetof(SkiesCameraState, input_10C) == 0x10C, "the input step is retail +0x10C");
_Static_assert(__builtin_offsetof(SkiesCameraState, path_110) == 0x110, "the first path is retail +0x110");
_Static_assert(__builtin_offsetof(SkiesCameraState, path_11C) == 0x11C, "the second path is retail +0x11C");
_Static_assert(__builtin_offsetof(SkiesCameraState, marker_128) == 0x128, "the marker resource is retail +0x128");
_Static_assert(__builtin_offsetof(SkiesCameraState, motion_12C) == 0x12C, "the motion word is retail +0x12C");
_Static_assert(sizeof(SkiesCameraState) == 0x330, "the camera state keeps its retail 0x330 bytes");

/* A camera state the decomp addresses as bytes (`u8 *object`), seen at its retail layout. */
#define SKIES_CAMERA(object) ((SkiesCameraState *)(object))

#endif
