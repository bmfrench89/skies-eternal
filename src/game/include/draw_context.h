/*
 * The render context the 2D layer draws under, and its stack (draw_context_stack, depth
 * draw_context_depth; engine/graphics). A drawer reads the current context, changes what
 * it needs, pushes it, draws, and pops.
 */

#ifndef SKIES_DRAW_CONTEXT_H
#define SKIES_DRAW_CONTEXT_H

typedef struct DrawContext {
    unsigned int flags;
    signed int identifier;
    unsigned int value;             /* render-state flags */
    float alpha;
    float red, green, blue;
    unsigned int blend_source;
    unsigned int blend_destination;
    unsigned int fog;
} DrawContext;

_Static_assert(sizeof(DrawContext) == 0x28, "a render context is ten words");

/* Pop the stack, into `destination` when it is not null; 0 when the stack is empty. */
int draw_context_pop(DrawContext *destination);
/* Push a context; 0 when the stack is full. */
int draw_context_push(const DrawContext *source);
/* Copy the current context out. */
void draw_context_init_default(void *record);

#endif
