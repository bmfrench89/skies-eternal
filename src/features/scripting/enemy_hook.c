/*
 * --scripts <dir> and --check-scripts: on-foot enemies decide through their Lua scripts
 * (docs/enemy-scripts.md, decision 0023).
 *
 * battle_ai_assign_enemy_command (src/game/battle/board_ai.c) asks
 * skies_enemy_script_decide before it walks the enemy's disc program. With --scripts,
 * the hook looks up the Lua by the fingerprint of the record's program
 * (enemy_program.h) and runs it, its questions answered by the retail test table
 * ai_tests called with the slot and the member, exactly as the step loop calls it.
 * It returns the command and the picker; the rest of the function (running the picker,
 * mapping the command to an action) is the game's. Without a script for the program,
 * or without --scripts, it returns 0 and the disc's program runs.
 *
 * When a script fails (an error, a result that is not an action, the instruction limit,
 * or stuck(), the disc's error loop), the hook puts back the random-number state and
 * the member's +0x10 word as they were before the script ran, reports the failure once,
 * and lets the disc program decide, for that program, for the rest of the session. A
 * mod can break itself, not the game.
 *
 * --check-scripts runs the Lua in the shadow of the disc program: the hook saves the
 * random-number state (game_rand_state) and the +0x10 word (the tests that take a bit
 * clear it), runs the Lua with each question logged, puts both back and lets the step
 * loop run. When the loop chooses, skies_enemy_script_disc_chose compares the command,
 * the picker, the random-number state and the +0x10 word with the Lua's, and a
 * difference stops the run (FATAL, which tools/run/run.py catches) with the Lua's
 * questions. The first matching decision and every tenth are logged, so a run shows
 * the check ran. The game plays the disc's choice either way.
 *
 * An enemy's stats (stats = { ... }, enemy_api.h) are written when its record is loaded:
 * config_to_host (src/formats/battle_data.c) calls skies_enemy_record_loaded with each
 * record as the disc holds it, before putting it into host order. With --scripts the hook
 * finds the stats by the record's fingerprint and writes them over the record's first
 * 0x8A bytes (the tables codec, src/features/tables, does the writing: a field the
 * script leaves out keeps the disc's value). Stats that fail are reported once and the
 * disc's stand. With --check-scripts the stats are written to a copy, and a copy that
 * differs from the disc's record stops the run (FATAL); the game keeps the disc's.
 *
 * A field map's formations and encounter rates and the event battles' rows
 * (enemy_tables.h) are written the same way, when battle_data.c converts their block:
 * found by the block's fingerprint, written over a copy, and the copy put in place
 * (--scripts) or compared with the disc's block (--check-scripts).
 */

#include "platform.h"
#include "../../game/include/battle_data.h"
#include "../../game/include/battle_access.h"
#include "../../game/include/game_progress.h"
#include "../../formats/enemy_program.h"
#include "enemy_api.h"
#include "script_api_generated.h"
#include "enemy_tables.h"
#include "mod_islands.h"
#include "mod_rules.h"
#include "scripting.h"
#include "../language/language.h"
#include "tables.h"

#include "lua.h"


#include <stdint.h>
#include <time.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MODULE "skies::scripts"

/* The retail test table (board_ai.c declares it with the member's own type). */
extern int (*ai_tests[])(int slot, void *member);
/* game_rand's state (src/engine/platform/stdlib.c). */
extern int game_rand_state;
extern int game_rand(void);
extern SkiesBattleMember *battle_members[]; /* host pointers, slots 0-3 the party, 4-11 enemies */
extern int battle_slot_is_able(int index); /* the slot holds a member who still stands */
extern int file_exists_on_disc(const char *path);

/* ship_hook.c */
int skies_ship_scripts_open(const char *dir, int check);

/* What the scripts' `game` table reads (enemy_api.h, SkiesEnemyGame): the event flags
 * (0xD58 bytes, symbols.txt), the scripts' byte table (0x120 bytes, the save's) and the
 * party record. */
extern unsigned int event_flag_bits[];
extern signed char script_byte_variables[];

static int read_flag(int number) {
    return number >= 0 && number < 0xD58 * 8 ? (int)((event_flag_bits[number >> 5] >> (number & 0x1F)) & 1u) : 0;
}

/* As a field script reads byte.bN: signed. */
static int read_byte(int index) { return index >= 0 && index < 0x120 ? script_byte_variables[index] : 0; }

static int read_level(int member) { return member >= 0 && member <= 5 ? game_progress.characters[member].level : 0; }

static int read_party(int slot) { return slot >= 0 && slot < 4 ? game_progress.party[slot] : -1; }

static const SkiesEnemyGame game_readers = {read_flag, read_byte, read_level, read_party};

static char folder[1024];
static int enabled;
static int checking;
static lua_State *state;

/* A row function of a mod's event_battles patch that failed: its row is left (enemy_tables.h). */
static void warn_row(const char *message) {
    skies_log(SKIES_LOG_ERROR, MODULE, "epevent.evp: %s", message);
}

/* Programs whose script failed this session: the disc program decides for them. */
#define FAILED_SLOTS 64
#include "../savestate/kept_begin.h" /* save states keep what stands for the battle's records */
static uint64_t failed[FAILED_SLOTS];
static int failed_count;
#include "../savestate/kept_end.h"

static unsigned long decisions;
static unsigned long checked;

/* The stats layout (config/game_tables.json's "enemy"), and the records' stats checked. */
static const SkiesTableDef *stats_layout;
static unsigned long stats_checked;
static unsigned long tables_checked;

void skies_scripts_configure(const char *directory) {
    snprintf(folder, sizeof(folder), "%s", directory);
    enabled = 1;
}

/* The scripts folder (--scripts, or the port's own by default), or NULL under --no-scripts.
 * Its mods' files/ folders give disc files (src/features/modfiles/mod_files.c). */
const char *skies_scripts_folder(void) { return folder[0] != 0 ? folder : NULL; }

/* Scripts by default (design step 6): the folder is the port's own, and the field scripts
 * stay behind an explicit --scripts until they have passed their own soaks. */
static int by_default;

void skies_scripts_configure_default(void) {
    const char *own = skies_user_folder();
    if (own == NULL) {
        skies_log(SKIES_LOG_WARNING, MODULE, "no folder of the port's own: the disc's enemy programs play");
        return;
    }
    snprintf(folder, sizeof(folder), "%sscripts", own);
    enabled = 1;
    by_default = 1;
    skies_bundled_mods_install(folder);
}

/* Whether <dir>/retail was written by this converter (its extraction.txt says so). */
static int extraction_current(const char *dir) {
    char path[1200], line[128];
    int version = -1;
    FILE *file;
    snprintf(path, sizeof(path), "%s/retail/extraction.txt", dir);
    file = fopen(path, "rb");
    if (file == NULL) {
        return 0;
    }
    while (fgets(line, sizeof(line), file) != NULL) {
        if (sscanf(line, "converter %d", &version) == 1) {
            break;
        }
    }
    fclose(file);
    return version == SKIES_ENEMY_CONVERTER_VERSION;
}

/* Converts the disc's scripts into <dir>/retail as --extract-scripts would, through a
 * folder of this process's own and a rename, so two copies of the game starting at once
 * (the replay suite) never read a half-written folder. A mods/ folder beside it is left
 * alone. Returns 0 when the extraction failed or could not be put in place. */
static int extract_default(const char *dir) {
    char temp[1200], fresh[1300], retail[1200], old[1200];
    unsigned long tag = (unsigned long)time(NULL) ^ ((unsigned long)(uintptr_t)&tag >> 4);
    int ok;

    skies_log(SKIES_LOG_INFO, MODULE,
              "converting your disc's enemy scripts into %s/retail (once; again after an update that changes "
              "them). --no-scripts skips this.", dir);
    snprintf(temp, sizeof(temp), "%s/.extract-%lx", dir, tag);
    snprintf(fresh, sizeof(fresh), "%s/retail", temp);
    snprintf(retail, sizeof(retail), "%s/retail", dir);
    snprintf(old, sizeof(old), "%s/.old-%lx", dir, tag);
    skies_script_remove_tree(temp);
    skies_progress_begin();
    ok = skies_extract_scripts(temp) && !skies_scripts_left();
    skies_progress_end();
    if (ok && !extraction_current(dir)) {
        skies_script_rename(retail, old); /* fails harmlessly when there is none */
        ok = skies_script_rename(fresh, retail) || extraction_current(dir);
        skies_script_remove_tree(old);
    }
    skies_script_remove_tree(temp);
    return ok && extraction_current(dir);
}

void skies_scripts_check_enable(void) { checking = 1; }

static void report(int level, const char *message) {
    SkiesLogLevel levels[] = {SKIES_LOG_INFO, SKIES_LOG_WARNING, SKIES_LOG_ERROR};
    skies_log(levels[level < 0 || level > 2 ? 2 : level], MODULE, "%s", message);
}

/* Loads <dir>/retail (what --extract-scripts wrote). Returns 0 when --scripts names a
 * folder with nothing to load. */
int skies_scripts_load(void) {
    char retail[1100];

    skies_script_set_reporter(report);
    if (!enabled) {
        if (checking) {
            skies_log(SKIES_LOG_ERROR, MODULE, "--check-scripts needs the scripts (it cannot go with --no-scripts)");
            return 0;
        }
        return 1;
    }
    if (by_default && !extraction_current(folder) && !extract_default(folder)) {
        if (skies_scripts_left()) {
            return 0;
        }
        skies_log(SKIES_LOG_WARNING, MODULE,
                  "the enemy scripts could not be converted into %s: the disc's enemy programs play", folder);
        enabled = 0;
        if (checking) {
            skies_log(SKIES_LOG_ERROR, MODULE, "--check-scripts needs the scripts");
            return 0;
        }
        skies_script_set_reporter(report);
        return 1;
    }
    skies_script_set_reporter(report);
    snprintf(retail, sizeof(retail), "%s/retail", folder);
    if (!by_default && !checking && skies_language_is_mod() && !skies_script_is_folder(retail)) {
        /* A folder with a language in it and nothing converted: enough to play the language. */
        skies_log(SKIES_LOG_WARNING, MODULE, "no enemy scripts in %s: the disc's enemy programs play", folder);
        enabled = 0;
        return 1;
    }
    state = skies_script_open(folder);
    if (state == NULL) {
        skies_log(SKIES_LOG_ERROR, MODULE, "Lua could not start");
        return 0;
    }
    skies_enemy_api_install(state);
    skies_enemy_game_set(&game_readers);
    skies_enemy_tables_warn = warn_row; /* a story-battle row's function that fails (fork) */
    /* The schema's constant sets (element.red, ...) and the generated ones the folder has
     * (names/items.lua, which the drops name; the scripts' own moves and spells). */
    skies_tables_install_constants(state, retail);
    stats_layout = skies_tables_layout("enemy");
    if (skies_enemy_scripts_load_with_mods(state, folder) == 0) {
        skies_log(SKIES_LOG_ERROR, MODULE,
                  "no enemy scripts in %s: run the game once with --extract-scripts %s to convert them from your disc",
                  retail, folder);
        return 0;
    }
    /* The mods' rules (mod_rules.h): numbers of the game's code a mod may change. */
    skies_mod_rules_load(folder);
    /* The islands the mods put on the world map (mod_islands.h); their landings are functions of its scripts. */
    skies_mod_islands_load(folder);
    /* The ship battles' scripts, in a state of their own (ship_hook.c). */
    if (!skies_ship_scripts_open(folder, checking)) {
        skies_log(SKIES_LOG_ERROR, MODULE, "Lua could not start for the ship battles");
        return 0;
    }
    /* The field scripts, compiled as field_script_load loads them (field_hook.c): all of
     * them with --scripts, otherwise only the ones a mod brings (by_default above). */
    if (!skies_field_scripts_open(retail, folder, by_default)) {
        skies_log(SKIES_LOG_ERROR, MODULE, "Lua could not start for the field scripts");
        return 0;
    }
    if (checking) {
        skies_log(SKIES_LOG_INFO, MODULE,
                  "--check-scripts: each enemy decision and enemy ship play runs the disc's program beside the Lua");
    }
    return 1;
}

static int has_failed(uint64_t fingerprint) {
    for (int i = 0; i < failed_count; i++) {
        if (failed[i] == fingerprint) {
            return 1;
        }
    }
    return 0;
}

/* --------------------------------------------------------------------------- */
/* The game's answers */

typedef struct Asking {
    int slot;
    void *member;
    int count;
    short index[64];
    unsigned char answer[64];
} Asking;

static int ask_game(void *context, int index) {
    Asking *asking = context;
    int answer = ai_tests[index](asking->slot, asking->member) != 0;
    if (asking->count < 64) {
        asking->index[asking->count] = (short)index;
        asking->answer[asking->count] = (unsigned char)answer;
    }
    asking->count++;
    return answer;
}

/* self.hp_percent() (fork): the member's HP (+0x14) over its maximum (+0x18). */
static int member_hp_percent(void *context) {
    const SkiesBattleMember *member = ((Asking *)context)->member;
    long long percent;
    if (member->hp_max <= 0) {
        return 0;
    }
    percent = (long long)member->hp * 100 / member->hp_max;
    return percent < 0 ? 0 : percent > 100 ? 100 : (int)percent;
}

/* self.set_elements(...) (fork): the member's element ratings, the live ones the damage
 * reads (+0x28) and the base they are rebuilt from (+0xBC). Not while checking: the shadow
 * run must leave the battle as it found it. */
static void member_set_elements(void *context, const int ratings[6]) {
    SkiesBattleMember *member = ((Asking *)context)->member;
    if (checking) {
        return;
    }
    for (int i = 0; i < 6; i++) {
        member->values[i] = (short)ratings[i];
        member->base_values[i] = (short)ratings[i];
    }
}

/* self.show_part(...) (fork): a part of the enemy's own copy of its model, shown or not from now on.
 * Not while checking, as above. An actor that is not there yet, or a model with fewer parts, is left
 * alone. */
static void member_show_part(void *context, int number, int shown) {
    if (!checking) {
        battle_slot_show_part(((Asking *)context)->slot, number, shown);
    }
}

/* Whether party slot `slot` stands with any of these status bits. */
static int party_member_has(int slot, unsigned int bits) {
    return battle_slot_is_able(slot) != 0 && (battle_members[slot]->status & bits) != 0;
}

/* party.count_with_status(...) (fork) */
static int members_with_status(void *context, unsigned int bits) {
    int count = 0;
    (void)context;
    for (int slot = 0; slot < 4; slot++) {
        count += party_member_has(slot, bits);
    }
    return count;
}

static void write_questions(const Asking *asking, char *out, size_t size) {
    size_t n = 0;
    out[0] = 0;
    for (int i = 0; i < asking->count && i < 64 && n + 48 < size; i++) {
        n += (size_t)snprintf(out + n, size - n, "%s%s=%s", i ? ", " : "", skies_api_tests[asking->index[i]].lua,
                              asking->answer[i] ? "yes" : "no");
    }
    if (asking->count == 0) {
        snprintf(out, size, "no questions");
    }
}

/* The shadow run's result, waiting for the disc program's choice. */
static struct {
    int pending;
    int slot;
    int result;
    int command;
    int picker;
    int random_after;
    unsigned int word_after;
    uint64_t fingerprint;
    Asking asking;
    char error[512];
} shadow;

/* --------------------------------------------------------------------------- */
/* Records with an ai of their own (patch.enemy's own_ai)
 *
 * The decision hook has the member's record in host order, its stats already written, and
 * not where it was loaded from. So when such a record is loaded, its address and the
 * fingerprint of its bytes as loaded (disc order, stats written) are kept with its scope
 * (skies_enemy_record_scope), which names the ai. A decision finds its record by
 * address (the ecinit/ebinit and epevent buffers stay put through a battle) and, where
 * the game has copied the block (a field map's enemies, enemy-scripts.md), by those bytes;
 * records that load the same bytes for two scopes are reported and play their program's
 * ai. A record converted at a kept address replaces what was kept there. */

#define OWN_SLOTS 256
#include "../savestate/kept_begin.h"
static struct {
    const unsigned char *at;
    uint64_t loaded;
    uint64_t scope;
} own[OWN_SLOTS];
static int own_used;
static int own_next;
#include "../savestate/kept_end.h"
static int own_ambiguous_reported;

static void own_forget(const unsigned char *record) {
    for (int i = 0; i < own_used; i++) {
        if (own[i].at == record) {
            own[i].at = NULL;
            own[i].loaded = 0;
            own[i].scope = 0;
        }
    }
}

static void own_remember(const unsigned char *record, uint64_t scope) {
    int slot = -1;
    for (int i = 0; i < own_used && slot < 0; i++) {
        if (own[i].at == NULL) {
            slot = i;
        }
    }
    if (slot < 0) {
        slot = own_used < OWN_SLOTS ? own_used++ : own_next++ % OWN_SLOTS;
    }
    own[slot].at = record;
    own[slot].loaded = skies_enemy_record_fingerprint(record);
    own[slot].scope = scope;
}

/* The scope whose own_ai the member's record plays, or 0. */
static uint64_t own_scope(const SkiesEnemyConfig *config) {
    unsigned char disc[SKIES_ENEMY_RECORD_SIZE];
    uint64_t loaded, found = 0;
    int i;

    if (own_used == 0) {
        return 0;
    }
    memcpy(disc, config, sizeof(disc));
    skies_enemy_config_swap(disc);
    loaded = skies_enemy_record_fingerprint(disc);
    for (i = 0; i < own_used; i++) {
        if (own[i].at == (const unsigned char *)config && own[i].loaded == loaded) {
            return own[i].scope;
        }
    }
    for (i = 0; i < own_used; i++) {
        if (own[i].at == NULL || own[i].loaded != loaded) {
            continue;
        }
        if (found != 0 && found != own[i].scope) {
            if (!own_ambiguous_reported) {
                own_ambiguous_reported = 1;
                skies_log(SKIES_LOG_WARNING, MODULE,
                          "an enemy record copied from where it was loaded matches records with different own_ai; "
                          "it plays its program's ai");
            }
            return 0;
        }
        found = own[i].scope;
    }
    return found;
}

/* --------------------------------------------------------------------------- */
/* The hooks */

/*
 * Called by battle_ai_assign_enemy_command for an enemy without status 0x800, before its
 * step loop. Returns 1 with the command and the picker (-1 the enemy itself) when the
 * Lua decided; 0 lets the disc program run.
 */
int skies_enemy_script_decide(int slot, void *member, short *command, short *picker) {
    SkiesBattleMember *record = member;
    const SkiesEnemyConfig *config;
    uint64_t fingerprint;
    int random_before = game_rand_state;
    unsigned int word_before;
    int result, chosen_command = 0, chosen_picker = -1;
    char error[512];
    Asking asking;
    SkiesEnemyAiBackend backend = {ask_game, &asking, member_hp_percent, member_set_elements,
                                   member_show_part, members_with_status};

    shadow.pending = 0;
    if (state == NULL) {
        return 0;
    }
    config = HOST(record->config);
    fingerprint = own_scope(config);
    if (fingerprint == 0) {
        fingerprint = skies_enemy_program_fingerprint(&config->steps_8A[0][0]);
    }
    if (has_failed(fingerprint) || !skies_enemy_ai_has(state, fingerprint)) {
        return 0;
    }
    word_before = record->round_flags;
    memset(&asking, 0, sizeof(asking));
    asking.slot = slot;
    asking.member = member;
    error[0] = 0;
    result = skies_enemy_ai_decide(state, fingerprint, &backend, &chosen_command, &chosen_picker, error, sizeof(error));
    decisions++;

    if (checking) {
        shadow.pending = 1;
        shadow.slot = slot;
        shadow.result = result;
        shadow.command = chosen_command;
        shadow.picker = chosen_picker;
        shadow.random_after = game_rand_state;
        shadow.word_after = record->round_flags;
        shadow.fingerprint = fingerprint;
        shadow.asking = asking;
        snprintf(shadow.error, sizeof(shadow.error), "%s", error);
        game_rand_state = random_before;
        record->round_flags = word_before;
        return 0;
    }
    if (result == SKIES_AI_DECIDED) {
        *command = (short)chosen_command;
        *picker = (short)chosen_picker;
        return 1;
    }
    /* The disc program decides, from the state the script found. */
    game_rand_state = random_before;
    record->round_flags = word_before;
    if (failed_count < FAILED_SLOTS) {
        failed[failed_count++] = fingerprint;
    }
    if (result == SKIES_AI_STUCK) {
        skies_log(SKIES_LOG_WARNING, MODULE,
                  "program %016llx: the script reached stuck() (the disc program's error loop); the disc program "
                  "decides for it from now on",
                  (unsigned long long)fingerprint);
    } else {
        skies_log(SKIES_LOG_ERROR, MODULE, "%s; the disc program decides for it from now on", error);
    }
    return 0;
}

/*
 * Called by battle_ai_assign_enemy_command for a picker past the disc's table: one of the
 * scripts' own (SKIES_ENEMY_PICK_WITH_STATUS), a random party member who stands with the
 * status bit. With nobody under it the whole party is asked, as by the disc's pickers, and
 * with nobody standing the answer is -1, the enemy itself.
 */
int skies_enemy_script_pick(int picker) {
    const unsigned int bit = 1u << ((picker - SKIES_ENEMY_PICK_WITH_STATUS) & 31);
    const int anyone = members_with_status(NULL, bit) == 0;
    int candidates[4], count = 0;

    for (int slot = 0; slot < 4; slot++) {
        if (anyone ? battle_slot_is_able(slot) != 0 : party_member_has(slot, bit)) {
            candidates[count++] = slot;
        }
    }
    return count != 0 ? candidates[game_rand() % count] : -1;
}

/*
 * Called as a round begins, the first included, before the party chooses its commands
 * (battle_phase_init and battle_phase_upkeep, mld_references.c): every enemy that stands and
 * has a round_begins (patch.enemy, fork) plays it. The enemies are asked for their commands
 * only once the party has chosen, so what the player should choose by, ratings above all (the
 * second screen's chips show them), is set here. Not while checking: the disc's programs
 * decide then, and the battle is left as it is.
 */
void skies_enemy_round_begins(void) {
    if (state == NULL || checking) {
        return;
    }
    for (int slot = 4; slot < 12; slot++) {
        SkiesBattleMember *member = battle_members[slot];
        const int random_before = game_rand_state;
        unsigned int word_before;
        uint64_t scope;
        char error[512];
        Asking asking;
        SkiesEnemyAiBackend backend = {ask_game, &asking, member_hp_percent, member_set_elements,
                                       member_show_part, members_with_status};

        if (!battle_slot_is_able(slot)) {
            continue;
        }
        scope = own_scope(HOST(member->config));
        if (scope == 0 || has_failed(scope)) {
            continue;
        }
        word_before = member->round_flags;
        memset(&asking, 0, sizeof(asking));
        asking.slot = slot;
        asking.member = member;
        if (skies_enemy_round_play(state, scope, &backend, error, sizeof(error)) == SKIES_AI_FAILED) {
            /* As when its ai fails (above): the disc program has the enemy from here. */
            game_rand_state = random_before;
            member->round_flags = word_before;
            if (failed_count < FAILED_SLOTS) {
                failed[failed_count++] = scope;
            }
            skies_log(SKIES_LOG_ERROR, MODULE, "%s; the disc program decides for it from now on", error);
        }
    }
}

/* Keeps the record's own_ai, if it has one, once its stats are written (above): the one
 * for its place (patch.enemy's `here`) before the one for every copy. */
static void own_loaded(unsigned char *record, uint64_t fingerprint, int in, uint64_t place) {
    uint64_t scope;
    if (checking) {
        return;
    }
    own_forget(record);
    scope = skies_enemy_record_scope_at(fingerprint, in, place);
    if (place != 0 && skies_enemy_ai_has(state, scope)) {
        own_remember(record, scope);
        return;
    }
    scope = skies_enemy_record_scope(fingerprint, in);
    if (skies_enemy_ai_has(state, scope)) {
        own_remember(record, scope);
    }
}

#include "../savestate/kept_begin.h"
/* The field map block whose enemies are loading: its formations' fingerprint
 * (skies_enemy_formations_loaded runs just before a block's records are converted). */
static uint64_t field_place;

/* The battle file whose record loads next (skies_enemy_config_file), used once. */
static uint64_t config_place;
#include "../savestate/kept_end.h"

void skies_enemy_config_file(const char *path) { config_place = path != NULL ? skies_enemy_file_place(path) : 0; }

/* The enemies the mods add to epevent.evp (patch.enemy's copy_of): where each copy sits in
 * the file last loaded, and its id. */
#define ADDED_MAX 32
#define EVENT_TABLE_ENTRIES 0xC8u

static const unsigned char *added_records[ADDED_MAX];
static int added_ids[ADDED_MAX];
static int added_sources[ADDED_MAX];
static int added_kinds[ADDED_MAX]; /* whose model, records and effects it uses: the source, or its own */
static int added_count;

/* The game names a model file by its enemy's kind, MG%03d from 0x80 up. */
#define MODEL_KIND(number) ((number) + 0x80)

/* The enemy ids the file last loaded names in its table, copies included (set by
 * skies_enemy_events_add), for the summons that bring another enemy. */
static unsigned char event_ids[32];
static int event_ids_known;

static uint32_t big32(const unsigned char *at) {
    return (uint32_t)at[0] << 24 | (uint32_t)at[1] << 16 | (uint32_t)at[2] << 8 | at[3];
}

static void put_big32(unsigned char *at, uint32_t value) {
    at[0] = (unsigned char)(value >> 24);
    at[1] = (unsigned char)(value >> 16);
    at[2] = (unsigned char)(value >> 8);
    at[3] = (unsigned char)value;
}

/* The kind that names the files of an added enemy's model: its own (patch.enemy's model),
 * when all of them are there (a battle needs all three), else the source's. */
static int added_kind(int id, int source) {
    static const char *const parts[] = {".MLD", ".STD", "0.STD"};
    int model = skies_enemy_event_addition_model(id);

    if (model == 0) {
        return source;
    }
    for (int i = 0; i < 3; i++) {
        char path[32];
        snprintf(path, sizeof(path), "/BCHARA/MG%03d%s", model, parts[i]);
        if (!file_exists_on_disc(path)) {
            skies_log(SKIES_LOG_ERROR, MODULE, "epevent.evp: enemy %d has no model %d (%s is missing); it wears "
                      "enemy %d's", id, model, path, source);
            return source;
        }
    }
    return MODEL_KIND(model);
}

unsigned int skies_enemy_events_room(void) {
    int pairs[ADDED_MAX][2];
    int n;
    if (state == NULL || checking) {
        return 0;
    }
    n = skies_enemy_event_additions(pairs, ADDED_MAX);
    return n > 0 ? 4u + (unsigned int)n * SKIES_ENEMY_RECORD_SIZE : 0;
}

unsigned int skies_enemy_events_add(unsigned char *file, unsigned int length, unsigned int capacity) {
    int pairs[ADDED_MAX][2];
    int n, k;
    unsigned int at = (length + 3u) & ~3u;

    added_count = 0;
    event_ids_known = 0;
    if (state == NULL || checking || length < EVENT_TABLE_ENTRIES * 8u) {
        return length;
    }
    n = skies_enemy_event_additions(pairs, ADDED_MAX);
    for (k = 0; k < n; k++) {
        uint32_t source = 0, free_entry = EVENT_TABLE_ENTRIES, i;
        int taken = 0;
        for (i = 0; i < EVENT_TABLE_ENTRIES; i++) {
            int32_t id = (int32_t)big32(file + i * 8u);
            if (id == pairs[k][0]) {
                taken = 1;
            } else if (id == pairs[k][1] && source == 0) {
                source = big32(file + i * 8u + 4u);
            } else if (id == -1 && free_entry == EVENT_TABLE_ENTRIES) {
                free_entry = i;
            }
        }
        if (taken || source == 0 || source > length || length - source < SKIES_ENEMY_RECORD_SIZE ||
            free_entry == EVENT_TABLE_ENTRIES || at + SKIES_ENEMY_RECORD_SIZE > capacity) {
            skies_log(SKIES_LOG_ERROR, MODULE, "epevent.evp: enemy %d (a copy of %d) is left out: %s", pairs[k][0],
                      pairs[k][1],
                      taken                                  ? "the file has that id"
                      : source == 0                          ? "the file has no enemy to copy"
                      : free_entry == EVENT_TABLE_ENTRIES    ? "its table is full"
                      : at + SKIES_ENEMY_RECORD_SIZE > capacity ? "no room"
                                                             : "the record to copy is outside the file");
            continue;
        }
        memcpy(file + at, file + source, SKIES_ENEMY_RECORD_SIZE);
        put_big32(file + free_entry * 8u, (uint32_t)pairs[k][0]);
        put_big32(file + free_entry * 8u + 4u, at);
        added_records[added_count] = file + at;
        added_ids[added_count] = pairs[k][0];
        added_sources[added_count] = pairs[k][1];
        added_kinds[added_count] = added_kind(pairs[k][0], pairs[k][1]);
        added_count++;
        skies_log(SKIES_LOG_INFO, MODULE, "epevent.evp: enemy %d, a copy of %d, from the mods", pairs[k][0],
                  pairs[k][1]);
        at += SKIES_ENEMY_RECORD_SIZE;
    }
    memset(event_ids, 0, sizeof(event_ids));
    for (uint32_t i = 0; i < EVENT_TABLE_ENTRIES; i++) {
        int32_t id = (int32_t)big32(file + i * 8u);
        if (id >= 0 && id < 256) {
            event_ids[id >> 3] |= (unsigned char)(1u << (id & 7));
        }
    }
    event_ids_known = 1;
    return added_count > 0 ? at : length;
}

/* The story battles' rows: from +0x640, 0x25 bytes each (a group, then 12 {kind, x, y}, of
 * which 4 to 10 are enemies), up to the first record the table names. */
#define EVENT_ROWS_AT 0x640u
#define EVENT_ROW_SIZE 0x25u
_Static_assert(EVENT_ROW_SIZE == SKIES_EVENT_ROW_SIZE && SKIES_EVENT_ROWS_ALL - 1 == SKIES_EVENT_ROW_LAST,
               "the story battles' rows, for the scripts (enemy_tables.h) and the game (battle_data.h)");

/* Empties the row's enemy slots that name `id`. */
static void row_drop_enemy(unsigned char *bytes, unsigned int row, int id) {
    unsigned char *slot = bytes + 1u + 4u * 3u;
    for (int s = 4; s <= 10; s++, slot += 3) {
        if (slot[0] == (unsigned char)id) {
            slot[0] = 0xFF;
            slot[1] = 0xFF;
            slot[2] = 0xFF;
            skies_log(SKIES_LOG_ERROR, MODULE,
                      "epevent.evp: story battle %u loses enemy %d (slot %d): a mod's copy_of did not add it", row, id,
                      s);
        }
    }
}

void skies_enemy_events_drop_missing(unsigned char *file, unsigned int length) {
    int ids[ADDED_MAX * 2];
    int n, k;
    uint32_t rows_end = length, i;

    if (state == NULL || checking || length < EVENT_ROWS_AT) {
        return;
    }
    n = skies_enemy_event_wanted(ids, ADDED_MAX * 2);
    for (i = 0; i < EVENT_TABLE_ENTRIES; i++) {
        uint32_t offset = big32(file + i * 8u + 4u);
        if ((int32_t)big32(file + i * 8u) != -1 && offset >= EVENT_ROWS_AT && offset < rows_end) {
            rows_end = offset;
        }
    }
    for (k = 0; k < n; k++) {
        int held = 0;
        uint32_t row;
        if (ids[k] < 0 || ids[k] > 0xFE) {
            continue;
        }
        for (i = 0; i < EVENT_TABLE_ENTRIES && !held; i++) {
            held = (int32_t)big32(file + i * 8u) == ids[k];
        }
        if (held) {
            continue;
        }
        /* A row naming an enemy the file lacks would start a battle with no record for it
         * (battle_enemy_config_lookup finds none) and no model; the slot is emptied as the
         * rows' unused ones are. */
        for (row = 0; EVENT_ROWS_AT + (row + 1) * EVENT_ROW_SIZE <= rows_end; row++) {
            row_drop_enemy(file + EVENT_ROWS_AT + row * EVENT_ROW_SIZE, row, ids[k]);
        }
        for (row = SKIES_EVENT_ROWS_DISC; row < SKIES_EVENT_ROWS_ALL; row++) { /* and the rows past the file's */
            row_drop_enemy(skies_enemy_event_row_added((int)row, NULL), row, ids[k]);
        }
    }
}

/* A story battle row's party slot of kind 254 (fork): the member standing in that party slot
 * as the battle loads, or nobody when it is empty. The disc's rows name their members (a
 * story battle knows who is with Vyse there); a mod's battle that can be fought at any point
 * of the story takes whoever is in the party, as a random battle does. */
#define EVENT_PARTY_SLOT 254

static void row_fill_party(unsigned char *bytes) {
    unsigned char *slot = bytes + 1u;
    for (int s = 0; s < 4; s++, slot += 3) {
        int member;
        if (slot[0] != EVENT_PARTY_SLOT) {
            continue;
        }
        member = game_progress.party[s];
        if (member >= 0 && member <= 5) {
            slot[0] = (unsigned char)member;
        } else {
            slot[0] = 0xFF;
            slot[1] = 0xFF;
            slot[2] = 0xFF;
        }
    }
}

void skies_enemy_events_fill_party(unsigned char *file, unsigned int length) {
    uint32_t rows_end = length, i;

    if (state == NULL || checking || length < EVENT_ROWS_AT) {
        return;
    }
    for (i = 0; i < EVENT_TABLE_ENTRIES; i++) {
        uint32_t offset = big32(file + i * 8u + 4u);
        if ((int32_t)big32(file + i * 8u) != -1 && offset >= EVENT_ROWS_AT && offset < rows_end) {
            rows_end = offset;
        }
    }
    for (uint32_t row = 0; EVENT_ROWS_AT + (row + 1) * EVENT_ROW_SIZE <= rows_end; row++) {
        row_fill_party(file + EVENT_ROWS_AT + row * EVENT_ROW_SIZE);
    }
    for (int row = SKIES_EVENT_ROWS_DISC; row < SKIES_EVENT_ROWS_ALL; row++) {
        row_fill_party(skies_enemy_event_row_added(row, NULL));
    }
}

/* The game takes story battle `row` (battle_data.h). A row past the file's is handed over as
 * a copy, since the game empties the row's last entry once it has read it. */
void *skies_enemy_event_row(void *file_rows, int row) {
    static unsigned char taken[EVENT_ROW_SIZE];
    int written = 0;
    const unsigned char *added = skies_enemy_event_row_added(row, &written);
    if (added == NULL) {
        return (unsigned char *)file_rows + (size_t)row * EVENT_ROW_SIZE;
    }
    if (!written) {
        skies_log(SKIES_LOG_ERROR, MODULE, "epevent.evp: story battle %d is not on the disc and no mod wrote it", row);
    }
    memcpy(taken, added, sizeof(taken));
    return taken;
}

int skies_enemy_event_summons_fill_fallen(int row) {
    return state != NULL && skies_enemy_event_row_fills_fallen(row);
}

int skies_enemy_event_summons_hp(int row) {
    return state != NULL ? skies_enemy_event_row_summons_hp(row) : 100;
}

/* The enemy a summon of `kind` brings in story battle `row` (fork): what the row's
 * summon_instead names, if the file holds that enemy (a disc's, or a copy that was added;
 * a copy_of that failed leaves it out, and the disc's own spawn stays); else `kind`. */
int skies_enemy_event_summon_kind(int row, int kind) {
    int instead;
    if (state == NULL) {
        return kind;
    }
    instead = skies_enemy_event_row_summon_instead(row, kind);
    if (instead != kind && !(event_ids_known && instead >= 0 && instead < 256 &&
                             (event_ids[instead >> 3] & (1u << (instead & 7))) != 0)) {
        return kind;
    }
    return instead;
}

int skies_enemy_event_model_kind(int kind) {
    for (int i = 0; i < added_count; i++) {
        if (added_ids[i] == kind) {
            return added_kinds[i];
        }
    }
    return kind;
}

int skies_enemy_event_source_kind(int kind) {
    for (int i = 0; kind >= MODEL_KIND(SKIES_ENEMY_MODEL_FIRST) && i < added_count; i++) {
        if (added_kinds[i] == kind) {
            return added_sources[i];
        }
    }
    return kind;
}

/* The place of an epevent record: an added enemy's own, or none. */
static uint64_t added_place(const unsigned char *record) {
    for (int i = 0; i < added_count; i++) {
        if (added_records[i] == record) {
            return skies_enemy_added_place(added_ids[i]);
        }
    }
    return 0;
}

/*
 * Called by config_to_host (src/formats/battle_data.c) with each enemy record it is about
 * to put into host order, in the disc's byte order, and where it sits (SKIES_ENEMY_IN_*).
 * Writes the record's scripted stats over its first 0x8A bytes (--scripts) or compares
 * them with the disc's (--check-scripts), and keeps its own_ai's scope if it has one.
 */
void skies_enemy_record_loaded(unsigned char *record, int in) {
    unsigned char copy[SKIES_ENEMY_RECORD_SIZE];
    const char *where = "?";
    char error[512];
    uint64_t fingerprint;
    int at, written;
    uint64_t place = in == SKIES_ENEMY_IN_FIELD    ? field_place
                     : in == SKIES_ENEMY_IN_CONFIG ? config_place
                                                   : added_place(record);

    if (in == SKIES_ENEMY_IN_CONFIG) {
        config_place = 0;
    }

    if (state == NULL || stats_layout == NULL) {
        return;
    }
    fingerprint = skies_enemy_record_fingerprint(record);
    if (has_failed(fingerprint)) {
        own_loaded(record, fingerprint, in, place);
        return;
    }
    memcpy(copy, record, sizeof(copy));
    written = skies_enemy_stats_write(state, stats_layout, copy, in, place, &where, error, sizeof(error));
    if (written == 0) {
        own_loaded(record, fingerprint, in, place);
        return;
    }
    if (written < 0) {
        if (failed_count < FAILED_SLOTS) {
            failed[failed_count++] = fingerprint;
        }
        skies_log(SKIES_LOG_ERROR, MODULE, "%s: its stats: %s; the disc's stats stand", where, error);
        own_loaded(record, fingerprint, in, place);
        return;
    }
    for (at = 0; at < SKIES_ENEMY_STATS_SIZE && copy[at] == record[at]; at++) {
    }
    if (checking) {
        if (at < SKIES_ENEMY_STATS_SIZE) {
            skies_log(SKIES_LOG_FATAL, MODULE,
                      "--check-scripts: %s: its stats give byte +0x%02X as 0x%02X, the disc's record has 0x%02X", where,
                      at, copy[at], record[at]);
            skies_exit(1);
        }
        stats_checked++;
        if (stats_checked == 1 || stats_checked % 10 == 0) {
            skies_log(SKIES_LOG_INFO, MODULE, "--check-scripts: %lu enemy records' stats, all as the disc's",
                      stats_checked);
        }
        return;
    }
    if (at < SKIES_ENEMY_STATS_SIZE) {
        memcpy(record, copy, SKIES_ENEMY_STATS_SIZE);
        skies_log(SKIES_LOG_INFO, MODULE, "%s: stats from its script", where);
    }
    own_loaded(record, fingerprint, in, place);
}

/* A formations, rates or events block about to be put into host order (enemy_tables.h). */
static void block_loaded(int kind, unsigned char *block, unsigned int length) {
    SkiesEnemyBlock table;
    unsigned char *copy;
    const char *where = "?";
    char error[512];
    size_t at;
    int written;

    if (state == NULL || !skies_enemy_block_find(kind, block, length, &table) || has_failed(table.fingerprint)) {
        return;
    }
    copy = malloc(table.extent);
    if (copy == NULL) {
        return;
    }
    memcpy(copy, block, table.extent);
    written = skies_enemy_block_write(state, &table, copy, &where, error, sizeof(error));
    if (written == 0) {
        if (checking) {
            skies_log(SKIES_LOG_WARNING, MODULE, "--check-scripts: no %s call for this block (%016llx); the disc's play",
                      skies_enemy_block_call(kind), (unsigned long long)table.fingerprint);
        }
        free(copy);
        return;
    }
    if (written < 0) {
        if (failed_count < FAILED_SLOTS) {
            failed[failed_count++] = table.fingerprint;
        }
        skies_log(SKIES_LOG_ERROR, MODULE, "%s: %s; the disc's stand", where, error);
        free(copy);
        return;
    }
    for (at = 0; at < table.extent && copy[at] == block[at]; at++) {
    }
    if (checking) {
        if (at < table.extent) {
            skies_log(SKIES_LOG_FATAL, MODULE,
                      "--check-scripts: %s gives byte +0x%zX of its block as 0x%02X; the disc has 0x%02X", where, at,
                      copy[at], block[at]);
            skies_exit(1);
        }
        tables_checked++;
        if (tables_checked == 1 || tables_checked % 10 == 0) {
            skies_log(SKIES_LOG_INFO, MODULE, "--check-scripts: %lu formation, rate and event tables, all as the disc's",
                      tables_checked);
        }
    } else if (at < table.extent) {
        memcpy(block, copy, table.extent);
        skies_log(SKIES_LOG_INFO, MODULE, "%s: from its script", where);
    }
    free(copy);
}

void skies_enemy_formations_loaded(unsigned char *block, unsigned int length) {
    SkiesEnemyBlock table;
    field_place = state != NULL && skies_enemy_block_find(SKIES_ENEMY_FORMATIONS, block, length, &table)
                      ? table.fingerprint
                      : 0;
    block_loaded(SKIES_ENEMY_FORMATIONS, block, length);
}

void skies_enemy_rates_loaded(unsigned char *block, unsigned int length) {
    block_loaded(SKIES_ENEMY_RATES, block, length);
}

void skies_enemy_events_loaded(unsigned char *block, unsigned int length) {
    block_loaded(SKIES_ENEMY_EVENTS, block, length);
}

/*
 * Called by battle_ai_assign_enemy_command when its step loop reaches a choice step,
 * with the command and the step's `next` (the picker byte). With --check-scripts,
 * compares the shadow run's result with it.
 */
void skies_enemy_script_disc_chose(int slot, void *member, int command, int next) {
    SkiesBattleMember *record = member;
    int picker = (unsigned char)next;
    char questions[2048];

    if (!shadow.pending || shadow.slot != slot) {
        return;
    }
    shadow.pending = 0;
    picker = picker == 0xFF ? -1 : skies_api_pickers[picker + 1].canonical;
    if (shadow.picker >= 0 && shadow.picker < SKIES_API_PICKER_COUNT) {
        shadow.picker = skies_api_pickers[shadow.picker + 1].canonical;
    }
    checked++;
    if (shadow.result == SKIES_AI_DECIDED && shadow.command == command && shadow.picker == picker &&
        shadow.random_after == game_rand_state && shadow.word_after == record->round_flags) {
        if (checked == 1 || checked % 10 == 0) {
            skies_log(SKIES_LOG_INFO, MODULE, "--check-scripts: %lu enemy decisions, all as the disc's", checked);
        }
        return;
    }
    write_questions(&shadow.asking, questions, sizeof(questions));
    skies_log(SKIES_LOG_FATAL, MODULE,
              "--check-scripts: slot %d, program %016llx: the disc program chose command %d with picker %d "
              "(random state %08x, +0x10 word %08x); the Lua %s command %d with picker %d (random state %08x, "
              "+0x10 word %08x) after asking %s%s%s",
              slot, (unsigned long long)shadow.fingerprint, command, picker, (unsigned int)game_rand_state,
              record->round_flags, shadow.result == SKIES_AI_DECIDED ? "chose" : "failed; it had", shadow.command,
              shadow.picker, (unsigned int)shadow.random_after, shadow.word_after, questions,
              shadow.error[0] ? ": " : "", shadow.error);
    skies_exit(1);
}
