/*
 * sprite_store: what the sprite group drawers draw from. The sprite ring is 2000
 * sprite records that the emitters fill in turn (sprite_ring_next_record hands out the next);
 * the sprite models are the model files whose texture lists the menu, the party
 * window and the battle menu draw with; and a sprite file's index (SpriteResource,
 * sprite.h) finds a group in a loaded sprite file.
 *
 * The functions are in retail address order (0x801D665C to 0x801D6B58) and still
 * carry their address names. A comment that begins "Override for" says what the port
 * changed from the decomp's source.
 */

#include "guest.h"
#include "sprite.h" /* also s16, u8, s32, u32, f32 */
#include "sprite_files.h"
#include "battle_resource.h"

/* The path a sprite model is loaded by. */
typedef struct SpriteModelPath {
    char path_00[0x14];
} SpriteModelPath;

extern SpriteModelPath menu_sprite_model_path;
extern s32 sprite_group_draw_unblended;
extern void *battle_menu_sprites;
extern void *party_window_sprites;

extern u8 *file_load_whole(const char *path);
extern SpriteModel *model_load_from_aram_cache(int index);
extern SpriteModel *model_load_with_textures(SpriteModelPath *init);
extern void arena_free_list2(void *object);
extern void arena_free_list0_clone(void *allocation);
extern void *arena_allocate_list2(u32 size);
extern void *arena_allocate_tracked(u32 size);
extern void texture_cache_release_list(void *resource, int mode);
extern void texture_cache_register_list(void *resource);
extern void *aram_cache_read_back(s32 index);

void* sprite_ring_next_record(void);
void menu_sprite_model_release(void);
void menu_sprite_model_load(void);
void battle_sprites_release(void);
void battle_sprites_load(void);
void sprite_ring_allocate(void);
void sprite_ring_free(void);
void *sprite_file_find_group(SpriteResource *table, u32 index);
void sprite_file_release(SpriteResource *state);
void sprite_file_release_table(SpriteResource *state);
void sprite_file_index(SpriteResource *resource, u8 *file);
void sprite_file_index_from_aram(SpriteResource *resource, s32 index);
void sprite_file_load_by_path(SpriteResource *resource, const char *path);

/* --- 0x801D665C: the next record of the sprite ring --- */

/*
 * Returns the next 0x20-byte record of the 2000-entry ring at
 * sprite_ring (index pre-incremented, wraps after 0x7CF).
 */
void* sprite_ring_next_record(void) {
    sprite_ring_index++;
    if ((u32)sprite_ring_index > 0x7CF) {
        sprite_ring_index = 0;
    }
    return sprite_ring + (u32)sprite_ring_index * 0x20;
}

/* --- 0x801D668C: release the menu sprite model --- */

/*
 * Override for src/matching/fn_801D668C.c (release the menu sprite model): the model file
 * in menu_sprite_model (menu_sprite_model_load or discovery_archive_load) keeps its retail layout with guest
 * addresses (model_data.h), so its records word (+0x04) and the first record's texture
 * list (+0x20) are read through HOST(), as src/game/battle/fn_8000AA58.c reads them; the
 * decomp's 8-byte pointers read the records word at host +0x08 and the list as 8 bytes.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008.
 *
 * When loaded, shuts the model's textures down (texture_cache_release_list), frees it and clears
 * menu_sprite_model.
 */

void menu_sprite_model_release(void) {
    if (menu_sprite_model != 0) {
        texture_cache_release_list(HOST(((SpriteModelRecord *)HOST(menu_sprite_model->records_04))->textures_20), 1);
        arena_free_list0_clone(menu_sprite_model);
        menu_sprite_model = 0;
    }
}

/* --- 0x801D66D4: load the menu sprite model --- */

/*
 * Override for src/matching/fn_801D66D4.c (load the menu sprite model): the model file in
 * menu_sprite_model (menu_sprite_model_load or discovery_archive_load) keeps its retail layout with guest addresses
 * (model_data.h), so its records word (+0x04) and the first record's texture list (+0x20)
 * are read through HOST(), as src/game/battle/fn_8000AA58.c reads them; the decomp's 8-byte
 * pointers read the records word at host +0x08 and the list as 8 bytes.
 * menu_sprite_model_path is declared as the path it is ("/field/Sprite00.mld", 0x14 bytes copied
 * as one record): the decomp's five u32 words made the retail data loader swap it as
 * words, so the path read "eif/S/dl..." and the load failed, leaving menu_sprite_model null.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008.
 *
 * Loads the model file menu_sprite_model_path names (model_load_with_textures) into menu_sprite_model and
 * registers its textures (texture_cache_register_list).
 */

/* The model's path, copied whole as retail copies it (five words). */

/*
 * menu_sprite_model_load: loads the menu sprite model "/field/Sprite00.mld".
 *
 * Game: loads the sprites the field menu draws with, as the menu opens from the field
 *   (field_menu_opener_task) or the world map's Map screen sets up (worldmap_screen_task).
 * In: none. Reads the path menu_sprite_model_path (0x14 bytes, copied whole).
 * Out: nothing.
 * Side effects: loads the model file (model_load_with_textures) into menu_sprite_model and registers the first
 *   record's texture list (texture_cache_register_list).
 * Confirmed: in a port run the field menu crashed on a null model: the path was declared as
 *   five words, so the data loader swapped it ("eif/S/dl...") and the load failed (by PR #44,
 *   where the history starts; the development notes "The converse: a string the decomp
 *   declares as words is swapped as words"). From the European disc alone the path read
 *   empty and the menu crashed the same way, in every language (2026-12-15, a run of the
 *   field menu from GEAP8P); the US path fills it now.
 */
void menu_sprite_model_load(void) {
    /* skies: language. The US path, for the European disc alone (decision 0047): the European
     * executable keeps "/field/Sprite00" and adds the language's letter and ".mld" as it
     * loads (its menu_sprite_model_load, 0x801D7DC0), so the region map has nothing to put
     * at this label and it reads empty, and the field menu crashed on the missing model.
     * A European language's own sheet is served under this name (language.c). */
    static const SpriteModelPath us_path = {"/field/Sprite00.mld"};
    SpriteModelPath init;
    SpriteModelPath *init_ptr = &init;

    *init_ptr = menu_sprite_model_path;
    if (init.path_00[0] == 0) {
        *init_ptr = us_path;
    }
    menu_sprite_model = model_load_with_textures(init_ptr);
    texture_cache_register_list(HOST(((SpriteModelRecord *)HOST(menu_sprite_model->records_04))->textures_20));
}

/* --- 0x801D6738: release the battle's sprite models and sprite files --- */

/*
 * Override for src/matching/fn_801D6738.c (release the battle's sprite models and
 * sprite files): the model files keep their retail layout with guest addresses
 * (model_data.h), so their records word (+0x04) and the first record's texture list
 * (+0x20) are read through HOST(), as in battle_portrait_release_model.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008; Decision 0010.
 *
 * Undoes battle_sprites_load: for each of battle_menu_sprite_model and party_window_sprite_model that is loaded,
 * releases its first record's textures (texture_cache_release_list), frees the file and clears the
 * global; for each of the sprite resources battle_menu_sprites and party_window_sprites, frees its
 * table and file (sprite_file_release) and clears the global (the 0x14-byte resource itself is
 * not freed, as on retail).
 */

void battle_sprites_release(void) {
    if (battle_menu_sprite_model != 0) {
        texture_cache_release_list(HOST(((SpriteModelRecord *)HOST(battle_menu_sprite_model->records_04))->textures_20), 1);
        arena_free_list0_clone(battle_menu_sprite_model);
        battle_menu_sprite_model = 0;
    }
    if (battle_menu_sprites != 0) {
        sprite_file_release(battle_menu_sprites);
        battle_menu_sprites = 0;
    }
    if (party_window_sprites != 0) {
        sprite_file_release(party_window_sprites);
        party_window_sprites = 0;
    }
    if (party_window_sprite_model != 0) {
        texture_cache_release_list(HOST(((SpriteModelRecord *)HOST(party_window_sprite_model->records_04))->textures_20), 1);
        arena_free_list0_clone(party_window_sprite_model);
        party_window_sprite_model = 0;
    }
}

/* --- 0x801D67DC: load the battle's sprite models and sprite files --- */

/*
 * Override for src/matching/fn_801D67DC.c (load the battle's sprite models and sprite
 * files): the model files keep their retail layout with guest addresses
 * (model_data.h), so their records word (+0x04) and the first record's texture list
 * (+0x20) are read through HOST(), as in battle_portrait_load_model; the two sprite resources keep
 * their retail 0x14 bytes (sprite.h, SpriteResource).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008; Decision 0010.
 *
 * Loads model file 0 (/battle/command.mld) from the ARAM cache (model_load_from_aram_cache) into
 * battle_menu_sprite_model and registers its first record's textures (texture_cache_register_list); indexes ARAM
 * entries 1 (/battle/hrsbincw.bin, the menu sprites) into a new resource battle_menu_sprites
 * and 2 (/battle/hrsbinpcwin.bin, the party window sprites) into party_window_sprites
 * (sprite_file_index_from_aram); then loads model file 3 (/battle/pcwindow.mld) into party_window_sprite_model and
 * registers its textures. The sprite draws sprite_group_emit_battle_menu and sprite_group_emit_party_window pass those two
 * texture lists.
 */

void battle_sprites_load(void) {
    battle_menu_sprite_model = model_load_from_aram_cache(0);
    texture_cache_register_list(HOST(((SpriteModelRecord *)HOST(battle_menu_sprite_model->records_04))->textures_20));

    battle_menu_sprites = arena_allocate_tracked(sizeof(SpriteResource));
    sprite_file_index_from_aram(battle_menu_sprites, 1);

    party_window_sprites = arena_allocate_tracked(sizeof(SpriteResource));
    sprite_file_index_from_aram(party_window_sprites, 2);

    party_window_sprite_model = model_load_from_aram_cache(3);
    texture_cache_register_list(HOST(((SpriteModelRecord *)HOST(party_window_sprite_model->records_04))->textures_20));
}

/* --- 0x801D6850: allocate the sprite ring --- */

/*
 * Override for src/matching/fn_801D6850.c (allocate the sprite ring): the block is
 * 8 bytes longer. The ring holds 2000 sprite records 0x20 bytes apart; on the host a
 * record is 0x28 bytes (sprite.h: its texture and frame-table pointers are 8 bytes),
 * so writing one runs into the next slot, which is harmless because each record is
 * drawn as soon as it is written, but the last slot would run past the block.
 * Port rule: preserve retail ABI and data assumptions.
 *
 * Allocates the ring once from the tracked arena and resets its cursor.
 */

void sprite_ring_allocate(void)
{
    if (sprite_ring == 0) {
        sprite_ring = arena_allocate_list2(0xFA00 + 8);
    }
    sprite_ring_index = -1;
}

/* --- 0x801D6890: free the sprite ring --- */

/* Frees the ring buffer sprite_ring and clears the pointer. */
void sprite_ring_free(void) {
    if (sprite_ring != 0) {
        arena_free_list2(sprite_ring);
        sprite_ring = 0;
    }
}

/* --- 0x801D68C4: look a sprite group up in a sprite file --- */

/*
 * Override for src/matching/fn_801D68C4.c (look a sprite group up in a sprite
 * resource): the resource keeps its retail layout with guest addresses (sprite.h,
 * SpriteResource), so its data and offset-table words are read through HOST().
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008.
 *
 * Returns data + offsets[index], the group's address; `index` is not range-checked.
 */

void *sprite_file_find_group(SpriteResource *table, u32 index)
{
    return (u8 *)HOST(table->data_00) + ((u32 *)HOST(table->offsets_08))[index];
}

/* --- 0x801D68DC: release a sprite file's table and the file --- */

/*
 * Override for src/matching/fn_801D68DC.c (release a sprite resource's table and
 * file): the resource keeps its retail layout with guest addresses (sprite.h,
 * SpriteResource), so its table (+0x0C) and file (+0x10) words are freed through HOST().
 * The decomp's view put them at host +0x10 and +0x18.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008.
 *
 * For a non-null resource: clears the offset-table word (+0x08), frees and clears the
 * per-group table when present, and frees and clears the file (arena_free_list0_clone). The
 * resource itself stays with the caller (battle_sprites_release drops its pointer).
 */

void sprite_file_release(SpriteResource *state)
{
    if (state != 0) {
        if (state->offsets_08 != 0) {
            state->offsets_08 = 0;
        }
        if (state->table_0C != 0) {
            arena_free_list0_clone(HOST(state->table_0C));
            state->table_0C = 0;
        }
        arena_free_list0_clone(HOST(state->file_10));
        state->file_10 = 0;
    }
}

/* --- 0x801D6944: release a sprite file's table --- */

/*
 * Override for src/matching/fn_801D6944.c (release a sprite resource's table): the
 * resource keeps its retail layout with guest addresses (sprite.h, SpriteResource), so
 * its table word (+0x0C) is freed through HOST().
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008.
 *
 * Clears the offset-table word (+0x08) and frees and clears the per-group table; the
 * file (an archive member) and the resource itself stay with the caller.
 */

void sprite_file_release_table(SpriteResource *state)
{
    if (state->offsets_08 != 0) {
        state->offsets_08 = 0;
    }
    if (state->table_0C != 0) {
        arena_free_list0_clone(HOST(state->table_0C));
        state->table_0C = 0;
    }
}

/* --- 0x801D6998: index a sprite file it is given --- */

/*
 * Override for src/matching/fn_801D6998.c (index a sprite file it is given): the file
 * is put into host byte order first (sprite_files.h; plan section 5.3), and the
 * resource and the relocated group words keep their retail 32-bit slots, holding guest
 * addresses (sprite.h, SpriteResource and SpriteGroup).
 * Port rule: preserve retail ABI and data assumptions;
 * "Recovered 2026-09-27 (batch 11)" (sprite_file_index / sprite_file_index_from_aram: the relocation adds a
 * 32-bit file address); Decision 0008.
 *
 * Fills the 0x14-byte resource for a packed {count, offsets[], data} file: the file,
 * its count, its data (past the count and offset words) and its offset table (file+4);
 * allocates a zeroed count-word table (arena_allocate_tracked), then for each group at
 * data + offsets[j] writes the data's address into word 0 and adds the file's address
 * to word 1 (the entry list's offset). Retail adds the 32-bit address in place; the
 * host stores GUEST(file + offset). Neither the allocation nor the file is null-checked,
 * and a second call on the same file relocates it twice, as on retail.
 *
 * The callers (mural_screen_load_archive, field_menu_load_archive, discovery_archive_load, route_archive_load, ship_gauge_group_load_resources,
 * worldmap_screen_task, wanted_list_load_archive, menu_resource_root_load) pass a member of a .mll archive, whose length
 * they do not pass, so the file's own counts bound the conversion.
 */

static inline void index_given_file(SpriteResource *resource, u8 *file)
{
    SpriteGroup *entry;
    s32 i;
    s32 j;

    skies_sprite_file_to_host(file, 0);
    resource->file_10 = GUEST(file);
    resource->count_04 = *(s32 *)HOST(resource->file_10);
    resource->data_00 = GUEST((u8 *)HOST(resource->file_10) + (resource->count_04 + 1) * 4);
    resource->offsets_08 = GUEST((u8 *)HOST(resource->file_10) + 4);
    resource->table_0C = GUEST(arena_allocate_tracked(resource->count_04 * 4));
    for (i = 0; i < resource->count_04; i++) {
        ((u32 *)HOST(resource->table_0C))[i] = 0;
    }
    for (j = 0; j < resource->count_04; j++) {
        entry = (SpriteGroup *)((u8 *)HOST(resource->data_00) + ((u32 *)HOST(resource->offsets_08))[j]);
        entry->textures_00 = resource->data_00;
        /* file-relative offset -> guest address */
        entry->entries_04 = GUEST((u8 *)HOST(resource->file_10) + entry->entries_04);
    }
}

void sprite_file_index(SpriteResource *resource, u8 *file)
{
    index_given_file(resource, file);
}

/* --- 0x801D6A74: index a sprite file from the ARAM cache --- */

/*
 * Override for src/matching/fn_801D6A74.c (index a sprite file from the ARAM cache):
 * the fresh copy aram_cache_read_back returns is put into host byte order first
 * (sprite_files.h; plan section 5.3), and the resource and the relocated group words
 * keep their retail 32-bit slots, holding guest addresses (sprite.h, SpriteResource
 * and SpriteGroup).
 * Port rule: preserve retail ABI and data assumptions;
 * "Recovered 2026-09-27 (batch 11)" (sprite_file_index / sprite_file_index_from_aram: the relocation adds a
 * 32-bit file address); Decision 0008.
 *
 * Same as sprite_file_index, but fetches the file from ARAM cache entry `index` first
 * (aram_cache_read_back; its result is not null-checked): battle_sprites_load asks for entries 1
 * (/battle/hrsbincw.bin) and 2 (/battle/hrsbinpcwin.bin). aram_cache_read_back allocates and
 * fills a new block on every call (src/engine/resource/fn_8022ACA8.c), so the conversion never
 * sees a file twice; its length is the block's.
 */

static inline void index_cached_file(SpriteResource *resource, s32 index)
{
    SpriteGroup *entry;
    u8 *file;
    s32 i;
    s32 j;

    file = aram_cache_read_back(index);
    skies_sprite_file_to_host(file, file != 0 ? battle_block_length(file) : 0);
    resource->file_10 = GUEST(file);
    resource->count_04 = *(s32 *)HOST(resource->file_10);
    resource->data_00 = GUEST((u8 *)HOST(resource->file_10) + (resource->count_04 + 1) * 4);
    resource->offsets_08 = GUEST((u8 *)HOST(resource->file_10) + 4);
    resource->table_0C = GUEST(arena_allocate_tracked(resource->count_04 * 4));
    for (i = 0; i < resource->count_04; i++) {
        ((u32 *)HOST(resource->table_0C))[i] = 0;
    }
    for (j = 0; j < resource->count_04; j++) {
        entry = (SpriteGroup *)((u8 *)HOST(resource->data_00) + ((u32 *)HOST(resource->offsets_08))[j]);
        entry->textures_00 = resource->data_00;
        /* file-relative offset -> guest address */
        entry->entries_04 = GUEST((u8 *)HOST(resource->file_10) + entry->entries_04);
    }
}

void sprite_file_index_from_aram(SpriteResource *resource, s32 index)
{
    index_cached_file(resource, index);
}

/* --- 0x801D6B58: load and index a sprite file by path --- */

/*
 * Override for src/matching/fn_801D6B58.c (load and index a sprite file by path): the
 * file is put into host byte order first (sprite_files.h; plan section 5.3), and the
 * resource and the relocated group words keep their retail 32-bit slots, holding guest
 * addresses (sprite.h, SpriteResource and SpriteGroup).
 * Port rule: preserve retail ABI and data assumptions;
 * "Recovered 2026-09-27 (batch 11)" (sprite_file_index / sprite_file_index_from_aram: the relocation adds a
 * 32-bit file address); Decision 0008.
 *
 * Same as sprite_file_index, but reads the file first (file_load_whole; not null-checked):
 * battle_results_run_frame indexes /field/HRS_BEND.BIN into the resource it keeps at +0x15F8 of its
 * block. The read is a new block each time; its length is the block's.
 */

static inline void index_loaded_file(SpriteResource *resource, const char *path)
{
    SpriteGroup *entry;
    u8 *file;
    s32 i;
    s32 j;

    file = file_load_whole(path);
    skies_sprite_file_to_host(file, file != 0 ? battle_block_length(file) : 0);
    resource->file_10 = GUEST(file);
    resource->count_04 = *(s32 *)HOST(resource->file_10);
    resource->data_00 = GUEST((u8 *)HOST(resource->file_10) + (resource->count_04 + 1) * 4);
    resource->offsets_08 = GUEST((u8 *)HOST(resource->file_10) + 4);
    resource->table_0C = GUEST(arena_allocate_tracked(resource->count_04 * 4));
    for (i = 0; i < resource->count_04; i++) {
        ((u32 *)HOST(resource->table_0C))[i] = 0;
    }
    for (j = 0; j < resource->count_04; j++) {
        entry = (SpriteGroup *)((u8 *)HOST(resource->data_00) + ((u32 *)HOST(resource->offsets_08))[j]);
        entry->textures_00 = resource->data_00;
        entry->entries_04 = GUEST((u8 *)HOST(resource->file_10) + entry->entries_04);
    }
}

void sprite_file_load_by_path(SpriteResource *resource, const char *path)
{
    index_loaded_file(resource, path);
}
