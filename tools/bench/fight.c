/*
 * fight.c: any of the pagoda's fights through the battle's own code: its intro and loaders, its actors' tasks, its
 * phases 3 to 5 and its command tasks, drawn by its own renderer on the pagoda's own stage. What the disc's program
 * holds and no fork may (strings, tables of functions) is written here by meaning, from the code that reads it.
 *
 *   mode=fight scripts=<folder with mods/> do=<slot>:<what>:<value>:<target>,... out=<name> shots=0,20,...
 *     what: see start_action and docs/offline-bench.md. free=1 eyex=... for a camera of one's own.
 */
#include "harness.h"
#include <unistd.h>
#include "task.h"
#include <dolphin/dvd.h>
#include "battle_camera.h"
#include "battle_command.h"
#include "battle_data.h"
#include "battle_globals.h"
#include "battle_object.h"
#include "battle_resource.h"
#include "battle_setup.h"
#include "battle_slot.h"
#include "enemy_move.h"
#include "model_parts.h"

extern BattleCameraGlobals battle_camera_globals;
extern BattleGlobals battle_state;
extern BattleSetup battle_setup;
extern BattleSlotMotion battle_slots[];
extern BattleCommandRecord battle_command_records[];
extern SkiesBattleMember *battle_members[];
extern SkiesTask *battle_character_tasks[], *battle_piece_tasks[];
extern EnemyMove enemy_moves[];
extern s16 battle_slot_characters[];
extern s8 acting_battle_slot, battle_turn_order[], battle_turn_index;
extern s32 current_battle_phase, current_battle_phase_step;
extern int main_mode;
extern s32 battle_mode_state;
extern u32 battle_slot_wait_bits, battle_turn_wait_bits, battle_step_wait_bits;
extern struct {
    int identifier;
    int mask;
} battle_resource_draw_masks[];

typedef struct Command {
    s16 index, group;
    char pad[0x24];
    void *start;
} Command;
extern Command effect_commands_group3[];
extern void *battle_kind_task_callbacks[], *battle_effect_handlers[], *battle_action_handlers[],
    *battle_phase_handlers[];

/* ---- by meaning: the handlers ---- */
#define F(name) extern void name(void)
F(battle_enemy_character_frame_task);
F(battle_enemy_character_task);
F(battle_party_character_acting_task);
F(battle_party_character_task);
F(battle_actor_arrival_departure_phases);
F(battle_actor_departure_phases);
F(battle_command_putmodel_minus_start);
F(battle_command_start_camera_path_effect);
F(battle_command_texscreen_start);
F(battle_command_point_light_start);
F(battle_command_stage_light_start);
F(battle_command_stage_fade_start);
F(battle_command_chara_color_start);
F(battle_command_allhit_start);
F(battle_command_se_request_start);
F(battle_command_set_command_start);
F(battle_command_chara_fade_start);
F(battle_command_call_chara_start);
F(battle_command_system_camera_start);
F(battle_effect_damage_member);
F(battle_effect_handler_kind_31_32);
F(battle_effect_handler_noop);
F(battle_action_damage);
F(battle_action_resolve_power);
F(battle_phase_start_acting_slot);
F(battle_phase_wait);
F(battle_phase_after_action);

extern char battle_resource_name_format[], battle_resource_id_format[], battle_character_loader_prefix[],
    battle_loader_prefix_format[], battle_character_loader_format[], battle_row_flag_masks[],
    battle_chara_file_format[], battle_character_attach_records_format[], battle_character_name_suffix[],
    battle_model_path_start[], battle_queue_character_models_format[], battle_register_character_models_format[],
    battle_character_read_files_ahead_format[], battle_model_archive_name[], battle_model_load_by_path_format[],
    battle_crew_archive_format[], battle_action_archive_format[], battle_action_archive_plain_format[];
extern u8 chunk_header_magic_a[], chunk_header_magic_b[];
extern s16 battle_reaction_modes[];

void harness_fight_tables(void) {
    battle_kind_task_callbacks[3] =
        battle_enemy_character_frame_task; /* numbers of my own: the disc's are the disc's */
    battle_kind_task_callbacks[8] = battle_party_character_acting_task;
    battle_kind_task_callbacks[9] = battle_enemy_character_task;
    battle_kind_task_callbacks[10] = battle_party_character_task;
    {
        extern void battle_character_handler_bootstrap_draw_a(void),
            battle_character_handler_bootstrap_draw_b(void); /* the two counters */
        battle_kind_task_callbacks[11] = battle_character_handler_bootstrap_draw_a;
        battle_kind_task_callbacks[12] = battle_character_handler_bootstrap_draw_b;
    }
    battle_kind_task_callbacks[13] = battle_actor_arrival_departure_phases;
    battle_kind_task_callbacks[14] = battle_actor_departure_phases;
}

static void put(int id, void *start) {
    effect_commands_group3[id].index = (s16)id;
    effect_commands_group3[id].group = 3;
    effect_commands_group3[id].start = start;
}

/* ---- the pieces of battle code the harness calls ---- */
extern void game_reset_every_system(void), view_set_near_far(f32, f32), battle_resource_tables_reset(void),
    battle_field_state_reset(void), battle_start_reset_subsystems(void), battle_stage_load_and_init_states(void),
    battle_board_build_collision_grid(void), battle_board_create_grid_piece(int), battle_main_create_task(void),
    battle_frame_run_tasks(void), battle_frame_end(void), battle_camera_apply_body(void),
    battle_field_bootstrap_state_reset(void), battle_two_pass_reset(void), draw_context_reset_stacks(void),
    battle_member_init_enemy(SkiesBattleMember *, void *);
extern void direction_angles_from_a_to_b(void *, void *, void *);
extern void arena_allocate_filled(void **out, u32 size, int fill);
extern void *arena_allocate_tracked(u32 size);
extern void frame_begin(void), frame_end(const char *picture);
extern void *task_layer4;
extern SkiesTask *task_set_task(void *layer, void (*callback)(void *));
extern void harness_stage_names(void);

/* damage.std and common.std come from the console's second memory, which is empty here: from the files. */
extern void *battle_resource_unpack_table(void *old, void *entries, void *owner, void *resource);
extern void *battle_match_build_tree(void *entries);
extern int skies_battle_std_to_host(void *file, unsigned int length);
static void *std_file(const char *path) {
    DVDFileInfo info;
    void *block;
    u32 length;
    if (!DVDOpen(path, &info)) {
        fprintf(stderr, "no %s\n", path);
        _exit(2);
    }
    length = (info.length + 31) & ~31u;
    block = arena_allocate_list0(length);
    DVDReadPrio(&info, block, (s32)length, 0, 2);
    skies_battle_std_to_host(block, info.length);
    DVDClose(&info);
    return block;
}
void __wrap_battle_resource_load_common_tables(void) {
    char *file = std_file("/bchara/damage.std");
    battle_state.damage_entries = GUEST(battle_resource_unpack_table(0, file + 0x10, file, file));
    battle_state.damage_match_tree = GUEST(battle_match_build_tree(HOST(battle_state.damage_entries)));
    file = std_file("/bchara/common.std");
    battle_state.common_entries = GUEST(battle_resource_unpack_table(0, file + 0x10, file, file));
    battle_state.common_match_tree = GUEST(battle_match_build_tree(HOST(battle_state.common_entries)));
}

static int listed(const char *list, int frame) {
    while (list != NULL && *list != 0) {
        int from = 0, to = 0, step = 1;
        if (strchr(list, '-') != NULL && sscanf(list, "%d-%d/%d", &from, &to, &step) >= 2) {
            if (frame >= from && frame <= to && (frame - from) % step == 0)
                return 1;
        } else if (atoi(list) == frame)
            return 1;
        list = strchr(list, ',');
        list = list != NULL ? list + 1 : NULL;
    }
    return 0;
}

static SkiesEnemyConfig *gold_config;
static int real_fight; /* events= with do=: the twins' records are the mod's own, through the game's loading */
extern void *__real_battle_enemy_config_lookup(int index);
extern int __real_battle_enemy_slot_fallen(int slot);
void *__wrap_battle_enemy_config_lookup(int index) {
    fprintf(stderr, "config of %d asked\n", index);
    return real_fight ? __real_battle_enemy_config_lookup(index) : gold_config;
}

/* the event row's summons_fill_fallen = true */
int __wrap_battle_enemy_slot_fallen(int slot) {
    if (real_fight)
        return __real_battle_enemy_slot_fallen(slot);
    return battle_members[slot] != 0 && ((SkiesTask **)&battle_piece_tasks)[slot] == 0 &&
           battle_slot_characters[slot] == -2;
}

static void member(int slot, int kind, int hp, int wide, int cell_x, int cell_y, int facing) {
    SkiesEnemyConfig *config;
    arena_allocate_filled((void **)&config, sizeof *config, 0);
    config->hp_24 = hp;
    config->width_15 = config->height_16 = (u8)wide;
    config->scale_28 = 1.0f;
    if (kind == 428)
        gold_config = config;
    config->flags_1A = 0x865;
    for (int i = 0; i < 6; i++)
        config->values_2C[i] = 100;
    for (int i = 0; i < 16; i++)
        config->resistances_38[i] = 10;
    for (int i = 0; i < 5; i++)
        config->stats_5C[i] = 60;
    if (real_fight && kind >= 49)
        config = __real_battle_enemy_config_lookup(kind);
    if (!(real_fight && kind >= 49))
        config->steps_8A[0][0] = -1;
    if (!(real_fight && kind >= 49))
        config->end_20A = -1;
    battle_slot_characters[slot] = (s16)kind;
    battle_members[slot] = arena_allocate_tracked(sizeof(SkiesBattleMember));
    memset(battle_members[slot], 0, sizeof(SkiesBattleMember));
    battle_member_init_enemy(battle_members[slot], config);
    battle_members[slot]->config = GUEST(config);
    battle_setup.slots[slot].cell_x = (s8)cell_x;
    battle_setup.slots[slot].cell_y = (s8)cell_y;
    battle_setup.slots[slot].facing = facing;
    battle_board_create_grid_piece(slot);
}

static void move_record(int n, const char *name, int effect, int targeting, int value, int power, int colour, int by) {
    EnemyMove *m = &enemy_moves[n + 0x24];
    memset(m, 0, sizeof *m);
    strcpy(m->name, name);
    m->effect = (u8)effect, m->targeting = (u8)targeting, m->value_18 = (s16)value, m->power = (s16)power;
    m->element = (s8)colour, m->physical = (s8)by;
}

static const char *next_action;
static int last_slot = -1;
static int start_action(void) {
    char what[16];
    int slot, value, target;
    if (next_action == NULL || sscanf(next_action, "%d:%15[a-z]:%d:%d", &slot, what, &value, &target) != 4) {
        return 0;
    }
    next_action = strchr(next_action, ',');
    next_action = next_action != NULL ? next_action + 1 : NULL;
    if (strcmp(what, "hp") == 0) {
        battle_members[slot]->hp = value;
        return start_action();
    }
    if (strcmp(what, "power") == 0) {
        ((s16 *)((u8 *)battle_members[slot] + 0x94))[0] = (s16)value;
        return start_action();
    }
    if (strcmp(what, "moon") == 0) { /* <slot>:moon:<which, 0 to 5>:<its first part> */
        extern int battle_slot_show_part(int, int, int);
        for (int i = 0; i < 6; i++)
            fprintf(stderr, "moon %d: %d\n", i, battle_slot_show_part(slot, target + i, i == value));
        return start_action();
    }
    if (strcmp(what, "show") == 0) { /* <slot>:show:<0 or 1>:<the part> */
        extern int battle_slot_show_part(int, int, int);
        fprintf(stderr, "show %d: %d\n", target, battle_slot_show_part(slot, target, value));
        return start_action();
    }
    if (strcmp(what, "decide") == 0 || strcmp(what, "turn") == 0) { /* 4:decide:<bits of slots 0 to 3 that sleep>:0 */
        extern void battle_ai_assign_enemy_command(int);
        extern void skies_enemy_round_begins(void);
        extern void harness_ai_tables(void);
        harness_ai_tables();
        for (int i = 0; i < 4; i++)
            if (battle_members[i]) {
                u32 *status = (u32 *)((u8 *)battle_members[i] + 0x1C);
                *status = (*status & ~0x400u) | ((value >> i & 1) != 0 ? 0x400u : 0);
            }
        fprintf(stderr, "BELL slot %d flags %X\n", slot, (unsigned)battle_members[slot]->round_flags);
        {
            static int rounds;
            extern s8 battle_round_counter;
            battle_round_counter = (s8)++rounds;
        }
        skies_enemy_round_begins();
        for (int i = 0; i < 12; i++)
            if (battle_members[i])
                battle_members[i]->round_flags &= ~0x2E103u; /* battle_round_begin */
        battle_ai_assign_enemy_command(slot);
        fprintf(stderr, "DECIDE slot %d with %X asleep: kind %d value %d on %d\n", slot, value,
                battle_command_records[slot].kind, battle_command_records[slot].value,
                battle_command_records[slot].target);
        if (strcmp(what, "decide") == 0)
            return start_action();
        value = battle_command_records[slot].value;
        target = battle_command_records[slot].target;
        strcpy(what, battle_command_records[slot].kind == 3   ? "attack"
                     : battle_command_records[slot].kind == 4 ? "guard"
                                                              : "move");
    }
    if (strcmp(what, "pick") == 0) { /* 0:pick:<bits of slots 0 to 3 that sleep>:<picker> */
        extern int skies_enemy_script_pick(int);
        int tally[6] = {0};
        for (int i = 0; i < 4; i++)
            if (battle_members[i]) {
                u32 *status = (u32 *)((u8 *)battle_members[i] + 0x1C);
                *status = (*status & ~0x400u) | ((value >> i & 1) != 0 ? 0x400u : 0);
            }
        for (int i = 0; i < 3000; i++)
            tally[1 + skies_enemy_script_pick(target)]++;
        fprintf(stderr, "PICK %d with %X asleep: self %d, slots %d %d %d %d\n", target, value, tally[0], tally[1],
                tally[2], tally[3], tally[4]);
        return start_action();
    }
    if (strcmp(what, "dodge") == 0) {
        ((s16 *)((u8 *)battle_members[slot] + 0x94))[4] = (s16)value;
        (void)0;
        return start_action();
    }
    battle_command_records[slot].kind = strcmp(what, "attack") == 0 ? 3 : strcmp(what, "guard") == 0 ? 4 : 12;
    battle_command_records[slot].value = (s16)value;
    battle_command_records[slot].target = (s8)target;
    battle_turn_order[0] = (s8)slot;
    battle_turn_order[1] = -1;
    battle_turn_index = 0;
    acting_battle_slot = (s8)slot;
    current_battle_phase = 3;
    current_battle_phase_step = 0;
    last_slot = slot;
    fprintf(stderr, "ACTION slot %d %s %d on %d\n", slot, what, value, target);
    return 1;
}

static SkiesTask *intro;
static void tell(int frame) {
    /* the disc's names of the six heroes' models are not here: the first two are the stand-ins' */
    extern char battle_character_name_strings[];
    for (int k = 0; k < 2; k++) {
        SkiesTask *hero = battle_character_tasks[k];
        if (hero != NULL && current_battle_phase >= 5 && getenv("HEROES") != NULL &&
            battle_character_name_strings[0x30 + 0x18 * k] == 0) {
            const char *name =
                ((BattleResourceNode *)HOST(((BattleObject *)hero->slots[0])->ref.resource_node))->name_10;
            strncpy(battle_character_name_strings + 0x30 + 0x18 * k, name, 11);
            fprintf(stderr, "hero %d is %s\n", k, name);
        }
    }
    static int intro_state = -1;
    if (intro != NULL && intro_state != ((u8 *)intro)[0x19]) {
        intro_state = ((u8 *)intro)[0x19];
        fprintf(stderr, "%5d intro state %d, battle flags %08X, mode %d\n", frame, intro_state, battle_state.flags,
                battle_mode_state);
        if (battle_mode_state != 4)
            intro = NULL;
    }
    static char before[16][200];
    static int phase = -1;
    if (current_battle_phase != phase) {
        phase = current_battle_phase;
        fprintf(stderr, "%5d phase %d\n", frame, phase);
    }
    for (int k = 0; k < 14; k++) {
        char now[200] = "gone";
        SkiesTask *task = battle_character_tasks[k];
        if (task != NULL) {
            BattleObject *object = task->slots[0];
            BattleState *s = object->state;
            snprintf(now, sizeof now, "slot %d event %02X/%d hp %d ready %d", s->slot, s->event, s->event_alternate,
                     s->slot >= 0 && s->slot < 12 && battle_members[(int)s->slot] ? battle_members[(int)s->slot]->hp
                                                                                  : -1,
                     battle_slots[(int)s->slot & 15].ready);
        }
        if (strcmp(now, before[k]) != 0 && !(task == NULL && before[k][0] == 0)) {
            fprintf(stderr, "%5d actor %d: %s\n", frame, k, now);
            strcpy(before[k], now);
        }
    }
}

/* events=<epevent.evp>: a made-up story battle file through the game's own loading, with the mods on */
extern int skies_scripts_load(void), skies_enemy_events_to_host_in(void *, unsigned, unsigned),
    skies_enemy_event_model_kind(int), skies_enemy_event_source_kind(int), skies_enemy_event_summon_kind(int, int),
    skies_enemy_event_summons_hp(int), skies_enemy_event_summons_fill_fallen(int);
extern unsigned skies_enemy_events_room(void);

static int fight_flag = 0xD26;
static void harness_events(const char *path) {
    static u8 file[1 << 20];
    FILE *f = fopen(path, "rb");
    unsigned length = (unsigned)fread(file, 1, sizeof file, f), room;
    fclose(f);
    fprintf(stderr, "scripts loaded: %d\n", skies_scripts_load());

    {
        extern unsigned int event_flag_bits[];
        int flag = fight_flag;
        event_flag_bits[flag >> 5] |= 1u << (flag & 31);
    }
    room = skies_enemy_events_room();
    fprintf(stderr, "room %u, converted %d\n", room,
            skies_enemy_events_to_host_in(file, length, ((length + 31) & ~31u) + room));
    {
        extern void *battle_event_file;
        battle_event_file = file;
    }
    const u8 *row = file + 0x640 + 255 * 0x25;
    for (int s = 0; s < 12; s++)
        fprintf(stderr, " {%d %d %d}", row[1 + 3 * s], (s8)row[2 + 3 * s], (s8)row[3 + 3 * s]);
    fprintf(stderr, "\nsummon of 57 brings %d with %d%%, fills %d\n", skies_enemy_event_summon_kind(255, 57),
            skies_enemy_event_summons_hp(255), skies_enemy_event_summons_fill_fallen(255));
    for (int i = 0; i < 200; i++) {
        int id = ((int *)file)[2 * i], at = ((int *)file)[2 * i + 1];
        if (id < 49 || id > 58)
            continue;
        const SkiesEnemyConfig *c = (const void *)(file + at);
        fprintf(stderr, "enemy %d: model kind %d, its source %d; %d by %d, flags %X, hp %d, exp %d, death rating %d\n",
                id, skies_enemy_event_model_kind(id), skies_enemy_event_source_kind(skies_enemy_event_model_kind(id)),
                c->width_15, c->height_16, c->flags_1A, c->hp_24, *(const u16 *)((const u8 *)c + 0x1E),
                c->resistances_38[1]);
    }
}

int harness_fight_run(int argc, char **argv, const char *out) {
    const char *shots = option(argc, argv, "shots");
    int last = (int)number(argc, argv, "frames", 400), frame, wait = 0, rest = (int)number(argc, argv, "rest", 40);
    static BattleCameraBody *body;

    next_action = option(argc, argv, "do");
    fight_flag = (int)strtol(option(argc, argv, "flag") ? option(argc, argv, "flag") : "0xD26", NULL, 0);
    if (option(argc, argv, "events") != NULL) {
        harness_events(option(argc, argv, "events"));
        fflush(NULL);
        if (next_action == NULL)
            _exit(0);
        real_fight = 1;
    }
    strcpy(battle_resource_id_format, "E%02d%03d%02d.MLD");
    strcpy(battle_resource_name_format, "M%c%03d.MLD");
    strcpy(battle_character_loader_prefix, "/BCHARA/");
    strcpy(battle_loader_prefix_format, "/BEFF/");
    strcpy(battle_character_loader_format, "%s%s");
    strcpy(battle_row_flag_masks + 0x78, "MA%03d.MLD");
    strcpy(battle_row_flag_masks + 0xA0, "MB%03d.MLD");
    strcpy(battle_row_flag_masks + 0xAC, "MG%03d.MLD");
    strcpy(battle_chara_file_format + 0x18, "/BCHARA/%s.STD");
    strcpy(battle_chara_file_format + 0x28, "/BCHARA/%s0.STD");
    strcpy(battle_chara_file_format + 0x38, "F05000%02X.MLK");
    strcpy(battle_chara_file_format + 0x48, "/BEFF/%s");
    strcpy(battle_chara_file_format + 0x54, "/BCHARA/");
    strcpy(battle_character_attach_records_format, "%s.STD");
    strcpy(battle_character_name_suffix, "0");
    strcpy(battle_model_path_start, "/");
    strcpy(battle_queue_character_models_format, "%s0.STD");
    strcpy(battle_register_character_models_format, "%s.STD");
    strcpy(battle_character_read_files_ahead_format, "%s%s");
    {
        extern char battle_enemy_model_link_format[], battle_party_piece_model_format[], battle_status_step_format[];
        strcpy(battle_enemy_model_link_format, "F05000%02X.MLK");
        strcpy(battle_party_piece_model_format, "NOPIECE%d.MLK");
        strcpy(battle_status_step_format, "%d");
        strcpy(battle_action_archive_format, "/BEFF/%s_%d.MLK");
        strcpy(battle_action_archive_plain_format, "/BEFF/%s.MLK");
        strcpy(battle_model_load_by_path_format, "%s");
    }
    { /* strstr(cached name, wanted): names nobody wants */
        extern char *aram_cache_file_paths[];
        for (int i = 0; i < 16; i++)
            aram_cache_file_paths[i] = "-";
    }
    {
        extern char battle_resource_id_digits[];
        memcpy(battle_resource_id_digits, "ABG", 3);
    }
    strcpy(battle_model_archive_name, "NONE.MLK");
    strcpy(battle_crew_archive_format, "CREW.MLK");
    memcpy(chunk_header_magic_a, "NJCM", 4);
    memcpy(chunk_header_magic_b, "NJBM", 4);
    battle_reaction_modes[0] = 0x0D, battle_reaction_modes[1] = 0x0C;
    effect_commands_group3[0x5B].index = 0x5B;
    {
        extern Command effect_commands_group5[];
        effect_commands_group5[0].index = 0x13;
    }
    put(0x04, battle_command_set_command_start);
    {
        extern int battle_command_colision_box_start();
        put(0x0B, battle_command_colision_box_start);
    }
    put(0x0F, battle_command_stage_fade_start);
    put(0x16, battle_command_chara_color_start);
    put(0x1B, battle_command_texscreen_start);
    put(0x1D, battle_command_point_light_start);
    put(0x1E, battle_command_stage_light_start);
    put(0x1F, battle_command_start_camera_path_effect);
    put(0x20, battle_command_chara_fade_start);
    put(0x23, battle_command_allhit_start);
    put(0x2A, battle_command_system_camera_start);
    put(0x36, battle_command_se_request_start);
    {
        extern int battle_command_call_effect_start();
        put(0x24, battle_command_call_effect_start);
    }
    put(0x49, battle_command_call_chara_start);
    put(0x53, battle_command_putmodel_minus_start);
    for (int i = 0; i < 79; i++)
        battle_effect_handlers[i] = battle_effect_handler_noop;
    battle_effect_handlers[0] = battle_effect_damage_member;
    battle_effect_handlers[0x1F] = battle_effect_handler_kind_31_32;
    {
        extern void battle_effect_handler_kind_21(void *, int), battle_action_effect_codes_from_12(int, int, int, int);
        battle_effect_handlers[0x15] = battle_effect_handler_kind_21;
        battle_action_handlers[0x15] = battle_action_effect_codes_from_12;
    }
    battle_action_handlers[0] = battle_action_damage;
    {
        extern void battle_action_handler_noop(void);
        battle_action_handlers[2] = battle_action_handler_noop;
    }
    battle_action_handlers[0x1F] = battle_action_resolve_power;
    {
        extern void battle_effect_handler_kind_9_10(void *, int), battle_action_status_roll(int, int, s32, int);
        battle_effect_handlers[9] = battle_effect_handler_kind_9_10;
        battle_action_handlers[9] = battle_action_status_roll;
    }
    {
        extern void battle_summon_enemy(int, int, s32, int);
        battle_action_handlers[0x2B] = battle_summon_enemy;
    }
    {
        extern void *party_spirit;
        static u8 spirit[0x4000];
        if (party_spirit == NULL)
            party_spirit = spirit;
        extern void *battle_log_message;
        static u8 message[0x1000];
        battle_log_message = message;
    }
    battle_resource_draw_masks[0].identifier = battle_resource_draw_masks[1].identifier = -1;

    for (frame = -1; frame <= last; frame++) {
        char picture[1200];
        const char *path = NULL;
        frame_begin();
        if (frame < 0) {
            game_reset_every_system();
            main_mode = 7;
            view_set_near_far(-1.1f, -2200.0f);
            draw_context_reset_stacks();
            battle_resource_tables_reset();
            battle_field_state_reset();
            battle_setup.event = real_fight ? 255 : -1;
            harness_stage_names();
            battle_setup.stage = 200;
            DVDChangeDir("/battle");
            battle_start_reset_subsystems();
            battle_stage_load_and_init_states();
            battle_board_build_collision_grid();
            if (real_fight) {
                extern void *battle_event_file;
                void *mine = arena_allocate_tracked(0x8000);
                memcpy(mine, battle_event_file, 0x8000);
                battle_event_file = mine;
            }
            for (int i = 0; i < 12; i++)
                battle_slot_characters[i] = -1, battle_members[i] = NULL;
            member(0, 0, 30000, 1, 4, 7, 0x8000);
            member(1, 1, 30000, 1, 6, 7, 0x8000);
            if (option(argc, argv, "foes") != NULL) { /* foes=<id>:<x>:<y>,... from slot 4 on */
                const char *foe = option(argc, argv, "foes");
                for (int slot = 4; foe != NULL && *foe != 0; slot++) {
                    int id, x, y;
                    if (sscanf(foe, "%d:%d:%d", &id, &x, &y) == 3)
                        member(slot, id, 0, 1, x, y, 0);
                    foe = strchr(foe, ',');
                    foe = foe != NULL ? foe + 1 : NULL;
                }
            } else {
                member(4, real_fight ? 57 : 428, 15000, 3, 2, 1, 0);
                member(5, real_fight ? 58 : 429, 13000, 3, 6, 1, 0);
            }
            current_battle_phase = current_battle_phase_step = 0;
            move_record(309, "Golden Breath", 0, 2, 0, 580, 4, 1);
            move_record(310, "Golden Fang", 0, 1, 0, 17, 4, 0);
            move_record(311, "Moonlight Breath", 0, 2, 0, 500, 5, 1);
            move_record(312, "Silver Fang", 0, 1, 0, 17, 5, 0);
            move_record(313, "Moonlit Balm", 0x1F, 3, 1200, 0, 5, 0);
            move_record(314, "Call of the Twin", 0x2B, 0, real_fight ? 57 : 428, 0, 0, 0);
            move_record(315, "Twin Thunder", 0, 2, 0, 700, 4, 1);
            move_record(316, "Drum Roll", 0x15, 0, 0, 0, 4, 0);
            move_record(317, "Thunderclap", 0, 2, 0, 680, 4, 1);
            move_record(318, "Club Smash", 0, 1, 0, 17, 4, 0);
            move_record(319, "Thunder Drum", 0, 1, 0, 560, 4, 1);
            {
                static const char *const moons[] = {"Yellow", "Green", "Blue", "Red", "Silver", "Purple"};
                static const int colours[] = {4, 0, 3, 1, 5, 2};
                for (int i = 0; i < 6; i++) {
                    char n[20];
                    snprintf(n, sizeof n, "%s Moonbeam", moons[i]);
                    move_record(320 + i, n, 0, 1, 0, 580, colours[i], 1);
                }
            }
            move_record(329, "Gale Fan", 0, 2, 0, 250, 3, 1);
            move_record(330, "Crow Call", 0x2B, 0, 52, 0, 3, 0);
            move_record(331, "Wind Scythe", 0, 1, 0, 480, 3, 1);
            move_record(332, "Falling Star", 0, 1, 0, 17, 3, 0);
            move_record(333, "Feather Dart", 0, 1, 0, 300, 3, 1);
            move_record(334, "Lullaby", 9, 1, 0, 0, 2, 1);
            move_record(335, "Frost Wing", 0, 2, 0, 350, 2, 1);
            move_record(336, "Frozen Dream", 0, 1, 0, 650, 2, 1);
            move_record(337, "Moon Feather", 0x1F, 0, 1000, 0, 2, 0);
            move_record(338, "Gathering Storm", 2, 0, 0, 0, 4, 0);
            move_record(339, "Heaven's Lance", 0, 1, 0, 900, 4, 1);
            move_record(340, "Twin Hoof", 0, 1, 0, 17, 4, 0);
            move_record(341, "Storm Mantle", 0x15, 0, 0, 0, 4, 0);
            move_record(342, "Thunder Gallop", 0, 2, 0, 420, 4, 1);
            move_record(343, "Mist Call", 0x2B, 0, 56, 0, 5, 0);
            move_record(344, "Mist Balm", 0x1F, 3, 1000, 0, 5, 0);
            move_record(345, "Breath of Three", 0, 2, 0, 420, 5, 1);
            move_record(346, "Crushing Coil", 0, 1, 0, 800, 5, 1);
            move_record(347, "Hushing Mist", 0, 1, 0, 300, 5, 1);
            move_record(326, "Shattered Moon", 0, 2, 0, 400, 5, 1);
            move_record(327, "Glint", 0, 1, 0, 330, 5, 1);
            move_record(328, "Moonlight", 0x1F, 0, 1000, 0, 5, 0);
            battle_main_create_task();
            intro = HOST(battle_state.main_task);
            battle_mode_state = 4;
            if (option(argc, argv, "free") != NULL) {
                body = arena_allocate_list0(sizeof(BattleCameraBody));
                memset(body, 0, sizeof(BattleCameraBody));
                *(s16 *)((u8 *)body + 0x1A) = 0x2AAA;
                *(u32 *)((u8 *)body + 0x1C) = 1;
            }
            frame_end(NULL);
            continue;
        }
        {
            extern void file_request_pump_once(void);
            file_request_pump_once();
        }
        deferred_frame_reset(1);
        if (body != NULL) {
            float eye[3] = {number(argc, argv, "eyex", 0), number(argc, argv, "eyey", 60),
                            number(argc, argv, "eyez", 130)};
            float at[3] = {number(argc, argv, "atx", 0), number(argc, argv, "aty", 18), number(argc, argv, "atz", -20)};
            memcpy(&body->vector_20, eye, 12);
            memcpy(&body->vector_38, at, 12);
            direction_angles_from_a_to_b(&body->vector_2C, &body->vector_38, &body->vector_20);
            battle_camera_globals.secondary = GUEST(body);
            battle_camera_globals.primary = 0;
        }
        if (battle_mode_state == 5) {
            if (wait > 0) {
                wait--;
            } else if (current_battle_phase < 3 || current_battle_phase > 5) {
                if (last_slot >= 0) {
                    last_slot = -1;
                    wait = rest;
                } else {
                    start_action();
                }
            }
            switch (current_battle_phase) {
            case 3:
                battle_phase_start_acting_slot();
                break;
            case 4:
                battle_phase_wait();
                break;
            case 5:
                battle_phase_after_action();
                break;
            }
        }
        battle_frame_run_tasks();
        if (battle_mode_state == 5) {
            battle_frame_end();
        }
        if (number(argc, argv, "tags", 0) != 0) {
            extern void *battle_member_find_secondary_texture(int index_wide, s16 *result_out);
            extern char battle_secondary_texture_prefix_a[];
            memcpy(battle_secondary_texture_prefix_a, "ts1", 4);
            extern void status_window_draw_number_strip(int, int, void *, int, int, int, f32);
            for (int slot = 4; slot < 6; slot++) {
                s16 which = -1;
                void *list =
                    battle_character_tasks[slot - 2] ? battle_member_find_secondary_texture(slot, &which) : NULL;
                if (frame == 200)
                    fprintf(stderr, "tag of slot %d: %p entry %d\n", slot, list, which);
                if (list)
                    status_window_draw_number_strip(60 + 200 * (slot - 4), 60, list, which, 0, 255, -1.11f);
            }
        }
        tell(frame);
        if (out != NULL && listed(shots, frame)) {
            snprintf(picture, sizeof(picture), "%s.%04d.png", out, frame);
            path = picture;
        }
        frame_end(path);
    }
    fprintf(stderr, "done at %d: mode %d, phase %d, wait bits %X %X %X, %d command tasks left\n", last,
            battle_mode_state, current_battle_phase, battle_slot_wait_bits, battle_turn_wait_bits,
            battle_step_wait_bits, battle_state.pending_command_tasks);
    skies_exit(0);
    return 0;
}
