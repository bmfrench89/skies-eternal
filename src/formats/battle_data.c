/*
 * Enemy data in host byte order (src/game/include/battle_data.h; plan section 5.3, "Byte
 * order of disc data"; docs/decisions/0010-battle-objects-and-data.md).
 *
 * The battle's enemy files are big-endian. Each is converted in place, once, by the
 * override of the unit that loads it, right after the load: battle_setup_members_and_formation (ecinit,
 * ebinit and epevent.evp), battle_enemy_config_lookup (ecinit, ebinit) and encounter_files_load (the field
 * map's .enp and .ect). Offsets below count from the start of the record or file.
 *
 * Enemy config record, 0x20C bytes. A whole battle/ecinit%03d.dat or ebinit%03d.dat
 * file, and the records inside epevent.evp and the .enp files. Its readers reach it
 * through battle_enemy_config_lookup's result (battle_setup_members_and_formation, battle_summon_enemy, battle_music_mood_task), as
 * battle_member_init_enemy's parameter, through the member's config_110 slot (battle_roll_cross_side_status,
 * battle_attack_power_and_hit, battle_draw_slot_panels, battle_enemy_roll_drop_row, battle_member_retire_defeated, battle_summon_enemy, battle_action_damage,
 * battle_phase_upkeep, battle_slot_command_class, battle_ai_assign_enemy_command, battle_enemy_slot_free_for_summon) and through the .enp table
 * (resource_group_ids_all_status_one). No two readers disagree on a width:
 *   +0x00  char[0x15] name     SJIS, NUL-terminated, 0xFF-padded; nobody reads it
 *                              here (bytes)
 *   +0x15  u8 width            battle_member_init_enemy (member +0xAC), resource_group_ids_all_status_one (== 1); the
 *                              grid cells across (battle_board_place_all_pieces reads member +0xAC)
 *   +0x16  u8 height           battle_member_init_enemy (member +0xAD); battle_board_place_all_pieces
 *   +0x17  s8 element          battle_action_damage (attack element fallback), battle_attack_power_and_hit
 *                              (passed to battle_roll_scaled_amount), battle_draw_slot_panels (colour index
 *                              0..5)
 *   +0x18  u8[2]               never read; 0xFF in every file (bytes)
 *   +0x1A  s16 flags           battle_member_init_enemy (member +0xAE, which battle_ai_assign_enemy_command and
 *                              battle_board_place_all_pieces test as flags)
 *   +0x1C  s16 rank            battle_member_init_enemy (member +0x08, +0xBA)
 *   +0x1E  u16 exp             battle_member_retire_defeated (added to party_spirit +0x30)
 *   +0x20  u16 gold            battle_member_retire_defeated (added to party_spirit +0x34)
 *   +0x22  s16                 never read; 0xFFFF in every file (swapped as s16, an
 *                              identity on the data)
 *   +0x24  s32 hp              battle_member_init_enemy (member +0x14 and +0x18), battle_music_mood_task
 *   +0x28  f32 scale           battle_member_init_enemy (member +0xB0)
 *   +0x2C  s16 values[6]       battle_member_init_enemy (member +0x28, +0xBC)
 *   +0x38  s16 resistances[16] battle_member_init_enemy (member +0x40, +0xC8); [15] at +0x56 is
 *                              the cost battle_summon_enemy and battle_enemy_slot_free_for_summon sum
 *   +0x58  s8 effect[3]        battle_roll_cross_side_status (result, coefficient, threshold),
 *                              battle_slot_command_class (+0x58)
 *   +0x5B  u8                  never read; 0xFF in every file (bytes)
 *   +0x5C  s16 stats[5]        battle_member_init_enemy (member +0x80, +0xE8); [2] at +0x60 is
 *                              the per-turn cost battle_phase_upkeep reads
 *   +0x66  s16 extras[6]       battle_member_init_enemy (member +0x94, +0xF2)
 *   +0x72  s16 drops[4][3]     battle_enemy_roll_drop_row: {chance (read as s16, used as its low
 *                              byte), value, value}, 6-byte stride
 *   +0x8A  s16 steps[64][3]    battle_ai_assign_enemy_command: the AI program, {kind, index, next}
 *   +0x20A s16                 0xFFFF in every file, past the last step (swapped as
 *                              s16)
 * So bytes 0x00..0x19 and 0x58..0x5B stay as they are, +0x24 and +0x28 swap as
 * words, and every other pair from +0x1A swaps as a halfword.
 *
 * epevent.evp (battle_setup_members_and_formation as battle_event_file, battle_enemy_config_lookup):
 *   +0x000 {s32 id; u32 offset}[0xC8]  battle_enemy_config_lookup matches the id and adds the
 *                              offset to the file; unused entries are {-1, -1}
 *   +0x640 event rows, 0x25 bytes each: u8 group, then 12 x {u8 kind; s8; s8}
 *                              (battle_setup_members_and_formation reads and writes them as bytes; its
 *                              0x25-byte copy reads the next row's group). Bytes
 *   records                    0x20C each, at the offsets the table names (each
 *                              converted once)
 * The space between the rows and the first record (rows, then 0xCD fill) is bytes.
 *
 * Field encounter file .enp (encounter_files_load loads it as encounter_enemies_file and, unless the
 * route is 0x63, encounter_data; encounter_pick_entry may point encounter_data at a block inside
 * the container; battle_setup_members_and_formation reads encounter_data as battle_encounter_file, and as
 * battle_event_file in the debug battle mode; encounter_files_release copies 0x2000 bytes of it to
 * encounter_data_copy):
 *   +0x000 {s32 id; u32 offset}[0x54]  battle_enemy_config_lookup and resource_group_ids_all_status_one match the id and
 *                              add the offset to the block; battle_setup_members_and_formation reads
 *                              entry 0's offset (its fallback); unused entries are
 *                              {-1, -1}
 *   +0x2A0 formations, 10 bytes each: {u8 id; u8 group; u8 enemies[8]}
 *                              (battle_setup_members_and_formation, resource_group_ids_all_status_one). Bytes
 *   records                    0x20C each at the offsets the table names, at a
 *                              0x26C stride (0x60 bytes of 0xFF after each, unread)
 * The world map's a099a_ep.enp (route 0x63) is a packed archive (archive_data.c,
 * which converts its header and directory) of .enp blocks, each converted as above:
 *   +0x0 s16 0, s16 -1, s16 count, s16 -1
 *   +0x8 count records of 0x20 bytes: char name[0x14]; u32 offset (from the
 *        container, read by encounter_pick_entry at +0x1C + 0x20 * n); u32 size; s32 -1
 *   the blocks at the records' offsets
 *
 * Field encounter rates .ect (encounter_files_load loads it as encounter_rates_file; encounter_pick_entry sets
 * encounter_rates_block to it or a block in the container; encounter_scheduler_step reads it):
 *   eight route records of 0x84 bytes: {u16 stage; u16 rate; {u16 id; u16 weight}[32]}
 *   (encounter_scheduler_step's RouteRecord), all halfwords. encounter_pick_entry tests the first two bytes
 *   for "DM" and the halfword at +2 for 0 (no encounters); a block that starts with
 *   "DM" is left as it is.
 * The world map's a099a.ect is a container of the same shape as a099a_ep.enp, whose
 * blocks are 0x420-byte .ect bodies.
 *
 * Ship battle AI rules .tec (ship_route_file_load loads field/r%03d%c.tec for a ship-battle
 * route as ship_ai_rules; ship_ai_evaluate_rule reads it as rules[turn][round] for
 * ship_enemy_fill_play_record), all halfwords:
 *   rows of four 0x14-byte rules, one per round of a turn:
 *     +0x00 s16 kind      the test: -1 always, 0/1 a hull at most `value` per cent, 2 the
 *                         party level, 3 a random roll, 4 to 9 the cards played
 *     +0x02 s16 value
 *     +0x04 s16 pass[4]   the enemy's play when the test passes: {kind (0 cannon, 1 magic,
 *                         2 focus, 3 guard), weapon unit of the enemy ship, skill, rounds
 *                         ahead}
 *     +0x0C s16 fail[4]   the same when it fails
 *   then {s16 -2, s16 -2}. Every .tec on the disc (63, all AKLZ) has this shape.
 *
 * Every extracted file converts with every table offset and record inside its file
 * (the scratchpad harness); anything else stops the game, as the readers would read
 * past the block.
 */

#include "../features/savestate/save_state.h"
#include "platform.h"
#include "../game/include/archive_data.h"
#include "../game/include/battle_data.h"
#include "enemy_program.h"

#include <stddef.h>
#include <stdint.h>
#include <string.h>

#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ != __ORDER_LITTLE_ENDIAN__
#error "battle_data.c converts big-endian disc data for a little-endian host"
#endif

#define MODULE "skies::battle"

#define CONFIG_SIZE 0x20Cu
#define EVENT_ENTRIES 0xC8u
#define ENCOUNTER_ENTRIES 0x54u
#define ENTRY_SIZE 8u
#define ROUTE_TABLE_SIZE 0x420u /* 8 x 0x84 */
#define CONTAINER_HEADER 8u
#define CONTAINER_ENTRY 0x20u

/* --------------------------------------------------------------------------- */
/* Swaps */

static uint16_t load16(const uint8_t *p) { return (uint16_t)(p[0] << 8 | p[1]); }

static uint32_t load32(const uint8_t *p) {
    return (uint32_t)p[0] << 24 | (uint32_t)p[1] << 16 | (uint32_t)p[2] << 8 | p[3];
}

static void swap16(uint8_t *p, uint32_t count) {
    uint32_t i;
    for (i = 0; i < count; i++, p += 2) {
        uint16_t v = load16(p);
        memcpy(p, &v, 2);
    }
}

static void swap32(uint8_t *p, uint32_t count) {
    uint32_t i;
    for (i = 0; i < count; i++, p += 4) {
        uint32_t v = load32(p);
        memcpy(p, &v, 4);
    }
}

static uint32_t host32(const uint8_t *p) {
    uint32_t v;
    memcpy(&v, p, 4);
    return v;
}

SKIES_NORETURN static void malformed(const char *what, const void *file, uint32_t at, uint32_t value) {
    skies_log(SKIES_LOG_FATAL, MODULE, "%s %p: %s at +0x%X (0x%X); the battle cannot read it", "enemy file",
              file, what, at, value);
    skies_exit(1);
}

void skies_enemy_config_swap(void *config) {
    uint8_t *record = config;
    swap16(record + 0x1A, (0x24 - 0x1A) / 2);
    swap32(record + 0x24, 2);
    swap16(record + 0x2C, (0x58 - 0x2C) / 2);
    swap16(record + 0x5C, (CONFIG_SIZE - 0x5C) / 2);
}

/* One config record, in place (the field table above), sitting `where` (an
 * SKIES_ENEMY_IN_* of enemy_program.h). The enemy scripts may first write the record's
 * stats (skies_enemy_record_loaded, enemy_hook.c; docs/enemy-scripts.md). */
static void config_to_host(uint8_t *record, int where) {
    skies_enemy_record_loaded(record, where);
    skies_enemy_config_swap(record);
}

/*
 * An {s32 id; u32 offset} table of `count` entries at the start of `block` (`length`
 * bytes), then every record it names, once each. Records must lie inside the block.
 */
static void table_to_host(uint8_t *block, uint32_t length, uint32_t count, int where, const void *file) {
    uint32_t done[EVENT_ENTRIES];
    uint32_t converted = 0;
    uint32_t i, j;

    if (length < count * ENTRY_SIZE) {
        malformed("table larger than the block", file, 0, length);
    }
    swap32(block, count * 2);
    for (i = 0; i < count; i++) {
        int32_t id = (int32_t)host32(block + i * ENTRY_SIZE);
        uint32_t offset = host32(block + i * ENTRY_SIZE + 4);

        if (id == -1) {
            continue;
        }
        if (offset < count * ENTRY_SIZE || offset > length || length - offset < CONFIG_SIZE) {
            malformed("record outside the block", file, i * ENTRY_SIZE + 4, offset);
        }
        for (j = 0; j < converted && done[j] != offset; j++) {
        }
        if (j < converted) {
            continue;
        }
        done[converted++] = offset;
        config_to_host(block + offset, where);
    }
}

/* An .ect body: eight route records of halfwords, unless it is a "DM" marker. */
static void routes_to_host(uint8_t *block, uint32_t length, const void *file) {
    if (length >= 2 && block[0] == 'D' && block[1] == 'M') {
        return;
    }
    if (length < ROUTE_TABLE_SIZE) {
        malformed("route table shorter than 0x420 bytes", file, 0, length);
    }
    skies_enemy_rates_loaded(block, length); /* the enemy scripts' encounter rates (enemy_hook.c) */
    swap16(block, ROUTE_TABLE_SIZE / 2);
}

/* The world map's containers: {s16 0, s16 -1, s16 count, s16 -1} and 0x20-byte entries. */
static int is_container(const uint8_t *file, uint32_t length) {
    return length >= CONTAINER_HEADER && load16(file) == 0 && load16(file + 2) == 0xFFFF &&
           load16(file + 6) == 0xFFFF;
}

/*
 * Converts the container's header and directory (archive_data.c, which stops the game
 * when a block lies outside the file), then calls `body` on each block. A container
 * whose directory is in host order already is left as it is, blocks and all.
 */
static void container_to_host(uint8_t *file, uint32_t length, const char *what,
                              void (*body)(uint8_t *block, uint32_t length, const void *file)) {
    uint32_t count, i;

    if (!skies_archive_to_host(file, length, what)) {
        return;
    }
    count = *(uint16_t *)(file + 4);
    for (i = 0; i < count; i++) {
        const uint8_t *entry = file + CONTAINER_HEADER + i * CONTAINER_ENTRY;

        body(file + host32(entry + 0x14), host32(entry + 0x18), file);
    }
}

static void encounter_block_to_host(uint8_t *block, uint32_t length, const void *file) {
    skies_enemy_formations_loaded(block, length); /* the enemy scripts' formations (enemy_hook.c) */
    table_to_host(block, length, ENCOUNTER_ENTRIES, SKIES_ENEMY_IN_FIELD, file);
}

/* --------------------------------------------------------------------------- */
/* Files already converted */

/*
 * Each conversion is recorded (the block, its length and a hash of its bytes as
 * converted). A call for a recorded block whose bytes still hash the same is a
 * second conversion of the same data and is skipped; a new file loaded into the same
 * block hashes differently (unless converting it changes nothing, when skipping is
 * harmless). The records also give skies_battle_bytes_after its extents.
 */
#define RECORDS 32

typedef struct Converted {
    const uint8_t *file;
    uint32_t length;
    uint64_t hash;
} Converted;

static Converted converted[RECORDS];
static unsigned next_record;

static uint64_t hash(const uint8_t *p, uint32_t length) {
    uint64_t h = 0xCBF29CE484222325ull;
    uint32_t i;
    for (i = 0; i < length; i++) {
        h = (h ^ p[i]) * 0x100000001B3ull;
    }
    return h;
}

static int already_converted(const uint8_t *file, uint32_t length) {
    unsigned i;
    uint64_t h = 0;
    int hashed = 0;

    for (i = 0; i < RECORDS; i++) {
        if (converted[i].file == file && converted[i].length == length) {
            if (!hashed) {
                h = hash(file, length);
                hashed = 1;
            }
            if (converted[i].hash == h) {
                return 1;
            }
        }
    }
    return 0;
}

static void remember(const uint8_t *file, uint32_t length) {
    unsigned i;
    Converted *record;

    for (i = 0; i < RECORDS; i++) {
        if (converted[i].file == file) {
            converted[i].file = NULL;
        }
    }
    record = &converted[next_record];
    next_record = (next_record + 1) % RECORDS;
    record->file = file;
    record->length = length;
    record->hash = hash(file, length);
}

unsigned int skies_battle_bytes_after(const void *p) {
    const uint8_t *q = p;
    unsigned i, n;

    /* Newest first. */
    for (n = 0; n < RECORDS; n++) {
        i = (next_record + RECORDS - 1 - n) % RECORDS;
        if (converted[i].file != NULL && q >= converted[i].file && q < converted[i].file + converted[i].length) {
            return (unsigned int)(converted[i].file + converted[i].length - q);
        }
    }
    return 0;
}

/* Common entry: checks, the skip, the conversion and the record. */
static int convert(void *file, unsigned int length, uint32_t minimum, const char *what,
                   void (*body)(uint8_t *file, uint32_t length)) {
    if (file == NULL || length < minimum) {
        skies_log(SKIES_LOG_FATAL, MODULE, "%s %p of 0x%X bytes is too short", what, file, length);
        skies_exit(1);
    }
    if (already_converted(file, length)) {
        skies_log(SKIES_LOG_WARNING, MODULE, "%s %p is already in host order; left as it is", what, file);
        return 0;
    }
    body(file, length);
    remember(file, length);
    skies_log(SKIES_LOG_DEBUG, MODULE, "%s %p (0x%X bytes) in host order", what, file, length);
    return 1;
}

/* --------------------------------------------------------------------------- */

static void config_file(uint8_t *file, uint32_t length) {
    (void)length;
    config_to_host(file, SKIES_ENEMY_IN_CONFIG);
}

/* The buffer's size when the enemies the mods add may go past the file's end (0 when
 * not), and the length after them. */
static uint32_t events_capacity, events_length;

static void events_file(uint8_t *file, uint32_t length) {
    skies_enemy_events_loaded(file, length); /* the enemy scripts' event battles (enemy_hook.c) */
    /* After the hook above, whose patches know the file by the disc's bytes. */
    if (events_capacity > length) {
        length = skies_enemy_events_add(file, length, events_capacity);
    }
    skies_enemy_events_drop_missing(file, length);
    skies_enemy_events_fill_party(file, length);
    events_length = length;
    table_to_host(file, length, EVENT_ENTRIES, SKIES_ENEMY_IN_EVENTS, file);
}

static void encounter_file(uint8_t *file, uint32_t length) {
    if (is_container(file, length)) {
        container_to_host(file, length, "encounter container", encounter_block_to_host);
    } else {
        encounter_block_to_host(file, length, file);
    }
}

static void route_file(uint8_t *file, uint32_t length) {
    if (is_container(file, length)) {
        container_to_host(file, length, "encounter table container", routes_to_host);
    } else {
        routes_to_host(file, length, file);
    }
}

int skies_enemy_config_to_host(void *file, unsigned int length) {
    return convert(file, length, CONFIG_SIZE, "enemy config", config_file);
}

int skies_enemy_events_to_host(void *file, unsigned int length) {
    return skies_enemy_events_to_host_in(file, length, 0);
}

int skies_enemy_events_to_host_in(void *file, unsigned int length, unsigned int capacity) {
    int converted;
    events_capacity = capacity;
    events_length = length;
    converted = convert(file, length, EVENT_ENTRIES * ENTRY_SIZE, "enemy event file", events_file);
    events_capacity = 0;
    if (converted && events_length > length) {
        remember(file, events_length); /* the added enemies too */
    }
    return converted;
}

int skies_encounter_file_to_host(void *file, unsigned int length) {
    return convert(file, length, CONTAINER_HEADER, "encounter file", encounter_file);
}

int skies_encounter_table_to_host(void *file, unsigned int length) {
    return convert(file, length, 2, "encounter table", route_file);
}

#define SHIP_RULE_SIZE 0x14u

/* A .tec: whole rules, then the {-2, -2} end, all halfwords. */
static void ship_rules_file(uint8_t *file, uint32_t length) {
    if (length % SHIP_RULE_SIZE != 4 || load16(file + length - 4) != 0xFFFE || load16(file + length - 2) != 0xFFFE) {
        malformed("ship battle rules not ending in {-2, -2} after whole rules", file, length - 4,
                  load32(file + length - 4));
    }
    swap16(file, length / 2);
}

int skies_ship_rules_to_host(void *file, unsigned int length) {
    return convert(file, length, 4, "ship battle rules", ship_rules_file);
}

/*
 * What retail reads past a rule file. ship_ai_evaluate_rule takes rules[turn][round] with
 * no bound, and a route's script can pick a turn the file has no row for: route 520's
 * picks turn 2 of r520a.tec's two (session 34, 2026-11-17). Retail then reads the arena
 * after the buffer (file_load_whole allocates the length rounded up to 32 bytes): the
 * padding, which Dolphin showed zero, then the next block's 32-byte header (two links,
 * its size 0x820, zeros) and that block's first bytes. Read as rules, those give round 1
 * a play kind of 0x80E8 (none), round 2 the test "party hull at most 0x820 %" (always
 * true, so cannon unit 0) and round 3 a failed test whose play is {0, 0, -1, -1}. The
 * port puts those 64 bytes, as Dolphin read them on route 520 (2026-11-17), after the
 * padding, and zeros after them, so the turn plays as retail's did: cannon | none |
 * cannon | cannon. The block after the buffer is whatever the arena put there, so other
 * files would read other bytes; 520 is the only route known to read past its file.
 * porting rules: "Retail bugs the port must handle" (no entry for this one;
 * docs/game/ship-battles.md, "Turn rows past the end of the file").
 */
#define SHIP_RULES_TAIL 0x60u /* covers a whole row past the last one (at most 0x4C past the padding) */

static const uint16_t ship_rules_retail_tail[0x20] = {
    0x80E8, 0x6F00, 0x80EE, 0x0C80, 0x0000, 0x0820, 0x0000, 0x0000, /* the next block's header */
    0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
    0x80E8, 0x7540, 0x0000, 0x07E0, 0x0000, 0x0000, 0xFFFF, 0xFFFF, /* its first bytes */
    0x0000, 0x0000, 0x80E8, 0x6F20, 0x80EE, 0x0CA0, 0x004D, 0x5F00,
};

static const void *ship_rules_loaded;  /* the last rule file given a tail, and its rows */
static int ship_rules_loaded_rows;
static unsigned int ship_rules_loaded_readable;

unsigned int skies_ship_rules_tail_size(void) {
    return SHIP_RULES_TAIL;
}

void skies_ship_rules_retail_tail(void *file, unsigned int length, unsigned int aligned) {
    uint8_t *bytes = file;

    if (length > aligned) {
        length = aligned;
    }
    memset(bytes + length, 0, aligned - length + SHIP_RULES_TAIL);
    memcpy(bytes + aligned, ship_rules_retail_tail, sizeof(ship_rules_retail_tail));
    ship_rules_loaded = file;
    ship_rules_loaded_rows = length >= 4 ? (int)((length - 4) / SHIP_RULE_SIZE / 4) : 0;
    ship_rules_loaded_readable = aligned + SHIP_RULES_TAIL;
}

int skies_ship_rules_row(const void *rules, int row) {
    static const void *warned;
    static int warned_row = -1;
    int last;

    if (rules != ship_rules_loaded || row < ship_rules_loaded_rows) {
        return row;
    }
    if (warned != rules || warned_row != row) {
        warned = rules;
        warned_row = row;
        skies_log(SKIES_LOG_INFO, MODULE, "ship battle rules: turn row %d of a file with %d; read past the end "
                  "as retail does (docs/game/ship-battles.md)", row, ship_rules_loaded_rows);
    }
    last = (int)(ship_rules_loaded_readable / (SHIP_RULE_SIZE * 4)) - 1;
    return row <= last ? row : last;
}

/* Save states (src/features/savestate): the blocks already converted. */
void skies_state_battle_data(SkiesState *state) {
    SKIES_STATE_VALUE(state, converted);
    SKIES_STATE_VALUE(state, next_record);
}
