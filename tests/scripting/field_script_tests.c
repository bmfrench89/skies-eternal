/*
 * Tests of the field-script decoder, decompiler, compiler and normal form (decision 0024,
 * docs/modding/field-scripts.md), on made-up scripts and a made-up opcode table only.
 * tools/checks.sh builds and runs them under the units-only preset:
 *
 *     cmake --build --preset units-only --target field_script_tests
 *     build/units-only/field_script_tests [-v]
 *
 * -v prints the Lua the decompiler writes for each script.
 */

#include "field_files.h"
#include "field_script.h"
#include "cigar.h"
#include "dreamcast_scenes.h"
#include "moonfish.h"
#include "scripting.h"

#include "lauxlib.h"
#include "lua.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int failures;
static int verbose;

#define CHECK(condition, ...)                                                                                          \
    do {                                                                                                               \
        if (!(condition)) {                                                                                            \
            failures++;                                                                                                \
            printf("FAIL %s:%d: ", __FILE__, __LINE__);                                                                \
            printf(__VA_ARGS__);                                                                                       \
            printf("\n");                                                                                              \
        }                                                                                                              \
    } while (0)

/* A made-up opcode table: some opcodes as the game numbers them, the rest invented. */
static FsTable table;

static void define(int opcode, const char *name, const char *layout, const char *types, int special) {
    table.op[opcode].name = name;
    table.op[opcode].layout = layout;
    table.op[opcode].types = types;
    table.op[opcode].special = special;
}

static void make_table(void) {
    memset(&table, 0, sizeof(table));
    define(0x00, "if", "XJ", "n.", FS_SPECIAL_IF);
    define(0x01, "stub", "!", ".", FS_SPECIAL_NONE);
    define(0x03, "switch", "XN(WJ)", "n.....", FS_SPECIAL_SWITCH);
    define(0x05, "set_byte", "X", "n", FS_SPECIAL_SET_BYTE);
    define(0x06, "set_var", "X", "n", FS_SPECIAL_SET_VAR);
    define(0x07, "set_table", "X", "n", FS_SPECIAL_SET_TABLE);
    define(0x09, "available", "#9", "..", FS_SPECIAL_FRAME);
    define(0x0A, "goto", "J", ".", FS_SPECIAL_GOTO);
    define(0x0B, "call", "J", ".", FS_SPECIAL_CALL);
    define(0x0C, "return", "", "", FS_SPECIAL_RETURN);
    define(0x10, "wait", "X", "n", FS_SPECIAL_NONE);
    define(0x11, "set", "X", "f", FS_SPECIAL_NONE);
    define(0x12, "clear", "X", "f", FS_SPECIAL_NONE);
    define(0x17, "load_file", "S", ".", FS_SPECIAL_NONE);
    define(0x18, "print_text", "T", ".", FS_SPECIAL_NONE);
    define(0x1E, "face", "XX", "on", FS_SPECIAL_NONE);
    define(0x20, "walk", "XXXX", "onnn", FS_SPECIAL_NONE);
    define(0x21, "take_item", "X", "n", FS_SPECIAL_NONE);
    define(0x22, "get_item_count", "X", "n", FS_SPECIAL_NONE);
    define(0x50, "track", "CXP(XXX)", "..n.nnn.", FS_SPECIAL_NONE);
    define(0x77, "create_objects", "#A", "nn", FS_SPECIAL_NONE);
    define(0x81, "later", "#B", "..", FS_SPECIAL_LATER);
    define(0x90, "say", "RX", ".i", FS_SPECIAL_NONE);
    define(0x91, "ask", "XRX", "n.i", FS_SPECIAL_NONE);
    define(0x99, "pairs_table", "N(XXX)", "..nnn.", FS_SPECIAL_NONE);
    define(0x9A, "queue", "XN(X)", "n..o.", FS_SPECIAL_NONE);
    define(0xA2, "camera_effect", "@XX", ".nn", FS_SPECIAL_NONE);
    define(0x10A, "party_learn", "XX", "on", FS_SPECIAL_NONE); /* the port's own, past the disc's */
    define(0x10B, "object_shown", "XX", "nn", FS_SPECIAL_NONE);
    define(0x10C, "player_push", "XXXXXXX", "nnnnnnn", FS_SPECIAL_NONE);
}

static void add_text(FsMessages *m, const char *key, const char *text) {
    fs_messages_add(m, key, key, (const uint8_t *)text, strlen(text), fs_default_frame, 2);
}

static void add_inline(FsMessages *m, const char *key, const char *text) {
    FsMessage *item = fs_messages_add(m, key, NULL, (const uint8_t *)text, strlen(text), NULL, 0);
    item->inline_text = 1;
}

static lua_State *state;

/* Compiles `lua` with its text; 1 on success (the bytes in `out`). */
static int compile(const char *lua, const FsMessages *texts, const FsStrings *strings, FsBuffer *out, char *error) {
    return fs_compile(&table, strings, texts, lua, strlen(lua), "test.lua", out, error, 400);
}

/*
 * The round trip at the heart of the extraction: bytes -> decode -> decompile (Lua and
 * text table, written and read back through Lua) -> compile -> decode, and the two normal
 * forms must be equal. The Lua must also be Lua (luaL_loadbuffer: syntax, labels).
 */
static void round_trip(const char *what, const uint8_t *bytes, size_t length, const FsStrings *known) {
    FsScript first;
    CHECK(fs_decode(&first, &table, bytes, (uint32_t)length), "%s: does not decode: %s", what, first.problem);
    FsStrings strings = {0};
    for (size_t i = 0; known != NULL && i < known->count; i++) {
        fs_strings_add(&strings, known->ident[i], known->value[i]);
    }
    FsDecompiled lua;
    char error[400];
    if (!fs_decompile(&first, "test", &strings, &lua, error, sizeof(error))) {
        CHECK(0, "%s: does not decompile: %s", what, error);
        if (verbose) {
            FsBuffer nf = {0};
            fs_normal_form(&first, &nf);
            printf("%s", nf.data);
            fs_buffer_free(&nf);
        }
        fs_free(&first);
        fs_strings_free(&strings);
        return;
    }
    if (verbose) {
        printf("---- %s\n%s", what, lua.lua.data);
    }
    CHECK(luaL_loadbuffer(state, lua.lua.data, lua.lua.length, "=decompiled") == LUA_OK, "%s: not Lua: %s", what,
          lua_tostring(state, -1));
    lua_settop(state, 0);

    FsBuffer text = {0};
    fs_messages_write(&lua.messages, "test", &text);
    if (verbose) {
        printf("%s", text.data);
    }
    FsMessages loaded = {0};
    CHECK(skies_field_texts_load(state, text.data, text.length, "text/test.lua", &loaded, error, sizeof(error)),
          "%s: the text table does not load: %s", what, error);
    FsBuffer names = {0};
    skies_field_strings_write(&strings, &names);
    FsStrings strings_loaded = {0};
    CHECK(skies_field_strings_load(state, names.data, names.length, "names/files.lua", &strings_loaded, error,
                                   sizeof(error)),
          "%s: names/files.lua does not load: %s", what, error);

    FsBuffer again = {0};
    if (!fs_compile(&table, &strings_loaded, &loaded, lua.lua.data, lua.lua.length, "decompiled.lua", &again, error,
                    sizeof(error))) {
        CHECK(0, "%s: the decompiled Lua does not compile: %s", what, error);
    } else {
        FsScript second;
        CHECK(fs_decode(&second, &table, (const uint8_t *)again.data, (uint32_t)again.length), "%s: no decode", what);
        char difference[700];
        CHECK(fs_compare(&first, &second, difference, sizeof(difference)), "%s: normal forms differ: %s", what,
              difference);
        fs_free(&second);
    }
    fs_buffer_free(&again);
    fs_buffer_free(&names);
    fs_buffer_free(&text);
    fs_messages_free(&loaded);
    fs_strings_free(&strings_loaded);
    fs_decompiled_free(&lua);
    fs_strings_free(&strings);
    fs_free(&first);
}

/* Compiles Lua, then round-trips the result. */
static void lua_round_trip(const char *what, const char *source, const FsMessages *texts, const FsStrings *strings) {
    FsBuffer bytes = {0};
    char error[400];
    if (!compile(source, texts, strings, &bytes, error)) {
        CHECK(0, "%s: does not compile: %s", what, error);
        return;
    }
    round_trip(what, (const uint8_t *)bytes.data, bytes.length, strings);
    fs_buffer_free(&bytes);
}

static void expect_error(const char *what, const char *source, const char *wanted) {
    FsBuffer bytes = {0};
    FsMessages texts = {0};
    add_text(&texts, "Ms001", "Hello.\\e");
    char error[400];
    int ok = compile(source, &texts, NULL, &bytes, error);
    CHECK(!ok, "%s: compiled, but should not", what);
    CHECK(ok || strstr(error, wanted) != NULL, "%s: error %s does not say %s", what, error, wanted);
    fs_buffer_free(&bytes);
    fs_messages_free(&texts);
}

/* --------------------------------------------------------------------------- */

/* The port's own opcodes (0x10A to 0x10C, past the disc's): each compiles to its opcode word
 * and its expressions, and round-trips. */
static void test_port_opcode(void) {
    const char *source = "date(2002, 6, 14, 3)\n"
                         "function init()\n"
                         "  if flag(flags.f0C17) then\n"
                         "    party_learn(party.vyse, 62)\n"
                         "  end\n"
                         "  object_shown(5000, 1)\n"
                         "  player_push(0, 1.5, -20, -40, 20, 40, 44)\n"
                         "  return\n"
                         "end\n";
    FsMessages texts = {0};
    FsStrings strings = {0};
    FsBuffer bytes = {0};
    char error[400];
    if (!compile(source, &texts, &strings, &bytes, error)) {
        CHECK(0, "the port's commands: do not compile: %s", error);
        return;
    }
    for (uint8_t opcode = 0x0A; opcode <= 0x0C; opcode++) {
        const uint8_t word[4] = {0x00, 0x00, 0x01, opcode};
        int found = 0;
        for (size_t i = 0; i + 4 <= bytes.length; i += 4) {
            found += memcmp(bytes.data + i, word, 4) == 0;
        }
        CHECK(found == 1, "the port's commands: opcode 0x1%02X found %d times", opcode, found);
    }
    fs_buffer_free(&bytes);
    lua_round_trip("the port's commands", source, &texts, &strings);
}

static void test_control_flow(void) {
    FsMessages texts = {0};
    add_text(&texts, "Ms001", "\\h(\x81\x73Gordo\x81\x74)Hmm.\\e");
    add_text(&texts, "Ms002", "\\h(\x81\x73Old\x7FMan\x81\x74)Hi.\\nThere.\\e");
    add_text(&texts, "Ms003", "Plain ]] text.\\e");
    add_text(&texts, "MsJp", "\x82\xa0\x82\xa2\\e");
    add_inline(&texts, "inline_1", "q18 \x94\xad\\c");
    FsStrings strings = {0};
    fs_strings_add(&strings, "a013a01_mld", "a013a01.mld");
    const char *source =
        "local text = require \"text/test\"\n"
        "date(2002, 6, 14, 3)\n"
        "function init()\n"
        "  set(flags.f043F)\n"
        "  if flag(flags.f0509) == 0 then\n"
        "    set(flags.f0509)\n"
        "  elseif var.v14 > 2 and var.v14 < 10 then\n"
        "    var.v55 = var.v14\n"
        "  else\n"
        "    byte.b30 = byte.b30 + 1\n"
        "    byte.b31 = (byte.b31 + 1)\n"
        "  end\n"
        "  while var.answer ~= 3 do\n"
        "    if var.gold < 100 then break end\n"
        "    var.gold = var.gold - 100 * 2\n"
        "    tbl.t64 = (var.v1 + 2) * 3 % 7\n"
        "  end\n"
        "  sound_setup()\n"
        "  go.call(sound_setup)\n"
        "  load_file(files.a013a01_mld)\n"
        "  print_text(text.inline_1)\n"
        "  return\n"
        "end\n"
        "\n"
        "-- Object 3026's talk script.\n"
        "function M03026()\n"
        "  available(flag(flags.f0400) == 1)\n"
        "  face(obj.o3026, 2)\n"
        "  say(text.Ms001, none)\n"
        "  go.later(70, function() face(party.vyse, 1) end)\n"
        "  later(none, function() var.v3 = 4 end)\n"
        "  go.walk(obj.o3026, 120, 0, -40.5)\n"
        "  say(text.Ms002, 1)\n"
        "  ask(0, text.Ms003, -2)\n"
        "  switch(var.answer, 0, L1, 1, L2, default, L3)\n"
        "  ::L1::\n"
        "  wait(30)\n"
        "  ::L2::\n"
        "  if not (var.answer == 1) then goto L3 end\n"
        "  goto L1\n"
        "  ::L3::\n"
        "  create_objects(5, all)\n"
        "end\n"
        "\n"
        "function sound_setup()\n"
        "  available()\n"
        "  pairs_table({{1, 2, 3}, {4, 5, 6}})\n"
        "  go.pairs_table({})\n"
        "  track(9, {{7, 8, 9}, {10, 11, 12}})\n"
        "  queue(2, {obj.o3, party.vyse})\n"
        "  camera_effect(1 + 2, ground)\n"
        "  create_objects(5, 1, 2, var.v9)\n"
        "  wait(imm(5, 128))\n"
        "  wait(rpn{0x5000000A, 0x04000000, 0x44826000})\n"
        "  wait(assign(var.v1, 2))\n"
        "  say(text.MsJp, num(1))\n"
        "  if var.v1 == 1 then return end\n"
        "  fall_into(tail)\n"
        "end\n"
        "\n"
        "local function tail()\n"
        "  clear(flags.f0001)\n"
        "  stub()\n"
        "end\n";
    lua_round_trip("control flow", source, &texts, &strings);
    fs_messages_free(&texts);
    fs_strings_free(&strings);
}

/* A tiny assembler for scripts the compiler would not write. */
typedef struct Asm {
    uint32_t words[1024];
    int count;
    int label[64];
    struct {
        int at, label, masked;
    } refs[64];
    int ref_count;
    char names[32][17];
    int entry_label[32];
    int entries;
} Asm;

static void w(Asm *a, uint32_t word) {
    a->words[a->count++] = word;
}

static void here(Asm *a, int label) {
    a->label[label] = a->count;
}

static void ref(Asm *a, int label) {
    a->refs[a->ref_count].at = a->count;
    a->refs[a->ref_count].label = label;
    a->refs[a->ref_count].masked = 1;
    a->ref_count++;
    w(a, 0);
}

static void entry(Asm *a, const char *name, int label) {
    snprintf(a->names[a->entries], 17, "%s", name);
    a->entry_label[a->entries++] = label;
}

static void text_words(Asm *a, const char *text) {
    size_t n = strlen(text) + 1;
    uint8_t bytes[256] = {0};
    memcpy(bytes, text, n);
    for (size_t i = 0; i < (n + 3) / 4; i++) {
        w(a, (uint32_t)bytes[4 * i] << 24 | (uint32_t)bytes[4 * i + 1] << 16 | (uint32_t)bytes[4 * i + 2] << 8 |
                 bytes[4 * i + 3]);
    }
}

static void put32(uint8_t *p, uint32_t v) {
    p[0] = (uint8_t)(v >> 24);
    p[1] = (uint8_t)(v >> 16);
    p[2] = (uint8_t)(v >> 8);
    p[3] = (uint8_t)v;
}

static size_t assemble(Asm *a, uint8_t *out) {
    for (int i = 0; i < a->ref_count; i++) {
        a->words[a->refs[i].at] = (uint32_t)(4 * (a->label[a->refs[i].label] - a->refs[i].at));
    }
    memset(out, 0, 12);
    put32(out + 8, (uint32_t)a->entries);
    size_t at = 12;
    for (int i = 0; i < a->entries; i++) {
        memset(out + at, 0, 20);
        put32(out + at, (uint32_t)(4 * a->label[a->entry_label[i]]));
        memcpy(out + at + 4, a->names[i], strlen(a->names[i]));
        at += 20;
    }
    for (int i = 0; i < a->count; i++) {
        put32(out + at, a->words[i]);
        at += 4;
    }
    return at;
}

static void frame(Asm *a) {
    w(a, 9);
    w(a, 0x04000000u);
    w(a, 0x3F800000u);
    w(a, 0x1D);
}

/* Shapes from the disc the compiler does not write itself: little-endian words, dead code,
 * jumps into another entry, a fall into the next entry and into a message, an expression
 * that leaves two values, a goto the game mangles, an @ layout and a padded payload. */
static void test_odd_shapes(void) {
    Asm a;
    memset(&a, 0, sizeof(a));
    enum { E_A, E_B, MSG, MID, LOOP, DEAD, OUT, MSG2, E_C };
    entry(&a, "first", E_A);
    entry(&a, "second", E_B);
    entry(&a, "Msg", MSG);
    entry(&a, "a11cut2.5", E_C);
    entry(&a, "Msg2", MSG2);

    here(&a, E_A);
    frame(&a);
    w(&a, 0x10); /* wait 30, with an expression that leaves two values */
    w(&a, 0x5000000A);
    w(&a, 0x04000000);
    w(&a, 0x41F00000);
    w(&a, 0x1D);
    w(&a, 0xD); /* chained */
    w(&a, 0x90); /* say Msg, value: an immediate 1 */
    ref(&a, MSG);
    w(&a, 0x08000100);
    w(&a, 0x1D);
    w(&a, 0x0B000000); /* call, little-endian opcode word */
    ref(&a, MID);
    w(&a, 0x00); /* if not (flag) -> into the middle of the second entry */
    w(&a, 0x20000005);
    w(&a, 0x1D);
    ref(&a, MID);
    w(&a, 0x0C000000); /* return, little-endian */
    here(&a, DEAD);
    w(&a, 0x10); /* dead code: nothing reaches it */
    w(&a, 0x7F7FFFFF);
    w(&a, 0x0C);

    here(&a, MSG);
    w(&a, 9);
    w(&a, 0x04000000u);
    w(&a, 0x3F800000u);
    w(&a, 0x1D);
    text_words(&a, "\\h(\x81\x73Vyse\x81\x74)Hi.\\e");

    here(&a, E_B);
    frame(&a);
    w(&a, 0xA2); /* camera_effect, @ layout: its opcode word is the first token */
    w(&a, 0x04000000);
    w(&a, 0x40000000);
    w(&a, 0x1D);
    w(&a, 0x7F7FFFFF);
    here(&a, MID);
    here(&a, LOOP);
    w(&a, 0x81); /* later 5, padded payload: { wait 1 } and a spare word */
    w(&a, 0x08000500);
    w(&a, 0x1D);
    w(&a, 20);
    w(&a, 0x10);
    w(&a, 0x04000000);
    w(&a, 0x3F800000);
    w(&a, 0x1D);
    w(&a, 0xDEADBEEF);
    w(&a, 0x00); /* if var.v1 then (loop back: a while the compiler would not write) */
    w(&a, 0x50000001);
    w(&a, 0x1D);
    ref(&a, OUT);
    w(&a, 0x0A); /* goto LOOP */
    ref(&a, LOOP);
    here(&a, OUT);
    w(&a, 0x0A); /* goto, mangled by the game: kept as its word */
    w(&a, 0x00F0FFFF);
    w(&a, 0x10); /* never reached: the goto above leaves */
    here(&a, E_C);
    frame(&a);
    w(&a, 0x12);
    w(&a, 0x04000000);
    w(&a, 0x40000000);
    w(&a, 0x1D);
    /* falls into a message */
    here(&a, MSG2);
    w(&a, 9);
    w(&a, 0x04000000u);
    w(&a, 0x3F800000u);
    w(&a, 0x1D);
    text_words(&a, "End.\\c");
    uint8_t bytes[8192];
    size_t length = assemble(&a, bytes);
    round_trip("odd shapes", bytes, length, NULL);
}

static void test_errors(void) {
    expect_error("unknown command", "function a() frobnicate(1) return end", "frobnicate is not a command");
    expect_error("runs off", "function a() wait(1) end", "runs off its end");
    expect_error("unknown label", "function a() goto nowhere end", "nowhere is neither");
    expect_error("not", "function a() if not var.v1 == 1 then wait(1) end return end", "'(' expected");
    expect_error("command name", "function wait() return end", "has the name of a command");
    expect_error("arguments", "function a() face(1) return end", "takes more arguments");
    expect_error("text", "function a() say(text.Nope, none) return end", "text.Nope is not in");
    expect_error("fall_into", "function a() fall_into(c) end function b() return end", "next function must be c");
    expect_error("return", "function a() return wait(1) end", "return must end its block");
    expect_error("none inside", "function a() wait(none + 1) return end", "none cannot be used");
    expect_error("break", "function a() break end", "break outside a loop");
    expect_error("files", "function a() load_file(files.x) return end", "files.x is not a known name");
    expect_error("group", "function a() pairs_table(1, 2, 3) return end", "takes 0 arguments, then a table of rows");
    expect_error("row", "function a() pairs_table({{1, 2}}) return end", "each row of pairs_table's table holds 3");
}

/*
 * --quick-moonfish (moonfish.c): the change to a made-up scene shaped as the feeding
 * scene's Lua is (the function and lines it looks for; everything else invented), which
 * must still compile; and no change to one without those lines.
 */
static void test_moonfish(void) {
    const char *scene =
        "local text = require \"text/test\"\n"
        "date(2002, 6, 14, 0)\n"
        "function doc00_main01()\n"
        "  ask(2, text.Ms001, unset)\n"
        "  if var.answer == 0 then\n"
        "    say(text.Ms002, 1)\n"
        "    byte.b110 = byte.b110 + 1\n"
        "    take_item(360)\n"
        "    if byte.b110 == 6 then\n"
        "      hama_change01()\n"
        "    else\n"
        "      hama_big01()\n"
        "    end\n"
        "    event_chk()\n"
        "  else\n"
        "    wait(1)\n"
        "  end\n"
        "  return\n"
        "end\n"
        "\n"
        "function hama_change01()\n"
        "  tbl.t80 = tbl.t80 + 0.46\n"
        "  return\n"
        "end\n"
        "\n"
        "function hama_big01()\n"
        "  tbl.t80 = tbl.t80 + 0.46\n"
        "  return\n"
        "end\n"
        "\n"
        "function hama_iget()\n"
        "  switch(byte.b110, 1, L1, default, L2)\n"
        "  ::L1::\n"
        "  wait(2)\n"
        "  ::L2::\n"
        "  return\n"
        "end\n"
        "\n"
        "function event_chk()\n"
        "  if flag(flags.f0245) == 0 and byte.b110 >= 2 then\n"
        "    set(flags.f0245)\n"
        "  end\n"
        "  return\n"
        "end\n";
    FsMessages texts = {0};
    add_text(&texts, "Ms001", "Feed?\\e");
    /* Spaces as the disc's lines write them, byte 0x7F. */
    add_text(&texts, "Ms002", "\\h(x)You\x7Fgave\x7Fthe\x7F'fish'\x7Fto the cat.\\c");
    FsStrings strings = {0};
    FsBuffer patched = {0}, bytes = {0};
    char error[400];
    int ok = skies_moonfish_patch(scene, strlen(scene), &texts, &patched, error, sizeof(error));
    CHECK(ok, "moonfish: no change made: %s", error);
    if (ok) {
        const char *feed = strstr(patched.data, "    take_item(360)\n    qmf_feed()\n    qmf_say()\n");
        CHECK(strstr(patched.data, "    say(text.Ms002, 1)\n    byte.b110") == NULL,
              "moonfish: the line telling of the fish is still before the feeding");
        CHECK(strstr(patched.data, "elseif byte.b250 == 5 then\n    say(text.qmf_gave6, 1)\n  else\n"
                                   "    say(text.Ms002, 1)\n") != NULL,
              "moonfish: qmf_say is not as expected:\n%s", patched.data);
        FsMessage *three = fs_messages_find(&texts, "qmf_gave3");
        const char *want = "\\h(x)You\x7Fgave\x7F" "3\x7F'fish'\x7Fto the cat.\\c";
        CHECK(three != NULL && three->length == strlen(want) && memcmp(three->text, want, three->length) == 0 &&
                  three->name != NULL && strcmp(three->name, "qmf_gave3") == 0,
              "moonfish: the line for 3 fish is not made from the scene's line");
        const char *gifts = strstr(patched.data, "\n    qmf_gifts()\n  else\n");
        CHECK(feed != NULL && gifts != NULL && feed < gifts, "moonfish: the two calls are not in place:\n%s",
              patched.data);
        CHECK(strstr(patched.data, "event_chk()\n  else") == NULL, "moonfish: event_chk still called directly");
        CHECK(strstr(patched.data, "function qmf_feed()") != NULL && strstr(patched.data, "function qmf_gifts()"),
              "moonfish: the functions were not added");
        CHECK(compile(patched.data, &texts, &strings, &bytes, error), "moonfish: the changed scene does not compile: %s",
              error);
        FsScript script;
        CHECK(bytes.length == 0 || fs_decode(&script, &table, (const uint8_t *)bytes.data, (uint32_t)bytes.length),
              "moonfish: the changed scene does not decode: %s", script.problem);
        if (bytes.length != 0) {
            fs_free(&script);
        }
        if (verbose) {
            printf("%s", patched.data);
        }
    }

    /* A line telling of the fish in other words: the rest is changed, the line stays. */
    FsMessages other_texts = {0};
    add_text(&other_texts, "Ms001", "Feed?\\e");
    add_text(&other_texts, "Ms002", "Fed.\\e");
    FsBuffer plain = {0};
    CHECK(skies_moonfish_patch(scene, strlen(scene), &other_texts, &plain, error, sizeof(error)) &&
              strstr(plain.data, "qmf_say") == NULL && strstr(plain.data, "qmf_feed()") != NULL &&
              strstr(plain.data, "    say(text.Ms002, 1)\n    byte.b110") != NULL &&
              fs_messages_find(&other_texts, "qmf_gave2") == NULL,
          "moonfish: other words for the line should leave it and change the rest");
    fs_buffer_free(&plain);
    fs_messages_free(&other_texts);

    /* Not the feeding as the disc has it: one line apart, a second feeding, no function. */
    const char *others[] = {
        "function doc00_main01()\n  byte.b110 = byte.b110 + 2\n  take_item(360)\n  event_chk()\nend\n",
        "function doc00_main01()\n  byte.b110 = byte.b110 + 1\n  take_item(360)\n"
        "  byte.b110 = byte.b110 + 1\n  take_item(360)\n  event_chk()\nend\n",
        "function doc00_main01()\n  event_chk()\n  byte.b110 = byte.b110 + 1\n  take_item(360)\nend\n",
        "function other()\n  byte.b110 = byte.b110 + 1\n  take_item(360)\n  event_chk()\nend\n",
    };
    for (size_t i = 0; i < sizeof(others) / sizeof(others[0]); i++) {
        FsBuffer out = {0};
        FsMessages none = {0};
        CHECK(!skies_moonfish_patch(others[i], strlen(others[i]), &none, &out, error, sizeof(error)),
              "moonfish: changed a scene it should have left (%zu)", i);
        fs_buffer_free(&out);
        fs_messages_free(&none);
    }
    fs_buffer_free(&patched);
    fs_buffer_free(&bytes);
    fs_strings_free(&strings);
    fs_messages_free(&texts);
}

/*
 * --cigar (cigar.c): a made-up scene with the functions and lines it looks for changes and
 * still has every line of its own, and one that lacks any of them is left alone.
 */
static void test_cigar(void) {
    const char *scene =
        "function me222af20()\n  notify_record_actors(10010)\n  fall_into(f20cut1)\nend\n\n"
        "function f20cut1()\n  camera_set_pose(1, 2)\n  wait(15)\n"
        "  later(110, function() wait(1) end)\n  return\nend\n\n"
        "function f20cut2()\n  go.camera_fov(60)\n  return\nend\n\n"
        "function f20cut3()\n  camera_set_pose(1, 2)\n  return\nend\n\n"
        "function f20cut3bMES()\n  wait(1)\n  return\nend\n\n"
        "function f20cut4()\n  create_objects_tag1e(0, 30005, 31500)\n  return\nend\n\n"
        "function f20cut5()\n  go.create_objects_tag1d(0, 30005, 31500)\n  return\nend\n\n"
        "function f20cut7()\n  go.create_objects_tag1d(0, 30000, 31002, 31600)\n  return\nend\n\n"
        "function f20cut8()\n  post_type6_tag1a(30005, 31500)\n  create_objects_tag1e(0, 31001, 31002)\n"
        "  return\nend\n\n"
        "function f20cut8CAM()\n  if var.v34 == 1 then\n    wait(1)\n    jump(f20cut8CAM)\n  end\n  return\nend\n\n"
        "function f20cut9()\n  create_objects_tag1e(0, 31001, 31002)\n  say(text.MF0200017, unset)\n"
        "  say(text.MF0200018, unset)\n  return\nend\n\n"
        "function f20cut10_0()\n  camera_set_pose(1, 2)\n  return\nend\n\n"
        "function f20cut10_1()\n  go.post_object_tag04(31001, -7)\n  return\nend\n\n"
        "function f20cutend()\n  camera_end()\n  create_event_object(35005)\n  return\nend\n";
    FsBuffer out = {0};
    char error[400] = "";
    int ok = skies_cigar_patch(scene, strlen(scene), &out, error, sizeof(error));
    fs_buffer_add(&out, "", 1);
    CHECK(ok, "cigar: no change made: %s", error);
    CHECK(strstr(out.data, "  create_objects_tag1d(0, 35005)\n  create_objects_tag1e(0, 31001, 31002)\n"
                           "  post_type6_tag19(30005, 1075, 35005, ") != NULL,
          "cigar: not shown and attached around the close-up's line:\n%s", out.data);
    CHECK(strstr(out.data, "say(text.MF0200017, unset)") == NULL && strstr(out.data, "say(text.MF0200017, 1)") != NULL,
          "cigar: the first line should wait by itself");
    CHECK(strstr(out.data, "  end\n  queue_type9_tag2({10100})\n  return\n") != NULL,
          "cigar: the smoke is not put out before f20cut8CAM's return");
    /* Every line of the scene but the one replaced is still there, in order. */
    const char *at = out.data;
    int kept = 1;
    for (const char *line = scene; *line != 0 && kept;) {
        const char *end = strchr(line, '\n') + 1;
        char text[200];
        snprintf(text, sizeof(text), "%.*s", (int)(end - line), line);
        if (strstr(text, "MF0200017") == NULL) {
            const char *there = strstr(at, text);
            kept = there != NULL;
            at = kept ? there + strlen(text) : at;
        }
        line = end;
    }
    CHECK(kept, "cigar: a line of the scene is gone");
    fs_buffer_free(&out);

    /* One line gone, or there twice: nothing is changed. */
    char other[4000];
    snprintf(other, sizeof(other), "%s", scene);
    memcpy(strstr(other, "camera_end()"), "camera_End()", strlen("camera_end()"));
    FsBuffer none = {0};
    CHECK(!skies_cigar_patch(other, strlen(other), &none, error, sizeof(error)) && strstr(error, "camera_end") != NULL,
          "cigar: changed a scene without one of its lines: %s", error);
    snprintf(other, sizeof(other), "%s\nfunction f20cut2()\n  go.camera_fov(60)\nend\n", scene);
    CHECK(!skies_cigar_patch(other, strlen(other), &none, error, sizeof(error)) && strstr(error, "2 times") != NULL,
          "cigar: changed a scene with one of its lines twice: %s", error);
    fs_buffer_free(&none);
}

/* --dreamcast-scenes (dreamcast_scenes.c), on made-up scenes with the lines it looks for. */
static void test_dreamcast_scenes(void) {
    const char *ramirez =
        "function l18cut10()\n  go.notify_record_actors(10012)\n  go.notify_record_actors(10013)\n  wait(1)\nend\n\n"
        "function l18cut11()\n  queue_type9_tag1({10012})\n  return\nend\n\n"
        "function l18cut13()\n  queue_type9_tag2({10012})\n  queue_type9_tag2({10013})\n"
        "  activate_members(10012)\n  activate_members(10013)\n  return\nend\n";
    FsBuffer out = {0};
    char error[400] = "";
    CHECK(skies_ramirez_patch(ramirez, strlen(ramirez), &out, error, sizeof(error)), "ramirez: %s", error);
    fs_buffer_add(&out, "", 1);
    CHECK(strstr(out.data, "  go.notify_record_actors(10010)\n  go.notify_record_actors(10011)\n"
                           "  go.notify_record_actors(10012)\n  go.notify_record_actors(10013)\n"
                           "  queue_type9_tag1({10010})\n  wait(1)\n") != NULL,
          "ramirez: the blood does not start in the tenth cut:\n%s", out.data);
    CHECK(strstr(out.data, "  queue_type9_tag2({10011})\n  queue_type9_tag2({10012})\n  queue_type9_tag2({10013})\n"
                           "  activate_members(10011)\n  activate_members(10012)\n") != NULL,
          "ramirez: the blood is not put away at the end:\n%s", out.data);

    const char *merchant =
        "function M04010()\n  post_type6_tag12(3013, 10, none, 1.6700001)\n  post_type6_tag12(var.v10, 1, none, 1)\n"
        "  camera_effect2(3013, 10, 0)\n  say(text.M07130000, unset)\n  camera_effect_end(0)\n  return\nend\n";
    const char *english = "\\h(\x81\x73Nasr\x7FMerchant\x81\x74)Ah,\x7Fwelcome,\x7Fwelcome!\\nWares?\\e";
    const char *changed = "\\h(\x81\x73Nasr\x7FMerchant\x81\x74)Salaam!\x7FWelcome,\x7Fwelcome!\\nWares?\\e";
    const char *another = "\\h(\x81\x73Marchand\x81\x74)Bienvenue!\\e";
    FsMessages messages = {0};
    fs_messages_add(&messages, "M07130000", "M07130000", (const uint8_t *)english, strlen(english), fs_default_frame, 2);
    CHECK(skies_merchant_patch(merchant, strlen(merchant), &messages, &out, error, sizeof(error)), "merchant: %s",
          error);
    fs_buffer_add(&out, "", 1);
    CHECK(strncmp(out.data, "function M04010()\n  post_type6_tag12(var.v10, 1, none, 1)\n  camera_effect2(3013, 10, 0)\n"
                            "  post_type6_tag20(3013, 50, ", 100) == 0,
          "merchant: he should greet first:\n%s", out.data);
    CHECK(messages.items[0].length == strlen(changed) && memcmp(messages.items[0].text, changed, strlen(changed)) == 0,
          "merchant: the word is not Salaam");
    fs_messages_free(&messages);

    messages = (FsMessages){0};
    fs_messages_add(&messages, "M07130000", "M07130000", (const uint8_t *)another, strlen(another), fs_default_frame, 2);
    CHECK(skies_merchant_patch(merchant, strlen(merchant), &messages, &out, error, sizeof(error)) &&
              messages.items[0].length == strlen(another) &&
              memcmp(messages.items[0].text, another, strlen(another)) == 0,
          "merchant: another language's text should stay");
    fs_messages_free(&messages);
    fs_buffer_free(&out);
}

static void test_speakers(void) {
    char name[64];
    const char *with = "\\h(\x81\x73Old\x7FMan\x81\x74)Hi.";
    size_t rest = fs_speaker_split((const uint8_t *)with, strlen(with), name, sizeof(name));
    CHECK(rest != 0 && strcmp(name, "Old Man") == 0 && strcmp(with + rest, "Hi.") == 0, "speaker split: %s", name);
    FsBuffer joined = {0};
    fs_speaker_join(name, (const uint8_t *)with + rest, strlen(with + rest), &joined);
    CHECK(joined.length == strlen(with) && memcmp(joined.data, with, joined.length) == 0, "speaker join");
    fs_buffer_free(&joined);
    const char *spaced = "\\h(\x81\x73Old Man\x81\x74)Hi.";
    CHECK(fs_speaker_split((const uint8_t *)spaced, strlen(spaced), name, sizeof(name)) == 0,
          "a real space would not come back");
}

int main(int argc, char **argv) {
    verbose = argc > 1 && strcmp(argv[1], "-v") == 0;
    make_table();
    state = skies_script_open(NULL);
    test_speakers();
    test_port_opcode();
    test_control_flow();
    test_odd_shapes();
    test_errors();
    test_moonfish();
    test_cigar();
    test_dreamcast_scenes();
    skies_script_close(state);
    if (failures != 0) {
        printf("%d field script test%s failed\n", failures, failures == 1 ? "" : "s");
        return 1;
    }
    printf("field script tests passed\n");
    return 0;
}
