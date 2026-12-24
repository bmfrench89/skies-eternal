/*
 * chunk_scan: the first time an object tree is posed by a motion, find out what its
 * models hold, so later draws can pick a drawer: whether any vertex chunk carries
 * weights (kind 0x2C) and whether any strip chunk has attribute bit 8. The answers go
 * in the root node's flags (0x4000 no weights, 0x8000 no such strip, 0x10000 scanned).
 *
 * The functions are in retail address order (0x802AB23C to 0x802AB340) and still
 * carry their address names. A comment that begins "Override for" says what the port
 * changed from the decomp's source.
 */

#include "guest.h"
#include "njobject.h"

typedef signed short s16;
typedef unsigned short u16;
typedef signed int s32;
typedef unsigned int u32;

typedef void (*ModelDrawer)(NjChunkModel *model);

extern s16 *define_chunk_strips[];   /* the strip lists a model's "define" chunks cached */
extern s32 open_define_chunks;
extern s32 chunk_scan_weighted_seen;      /* a weighted vertex chunk was seen */
extern s32 chunk_scan_attribute_8_seen;      /* a strip with attribute bit 8 was seen */

extern void chunk_cpu_walk_tree_without_motion(NjObject *object, ModelDrawer drawer);

s32 chunk_scan_weighted_vertices(NjChunkModel *model);
void chunk_scan_flagged_strip(s16 *cursor);

/* --- 0x802AB23C: note once whether an object tree has weighted vertices and a flagged strip --- */

void chunk_scan_note_tree_features(NjObject *object)
{
    if ((object->flags & 0x10000) == 0) {
        chunk_scan_weighted_seen = 0;
        chunk_scan_attribute_8_seen = 0;
        chunk_cpu_walk_tree_without_motion(object, (ModelDrawer)chunk_scan_weighted_vertices);
        if (chunk_scan_weighted_seen != 1) {
            object->flags |= 0x4000;
        }
        if (chunk_scan_attribute_8_seen != 1) {
            object->flags |= 0x8000;
        }
        object->flags |= 0x10000;
    }
}

/* --- 0x802AB2C4: scan a chunk model's vertex list for weighted chunks --- */

/*
 * Override for src/matching/fn_802AB2C4.c (scan a Ninja chunk model's vertex list for
 * weighted chunks): the model (NJS_CNK_MODEL, model file data) keeps its retail
 * layout, so its vertex and polygon list words hold guest addresses (guest.h; the
 * model relocation model_chunk_apply_pof0 stores them so) and are read through HOST().
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008.
 *
 * Walks the vertex list (header word: kind in the low byte, size in words in the high
 * half; 0xFF ends it) and sets chunk_scan_weighted_seen when a kind 0x2C chunk appears, then scans
 * the polygon list (chunk_scan_flagged_strip). Returns 0.
 */

s32 chunk_scan_weighted_vertices(NjChunkModel *model)
{
    u32 word;
    u32 *record;
    u32 count;

    if (model->vlist != 0) {
        record = (u32 *)HOST(model->vlist);
        while (((word = record[0]) & 0xFF) != 0xFF) {
            count = word >> 16;
            record += 2;
            if ((s32)(word & 0xFF) == 0x2C) {
                chunk_scan_weighted_seen = 1;
            }
            record += count - 1;
        }
    }
    if (model->plist != 0) {
        chunk_scan_flagged_strip(HOST(model->plist));
    }
    return 0;
}

/* --- 0x802AB340: scan a chunk model's strip list for a flagged strip --- */

void chunk_scan_flagged_strip(s16 *cursor) {
    s16 word;
    s16 op;
    s16 count;
    u16 length;
    s16 attr;

    while ((word = *cursor++) != 0xFF) {
        op = word & 0xFF;
        if (op < 8) {
            switch (op) {
            case 4:
                define_chunk_strips[(s16)((word >> 8) & 0xFF)] = cursor;
                open_define_chunks++;
                return;
            case 5:
                chunk_scan_flagged_strip(define_chunk_strips[(s16)((word >> 8) & 0xFF)]);
                open_define_chunks--;
                break;
            case 3:
                break;
            }
        } else if (op < 0x10) {
            cursor++;
            if ((*cursor & 0x18) != 0) {
                cursor += 8;
            }
        } else if (op < 0x40) {
            count = *cursor++;
            cursor += count;
        } else {
            length = *(u16 *)cursor;
            cursor += 2;
            attr = (word >> 8) & 8;
            if ((attr & 8) != 0) {
                chunk_scan_attribute_8_seen = 1;
            }
            cursor += length - 1;
        }
    }
}

/* --- the port's own: whether the layered passes draw anything --- */

/*
 * A model with see-through strips is drawn twice: draw_pass 3 to 6 record the strips with
 * attribute 8 for sorting by depth, and pass 2 draws the rest. In the layered pass every body part
 * has its textures and materials set, twice over in pass 4, though only a few have such a strip;
 * and for a character with none its whole skeleton is posed and transformed for a recording that is
 * then thrown away. Retail has a scan for the second case (above) and never enables it; its flag
 * 0x4000 would also move models to another drawing path. These answer for one part and for a
 * tree. A tree's answer is kept in flags of its own in the root node, which loading a model
 * anew clears. The third says that every such strip uses only vertices of its own part, so the
 * layered pass need not transform those of the parts it does not draw.
 */
enum { LAYERS_SCANNED = 0x10000000, LAYERS_FOUND = 0x20000000, LAYERS_OWN = 0x40000000 };
extern s32 draw_pass;
extern s32 chunk_draw_flags;
extern s32 forced_strip_keep_mask, forced_strip_set_mask;

static int strips_layered(const s16 *cursor) {
    s16 word;
    while ((word = *cursor++) != 0xFF) {
        const s32 op = word & 0xFF;
        if (op == 4 || op == 5) {
            return 1; /* defines strips for another part to draw, or draws such: both must be walked */
        } else if (op < 8) {
        } else if (op < 0x10) {
            cursor++;
            if ((*cursor & 0x18) != 0) {
                cursor += 8;
            }
        } else if (op < 0x40) {
            const s16 count = *cursor++;
            cursor += count;
        } else {
            if ((word >> 8) & 8) {
                return 1;
            }
            cursor += *(const u16 *)cursor + 1;
        }
    }
    return 0;
}

/* What the strip walkers' forced bits make of attribute 8: 1 all strips, 0 none, -1 as they are. */
static int forced_layered(void) {
    if ((chunk_draw_flags & 0x800) == 0) {
        return -1;
    }
    return (forced_strip_set_mask & 0x800) != 0 ? 1 : (forced_strip_keep_mask & 0x800) == 0 ? 0 : -1;
}

int skies_strips_draw(const s16 *strips) {
    int forced;
    if (draw_pass < 3) {
        return 1;
    }
    forced = forced_layered();
    return forced >= 0 ? forced : strips_layered(strips);
}

static int tree_layered(const NjObject *node) {
    for (; node != 0; node = (const NjObject *)HOST(node->next)) {
        const NjChunkModel *model = (const NjChunkModel *)HOST(node->model);
        if ((model != 0 && model->plist != 0 && strips_layered((const s16 *)HOST(model->plist))) ||
            tree_layered((const NjObject *)HOST(node->child))) {
            return 1;
        }
    }
    return 0;
}

/* Whether a part's layered strips use only the vertices its own list makes. */
static int model_own(const NjChunkModel *model) {
    const u32 *vertices;
    const s16 *cursor;
    s16 word;
    u32 first, count;
    if (model->vlist == 0) {
        return 0;
    }
    vertices = (const u32 *)HOST(model->vlist);
    if ((vertices[0] & 0xFF) == 0xFF) {
        return 0;
    }
    first = vertices[1] & 0xFFFF;
    count = vertices[1] >> 16;
    if ((vertices[(vertices[0] >> 16) + 1] & 0xFF) != 0xFF) {
        return 0; /* more than one list: not followed */
    }
    cursor = (const s16 *)HOST(model->plist);
    while ((word = *cursor++) != 0xFF) {
        const s32 op = word & 0xFF;
        if (op == 4 || op == 5) {
            return 0;
        } else if (op < 8) {
        } else if (op < 0x10) {
            cursor++;
            if ((*cursor & 0x18) != 0) {
                cursor += 8;
            }
        } else if (op < 0x40) {
            const s16 size = *cursor++;
            cursor += size;
        } else {
            if ((word >> 8) & 8) {
                const s16 *at = cursor + 2;
                const s32 step = (op == 0x40 ? 1 : 3) + ((cursor[1] >> 14) & 3);
                s32 strips = cursor[1] & 0x3FFF;
                if (op > 0x42) {
                    return 0;
                }
                for (; strips != 0; strips--) {
                    s32 left = *at < 0 ? -*at : *at;
                    for (at++; left != 0; left--, at += step) {
                        if ((u32)(u16)*at - first >= count) {
                            return 0;
                        }
                    }
                }
            }
            cursor += *(const u16 *)cursor + 1;
        }
    }
    return 1;
}

static int tree_own(const NjObject *node) {
    for (; node != 0; node = (const NjObject *)HOST(node->next)) {
        const NjChunkModel *model = (const NjChunkModel *)HOST(node->model);
        if (model != 0) {
            const u32 *vertices = (const u32 *)HOST(model->vlist);
            if (vertices != 0 && (vertices[0] & 0xFF) == 0x2C) {
                return 0; /* weighted: parts add to each other's vertices */
            }
            if (model->plist != 0 && strips_layered((const s16 *)HOST(model->plist)) && !model_own(model)) {
                return 0;
            }
        }
        if (!tree_own((const NjObject *)HOST(node->child))) {
            return 0;
        }
    }
    return 1;
}

static int own_only; /* the tree being drawn is one whose idle parts need no transform */

/* A part in a pass that draws none of its strips, whose vertices no other part uses. */
int skies_part_idle(const s16 *strips) {
    return own_only && (strips == 0 || !strips_layered(strips));
}

/* `plain`: the staged command changes no vertices on the way (no shape motion). */
void skies_tree_begin(const NjObject *root, int plain) {
    own_only = plain && draw_pass >= 3 && root != 0 && (root->flags & (LAYERS_SCANNED | LAYERS_OWN)) == (LAYERS_SCANNED | LAYERS_OWN) &&
               forced_layered() < 0;
}

void skies_tree_end(void) { own_only = 0; }

int skies_tree_draws(NjObject *root) {
    int forced;
    if (draw_pass < 3 || root == 0) {
        return 1;
    }
    forced = forced_layered();
    if (forced >= 0) {
        return forced;
    }
    if ((root->flags & LAYERS_SCANNED) == 0) {
        root->flags |= LAYERS_SCANNED | (!tree_layered(root) ? 0 : tree_own(root) ? LAYERS_FOUND | LAYERS_OWN : LAYERS_FOUND);
    }
    return (root->flags & LAYERS_FOUND) != 0;
}
