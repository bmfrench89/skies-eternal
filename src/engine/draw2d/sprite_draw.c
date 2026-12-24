/*
 * sprite_draw: single sprites and flat shapes, and sprite groups drawn through a
 * texture list or the sprite ring.
 *
 * 0x801D7868 to 0x801D78EC: the flat-coloured line and box records and their drawer.
 * 0x801D7A08 to 0x801D7A90: a plain sprite (one frame of a list at a rectangle):
 *   its setters and its drawer.
 * 0x801D7C44: one textured quad from a texture list's first texture.
 * 0x801D7ED4 to 0x801D8818: a sprite group's marker quad, and a group drawn through
 *   the sprite ring (sprite_group_draw_through_ring) or a texture list (sprite_group_draw_with_texture_list), on the
 *   sprite_group.c drawers.
 * 0x801D8840 to 0x801D8AB4: stepped values (four at once, looping or ping-pong) and
 *   the one- and four-value interpolations the menus fade and slide with.
 *
 * Each drawer copies the render context out, changes it, pushes it, draws and pops
 * (draw_context.h).
 */

#include "draw_context.h"
#include "guest.h"
#include "sprite.h"
#include "sprite_quads.h"
#include "sprite_line_record.h"

typedef unsigned int u32;

typedef signed int s32;
typedef float f32;
typedef unsigned char u8;
typedef unsigned short u16;
typedef signed short s16;

typedef struct LinePoint {
    f32 x;
    f32 y;
    f32 z;
    f32 w;
} LinePoint;

typedef struct LineRecord {
    s32 kind;
    f32 depth;
    s32 active;
    u32 color;
    LinePoint first;
    LinePoint second;
} LineRecord;

typedef struct FlatRecordVertex {
    f32 x;
    f32 y;
    f32 depth;
    u32 color;
} FlatRecordVertex;

typedef struct PlainSpriteTail {
    u8 pad_00[0x34];
    f32 field_34;
    f32 field_38;
    f32 field_3c;
    f32 field_40;
    f32 field_44;
    f32 field_48;
} PlainSpriteTail;

typedef struct PlainSpriteFields {
    u16 field_00;
    u8 pad_02[2];
    f32 field_04;
    f32 field_08;
    f32 field_0c;
    s32 field_10;
    s32 field_14;
    f32 field_18;
    f32 field_1c;
    s32 field_20;
    s32 field_24;
    s32 field_28;
    s32 field_2c;
    s32 field_30;
    f32 field_34;
    f32 field_38;
    f32 field_3c;
    f32 field_40;
    f32 field_44;
    f32 field_48;
} PlainSpriteFields;

typedef struct PlainSprite {
    u16 id_00;
    u16 pad_02;
    u32 pad_04;
    f32 depth_08;
    f32 index_0C;
    u32 flags_10;
    u32 stretch_14;
    f32 scale_18;
    f32 alpha_1C;
    u32 pad_20;
    u32 color_24;
    u32 pad_28[3];
    f32 x_34;
    f32 y_38;
    f32 width_3C;
    f32 height_40;
    f32 offsetX_44;
    f32 offsetY_48;
} PlainSprite;

typedef struct ColorScale {
    f32 r, g, b, a;
} ColorScale;

typedef struct PlainSpriteRect {
    s16 width;
    s16 height;
    s16 halfWidth;
    s16 halfHeight;
    s16 left;
    s16 top;
    s16 right;
    s16 bottom;
    s16 u;
    s16 v;
} PlainSpriteRect;

typedef struct PlainSpriteDraw {
    f32 x;
    f32 y;
    f32 z;
    f32 scaleX;
    f32 scaleY;
    s32 index;
    void *owner;
    PlainSpriteRect *rect;
} PlainSpriteDraw;

typedef struct TexturedQuadVertex {
    f32 x;
    f32 y;
    f32 z;
    f32 u;
    f32 v;
    u32 color;
} TexturedQuadVertex;

typedef struct LoadedTexture {
    u32 data_00;
    u8 pad_04[0x0C];
    u32 width_10;
    u32 height_14;
} LoadedTexture;

typedef struct TextureSlot {
    u8 pad_00[0x0C];
    GuestPtr texture_0C;
} TextureSlot;

typedef struct TextureName {
    u8 pad_00[8];
    GuestPtr entries_08;
} TextureName;

typedef struct QuadTextureList {
    GuestPtr header_00;
} QuadTextureList;

typedef struct TexturedQuad {
    u16 enabled_00;
    u8 pad_02[6];
    f32 depth_08;
    u8 pad_0C[4];
    u32 flags_10;
    u32 special_14;
    f32 rgb_18;
    f32 alpha_1C;
    u32 mode_20;
    u32 colors_24[4];
    f32 texture_x_34;
    f32 texture_y_38;
    f32 width_3C;
    f32 height_40;
    f32 x_44;
    f32 y_48;
} TexturedQuad;

typedef struct MarkerQuad {
    f32 x0;
    f32 y0;
    f32 x1;
    f32 y1;
    f32 u0;
    f32 v0;
    f32 u1;
    f32 v1;
} MarkerQuad;

typedef struct ListTexture {
    unsigned char pad_00[0x20];
    u32 field_20;
} ListTexture;

typedef struct ListSlot {
    unsigned char pad_00[0xC];
    GuestPtr field_0C; /* ListTexture */
} ListSlot;

typedef struct ListName {
    unsigned char pad_00[8];
    GuestPtr field_08; /* ListSlot */
} ListName;

typedef struct ListOwner {
    GuestPtr field_00; /* ListName[] */
} ListOwner;

typedef struct RingInput12 {
    s32 type_00;
    s16 field_04;
    s16 field_06;
    f32 value_08;
} RingInput12;

typedef struct RingInput {
    s32 mode;
    s16 x;
    s16 y;
    f32 index;
} RingInput;

typedef struct SteppedValues {
    u32 flags;
    f32 base0;
    f32 base1;
    f32 base2;
    f32 base3;
    f32 reset0;
    f32 reset1;
    f32 reset2;
    f32 reset3;
    f32 step0;
    f32 step1;
    f32 step2;
    f32 step3;
    f32 current0;
    f32 current1;
    f32 current2;
    f32 current3;
    s32 count;
    s32 cursor;
    s32 delay;
} SteppedValues;

typedef struct Interpolation4Record {
    u32 active;
    f32 start_x;
    f32 start_y;
    f32 start_z;
    f32 start_w;
    f32 end_x;
    f32 end_y;
    f32 end_z;
    f32 end_w;
    f32 step_x;
    f32 step_y;
    f32 step_z;
    f32 step_w;
    f32 current_x;
    f32 current_y;
    f32 current_z;
    f32 current_w;
    u32 duration;
    u32 elapsed;
    s32 delay;
} Interpolation4Record;

typedef struct InterpolationRecord {
    u32 active;
    f32 start_value;
    u8 pad_08[0x0c];
    f32 end_value;
    u8 pad_18[0x0c];
    f32 step;
    f32 field_28;
    f32 field_2c;
    f32 field_30;
    f32 current_value;
    u8 pad_38[0x0c];
    u32 duration;
    u32 elapsed;
    s32 delay;
} InterpolationRecord;

_Static_assert(sizeof(TextureName) == 0xC, "texture name records are 12 bytes");
_Static_assert(sizeof(TextureSlot) == 0x10, "the cache slot's texture word is at +0xC");
_Static_assert(sizeof(ListName) == 0xC, "name records are 12 bytes");
_Static_assert(__builtin_offsetof(ListSlot, field_0C) == 0x0C, "the slot's texture word is +0x0C");

extern SpriteQuadVertex sprite_texture_list_quad[4];

extern void sprite_draw_record(void *sprite, s32 frame, s32 mode, f32 depth);
extern void draw_context_reapply_full(void);
extern u32 sprite_group_can_draw(SpriteGroup *group);
extern void sprite_frame_table_free(void *object);
extern void *sprite_frame_table_build(SpriteGroup *source);
extern void packed_colour_to_scaled_floats(u32, ColorScale *, f32, f32);
extern SpriteRecord *sprite_ring_next_record(void);
extern void arena_free_list0_clone(void *object);
extern void *arena_allocate_tracked(s32 size);
extern void chunk_cpu_set_four_values(ColorScale *);
extern void primitive_draw_coloured_strip_2d(FlatRecordVertex *vertices, s32 count);
extern void primitive_end_coloured_strip_2d(void);
extern void primitive_begin_coloured_strip_2d(s32 enabled);
extern void sprite_rect_draw(MarkerQuad *quad, f32 depth);
extern void sprite_rect_set_colour(u32 value);
extern void sprite_rect_bind_texture_and_colour(u32 texture, u32 material);
extern void sprite_rect_empty_stub(void);
extern void sprite_rect_begin(int value);

void sprite_fill_line( LineRecord* record, u32 color, f32 depth, f32 first_x, f32 second_x, f32 first_y, f32 second_y, f32 first_z, f32 second_z );
void sprite_fill_box(SpriteLineRecord *record, int value, float first, float x, float y, float width, float height);
f32 sprite_draw_flat_shape(SpriteLineRecord *record);
void plain_sprite_set_offset(PlainSpriteTail* record, f32 field_44, f32 field_48);
void plain_sprite_set_placement( PlainSpriteFields* record, f32 value_08, f32 value_34, f32 value_38, f32 value_3c, f32 value_40, f32 value_44, f32 value_48 );
void plain_sprite_draw(void *owner, PlainSprite *record);
void sprite_draw_textured_quad(QuadTextureList *resource, TexturedQuad *sprite);
void sprite_group_draw_marker(SpriteGroup *group, f32 z, f32 scale_rgb, f32 scale_alpha);
void sprite_rect_empty_forward(void);
int sprite_select_loaded_texture_list(ListOwner *object);
void sprite_group_draw_temporary(void *table, int field_04_wide, int field_06_wide, s32 draw_flags, s32 stretch, void *resources, f32 value_1, f32 value_2, f32 value_3, f32 value_4);
void sprite_group_draw_through_ring(SpriteGroup *table, RingInput *input, u32 flags, u32 stretch, void *owner, f32 depth, f32 rgb, f32 alpha);
void sprite_group_draw_with_texture_list(SpriteGroup *table, u32 flags, s32 mode, s32 draw_flags, u32 alternate, SpriteQuadList *resources, f32 depth, f32 unused, f32 left, f32 right);
void sprite_group_forward_marker_draw( void *table, u32 flags, u32 mode, u32 draw_flags, void *resources, f32 value0, f32 value1, f32 value2, f32 value3 );
void stepped_values_advance_four(SteppedValues* descriptor);
void stepped_values_start_four( Interpolation4Record* record, u32 duration, s32 delay, f32 start_x, f32 start_y, f32 start_z, f32 start_w, f32 end_x, f32 end_y, f32 end_z, f32 end_w );
void stepped_values_start_one( InterpolationRecord* record, u32 duration, s32 delay, f32 start_value, f32 end_value );

/* --- 0x801D7868: fill a line record --- */

void sprite_fill_line(
    LineRecord* record,
    u32 color,
    f32 depth,
    f32 first_x,
    f32 second_x,
    f32 first_y,
    f32 second_y,
    f32 first_z,
    f32 second_z
) {
    f32 zero;

    record->kind = 3;
    zero = 0.0f;
    record->depth = depth;
    record->active = 1;
    record->color = color;
    record->first.x = first_x;
    record->second.x = second_x;
    record->first.y = first_y;
    record->second.y = second_y;
    record->first.z = first_z;
    record->second.z = second_z;
    record->first.w = zero;
    record->second.w = zero;
}

/* --- 0x801D78A8: fill a box record --- */

void sprite_fill_box(SpriteLineRecord *record, int value, float first,
                 float x, float y, float width, float height) {
    float right = x + width;
    float bottom = y + height;

    record->kind = 4;
    record->depth = first;
    record->enabled = 1;
    record->color_s32 = value;
    record->x_10[0] = x;
    record->y_20[0] = y;
    record->x_10[1] = right;
    record->y_20[1] = y;
    record->x_10[2] = right;
    record->y_20[2] = bottom;
    record->x_10[3] = x;
    record->y_20[3] = bottom;
}

/* --- 0x801D78EC: draw a flat-coloured triangle or quad record --- */

/*
 * Departure from the decomp: the
 * record is 0x30 bytes as its writers fill it (sprite_fill_line for a triangle, sprite_fill_box
 * for a box): kind, depth, the enabled word at +0x08, the colour at +0x0C, then four x
 * and four y coordinates. The decomp declared the enabled word a pointer, which moved
 * the colour and every coordinate 4 bytes on the host: the world map's island label
 * (map_screen_location_label) drew its pointer triangle from the wrong corners, in a colour made of a
 * coordinate's bits, where retail draws it transparent until a label fades in.
 * Port rule: preserve retail ABI and data assumptions.
 *
 * Kind 3 draws the triangle (x0,y0), (x1,y1), (x2,y2); any other kind the quad
 * (x0,y0), (x3,y3), (x1,y1), (x2,y2); both at depth screen_depth_map_range(depth), through GX
 * preset 4 with the enabled word (primitive_begin_coloured_strip_2d). Returns the record's depth.
 */

/*
 * sprite_draw_flat_shape: draws a flat-coloured triangle or quad from a 0x30-byte record.
 *
 * Game: draws the pointer triangle under the world map's island label on the Map screen
 *   (map_screen_location_label); retail draws it at alpha 0 until a label fades in.
 * In: record (kind +0x00, depth +0x04, enabled word +0x08, colour +0x0C, x[4] +0x10, y[4]
 *   +0x20), filled by sprite_fill_line (triangle) or sprite_fill_box (box).
 * Out: the record's depth, unconverted.
 * Side effects: submits 3 vertices for kind 3, else 4, at depth screen_depth_map_range(depth) through GX
 *   preset 4 with the enabled word (primitive_begin_coloured_strip_2d, primitive_draw_coloured_strip_2d, primitive_end_coloured_strip_2d).
 * Confirmed: after the Map screen stopped crashing it drew two brown triangles Dolphin
 *   doesn't; skipping draw calls one at a time found this record's +0x08 word declared a
 *   pointer, so colour and coordinates were read 4 bytes late (PR #76;
 *   the development notes "Open every screen a new scene offers before calling it done").
 */
f32 sprite_draw_flat_shape(SpriteLineRecord *record) {
    static const int order[2][4] = {{0, 1, 2, 0}, {0, 3, 1, 2}};
    FlatRecordVertex vertices[4];
    f32 depth = screen_depth_map_range(record->depth);
    s32 count = record->kind_u32 == 3 ? 3 : 4;
    const int *corners = order[record->kind_u32 == 3 ? 0 : 1];
    s32 i;

    for (i = 0; i < count; i++) {
        vertices[i].x = record->x_10[corners[i]];
        vertices[i].y = record->y_20[corners[i]];
        vertices[i].depth = depth;
        vertices[i].color = record->color;
    }
    primitive_begin_coloured_strip_2d(record->enabled);
    primitive_draw_coloured_strip_2d(vertices, count);
    primitive_end_coloured_strip_2d();
    return record->depth;
}

/* --- 0x801D7A08: set a plain sprite's offset --- */

void plain_sprite_set_offset(PlainSpriteTail* record, f32 field_44, f32 field_48) {
    record->field_44 = field_44;
    record->field_48 = field_48;
}

/* --- 0x801D7A14: set a plain sprite's rectangle --- */

/*
 * plain_sprite_set_rectangle: set a plain sprite's rectangle.
 *
 * Game: stores four floats at +0x34 to +0x40 of the sprite's tail. The sonar map passes a texture
 *   rectangle (u0, v0, u1, v1).
 * In: the sprite tail, four floats.
 * Out: none.
 * Side effects: writes the sprite.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void plain_sprite_set_rectangle(
    PlainSpriteTail* record,
    f32 field_34,
    f32 field_38,
    f32 field_3c,
    f32 field_40
) {
    record->field_34 = field_34;
    record->field_38 = field_38;
    record->field_3c = field_3c;
    record->field_40 = field_40;
}

/* --- 0x801D7A28: set a plain sprite's depth, rectangle and offset --- */

void plain_sprite_set_placement(
    PlainSpriteFields* record,
    f32 value_08,
    f32 value_34,
    f32 value_38,
    f32 value_3c,
    f32 value_40,
    f32 value_44,
    f32 value_48
) {
    record->field_00 = 1;
    record->field_04 = 256.0f;
    record->field_08 = value_08;
    record->field_0c = 0.0f;
    record->field_10 = 0;
    record->field_14 = 0;
    record->field_18 = 1.0f;
    record->field_1c = 1.0f;
    record->field_20 = 1;
    record->field_24 = -1;
    record->field_28 = -1;
    record->field_2c = -1;
    record->field_30 = -1;
    record->field_34 = value_34;
    record->field_38 = value_38;
    record->field_3c = value_3c;
    record->field_40 = value_40;
    record->field_44 = value_44;
    record->field_48 = value_48;
}

/* --- 0x801D7A90: draw a plain sprite --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */

void plain_sprite_draw(void *owner, PlainSprite *record)
{
    DrawContext context;
    PlainSpriteDraw sprite;
    PlainSpriteRect rect;
    ColorScale color;

    if (owner == 0) {
        return;
    }
    if (record->id_00 == 0) {
        return;
    }
    draw_context_init_default(&context);
    context.value |= record->flags_10;
    if (record->stretch_14 != 0) {
        context.blend_source = 8;
        context.blend_destination = 10;
    }
    draw_context_push(&context);
    rect.width = (s32)record->width_3C;
    rect.height = (s32)record->height_40;
    rect.halfWidth = (s32)(record->width_3C / 2.0f);
    rect.halfHeight = (s32)(record->height_40 / 2.0f);
    rect.left = (s32)record->x_34;
    rect.top = (s32)record->y_38;
    rect.right = (s32)(record->x_34 + record->width_3C);
    rect.bottom = (s32)(record->y_38 + record->height_40);
    rect.u = 0;
    rect.v = 0;
    sprite.owner = owner;
    sprite.index = (s32)record->index_0C;
    sprite.scaleX = 1.0f;
    sprite.scaleY = 1.0f;
    sprite.x = record->width_3C / 2.0f + record->offsetX_44;
    sprite.y = record->height_40 / 2.0f + record->offsetY_48;
    sprite.rect = &rect;
    packed_colour_to_scaled_floats(record->color_24, &color, record->scale_18, record->alpha_1C);
    chunk_cpu_set_four_values(&color);
    sprite_draw_record(&sprite, 0, 0x23, screen_depth_map_range(record->depth_08));
    draw_context_pop(0);
    draw_context_reapply_full();
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x801D7C44: draw one textured sprite quad from a texture list's first texture --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Departure from the decomp: the texture list (model file data or a record that
 * embeds one), its 12-byte name records and the texture cache's slot keep their
 * retail layout, so the list's entry word, the name record's resource word and the
 * slot's texture word hold guest addresses (guest.h) and are read through HOST();
 * the texture's first word is its cache key, a u32 that render_texture_bind_by_key takes as such.
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * Returns for a null list or a disabled sprite. Otherwise it opens a render record
 * (draw_context_init_default, draw_context_push) with the sprite's flags (and blend modes 8/0xA when
 * special), selects the list (render_texture_select_list), binds its first texture by key
 * (render_texture_bind_by_key), shades the four corner colours (packed_colour_scale_bytes), and draws the quad at
 * the sprite's depth with texture coordinates scaled by the texture's size
 * (primitive_textured_strip_2d), then closes the record (draw_context_pop, draw_context_reapply_full).
 */

static inline u32 pack_colour(const u8 *bytes)
{
    return ((u32)bytes[0] << 24) + ((u32)bytes[1] << 16) + ((u32)bytes[2] << 8) + bytes[3];
}

static inline LoadedTexture *first_texture(QuadTextureList *resource)
{
    return HOST(((TextureSlot *)HOST(((TextureName *)HOST(resource->header_00))->entries_08))->texture_0C);
}

void sprite_draw_textured_quad(QuadTextureList *resource, TexturedQuad *sprite)
{
    u8 bytes[4];
    u32 record[10];
    TexturedQuadVertex vertices[4];
    LoadedTexture *texture;
    u32 color0;
    u32 color1;
    u32 color2;
    u32 color3;
    f32 depth;
    u32 value;
    f32 z;
    f32 scale_u;
    f32 scale_v;

    if (resource == 0) {
        return;
    }
    if (sprite->enabled_00 == 0) {
        return;
    }
    draw_context_init_default(record);
    record[2] |= sprite->flags_10;
    if (sprite->special_14 != 0) {
        record[7] = 8;
        record[8] = 0xA;
    }
    draw_context_push(record);
    render_texture_select_list(resource);
    texture = first_texture(resource);
    render_texture_bind_by_key(texture->data_00);
    depth = sprite->depth_08;
    value = sprite->colors_24[0];
    packed_colour_scale_bytes(value, bytes, sprite->rgb_18, sprite->alpha_1C);
    color0 = pack_colour(bytes);
    value = sprite->colors_24[1];
    packed_colour_scale_bytes(value, bytes, sprite->rgb_18, sprite->alpha_1C);
    color1 = pack_colour(bytes);
    value = sprite->colors_24[2];
    packed_colour_scale_bytes(value, bytes, sprite->rgb_18, sprite->alpha_1C);
    color2 = pack_colour(bytes);
    value = sprite->colors_24[3];
    packed_colour_scale_bytes(value, bytes, sprite->rgb_18, sprite->alpha_1C);
    color3 = pack_colour(bytes);
    z = screen_depth_map_range(depth);
    value = texture->width_10;
    scale_u = 1.0f / (f32)value;
    value = texture->height_14;
    scale_v = 1.0f / (f32)value;
    vertices[0].x = sprite->x_44;
    vertices[0].y = sprite->y_48;
    vertices[0].z = z;
    vertices[0].u = scale_u * sprite->texture_x_34;
    vertices[0].v = scale_v * sprite->texture_y_38;
    vertices[0].color = color0;
    vertices[2].x = sprite->x_44 + sprite->width_3C;
    vertices[2].y = sprite->y_48;
    vertices[2].z = z;
    vertices[2].u = scale_u * (sprite->texture_x_34 + sprite->width_3C);
    vertices[2].v = scale_v * sprite->texture_y_38;
    vertices[2].color = color2;
    vertices[3].x = sprite->x_44 + sprite->width_3C;
    vertices[3].y = sprite->y_48 + sprite->height_40;
    vertices[3].z = z;
    vertices[3].u = scale_u * (sprite->texture_x_34 + sprite->width_3C);
    vertices[3].v = scale_v * (sprite->texture_y_38 + sprite->height_40);
    vertices[3].color = color3;
    vertices[1].x = sprite->x_44;
    vertices[1].y = sprite->y_48 + sprite->height_40;
    vertices[1].z = z;
    vertices[1].u = scale_u * sprite->texture_x_34;
    vertices[1].v = scale_v * (sprite->texture_y_38 + sprite->height_40);
    vertices[1].color = color1;
    primitive_textured_strip_2d(vertices, 4, sprite->mode_20);
    draw_context_pop(0);
    draw_context_reapply_full();
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x801D7ED4: draw a sprite group's marker quad --- */

/*
 * Departure from the decomp: the group keeps its retail layout (sprite.h), so its texture records
 * and entries (+0x00, +0x04) are guest addresses and its origin is at +0x14/+0x18, as
 * the world map's markers pass it (src/game/field/fn_800F04C8.c). The decomp's view read the
 * two words as one 8-byte pointer and the origin 8 bytes late.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * With a drawable group (sprite_group_can_draw), clamps the depth and the colour scales, scales
 * the entry's colour (packed_colour_scale_bytes) for the draw and draws its rectangle at the group's
 * origin with its texture record's UVs (sprite_rect_set_colour, sprite_rect_bind_texture_and_colour, sprite_rect_draw); the
 * entry's colour is restored after.
 */

/*
 * sprite_group_draw_marker: draws a sprite group's first entry as one marker quad.
 *
 * Game: draws the route markers on the world map's Map screen (route_camera_marker_grid_draw draws the 21
 *   route markers of worldmap_marker_sprite_indices, each by its route's state).
 * In: group, a sprite group (retail layout, sprite.h; origin +0x14/+0x18); z, the depth;
 *   scale_rgb and scale_alpha, colour scales (clamped against lbl_8034BE28 and the shared
 *   bounds).
 * Out: nothing.
 * Side effects: draws the quad with the texture record's UVs (sprite_rect_set_colour, sprite_rect_bind_texture_and_colour,
 *   sprite_rect_draw); swaps the entry's colour for the scaled one during the draw and restores
 *   it.
 * Confirmed: the Map screen from Shrine Island's menu draws as Dolphin does after the
 *   sprite-group units were fixed (PR #76; the development notes "Open every screen a new
 *   scene offers before calling it done").
 */
void sprite_group_draw_marker(SpriteGroup *group, f32 z, f32 scale_rgb, f32 scale_alpha) {
    u8 color_bytes[4];
    MarkerQuad quad;
    f32 depth;
    u32 old_material;
    SpriteTexture *source;
    SpriteEntry *model;
    u32 color;

    if (sprite_group_can_draw(group) == 0) {
        return;
    }
    if (z > -1.0f) {
        z = -1.0f;
    }
    if (scale_rgb < 0.0f) {
        scale_rgb = 0.0f;
    }
    if (scale_alpha < 0.0f) {
        scale_alpha = 0.0f;
    }
    if (1.0f < scale_alpha) {
        scale_alpha = 1.0f;
    }
    depth = screen_depth_map_range(z);
    model = (SpriteEntry *)HOST(group->entries_04);
    old_material = model->color_14;
    source = (SpriteTexture *)HOST(group->textures_00) + model->texture_00;
    packed_colour_scale_bytes(old_material, color_bytes, scale_rgb, scale_alpha);
    color = ((u32)color_bytes[0] << 24) + ((u32)color_bytes[1] << 16) + ((u32)color_bytes[2] << 8) + color_bytes[3];
    model->color_14 = color;
    quad.x0 = group->origin_x_14 + model->x0_04;
    quad.y0 = group->origin_y_18 + model->y0_08;
    quad.x1 = group->origin_x_14 + model->x1_0C;
    quad.y1 = group->origin_y_18 + model->y1_10;
    quad.u0 = source->u0_04;
    quad.v0 = source->v0_08;
    quad.u1 = source->u1_0C;
    quad.v1 = source->v1_10;
    sprite_rect_set_colour(model->color_14);
    sprite_rect_bind_texture_and_colour((u32)source->key_00, model->color_14);
    sprite_rect_draw(&quad, depth);
    model->color_14 = old_material;
}

/* --- 0x801D8080: forward to sprite_rect_empty_stub --- */

void sprite_rect_empty_forward(void) {
    sprite_rect_empty_stub();
}

/* --- 0x801D80A0: select a texture list whose first texture is loaded --- */

#define LEVEL1(object) ((ListName *)HOST((object)->field_00))

#define LEVEL2(object) ((ListSlot *)HOST(LEVEL1(object)->field_08))

#define LEVEL3(object) ((ListTexture *)HOST(LEVEL2(object)->field_0C))

/*
 * Departure from the decomp: the texture list (a model file's NJTL list, model_data.h) and its 12-byte
 * name records keep their retail layout, as texture_cache_register_list registers them, so the list's
 * names word, a record's cache-slot word (+0x08) and the slot's texture word (+0x0C)
 * hold guest addresses (guest.h), read through HOST(), as in sprite_draw_textured_quad; the decomp's
 * views read 8-byte pointers at host +0x00, +0x08 and +0x10.
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * Returns 0 unless the list, its first name record's cache slot, the slot's texture and
 * the texture's +0x20 word are all set; otherwise selects the list (render_texture_select_list), sets
 * up the texture state (sprite_rect_begin(1), sprite_rect_bind_texture_and_colour(0, -1)) and returns 1.
 */

/* A texture cache slot: the texture at +0x0C. */

/* A 12-byte name record: the cache slot at +0x08. */

/* A texture list: the name records at +0x00. */

int sprite_select_loaded_texture_list(ListOwner *object)
{
    int result = 0;

    if (object != 0 && object->field_00 != 0 &&
        LEVEL1(object)->field_08 != 0 &&
        LEVEL2(object)->field_0C != 0 &&
        LEVEL3(object)->field_20 != 0) {
        render_texture_select_list(object);
        sprite_rect_begin(1);
        sprite_rect_bind_texture_and_colour(0, -1);
        result = 1;
    }
    return result;
}

/* --- 0x801D8118: draw a sprite group through a temporary 0xC-byte record --- */

/*
 * Departure from the decomp: the sprite group (table) and the owner passed on to sprite_group_draw_through_ring
 * (resources, a model file's first-record texture list from route_marker_draw_coordinator) are pointers, where
 * the decomp passed them as s32 words, truncating the host addresses.
 * Port rule: preserve retail ABI and data assumptions.
 *
 * Allocates a 0xC-byte record {0x23, field_04, field_06, value_2}, draws the group
 * through sprite_group_draw_through_ring with it, the two words, the owner and the other three values, and
 * frees it.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

void sprite_group_draw_temporary(void *table, int field_04_wide, int field_06_wide, s32 draw_flags, s32 stretch,
                 void *resources, f32 value_1, f32 value_2, f32 value_3,
                 f32 value_4) {
    s16 field_04 = (s16)field_04_wide; s16 field_06 = (s16)field_06_wide; /* skies: narrowed on entry, as on PowerPC */
    RingInput12 *record = arena_allocate_tracked(0xC);

    record->field_04 = field_04;
    record->field_06 = field_06;
    record->type_00 = 0x23;
    record->value_08 = value_2;
    sprite_group_draw_through_ring(table, record, draw_flags, stretch, resources, value_1, value_3, value_4);
    arena_free_list0_clone(record);
}

/* --- 0x801D81C0: draw a sprite group through the sprite ring --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Departure from the decomp: the group keeps its retail layout (sprite.h), its texture records and entries
 * (+0x00, +0x04) guest addresses, its count at +0x08 and its origin at +0x14/+0x18. The
 * decomp's view read the two words as one 8-byte pointer and the count and origin 8
 * bytes late. The sprite records it writes stay in the host layout sprite_draw_record reads
 * (sprite.h).
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * With a drawable group (sprite_group_can_draw), builds its frame table (sprite_frame_table_build), sets the
 * render context's flags (and the stretch blend), clamps the depth and colour scales,
 * then for each entry takes a ring slot (sprite_ring_next_record), fills it at the entry's centre
 * with the input's pivot and frame, sets the entry's scaled colour (packed_colour_to_scaled_floats,
 * chunk_cpu_set_four_values) and draws it (sprite_draw_record) at depth screen_depth_map_range(depth + step * i); frees the frame table
 * (sprite_frame_table_free).
 */

/*
 * sprite_group_draw_through_ring: draws every entry of a sprite group through the sprite ring.
 *
 * Game: 2D sprites with a pivot and frame per entry (called through sprite_group_draw_temporary); one of the
 *   sprite-group drawers on the world map's Map screen path (inferred from PR #76's fix list).
 * In: table, the sprite group (retail layout, sprite.h); input, the pivot/half-size and
 *   frame record; flags and stretch (stretch blend 8/10) for the render state; owner; depth
 *   (clamped to lbl_8034BE28), rgb and alpha scales (clamped).
 * Out: nothing.
 * Side effects: allocates and frees a frame table (sprite_frame_table_build, sprite_frame_table_free); pushes a render
 *   state; takes a sprite-ring slot per entry (sprite_ring_next_record) and submits it (sprite_draw_record) at
 *   depth screen_depth_map_range(depth + step * i); resets the render mode after.
 * Confirmed: read from code; fixed with the sprite-group units when the Map screen from
 *   Shrine Island's menu crashed (PR #76; the development notes "Open every screen a new
 *   scene offers before calling it done"). Which screens draw through it is not recorded.
 */
void sprite_group_draw_through_ring(SpriteGroup *table, RingInput *input, u32 flags, u32 stretch,
                 void *owner, f32 depth, f32 rgb, f32 alpha)
{
    DrawContext context;
    ColorScale color;
    s32 i;
    SpriteRecord *sprite;
    SpriteFrame *rects;
    SpriteEntry *entries;

    if (sprite_group_can_draw(table) == 0) {
        return;
    }
    rects = (SpriteFrame *)sprite_frame_table_build(table);
    draw_context_init_default(&context);
    context.value |= flags;
    if (stretch == 1) {
        context.blend_source = 8;
        context.blend_destination = 10;
    }
    draw_context_push(&context);
    if (depth > -1.0f) {
        depth = -1.0f;
    }
    if (rgb < 0.0f) {
        rgb = 0.0f;
    }
    if (alpha < 0.0f) {
        alpha = 0.0f;
    }
    if (1.0f < alpha) {
        alpha = 1.0f;
    }
    entries = (SpriteEntry *)HOST(table->entries_04);
    for (i = 0; (u32)i < table->count_08; i++) {
        sprite = sprite_ring_next_record();
        sprite->texture_18 = owner;
        sprite->angle_14 = (s32)input->index;
        sprite->scale_x_0C = 1.0f;
        sprite->scale_y_10 = 1.0f;
        sprite->frames_1C = rects;
        sprite->frames_1C->half_w_04 = input->x;
        sprite->frames_1C->half_h_06 = input->y;
        sprite->x_00 = table->origin_x_14 + entries[i].x0_04 + rects[i].half_w_04;
        sprite->y_04 = table->origin_y_18 + entries[i].y0_08 + rects[i].half_h_06;
        packed_colour_to_scaled_floats(entries[i].color_14, &color, rgb, alpha);
        chunk_cpu_set_four_values(&color);
        sprite_draw_record(sprite, i, input->mode, screen_depth_map_range(0.0001f * (f32)i + depth));
    }
    draw_context_pop(0);
    draw_context_reapply_full();
    sprite_frame_table_free(rects);
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x801D843C: draw a sprite group through a texture list --- */

/*
 * Departure from the decomp: the group keeps its retail layout (sprite.h), its texture records and
 * entries (+0x00, +0x04) guest addresses, and so do the texture list, its name records
 * and the cache's records (sprite_quads.h): list -> name record (+0x00) -> cache record
 * (+0x08) -> slot (+0x0C), the slot's first word the texture key render_texture_bind_by_key binds. The
 * decomp's view read the group's two words as one 8-byte pointer; choosing Shrine Island
 * from the world map's island menu (text_object_draw, mode 3) faulted on it.
 * Port rule: preserve retail ABI and data assumptions; decision 0008.
 *
 * With a drawable group (sprite_group_can_draw), sets the render context's flags and blend mode,
 * clamps the depth and colour scales and binds the list (render_texture_select_list); then for each
 * entry, binds its texture and draws its quad at depth screen_depth_map_range(depth + 0.0x * i)
 * (or, with `alternate`, mirrored), its colour scaled for the draw and restored after.
 * A missing list, cache record or slot ends the draw.
 */

#pragma STDC FP_CONTRACT ON /* retail: #pragma fp_contract on (decision 0013) */
/*
 * sprite_group_draw_with_texture_list: draws a sprite group as textured quads through a texture list.
 *
 * Game: draws the panels of the world map's Map screen, opened from an island's menu
 *   (text_object_draw, mode 3); called through sprite_group_forward_marker_draw.
 * In: table, the sprite group (retail layout); flags, ORed into the render state; mode, the
 *   blend pair (1 to 3); draw_flags for each packet; alternate, draws the quads mirrored;
 *   resources, the texture list (retail layout, sprite_quads.h); depth (clamped), each entry
 *   lbl_8034BE38 deeper; left and right colour scales (clamped to 0..lbl_8034BE18).
 * Out: nothing.
 * Side effects: pushes and pops a render state; binds the list and each entry's texture;
 *   submits a quad packet per entry (primitive_textured_strip_2d), the entry's colour scaled for the draw and
 *   restored after.
 * Confirmed: opening the Map from Shrine Island's menu crashed here on 0x43e0000000000006, the
 *   group's two words read as one 8-byte pointer; with it and three sibling units fixed the
 *   Map draws as Dolphin does (PR #76; the development notes "Open every screen a new scene
 *   offers before calling it done").
 */
void sprite_group_draw_with_texture_list(SpriteGroup *table, u32 flags, s32 mode, s32 draw_flags,
                 u32 alternate, SpriteQuadList *resources, f32 depth,
                 f32 unused, f32 left, f32 right)
{
    u32 original_color;
    s32 i;
    SpriteQuadVertex *packet;
    SpriteTexture *source;
    SpriteEntry *entries;
    u32 color;
    DrawContext context;
    SpriteQuadCacheRecord *resource;
    f32 offset;
    f32 add_x;
    f32 add_y;
    f32 depth_value;
    u8 color_bytes[4];

    (void)unused;
    if (sprite_group_can_draw(table) == 0) {
        return;
    }

    draw_context_init_default(&context);
    context.value |= flags;
    switch (mode) {
    case 1: context.blend_source=8; context.blend_destination=10; break;
    case 2: context.blend_source=3; context.blend_destination=8; break;
    case 3: context.blend_source=3; context.blend_destination=4; break;
    }
    draw_context_push(&context);

    if (depth > -1.0f) {
        depth = -1.0f;
    }
    if (left < 0.0f) {
        left = 0.0f;
    }
    if (right < 0.0f) {
        right = 0.0f;
    }
    if (1.0f < right) {
        right = 1.0f;
    }

    if (resources == 0) {
        draw_context_pop(0);
        draw_context_reapply_full();
        return;
    }

    render_texture_select_list(resources);
    packet = sprite_texture_list_quad;
    for (i = 0; (u32)i < table->count_08; i++) {
        SpriteQuadName *names = (SpriteQuadName *)HOST(resources->names_00);

        if (alternate == 0) {
            add_x = 0.0f;
            add_y = 1.0f;
        } else {
            add_x = 32.0f;
            add_y = 0.9090909f;
        }

        offset = 0.05f * (f32)i + depth;
        entries = (SpriteEntry *)HOST(table->entries_04) + i;
        source = (SpriteTexture *)HOST(table->textures_00) + entries->texture_00;
        resource = (SpriteQuadCacheRecord *)HOST(names[source->key_00].record_08);
        if (resource == 0) {
            draw_context_pop(0);
            draw_context_reapply_full();
            return;
        }
        if (resource->slot_0C == 0) {
            draw_context_pop(0);
            draw_context_reapply_full();
            return;
        }

        original_color = entries->color_14;
        packed_colour_scale_bytes(original_color, color_bytes, left, right);
        color = ((u32)color_bytes[0] << 24) + ((u32)color_bytes[1] << 16) +
                ((u32)color_bytes[2] << 8) + color_bytes[3];
        entries->color_14 = color;
        packet[0].x = table->origin_x_14 + entries->x0_04 + add_x;
        packet[0].y = table->origin_y_18 + entries->y0_08;
        packet[0].u = source->u0_04;
        packet[0].v = source->v0_08;
        packet[1].x = packet[0].x;
        packet[1].y = table->origin_y_18 + entries->y1_10;
        packet[1].u = packet[0].u;
        packet[1].v = source->v1_10;
        packet[2].x = add_y * (table->origin_x_14 + entries->x1_0C);
        packet[2].y = packet[0].y;
        packet[2].u = source->u1_0C;
        packet[2].v = packet[0].v;
        packet[3].x = packet[2].x;
        packet[3].y = packet[1].y;
        packet[3].u = packet[2].u;
        packet[3].v = packet[1].v;
        depth_value = screen_depth_map_range(offset);
        packet[0].x = packet[0].x * add_y + add_x;
        packet[0].z = depth_value;
        packet[0].color = entries->color_14;
        packet[1].x = packet[1].x * add_y + add_x;
        packet[1].z = depth_value;
        packet[1].color = entries->color_14;
        packet[2].x = packet[2].x * add_y + add_x;
        packet[2].z = depth_value;
        packet[2].color = entries->color_14;
        packet[3].x = packet[3].x * add_y + add_x;
        packet[3].z = depth_value;
        packet[3].color = entries->color_14;
        render_texture_bind_by_key(*(u32 *)HOST(resource->slot_0C));
        primitive_textured_strip_2d(packet, 4, draw_flags);
        entries->color_14 = original_color;
    }

    draw_context_pop(0);
    draw_context_reapply_full();
}
#pragma STDC FP_CONTRACT DEFAULT /* retail: #pragma fp_contract reset (decision 0013) */

/* --- 0x801D8818: forward a marker draw to sprite_group_draw_with_texture_list --- */

/*
 * Departure from the decomp: the
 * sprite group (table) and the texture list (resources, a model file's first-record list from
 * text_object_draw) are passed as pointers, where the decomp passed them as u32 words,
 * truncating the host addresses.
 * Port rule: preserve retail ABI and data assumptions.
 *
 * Calls sprite_group_draw_with_texture_list with the five words and four floats, inserting 0 as its fifth word
 * before the texture list.
 */

void sprite_group_forward_marker_draw(
    void *table,
    u32 flags,
    u32 mode,
    u32 draw_flags,
    void *resources,
    f32 value0,
    f32 value1,
    f32 value2,
    f32 value3
) {
    sprite_group_draw_with_texture_list(table, flags, mode, draw_flags, 0, resources, value0, value1, value2, value3);
}

/* --- 0x801D8840: advance four stepped values --- */

void stepped_values_advance_four(SteppedValues* descriptor) {
    u32 flags;
    u16 reset_current;

    flags = descriptor->flags;
    reset_current = 0;

    if (flags & 0x80) {
        descriptor->delay = 0;
        reset_current = 1;
        descriptor->flags &= ~0x81;
    } else if (flags & 1) {
        if (descriptor->delay > 0) {
            descriptor->delay--;
        } else if (descriptor->cursor < descriptor->count) {
            if (flags & 8) {
                descriptor->current0 += descriptor->step0;
                descriptor->current1 += descriptor->step1;
                descriptor->current2 += descriptor->step2;
                descriptor->current3 += descriptor->step3;
            } else {
                descriptor->current0 -= descriptor->step0;
                descriptor->current1 -= descriptor->step1;
                descriptor->current2 -= descriptor->step2;
                descriptor->current3 -= descriptor->step3;
            }
            descriptor->cursor++;
        } else if (flags & 2) {
            if (!(flags & 4)) {
                descriptor->current0 = descriptor->base0;
                descriptor->current1 = descriptor->base1;
                descriptor->current2 = descriptor->base2;
                descriptor->current3 = descriptor->base3;
            } else if (flags & 8) {
                descriptor->flags = flags & ~8;
            } else {
                descriptor->flags = flags | 8;
            }
            descriptor->cursor = 0;
        } else {
            descriptor->flags = flags & ~1;
            reset_current = 1;
        }
    }

    if (reset_current == 1) {
        descriptor->current0 = descriptor->reset0;
        descriptor->current1 = descriptor->reset1;
        descriptor->current2 = descriptor->reset2;
        descriptor->current3 = descriptor->reset3;
    }
}

/* --- 0x801D89D4: start a four-value interpolation --- */

void stepped_values_start_four(
    Interpolation4Record* record,
    u32 duration,
    s32 delay,
    f32 start_x,
    f32 start_y,
    f32 start_z,
    f32 start_w,
    f32 end_x,
    f32 end_y,
    f32 end_z,
    f32 end_w
) {
    record->elapsed = 0;
    if (duration == 0) {
        record->duration = 1;
    } else {
        record->duration = duration;
    }
    record->delay = delay;
    record->start_x = start_x;
    record->current_x = start_x;
    record->start_y = start_y;
    record->current_y = start_y;
    record->start_z = start_z;
    record->current_z = start_z;
    record->start_w = start_w;
    record->current_w = start_w;
    record->end_x = end_x;
    record->end_y = end_y;
    record->end_z = end_z;
    record->end_w = end_w;
    record->step_x = (start_x - end_x) / (f32)duration;
    record->step_y = (start_y - end_y) / (f32)duration;
    record->step_z = (start_z - end_z) / (f32)duration;
    record->step_w = (start_w - end_w) / (f32)duration;
    record->active = 1;
}

/* --- 0x801D8AB4: start a one-value interpolation --- */

void stepped_values_start_one(
    InterpolationRecord* record,
    u32 duration,
    s32 delay,
    f32 start_value,
    f32 end_value
) {
    record->elapsed = 0;
    if (duration == 0) {
        record->duration = 1;
    } else {
        record->duration = duration;
    }
    record->delay = delay;
    record->start_value = start_value;
    record->current_value = start_value;
    record->end_value = end_value;
    record->step = (start_value - end_value) / (f32)duration;
    record->field_28 = 0.0f;
    record->field_2c = 0.0f;
    record->field_30 = 0.0f;
    record->active = 1;
}
