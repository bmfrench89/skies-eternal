/*
 * The battle stage's state: battle_stage_state, retail 0x2C bytes (config/retail_data.json
 * lays it out: scalars to +0x27, then the host pointer to the stage entries, 0x30 host
 * bytes), and its stage entries, 0x14 bytes each in retail layout.
 *
 * battle_stage_load_models_and_buffers stores the stage number at +0x00,
 * allocates the entries at +0x28 and loads each entry's "sNNEE.mld" into the entry's
 * resource; the effect command interpreter battle_stage_run_command_list builds the selected entry's
 * object records (count 0x4C-byte records, then count object pointers). The fade flags
 * are at +0x08 (battle_model_fade_channel_step). Source: the decomp.
 */
#ifndef SKIES_BATTLE_STAGE_H
#define SKIES_BATTLE_STAGE_H

#include "guest.h"

/* skies: the numbers the game's own code knows end at 149. From here on a stage is a mod's
 * (docs/modding/stages.md). */
#define SKIES_FIRST_MOD_STAGE 150

typedef struct BattleStageEntry {
    GuestPtr records;                   /* +0x000 count 0x4C-byte object records, then the object table (battle_stage_run_command_list case 0) */
    GuestPtr resource;                  /* +0x004 the entry's loaded sNNEE.mld (registry node) */
    GuestPtr objects;                   /* +0x008 GuestPtr objects[count], after the records */
    unsigned char count;                /* +0x00C how many object records */
    unsigned char pad_0D[3];
    GuestPtr extra;                     /* +0x010 an object's 0x54-byte extra block, stored by battle_stage_object_create */
} BattleStageEntry;

_Static_assert(sizeof(BattleStageEntry) == 0x14, "a stage entry keeps retail's 0x14 bytes");

typedef struct BattleStageState {
    unsigned short stage_number;        /* +0x000 the battle's stage number (battle_setup); names the sNNEE.mld files */
    unsigned char pad_02[2];
    unsigned int value_04;              /* +0x004 */
    unsigned int flags;                 /* +0x008 fade bits: 0x80000000/0x40000000 out/in for the models, 0x20000000/0x10000000 for channel 0; 0x08000000 tint on; 0x02000000 light 0 claimed; 0x01000000 fade by tint */
    unsigned int value_0C;              /* +0x00C */
    float fade_step;                    /* +0x010 per-frame fade step, 1/duration (battle_stage_start_fade_bit30) */
    float channel0_fade_step;           /* +0x014 the same for channel 0 (battle_model_fade_channel_step) */
    unsigned int tint_color;            /* +0x018 the tint colour word the models take while 0x08000000 is set */
    float tint_level;                   /* +0x01C the tint's level, ramped by the command lights */
    int selected;                       /* +0x020 index of the selected entry */
    GuestPtr cell_map;                  /* +0x024 guest address of the stage's 9x9 cell map, after the stage commands (battle_stage_layout_command_buffer) */
    BattleStageEntry *entries;          /* +0x028 the stage entries, one per sNNEE.mld (battle_stage_load_models_and_buffers) */
} BattleStageState;

_Static_assert(__builtin_offsetof(BattleStageState, entries) == 0x28, "the stage entries pointer is at retail +0x28");
_Static_assert(sizeof(BattleStageState) == 0x30, "the stage state is retail's 0x2C bytes with a host pointer at +0x28");

#endif
