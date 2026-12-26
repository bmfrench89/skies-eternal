"""Tests of ground.py on model files made here (no disc data). What the game makes of the
chunks is tested in tests/formats/ground_tests.c."""

import json
import os
import random
import struct
import subprocess
import sys
import tempfile
import unittest

import numpy as np

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import gltf_import  # noqa: E402
import ground  # noqa: E402
import ninja  # noqa: E402
import ninja_write as nw  # noqa: E402

MODELS = os.path.join(os.path.dirname(os.path.abspath(__file__)), "models.py")


def model_file(names, textures=False):
    """A model file of records at the origin, all naming one empty list everywhere."""
    out = bytearray(0x20 + 0x68 * len(names))
    empty = len(out)
    out += bytes(4)
    struct.pack_into(">iI", out, 0, len(names), 0x20)
    out[0x14:0x18] = b"NMLD"
    for i, name in enumerate(names):
        at = 0x20 + 0x68 * i
        struct.pack_into(">II", out, at, i, 0x100 + i)
        struct.pack_into(">6I", out, at + 8, *[empty] * 6)
        out[at + 0x24:at + 0x24 + len(name)] = name.encode()
        struct.pack_into(">9f", out, at + 0x44, 0, 0, 0, 0, 0, 0, 1, 1, 1)
    patch = nw.Patch(bytes(out))
    patch.set_textures([("a", nw.gvr_rgba8(np.full((8, 8, 4), 255, np.uint8), 7))] if textures else [])
    return patch.build([])


def square(y=0.0, flags=0, x=0.0, size=10.0):
    a, b, c, d = (x, y, 0.0), (x, y, size), (x + size, y, size), (x + size, y, 0.0)
    return [ground.Triangle((a, b, c), flags), ground.Triangle((a, c, d), flags)]


def with_floor(chunk, names=("hall", "door"), textures=False):
    data = model_file(list(names), textures)
    return ground.replace_floor(data, ground.find_record(data, names[0]), chunk)


def floor(data, name="hall"):
    return ground.floor_of(data, ground.find_record(data, name))


class Chunks(unittest.TestCase):
    def test_grnd_reads_back(self):
        faces = square(0, 30) + square(5, 1002, x=3.5) + square(-2, 0, x=40)
        got = floor(with_floor(ground.write_grnd(faces, cell=4)))
        self.assertEqual(got.kind, "GRND")
        self.assertTrue(ground.same_triangles(got.triangles, faces))

    def test_grnd_reads_a_reversed_corner(self):
        # A third corner with the sign set stands for the face the other way round.
        chunk = bytearray(ground.write_grnd(square()[:1]))
        at = chunk.index(struct.pack(">HH", 3, 0))
        struct.pack_into(">H", chunk, at + 14, 0x8000 | 30)
        got = floor(with_floor(bytes(chunk))).triangles[0]
        self.assertEqual(got, ground.Triangle(square()[0].corners[::-1], 30))

    def test_reading_keeps_the_order_a_cell_lists(self):
        # Two faces in one place: only the listed order says which answers.
        faces = [ground.Triangle(square()[0].corners, 2), ground.Triangle(square()[0].corners, 1)]
        got = floor(with_floor(ground.write_grnd(faces)))
        self.assertEqual([t.flags for t in got.triangles], [2, 1])
        self.assertEqual([t.flags for t in floor(with_floor(ground.write_grnd(got.triangles))).triangles], [2, 1])

    def test_higher_faces_are_listed_first(self):
        got = floor(with_floor(ground.write_grnd(square(0, 1) + square(8, 2))))
        self.assertEqual([t.flags for t in got.triangles], [2, 2, 1, 1])

    def test_which_faces_lie_over_others(self):
        """The same as by looking at every pair of a group."""
        chance = random.Random(3)
        for size, height, lattice in ((4, 0, True), (12, 6, True), (12, 6, False), (40, 40, False)):
            faces = []
            while len(faces) < 60:
                x, z = chance.uniform(-40, 40), chance.uniform(-40, 40)
                corners = [(x + chance.uniform(-size, size), chance.uniform(0, height),
                            z + chance.uniform(-size, size)) for _ in range(3)]
                if lattice:         # where edges and corners meet, and some faces have no area
                    corners = [(4.0 * round(x / 4), y, 4.0 * round(z / 4)) for x, y, z in corners]
                faces.append(ground.Triangle(tuple(corners), 0))
            groups = [chance.sample(range(60), n) for n in (60, 25, 25, 2, 1, 0)]
            normals, edges = [ground._normal(face.corners) for face in faces], set()
            for group in groups:
                for a, i in enumerate(group):
                    for j in group[a + 1:]:
                        over = ground._above(faces, normals, i, j)
                        if over:
                            edges.add((i, j) if over > 0 else (j, i))
            found = ground._stacking(faces, groups)
            self.assertEqual((set(found), bool(found)), (edges, height > 0))

    def test_grnd_split_into_meshes(self):
        faces = [t for i in range(4200) for t in square(0, 0, x=10.0 * i)]
        chunk = ground.write_grnd(faces)
        self.assertEqual(struct.unpack_from(">h", chunk, 0x10 + 0x18), (2,))
        self.assertEqual(len(floor(with_floor(chunk)).triangles), len(faces))

    def test_gobj_reads_back_its_tree(self):
        tree = [ground.Node(3, (1.0, 2.0, 3.0), (0, 0x4000, 0), (2.0, 1.0, 1.0), ground.checked(square()),
                            [ground.Node(4, (0.0, 0.0, 0.0), (0, 0, 0), (1.0, 1.0, 1.0), None, [])]),
                ground.Node(5, (0.0, 9.0, 0.0), (0, 0, 0), (1.0, 1.0, 1.0), ground.checked(square(1, 30)), [])]
        chunk = ground.write_gobj(tree)
        got = floor(with_floor(chunk))
        self.assertEqual(got.kind, "GOBJ")
        self.assertEqual(ground.write_gobj(got.tree), chunk)
        corner = (21.0, 2.0, 3.0)  # (10, 0, 0) doubled, a quarter turn to -z, then moved
        self.assertIn((1.0, 2.0, -17.0), [p for t in got.triangles for p in t.corners], corner)

    def test_refused(self):
        a = (0.0, 0.0, 0.0)
        for faces, why, options in (
                ([ground.Triangle((a, a, (1.0, 0.0, 0.0)), 0)], "degenerate", {}),
                ([ground.Triangle((a, (0.0, 0.0, 1.0), (float("nan"), 0.0, 0.0)), 0)], "not finite", {}),
                (square(size=1000.0), "too many cells", {"cell": 1}),
                (square(), "cell of 40000", {"cell": 40000}),
                (square(flags=800), "hundreds digit", {}),
                (square(flags=0x8000), "hundreds digit", {}),
                ([], "at least one", {})):
            with self.assertRaisesRegex(ground.GroundError, why):
                ground.write_grnd(faces, **options)


class Files(unittest.TestCase):
    def test_replace_leaves_everything_else(self):
        data = model_file(["hall", "door"], textures=True)
        out = ground.replace_floor(data, ground.find_record(data, "hall"), ground.write_grnd(square()))
        self.assertIsNone(floor(out, "door"), "the list the two records shared was changed")
        table, new_table = (struct.unpack_from(">I", d, 0x10)[0] for d in (data, out))
        self.assertEqual(out[new_table:], data[table:])
        self.assertEqual((new_table - table) % 32, 0)
        self.assertEqual([t.image for t in ninja.texture_archive(out)], [t.image for t in ninja.texture_archive(data)])
        changed = [i for i in range(table) if data[i] != out[i]]
        hall = ground.find_record(data, "hall").at
        self.assertLessEqual(set(changed), {*range(0x10, 0x14), *range(hall + 0x18, hall + 0x1C)})

        # The list is the record's own now: the next floor goes into its item.
        again = ground.replace_floor(out, ground.find_record(out, "hall"), ground.write_grnd(square(4)))
        self.assertEqual(floor(again).triangles[0].corners[0][1], 4.0)
        word = hall + 0x18
        self.assertEqual(again[word:word + 4], out[word:word + 4])

    def test_move(self):
        data = model_file(["hall", "door"])
        out = ground.move_record(data, ground.find_record(data, "door"), position=(1, 2, 3), scale=(2, 2, 2))
        at = ground.find_record(data, "door").at
        self.assertEqual(struct.unpack_from(">9f", out, at + 0x44), (1, 2, 3, 0, 0, 0, 2, 2, 2))
        self.assertEqual((out[:at + 0x44], out[at + 0x68:]), (data[:at + 0x44], data[at + 0x68:]))
        with self.assertRaisesRegex(ground.GroundError, "zero"):
            ground.move_record(data, ground.find_record(data, "door"), scale=(1, 0, 1))

    def test_record_by_name_or_index(self):
        data = model_file(["hall", "door", "door"])
        self.assertEqual(ground.find_record(data, "1").index, 1)
        with self.assertRaisesRegex(ground.GroundError, "1, 2"):
            ground.find_record(data, "door")
        with self.assertRaisesRegex(ground.GroundError, "no record"):
            ground.find_record(data, "7")


def _renamed(glb, names, extras=False):
    g = gltf_import.Glb(glb)
    for material, name in zip(g.j["materials"], names):
        material["name"] = name
        if not extras:
            material.pop("extras")
    return g.glb()


# A made-up program: the ten codes, then the tables that follow them in the game's.
DOL = bytes(100) + struct.pack(">10H", 0, 0x4000, 0x4800, 0x0400, 0x0800, 1, 2, 3, 4, 5) + \
    struct.pack(">20H", *ground.TENS, *ground.HUNDREDS) + bytes(50)


class Gltf(unittest.TestCase):
    def test_round_trip_leaves_the_file(self):
        faces = square(0, 0) + square(3, 30, x=20) + square(3, 4567, x=40)
        for chunk in (ground.write_grnd(faces), ground.write_gobj(ground.one_node(faces))):
            data = with_floor(chunk)
            back = ground.from_glb(ground.to_glb(floor(data).triangles))
            self.assertEqual(ground.import_floor(data, ground.find_record(data, "hall"), back), data)

    def test_import_keeps_the_kind(self):
        for chunk, kind in ((ground.write_grnd(square()), "GRND"), (ground.write_gobj(ground.one_node(square())), "GOBJ")):
            data = with_floor(chunk)
            out = ground.import_floor(data, ground.find_record(data, "hall"), square(2))
            self.assertEqual((floor(out).kind, floor(out).triangles[0].corners[0][1]), (kind, 2.0))
        data = model_file(["hall"])
        out = ground.import_floor(data, ground.find_record(data, "hall"), square())
        self.assertEqual(floor(out).kind, "GRND")

    def test_names(self):
        ones = ground.ones_table(DOL)
        glb = ground.to_glb(square(0, 0) + square(1, 1, x=20) + square(2, 2, x=40))
        for name, value in (("floor", 0), ("floor.001", 0), ("zone3", 30), ("floor_zone3", 30), ("Wall", 2),
                            ("ceiling", 3), ("ground_1234", 1234)):
            got = ground.from_glb(_renamed(glb, [name] * 3), ones)
            self.assertEqual({t.flags for t in got}, {value}, name)
        with self.assertRaisesRegex(ground.GroundError, "--dol"):
            ground.from_glb(_renamed(glb, ["wall"] * 3))
        for name in ("carpet", "zone12", "zone"):
            with self.assertRaisesRegex(ground.GroundError, "not a known floor name"):
                ground.from_glb(_renamed(glb, [name] * 3))
        # A ground_flags value wins over the name.
        got = ground.from_glb(_renamed(glb, ["carpet"] * 3, extras=True))
        self.assertEqual({t.flags for t in got}, {0, 1, 2})

    def test_node_transforms_apply(self):
        g = gltf_import.Glb(ground.to_glb(square()))
        g.j["nodes"][0].update(translation=[5, 1, 0], scale=[-1, 1, 1])
        got = ground.from_glb(g.glb())
        self.assertEqual(ground.downward(got), 0, "a mirrored node turned the floor over")
        self.assertEqual(sorted({p[0] for t in got for p in t.corners}), [-5.0, 5.0])

    def test_game_code(self):
        ones = ground.ones_table(DOL)
        self.assertEqual(ground.game_code(2, ones), 0x4800)
        self.assertEqual(ground.game_code(9632, ones), 0x9000 | 0x60 | 3 | 0x4800)
        with self.assertRaisesRegex(ground.GroundError, "flag tables"):
            ground.ones_table(bytes(400))


class Commands(unittest.TestCase):
    def test_list_export_import_move(self):
        with tempfile.TemporaryDirectory() as folder:
            def path(name):
                return os.path.join(folder, name)

            def run(*args):
                return subprocess.run([sys.executable, MODELS, *args], capture_output=True, text=True)

            with open(path("room.mld"), "wb") as f:
                f.write(with_floor(ground.write_grnd(square(0, 30))))
            listed = run("ground", "list", path("room.mld"))
            self.assertIn("'hall' key 0x100 GRND, 2 triangles, x 0..10  y 0..0  z 0..10  flags 30", listed.stdout,
                          listed.stderr)
            run("ground", "export", path("room.mld"), "hall", "-o", path("floor.glb"))
            done = run("ground", "import", path("room.mld"), "hall", path("floor.glb"), "-o", path("same.mld"))
            self.assertIn("unchanged", done.stdout, done.stderr)
            with open(path("room.mld"), "rb") as a, open(path("same.mld"), "rb") as b:
                self.assertEqual(a.read(), b.read())
            moved = run("move", path("room.mld"), "door", "--position", "1", "2", "-3", "-o", path("moved.mld"))
            self.assertEqual(moved.returncode, 0, moved.stderr)
            with open(path("moved.mld"), "rb") as f:
                data = f.read()
            self.assertEqual(struct.unpack_from(">3f", data, ground.find_record(data, "door").at + 0x44), (1, 2, -3))
            bad = run("ground", "export", path("room.mld"), "nobody", "-o", path("x.glb"))
            self.assertNotEqual(bad.returncode, 0)
            self.assertIn("no record", bad.stderr)


if __name__ == "__main__":
    unittest.main()
