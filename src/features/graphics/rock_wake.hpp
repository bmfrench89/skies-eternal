/*
 * rock_wake: how the ship parts a pebble sheet's stones and they close again behind it (fine_rocks.cpp, docs/rocks.md).
 *
 * Nothing is kept for a stone. The ship leaves a trail of places, and where a stone is at a moment follows from the trail
 * alone, so a picture between two ticks, or a photo of one, has them where they belong, and they always come back to
 * where they were strewn. Included by fine_rocks.cpp and by its test (tools/scene/rocks_wake_test.cpp) only.
 */
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <vector>

extern "C" {
#include "../../host/platform.h"
}

namespace {

/* A group as the tick drew it, for the pictures replayed from it. */
struct RockGroup {
    SkiesFineRock one;          /* a boulder's or a small rock's, which the next tick makes again */
    const SkiesFineRock *rocks; /* that, or a sheet's, which stay where they are */
    int count;
    const SkiesFineSheet *sheet; /* where a sheet's stand, else NULL */
    float now[12], before[12];
    bool paired;
    float projection[16], fog[6];
    float sun_world[3], sun_colour[3], up_world[3], view[9];
    float ambient[3];
    float storm, dark, sky;        /* the weather on it, where the clouds' pass comes before it and gives it none; the sky's brightness for them */
    bool parts;                 /* the ship pushes them aside */
    float base[12];             /* the view the matrix was made under, world to view */
    float ship[3], ship_before[3], ship_way[3]; /* the way it goes, one unit long */
    unsigned frame;             /* when, in fields */
    uint32_t wake_end;          /* the wake's points up to then */
};
/* Where the ship has been, a point every WakeStep units, and where it is. */
struct WakePoint {
    float at[3];
    unsigned frame;
};
constexpr uint32_t WakeMax = 128; /* a power of two */
constexpr float WakeStep = 24.0f;
constexpr float WakeAhead = 1.3f; /* times `hole`: they hold until the ship is nearly on them, then burst aside */
WakePoint wake[WakeMax];
uint32_t wake_end;
[[maybe_unused]] float ship_at[3], ship_before[3], ship_way[3];
[[maybe_unused]] unsigned ship_frame = ~0u;
float hole = 50.0f; /* how wide a way the ship clears, from its middle, in the game's units */
float heal = 5.0f;  /* seconds until the stones are back */

/* How far out the stones are, as a share of `hole`, this many seconds after the ship came by: flung past the way's
 * edge, settled there, then slowly back. */
float pushed_after(float seconds) {
    constexpr float Fling = 1.0f, Hold = 1.4f;
    if (seconds < 0.0f) { /* before it: WakeAhead of the ship they begin to give way */
        const float near = std::clamp(1.0f + seconds, 0.0f, 1.0f);
        return near * near * (3.0f - 2.0f * near);
    }
    if (seconds < Fling) {
        const float out = std::sin(seconds / Fling * 3.14159265f);
        return 1.0f + 0.6f * out * out;
    }
    const float back = std::clamp((seconds - Hold) / std::max(heal - Hold, 0.1f), 0.0f, 1.0f);
    return 1.0f - back * back * (3.0f - 2.0f * back);
}

/* The part of the wake that can reach a group's stones, in the group's own space. */
struct WakePart {
    float from[3], along[3], length2;
    float seconds_from, seconds_to; /* how long ago the ship was at each end; below 0 it is yet to come */
    bool ahead, newest;             /* the way before the ship, and the stretch that ends at it */
};

void wake_near(const RockGroup &group, float motion, std::vector<WakePart> &to) {
    to.clear();
    if (!group.parts || hole <= 0.0f || group.count == 0) {
        return;
    }
    /* World to view by the view, then view to the group by the inverse of its matrix. */
    const float *const m = group.now;
    const float c[3] = {m[5] * m[10] - m[6] * m[9], m[6] * m[8] - m[4] * m[10], m[4] * m[9] - m[5] * m[8]};
    const float det = m[0] * c[0] + m[1] * c[1] + m[2] * c[2];
    if (std::fabs(det) < 1e-9f) {
        return;
    }
    const float inverse[9] = {c[0] / det, (m[2] * m[9] - m[1] * m[10]) / det, (m[1] * m[6] - m[2] * m[5]) / det,
                              c[1] / det, (m[0] * m[10] - m[2] * m[8]) / det, (m[2] * m[4] - m[0] * m[6]) / det,
                              c[2] / det, (m[1] * m[8] - m[0] * m[9]) / det, (m[0] * m[5] - m[1] * m[4]) / det};
    const auto place = [&](const float *world, float *own) {
        float seen[3];
        for (int r = 0; r < 3; r++) {
            const float *const row = group.base + r * 4;
            seen[r] = row[0] * world[0] + row[1] * world[1] + row[2] * world[2] + row[3] - m[r * 4 + 3];
        }
        for (int r = 0; r < 3; r++) {
            own[r] = inverse[r * 3] * seen[0] + inverse[r * 3 + 1] * seen[1] + inverse[r * 3 + 2] * seen[2];
        }
    };
    /* The box the stones stand in, and as far round it as the ship pushes. */
    float low[3] = {1e9f, 1e9f, 1e9f}, high[3] = {-1e9f, -1e9f, -1e9f};
    for (int i = 0; i < group.count; i += 8) { /* one in eight says it well enough, with the slack below */
        for (int r = 0; r < 3; r++) {
            low[r] = std::min(low[r], group.rocks[i].rows[r * 4 + 3]);
            high[r] = std::max(high[r], group.rocks[i].rows[r * 4 + 3]);
        }
    }
    const float now = float(group.frame) + (motion - 1.0f) * 2.0f; /* the game's tick is two fields */
    const float slack = hole * 4.0f + 30.0f;
    float world[3], end[3];
    for (int r = 0; r < 3; r++) {
        world[r] = group.ship_before[r] + (group.ship[r] - group.ship_before[r]) * motion;
    }
    place(world, end);
    for (int r = 0; r < 3; r++) {
        world[r] += group.ship_way[r] * hole * WakeAhead;
    }
    WakePart ahead;
    place(world, ahead.along);
    ahead.length2 = 0.0f;
    for (int r = 0; r < 3; r++) {
        ahead.from[r] = end[r];
        ahead.along[r] -= end[r];
        ahead.length2 += ahead.along[r] * ahead.along[r];
    }
    ahead.seconds_from = 0.0f;
    ahead.seconds_to = -1.0f;
    ahead.ahead = true;
    ahead.newest = false;
    to.push_back(ahead);
    float end_seconds = 0.0f;
    bool newest = true;
    for (uint32_t back = 1; back <= WakeMax && back <= group.wake_end; back++) {
        const WakePoint &point = wake[(group.wake_end - back) % WakeMax];
        if (float(point.frame) >= now) {
            continue; /* laid this tick: the ship is at it, or in a picture between ticks not there yet */
        }
        const float seconds = std::max((now - float(point.frame)) / 60.0f, 0.0f);
        WakePart part;
        bool near = true;
        place(point.at, part.from);
        part.length2 = 0.0f;
        for (int r = 0; r < 3; r++) {
            part.along[r] = end[r] - part.from[r];
            part.length2 += part.along[r] * part.along[r];
            near &= std::max(part.from[r], end[r]) > low[r] - slack && std::min(part.from[r], end[r]) < high[r] + slack;
        }
        part.seconds_from = seconds;
        part.seconds_to = end_seconds;
        part.ahead = false;
        part.newest = newest;
        newest = false;
        if (near) {
            to.push_back(part);
        }
        if (seconds > heal) {
            break;
        }
        memcpy(end, part.from, sizeof(end));
        end_seconds = seconds;
    }
}

/* The box outside which no stone up to this large is pushed, in the group's space. */
struct WakeBox {
    float low[3], high[3];
    bool has(const float *rows) const {
        return rows[3] > low[0] && rows[3] < high[0] && rows[7] > low[1] && rows[7] < high[1] && rows[11] > low[2] && rows[11] < high[2];
    }
    bool near(const float *middle, float reach) const { /* whether a ball comes into it, or nearly */
        for (int r = 0; r < 3; r++) {
            if (middle[r] + reach <= low[r] || middle[r] - reach >= high[r]) {
                return false;
            }
        }
        return true;
    }
};
constexpr float WakeReach = 2.6f; /* times `hole` and the stone's size: how far from the ship's way one is still pushed */
WakeBox wake_box(const std::vector<WakePart> &parts, float largest) {
    WakeBox box = {{1e9f, 1e9f, 1e9f}, {-1e9f, -1e9f, -1e9f}};
    const float reach = (hole + largest) * WakeReach + 1.0f;
    for (const WakePart &part : parts) {
        for (int r = 0; r < 3; r++) {
            box.low[r] = std::min(box.low[r], part.from[r] + std::min(part.along[r], 0.0f) - reach);
            box.high[r] = std::max(box.high[r], part.from[r] + std::max(part.along[r], 0.0f) + reach);
        }
    }
    return box;
}
/* The furthest a stone that large, or a chip of it, is ever from where it was strewn. */
float wake_furthest(float largest) { return hole > 0.0f ? (hole + largest) * 1.6f + largest * 1.3f + 60.0f : 0.0f; }

constexpr float NearNone = 460.0f; /* as far from the ship no SKIES_ROCK_NEAR stone is there */

/* How much of a SKIES_ROCK_NEAR stone is there: all of it near the ship, and none far off, where the others do. */
float near_share(const float *ship, const SkiesFineRock &rock) {
    constexpr float All = 260.0f, None = NearNone;
    const float off[3] = {rock.rows[3] - ship[0], rock.rows[7] - ship[1], rock.rows[11] - ship[2]};
    const float far2 = off[0] * off[0] + off[1] * off[1] + off[2] * off[2];
    if (far2 >= None * None) {
        return 0.0f;
    }
    const float in = std::min((None - std::sqrt(far2)) / (None - All), 1.0f);
    return in * in * (3.0f - 2.0f * in);
}

/* Whether no SKIES_ROCK_NEAR stone within `reach` of a place is there, with the ship `nearer` to it too. */
bool near_none(const float *ship, const float *at, float reach, float nearer) {
    const float off[3] = {at[0] - ship[0], at[1] - ship[1], at[2] - ship[2]}, none = NearNone + reach + nearer;
    return off[0] * off[0] + off[1] * off[1] + off[2] * off[2] >= none * none;
}

/* What a push did to a stone: how long ago the ship was level with it, and how near its middle the stone stood, 1 in it
 * and 0 at the way's edge or not pushed at all. */
struct Struck {
    float seconds, middle;
};

/* Moves a stone out of the ship's way and turns it as it goes, by the part of the wake that pushes it most. */
Struck push_aside(const std::vector<WakePart> &parts, SkiesFineRock &rock) {
    const float at[3] = {rock.rows[3], rock.rows[7], rock.rows[11]};
    float most = 0.0f, way[3] = {0.0f, 0.0f, 0.0f};
    Struck struck = {0.0f, 0.0f};
    for (const WakePart &part : parts) {
        float off[3], along = 0.0f, far = 0.0f;
        for (int r = 0; r < 3; r++) {
            along += (at[r] - part.from[r]) * part.along[r];
        }
        along = part.length2 > 1e-6f ? along / part.length2 : part.newest ? 2.0f : 0.5f;
        /* What is level with the ship or before it is pushed straight out from its way, never on along it. Past the end of
         * an older stretch the next one's beginning pushes it, or the way ahead: were the end to push too, every stone
         * before the ship would jump each time a stretch ends at it. */
        if (along > 1.0f) {
            continue;
        }
        along = std::clamp(along, 0.0f, 1.0f);
        for (int r = 0; r < 3; r++) {
            off[r] = at[r] - part.from[r] - part.along[r] * along;
            far += off[r] * off[r];
        }
        /* From its middle out to the edge of the way, and less and less up to 2.6 times as far: stones keep their order. */
        const float wide = hole + rock.size, reach = wide * WakeReach;
        if (far >= reach * reach) {
            continue;
        }
        far = std::sqrt(far);
        const float left = 1.0f - far / reach;
        const float seconds = part.seconds_from + (part.seconds_to - part.seconds_from) * along;
        const float push = wide * left * left * pushed_after(seconds);
        if (push > most) {
            most = push;
            struck = {seconds, std::max(1.0f - far / hole, 0.0f)};
            for (int r = 0; r < 3; r++) {
                way[r] = far > 0.01f ? off[r] / far : r == 1 ? 1.0f : 0.0f;
            }
        }
    }
    if (most <= 0.0f) {
        return struck;
    }
    /* A turn about an axis across its way, more for some than for others, and all of it undone on the way back. */
    const float angle = most / (hole + rock.size) * (rock.number * 2.0f - 1.0f) * 4.0f, sine = std::sin(angle), cosine = std::cos(angle);
    float axis[3] = {way[1] + way[2], -way[0], -way[0]};
    float length = std::sqrt(axis[0] * axis[0] + axis[1] * axis[1] + axis[2] * axis[2]);
    if (length < 0.1f) {
        axis[0] = 1.0f, axis[1] = axis[2] = 0.0f, length = 1.0f;
    }
    for (float &one : axis) {
        one /= length;
    }
    for (int c = 0; c < 3; c++) {
        const float v[3] = {rock.rows[c], rock.rows[4 + c], rock.rows[8 + c]};
        const float with = (axis[0] * v[0] + axis[1] * v[1] + axis[2] * v[2]) * (1.0f - cosine);
        for (int r = 0; r < 3; r++) {
            const int a = (r + 1) % 3, b = (r + 2) % 3;
            rock.rows[r * 4 + c] = v[r] * cosine + (axis[a] * v[b] - axis[b] * v[a]) * sine + axis[r] * with;
        }
    }
    for (int r = 0; r < 3; r++) {
        rock.rows[r * 4 + 3] += way[r] * most;
    }
    return struck;
}

/* The chips a struck stone throws off: out from it in every way as the ship hits, slower and slower, and gone by the
 * time it is back. Returns how many. */
constexpr int ChipsMax = 8;
int throw_chips(const SkiesFineRock &rock, const Struck &struck, SkiesFineRock *to) {
    if (struck.middle <= 0.0f || struck.seconds <= 0.0f || struck.seconds >= heal || rock.size < 1.5f) {
        return 0;
    }
    const int count = std::min(3 + int(rock.size * 0.5f), ChipsMax);
    const float flown = 1.0f - std::exp(-struck.seconds * 2.5f), whole = std::min(struck.seconds * 12.0f, 1.0f);
    const float left = 1.0f - struck.seconds / heal;
    for (int i = 0; i < count; i++) {
        /* Its own number says which way each goes; the same for every picture. */
        const float n = rock.number * 977.0f + float(i) * 2.399963f, z = std::sin(n * 3.7f), flat = std::sqrt(1.0f - z * z);
        const float way[3] = {flat * std::cos(n), z, flat * std::sin(n)};
        const float share = 0.12f + 0.16f * std::fabs(std::sin(n * 5.3f)), far = rock.size + (18.0f + 40.0f * std::fabs(std::sin(n * 7.1f))) * flown;
        const float spin = struck.seconds * (3.0f + 4.0f * share) + n, sine = std::sin(spin), cosine = std::cos(spin);
        SkiesFineRock &chip = to[i];
        chip = rock;
        for (int c = 0; c < 3; c++) {
            const float x = rock.rows[c], y = rock.rows[4 + c];
            chip.rows[c] = (x * cosine - y * sine) * share * left * whole;
            chip.rows[4 + c] = (x * sine + y * cosine) * share * left * whole;
            chip.rows[8 + c] = rock.rows[8 + c] * share * left * whole;
        }
        for (int r = 0; r < 3; r++) {
            chip.rows[r * 4 + 3] += way[r] * far;
        }
        chip.size = rock.size * share * left * whole;
        chip.shape = (rock.shape & 7) + i + 1;
    }
    return count;
}

} // namespace
