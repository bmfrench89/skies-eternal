/*
 * Battle files in host byte order (src/game/include/battle_files.h; plan section 5.3, "Byte
 * order of disc data"; docs/decisions/0010-battle-objects-and-data.md).
 *
 * The battle's resource files are big-endian. Each is converted in place, once, by the
 * override of the unit that receives it fresh (a disc read, or aram_cache_read_back's new copy of
 * an ARAM bank): battle_resource_unpack_table (damage.std and common.std, ARAM banks 5 and 6, through
 * battle_resource_load_common_tables), battle_resource_load_table_file (a table read from disc, through battle_std_table_load), battle_resource_unpack_file
 * (a table battle_loader_read_registry_files_task loaded), battle_loader_fetch_character_files_task (every .STD it loads), battle_character_loader_task (.mlk
 * archives), battle_archive_load_all_models (the read-ahead archive), battle_stage_load_models_and_buffers (the stage archives and
 * their command buffers) and the read-ahead loaders battle_character_read_files_ahead / battle_command_call_chara_task. Every
 * converter recognises the big-endian form of its format first, so a converted block
 * passed again is left alone. Offsets below count from the start of the block unless
 * they say otherwise.
 *
 * Resource table (bchara/common.std, damage.std, and the characters' "%s0.STD",
 * e.g. MA0010.STD, cr0010.std; 217 files):
 *   header, 0x10 bytes. Only battle_resource_load_table_file reads it (+0x0C, the bytes it then reads);
 *   battle_resource_load_character_table and battle_resource_unpack_file copy it unread:
 *     +0x00 u16 entries, the terminator included     (data; read by no unit)
 *     +0x02 u16 4                                     (data)
 *     +0x04 u32 0, +0x08 u32 0                        (data)
 *     +0x0C u32 bytes after the header                battle_resource_load_table_file
 *   entries, 0x10 bytes each from +0x10, up to and including one with a negative id
 *   (records16_count_through_sentinel, battle_resource_release_payloads, battle_resource_append_table, battle_resource_unpack_file, battle_resource_load_character_table, battle_resource_load_table_file,
 *   battle_match_build_tree, battle_match_find_next_run, battle_match_dispatch_entries, battle_resource_free_table):
 *     +0x00 s16 id        the command (key low half)  every walker
 *     +0x02 s16 kind      3 or 5, the command group   battle_command_allocate_payload, battle_command_allocate_payload_second, battle_resource_release_payloads
 *     +0x04 u32           0 (kind 1 entries: the .std dispatch pair, battle_resource.h)
 *     +0x08 s32 size      the payload's bytes         battle_resource_unpack_table, battle_resource_unpack_file, ...
 *     +0x0C u32 offset    of the payload from the first entry; the loaders replace it
 *                         with the copy's guest address (battle_command_allocate_payload, battle_command_allocate_payload_second)
 *   The terminator is {-1, -1, 0, 0, total size}. The payloads follow the entries, each
 *   at its entry's offset, none shared or overlapping (every file on the disc).
 *   Payload = a battle command's parameters, typed by (kind, id): group 3 is the command
 *   table effect_commands_group3 (92 named 0x2C-byte records, the handler at +0x28), group 5 is
 *   effect_commands_group5 (the "(FP)" commands); battle_match_dispatch_entries dispatches each entry to its handler
 *   (battle_match_dispatch_group3_handler, battle_command_dispatch_group5), which reads the payload in place or copies it into the
 *   task it starts, whose callback reads the copy. battle_command_allocate_payload / battle_command_allocate_payload_second give each
 *   type its size. The widths of every type's fields, from its handler, the task
 *   callbacks that read it or its copy, and battle_command_params_apply_to_actor / battle_command_task_abort_check / battle_match_build_tree for
 *   the common header, are the table command_layouts below, each row with its field list
 *   and readers. Every type starts with the same header:
 *     +0x00 s16, +0x02 s16, +0x04 s16   the actor/slot keys battle_command_params_apply_to_actor matches;
 *                                        +0x00/+0x04 are battle_match_build_tree's key pair
 *     +0x06 s16 flags                    battle_command_task_abort_check (0x2000: abortable)
 *     +0x08 u32 model id                 battle_model_reference_load_by_id and battle_mld_add_reference (an id: several
 *                                        views declare it void *, porting rules
 *                                        "battle_command_duplimotion_start")
 *     +0x0C u32                          unread; 0 in every file
 *   No two readers of a field disagree on its width (battle_particle_burst_emitter_task copies the SPARC MODEL
 *   header as four words but reads only the model id; kind 5 id 0x07 +0x10 is read only as
 *   an f32 although some values look like halfword pairs, so it swaps as the word retail
 *   reads); where a field is unread its width follows the data (noted per row). Some callbacks write into the payload in place
 *   (THUNDER +0x16E, MOTION CAMERA +0x06, CHARA FADE +0x16, CHARASHADOW +0x20, SYSTEM
 *   CAMERA +0x20/+0x22, UPSMOKE SP +0x160, PUTMODEL SP +0x190, UPSMOKE DX +0x160,
 *   PUTMODEL- +0x06/+0x8C); they write the loaders' copies, which are already in host
 *   order.
 *
 * Character record table (the characters' "%s.STD", e.g. MA001.STD, cr001.std; 215
 * files; battle_character_attach_records, battle_character_load_records, battle_character_load_records_from_registry copy it into a 0x20-byte record header
 * and a record array):
 *   +0x00 s16 0, +0x02 s16 1   battle_record_dispatch_unless_negative / battle_record_dispatch_key_pair's dispatch key (0x10000:
 *                              battle_character_create_object / battle_effect_character_create)
 *   +0x04 u32                  stale on disc; battle_resource_attach_dispatch_pair replaces it (the dispatch pair)
 *   +0x08 u32 count            battle_character_attach_records, battle_character_load_records, battle_character_load_records_from_registry
 *   +0x0C u32                  stale on disc; the loaders store the records' address
 *   records, 0x18 bytes each, from +0x10:
 *     +0x00 s16 action kind    battle_character_create_object, battle_actor_find_record_with_callback, battle_actor_choose_record_for_motion, battle_actor_turn_toward_target,
 *                              battle_actor_find_record, battle_actor_start_motion, battle_character_install_action_callback
 *     +0x02 s16 record type    0 the first, 3 the end (the loaders append {0x26, 3}):
 *                              battle_record_table_first_type0, battle_character_create_object, battle_object_set_mode_from_record, battle_actor_find_record_with_callback,
 *                              battle_actor_choose_record_for_motion, battle_actor_find_record, battle_character_install_action_callback, battle_character_restart_looping_motion
 *     +0x04 s16 slot           battle_character_create_object (battle_task_kind_callback), battle_actor_find_record_with_callback, battle_effect_character_create,
 *                              battle_character_install_action_callback
 *     +0x06 s16                battle_actor_start_motion, battle_character_motion_matches_action, battle_character_restart_looping_motion, battle_character_start_action_motion,
 *                              battle_character_action_motion_id
 *     +0x08 u32 flags          battle_character_create_object (0x400000), battle_object_switch_to_event (0x4000000),
 *                              battle_object_set_mode_from_record (0x40000), battle_character_draw_for_record, battle_character_draw_and_advance,
 *                              battle_character_must_change_motion, battle_actor_move_finished, battle_actor_find_target_position, battle_actor_turn_toward_target,
 *                              battle_actor_face_origin, battle_command_gather_ring_task, battle_cut_advance_animation_frame, battle_cut_draw_character,
 *                              battle_cut_pick_next_action, battle_character_restart_looping_motion, battle_character_record_flag_80000, battle_character_start_action_motion,
 *                              battle_character_blend_into_motion
 *     +0x0C s16                battle_actor_find_record_with_callback (the requested value for kinds 0x18, 0x1D,
 *                              0x1E), battle_actor_start_motion, battle_actor_choose_record_for_motion, battle_actor_find_record, battle_character_install_action_callback
 *     +0x0E s16 height         battle_character_swap_texture, battle_character_set_scale_from_record, battle_character_record_size, battle_character_height_above_position
 *     +0x10 f32                battle_character_create_object (state +0x12C), battle_effect_character_create, battle_character_seed_motion_scalars,
 *                              battle_party_character_waiting_task, battle_party_character_task, battle_enemy_character_task, battle_party_character_acting_task,
 *                              battle_actor_start_motion, battle_actor_choose_record_for_motion
 *     +0x14 f32                battle_character_create_object (state +0x128), battle_effect_character_create, battle_character_seed_motion_scalars,
 *                              battle_party_character_waiting_task, battle_party_character_task, battle_enemy_character_task, battle_party_character_acting_task,
 *                              battle_character_draw_for_record, battle_character_draw_and_advance, battle_cut_advance_animation_frame, battle_cut_draw_character,
 *                              battle_character_restart_looping_motion, battle_character_start_action_motion
 *   The views that declare +0x04 or +0x0C a u32 (battle_actor_face_origin, battle_cut_draw_character, battle_character_create_object's
 *   word0C, battle_character_motion_matches_action, the loaders' memcpy target) never read them; the data
 *   (`ffff 000e` 3127 times) agrees with two halfwords. No view of the record declares a
 *   pointer, so its 0x18 stride holds on the host. All 215 headers are key (0, 1).
 *   A model file with one record starts with the same two halfwords (its s32 record
 *   count, 1), and battle_loader_fetch_character_files_task hands this file both kinds (MA000.MLD and MA000.STD).
 *   The model file's +0x04 is its records offset, 0x14 or 0x18 (after the 0x14-byte
 *   header, or after "NMLD"; 537 such files on the disc), where every record table on
 *   the disc holds 0 or a stale address; a block with 0x14 or 0x18 there is not a
 *   record table.
 *
 * Archive (bchara/ and beff/ .mlk: 574 files; battle/sNNN.sml and .sst: 272 files):
 *   +0x00 s16, +0x02 s16       read by no unit (a .mlk group/flags pair, -1)
 *   +0x04 s16 count            battle_archive_load_next_run, battle_resource_block_keys_unique, battle_archive_load_next_few, battle_archive_load_all_models,
 *                              battle_character_loader_task, battle_stage_load_models_and_buffers
 *   +0x06 s16 -1               read by no unit
 *   entries, 0x10 bytes each from +0x08:
 *     +0x00 s32 key            battle_archive_load_entry_model (named by battle_resource_id_format_name), battle_resource_block_keys_unique compares
 *                              the word; battle_stage_load_model uses its low half
 *     +0x04 u32 offset         of the data from the archive; the loaders relocate it to
 *                              a guest address (battle_archive_load_next_run, battle_archive_load_next_few, battle_archive_load_all_models,
 *                              battle_character_loader_task, battle_stage_load_models_and_buffers)
 *     +0x08 u32 size           battle_archive_load_entry_model, battle_stage_load_model
 *     +0x0C u32                read by no unit (alignment padding, or -1)
 *   The data of .mlk and .sml entries are model files (battle_archive_load_entry_model and battle_stage_load_model copy
 *   them and model_load_register_textures relocates them), which model_data.c converts; .sst entries are
 *   stage command buffers. Five beff archives are malformed (d2403900, d2900200,
 *   f2705733, f2900200, f290986b: a little-endian header or entries outside the file);
 *   retail reads them as they are, so they are converted as they are, and logged.
 *
 * Stage command buffer (a .sst entry's data; battle_stage_layout_command_buffer lays it out, battle_stage_run_command_list runs
 * it):
 *   +0x00 u32 count            battle_stage_layout_command_buffer
 *   records, 0x10 bytes each, count + 1 of them (the last {-1, -1, ...}):
 *     +0x00 s16 type           battle_stage_layout_command_buffer, battle_stage_run_command_list
 *     +0x02 s16 group          battle_stage_run_command_list dispatches on (group << 16) | type; 0
 *     +0x04 u32, +0x08 u32     0 in every file; read by no unit
 *     +0x0C u32                stale on disc; battle_stage_layout_command_buffer stores the payload's address
 *   the payloads, back to back in record order, sized by type (battle_stage_layout_command_buffer); the
 *   widths of each type are the table stage_layouts below. In entry 0 of every file the
 *   payloads are followed by 81 or 87 bytes that battle_stage_layout_command_buffer points battle_stage_state +0x24
 *   at:
 *     u8[9][9] the battle board's cell kinds, read by battle_board_build_collision_grid (from battle_board_place_all_pieces
 *     and battle_board_setup_grid_and_pieces) as bytes; the six more bytes of s009, s097 and s098 are unread.
 *     Bytes: nothing to swap.
 *   41 entries end with a type-8 payload whose last two (unread, zero) bytes lie past the
 *   entry; the conversion stops at the entry's size. The one type-11 command (s021.sst
 *   entry 1, the last) is followed by the 0x10 bytes battle_stage_effect_create_kind_c reads past
 *   battle_stage_layout_command_buffer's 0x18 (stage_type11_long).
 */

#include "platform.h"
#include "../game/include/battle_files.h"
#include "disc_layout.h"

#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ != __ORDER_LITTLE_ENDIAN__
#error "battle_files.c converts big-endian disc data for a little-endian host"
#endif

#define MODULE "skies::battle"

#define ENTRY_SIZE 0x10u        /* resource entries, archive entries, command records */
#define STD_HEADER_SIZE 0x10u
#define RECORD_SIZE 0x18u       /* character .std records */
#define ARCHIVE_HEADER_SIZE 8u
#define TABLE_LIMIT 0x10000u    /* entries walked when the length is unknown */

/* A payload's layout: one character per field, in order, `b` a byte (left as it is),
 * `h` a halfword, `w` a word (integer or float alike); a decimal count repeats the next
 * field. Each layout below covers its payload exactly. */
typedef struct Layout {
    short kind;
    short id;
    unsigned short size;
    const char *name;
    const char *fields;
} Layout;

static const Layout command_layouts[] = {
    /*
     * kind 3 id 0x00 UPSMOKE, 0x4C bytes; handler battle_command_upsmoke_start
     * Read by: battle_command_upsmoke_start (handler), battle_command_params_apply_to_actor, battle_model_reference_load_by_id (model id), battle_drifting_animated_sprite_task (task callback; reads
     *   the copy at child+0x20 of the 0x6C child hung at task-payload+0x4C), battle_command_task_abort_check (called with
     *   &child->pad_20 = copy+0)
     *   +0x00 s16 kind battle_command_params_apply_to_actor, battle_match_build_tree/battle_match_find_next_run
     *   +0x02 s16 slot battle_command_params_apply_to_actor
     *   +0x04 s16 sub battle_command_params_apply_to_actor, battle_match_build_tree/battle_match_find_next_run
     *   +0x06 s16 flags (0x2000) battle_command_task_abort_check (via battle_drifting_animated_sprite_task)
     *   +0x08 u32 model id battle_command_upsmoke_start -> battle_model_reference_load_by_id (declared void *unk8: ptr-in-view battle_command_upsmoke_start);
     *       battle_drifting_animated_sprite_task u32 resource (battle_mld_add_reference/battle_mld_file_id_release)
     *   +0x0C u32 ? unread (callback pad_2c); no data
     *   +0x10 u32 flags battle_drifting_animated_sprite_task (&0xF anchor mode, 0x10/0x40/0x80 effect type, 0x20000000 variant)
     *   +0x14 s16 start frame battle_command_upsmoke_start (child copy += index*step), battle_drifting_animated_sprite_task `end` (phase1 wait until
     *       current>=)
     *   +0x16 s16 end frame battle_command_upsmoke_start (child copy += index*step), battle_drifting_animated_sprite_task `delay`
     *   +0x18 s16 fade frames battle_drifting_animated_sprite_task `divisor`
     *   +0x1A s16 node index battle_drifting_animated_sprite_task `index` (cast u16 for battle_motion_matrix_push/battle_motion_matrix_remove_by_node)
     *   +0x1C f32[3] position battle_drifting_animated_sprite_task (Vec3f, passed to battle_character_aim_at_last_node/... /battle_vector_copy)
     *   +0x28 s16 repeat count battle_command_upsmoke_start unk28 (loop count of spawned tasks); callback pad_48
     *   +0x2A s16 repeat step battle_command_upsmoke_start unk2A (frame offset per spawned task); callback pad_48
     *   +0x2C f32 y accel battle_drifting_animated_sprite_task `scale` (added to velocity_y)
     *   +0x30 f32 velocity x battle_drifting_animated_sprite_task
     *   +0x34 f32 velocity y battle_drifting_animated_sprite_task
     *   +0x38 f32 velocity z battle_drifting_animated_sprite_task
     *   +0x3C f32 timer/start scale battle_drifting_animated_sprite_task
     *   +0x40 f32 limit battle_drifting_animated_sprite_task
     *   +0x44 f32 step battle_drifting_animated_sprite_task
     *   +0x48 s16 frame battle_drifting_animated_sprite_task (battle_effect_draw_quad frame arg)
     *   +0x4A s16 alpha limit battle_drifting_animated_sprite_task `frame_limit` (0 or >0xFF -> 0xFF)
     */
    {3, 0x00, 0x4C, "UPSMOKE", "4h3w4h3w2h7w2h"},
    /*
     * kind 3 id 0x01 UPCIRCLE, 0x44 bytes; handler battle_command_upcircle_start
     * Read by: battle_command_upcircle_start (handler), battle_command_params_apply_to_actor, battle_model_reference_load_by_id, battle_rising_sprite_ring_task (task callback; reads the copy at
     *   child+0x10 of the 0x54 child hung at task-payload+0x4C), battle_command_task_abort_check (called with &resource->callback =
     *   copy+0)
     *   +0x00 s16 kind battle_command_params_apply_to_actor, battle_match_build_tree/battle_match_find_next_run
     *   +0x02 s16 slot battle_command_params_apply_to_actor
     *   +0x04 s16 sub battle_command_params_apply_to_actor, battle_match_build_tree/battle_match_find_next_run
     *   +0x06 s16 flags (0x2000) battle_command_task_abort_check (Callback.flags, via battle_rising_sprite_ring_task)
     *   +0x08 u32 model id battle_command_upcircle_start -> battle_model_reference_load_by_id (void *unk8: ptr-in-view battle_command_upcircle_start); battle_rising_sprite_ring_task `void
     *       *handle` (cast int for battle_mld_add_reference/battle_mld_file_id_release): ptr-in-view battle_rising_sprite_ring_task
     *   +0x0C u32 ? unread (callback pad1c); no data
     *   +0x10 u32 flags battle_rising_sprite_ring_task (&0xF anchor, effect type bits, 0x20000000)
     *   +0x14 s16 start frame battle_command_upcircle_start (copy += index*step), battle_rising_sprite_ring_task `start`
     *   +0x16 s16 end frame battle_command_upcircle_start (copy += index*step), battle_rising_sprite_ring_task `end`
     *   +0x18 s16 fade frames battle_rising_sprite_ring_task `divisor`
     *   +0x1A s16 ? unread (alignment padding before Vec3f in battle_rising_sprite_ring_task's view); no data
     *   +0x1C f32[3] position battle_rising_sprite_ring_task (Vec3f; y += y_velocity each frame on the copy)
     *   +0x28 s16 repeat count battle_command_upcircle_start unk28; callback pad3c
     *   +0x2A s16 repeat step battle_command_upcircle_start unk2A; callback pad3c
     *   +0x2C s16 point count battle_rising_sprite_ring_task `count` (points per ring)
     *   +0x2E s16 ? unread (callback pad3e); no data
     *   +0x30 f32 y velocity battle_rising_sprite_ring_task
     *   +0x34 f32 angle step battle_rising_sprite_ring_task `base_step`
     *   +0x38 f32 y accel battle_rising_sprite_ring_task
     *   +0x3C f32 scale battle_rising_sprite_ring_task (packet lower/upper)
     *   +0x40 f32 radius/variation battle_rising_sprite_ring_task (vector_z_rotate_by_mode arg)
     */
    {3, 0x01, 0x44, "UPCIRCLE", "4h3w4h3w4h5w"},
    /*
     * kind 3 id 0x02 SPARC, 0x164 bytes; handler battle_command_sparc_model_start
     * Read by: battle_command_sparc_model_start (handler: battle_command_params_apply_to_actor header, +0x08 model id, then byte-copies the whole 0x164
     *   payload
     *   +0x000 s16 kind battle_command_params_apply_to_actor, battle_match_build_tree/battle_match_find_next_run
     *   +0x002 s16 slot battle_command_params_apply_to_actor
     *   +0x004 s16 sub battle_command_params_apply_to_actor, battle_match_build_tree/battle_match_find_next_run
     *   +0x006 s16 flags (0x2000 abort) battle_command_task_abort_check via battle_particle_burst_emitter_task (&callback_28) and, after the copy to
     *       child+0x1E0, battle_falling_particle_task/battle_bouncing_debris_task (&callback_1E0). (Emitter declares +0x00..+0x0F as CallbackRecord
     *       u32 words[4]; words[0..1] are only copied, so no width conflict.)
     *   +0x008 u32 model id battle_command_sparc_model_start (int unk8 -> battle_model_reference_load_by_id), battle_particle_burst_emitter_task words[2] -> battle_mld_add_reference/
     *       battle_mld_file_id_release, payload registered_50, child helper_1DC (s32 in battle_falling_particle_task resource1DC, int in
     *       battle_bouncing_debris_task)
     *   +0x00C u32 ? unread (copied as words[3]); data: zero
     *   +0x010 u32 flags battle_particle_burst_emitter_task flags_38 (&0xF mode, 0x200, 0x8000, 0x80000, 0x20000000; passed to
     *       battle_effect_attachment_matrix_create; copied to child context_flags_44, read by battle_bouncing_debris_task / battle_falling_particle_task flags44)
     *   +0x014 s16 end battle_particle_burst_emitter_task end_3C (emitter frame gate)
     *   +0x016 s16 child end battle_particle_burst_emitter_task child_value_3E -> child end_04 (s16, battle_falling_particle_task/battle_bouncing_debris_task)
     *   +0x018 s16 child index battle_particle_burst_emitter_task child_index_40 (battle_effect_attachment_matrix_create s16 arg, cleanup u16 to battle_motion_matrix_remove_by_node)
     *   +0x01A s16 pad unread; data: zero (+0x018 examples 00080000, 00210000)
     *   +0x01C f32[3] velocity battle_particle_burst_emitter_task velocity_44 (battle_vector_copy / battle_point_transform_optional)
     *   +0x028 f32[3] base battle_particle_burst_emitter_task base_50
     *   +0x034 s16 spawn count battle_particle_burst_emitter_task spawn_count_5C
     *   +0x036 s16 random delay battle_particle_burst_emitter_task random_delay_5E (modulus)
     *   +0x038 s16 effect axis battle_particle_burst_emitter_task effect_axis_60 (switch 0..3)
     *   +0x03A s16 pad unread; data: zero (+0x038 word always zero)
     *   +0x03C f32 phase divisor battle_particle_burst_emitter_task phase_divisor_64
     *   +0x040 f32 effect amount battle_particle_burst_emitter_task effect_amount_68 -> child +0x98/+0x9C/+0xA0 (battle_bouncing_debris_task f32)
     *   +0x044 f32 child value battle_particle_burst_emitter_task child_value_6C -> child value_50 (battle_bouncing_debris_task f32)
     *   +0x048 f32[3] dir scale battle_particle_burst_emitter_task direction_scale_70
     *   +0x054 f32[3] child motion battle_particle_burst_emitter_task child_motion_7C -> child +0x2C/+0x30/+0x34 (f32 in both
     *       grandchild callbacks)
     *   +0x060 {s16 value; s16 duration}[64] frame table (0x100 bytes) battle_particle_burst_emitter_task memcpy child_blob_88 ->
     *       child+0xD4; battle_falling_particle_task reads it via battle_effect_keyframe_value(tick, &first1D4 - 0x80, first, last) as s16 pairs.
     *       Data: words like 00010014 / 00030002 = (value, duration) pairs; tail zero.
     *   +0x160 s16 table first battle_particle_burst_emitter_task blob_tail_188 -> child first1D4 (battle_falling_particle_task, battle_effect_keyframe_value)
     *   +0x162 s16 table last battle_particle_burst_emitter_task blob_tail_18A -> child last1D6 (data: 0..3)
     */
    {3, 0x02, 0x164, "SPARC", "4h3w4h6w4h9w130h"},
    /*
     * kind 3 id 0x03 PUTMODEL, 0x194 bytes; handler battle_command_putmodel_start
     * Read by: battle_command_putmodel_start (handler: battle_command_params_apply_to_actor header, +0x08 model id; NO copy - it stores the payload
     *   +0x000 s16 kind battle_command_params_apply_to_actor, battle_match_build_tree/battle_match_find_next_run
     *   +0x002 s16 slot battle_command_params_apply_to_actor
     *   +0x004 s16 sub battle_command_params_apply_to_actor, battle_match_build_tree/battle_match_find_next_run
     *   +0x006 s16 flags (0x2000 abort) battle_command_task_abort_check(config) from battle_configured_effect_model_task
     *   +0x008 u32 model id battle_command_putmodel_start (Fn8003AF7CResource `void *unk8`, ptr-in-view) -> battle_model_reference_load_by_id;
     *       battle_configured_effect_model_task `*(void **)(config + 8)` (ptr-in-view) -> battle_mld_add_reference/battle_mld_file_id_release, task resource_50,
     *       compared with 0x175130 etc. On a 64-bit host the void* read spans +0x08..+0x0F (works only because +0x0C
     *       is zero); needs u32 read.
     *   +0x00C u32 ? unread; data: zero
     *   +0x010 u32 flags battle_configured_effect_model_task flags_010 (&0xF mode, 0x10/0x20/0x40/0x80, 0x2000, 0x04000000, 0x08000000,
     *       0x20000000; passed to battle_effect_attachment_matrix_create, battle_effect_render_context_init)
     *   +0x014 s16 start battle_configured_effect_model_task start_014
     *   +0x016 s16 end battle_configured_effect_model_task end_016 (also copied into +0x190)
     *   +0x018 s16 active battle_configured_effect_model_task active_018
     *   +0x01A s16 fade in battle_configured_effect_model_task fade_in_01A
     *   +0x01C s16 fade out battle_configured_effect_model_task fade_out_01C
     *   +0x01E s16 parameter battle_configured_effect_model_task parameter_01E (battle_effect_attachment_matrix_create s16 arg; cleanup u16 to battle_motion_matrix_remove_by_node)
     *   +0x020 f32[3] base battle_configured_effect_model_task base_020
     *   +0x02C f32[3] initial battle_configured_effect_model_task initial_02C (scaled to int words). Profile flags +0x2C/+0x34
     *       "f32?/s16pair"; examples 40A00000/3F800000 are floats, reader uses f32.
     *   +0x038 {s16 value; s16 duration}[64] frame table (0x100 bytes) battle_configured_effect_model_task transform_038 -> battle_effect_keyframe_value.
     *       Data: 00010001 etc. pairs, tail from +0xD8 zero.
     *   +0x138 s16 table first battle_configured_effect_model_task transform_start_138
     *   +0x13A s16 table last battle_configured_effect_model_task transform_end_13A
     *   +0x13C f32[3] velocity battle_configured_effect_model_task velocity_13C
     *   +0x148 f32[3] word delta battle_configured_effect_model_task word_delta_148
     *   +0x154 f32[3] vector delta battle_configured_effect_model_task vector_delta_154
     *   +0x160 s16 vector start battle_configured_effect_model_task vector_start_160
     *   +0x162 s16 vector count battle_configured_effect_model_task vector_count_162
     *   +0x164 f32[3] init vector battle_configured_effect_model_task initial_vector_164
     *   +0x170 f32[3] second delta battle_configured_effect_model_task second_delta_170
     *   +0x17C s16 second start battle_configured_effect_model_task second_start_17C
     *   +0x17E s16 second count battle_configured_effect_model_task second_count_17E
     *   +0x180 s16[2] pair battle_configured_effect_model_task pair_180 -> chunk_edit_first_drawable_chunk(handle, s16 values[2], 0)
     *   +0x184 f32 phase step battle_configured_effect_model_task phase_step_184
     *   +0x188 s16 word start battle_configured_effect_model_task word_start_188
     *   +0x18A s16 word end battle_configured_effect_model_task word_end_18A
     *   +0x18C s16 render value battle_configured_effect_model_task render_value_18C (battle_effect_draw_quad s16 arg)
     *   +0x18E s16 active end battle_configured_effect_model_task active_end_18E
     *   +0x190 s16 active reset battle_configured_effect_model_task active_reset_190 (read AND written)
     *   +0x192 s16 pad unread (struct ends at 0x192, sizeof padded to 0x194); data: zero in examples
     */
    {3, 0x03, 0x194, "PUTMODEL", "4h3w6h6w130h9w2h6w4hw6h"},
    /*
     * kind 3 id 0x04 SET COMMAND, 0x1C bytes; handler battle_command_set_command_start
     * Read by: battle_command_set_command_start (handler), battle_command_params_apply_to_actor, battle_command_set_command_task (task callback; reads the copy at task-
     *   payload+0x10 of its 0x2C payload)
     *   +0x00 s16 kind battle_command_params_apply_to_actor, battle_match_build_tree/battle_match_find_next_run (callback: copied_config_10 u8[6], unread) data:
     *       00040000
     *   +0x02 s16 slot battle_command_params_apply_to_actor
     *   +0x04 s16 sub battle_command_params_apply_to_actor, battle_match_build_tree/battle_match_find_next_run data: 00008000,00050000
     *   +0x06 s16 sync flags battle_command_set_command_task sync_flags_16 (&0x2000; not via battle_command_task_abort_check)
     *   +0x08 u32 model id slot unread (no battle_model_reference_load_by_id call; callback pad_18); data: zero
     *   +0x0C u32 ? unread (callback pad_18); data: zero
     *   +0x10 u32 options battle_command_set_command_task options_20 (0x20000000, 0x10000000, 0x400) data:
     *       20000000,20000400,30000400 (the port's own 00040000 shows a part: model_parts.h)
     *   +0x14 s16 countdown battle_command_set_command_task countdown_24 data: 0001 (00010001)
     *   +0x16 s16 value battle_command_set_command_task value_26 (-> secondary +0x18) data: 0001..0005
     *   +0x18 u32 ? unread (callback pad_28); data: zero
     */
    {3, 0x04, 0x1C, "SET COMMAND", "4h3w2hw"},
    /*
     * kind 3 id 0x05 PUTMODEL EX, 0x1A8 bytes; handler battle_command_start_effect_task
     * Read by: battle_command_start_effect_task (handler: battle_command_params_apply_to_actor header, +0x08 int model id -> battle_model_reference_load_by_id),
     *   +0x000 s16 kind/start battle_command_params_apply_to_actor, battle_match_build_tree/battle_match_find_next_run
     *   +0x002 s16 slot battle_command_params_apply_to_actor
     *   +0x004 s16 sub/end battle_command_params_apply_to_actor, battle_match_build_tree/battle_match_find_next_run
     *   +0x006 s16 abort flags (0x2000) battle_command_task_abort_check (obj->flags at +6); also battle_shatter_task/battle_falling_model_piece_task via
     *       battle_command_task_abort_check (0x00..0x0F reach those as u32 word copies: byte moves, fine)
     *   +0x008 u32 model id battle_command_start_effect_task (int unk8 -> battle_model_reference_load_by_id); ptr-in-view: battle_command_effect_model_task state->resource_24
     *       (void*, -> battle_mld_add_reference/battle_mld_file_id_release, stored to node payload resource_50), battle_shatter_task
     *       emitter->resource_2C (void*); battle_shatter_spawn_task child->value_2C (u32)
     *   +0x00C u32 ? unread (view pad_28); data: always zero
     *   +0x010 u32 flags_2C battle_command_effect_model_task (&0xF attach mode, 0x200, 0x80/0x40/0x10, 0x04000000, 0x08000000,
     *       0x20000000), battle_effect_attachment_matrix_create (flags)
     *   +0x014 s16 start_30 battle_command_effect_model_task
     *   +0x016 s16 end_32 battle_command_effect_model_task (also copied to active_reset)
     *   +0x018 s16 active_34 battle_command_effect_model_task
     *   +0x01A s16 fade_in_36 battle_command_effect_model_task
     *   +0x01C s16 fade_out_38 battle_command_effect_model_task
     *   +0x01E s16 parameter_3A battle_command_effect_model_task -> battle_effect_attachment_matrix_create (joint index), battle_motion_matrix_remove_by_node (u16)
     *   +0x020 f32[3] vector_3C battle_command_effect_model_task (position; modified in place += velocity),
     *       battle_character_aim_at_last_node/battle_object_local_to_world/battle_vector_copy
     *   +0x02C f32[3] initial_48 battle_command_effect_model_task (scaled to int rotation words)
     *   +0x038 {s16 value; s16 duration}[64] transform_54 battle_effect_keyframe_value (table, 0x100 bytes)
     *   +0x138 s16 transform_start_154 battle_command_effect_model_task -> battle_effect_keyframe_value
     *   +0x13A s16 transform_end_156 battle_command_effect_model_task -> battle_effect_keyframe_value
     *   +0x13C f32[3] velocity_158 battle_command_effect_model_task
     *   +0x148 f32[3] word_delta_164 battle_command_effect_model_task
     *   +0x154 f32[3] vector_delta_170 battle_command_effect_model_task
     *   +0x160 s16 vector_start_17C battle_command_effect_model_task
     *   +0x162 s16 vector_count_17E battle_command_effect_model_task (decremented in place)
     *   +0x164 f32[3] callback_180 battle_command_effect_model_task -> battle_vector_copy (scale vector -> node vector_34)
     *   +0x170 f32[3] second_delta_18C battle_command_effect_model_task
     *   +0x17C s16 second_start_198 battle_command_effect_model_task
     *   +0x17E s16 second_count_19A battle_command_effect_model_task (decremented in place)
     *   +0x180 s16[2] pair_19C battle_command_effect_model_task -> chunk_edit_first_drawable_chunk (s16 values[2])
     *   +0x184 f32 phase_step_1A0 battle_command_effect_model_task
     *   +0x188 s16 word_start_1A4 battle_command_effect_model_task
     *   +0x18A s16 word_end_1A6 battle_command_effect_model_task
     *   +0x18C s16 render_value_1A8 battle_command_effect_model_task -> battle_effect_draw_quad
     *   +0x18E s16 special_frame_1AA battle_command_effect_model_task -> battle_shatter_spawn_task value_02
     *   +0x190 f32[3] special_params_1AC battle_shatter_spawn_task -> battle_vector_copy (child vector_bytes)
     *   +0x19C f32 special_amount_1B8 battle_shatter_spawn_task value_10
     *   +0x1A0 s16 special_value_1BC battle_shatter_spawn_task value_14
     *   +0x1A2 s16 special_value_1BE battle_shatter_spawn_task value_16
     *   +0x1A4 s16 active_end_1C0 battle_command_effect_model_task
     *   +0x1A6 s16 active_reset_1C2 battle_command_effect_model_task (overwritten with end_32) 001E00BE, 0008003F, 000F003C);
     *       0x20..0x37, 0x13C..0x15F, 0x164..0x16F, 0x184, 0x190..0x19F floats; 0x38..0x137 {value,duration} pairs
     *       (00010001, 00020001 ...).
     */
    {3, 0x05, 0x1A8, "PUTMODEL EX", "4h3w6h6w128h2h9w2h6w4hw4h4w4h"},
    /*
     * kind 3 id 0x06 PUTITEM, 0x30 bytes; handler battle_command_start_model_task
     * Read by: battle_command_start_model_task (handler: battle_command_params_apply_to_actor header; block.words[2] = +0x08 int id -> id%10 test and
     *   +0x000 s16 kind battle_command_params_apply_to_actor, battle_match_build_tree/battle_match_find_next_run
     *   +0x002 s16 slot battle_command_params_apply_to_actor
     *   +0x004 s16 sub battle_command_params_apply_to_actor, battle_match_build_tree/battle_match_find_next_run
     *   +0x006 s16 ? unread (no battle_command_task_abort_check in this chain); data: zero
     *   +0x008 u32 item model id battle_command_start_model_task (int words[2]: id % 10, battle_model_reference_load_by_id(u32)); not a pointer in any
     *       view
     *   +0x00C u32 ? unread (State unknown16); data: zero
     *   +0x010 u32 options battle_attachment_model_task state->options (-> battle_effect_render_context_init flags, & 0x00400000)
     *   +0x014 s16 transform battle_attachment_model_task state->transform (joint index -> battle_motion_matrix_push/battle_motion_matrix_remove_by_node as u16)
     *   +0x016 s16 ? unread (State unknown2E); data: zero (00170000 = transform 0x17, then 0)
     *   +0x018 f32[3] position battle_attachment_model_task -> battle_vector_copy (model position)
     *   +0x024 f32[3] rotation battle_attachment_model_task (scaled to int rotation words); data 42B40000 / C20C0000 = 90.0 /
     *       -35.0
     */
    {3, 0x06, 0x30, "PUTITEM", "4h3w2h6w"},
    /*
     * kind 3 id 0x07 DAMAGE SET, 0x14 bytes; handler - (no +0x28 handler; +0x24 hook battle_command_damage_set_hook is empty)
     * Read by: battle_record_apply_entry_30007 (walks the 16-byte entry list for key (second<<16|first) == 0x30007, calls
     *   +0x000 s16 kind battle_command_params_apply_to_actor (data: 0x18, 0x1D)
     *   +0x002 s16 slot battle_command_params_apply_to_actor (data: 2)
     *   +0x004 s16 sub battle_command_params_apply_to_actor (data: 2..0x0A)
     *   +0x006 s16 flags unread here (no task, no battle_command_task_abort_check); data: 0x0000 / 0x8000
     *   +0x008 u32 model id slot unread; data: zero in all 14 instances
     *   +0x00C u32 ? unread; data: zero
     *   +0x010 s16 value (mode 0) battle_record_apply_entry_30007 value_10 (data: 0x04, 0x14, 0x21, 0x39)
     *   +0x012 s16 value (mode 1) battle_record_apply_entry_30007 value_12 (data: zero in examples)
     */
    {3, 0x07, 0x14, "DAMAGE SET", "4h2w2h"},
    /*
     * kind 3 id 0x08 UPSMOKE EX, 0x16C bytes; handler battle_command_upsmoke_ex_start
     * Read by: battle_command_upsmoke_ex_start (handler; does NOT copy the payload - stores the payload POINTER in child+0x8C of a
     *   0x90 child at task-payload+0x4C), battle_command_params_apply_to_actor, battle_model_reference_load_by_id, battle_particle_group_spawn_two_level (task callback; reads the
     *   payload IN PLACE through child->table_8C), battle_drifting_sprite_task (sub-task callback spawned by battle_particle_group_spawn_two_level via
     *   battle_task_node_create_counted; reads the payload IN PLACE through its 0x48 child's +0x20 `config20`), battle_effect_keyframe_value (effect
     *   table), battle_command_task_abort_check (both callbacks pass the payload itself)
     *   +0x000 s16 kind battle_command_params_apply_to_actor, battle_match_build_tree/battle_match_find_next_run data: 00150000,00180001
     *   +0x002 s16 slot battle_command_params_apply_to_actor
     *   +0x004 s16 sub battle_command_params_apply_to_actor, battle_match_build_tree/battle_match_find_next_run data: 00020000,00060000
     *   +0x006 s16 flags battle_command_task_abort_check (&0x2000); WRITTEN in place `|= 0x2000` by battle_particle_group_spawn_two_level and battle_drifting_sprite_task when
     *       the model id == 0x19729 (payload mutated at runtime; keep it host-order s16)
     *   +0x008 u32 model id battle_command_upsmoke_ex_start -> battle_model_reference_load_by_id (Fn8003B464Owner `void *unk8`: ptr-in-view battle_command_upsmoke_ex_start);
     *       battle_particle_group_spawn_two_level u32 magic_08; battle_drifting_sprite_task enum `resource` (4 bytes) -> battle_mld_add_reference/battle_mld_file_id_release
     *   +0x00C u32 ? unread (pad in both callback views); data: zero
     *   +0x010 u32 flags battle_drifting_sprite_task (&0xF anchor, effect type bits, 0x20000000) data: 0,1,4,5
     *   +0x014 s16 start frame battle_particle_group_spawn_two_level start_14
     *   +0x016 s16 random span battle_particle_group_spawn_two_level span_16 (rand % span)
     *   +0x018 s16 offset/end battle_particle_group_spawn_two_level offset_18
     *   +0x01A s16 fade frames battle_drifting_sprite_task `divisor` (battle_particle_group_spawn_two_level declares s16 pad_1A, unread there) data:
     *       0005000A
     *   +0x01C s16 stride (count) battle_particle_group_spawn_two_level stride_1C (inner spawn count) data: 00010000
     *   +0x01E s16 frame step battle_particle_group_spawn_two_level angle_1E
     *   +0x020 f32 y accel battle_drifting_sprite_task value20
     *   +0x024 f32 x jitter battle_drifting_sprite_task value24
     *   +0x028 f32 y velocity battle_drifting_sprite_task value28
     *   +0x02C f32 z jitter battle_drifting_sprite_task value2C
     *   +0x030 f32 ? battle_particle_group_spawn_two_level value_30 (child z_34) data: 3F000000..
     *   +0x034 f32 ? battle_particle_group_spawn_two_level value_34 (child scale_38)
     *   +0x038 f32 ? battle_particle_group_spawn_two_level value_38 (child scale_3C)
     *   +0x03C s16 texture index battle_particle_group_spawn_two_level value_3C (8 = random 0..3) data: 0000/0001
     *   +0x03E s16[2][64] effect table {value, duration} battle_drifting_sprite_task effectTable3E -> battle_effect_keyframe_value (s16 element
     *       reads)
     *   +0x13E s16 loop first battle_drifting_sprite_task value13E (battle_effect_keyframe_value first) data: +0x13C word s32small 0..4
     *   +0x140 s16 loop last battle_drifting_sprite_task value140
     *   +0x142 s16 spawn count battle_particle_group_spawn_two_level limit_142 (outer loop) data: 0001..0004
     *   +0x144 f32 x base battle_particle_group_spawn_two_level scale_144
     *   +0x148 f32 y base battle_particle_group_spawn_two_level scale_148
     *   +0x14C f32 x random battle_particle_group_spawn_two_level scale_14C
     *   +0x150 f32 y random battle_particle_group_spawn_two_level scale_150
     *   +0x154 f32 lower battle_particle_group_spawn_two_level lower_154 (data 40E00000,41A00000: floats)
     *   +0x158 f32 upper battle_particle_group_spawn_two_level upper_158 (data 42480000: floats)
     *   +0x15C s16 alpha (ignored) battle_drifting_sprite_task value15C (stored then overwritten with 0xFF) data: 0005,000A,0017
     *   +0x15E s16 ? unread (battle_drifting_sprite_task pad15E); data: 0000
     *   +0x160 f32[3] position battle_drifting_sprite_task vector160 (battle_vector_copy/battle_object_local_to_world/...); data has some non-float
     *       patterns (00000015, 2A292939, 000927C9) but every reader uses 4-byte floats -> word
     */
    {3, 0x08, 0x16C, "UPSMOKE EX", "4h3w6h7w132h6w2h3w"},
    /*
     * kind 3 id 0x09 POLYBORD, 0x50 bytes; handler battle_command_start_trail_effect
     * Read by: battle_command_start_trail_effect (handler: battle_command_params_apply_to_actor; reads int unk8 +0x08, u32 flags +0x10 (&0x8000), u8 unk45
     *   +0x45; struct-copies the 0x50 view), battle_trail_ribbon_task (task cb; payload->child is the 0x70 Child; copy at
     *   child+0x20, retail payload off = Child off - 0x20), battle_command_task_abort_check (child->owner20 -> +0x06)
     *   +0x000 s16 kind/slot/sub/flags (4h) common header; battle_command_task_abort_check +0x06
     *   +0x008 s32 model id battle_command_start_trail_effect (int unk8 -> battle_model_reference_load_by_id, memset snapshot when 0); battle_trail_ribbon_task views it
     *       as `void *handle` (Child+0x28) -> battle_mld_add_reference / battle_mld_file_id_release / Payload->handle: ptr-in-view battle_trail_ribbon_task;
     *       data: always zero
     *   +0x00C u32 unknown2C unread; data: zero
     *   +0x010 u32 renderFlags battle_command_start_trail_effect (0x8000), battle_trail_ribbon_task (0x8000, 0x20000000, 0x00800000); data 20A08000
     *       etc.
     *   +0x014 s16 start battle_trail_ribbon_task
     *   +0x016 s16 end battle_trail_ribbon_task
     *   +0x018 s16 fadeDiv battle_trail_ribbon_task
     *   +0x01A s16 count battle_trail_ribbon_task (clamped to 10, written back to the copy)
     *   +0x01C s16 period battle_trail_ribbon_task (modulus)
     *   +0x01E s16 transformIndex battle_trail_ribbon_task (-> battle_motion_matrix_push / battle_motion_matrix_remove_by_node u16)
     *   +0x020 f32[3] endpointA battle_trail_ribbon_task
     *   +0x02C f32[3] endpointB battle_trail_ribbon_task
     *   +0x038 f32[3] anchor battle_trail_ribbon_task
     *   +0x044 u8 alpha battle_trail_ribbon_task (written back); data 0x78/0xB2/0xC8
     *   +0x045 u8 r battle_trail_ribbon_task; battle_command_start_trail_effect (unk45 as a filter vs battle_active_byte_value_normalised when flags&0x8000, 0xFF = any)
     *   +0x046 u8 g battle_trail_ribbon_task
     *   +0x047 u8 b battle_trail_ribbon_task
     *   +0x048 u32 unknown68 unread; data: zero
     *   +0x04C s16 drawArgument battle_trail_ribbon_task -> battle_ribbon_submit_segment; data: zero
     *   +0x04E s16 ? unread (unknown6E); data: zero
     */
    {3, 0x09, 0x50, "POLYBORD", "4h3w6h9w4bw2h"},
    /*
     * kind 3 id 0x0A MOTION PAUSE, 0x18 bytes; handler battle_command_motion_pause_start
     * Read by: battle_command_motion_pause_start (handler: battle_command_params_apply_to_actor; copies the payload as u32 words[6] (word-granular copy:
     *   byte-exact, so endianness-neutral); ORs 0x2000 into ((s16*)&copy)[3] = +0x06 after the copy),
     *   battle_command_motion_pause_task (task cb; copy at payload+0x54 of a 0x6C alloc; retail payload off = cb off - 0x54),
     *   battle_command_task_abort_check (payload+0x54 -> +0x06)
     *   +0x000 s16 kind/slot/sub/flags (4h) common header; battle_command_motion_pause_start sets +0x06 |= 0x2000; battle_command_task_abort_check +0x06
     *   +0x008 u32 ? unread; data: zero
     *   +0x00C u32 ? unread; data: zero
     *   +0x010 u32 flags_64 battle_command_motion_pause_task (&0x8000); data 0 / 0x8000
     *   +0x014 s16 limit_68 battle_command_motion_pause_task
     *   +0x016 s16 limit_6A battle_command_motion_pause_task; data 1, 0xF, 0x14, 0x19 ...
     */
    {3, 0x0A, 0x18, "MOTION PAUSE", "4h3w2h"},
    /*
     * kind 3 id 0x0B COLISION BOX, 0x38 bytes; handler battle_command_colision_box_start
     * Read by: battle_command_colision_box_start (handler: battle_command_params_apply_to_actor; copies char[0x38] to payload+0x24 of a 0x5C alloc),
     *   battle_target_sweep_task (task cb; retail payload off = cb off - 0x24; does NOT call battle_command_task_abort_check, reads +0x06
     *   directly as sync_flags_2A)
     *   +0x000 s16 kind/slot/sub (3h) common header
     *   +0x006 s16 sync_flags_2A battle_target_sweep_task (&0x2000)
     *   +0x008 u32 ? unread; data: zero
     *   +0x00C u32 ? unread; data: zero
     *   +0x010 s32 options_34 battle_target_sweep_task (&0x400 helper flag, &0xF == 2 joint transform); data 0/4/5/0x400
     *   +0x014 s16 start_38 battle_target_sweep_task
     *   +0x016 s16 end_3A battle_target_sweep_task
     *   +0x018 s16 resource_value_3C battle_target_sweep_task (-> battle_motion_matrix_push / battle_motion_matrix_remove_by_node u16)
     *   +0x01A s16 pad_3E unread; data: zero
     *   +0x01C f32[3] position_40 battle_target_sweep_task (written back: += velocity); data BF800000 / 40000000
     *   +0x028 f32[3] velocity_4C battle_target_sweep_task
     *   +0x034 u32 flags_58 battle_target_sweep_task (0x400, 0x800, 0x1000, 0x2000, 0x4000, 0x8000)
     */
    {3, 0x0B, 0x38, "COLISION BOX", "4h3w4h7w"},
    /*
     * kind 3 id 0x0C MOVE MODEL, 0x1A0 bytes; handler battle_command_move_model_start
     * Read by: battle_command_move_model_start (handler: battle_command_params_apply_to_actor header, +0x08 int model id -> battle_model_reference_load_by_id),
     *   +0x000 s16 kind/start battle_command_params_apply_to_actor, battle_match_build_tree/battle_match_find_next_run
     *   +0x002 s16 slot battle_command_params_apply_to_actor
     *   +0x004 s16 sub/end battle_command_params_apply_to_actor, battle_match_build_tree/battle_match_find_next_run
     *   +0x006 s16 abort flags (0x2000) battle_command_task_abort_check (via battle_attached_effect_model_task, battle_shatter_task, battle_falling_model_piece_task, battle_trail_copy_task
     *       &pad_18); data 00262000 confirms the halfword
     *   +0x008 u32 model id battle_command_move_model_start (int unk8); ptr-in-view: battle_attached_effect_model_task state->resource_24 (void*),
     *       battle_shatter_task emitter->resource_2C (void*)
     *   +0x00C u32 ? unread (view pad_28); data: always zero
     *   +0x010 u32 flags_2C battle_attached_effect_model_task (&0xF, 0x200, 0x8000, 0x04000000, 0x08000000, 0x20000000,
     *       0x80/0x40/0x10), battle_effect_attachment_matrix_create, battle_trail_copy_task flags_28 (header word 4)
     *   +0x014 u16 control_flags_30 battle_attached_effect_model_task (0x1000, 0x8000, 0x2000)
     *   +0x016 s16 start_32 battle_attached_effect_model_task
     *   +0x018 s16 end_34 battle_attached_effect_model_task
     *   +0x01A s16 active_36 battle_attached_effect_model_task
     *   +0x01C s16 fade_in_38 battle_attached_effect_model_task
     *   +0x01E s16 fade_out_3A battle_attached_effect_model_task
     *   +0x020 s16 parameter_3C battle_attached_effect_model_task -> battle_effect_attachment_matrix_create (joint index), battle_motion_matrix_remove_by_node
     *   +0x022 s16 ? unread (view pad_3E); data: zero
     *   +0x024 f32[3] vector_40 battle_attached_effect_model_task (+= velocity in place), battle_trail_task_spawn_from_record_fields position_40 -> battle_trail_copy_task
     *       position_2C
     *   +0x030 f32[3] initial_4C battle_attached_effect_model_task
     *   +0x03C {s16 value; s16 duration}[64] transform_58 battle_effect_keyframe_value
     *   +0x13C s16 transform_start_158 battle_attached_effect_model_task -> battle_effect_keyframe_value
     *   +0x13E s16 transform_end_15A battle_attached_effect_model_task -> battle_effect_keyframe_value
     *   +0x140 f32[3] velocity_15C battle_attached_effect_model_task
     *   +0x14C f32[3] word_delta_168 battle_attached_effect_model_task
     *   +0x158 f32[3] vector_delta_174 battle_attached_effect_model_task
     *   +0x164 s16 vector_start_180 battle_attached_effect_model_task
     *   +0x166 s16 vector_count_182 battle_attached_effect_model_task (decremented in place)
     *   +0x168 f32[3] callback_184 battle_attached_effect_model_task -> battle_vector_copy (node vector_34)
     *   +0x174 s16[2] pair_190 battle_attached_effect_model_task -> chunk_edit_first_drawable_chunk
     *   +0x178 f32 phase_step_194 battle_attached_effect_model_task
     *   +0x17C s16 word_start_198 battle_attached_effect_model_task
     *   +0x17E s16 word_end_19A battle_attached_effect_model_task
     *   +0x180 s16 render_value_19C battle_attached_effect_model_task -> battle_effect_draw_quad; battle_trail_task_spawn_from_record_fields kind_19C -> battle_trail_copy_task index_44
     *   +0x182 s16 ? unread (view pad_19E); data: zero
     *   +0x184 f32[3] special_params_1A0 battle_shatter_spawn_task -> battle_vector_copy
     *   +0x190 f32 special_amount_1AC battle_shatter_spawn_task value_10
     *   +0x194 s16 special_value_1B0 battle_shatter_spawn_task value_14
     *   +0x196 s16 special_value_1B2 battle_shatter_spawn_task value_16
     *   +0x198 s16 active_end_1B4 battle_attached_effect_model_task
     *   +0x19A s16 active_reset_1B6 battle_attached_effect_model_task (overwritten with end_34 / 999)
     *   +0x19C s16 periodic_1B8 battle_attached_effect_model_task (count_02 % periodic)
     *   +0x19E s16 limit_1BA battle_trail_task_spawn_from_record_fields (record->limit_1BA -> battle_trail_copy_task limit); battle_attached_effect_model_task declares it
     *       pad_1BA; data 0001000A etc. confirms a live halfword here 0x174 0005FFEF, 0x194 0006000A, 0x198
     *       001B00C8, 0x19C 00010008 -> s16 pairs; float words where listed.
     */
    {3, 0x0C, 0x1A0, "MOVE MODEL", "4h3w8h6w128h2h9w2h3w2hw4h4w6h"},
    /*
     * kind 3 id 0x0D HIT WEAPON, 0x174 bytes; handler battle_command_hit_weapon_start
     * Read by: battle_command_hit_weapon_start (handler: battle_command_params_apply_to_actor only; struct-copies the whole 0x174 bytes as char[0x174]),
     *   battle_orbiting_effect_task (task cb; payload_24->state_4C is the 0x1A0 child; copy at child+0x2C, viewed as
     *   EffectState, so retail payload off = EffectState off - 0x2C), battle_trail_copy_task (grandchild spawned by
     *   battle_orbiting_effect_task via battle_task_node_create_counted; gets a ChildInit whose header_00 is a 0x14-byte struct copy of payload
     *   +0x00..+0x13; reads +0x06 via battle_command_task_abort_check and the +0x10 flags word as flags_28; all other ChildInit
     *   fields are runtime values), battle_command_task_abort_check (+0x06), battle_effect_keyframe_value (s16 pair table),
     *   battle_effect_attachment_matrix_create/battle_effect_attachment_matrix_free/battle_effect_flags_to_render_mode/battle_effect_render_context_init (flags word by value, parameter s16 by value)
     *   +0x000 s16 kind/slot/sub/flags (4h) common header; battle_command_task_abort_check reads +0x06 (also via battle_trail_copy_task's copy)
     *   +0x008 u32 ? unread (battle_command_hit_weapon_start uses battle_character_attachment_object snapshot, not battle_model_reference_load_by_id);
     *   +0x00C u32 ? unread; data: zero
     *   +0x010 u32 flags (header_2C.flags_10) battle_orbiting_effect_task (&0xF attach mode, 0x04000000, 0x08000000,
     *       0x20000000), battle_trail_copy_task (flags_28); data: 2
     *   +0x014 s16 start_40 battle_orbiting_effect_task
     *   +0x016 s16 motion_start_42 battle_orbiting_effect_task
     *   +0x018 s16 duration_44 battle_orbiting_effect_task
     *   +0x01A s16 fade_start_46 battle_orbiting_effect_task
     *   +0x01C s16 fade_in_48 battle_orbiting_effect_task
     *   +0x01E s16 fade_out_4A battle_orbiting_effect_task
     *   +0x020 s16 parameter_4C battle_orbiting_effect_task -> battle_effect_attachment_matrix_create/battle_effect_attachment_matrix_free (joint index)
     *   +0x022 s16 pad_4E unread; data: zero
     *   +0x024 f32[3] base_50 battle_orbiting_effect_task (battle_character_aim_at_last_node/battle_object_local_to_world/battle_vector_copy/battle_point_transform_optional), SpawnChild
     *   +0x030 f32[3] initial_angle_5C battle_orbiting_effect_task (degrees)
     *   +0x03C f32[3] initial_scale_68 battle_orbiting_effect_task; data 3F800000 x3
     *   +0x048 s16[64][2] transform_74 battle_effect_keyframe_value (value,duration pairs, 64 entries = 0x100 bytes); declared
     *       u8[256] in battle_orbiting_effect_task's view (byte array there, but the only reader is battle_effect_keyframe_value -> halfwords)
     *   +0x148 s16 transform_start_174 battle_orbiting_effect_task -> battle_effect_keyframe_value first
     *   +0x14A s16 transform_end_176 battle_orbiting_effect_task -> battle_effect_keyframe_value last
     *   +0x14C f32 angle_step_178 battle_orbiting_effect_task; data C14198E8
     *   +0x150 f32[3] angle_step_17C battle_orbiting_effect_task; data +0x154 42359948
     *   +0x15C f32 scale_188 battle_orbiting_effect_task; data 3ECCCC84
     *   +0x160 s16[2] pair_18C battle_orbiting_effect_task (-> chunk_edit_first_drawable_chunk values)
     *   +0x164 f32 phase_step_190 battle_orbiting_effect_task
     *   +0x168 s16 angle_start_194 battle_orbiting_effect_task
     *   +0x16A s16 angle_end_196 battle_orbiting_effect_task
     *   +0x16C s16 spawn_interval_198 battle_orbiting_effect_task; data 1
     *   +0x16E s16 child_duration_19A battle_orbiting_effect_task (-> battle_trail_copy_task duration); data 0x14
     *   +0x170 s16 render_value_19C battle_orbiting_effect_task, SpawnChild -> battle_trail_copy_task index_44
     *   +0x172 s16 owner_flag_mode_19E battle_orbiting_effect_task; data 1
     */
    {3, 0x0D, 0x174, "HIT WEAPON", "4h3w8h9w130h5w2hw6h"},
    /*
     * kind 3 id 0x0E FACECHANGE, 0x11C bytes; handler battle_command_facechange_start
     * Read by: battle_command_facechange_start (handler: battle_command_params_apply_to_actor, int unk8 at +0x08 -> battle_model_reference_load_by_id(int, &snapshot); struct-
     *   copies 0x11C bytes as char[0x11C]), battle_texture_animation_effect_task (task cb; payload->state is the 0x124 child = State {u16
     *   tick; u16; Owner*; Config config @+8}; copy = Config at child+0x8), battle_command_task_abort_check (+0x06), battle_effect_keyframe_value
     *   (table)
     *   +0x000 s16 kind/slot/sub/flags (4h) common header; battle_command_task_abort_check reads +0x06 (Config passed as obj)
     *   +0x008 s32 model id battle_command_facechange_start (int unk8; skipped when 0) -> battle_model_reference_load_by_id; data: always zero
     *   +0x00C u32 ? unread; data: zero
     *   +0x010 u32 ? unread (Config pad0[0x18]); data: zero
     *   +0x014 u32 ? unread; data: zero
     *   +0x018 s16[64][2] table battle_texture_animation_effect_task -> battle_effect_keyframe_value (value,duration pairs; declared s16[0x80]); data e.g.
     *       00000001 = value 0 dur 1; 0x360 instances
     *   +0x118 s16 first battle_texture_animation_effect_task (config.first) -> battle_effect_keyframe_value
     *   +0x11A s16 last battle_texture_animation_effect_task (config.last) -> battle_effect_keyframe_value
     */
    {3, 0x0E, 0x11C, "FACECHANGE", "4h4w130h"},
    /*
     * kind 3 id 0x0F STAGE FADE, 0x28 bytes; handler battle_command_stage_fade_start
     * Read by: battle_command_stage_fade_start (handler: battle_command_params_apply_to_actor; copies char[0x28]), battle_command_task_four_timed_actions (task cb; copy at
     *   payload+0x4, payload = 0x2C alloc {u16 count_00 runtime; copy}; retail payload off = cb off - 4),
     *   battle_command_task_abort_check (payload+4 -> +0x06)
     *   +0x000 s16 kind/slot/sub/flags (4h) common header; battle_command_task_abort_check +0x06
     *   +0x008 u32 ? unread; data: zero
     *   +0x00C u32 ? unread; data: zero
     *   +0x010 u16 threshold_14 battle_command_task_four_timed_actions
     *   +0x012 u16 action_16 battle_command_task_four_timed_actions -> battle_stage_start_fade_bit29
     *   +0x014 u16 threshold_18 battle_command_task_four_timed_actions
     *   +0x016 u16 action_1A battle_command_task_four_timed_actions -> battle_stage_start_fade_bit31
     *   +0x018 u16 threshold_1C battle_command_task_four_timed_actions
     *   +0x01A u16 action_1E battle_command_task_four_timed_actions -> battle_stage_start_fade_bit28; data e.g. 005A000F
     *   +0x01C u16 threshold_20 battle_command_task_four_timed_actions
     *   +0x01E u16 action_22 battle_command_task_four_timed_actions -> battle_stage_start_fade_bit30
     *   +0x020 u16 flags_24 battle_command_task_four_timed_actions (0x8000, 0x4000); data 4000/8000 in high half
     *   +0x022 u16 ? unread; data: zero
     *   +0x024 u32 ? unread; data: zero
     */
    {3, 0x0F, 0x28, "STAGE FADE", "4h2w10hw"},
    /*
     * kind 3 id 0x10 WEAPON CONT, 0x28 bytes; handler battle_command_weapon_cont_start
     * Read by: battle_command_weapon_cont_start (handler: battle_command_params_apply_to_actor; picks battle_command_weapon_cont_task when battle_name_classify_six_pairs(context name) == 2, else
     *   battle_weapon_effect_controller_task; copies char[0x28] to payload+0x14 of a 0x3C alloc), battle_weapon_effect_controller_task and battle_command_weapon_cont_task (task cbs;
     *   retail payload off = cb off - 0x14), battle_command_task_abort_check ((u8*)payload+0x14 -> +0x06), battle_character_attachment_task (arg_38 by
     *   value, s16)
     *   +0x000 s16 kind/slot/sub/flags (4h) common header; battle_command_task_abort_check +0x06
     *   +0x008 u32 ? unread; data: zero
     *   +0x00C u32 ? unread; data: zero
     *   +0x010 s16 spawn_start_24 battle_weapon_effect_controller_task; data 0x34
     *   +0x012 s16 spawn_end_26 battle_weapon_effect_controller_task; data 0x53
     *   +0x014 s16 spawn_interval_28 battle_weapon_effect_controller_task (modulus); data 1
     *   +0x016 s16 spawn_kind_2A battle_weapon_effect_controller_task (-> battle_trail_copy_task state kind_04); data 0xA
     *   +0x018 s16 event_2C battle_weapon_effect_controller_task
     *   +0x01A s16 event_2E battle_weapon_effect_controller_task
     *   +0x01C s16 start_30 battle_weapon_effect_controller_task, battle_command_weapon_cont_task
     *   +0x01E s16 duration_30 battle_weapon_effect_controller_task, battle_command_weapon_cont_task
     *   +0x020 s16 start_34 battle_weapon_effect_controller_task, battle_command_weapon_cont_task
     *   +0x022 s16 duration_34 battle_weapon_effect_controller_task, battle_command_weapon_cont_task
     *   +0x024 s16 arg_38 battle_weapon_effect_controller_task -> battle_character_attachment_task(..., s16); data 1/2
     *   +0x026 s16 ? unread; data: zero
     */
    {3, 0x10, 0x28, "WEAPON CONT", "4h2w12h"},
    /*
     * kind 3 id 0x11 UPCIRCLEEX, 0x58 bytes; handler battle_command_upcircleex_start
     * Read by: battle_command_upcircleex_start (handler), battle_command_params_apply_to_actor, battle_model_reference_load_by_id, battle_animated_sprite_ring_task (task callback; reads the copy at
     *   child+0x24 of the 0x7C child hung at task-payload+0x4C), battle_command_task_abort_check (&resource->callback = copy+0),
     *   battle_effect_attachment_matrix_create (gets flags + transform_index by value)
     *   +0x00 s16 kind battle_command_params_apply_to_actor, battle_match_build_tree/battle_match_find_next_run data: 00040000,00050001 (s16 pairs)
     *   +0x02 s16 slot battle_command_params_apply_to_actor
     *   +0x04 s16 sub battle_command_params_apply_to_actor, battle_match_build_tree/battle_match_find_next_run data: 00008000,00050000
     *   +0x06 s16 flags (0x2000) battle_command_task_abort_check (via battle_animated_sprite_ring_task)
     *   +0x08 u32 model id battle_command_upcircleex_start -> battle_model_reference_load_by_id (void *unk8: ptr-in-view battle_command_upcircleex_start); battle_animated_sprite_ring_task `void
     *       *handle` (int for battle_mld_add_reference): ptr-in-view battle_animated_sprite_ring_task data: 00018780..
     *   +0x0C u32 ? unread (callback u32 pad30); data: zero
     *   +0x10 u32 flags battle_animated_sprite_ring_task, battle_effect_attachment_matrix_create data: 0,1,2,4
     *   +0x14 s16 start frame battle_command_upcircleex_start (copy += index*step), battle_animated_sprite_ring_task data: 0000/0006
     *   +0x16 s16 end frame battle_command_upcircleex_start (copy += index*step), battle_animated_sprite_ring_task
     *   +0x18 s16 fade frames battle_animated_sprite_ring_task `divisor` data: 00010000 -> 1
     *   +0x1A s16 ? unread (callback u16 pad3e); data: 0
     *   +0x1C f32[3] position battle_animated_sprite_ring_task data: f32
     *   +0x28 s16 transform index battle_animated_sprite_ring_task (battle_effect_attachment_matrix_create, release_transform) data: 0000
     *   +0x2A s16 repeat count battle_command_upcircleex_start unk2A; callback u16 pad4e data: 0001,0002,...
     *   +0x2C s16 repeat step battle_command_upcircleex_start unk2C; callback u16 pad50 data: 0000
     *   +0x2E s16 point count battle_animated_sprite_ring_task `count` data: 3,4,5,6
     *   +0x30 f32 y velocity battle_animated_sprite_ring_task (elevation += )
     *   +0x34 f32 angle step battle_animated_sprite_ring_task `base_step`
     *   +0x38 f32 y accel battle_animated_sprite_ring_task
     *   +0x3C f32 scale battle_animated_sprite_ring_task
     *   +0x40 f32 scale step battle_animated_sprite_ring_task (data has denormal-looking 00019EB2 among floats; still a word)
     *   +0x44 f32 radius battle_animated_sprite_ring_task `variation`
     *   +0x48 f32 radius step battle_animated_sprite_ring_task `variation_step`
     *   +0x4C f32[3] degrees xyz battle_animated_sprite_ring_task (rotation = (s32)(k*deg))
     */
    {3, 0x11, 0x58, "UPCIRCLEEX", "4h3w4h3w4h10w"},
    /*
     * kind 3 id 0x12 FADE MODEL, 0x90 bytes; handler battle_command_fade_model_start
     * Read by: battle_command_fade_model_start (handler; byte struct copy of all 0x90 into 0xAC child at child+0x1C),
     *   +0x00 s16 kind battle_command_params_apply_to_actor
     *   +0x02 s16 slot battle_command_params_apply_to_actor
     *   +0x04 s16 sub battle_command_params_apply_to_actor
     *   +0x06 s16 flags (0x2000) battle_command_task_abort_check via battle_model_projectile_task (child+0x22) and via battle_trail_copy_task (state+0x1E)
     *   +0x08 u32 model id battle_model_reference_load_by_id (handler, int); battle_model_projectile_task State.resource_24 `void*` ->
     *       battle_mld_add_reference/battle_mld_file_id_release, stored to payload resource_50 and compared as int (ptr-in-view battle_model_projectile_task)
     *   +0x0C w unread; data: zero (battle_model_projectile_task pad_28)
     *   +0x10 u32 flags battle_model_projectile_task flags_2C (attach mode &0xF, 0x8000, 0x08000000, battle_effect_render_context_init bits);
     *       battle_trail_copy_task flags_28 (via battle_trail_task_spawn_from_record header word copy)
     *   +0x14 s16 start battle_model_projectile_task start_30
     *   +0x16 s16 end battle_model_projectile_task end_32
     *   +0x18 s16 active battle_model_projectile_task active_34
     *   +0x1A s16 fade_in battle_model_projectile_task fade_in_36
     *   +0x1C s16 fade_out battle_model_projectile_task fade_out_38
     *   +0x1E s16 parameter (joint) battle_model_projectile_task parameter_3A -> battle_effect_attachment_matrix_create, battle_motion_matrix_remove_by_node
     *   +0x20 f32[3] position battle_model_projectile_task vector_3C (battle_character_aim_at_last_node/battle_object_local_to_world/battle_vector_copy); battle_trail_task_spawn_from_record
     *       Record.position_3C (f32x3)
     *   +0x2C f32[3] initial angles battle_model_projectile_task initial_48 (float * k -> int words_28)
     *   +0x38 f32[3] velocity battle_model_projectile_task velocity_54
     *   +0x44 f32[3] angle delta battle_model_projectile_task word_delta_60
     *   +0x50 f32[3] scale delta battle_model_projectile_task vector_delta_6C
     *   +0x5C s16 delta start battle_model_projectile_task vector_start_78
     *   +0x5E s16 delta count battle_model_projectile_task vector_count_7A
     *   +0x60 f32[3] initial scale battle_model_projectile_task callback_7C (u8[0x18] in view; read as f32x3 by battle_vector_copy)
     *   +0x6C f32[3] second delta battle_model_projectile_task *(float*)(state+0x88/0x8C/0x90)
     *   +0x78 s16 second start battle_model_projectile_task second_start_94
     *   +0x7A s16 second count battle_model_projectile_task second_count_96
     *   +0x7C s16[2] pair battle_model_projectile_task pair_98 -> chunk_edit_first_drawable_chunk (s16 values[2])
     *   +0x80 f32 phase step battle_model_projectile_task phase_step_9C
     *   +0x84 s16 word start battle_model_projectile_task word_start_A0
     *   +0x86 s16 word end battle_model_projectile_task word_end_A2
     *   +0x88 s16 active end battle_model_projectile_task active_end_A4
     *   +0x8A s16 active reset battle_model_projectile_task active_reset_A6 (also WRITTEN = end, in the child copy)
     *   +0x8C s16 interval battle_model_projectile_task interval_A8 (count % interval -> battle_trail_task_spawn_from_record)
     *   +0x8E s16 limit battle_trail_task_spawn_from_record Record.limit_AA (battle_model_projectile_task calls it pad_AA); data: 3,4,5...
     */
    {3, 0x12, 0x90, "FADE MODEL", "4h3w6h15w2h6w4hw6h"},
    /*
     * kind 3 id 0x13 TARGET MODEL, 0x7C bytes; handler battle_command_target_model_start
     * Read by: battle_command_target_model_start (handler; byte struct copy of 0x7C into 0x8C child at child+0x10),
     *   +0x00 s16 kind battle_command_params_apply_to_actor; also part of Resource.record u32 words[4] (word copy to battle_model_projectile_task child)
     *   +0x02 s16 slot battle_command_params_apply_to_actor
     *   +0x04 s16 sub battle_command_params_apply_to_actor
     *   +0x06 s16 flags (0x2000) battle_command_task_abort_check via battle_projectile_spawner_task (&resource->record) and via battle_model_projectile_task
     *       (child+0x22)
     *   +0x08 u32 model id battle_model_reference_load_by_id (handler, int); battle_projectile_spawner_task record.words[2] u32 ->
     *       battle_mld_add_reference/battle_mld_file_id_release; battle_model_projectile_task resource_24 void* (ptr-in-view battle_model_projectile_task)
     *   +0x0C w unread; data: zero (record.words[3], copied)
     *   +0x10 u32 flags battle_projectile_spawner_task flags (-> battle_effect_attachment_matrix_create; copied to child flags2C with mode forced to 1)
     *   +0x14 s16 start battle_projectile_spawner_task start
     *   +0x16 s16 end battle_projectile_spawner_task end
     *   +0x18 s16 value (->fade in) battle_projectile_spawner_task value -> child value32 (battle_model_projectile_task end_32)
     *   +0x1A s16 step battle_projectile_spawner_task step -> child value36 (fade_in_36)
     *   +0x1C s16 value2 battle_projectile_spawner_task value2 -> child value38 (fade_out_38)
     *   +0x1E s16 index (joint) battle_projectile_spawner_task index -> battle_effect_attachment_matrix_create, battle_motion_matrix_remove_by_node; child value3A
     *   +0x20 f32[3] position battle_projectile_spawner_task position -> battle_point_transform_optional
     *   +0x2C f32[3] angles unread (Resource.angles declared, never used); data: zero
     *   +0x38 f32 scale battle_projectile_spawner_task scale (velocity multiplier)
     *   +0x3C f32[3] vector4C battle_projectile_spawner_task -> child vector60 (battle_model_projectile_task word_delta_60); data: zero
     *   +0x48 f32[3] source58 battle_projectile_spawner_task -> child vector6C (vector_delta_6C)
     *   +0x54 s16 value64 battle_projectile_spawner_task -> child value78 (vector_start)
     *   +0x56 s16 value66 battle_projectile_spawner_task -> child value7A (vector_count)
     *   +0x58 f32[3] source68 battle_projectile_spawner_task -> child vector7C (initial scale)
     *   +0x64 s16 value74 battle_projectile_spawner_task -> child value98 (second_start)
     *   +0x66 s16 value76 battle_projectile_spawner_task -> child value9A (second_count)
     *   +0x68 f32 scale78 battle_projectile_spawner_task -> child value9C (phase_step)
     *   +0x6C s16 value7C -> child A0
     *   +0x6E s16 value7E -> child A2
     *   +0x70 s16 value80 -> child A4
     *   +0x72 s16 value82 -> child A6
     *   +0x74 s16 divisor84 battle_projectile_spawner_task (tick % divisor)
     *   +0x76 s16 value86 -> child A8 (interval)
     *   +0x78 s16 value88 -> child AA (battle_trail_task_spawn_from_record limit_AA)
     *   +0x7A s16 unread; data: zero (Resource tail padding)
     */
    {3, 0x13, 0x7C, "TARGET MODEL", "4h3w6h13w2h3w2hw8h"},
    /*
     * kind 3 id 0x14 TARGET SPR, 0x14C bytes; handler battle_command_target_spr_start
     * Read by: battle_command_target_spr_start (handler; NO copy: stores the payload pointer in the 0x38 child at +0x34),
     *   +0x00 s16 kind battle_command_params_apply_to_actor
     *   +0x02 s16 slot battle_command_params_apply_to_actor
     *   +0x04 s16 sub battle_command_params_apply_to_actor
     *   +0x06 s16 flags (0x2000) battle_command_task_abort_check via battle_homing_projectile_emitter_task and battle_homing_projectile_sprite_task
     *   +0x08 u32 model id battle_model_reference_load_by_id (declared void* unk8 in fn_8003BF74_arg0_inner: ptr-in-view battle_command_target_spr_start);
     *       battle_homing_projectile_emitter_task Config.model u32; battle_homing_projectile_sprite_task Config.resource u32
     *   +0x0C w unread; data: zero. Declared `void *unkC` in fn_8003BF74_arg0_inner (ptr-in-view, unread)
     *   +0x10 u32 flags battle_homing_projectile_emitter_task (battle_effect_attachment_matrix_create mode); battle_homing_projectile_sprite_task (0x20000000, 0x80, 0x40, 0x10)
     *   +0x14 s16 activation battle_homing_projectile_emitter_task (battle_homing_projectile_sprite_task pad14)
     *   +0x16 s16 start battle_homing_projectile_emitter_task, battle_homing_projectile_sprite_task (start)
     *   +0x18 s16 duration/end battle_homing_projectile_emitter_task duration; battle_homing_projectile_sprite_task names it end (unused there)
     *   +0x1A s16 initial_flag battle_homing_projectile_sprite_task initialFlag (fade-in divisor)
     *   +0x1C s16 fade_duration battle_homing_projectile_sprite_task fadeDuration
     *   +0x1E s16 selector (joint) battle_homing_projectile_emitter_task -> battle_effect_attachment_matrix_create, battle_motion_matrix_remove_by_node
     *   +0x20 f32[3] position battle_homing_projectile_emitter_task -> battle_point_transform_optional
     *   +0x2C f32 speed battle_homing_projectile_emitter_task speed (battle_homing_projectile_sprite_task calls it scale, unused there)
     *   +0x30 f32 step battle_homing_projectile_sprite_task step
     *   +0x34 s16 threshold battle_homing_projectile_sprite_task threshold
     *   +0x36 s16 unread; data: zero (battle_homing_projectile_sprite_task pad36)
     *   +0x38 f32 limit battle_homing_projectile_sprite_task limit
     *   +0x3C f32 initial battle_homing_projectile_sprite_task initial
     *   +0x40 s16 lower battle_homing_projectile_sprite_task lower
     *   +0x42 s16 upper battle_homing_projectile_sprite_task upper (WRITTEN in place: upper = start when lower >= upper -> mutates the
     *       loaded table)
     *   +0x44 s16 interval battle_homing_projectile_emitter_task interval (tick % interval, remaining -= interval); battle_homing_projectile_sprite_task pad44
     *   +0x46 {s16 value; s16 duration}[64] battle_effect_keyframe_value table (via battle_homing_projectile_sprite_task &config->angleBase); scanned up
     *       to 64 entries -> +0x46..+0x145 = 128 halfwords; data: (0,1),(1,1),(2,1)... pairs
     *   +0x146 s16 first (angleX) battle_homing_projectile_sprite_task -> battle_effect_keyframe_value first
     *   +0x148 s16 last (angleY) battle_homing_projectile_sprite_task -> battle_effect_keyframe_value last
     *   +0x14A s16 unread; data: zero
     */
    {3, 0x14, 0x14C, "TARGET SPR", "4h3w6h5w2h2w134h"},
    /*
     * kind 3 id 0x15 FLAIREWING, 0x174 bytes; handler battle_command_flairewing_handler
     * Read by: none. battle_command_flairewing_handler is `int battle_command_flairewing_handler(void) { return 1; }` (decompiled source 8003.md: no-op
     *   handler); it never touches the entry or the payload, and spawns no task.
     *   +0x000..+0x173 unread; no data (all 93 words). Kind 3 id 0x0D HIT WEAPON shares the size 0x174, but
     *       nothing ties the two layouts together, so no fields are borrowed from it. Common-header readers
     *       battle_match_build_tree/ battle_match_find_next_run would read +0x00/+0x04 as s16 if an instance existed; with no instances the
     *       word spec below is used as the safe default.
     */
    {3, 0x15, 0x174, "FLAIREWING", "93w"},
    /*
     * kind 3 id 0x16 CHARA COLOR, 0x2C bytes; handler battle_command_chara_color_start
     * Read by: battle_command_chara_color_start (handler; NO copy: task payload 0x10 stores the payload pointer at +0xC),
     *   +0x00 s16 kind battle_command_params_apply_to_actor
     *   +0x02 s16 slot battle_command_params_apply_to_actor
     *   +0x04 s16 sub battle_command_params_apply_to_actor
     *   +0x06 s16 flags battle_command_chara_color_task flags_06 (WRITTEN |= 0x2000 in place; bit 0x4000 = mode 4); battle_command_task_abort_check
     *   +0x08 w unread (no model lookup in this handler); data: zero
     *   +0x0C w unread; data: zero
     *   +0x10 u8 alpha battle_command_chara_color_task alpha_10
     *   +0x11 u8 red battle_command_chara_color_task red_11
     *   +0x12 u8 green battle_command_chara_color_task green_12
     *   +0x13 u8 blue battle_command_chara_color_task blue_13
     *   +0x14 f32 initial battle_command_chara_color_task initial_14
     *   +0x18 f32 limit battle_command_chara_color_task limit_18
     *   +0x1C f32 rate_in battle_command_chara_color_task rate_in_1C
     *   +0x20 f32 rate_out battle_command_chara_color_task rate_out_20
     *   +0x24 s16 in_start battle_command_chara_color_task
     *   +0x26 s16 in_end battle_command_chara_color_task
     *   +0x28 s16 out_start battle_command_chara_color_task
     *   +0x2A s16 out_end battle_command_chara_color_task
     */
    {3, 0x16, 0x2C, "CHARA COLOR", "4h2w4b4w4h"},
    /*
     * kind 3 id 0x17 POLYWALL, 0x84 bytes; handler battle_command_polywall_start
     * Read by: battle_command_polywall_start (handler; NO copy: 0x54 child stores payload pointer at +0x50),
     *   +0x00 s16 kind battle_command_params_apply_to_actor
     *   +0x02 s16 slot battle_command_params_apply_to_actor
     *   +0x04 s16 sub battle_command_params_apply_to_actor
     *   +0x06 s16 flags (0x2000) battle_command_task_abort_check via battle_four_point_quad_task
     *   +0x08 u32 model id battle_model_reference_load_by_id (Fn8003BD78Owner.unk8 void*: ptr-in-view battle_command_polywall_start); battle_four_point_quad_task
     *       Owner.resource_08 void* -> battle_mld_add_reference/battle_mld_file_id_release, stored in payload resource_50 (ptr-in-view
     *       battle_four_point_quad_task)
     *   +0x0C w unread; data: zero
     *   +0x10 u32 flags battle_four_point_quad_task flags_10 (&0xF mode, 0x10000, 0x20000000)
     *   +0x14 s16 start battle_four_point_quad_task value_14
     *   +0x16 s16 end battle_four_point_quad_task value_16
     *   +0x18 s16 active battle_four_point_quad_task value_18
     *   +0x1A s16 fade_in battle_four_point_quad_task value_1A
     *   +0x1C s16 fade_out battle_four_point_quad_task value_1C
     *   +0x1E s16 unread; data: zero (battle_four_point_quad_task value_1E declared, unused)
     *   +0x20 f32[3] position battle_vector_copy -> task payload +0x34 (then battle_draw_faded_quad position)
     *   +0x2C f32 delta x battle_four_point_quad_task value_2C
     *   +0x30 f32 delta y battle_four_point_quad_task value_30
     *   +0x34 f32 delta z battle_four_point_quad_task value_34
     *   +0x38 s16 delta start battle_four_point_quad_task value_38
     *   +0x3A s16 delta count battle_four_point_quad_task value_3A
     *   +0x3C f32[4][3] corners battle_four_point_quad_task -> battle_vector_copy / battle_object_local_to_world (owner +0x3C + i*0xC)
     *   +0x6C u8[4][4] colours rgba battle_draw_faded_quad colors_6C[4] (u8 red, green, blue, alpha each)
     *   +0x7C s16 uv delta u battle_four_point_quad_task value_7C
     *   +0x7E s16 uv delta v battle_four_point_quad_task value_7E
     *   +0x80 u32 field_80 battle_draw_faded_quad -> battle_render_set_blend_from_flags; data: zero
     */
    {3, 0x17, 0x84, "POLYWALL", "4h3w6h6w2h12w16b2hw"},
    /*
     * kind 3 id 0x18 TEXCHANGE, 0x2C bytes; handler battle_command_texchange_start
     * Read by: battle_command_texchange_start (handler), battle_effect_copy_texture_to_character (task callback; holds a POINTER to the payload at child+0x4,
     *   child = 8-byte record at task payload +0x4C), battle_command_task_abort_check (via battle_effect_copy_texture_to_character)
     *   +0x00 s16 kind battle_command_params_apply_to_actor, battle_match_build_tree
     *   +0x02 s16 slot battle_command_params_apply_to_actor
     *   +0x04 s16 sub battle_command_params_apply_to_actor, battle_match_build_tree
     *   +0x06 s16 flags battle_command_task_abort_check
     *   +0x08 u32 model id battle_command_texchange_start -> battle_model_reference_load_by_id; battle_effect_copy_texture_to_character -> battle_mld_add_reference/battle_mld_file_id_release ptr-in-view:
     *       battle_command_texchange_start (void *unk8), battle_effect_copy_texture_to_character (void *resource_08)
     *   +0x0C u32[8] ? unread; no data (assumed words)
     */
    {3, 0x18, 0x2C, "TEXCHANGE", "4h9w"},
    /*
     * kind 3 id 0x19 PUTCOPYMODEL, 0x58 bytes; handler battle_command_putcopymodel_start
     * Read by: battle_command_putcopymodel_start (handler), battle_character_colour_flash_task (task callback; POINTER to payload at its 0x64 payload
     *   +0x60), ninja_records_apply_selection_bitset/bit_array_set_clear_test (selection bits), battle_character_draw_with_effect_colour (scale vec, color bytes, weight),
     *   battle_command_task_abort_check
     *   +0x00 4 x s16 header (see common)
     *   +0x08 u32 model id unread in this type; data: zero
     *   +0x0C u32 unread; data: zero
     *   +0x10 u32 flags battle_character_colour_flash_task (0x10000000/0x20000000/0x40000000/0x80000000)
     *   +0x14 s16 start battle_command_putcopymodel_start, battle_character_colour_flash_task
     *   +0x16 s16 end battle_command_putcopymodel_start, battle_character_colour_flash_task
     *   +0x18 s16 duration battle_character_colour_flash_task
     *   +0x1A s16 ? unread; data: 0
     *   +0x1C u8[4] color battle_character_colour_flash_task (color[0]), battle_character_draw_with_effect_colour (color[1..3]) BYTES - do not swap
     *   +0x20 f32[3] scale battle_character_draw_with_effect_colour (Vec3 *scale)
     *   +0x2C u32[8] selection ninja_records_apply_selection_bitset -> bit_array_set_clear_test (u32 bitmask words; limit 0x100 bits = 8 words)
     *   +0x4C s16 ? unread (inside battle_character_colour_flash_task's transform[0x24] view, past the 8 bitmask words); data: 0
     *   +0x4E s16 divisor battle_command_putcopymodel_start (index % divisor)
     *   +0x50 f32 weight battle_character_colour_flash_task -> battle_character_draw_with_effect_colour (f32 weight)
     *   +0x54 s16 delay battle_character_colour_flash_task
     *   +0x56 s16 ? unread; data: 0
     */
    {3, 0x19, 0x58, "PUTCOPYMODEL", "4h3w4h4b3w8w2hw2h"},
    /*
     * kind 3 id 0x1A SMOKE, 0x15C bytes; handler battle_command_smoke_start
     * Read by: battle_command_smoke_start (handler), battle_sprite_ring_rotating_task (task callback, reads a COPY of the whole payload at
     *   child+0x28, child = 0x184 bytes at task payload +0x4C), battle_effect_keyframe_value (transform table), battle_effect_attachment_matrix_create,
     *   battle_command_task_abort_check
     *   +0x00 4 x s16 header +0x06 via Callback.flags (battle_command_task_abort_check on copy)
     *   +0x08 u32 model id battle_command_smoke_start -> battle_model_reference_load_by_id; battle_sprite_ring_rotating_task -> battle_mld_add_reference/battle_mld_file_id_release ptr-in-view:
     *       battle_command_smoke_start (void *unk8), battle_sprite_ring_rotating_task (void *handle)
     *   +0x0C u32 copied only (unknown34); data: zero
     *   +0x10 u32 flags battle_sprite_ring_rotating_task (mode &15, 0x10/0x40/0x80, 0x20000000), battle_effect_attachment_matrix_create
     *   +0x14 s16 start battle_command_smoke_start (child start = start + i*stagger)
     *   +0x16 s16 end battle_command_smoke_start
     *   +0x18 s16 divisor battle_sprite_ring_rotating_task (alpha step 255/divisor)
     *   +0x1A s16 ? unread; data: 0
     *   +0x1C f32[3] position battle_sprite_ring_rotating_task
     *   +0x28 s16 selector battle_sprite_ring_rotating_task -> battle_effect_attachment_matrix_create (joint index)
     *   +0x2A s16 task count battle_command_smoke_start (unk2A)
     *   +0x2C s16 stagger battle_command_smoke_start (unk2C)
     *   +0x2E s16 particle count battle_sprite_ring_rotating_task (count)
     *   +0x30 f32 velocity battle_sprite_ring_rotating_task
     *   +0x34 f32 angle_step battle_sprite_ring_rotating_task
     *   +0x38 f32 acceleration battle_sprite_ring_rotating_task
     *   +0x3C f32 scale battle_sprite_ring_rotating_task
     *   +0x40 f32 scale_step battle_sprite_ring_rotating_task
     *   +0x44 f32 z battle_sprite_ring_rotating_task
     *   +0x48 f32 z_step battle_sprite_ring_rotating_task
     *   +0x4C f32[3] degrees battle_sprite_ring_rotating_task
     *   +0x58 {s16 value; s16 duration}[64] transforms battle_effect_keyframe_value
     *   +0x158 s16 transform_start battle_sprite_ring_rotating_task -> battle_effect_keyframe_value
     *   +0x15A s16 transform_end battle_sprite_ring_rotating_task -> battle_effect_keyframe_value
     */
    {3, 0x1A, 0x15C, "SMOKE", "4h3w4h3w4h7w3w128h2h"},
    /*
     * kind 3 id 0x1B TEXSCREEN, 0x128 bytes; handler battle_command_texscreen_start
     * Read by: battle_command_texscreen_start (handler), battle_texture_flash_task (task callback; POINTER to payload at state+0x14, state =
     *   0x1C at task payload +0x4C; when flags&0x8000 it makes a 0x128 heap COPY at state+0x18 and reads that),
     *   battle_effect_keyframe_value, battle_command_task_abort_check
     *   +0x00 4 x s16 header
     *   +0x08 u32 model id battle_command_texscreen_start (tests !=0, battle_model_reference_load_by_id); battle_texture_flash_task (battle_mld_add_reference/battle_mld_file_id_release) ptr-in-
     *       view: battle_command_texscreen_start (void *unk8)
     *   +0x0C u32 unread; data: zero
     *   +0x10 u32 flags battle_texture_flash_task (0x8000, 0x80000, 0x200000, 0x20000000)
     *   +0x14 s16 start battle_texture_flash_task
     *   +0x16 s16 end battle_texture_flash_task
     *   +0x18 s16 fade_in_start battle_texture_flash_task
     *   +0x1A s16 fade_in battle_texture_flash_task
     *   +0x1C s16 fade_out battle_texture_flash_task
     *   +0x1E {s16,s16}[64] table battle_effect_keyframe_value (config + 0x1E)
     *   +0x11E s16 transform_start battle_texture_flash_task
     *   +0x120 s16 transform_end battle_texture_flash_task
     *   +0x122 u8 blue battle_texture_flash_task BYTE
     *   +0x123 u8 green battle_texture_flash_task BYTE
     *   +0x124 u8 red battle_texture_flash_task BYTE
     *   +0x125 u8[3] pad unread; data: zero
     */
    {3, 0x1B, 0x128, "TEXSCREEN", "4h3w5h128h2h6b"},
    /*
     * kind 3 id 0x1C THUNDER, 0x174 bytes; handler battle_command_thunder_start
     * Read by: battle_command_thunder_start (handler), battle_beam_effect_task (task callback; POINTER to payload at child+0x3C, child =
     *   0x40 at task payload +0x4C), battle_effect_keyframe_value, battle_effect_attachment_matrix_create/battle_effect_attachment_matrix_free, battle_command_task_abort_check
     *   +0x00 4 x s16 header
     *   +0x08 u32 model id battle_command_thunder_start -> battle_model_reference_load_by_id; battle_beam_effect_task (int helper_08 -> battle_mld_add_reference) ptr-in-view:
     *       battle_command_thunder_start (void *unk8)
     *   +0x0C u32 unread; data: zero
     *   +0x10 u32 flags battle_beam_effect_task -> battle_effect_attachment_matrix_create/battle_effect_attachment_matrix_free, context.flags
     *   +0x14 s16 start battle_beam_effect_task
     *   +0x16 s16 threshold battle_beam_effect_task
     *   +0x18 s16 end battle_beam_effect_task
     *   +0x1A s16 fade_in battle_beam_effect_task
     *   +0x1C s16 fade_out battle_beam_effect_task
     *   +0x1E {s16,s16}[64] table battle_effect_keyframe_value (resource + 0x1E)
     *   +0x11E s16 transform_start battle_beam_effect_task
     *   +0x120 s16 transform_end battle_beam_effect_task
     *   +0x122 s16 joint index battle_beam_effect_task -> battle_effect_attachment_matrix_create
     *   +0x124 u32 unread (pad_124); data: zero
     *   +0x128 f32[3] vector battle_beam_effect_task -> battle_object_local_to_world/battle_point_transform_optional
     *   +0x134 f32[3] vector battle_beam_effect_task -> battle_vector_copy
     *   +0x140 f32 value_140 battle_beam_effect_task
     *   +0x144 s16 ? unread; data: 0
     *   +0x146 s16 count battle_beam_effect_task (matrix alloc count*0xC, context.count_30)
     *   +0x148 u16 count_148 battle_beam_effect_task
     *   +0x14A s16 ? unread (alignment pad); data: 0
     *   +0x14C f32 value_14C battle_beam_effect_task
     *   +0x150 u32 value_150 battle_beam_effect_task (copied to context as u32; data 0/0x20000000)
     *   +0x154 u32 value_154 battle_beam_effect_task (u32); data: zero
     *   +0x158 f32 value_158 battle_beam_effect_task
     *   +0x15C f32 value_15C battle_beam_effect_task
     *   +0x160 f32[3] offset battle_beam_effect_task
     *   +0x16C s16 start_16C battle_beam_effect_task
     *   +0x16E s16 end_16E battle_beam_effect_task (read and WRITTEN)
     *   +0x170 s16 multiplier battle_beam_effect_task
     *   +0x172 s16 pad unread; data: 0
     */
    {3, 0x1C, 0x174, "THUNDER", "4h3w5h128h3hw3w3ww4hw2w2w3w4h"},
    /*
     * kind 3 id 0x1D POINT LIGHT, 0x70 bytes; handler battle_command_point_light_start
     * Read by: battle_command_point_light_start (handler), battle_command_point_light_task (task callback; POINTER to payload at its 0xAC payload
     *   +0xA8), battle_effect_attachment_matrix_create/battle_effect_attachment_matrix_free, battle_command_task_abort_check
     *   +0x00 4 x s16 header
     *   +0x08 u32 unread in this type; data: 0 or 0x0016E6A0
     *   +0x0C u32 unread; data: zero
     *   +0x10 u32 type battle_command_point_light_task (&0xF), battle_effect_attachment_matrix_create/battle_effect_attachment_matrix_free
     *   +0x14 s16 start battle_command_point_light_task
     *   +0x16 s16 finish battle_command_point_light_task
     *   +0x18 s16 first_duration battle_command_point_light_task
     *   +0x1A s16 second_duration battle_command_point_light_task
     *   +0x1C s16 argument battle_command_point_light_task -> battle_effect_attachment_matrix_create (joint)
     *   +0x1E s16 pad unread; data: 0
     *   +0x20 f32[3] source battle_command_point_light_task
     *   +0x2C s16 resource index battle_command_point_light_task
     *   +0x2E s16 pad unread; data: 0
     *   +0x30 f32[3] target battle_command_point_light_task
     *   +0x3C f32 base_first battle_command_point_light_task
     *   +0x40 f32 base_second battle_command_point_light_task
     *   +0x44 s16 vjitter_start battle_command_point_light_task
     *   +0x46 s16 vjitter_end battle_command_point_light_task
     *   +0x48 f32 vjitter_scale battle_command_point_light_task
     *   +0x4C s16 vjitter_step battle_command_point_light_task
     *   +0x4E s16 vjitter_base battle_command_point_light_task
     *   +0x50 s16 sjitter_start battle_command_point_light_task
     *   +0x52 s16 sjitter_end battle_command_point_light_task
     *   +0x54 f32 sjitter_scale battle_command_point_light_task
     *   +0x58 s16 sjitter_step battle_command_point_light_task
     *   +0x5A s16 sjitter_base battle_command_point_light_task
     *   +0x5C s16 period battle_command_point_light_task
     *   +0x5E s16 pad unread; data: 0
     *   +0x60 f32 first_ramp battle_command_point_light_task
     *   +0x64 s16 first_ramp_start battle_command_point_light_task
     *   +0x66 s16 first_ramp_end battle_command_point_light_task
     *   +0x68 f32 second_ramp battle_command_point_light_task
     *   +0x6C s16 second_ramp_start battle_command_point_light_task
     *   +0x6E s16 second_ramp_end battle_command_point_light_task
     */
    {3, 0x1D, 0x70, "POINT LIGHT", "4h3w6h3w2h3w2w2hw4hw4hw2hw2h"},
    /*
     * kind 3 id 0x1E STAGE LIGHT, 0x70 bytes; handler battle_command_stage_light_start
     * Read by: battle_command_stage_light_start (handler), battle_command_stage_light_task (task callback; POINTER to payload at its 0xF0 payload
     *   +0xEC), vec3_interpolation_deltas (gets &config->first/second_source), battle_command_task_abort_check
     *   +0x00 4 x s16 header
     *   +0x08 u32 unread; data: zero
     *   +0x0C u32 unread; data: zero
     *   +0x10 u32 unread; data: zero
     *   +0x14 s16 start battle_command_stage_light_task
     *   +0x16 s16 finish battle_command_stage_light_task
     *   +0x18 s16 first_duration battle_command_stage_light_task
     *   +0x1A s16 second_duration battle_command_stage_light_task
     *   +0x1C s16 resource index battle_command_stage_light_task
     *   +0x1E s16 pad unread; data: 0
     *   +0x20 f32[3] first_source battle_command_stage_light_task, vec3_interpolation_deltas
     *   +0x2C f32[3] second_source battle_command_stage_light_task, vec3_interpolation_deltas
     *   +0x38 s16 jitter_start battle_command_stage_light_task
     *   +0x3A s16 jitter_end battle_command_stage_light_task
     *   +0x3C f32 jitter_scale battle_command_stage_light_task
     *   +0x40 s16 jitter_step battle_command_stage_light_task
     *   +0x42 s16 jitter_base battle_command_stage_light_task
     *   +0x44 s16 period battle_command_stage_light_task
     *   +0x46 s16 pad unread; data: 0
     *   +0x48 u32[10] unread; data: zero
     */
    {3, 0x1E, 0x70, "STAGE LIGHT", "4h3w6h6w2hw4h10w"},
    /*
     * kind 3 id 0x1F MOTION CAMERA, 0x1C bytes; handler battle_command_start_camera_path_effect
     * Read by: battle_command_start_camera_path_effect (handler), battle_camera_path_effect_task (task callback; POINTER to payload at work+0xC0, work = 0xC4
     *   at task payload +0x4C), battle_command_task_abort_check
     *   +0x00 s16 kind battle_command_params_apply_to_actor
     *   +0x02 s16 slot battle_command_params_apply_to_actor
     *   +0x04 s16 sub battle_command_params_apply_to_actor
     *   +0x06 s16 flags battle_camera_path_effect_task (read/WRITE |= 0x2000), battle_command_task_abort_check
     *   +0x08 s32 model id battle_command_start_camera_path_effect -> battle_model_reference_load_by_id; battle_camera_path_effect_task (resourceId, battle_mld_add_reference) ptr-in-view:
     *       battle_command_start_camera_path_effect (void *unk8)
     *   +0x0C u32 unread; data: zero
     *   +0x10 u32 flags battle_camera_path_effect_task (0x20, 0x08000000)
     *   +0x14 s16 start battle_camera_path_effect_task
     *   +0x16 s16 end battle_camera_path_effect_task
     *   +0x18 s16 mode battle_camera_path_effect_task
     *   +0x1A s16 random count battle_camera_path_effect_task
     */
    {3, 0x1F, 0x1C, "MOTION CAMERA", "4h3w4h"},
    /*
     * kind 3 id 0x20 CHARA FADE, 0x20 bytes; handler battle_command_chara_fade_start
     * Read by: battle_command_chara_fade_start (handler), battle_command_chara_fade_task (task callback; POINTER to payload at its 0x24 payload
     *   +0x20), battle_command_task_abort_check
     *   +0x00 4 x s16 header +0x06 flags also tested 0x4000 by battle_command_chara_fade_task
     *   +0x08 u32 unread; data: zero
     *   +0x0C u32 unread; data: zero
     *   +0x10 s16 fade_out_start battle_command_chara_fade_task
     *   +0x12 s16 fade_out_duration battle_command_chara_fade_task
     *   +0x14 s16 fade_in_start battle_command_chara_fade_task
     *   +0x16 s16 fade_in_duration battle_command_chara_fade_task (read and WRITTEN = 1)
     *   +0x18 u16 selector battle_command_chara_fade_task
     *   +0x1A s16 width battle_command_chara_fade_task -> battle_grid_scan_for_tile_with_fallback
     *   +0x1C s16 height battle_command_chara_fade_task -> battle_grid_scan_for_tile_with_fallback
     *   +0x1E u16 flags battle_command_chara_fade_task (0x20, 0x8000)
     */
    {3, 0x20, 0x20, "CHARA FADE", "4h2w8h"},
    /*
     * kind 3 id 0x21 RANBU HAICHI, 0x34 bytes; handler battle_command_ranbu_haichi_start
     * Read by: battle_command_ranbu_haichi_start (handler), battle_command_ranbu_haichi_task (task callback; POINTER to payload at its 0x34 payload
     *   +0x2C), battle_command_task_abort_check
     *   +0x00 4 x s16 header +0x06 flags also tested 0x4000 by battle_command_ranbu_haichi_task
     *   +0x08 u32 unread; data: zero
     *   +0x0C u32 unread; data: zero
     *   +0x10 s16 start battle_command_ranbu_haichi_task
     *   +0x12 s16 finish battle_command_ranbu_haichi_task
     *   +0x14 f32[3] position battle_command_ranbu_haichi_task
     *   +0x20 f32 scale battle_command_ranbu_haichi_task
     *   +0x24 f32[3] position battle_command_ranbu_haichi_task
     *   +0x30 f32 scale battle_command_ranbu_haichi_task
     */
    {3, 0x21, 0x34, "RANBU HAICHI", "4h2w2h3ww3ww"},
    /*
     * kind 3 id 0x22 STAGE COLOR, 0x1C bytes; handler battle_command_stage_color_start
     * Read by: battle_command_stage_color_start (handler), battle_command_stage_color_task (task callback; POINTER to payload at its 0x10 payload
     *   +0xC), battle_command_task_abort_check
     *   +0x00 4 x s16 header
     *   +0x08 u32 unread; data: zero
     *   +0x0C u32 unread; data: zero
     *   +0x10 s16 first_start battle_command_stage_color_task
     *   +0x12 s16 first_duration battle_command_stage_color_task
     *   +0x14 s16 second_start battle_command_stage_color_task
     *   +0x16 s16 second_duration battle_command_stage_color_task
     *   +0x18 f32 initial battle_command_stage_color_task
     */
    {3, 0x22, 0x1C, "STAGE COLOR", "4h2w4hw"},
    /*
     * kind 3 id 0x23 ALLHIT, 0x1C bytes; handler battle_command_allhit_start
     * Read by: battle_command_allhit_start (handler), battle_expanding_ring_task (task callback; POINTER to payload at its 0x30 payload
     *   +0x2C)
     *   +0x00 4 x s16 header +0x06 flags battle_expanding_ring_task
     *   +0x08 u32 unread; data: zero
     *   +0x0C u32 unread; data: zero
     *   +0x10 s16 start battle_expanding_ring_task
     *   +0x12 s16 pad unread; data: 0
     *   +0x14 s32 value battle_expanding_ring_task (sign test)
     *   +0x18 f32 rate battle_expanding_ring_task
     */
    {3, 0x23, 0x1C, "ALLHIT", "4h2w2hww"},
    /*
     * kind 3 id 0x24 CALL EFFECT, 0x20 bytes; handler battle_command_call_effect_start
     * Read by: battle_command_call_effect_start (handler), battle_command_timed_actor_selection_task (task callback; POINTER to payload at its 0xC payload +0x8),
     *   battle_command_task_abort_check
     *   +0x00 4 x s16 header +0x06 flags battle_command_timed_actor_selection_task (0x1000, 0x2000)
     *   +0x08 u32 unread; data: zero
     *   +0x0C u32 unread; data: zero
     *   +0x10 s16 first battle_command_timed_actor_selection_task
     *   +0x12 s16 second battle_command_timed_actor_selection_task -> battle_match_dispatch_list_nodes/battle_match_dispatch_temporary_selectors
     *   +0x14 s16 first_14 battle_command_timed_actor_selection_task -> battle_match_dispatch_list_nodes/battle_match_dispatch_temporary_selectors
     *   +0x16 u8 selector battle_command_timed_actor_selection_task BYTE
     *   +0x17 u8 value battle_command_timed_actor_selection_task BYTE
     *   +0x18 u8 mode battle_command_timed_actor_selection_task BYTE
     *   +0x19 u8[3] pad unread; data: zero
     *   +0x1C u32 flags battle_command_timed_actor_selection_task
     */
    {3, 0x24, 0x20, "CALL EFFECT", "4h2w3h6bw"},
    /*
     * kind 3 id 0x25 DRAQMA HAND, 0x58 bytes; handler battle_command_draqma_hand_start
     * Read by: battle_command_draqma_hand_start (handler), battle_command_draqma_hand_task (task callback; POINTER to payload at control+0x1C, control
     *   = 0x20 at task payload +0x4C), battle_trail_task_spawn_from_payload (via battle_command_draqma_hand_task; reads payload +0x56 and struct-copies the
     *   first 0x10 bytes as u32[4] into a spawned state at +0x18), battle_trail_copy_task (reads that header copy via
     *   battle_command_task_abort_check(state+0x18) -> copy+0x6), battle_effect_render_context_init, battle_effect_attachment_matrix_create/battle_effect_attachment_matrix_free
     *   +0x00 4 x s16 header (copied as u32[4] by battle_trail_task_spawn_from_payload; battle_trail_copy_task reads copy+0x6 as s16)
     *   +0x08 u32 unread (handler does not load a model; snapshot comes from battle_character_attachment_object); data: zero
     *   +0x0C u32 unread; data: zero
     *   +0x10 s32 resource battle_command_draqma_hand_task -> battle_effect_render_context_init
     *   +0x14 s16 start battle_command_draqma_hand_task
     *   +0x16 s16 joint battle_command_draqma_hand_task -> battle_effect_attachment_matrix_create/battle_effect_attachment_matrix_free, battle_model_record_read_chunk_value
     *   +0x18 u32 unread; data: zero
     *   +0x1C f32[3] position battle_command_draqma_hand_task (battle_vector_copy, battle_point_transform_optional)
     *   +0x28 f32[3] value battle_command_draqma_hand_task
     *   +0x34 f32[3] delta battle_command_draqma_hand_task
     *   +0x40 f32[3] step battle_command_draqma_hand_task
     *   +0x4C s16 range_start battle_command_draqma_hand_task
     *   +0x4E s16 range_end battle_command_draqma_hand_task
     *   +0x50 s16 flag_frame battle_command_draqma_hand_task
     *   +0x52 s16 mode battle_command_draqma_hand_task
     *   +0x54 s16 callback_period battle_command_draqma_hand_task
     *   +0x56 s16 limit battle_trail_task_spawn_from_payload (source->value_56)
     */
    {3, 0x25, 0x58, "DRAQMA HAND", "4h3w2hw3w3w3w3w6h"},
    /*
     * kind 3 id 0x26 CHARA BREAK, 0x34 bytes; handler battle_command_chara_break_start
     * Read by: battle_command_chara_break_start (handler), battle_command_chara_break_task (task callback; POINTER to payload at work+0x14, work = 0x18
     *   at task payload +0x4C)
     *   +0x00 4 x s16 header (+0x06 unread by the callback)
     *   +0x08 u32 unread; data: zero
     *   +0x0C u32 unread; data: zero
     *   +0x10 u32 flags battle_command_chara_break_task (0x40000000)
     *   +0x14 s16 start battle_command_chara_break_task
     *   +0x16 s16 end battle_command_chara_break_task
     *   +0x18 f32[4] ? unread; data: f32
     *   +0x28 s16 ? unread; data: 0
     *   +0x2A s16 end2 battle_command_chara_break_task
     *   +0x2C u32[2] unread; data: zero
     */
    {3, 0x26, 0x34, "CHARA BREAK", "4h2ww2h4w2h2w"},
    /*
     * kind 3 id 0x27 SET PAUSE, 0x3C bytes; handler battle_command_set_pause_start
     * Read by: battle_command_set_pause_start (handler), battle_command_set_pause_task (task callback; POINTER to payload at its 0x14 payload
     *   +0x10), battle_command_task_abort_check
     *   +0x00 4 x s16 header
     *   +0x08 u32 unread; data: zero
     *   +0x0C u32 unread; data: zero
     *   +0x10 u32 unread; data: zero
     *   +0x14 s16[10] action battle_command_set_pause_task -> battle_character_start_action_motion/battle_match_dispatch_entries_temporary
     *   +0x28 s16[10] frame battle_command_set_pause_task
     */
    {3, 0x27, 0x3C, "SET PAUSE", "4h3w20h"},
    /*
     * kind 3 id 0x28 CHARASHADOW, 0x54 bytes; handler battle_command_charashadow_start
     * Read by: battle_command_charashadow_start (handler), battle_command_charashadow_task (task callback, ASM-OWNED, C reference
     *   the decompiled source; POINTER to payload at child+0x18, child = 0x1C at task payload +0x4C),
     *   battle_effect_attachment_matrix_create/battle_effect_attachment_matrix_free, battle_effect_render_context_init
     *   +0x00 4 x s16 header (callback does not call battle_command_task_abort_check)
     *   +0x08 u32 model id battle_command_charashadow_start -> battle_model_reference_load_by_id ptr-in-view: battle_command_charashadow_start (void *unk8)
     *   +0x0C u32 unread; data: zero
     *   +0x10 u32 flags/resource battle_command_charashadow_task (lwz 0x10 -> battle_effect_attachment_matrix_create flags, battle_effect_render_context_init resource)
     *   +0x14 s16[3] joints battle_command_charashadow_task (lha 0x14; mode 1: lhax 0x14+2i, i<3) -> battle_effect_attachment_matrix_create/battle_effect_attachment_matrix_free
     *   +0x1A s16 ? unread; data: 0
     *   +0x1C f32[3] point0 battle_command_charashadow_task (battle_vector_copy/battle_point_transform_optional on +0x1C+0xC*i)
     *   +0x28 f32[3] point1 battle_command_charashadow_task (mode 1)
     *   +0x34 f32[3] point2 battle_command_charashadow_task (mode 1) (+0x20 = point0.y: lfs read and stfs WRITE)
     *   +0x40 s16 mode battle_command_charashadow_task (lha 0x40)
     *   +0x42 s16 pad unread; data: 0
     *   +0x44 f32 battle_command_charashadow_task (lfs 0x44)
     *   +0x48 f32[3] battle_command_charashadow_task (battle_vector_copy from +0x48; lfs 0x48, lfs 0x50)
     */
    {3, 0x28, 0x54, "CHARASHADOW", "4h3w4h9w2hw3w"},
    /*
     * kind 3 id 0x29 RANGEHIT, 0x28 bytes; handler battle_command_rangehit_start
     * Read by: battle_command_rangehit_start (handler), battle_command_area_effect_task (task callback; POINTER to payload at its 0x24 payload
     *   +0x20)
     *   +0x00 4 x s16 header +0x06 flags battle_command_area_effect_task
     *   +0x08 u32 unread; data: zero
     *   +0x0C u32 unread; data: zero
     *   +0x10 u32 flags battle_command_area_effect_task (0x4000, 0x8000)
     *   +0x14 s16 min battle_command_area_effect_task
     *   +0x16 s16 max battle_command_area_effect_task
     *   +0x18 s16 x battle_command_area_effect_task -> battle_match_dispatch_list_nodes/battle_object_prepare_update
     *   +0x1A s16 y battle_command_area_effect_task
     *   +0x1C u32 unread; data: zero
     *   +0x20 s16 x battle_command_area_effect_task (cast s8) -> battle_grid_collect_rectangle
     *   +0x22 s16 y battle_command_area_effect_task (cast s8) -> battle_grid_collect_rectangle
     *   +0x24 u32 unread; data: zero
     */
    {3, 0x29, 0x28, "RANGEHIT", "4h3w4hw2hw"},
    /*
     * kind 3 id 0x2A SYSTEM CAMERA, 0x24 bytes; handler battle_command_system_camera_start
     * Read by: battle_command_system_camera_start (handler), battle_command_system_camera_task (task callback; POINTER to payload at body+0x178, body =
     *   0x17C task payload), and its mode handlers through body+0x178: battle_camera_action_setup, battle_camera_action_look_at, battle_camera_action_orbit_resume,
     *   battle_camera_action_track_to_partner, battle_camera_action_glide_to_target, battle_camera_action_orbit_then_cut, battle_camera_action_frame_pair_side, battle_camera_action_swing_around_point, battle_camera_action_swing_to_actor_point; battle_command_task_abort_check
     *   +0x00 4 x s16 header
     *   +0x08 u32 unread; data: zero
     *   +0x0C u32 unread; data: zero
     *   +0x10 u32 flags battle_command_system_camera_task, battle_camera_action_setup, battle_camera_action_look_at, battle_camera_action_orbit_resume, battle_camera_action_glide_to_target, battle_camera_action_frame_pair_side,
     *       battle_camera_action_swing_around_point, battle_camera_action_swing_to_actor_point
     *   +0x14 f32 value battle_camera_action_look_at, battle_camera_action_orbit_resume, battle_camera_action_swing_around_point (value_14)
     *   +0x18 s16 start battle_command_system_camera_task and all mode handlers
     *   +0x1A s16 ? unread; data: 0
     *   +0x1C s16 end battle_command_system_camera_task, battle_camera_action_orbit_then_cut (field_1C)
     *   +0x1E s16 wait battle_camera_action_glide_to_target (wait), battle_camera_action_track_to_partner (end_1E), battle_camera_action_orbit_then_cut (field_1E)
     *   +0x20 s16 duration battle_camera_action_glide_to_target, battle_camera_action_track_to_partner (count_20), battle_camera_action_orbit_then_cut (field_20), battle_camera_action_swing_to_actor_point (WRITE 15)
     *   +0x22 s16 mode battle_command_system_camera_task (read/WRITE), battle_camera_action_setup, battle_camera_action_look_at, battle_camera_action_orbit_resume (kind_22)
     */
    {3, 0x2A, 0x24, "SYSTEM CAMERA", "4h4w6h"},
    /*
     * kind 3 id 0x2B PAUSE RANGE, 0x2C bytes; handler battle_command_pause_range_start
     * Read by: battle_command_pause_range_start (handler), battle_command_pause_range_task (task callback; POINTER to payload at its 0x38 payload
     *   +0x10), battle_grid_collect_rectangle (origin Vec3f*), battle_command_task_abort_check
     *   +0x00 4 x s16 header
     *   +0x08 u32 unread; data: zero
     *   +0x0C u32 unread; data: zero
     *   +0x10 u32 unread; data: zero
     *   +0x14 s16 action battle_command_pause_range_task -> battle_character_start_action_motion
     *   +0x16 s16 modulus battle_command_pause_range_task
     *   +0x18 s16 base battle_command_pause_range_task
     *   +0x1A s16 x battle_command_pause_range_task -> battle_grid_collect_rectangle (s8 width)
     *   +0x1C s16 y battle_command_pause_range_task -> battle_grid_collect_rectangle (s8 height)
     *   +0x1E s16 pad unread; data: 0
     *   +0x20 f32[3] origin battle_grid_collect_rectangle (Vec3f *origin, battle_vector_copy). battle_command_pause_range_task declares it `u8 extra_20[4]`
     *       and passes its address; battle_grid_collect_rectangle reads 3 floats. data: zero.
     */
    {3, 0x2B, 0x2C, "PAUSE RANGE", "4h3w6h3w"},
    /*
     * kind 3 id 0x2C CHARA PRESS, 0x44 bytes; handler battle_command_chara_press_start
     * Read by: battle_command_chara_press_start (handler), battle_command_chara_press_task (task callback; POINTER to payload at its 0x4C payload
     *   +0x48), battle_command_task_abort_check
     *   +0x00 4 x s16 header
     *   +0x08 u32 unread; data: zero
     *   +0x0C u32 unread; data: zero
     *   +0x10 u32 unread; data: zero
     *   +0x14 u32 unread; data: zero
     *   +0x18 s16 start battle_command_chara_press_task
     *   +0x1A s16 duration battle_command_chara_press_task
     *   +0x1C s16 finish battle_command_chara_press_task
     *   +0x1E s16 curve_start battle_command_chara_press_task
     *   +0x20 s16 curve_end battle_command_chara_press_task
     *   +0x22 s16 pad unread; data: 0
     *   +0x24 f32[3] scale battle_command_chara_press_task
     *   +0x30 f32[3] rate battle_command_chara_press_task
     *   +0x3C u32[2] unread; data: zero
     */
    {3, 0x2C, 0x44, "CHARA PRESS", "4h4w6h3w3w2w"},
    /*
     * kind 3 id 0x2D MODEL BIND, 0x2C bytes; handler battle_command_model_bind_start
     * Read by: battle_command_model_bind_start (handler), battle_command_hold_at_attachment_task (task callback; POINTER to payload at its 0x2C payload
     *   +0x24), battle_effect_attachment_matrix_create/battle_effect_attachment_matrix_free, battle_command_task_abort_check
     *   +0x00 4 x s16 header
     *   +0x08 u32 unread; data: zero
     *   +0x0C u32 unread; data: zero
     *   +0x10 u32 flags battle_command_hold_at_attachment_task -> battle_effect_attachment_matrix_create/battle_effect_attachment_matrix_free
     *   +0x14 u32 unread; data: zero
     *   +0x18 s16 first battle_command_hold_at_attachment_task
     *   +0x1A s16 second battle_command_hold_at_attachment_task
     *   +0x1C s16 joint battle_command_hold_at_attachment_task -> battle_effect_attachment_matrix_create/battle_effect_attachment_matrix_free
     *   +0x1E s16 pad unread; data: 0
     *   +0x20 u32[3] unread; data: zero
     */
    {3, 0x2D, 0x2C, "MODEL BIND", "4h4w4h3w"},
    /*
     * kind 3 id 0x2E ICON CONTROLL, 0x20 bytes; handler battle_command_icon_controll_start
     * Read by: battle_command_icon_controll_start (handler), battle_command_icon_controll_task (task callback; POINTER to payload at its 0xC payload +0x8),
     *   battle_command_task_abort_check
     *   +0x00 4 x s16 header
     *   +0x08 u32 unread; data: zero
     *   +0x0C u32 unread; data: zero
     *   +0x10 u32 flags battle_command_icon_controll_task (0x20000000, 0x40000000, 0x80000000)
     *   +0x14 s16 start battle_command_icon_controll_task
     *   +0x16 s16 end battle_command_icon_controll_task
     *   +0x18 s16 ? unread; data: 0
     *   +0x1A s16 duration battle_command_icon_controll_task
     *   +0x1C s16 action battle_command_icon_controll_task
     *   +0x1E s16 pad unread; data: 0
     */
    {3, 0x2E, 0x20, "ICON CONTROLL", "4h3w6h"},
    /*
     * kind 3 id 0x2F UPSMOKE SP, 0x178 bytes; handler battle_command_upsmoke_sp_start
     * Read by: battle_command_upsmoke_sp_start (handler), battle_command_rising_particles_task (task callback; POINTER to payload at state+0x40, state =
     *   0x44 at task payload +0x4C), battle_effect_keyframe_value, battle_command_task_abort_check
     *   +0x00 4 x s16 header
     *   +0x08 u32 model id battle_command_upsmoke_sp_start -> battle_model_reference_load_by_id; battle_command_rising_particles_task (u32 model -> battle_mld_add_reference) ptr-in-view:
     *       battle_command_upsmoke_sp_start (void *model)
     *   +0x0C u32 unread; data: zero
     *   +0x10 u32 flags battle_command_rising_particles_task (&15, 0x20000000, battle_effect_flags_to_render_mode)
     *   +0x14 s16 start battle_command_upsmoke_sp_start
     *   +0x16 s16 jitter battle_command_upsmoke_sp_start
     *   +0x18 s16 end battle_command_upsmoke_sp_start
     *   +0x1A s16 fade_in battle_command_rising_particles_task
     *   +0x1C s16 fade_out battle_command_rising_particles_task
     *   +0x1E s16 count battle_command_upsmoke_sp_start
     *   +0x20 s16 step battle_command_upsmoke_sp_start
     *   +0x22 s16 ? unread; data: 0
     *   +0x24 f32 acceleration battle_command_rising_particles_task
     *   +0x28 f32 jitter_x battle_command_rising_particles_task
     *   +0x2C f32 speed_y battle_command_rising_particles_task
     *   +0x30 f32 jitter_z battle_command_rising_particles_task
     *   +0x34 f32 scale battle_command_upsmoke_sp_start
     *   +0x38 f32 limit battle_command_upsmoke_sp_start
     *   +0x3C f32 delta battle_command_upsmoke_sp_start
     *   +0x40 s16 render battle_command_upsmoke_sp_start (==8 -> random)
     *   +0x42 {s16,s16}[64] table battle_effect_keyframe_value (config + 0x42)
     *   +0x142 s16 transform_start battle_command_rising_particles_task
     *   +0x144 s16 transform_end battle_command_rising_particles_task
     *   +0x146 s16 groups battle_command_upsmoke_sp_start
     *   +0x148 f32 radius battle_command_upsmoke_sp_start
     *   +0x14C f32 height battle_command_upsmoke_sp_start
     *   +0x150 f32 radius_jitter battle_command_upsmoke_sp_start
     *   +0x154 f32 height_jitter battle_command_upsmoke_sp_start
     *   +0x158 f32 first battle_command_upsmoke_sp_start
     *   +0x15C f32 second battle_command_upsmoke_sp_start
     *   +0x160 s16 opacity battle_command_rising_particles_task (read and WRITTEN, clamp to 255)
     *   +0x162 s16 pad unread; data: 0
     *   +0x164 f32[3] position battle_command_rising_particles_task (battle_vector_copy/battle_object_local_to_world/battle_actor_transform_point_by_record/battle_character_transform_point)
     *   +0x170 f32 oscillation battle_command_rising_particles_task
     *   +0x174 f32 angle_step battle_command_rising_particles_task
     */
    {3, 0x2F, 0x178, "UPSMOKE SP", "4h3w8h7w132h6w2h5w"},
    /*
     * kind 3 id 0x30 SCREENSHOT, 0x30 bytes; handler battle_command_screenshot_start
     * Read by: battle_command_screenshot_start (handler: battle_command_params_apply_to_actor; battle_model_reference_load_by_id(+0x8)); battle_command_screenshot_task (task cb, payload ptr at
     *   task payload +0x8C, view `Sequence`); battle_command_task_abort_check (+0x6)
     *   +0x00..+0x07 4x s16 common header
     *   +0x08 s32 model id battle_model_reference_load_by_id (handler, void* in view), battle_mld_add_reference/battle_mld_file_id_release(sequence->resource)
     *       (cb)
     *   +0x0C u32 ? unread; data zero
     *   +0x10 u32 flags battle_command_screenshot_task (& 0x08000000 clamp last frame); data 0, 0x08000000
     *   +0x14 s16 start battle_command_screenshot_task
     *   +0x16 s16 end battle_command_screenshot_task
     *   +0x18 s16 unknown18 unread (declared s16); data: 0
     *   +0x1A s16 fade_duration battle_command_screenshot_task; data 0x10..0x24
     *   +0x1C s16 release battle_command_screenshot_task
     *   +0x1E s16 pad unread; data zero
     *   +0x20 f32[3] rotation battle_command_screenshot_task (*182.04 -> int angle)
     *   +0x2C f32 frame battle_command_screenshot_task; data 0.0, 8.0
     */
    {3, 0x30, 0x30, "SCREENSHOT", "4hwww6h4w"},
    /*
     * kind 3 id 0x31 CONE COLISION, 0x34 bytes; handler battle_command_cone_colision_start
     * Read by: battle_command_cone_colision_start (battle_command_params_apply_to_actor only); battle_command_sweeping_hit_area_task (task cb, view Fn800565B0Config)
     *   +0x00..+0x07 4x s16 common header (+0x6 flags_06 read by battle_command_sweeping_hit_area_task directly, & 0x2000)
     *   +0x08 u32 model id unread; data zero
     *   +0x0C u32 ? unread; data zero
     *   +0x10 s32 flags_10 battle_command_sweeping_hit_area_task (&0xF mode, &0x400)
     *   +0x14 s16 start_14 battle_command_sweeping_hit_area_task
     *   +0x16 s16 limit_16 battle_command_sweeping_hit_area_task
     *   +0x18 s16 kind_18 battle_command_sweeping_hit_area_task (-> battle_motion_matrix_push u16)
     *   +0x1A s16 pad unread; data zero
     *   +0x1C f32[3] origin_1C battle_command_sweeping_hit_area_task (battle_vector_copy vec copy, battle_point_transform_optional/battle_object_local_to_world)
     *   +0x28 f32 speed_28 battle_command_sweeping_hit_area_task
     *   +0x2C u32 flags_2C battle_command_sweeping_hit_area_task (0x400/0x2000/0x4000/0x8000)
     *   +0x30 f32 scale_30 battle_command_sweeping_hit_area_task (battle_spread_to_xz_direction)
     */
    {3, 0x31, 0x34, "CONE COLISION", "4hwww4h3wwww"},
    /*
     * kind 3 id 0x32 EFFECT WAIT, 0x14 bytes; handler - (+0x24 cb battle_command_effect_wait_hook is empty)
     * Read by: only battle_match_build_tree/battle_match_find_next_run (+0x0, +0x4). No +0x28 handler; battle_match_dispatch_group3_handler returns 0.
     *   +0x00..+0x07 4x s16 common header (only +0/+4 read)
     *   +0x08 u32 unread; data zero
     *   +0x0C u32 unread; data zero
     *   +0x10 s16, +0x12 s16 unread; data: 0x0000..0x00xx in the high half, low half 0 (e.g. 00060000) ->
     *       halfwords
     */
    {3, 0x32, 0x14, "EFFECT WAIT", "4hww2h"},
    /*
     * kind 3 id 0x33 PARTICLE SPR, 0x15C bytes; handler battle_command_particle_spr_start
     * Read by: battle_command_particle_spr_start (battle_command_params_apply_to_actor; battle_model_reference_load_by_id(+0x8)); battle_command_particle_spr_task (task cb, view `Config`); battle_command_task_abort_check
     *   +0x00..+0x07 4x s16 common header
     *   +0x08 u32 model battle_model_reference_load_by_id (handler, void*), battle_mld_add_reference/battle_mld_file_id_release (cb, u32)
     *   +0x0C u32 ? unread; data zero
     *   +0x10 u32 flags battle_command_particle_spr_task (also passed to battle_effect_attachment_matrix_create/battle_effect_attachment_matrix_free as u32)
     *   +0x14 s16 start, +0x16 s16 end, +0x18 s16 fade_out, +0x1A s16 fade_in battle_command_particle_spr_task
     *   +0x1C f32 scale, +0x20 f32 limit, +0x24 f32 step battle_command_particle_spr_task
     *   +0x28 s16 attachment battle_command_particle_spr_task (battle_effect_attachment_matrix_create/battle_effect_attachment_matrix_free s16 arg)
     *   +0x2A u8[0x104] unread by any reader; data: s16 pairs at +0x2A..+0x63 (00010002, 0001000D...), zero
     *       after -> halfwords (130h). Looks like the same {s16 value, s16 duration} keyframe list as 0x39/0x46, but
     *       nothing here reads it.
     *   +0x12E s16 count battle_command_particle_spr_task (alloc count*12, count*4)
     *   +0x130 f32 radius, +0x134 f32 height, +0x138 f32 height_range battle_command_particle_spr_task
     *   +0x13C u8[8] unread; data zero
     *   +0x144 s16 opacity battle_command_particle_spr_task; data 0x00FF
     *   +0x146 s16 pad unread; data zero
     *   +0x148 f32[3] origin battle_command_particle_spr_task (x,z read; y unread but f32 data)
     *   +0x154 f32 oscillation, +0x158 f32 angle_step battle_command_particle_spr_task
     */
    {3, 0x33, 0x15C, "PARTICLE SPR", "4hwww4h3wh130hh3w2w2h3w2w"},
    /*
     * kind 3 id 0x34 ZOOM SCREEN, 0x38 bytes; handler battle_command_zoom_screen_start
     * Read by: battle_command_zoom_screen_start (battle_command_params_apply_to_actor only); battle_command_zoom_screen_task (cb: only frees its child, never reads the payload)
     *   +0x00..+0x07 4x s16 header; +0x08 u32 model id (unread); +0x0C..+0x37 unread, no data -> words (guess)
     */
    {3, 0x34, 0x38, "ZOOM SCREEN", "4hww10w"},
    /*
     * kind 3 id 0x35 DEBUG FRAME, 0x18 bytes; handler battle_command_debug_frame_start
     * Read by: battle_command_debug_frame_start (battle_command_params_apply_to_actor only); battle_command_debug_frame_task (cb: finishes immediately, reads nothing)
     *   +0x00..+0x07 4x s16 header; +0x08 u32, +0x0C u32 unread zero
     *   +0x10 u32 unread; data 0x00008000 (flags-like)
     *   +0x14 s16, +0x16 s16 unread; data 0x0057/0x0000 (start/end pattern)
     */
    {3, 0x35, 0x18, "DEBUG FRAME", "4hwww2h"},
    /*
     * kind 3 id 0x36 SE REQUEST, 0x2C bytes; handler battle_command_se_request_start
     * Read by: battle_command_se_request_start (battle_command_params_apply_to_actor); battle_command_se_request_task (task cb, view Fn80055A38Source); battle_command_task_abort_check
     *   +0x00..+0x07 4x s16 header; +0x08 u32 model id unread (data zero); +0x0C unread zero
     *   +0x10 u32 flags_10 battle_command_se_request_task; data 0, 0x8000
     *   +0x14 u32 pad unread; data zero
     *   +0x18 s16 kind_18 battle_command_se_request_task (switch)
     *   +0x1A s16 start_1A battle_command_se_request_task
     *   +0x1C s16 end_1C battle_command_se_request_task
     *   +0x1E s16 index_1E battle_command_se_request_task (cast s8)
     *   +0x20 s16 sound_20 battle_command_se_request_task (battle_action_sound_id_at)
     *   +0x22 s16 priority_22 battle_command_se_request_task (sound_effect_play)
     *   +0x24 s16 sound_24 battle_command_se_request_task
     *   +0x26 s16 sound_26 battle_command_se_request_task
     *   +0x28 s16, +0x2A s16 unread; data 0x000E/0x0000, 0x0022/0x0000 -> halfwords
     */
    {3, 0x36, 0x2C, "SE REQUEST", "4hwwww8h2h"},
    /*
     * kind 3 id 0x37 RANGE FADE, 0x28 bytes; handler battle_command_range_fade_start
     * Read by: battle_command_range_fade_start (battle_command_params_apply_to_actor); battle_command_range_fade_task (task cb, view Fn80055558Config); battle_command_task_abort_check
     *   +0x00..+0x07 header; +0x08 u32 model id unread (zero); +0x0C unread zero
     *   +0x10 u32 flags_10 battle_command_range_fade_task (0x10000000/0x40000000/0x80000000)
     *   +0x14 s16 start1, +0x16 s16 duration1, +0x18 s16 start2, +0x1A s16 duration2 battle_command_range_fade_task
     *   +0x1C u16 mode_1C battle_command_range_fade_task
     *   +0x1E s16 arg_1E battle_command_range_fade_task
     *   +0x20 u32 pad_20 unread; data zero
     *   +0x24 f32 radius_24 battle_command_range_fade_task
     */
    {3, 0x37, 0x28, "RANGE FADE", "4hwww6hww"},
    /*
     * kind 3 id 0x38 OFFSET MOVE, 0x30 bytes; handler battle_command_offset_move_start
     * Read by: battle_command_offset_move_start (battle_command_params_apply_to_actor); battle_command_offset_move_task (task cb, raw offsets; host override
     *   src/game/battle/fn_800553FC.c); battle_command_task_abort_check
     *   +0x00..+0x07 header; +0x08 u32 model id unread (zero); +0x0C, +0x10 unread zero
     *   +0x14 s16 start battle_command_offset_move_task
     *   +0x16 s16 end battle_command_offset_move_task
     *   +0x18 f32[3] offset battle_command_offset_move_task (battle_object_local_to_world vec transform)
     *   +0x24 u32[3] unread; data zero
     */
    {3, 0x38, 0x30, "OFFSET MOVE", "4hwww2h3w3w"},
    /*
     * kind 3 id 0x39 TEXSCREENEX, 0x12C bytes; handler battle_command_texscreenex_start
     * Read by: battle_command_texscreenex_start (battle_command_params_apply_to_actor; battle_model_reference_load_by_id(+0x8) if nonzero); battle_scrolling_overlay_task (task cb, view
     *   Fn80046704Config); battle_effect_keyframe_value (keyframe table at +0x1E); battle_command_task_abort_check
     *   +0x00..+0x07 header; +0x08 u32 model id (handler void*, cb u32 battle_mld_add_reference/battle_mld_file_id_release); +0x0C unread
     *       zero
     *   +0x10 u32 flags_10 battle_scrolling_overlay_task (0x20000000)
     *   +0x14 s16 start, +0x16 s16 end, +0x18 s16 fade_in_start, +0x1A s16 fade_in, +0x1C s16 fade_out
     *       battle_scrolling_overlay_task
     *   +0x1E {s16 value; s16 duration}[64] (0x100 bytes) battle_effect_keyframe_value (table, s16 halfwords)
     *   +0x11E s16 transform_start, +0x120 s16 transform_end, +0x122 s16 scroll_x, +0x124 s16 scroll_y
     *       battle_scrolling_overlay_task
     *   +0x126 u8 blue, +0x127 u8 green, +0x128 u8 red battle_scrolling_overlay_task
     *   +0x129 u8[3] unread; data zero
     */
    {3, 0x39, 0x12C, "TEXSCREENEX", "4hwww5h128h4h3b3b"},
    /*
     * kind 3 id 0x3A MAGIC HAICHI, 0x28 bytes; handler battle_command_magic_haichi_start
     * Read by: battle_command_magic_haichi_start (battle_command_params_apply_to_actor); battle_command_magic_haichi_task (task cb, view Fn8005C73CResource); battle_command_task_abort_check
     *   +0x00..+0x07 header; +0x08 u32 model id unread (zero); +0x0C unread zero
     *   +0x10 u32 unread; data zero (NB: this type's flags are at +0x14, not +0x10)
     *   +0x14 u32 flags_14 battle_command_magic_haichi_task (0x20000000/0x40000000/0x80000000)
     *   +0x18 s16 threshold_18, +0x1A s16 threshold_1A battle_command_magic_haichi_task
     *   +0x1C f32 value_1C, +0x20 f32 value_20 battle_command_magic_haichi_task
     *   +0x24 s8 count_24 battle_command_magic_haichi_task (byte)
     *   +0x25 u8[3] unread; data zero
     */
    {3, 0x3A, 0x28, "MAGIC HAICHI", "4hwwww2hwwb3b"},
    /*
     * kind 3 id 0x3B STREAM SET, 0x24 bytes; handler battle_command_stream_set_start
     * Read by: battle_command_stream_set_start (battle_command_params_apply_to_actor); battle_command_stream_set_task (task cb, view Fn8005C480Owner); battle_command_task_abort_check
     *   +0x00..+0x07 header (+0x4 data 0x8000-ish halves)
     *   +0x08..+0x1B u32 x5 unread; data zero
     *   +0x1C s16 end_1C battle_command_stream_set_task
     *   +0x1E s16 unread; data zero
     *   +0x20 u32 unread; data zero
     */
    {3, 0x3B, 0x24, "STREAM SET", "4h5w2hw"},
    /*
     * kind 3 id 0x3C DRAGONMOVE, 0x54 bytes; handler battle_command_dragonmove_start
     * Read by: battle_command_dragonmove_start (battle_command_params_apply_to_actor); battle_command_dragonmove_task (task cb, view Fn8005C328Resource)
     *   +0x00..+0x07 header; +0x08, +0x0C unread zero
     *   +0x10 u16 mode_10 battle_command_dragonmove_task (switch)
     *   +0x12 u16 count_12 battle_command_dragonmove_task (rand % count)
     *   +0x14 f32[4][3] vectors_14 battle_command_dragonmove_task (battle_vector_copy vec copy)
     *   +0x44 f32[4] values_44 battle_command_dragonmove_task
     */
    {3, 0x3C, 0x54, "DRAGONMOVE", "4hww2h12w4w"},
    /*
     * kind 3 id 0x3D TOKUSHUTAIKI, 0x18 bytes; handler battle_command_tokushutaiki_start
     * Read by: battle_command_tokushutaiki_start (battle_command_params_apply_to_actor); battle_command_tokushutaiki_task (task cb, view Fn8005C188Resource)
     *   +0x00..+0x07 header; +0x08, +0x0C unread zero
     *   +0x10 u32 flags_10 battle_command_tokushutaiki_task (0x40000000/0x80000000)
     *   +0x14 s16 first_14, +0x16 s16 second_16 battle_command_tokushutaiki_task (battle_actor_find_record args)
     */
    {3, 0x3D, 0x18, "TOKUSHUTAIKI", "4hwww2h"},
    /*
     * kind 3 id 0x3E CAMERA EFFECT, 0x30 bytes; handler battle_command_camera_effect_start
     * Read by: battle_command_camera_effect_start (battle_command_params_apply_to_actor); battle_command_camera_effect_task (task cb, view Fn8005BF30Source); battle_command_task_abort_check
     *   +0x00..+0x07 header; +0x08, +0x0C, +0x10 unread zero (flags at +0x14 for this type)
     *   +0x14 u32 flags_14 battle_command_camera_effect_task (0x04000000..0x80000000)
     *   +0x18 s16 first_frame_18, +0x1A s16 last_frame_1A battle_command_camera_effect_task
     *   +0x1C f32[3] position_1C battle_command_camera_effect_task
     *   +0x28 u32[2] unread; data zero
     */
    {3, 0x3E, 0x30, "CAMERA EFFECT", "4hwwww2h3w2w"},
    /*
     * kind 3 id 0x3F MOTION BIND, 0x2C bytes; handler battle_command_motion_bind_start
     * Read by: battle_command_motion_bind_start (battle_command_params_apply_to_actor; battle_model_reference_load_by_id(+0x8)); battle_effect_hold_source_actor_task (task cb, view Fn8005BBC4Owner);
     *   battle_command_task_abort_check
     *   +0x00..+0x07 header
     *   +0x08 s32 helper_08 (model id) battle_model_reference_load_by_id (handler void*), battle_mld_add_reference/battle_mld_file_id_release (cb int), copied to
     *       payload +0x50
     *   +0x0C u32 unread; data zero
     *   +0x10 u32 flags_10 battle_effect_hold_source_actor_task (0x08000000)
     *   +0x14 u32 unread; data zero
     *   +0x18 f32[3] vector_18 battle_effect_hold_source_actor_task (battle_vector_copy)
     *   +0x24 f32 step_24 battle_effect_hold_source_actor_task
     *   +0x28 s16 threshold_28, +0x2A s16 threshold_2A battle_effect_hold_source_actor_task
     */
    {3, 0x3F, 0x2C, "MOTION BIND", "4hwwww3ww2h"},
    /*
     * kind 3 id 0x40 MOTION PAUSE2, 0x18 bytes; handler battle_command_motion_pause2_start
     * Read by: battle_command_motion_pause2_start (battle_command_params_apply_to_actor; battle_model_reference_load_by_id(((void **)p)[2]); struct copy of all 0x18 bytes);
     *   battle_command_motion_pause2_task (task cb, reads the COPY via view Fn8005BAA0Config + payload thresholds); battle_command_task_abort_check (on
     *   the copy)
     *   +0x00..+0x07 header (+0x6 read from the copy by battle_command_task_abort_check)
     *   +0x08 s32 model id battle_command_motion_pause2_start (void*), battle_command_motion_pause2_task helper_08 (int; battle_mld_add_reference/battle_mld_file_id_release)
     *   +0x0C u32, +0x10 u32 unread; data zero
     *   +0x14 s16 threshold (start), +0x16 s16 threshold (end) battle_command_motion_pause2_task
     */
    {3, 0x40, 0x18, "MOTION PAUSE2", "4hwww2h"},
    /*
     * kind 3 id 0x41 MLDLINK SET, 0x18 bytes; handler - (+0x24 cb battle_command_mldlink_set_hook is empty)
     * Read by: only battle_match_build_tree/battle_match_find_next_run (+0x0, +0x4). No +0x28 handler.
     */
    {3, 0x41, 0x18, "MLDLINK SET", "4hwww2h"},
    /*
     * kind 3 id 0x42 SCREEN BULLER, 0x3C bytes; handler battle_command_screen_buller_start
     * Read by: battle_command_screen_buller_start (battle_command_params_apply_to_actor; battle_model_reference_load_by_id(+0x8) if nonzero); battle_command_screen_buller_task (task cb, view
     *   Fn8005B648Owner); battle_command_task_abort_check
     *   +0x00..+0x07 header
     *   +0x08 s32 helper_08 (model id) battle_command_screen_buller_start (int), battle_command_screen_buller_task (battle_mld_add_reference/battle_mld_file_id_release)
     *   +0x0C u32 unread; data zero
     *   +0x10 u32 flags_10 battle_command_screen_buller_task (0x8000)
     *   +0x14 u32 unread; data zero
     *   +0x18 s16 threshold_18, +0x1A s16 threshold_1A battle_command_screen_buller_task
     *   +0x1C s16 unread; data zero
     *   +0x1E s16 mode_1E battle_command_screen_buller_task
     *   +0x20 f32 value_20, +0x24 f32 value_24, +0x28 f32 value_28, +0x2C f32 step_2C,
     *   +0x30 f32 value_30, +0x34 f32 value_34, +0x38 f32 value_38 battle_command_screen_buller_task
     */
    {3, 0x42, 0x3C, "SCREEN BULLER", "4hwwww2hhh7w"},
    /*
     * kind 3 id 0x43 TEXCOPYMODEL, 0x58 bytes; handler battle_command_texcopymodel_start
     * Read by: battle_command_texcopymodel_start (battle_command_params_apply_to_actor; battle_model_reference_load_by_id(+0x8)); battle_command_copy_texture_task (task cb, view Fn8005B2C8Source);
     *   ninja_records_apply_selection_bitset -> bit_array_set_clear_test (selection bitmask as u32 words)
     *   +0x00..+0x07 header
     *   +0x08 s32 resource_08 (model id) battle_model_reference_load_by_id (void*), battle_mld_add_reference/battle_mld_file_id_is_special/battle_mld_file_id_release (s32)
     *   +0x0C u32 ? unread; data zero
     *   +0x10 u32 flags_10 battle_command_copy_texture_task (0x80000000); data 0x40000000 seen
     *   +0x14 s16 start_14 battle_command_copy_texture_task
     *   +0x16 s16, +0x18 s16, +0x1A s16 unread; data 0x008C, 0, 0
     *   +0x1C u8 level_1C battle_command_copy_texture_task (byte)
     *   +0x1D u8[3] unread; data zero
     *   +0x20 f32[3] unread; data 1.0f,1.0f,1.0f
     *   +0x2C u32[8] selection_2C ninja_records_apply_selection_bitset -> bit_array_set_clear_test (bits[i/32] & 1<<(i%32), u32 words)
     *   +0x4C s16 unread; data zero
     *   +0x4E s16 length_4E battle_command_copy_texture_task
     *   +0x50 u32[2] unread; data zero
     */
    {3, 0x43, 0x58, "TEXCOPYMODEL", "4hwwwh3hb3b3w8whh2w"},
    /*
     * kind 3 id 0x44 ENVTEXFADE, 0x20 bytes; handler battle_command_envtexfade_start
     * Read by: battle_command_envtexfade_start (battle_command_params_apply_to_actor); battle_command_fade_model_task (task cb, view Fn8005B094Settings) (no battle_command_task_abort_check call)
     *   +0x00..+0x07 header; +0x08, +0x0C, +0x10 unread zero
     *   +0x14 s16 start_14 battle_command_fade_model_task
     *   +0x16 s16 unread; data 0x0118
     *   +0x18 s16 divisor_18 battle_command_fade_model_task
     *   +0x1A s16 unread; data zero
     *   +0x1C u8 target_1C battle_command_fade_model_task (byte); data 0xFF
     *   +0x1D u8[3] unread; data zero
     */
    {3, 0x44, 0x20, "ENVTEXFADE", "4hwwwhhhhb3b"},
    /*
     * kind 3 id 0x45 MOTION BIND+, 0x3C bytes; handler battle_command_motion_bind_plus_start
     * Read by: battle_command_motion_bind_plus_start (battle_command_params_apply_to_actor; battle_model_reference_load_by_id(+0x8)); battle_effect_hold_member_task (task cb, view Fn8005ACD4Owner);
     *   battle_command_task_abort_check
     *   +0x00..+0x07 header
     *   +0x08 s32 helper_08 (model id) battle_model_reference_load_by_id (void*), battle_effect_hold_member_task (int; battle_mld_add_reference/battle_mld_file_id_release; copied to
     *       payload +0x50)
     *   +0x0C u32 flags_0C declared u32, unread; data zero
     *   +0x10 u32 flags_10 battle_effect_hold_member_task (0x08000000)
     *   +0x14 u32 unread; data zero
     *   +0x18 s16 id_18 battle_effect_hold_member_task (cast s8 -> battle_character_find_by_id)
     *   +0x1A s16 unread; data zero
     *   +0x1C f32[3] vector_1C battle_effect_hold_member_task (battle_vector_copy)
     *   +0x28 f32[3] values_28 battle_effect_hold_member_task (*const -> int)
     *   +0x34 f32 step_34 battle_effect_hold_member_task
     *   +0x38 s16 threshold_38, +0x3A s16 threshold_3A battle_effect_hold_member_task
     */
    {3, 0x45, 0x3C, "MOTION BIND+", "4hwwwwhh3w3ww2h"},
    /*
     * kind 3 id 0x46 SPARC MODEL, 0x164 bytes; handler battle_command_sparc_model_start (shared with kind 3 id 0x02 SPARC, same
     * size)
     * Read by: battle_command_sparc_model_start (battle_command_params_apply_to_actor; battle_model_reference_load_by_id(+0x8); struct copy of all 0x164 bytes); battle_particle_burst_emitter_task (task
     *   cb, view `Emitter`, reads the COPY); child tasks battle_falling_particle_task (battle_effect_keyframe_value keyframes on the copied blob)
     *   and battle_bouncing_debris_task
     *   +0x00 u32[4] callback_28 (header +0x0..+0xF as raw words): words[2] = model id read by
     *       battle_mld_add_reference/battle_mld_file_id_release (battle_particle_burst_emitter_task), copied whole to child callback_1E0. Width-neutral struct copy;
     *       the header fields are s16 (battle_command_params_apply_to_actor/battle_command_task_abort_check) -> CONFLICT (benign): battle_particle_burst_emitter_task views +0x0..+0x7
     *       as u32 words[0..1] but only copies them; spec keeps s16.
     *   +0x10 u32 flags_38 battle_particle_burst_emitter_task
     *   +0x14 s16 end_3C, +0x16 s16 child_value_3E, +0x18 s16 child_index_40 battle_particle_burst_emitter_task
     *   +0x1A s16 pad unread; data zero
     *   +0x1C f32[3] velocity_44 battle_particle_burst_emitter_task
     *   +0x28 f32[3] base_50 battle_particle_burst_emitter_task
     *   +0x34 s16 spawn_count_5C, +0x36 s16 random_delay_5E, +0x38 s16 effect_axis_60 battle_particle_burst_emitter_task
     *   +0x3A s16 pad unread; data zero
     *   +0x3C f32 phase_divisor_64, +0x40 f32 effect_amount_68, +0x44 f32 child_value_6C battle_particle_burst_emitter_task
     *   +0x48 f32[3] direction_scale_70 battle_particle_burst_emitter_task
     *   +0x54 f32[3] child_motion_7C battle_particle_burst_emitter_task
     *   +0x60 {s16 value; s16 duration}[64] child_blob_88 battle_falling_particle_task -> battle_effect_keyframe_value (halfwords); data zero in
     *       0x46
     *   +0x160 s16 blob_tail_188 (first), +0x162 s16 blob_tail_18A (last) battle_falling_particle_task -> battle_effect_keyframe_value
     */
    {3, 0x46, 0x164, "SPARC MODEL", "4hwww4h3w3w4hwww3w3w128h2h"},
    /*
     * kind 3 id 0x47 CHARA UV, 0x20 bytes; handler battle_command_chara_uv_start
     * Read by: battle_command_chara_uv_start (battle_command_params_apply_to_actor); battle_command_node_colour_animation_task (task cb, view Fn8005A694ResourceEntry); battle_command_task_abort_check
     *   +0x00..+0x07 header; +0x08..+0x17 u32 x4 unread; data zero
     *   +0x18 s16 index battle_command_node_colour_animation_task (* 0x34)
     *   +0x1A s16 first, +0x1C s16 second battle_command_node_colour_animation_task (chunk_edit_first_drawable_chunk params)
     *   +0x1E s16 unread; data zero
     */
    {3, 0x47, 0x20, "CHARA UV", "4hwwww4h"},
    /*
     * kind 3 id 0x48 PUTMODEL SP, 0x194 bytes; handler battle_command_putmodel_sp_start
     * Read by: battle_command_putmodel_sp_start (handler; resource->unk8 -> battle_model_reference_load_by_id), battle_command_params_apply_to_actor, battle_attached_effect_task (task callback;
     *   payload ptr at child+0x68 of the 0x6C child at task payload+0x4C; view Fn80059D6CConfig, no pointer
     *   members), battle_effect_keyframe_value (transform table at +0x38). Same callback-side layout as PUTMODEL (0x03): same
     *   size 0x194, same +0x24 cb battle_command_putmodel_hook.
     *   +0x000 s16 kind battle_command_params_apply_to_actor
     *   +0x002 s16 slot battle_command_params_apply_to_actor
     *   +0x004 s16 sub battle_command_params_apply_to_actor
     *   +0x006 s16 flags unread here (battle_attached_effect_task does not call battle_command_task_abort_check); data: 0
     *   +0x008 u32 model id battle_command_putmodel_sp_start -> battle_model_reference_load_by_id (declared void*: ptr-in-view battle_command_putmodel_sp_start)
     *   +0x00C u32 unread; data: zero
     *   +0x010 u32 flags_010 battle_attached_effect_task (&0xF mode, 0x20,0x2000,0x04000000,0x08000000,0x20000000; passed to
     *       battle_effect_attachment_matrix_create/battle_effect_attachment_matrix_free/battle_effect_flags_to_render_mode/battle_effect_render_context_init)
     *   +0x014 s16 start_014 battle_attached_effect_task
     *   +0x016 s16 end_016 battle_attached_effect_task
     *   +0x018 s16 active_018 battle_attached_effect_task
     *   +0x01A s16 fade_in_01A battle_attached_effect_task
     *   +0x01C s16 fade_out_01C battle_attached_effect_task
     *   +0x01E s16 parameter_01E battle_attached_effect_task (id to battle_effect_attachment_matrix_create/battle_effect_attachment_matrix_free)
     *   +0x020 f32[3] base_020 battle_attached_effect_task
     *   +0x02C f32[3] initial_02C battle_attached_effect_task
     *   +0x038 s16[64][2] transform battle_effect_keyframe_value ({s16 value; s16 duration} x up to 64 = 0x100 bytes)
     *   +0x138 s16 transform_start battle_attached_effect_task
     *   +0x13A s16 transform_end battle_attached_effect_task
     *   +0x13C f32[3] velocity_13C battle_attached_effect_task
     *   +0x148 f32[3] word_delta_148 battle_attached_effect_task (floats, scaled then added to int words)
     *   +0x154 f32[3] vector_delta battle_attached_effect_task
     *   +0x160 s16 vector_start battle_attached_effect_task
     *   +0x162 s16 vector_count battle_attached_effect_task
     *   +0x164 f32[3] initial_vector battle_attached_effect_task
     *   +0x170 f32[3] second_delta battle_attached_effect_task
     *   +0x17C s16 second_start battle_attached_effect_task
     *   +0x17E s16 second_count battle_attached_effect_task
     *   +0x180 s16[2] pair_180 battle_attached_effect_task (-> chunk_edit_first_drawable_chunk values)
     *   +0x184 f32 phase_step_184 battle_attached_effect_task
     *   +0x188 s16 word_start battle_attached_effect_task
     *   +0x18A s16 word_end battle_attached_effect_task
     *   +0x18C s16 render_value battle_attached_effect_task
     *   +0x18E s16 active_end battle_attached_effect_task
     *   +0x190 s16 active_reset battle_attached_effect_task (READ AND WRITTEN: = end_016 when active_end >= active_reset)
     *   +0x192 s16 struct tail padding; data: 0
     */
    {3, 0x48, 0x194, "PUTMODEL SP", "4h3w6h6w130h9w2h6w4hw6h"},
    /*
     * kind 3 id 0x49 CALL CHARA, 0x1C bytes; handler battle_command_call_chara_start
     * Read by: battle_command_call_chara_start (handler, void* only), battle_command_params_apply_to_actor, battle_command_call_chara_task (task callback; payload ptr at task
     *   payload+0x20 of 0x24; view WaitInfo, no pointers)
     *   +0x00 s16 kind battle_command_params_apply_to_actor
     *   +0x02 s16 slot battle_command_params_apply_to_actor
     *   +0x04 s16 sub battle_command_params_apply_to_actor
     *   +0x06 s16 flags unread (no battle_command_task_abort_check call); data: 0
     *   +0x08 u32 unread; data: zero
     *   +0x0C u32 unread; data: zero
     *   +0x10 u32 unread; data: zero
     *   +0x14 s16 ready_14 battle_command_call_chara_task (frame threshold)
     *   +0x16 s16 value_16 battle_command_call_chara_task (-> battle_character_model_name_format second arg)
     *   +0x18 s16 value_18 battle_command_call_chara_task (-> battle_character_model_name_format first arg)
     *   +0x1A s16 unread; data: 0
     */
    {3, 0x49, 0x1C, "CALL CHARA", "4h3w4h"},
    /*
     * kind 3 id 0x4A UPSMOKE DX, 0x188 bytes; handler battle_command_upsmoke_dx_start
     * Read by: battle_command_upsmoke_dx_start (handler; resource->unk8 -> battle_model_reference_load_by_id), battle_command_params_apply_to_actor, battle_command_particle_burst_task (task callback;
     *   payload ptr at child+0x10 of the 0x14 child at task payload+0x4C; view Fn80058E20Table, no pointers),
     *   battle_rising_rotated_particle_task (per-particle task spawned by battle_command_particle_burst_task via battle_task_node_create_counted; payload ptr at state+0x54 of its
     *   0x58 state at task payload+0x4C; view Config, no pointers), battle_effect_keyframe_value (transform table at +0x42),
     *   battle_command_task_abort_check (+0x06, both callbacks)
     *   +0x000 s16 kind battle_command_params_apply_to_actor
     *   +0x002 s16 slot battle_command_params_apply_to_actor
     *   +0x004 s16 sub battle_command_params_apply_to_actor
     *   +0x006 s16 flags battle_command_task_abort_check
     *   +0x008 u32 model battle_command_upsmoke_dx_start -> battle_model_reference_load_by_id (void*: ptr-in-view battle_command_upsmoke_dx_start); battle_command_particle_burst_task/battle_rising_rotated_particle_task ->
     *       battle_mld_add_reference/battle_mld_file_id_release (u32)
     *   +0x00C u32 unread; data: zero
     *   +0x010 u32 flags battle_command_particle_burst_task (-> battle_effect_attachment_matrix_create/battle_effect_attachment_matrix_free), battle_rising_rotated_particle_task (&15, 0x20000000, battle_effect_flags_to_render_mode)
     *   +0x014 s16 start_14 battle_command_particle_burst_task
     *   +0x016 s16 span_16 battle_command_particle_burst_task
     *   +0x018 s16 offset_18 battle_command_particle_burst_task
     *   +0x01A s16 fade_in battle_rising_rotated_particle_task
     *   +0x01C s16 fade_out battle_rising_rotated_particle_task
     *   +0x01E s16 stride_1E battle_command_particle_burst_task
     *   +0x020 s16 step_20 battle_command_particle_burst_task
     *   +0x022 s16 unread; data: 0
     *   +0x024 f32 acceleration battle_rising_rotated_particle_task
     *   +0x028 f32 jitter_x battle_rising_rotated_particle_task
     *   +0x02C f32 speed_y battle_rising_rotated_particle_task
     *   +0x030 f32 jitter_z battle_rising_rotated_particle_task
     *   +0x034 f32 value_34 battle_command_particle_burst_task
     *   +0x038 f32 value_38 battle_command_particle_burst_task
     *   +0x03C f32 value_3C battle_command_particle_burst_task
     *   +0x040 s16 variant_40 battle_command_particle_burst_task
     *   +0x042 s16[64][2] transform battle_effect_keyframe_value (config+0x42; {s16 value; s16 duration} x 64 = 0x100 bytes, to
     *       +0x141)
     *   +0x142 s16 transform_start battle_rising_rotated_particle_task
     *   +0x144 s16 transform_end battle_rising_rotated_particle_task
     *   +0x146 s16 limit_146 battle_command_particle_burst_task (group count)
     *   +0x148 f32 base_x battle_command_particle_burst_task
     *   +0x14C f32 base_y battle_command_particle_burst_task
     *   +0x150 f32 scale_x battle_command_particle_burst_task
     *   +0x154 f32 scale_y battle_command_particle_burst_task
     *   +0x158 f32 lower battle_command_particle_burst_task
     *   +0x15C f32 upper battle_command_particle_burst_task
     *   +0x160 s16 opacity battle_rising_rotated_particle_task (READ AND WRITTEN: clamped to 255 when 0 or >255)
     *   +0x162 s16 unread; data: 0
     *   +0x164 f32[3] position battle_rising_rotated_particle_task
     *   +0x170 f32 oscillation battle_rising_rotated_particle_task
     *   +0x174 f32 angle_step battle_rising_rotated_particle_task
     *   +0x178 f32[3] rotation battle_rising_rotated_particle_task (-> point_rotate_about_pivot_by_angles)
     *   +0x184 s16 field_184 battle_command_particle_burst_task (id to battle_effect_attachment_matrix_create/battle_effect_attachment_matrix_free)
     *   +0x186 s16 struct tail padding; data: 0
     */
    {3, 0x4A, 0x188, "UPSMOKE DX", "4h3w8h7w132h6w2h8w2h"},
    /*
     * kind 3 id 0x4B GATTAI HAICHI, 0x68 bytes; handler battle_command_gattai_haichi_start
     * Read by: battle_command_gattai_haichi_start (handler, void*), battle_command_params_apply_to_actor, battle_command_park_members_task (task callback; payload ptr at task
     *   payload+0x4C of 0x50; view Fn800583D4Resource, no pointers), battle_command_task_abort_check
     *   +0x00 s16 kind battle_command_params_apply_to_actor
     *   +0x02 s16 slot battle_command_params_apply_to_actor
     *   +0x04 s16 sub battle_command_params_apply_to_actor
     *   +0x06 s16 flags battle_command_task_abort_check
     *   +0x08..+0x50 u32 x19 unread; data: all zero
     *   +0x54 s16 action_54 battle_command_park_members_task (-> battle_character_start_action_motion/battle_match_dispatch_list_nodes)
     *   +0x56 s16 unread; data: 0
     *   +0x58 u32 unread; data: zero
     *   +0x5C s16 slot_5C battle_command_park_members_task
     *   +0x5E s16 unread; data: 0
     *   +0x60 u32 unread; data: zero
     *   +0x64 s16 threshold_64 battle_command_park_members_task (start frame)
     *   +0x66 s16 threshold_66 battle_command_park_members_task (end frame)
     */
    {3, 0x4B, 0x68, "GATTAI HAICHI", "4h19w2hw2hw2h"},
    /*
     * kind 3 id 0x4C PARTS SWITCH, 0x1C bytes; handler battle_command_parts_switch_start
     * Read by: battle_command_parts_switch_start (handler, void*), battle_command_params_apply_to_actor, battle_command_freeze_node_channels_task (task callback; payload ptr at task
     *   payload+0x10 of 0x14; view Fn8006065CResource, no pointers), battle_command_task_abort_check
     *   +0x00 s16 kind battle_command_params_apply_to_actor
     *   +0x02 s16 slot battle_command_params_apply_to_actor
     *   +0x04 s16 sub battle_command_params_apply_to_actor
     *   +0x06 s16 flags battle_command_task_abort_check
     *   +0x08 u32 unread; data: zero
     *   +0x0C u32 unread; data: zero
     *   +0x10 u32 unread; data: zero
     *   +0x14 s16 threshold_14 battle_command_freeze_node_channels_task
     *   +0x16 s16 threshold_16 battle_command_freeze_node_channels_task
     *   +0x18 s16 index_18 battle_command_freeze_node_channels_task (index into owner table_154, 0x34-byte records)
     *   +0x1A s16 unread; data: 0
     */
    {3, 0x4C, 0x1C, "PARTS SWITCH", "4h3w4h"},
    /*
     * kind 3 id 0x4D CREW WAZA, 0x38 bytes; handler battle_command_crew_waza_start
     * Read by: battle_command_crew_waza_start (handler, void*), battle_command_params_apply_to_actor, battle_command_crew_waza_task (task callback; payload ptr at task
     *   payload+0x34 of 0x38; view LimitRecord, no pointers). battle_command_crew_waza_task does not call battle_command_task_abort_check.
     *   +0x00 s16 kind battle_command_params_apply_to_actor
     *   +0x02 s16 slot battle_command_params_apply_to_actor
     *   +0x04 s16 sub battle_command_params_apply_to_actor
     *   +0x06 s16 flags unread; data: 0x8000
     *   +0x08 u32 unread; data: zero
     *   +0x0C u32 unread; data: zero
     *   +0x10 u32 unread; data: zero
     *   +0x14 s16 limit_14 battle_command_crew_waza_task (frame threshold)
     *   +0x16 u8[26] unread; data (1 instance): 0C 0D FF 03 04 05 06 07 08 09 FF FF FF FF FF FF FF FF 12 13 14
     *       15 FF FF 00 00 - an s8 id list (-1 = empty); left as bytes. (battle_crew_active_selectors_ordered builds the live list from
     *       ship_stats_active_selectors, not from here.)
     *   +0x30 u32 unread; data: zero
     *   +0x34 u32 unread; data: zero
     */
    {3, 0x4D, 0x38, "CREW WAZA", "4h3wh26b2w"},
    /*
     * kind 3 id 0x4E MOTION LOAD, 0x14 bytes; handler - (no +0x28 handler; +0x24 battle_command_motion_load_hook is empty)
     * Read by: none besides the dispatch scan (battle_match_dispatch_entries / battle_match_dispatch_pair read entry, not payload) and
     *   battle_match_build_tree/battle_match_find_next_run (+0x00, +0x04).
     *   +0x00 s16 kind battle_match_build_tree (points[0])
     *   +0x02 s16 unread; data: 0
     *   +0x04 s16 sub battle_match_build_tree (points[2])
     *   +0x06 s16 flags unread; data: 0xA000/0x2000 patterns
     *   +0x08 u32 id unread; data: 0x00663BF1.. (motion/model id)
     *   +0x0C u32 unread; data: zero
     *   +0x10 u32 unread; data: zero
     */
    {3, 0x4E, 0x14, "MOTION LOAD", "4h3w"},
    /*
     * kind 3 id 0x4F MAGIC HAICHI2, 0x28 bytes; handler battle_command_magic_haichi2_start
     * Read by: battle_command_magic_haichi2_start (handler, void*), battle_command_params_apply_to_actor, battle_command_gather_ring_task (task callback; payload ptr at task
     *   payload+0xA4 of 0xA8; view Fn800601C0Resource, no pointers), battle_command_task_abort_check
     *   +0x00 s16 kind battle_command_params_apply_to_actor
     *   +0x02 s16 slot battle_command_params_apply_to_actor
     *   +0x04 s16 sub battle_command_params_apply_to_actor
     *   +0x06 s16 flags battle_command_task_abort_check
     *   +0x08 u32 unread; data: zero
     *   +0x0C u32 unread; data: zero
     *   +0x10 u32 unread; data: zero
     *   +0x14 u32 flags_14 battle_command_gather_ring_task (0x40000000, 0x20000000, 0x08000000)
     *   +0x18 s16 threshold_18 battle_command_gather_ring_task
     *   +0x1A s16 threshold_1A battle_command_gather_ring_task
     *   +0x1C f32 value_1C battle_command_gather_ring_task (radius)
     *   +0x20 f32 value_20 battle_command_gather_ring_task (angle offset)
     *   +0x24 u32 unread; data: 1 value 0x03000000
     */
    {3, 0x4F, 0x28, "MAGIC HAICHI2", "4h4w2h3w"},
    /*
     * kind 3 id 0x50 SET PAUSE EX, 0x50 bytes; handler battle_command_set_pause_ex_start
     * Read by: battle_command_set_pause_ex_start (handler, void*), battle_command_params_apply_to_actor, battle_command_set_pause_ex_task (task callback; payload ptr at task
     *   payload+0x10 of 0x14; view Fn80054B74Config, no pointers), battle_command_task_abort_check
     *   +0x00 s16 kind battle_command_params_apply_to_actor
     *   +0x02 s16 slot battle_command_params_apply_to_actor
     *   +0x04 s16 sub battle_command_params_apply_to_actor
     *   +0x06 s16 flags battle_command_task_abort_check
     *   +0x08 u32 unread; data: zero
     *   +0x0C u32 unread; data: zero
     *   +0x10 u32 unread; data: zero
     *   +0x14 s16[10] action_14 battle_command_set_pause_ex_task
     *   +0x28 s16[10] slot_28 battle_command_set_pause_ex_task
     *   +0x3C s16[10] frame_3C battle_command_set_pause_ex_task
     */
    {3, 0x50, 0x50, "SET PAUSE EX", "4h3w30h"},
    /*
     * kind 3 id 0x51 STAGE LIGHT2, 0x9C bytes; handler battle_command_stage_light2_start
     * Read by: battle_command_stage_light2_start (handler, void*), battle_command_params_apply_to_actor, battle_command_stage_light2_task (task callback; payload ptr at task
     *   payload+0xF0 of 0xF4; view Config (anonymous), no pointers), battle_command_task_abort_check
     *   +0x00 s16 kind battle_command_params_apply_to_actor
     *   +0x02 s16 slot battle_command_params_apply_to_actor
     *   +0x04 s16 sub battle_command_params_apply_to_actor
     *   +0x06 s16 flags battle_command_task_abort_check
     *   +0x08 u32 unread; data: zero
     *   +0x0C u32 unread; data: zero
     *   +0x10 u32 unread; data: zero
     *   +0x14 s16 start_14 battle_command_stage_light2_task
     *   +0x16 s16[3] ends_16 battle_command_stage_light2_task
     *   +0x1C s16 first_duration_1C battle_command_stage_light2_task
     *   +0x1E s16[3] durations_1E battle_command_stage_light2_task
     *   +0x24 s16 resource_24 battle_command_stage_light2_task
     *   +0x26 s16 unread; data: 0
     *   +0x28 f32[3][3] first_28 battle_command_stage_light2_task (-> vec3_interpolation_deltas)
     *   +0x4C f32[3][3] second_4C battle_command_stage_light2_task
     *   +0x70 s16[3] jitter_start_70 battle_command_stage_light2_task
     *   +0x76 s16[3] jitter_end_76 battle_command_stage_light2_task
     *   +0x7C f32[3] jitter_scale_7C battle_command_stage_light2_task
     *   +0x88 s16[3] jitter_step_88 battle_command_stage_light2_task
     *   +0x8E s16[3] jitter_base_8E battle_command_stage_light2_task
     *   +0x94 s16[3] period_94 battle_command_stage_light2_task
     *   +0x9A s16 count_9A battle_command_stage_light2_task
     */
    {3, 0x51, 0x9C, "STAGE LIGHT2", "4h3w10h18w6h3w10h"},
    /*
     * kind 3 id 0x52 DUPLIMOTION, 0x1C bytes; handler battle_command_duplimotion_start
     * Read by: battle_command_duplimotion_start (handler; owner->unk8 -> battle_model_reference_load_by_id), battle_command_params_apply_to_actor, battle_command_copy_pose_and_texture_task (task callback;
     *   payload ptr at child+0x14 of the 0x18 child at task payload+0x4C; view `struct Fn8005F640Control { s16
     *   limit_00; u8 pad_02[4]; s16 flags_06; void *left_08; u8 pad_0C[8]; s16 limit_14; }`)
     *   +0x00 s16 kind battle_command_params_apply_to_actor (Control view calls it limit_00, never read there)
     *   +0x02 s16 slot battle_command_params_apply_to_actor
     *   +0x04 s16 sub battle_command_params_apply_to_actor
     *   +0x06 s16 flags_06 battle_command_copy_pose_and_texture_task (& 0x2000, its own inline abort logic; no battle_command_task_abort_check)
     *   +0x08 u32 model id battle_command_duplimotion_start -> battle_model_reference_load_by_id (void*: ptr-in-view battle_command_duplimotion_start); battle_command_copy_pose_and_texture_task declares
     *       `void *left_08` here (unread) => ptr-in-view battle_command_copy_pose_and_texture_task AND IT SHIFTS limit_14 to host +0x18 on a
     *       64-bit build (wrong field read).
     *   +0x0C u32 unread; data: zero
     *   +0x10 u32 unread; data: zero
     *   +0x14 s16 limit_14 battle_command_copy_pose_and_texture_task (start frame)
     *   +0x16 s16 unread; data: 0xDC (likely end frame)
     *   +0x18 u32 unread; data: zero
     */
    {3, 0x52, 0x1C, "DUPLIMOTION", "4h3w2hw"},
    /*
     * kind 3 id 0x53 PUTMODEL-, 0x90 bytes; handler battle_command_putmodel_minus_start
     * Read by: battle_command_putmodel_minus_start (handler; owner->unk8 -> battle_model_reference_load_by_id), battle_command_params_apply_to_actor, battle_attached_effect_tweaked_task (task callback;
     *   payload ptr at child+0x68 of the 0x70 child at task payload+0x4C; view Fn80059D6CConfig (PUTMODEL layout
     *   minus the transform table), no pointer members), battle_command_task_abort_check. 5340 instances - the most common type.
     *   +0x00 s16 kind battle_command_params_apply_to_actor
     *   +0x02 s16 slot battle_command_params_apply_to_actor
     *   +0x04 s16 sub battle_command_params_apply_to_actor
     *   +0x06 s16 field_006 battle_command_task_abort_check (read); battle_attached_effect_tweaked_task WRITES |= 0x2000
     *   +0x08 u32 model id battle_command_putmodel_minus_start -> battle_model_reference_load_by_id (void*: ptr-in-view battle_command_putmodel_minus_start); battle_attached_effect_tweaked_task reads it 3x
     *       as `*(void **)((u8 *)config + 8)` (-> battle_mld_add_reference, battle_mld_file_id_release, payload->resource_50) => ptr-in-view
     *       battle_attached_effect_tweaked_task (8-byte read)
     *   +0x0C u32 unread; data: zero
     *   +0x10 u32 flags_010 battle_attached_effect_tweaked_task
     *   +0x14 s16 start_014 battle_attached_effect_tweaked_task
     *   +0x16 s16 end_016 battle_attached_effect_tweaked_task
     *   +0x18 s16 active_018 battle_attached_effect_tweaked_task
     *   +0x1A s16 fade_in_01A battle_attached_effect_tweaked_task
     *   +0x1C s16 fade_out_01C battle_attached_effect_tweaked_task
     *   +0x1E s16 parameter_01E battle_attached_effect_tweaked_task
     *   +0x20 f32[3] base_020 battle_attached_effect_tweaked_task
     *   +0x2C f32[3] initial_02C battle_attached_effect_tweaked_task
     *   +0x38 f32[3] velocity_038 battle_attached_effect_tweaked_task
     *   +0x44 f32[3] word_delta_044 battle_attached_effect_tweaked_task
     *   +0x50 f32[3] vector_delta battle_attached_effect_tweaked_task
     *   +0x5C s16 vector_start battle_attached_effect_tweaked_task
     *   +0x5E s16 vector_count battle_attached_effect_tweaked_task
     *   +0x60 f32[3] initial_vector battle_attached_effect_tweaked_task
     *   +0x6C f32[3] second_delta battle_attached_effect_tweaked_task
     *   +0x78 s16 second_start battle_attached_effect_tweaked_task
     *   +0x7A s16 second_count battle_attached_effect_tweaked_task
     *   +0x7C s16[2] pair_07C battle_attached_effect_tweaked_task
     *   +0x80 f32 phase_step_080 battle_attached_effect_tweaked_task
     *   +0x84 s16 word_start battle_attached_effect_tweaked_task
     *   +0x86 s16 word_end battle_attached_effect_tweaked_task
     *   +0x88 s16 render_value battle_attached_effect_tweaked_task
     *   +0x8A s16 active_end battle_attached_effect_tweaked_task
     *   +0x8C s16 active_reset battle_attached_effect_tweaked_task (READ AND WRITTEN: = end_016 when active_end >= active_reset)
     *   +0x8E s16 struct tail padding; data: 0
     */
    {3, 0x53, 0x90, "PUTMODEL-", "4h3w6h15w2h6w4hw6h"},
    /*
     * kind 3 id 0x54 HIGH SHD, 0xA8 bytes; handler battle_command_high_shd_start
     * Read by: battle_command_high_shd_start (handler, void*), battle_command_params_apply_to_actor, battle_command_set_pose_task (task callback; payload ptr at task
     *   payload+0x38 of 0x3C; view Config, no pointers), ninja_records_apply_selection_bitset / bit_array_set_clear_test (u32 bitset at +0x6C),
     *   battle_command_task_abort_check
     *   +0x00 s16 kind battle_command_params_apply_to_actor
     *   +0x02 s16 slot battle_command_params_apply_to_actor
     *   +0x04 s16 sub battle_command_params_apply_to_actor
     *   +0x06 s16 flags battle_command_task_abort_check
     *   +0x08 u32 unread; data: zero
     *   +0x0C u32 unread; data: zero
     *   +0x10 u32 unread; data: zero
     *   +0x14 s16 unread; data: 0
     *   +0x16 s16 unread; data: 0
     *   +0x18 s16 start battle_command_set_pose_task
     *   +0x1A s16 end battle_command_set_pose_task
     *   +0x1C f32[3] base battle_command_set_pose_task (-> battle_vector_copy)
     *   +0x28 s16[2] ids battle_command_set_pose_task (-> battle_effect_attachment_matrix_create/battle_effect_attachment_matrix_free)
     *   +0x2C f32[3][2] points battle_command_set_pose_task (-> battle_point_transform_optional/battle_vector_copy)
     *   +0x44 s16 mode battle_command_set_pose_task
     *   +0x46 s16 unread; data: 0
     *   +0x48 f32 scale battle_command_set_pose_task
     *   +0x4C f32[3] offset battle_command_set_pose_task (-> battle_vector_add)
     *   +0x58 u32 x5 unread; data: zero
     *   +0x6C u32[15] selection ninja_records_apply_selection_bitset -> bit_array_set_clear_test(bit, u32 *bits, 2): bitset of 0x1E0 bits = 15 words,
     *       exactly to +0xA7
     */
    {3, 0x54, 0xA8, "HIGH SHD", "4h3w4h3w2h6w2h24w"},
    /*
     * kind 3 id 0x55 PUL PACK, 0x3C bytes; handler battle_command_pul_pack_start
     * Read by: battle_command_pul_pack_start (handler, void*), battle_command_params_apply_to_actor, battle_command_pul_pack_task (task callback; payload ptr at task
     *   payload+0x38 of 0x3C; view Config, no pointers), battle_command_task_abort_check
     *   +0x00 s16 kind battle_command_params_apply_to_actor
     *   +0x02 s16 slot battle_command_params_apply_to_actor
     *   +0x04 s16 sub battle_command_params_apply_to_actor
     *   +0x06 s16 flags battle_command_task_abort_check
     *   +0x08 u32 unread; data: zero
     *   +0x0C u32 unread; data: zero
     *   +0x10 u32 flags battle_command_pul_pack_task (0x8000, 0x2000)
     *   +0x14 s16 unread; data: 0
     *   +0x16 s16 unread; data: 0
     *   +0x18 s16 minimum battle_command_pul_pack_task
     *   +0x1A s16 period battle_command_pul_pack_task
     *   +0x1C s16 start battle_command_pul_pack_task
     *   +0x1E s16 end battle_command_pul_pack_task
     *   +0x20 s16 delay battle_command_pul_pack_task
     *   +0x22 s16 mode battle_command_pul_pack_task
     *   +0x24 s16 maximum battle_command_pul_pack_task
     *   +0x26 s16 unread; data: 0
     *   +0x28 f32 a battle_command_pul_pack_task (-> oscillation_step curve)
     *   +0x2C f32 b battle_command_pul_pack_task
     *   +0x30 f32 c battle_command_pul_pack_task
     *   +0x34 f32 d battle_command_pul_pack_task
     *   +0x38 f32 e battle_command_pul_pack_task
     */
    {3, 0x55, 0x3C, "PUL PACK", "4h3w10h5w"},
    /*
     * kind 3 id 0x56 SCREEN EFF, 0x44 bytes; handler battle_command_screen_eff_start
     * Read by: battle_command_screen_eff_start (handler, void*), battle_command_params_apply_to_actor, battle_command_screen_eff_task (task callback; payload ptr at task
     *   payload+0x3C of 0x40; view Fn8005DB1CResource, no pointers), battle_command_task_abort_check
     *   +0x00 s16 kind battle_command_params_apply_to_actor
     *   +0x02 s16 slot battle_command_params_apply_to_actor
     *   +0x04 s16 sub battle_command_params_apply_to_actor
     *   +0x06 s16 flags battle_command_task_abort_check
     *   +0x08 u32 unread; data: zero
     *   +0x0C u32 unread; data: zero
     *   +0x10 u32 flags_10 battle_command_screen_eff_task (0x8000)
     *   +0x14 s16 threshold_14 battle_command_screen_eff_task
     *   +0x16 s16 threshold_16 battle_command_screen_eff_task
     *   +0x18 u32 unread; data: zero
     *   +0x1C s16 start_1C battle_command_screen_eff_task
     *   +0x1E s16 end_1E battle_command_screen_eff_task
     *   +0x20 s16 initial_20 battle_command_screen_eff_task
     *   +0x22 s16 initial_22 battle_command_screen_eff_task
     *   +0x24 s16 initial_24 battle_command_screen_eff_task
     *   +0x26 s16 unread; data: 0
     *   +0x28 f32 value_28 battle_command_screen_eff_task
     *   +0x2C f32 scale_2C battle_command_screen_eff_task
     *   +0x30 s16 angle_x_30 battle_command_screen_eff_task
     *   +0x32 s16 angle_y_32 battle_command_screen_eff_task
     *   +0x34 s16 duration_x_34 battle_command_screen_eff_task
     *   +0x36 s16 duration_y_36 battle_command_screen_eff_task
     *   +0x38 f32 value_38 battle_command_screen_eff_task
     *   +0x3C f32 delta_3C battle_command_screen_eff_task
     *   +0x40 f32 value_40 battle_command_screen_eff_task (data: one instance holds 0x00000004 - still a word)
     */
    {3, 0x56, 0x44, "SCREEN EFF", "4h3whhw6h2w4h3w"},
    /*
     * kind 3 id 0x57 EXT CHARA, 0x2C bytes; handler battle_command_ext_chara_start
     * Read by: battle_command_ext_chara_start (handler, void*), battle_command_params_apply_to_actor, battle_command_ext_chara_task (task callback; payload ptr at task
     *   payload+0x20 of 0x24; view Fn8005D614Config, no pointers), battle_command_task_abort_check
     *   +0x00 s16 kind battle_command_params_apply_to_actor
     *   +0x02 s16 slot battle_command_params_apply_to_actor
     *   +0x04 s16 sub battle_command_params_apply_to_actor
     *   +0x06 s16 flags battle_command_task_abort_check
     *   +0x08 u32 unread; data: zero
     *   +0x0C u32 unread; data: zero
     *   +0x10 u32 value_10 battle_command_ext_chara_task (copied to its render block, read by battle_ext_chara_deferred_draw as u32 flags_08)
     *   +0x14 s16 threshold_14 battle_command_ext_chara_task
     *   +0x16 s16 threshold_16 battle_command_ext_chara_task
     *   +0x18 f32 value_18 battle_command_ext_chara_task
     *   +0x1C f32 value_1C battle_command_ext_chara_task
     *   +0x20 s16 value_20 battle_command_ext_chara_task
     *   +0x22 s16 value_22 battle_command_ext_chara_task
     *   +0x24 s16 value_24 battle_command_ext_chara_task
     *   +0x26 s16 value_26 battle_command_ext_chara_task
     *   +0x28 s16 value_28 battle_command_ext_chara_task
     *   +0x2A s16 threshold_2A battle_command_ext_chara_task
     */
    {3, 0x57, 0x2C, "EXT CHARA", "4h3whh2w6h"},
    /*
     * kind 3 id 0x58 SYS CAMERA2, 0x7C bytes; handler battle_command_sys_camera2_start
     * Read by: battle_command_sys_camera2_start (handler, void*), battle_command_params_apply_to_actor, battle_command_sys_camera2_task (task callback; payload ptr at task
     *   payload+0xB4 of 0xB8; view Fn8005CDF0Source, no pointers), battle_camera_mode0_place_from_params and battle_camera_mode1_orbit_from_params (called with the
     *   task payload, read the same pointer at +0xB4; views Fn8005D47CState / Fn8005D108Settings, no pointers),
     *   battle_command_task_abort_check
     *   +0x00 s16 kind battle_command_params_apply_to_actor
     *   +0x02 s16 slot battle_command_params_apply_to_actor
     *   +0x04 s16 sub battle_command_params_apply_to_actor
     *   +0x06 s16 flags battle_command_task_abort_check
     *   +0x08 u32 unread; data: zero
     *   +0x0C u32 unread; data: zero
     *   +0x10 u32 flags_10 battle_command_sys_camera2_task, battle_camera_mode0_place_from_params, battle_camera_mode1_orbit_from_params
     *   +0x14 s16 start_14 battle_command_sys_camera2_task, battle_camera_mode0_place_from_params, battle_camera_mode1_orbit_from_params
     *   +0x16 s16 end_16 battle_command_sys_camera2_task
     *   +0x18 s16 duration_18 battle_camera_mode1_orbit_from_params
     *   +0x1A s16 unread; data: 0
     *   +0x1C f32[3] vector_1C battle_camera_mode0_place_from_params, battle_camera_mode1_orbit_from_params (origin)
     *   +0x28 f32[3] vector_28 battle_camera_mode0_place_from_params, battle_camera_mode1_orbit_from_params (offset)
     *   +0x34 f32[3] vector_34 battle_camera_mode0_place_from_params, battle_camera_mode1_orbit_from_params (target)
     *   +0x40 f32[3] vector_40 battle_camera_mode0_place_from_params, battle_camera_mode1_orbit_from_params (shift)
     *   +0x4C f32[3] vector_4C battle_camera_mode0_place_from_params; battle_camera_mode1_orbit_from_params reads +0x4C as f32 angle_4C
     *   +0x58 f32[3] vector_58 battle_camera_mode0_place_from_params
     *   +0x64 s16 value_64 battle_command_sys_camera2_task (id to battle_effect_attachment_matrix_create/battle_effect_attachment_matrix_free)
     *   +0x66 s16 unread; data: 0
     *   +0x68 f32[3] vector_68 battle_camera_mode0_place_from_params (-> battle_point_transform_optional); battle_camera_mode1_orbit_from_params path_68 u8[0xC] -> battle_point_transform_optional (same
     *       Vec3)
     *   +0x74 f32 angle_step_74 battle_camera_mode1_orbit_from_params
     *   +0x78 s16 value_78 battle_command_sys_camera2_task (0 -> battle_camera_mode0_place_from_params, 1 -> battle_camera_mode1_orbit_from_params)
     *   +0x7A s16 unread; data: 0
     */
    {3, 0x58, 0x7C, "SYS CAMERA2", "4h3w4h18w2h4w2h"},
    /*
     * kind 3 id 0x59 ALL FADE OUT, 0x18 bytes; handler battle_command_all_fade_out_start
     * Read by: battle_command_all_fade_out_start (handler, void*), battle_command_params_apply_to_actor, battle_command_all_fade_out_task (task callback; payload ptr at task
     *   payload+0x08 of 0xC; view Fn8005CCB0Resource, no pointers). battle_command_all_fade_out_task does not call battle_command_task_abort_check.
     *   +0x00 s16 kind battle_command_params_apply_to_actor
     *   +0x02 s16 slot battle_command_params_apply_to_actor
     *   +0x04 s16 sub battle_command_params_apply_to_actor
     *   +0x06 s16 flags unread; data: 0x8000
     *   +0x08 u32 unread; data: zero
     *   +0x0C u32 unread; data: zero
     *   +0x10 u32 unread; data: zero
     *   +0x14 s16 threshold_14 battle_command_all_fade_out_task
     *   +0x16 s16 threshold_16 battle_command_all_fade_out_task
     */
    {3, 0x59, 0x18, "ALL FADE OUT", "4h3w2h"},
    /*
     * kind 3 id 0x5A REVIVE STOP, 0x18 bytes; handler battle_command_revive_stop_start
     * Read by: battle_command_revive_stop_start (handler, void*), battle_command_params_apply_to_actor, battle_command_revive_stop_task (task callback; payload ptr at task
     *   payload+0x08 of 0xC; view Fn8005CBA4Resource, no pointers), battle_command_task_abort_check
     *   +0x00 s16 kind battle_command_params_apply_to_actor
     *   +0x02 s16 slot battle_command_params_apply_to_actor
     *   +0x04 s16 sub battle_command_params_apply_to_actor
     *   +0x06 s16 flags battle_command_task_abort_check
     *   +0x08 u32 unread; data: zero
     *   +0x0C u32 unread; data: zero
     *   +0x10 u32 unread; data: zero
     *   +0x14 s16 threshold_14 battle_command_revive_stop_task
     *   +0x16 s16 threshold_16 battle_command_revive_stop_task
     */
    {3, 0x5A, 0x18, "REVIVE STOP", "4h3w2h"},
    /*
     * kind 5 id 0x00 (SAMPLE), 0x24 bytes; handler battle_command_sample_start
     * Read by: battle_command_sample_start (handler: only battle_command_params_apply_to_actor on the header, then stores the PAYLOAD
     *   +0x00 s16 kind header
     *   +0x02 s16 slot header
     *   +0x04 s16 sub header
     *   +0x06 s16 flags battle_command_task_abort_check (via battle_command_system_camera_task)
     *   +0x08 u32 model id unread
     *   +0x0C u32 ? unread
     *   +0x10 u32 flags battle_command_system_camera_task (u32), battle_camera_action_setup (s32), battle_camera_action_look_at, battle_camera_action_orbit_resume, battle_camera_action_frame_pair_side,
     *       battle_camera_action_swing_around_point, battle_camera_action_swing_to_actor_point (u32), battle_camera_action_glide_to_target (u32)
     *   +0x14 f32 value battle_camera_action_look_at, battle_camera_action_orbit_resume, battle_camera_action_swing_around_point
     *   +0x18 s16 start battle_command_system_camera_task, battle_camera_action_look_at, battle_camera_action_orbit_resume, battle_camera_action_track_to_partner, battle_camera_action_glide_to_target, battle_camera_action_orbit_then_cut,
     *       battle_camera_action_frame_pair_side, battle_camera_action_swing_around_point, battle_camera_action_swing_to_actor_point
     *   +0x1A s16 ? unread (battle_camera_action_swing_around_point declares `s16 end_1C` here but never reads it)
     *   +0x1C s16 end battle_command_system_camera_task (end), battle_camera_action_orbit_then_cut (field_1C, declared), battle_camera_action_look_at (end_1C declared)
     *   +0x1E s16 wait battle_camera_action_glide_to_target (wait), battle_camera_action_track_to_partner (end_1E), battle_camera_action_orbit_then_cut (field_1E)
     *   +0x20 s16 duration battle_camera_action_glide_to_target (duration), battle_camera_action_track_to_partner (count_20), battle_camera_action_orbit_then_cut (field_20), battle_camera_action_swing_to_actor_point
     *       (WRITES s16 15 here)
     *   +0x22 s16 mode battle_command_system_camera_task (reads AND writes: mode 0 -> 14, restored at teardown), battle_camera_action_setup
     *       (mode_22), battle_camera_action_look_at/battle_camera_action_orbit_resume (kind_22)
     */
    {5, 0x00, 0x24, "(SAMPLE)", "4h4w6h"},
    /*
     * kind 5 id 0x01 SET POS(FP), 0x3C bytes; handler battle_command_set_pos_fp_start
     * Read by: battle_command_set_pos_fp_start (handler, field copies into 0x98 task payload of battle_command_set_pos_task);
     *   +0x00 s16 kind header; copied -> task +0x80
     *   +0x02..+0x0F header
     *   +0x10 f32 battle_command_set_pos_fp_start -> task +0x08 data: f32 (409FFFB0)
     *   +0x14 f32 battle_command_set_pos_fp_start -> task +0x0C data: f32 (411FFFED)
     *   +0x18 f32 battle_command_set_pos_fp_start -> task +0x10 data: zero
     *   +0x1C f32 battle_command_set_pos_fp_start -> task +0x20 data: zero
     *   +0x20 u32 ? unread (pad_20[4]); data: zero
     *   +0x24 f32 battle_command_set_pos_fp_start -> task +0x24 data: zero
     *   +0x28 f32 battle_command_set_pos_fp_start -> task +0x28 data: f32 (C2B3FF65)
     *   +0x2C f32 battle_command_set_pos_fp_start -> task +0x2C data: zero
     *   +0x30 f32 battle_command_set_pos_fp_start -> task +0x3C data: zero
     *   +0x34 f32 battle_command_set_pos_fp_start -> task +0x40 data: f32 (42B3FF65)
     *   +0x38 f32 battle_command_set_pos_fp_start -> task +0x44 data: zero
     */
    {5, 0x01, 0x3C, "SET POS(FP)", "4h13w"},
    /*
     * kind 5 id 0x02 BOUND(FP), 0x18 bytes; handler battle_command_bound_fp_start
     * Read by: battle_command_bound_fp_start (copies into 0x98 task payload of battle_command_bound_task)
     *   +0x00 s16 kind header; -> task +0x80
     *   +0x10 f32 -> task +0x64 data: f32 (407FFED4)
     *   +0x14 f32 -> task +0x68 data: f32 (3FFFFF9F)
     */
    {5, 0x02, 0x18, "BOUND(FP)", "4h4w"},
    /*
     * kind 5 id 0x03 SET ANG1(FP), 0x3C bytes; handler battle_command_set_ang1_fp_start
     * Read by: battle_command_set_ang1_fp_start (copies into 0x98 task payload of battle_command_set_ang1_task)
     *   +0x00 s16 kind header; -> task +0x80
     *   +0x10..+0x2F unread (pad_02[0x2E] covers them); no data (no instances); siblings 0x01/0x04-0x06 use f32
     *       here
     *   +0x30 f32 -> task +0x3C
     *   +0x34 f32 -> task +0x40
     *   +0x38 f32 -> task +0x44
     */
    {5, 0x03, 0x3C, "SET ANG1(FP)", "4h13w"},
    /*
     * kind 5 id 0x04 SET ANG2(FP), 0x3C bytes; handler battle_command_set_ang2_fp_start
     * Read by: battle_command_set_ang2_fp_start (copies into 0x98 task payload of battle_command_set_ang2_task)
     *   +0x00 s16 kind header; -> task +0x80
     *   +0x10..+0x2F unread; data: zero
     *   +0x30 f32 -> task +0x3C data: zero
     *   +0x34 f32 -> task +0x40 data: zero
     *   +0x38 f32 -> task +0x44 data: f32 (C000002A)
     */
    {5, 0x04, 0x3C, "SET ANG2(FP)", "4h13w"},
    /*
     * kind 5 id 0x05 INIT POS(FP), 0x3C bytes; handler battle_command_init_pos_fp_start
     * Read by: battle_command_init_pos_fp_start (copies into 0x98 task payload of battle_command_init_pos_task)
     *   +0x00 s16 kind header; -> task +0x80
     *   +0x10 f32 -> task +0x14 data: f32 (408CCCC1)
     *   +0x14 f32 -> task +0x18 data: f32 (4187FFC2)
     *   +0x18 f32 -> task +0x1C data: zero
     *   +0x1C..+0x3B unread; data: zero
     */
    {5, 0x05, 0x3C, "INIT POS(FP)", "4h13w"},
    /*
     * kind 5 id 0x06 PUB ANG(FP), 0x3C bytes; handler battle_command_pub_ang_fp_start
     * Read by: battle_command_pub_ang_fp_start (copies into 0x98 task payload of battle_command_pub_ang_task)
     *   +0x00 s16 kind header; -> task +0x80
     *   +0x10..+0x23 unread; data: zero
     *   +0x24 f32 -> task +0x24 data: zero
     *   +0x28 f32 -> task +0x28 data: f32 (C01FFF4A, C11FFFED)
     *   +0x2C f32 -> task +0x2C data: zero
     *   +0x30..+0x3B unread; data: zero
     */
    {5, 0x06, 0x3C, "PUB ANG(FP)", "4h13w"},
    /*
     * kind 5 id 0x07 FP ATTACK(FP), 0x24 bytes; handler battle_command_fp_attack_fp_start
     * Read by: battle_command_fp_attack_fp_start (copies into 0xA4 task payload of battle_cut_carry_actor_task)
     *   +0x00..+0x0F header (value_00 declared but not copied by this handler; only battle_command_params_apply_to_actor reads the
     *       header)
     *   +0x10 f32 -> task +0x74 (f32) data CONFLICT-ish: n=6 ex 000F000A, 00190000, 3FBFFFF9, 3FBFFFFB -> some
     *       instances look like two halfwords, but the only reader is f32; swap as one word (what retail reads).
     *   +0x14 s16 -> task +0x80 data: 000A (hi half of 000A000F etc.)
     *   +0x16 s16 -> task +0x82 data: 000F/0010/0023
     *   +0x18 s16 -> task +0x84 data: 0000..0003
     *   +0x1A s16 ? unread (pad_1A[2]); data: zero
     *   +0x1C f32 -> task +0x78 data: f32 (407FFFEB ...)
     *   +0x20 s16 -> task +0x9E data: 0005/000C/000E/0016
     *   +0x22 s16 ? unread; data: zero
     */
    {5, 0x07, 0x24, "FP ATTACK(FP)", "4h3w4hw2h"},
    /*
     * kind 5 id 0x08 FP DROP(FP), 0x18 bytes; handler battle_command_fp_drop_fp_start
     * Read by: battle_command_fp_drop_fp_start (copies into 0x18 task payload of battle_cut_sweep_camera_task)
     *   +0x00 s16 kind header; -> task +0x12
     *   +0x10 s16 -> task +0x0C data: 005B
     *   +0x12 s16 -> task +0x0E data: 000F
     *   +0x14 s16 -> task +0x10 data: 0014
     *   +0x16 s16 ? unread; data: zero
     */
    {5, 0x08, 0x18, "FP DROP(FP)", "4h2w4h"},
    /*
     * kind 5 id 0x09 FP FLOAT(FP), 0x14 bytes; handler battle_command_fp_float_fp_start
     * Read by: battle_command_fp_float_fp_start (copies into 0x0C task payload of battle_command_fp_float_task; header kind not
     *   +0x10 s16 -> task +0x08 data: 0066
     *   +0x12 s16 ? unread; data: zero
     */
    {5, 0x09, 0x14, "FP FLOAT(FP)", "4h2w2h"},
    /*
     * kind 5 id 0x0A FP WAIT(FP), 0x10 bytes; handler battle_command_fp_wait_fp_start
     * Read by: battle_command_fp_wait_fp_start (copies into 8-byte task payload of battle_command_fp_wait_task)
     *   +0x00 s16 kind header; -> task +0x04
     */
    {5, 0x0A, 0x10, "FP WAIT(FP)", "4h2w"},
    /*
     * kind 5 id 0x0B FP DAMAGE(FP), 0x14 bytes; handler battle_command_fp_damage_fp_start
     * Read by: battle_command_fp_damage_fp_start (copies into 0x14 task payload of battle_command_fp_damage_task)
     *   +0x00 s16 kind header; -> task +0x0C
     *   +0x10 s16 -> task +0x0E data: 0019
     *   +0x12 s16 -> task +0x10 data: 0068
     */
    {5, 0x0B, 0x14, "FP DAMAGE(FP)", "4h2w2h"},
    /*
     * kind 5 id 0x0C MOT PLAY(FP), 0x18 bytes; handler battle_command_mot_play_fp_start
     * Read by: battle_command_mot_play_fp_start (copies into 0x14 task payload of battle_cut_publish_mode_task)
     *   +0x00 s16 kind header; -> task +0x04
     *   +0x10 s16 -> task +0x06 data: 0002
     *   +0x12 s16 -> task +0x08 data: 0000
     *   +0x14 s16 -> task +0x0A data: zero
     *   +0x16 s16 ? unread; data: zero
     */
    {5, 0x0C, 0x18, "MOT PLAY(FP)", "4h2w4h"},
    /*
     * kind 5 id 0x0D INIT DIR(FP), 0x10 bytes; handler battle_command_init_dir_fp_start
     * Read by: battle_command_init_dir_fp_start (copies into 8-byte task payload of battle_command_task_shared_countdown)
     *   +0x00 s16 kind header; -> task +0x04
     */
    {5, 0x0D, 0x10, "INIT DIR(FP)", "4h2w"},
    /*
     * kind 5 id 0x0E MOVING FAR ATC, 0x24 bytes; handler battle_command_start_fade_and_hold
     * Read by: battle_command_start_fade_and_hold (handler: header only via battle_command_params_apply_to_actor; stores PAYLOAD POINTER at
     *   +0x00..+0x0F header (data: +0x04..+0x0F zero for this id)
     *   +0x10 s16 battle_fade_and_hold_task (value_10) data: 000A
     *   +0x12 s16 battle_fade_and_hold_task (value_12) data: 000D..0012
     *   +0x14 s16 battle_fade_and_hold_task (value_14)
     *   +0x16 s16 battle_fade_and_hold_task (value_16)
     *   +0x18 s16 battle_fade_and_hold_task (value_18)
     *   +0x1A s16 battle_fade_and_hold_task (value_1A)
     *   +0x1C s16 battle_fade_and_hold_task (value_1C)
     *   +0x1E s16 battle_fade_and_hold_task (value_1E)
     *   +0x20 s16 battle_fade_and_hold_task (value_20) data: 0033..0046
     *   +0x22 s16 ? unread; data: zero
     */
    {5, 0x0E, 0x24, "MOVING FAR ATC", "4h2w10h"},
    /*
     * kind 5 id 0x0F FP FADE(FP), 0x18 bytes; handler battle_command_fp_fade_fp_start
     * Read by: battle_command_fp_fade_fp_start (handler: header only; stores PAYLOAD POINTER at task +0x04,
     *   +0x00..+0x0F header (data +0x04: 002A/002B/0036/0037 sub, +0x06 0xA000 flags)
     *   +0x10 s16 mode battle_command_fp_fade_task (0: fade out, 1: fade in) data: 0000/0001
     *   +0x12 s16 timer_limit battle_command_fp_fade_task data: 0000/00A0/0104/015E
     *   +0x14 s16 duration battle_command_fp_fade_task data: 0001/000A
     *   +0x16 s16 ? unread; data: zero
     */
    {5, 0x0F, 0x18, "FP FADE(FP)", "4h2w4h"},
    /*
     * kind 5 id 0x10 PARTS BREAK, 0x20 bytes; handler battle_command_start_piece_knock_off
     * Read by: battle_command_start_piece_knock_off (handler: reads +0x10 s16 as ninja_tree_nth_node_preorder key; stores PAYLOAD
     *   +0x10 s16 kind battle_command_start_piece_knock_off, battle_piece_knock_off_task (kind_10; also battle_keyed_node_insert/battle_keyed_node_set_value/
     *       battle_keyed_node_remove/battle_motion_matrix_push/battle_motion_matrix_remove_by_node args)
     *   +0x12 s16 delay battle_piece_knock_off_task (delay_12)
     *   +0x14 f32[3] scale battle_piece_knock_off_task (scale_14.x/y/z)
     */
    {5, 0x10, 0x20, "PARTS BREAK", "4h2w2h3w"},
    /*
     * kind 5 id 0x11 DIE PATTERN, 0x20 bytes; handler battle_command_start_afterimage
     * Read by: battle_command_start_afterimage (handler: header only; stores PAYLOAD POINTER at task +0x04 of a
     *   +0x10 s16 ? unread; data: zero (word 00000028 -> hi half 0)
     *   +0x12 s16 count battle_afterimage_command_task (value_12) data: 0028
     *   +0x14..+0x1F unread; data: zero (3 words)
     */
    {5, 0x11, 0x20, "DIE PATTERN", "4h2w2h3w"},
    /*
     * kind 5 id 0x12 NOMDAMAGE(FP), 0x10 bytes; handler battle_command_nomdamage_fp_start
     * Read by: battle_command_nomdamage_fp_start (copies into 8-byte task payload of battle_command_nomdamage_task)
     *   +0x00 s16 kind header; -> task +0x04
     */
    {5, 0x12, 0x10, "NOMDAMAGE(FP)", "4h2w"},
};

static const Layout stage_layouts[] = {
    /*
     * type 0 MODEL_RECORD, 0x4C bytes (battle_stage_layout_command_buffer); consumer battle_stage_run_command_list_load inline -> battle_stage_object_create
     * Read by: battle_stage_run_command_list (struct-copies count_0C records `records_00[i] = source[i]`, stride 0x4C, count
     *   from the .sml resource `*resource_04->data_08`; i.e. it reads this payload AND following contiguous
     *   type-0 payloads), battle_stage_object_create (copies record into the 0x58 inner `p->record`, overwrites the pointer
     *   slots, copies back), task callbacks battle_stage_draw_fixed_mode/E968/E664/E258 (read inner = record copy), battle_stage_object_draw,
     *   battle_stage_object_draw_animated (render: pos/rot/scale/mode), and via entries[sel].runtime_08[index] (= the 0x58 inner):
     *   battle_stage_rotation_task (+0x28..+0x30 s32), battle_stage_step_task/battle_stage_sine_bob_task (+0x20 f32), battle_stage_heading_task (+0x1C f32x3, +0x2C
     *   s32), battle_stage_path_handler (+0x1C f32x3), battle_slots_reset_from_snapshot (raw inner+0x1C, +0x28 save/restore).
     *   +0x00 w model ptr OVERWRITTEN (battle_stage_object_create `= resource[0]`); disc 0. ptr-in-view: C19C, BB28, EDE4,
     *       E968, E664, E258, B6F0, B5F4, DF50/DEC8/DDFC (owner), D8FC (node_00)
     *   +0x04 w u32 field4 unread; data 0
     *   +0x08 w animation ptr OVERWRITTEN (BB28 `= resource + 2`, or 0); EDE4/E664 view u32 flags_08, E968
     *       resource_08 void*, E258 field_08 void* (passed to render_texture_select_list). ptr-in-view
     *   +0x0C w extra/auxiliary OVERWRITTEN for record types 7,8,15..20 (BB28); else disc value (0) is tested
     *       `!= 0` by battle_stage_object_draw_animated. ptr-in-view: BB28, EDE4, E968, E664, B5F4
     *   +0x10 w resource ptr OVERWRITTEN by battle_stage_run_command_list (`resource_10 = resource_04`); read by battle_stage_object_draw_animated
     *       (resource->root). disc 0. ptr-in-view: C19C, EDE4, E664, B5F4
     *   +0x14 h unread; data 0
     *   +0x16 h s16 resource index battle_stage_object_create (battle_model_record_first_chunk_item/battle_model_record_read_chunk_value index), battle_stage_object_draw_animated (record_index)
     *   +0x18 h s16 record type battle_stage_object_create (task kind select), EDE4/E968/E664/E258 (kind_18); data 1..20
     *   +0x1A h unread; data 0
     *   +0x1C w f32 x B6F0, B5F4, E968, E258, D8FC, CFFC
     *   +0x20 w f32 y same + DEC8/DDFC write (value_20)
     *   +0x24 w f32 z same
     *   +0x28 w u32 rot x B6F0/B5F4 (render_matrix_rotate_zyx angle), DF50 (s32 x_28)
     *   +0x2C w u32 rot y same, D8FC (heading_2C s32)
     *   +0x30 w u32 rot z same
     *   +0x34 w f32 scale x B6F0, B5F4; data 1.0
     *   +0x38 w f32 scale y
     *   +0x3C w f32 scale z
     *   +0x40 w handle ptr OVERWRITTEN by BB28 (texture_cache_register_list) when animation; disc 0. ptr-in-view: BB28
     *   +0x44 b u8 mode EDE4/E968/E664/E258 (mode_44), B6F0/B5F4 (battle_model_dispatch_op1 mode); data 0/2
     *   +0x45 3b unread; data 0
     *   +0x48 w unread; data 0
     */
    {0, 0x00, 0x4C, "MODEL_RECORD", "5w4h9wwb3bw"},
    /*
     * type 1 LIGHT_LIST, 0xD0 bytes (battle_stage_layout_command_buffer); = two 0x68 light entries: entry 0 + terminator entry kind
     * 0xFF
     * Read by: battle_stage_lights_start_list (walks entries until s8 kind < 0, max 32), battle_stage_light_start_task (struct-copies the first
     *   0x64 bytes into descriptor payload +0x28, payload alloc 0x90), task callback stage_light_task_callbacks[field_02]:
     *   0/1/3 = blr stubs, 2 = battle_light_task_type2 (reads copy as Control), battle_effect_channels_apply (applies the light), battle_descriptor_registry_release
     *   (kind byte, +0x08 slot), via battle_descriptor_registry_entry(slot) (returns the copy): battle_object_glide_task (RegistryEntry, reads
     *   copy+0x08 and copy+0x3C f32x3), battle_command_stage_light_task / battle_command_stage_light2_task (+0x0C, +0x30, +0x3C vec3),
     *   battle_slots_reset_from_snapshot/battle_field_transition_start (whole 0x64 save/restore as 25 words, host-host).
     * Two 0x68-byte light entries (the second ends the list, kind < 0), each:
     *   +0x00 b s8 kind B774 (<0 ends), B8A8 (4 = point/spot light path), B5B8, B46C (u8)
     *   +0x01 b unread; data 0
     *   +0x02 h s16 callback type B774 -> BDB4 (0..3); data 2
     *   +0x04 w s32 flags B46C (|= 0x40000000), B8A8 (0x40000000, 0x20000000)
     *   +0x08 h s16 slot/light idx B774, B46C, B8A8, B5B8, D734 (field_30 = payload+0x30); data 0
     *   +0x0A h unread; data 0
     *   +0x0C w f32 pos x B8A8 (field_0C), EEF0, F8D8
     *   +0x10 w f32 pos y B8A8
     *   +0x14 w f32 pos z B8A8
     *   +0x18 w unread; data f32 -90.0 / 0
     *   +0x1C 5w unread (+0x1C..+0x2F); data 0 / floats
     *   +0x30 w f32 color r B8A8, EEF0, F8D8
     *   +0x34 w f32 color g
     *   +0x38 w f32 color b
     *   +0x3C w f32 ambient r B8A8, D734 (data_64 = payload+0x64), EEF0, F8D8
     *   +0x40 w f32 ambient g
     *   +0x44 w f32 ambient b
     *   +0x48 w f32 field_48 B8A8 (light_bank1_set_range)
     *   +0x4C w f32 field_4C B8A8 (* lbl_803489E4)
     *   +0x50 4w unread; data f32 30, 60, 0, 1.0
     *   +0x60 w unread; data f32 1.0
     *   +0x64 w void *field_64 B774 passes it as arg3 to BDB4 (unused there); disc 0. ptr-in-view: battle_stage_lights_start_list
     */
    {0, 0x01, 0xD0, "LIGHT_LIST", "2bhw2h23w2bhw2h23w"},
    /*
     * type 2 PATH_WAVE, 0x44 bytes (battle_stage_layout_command_buffer); battle_stage_run_command_list_spawn -> task kind 4 battle_stage_vector_stream_task
     * Read by: battle_stage_run_command_list (index_00, key_02; block_04 = 16 words copied to inner payload (0x4C alloc) at
     *   +0x0C, then marker +0x04 = -1), battle_stage_vector_stream_task (Work view of that payload), chunk_edit_measure_vertex_distances (Path = work+0x0C),
     *   chunk_edit_copy_vertex_positions (Payload = work+0x0C), battle_stage_wave_vertices (Object = work+0x0C), chunk_edit_test_vertex_bands (Object = work+0x0C).
     *   Copy offset: work+0x0C+k = cmd+0x04+k (P = work+0x0C; cmd off = P off + 4).
     *   +0x00 h s16 index C19C (< count_0C)
     *   +0x02 h u16 key C19C (ninja_tree_nth_node_preorder key); data 2
     *   +0x04 w f32 x 80230634 (path x_00), 80230E48 (x)
     *   +0x08 w f32 y 80230634 (y_04)
     *   +0x0C w f32 z 80230634 (z_08), 80230E48 (z)
     *   +0x10 w f32 speed B320 (speed_0C); data 4.0..8.5
     *   +0x14 w f32 scale B320 (scale_10)
     *   +0x18 w f32 *distances 80230634 (distances_14, allocated if 0), B320 (values_14), E0D8 (resource_20,
     *       freed); disc 0. ptr-in-view: E0D8, 80230634, B320
     *   +0x1C w f32 lower 80230E48 (lower)
     *   +0x20 w f32 upper/duration 80230E48 (upper), B320 (lower_1C); data 300 / 1400
     *   +0x24 w Vec3 *points 80230280 (points_20, allocated if 0), B320 (points_20), 80230E48 (points), E0D8
     *       (resource_2C, freed); disc 0. ptr-in-view: E0D8, 80230280, B320, 80230E48
     *   +0x28 b s8 mode 80230634 (mode_24); data 0/1/2
     *   +0x29 b s8 axis B320 (axis_25); data 1/0/0
     *   +0x2A h unread; data 0x001C / 0x004C / 0x0088
     *   +0x2C w unread; data 0
     *   +0x30 w f32 envelope B320 (upper_2C)
     *   +0x34 w f32 y_lower 80230E48
     *   +0x38 w f32 y_upper 80230E48
     *   +0x3C w f32 x_limit 80230E48
     *   +0x40 w f32 z_limit 80230E48
     */
    {0, 0x02, 0x44, "PATH_WAVE", "2h9w2bh6w"},
    /*
     * type 3 UV_SCROLL, 0x8 bytes (battle_stage_layout_command_buffer); battle_stage_run_command_list_pair -> task kind 5 battle_stage_delayed_motion_task
     * Read by: battle_stage_run_command_list (index, key, copies +4/+6 to payload +4/+6), battle_stage_delayed_motion_task (passes payload+4 to
     *   chunk_edit_first_drawable_forward -> chunk_edit_first_drawable_chunk -> chunk_edit_scroll_strip_texcoords which reads offset[0], offset[1] as s16 UV deltas).
     *   +0x00 h s16 index C19C
     *   +0x02 h u16 key C19C (ninja_tree_nth_node_preorder); data 2..6
     *   +0x04 h s16 du C19C -> 80230920 offset[0]; data 0
     *   +0x06 h s16 dv C19C -> 80230920 offset[1]; data 1,2,4,5,6...
     */
    {0, 0x03, 0x8, "UV_SCROLL", "4h"},
    /*
     * type 4 ROTATE, 0x18 bytes (battle_stage_layout_command_buffer); battle_stage_rotation_create -> task kind 6 battle_stage_rotation_task
     * Read by: battle_stage_rotation_create (index, value_04, axes[3]), battle_stage_rotation_task (reverse = payload+0x0C).
     *   +0x00 h s16 index C014
     *   +0x02 h unread; data 0/2
     *   +0x04 w u32 reverse flag C014 -> payload value_0C -> DF50 (s32 reverse); data 0/1
     *   +0x08 w f32 period x C014 (rate = c * (k / (m * axis)); 0 -> rate 0)
     *   +0x0C w f32 period y C014; data 5, 120, 360, 960
     *   +0x10 w f32 period z C014
     *   +0x14 w unread; data 0
     */
    {0, 0x04, 0x18, "ROTATE", "2h5w"},
    /*
     * type 6 SCALAR_STEP, 0x10 bytes (battle_stage_layout_command_buffer); battle_stage_run_command_list_scalar -> task kind 7 battle_stage_step_task
     *   +0x00 h s16 index C19C
     *   +0x02 h unread
     *   +0x04 w f32 step C19C -> payload value_00 -> DEC8 step
     *   +0x08 h s16 mode C19C -> payload value_04 -> DEC8 mode (== 1)
     *   +0x0A h unread
     *   +0x0C w unread
     */
    {0, 0x06, 0x10, "SCALAR_STEP", "2hw2hw"},
    /*
     * type 7 WAVE, 0x14 bytes (battle_stage_layout_command_buffer); battle_stage_run_command_list_vector -> task kind 8 battle_stage_sine_bob_task
     *   +0x00 h s16 index C19C
     *   +0x02 h unread
     *   +0x04 w f32 scale C19C -> payload first_00 -> DDFC scale
     *   +0x08 w f32 step C19C -> payload second_04 -> DDFC step
     *   +0x0C w unread
     *   +0x10 w unread
     */
    {0, 0x07, 0x14, "WAVE", "2h4w"},
    /*
     * type 8 UV_FLIPBOOK, 0x14 bytes (battle_stage_layout_command_buffer); battle_stage_run_command_list_five -> task kind 9 battle_effect_quad_step_atlas
     * Read by: battle_stage_run_command_list (index, key, values_04[5] -> payload s16[5]), battle_effect_quad_step_atlas.
     *   +0x00 h s16 index C19C
     *   +0x02 h u16 key C19C (ninja_tree_nth_node_preorder)
     *   +0x04 h s16 cell width -> DB88 width_00; data 8/0x20/0x40
     *   +0x06 h s16 cell height -> DB88 height_02
     *   +0x08 h s16 texture extent -> DB88 extent_04; data 0x40..0x100
     *   +0x0A h s16 frame count -> DB88 count_06
     *   +0x0C h s16 last delay -> DB88 delay_08; data 0..4
     *   +0x0E h unread; data 0
     *   +0x10 h unread; data 0
     *   +0x12 h unread; data 0
     * The last two halfwords lie past the entry in 41 entries ending with this type; they are
     * unread and stay as they are (the walk stops at the entry's size).
     */
    {0, 0x08, 0x14, "UV_FLIPBOOK", "10h"},
    /*
     * type 9 FACE_DIRECTION, 0xC bytes (battle_stage_layout_command_buffer); battle_stage_run_command_list_single -> task kind 10 battle_stage_heading_task
     *   +0x00 h s16 index C19C
     *   +0x02 h unread
     *   +0x04 h unread
     *   +0x06 h unread
     *   +0x08 h s16 direction C19C -> payload value_04 -> D8FC direction_04 (0..3); data 0/1
     *   +0x0A h unread; data 0 or 0x41F0
     */
    {0, 0x09, 0xC, "FACE_DIRECTION", "6h"},
    /*
     * type 10 LIGHT_FADE, 0x18 bytes (battle_stage_layout_command_buffer); battle_stage_effect_create_kind_b -> task kind 11 battle_object_glide_task
     * Read by: battle_stage_effect_create_kind_b (copies value_4, x, y, z, count), battle_object_glide_task (TaskPayload: mode +0x08, target
     *   +0x0C..+0x14, frame_count +0x18; animates light slot 0 ambient (copy +0x3C)).
     *   +0x00 h s16 index BF48 (< limit)
     *   +0x02 h unread
     *   +0x04 w u32 mode BF48 -> payload value_8 -> D734 (s32 mode, 1 = reverse); data 2
     *   +0x08 w f32 target r BF48 -> D734 target.x
     *   +0x0C w f32 target g
     *   +0x10 w f32 target b
     *   +0x14 h s16 frames BF48 (must be != 0) -> D734 frame_count; data 30/200/400
     *   +0x16 h unread; data 0
     */
    {0, 0x0A, 0x18, "LIGHT_FADE", "2h4w2h"},
    /*
     * type 11 MOVE_TO, 0x18 bytes (battle_stage_layout_command_buffer); battle_stage_effect_create_kind_c -> task kind 12 battle_stage_path_handler
     * Read by: battle_stage_effect_create_kind_c (DOL-verified: lha +0x00, +0x04, +0x06, +0x20, +0x22, +0x24; lfs
     *   +0x08/+0x0C/+0x10), battle_stage_path_handler (Motion at payload +0x08: mode_00 s16, limit_02 s16, position_04 vec3,
     *   target_10 vec3 (never filled, stays 0), steps_1C s16, count_1E s16, wait_20 s16).
     *   +0x00 h s16 index BE28 (< limit)
     *   +0x02 h unread
     *   +0x04 h s16 mode BE28 -> payload field_08 -> CFFC mode_00; data -1
     *   +0x06 h s16 limit BE28 -> CFFC limit_02; data 0
     *   +0x08 w f32 x BE28 -> CFFC position_04.x
     *   +0x0C w f32 y data 600.0
     *   +0x10 w f32 z
     *   +0x14 w unread; data 0 (end of the 0x18 battle_stage_layout_command_buffer advances)
     *   +0x18 w unread; data 0 (beyond declared size)
     *   +0x1C w unread; data 0
     *   +0x20 h s16 steps BE28 (gate: != 0) -> CFFC steps_1C; data 0x0200
     *   +0x22 h s16 count BE28 -> CFFC count_1E; data 0x1400
     *   +0x24 h s16 wait BE28 -> CFFC wait_20; data 0xB400
     *   +0x26 h unread; data 0
     * battle_stage_effect_create_kind_c reads up to +0x25 although battle_stage_layout_command_buffer advances 0x18: the one instance
     * (s021.sst entry 1, the last command) has 0x10 more bytes, converted with stage_type11_long.
     */
    {0, 0x0B, 0x18, "MOVE_TO", "4h4w"},
};

/* Type 11 as battle_stage_effect_create_kind_c reads it (+0x20 steps, +0x22 count, +0x24 wait), when the buffer
 * holds the 0x10 bytes past battle_stage_layout_command_buffer's 0x18. */
static const char stage_type11_long[] = "4h6w4h";

/* A character .std record, 0x18 bytes (fields above). */
static const char record_layout[] = "4hw2h2w";

static uint16_t be16(const uint8_t *p) { return (uint16_t)(p[0] << 8 | p[1]); }

static uint32_t be32(const uint8_t *p) { return (uint32_t)p[0] << 24 | (uint32_t)p[1] << 16 | (uint32_t)p[2] << 8 | p[3]; }

static void swap16(uint8_t *p)
{
    uint8_t t = p[0];

    p[0] = p[1];
    p[1] = t;
}

static void swap32(uint8_t *p)
{
    uint8_t t0 = p[0], t1 = p[1];

    p[0] = p[3];
    p[1] = p[2];
    p[2] = t1;
    p[3] = t0;
}

/* The fields of a layout, swapped by the shared engine (src/host/disc_layout.h). */
static uint32_t apply_layout(uint8_t *data, const char *layout, uint32_t available)
{
    return skies_layout_swap(data, layout, available);
}

static uint32_t layout_size(const char *layout)
{
    return skies_layout_size(layout);
}

static const Layout *find_layout(const Layout *layouts, size_t count, int kind, int id)
{
    size_t i;

    for (i = 0; i < count; i++) {
        if (layouts[i].kind == kind && layouts[i].id == id) {
            return &layouts[i];
        }
    }
    return NULL;
}

const char *skies_battle_command_fields(int kind, int id)
{
    const Layout *layout =
        find_layout(command_layouts, sizeof(command_layouts) / sizeof(command_layouts[0]), kind, id);

    return layout != NULL ? layout->fields : NULL;
}

/* Checked once: every layout covers exactly its payload size. A mismatch is a bug in
 * the tables, so it stops the game. */
static void check_layouts(void)
{
    static int checked;
    size_t i;

    if (checked) {
        return;
    }
    checked = 1;
    for (i = 0; i < sizeof(command_layouts) / sizeof(command_layouts[0]); i++) {
        if (layout_size(command_layouts[i].fields) != command_layouts[i].size) {
            skies_log(SKIES_LOG_FATAL, MODULE, "command layout %d:0x%02X covers 0x%X bytes, not 0x%X",
                      command_layouts[i].kind, command_layouts[i].id, layout_size(command_layouts[i].fields),
                      command_layouts[i].size);
            skies_exit(1);
        }
    }
    for (i = 0; i < sizeof(stage_layouts) / sizeof(stage_layouts[0]); i++) {
        if (layout_size(stage_layouts[i].fields) != stage_layouts[i].size) {
            skies_log(SKIES_LOG_FATAL, MODULE, "stage command layout %d covers 0x%X bytes, not 0x%X",
                      stage_layouts[i].id, layout_size(stage_layouts[i].fields), stage_layouts[i].size);
            skies_exit(1);
        }
    }
    if (layout_size(record_layout) != RECORD_SIZE) {
        skies_log(SKIES_LOG_FATAL, MODULE, "the .std record layout covers 0x%X bytes", layout_size(record_layout));
        skies_exit(1);
    }
}

/* ---- Resource tables ---------------------------------------------------------- */

/* Whether `entry` (big-endian) is a table entry: a known command kind, or the end. */
static int big_endian_entry(const uint8_t *entry)
{
    int16_t id = (int16_t)be16(entry);
    uint16_t kind = be16(entry + 2);

    return id < 0 || ((kind == 3 || kind == 5) && be32(entry + 4) == 0);
}

int skies_battle_entries_to_host(void *entries, unsigned int length)
{
    uint8_t *table = entries;
    uint32_t limit = length != 0 ? length : 0xFFFFFFFFu;
    uint32_t count;
    uint32_t i;
    uint32_t unknown = 0;

    check_layouts();
    if (table == NULL || limit < ENTRY_SIZE) {
        return 0;
    }
    if (!big_endian_entry(table)) {
        skies_log(SKIES_LOG_WARNING, MODULE, "resource table %p is not big-endian (kind 0x%04X); left as it is",
                  entries, be16(table + 2));
        return 0;
    }

    /* Count the entries up to the terminator first: the walk reads big-endian ids. */
    for (count = 0;; count++) {
        uint32_t offset = count * ENTRY_SIZE;

        if (offset + ENTRY_SIZE > limit || count >= TABLE_LIMIT) {
            skies_log(SKIES_LOG_ERROR, MODULE, "resource table %p has no end within 0x%X bytes", entries,
                      offset);
            break;
        }
        if ((int16_t)be16(table + offset) < 0) {
            count++;
            break;
        }
    }

    for (i = 0; i < count; i++) {
        uint8_t *entry = table + i * ENTRY_SIZE;
        int16_t id = (int16_t)be16(entry);
        int16_t kind = (int16_t)be16(entry + 2);
        uint32_t size = be32(entry + 8);
        uint32_t offset = be32(entry + 0xC);

        apply_layout(entry, "hhwww", ENTRY_SIZE);
        if (id < 0) {
            continue;
        }
        {
            const Layout *layout =
                find_layout(command_layouts, sizeof(command_layouts) / sizeof(command_layouts[0]), kind, id);

            if (layout == NULL) {
                if (unknown++ < 4) {
                    skies_log(SKIES_LOG_WARNING, MODULE,
                              "resource table %p: entry %u has no known payload (kind %d, id 0x%X); left as it is",
                              entries, i, kind, id);
                }
                continue;
            }
            if (size != layout->size) {
                skies_log(SKIES_LOG_WARNING, MODULE,
                          "resource table %p: entry %u (%s) has 0x%X bytes, not 0x%X; its payload is left as it is",
                          entries, i, layout->name, size, layout->size);
                continue;
            }
            if (offset < count * ENTRY_SIZE || offset > limit || size > limit - offset) {
                skies_log(SKIES_LOG_ERROR, MODULE,
                          "resource table %p: entry %u's payload +0x%X..+0x%X is outside the table", entries, i,
                          offset, offset + size);
                continue;
            }
            apply_layout(table + offset, layout->fields, size);
        }
    }
    return 1;
}

int skies_battle_std_to_host(void *file, unsigned int length)
{
    uint8_t *data = file;

    check_layouts();
    if (data == NULL || (length != 0 && length < STD_HEADER_SIZE)) {
        return 0;
    }
    /* Resource table: {u16 entries, u16 4, u32 0, u32 0, u32 bytes after the header}. */
    if (be16(data + 2) == 4 && be32(data + 4) == 0 && be32(data + 8) == 0 && be16(data) != 0) {
        uint32_t rest = be32(data + 0xC);

        if (length != 0 && rest > length - STD_HEADER_SIZE) {
            skies_log(SKIES_LOG_WARNING, MODULE, "resource table %p claims 0x%X bytes in a 0x%X-byte block", file,
                      rest, length);
            rest = length - STD_HEADER_SIZE;
        }
        apply_layout(data, "hhwww", STD_HEADER_SIZE);
        return skies_battle_entries_to_host(data + STD_HEADER_SIZE, rest);
    }
    /* Record table: {s16 0, s16 1, u32, u32 count, u32}, then count 0x18-byte records;
     * not a one-record model file, whose +0x04 is its records offset (see the top). */
    if (be16(data) == 0 && be16(data + 2) == 1 && be32(data + 4) != 0x14 && be32(data + 4) != 0x18) {
        uint32_t count = be32(data + 8);
        uint32_t i;

        if (length != 0 && (count > (length - STD_HEADER_SIZE) / RECORD_SIZE)) {
            skies_log(SKIES_LOG_ERROR, MODULE, "record table %p: %u records do not fit in 0x%X bytes", file, count,
                      length);
            count = (length - STD_HEADER_SIZE) / RECORD_SIZE;
        }
        apply_layout(data, "hhwww", STD_HEADER_SIZE);
        for (i = 0; i < count; i++) {
            apply_layout(data + STD_HEADER_SIZE + i * RECORD_SIZE, record_layout, RECORD_SIZE);
        }
        return 1;
    }
    if ((data[0] == 0 && data[1] == 0 && data[2] == 1 && data[3] == 0) ||
        (data[2] == 4 && data[3] == 0 && be32(data + 4) == 0 && be32(data + 8) == 0)) {
        skies_log(SKIES_LOG_WARNING, MODULE, ".std file %p is already in host order; left as it is", file);
    }
    return 0;
}

int skies_battle_std_header_to_host(void *header)
{
    uint8_t *data = header;

    if (data == NULL || be16(data) != 0 || be16(data + 2) != 1) {
        return 0;
    }
    apply_layout(data, "hhwww", STD_HEADER_SIZE);
    return 1;
}

void skies_battle_records_to_host(void *records, unsigned int count)
{
    uint32_t i;

    check_layouts();
    for (i = 0; records != NULL && i < count; i++) {
        apply_layout((uint8_t *)records + i * RECORD_SIZE, record_layout, RECORD_SIZE);
    }
}

/* ---- Archives ----------------------------------------------------------------- */

int skies_battle_archive_to_host(void *archive, unsigned int length)
{
    uint8_t *data = archive;
    int16_t count;
    uint32_t first;
    uint32_t i;
    uint32_t outside = 0;

    if (data == NULL || (length != 0 && length < ARCHIVE_HEADER_SIZE + ENTRY_SIZE)) {
        return 0;
    }
    count = (int16_t)be16(data + 4);
    first = be32(data + ARCHIVE_HEADER_SIZE + 4);
    if (count <= 0 || first != ARCHIVE_HEADER_SIZE + ENTRY_SIZE * (uint32_t)count) {
        int16_t host_count = (int16_t)(data[4] | data[5] << 8);
        uint32_t host_first = (uint32_t)data[12] | (uint32_t)data[13] << 8 | (uint32_t)data[14] << 16 |
                              (uint32_t)data[15] << 24;

        if (host_count > 0 && host_first == ARCHIVE_HEADER_SIZE + ENTRY_SIZE * (uint32_t)host_count) {
            skies_log(SKIES_LOG_WARNING, MODULE, "archive %p is already in host order; left as it is", archive);
            return 0;
        }
        /* Not the layout every well-formed archive on the disc has: retail reads it as it
         * is, so it is converted as it is, and logged. */
        skies_log(SKIES_LOG_WARNING, MODULE, "archive %p: %d entries, the first at +0x%X; malformed", archive, count,
                  first);
    }
    apply_layout(data, "4h", ARCHIVE_HEADER_SIZE);
    for (i = 0; count > 0 && i < (uint32_t)count; i++) {
        uint8_t *entry = data + ARCHIVE_HEADER_SIZE + i * ENTRY_SIZE;
        uint32_t offset, size;

        if (length != 0 && ARCHIVE_HEADER_SIZE + (i + 1) * ENTRY_SIZE > length) {
            skies_log(SKIES_LOG_ERROR, MODULE, "archive %p: entries %u..%d are past its 0x%X bytes", archive, i,
                      count - 1, length);
            break;
        }
        apply_layout(entry, "4w", ENTRY_SIZE);
        offset = *(uint32_t *)(entry + 4);
        size = *(uint32_t *)(entry + 8);
        if (length != 0 && (offset > length || size > length - offset)) {
            outside++;
        }
    }
    if (outside != 0) {
        skies_log(SKIES_LOG_WARNING, MODULE, "archive %p: %u entries name data outside its 0x%X bytes", archive,
                  outside, length);
    }
    return 1;
}

/* ---- Stage command buffers ---------------------------------------------------- */

int skies_battle_stage_commands_to_host(void *buffer, unsigned int length)
{
    uint8_t *data = buffer;
    uint32_t count;
    uint32_t payload;
    uint32_t limit = length != 0 ? length : 0xFFFFFFFFu;
    uint32_t i;

    check_layouts();
    if (data == NULL || limit < 4) {
        return 0;
    }
    count = be32(data);
    if (count > 0xFF || 4 + (count + 1) * ENTRY_SIZE > limit) {
        uint32_t host = *(uint32_t *)data;

        if (host <= 0xFF && 4 + (host + 1) * ENTRY_SIZE <= limit) {
            skies_log(SKIES_LOG_WARNING, MODULE, "stage commands %p are already in host order; left as they are",
                      buffer);
        } else {
            skies_log(SKIES_LOG_ERROR, MODULE, "stage commands %p: %u commands do not fit in 0x%X bytes; left as they are",
                      buffer, count, length);
        }
        return 0;
    }
    /* battle_stage_layout_command_buffer lays the payloads out back to back after count + 1 records, by type. */
    apply_layout(data, "w", 4);
    payload = 4 + (count + 1) * ENTRY_SIZE;
    for (i = 0; i <= count; i++) {
        uint8_t *record = data + 4 + i * ENTRY_SIZE;
        int16_t type = (int16_t)be16(record);

        apply_layout(record, "hhwww", ENTRY_SIZE);
        if (i == count) {
            break;
        }
        {
            const Layout *layout =
                find_layout(stage_layouts, sizeof(stage_layouts) / sizeof(stage_layouts[0]), 0, type);

            if (layout == NULL) {
                /* battle_stage_layout_command_buffer does not advance past an unknown type either. */
                skies_log(SKIES_LOG_WARNING, MODULE, "stage commands %p: command %u has unknown type %d", buffer, i,
                          type);
                continue;
            }
            if (type == 11 && i + 1 == count && payload + layout_size(stage_type11_long) <= limit) {
                /* battle_stage_effect_create_kind_c reads the 0x10 bytes after the last type-11 payload. */
                apply_layout(data + payload, stage_type11_long, limit - payload);
            } else if (payload < limit) {
                apply_layout(data + payload, layout->fields, limit - payload);
            }
            if (payload + layout->size > limit) {
                /* 41 entries end with a type-8 payload two bytes past the entry; retail
                 * reads past it, the port leaves those (unread) bytes as they are. */
                skies_log(SKIES_LOG_DEBUG, MODULE, "stage commands %p: command %u (%s) ends 0x%X bytes past 0x%X",
                          buffer, i, layout->name, payload + layout->size - limit, length);
            }
            payload += layout->size;
        }
    }
    return 1;
}
