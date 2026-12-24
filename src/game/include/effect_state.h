/*
 * The discovery effect's state, retail layout (decision 0008). Script command 175
 * (script_cmd_particle_request) and discovery_card_start_particles allocate a 0x44-byte request block whose +0x1C is this
 * 0x88-byte record, and its vertex (discovery_particle_count x 0x40 bytes) and particle
 * (discovery_particle_count x 0x58 bytes) arrays. The request is posted to its owner actor, whose
 * task discovery_particle_task runs it from actor +0x25C with the passes discovery_step_position, discovery_step_child_scale,
 * discovery_particles_angle_walk, discovery_particles_build_quads, discovery_particles_seed, discovery_effect_pass, discovery_particles_move_fade, discovery_particles_segments and
 * discovery_particles_spawn. Every address word is a guest address (guest.h). Before, the units
 * declared host pointers at three different host layouts, and the first discovery on
 * the world map (the Pirate's Grave) crashed in discovery_particles_spawn.
 *
 * The units keep their own views (their field names differ); this is the layout they
 * all follow:
 *   +0x00 u32 flags; +0x04 s32 kind; +0x08 s32 frame; +0x10 s32 count; +0x18 s32 pass;
 *   +0x1C vertices; +0x20 particles; +0x24 s32 vertex count; +0x28 key table (a retail
 *   .data table, discovery_particle_keys); +0x38, +0x3C s32; +0x40 the owner actor.
 */

#ifndef SKIES_OVERRIDE_EFFECT_STATE_H
#define SKIES_OVERRIDE_EFFECT_STATE_H

#include "guest.h"

typedef struct EffectStateLayout {
    unsigned int flags_00;
    int kind_04;
    int frame_08;
    int value_0C;
    int count_10;
    int value_14;
    int pass_18;
    GuestPtr vertices_1C;
    GuestPtr particles_20;
    int vertex_count_24;
    GuestPtr keys_28;
    unsigned char pad_2C[0xC];
    int value_38;
    int value_3C;
    GuestPtr owner_40;
    unsigned char pad_44[0x44];
} EffectStateLayout;

_Static_assert(sizeof(EffectStateLayout) == 0x88, "the effect state is 0x88 retail bytes");

#endif
