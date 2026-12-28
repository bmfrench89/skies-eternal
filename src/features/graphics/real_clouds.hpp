/*
 * real_clouds.hpp: what the real clouds (real_clouds.cpp) let the god rays (god_rays.cpp) and the beams of lamps
 * (light_beams.cpp) see.
 */

#ifndef SKIES_REAL_CLOUDS_HPP
#define SKIES_REAL_CLOUDS_HPP

#include <webgpu/webgpu_cpp.h>

/* Game thread: how much of their cover the clouds of the picture being made have (0 to 1, the
 * `opacity` tunable), or 0 when it has none (--real-clouds off, or no sky in the frame). */
float skies_real_clouds_cover();

/* Game thread: whether the clouds draw the sun itself (the `disc` tunable), in place of the god rays' own. */
bool skies_real_clouds_draw_sun();

/* Render worker, after the picture's clouds and before the next picture's: a smaller picture of
 * the clouds behind each pixel (over open sky all of them; over fogged scenery those past it),
 * whose alpha is how much light they let through. Null before the first. */
wgpu::TextureView skies_real_clouds_behind();

/* The same for the clouds before the scenery, whose alpha is how much light they let through, and how far off
 * the scenery each of its pixels stopped at is (view units; 1e30 the sky). */
wgpu::TextureView skies_real_clouds_marched();
wgpu::TextureView skies_real_clouds_marched_to();

/* WGSL functions: how far the hot air over the desert moves what is seen at a pixel (hot_air_in, shimmer, shimmers_to). */
const char *skies_real_clouds_shimmer();

#endif /* SKIES_REAL_CLOUDS_HPP */
