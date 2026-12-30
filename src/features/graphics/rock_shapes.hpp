/*
 * rock_shapes: the stones of --rocks as meshes for the GPU, and the grain their shader lays on them
 * (docs/rocks.md). Made by the port from noise alone, so nothing here comes from the game's disc.
 *
 * A shape is a ball cut by random planes with softened edges, swollen and creased by noise. Its
 * reach is found along each corner of a divided icosahedron, so the levels of detail of a shape share their corners. A
 * corner also has the place it comes from: the middle of the edge it splits. With a level's own corners there it is the
 * coarser level to a hair, and they slide out from there as the stone nears, so that no change of level shows.
 *
 * The last shapes are ice, for the icebergs: hard flats that meet at worn edges, stretched to fill a box from -1 to 1, up along
 * y, and drawn upright. In order, by what the game's come to: a spike, a peak with a shoulder, one that is wide on top and comes to a
 * point below, a broad one with two tops, and a lump (platform.h, SKIES_ICE_).
 */
#pragma once

#include <cstdint>
#include <vector>

struct RockVertex {
    float at[3];       /* the shape's own space; within RockReach of the middle */
    int8_t normal[3];  /* snorm */
    int8_t open;       /* snorm, 0 to 1: how much of the sky the place sees (the creases are darker); of ice, how near an edge it is */
    int16_t from[3];   /* snorm, in RockReach: the middle of the edge it splits, */
    int16_t level;     /* snorm, in RockLevels: the coarsest level that has it */
    int8_t from_normal[3], from_open; /* and what the coarser level has there */
};
static_assert(sizeof(RockVertex) == 28);

constexpr int RockShapes = 8, IceShapes = 5; /* the ice comes after the stones */
constexpr int RockLevels = 6;               /* finest first: 20,480, 5,120, 1,280, 320, 80 and 20 triangles */
constexpr float RockReach = 1.25f;
constexpr int RockGrainSize = 64;

struct RockMeshes {
    struct Part {
        uint32_t first_index, index_count;
        int32_t first_vertex;
    };
    std::vector<RockVertex> vertices; /* a shape's levels share its vertices: a coarser level uses the first of them */
    std::vector<uint16_t> indices;    /* the shapes share the levels' triangles */
    Part part[RockShapes + IceShapes][RockLevels];
};

/* Some 0.5 s of work on one core of a cloud machine: call it off the game thread. */
void make_rock_meshes(RockMeshes &to);

/* A cube of RockGrainSize texels that repeats: rgb the slope of a rough height (0.5 is flat), a the height. */
std::vector<uint8_t> make_rock_grain();
