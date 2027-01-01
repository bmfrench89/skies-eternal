/*
 * material: what a model's material and texture chunks do to the render state.
 *
 * The strip walkers (chunk_cpu.c and the chunk drawers) call these as they meet a
 * model's state chunks: a blend chunk (material_apply_blend_chunk) and a material chunk
 * (material_apply_material_chunk: up to three colours, and the blend factors in its flags) set the
 * blend, a texture chunk (material_bind_list_texture) binds a texture of the current list with the
 * chunk's wrapping and filter, and before a strip is drawn material_set_lit_channels or material_set_unlit_channels
 * sets the lighting channels for a lit or unlit model. The renderer also has a
 * default texture (material_setup_default_texture sets it up, material_bind_default_texture binds it) that models draw
 * with instead of their own while models_use_default_texture is set.
 *
 * The functions are in retail address order (0x8029CE6C to 0x8029DA24) and still
 * carry their address names. A comment that begins "Override for" says what the port
 * changed from the decomp's source.
 */

#include "guest.h"
#include "texture_data.h"
#include "render_texture.h"
#include "render_state.h"
#include "render_light.h"
#include "scene_diffuse_offset.h"
#include "scene_hooks.h"
#include "rock_hooks.h"

typedef signed int s32;
typedef unsigned short u16;
typedef unsigned int u32;
typedef unsigned char u8;
typedef signed short s16;

/* The hardware blend factor for each three-bit code of a chunk's flags. */
typedef struct BlendFactorTable {
    u32 values[12];
} BlendFactorTable;

extern BlendFactorTable blend_factor_table;
extern unsigned char default_image[];   /* the built-in default image */
extern SceneDiffuseOffset scene_diffuse_offset;            /* a colour added to (flag 0x20) or replacing (0x10) a material's first */
extern TextureImage default_texture_header;      /* the default texture; its hardware object is simple_light1_gx_light0, right after its 0x20 bytes */
extern u32 tlut_embedded_256_slot, tlut_embedded_16_slot, tlut_external_16_base, tlut_external_256_base;
extern s32 texture_palette_upload_on;
extern int alpha_compare_0;
extern int alpha_compare_1;
extern void *z_compare_before_texture_no_alpha;
extern int alpha_compare_0_no_alpha;
extern int alpha_compare_1_no_alpha;
extern void *matrix_stack_top;             /* the current matrix (matrix.c) */
extern u32 material_blend_override;               /* the blend bits material_set_blend_override sets */
extern s32 chunk_draw_flags;               /* the drawers' control flags (chunk_cpu.c) */
extern void *z_compare_before_texture;
extern unsigned char alpha_ref_0;
extern int alpha_compare_op;
extern unsigned char alpha_ref_1;
extern unsigned char alpha_ref_0_no_alpha;
extern int alpha_compare_op_no_alpha;
extern unsigned char alpha_ref_1_no_alpha;
extern s32 loaded_position_matrix;
extern void (*texture_lod_hook)(u32);      /* the texture LOD hook */
extern int models_use_default_texture;

extern void fn_80238B60(void *first, void *second, void *output);
extern void fn_8024FA9C(u32 value);
extern void fn_8024FAE0(s32 slot, u8 value, u32 arg2, u32 mode, u32 arg4, u32 arg5, u32 arg6);
extern void fn_8024FDD0(void *, void *, u16, u16, u32, u32, u32, u8);

/* --lip-sync (src/features/dialogue/lip_sync.c, docs/lip-sync.md): a port addition. */
extern int skies_lip_sync_enabled;
extern int skies_lip_sync_bind(const TextureName *name, const TextureImage *image, void *object, int wrap_s,
                               int wrap_t);
extern void fn_80250044(void *, void *, u16, u16, u32, u32, u32, u8, u32);
extern void fn_8025008C(void *, u32, u32, float, float, float, u8, u8, u32);
extern void fn_802504A4(void *, u32);
extern void fn_802504F8(void *, void *, u32, u16);
extern void fn_80250540(void *, u32);
extern void fn_80251A58(int blend_type, int arg1, int arg2, int logic_op);
extern void render_set_texture_filter(int value_wide);
extern s32 render_texture_format_and_size(TextureImage *state, u32 width, u32 height, u32 flags);
extern void render_texture_init_gx_object(TextureImage *texture, u32 unit);
extern void colour_pack_argb_to_rgba(const float *color, u8 *bytes);
extern void colour_unpack_rgba_to_argb(const u8 *bytes, float *color);

/* --- 0x8029CE6C: set one of two sets of five draw parameters --- */

void material_set_draw_parameters(int a, int b_wide, int c, int d, int e_wide, int slot) { unsigned char b = (unsigned char)b_wide; unsigned char e = (unsigned char)e_wide; /* skies: narrowed on entry, as on PowerPC */
    if (slot != 0) {
        alpha_compare_0 = a;
        alpha_ref_0 = b;
        alpha_compare_op = c;
        alpha_compare_1 = d;
        alpha_ref_1 = e;
        return;
    }

    alpha_compare_0_no_alpha = a;
    alpha_ref_0_no_alpha = b;
    alpha_compare_op_no_alpha = c;
    alpha_compare_1_no_alpha = d;
    alpha_ref_1_no_alpha = e;
}

/* --- 0x8029CEA4: set one of two pointers --- */

void material_set_pointer(void *value, int flag) {
    if (flag != 0) {
        z_compare_before_texture = value;
    }

    if (flag != 0) {
        return;
    }

    z_compare_before_texture_no_alpha = value;
}

/* --- 0x8029CEC0: multiply a matrix (or the current one) onto another --- */

void material_multiply_matrix_onto(void *src, void *dst) {
    void *selected;

    if (src == 0) {
        loaded_position_matrix = 5;
        selected = matrix_stack_top;
    } else {
        selected = src;
    }

    fn_80238B60(dst, selected, selected);
}

/* --- 0x8029CF04: bind the default texture --- */

void material_bind_default_texture(void) {
    u16 old_1e = render_state_current.wrap_s;
    u16 old_20 = render_state_current.wrap_t;

    if (skies_scene_posing != 0) {
        skies_gx_pose_end();
        return; /* port: a pose needs only its vertices (scene_hooks.h) */
    }

    render_state_current.wrap_s = 2;
    render_state_current.wrap_t = 2;
    render_texture_init_gx_object(&default_texture_header, 1);
    render_state_current.wrap_s = old_1e;
    render_state_current.wrap_t = old_20;
    render_state_current.current_48 = -1;
}

/* --- 0x8029CF7C: set up the renderer's default texture --- */

/*
 * Override for src/matching/fn_8029CF7C.c (set up the renderer's default texture):
 * the texture header default_texture_header keeps its retail 0x20 bytes, with its GX object in
 * simple_light1_gx_light0 right after it as retail lays them out (config/data_layouts.json), and
 * render_texture_init_gx_object reads it as the 0x40-byte texture of a cache slot, so its image word at
 * +0x1C holds a guest address (guest.h); a host pointer would sit at +0x20, over the
 * GX object.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008.
 *
 * With no image it sets up a 128x128 format-14 texture over the built-in image
 * default_image; otherwise the given size and flags (render_texture_format_and_size) over `image`.
 */

void material_setup_default_texture(void *image, unsigned int width, unsigned int height, unsigned int flags) {
    if (image == 0) {
        render_texture_format_and_size(&default_texture_header, 0x80, 0x80, 0xe);
        default_texture_header.data_1C = GUEST(default_image);
    } else {
        render_texture_format_and_size(&default_texture_header, width, height, flags);
        default_texture_header.data_1C = GUEST(image);
    }
}

/* --- 0x8029CFF0: whether models draw with the default texture --- */

int material_uses_default_texture(void) {
    return models_use_default_texture;
}

/* --- 0x8029CFF8: set whether models draw with the default texture --- */

void material_set_uses_default_texture(int value) {
    models_use_default_texture = value;
}

/* --- 0x8029D000: set the texture LOD hook --- */

/*
 * Override for src/matching/fn_8029D000.c (set the texture LOD hook): the hook and
 * its slot texture_lod_hook are a function pointer, as its caller model_draw_install_default_config and its
 * reader material_bind_list_texture declare them; the decomp declares both int, which stored only
 * the low 32 bits of the host address into the slot.
 * Port rule: preserve retail ABI and data assumptions.
 *
 * Stores the hook material_bind_list_texture calls with a texture's LOD bits.
 */

void material_set_lod_hook(void (*value)(u32)) {
    texture_lod_hook = value;
}

/* --- 0x8029D008: set the blend bits that override a model's --- */

void material_set_blend_override(int value) {
    material_blend_override = value;
}

/* --- 0x8029D010: a blend chunk: set the blend factors --- */

void material_apply_blend_chunk(u32 value) {
    BlendFactorTable table;
    u32 selected0;
    u32 selected1;

    if (skies_scene_posing != 0) {
        skies_gx_pose_end();
        return; /* port: a pose needs only its vertices (scene_hooks.h) */
    }

    table = blend_factor_table;
    if (chunk_draw_flags & 0x8000) {
        value = material_blend_override;
    }

    selected0 = *(u32 *)((char *)&table + __rlwinm(value, 23, 27, 29));
    selected1 = *(u32 *)((char *)&table + __rlwinm(value, 26, 27, 29));

    render_state_current.source_factor = selected0;
    render_state_current.destination_factor = selected1;
    fn_80251A58(render_state_current.blend_type, (u16)selected0, (u16)selected1,
                render_state_current.logic_op);
}

/* --- 0x8029D0F4: bind a texture of the current list --- */

/*
 * Override for src/matching/fn_8029D0F4.c (bind a texture of the current list while
 * drawing a model): the current list is the host pointer render_texture_select_list keeps beside the
 * render state (texture_data.h), since callers build lists on the stack; the list,
 * its 12-byte name records, the cache's 0x18-byte records and its 0x48-byte slots keep
 * their retail layout (model files, retail-layout records, tables allocated and
 * indexed at retail sizes), so their pointer words and the texture's image word hold
 * guest addresses (guest.h). The render state render_state_current keeps its retail 0x50
 * bytes (config/data_layouts.json).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008.
 *
 * Resolves list entry `index & 0x1FFF` to its cache record and slot. Flags 0x2000 /
 * 0x8000 make S clamp / mirror, 0x1000 / 0x4000 the same for T; a wrap change or a
 * new filter mode ((index >> 1) & 0x6000, applied through render_set_texture_filter) invalidates
 * the bound key. The slot's key and the record's palette mode become the render
 * state's bound key and palette, the GX object is initialised (embedded or external
 * palette or plain, as render_texture_init_gx_object), the LOD hook texture_lod_hook gets (flags >> 8) &
 * 15, the filters follow the filter mode and the object is loaded into map 0.
 */

/* The caller passes the filter enum in a full GPR; the callee stores its low halfword. */
static inline void initialize_texture(TextureSlot *texture,GXTexObj *object,u32 mipmap,s32 wrap_s,s32 wrap_t)
{
    if (texture->image_04.flags_18 & 0x40000000) {
        GXTlutObj palette;
        u32 prefix;
        u32 slot;
        if ((u8)texture->image_04.format_00 == 9) {
            prefix = 0x200;
            slot = tlut_embedded_256_slot;
            if (texture_palette_upload_on) {
                fn_802504F8(&palette, HOST(texture->image_04.data_1C), texture->image_04.palette_format_08, 256);
                fn_80250540(&palette, slot);
            }
        } else {
            prefix = 0x20;
            slot = tlut_embedded_16_slot;
            if (texture_palette_upload_on) {
                fn_802504F8(&palette, HOST(texture->image_04.data_1C), texture->image_04.palette_format_08, 16);
                fn_80250540(&palette, slot);
            }
        }
        fn_80250044(object, (u8 *)HOST(texture->image_04.data_1C) + prefix, texture->image_04.width_0C, texture->image_04.height_10,
            texture->image_04.format_00 & 255, wrap_s, wrap_t, mipmap, slot);
    } else if (texture->image_04.flags_18 & 0x8000) {
        u32 slot;
        if ((u8)texture->image_04.format_00 == 9)
            slot = tlut_external_256_base + (render_state_current.palette_4C >> 4);
        else
            slot = tlut_external_16_base + render_state_current.palette_4C;
        fn_80250044(object, HOST(texture->image_04.data_1C), texture->image_04.width_0C, texture->image_04.height_10,
            texture->image_04.format_00 & 255, wrap_s, wrap_t, mipmap, slot);
    } else {
        fn_8024FDD0(object, HOST(texture->image_04.data_1C), texture->image_04.width_0C, texture->image_04.height_10,
            texture->image_04.format_00 & 255, wrap_s, wrap_t, mipmap);
    }
}
/*
 * material_bind_list_texture: binds one texture of the current texture list for a model draw.
 *
 * Game: how the engine puts a model's textures on the GPU: each textured draw binds its texture
 *   here through GXInitTexObj and GXLoadTexObj (the path aurora supports), with the wrap,
 *   palette, mipmap LOD and filters the model asks for.
 * In: flags (0x2000/0x8000 S clamp/mirror, 0x1000/0x4000 T clamp/mirror, bits 8..11 to the LOD
 *   hook texture_lod_hook); index (entry & 0x1FFF in the current list, filter mode
 *   (index >> 1) & 0x6000). Reads the current list render_texture_select_list keeps (texture_data.h; retail-
 *   layout list, name records, cache records and slots) and the render state render_state_current.
 * Out: nothing.
 * Side effects: updates render_state_current (bound key, palette, wrap, filter; -1 invalidates the
 *   key); may upload an embedded palette (fn_80250044) or use an external one; initialises the
 *   GX texture object, sets LOD and filters (fn_8025008C) and loads it into map 0.
 * Confirmed: read from code; every textured model in every port run binds through it. The
 *   texture path is the one the development notes ("Bridge") chose for aurora; ported by
 *   PR #44, where the history starts.
 */
void material_bind_list_texture(u32 flags,u32 index)
{
    u32 mipmap;
    TextureSlot *texture;
    s32 wrap_s;
    s32 wrap_t;
    TextureRecord *record;
    TextureName *name;
    GXTexObj object;
    float max_lod;
    float min_lod;
    if (skies_scene_posing != 0) {
        skies_gx_pose_end();
        return; /* port: a pose needs only its vertices (scene_hooks.h) */
    }
    wrap_t = 1;
    wrap_s = 1;
    name=&((TextureName *)HOST(((TextureList *)skies_texture_list)->names_00))[index & 0x1FFF];
    record=(TextureRecord *)HOST(name->record_08);
    if(flags & 0x2000)wrap_s=0;
    else if(flags & 0x8000)wrap_s=2;
    if(flags & 0x1000)wrap_t=0;
    else if(flags & 0x4000)wrap_t=2;
    if(render_state_current.wrap_t!=wrap_t || render_state_current.wrap_s!=wrap_s)
        render_state_current.current_48=-1;
    if(render_state_current.filter!=((index>>1)&0x6000)) {
        render_set_texture_filter((index>>1)&0x6000);
        render_state_current.current_48=-1;
    }
    texture=(TextureSlot *)HOST(record->slot_0C);
    render_state_current.current_48=texture->key_00;
    render_state_current.palette_4C=record->palette_08;
    if(render_state_current.wrap_t!=wrap_t || render_state_current.wrap_s!=wrap_s)
        render_state_current.current_48=-1;
    mipmap=texture->image_04.flags_18>>31;
    /* skies: --rocks: the rock fields' pebbles have a finer picture (rock_hooks.h), bound with levels
     * of its own; the bound key is dropped for the next bind to load the game's image again. */
    if (skies_rocks_on && skies_rocks_bind(&texture->image_04,&object,wrap_s,wrap_t)) {
        render_state_current.current_48=-1;
        return;
    }
    /* skies: --lip-sync (a port addition): a speaking face may be drawn with its mouth
     * open, from the feature's own art (one level, filtered as the game asks below); the
     * bound key is dropped so the next bind by key loads the game's own image again. */
    if (skies_lip_sync_enabled && skies_lip_sync_bind(name,&texture->image_04,&object,wrap_s,wrap_t)) {
        render_state_current.current_48=-1;
    } else {
        initialize_texture(texture,&object,mipmap,wrap_s,wrap_t);
    }
    if (mipmap) {
        /* Retail leaves max_lod unassigned for unsupported mipmapped widths. */
        switch (texture->image_04.width_0C) {
        case 8: max_lod = 3.0f; break;
        case 16: max_lod = 4.0f; break;
        case 32: max_lod = 5.0f; break;
        case 64: max_lod = 6.0f; break;
        case 128: max_lod = 7.0f; break;
        case 256: max_lod = 8.0f; break;
        case 512: max_lod = 9.0f; break;
        case 1024: max_lod = 10.0f; break;
        }
        min_lod = 0.0f;
    } else {
        max_lod = 0.0f;
        min_lod = max_lod;
    }
    if (texture_lod_hook) texture_lod_hook((flags >> 8) & 15);
    if (mipmap) {
        if (texture->image_04.flags_18 & 0x40000000) {
            switch (render_state_current.filter) {
            case 0: render_state_current.min_filter = 2; render_state_current.mag_filter = 0; break;
            case 0x2000: render_state_current.min_filter = 3; render_state_current.mag_filter = 1; break;
            case 0x4000: render_state_current.min_filter = 2; render_state_current.mag_filter = 1; break;
            case 0x6000: render_state_current.min_filter = 3; render_state_current.mag_filter = 1; break;
            }
        } else {
            switch (render_state_current.filter) {
            case 0: render_state_current.min_filter = 2; render_state_current.mag_filter = 0; break;
            case 0x2000: render_state_current.min_filter = 3; render_state_current.mag_filter = 1; break;
            case 0x4000: render_state_current.min_filter = 4; render_state_current.mag_filter = 1; break;
            case 0x6000: render_state_current.min_filter = 5; render_state_current.mag_filter = 1; break;
            }
        }
    } else {
        switch (render_state_current.filter) {
        case 0: render_state_current.min_filter = 0; render_state_current.mag_filter = 0; break;
        case 0x2000: render_state_current.min_filter = 1; render_state_current.mag_filter = 1; break;
        case 0x4000: render_state_current.min_filter = 0; render_state_current.mag_filter = 0; break;
        case 0x6000: render_state_current.min_filter = 0; render_state_current.mag_filter = 0; break;
        }
    }
    fn_8025008C(&object, render_state_current.min_filter, render_state_current.mag_filter,
        min_lod, max_lod, render_state_current.lod_bias, render_state_current.bias_clamp,
        render_state_current.edge_lod, render_state_current.anisotropy);
    fn_802504A4(&object, 0);
}

/* --- 0x8029D698: a material chunk: read its colours and set the blend factors --- */

void material_apply_material_chunk(u32 flags, s16 *values, u8 *out0, u8 *out1, u8 *out2) {
    u8 flag_byte;
    s32 flags_minus;
    s16 first;
    s16 second;
    float scratch[4];
    u32 table[12];
    u32 selected0;
    u32 selected1;
    u32 selector;

    flag_byte = flags;
    flags_minus = (s32)flag_byte - 16;
    if ((flags_minus & 1) != 0) {
        first = values[0];
        second = values[1];
        values += 2;
        if (chunk_draw_flags & 0x10) {
            colour_pack_argb_to_rgba((const float *)&scene_diffuse_offset, out0);
        } else if (out0 != 0) {
            out0[3] = second;
            out0[0] = (u16)second >> 8;
            out0[1] = first;
            out0[2] = (u16)first >> 8;
            if (chunk_draw_flags & 0x20) {
                colour_unpack_rgba_to_argb(out0, scratch);
                scratch[0] += scene_diffuse_offset.x_00;
                scratch[1] += scene_diffuse_offset.y_04;
                scratch[2] += scene_diffuse_offset.z_08;
                scratch[3] += scene_diffuse_offset.w_0C;
                colour_pack_argb_to_rgba(scratch, out0);
            }
        }
    }
    if ((flags_minus & 2) != 0) {
        first = values[0];
        second = values[1];
        values += 2;
        if (out1 != 0) {
            out1[3] = second;
            out1[0] = (u16)second >> 8;
            out1[1] = first;
            out1[2] = (u16)first >> 8;
        }
    }
    if ((flags_minus & 4) != 0) {
        first = values[0];
        second = values[1];
        if (out2 != 0) {
            out2[3] = second;
            out2[0] = (u16)second >> 8;
            out2[1] = first;
            out2[2] = (u16)first >> 8;
        }
    }
    if (skies_scene_posing != 0) {
        skies_gx_pose_end();
        return; /* port: a pose needs only its vertices (scene_hooks.h) */
    }

    table[0] = blend_factor_table.values[0];
    table[1] = blend_factor_table.values[1];
    table[2] = blend_factor_table.values[2];
    table[3] = blend_factor_table.values[3];
    table[4] = blend_factor_table.values[4];
    table[5] = blend_factor_table.values[5];
    table[6] = blend_factor_table.values[6];
    table[7] = blend_factor_table.values[7];
    table[8] = blend_factor_table.values[8];
    table[9] = blend_factor_table.values[9];
    table[10] = blend_factor_table.values[10];
    table[11] = blend_factor_table.values[11];
    selector = flags;
    if (chunk_draw_flags & 0x8000) {
        selector = material_blend_override;
    }
    selected0 = *(u32 *)((char *)table + __rlwinm(selector, 23, 27, 29));
    selected1 = *(u32 *)((char *)table + __rlwinm(selector, 26, 27, 29));
    render_state_current.source_factor = selected0;
    render_state_current.destination_factor = selected1;
    fn_80251A58(render_state_current.blend_type, (u16)selected0, (u16)selected1,
                render_state_current.logic_op);
}

/* --- 0x8029D8B0: set the lighting channels for a lit model from a light bank --- */

void material_set_lit_channels(LightBank *bank, int unused, int selector_wide, int value_wide) { u8 selector = (u8)selector_wide; u8 value = (u8)value_wide; /* skies: narrowed on entry, as on PowerPC */
    if (skies_scene_posing != 0) {
        skies_gx_pose_end();
        return; /* port: a pose needs only its vertices (scene_hooks.h) */
    }
    fn_8024FA9C(1);

    switch (selector) {
    case 34:
    case 36:
    case 41:
    case 43:
        fn_8024FAE0(0, value, 0, 0,
                    bank->active, bank->diffuse_function, bank->attenuation_function);
        fn_8024FAE0(2, 0, 0, 0,
                    bank->pending, bank->pending_diffuse_function, bank->pending_attenuation_function);
        fn_8024FAE0(1, 0, 0, 0, 0, 0, 2);
        fn_8024FAE0(3, 0, 0, 0, 0, 0, 2);
        break;

    case 35:
    case 42:
        fn_8024FAE0(0, value, 0, 1,
                    bank->active, bank->diffuse_function, bank->attenuation_function);
        fn_8024FAE0(2, 0, 0, 1,
                    bank->pending, bank->pending_diffuse_function, bank->pending_attenuation_function);
        fn_8024FAE0(1, 0, 0, 0, 0, 0, 2);
        fn_8024FAE0(3, 0, 0, 0, 0, 0, 2);
        break;
    }
}

/* --- 0x8029DA24: set the lighting channels for an unlit model --- */

void material_set_unlit_channels(u32 unused, u32 selector, s32 mode) {
    u32 value0;
    s32 value1;
    s32 value2;

    if (skies_scene_posing != 0) {
        skies_gx_pose_end();
        return; /* port: a pose needs only its vertices (scene_hooks.h) */
    }

    switch (mode) {
    case 0:
        value0 = 0;
        value1 = 0;
        value2 = 0;
        fn_8024FA9C(1);
        break;
    case 1:
        value0 = 1;
        value1 = 1;
        value2 = 1;
        fn_8024FA9C(2);
        break;
    case 2:
        value0 = 1;
        value1 = 0;
        value2 = 1;
        fn_8024FA9C(1);
        break;
    }

    switch ((u8)selector) {
    case 0x29:
    case 0x2B:
        fn_8024FAE0(0, value0, 0, 0, value2, 2, 2);
        fn_8024FAE0(2, 0, 0, 0, value2, 2, 0);
        if (value1 != 0) {
            fn_8024FAE0(1, value0, 0, 0, value2, 2, 0);
            fn_8024FAE0(3, 0, 0, 0, value2, 2, 0);
        }
        break;

    case 0x22:
    case 0x24:
        fn_8024FAE0(0, value0, 0, 0, value2, 0, 2);
        fn_8024FAE0(2, 0, 0, 0, value2, 0, 0);
        if (value1 != 0) {
            fn_8024FAE0(1, value0, 0, 0, value2, 0, 2);
            fn_8024FAE0(3, 0, 0, 0, value2, 0, 2);
        } else {
            fn_8024FAE0(1, 0, 0, 0, 0, 0, 2);
            fn_8024FAE0(3, 0, 0, 0, 0, 0, 2);
        }
        break;

    case 0x23:
    case 0x2A:
        fn_8024FAE0(0, 0, 0, 1, value2, 2, 2);
        fn_8024FAE0(2, 0, 0, 1, value2, 2, 2);
        fn_8024FAE0(1, 0, 0, 0, 0, 0, 2);
        fn_8024FAE0(3, 0, 0, 0, value2, 0, 2);
        break;
    }
}

/* One colour of two bytes, as the hardware reads it: its channels from 0 to 1, and its alpha. */
static float texture_colour_of(u32 value, u32 format, float colour[3])
{
    const int solid = (value & 0x8000) != 0;
    s32 i;

    for (i = 0; i < 3; i++) {
        if (format == 0) { /* IA8 */
            colour[i] = (float)(value & 255) / 255.0f;
        } else if (format == 1) { /* RGB565 */
            colour[i] = i == 1 ? (float)(value >> 5 & 63) / 63.0f : (float)(value >> (i == 0 ? 11 : 0) & 31) / 31.0f;
        } else { /* RGB5A3: five bits a channel, or four and three of alpha */
            colour[i] = solid ? (float)(value >> (10 - 5 * i) & 31) / 31.0f : (float)(value >> (8 - 4 * i) & 15) / 15.0f;
        }
    }
    return format == 0 ? (float)(value >> 8) / 255.0f : format == 1 || solid ? 1.0f : (float)(value >> 12 & 7) / 7.0f;
}

/*
 * skies_list_texture_colour (port; for a lamp's beam under the real clouds, src/features/graphics/light_beams.cpp).
 * Game: none.
 * In: a model's texture chunk's second word: the entry (index & 0x1FFF) of the current texture list, as
 *   material_bind_list_texture reads it.
 * Out: the picture's colour, red, green and blue from 0 to 1, each texel counted by its alpha (of a large one some 4,096
 *   of them), and 1 for an RGB5A3 picture or 2 for one of 16 or 256 colours with its palette before it; 0 for any other
 *   and for one with nothing in it.
 * Side effects: none.
 * Confirmed: see docs/real-clouds.md, "Beams of light".
 */
int skies_list_texture_colour(u32 index, float colour[3])
{
    const TextureName *names;
    const TextureRecord *record;
    const TextureSlot *slot;
    const u8 *data;
    u32 format;
    float sum[3] = {0.0f, 0.0f, 0.0f};
    float weight = 0.0f;
    s32 left;
    s32 each;
    s32 at;
    s32 i;

    if (skies_texture_list == 0) {
        return 0;
    }
    names = (const TextureName *)HOST(((const TextureList *)skies_texture_list)->names_00);
    record = names != 0 ? (const TextureRecord *)HOST(names[index & 0x1FFF].record_08) : 0;
    slot = record != 0 ? (const TextureSlot *)HOST(record->slot_0C) : 0;
    if (slot == 0) {
        return 0;
    }
    format = slot->image_04.format_00 & 255;
    data = (const u8 *)HOST(slot->image_04.data_1C);
    /* 8 and 9 are pictures of 16 and 256 colours: read where the palette comes with them, before the texels
     * (initialize_texture). */
    if (data == 0 || (format != 5 && ((format != 8 && format != 9) || (slot->image_04.flags_18 & 0x40000000) == 0))) {
        return 0;
    }
    left = (s32)(slot->image_04.width_0C * slot->image_04.height_10);
    each = 1 + left / 4096;
    for (at = 0; at < left; at += each) {
        const u8 *two = data + 2 * at; /* big-endian */
        float texel[3];
        float alpha;
        if (format == 8) {
            two = data + 2 * (data[0x20 + at / 2] >> ((at & 1) != 0 ? 0 : 4) & 15);
        } else if (format == 9) {
            two = data + 2 * data[0x200 + at];
        }
        alpha = texture_colour_of((u32)two[0] << 8 | two[1], format == 5 ? 2 : slot->image_04.palette_format_08, texel);
        for (i = 0; i < 3; i++) {
            sum[i] += alpha * texel[i];
        }
        weight += alpha;
    }
    if (weight <= 0.0f) {
        return 0;
    }
    for (i = 0; i < 3; i++) {
        colour[i] = sum[i] / weight;
    }
    return format == 5 ? 1 : 2;
}

/*
 * skies_list_texture_grey (port; for the mist a storm darkens, effect_quad_draw_input).
 * Game: none.
 * In: an entry of the current texture list.
 * Out: 1 when its picture can be read and its colour is a grey or a white: the channels within 0.06 of each other.
 * Side effects: keeps the answer by the picture's place, size and palette, so that it is averaged once.
 * Confirmed: map 247 in a storm (Mac, 2026-12-31): the mist, smoke and puffs 0.00 apart, the coloured ones of added light 0.13 and more.
 */
int skies_list_texture_grey(u32 index)
{
    static struct {
        const void *data;
        u32 size;
        u32 palette;
        int grey;
    } known[256];
    const TextureName *names =
        skies_texture_list != 0 ? (const TextureName *)HOST(((const TextureList *)skies_texture_list)->names_00) : 0;
    const TextureRecord *record = names != 0 ? (const TextureRecord *)HOST(names[index & 0x1FFF].record_08) : 0;
    const TextureSlot *slot = record != 0 ? (const TextureSlot *)HOST(record->slot_0C) : 0;
    const u8 *data = slot != 0 ? (const u8 *)HOST(slot->image_04.data_1C) : 0;
    u32 size, palette = 0, at;
    s32 i;
    float colour[3];

    if (data == 0) {
        return 0;
    }
    size = (u32)slot->image_04.width_0C << 16 | (u32)slot->image_04.height_10;
    for (i = 0; i < 32; i++) {
        palette = palette * 31 + data[i];
    }
    at = (u32)((__UINTPTR_TYPE__)data >> 5) & 255;
    if (known[at].data != data || known[at].size != size || known[at].palette != palette) {
        known[at].data = data;
        known[at].size = size;
        known[at].palette = palette;
        known[at].grey = 0;
        if (skies_list_texture_colour(index, colour) != 0) {
            float most = colour[0];
            float least = colour[0];
            for (i = 1; i < 3; i++) {
                most = colour[i] > most ? colour[i] : most;
                least = colour[i] < least ? colour[i] : least;
            }
            known[at].grey = most - least < 0.06f;
        }
    }
    return known[at].grey;
}
