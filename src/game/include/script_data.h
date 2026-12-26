/*
 * Field scripts (.sct) in host byte order (src/formats/script_data.c), for the
 * script loader (override field_script_load).
 *
 * The loader reads the file whole into a staging block, copies its entry table and
 * its script body into blocks of their own, and the interpreter (script_command_parse, the
 * scheduler field_script_runtime_tick and the opcode handlers of script_opcode_table) reads the body's
 * words natively. On a little-endian host the file must be in host order first.
 * Plan section 5.3 ("Byte order of disc data"): one swap point per disc format, at
 * the load boundary, in place, here before the loader copies anything. The body's
 * strings stay as they are.
 *
 * Only plain C types here: the header is included both by overrides (with the decomp
 * prelude and their own typedefs) and by the runtime (with aurora's).
 */

#ifndef SKIES_OVERRIDE_SCRIPT_DATA_H
#define SKIES_OVERRIDE_SCRIPT_DATA_H

/*
 * Puts the script file `file` into host byte order, in place: the entry count, each
 * entry's offset, and every 32-bit word of the body's code and message frames, found
 * by decoding the instructions from every entry as the interpreter steps over them;
 * the strings stay as they are. `length` is the file's length (the bytes the loader
 * wrote, not the rounded block size); nothing at or past `length` is read or written.
 * Returns 1 when the file was converted; 0, with a warning, when `file` is a block
 * this process converted and has not been told is released since (a second swap
 * would undo the first), which the caller must then use as it is. A header or entry
 * table that does not fit in `length` stops the game with a message; a flow the
 * interpreter could not step through (an unknown opcode, a jump outside the body) is
 * logged and not followed. Game thread only.
 */
int skies_script_file_to_host(void *file, unsigned int length);

/*
 * The opcodes: the disc's descriptor table script_opcode_table has 0x10A (read from the
 * player's main.dol), and the port adds its own after them for the mods
 * (docs/modding/field-scripts.md, "The port's commands"): 0x10A is party_learn, 0x10B
 * object_shown and 0x10C player_push (script_cmd_party_learn and the others, script_flow.c).
 */
#define SKIES_RETAIL_SCRIPT_OPCODES 0x10Au
#define SKIES_SCRIPT_OPCODES 0x10Du

/*
 * The descriptor of `opcode` in script_opcode_table's host layout ({s32 flags, u16 kind, u16
 * pad, handler}): the disc table's entry below SKIES_RETAIL_SCRIPT_OPCODES, the port's own from
 * there to SKIES_SCRIPT_OPCODES, NULL past them.
 */
const void *skies_script_descriptor(unsigned int opcode);

/*
 * Records that the loader is done with the staging block `file`, so that a later
 * file read into the same block is converted again.
 */
void skies_script_file_released(void *file);

/*
 * With --scripts, the script file `path` (field/me017a.sct) compiled from its Lua
 * (src/features/scripting/field_hook.c, decision 0024): the disc's format, big-endian,
 * for the loader to use in place of the disc's bytes, with its length in `length`. NULL
 * when there is no --scripts, the script has no Lua, or its Lua does not compile (logged):
 * the disc's file then loads. The bytes are the hook's until its next call. Game thread only.
 */
void *skies_field_script_compiled(const char *path, unsigned int *length);

/*
 * --quick-moonfish, --cigar and the mods' additions (src/features/scripting/field_hook.c,
 * docs/quick-move.md, docs/restorations.md, docs/modding/field-scripts.md): the script
 * file `path` about to load (`data`, `length` bytes, the disc's big-endian format) with a
 * built-in change made or the mods' additions added, its new length in `length`; NULL when
 * there is no change for it.
 * The bytes are the hook's until its next call. Game thread only.
 */
void *skies_field_script_patched(const char *path, const void *data, unsigned int *length);
/* With Japanese (decision 0048, field_hook.c): the script about to load with the Japanese
 * disc's text in place of its messages, or NULL to load it as it is. */
void *skies_field_script_language(const char *path, const void *data, unsigned int *length);
/* --cutscene-bars (src/features/graphics/widescreen.c): the script the field loads. */
void skies_widescreen_script(const char *path);

/*
 * --quick-doors: what the numbered entry "M%05d" of `number` in the last converted file
 * can do, on any of its branches (src/formats/script_data.c, "Door entries"): swing a
 * door's object, change the stage, show a message; 0 for none of them or no such entry.
 */
#define SKIES_SCRIPT_ENTRY_DOOR 1
#define SKIES_SCRIPT_ENTRY_EXIT 2
#define SKIES_SCRIPT_ENTRY_MESSAGE 4
int skies_script_entry_kind(unsigned int number);

#endif
