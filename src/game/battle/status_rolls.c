/*
 * status_rolls: rolls for status effects, and sort comparators..
 */

#include "battle_party.h"
#include "battle_setup.h"
#include "guest.h"
#include "battle_data.h"
#include "battle_command.h"
#include "task.h"
#include "game_progress.h"
#include "battle_object.h"

typedef signed char s8;
typedef signed short s16;
typedef signed int s32;
typedef unsigned char u8;
typedef unsigned int u32;
typedef float f32;

typedef struct BattleRollCrossSideStatusEffectBytes {
    s8 result;
    s8 coefficient;
    s8 threshold;
} BattleRollCrossSideStatusEffectBytes;

typedef struct BattleRollCrossSideStatusChild {
    u8 pad_00[0x58];
    BattleRollCrossSideStatusEffectBytes effect;
} BattleRollCrossSideStatusChild;

typedef struct BattleRollCrossSideStatusRecord {
    u8 pad_00[0x14];
    s32 value_14;
    u8 pad_18[4];
    u32 flags_1C;
    s16 values_20[0x10];
    s16 values_40[0x2A];
    s16 value_94;
    s16 value_96;
    u8 pad_98[0x1E];
    s16 value_B6;
    u8 pad_B8[0x58];
    GuestPtr child_110;
} BattleRollCrossSideStatusRecord;

typedef struct BattleRollCrossSideStatusItem {
    u8 pad_00[0x15];
    s8 effect_15;
    u8 pad_16[0xA];
} BattleRollCrossSideStatusItem;

typedef struct BattleRollCrossSideStatusEffect {
    u8 pad_00[0x11];
    BattleRollCrossSideStatusEffectBytes effect;
} BattleRollCrossSideStatusEffect;

typedef struct BattleRollScaledAmountData {
    unsigned char pad_00[0x1C];
    s32 flags_1C;
    unsigned char pad_20[8];
    s16 values_28[6];
} BattleRollScaledAmountData;

typedef struct BattleAttackPowerAndHitSub {
    u8 pad_00[0x17];
    s8 level_17;
} BattleAttackPowerAndHitSub;

typedef struct BattleAttackPowerAndHitItem {
    u8 pad_00[0x1A];
    s16 bonus_1A;
    u8 pad_1C[0x06];
} BattleAttackPowerAndHitItem;

typedef struct BattleActorsClearHiddenFlagLink {
    u8 pad_00[0x4C];
    void* field_4C;
} BattleActorsClearHiddenFlagLink;

_Static_assert(sizeof(BattleRollCrossSideStatusRecord) == 0x114, "a battle member is 0x114 bytes (battle_data.h)");
_Static_assert(__builtin_offsetof(BattleActorsClearHiddenFlagLink, field_4C) == 0x50, "the battle object's state at host +0x50 (battle_object.h)");

extern BattleRollCrossSideStatusItem weapon_records[];
extern BattleRollCrossSideStatusEffect battle_status_effects[];
extern BattleAttackPowerAndHitItem vyse_titles[];
extern BattleCommandRecord battle_command_records[];
extern BattleSetup battle_setup;
extern BattleRollCrossSideStatusRecord *battle_members[];
extern u8 party_derived_stats[];
extern int battle_initiative;
extern BattleParty *party_spirit;

extern s32 battle_object_is_ma_model(SkiesTask *entry);
extern SkiesTask* battle_character_find_by_id(u8 index);
extern s8 party_work_out_vyse_title(void);
extern s32 game_rand(void);

s8 battle_roll_cross_side_status(int index_wide, int target_index_wide, s32 unused_value);
s16 battle_roll_scaled_amount(s32 angle, s32 mode, BattleRollScaledAmountData *unused, BattleRollScaledAmountData *target);
s16 battle_attack_power_and_hit(int attacker_wide, int target_wide, s32 kind, s32 mode);
int battle_predicate_true(void);
int battle_roll_hit_between_records(int source_slot_wide, int target_slot_wide);
int battle_party_slot_record_value_1c(int index_wide);
int sort_compare_second_word(int *left, int *right);
void battle_roll_start_mode(void);
int battle_roll_success_scaled(int amount_wide, int divisor_wide, int reduction_wide, int threshold_wide);
int battle_randomised_threshold_check(int strength_wide, int defense_wide, int resistance_wide, int base_threshold_wide);
void battle_actors_clear_hidden_flag(s8 *encoded_list, int mode_wide, s32 override_count);

/* --- 0x80010584: roll a cross-side status effect --- */

/*
 * Departure from the decomp: the
 * battle member keeps its retail 0x114-byte layout, so its config slot at +0x110
 * holds a guest address (guest.h) instead of a pointer, which on the host would
 * grow the member past its allocation (decision 0010); the config is read through
 * HOST(), in host byte order (battle_data.h).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008; Decision 0010.
 *
 * Party attackers on enemies take the effect of their equipped item's effect entry
 * (weapon_records -> battle_status_effects); enemy attackers on party members take the
 * {result, coefficient, threshold} bytes at their config +0x58. The roll scales the
 * target's coefficient value by the attacker's +0x94 and a 0..100 chance over the
 * target's +0x96 and succeeds above the threshold; a target with flag 0x40 resists
 * the listed results. The result (or -1) goes to battle_command_records[target].value_09 and
 * is returned.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

static inline s32 exceeds(int amount_wide, int limit_wide) {
    s16 amount = (s16)amount_wide; s8 limit = (s8)limit_wide; /* skies: narrowed on entry, as on PowerPC */
    return amount > limit ? 1 : 0;
}

static inline s32 effect_succeeds(BattleRollCrossSideStatusRecord *source, BattleRollCrossSideStatusRecord *target,
                                  BattleRollCrossSideStatusEffectBytes *effect)
{
    s16 coefficient;
    s32 limit;
    s16 target_amount;
    s16 source_amount;
    s16 scaled;
    s16 chance;

    limit = effect->threshold;
    target_amount = target->value_96;
    source_amount = source->value_94;
    coefficient = target->values_40[effect->coefficient];
    chance = (s16)((s32)((u32 (*)(void))game_rand)() % 100);
    if (chance >= 90) {
        chance = 100;
    }
    if (chance < 10) {
        chance = 0;
    }
    if (target_amount == 0) target_amount = 1;
    scaled = (s16)(((f32)coefficient / 10.0f) *
                   (f32)(source_amount * chance) /
                   (f32)target_amount);
    return exceeds(scaled, limit);
}

s8 battle_roll_cross_side_status(int index_wide, int target_index_wide, s32 unused_value)
{
    /* skies: narrowed on entry, as on PowerPC */
    s16 index = (s16)index_wide;
    s16 target_index = (s16)target_index_wide;
    BattleRollCrossSideStatusRecord *source;
    BattleRollCrossSideStatusRecord *target;
    s32 value;
    BattleRollCrossSideStatusChild *child;
    s8 slot;

    value = -1;

    source = battle_members[index];
    target = battle_members[target_index];

    if (target_index >= 4 && index < 4) {
        slot = weapon_records[source->value_B6].effect_15;
        if (slot != -1) {
            value = battle_status_effects[slot].effect.result;
            if (effect_succeeds(source, target, &battle_status_effects[slot].effect) == 1) {
                battle_command_records[target_index].reaction_09 = value;
            } else value = -1;
        }
    } else if (target_index < 4 && index >= 4) {
        s32 limit;
        s16 source_amount;
        s16 target_amount;
        s16 coefficient;
        s16 chance;
        s16 scaled;

        child = (BattleRollCrossSideStatusChild *)HOST(source->child_110);
        value = child->effect.result;
        slot = value;
        if (slot != -1) {
            limit = child->effect.threshold;
            target_amount = target->value_96;
            source_amount = source->value_94;
            coefficient = target->values_40[child->effect.coefficient];
            chance = (s16)((s32)((u32 (*)(void))game_rand)() % 100);
            if (chance >= 90) {
                chance = 100;
            }
            if (chance < 10) {
                chance = 0;
            }
            if (target_amount == 0) target_amount = 1;
            scaled = (s16)(((f32)coefficient / 10.0f) *
                           (f32)(source_amount * chance) /
                           (f32)target_amount);
            if (exceeds(scaled, limit) == 1) {
                battle_command_records[target_index].reaction_09 = value;
            } else value = -1;
        }
    }

    if ((battle_members[target_index]->flags_1C & 0x40) != 0) {
        switch (value) {
        case 3:case 4:case 5:case 6:case 7:case 8:case 9:case 10:case 11:case 12:case 13:case 14:
        case 26:case 62:case 68:case 69:case 70:case 71:case 72:case 73:
            value = -1;break;
        }
    }

    battle_command_records[target_index].reaction_09 = value;
    return value;
}

/* --- 0x800108EC: roll an amount from a base and a mode scale --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */

/*
 * battle_roll_scaled_amount: roll an amount from a base and a mode scale.
 *
 * Game: takes 0.975 of the base plus up to 5% at random, adds 1 one time in eight, and for modes 0
 *   to 5 scales by the target record's factor of that mode.
 * In: base (16-bit), mode, source record, target record.
 * Out: the amount.
 * Side effects: draws random numbers.
 * Confirmed: read from the decompiled source; not traced in a run
 */
s16 battle_roll_scaled_amount(s32 angle, s32 mode, BattleRollScaledAmountData *unused,
                BattleRollScaledAmountData *target)
{
    f32 value;
    f32 variation;
    s32 result;

    value = (f32)angle;
    if (value < 0.0f) {
        value = 0.0f;
    }
    variation = value;
    value *= 0.975f;
    variation *= 0.05f;
    value = variation * ((f32)game_rand() * 3.0517578e-5f) + value;

    if ((game_rand() & 7) == 0) {
        value += 1.0f;
    }

    if (mode <= 5) {
        value *= (f32)target->values_28[mode];
        value /= 10.0f;
    }

    result = (s16)value;
    if ((target->flags_1C & 1) != 0) {
        result = (s16)(value * 0.5f);
    }
    if (result >= 10000) {
        result = 9999;
    }
    return (s16)result;
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x80010A40: attack power and hit resolution --- */

/*
 * Departure from the decomp: the
 * battle member keeps its retail 0x114-byte layout, so its config slot at +0x110
 * holds a guest address (guest.h) instead of a pointer, which on the host would
 * grow the member past its allocation (decision 0010); the config is read through
 * HOST(), in host byte order (battle_data.h).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008; Decision 0010.
 *
 * Kind 0 or 4 returns 0. Otherwise power is the attacker's +0x94 (plus the rank
 * bonus for party slots without a style), minus the target's +0x96 (0 in mode 2),
 * doubled less defense; the level is the party slot's +0x100 or the enemy's config
 * +0x17; battle_roll_scaled_amount gives the result, and mode 2 turns 0 into 1.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

s16 battle_attack_power_and_hit(int attacker_wide, int target_wide, s32 kind, s32 mode)
{
    s16 attacker = (s16)attacker_wide; s16 target = (s16)target_wide; /* skies: narrowed on entry, as on PowerPC */
    SkiesBattleMember **actors;
    s32 power;
    SkiesBattleMember *self;
    SkiesBattleMember *other;
    s16 defense;
    s32 level;
    s32 result;

    if (kind == 0) {
        return 0;
    }
    if (kind == 4) {
        return 0;
    }
    actors = ((SkiesBattleMember * *)&battle_members);
    self = actors[attacker];
    other = actors[target];
    power = self->extras[0];
    if (attacker <= 3 && (s8)((u8 *)&game_progress)[0x328 + attacker] == 0) {
        power += vyse_titles[(s8)party_work_out_vyse_title()].bonus_1A;
    }
    defense = other->extras[1];
    if (mode == 2) {
        defense = 0;
    }
    power = (s16)(power * 2 - defense);
    if (attacker < 4) {
        level = actors[attacker]->weapon_element;
    } else {
        level = ((BattleAttackPowerAndHitSub *)HOST(self->config))->level_17;
    }
    result = battle_roll_scaled_amount((s16)power, (s16)level, self, other);
    if (mode == 2 && result == 0) {
        result = 1;
    }
    return result;
}

/* --- 0x80010B5C: always-true predicate --- */

/* Always-true predicate. */
/*
 * battle_predicate_true: always-true predicate.
 *
 * Game: returns 1; battle_action_begin_on_target calls it.
 * In: none.
 * Out: 1.
 * Side effects: none.
 * Confirmed: read from the decompiled source; not traced in a run
 */
int battle_predicate_true(void) {
    return 1;
}

/* --- 0x80010B64: roll a hit between a source and a target record --- */

/*
 * battle_roll_hit_between_records: roll a hit between a source and a target record.
 *
 * Game: compares a random number modulo 101 with a threshold from the source's +0x9A and the
 *   target's +0x9C (plus a table bonus for party slots).
 * In: source, target.
 * Out: the result.
 * Side effects: draws a random number.
 * Confirmed: read from the decompiled source; not traced in a run
 */
int battle_roll_hit_between_records(int source_slot_wide, int target_slot_wide) { s16 source_slot = (s16)source_slot_wide; s16 target_slot = (s16)target_slot_wide; /* skies: narrowed on entry, as on PowerPC */
  int source_index = source_slot;
  int roll;
  s16 limit;
  s16 left_field;
  s16 right_field;
  int result;

  left_field = ((SkiesBattleMember * *)&battle_members)[source_index]->extras[3];
  right_field = ((SkiesBattleMember * *)&battle_members)[target_slot]->extras[4];

  if (target_slot <= 3 && *(s8 *)(((char *)&game_progress) + 0x328 + target_slot) == 0) {
    right_field += *(s16 *)(((char *)&vyse_titles) + ((s8)((unsigned char (*)(void))party_work_out_vyse_title)() * 0x22) + 0x1E);
  }

  roll = game_rand() % 101;
  limit = ((100 - left_field) + right_field) / 2;
  if (roll >= limit) {
    result = 1;
    if (battle_command_records[source_index].value == 0) {
      roll = game_rand() % 101;
      if (roll <= ((SkiesBattleMember * *)&battle_members)[source_index]->stats[3]) {
        result = 2;
      }
    }
  } else {
    result = 0;
    if (!(((SkiesBattleMember * *)&battle_members)[target_slot]->flags & 0x800) ||
        (((SkiesBattleMember * *)&battle_members)[target_slot]->status & 0x4C00)) {
      result = 1;
    }
  }

  return result;
}

/* --- 0x80010CBC: read a party slot record's +0x1C halfword --- */

/* Returns the s16 at +0x1C of the 0x5C-byte record selected by slot map
   byte game_progress[0x328 + index]. */
/*
 * battle_party_slot_record_value_1c: read a party slot record's +0x1C halfword.
 *
 * Game: maps the index through the slot byte at game_progress +0x328 and returns the s16 at +0x1C
 *   of that 0x5C-byte record.
 * In: index (16-bit).
 * Out: the value.
 * Side effects: none.
 * Confirmed: read from the decompiled source; not traced in a run
 */
int battle_party_slot_record_value_1c(int index_wide) { s16 index = (s16)index_wide; /* skies: narrowed on entry, as on PowerPC */
    u8 *base = ((u8 *)&game_progress);
    s8 slot = *(s8 *)(base + 0x328 + index);

    return *(s16 *)(base + (slot * 0x5C) + 0x1C);
}

/* --- 0x80010CE4: sort comparator on the second word --- */

/* qsort comparator: ascending by the second int. */
/*
 * sort_compare_second_word: sort comparator on the second word.
 *
 * Game: returns a[1] - b[1]; used for the turn order and the board candidates.
 * In: a, b.
 * Out: the difference.
 * Side effects: none.
 * Confirmed: read from the decompiled source; not traced in a run
 */
int sort_compare_second_word(int *left, int *right) {
    return left[1] - right[1];
}

/* --- 0x80010CF4: roll the battle start mode (first strike or ambush) --- */

/* Rolls the battle start mode battle_initiative (0, 1 or 2) from preset or
   stat-derived chances. A preset in battle_setup forces 1. */
void battle_roll_start_mode(void) {
    int value;
    int roll;

    if (battle_setup.event != -1) {
        battle_initiative = 1;
        return;
    }

    value = *(s8 *)(party_derived_stats + 0x2D5);
    roll = game_rand() % 101;
    /* -1 means derive the chance: stat * 4 + 30 - base, clamped 0..30. */
    if (value == -1) {
        value = ((*(s8 *)(((u8 *)&game_progress) + (*(s8 *)(((u8 *)&game_progress) + 0x328) * 0x5C) + 0xB) << 2) + 0x1E) - party_spirit->formation;
        if (value < 0) {
            value = 0;
        }
        if (value > 0x1E) {
            value = 0x1E;
        }
    }

    if (value > roll) {
        battle_initiative = 2;
        return;
    }

    value = *(s8 *)(party_derived_stats + 0x2D6);
    roll = game_rand() % 101;
    if (value == -1) {
        /* Derived chance: base - stat * 4, clamped 0..70. */
        value = party_spirit->formation - (*(s8 *)(((u8 *)&game_progress) + (*(s8 *)(((u8 *)&game_progress) + 0x328) * 0x5C) + 0xB) << 2);
        if (value < 0) {
            value = 0;
        }
        if (value > 0x46) {
            value = 0x46;
        }
    }

    if (value > roll) {
        battle_initiative = 0;
        return;
    }

    battle_initiative = 1;
}

/* --- 0x80010E68: roll a scaled success check --- */

static inline s16 random_score(int amount_wide, int divisor_wide, int reduction_wide) { s16 amount = (s16)amount_wide; s16 divisor = (s16)divisor_wide; s8 reduction = (s8)reduction_wide; /* skies: narrowed on entry, as on PowerPC */
    s16 roll;
    int scaled;
    roll = (s16)(game_rand() % 100);
    if (roll >= 90) {
        scaled = 100;
    } else if (roll < 10) {
        scaled = 0;
    } else {
        if (divisor == 0) divisor = 1;
        scaled = (s16)((1.0f - (float)reduction / 255.0f) *
                       (float)(amount * roll) / (float)divisor);
    }
    return scaled;
}

/*
 * battle_roll_success_scaled: roll a scaled success check.
 *
 * Game: rolls 0 to 99: 90 or more scores 100, under 10 scores 0, otherwise (1 - reduction / 255) *
 *   amount * roll / divisor; succeeds when the threshold is at most the score.
 * In: as the decompiled source.
 * Out: 1 or 0.
 * Side effects: draws a random number.
 * Confirmed: the decompiled source, which titles it so; not traced in a run
 */
int battle_roll_success_scaled(int amount_wide, int divisor_wide, int reduction_wide, int threshold_wide) { s16 amount = (s16)amount_wide; s16 divisor = (s16)divisor_wide; s8 reduction = (s8)reduction_wide; s8 threshold = (s8)threshold_wide; /* skies: narrowed on entry, as on PowerPC */
    if (random_score(amount, divisor, reduction) < threshold) {
        return 0;
    }
    return 1;
}

/* --- 0x80010F9C: randomised threshold check --- */

/* Randomised threshold check: a d100 roll (>= 90 -> 100, < 10 -> 0) scales
   strength * resistance / 10 / defense. Returns 1 when the result exceeds base_threshold. */
int battle_randomised_threshold_check(int strength_wide, int defense_wide, int resistance_wide, int base_threshold_wide) { s16 strength = (s16)strength_wide; s16 defense = (s16)defense_wide; s16 resistance = (s16)resistance_wide; s16 base_threshold = (s16)base_threshold_wide; /* skies: narrowed on entry, as on PowerPC */
    s16 threshold;
    int scaled;

    threshold = base_threshold;
    base_threshold = (s16)(game_rand() % 100);
    if (base_threshold >= 90) {
        base_threshold = 100;
    }
    if (base_threshold < 10) {
        base_threshold = 0;
    }

    /* Guards the division. */
    if (defense == 0) {
        defense = 1;
    }

    scaled = (s16)(((float)resistance / 10.0f) * (float)(strength * base_threshold) / (float)defense);
    if (scaled > threshold) {
        return 1;
    }
    return 0;
}

/* --- 0x800110C8: clear the hidden flag of the listed actors --- */

/*
 * Departure from the decomp: the list of actor indices arrives as a pointer (battle_command_chara_fade_task passes `s8
 * *`), which the decomp carries through a u32 and casts back, cutting a host pointer,
 * so the parameter is a pointer. With a negative count retail takes the count from
 * the low byte of the list's address; that stays the low byte of the (host) address.
 * Signature change: `void battle_actors_clear_hidden_flag(s8 *list, s8 mode, s32 override_count)`, as its
 * caller declares it. The battle task keeps its object at slot 0, host +0x28
 * (task.h), and the object its state at +0x50 (battle_object.h), where the view's
 * pads already put them.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0009 (task header); Decision 0010.
 *
 * For each listed index (count override_count, or the low byte of the list address
 * when it is negative) clears bit 31 of the actor state's flags (+0xF0), skipping
 * actors battle_object_is_ma_model rejects in mode 1.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

void battle_actors_clear_hidden_flag(s8 *encoded_list, int mode_wide, s32 override_count) {
    s8 mode = (s8)mode_wide; /* skies: narrowed on entry, as on PowerPC */
    s8 i;
    SkiesTask* entry;
    u8* list;
    s32 count;

    list = (u8*)encoded_list;
    count = (s32)(__UINTPTR_TYPE__)encoded_list;
    if ((s8)override_count >= 0) {
        count = override_count;
    }

    for (i = 0; i < (s8)count; i++) {
        entry = battle_character_find_by_id(list[i]);
        if (mode == 1 && battle_object_is_ma_model(entry) != 0) {
            entry = 0;
        }
        if (entry != 0) {
            BattleState* object;

            object = (BattleState*)((BattleActorsClearHiddenFlagLink*)((void *)TASK_SLOT0(entry)))->field_4C;
            object->flags_F0 &= ~0x80000000U;
        }
    }
}
