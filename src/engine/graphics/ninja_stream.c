/*
 * ninja_stream: walking a Ninja model's vertex and chunk streams.
 *
 * Both lists are runs of 16-bit words, each record a kind and a length.
 * ninja_vertex_stride_words gives a vertex record kind's stride and ninja_chunk_length_words a chunk kind's
 * length; ninja_find_first_vertex_chunk finds the first vertex chunk, ninja_count_vertices counts a list's
 * vertices, ninja_gather_distinct_positions gathers its distinct positions and ninja_copy_positions copies
 * them; ninja_find_chunk_after_first, ninja_find_chunk_in_range and ninja_find_first_chunk find a chunk by kind.
 */

typedef signed int s32;
typedef unsigned short u16;
typedef unsigned char u8;
typedef signed short s16;

typedef union Scalar {
    float value;
    s32 bits;
} Scalar;

typedef struct VertexSetCopyPositionsRecord {
    u8 *source;
    float *destination;
    s32 count;
} VertexSetCopyPositionsRecord;

s32 ninja_vertex_stride_words(s32 type);
void *ninja_find_first_vertex_chunk(void *chunk_model);
int ninja_count_vertices(u16 *node);
s32 ninja_gather_distinct_positions(Scalar *output, u8 *data, s32 limit);
s32 ninja_copy_positions(float *output, u8 *data, s32 limit);
int ninja_chunk_length_words(int code);
s16 *ninja_find_chunk_after_first(s16 *cursor, int target_wide);
s16 *ninja_find_chunk_in_range(s16 *cursor, int minimum_wide, int maximum_wide);
void* ninja_find_first_chunk(void* input, int target_wide);

/* --- 0x801CB0A4: a vertex record kind's stride in words --- */

/*
 * Maps a packed-stream record kind to its element stride in words.
 * Kinds 0x00 and 0xFF return 0x80000000 (header-only record; 0xFF ends
 * the stream); unknown kinds return 0.
 */
s32 ninja_vertex_stride_words(s32 type) {
    if (type == 0x29) {
        goto ret6;
    }

    if (type >= 0x29) {
        goto high;
    }

    if (type == 0x22) {
        goto ret3;
    }

    if (type >= 0x22) {
        goto ret4_low;
    }

    if (type == 0) {
        goto ret_min;
    }

    goto ret0;

high:
    if (type >= 0x33) {
        goto high2;
    }

    if (type == 0x30) {
        goto ret4_high;
    }

    if (type >= 0x30) {
        goto ret5;
    }

    goto ret7;

high2:
    if (type == 0xff) {
        goto ret_min;
    }

    goto ret0;

ret3:
    return 3;
ret4_low:
    return 4;
ret6:
    return 6;
ret7:
    return 7;
ret4_high:
    return 4;
ret5:
    return 5;
/* Negative: callers advance by (step & 0xFFFF) = 0 words. */
ret_min:
    return (s32)0x80000000;
ret0:
    return 0;
}

/* --- 0x801CB12C: find the first vertex chunk of a Ninja vertex list --- */

/*
 * Departure from the decomp: a Ninja chunk vertex list is in host order as 32-bit words
 * (model_data.h; the vertex transforms read it so), so each chunk header's fields
 * come from its words: the size in words from the first word's high half, the type
 * from its low byte, the vertex count from the second word's high half, where
 * retail reads them as big-endian halfwords.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008; plan section 5.3.
 *
 * Skips header-only chunks (types without an element stride, ninja_vertex_stride_words) and
 * returns the first chunk with one; 0 at the end chunk or for no list.
 */

/*
 * Returns the first record of a packed stream whose kind has a
 * non-negative stride (skipping kind-0 headers), or null at the 0xFF
 * terminator or for a null stream.
 */
void *ninja_find_first_vertex_chunk(void *chunk_model) {
    s32 kind;
    void *node;
    void *next;
    s32 step;

    if (chunk_model != 0) {
        goto nonnull;
    }

    return 0;

nonnull:
    node = chunk_model;
    while (1) {
        kind = *(unsigned int *)node & 0xFF;
        next = (char *)node + 4;
        step = ninja_vertex_stride_words(kind);

        if (step >= 0) {
            return node;
        }

        node = (char *)next + ((step & 0xFFFF) << 2);
        if (kind == 0xFF) {
            return 0;
        }
    }
}

/* --- 0x801CB1AC: count a Ninja vertex list's vertices --- */

/*
 * Departure from the decomp: a Ninja chunk vertex list is in host order as 32-bit words (model_data.h;
 * the vertex transforms read it so), so each chunk header's fields come from its
 * words: the size in words from the first word's high half, the type from its low
 * byte, the vertex count from the second word's high half, where retail reads them
 * as big-endian halfwords.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008; plan section 5.3.
 *
 * Walks the vertex chunks to the end chunk (0xFF), adding each chunk's vertex count
 * when its type has an element stride (ninja_vertex_stride_words); header-only types advance by
 * no words. Returns the total; 0 for no list.
 */

/*
 * ninja_count_vertices: counts the vertices in a model's Ninja vertex list.
 *
 * Game: sizes an actor's vertex set (vertex_set_count for vertex_set_build), the copy of a model's
 *   vertices that the wave and projection effects move, built for example when the ship
 *   arrives at Shrine Island.
 * In: node, the vertex list's first chunk (host-order 32-bit words; the size in words in the
 *   first word's high half, the type in its low byte, the count in the second word's high
 *   half), or null.
 * Out: the total vertex count of the chunks whose type has an element stride (ninja_vertex_stride_words),
 *   up to and including the end chunk (type 0xFF); 0 for null.
 * Side effects: none.
 * Confirmed: Endymion's session crashed beside Shrine Island, reproduced from his save: the
 *   fault was here, on 0x918a439c918a4818, the model's first two words taken as one 8-byte
 *   pointer by the caller's view; after the vertex-set family's overrides the arrival matches
 *   Dolphin from the same save (PR #75; the development notes "A unit family that never ran
 *   on the host can hide behind one fault").
 */
int ninja_count_vertices(u16 *node)
{
    int zero;
    int kind;
    int step;
    int size;
    u16 count;
    u16 *payload;
    int total;

    if (node == 0) {
        return 0;
    }
    total = zero = 0;
    do {
        kind = *(unsigned int *)node & 0xFF;
        size = *(unsigned int *)node >> 16;
        payload = node + 2;
        step = ninja_vertex_stride_words(kind);
        if (step >= 0) {
            count = *(unsigned int *)payload >> 16;
        }
        if (!(zero <= step)) {
            size = step & 0xFFFF;
        }
        if (step > 0) {
            total += count;
        }
        node = (u16 *)((char *)payload + (size << 2));
    } while (kind != 0xFF);
    return total;
}

/* --- 0x801CB244: gather the distinct positions of a Ninja vertex list --- */

/*
 * Departure from the decomp: a Ninja chunk vertex list is in host order as 32-bit words
 * (model_data.h; the vertex transforms read it so), so each chunk header's fields
 * come from its words: the size in words from the first word's high half, the type
 * from its low byte, the vertex count from the second word's high half, where
 * retail reads them as big-endian halfwords.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008; plan section 5.3.
 *
 * Copies the positions of the list's vertices into `output`, skipping any equal
 * (bit for bit) to one already copied, until `limit` positions or the end chunk.
 * Returns the number copied; 0 for no list or no limit.
 */

s32 ninja_gather_distinct_positions(Scalar *output, u8 *data, s32 limit) {
    Scalar *previous;
    s32 type;
    s32 stride;
    s32 advance;
    u8 *payload;
    if (data == 0 || limit == 0) return 0;
    {
        s32 element_count;
        u8 *source;
        Scalar *destination;
        s32 total;
        destination = output;
        source = data;
        total = 0;
        do {
            type = *(unsigned int *)source & 0xFF;
            payload = source + 4;
            advance = *(unsigned int *)source >> 16;
            source = payload;
            stride = ninja_vertex_stride_words(type);
            if (stride >= 0) {
                element_count = *(unsigned int *)payload >> 16;
                payload += 4;
            } else {
                advance = stride & 0xFFFF;
            }
            if (stride > 0) {
                Scalar *input;
                input = (Scalar *)payload;
                do {
                    s32 i;
                    previous = output;
                    for (i = 0; i < total; previous += 3, i++) {
                        if (previous[0].bits == input[0].bits &&
                            previous[1].bits == input[1].bits &&
                            previous[2].bits == input[2].bits) {
                            break;
                        }
                    }
                    if (i == total) {
                        destination[0].value = input[0].value;
                        destination[1].value = input[1].value;
                        destination[2].value = input[2].value;
                        destination += 3;
                        total++;
                    }
                    input += stride;
                } while (--element_count > 0 && total < limit);
            }
            source += advance * 4;
        } while (type != 0xFF && total < limit);
        return total;
    }
}

/* --- 0x801CB380: copy the positions of a Ninja vertex list --- */

/*
 * Departure from the decomp: a Ninja chunk vertex list is in host order as 32-bit words (model_data.h;
 * the vertex transforms read it so), so each chunk header's fields come from its
 * words: the size in words from the first word's high half, the type from its low
 * byte, the vertex count from the second word's high half, where retail reads them
 * as big-endian halfwords.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008; plan section 5.3.
 *
 * Copies the positions of the list's vertices into `output` until `limit` positions
 * or the end chunk. Returns the number copied; 0 for no list or no limit.
 */

s32 ninja_copy_positions(float *output, u8 *data, s32 limit) {
    s32 type;
    s32 advance;
    s32 element_count;
    s32 stride;
    u8 *source;
    float *destination;
    u8 *payload;
    s32 total;
    if (data == 0 || limit == 0) return 0;
    destination = output;
    source = data;
    total = 0;
    do {
        type = (u8)*(unsigned int *)source;
        payload = source + 4;
        advance = *(unsigned int *)source >> 16;
        source = payload;
        stride = ninja_vertex_stride_words(type);
        if (stride >= 0) {
            element_count = *(unsigned int *)payload >> 16;
            payload += 4;
        } else {
            advance = stride & 0xFFFF;
        }
        if (stride > 0) {
            float *input = (float *)payload;
            do {
                destination[0] = input[0];
                destination[1] = input[1];
                destination[2] = input[2];
                input += stride;
                destination += 3;
            } while (--element_count > 0 && ++total < limit);
        }
        source += advance * 4;
    } while (type != 0xFF && total < limit);
    return total;
}

/* --- 0x801CB460: a chunk kind's length in words --- */

int ninja_chunk_length_words(int code) {
    switch (code) {
    case 0x40:
    case 0x49:
        return 1;
    case 0x41:
    case 0x42:
        return 3;
    case 0x43:
        return 4;
    case 0x44:
    case 0x45:
        return 6;
    case 0x46:
        return 3;
    case 0x47:
    case 0x48:
    case 0x4A:
    case 0x4B:
        return 5;
    case 0:
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
    case 0xFF:
        return 0x80000000;
    case 8:
        return 0x80000001;
    default:
        return 0;
    }
}

/* --- 0x801CB51C: find a chunk of a kind after the first --- */

s16 *ninja_find_chunk_after_first(s16 *cursor, int target_wide) { s16 target = (s16)target_wide; /* skies: narrowed on entry, as on PowerPC */
    int initial_code;
    int count;

    if (cursor == 0) {
        return 0;
    }

    initial_code = *cursor & 0xFF;
    cursor++;
    count = ninja_chunk_length_words(initial_code);
    if (count >= 0) {
        count = *cursor;
        cursor++;
    } else {
        count = (u16)count;
    }
    cursor += count;
    if (initial_code != 0xFF) {
        for (;;) {
            int code = *cursor & 0xFF;

            if (target == code) {
                return cursor;
            }

            cursor++;
            count = ninja_chunk_length_words(code);
            if (count >= 0) {
                count = *cursor;
                cursor++;
            } else {
                count = (u16)count;
            }
            cursor += count;

            if (code == 0xFF) {
                break;
            }
        }
    }

    return 0;
}

/* --- 0x801CB5F4: find the first chunk whose kind is in a range --- */

/*
 * Departure from the decomp: a texture entry (kind 8) whose next unit has 0x18 set carries 8 units
 * more, which the drawing code skips (src/formats/model_data.c). Retail does not skip them here: it
 * takes them for an entry of kind 0x18 with 0x600 units and goes on through whatever follows the
 * model, until something there looks like an end. On the host that could be never
 * (the development notes, "Retail bugs").
 *
 * Game: finds a model's material entry: an actor's parts by the colour that marks them
 *   (ninja_tree_find_material_key), the kind of a collision shape (collision_build.c).
 * In: cursor, a polygon list in host order, or NULL; the lowest and highest kind wanted.
 * Out: the first entry with such a kind, or NULL.
 * Side effects: none.
 * Confirmed: a Mac run of s35-sail froze here (frame 768); in its memory the four lists walked end
 *   in their own models with the units skipped.
 */
s16 *ninja_find_chunk_in_range(s16 *cursor, int minimum_wide, int maximum_wide) { s16 minimum = (s16)minimum_wide; s16 maximum = (s16)maximum_wide; /* skies: narrowed on entry, as on PowerPC */
    if (cursor == 0) {
        return 0;
    }

    for (;;) {
        int code = *cursor & 0xFF;
        int count;

        if (minimum <= code && maximum >= code) {
            return cursor;
        }

        cursor++;
        count = ninja_chunk_length_words(code);
        if (count >= 0) {
            count = *cursor;
            cursor++;
        } else {
            count = (u16)count;
        }
        cursor += count;
        if (code == 8 && (*cursor & 0x18) != 0) {
            cursor += 8;
        }

        if (code == 0xFF) {
            return 0;
        }
    }
}

/* --- 0x801CB6A0: find the first chunk of a kind --- */

void* ninja_find_first_chunk(void* input, int target_wide) { s16 target = (s16)target_wide; /* skies: narrowed on entry, as on PowerPC */
    s32 kind;
    s16* node;

    node = input;
    if (node == 0) {
        return 0;
    }

    while (1) {
        s32 count;
        s32 step;

        kind = node[0] & 0xFF;
        if (target == kind) {
            return node;
        }

        node++;
        step = ninja_chunk_length_words(kind);
        if (step >= 0) {
            count = node[0];
            node++;
        } else {
            count = (u16)step;
        }

        node += count;
        if (kind == 0xFF) {
            return 0;
        }
    }
}
