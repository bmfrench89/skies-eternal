/*
 * cloud_walls.hpp: what the cloud walls (cloud_walls.cpp) tell the real clouds (real_clouds.cpp).
 */

#ifndef SKIES_CLOUD_WALLS_HPP
#define SKIES_CLOUD_WALLS_HPP

#include <cstdint>
#include <memory>
#include <vector>

/* The far land's cells reach 6,000 from the middle of the ship's, and a bank's distance is told for 400 round it. 30 units a texel. */
constexpr float WallMapHalf = 6240.0f; /* half a side, in world units; the shader has it too (wall_at, real_clouds.cpp) */
constexpr int WallMapSize = 416;       /* texels along a side */

/* Where the world map's cloud walls stand, seen from above: for every texel (half floats) how far the
 * middle of the nearest wall is, that wall's foot and top; and how far the nearest of the Dark Rift's is, which the first three leave out (with the rift off they are walls like the others).
 * Never changed once made. */
struct WallMap {
    unsigned version; /* above 0, another for each map */
    float middle[2];  /* world x and z */
    bool pale;        /* whether any wall in it is not the Dark Rift's */
    std::vector<uint16_t> texels; /* WallMapSize * WallMapSize * 4 */
};

/* Game thread, once a tick, after the walls' tasks have run: the map for the walls that were handed
 * over, or null when there are none. A map is made on a thread of its own; until it is there, the one before. */
std::shared_ptr<const WallMap> skies_cloud_walls_map();

/* The Dark Rift's walls over the whole world map, by a line drawn through them: how far a place is from it,
 * in world units (no more than DarkMapReach). */
constexpr float DarkMapReach = 2600.0f;
float skies_dark_wall_distance(float x, float z);

/* The same as a picture that comes round as the world does: half floats, the distance and three zeros a texel. Any thread. */
constexpr int DarkMapWide = 280, DarkMapHigh = 240; /* 60 units a texel */
std::vector<uint16_t> skies_dark_wall_map();

#endif /* SKIES_CLOUD_WALLS_HPP */
