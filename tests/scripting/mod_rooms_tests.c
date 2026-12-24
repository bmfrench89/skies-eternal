/*
 * The bundled mods' own rooms (assets/mods/<mod>/events/<room>.lua), compiled as the game
 * compiles them when it starts (field_hook.c, check_room): with the commands of
 * config/field_script_api.json, the mod's names/files.lua and the room's text/<room>.lua.
 * There, one room that does not compile turns its whole mod off. Only the opcodes' numbers
 * are made up: the game reads them from the player's main.dol. tools/checks.sh builds and
 * runs it under the units-only preset:
 *
 *     cmake --build --preset units-only --target mod_rooms_tests
 *     build/units-only/mod_rooms_tests
 */

#include "field_api_generated.h"
#include "field_files.h"
#include "field_script.h"
#include "scripting.h"

#include "lua.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const FsOp commands[] = {
#define ROW(handler, lua, layout, types, special) {lua, layout, types, special},
    SKIES_FIELD_API(ROW)
#undef ROW
};

static lua_State *state;
static FsTable table;
static int rooms, failures;

static char *read_file(const char *path, size_t *length) {
    FILE *file = fopen(path, "rb");
    char *text = calloc(1, 1 << 20);
    if (file == NULL || text == NULL) {
        free(text);
        return NULL;
    }
    *length = fread(text, 1, (1 << 20) - 1, file);
    fclose(file);
    return text;
}

static int compile(const char *mod, const char *room, char *error, size_t size) {
    char path[1200], chunk[96];
    size_t source_length = 0, text_length = 0, names_length = 0;
    FsStrings strings = {0};
    FsMessages messages = {0};
    FsBuffer bytes = {0};
    char *source, *text, *names;
    int ok = 1;

    snprintf(path, sizeof(path), "%s/%s/events/%s.lua", SKIES_BUNDLED_MODS, mod, room);
    source = read_file(path, &source_length);
    snprintf(path, sizeof(path), "%s/%s/text/%s.lua", SKIES_BUNDLED_MODS, mod, room);
    text = read_file(path, &text_length);
    snprintf(path, sizeof(path), "%s/%s/names/files.lua", SKIES_BUNDLED_MODS, mod);
    names = read_file(path, &names_length);
    snprintf(error, size, "its events file cannot be read");
    if (names != NULL) {
        ok = skies_field_strings_load(state, names, names_length, "names/files.lua", &strings, error, size);
    }
    if (ok && text != NULL) {
        snprintf(chunk, sizeof(chunk), "text/%s.lua", room);
        ok = skies_field_texts_load(state, text, text_length, chunk, &messages, error, size);
    }
    ok = ok && source != NULL && fs_compile(&table, &strings, &messages, source, source_length, room, &bytes, error, size);
    if (ok) {
        FsScript script; /* every command and jump of it reads back */
        ok = fs_decode(&script, &table, (const uint8_t *)bytes.data, (uint32_t)bytes.length);
        if (!ok) {
            snprintf(error, size, "it compiles, but does not read back: %s", script.problem);
        }
        fs_free(&script);
    }
    lua_settop(state, 0);
    fs_buffer_free(&bytes);
    fs_messages_free(&messages);
    fs_strings_free(&strings);
    free(source);
    free(text);
    free(names);
    return ok;
}

/* Called with every .lua file of the mods. */
static void visit(void *context, const char *path, const char *relative) {
    char mod[64], room[64], error[700];
    int end = 0;
    (void)context, (void)path;
    if (sscanf(relative, "%63[^/]/events/%63[^/.].lua%n", mod, room, &end) == 2 && end != 0 && relative[end] == 0) {
        rooms++;
        if (!compile(mod, room, error, sizeof(error))) {
            failures++;
            printf("FAIL %s: %s\n", relative, error);
        }
    }
}

int main(void) {
    const size_t count = sizeof(commands) / sizeof(commands[0]);
    if (count > FS_OPCODES) {
        printf("FAIL: %d commands for %d opcodes\n", (int)count, FS_OPCODES);
        return 1;
    }
    memcpy(table.op, commands, sizeof(commands));
    state = skies_script_open(NULL);
    if (state == NULL) {
        return 1;
    }
    skies_script_list_files(SKIES_BUNDLED_MODS, ".lua", visit, NULL);
    skies_script_close(state);
    if (rooms < 31) { /* the pagoda's 26, the Sky Sanctum's 4, Smugglers' Hollow's 1 */
        printf("FAIL: only %d rooms found under %s\n", rooms, SKIES_BUNDLED_MODS);
        return 1;
    }
    if (failures == 0) {
        printf("the bundled mods' %d rooms compile\n", rooms);
    }
    return failures != 0;
}
