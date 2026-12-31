/*
 * The battle module's game-state interface (the development notes, "Add-ons move
 * behind three small seams"; the development notes, "The game-state
 * interface"): typed calls over the battle's slots, board, commands, phases, command
 * ring and Spirit, for add-ons that must not name retail addresses. The first user is
 * the live battles prototype (src/features/live_battle). Each call is a thin wrapper
 * over what the battle code does today; src/game/battle/battle_access.c says which.
 *
 * A slot is the game's word for a combatant: 0 to 3 the party, 4 to 11 the enemies.
 * World positions are the battle's own units: the field is 135 units square, centred
 * on 0, in 9 by 9 cells of 15 (docs/game/battles.md, "The board nobody sees"). A board
 * cell is counted as the rules count it, 1 to 9 inside a ring of wall cells (0 and 10);
 * cell c is centred on 15c - 75. Angles are the game's 16-bit turns (0x10000 a turn).
 *
 * Plain C types only: the header is included by the game code (with the prelude) and
 * by the port's runtime (with aurora's headers).
 */

#ifndef SKIES_BATTLE_ACCESS_H
#define SKIES_BATTLE_ACCESS_H

#ifdef __cplusplus
extern "C" {
#endif

#define BATTLE_SLOTS 12
#define BATTLE_PARTY_SLOTS 4

/* Command kinds (battle_command_records +0x00; docs/game/battles.md, "The seven commands"). */
enum {
    BATTLE_COMMAND_NONE = -1,
    BATTLE_COMMAND_FOCUS = 0,
    BATTLE_COMMAND_MAGIC = 1,
    BATTLE_COMMAND_SMOVE = 2,
    BATTLE_COMMAND_ATTACK = 3,
    BATTLE_COMMAND_GUARD = 4,
    BATTLE_COMMAND_ITEM = 5,
    BATTLE_COMMAND_RUN = 6,
    BATTLE_COMMAND_SPECIAL = 8, /* Vyse's Blue Rogues and Prophecy */
    BATTLE_COMMAND_CANNOT_ACT = 11,
    BATTLE_COMMAND_ENEMY_ACTION = 12
};

/* The phases of battle_mode_state_machine's table (battle_phase_handlers, current_battle_phase). */
enum {
    BATTLE_PHASE_INIT = 0,
    BATTLE_PHASE_CHOOSE = 1,
    BATTLE_PHASE_ORDER = 2,
    BATTLE_PHASE_START_ACTION = 3,
    BATTLE_PHASE_WAIT_ACTION = 4,
    BATTLE_PHASE_AFTER_ACTION = 5,
    BATTLE_PHASE_UPKEEP = 6,
    BATTLE_PHASE_VICTORY = 7,
    BATTLE_PHASE_LOST = 8,
    BATTLE_PHASE_RAN = 9
};

/* The start modes (battle_initiative): who is in the first round's order. */
enum {
    BATTLE_START_AMBUSH = 0,      /* the enemies only */
    BATTLE_START_NORMAL = 1,
    BATTLE_START_FIRST_STRIKE = 2 /* the party only */
};

/* Slots. */
int battle_slot_present(int slot);          /* has a member and is standing (battle_slot_is_able) */
int battle_slot_able(int slot);             /* present and free of the "can't act" flags 0x6D00 */
int battle_enemy_able(int slot);            /* present and free of 0x6500, as the order builder asks */
int battle_slot_quick(int slot);            /* member +0x88 */
int battle_slot_hp(int slot, int *maximum); /* member +0x14, +0x18 */
int battle_slot_size(int slot);             /* footprint in cells (member +0xAC) */
int battle_slot_character(int slot);        /* battle_slot_characters: a party character or enemy kind */
int battle_slot_counter_chance(int slot);   /* member +0xB4, the counterattack chance */
unsigned int battle_slot_flags(int slot);   /* member +0x1C */
void battle_slot_set_guard(int slot, int guarding); /* member +0x1C bit 0 */
const char *battle_slot_name(int slot);     /* an enemy's config name, or the party character's */

/* Where everyone stands. */
int battle_slot_position(int slot, float *x, float *z); /* the model's position; 0 without one */
void battle_slot_place(int slot, float x, float z, int yaw);
int battle_slot_cell(int slot, int *x, int *y);         /* the piece's board cell */
int battle_board_fits(int slot, int x, int y);          /* the footprint fits at x, y */
int battle_board_cell_blocked(int x, int y);            /* a wall or a blocked cell of the stage */
int battle_board_move_piece(int slot, int x, int y);    /* restamp the footprint at x, y */
int battle_slot_touches(int slot, int target);          /* in reach (battle_piece_touches) */
void battle_slot_walk(int slot, int walking);           /* the walk motion, or idle */
int battle_slot_settled(int slot);                      /* the piece's motion record is idle */

/* Commands (battle_command_records). */
void battle_command_set(int slot, int kind, int value, int target);
int battle_command_kind(int slot);
int battle_command_value(int slot);
int battle_command_target(int slot);
int battle_enemy_choose(int slot);          /* runs the enemy's script; returns the kind */
const char *battle_enemy_move_name(int slot);

/* Phases and actions. */
int battle_mode_on(void);                   /* a battle on foot, its set-up and results screens too */
int battle_running(void);                   /* the battle state machine is in its phase loop */
int battle_phase(void);
int battle_phase_step(void);
void battle_phase_set(int phase, int step);
int battle_start_mode(void);
int battle_round_number(void);              /* battle_round_counter */
void battle_picture_slopes(float *across, float *up); /* half the 4:3 picture, a unit ahead */
int battle_loaders_idle(void);              /* what phases 2, 5 and 6 wait for */
int battle_loader_unclaimed(void);          /* its first half: no file is loading for an action */
int battle_acting_slot(void);               /* acting_battle_slot */
void battle_round_begin(void);              /* the per-round resets of phase 2 */
void battle_action_prepare(int slot);       /* phase 2's per-command bookkeeping */
void battle_action_start(int slot);         /* an order of one: phase 3 for `slot` */
int battle_strike_in_place(int slot);       /* a party attack swings from where it stands */
int battle_piece_running_attack(int slot);  /* the piece task is in the weapon attack */
int battle_piece_task_state(int slot, void **callback); /* for traces: -1 without a task */
int battle_slot_motion_ready(int slot);
void battle_slot_motion_trace(int slot, int *motion, int *ready, int *character_state);
void battle_slot_clear_motion_ready(int slot); /* for traces */
int battle_slot_cut_motion(int slot);       /* the character to its idle event, mid-swing */
int battle_slot_enable_actions(int slot);  /* +0xEC bit 0 back on an idle or walking character */
int battle_slot_release_busy(int slot);    /* the busy flag a cut-off hit reaction leaves */
int battle_slot_settle_idle(int slot);     /* the ready byte an ended motion leaves, on an idle character */
int battle_slot_idle_unready(int slot);    /* what battle_slot_settle_idle would settle */
int battle_slot_reaction_waits_for(int slot); /* whom a hit reaction waits for, or -1 */
int battle_slot_release_hold(int slot);    /* ends a hit reaction's wait for its striker */
int battle_slot_hold_released(int slot);  /* asked by the wait itself, once */
void battle_slot_cancel_request(int slot); /* a swing left in the record of a reacting character */
int battle_slot_end_swing_effects(int slot, int landed); /* swing effects waiting for a reaction */
void battle_loaders_trace(int *busy, int *resources_ready, int *phase); /* for traces */
void battle_mld_references_trace(char *out, int size); /* for traces */
void battle_slot_character_trace(int slot, int *flags_ec, int *flags_f0, int *progress, int *step,
                                 int *waits_for); /* for traces */
long battle_slot_owner_task(int slot);  /* for traces: state +0x1DC, -1 without a character */
const char *battle_task_callback_name(void *callback); /* for traces */
void battle_waits(int *slots_waiting, int *wait_76, int *wait_78, int *acting_flags); /* for traces */

/* Light hits (the development notes, "How a light hit lands"): a weapon swing
 * played outside the classic phases, rolled and landed when its hit event comes. */
void battle_light_swing(int attacker, int target, int second); /* motion 5 (6) at the target */
void battle_slot_target_as_struck(int slot); /* a cut swing's target goes back to what the blow left */
void battle_light_flinch(int target);       /* its next motion is the hit reaction */
int battle_slot_motion_done(int slot, int motion);
void battle_light_borrow(int attacker, int target); /* the acting slot, for one landing */
void battle_light_return(void);
void battle_light_resolve(int target);      /* the borrowed attacker's Attack, rolled */
void battle_light_whiff(int target);        /* a miss, nothing pending */
void battle_light_land(int target);         /* land what the target's piece holds */
int battle_slot_hit_kind(int slot);         /* motion record +0x08 */
int battle_command_status(int slot);        /* a rolled weapon status, -1 none */
void battle_command_clear_status(int slot);
void battle_light_apply_status(int target, int status);
int battle_command_countered(int slot);     /* the target countered (+0x0A) */
void battle_command_clear_counter(int slot);
void battle_slot_set_counter_chance(int slot, int chance);
void battle_slot_fall(int slot);            /* motion 14 */
int battle_slot_retire(int slot);           /* after the fall; 0 while it plays */

/* The command ring (battle_command_menu_task). */
void battle_ring_open(int slot);
void battle_ring_close(void);
int battle_ring_task_state(void);           /* -1 without a ring */

/* Spirit (party_spirit). */
int battle_spirit(int *limit);

/* What the battle bot reads (docs/bot.md, "Phase 3"; src/devtools/battle_driver.c): the menu
 * that takes input, what a party member can do, and an enemy's program. */
enum {
    BATTLE_MENU_NONE,
    BATTLE_MENU_RING,    /* the command wheel: the cursor is the command kind, 0 Focus to 6 Run */
    BATTLE_MENU_MAGIC,   /* the category is the element */
    BATTLE_MENU_SMOVE,
    BATTLE_MENU_SPECIAL, /* Vyse's Prophecy and Blue Rogues */
    BATTLE_MENU_ITEMS,   /* the category row (state 2) and its list (state 3) */
    BATTLE_MENU_ELEMENT, /* the weapon's colour */
    BATTLE_MENU_ENEMY,   /* the target cursor over the enemies: the ids are slots */
    BATTLE_MENU_PARTY    /* and over the party */
};

typedef struct BattleMenuView {
    int menu;       /* BATTLE_MENU_*: the one on top */
    int state;      /* its task's state byte */
    int ready;      /* it takes input this frame */
    int member;     /* the party slot choosing (battle_turn_slot) */
    int cursor;     /* -1 while it moves, and in the items' category row */
    int count;      /* entries shown */
    int category;   /* magic: the element 0 to 5; items: 9 the items, 10 on equipment */
    int available;  /* the ring: what can be picked, a bit a kind; magic: the elements */
    int page, pages; /* items */
    int ids[8];     /* spell, S-move or item ids, or slots; -1 for none */
    int active[8];  /* the entry can be picked */
} BattleMenuView;

int battle_menu_view(BattleMenuView *view);     /* 0 outside the command phase */
int battle_turn_position(void);                 /* battle_turn_index */
int battle_formation_ids(int *event, int *stage); /* battle_setup's formation, -1 event for none */
int battle_party_character(int position);       /* the lineup, field or battle; -1 for none */
int battle_move_known(int character, int id);   /* a spell (0 to 0x23) or S-move the menus list */
int battle_party_spirit(void);                  /* the party's gauge, as the menus test it */
int battle_spirit_refill(void);                 /* what the end of the round will add to it */
int battle_focus_gain(int slot);                /* and what a member's Focus would */
int battle_slot_mp(int slot);                   /* -1 for an empty slot */
int battle_move_payable(int slot, int id);      /* 1 the menu lets the slot pick it now, -1 once Spirit is gathered */
int battle_move_element(int id);
int battle_item_ids(int *ids, int maximum);     /* the items the battle's menu lists */
typedef struct BattleMoveAbout {
    int effect; /* the code spells, S-moves and items share (item_use_screen.c, battle_action_handlers) */
    int target; /* who it reaches, the code they share: 1 one ally, 2 all allies */
    int power;  /* how much it heals or hurts */
    int spirit; /* what it costs, 0 for an item */
    int attack; /* an attacking S-move */
} BattleMoveAbout;
int battle_move_about(int id, BattleMoveAbout *about); /* a spell, S-move or item; 0 for another id */
int battle_weapon_colour(int slot);             /* the Moon Stone in the member's weapon, 0 to 5; Y on the ring turns it */
int battle_colours_owned(void);                 /* a bit for each colour Y stops at */
int battle_attack_percent(int slot);            /* a slot's attack now, of what it is without boosts and Driln: 100 plain */
int battle_status_resistance(int slot, int id); /* against the status a magic record sets: 10 is plain, less protects */
int battle_colour_taken(int slot, int colour);  /* what a hit of the colour does to the slot, in tenths */
int battle_move_damage(int slot, int id, int target, int colour); /* a middling roll of a spell, S-move or Attack (-1) */
/* What the mouse's battle bar shows (src/features/controls/battle_bar.c). Texts are the game's bytes
 * (skies_game_text_utf8 converts them); NULL for none. */
const char *battle_move_name(int id);           /* a spell, S-move or item */
const char *battle_move_help(int id);           /* and its description */
int battle_item_count(int id);                  /* how many the battle's bag holds */
const char *battle_menu_row_name(int row);      /* the open list's row, as its menu filled it */
const char *battle_menu_row_help(int row);
float battle_slot_height(int slot);             /* how tall the slot's character stands */
int battle_slot_level(int slot);                /* a party member's */
int battle_slot_mp_max(int slot);
int battle_special_ready(void);                 /* Vyse's special commands have Run's place on the ring */
void battle_menu_sound(int variant);            /* the menus' own: 3 refuses */
int battle_slot_ailments(int slot);             /* the status box's icons, a bit each, 0 to 10 */
int battle_enemy_moves(int slot, int *commands, int maximum); /* what its program can assign */
int battle_enemy_command_number(int slot);      /* the program's number for the slot's command */

/* The party status boxes kept on screen (SKIES_LIVE=hud with --live-battles): a task of the battle's
 * interface (battle_status_panel_task's sprites, rows refreshed every frame). */
void battle_party_panel_open(float scale); /* scale: the boxes' size, 1 as the ring draws them */
void battle_party_panel_show(int slot);     /* a party slot's box, -1 all four, -2 none */
void battle_party_panel_close(void);
int battle_party_panel_drawing(void);     /* the kept boxes are on screen: the ring's own box stays undrawn */

#ifdef __cplusplus
}
#endif

#endif
