/*
 * Enemy data in host byte order (src/formats/battle_data.c), and the battle member
 * that points at it (docs/decisions/0010-battle-objects-and-data.md).
 *
 * The battle reads its enemies from disc files: one 0x20C-byte config record per
 * enemy kind (battle/ecinit%03d.dat, ebinit%03d.dat), event battles' records in
 * battle/epevent.evp, and a field map's random encounters in its .enp file (records
 * and formations) and .ect file (encounter rates per route). Readers use the
 * records' halfwords and words natively, so each file is put into host order at the
 * load boundary, in place, by the unit that loads it (plan section 5.3): battle_setup_members_and_formation
 * and battle_enemy_config_lookup (configs, epevent.evp) and encounter_files_load (.enp, .ect). No other unit
 * converts, so a block that reaches two consumers (the .enp, which battle_setup_members_and_formation also
 * reads as battle_event_file/battle_encounter_file, and its copy in encounter_data_copy) is converted once.
 * battle_data.c documents every field and the units it was taken from.
 *
 * Each converter returns 1 when the block was converted, and 0 with a warning when
 * `file` is a block this process converted and whose bytes have not changed since
 * (a second swap would undo the first); the caller then uses the block as it is. A
 * header, table or record outside `length` stops the game with a message. `length`
 * is the bytes the loader wrote; nothing at or past it is read or written. Game
 * thread only.
 *
 * Plain C types only: the header is included both by overrides (with the decomp
 * prelude and their own typedefs) and by the runtime.
 */

#ifndef SKIES_OVERRIDE_BATTLE_DATA_H
#define SKIES_OVERRIDE_BATTLE_DATA_H

#include "guest.h"

/*
 * An enemy config record, retail layout and host byte order. Named after what the
 * readers do with each field (battle_data.c lists them); the names of the decomp's
 * views differ (battle_member_init_enemy calls +0x15/+0x16 kind and element, +0x1A level and
 * +0x24 flags).
 */
typedef struct SkiesEnemyConfig {
    char name_00[0x15];          /* SJIS, NUL-terminated, 0xFF-padded */
    unsigned char width_15;      /* grid cells (member +0xAC) */
    unsigned char height_16;     /* grid cells (member +0xAD) */
    signed char element_17;      /* 0..5, the fallback attack element */
    unsigned char unused_18[2];
    short flags_1A;              /* member +0xAE */
    short rank_1C;               /* member +0x08/+0xBA */
    unsigned short exp_1E;       /* battle_member_retire_defeated */
    unsigned short gold_20;      /* battle_member_retire_defeated */
    short unused_22;
    int hp_24;                   /* member +0x14/+0x18; battle_music_mood_task */
    float scale_28;              /* member +0xB0 */
    short values_2C[6];          /* member +0x28/+0xBC */
    short resistances_38[16];    /* member +0x40/+0xC8; [15] (+0x56) is the cost */
    signed char effect_58[3];    /* status effect: result, coefficient, threshold */
    unsigned char unused_5B;
    short stats_5C[5];           /* member +0x80/+0xE8; [2] (+0x60) the per-turn cost */
    short extras_66[6];          /* member +0x94/+0xF2 */
    short drops_72[4][3];        /* {chance, value, value} (battle_enemy_roll_drop_row) */
    short steps_8A[64][3];       /* AI {kind, index, next} (battle_ai_assign_enemy_command) */
    short end_20A;               /* 0xFFFF; past the last step */
} SkiesEnemyConfig;

_Static_assert(sizeof(SkiesEnemyConfig) == 0x20C, "an enemy config record is 0x20C bytes");
_Static_assert(__builtin_offsetof(SkiesEnemyConfig, hp_24) == 0x24, "hp at +0x24");
_Static_assert(__builtin_offsetof(SkiesEnemyConfig, effect_58) == 0x58, "effect at +0x58");
_Static_assert(__builtin_offsetof(SkiesEnemyConfig, drops_72) == 0x72, "drops at +0x72");
_Static_assert(__builtin_offsetof(SkiesEnemyConfig, steps_8A) == 0x8A, "steps at +0x8A");

/*
 * A battle member, retail layout, 0x114 bytes (battle_setup_members_and_formation and battle_summon_enemy allocate
 * it; battle_members[12] holds host pointers to them). config is a guest address:
 * an enemy's SkiesEnemyConfig (a heap block, or a record in epevent.evp, a .enp
 * block or its copy encounter_data_copy), or a party member's 0x98-byte record in the
 * character base table character_records (battle_member_init_party).
 */
typedef struct SkiesBattleMember {
    short state;                        /* +0x000 */
    short timer;                        /* +0x002 */
    unsigned char flag_04;              /* +0x004 */
    unsigned char visible;              /* +0x005 */
    unsigned char flag_06;              /* +0x006 */
    unsigned char pad_07;
    short rank;                         /* +0x008 */
    short field_0A;                     /* +0x00A */
    short field_0C;                     /* +0x00C */
    short field_0E;                     /* +0x00E */
    unsigned int round_flags;              /* +0x010 */
    int hp;                             /* +0x014 the current HP (the config's hp) */
    int hp_max;                         /* +0x018 the maximum HP */
    unsigned int status;                /* +0x01C the status word (the AI tests' status bits) */
    unsigned int base_flags_20;         /* +0x020 */
    unsigned char pad_24[4];
    short values[6];                    /* +0x028 */
    short value_bonuses[6];             /* +0x034 */
    short resistances[16];              /* +0x040 */
    short resistance_bonuses[16];       /* +0x060 */
    short stats[5];                     /* +0x080 */
    short stat_bonuses[5];              /* +0x08A */
    short extras[6];                    /* +0x094 */
    short extra_bonuses[6];             /* +0x0A0 */
    unsigned char width;                /* +0x0AC grid cells (the config's +0x15) */
    unsigned char height;               /* +0x0AD grid cells (the config's +0x16) */
    short flags;                        /* +0x0AE the config's flags (+0x1A) */
    float scale;                        /* +0x0B0 */
    short counter_chance;                     /* +0x0B4 */
    short weapon;                     /* +0x0B6 */
    unsigned char flag_B8;              /* +0x0B8 */
    unsigned char flag_B9;              /* +0x0B9 */
    short base_rank;                    /* +0x0BA */
    short base_values[6];               /* +0x0BC */
    short base_resistances[16];         /* +0x0C8 */
    short base_stats[5];                /* +0x0E8 */
    short base_extras[6];               /* +0x0F2 */
    signed char mp;               /* +0x0FE */
    signed char max_mp;               /* +0x0FF */
    signed char weapon_element;              /* +0x100 */
    unsigned char pad_101;
    short armor;                    /* +0x102 */
    short accessory;                    /* +0x104 */
    unsigned char knock_outs;            /* +0x106 */
    unsigned char pad_107;
    short enemies_defeated;                    /* +0x108 */
    short base_state;                    /* +0x10A */
    short spirit_bonus;                    /* +0x10C */
    unsigned char pad_10E[2];
    GuestPtr config;                    /* +0x110 an enemy's SkiesEnemyConfig or a party member's base record (guest address) */
} SkiesBattleMember;

_Static_assert(sizeof(SkiesBattleMember) == 0x114, "a battle member is 0x114 bytes");
_Static_assert(__builtin_offsetof(SkiesBattleMember, width) == 0xAC, "width at +0xAC");
_Static_assert(__builtin_offsetof(SkiesBattleMember, config) == 0x110, "config at +0x110");

/* Puts a config record's multi-byte fields into the other byte order, in place: disc to
 * host, or a host copy back to the disc's (the enemy scripts fingerprint it so). */
void skies_enemy_config_swap(void *config);

/* A loaded ecinit/ebinit file: one SkiesEnemyConfig. */
int skies_enemy_config_to_host(void *file, unsigned int length);

/* The battle file whose config loads next ("../battle/ecinit078.dat"), for the enemy
 * scripts' patches on that file alone (enemy_hook.c, patch.enemy's `here`). */
void skies_enemy_config_file(const char *path);

/*
 * battle/epevent.evp: the 0xC8-entry {id, offset} table and every record it names;
 * the event rows are bytes.
 */
int skies_enemy_events_to_host(void *file, unsigned int length);

/* The same in a buffer of `capacity` bytes, with room past the file for the enemies the
 * mods add (patch.enemy's copy_of; enemy_hook.c): skies_enemy_events_room gives the bytes
 * to allocate past the file for them (0 for none). After the scripts' patches to the
 * file's rows (which know it by the disc's bytes), skies_enemy_events_add appends each
 * copy to the file, still in the disc's byte order, names it in a free table entry and
 * returns the file's new length. */
int skies_enemy_events_to_host_in(void *file, unsigned int length, unsigned int capacity);
unsigned int skies_enemy_events_room(void);
/* The kind whose model, action records and effects a story battle's enemy of `kind` uses:
 * for one the mods added, the enemy it copies, or a kind past the disc's for a model of its
 * own (patch.enemy's model); otherwise `kind`. */
int skies_enemy_event_model_kind(int kind);
/* The disc's enemy behind a model's kind, for what the game asks of the kind itself (its
 * voices, its battle's music): for a mod's own model the enemy its wearer copies; otherwise
 * `kind`. */
int skies_enemy_event_source_kind(int kind);
/* (fork, docs/twin-dragon-pagoda.md slice 2) Whether a summon in the story battle of row `row`
 * may fill the slot of an enemy that fell: only when a mod's patch wrote that row with
 * summons_fill_fallen = true at its load (enemy_tables.h), so the disc's battles, and the
 * rows other mods change, summon as they always did. */
int skies_enemy_event_summons_fill_fallen(int row);
/* (fork) The enemy a summon of `kind` brings in the story battle of row `row`: when a mod's
 * patch wrote that row with summon_instead naming `kind` at its load (enemy_tables.h) and the
 * file holds the enemy it names (a copy_of that failed is not summoned), that enemy; otherwise
 * `kind`, as the disc's battles and the rows without the option always did. */
int skies_enemy_event_summon_kind(int row, int kind);
/* (fork) How much of its HP, in a hundred, an enemy summoned in the story battle of row `row`
 * comes with: what a mod's patch wrote that row with as summons_hp at its load, otherwise 100. */
int skies_enemy_event_summons_hp(int row);
unsigned int skies_enemy_events_add(unsigned char *file, unsigned int length, unsigned int capacity);
/* Then, in the same byte order: a row's enemy slot naming an id a mod's copy_of asked for
 * that the file still lacks (the copy was refused or left out) is emptied, with a log line,
 * so the battle does not start an enemy with no record or model (fork). */
void skies_enemy_events_drop_missing(unsigned char *file, unsigned int length);
/* Then a row's party slot naming kind 254 takes the member in that slot of the party as the
 * battle loads, or is emptied when the slot is (fork; docs/modding/enemy-scripts.md, "A
 * battle for the party you have"). */
void skies_enemy_events_fill_party(unsigned char *file, unsigned int length);
/* (fork) The row of story battle `row`, 0x25 bytes, once the file is loaded: one of the
 * file's 256 at `file_rows`, or one a mod's patch.event_battles wrote past them, up to
 * SKIES_EVENT_ROW_LAST (enemy_tables.h). The caller may write to it. */
#define SKIES_EVENT_ROW_LAST 0x13F
void *skies_enemy_event_row(void *file_rows, int row);

/*
 * A field map's .enp: the 0x54-entry {id, offset} table and every record it names
 * (the formations are bytes). Also the world map's container of .enp blocks
 * (a099a_ep.enp, route 0x63), told apart by its header: the container's table and
 * every block in it.
 */
int skies_encounter_file_to_host(void *file, unsigned int length);

/*
 * A field map's .ect: eight 0x84-byte route records of halfwords. Also the world
 * map's container of them (a099a.ect): its table and every block in it.
 */
int skies_encounter_table_to_host(void *file, unsigned int length);

/*
 * A ship-battle route's AI rules (field/r%03d%c.tec, ship_route_file_load): whole 0x14-byte
 * rules of halfwords, then {-2, -2} (src/formats/battle_data.c).
 */
int skies_ship_rules_to_host(void *file, unsigned int length);

/*
 * What retail reads past a rule file (a route whose script picks a turn the file has no
 * row for, route 520): zeros the padding from `length` to `aligned` and writes the arena
 * bytes retail had after it into the skies_ship_rules_tail_size() bytes after `aligned`,
 * which the caller allocates. skies_ship_rules_row logs a row past the last one and keeps
 * a row inside what the buffer holds (src/formats/battle_data.c).
 */
unsigned int skies_ship_rules_tail_size(void);
void skies_ship_rules_retail_tail(void *file, unsigned int length, unsigned int aligned);
int skies_ship_rules_row(const void *rules, int row);

/*
 * The bytes from `p` to the end of the most recently converted block that contains
 * it, or 0 when no converted block does. encounter_files_release uses it to copy no more of the
 * .enp than the file holds.
 */
unsigned int skies_battle_bytes_after(const void *p);

#endif
