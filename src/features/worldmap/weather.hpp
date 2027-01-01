/*
 * weather.hpp: what the weather (weather.cpp, --weather) and the real clouds
 * (src/features/graphics/real_clouds.cpp) tell each other.
 */

#ifndef SKIES_WEATHER_HPP
#define SKIES_WEATHER_HPP

#include <webgpu/webgpu_cpp.h>

/* Where the clouds are drawn from this tick. */
struct WeatherPlace {
    float camera[3]; /* in the world */
    float up[3];     /* the world's up, a unit axis */
    float ahead[3];  /* the way the camera looks, in the world */
    float base;      /* the altitude the clouds' slabs are measured from ... */
    float unit;      /* ... and world units per unit of theirs */
    float deck_top;  /* the cloud sea's top, an altitude: lightning reaches down to it */
    bool world_map;
    bool battle;     /* a battle, which keeps the weather it began in */
    bool indoors;    /* under a roof, whether its scene draws its sky or none: no rain, no gloom; the sky outside stays stormy */
    bool roofed;     /* indoors by what is known of the scene, with the sky in its windows */
    float shelter;   /* how far under that roof, 0 to 1: between the two on the way through a door */
};

/* The weather's part of the clouds' uniforms: the shader's Params from `weather` on. */
constexpr int WeatherFloats = 104;

/* Game thread, once a tick: the storms round the camera and the lightning in them, for the
 * clouds' uniforms. All 0 with --weather off. */
void skies_weather_sky(const WeatherPlace &place, float out[WeatherFloats]);

/* How much the sun breaks through a storm's cloud, 0 (not at all) to 1; 0 with --weather off. */
float skies_weather_sunbreak();

/* Whether the Dark Rift's walls are drawn as a wall of black cloud (the `rift` tunable). Any thread. */
bool skies_weather_rift();
/* Game thread: how much of a storm and of Valua's darkness the clouds' pass gives the scenery it finds (in_weather,
 * real_clouds.cpp), 0 to 1 each, for what is drawn after it. Both 0 with --weather off. */
void skies_weather_scenery(float &storm, float &dark);
void skies_weather_calm(); /* no weather where the camera is now */

/* The clouds' side of it (real_clouds.cpp). */

/* The shader text both share: the clouds' Params and the functions on them. It wants `p` (Params)
 * and `st` (State) bound. */
const char *skies_real_clouds_shader_common();
constexpr uint32_t CloudUniformSize = 768;
constexpr uint32_t CloudStateSize = 64;
/* Game thread: the uniforms of the picture the clouds were last drawn in, or null when the picture
 * being made has none. */
const float *skies_real_clouds_picture();
/* Render worker, after the picture's clouds. */
wgpu::Buffer skies_real_clouds_state();
wgpu::TextureView skies_real_clouds_front(); /* how much light passes the clouds before each strike (r, g) */

#endif /* SKIES_WEATHER_HPP */
