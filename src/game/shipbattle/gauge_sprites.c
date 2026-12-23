/*
 * gauge_sprites: sprite groups of the ship battle's panels, and the status gauge's values..
 */

#include "guest.h"
#include "task.h"
#include "sprite.h"

typedef float f32;
typedef unsigned int u32;

typedef struct ShipDrawSpriteGroupContextF8Arg {
    void *list;
    f32 field04;
    f32 field08;
    u32 flags;
    u32 mode;
    f32 field14;
    f32 field18;
} ShipDrawSpriteGroupContextF8Arg;

typedef struct ShipDrawSpriteGroupContextF8Holder {
    int field00; /* the record count */
    GuestPtr field04; /* the records */
} ShipDrawSpriteGroupContextF8Holder;

typedef struct ShipDrawSpriteGroupContextF8Draw {
    unsigned char pad00[0x20];
    GuestPtr field20;
} ShipDrawSpriteGroupContextF8Draw;

typedef struct ShipGaugeGroupReleaseResourcesOwner {
    unsigned char pad00[4];
    GuestPtr field04; /* ShipDrawSpriteGroupContextF8Draw[] */
} ShipGaugeGroupReleaseResourcesOwner;

_Static_assert(__builtin_offsetof(ShipDrawSpriteGroupContextF8Holder, field04) == 0x04, "the model file's records word is +0x04 (model_data.h)");
_Static_assert(__builtin_offsetof(ShipDrawSpriteGroupContextF8Draw, field20) == 0x20, "a record's texture list is +0x20 (model_data.h)");
_Static_assert(__builtin_offsetof(ShipGaugeGroupReleaseResourcesOwner, field04) == 0x04, "the model file's records word is +0x04 (model_data.h)");

extern unsigned char ship_hud_archive_name[];
extern ShipGaugeGroupReleaseResourcesOwner *ship_hud_model4;
extern ShipGaugeGroupReleaseResourcesOwner *ship_hud_model5;
extern ShipGaugeGroupReleaseResourcesOwner *ship_hud_model6;
extern void *ship_hud_sprites0;
extern void *ship_hud_sprites1;
extern void *ship_hud_sprites2;
extern void *ship_hud_sprites3;
extern void *ship_hud_archive;
extern char *ship_status_gauge;
extern void *task_layer4;

extern void ship_status_gauge_init_payload(void);
extern void ship_status_gauge_task(void *root);
extern void ship_fade_overlay_request_shutdown(void);
extern void ship_fade_overlay_create_task(void);
extern void ship_command_wheel_request_shutdown(void);
extern void ship_command_wheel_create_task(void);
extern void ship_battle_list_request_shutdown(void);
extern void ship_battle_list_create_task(void);
extern void ship_name_caption_request_shutdown(void);
extern void ship_name_caption_create_task(void);
extern void ship_party_panel_request_shutdown(void);
extern void ship_party_panel_create(void);
extern void ship_rank_panel_request_finish(void);
extern void ship_rank_panel_create_task(void);
extern void ship_grid_panel_request_finish(void);
extern void ship_grid_panel_create_task(void);
extern void ship_third_panel_request_finish(void);
extern void ship_third_panel_create_task(void);
extern void ship_menu_panel_request_finish(void);
extern void ship_menu_panel_create_task(void);
extern void sprite_group_emit_to_ring_logo(void *, u32, u32, f32, f32, f32, f32, f32, f32, void *);
extern void sprite_file_release_table(void *);
extern void sprite_file_index(void *, void *);
extern ShipGaugeGroupReleaseResourcesOwner *model_load_register_textures(void *);
extern void words_copy_block(void *, void *, int);
extern void *arena_allocate_or_move_list0(void *, int);
extern void arena_free_list0_clone(void *);
extern void *arena_allocate_tracked(int);
extern int archive_total_size(void *);
extern int archive_member_size(void *, int);
extern void *archive_member_data(void *, int);
extern void *archive_load_whole(void *);
extern SkiesTask *task_set_task(void *parent, void (*callback)(void *));
extern void texture_cache_release_list(void *, int);
extern void texture_cache_register_list(void *);

void ship_draw_sprite_group_context_f8(ShipDrawSpriteGroupContextF8Arg *arg);
void ship_draw_sprite_group_context_f4(ShipDrawSpriteGroupContextF8Arg *arg);
void ship_draw_sprite_group_context_f0(ShipDrawSpriteGroupContextF8Arg *arg);
void ship_hud_tasks_shutdown(void);
void ship_hud_tasks_create(void);
void ship_gauge_group_release_resources(void);
void ship_gauge_group_load_resources(void);
void *ship_status_gauge_get_mode(void);
void ship_status_gauge_start_animation(void);
void ship_status_gauge_set_target(int target_value);
void ship_status_gauge_set_current(int current_value);
void ship_status_gauge_set_maximum(int maximum);
void ship_status_gauge_set_mode(int mode);
void ship_status_hud_set_state(int state_value);
void ship_status_hud_set_hide(int hide);
void ship_status_gauge_request_shutdown(void);
void ship_status_gauge_create_task(void);

/* --- 0x8012A900: draw a sprite group with the ship_hud_model6 context --- */

/*
 * Departure from the decomp: the model file ship_hud_model6 (ship_gauge_group_load_resources) keeps
 * its retail layout with guest addresses (model_data.h), so its records word (+0x04)
 * and the first record's texture list (+0x20) are read through HOST(); the decomp's
 * views read 8 bytes at host +0x08 and +0x20.
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * Draws the record's list through sprite_group_emit_to_ring_logo at scale 1.0 with the record's
 * position, flags, mode and two values, and the model file's texture list.
 */

/* A model file's header (model_data.h): the records at +0x04. */

/* A model file's first record (model_data.h): the texture list at +0x20. */

/*
 * ship_draw_sprite_group_context_f8: draw a sprite group with the ship_hud_model6 context.
 *
 * Game: forwards the request to sprite_group_emit_to_ring_logo.
 * In: the request.
 * Out: none.
 * Side effects: draws.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_draw_sprite_group_context_f8(ShipDrawSpriteGroupContextF8Arg *arg) {
    f32 zero = 1.0f;
    ShipDrawSpriteGroupContextF8Draw *draw = HOST((*(ShipDrawSpriteGroupContextF8Holder * *)&ship_hud_model6)->field04);

    sprite_group_emit_to_ring_logo(arg->list, arg->flags, arg->mode, zero, zero, arg->field04,
                arg->field08, arg->field14, arg->field18, HOST(draw->field20));
}

/* --- 0x8012A954: draw a sprite group with the ship_hud_model5 context --- */

/*
 * Departure from the decomp: the model file ship_hud_model5 (ship_gauge_group_load_resources) keeps
 * its retail layout with guest addresses (model_data.h), so its records word (+0x04)
 * and the first record's texture list (+0x20) are read through HOST(); the decomp's
 * views read 8 bytes at host +0x08 and +0x20.
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * Draws the record's list through sprite_group_emit_to_ring_logo at scale 1.0 with the record's
 * position, flags, mode and two values, and the model file's texture list.
 */

/* A model file's header (model_data.h): the records at +0x04. */

/* A model file's first record (model_data.h): the texture list at +0x20. */

/* skies: how far up the ship's panel is drawn, while it is (ship_results_panel_task); else 0. */
f32 skies_ship_panel_lift;

/* Draws a sprite group through sprite_group_emit_to_ring_logo with the ship_hud_model5 draw
   context; the record's floats are depth, angle, rgb and alpha. */
/*
 * ship_draw_sprite_group_context_f4: draw a sprite group with the ship_hud_model5 context.
 *
 * Game: forwards the request to sprite_group_emit_to_ring_logo.
 * In: the request.
 * Out: none.
 * Side effects: draws.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_draw_sprite_group_context_f4(ShipDrawSpriteGroupContextF8Arg *arg) {
    f32 zero = 1.0f; /* 1.0f: both scales */
    ShipDrawSpriteGroupContextF8Draw *draw = HOST((*(ShipDrawSpriteGroupContextF8Holder * *)&ship_hud_model5)->field04);
    SpriteGroup *group = arg->list;

    /* skies: --battle-buttons raises the menu's ship panel (ship_results_panel_task). */
    if (skies_ship_panel_lift != 0.0f && group != 0) {
        group->origin_y_18 -= skies_ship_panel_lift;
    }
    sprite_group_emit_to_ring_logo(arg->list, arg->flags, arg->mode, zero, zero, arg->field04,
                arg->field08, arg->field14, arg->field18, HOST(draw->field20));
    if (skies_ship_panel_lift != 0.0f && group != 0) {
        group->origin_y_18 += skies_ship_panel_lift;
    }
}

/* --- 0x8012A9A8: draw a sprite group with the ship_hud_model4 context --- */

/*
 * Departure from the decomp: the model file ship_hud_model4 (ship_gauge_group_load_resources) keeps
 * its retail layout with guest addresses (model_data.h), so its records word (+0x04)
 * and the first record's texture list (+0x20) are read through HOST(); the decomp's
 * views read 8 bytes at host +0x08 and +0x20.
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * Draws the record's list through sprite_group_emit_to_ring_logo at scale 1.0 with the record's
 * position, flags, mode and two values, and the model file's texture list.
 */

/* A model file's header (model_data.h): the records at +0x04. */

/* A model file's first record (model_data.h): the texture list at +0x20. */

/*
 * ship_draw_sprite_group_context_f0: draw a sprite group with the ship_hud_model4 context.
 *
 * Game: forwards the request to sprite_group_emit_to_ring_logo.
 * In: the request.
 * Out: none.
 * Side effects: draws.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_draw_sprite_group_context_f0(ShipDrawSpriteGroupContextF8Arg *arg) {
    f32 zero = 1.0f; /* 1.0f: both scales */
    ShipDrawSpriteGroupContextF8Draw *draw = HOST((*(ShipDrawSpriteGroupContextF8Holder * *)&ship_hud_model4)->field04);

    sprite_group_emit_to_ring_logo(arg->list, arg->flags, arg->mode, zero, zero, arg->field04,
                arg->field08, arg->field14, arg->field18, HOST(draw->field20));
}

/* --- 0x8012A9FC: ask the ship battle HUD tasks to shut down --- */

/*
 * ship_hud_tasks_shutdown: ask the ship battle HUD tasks to shut down.
 *
 * Game: ten calls each write state 2 to one task and the last releases the resources.
 * In: none.
 * Out: none.
 * Side effects: writes the tasks.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_hud_tasks_shutdown(void) {
    ship_fade_overlay_request_shutdown();
    ship_menu_panel_request_finish();
    ship_third_panel_request_finish();
    ship_grid_panel_request_finish();
    ship_rank_panel_request_finish();
    ship_party_panel_request_shutdown();
    ship_name_caption_request_shutdown();
    ship_battle_list_request_shutdown();
    ship_command_wheel_request_shutdown();
    ship_status_gauge_request_shutdown();
    ship_gauge_group_release_resources();
}

/* --- 0x8012AA44: create the ship battle HUD tasks --- */

/*
 * ship_hud_tasks_create: create the ship battle HUD tasks.
 *
 * Game: loads the archive resources and creates the ten tasks ship_hud_tasks_shutdown shuts down.
 * In: none.
 * Out: none.
 * Side effects: creates tasks.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_hud_tasks_create(void) {
    ship_gauge_group_load_resources();
    ship_status_gauge_create_task();
    ship_command_wheel_create_task();
    ship_battle_list_create_task();
    ship_name_caption_create_task();
    ship_party_panel_create();
    ship_rank_panel_create_task();
    ship_grid_panel_create_task();
    ship_third_panel_create_task();
    ship_menu_panel_create_task();
    ship_fade_overlay_create_task();
}

/* --- 0x8012AA8C: release the resources of the ship_hud_tasks_create task group --- */

#define SHIP_GAUGE_GROUP_RELEASE_RESOURCES_MODEL_TEXTURES(model) HOST(((ShipDrawSpriteGroupContextF8Draw *)HOST((model)->field04))->field20)

/*
 * Departure from the decomp: the model files ship_hud_model4, ship_hud_model5 and ship_hud_model6
 * (ship_gauge_group_load_resources) keep their retail layout with guest addresses (model_data.h), so their
 * records word (+0x04) and the first record's texture list (+0x20) are read through
 * HOST(); the decomp's view read 8 bytes at host +0x08 and +0x20.
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * Releases the four sprite resources (sprite_file_release_table); for each of the three model files
 * releases its first record's textures (texture_cache_release_list, mode 1), frees the file and clears
 * its global; then frees and clears the archive ship_hud_archive.
 */

/* A model file's first record (model_data.h): the texture list at +0x20. */

/* A model file's header (model_data.h): the records at +0x04. */

/* The texture list of a model file's first record. */

void ship_gauge_group_release_resources(void) {
    if (ship_hud_sprites0 != 0) {
        sprite_file_release_table(ship_hud_sprites0);
    }
    if (ship_hud_sprites1 != 0) {
        sprite_file_release_table(ship_hud_sprites1);
    }
    if (ship_hud_sprites2 != 0) {
        sprite_file_release_table(ship_hud_sprites2);
    }
    if (ship_hud_sprites3 != 0) {
        sprite_file_release_table(ship_hud_sprites3);
    }
    if (ship_hud_model4 != 0) {
        texture_cache_release_list(SHIP_GAUGE_GROUP_RELEASE_RESOURCES_MODEL_TEXTURES(ship_hud_model4), 1);
        arena_free_list0_clone(ship_hud_model4);
        ship_hud_model4 = 0;
    }
    if (ship_hud_model5 != 0) {
        texture_cache_release_list(SHIP_GAUGE_GROUP_RELEASE_RESOURCES_MODEL_TEXTURES(ship_hud_model5), 1);
        arena_free_list0_clone(ship_hud_model5);
        ship_hud_model5 = 0;
    }
    if (ship_hud_model6 != 0) {
        texture_cache_release_list(SHIP_GAUGE_GROUP_RELEASE_RESOURCES_MODEL_TEXTURES(ship_hud_model6), 1);
        arena_free_list0_clone(ship_hud_model6);
        ship_hud_model6 = 0;
    }
    if (ship_hud_archive != 0) {
        arena_free_list0_clone(ship_hud_archive);
        ship_hud_archive = 0;
    }
}

/* --- 0x8012AB84: load the resources of the ship_hud_tasks_create task group --- */

#define SHIP_GAUGE_GROUP_LOAD_RESOURCES_MODEL_TEXTURES(model) HOST(((ShipDrawSpriteGroupContextF8Draw *)HOST((model)->field04))->field20)

/*
 * Departure from the decomp: the
 * model files ship_hud_model6, ship_hud_model5 and ship_hud_model4 (model_load_register_textures) keep their
 * retail layout with guest addresses (model_data.h), so their records word (+0x04) and
 * the first record's texture list (+0x20) are read through HOST(); the decomp's view
 * read 8 bytes at host +0x08 and +0x20. The allocator arena_allocate_tracked returns a pointer,
 * where the decomp declared it `int`, and archive entries 0-3 are passed as pointers,
 * where the decomp cast them through an int, truncating both.
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * Opens the archive ship_hud_archive_name (ship_hud_archive) and, for entries 6, 5 and 4 in turn,
 * copies the entry into a new block, shrinks the archive by the sizes taken so far,
 * registers and relocates the copy as a model file (ship_hud_model6, ship_hud_model5,
 * ship_hud_model4) and registers its first record's textures; then indexes entries 0-3
 * into four new 0x14-byte sprite resources (ship_hud_sprites0 .. ship_hud_sprites3).
 */

/* A model file's first record (model_data.h): the texture list at +0x20. */

/* A model file's header (model_data.h): the records at +0x04. */

/* The texture list of a model file's first record. */

void ship_gauge_group_load_resources(void) {
    int size;
    int end;
    int consumed;
    void *data;
    void *source;
    void *source0;

    ship_hud_archive = archive_load_whole(ship_hud_archive_name);

    size = archive_member_size(ship_hud_archive, 6);
    end = archive_total_size(ship_hud_archive);
    data = arena_allocate_tracked(size);
    source = archive_member_data(ship_hud_archive, 6);
    words_copy_block(data, source, size);
    ship_hud_archive = arena_allocate_or_move_list0(ship_hud_archive, end - size);
    ship_hud_model6 = model_load_register_textures(data);
    texture_cache_register_list(SHIP_GAUGE_GROUP_LOAD_RESOURCES_MODEL_TEXTURES(ship_hud_model6));

    consumed = size;
    size = archive_member_size(ship_hud_archive, 5);
    end = archive_total_size(ship_hud_archive) - consumed;
    data = arena_allocate_tracked(size);
    words_copy_block(data, archive_member_data(ship_hud_archive, 5), size);
    ship_hud_archive = arena_allocate_or_move_list0(ship_hud_archive, end - size);
    consumed += size;
    ship_hud_model5 = model_load_register_textures(data);
    texture_cache_register_list(SHIP_GAUGE_GROUP_LOAD_RESOURCES_MODEL_TEXTURES(ship_hud_model5));

    size = archive_member_size(ship_hud_archive, 4);
    end = archive_total_size(ship_hud_archive) - consumed;
    data = arena_allocate_tracked(size);
    words_copy_block(data, archive_member_data(ship_hud_archive, 4), size);
    ship_hud_archive = arena_allocate_or_move_list0(ship_hud_archive, end - size);
    ship_hud_model4 = model_load_register_textures(data);
    texture_cache_register_list(SHIP_GAUGE_GROUP_LOAD_RESOURCES_MODEL_TEXTURES(ship_hud_model4));

    ship_hud_sprites0 = arena_allocate_tracked(0x14);
    source0 = archive_member_data(ship_hud_archive, 0);
    sprite_file_index(ship_hud_sprites0, source0);
    ship_hud_sprites1 = arena_allocate_tracked(0x14);
    sprite_file_index(ship_hud_sprites1, archive_member_data(ship_hud_archive, 1));
    ship_hud_sprites2 = arena_allocate_tracked(0x14);
    sprite_file_index(ship_hud_sprites2, archive_member_data(ship_hud_archive, 2));
    ship_hud_sprites3 = arena_allocate_tracked(0x14);
    sprite_file_index(ship_hud_sprites3, archive_member_data(ship_hud_archive, 3));
}

/* --- 0x8012ADB4: read the status gauge mode --- */

/*
 * Departure from the decomp: the gauge
 * task's slot 0 (its payload) is at host +0x28, as the host header (task.h) has it,
 * where the decomp reads retail +0x24. The mode at payload +0x14 is an s32 word
 * (ship_status_gauge_start_animation, ship_status_gauge_animate_bar); the decomp reads it as `void *`, which on the host
 * would take the phase word at +0x18 with it, so it is read as an int and widened.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009 (task header).
 *
 * See the comment above the function.
 */

/* Returns the status gauge mode (ship_status_gauge record +0x14); 0 once
   ship_status_gauge_animate_bar has finished animating. */
void *ship_status_gauge_get_mode(void) {
    void *inner = ((SkiesTask *)ship_status_gauge)->slots[0];
    return (void *)(__INTPTR_TYPE__)*(int *)((char *)inner + 0x14);
}

/* --- 0x8012ADC4: start the status gauge animation --- */

/*
 * Departure from the decomp: the
 * gauge task's slot 0 (its payload) is at host +0x28, as the host header (task.h) has
 * it, where the decomp reads retail +0x24.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009 (task header).
 *
 * See the comment above the function.
 */

/* Starts the status gauge animation: mode 1, phase 0. */
void ship_status_gauge_start_animation(void) {
    *(int *)((char *)((SkiesTask *)ship_status_gauge)->slots[0] + 0x14) = 1;
    *(int *)((char *)((SkiesTask *)ship_status_gauge)->slots[0] + 0x18) = 0;
}

/* --- 0x8012ADE8: set the status gauge target --- */

/*
 * Departure from the decomp: the gauge
 * task's slot 0 (its payload) is at host +0x28, as the host header (task.h) has it,
 * where the decomp reads retail +0x24.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009 (task header).
 *
 * See the comment above the function.
 */

/* Sets the status gauge target (+0x2C) to value, capped at 99. */
void ship_status_gauge_set_target(int target_value) {
    if (target_value > 99) {
        target_value = 99;
    }
    *(float *)((char *)((SkiesTask *)ship_status_gauge)->slots[0] + 0x2C) = target_value;
}

/* --- 0x8012AE28: set the status gauge current value --- */

/*
 * Departure from the decomp: the
 * gauge task's slot 0 (its payload) is at host +0x28, as the host header (task.h) has
 * it, where the decomp reads retail +0x24.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009 (task header).
 *
 * See the comment above the function.
 */

/* Sets the status gauge current value (+0x28), capped at 99. */
void ship_status_gauge_set_current(int current_value) {
    if (current_value > 99) {
        current_value = 99;
    }
    *(float *)((char *)((SkiesTask *)ship_status_gauge)->slots[0] + 0x28) = current_value;
}

/* --- 0x8012AE68: set the status gauge maximum --- */

/*
 * Departure from the decomp: the gauge
 * task's slot 0 (its payload) is at host +0x28, as the host header (task.h) has it,
 * where the decomp reads retail +0x24.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009 (task header).
 *
 * See the comment above the function.
 */

/* Sets the status gauge maximum (+0x24), capped at 99. */
void ship_status_gauge_set_maximum(int maximum) {
    if (maximum > 99) {
        maximum = 99;
    }
    *(float *)((char *)((SkiesTask *)ship_status_gauge)->slots[0] + 0x24) = maximum;
}

/* --- 0x8012AEA8: set the status gauge mode --- */

/*
 * Departure from the decomp: the gauge task's
 * slot 0 (its payload) is at host +0x28, as the host header (task.h) has it, where the
 * decomp reads retail +0x24. The payload keeps its retail layout: ship_status_gauge_create_task allocates
 * it at 0x48 bytes and ship_status_gauge_init_payload fills it with scalars only, so it has one layout on
 * both. Its +0x10 is the s32 mode ship_status_gauge_init_payload sets to 3 and ship_status_gauge_draw switches on;
 * the decomp stored an 8-byte pointer there, over +0x14 too, so the value is stored as
 * an s32. Its one caller (ship_command_entry_menu) passes a menu command byte.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009 (task header); Decision 0010.
 *
 * Sets the gauge mode (+0x10) that picks element 0's resource in ship_status_gauge_draw.
 */

void ship_status_gauge_set_mode(int mode) {
    void *inner = ((SkiesTask *)ship_status_gauge)->slots[0];
    *(int *)((char *)inner + 0x10) = mode;
}

/* --- 0x8012AEB8: set the status HUD state byte --- */

/*
 * Departure from the decomp: the HUD
 * task's slot 0 (its payload) is at host +0x28, as the host header (task.h) has it,
 * where the decomp reads retail +0x24.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009 (task header).
 *
 * Sets the status HUD state byte (+0x01) run by ship_status_gauge_state_step; 1 resets the HUD.
 * Null-safe.
 */

void ship_status_hud_set_state(int state_value) {
    unsigned char *outer = (*(unsigned char * *)&ship_status_gauge);
    if (outer != 0) {
        unsigned char *inner = (unsigned char *)((SkiesTask *)outer)->slots[0];
        inner[1] = state_value;
    }
}

/* --- 0x8012AED0: set the status HUD hide byte --- */

/*
 * Departure from the decomp: the HUD
 * task's slot 0 (its payload) is at host +0x28, as the host header (task.h) has it,
 * where the decomp reads retail +0x24.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009 (task header).
 *
 * Sets the status HUD hide byte (+0x00): ship_status_gauge_state_step draws only while it is 0.
 * Null-safe.
 */

void ship_status_hud_set_hide(int hide) {
    unsigned char *outer = (*(unsigned char * *)&ship_status_gauge);
    if (outer != 0) {
        unsigned char *inner = (unsigned char *)((SkiesTask *)outer)->slots[0];
        inner[0] = hide;
    }
}

/* --- 0x8012AEE8: requests shutdown of the ship_status_gauge gauge task --- */

/* Requests shutdown of the ship_status_gauge gauge task: state 2, which its
 * callback ship_status_gauge_task turns into 0xFF and then the finished flag 0x40. */
void ship_status_gauge_request_shutdown(void) {
    ship_status_gauge[0x19] = 2;
}

/* --- 0x8012AEF8: create the status gauge task --- */

/* Creates the ship_status_gauge gauge task (callback ship_status_gauge_task) under parent
 * task_layer4, allocates and initialises its 0x48-byte payload, and
 * starts it hidden. */
/*
 * ship_status_gauge_create_task: create the status gauge task.
 *
 * Game: creates the ship_status_gauge_task task into ship_status_gauge with its 0x48-byte payload.
 * In: none.
 * Out: none.
 * Side effects: creates a task.
 * Confirmed: the decompiled source, which titles it so; not traced in a run
 */
void ship_status_gauge_create_task(void) {
    (*(SkiesTask * *)&ship_status_gauge) = task_set_task(task_layer4, ship_status_gauge_task);
    /* Task pointer is not null-checked before this store (retail). */
    TASK_SLOT0(*(SkiesTask * *)&ship_status_gauge) = arena_allocate_tracked(0x48);
    ship_status_gauge_init_payload();

    if ((*(SkiesTask * *)&ship_status_gauge) != 0) {
        /* Payload byte 0: hidden flag (draw runs only while 0). */
        ((unsigned char *)TASK_SLOT0(*(SkiesTask * *)&ship_status_gauge))[0] = 1;
    }
}
