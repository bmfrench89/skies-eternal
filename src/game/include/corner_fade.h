/*
 * skies: a port addition: how much of a model's corner colours a fade leaves (chunk_cpu.c, for a
 * draw context with SKIES_DRAW_FADE_CORNERS, render_state.h). In a header of its own so that
 * tests/host/corner_fade_tests.c can ask it without the renderer.
 */

#ifndef CORNER_FADE_H
#define CORNER_FADE_H

/*
 * Fades the colours of `count` corners just transformed, `words` words each with the colour last and
 * its alpha in the low byte. `offset` is what the draw context adds to a material's alpha: 0 leaves
 * them whole, -1 and less nothing of them; what is above 0 changes nothing.
 */
static inline void corner_fade(void *corners, unsigned int count, unsigned int words, float offset)
{
    unsigned int *colour = (unsigned int *)corners + (words - 1);
    float left = 1.0f + offset;
    unsigned int part;

    if (left >= 1.0f) {
        return;
    }
    /* 0 to 255, so every processor makes the same whole number of it. */
    part = left > 0.0f ? (unsigned int)(int)(left * 256.0f) : 0;
    for (; count != 0; count--, colour += words) {
        *colour = (*colour & 0xFFFFFF00u) | (((*colour & 0xFFu) * part) >> 8);
    }
}

#endif
