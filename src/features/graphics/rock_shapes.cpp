/*
 * rock_shapes: the stones of --rocks as meshes (rock_shapes.hpp).
 */

#include "rock_shapes.hpp"

#include <algorithm>
#include <cmath>
#include <map>
#include <utility>

namespace {

struct Vec {
    float x, y, z;
};
Vec operator+(Vec a, Vec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
Vec operator-(Vec a, Vec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
Vec operator*(Vec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
float dot(Vec a, Vec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
Vec unit(Vec a) { return a * (1.0f / std::sqrt(std::max(dot(a, a), 1e-12f))); }

uint32_t mix(uint32_t h) {
    h ^= h >> 16;
    h *= 0x7FEB352Du;
    h ^= h >> 15;
    h *= 0x846CA68Bu;
    return h ^ h >> 16;
}

float chance(uint32_t &state) { /* 0 to 1 */
    state += 0x9E3779B9u;
    return float(mix(state) >> 8) / 16777216.0f;
}

Vec any_way(uint32_t &state) {
    const float z = chance(state) * 2.0f - 1.0f, turn = chance(state) * 6.2831853f, flat = std::sqrt(1.0f - z * z);
    return {flat * std::cos(turn), flat * std::sin(turn), z};
}

/* 0 to 1 at a whole place; the same again `period` places on, where that isn't 0. */
float lattice(int x, int y, int z, int period, uint32_t seed) {
    if (period != 0) {
        x &= period - 1;
        y &= period - 1;
        z &= period - 1;
    }
    return float(mix(uint32_t(x) * 0x8DA6B343u + uint32_t(y) * 0xD8163841u + uint32_t(z) * 0xCB1AB31Fu + seed) >> 8) / 16777216.0f;
}

float noise(Vec p, int period, uint32_t seed) {
    const float fx = std::floor(p.x), fy = std::floor(p.y), fz = std::floor(p.z);
    const int x = int(fx), y = int(fy), z = int(fz);
    const auto ease = [](float t) { return t * t * t * (t * (t * 6.0f - 15.0f) + 10.0f); };
    const float u = ease(p.x - fx), v = ease(p.y - fy), w = ease(p.z - fz);
    float row[4];
    for (int i = 0; i < 4; i++) {
        const float a = lattice(x, y + (i & 1), z + (i >> 1), period, seed);
        row[i] = a + (lattice(x + 1, y + (i & 1), z + (i >> 1), period, seed) - a) * u;
    }
    const float near = row[0] + (row[1] - row[0]) * v, far = row[2] + (row[3] - row[2]) * v;
    return near + (far - near) * w;
}

struct Shape {
    static constexpr int Planes = 18;
    Vec way[Planes];
    float away[Planes];
    Vec squeeze;
    uint32_t seed;
    bool ice;
    Vec lobe[2]; /* ice is two blocks grown together, each with half the planes, from its own middle */
};

/* The same for ice: flats that meet at a narrow worn edge, a little uneven and fluted downwards, with small chips. */
float outside_ice(const Shape &shape, Vec p) {
    constexpr float Soft = 0.055f;
    float far = 9.0f;
    for (int lobe = 0; lobe < 2; lobe++) {
        const Vec from = p - shape.lobe[lobe];
        float block = -9.0f;
        for (int i = lobe * Shape::Planes / 2; i < (lobe + 1) * Shape::Planes / 2; i++) {
            const float cut = dot(from, shape.way[i]) - shape.away[i];
            const float near = std::max(Soft - std::fabs(block - cut), 0.0f) / Soft;
            block = std::max(block, cut) + near * near * Soft * 0.25f;
        }
        far = std::min(far, block);
    }
    const float swell = noise(p * 2.6f, 0, shape.seed) - 0.5f;
    const float flute = noise({p.x * 7.0f, p.y * 1.3f, p.z * 7.0f}, 0, shape.seed + 1) - 0.5f;
    const float chip = std::max(noise(p * 6.5f, 0, shape.seed + 2) - 0.66f, 0.0f);
    return std::max(far, std::sqrt(dot(p, p)) - 1.22f) + swell * 0.08f + flute * 0.04f + chip * 0.07f;
}

/* How far a place is outside the stone, about; negative inside. */
float outside(const Shape &shape, Vec at) {
    if (shape.ice) {
        return outside_ice(shape, at);
    }
    const Vec p{at.x * shape.squeeze.x, at.y * shape.squeeze.y, at.z * shape.squeeze.z};
    constexpr float Soft = 0.07f;
    float far = std::sqrt(dot(p, p)) - 1.0f;
    for (int i = 0; i < Shape::Planes; i++) {
        const float cut = dot(p, shape.way[i]) - shape.away[i];
        const float near = std::max(Soft - std::fabs(far - cut), 0.0f) / Soft;
        far = std::max(far, cut) + near * near * Soft * 0.25f;
    }
    far -= (noise(p * 2.2f, 0, shape.seed) * 0.5f + noise(p * 4.4f, 0, shape.seed + 1) * 0.25f - 0.37f) * 0.22f;
    float share = 0.5f, size = 3.1f, creased = 0.0f;
    for (uint32_t octave = 0; octave < 4; octave++) {
        const float ridge = 1.0f - std::fabs(2.0f * noise(p * size, 0, shape.seed + 2 + octave) - 1.0f);
        creased += share * ridge * ridge;
        share *= 0.5f;
        size *= 2.1f;
    }
    return far + creased * 0.15f - 0.07f;
}

/* The outermost place on the stone along a way from its middle. */
float reach(const Shape &shape, Vec way) {
    constexpr float Step = 0.03f;
    float at = RockReach;
    while (at > 0.3f && outside(shape, way * at) > 0.0f) {
        at -= Step;
    }
    float in = at, out = std::min(at + Step, RockReach);
    for (int i = 0; i < 7; i++) {
        const float middle = (in + out) * 0.5f;
        (outside(shape, way * middle) > 0.0f ? out : in) = middle;
    }
    return in;
}

/* Ice's planes: a ring of sides to each block, two for its top and two for its keel, all a little off. */
Shape ice_shape(int which, uint32_t &state) {
    struct Block {
        float x, z, side_up, side, top_up, top, keel_up, keel;
    };
    static const Block blocks[IceShapes][2] = {
        {{0.0f, 0.0f, 0.51f, 0.43f, 0.6f, 0.56f, -0.8f, 0.74f}, {0.1f, 0.05f, 0.42f, 0.36f, 0.6f, 0.4f, -0.8f, 0.7f}},
        {{-0.2f, 0.03f, 0.05f, 0.62f, 0.89f, 0.76f, -0.94f, 0.76f}, {0.42f, -0.05f, 0.04f, 0.5f, 0.95f, 0.16f, -0.92f, 0.72f}},
        {{0.0f, 0.0f, -0.5f, 0.46f, 0.88f, 0.62f, -0.75f, 0.68f}, {0.22f, 0.12f, -0.42f, 0.44f, 0.94f, 0.46f, -0.8f, 0.56f}},
        {{-0.28f, 0.05f, 0.06f, 0.52f, 0.9f, 0.68f, -0.94f, 0.66f}, {0.3f, -0.08f, 0.03f, 0.54f, 0.93f, 0.5f, -0.92f, 0.62f}},
        {{-0.12f, 0.0f, 0.16f, 0.6f, 0.84f, 0.74f, -0.72f, 0.72f}, {0.26f, 0.1f, 0.02f, 0.46f, 0.88f, 0.42f, -0.78f, 0.6f}},
    };
    Shape shape{};
    for (int i = 0; i < Shape::Planes; i++) {
        const Block &block = blocks[which][i * 2 / Shape::Planes];
        const int k = i % (Shape::Planes / 2);
        const float off = chance(state) - 0.5f;
        const float up = std::clamp((k < 5 ? block.side_up : k < 7 ? block.top_up : block.keel_up) + off * 0.14f, -0.995f, 0.995f);
        const float round = (k < 5 ? float(k) / 5.0f : float(k & 1) / 2.0f + 0.1f) * 6.2831853f + (chance(state) - 0.5f) * 0.9f;
        const float flat = std::sqrt(1.0f - up * up);
        shape.way[i] = {flat * std::cos(round), up, flat * std::sin(round)};
        shape.away[i] = (k < 5 ? block.side : k < 7 ? block.top : block.keel) + (chance(state) - 0.5f) * 0.1f;
        shape.lobe[i * 2 / Shape::Planes] = {block.x, 0.0f, block.z};
    }
    shape.seed = mix(state);
    shape.ice = true;
    return shape;
}

int16_t snorm16(float value) { return int16_t(std::lround(std::clamp(value, -1.0f, 1.0f) * 32767.0f)); }
int8_t snorm(float value) { return int8_t(std::lround(std::clamp(value, -1.0f, 1.0f) * 127.0f)); }

} // namespace

void make_rock_meshes(RockMeshes &to) {
    /* The icosahedron, each triangle split in four a level down: new corners go after the old. */
    const float g = 1.618034f;
    std::vector<Vec> ways = {{-1, g, 0}, {1, g, 0}, {-1, -g, 0}, {1, -g, 0}, {0, -1, g}, {0, 1, g},
                             {0, -1, -g}, {0, 1, -g}, {g, 0, -1}, {g, 0, 1}, {-g, 0, -1}, {-g, 0, 1}};
    for (Vec &way : ways) {
        way = unit(way);
    }
    std::vector<uint16_t> faces = {0, 11, 5, 0, 5, 1, 0, 1, 7, 0, 7, 10, 0, 10, 11, 1, 5, 9, 5, 11, 4, 11, 10, 2, 10, 7, 6, 7, 1, 8,
                                   3, 9, 4, 3, 4, 2, 3, 2, 6, 3, 6, 8, 3, 8, 9, 4, 9, 5, 2, 4, 11, 6, 2, 10, 8, 6, 7, 9, 8, 1};
    std::vector<std::pair<uint16_t, uint16_t>> edges(ways.size()); /* what a corner splits; the first twelve, nothing */
    std::vector<int> born(ways.size(), RockLevels - 1);
    RockMeshes::Part level_part[RockLevels];
    to = {};
    level_part[RockLevels - 1] = {0, uint32_t(faces.size()), 0};
    to.indices = faces;
    for (int depth = 1; depth < RockLevels; depth++) {
        std::map<std::pair<uint16_t, uint16_t>, uint16_t> middles;
        std::vector<uint16_t> split;
        const auto middle = [&](uint16_t a, uint16_t b) {
            const auto [found, added] = middles.try_emplace(std::minmax(a, b), uint16_t(ways.size()));
            if (added) {
                ways.push_back(unit(ways[a] + ways[b]));
                edges.emplace_back(a, b);
                born.push_back(RockLevels - 1 - depth);
            }
            return found->second;
        };
        for (size_t i = 0; i < faces.size(); i += 3) {
            const uint16_t a = faces[i], b = faces[i + 1], c = faces[i + 2];
            const uint16_t ab = middle(a, b), bc = middle(b, c), ca = middle(c, a);
            split.insert(split.end(), {a, ab, ca, b, bc, ab, c, ca, bc, ab, bc, ca});
        }
        faces = std::move(split);
        level_part[RockLevels - 1 - depth] = {uint32_t(to.indices.size()), uint32_t(faces.size()), 0};
        to.indices.insert(to.indices.end(), faces.begin(), faces.end());
    }
    uint32_t state = 0x52554B53u;
    for (int s = 0; s < RockShapes + IceShapes; s++) {
        Shape shape{};
        if (s >= RockShapes) {
            shape = ice_shape(s - RockShapes, state);
        } else {
            for (int i = 0; i < Shape::Planes; i++) {
                shape.way[i] = any_way(state);
                shape.away[i] = 0.62f + 0.3f * chance(state);
            }
            shape.squeeze = {1.0f + 0.35f * chance(state), 1.0f + 0.5f * chance(state), 1.0f};
            shape.seed = mix(state);
        }
        for (int level = 0; level < RockLevels; level++) {
            to.part[s][level] = level_part[level];
            to.part[s][level].first_vertex = int32_t(to.vertices.size());
        }
        for (const Vec &way : ways) {
            const Vec at = way * reach(shape, way);
            constexpr float Near = 0.012f, Open = 0.13f;
            const Vec normal = unit({outside(shape, at + Vec{Near, 0, 0}) - outside(shape, at - Vec{Near, 0, 0}),
                                     outside(shape, at + Vec{0, Near, 0}) - outside(shape, at - Vec{0, Near, 0}),
                                     outside(shape, at + Vec{0, 0, Near}) - outside(shape, at - Vec{0, 0, Near})});
            const float open = shape.ice ? std::clamp(1.0f + outside(shape, at - normal * Open) / Open, 0.0f, 1.0f)
                                         : std::clamp(0.3f + 0.7f * outside(shape, at + normal * Open) / Open, 0.15f, 1.0f);
            to.vertices.push_back({{at.x, at.y, at.z}, {snorm(normal.x), snorm(normal.y), snorm(normal.z)}, snorm(open), {}, 0, {}, 0});
        }
        RockVertex *const corners = to.vertices.data() + to.part[s][0].first_vertex;
        if (shape.ice) { /* stretched to fill its box */
            float low[3] = {9.0f, 9.0f, 9.0f}, high[3] = {-9.0f, -9.0f, -9.0f};
            for (size_t i = 0; i < ways.size(); i++) {
                for (int c = 0; c < 3; c++) {
                    low[c] = std::min(low[c], corners[i].at[c]);
                    high[c] = std::max(high[c], corners[i].at[c]);
                }
            }
            for (size_t i = 0; i < ways.size(); i++) {
                float way[3], length = 0.0f;
                for (int c = 0; c < 3; c++) {
                    const float half = (high[c] - low[c]) * 0.5f;
                    corners[i].at[c] = (corners[i].at[c] - (high[c] + low[c]) * 0.5f) / half;
                    way[c] = float(corners[i].normal[c]) * half;
                    length += way[c] * way[c];
                }
                for (int c = 0; c < 3; c++) {
                    corners[i].normal[c] = snorm(way[c] / std::sqrt(std::max(length, 1e-12f)));
                }
            }
        }
        for (size_t i = 0; i < ways.size(); i++) {
            const RockVertex &a = corners[edges[i].first], &b = corners[edges[i].second];
            RockVertex &corner = corners[i];
            corner.level = snorm16(float(born[i]) / RockLevels);
            for (int c = 0; c < 3; c++) {
                corner.from[c] = snorm16((a.at[c] + b.at[c]) * 0.5f / RockReach);
                corner.from_normal[c] = int8_t((a.normal[c] + b.normal[c]) / 2);
            }
            corner.from_open = int8_t((a.open + b.open) / 2);
        }
    }
}

std::vector<uint8_t> make_rock_grain() {
    constexpr int N = RockGrainSize;
    std::vector<float> height(N * N * N);
    float low = 1e9f, high = -1e9f;
    for (int i = 0; i < N * N * N; i++) {
        const Vec at{float(i % N) / N, float(i / N % N) / N, float(i / N / N) / N};
        float sum = 0.0f, share = 0.5f;
        for (int period = 4; period <= 32; period *= 2) {
            const float n = noise(at * float(period), period, uint32_t(period));
            sum += share * (period <= 8 ? 1.0f - std::fabs(2.0f * n - 1.0f) : n);
            share *= 0.55f;
        }
        height[i] = sum;
        low = std::min(low, sum);
        high = std::max(high, sum);
    }
    const auto at = [&](int x, int y, int z) { return height[(x & (N - 1)) + (y & (N - 1)) * N + (z & (N - 1)) * N * N]; };
    const auto byte = [](float value) { return uint8_t(std::lround(std::clamp(value, 0.0f, 1.0f) * 255.0f)); };
    std::vector<uint8_t> texels;
    texels.reserve(height.size() * 4);
    for (int z = 0; z < N; z++) {
        for (int y = 0; y < N; y++) {
            for (int x = 0; x < N; x++) {
                texels.push_back(byte(0.5f + (at(x + 1, y, z) - at(x - 1, y, z)) * 1.2f));
                texels.push_back(byte(0.5f + (at(x, y + 1, z) - at(x, y - 1, z)) * 1.2f));
                texels.push_back(byte(0.5f + (at(x, y, z + 1) - at(x, y, z - 1)) * 1.2f));
                texels.push_back(byte((at(x, y, z) - low) / (high - low)));
            }
        }
    }
    return texels;
}
