"""Tests of the island builder (island.py) on scenes made here (no disc data), and of the islands
that the bundled mods ship. What the port's own readers make of those is tested in
tests/formats/mod_models_tests.c.

The last tests run island_blend.py, and are skipped without a Blender, as test_room.py's are."""

import glob
import os
import re
import subprocess
import sys
import tempfile
import unittest

import numpy as np

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import island  # noqa: E402
import mld_check  # noqa: E402
import ninja  # noqa: E402
import room  # noqa: E402
from test_room import (MODELS, NO_BLENDER, SQUARE, Maker, a_blender, about_y, box, chunks_of,  # noqa: E402
                       drawn, drawn_faces, normal_of, quad, shade)

ROOT = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", ".."))


def rock(half=60.0):
    """A maker with something to look at, a landing and a ball."""
    s = Maker()
    s.add("rock", quad(-half, -half, half, half))
    s.add("landing.4362", translation=[0.0, 20.0, 90.0])
    s.add("solid", scale=[50.0, 50.0, 50.0])
    return s


def build(maker, name="isle", **options):
    data, report = island.build(maker.data(), name, **options)
    return data, report, ninja.ModelFile(data)


def of_kind(file, kind):
    return [r for r in file.records if r.name == kind]


def ball_of(record):
    """(middle, radius) of a solid record's ball, as collision_list_from_tree reads its eight corners."""
    points = sorted((tuple(v[0]) for c in chunks_of(record) for v in c.records), key=lambda p: -p[1])
    top = sorted(points[:4])
    if top[0][2] < top[1][2]:
        top[0], top[1] = top[1], top[0]
    if top[2][2] > top[3][2]:
        top[2], top[3] = top[3], top[2]
    radius = abs(top[3][0] - top[0][0]) / 2
    return tuple(a + b for a, b in zip(record.position, (top[0][0] + radius, top[0][1] - radius,
                                                         top[0][2] - radius))), radius


class Records(unittest.TestCase):
    def test_the_look_a_landing_and_a_ball(self):
        _, report, file = build(rock())
        self.assertEqual([r.name for r in file.records], ["fldIsland", "fldName", "fldSolid"])
        look, landing, ball = file.records
        self.assertEqual(landing.key, 4362)
        self.assertEqual(tuple(landing.position), (0.0, 20.0, 90.0))
        self.assertFalse(landing.models)
        self.assertEqual(ball_of(ball), ((0.0, 0.0, 0.0), 50.0))
        self.assertEqual(report["notes"], [])
        self.assertEqual(len({r.key for r in file.records}), 3)
        self.assertTrue(all(r.key < 10000 for r in file.records))       # from there on the player's stand-in runs it
        self.assertEqual(look.parameters[room.DRAW], 0)                 # the map's light
        self.assertEqual(look.parameters[4], 0x10)                      # not sorted by its distance
        self.assertTrue(all(c.type == 0x2A for c in chunks_of(look)))   # a normal, and a colour

    def test_a_ball_is_a_mesh_or_an_empty_that_is_scaled(self):
        s = rock()
        s.add("solid.001", box(30.0, 30.0, 30.0), translation=[5.0, 6.0, 7.0])
        s.add("solid top", scale=[10.0, 25.0, 10.0], translation=[0.0, 90.0, 0.0])
        _, report, file = build(s)
        balls = [ball_of(r) for r in of_kind(file, "fldSolid")]
        self.assertEqual(balls, [((0.0, 0.0, 0.0), 50.0), ((5.0, 6.0, 7.0), 30.0), ((0.0, 90.0, 0.0), 25.0)])
        self.assertEqual(len(report["notes"]), 1)
        self.assertIn("solid top: it is no ball", report["notes"][0])
        self.assertEqual(len(drawn_faces(file.records[0])), 2)          # and none of them is drawn

    def test_what_hangs_under_another_stands_where_it_does(self):
        s = Maker()
        above = s.add("dock", translation=[100.0, 10.0, 0.0], rotation=about_y(90))
        s.add("planks", quad(-5.0, -5.0, 5.0, 5.0), parent=above)
        s.add("landing.7", parent=above, translation=[0.0, 0.0, 20.0])
        s.add("solid", parent=above, translation=[0.0, 5.0, 0.0], scale=[8.0, 8.0, 8.0])
        _, _, file = build(s)
        x, y, z = of_kind(file, "fldName")[0].position
        self.assertAlmostEqual(x, 120.0, 3)
        self.assertAlmostEqual(y, 10.0, 3)
        self.assertAlmostEqual(z, 0.0, 3)
        self.assertEqual(ball_of(of_kind(file, "fldSolid")[0])[1], 8.0)
        places = np.array(drawn_faces(file.records[0]))
        np.testing.assert_allclose(places.reshape(-1, 3).mean(0)[1], 10.0)

    def test_what_glows_and_what_is_clear_are_records_of_their_own(self):
        s = rock()
        pictures = {name: s.picture(name, shade(k, clear)) for name, k, clear in (
            ("stone", 90, False), ("leaves", 60, True), ("paper", 200, False), ("mist", 220, True))}
        for k, (name, mode, extra) in enumerate((
                ("stone", None, {}), ("leaves", "MASK", {}), ("mist", "BLEND", {}),
                ("paper", None, {"emissiveFactor": [1.0, 0.8, 0.6],
                                 "emissiveTexture": {"index": pictures["paper"]}}))):
            m = s.material(name, texture=pictures[name], mode=mode, **extra)
            s.add(name, quad(20.0 * k, 0.0, 20.0 * k + 10.0, 10.0, 30.0), material=m, uv=SQUARE)
        _, _, file = build(s)
        looks = of_kind(file, "fldIsland")
        seen = [({d.picture for d in drawn(r)}, r.parameters[room.DRAW], r.parameters[4]) for r in looks]
        self.assertEqual(seen, [({None, "isle_stone", "isle_leaves"}, 0x8000, 0x10), ({"isle_mist"}, 0x5000, 0),
                                ({"isle_paper"}, 1, 0x10)])

    def test_the_picture_names_begin_with_the_files(self):
        s = rock()
        m = s.material("a", texture=s.picture("sand.png", shade(100)))
        s.add("beach", quad(0.0, 0.0, 9.0, 9.0), material=m, uv=SQUARE)
        _, report, _ = build(s, "isle9")
        self.assertEqual([n for n, _ in report["textures"]], ["isle9_sand"])


class Mistakes(unittest.TestCase):
    def refused(self, maker, words):
        with self.assertRaises(island.IslandError) as caught:
            build(maker)
        self.assertIn(words, str(caught.exception))

    def test_what_makes_no_island(self):
        s = Maker()
        s.add("landing.4362")
        self.refused(s, "nothing to draw")
        for key in (0, 10000):
            s = rock()
            s.add(f"landing.{key}")
            self.refused(s, "1 to 9999")
        s = rock()
        s.add("landing.4362.001")
        self.refused(s, "there is a landing 4362 already")
        s = rock()
        s.add("solid.001", scale=[0.5, 0.5, 0.5])
        self.refused(s, "too small")

    def test_what_is_told_of(self):
        s = Maker()
        s.add("rock", quad(-60.0, -60.0, 60.0, 60.0))
        s.add("landing", translation=[0.0, 0.0, 0.0])
        notes = "\n".join(build(s)[1]["notes"])
        self.assertIn("landing: a landing has its number in its name", notes)
        self.assertIn("it has no landing", notes)
        self.assertIn("nothing of it is solid", notes)

    def test_the_commands_words_on_a_name(self):
        with tempfile.TemporaryDirectory() as folder:
            scene = os.path.join(folder, "scene.glb")
            with open(scene, "wb") as f:
                f.write(rock().data())
            for name in ("Isle.mld", "my isle.mld", "isle.bin", "i" * 28 + ".mld"):
                done = self.run_it(scene, os.path.join(folder, name))
                self.assertEqual(done.returncode, 1, name)
                self.assertIn("small letters", done.stderr)
            done = self.run_it(scene, os.path.join(folder, "isle.mld"))
            self.assertEqual(done.returncode, 0, done.stderr)
            self.assertIn("landing: 4362 at 0, 20, 90", done.stdout)
            self.assertIn("solid: solid, radius 50 at 0, 0, 0", done.stdout)
            with open(os.path.join(folder, "isle.mld"), "rb") as f:
                self.assertEqual(f.read(), build(rock())[0])

    @staticmethod
    def run_it(scene, out):
        return subprocess.run([sys.executable, MODELS, "island", scene, "-o", out], capture_output=True, text=True)


class Shipped(unittest.TestCase):
    """The islands of the bundled mods: every file that an islands.lua names."""

    def test_each_file_is_there_and_has_the_landings_it_names(self):
        """And the mod adds what A does at each of them to the map's scripts."""
        for told in glob.glob(os.path.join(ROOT, "assets", "mods", "*", "islands.lua")):
            with open(told, encoding="utf-8") as f:
                text = f.read()
            files = re.findall(r'file\s*=\s*"([^"]+)"', text)
            self.assertTrue(files, told)
            for name in files:
                with open(os.path.join(os.path.dirname(told), "files", "field", name), "rb") as f:
                    data = f.read()
                self.assertEqual(mld_check.faults(data, touch=(island.SOLID_KIND,)), [], name)
                file = ninja.ModelFile(data)
                keys = {r.key for r in of_kind(file, "fldName")}
                with open(os.path.join(os.path.dirname(told), "events", "add", "me099.lua"), encoding="utf-8") as f:
                    script = f.read()
                for key in keys:
                    self.assertIn(f"\nfunction M{key:05d}()\n", script, name)
                self.assertEqual(keys, {int(k) for k in re.findall(r"\[(\d+)\]\s*=", text)}, name)
                self.assertTrue(of_kind(file, "fldSolid"), name)


SCENE = """
import sys
import bpy

bpy.ops.wm.read_factory_settings(use_empty=True)


def mesh(name, points, faces, at=(0, 0, 0), material=None):
    me = bpy.data.meshes.new(name)
    me.from_pydata(points, [], faces)
    if material:
        me.materials.append(material)
    ob = bpy.data.objects.new(name, me)
    ob.location = at
    bpy.context.scene.collection.objects.link(ob)
    return ob


def empty(name, at, size=1.0):
    ob = bpy.data.objects.new(name, None)
    ob.location, ob.scale = at, (size, size, size)
    bpy.context.scene.collection.objects.link(ob)


def glowing():
    m = bpy.data.materials.new("lamp")
    if not m.node_tree:
        m.use_nodes = True
    body = m.node_tree.nodes["Principled BSDF"]
    body.inputs["Emission Color"].default_value = (1.0, 0.5, 0.2, 1.0)
    body.inputs["Emission Strength"].default_value = 1.0
    return m


CORNERS = [(x, y, z) for x in (-1, 1) for y in (-1, 1) for z in (-1, 1)]
SIDES = [(0, 1, 3, 2), (4, 6, 7, 5), (0, 4, 5, 1), (2, 3, 7, 6), (0, 2, 6, 4), (1, 5, 7, 3)]
big = [tuple(40 * c for c in p) for p in CORNERS]
mesh("rock", big, SIDES)
mesh("inside out", big, [face[::-1] for face in SIDES], at=(200, 0, 0))
mesh("lamp", [tuple(3 * c for c in p) for p in CORNERS], SIDES, at=(0, 0, 60), material=glowing())
mesh("solid", [tuple(50 * c for c in p) for p in CORNERS], SIDES)
empty("solid.001", (200, 0, 0), 45.0)
empty("landing.4362", (0, -70, 5))
sun = bpy.data.objects.new("sun", bpy.data.lights.new("sun", "SUN"))
sun.data.energy = 3.0
bpy.context.scene.collection.objects.link(sun)
bpy.ops.wm.save_as_mainfile(filepath=sys.argv[-1])
"""


@unittest.skipUnless(a_blender(), NO_BLENDER)
class Blender(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        with tempfile.TemporaryDirectory() as folder:
            script, blend = os.path.join(folder, "scene.py"), os.path.join(folder, "scene.blend")
            with open(script, "w") as f:
                f.write(SCENE)
            room.run_blender(a_blender(), script, [blend])
            out = os.path.join(folder, "isle.mld")
            done = subprocess.run([sys.executable, MODELS, "island", blend, "-o", out, "--blender", a_blender(),
                                   "--bake", "8"], capture_output=True, text=True)
            if done.returncode:
                raise AssertionError(done.stdout + done.stderr)
            with open(out, "rb") as f:
                cls.file = ninja.ModelFile(f.read())
        cls.said = done.stdout

    def test_what_is_there(self):
        self.assertEqual([r.name for r in self.file.records], ["fldIsland", "fldIsland", "fldName", "fldSolid",
                                                               "fldSolid"])
        lit, lamp, landing, *balls = self.file.records
        self.assertEqual((lit.parameters[room.DRAW], lamp.parameters[room.DRAW]), (0, 1))
        np.testing.assert_allclose(landing.position, (0.0, 5.0, 70.0), atol=1e-4)
        self.assertEqual(sorted((round(x), round(r)) for (x, _, _), r in map(ball_of, balls)), [(0, 50), (200, 45)])
        self.assertIn("baked: ", self.said)

    def test_every_face_looks_out(self):
        for face in drawn_faces(self.file.records[0]):
            middle = np.mean(face, axis=0)
            middle[0] -= 200.0 * (middle[0] > 100.0)
            self.assertGreater(float(np.dot(normal_of(face), middle)), 0.0)

    def test_the_balls_throw_no_shadow(self):
        """The one round the rock is larger than it, and would leave it in the dark."""
        up = [v[2] >> 24 for c in chunks_of(self.file.records[0]) for v in c.records
              if v[0][1] > 39.0 and 15.0 < abs(v[0][0]) < 41.0 and v[1][1] > 0.9]       # not below the lamp
        self.assertTrue(up)
        self.assertGreater(min(up), 200)


if __name__ == "__main__":
    unittest.main()
