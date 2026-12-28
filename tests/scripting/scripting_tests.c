/*
 * Tests of the embedded Lua, the on-foot converter and the path-enumeration checker,
 * the ship-battle rule converter and its round trip, and the enemies' stats through the
 * tables codec (decision 0023, docs/enemy-scripts.md), on made-up programs, rules,
 * records and scripts only.
 * tools/checks.sh builds and runs them under the units-only preset:
 *
 *     cmake --build --preset units-only --target scripting_tests
 *     build/units-only/scripting_tests [-v]
 *
 * -v prints the Lua the converter writes for each made-up program.
 */

#include "enemy_api.h"
#include "enemy_program.h"
#include "enemy_tables.h"
#include "program_check.h"
#include "script_api_generated.h"
#include "scripting.h"
#include "mod_rules.h"
#include "mod_islands.h"
#include "mod_places.h"
#include "ship_api.h"
#include "ship_rules.h"
#include "tables.h"

#include "lauxlib.h"
#include "lua.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int failures;
static int verbose;
static char last_report[4096];
static char reports[16384]; /* every message since the last clear_reports() */

#define CHECK(condition, ...)                                                                                          \
    do {                                                                                                               \
        if (!(condition)) {                                                                                            \
            failures++;                                                                                                \
            printf("FAIL %s:%d: ", __FILE__, __LINE__);                                                                \
            printf(__VA_ARGS__);                                                                                       \
            printf("\n");                                                                                              \
        }                                                                                                              \
    } while (0)

static void capture(int level, const char *message) {
    (void)level;
    snprintf(last_report, sizeof(last_report), "%s", message);
    if (strlen(reports) + strlen(message) + 2 < sizeof(reports)) {
        strcat(reports, message);
        strcat(reports, "\n");
    }
    if (verbose) {
        printf("  [report] %s\n", message);
    }
}

static lua_State *open_state(void) {
    lua_State *L = skies_script_open(SKIES_SCRIPTING_TEST_DATA "/scripts");
    skies_enemy_api_install(L);
    return L;
}

/* Runs `source`; returns whether it compiled and ran, leaving one result (or the error). */
static int run(lua_State *L, const char *source, const char *name) {
    last_report[0] = 0;
    if (!skies_script_compile(L, source, strlen(source), name)) {
        lua_pushstring(L, last_report);
        return 0;
    }
    return skies_script_call(L, 0, 1);
}

/* --------------------------------------------------------------------------- */

static void test_sandbox(void) {
    lua_State *L = open_state();
    static const char *const absent[] = {"io",  "os",    "debug", "package", "load", "loadfile",
                                         "dofile", "collectgarbage", "coroutine", NULL};
    for (int i = 0; absent[i] != NULL; i++) {
        char source[128];
        snprintf(source, sizeof(source), "return %s == nil", absent[i]);
        CHECK(run(L, source, "sandbox.lua") && lua_toboolean(L, -1), "%s is reachable", absent[i]);
        lua_pop(L, 1);
    }
    CHECK(run(L, "return math.random == nil and math.randomseed == nil and string.dump == nil", "sandbox.lua") &&
              lua_toboolean(L, -1),
          "math.random, math.randomseed or string.dump is reachable");
    lua_pop(L, 1);
    CHECK(run(L, "return math.floor(7 / 2) + #string.rep('a', 3) + #table.concat({'x', 'y'})", "sandbox.lua") &&
              lua_tointeger(L, -1) == 8,
          "string, table and math work");
    lua_pop(L, 1);
    /* A file's globals stay in its own environment. */
    CHECK(run(L, "leak = 1 return leak", "a.lua") && lua_tointeger(L, -1) == 1, "a global in a file");
    lua_pop(L, 1);
    CHECK(run(L, "return leak == nil", "b.lua") && lua_toboolean(L, -1), "a file's global reached another file");
    lua_pop(L, 1);
    skies_script_close(L);
}

static void test_errors(void) {
    lua_State *L = open_state();
    CHECK(!run(L, "local a = 1\nlocal b = 2\nlocal c = = 3\n", "bad.lua"), "a syntax error compiled");
    CHECK(strstr(lua_tostring(L, -1), "bad.lua:3:") != NULL, "the syntax error does not name line 3: %s",
          lua_tostring(L, -1));
    lua_pop(L, 1);
    CHECK(!run(L, "\x1bLua\x54\x00", "compiled.lua"), "a precompiled chunk was accepted");
    lua_pop(L, 1);
    CHECK(!run(L, "while true do end", "spin.lua"), "an endless loop returned");
    CHECK(strstr(lua_tostring(L, -1), "instructions") != NULL, "the endless loop's error: %s", lua_tostring(L, -1));
    lua_pop(L, 1);
    CHECK(!run(L, "local t = {} for i = 1, 1e9 do t[i] = string.rep('x', 4096) .. i end", "hog.lua"),
          "an allocation past the memory limit succeeded");
    CHECK(strstr(lua_tostring(L, -1), "memory") != NULL || strstr(lua_tostring(L, -1), "instructions") != NULL,
          "the memory hog's error: %s", lua_tostring(L, -1));
    lua_pop(L, 1);
    CHECK(!run(L, "\nlocal x = 1\nerror('boom')", "raise.lua"), "error() returned");
    CHECK(strstr(lua_tostring(L, -1), "raise.lua:3: boom") != NULL, "the runtime error: %s", lua_tostring(L, -1));
    lua_pop(L, 1);
    skies_script_close(L);
}

static void test_constants(void) {
    static const SkiesScriptConstant moves[] = {{"rock_toss", 12}, {"dust_cloud", 40}};
    lua_State *L = open_state();
    char name[64];

    skies_script_set_constants(L, "moves", moves, 2);
    CHECK(run(L, "return moves.rock_toss", "ok.lua") && lua_tointeger(L, -1) == 12, "moves.rock_toss");
    lua_pop(L, 1);
    CHECK(!run(L, "local x = 1\n\nreturn moves.rok_toss", "typo.lua"), "a misspelt constant compiled");
    CHECK(strstr(lua_tostring(L, -1), "typo.lua:3:") != NULL && strstr(lua_tostring(L, -1), "rock_toss") != NULL,
          "the misspelling's error names the line and the closest name: %s", lua_tostring(L, -1));
    lua_pop(L, 1);
    /* Strings and comments mentioning a missing name are not references. */
    CHECK(run(L, "-- moves.nothing\nlocal s = 'moves.nothing' return #s", "text.lua"), "a name in a string");
    lua_pop(L, 1);
    /* An alias escapes the load-time check; the read fails when it runs. */
    CHECK(!run(L, "local m = moves return m.nothing", "alias.lua"), "a missing name read through an alias");
    CHECK(strstr(lua_tostring(L, -1), "no move named 'nothing'") != NULL, "the alias's error: %s",
          lua_tostring(L, -1));
    lua_pop(L, 1);
    CHECK(!run(L, "moves.new_one = 3", "write.lua"), "a write to moves");
    lua_pop(L, 1);

    skies_script_constant_name("Thunder of Fury", name, sizeof(name));
    CHECK(strcmp(name, "thunder_of_fury") == 0, "constant name %s", name);
    skies_script_constant_name("Dragon's Breath!", name, sizeof(name));
    CHECK(strcmp(name, "dragons_breath") == 0, "constant name %s", name);
    skies_script_constant_name("  Rock-Toss  ", name, sizeof(name));
    CHECK(strcmp(name, "rock_toss") == 0, "constant name %s", name);
    skies_script_constant_name("1000 Arrows", name, sizeof(name));
    CHECK(strcmp(name, "_1000_arrows") == 0, "constant name %s", name);
    skies_script_close(L);
}

/* --------------------------------------------------------------------------- */
/* Made-up programs */

typedef struct Step {
    short kind, index, next;
} Step;

static void program_of(const Step *steps, int count, short program[SKIES_PROGRAM_VALUES]) {
    for (int i = 0; i < SKIES_PROGRAM_STEPS; i++) {
        program[i * 3] = i < count ? steps[i].kind : -1;
        program[i * 3 + 1] = i < count ? steps[i].index : -1;
        program[i * 3 + 2] = i < count ? steps[i].next : -1;
    }
    program[SKIES_PROGRAM_VALUES - 1] = -1;
}

static int test_names(void *context, int is_spell, int number, char *out, size_t size) {
    (void)context;
    if (!is_spell && number == 12) {
        snprintf(out, size, "moves.rock_toss");
        return 1;
    }
    if (is_spell && number == 1) {
        snprintf(out, size, "spells.sacri");
        return 1;
    }
    return 0;
}

/* Converts, compiles and checks a program; returns the converted text (freed by the
 * caller) or NULL when the converter refused it. */
static char *convert_and_check(lua_State *L, const char *what, const Step *steps, int count, int expect_complete) {
    short program[SKIES_PROGRAM_VALUES];
    char reason[256], *lua, *chunk;
    SkiesProgramCheck check;
    size_t length;

    program_of(steps, count, program);
    lua = skies_enemy_program_to_lua(program, test_names, NULL, 0, reason, sizeof(reason));
    if (lua == NULL) {
        return NULL;
    }
    if (verbose) {
        printf("-- %s\nreturn %s\n\n", what, lua);
    }
    length = strlen(lua) + 16;
    chunk = malloc(length);
    snprintf(chunk, length, "return %s", lua);
    CHECK(run(L, chunk, what), "%s: the converted Lua does not compile: %s\n%s", what, lua_tostring(L, -1), lua);
    free(chunk);
    if (lua_isfunction(L, -1)) {
        CHECK(skies_enemy_program_check(L, program, &check), "%s: %s\n%s", what, check.message, lua);
        CHECK(check.complete == expect_complete, "%s: complete %d after %d paths", what, check.complete, check.paths);
        if (verbose) {
            printf("   %s: %d paths%s%s\n", what, check.paths, check.complete ? "" : ", not finished",
                   check.deep ? ", some to the depth limit" : "");
        }
    } else {
        lua_pop(L, 1);
    }
    return lua;
}

static void test_converter(void) {
    static const SkiesScriptConstant moves[] = {{"rock_toss", 12}};
    static const SkiesScriptConstant spells[] = {{"sacri", 1}};
    lua_State *L = open_state();
    char *lua;

    skies_script_set_constants(L, "moves", moves, 1);
    skies_script_set_constants(L, "spells", spells, 1);

    /* The design's made-up example. */
    {
        static const Step steps[] = {{0, 11, 4}, {0, 2, 6}, {0, 30, 4}, {0, 25, 7},
                                     {1, 12, 2}, {1, 551, -1}, {1, 550, 4}};
        lua = convert_and_check(L, "example.lua", steps, 7, 1);
        CHECK(lua != NULL && strstr(lua, "local step4") != NULL && strstr(lua, "battle.round_is(1)") != NULL &&
                  strstr(lua, "move(moves.rock_toss, target.random_party())") != NULL &&
                  strstr(lua, "return guard()") != NULL && strstr(lua, "always") == NULL,
              "example: %s", lua ? lua : "(refused)");
        free(lua);
    }
    /* A loop: ask until a roll passes. */
    {
        static const Step steps[] = {{0, 25, 3}, {0, 30, 1}, {1, 550, 2}};
        lua = convert_and_check(L, "loop.lua", steps, 3, 1);
        CHECK(lua != NULL && strstr(lua, "return step1()") != NULL, "loop: %s", lua ? lua : "(refused)");
        free(lua);
    }
    /* A loop with two questions in it, both of which go round again: 2^n paths of n
     * questions, which the walk covers by the pairs of steps it meets. */
    {
        static const Step steps[] = {{0, 25, 4}, {0, 22, 1}, {0, 30, 1}, {1, 551, -1}};
        lua = convert_and_check(L, "two_question_loop.lua", steps, 4, 1);
        free(lua);
    }
    /* Shared steps, copies of one test, test 10, picker 22, spells, run and the error loop. */
    {
        static const Step steps[] = {
            {0, 41, 5},   /* take bit 8 (a copy of test 67) */
            {0, 10, 6},   /* test 10 does what test 7 does */
            {0, 67, 5},   /* take bit 8 again */
            {0, 30, 9},   /* always: to step 9 */
            {0, 26, 8},   /* step 5: reached from steps 1 and 3 */
            {1, 501, 22}, /* step 6: magic sacri on itself (picker 22) */
            {1, 600, 4},  /* unused */
            {1, 552, -1}, /* step 8: run */
            {7, 7, 7},    /* step 9: the error loop */
        };
        lua = convert_and_check(L, "shared.lua", steps, 9, 1);
        CHECK(lua != NULL && strstr(lua, "local step5") != NULL && strstr(lua, "self.take_charged()") != NULL &&
                  strstr(lua, "party.all_farther_than(45)") != NULL &&
                  strstr(lua, "magic(spells.sacri, target.self())") != NULL && strstr(lua, "return run()") != NULL &&
                  strstr(lua, "return stuck()") != NULL,
              "shared: %s", lua ? lua : "(refused)");
        free(lua);
    }
    /* A fall-through into the end marker (position 64) is the error loop. */
    {
        Step steps[64];
        for (int i = 0; i < 64; i++) {
            steps[i] = (Step){0, 21, 1}; /* chance(11), back to step 1 */
        }
        steps[0] = (Step){0, 23, 64};    /* chance(31): to step 64, else on */
        steps[63] = (Step){0, 22, 2};    /* step 64: chance(21) to step 2, else past the end */
        lua = convert_and_check(L, "end_marker.lua", steps, 64, 1);
        CHECK(lua != NULL, "end_marker refused");
        free(lua);
    }
    /* Raw numbers where the names have none. */
    {
        static const Step steps[] = {{1, 77, 2}};
        lua = convert_and_check(L, "raw.lua", steps, 1, 1);
        CHECK(lua != NULL && strstr(lua, "move(77, target.random_party())") != NULL, "raw: %s", lua ? lua : "-");
        free(lua);
    }
    /* Refusals: a test the table lacks, a picker it lacks, a jump outside, an always-loop. */
    {
        static const Step bad_test[] = {{0, 70, 2}, {1, 550, 2}};
        static const Step bad_picker[] = {{1, 550, 25}};
        static const Step outside[] = {{0, 25, 80}, {1, 550, 2}};
        static const Step spin[] = {{0, 30, 2}, {0, 30, 1}};
        CHECK(convert_and_check(L, "bad_test.lua", bad_test, 2, 1) == NULL, "a missing test was converted");
        CHECK(convert_and_check(L, "bad_picker.lua", bad_picker, 1, 1) == NULL, "a missing picker was converted");
        CHECK(convert_and_check(L, "outside.lua", outside, 2, 1) == NULL, "a jump outside was converted");
        CHECK(convert_and_check(L, "spin.lua", spin, 2, 1) == NULL, "an always-loop was converted");
    }
    skies_script_close(L);
}

/* The checker finds a script that differs from its program. */
static void test_checker_catches(void) {
    static const Step steps[] = {{0, 11, 3}, {1, 551, -1}, {0, 25, 5}, {1, 550, 2}, {1, 550, 4}};
    static const char *const wrong[] = {
        /* the questions in another order */
        "return function(self, battle, party, enemies)\n"
        "  if chance(51) then return attack(target.party_least_hp()) end\n"
        "  if battle.round_is(1) then return attack(target.random_party()) end\n"
        "  return guard()\nend",
        /* another target */
        "return function(self, battle, party, enemies)\n"
        "  if not battle.round_is(1) then return guard() end\n"
        "  if chance(51) then return attack(target.party_least_hp()) end\n"
        "  return attack(target.party_most_hp())\nend",
        /* one question too many */
        "return function(self, battle, party, enemies)\n"
        "  if not battle.round_is(1) then return guard() end\n"
        "  if chance(51) or chance(51) then return attack(target.party_least_hp()) end\n"
        "  return attack(target.random_party())\nend",
        NULL};
    static const char *const right =
        "return function(self, battle, party, enemies)\n"
        "  if not battle.round_is(1) then return guard() end\n"
        "  if chance(51) then return attack(target.party_least_hp()) end\n"
        "  return attack(target.random_party())\nend";
    /* A loop whose Lua goes round to the wrong place the second time a roll fails. */
    static const Step loop[] = {{0, 25, 4}, {0, 22, 1}, {0, 30, 1}, {1, 551, -1}};
    static const char *const wrong_loop =
        "return function(self, battle, party, enemies)\n"
        "  local step1, step2\n"
        "  step1 = function()\n"
        "    if chance(51) then return guard() end\n"
        "    if chance(21) then return step2() end\n"
        "    return step1()\n"
        "  end\n"
        "  step2 = function()\n"
        "    if chance(51) then return guard() end\n"
        "    if chance(21) then return step1() end\n"
        "    return guard()\n"
        "  end\n"
        "  return step1()\nend";
    short program[SKIES_PROGRAM_VALUES];
    SkiesProgramCheck check;
    lua_State *L = open_state();

    program_of(loop, 4, program);
    CHECK(run(L, wrong_loop, "wrong_loop.lua"), "wrong_loop.lua: %s", lua_tostring(L, -1));
    CHECK(!skies_enemy_program_check(L, program, &check), "a loop that goes wrong on its second round passed");
    if (verbose) {
        printf("   wrong loop: %s\n", check.message);
    }
    program_of(steps, 5, program);
    CHECK(run(L, right, "right.lua"), "right.lua: %s", lua_tostring(L, -1));
    CHECK(skies_enemy_program_check(L, program, &check) && check.complete, "a hand-written equal script: %s",
          check.message);
    for (int i = 0; wrong[i] != NULL; i++) {
        CHECK(run(L, wrong[i], "wrong.lua"), "wrong.lua %d: %s", i, lua_tostring(L, -1));
        CHECK(!skies_enemy_program_check(L, program, &check), "wrong script %d passed", i);
        if (verbose) {
            printf("   wrong %d: %s\n", i, check.message);
        }
    }
    skies_script_close(L);
}

/* --------------------------------------------------------------------------- */
/* A folder of scripts, and deciding */

typedef struct Fixed {
    int answers[SKIES_API_TEST_COUNT];
    int asked[16];
    int count;
} Fixed;

static int fixed_test(void *context, int index) {
    Fixed *fixed = context;
    if (fixed->count < 16) {
        fixed->asked[fixed->count++] = index;
    }
    return fixed->answers[index];
}

static void test_folder(void) {
    lua_State *L = open_state();
    Fixed fixed;
    SkiesEnemyAiBackend backend = {fixed_test, &fixed};
    int command, picker, enemies;
    char error[1024];

    enemies = skies_enemy_scripts_load(L, SKIES_SCRIPTING_TEST_DATA "/scripts");
    CHECK(enemies == 4, "the folder registered %d enemies, not 4 (broken.lua must fail to load)", enemies);
    CHECK(skies_enemy_ai_has(L, 0x1111) && !skies_enemy_ai_has(L, 0x5555), "registry");

    memset(&fixed, 0, sizeof(fixed));
    fixed.answers[11] = 1; /* round 1 */
    CHECK(skies_enemy_ai_decide(L, 0x1111, &backend, &command, &picker, error, sizeof(error)) == SKIES_AI_DECIDED &&
              command == 12 && picker == 2 && fixed.count == 1 && fixed.asked[0] == 11,
          "round 1: command %d picker %d after %d questions", command, picker, fixed.count);

    memset(&fixed, 0, sizeof(fixed));
    fixed.answers[1] = 1; /* hp at most half, through the required module */
    CHECK(skies_enemy_ai_decide(L, 0x1111, &backend, &command, &picker, error, sizeof(error)) == SKIES_AI_DECIDED &&
              command == 501 && picker == 7 && fixed.count == 2,
          "angry: command %d picker %d", command, picker);

    memset(&fixed, 0, sizeof(fixed));
    CHECK(skies_enemy_ai_decide(L, 0x1111, &backend, &command, &picker, error, sizeof(error)) == SKIES_AI_DECIDED &&
              command == 551 && picker == -1 && fixed.count == 3 && fixed.asked[2] == 25,
          "calm: command %d picker %d", command, picker);

    CHECK(skies_enemy_ai_decide(L, 0x2222, &backend, &command, &picker, error, sizeof(error)) == SKIES_AI_FAILED &&
              strstr(error, "not an action") != NULL && strstr(error, "madeup.lua, enemy 2") != NULL,
          "a number is not an action: %s", error);
    CHECK(skies_enemy_ai_decide(L, 0x3333, &backend, &command, &picker, error, sizeof(error)) == SKIES_AI_STUCK,
          "stuck()");
    CHECK(skies_enemy_ai_decide(L, 0x4444, &backend, &command, &picker, error, sizeof(error)) == SKIES_AI_FAILED &&
              strstr(error, "takes 1/2, 1/4, 1/10") != NULL,
          "an argument no test takes: %s", error);
    CHECK(skies_enemy_ai_decide(L, 0x9999, &backend, &command, &picker, error, sizeof(error)) == SKIES_AI_NONE,
          "an unknown program");
    /* A renamed question's old name still asks the same test (decision 0022). */
    CHECK(run(L, "enemy { source = { id = 5, program = 0x5A5A }, ai = function(self, battle, party, enemies)\n"
                 "  if self.flag(0) then return guard() end\n"
                 "  if self.hurt_this_round() then return run() end\n"
                 "  return attack(target.random_party())\nend }\nreturn 1",
              "renamed.lua"),
          "an old name: %s", lua_tostring(L, -1));
    lua_settop(L, 0);
    memset(&fixed, 0, sizeof(fixed));
    CHECK(skies_enemy_ai_decide(L, 0x5A5A, &backend, &command, &picker, error, sizeof(error)) == SKIES_AI_DECIDED &&
              command == 550 && fixed.count == 2 && fixed.asked[0] == 4 && fixed.asked[1] == 4,
          "self.flag(0) and self.hurt_this_round() ask test 4: %d questions, %d then %d (%s)", fixed.count,
          fixed.asked[0], fixed.asked[1], error);
    /* Outside a decision, a question is an error. */
    CHECK(!run(L, "return self == nil and battle == nil and chance(51)", "outside.lua"), "a question at load time");
    lua_pop(L, 1);
    skies_script_close(L);
}


/* --------------------------------------------------------------------------- */
/* Ship-battle rules */

static lua_State *open_ship_state(void) {
    lua_State *L = skies_script_open(SKIES_SCRIPTING_TEST_DATA "/scripts");
    skies_ship_api_install(L);
    skies_script_load_constants(L, "spells", SKIES_SCRIPTING_TEST_DATA "/scripts/names/spells.lua",
                                "names/spells.lua");
    return L;
}

typedef struct ShipAnswers {
    int answer[16]; /* by question asked, in order */
    int test[16], value[16];
    int count;
} ShipAnswers;

static int ship_answer(void *context, int test, int value) {
    ShipAnswers *answers = context;
    int n = answers->count++;
    if (n >= 16) {
        return -1;
    }
    answers->test[n] = test;
    answers->value[n] = value;
    return answers->answer[n];
}

#define RULE(test, value, p0, p1, p2, p3, f0, f1, f2, f3) {test, value, {p0, p1, p2, p3}, {f0, f1, f2, f3}}

/* Converts the rules, loads the Lua as a ship file, and converts it back; returns the Lua. */
static char *ship_round_trip(lua_State *L, const char *what, const SkiesShipRule *rules, int count) {
    SkiesShipRule back[64];
    char reason[256], error[512];
    char *lua = skies_ship_rules_to_lua(rules, count, test_names, NULL, 2, reason, sizeof(reason));
    uint64_t fingerprint = skies_ship_rules_fingerprint(rules, count);
    char *chunk;
    size_t size;
    int n;

    if (lua == NULL) {
        return NULL;
    }
    if (verbose) {
        printf("--- %s\n%s\n", what, lua);
    }
    size = strlen(lua) + 128;
    chunk = malloc(size);
    snprintf(chunk, size, "ship_ai { source = { program = 0x%016llX }, turns = %s }", (unsigned long long)fingerprint,
             lua);
    CHECK(run(L, chunk, what), "%s: the converted Lua does not load: %s\n%s", what, lua_tostring(L, -1), lua);
    lua_settop(L, 0);
    free(chunk);
    n = skies_ship_rules_from_lua(L, fingerprint, back, 64, error, sizeof(error));
    CHECK(n == count, "%s: converts back to %d rules, not %d: %s", what, n, count, n < 0 ? error : "");
    for (int i = 0; i < count && i < n; i++) {
        CHECK(memcmp(&back[i], &rules[i], sizeof(SkiesShipRule)) == 0,
              "%s: rule %d converts back as {%d, %d, {%d %d %d %d}, {%d %d %d %d}}", what, i, back[i].test,
              back[i].value, back[i].pass[0], back[i].pass[1], back[i].pass[2], back[i].pass[3], back[i].fail[0],
              back[i].fail[1], back[i].fail[2], back[i].fail[3]);
    }
    return lua;
}

static void test_ship_converter(void) {
    lua_State *L = open_ship_state();
    /* Two turns and a half: every test, the defaults left out and written out, a test
     * whose ignored value is not 0, the test-30 rule, kinds the API has no name for, and an
     * always rule whose unused fail play differs from its pass play. */
    static const SkiesShipRule rules[] = {
        RULE(-1, 0, 0, 1, -1, 0, 0, 1, -1, 0),       /* cannon(1) */
        RULE(3, 50, 0, 2, -1, 2, 2, -1, -1, 0),      /* roll: cannon 2 landing two on, else focus */
        RULE(1, 30, 1, -1, 1, 0, 3, -1, -1, 0),      /* own hull: magic(spells.sacri), else guard */
        RULE(0, 75, 0, 0, -1, 0, 3, 2, -1, 0),       /* party hull: cannon 0, else guard with unit 2 */
        RULE(2, 20, 2, -1, -1, 1, 4, -1, -1, 0),     /* party level: focus landing on, else kind 4 */
        RULE(4, 1, 3, -1, -1, 0, 2, -1, -1, 0),      /* previous round's kind: plays.magic */
        RULE(5, 9, 3, -1, -1, 0, -1, -1, -1, 0),     /* this round's kind: 9, a number */
        RULE(6, 0, 0, 3, 5, 0, 1, 0, 33, 1),         /* id 0x68; cannon with a skill, magic with a unit */
        RULE(7, 4, 3, -1, -1, 0, 2, -1, -1, 0),      /* state 3 with a value it ignores: rule() */
        RULE(30, 0, 3, -1, -1, 0, 7, 1, 2, 3),       /* a test no case handles: rule() */
        RULE(-1, 5, 0, 4, -1, 0, 3, -1, -1, 0),      /* always, unused fields not the defaults: rule() */
        RULE(8, 0, 3, -1, -1, 0, 0, 4, -1, 0),
        RULE(9, 0, 3, -1, -1, 0, 0, 4, -1, 0),
        RULE(-1, 0, 99, 0, 0, 0, 99, 0, 0, 0),       /* nothing({ kind = 99, unit = 0, skill = 0 }) */
    };
    int count = (int)(sizeof(rules) / sizeof(rules[0]));
    char *lua = ship_round_trip(L, "ship_rules.lua", rules, count);

    CHECK(lua != NULL, "the made-up rules were refused");
    if (lua != NULL) {
        static const char *const expected[] = {
            "cannon(1),",
            "if roll_at_most(50) then return cannon(2, { lands_in = 2 }) end return focus() end",
            "if self.hull_at_most(30) then return magic(spells.sacri) end return guard() end",
            "guard({ unit = 2 })",
            "focus({ lands_in = 1 })",
            "nothing({ kind = 4 })",
            "battle.previous_round_26_is(plays.magic)",
            "battle.round_0e_is(9)",
            "battle.any_card_id_68()",
            "cannon(3, { skill = 5 })",
            "magic(33, { unit = 0, lands_in = 1 })",
            "rule(7, 4, guard(), focus())",
            "rule(30, 0, guard(), nothing({ kind = 7, unit = 1, skill = 2, lands_in = 3 }))",
            "rule(-1, 5, cannon(4), guard())",
            "nothing({ kind = 99, unit = 0, skill = 0 }),",
            "-- turn 4",
        };
        for (size_t i = 0; i < sizeof(expected) / sizeof(expected[0]); i++) {
            CHECK(strstr(lua, expected[i]) != NULL, "the converted rules lack %s:\n%s", expected[i], lua);
        }
        CHECK(strstr(lua, "\"") == NULL, "the converted rules hold a string:\n%s", lua);
        free(lua);
    }
    {
        static const SkiesShipRule marker[] = {RULE(-1, 0, 0, 1, -1, 0, 0, 1, -1, 0), RULE(-2, -2, 0, 0, 0, 0, 0, 0, 0, 0),
                                               RULE(-1, 0, 0, 1, -1, 0, 0, 1, -1, 0)};
        char reason[128];
        CHECK(skies_ship_rules_to_lua(marker, 3, NULL, NULL, 0, reason, sizeof(reason)) == NULL,
              "a marker before the end was converted");
        CHECK(skies_ship_rules_to_lua(marker, 0, NULL, NULL, 0, reason, sizeof(reason)) == NULL,
              "an empty rule file was converted");
    }
    {
        /* The count and the fingerprint of rules in host order with their marker. */
        short host[3 * SKIES_SHIP_RULE_VALUES] = {-1, 0, 0, 1, -1, 0, 0, 1, -1, 0, 3, 50, 0, 2, -1, 2, 2, -1, -1, 0, -2, -2};
        CHECK(skies_ship_rules_count(host, 8) == 2, "count %d", skies_ship_rules_count(host, 8));
        CHECK(skies_ship_rules_count(host, 1) == -1, "a list without its marker was counted");
        CHECK(skies_ship_rules_fingerprint((const SkiesShipRule *)host, 2) == skies_ship_rules_fingerprint(rules, 2),
              "the fingerprint of the same rules differs");
        CHECK(skies_ship_rules_fingerprint(rules, 2) != skies_ship_rules_fingerprint(rules, 3), "fingerprints collide");
    }
    skies_script_close(L);
}

/* Hand-written ship scripts: deciding, and the round trip catching what is not a rule. */
static void test_ship_scripts(void) {
    lua_State *L = open_ship_state();
    ShipAnswers answers;
    SkiesShipBackend backend = {ship_answer, &answers};
    SkiesShipRule back[16];
    short play[4];
    char error[512];
    int files;

    files = skies_ship_scripts_load(L, SKIES_SCRIPTING_TEST_DATA "/scripts");
    CHECK(files == 1, "the folder registered %d ship rule files, not 1 (r998a.lua must fail to load)", files);
    CHECK(skies_ship_ai_has(L, 0x5151) && !skies_ship_ai_has(L, 0x5252), "ship registry");

    memset(&answers, 0, sizeof(answers));
    CHECK(skies_ship_ai_decide(L, 0x5151, 0, 0, &backend, play, error, sizeof(error)) == SKIES_SHIP_DECIDED &&
              play[0] == 0 && play[1] == 1 && play[2] == -1 && play[3] == 0 && answers.count == 0,
          "turn 1 round 1: {%d %d %d %d} after %d questions", play[0], play[1], play[2], play[3], answers.count);
    memset(&answers, 0, sizeof(answers));
    answers.answer[0] = 1;
    CHECK(skies_ship_ai_decide(L, 0x5151, 0, 1, &backend, play, error, sizeof(error)) == SKIES_SHIP_DECIDED &&
              play[0] == 0 && play[1] == 2 && play[3] == 2 && answers.count == 1 && answers.test[0] == 3 &&
              answers.value[0] == 50,
          "turn 1 round 2: {%d %d %d %d}", play[0], play[1], play[2], play[3]);
    memset(&answers, 0, sizeof(answers));
    CHECK(skies_ship_ai_decide(L, 0x5151, 0, 2, &backend, play, error, sizeof(error)) == SKIES_SHIP_DECIDED &&
              play[0] == 3 && answers.test[0] == 1 && answers.value[0] == 30,
          "turn 1 round 3: {%d %d %d %d}", play[0], play[1], play[2], play[3]);
    memset(&answers, 0, sizeof(answers));
    CHECK(skies_ship_ai_decide(L, 0x5151, 1, 0, &backend, play, error, sizeof(error)) == SKIES_SHIP_DECIDED &&
              play[0] == 4 && answers.count == 1 && answers.test[0] == 30 && answers.value[0] == 4,
          "a rule() asks its test: {%d %d %d %d}", play[0], play[1], play[2], play[3]);
    CHECK(skies_ship_ai_decide(L, 0x5151, 1, 1, &backend, play, error, sizeof(error)) == SKIES_SHIP_FAILED &&
              strstr(error, "not a play") != NULL && strstr(error, "ships/r999a.lua") != NULL,
          "a number is not a play: %s", error);
    memset(&answers, 0, sizeof(answers));
    answers.answer[0] = 1;
    answers.answer[1] = 1;
    CHECK(skies_ship_ai_decide(L, 0x5151, 1, 2, &backend, play, error, sizeof(error)) == SKIES_SHIP_DECIDED &&
              play[0] == 3 && answers.count == 2,
          "a hand-written round with two questions plays");
    CHECK(skies_ship_ai_decide(L, 0x5151, 2, 0, &backend, play, error, sizeof(error)) == SKIES_SHIP_NONE,
          "a turn the script leaves out is the disc's");
    CHECK(skies_ship_ai_decide(L, 0x9999, 0, 0, &backend, play, error, sizeof(error)) == SKIES_SHIP_NONE,
          "unknown rules are the disc's");

    /* The round trip refuses what is not one rule: here the round that returns a number. */
    CHECK(skies_ship_rules_from_lua(L, 0x5151, back, 16, error, sizeof(error)) < 0 && strstr(error, "round 2") != NULL,
          "the round trip passed a function that returns a number: %s", error);
    CHECK(run(L, "ship_ai { source = { program = 0x6161 }, turns = { { function(self, party, battle) "
                 "if roll_at_most(10) and roll_at_most(20) then return guard() end return focus() end } } }",
              "two.lua"),
          "two.lua: %s", lua_tostring(L, -1));
    lua_settop(L, 0);
    CHECK(skies_ship_rules_from_lua(L, 0x6161, back, 16, error, sizeof(error)) < 0 && strstr(error, "2 questions") != NULL,
          "a round asking two questions passed: %s", error);
    CHECK(run(L, "ship_ai { source = { program = 0x7171 }, turns = { { function(self, party, battle) "
                 "if roll_at_most(10) then return guard() end if party.level_at_most(5) then return guard() end "
                 "return focus() end } } }",
              "other.lua"),
          "other.lua: %s", lua_tostring(L, -1));
    lua_settop(L, 0);
    CHECK(skies_ship_rules_from_lua(L, 0x7171, back, 16, error, sizeof(error)) < 0,
          "a round asking another question when the first fails passed");
    CHECK(run(L, "ship_ai { source = { program = 0x8181 }, turns = { { function(self, party, battle) "
                 "if party.level_at_most(5) then return guard() end return focus() end } } }",
              "one.lua"),
          "one.lua: %s", lua_tostring(L, -1));
    lua_settop(L, 0);
    CHECK(skies_ship_rules_from_lua(L, 0x8181, back, 16, error, sizeof(error)) == 1 && back[0].test == 2 &&
              back[0].value == 5 && back[0].pass[0] == 3 && back[0].fail[0] == 2,
          "a hand-written one-question round: %s", error);

    /* Plays refuse what the rule file cannot hold, or names it has. */
    CHECK(!run(L, "return cannon(70000)", "big.lua"), "a unit too large for a halfword");
    lua_pop(L, 1);
    CHECK(!run(L, "return cannon(1, { spin = 2 })", "field.lua"), "a field plays do not have");
    lua_pop(L, 1);
    CHECK(!run(L, "return nothing({ kind = 3 })", "named.lua"), "nothing() of a kind the API names");
    lua_pop(L, 1);
    CHECK(!run(L, "return guard == nil or attack ~= nil", "onfoot.lua") || !lua_toboolean(L, -1),
          "the ship state has the on-foot actions");
    lua_settop(L, 0);
    skies_script_close(L);
}

/* The generated table agrees with itself. */
static void test_api_table(void) {
    for (int i = 0; i < SKIES_API_TEST_COUNT; i++) {
        const SkiesApiEntry *entry = &skies_api_tests[i];
        CHECK(entry->index == i, "test %d is listed at %d", entry->index, i);
        CHECK(strcmp(skies_api_tests[entry->canonical].lua, entry->lua) == 0, "test %d and its canonical differ", i);
    }
    CHECK(skies_api_pickers[0].index == -1 && skies_api_pickers[22 + 1].canonical == -1, "pickers -1 and 22");
}

/* --------------------------------------------------------------------------- */
/* Enemy stats (the "enemy" layout, through the tables codec) */

static void put16(unsigned char *p, int value) {
    p[0] = (unsigned char)(value >> 8);
    p[1] = (unsigned char)value;
}

static unsigned get16(const unsigned char *p) { return (unsigned)p[0] << 8 | p[1]; }
static unsigned get32(const unsigned char *p) { return get16(p) << 16 | get16(p + 2); }

/* A made-up enemy record, in the disc's byte order. */
static void made_up_record(unsigned char *record) {
    memset(record, 0, SKIES_ENEMY_RECORD_SIZE);
    memcpy(record, "Testbat", 7);
    memset(record + 8, 0xFF, 0x15 - 8); /* NUL, then 0xFF to the end of the name */
    record[0x15] = 1;
    record[0x16] = 2;
    record[0x17] = 1; /* element.red */
    record[0x18] = record[0x19] = 0xFF;
    put16(record + 0x1A, 4);
    put16(record + 0x1C, 3);
    put16(record + 0x1E, 0x123);
    put16(record + 0x20, 0x45);
    put16(record + 0x22, 0xFFFF);
    put16(record + 0x24, 0);
    put16(record + 0x26, 1234);
    put16(record + 0x28, 0x3FC0); /* 1.5f */
    for (int i = 0; i < 6; i++) {
        put16(record + 0x2C + 2 * i, 10 + i);
    }
    for (int i = 0; i < 16; i++) {
        put16(record + 0x38 + 2 * i, 100 - i);
    }
    record[0x58] = 3;
    record[0x59] = 3;
    record[0x5A] = 40;
    record[0x5B] = 0xFF;
    for (int i = 0; i < 11; i++) {
        put16(record + 0x5C + 2 * i, 20 + i);
    }
    for (int i = 0; i < 4; i++) {
        put16(record + 0x72 + 6 * i, i == 0 ? 50 : 0xFF);
        put16(record + 0x74 + 6 * i, i == 0 ? 7 : -1);
        put16(record + 0x76 + 6 * i, i == 0 ? 1 : -1);
    }
    for (int i = 0x8A; i < SKIES_ENEMY_RECORD_SIZE; i++) {
        record[i] = (unsigned char)(i * 7);
    }
}

/* Applies the Lua table `source` (a chunk returning it) to `record`. */
static int apply_stats(lua_State *L, const SkiesTableDef *layout, const char *source, unsigned char *record,
                       char *error, size_t size) {
    int ok;
    if (!run(L, source, "stats.lua")) {
        snprintf(error, size, "%s", lua_tostring(L, -1));
        lua_pop(L, 1);
        return 0;
    }
    ok = skies_tables_record_apply(L, -1, layout, record, error, size);
    lua_pop(L, 1);
    return ok;
}

static void test_enemy_stats(void) {
    const SkiesTableDef *layout = skies_tables_layout("enemy");
    unsigned char record[SKIES_ENEMY_RECORD_SIZE], copy[SKIES_ENEMY_RECORD_SIZE];
    char error[1024], *lua, chunk[8192];
    lua_State *L = open_state();
    const char *where = NULL;
    int differ = 0;

    CHECK(layout != NULL && layout->record_size == SKIES_ENEMY_STATS_SIZE, "the enemy layout");
    if (layout == NULL) {
        skies_script_close(L);
        return;
    }
    skies_tables_install_constants(L, NULL);
    made_up_record(record);
    lua = skies_tables_record_to_lua(layout, record, NULL, 2);
    if (verbose) {
        printf("enemy stats:\n%s", lua);
    }
    CHECK(lua != NULL && strstr(lua, "name = \"Testbat\",") != NULL && strstr(lua, "element = element.red") != NULL &&
              strstr(lua, "hp = 1234,") != NULL && strstr(lua, "scale = 1.5,") != NULL &&
              strstr(lua, "_pad_") == NULL,
          "the stats: %s", lua ? lua : "(none)");

    /* Every byte comes back: scramble what the Lua says, write it back, compare. */
    snprintf(chunk, sizeof(chunk), "return {\n%s}", lua ? lua : "");
    memcpy(copy, record, sizeof(copy));
    skies_tables_record_scramble(layout, copy);
    CHECK(memcmp(copy, record, SKIES_ENEMY_STATS_SIZE) != 0 && memcmp(copy + 0x8A, record + 0x8A, 0x20C - 0x8A) == 0,
          "scrambling changes the stats and nothing else");
    CHECK(apply_stats(L, layout, chunk, copy, error, sizeof(error)) && memcmp(copy, record, sizeof(copy)) == 0,
          "the stats do not round-trip: %s", error);
    free(lua);

    /* Padding that is not all 0xFF is written out. */
    memcpy(copy, record, sizeof(copy));
    copy[0x19] = 0x12;
    lua = skies_tables_record_to_lua(layout, copy, NULL, 2);
    CHECK(lua != NULL && strstr(lua, "_pad_18 = 65298") != NULL, "unusual padding: %s", lua ? lua : "-");
    free(lua);

    /* A patch changes what it names and nothing else; a shorter name ends at a NUL. */
    memcpy(copy, record, sizeof(copy));
    CHECK(apply_stats(L, layout, "return { hp = 2468, name = \"Bat\", elements = { 9, 9 } }", copy, error,
                      sizeof(error)),
          "a patch: %s", error);
    for (int i = 0; i < SKIES_ENEMY_RECORD_SIZE; i++) {
        int expected = record[i];
        if (i >= 0x24 && i < 0x28) {
            expected = (0x09A4 >> (8 * (0x27 - i))) & 0xFF; /* 2468 */
        } else if (i < 0x15) {
            expected = i < 3 ? "Bat"[i] : i == 3 ? 0 : 0xFF;
        } else if (i >= 0x2C && i < 0x30) {
            /* entries [1] and [2]; a list's other entries keep theirs */
            expected = i % 2 ? 9 : 0;
        }
        differ += copy[i] != expected;
    }
    CHECK(differ == 0, "the patch changed %d bytes it should not have", differ);

    CHECK(!apply_stats(L, layout, "return { name = string.rep('x', 22) }", copy, error, sizeof(error)) &&
              strstr(error, "do not fit") != NULL,
          "a name too long: %s", error);
    CHECK(!apply_stats(L, layout, "return { hq = 1 }", copy, error, sizeof(error)) && strstr(error, "hp") != NULL,
          "a misspelt field: %s", error);
    CHECK(!apply_stats(L, layout, "return { element = element.redd }", copy, error, sizeof(error)),
          "a misspelt element was accepted");

    /* enemy { ... } with stats */
    CHECK(run(L, "enemy { source = { id = 9, program = 0x7001, record = 0x7002 }, stats = { hp = 5 } } return 1",
              "stats_only.lua"),
          "stats without ai: %s", lua_tostring(L, -1));
    lua_settop(L, 0);
    CHECK(skies_enemy_stats_push(L, 0x7002, &where) && lua_istable(L, -1) && where != NULL &&
              strstr(where, "enemy 9") != NULL && !skies_enemy_ai_has(L, 0x7001),
          "the stats are registered by the record, and no ai by the program");
    lua_settop(L, 0);
    CHECK(!skies_enemy_stats_push(L, 0x7003, NULL) && lua_gettop(L) == 0, "an unknown record");
    CHECK(!run(L, "enemy { source = { id = 9, program = 1 }, stats = { hp = 5 } }", "no_record.lua") &&
              strstr(lua_tostring(L, -1), "source.record") != NULL,
          "stats without a record: %s", lua_tostring(L, -1));
    lua_settop(L, 0);
    CHECK(!run(L, "enemy { source = { id = 9, program = 1, record = 2 }, stat = { hp = 5 } }", "typo.lua") &&
              strstr(lua_tostring(L, -1), "not 'stat'") != NULL,
          "a misspelt key: %s", lua_tostring(L, -1));
    lua_settop(L, 0);
    CHECK(!run(L, "enemy { source = { id = 9, program = 1 } }", "empty.lua") &&
              strstr(lua_tostring(L, -1), "or both") != NULL,
          "neither ai nor stats: %s", lua_tostring(L, -1));
    skies_script_close(L);
}

/* --------------------------------------------------------------------------- */
/* Formations, encounter rates and event battles (enemy_tables.h) */

static void put32(unsigned char *p, unsigned int value) {
    put16(p, (int)(value >> 16));
    put16(p + 2, (int)(value & 0xFFFF));
}

/* Runs a block's call, then its round trip. Returns the Lua (to free). */
static char *block_check(lua_State *L, const char *what, const SkiesEnemyBlock *table, const unsigned char *block) {
    char error[512] = "";
    char *lua = skies_enemy_block_to_lua(table, block);
    int ok = 0;
    if (verbose && lua != NULL) {
        printf("%s:\n%s", what, lua);
    }
    CHECK(lua != NULL && run(L, lua, what), "%s: the call does not run: %s", what, lua_tostring(L, -1));
    lua_settop(L, 0);
    if (skies_enemy_block_push(L, table->fingerprint, table->kind, NULL)) {
        ok = skies_enemy_block_round_trip(L, -1, table, block, error, sizeof(error));
        lua_pop(L, 1);
    }
    CHECK(ok, "%s: no round trip: %s", what, error);
    return lua;
}

static void test_enemy_tables(void) {
    static unsigned char enp[0x2A0 + 40 + 0x20C], ect[0x420], evp[0x640 + 256 * 0x25 + 0x20C];
    lua_State *L = open_state();
    SkiesEnemyBlock table;
    char error[512], *lua;

    skies_tables_install_constants(L, NULL);

    /* An .enp: one enemy at +0x2C8 (after four formation slots), two formations used. */
    memset(enp, 0xFF, sizeof(enp));
    put32(enp, 0);
    put32(enp + 4, 0x2C8);
    unsigned char formations[2][10] = {{1, 0, 0, 0, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF}, {2, 1, 0, 0xFF, 0, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF}};
    memcpy(enp + 0x2A0, formations, sizeof(formations));
    memset(enp + 0x2C8, 0, 0x20C);
    CHECK(skies_enemy_block_find(SKIES_ENEMY_FORMATIONS, enp, sizeof(enp), &table) && table.count == 4 &&
              table.written == 2 && table.extent == 0x2C8,
          "the formations: count %d, written %d, extent 0x%zX", table.count, table.written, table.extent);
    lua = block_check(L, "formations.lua", &table, enp);
    CHECK(lua != NULL && strstr(lua, "[0] = {\n      id = 1,") != NULL && strstr(lua, "enemies = { 0, 0 },") != NULL &&
              strstr(lua, "enemies = { 0, 255, 0 },") != NULL && strstr(lua, "[2]") == NULL,
          "the formations' Lua: %s", lua ? lua : "-");
    free(lua);

    /* A patch: formation [3] (unused space) gets enemies; nothing else changes. */
    {
        unsigned char copy[sizeof(enp)];
        memcpy(copy, enp, sizeof(copy));
        CHECK(run(L, "return { [3] = { id = 7, group = 0, enemies = { 0, 0 } } }", "patch.lua") &&
                  skies_enemy_block_apply(L, -1, &table, copy, error, sizeof(error)),
              "a formations patch: %s", error);
        lua_settop(L, 0);
        CHECK(copy[0x2A0 + 30] == 7 && copy[0x2A0 + 32] == 0 && copy[0x2A0 + 34] == 0xFF &&
                  memcmp(copy, enp, 0x2A0 + 30) == 0 && memcmp(copy + 0x2C8, enp + 0x2C8, 0x20C) == 0,
              "the patch wrote other bytes");
        CHECK(run(L, "return { [4] = { id = 1 } }", "outside.lua") &&
                  !skies_enemy_block_apply(L, -1, &table, copy, error, sizeof(error)) &&
                  strstr(error, "[0] to [3]") != NULL,
              "a formation past the end: %s", error);
        lua_settop(L, 0);
    }

    /* An .ect: route 1 with two choices, route 3 with one, the rest without encounters as
     * the disc writes them (choice n is formation n with weight 0). */
    memset(ect, 0, sizeof(ect));
    for (int route = 0; route < 8; route++) {
        for (int n = 0; n < 32; n++) {
            put16(ect + route * 0x84 + 4 + 4 * n, n);
        }
    }
    put16(ect + 2 * 0x84 + 2, 10);
    put16(ect + 2 * 0x84 + 6, 100);
    put16(ect, 5);
    put16(ect + 2, 300);
    put16(ect + 4, 0);
    put16(ect + 6, 60);
    put16(ect + 8, 1);
    put16(ect + 10, 40);
    CHECK(skies_enemy_block_find(SKIES_ENEMY_RATES, ect, sizeof(ect), &table) && table.first == 1 && table.count == 8,
          "the routes");
    lua = block_check(L, "rates.lua", &table, ect);
    CHECK(lua != NULL && strstr(lua, "[1] = {\n      stage = 5,\n      rate = 300,") != NULL &&
              strstr(lua, "{ formation = 1, weight = 40 },\n      },") != NULL && strstr(lua, "[2]") == NULL &&
              strstr(lua, "[3] = {\n      stage = 0,\n      rate = 10,\n      choices = {\n        { formation = 0, weight = 100 },\n      },") != NULL &&
              strstr(lua, "[4]") == NULL && strstr(lua, "[8]") == NULL,
          "the routes' Lua: %s", lua ? lua : "-");
    CHECK(table.written == 3, "the routes written: %d", table.written);
    /* A shorter choices list fills the rest as the disc does. */
    {
        unsigned char copy[sizeof(ect)];
        memcpy(copy, ect, sizeof(copy));
        CHECK(run(L, "return { [1] = { choices = { { formation = 4, weight = 1 } } } }", "patch.lua") &&
                  skies_enemy_block_apply(L, -1, &table, copy, error, sizeof(error)),
              "a routes patch: %s", error);
        lua_settop(L, 0);
        CHECK(copy[5] == 4 && copy[7] == 1 && copy[9] == 1 && copy[11] == 0 && copy[4 + 4 * 31 + 1] == 31 &&
                  memcmp(copy + 0x84, ect + 0x84, sizeof(ect) - 0x84) == 0,
              "the choices patch");
    }
    free(lua);
    memcpy(ect, "DM", 2);
    CHECK(!skies_enemy_block_find(SKIES_ENEMY_RATES, ect, sizeof(ect), &table), "a DM body has routes");

    /* epevent: row 3 used, the others 0xFF. */
    memset(evp, 0xFF, sizeof(evp));
    put32(evp, 0);
    put32(evp + 4, 0x640 + 256 * 0x25);
    for (int i = 0; i < 0x25; i++) {
        evp[0x640 + 3 * 0x25 + i] = (unsigned char)(i == 0 ? 2 : i % 3 == 1 ? 0 : 0xFF);
    }
    CHECK(skies_enemy_block_find(SKIES_ENEMY_EVENTS, evp, sizeof(evp), &table) && table.written == 4,
          "the event rows: written %d", table.written);
    lua = block_check(L, "events.lua", &table, evp);
    CHECK(lua != NULL && strstr(lua, "[3] = {\n      group = 2,") != NULL && strstr(lua, "{ kind = 0, x = -1, y = -1 },") != NULL,
          "the rows' Lua: %s", lua ? lua : "-");
    free(lua);

    CHECK(!run(L, "formations { source = { block = 1 }, routes = {} }", "wrong.lua") &&
              strstr(lua_tostring(L, -1), "not 'routes'") != NULL,
          "a list under another call's name: %s", lua_tostring(L, -1));
    lua_settop(L, 0);
    CHECK(!skies_enemy_block_push(L, table.fingerprint, SKIES_ENEMY_RATES, NULL) && lua_gettop(L) == 0,
          "a block found under another kind");
    skies_script_close(L);
}

/* --------------------------------------------------------------------------- */
/* Mods: load order, replaced files, overrides, patches and the files constants */

static int string_field(lua_State *L, const char *source, const char *expect) {
    int ok = run(L, source, "probe.lua") && lua_type(L, -1) == LUA_TSTRING && strcmp(lua_tostring(L, -1), expect) == 0;
    lua_settop(L, 0);
    return ok;
}

static int integer_at(lua_State *L, int index, const char *field) {
    int value;
    lua_getfield(L, index, field);
    value = lua_isinteger(L, -1) ? (int)lua_tointeger(L, -1) : -999;
    lua_pop(L, 1);
    return value;
}

static void test_mods(void) {
    const char *dir = SKIES_SCRIPTING_TEST_DATA "/modded";
    char names[SKIES_SCRIPT_MODS_MAX][64], error[1024];
    Fixed fixed;
    SkiesEnemyAiBackend backend = {fixed_test, &fixed};
    int count, command, picker, loaded;
    lua_State *L;

    /* load_order.txt: listed names in order, a missing one reported and skipped. */
    reports[0] = 0;
    count = skies_script_mods(dir, names, SKIES_SCRIPT_MODS_MAX);
    CHECK(count == 2 && strcmp(names[0], "second") == 0 && strcmp(names[1], "first") == 0,
          "load_order.txt: %d mods, first %s", count, count > 0 ? names[0] : "-");
    CHECK(strstr(reports, "missing") != NULL, "a missing mod is not reported: %s", reports);
    /* Without it: every folder in name order, without .hidden and _off. */
    count = skies_script_mods(SKIES_SCRIPTING_TEST_DATA "/unordered", names, SKIES_SCRIPT_MODS_MAX);
    CHECK(count == 2 && strcmp(names[0], "alpha") == 0 && strcmp(names[1], "beta") == 0,
          "the folders: %d mods, first %s", count, count > 0 ? names[0] : "-");
    /* gamma's mod.txt says starts: off, so only load_order.txt would load it. */
    CHECK(skies_script_mod_starts_off(SKIES_SCRIPTING_TEST_DATA "/unordered/mods/gamma") &&
              !skies_script_mod_starts_off(SKIES_SCRIPTING_TEST_DATA "/unordered/mods/alpha"),
          "starts: off");

    L = open_state();
    skies_tables_install_constants(L, NULL);
    reports[0] = 0;
    loaded = skies_enemy_scripts_load_with_mods(L, dir);
    /* Programs 0x6001 and 0x6002, records 0x6101 and 0x6102, block 0x6201. */
    CHECK(loaded == 5, "with the mods, %d things registered, not 5: %s", loaded, reports);
    CHECK(strstr(reports, "no enemy 7 in battle/ecinit001") != NULL, "an unknown patch target: %s", reports);
    CHECK(strstr(reports, "2 mods, 4 patches") != NULL, "the summary: %s", reports);

    /* first's ecinit002.lua replaced the retail one and second's: hp 70, and it runs. */
    CHECK(skies_enemy_stats_push(L, 0x6102, NULL) && integer_at(L, -1, "hp") == 70, "the replaced file's stats");
    lua_settop(L, 0);
    memset(&fixed, 0, sizeof(fixed));
    CHECK(skies_enemy_ai_decide(L, 0x6002, &backend, &command, &picker, error, sizeof(error)) == SKIES_AI_DECIDED &&
              command == 552,
          "the replaced file's ai: command %d (%s)", command, error);
    CHECK(skies_enemy_stats_patches_push(L, skies_enemy_record_scope(0x6102, SKIES_ENEMY_IN_CONFIG)) == 0 && lua_gettop(L) == 0, "patches on an unpatched record");

    /* ecinit001 enemy 0: the retail stats, then second's patch, then first's. */
    CHECK(skies_enemy_stats_push(L, 0x6101, NULL) && integer_at(L, -1, "hp") == 50, "the retail stats stay");
    lua_settop(L, 0);
    CHECK(skies_enemy_stats_patches_push(L, skies_enemy_record_scope(0x6101, SKIES_ENEMY_IN_CONFIG)) == 2 && lua_istable(L, -1), "two stats patches");
    if (lua_istable(L, -1)) {
        lua_rawgeti(L, -1, 1);
        lua_rawgeti(L, -2, 2);
        CHECK(integer_at(L, -2, "gold") == 5 && integer_at(L, -1, "hp") == 99, "the patches' order");
    }
    lua_settop(L, 0);
    /* second's ai patch replaced the program's ai. */
    memset(&fixed, 0, sizeof(fixed));
    CHECK(skies_enemy_ai_decide(L, 0x6001, &backend, &command, &picker, error, sizeof(error)) == SKIES_AI_DECIDED &&
              command == 550,
          "the patched ai: command %d (%s)", command, error);

    /* Stats patches are kept by where the record sits: none for a field map's copy. */
    CHECK(skies_enemy_stats_patches_push(L, skies_enemy_record_scope(0x6101, SKIES_ENEMY_IN_FIELD)) == 0 &&
              lua_gettop(L) == 0,
          "a stats patch reached another kind of file");
    /* first's own_ai: the record's scope runs, the program keeps second's ai. */
    CHECK(skies_enemy_ai_has(L, skies_enemy_record_scope(0x6101, SKIES_ENEMY_IN_CONFIG)) &&
              !skies_enemy_ai_has(L, skies_enemy_record_scope(0x6101, SKIES_ENEMY_IN_EVENTS)),
          "the own_ai's scope");
    memset(&fixed, 0, sizeof(fixed));
    CHECK(skies_enemy_ai_decide(L, skies_enemy_record_scope(0x6101, SKIES_ENEMY_IN_CONFIG), &backend, &command,
                                &picker, error, sizeof(error)) == SKIES_AI_DECIDED &&
              command == 552,
          "the own ai: command %d (%s)", command, error);
    memset(&fixed, 0, sizeof(fixed));
    CHECK(skies_enemy_ai_decide(L, 0x6001, &backend, &command, &picker, error, sizeof(error)) == SKIES_AI_DECIDED &&
              command == 550,
          "the program's ai after an own_ai: command %d (%s)", command, error);
    CHECK(!run(L, "patch.enemy(files.battle.ecinit001, 0, { ai = function() return guard() end, own_ai = function() "
                  "return guard() end })",
               "both.lua") &&
              strstr(lua_tostring(L, -1), "not both") != NULL,
          "ai and own_ai together: %s", lua_tostring(L, -1));
    lua_settop(L, 0);

    CHECK(skies_enemy_block_patches_push(L, 0x6201) == 1 && lua_istable(L, -1), "the formations patch");
    if (lua_istable(L, -1)) {
        lua_rawgeti(L, -1, 1);
        lua_rawgeti(L, -1, 2);
        CHECK(lua_istable(L, -1) && integer_at(L, -1, "id") == 9, "the formations patch's entry");
    }
    lua_settop(L, 0);

    /* files.<folder>.<name>: the path, and a misspelt one is an error with the names. */
    CHECK(string_field(L, "return files.battle.ecinit001", "battle/ecinit001"), "files.battle.ecinit001");
    CHECK(string_field(L, "return files.field.a001a_ep", "field/a001a_ep"), "files.field.a001a_ep");
    CHECK(!run(L, "return files.battle.ecinit009", "typo.lua") && strstr(lua_tostring(L, -1), "ecinit001") != NULL,
          "a misspelt file: %s", lua_tostring(L, -1));
    lua_settop(L, 0);
    CHECK(!run(L, "return files.battel", "typo.lua") && strstr(lua_tostring(L, -1), "battle") != NULL,
          "a misspelt folder: %s", lua_tostring(L, -1));
    lua_settop(L, 0);
    /* A patch needs a file constant's path and a table. */
    CHECK(!run(L, "patch.enemy(files.battle.ecinit001, 0, 5)", "bad.lua"), "a patch that is not a table");
    lua_settop(L, 0);
    skies_script_close(L);

    /* Without mods, the same retail files: no patches, the retail ai. */
    L = open_state();
    skies_tables_install_constants(L, NULL);
    loaded = skies_enemy_scripts_load(L, SKIES_SCRIPTING_TEST_DATA "/modded/retail");
    CHECK(loaded == 5, "retail alone: %d", loaded);
    CHECK(skies_enemy_stats_push(L, 0x6102, NULL) && integer_at(L, -1, "hp") == 60, "retail alone: the stats");
    lua_settop(L, 0);
    memset(&fixed, 0, sizeof(fixed));
    CHECK(skies_enemy_ai_decide(L, 0x6001, &backend, &command, &picker, error, sizeof(error)) == SKIES_AI_DECIDED &&
              command == 551,
          "retail alone: command %d", command);
    skies_script_close(L);

    /* Ships: a mod's file that defines the same rule file replaces it. */
    {
        ShipAnswers answers;
        SkiesShipBackend ship_backend = {ship_answer, &answers};
        short play[4];
        L = open_ship_state();
        CHECK(skies_ship_scripts_load_with_mods(L, dir) == 1, "the ship rule files");
        memset(&answers, 0, sizeof(answers));
        CHECK(skies_ship_ai_decide(L, 0x6301, 0, 0, &ship_backend, play, error, sizeof(error)) == SKIES_SHIP_DECIDED &&
                  play[1] == 2,
              "the mod's ship rules: {%d %d %d %d} %s", play[0], play[1], play[2], play[3], error);
        skies_script_close(L);
    }
}

/* The example mod in docs/modding/example-mod, over a made-up retail folder that has the
 * file and enemy it patches and an items name for its drop. */
static int write_text(const char *path, const char *text) {
    FILE *file = fopen(path, "wb");
    if (file == NULL) {
        return 0;
    }
    fputs(text, file);
    fclose(file);
    return 1;
}

static char *read_text(const char *path) {
    FILE *file = fopen(path, "rb");
    char *text;
    long length;
    if (file == NULL) {
        return NULL;
    }
    fseek(file, 0, SEEK_END);
    length = ftell(file);
    fseek(file, 0, SEEK_SET);
    text = calloc(1, (size_t)length + 1);
    if (text != NULL && fread(text, 1, (size_t)length, file) != (size_t)length) {
        free(text);
        text = NULL;
    }
    fclose(file);
    return text;
}

/* patch.enemy's and patch.formations' here and block: one field map's copy of an enemy
 * the disc holds alike in several, and one block of a world-map file. */
static void test_placed_patches(void) {
    lua_State *L = open_state();
    char error[512];
    int command, picker;
    Fixed fixed;
    SkiesEnemyAiBackend backend = {fixed_test, &fixed};
    skies_tables_install_constants(L, NULL);
    skies_enemy_scripts_load_with_mods(L, SKIES_SCRIPTING_TEST_DATA "/placed");
    /* The stats patch is kept for a001a's block alone, not for every field copy. */
    CHECK(skies_enemy_stats_patches_push(L, skies_enemy_record_scope(0x7101, SKIES_ENEMY_IN_FIELD)) == 0,
          "a here patch reached every copy");
    lua_settop(L, 0);
    CHECK(skies_enemy_stats_patches_push(L, skies_enemy_record_scope_at(0x7101, SKIES_ENEMY_IN_FIELD, 0x7203)) == 1,
          "the here patch for a001a's block");
    lua_settop(L, 0);
    CHECK(skies_enemy_stats_patches_push(L, skies_enemy_record_scope_at(0x7101, SKIES_ENEMY_IN_FIELD, 0x7201)) == 0,
          "the here patch reached a099a");
    lua_settop(L, 0);
    /* The own_ai is a099a's second block's alone. */
    CHECK(skies_enemy_ai_has(L, skies_enemy_record_scope_at(0x7101, SKIES_ENEMY_IN_FIELD, 0x7202)) &&
              !skies_enemy_ai_has(L, skies_enemy_record_scope_at(0x7101, SKIES_ENEMY_IN_FIELD, 0x7201)) &&
              !skies_enemy_ai_has(L, skies_enemy_record_scope(0x7101, SKIES_ENEMY_IN_FIELD)),
          "the block's own_ai");
    memset(&fixed, 0, sizeof(fixed));
    CHECK(skies_enemy_ai_decide(L, skies_enemy_record_scope_at(0x7101, SKIES_ENEMY_IN_FIELD, 0x7202), &backend,
                                &command, &picker, error, sizeof(error)) == SKIES_AI_DECIDED &&
              command == 552,
          "the block's own ai: command %d (%s)", command, error);
    /* A battle file's here patch is for that file alone (its place is the file). */
    CHECK(skies_enemy_stats_patches_push(L, skies_enemy_record_scope_at(0x7102, SKIES_ENEMY_IN_CONFIG,
                                                                        skies_enemy_file_place("../battle/ecinit119.dat"))) == 1 &&
              skies_enemy_stats_patches_push(L, skies_enemy_record_scope(0x7102, SKIES_ENEMY_IN_CONFIG)) == 0,
          "the battle file's here patch");
    lua_settop(L, 0);
    CHECK(skies_enemy_stats_patches_push(L, skies_enemy_record_scope_at(0x7102, SKIES_ENEMY_IN_CONFIG,
                                                                        skies_enemy_file_place("battle/ecinit078"))) == 0,
          "the here patch reached ecinit078");
    lua_settop(L, 0);
    /* The formations patch reaches block 2 only; block 3 does not exist. */
    CHECK(skies_enemy_block_patches_push(L, 0x7202) == 1 && skies_enemy_block_patches_push(L, 0x7201) == 0,
          "the block's formations patch");
    lua_settop(L, 0);
    CHECK(!run(L, "patch.enemy(files.field.a001a_ep, 0, { ai = function() return guard() end }, { here = true })",
               "bad.lua") &&
              strstr(lua_tostring(L, -1), "give own_ai") != NULL,
          "ai with here: %s", lua_tostring(L, -1));
    lua_settop(L, 0);
    CHECK(!run(L, "patch.formations(files.field.a001a_ep, {}, { here = true })", "bad.lua"),
          "here on a formations patch");
    lua_settop(L, 0);
    skies_script_close(L);
}

/* patch.enemy's copy_of: a new story-battle enemy, a copy of one the file holds, whose
 * stats and own_ai are its own (they reach its place alone, not the source's). */
static void test_added_enemies(void) {
    lua_State *L = open_state();
    char error[512];
    int command, picker, pairs[8][2], n;
    Fixed fixed;
    SkiesEnemyAiBackend backend = {fixed_test, &fixed};
    uint64_t copy20 = skies_enemy_record_scope_at(0x7401, SKIES_ENEMY_IN_EVENTS, skies_enemy_added_place(20));
    uint64_t copy21 = skies_enemy_record_scope_at(0x7401, SKIES_ENEMY_IN_EVENTS, skies_enemy_added_place(21));
    uint64_t source = skies_enemy_record_scope(0x7401, SKIES_ENEMY_IN_EVENTS);

    skies_tables_install_constants(L, NULL);
    reports[0] = 0;
    skies_enemy_scripts_load_with_mods(L, SKIES_SCRIPTING_TEST_DATA "/added");
    n = skies_enemy_event_additions(pairs, 8);
    CHECK(n == 3 && pairs[0][0] == 20 && pairs[0][1] == 3 && pairs[1][0] == 21 && pairs[1][1] == 3 &&
              pairs[2][0] == 24 && pairs[2][1] == 3,
          "the mods add 20, 21 and 24, copies of 3 (%d listed: %s)", n, reports);
    CHECK(skies_enemy_event_addition_model(20) == 0 && skies_enemy_event_addition_model(21) == 300 &&
              skies_enemy_event_addition_model(24) == 0 && skies_enemy_event_addition_model(3) == 0,
          "21 alone has a model of its own (20: %d, 21: %d, 24: %d)", skies_enemy_event_addition_model(20),
          skies_enemy_event_addition_model(21), skies_enemy_event_addition_model(24));
    CHECK(strstr(reports, "has an enemy 7 already") != NULL, "a copy_of on the disc's own id: %s", reports);
    CHECK(strstr(reports, "is a copy of 3 already") != NULL, "a second copy_of for one id: %s", reports);
    CHECK(strstr(reports, "no enemy 9 to copy") != NULL, "a copy_of with no source: %s", reports);
    CHECK(strstr(reports, "no enemy 20 to copy") != NULL, "a copy of a copy: %s", reports);
    /* Each copy's patches are its own; the later patch on 20 (no copy_of) joins them. */
    CHECK(skies_enemy_stats_patches_push(L, copy20) == 2, "the copy 20's two stats patches");
    lua_settop(L, 0);
    CHECK(skies_enemy_stats_patches_push(L, copy21) == 1, "the copy 21's stats patch");
    lua_settop(L, 0);
    CHECK(skies_enemy_stats_patches_push(L, source) == 0, "a copy's patch reached its source");
    lua_settop(L, 0);
    CHECK(skies_enemy_ai_has(L, copy20) && !skies_enemy_ai_has(L, copy21) && !skies_enemy_ai_has(L, source),
          "the own_ai is the copy 20's alone");
    memset(&fixed, 0, sizeof(fixed));
    CHECK(skies_enemy_ai_decide(L, copy20, &backend, &command, &picker, error, sizeof(error)) == SKIES_AI_DECIDED &&
              command == 552,
          "the copy's own ai: command %d (%s)", command, error);
    /* What patch.enemy refuses when it is called. */
    CHECK(!run(L, "patch.enemy(\"battle/ecinit001\", 30, { copy_of = 3 })", "bad.lua") &&
              strstr(lua_tostring(L, -1), "files.battle.epevent") != NULL,
          "copy_of outside epevent: %s", lua_tostring(L, -1));
    lua_settop(L, 0);
    CHECK(!run(L, "patch.enemy(files.battle.epevent, 30, { copy_of = 3 }, { here = true })", "bad.lua") &&
              strstr(lua_tostring(L, -1), "leave out here and block") != NULL,
          "copy_of with here: %s", lua_tostring(L, -1));
    lua_settop(L, 0);
    CHECK(!run(L, "patch.enemy(files.battle.epevent, 30, { copy_of = 3, ai = function() return guard() end })",
               "bad.lua") &&
              strstr(lua_tostring(L, -1), "give own_ai") != NULL,
          "copy_of with ai: %s", lua_tostring(L, -1));
    lua_settop(L, 0);
    CHECK(!run(L, "patch.enemy(files.battle.epevent, 255, { copy_of = 3 })", "bad.lua") &&
              strstr(lua_tostring(L, -1), "0 to 254") != NULL,
          "copy_of with id 255: %s", lua_tostring(L, -1));
    lua_settop(L, 0);
    CHECK(!run(L, "patch.enemy(files.battle.epevent, 30, { copy_of = 2.5 })", "bad.lua") &&
              strstr(lua_tostring(L, -1), "the id of the enemy to copy") != NULL,
          "copy_of not a whole number: %s", lua_tostring(L, -1));
    lua_settop(L, 0);
    CHECK(!run(L, "patch.enemy(files.battle.epevent, 30, { model = 300 })", "bad.lua") &&
              strstr(lua_tostring(L, -1), "model goes with copy_of") != NULL,
          "a model without copy_of: %s", lua_tostring(L, -1));
    lua_settop(L, 0);
    for (int i = 0; i < 4; i++) {
        static const char *const numbers[] = {"199", "1000", "300.5", "\"dragon\""};
        char source[128];
        snprintf(source, sizeof(source), "patch.enemy(files.battle.epevent, 30, { copy_of = 3, model = %s })",
                 numbers[i]);
        CHECK(!run(L, source, "bad.lua") && strstr(lua_tostring(L, -1), "200 to 999") != NULL, "model = %s: %s",
              numbers[i], lua_tostring(L, -1));
        lua_settop(L, 0);
    }
    skies_script_close(L);
}

/* The `game` table's readers (fork), as the tests set them. */
static int fake_flag(int n) { return n == 0xC10 || n == 3; }
static int fake_byte(int i) { return i == 6 ? 5 : 0; }
static int fake_level(int m) { return m == 0 ? 12 : m == 1 ? 11 : m == 2 ? 10 : 40; }
static int fake_party(int slot) { return slot < 3 ? slot : -1; }

/* Runs `source` and returns its integer result, or -9999 when it fails. */
static long long run_integer(lua_State *L, const char *source) {
    long long value = -9999;
    if (run(L, source, "game.lua") && lua_isinteger(L, -1)) {
        value = (long long)lua_tointeger(L, -1);
    }
    lua_settop(L, 0);
    return value;
}

/* Stats that follow the story (fork): the `game` table, and a patch.enemy whose stats are a
 * function called each time the record loads. */
static void test_story_stats(void) {
    static const SkiesEnemyGame readers = {fake_flag, fake_byte, fake_level, fake_party};
    const char *out = SKIES_SCRIPTING_TEST_OUT "/story";
    const SkiesTableDef *layout = skies_tables_layout("enemy");
    unsigned char record[SKIES_ENEMY_RECORD_SIZE];
    char path[1024], text[1024], error[512];
    const char *where = NULL;
    lua_State *L = open_state();
    int ok = 1;

    skies_enemy_game_set(NULL);
    CHECK(run_integer(L, "return game.level(0) + game.flag(3) + game.byte(6) + #game.party() + game.party_level()") == 0,
          "with no readers, everything reads 0");
    skies_enemy_game_set(&readers);
    CHECK(run_integer(L, "return game.flag(0xC10) * 10 + game.flag(0xC11)") == 10, "game.flag");
    CHECK(run_integer(L, "return game.byte(6)") == 5, "game.byte");
    CHECK(run_integer(L, "return game.level(1)") == 11, "game.level");
    CHECK(run_integer(L, "local p = game.party() return #p * 100 + p[1] * 10 + p[3]") == 302, "game.party");
    CHECK(run_integer(L, "return game.party_level()") == 11, "game.party_level: (12 + 11 + 10) / 3");
    CHECK(!run(L, "return game.level(6)", "bad.lua") && strstr(lua_tostring(L, -1), "0 (Vyse) to 5") != NULL,
          "a member past Gilder: %s", lua_tostring(L, -1));
    lua_settop(L, 0);
    CHECK(!run(L, "return game.byte(0x120)", "bad.lua"), "a byte past the table");
    lua_settop(L, 0);
    skies_script_close(L);

    /* A record of the story battles' file, its retail stats, and a mod whose stats follow
     * game.flag and game.party_level. */
    made_up_record(record);
    snprintf(path, sizeof(path), "%s/retail/battle", out);
    ok &= skies_script_make_folders(path);
    snprintf(path, sizeof(path), "%s/mods/ring", out);
    ok &= skies_script_make_folders(path);
    snprintf(path, sizeof(path), "%s/retail/battle/epevent.lua", out);
    snprintf(text, sizeof(text),
             "enemy {\n  source = { id = 4, program = 0x6601, record = 0x%016llX },\n  stats = { hp = 58 },\n}\n",
             (unsigned long long)skies_enemy_record_fingerprint(record));
    ok &= write_text(path, text);
    snprintf(path, sizeof(path), "%s/mods/ring/ring.lua", out);
    ok &= write_text(path, "patch.enemy(files.battle.epevent, 4, { stats = function(game)\n"
                           "  local tier = game.flag(0xC10) + game.flag(0xC11) * 2\n"
                           "  return { hp = 1000 * tier + game.party_level(), gold = 7 }\n"
                           "end })\n"
                           "patch.enemy(files.battle.epevent, 4, { stats = { exp = 9 } })\n");
    snprintf(path, sizeof(path), "%s/mods/load_order.txt", out);
    ok &= write_text(path, "ring\n");
    CHECK(ok, "cannot write the story folder under %s", out);

    L = open_state();
    skies_tables_install_constants(L, NULL);
    reports[0] = 0;
    CHECK(skies_enemy_scripts_load_with_mods(L, out) == 1 && strstr(reports, "1 mods, 2 patches") != NULL,
          "the story mod does not load cleanly: %s", reports);
    error[0] = 0;
    CHECK(layout != NULL &&
              skies_enemy_stats_write(L, layout, record, SKIES_ENEMY_IN_EVENTS, 0, &where, error, sizeof(error)) == 1,
          "the stats write: %s", error);
    CHECK(get32(record + 0x24) == 1011 && get16(record + 0x20) == 7 && get16(record + 0x1E) == 9,
          "the function's stats, then the table's: hp %u gold %u exp %u", get32(record + 0x24), get16(record + 0x20),
          get16(record + 0x1E));
    /* Each load calls it again: the story moved on. */
    skies_enemy_game_set(NULL);
    made_up_record(record);
    CHECK(skies_enemy_stats_write(L, layout, record, SKIES_ENEMY_IN_EVENTS, 0, &where, error, sizeof(error)) == 1 &&
              get32(record + 0x24) == 0,
          "the second load: hp %u (%s)", get32(record + 0x24), error);
    skies_enemy_game_set(&readers);
    lua_settop(L, 0);
    skies_script_close(L);

    /* A function that fails, or returns no table, is an error the hook reports. */
    snprintf(path, sizeof(path), "%s/mods/ring/ring.lua", out);
    ok = write_text(path, "patch.enemy(files.battle.epevent, 4, { stats = function(game) return 5 end })\n");
    L = open_state();
    skies_tables_install_constants(L, NULL);
    skies_enemy_scripts_load_with_mods(L, out);
    made_up_record(record);
    error[0] = 0;
    CHECK(ok && skies_enemy_stats_write(L, layout, record, SKIES_ENEMY_IN_EVENTS, 0, &where, error, sizeof(error)) == -1 &&
              strstr(error, "returned number, not a table") != NULL,
          "a function returning a number: %s", error);
    CHECK(!run(L, "patch.enemy(files.battle.epevent, 4, { stats = 3 })", "bad.lua") &&
              strstr(lua_tostring(L, -1), "a function that returns one") != NULL,
          "stats neither a table nor a function: %s", lua_tostring(L, -1));
    lua_settop(L, 0);
    skies_script_close(L);
    skies_enemy_game_set(NULL);
}

/* Mod rules (mod_rules.h): the console's values, then the mods' rules.lua in load order. */
static int run_rules(const char *source, char *error, size_t size) {
    return skies_mod_rules_run(source, (unsigned long)strlen(source), "test.lua", error, (unsigned long)size);
}

static void test_mod_rules(void) {
    char error[512];
    skies_mod_rules_reset();
    CHECK(skies_rule_prophecy_power() == 100 && skies_rule_blue_rogues_power() == 10 &&
              skies_rule_shop_hold_limit() == 99 && skies_rule_encounter_scale() == 0.5f,
          "the rules start at the console's values");
    CHECK(skies_mod_rules_load(SKIES_SCRIPTING_TEST_DATA "/modded") == 2, "both mods' rules files run");
    /* load_order.txt has second, then first: first's 20 wins over second's 10. */
    CHECK(skies_rule_prophecy_power() == 30 && skies_rule_shop_hold_limit() == 20 && skies_rule_blue_rogues_power() == 10,
          "a later mod wins; a rule no mod sets keeps the console's value (got %d, %d, %d)",
          skies_rule_prophecy_power(), skies_rule_shop_hold_limit(), skies_rule_blue_rogues_power());
    CHECK(!run_rules("rules { shop_hold_limit = 5, no_such = 1 }", error, sizeof(error)) &&
              strstr(error, "no rule no_such") != NULL && skies_rule_shop_hold_limit() == 20,
          "an unknown rule fails the file and changes nothing (%s)", error);
    CHECK(!run_rules("rules { shop_hold_limit = 150 }", error, sizeof(error)) &&
              strstr(error, "from 1 to 99") != NULL,
          "a value out of range fails (%s)", error);
    CHECK(!run_rules("rules { prophecy_power = 2.5 }", error, sizeof(error)) &&
              strstr(error, "whole numbers") != NULL,
          "a whole-number rule refuses a fraction (%s)", error);
    CHECK(run_rules("rules { encounter_scale = 0.025 }", error, sizeof(error)) &&
              skies_rule_encounter_scale() == 0.025f,
          "a fractional rule takes a fraction (%s)", error);
    skies_mod_rules_reset();
}

/* A call written with a plain number a question does not take is refused when the file
 * loads (skies_script_set_call_arguments), not when its line first runs. */
static int refused(lua_State *L, const char *source, const char *message) {
    int compiled = run(L, source, "calls.lua");
    int matches = !compiled && strstr(lua_tostring(L, -1), message) != NULL;
    if (!matches) {
        printf("  %s -> %s\n", source, compiled ? "compiled" : lua_tostring(L, -1));
    }
    lua_pop(L, 1);
    return matches;
}

static int accepted_call(lua_State *L, const char *source) {
    int compiled = run(L, source, "calls.lua");
    if (!compiled) {
        printf("  %s -> %s\n", source, lua_tostring(L, -1));
    }
    lua_pop(L, 1);
    return compiled;
}

static void test_call_arguments(void) {
    lua_State *L = open_state();
    CHECK(refused(L, "local f = function(self, battle) return chance(26) end",
                  "calls.lua:1: chance takes 11, 21, 31, 41, 51, 61, 71, 81, 91, not 26"),
          "chance(26) is refused with the numbers chance takes");
    CHECK(refused(L, "local f = function(self, battle)\n  return battle.round_is(\n    9) end",
                  "calls.lua:2: battle.round_is takes"),
          "a call over lines is refused at its name's line");
    CHECK(refused(L, "local f = function(self) return self.hp_at_most(1/3) end",
                  "self.hp_at_most takes 1/2, 1/4, 1/10, not 1/3"),
          "a fraction no question takes");
    CHECK(refused(L, "local f = function(self) return self.hp_full(1) end", "self.hp_full takes no argument, not 1"),
          "a number to a question that takes none");
    CHECK(refused(L, "local f = function() return chance() end", "not no argument"), "no number where one is needed");
    CHECK(refused(L, "local f = function() return target.random_party_without_status(0x100) end",
                  "target.random_party_without_status takes 0x4000"),
          "a picker's hex number");
    CHECK(refused(L, "local f = function(self) return self.flag(8) end", "self.flag takes 0, 1, 2"),
          "an old name's numbers (self.flag)");
    CHECK(accepted_call(L, "local f = function(self, battle, party)\n"
                           "  return chance(21) and chance( 91 ) and battle.round_is(1) and self.hp_at_most(1/2)\n"
                           "    and self.hp_at_most(0.5) and self.flag(3) and self.hp_full()\n"
                           "    and target.random_party_without_status(0x4000) and target.random_party()\n"
                           "end"),
          "calls with numbers the questions take");
    CHECK(accepted_call(L, "-- chance(26)\nlocal s = 'chance(26)' .. [[battle.round_is(9)]]\n"
                           "local n = 26\nlocal f = function(battle) return chance(n) or chance(20 + 1) or chance(26.0 + 0) end\n"
                           "local t = { chance = print } t.chance(26)"),
          "comments, strings, variables, expressions and other tables' fields are left alone");
    skies_script_close(L);
}

/* Mod places (mod_places.h): the place lines of the mods' mod.txt, in load order. */
static void test_mod_places(void) {
    const char *name;
    int count = skies_mod_places_load(SKIES_SCRIPTING_TEST_DATA "/modded");
    CHECK(count == 4, "both mods' routes are named, without the empty one (got %d)", count);
    name = skies_mod_place(360);
    CHECK(name != NULL && strcmp(name, "Sky Sanctum") == 0, "a later mod's name wins (%s)", name ? name : "-");
    name = skies_mod_place(361);
    CHECK(name != NULL && strcmp(name, "Kept Room") == 0, "an earlier mod's other name stays (%s)", name ? name : "-");
    CHECK(skies_mod_place(362) == NULL, "a place line without a name names nothing");
    name = skies_mod_place(363);
    CHECK(name != NULL && strcmp(name, "Trailing Spaces") == 0, "trailing spaces go (%s)", name ? name : "-");
    name = skies_mod_place(364);
    CHECK(name != NULL && strcmp(name, "A Name Much Longer Than The") == 0 && strlen(name) == SKIES_MOD_PLACE_LENGTH,
          "a long name is cut (%s)", name ? name : "-");
    CHECK(skies_mod_place(99) == NULL, "a route no mod names has no name");
    CHECK(skies_mod_places_load(NULL) == 0 && skies_mod_place(360) == NULL, "no folder: no names");

    /* Made up: one mod naming 70 routes, then one of them again. The table keeps 64 routes,
     * and a route it holds still takes a later name past that. */
    {
        char path[1024], text[4096];
        size_t used = 0;
        int ok = 1;
        snprintf(path, sizeof(path), "%s/places/mods/many", SKIES_SCRIPTING_TEST_OUT);
        ok &= skies_script_make_folders(path);
        for (int route = 400; route < 470; route++) {
            used += (size_t)snprintf(text + used, sizeof(text) - used, "place: %d Room %d\n", route, route);
        }
        snprintf(text + used, sizeof(text) - used, "place: 400 Renamed\n");
        snprintf(path, sizeof(path), "%s/places/mods/many/mod.txt", SKIES_SCRIPTING_TEST_OUT);
        ok &= write_text(path, text);
        snprintf(path, sizeof(path), "%s/places", SKIES_SCRIPTING_TEST_OUT);
        count = ok ? skies_mod_places_load(path) : -1;
        CHECK(count == 64, "64 routes are named (got %d)", count);
        name = skies_mod_place(463);
        CHECK(name != NULL && strcmp(name, "Room 463") == 0, "the 64th route keeps its name (%s)", name ? name : "-");
        CHECK(skies_mod_place(464) == NULL, "a 65th route is not named");
        name = skies_mod_place(400);
        CHECK(name != NULL && strcmp(name, "Renamed") == 0, "a named route takes a later name (%s)",
              name ? name : "-");
        skies_mod_places_load(NULL);
    }
}

/* The notes of a mod's rooms (mod_places.h): made up. */
static void test_mod_notes(void) {
    static const char text[] = "place: 400 Room\nnote: 400 a The Hall\n note : 400 a-c 0xD02 A Scale  \n"
                               "note: 400 cz 3 bells\nnote: 401 a Elsewhere\nnote: 400 A No such room\n"
                               "note: 400 c-a Backwards\nnote: 400 a 0xD03\nnote: 400 a 0xFFFFFF No such flag\n"
                               "note: 400 a A Text Much Longer Than The Space\n";
    const SkiesModNote *out[SKIES_MOD_NOTES_SHOWN];
    char path[1024];
    int ok = 1;
    snprintf(path, sizeof(path), "%s/notes/mods/noted", SKIES_SCRIPTING_TEST_OUT);
    ok &= skies_script_make_folders(path);
    snprintf(path, sizeof(path), "%s/notes/mods/noted/mod.txt", SKIES_SCRIPTING_TEST_OUT);
    ok &= write_text(path, text);
    snprintf(path, sizeof(path), "%s/notes", SKIES_SCRIPTING_TEST_OUT);
    CHECK(ok && skies_mod_places_load(path) == 1, "a note is no place");
    CHECK(skies_mod_notes(400, 'a', out, SKIES_MOD_NOTES_SHOWN) == 3, "room a has three notes; bad lines give none");
    CHECK(strcmp(out[0]->text, "The Hall") == 0 && out[0]->flag == -1, "a heading (%s)", out[0]->text);
    CHECK(strcmp(out[1]->text, "A Scale") == 0 && out[1]->flag == 0xD02, "a thing to do (%s)", out[1]->text);
    CHECK(strlen(out[2]->text) == SKIES_MOD_NOTE_LENGTH, "a long note is cut (%s)", out[2]->text);
    CHECK(skies_mod_notes(400, 'b', out, SKIES_MOD_NOTES_SHOWN) == 1, "a span of rooms");
    CHECK(skies_mod_notes(400, 'c', out, 1) == 1 && skies_mod_notes(400, 'z', out, 6) == 1 &&
              strcmp(out[0]->text, "3 bells") == 0 && out[0]->flag == -1,
          "no more than asked for, and a number is no flag");
    CHECK(skies_mod_notes(400, 'd', out, 6) == 0 && skies_mod_notes(402, 'a', out, 6) == 0 &&
              skies_mod_notes(400, 0, out, 6) == 0,
          "other rooms have none");
    skies_mod_places_load(NULL);
    CHECK(skies_mod_notes(400, 'a', out, 6) == 0, "no folder: no notes");
}

/* The islands mods put on the world map (mod_islands.h). */
static int run_islands(const char *source, char *error, size_t size) {
    return skies_mod_islands_run(source, (unsigned long)strlen(source), "test.lua", error, (unsigned long)size);
}

/* `source` is refused with `message`, and the islands there were stay as they are. */
static int island_refused(const char *source, const char *message) {
    char error[512] = "";
    int before = skies_mod_island_count();
    int ran = run_islands(source, error, sizeof(error));
    int matches = !ran && strstr(error, message) != NULL && skies_mod_island_count() == before;
    if (!matches) {
        printf("  %s -> %s\n", source, ran ? "ran" : error);
    }
    return matches;
}

static void test_mod_islands(void) {
    static const char pagoda[] = "island {\n  file = \"isle362.mld\", near = 4035, at = { 250, -120.5 }, height = 230,\n"
                                 "  turn = 45, landings = { [4362] = { name = \"Twin Dragon Pagoda\", reach = 90 } },\n}\n";
    char error[512];
    const SkiesModIsland *island;
    skies_mod_islands_reset();
    CHECK(skies_mod_island_count() == 0 && skies_mod_island(0) == NULL && skies_mod_landing(4362) == NULL &&
              skies_mod_landing_reach(4362) == 0.0f && skies_mod_landing_name(4362) == NULL,
          "without a mod there is no island, and no landing");
    CHECK(run_islands(pagoda, error, sizeof(error)) && skies_mod_island_count() == 1, "an island (%s)", error);
    island = skies_mod_island(0);
    CHECK(island != NULL && strcmp(island->file, "isle362.mld") == 0 && island->near == 4035 && island->x == 250.0f &&
              island->z == -120.5f && island->height == 230.0f && island->turn == 45.0f,
          "every field of it");
    CHECK(skies_mod_landing_reach(4362) == 90.0f && skies_mod_landing_name(4362) != NULL &&
              strcmp(skies_mod_landing_name(4362), "Twin Dragon Pagoda") == 0 && skies_mod_landing(4035) == NULL,
          "its landing, and no other");
    CHECK(run_islands("island { file = \"b.mld\", at = { -8400, 7200 }, height = -20, landings = "
                      "{ [4400] = { name = \"B\" } } }",
                      error, sizeof(error)) &&
              skies_mod_island_count() == 2 && skies_mod_island(1)->near == 0 && skies_mod_island(1)->turn == 0.0f &&
              skies_mod_landing_reach(4400) == 120.0f,
          "an island at a place of the map, with what it does not say (%s)", error);
    CHECK(run_islands("island { file = \"isle362.mld\", near = 4035, at = { 0, 300 }, height = 200 }", error,
                      sizeof(error)) &&
              skies_mod_island_count() == 2 && skies_mod_island(0)->z == 300.0f && skies_mod_landing(4362) == NULL,
          "a later mod's island of the same file takes the earlier one's place (%s)", error);

    CHECK(island_refused("island { file = \"c.mld\", at = { 0, 0 }, hight = 3 }", "an island has no field hight"),
          "a field that is not there");
    CHECK(island_refused("island { file = \"c.mld\", at = { 0, 0 } }", "height takes a number from -500 to 500"),
          "no height");
    CHECK(island_refused("island { file = \"c.mld\", at = { 0, 0 }, height = 0/0 }", "height takes"), "no number");
    CHECK(island_refused("island { file = \"c.mld\", at = 5, height = 1 }", "at takes two numbers"), "one number");
    CHECK(island_refused("island { file = \"c.mld\", at = { 8401, 0 }, height = 1 }", "from -8400 to 8400"),
          "off the map");
    CHECK(island_refused("island { file = \"c.mld\", near = 4035, at = { 0, 1300 }, height = 1 }",
                         "at's second takes a number from -1200 to 1200"),
          "too far from its landing to be there when it is seen");
    CHECK(island_refused("island { file = \"../c.mld\", at = { 0, 0 }, height = 1 }", "no folder"), "another folder");
    CHECK(island_refused("island { file = \"c.bin\", at = { 0, 0 }, height = 1 }", "is no .mld file"),
          "another kind of file");
    CHECK(island_refused("island { file = \"c.mld\", at = { 0, 0 }, height = 1, landings = { [4400] = "
                         "{ name = \"C\" } } }",
                         "b.mld has the landing 4400 already"),
          "a landing of another island");
    CHECK(island_refused("island { file = \"c.mld\", at = { 0, 0 }, height = 1, landings = { [4401] = "
                         "{ name = \"A name longer than the label can hold\" } } }",
                         "a text of 1 to 27 characters"),
          "a long name");
    CHECK(island_refused("island { file = \"c.mld\", at = { 0, 0 }, height = 1, landings = { [4401] = "
                         "{ name = \"C\", reach = 5 } } }",
                         "reach takes a number from 10 to 600"),
          "a reach nobody gets into");
    CHECK(island_refused("island { file = \"c.mld\", at = { 0, 0 }, height = 1 }\nisland { }", "test.lua:2"),
          "a file with a mistake adds none of its islands");
    CHECK(island_refused("island { file = \"b.mld\", at = { 0, 0 }, height = 99 }\nisland { }", "test.lua:2") &&
              skies_mod_island(1)->height == -20.0f && skies_mod_landing(4400) != NULL,
          "nor does it change one that was there");
    {
        char many[4096];
        size_t used = 0;
        for (int i = 0; i < SKIES_MOD_ISLANDS_MAX - 1; i++) { /* and two are there */
            used += (size_t)snprintf(many + used, sizeof(many) - used,
                                     "island { file = \"m%d.mld\", at = { 0, 0 }, height = 1 }\n", i);
        }
        CHECK(island_refused(many, "room for 16 islands"), "more islands than there is room for");
    }

    /* From the mods' folders, in load order; a file that fails is told of, and the others count. */
    {
        char path[1024];
        const char *out = SKIES_SCRIPTING_TEST_OUT "/islands";
        int ok = 1;
        for (int i = 0; i < 2; i++) {
            snprintf(path, sizeof(path), "%s/mods/%s", out, i ? "broken" : "pagoda");
            ok &= skies_script_make_folders(path);
            snprintf(path, sizeof(path), "%s/mods/%s/islands.lua", out, i ? "broken" : "pagoda");
            ok &= write_text(path, i ? "island { file = \"d.mld\" }\n" : pagoda);
        }
        CHECK(ok, "cannot write the islands' folder under %s", out);
        reports[0] = 0;
        CHECK(skies_mod_islands_load(out) == 1 && skies_mod_landing(4362) != NULL && skies_mod_landing(4400) == NULL,
              "the mods' folders: %d islands", skies_mod_island_count());
        CHECK(strstr(reports, "mods/broken/islands.lua:1: at takes two numbers") != NULL &&
                  strstr(reports, "its islands are not used") != NULL &&
                  strstr(reports, "island isle362.mld: 250, -120.5 from landing 4035, at height 230") != NULL,
              "what the log says: %s", reports);

        /* The enemy scripts' loader walks the same folders. It has no `island`, so it leaves the file alone. */
        lua_State *L = open_state();
        snprintf(path, sizeof(path), "%s/mods/pagoda", out);
        reports[0] = 0;
        skies_enemy_scripts_load(L, path);
        CHECK(strstr(reports, "islands.lua") == NULL, "the enemy scripts' loader ran islands.lua: %s", reports);
        skies_script_close(L);
    }
    CHECK(skies_mod_islands_load(NULL) == 0 && skies_mod_island(0) == NULL, "no folder: no islands");
}

static void test_example_mod(void) {
    const char *out = SKIES_SCRIPTING_TEST_OUT "/example";
    char path[1024], error[1024];
    char *patches = read_text(SKIES_SCRIPTING_EXAMPLE_MOD "/drill_sergeant/patches.lua");
    char *order = read_text(SKIES_SCRIPTING_EXAMPLE_MOD "/load_order.txt");
    Fixed fixed;
    SkiesEnemyAiBackend backend = {fixed_test, &fixed};
    int command, picker, ok = 1;
    lua_State *L;

    CHECK(patches != NULL && order != NULL, "the example mod's files");
    snprintf(path, sizeof(path), "%s/retail/battle", out);
    ok &= skies_script_make_folders(path);
    snprintf(path, sizeof(path), "%s/retail/names", out);
    ok &= skies_script_make_folders(path);
    snprintf(path, sizeof(path), "%s/mods/drill_sergeant", out);
    ok &= skies_script_make_folders(path);
    snprintf(path, sizeof(path), "%s/retail/battle/epevent.lua", out);
    ok &= write_text(path, "-- Made up.\n"
                           "enemy {\n"
                           "  source = { id = 0, program = 0x6501, record = 0x6502 },\n"
                           "  stats = { hp = 58 },\n"
                           "  ai = function(self, battle, party, enemies) return attack(target.default()) end,\n"
                           "}\n");
    snprintf(path, sizeof(path), "%s/retail/names/items.lua", out);
    ok &= write_text(path, "-- Made up.\nreturn {\n  moonberry = 7,\n}\n");
    snprintf(path, sizeof(path), "%s/mods/drill_sergeant/patches.lua", out);
    ok &= patches != NULL && write_text(path, patches);
    snprintf(path, sizeof(path), "%s/mods/load_order.txt", out);
    ok &= order != NULL && write_text(path, order);
    CHECK(ok, "cannot write the example's folder under %s", out);
    free(patches);
    free(order);

    L = open_state();
    snprintf(path, sizeof(path), "%s/retail", out);
    skies_tables_install_constants(L, path);
    reports[0] = 0;
    CHECK(skies_enemy_scripts_load_with_mods(L, out) == 2 && strstr(reports, "1 mods, 1 patches") != NULL,
          "the example mod does not load cleanly: %s", reports);
    CHECK(skies_enemy_stats_patches_push(L, skies_enemy_record_scope(0x6502, SKIES_ENEMY_IN_EVENTS)) == 1 && lua_istable(L, -1), "the example's stats patch");
    if (lua_istable(L, -1)) {
        lua_rawgeti(L, -1, 1);
        CHECK(integer_at(L, -1, "hp") == 300, "the example's HP");
        /* Written over a made-up record: the drop row names item 7. */
        {
            const SkiesTableDef *layout = skies_tables_layout("enemy");
            unsigned char record[SKIES_ENEMY_RECORD_SIZE];
            made_up_record(record);
            CHECK(layout != NULL && skies_tables_record_apply(L, -1, layout, record, error, sizeof(error)) &&
                      record[0x72 + 5] == 7 && record[0x72 + 3] == 2 && record[0x72 + 1] == 100,
                  "the example's stats over a record: %s", error);
        }
    }
    lua_settop(L, 0);
    memset(&fixed, 0, sizeof(fixed));
    fixed.answers[11] = 1; /* round 1: guard */
    CHECK(skies_enemy_ai_decide(L, 0x6501, &backend, &command, &picker, error, sizeof(error)) == SKIES_AI_DECIDED &&
              command == 551,
          "the example's round 1: command %d (%s)", command, error);
    memset(&fixed, 0, sizeof(fixed));
    fixed.answers[2] = 1; /* a quarter of its HP */
    CHECK(skies_enemy_ai_decide(L, 0x6501, &backend, &command, &picker, error, sizeof(error)) == SKIES_AI_DECIDED &&
              command == 550 && picker == 4,
          "the example at a quarter: command %d picker %d (%s)", command, picker, error);
    skies_script_close(L);
}

/* Writes `text` (a call skies_enemy_block_to_lua made) as <dir>/retail/<relative>. */
static int write_retail(const char *dir, const char *folder, const char *relative, const char *text) {
    char path[1200];
    snprintf(path, sizeof(path), "%s/retail/%s", dir, folder);
    if (!skies_script_make_folders(path)) {
        return 0;
    }
    snprintf(path, sizeof(path), "%s/retail/%s/%s", dir, folder, relative);
    return text != NULL && write_text(path, text);
}

/* Applies what `L` registered for `block` to a copy, as the game does when the file loads
 * (enemy_hook.c), and returns the copy (the caller frees it). */
static unsigned char *as_the_game_loads(lua_State *L, const SkiesEnemyBlock *table, const unsigned char *block,
                                        size_t length, int *written) {
    unsigned char *copy = malloc(length);
    char error[512] = "";
    memcpy(copy, block, length);
    *written = skies_enemy_block_write(L, table, copy, NULL, error, sizeof(error));
    CHECK(*written >= 0, "block write: %s", error);
    return copy;
}

/* Every byte that differs between two blocks lies in [from, to). */
static int differs_only_in(const unsigned char *a, const unsigned char *b, size_t length, size_t from, size_t to) {
    int changed = 0;
    for (size_t i = 0; i < length; i++) {
        if (a[i] != b[i]) {
            if (i < from || i >= to) {
                return 0;
            }
            changed = 1;
        }
    }
    return changed;
}

/*
 * A mod reaches the last entry of each list (2026-12-13: epevent's event_battles stopped at
 * row 72 of 256, and a mod's edits of rows 72 to 255 were dropped without a word). Blocks
 * laid out as the disc's: an .enp whose formations run up to the first record (with the
 * 0x60 bytes of 0xFF the disc leaves after each record), an .ect of eight routes, and an
 * epevent whose 256 rows end at its first record. Each is written as retail Lua, a mod
 * patches the last formation, route and row, and the bytes the game would load must change
 * there and nowhere else; without the mod they must come back unchanged.
 */
static void test_mods_reach_last_entries(void) {
    enum { FORMATIONS = 26, ROWS = 256, PADDING = 0x60 };
    static unsigned char enp[0x2A0 + FORMATIONS * 10 + 2 * (0x20C + PADDING)], ect[0x420],
        evp[0x640 + ROWS * 0x25 + 0x20C + PADDING], wide[0x640 + 300 * 0x25 + 0x20C];
    const char *modded = SKIES_SCRIPTING_TEST_OUT "/coverage", *plain = SKIES_SCRIPTING_TEST_OUT "/coverage_plain";
    const size_t first_enp = 0x2A0 + FORMATIONS * 10, first_evp = 0x640 + ROWS * 0x25;
    SkiesEnemyBlock formations, routes, rows, more;
    char path[1200], *lua[3];
    int ok = 1, written;
    unsigned char *loaded;
    lua_State *L;

    memset(enp, 0xFF, sizeof(enp));
    put32(enp, 0);
    put32(enp + 4, (uint32_t)first_enp);
    put32(enp + 8, 1);
    put32(enp + 12, (uint32_t)(first_enp + 0x20C + PADDING));
    for (int i = 0; i < FORMATIONS; i++) {
        unsigned char *f = enp + 0x2A0 + i * 10;
        f[0] = (unsigned char)(i + 1), f[1] = 0, f[2] = 0, f[3] = (unsigned char)(i & 1);
    }
    memset(enp + first_enp, 0, 0x20C);
    memset(enp + first_enp + 0x20C + PADDING, 0, 0x20C);

    memset(ect, 0, sizeof(ect));
    for (int route = 0; route < 8; route++) {
        put16(ect + route * 0x84, (uint16_t)(route + 1));
        put16(ect + route * 0x84 + 2, (uint16_t)(100 + route));
        for (int n = 0; n < 32; n++) {
            put16(ect + route * 0x84 + 4 + 4 * n, (uint16_t)(n % FORMATIONS));
            put16(ect + route * 0x84 + 6 + 4 * n, n == 0 ? 100 : 0);
        }
    }

    memset(evp, 0xFF, sizeof(evp));
    put32(evp, 0);
    put32(evp + 4, (uint32_t)first_evp);
    for (int row = 0; row < ROWS; row++) {
        unsigned char *r = evp + 0x640 + row * 0x25;
        r[0] = (unsigned char)(row % 5), r[1] = 0, r[2] = 0, r[3] = 0, r[34] = (unsigned char)(row % 3);
    }
    memset(evp + first_evp, 0, 0x20C);

    CHECK(skies_enemy_block_find(SKIES_ENEMY_FORMATIONS, enp, sizeof(enp), &formations) &&
              formations.count == FORMATIONS && formations.written == FORMATIONS && formations.extent == first_enp,
          "the formations reach the first record: count %d of %d, extent 0x%zX", formations.count, FORMATIONS,
          formations.extent);
    CHECK(skies_enemy_block_find(SKIES_ENEMY_RATES, ect, sizeof(ect), &routes) && routes.count == 8 &&
              routes.written == 8 && routes.extent == sizeof(ect),
          "the routes cover the .ect: count %d, extent 0x%zX of 0x%zX", routes.count, routes.extent, sizeof(ect));
    CHECK(skies_enemy_block_find(SKIES_ENEMY_EVENTS, evp, sizeof(evp), &rows) && rows.count == ROWS &&
              rows.written == ROWS && rows.extent == first_evp,
          "the event rows reach the first record: count %d of %d, extent 0x%zX", rows.count, ROWS, rows.extent);
    /* The count is the file's, not a number written down: 300 rows before the record, 300 rows. */
    memset(wide, 0xFF, sizeof(wide));
    put32(wide, 0);
    put32(wide + 4, 0x640 + 300 * 0x25);
    memset(wide + 0x640 + 300 * 0x25, 0, 0x20C);
    CHECK(skies_enemy_block_find(SKIES_ENEMY_EVENTS, wide, sizeof(wide), &more) && more.count == 300,
          "300 rows before the first record: count %d", more.count);

    lua[0] = skies_enemy_block_to_lua(&formations, enp);
    lua[1] = skies_enemy_block_to_lua(&routes, ect);
    lua[2] = skies_enemy_block_to_lua(&rows, evp);
    for (int pass = 0; pass < 2; pass++) {
        const char *dir = pass == 0 ? modded : plain;
        ok &= write_retail(dir, "field", "a000a_ep.lua", lua[0]);
        ok &= write_retail(dir, "field", "a000a_rates.lua", lua[1]);
        ok &= write_retail(dir, "battle", "epevent.lua", lua[2]);
    }
    snprintf(path, sizeof(path), "%s/mods/last", modded);
    ok &= skies_script_make_folders(path);
    snprintf(path, sizeof(path), "%s/mods/last/patches.lua", modded);
    {
        char patches[512];
        snprintf(patches, sizeof(patches),
                 "-- Made up: the last formation, route and row.\n"
                 "patch.formations(files.field.a000a_ep, { [%d] = { id = 99 } })\n"
                 "patch.encounter_rates(files.field.a000a_rates, { [8] = { rate = 777 } })\n"
                 "patch.event_battles(files.battle.epevent, { [%d] = { formation = 9 } })\n",
                 FORMATIONS - 1, ROWS - 1);
        ok &= write_text(path, patches);
    }
    CHECK(ok, "cannot write the coverage folders under %s", SKIES_SCRIPTING_TEST_OUT);
    for (int i = 0; i < 3; i++) {
        free(lua[i]);
    }

    /* With the mod: each patch lands on its last entry, and only there. */
    L = open_state();
    skies_tables_install_constants(L, NULL);
    reports[0] = 0;
    CHECK(skies_enemy_scripts_load_with_mods(L, modded) == 3 && strstr(reports, "1 mods, 3 patches") != NULL,
          "the coverage mod does not load cleanly: %s", reports);
    loaded = as_the_game_loads(L, &formations, enp, sizeof(enp), &written);
    CHECK(written == 1 && loaded[0x2A0 + (FORMATIONS - 1) * 10] == 99 &&
              differs_only_in(loaded, enp, sizeof(enp), 0x2A0 + (FORMATIONS - 1) * 10, first_enp),
          "the last formation's patch: written %d, id %d", written, loaded[0x2A0 + (FORMATIONS - 1) * 10]);
    free(loaded);
    loaded = as_the_game_loads(L, &routes, ect, sizeof(ect), &written);
    CHECK(written == 1 && loaded[7 * 0x84 + 2] == 777 >> 8 && loaded[7 * 0x84 + 3] == (777 & 0xFF) &&
              differs_only_in(loaded, ect, sizeof(ect), 7 * 0x84, sizeof(ect)),
          "route 8's patch: written %d", written);
    free(loaded);
    loaded = as_the_game_loads(L, &rows, evp, sizeof(evp), &written);
    CHECK(written == 1 && loaded[0x640 + (ROWS - 1) * 0x25 + 34] == 9 &&
              differs_only_in(loaded, evp, sizeof(evp), 0x640 + (ROWS - 1) * 0x25, first_evp),
          "row %d's patch: written %d, formation %d", ROWS - 1, written, loaded[0x640 + (ROWS - 1) * 0x25 + 34]);
    free(loaded);
    skies_script_close(L);

    /* Without it: the retail Lua gives back the disc's bytes, all of them. */
    L = open_state();
    skies_tables_install_constants(L, NULL);
    reports[0] = 0;
    CHECK(skies_enemy_scripts_load_with_mods(L, plain) == 3, "the plain folder: %s", reports);
    {
        const SkiesEnemyBlock *tables[3] = {&formations, &routes, &rows};
        const unsigned char *blocks[3] = {enp, ect, evp};
        const size_t lengths[3] = {sizeof(enp), sizeof(ect), sizeof(evp)};
        for (int i = 0; i < 3; i++) {
            loaded = as_the_game_loads(L, tables[i], blocks[i], lengths[i], &written);
            CHECK(written == 1 && memcmp(loaded, blocks[i], lengths[i]) == 0, "%s without a mod: written %d, %s",
                  skies_enemy_block_call(tables[i]->kind), written,
                  memcmp(loaded, blocks[i], lengths[i]) == 0 ? "same bytes" : "the bytes changed");
            free(loaded);
        }
    }
    skies_script_close(L);
}

/*
 * (fork, docs/twin-dragon-pagoda.md slice 2) A row of a mod's event_battles patch may be a
 * function of game, called each time the file loads: its table is written, nil leaves the
 * row, and an error or a value that is not a table leaves the row with a warning, never the
 * other rows. skies_enemy_event_row_fills_fallen names the rows written with
 * summons_fill_fallen = true at that load; a value of it that is not a boolean is an error.
 */
static char row_warnings[2048];
static void collect_row_warning(const char *message) {
    size_t used = strlen(row_warnings);
    snprintf(row_warnings + used, sizeof(row_warnings) - used, "%s\n", message);
}

static void test_event_row_functions(void) {
    enum { ROWS = 256, PADDING = 0x60 };
    static const SkiesEnemyGame readers = {fake_flag, fake_byte, fake_level, fake_party};
    static unsigned char evp[0x640 + ROWS * 0x25 + 0x20C + PADDING];
    const char *dir = SKIES_SCRIPTING_TEST_OUT "/row_functions";
    const size_t first_evp = 0x640 + ROWS * 0x25;
    SkiesEnemyBlock rows;
    char path[1200], *lua;
    int ok = 1, written;
    unsigned char *loaded;
    lua_State *L;

    memset(evp, 0xFF, sizeof(evp));
    put32(evp, 0);
    put32(evp + 4, (uint32_t)first_evp);
    for (int row = 0; row < ROWS; row++) {
        unsigned char *r = evp + 0x640 + row * 0x25;
        r[0] = (unsigned char)(row % 5), r[1] = 0, r[2] = 0, r[3] = 0, r[34] = (unsigned char)(row % 3);
    }
    memset(evp + first_evp, 0, 0x20C);
    CHECK(skies_enemy_block_find(SKIES_ENEMY_EVENTS, evp, sizeof(evp), &rows), "the made-up epevent");
    lua = skies_enemy_block_to_lua(&rows, evp);
    ok &= lua != NULL && write_retail(dir, "battle", "epevent.lua", lua);
    free(lua);
    snprintf(path, sizeof(path), "%s/mods/rows", dir);
    ok &= skies_script_make_folders(path);
    snprintf(path, sizeof(path), "%s/mods/rows/rows.lua", dir);
    ok &= write_text(path,
                     "-- Made up: row 250 follows flag 3 (set) and lets summons fill fallen slots, 251\n"
                     "-- flag 0xD20 (clear, so nil), 252 fails, 253 returns a number, 254 is a table as\n"
                     "-- before, 249 a table that says false (written again at the next load).\n"
                     "patch.event_battles(files.battle.epevent, {\n"
                     "  [249] = { formation = 6, summons_fill_fallen = false },\n"
                     "  [250] = function(game)\n"
                     "    if game.flag(3) == 1 then return { formation = 7, summons_fill_fallen = true,\n"
                     "      summon_instead = { [248] = 205 } } end\n"
                     "  end,\n"
                     "  [251] = function(game) if game.flag(0xD20) == 1 then return { formation = 8 } end end,\n"
                     "  [252] = function(game) error('made up') end,\n"
                     "  [253] = function(game) return 5 end,\n"
                     "  [254] = { formation = 9 },\n"
                     "  [248] = { formation = 5, summon_instead = { [248] = 205, [60] = 61 } },\n"
                     "  [247] = function(game) if game.flag(3) == 1 then return { summons_hp = 40 } end end,\n"
                     "})\n");
    snprintf(path, sizeof(path), "%s/mods/load_order.txt", dir);
    ok &= write_text(path, "rows\n");
    CHECK(ok, "cannot write the row functions' folder under %s", dir);

    skies_enemy_game_set(&readers);
    skies_enemy_tables_warn = collect_row_warning;
    row_warnings[0] = 0;
    L = open_state();
    skies_tables_install_constants(L, NULL);
    reports[0] = 0;
    CHECK(skies_enemy_scripts_load_with_mods(L, dir) == 1, "the rows mod does not load cleanly: %s", reports);
    loaded = as_the_game_loads(L, &rows, evp, sizeof(evp), &written);
    CHECK(written == 1 && loaded[0x640 + 250 * 0x25 + 34] == 7 && loaded[0x640 + 254 * 0x25 + 34] == 9,
          "rows 250 and 254: written %d, formations %d and %d", written, loaded[0x640 + 250 * 0x25 + 34],
          loaded[0x640 + 254 * 0x25 + 34]);
    for (int row = 251; row <= 253; row++) {
        CHECK(memcmp(loaded + 0x640 + row * 0x25, evp + 0x640 + row * 0x25, 0x25) == 0, "row %d is left as it was",
              row);
    }
    CHECK(memcmp(loaded, evp, 0x640 + 248 * 0x25) == 0, "rows 0 to 247 are the disc's (247 has an option alone)");
    CHECK(skies_enemy_event_row_summons_hp(247) == 40 && skies_enemy_event_row_summons_hp(250) == 100 &&
              skies_enemy_event_row_summons_hp(5) == 100 && skies_enemy_event_row_summons_hp(-1) == 100 &&
              skies_enemy_event_row_summons_hp(256) == 100,
          "summons_hp: row 247 %d (40), row 250 %d", skies_enemy_event_row_summons_hp(247),
          skies_enemy_event_row_summons_hp(250));
    CHECK(skies_enemy_event_row_fills_fallen(250) && !skies_enemy_event_row_fills_fallen(254) &&
              !skies_enemy_event_row_fills_fallen(249) && !skies_enemy_event_row_fills_fallen(251) &&
              !skies_enemy_event_row_fills_fallen(252) && !skies_enemy_event_row_fills_fallen(253) &&
              !skies_enemy_event_row_fills_fallen(5),
          "the rows written with summons_fill_fallen: 250 only (249 says false, 254 has none)");
    CHECK(loaded[0x640 + 249 * 0x25 + 34] == 6, "row 249's formation %d", loaded[0x640 + 249 * 0x25 + 34]);
    CHECK(skies_enemy_event_row_summon_instead(250, 248) == 205 && skies_enemy_event_row_summon_instead(250, 60) == 60 &&
              skies_enemy_event_row_summon_instead(254, 248) == 248 && skies_enemy_event_row_summon_instead(249, 248) == 248 &&
              skies_enemy_event_row_summon_instead(248, 60) == 61 && skies_enemy_event_row_summon_instead(-1, 248) == 248 &&
              loaded[0x640 + 250 * 0x25 + 34] == 7 && loaded[0x640 + 248 * 0x25 + 34] == 5,
          "summon_instead: row 250 %d (205), %d (60), row 254 %d, row 248 %d (61); the option is not a field",
          skies_enemy_event_row_summon_instead(250, 248), skies_enemy_event_row_summon_instead(250, 60),
          skies_enemy_event_row_summon_instead(254, 248), skies_enemy_event_row_summon_instead(248, 60));
    CHECK(strstr(row_warnings, "[252]: its function:") != NULL && strstr(row_warnings, "made up") != NULL &&
              strstr(row_warnings, "[253]: its function returned number, not a table") != NULL &&
              strstr(row_warnings, "[251]") == NULL,
          "the warnings: %s", row_warnings);
    free(loaded);

    /* The next load calls them again: with no flags set, row 250 is left as well. */
    skies_enemy_game_set(NULL);
    loaded = as_the_game_loads(L, &rows, evp, sizeof(evp), &written);
    CHECK(loaded[0x640 + 250 * 0x25 + 34] == evp[0x640 + 250 * 0x25 + 34] && !skies_enemy_event_row_fills_fallen(250) &&
              loaded[0x640 + 249 * 0x25 + 34] == 6,
          "the second load: row 250's formation %d", loaded[0x640 + 250 * 0x25 + 34]);
    CHECK(skies_enemy_event_row_summons_hp(247) == 100, "the second load clears row 247's summons_hp");
    CHECK(skies_enemy_event_row_summon_instead(250, 248) == 248 && skies_enemy_event_row_summon_instead(248, 60) == 61,
          "the second load clears row 250's summon_instead (%d) and keeps row 248's (%d)",
          skies_enemy_event_row_summon_instead(250, 248), skies_enemy_event_row_summon_instead(248, 60));
    free(loaded);

    /* summons_fill_fallen is true or false: anything else is the row's error, as a bad field is. */
    {
        char error[512] = "";
        unsigned char *scratch = malloc(sizeof(evp));
        CHECK(scratch != NULL, "out of memory");
        if (scratch != NULL) {
            memcpy(scratch, evp, sizeof(evp));
            CHECK(luaL_dostring(L, "return { [3] = { formation = 2, summons_fill_fallen = 1 } }") == LUA_OK,
                  "the made-up row");
            CHECK(!skies_enemy_block_apply(L, -1, &rows, scratch, error, sizeof(error)) &&
                      strstr(error, "[3]: summons_fill_fallen is true or false, not number") != NULL,
                  "a number for summons_fill_fallen: %s", error);
            lua_settop(L, 0);
            {
                static const struct {
                    const char *row, *message;
                } bad[] = {
                    {"summons_hp = 0", "[3]: summons_hp is a whole number from 1 to 100, not 0"},
                    {"summons_hp = 101", "[3]: summons_hp is a whole number from 1 to 100, not 101"},
                    {"summons_hp = 12.5", "[3]: summons_hp is a whole number from 1 to 100, not 12.5"},
                    {"summons_hp = true", "[3]: summons_hp is a whole number from 1 to 100, not boolean"},
                    {"summon_instead = 3", "[3]: summon_instead is a table { [summoned id] = id }, not number"},
                    {"summon_instead = { [248] = 300 }", "[3]: summon_instead [248] = 300: enemy ids are 0 to 254"},
                    {"summon_instead = { [248] = 'x' }", "[3]: summon_instead [248] = x: enemy ids are 0 to 254"},
                    {"summon_instead = { [1.5] = 205 }", "[3]: summon_instead [1.5]: enemy ids are 0 to 254"},
                    {"summon_instead = { a = 205 }", "[3]: summon_instead [a]: enemy ids are 0 to 254"},
                    {"summon_instead = { [255] = 205 }", "[3]: summon_instead [255]: enemy ids are 0 to 254"},
                    {"summon_instead = { [1]=1,[2]=2,[3]=3,[4]=4,[5]=5,[6]=6,[7]=7,[8]=8,[9]=9 }",
                     "[3]: summon_instead has more than 8 pairs"},
                };
                for (size_t i = 0; i < sizeof(bad) / sizeof(bad[0]); i++) {
                    char source[256];
                    snprintf(source, sizeof(source), "return { [3] = { formation = 2, %s } }", bad[i].row);
                    error[0] = 0;
                    memcpy(scratch, evp, sizeof(evp));
                    CHECK(luaL_dostring(L, source) == LUA_OK, "the made-up row %s", bad[i].row);
                    CHECK(!skies_enemy_block_apply(L, -1, &rows, scratch, error, sizeof(error)) &&
                              strstr(error, bad[i].message) != NULL,
                          "%s: %s", bad[i].row, error);
                    lua_settop(L, 0);
                }
                /* Eight pairs are fine, and the option is not a field. */
                CHECK(luaL_dostring(L, "return { [3] = { formation = 2, summon_instead = { [1]=1,[2]=2,[3]=3,[4]=4,[5]=5,[6]=6,[7]=7,[8]=8 } } }") == LUA_OK &&
                          skies_enemy_block_apply(L, -1, &rows, scratch, error, sizeof(error)),
                      "eight pairs: %s", error);
                lua_settop(L, 0);
            }
            free(scratch);
        }
    }
    skies_script_close(L);
    skies_enemy_tables_warn = NULL;
}

/*
 * (fork, docs/crewless-ship.md) A mod's event_battles patch may write story battles 256 to 319,
 * past the disc's 256: they are kept beside the file, whose bytes stay as they were, in the
 * file's layout and with the rows' options, and are written again at each load. Row 320 is an
 * error, and the disc's own list still ends at 255.
 */
static void test_event_rows_past_the_file(void) {
    enum { ROWS = SKIES_EVENT_ROWS_DISC, LAST = SKIES_EVENT_ROWS_ALL - 1 };
    static const SkiesEnemyGame readers = {fake_flag, fake_byte, fake_level, fake_party};
    static unsigned char evp[0x640 + ROWS * SKIES_EVENT_ROW_SIZE + 0x20C];
    const char *dir = SKIES_SCRIPTING_TEST_OUT "/rows_past";
    const size_t first_evp = 0x640 + ROWS * SKIES_EVENT_ROW_SIZE;
    unsigned char empty[SKIES_EVENT_ROW_SIZE];
    const unsigned char *row;
    SkiesEnemyBlock rows;
    char path[1200], error[512] = "", *lua;
    int ok = 1, written, by_mod = -1;
    unsigned char *loaded;
    lua_State *L;

    memset(empty, 0xFF, sizeof(empty));
    memset(evp, 0xFF, sizeof(evp));
    put32(evp, 0);
    put32(evp + 4, (uint32_t)first_evp);
    for (int n = 0; n < ROWS; n++) {
        evp[0x640 + n * SKIES_EVENT_ROW_SIZE] = (unsigned char)(n % 5);
    }
    memset(evp + first_evp, 0, 0x20C);
    CHECK(skies_enemy_block_find(SKIES_ENEMY_EVENTS, evp, sizeof(evp), &rows) && rows.count == ROWS,
          "the made-up epevent has %d rows", rows.count);
    lua = skies_enemy_block_to_lua(&rows, evp);
    ok &= lua != NULL && write_retail(dir, "battle", "epevent.lua", lua);
    free(lua);
    snprintf(path, sizeof(path), "%s/mods/past", dir);
    ok &= skies_script_make_folders(path);
    snprintf(path, sizeof(path), "%s/mods/past/rows.lua", dir);
    ok &= write_text(path,
                     "-- Made up: the first and the last row past the disc's, and one that follows flag 3 (set).\n"
                     "patch.event_battles(files.battle.epevent, {\n"
                     "  [256] = { group = 12, slots = { { kind = 254, x = 4, y = 8 } }, formation = 242,\n"
                     "    event_04 = 1, event_05 = 2, summons_hp = 40 },\n"
                     "  [257] = function(game)\n"
                     "    if game.flag(3) == 1 then return { formation = 7, summon_instead = { [248] = 205 } } end\n"
                     "  end,\n"
                     "  [319] = { group = 3, summons_fill_fallen = true },\n"
                     "})\n");
    snprintf(path, sizeof(path), "%s/mods/load_order.txt", dir);
    ok &= write_text(path, "past\n");
    CHECK(ok, "cannot write the folder of the rows past the file under %s", dir);

    skies_enemy_game_set(&readers);
    L = open_state();
    skies_tables_install_constants(L, NULL);
    reports[0] = 0;
    CHECK(skies_enemy_scripts_load_with_mods(L, dir) == 1, "the mod does not load cleanly: %s", reports);
    loaded = as_the_game_loads(L, &rows, evp, sizeof(evp), &written);
    CHECK(written == 1 && memcmp(loaded, evp, sizeof(evp)) == 0, "the file's own bytes stay as they were");
    free(loaded);
    row = skies_enemy_event_row_added(256, &by_mod);
    CHECK(row != NULL && by_mod == 1 && row[0] == 12 && row[1] == 254 && row[2] == 4 && row[3] == 8 && row[4] == 0xFF &&
              row[34] == 242 && row[35] == 1 && row[36] == 2,
          "row 256: written %d, group %d, formation %d", by_mod, row != NULL ? row[0] : -1, row != NULL ? row[34] : -1);
    row = skies_enemy_event_row_added(257, &by_mod);
    CHECK(row != NULL && by_mod == 1 && row[0] == 0xFF && row[34] == 7, "row 257, from its function");
    row = skies_enemy_event_row_added(LAST, &by_mod);
    CHECK(row != NULL && by_mod == 1 && row[0] == 3, "row %d, the last", LAST);
    row = skies_enemy_event_row_added(300, &by_mod);
    CHECK(row != NULL && by_mod == 0 && memcmp(row, empty, sizeof(empty)) == 0, "row 300, which no mod wrote, is empty");
    CHECK(skies_enemy_event_row_added(255, NULL) == NULL && skies_enemy_event_row_added(LAST + 1, NULL) == NULL &&
              skies_enemy_event_row_added(-1, NULL) == NULL,
          "rows -1, 255 and %d are not past the file's", LAST + 1);
    CHECK(skies_enemy_event_row_summons_hp(256) == 40 && skies_enemy_event_row_summons_hp(LAST) == 100 &&
              skies_enemy_event_row_fills_fallen(LAST) && !skies_enemy_event_row_fills_fallen(256) &&
              !skies_enemy_event_row_fills_fallen(LAST + 1) && skies_enemy_event_row_summon_instead(257, 248) == 205 &&
              skies_enemy_event_row_summon_instead(256, 248) == 248,
          "the rows' options: summons_hp %d, fallen %d, instead %d", skies_enemy_event_row_summons_hp(256),
          skies_enemy_event_row_fills_fallen(LAST), skies_enemy_event_row_summon_instead(257, 248));

    /* The next load starts from empty rows: with flag 3 clear, 257 is written by nobody. */
    skies_enemy_game_set(NULL);
    free(as_the_game_loads(L, &rows, evp, sizeof(evp), &written));
    row = skies_enemy_event_row_added(257, &by_mod);
    CHECK(row != NULL && by_mod == 0 && memcmp(row, empty, sizeof(empty)) == 0, "the second load leaves row 257 empty");
    row = skies_enemy_event_row_added(256, &by_mod);
    CHECK(row != NULL && by_mod == 1 && row[0] == 12, "the second load writes row 256 again");
    skies_script_close(L);

    /* One past the last: the patch is refused by name, and no row past the file's is left. */
    snprintf(path, sizeof(path), "%s/mods/past/more.lua", dir);
    CHECK(write_text(path, "patch.event_battles(files.battle.epevent, { [320] = { group = 1 } })\n"), "more.lua");
    L = open_state();
    skies_tables_install_constants(L, NULL);
    reports[0] = 0;
    skies_enemy_scripts_load_with_mods(L, dir);
    loaded = malloc(sizeof(evp));
    memcpy(loaded, evp, sizeof(evp));
    CHECK(skies_enemy_block_write(L, &rows, loaded, NULL, error, sizeof(error)) == -1 &&
              strstr(error, "has entries [0] to [319], not [320]") != NULL,
          "row 320: %s", error);
    row = skies_enemy_event_row_added(256, &by_mod);
    CHECK(row != NULL && by_mod == 0 && row[0] == 0xFF, "after a refused patch, no row past the file's is left");
    remove(path);

    /* The disc's own list names the file's rows only. */
    error[0] = 0;
    CHECK(luaL_dostring(L, "return { [256] = { group = 1 } }") == LUA_OK &&
              !skies_enemy_block_apply(L, -1, &rows, loaded, error, sizeof(error)) &&
              strstr(error, "has entries [0] to [255], not [256]") != NULL,
          "row 256 in the disc's own list: %s", error);
    free(loaded);
    skies_script_close(L);
}

/*
 * (fork) patch.enemy's round_begins, beside an own_ai: played by the record's scope with the
 * ai's four objects and questions, what it returns not looked at; an error is reported with
 * the enemy's name; and it is refused without an own_ai to go with.
 */
typedef struct Rounds {
    Fixed fixed; /* first, so fixed_test answers the questions */
    int percent;
    int ratings[6], set;
    int part[4], shown[4], parts; /* what show_part was called with */
    int asleep;                   /* how many of the party stand with status 0x400 */
    unsigned int bits;            /* what count_with_status was last asked */
} Rounds;

static int rounds_percent(void *context) { return ((Rounds *)context)->percent; }

static void rounds_ratings(void *context, const int ratings[6]) {
    Rounds *rounds = context;
    memcpy(rounds->ratings, ratings, sizeof(rounds->ratings));
    rounds->set++;
}

static void rounds_parts(void *context, int number, int shown) {
    Rounds *rounds = context;
    if (rounds->parts < 4) {
        rounds->part[rounds->parts] = number;
        rounds->shown[rounds->parts] = shown;
    }
    rounds->parts++;
}

static int rounds_with_status(void *context, unsigned int bits) {
    Rounds *rounds = context;
    rounds->bits = bits;
    return (bits & 0x400) != 0 ? rounds->asleep : 0;
}

static void test_round_begins(void) {
    static const int first[6] = {1, 2, 3, 4, 5, 6}, later[6] = {10, 10, 10, 10, 10, 42};
    const char *dir = SKIES_SCRIPTING_TEST_OUT "/round_begins";
    const uint64_t copy20 = skies_enemy_record_scope_at(0x7401, SKIES_ENEMY_IN_EVENTS, skies_enemy_added_place(20));
    const uint64_t copy21 = skies_enemy_record_scope_at(0x7401, SKIES_ENEMY_IN_EVENTS, skies_enemy_added_place(21));
    const uint64_t copy22 = skies_enemy_record_scope_at(0x7401, SKIES_ENEMY_IN_EVENTS, skies_enemy_added_place(22));
    const uint64_t copy29 = skies_enemy_record_scope_at(0x7401, SKIES_ENEMY_IN_EVENTS, skies_enemy_added_place(29));
    Rounds rounds;
    SkiesEnemyAiBackend backend = {fixed_test,   &rounds,           rounds_percent, rounds_ratings,
                                   rounds_parts, rounds_with_status};
    char path[1200], error[512] = "";
    int ok, command, picker;
    lua_State *L;

    ok = write_retail(dir, "battle", "epevent.lua",
                      "-- Made up: a story-battle file with one enemy.\n"
                      "enemy {\n"
                      "  source = { id = 3, program = 0x7301, record = 0x7401 },\n"
                      "  stats = { hp = 300 },\n"
                      "  ai = function(self, battle, party, enemies) return guard() end,\n"
                      "}\n");
    snprintf(path, sizeof(path), "%s/mods/rounds", dir);
    ok &= skies_script_make_folders(path);
    snprintf(path, sizeof(path), "%s/mods/rounds/enemies.lua", dir);
    ok &= write_text(path,
                     "-- Made up: 20 sets its ratings as a round begins, by the round, its HP and its\n"
                     "-- fellows; 21 has no round_begins; 22's fails.\n"
                     "patch.enemy(files.battle.epevent, 20, {\n"
                     "  copy_of = 3,\n"
                     "  round_begins = function(self, battle, party, enemies)\n"
                     "    if battle.round_is(1) then\n"
                     "      self.set_elements(1, 2, 3, 4, 5, 6)\n"
                     "      for part = 126, 127 do self.show_part(part, part == 127) end\n"
                     "    elseif enemies.count_is(3) and party.count_is(4) then\n"
                     "      self.set_elements({ 10, 10, 10, 10, 10, self.hp_percent() })\n"
                     "    end\n"
                     "    return 'not looked at'\n"
                     "  end,\n"
                     "  own_ai = function(self, battle, party, enemies) return run() end,\n"
                     "})\n"
                     "patch.enemy(files.battle.epevent, 21, { copy_of = 3, own_ai = function() return run() end })\n"
                     "patch.enemy(files.battle.epevent, 22, { copy_of = 3, own_ai = function() return run() end,\n"
                     "  round_begins = function(self) error('made up') end })\n"
                     "local parts = { { 128, true }, { -1, true }, { 1.5, true }, { 1, 1 }, { 1 }, { nil, true } }\n"
                     "for i, part in ipairs(parts) do\n"
                     "  patch.enemy(files.battle.epevent, 22 + i, { copy_of = 3,\n"
                     "    own_ai = function() return run() end,\n"
                     "    round_begins = function(self) self.show_part(part[1], part[2]) end })\n"
                     "end\n"
                     "-- 29 strikes a sleeper, or one confused, while the party has one\n"
                     "patch.enemy(files.battle.epevent, 29, { copy_of = 3, own_ai = function(self, battle, party)\n"
                     "  local pick = target.random_party_with_status\n"
                     "  if party.count_with_status(0x400) == 2 then return attack(pick(0x400)) end\n"
                     "  if party.count_with_status(0xC00) > 0 then return attack(pick(1)) end\n"
                     "  return attack(pick(0x40000000))\n"
                     "end })\n");
    snprintf(path, sizeof(path), "%s/mods/load_order.txt", dir);
    ok &= write_text(path, "rounds\n");
    CHECK(ok, "cannot write the round_begins folder under %s", dir);

    L = open_state();
    skies_tables_install_constants(L, NULL);
    reports[0] = 0;
    skies_enemy_scripts_load_with_mods(L, dir);
    CHECK(strstr(reports, "1 mods, 10 patches") != NULL, "the rounds mod does not load cleanly: %s", reports);

    /* Round 1, then a later one with three enemies and four of the party standing. */
    memset(&rounds, 0, sizeof(rounds));
    rounds.percent = 42;
    rounds.fixed.answers[11] = 1; /* battle.round_is */
    CHECK(skies_enemy_round_play(L, copy20, &backend, error, sizeof(error)) == SKIES_AI_DECIDED && rounds.set == 1 &&
              memcmp(rounds.ratings, first, sizeof(first)) == 0,
          "round 1: set %d times, first rating %d (%s)", rounds.set, rounds.ratings[0], error);
    CHECK(rounds.parts == 2 && rounds.part[0] == 126 && !rounds.shown[0] && rounds.part[1] == 127 && rounds.shown[1],
          "round 1: %d parts of its model, the first %d", rounds.parts, rounds.part[0]);
    /* A backend with no model behind it takes the call and does nothing. */
    backend.show_part = NULL;
    CHECK(skies_enemy_round_play(L, copy20, &backend, error, sizeof(error)) == SKIES_AI_DECIDED, "no show_part: %s",
          error);
    backend.show_part = rounds_parts;
    memset(&rounds, 0, sizeof(rounds));
    rounds.percent = 42;
    for (int i = 0; i < SKIES_API_TEST_COUNT; i++) {
        rounds.fixed.answers[i] = strcmp(skies_api_tests[i].method, "count_is") == 0 &&
                                  skies_api_tests[i].arg == (skies_api_tests[i].object == SKIES_API_ENEMIES ? 3 : 4);
    }
    CHECK(skies_enemy_round_play(L, copy20, &backend, error, sizeof(error)) == SKIES_AI_DECIDED && rounds.set == 1 &&
              memcmp(rounds.ratings, later, sizeof(later)) == 0 && lua_gettop(L) == 0,
          "a later round: set %d times, last rating %d (%s)", rounds.set, rounds.ratings[5], error);
    /* The own_ai beside it is asked as ever. */
    CHECK(skies_enemy_ai_decide(L, copy20, &backend, &command, &picker, error, sizeof(error)) == SKIES_AI_DECIDED &&
              command == 552,
          "the own_ai beside it: command %d (%s)", command, error);

    CHECK(skies_enemy_round_play(L, copy21, &backend, error, sizeof(error)) == SKIES_AI_NONE &&
              skies_enemy_round_play(L, 0x7301, &backend, error, sizeof(error)) == SKIES_AI_NONE &&
              skies_enemy_round_play(L, 0x9999, &backend, error, sizeof(error)) == SKIES_AI_NONE && lua_gettop(L) == 0,
          "an own_ai alone, a program's ai and an unknown enemy have no round_begins");
    CHECK(skies_enemy_round_play(L, copy22, &backend, error, sizeof(error)) == SKIES_AI_FAILED &&
              strstr(error, "enemy 22: round_begins: ") != NULL && strstr(error, "made up") != NULL && lua_gettop(L) == 0,
          "an error in round_begins: %s", error);
    memset(&rounds, 0, sizeof(rounds));
    for (int i = 23; i <= 28; i++) {
        const uint64_t copy =
            skies_enemy_record_scope_at(0x7401, SKIES_ENEMY_IN_EVENTS, skies_enemy_added_place(i));
        const int result = skies_enemy_round_play(L, copy, &backend, error, sizeof(error));
        CHECK(result == SKIES_AI_FAILED && rounds.parts == 0 &&
                  strstr(error, "takes a part's number, 0 to 127, and true or false") != NULL,
              "enemy %d calls show_part wrongly: %s", i, error);
    }

    /* Who sleeps: the count, and a picker of the scripts' own by the bit's place. */
    for (int asleep = 0; asleep <= 2; asleep++) {
        static const int pickers[3] = {SKIES_ENEMY_PICK_END - 1, SKIES_ENEMY_PICK_WITH_STATUS,
                                       SKIES_ENEMY_PICK_WITH_STATUS + 10};
        static const unsigned int asked[3] = {0xC00, 0xC00, 0x400};
        rounds.asleep = asleep;
        ok = skies_enemy_ai_decide(L, copy29, &backend, &command, &picker, error, sizeof(error));
        CHECK(ok == SKIES_AI_DECIDED && command == 550 && picker == pickers[asleep] && rounds.bits == asked[asleep],
              "%d asleep: command %d with picker %d, asked of %x (%s)", asleep, command, picker, rounds.bits, error);
    }
    backend.party_with_status = NULL; /* a backend with no battle behind it */
    CHECK(skies_enemy_ai_decide(L, copy29, &backend, &command, &picker, error, sizeof(error)) == SKIES_AI_DECIDED &&
              picker == SKIES_ENEMY_PICK_END - 1,
          "nobody to ask: picker %d (%s)", picker, error);
    CHECK(run(L, "return tostring(target.random_party_with_status(0x400))", "t.lua") &&
              strcmp(lua_tostring(L, -1), "target.random_party_with_status(1 << 10)") == 0,
          "its name: %s", lua_tostring(L, -1));
    lua_settop(L, 0);

    {
        static const struct {
            const char *patch, *message;
        } bad[] = {
            {"{ copy_of = 3, round_begins = function() end }", "round_begins goes with own_ai"},
            {"{ round_begins = function() end, ai = function() return run() end }", "round_begins goes with own_ai"},
            {"{ own_ai = function() return run() end, round_begins = 5 }", "round_begins are functions"},
            {"target.random_party_with_status(0xC00)", "takes one status bit"},
            {"target.random_party_with_status(0)", "takes a status bit"},
            {"target.random_party_with_status(0x80000000)", "takes a status bit"},
            {"target.random_party_with_status()", "takes a status bit"},
        };
        for (size_t i = 0; i < sizeof(bad) / sizeof(bad[0]); i++) {
            char source[256];
            snprintf(source, sizeof(source), "patch.enemy(files.battle.epevent, 30, %s)", bad[i].patch);
            CHECK(!run(L, source, "bad.lua") && strstr(lua_tostring(L, -1), bad[i].message) != NULL, "%s: %s",
                  bad[i].patch, lua_tostring(L, -1));
            lua_settop(L, 0);
        }
    }
    skies_script_close(L);
}

/* Every mod folder loads or is reported: 65 mods (one past the most), and a folder name
 * too long to keep, each get a warning naming the folder, never a silent skip. */
static void test_mod_list_limits(void) {
    const char *dir = SKIES_SCRIPTING_TEST_OUT "/many_mods";
    char names[SKIES_SCRIPT_MODS_MAX][64], path[1200], expect[200];
    int ok = 1, count;

    skies_script_remove_tree(dir);
    for (int i = 0; i <= SKIES_SCRIPT_MODS_MAX; i++) {
        snprintf(path, sizeof(path), "%s/mods/mod_%03d", dir, i);
        ok &= skies_script_make_folders(path);
    }
    snprintf(path, sizeof(path), "%s/mods/%s", dir,
             "a_mod_whose_folder_name_runs_on_for_well_over_sixty_four_characters_long");
    ok &= skies_script_make_folders(path);
    CHECK(ok, "cannot make the mods under %s", dir);
    reports[0] = 0;
    count = skies_script_mods(dir, names, SKIES_SCRIPT_MODS_MAX);
    /* The long name sorts first and is skipped, so mod_000 to mod_063 fit and mod_064 does not. */
    CHECK(count == SKIES_SCRIPT_MODS_MAX && strcmp(names[count - 1], "mod_063") == 0,
          "%d mods listed, the last %s", count, count > 0 ? names[count - 1] : "-");
    snprintf(expect, sizeof(expect), "mods/mod_064: more than %d mods; skipped", SKIES_SCRIPT_MODS_MAX);
    CHECK(strstr(reports, expect) != NULL && strstr(reports, "mods/mod_063: more than") == NULL,
          "the mods past the most are not reported: %s", reports);
    CHECK(strstr(reports, "a_mod_whose_folder_name_runs_on_for_well_over_sixty_four_characters_long: a mod's folder "
                          "name must be under 64 characters; skipped") != NULL,
          "a long name is not reported: %s", reports);
    /* load_order.txt: the same. */
    snprintf(path, sizeof(path), "%s/mods/load_order.txt", dir);
    CHECK(write_text(path, "mod_000\na_mod_whose_folder_name_runs_on_for_well_over_sixty_four_characters_long\n"),
          "load_order.txt");
    reports[0] = 0;
    count = skies_script_mods(dir, names, SKIES_SCRIPT_MODS_MAX);
    CHECK(count == 1 && strstr(reports, "must be under 64 characters") != NULL, "load_order.txt: %d mods: %s", count,
          reports);
    skies_script_remove_tree(dir);
}

int main(int argc, char **argv) {
    verbose = argc > 1 && strcmp(argv[1], "-v") == 0;
    skies_script_set_reporter(capture);
    test_api_table();
    test_sandbox();
    test_errors();
    test_constants();
    test_converter();
    test_checker_catches();
    test_folder();
    test_ship_converter();
    test_ship_scripts();
    test_enemy_stats();
    test_enemy_tables();
    test_mods();
    test_placed_patches();
    test_added_enemies();
    test_story_stats();
    test_mod_rules();
    test_mod_places();
    test_mod_notes();
    test_mod_islands();
    test_call_arguments();
    test_example_mod();
    test_mods_reach_last_entries();
    test_event_row_functions();
    test_event_rows_past_the_file();
    test_round_begins();
    test_mod_list_limits();
    if (failures != 0) {
        printf("%d check(s) failed\n", failures);
        return 1;
    }
    printf("scripting tests passed\n");
    return 0;
}
