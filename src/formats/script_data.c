/*
 * Field scripts (.sct) in host byte order (src/game/include/script_data.h; plan section 5.3,
 * "Byte order of disc data").
 *
 * The script loader field_script_load reads the file whole into a staging block, copies the
 * entry table into a block at field_script_state+0x820 (count at +0x824) and the body into
 * a block at +0x0 (cursor at +0x4), appends the end word 0xC and frees the staging
 * block. Its override converts the staging block here first, in place, once, so both
 * copies come out in host order. Offsets below count from the file start unless they
 * say otherwise.
 *
 * Header, 0xC bytes:
 *   +0x0 u16[4]              a build date (2002, 6, 14, n); never read; left as it is
 *   +0x8 u32 entry count     field_script_load (the copy's count at +0x824)
 * Entries, 0x14 bytes each, from +0xC:
 *   +0x00 u32 offset         from the body; the low two bits are flags. FindEntry in
 *                            field_script_runtime_reset, field_script_runtime_tick, script_entry_select_name, script_entry_select_number and
 *                            script_entry_test_number masks them off and adds the body's address
 *   +0x04 char name[16]      bytes ("init", "loop", "M%05d" code entries, message
 *                            names); left as they are
 * Body, from +0xC + 0x14 * count to the end of the file: script code, message frames
 * and strings, which share no bytes:
 *   - Code is 32-bit words, all of which the interpreter reads whole: script_command_parse
 *     reads an opcode word (after an optional 0xD marker word), looks it up in the
 *     0x10A-entry descriptor table script_opcode_table and calls its handler with message 1,
 *     which steps the cursor over the operands. The operands are expressions (32-bit
 *     tokens up to a 0x1D token, read by script_eval_expression; a token 0x04xxxxxx is followed
 *     by a raw f32), raw words, counts and the groups they count, relative jump
 *     offsets, and relative offsets of strings and message frames. No handler reads
 *     8 or 16 bits of a code word, so every code word is swapped as a u32.
 *   - A message frame is the code of opcode 9 (the words up to a 0x1D word) followed
 *     by the message's C string, padded to a word. Entries name frames; the message
 *     handlers script_cmd_message_payload, script_cmd_print_mes and script_cmd_message_panel_slide reach them by relative offset
 *     and test their first word against 9. The string is bytes.
 *   - Strings (file names, sound names, message text) are bytes, mostly in a pool
 *     after the code; some sit between code. They are never swapped.
 * The interpreter tells these apart by where control flows, and so does the
 * conversion: it decodes instructions from every entry, the way the handlers step
 * over them (the layout table below, one string per opcode, transcribed from the
 * handlers' sources), and follows jumps (opcodes 0, 3, 0xA, 0xB) and the code
 * payloads of opcode 0x81. An opcode-9 frame whose next word is not an opcode word
 * is a message frame: its string ends the flow. Code no flow reaches (dead code after
 * returns and jumps, and an old little-endian fragment or two) stays as it is, as it
 * is never executed.
 *
 * Retail quirks the decode follows rather than fixes:
 *   - Opcode words above 0x10000 are little-endian ones; script_command_parse swaps them in
 *     place when it reaches them, and so the decode reads them swapped. Likewise
 *     script_cmd_goto (opcode 0xA) swaps a jump offset between 0x10000 and 0xFFFF0000 in
 *     place, which also mangles a backward jump of more than 64 KiB: the two on the
 *     disc (ME017H, ME017I) point outside the file and are logged, not followed.
 *     Both swaps stay the game's: a converted word holds the value the console reads.
 *   - Opcodes whose handlers never advance the cursor (the "scptSTUB" stub and the
 *     syntax-error handlers) end a flow.
 *
 * Every file on the disc decodes with no unknown opcode, no instruction overlapping
 * another or a string, and every entry's flow ending at a return, a jump or a message
 * string. Anything else is logged and ends that flow; it would misbehave on the
 * console too, and only when run. The header and entry table must fit in the file,
 * or the game stops.
 */

#include "../features/savestate/save_state.h"
#include "platform.h"
#include "../game/include/script_data.h"

#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ != __ORDER_LITTLE_ENDIAN__
#error "script_data.c converts big-endian disc data for a little-endian host"
#endif

#define MODULE "skies::script"

#define HEADER_SIZE 0xCu
#define ENTRY_SIZE 0x14u
#define RETAIL_OPCODE_COUNT SKIES_RETAIL_SCRIPT_OPCODES /* script_opcode_table's entries */
#define OPCODE_COUNT SKIES_SCRIPT_OPCODES               /* and the port's own after them */
#define MARKER 0xDu         /* script_command_parse's "chain" marker before an opcode */
#define END_TOKEN 0x1Du     /* ends an expression and an opcode-9 frame */
#define REPORTED 8          /* flow problems logged per file */

/*
 * Each opcode's operands after its opcode word, as its handler steps over them for
 * message 1 (the handler of each opcode is named):
 *   X  an expression (script_eval_expression, with or without the handler's sentinel guard)
 *   W  a raw word
 *   J  a jump: the word's address plus the word with its low two bits cleared
 *   S  a string offset, unmasked, from the word's address; T the same for message
 *      text (the handler stores it for the message system)
 *   R  a message frame offset, masked like J, from the word's address
 *   N( ) a count word, then the group that many times
 *   C  a count word kept for P( ), which repeats the group that many times
 *   @  the operands start at the opcode word itself (the handler does not skip it)
 *   !  the handler never advances the cursor: the flow ends
 *   #9 opcode 9: words up to and including a 0x1D word, unread
 *   #A an expression, a count word, then that many expressions; a count of 0x10000
 *      takes the broadcast path, which does not advance the cursor
 *   #B an expression and a byte count, then a code payload of that many bytes
 *      (padded as the handler pads it) that the scheduler runs later
 */
/* Each command handler's operand layout, keyed by the handler (the decomp's units are
 * the source of every layout). Which opcode runs which handler is the retail dispatch
 * table script_opcode_table, which the port fills from the user's DOL at startup (decision
 * 0005), so the opcode's layout is looked up through it at run time. The handlers are
 * declared only to take their addresses. */
extern void script_cmd_particle_request(void);
extern void script_cmd_wait_ticks(void);
extern void script_cmd_register_payload(void);
extern void script_cmd_16_stub(void);
extern void script_cmd_take_item(void);
extern void script_cmd_add_item(void);
extern void script_cmd_flag_toggle(void);
extern void script_cmd_flag_clear(void);
extern void script_cmd_flag_set(void);
extern void script_cmd_end_tick(void);
extern void script_cmd_return(void);
extern void script_cmd_call(void);
extern void script_cmd_goto(void);
extern void script_cmd_set_route_float(void);
extern void script_cmd_set_battle_setting(void);
extern void script_cmd_set_indexed_byte(void);
extern void script_cmd_switch(void);
extern void script_cmd_if(void);
extern void script_cmd_skip_to_marker(void);
extern void script_cmd_undefined(void);
extern void script_cmd_wait_resource(void);
extern void script_cmd_dispatch_resource(void);
extern void script_cmd_release_transition(void);
extern void script_cmd_screen_transition(void);
extern void script_cmd_post_param_block(void);
extern void script_cmd_mv3_route(void);
extern void script_cmd_post_tag25(void);
extern void script_cmd_load_route_path(void);
extern void script_cmd_post_type6_tag20(void);
extern void script_cmd_post_type6_tag1a(void);
extern void script_cmd_post_type6_tag19(void);
extern void script_cmd_transition_fade(void);
extern void script_cmd_transition_three_value(void);
extern void script_cmd_streams_shutdown(void);
extern void script_cmd_release_playback(void);
extern void script_cmd_stop_sound_request(void);
extern void script_cmd_sound_effect(void);
extern void script_cmd_stop_sound_request_from3(void);
extern void script_cmd_remove_linked_entry(void);
extern void script_cmd_positional_sfx(void);
extern void script_cmd_panned_sfx(void);
extern void script_cmd_plain_sfx(void);
extern void script_cmd_sound_effect_priority(void);
extern void script_cmd_dispatch_prefixed(void);
extern void script_cmd_convert_duration(void);
extern void script_cmd_music_request(void);
extern void script_cmd_dispatch_bpms_bsms(void);
extern void script_cmd_jump_to_actor(void);
extern void script_cmd_route_path_tag17(void);
extern void script_cmd_route_path_b(void);
extern void script_cmd_route_path_c(void);
extern void script_cmd_post_type6_tag12(void);
extern void script_cmd_post_type6_tag14(void);
extern void script_cmd_post_type6_tag13(void);
extern void script_cmd_post_type6_tag0b(void);
extern void script_cmd_post_type6_tag0a(void);
extern void script_cmd_parse_route_object(void);
extern void script_cmd_route_path_tag6(void);
extern void script_cmd_flag_from_skill(void);
extern void script_cmd_post_type2_request(void);
extern void script_cmd_load_pair_table(void);
extern void script_cmd_run_entity_callbacks(void);
extern void script_cmd_publish_warp_state(void);
extern void script_cmd_parent_off(void);
extern void script_cmd_spawn_on_actor(void);
extern void script_cmd_set_explored_grid(void);
extern void script_cmd_party_restore_mp(void);
extern void script_cmd_party_restore_hp(void);
extern void script_cmd_ship_restore_hp(void);
extern void script_cmd_wait_button(void);
extern void script_cmd_skip_operand(void);
extern void script_cmd_owner_value_mode(void);
extern void script_cmd_owner_value(void);
extern void script_cmd_battle_route_transform(void);
extern void script_cmd_set_actor_draw_state(void);
extern void script_cmd_get_item_count(void);
extern void script_cmd_copy_actor_transform(void);
extern void script_cmd_random_to_variable(void);
extern void script_cmd_fade_colour_in(void);
extern void script_cmd_fade_colour_out(void);
extern void script_cmd_fade_grey_in(void);
extern void script_cmd_fade_grey_out(void);
extern void script_cmd_party_merge_saved(void);
extern void script_cmd_party_restore(void);
extern void script_cmd_party_remove_e3(void);
extern void script_cmd_party_remove(void);
extern void script_cmd_party_add(void);
extern void script_cmd_apply_route_snapshot(void);
extern void script_cmd_ea_yield(void);
extern void script_cmd_route_transition_wait(void);
extern void script_cmd_2c_stub(void);
extern void script_cmd_audio_stream_start(void);
extern void script_cmd_request_stream(void);
extern void script_cmd_delete_bg_stub(void);
extern void script_cmd_insert_bg_stub(void);
extern void script_cmd_default_warp_load(void);
extern void script_cmd_collision_select_entry(void);
extern void script_cmd_wait_file(void);
extern void script_cmd_release_file(void);
extern void script_cmd_request_file_wait(void);
extern void script_cmd_kill_stub(void);
extern void script_cmd_request_battle(void);
extern void script_cmd_set_member_value(void);
extern void script_cmd_activate_members(void);
extern void script_notify_record_actors(void);
extern void script_cmd_queue_type9_tag2_flagged(void);
extern void script_cmd_queue_type9_tag1_flagged(void);
extern void script_cmd_queue_type9_tag2(void);
extern void script_cmd_queue_type9_tag1(void);
extern void script_cmd_fog_fade_value(void);
extern void script_cmd_fade_layer_level(void);
extern void script_cmd_fade_layer_enabled(void);
extern void script_cmd_set_indexed_value_mode(void);
extern void script_cmd_first_pair_value(void);
extern void script_cmd_second_pair_value(void);
extern void script_cmd_camera_track_select(void);
extern void script_cmd_camera_track2(void);
extern void script_cmd_camera_track1(void);
extern void script_cmd_camera_track0(void);
extern void script_cmd_camera_record_set(void);
extern void script_cmd_camera_track2_set(void);
extern void script_cmd_camera_track1_set(void);
extern void script_cmd_camera_track0_set(void);
extern void script_cmd_fade_mode_off(void);
extern void script_cmd_fade_mode_on(void);
extern void script_cmd_fade_layer_colour_and_level(void);
extern void script_cmd_set_actors_value(void);
extern void script_cmd_fade_to_black(void);
extern void fn_8020170C(void);
extern void script_cmd_queue_type6_tag27(void);
extern void script_cmd_queue_type7_tag2(void);
extern void script_cmd_queue_type7_tag5(void);
extern void script_cmd_queue_type7_tag3(void);
extern void script_cmd_queue_type7_tag4(void);
extern void script_cmd_queue_type7_tag1(void);
extern void script_cmd_queue_type7_tag0(void);
extern void script_cmd_camera_path_eased(void);
extern void script_cmd_camera_path_build(void);
extern void script_cmd_camera_path_from_view(void);
extern void script_cmd_camera_path_targets(void);
extern void script_cmd_camera_effect_setup(void);
extern void script_cmd_camera_place_aim(void);
extern void script_cmd_camera_set_pose(void);
extern void script_cmd_camera_fov_eased(void);
extern void script_cmd_camera_fov(void);
extern void script_cmd_camera_face_point(void);
extern void script_cmd_set_variable12(void);
extern void script_cmd_camera_pull_back(void);
extern void script_cmd_camera_angles_eased(void);
extern void script_cmd_camera_effect_end(void);
extern void script_cmd_camera_effect13(void);
extern void script_cmd_camera_effect1(void);
extern void script_cmd_camera_effect11(void);
extern void script_cmd_camera_effect10(void);
extern void script_cmd_camera_effect9(void);
extern void script_cmd_camera_effect8(void);
extern void script_cmd_camera_effect7(void);
extern void script_cmd_camera_effect1_full_vector28(void);
extern void script_cmd_camera_effect1_full_vector1c(void);
extern void script_cmd_camera_effect6(void);
extern void script_cmd_camera_effect5(void);
extern void script_cmd_camera_effect4(void);
extern void script_cmd_camera_effect3_delayed(void);
extern void script_cmd_camera_effect2(void);
extern void script_cmd_camera_effect1_vector28(void);
extern void script_cmd_camera_effect1_vector1c(void);
extern void script_cmd_camera_pose_from_live(void);
extern void script_cmd_camera_end(void);
extern void script_cmd_camera_selector_idle(void);
extern void script_cmd_warp_request_stage(void);
extern void script_cmd_start_object_done(void);
extern void script_cmd_set_route_destination(void);
extern void script_cmd_destroy_kind5_tasks(void);
extern void script_cmd_reset_routes(void);
extern void script_cmd_create_objects_tag0f(void);
extern void script_cmd_create_event_object(void);
extern void script_cmd_player_change(void);
extern void script_cmd_post_object_tag1b(void);
extern void script_cmd_post_object_tag08(void);
extern void script_cmd_post_object_tag05(void);
extern void script_cmd_post_object_tag04(void);
extern void script_cmd_post_object_tag2d(void);
extern void script_cmd_post_object_tag03(void);
extern void script_cmd_post_object_tag11(void);
extern void script_cmd_create_slot_object(void);
extern void script_cmd_change_parts(void);
extern void script_cmd_text_change(void);
extern void script_cmd_cwait(void);
extern void script_cmd_create_objects_tag1e(void);
extern void script_cmd_create_objects_tag1d(void);
extern void script_cmd_post_object_tag22(void);
extern void script_cmd_post_object_tag2a(void);
extern void script_cmd_post_object_tag29(void);
extern void script_cmd_post_object_tag23(void);
extern void script_cmd_post_object_tag2c(void);
extern void script_cmd_post_object_tag2b(void);
extern void script_cmd_route_command_kind1(void);
extern void script_cmd_route_command_kind2(void);
extern void script_cmd_variable12_from_query(void);
extern void script_cmd_message_payload(void);
extern void script_cmd_message_offset(void);
extern void script_handler_stub_zero(void);
extern void script_cmd_print_mes(void);
extern void script_cmd_print_text(void);
extern void script_cmd_message_panel_slide(void);
extern void script_cmd_sennin(void);
extern void script_cmd_statistics_message(void);
extern void script_cmd_ec_vector_and_bytes(void);
extern void script_cmd_select_ship_map(void);
extern void script_cmd_battle_setup_select(void);
extern void script_cmd_recruit_crew(void);
extern void script_cmd_selection_screen_open(void);
extern void script_cmd_sailing_panel_hide(void);
extern void script_cmd_sailing_panel_show(void);
extern void script_cmd_flight_panels_hide(void);
extern void script_cmd_flight_panels_show(void);
extern void script_cmd_sound_fade_volume(void);
extern void script_cmd_grant_pickup(void);
extern void script_cmd_treasure(void);
extern void script_cmd_award_fixed_item(void);
extern void script_cmd_reset_actor_poses(void);
extern void script_cmd_set_warp_entry_ids(void);
extern void script_cmd_create_type8_tag3(void);
extern void script_cmd_create_type8_tag2(void);
extern void script_cmd_create_type8_tag1(void);
extern void script_cmd_create_type8_tag0(void);
extern void script_cmd_hakken(void);
extern void script_op_ship_float_command(void);
extern void script_op_ship_party_menu_drop_list(void);
extern void script_op_refresh_party_row(void);
extern void script_op_ship_state_pair(void);
extern void script_op_ship_auto_camera(void);
extern void script_op_ship_association(void);
extern void script_op_ship_basic_camera(void);
extern void script_op_ship_camera_table(void);
extern void script_op_ship_route_warp_to_name(void);
extern void script_op_warp_me099a(void);
extern void script_op_ship_route_warp_start(void);
extern void script_op_ship_scene_controller_clear_flag(void);
extern void script_op_ship_scene_controller_set_flag(void);
extern void script_op_ship_store_float_as_int(void);
extern void script_op_ship_empty_c(void);
extern void script_op_ship_empty_pair(void);
extern void script_op_ship_empty_two_args(void);
extern void script_op_ship_empty_a(void);
extern void script_op_ship_empty_b(void);
extern void script_op_ship_view_figures(void);
extern void script_op_ship_route_selection_begin(void);
extern void script_op_ship_route_entries_allocate(void);
extern void script_op_ship_route_entry_init_state(void);
extern void script_op_ship_clock_pause(void);
extern void script_op_ship_clock_resume(void);
extern void script_op_ship_party_menu_enter(void);
extern void script_op_ship_place_enemy_action(void);
extern void script_op_ship_bind_camera_path_ships(void);
extern void script_op_ship_link_to_route(void);
extern void script_op_ship_copy_byte_pairs(void);
extern void script_op_ship_parameter_record(void);
extern void script_cmd_party_learn(void); /* the port's additions (script_flow.c) */
extern void script_cmd_object_shown(void);
extern void script_cmd_player_push(void);

typedef struct HandlerLayout {
    void (*handler)(void);
    const char *layout;
} HandlerLayout;

static const HandlerLayout handler_layouts[] = {
    {script_cmd_particle_request, "XX"},
    {script_cmd_wait_ticks, "X"},
    {script_cmd_register_payload, "#B"},
    {script_cmd_16_stub, "!"},
    {script_cmd_take_item, "X"},
    {script_cmd_add_item, "X"},
    {script_cmd_flag_toggle, "X"},
    {script_cmd_flag_clear, "X"},
    {script_cmd_flag_set, "X"},
    {script_cmd_end_tick, ""},
    {script_cmd_return, ""},
    {script_cmd_call, "J"},
    {script_cmd_goto, "J"},
    {script_cmd_set_route_float, "X"},
    {script_cmd_set_battle_setting, "X"},
    {script_cmd_set_indexed_byte, "X"},
    {script_cmd_switch, "XN(WJ)"},
    {script_cmd_if, "XJ"},
    {script_cmd_skip_to_marker, "#9"},
    {script_cmd_undefined, "!"},
    {script_cmd_wait_resource, "S"},
    {script_cmd_dispatch_resource, "S"},
    {script_cmd_release_transition, ""},
    {script_cmd_screen_transition, "XXXXXX"},
    {script_cmd_post_param_block, "XXXXXXXX"},
    {script_cmd_mv3_route, "XN(XXXXXXXXX)"},
    {script_cmd_post_tag25, "XXXXXXX"},
    {script_cmd_load_route_path, "XN(XXXXXXX)"},
    {script_cmd_post_type6_tag20, "XXXXXX"},
    {script_cmd_post_type6_tag1a, "XX"},
    {script_cmd_post_type6_tag19, "XXXXXXXXX"},
    {script_cmd_transition_fade, "X"},
    {script_cmd_transition_three_value, "XXX"},
    {script_cmd_streams_shutdown, ""},
    {script_cmd_release_playback, ""},
    {script_cmd_stop_sound_request, "X"},
    {script_cmd_sound_effect, "XXX"},
    {script_cmd_stop_sound_request_from3, "X"},
    {script_cmd_remove_linked_entry, "X"},
    {script_cmd_positional_sfx, "XXXXXXXXXX"},
    {script_cmd_panned_sfx, "XXXXXXXXXX"},
    {script_cmd_plain_sfx, "XXXXXXX"},
    {script_cmd_sound_effect_priority, "XXXX"},
    {script_cmd_dispatch_prefixed, "S"},
    {script_cmd_convert_duration, "X"},
    {script_cmd_music_request, "XXX"},
    {script_cmd_dispatch_bpms_bsms, "XS"},
    {script_cmd_jump_to_actor, "XXXXXXXXXXXXXXXXXXXX"},
    {script_cmd_route_path_tag17, "XN(XXXXXXXXX)"},
    {script_cmd_route_path_b, "XN(XXXXXXXXX)"},
    {script_cmd_route_path_c, "XN(XXXXXXXXX)"},
    {script_cmd_post_type6_tag12, "XXXX"},
    {script_cmd_post_type6_tag14, "XXXX"},
    {script_cmd_post_type6_tag13, "XXXX"},
    {script_cmd_post_type6_tag0b, "XXXXXXXX"},
    {script_cmd_post_type6_tag0a, "XXXXXXXX"},
    {script_cmd_parse_route_object, "XN(XXXXXXXXX)"},
    {script_cmd_route_path_tag6, "XN(XXXXXXXXX)"},
    {script_cmd_flag_from_skill, "XXX"},
    {script_cmd_post_type2_request, "X"},
    {script_cmd_load_pair_table, "N(XXX)"},
    {script_cmd_run_entity_callbacks, "N(X)"},
    {script_cmd_publish_warp_state, ""},
    {script_cmd_parent_off, "XX"},
    {script_cmd_spawn_on_actor, "XXXXXXXXX"},
    {script_cmd_set_explored_grid, "X"},
    {script_cmd_party_restore_mp, ""},
    {script_cmd_party_restore_hp, ""},
    {script_cmd_ship_restore_hp, ""},
    {script_cmd_wait_button, "XX"},
    {script_cmd_skip_operand, "X"},
    {script_cmd_owner_value_mode, "X"},
    {script_cmd_owner_value, "X"},
    {script_cmd_battle_route_transform, "XXXX"},
    {script_cmd_set_actor_draw_state, "X"},
    {script_cmd_get_item_count, "X"},
    {script_cmd_copy_actor_transform, "X"},
    {script_cmd_random_to_variable, "X"},
    {script_cmd_fade_colour_in, "XXXXX"},
    {script_cmd_fade_colour_out, "XXXXX"},
    {script_cmd_fade_grey_in, "X"},
    {script_cmd_fade_grey_out, "X"},
    {script_cmd_party_merge_saved, ""},
    {script_cmd_party_restore, ""},
    {script_cmd_party_remove_e3, "X"},
    {script_cmd_party_remove, "X"},
    {script_cmd_party_add, "X"},
    {script_cmd_apply_route_snapshot, ""},
    {script_cmd_ea_yield, ""},
    {script_cmd_route_transition_wait, ""},
    {script_cmd_2c_stub, "!"},
    {script_cmd_audio_stream_start, "X"},
    {script_cmd_request_stream, "XS"},
    {script_cmd_delete_bg_stub, "!"},
    {script_cmd_insert_bg_stub, "!"},
    {script_cmd_default_warp_load, ""},
    {script_cmd_collision_select_entry, "XX"},
    {script_cmd_wait_file, "S"},
    {script_cmd_release_file, "S"},
    {script_cmd_request_file_wait, "S"},
    {script_cmd_kill_stub, "!"},
    {script_cmd_request_battle, "XXXX"},
    {script_cmd_set_member_value, "XX"},
    {script_cmd_activate_members, "X"},
    {script_notify_record_actors, "X"},
    {script_cmd_queue_type9_tag2_flagged, "N(X)"},
    {script_cmd_queue_type9_tag1_flagged, "N(X)"},
    {script_cmd_queue_type9_tag2, "N(X)"},
    {script_cmd_queue_type9_tag1, "N(X)"},
    {script_cmd_fog_fade_value, "X"},
    {script_cmd_fade_layer_level, "X"},
    {script_cmd_fade_layer_enabled, "X"},
    {script_cmd_set_indexed_value_mode, "XXX"},
    {script_cmd_first_pair_value, "XX"},
    {script_cmd_second_pair_value, "XX"},
    {script_cmd_camera_track_select, "CXP(XXXXXXXXX)"},
    {script_cmd_camera_track2, "N(XXXXXXX)"},
    {script_cmd_camera_track1, "N(XXXX)"},
    {script_cmd_camera_track0, "N(XXXXXXXXX)"},
    {script_cmd_camera_record_set, "XXXXXXXXXX"},
    {script_cmd_camera_track2_set, "XXXXXXX"},
    {script_cmd_camera_track1_set, "XXXX"},
    {script_cmd_camera_track0_set, "XXXXXXXXX"},
    {script_cmd_fade_mode_off, ""},
    {script_cmd_fade_mode_on, "XXXXXXXXX"},
    {script_cmd_fade_layer_colour_and_level, "XXXXXXX"},
    {script_cmd_set_actors_value, "XN(X)"},
    {script_cmd_fade_to_black, "X"},
    {fn_8020170C, "X"},
    {script_cmd_queue_type6_tag27, "XX"},
    {script_cmd_queue_type7_tag2, "X"},
    {script_cmd_queue_type7_tag5, "X"},
    {script_cmd_queue_type7_tag3, "X"},
    {script_cmd_queue_type7_tag4, "XX"},
    {script_cmd_queue_type7_tag1, "XX"},
    {script_cmd_queue_type7_tag0, "XXX"},
    {script_cmd_camera_path_eased, "N(XXXXXXXX)"},
    {script_cmd_camera_path_build, "N(XXXXXXX)"},
    {script_cmd_camera_path_from_view, "N(XXXXXXX)"},
    {script_cmd_camera_path_targets, "N(XXXXXXX)"},
    {script_cmd_camera_effect_setup, "XXXXXXXX"},
    {script_cmd_camera_place_aim, "XXXXXX"},
    {script_cmd_camera_set_pose, "XXXXXX"},
    {script_cmd_camera_fov_eased, "XX"},
    {script_cmd_camera_fov, "X"},
    {script_cmd_camera_face_point, "XXXX"},
    {script_cmd_set_variable12, "X"},
    {script_cmd_camera_pull_back, "XX"},
    {script_cmd_camera_angles_eased, "XXXX"},
    {script_cmd_camera_effect_end, "X"},
    {script_cmd_camera_effect13, "XX"},
    {script_cmd_camera_effect1, "XXXX"},
    {script_cmd_camera_effect11, "XXXXXXX"},
    {script_cmd_camera_effect10, "@XXXXXXXXX"},
    {script_cmd_camera_effect9, "@X"},
    {script_cmd_camera_effect8, "@XXXXX"},
    {script_cmd_camera_effect7, "XX"},
    {script_cmd_camera_effect1_full_vector28, "XXXXXXX"},
    {script_cmd_camera_effect1_full_vector1c, "XXXXXXX"},
    {script_cmd_camera_effect6, "XXXXXXXXXXXX"},
    {script_cmd_camera_effect5, "XXXXXXX"},
    {script_cmd_camera_effect4, "XXXXXXXXXX"},
    {script_cmd_camera_effect3_delayed, "XXXXXXXXX"},
    {script_cmd_camera_effect2, "XXX"},
    {script_cmd_camera_effect1_vector28, "XXXX"},
    {script_cmd_camera_effect1_vector1c, "XXXX"},
    {script_cmd_camera_pose_from_live, ""},
    {script_cmd_camera_end, ""},
    {script_cmd_camera_selector_idle, ""},
    {script_cmd_warp_request_stage, "S"},
    {script_cmd_start_object_done, "S"},
    {script_cmd_set_route_destination, "XXX"},
    {script_cmd_destroy_kind5_tasks, "N(X)"},
    {script_cmd_reset_routes, "N(X)"},
    {script_cmd_create_objects_tag0f, "#A"},
    {script_cmd_create_event_object, "X"},
    {script_cmd_player_change, "X"},
    {script_cmd_post_object_tag1b, "XXXXX"},
    {script_cmd_post_object_tag08, "XX"},
    {script_cmd_post_object_tag05, "XXXXXXXX"},
    {script_cmd_post_object_tag04, "XXXXXXXX"},
    {script_cmd_post_object_tag2d, "XX"},
    {script_cmd_post_object_tag03, "XX"},
    {script_cmd_post_object_tag11, "X"},
    {script_cmd_create_slot_object, "X"},
    {script_cmd_change_parts, "XXX"},
    {script_cmd_text_change, "XX"},
    {script_cmd_cwait, "XX"},
    {script_cmd_create_objects_tag1e, "#A"},
    {script_cmd_create_objects_tag1d, "#A"},
    {script_cmd_post_object_tag22, "XXXXXXX"},
    {script_cmd_post_object_tag2a, "XXX"},
    {script_cmd_post_object_tag29, "XXXXXX"},
    {script_cmd_post_object_tag23, "XXXXX"},
    {script_cmd_post_object_tag2c, "X"},
    {script_cmd_post_object_tag2b, "XX"},
    {script_cmd_route_command_kind1, "XXXXX"},
    {script_cmd_route_command_kind2, "XXXXXXX"},
    {script_cmd_variable12_from_query, ""},
    {script_cmd_message_payload, "XRX"},
    {script_cmd_message_offset, "XT"},
    {script_handler_stub_zero, "!"},
    {script_cmd_print_mes, "RX"},
    {script_cmd_print_text, "T"},
    {script_cmd_message_panel_slide, "XR"},
    {script_cmd_sennin, ""},
    {script_cmd_statistics_message, "X"},
    {script_cmd_ec_vector_and_bytes, "XXXXXX"},
    {script_cmd_select_ship_map, "X"},
    {script_cmd_battle_setup_select, "X"},
    {script_cmd_recruit_crew, "X"},
    {script_cmd_selection_screen_open, "X"},
    {script_cmd_sailing_panel_hide, "X"},
    {script_cmd_sailing_panel_show, "X"},
    {script_cmd_flight_panels_hide, "X"},
    {script_cmd_flight_panels_show, "X"},
    {script_cmd_sound_fade_volume, "XXX"},
    {script_cmd_grant_pickup, "XX"},
    {script_cmd_treasure, "X"},
    {script_cmd_award_fixed_item, "XX"},
    {script_cmd_reset_actor_poses, "N(X)"},
    {script_cmd_set_warp_entry_ids, "XX"},
    {script_cmd_create_type8_tag3, "XN(X)"},
    {script_cmd_create_type8_tag2, "XN(X)"},
    {script_cmd_create_type8_tag1, "XN(X)"},
    {script_cmd_create_type8_tag0, "XN(X)"},
    {script_cmd_hakken, "XXXXXXXXXXXXX"},
    {script_op_ship_float_command, "N(X)"},
    {script_op_ship_party_menu_drop_list, ""},
    {script_op_refresh_party_row, ""},
    {script_op_ship_state_pair, "XX"},
    {script_op_ship_auto_camera, "XXXXXXXXXXXXXX"},
    {script_op_ship_association, "XXXXXXX"},
    {script_op_ship_basic_camera, "XXXXXXXXXXXXXXXXXXXXXXXXX"},
    {script_op_ship_camera_table, "XXXXXXXXXXXXXXXXXXXXXXXXX"},
    {script_op_ship_route_warp_to_name, "S"},
    {script_op_warp_me099a, ""},
    {script_op_ship_route_warp_start, "S"},
    {script_op_ship_scene_controller_clear_flag, ""},
    {script_op_ship_scene_controller_set_flag, ""},
    {script_op_ship_store_float_as_int, ""},
    {script_op_ship_empty_c, "X"},
    {script_op_ship_empty_pair, "XX"},
    {script_op_ship_empty_two_args, "XX"},
    {script_op_ship_empty_a, "X"},
    {script_op_ship_empty_b, "X"},
    {script_op_ship_view_figures, "X"},
    {script_op_ship_route_selection_begin, "X"},
    {script_op_ship_route_entries_allocate, "X"},
    {script_op_ship_route_entry_init_state, "X"},
    {script_op_ship_clock_pause, ""},
    {script_op_ship_clock_resume, ""},
    {script_op_ship_party_menu_enter, ""},
    {script_op_ship_place_enemy_action, "XXXXX"},
    {script_op_ship_bind_camera_path_ships, "XX"},
    {script_op_ship_link_to_route, "XX"},
    {script_op_ship_copy_byte_pairs, "XXXXXXXXXXXXXXXXX"},
    {script_op_ship_parameter_record, "XXXXXXXXXXXXXXXXXXX"},
    {script_cmd_party_learn, "XX"},
    {script_cmd_object_shown, "XX"},
    {script_cmd_player_push, "XXXXXXX"},
};

/* script_opcode_table on the host: {flags, kind, handler} with a host function pointer
 * (config/retail_data.json). */
typedef struct ScriptDescriptor {
    int32_t flags;
    uint16_t kind;
    uint16_t pad;
    void (*handler)(void);
} ScriptDescriptor;
extern const ScriptDescriptor script_opcode_table[];

/* The port's own opcodes, from RETAIL_OPCODE_COUNT on (script_data.h): flags 1 and kind 0, as
 * add_item's (opcode 0x14 on the USA disc), so the script goes on in the same tick. */
static const ScriptDescriptor port_opcodes[OPCODE_COUNT - RETAIL_OPCODE_COUNT] = {
    {1, 0, 0, script_cmd_party_learn},
    {1, 0, 0, script_cmd_object_shown},
    {1, 0, 0, script_cmd_player_push},
};

const void *skies_script_descriptor(unsigned int opcode) {
    if (opcode < RETAIL_OPCODE_COUNT) {
        return &script_opcode_table[opcode];
    }
    if (opcode < OPCODE_COUNT) {
        return &port_opcodes[opcode - RETAIL_OPCODE_COUNT];
    }
    return NULL;
}

static const ScriptDescriptor *descriptor(uint32_t opcode) {
    return (const ScriptDescriptor *)skies_script_descriptor(opcode);
}

/* The layout of `opcode`'s handler, or NULL for a handler with no known layout. */
static const char *layout_of(uint32_t opcode) {
    static const char *cache[OPCODE_COUNT];
    static unsigned char cached[OPCODE_COUNT];
    size_t i;

    if (!cached[opcode]) {
        cached[opcode] = 1;
        for (i = 0; i < sizeof(handler_layouts) / sizeof(handler_layouts[0]); i++) {
            if (handler_layouts[i].handler == descriptor(opcode)->handler) {
                cache[opcode] = handler_layouts[i].layout;
                break;
            }
        }
    }
    return cache[opcode];
}

/* The expression words script_eval_expression takes alone: FLT_MAX, FLT_MIN and the two integer
 * sentinels. */
static int single_word_expression(uint32_t value) {
    return value == 0x7F7FFFFFu || value == 0x00800000u || value == 0x7FFFFFFFu || value == 0x7FFFFFFEu;
}

static uint32_t swap32(uint32_t value) {
    return value >> 24 | (value >> 8 & 0xFF00u) | (value << 8 & 0xFF0000u) | value << 24;
}

/* --------------------------------------------------------------------------- */
/* The file being converted */

typedef struct Script {
    uint8_t *data;
    uint32_t length;
    uint32_t body;     /* the body's offset in the file */
    uint8_t *done;     /* one bit per word: in host order */
    uint8_t *visited;  /* one bit per word: an instruction decoded from here */
    uint32_t *work;    /* instruction offsets still to decode */
    uint32_t pending;
    uint32_t capacity;
    unsigned problems;
    uint32_t words;    /* words converted */
    uint8_t *seen;     /* NULL, or one bit per opcode decoded (classify_entries) */
} Script;

static SKIES_NORETURN void malformed(const Script *s, const char *what, uint32_t offset, uint32_t value) {
    skies_log(SKIES_LOG_FATAL, MODULE, "script file %p: %s at +0x%X (0x%X); the script cannot run", (void *)s->data,
              what, offset, value);
    skies_exit(1);
}

/* A flow that cannot go on: logged (the first few per file), and the flow ends there. */
static uint32_t stop(Script *s, const char *what, uint32_t offset, uint32_t value) {
    if (s->problems++ < REPORTED) {
        skies_log(SKIES_LOG_WARNING, MODULE, "script file %p: %s at +0x%X (0x%X); the flow is not followed past it",
                  (void *)s->data, what, offset, value);
    }
    return 0;
}

static int bit(const uint8_t *bits, uint32_t offset) { return (bits[offset >> 5] >> (offset >> 2 & 7)) & 1; }

static void set_bit(uint8_t *bits, uint32_t offset) { bits[offset >> 5] |= (uint8_t)(1u << (offset >> 2 & 7)); }

/* Whether a whole word at `offset` lies in the file. */
static int fits(const Script *s, uint32_t offset) {
    return (offset & 3) == 0 && offset <= s->length && s->length - offset >= 4;
}

/* The word at `offset` (which fits) as the console reads it, without converting it. */
static uint32_t peek(const Script *s, uint32_t offset) {
    uint32_t value;
    memcpy(&value, s->data + offset, sizeof(value));
    return bit(s->done, offset) ? value : swap32(value);
}

/* Converts the word at `offset` (which fits) unless it already is; returns its value. */
static uint32_t take(Script *s, uint32_t offset) {
    uint32_t value;
    memcpy(&value, s->data + offset, sizeof(value));
    if (!bit(s->done, offset)) {
        value = swap32(value);
        memcpy(s->data + offset, &value, sizeof(value));
        set_bit(s->done, offset);
        s->words++;
    }
    return value;
}

static void push(Script *s, uint32_t offset) {
    if (s->pending == s->capacity) {
        uint32_t capacity = s->capacity != 0 ? s->capacity * 2 : 256;
        uint32_t *work = realloc(s->work, capacity * sizeof(*work));
        if (work == NULL) {
            skies_log(SKIES_LOG_FATAL, MODULE, "no memory to convert a script file");
            skies_exit(1);
        }
        s->work = work;
        s->capacity = capacity;
    }
    s->work[s->pending++] = offset;
}

/* `base` plus a 32-bit offset, wrapping as the console's address arithmetic does. */
static uint32_t at(uint32_t base, uint32_t offset) { return (uint32_t)(base + offset); }

/* --------------------------------------------------------------------------- */
/* Instructions */

/* Steps over the expression at `offset` as script_eval_expression reads it; 0 if it runs out of
 * the file. */
static uint32_t expression(Script *s, uint32_t offset) {
    uint32_t token;

    if (!fits(s, offset)) {
        return stop(s, "expression past the end of the file", offset, 0);
    }
    if (single_word_expression(take(s, offset))) {
        return offset + 4;
    }
    for (;;) {
        if (!fits(s, offset)) {
            return stop(s, "expression without its 0x1D token", offset, 0);
        }
        token = take(s, offset);
        if (token == END_TOKEN) {
            return offset + 4;
        }
        if (token >= 0x04000000u && token < 0x08000000u) {
            offset += 4; /* a raw f32 follows */
            if (!fits(s, offset)) {
                return stop(s, "expression past the end of the file", offset, token);
            }
            take(s, offset);
        }
        offset += 4;
    }
}

/* A relative offset of a string or message text: the word is converted; the bytes it
 * names stay as they are. */
static uint32_t text_offset(Script *s, uint32_t offset, int masked) {
    uint32_t value = take(s, offset);
    uint32_t target = at(offset, masked ? value & ~3u : value);

    if (target >= s->length) {
        stop(s, "string offset outside the file", offset, value);
        return offset + 4;
    }
    return offset + 4;
}

/* A message frame offset (opcodes 0x90, 0x9B, 0x109): the handlers test the frame's
 * first word against 9 and step over its words to the 0x1D word. Frames are entries
 * too, so their flows convert them already; this covers one that is not. */
static uint32_t frame_offset(Script *s, uint32_t offset) {
    uint32_t value = take(s, offset);
    uint32_t frame = at(offset, value & ~3u);

    text_offset(s, offset, 1);
    if (fits(s, frame) && peek(s, frame) == 9) {
        while (fits(s, frame) && take(s, frame) != END_TOKEN) {
            frame += 4;
        }
    }
    return offset + 4;
}

static uint32_t jump(Script *s, uint32_t offset, uint32_t opcode) {
    uint32_t value = take(s, offset);
    uint32_t target;

    if (opcode == 0xA && value > 0x10000u && value < 0xFFFF0000u) {
        value = swap32(value); /* script_cmd_goto's in-place swap, which the game still makes */
    }
    target = at(offset, value & ~3u);
    if (target < s->body || !fits(s, target)) {
        stop(s, "jump outside the script body", offset, value);
    } else {
        push(s, target);
    }
    return offset + 4;
}

/* The end of the group that starts after `layout`'s '(' (layouts nest one deep). */
static const char *group_end(const char *layout) {
    while (*layout != ')') {
        layout++;
    }
    return layout;
}

/* Steps over the operands of `layout` up to its end or a ')'; 0 on a problem. */
static uint32_t operands(Script *s, uint32_t offset, const char *layout, uint32_t opcode) {
    uint32_t count = 0;
    uint32_t i;

    for (; *layout != '\0' && *layout != ')'; layout++) {
        switch (*layout) {
        case 'X':
            offset = expression(s, offset);
            break;
        case 'W':
        case 'J':
        case 'S':
        case 'T':
        case 'R':
        case 'C':
        case 'N':
            if (!fits(s, offset)) {
                return stop(s, "operand past the end of the file", offset, opcode);
            }
            if (*layout == 'J') {
                offset = jump(s, offset, opcode);
            } else if (*layout == 'S' || *layout == 'T') {
                offset = text_offset(s, offset, 0);
            } else if (*layout == 'R') {
                offset = frame_offset(s, offset);
            } else {
                count = take(s, offset);
                offset += 4;
            }
            if (*layout != 'N') {
                break;
            }
            layout++; /* to the '(' */
            /* fall through */
        case 'P':
            if (*layout == 'P') {
                layout++;
            }
            if (count > (s->length - offset) / 4) {
                return stop(s, "count larger than the file", offset - 4, count);
            }
            for (i = 0; i < count && offset != 0; i++) {
                offset = operands(s, offset, layout + 1, opcode);
            }
            layout = group_end(layout + 1);
            break;
        default:
            break;
        }
        if (offset == 0) {
            return 0;
        }
    }
    return offset;
}

/* Whether the word at `offset` is an opcode word (or the marker), as script_command_parse would
 * take it. */
static int opcode_word(const Script *s, uint32_t offset) {
    uint32_t value;

    if (!fits(s, offset)) {
        return 0;
    }
    value = peek(s, offset);
    if (value == MARKER) {
        return 1;
    }
    if (value > 0x10000u) {
        value = swap32(value);
    }
    return value < OPCODE_COUNT;
}

/* Decodes the instruction at `offset`, converting its words; returns the offset after
 * it and sets `*falls` when control can go on there. 0 on a problem. */
static uint32_t instruction(Script *s, uint32_t offset, int *falls) {
    const char *layout;
    uint32_t opcode;
    uint32_t start;
    uint32_t count;
    uint32_t end;
    int inner;

    *falls = 0;
    opcode = take(s, offset);
    if (opcode == MARKER) {
        offset += 4;
        if (!fits(s, offset)) {
            return stop(s, "marker at the end of the file", offset - 4, opcode);
        }
        opcode = take(s, offset);
    }
    if (opcode > 0x10000u) {
        opcode = swap32(opcode); /* script_command_parse swaps it in place when it gets here */
    }
    if (opcode >= OPCODE_COUNT) {
        return stop(s, "not an opcode", offset, opcode);
    }
    layout = layout_of(opcode);
    if (layout == NULL) {
        return stop(s, "opcode whose handler has no known layout", offset, opcode);
    }
    if (s->seen != NULL) {
        s->seen[opcode >> 3] |= (uint8_t)(1u << (opcode & 7));
    }
    start = offset + 4;
    if (layout[0] == '!') {
        return offset + 4; /* the handler never moves the cursor on */
    }
    if (layout[0] == '@') {
        start = offset;
        layout++;
    }
    if (strcmp(layout, "#9") == 0) {
        for (end = start; fits(s, end) && take(s, end) != END_TOKEN; end += 4) {
        }
        if (!fits(s, end)) {
            return stop(s, "opcode 9 without its 0x1D word", offset, 0);
        }
        end += 4;
        *falls = opcode_word(s, end); /* otherwise a message string follows */
        return end;
    }
    if (strcmp(layout, "#A") == 0) {
        end = expression(s, start);
        if (end == 0 || !fits(s, end)) {
            return stop(s, "broadcast count past the end of the file", offset, opcode);
        }
        count = take(s, end);
        end += 4;
        if (count == 0x10000u) {
            return end; /* the broadcast path leaves the cursor at the opcode */
        }
        if (count > (s->length - end) / 4) {
            return stop(s, "count larger than the file", end - 4, count);
        }
        for (; count != 0 && end != 0; count--) {
            end = expression(s, end);
        }
        *falls = end != 0;
        return end;
    }
    if (strcmp(layout, "#B") == 0) {
        end = expression(s, start);
        if (end == 0 || !fits(s, end)) {
            return stop(s, "payload size past the end of the file", offset, opcode);
        }
        count = take(s, end);
        if (count > s->length - end - 4) {
            return stop(s, "payload larger than the file", end, count);
        }
        start = end + 4;
        end += ((count >> 2) + 1) << 2; /* script_cmd_register_payload's step, from the size word */
        if (count >= 4) {
            uint32_t payload = instruction(s, start, &inner);
            if (payload > end) {
                return stop(s, "payload instruction longer than its payload", start, count);
            }
        }
        *falls = 1;
        return end;
    }
    end = operands(s, start, layout, opcode);
    *falls = end != 0 && opcode != 0xA && opcode != 0xC; /* goto and return */
    return end;
}

/* Decodes every flow from `entry` on. */
static void follow(Script *s, uint32_t entry) {
    uint32_t offset;
    int falls;

    push(s, entry);
    while (s->pending != 0) {
        offset = s->work[--s->pending];
        while (fits(s, offset) && !bit(s->visited, offset)) {
            set_bit(s->visited, offset);
            offset = instruction(s, offset, &falls);
            if (offset == 0 || !falls) {
                break;
            }
        }
    }
}

/* --------------------------------------------------------------------------- */
/* Door entries (--quick-doors) */

/*
 * --quick-doors (src/features/quickmove) fast-forwards a door or an exit the player
 * starts. The script says what an entry can do: for each numbered entry ("M%05d", the
 * ones script_entry_select_number starts when the player presses A at an object or walks
 * into an exit), whether some instruction reachable from it swings a door
 * (post_type6_tag14, script_cmd_animate_volumes on the door's object), changes the stage
 * (warp_request_stage) or shows a message (an instruction whose operands name message
 * text or a message frame: the layouts with T or R, which are say, ask, print_text and
 * the message panels). Each converted file's numbered entries are classified once, after
 * its conversion, by decoding every flow from each entry again (the words are in host
 * order by then, so nothing is converted twice). Every branch counts: a door that may say
 * it is locked swings a door and shows a message.
 */
typedef struct EntryKind {
    uint32_t number;
    uint8_t kind; /* SKIES_SCRIPT_ENTRY_* bits */
} EntryKind;

static EntryKind *entry_kinds;
static uint32_t entry_kind_count;

extern void script_cmd_post_type6_tag14(void);
extern void script_cmd_warp_request_stage(void);

static int seen_opcode(const uint8_t *seen, uint32_t opcode) { return (seen[opcode >> 3] >> (opcode & 7)) & 1; }

/* The number of an entry named "M" and five digits, or -1. */
static long entry_number(const uint8_t *name) {
    long number = 0;
    int i;

    if (name[0] != 'M' || name[6] != '\0') {
        return -1;
    }
    for (i = 1; i <= 5; i++) {
        if (name[i] < '0' || name[i] > '9') {
            return -1;
        }
        number = number * 10 + (name[i] - '0');
    }
    return number;
}

static void classify_entries(uint8_t *file, uint32_t length, uint32_t body, uint32_t count) {
    Script r;
    uint8_t seen[(OPCODE_COUNT + 7) / 8];
    uint32_t bits = length / 32 + 1;
    uint32_t i;
    uint32_t op;
    uint32_t doors = 0;
    uint32_t warps = 0;

    free(entry_kinds);
    entry_kinds = NULL;
    entry_kind_count = 0;
    memset(&r, 0, sizeof(r));
    r.data = file;
    r.length = length;
    r.body = body;
    r.problems = REPORTED; /* the conversion has logged them */
    r.done = malloc(bits);
    r.visited = malloc(bits);
    entry_kinds = calloc(count != 0 ? count : 1, sizeof(*entry_kinds));
    if (r.done == NULL || r.visited == NULL || entry_kinds == NULL) {
        free(r.done);
        free(r.visited);
        free(entry_kinds);
        entry_kinds = NULL;
        return;
    }
    memset(r.done, 0xFF, bits); /* every word is in host order: take() reads, never swaps */
    r.seen = seen;

    for (i = 0; i < count; i++) {
        const uint8_t *name = file + HEADER_SIZE + i * ENTRY_SIZE + 4;
        uint32_t offset = peek(&r, HEADER_SIZE + i * ENTRY_SIZE) & ~3u;
        uint32_t entry = at(body, offset);
        long number = entry_number(name);
        int message = 0;
        int door;
        int warp;

        if (number < 0 || offset >= length - body || !fits(&r, entry)) {
            continue;
        }
        memset(r.visited, 0, bits);
        memset(seen, 0, sizeof(seen));
        r.pending = 0;
        follow(&r, entry);
        door = warp = 0;
        for (op = 0; op < OPCODE_COUNT; op++) {
            const char *layout;
            if (!seen_opcode(seen, op)) {
                continue;
            }
            layout = layout_of(op);
            if (layout != NULL && (strchr(layout, 'T') != NULL || strchr(layout, 'R') != NULL)) {
                message = 1;
            }
            if (descriptor(op)->handler == script_cmd_warp_request_stage) {
                warp = 1;
            }
            if (descriptor(op)->handler == script_cmd_post_type6_tag14) {
                door = 1;
            }
        }
        entry_kinds[entry_kind_count].number = (uint32_t)number;
        entry_kinds[entry_kind_count].kind = (uint8_t)((door ? SKIES_SCRIPT_ENTRY_DOOR : 0) |
                                                       (warp ? SKIES_SCRIPT_ENTRY_EXIT : 0) |
                                                       (message ? SKIES_SCRIPT_ENTRY_MESSAGE : 0));
        doors += door;
        warps += warp;
        entry_kind_count++;
    }
    free(r.work);
    free(r.visited);
    free(r.done);
    skies_log(SKIES_LOG_DEBUG, MODULE, "script file %p: %u numbered entries, %u swing a door, %u change the stage",
              (void *)file, entry_kind_count, doors, warps);
}

int skies_script_entry_kind(unsigned int number) {
    uint32_t i;

    for (i = 0; i < entry_kind_count; i++) {
        if (entry_kinds[i].number == number) {
            return entry_kinds[i].kind;
        }
    }
    return 0;
}

/* --------------------------------------------------------------------------- */
/* Files already converted */

/*
 * The loader converts each file once, right after its read, and tells this file when
 * it frees the staging block; a second call for the same block in between would swap
 * everything back. Each conversion is recorded (the block, its length and its first
 * bytes as converted) until it is released, and a call for a recorded block whose
 * bytes still match is skipped.
 */
#define RECORDS 4
#define PREFIX 0x40

typedef struct Converted {
    const void *file;
    uint32_t length;
    uint8_t prefix[PREFIX];
} Converted;

static Converted converted[RECORDS];
static unsigned next_record;

static uint32_t prefix_length(uint32_t length) { return length < PREFIX ? length : PREFIX; }

static int already_converted(const void *file, uint32_t length) {
    unsigned i;
    for (i = 0; i < RECORDS; i++) {
        if (converted[i].file == file && converted[i].length == length &&
            memcmp(converted[i].prefix, file, prefix_length(length)) == 0) {
            return 1;
        }
    }
    return 0;
}

static void remember(const void *file, uint32_t length) {
    Converted *record = &converted[next_record];

    next_record = (next_record + 1) % RECORDS;
    record->file = file;
    record->length = length;
    memcpy(record->prefix, file, prefix_length(length));
}

void skies_script_file_released(void *file) {
    unsigned i;
    for (i = 0; i < RECORDS; i++) {
        if (converted[i].file == file) {
            converted[i].file = NULL;
        }
    }
}

/* --------------------------------------------------------------------------- */

int skies_script_file_to_host(void *file, unsigned int length) {
    Script s;
    uint32_t count;
    uint32_t i;
    uint32_t bits;

    if (file == NULL || length < HEADER_SIZE) {
        skies_log(SKIES_LOG_FATAL, MODULE, "script file %p of 0x%X bytes is too short", file, length);
        skies_exit(1);
    }
    if (already_converted(file, length)) {
        skies_log(SKIES_LOG_WARNING, MODULE, "script file %p is already in host order; left as it is", file);
        return 0;
    }
    memset(&s, 0, sizeof(s));
    s.data = file;
    s.length = length;
    bits = length / 32 + 1;
    s.done = calloc(bits, 1);
    s.visited = calloc(bits, 1);
    if (s.done == NULL || s.visited == NULL) {
        skies_log(SKIES_LOG_FATAL, MODULE, "no memory to convert a script file of 0x%X bytes", length);
        skies_exit(1);
    }

    /* The header's count and the entry table must fit; the loader copies them. */
    count = peek(&s, 0x8);
    if (count > (length - HEADER_SIZE) / ENTRY_SIZE) {
        malformed(&s, "entry table larger than the file", 0x8, count);
    }
    s.body = HEADER_SIZE + count * ENTRY_SIZE;
    take(&s, 0x8);
    for (i = 0; i < count; i++) {
        take(&s, HEADER_SIZE + i * ENTRY_SIZE);
    }

    /* Every entry starts a flow (code, or an opcode-9 message frame). */
    for (i = 0; i < count; i++) {
        uint32_t offset = peek(&s, HEADER_SIZE + i * ENTRY_SIZE) & ~3u;
        uint32_t entry = at(s.body, offset);

        if (offset >= length - s.body || !fits(&s, entry)) {
            stop(&s, "entry outside the script body", HEADER_SIZE + i * ENTRY_SIZE, offset);
            continue;
        }
        follow(&s, entry);
    }

    if (s.problems > REPORTED) {
        skies_log(SKIES_LOG_WARNING, MODULE, "script file %p: %u flow problems in all", file, s.problems);
    }
    skies_log(SKIES_LOG_DEBUG, MODULE, "script file %p: %u entries, %u code words in host order", file, count,
              s.words);
    free(s.work);
    free(s.visited);
    free(s.done);
    classify_entries(file, length, s.body, count);
    remember(file, length);
    return 1;
}

/* Save states (src/features/savestate): the blocks already converted, and what each entry of
 * the field script does. */
void skies_state_script_data(SkiesState *state) {
    SKIES_STATE_VALUE(state, converted);
    SKIES_STATE_VALUE(state, next_record);
    SKIES_STATE_VALUE(state, entry_kind_count);
    if (skies_state_loading(state)) {
        free(entry_kinds);
        entry_kinds = calloc(entry_kind_count != 0 ? entry_kind_count : 1, sizeof(*entry_kinds));
    }
    skies_state_bytes(state, "entry kinds", entry_kinds, entry_kind_count * sizeof(*entry_kinds));
}
