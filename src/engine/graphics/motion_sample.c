/*
 * motion_sample: sampling a motion's first node, for cameras and paths.
 *
 * motion_sample_first_node samples the first node of a motion (position, rotation, scale) at a
 * frame and says which it has. motion_sample_camera turns a sample into a camera's position
 * and target, motion_drive_targets_from_path drives one or two targets along a path motion, and
 * motion_first_node_difference gives how far the node moves between two frames.
 */

#include "guest.h"
#include "vec3f.h"
#include "route_path.h"

typedef float f32;

typedef double f64;
typedef signed int s32;
typedef unsigned int u32;
typedef unsigned short u16;
typedef unsigned char u8;

typedef struct CameraMotion {
    GuestPtr tracks_00;
    u32 frame_count_04;
    u16 channel_mask_08;
    u16 flags_0A;
} CameraMotion;

typedef struct Animation {
    GuestPtr tracks;
    u32 frame_count;
    u16 channel_mask;
    u16 flags;
} Animation;

typedef struct Vec3i {
    s32 x;
    s32 y;
    s32 z;
} Vec3i;

_Static_assert(sizeof(CameraMotion) == 0xC, "a motion header keeps its retail 12 bytes");
_Static_assert(sizeof(Animation) == 0xC, "a motion header keeps its retail 12 bytes");

extern Vec3f motion_node_origin;

extern void motion_sampler_scale_channel(void *, u32);
extern void motion_sampler_rotation_channel(void *, u32);
extern void motion_sampler_position_channel(void *out, u32 flag);
extern void motion_sampler_select(CameraMotion *anim, f32 frame);
extern void render_matrix_transform_point(void *matrix, Vec3f *in, Vec3f *out);
extern void render_matrix_rotate_zyx(void *matrix, s32 x, s32 y, s32 z);
extern void render_matrix_translate(void *matrix, f32 x, f32 y, f32 z);
extern void render_matrix_set_identity(void *matrix);

u16 motion_sample_camera(CameraMotion *anim, f32 frame, void *eye_out, Vec3f *target_out, s32 *track7_out, s32 *track8_out);
u32 motion_sample_first_node(Animation *anim, void *position, void *rotation, void *scale, f32 frame);
u16 motion_drive_targets_from_path(RoutePath *object, void *first, f32 frame, void *second);
void motion_first_node_difference(Vec3f *out, f32 first_frame, void *anim, f32 second_frame);

/* --- 0x801E7654: camera motion sample --- */

/*
 * Departure from the decomp: the motion keeps its retail layout in its NCAM chunk
 * (model_data.c), {node data word; u32 frame count; u16 channels; u16 flags}, and its
 * node data word and that node's key array words are guest addresses (the POF0
 * relocation model_chunk_apply_pof0 resolved them), read through HOST(). The decomp declares the
 * node data `void *` and truncates it to a u32, which on the host moved the frame
 * count, channels and flags by four bytes (motion_sample_first_node had the same view). Retail
 * leaves the track cursors unset for a kind outside 1..5; the port skips the
 * stepped lookups (channels 6..8) then, leaving their outputs as they were.
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * Kind (flags & 0xF) 1..5 puts the key counts after `kind` key array words. Publishes
 * the motion (motion_sampler_select), then for each channel 0..11 in the mask: 0 interpolates
 * the eye (motion_sampler_position_channel), 6 copies the target from the stepped 16-byte key, 7 and 8
 * copy an s32 from the stepped 8-byte key (index = frame * count / frame count,
 * unclamped). Returns the number of channels in the mask.
 */

/*
 * motion_sample_camera: samples a camera motion's eye, target and two integer tracks at a frame.
 *
 * Game: drives scripted cameras from a Ninja camera motion; the ship battle's camera
 *   (ship_scripted_camera state 2) places its eye and target from it.
 * In: anim, the motion (retail layout {node data, u32 frame count, u16 channels, u16
 *   flags}, guest addresses); frame; eye_out; target_out; track7_out, track8_out,
 *   the two s32 tracks (channels 7 and 8).
 * Out: the number of channels in the motion's mask.
 * Side effects: publishes the motion (motion_sampler_select) and interpolates the eye
 *   (motion_sampler_position_channel).
 * Confirmed: Blackbeard replay vs Dolphin: an unconverted NCAM chunk gave a frame count of
 *   0xF4010000 instead of 500, every sample landed on the last key and the camera sat
 *   inside a hull; after the converter fix the camera matched Dolphin (PR #93;
 *   the development notes "A camera motion left in the disc's byte order").
 */
u16 motion_sample_camera(CameraMotion *anim, f32 frame, void *eye_out, Vec3f *target_out, s32 *track7_out, s32 *track8_out) {
    const u32 *track_ptrs = 0;
    const u32 *track_counts = 0;
    u16 flags;
    s32 kind;
    u32 active_flag;
    s32 channel;
    s32 processed;

    flags = anim->flags_0A;
    /* Kinds 1..5 give the count-table offset; others leave it unset. */
    kind = flags & 0xF;
    if (kind >= 1 && kind <= 5) {
        track_ptrs = (const u32 *)HOST(anim->tracks_00);
        track_counts = track_ptrs + kind;
    }

    /* Interpolator index: 0 = linear, 1 = spline. */
    active_flag = (flags >> 6) & 1;
    motion_sampler_select(anim, frame);

    processed = 0;
    channel = 0;
    while (channel < 0xC) {
        if (anim->channel_mask_08 & (1U << channel)) {
            /* Stepped lookups: index = frame * count / frame_count, unclamped. */
            s32 index = 0;
            const u8 *table = 0;

            if (track_ptrs != 0 && channel >= 6 && channel <= 8) {
                index = (s32)(frame * ((f32)*track_counts / (f32)anim->frame_count_04));
                table = (const u8 *)HOST(*track_ptrs);
            }
            switch (channel) {
            case 0:
                motion_sampler_position_channel(eye_out, active_flag);
                break;
            case 6:
                if (table != 0) {
                    const Vec3f *src = (const Vec3f *)(table + ((u32)index << 4) + 4);

                    target_out->x = src->x;
                    target_out->y = src->y;
                    target_out->z = src->z;
                }
                break;
            case 7:
                if (table != 0) {
                    *track7_out = *(const s32 *)(table + ((u32)index << 3) + 4);
                }
                break;
            case 8:
                if (table != 0) {
                    *track8_out = *(const s32 *)(table + ((u32)index << 3) + 4);
                }
                break;
            }
            if (track_ptrs != 0) {
                track_ptrs++;
                track_counts++;
            }
            processed++;
        }
        channel++;
    }

    return processed;
}

/* --- 0x801E78C8: sample a motion first node --- */

/*
 * Departure from the decomp: the motion
 * keeps its retail layout in its NMDM chunk (model_data.c), {node data word; u32
 * frame count; u16 channels; u16 flags}, and its node data word and that node's key
 * array words are guest addresses (the POF0 relocation model_chunk_apply_pof0 resolved them).
 * The decomp declares the node data `u32 *`, which on the host moved the frame count,
 * channels and flags by four bytes: the flags came from the node data's first
 * halfword, no kind matched, and every caller got an empty mask. In the opening,
 * attached_actor_pose poses Fina on the escape pod's root node through actor_node_pose_sample (mode 3);
 * with no sample she took the pod's bare position and no rotation, and lay turned
 * against the pod's wall.
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * kind = flags & 0xF. Kind 1 has one track: returns 0 when it is missing, else
 * publishes the motion (motion_sampler_select) and samples the first requested channel
 * present (position, else rotation, else scale). Kinds 2 and 3 publish the motion
 * and walk the channels in order, sampling each requested one whose track exists
 * and clearing its bit otherwise. Other kinds return 0. Returns the channels sampled.
 */

/*
 * motion_sample_first_node: samples a motion's first node (position, rotation, scale) at a frame.
 *
 * Game: poses a character on another model's node: in the opening, Fina on the escape pod's
 *   root node (attached_actor_pose through actor_node_pose_sample, mode 3).
 * In: anim, the motion (NMDM chunk, retail layout); position, rotation, scale (requested
 *   outputs); frame.
 * Out: the channels sampled (a mask); 0 for an unknown kind or a missing track.
 * Side effects: publishes the motion (motion_sampler_select).
 * Confirmed: with the decomp's u32 * node data no kind matched and Fina lay turned against the
 *   pod's wall; found by comparing return values with Dolphin (the development notes, "A
 *   decomp unit that only passes a record on can still read it at host offsets").
 */
u32 motion_sample_first_node(Animation *anim, void *position, void *rotation, void *scale, f32 frame)
{
    const u32 *record;
    unsigned short active_flag;
    u32 processed;
    u16 flags = anim->flags;
    s32 kind = flags & 0xF;
    u16 channels = anim->channel_mask & 7;
    u32 mask = channels;
    if (kind == 1) {
        if (((const u32 *)HOST(anim->tracks))[0] == 0) return 0;
        active_flag = (flags >> 6) & 1;
        motion_sampler_select(anim, frame);
        if (position != 0 && (mask & 1)) motion_sampler_position_channel(position, active_flag);
        else if (rotation != 0 && (mask & 2)) motion_sampler_rotation_channel(rotation, active_flag);
        else if (scale != 0 && (mask & 4)) motion_sampler_scale_channel(scale, active_flag);
        else mask = 0;
    } else if (kind == 2 || kind == 3) {
        /* Retail compiles the two kinds separately (kind 3 counts the tracks in the
         * kind variable); they behave the same. */
        record = (const u32 *)HOST(anim->tracks);
        active_flag = (flags >> 6) & 1;
        processed = 0;
        motion_sampler_select(anim, frame);
        if (anim->channel_mask & 1) {
            if (position != 0 && record[0] != 0) motion_sampler_position_channel(position, active_flag);
            else mask &= 0xFFFEU;
            processed = 1;
        }
        if (mask & 2) {
            if (rotation != 0 && record[processed] != 0) motion_sampler_rotation_channel(rotation, active_flag);
            else mask &= 0xFFFDU;
            processed++;
        }
        if (mask & 4) {
            if (scale != 0 && record[processed] != 0) motion_sampler_scale_channel(scale, active_flag);
            else mask &= 0xFFFBU;
        }
    } else return 0;
    return mask;
}

/* --- 0x801E7B2C: drive one or two targets from a path motion --- */

/*
 * Departure from the decomp: the motion keeps its retail layout in its NMDM chunk (model_data.c),
 * {node data word; u32 frame count; u16 channels; u16 flags}, and its node data word
 * and that node's key array words are guest addresses (the POF0 relocation
 * model_chunk_apply_pof0 resolved them). The decomp declares the node data `void **`, which on
 * the host moved the channels and flags by four bytes, so the flags came from the
 * node data and no mode matched (motion_sample_first_node had the same view).
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * Mode (flags & 0xF) 1: returns 0 without the first track; otherwise publishes the
 * motion (motion_sampler_select) and drives `first` with the position (motion_sampler_position_channel) when
 * channel bit 1 is set, else `second` with the rotation (motion_sampler_rotation_channel) when bit 2 is.
 * Mode 2 publishes the motion and drives each target whose bit, target and track
 * are present, clearing the bit otherwise. Other modes return 0. Returns the channel
 * bits applied.
 */

u16 motion_drive_targets_from_path(RoutePath *object, void *first, f32 frame, void *second)
{
    s32 mode;
    s32 kind;
    s32 index;
    const u32 *list;
    u16 flags;

    mode = object->mode & 0xF;
    flags = object->flags_08 & 3;

    if (mode == 1) {
        if (((const u32 *)HOST(object->list))[0] == 0) {
            return 0;
        }
        kind = (object->mode >> 6) & 1;
        motion_sampler_select(object, frame);
        if (first != 0 && (flags & 1)) {
            motion_sampler_position_channel(first, kind);
        } else if (second != 0 && (flags & 2)) {
            motion_sampler_rotation_channel(second, kind);
        } else {
            flags = 0;
        }
    } else if (mode == 2) {
        list = (const u32 *)HOST(object->list);
        kind = (object->mode >> 6) & 1;
        index = 0;
        motion_sampler_select(object, frame);
        if (flags & 1) {
            if (first != 0 && list[0] != 0) {
                motion_sampler_position_channel(first, kind);
            } else {
                flags &= 0xFFFE;
            }
            index = 1;
        }
        if (list[index] != 0 && (flags & 2) && second != 0) {
            motion_sampler_rotation_channel(second, kind);
        } else {
            flags &= (u16)~2;
        }
    } else {
        return 0;
    }
    return flags;
}

/* --- 0x801E7C6C: the difference of a motion's first node between two frames --- */

void motion_first_node_difference(Vec3f *out, f32 first_frame, void *anim, f32 second_frame)
{
    u8 matrix[0x3C];
    Vec3f first_transformed;
    Vec3f second_transformed;
    Vec3f translation;
    Vec3i rotation;
    Vec3f extra;
    u16 flags;

    flags = (u16)motion_sample_first_node(anim, &translation, &rotation, &extra, second_frame);

    render_matrix_set_identity(matrix);
    if (flags & 1U) {
        render_matrix_translate(matrix, translation.x, translation.y, translation.z);
    }
    if (flags & 2U) {
        render_matrix_rotate_zyx(matrix, rotation.x, rotation.y, rotation.z);
    }
    if (flags & 4U) {
        render_matrix_translate(matrix, extra.x, extra.y, extra.z);
    }
    render_matrix_transform_point(matrix, &motion_node_origin, &first_transformed);

    motion_sample_first_node(anim, &translation, &rotation, &extra, first_frame);

    render_matrix_set_identity(matrix);
    if (flags & 1U) {
        render_matrix_translate(matrix, translation.x, translation.y, translation.z);
    }
    if (flags & 2U) {
        render_matrix_rotate_zyx(matrix, rotation.x, rotation.y, rotation.z);
    }
    if (flags & 4U) {
        render_matrix_translate(matrix, extra.x, extra.y, extra.z);
    }
    render_matrix_transform_point(matrix, &motion_node_origin, &second_transformed);

    out->x = second_transformed.x - first_transformed.x;
    out->y = second_transformed.y - first_transformed.y;
    out->z = second_transformed.z - first_transformed.z;
}
