/*
 * Battle files in host byte order (src/formats/battle_files.c), for the battle's
 * resource loaders (docs/decisions/0010-battle-objects-and-data.md; plan section 5.3,
 * "Byte order of disc data": one swap point per disc format, at the load boundary, in
 * place).
 *
 * The formats (battle_files.c documents every field with the units it was taken from):
 *   - resource tables: common.std, damage.std (ARAM banks 6 and 5) and the characters'
 *     "%s0.STD" files: a 0x10-byte header, 0x10-byte entries up to an entry with a
 *     negative id, and each entry's typed command payload;
 *   - character record tables, the characters' "%s.STD" files: a 0x10-byte header and
 *     0x18-byte records;
 *   - archives: bchara/ and beff/ .mlk, battle/sNNN.sml and .sst: an 8-byte header and
 *     0x10-byte entries; .mlk and .sml payloads are model files, which model_data.c
 *     converts when model_load_relocate_mld relocates them;
 *   - stage command buffers, the payloads of a .sst archive.
 *
 * The overrides that load these files convert each block once, right after it arrives:
 * battle_resource_unpack_table (ARAM banks 5/6), battle_resource_load_table_file (a table read from disc), battle_resource_unpack_file (a
 * table battle_loader_read_registry_files_task loaded), battle_loader_fetch_character_files_task (any .STD it loads), battle_archive_load_all_models (an archive),
 * battle_stage_load_models_and_buffers (the stage archives and their command buffers), and the overrides of
 * battle_character_loader_task and of the read-ahead loaders battle_character_read_files_ahead / battle_command_call_chara_task.
 *
 * Every converter recognises the big-endian form of its format before it touches the
 * block, so a block already in host order (or of another format) is left as it is; it
 * returns 1 when it converted the block and 0 otherwise (with a warning when the block
 * looks converted already). `length` is the block's length in bytes, or 0 when the caller
 * does not know it (the format's own counts then bound the walk); nothing at or past a
 * non-zero `length` is read or written. A table that runs past `length` is converted up
 * to it and logged. Game thread only.
 *
 * Only plain C types here: the header is included both by overrides (with the decomp
 * prelude and their own typedefs) and by the runtime.
 */

#ifndef SKIES_OVERRIDE_BATTLE_FILES_H
#define SKIES_OVERRIDE_BATTLE_FILES_H

/* A resource table's entries and payloads, from its first entry (the file's +0x10). */
int skies_battle_entries_to_host(void *entries, unsigned int length);

/* The fields of a battle command's payload by its kind and id, as src/host/disc_layout.h writes
 * them, or NULL for one the disc has none of. */
const char *skies_battle_command_fields(int kind, int id);

/* A whole .STD file: a resource table (header and entries) or a character record
 * table. Returns 0 for anything else (a model file, for one) without a warning. */
int skies_battle_std_to_host(void *file, unsigned int length);

/* A character record table read in two parts (battle_character_load_records reads the 0x10-byte header,
 * then the records): the header, recognised by its big-endian key {0, 1}, and `count`
 * 0x18-byte records. */
int skies_battle_std_header_to_host(void *header);
void skies_battle_records_to_host(void *records, unsigned int count);

/* An archive's header and entries; the payloads are left as they are. */
int skies_battle_archive_to_host(void *archive, unsigned int length);

/* A stage command buffer (one .sst archive payload): its count, records and typed
 * payloads; the bytes after the payloads stay as they are. */
int skies_battle_stage_commands_to_host(void *buffer, unsigned int length);

#endif
