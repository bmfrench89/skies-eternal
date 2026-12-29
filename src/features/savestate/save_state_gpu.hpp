/*
 * Save states: what is only on the GPU, for the sources that keep something there (save_state_gx.cpp).
 */
#pragma once

#include <webgpu/webgpu_cpp.h>

#include <cstddef>

/* Copies the first `size` bytes (a multiple of 4) of a buffer made with CopySrc to `out`; all 0 when it can't. Game thread,
 * while a state is taken. */
void skies_state_read_buffer(const wgpu::Buffer &buffer, void *out, size_t size);
