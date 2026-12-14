/*
 * Mod rules (docs/modding/rules.md): numbers the game's code holds as constants, which a
 * mod may change with a rules.lua beside its scripts:
 *
 *     rules {
 *       prophecy_power = 30,
 *       shop_hold_limit = 10,
 *     }
 *
 * Each rule is read where the game uses its constant (a "skies: mod rules" comment marks
 * the place), and gives the console's value until a mod sets it, so a session plays and
 * replays as the console's without mods. The mods' rules.lua files run in load order
 * (skies_script_mods), a later mod's value winning; a file with an unknown rule, a value
 * that is not a number or one out of the rule's range is reported and changes nothing.
 */

#ifndef SKIES_MOD_RULES_H
#define SKIES_MOD_RULES_H

#ifdef __cplusplus
extern "C" {
#endif

typedef struct SkiesModRuleInfo {
    const char *name;
    double retail; /* the console's value */
    double low, high;
    int whole;     /* 1: a whole number */
    const char *what;
} SkiesModRuleInfo;

/* The rules, in the order docs/modding/rules.md lists them, ending with a NULL name. */
extern const SkiesModRuleInfo skies_mod_rules[];

/* Runs <dir>/mods/<mod>/rules.lua for each mod in load order. Returns how many rules the
 * mods set; every rule goes back to the console's value first. */
int skies_mod_rules_load(const char *dir);

/* Runs one rules file's source (named `name` in messages). 0 and the reason when it fails. */
int skies_mod_rules_run(const char *source, unsigned long length, const char *name, char *error,
                        unsigned long error_size);

/* Every rule back to the console's value. */
void skies_mod_rules_reset(void);

/* The rules as the game reads them. */
int skies_rule_blue_rogues_power(void);  /* 10 */
int skies_rule_prophecy_power(void);     /* 100 */
int skies_rule_shop_hold_limit(void);    /* 99 */
float skies_rule_encounter_scale(void);  /* 0.5 */

#ifdef __cplusplus
}
#endif

#endif
