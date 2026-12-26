"""Tests of the stage builder (stage.py) on scenes made here (no disc data), and of the stages
that the bundled mods ship. What the port's own readers make of those is tested in
tests/formats/mod_models_tests.c.

The last tests run stage_blend.py, and are skipped without a Blender, as test_room.py's are."""

import glob
import math
import os
import re
import struct
import subprocess
import sys
import tempfile
import unittest

import numpy as np

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import gx_texture  # noqa: E402
import mld_write  # noqa: E402
import ninja  # noqa: E402
import ninja_write as nw  # noqa: E402
import room  # noqa: E402
import stage  # noqa: E402
import stage_names  # noqa: E402
from test_room import (Maker, MODELS, NO_BLENDER, SQUARE, a_blender, about_x, about_y, box,  # noqa: E402
                       chunks_of, drawn_faces, nodes_of, normal_of, quad, shade, together)

ROOT = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", ".."))
UP = about_x(180)               # an empty's arrow points up; turned over, straight down


def yard(half=125.0):
    s = Maker()
    s.add("floor", quad(-half, -half, half, half))
    return s


def wall(name, x, **node):
    """An upright square of 40 by 40 at x, that faces the middle from the east."""
    vertices = [(x, 0, -20), (x, 0, 20), (x, 40, 20), (x, 40, -20)]
    return name, (vertices, [(0, 1, 2), (0, 2, 3)]), node


def panel(x, low, high, half=40.0):
    """An upright rectangle at x that faces the east."""
    return [(x, low, half), (x, low, -half), (x, high, -half), (x, high, half)], [(0, 1, 2), (0, 2, 3)]


def moved(mesh, x, y=0.0):
    vertices, faces = mesh
    return [(a + x, b + y, c) for a, b, c in vertices], faces


def tiles(count, size=0.01):
    """(mesh, picture's corners) of a row of square tiles that do not touch, each with the whole picture."""
    vertices, faces = together(*(quad(2 * k * size, 0.0, (2 * k + 1) * size, size) for k in range(count)))
    return (vertices, faces), SQUARE * count


class Made:
    """A stage's two files, taken apart."""

    def __init__(self, maker, number=200, **options):
        self.sml, self.sst, self.report = stage.build(maker.data(), number, **options)
        self.files = [ninja.ModelFile(m) for m in stage.members(self.sml)]
        self.entries = stage.members(self.sst)
        self.names = [piece for piece, _, _ in self.report["pieces"]]

    def record(self, piece):
        return self.files[self.names.index(piece)].records[0]

    def commands(self, piece):
        return stage._command_list(self.entries[self.names.index(piece)])[0]

    def command(self, piece, kind):
        found = [payload for k, payload in self.commands(piece) if k == kind]
        if len(found) != 1:
            raise AssertionError(f"{piece} has {len(found)} commands of type {kind}")
        return found[0]

    def kind(self, piece):
        return struct.unpack_from(">h", self.command(piece, stage.MODEL), 0x18)[0]

    def place(self, piece):
        return struct.unpack_from(">3f", self.command(piece, stage.MODEL), 0x1C)

    def points(self, piece):
        return np.array([v[0] for c in chunks_of(self.record(piece)) for v in c.records])

    def middle(self, piece):
        points = self.points(piece)
        return (points.min(0) + points.max(0)) / 2

    def board(self):
        return self.entries[0][stage._command_list(self.entries[0])[1]:][:81]


def turn_of(seconds):
    """How much the game turns a piece in a frame, of 65536 (battle_stage_rotation_create)."""
    f = np.float32
    return int(f(182.04445) * (f(360.0) / (f(30.0) * f(seconds))))


# --- the two files -------------------------------------------------------------------------------------


class Files(unittest.TestCase):
    def test_a_floor_alone(self):
        """The whole of a .sst, word by word, and the head of a .sml."""
        made = Made(yard())
        sst = made.sst
        self.assertEqual(struct.unpack_from(">4h", sst), (-1, -1, 1, -1))
        key, at, size, last = struct.unpack_from(">iIIi", sst, 8)
        self.assertEqual((key, at, last), (0, 24, -1))
        self.assertEqual(at + size, len(sst))
        entry = sst[at:at + size]
        self.assertEqual(struct.unpack_from(">I", entry)[0], 2)
        for k, kind in enumerate((0, 1, -1)):
            self.assertEqual(struct.unpack_from(">hhIII", entry, 4 + 16 * k), (kind, 0, 0, 0, 0))
        show, lights, board = entry[52:52 + 0x4C], entry[52 + 0x4C:52 + 0x4C + 0xD0], entry[52 + 0x4C + 0xD0:][:81]
        self.assertEqual(show[:0x18], bytes(0x18))
        self.assertEqual(struct.unpack_from(">hH3f3I3f", show, 0x18), (1, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1))
        self.assertEqual((show[0x44], show[0x45:]), (2, bytes(7)))
        self.assertEqual((lights[0], struct.unpack_from(">h", lights, 2)[0], lights[0x68]), (4, 2, 0xFF))
        self.assertEqual(struct.unpack_from(">f", lights, 0x60)[0], 1.0)
        self.assertEqual(board, bytes(81))
        self.assertEqual(struct.unpack_from(">4hiIIi", made.sml)[:6], (-1, -1, 1, -1, 0, 24))
        self.assertEqual(stage.faults(made.sml, sst), [])

    def test_members_follow_one_another(self):
        s = yard()
        for k in range(2):
            s.add(f"star{k}", box(5, 5, 5), extras={"sky": 1}, translation=[90.0 * k, 150.0, -200.0])
        made = Made(s)
        for data in (made.sml, made.sst):
            end = 8 + 16 * 3
            for k in range(3):
                key, at, size, last = struct.unpack_from(">iIIi", data, 8 + 16 * k)
                self.assertEqual((key, at, size % 32, last), (k, end, 0, -1))
                end = at + size
            self.assertEqual(end, len(data))

    def test_what_is_told(self):
        """The counts are of all the pieces together, and so are the notes."""
        s = yard()
        m = s.material("m", texture=s.picture("p", shade(90)))
        s.add("roof", quad(-9, -9, 9, 9, 200.0), material=m, uv=SQUARE, extras={"side": "top"})
        s.add("star", box(5, 5, 5), extras={"sky": 1}, translation=[0.0, 150.0, -200.0])
        s.add("line", ([(0, 0, 0), (1, 0, 0), (2, 0, 0)], [(0, 1, 2)]), extras={"piece": "star"})
        made = Made(s)
        models = [n.model for f in made.files for n in f.records[0].models[0].model.nodes if n.model]
        self.assertEqual(made.report["triangles"], sum(len(drawn_faces(f.records[0])) for f in made.files))
        self.assertEqual([(name, count) for name, count, _ in made.report["pieces"]],
                         [("court", 2), ("roof", 2), ("star", 12)])
        self.assertEqual(made.report["strips"], sum(len(op.strips) for m in models for op in m.polygons
                                                    if op.kind == "strip"))
        self.assertGreater(made.report["strips"], 3)
        self.assertEqual(made.report["vertices"], sum(len(c.records) for m in models for c in m.vertex_chunks))
        self.assertEqual(made.report["textures"], {"s200_p": len(made.files[1].textures[0].image)})
        self.assertEqual(made.report["bytes"], (len(made.sml), len(made.sst)))
        self.assertEqual(made.report["notes"], ["line: no face of its material no material has an area, so none is "
                                                "drawn"])

    def test_a_name_the_game_cannot_hold(self):
        s = yard()
        name = "\u00dcber the " + "far " * 8
        s.add(name, box(5, 5, 5), extras={"sky": 1}, translation=[0.0, 150.0, -200.0])
        self.assertEqual(Made(s).record(name).name, ("_ber the " + "far " * 8)[:31])

    def test_three_levels_of_nodes(self):
        """The game reaches for the root's child's child without asking whether it is there."""
        made = Made(yard())
        nodes = nodes_of(made.record("court"))
        self.assertEqual([n.parent for n in nodes], [None, 0, 1])
        self.assertEqual([n.model is not None for n in nodes], [False, False, True])
        self.assertFalse(nodes[0].flags & 0x7001C000)

    def test_a_stage_is_not_cut_into_cells(self):
        big = Made(yard(400.0))
        self.assertEqual(len(nodes_of(big.record("court"))), 3)

    def test_what_is_lit_and_what_is_not(self):
        s = yard()
        s.add("star", box(5, 5, 5), extras={"sky": 1}, translation=[0.0, 150.0, -200.0])
        made = Made(s)
        for piece, kind, corners, word, colours in (("court", 1, 0x2A, 0x13, 4), ("star", 6, 0x23, 0x11, 2)):
            self.assertEqual(made.kind(piece), kind)
            self.assertEqual({c.type for c in chunks_of(made.record(piece))}, {corners})
            materials = [op for n in nodes_of(made.record(piece)) if n.model for op in n.model.polygons
                         if op.kind == "material"]
            self.assertTrue(materials)
            for op in materials:
                self.assertEqual((op.word & 0xFF, list(op.values)), (word, [0xFFFF] * colours))
        self.assertEqual({tuple(v[1]) for c in chunks_of(made.record("court")) for v in c.records}, {(0.0, 1.0, 0.0)})

    def test_every_corner_is_lit_as_a_floor_is(self):
        """Whatever the way it faces, and of whatever material."""
        s = yard()
        for k, mode in enumerate((None, "MASK", "BLEND")):
            m = s.material(f"m{k}", texture=s.picture(f"p{k}", shade(90 + k, clear=True)), mode=mode)
            mesh = wall("wall", 160.0 + k)[1]
            s.add(f"wall{k}", mesh, material=m, uv=SQUARE, extras={"piece": "walls", "side": "east"})
        made = Made(s)
        self.assertEqual(len([op for n in nodes_of(made.record("walls")) if n.model for op in n.model.polygons
                              if op.kind == "strip"]), 3)
        self.assertEqual({tuple(v[1]) for c in chunks_of(made.record("walls")) for v in c.records}, {(0.0, 1.0, 0.0)})

    def test_the_order_of_pieces(self):
        """The court, what the light falls on, what it does not; each by name, not as the file has them."""
        s = Maker()
        for name, extras in (("stars", {"sky": 1}), ("c_glow", {"sky": 1, "piece": "a_glow"}),
                             ("b_clouds", {"sky": 1}), ("west", {"side": "west"}), ("mill", {"turn": 9})):
            s.add(name, box(300, 300, 300), extras=extras, translation=[-430.0 * (name == "west"), 0.0, 0.0])
        s.add("floor", quad(-125, -125, 125, 125))
        self.assertEqual(Made(s).names, ["court", "mill", "west", "a_glow", "b_clouds", "stars"])

    def test_pictures_that_two_pieces_share(self):
        s = Maker()
        picture = s.picture("stone", np.random.default_rng(1).integers(0, 255, (32, 32, 4)) | (0, 0, 0, 255))
        m = s.material("stone", texture=picture)
        uv = [(0, 0), (0, 1), (1, 1), (1, 0)]
        s.add("floor", quad(-125, -125, 125, 125), material=m, uv=uv)
        s.add("roof", quad(-50, -50, 50, 50, 140.0), material=m, uv=uv, extras={"side": "top"})
        made = Made(s)
        (one,), (two,) = (f.textures for f in made.files)
        self.assertEqual((one.name, bytes(one.image)), (two.name, bytes(two.image)))
        self.assertEqual(list(made.report["textures"]), ["s200_stone"])
        self.assertEqual(list(Made(s, 7).report["textures"]), ["s007_stone"])       # another stage's is another

    def pictures(self, made):
        """[(name, whether its first texel is light, whether its last is clear)] of each piece's."""
        out = []
        for file in made.files:
            image, = file.textures
            texels = gx_texture.decode(image.format, image.width, image.height, bytes(image.image)[image.texels:])
            out.append((image.name, bool(texels[0][0][0] > 128), bool(texels[-1][-1][3] < 128)))
        return out

    def test_two_pictures_of_one_name(self):
        """The game keeps the first it meets of a name, for every piece."""
        s = Maker()
        for grey, name, y, extras in ((40, "floor", 0.0, {}), (200, "roof", 140.0, {"side": "top"})):
            s.add(name, quad(-125, -125, 125, 125, y), uv=SQUARE, extras=extras,
                  material=s.material(name, texture=s.picture("Stone" if y else "stone", shade(grey))))
        self.assertEqual(self.pictures(Made(s)), [("s200_stone", False, False), ("s200_Stone_2", True, False)])

    def test_one_picture_used_in_two_ways(self):
        s = Maker()
        picture = s.picture("leaf", shade(200, clear=True))
        s.add("floor", quad(-125, -125, 125, 125), uv=SQUARE, material=s.material("carpet", texture=picture))
        s.add("tree", quad(-9, -9, 9, 9, 140.0), uv=SQUARE, extras={"side": "top"},
              material=s.material("leaf", texture=picture, mode="BLEND"))
        self.assertEqual(self.pictures(Made(s)), [("s200_leaf", True, False), ("s200_leaf_2", True, True)])

    def test_a_large_picture(self):
        s = Maker()
        m = s.material("m", texture=s.picture("p", np.full((512, 512, 4), 255, np.uint8)))
        s.add("floor", quad(-125, -125, 125, 125), material=m, uv=[(0, 0), (0, 1), (1, 1), (1, 0)])
        for largest, side in ((256, 256), (512, 512)):
            made = Made(s, largest=largest)
            self.assertEqual((made.files[0].textures[0].width, made.files[0].textures[0].height), (side, side))
            self.assertEqual(made.report["notes"], ["s200_p: 512 by 512 made 256 by 256"][:side == 256])


# --- what a piece does ------------------------------------------------------------------------------------


class Pieces(unittest.TestCase):
    def test_whose_an_object_is(self):
        s = yard()
        far = s.add("far", extras={"piece": "beyond", "sky": 1})
        s.add("hill", box(9, 9, 9), parent=far, translation=[0.0, 0.0, -300.0])
        s.add("tower", box(3, 30, 3), parent=far, translation=[90.0, 0.0, -300.0], extras={"bob": [2.0, 4.0]})
        s.add("cloud", box(9, 2, 9), translation=[0.0, 90.0, -200.0], extras={"piece": "beyond"})
        s.add("step", box(5, 0.5, 5))
        made = Made(s)
        self.assertEqual(set(made.names), {"court", "beyond", "tower"})
        self.assertEqual(len(drawn_faces(made.record("beyond"))), 24)
        self.assertEqual(len(drawn_faces(made.record("court"))), 14)
        self.assertEqual(made.kind("beyond"), 6)
        self.assertEqual(made.kind("tower"), 1)         # a piece of its own takes nothing from the other

    def test_sides(self):
        for side, x, turn, lit, dark in (("east", 0, 0, 2, 9), ("north", 2, 90, 5, 12), ("west", 0, 180, 3, 10),
                                         ("south", 2, 270, 4, 11)):
            for sky, kind in ((0, lit), (1, dark)):
                s = yard()
                name, mesh, _ = wall("wall", 130.0)
                s.add(name, mesh, rotation=about_y(turn), extras={"side": side, **({"sky": 1} if sky else {})})
                made = Made(s)
                with self.subTest(side=side, sky=sky):
                    self.assertEqual(made.kind("wall"), kind)
                    place = np.zeros(3)
                    place[x] = 130.0 if side in ("east", "south") else -130.0
                    np.testing.assert_allclose(made.place("wall"), place, atol=1e-4)
                    np.testing.assert_allclose(made.points("wall")[:, x], 0.0, atol=1e-4)
                    self.assertEqual(made.report["notes"], [])

    def test_a_ceiling(self):
        s = yard()
        s.add("roof", quad(-125, -125, 125, 125, 60.0), extras={"side": "top"})
        s.add("lamp", box(5, 5, 5), extras={"side": "top", "sky": 1}, translation=[0.0, 100.0, 0.0])
        made = Made(s)
        self.assertEqual((made.kind("roof"), made.place("roof")), (13, (0.0, 60.0, 0.0)))
        self.assertEqual((made.kind("lamp"), made.place("lamp")), (14, (0.0, 95.0, 0.0)))
        self.assertEqual(made.report["notes"], [])

    def test_where_a_side_stands(self):
        """At its innermost point, or where it says. A point that is of no face is not there."""
        name, (vertices, faces), _ = wall("wall", 130.0)
        for says, plane in (({}, 100.0), ({"plane": 128}, 128.0)):
            s = yard()
            s.add(name, ([*vertices, (50.0, 0.0, 0.0)], faces), extras={"side": "east", **says})
            s.add("kerb", box(4, 2, 4), translation=[104.0, 2.0, 0.0], extras={"piece": "wall"})
            made = Made(s)
            with self.subTest(says=says):
                self.assertEqual((made.place("wall"), made.report["notes"]), ((plane, 0.0, 0.0), []))
                self.assertAlmostEqual(float(made.points("wall")[:, 0].min()), 100.0 - plane)

    def test_turning(self):
        for seconds in (600, 360, 33.3, 12, 1.5, 0.5, 2184, 1000, 4000):
            s = yard()
            s.add("cloud", box(9, 2, 9), translation=[20.0, 90.0, -7.0], extras={"turn": seconds})
            made = Made(s)
            zero, one, backward, x, y, z, last = struct.unpack(">hhI3fI", made.command("cloud", stage.TURN))
            with self.subTest(seconds=seconds):
                self.assertEqual((zero, one, backward, x, z, last), (0, 0, 0, 0.0, 0.0, 0))
                self.assertEqual(turn_of(y), round(65536 / (30 * seconds)))
                self.assertEqual(made.place("cloud"), (20.0, 90.0, -7.0))
                np.testing.assert_allclose(made.middle("cloud"), 0.0, atol=1e-5)
                self.assertEqual(made.kind("cloud"), 1)

    def test_turning_the_other_way_and_about_other_axes(self):
        s = yard()
        s.add("wheel", box(9, 9, 1), translation=[0.0, 60.0, -200.0], extras={"turn": [0, 0, -8]})
        s.add("stone", box(4, 4, 4), translation=[0.0, 60.0, 200.0], extras={"turn": [6, 9, 0]})
        made = Made(s)
        _, _, backward, x, y, z, _ = struct.unpack(">hhI3fI", made.command("wheel", stage.TURN))
        self.assertEqual((backward, x, y, turn_of(z)), (1, 0.0, 0.0, 273))
        _, _, backward, x, y, z, _ = struct.unpack(">hhI3fI", made.command("stone", stage.TURN))
        self.assertEqual((backward, turn_of(x), turn_of(y), z), (0, 364, 243, 0.0))
        self.assertEqual({name: words for name, _, words in made.report["pieces"]},
                         {"court": [], "wheel": ["turns in 8 s"], "stone": ["turns in 6 s and 9 s"]})

    def test_a_turn_of_0(self):
        for none in (0, 0.0, [0, 0, 0]):
            s = yard()
            s.add("cloud", box(9, 2, 9), translation=[20.0, 90.0, -7.0], extras={"turn": none})
            made = Made(s)
            self.assertEqual([kind for kind, _ in made.commands("cloud")], [stage.MODEL])
            self.assertEqual(made.report["pieces"][1], ("cloud", 12, []))

    def test_what_a_piece_turns_about(self):
        """The origin of the first of its objects that says so."""
        s = yard()
        for k, x in enumerate((20.0, 45.0, 70.0)):
            s.add(f"vane{k}", box(9, 9, 1), translation=[x, 90.0, -7.0], extras={"piece": "mill", "turn": 60})
        made = Made(s)
        self.assertEqual(made.place("mill"), (20.0, 90.0, -7.0))
        np.testing.assert_allclose(made.middle("mill"), (25.0, 0.0, 0.0), atol=1e-5)

    def test_bobbing(self):
        """The game writes the height each frame, so the model holds the piece's own."""
        s = yard()
        s.add("lantern", box(2, 3, 2), translation=[20.0, 50.0, -130.0], extras={"bob": [3, 8]})
        made = Made(s)
        _, _, far, step, a, b = struct.unpack(">hhffII", made.command("lantern", stage.BOB))
        self.assertEqual((far, step, a, b), (3.0, 1.5, 0, 0))
        self.assertEqual(made.place("lantern")[1], 0.0)
        np.testing.assert_allclose(made.middle("lantern") + made.place("lantern"), (20, 50, -130), atol=1e-4)
        self.assertEqual(made.report["pieces"][1][2], ["goes 3 up and down in 8 s"])

    def test_bobbing_downward_first(self):
        s = yard()
        s.add("lantern", box(2, 3, 2), translation=[20.0, 50.0, -130.0], extras={"bob": [-3, 8]})
        made = Made(s)
        self.assertEqual(struct.unpack_from(">ff", made.command("lantern", stage.BOB), 4), (-3.0, 1.5))
        self.assertEqual(made.report["pieces"][1][2], ["goes 3 up and down in 8 s"])

    def test_bobbing_and_turning(self):
        """It turns about its own middle, and its height is still the model's."""
        s = yard()
        s.add("lantern", box(2, 3, 2), translation=[20.0, 50.0, -130.0], extras={"bob": [3, 8], "turn": 90})
        made = Made(s)
        self.assertEqual([kind for kind, _ in made.commands("lantern")], [stage.MODEL, stage.TURN, stage.BOB])
        self.assertEqual(made.place("lantern"), (20.0, 0.0, -130.0))
        np.testing.assert_allclose(made.middle("lantern"), (0, 50, 0), atol=1e-4)

    def test_a_picture_that_runs(self):
        s = yard()
        m = s.material("water", texture=s.picture("water", np.full((16, 16, 4), 255, np.uint8)))
        s.add("stream", quad(-20, -140, 20, -130), material=m, uv=[(0, 0), (0, 2), (2, 2), (2, 0)],
              extras={"sky": 1, "scroll": [1.0, -0.5]})
        made = Made(s)
        self.assertEqual(struct.unpack(">hHhh", made.command("stream", stage.SCROLL)), (0, 2, -9, -4))
        self.assertIsNotNone(nodes_of(made.record("stream"))[2].model)
        words = made.report["pieces"][1][2]
        self.assertEqual(words, ["unlit", "its picture runs 1.05 across and -0.47 up a second"])
        s.add("bank", quad(-20, -150, 20, -140), extras={"piece": "stream"})
        with self.assertRaisesRegex(room.RoomError, "stream: a picture that runs is the only one"):
            Made(s)

    def stream(self, mesh, uv, scroll):
        s = yard()
        s.add("stream", mesh, material=s.material("water", texture=s.picture("water", shade(90))), uv=uv,
              translation=[0.0, 0.0, -140.0], extras={"sky": 1, "scroll": scroll})
        return Made(s)

    def test_a_picture_that_runs_over_much(self):
        """The game moves what one node draws first, and no more of it."""
        made = self.stream(*tiles(4700), [1, 0])
        drawn = [k for k, n in enumerate(nodes_of(made.record("stream"))) if n.model]
        self.assertEqual(drawn, [2, 3])
        moves = [struct.unpack(">hHhh", payload) for kind, payload in made.commands("stream") if kind == stage.SCROLL]
        self.assertEqual(moves, [(0, node, -9, 0) for node in drawn])
        across = [(x, y) for y in range(57) for x in range(57)]
        one = ([(x, 0, y) for x, y in across],
               [t for x, y in across if x < 56 and y < 56 for a in (57 * y + x,) for t in
                ((a, a + 57, a + 58), (a, a + 58, a + 1))])
        with self.assertRaisesRegex(room.RoomError, "stream: 6272 triangles, and a picture that runs lies on 6,000"):
            self.stream(one, [(x / 56, y / 56) for x, y in across], [1, 0])

    def test_how_often_a_picture_that_runs_repeats(self):
        """The game counts its steps in 16 bits, and brings back all corners once one has gone two
        pictures too far."""
        mesh = quad(-20, 0, 20, 10)
        for across, up, scroll, fits in ((127, 1, [1, 0], True), (128, 1, [1, 0], False), (128, 1, [0, 1], True),
                                         (1, 127, [0, 1], True), (1, 128, [0, 1], False), (1, 128, [1, 1], False)):
            uv = [((u - 0.5) * across, (v - 0.5) * up) for u, v in SQUARE]
            with self.subTest(across=across, up=up, scroll=scroll):
                if fits:
                    self.assertIsNotNone(self.stream(mesh, uv, scroll).command("stream", stage.SCROLL))
                else:
                    with self.assertRaisesRegex(room.RoomError, "a picture that runs repeats 127 times at most"):
                        self.stream(mesh, uv, scroll)

    def test_how_fast_a_picture_runs(self):
        mesh = quad(-20, 0, 20, 10)
        self.assertEqual(struct.unpack(">hHhh", self.stream(mesh, SQUARE, [15, -15]).command("stream", stage.SCROLL)),
                         (0, 2, -128, -128))
        for scroll in ([0.01, 0], [0, 15.1], [-4000, 0]):
            with self.subTest(scroll=scroll), \
                    self.assertRaisesRegex(room.RoomError, "a picture that runs takes 0.12 to 15 of itself a second"):
                self.stream(mesh, SQUARE, scroll)

    def test_errors(self):
        nan, endless = float("nan"), float("inf")
        for why, extras in (("`side` is one of", {"side": "up"}),
                            ("`side` is one of", {"side": ["east"]}),
                            ("`side` is one of", {"side": {"east": 1}}),
                            ("`piece` takes a name", {"piece": " "}),
                            ("`sky` is 1, or 0 for none, not 2", {"sky": 2}),
                            ("`sky` is 1, or 0 for none, not nan", {"sky": nan}),
                            ("`sky` is 1, or 0 for none", {"sky": [0]}),
                            ("thing: the property sky = 'yes' is not a number", {"sky": "yes"}),
                            ("thing: the property turn = 'slow' is not a number", {"turn": "slow"}),
                            ("thing: the property plane = 'far' is not a number", {"side": "east", "plane": "far"}),
                            ("thing: the property bob holds 'a', which", {"bob": {"a": 1}}),
                            ("`turn` takes one number, or three", {"turn": [1, 2]}),
                            ("`turn` cannot be nan", {"turn": nan}),
                            ("`turn` cannot be 5, inf, 5", {"turn": [5, endless, 5]}),
                            ("`plane` takes 1 number", {"side": "east", "plane": [1, 2]}),
                            ("`plane` cannot be nan", {"side": "east", "plane": nan}),
                            ("`bob` takes 2 numbers", {"bob": 3}),
                            ("`bob` takes how far", {"bob": [3, 0]}),
                            ("`bob` takes how far", {"bob": [3, 0.05]}),
                            ("`bob` cannot be 1e\\+39, 4", {"bob": [1e39, 4]}),
                            ("the slowest turn the game has takes 2185 seconds", {"turn": 5000}),
                            ("one way about one axis", {"turn": [5, -5, 0]}),
                            ("`scroll` runs a picture, and it has none", {"scroll": [1, 0]}),
                            ("`scroll` cannot be nan, 0", {"scroll": [nan, 0]}),
                            ("cannot move", {"side": "east", "turn": 60}),
                            ("cannot move", {"side": "east", "bob": [1, 1]}),
                            ("turns about y alone", {"bob": [1, 1], "turn": [0, 5, 5]}),
                            ("a `plane` goes with a `side`", {"plane": 120}),
                            ("`plane` is how far out to its side the wall stands, so it cannot be -5",
                             {"side": "west", "plane": -5}),
                            ("its `side` is top and it stands 9 out to there, so the camera would see it from 48 of "
                             "337 places. Give it the `side` that it is on$", {"side": "top", "plane": 9}),
                            ("its `side` is west and it stands -131 out to there, .* Give it the `side` that it is "
                             "on. If that is it, .* say by `plane` how far out", {"side": "west"}),
                            ("is of the court, which stays as it is", {"piece": "court", "side": "east"})):
            s = yard()
            s.add("thing", box(), translation=[130.0, 5.0, 0.0], extras=extras)
            with self.subTest(extras=extras), self.assertRaisesRegex(room.RoomError, why):
                Made(s)

    def test_a_thing_that_is_nothing(self):
        """Loose edges alone, or scaled flat."""
        for why, node in (("thing has nothing to draw", {"mode": 1}), ("scale is 0", {"scale": [1.0, 0.0, 1.0]})):
            for side in ({"side": "east"}, {"sky": 1}):
                s = yard()
                s.add("thing", box(), extras=side, **node)
                with self.subTest(why=why, side=side), self.assertRaisesRegex(room.RoomError, why):
                    Made(s)

    def test_a_number_as_blender_keeps_it(self):
        for value, number in ((60, 60.0), (60.5, 60.5), (True, 1.0), ("60", 60.0), ([60.0], 60.0), ("far", None),
                              ([], None), ({"a": 1}, None), (None, None), (float("nan"), None), ("inf", None)):
            with self.subTest(value=value):
                self.assertEqual(stage_names.number(value), number)

    def test_a_property_that_says_nothing(self):
        for why, extras, inside in (("a property `Side` says nothing here. Is `side` meant?", {"Side": "east"}, {}),
                                    ("a property `turns` says nothing here. Is `turn` meant?", {"turns": 9}, {}),
                                    ("the property `side` is on its mesh, where it", {}, {"side": "east"}),
                                    (None, {"made_by": "hand", "detail": 4}, {"made_by": "hand"})):
            s = yard()
            s.add("thing", box(), extras=extras)
            s.j["meshes"][-1]["extras"] = inside
            notes = Made(s).report["notes"]
            with self.subTest(extras=extras, inside=inside):
                self.assertEqual(len(notes), why is not None, notes)
                self.assertTrue(why is None or notes[0].startswith(f"thing: {why}"), notes)

    def test_two_that_say_different_things(self):
        s = yard()
        for k, seconds in enumerate((60, 60, 90)):
            s.add(f"cloud{k}", box(), translation=[9.0 * k, 90.0, 0.0], extras={"piece": "clouds", "turn": seconds})
        with self.assertRaisesRegex(room.RoomError, "cloud2 and cloud0 are of the piece clouds"):
            Made(s)

    def test_a_scene_that_is_none(self):
        s = Maker()
        s.add("sky", box(300, 300, 300), extras={"sky": 1})
        with self.assertRaisesRegex(room.RoomError, "no floor"):
            Made(s)
        with self.assertRaisesRegex(room.RoomError, "not a binary glTF"):
            stage.build(b"nothing", 200)
        s = yard()
        s.j["scene"] = 3
        with self.assertRaisesRegex(room.RoomError, "the file shows its scene 3, and has 1"):
            Made(s)

    def test_only_a_sky_may_be_very_wide(self):
        """The port can take what is drawn 1,000 units wide and more for the sky."""
        s = yard()
        s.add("dome", box(2000, 2000, 2000), extras={"sky": 1})
        self.assertGreater(max(n.model.radius for n in nodes_of(Made(s).record("dome")) if n.model), 2000)
        with self.assertRaisesRegex(room.RoomError, "piece 0: .* a radius of 1697.06: from 1000 it can be taken for"):
            Made(yard(1200.0))

    def test_a_number_the_game_knows(self):
        """Such as 2 for the camera, 62 and 73 for the walls, 110 for how it is drawn and 149 for its moving parts."""
        for number in (2, 62, 73, 110, 149):
            notes = Made(yard(), number).report["notes"]
            self.assertEqual(len(notes), 1, number)
            self.assertIn(f"the game's own code treats stage {number} in a way of its own", notes[0])
        for number in (0, 76, 200, 255):
            self.assertEqual(Made(yard(), number).report["notes"], [])

    def test_which_walls_fade(self):
        """The port fades those of a mod's stage alone, whose numbers begin where its own code says."""
        with open(os.path.join(ROOT, "src", "game", "include", "battle_stage.h"), encoding="utf-8") as f:
            first = int(re.search(r"#define SKIES_FIRST_MOD_STAGE (\d+)", f.read())[1])
        for number, walls, fine in ((first, True, True), (first - 10, False, True), (first - 10, True, False)):
            s = yard()
            if walls:
                s.add(*wall("wall", 130.0)[:2], extras={"side": "east"})
            notes = Made(s, number).report["notes"]
            with self.subTest(number=number, walls=walls):
                self.assertEqual(len(notes), not fine, notes)
                self.assertTrue(fine or "do not fade" in notes[0], notes)


# --- the light and the board --------------------------------------------------------------------------------


class Light(unittest.TestCase):
    def light(self, made):
        lights = made.command("court", stage.LIGHTS)
        return [np.array(struct.unpack_from(">3f", lights, at)) for at in (0x0C, 0x30, 0x3C)]

    def test_by_itself(self):
        """Whatever its colours are, a level floor gets the whole of the scene's own light."""
        way, colour, ambient = self.light(Made(yard()))
        self.assertAlmostEqual(float(np.linalg.norm(way)), 1.0, places=6)
        np.testing.assert_allclose(ambient + colour * -way[1], 1.0, atol=1e-6)

    def test_an_arrow(self):
        """By itself, and half turned by what it hangs under."""
        for own, above in ((120, 0), (50, 70)):
            s = yard()
            frame = s.add("frame", rotation=about_x(above))
            s.add("light", parent=frame, rotation=about_x(own), extras={"ambient": [0.5, 0.625, 0.75]})
            made = Made(s)
            way, colour, ambient = self.light(made)
            with self.subTest(own=own):
                np.testing.assert_allclose(way, (0, -0.5, math.sqrt(0.75)), atol=1e-6)
                np.testing.assert_allclose(ambient, (0.5, 0.625, 0.75), atol=1e-6)
                np.testing.assert_allclose(colour, (1.0, 0.75, 0.5), atol=1e-6)
                self.assertEqual(made.report["notes"], [])

    def test_a_low_light(self):
        """The game cuts the light's colour at 1, so one that is low cannot show the whole of the court."""
        s = yard()
        s.add("light", rotation=about_x(180 - 70), extras={"ambient": [0.5, 0.25, 0.75]})
        made = Made(s)
        np.testing.assert_allclose(self.light(made)[1], (1.0, 1.0, 0.25 / math.cos(math.radians(70))), atol=1e-6)
        self.assertEqual(made.report["notes"],
                         ["the light shows the court at 0.84, 0.59, 1.00 of its red, green and blue"])
        s = yard()
        s.add("light", rotation=about_x(180 - 84))      # 6 degrees above the horizon
        self.assertEqual(len(Made(s).report["notes"]), 1)
        s = yard()
        s.add("light", rotation=about_x(180 - 85))
        with self.assertRaisesRegex(room.RoomError, "does not fall from above"):
            Made(s)

    def test_a_colour_of_its_own(self):
        s = yard()
        s.add("light", rotation=UP, extras={"ambient": [0.5, 0.5, 0.5], "colour": [0.5, 0.25, 0.0]})
        made = Made(s)
        np.testing.assert_allclose(self.light(made)[1], (0.5, 0.25, 0.0), atol=1e-6)
        self.assertEqual(made.report["notes"],
                         ["the light shows the court at 1.00, 0.75, 0.50 of its red, green and blue"])
        s = yard()
        s.add("light", rotation=UP, extras={"ambient": [0.5, 0.5, 0.5], "colour": [0.5, 0.49, 0.45]})
        self.assertEqual(Made(s).report["notes"],
                         ["the light shows the court at 1.00, 0.99, 0.95 of its red, green and blue"])

    def test_blenders_own_lamp(self):
        """A new file of Blender's has a lamp named Light, which some exports write as a node."""
        lamp = {"extensions": {"KHR_lights_punctual": {"light": 0}}}
        for above in (True, False):
            s = yard()
            if above:
                s.add("Light", rotation=about_x(90), **lamp)
            else:
                s.add("Light_Orientation", parent=s.add("Light", rotation=about_x(90)), **lamp)
            s.add("Light.001", rotation=UP)
            with self.subTest(above=above):
                made = Made(s)
                np.testing.assert_allclose(self.light(made)[0], (0, -1, 0), atol=1e-6)
                self.assertEqual(made.report["notes"], [])
            s = yard()
            s.add("Light", rotation=about_x(90), extras={"ambient": [0.1, 0.1, 0.1]}, **lamp)
            made = Made(s)
            np.testing.assert_allclose(self.light(made)[2], 0.45, atol=1e-6)
            self.assertEqual(len(made.report["notes"]), 1)
            self.assertIn("Light: it is a lamp, and lamps are for a bake", made.report["notes"][0])

    def test_what_is_no_light(self):
        """A name that only begins as it does."""
        s = yard()
        for name in ("lighthouse", "light tower"):
            s.add("lantern", box(5, 5, 5), parent=s.add(name, translation=[0.0, 90.0, -300.0]))
        s.add("light", box(5, 5, 5), translation=[0.0, 90.0, -300.0])       # and a mesh of that name
        made = Made(s)
        way, _, ambient = self.light(made)
        np.testing.assert_allclose((way, ambient), self.light(Made(yard()))[::2], atol=1e-6)
        self.assertEqual(len(drawn_faces(made.record("court"))), 2 + 3 * 12)

    def test_errors(self):
        nan = float("nan")
        for why, turn, extras in (("does not fall from above", 0, {}),
                                  ("0 to 1", 180, {"ambient": [2, 1, 1]}),
                                  ("0 to 1", 180, {"ambient": [0.5, 0.5, -0.1]}),
                                  ("0 to 1", 180, {"colour": [-1, 0, 0]}),
                                  ("0 to 1", 180, {"colour": [0, 0, 1.5]}),
                                  ("`ambient` cannot be nan", 180, {"ambient": [nan, 1, 1]}),
                                  ("`colour` cannot be inf", 180, {"colour": [float("inf"), 1, 1]}),
                                  ("takes 3 numbers", 180, {"ambient": 1})):
            s = yard()
            s.add("light", rotation=about_x(turn), extras=extras)
            with self.subTest(why=why, extras=extras), self.assertRaisesRegex(room.RoomError, why):
                Made(s)
        s = yard()
        s.add("light", rotation=UP, scale=[0.0, 0.0, 0.0])
        with self.assertRaisesRegex(room.RoomError, "its scale is 0, so its arrow points nowhere"):
            Made(s)
        s = yard()
        s.add("light", rotation=UP)
        s.add("light.001", rotation=UP)
        with self.assertRaisesRegex(room.RoomError, "one light"):
            Made(s)


class Board(unittest.TestCase):
    def cells(self, made):
        """{(column, row)} of the cells nobody can stand on; cell n lies about 15 n - 75."""
        return {(k % 9 + 1, k // 9 + 1) for k, b in enumerate(made.board()) if b}

    def test_blocked_cells(self):
        s = yard()
        s.add("blocked", box(7, 10, 7), translation=[0.0, 5.0, 0.0])                # cell 5, 5
        pillars = s.add("blocked pillars")
        s.add("left", box(10, 10, 10), parent=pillars, translation=[-60.0, 5.0, -60.0])     # about cell 1, 1
        s.add("right", box(16, 10, 1), parent=pillars, translation=[45.0, 5.0, 0.0])        # cells 7 to 9 of row 5
        made = Made(s)
        self.assertEqual(self.cells(made), {(5, 5), (1, 1), (7, 5), (8, 5), (9, 5)})
        self.assertEqual(made.names, ["court"])
        self.assertEqual(len(drawn_faces(made.record("court"))), 2)
        self.assertEqual(made.report["notes"], [])

    def test_what_blocks(self):
        for name, blocks in (("blocked", True), ("Blocked.002", True), ("blocked3", True), ("blocked_gate", True),
                             ("blocked-in", True), ("blockedges", False), ("unblocked", False)):
            s = yard()
            s.add(name, box(5, 0.1, 5))
            made = Made(s)
            with self.subTest(name=name):
                self.assertEqual(self.cells(made), {(5, 5)} if blocks else set())
                self.assertEqual(len(drawn_faces(made.record("court"))), 2 if blocks else 14)

    def test_a_box_that_blocks_nothing(self):
        """What is there to be seen, and is named as if it were not."""
        s = yard()
        s.add("blocked_gate", box(20, 30, 2), translation=[0.0, 30.0, -122.0])
        s.add("blocked", box(5, 5, 5))
        made = Made(s)
        self.assertEqual(self.cells(made), {(5, 5)})
        self.assertEqual(len(made.report["notes"]), 1)
        self.assertIn("blocked_gate: it is over the middle of no cell of the board", made.report["notes"][0])
        s = yard()
        s.add("blocked", box(5, 5, 5), mode=1)
        with self.assertRaisesRegex(room.RoomError, "blocked: it has no faces, so it blocks nothing"):
            Made(s)

    def test_where_the_fighters_begin(self):
        for x, z in ((-15, 45), (15, 45), (-30, 30), (30, 30), (0, -45), (-30, -30), (30, -30), (-30, -45), (30, -45),
                     (0, -30), (-45, -30), (45, -30)):
            s = yard()
            s.add("blocked", box(5, 5, 5), translation=[float(x), 0.0, float(z)])
            with self.subTest(x=x, z=z), self.assertRaisesRegex(room.RoomError, "fighters begin on blocked cells"):
                Made(s)

    def test_no_place_for_a_large_body(self):
        """The game looks for one at random, and does not give up."""
        for whose, rows in (("enemies'", (1, 4)), ("party's", (9, 6))):
            s = yard()
            for row in rows:
                s.add(f"blocked {row}", box(70, 5, 3), translation=[0.0, 0.0, 15.0 * row - 75.0])
            made = Made(s)
            with self.subTest(whose=whose):
                self.assertEqual(self.cells(made), {(c, r) for c in range(1, 10) for r in rows})
                self.assertEqual(len(made.report["notes"]), 1)
                self.assertIn(f"the {whose} side of the board has no free place", made.report["notes"][0])
            for row in rows:        # one alone leaves three rows free, before it or behind it
                s = yard()
                s.add("blocked", box(70, 5, 3), translation=[0.0, 0.0, 15.0 * row - 75.0])
                self.assertEqual(Made(s).report["notes"], [], (whose, row))


# --- what the camera sees ------------------------------------------------------------------------------------


def through(eye, mark, face):
    """Whether the line from an eye to a mark goes through a face from its front, by the sides of the
    line that the face's edges pass on (stage.hidden goes by how far along them it meets it)."""
    def volume(p, q, r, s):
        (a, b, c), (d, e, f), (g, h, i) = ([m - n for m, n in zip(v, p)] for v in (q, r, s))
        return a * (e * i - f * h) - b * (d * i - f * g) + c * (d * h - e * g)

    a, b, c = face
    if volume(a, b, c, eye) <= 0 or volume(a, b, c, mark) >= 0:
        return False
    round_it = [volume(eye, mark, p, q) for p, q in ((a, b), (b, c), (c, a))]
    return min(round_it) >= 0 or max(round_it) <= 0


MARKS = [(x, 10.0, z) for x in (-45.0, -15.0, 15.0, 45.0) for z in (-45.0, -15.0, 15.0, 45.0)]


def overview():
    """Where the camera that shows the whole fight is asked: 105 to 150 out, as high as that, 20 high
    and between."""
    return [(far * math.sin(math.pi * k / 32), up, far * math.cos(math.pi * k / 32))
            for far in (105.0, 120.0, 135.0, 150.0) for up in (far, far / 2 + 10, 20.0) for k in range(64)]


class Camera(unittest.TestCase):
    def test_what_a_face_hides(self):
        rng = np.random.default_rng(5)
        faces = rng.uniform((-140, 0, -140), (140, 140, 140), (40, 1, 3)) + rng.uniform(-60, 60, (40, 3, 3))
        eyes = np.array(overview())[rng.choice(768, 30, replace=False)]
        lines, hidden = 0, []
        for eye, (which, much) in zip(eyes, stage.hidden(eyes, faces)):
            cut = [[through(eye.tolist(), mark, face) for face in faces.tolist()] for mark in MARKS]
            self.assertEqual(which.tolist(), np.any(cut, 0).tolist())
            self.assertEqual(much, np.any(cut, 1).sum() >= 4)
            lines += np.sum(cut)
            hidden.append(much)
        self.assertGreater(lines, 100)
        self.assertEqual(set(hidden), {True, False})

    def notes(self, *things, number=200):
        s = yard()
        glass = s.material("glass", texture=s.picture("glass", shade(90, clear=True)), mode="BLEND")
        for name, mesh, turn, extras in things:
            see = {"material": glass, "uv": SQUARE} if name.startswith("glass") else {}
            s.add(name, mesh, rotation=about_y(turn), extras=extras, **see)
        return Made(s, number).report["notes"]

    def test_what_is_in_the_way(self):
        inward = panel(100.0, 0.0, 90.0)[0], [(0, 2, 1), (0, 3, 2)]
        for name, mesh, extras, hides in (("near", panel(100.0, 0.0, 90.0), {}, True),
                                          ("one that shows its back", inward, {}, False),
                                          ("one that steps aside", panel(100.0, 0.0, 90.0), {"side": "east"}, False),
                                          ("one that does so late", panel(100.0, 0.0, 90.0),
                                           {"side": "east", "plane": 145}, True),
                                          ("glass", panel(100.0, 0.0, 90.0), {}, False),
                                          ("far", panel(155.0, 0.0, 250.0), {}, False),
                                          ("low", panel(100.0, 0.0, 9.0), {}, False)):
            notes = self.notes((name, mesh, 0, extras))
            with self.subTest(name=name):
                self.assertEqual(len(notes), hides, notes)
                self.assertTrue(not hides or notes[0].startswith(f"{name}: in the way of the camera"), notes)

    def test_a_side_is_there_for_what_is_before_it(self):
        """Whichever it is: a thick one with a front on both sides is in nobody's way from its plane on."""
        for side, turn in (("east", 0), ("north", 90), ("west", 180), ("south", 270)):
            for extras, hides in (({"side": side}, False), ({}, True)):
                notes = self.notes(("wall", moved(box(2, 90, 80), 101.0), turn, extras))
                with self.subTest(side=side, extras=extras):
                    self.assertEqual(len(notes), hides, notes)
        lid = moved(box(80, 2, 80), 0.0, 90.0)
        self.assertEqual(len(self.notes(("lid", lid, 0, {}))), 1)
        self.assertEqual(self.notes(("lid", lid, 0, {"side": "top"})), [])

    def test_what_moves_is_told_no_side(self):
        for extras in ({"turn": 60}, {"bob": [2, 4]}):
            note, = self.notes(("near", panel(100.0, 0.0, 90.0), 0, extras))
            with self.subTest(extras=extras):
                self.assertTrue(note.endswith(" high. Put it 155 out"), note)

    def test_a_thin_post_and_a_row_of_them(self):
        """What hides the fight at fewer than one place in a hundred is let be."""
        post = panel(100.0, 0.0, 90.0, 2.0)
        self.assertEqual(self.notes(("post", post, 0, {})), [])
        note, = self.notes(*((f"post{k}", post, 45 * k, {}) for k in range(8)))
        self.assertRegex(note, "^post1, post3, post5 and more: in the way .* at 40 of 768 places")

    def test_at_how_many_places(self):
        """Those that the wall is there for, which has faded for one behind where it stands."""
        vertices, faces = panel(90.0, 0.0, 90.0)
        for plane in (104, 106, 200):
            count = sum(4 * sum(any(through(eye, mark, [vertices[v] for v in face]) for face in faces)
                                for mark in MARKS) >= len(MARKS)
                        for eye in overview() if eye[0] <= plane)
            note, = self.notes(("wall", (vertices, faces), 0, {"side": "east", "plane": plane}))
            with self.subTest(plane=plane):
                self.assertGreater(count, 0)
                self.assertEqual(note, f"wall: in the way of the camera that shows the whole fight at {count} of 768 "
                                 "places, as in the east, 105 out and 105 high, where the piece has not stepped "
                                 "aside. Put it 155 out")

    def test_where_it_is_in_the_way(self):
        for wind, turn in (("east", 0), ("north-east", 45), ("north", 90), ("north-west", 135), ("west", 180),
                           ("south-west", 225), ("south-east", 315)):
            note, = self.notes(("post", panel(100.0, 0.0, 60.0, 15.0), turn, {}))
            with self.subTest(wind=wind):
                self.assertIn(f"as in the {wind}, 105 out and 62 high. Put it 155 out, or give it a `side`", note)

    def test_what_is_most_in_the_way(self):
        things = [(name, panel(100.0 + 0.1 * k, 0.0, 90.0, half), 0, {})
                  for k, (name, half) in enumerate((("b", 40.0), ("d", 20.0), ("a", 30.0), ("c", 16.0)))]
        self.assertRegex(self.notes(*things)[0], "^b, a, d and more: in the way")
        self.assertRegex(self.notes(*things[:3])[0], "^b, a, d: in the way")

    def test_what_shows_only_its_back(self):
        """Blender's exporter alone turns nothing round, and stage_blend.py does."""
        vertices, faces = box(300, 300, 300)
        for turned, mesh, told in ((False, (vertices, faces), True), (True, (vertices, faces), False),
                                   (False, (vertices, [f[::-1] for f in faces]), False)):
            s = yard()
            s.add("dome", mesh, extras={"sky": 1})
            s.add("rock", box(4, 4, 4), translation=[100.0, 4.0, 0.0])      # one sees the fronts of its faces too
            notes = Made(s, turned=turned).report["notes"]
            with self.subTest(turned=turned, told=told):
                self.assertEqual(len(notes), told, notes)
                self.assertTrue(not told or notes[0].startswith("dome: the camera sees only the backs"), notes)

    def test_which_way_see_through_faces_look(self):
        """The game draws those that are turned away from the camera before the others, whatever is behind
        them, so the ones that never face it are turned round."""
        for name, x, extras, looks in (("glass in the middle", 0.0, {"piece": "glass"}, 1),
                                       ("glass far out", 300.0, {"sky": 1}, -1),
                                       ("glass far in the west", -300.0, {"sky": 1}, 1),
                                       ("glass that turns", 300.0, {"sky": 1, "turn": 60}, -1),
                                       ("glass that steps aside", 100.0, {"side": "east"}, -1),
                                       ("a wall far out", 300.0, {"sky": 1}, 1)):
            s = yard()
            see = {"mode": "BLEND"} if name.startswith("glass") else {}
            m = s.material("m", texture=s.picture("p", shade(90, clear=True)), **see)
            s.add(name, panel(0.0, 0.0, 90.0), material=m, uv=SQUARE, translation=[x, 0.0, 0.0], extras=extras)
            made = Made(s)
            with self.subTest(name=name):
                ways = {tuple(np.sign(np.round(normal_of(f), 6))) for f in drawn_faces(made.record(made.names[1]))}
                self.assertEqual(ways, {(looks, 0, 0)})


# --- the check -----------------------------------------------------------------------------------------------


def repack(members):
    return nw.archive([(k, m + bytes(-len(m) % 32)) for k, m in enumerate(members)])


class Check(unittest.TestCase):
    """Every rule of stage.faults, by a file that breaks it."""

    def setUp(self):
        s = yard()
        name, mesh, _ = wall("wall", 130.0)
        s.add(name, mesh, extras={"side": "east"})
        self.made = Made(s)
        self.models, self.entries = stage.members(self.made.sml), stage.members(self.made.sst)

    def wrong(self, why, models=None, entries=None):
        found = stage.faults(repack(models or self.models), repack(entries or self.entries))
        self.assertTrue(any(why in fault for fault in found), f"{why}: {found}")

    def changed(self, k, at, form, *values):
        """The entries with some bytes of entry k's payloads changed."""
        entry = bytearray(self.entries[k])
        struct.pack_into(form, entry, 4 + 16 * (struct.unpack_from(">I", entry)[0] + 1) + at, *values)
        return [bytes(entry) if n == k else e for n, e in enumerate(self.entries)]

    def test_as_built(self):
        self.assertEqual(stage.faults(repack(self.models), repack(self.entries)), [])

    def test_archives(self):
        sml, sst = self.made.sml, self.made.sst
        self.assertEqual(stage.faults(b"", sst), ["the file is cut short"])
        self.assertEqual(stage.faults(sml, b"\0" * 64), ["it is no battle archive"])
        self.assertIn("entry 1 is at", stage.faults(sml[:-64], sst)[0])
        swapped = bytearray(sst)
        swapped[8:24], swapped[24:40] = sst[24:40], sst[8:24]
        self.assertEqual(stage.faults(sml, bytes(swapped)), ["entry 0 has the key 1"])
        self.wrong("2 models and commands for 1", entries=self.entries[:1])
        # A member that begins where no word can be read
        moved = bytearray(sst)
        at, size = struct.unpack_from(">II", sst, 8 + 16 + 4)
        struct.pack_into(">II", moved, 8 + 16 + 4, at + 4, size - 4)
        self.assertRegex(stage.faults(sml, bytes(moved))[0], "entry 1 is at")

    def test_commands(self):
        entry = self.entries[1]
        for why, broken in (("a command of type 5, which there is not", entry[:4] + b"\0\5" + entry[6:]),
                            ("has no end", entry[:20] + b"\0\0" + entry[22:]),
                            ("it has 0 commands", bytes(4) + entry[4:])):
            self.wrong(why, entries=[self.entries[0], broken])
        self.wrong("run past its end", entries=[self.entries[0], entry[:64]])
        self.wrong("is to show the model", entries=[self.entries[0], entry[:4] + b"\0\3" + entry[6:]])
        self.wrong("an object of type 21", entries=self.changed(1, 0x18, ">h", 21))
        self.wrong("type 7 and no motion", entries=self.changed(1, 0x18, ">h", 7))
        show = (stage.MODEL, stage.model_record(1))
        for why, items in (("is to show the model", [show, show]),
                           ("a command for another record", [show, (stage.TURN, b"\0\1" + bytes(0x16))]),
                           ("a command for another record", [show, (stage.SCROLL, b"\0\1" + bytes(6))])):
            self.wrong(why, entries=[self.entries[0], stage.commands(items)])
        turning = stage.commands([show, (stage.TURN, bytes(0x18))])
        self.assertEqual(stage.faults(repack(self.models), repack([self.entries[0], turning])), [])

    def test_light_and_board(self):
        first = self.entries[0]
        two = struct.unpack_from(">I", first)[0]
        self.assertEqual(two, 2)
        without = struct.pack(">I", 1) + first[4:20] + first[36:52] + first[52:52 + 0x4C] + bytes(81)
        self.wrong("0 lists of lights", entries=[without, self.entries[1]])
        self.wrong("2 lists of lights", entries=[first, first])
        self.wrong("3 lists of lights", entries=[first, first, first])
        self.wrong("not one light and an end", entries=self.changed(0, 0x4C, ">B", 2))
        self.wrong("not one light and an end", entries=self.changed(0, 0x4C + 2, ">h", 1))
        self.wrong("not one light and an end", entries=self.changed(0, 0x4C + 0x68, ">B", 0))
        board = 0x4C + 0xD0
        self.wrong("column 4, row 8, is blocked", entries=self.changed(0, board + 7 * 9 + 3, ">B", 1))
        end = 4 + 16 * 3 + board
        self.assertEqual(stage.faults(repack(self.models), nw.archive([(0, first[:end + 76]), (1, self.entries[1])])),
                         ["the board is missing"])

    def test_models(self):
        file = ninja.ModelFile(self.models[1])
        self.assertEqual(len(file.records), 1)
        tree = nw.njcm([nw.WNode(0, (0, 0, 0), (0, 0, 0), (1, 1, 1))])
        bare = mld_write.Record("bare", 0, params=room.PARAMS, models=[mld_write.Model(tree, nw.njtl([]))],
                                textures=[])
        self.wrong("2 records", models=[self.models[0], mld_write.write([bare, bare], [])])
        self.wrong("does not hang on a root and a child", models=[self.models[0], mld_write.write([bare], [])])
        none = mld_write.Record("none", 0, params=room.PARAMS)
        self.wrong("piece 1: no model", models=[self.models[0], mld_write.write([none], [])])
        self.wrong("piece 1:", models=[self.models[0], self.models[1][:0x40]])
        for kind in range(1, 21):           # of battle_stage_object_create: which of its drawers light a piece
            lit = kind not in (6, 8, 9, 10, 11, 12, 14, 16)
            entries = self.changed(1, 0x18, ">h", kind)
            why = "corners have no normals" if lit else "corners of kind 0x23"
            with self.subTest(kind=kind):
                self.wrong(why, entries=entries, models=[self.models[0], self.unlit()] if lit else self.models)
                for fault in stage.faults(repack([self.models[0], self.models[1] if lit else self.unlit()]),
                                          repack(entries)):
                    self.assertIn("no motion for it", fault)

    def unlit(self):
        s = yard()
        name, mesh, _ = wall("wall", 130.0)
        s.add(name, mesh, extras={"side": "east", "sky": 1})
        return stage.members(Made(s).sml)[1]

    def test_one_name_for_two_pictures(self):
        found = []
        for shade in (40, 200):
            s = Maker()
            picture = s.picture("p", np.full((8, 8, 4), shade, np.uint8) | np.uint8((0, 0, 0, 255)))
            m = s.material("m", texture=picture)
            s.add("floor", quad(-125, -125, 125, 125), material=m, uv=[(0, 0), (0, 1), (1, 1), (1, 0)])
            found.append(stage.members(Made(s).sml)[0])
        self.wrong("the picture s200_p is not the one", models=found, entries=self.changed(1, 0x18, ">h", 1))


# --- the command, and the stages that ship ----------------------------------------------------------------------


class Commands(unittest.TestCase):
    def run_stage(self, folder, scene, name, *more):
        path = os.path.join(folder, "scene.glb")
        with open(path, "wb") as f:
            f.write(scene)
        return subprocess.run([sys.executable, MODELS, "stage", path, "-o", os.path.join(folder, name), *more],
                              capture_output=True, text=True)

    def test_a_stage(self):
        s = yard()
        name, mesh, _ = wall("wall", 130.0)
        s.add(name, mesh, extras={"side": "east"})
        s.add("cloud", box(9, 2, 9), translation=[0.0, 90.0, 0.0], extras={"sky": 1, "turn": -600})
        with tempfile.TemporaryDirectory() as folder:
            done = self.run_stage(folder, s.data(), "s201.sml")
            self.assertEqual((done.returncode, done.stderr), (0, ""), done.stdout)
            with open(os.path.join(folder, "s201.sml"), "rb") as f, open(os.path.join(folder, "s201.sst"), "rb") as g:
                self.assertEqual(stage.faults(f.read(), g.read()), [])
        lines = done.stdout.splitlines()
        self.assertTrue(lines[0].startswith("s201: 16 triangles in "), lines[0])
        self.assertEqual(lines[1:], ["piece: court, 2 triangles", "piece: wall, 2 triangles, steps aside to the east",
                                     "piece: cloud, 12 triangles, unlit, turns in 546 s"])

    def test_a_new_folder_and_the_board(self):
        s = yard()
        s.add("blocked", box(16, 5, 3), translation=[-45.0, 0.0, 0.0])
        s.add("blocked.001", box(3, 5, 3), translation=[60.0, 0.0, 60.0])
        with tempfile.TemporaryDirectory() as folder:
            done = self.run_stage(folder, s.data(), "my_stage/files/battle/s201.sml")
            self.assertEqual((done.returncode, done.stderr), (0, ""), done.stdout)
            self.assertEqual(sorted(os.listdir(os.path.join(folder, "my_stage", "files", "battle"))),
                             ["s201.sml", "s201.sst"])
        self.assertEqual([line.strip() for line in done.stdout.splitlines()[2:]],
                         ["board: nobody can stand on the cells marked #, the north at the top",
                          *["." * 9] * 4, "###......", *["." * 9] * 3, "........#"])

    def test_a_scene_exported_by_hand(self):
        """Blender's own exporter turns nothing round, so a dome as it is drawn there shows nothing here."""
        s = yard()
        s.add("dome", box(300, 300, 300), extras={"sky": 1})
        with tempfile.TemporaryDirectory() as folder:
            done = self.run_stage(folder, s.data(), "s201.sml")
        self.assertIn("note: dome: the camera sees only the backs of its faces", done.stdout)

    def test_files_that_are_none(self):
        with tempfile.TemporaryDirectory() as folder:
            os.mkdir(os.path.join(folder, "folder.glb"))
            os.mkdir(os.path.join(folder, "s202.sml"))
            with open(os.path.join(folder, "scene.glb"), "wb") as f:
                f.write(yard().data())
            for scene, out in (("none.glb", "s201.sml"), ("folder.glb", "s201.sml"), ("scene.glb", "s202.sml"),
                               ("scene.glb", "scene.glb/s201.sml")):
                done = subprocess.run([sys.executable, MODELS, "stage", os.path.join(folder, scene), "-o",
                                       os.path.join(folder, out)], capture_output=True, text=True)
                with self.subTest(scene=scene, out=out):
                    self.assertEqual((done.returncode, len(done.stderr.splitlines())), (1, 1), done.stderr)
                    self.assertTrue(done.stderr.startswith("stage: "), done.stderr)

    def test_errors(self):
        with tempfile.TemporaryDirectory() as folder:
            for name, why, more in (("arena.sml", "s000.sml to s255.sml", ()),
                                    ("s256.sml", "s000.sml to s255.sml", ()),
                                    ("s200.sst", "s000.sml to s255.sml", ()),
                                    ("s200.sml", "need the .blend", ("--bake", "4"))):
                done = self.run_stage(folder, yard().data(), name, *more)
                self.assertEqual(done.returncode, 1, done.stdout)
                self.assertEqual(len(done.stderr.strip().splitlines()), 1, done.stderr)
                self.assertTrue(done.stderr.startswith("stage: "), done.stderr)
                self.assertIn(why, done.stderr)
            self.assertEqual(os.listdir(folder), ["scene.glb"])


class Bundled(unittest.TestCase):
    def test_every_stage_of_the_bundled_mods(self):
        """Those written whole. A stage patched onto the disc's (a .from, or a script) is not here."""
        found = glob.glob(os.path.join(ROOT, "assets", "mods", "*", "files", "battle", "s[0-9][0-9][0-9].sml"))
        self.assertIn("s200.sml", [os.path.basename(path) for path in found])       # the Twin Dragon Pagoda's
        for path in found:
            with self.subTest(path=os.path.relpath(path, ROOT)):
                with open(path, "rb") as f, open(path[:-4] + ".sst", "rb") as g:
                    self.assertEqual(stage.faults(f.read(), g.read()), [])


# --- Blender ----------------------------------------------------------------------------------------------------


# Blender's z is up and the game's y: (x, y, z) here is (x, z, -y) on the stage.
SCENE = """
import sys
import bpy

bpy.ops.wm.read_factory_settings(use_empty=True)


def thing(name, data, parent=None, **properties):
    ob = bpy.data.objects.new(name, data)
    bpy.context.scene.collection.objects.link(ob)
    ob.parent = parent
    for key, value in properties.items():
        ob[key] = value
    return ob


def mesh(name, points, *more, **properties):
    me = bpy.data.meshes.new(name)
    me.from_pydata(points, [], [tuple(range(len(points)))])
    return thing(name, me, *more, **properties)


def level(name, half, z, *more, at=(0, 0), **properties):
    corners = [(-half, -half), (half, -half), (half, half), (-half, half)]
    return mesh(name, [(x + at[0], y + at[1], z) for x, y in corners], *more, **properties)


def upright(name, a, b, height, *more, **properties):
    "Its front looks to the right of a walk from a to b."
    return mesh(name, [(*a, 0), (*b, 0), (*b, height), (*a, height)], *more, **properties)


level("floor", 125, 0.0)
north = upright("north", (-125, 125), (125, 125), 60, side="north")     # faces the middle
upright("sign", (-20, 126), (20, 126), 30, north)       # is of the north, whose outside nobody sees
upright("east", (125, -125), (125, 125), 60, side="east")       # drawn inside out: faces away from it
upright("west", (-125, 125), (-125, -125), 60, side="west")     # and so is this
upright("post", (-90, -20), (-90, -40), 5, piece="west")        # stands before it, and moves its plane to 90
upright("board", (-100, 40), (-100, 20), 5, piece="west")       # behind that plane, so seen from one side
upright("screen", (100, 60), (100, 80), 5, side="east", plane=[60.0])   # nor is this seen from behind
upright("paling", (40, -60), (40, -80), 5, side="east", plane=110)      # and this is, until it steps aside
thing("nothing", bpy.data.meshes.new("nothing"), north, side="north")
level("lid", 9, 200.0, at=(0, 60), side="top")                  # a ceiling that faces up
upright("banner", (-20, 90), (20, 90), 30)      # of the court, so the camera sees both its sides
upright("railing", (-20, -124), (20, -124), 5)  # both sides of this too, one from far out alone
level("table", 6, 8.0, at=(60, 0))              # and of this, whose underside only the lowest places see
upright("fence", (-60, -130), (60, -130), 9, side="south")      # its back shows; nobody sees it from behind
level("sky", 600, 300.0, sky="1")
level("haze", 100, 250.0, at=(300, 300), piece="sky")
level("blocked", 7, 20.0)                       # over the middle of the board, and no shadow under it
level("cover", 7, 25.0, thing("blocked things", None))          # nor under this
lamp = bpy.data.lights.new("lamp", "POINT")
lamp.energy = 60000.0
ob = bpy.data.objects.new("Light", lamp)        # as Blender names one: it is not the fighters' light
ob.location = (0, 0, 70)
ob["colour"] = (1.0, 1.0, 1.0)
bpy.context.scene.collection.objects.link(ob)
arrow = bpy.data.objects.new("light.001", None)
arrow.rotation_euler = (3.14159265, 0, 0)
arrow["ambient"] = (0.25, 0.5, 0.75)
bpy.context.scene.collection.objects.link(arrow)
bpy.ops.wm.save_as_mainfile(filepath=sys.argv[-1])
"""


@unittest.skipUnless(a_blender(), NO_BLENDER)
class Blender(unittest.TestCase):
    """One scene, made and exported with its light once."""

    @classmethod
    def setUpClass(cls):
        with tempfile.TemporaryDirectory() as folder:
            script, blend = os.path.join(folder, "scene.py"), os.path.join(folder, "scene.blend")
            with open(script, "w") as f:
                f.write(SCENE)
            room.run_blender(a_blender(), script, [blend])
            out = os.path.join(folder, "s200.sml")
            done = subprocess.run([sys.executable, MODELS, "stage", blend, "-o", out, "--blender", a_blender(),
                                   "--bake", "8"], capture_output=True, text=True)
            if done.returncode:
                raise AssertionError(done.stdout + done.stderr)
            with open(out, "rb") as f, open(out[:-4] + ".sst", "rb") as g:
                cls.files = [ninja.ModelFile(m) for m in stage.members(f.read())]
                cls.entries = stage.members(g.read())
        cls.said = done.stdout
        # {piece: its triangles}, in the order of the file
        cls.pieces = {name: int(n) for name, n in re.findall(r"^piece: (\w+), (\d+) triangles", cls.said, re.M)}

    def faces(self, piece):
        """(the ways its faces look, their middles), on the stage."""
        k = list(self.pieces).index(piece)
        faces = np.array(drawn_faces(self.files[k].records[0]))
        n = np.array([normal_of(f) for f in faces])
        show = stage._command_list(self.entries[k])[0][0][1]
        return np.round(n / np.linalg.norm(n, axis=1, keepdims=True), 4), \
            faces.mean(1) + struct.unpack_from(">3f", show, 0x1C)

    def test_pieces(self):
        self.assertEqual(list(self.pieces), ["court", "east", "fence", "lid", "north", "paling", "screen", "west",
                                             "sky"])
        lamp, banner = re.findall("^note: (.*)", self.said, re.M)
        self.assertTrue(lamp.startswith("Light: it is a lamp"), lamp)
        self.assertTrue(banner.startswith("banner: in the way of the camera"), banner)

    def test_every_side_faces_the_fighters(self):
        """And so does all that is of its piece, whatever says so."""
        for piece, into in (("north", (0, 0, 1)), ("east", (-1, 0, 0)), ("west", (1, 0, 0)), ("fence", (0, 0, -1)),
                            ("lid", (0, -1, 0)), ("screen", (-1, 0, 0)), ("sky", (0, -1, 0))):
            with self.subTest(piece=piece):
                self.assertEqual({tuple(way) for way in self.faces(piece)[0]}, {into})
        turned = re.search("^sides: faces turned round, whose back is what shows: (.*)", self.said, re.M)[1]
        self.assertEqual({part.split()[0] for part in turned.split(", ")},
                         {"east", "west", "post", "board", "lid", "screen", "fence", "sky", "haze"})

    def test_what_the_camera_goes_round_has_two_sides(self):
        ways, middles = self.faces("court")
        for name, where, axis in (("banner", (0, 15, -90), 2), ("railing", (0, 2, 124), 2), ("table", (60, 8, 0), 1)):
            near = np.abs(middles - where).max(1) < 25
            with self.subTest(name=name):
                self.assertEqual({way[axis] for way in ways[near & (middles[:, 1] > 0.1)]}, {1.0, -1.0})
        both = re.search("^sides: faces drawn on both sides: (.*)", self.said, re.M)[1]
        self.assertEqual({part.split()[0] for part in both.split(", ")}, {"banner", "railing", "table", "paling"})
        self.assertEqual({tuple(way) for way in self.faces("paling")[0]}, {(1, 0, 0), (-1, 0, 0)})

    def test_long_edges_are_cut_but_the_skys(self):
        """To 16 units, when nothing else is said."""
        self.assertEqual(self.pieces["sky"], 4)
        self.assertEqual(self.pieces["east"], 2 * 16 * 4)

    def test_light(self):
        """The middle of the floor is the brightest of it, with nothing of the blocked box to shade it."""
        corners = [(np.array(v[0]), v[2] >> 16 & 255) for c in chunks_of(self.files[0].records[0]) for v in c.records
                   if v[0][1] < 0.1]
        near = [c for p, c in corners if np.linalg.norm(p) < 25]
        far = [c for p, c in corners if np.linalg.norm(p) > 150]
        self.assertTrue(near and far)
        self.assertGreater(min(near), max(far) + 30)

    def test_the_fighters_light(self):
        lights = dict(stage._command_list(self.entries[0])[0])[stage.LIGHTS]
        np.testing.assert_allclose(struct.unpack_from(">3f", lights, 0x0C), (0, -1, 0), atol=1e-6)
        np.testing.assert_allclose(struct.unpack_from(">3f", lights, 0x3C), (0.25, 0.5, 0.75), atol=1e-6)


if __name__ == "__main__":
    unittest.main()
