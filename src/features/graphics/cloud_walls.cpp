/*
 * cloud_walls.cpp: where the world map's cloud walls stand, for the real clouds (docs/real-clouds.md).
 *
 * The game's walls (fldStorm1, fld_storm1_wall_task) are see-through sheets with cloud painted on them,
 * 6 to 23 to a wall, bent round the curve that stops the ship. With the real clouds on, each wall's task
 * hands over its model here in place of drawing it, and the clouds' march grows banks of cloud round the
 * middle of each wall (march_walls, real_clouds.cpp), between its front sheets and its back ones, where the
 * curve that stops the ship runs. The middles go to it as a map seen from above: for each point, how far the
 * nearest one is, so that a ray can stride through open air up to the bank.
 *
 * The game has the walls of the ship's map cell and its eight neighbours, so to 2,400 units at least. With the weather's far
 * land (far_land.c) those of the 16 cells round them come from there, by the same call, and the banks stand to where the land
 * does: seen from 2,400 only, a bank's next part grew out of the air at the end of the one before (Mac, 2026-12-27, 9655390a).
 *
 * The map is made anew only when the walls change: when a map cell is loaded or left (every 2,400 units
 * the ship sails), or the story moves one. It is made beside the game, which goes on with the one before. Nothing is written to
 * the game's data, and the ship is stopped where it always was.
 */

#include "cloud_walls.hpp"
#include "../savestate/save_state.h"
#include "../worldmap/weather.hpp"

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <future>
#include <iterator>

#define _Static_assert static_assert /* njobject.h is a C header */
extern "C" {
#include "../../game/include/guest.h"
#include "../../game/include/look_hooks.h"
#include "../../game/include/njobject.h"
#include "../../host/platform.h"
extern void *matrix_stack_top; /* src/engine/render/matrix.c: the matrix in force, 3 rows of 4 */
void render_matrix_push(void);
void render_matrix_pop(void);
void render_matrix_set_identity(void *matrix);
void render_matrix_translate(void *matrix, float x, float y, float z);
void render_matrix_rotate_zyx(void *matrix, int32_t x, int32_t y, int32_t z);
void render_matrix_rotate_yxz(void *matrix, int32_t x, int32_t y, int32_t z);
void render_matrix_scale(void *matrix, float x, float y, float z);
int skies_cloud_walls_on; /* set by skies_real_clouds_frame_begin */
unsigned int skies_wall_mist = 256;
}

#define MODULE "skies::clouds"

namespace {

constexpr float MapHalf = WallMapHalf;
constexpr float Reach = 400.0f;      /* no texel says more than this */
constexpr size_t WallsMost = 128;    /* the map has 75; one may be there at two of its images for a moment */
constexpr unsigned Lingers = 20;     /* frames a wall stays that is no longer handed over: from the game's cells to the far land's, or back */
constexpr int DepthMost = 8;

struct Point {
    float x, y, z;
};
struct Triangle {
    Point corner[3];
};
/* A piece of a wall's middle, seen from above. */
struct Piece {
    float ax, az, bx, bz;
    float foot, top_a, top_b; /* how high it stands at either end */
    unsigned wall;
    bool dark; /* of the Dark Rift */
};
struct Wall {
    float position[3];
    float first[3];            /* its model's first vertex: another wall can come to the same place */
    std::vector<Piece> pieces; /* its middle */
    unsigned frame;            /* handed over last */
};

std::vector<Wall> walls;
bool walls_changed;
int waits; /* pictures that wait for their map: the first ones after a save state is loaded */
float middle[2], mapped_middle[2];
bool mapped_rift; /* the map keeps the Dark Rift's walls apart */
std::shared_ptr<const WallMap> map;
std::future<std::shared_ptr<const WallMap>> making;
unsigned versions;

uint16_t half_float(float v) {
    uint32_t bits;
    memcpy(&bits, &v, sizeof(bits));
    const uint32_t sign = (bits >> 16) & 0x8000u;
    const int exponent = int((bits >> 23) & 0xFF) - 112;
    if (exponent <= 0) {
        return uint16_t(sign);
    }
    return uint16_t(std::min(exponent, 30) << 10 | ((bits >> 13) & 0x3FF) | sign);
}

const NjChunkModel *model_of(const NjObject *node) { return static_cast<const NjChunkModel *>(HOST(node->model)); }

/* A model's vertices where the matrix in force puts them. False for lists of another kind. */
bool read_vertices(const uint32_t *list, std::vector<Point> &to) {
    const float *m = static_cast<const float *>(matrix_stack_top);
    to.clear();
    for (int chunks = 0; (list[0] & 0xFF) != 0xFF; chunks++) {
        const uint32_t words = list[0] >> 16, count = list[1] >> 16, first = list[1] & 0xFFFF;
        const uint32_t each = count > 0 ? (words - 1) / count : 0;
        if ((list[0] & 0xFF) < 0x20 || (list[0] & 0xFF) >= 0x38 || each < 3 || first + count > 4096 || chunks > 64) {
            return false;
        }
        to.resize(std::max(to.size(), size_t(first + count)));
        const float *from = reinterpret_cast<const float *>(list + 2);
        for (uint32_t i = 0; i < count; i++, from += each) {
            to[first + i] = {m[0] * from[0] + m[1] * from[1] + m[2] * from[2] + m[3],
                             m[4] * from[0] + m[5] * from[1] + m[6] * from[2] + m[7],
                             m[8] * from[0] + m[9] * from[1] + m[10] * from[2] + m[11]};
        }
        list += words + 1;
    }
    return !to.empty();
}

/* The triangles of a model's strips (a corner's number, then two halfwords of texture place). */
void read_strips(const int16_t *at, const std::vector<Point> &points, std::vector<Triangle> &to) {
    while ((*at & 0xFF) != 0xFF) {
        const int type = *at & 0xFF;
        if (type < 8) {
            if (type == 4) {
                return;
            }
            at++;
            continue;
        }
        if (type < 0x10) {
            at += 2;
            continue;
        }
        const int16_t *const next = at + 2 + uint16_t(at[1]);
        if (type == 0x41 || type == 0x42) {
            const int step = 3 + ((at[2] >> 14) & 3);
            const int16_t *strip = at + 3;
            for (int left = at[2] & 0x3FFF; left > 0 && strip < next; left--) {
                const int length = std::abs(int(*strip++));
                for (int i = 0; i + 2 < length && strip + (i + 2) * step < next; i++) {
                    Triangle triangle{};
                    bool whole = true;
                    for (int k = 0; k < 3; k++) {
                        const size_t index = uint16_t(strip[(i + k) * step]);
                        whole = whole && index < points.size();
                        if (whole) {
                            triangle.corner[k] = points[index];
                        }
                    }
                    if (whole) {
                        to.push_back(triangle);
                    }
                }
                strip += length * step;
            }
        }
        at = next;
    }
}

/* A tree's triangles, in the world. */
void read_tree(const NjObject *node, int depth, std::vector<Triangle> &to) {
    static std::vector<Point> points;
    for (int count = 0; node != nullptr && depth < DepthMost && count < 256; count++) {
        render_matrix_push();
        if ((node->flags & 1) == 0) {
            render_matrix_translate(nullptr, node->pos[0], node->pos[1], node->pos[2]);
        }
        if ((node->flags & 2) == 0) {
            (node->flags & 0x20 ? render_matrix_rotate_yxz : render_matrix_rotate_zyx)(
                nullptr, node->rot.angles[0], node->rot.angles[1], node->rot.angles[2]);
        }
        if ((node->flags & 4) == 0) {
            render_matrix_scale(nullptr, node->scale[0], node->scale[1], node->scale[2]);
        }
        const NjChunkModel *model = model_of(node);
        if (model != nullptr && (node->flags & 8) == 0 && model->vlist != 0 && model->plist != 0 &&
            read_vertices(static_cast<const uint32_t *>(HOST(model->vlist)), points)) {
            read_strips(static_cast<const int16_t *>(HOST(model->plist)), points, to);
        }
        if ((node->flags & 0x10) == 0) {
            read_tree(static_cast<const NjObject *>(HOST(node->child)), depth + 1, to);
        }
        render_matrix_pop();
        node = static_cast<const NjObject *>(HOST(node->next));
    }
}

/*
 * The Dark Rift runs over the world map as a chain of the game's dark cloud walls (route objects 900 to 931, whose sheets are dark
 * and whose barrier is of type 3), pale walls being 800 to 865. Only those of the nine cells round the ship are loaded, and
 * a wall of darkness ought to stand on the horizon, so its course over the whole map is drawn here by hand, to the nearest 50 units,
 * after a map of them made on the Mac (2026-12-26). x and z; a chain ends at End. Up close the walls' own sheets count.
 */
constexpr float WorldWide = 16800.0f, WorldHigh = 14400.0f;
struct Place2 {
    float x, z;
};
constexpr float End = 1e9f;
constexpr Place2 DarkLine[] = {
    /* from the north edge down past the western lands, along the west side of the ring and on to the southern land */
    {-5050, 7350}, {-5050, 6400}, {-5050, 5950}, {-5000, 5450}, {-5000, 4950}, {-4950, 4500}, {-4850, 4000}, {-4700, 3250},
    {-4600, 2850}, {-4450, 2300}, {-4300, 1650}, {-4100, 1100}, {-3900, 800}, {-3750, 350}, {-3450, 100}, {-3250, -150},
    {-3050, -450}, {-2950, -850}, {-2800, -1200}, {-3100, -1500}, {-3250, -1950}, {-3300, -2400}, {-3200, -2750}, {-3200, -3400},
    {-3000, -3650}, {-2350, -3750}, {-1800, -3750}, {-1350, -3950}, {-950, -3900}, {-300, -3850}, {0, -3950}, {400, -4100},
    {850, -4150}, {1000, -4100}, {End, 0},
    /* the rest of the ring, and on south to the edge */
    {-3300, -2000}, {-4050, -1950}, {-4500, -1950}, {-4900, -2050}, {-5050, -2350}, {-5050, -2950}, {-4950, -3500}, {-4850, -3800},
    {-4400, -3850}, {-3900, -3800}, {-3100, -3700}, {End, 0},
    {-4900, -3750}, {-5100, -4100}, {-5100, -4350}, {-5250, -4850}, {-5350, -5100}, {-5250, -5500}, {-5250, -5950}, {-5250, -6400},
    {-5150, -6600}, {-5100, -6900}, {-5050, -7050}, {End, 0},
    /* the arm that leaves the ring eastward, over the edge and down the other side of the world */
    {-5000, -2150}, {-5250, -2000}, {-5500, -1700}, {-5800, -1300}, {-6000, -1200}, {-6550, -900}, {-7000, -750}, {-7300, -500},
    {-7500, -600}, {-7900, -750}, {-8300, -850}, {-8800, -1100}, {-9350, -1450}, {-9750, -1900}, {-10000, -2300}, {-10100, -2650},
    {-10350, -3100}, {-10650, -3550}, {-10950, -3700}, {-11100, -4100}, {-11350, -4450}, {-11600, -4550}, {-11750, -5000},
    {-12000, -5450}, {-12350, -5550}, {-12750, -5900}, {-13300, -6200}, {-13900, -5950}, {-14350, -5800}, {-14700, -5900},
    {-15100, -5950}, {End, 0},
    /* and from the southern land over the edge to the north-eastern lands */
    {1550, -6000}, {1750, -6350}, {2200, -6800}, {2900, -7300}, {3050, -7550}, {3300, -7900}, {3600, -8250}, {3700, -8650},
    {4100, -8700}, {4500, -9000}, {5000, -9300}, {5200, -9500}, {5450, -9900}, {5750, -10250}, {6400, -10300}, {7000, -10600},
    {7400, -11100}, {7700, -11300},
};

/* From a point to a piece; `along`, how far along it the nearest place is, 0 to 1. */
float distance_to(const Piece &piece, float x, float z, float *along = nullptr) {
    const float dx = piece.bx - piece.ax, dz = piece.bz - piece.az, px = x - piece.ax, pz = z - piece.az;
    const float length = dx * dx + dz * dz;
    const float u = length > 0.0f ? std::clamp((px * dx + pz * dz) / length, 0.0f, 1.0f) : 0.0f;
    if (along != nullptr) {
        *along = u;
    }
    return std::hypot(px - u * dx, pz - u * dz);
}

/* A wall that no other goes on from ends in a slope down to the sea of clouds, not cut off like a block. */
void slope_ends(std::vector<Piece> &pieces) {
    constexpr float Joined = 260.0f, Long = 200.0f, Drop = 340.0f;
    for (size_t first = 0, next; first < pieces.size(); first = next) {
        for (next = first; next < pieces.size() && pieces[next].wall == pieces[first].wall; next++) {
        }
        for (const bool far_end : {false, true}) {
            const Piece &last = pieces[far_end ? next - 1 : first];
            const float x = far_end ? last.bx : last.ax, z = far_end ? last.bz : last.az;
            if (std::any_of(pieces.begin(), pieces.end(), [&](const Piece &piece) {
                    return piece.wall != last.wall && distance_to(piece, x, z) < Joined;
                })) {
                continue;
            }
            const auto drop = [&](float px, float pz) {
                const float u = std::clamp(1.0f - std::hypot(px - x, pz - z) / Long, 0.0f, 1.0f);
                return Drop * u * u;
            };
            for (size_t i = first; i < next; i++) {
                pieces[i].top_a -= drop(pieces[i].ax, pieces[i].az);
                pieces[i].top_b -= drop(pieces[i].bx, pieces[i].bz);
            }
        }
    }
}

/* The middle of a wall: from one tip to the other, half way between the sheets on either side. */
void find_middle(const std::vector<Triangle> &triangles, std::vector<Piece> &to) {
    constexpr int Stations = 24;
    float foot = 1e30f, top = -1e30f, widest = 0.0f;
    Point a{}, b{};
    for (size_t i = 0; i < triangles.size(); i++) {
        for (const Point &corner : triangles[i].corner) {
            foot = std::min(foot, corner.y);
            top = std::max(top, corner.y);
        }
    }
    /* The tips are the two corners farthest apart: the farthest from any, then the farthest from that, twice over. */
    for (int turn = 0; turn < 3 && !triangles.empty(); turn++) {
        const Point from = turn == 0 ? triangles[0].corner[0] : b;
        float most = -1.0f;
        Point far_one = from;
        for (size_t i = 0; i < triangles.size(); i++) {
            for (const Point &corner : triangles[i].corner) {
                const float away = std::hypot(corner.x - from.x, corner.z - from.z);
                if (away > most) {
                    most = away;
                    far_one = corner;
                }
            }
        }
        a = from;
        b = far_one;
        widest = most;
    }
    if (widest <= 1.0f) {
        return;
    }
    const float dx = (b.x - a.x) / widest, dz = (b.z - a.z) / widest;
    float low[Stations + 1], high[Stations + 1];
    std::fill(low, low + Stations + 1, 1e30f);
    std::fill(high, high + Stations + 1, -1e30f);
    for (size_t i = 0; i < triangles.size(); i++) {
        for (int k = 0; k < 3; k++) {
            const Point &p = triangles[i].corner[k], &q = triangles[i].corner[(k + 1) % 3];
            const float pu = ((p.x - a.x) * dx + (p.z - a.z) * dz) / widest * Stations, pv = (p.z - a.z) * dx - (p.x - a.x) * dz;
            const float qu = ((q.x - a.x) * dx + (q.z - a.z) * dz) / widest * Stations, qv = (q.z - a.z) * dx - (q.x - a.x) * dz;
            const int from = std::max(int(std::ceil(std::min(pu, qu) - 1e-3f)), 0);
            const int last = std::min(int(std::floor(std::max(pu, qu) + 1e-3f)), Stations);
            for (int at = from; at <= last; at++) {
                const float u = std::fabs(qu - pu) > 1e-4f ? std::clamp((float(at) - pu) / (qu - pu), 0.0f, 1.0f) : 0.0f;
                const float v = pv + (qv - pv) * u;
                low[at] = std::min(low[at], v);
                high[at] = std::max(high[at], v);
            }
        }
    }
    bool begun = false;
    Piece piece{.ax = 0.0f, .az = 0.0f, .bx = 0.0f, .bz = 0.0f, .foot = foot, .top_a = top, .top_b = top, .wall = 0, .dark = false};
    for (int at = 0; at <= Stations; at++) {
        if (low[at] > high[at]) {
            continue;
        }
        const float u = widest * float(at) / Stations, v = 0.5f * (low[at] + high[at]);
        piece.bx = a.x + dx * u - dz * v;
        piece.bz = a.z + dz * u + dx * v;
        if (begun) {
            to.push_back(piece);
        }
        begun = true;
        piece.ax = piece.bx;
        piece.az = piece.bz;
    }
}

/* The map round `middle`. On a thread of its own. */
std::shared_ptr<const WallMap> make_map(std::vector<Piece> pieces, std::array<float, 2> middle, unsigned version) {
    slope_ends(pieces);
    auto made = std::make_shared<WallMap>();
    made->version = version;
    made->middle[0] = middle[0];
    made->middle[1] = middle[1];
    constexpr float Texel = 2.0f * MapHalf / WallMapSize;
    struct Place {
        float away = Reach, foot = -250.0f, dark = Reach;
        float tops = 0.0f, weight = 0.0f; /* of all the walls round it, most of the nearest */
    };
    std::vector<Place> places(size_t(WallMapSize) * WallMapSize);
    const auto texel_of = [&](float at, int axis) { return int(std::floor((at - middle[axis] + MapHalf) / Texel)); };
    for (const Piece &t : pieces) {
        made->pale |= !t.dark;
        const auto [low_x, high_x] = std::minmax(t.ax, t.bx);
        const auto [low_z, high_z] = std::minmax(t.az, t.bz);
        const int from_x = std::max(texel_of(low_x - Reach, 0), 0), to_x = std::min(texel_of(high_x + Reach, 0), WallMapSize - 1);
        const int from_z = std::max(texel_of(low_z - Reach, 1), 0), to_z = std::min(texel_of(high_z + Reach, 1), WallMapSize - 1);
        for (int row = from_z; row <= to_z; row++) {
            for (int column = from_x; column <= to_x; column++) {
                float along = 0.0f;
                const float away = distance_to(t, middle[0] - MapHalf + (float(column) + 0.5f) * Texel,
                                               middle[1] - MapHalf + (float(row) + 0.5f) * Texel, &along);
                Place &place = places[size_t(row) * WallMapSize + column];
                if (t.dark) {
                    place.dark = std::min(place.dark, away);
                    continue;
                }
                /* The nearest wall's own top broke off upright half way to another whose end slopes down (Mac, 2026-12-26). */
                const float weight = std::exp(-away / 40.0f);
                place.tops += weight * (t.top_a + (t.top_b - t.top_a) * along);
                place.weight += weight;
                if (away < place.away) {
                    place.away = away;
                    place.foot = t.foot;
                }
            }
        }
    }
    made->texels.reserve(places.size() * 4);
    for (const Place &place : places) {
        const float top = place.weight > 0.0f ? place.tops / place.weight : 150.0f;
        for (const float v : {place.away, place.foot, top, place.dark}) {
            made->texels.push_back(half_float(v));
        }
    }
    return made;
}

} // namespace

/*
 * skies_cloud_wall (port; the real clouds' walls).
 * Game: fld_storm1_wall_task, each tick, before it draws one of the world map's cloud walls. And far_land.c, for those of the
 *   cells the game hasn't loaded.
 * In: the root of the wall's model; where it stands; the middle of the map cell the ship is in. A wall's
 *   own rotation is half a turn about y and its scale 1, on all 75 (read from the disc's cells, Mac, 2026-12-26).
 * Out: 1 when the game's sheets are to be left out, for a bank of the real clouds or for nothing (skies_cloud_walls_on 2), else 0.
 * Side effects: remembers the wall for as long as it is handed over; the first time its middle is found from its model.
 * Confirmed: the game's own, see docs/real-clouds.md, "The cloud walls"; the far land's not yet run in the game.
 */
extern "C" int skies_cloud_wall(const void *tree, const float *position, const float *cell) {
    if (tree == nullptr || skies_cloud_walls_on == 0) {
        return 0;
    }
    if (skies_cloud_walls_on == 2) {
        return 1; /* no bank, and no sheets either */
    }
    middle[0] = cell[0];
    middle[1] = cell[2];
    float first[3] = {};
    if (const NjChunkModel *model = model_of(static_cast<const NjObject *>(tree)); model != nullptr && model->vlist != 0) {
        memcpy(first, static_cast<const uint32_t *>(HOST(model->vlist)) + 2, sizeof(first));
    }
    for (Wall &wall : walls) {
        /* The game and the far land reckon the same place in another order. */
        if (std::fabs(wall.position[0] - position[0]) < 1.0f && std::fabs(wall.position[1] - position[1]) < 1.0f &&
            std::fabs(wall.position[2] - position[2]) < 1.0f && memcmp(wall.first, first, sizeof(first)) == 0) {
            wall.frame = skies_vi_frames();
            return 1;
        }
    }
    if (walls.size() < WallsMost) {
        Wall wall{.position = {position[0], position[1], position[2]}, .first = {first[0], first[1], first[2]}, .pieces = {},
                  .frame = skies_vi_frames()};
        static std::vector<Triangle> triangles;
        triangles.clear();
        render_matrix_push();
        render_matrix_set_identity(nullptr);
        render_matrix_translate(nullptr, position[0], position[1], position[2]);
        render_matrix_rotate_yxz(nullptr, 0, -0x8000, 0);
        read_tree(static_cast<const NjObject *>(tree), 0, triangles);
        render_matrix_pop();
        find_middle(triangles, wall.pieces);
        walls.push_back(std::move(wall));
        walls_changed = true;
    }
    return 1;
}

float skies_dark_wall_distance(float x, float z) {
    float nearest = DarkMapReach;
    for (size_t i = 0; i + 1 < std::size(DarkLine); i++) {
        const Place2 &a = DarkLine[i], &b = DarkLine[i + 1];
        if (a.x == End || b.x == End) {
            continue;
        }
        /* The world comes round: the piece's image nearest the place. */
        const float px = x - WorldWide * std::round((x - a.x) / WorldWide), pz = z - WorldHigh * std::round((z - a.z) / WorldHigh);
        const Piece piece{.ax = a.x, .az = a.z, .bx = b.x, .bz = b.z, .foot = 0.0f, .top_a = 0.0f, .top_b = 0.0f, .wall = 0, .dark = true};
        nearest = std::min(nearest, distance_to(piece, px, pz));
    }
    return nearest;
}

std::vector<uint16_t> skies_dark_wall_map() {
    std::vector<uint16_t> texels(size_t(DarkMapWide) * DarkMapHigh * 4);
    for (int row = 0; row < DarkMapHigh; row++) {
        for (int column = 0; column < DarkMapWide; column++) {
            texels[(size_t(row) * DarkMapWide + column) * 4] =
                half_float(skies_dark_wall_distance((float(column) + 0.5f) * WorldWide / DarkMapWide,
                                                    (float(row) + 0.5f) * WorldHigh / DarkMapHigh));
        }
    }
    return texels;
}

/* A save state was loaded: the walls and their map are those of where the ship was before. */
extern "C" void skies_cloud_walls_restart(void) {
    if (making.valid()) {
        making.wait();
        making = {};
    }
    walls.clear();
    map = nullptr;
    walls_changed = true;
    waits = 2; /* the second for walls that come a tick later, the far land's */
}

std::shared_ptr<const WallMap> skies_cloud_walls_map() {
    const unsigned frame = skies_vi_frames();
    walls_changed |= std::erase_if(walls, [&](const Wall &wall) { return frame - wall.frame > Lingers; }) != 0;
    if (walls.empty()) {
        return nullptr;
    }
    const bool rift = skies_weather_rift();
    if (!making.valid() && (map == nullptr || walls_changed || rift != mapped_rift || memcmp(middle, mapped_middle, sizeof(middle)) != 0)) {
        std::vector<Piece> pieces;
        for (const Wall &wall : walls) {
            /* A dark wall lies along the rift's line; a pale one at most crosses it. Without the rift they are banks like the others. */
            const auto close = std::count_if(wall.pieces.begin(), wall.pieces.end(), [](const Piece &piece) {
                return skies_dark_wall_distance(0.5f * (piece.ax + piece.bx), 0.5f * (piece.az + piece.bz)) < 220.0f;
            });
            for (Piece piece : wall.pieces) {
                piece.wall = unsigned(&wall - walls.data());
                piece.dark = rift && 2 * size_t(close) > wall.pieces.size();
                pieces.push_back(piece);
            }
        }
        skies_log(SKIES_LOG_INFO, MODULE, "cloud walls %u: %zu walls of %zu pieces round (%.0f, %.0f)", versions + 1, walls.size(),
                  pieces.size(), middle[0], middle[1]);
        making = std::async(std::launch::async, make_map, std::move(pieces), std::array{middle[0], middle[1]}, ++versions);
        walls_changed = false;
        mapped_rift = rift;
        memcpy(mapped_middle, middle, sizeof(middle));
    }
    /* A run at any speed gives the same pictures each time. */
    const bool wait = skies_fast() || waits > 0;
    waits = std::max(waits - 1, 0);
    if (making.valid() && (wait || making.wait_for(std::chrono::seconds(0)) == std::future_status::ready)) {
        map = making.get();
    }
    return map;
}
