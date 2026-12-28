/*
 * Checks how the ship parts the stones (src/features/graphics/rock_wake.hpp) without the game:
 *   c++ -std=c++20 -O2 tools/scene/rocks_wake_test.cpp -o /tmp/wake && /tmp/wake
 * A ship crosses a sheet's stones at 8 units a tick, turning, then leaves them alone.
 */
#include "../../src/features/graphics/rock_wake.hpp"

#include <cstdio>
#include <cstdlib>

static bool check(bool good, const char *what, double value) {
    printf("%s %s (%.2f)\n", good ? "ok  " : "FAIL", what, value);
    return good;
}

int main() {
    std::vector<SkiesFineRock> rocks(1300);
    /* Its own numbers: rand() strews other stones on another system, and the closest came out 2.5 units apart. */
    uint32_t state = 4;
    const auto any = [&state](float low, float high) {
        state = state * 1664525u + 1013904223u;
        return low + (high - low) * float(state >> 8) / 16777216.0f;
    };
    for (SkiesFineRock &rock : rocks) {
        rock = {};
        rock.size = any(0.6f, 12.0f);
        rock.number = any(0.0f, 1.0f);
        rock.rows[0] = rock.rows[5] = rock.rows[10] = rock.size;
        rock.rows[3] = any(-250.0f, 250.0f);
        rock.rows[7] = any(-200.0f, 200.0f);
        rock.rows[11] = any(-90.0f, 90.0f);
    }
    /* The sheet is turned a quarter about up and stands at (1000, 0, 500); the camera is turned too. */
    RockGroup group{};
    group.rocks = rocks.data();
    group.count = int(rocks.size());
    group.parts = true;
    const float world[12] = {0, 0, 1, 1000, 0, 1, 0, 0, -1, 0, 0, 500};
    const float base[12] = {0.6f, 0, 0.8f, -30, 0, 1, 0, 5, -0.8f, 0, 0.6f, -700};
    for (int r = 0; r < 3; r++) {
        for (int c = 0; c < 4; c++) {
            group.now[r * 4 + c] = base[r * 4] * world[c] + base[r * 4 + 1] * world[4 + c] + base[r * 4 + 2] * world[8 + c] +
                                   (c == 3 ? base[r * 4 + 3] : 0.0f);
        }
    }
    memcpy(group.base, base, sizeof(base));
    std::vector<WakePart> parts;
    std::vector<SkiesFineRock> last = rocks;
    float closest = 1e9f, fastest = 0.0f, furthest = 0.0f, stretched = 0.0f;
    bool good = true;
    int quick = 0, together = 0, most_chips = 0;
    bool chips_good = true;
    float ship[3] = {700.0f, 10.0f, 480.0f};
    unsigned frame = 1000;
    for (int tick = 0; tick < 420; tick++, frame += 2) {
        memcpy(group.ship_before, ship, sizeof(ship));
        /* Across the sheet, turning, then straight on and away. */
        const float turn = float(std::min(tick, 80)) * 0.01f;
        ship[0] += 8.0f * std::cos(turn);
        ship[2] += 8.0f * std::sin(turn);
        group.ship_way[0] = std::cos(turn);
        group.ship_way[2] = std::sin(turn);
        memcpy(group.ship, ship, sizeof(ship));
        if (wake_end == 0 || std::hypot(ship[0] - wake[(wake_end - 1) % WakeMax].at[0], ship[2] - wake[(wake_end - 1) % WakeMax].at[2]) >= WakeStep) {
            memcpy(wake[wake_end % WakeMax].at, ship, sizeof(ship));
            wake[wake_end++ % WakeMax].frame = frame;
        }
        group.frame = frame;
        group.wake_end = wake_end;
        for (int step = 1; step <= 2; step++) { /* a picture half way, and the tick's own */
            const float motion = float(step) * 0.5f;
            int at_once = 0;
            wake_near(group, motion, parts);
            for (size_t i = 0; i < rocks.size(); i++) {
                SkiesFineRock rock = rocks[i];
                const Struck struck = push_aside(parts, rock);
                SkiesFineRock chips[ChipsMax];
                const int thrown = throw_chips(rock, struck, chips);
                most_chips = std::max(most_chips, thrown);
                for (int k = 0; k < thrown; k++) {
                    chips_good &= chips[k].size >= 0.0f && chips[k].size < rock.size * 0.3f && std::isfinite(chips[k].rows[3]);
                }
                const float x = rock.rows[11] + 1000.0f, y = rock.rows[7], z = -rock.rows[3] + 500.0f;
                float to[3];
                for (int r = 0; r < 3; r++) {
                    to[r] = group.ship_before[r] + (group.ship[r] - group.ship_before[r]) * motion;
                }
                closest = std::min(closest, std::hypot(x - to[0], y - to[1], z - to[2]) - rock.size);
                const float moved = std::hypot(rock.rows[3] - last[i].rows[3], rock.rows[7] - last[i].rows[7], rock.rows[11] - last[i].rows[11]);
                quick += moved > 14.0f;
                at_once += moved > 4.0f;
                if (getenv("WAKE_TRACE") != nullptr && moved > 14.0f) {
                    printf("tick %d.%d stone %zu size %.1f moved %.1f\n", tick, step, i, rock.size, moved);
                }
                fastest = std::max(fastest, moved);
                furthest = std::max(furthest, std::hypot(rock.rows[3] - rocks[i].rows[3], rock.rows[7] - rocks[i].rows[7], rock.rows[11] - rocks[i].rows[11]));
                stretched = std::max(stretched, std::fabs(std::hypot(rock.rows[0], rock.rows[4], rock.rows[8]) / rock.size - 1.0f));
                last[i] = rock;
            }
            together = std::max(together, at_once);
        }
    }
    float left = 0.0f;
    for (size_t i = 0; i < rocks.size(); i++) {
        for (int k = 0; k < 12; k++) {
            left = std::max(left, std::fabs(last[i].rows[k] - rocks[i].rows[k]));
        }
    }
    good &= check(closest > hole * 0.7f, "no stone nearer the ship than most of the way's width", closest);
    good &= check(furthest > hole * 1.1f && furthest < hole * 2.4f, "the furthest any is flung", furthest);
    /* A stone right on the way the ship turns off from goes round to its other side, which is a quick move. */
    good &= check(quick < 100 && fastest < 60.0f, "moves of over 14 units between two pictures at 60 a second, of a million", quick);
    /* 70 did each time a point was laid, while an old stretch's end pushed what is before the ship. */
    good &= check(together < 20, "the most stones that move over 4 units in the same picture", together);
    good &= check(stretched < 1e-3f, "turned, not stretched", stretched);
    good &= check(chips_good && most_chips > 3, "chips smaller than their stone, up to", most_chips);
    good &= check(left == 0.0f, "all back where they were", left);
    puts(good ? "passed" : "FAILED");
    return good ? 0 : 1;
}
