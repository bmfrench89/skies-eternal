/*
 * route_actor_path: a route actor's path update, sequence steps and messages.
 */

#include "guest.h"
#include "vec3f.h"
#include "field_actor.h"

typedef signed short s16;

typedef signed int s32;
typedef unsigned int u32;
typedef float f32;
typedef signed char s8;
typedef unsigned char u8;
typedef unsigned short u16;
typedef double f64;

typedef struct RoutePathParticlesSpawnTask {
    char pad_00[0x24];
    void *payload_24;
} RoutePathParticlesSpawnTask;

typedef struct RoutePathParticlesSpawnObject {
    char pad_00[0x180];
    s32 timer_180;
    char pad_184[0x04];
    u32 flags_188;
    char pad_18C[0x70];
    s16 interval_1FC;
    s16 jitter_1FE;
    s16 base_200;
    s16 spread_202;
    s16 used_204;
    s16 max_206;
} RoutePathParticlesSpawnObject;

typedef struct RouteOwner {
    char pad_000[0x100];
    GuestPtr field_100;
    char pad_104[0x84];
    u32 flags;
    char pad_18C[0xC0];
    f32 field_24C;
    f32 field_250;
    char pad_254[8];
    GuestPtr field_25C;
    char pad_260[8];
    GuestPtr field_268;
} RouteOwner;

typedef struct RouteActorSetupRouteRouteOwner {
    char pad_000[0x5C];
    f32 field_05C;
    char pad_060[0xA0];
    GuestPtr field_100; /* skies: guest addresses in the retail-layout actor */
    char pad_104[0x54];
    char field_158[0x0C];
    f32 field_164;
    char pad_168[0x18];
    s32 field_180;
    char pad_184[4];
    u32 flags;
    char pad_18C[0x70];
    s16 field_1FC;
    s16 field_1FE;
    s16 field_200;
    s16 field_202;
    char pad_204[2];
    s16 field_206;
    s16 field_208;
    char pad_20A[0x4A];
    f32 field_254;
    f32 field_258;
    char pad_25C[0xC];
    GuestPtr field_268;
} RouteActorSetupRouteRouteOwner;

typedef struct RoutePacket {
    s8 field_03;
    u8 field_02;
    u8 field_01;
    u8 field_00;
    s16 field_06;
    s16 field_04;
    f32 field_08;
    f32 field_0C;
    u16 field_12;
    u16 field_10;
    f32 field_14;
    f32 field_18;
} RoutePacket;

typedef struct PacketRecord {
    s16 count;
    s16 type;
    s16 value;
    s16 next;
} PacketRecord;

typedef struct MatchState {
    s32 found;
    s16 count;
    s16 value;
} MatchState;

typedef struct RouteActorMessageHandlerHeader {
    s16 count_00;
} RouteActorMessageHandlerHeader;

typedef struct RouteActorMessageHandlerPacket {
    s32 count_00;
    u8 data_04[1];
} RouteActorMessageHandlerPacket;

typedef struct RouteActorMessageHandlerObject {
    u8 pad_000[0x188];
    u32 flags_188;
    u8 pad_18C[0xC4];
    f32 speed_250;
    u8 pad_254[8];
    GuestPtr path_25C;   /* skies: guest addresses in the retail-layout actor */
    GuestPtr packet_260;
} RouteActorMessageHandlerObject;

typedef struct EffectEntry {
    f32 x;
    f32 y;
    f32 z;
    f32 field_0C;
    f32 field_10;
} EffectEntry;

typedef struct EffectRecord {
    s16 count;
    s16 kind;
    EffectEntry entries[3];
} EffectRecord;

typedef struct RouteTask {
    u8 pad_00[0x19];
    u8 state_19;
    u8 pad_1A[6];
    f32 field_20;
    void *route_24;
} RouteTask;

typedef struct RouteData {
    void *entries_00;
    s32 field_04;
} RouteData;

typedef struct RoutePathTaskNode {
    u8 pad_00[4];
    unsigned int next_04 /* guest address: void * */;
} RoutePathTaskNode;

typedef struct RoutePathTaskModel {
    u8 pad_00[0x14];
    u32 flags_14;
} RoutePathTaskModel;

typedef struct RoutePathTaskScene {
    u8 pad_00[0x10];
    unsigned int model_10 /* guest address: RoutePathTaskModel * */;
    u8 pad_14[0xC];
    unsigned int resource_20 /* guest address: RoutePathTaskNode * */;
} RoutePathTaskScene;

typedef struct RoutePathTaskTask {
    u8 pad_00[0x19];
    u8 state_19;
    u8 pad_1A[6];
    f32 depth_20;
    FieldActor *route_24;
} RoutePathTaskTask;

_Static_assert(__builtin_offsetof(RouteOwner, field_100) == 0x100, "actor texture list slot is retail +0x100");
_Static_assert(__builtin_offsetof(RouteOwner, flags) == 0x188, "actor flags keep retail +0x188");
_Static_assert(__builtin_offsetof(RouteOwner, field_24C) == 0x24C, "actor +0x24C keeps its retail offset");
_Static_assert(__builtin_offsetof(RouteOwner, field_25C) == 0x25C, "actor path slot is retail +0x25C");
_Static_assert(__builtin_offsetof(RouteOwner, field_268) == 0x268, "actor texture table slot is retail +0x268");
_Static_assert(sizeof(RouteOwner) <= 0x270, "the actor payload is 0x270 bytes");
_Static_assert(__builtin_offsetof(RouteActorSetupRouteRouteOwner, field_158) == 0x158 && __builtin_offsetof(RouteActorSetupRouteRouteOwner, flags) == 0x188 &&
                   __builtin_offsetof(RouteActorSetupRouteRouteOwner, field_208) == 0x208 && __builtin_offsetof(RouteActorSetupRouteRouteOwner, field_268) == 0x268,
               "the actor keeps its retail layout");
_Static_assert(__builtin_offsetof(RouteActorMessageHandlerObject, path_25C) == 0x25C &&
                   __builtin_offsetof(RouteActorMessageHandlerObject, packet_260) == 0x260,
               "the actor's path and packet slots keep their retail offsets");
_Static_assert(__builtin_offsetof(RouteTask, state_19) == 0x19, "task state stays at +0x19 (task.h)");
_Static_assert(__builtin_offsetof(RouteTask, field_20) == 0x20, "task priority stays at +0x20 (task.h)");
_Static_assert(__builtin_offsetof(RouteTask, route_24) == 0x28, "task slot 0 is at host +0x28 (task.h)");

extern double __fabs(double);
extern s32 fade_layer_object_shown(FieldActor *route);
extern void *object_command_record_next(void *record, s16 value);
extern void *command_record_find_key(void *record, s16 value);
extern s32 route_points_morph_step(void *object);
extern void route_task_release(RouteTask *);
extern s32 actor_poll_sync_record(FieldActor *route);
extern RoutePathParticlesSpawnTask *route_actor_task_spawn(void *owner, void (*callback)(void *));
extern void rotation_length_vector(Vec3f *dst, Vec3f *rotation, f32 scale);
extern void rotation_turn_fixed_vector(void *destination, void *rotation);
extern void route_path_sample(Vec3f *, Vec3f *, Vec3f *, f32, RouteData *);
extern void route_path_place_objects(void *route, void *path);
extern void route_path_set_steps(void *path, f32 frame);
extern void route_path_fill_rotations(void *path, void *points, s32 count);
extern void route_path_fill_scales(void *path, void *points, s32 count);
extern void *route_path_build_from_curve_record(void *packet, s32 mode);
extern void words_copy_block(void *payload, RoutePathParticlesSpawnObject *object, s32 size);
extern void arena_free_list0_clone(void *resource);
extern void *arena_allocate_counted_flagged_list0(s32 count, s32 size);
extern void *arena_allocate_tracked(u32 size);
extern void route_object_draw_plain_wrapped(FieldActor *);
extern s32 texture_cache_release_list(void *table, s32 force);
extern void texture_cache_register_list(void *resource);
extern s32 game_rand(void);

void route_path_particles_spawn(void *owner, RoutePathParticlesSpawnObject *object);
void route_path_update(RouteOwner *route);
s32 route_actor_setup_route(RouteActorSetupRouteRouteOwner *owner, RoutePacket *packet, int kind_wide);
void route_sequence_match_packet(void *task, void *route);
void route_sequence_snap_points(void *task, void *route);
s32 route_actor_message_handler(RouteActorMessageHandlerObject *object, int kind_wide, int size_wide, RouteActorMessageHandlerPacket *packet);
s32 route_setup_packets_dispatch(void *owner);
void route_path_install_default(void *owner);
void route_path_particle(RouteTask *task);
void route_path_task(RoutePathTaskTask *task);

/* --- 0x800F0D5C: spawn a path object's particles on its timer --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */

/*
 * route_path_particles_spawn: spawn a path object's particles on its timer.
 *
 * Game: when flag 0x10 is set and the timer runs out spawns a base plus random number of
 *   route_path_particle children, up to the free slots, and restarts the timer with its jitter.
 * In: the task, the object.
 * Out: none.
 * Side effects: spawns tasks; writes the object.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void route_path_particles_spawn(void *owner, RoutePathParticlesSpawnObject *object)
{
    s32 slots;
    s32 remaining;
    s16 base;
    RoutePathParticlesSpawnTask *task;

    if (object->flags_188 & 0x10) {
        object->timer_180--;
        if (object->timer_180 <= 0) {
            base = object->base_200;
            remaining = (s32)((f32)object->spread_202 * (3.0517578e-5f * (f32)game_rand()) + (f32)base);
            slots = object->max_206 - object->used_204;
            while (remaining-- > 0 && slots-- > 0) {
                task = route_actor_task_spawn(owner, route_path_particle);
                if (task != 0) {
                    words_copy_block(task->payload_24, object, 0x270);
                    object->used_204++;
                }
            }
            object->timer_180 = object->interval_1FC;
            if (object->jitter_1FE != 0) {
                object->timer_180 = (s32)((f32)object->jitter_1FE * (3.0517578e-5f * (f32)game_rand()) + (f32)object->timer_180);
            }
        }
    }
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x800F0EF4: per-frame route path update --- */

/*
 * Departure from the decomp: the actor
 * (a 0x270-byte payload) keeps its retail layout, so its texture list (+0x100), path
 * (+0x25C) and texture table (+0x268) slots hold guest addresses (guest.h), read
 * through HOST(), and the flags (+0x188) and floats stay at their retail offsets. For
 * flag 2, retail points +0x100 at a stack pair {first word of +0x268's list, old
 * list's count} while route_path_place_objects draws; a guest address cannot name the host stack,
 * so the override puts +0x268's first word (a guest address) into the old list's
 * first word for the call and restores it after: +0x100 keeps naming a list whose
 * two words are the pair retail builds. The game thread is the only reader.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * Does nothing with flag 1. Otherwise flag 4 derives the keyframe deltas
 * (route_path_set_steps) and advances the phase +0x24C by +0x250, wrapping within [-1, 1];
 * flag 8 runs one interpolation step (route_points_morph_step) and clears flag 8 when it is done;
 * flag 2 applies the keyframes (route_path_place_objects) with the substituted texture list.
 */

/* Per-frame route path update (route_path_task): unless flag 1, flag 4 advances
   the phase +0x24C by +0x250 within [-1, 1], flag 8 runs one interpolation
   step, flag 2 applies the keyframes. */
void route_path_update(RouteOwner *route) {
    u32 *path;
    u32 flags = route->flags;

    if ((flags & 1) == 0) {
        path = (u32 *)HOST(route->field_25C);

        if (flags & 4) {
            f32 step;

            route_path_set_steps(path, route->field_24C);
            route->field_24C = route->field_24C + route->field_250;
            step = route->field_250;

            /* Wrap: 0 > step, -1 >= phase -> 1 + step; else 1 <= phase -> -1 + step. */
            if (0.0f > step) {
                if (-1.0f >= route->field_24C) {
                    route->field_24C = 1.0f + step;
                }
            } else if (1.0f <= route->field_24C) {
                route->field_24C = -1.0f + step;
            }
        }

        if (flags & 8) {
            /* Interpolation finished: clear flag 8. */
            if (route_points_morph_step(route) == 0) {
                u32 next = route->flags;

                next ^= 8;
                route->flags = next;
            }
        }

        if (flags & 2) {
            u32 *old = (u32 *)HOST(route->field_100);
            u32 saved = old[0];

            /* Temporarily substitute +0x100's entries while route_path_place_objects runs (see the
               header: retail substitutes a stack pair). */
            old[0] = *(u32 *)HOST(route->field_268);
            route_path_place_objects(route, path);
            old[0] = saved;
        }
    }
}

/* --- 0x800F1010: route actor message kind 8: set up the route --- */

/*
 * Departure from the decomp: the actor (a 0x270-byte payload) keeps its retail layout, so its texture
 * list (+0x100) and texture table (+0x268) slots hold guest addresses (guest.h),
 * read through HOST(); the decomp's 8-byte pointers moved every later field by 4.
 * The packet comes from the object's parameter commands, which are in host order by
 * words (model_data.c), so its bytes and halfwords are declared where a word's
 * conversion puts them.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

/* skies: the packet is in host order by words (model_data.c, the object's parameter
 * commands), so each retail byte sits at offset ^ 3 and each halfword at offset ^ 2
 * within its word; the fields are declared at those host offsets. */

/* Message kind 8 of route_actor_message_handler: applies a 7-word route setup packet
   (flags, counters, floats and a rotated vector at +0x158); returns 1, or 0
   when the size is not 7. The third parameter is the size in words. */
s32 route_actor_setup_route(RouteActorSetupRouteRouteOwner *owner, RoutePacket *packet, int kind_wide) {
    s16 kind = (s16)kind_wide; /* skies: narrowed on entry, as on PowerPC */
    s32 local[3];
    s16 value;

    /* Cleared even when the packet is rejected. */
    owner->flags &= ~0x11;

    if ((u32)kind == 7) {
        owner->flags |= 0x10;

        if (packet->field_03 < 0) {
            /* Flag 1 makes route_path_update skip the route. */
            owner->flags |= 1;
        }

        owner->field_208 = packet->field_03 & 0x7F;

        if (owner->field_208 != 0) {
            if (((s32 *)HOST(owner->field_268))[1] < owner->field_208 + ((s32 *)HOST(owner->field_100))[1]) {
                owner->field_208 = 0;
            }
        }

        owner->field_200 = packet->field_02;
        owner->field_202 = packet->field_01;
        owner->field_206 = packet->field_00;
        value = packet->field_06;
        owner->field_1FC = value;
        owner->field_180 = value;
        owner->field_1FE = packet->field_04;
        owner->field_05C = packet->field_08;
        owner->field_254 = packet->field_0C;
        local[0] = packet->field_12;
        local[1] = packet->field_10;
        local[2] = 0;
        rotation_turn_fixed_vector(owner->field_158, local);
        owner->field_164 = packet->field_14;
        owner->field_258 = packet->field_18;
        return 1;
    }

    return 0;
}

/* --- 0x800F113C: route sequence step: match a kind-3 parameter packet --- */

/*
 * Departure from the decomp: the actor (a 0x270-byte payload) keeps its retail layout, so its
 * field record (+0x1C8), its current packet (+0x260) and its matched-entry slot
 * (+0x264) hold guest addresses (guest.h); the record's parameter list (+0x10,
 * model_data.h) does too. The decomp read the slots as 8-byte pointers and stored
 * the entry's address truncated to a u32; the override stores its guest address.
 * The task's state byte stays at +0x19 (task.h).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header and actor layout).
 *
 * Looks up packet 3 in the record's parameters (command_record_find_key, with more than eight
 * words). When its size fits and the current packet's first word equals its value, it
 * selects the entry (+0x20C = next, +0x264 = the entry); on a match the task goes to
 * state 2 after one interpolation step (from state 0) or arms flag 8 and goes to 3;
 * without one it goes to state 2.
 */

void route_sequence_match_packet(void *task, void *route) {
    s32 matched = 0;
    PacketRecord *record = 0;
    void *data = HOST(*(GuestPtr *)((u8 *)route + 0x1C8));

    if (data != 0) {
        u8 *base = (u8 *)HOST(*(GuestPtr *)((u8 *)data + 0x10));

        if (*(s32 *)base > 8) {
            record = command_record_find_key(base + 0x24, 3);
        }
    }

    if (record != 0) {
        MatchState state;

        state.found = 0;
        state.count = record->count;
        state.value = record->value;

        *(s32 *)((u8 *)route + 0x20C) = state.found;
        *(s32 *)((u8 *)route + 0x264) = state.found;

        if (state.count == (u32)((state.value * 8) + 4) >> 2) {
            void *current = HOST(*(GuestPtr *)((u8 *)route + 0x260));

            if (current != 0 && *(s32 *)current == record->value) {
                *(s32 *)((u8 *)route + 0x20C) = record->next;
                *(GuestPtr *)((u8 *)route + 0x264) = GUEST(&record->value);
                state.found = 1;
            }
        }
        matched = state.found;
    }

    if (matched != 0) {
        if (*(u8 *)((u8 *)task + 0x19) == 0) {
            *(u32 *)((u8 *)route + 0x20C) = 1;
            route_points_morph_step(route);
            *(u8 *)((u8 *)task + 0x19) = 2;
        } else {
            *(u32 *)((u8 *)route + 0x188) |= 8;
            *(s16 *)((u8 *)route + 0x20A) = 2;
            *(u8 *)((u8 *)task + 0x19) = 3;
        }
    } else {
        *(u8 *)((u8 *)task + 0x19) = 2;
    }
}

/* --- 0x800F1264: route sequence step: snap to the kind-2 points, target kind 5 --- */

/*
 * Departure from the decomp: the actor (a 0x270-byte payload) keeps its retail layout,
 * so its field record (+0x1C8), its current point list (+0x260) and its matched-entry
 * slot (+0x264) hold guest addresses (guest.h); the record's parameter list (+0x10,
 * model_data.h) does too. The decomp read the slots as 8-byte pointers and stored the
 * entries' addresses truncated to a u32; the override stores their guest addresses.
 * The task's state byte stays at +0x19 (task.h).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header and actor layout).
 *
 * With a kind-2 packet matching the current point list and a kind-5 packet, copies
 * the kind-2 points into the current list, selects the kind-5 entry and either snaps
 * (task state 0: one interpolation step, then state 1) or arms flag 8 to interpolate
 * (state 3, then 1); otherwise goes to state 1.
 */

/* Sequence step 1 of route_path_task: with a type-2 record matching the current
   point list and a type-5 record, snaps the points to record 2 and targets
   record 5 (snap when the task state is 0, else interpolate, state 3). */
void route_sequence_snap_points(void *task, void *route) {
    s32 matched = 0;
    PacketRecord *record = 0;
    void *data = HOST(*(GuestPtr *)((u8 *)route + 0x1C8));

    if (data != 0) {
        u8 *base = (u8 *)HOST(*(GuestPtr *)((u8 *)data + 0x10));

        if (*(s32 *)base > 8) {
            record = command_record_find_key(base + 0x24, 2);
        }
    }

    if (record != 0) {
        s16 value = record->value;
        s32 found;
        s16 count = record->count;

        *(s32 *)((u8 *)route + 0x264) = *(s32 *)((u8 *)route + 0x20C) = (found = 0);

        /* Record size in words must match its point count. */
        if (count == (u32)((value * 8) + 4) >> 2) {
            void *current = HOST(*(GuestPtr *)((u8 *)route + 0x260));

            if (current != 0 && *(s32 *)current == record->value) {
                *(s32 *)((u8 *)route + 0x20C) = record->next;
                *(GuestPtr *)((u8 *)route + 0x264) = GUEST(&record->value);
                found = 1;
            }
        }
        matched = found;
    }

    data = HOST(*(GuestPtr *)((u8 *)route + 0x1C8));
    record = 0;
    if (data != 0) {
        u8 *base = (u8 *)HOST(*(GuestPtr *)((u8 *)data + 0x10));

        if (*(s32 *)base > 8) {
            record = command_record_find_key(base + 0x24, 5);
        }
    }

    if (matched != 0 && record != 0) {
        u32 *current = (u32 *)HOST(*(GuestPtr *)((u8 *)route + 0x260));
        void *stored = HOST(*(GuestPtr *)((u8 *)route + 0x264));

        /* Copy the type-2 points (x/y pairs) into the current list. */
        words_copy_block(current + 1, (u8 *)stored + 4, *current << 3);
        *(GuestPtr *)((u8 *)route + 0x264) = GUEST(&record->value);

        if (*(u8 *)((u8 *)task + 0x19) == 0) {
            *(u32 *)((u8 *)route + 0x20C) = 1;
            route_points_morph_step(route);
            *(u8 *)((u8 *)task + 0x19) = 1;
        } else {
            /* Flag 8: route_path_update interpolates; +0x20A = state afterwards. */
            *(u32 *)((u8 *)route + 0x188) |= 8;
            *(s16 *)((u8 *)route + 0x20A) = 1;
            *(u8 *)((u8 *)task + 0x19) = 3;
        }
    } else {
        *(u8 *)((u8 *)task + 0x19) = 1;
    }
}

/* --- 0x800F13F0: route actor message handler --- */

/*
 * Departure from the decomp: the actor (a
 * 0x270-byte payload) keeps its retail layout, so its path (+0x25C) and packet
 * (+0x260) slots hold guest addresses (guest.h), as route_path_update, route_path_particle and
 * route_path_task read them. The decomp's 8-byte pointers put the path at host +0x260 and
 * the packet at +0x268, over the actor's texture table: a route set by message never
 * reached the per-frame update, so the opening's clouds kept their default fade.
 * The curve packet of kind 4 is in host order by words (model_data.c, the object's
 * parameter commands): its s16 point count is read at host +2, and route_path_build_from_curve_record gets
 * a copy with the first word's halfwords back in retail order.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

/* route_path_build_from_curve_record reads the curve's {s16 points; s16 keyframes} header as halfwords and
 * the rest as words: it gets a copy whose first word has its halfwords in retail
 * order. */
static void *curve_path(RouteActorMessageHandlerPacket *packet, int size_wide)
{
    s16 size = (s16)size_wide; /* skies: narrowed on entry, as on PowerPC */
    u32 copy[0x8000 / 4];
    u32 bytes = (u32)size * 4;
    u32 first;

    if (bytes > sizeof(copy)) {
        return 0;
    }
    words_copy_block(copy, packet, bytes);
    first = copy[0];
    copy[0] = first >> 16 | first << 16;
    return route_path_build_from_curve_record(copy, 1);
}

s32 route_actor_message_handler(RouteActorMessageHandlerObject *object, int kind_wide, int size_wide, RouteActorMessageHandlerPacket *packet)
{
    s16 kind = (s16)kind_wide; s16 size = (s16)size_wide; /* skies: narrowed on entry, as on PowerPC */
    s32 result;
    s32 ret;
    s32 count;
    s32 words;
    void *block;
    u32 bytes;

    switch (kind) {
    case 1:
        /* Retail leaves ret unassigned: kind 1 returns whatever r3 holds (the object). */
        break;
    case 4:
        /* skies: the payload is in host order by words (model_data.c), so the s16
         * at retail +0 is the host halfword at +2. */
        count = ((RouteActorMessageHandlerHeader *)((u8 *)packet + 2))->count_00;
        count = (count - 1) * 0x14 + 0x18;
        count /= 4;
        if (count != size) {
            result = 0;
        } else {
            if (object->path_25C != 0) {
                arena_free_list0_clone(HOST(object->path_25C));
                object->path_25C = 0;
            }
            object->path_25C = GUEST(curve_path(packet, size));
            result = 1;
        }
        ret = result;
        break;
    case 5:
        result = 0;
        bytes = packet->count_00 * 8 + 4;
        if (size == bytes / 4 && object->path_25C != 0) {
            route_path_fill_scales(HOST(object->path_25C), packet->data_04, packet->count_00);
            result = 1;
            block = arena_allocate_tracked(bytes);
            if (block != 0) {
                if (object->packet_260 != 0) {
                    arena_free_list0_clone(HOST(object->packet_260));
                }
                object->packet_260 = GUEST(block);
                words_copy_block(block, packet, bytes);
            }
        }
        ret = result;
        break;
    case 6:
        count = packet->count_00;
        words = count * 8 + 4;
        words /= 4;
        if (words == size && object->path_25C != 0) {
            route_path_fill_rotations(HOST(object->path_25C), packet->data_04, count);
        }
        ret = 0;
        break;
    case 7:
        if (size >= 1) {
            object->speed_250 = *(f32 *)packet;
            object->flags_188 |= 4;
            ret = 1;
        } else {
            ret = 0;
        }
        break;
    case 8:
        ret = ((s32 (*)(RouteActorMessageHandlerObject *, RouteActorMessageHandlerPacket *, s16))route_actor_setup_route)(object, packet, size);
        break;
    default:
        ret = 0;
        break;
    }
    return ret;
}

/* --- 0x800F1598: dispatch a route's setup packets --- */

/*
 * Departure from the decomp: the
 * actor (a 0x270-byte payload) keeps its retail layout, so its field record slot
 * (+0x1C8) is a guest address (guest.h), and so is the record's parameter list
 * (+0x10, model_data.h), read through HOST() instead of as 8-byte pointers.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * Walks the packets at +0x24 of the record's parameters (more than eight words) and
 * hands every kind except 0, 2 and 3 to route_actor_message_handler; stops at kind 0, at the end or
 * on a 0 result, and returns the last result.
 */

/* Walks the route's setup records and dispatches every type except 0/2/3 to
   route_actor_message_handler; stops at type 0, at the end or on a 0 result. Returns the
   last result. */
s32 route_setup_packets_dispatch(void *owner) {
    s32 remaining;
    s8 *record;
    s32 result = 0;
    void *data = HOST(*(GuestPtr *)((s8 *)owner + 0x1C8));

    if (data != 0) {
        s8 *base = (s8 *)HOST(*(GuestPtr *)((s8 *)data + 0x10));

        if (*(s32 *)base > 8) {
            remaining = *(s32 *)base - 8;
            record = base + 0x24;

            for (;;) {
                s16 type = *(s16 *)(record + 2);

                if (type == 0) {
                    break;
                }

                {
                    s16 value = *(s16 *)record;

                    /* Types 2 and 3 are consumed later (route_sequence_snap_points). */
                    if (type != 2 && type != 3) {
                        result = ((s32 (*)(void *, s16, s16, void *))route_actor_message_handler)(owner, type, value, record + 4);
                    }

                    record = object_command_record_next(record, (s16)remaining);
                    remaining -= value + 1;
                }

                if (remaining <= 0) {
                    break;
                }

                if (result == 0) {
                    break;
                }
            }
        }
    }

    return result;
}

/* --- 0x800F1644: install a default straight route path --- */

/*
 * Departure from the decomp: the actor (a 0x270-byte payload) keeps its retail layout, so its path slot
 * (+0x25C) holds a guest address (guest.h): the old path is freed through HOST() and
 * the new one stored with GUEST(), where the decomp wrote 8 bytes over +0x25C/+0x260.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (actor layout).
 *
 * Builds a three-point path along the actor's heading (rotation +0x44, ten units
 * apart) in a temporary kind-5 packet, replaces the actor's path with the one
 * route_path_build_from_curve_record makes from it, and frees the packet.
 */

/* rotation_length_vector's second parameter is really `const s32 rotation[3]` (the
   owner's rotation angles at +0x44); it is declared `Vec3 *` here. */

/* Builds a default 3-point straight path along the route's heading
   (rotation +0x44, 10 units apart) and installs it at +0x25C through
   route_path_build_from_curve_record. */
void route_path_install_default(void *owner) {
    Vec3f direction;
    EffectRecord *record = arena_allocate_counted_flagged_list0(1, 0x40);

    if (record != 0) {
        rotation_length_vector(&direction, (Vec3f *)((u8 *)owner + 0x44), 10.0f);

        record->kind = 5;
        record->count = 3;

        {
            EffectEntry *entry = record->entries;
            s32 i = 0;
            do {
            entry->x = direction.x * (f32)i;
            entry->y = direction.y * (f32)i;
            entry->z = direction.z * (f32)i;
            entry->field_0C = 1.0f;
            entry->field_10 = 0.0f;
                entry++;
                i++;
            } while (i < 3);
        }

        /* Size check as in route_actor_message_handler; always true for count 3. */
        if ((((record->count - 1) * 0x14) + 0x18) / 4 == 0x10) {
            void *existing = HOST(*(GuestPtr *)((u8 *)owner + 0x25C));

            if (existing != 0) {
                arena_free_list0_clone(existing);
                *(GuestPtr *)((u8 *)owner + 0x25C) = 0;
            }

            *(GuestPtr *)((u8 *)owner + 0x25C) = GUEST(route_path_build_from_curve_record(record, 1));
        }

        arena_free_list0_clone(record);
    }
}

/* --- 0x800F1780: route path particle --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Departure from the decomp: the particle and
 * its owner (0x270-byte actor payloads) keep their retail layout, so the texture list
 * (+0x100), path (+0x25C) and texture table (+0x268) slots hold guest addresses
 * (guest.h), read through HOST(), the model (+0xE4), animation (+0xE8) and record
 * (+0x1C8) slots are cleared as 4-byte words, and the scalars after +0x100 stay at
 * their retail offsets. For flag 2, retail points +0x100 at a stack pair {entry
 * +0x208 of +0x268's list, old list's count} while route_object_draw_plain_wrapped draws; a guest address
 * cannot name the host stack, so the override puts that entry's guest address into
 * the old list's first word for the call and restores it after: +0x100 keeps naming
 * a list whose two words are the pair retail builds. The task's parent (+0x08) and
 * slot 0 (host +0x28) are where the host header (task.h) has them.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header and actor layout).
 *
 * Ends when the parent is being killed. State 0 randomises the speed and spread,
 * starts the phase at the path's start or end and sets the priority. State 1, while
 * the owner's flag 2 is set, places the particle on the owner's path (route_path_sample),
 * moves it and draws it with texture +0x208; it advances the phase and goes to state
 * 2 past the path's end. State 2 decrements the owner's count; then it clears its
 * slots and destroys the task. The path's keyframe count follows a host pointer in
 * route_path_build_from_curve_record's host header (src/engine/graphics/fn_801DF450.c), not at retail's +4.
 */

/* The owner's path (+0x25C) is the host object route_path_build_from_curve_record builds: a host pointer to
 * its keyframes, then their count, which retail has at +4. Reading +4 on the host
 * read the high half of that pointer, so a particle's lifetime followed where the
 * heap was mapped. */

/*
 * route_path_particle: one particle travelling along its owner object's route path.
 *
 * Game: particles that stream along an object's path in a scene (which scenes is not
 *   recorded).
 * In: task (the particle's actor payload; its owner's path +0x25C, flags, count and texture
 *   table +0x268).
 * Out: nothing.
 * Side effects: randomises its speed and spread, places and draws itself on the owner's
 *   path (route_path_sample, route_object_draw_plain_wrapped), decrements the owner's count at the end and destroys
 *   its task.
 * Confirmed: hashing MEM1 per frame found its lifetimes following ASLR: it took the path's
 *   keyframe count from the high half of a host pointer (the development notes, "Find a
 *   nondeterminism by bisecting state").
 */
void route_path_particle(RouteTask *task) {
    FieldActor *route = task->route_24;
    RouteTask *parent = *(RouteTask **)((u8 *)task + 8);
    FieldActor *owner;
    RouteData *path;
    if ((*(u8 *)((u8 *)parent + 0x18) & 0x40) == 0) {
        owner = parent->route_24;
        path = (RouteData *)HOST(owner->slots_25C);
    } else
        task->state_19 = 0xFF;
    switch (task->state_19) {
    case 0: {
        f32 step;
        f32 frame;
        if (0.0f != route->progress_254)
            route->velocity.x += route->progress_254 * (3.0517578e-5f * game_rand());
        step = route->velocity.x;
        if (0.001f > (f32)__fabs(step))
            step = 0.1f;
        route->fade_in_rate_250 = step;
        frame = 0.0f;
        if (0.0f > route->fade_in_rate_250)
            frame = (f32)path->field_04 - 1.0f;
        route->speed_24C = frame;
        if (0.0f != route->height_164 || 0.0f != route->scale_258) {
            route->height_164 += route->scale_258 * (3.0517578e-5f * game_rand());
            if (4.0f > 8.0f * (3.0517578e-5f * game_rand()))
                route->height_164 = -route->height_164;
            route->velocity.x = route->direction_x * route->height_164;
            route->velocity.y = route->direction_y * route->height_164;
            route->velocity.z = route->direction_z * route->height_164;
        } else
            route->velocity.x = route->velocity.y = route->velocity.z = 0.0f;
        task->field_20 = -200.0f;
        task->state_19 = 1;
        break;
    }
    case 1:
        if (owner->mode_188 & 2) {
            u32 *old;
            u32 saved;
            route_path_sample(&route->offset, (Vec3f *)((u8 *)route + 0x50),
                        (Vec3f *)((u8 *)route + 0x1C), route->speed_24C, path);
            route->offset.x += route->velocity.x;
            route->offset.y += route->velocity.y;
            route->offset.z += route->velocity.z;
            /* Substitute +0x100's entries while route_object_draw_plain_wrapped runs (see the header:
               retail substitutes a stack pair). */
            old = (u32 *)HOST(route->resource_100);
            saved = old[0];
            old[0] = *(u32 *)HOST(route->draw_268) + route->scroll_u * 12;
            route_object_draw_plain_wrapped(route);
            old[0] = saved;
        }
        route->speed_24C += route->fade_in_rate_250;
        if (0.0f > route->fade_in_rate_250) {
            if (0.0f > route->speed_24C)
                task->state_19 = 2;
        } else if (((f32)path->field_04 - 1.0f) < route->speed_24C)
            task->state_19 = 2;
        break;
    case 2:
        owner->sound_a--;
    default:
        route->resource_100 = 0;
        *(GuestPtr *)((u8 *)route + 0xE4) = 0;
        *(GuestPtr *)((u8 *)route + 0xE8) = 0;
        *(GuestPtr *)((u8 *)route + 0x1C8) = 0;
        route->slots_25C = 0;
        route_task_release(task);
        break;
    case 0xFE:
        break;
    }
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x800F1AD8: task of an object that follows a route path --- */

static inline void step_sequence(RoutePathTaskTask *task, FieldActor *route)
{
    switch (actor_poll_sync_record(route)) {
    case 0:
        break;
    case 1:
        route_sequence_snap_points(task, route);
        break;
    case 2:
        route_sequence_match_packet(task, route);
        break;
    }
}

/*
 * route_path_task: task of an object that follows a route path.
 *
 * Game: registers its textures, runs its set-up commands and sync record, installs the default
 *   path when none was given, then each frame updates the path and spawns its particles; state 4
 *   runs on until the path flag clears.
 * In: the task record (state byte +0x19; its object at +0x24).
 * Out: none.
 * Side effects: writes the task and its object; releases them at the end.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void route_path_task(RoutePathTaskTask *task)
{
    FieldActor *route = task->route_24;
    void *resource;

    if (fade_layer_object_shown(route) != 0) {
        route->mode_188 |= 2;
    } else {
        route->mode_188 &= ~2U;
    }
    switch (task->state_19) {
    case 0:
        resource = ((RoutePathTaskNode *)skies_host_address(((RoutePathTaskScene *)skies_host_address(route->input))->resource_20));
        if (resource != 0) {
            if (((RoutePathTaskNode *)resource)->next_04 == 0) {
                resource = ((void *)skies_host_address(route->resource_100));
            }
        } else {
            resource = ((void *)skies_host_address(route->resource_100));
        }
        route->draw_268 = skies_guest_address(resource);
        if (resource != 0) {
            texture_cache_register_list(resource);
        }
        route->enabled_16C = 1;
        route->phase_16E = 1;
        route->fade_in_rate_250 = 0.0f;
        route->progress_254 = 0.0f;
        route->speed_24C = 0.0f;
        route->slots_25C = 0;
        route->parent_payload_260 = 0;
        route_setup_packets_dispatch(route);
        step_sequence(task, route);
        if (task->state_19 == 0) {
            if (route->slots_25C != 0) {
                task->state_19 = 1;
            } else {
                route_path_install_default(route);
                task->state_19 = (route->slots_25C != 0) ? 1 : 5;
            }
        }
        task->depth_20 = -200.0f;
        ((RoutePathTaskModel *)skies_host_address(((RoutePathTaskScene *)skies_host_address(route->input))->model_10))->flags_14 |= 1;
        break;
    case 1:
        route_path_update(route);
        route_path_particles_spawn(task, route);
        step_sequence(task, route);
        break;
    case 2:
        step_sequence(task, route);
        route->mode_188 &= ~2U;
        break;
    case 3:
        task->state_19 = 4;
    case 4:
        route_path_update(route);
        if ((route->mode_188 & 8) == 0) {
            task->state_19 = route->scroll_v;
        }
        if (task->state_19 != 2) {
            route_path_particles_spawn(task, route);
        }
        break;
    case 5:
    case 0xFE:
        break;
    default:
        if (route->draw_268 != 0) {
            texture_cache_release_list(((void *)skies_host_address(route->draw_268)), 0);
        }
        if (route->slots_25C != 0) {
            arena_free_list0_clone(((void *)skies_host_address(route->slots_25C)));
        }
        if (route->parent_payload_260 != 0) {
            arena_free_list0_clone(((void *)skies_host_address(route->parent_payload_260)));
        }
        route_task_release(task);
        break;
    }
}
