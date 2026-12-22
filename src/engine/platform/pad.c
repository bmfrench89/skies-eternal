#include "pad_record.h"
/*
 * pad: the four controller rows the game reads its input from.
 *
 * A row (0x24 bytes, pad_inputs) is a controller's buttons now and last frame,
 * the buttons to report this frame with auto-repeat while one is held, and its
 * sticks. pad_rows_update updates the rows each frame from the pad state pad_record_table
 * and pad_rows_reset resets them.
 */

typedef unsigned int skies_size_t;
typedef unsigned int u32;
typedef signed char s8;
typedef signed short s16;

typedef struct PadRow {
    u32 current;
    u32 previous;
    u32 fallback;
    u32 output;
    u32 hold_count;
    u32 repeat_limit;
    u32 repeat_row;
    s16 unk1C;
    s16 unk1E;
    u32 unk20;
} PadRow;

typedef struct PadLoop {
    PadRecord** input;
    PadRow* state;
} PadLoop;

extern PadRow pad_inputs[];


extern void *memset(void *dest, int value, skies_size_t count);

void pad_rows_empty_stub(void);
void pad_rows_reset(void);
void pad_rows_update(void);

/* --- 0x801C78B4: empty stub --- */

/* Empty stub. */
void pad_rows_empty_stub(void) {
}

/* --- 0x801C78B8: reset the four controller rows --- */

/*
 * Resets the four 0x24-byte input rows at pad_inputs and sets word +0x14
 * of each row to 6.
 */
void pad_rows_reset(void) {
    memset(pad_inputs, 0, 0x90);
    pad_inputs[0].repeat_limit = 6;
    pad_inputs[1].repeat_limit = 6;
    pad_inputs[2].repeat_limit = 6;
    pad_inputs[3].repeat_limit = 6;
}

/* --- 0x801C7904: update the four controller rows from the pad state --- */

void pad_rows_update(void) {
    PadLoop bases;
    s8 i;

    bases.input = pad_record_table;
    bases.state = pad_inputs;
    i = 0;

    while (i < 4) {
        PadRecord* row = *bases.input;

        bases.state->fallback = row->pressed;
        bases.state->previous = bases.state->current;
        bases.state->current = row->held;
        bases.state->unk1C = row->stick_x;
        bases.state->unk1E = row->stick_y;

        if (bases.state->previous == bases.state->current &&
            bases.state->current != 0) {
            bases.state->hold_count++;
        } else {
            bases.state->hold_count = 0;
            bases.state->repeat_row = 0;
        }

        if (bases.state->repeat_row >= bases.state->repeat_limit) {
            bases.state->hold_count++;
            if (bases.state->hold_count > (bases.state->repeat_limit >> 1)) {
                bases.state->output = bases.state->current;
                bases.state->hold_count = 0;
                if (bases.state->repeat_limit != 0) {
                    bases.state->hold_count = 0;
                }
            } else {
                bases.state->output = 0;
            }
        } else if (bases.state->hold_count >= bases.state->repeat_limit) {
            bases.state->output = bases.state->current;
            bases.state->hold_count = 0;
            bases.state->repeat_row++;
        } else {
            bases.state->output = bases.state->fallback;
        }

        bases.input++;
        bases.state++;
        i++;
    }
}
