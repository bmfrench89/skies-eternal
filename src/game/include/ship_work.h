/*
 * The ship task's work block: ship_shp_task allocates it, names it "shp" (ship_leader_object_name)
 * and stores it in the ship's actor at +0x23C; the ship's cannons and turrets
 * (ship_two_cannon_attack_task, ship_actor_follow_leader_animated_task, ship_actor_follow_leader_swing_task, ship_actor_follow_slot_animated_task, ship_actor_follow_slot_rotated_task) find it through
 * their leader and read it. ship_shp_task keeps the host view the decomp declares: the
 * owner at +0x0C is a host pointer and the route controller from +0x10 is
 * ship_object_start_route_playback's host view (a host pointer first), so every field from retail +0x2C on
 * (the distance, the matrices at +0x194 and +0x1D4, the ship block at +0x214, the
 * counter at +0xC04) sits 0xC bytes later on the host, and the block is 0xC20 host
 * bytes where retail allocates 0xC14. Fields before +0x0C (the name, +0x04, the route
 * at +0x08) keep their offsets. Readers declare retail offsets plus SHIP_WORK_SHIFT.
 * The ship block holds retail words: its +0x08 is a guest address.
 * Port rule: preserve retail ABI and data assumptions.
 */

#ifndef SKIES_OVERRIDE_SHIP_WORK_H
#define SKIES_OVERRIDE_SHIP_WORK_H

#define SHIP_WORK_SHIFT 0xC

#endif
