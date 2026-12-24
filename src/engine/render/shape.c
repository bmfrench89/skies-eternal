/*
 * shape: shape motion, which moves a model's vertices rather than its nodes (faces,
 * cloth, anything that bends without bones).
 *
 * A shape motion ("NSSM") has, for each node of the object tree, a vertex channel
 * and a normal channel of keys; a key is a frame and a whole array of positions or
 * normals. The walk here is motion.c's walk with one more step: before a node's
 * model is drawn, its vertex chunk list is copied into a work buffer (shape_set_output_buffer
 * sets it) with each position and normal blended between the two keys around the
 * frame, the model's vertex list word is pointed at the copy for the draw, and put
 * back afterwards. A node without a model, or a hidden one, only steps the shape
 * record on. The second half does the same for two motions blended by a weight.
 *
 * The functions are in retail address order (0x802A8F48 to 0x802AA110) and still
 * carry their address names. A comment that begins "Override for" says what the port
 * changed from the decomp's source.
 */

#include "guest.h"
#include "njmotion.h"
#include "njobject.h"

typedef unsigned char u8;
typedef unsigned short u16;
typedef signed int s32;
typedef unsigned int u32;
typedef float f32;

/* A word of a vertex chunk list. */
typedef union StreamWord {
    u32 word;
    float value;
} StreamWord;

/* A shape motion's header. */
typedef struct ShapeMotion {
    u32 nodes;        /* the node records' address */
    u32 frame_count;
    u16 type;         /* which channels a node has: 0x10 vertices, 0x20 normals */
    u16 channels;     /* low bits: channels per node */
} ShapeMotion;

extern SkiesNjShapeDispatch shape_dispatch_records[2];
extern StreamWord *shape_morph_output;   /* where a morphed vertex list is written */
extern float shape_motion_link_blend;         /* the blend between two linked shape motions */

extern s32 render_matrix_pop(void);
extern s32 render_matrix_push(void);
extern void motion_find_keys_32bit(u8 *keys, u32 stride, u32 count, void *lower_out, void *upper_out, f32 *fraction, f32 time);
extern void motion_apply_node_linked(void *item);
extern void motion_setup_linked_records(SkiesNjMotionLink *pair, f32 value);
extern void motion_walk_tree_linked(NjObject *node);
extern void motion_apply_node(void *item);
extern void motion_setup_first_record(void *object, f32 value);
extern void motion_walk_tree(NjObject *node);

void shape_morph_and_step(NjChunkModel *model, GuestPtr *output);
void shape_select_record(u32 index);
void shape_setup_record(ShapeMotion *motion, f32 value);
void shape_step_past_node(void);
void shape_walk_tree(NjObject *node);
void shape_morph_between_keys(void *positionTrack, u32 positionTime, void *normalTrack,
                 u32 normalTime, StreamWord *input, GuestPtr *output, float scale);
void shape_morph_model(NjChunkModel *model, GuestPtr *output);
void shape_morph_and_step_blended(void *object, unsigned int *output);
void shape_step_both_past_node(void);
void shape_setup_linked_records(SkiesNjMotionLink *link, float value);
void shape_walk_tree_blended(NjObject *node);
void shape_morph_between_blended(void *position0, u32 timeP0, void *normal0, u32 timeN0,
                 void *position1, u32 timeP1, void *normal1, u32 timeN1,
                 StreamWord *input, GuestPtr *output, float scale0, float scale1, float blend);
void shape_morph_model_blended(NjChunkModel *model, GuestPtr *output);

/* --- 0x802A8F48: morph a model by the shape motion and step its record to the next node --- */

static inline u32 add_step(u32 step, u32 first) {
    return first + step;
}

void shape_morph_and_step(NjChunkModel *model, GuestPtr *output) {
    SkiesNjShapeDispatch *state;
    u32 zero;
    u32 first;
    u32 step;
    u32 value;

    shape_morph_model(model, output);
    state = shape_dispatch;
    zero = 0;
    first = state->node_00;
    step = state->node_size_08;
    value = add_step(step, first);
    state->node_00 = value;
    shape_dispatch->keys_0C = value;
    state = shape_dispatch;
    state->counts_10 = value + state->keys_size_04;
    shape_dispatch->index_1C = zero;
}

/* --- 0x802A8FA0: set the buffer morphed vertex lists are written to --- */

/*
 * Override for src/matching/fn_802A8FA0.c: the stream buffer is a host pointer.
 * Retail takes it as an int and stores it in shape_morph_output, which shape_morph_between_keys and
 * shape_morph_between_blended read as a pointer.
 * Port rule: preserve retail ABI and data assumptions.
 */

void shape_set_output_buffer(StreamWord *buffer)
{
    shape_morph_output = buffer;
}

/* --- 0x802A8FA8: select a shape motion record --- */

void shape_select_record(u32 index) {
    index *= sizeof(SkiesNjShapeDispatch);
    shape_dispatch = (SkiesNjShapeDispatch *)((char *)shape_dispatch_records + index);
}

/* --- 0x802A8FC0: set the current record up from a shape motion at a frame --- */

static inline void finish_state(u32 zero)
{
    SkiesNjShapeDispatch *state;
    u32 first;

    state = shape_dispatch;
    first = state->node_00;
    state->keys_0C = first;
    state = shape_dispatch;
    state->counts_10 = first + state->keys_size_04;
    shape_dispatch->index_1C = zero;
}

void shape_setup_record(ShapeMotion *motion, f32 value)
{
    SkiesNjShapeDispatch *state;
    u32 zero;
    u32 step;

    zero = 0;

    state = shape_dispatch;
    state->node_00 = motion->nodes;
    shape_dispatch->frame_count_18 = motion->frame_count;
    shape_dispatch->frame_14 = value;
    shape_dispatch->index_1C = zero;
    shape_dispatch->flags_20 = motion->type;
    step = (motion->channels & ~0xC0) * 4;
    shape_dispatch->keys_size_04 = step;
    shape_dispatch->node_size_08 = step + step;
    finish_state(zero);
}

/* --- 0x802A9040: step the current record past a node without a model --- */

void shape_step_past_node(void) {
    SkiesNjShapeDispatch *state;
    u32 zero;
    u32 value;

    state = shape_dispatch;
    zero = 0;
    value = state->node_00;
    value += state->node_size_08;
    state->node_00 = value;
    shape_dispatch->keys_0C = value;
    state = shape_dispatch;
    state->counts_10 = value + state->keys_size_04;
    shape_dispatch->index_1C = zero;
}

/* --- 0x802A907C: walk and draw an object tree under a motion and a shape motion --- */

void shape_walk_tree(NjObject *node)
{
    RenderDispatch *dispatch = node_render_dispatch;
    NjChunkModel *model;
    GuestPtr replacement;
    GuestPtr original;
    do {
        render_matrix_push();
        motion_apply_node(node);
        if (!(node->flags & 0x80)) {
            model = ((NjChunkModel *)skies_host_address(node->model));
            if (model && !(node->flags & 8)) {
                shape_morph_and_step(model, &replacement);
                original = model->vlist;
                model->vlist = replacement;
                dispatch->callback(model);
                model->vlist = original;
            } else {
                shape_step_past_node();
            }
        } else {
            if (node->model && !(node->flags & 8)) {
                dispatch->callback(((NjChunkModel *)skies_host_address(node->model)));
            }
        }
        if (node->child) {
            shape_walk_tree(((NjObject *)skies_host_address(node->child)));
        }
        render_matrix_pop();
        node = ((NjObject *)skies_host_address(node->next));
    } while (node);
}

/* --- 0x802A9338: draw an object tree with a motion and an optional shape motion --- */

void shape_draw_tree_with_motion(NjObject *object, void *motion, void *shape,
                 void (*callback)(void *),
                 float scale)
{
    RenderDispatch *dispatch = node_render_dispatch;

    motion_setup_first_record(motion, scale);
    dispatch->callback = callback;

    if (shape == 0) {
        motion_walk_tree(object);
    } else {
        shape_select_record(0);
        shape_setup_record(shape, scale);
        shape_walk_tree(object);
    }
}

/* --- 0x802A93CC: morph a vertex list between two shape keys --- */

/*
 * Override for src/matching/fn_802A93CC.c (morph a vertex list between two shape
 * keys): a shape key (NSSM chunk data) keeps its retail 8 bytes, so its value array
 * word is a guest address read through HOST(), and the morphed list's address goes
 * out as a guest address, because the caller stores it in the model's vertex list
 * word (shape_walk_tree).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008.
 *
 * Brackets the frame in the vertex and normal tracks that are present (motion_find_keys_32bit,
 * 8-byte keys) and walks the vertex chunk list into the work buffer shape_morph_output:
 * each chunk's two header words are copied; per vertex, positions (and normals for
 * types 0x29..0x2C) come from the blend of the two keys' arrays when the track is
 * present, else from the source; colour (0x23, 0x2A) and extra (0x24, 0x2B, 0x2C)
 * words are copied. The 0xFF end word is copied too.
 */

#pragma STDC FP_CONTRACT ON /* retail: #pragma fp_contract on (decision 0013) */
void shape_morph_between_keys(void *positionTrack, u32 positionTime, void *normalTrack,
                 u32 normalTime, StreamWord *input, GuestPtr *output, float scale)
{
    float positionWeight;
    SkiesNjShapeKey *positionFirst, *positionSecond;
    float normalWeight;
    SkiesNjShapeKey *normalFirst, *normalSecond;
    float inversePosition, inverseNormal;
    float *positionA, *normalA, *positionB, *normalB;
    u32 header;
    StreamWord *stream;
    StreamWord *dest;
    StreamWord *source;
    u32 length, kind;
    int count, position, normal, color, extra;
    int i;
    if (positionTrack) {
        motion_find_keys_32bit(positionTrack, 8, positionTime, &positionFirst, &positionSecond, &positionWeight, scale);
        inversePosition = 1.0f - positionWeight;
        positionA = (float *)HOST(positionFirst->values_04);
        positionB = (float *)HOST(positionSecond->values_04);
    }
    if (normalTrack) {
        motion_find_keys_32bit(normalTrack, 8, normalTime, &normalFirst, &normalSecond, &normalWeight, scale);
        inverseNormal = 1.0f - normalWeight;
        normalA = (float *)HOST(normalFirst->values_04);
        normalB = (float *)HOST(normalSecond->values_04);
    }
    stream = input;
    dest = shape_morph_output;
    *output = GUEST(dest);
    for (;;) {
        header = stream->word;
        kind = header & 255;
        if (kind == 255) { dest->word = header; break; }
        length = header >> 16;
        count = stream[1].word >> 16;
        source = stream;
        switch (kind) {
        case 0x22: position=1; normal=0; color=0; extra=0; break;
        case 0x23: position=1; normal=0; color=1; extra=0; break;
        case 0x24: position=1; normal=0; color=0; extra=1; break;
        case 0x29: position=1; normal=1; color=0; extra=0; break;
        case 0x2A: position=1; normal=1; color=1; extra=0; break;
        case 0x2B: position=1; normal=1; color=0; extra=1; break;
        case 0x2C: position=1; normal=1; color=0; extra=1; break;
        default: position=0; normal=0; color=0; extra=0; break;
        }
        dest[0].word = header;
        dest[1].word = stream[1].word;
        source += 2;
        dest += 2;
        for (i = 0; i < count; ++i) {
            if (position) {
                if (positionTrack) {
                    dest[0].value = positionA[0] * inversePosition + positionB[0] * positionWeight;
                    dest[1].value = positionA[1] * inversePosition + positionB[1] * positionWeight;
                    dest[2].value = positionA[2] * inversePosition + positionB[2] * positionWeight;
                    positionA += 3; positionB += 3;
                } else {
                    dest[0].value = source[0].value;
                    dest[1].value = source[1].value;
                    dest[2].value = source[2].value;
                }
                dest += 3; source += 3;
            }
            if (normal) {
                if (normalTrack) {
                    dest[0].value = normalA[0] * inverseNormal + normalB[0] * normalWeight;
                    dest[1].value = normalA[1] * inverseNormal + normalB[1] * normalWeight;
                    dest[2].value = normalA[2] * inverseNormal + normalB[2] * normalWeight;
                    normalA += 3; normalB += 3;
                } else {
                    dest[0].value = source[0].value;
                    dest[1].value = source[1].value;
                    dest[2].value = source[2].value;
                }
                dest += 3; source += 3;
            }
            if (color) { dest->word = source->word; ++source; ++dest; }
            if (extra) { dest->word = source->word; ++source; ++dest; }
        }
        stream += length + 1;
    }
}
#pragma STDC FP_CONTRACT DEFAULT /* retail: #pragma fp_contract reset (decision 0013) */

/* --- 0x802A9714: morph a model's vertex list by the shape motion --- */

/*
 * Override for src/matching/fn_802A9714.c (morph a model's vertex list by the active
 * shape motion): the shape motion record keeps its retail layout (njmotion.h), so its
 * key and count cursors are guest addresses, as are the key array addresses they
 * lead to; the vertex list word is a guest address (model file data), passed to
 * shape_morph_between_keys as the host pointer, and the result is a guest address.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008.
 *
 * A model without a vertex list gives 0. With shape type flag 0x10 the next channel
 * is the vertex track, with 0x20 the normal track (each advances the channel index).
 * With either track, shape_morph_between_keys writes the morphed list into the work buffer and
 * the result is its address; otherwise the result is the model's own list.
 */

void shape_morph_model(NjChunkModel *model, GuestPtr *output)
{
    void *first;
    u32 firstValue;
    void *second;
    u32 secondValue;
    u32 index;

    if (model->vlist == 0) {
        *output = 0;
        return;
    }

    if (shape_dispatch->flags_20 & 0x10) {
        index = shape_dispatch->index_1C;
        first = HOST(((GuestPtr *)HOST(shape_dispatch->keys_0C))[index]);
        if (first != 0) {
            firstValue = ((u32 *)HOST(shape_dispatch->counts_10))[index];
        }
        shape_dispatch->index_1C++;
    } else {
        first = 0;
    }

    if (shape_dispatch->flags_20 & 0x20) {
        index = shape_dispatch->index_1C;
        second = HOST(((GuestPtr *)HOST(shape_dispatch->keys_0C))[index]);
        if (second != 0) {
            secondValue = ((u32 *)HOST(shape_dispatch->counts_10))[index];
        }
        shape_dispatch->index_1C++;
    } else {
        second = 0;
    }

    if (first != 0 || second != 0) {
        shape_morph_between_keys(first, firstValue, second, secondValue,
                    HOST(model->vlist), output, shape_dispatch->frame_14);
    } else {
        *output = model->vlist;
    }
}

/* --- 0x802A9804: morph a model by both shape motions and step both records --- */

void shape_morph_and_step_blended(void *object, unsigned int *output) {
    shape_morph_model_blended(object, output);
    shape_select_record(1);
    shape_step_past_node();
    shape_select_record(0);
    shape_step_past_node();
}

/* --- 0x802A983C: step both records past a node without a model --- */

void shape_step_both_past_node(void) {
    shape_select_record(1);
    shape_step_past_node();
    shape_select_record(0);
    shape_step_past_node();
}

/* --- 0x802A9870: set both records up from a link of two shape motions --- */

/*
 * Override for src/matching/fn_802A9870.c (set up both shape motion records from a
 * link of two shape motions): the link keeps its retail 0x10 bytes
 * (SkiesNjMotionLink, njmotion.h), so its two shape motion words are guest
 * addresses, read through HOST(); model_draw_blended_motions passes the link route_object_draw_blended built.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008.
 *
 * Sets up shape record 1 from the second shape motion at the second frame and
 * record 0 from the first at the first frame (shape_select_record, shape_setup_record), then keeps
 * the blend weight in shape_motion_link_blend.
 */

void shape_setup_linked_records(SkiesNjMotionLink *link, float value) {
    shape_select_record(1);
    shape_setup_record(HOST(link->second_04), link->second_frame_0C);
    shape_select_record(0);
    shape_setup_record(HOST(link->first_00), link->first_frame_08);
    shape_motion_link_blend = value;
}

/* --- 0x802A98D8: walk and draw an object tree under two blended motions and shape motions --- */

void shape_walk_tree_blended(NjObject *node)
{
    RenderDispatch *dispatch = node_render_dispatch;
    NjChunkModel *model;
    GuestPtr replacement;
    GuestPtr original;
    do {
        render_matrix_push();
        motion_apply_node_linked(node);
        if (!(node->flags & 0x80)) {
            model = ((NjChunkModel *)skies_host_address(node->model));
            if (model && !(node->flags & 8)) {
                shape_morph_and_step_blended(model, &replacement);
                original = model->vlist;
                model->vlist = replacement;
                dispatch->callback(model);
                model->vlist = original;
            } else {
                shape_step_both_past_node();
            }
        } else {
            if (node->model && !(node->flags & 8)) {
                dispatch->callback(((NjChunkModel *)skies_host_address(node->model)));
            }
        }
        if (node->child) {
            shape_walk_tree_blended(((NjObject *)skies_host_address(node->child)));
        }
        render_matrix_pop();
        node = ((NjObject *)skies_host_address(node->next));
    } while (node);
}

/* --- 0x802A9B94: draw an object tree with two blended motions and optional shape motions --- */

void shape_draw_tree_blended(NjObject *object, void *motion, void *shape,
                 void (*callback)(void *),
                 float scale)
{
    RenderDispatch *dispatch = node_render_dispatch;

    motion_setup_linked_records(motion, scale);
    dispatch->callback = callback;

    if (shape == 0) {
        motion_walk_tree_linked(object);
    } else {
        shape_setup_linked_records(shape, scale);
        shape_walk_tree_blended(object);
    }
}

/* --- 0x802A9C20: morph a vertex list between two blended shape motions --- */

/*
 * Override for src/matching/fn_802A9C20.c (morph a vertex list between two blended
 * shape motions): a shape key (NSSM chunk data) keeps its retail 8 bytes, so its
 * value array word is a guest address read through HOST(), and the morphed list's
 * address goes out as a guest address, because the caller stores it in the model's
 * vertex list word (shape_walk_tree_blended).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008.
 *
 * Brackets each motion's frame in its vertex and normal tracks that are present
 * (motion_find_keys_32bit, 8-byte keys) and walks the vertex chunk list into the work buffer
 * shape_morph_output: each chunk's two header words are copied; per vertex, each motion's
 * position (and normal for types 0x29..0x2C) is its keys' blend when the track is
 * present, else the source's, and the two are mixed by `blend`; colour and extra
 * words are copied. The 0xFF end word is copied too.
 */

#pragma STDC FP_CONTRACT ON /* retail: #pragma fp_contract on (decision 0013) */
void shape_morph_between_blended(void *position0,u32 timeP0,void *normal0,u32 timeN0,
    void *position1,u32 timeP1,void *normal1,u32 timeN1,
    StreamWord *input,GuestPtr *output,float scale0,float scale1,float blend)
{
    float weight_p0;
    SkiesNjShapeKey *first_p0, *second_p0;
    float weight_n0;
    SkiesNjShapeKey *first_n0, *second_n0;
    float weight_p1;
    SkiesNjShapeKey *first_p1, *second_p1;
    float weight_n1;
    SkiesNjShapeKey *first_n1, *second_n1;
    float inverse_blend=1.0f-blend;
    float inverse_p0, inverse_n0, inverse_p1, inverse_n1;
    float *a_p0,*a_n0,*b_p0,*b_n0,*a_p1,*a_n1,*b_p1,*b_n1;
    u32 header;
    StreamWord *stream,*dest,*source;
    u32 length,kind;
    int count,index,position,normal,color,extra;
    if (position0) {
        motion_find_keys_32bit(position0,8,timeP0,&first_p0,&second_p0,&weight_p0,scale0);
        inverse_p0=1.0f-weight_p0;
        a_p0=(float *)HOST(first_p0->values_04); b_p0=(float *)HOST(second_p0->values_04);
    }
    if (normal0) {
        motion_find_keys_32bit(normal0,8,timeN0,&first_n0,&second_n0,&weight_n0,scale0);
        inverse_n0=1.0f-weight_n0;
        a_n0=(float *)HOST(first_n0->values_04); b_n0=(float *)HOST(second_n0->values_04);
    }
    if (position1) {
        motion_find_keys_32bit(position1,8,timeP1,&first_p1,&second_p1,&weight_p1,scale1);
        inverse_p1=1.0f-weight_p1;
        a_p1=(float *)HOST(first_p1->values_04); b_p1=(float *)HOST(second_p1->values_04);
    }
    if (normal1) {
        motion_find_keys_32bit(normal1,8,timeN1,&first_n1,&second_n1,&weight_n1,scale1);
        inverse_n1=1.0f-weight_n1;
        a_n1=(float *)HOST(first_n1->values_04); b_n1=(float *)HOST(second_n1->values_04);
    }
    dest=shape_morph_output; *output=GUEST(dest); stream=input;
    for (;;) {
        header=stream->word; kind=header&255;
        if (kind==255) {dest->word=header; break;}
        length=header>>16; count=stream[1].word>>16; source=stream;
        switch (kind) {
        case 0x22: position=1; normal=0; color=0; extra=0; break;
        case 0x23: position=1; normal=0; color=1; extra=0; break;
        case 0x24: position=1; normal=0; color=0; extra=1; break;
        case 0x29: position=1; normal=1; color=0; extra=0; break;
        case 0x2A: position=1; normal=1; color=1; extra=0; break;
        case 0x2B: position=1; normal=1; color=0; extra=1; break;
        case 0x2C: position=1; normal=1; color=0; extra=1; break;
        default: position=0; normal=0; color=0; extra=0; break;
        }
        dest[0].word = header;
        dest[1].word = stream[1].word;
        source += 2;
        dest += 2;
        for (index=0;index<count;++index) {
            if (position) {
                float x0,y0,z0,x1,y1,z1;
                if (position0) {
                    x0=a_p0[0]*inverse_p0+b_p0[0]*weight_p0;
                    y0=a_p0[1]*inverse_p0+b_p0[1]*weight_p0;
                    z0=a_p0[2]*inverse_p0+b_p0[2]*weight_p0;
                    a_p0+=3; b_p0+=3;
                } else {
                    x0=source[0].value;
                    y0=source[1].value;
                    z0=source[2].value;
                }
                if (position1) {
                    x1=a_p1[0]*inverse_p1+b_p1[0]*weight_p1;
                    y1=a_p1[1]*inverse_p1+b_p1[1]*weight_p1;
                    z1=a_p1[2]*inverse_p1+b_p1[2]*weight_p1;
                    a_p1+=3; b_p1+=3;
                } else {
                    x1=source[0].value;
                    y1=source[1].value;
                    z1=source[2].value;
                }
                dest[0].value=x0*inverse_blend+x1*blend;
                dest[1].value=y0*inverse_blend+y1*blend;
                dest[2].value=z0*inverse_blend+z1*blend;
                source+=3; dest+=3;
            }
            if (normal) {
                float x0,y0,z0,x1,y1,z1;
                if (normal0) {
                    x0=a_n0[0]*inverse_n0+b_n0[0]*weight_n0;
                    y0=a_n0[1]*inverse_n0+b_n0[1]*weight_n0;
                    z0=a_n0[2]*inverse_n0+b_n0[2]*weight_n0;
                    a_n0+=3; b_n0+=3;
                } else {
                    x0=source[0].value;
                    y0=source[1].value;
                    z0=source[2].value;
                }
                if (normal1) {
                    x1=a_n1[0]*inverse_n1+b_n1[0]*weight_n1;
                    y1=a_n1[1]*inverse_n1+b_n1[1]*weight_n1;
                    z1=a_n1[2]*inverse_n1+b_n1[2]*weight_n1;
                    a_n1+=3; b_n1+=3;
                } else {
                    x1=source[0].value;
                    y1=source[1].value;
                    z1=source[2].value;
                }
                dest[0].value=x0*inverse_blend+x1*blend;
                dest[1].value=y0*inverse_blend+y1*blend;
                dest[2].value=z0*inverse_blend+z1*blend;
                source+=3; dest+=3;
            }
            if (color) {dest->word=source->word; ++source; ++dest;}
            if (extra) {dest->word=source->word; ++source; ++dest;}
        }
        stream+=length+1;
    }
}
#pragma STDC FP_CONTRACT DEFAULT /* retail: #pragma fp_contract reset (decision 0013) */

/* --- 0x802AA110: morph a model's vertex list by two blended shape motions --- */

/*
 * Override for src/matching/fn_802AA110.c (morph a model's vertex list by two blended
 * shape motions): the shape motion records keep their retail layout (njmotion.h), so
 * their key and count cursors are guest addresses, as are the key array addresses
 * they lead to; the vertex list word is a guest address (model file data), passed to
 * shape_morph_between_blended as the host pointer, and the result is a guest address.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008.
 *
 * A model without a vertex list gives 0. From record 1, then record 0, takes the
 * vertex track (type flag 0x10) and the normal track (0x20), each advancing that
 * record's channel index, and each record's frame. With any track, shape_morph_between_blended
 * writes the list morphed by both motions and mixed by shape_motion_link_blend into the work
 * buffer and the result is its address; otherwise the result is the model's own
 * list.
 */

void shape_morph_model_blended(NjChunkModel *model, GuestPtr *output)
{
    void *third;
    void *fourth;
    u32 thirdValue;
    u32 fourthValue;
    void *first;
    void *second;
    u32 firstValue;
    u32 secondValue;
    u32 index;
    SkiesNjShapeDispatch *state;
    f32 scale0;
    f32 scale1;

    if (model->vlist == 0) {
        *output = 0;
        return;
    }

    shape_select_record(1);
    state = shape_dispatch;
    if (state->flags_20 & 0x10) {
        index = state->index_1C;
        first = HOST(((GuestPtr *)HOST(state->keys_0C))[index]);
        if (first != 0) {
            firstValue = ((u32 *)HOST(state->counts_10))[index];
        }
        state->index_1C++;
    } else {
        first = 0;
    }

    state = shape_dispatch;
    if (state->flags_20 & 0x20) {
        index = state->index_1C;
        second = HOST(((GuestPtr *)HOST(state->keys_0C))[index]);
        if (second != 0) {
            secondValue = ((u32 *)HOST(state->counts_10))[index];
        }
        state->index_1C++;
    } else {
        second = 0;
    }

    state = shape_dispatch;
    scale0 = state->frame_14;
    shape_select_record(0);
    state = shape_dispatch;
    if (state->flags_20 & 0x10) {
        index = state->index_1C;
        third = HOST(((GuestPtr *)HOST(state->keys_0C))[index]);
        if (third != 0) {
            thirdValue = ((u32 *)HOST(state->counts_10))[index];
        }
        state->index_1C++;
    } else {
        third = 0;
    }

    state = shape_dispatch;
    if (state->flags_20 & 0x20) {
        index = state->index_1C;
        fourth = HOST(((GuestPtr *)HOST(state->keys_0C))[index]);
        if (fourth != 0) {
            fourthValue = ((u32 *)HOST(state->counts_10))[index];
        }
        state->index_1C++;
    } else {
        fourth = 0;
    }

    state = shape_dispatch;
    scale1 = state->frame_14;
    if (third != 0 || fourth != 0 || first != 0 || second != 0) {
        shape_morph_between_blended(third, thirdValue, fourth, fourthValue, first, firstValue,
                    second, secondValue, HOST(model->vlist), output, scale1,
                    scale0, shape_motion_link_blend);
    } else {
        *output = model->vlist;
    }
}
