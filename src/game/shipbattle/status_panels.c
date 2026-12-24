/*
 * status_panels: the status panel tasks and the menu panel's payload..
 */

#include "float_convert.h"
#include "guest.h"
#include "task.h"
#include "sprite.h"
#include "widescreen_pin.h" /* skies: --widescreen edge pins */
#include "coloured_vertex.h"

/* skies: --battle-buttons (src/features/controls/battle_buttons.c; gauge_sprites.c) */
extern int skies_battle_buttons(void);
extern float skies_ship_panel_lift;

typedef signed char s8;
typedef unsigned char u8;
typedef signed int s32;
typedef unsigned int u32;
typedef float f32;
typedef signed short s16;

typedef struct ShipThirdPanelTaskSlot {
    s32 value_00;
    s32 max_04;
    u8 pad_08[4];
    void *texture_0C;
    s32 tlut_10;
    s32 marked_14;
    s8 marker_18;
    u8 pad_19[3];
} ShipThirdPanelTaskSlot;

typedef struct ShipThirdPanelTaskRecord {
    s8 phase_00;
    s8 pad_01;
    s8 field_02;
    s8 field_03;
    s8 field_04;
    u8 pad_05[3];
    f32 field_08;
    ShipThirdPanelTaskSlot slots_0C[4];
} ShipThirdPanelTaskRecord;

typedef struct ShipThirdPanelTaskRoot {
    u8 pad_00[0x24];
    ShipThirdPanelTaskRecord *record_24;
    void **handles_28;
} ShipThirdPanelTaskRoot;

typedef struct ShipThirdPanelTaskSource {
    u8 pad_00[0x20];
    GuestPtr value_20;
} ShipThirdPanelTaskSource;

typedef struct ShipThirdPanelTaskOwner {
    u8 pad_00[4];
    GuestPtr source_04; /* ShipThirdPanelTaskSource[] */
} ShipThirdPanelTaskOwner;

typedef struct ShipThirdPanelTaskTask {
    u8 pad_00[0x18];
    u8 flags_18;
    u8 state_19;
} ShipThirdPanelTaskTask;

typedef struct TexCoord { s16 u; s16 v; } TexCoord;

typedef struct GaugeChild {
    u8 pad_00[4];
    f32 base_04;
    u8 pad_08[4];
    f32 current_0C;
    u8 pad_10[4];
    u32 color_14;
} GaugeChild;

typedef struct Sprite {
    u8 pad_00[4];
    GuestPtr child_04; /* GaugeChild[] */
    s32 count_08;
    u8 pad_0C[8];
    f32 x_14;
    f32 y_18;
} Sprite;

typedef struct MenuRecord {
    s8 phase_00;
    s8 pad_01;
    s8 enabled_02;
    s8 active_03;
    s8 direction_04;
    u8 pad_05[3];
    f32 blink_08;
    ShipThirdPanelTaskSlot slots_0C[4];
} MenuRecord;

typedef struct MenuRoot {
    u8 pad_00[0x24];
    MenuRecord *record_24;
    Sprite **sprites_28;
} MenuRoot;

typedef struct DrawArg {
    Sprite *sprite_00;
    f32 x_04;
    f32 y_08;
    u32 flags_0C;
    u32 mode_10;
    f32 scale_x_14;
    f32 scale_y_18;
} DrawArg;

typedef struct Vertex {
    f32 x_00;
    f32 y_04;
    f32 z_08;
    f32 u_0C;
    f32 v_10;
    u32 color_14;
} Vertex;

typedef struct ShipMenuPanelStoreItemCodesVec {
    u32 x;
    u32 y;
    u32 z;
} ShipMenuPanelStoreItemCodesVec;

typedef struct ShipResultsPanelTaskState {
    s8 phase_00;
    s8 step_01;
    s8 field_02;
    s8 field_03;
    s8 field_04;
    u8 pad_05[3];
    s32 field_08;
    s32 field_0C;
    s32 field_10;
    s32 field_14;
    s32 field_18;
    s32 values_1C[3];
} ShipResultsPanelTaskState;

typedef struct ShipResultsPanelTaskRoot {
    u8 pad_00[0x24];
    ShipResultsPanelTaskState *state_24;
    GuestPtr *handles_28;
} ShipResultsPanelTaskRoot;

typedef struct ShipResultsPanelSwapHeadersState {
    s8 pad00[0x24];
    s8 *field24;
    GuestPtr *field28; /* SpriteGroup[11] */
} ShipResultsPanelSwapHeadersState;

_Static_assert(sizeof(ShipThirdPanelTaskRecord) == 0xB0, "the record is ship_third_panel_draw's 0xB0-byte host view");
_Static_assert(__builtin_offsetof(ShipThirdPanelTaskRecord, slots_0C[1].texture_0C) == 0x48, "slot textures where ship_third_panel_draw reads them");
_Static_assert(__builtin_offsetof(ShipThirdPanelTaskOwner, source_04) == 0x04, "the model file's records word is +0x04 (model_data.h)");
_Static_assert(__builtin_offsetof(ShipThirdPanelTaskSource, value_20) == 0x20, "a record's texture list is +0x20 (model_data.h)");
_Static_assert(__builtin_offsetof(Sprite, child_04) == 0x04, "a sprite group's entries word is retail +0x04 (sprite.h)");
_Static_assert(__builtin_offsetof(Sprite, x_14) == 0x14, "a sprite group's origin is retail +0x14 (sprite.h)");
_Static_assert(__builtin_offsetof(ShipResultsPanelTaskRoot, handles_28) == 0x30, "retail +0x28 is task slot 1, host +0x30 (task.h)");
_Static_assert(__builtin_offsetof(ShipResultsPanelSwapHeadersState, field28) == 0x30, "retail +0x28 is task slot 1, host +0x30 (task.h)");
_Static_assert(__builtin_offsetof(SpriteEntry, color_14) == 0x14, "an entry's colour is retail +0x14 (sprite.h)");

extern ShipThirdPanelTaskOwner *ship_hud_model6;
extern void *ship_hud_sprites0;
extern void *ship_hud_sprites1;
extern ShipThirdPanelTaskRoot *ship_third_panel;
extern unsigned char *ship_menu_panel;
extern void *task_layer4;

extern void ship_draw_sprite_group_context_f8(DrawArg *arg);
extern void ship_menu_panel_draw_state_icons(void);
extern void ship_menu_panel_draw_numbers(void);
extern void ship_results_panel_draw(void);
extern void *sprite_file_find_group(void *table, s32 index);
extern f32 screen_depth_map_range(f32 value);
extern void *arena_allocate_tracked(s32 size);
extern SkiesTask *task_set_task(void *parent, void (*callback)(void *));
extern void primitive_draw_textured_strip_2d(Vertex *vertices, s32 count);
extern void primitive_end_textured_strip_2d(void);
extern void primitive_begin_textured_strip_2d(s32 mode);
extern void primitive_coloured_strip_2d(ColouredVertex *vertices, s32 count, s32 mode);
extern void render_texture_bind_current_list(s32 tlut);
extern void render_texture_select_list(void *texture);

void ship_third_panel_task(ShipThirdPanelTaskTask *task);
void ship_third_panel_draw(void);
void ship_menu_panel_store_item_codes(ShipMenuPanelStoreItemCodesVec *src);
void ship_menu_panel_set_stats_record(const void *stats);
void ship_menu_panel_set_word5(int value);
void ship_menu_panel_set_word4(int value);
void ship_menu_panel_set_word3(int value);
void ship_menu_panel_set_word2(int value);
void ship_menu_panel_set_byte_04(int value_wide);
void ship_menu_panel_set_byte_02(int value_wide);
void ship_menu_panel_set_step(int value_wide);
void ship_menu_panel_set_hidden(int value_wide);
void ship_menu_panel_request_finish(void);
void ship_menu_panel_create_task(void);
void ship_results_panel_task(ShipThirdPanelTaskTask *task);
void ship_results_panel_swap_headers(void);

/* --- 0x80132458: third status panel task callback --- */

#define MODEL_TEXTURES(model) HOST(((ShipThirdPanelTaskSource *)HOST((model)->source_04))->value_20)

/*
 * Departure from the decomp: the panel
 * record (task slot 0 of ship_third_panel, allocated by ship_third_panel_create_task) is private to this
 * unit, ship_third_panel_create_task and ship_third_panel_draw, which draws it through four 0x1C-byte member slots
 * from +0x0C, each with a texture pointer at slot +0x0C. On the host those slots are
 * 0x28 bytes and the record 0xB0, so this unit takes ship_third_panel_draw's host view (the
 * decomp's flat retail-offset fields put the slot words elsewhere) and ship_third_panel_create_task
 * allocates it at that size. The resource table at slot 1 holds the three sprite groups
 * as host pointers, as ship_third_panel_draw reads them, instead of u32 words that truncated them
 * on the host. The model file ship_hud_model6 (ship_gauge_group_load_resources) keeps its retail layout with
 * guest addresses (model_data.h), so its records word (+0x04) and the first record's
 * texture list (+0x20) are read through HOST(); the decomp's view read 8 bytes at host
 * +0x08 and +0x20.
 * Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0008; Decision 0009 (task header) and Decision 0010
 * (private payloads).
 *
 * States 0/0xFE allocate the three-entry resource table (sprite groups 0..2 of
 * ship_hud_sprites1) and initialise the record: limits 10000/40000, 20000/40000,
 * 30000/40000, 40000/40000 and the shared texture for the four member slots, slot 1
 * marked; state 1 draws the panel (ship_third_panel_draw) while the record's phase is 0; state 2
 * goes to 0xFF, which sets the kill flag.
 */

/* A model file's first record (model_data.h): the texture list at +0x20. */

/* A model file's header (model_data.h): the records at +0x04. */

/* The texture list of a model file's first record. */

void ship_third_panel_task(ShipThirdPanelTaskTask *task)
{
    switch (task->state_19) {
    case 0:
    case 254:
        ship_third_panel->handles_28 = arena_allocate_tracked(3 * sizeof(void *));
        ship_third_panel->handles_28[0] = sprite_file_find_group(ship_hud_sprites1, 0);
        ship_third_panel->handles_28[1] = sprite_file_find_group(ship_hud_sprites1, 1);
        ship_third_panel->handles_28[2] = sprite_file_find_group(ship_hud_sprites1, 2);
        ship_third_panel->record_24->field_02 = 0xF;
        ship_third_panel->record_24->field_03 = 5;
        ship_third_panel->record_24->field_04 = -1;
        ship_third_panel->record_24->field_08 = 0.36f;
        ship_third_panel->record_24->slots_0C[0].value_00 = 10000;
        ship_third_panel->record_24->slots_0C[0].max_04 = 40000;
        ship_third_panel->record_24->slots_0C[0].texture_0C = MODEL_TEXTURES(ship_hud_model6);
        ship_third_panel->record_24->slots_0C[0].tlut_10 = 0;
        ship_third_panel->record_24->slots_0C[1].value_00 = 20000;
        ship_third_panel->record_24->slots_0C[1].max_04 = 40000;
        ship_third_panel->record_24->slots_0C[1].texture_0C = MODEL_TEXTURES(ship_hud_model6);
        ship_third_panel->record_24->slots_0C[1].tlut_10 = 0;
        ship_third_panel->record_24->slots_0C[2].value_00 = 30000;
        ship_third_panel->record_24->slots_0C[2].max_04 = 40000;
        ship_third_panel->record_24->slots_0C[2].texture_0C = MODEL_TEXTURES(ship_hud_model6);
        ship_third_panel->record_24->slots_0C[2].tlut_10 = 0;
        ship_third_panel->record_24->slots_0C[3].value_00 = 40000;
        ship_third_panel->record_24->slots_0C[3].max_04 = 40000;
        ship_third_panel->record_24->slots_0C[3].texture_0C = MODEL_TEXTURES(ship_hud_model6);
        ship_third_panel->record_24->slots_0C[3].tlut_10 = 0;
        ship_third_panel->record_24->slots_0C[1].marked_14 = 1;
        ship_third_panel->record_24->slots_0C[1].marker_18 = 0;
        task->state_19 = 1;
        break;
    case 1:
        if (ship_third_panel->record_24->phase_00 == 0) {
            ship_third_panel_draw();
        }
        break;
    case 2:
        task->state_19 = (u8)-1;
        break;
    case 255:
        task->flags_18 |= 0x40;
        break;
    }
}

/* --- 0x801326B0: draw the third status panel --- */

#define CHILD(sprite) ((GaugeChild *)HOST((sprite)->child_04))

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Departure from the decomp: the sprite groups
 * it draws (the panel's resource table, ship_third_panel_task, and sprite_file_find_group's) are game data at
 * retail layout (src/game/include/sprite.h), so a group's entries word (+0x04) is a guest
 * address, read through HOST(); the decomp's view declared it a pointer, which put the
 * origin at host +0x1C/+0x20. The panel record keeps this unit's host view, as
 * ship_third_panel_task and ship_third_panel_create_task build it.
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * Steps the blink, then for each enabled member slot draws its portrait in three quads,
 * the gauge frame, bar (stretched and coloured by value / max) and cap, the badge for an
 * active member, and for a marked one the blinking cursor and its pointer triangle.
 */

void ship_third_panel_draw(void)
{
    Vertex quad[4];
    ColouredVertex triangle[3];
    DrawArg arg;
    s32 member;
    s32 part;
    s32 marked;
    s8 enabled;
    s32 active;
    f32 blink;
    f32 blink_alpha;
    u32 cursor_color;

    blink = (*(MenuRoot * *)&ship_third_panel)->record_24->blink_08;
    enabled = (*(MenuRoot * *)&ship_third_panel)->record_24->enabled_02;
    active = (*(MenuRoot * *)&ship_third_panel)->record_24->active_03;
    blink += (0.36f * (*(MenuRoot * *)&ship_third_panel)->record_24->direction_04) / 30.0f;
    if (blink < 0.04f || 0.4f < blink) {
        (*(MenuRoot * *)&ship_third_panel)->record_24->direction_04 *= -1;
        blink += (0.36f * (*(MenuRoot * *)&ship_third_panel)->record_24->direction_04) / 30.0f;
    }
    (*(MenuRoot * *)&ship_third_panel)->record_24->blink_08 = blink;
    blink_alpha = 255.0f * blink;

    for (member = 0; member < 4; member++) {
        s32 bit = 1 << member;
        s32 shown = enabled & bit;
        shown = shown != 0;

        if (shown == 1) {
            s32 tlut = (*(MenuRoot * *)&ship_third_panel)->record_24->slots_0C[member].tlut_10;
            s32 is_active;
            s32 highlighted;
            s32 has_badge;
            f32 top;
            f32 depth_in;
            f32 scale;

            render_texture_select_list((*(MenuRoot * *)&ship_third_panel)->record_24->slots_0C[member].texture_0C);
            render_texture_bind_current_list(tlut);
            marked = (*(MenuRoot * *)&ship_third_panel)->record_24->slots_0C[member].marked_14;
            is_active = (active & bit) != 0;
            top = 74.0f + (f32)(member * 0x30);

            for (part = 0; part < 3; part++) {
                f32 y0;
                f32 y1;
                f32 x0;
                f32 x1;
                TexCoord t0;
                TexCoord t1;
                TexCoord t2;
                TexCoord t3;

                f32 depth;
                u32 color;

                depth_in = -1.1f;
                switch (part) {
                case 0:
                    x0 = 598.0f;
                    x1 = 630.0f;
                    y0 = top;
                    y1 = 32.0f + top;
                    t0.u = 0;
                    t0.v = 0;
                    t2.u = 0x80;
                    t2.v = 0;
                    t3.u = 0x80;
                    t3.v = 0x80;
                    t1.u = 0;
                    t1.v = 0x80;
                    break;
                case 1:
                    x0 = 502.0f;
                    x1 = 566.0f;
                    y0 = 6.0f + top;
                    y1 = 16.0f + y0;
                    t0.u = 0;
                    t0.v = 0x80;
                    t2.u = 0x100;
                    t2.v = 0x80;
                    t3.u = 0x100;
                    t3.v = 0xC0;
                    t1.u = 0;
                    t1.v = 0xC0;
                    break;
                case 2:
                    x0 = 566.0f;
                    x1 = 598.0f;
                    y0 = 6.0f + top;
                    y1 = 16.0f + y0;
                    t0.u = 0;
                    t0.v = 0xC0;
                    t2.u = 0x80;
                    t2.v = 0xC0;
                    t3.u = 0x80;
                    t3.v = 0x100;
                    t1.u = 0;
                    t1.v = 0x100;
                    break;
                default:
                    x0 = 598.0f;
                    x1 = 630.0f;
                    y0 = top;
                    y1 = 32.0f + top;
                    t0.u = 0;
                    t0.v = 0;
                    t2.u = 0x80;
                    t2.v = 0;
                    t3.u = 0x80;
                    t3.v = 0x80;
                    t1.u = 0;
                    t1.v = 0x80;
                    break;

                }

                quad[0].x_00 = x0;
                quad[0].y_04 = y0;
                quad[0].u_0C = 0.003921569f * t0.u;
                quad[0].v_10 = 0.003921569f * t0.v;
                quad[1].x_00 = x0;
                quad[1].y_04 = y1;
                quad[1].u_0C = 0.003921569f * t1.u;
                quad[1].v_10 = 0.003921569f * t1.v;
                quad[2].x_00 = x1;
                quad[2].y_04 = y0;
                quad[2].u_0C = 0.003921569f * t2.u;
                quad[2].v_10 = 0.003921569f * t2.v;
                quad[3].x_00 = x1;
                quad[3].y_04 = y1;
                quad[3].u_0C = 0.003921569f * t3.u;
                quad[3].v_10 = 0.003921569f * t3.v;

                depth = screen_depth_map_range(depth_in);
                color = 0xFFFFFFFF;
                if (is_active == 1) {
                    color = 0xFF808080;
                }
                quad[0].z_08 = depth;
                quad[0].color_14 = color;
                quad[1].z_08 = depth;
                quad[1].color_14 = color;
                quad[2].z_08 = depth;
                quad[2].color_14 = color;
                quad[3].z_08 = depth;
                quad[3].color_14 = color;
                primitive_begin_textured_strip_2d(1);
                primitive_draw_textured_strip_2d(quad, 4);
                primitive_end_textured_strip_2d();
            }

            /* Retail re-normalises the shared AND (neg/or/srwi; cmpwi 1 at 0x420 and 0x770). */
            highlighted = (active & bit) != 0;
            highlighted = highlighted != 0;
            if (highlighted == 1) {
                scale = 0.5f;
            } else {
                scale = 1.0f;
            }
            for (part = 0; part < 3; part++) {
                switch (part) {
                case 0:
                    arg.sprite_00 = (*(MenuRoot * *)&ship_third_panel)->sprites_28[part];
                    arg.sprite_00->x_14 = 502.0f;
                    arg.sprite_00->y_18 = (f32)(member * 0x30 + 0x62);
                    arg.x_04 = 0.001f * (f32)part + (-1.1f);
                    arg.y_08 = 1.0f;
                    arg.flags_0C = 0;
                    arg.mode_10 = 0;
                    arg.scale_x_14 = scale;
                    arg.scale_y_18 = 1.0f;
                    break;
                case 1:
                {
                    u8 green;
                    u8 red;
                    u8 alpha;
                    u8 blue;
                    s32 value = (*(MenuRoot * *)&ship_third_panel)->record_24->slots_0C[member].value_00;
                    s32 max = (*(MenuRoot * *)&ship_third_panel)->record_24->slots_0C[member].max_04;
                    f32 ratio;
                    f32 length;

                    arg.sprite_00 = (*(MenuRoot * *)&ship_third_panel)->sprites_28[part];
                    arg.sprite_00->x_14 = 518.0f;
                    arg.sprite_00->y_18 = (f32)(member * 0x30 + 0x62);
                    ratio = (f32)value / (f32)max;
                    length = 80.0f * ratio;
                    CHILD(arg.sprite_00)->current_0C =
                        CHILD(arg.sprite_00)->base_04 + length;
                    if (ratio > 0.5f) {
                        alpha = 0xFA;
                        blue = 0x20;
                        green = (s32)(376.0f * (1.0f - ratio)) + 0x20;
                        red = 0xFA - (s32)(100.0f * (1.0f - ratio));
                    } else {
                        alpha = 0xFA;
                        blue = 0x20;
                        green = (s32)(30.0f * (1.0f - 2.0f * ratio)) + 0xDC;
                        red = 0xC8 - (s32)(168.0f * (1.0f - 2.0f * ratio));
                    }
                    CHILD(arg.sprite_00)->color_14 =
                        ((u32)alpha << 24) + ((u32)green << 16) +
                        ((u32)red << 8) + blue;
                    CHILD(arg.sprite_00)->current_0C =
                        CHILD(arg.sprite_00)->base_04 + length;
                    if (CHILD(arg.sprite_00)->current_0C ==
                            CHILD(arg.sprite_00)->base_04 &&
                        value != 0) {
                        CHILD(arg.sprite_00)->current_0C =
                            1.0f + CHILD(arg.sprite_00)->base_04;
                    }
                    arg.x_04 = 0.01f * (f32)part + (-1.1f);
                    arg.y_08 = 1.0f;
                    arg.flags_0C = 0;
                    arg.mode_10 = 1;
                    arg.scale_x_14 = scale;
                    arg.scale_y_18 = 1.0f;
                    break;
                }
                case 2:
                    arg.sprite_00 = (*(MenuRoot * *)&ship_third_panel)->sprites_28[part];
                    arg.sprite_00->x_14 = 598.0f;
                    arg.sprite_00->y_18 = (f32)(member * 0x30 + 0x4A);
                    arg.x_04 = 0.001f * (f32)part + (-1.1f);
                    arg.y_08 = 1.0f;
                    arg.flags_0C = 0;
                    arg.mode_10 = 0;
                    arg.scale_x_14 = scale;
                    arg.scale_y_18 = 1.0f;
                    break;
                }
                ship_draw_sprite_group_context_f8(&arg);
            }

            /* Retail re-normalises the shared AND (neg/or/srwi; cmpwi 1 at 0x420 and 0x770). */
            has_badge = (active & bit) != 0;
            has_badge = has_badge != 0;
            if (has_badge == 1) {
                arg.sprite_00 = sprite_file_find_group(ship_hud_sprites1, 3);
                arg.sprite_00->x_14 = 598.0f;
                arg.sprite_00->y_18 = (f32)(member * 0x30 + 0x4A);
                arg.x_04 = -1.097f;
                arg.y_08 = 1.0f;
                arg.flags_0C = 0;
                arg.mode_10 = 0;
                arg.scale_x_14 = 1.0f;
                arg.scale_y_18 = 1.0f;
                ship_draw_sprite_group_context_f8(&arg);
            }

            if (marked == 1) {
                s8 marker;

                arg.sprite_00 = sprite_file_find_group(ship_hud_sprites1, 4);
                cursor_color = (ppc_fp2unsigned(blink_alpha) << 24) | 0x00FF9632;
                CHILD(arg.sprite_00)->color_14 = cursor_color;
                arg.sprite_00->x_14 = 500.0f;
                arg.sprite_00->y_18 = (f32)(member * 0x30 + 0x48);
                arg.x_04 = -1.0960001f;
                arg.y_08 = 1.0f;
                arg.flags_0C = 0;
                arg.mode_10 = 1;
                arg.scale_x_14 = 1.0f;
                arg.scale_y_18 = 1.0f;
                ship_draw_sprite_group_context_f8(&arg);

                marker = (*(MenuRoot * *)&ship_third_panel)->record_24->slots_0C[member].marker_18;
                if (marker != -1) {
                    s32 k;
                    f32 depth;

                    triangle[0].position.x = 344.0f;
                    triangle[0].position.y = 120.0f + (f32)(marker * 25);
                    triangle[1].position.x = 500.0f;
                    triangle[1].position.y = (f32)(member * 0x30 + 0x48);
                    triangle[2].position.x = 500.0f;
                    triangle[2].position.y = (f32)(member * 0x30 + 0x5A);
                    depth = screen_depth_map_range(depth_in);
                    /* Retail writes vertex 0 three times; vertices 1 and 2
                     * keep uninitialized depth/colour. */
                    for (k = 0; k < 3; k++) {
                        triangle[0].color = cursor_color;
                        triangle[0].position.z = depth;
                    }
                    primitive_coloured_strip_2d(triangle, 3, 1);
                }
            }
        }
    }
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x80133030: store three item-slot codes in the menu-panel payload words 7..9 (+0x1C..+0x24) --- */

/* Store three item-slot codes in the menu-panel payload words 7..9
   (+0x1C..+0x24). */
void ship_menu_panel_store_item_codes(ShipMenuPanelStoreItemCodesVec *src) {
    SkiesTask *state = (*(SkiesTask * *)&ship_menu_panel);

    if (state == 0) {
        return;
    }

    ((u32 *)TASK_SLOT0(state))[7] = src->x;
    ((u32 *)TASK_SLOT0(*(SkiesTask * *)&ship_menu_panel))[8] = src->y;
    ((u32 *)TASK_SLOT0(*(SkiesTask * *)&ship_menu_panel))[9] = src->z;
}

/* --- 0x8013306C: set the menu panel's stats record --- */

/*
 * Departure from the decomp: the panel
 * task's slot 0 (its payload) is at host +0x28, as the host header (task.h) has it, where
 * the decomp reads retail +0x24. The payload keeps its retail layout of ten 32-bit words
 * (ship_menu_panel_create_task allocates 0x28 bytes), so word 6 (+0x18), the party stats record whose
 * name ship_menu_panel_draw_numbers draws, holds its guest address (guest.h). The decomp took the record
 * as an int, and its two callers (ship_party_column_open_page, ship_command_entry_menu) cast the pointer to s32,
 * truncating it; their overrides pass the pointer.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008; Decision 0009 (task header).
 *
 * Sets menu-panel payload word 6 to the stats record (party record +0x238) when the
 * panel task exists; ship_results_panel_task resets it to 0.
 */

void ship_menu_panel_set_stats_record(const void *stats) {
    unsigned char *state = ship_menu_panel;

    if (state != 0) {
        GuestPtr *inner = (GuestPtr *)((SkiesTask *)state)->slots[0];
        inner[6] = GUEST(stats);
    }
}

/* --- 0x80133084: set menu-panel payload word 5 --- */

/*
 * Departure from the decomp: the panel task's
 * slot 0 (its payload) is at host +0x28, as the host header (task.h) has it, where the
 * decomp reads retail +0x24. The payload keeps its retail layout of ten 32-bit words
 * (ship_menu_panel_create_task allocates 0x28 bytes).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009 (task header).
 *
 * Sets menu-panel payload word 5 (+0x14) when the panel task exists.
 */

void ship_menu_panel_set_word5(int value) {
    unsigned char *state = ship_menu_panel;

    if (state != 0) {
        unsigned int *inner = (unsigned int *)((SkiesTask *)state)->slots[0];
        inner[5] = value;
    }
}

/* --- 0x8013309C: set menu-panel payload word 4 --- */

/*
 * Departure from the decomp: the panel task's
 * slot 0 (its payload) is at host +0x28, as the host header (task.h) has it, where the
 * decomp reads retail +0x24. The payload keeps its retail layout of ten 32-bit words
 * (ship_menu_panel_create_task allocates 0x28 bytes).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009 (task header).
 *
 * Sets menu-panel payload word 4 (+0x10) when the panel task exists.
 */

void ship_menu_panel_set_word4(int value) {
    unsigned char *state = ship_menu_panel;

    if (state != 0) {
        unsigned int *inner = (unsigned int *)((SkiesTask *)state)->slots[0];
        inner[4] = value;
    }
}

/* --- 0x801330B4: set menu-panel payload word 3 --- */

/*
 * Departure from the decomp: the panel task's
 * slot 0 (its payload) is at host +0x28, as the host header (task.h) has it, where the
 * decomp reads retail +0x24. The payload keeps its retail layout of ten 32-bit words
 * (ship_menu_panel_create_task allocates 0x28 bytes).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009 (task header).
 *
 * Sets menu-panel payload word 3 (+0x0C) when the panel task exists.
 */

void ship_menu_panel_set_word3(int value) {
    unsigned char *state = ship_menu_panel;

    if (state != 0) {
        unsigned int *inner = (unsigned int *)((SkiesTask *)state)->slots[0];
        inner[3] = value;
    }
}

/* --- 0x801330CC: set menu-panel payload word 2 --- */

/*
 * Departure from the decomp: the panel task's
 * slot 0 (its payload) is at host +0x28, as the host header (task.h) has it, where the
 * decomp reads retail +0x24. The payload keeps its retail layout of ten 32-bit words
 * (ship_menu_panel_create_task allocates 0x28 bytes).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009 (task header).
 *
 * Sets menu-panel payload word 2 (+0x08) when the panel task exists.
 */

void ship_menu_panel_set_word2(int value) {
    unsigned char *state = ship_menu_panel;

    if (state != 0) {
        unsigned int *inner = (unsigned int *)((SkiesTask *)state)->slots[0];
        inner[2] = value;
    }
}

/* --- 0x801330E4: set menu-panel payload byte +4 --- */

/* Set menu-panel payload byte +4. */
/*
 * ship_menu_panel_set_byte_04: set menu-panel payload byte +4.
 *
 * Game: when ship_menu_panel exists.
 * In: the value.
 * Out: none.
 * Side effects: writes the payload.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_menu_panel_set_byte_04(int value_wide) { u8 value = (u8)value_wide; /* skies: narrowed on entry, as on PowerPC */
    SkiesTask *state = (*(SkiesTask * *)&ship_menu_panel);

    if (state != 0) {
        ((u8 *)TASK_SLOT0(state))[4] = value;
    }
}

/* --- 0x801330FC: set menu-panel payload byte +2 --- */

/* Set menu-panel payload byte +2. */
/*
 * ship_menu_panel_set_byte_02: set menu-panel payload byte +2.
 *
 * Game: when ship_menu_panel exists.
 * In: the value.
 * Out: none.
 * Side effects: writes the payload.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_menu_panel_set_byte_02(int value_wide) { u8 value = (u8)value_wide; /* skies: narrowed on entry, as on PowerPC */
    SkiesTask *state = (*(SkiesTask * *)&ship_menu_panel);

    if (state != 0) {
        ((u8 *)TASK_SLOT0(state))[2] = value;
    }
}

/* --- 0x80133114: set the menu panel's step byte --- */

/* Set the menu-panel step byte +1 (0x11 makes ship_results_panel_task run ship_results_panel_swap_headers). */
/*
 * ship_menu_panel_set_step: set the menu panel's step byte.
 *
 * Game: the panel task dispatches on it in state 1.
 * In: the value.
 * Out: none.
 * Side effects: writes the payload.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_menu_panel_set_step(int value_wide) { u8 value = (u8)value_wide; /* skies: narrowed on entry, as on PowerPC */
    SkiesTask *state = (*(SkiesTask * *)&ship_menu_panel);

    if (state != 0) {
        ((u8 *)TASK_SLOT0(state))[1] = value;
    }
}

/* --- 0x8013312C: set the menu panel's hide byte --- */

/* Set the menu-panel byte 0: 1 hides it, 0 lets ship_results_panel_task draw it. */
/*
 * ship_menu_panel_set_hidden: set the menu panel's hide byte.
 *
 * Game: the panel draws only while it is 0.
 * In: the value.
 * Out: none.
 * Side effects: writes the payload.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void ship_menu_panel_set_hidden(int value_wide) { u8 value = (u8)value_wide; /* skies: narrowed on entry, as on PowerPC */
    SkiesTask *state = (*(SkiesTask * *)&ship_menu_panel);

    if (state != 0) {
        ((u8 *)TASK_SLOT0(state))[0] = value;
    }
}

/* --- 0x80133144: ask the menu-panel task (ship_menu_panel) to finish (state byte +0x19 = 2) --- */

/* Ask the menu-panel task (ship_menu_panel) to finish (state byte +0x19 = 2). */
void ship_menu_panel_request_finish(void) {
    ship_menu_panel[0x19] = 2;
}

/* --- 0x80133154: create the menu-panel task and its 0x28-byte payload --- */

/* Create the menu-panel task (callback ship_results_panel_task) with a 0x28-byte
   payload, initially hidden (byte 0 = 1). */
/*
 * ship_menu_panel_create_task: create the menu-panel task and its 0x28-byte payload.
 *
 * Game: creates the ship_results_panel_task task into ship_menu_panel.
 * In: none.
 * Out: none.
 * Side effects: creates a task.
 * Confirmed: the decompiled source, which titles it so; not traced in a run
 */
void ship_menu_panel_create_task(void) {
    (*(SkiesTask * *)&ship_menu_panel) = task_set_task(task_layer4, ship_results_panel_task);
    TASK_SLOT0(*(SkiesTask * *)&ship_menu_panel) = arena_allocate_tracked(0x28);

    if ((*(SkiesTask * *)&ship_menu_panel) != 0) {
        ((unsigned char *)TASK_SLOT0(*(SkiesTask * *)&ship_menu_panel))[0] = 1;
    }
}

/* --- 0x801331AC: results panel task callback --- */

/*
 * Departure from the decomp: the handle table
 * (task slot 1, 0x2C bytes) keeps its retail layout of eleven 32-bit words, as
 * ship_results_panel_draw reads it by retail offset, so each word holds the guest address of the
 * sprite group sprite_file_find_group returns (a host pointer the decomp declared u32, truncating
 * it), stored through GUEST(); ship_results_panel_swap_headers and ship_results_panel_draw read them through HOST().
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header).
 *
 * States 0/0xFE allocate the table, load its eleven groups of ship_hud_sprites0 and reset
 * the payload (counts, limits 60000/100000, the three slot kinds 0, 2, 3); state 1 swaps
 * the header groups on step 0x11 (ship_results_panel_swap_headers) and draws the panel while shown
 * (ship_results_panel_draw, ship_menu_panel_draw_numbers, ship_menu_panel_draw_state_icons); state 2 goes to 0xFF, which sets the kill
 * flag.
 *
 * ship_results_panel_task: the ship battle's ship panel task.
 * Game: the ship's panel at the left of a ship battle: its groups and gauge
 *   (ship_results_panel_draw), its numbers and name (ship_menu_panel_draw_numbers) and three state icons
 *   (ship_menu_panel_draw_state_icons).
 * In: task.
 * Out: nothing.
 * Side effects: as above. With --widescreen the panel is drawn at the wide frame's
 *   left side, text included (skies_widescreen_pin; port only, off by default). With
 *   --battle-buttons it is drawn 26 pixels higher (port only, off by default).
 * Confirmed: the s35 replay's first ship battle (frame 30665) at 4:3, 16:9 and 21:9;
 *   docs/widescreen.md "Edge pinning".
 */

void ship_results_panel_task(ShipThirdPanelTaskTask *task)
{
    s32 defaults[3];
    s32 i;

    switch (task->state_19) {
    case 0:
    case 254:
        (*(ShipResultsPanelTaskRoot * *)&ship_menu_panel)->handles_28 = arena_allocate_tracked(0x2C);
        (*(ShipResultsPanelTaskRoot * *)&ship_menu_panel)->handles_28[0] = GUEST(sprite_file_find_group(ship_hud_sprites0, 0));
        (*(ShipResultsPanelTaskRoot * *)&ship_menu_panel)->handles_28[1] = GUEST(sprite_file_find_group(ship_hud_sprites0, 8));
        (*(ShipResultsPanelTaskRoot * *)&ship_menu_panel)->handles_28[2] = GUEST(sprite_file_find_group(ship_hud_sprites0, 2));
        (*(ShipResultsPanelTaskRoot * *)&ship_menu_panel)->handles_28[3] = GUEST(sprite_file_find_group(ship_hud_sprites0, 0xE));
        (*(ShipResultsPanelTaskRoot * *)&ship_menu_panel)->handles_28[4] = GUEST(sprite_file_find_group(ship_hud_sprites0, 0x10));
        (*(ShipResultsPanelTaskRoot * *)&ship_menu_panel)->handles_28[5] = GUEST(sprite_file_find_group(ship_hud_sprites0, 0xF));
        (*(ShipResultsPanelTaskRoot * *)&ship_menu_panel)->handles_28[6] = GUEST(sprite_file_find_group(ship_hud_sprites0, 0x14));
        (*(ShipResultsPanelTaskRoot * *)&ship_menu_panel)->handles_28[7] = GUEST(sprite_file_find_group(ship_hud_sprites0, 1));
        (*(ShipResultsPanelTaskRoot * *)&ship_menu_panel)->handles_28[8] = GUEST(sprite_file_find_group(ship_hud_sprites0, 0x13));
        (*(ShipResultsPanelTaskRoot * *)&ship_menu_panel)->handles_28[9] = GUEST(sprite_file_find_group(ship_hud_sprites0, 0x11));
        (*(ShipResultsPanelTaskRoot * *)&ship_menu_panel)->handles_28[10] = GUEST(sprite_file_find_group(ship_hud_sprites0, 0x12));
        (*(ShipResultsPanelTaskRoot * *)&ship_menu_panel)->state_24->field_02 = 0;
        (*(ShipResultsPanelTaskRoot * *)&ship_menu_panel)->state_24->field_03 = 0;
        (*(ShipResultsPanelTaskRoot * *)&ship_menu_panel)->state_24->field_04 = 10;
        (*(ShipResultsPanelTaskRoot * *)&ship_menu_panel)->state_24->field_08 = 7;
        (*(ShipResultsPanelTaskRoot * *)&ship_menu_panel)->state_24->field_0C = 7;
        (*(ShipResultsPanelTaskRoot * *)&ship_menu_panel)->state_24->field_10 = 60000;
        (*(ShipResultsPanelTaskRoot * *)&ship_menu_panel)->state_24->field_14 = 100000;
        if ((*(ShipResultsPanelTaskRoot * *)&ship_menu_panel) != 0) {
            (*(ShipResultsPanelTaskRoot * *)&ship_menu_panel)->state_24->field_18 = 0;
        }
        defaults[0] = 0;
        defaults[1] = 2;
        defaults[2] = 3;
        if ((*(ShipResultsPanelTaskRoot * *)&ship_menu_panel) != 0) {
            for (i = 0; i < 3; i++) {
                (*(ShipResultsPanelTaskRoot * *)&ship_menu_panel)->state_24->values_1C[i] = defaults[i];
            }
        }
        task->state_19 = 1;
        break;
    case 1:
        switch ((*(ShipResultsPanelTaskRoot * *)&ship_menu_panel)->state_24->step_01) {
        case 0x11:
            ship_results_panel_swap_headers();
            if ((*(ShipResultsPanelTaskRoot * *)&ship_menu_panel) != 0) {
                (*(ShipResultsPanelTaskRoot * *)&ship_menu_panel)->state_24->step_01 = 0;
            }
        case 0:
        default:
            if ((*(ShipResultsPanelTaskRoot * *)&ship_menu_panel)->state_24->phase_00 == 0) {
                const int skies_pin = skies_widescreen_pin(SKIES_PIN_LEFT); /* skies: --widescreen edge pin */
                /* skies: --battle-buttons: room under it for the names of the wheel's top gears */
                skies_ship_panel_lift = skies_battle_buttons() ? 26.0f : 0.0f;
                ship_results_panel_draw();
                ship_menu_panel_draw_numbers();
                ship_menu_panel_draw_state_icons();
                skies_ship_panel_lift = 0.0f;
                skies_widescreen_pin(skies_pin);
            }
            break;
        }
        break;
    case 2:
        task->state_19 = (u8)-1;
        break;
    case 255:
        task->flags_18 |= 0x40;
        break;
    }
}

/* --- 0x80133478: swap the results panel's header groups --- */

/*
 * Departure from the decomp: the
 * handle table (task slot 1) keeps retail's eleven 32-bit words holding sprite groups'
 * guest addresses (ship_results_panel_task), so the two groups sprite_file_find_group returns are stored through
 * GUEST(), and group 3's first entry colour is reached through HOST() of the table word
 * and of the group's entries word (+0x04, src/game/include/sprite.h); the decomp's `void ****`
 * view stored 8-byte pointers into the 4-byte words and read the group's count as its
 * entry list.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0009 (task header).
 *
 * Picks the header pair by the payload's rank byte (+2: groups 8/2 .. 0xD/7, else 8/2),
 * stores it as table words 1 and 2 and sets group 3's first entry colour to 0xFF808080.
 */

void ship_results_panel_swap_headers(void) {
    void *first;
    void *second;

    switch ((*(ShipResultsPanelSwapHeadersState * *)&ship_menu_panel)->field24[2]) {
    case 0:
        first = sprite_file_find_group(ship_hud_sprites0, 8);
        second = sprite_file_find_group(ship_hud_sprites0, 2);
        break;
    case 1:
        first = sprite_file_find_group(ship_hud_sprites0, 9);
        second = sprite_file_find_group(ship_hud_sprites0, 3);
        break;
    case 2:
        first = sprite_file_find_group(ship_hud_sprites0, 0xA);
        second = sprite_file_find_group(ship_hud_sprites0, 4);
        break;
    case 3:
        first = sprite_file_find_group(ship_hud_sprites0, 0xB);
        second = sprite_file_find_group(ship_hud_sprites0, 5);
        break;
    case 4:
        first = sprite_file_find_group(ship_hud_sprites0, 0xC);
        second = sprite_file_find_group(ship_hud_sprites0, 6);
        break;
    case 5:
        first = sprite_file_find_group(ship_hud_sprites0, 0xD);
        second = sprite_file_find_group(ship_hud_sprites0, 7);
        break;
    default:
        first = sprite_file_find_group(ship_hud_sprites0, 8);
        second = sprite_file_find_group(ship_hud_sprites0, 2);
        break;
    }

    (*(ShipResultsPanelSwapHeadersState * *)&ship_menu_panel)->field28[1] = GUEST(first);
    (*(ShipResultsPanelSwapHeadersState * *)&ship_menu_panel)->field28[2] = GUEST(second);
    ((SpriteEntry *)HOST(((SpriteGroup *)HOST((*(ShipResultsPanelSwapHeadersState * *)&ship_menu_panel)->field28[3]))->entries_04))->color_14 = 0xFF808080;
}
