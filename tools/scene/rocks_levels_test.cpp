/*
 * Checks that a stone's levels of detail slide into each other (src/features/graphics/rock_shapes.cpp) without the game:
 *   c++ -std=c++20 -O2 tools/scene/rocks_levels_test.cpp src/features/graphics/rock_shapes.cpp -o /tmp/levels && /tmp/levels
 * Every corner that a level adds has to come from the middle of an edge of the coarser level.
 */
#include "../../src/features/graphics/rock_shapes.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <set>
#include <utility>

int main() {
    RockMeshes meshes;
    make_rock_meshes(meshes);
    int corners = 0, wrong = 0;
    for (int shape = 0; shape < RockShapes + IceShapes; shape++) {
        for (int level = 0; level < RockLevels - 1; level++) {
            const RockMeshes::Part &fine = meshes.part[shape][level], &coarse = meshes.part[shape][level + 1];
            const RockVertex *const at = meshes.vertices.data() + fine.first_vertex;
            std::set<int> before, now;
            std::set<std::pair<int, int>> edges;
            for (uint32_t i = 0; i < coarse.index_count; i++) {
                const int a = meshes.indices[coarse.first_index + i];
                const int b = meshes.indices[coarse.first_index + i / 3 * 3 + (i + 1) % 3];
                before.insert(a);
                edges.insert(std::minmax(a, b));
            }
            for (uint32_t i = 0; i < fine.index_count; i++) {
                now.insert(meshes.indices[fine.first_index + i]);
            }
            for (const int corner : now) {
                const bool added = before.count(corner) == 0;
                const bool marked = std::lround(at[corner].level / 32767.0f * RockLevels) == level;
                corners++;
                wrong += added != marked;
                if (!added) {
                    continue;
                }
                float nearest = 1e9f;
                for (const auto &[a, b] : edges) {
                    float off = 0.0f;
                    for (int c = 0; c < 3; c++) {
                        off += std::fabs((at[a].at[c] + at[b].at[c]) * 0.5f - at[corner].from[c] / 32767.0f * RockReach);
                    }
                    nearest = std::min(nearest, off);
                }
                wrong += nearest > 1e-3f;
            }
        }
    }
    printf("%s %d corners, %d wrong\n", wrong == 0 ? "ok  " : "FAIL", corners, wrong);
    return wrong != 0;
}
