/*
 * The model file (.mld) in host byte order (src/game/include/model_data.h; plan section 5.3,
 * "Byte order of disc data").
 *
 * The model loaders read the file whole into one tracked-arena block (file_load_whole,
 * aram_cache_read_back or the async loader), register its texture archive (texture_cache_register_archive_texture, which
 * converts the table at +0x10; texture_data.c) and call the relocation model_load_relocate_mld.
 * Its override calls skies_model_file_to_host first, which converts in place, once,
 * every word that the relocation and the units after it read natively; the
 * relocation then turns the offsets into guest addresses (decision 0008). Offsets
 * below count from the file start unless they say otherwise.
 *
 * Header (model_load_relocate_mld `Header`):
 *   +0x00 s32 record count        model_load_relocate_mld
 *   +0x04 u32 records offset      model_load_relocate_mld; a guest address after relocation
 *   +0x08 u32, +0x0C u32          the end of the records and the start of the chunk
 *                                 area; no reader found; converted as words
 *   +0x10 u32 texture table       texture_data.c; not touched here
 *   +0x14 "NMLD"                  bytes; left as they are
 *
 * Record, 0x68 bytes (model_load_relocate_mld `Record`; ground_links_wire, ground_pool_register, spawned_task_init_object,
 * light_area_switch_record, title_draw_cycle_scene and others read it):
 *   +0x00 u32 local id, +0x04 u32 key
 *   +0x08, +0x0C, +0x10 u32 offsets of {s32 count; u32 items[count]} lists: record ids
 *                                 linked to this one (ground_links_wire), the records made
 *                                 visible with it (light_area_mark_targets) and the object's
 *                                 parameters (spawned_task_init_object, route_parameter_count_at_least and about 200
 *                                 object units). Read as 32-bit words up to +0x20.
 *                                 From +0x24 an actor's list may hold a stream of
 *                                 commands {s16 length; s16 key; u32 words[length]}
 *                                 ending at a zero key (object_command_record_next, command_record_find_key,
 *                                 object_commands_dispatch, route_setup_packets_dispatch); other objects keep
 *                                 32-bit parameters there (the attract sequence's
 *                                 {id, frames} pairs, larger fixed records). Only a
 *                                 run of headers that walks to a zero key or to the
 *                                 list's end with small keys and non-empty commands
 *                                 is taken as commands;
 *                                 its headers are converted as halfwords, its words
 *                                 as words. A reader of 16- or 8-bit payload fields
 *                                 finds the retail field at offset ^ 2 (halfwords)
 *                                 or ^ 3 (bytes) within its word.
 *   +0x14, +0x18, +0x1C u32 offsets of {s32 count; u32 items[count]} chunk lists
 *   +0x20 u32 texture list offset model_file_relocate_texture_list converts the list; this word is
 *                                 converted here
 *   +0x24 char name[0x20]         bytes; field_record_spawn_object, field_data_spawn_objects. Runtime slots
 *                                 live here later (+0x34 s32, +0x38 pointer, +0x3C s8)
 *   +0x44 f32 position[3], +0x50 f32 rotation[3] (degrees), +0x5C f32 scale[3]
 *
 * Chunks, 16-byte header {u32 tag; s32 flags; u32 next; u32 extra} (model_file_resolve_chunk).
 * model_file_resolve_chunk classifies a chunk by its tag word against model_chunk_kinds's eight tags,
 * so the four header words of every chunk the +0x14 and +0x18 lists name are
 * converted, tag included (it is compared as a word, and model_file_resolve_chunk marks a
 * resolved chunk by rewriting the tag's first character, the word's high byte):
 *   - +0x14 items are model references: an unknown tag holding the offset of a Ninja
 *     chunk (from the reference), `flags` with bit 31 clear, `next` the offset of an
 *     "NJTL" texture list chunk or 0. model_file_resolve_chunk applies both chunks' POF0 streams
 *     and copies the texture list's two words into the reference, which becomes the
 *     model wrapper {mesh, -1, texture list} that title_draw_cycle_scene draws.
 *   - +0x18 items are "GOBJ" (kind 4) and "GRND" (kind 6) chunks, the field's
 *     ground collision: model_file_relocate_block_tree (node tree) and model_file_relocate_packed_tables (grid tables)
 *     relocate the body at +0x10, and model_file_relocate_linked_tree a second tree reached through
 *     `next` (no chunk on the disc has one). ground_pool_register registers the bodies in a
 *     collision pool, keeping its index in the chunk's `flags` word, and the
 *     collision queries read them with the CPU (below); nothing hands them to GX.
 *   - +0x1C items are chunks model_chunk_apply_pof0 relocates by their POF0 stream ("NMDM"
 *     motions, "NCAM" cameras, "NSSM"); the item becomes the body.
 *
 * Ninja chunk with a POF0 stream (model_chunk_apply_pof0): {char tag[4]; u32 length; body},
 * then a "POF0" chunk {char tag[4]; u32 length; command bytes}. Both lengths are
 * converted, the tags stay bytes. model_chunk_apply_pof0 finds the stream by the body's length
 * and never reads its tag. The disc's .mld and .mlk files hold 67,723 intact tags and
 * one clobbered one: the texture list of E1800101.MLD in /BEFF/PCWIN.MLK ends with its file name, whose
 * terminator overwrites the "P" ("\0OF0"). So the tag is not checked; the lengths
 * and the pointer words are. The commands name the body's pointer words
 * (offsets from the body); each such word is converted. Then the body by its tag:
 *   "NJTL" texture list: {u32 names offset; u32 count}, names 12 bytes each
 *          {u32 file name offset; u32 attributes; u32 texture} (the same 12-byte
 *          record texture_cache_register_list registers); the strings stay bytes.
 *   "NJCM" chunk model: the object tree from the body's start. Objects are 0x34
 *          bytes, all 32-bit (chunk_cpu_walk_tree_without_motion): flags, model offset, position f32[3],
 *          angles s32[3], scale f32[3], child and sibling offsets, plus a 32-bit
 *          angle at +0x34 when flags has 0x400. Models (NJS_CNK_MODEL, 0x18 bytes):
 *          vertex list offset, polygon list offset, centre f32[3], radius f32
 *          (chunk_scan_weighted_vertices, chunk_cpu_draw_model_effect, cull_test_bounding_sphere).
 *          Vertex list: 32-bit words throughout. A chunk is {header: type in the low
 *          byte, size in words in the high half; index offset and count; data}, as
 *          chunk_cpu_transform_vertices_effect walks it; 0xFF ends the list. The data are positions,
 *          normals, colours and weight flags, which the vertex transforms
 *          (vertex_transform_position_normal_pairs and vertex_transform_points .. vertex_transform_weighted) read with the CPU into the
 *          render buffer; nothing hands them to GX (see below), so they are
 *          converted too.
 *          Polygon list: 16-bit units, walked as chunk_scan_flagged_strip and chunk_cpu_walk_strips_effect do:
 *          ops below 8 are one unit; 8..0xF (texture) two, then the next unit is
 *          tested and, when it has 0x18 set, it and 7 more are skipped; 0x10..0x3F (material) a count and that
 *          many units, read in pairs as colours (material_apply_material_chunk); 0x40 and up (strips)
 *          a length, then `length` units starting with the strip header (count in
 *          bits 0-13, extra units per vertex in bits 14-15). In strips 0x40..0x42
 *          the CPU reads each strip's vertex count and each vertex's index; the two
 *          texture coordinate units of 0x41/0x42 are a GX payload (GXSetArray of
 *          GX_VA_TEX0 on the stream, stride 6: strips_indexed_normal_stream_uv_24, strips_direct_stream_uv_12 and their
 *          siblings) and stay big-endian, as do the extra units (never read) and
 *          the bodies of other strip types (never drawn).
 *   "NMDM" motion and "NSSM" shape motion: see motion() below; 32-bit words apart from
 *          two halfwords.
 *   "NCAM" camera motion: see camera_motion() below; as a motion.
 *   anything else ("NJBM"): only the POF0 words; logged once.
 *
 * Ground collision bodies (the chunk's +0x10; offsets are relative as model_file_relocate_block_tree
 * and model_file_relocate_packed_tables relocate them). The CPU reads all of them (the collision queries
 * below and the pool code that ground_pool_register sets up); none is a GX payload, so they
 * are converted whole, apart from the fields named as left alone:
 *   "GOBJ" node tree (pool kind 2; model_probe_triangle_under, model_probe_triangle_at_or_below, model_probe_segment,
 *          model_probe_map_point, model_probe_store_matrices): 0x34-byte nodes {u32 mesh; s16 +0x04 (no
 *          reader; zero on the disc, converted with its neighbour); s16 selector
 *          +0x06; f32 position[3]; s32 rotation[3]; f32 scale[3]; u32 child +0x2C;
 *          u32 sibling +0x30}. Meshes: f32 centre[3], f32 radius, u32 vertices
 *          +0x10, s32 strip count +0x14, f32 matrix[12] +0x18 (zero on the disc;
 *          model_probe_store_matrices stores the current matrix there and model_probe_map_point loads it),
 *          0x10 bytes +0x48 (zero on the disc, no reader; left alone), strips +0x58.
 *   "GRND" grid (pool kind 1; ground_grid_triangle_at_or_below, ground_grid_nearest_triangle, ground_grid_triangle_under): {u32 meshes;
 *          u32 cells; f32 origin x, z; s16 columns, rows, cell width, cell depth;
 *          s16 mesh count, cell count}; meshes 0x18 bytes {f32 origin[3]; u32
 *          vertices; u32 strips; s32 strip count (no reader; it counts the strips
 *          up to the vertices)}, some of them empty (all zero); cells {s32 count;
 *          u32 references}; references {s16 mesh; s16 corner}, the triangle
 *          from that corner, counted in 4-byte units from the mesh's strips.
 *   Strips: {u16 corner count; u16 (no reader; 0 or 0xFFFF)} then 4-byte corners
 *   {u16 vertex; s16 flags}, 16-bit units throughout. A triangle is three
 *   consecutive corners: their vertices and the third's flags.
 *   Vertices: one Ninja chunk vertex chunk (header with the type in the low byte
 *   (0x22, 0x29, 0x2A, 0x2B on the disc) and the size in words in the high half,
 *   then the index offset and count, then positions and normals), 32-bit words
 *   throughout. A corner's vertex is a float index from the chunk header, and the
 *   readers take three floats from it: the position.
 *   Every reference must land inside its mesh's strips and every corner's vertex
 *   inside the vertex chunk, or the game stops.
 *
 * Why the vertex data is converted: the only path that hands a model's vertex list
 * to GX as an array is chunk_gpu_draw_model_simple_light2 (strips_indexed_normal_24 and its siblings), taken when the
 * object's flags have 0x4000. Only chunk_scan_note_tree_features sets that bit, and chunk_cpu_draw_tree_effect (and
 * its three siblings) call it only when motion_tree_scan_enabled is non-zero, which no retail
 * instruction stores (the r13-relative loads at 0x80287B4C and elsewhere are its
 * only accesses); no object on the disc carries 0x4000 either. Every model is
 * therefore drawn through chunk_cpu_draw_model_effect, whose transforms read the vertex data with the
 * CPU and write the render buffer the strips draw from.
 *
 * Every converted 16-bit unit is marked, so structures shared between objects,
 * models or chunks are converted once, and a unit read both as part of a 32-bit word
 * and as a 16-bit unit stops the game. A second relocation of the same file is
 * recognised by its header words after relocation, recorded by
 * skies_model_file_relocated, as texture_data.c records its conversions.
 */

#include "../features/savestate/save_state.h"
#include "platform.h"
#include "../game/include/model_data.h"

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ != __ORDER_LITTLE_ENDIAN__
#error "model_data.c converts big-endian disc data for a little-endian host"
#endif

#define MODULE "skies::model"

#define HEADER_SIZE 0x18u
#define RECORD_SIZE 0x68u
#define CHUNK_HEADER_SIZE 0x10u
#define OBJECT_SIZE 0x34u
#define CNK_MODEL_SIZE 0x18u
#define NAME_SIZE 0xCu
#define NODE_SIZE 0x34u           /* "GOBJ" node */
#define COLLISION_MESH_SIZE 0x58u /* "GOBJ" mesh, up to its strips */
#define MAX_LIST 0x10000u /* far above any list on the disc */
#define MAX_DEPTH 256     /* object and block trees */

/* model_chunk_kinds's tags as model_file_resolve_chunk compares them, with their kinds. */
#define TAG(a, b, c, d) ((uint32_t)(a) << 24 | (uint32_t)(b) << 16 | (uint32_t)(c) << 8 | (uint32_t)(d))
static const uint32_t chunk_tags[8] = {
    TAG('N', 'J', 'C', 'M'), TAG('N', 'J', 'B', 'M'), TAG('N', 'J', 'T', 'L'), TAG('N', 'M', 'D', 'M'),
    TAG('G', 'O', 'B', 'J'), TAG('g', 'O', 'B', 'J'), TAG('G', 'R', 'N', 'D'), TAG('g', 'R', 'N', 'D'),
};
#define KIND_GOBJ 4
#define KIND_GRND 6

static uint16_t swap16(uint16_t value) { return (uint16_t)(value >> 8 | value << 8); }

static uint32_t swap32(uint32_t value) {
    return value >> 24 | (value >> 8 & 0xFF00u) | (value << 8 & 0xFF0000u) | value << 24;
}

/* --------------------------------------------------------------------------- */
/* The file being converted */

typedef struct Model {
    uint8_t *data;
    uint32_t limit; /* the model part: [0, limit) */
    uint8_t *done;  /* one bit per 16-bit unit: in host order */
} Model;

static SKIES_NORETURN void malformed(const Model *m, const char *what, uint32_t offset, uint32_t value) {
    skies_log(SKIES_LOG_FATAL, MODULE, "model file %p: %s at +0x%X (0x%X); it cannot be relocated", (void *)m->data,
              what, offset, value);
    skies_exit(1);
}

static void check(const Model *m, uint32_t offset, uint32_t size, uint32_t align, const char *what) {
    if ((offset & (align - 1)) != 0 || offset > m->limit || size > m->limit - offset) {
        malformed(m, what, offset, size);
    }
}

static int unit_done(const Model *m, uint32_t offset) {
    uint32_t unit = offset >> 1;
    return (m->done[unit >> 3] >> (unit & 7)) & 1;
}

static void mark(Model *m, uint32_t offset) {
    uint32_t unit = offset >> 1;
    m->done[unit >> 3] |= (uint8_t)(1u << (unit & 7));
}

/* Whether the 32-bit word at `offset` is in host order; a word half converted as a
 * 16-bit unit stops the game. */
static int word_done(const Model *m, uint32_t offset) {
    int high = unit_done(m, offset);
    if (high != unit_done(m, offset + 2)) {
        malformed(m, "word read both as 16 and as 32 bits", offset, 0);
    }
    return high;
}

/* The u32 at `offset` as the console reads it, without converting it. */
static uint32_t peek32(const Model *m, uint32_t offset, const char *what) {
    uint32_t value;
    check(m, offset, 4, 4, what);
    memcpy(&value, m->data + offset, sizeof(value));
    return word_done(m, offset) ? value : swap32(value);
}

/* Converts the u32 at `offset` unless it already is, and returns its value. */
static uint32_t get32(Model *m, uint32_t offset, const char *what) {
    uint32_t value;
    check(m, offset, 4, 4, what);
    memcpy(&value, m->data + offset, sizeof(value));
    if (!word_done(m, offset)) {
        value = swap32(value);
        memcpy(m->data + offset, &value, sizeof(value));
        mark(m, offset);
        mark(m, offset + 2);
    }
    return value;
}

static uint16_t get16(Model *m, uint32_t offset, const char *what) {
    uint16_t value;
    check(m, offset, 2, 2, what);
    memcpy(&value, m->data + offset, sizeof(value));
    if (!unit_done(m, offset)) {
        value = swap16(value);
        memcpy(m->data + offset, &value, sizeof(value));
        mark(m, offset);
    }
    return value;
}

/* `base` plus a signed offset, as retail's 32-bit address arithmetic gives it. */
static uint32_t at(uint32_t base, uint32_t offset) { return (uint32_t)((int64_t)base + (int32_t)offset); }

static void warn_once(int *warned, const char *what) {
    if (!*warned) {
        *warned = 1;
        skies_log(SKIES_LOG_WARNING, MODULE,
                  "%s stay big-endian apart from the words the relocation reads; their readers are not ported", what);
    }
}

static int warned_pof0;

/* --------------------------------------------------------------------------- */
/* Ninja chunk models ("NJCM") */

static void vertex_list(Model *m, uint32_t list, uint32_t end) {
    uint32_t header;

    check(m, list, 4, 1, "vertex list"); /* or word_done looks past its own bits */
    if (word_done(m, list)) {
        return; /* shared with an earlier model */
    }
    for (;;) {
        uint32_t words, i;

        check(m, list, 4, 4, "vertex list");
        if (list + 4 > end) {
            malformed(m, "vertex list past its chunk", list, end);
        }
        header = get32(m, list, "vertex chunk header");
        if ((header & 0xFF) == 0xFF) {
            return;
        }
        words = header >> 16;
        if (list + 4 + (uint64_t)words * 4 > end) {
            malformed(m, "vertex chunk past its chunk", list, header);
        }
        for (i = 1; i <= words; i++) {
            get32(m, list + 4 * i, "vertex data");
        }
        list += 4 * (words + 1);
    }
}

/* The units of strips 0x40..0x42 the CPU reads: each strip's count, each vertex's
 * index (strips_indexed_normal_24, strips_indexed_normal_stream_uv_24 and the other strip callbacks). */
static void strips(Model *m, uint32_t op, uint32_t header, uint32_t body, uint32_t end) {
    uint32_t strip_count = header & 0x3FFF;
    uint32_t units = 1 + ((header >> 14) & 3) + (op == 0x40 ? 0 : 2);
    uint32_t cursor = body;
    uint32_t s, v;

    for (s = 0; s < strip_count; s++) {
        int32_t count;

        if (cursor + 2 > end) {
            malformed(m, "strip past its chunk", cursor, op);
        }
        count = (int16_t)get16(m, cursor, "strip count");
        cursor += 2;
        if (count < 0) {
            count = -count;
        }
        if (cursor + (uint64_t)count * units * 2 > end) {
            malformed(m, "strip vertices past their chunk", cursor, (uint32_t)count);
        }
        for (v = 0; v < (uint32_t)count; v++) {
            get16(m, cursor, "strip index");
            cursor += units * 2;
        }
    }
}

static void polygon_list(Model *m, uint32_t list, uint32_t end) {
    uint32_t cursor = list;

    check(m, list, 2, 1, "polygon list");
    if (unit_done(m, list)) {
        return; /* shared with an earlier model */
    }
    for (;;) {
        uint32_t word, op;

        if (cursor + 2 > end) {
            malformed(m, "polygon list past its chunk", cursor, end);
        }
        word = get16(m, cursor, "polygon chunk header");
        cursor += 2;
        if (word == 0xFF) {
            return;
        }
        op = word & 0xFF;
        if (op < 8) {
            continue; /* 4 starts the cached rest of the list; it is converted here too */
        }
        if (op < 0x10) {
            get16(m, cursor, "texture chunk");
            cursor += 2;
            /* The walkers test the next unit; when it has 0x18 set, it and the 7
             * units after it are skipped and never read otherwise. */
            if (cursor + 2 <= end && (get16(m, cursor, "texture chunk") & 0x18) != 0) {
                cursor += 16;
            }
            continue;
        }
        if (op < 0x40) {
            int32_t count = (int16_t)get16(m, cursor, "material chunk");
            uint32_t i;

            cursor += 2;
            if (count < 0 || cursor + (uint64_t)count * 2 > end) {
                malformed(m, "material chunk past its chunk", cursor, (uint32_t)count);
            }
            for (i = 0; i < (uint32_t)count; i++) {
                get16(m, cursor + 2 * i, "material data");
            }
            cursor += 2 * (uint32_t)count;
            continue;
        }
        {
            uint32_t length = get16(m, cursor, "strip chunk length");
            uint32_t header;
            uint32_t body;
            uint32_t next;

            if (length == 0 || cursor + 2 * ((uint64_t)length + 1) > end) {
                malformed(m, "strip chunk past its chunk", cursor, length);
            }
            header = get16(m, cursor + 2, "strip chunk header");
            body = cursor + 4;
            next = cursor + 2 * (length + 1);
            if (op <= 0x42) {
                strips(m, op, header, body, next);
            }
            cursor = next;
        }
    }
}

static void cnk_model(Model *m, uint32_t base, uint32_t model, uint32_t end) {
    uint32_t vertices, polygons, i;

    check(m, model, CNK_MODEL_SIZE, 4, "chunk model");
    if (model + CNK_MODEL_SIZE > end) {
        malformed(m, "chunk model past its chunk", model, end);
    }
    if (word_done(m, model + 8)) {
        return; /* shared with an earlier object */
    }
    vertices = get32(m, model, "chunk model vertex list");
    polygons = get32(m, model + 4, "chunk model polygon list");
    for (i = 8; i < CNK_MODEL_SIZE; i += 4) {
        get32(m, model + i, "chunk model bounds");
    }
    if (vertices != 0) {
        vertex_list(m, base + vertices, end);
    }
    if (polygons != 0) {
        polygon_list(m, base + polygons, end);
    }
}

static void object_tree(Model *m, uint32_t base, uint32_t object, uint32_t end, int depth) {
    if (depth > MAX_DEPTH) {
        malformed(m, "object tree too deep", object, depth);
    }
    for (;;) {
        uint32_t flags, model, child, sibling, i;

        check(m, object, OBJECT_SIZE, 4, "object");
        if (object + OBJECT_SIZE > end) {
            malformed(m, "object past its chunk", object, end);
        }
        if (word_done(m, object)) {
            return; /* visited */
        }
        flags = get32(m, object, "object flags");
        model = get32(m, object + 4, "object model");
        for (i = 8; i < 0x2C; i += 4) {
            get32(m, object + i, "object transform");
        }
        child = get32(m, object + 0x2C, "object child");
        sibling = get32(m, object + 0x30, "object sibling");
        if ((flags & 0x400) != 0) {
            get32(m, object + 0x34, "object angle"); /* chunk_cpu_walk_tree_without_motion's `angle` */
        }
        if (model != 0) {
            cnk_model(m, base, base + model, end);
        }
        if (child != 0) {
            object_tree(m, base, base + child, end, depth + 1);
        }
        if (sibling == 0) {
            return;
        }
        object = base + sibling;
    }
}

static void texture_list(Model *m, uint32_t base, uint32_t end) {
    uint32_t names = get32(m, base, "texture list names");
    uint32_t count = get32(m, base + 4, "texture list count");
    uint32_t i;

    if (names == 0) {
        return;
    }
    if (count > MAX_LIST || base + names + (uint64_t)count * NAME_SIZE > end) {
        malformed(m, "texture names past their chunk", base + names, count);
    }
    for (i = 0; i < count; i++) {
        uint32_t name = base + names + i * NAME_SIZE;
        get32(m, name, "texture name");
        get32(m, name + 4, "texture attributes");
        get32(m, name + 8, "texture");
    }
}

/* "NMDM" motion and "NSSM" shape motion: {u32 node data; u32 frame count; u16 type;
 * u16 interpolation} at the body's start (motion_sampler_select, motion_start_record, shape_setup_record), then
 * per-node {u32 keys[n]; u32 key counts[n]} records (n = interpolation & ~0xC0) and
 * the key arrays. The type flags name the channels, in this order: 0x1 position, then
 * one rotation channel (0x2 s32 angles, 0x20 s16 angles, 0x2000 quaternion), 0x4
 * scale, 0x8/0x40 vector, 0x8000 node flags, 0x80, 0x100 (motion_setup_active_record, motion_resolve_node,
 * motion_sample_vector_halfword_record); a shape motion has 0x10 vertices and 0x20 normals (shape_morph_model). Keys
 * of the 0x1/0x2/0x4/0x8/0x40/0x2000 channels are 32-bit throughout ({u32 frame; three
 * or four f32 or s32}), as are a shape motion's ({u32 frame; u32 value array}) and its
 * f32 value arrays; the 0x20, 0x8000, 0x80 and 0x100 channels have 16-bit keys. The
 * disc's motions are types 0x3, 0x7 and 0x2001 and its shape motions type 0x30, so
 * apart from the two halfwords everything is converted as words (the POF0 words
 * already are); a motion with a 16-bit key channel would need its keys walked and
 * stops the game instead. */
static void motion(Model *m, uint32_t chunk, uint32_t base, uint32_t end) {
    int shape = memcmp(m->data + chunk, "NSSM", 4) == 0;
    uint32_t type, word;

    if (end - base < 12 || !word_done(m, base)) {
        malformed(m, "motion without its node data pointer", base, end - base);
    }
    get32(m, base + 4, "motion frame count");
    type = get16(m, base + 8, "motion type");
    get16(m, base + 10, "motion interpolation");
    if (shape ? (type & ~0x30u) != 0 : (type & (0x20u | 0x8000u | 0x80u | 0x100u)) != 0) {
        malformed(m, shape ? "shape motion with channels other than vertices and normals"
                           : "motion with 16-bit key channels", base, type);
    }
    for (word = base + 12; word < end; word += 4) {
        get32(m, word, "motion data");
    }
}

/* "NCAM" camera motion: the same {u32 node data; u32 frame count; u16 channels; u16
 * flags} header as a motion (motion_sample_camera and motion_sample_first_node read it; the scripted camera
 * ship_scripted_camera samples it), then the node's key array words and, after `flags & 0xF` of
 * them, their key counts, then the key arrays. The readers take channel 0 (the eye) as
 * {u32 frame; f32 x, y, z} keys interpolated by motion_sampler_position_channel, channel 6 (the target) as
 * 16-byte keys with the vector at +4, and channels 7 and 8 as {u32 frame; s32 value}:
 * 32-bit throughout, and no reader takes another channel's keys. So apart from the two
 * halfwords everything is converted as words, as for a motion. Left in the disc's byte
 * order, the first ship battle's camera read a frame count of 0xF4000000 (244) and
 * sampled no eye or target, so it sat at the scene's origin, inside a ship. */
static void camera_motion(Model *m, uint32_t base, uint32_t end) {
    uint32_t word;

    if (end - base < 12 || !word_done(m, base)) {
        malformed(m, "camera motion without its node data pointer", base, end - base);
    }
    get32(m, base + 4, "camera motion frame count");
    get16(m, base + 8, "camera motion channels");
    get16(m, base + 10, "camera motion flags");
    for (word = base + 12; word < end; word += 4) {
        get32(m, word, "camera motion data");
    }
}

/* A chunk relocated by its POF0 stream (model_chunk_apply_pof0). */
static void pof0_chunk(Model *m, uint32_t chunk) {
    uint32_t length, base, section, commands, end, cursor, limit;

    check(m, chunk, 8, 4, "chunk");
    length = get32(m, chunk + 4, "chunk length");
    base = chunk + 8;
    if ((length & 3) != 0 || (uint64_t)base + length + 8 > m->limit) {
        malformed(m, "chunk length", chunk, length);
    }
    limit = base + length;
    section = limit;
    /* No tag check: model_chunk_apply_pof0 does not read it (see the header comment). */
    end = get32(m, section + 4, "POF0 length");
    commands = section + 8;
    if ((uint64_t)commands + end > m->limit) {
        malformed(m, "POF0 stream past the file", commands, end);
    }
    end += commands;

    /* The pointer words, as model_chunk_apply_pof0 finds them (without consuming the bytes). */
    cursor = base;
    while (commands < end) {
        const uint8_t *command = m->data + commands;
        uint32_t byte = command[0];
        uint32_t offset;

        switch (byte & 0xC0) {
        case 0x00:
            commands++;
            continue;
        case 0x40:
            offset = (byte & ~0xC0u) << 2;
            commands += 1;
            break;
        case 0x80:
            offset = ((byte & ~0xC0u) << 8 | command[1]) << 2;
            commands += 2;
            break;
        default:
            offset = ((byte & ~0xC0u) << 24 | (uint32_t)command[1] << 16 | (uint32_t)command[2] << 8 | command[3]) << 2;
            commands += 4;
            break;
        }
        cursor += offset;
        if (cursor < base || cursor + 4 > limit) {
            malformed(m, "POF0 pointer outside its chunk", cursor, offset);
        }
        get32(m, cursor, "POF0 pointer");
    }

    if (memcmp(m->data + chunk, "NJCM", 4) == 0) {
        object_tree(m, base, base, limit, 0);
    } else if (memcmp(m->data + chunk, "NJTL", 4) == 0) {
        texture_list(m, base, limit);
    } else if (memcmp(m->data + chunk, "NMDM", 4) == 0 || memcmp(m->data + chunk, "NSSM", 4) == 0) {
        motion(m, chunk, base, limit);
    } else if (memcmp(m->data + chunk, "NCAM", 4) == 0) {
        camera_motion(m, base, limit);
    } else {
        warn_once(&warned_pof0, "model chunks other than NJCM, NJTL, NMDM, NSSM and NCAM");
    }
}

/* --------------------------------------------------------------------------- */
/* "GOBJ" and "GRND" bodies: the ground collision (model_file_relocate_block_tree, model_file_relocate_packed_tables and
 * model_file_relocate_linked_tree relocate them; the collision queries read them) */

/* A collision mesh's vertices: one Ninja chunk vertex chunk {u32 header: type in
 * the low byte, size in words in the high half; u32 index offset and count; data},
 * 32-bit words throughout (positions and normals). The readers take a corner's
 * position as the three floats at its index counted in floats from the header, so
 * the whole chunk is converted. Returns its length in words. */
static uint32_t collision_vertices(Model *m, uint32_t vertices) {
    uint32_t header, words, i;

    check(m, vertices, 8, 4, "collision vertices");
    if (word_done(m, vertices)) {
        return (peek32(m, vertices, "collision vertices") >> 16) + 1; /* shared */
    }
    header = get32(m, vertices, "collision vertices");
    words = (header >> 16) + 1;
    check(m, vertices, words * 4, 4, "collision vertices");
    for (i = 1; i < words; i++) {
        get32(m, vertices + 4 * i, "collision vertex");
    }
    return words;
}

/* A collision strip list: `strips` strips {u16 corner count; u16 (no reader; 0 or
 * 0xFFFF); corners}, a corner {u16 vertex (a float index into the vertices); s16
 * flags}, all 16-bit units. A triangle is three consecutive corners: their vertices
 * and the third's flags. Checks every corner's vertex against `floats`; returns the
 * end of the list. */
static uint32_t collision_strips(Model *m, uint32_t cursor, int32_t strips, uint32_t floats) {
    int32_t s;

    for (s = 0; s < strips; s++) {
        uint32_t count = get16(m, cursor, "collision strip length");
        uint32_t c;

        get16(m, cursor + 2, "collision strip");
        if (count < 3) {
            malformed(m, "collision strip shorter than a triangle", cursor, count);
        }
        cursor += 4;
        for (c = 0; c < count; c++, cursor += 4) {
            uint32_t index = get16(m, cursor, "collision corner");
            get16(m, cursor + 2, "collision corner flags");
            if (index + 3 > floats) {
                malformed(m, "collision corner past its vertices", cursor, index);
            }
        }
    }
    return cursor;
}

/* A "GOBJ" node's mesh, as model_probe_triangle_under, model_probe_triangle_at_or_below and model_probe_segment read it:
 * {f32 centre[3]; f32 radius; u32 vertices (field-relative); s32 strip count;
 * f32 matrix[12] at +0x18 (model_probe_store_matrices stores one there, model_probe_map_point loads it);
 * 0x10 bytes (no reader); strips at +0x58}. */
static void collision_mesh(Model *m, uint32_t mesh) {
    uint32_t link, floats = 0, i;
    int32_t strips;

    check(m, mesh, COLLISION_MESH_SIZE, 4, "collision mesh");
    if (word_done(m, mesh)) {
        return; /* shared with an earlier node */
    }
    for (i = 0; i < 0x10; i += 4) {
        get32(m, mesh + i, "collision mesh bounds");
    }
    link = get32(m, mesh + 0x10, "collision mesh vertices");
    strips = (int32_t)get32(m, mesh + 0x14, "collision mesh strip count");
    for (i = 0x18; i < 0x48; i += 4) {
        get32(m, mesh + i, "collision mesh matrix");
    }
    if (link != 0) {
        floats = collision_vertices(m, at(mesh + 0x10, link));
    }
    collision_strips(m, mesh + COLLISION_MESH_SIZE, strips, floats);
}

/* A "GOBJ" body, the node tree model_file_relocate_block_tree relocates and model_probe_triangle_under, model_probe_triangle_at_or_below,
 * model_probe_segment, model_probe_map_point and model_probe_store_matrices walk: 0x34-byte nodes {u32 mesh
 * (node-relative); s16 +0x04 (no reader); s16 selector +0x06; f32 position[3]
 * +0x08; s32 rotation[3] +0x14; f32 scale[3] +0x20; u32 child +0x2C; u32 sibling
 * +0x30 (field-relative)}. */
static void block_tree(Model *m, uint32_t block, int depth) {
    uint32_t data, child, sibling, i;

    if (depth > MAX_DEPTH) {
        malformed(m, "block tree too deep", block, depth);
    }
    check(m, block, NODE_SIZE, 4, "block");
    if (word_done(m, block + 0x2C)) {
        return;
    }
    data = get32(m, block, "block data");
    get16(m, block + 4, "node");
    get16(m, block + 6, "node selector");
    for (i = 8; i < 0x2C; i += 4) {
        get32(m, block + i, "node transform");
    }
    if (data != 0) {
        uint32_t mesh = at(block, data);
        get32(m, mesh + 0x10, "block data link");
        collision_mesh(m, mesh);
    }
    child = get32(m, block + 0x2C, "block child");
    sibling = get32(m, block + 0x30, "block sibling");
    if (child != 0) {
        block_tree(m, at(block + 0x2C, child), depth + 1);
    }
    if (sibling != 0) {
        block_tree(m, at(block + 0x30, sibling), depth + 1);
    }
}

/* model_file_relocate_linked_tree: {u32 tag; u32 data +4 (block-relative); ...; child +0x2C; sibling
 * +0x30}; data names two words after its first, each field-relative. No chunk on
 * the disc has a `next` link, and no reader of this tree is known. */
static void link_tree(Model *m, uint32_t block, int depth) {
    uint32_t data, child, sibling;

    if (depth > MAX_DEPTH) {
        malformed(m, "link tree too deep", block, depth);
    }
    check(m, block, 0x34, 4, "link block");
    if (word_done(m, block + 0x2C)) {
        return;
    }
    data = get32(m, block + 4, "link block data");
    if (data != 0) {
        uint32_t entry = at(block, data) + 4;
        get32(m, entry, "link block entry");
        get32(m, entry + 4, "link block entry");
    }
    child = get32(m, block + 0x2C, "link block child");
    sibling = get32(m, block + 0x30, "link block sibling");
    if (child != 0) {
        link_tree(m, at(block + 0x2C, child), depth + 1);
    }
    if (sibling != 0) {
        link_tree(m, at(block + 0x30, sibling), depth + 1);
    }
}

/* A "GRND" body, the ground grid model_file_relocate_packed_tables relocates ("packed tables") and
 * ground_grid_triangle_at_or_below, ground_grid_nearest_triangle and ground_grid_triangle_under read: {u32 meshes (body-relative); u32
 * cells (field-relative); f32 origin x, z; s16 columns, rows, cell width, cell depth;
 * s16 mesh count +0x18, cell count +0x1A}. Meshes are 0x18 bytes {f32 origin[3];
 * u32 vertices +0x0C; u32 strips +0x10 (field-relative); s32 strip count +0x14 (no
 * reader; it counts the strips up to the vertices)}, cells 8 bytes {s32 count; u32
 * references (field-relative)}, references {s16 mesh; s16 corner}: the triangle
 * from that corner, counted in 4-byte units from the mesh's strips. Vertices and
 * strips as in a GOBJ mesh. Retail's relocation loops run at least once. */
static void packed_tables(Model *m, uint32_t tables) {
    uint32_t primary = get32(m, tables, "packed table");
    uint32_t secondary = get32(m, tables + 4, "packed table");
    int32_t primary_count, secondary_count, meshes_count, columns, rows;
    uint32_t meshes = 0, cells = 0;
    uint32_t *corner_counts; /* each mesh's strip list, in 4-byte units */
    int32_t i, k;

    get32(m, tables + 8, "ground grid origin");
    get32(m, tables + 0xC, "ground grid origin");
    columns = (int16_t)get16(m, tables + 0x10, "ground grid columns");
    rows = (int16_t)get16(m, tables + 0x12, "ground grid rows");
    get16(m, tables + 0x14, "ground grid cell width");
    get16(m, tables + 0x16, "ground grid cell depth");
    primary_count = (int16_t)get16(m, tables + 0x18, "packed table count");
    secondary_count = (int16_t)get16(m, tables + 0x1A, "packed table count");
    meshes_count = primary_count > 0 ? primary_count : 1;
    corner_counts = calloc((size_t)meshes_count, sizeof(*corner_counts));
    if (corner_counts == NULL) {
        malformed(m, "out of memory for the ground meshes", tables, (uint32_t)meshes_count);
    }

    if (primary != 0) {
        uint32_t entry = meshes = tables + primary;
        for (i = 0; i < meshes_count; i++, entry += 0x18) {
            uint32_t vertices, strips, floats = 0;
            int32_t strip_count;

            get32(m, entry, "ground mesh origin");
            get32(m, entry + 4, "ground mesh origin");
            get32(m, entry + 8, "ground mesh origin");
            vertices = get32(m, entry + 0xC, "packed table entry");
            strips = get32(m, entry + 0x10, "packed table entry");
            strip_count = (int32_t)get32(m, entry + 0x14, "ground mesh strip count");
            if (vertices != 0) {
                floats = collision_vertices(m, at(entry + 0xC, vertices));
            }
            if (strips != 0) {
                uint32_t start = at(entry + 0x10, strips);
                corner_counts[i] = (collision_strips(m, start, strip_count, floats) - start) / 4;
            }
        }
    }
    if (secondary != 0) {
        uint32_t entry = cells = at(tables + 4, secondary);
        for (i = 0; i == 0 || i < secondary_count; i++, entry += 8) {
            get32(m, entry, "ground cell count");
            get32(m, entry + 4, "packed table entry");
        }
    }

    /* The readers index the cells by column + columns * row, and from each
     * reference the mesh and the corners of its triangle. */
    if (columns <= 0 || rows <= 0) {
        free(corner_counts);
        return;
    }
    if (cells == 0 || (int64_t)columns * rows > (secondary_count > 0 ? secondary_count : 1)) {
        malformed(m, "ground grid larger than its cells", tables, (uint32_t)(columns * rows));
    }
    for (i = 0; i < columns * rows; i++) {
        uint32_t cell = cells + 8 * (uint32_t)i;
        int32_t count = (int32_t)peek32(m, cell, "ground cell count");
        uint32_t references;

        if (count <= 0) {
            continue;
        }
        if (peek32(m, cell + 4, "ground cell") == 0) {
            malformed(m, "ground cell without references", cell, (uint32_t)count);
        }
        references = at(cell + 4, peek32(m, cell + 4, "ground cell"));
        for (k = 0; k < count; k++) {
            uint32_t reference = references + 4 * (uint32_t)k;
            int32_t mesh_index = (int16_t)get16(m, reference, "ground reference mesh");
            int32_t corner_index = (int16_t)get16(m, reference + 2, "ground reference corner");

            /* The mesh's strip list has converted the corners and checked their
             * vertices; the triangle must lie inside it. */
            if (meshes == 0 || mesh_index < 0 || mesh_index >= meshes_count || corner_index < 0 ||
                (uint32_t)corner_index + 3 > corner_counts[mesh_index]) {
                malformed(m, "ground reference out of range", reference,
                          (uint32_t)mesh_index << 16 | (uint16_t)corner_index);
            }
        }
    }
    free(corner_counts);
}

/* --------------------------------------------------------------------------- */
/* Chunks the record lists name */

static int chunk_kind(uint32_t tag) {
    int i;
    for (i = 0; i < 8; i++) {
        if (chunk_tags[i] == tag) {
            return i;
        }
    }
    return -1;
}

/* A chunk of a +0x14 or +0x18 list, as model_file_resolve_chunk reads it. */
static void listed_chunk(Model *m, uint32_t chunk) {
    uint32_t tag, flags, next;
    int kind;

    check(m, chunk, CHUNK_HEADER_SIZE, 4, "listed chunk");
    tag = get32(m, chunk, "chunk tag");
    flags = get32(m, chunk + 4, "chunk flags");
    next = get32(m, chunk + 8, "chunk next");
    get32(m, chunk + 0xC, "chunk extra");
    kind = chunk_kind(tag);

    if (kind == KIND_GOBJ || kind == KIND_GRND) {
        if (kind == KIND_GOBJ) {
            block_tree(m, chunk + 0x10, 0);
        } else {
            packed_tables(m, chunk + 0x10);
        }
        if (next != 0) {
            link_tree(m, at(chunk, next) + 8, 0);
        }
    } else if (kind < 0 && (flags & 0x80000000u) == 0) {
        if (next != 0) {
            pof0_chunk(m, at(chunk, next));
        }
        pof0_chunk(m, at(chunk, tag));
    }
}

/* A {s32 count; u32 items[count]} list; returns the count (0 for none). */
static uint32_t word_list(Model *m, uint32_t list) {
    int32_t count = (int32_t)get32(m, list, "list count");
    uint32_t i;

    if (count <= 0) {
        return 0;
    }
    if ((uint32_t)count > MAX_LIST) {
        malformed(m, "list count", list, (uint32_t)count);
    }
    check(m, list + 4, (uint32_t)count * 4, 4, "list");
    for (i = 0; i < (uint32_t)count; i++) {
        get32(m, list + 4 + 4 * i, "list item");
    }
    return (uint32_t)count;
}

/* The largest command key a reader looks for (the key tables object_commands_dispatch is given,
 * command_record_find_key's and route_setup_packets_dispatch's callers) is below 16, and every command carries
 * at least one word. A parameter word read as a header gives a larger key, an empty
 * command (a small integer such as the 1 of the attract text objects' lists) or a
 * length that runs past the list. */
#define MAX_COMMAND_KEY 0x40u

/* Whether the words from `cursor` to `end`, still in disc order, walk as command
 * headers to a zero key or exactly to `end`. */
static int command_stream(const Model *m, uint32_t cursor, uint32_t end) {
    while (cursor + 4 <= end) {
        const uint8_t *header = m->data + cursor;
        uint32_t length = (uint32_t)header[0] << 8 | header[1];
        uint32_t key = (uint32_t)header[2] << 8 | header[3];

        if (unit_done(m, cursor) || unit_done(m, cursor + 2)) {
            return 0;
        }
        if (key == 0) {
            return length == 0;
        }
        if (key > MAX_COMMAND_KEY || length == 0 || 4 * (length + 1) > end - cursor) {
            return 0;
        }
        cursor += 4 * (length + 1);
    }
    return cursor == end;
}

/* An object's parameter list: {s32 count; u32 words[8]; commands or more words}, the
 * commands as object_command_record_next walks them. */
static void parameter_list(Model *m, uint32_t list) {
    int32_t count = (int32_t)get32(m, list, "parameter count");
    uint32_t i, cursor, end, next;

    if (count <= 0) {
        return;
    }
    if ((uint32_t)count > MAX_LIST) {
        malformed(m, "parameter count", list, (uint32_t)count);
    }
    check(m, list + 4, (uint32_t)count * 4, 4, "parameter list");
    end = list + 4 + (uint32_t)count * 4;
    for (i = 0; i < 8 && i < (uint32_t)count; i++) {
        get32(m, list + 4 + 4 * i, "parameter");
    }
    cursor = list + 4 + 8 * 4;
    if (cursor < end && command_stream(m, cursor, end)) {
        while (cursor + 4 <= end) {
            int16_t length = (int16_t)get16(m, cursor, "command length");
            uint16_t key = get16(m, cursor + 2, "command key");

            if (key == 0) {
                cursor += 4;
                break;
            }
            next = cursor + 4 * ((uint32_t)length + 1);
            for (cursor += 4; cursor < next; cursor += 4) {
                get32(m, cursor, "command word");
            }
        }
    }
    /* Parameter words, and words after the end marker (not read); converting them as
     * words keeps every word of the list in one byte order. */
    for (; cursor + 4 <= end; cursor += 4) {
        if (!unit_done(m, cursor) && !unit_done(m, cursor + 2)) {
            get32(m, cursor, "parameter");
        }
    }
}

static void record(Model *m, uint32_t offset) {
    uint32_t words[9];
    uint32_t i, j, count;

    check(m, offset, RECORD_SIZE, 4, "record");
    for (i = 0; i < 9; i++) {
        words[i] = get32(m, offset + 4 * i, "record");
    }
    for (i = 0x44; i < RECORD_SIZE; i += 4) {
        get32(m, offset + i, "record placement");
    }
    for (i = 2; i <= 7; i++) { /* +0x08 .. +0x1C */
        if (words[i] == 0) {
            continue;
        }
        if (i == 4) {
            parameter_list(m, words[i]);
            continue;
        }
        count = word_list(m, words[i]);
        for (j = 0; j < count && i >= 5; j++) {
            uint32_t item = peek32(m, words[i] + 4 + 4 * j, "list item");
            if (item == 0) {
                continue;
            }
            if (i == 7) {
                pof0_chunk(m, item); /* model_load_relocate_mld bind_chunks */
            } else {
                listed_chunk(m, item); /* model_file_resolve_chunk */
            }
        }
    }
    /* words[8], the texture list, is converted by model_file_relocate_texture_list. */
}

/* --------------------------------------------------------------------------- */
/* Files already relocated */

#define RECORDS 32

typedef struct Relocated {
    const void *file;
    uint32_t words[2];
} Relocated;

static Relocated relocated[RECORDS];
static unsigned relocated_next;

static int already_relocated(const uint8_t *file) {
    unsigned i;
    for (i = 0; i < RECORDS; i++) {
        if (relocated[i].file == file && memcmp(relocated[i].words, file, sizeof(relocated[i].words)) == 0) {
            return 1;
        }
    }
    return 0;
}

void skies_model_file_relocated(void *file) {
    unsigned i;
    Relocated *entry = NULL;

    for (i = 0; i < RECORDS; i++) {
        if (relocated[i].file == file) {
            entry = &relocated[i];
        }
    }
    if (entry == NULL) {
        entry = &relocated[relocated_next];
        relocated_next = (relocated_next + 1) % RECORDS;
    }
    entry->file = file;
    memcpy(entry->words, file, sizeof(entry->words));
}

/* --------------------------------------------------------------------------- */

int skies_model_file_to_host(void *file, unsigned int length) {
    Model m;
    uint32_t table;
    uint32_t count, records, i;

    if (file == NULL) {
        skies_log(SKIES_LOG_FATAL, MODULE, "model file is null");
        skies_exit(1);
    }
    if (already_relocated(file)) {
        skies_log(SKIES_LOG_WARNING, MODULE, "model file %p is already relocated; not relocating it again", file);
        return 0;
    }

    /* The model part ends at the texture table, which texture_cache_register_archive_texture has put into host
     * order; without one, at the block's end. */
    memcpy(&table, (uint8_t *)file + 0x10, sizeof(table));
    m.data = file;
    if (table >= HEADER_SIZE && (length == 0 || table <= length)) {
        m.limit = table;
    } else if (length >= HEADER_SIZE) {
        m.limit = length;
    } else {
        skies_log(SKIES_LOG_FATAL, MODULE, "model file %p: no texture table (0x%X) and no block size (0x%X)", file,
                  table, length);
        skies_exit(1);
    }
    m.done = calloc(m.limit / 16 + 1, 1);
    if (m.done == NULL) {
        skies_log(SKIES_LOG_FATAL, MODULE, "out of memory converting model file %p", file);
        skies_exit(1);
    }

    count = get32(&m, 0, "record count");
    records = get32(&m, 4, "records offset");
    get32(&m, 8, "header");
    get32(&m, 0xC, "header");
    if (records != 0) {
        if ((int32_t)count < 0 || count > MAX_LIST) {
            malformed(&m, "record count", 0, count);
        }
        check(&m, records, count * RECORD_SIZE, 4, "records");
        for (i = 0; i < count; i++) {
            record(&m, records + i * RECORD_SIZE);
        }
    }

    free(m.done);
    skies_log(SKIES_LOG_DEBUG, MODULE, "model file %p: %u records in host order", file, count);
    return 1;
}

/* Save states (src/features/savestate): the blocks already converted. */
void skies_state_model_data(SkiesState *state) {
    SKIES_STATE_VALUE(state, relocated);
    SKIES_STATE_VALUE(state, relocated_next);
}
