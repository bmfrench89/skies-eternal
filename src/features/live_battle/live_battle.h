/*
 * Live battles (--live-battles): what the prototype's debug overlay shows, shared by
 * live_battle.c, which runs the mode, and live_battle_hud.cpp, which draws it in the
 * ImGui overlay the cheats menu uses (docs/live-battles.md).
 */

#ifndef SKIES_LIVE_BATTLE_H
#define SKIES_LIVE_BATTLE_H

#ifdef __cplusplus
extern "C" {
#endif

enum {
    LIVE_CLASS_NONE = 0,
    LIVE_CLASS_STRIKE,  /* the leader's strike: battle time runs */
    LIVE_CLASS_ATTACK,  /* a weapon attack (an ally's, an enemy's basic attack): time runs */
    LIVE_CLASS_SCENE    /* everything else, played whole while battle time stops */
};

typedef struct LiveHudSlot {
    int present;
    int able;
    const char *name;
    float readiness;     /* 0 to 1 */
    int charge;          /* a party member's command charge */
    int queued;
    int swinging;        /* 1 a light hit's swing, 2 its recovery, 3 walking into reach */
    int winding;         /* an enemy showing what is coming */
    float windup;        /* 0 to 1, how much of the wind-up is left */
    const char *move;    /* what it is winding up */
    int target;          /* and at whom */
    int hp;
    int hp_max;
    float x;
    float z;
    int has_position;
} LiveHudSlot;

typedef struct LiveHud {
    int active;          /* a live battle is running */
    int ring_open;
    int leader;
    int lock;
    float round;         /* 0 to 1, how far the round is to its bell */
    int bells;
    int phase;
    int running_slot;
    int running_class;
    const char *running_what;
    int queue_length;
    int spirit;
    int spirit_limit;
    int spirit_bell;     /* Spirit by where it came from, this battle */
    int spirit_focus;
    int spirit_other;
    int spirit_spent;
    float strike_scale;
    int guarding;
    unsigned int timed_guard_until; /* frame the "timed guard" flash ends */
    unsigned int frame;
    const char *message; /* a short note ("not ready"), until message_until */
    unsigned int message_until;
    int camera_active;
    float eye[3];
    float look[3];
    float across, up;    /* half the 4:3 picture's width and height, a unit ahead (battle_picture_slopes) */
    float aspect;        /* the game picture's width over height (tunable, 4:3) */
    LiveHudSlot slots[12];
} LiveHud;

const LiveHud *skies_live_battle_hud(void);

#ifdef __cplusplus
}
#endif

#endif
