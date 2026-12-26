#!/usr/bin/env python3
"""Made-up floors, written into made-up model files by tools/models/ground.py, and one into a
file of room.py's, for ground_tests (ground_tests.c) to ask the game about:

  ground_cases.py <the ground_tests program>

writes the cases to a temporary folder and runs the program on it. Every random floor
comes from a fixed seed.
"""

import os
import random
import struct
import subprocess
import sys
import tempfile

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "tools", "models"))
import ground  # noqa: E402
import room  # noqa: E402
import test_ground  # noqa: E402
import test_room  # noqa: E402


def f32(v):
    return struct.unpack("f", struct.pack("f", v))[0]


def T(a, b, c, flags=0):
    return ground.Triangle((a, b, c), flags)


def quad(x0, z0, x1, z1, y=0.0, flags=0, y1=None):
    """Two faces facing up; the height goes from y at x0 to y1 at x1."""
    y1 = y if y1 is None else y1
    a, b, c, d = (x0, y, z0), (x0, y, z1), (x1, y1, z1), (x1, y1, z0)
    return [T(a, b, c, flags), T(a, c, d, flags)]


def sheet(rng, nx, nz, cell, x0=0.0, z0=0.0, base=0.0, bumps=0.0, flags=(0,)):
    """A sheet of nx by nz squares with random heights at the corners."""
    h = [[base + rng.uniform(-bumps, bumps) for _ in range(nz + 1)] for _ in range(nx + 1)]

    def at(i, j):
        return (x0 + i * cell, h[i][j], z0 + j * cell)

    out = []
    for i in range(nx):
        for j in range(nz):
            a, b, c, d = at(i, j), at(i, j + 1), at(i + 1, j + 1), at(i + 1, j)
            out += [T(a, b, c, rng.choice(flags)), T(a, c, d, rng.choice(flags))]
    return out


def cases():
    """(name, chunk or a function of the base file, faces in record space, band, height
    tolerance, position, rotation, scale)"""
    rng = random.Random(20261224)
    identity = ((0, 0, 0), (0, 0, 0), (1, 1, 1))

    def grnd(name, faces, band=0.0, tolerance=0.01, place=identity, given=None, **options):
        given = list(faces if given is None else given)
        rng.shuffle(given)  # the order faces arrive in must not matter
        return (name, ground.write_grnd(given, **options), faces, band, tolerance, *place)

    yield grnd("flat", quad(0, 0, 40, 24, 3.0, 30), cell=8)
    yield grnd("slopes", quad(0, 0, 16, 16, 0, 2, 8) + quad(16, 0, 32, 16, 8, 4, 0) + quad(0, 16, 32, 24, -4, 1234))
    stairs = [f for i in range(8) for f in quad(4 * i, 0, 4 * i + 4, 12, 1.5 * i, i * 10)]
    yield grnd("stairs", stairs, cell=10)
    yield grnd("l_shaped", quad(0, 0, 40, 12, 0, 1) + quad(0, 12, 12, 40, 0, 2), cell=16)
    ring = quad(0, 0, 30, 10) + quad(0, 20, 30, 30) + quad(0, 10, 10, 20) + quad(20, 10, 30, 20, 0, 5)
    yield grnd("hole", ring)
    # The ground is given first; a balcony hangs over the low end of a ramp that rises
    # higher than it, so sorting by either face's top would put them the wrong way.
    bridge = quad(0, 0, 40, 30, 0, 1) + quad(10, 0, 20, 30, 12, 30) + quad(24, 4, 40, 12, 1, 2, 17) + \
        quad(24, 4, 30, 12, 8, 3)
    yield grnd("bridge", bridge)
    wall = [T((8, 0, 4), (8, 0, 16), (8, 9, 16), 2), T((8, 0, 4), (8, 9, 16), (8, 9, 4), 2),
            T((3, 0, 20), (17, 0, 20), (17, 9, 20), 8)]
    ceiling_wound_down = [T((0, 30, 0), (20, 30, 20), (0, 30, 20), 3)]
    yield grnd("wall_face", quad(0, 0, 24, 24) + wall + ceiling_wound_down)
    yield grnd("large", quad(50000, -70000, 50040, -69960, 250.5, 2, 260.5) +
               quad(50040, -70000, 50064, -69960, 260.5, 7), band=0.02, tolerance=0.05)
    yield grnd("negative", quad(-300, -200, -260, -170, -40, 4, -30) + quad(-260, -200, -230, -170, -30, 9))
    yield grnd("thin_cells", quad(-7, -3, 23, 21, 0, 6), cell=1)
    big = sheet(rng, 70, 68, 2.0, bumps=0.6, flags=(0, 1, 30, 2))
    yield grnd("many_faces", big, band=0.001)
    scattered = []  # no corner shared, so the vertex limit splits the meshes
    for i in range(7600):
        x, z = 3.0 * (i % 80), 3.0 * (i // 80)
        scattered.append(T((x, i % 5, z), (x, i % 5, z + 2), (x + 2, i % 3, z + 2), i % 10))
    yield grnd("many_vertices", scattered, band=0.001)
    for n in range(4):
        cell = rng.uniform(2, 9)
        faces = sheet(rng, rng.randint(2, 9), rng.randint(2, 9), cell, rng.uniform(-500, 500), rng.uniform(-500, 500),
                      rng.uniform(-20, 20), 1.5, (0, 1, 2, 30, 45, 1301, 9009))
        low = min(p[0] for t in faces for p in t.corners), min(p[2] for t in faces for p in t.corners)
        faces += sheet(rng, 3, 2, cell * 0.8, low[0] + rng.uniform(0, cell), low[1], 40, 1.0, (5, 60))
        faces = [ground.Triangle(tuple(tuple(f32(v) for v in p) for p in t.corners), t.flags) for t in faces]
        yield grnd(f"random_{n}", faces, band=0.005, tolerance=0.02)

    hall = sheet(rng, 6, 4, 5.0, bumps=1.0, flags=(0, 2)) + quad(5, 5, 15, 15, 14, 30)
    moved = ((100.0, -12.5, 40.0), (0.0, 33.0, 0.0), (1.5, 2.0, 0.75))
    yield grnd("moved_record", hall, band=0.01, tolerance=0.03, place=moved)
    tilted = ((-20.0, 7.0, 3.0), (20.0, -115.0, 10.0), (1.0, 1.0, 1.0))
    yield grnd("tilted_record", hall, band=0.01, tolerance=0.03, place=tilted)

    # A trip through glTF, as `ground export` and `ground import` make it.
    back = ground.from_glb(ground.to_glb(ground.checked(bridge)))
    yield grnd("through_gltf", bridge, given=back)

    yield ("tree_one_node", ground.write_gobj(ground.one_node(bridge)), bridge, 0.0, 0.01, *identity)
    yield ("tree_moved", ground.write_gobj(ground.one_node(hall)), hall, 0.01, 0.03, *moved)

    # Three nodes: a parent turned a quarter and doubled, its child and its sibling.
    local = quad(0, 0, 8, 6, 0, 2)
    tree = [ground.Node(7, (50.0, 1.0, -20.0), (0, 0x4000, 0), (2.0, 2.0, 2.0), local,
                        [ground.Node(8, (0.0, 0.0, 10.0), (0, 0, 0), (1.0, 1.0, 1.0), quad(0, 0, 4, 4, 3, 30), [])]),
            ground.Node(9, (0.0, -5.0, 0.0), (0, 0, 0), (1.0, 1.0, 1.0), local, [])]

    def parent(p):  # a quarter turn about +y takes +x to -z and +z to +x
        return (50 + 2 * p[2], 1 + 2 * p[1], -20 - 2 * p[0])

    faces = [ground.Triangle(tuple(parent(p) for p in t.corners), t.flags) for t in local]
    faces += [ground.Triangle(tuple(parent((p[0], p[1], p[2] + 10)) for p in t.corners), t.flags)
              for t in quad(0, 0, 4, 4, 3, 30)]
    faces += [ground.Triangle(tuple((p[0], p[1] - 5, p[2]) for p in t.corners), t.flags) for t in local]
    yield ("tree_nodes", ground.write_gobj(tree), faces, 0.005, 0.02, *identity)


def room_file():
    """A whole file as room.py writes one, and the floor its scene holds: a `walk` mesh, a ramp
    drawn upside down, and one more that is moved and mirrored."""
    identity = ((0, 0, 0), (0, 0, 0), (1, 1, 1))
    s = test_room.Maker()
    s.add("hall", test_room.quad(-20, -20, 20, 20))
    s.add("walk", test_room.quad(-20, -20, 20, 20))
    s.add("walk_ramp", ([(20, 0, -6), (20, 0, 6), (32, 5, 6), (32, 5, -6)], [(2, 1, 0), (3, 2, 0)]))
    s.add("walk.001", test_room.quad(0, 0, 8, 5, 2), translation=[-22.0, 1.0, 3.0], scale=[-1.0, 1.0, 1.0])
    faces = quad(-20, -20, 20, 20) + quad(20, -6, 32, 6, 0, 0, 5) + quad(-30, 3, -22, 8, 3)
    data = room.build(s.data(), "a900a")[0]
    return ("room_builder", data, faces, 0.005, 0.02, *identity)


def main():
    program = os.path.abspath(sys.argv[1])
    with tempfile.TemporaryDirectory() as folder, open(os.path.join(folder, "cases.txt"), "w") as out:
        for name, chunk, faces, band, tolerance, position, rotation, scale in (*cases(), room_file()):
            if chunk[0x14:0x18] == b"NMLD":
                data = chunk        # a whole file: its first record holds the floor
            else:
                data = test_ground.model_file(["hall", "door"], textures=name == "flat")
                data = ground.replace_floor(data, ground.find_record(data, "hall"), chunk)
                data = ground.move_record(data, ground.find_record(data, "hall"), position, rotation, scale)
            with open(os.path.join(folder, name + ".mld"), "wb") as f:
                f.write(data)
            out.write(f"case {name} {name}.mld {band} {tolerance}\n")
            out.write("record " + " ".join(str(v) for v in (*position, *rotation, *scale)) + "\n")
            for t in faces:
                out.write("tri " + " ".join(repr(f32(v)) for p in t.corners for v in p) + f" {t.flags}\n")
            out.write("end\n")
        out.flush()
        return subprocess.run([program, folder]).returncode


if __name__ == "__main__":
    sys.exit(main())
