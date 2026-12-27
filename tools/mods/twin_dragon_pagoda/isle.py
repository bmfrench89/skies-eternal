"""Draws the pagoda's rock as one sees it from the ship, for the world map, in Blender and saves it as an
ordinary .blend to go on with by hand (docs/twin-dragon-pagoda.md, slice 8).

    python tools/mods/twin_dragon_pagoda/build_rooms.py --blender <blender> isle [--write]

runs this inside Blender (`blender -b -P isle.py -- PICTURES OUT.blend`; a Python with the bpy module does as
well) and makes the game's file of it (tools/models/models.py island, docs/modding/islands.md).

It is the dock (dock.py) at half its size and from every side: the pier with its torii on the small rock in the
south, the long stair, and the pagoda's three storeys, with the Moon Court on its roof, on the great rock behind.
The map's own light falls on it. What is baked in is only how much of the open sky each place sees, and the
lanterns' light. Lengths here are the dock's; WHOLE makes the map's of them.
"""

import math
import os
import random
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import dock  # noqa: E402
from floor_one import ring_floor  # noqa: E402
from kit import WHITE, Matrix, Room, Vector, add, bpy, cuts, mul  # noqa: E402
from parts import boulder, tree  # noqa: E402

SCALE = 0.5
SHIFT = 80.0                                # to the south, so that the middle of it all is the scene's own
WHOLE = Matrix.Scale(SCALE, 4) @ Matrix.Translation((0.0, 0.0, SHIFT))
KINDS = {**dock.KINDS, "paper window": ("shoji", 0.80), "swell": ("puff", None)}
KINDS = {name: kind for name, kind in KINDS.items() if name in (
    "flagstones", "dressed stone", "ashlar", "red lacquer", "gilt", "timber", "roof tiles", "plaster", "paper window",
    "great gate", "gold seal", "silver seal", "paper lantern", "lit paper", "white stone", "rock", "stone", "boards",
    "bark", "leaves", "rope", "iron", "banner", "swell", "inlay")}
PICTURES = sorted({picture for picture, *_ in KINDS.values() if isinstance(picture, str)})
STONE = (0.90, 0.94, 1.00)
ROCK = (0.86, 0.84, 0.82)
MOSS = (0.40, 0.62, 0.30)
BEHIND = dock.FRONT - 44.0                  # the pagoda's middle (z)
LANDING = (0.0, 14.0, 128.0)                # off the pier's end, where the ship lies in the dock
STOREYS = ((44.0, 20.0, 8), (36.0, 17.0, 7), (28.5, 15.0, 5))    # half a side, height, how many windows wide


class Isle(Room):
    """A scene whose meshes, lamps and marks are all drawn in the dock's units."""

    def mesh(self, name):
        new = name not in self.meshes
        m = super().mesh(name)
        if new:
            m.matrix = WHOLE
        return m

    def lamp(self, name, at, watts, colour, size=1.0, shadow=True):
        return super().lamp(name, tuple(WHOLE @ Vector(at)), watts * SCALE ** 2, colour, size * SCALE,
                            shadow)

    def mark(self, name, at, size=8.0):
        """An empty: a ball is as large as it is scaled."""
        ob = self._stand(self.plan, name, None, tuple(WHOLE @ Vector(at)))
        ob.empty_display_type, ob.empty_display_size = "SPHERE", 1.0
        ob.scale = (size * SCALE,) * 3


# --- the pagoda ------------------------------------------------------------------------------------------


def storey(m, n, y):
    """One storey, the same on all four sides but for the gate in the first. Returns its roof's top."""
    half, high, bays = STOREYS[n]
    places = [-half + 2 * half * k / bays for k in range(bays + 1)]
    for quarter in range(4):
        with m.placed((0.0, 0.0, BEHIND), yaw=90.0 * quarter):
            m.wall("n", half, -half, half, y, y + high, "plaster", tile=30.0, step=99.0, tint=(1.0, 0.98, 0.94))
            for a, b in zip(places, places[1:]):
                if n == 0 and quarter == 0 and abs(a + b) < 24.0:
                    continue                                            # the Great Gate stands there
                m.wall("n", half + 0.4, a + 1.6, b - 1.6, y + high * 0.24, y + high * 0.78, "paper window",
                       whole=(0, 0, 1, 1), step=99.0)
            for p in places:
                m.box(p - 1.1, p + 1.1, y, y + high, half, half + 1.6, "red lacquer", tile=16.0, faces="sew",
                      step=99.0)
            for up in (0.12, 0.84):
                m.box(-half, half, y + high * up, y + high * up + 1.6, half, half + 1.3, "red lacquer", tile=16.0,
                      faces="stb", step=99.0)
    return roof(m, half, y + high, 7.0 if n < 2 else 4.5, half - 6.0 if n < 2 else half + 3.0)


def roof(m, half, top, rise, ridge):
    """A roof whose corners turn up, tiled above and of timber below."""
    eave, parts = half + 11.0, 6

    def lift(x):
        return 0.4 + 3.6 * abs(x / eave) ** 2.6

    for quarter in range(4):
        with m.placed((0.0, 0.0, BEHIND), yaw=90.0 * quarter):
            for k in range(parts):
                a, b = (eave * (2.0 * (k + s) / parts - 1.0) for s in (0, 1))
                c, d = (x * ridge / eave for x in (a, b))
                low, middle, high = [], [], []
                for x, inner in ((a, c), (b, d)):
                    low.append((x, top + lift(x) - 1.0, eave))
                    middle.append((0.5 * (x + inner), top + 0.36 * rise + 0.35 * lift(x), 0.5 * (eave + ridge)))
                    high.append((inner, top + rise, ridge))
                for (p, q), (r, s) in ((low, middle), (middle, high)):
                    points = [p, q, s, r]
                    m.face(points, [(v[0] / 12.0, (eave - v[2]) / 12.0) for v in points], "roof tiles", WHITE, True)
                p, q = low
                rim = [add(p, (0.0, -1.4, 0.0)), add(q, (0.0, -1.4, 0.0)), q, p]
                m.face(rim, [(v[0] / 8.0, v[1] / 8.0) for v in rim], "gilt")
                r, s = (half * a / eave, top - 0.8, half), (half * b / eave, top - 0.8, half)
                under = [rim[1], rim[0], r, s]
                m.face(under, [(v[0] / 16.0, v[2] / 16.0) for v in under], "timber")
    return top + rise


def the_pagoda(room):
    m = room.mesh("pagoda")
    y = dock.STAIR_Y
    m.box(-54.0, 54.0, y - 1.0, y + 2.2, BEHIND - 54.0, dock.FRONT + 10.0, "dressed stone", tile=16.0, faces="nsewt",
          step=60.0, tint=STONE)
    m.box(-52.0, 52.0, y - 24.0, y - 1.0, BEHIND - 52.0, dock.FRONT + 8.0, "ashlar", tile=20.0, faces="nsew",
          step=60.0, tint=STONE)
    y += 2.2
    for n in range(len(STOREYS)):
        y = storey(m, n, y)
    m.floor(y, -31.5, 31.5, BEHIND - 31.5, BEHIND + 31.5, "flagstones", tile=30.0, step=70.0, tint=STONE)
    for quarter in range(4):
        with m.placed((0.0, y, BEHIND), yaw=90.0 * quarter):
            for up in (1.6, 4.4):                                       # the court's balustrade
                m.box(-30.6, 30.6, up, up + 0.9, 29.8, 30.8, "red lacquer", tile=16.0, faces="nstb", step=99.0)
            for x in cuts(-30.0, 30.0, 10.0):
                m.box(x - 0.6, x + 0.6, 0.0, 6.0, 29.6, 30.9, "red lacquer", tile=16.0, faces="nsew", step=99.0)
            m.box(22.5, 25.5, 0.0, 21.0, 22.5, 25.5, "red lacquer", tile=16.0, faces="nsew", step=99.0)
            m.box(-27.0, 27.0, 16.0, 18.0, 23.2, 24.8, "red lacquer", tile=16.0, faces="nstb", step=99.0)
            m.box(-29.0, 29.0, 21.0, 23.6, 21.4, 26.6, "roof tiles", tile=12.0, step=99.0)

    gate, y, at = room.mesh("great gate"), dock.STAIR_Y + 2.2, dock.FRONT
    gate.sheet((-9.4, y, at + 1.0), (1, 0, 0), (0, 1, 0), [0.0, 9.4, 18.8], [0.0, 16.4], "great gate",
               whole=(0, 0, 2, 1))
    for x in (-10.4, 10.4):
        gate.box(x - 1.5, x + 1.5, y, y + 17.6, at, at + 3.4, "red lacquer", tile=16.0, faces="sew", step=99.0)
    gate.box(-15.0, 15.0, y + 17.0, y + 19.4, at, at + 4.0, "red lacquer", tile=16.0, faces="sewtb", step=99.0)
    for x, stuff in ((-3.4, "gold seal"), (3.4, "silver seal")):
        gate.sheet((x - 2.6, y + 5.0, at + 1.3), (1, 0, 0), (0, 1, 0), [0.0, 5.2], [0.0, 8.0], stuff,
                   whole=(0, 0, 1, 1))
    for x in (-19.0, 19.0):
        with gate.placed((x, y + 12.0, at + 6.4)):
            gate.lathe([(1.5, -3.0), (2.4, 0.0), (1.5, 3.0)], 8, "paper lantern", whole=True)
    room.lamp("before the great gate", (0.0, y + 14.0, at + 20.0), 5000.0, (1.0, 0.62, 0.32), size=6.0, shadow=False)


# --- the rocks and the way up ------------------------------------------------------------------------------


def the_rocks(room, rng):
    m = room.mesh("rock")
    top = dock.STAIR_Y - 0.3
    small = [(0.0, -88.0), (17.0, -72.0), (33.0, -46.0), (50.0, -20.0), (62.0, -5.0), (58.0, -0.6), (0.0, -0.4)]
    dock.crag(m, (0.0, 0.0, dock.MIDDLE), small, 14, rng, ROCK, turn=11.25)
    great = [(34.0, -112.0), (58.0, -82.0), (84.0, -42.0), (98.0, -8.0), (90.0, 4.0), (76.0, 13.0), (63.0, 20.0),
             (55.0, top), (0.0, top)]
    dock.crag(m, (0.0, 0.0, BEHIND), great, 18, rng, ROCK, turn=10.0, wild=0.08, wide=1.35)
    for at, size, sides in (((-104.0, -44.0, 46.0), 15.0, 9), ((118.0, 6.0, -44.0), 19.0, 10),
                            ((-150.0, 24.0, -120.0), 12.0, 8), ((70.0, -62.0, 38.0), 9.0, 8)):
        profile = [(0.0, -1.7 * size), (0.5 * size, -1.0 * size), (0.95 * size, -0.2 * size), (0.9 * size, 0.0),
                   (0.0, 0.1 * size)]
        dock.crag(m, at, profile, sides, rng, ROCK, wild=0.09)
    overgrown(m)

    ground, plants, stones = room.mesh("ground"), room.mesh("plants"), room.mesh("stones")
    with ground.placed((0.0, 0.0, dock.MIDDLE)):
        ring_floor(ground, 0.0, 34.0, 16, "flagstones", tile=20.0, tint=STONE, turn=11.25)
        ring_floor(ground, 34.0, 38.6, 16, "inlay", around=12, turn=11.25)
        ring_floor(ground, 38.6, 47.5, 16, "flagstones", tile=20.0, tint=mul(STONE, 0.92), turn=11.25)
    for a, r, size in ((38.0, 53.0, 4.6), (62.0, 55.0, 6.4), (118.0, 57.0, 7.0), (-36.0, 54.0, 5.4),
                       (-95.0, 57.0, 7.2), (-146.0, 53.0, 5.6)):
        t = math.radians(a)
        boulder(stones, (r * math.sin(t), -0.6, dock.MIDDLE + r * math.cos(t)), size, rng, (0.74, 0.76, 0.80))
    green, blossom = (0.42, 0.66, 0.36), (0.36, 0.56, 0.34)
    spots = [(math.sin(math.radians(a)) * r, -0.8, dock.MIDDLE + math.cos(math.radians(a)) * r, high)
             for a, r, high in ((80.0, 55.0, 22.0), (-52.0, 56.0, 18.0), (-108.0, 56.0, 25.0), (130.0, 56.0, 19.0))]
    spots += [(96.0, 9.0, BEHIND + 30.0, 27.0), (-98.0, 8.0, BEHIND + 24.0, 30.0), (92.0, 9.0, BEHIND - 38.0, 24.0),
              (-90.0, 9.0, BEHIND - 44.0, 26.0), (118.0, 7.2, -44.0, 17.0), (-150.0, 24.6, -120.0, 13.0)]
    for k, (x, y, z, high) in enumerate(spots):
        tree(plants, (x, y, z), high, rng, "leaves", green if k % 2 else blossom, spread=1.35, clumps=8)


def overgrown(m):
    """Moss on the rock where it is flat enough to hold some."""
    for k, (numbers, uvs, material, tints, smooth) in enumerate(m.faces):
        a, b, c = (Vector(m.points[n]) for n in numbers[:3])
        up = (b - a).cross(c - a).normalized().z                        # Blender's z is up
        if up > 0.45:
            thick = min(1.0, (up - 0.45) / 0.3)
            green = [tuple(p + (q - p) * thick for p, q in zip(tint, mul(MOSS, sum(tint) / sum(ROCK))))
                     for tint in tints]
            m.faces[k] = numbers, uvs, material, green, smooth


def the_way_up(room, rng):
    """The pier, the torii and the long stair with its walls and lanterns."""
    m = room.mesh("way up")
    m.box(-dock.PIER, dock.PIER, -1.2, 0.0, dock.PIER_N, dock.PIER_S, "boards", tile=24.0, faces="nsewtb", step=99.0,
          tint=(1.0, 0.94, 0.86))
    for side in (-1, 1):
        for k in range(6):
            z = dock.PIER_N + 3.0 + 15.2 * k
            m.box(*sorted((side * dock.PIER - 0.9, side * dock.PIER + 0.9)), -26.0 if k % 2 else -10.0, 7.2, z - 0.9,
                  z + 0.9, "timber", tile=12.0, faces="nsewt", step=99.0)
        m.tube([(side * dock.PIER, 6.2, dock.PIER_N + 3.0), (side * dock.PIER, 6.2, dock.PIER_N + 79.0)], [0.4, 0.4],
               4, "rope", tile=4.0)
        lamp = room.mesh("pier lanterns")
        with lamp.placed((side * (dock.PIER + 0.4), 10.0, dock.PIER_S - 4.0)):
            lamp.lathe([(1.1, -2.6), (1.8, 0.0), (1.1, 2.6)], 7, "paper lantern", whole=True)
            lamp.box(-0.3, 0.3, -10.0, 4.0, -0.3, 0.3, "timber", tile=8.0, faces="nsew", step=99.0)
    dock.torii(room)
    stair, count = room.mesh("long stair"), 9
    deep, high = (dock.STAIR_S - dock.STAIR_N) / count, dock.STAIR_Y / count
    for k in range(count):
        z, y = dock.STAIR_S - deep * k, high * k
        stair.wall("n", z, -dock.STAIR, dock.STAIR, y, y + high, "dressed stone", tile=12.0, step=99.0,
                   tint=mul(STONE, 0.72))
        stair.floor(y + high, -dock.STAIR, dock.STAIR, z - deep, z, "dressed stone", tile=12.0, step=99.0, tint=STONE)
    for side in (-1, 1):
        x0, x1 = sorted((dock.STAIR * side, (dock.STAIR + 3.0) * side))
        ends = [(dock.STAIR_S + 1.0, 2.8), (dock.STAIR_N, 2.8 + dock.STAIR_Y)]
        (z1, y1), (z0, y0) = ends
        for x, way in ((x0, -1), (x1, 1)):
            points = [(x, y1 - 24.0, z1), (x, y0 - 24.0, z0), (x, y0, z0), (x, y1, z1)]
            stair.face(points[::way], [(p[2] / 16.0, p[1] / 16.0) for p in points][::way], "ashlar", STONE)
        points = [(x0, y1, z1), (x1, y1, z1), (x1, y0, z0), (x0, y0, z0)]
        stair.face(points, [(p[0] / 12.0, p[2] / 12.0) for p in points], "dressed stone", STONE)
        stair.wall("n", z1, x0, x1, y1 - 24.0, y1, "ashlar", tile=16.0, tint=STONE, step=99.0)
        for k in range(4):
            t = (k + 0.4) / 4.0
            lamp = room.mesh("stair lanterns")
            with lamp.placed(((x0 + x1) / 2, y1 + (y0 - y1) * t - 0.3, z1 + (z0 - z1) * t)):
                lamp.box(-1.2, 1.2, 0.0, 3.4, -1.2, 1.2, "lit paper", faces="nsew", whole=(0, 0, 1, 1), grain=False)
                lamp.lathe([(2.6, 3.4), (0.0, 5.4)], 4, "roof tiles", around=4.0, tile=6.0, smooth=False, turn=45.0)
    for k, y in enumerate((8.0, 18.0)):
        room.lamp(f"stair {k}", (0.0, y + 9.0, dock.STAIR_S - 12.0 - 32.0 * k), 1600.0, (1.0, 0.64, 0.34), size=4.0,
                  shadow=False)


def swell(m, at, size, rng):
    """A swell of cloud, white, for the map's light to shade: broad, flat below, its picture's folds over it."""
    round_, up, turn = 10, 6, rng.uniform(0.0, 6.0)
    rings = []
    for j in range(up + 1):
        h = math.pi * (j / up - 0.5)
        rings.append([])
        for k in range(round_):
            a = 2 * math.pi * k / round_
            r = size * (1.0 + 0.07 * math.sin(3 * a + turn) * math.cos(h) + 0.05 * math.sin(4 * a + 3 * h + turn))
            rings[j].append(add(at, (r * math.cos(h) * math.sin(a), (0.80 if j > up / 2 else 0.34) * r * math.sin(h),
                                     r * math.cos(h) * math.cos(a))))
    for j in range(up):
        for k in range(round_):
            corners = [(j, k), (j, k + 1), (j + 1, k + 1), (j + 1, k)]
            m.face([rings[p][q % round_] for p, q in corners], [(2.0 * q / round_, p / up) for p, q in corners],
                   "swell", smooth=True)


def the_clouds(room, rng):
    """What the great rock's foot stands in."""
    m = room.mesh("clouds")
    for r, y, count, size in ((40.0, -104.0, 7, 50.0), (84.0, -100.0, 11, 44.0), (112.0, -104.0, 13, 30.0)):
        for k in range(count):
            a = 2 * math.pi * (k + rng.uniform(-0.25, 0.25)) / count
            swell(m, (1.25 * r * math.sin(a), y + rng.uniform(-9.0, 9.0), BEHIND + r * math.cos(a)),
                  size * rng.uniform(0.8, 1.25), rng)
    for x, y, z, size in ((-34.0, -88.0, 0.0, 34.0), (8.0, -84.0, 26.0, 33.0), (42.0, -90.0, 4.0, 32.0),
                          (-6.0, -96.0, -34.0, 44.0), (-60.0, -98.0, -34.0, 30.0), (66.0, -98.0, -40.0, 34.0)):
        swell(m, (x, y, z), size, rng)


# --- for the ship ------------------------------------------------------------------------------------------


# Balls that fill the rocks and the pagoda, in the map's lengths from the island's middle: what for, where, how
# large. One with a place to the side is there on both sides. No more than a wing's length of rock or roof is
# outside them, and none stands out by more than that. The pier, the stair's foot and the clouds are open.
SOLID = (
    ("small rock", (0.0, -19.0, 34.0), 22.0), ("small rock's rim", (14.0, -8.0, 24.0), 10.0),
    ("small rock's front", (15.0, -8.0, 46.0), 10.0), ("stair", (0.0, -2.0, -10.0), 17.0),
    ("great rock", (0.0, -22.0, -49.0), 37.0), ("great rock's side", (33.0, -17.0, -49.0), 30.0),
    ("great rock's rim", (53.0, -8.0, -44.0), 15.0), ("great rock's back", (0.0, -9.0, -80.0), 17.0),
    ("great rock's corner", (28.0, -9.0, -76.0), 18.0), ("great rock's shoulder", (27.0, -5.0, -24.0), 17.0),
    ("great rock's front", (19.0, -16.0, -17.0), 14.0), ("great rock's terrace", (16.0, 0.0, -78.0), 16.0),
    ("storey's front", (14.0, 20.0, -35.0), 20.0), ("storey's back", (14.0, 20.0, -63.0), 20.0),
    ("roof", (0.0, 45.0, -49.0), 22.0))
# The four small ones that ride along beside it, each on one side only.
ADRIFT = ((-52.0, -28.0, 63.0, 7.0), (59.0, -5.0, 18.0, 9.0), (-75.0, 7.0, -20.0, 6.0), (35.0, -35.0, 59.0, 5.0))


def what_is_solid(room):
    """The balls, and the place to land."""
    def ball(name, at, size):
        room.mark("solid " + name, tuple(WHOLE.inverted() @ Vector(at)), size / SCALE)

    for name, (x, y, z), size in SOLID:
        for side in (-1.0, 1.0) if x else (1.0,):
            ball(name if not x else name + (" west" if side < 0 else " east"), (side * x, y, z), size)
    for k, (x, y, z, size) in enumerate(ADRIFT):
        ball(f"rock adrift {k}", (x, y, z), size)
    room.mark("landing.4362", LANDING, 12.0)


def the_sky(scene):
    """An open sky of one light, for the bake: a place is as dark as the rock and the roofs hide it."""
    world = bpy.data.worlds.new("open sky")
    if not world.node_tree:
        world.use_nodes = True
    world.node_tree.nodes["Background"].inputs["Color"].default_value = (0.94, 0.97, 1.0, 1.0)
    world.node_tree.nodes["Background"].inputs["Strength"].default_value = 1.0
    scene.world = world


def isle(room):
    rng = random.Random(4362)
    the_sky(room.scene)
    the_rocks(room, rng)
    the_pagoda(room)
    the_way_up(room, rng)
    the_clouds(room, rng)
    what_is_solid(room)
    at, to = (WHOLE @ Vector(v) for v in ((130.0, 60.0, 260.0), (0.0, 20.0, -80.0)))
    room.camera("view from the ship", tuple(at), tuple(to))


def main(pictures, out):
    room = Isle(pictures, KINDS)
    isle(room)
    room.save(out)
    print(f"wrote {out}: {sum(len(m.points) for m in room.meshes.values())} points, "
          f"{sum(len(m.faces) for m in room.meshes.values())} faces in {len(room.meshes)} objects")


if __name__ == "__main__":
    main(*(sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else sys.argv[1:]))
