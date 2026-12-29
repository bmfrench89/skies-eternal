"""Tests of the room builder (room.py, mld_check.py, walk.py) on scenes and model files made
here (no disc data). What the port's own readers make of model files is tested in
tests/formats/mod_models_tests.c, and of floors in tests/formats/ground_tests.c.

The last tests run room_blend.py, and are skipped without a Blender: $BLENDER, `blender`
on the path, or a Python that has the bpy module. A change to room_blend.py wants them run with
the oldest and the newest Blender: 5.2 left out of a bake what 5.3 does not."""

import functools
import glob
import importlib.util
import io
import json
import math
import os
import random
import re
import shutil
import struct
import subprocess
import sys
import tempfile
import unittest
from collections import Counter, defaultdict, namedtuple
from contextlib import redirect_stderr, redirect_stdout
from types import SimpleNamespace
from unittest import mock

import numpy as np

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import gltf_export  # noqa: E402
import gltf_import  # noqa: E402
import ground  # noqa: E402
import gx_texture  # noqa: E402
import mld_check  # noqa: E402
import mld_write  # noqa: E402
import models  # noqa: E402
import ninja  # noqa: E402
import ninja_write as nw  # noqa: E402
import room  # noqa: E402
import room_names  # noqa: E402
import walk  # noqa: E402

MODELS = os.path.join(os.path.dirname(os.path.abspath(__file__)), "models.py")
ROOT = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", ".."))
# What the ones digit of a floor face's flags stands for. The game's own table is not here; in this one
# 2 is the wall, as in the game's, and 1 has one of a wall's two bits.
ONES = (0, 0x4000, 0x4800, 0x0400, 0x0800, 1, 2, 3, 4, 5)


# --- scenes ------------------------------------------------------------------------------------------


def quad(x0, z0, x1, z1, y=0.0):
    """(vertices, faces) of a level rectangle that faces up."""
    return [(x0, y, z0), (x0, y, z1), (x1, y, z1), (x1, y, z0)], [(0, 1, 2), (0, 2, 3)]


def together(*parts):
    vertices, faces = [], []
    for v, f in parts:
        faces += [tuple(i + len(vertices) for i in face) for face in f]
        vertices += v
    return vertices, faces


def box(x=1.0, y=1.0, z=1.0):
    """A closed box of 8 corners about the origin, its faces looking out."""
    v = [((x if k & 1 else -x), (y if k & 2 else -y), (z if k & 4 else -z)) for k in range(8)]
    f = []
    for a, b, c, d in ((0, 2, 3, 1), (4, 5, 7, 6), (0, 1, 5, 4), (2, 6, 7, 3), (0, 4, 6, 2), (1, 3, 7, 5)):
        f += [(a, b, c), (a, c, d)]
    return v, f


def flat_shaded(vertices, faces):
    """The faces with corners of their own, and the normals that go with them."""
    v, f, n = [], [], []
    for face in faces:
        a, b, c = (np.array(vertices[i], float) for i in face)
        normal = np.cross(b - a, c - a)
        normal /= np.linalg.norm(normal)
        f.append(tuple(range(len(v), len(v) + 3)))
        v += [tuple(vertices[i]) for i in face]
        n += [tuple(normal)] * 3
    return v, f, n


def about_y(degrees):
    half = math.radians(degrees) / 2
    return [0.0, math.sin(half), 0.0, math.cos(half)]


def about_x(degrees):
    half = math.radians(degrees) / 2
    return [math.sin(half), 0.0, 0.0, math.cos(half)]


# The corners of a picture, for the four of a quad.
SQUARE = [(0, 0), (0, 1), (1, 1), (1, 0)]


class Maker:
    """A .glb of the few things a room's scene holds."""

    def __init__(self):
        self.j = {"asset": {"version": "2.0"}, "scene": 0, "scenes": [{"nodes": []}], "nodes": [], "meshes": [],
                  "materials": [], "textures": [], "images": [], "samplers": [], "accessors": [], "bufferViews": []}
        self.bin = bytearray()

    def view(self, raw):
        self.bin += bytes(-len(self.bin) % 4)
        self.j["bufferViews"].append({"buffer": 0, "byteOffset": len(self.bin), "byteLength": len(raw)})
        self.bin += raw
        return len(self.j["bufferViews"]) - 1

    def accessor(self, values, component, kind):
        a = np.ascontiguousarray(values, {5126: np.float32, 5125: np.uint32, 5123: np.uint16}[component])
        self.j["accessors"].append({"bufferView": self.view(a.tobytes()), "componentType": component,
                                    "count": len(a), "type": kind})
        return len(self.j["accessors"]) - 1

    def picture(self, name, rgba, sampler=None):
        from PIL import Image
        out = io.BytesIO()
        Image.fromarray(np.asarray(rgba, np.uint8), "RGBA").save(out, "PNG")
        self.j["images"].append({"name": name, "mimeType": "image/png", "bufferView": self.view(out.getvalue())})
        texture = {"source": len(self.j["images"]) - 1}
        if sampler is not None:
            self.j["samplers"].append(sampler)
            texture["sampler"] = len(self.j["samplers"]) - 1
        self.j["textures"].append(texture)
        return len(self.j["textures"]) - 1

    def material(self, name, colour=None, mode=None, texture=None, **more):
        m = {"name": name}
        pbr = {}
        if colour is not None:
            pbr["baseColorFactor"] = list(colour)
        if texture is not None:
            pbr["baseColorTexture"] = {"index": texture}
        if pbr:
            m["pbrMetallicRoughness"] = pbr
        if mode:
            m["alphaMode"] = mode
        m.update(more)
        self.j["materials"].append(m)
        return len(self.j["materials"]) - 1

    def add(self, name, mesh=None, parent=None, material=None, uv=None, colour=None, normals=None, mode=4,
            **node):
        """A node, with `mesh` = (vertices, faces) when given. Returns its index."""
        node["name"] = name
        if mesh is not None:
            vertices, faces = mesh
            attributes = {"POSITION": self.accessor(vertices, 5126, "VEC3")}
            if normals is not None:
                attributes["NORMAL"] = self.accessor(normals, 5126, "VEC3")
            if uv is not None:
                attributes["TEXCOORD_0"] = self.accessor(uv, 5126, "VEC2")
            if colour is not None:
                colour = np.asarray(colour)     # 16-bit whole numbers, as Blender writes them, or floats
                attributes["COLOR_0"] = self.accessor(colour, 5123 if colour.dtype == np.uint16 else 5126,
                                                      f"VEC{colour.shape[1]}")
            prim = {"attributes": attributes, "mode": mode,
                    "indices": self.accessor(np.ravel(faces), 5125, "SCALAR")}
            if material is not None:
                prim["material"] = material
            self.j["meshes"].append({"primitives": [prim]})
            node["mesh"] = len(self.j["meshes"]) - 1
        self.j["nodes"].append(node)
        index = len(self.j["nodes"]) - 1
        if parent is None:
            self.j["scenes"][0]["nodes"].append(index)
        else:
            self.j["nodes"][parent].setdefault("children", []).append(index)
        return index

    def data(self):
        j = {k: v for k, v in self.j.items() if v != []}
        j["buffers"] = [{"byteLength": len(self.bin)}]
        text = json.dumps(j).encode()
        text += b" " * (-len(text) % 4)
        blob = bytes(self.bin) + bytes(-len(self.bin) % 4)
        body = struct.pack("<II", len(text), 0x4E4F534A) + text + struct.pack("<II", len(blob), 0x004E4942) + blob
        return b"glTF" + struct.pack("<II", 2, 12 + len(body)) + body


def hall(half=20.0, walk_mesh=True, drawn=True):
    """A maker with a square floor, drawn and walked on, and a start facing +z."""
    s = Maker()
    if drawn:
        s.add("hall", quad(-half, -half, half, half))
    if walk_mesh:
        s.add("walk", quad(-half, -half, half, half))
    s.add("start", translation=[0.0, 0.0, -5.0])
    return s


def build(maker, name="a900a", **options):
    data, report = room.build(maker.data(), name, **options)
    return data, report, ninja.ModelFile(data)


def nodes_of(record):
    return record.models[0].model.nodes


def chunks_of(record):
    return [c for n in nodes_of(record) if n.model for c in n.model.vertex_chunks]


def turned(a, b, c):
    """A triangle with its winding, whichever corner it begins at."""
    return min((a, b, c), (b, c, a), (c, a, b))


def faces_of(strip):
    """The triangles the graphics chip makes of a strip: every second one turned over, and
    none where two corners are one."""
    out = []
    for k in range(len(strip) - 2):
        a, b, c = strip[k:k + 3]
        if k & 1:
            a, b = b, a
        if len({a, b, c}) == 3:
            out.append(turned(a, b, c))
    return out


def normal_of(face):
    a, b, c = np.array(face)
    return np.cross(b - a, c - a)


Corner = namedtuple("Corner", "place normal colour uv")
Drawn = namedtuple("Drawn", "material texture picture op flags reversed corners")


def drawn(record):
    """A record's strips in the order they are drawn, as the game reads them: with what the chunks
    before each one said, `material` (header, values), `texture` (header, unit) and the picture's
    name, and with its corners, whose uv is in repeats of the picture."""
    out = []
    for node in nodes_of(record):
        if not node.model:
            continue
        held = {c.index + k: v for c in node.model.vertex_chunks for k, v in enumerate(c.records)}
        material = texture = picture = None
        for op in node.model.polygons:
            if op.kind == "material":
                material = op.word, tuple(op.values)
            elif op.kind == "texture":
                texture = op.word, op.unit
                picture = record.models[0].textures.names[op.unit & 0x1FFF]
            elif op.kind == "strip":
                steps = {0x41: 256, 0x42: 1024}.get(op.op)
                for s in op.strips:
                    corners = [Corner(tuple(held[k][0]), *held[k][1:], uv and (uv[0] / steps, uv[1] / steps))
                               for k, uv, _ in s.corners]
                    out.append(Drawn(material, texture, picture, op.op, op.word >> 8, s.reversed, corners))
    return out


def drawn_faces(record):
    """The triangles of a record's model as positions, with their winding."""
    return [face for d in drawn(record) for face in faces_of([c.place for c in d.corners])]


def faces_in_the_room(record):
    """The triangles of a record's model where the record puts them."""
    m = walk.record_matrix(record.position, record.rotation, record.scale)
    return [tuple(tuple((m @ [*p, 1.0])[:3]) for p in face) for face in drawn_faces(record)]


def shade(k, clear=False):
    """A picture of one grey, its lower half clear when asked."""
    out = np.full((8, 8, 4), (k, k, k, 255), np.uint8)
    if clear:
        out[4:, :, 3] = 0
    return out


def colours_of(record):
    return {v[2] for c in chunks_of(record) for v in c.records}


def rgba(word):
    return (word >> 24 & 255, word >> 16 & 255, word >> 8 & 255, word & 255)


def screen(light):
    return round(float(room.on_screen(light)) * 255)


def light(shown):
    """The amount of light that a screen shows as this number: `screen` the other way."""
    return ((shown / 255 + 0.055) / 1.055) ** 2.4


# --- strips ------------------------------------------------------------------------------------------


class Strips(unittest.TestCase):
    def check(self, faces):
        strips = room.strips_of(faces)
        for s in strips:
            self.assertTrue(3 <= len(s) <= 84, len(s))
        self.assertEqual(Counter(f for s in strips for f in faces_of(s)), Counter(turned(*f) for f in faces))
        return strips

    def test_a_grid_and_a_long_line_of_faces(self):
        n = 14
        grid = []
        for i in range(n):
            for j in range(n):
                a = i * (n + 1) + j
                grid += [(a, a + 1, a + n + 2), (a, a + n + 2, a + n + 1)]
        self.assertLess(len(self.check(grid)), len(grid) / 8)
        for first in (0, 1):
            line = [(k, k + 1, k + 2) if k % 2 == first else (k + 1, k, k + 2) for k in range(500)]
            self.assertLessEqual(len(self.check(line)), 8)

    def test_a_fan_a_box_and_faces_alone(self):
        self.check([(0, k, k + 1) for k in range(1, 40)])
        self.check(box()[1])
        self.assertEqual(len(self.check([(3 * k, 3 * k + 1, 3 * k + 2) for k in range(9)])), 9)

    def test_random_soups(self):
        rng = random.Random(7)
        for _ in range(60):
            corners = rng.randint(4, 30)
            self.check([tuple(rng.sample(range(corners), 3)) for _ in range(rng.randint(1, 120))])


# --- what the scene says -----------------------------------------------------------------------------


class Names(unittest.TestCase):
    def test_names(self):
        for names, part in ((("walk", "Walk.001", "walk2", "walk_stairs", "walk stairs", "walk-in"), ("walk",)),
                            (("start", "Start.001", "start here"), ("start",)),
                            (("touch.4000", "touch_4000", "Touch 4000.001", "goscript.4000"),
                             ("thing", "goscript", 4000)),
                            (("walkway", "sidewalk", "starter", "restart", "touch", "touch.door", "touch4000",
                              "touch.4000.door"), None)):
            for name in names:
                self.assertEqual(room_names.part(name, {}), part, name)
        self.assertEqual(room_names.part("deck", {"walk": 1}), ("walk",))
        self.assertEqual(room_names.part("deck", {"kind": "ground"}), ("thing", "ground", None))
        self.assertEqual(room_names.part("touch.7", {"kind": "salenter"}), ("thing", "salenter", 7))

    def test_materials_of_a_floor(self):
        # room_blend.py has to take for floor what the file then holds the player on.
        for name, flags, holds in (("floor", None, True), ("wall", None, False), ("Wall.002", None, False),
                                   ("ceiling", None, False), ("marble", None, True), ("floor", 12, False),
                                   ("wall", 30, True), ("floor", "2", False)):
            extras = {} if flags is None else {"ground_flags": flags}
            s = hall()
            s.material(name, extras=extras)
            self.assertEqual(room_names.floor_holds(name, extras), holds, (name, flags))
            self.assertEqual(room.floor_flags(room.Scene(s.data()).g, 0, ONES) % 10 == 0, holds, (name, flags))
        for none in ("two", [2]):       # which room.py then refuses
            self.assertTrue(room_names.floor_holds("floor", {"ground_flags": none}))

    def test_what_hangs_under_a_floor_or_is_called_start(self):
        s = hall()
        deck = s.add("walk.001", quad(20, -5, 30, 5))
        s.add("ramp", box(), parent=deck)               # floor as well
        s.add("bench", box(), parent=deck, extras={"kind": "wall", "key": 5})
        s.add("start.001", box())                       # a mesh is no start
        scene = room.Scene(s.data())
        self.assertEqual((len(scene.room.walk), len(scene.room.look)), (3, 2))
        self.assertEqual((len(scene.things[0].look), len(scene.things[0].walk)), (1, 0))

    def test_what_each_object_is(self):
        s = hall()
        s.add("walk.001", quad(20, -5, 30, 5))
        s.add("walk_stairs", quad(30, -5, 40, 5))
        s.add("touch.4000", box())
        s.add("touch.4001.001")
        s.add("goscript.6000")
        cart = s.add("cart", box(), extras={"kind": "wall", "key": "7", "params": "[-1, 0]"})
        wheel = s.add("wheel", box(), parent=cart, translation=[3.0, 0.0, 0.0])
        s.add("hub", box(), parent=wheel)
        s.add("walk", quad(-2, -2, 2, 2), parent=cart)
        s.add("eye", camera=0, translation=[1.0, 2.0, 3.0])
        scene = room.Scene(s.data())
        self.assertEqual(len(scene.room.walk), 3)
        self.assertEqual(len(scene.room.look), 1)
        self.assertEqual([(t.name, t.kind, t.key) for t in scene.things],
                         [("touch.4000", "goscript", 4000), ("touch.4001.001", "goscript", 4001),
                          ("goscript.6000", "goscript", 6000), ("cart", "wall", 7)])
        thing = scene.things[-1]
        self.assertEqual((len(thing.look), len(thing.walk)), (3, 1))
        self.assertEqual(scene.start, ([0.0, 0.0, -5.0], 0.0))
        self.assertEqual(scene.cameras, [("eye", [1.0, 2.0, 3.0])])

    def test_params(self):
        # Blender keeps a whole list as floats when one number in it is typed as one. What the game takes
        # as a whole number has to come out as one, and what nobody has a name for as the scene has it.
        none, half, one = 0xFFFFFFFF, 0x3F000000, 0x3F800000
        for kind, given, kept in (
                ("wall", [-1.0, 0.0, 0.0, 0.0, 0.0, 1.0, 0.0, 0.0, 0.5], [none, 0, 0, 0, 0, 1, 0, 0, half]),
                ("roll1", [-1.0, 0.0, 0.0, 0.0, 0.0, 1.0, 0.0, 0.0, 4.0, 2.0], [none, 0, 0, 0, 0, 1, 0, 0, 4, 2]),
                ("wall", "[-1, 0, 0, 3, 0, 2, 0, 0, 7, 1.0]", [none, 0, 0, 3, 0, 2, 0, 0, 7, one]),
                ("wall", -1, [none, 0, 0, 0, 0, 1, 0, 0])):
            _, _, file = build(self.with_thing(kind=kind, key=5.0, params=given))
            self.assertEqual(file.records[1].parameters, kept, given)
        # The one kind whose first ones are no whole numbers.
        _, _, file = build(self.with_thing(kind="fldTouch", key=5, params=[1.0, 0.5]))
        self.assertEqual(file.records[1].parameters[:2], [one, half])
        self.refused(self.with_thing(kind="roll1", key=5, params=[-1, 0, 0, 0, 0, 1, 0, 0, 0.5]),
                     "thing: parameter 8 takes a whole number, not 0.5")

    def test_what_moves_by_itself_and_is_not_told_how(self):
        own = [-1, 0, 0, 0, 0, 1, 0, 0]
        for kind, params, still in (("roll1", own, True), ("roll1", [*own, 4], True), ("roll1", [*own, 4, 0], True),
                                    ("roll1", [*own, 0, 2], False), ("walluv", [], True),
                                    ("walluv", [*own, 0, 0], True), ("walluv", [*own, 3], False),
                                    ("walluv", [*own, 0, -4], False), ("wall", own, False)):
            notes = build(self.with_thing(kind=kind, key=5, params=params))[1]["notes"]
            self.assertEqual([n for n in notes if "stands still" in n],
                             [f"thing: it stands still: a {kind} moves by the numbers at 8 and 9 of its params, and "
                              "they are missing or 0"] if still else [], (kind, params))

    def test_what_says_nothing_is_told(self):
        unnumbered = "a thing to touch has its number in its name, as touch.4000 has. This one"
        for name, extras, inside, notes in (
                *((name, {}, {}, [f"{name}: {unnumbered} is drawn with the room"])
                  for name in ("touch", "touch.door", "goscript4000")),
                ("cart", {"Kind": "wall", "key": 5}, {},
                 ["cart: a property `Kind` says nothing here. Is `kind` meant?",
                  "cart: it has `key` and no `kind`, so it is no thing of its own"]),
                ("cart", {"key": 5, "params": [-1], "shape": "box"}, {},
                 ["cart: it has `key` and `params` and `shape` and no `kind`, so it is no thing of its own"]),
                ("cart", {}, {"key": 5, "kind": "wall", "other": 1},
                 ["cart: the property `key` is on its mesh, where it says nothing. It goes on the object",
                  "cart: the property `kind` is on its mesh, where it says nothing. It goes on the object"]),
                ("cart", {"effect_blend": "additive"}, {},
                 ["cart: the property `effect_blend` is a material's, and says nothing on an object"]),
                ("touching", {"detail": 2, "colour of it": 3, "walk": 0}, {}, []),
                ("touch.4000", {"shape": "box"}, {}, []), ("cart", {"kind": "wall", "key": 5, "params": -1}, {}, [])):
            s = hall()
            s.add(name, box(), extras=extras)
            s.j["meshes"][-1]["extras"] = inside
            self.assertEqual(room.Scene(s.data()).notes, notes, (name, extras, inside))
        # A part of a thing: its box to touch by any name, or what is drawn with it.
        for above, extras, note in (("touch.4000", {}, []), ("cart", {"kind": "wall", "key": 5}, [
                f"touch box: {unnumbered} is drawn with cart"])):
            s = hall()
            s.add("touch box", box(), parent=s.add(above, extras=extras))
            self.assertEqual(room.Scene(s.data()).notes, note)
        # What `models.py export` wrote has the key of its record, and is a piece of furniture here.
        s = hall()
        s.add("cart", box(), extras={"record": 3, "local_id": 7, "key": 5})
        self.assertEqual(room.Scene(s.data()).notes, [])
        s = hall()
        s.add("touch.door")             # an empty is not even seen
        self.assertEqual(room.Scene(s.data()).notes, [f"touch.door: {unnumbered} is nothing"])
        self.assertIn(room.Scene(s.data()).notes[0], build(s)[1]["notes"])

    def refused(self, maker, why, name="a900a"):
        with self.assertRaisesRegex(room.RoomError, why):
            room.build(maker.data(), name)

    def with_thing(self, **extras):
        s = hall()
        s.add("thing", box(), extras=extras)
        return s

    def test_errors(self):
        s = hall()
        s.add("start.001")
        self.refused(s, "start.001: a room has one start")
        self.refused(self.with_thing(kind="wall"), "thing: an object with a kind needs a key")
        self.refused(self.with_thing(kind="sofa", key=3), "the game has no kind 'sofa'")
        self.refused(self.with_thing(kind="wall", key=0), "thing and the room have the same key, 0")
        for key in (0x8000, -4):
            self.refused(self.with_thing(kind="wall", key=key), f"key {key} is not 1 to 32767")
        s = self.with_thing(kind="wall", key=9)
        s.add("touch.9", box())
        self.refused(s, "touch.9 and thing have the same key, 9")
        self.refused(self.with_thing(kind="wall", key="nine"), "key = 'nine' is not a number")
        self.refused(self.with_thing(kind="wall", key=[1, 2]),
                     r"thing: the property key = \[1, 2\] is not one number")
        for none in (20.7, float("nan"), float("inf")):
            self.refused(self.with_thing(kind="wall", key=none),
                         f"thing: the property key takes a whole number, not {none}")
        for none in (float("nan"), float("inf")):
            self.refused(self.with_thing(kind="wall", key=3, params=[-1, 0, 0, 0, 0, 1, 0, 0, none]),
                         f"thing: parameter 8 is {none}, which is no number")
        self.refused(self.with_thing(kind="wall", key=3, params="[1, 'a']"), "params holds 'a'")
        for flat in (quad(0, 0, 4, 4), box(4, 0.2, 4)):
            s = hall()
            s.add("touch.4000", flat)
            self.refused(s, "touch.4000: its box is flat")
        s = hall()
        s.add("touch.4000", box(), extras={"shape": "egg"})
        self.refused(s, "a touch shape is one of box, capsule, sphere, not 'egg'")
        s = hall()
        s.add("touch.4000", box(), extras={"shape": ["box"]})
        self.refused(s, r"a touch shape is one of box, capsule, sphere, not \['box'\]")
        s = hall(walk_mesh=False)
        s.add("walk", quad(0, 0, 4, 4), material=s.material("slope", extras={"ground_flags": 2.5}))
        self.refused(s, "the material slope: the property ground_flags takes a whole number, not 2.5")
        s = hall()
        s.add("walk", quad(0, 0, 4, 4), parent=s.add("touch.4000", box()))
        self.refused(s, "touch.4000: a thing to touch has no floor of its own")
        self.refused(hall(walk_mesh=False), "no floor to walk on: name a mesh `walk`")
        self.refused(hall(drawn=False), "nothing to draw")
        s = hall(walk_mesh=False)
        s.add("walk", ([(0, 0, 0), (0, 5, 0), (0, 0, 5)], [(0, 1, 2)]))
        self.refused(s, "the room: its walk mesh has no face to stand on")
        s = hall()
        s.add("walk", quad(0, 0, 4, 4), parent=s.add("deck", extras={"kind": "ground", "key": 5, "params": 9}))
        self.refused(s, "the game could not use the file this makes:\nrecord 1 hangs on key 9")
        s = hall()
        s.add("glass", box(), material=s.material("pane", extras={"effect_blend": "screen"}))
        self.refused(s, "material pane: effect_blend 'screen' is not one of")
        s = hall()
        s.add("glass", box(), material=s.material("pane", extras={"effect_blend": [1]}))
        self.refused(s, r"material pane: effect_blend \[1\] is not one of")
        for image, why in (({"name": "bark", "uri": "bark.png"}, "the picture bark: .*Export the pictures inside the "
                                                                 ".glb, as PNG or JPEG"),
                           (None, "material m: its picture is not in the file")):
            s = hall()
            s.add("bare", quad(0, 0, 4, 4, 1), uv=SQUARE, material=s.material("m", texture=s.picture("p", shade(1))))
            if image:
                s.j["images"] = [image]
            else:
                del s.j["textures"][0]["source"]
            self.refused(s, why)
        s = hall()
        s.add("bare", box(), material=s.material("m", texture=s.picture("p", shade(1))))
        self.refused(s, "bare: a textured face has no texture coordinates")
        s = hall()
        s.j["skins"] = [{"joints": [0]}]
        self.refused(s, "a room cannot hold a mesh with an armature")
        with self.assertRaisesRegex(room.RoomError, "not a binary glTF"):
            room.Scene(b"BLENDER-v300")
        whole = hall().data()
        for size in (4, 19, 20, len(whole) // 2, len(whole) - 1):
            with self.assertRaisesRegex(room.RoomError, "the .glb is cut short"):
                room.Scene(whole[:size])
        # The number for a wall is in the game's own table.
        s = hall(walk_mesh=False)
        s.add("walk", quad(0, 0, 4, 4), material=s.material("wall"))
        with self.assertRaisesRegex(ground.GroundError, "give --dol"):
            room.build(s.data(), "a900a")

    def test_flat_by_its_scale(self):
        # As an object that was scaled by 0 in a 3D tool. Its normals would lie nowhere.
        for name, extras in (("slab", {}), ("walk.001", {}), ("slab", {"kind": "wall", "key": 5})):
            s = hall()
            s.add(name, box(), scale=[1.0, 0.0, 1.0], extras=extras)
            self.refused(s, f"{name}: it is scaled to nothing" if extras else f"{name}: its scale is 0 on an axis")


# --- the file ----------------------------------------------------------------------------------------


class File(unittest.TestCase):
    def test_records(self):
        s = hall()
        s.add("touch.4000", box(), translation=[5.0, 1.0, 5.0])
        s.add("cart", box(), extras={"kind": "ground", "key": 12, "params": [-1, 3, 4, 5, 6, 2, 7, 8]},
              translation=[-5.0, 2.0, 0.0])
        data, report, file = build(s)
        self.assertEqual([(r.local_id, r.name, r.key) for r in file.records],
                         [(0, "ground", 0), (1, "goscript", 4000), (2, "ground", 12)])
        self.assertEqual(file.records[0].parameters, [0xFFFFFFFF, 0, 0, 0, 0, 1, 0, 0])
        self.assertEqual(file.records[2].parameters, [0xFFFFFFFF, 3, 4, 5, 6, 2, 7, 8])
        self.assertEqual(list(file.records[2].position), [-5.0, 2.0, 0.0])
        self.assertEqual(ground.floor_of(data, ground.records(data)[0]).kind, "GRND")
        self.assertIsNone(ground.floor_of(data, ground.records(data)[1]))
        self.assertEqual(report["things"], [("touch.4000", "goscript", 4000), ("cart", "ground", 12)])

    def test_how_it_is_drawn(self):
        s = hall()
        clear = np.zeros((8, 8, 4), np.uint8)
        clear[:4, :, 3] = 255
        picture = s.picture("leaf", clear)
        cut = s.material("cut", texture=picture, mode="MASK")
        glass = s.material("glass", colour=(1, 1, 1, 0.5), mode="BLEND")
        uv = [(0, 0), (0, 1), (1, 1), (1, 0)]
        s.add("fern", quad(0, 0, 4, 4, 1), material=cut, uv=uv)
        s.add("window", quad(4, 4, 8, 8, 1), material=glass)
        post = s.add("post", box(), extras={"kind": "wall", "key": 5}, translation=[10.0, 0, 0])
        s.add("pane", quad(0, 0, 2, 2, 3), parent=post, material=glass)
        other = s.add("other", box(), extras={"kind": "ground", "key": 6}, translation=[-10.0, 0, 0])
        s.add("pane2", quad(0, 0, 2, 2, 3), parent=other, material=glass)
        _, report, file = build(s)
        got = [(r.name, r.key, r.parameters[5]) for r in file.records]
        # The see-through parts of the room and of the wall have a record of kind `wall` of their own.
        self.assertEqual(got, [("ground", 0, 0x8001), ("wall", 5, 1), ("ground", 6, 1),
                               ("wall", 1, 0x5001), ("wall", 2, 0x5001)])
        self.assertEqual(list(file.records[4].position), [10.0, 0.0, 0.0])
        notes = report["notes"]
        self.assertTrue(any(n.startswith("other: some of it is see-through") for n in notes), notes)
        # A script knows the wall by its key alone, so the other one's is said.
        self.assertEqual([n.split(". ")[0] for n in notes if n.startswith("post:")],
                         ["post: its see-through part is an object of its own, with the key 2"])
        # A strip that is see-through or cut is in the alpha pass.
        self.assertEqual({d.flags & 0x08 for d in drawn(file.records[3])}, {0x08})
        self.assertEqual(sorted({d.flags & 0x08 for d in drawn(file.records[0])}), [0, 0x08])
        self.assertEqual({d.reversed for r in file.records for d in drawn(r)}, {False})

    def test_floors_are_linked_and_show_everything(self):
        s = hall()
        for k in range(18):     # the last of them is the nearest, and long
            thing = s.add(f"deck{k}", quad(0, 0, 2, 2), extras={"kind": "ground", "key": 100 + k},
                          translation=[21.0 + 3 * (17 - k), 0.0, 0.0])
            s.add("walk", quad(0, 0, 2, 90 if k == 17 else 2), parent=thing)
        s.add("touch.4000", box())
        _, _, file = build(s)
        floors = [r for r in file.records if r.name == "ground"]
        self.assertEqual(len(floors), 19)
        for r in floors:
            self.assertEqual(len(r.links), 16)
            self.assertNotIn(r.local_id, r.links)
            self.assertNotIn(19, r.links, "a thing without a floor is linked")
            self.assertEqual(r.shown, [n for n in range(20) if n != r.local_id])
        self.assertEqual(floors[0].links, list(range(18, 2, -1)), "not the nearest 16")

    def test_the_layout(self):
        # In the one order that the port's reader of map objects takes (src/formats/map_objects.h).
        s = hall()
        for k in range(3):
            s.add(f"q{k}", quad(0, 0, 4, 4, k), material=s.material(f"m{k}", texture=s.picture(f"p{k}", shade(k))),
                  uv=SQUARE)
        s.add("walk", quad(0, 0, 4, 4), parent=s.add("deck", box(), extras={"kind": "ground", "key": 5}))
        data = build(s)[0]
        count, records, at, end, table = struct.unpack_from(">5I", data)
        self.assertEqual((count, records, at, data[0x14:0x18]), (2, 0x18, 0x18 + 0x68 * count, b"NMLD"))
        for record in range(records, at, 0x68):
            for a_list in struct.unpack_from(">6I", data, record + 8):
                self.assertEqual(a_list, at)
                at += 4 + 4 * struct.unpack_from(">I", data, at)[0]
            self.assertEqual(struct.unpack_from(">I", data, record + 0x20)[0], at)
            entries, names = struct.unpack_from(">II", data, at)
            self.assertEqual(entries, at + 8)
            at = entries + 12 * names
            for k in range(names):
                self.assertEqual(struct.unpack_from(">III", data, entries + 12 * k), (at, 0, 0))
                at += 0x20
        self.assertEqual(end, at + -at % 0x20)
        self.assertEqual(data[at:end], b"GAP " * ((end - at) // 4))
        self.assertEqual((table % 0x20, struct.unpack_from(">I", data, table)[0]), (0, 3))

    def test_what_the_writer_refuses(self):
        for name in ("", "x" * 32, "mur\u00e9", "a\nb"):
            with self.assertRaisesRegex(ValueError, "1 to 31 plain characters"):
                mld_write.write([mld_write.Record(name, 0)])
        with self.assertRaisesRegex(ValueError, "at least one"):
            mld_write.write([])
        with self.assertRaisesRegex(ValueError, "multiple of 32"):
            mld_write.write([mld_write.Record("wall", 0)], [("p", bytes(33))])

    def test_pictures_of_a_record(self):
        s = hall()
        for name, picture, extras in (("q", "p", {}), ("q2", "p2", {}), ("cart", "r", {"kind": "wall", "key": 5})):
            m = s.material(name, texture=s.picture(picture, shade(1)))
            s.add(name, quad(0, 0, 4, 4, 1), material=m, uv=SQUARE, extras=extras)
        s.add("still", extras={"kind": "wall", "key": 6})
        _, report, file = build(s)
        self.assertEqual([r.textures.names for r in file.records], [["a900a_p", "a900a_p2"], ["a900a_r"], []])
        self.assertIn("still: it has no mesh, so nothing of it is drawn", report["notes"])

    def test_vertex_types(self):
        for draw, kind in ((1, 0x23), (0, 0x2A), (2, 0x2A), (0x8000, 0x2A), (0x8001, 0x23)):
            s = hall()
            s.add("cart", box(), extras={"kind": "wall", "key": 5, "params": [-1, 0, 0, 0, 0, draw]})
            _, _, file = build(s)
            self.assertEqual({c.type for c in chunks_of(file.records[1])}, {kind}, draw)

    def test_no_drawn_node_looks_like_a_box_to_touch(self):
        # 8 vertices (two squares) and 24 (a box with corners of each side's own, lit).
        vertices, faces = box()
        points, normals, sides = [], [], []
        for k in range(6):      # two faces a side
            here = {}
            for face in faces[2 * k:2 * k + 2]:
                _, _, n = flat_shaded(vertices, [face])
                for i in face:
                    if i not in here:
                        here[i] = len(points)
                        points.append(vertices[i])
                        normals.append(n[0])
                sides.append(tuple(here[i] for i in face))
        self.assertEqual(len(points), 24)
        s = Maker()
        s.add("hall", together(quad(-9, -9, 0, 0), quad(1, 1, 9, 9)))
        s.add("walk", quad(-20, -20, 20, 20))
        s.add("cube", (points, sides), normals=normals,
              extras={"kind": "wall", "key": 5, "params": [-1, 0, 0, 0, 0, 0]})
        s.add("touch.4000", box())
        _, _, file = build(s)
        counts = [[c.count for c in chunks_of(r)] for r in file.records]
        self.assertEqual(counts, [[9], [25], [8]])

    def test_turns(self):
        s = hall()
        s.add("touch.4000", box(), rotation=about_y(30))
        s.add("touch.4001", box(1, 2, 1), rotation=about_x(30), translation=[4.0, 0.0, 0.0])
        s.add("cart", box(), extras={"kind": "wall", "key": 5}, rotation=about_y(-90), scale=[2.0, 1.0, 1.0])
        _, _, file = build(s)
        yaw, tilted, cart = file.records[1:]
        self.assertAlmostEqual(yaw.rotation[1], 30.0, places=3)
        self.assertEqual(nodes_of(yaw)[1].angles, [0, 0, 0])
        self.assertEqual(list(tilted.rotation), [0.0, 0.0, 0.0])
        self.assertAlmostEqual(nodes_of(tilted)[1].angles[0] * room.DEGREES, 30.0, delta=0.01)
        # The box of a tilted thing is its own, not the one about it in the room.
        self.assertEqual(sorted({v[0][1] for c in chunks_of(tilted) for v in c.records}), [-2.0, 2.0])
        # A scale goes into the model.
        self.assertAlmostEqual(cart.rotation[1], 270.0, places=3)
        self.assertEqual(sorted({round(v[0][0], 4) for c in chunks_of(cart) for v in c.records}), [-2.0, 2.0])

    def test_what_is_turned_under_something_scaled_unevenly(self):
        # Which skews it: no turn and no scale puts its corners where they are.
        wide = {"scale": [3.0, 2.0, 1.0], "translation": [20.0, 1.0, 0.0]}
        for turn, mirror in ((about_y(45), 1.0), (about_x(30), 1.0), (about_y(45), -1.0), (about_x(30), -1.0)):
            s = hall()
            above, own = s.add("stretched", **wide), {"rotation": turn, "scale": [mirror, 1.0, 1.0]}
            s.add("cart", box(1, 2, 1), extras={"kind": "wall", "key": 5}, parent=above, **own)
            s.add("touch.4000", box(1, 2, 1), parent=above, **own)
            s.add("touch.4001", parent=above, **own)
            _, report, file = build(s)
            m = gltf_export.trs_matrix(wide["translation"], (0, 0, 0, 1), wide["scale"]) \
                @ gltf_export.trs_matrix((0, 0, 0), turn, own["scale"])
            cart, touch, empty = file.records[1:]
            want = {tuple(np.round((m @ [*p, 1])[:3], 3) + 0.0) for p in box(1, 2, 1)[0]}
            faces = faces_in_the_room(cart)
            self.assertEqual({tuple(np.round(p, 3) + 0.0) for f in faces for p in f}, want, own)
            for f in faces:
                self.assertGreater(float(normal_of(f) @ (np.mean(f, 0) - wide["translation"])), 0, own)
            for record, half in ((touch, (1, 2, 1)), (empty, (8, 8, 8))):
                (_, _, corners), = walk.touch_boxes(record)
                corners = np.array(corners)
                sides = np.array([corners[k] - corners[0] for k in (1, 2, 4)])
                np.testing.assert_allclose(sides @ sides.T, np.diag(np.diag(sides @ sides.T)), atol=0.02)
                # It is the smallest of its way round the thing: on each axis both its ends touch it.
                there = np.array([(m @ [x * half[0], y * half[1], z * half[2], 1])[:3]
                                  for x in (-1, 1) for y in (-1, 1) for z in (-1, 1)])
                along = (there - corners[0]) @ np.linalg.inv(sides)
                np.testing.assert_allclose((along.min(0), along.max(0)), ((0, 0, 0), (1, 1, 1)), atol=2e-3)
            self.assertEqual([n.split(":")[0] for n in report["notes"] if "scaled unevenly" in n],
                             ["touch.4000", "touch.4001"])
        s = hall()
        s.add("touch.4000", parent=s.add("stretched", **wide))
        self.assertEqual(build(s)[1]["notes"], [], "stretched alone is a box still")

    def test_touch_shapes_and_an_empty(self):
        s = hall()
        for k, shape in enumerate(("box", "sphere", "capsule")):
            s.add(f"touch.{4000 + k}", box(), extras={"shape": shape})
        s.add("touch.4003", scale=[1.0, 2.0, -0.5])
        _, _, file = build(s)
        words = [next(op.word for op in nodes_of(r)[1].model.polygons if op.kind == "material")
                 for r in file.records[1:]]
        self.assertEqual([w >> 11 & 7 for w in words], [4, 1, 2, 4])
        points = np.array([v[0] for c in chunks_of(file.records[4]) for v in c.records])
        self.assertEqual((points.min(0).tolist(), points.max(0).tolist()), ([-8, -16, -4], [8, 16, 4]))


# --- how it is drawn ----------------------------------------------------------------------------------


class Drawing(unittest.TestCase):
    """What a record's model shows, read as the game reads it."""

    def test_each_face_has_its_own_picture_where_the_scene_has_it(self):
        # Repeated, held at the edge (0x2000 across, 0x1000 down) or turned over (0x8000, 0x4000).
        wraps = ((10497, 10497, 0), (33071, 33648, 0x6000), (33648, 33071, 0x9000))
        uv = [(0.0, 0.0), (0.0, 0.5), (2.0, 0.5), (2.0, -0.25)]
        s = hall()
        for k, (across, down, _) in enumerate(wraps):
            picture = s.picture(f"p{k}", shade(k), {"wrapS": across, "wrapT": down})
            s.add(f"q{k}", quad(4 * k, 0, 4 * k + 3, 5, 1), material=s.material(f"m{k}", texture=picture), uv=uv)
        file = build(s)[2]
        self.assertEqual([t.name for t in file.textures], ["a900a_p0", "a900a_p1", "a900a_p2"])
        strips = drawn(file.records[0])
        self.assertEqual(sum(d.picture is None for d in strips), 1, "the floor's")
        for k, (_, _, wrap) in enumerate(wraps):
            mine = [d for d in strips if d.picture == f"a900a_p{k}"]
            self.assertEqual({(c.place, c.uv) for d in mine for c in d.corners},
                             set(zip(quad(4 * k, 0, 4 * k + 3, 5, 1)[0], uv)), k)
            self.assertEqual({(d.texture[0], d.texture[1] & 0xE000) for d in mine}, {(0x0408 | wrap, 0x4000)}, k)

    def test_what_a_material_says(self):
        # Of a strip's flags the game takes 2, no gloss, and 8, for the pass of what shows through. A
        # material's word blends by alpha over what is there (0x25) or adds to it (0x21). What the game
        # lights has a second colour in it, for the light that comes from everywhere.
        def glow(mode):
            return {"mode": mode, "extras": {"effect_blend": "additive"}}

        for more, word, flags, draw in (({}, 0x2511, 2, 0), ({"mode": "MASK"}, 0x2511, 10, 0x8000),
                                        ({"mode": "BLEND"}, 0x2511, 10, 0x5000), (glow("BLEND"), 0x2111, 10, 0x5000),
                                        (glow("MASK"), 0x2111, 10, 0x5000), (glow("OPAQUE"), 0x2111, 10, 0x5000),
                                        ({"mode": "BLEND", "extras": {"effect_blend": "opaque"}}, 0x2511, 2, 0)):
            for by, second, colours in ((1, 0, 2), (0, 2, 4)):
                s = hall()
                m = s.material("m", texture=s.picture("p", shade(1, clear=True)), **more)
                s.add("cart", box(), material=m, uv=[(0, 0)] * 8,
                      extras={"kind": "wall", "key": 5, "params": [-1, 0, 0, 0, 0, by]})
                record = build(s)[2].records[1]
                self.assertEqual({(d.material, d.flags & 0x2A) for d in drawn(record)},
                                 {((word | second, (0xFFFF,) * colours), flags)}, (more, by))
                self.assertEqual(record.parameters[5], draw | by, (more, by))

    def test_solid_faces_come_first(self):
        s = hall()
        leaf = s.picture("leaf", shade(1, clear=True))
        cart = s.add("cart", extras={"kind": "ground", "key": 5})
        for k, mode in enumerate(("BLEND", "MASK", "OPAQUE")):
            m = s.material(mode, texture=leaf, mode=mode)
            s.add(mode, quad(0, 0, 4, 4, k), parent=cart, material=m, uv=SQUARE)
        s.add("stone", quad(0, 0, 4, 4, 3), parent=cart, material=s.material("stone"))
        heights = [d.corners[0].place[1] for d in drawn(build(s)[2].records[1])]
        self.assertEqual(sorted(heights[:2]), [2, 3])
        self.assertEqual(heights[2:], [1, 0], "the cut ones, and what shows through last")

    def test_a_floor_of_many_tiles(self):
        # Each with the whole picture: more numbers of strips than one chunk's 16-bit size can say.
        n = 72
        tiles = [quad(x, z, x + 1, z + 1) for x in range(n) for z in range(n)]
        s = Maker()
        s.add("hall", together(*tiles), material=s.material("m", texture=s.picture("p", shade(1))),
              uv=SQUARE * len(tiles))
        s.add("walk", quad(0, 0, n, n))
        _, report, file = build(s)
        self.assertLess(report["vertices"], (n + 1) ** 2 + 4 * n, "tiles that meet share their corners")
        strips = drawn(file.records[0])
        self.assertEqual(sum(len(d.corners) - 2 for d in strips), 2 * len(tiles))
        for d in strips[::97]:
            for c in d.corners:
                self.assertEqual({(c.place[0] - c.uv[0]) % 1, (c.place[2] - c.uv[1]) % 1}, {0.0})

    def test_the_outside_of_a_thing_with_light_on_it(self):
        # The normal of every corner looks out of its face, however the thing is turned.
        vertices, faces, normals = flat_shaded(*box(1, 2, 3))
        for turn in ({"rotation": about_x(90)}, {"scale": [-1.0, 1.0, 1.0]}, {"rotation": about_y(30)}):
            s = hall()
            cart = s.add("cart", extras={"kind": "wall", "key": 5, "params": [-1, 0, 0, 0, 0, 0]},
                         translation=[5.0, 3.0, 0.0], **turn)
            s.add("part", (vertices, faces), normals=normals, parent=cart, rotation=about_x(30),
                  scale=[1.0, 1.0, 2.0])
            for d in drawn(build(s)[2].records[1]):
                for face in faces_of(range(len(d.corners))):
                    out = normal_of([d.corners[k].place for k in face])
                    for k in face:
                        np.testing.assert_allclose(d.corners[k].normal, out / np.linalg.norm(out), atol=1e-4,
                                                   err_msg=str(turn))

    def test_a_thing_is_where_the_scene_has_it(self):
        at = [5.0, 6.0, 7.0]
        for scale in ((1, 1, 1), (-1, 1, 1), (1, -1, 1), (1, 1, -1), (-1, -2, -1)):
            for turn in (about_y(30), about_x(50), about_x(4)):
                s = hall()
                s.add("cart", box(1, 2, 3), extras={"kind": "wall", "key": 5}, translation=at, rotation=turn,
                      scale=[float(v) for v in scale])
                m = gltf_export.trs_matrix(at, turn, scale)
                want = {tuple(np.round((m @ [*p, 1])[:3], 3) + 0.0) for p in box(1, 2, 3)[0]}
                got = faces_in_the_room(build(s)[2].records[1])
                self.assertEqual({tuple(np.round(p, 3) + 0.0) for f in got for p in f}, want, (scale, turn))
                for f in got:
                    self.assertGreater(float(normal_of(f) @ (np.mean(f, 0) - at)), 0, (scale, turn))

    def test_what_shows_through_a_thing_is_where_the_thing_is(self):
        s = hall()
        post = s.add("post", box(), extras={"kind": "wall", "key": 5}, translation=[10.0, 0.0, 0.0],
                     rotation=about_y(30))
        s.add("pane", quad(0, 0, 2, 2, 3), parent=post, material=s.material("glass", mode="BLEND"))
        _, thing, pane = build(s)[2].records
        self.assertAlmostEqual(pane.rotation[1], 30.0, places=3)
        self.assertEqual((pane.position, pane.rotation), (thing.position, thing.rotation))

    def test_colours_that_meet(self):
        # Two faces with one edge and a colour each, as a bake leaves them where a wall meets a floor.
        s = Maker()
        s.add("hall", together(quad(0, 0, 4, 4), quad(4, 0, 8, 4)),
              colour=[(1.0, 0.0, 0.0, 1.0)] * 4 + [(0.0, 0.0, 1.0, 1.0)] * 4)
        s.add("walk", quad(0, 0, 8, 4))
        for d in drawn(build(s)[2].records[0]):
            red = np.mean([c.place[0] for c in d.corners]) < 4
            self.assertEqual({rgba(c.colour) for c in d.corners}, {(255, 0, 0, 255) if red else (0, 0, 255, 255)})


# --- colours and pictures ----------------------------------------------------------------------------


class Colours(unittest.TestCase):
    def one(self, vertex=None, **more):
        """The colour in the file of a floor with this vertex colour and this material."""
        s = Maker()
        s.add("hall", quad(-9, -9, 9, 9), material=s.material("m", **more) if more else None,
              colour=None if vertex is None else np.tile(vertex, (4, 1)))
        s.add("walk", quad(-9, -9, 9, 9))
        (word,) = colours_of(build(s)[2].records[0])
        return rgba(word)

    def test_numbers_a_screen_takes(self):
        self.assertEqual(screen(0.5), 188)
        self.assertEqual(screen(0.002), 7)      # the straight part of the curve
        self.assertEqual(self.one(), (255, 255, 255, 255))
        self.assertEqual(self.one(colour=(0.5, 0.0, 1.0, 0.5)), (188, 0, 255, 128))
        for vertex in ((0.5, 1.0, 0.0, 1.0), (0.5, 1.0, 0.0),
                       np.array([32768, 65535, 0, 65535], np.uint16)):      # a bake of Blender's
            self.assertEqual(self.one(vertex), (188, 255, 0, 255))
        got = self.one((0.5, 0.5, 1.0, 1.0), colour=(0.2, 1.0, 1.0, 1.0))
        self.assertAlmostEqual(got[0], float(room.on_screen(0.2) * room.on_screen(0.5)) * 255, delta=1)
        self.assertEqual(got[1:], (188, 255, 255))

    def test_an_exported_material_keeps_the_games_numbers(self):
        got = self.one(colour=(0.5, 0.5, 0.5, 1.0), vertex=(0.5, 1.0, 1.0, 1.0), extras={"strip_op": 0x41})
        self.assertEqual(got, (64, 128, 128, 255))

    def test_what_gives_light(self):
        got = self.one(colour=(0.0, 0.0, 0.0, 1.0), emissiveFactor=[1.0, 0.5, 0.0])
        self.assertEqual(got, (255, 188, 0, 255))
        strength = {"KHR_materials_emissive_strength": {"emissiveStrength": 0.5}}
        got = self.one(emissiveFactor=[1.0, 1.0, 0.0], extensions=strength)
        self.assertEqual(got, (188, 188, 0, 255))
        s = hall()
        flame = {"index": s.picture("flame", shade(9))}
        s.add("lamp", quad(0, 0, 4, 4, 1), uv=SQUARE,
              material=s.material("lamp", emissiveFactor=[1.0, 1.0, 1.0], emissiveTexture=flame))
        self.assertIn("a900a_flame", {d.picture for d in drawn(build(s)[2].records[0])})

    def pictures(self, uses, **options):
        """The archive of a room with a square for each (picture name, picture, alpha mode)."""
        s = hall()
        for k, (name, image, mode) in enumerate(uses):
            m = s.material(f"m{k}", texture=s.picture(name, image), mode=mode)
            s.add(f"q{k}", quad(0, 0, 4, 4, 1 + k), material=m, uv=SQUARE)
        _, report, file = build(s, **options)
        return file.textures, report

    def test_a_picture_of_16_bits(self):
        """Blender writes one of 16 bits as such, and Pillow makes white of what is over 255 in a grey one."""
        from PIL import Image
        s = hall()
        for name, bits in (("grey", np.uint16), ("grey 8", np.uint8)):
            out = io.BytesIO()
            Image.fromarray(np.tile(np.linspace(0, np.iinfo(bits).max, 8).astype(bits), (8, 1))).save(out, "PNG")
            texture = s.picture(name, np.zeros((8, 8, 4)))
            s.j["images"][texture]["bufferView"] = s.view(out.getvalue())
        g = gltf_import.Glb(s.data())
        np.testing.assert_allclose(g.image_rgba(0), g.image_rgba(1), atol=1)
        self.assertEqual(g.image_rgba(0)[0, :, 0].tolist(), [0, 36, 72, 109, 145, 182, 218, 255])

    def test_alpha(self):
        image = np.full((8, 8, 4), 255, np.uint8)
        image[..., 3] = np.repeat([0, 100, 200, 255], 2)[None, :]
        textures, _ = self.pictures([(f"p{k}", image, mode) for k, mode in enumerate(("OPAQUE", "MASK", "BLEND"))])
        got = []
        for t in textures:
            self.assertEqual(t.flags & 1, 1, "no mipmaps")
            alpha = gx_texture.decode(t.format, 8, 8, t.image[t.texels:])[..., 3]
            got.append((t.format, sorted(set(alpha.ravel().tolist()))))
        self.assertEqual(got[0], (0xE, [255]))
        self.assertEqual(got[1], (0xE, [0, 255]))
        self.assertEqual(got[2][0], 0x5)
        self.assertGreater(len(got[2][1]), 2)

    def test_where_a_picture_is_cut(self):
        image = shade(1)
        image[..., 3] = np.repeat([0, 100, 200, 255], 2)
        for cutoff, solid in ((0.3, 0.75), (0.5, 0.5), (0.9, 0.25)):
            s = hall()
            m = s.material("m", texture=s.picture("p", image), mode="MASK", alphaCutoff=cutoff)
            s.add("q", quad(0, 0, 4, 4, 1), material=m, uv=SQUARE)
            t = build(s)[2].textures[0]
            alpha = gx_texture.decode(t.format, 8, 8, t.image[t.texels:])[..., 3]
            self.assertEqual(float((alpha == 255).mean()), solid, cutoff)

    def test_the_holes_of_what_glows(self):
        """A material's alpha is its base picture's, whatever picture it shows; and without one, it is solid."""
        light, leaf, far = (np.full((size, size, 4), 255, np.uint8) for size in (8, 8, 16))
        light[..., :3], light[..., 3] = (250, 90, 10), 30       # an alpha that says nothing
        leaf[:, :4, 3], far[:12, :, 3] = 0, 0
        said = "material m: the picture of its alpha lies another way than the one it shows, and comes out laid " \
            "like that"

        def made(base, mode="BLEND", notes=(), sampler=None, **moved):
            s = hall()
            pictures = {name: s.picture(name, rgba, sampler if name == base else None)
                        for name, rgba in (("light", light), ("leaf", leaf), ("far", far))}
            pbr = {"baseColorTexture": {"index": pictures[base], **moved}} if base else {}
            m = s.material("m", mode=mode, emissiveFactor=[1, 1, 1], emissiveTexture={"index": pictures["light"]},
                           pbrMetallicRoughness=pbr)
            s.add("q", quad(0, 0, 4, 4, 1), material=m, uv=SQUARE)
            _, report, file = build(s)
            t, = file.textures
            self.assertEqual([note for note in report["notes"] if note.startswith("material")], [*notes])
            out = gx_texture.decode(t.format, t.width, t.height, t.image[t.texels:]).astype(int)
            seen = out[..., 3] > 0
            np.testing.assert_allclose(out[seen][:, :3], np.tile((250, 90, 10), (seen.sum(), 1)), atol=20)
            return t.width, out[..., 3]

        for base, mode, size, clear in (
                (None, "BLEND", 8, 0.0), ("leaf", "OPAQUE", 8, 0.0), ("leaf", "BLEND", 8, 0.5),
                ("leaf", "MASK", 8, 0.5), ("far", "MASK", 16, 0.75)):
            wide, alpha = made(base, mode)
            self.assertEqual((wide, float((alpha == 0).mean()), float((alpha == 255).mean())),
                             (size, clear, 1 - clear), (base, mode))
        self.assertTrue((made("light")[1] < 50).all(), "its own")
        made("leaf", notes=[said], extensions={"KHR_texture_transform": {"scale": [2, 2]}})
        made("leaf", notes=[said], texCoord=1)
        made("leaf", notes=[said], sampler={"wrapS": 33071})        # not beyond its edge
        made("leaf", texCoord=0)

    def test_a_picture_is_kept_once(self):
        # Twice when one material cuts it and another does not, if there is something to cut.
        for image, kept in ((shade(1), 1), (shade(1, clear=True), 2)):
            s = hall()
            p = s.picture("p", image)
            for k, mode in enumerate(("OPAQUE", "OPAQUE", "MASK")):
                s.add(f"q{k}", quad(0, 0, 4, 4, 1 + k), material=s.material(f"m{k}", texture=p, mode=mode), uv=SQUARE)
            self.assertEqual(len(build(s)[2].textures), kept)

    def test_sizes(self):
        def plain(w, h):
            return np.full((h, w, 4), 255, np.uint8)

        uses = [("a", plain(100, 5), None), ("b", plain(3000, 48), None), ("c", plain(64, 64), None)]
        textures, report = self.pictures(uses)
        self.assertEqual([(t.width, t.height) for t in textures], [(128, 8), (256, 64), (64, 64)])
        self.assertIn("a900a_a: 100 by 5 made 128 by 8", report["notes"])
        textures, _ = self.pictures(uses, largest=64)
        self.assertEqual([(t.width, t.height) for t in textures], [(64, 8), (64, 64), (64, 64)])

    def test_names(self):
        long = "x" * 60
        uses = [("Stone.png", shade(1), None), ("stone", shade(2), None), ("A900A_door", shade(3), None),
                (long, shade(4), None), (long, shade(5), None), ("old wall", shade(6), None)]
        textures, _ = self.pictures(uses)
        names = [t.name for t in textures]
        self.assertEqual(names[:3], ["a900a_Stone", "a900a_stone_2", "A900A_door"])
        self.assertEqual(names[5], "a900a_old_wall")
        self.assertEqual({len(n) for n in names[3:5]}, {31})
        self.assertEqual(len({n.lower() for n in names}), 6)
        textures, _ = self.pictures([("p", shade(1), None)], name="salle n\u00b01")
        self.assertEqual(textures[0].name, "salle_n_1_p")


# --- faces -------------------------------------------------------------------------------------------


class Faces(unittest.TestCase):
    def test_faces_without_area(self):
        s = hall()
        s.add("thin", ([(0, 1, 0), (1, 1, 0), (2, 1, 0)], [(0, 1, 2)]), material=s.material("string"))
        s.add("splinter", ([(0, 2, 0), (20, 2, 0.02), (40, 2, 0)], [(0, 1, 2)]))        # it closes a gap
        _, report, file = build(s)
        self.assertEqual(report["triangles"], 3)
        self.assertEqual(sorted(face[0][1] for face in drawn_faces(file.records[0])), [0, 0, 2])
        self.assertIn("thin: no face of its material string has an area, so none is drawn", report["notes"])

    def test_upright_faces_of_a_floor(self):
        s = hall(walk_mesh=False)
        riser = ([(0, 0, 0), (0, 2, 0), (0, 0, 5)], [(0, 1, 2)])
        s.add("walk", together(quad(-20, -20, 20, 20), riser))
        data, report, _ = build(s)
        self.assertIn("the room: 1 upright faces of its walk mesh are left out", report["notes"])
        self.assertEqual(len(ground.floor_of(data, ground.records(data)[0]).triangles), 2)

    def test_faces_of_a_floor(self):
        # Every one drawn upside down: a floor all the same, but for what has no area or stands upright.
        def slope(degrees):
            y = 4 * math.tan(math.radians(degrees))
            return [(30, 0, 0), (30, 0, 4), (34, y, 0)], [(0, 1, 2)]

        for more, kept in ((([(0, 0, 0), (1, 0, 0), (2, 0, 0)], [(0, 1, 2)]), 2), (slope(80), 3), (slope(89), 2)):
            s = hall(walk_mesh=False)
            vertices, faces = together(quad(-20, -20, 20, 20), more)
            s.add("walk", (vertices, [f[::-1] for f in faces]))
            data = build(s)[0]
            triangles = ground.floor_of(data, ground.records(data)[0]).triangles
            self.assertEqual(len(triangles), kept)
            for t in triangles:
                self.assertGreater(normal_of(t.corners)[1], 0)

    def test_a_floor_under_a_floor(self):
        for y, told in ((7, True), (5, False), (0, False)):        # 5 is a step up and one more, not a storey
            s = hall(walk_mesh=False)
            s.add("walk", together(quad(-20, -20, 20, 20), quad(-5, -5, 5, 5, y)))
            notes = build(s)[1]["notes"]
            self.assertEqual(any("faces of its floor lie under others" in n for n in notes), told, notes)

    def test_a_mirrored_object_keeps_its_outside(self):
        s = hall()
        s.add("crate", box(), translation=[5.0, 5.0, 5.0], scale=[-1.0, 1.0, 1.0])
        s.add("walk.001", quad(20, -5, 30, 5), scale=[1.0, 1.0, -1.0])
        data, _, file = build(s)
        faces = [f for f in drawn_faces(file.records[0]) if f[0][1] > 1]
        self.assertEqual(len(faces), 12)
        for f in faces:
            self.assertGreater(float(normal_of(f) @ (np.mean(f, 0) - 5.0)), 0, f)
        for t in ground.floor_of(data, ground.records(data)[0]).triangles:
            self.assertGreater(normal_of(t.corners)[1], 0)

    def test_lines_strips_and_fans_of_a_scene(self):
        corners = [(0, 1, 0), (0, 1, 4), (4, 1, 0), (4, 1, 4)]
        for mode, order, count in ((1, (0, 1, 2, 3), 0), (5, (0, 1, 2, 3), 2), (6, (0, 1, 3, 2), 2)):
            s = hall()
            s.add("tile", (corners, order), mode=mode)
            faces = [face for face in drawn_faces(build(s)[2].records[0]) if face[0][1] == 1]
            self.assertEqual([normal_of(face)[1] for face in faces], [16.0] * count, mode)

    def test_the_scene_a_file_opens_with(self):
        s = hall()
        s.j["scenes"].insert(0, {"nodes": []})
        s.j["scene"] = 1
        self.assertEqual(build(s)[1]["triangles"], 2)

    def textured(self, repeats, kind=None):
        """The strip ops of a square whose picture repeats so many times."""
        s = hall()
        m = s.material("m", texture=s.picture("p", shade(1)))
        extras = {"extras": {"kind": kind, "key": 5}} if kind else {}
        s.add("q", quad(0, 0, 4, 4, 1), material=m, uv=[(0, 0), (0, 1), (-repeats, 1), (-repeats, 0)], **extras)
        return {d.op for r in build(s)[2].records for d in drawn(r) if d.picture}

    def test_texture_coordinates(self):
        self.assertEqual(self.textured(31), {0x42})
        self.assertEqual(self.textured(33), {0x41})
        self.assertEqual(self.textured(127), {0x41})
        with self.assertRaisesRegex(room.RoomError, "past 128 repeats of its picture$"):
            self.textured(129)
        self.assertEqual(self.textured(15, "walluv"), {0x42})
        with self.assertRaisesRegex(room.RoomError, "past 16 repeats of its picture, the most for the kind walluv"):
            self.textured(17, "walluv")
        self.assertEqual(self.textured(3, "chgptnmat"), {0x41})

    def test_a_picture_that_is_moved_turned_and_repeated(self):
        # As a Mapping node does it (KHR_texture_transform): repeated, then turned, then moved.
        moved = {"scale": [8, 2], "rotation": math.pi / 2, "offset": [0.25, 5]}
        first, second = [(0, 0), (0, 1), (1, 1), (1, 0)], [(0, 0), (0, 3), (3, 3), (3, 0)]
        turned = [(0.25, 5), (2.25, 5), (2.25, -3), (0.25, -3)]
        for info, want in (({}, first), ({"texCoord": 1}, second),
                           ({"extensions": {"KHR_texture_transform": moved}}, turned),
                           ({"extensions": {"KHR_texture_transform": {"offset": [0.5, 0]}}},
                            [(u + 0.5, v) for u, v in first]),
                           ({"extensions": {"KHR_texture_transform": {"scale": [2, 2], "texCoord": 1}}},
                            [(2 * u, 2 * v) for u, v in second])):
            for glows in (False, True):         # whose picture is another, and may lie another way
                s = hall()
                picture = {"index": s.picture("p", shade(1)), **info}
                other = {"index": s.picture("o", shade(2)), "texCoord": 5}
                m = s.material("m", emissiveFactor=[1, 1, 1], emissiveTexture=picture,
                               pbrMetallicRoughness={"baseColorTexture": other}) if glows else \
                    s.material("m", pbrMetallicRoughness={"baseColorTexture": picture})
                s.add("q", quad(0, 0, 4, 4, 1), material=m, uv=first)
                s.j["meshes"][-1]["primitives"][0]["attributes"]["TEXCOORD_1"] = s.accessor(second, 5126, "VEC2")
                got = {(c.place[0], c.place[2]): c.uv for d in drawn(build(s)[2].records[0]) if d.picture
                       for c in d.corners}
                shift = np.round(np.array(want[0]) - got[0, 0])         # by whole pictures, which shows nowhere
                for (x, _, z), uv in zip(quad(0, 0, 4, 4, 1)[0], want):
                    np.testing.assert_allclose(np.add(got[x, z], shift), uv, atol=2e-3, err_msg=str((info, glows)))

    def test_a_picture_named_in_an_extension(self):
        s = hall()
        s.add("q", quad(0, 0, 4, 4, 1), material=s.material("m", texture=s.picture("p", shade(1))), uv=SQUARE)
        s.j["textures"][0] = {"extensions": {"EXT_texture_webp": {"source": 0}}}
        self.assertEqual([t.name for t in build(s)[2].textures], ["a900a_p"])

    def test_a_big_room(self):
        # 4,800 squares that share no corner: more vertices than a node takes, in chunks.
        squares = [quad(i, j, i + 0.5, j + 0.5) for i in range(80) for j in range(60)]
        s = Maker()
        s.add("hall", together(*squares))
        s.add("walk", quad(0, 0, 80, 60))
        _, report, file = build(s)
        nodes = [n for n in nodes_of(file.records[0]) if n.model]
        sizes = [[c.count for c in n.model.vertex_chunks] for n in nodes]
        self.assertGreater(len(nodes), 1)
        self.assertTrue(all(sum(s) <= room.NODE_VERTICES for s in sizes), sizes)
        self.assertTrue(any(len(s) > 1 for s in sizes), sizes)
        # A chunk's size is 16 bits of words, and a lit vertex is 7 of them.
        self.assertTrue(all(7 * c + 1 <= 0xFFFF for s in sizes for c in s), sizes)
        self.assertEqual(report["vertices"], 4 * 4800)
        self.assertEqual(len(drawn_faces(file.records[0])), 9600)

    def test_a_wide_room_is_cut_into_cells(self):
        # So that what is off the screen is left out. A face lies where its middle is.
        s = Maker()
        s.add("hall", together(*[quad(x, z, x + 10, z + 10) for x in range(0, 300, 10) for z in range(0, 200, 10)]))
        s.add("walk", quad(0, 0, 300, 200))
        spans = []
        for n in nodes_of(build(s)[2].records[0]):
            if n.model:
                at = np.array([v[0] for c in n.model.vertex_chunks for v in c.records])
                spans.append(np.ptp(at, axis=0)[[0, 2]])
        self.assertEqual(len(spans), 6)
        self.assertLessEqual(np.max(spans), room.CELL + 10)


# --- mld_check ---------------------------------------------------------------------------------------

POINTS = [(0.0, 0.0, 0.0), (1.0, 0.0, 0.0), (0.0, 0.0, 1.0)]
WHITE = ("material", 0x11 | 4 << 11 | 5 << 8, [0xFFFF, 0xFFFF])


def strip(corners=(0, 1, 2), op=0x40):
    uv = None if op == 0x40 else (0, 0)
    return ("strip", op, 1, [(False, [(c, uv) for c in corners])])


def bad_model(ops=None, points=POINTS, chunks=None, names=(), flags=0, **sphere):
    """A record's model of one node over one node that draws."""
    root = nw.WNode(flags, (0.0, 0.0, 0.0), (0, 0, 0), (1.0, 1.0, 1.0))
    chunks = chunks or [(0x23, 0, 0, [(p, None, 0xFFFFFFFF) for p in points])]
    model = nw.WModel(chunks, [WHITE, strip()] if ops is None else ops, **sphere)
    root.children.append(nw.WNode(0, (0.0, 0.0, 0.0), (0, 0, 0), (1.0, 1.0, 1.0), model))
    return mld_write.Model(nw.njcm([root]), nw.njtl([(n, 0) for n in names]))


def record(number=0, key=None, model=None, **more):
    more.setdefault("params", [-1, 0, 0, 0, 0, 1, 0, 0])
    return mld_write.Record("wall", number if key is None else key, number=number,
                            models=[model or bad_model()], **more)


def gvr(w=8, h=8, mipmaps=True):
    return nw.gvr_new(np.full((h, w, 4), 255, np.uint8), 0, mipmaps=mipmaps)


def patched(data, at, value, form=">I"):
    out = bytearray(data)
    struct.pack_into(form, out, at, value)
    return bytes(out)


class Check(unittest.TestCase):
    def found(self, data, sentence, touch=()):
        faults = mld_check.faults(data, touch)
        self.assertTrue(any(sentence in f for f in faults), f"{sentence!r} is not in {faults}")

    def records(self, sentence, *records, textures=()):
        self.found(mld_write.write(list(records), textures), sentence)

    def model(self, sentence, textures=(), **options):
        names = options.get("names", ())
        self.records(sentence, record(model=bad_model(**options), textures=names), textures=textures)

    def test_a_good_file(self):
        textures = [("p", gvr())]
        data = mld_write.write([record(links=[1], reveals=[1], textures=["p"],
                                       model=bad_model([WHITE, ("texture", 0x0408, 0x4000, None), strip(op=0x42)],
                                                       names=["p"])), record(1)], textures)
        self.assertEqual(mld_check.faults(data), [])
        self.assertEqual(mld_check.faults(build(hall())[0]), [])

    def test_the_records(self):
        good = mld_write.write([record()])
        self.found(good[:0x60], "past the end")
        self.found(patched(good, 0, 0), "it has no record")
        for word in (0x08, 0x0C, 0x10):
            self.found(patched(good, 0x18 + word, 0), "a list is missing")
        self.records("3 parameters, and the game reads 8", record(params=[-1, 0, 0]))
        self.records("17 links, and the game has room for 16", record(links=[0] * 17))
        self.records("links to record 1, which there is not", record(links=[1]))
        self.records("shows record 1, which there is not", record(reveals=[1]))
        self.records("record 0 (wall 0) is numbered 3", record(3, key=0))
        self.records("has the key of record 0", record(), record(1, key=0))
        self.records("a key is at most 65535", record(key=0x10000))
        self.records("the picture q is not in the file", record(model=bad_model(names=["q"]), textures=["q"]))
        two = record()
        two.models.append(bad_model(points=[(9e9, 0.0, 0.0), *POINTS[1:]]))
        self.records("it can be taken for the sky", two)

    def test_what_a_floor_hangs_on(self):
        # Its first parameter is the key of a record, and the game makes that one first; -1 and its own
        # key are none. In a circle it waits for ever (field_data_spawn_objects).
        def decks(*owners):
            return mld_write.write([record(k, key=40 + k, params=[owner] + [0] * 7,
                                           ground=[ground.write_grnd(floor(0, 0, 9, 9))])
                                    for k, owner in enumerate(owners)])

        for owners in ((-1, 40), (41, -1), (40, 40), (-1, 40, 41)):
            self.assertEqual(mld_check.faults(decks(*owners)), [], owners)
        self.found(decks(-1, 42, 41), "record 1 hangs on itself")
        self.found(decks(-1, 7), "record 1 hangs on key 7, which no record with a floor has")
        # Of a thing without a floor the game does not ask.
        self.assertEqual(mld_check.faults(mld_write.write([record(params=[7] + [0] * 7)])), [])

    def test_the_nodes(self):
        data = mld_write.write([record()])
        root, child = nodes_of(ninja.ModelFile(data).records[0])
        self.found(patched(data, root.offset, root.flags & ~0x08), "node 0: it has no model and does not say so")
        self.found(patched(data, child.offset, child.flags & ~0x10), "node 1: it has no child and does not say so")
        for bit in (14, 15, 16, 28, 29, 30):
            self.model("root flags", flags=1 << bit)
        two = [(0x23, 0, 0, [(p, None, 0) for p in POINTS]), (0x22, 0, 3, [((0.0, 0.0, 0.0), None, None)])]
        self.model("vertex chunks of more than one type", chunks=two)
        many = [(0x22, 0, k, [((0.0, 0.0, 0.0), None, None)] * 0x2000) for k in range(0, 0x8000, 0x2000)]
        self.model("32768 vertices, and a strip can name 32767", chunks=many)
        for value in (float("nan"), float("inf")):
            self.model("a vertex that is not a number", points=[(value, 0.0, 0.0), *POINTS[1:]],
                       center=[0.0, 0.0, 0.0], radius=2.0)
        dome = {"center": [0.0, 0.0, 0.0], "radius": 1000.0}
        self.model("a radius of 1000: from 1000 it can be taken for the sky", **dome)
        self.assertEqual(mld_check.faults(mld_write.write([record(model=bad_model(**dome))]), radius=None), [],
                         "a battle stage's sky is one")
        self.model("vertices outside its bounding sphere", center=[0.0, 0.0, 0.0], radius=0.95)
        corners = box()[0]
        self.model("8 vertices at 8 places", points=corners)
        self.model("24 vertices at 8 places", points=corners * 3)
        # A box to touch is one.
        self.assertEqual(mld_check.faults(mld_write.write([record(model=bad_model(points=corners))]), ("wall",)), [])

    def test_the_strips(self):
        # Once in the middle of a polygon list and once at its end.
        textured = ("texture", 0x0408, 0x4000, None)
        more = [WHITE, strip()]
        for after in ([], more):
            with self.subTest(last=not after):
                self.model("a strip chunk 0x40 without strips", ops=[WHITE, ("strip", 0x40, 0, []), *after])
                self.model("textured strips, and the model has no texture list", ops=[WHITE, strip(op=0x42), *after])
                self.model("a strip of fewer than 3 corners", ops=[WHITE, strip((0, 1)), *after])
                self.model("a strip names vertex 3 of 3", ops=[WHITE, strip((0, 1, 3)), *after])
                if after:
                    self.model("a texture chunk that no strip chunk follows", ops=[WHITE, textured, *after])
                else:
                    # The drawer reads over the end mark that follows it, so the file cannot be read.
                    self.model("past the end", ops=[WHITE, textured])
                self.model("a strip chunk with picture 1 of 1", names=["p"], textures=[("p", gvr())],
                           ops=[WHITE, ("texture", 0x0408, 0x4001, None), strip(op=0x42), *after])

    def test_a_skin_over_two_nodes(self):
        """The last node draws the vertices the others laid down, each at a place of its own."""
        def faults(first, kind, ops, own=()):
            root, hand, skin = (nw.WNode(0, (0.0, 0.0, 0.0), (0, 0, 0), (1.0, 1.0, 1.0)) for _ in range(3))
            word = {0x29: lambda k: None, 0x2C: lambda k: 0xFF << 16 | k + first}[kind]
            corners = [(p, (0.0, 1.0, 0.0), word(k)) for k, p in enumerate(POINTS)]
            hand.model = nw.WModel([(kind, 0, 0 if kind == 0x2C else first, corners)], [])
            skin.model = nw.WModel(list(own), ops)
            root.children = [hand, skin]
            return mld_check.faults(mld_write.write([record(model=mld_write.Model(nw.njcm([root]), nw.njtl([])))]))

        for kind in (0x29, 0x2C):
            for first in (0, 5):
                with self.subTest(kind=kind, first=first):
                    self.assertEqual(faults(first, kind, [WHITE, strip((first, first + 1, first + 2))]), [])
                    found = faults(first, kind, [WHITE, strip((first, first + 1, first + 3))])
                    self.assertEqual(len(found), 1)
                    self.assertIn(f"a strip names vertex {first + 3}, which no node up to it gives", found[0])
        # A node with vertices of its own from 0 draws those and no others.
        own = [(0x29, 0, 0, [(p, (0.0, 1.0, 0.0), None) for p in POINTS])]
        self.assertIn("a strip names vertex 5 of 3", faults(5, 0x29, [WHITE, strip((0, 1, 5))], own)[0])

    def test_the_depth(self):
        def tree(children):
            node = nw.WNode(0, (0.0, 0.0, 0.0), (0, 0, 0), (1.0, 1.0, 1.0))
            node.children = children
            return node

        def faults(root):
            return mld_check.faults(mld_write.write([record(model=mld_write.Model(nw.njcm([root]), nw.njtl([])))]))

        line = tree([])
        for _ in range(59):
            line = tree([line])
        for root, told in ((line, []), (tree([line]), ["its nodes hang 60 deep"]),
                           (tree([tree([]) for _ in range(70)]), [])):      # beside each other they are not deep
            self.assertEqual([f.split(": ")[1].split(",")[0] for f in faults(root) if "deep" in f], told)
        # The game looks for a box to touch right under the root.
        eight = nw.WModel([(0x23, 0, 0, [(p, None, 0xFFFFFFFF) for p in box()[0]])], [WHITE, strip()])
        crate = nw.WNode(0, (0.0, 0.0, 0.0), (0, 0, 0), (1.0, 1.0, 1.0), eight)
        self.assertEqual(len(faults(tree([crate]))), 1)
        self.assertEqual(faults(tree([tree([crate])])), [])

    def test_the_pictures(self):
        self.records("two textures named P", record(), textures=[("p", gvr()), ("P", gvr())])
        self.records("texture p is not a GVR picture", record(), textures=[("p", bytes(64))])
        self.records("texture p is 24 by 8: its sides are powers of two", record(), textures=[("p", gvr(24, 8))])
        self.records("texture p is 4 by 4", record(), textures=[("p", gvr(4, 4))])
        self.records("texture p is 2048 by 8", record(), textures=[("p", gvr(2048, 8, mipmaps=False))])
        self.records("texture p is cut short", record(), textures=[("p", gvr(32, 32)[:-32])])

    def test_summary(self):
        self.assertEqual(mld_check.summary(["a\nb"] + ["c"] * 6), "a b\nc\nc\nc\nc\nand 2 more")


class Bundled(unittest.TestCase):
    def test_every_room_of_the_bundled_mods(self):
        """Those written whole. A copy of the disc's with a patch (a .from) is not here, nor is an island
        for the world map (test_island.py)."""
        for path in glob.glob(os.path.join(ROOT, "assets", "mods", "*", "files", "field", "a[0-9]*.mld")):
            with self.subTest(path=os.path.relpath(path, ROOT)), open(path, "rb") as f:
                self.assertEqual(mld_check.faults(f.read(), (room.TOUCH_KIND,)), [])


# --- walk --------------------------------------------------------------------------------------------


def floor(x0, z0, x1, z1, y=0.0, flags=0, y1=None):
    """Faces of a floor whose height goes from y at x0 to y1 at x1."""
    y1 = y if y1 is None else y1
    a, b, c, d = (x0, y, z0), (x0, y, z1), (x1, y1, z1), (x1, y1, z0)
    return [ground.Triangle((a, b, c), flags), ground.Triangle((a, c, d), flags)]


def floors(*meshes, linked=True, ones=None):
    """walk.Room of a file with a record for each list of faces."""
    records = [mld_write.Record("ground", k, number=k, params=[-1] + [0] * 7, ground=[ground.write_grnd(faces)],
                                links=[n for n in range(len(meshes)) if n != k] if linked else [])
               for k, faces in enumerate(meshes)]
    return walk.Room(mld_write.write(records), ones)


def farthest(found):
    return max(p[0] for p in found.values())


class Walk(unittest.TestCase):
    def test_the_edge_of_a_floor(self):
        r = floors(floor(-20, -20, 20, 20))
        mesh = r.meshes[0]
        self.assertTrue(r.fits(mesh, 0, 0, 13.1, 0.0))
        self.assertFalse(r.fits(mesh, 0, 0, 13.3, 0.0), "the player stands less than 6.8 from the edge they face")
        self.assertTrue(r.fits(mesh, 0, 0, 13.3, math.pi))
        self.assertTrue(r.fits(mesh, 13.1, 0, 0, math.pi / 2))
        self.assertFalse(r.fits(mesh, 13.3, 0, 0, math.pi / 2))
        self.assertFalse(r.fits(mesh, 0, 4, 0, 0.0), "from a floor more than a step below")
        self.assertEqual(r.walk((40, 0, 0)), {})
        self.assertEqual(floors(floor(-20, -20, 20, 20, flags=2)).walk((0, 0, 0)), {}, "a wall is no place to start")

    def test_where_the_feet_are(self):
        # In the corner between two ways the player fits only facing slantwise, with a foot on either.
        r = floors(floor(-3, -1, 20, 3) + floor(-1, 3, 3, 20))
        self.assertEqual([k for k in range(8) if r.fits(r.meshes[0], 0, 0, 0, k * math.pi / 4)], [1])
        self.assertIn((1, 0, 0, r.meshes[0]), r.walk((-2, 0, 0)), "to get somewhere they may face any way there")
        # With a foot over a drop or on a wall they do not fit.
        for beyond in (floor(5, -20, 30, 20, -5), floor(5, -20, 30, 20, flags=2)):
            r = floors(floor(-20, -20, 5, 20), beyond)
            self.assertFalse(r.fits(r.meshes[0], 0, 0, 0, math.pi / 2))
            self.assertTrue(r.fits(r.meshes[0], 0, 0, 0, -math.pi / 2))

    def test_the_floor_that_answers(self):
        r = floors(floor(-20, -20, 20, 20) + floor(-5, -5, 5, 5, 12))
        self.assertEqual(r.meshes[0].height(0.5, 0.25), (12.0, False), "the upper of two")
        # The mesh the player stands on answers first, and with a wall that is the answer.
        r = floors(floor(-20, -20, 20, 20, flags=2), floor(-20, -20, 20, 20, 1))
        self.assertIsNone(r.floor(r.meshes[0], 0.5, 0.25))
        self.assertEqual(r.floor(r.meshes[1], 0.5, 0.25)[1], 1.0)
        # A face that looks down or stands upright never answers.
        faces = [ground.Triangle(t.corners[::-1], 0) for t in floor(-20, -20, 20, 20)]
        faces.append(ground.Triangle(((0, 0, 0), (0, 0, 5), (0, 5, 0)), 0))
        for z in (0.25, 2.0):
            self.assertIsNone(floors(faces).meshes[0].height(0.0, z))

    def test_sixteen_links_and_no_more(self):
        r = floors(*[floor(20 * k, 0, 20 * k + 20, 9) for k in range(19)])
        self.assertEqual([len(m.links) for m in r.meshes], [16] * 19)

    def test_a_record_that_is_turned(self):
        # Scaled, then turned about x, then about y, then moved: the point above it comes out ahead (+x).
        m = walk.record_matrix((10, 20, 30), (90, 90, 0), (2, 2, 2))
        np.testing.assert_allclose(m @ [0, 1, 0, 1], [12, 20, 30, 1], atol=1e-9)

    def test_steps(self):
        for height, far in ((3.0, True), (3.2, False)):
            reached = floors(floor(-20, -10, 0, 10) + floor(0, -10, 20, 10, height)).walk((-10, 0, 0))
            self.assertEqual(farthest(reached) > 0, far, height)

    def test_a_slope(self):
        # The stride of 1.7 units may rise 3. It goes to a foot, so aslant: 1.46 of it up the slope.
        for rise, up in ((2.0, True), (2.1, False)):
            r = floors(floor(-20, -10, 0, 10) + floor(0, -10, 20, 10, 0, y1=20 * rise))
            self.assertEqual(r.fits(r.meshes[0], 8, 8 * rise, 0, math.pi / 2), up, rise)
        r = floors(floor(-20, -10, 0, 10) + floor(0, -10, 20, 10, 0, y1=34))
        self.assertGreater(farthest(r.walk((-10, 0, 0))), 9)

    def test_a_bridge_low_over_a_floor(self):
        # A canal between two banks, a bridge over it, its bed, and a ramp down to that; and in a mirror, so
        # that the bed and the bridge are come upon in the other order.
        for way in (1, -1):
            def part(x0, z0, x1, z1, *y, **up):
                near, far = sorted((way * z0, way * z1))
                return floor(x0, near, x1, far, *y, **up)

            r = floors(part(15, -40, 60, 40, 10), part(-60, -40, -15, 40, 10), part(-15, -5, 15, 5, 10),
                       part(-15, -40, 15, 60), part(15, 40, 45, 60, 0, y1=10) + part(45, 40, 60, 60, 10))
            for x in (30, -30):
                reached = r.walk((x, 10, 0)).values()
                self.assertEqual({p[3] for p in reached}, set(r.meshes), "one is taken for never walked on")
                self.assertEqual({p[0] > 0 for p in reached if abs(p[0]) > 50}, {True, False}, "the other bank")

    def test_a_passage(self):
        for width, through in ((8.2, True), (7.8, False)):
            faces = floor(-40, -10, -20, 10) + floor(-20, -width / 2, 20, width / 2) + floor(20, -10, 40, 10)
            self.assertEqual(farthest(floors(faces).walk((-30, 0, 0))) > 25, through, width)

    def barred(self, flags, ones=None):
        """Whether a strip of faces with this flags value across a floor stops the player."""
        faces = floor(-20, -10, -2, 10) + floor(-2, -10, 2, 10, flags=flags) + floor(2, -10, 20, 10)
        return farthest(floors(faces, ones=ones).walk((-10, 0, 0))) <= 2

    def test_barred_faces_by_their_code(self):
        self.assertTrue(self.barred(2, ONES))
        self.assertFalse(self.barred(1, ONES), "one of the two bits is enough")
        self.assertFalse(self.barred(30, ONES))
        self.assertTrue(self.barred(2))         # without the table, any ones digit bars

    def test_barred_faces_by_their_material(self):
        for more, stops in (({}, False), ({"name": "wall"}, True), ({"name": "wall.002"}, True),
                            ({"name": "carpet", "extras": {"ground_flags": 2}}, True),
                            ({"name": "wall", "extras": {"ground_flags": 30}}, False)):
            s = Maker()
            s.add("hall", quad(-20, -10, 20, 10))
            s.add("walk", together(quad(-20, -10, -2, 10), quad(2, -10, 20, 10)))
            s.add("walk.001", quad(-2, -10, 2, 10), material=s.material(**{"name": "floor", **more}))
            data, _ = room.build(s.data(), "a900a", ONES)
            reached = walk.Room(data, ONES).walk((-10, 0, 0))
            self.assertEqual(farthest(reached) <= 2, stops, more)

    def test_a_bridge_over_a_floor(self):
        ramp = floor(20, 0, 44, 12, 0, y1=12) + floor(44, -20, 56, 12, 12) + floor(-20, -20, 44, -8, 12)
        for linked in (True, False):
            r = floors(floor(-20, -20, 20, 20), ramp, linked=linked)
            reached = r.walk((0, 0, 0))
            above = [p for p in reached.values() if p[1] > 11 and p[0] < 0]
            self.assertEqual(bool(above), linked)
            self.assertEqual(farthest(reached) > 20, linked)
            under = [p for p in reached.values() if p[1] == 0 and p[0] < 0 and p[2] < -8]
            self.assertTrue(under, "the floor under the bridge is gone")

    def test_a_floor_the_player_never_gets_onto_is_told(self):
        ramp = together(quad(20, -4, 36, 4, 0.0), quad(36, -20, 50, 20, 8.0))
        ramp = ([(x, 8.0 * (x - 20) / 16 if x < 36 else y, z) for x, y, z in ramp[0]], ramp[1])

        def lines_of(*floors, extra=None):
            s = Maker()
            s.add("hall", quad(-20, -20, 50, 20))
            for k, faces in enumerate(floors):
                s.add(f"walk.{k:03d}", faces)
            bridge = s.add("bridge", extras={"kind": "ground", "key": 12})
            s.add("walk.900", ramp, parent=bridge)
            if extra:
                extra(s)
            data, report = room.build(s.data(), "a900a", ONES)
            _, _, lines, problems = room.check(data, ((0.0, 0.0, 0.0), 0.0), ONES)
            self.assertEqual(problems, [])
            return [line for line in lines if line.startswith("note: ")]

        # The floor goes on under the ramp and answers there, or it is cut away.
        told, = lines_of(quad(-20, -20, 50, 20))
        self.assertIn("the player never gets onto the floor of ground 12. Where a bridge", told)
        around = [quad(-20, -20, 20, 20), quad(20, -20, 36, -4), quad(20, 4, 36, 20), quad(36, -20, 50, 20)]
        self.assertEqual(lines_of(*around), [])

        def ceiling(s):
            sky = s.add("sky", extras={"kind": "ground", "key": 13})
            s.add("walk.901", quad(-20, -20, 50, 20, 60.0), parent=sky, material=s.material("ceiling"))
            pit = s.add("pit", extras={"kind": "ground", "key": 14})
            s.add("walk.902", quad(-20, -20, 50, 20, -60.0), parent=pit, material=s.material("wall"))

        self.assertEqual(lines_of(*around, extra=ceiling), [], "nobody is to walk on a ceiling or a wall")

    def test_links_stop_at_one_that_is_not_there(self):
        r = walk.Room(mld_write.write(
            [mld_write.Record("ground", 0, number=0, ground=[ground.write_grnd(floor(0, 0, 9, 9))], links=[5, 1]),
             mld_write.Record("ground", 1, number=1, ground=[ground.write_grnd(floor(9, 0, 18, 9))])]))
        self.assertEqual(r.meshes[0].links, [])

    def test_things_reached_and_not(self):
        s = hall()
        for name, x, z, y in (("touch.3000", 22.0, 0.0, 1.0), ("touch.6999", -10.0, 0.0, 1.0),
                              ("touch.4999", 40.0, 0.0, 1.0), ("touch.3001", 0.0, 10.0, 30.0),
                              ("touch.5000", 5.0, 5.0, 1.0)):
            s.add(name, box(), translation=[x, y, z])
        data, report = room.build(s.data(), "a900a")
        found, reached, lines, problems = room.check(data, report["start"])
        self.assertTrue(lines[0].startswith("walk: from the start the player gets to "), lines)
        self.assertEqual([line.split(":")[0] for line in lines[1:]], ["touch.3000", "touch.6999"])
        self.assertEqual([p.split(":")[0] for p in problems], ["touch.4999", "touch.3001", "touch.5000"])
        self.assertIn("the nearest they come is 19.0 units", problems[0])
        self.assertIn("keys 3000 to 4999 (pressing A) and 6000 to 6999", problems[2])
        by_key = {b.key: b for b in found.boxes}
        self.assertLessEqual(found.reach(by_key[3000], reached).distance, walk.REACH)
        self.assertIsNone(found.reach(by_key[4999], reached))
        # Facing east the player gets no further than x 12, so of boxes beyond the edge at 20, one
        # that begins 9 ahead of there is the last.
        def beyond(x):
            return walk.Box("goscript", 1, [(x + dx, y, -5 + z) for dx in (0, 2) for y in (0, 2) for z in (-1, 1)])

        self.assertIsNotNone(found.reach(beyond(21.0), reached))
        self.assertIsNone(found.reach(beyond(21.2), reached))

        # The player is about 12 tall, and reaches nothing that lies under their feet.
        for low, high, can in ((11.5, 14, True), (12.5, 14, False), (-3, 0.5, True), (-3, -0.5, False)):
            over = walk.Box("goscript", 1, [(x, y, z) for x in (0, 2) for y in (low, high) for z in (9, 11)])
            self.assertEqual(found.reach(over, reached) is not None, can, (low, high))

    def test_which_volumes_there_are_to_touch(self):
        # Eight corners, or 24 at eight places (collision_list_from_tree).
        corners = box()[0]
        for points, count in ((corners, 1), (corners * 3, 1), (corners * 2, 0), (corners[:7], 0)):
            data = mld_write.write([record(model=bad_model(points=points))])
            self.assertEqual(len(walk.Room(data).boxes), count, len(points))

    def test_the_keys_a_touch_answers_for(self):
        s = hall()
        for k, key in enumerate((2999, 3000, 4999, 5000, 5999, 6000, 6999, 7000)):
            s.add(f"touch.{key}", box(), translation=[3.0 * k - 10, 1.0, 5.0])
        data, report = room.build(s.data(), "a900a")
        self.assertEqual([p.split(":")[0] for p in room.check(data, report["start"])[3]],
                         ["touch.2999", "touch.5000", "touch.5999", "touch.7000"])

    def test_the_start(self):
        data = room.build(hall().data(), "a900a")[0]
        for start, why in ((None, "no start: add an empty named `start`"),
                           (((50.0, 0.0, 0.0), 0.0), "the start (50, 0, 0) is not on the floor"),
                           (((0.0, 3.5, 0.0), 0.0), "the start is at height 3.5 and the floor there at 0"),
                           (((0.0, 0.0, 18.0), 0.0), "the player does not fit at the start facing 0: they need "
                                                     "floor 6.8 units ahead and 4 to each side")):
            problems = room.check(data, start)[3]
            self.assertTrue(any(why in p for p in problems), problems)
        for start in (((0.0, 0.0, 18.0), 180.0), ((0.0, 2.5, 0.0), 0.0)):
            self.assertEqual(room.check(data, start)[3], [])

    def test_the_decompiled_codes(self):
        with tempfile.TemporaryDirectory() as folder:
            path = os.path.join(folder, "codes.c")
            self.assertIsNone(ground.decompiled_ones(path))
            with open(path, "w") as f:
                f.write("u16 ground_attribute_ones_codes[10] = { 0, 0x4000, 0x4800, 3, 4, 5, 6, 7, 8, 9 };\n")
            self.assertEqual(ground.decompiled_ones(path), (0, 0x4000, 0x4800, 3, 4, 5, 6, 7, 8, 9))
            with open(path, "w") as f:
                f.write("u16 ground_attribute_ones_codes[10] = { 1, 2 };\n")
            self.assertIsNone(ground.decompiled_ones(path))


# --- the commands ------------------------------------------------------------------------------------


class Commands(unittest.TestCase):
    def setUp(self):
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        self.folder = folder.name

    def path(self, name, data=None):
        path = os.path.join(self.folder, name)
        if data is not None:
            with open(path, "wb") as f:
                f.write(data)
        return path

    def run_models(self, *args, **env):
        """What models.py does with these words, run in this process to save the time of a new one."""
        out, err = io.StringIO(), io.StringIO()
        with mock.patch.object(sys, "argv", [MODELS, *args]), mock.patch.dict(os.environ, env), \
                redirect_stdout(out), redirect_stderr(err):
            try:
                models.main()
                code = 0
            except SystemExit as e:
                code = e.code
                if isinstance(code, str):       # a last word, which Python writes and ends with 1
                    print(code, file=sys.stderr)
                    code = 1
        return SimpleNamespace(returncode=code, stdout=out.getvalue(), stderr=err.getvalue())

    def test_a_good_room(self):
        # With bare names, as the guide gives them.
        self.path("good.glb", hall().data())
        done = subprocess.run([sys.executable, MODELS, "room", "good.glb", "-o", "a900a.mld", "--plan", "plan.png"],
                              capture_output=True, text=True, cwd=self.folder)
        out = self.path("a900a.mld")
        self.assertEqual((done.returncode, done.stderr), (0, ""), done.stdout)
        self.assertIn("a900a: 2 triangles", done.stdout)
        self.assertIn("script: route_command_kind1(0, 0, 0, -5, 0)", done.stdout)
        self.assertTrue(os.path.getsize(self.path("plan.png")) > 0)
        with open(out, "rb") as f:
            self.assertEqual(mld_check.faults(f.read()), [])
        done = self.run_models("walk", out, "--start", "0", "0", "0", "0")
        self.assertEqual((done.returncode, done.stderr), (0, ""), done.stdout)

    def test_the_folder_is_made(self):
        # For a room that is written, and for no other.
        for scene, made in ((hall(), True), (hall(walk_mesh=False), False)):
            out = self.path(f"mod {made}/files/field/a900a.mld")
            self.run_models("room", self.path("s.glb", scene.data()), "-o", out)
            self.assertEqual((os.path.exists(out), os.path.exists(self.path(f"mod {made}"))), (made, made))

    def test_what_the_options_do(self):
        s = hall()
        poster = s.material("m", texture=s.picture("p", np.full((128, 128, 4), 255, np.uint8)))
        s.add("poster", quad(0, 0, 4, 4, 1), material=poster, uv=SQUARE)
        out = self.path("out.mld")
        done = self.run_models("room", self.path("s.glb", s.data()), "-o", out, "--name", "a901b",
                               "--start", "5", "0", "-6", "90", "--texture-size", "64", "--cell", "4")
        self.assertEqual((done.returncode, done.stderr), (0, ""), done.stdout)
        self.assertIn("a901b: 4 triangles", done.stdout)
        self.assertIn("note: a901b_p: 128 by 128 made 64 by 64\n", done.stdout)
        self.assertIn("script: route_command_kind1(0, 5, 0, -6, 90)\n", done.stdout)
        with open(out, "rb") as f:
            data = f.read()
        self.assertEqual([(t.name, t.width) for t in ninja.ModelFile(data).textures], [("a901b_p", 64)])
        cells = struct.unpack_from(">hh", data, ground.records(data)[0].items[0] + 0x10 + 0x14)
        self.assertEqual(cells, (4, 4))

    def test_which_faces_are_walls_by_the_games_own_table(self):
        dol = self.path("main.dol", struct.pack(">30H", *ONES, *ground.TENS, *ground.HUNDREDS))
        s = Maker()
        s.add("hall", quad(0, -10, 100, 10))
        for k, material in enumerate((None, {"name": "sill", "extras": {"ground_flags": 1}}, None, {"name": "wall"},
                                      None)):
            s.add(f"walk.{k}", quad(20 * k, -10, 20 * k + 20, 10), material=material and s.material(**material))
        s.add("touch.4000", box(), translation=[50.0, 1.0, 0.0])
        s.add("touch.4001", box(), translation=[90.0, 1.0, 0.0])
        out, start = self.path("a900a.mld"), ("--start", "10", "0", "0", "90", "--dol", dol)
        for done in (self.run_models("room", self.path("s.glb", s.data()), "-o", out, *start),
                     self.run_models("walk", out, *start)):
            self.assertIn("touch.4000: reached from", done.stdout)
            self.assertTrue(done.stderr.startswith("problem: touch.4001: the player cannot reach it"), done.stderr)
            self.assertEqual(done.returncode, 1)

    def test_a_room_that_cannot_be_played(self):
        s = hall()
        s.add("touch.4000", box(), translation=[50.0, 1.0, 0.0])
        out = self.path("a900a.mld")
        done = self.run_models("room", self.path("far.glb", s.data()), "-o", out)
        self.assertEqual(done.returncode, 1, done.stdout)
        self.assertTrue(done.stderr.startswith("problem: touch.4000: the player cannot reach it"), done.stderr)
        self.assertTrue(os.path.exists(out))
        done = self.run_models("walk", out, "--start", "0", "0", "0", "0")
        self.assertEqual(done.returncode, 1)
        self.assertIn("problem: touch.4000", done.stderr)

    def one_line(self, done, why):
        self.assertEqual(done.returncode, 1, done.stdout)
        self.assertNotIn("Traceback", done.stderr)
        self.assertEqual(len(done.stderr.strip().splitlines()), 1, done.stderr)
        self.assertIn(why, done.stderr)

    def test_errors(self):
        out = self.path("a900a.mld")
        flat = self.path("flat.glb", hall(walk_mesh=False).data())
        self.one_line(self.run_models("room", flat, "-o", out), "room: the scene has no floor to walk on")
        for option in ("--bake", "--detail", "--least"):
            self.one_line(self.run_models("room", flat, "-o", out, option, "1"), "need the .blend")
        for name in ("none.glb", "none.blend"):
            self.one_line(self.run_models("room", self.path(name), "-o", out), f"{name}: no such file")
        self.one_line(self.run_models("room", self.path("x.glb", b"not one"), "-o", out), "not a binary glTF")
        for none in ("nan", "inf"):
            self.one_line(self.run_models("room", self.path("g.glb", hall().data()), "-o", out, "--start", "0", none,
                                          "0", "0"), "--start takes four numbers")
        blend = self.path("x.blend", b"nor this")
        self.one_line(self.run_models("room", blend, "-o", out, "--blender", self.path("nowhere"), PATH="",
                                      BLENDER=""), "no Blender found")
        done = self.run_models("room", blend, "-o", out, "--blender", sys.executable)
        self.assertEqual(done.returncode, 1)
        self.assertIn("room: Blender could not run room_blend.py:\n", done.stderr)
        self.assertFalse(os.path.exists(out))

    def test_what_blender_is_asked(self):
        blend, asked = self.path("s.blend", b""), []

        def blender(given, script, args, scene):
            asked.append((given, os.path.basename(script), args[1:], scene))
            self.path(args[0], hall().data())
            return "Info: saved\nbaked: 4 corners\nsides: a wall\nInfo: all done\nnote: a lamp\n"

        with mock.patch.object(room, "run_blender", blender):
            for options in ((), ("--bake", "9", "--detail", "5", "--least", "0")):
                done = self.run_models("room", blend, "-o", self.path("a900a.mld"), "--blender", "mine", *options)
                self.assertEqual((done.returncode, done.stderr), (0, ""))
                self.assertTrue(done.stdout.startswith("baked: 4 corners\nsides: a wall\nnote: a lamp\n"
                                                       "a900a: 2 triangles"), done.stdout)
        self.assertEqual(asked, [("mine", "room_blend.py", options, blend) for options in
                                 ([], ["--bake", 9, "--detail", 5.0, "--least", 0.0])])

    def test_names_in_other_letters(self):
        name, room_file = "kinry\u016b", self.path("a900a.mld")
        # Blender writes UTF-8, whatever the system's own set is. In C's there are no such letters.
        script = self.path("say.py", f"import sys\nsys.stdout.buffer.write({ascii(name)}.encode())\n".encode())
        ask = "import sys, room; print(ascii(room.run_blender(sys.executable, sys.argv[1], [])))"
        plain = {**os.environ, "LC_ALL": "C", "PYTHONCOERCECLOCALE": "0"}
        done = subprocess.run([sys.executable, "-X", "utf8=0", "-c", ask, script], capture_output=True, text=True,
                              cwd=os.path.dirname(MODELS), env=plain)
        self.assertEqual(done.stdout.strip(), ascii(name), done.stderr)
        # What is told of a thing of that name goes into a file or a pipe on Windows as well.
        s = hall()
        s.add(name, quad(-2, -2, 2, 2), extras={"key": 5})
        done = subprocess.run([sys.executable, MODELS, "room", self.path("k.glb", s.data()), "-o", room_file],
                              capture_output=True, env={**os.environ, "PYTHONIOENCODING": "cp1252"})
        self.assertEqual((done.returncode, done.stderr), (0, b""))
        self.assertIn(b"note: kinry\\u016b: it has `key` and no `kind`", done.stdout)

    def test_an_old_blender_is_told_so(self):
        script = os.path.join(os.path.dirname(MODELS), "room_blend.py")
        spec = importlib.util.spec_from_file_location("inside", script)
        inside = importlib.util.module_from_spec(spec)
        old = SimpleNamespace(app=SimpleNamespace(version=(4, 0, 2), version_string="4.0.2"))
        with mock.patch.dict(sys.modules, bpy=old, mathutils=SimpleNamespace(Matrix=None, Vector=None)):
            spec.loader.exec_module(inside)
        with self.assertRaises(SystemExit) as told:
            inside.run(["out.glb"], "room_blend.py", "a scene", 8.0, None, None)
        self.assertEqual(str(told.exception), "this needs Blender 4.2 or newer, and this one is 4.0.2")

    def test_which_blender(self):
        with mock.patch.object(shutil, "which", lambda name: name), mock.patch.dict(os.environ, BLENDER="mine"):
            self.assertEqual((room.find_blender("given"), room.find_blender()), ("given", "mine"))
            del os.environ["BLENDER"]
            self.assertEqual(room.find_blender(), "blender")

    def test_script_lines(self):
        for heading, eye in ((0, "0, 23, -27"), (90, "-27, 23, 0"), (180, "0, 23, 27"), (270, "27, 23, 0")):
            s = Maker()
            s.add("hall", quad(-9, -9, 9, 9))
            s.add("walk", quad(-9, -9, 9, 9))
            s.add("start", translation=[1.0, 0.0, 2.5], rotation=about_y(heading))
            s.add("view", camera=0, translation=[4.0, 5.0, 6.0])
            report = room.build(s.data(), "a900a")[1]
            self.assertEqual(room.script_lines(report), [
                f"route_command_kind1(0, 1, 0, 2.5, {heading})", f"camera_effect1_vector28({eye}, 0)",
                "camera_effect5(4, 5, 6, none, none, none, 0)  -- or stay at view"])


# --- Blender -----------------------------------------------------------------------------------------


@functools.lru_cache(None)
def a_blender():
    """$BLENDER as it is; the path's when it is new enough, for Linux systems come with old ones;
    or this Python when it has the module."""
    given, found = os.environ.get("BLENDER"), shutil.which("blender")
    if given and shutil.which(given):
        return given
    if found:
        said = subprocess.run([found, "--version"], stdout=subprocess.PIPE, text=True).stdout
        version = re.match(r"Blender (\d+)\.(\d+)", said)
        if version and tuple(map(int, version.groups())) >= room_names.BLENDER:
            return found
    return sys.executable if importlib.util.find_spec("bpy") else None


NO_BLENDER = "no Blender, or an old one: set $BLENDER, or run with a Python that has bpy"

# Blender's z is up and the game's y: (x, y, z) here is (x, z, -y) in the room.
MESHES = """
import math
import sys
import bpy

bpy.ops.wm.read_factory_settings(use_empty=True)


def mesh(name, points, faces, into=None, **properties):
    me = bpy.data.meshes.new(name)
    me.from_pydata(points, [], faces)
    ob = bpy.data.objects.new(name, me)
    (into or bpy.context.scene.collection).objects.link(ob)
    for key, value in properties.items():
        ob[key] = value
    return ob


def level(name, x0, y0, x1, y1, z, into=None, **properties):
    return mesh(name, [(x0, y0, z), (x1, y0, z), (x1, y1, z), (x0, y1, z)], [(0, 1, 2, 3)], into, **properties)


def add(name, data, x, y, z, **settings):
    ob = bpy.data.objects.new(name, data)
    ob.location = x, y, z
    for key, value in settings.items():
        setattr(ob, key, value)
    bpy.context.scene.collection.objects.link(ob)
    return ob


def material(name, shader="ShaderNodeBsdfPrincipled", **inputs):
    m = bpy.data.materials.new(name)
    if not m.node_tree:
        m.use_nodes = True
    m.node_tree.nodes.clear()
    node, out = m.node_tree.nodes.new(shader), m.node_tree.nodes.new("ShaderNodeOutputMaterial")
    m.node_tree.links.new(node.outputs[0], out.inputs["Surface"])
    for key, value in inputs.items():
        node.inputs[key].default_value = value
    return m


def upright(name, a, b, height, z=0.0):
    "Its front looks to the right of a walk from a to b."
    return mesh(name, [(*a, z), (*b, z), (*b, z + height), (*a, z + height)], [(0, 1, 2, 3)])


def block(name, x0, y0, z0, x1, y1, z1):
    p = [(x, y, z) for z in (z0, z1) for y in (y0, y1) for x in (x0, x1)]
    return mesh(name, p, [(0, 2, 3, 1), (4, 5, 7, 6), (0, 1, 5, 4), (1, 3, 7, 5), (3, 2, 6, 7), (2, 0, 4, 6)])
"""

SCENE = MESHES + """
level("floor", -40, -40, 40, 40, 0.0)
level("walk", -40, -40, 40, 40, 0.5)            # above the drawn floor, so that it could shade it
upright("north", (-40, 40), (40, 40), 30)       # faces into the room
upright("east", (40, -40), (40, 40), 30)        # drawn inside out: faces away from it
upright("banner", (-10, 5), (10, 5), 10, 8)     # seen from both sides
upright("poster", (-30, 39.9), (-20, 39.9), 10, 8)      # nobody can look at its back
block("post", -42, 38, -1, -38, 42, 32)         # round the corner where the north wall begins
block("touch.4000", 8, -28, 1, 16, -20, 9)      # over a part of the floor
ghost = block("ghost", -5, -5, 2, 5, 5, 6)
ghost.hide_render = True
for where, energy in (((10, -24, 22), 14000.0), ((-27, 30, 14), 5000.0)):    # the second by the post
    lamp = bpy.data.lights.new("lamp", "POINT")
    lamp.energy = energy
    lamp.shadow_soft_size = 0.5
    ob = bpy.data.objects.new("lamp", lamp)
    ob.location = where
    bpy.context.scene.collection.objects.link(ob)
bpy.ops.wm.save_as_mainfile(filepath=sys.argv[-1])
"""

LEAST, DETAIL = 0.15, 11.0      # neither is what room_blend.py takes unasked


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
            said = io.StringIO()
            with redirect_stdout(said):
                cls.glb = room.scene_bytes(blend, a_blender(), bake=8, detail=DETAIL, least=LEAST)
        cls.said = said.getvalue()
        cls.g = gltf_import.Glb(cls.glb)

    def mesh(self, name):
        """(positions, colours as light, triangles) of an object, in the room."""
        scene = room.Scene(self.glb)
        for node, matrix in scene.room.look:
            if self.g.nodes[node].get("name") == name:
                place, colour, faces, at = [], [], [], 0
                for prim in self.g.j["meshes"][self.g.nodes[node]["mesh"]]["primitives"]:
                    pos, _, _, _, _, _, tris = gltf_import.primitive_arrays(self.g, prim)
                    c = self.g.accessor(prim["attributes"]["COLOR_0"])
                    c = c.astype(float) if c.dtype.kind == "f" else c / float(np.iinfo(c.dtype).max)
                    place.append(pos @ matrix[:3, :3].T + matrix[:3, 3])
                    colour.append(c[:, :3])
                    faces += (tris + at).tolist()
                    at += len(pos)
                return np.vstack(place), np.vstack(colour), np.array(faces)
        self.fail(f"{name} is not drawn")

    def normals(self, name):
        place, _, faces = self.mesh(name)
        n = np.cross(place[faces[:, 1]] - place[faces[:, 0]], place[faces[:, 2]] - place[faces[:, 0]])
        return place[faces].mean(1), n / np.linalg.norm(n, axis=1, keepdims=True), n

    def test_a_wall_drawn_inside_out_is_turned(self):
        for name, into in (("north", (0, 0, 1)), ("east", (-1, 0, 0))):
            _, unit, _ = self.normals(name)
            np.testing.assert_allclose(unit, np.tile(into, (len(unit), 1)), atol=1e-5, err_msg=name)
        self.assertRegex(self.said, "turned round, whose back is what shows: .*east")
        self.assertNotRegex(self.said, "turned round.*north")

    def test_both_sides(self):
        _, unit, n = self.normals("banner")
        towards = unit[:, 2] > 0.9
        self.assertEqual(int(towards.sum()), len(unit) // 2)
        self.assertAlmostEqual(float(np.linalg.norm(n, axis=1).sum()) / 2, 2 * 200, places=2)
        _, unit, n = self.normals("poster")
        self.assertAlmostEqual(float(np.linalg.norm(n, axis=1).sum()) / 2, 100, places=2)
        np.testing.assert_allclose(unit[:, 2], 1, atol=1e-5)
        self.assertRegex(self.said, "faces drawn on both sides: banner \\(\\d+\\)")

    def test_long_edges_are_cut_and_the_shape_stays(self):
        for name, size, area in (("floor", (80, 0, 80), 6400), ("north", (80, 30, 0), 2400)):
            place, _, faces = self.mesh(name)
            edges = place[faces] - place[np.roll(faces, 1, axis=1)]
            # A cut square's diagonal is longer than the edges that are cut.
            longest = float(np.linalg.norm(edges, axis=2).max())
            self.assertLessEqual(longest, DETAIL * math.sqrt(2) + 1e-3, name)
            self.assertGreater(longest, 8 * math.sqrt(2), "cut as if --detail had not been given")
            np.testing.assert_allclose(place.max(0) - place.min(0), size, atol=1e-4)
            n = self.normals(name)[2]
            self.assertAlmostEqual(float(np.linalg.norm(n, axis=1).sum()) / 2, area, places=1)

    def test_what_is_off_for_renders_is_left_out(self):
        scene = room.Scene(self.glb)
        self.assertEqual({self.g.nodes[n].get("name") for n, _ in scene.room.look},
                         {"floor", "north", "east", "banner", "poster", "post"})

    def test_the_darkest_corner_gets_the_least(self):
        darkest = min(float(self.mesh(name)[1].min()) for name in ("floor", "north", "east", "banner", "post"))
        self.assertAlmostEqual(darkest, LEAST, delta=0.005)

    def near(self, name, x, z, y=None):
        place, colour, _ = self.mesh(name)
        at = np.array([x, place[0, 1] if y is None else y, z], float)
        return float(colour[np.argmin(np.linalg.norm(place - at, axis=1))].mean())

    def test_a_lamp(self):
        under, far = self.near("floor", 10, 24), self.near("floor", 40, -40)
        self.assertGreater(under, 0.5)
        self.assertGreater(under, far + 0.3)

    def test_floors_to_walk_on_and_boxes_to_touch_throw_no_shadow(self):
        # The floor under the walk mesh is lit, and so is what lies under the box.
        self.assertGreater(self.near("floor", 10, 24), LEAST + 0.35)
        self.assertGreater(self.near("floor", 0, 0), LEAST + 0.05)

    def test_a_corner_inside_a_post_takes_its_neighbours_light(self):
        place, colour, _ = self.mesh("north")
        corner = np.linalg.norm(place - (-40, 0, -40), axis=1) < 0.01
        beside = np.linalg.norm(place - (-30, 0, -40), axis=1) < 0.01
        self.assertTrue(corner.any() and beside.any())
        self.assertGreater(float(colour[corner].mean()), LEAST + 0.5 * (float(colour[beside].mean()) - LEAST))
        self.assertRegex(self.said, "[1-9][0-9]* corners inside something")


# A sun straight above that gives a level face the light 1, and a camera that halves it. There is no world
# and no lamp, so in the shade is only what comes back from what the sun falls on.
OTHER = MESHES + """
def pictured(name, cut):
    "With a picture that is clear in part, its alpha through a Math node or straight."
    m = material(name)
    nodes, links = m.node_tree.nodes, m.node_tree.links
    shown = nodes.new("ShaderNodeTexImage")
    shown.image = bpy.data.images.new(name, 8, 8, alpha=True)
    shown.image.pixels = [1.0, 1.0, 1.0, 1.0] * 32 + [1.0, 1.0, 1.0, 0.0] * 32
    alpha = shown.outputs["Alpha"]
    if cut:
        edge = nodes.new("ShaderNodeMath")
        edge.operation = "GREATER_THAN"
        links.new(alpha, edge.inputs[0])
        alpha = edge.outputs[0]
    links.new(shown.outputs["Color"], nodes["Principled BSDF"].inputs["Base Color"])
    links.new(alpha, nodes["Principled BSDF"].inputs["Alpha"])
    return m


sun = add("sun", bpy.data.lights.new("sun", "SUN"), 0, 0, 100).data
sun.energy, sun.angle = math.pi, 0.0
bpy.context.scene.view_settings.exposure = -1

level("floor", -40, -40, 40, 40, 0.0)
half = level("walk", -40, -40, 0, 40, 0.0)      # and the other half by a modifier
half.modifiers.new("twice", "ARRAY").count = 2
half.hide_render = True                         # which is nothing to a floor
niche = level("walk.001", -40, 50, 40, 90, 0.0)
niche.data.materials.append(material("wall"))
upright("screen", (-40, 45), (40, 45), 40)      # its back is seen from the niche alone, where nobody stands
upright("fence", (40, -36.5), (-40, -36.5), 6)  # and here from the edge alone, where the camera does not go
add("start", None, -10, 5, 0, rotation_euler=(0, 0, math.radians(90)))
add("eye", bpy.data.cameras.new("eye"), 1, -2, 3)
cart = level("cart", 0, 0, 4, 4, 0, kind="wall", key=7, params=[-1, 0, 0, 0, 0, 1, 0, 0, 0.5])
cart.location, cart.rotation_euler = (10, 0, 3), (0, 0, math.radians(30))

# Light: in the sun, out of it, and in between.
tile = level("tile", 30, 0, 34, 4, 5)
add("cellar", tile.data, 0, 0, -10)             # the same mesh again, under the floor
level("canopy", -30, 10, -24, 16, 16)           # higher than the player sees from, lower than the camera
level("mat", -30, 10, -24, 16, 1)
block("step", 34, -30, 0, 38, -26, 4)
level("glow", 30, 10, 34, 14, -10).data.materials.append(
    material("glow", "ShaderNodeEmission", Color=(1.0, 0.5, 0.0, 1.0), Strength=0.5))
painted = level("painted", -30, -30, -26, -26, 6)
for name, colour in (("other", (0.0, 0.0, 0.0, 1.0)), ("paint", (0.5, 0.25, 1.0, 0.5))):
    painted.data.color_attributes.active_color = painted.data.color_attributes.new(name, "FLOAT_COLOR", "POINT")
    for corner in painted.data.color_attributes[name].data:
        corner.color = colour

# Sides: what hangs in the middle of the room is seen from both.
glass, halo = material("glass", Alpha=0.5), material("halo")
halo["effect_blend"] = "additive"
for k, m in enumerate((material("cloth"), pictured("leaf", True), pictured("film", False), glass, halo)):
    ob = upright(m.name, (8 * k - 8, -15), (8 * k - 2, -15), 8, 8)
    ob.data.materials.append(m)
    ob.data.uv_layers.new()
beam = upright("beam", (20, 20), (26, 20), 8, 8)
beam.data.flip_normals()
beam.visible_shadow = beam.visible_diffuse = False
upright("shade", (26, 25), (20, 25), 8, 8).visible_shadow = False       # of paper: no light in the air
upright("start wall", (26, 28), (20, 28), 8, 8)     # a mesh, so not where the player comes in
crate = block("crate", -1, -1, 0, 1, 1, 2)      # drawn inside out, then moved, turned and scaled
crate.data.flip_normals()
crate.location, crate.rotation_euler, crate.scale = (-20, -10, 0), (0, 0, 2.5), (4.5, 4.5, 4.5)
upright("crest", (-20, 44.9), (-26, 44.9), 2, 27)       # inside out, and seen from far off alone
level("gallery", -40, 20, -10, 45, 26).data.materials.append(       # of nothing that would give light back
    material("coal", "ShaderNodeBsdfDiffuse", Color=(0.0, 0.0, 0.0, 1.0)))
level("plank", -38, 22, -22, 38, 5, detail=0)
level("plaque", 2, 24, 18, 40, 5, detail="3")
level("plinth", -38, 22, -22, 38, 4, detail=(3.0, 3.0))

# What is there: hidden or locked in Blender's windows, or a part of a kit. Each of the first four is there
# twice by a modifier, in the sun and under the floor. The fifth is switched off for renders.
for k, icon in enumerate(("hide_viewport", "hide_select", "eye", "its eye", "hide_render")):
    drawer = bpy.data.collections.new(icon)
    bpy.context.scene.collection.children.link(drawer)
    ob = level(icon, 4 * k, -30, 4 * k + 2, -28, 9, into=drawer)
    again = ob.modifiers.new("again", "ARRAY")
    again.use_relative_offset, again.use_constant_offset = False, True
    again.constant_offset_displace = 0, 0, -19
    if icon == "eye":
        bpy.context.view_layer.layer_collection.children[icon].hide_viewport = True
    elif icon == "its eye":
        ob.hide_set(True)
    else:
        setattr(drawer, icon, True)
kit = bpy.data.collections.new("kit")
bpy.context.scene.collection.children.link(kit)
level("bolt", 0, 0, 1, 1, 20, into=kit)
bpy.context.view_layer.layer_collection.children["kit"].exclude = True      # not where it was made
add("here", None, 30, 30, -19, instance_type="COLLECTION", instance_collection=kit)
add("not here", None, 34, 30, -19, instance_type="COLLECTION", instance_collection=kit, hide_render=True)
bpy.ops.wm.save_as_mainfile(filepath=sys.argv[-2])
level("slab", 0, 0, 4, 4, 9).scale = 1, 1, 0
bpy.ops.wm.save_as_mainfile(filepath=sys.argv[-1])
"""


@unittest.skipUnless(a_blender(), NO_BLENDER)
class BlenderToRoom(unittest.TestCase):
    """What the guide promises of a .blend (docs/modding/rooms.md), up to the room file."""

    @classmethod
    def setUpClass(cls):
        with tempfile.TemporaryDirectory() as folder:
            script, scene, flat = (os.path.join(folder, name) for name in ("s.py", "scene.blend", "flat.blend"))
            with open(script, "w") as f:
                f.write(OTHER)
            room.run_blender(a_blender(), script, [scene, flat])
            said = io.StringIO()
            with redirect_stdout(said):
                cls.baked = room.scene_bytes(scene, a_blender(), bake=4)
                cls.plain = room.scene_bytes(flat, a_blender())
        cls.said = said.getvalue()
        cls.data, cls.report = room.build(cls.baked, "a900a", ONES)
        cls.file = ninja.ModelFile(cls.data)
        cls.lit = {}                # place: the colours of the room's corners there
        for d in drawn(cls.file.records[0]):
            for c in d.corners:
                cls.lit.setdefault(tuple(round(v, 3) + 0.0 for v in c.place), set()).add(rgba(c.colour))

    def faces(self, name, data=None):
        """The corners in the room of the faces of an object and its copies."""
        scene = room.Scene(data or self.baked)
        found = [pos[tris] for node, matrix in scene.room.look
                 if re.sub(r"\.\d+$", "", scene.g.nodes[node]["name"]) == name
                 for _, pos, _, _, _, tris in room.mesh_triangles(scene.g, node, matrix)]
        self.assertTrue(found, f"{name} is not drawn")
        return np.vstack(found)

    def longest(self, corners):
        return float(np.linalg.norm(corners - np.roll(corners, 1, axis=1), axis=2).max())

    def test_what_comes_with_the_scene(self):
        # The last is the part of the room that shows what is behind it. The room's own cuts its leaf out.
        self.assertEqual([(r.name, r.key, r.parameters[5]) for r in self.file.records],
                         [("ground", 0, 0x8001), ("wall", 7, 1), ("wall", 1, 0x5001)])
        cart = self.file.records[1]
        self.assertEqual(cart.parameters, [0xFFFFFFFF, 0, 0, 0, 0, 1, 0, 0, 0x3F000000])
        np.testing.assert_allclose([*cart.position, cart.rotation[1]], (10, 3, 0, 30), atol=1e-4)
        place, heading = self.report["start"]
        np.testing.assert_allclose([*place, heading], (-10, 0, -5, 90), atol=1e-4)
        (name, place), = self.report["cameras"]
        self.assertEqual(name, "eye")
        np.testing.assert_allclose(place, (1, 3, 2), atol=1e-5)

    def test_the_floor(self):
        triangles = ground.floor_of(self.data, ground.records(self.data)[0]).triangles
        self.assertEqual({t.flags for t in triangles}, {0, 2})
        for flags, z in ((0, (-40, 40)), (2, (-90, -50))):
            points = np.array([p for t in triangles if t.flags == flags for p in t.corners])
            self.assertEqual((points[:, 0].min(), points[:, 0].max()), (-40, 40))
            self.assertEqual((points[:, 2].min(), points[:, 2].max()), z)

    def light(self, *place):
        """The light on the corners at a place in the room, the darkest first."""
        return sorted(light(c[0]) for c in self.lit[place])

    def test_the_light(self):
        def check(place, low, high):
            for got in self.light(*place):
                self.assertTrue(low < got < high, (place, got))

        # In the sun half of white, the least, and a little that comes back from the walls.
        for place in ((30, 5, 0), *((4 * k, 9, 30) for k in range(4))):
            check(place, 0.51, 0.6)
        for place in ((30, -5, 0), *((4 * k, -10, 30) for k in range(4))):
            check(place, 0.015, 0.06)
        (red, green, blue, alpha), = self.lit[-30, 6, 30]
        self.assertTrue(0.51 < light(blue) < 0.6, blue)
        self.assertAlmostEqual(light(red), light(blue) / 2, delta=0.01)
        self.assertAlmostEqual(light(green), light(blue) / 4, delta=0.01)
        self.assertEqual(alpha, 128)
        self.assertEqual(self.lit[30, -10, -10], {(screen(0.5), screen(0.25), 0, 255)}, "a glow is not darkened")
        # The top of the step is in the sun up to its edge, and the sides that meet it there are not.
        step = self.light(34, 4, 30)
        self.assertGreater(step[-1], 0.51)
        self.assertLess(step[0], 0.4)
        # The mat's corners are as much in the shade of the canopy as its middle.
        self.assertLess(self.light(-30, 1, -10)[-1], 0.15)
        # On top the canopy has the sun, and below what comes back from the floor.
        below, above = self.light(-30, 16, -10)
        self.assertGreater(above, 0.51)
        self.assertGreater(below, 0.1)

    def test_sides(self):
        def area(name):
            n = [normal_of(face) / 2 for face in self.faces(name)]
            return float(np.linalg.norm(n, axis=1).sum()), np.sum(n, axis=0)

        for name, size, sides in (("cloth", 48, 2), ("leaf", 48, 2), ("film", 48, 1), ("glass", 48, 1),
                                  ("halo", 48, 1), ("shade", 48, 2), ("beam", 48, 1), ("canopy", 36, 2),
                                  ("start wall", 48, 2),
                                  ("screen", 3200, 1), ("fence", 480, 1), ("crest", 12, 1)):
            self.assertAlmostEqual(area(name)[0], size * sides, delta=0.1, msg=name)
        self.assertGreater(area("crest")[1][2], 0, "it shows the room its back")
        self.assertLess(area("beam")[1][2], 0, "light in the air is left as it was drawn")
        corners = self.faces("crate")
        middle = (corners.max((0, 1)) + corners.min((0, 1))) / 2
        for face in corners:
            self.assertGreater(float(normal_of(face) @ (face.mean(0) - middle)), 0, "a side of the crate looks in")

    def test_how_fine_it_is_cut(self):
        for name, most in (("floor", 8), ("crate", 8), ("plaque", 3)):      # as long as an edge is in the room
            self.assertLessEqual(self.longest(self.faces(name)), most * math.sqrt(2) + 1e-3, name)
        for whole in ("plank", "plinth"):
            self.assertEqual(len(self.faces(whole)), 2, whole)
        self.assertEqual(self.said.count("its `detail` is not one number"), 1)
        self.assertIn("note: plinth: its `detail` is not one number", self.said)
        self.assertEqual(len(self.faces("floor", self.plain)), 2, "cut though no light was asked for")

    def test_what_is_there(self):
        for data in (self.baked, self.plain):
            corners = self.faces("bolt", data)      # the kit's, where the one instance has it
            np.testing.assert_allclose((corners.min((0, 1)), corners.max((0, 1))), ((30, 1, -31), (31, 1, -30)),
                                       atol=1e-5)
            for name in ("hide_viewport", "hide_select", "eye", "its eye"):
                self.assertEqual(sorted(self.faces(name, data)[:, 0, 1]), [-10, -10, 9, 9], name)
            with self.assertRaisesRegex(AssertionError, "hide_render is not drawn"):
                self.faces("hide_render", data)

    def test_an_object_that_is_flat_by_its_scale(self):
        with self.assertRaisesRegex(room.RoomError, "slab: its scale is 0 on an axis"):
            room.build(self.plain, "a900a")


WAYS = MESHES + """
sun = add("sun", bpy.data.lights.new("sun", "SUN"), 0, 0, 100).data
sun.energy, sun.angle = math.pi, 0.0
level("floor", -50, -50, 50, 50, 0.0)
level("walk", -50, -50, 50, 50, 0.0)


# Copies that Blender draws of a stone 2 high: by Geometry Nodes, on the corners and on the faces of a
# square 10 a side, and by particles. The first stone of each lies under the floor, where no light is.
def scattered(name, x, stone=None):
    square = level(name, x - 5, -5, x + 5, 5, 1)
    return square, stone or block(name + " stone", -1, -1, -1, 1, 1, 1)


def instance_on_points(name, stone):
    tree = bpy.data.node_groups.new(name, "GeometryNodeTree")
    for way in ("INPUT", "OUTPUT"):
        tree.interface.new_socket("Geometry", in_out=way, socket_type="NodeSocketGeometry")
    nodes = [tree.nodes.new(kind) for kind in ("NodeGroupInput", "GeometryNodeObjectInfo",
                                               "GeometryNodeInstanceOnPoints", "NodeGroupOutput")]
    nodes[1].inputs["Object"].default_value = stone
    tree.links.new(nodes[0].outputs[0], nodes[2].inputs["Points"])
    tree.links.new(nodes[1].outputs["Geometry"], nodes[2].inputs["Instance"])
    tree.links.new(nodes[2].outputs[0], nodes[3].inputs[0])
    return tree


square, stone = scattered("nodes", -40)
stone.location = 0, 0, -20
stone.data.materials.append(material("granite", **{"Base Color": (0.0, 1.0, 0.0, 1.0)}))
square.modifiers.new("scatter", "NODES").node_group = instance_on_points("scatter", stone)
line = bpy.data.curves.new("curve", "CURVE")
line.splines.new("POLY").points.add(2)
for k, point in enumerate(line.splines[0].points):
    point.co = -40 + 5 * k, 30, 1, 1
add("curve", line, 0, 0, 0).modifiers.new("scatter", "NODES").node_group = bpy.data.node_groups["scatter"]
half = level("walk.001", 0, 60, 4, 64, 0)       # a floor by its nodes alone
half.modifiers.new("scatter", "NODES").node_group = instance_on_points("tiles", level("tile", -1, -1, 1, 1, -30))
for name, x, kind in (("corners", -20, "VERTS"), ("faces", 0, "FACES")):
    square, stone = scattered(name, x)
    stone.parent, square.instance_type = square, kind
    pebble = block(name + " pebble", 0, 0, 2, 1, 1, 3)
    pebble.parent = stone
for name, x, shown in (("seeds", 20, True), ("unseen", 40, False)):
    square, stone = scattered(name, x)
    stone.location = 0, 0, -20
    square.modifiers.new("scatter", "PARTICLE_SYSTEM")
    seeds = square.particle_systems[0].settings
    seeds.type, seeds.count, seeds.render_type, seeds.instance_object = "HAIR", 5, "OBJECT", stone
    seeds.particle_size = 1.0
    square.show_instancer_for_render = shown

bpy.ops.wm.save_as_mainfile(filepath=sys.argv[-1])
"""


@unittest.skipUnless(a_blender(), NO_BLENDER)
class BlenderCopies(unittest.TestCase):
    """The many ways Blender has to draw one thing in many places."""

    @classmethod
    def setUpClass(cls):
        with tempfile.TemporaryDirectory() as folder:
            script, scene = os.path.join(folder, "s.py"), os.path.join(folder, "scene.blend")
            with open(script, "w") as f:
                f.write(WAYS)
            room.run_blender(a_blender(), script, [scene])
            with redirect_stdout(io.StringIO()):
                cls.scene = room.Scene(room.scene_bytes(scene, a_blender(), bake=4, detail=0))

    def drawn(self, name):
        """[(corners, texture coordinates, colours) of each face] of the objects of a name and its copies."""
        return [(pos[t], uv[t] if uv is not None else None, col[t] if col is not None else None)
                for node, matrix in self.scene.room.look
                if re.sub(r"\.\d+$", "", self.scene.g.nodes[node]["name"]) == name
                for _, pos, _, uv, col, tris in room.mesh_triangles(self.scene.g, node, matrix) for t in tris]

    def stones(self, name):
        """The middles of the cubes of so many faces, 12 each, in the order they come."""
        corners = np.array([c for c, _, _ in self.drawn(name)])
        self.assertEqual(len(corners) % 12, 0, name)
        return sorted(tuple(np.round((k.max((0, 1)) + k.min((0, 1))) / 2, 3) + 0.0)
                      for k in corners.reshape(-1, 12, 3, 3))

    def test_copies(self):
        def four(x, y):
            return [(x - 5, y, -5), (x - 5, y, 5), (x + 5, y, -5), (x + 5, y, 5)]

        self.assertEqual(self.stones("copy in nodes"), four(-40, 1))
        self.assertEqual(self.stones("copy in curve"), [(-40, 1, -30), (-35, 1, -30), (-30, 1, -30)])
        self.assertEqual(self.stones("nodes stone"), [(0, -20, 0)], "the first is drawn as well")
        # On corners and faces with what hangs under it, and the first one not where it stands itself.
        for name, middles in (("corners", four(-20, 1)), ("faces", [(0, 1, 0)])):
            self.assertEqual(self.stones(f"{name} stone"), middles, name)
            self.assertEqual(self.stones(f"{name} pebble"),
                             sorted([(x + 0.5, y + 2.5, z - 0.5) for x, y, z in middles] + [(0.5, 2.5, -0.5)]), name)
            self.assertEqual(len(self.drawn(name)), 2, "the square itself")
        for name, squares in (("seeds", 2), ("unseen", 0)):
            self.assertEqual((len(self.stones(f"{name} stone")), len(self.drawn(name))), (6, squares), name)
        self.assertEqual(sum(len(t) for node, matrix in self.scene.room.walk
                             for *_, t in room.mesh_triangles(self.scene.g, node, matrix)), 2 + 4 * 2)

    def test_the_light_on_copies(self):
        # Each copy has the light of its own place: the sun on top, and not the dark of the first one's.
        for name in ("copy in nodes", "corners stone", "faces stone", "seeds stone"):
            tops = [col for corners, _, col in self.drawn(name)
                    if normal_of(corners)[1] > 1 and corners[:, 1].min() > 1.5]
            self.assertTrue(tops, name)
            for colours in tops:            # a pebble may stand on one of its corners
                self.assertGreater(float(colours[:, 1].max()), 0.9, name)

    def test_the_material_of_a_copy(self):
        materials = {self.scene.g.j["materials"][m]["name"] for node, matrix in self.scene.room.look
                     if self.scene.g.nodes[node]["name"].startswith("copy in ")
                     for m, *_ in room.mesh_triangles(self.scene.g, node, matrix)}
        self.assertEqual(materials, {"granite"})


# Walls 4 a side, one for each material. Every one has two UV maps, the second three times as often across,
# and two colour attributes, of which the first, white, is the active one.
WALLS = MESHES + '''
import os

level("floor", -60, -60, 60, 60, 0.0)
level("walk", -60, -60, 60, 60, 0.0)
PLAIN, RED, BLACK = (1.0, 1.0, 1.0, 1.0), (1.0, 0.5, 0.25, 1.0), (0.0, 0.0, 0.0, 1.0)


def image(name, space="sRGB", **settings):
    im = bpy.data.images.new(name, 8, 8, alpha=True, **settings)
    im.colorspace_settings.name = space
    im.pack()
    return im


bark, leaf, mask = image("bark"), image("leaf"), image("mask", "Non-Color")
tiles, packed = image("tiles", tiled=True), image("packed", tiled=True)
tiles.filepath_raw = os.path.join(os.path.dirname(sys.argv[-1]), "tiles.<UDIM>.png")
tiles.save()
gone = bpy.data.images.new("moss", 8, 8)
gone.source, gone.filepath = "FILE", "//moss.png"
gone.reload()


class Wall:
    count = 0

    def __init__(self, name, surface):
        self.material = material(name, "ShaderNode" + surface)
        self.tree = self.material.node_tree
        self.surface, self.end = self.tree.nodes
        x, y = 7 * (Wall.count % 16) - 56, 10 * (Wall.count // 16) - 30
        Wall.count += 1
        self.mesh = upright("m " + name, (x, y), (x + 4, y), 4).data
        self.mesh.materials.append(self.material)
        for k, map in enumerate([self.mesh.uv_layers.new(name=n) for n in ("first", "second")]):
            for corner, (u, v) in zip(map.data, ((0, 0), (1, 0), (1, 1), (0, 1))):
                corner.uv = u * (1 + 2 * k), v * (1 + 2 * k)
        for n, colour in (("plain", (1, 1, 1, 1)), ("paint", (0.25, 1, 1, 0.5))):
            for corner in self.mesh.color_attributes.new(n, "FLOAT_COLOR", "CORNER").data:
                corner.color = colour

    def put(self, what, into):
        "Into an input: a value, an output, or the first one of a node."
        if hasattr(what, "outputs"):
            what = what.outputs[0]
        if isinstance(what, bpy.types.NodeSocket):
            return self.tree.links.new(what, into)
        into.default_value = what

    def show(self, what, into=0):
        return self.put(what, self.surface.inputs[into])

    def node(self, kind, *behind, **settings):
        node = self.tree.nodes.new("ShaderNode" + kind)
        for key, value in settings.items():
            setattr(node, key, value)
        for into, what in behind:
            self.put(what, node.inputs[into])
        return node

    def picture(self, *behind, image=bark, **settings):
        return self.node("TexImage", *behind, image=image, **settings)

    def clear(self, image=leaf):
        "A picture, and its clear parts."
        node = self.picture(image=image)
        self.show(node)
        return node.outputs["Alpha"]

    def mix(self, a, b, much=1.0):
        node = self.node("Mix", (0, much), data_type="RGBA", blend_type="MULTIPLY")
        for what, into in zip((a, b), [i for i in node.inputs if i.type == "RGBA"]):
            self.put(what, into)
        return next(o for o in node.outputs if o.type == "RGBA")

    def mixed(self, a, b, by=0.5):
        "Two surfaces, the second as far as `by` says."
        self.put(self.node("MixShader", (0, by), (1, a), (2, b)), self.end.inputs["Surface"])

    def plain(self, colour):
        node = self.node("RGB")
        node.outputs[0].default_value = colour
        return node

    def paint(self, name="paint"):
        return self.node("VertexColor", layer_name=name)

    def math(self, a, how, b):
        return self.node("Math", (0, a), (1, b), operation=how)

    def faded(self, what, **settings):
        return self.node("HueSaturation", ("Color", what), ("Saturation", 0.2), **settings)

    def uv(self):
        return "Vector", self.node("TexCoord").outputs["UV"]

    def mapping(self, *behind, kind="POINT"):
        node = self.node("Mapping", *behind, ("Scale", (4, 2, 1)), vector_type=kind)
        if kind == "POINT":
            self.put((0, 0, math.radians(30)), node.inputs["Rotation"])
            self.put((0.25, 0.5, 0), node.inputs["Location"])
        return "Vector", node

    def through(self, group, what):
        return self.node("Group", (0, what), node_tree=group)


def group(name, kind, into, out, of, takes="NodeSocketColor", **settings):
    "A node group of one node, and what goes in by one of its inputs."
    tree = bpy.data.node_groups.new(name, "ShaderNodeTree")
    tree.interface.new_socket("In", in_out="INPUT", socket_type=takes)
    tree.interface.new_socket("Out", in_out="OUTPUT", socket_type=of)
    node, start, end = (tree.nodes.new(k) for k in ("ShaderNode" + kind, "NodeGroupInput", "NodeGroupOutput"))
    for key, value in settings.items():
        setattr(node, key, value)
    tree.links.new(start.outputs[0], node.inputs[into])
    tree.links.new(node.outputs[out], end.inputs[0])
    return tree, node


coat, _ = group("coat", "BsdfPrincipled", "Base Color", 0, "NodeSocketShader")
tint, node = group("tint", "Mix", 6, 2, "NodeSocketColor", data_type="RGBA", blend_type="MULTIPLY")
node.inputs[0].default_value, node.inputs[7].default_value = 1.0, RED
grey, _ = group("grey", "BsdfPrincipled", "Base Color", 0, "NodeSocketShader", takes="NodeSocketFloat")
veil, _ = group("veil", "BsdfPrincipled", "Alpha", 0, "NodeSocketShader", takes="NodeSocketFloat")
size, node = group("size", "Mapping", "Scale", 0, "NodeSocketVector", takes="NodeSocketVector")
size.links.new(size.nodes.new("ShaderNodeUVMap").outputs[0], node.inputs["Vector"])
endless, _ = group("endless", "Gamma", 0, 0, "NodeSocketColor")
endless.nodes.remove(next(node for node in endless.nodes if node.type == "GROUP_OUTPUT"))
deaf, _ = group("deaf", "BsdfPrincipled", "Base Color", 0, "NodeSocketShader", takes="NodeSocketShader")
deaf.nodes.remove(next(node for node in deaf.nodes if node.type == "GROUP_INPUT"))
exporters, _ = group("glTF Material Output", "Gamma", 0, 0, "NodeSocketColor", takes="NodeSocketFloat")
next(each for each in exporters.interface.items_tree if each.in_out == "INPUT").name = "Occlusion"
'''

BAKE = ". Bake what it shows to a picture first"
BY_THE_MAP = ", and comes out laid by the UV map alone"
PLAIN, RED, GREY, PAINT = (1.0, 1.0, 1.0, 1.0), (1.0, 0.5, 0.25, 1.0), (0.8, 0.8, 0.8, 1.0), (0.25, 1.0, 1.0)
LOST_FACTOR = ("it is mixed with a Transparent BSDF by something else than its picture's own alpha, and its picture "
               "is lost. Give it a Principled BSDF alone, and the factor of the mix to that one's Alpha")
AS_IMPORTED = ("a = w.node('LightPath').outputs['Is Camera Ray']; n = w.node('MixShader', (0, a), "
               "(1, w.node('BsdfTransparent')), (2, w.node('Emission', (0, p)))); "
               "w.mixed(w.node('BsdfTransparent'), n, ")


class Made:
    """A wall: how it is made, what is to come out of it, and what is said of that. A picture that has
    the holes of another one is "one / the other"."""

    def __init__(self, name, nodes, picture=None, said=None, colour=PLAIN, layer="solid", paint=PLAIN[:3], uv=None,
                 surface="BsdfPrincipled"):
        self.name, self.nodes, self.picture, self.said, self.colour = name, nodes, picture, said, colour
        self.layer, self.paint, self.uv, self.surface = layer, paint, uv, surface


def mapped(u, v):
    """Where Wall.mapping lays a corner."""
    u, v, turn = 4 * u, 2 * v, math.radians(30)
    return 0.25 + u * math.cos(turn) - v * math.sin(turn), 0.5 + u * math.sin(turn) + v * math.cos(turn)


def thrice(u, v):
    return 3 * u, 3 * v


MADE = [
    # its colour
    Made("picture", "w.show(w.picture())", "bark"),
    Made("plain", "w.show(RED)", colour=RED),
    Made("tinted", "w.show(w.mix(w.mix(w.picture(), RED), w.paint()))", "bark", colour=RED, paint=PAINT),
    Made("tinted once", "w.show(w.through(tint, w.picture()))", "bark", colour=RED),
    Made("tinted twice", "w.show(w.through(tint, w.through(tint, w.picture())))", "bark",
         "its colour is multiplied by more than one plain one, and only one of them counts", RED),
    Made("two paints", "w.show(w.mix(w.mix(w.picture(), w.paint()), w.paint('plain')))", "bark",
         "its colour is multiplied by more than one colour attribute, and only one of them counts", paint=PAINT),
    Made("painted", "w.show(w.paint())", paint=PAINT),
    Made("attribute", "w.show(w.node('Attribute', attribute_name='paint'))", paint=PAINT),
    Made("of the object", "w.show(w.node('Attribute', attribute_name='paint', attribute_type='OBJECT'))", None,
         f"its colour is worked out with the Color of an Attribute, and it comes out white{BAKE}"),
    Made("two", "w.show(w.mix(w.picture(), w.picture(image=leaf)))", "bark",
         f"its colour is worked out with several pictures, and one bare picture comes out{BAKE}"),
    Made("half", "w.show(w.mix(w.picture(), RED, 0.5))", "bark",
         f"its colour is worked out with Mix, and one bare picture comes out{BAKE}"),
    Made("faded", "w.show(w.faded(w.picture()))", "bark",
         f"its colour is worked out with Hue/Saturation/Value, and one bare picture comes out{BAKE}"),
    Made("muted", "w.show(w.faded(w.picture(), mute=True))", "bark"),
    Made("muted link", "w.show(RED); w.show(w.picture()).is_muted = True", colour=RED),
    Made("noise", "w.show(w.node('ValToRGB', ('Fac', w.node('TexNoise'))))", None,
         f"its colour is worked out with Color Ramp, Noise Texture, and it comes out white{BAKE}"),
    Made("in a circle", "n = w.faded(RED); w.show(w.faded(n)); w.put(w.faded(n), n.inputs['Color'])", None,
         f"its colour is worked out with Hue/Saturation/Value, and it comes out white{BAKE}"),
    Made("in a group", "w.put(w.through(coat, w.picture()), w.end.inputs[0])", "bark"),
    Made("noise in a group", "w.put(w.through(coat, w.node('TexNoise').outputs['Color']), w.end.inputs[0])", None,
         f"its colour is worked out with Noise Texture, and it comes out white{BAKE}"),
    Made("typed into a group", "w.put(w.through(coat, RED), w.end.inputs[0])", colour=RED),
    Made("typed into it again", "w.put(w.through(coat, (0.5, 1, 1, 1)), w.end.inputs[0])", colour=(0.5, 1, 1, 1)),
    Made("a number for a colour", "w.put(w.through(grey, 0.5), w.end.inputs[0])", colour=(0.5, 0.5, 0.5, 1)),
    Made("a colour for a number", "w.put(w.through(veil, w.plain((0.5, 0.5, 0.5, 1))), w.end.inputs[0])",
         colour=(*GREY[:3], 0.5), layer="clear"),
    Made("a group without an end", "w.show(w.through(endless, w.picture()))", None,
         "its node group endless is empty, or of a file that is not there, and is left out", colour=GREY),
    Made("no group", "w.show(w.picture()); w.node('Group')", "bark",
         "its node group Group is empty, or of a file that is not there, and is left out"),
    Made("a group that takes nothing", "w.show(RED); w.put(w.through(deaf, w.surface), w.end.inputs[0])",
         colour=GREY),
    Made("numbers", "w.show(w.picture(image=mask))", "mask",
         "its picture mask is set to Non-Color, and comes out lighter or darker. Set its Color Space to sRGB"),
    Made("gone", "w.show(w.picture(image=gone))", None,
         "its picture moss is not at //moss.png, and it comes out white"),
    Made("empty", "w.show(w.picture(image=None))", None,
         "its Image Texture has no picture, and it comes out white"),

    # its alpha
    Made("pane", "w.show(w.picture()); w.show(0.5, 'Alpha')", "bark", colour=(1, 1, 1, 0.5), layer="clear"),
    Made("leaf", "w.show(w.clear(), 'Alpha')", "leaf", layer="clear"),
    Made("leaf once", "w.show(w.math(w.clear(), 'MULTIPLY', 1.0), 'Alpha')", "leaf", layer="clear"),
    Made("leaf half", "w.show(w.math(w.clear(), 'MULTIPLY', 0.5), 'Alpha')", "leaf", colour=(1, 1, 1, 0.5),
         layer="clear"),
    Made("leaf cut", "w.show(w.math(w.clear(), 'GREATER_THAN', 0.5), 'Alpha')", "leaf", layer="cut"),
    Made("leaf cut below", "w.show(w.math(1.0, 'SUBTRACT', w.math(w.clear(), 'LESS_THAN', 0.5)), 'Alpha')", "leaf",
         layer="cut"),
    Made("leaf squared", "w.show(w.math(w.clear(), 'POWER', 2.0), 'Alpha')", "leaf",
         f"its Alpha is worked out with Math, and one bare picture comes out{BAKE}", layer="clear"),
    Made("masked", "w.show(w.picture(image=mask), 'Alpha')", "mask", colour=GREY, layer="clear"),
    Made("masked by colours", "w.show(w.picture(), 'Alpha')", "bark",
         "its picture bark is set to sRGB, and comes out lighter or darker. Set its Color Space to Non-Color",
         colour=GREY, layer="clear"),
    Made("masked another way", "w.clear(); w.show(w.picture(('Vector', w.node('UVMap', uv_map='second')), "
         "image=mask), 'Alpha')", "leaf-mask",
         "the picture of its Alpha lies another way than the one of its colour, and comes out laid like that",
         layer="clear"),
    Made("painted clear", "w.show(w.picture()); w.show(w.paint().outputs['Alpha'], 'Alpha')", "bark",
         "its Alpha comes from a colour attribute and its colour does not. Then no paint of what it is on comes out, "
         "nor any light. Multiply its colour by that attribute too", layer="clear", paint=None),
    Made("painted and clear", "p = w.paint(); w.show(p); w.show(p.outputs['Alpha'], 'Alpha')", layer="clear",
         paint=PAINT),

    Made("a leaf on paint", "w.clear(); a = w.surface.inputs[0].links[0].from_node; w.show(a.outputs[1], 'Alpha'); "
         "w.show(w.mix(a, w.paint()))", "leaf", layer="clear", paint=(*PAINT, 1.0)),
    Made("a leaf by its paint", "w.clear(); a = w.surface.inputs[0].links[0].from_node; p = w.paint(); "
         "w.show(w.math(a.outputs[1], 'MULTIPLY', p.outputs[1]), 'Alpha'); w.show(w.mix(a, p))", "leaf",
         layer="clear", paint=(*PAINT, 0.5)),

    # what glows, and is clear
    Made("beam", "p = w.paint(); w.show(p, 'Emission Color'); w.show(1.0, 'Emission Strength'); "
         "w.show(p.outputs['Alpha'], 'Alpha')", layer="clear", paint=(*PAINT, 0.5)),
    Made("lamps on a wall", "w.show(w.picture(image=leaf)); w.show(w.picture(), 'Emission Color'); "
         "w.show(1.0, 'Emission Strength')", "bark", "it is drawn in the light it gives, and the picture of its Base "
         f"Color, leaf, is lost{BAKE}"),
    Made("lamps in a leaf", "w.show(w.clear(), 'Alpha'); w.show(w.picture(), 'Emission Color'); "
         "w.show(1.0, 'Emission Strength')", "bark / leaf", "it is drawn in the light it gives, and the picture of "
         f"its Base Color, leaf, is lost{BAKE}", layer="clear"),
    Made("glow through a mask", "w.show(PLAIN); w.show(w.picture(image=mask), 'Alpha'); "
         "w.show(w.picture(), 'Emission Color'); w.show(1.0, 'Emission Strength')", "bark / mask", layer="clear"),
    Made("glow through a mask laid another way", "w.show(PLAIN); w.show(w.picture(w.mapping(w.uv()), image=mask), "
         "'Alpha'); w.show(w.picture(), 'Emission Color'); w.show(1.0, 'Emission Strength')", "bark / mask",
         layer="clear"),            # which room.py says, with test_the_holes_of_what_glows
    Made("glow of its own holes", "p = w.picture(image=leaf); w.show(p, 'Emission Color'); "
         "w.show(1.0, 'Emission Strength'); w.show(PLAIN); w.show(p.outputs['Alpha'], 'Alpha')", "leaf",
         layer="clear"),

    # its surface
    Made("by itself", "w.put(w.picture(), w.end.inputs[0])", "bark"),
    Made("glow", "w.show(w.picture())", "bark", surface="Emission"),
    Made("coal", "w.show(BLACK)", colour=(0, 0, 0, 1), surface="Emission"),
    Made("gone out", "w.show(RED); w.show(0.0, 'Strength')", colour=(0, 0, 0, 1), surface="Emission"),
    Made("not lit", "w.show(w.picture()); w.show(RED, 'Emission Color'); w.show(0.0, 'Emission Strength')", "bark"),
    Made("lit", "w.show(w.picture()); w.show(RED, 'Emission Color'); w.show(1.0, 'Emission Strength')", "bark",
         colour=RED),
    Made("lit by its picture", "w.show(w.mix(w.picture(), RED), 'Emission Color'); w.show(1.0, 'Emission Strength')",
         "bark", colour=RED),
    Made("lit by paint", "w.show(w.paint(), 'Emission Color'); w.show(1.0, 'Emission Strength')", paint=PAINT),
    Made("lit and round", "w.show(w.picture(('Vector', w.node('TexCoord').outputs['Generated']))); "
         "w.show(RED, 'Emission Color'); w.show(1.0, 'Emission Strength')", "bark",
         f"its picture is laid with Generated coordinates{BY_THE_MAP}", RED),
    Made("lit by nodes", "w.show(w.picture()); w.show(w.node('LayerWeight'), 'Strength')", "bark",
         "its Strength is worked out with nodes, and counts as 1", surface="Emission"),
    Made("two ends", "w.end.target = 'CYCLES'; w.show(w.picture()); e = w.node('OutputMaterial', target='EEVEE'); "
         "w.put(w.node('BsdfPrincipled', (0, RED)), e.inputs[0])", colour=RED),
    Made("another's end", "w.end.target = 'CYCLES'; w.show(w.picture())", None,
         "it has no surface, and comes out white"),
    Made("bare", "w.tree.links.clear()", None, "it has no surface, and comes out white"),
    Made("one side", "w.show(w.picture()); w.mixed(w.surface, w.node('BsdfDiffuse'), 0.0)", "bark"),
    Made("other side", "w.mixed(w.node('BsdfPrincipled', (0, w.picture())), w.node('Emission', (0, RED)), 1.0)",
         colour=RED),
    Made("for cameras", "w.show(w.picture()); w.mixed(w.node('BsdfDiffuse'), w.surface, "
         "w.node('LightPath').outputs['Is Camera Ray'])", "bark", surface="Emission"),
    Made("clear for cameras", "p = w.picture(image=leaf); w.mixed(w.node('BsdfTransparent'), p, p.outputs['Alpha'])",
         "leaf", layer="clear"),
    Made("half a picture", "w.mixed(w.node('BsdfTransparent'), w.picture(), 0.25)", None, LOST_FACTOR,
         colour=(1, 1, 1, 0.25), layer="clear"),
    Made("a picture by a mask", "w.mixed(w.node('BsdfTransparent'), w.picture(), w.picture(image=mask))", "mask",
         LOST_FACTOR, layer="clear"),
    Made("not lit, as imported", f"p = w.picture(); {AS_IMPORTED} 1.0)", "bark"),
    Made("not lit and clear, as imported", f"p = w.picture(image=leaf); {AS_IMPORTED} p.outputs['Alpha'])", "leaf",
         layer="clear"),
    Made("not lit and cut, as imported", f"p = w.picture(image=leaf); {AS_IMPORTED} w.math(1.0, 'SUBTRACT', "
         "w.math(p.outputs['Alpha'], 'LESS_THAN', 0.5)))", "leaf", layer="cut"),
    Made("half clear", "w.show(w.picture()); w.mixed(w.node('BsdfTransparent'), w.surface)", "bark",
         "it is mixed with a Transparent BSDF, which is lost, and comes out solid. Give it a Principled BSDF alone, "
         "and the factor of the mix to that one's Alpha"),
    Made("flame", "w.show(w.picture()); w.put(w.node('AddShader', (0, w.node('BsdfTransparent')), (1, w.surface)), "
         "w.end.inputs[0])", "bark", "it is added to a Transparent BSDF, which is lost, and comes out solid. Give it "
         "the custom property effect_blend = additive", surface="Emission"),
    Made("flame that is one", "w.show(w.picture()); w.put(w.node('AddShader', (0, w.node('BsdfTransparent')), "
         "(1, w.surface)), w.end.inputs[0]); w.material['effect_blend'] = 'additive'", "bark", layer="clear",
         surface="Emission"),
    Made("glass", "w.show(w.picture()); w.show(1.0, 'Transmission Weight')", "bark",
         "its Transmission is lost, and it comes out solid. Lower its Alpha instead"),
    Made("plaster", "w.show(w.picture())", None,
         "its surface is a Diffuse BSDF, and comes out white. Give it a Principled BSDF", surface="BsdfDiffuse"),
    Made("two surfaces", "p = w.picture(); w.show(p); w.mixed(w.surface, w.node('BsdfPrincipled', (0, p)))", "bark",
         f"it mixes a Principled BSDF with another, and does not come out like that{BAKE}"),
    Made("two for the light", "p = w.picture(); w.show(p); "
         "two = [(k, w.node('BsdfPrincipled', (0, p))) for k in (1, 2)]; w.mixed(w.node('MixShader', *two), "
         "w.surface, w.node('LightPath').outputs['Is Camera Ray'])", "bark",
         f"it mixes a Principled BSDF with another, and does not come out like that{BAKE}"),
    Made("two kinds", "w.show(w.picture()); w.mixed(w.surface, w.node('Emission', (0, RED)))", "bark",
         f"it mixes an Emission with a Principled BSDF, and does not come out like that{BAKE}", RED),
    Made("dimmed", "w.show(w.picture()); w.put(w.node('MixShader', (1, w.surface)), w.end.inputs[0])", "bark",
         f"it mixes a Principled BSDF with nothing, and does not come out like that{BAKE}"),

    # where its picture lies
    Made("mapped", "w.show(w.picture(w.mapping(w.uv())))", "bark", uv=mapped),
    Made("glow mapped", "w.show(w.picture(w.mapping(w.uv())))", "bark", uv=mapped, surface="Emission"),
    Made("mapped by a group", "w.show(w.picture(('Vector', w.through(size, (4, 2, 1)))))", "bark",
         uv=lambda u, v: (4 * u, 2 * v)),
    Made("second map", "w.show(w.picture(('Vector', w.node('UVMap', uv_map='second'))))", "bark", uv=thrice),
    Made("second map by name", "w.show(w.picture(('Vector', w.node('Attribute', attribute_name='second')"
         ".outputs['Vector'])))", "bark", uv=thrice),
    Made("second map mapped", "w.show(w.picture(w.mapping(('Vector', w.node('UVMap', uv_map='second')))))", "bark",
         uv=lambda u, v: mapped(3 * u, 3 * v)),
    Made("no such map", "w.show(w.picture(('Vector', w.node('UVMap', uv_map='third'))))", "bark",
         "it goes by the UV map third, which m no such map does not have"),
    Made("nothing mapped", "w.show(w.picture(w.mapping()))", "bark",
         f"its picture is laid with a Mapping that has nothing to move{BY_THE_MAP}", uv=False),
    Made("mapped twice", "w.show(w.picture(w.mapping(w.mapping(w.uv()))))", "bark",
         f"its picture is laid with a second Mapping{BY_THE_MAP}", uv=False),
    Made("mapped as a normal", "w.show(w.picture(w.mapping(w.uv(), kind='NORMAL')))", "bark",
         f"its picture is laid with Mapping{BY_THE_MAP}", uv=False),
    Made("round", "w.show(w.picture(('Vector', w.node('TexCoord').outputs['Generated'])))", "bark",
         f"its picture is laid with Generated coordinates{BY_THE_MAP}"),
    Made("box", "w.show(w.picture(projection='BOX'))", "bark",
         f"its picture is laid with box projection{BY_THE_MAP}"),
    Made("clipped", "w.show(w.picture(extension='CLIP'))", "bark",
         "its picture is set to Clip, and outside of it the colours of its edge go on"),
    Made("tiled", "w.show(w.picture(image=tiles))", "tiles.1001",
         "its picture tiles is of UDIM tiles, and may come out laid wrong. Make it one", uv=False),
    Made("tiled and packed", "w.show(w.picture(image=packed))", None,
         "its Image Texture has no picture, and it comes out white"),
]

# What comes out of these differs by Blender's version.
SUMS = "w.show(RED); w.show(w.math(0.5, 'MULTIPLY', 0.5), 'Strength')"
BY_VERSION = [
    Made("(sums)", SUMS, surface="Emission"),
    Made("(sums, and a group of the exporter's)", SUMS + "; w.through(exporters, 1.0)", surface="Emission"),
    Made("(red leaf)", "w.show(RED); w.show(w.picture(image=leaf).outputs['Alpha'], 'Alpha')"),
    Made("(red mask)", "w.show(RED); w.show(w.picture(image=mask), 'Alpha')"),
]


@unittest.skipUnless(a_blender(), NO_BLENDER)
class BlenderMaterials(unittest.TestCase):
    """What comes out of Blender's many ways to make a material, and what is said of what does not."""

    maxDiff = None

    @classmethod
    def setUpClass(cls):
        with tempfile.TemporaryDirectory() as folder:
            script, scene = os.path.join(folder, "s.py"), os.path.join(folder, "scene.blend")
            with open(script, "w") as f:
                f.write(WALLS + "".join(f"\nw = Wall({made.name!r}, {made.surface!r})\n{made.nodes}\n"
                                        for made in (*MADE, *BY_VERSION))
                        + "bpy.ops.wm.save_as_mainfile(filepath=sys.argv[-1])\n")
            room.run_blender(a_blender(), script, [scene])
            said = io.StringIO()
            with redirect_stdout(said):         # in full light, so that what is left is the paint
                cls.scene = room.Scene(room.scene_bytes(scene, a_blender(), bake=1, detail=0, least=1.0))
        cls.notes = [line[6:] for line in said.getvalue().splitlines() if line.startswith("note: ")]
        cls.walls = {cls.scene.g.nodes[node]["name"][2:]: room.mesh_triangles(cls.scene.g, node, matrix)
                     for node, matrix in cls.scene.room.look if cls.scene.g.nodes[node]["name"].startswith("m ")}

    def test_what_comes_out(self):
        class Pictures:
            notes = []

            @staticmethod
            def use(image, cut, holes=room.OWN_ALPHA):
                if not cut or holes is room.OWN_ALPHA:
                    holes = image
                name, other = (k if k is None else self.scene.g.j["images"][k]["name"] for k in (image, holes))
                return name if other == name else f"{name} / {other}"

        def rounded(colour):
            return None if colour is None else tuple(np.round(np.asarray(colour, float), 3).tolist())

        for made in MADE:
            with self.subTest(made.name):
                (index, _, _, _, painted, _), = self.walls[made.name]
                surface = room.Surface(self.scene.g, index, Pictures)
                paint = rounded(painted[0, :len(made.paint)]) if painted is not None else None
                if painted is not None:
                    self.assertEqual(rounded(np.ptp(painted, 0)), (0, 0, 0, 0))
                self.assertEqual((surface.name.replace(".1001", ""), surface.texture, surface.layer,
                                  rounded(surface.tint), paint),
                                 (made.name, made.picture, made.layer,
                                  rounded([*room.on_screen(made.colour[:3]), made.colour[3]]),
                                  rounded([*room.on_screen(made.paint[:3]), *made.paint[3:]]) if made.paint
                                  else None))

    def said_of(self, name):
        return [note.partition(": ")[2] for note in self.notes if note.startswith(f"material {name}: ")]

    def test_the_exporters_own_groups(self):
        """With one of them in it, a material comes out as without, and the same is said of it."""
        without, with_it = (({**self.scene.g.j["materials"][self.walls[made.name][0][0]], "name": ""},
                             self.said_of(made.name)) for made in BY_VERSION[:2])
        self.assertEqual(without, with_it)

    def test_an_alpha_brings_no_colours_along_unsaid(self):
        """Red with the alpha of a picture is red. Blender 4.2 writes the picture's colours with it."""
        for made in BY_VERSION[2:]:
            index = self.walls[made.name][0][0]
            texture = self.scene.g.j["materials"][index]["pbrMetallicRoughness"]["baseColorTexture"]["index"]
            colours = self.scene.g.image_rgba(self.scene.g.j["textures"][texture]["source"])[..., :3]
            self.assertEqual(self.said_of(made.name), [] if (colours == 255).all() else [
                "the picture of its Alpha, leaf, comes out with its colours before Blender 4.5. Make them white"],
                made.name)

    def test_where_a_picture_lies(self):
        for made in MADE:
            if made.picture and made.uv is not False:
                with self.subTest(made.name):
                    for _, corners, _, uv, _, _ in self.walls[made.name]:
                        x, y, _ = (corners - corners.min(0)).T / 4
                        want = np.array([(made.uv or (lambda u, v: (u, v)))(*at) for at in zip(x, y)])
                        np.testing.assert_allclose(np.stack([uv[:, 0], 1 - uv[:, 1]], 1), want, atol=1e-4)

    def test_what_is_said_of_them(self):
        self.assertEqual(sorted(note for note in self.notes if note.startswith("material ") and
                                not note.startswith("material (")),
                         sorted(f"material {made.name}: {made.said}" for made in MADE if made.said))
        self.assertIn("picture packed: Blender's exporter takes UDIM tiles from files alone, and these are packed or "
                      "gone. It is left out", self.notes)


KITS = '''
def kit(name, *things, off=True):
    "A collection that things are moved to, and that is not there itself."
    into = bpy.data.collections.new(name)
    bpy.context.scene.collection.children.link(into)
    for ob in things:
        for had in list(ob.users_collection):
            had.objects.unlink(ob)
        into.objects.link(ob)
    bpy.context.view_layer.layer_collection.children[name].exclude = off
    return into


def put(name, what, x, y, z):
    return add(name, None, x, y, z, instance_type="COLLECTION", instance_collection=what)
'''

# What a render draws, where Blender's windows show something else. There is no sun; two lanterns hang where
# their kit is put.
DRAWN = MESHES + KITS + '''
import os

level("walk", -60, -60, 60, 60, 0.0)


def scatter(square, stone):
    "The square, and a stone on each of its corners."
    tree = bpy.data.node_groups.new("scatter", "GeometryNodeTree")
    for way in ("INPUT", "OUTPUT"):
        tree.interface.new_socket("Geometry", in_out=way, socket_type="NodeSocketGeometry")
    square_, stone_, on, both, end = (tree.nodes.new(kind) for kind in (
        "NodeGroupInput", "GeometryNodeObjectInfo", "GeometryNodeInstanceOnPoints", "GeometryNodeJoinGeometry",
        "NodeGroupOutput"))
    stone_.inputs["Object"].default_value = stone
    tree.links.new(square_.outputs[0], on.inputs["Points"])
    tree.links.new(stone_.outputs["Geometry"], on.inputs["Instance"])
    tree.links.new(square_.outputs[0], both.inputs[0])
    tree.links.new(on.outputs[0], both.inputs[0])
    tree.links.new(both.outputs[0], end.inputs[0])
    square.modifiers.new("scatter", "NODES").node_group = tree
    return square


def dress(ob, map, paint=None):
    for k, corner in enumerate(ob.data.uv_layers.new(name=map).data):
        corner.uv = (0, 0.25, 0.5, 0.75)[k % 4], 0.5
    for corner in ob.data.color_attributes.new("paint", "FLOAT_COLOR", "CORNER").data if paint else ():
        corner.color = paint
    ob.data.materials.append(material(ob.name))
    return ob


# Stones that are switched off for renders, or in a collection that is; and what lies about them.
rock = dress(block("rock", -1, -1, 0, 1, 1, 2), "other map", (0.25, 1.0, 1.0, 1.0))
rock.hide_render = True
dress(scatter(level("bed", -50, -5, -40, 5, 1), rock), "map")
gem = block("gem", -1, -1, 0, 1, 1, 2)
scatter(level("tray", -30, -5, -20, 5, 1, detail=1.5), gem)
kit("gems", gem)

# A doorway cut by a block that nobody sees, and modifiers set one way for renders, another for the window.
wall, door = block("wall", -10, 0, 0, 0, 2, 8), block("door", -6, -1, -1, -4, 3, 5)
door.hide_render = True
cut = wall.modifiers.new("cut", "BOOLEAN")
cut.object, cut.operation = door, "DIFFERENCE"
steps = level("steps", 5, 0, 10, 5, 1).modifiers.new("finer", "SUBSURF")
steps.subdivision_type, steps.levels, steps.render_levels = "SIMPLE", 0, 2
level("one", 12, 0, 14, 5, 1).modifiers.new("many", "ARRAY").show_render = False

# In a kit: a text, and what particles put about.
sign = bpy.data.curves.new("sign", "FONT")
sign.body = "I"
stem, leaf = level("stem", -2, -2, 2, 2, 0), block("leaf", 0, 0, 0, 0.5, 0.5, 0.5)
leaf.hide_render, stem["detail"] = True, "fine"
stem.modifiers.new("leaves", "PARTICLE_SYSTEM")
grows = stem.particle_systems[0].settings
grows.type, grows.count, grows.particle_size = "HAIR", 7, 1.0
grows.render_type, grows.instance_object = "OBJECT", leaf
plants = kit("plants", stem, add("sign", sign, 0, 0, 5))
put("plant 1", plants, 20, 0, 1)
put("plant 2", plants, 30, 0, 1)

# In a kit: a thing of its own with a part that hangs under it.
gate = add("gate", None, 0, 0, 0)
gate["kind"], gate["key"] = "wall", 5
bars = block("bars", -1, -1, 0, 1, 1, 2)
bars.parent = gate
put("gate here", kit("gates", gate, bars), 10, 40, 1)

# Hidden from Blender's windows alone, each in its own way.
for k, hide in enumerate((lambda ob: ob.hide_set(True), lambda ob: setattr(ob, "hide_viewport", True),
                          lambda ob: setattr(kit("no eye", ob, off=False), "hide_viewport", True))):
    for ob in (block("unseen", -1, -1, 0, 1, 1, 2), level("walk.unseen", -1, -1, 1, 1, 0.0)):
        ob.location = 20 + 10 * k, 55, 3
        hide(ob)

# A mesh and a text, each on two objects with a material of their own.
word = bpy.data.curves.new("word", "FONT")
word.body = "I"
for data in (block("own", -1, -1, 0, 1, 1, 2).data, word):
    data.materials.append(None)
for k, (name, data) in enumerate((("own", None), ("own.001", bpy.data.meshes["own"]), ("word", word),
                                  ("word.001", word))):
    ob = add(name, data, 10 * k, 55, 0) if data else bpy.data.objects[name]
    ob.material_slots[0].link = "OBJECT"
    ob.material_slots[0].material = material(f"of {name}")

# On a path, and hung by Ctrl-P under something stretched.
way = bpy.data.curves.new("way", "CURVE")
way.dimensions, way.use_path = "3D", True
way.splines.new("POLY").points.add(1)
for k, point in enumerate(way.splines[0].points):
    point.co = 40 + 10 * k, 0, 2, 1
rides = block("cart", -1, -1, -1, 1, 1, 1).constraints.new("FOLLOW_PATH")
rides.target, rides.use_fixed_location, rides.offset_factor = add("way", way, 0, 0, 0), True, 0.5
beam = block("beam", -1, -1, -1, 1, 1, 1)
beam.location, beam.scale = (-30, 30, 5), (8, 1, 1)
for name in ("shade", "touch.4000", "start"):
    ob = add("start", None, 0, 0, 0) if name == "start" else block(name, -1, -1, -1, 1, 1, 1)
    ob.location, ob.rotation_euler.z = (-26, 30, 2), math.radians(45)
    bpy.context.view_layer.update()
    ob.parent, ob.matrix_parent_inverse = beam, beam.matrix_world.inverted()
bpy.data.objects["cart"].hide_viewport = True
beam.hide_set(True)

# Light: a lamp in a kit, over a plate, and over one that something nobody sees keeps in the dark.
lamp = bpy.data.lights.new("lamp", "POINT")
lamp.energy, lamp.shadow_soft_size = 5000.0, 0.1
lantern = kit("lantern", add("lamp", lamp, 0, 0, 0), block("shell", -0.5, -0.5, 1, 0.5, 0.5, 2))
for name, x in (("plate", 0), ("dark plate", 30)):
    level(name, x - 2, -42, x + 2, -38, 1)
    put(name + " lantern", lantern, x, -40, 12)
block("lid", 24, -46, 5, 36, -34, 6).visible_camera = False

# Two paints on a thing: the red one is what is painted on, and the green one has the camera icon.
for k, (name, asked) in enumerate((("any", [""]), ("none", [None]), ("red", ["red"]), ("both", ["red", ""]),
                                   ("gone", ["blue"]))):
    ob = block("paint " + name, 10 * k, 45, 0, 10 * k + 4, 49, 4)
    paints = ob.data.color_attributes
    for n, colour in (("red", (1.0, 0.1, 0.1, 1.0)), ("green", (0.1, 1.0, 0.1, 1.0))):
        for corner in paints.new(n, "FLOAT_COLOR", "CORNER").data:
            corner.color = colour
    paints.active_color_index, paints.render_color_index = 0, 1
    for want in asked:
        made = material(f"{name} {want}")
        if want is not None:
            node = made.node_tree.nodes.new("ShaderNodeVertexColor")
            node.layer_name = want
            made.node_tree.links.new(node.outputs[0], made.node_tree.nodes[0].inputs["Base Color"])
        ob.data.materials.append(made)
    ob.data.polygons[0].material_index = len(asked) - 1

# What has no faces.
fur = level("fur", -50, -45, -45, -40, 1)
fur.modifiers.new("hair", "PARTICLE_SYSTEM")
fur.particle_systems[0].settings.type = "HAIR"
add("fog", bpy.data.volumes.new("fog"), 0, 0, 0)
add("bald", bpy.data.hair_curves.new("bald"), 0, 0, 0)
'''

# A file, and one that has a kit and an object of it.
LIBRARY = MESHES + '''
jar = block("jar", -1, -1, 0, 1, 1, 2)
jar.data.materials.append(material("clay", **{"Base Color": (1.0, 0.5, 0.25, 1.0)}))
jar.modifiers.new("many", "ARRAY").relative_offset_displace = 2, 0, 0
shelf = bpy.data.collections.new("shelf")
bpy.context.scene.collection.children.link(shelf)
shelf.objects.link(jar)
bpy.ops.wm.save_as_mainfile(filepath=sys.argv[-1] + ".library.blend")
'''
LINKED = '''
with bpy.data.libraries.load(sys.argv[-1] + ".library.blend", link=True) as (_, here):
    here.collections, here.objects = ["shelf"], ["jar"]
bpy.context.scene.collection.objects.link(here.objects[0])
put("shelf here", here.collections[0], 0, 50, 0)
bpy.ops.wm.save_as_mainfile(filepath=sys.argv[-1])
'''


@unittest.skipUnless(a_blender(), NO_BLENDER)
class BlenderDraws(unittest.TestCase):
    """What is written is what a render draws."""

    @classmethod
    def setUpClass(cls):
        with tempfile.TemporaryDirectory() as folder:
            script, scene = os.path.join(folder, "s.py"), os.path.join(folder, "scene.blend")
            for text in (LIBRARY, DRAWN + LINKED):
                with open(script, "w") as f:
                    f.write(text)
                room.run_blender(a_blender(), script, [scene])
            said = io.StringIO()
            with redirect_stdout(said):
                cls.scene = room.Scene(room.scene_bytes(scene, a_blender(), bake=16, detail=0, least=0.0))
        cls.said = said.getvalue().splitlines()
        cls.looks = defaultdict(list)
        for node, matrix in cls.scene.room.look:
            for mesh in room.mesh_triangles(cls.scene.g, node, matrix):
                cls.looks[re.sub(r"\.\d+$", "", cls.scene.g.nodes[node]["name"])].append(mesh)

    def places(self, name):
        """The middles of the pieces that go by a name, with their number of triangles."""
        return sorted((*np.round((pos.min(0) + pos.max(0)) / 2, 2).tolist(), len(tris))
                      for _, pos, _, _, _, tris in self.looks[name])

    def test_what_is_scattered(self):
        for name, x, of_a_stone, faces in (("bed", -45, 12, 2), ("tray", -25, 48, 128)):    # the tray is cut fine
            self.assertEqual(self.places(f"copy in {name}"),
                             [(x + i, 2.0, k, of_a_stone) for i in (-5.0, 5.0) for k in (-5.0, 5.0)])
            self.assertEqual(self.places(name), [(x, 1.0, 0.0, faces)])
        self.assertEqual([self.looks[name] for name in ("rock", "gem", "door")], [[]] * 3)

    def test_what_scattered_things_look_like(self):
        for _, _, _, uv, colours, _ in self.looks["copy in bed"]:
            self.assertEqual(sorted(set(uv[:, 0].round(2))), [0.0, 0.25, 0.5, 0.75])
            self.assertTrue((colours[:, 0] <= 0.54 * colours[:, 1] + 0.01).all(), "its paint is lost")
        (_, _, _, uv, colours, _), = self.looks["bed"]
        self.assertEqual(sorted(set(uv[:, 0].round(2))), [0.0, 0.25, 0.5, 0.75])
        np.testing.assert_allclose(colours[:, 0], colours[:, 1], atol=1e-3)

    def test_modifiers_as_for_renders(self):
        (_, pos, _, _, _, tris), = self.looks["wall"]
        front = sum(np.linalg.norm(np.cross(b - a, c - a)) / 2 for a, b, c in pos[tris] if a[2] == b[2] == c[2] == 0)
        self.assertAlmostEqual(front, 10 * 8 - 2 * 5, places=3)
        self.assertEqual((self.places("steps")[0][3], self.places("one")), (2 * 16, [(13.0, 1.0, -2.5, 2)]))

    def test_kits(self):
        self.assertEqual([len(self.looks[name]) for name in ("stem", "sign", "leaf")], [2, 2, 14])
        for _, pos, _, _, _, tris in self.looks["sign"]:
            faces = {tuple(sorted(map(tuple, pos[t].round(3).tolist()))) for t in tris}
            self.assertEqual(len(faces), len(tris), "it is there twice")
        self.assertEqual([line for line in self.said if "detail" in line],
                         ["note: stem (x2): its `detail` is not one number, so its long edges stay as they are"])

    def test_a_thing_in_a_kit(self):
        gate, = (thing for thing in self.scene.things if thing.kind == "wall")
        (_, pos, _, _, _, tris), = (mesh for node, place in gate.look
                                    for mesh in room.mesh_triangles(self.scene.g, node, room.place_of(gate) @ place))
        self.assertEqual((gate.key, len(tris), pos.min(0).round(3).tolist(), pos.max(0).round(3).tolist()),
                         (5, 12, [9, 1, -41], [11, 3, -39]))
        self.assertEqual(self.looks["bars"], [])

    def test_what_blenders_windows_hide(self):
        self.assertEqual(self.places("unseen"), [(x, 4.0, -55.0, 12) for x in (20.0, 30.0, 40.0)])
        floors = sorted(tuple(((pos.min(0) + pos.max(0)) / 2).round(3).tolist())
                        for node, place in self.scene.room.walk
                        for _, pos, *_ in room.mesh_triangles(self.scene.g, node, place))
        self.assertEqual(floors, [(0, 0, 0), (20, 3, -55), (30, 3, -55), (40, 3, -55)])

    def test_materials_of_objects(self):
        for name in ("own", "word"):
            here = sorted(self.looks[name], key=lambda mesh: mesh[1][:, 0].min())
            self.assertEqual([self.scene.g.j["materials"][mesh[0]]["name"] for mesh in here],
                             [f"of {name}", f"of {name}.001"])

    def test_where_things_stand(self):
        self.assertEqual(self.places("cart"), [(45.0, 2.0, 0.0, 12)])
        thing, = (thing for thing in self.scene.things if thing.kind != "wall")
        (node, place), = thing.look
        (_, touch, *_), = room.mesh_triangles(self.scene.g, node, room.place_of(thing) @ place)
        r = math.sqrt(2)
        for pos in (self.looks["shade"][0][1], touch):      # turned by 45 degrees and not skewed
            np.testing.assert_allclose([pos.min(0), pos.max(0)], [(-26 - r, 1, -30 - r), (-26 + r, 3, r - 30)],
                                       atol=2e-3)
        place, heading = self.scene.start
        np.testing.assert_allclose((*place, heading), (-26, 2, -30, 45), atol=1e-2)

    def test_lamps_in_a_kit_and_what_only_throws_a_shadow(self):
        light = {name: self.looks[name][0][4][:, :3] for name in ("plate", "dark plate")}
        self.assertGreater(light["plate"].min(), 0.8)
        self.assertLess(light["dark plate"].max(), 0.4)
        self.assertEqual((self.looks["lid"], len(self.looks["shell"])), ([], 2))

    def test_which_paint_counts(self):
        for name, paint in (("any", 1), ("none", 0), ("red", 0), ("both", 1), ("gone", 0)):
            colours = np.vstack([colours for _, _, _, _, colours, _ in self.looks["paint " + name]])
            self.assertTrue((colours[:, paint] >= colours[:, 1 - paint] - 0.02).all(), name)
            self.assertGreater(colours[:, paint].max(), 3 * colours[:, 1 - paint].max(), name)
        self.assertEqual([line for line in self.said if "colour attribute" in line],
                         ["note: material gone blue: it goes by the colour attribute blue, which paint gone does not "
                          "have",
                          "note: paint both: its materials show the colour attributes green and red, and only the "
                          "first of them comes out"])

    def test_what_has_no_faces(self):
        self.assertEqual([line for line in self.said if "no faces" in line],
                         ["note: fog: a render draws a volume there, which has no faces, so it is left out",
                          "note: fur: a render draws hair there, which has no faces, so it is left out"])

    def test_another_files_things(self):
        self.assertEqual(self.places("jar"), [(2.0, 1.0, -50.0, 24), (2.0, 1.0, 0.0, 24)])
        for index, *_ in self.looks["jar"]:
            self.assertEqual(self.scene.g.j["materials"][index]["pbrMetallicRoughness"]["baseColorFactor"],
                             [1.0, 0.5, 0.25, 1.0])


# Things that hang where only Blender knows, which writes down where each is; and all that a scene may be
# set to that the tool has to get by. The floor is a closed body: it has no edge.
HUNG = MESHES + KITS + '''
import json
import os

mesh("walk", [(-80, -80, -2), (80, -80, -2), (80, 80, -2), (-80, 80, -2), (0, 0, 0)],
     [(3, 2, 1, 0), (0, 1, 4), (1, 2, 4), (2, 3, 4), (3, 0, 4)])
scene, layer = bpy.context.scene, bpy.context.view_layer


def under(parent, *things):
    "Hung with Ctrl-P, which leaves them where they are."
    layer.update()
    for ob in things:
        ob.parent, ob.matrix_parent_inverse = parent, parent.matrix_world.inverted()


def lamp(name, watts, x, y, z, kind="POINT", **settings):
    data = bpy.data.lights.new(name, kind)
    data.energy = watts
    return add(name, data, x, y, z, **settings)


# Under a lamp, which no file has: turned, and stretched by it.
panel = lamp("panel", 0.0, -40, -40, 10, "AREA", scale=(3, 1, 1))
shade, slant = block("shade", -2, -2, -1, 2, 2, 1), block("slant", -2, -2, -1, 2, 2, 1)
shade.location, shade.rotation_euler.z = (-40, -40, 7), math.radians(45)
under(panel, shade)
slant.parent, slant.location, slant.rotation_euler.z = panel, (0, 0, 3), math.radians(45)


# On a mast that leans, on something stretched: a wheel, a hub with a blade, a camera and a mark. Once in the
# scene and once in a kit.
def mill(name, key):
    base, mast = block(name + "base", -1, -1, -1, 1, 1, 1), block(name + "mast", -0.5, -0.5, 0, 0.5, 0.5, 12)
    base.location, base.scale = (0, -40, 1), (6, 1, 1)
    mast.location, mast.rotation_euler.y = (0, -40, 2), math.radians(30)
    wheel, blade = block(name + "wheel", -3, -0.3, -3, 3, 0.3, 3), block(name + "blade", 0, -0.3, -0.3, 6, 0.3, 0.3)
    hub, mark = (add(name + what, None, 6, y, 12.4) for what, y in (("hub", -39), ("mark", -38)))
    lens = add(name + "lens", bpy.data.cameras.new("lens"), 6, -43, 12.4)
    wheel.location, blade.location, hub["turn"] = (6, -41, 12.4), (6, -39, 12.4), 8.0
    wheel["kind"], wheel["key"], wheel["params"] = "roll1", key, "[-1, 0, 0, 0, 0, 1, 0, 0, 4, 2]"
    under(base, mast)
    under(mast, wheel, hub, mark, lens)
    under(hub, blade)
    return base, mast, wheel, hub, blade, mark, lens


base = mill("", 5)[0]
put("mill", kit("mills", *mill("far ", 6)), 0, -30, 0)


# A kit whose post is stretched, and whose arm is swung up, after it was all hung together. A plate lies
# just under where that brings its lamp.
post, arm = block("post", -0.5, -0.5, 0, 0.5, 0.5, 2), block("arm", 0, -0.3, -0.3, 8, 0.3, 0.3)
arm.location = 0, 0, 2
light, ball, touch = lamp("light", 250.0, 9, 0, 2), block("ball", -0.2, -0.2, -0.2, 0.2, 0.2, 0.2), \\
    block("touch.4000", -0.2, -0.2, -0.2, 0.2, 0.2, 0.2)
eye = add("eye", bpy.data.cameras.new("eye"), 8, 0, 2)
ball.location = touch.location = 8, 1, 2
under(post, arm)
under(arm, light, ball, touch, eye)
arm.rotation_euler.y, post.scale = math.radians(-45), (1, 1, 2)
put("lantern", kit("lanterns", post, arm, light, ball, touch, eye), 10, 0, 0)
layer.update()
x, y, z = next([*each.matrix_world.translation] for each in bpy.context.evaluated_depsgraph_get().object_instances
               if each.object.name == "light")
level("plate.lantern", x - 1, y - 1, x + 1, y + 1, z - 1)

# In a kit, a box to touch whose collection is switched off for renders.
frame, helper = block("frame", -5, -1, 0, 5, 1, 9), block("touch.4100", -8, -5, 0, 8, -2, 9)
door, helpers = kit("doors", frame, helper), bpy.data.collections.new("helpers")
door.children.link(helpers)
door.objects.unlink(helper)
helpers.objects.link(helper)
helpers.hide_render = True
put("door", door, 40, 0, 0)

# Kits that a camera does not see, or that light goes through. A plate lies under a lid of the second.
put("ghosts here", kit("ghosts", block("ghost", -1, -1, 0, 1, 1, 2)), 40, 20, 0).visible_camera = False
put("glass here", kit("lids", block("lid", -6, -6, 5, 6, 6, 6)), -40, 0, 0).visible_shadow = False
lamp("over the lid", 5000.0, -40, 0, 12)
level("plate.lid", -42, -2, -38, 2, 1)

# A lamp on the corners of a square, and what is under it, and under where it stands itself.
square = level("square", -45, 35, -35, 45, 9)
swarm = lamp("swarm", 1000.0, 30, 0, -5)
swarm.parent, square.instance_type = square, "VERTS"
level("plate.corner", -16, 34, -14, 36, 1)
level("plate.itself", 29, -1, 31, 1, -9)

# On its way at the frame that the scene is at.
ride, dye = block("ride", -1, -1, -1, 1, 1, 1), material("dye")
ride.data.materials.append(dye)
colour = dye.node_tree.nodes[0].inputs["Base Color"]
for frame, x in ((1, 0.0), (11, 1.0)):
    ride.location, colour.default_value = (10 * x, 60, 4), (x, 1.0, 1.0, 1.0)
    ride.keyframe_insert("location", frame=frame)
    colour.keyframe_insert("default_value", frame=frame)
scene.frame_set(6)

# What the tool cannot go by, and says.
picks = lamp("picks", 1000.0, 60, 60, 8)
picks.light_linking.receiver_collection = kit("picked", base, off=False)
level("plate.picked", 59, 59, 61, 61, 1)
block("chest", 60, 40, 0, 62, 42, 2).data["key"] = 7
missing = sys.argv[-1] + ".missing.blend"
jar = block("jar", 0, 0, 0, 1, 1, 1)
bpy.data.libraries.write(missing, {jar})
bpy.data.objects.remove(jar)
with bpy.data.libraries.load(missing, link=True) as (_, here):
    here.objects = ["jar"]
scene.collection.objects.link(here.objects[0])
os.remove(missing)

# Where all of it is, for Blender.
there = {}
layer.update()
for each in bpy.context.evaluated_depsgraph_get().object_instances:
    ob, place = each.object, each.matrix_world.copy()
    if ob.type != "MESH" or len(ob.data.vertices):
        corners = [place @ v.co for v in ob.data.vertices] if ob.type == "MESH" else [place.translation]
        there.setdefault(ob.name, []).append([[f(c[k] for c in corners) for k in range(3)] for f in (min, max)]
                                             + [[*place.translation]])
with open(sys.argv[-1] + ".json", "w") as f:
    json.dump(there, f)
scene.render.bake.use_selected_to_active = True
layer.use = False
bpy.ops.wm.save_as_mainfile(filepath=sys.argv[-1])
'''


@unittest.skipUnless(a_blender(), NO_BLENDER)
class BlenderPlaces(unittest.TestCase):
    """Everything is written where Blender has it, whatever it hangs under."""

    @classmethod
    def setUpClass(cls):
        with tempfile.TemporaryDirectory() as folder:
            script, scene = os.path.join(folder, "s.py"), os.path.join(folder, "scene.blend")
            with open(script, "w") as f:
                f.write(HUNG)
            room.run_blender(a_blender(), script, [scene])
            said = io.StringIO()
            with redirect_stdout(said):
                cls.scene = room.Scene(room.scene_bytes(scene, a_blender(), bake=32, detail=0, least=0.0))
            with open(scene + ".json") as f:        # its y and z are the file's -z and y
                cls.there = {name: [[(x, z, -y) for x, y, z in points] for points in all_]
                             for name, all_ in json.load(f).items()}
        cls.said = said.getvalue().splitlines()
        cls.pieces = defaultdict(list)
        for node, matrix in [*cls.scene.room.look,
                             *((node, room.place_of(thing) @ place) for thing in cls.scene.things
                               for node, place in thing.look)]:
            for mesh in room.mesh_triangles(cls.scene.g, node, matrix):
                cls.pieces[cls.named(node)].append(mesh)

    @classmethod
    def named(cls, node):
        """An object's name without the number that Blender gives the copy of a thing in a kit: that of
        touch.4000 is touch.4001, and has its key as a property."""
        name, extras = (cls.scene.g.nodes[node].get(k) or {} for k in ("name", "extras"))
        return f"touch.{extras['key']}" if name.startswith("touch") else re.sub(r"\.\d{3}$", "", name)

    def test_where_things_are(self):
        for name in ("shade", "slant", "mast", "wheel", "blade", "far mast", "far wheel", "far blade", "arm", "ball",
                     "ride", "touch.4000", "touch.4100"):
            with self.subTest(name):
                ((low, high, _),), ((_, pos, *_),) = self.there[name], self.pieces[name]
                low, high = np.minimum(low, high), np.maximum(low, high)
                np.testing.assert_allclose([pos.min(0), pos.max(0)], [low, high], atol=2e-3)
        dye = self.scene.g.j["materials"][self.pieces["ride"][0][0]]["pbrMetallicRoughness"]["baseColorFactor"]
        np.testing.assert_allclose(dye, [0.5, 1.0, 1.0, 1.0], atol=1e-3)

    def test_what_they_turn_about(self):
        def places(node, above):
            here = above @ gltf_export.trs_matrix(*self.scene.g.trs(node))
            yield self.named(node), here[:3, 3]
            for child in self.scene.g.nodes[node].get("children", ()):
                yield from places(child, here)

        nodes = dict(each for root in self.scene.g.j["scenes"][0]["nodes"] for each in places(root, np.eye(4)))
        for name in ("eye", "touch.4000", *(where + what for where in ("", "far ")
                                            for what in ("wheel", "hub", "mark", "lens"))):
            with self.subTest(name):
                np.testing.assert_allclose(nodes[name], self.there[name][0][2], atol=2e-3)
        self.assertEqual({(thing.kind, thing.key) for thing in self.scene.things},
                         {("roll1", 5), ("roll1", 6), ("goscript", 4000), ("goscript", 4100)})

    def test_light(self):
        def light(name):        # on a plate's upper side, for some hang in the air
            return self.pieces[name][0][4][:, :3].max()

        self.assertEqual(self.pieces["ghost"], [])
        self.assertEqual((len(self.pieces["frame"]), len(self.pieces["lid"])), (1, 1))
        for name, least, most in (("plate.lid", 0.6, 2.0), ("plate.corner", 0.6, 2.0), ("plate.itself", -1.0, 0.3),
                                  ("plate.picked", 0.6, 2.0), ("plate.lantern", 0.6, 2.0)):
            with self.subTest(name):
                self.assertTrue(least < light(name) < most, light(name))

    def test_what_is_said(self):
        said = [line for line in self.said if line.startswith("note: ")]
        self.assertEqual([re.sub(r"\S*missing.blend", "missing.blend", line) for line in said],
                         ["note: missing.blend: this file is not there, or without jar, which the scene has from it. "
                          "That is left out",
                          "note: picks: Light Linking says what it lights, which the bake cannot go by. It lights "
                          "everything"])
        self.assertIn("chest: the property `key` is on its mesh, where it says nothing. It goes on the object",
                      self.scene.notes)


# Faces on the same corners, as a sheet's two sides are when they are one mesh. Blender's subdivide_edges never
# came back from the first at 16 and 19, and crashed on the others at 4 and at 9.
FOLDED = MESHES + """
import faulthandler
sys.path.insert(0, sys.argv[-1])
import room_blend

faulthandler.dump_traceback_later(60, exit=True)
corners = [(-10, 0, 0), (10, 0, 0), (8, 0, 45.6), (-8, 0, 45.6)]
front, back = (0, 1, 2, 3), (3, 2, 1, 0)
for faces in [front, back], [front, back, front, back], [front, (0, 1, 2)], [front, (3, 1, 0)], [back, (0, 1, 3)]:
    for longest in 4, 9, 11.5, 16, 19, 30, 60:
        ob = mesh("folded", corners, faces)
        area = sum(f.area for f in ob.data.polygons)
        room_blend.cut(ob, longest)
        place = [v.co for v in ob.data.vertices]
        longer = max((place[a] - place[b]).length for a, b in (e.vertices for e in ob.data.edges))
        assert abs(sum(f.area for f in ob.data.polygons) - area) < 0.01 * area, (faces, longest, "its size")
        assert longer <= longest, (faces, longest, longer)
print("all came back")
"""


@unittest.skipUnless(a_blender(), NO_BLENDER)
class Folded(unittest.TestCase):
    def test_a_sheet_with_a_back_on_the_same_corners_is_cut(self):
        with tempfile.TemporaryDirectory() as folder:
            script = os.path.join(folder, "folded.py")
            with open(script, "w") as f:
                f.write(FOLDED)
            said = room.run_blender(a_blender(), script, [os.path.dirname(os.path.abspath(__file__))])
        self.assertIn("all came back", said)


if __name__ == "__main__":
    unittest.main()
