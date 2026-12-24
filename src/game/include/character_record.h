/*
 * A character's record in game_progress: 0x5C bytes each, from game_progress + 0 in the
 * order of the playable characters (the party's order is game_progress + 0x328). It
 * holds the character's name, level, equipment, HP and MP, experience, the magic and
 * S-moves learned, the magic grades, the stats and the experience per element. It lives
 * in .bss and is written by the game, so its layout is the host's; the save image keeps
 * retail's byte order for its halfwords and words (src/formats/save_data.c lists them). A
 * member still named by its offset is not worked out (the views disagree on it).
 */
#ifndef SKIES_CHARACTER_RECORD_H
#define SKIES_CHARACTER_RECORD_H

typedef struct CharacterRecord {
    char name[0xB];              /* the menus show it; a shop slot keeps its address */
    signed char level;
    unsigned char knock_outs;
    signed char mp;              /* the magic points item effects 48 to 51 restore, up to max_mp (party_data) */
    signed char max_mp;
    signed char weapon_element;
    short weapon;                /* the item ids equipped, or -1 (inventory_item_value_by_kind sums their bonuses) */
    short armor;
    short accessory;
    short moonberries;
    short hp;                    /* item effects 31, 32, 50 and 51 restore it up to max_hp (party_data) */
    short max_hp;
    short spirit;
    short max_spirit;
    short value_20;
    short enemies_defeated;
    int exp;                     /* experience */
    float max_mp_exact;
    unsigned char learned[8];    /* a bit per magic table record: the spells and S-moves learned */
    signed char grades[6];       /* the magic grade per element */
    short stats_3A[5];
    int element_exp[6];          /* the experience per element (battle_phase_victory_results) */
} CharacterRecord;

_Static_assert(sizeof(CharacterRecord) == 0x5C, "a character record is 0x5C bytes");

#endif
