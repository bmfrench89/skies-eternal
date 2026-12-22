/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * Copying textures out of the player's Dreamcast discs, for the game to make replacements
 * from (textures.c).
 */
#pragma once

#include "disc.h"

/* Reads the names wanted from `list` (a text file: a name, a space, and a number of texels
 * a line; or "file bchara/ma0050.std" for a file whole), finds the textures with those names and more texels than that in the discs'
 * model files, and writes them to `out` as the discs hold them. Prints the progress lines
 * dcaudio.c describes. Returns 1 when done, or 0 with the reason in `err`. */
int dc_textures_copy(Disc *const *discs, int disc_count, const char *list, const char *out, char *err, size_t err_size);
