/*
 * What the launcher's preview stands on (docs/launcher.md, "Previews"): ImGui without a window, a
 * scripted mouse and keyboard, a small software rasterizer, and a number for each frame's drawing.
 * src/launcher/examples/preview.rs draws with it, and declares these functions too: change one,
 * change the other.
 */
#pragma once

#include <cstdint>

extern "C" {

/* Makes ImGui's context, for a window of `width` x `height` drawn at `scale` pixels a point. Add the
 * fonts after it and before preview_textures. */
void preview_open(int width, int height, float scale);
/* Builds the font atlas and reads the logo's RGBA pixels; the logo is texture 2. */
void preview_textures(const char *logo, int logo_width, int logo_height);
/* Reads a script of what the player does: lines "<frame> move X Y", "<frame> wheel N", "<frame>
 * mouse 0|1" and "<frame> key NAME 0|1" (NAME: a row of kKeys, preview_frame.cpp). */
void preview_script(const char *path);
/* Opens a frame, having done what the script says for it. The mouse is at `x`, `y` when x is not
 * negative, turning the wheel by `wheel`. */
void preview_begin(int frame, float x, float y, float wheel);
/* Closes it. A number that two frames share only when they draw the same: every corner, colour,
 * texture place and clip, in order. */
uint64_t preview_end(void);
/* Writes the last frame, as width*scale x height*scale RGBA pixels. */
void preview_write(const char *path);
}
