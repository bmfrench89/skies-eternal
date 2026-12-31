/*
 * What the battle bar is drawn with (battle_bar_draw.cpp): boxes, pictures and words in the game's own
 * font, submitted among the game's 2D drawing by the battle's wheel task, in the 640x480 screen's units.
 * Colours are 0xAARRGGBB, as the game's sprites have them.
 */
#pragma once

#include <cstdint>

namespace bar {

/* A picture on the graphics card, and its size in pixels. */
struct Picture;

/* Pixels (RGBA, straight alpha), copied. The picture is kept for good. */
Picture *picture(const unsigned char *rgba, int width, int height);
Picture *picture_png(const unsigned char *png, unsigned size); /* NULL, logged, when it can't be read */
int picture_width(const Picture *p);
int picture_height(const Picture *p);

/* Between open and close, each thing lies over the ones before it, from depth `depth` on (nearer is
 * greater, as in the game's own screens). 0 when nothing can be drawn yet. */
bool open(float depth);
void close();

void box(float x, float y, float w, float h, uint32_t colour);
/* The part of `p` from (u0, v0) to (u1, v1), in pixels, over the rectangle. NULL is plain white. */
void image(const Picture *p, float x, float y, float w, float h, float u0, float v0, float u1, float v1,
           uint32_t colour);
/* The whole of `p` over the rectangle, its corners `cut` pixels wide drawn `corner` units wide and the rest
 * between them stretched. */
void nine(const Picture *p, float x, float y, float w, float h, float cut, float corner, uint32_t colour);
/* A strip of 3 or 4 corners, and one whose corners have their own colours: a rectangle's top left, bottom
 * left, top right, bottom right. */
void corners(const float (*at)[2], int count, uint32_t colour);
void fade(float x, float y, float w, float h, const uint32_t colours[4]);
/* The same as a shadow on the scene: what the game draws there later, farther off, still shows. */
void shade(float x, float y, float w, float h, const uint32_t colours[4]);

/* Words in UTF-8, in the font of the game's windows closed up to each letter's own width. `size` is about a
 * line's height; the capitals are 0.7 of it, their tops 0.18 below y. */
float width(const char *words, float size);
float width(const char *words, const char *end, float size);
void words(float x, float y, float size, uint32_t colour, const char *words, const char *end = nullptr,
           float squeeze = 1.0f); /* that much narrower than they are */

} // namespace bar
