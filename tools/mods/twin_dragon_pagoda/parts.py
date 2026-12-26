"""The pieces the pagoda's rooms share: lanterns, columns, posts and rails against a wall, the
openings of doors and windows, hanging cloths, the dragons, chests, jars, crates, bales, drums,
rocks, bamboo and trees. The rooms' scenes (gate_hall.py, floor_one.py) and the battle stage's
(moon_court.py) build with them, on the kit (kit.py).

They name materials that a scene's KINDS must have: "dressed stone", "timber", "red lacquer",
"gilt", "iron", "paper lantern", "lit paper" and, for the dragons, their scales and eyes. The
things that only some rooms have want more: "glow" (pools of light), "dark", "glaze", "crate",
"straw", "drum skin", "stone", "bamboo", "blades" and "bark".
"""

import math

from kit import add, mul, unit

WARM, MOON, TEAL = (1.0, 0.60, 0.27), (0.42, 0.60, 1.0), (0.35, 0.85, 0.80)     # the lamps' colours
EYE = 22.0                                                  # about where the camera is


def lantern_of_stone(room, m, s, lit=True, paper="lit paper"):
    """A stone lantern, standing at 0, 0; `paper` is what its lit windows are of."""
    m.lathe([(2.3 * s, 0), (2.1 * s, 1.1 * s), (0.95 * s, 1.6 * s), (0.95 * s, 6.6 * s), (2.0 * s, 7.6 * s),
             (0, 7.7 * s)], 6,
            "dressed stone", tile=8.0, smooth=False)
    m.box(-1.35 * s, 1.35 * s, 7.6 * s, 10.7 * s, -1.35 * s, 1.35 * s, paper if lit else "dark", faces="nsew",
          whole=(0, 0, 1, 1), grain=False)
    m.lathe([(1.8 * s, 10.7 * s), (3.2 * s, 10.7 * s), (3.2 * s, 11.2 * s), (0.6 * s, 13.4 * s), (0, 15.2 * s)], 4,
            "dressed stone", tile=8.0, smooth=False, turn=45.0)


def column(m, x, z, head="nsewb"):
    """A red column. `head` are the sides of the blocks on its top that can be seen."""
    with m.placed((x, 0.0, z)):
        m.lathe([(4.0, 0.0), (4.0, 1.1), (2.5, 2.75)], 8, "dressed stone", tile=8.0, smooth=False, turn=22.5)
        m.lathe([(2.4, 4.6), (2.4, 11.6), (2.4, 18.6), (2.4, 25.6), (2.4, 32.4)], 10, "red lacquer", around=2.0,
                tile=8.0)
        m.lathe([(2.75, 2.7), (2.75, 4.3), (2.4, 4.6)], 10, "gilt", around=2.0, tile=8.0)
        m.lathe([(2.4, 32.4), (2.75, 32.8), (2.75, 34.6)], 10, "gilt", around=2.0, tile=8.0)
        m.box(-3.0, 3.0, 34.6, 36.6, -3.0, 3.0, "timber", tile=8.0, faces=head)
        m.box(-1.2, 1.2, 36.6, 38.6, -6.5, 6.5, "red lacquer", tile=8.0, faces=head)
        m.box(-6.5, 6.5, 36.6, 38.6, -1.2, 1.2, "red lacquer", tile=8.0, faces=head)


def post(m, looking, at, place, y0, y1, half=1.3, deep=1.3, material="timber"):
    """An upright timber against a wall."""
    low, high = place - half, place + half
    if looking == "n":
        m.box(low, high, y0, y1, at, at + deep, material, faces="ews")
    elif looking == "s":
        m.box(low, high, y0, y1, at - deep, at, material, faces="ewn")
    elif looking == "w":
        m.box(at, at + deep, y0, y1, low, high, material, faces="nse")
    else:
        m.box(at - deep, at, y0, y1, low, high, material, faces="nsw")


def rail(m, looking, at, low, high, y0, y1, deep=0.8, material="timber", tile=16.0, step=13.0):
    """A timber (or a stone foot) lying along a wall: its front, and its top, or its underside
    when it lies above the eye."""
    kw = dict(tile=tile, step=step)
    level = "t" if y1 < EYE else "b"
    if looking == "n":
        m.box(low, high, y0, y1, at, at + deep, material, faces="s" + level, **kw)
    elif looking == "s":
        m.box(low, high, y0, y1, at - deep, at, material, faces="n" + level, **kw)
    elif looking == "w":
        m.box(at, at + deep, y0, y1, low, high, material, faces="e" + level, **kw)
    else:
        m.box(at - deep, at, y0, y1, low, high, material, faces="w" + level, **kw)


def opening(m, looking, at, low, high, y0, y1, deep, material, tile=8.0, sill=True):
    """The sides, head and sill of an opening `deep` into a wall. Returns where its back is."""
    away = {"n": -1, "s": 1, "w": -1, "e": 1}[looking] * deep
    near, far = sorted((at, at + away))
    if looking in "ns":
        m.wall("w", low, near, far, y0, y1, material, tile=tile)
        m.wall("e", high, near, far, y0, y1, material, tile=tile)
        spots = (low, high, near, far)
    else:
        m.wall("n", low, near, far, y0, y1, material, tile=tile)
        m.wall("s", high, near, far, y0, y1, material, tile=tile)
        spots = (near, far, low, high)
    m.floor(y1, *spots, material, tile=tile, under=True)
    if sill:
        m.floor(y0, *spots, material, tile=tile)
    return at + away


def picture(m, looking, at, low, high, y0, y1, material, whole=(0, 0, 1, 1), step=8.0, **kw):
    m.wall(looking, at, low, high, y0, y1, material, whole=whole, step=step, **kw)


def hanging(m, looking, at, place, half, y0, y1, material):
    """A cloth hung on a rod, a little off the wall."""
    off = {"n": 1, "s": -1, "w": 1, "e": -1}[looking]
    picture(m, looking, at + 0.9 * off, place - half, place + half, y0, y1, material, step=7.0)
    low, high = sorted((at + 0.6 * off, at + 1.3 * off))
    if looking in "ns":
        m.box(place - half - 1.0, place + half + 1.0, y1, y1 + 0.7, low, high, "gilt", tile=8.0)
    else:
        m.box(low, high, y1, y1 + 0.7, place - half - 1.0, place + half + 1.0, "gilt", tile=8.0)


def bays(m, looking, at, places, top, doors=(), foot=3.0, base=0.0):
    """Posts at the places, and the stone foot and two rails between them, clear of `doors`
    [(low, high)]."""
    for place in places:
        post(m, looking, at, place, base, top)
    for a, b in zip(sorted(places), sorted(places)[1:]):
        a, b = a + 1.3, b - 1.3
        spans = [(a, b)]
        for low, high in doors:
            spans = [part for s in spans for part in ((s[0], min(s[1], low)), (max(s[0], high), s[1])) if part[1]
                     - part[0] > 0.2]
        for low, high in spans:
            rail(m, looking, at, low, high, base, base + foot, 0.8, "dressed stone", tile=12.0)
            rail(m, looking, at, low, high, base + 9.0, base + 10.4, 0.6)
        rail(m, looking, at, a, b, base + 32.6, base + 34.2, 0.8)


def dragon(m, turn, name, stout=1.0):
    """A dragon coiled up a column() that stands at 0, 0, and looking south. `turn` is 1 for
    one that winds up toward the east."""
    skin = f"{name} scales"
    count, path, radii = 48, [], []
    winds, r0 = 2.15, 3.35
    for i in range(count):
        t = i / (count - 1)
        a = math.radians(-20.0) + 2 * math.pi * winds * (t - 1.0)
        rise = 4.4 + 21.0 * t
        reach = r0 + 0.35 * math.sin(t * 9.0)
        path.append((turn * reach * math.sin(a), rise, reach * math.cos(a)))
        radii.append(1.12 * min(1.0, 0.10 + 1.6 * t ** 0.8) * (1.0 - 0.22 * max(0.0, (t - 0.8) / 0.2)))
    # the neck: off the column in a curve, and round to look south and a little down
    a, b = path[-1], unit(tuple(p - q for p, q in zip(path[-1], path[-2])))
    head = (turn * 3.4, 29.6, 8.2)
    p1, p2 = add(a, mul(b, 5.0)), add(head, (0.0, 1.9, -4.6))
    for k in range(1, 9):
        s = k / 8
        w = ((1 - s) ** 3, 3 * s * (1 - s) ** 2, 3 * s * s * (1 - s), s ** 3)
        path.append(tuple(w[0] * a[j] + w[1] * p1[j] + w[2] * p2[j] + w[3] * head[j] for j in range(3)))
        radii.append(0.87 - 0.05 * s)
    radii = [0.0, *(r * stout for r in radii[1:])]

    def outward(i):
        p = path[i]
        away = unit((p[0], 0.0, p[2]))
        lift = max(0.0, (i - count + 4) / 11.0)
        return unit(add(mul(away, 1.0 - min(lift, 1.0)), (0.0, lift, 0.0)))

    frames = m.tube(path, radii, 6, skin, around=2.0, tile=3.4, outward=outward)
    # the fins along its back
    for i in range(5, len(path) - 2, 2):
        p, on, out, _ = frames[i]
        r = radii[i]
        foot0, foot1 = add(p, add(mul(out, r * 0.8), mul(on, -0.75))), add(p, add(mul(out, r * 0.8), mul(on, 0.55)))
        tip = add(p, add(mul(out, r * 1.75 + 0.25), mul(on, -0.95)))
        m.face([foot0, foot1, tip], [(0.0, 0.1), (0.8, 0.1), (0.2, 0.9)], "gilt" if name == "gold"
               else "silver scales")
    # two forelegs that hold the column
    for i, side in ((count - 7, 1), (count - 12, -1)):
        p, on, out, across = frames[i]
        knee = add(p, add(mul(across, 2.0 * side), add(mul(out, 0.9), mul(on, -0.8))))
        foot = add(p, add(mul(across, 3.1 * side), add(mul(out, -0.5), mul(on, 0.9))))
        m.tube([p, knee, foot], [0.62 * stout, 0.50 * stout, 0.34 * stout], 5, skin, tile=3.4)
        for spread in (-0.8, 0.0, 0.8):
            tip = add(foot, add(mul(across, 0.9 * side), add(mul(on, 0.9 * spread + 0.3), mul(out, -0.6))))
            m.tube([foot, tip], [0.2, 0.0], 3, "gilt", tile=4.0)
    with m.placed(head, yaw=-turn * 16.0, pitch=14.0, scale=1.18 * stout):
        dragon_head(m, skin, name)


def dragon_head(m, skin, name):
    """A dragon's head at 0, 0 that looks along +z."""
    def loft(rings, material, tile=3.4):
        """Eight-sided rings (z, y, half width, half height), joined."""
        n, spots = 8, []
        for z, y, w, h in rings:
            spots.append([(w * math.sin(2 * math.pi * (k + 0.5) / n), y + h * math.cos(2 * math.pi * (k + 0.5) / n),
                           z)
                          for k in range(n)])
        for j in range(len(rings) - 1):
            for k in range(n):
                a, b = spots[j][k], spots[j][(k + 1) % n]
                c, d = spots[j + 1][(k + 1) % n], spots[j + 1][k]
                m.face([a, d, c, b], [(2 * k / n, rings[j][0] / tile), (2 * k / n, rings[j + 1][0] / tile),
                                      (2 * (k + 1) / n, rings[j + 1][0] / tile),
                                      (2 * (k + 1) / n, rings[j][0] / tile)],
                       material, smooth=True)

    horn = "gilt" if name == "gold" else "silver scales"
    loft([(-1.1, 0.0, 0.75, 0.75), (-0.4, 0.15, 1.15, 1.05), (0.5, 0.28, 1.12, 0.92), (1.3, 0.22, 0.78, 0.58),
          (2.4, 0.20, 0.66, 0.46), (3.1, 0.30, 0.74, 0.50), (3.5, 0.22, 0.42, 0.28), (3.6, 0.20, 0.0, 0.0)], skin)
    with m.placed((0.0, -0.45, 0.1), pitch=20.0):                   # the jaw, open
        loft([(-0.6, 0.0, 0.70, 0.40), (0.8, -0.1, 0.66, 0.30), (2.2, -0.05, 0.50, 0.24), (2.8, 0.05, 0.22, 0.14),
              (2.9, 0.05, 0.0, 0.0)], skin)
        m.face([(-0.42, 0.28, 0.3), (0.42, 0.28, 0.3), (0.3, 0.22, 2.4), (-0.3, 0.22, 2.4)][::-1], None,
               "red lacquer")
    for side in (-1, 1):
        m.tube([(0.55 * side, 0.9, -0.3), (0.95 * side, 1.7, -1.3), (1.15 * side, 2.0, -2.6),
                (1.0 * side, 2.7, -3.8)],
               [0.27, 0.23, 0.16, 0.0], 5, horn, tile=4.0)
        m.tube([(1.0 * side, 1.75, -1.5), (1.6 * side, 2.4, -1.7), (1.8 * side, 3.1, -2.1)], [0.16, 0.12, 0.0], 4,
               horn, tile=4.0)
        for k in range(4):                                          # the mane
            y = 0.75 - 0.55 * k
            m.face([(0.75 * side, y + 0.35, -0.35), (0.85 * side, y - 0.30, -0.35),
                    (1.75 * side, y + 0.1 - 0.12 * k, -2.5 + 0.25 * k)],
                   [(0.0, 0.0), (0.8, 0.0), (0.4, 0.9)], horn)
        with m.placed((0.80 * side, 0.78, 0.85)):                    # an eye under a brow
            m.lathe([(0.0, -0.30), (0.26, -0.12), (0.26, 0.12), (0.0, 0.30)], 5, f"{name} eye", smooth=False)
        m.face([(0.25 * side, 1.28, 1.35), (1.22 * side, 1.02, 1.25), (1.25 * side, 1.30, 0.05),
                (0.45 * side, 1.35, 0.1)],
               [(0, 0), (1, 0), (1, 1), (0, 1)], horn)
        m.tube([(0.62 * side, 0.15, 3.1), (1.7 * side, 0.35, 3.3), (2.4 * side, -0.55, 2.6),
                (3.1 * side, -0.75, 1.7)],
               [0.10, 0.08, 0.06, 0.0], 3, horn, tile=4.0)          # a whisker
        for z in (1.7, 2.9):
            m.tube([(0.42 * side, -0.10, z), (0.40 * side, -0.62, z + 0.05)], [0.13, 0.0], 3, "white paper")


def hung_lantern(room, x, y, z, top, watts=2600.0, scale=1.0, mesh="lanterns"):
    """A paper lantern whose middle is at y, on a cord from `top`, with its lamp, whose light
    goes through the paper."""
    m = room.mesh(mesh)
    m.shadow = False
    with m.placed((x, y, z), scale=scale):
        m.lathe([(1.35, -2.4), (2.25, -1.6), (2.65, 0.0), (2.25, 1.6), (1.35, 2.4)], 10, "paper lantern", around=2.0,
                whole=True)
        m.lathe([(0.0, -3.0), (1.35, -3.0), (1.35, -2.4)], 10, "iron", tile=8.0)
        m.lathe([(1.35, 2.4), (1.35, 3.0), (0.0, 3.2)], 10, "iron", tile=8.0)
        m.lathe([(0.0, -4.6), (0.35, -4.4), (0.12, -3.0)], 4, "red lacquer", tile=8.0)
    m.box(x - 0.12, x + 0.12, y + 3.0 * scale, top, z - 0.12, z + 0.12, "iron", faces="nsew", step=40.0)
    if watts:
        room.lamp(f"lantern {x:g} {z:g}", (x, y, z), watts, WARM, size=2.0)


# --- lights that a script puts on and out ------------------------------------------------------------


def own(room, name, key, kind="wall", params=None):
    """The mesh of a map object of its own, which the room's script can show and hide by its key
    (object_shown, docs/modding/field-scripts.md). What glows goes into an object of its own: the builder
    splits it off, and the script would hide the rest alone (build_rooms.py refuses that)."""
    m = room.mesh(name)
    m.says = {"kind": kind, "key": key, **({"params": params} if params else {})}
    m.shadow = False
    return m


def shine(m, at, size, tint, yaw=0.0, pitch=0.0):
    """A round glow in the air that faces south, turned; "glow" is added to what is behind it."""
    with m.placed(at, yaw=yaw, pitch=pitch):
        m.roundel(size, 12, "glow", tint)


def pool(m, x, y, z, size, tint):
    """The light of a lamp on the floor under it."""
    shine(m, (x, y + 0.2, z), size, tint, pitch=-90.0)


# --- things to stand in a room -----------------------------------------------------------------------


def doorway(m, looking, at, middle, half, y0, high, leaf, deep=2.4, frame="red lacquer", crown=True):
    """A pair of sliding doors in a wall that has a hole for them: the leaf's picture lies over
    both, the frame stands before the wall, and `crown` lays a beam and a gilt one on it."""
    low, far = middle - half, middle + half
    back = opening(m, looking, at, low, far, y0, y0 + high, deep, "timber")
    off = {"n": 1, "s": -1, "w": 1, "e": -1}[looking]
    way = {"n": 1, "s": -1, "w": -1, "e": 1}[looking]               # whether right is toward more
    halves = [((low, middle + 0.4), (0.0, 0, 0.52, 1)), ((middle - 0.4, far), (0.48, 0, 1.0, 1))]
    if way < 0:
        halves = [(halves[0][0], halves[1][1]), (halves[1][0], halves[0][1])]
    for n, ((a, b), whole) in enumerate(halves):
        picture(m, looking, back + 0.4 * off * n, a, b, y0, y0 + high, leaf, whole=whole)

    def beam(a, b, y, up, near, deep_, material):
        z0, z1 = sorted((at + near * off, at + (near + deep_) * off))
        if looking in "ns":
            m.box(a, b, y, y + up, z0, z1, material, tile=8.0, step=9.0)
        else:
            m.box(z0, z1, y, y + up, a, b, material, tile=8.0, step=9.0)

    for place in (low - 1.2, far + 1.2):
        beam(place - 1.2, place + 1.2, y0, high + 0.6, 0.0, 1.5, frame)
    if crown:
        beam(low - 4.0, far + 4.0, y0 + high + 0.6, 2.0, 0.0, 2.2, frame)
        beam(low - 5.0, far + 5.0, y0 + high + 2.6, 0.9, 0.0, 2.8, "gilt")


def chest(room, shut, opened, glow, at, yaw=0.0, scale=1.0):
    """A lacquered chest that faces south, turned: its body, its lid shut and open, and the glow out of
    the open one, as three objects of those keys."""
    m = room.mesh("chest")
    with m.placed(at, yaw=yaw, scale=scale):
        m.box(-4.2, 4.2, 0.0, 0.8, -2.9, 2.9, "gilt", tile=8.0, faces="nsewt")
        m.box(-3.8, 3.8, 0.8, 4.2, -2.5, 2.5, "red lacquer", tile=8.0, faces="nsew", grain=False)
        for x in (-3.0, 3.0):
            m.box(x - 0.45, x + 0.45, 0.8, 4.2, -2.62, 2.62, "gilt", tile=8.0, faces="nsew")
        m.floor(3.4, -3.8, 3.8, -2.5, 2.5, "dark")
        for z, looking in ((2.5, "n"), (-2.5, "s")):                 # its inner sides
            m.wall(looking, z * 0.98, -3.7, 3.7, 3.4, 4.2, "dark")
        m.box(-0.9, 0.9, 2.6, 4.4, 2.5, 2.95, "gilt", tile=8.0)
    for name, key, turn in (("chest lid", shut, 0.0), ("chest lid open", opened, -108.0)):
        m = own(room, name, key)
        m.shadow = key == shut
        with m.placed(at, yaw=yaw, scale=scale):
            with m.placed((0.0, 4.2, -2.5), pitch=turn):
                sides = 6
                rim = [(2.5 - 2.5 * math.cos(math.pi * k / sides), 1.9 * math.sin(math.pi * k / sides))
                       for k in range(sides + 1)]
                for (z0, y0), (z1, y1) in zip(rim, rim[1:]):         # from the back over to the front
                    for x0, x1, material, up in ((-3.85, 3.85, "red lacquer", 0.0), (-3.45, -2.55, "gilt", 0.1),
                                                 (2.55, 3.45, "gilt", 0.1)):
                        m.face([(x0, y1 + up, z1), (x1, y1 + up, z1), (x1, y0 + up, z0), (x0, y0 + up, z0)],
                               [(x0 / 8, z1 / 8), (x1 / 8, z1 / 8), (x1 / 8, z0 / 8), (x0 / 8, z0 / 8)], material)
                        if turn and material != "gilt":              # and its hollow, once it stands open
                            m.face([(x0, y0 * 0.9, z0), (x1, y0 * 0.9, z0), (x1, y1 * 0.9, z1), (x0, y1 * 0.9, z1)],
                                   None, "dark")
                for x, way in ((-3.85, -1), (3.85, 1)):
                    spots = [(x, y, z) for z, y in rim]
                    m.face(spots if way < 0 else spots[::-1],
                           [(z / 8, y / 8) for _, y, z in (spots if way < 0 else spots[::-1])], "red lacquer")
    m = own(room, "glow of the chest", glow)
    with m.placed(at, yaw=yaw, scale=scale):
        shine(m, (0.0, 4.6, 0.2), 4.6, (0.55, 0.40, 0.14), pitch=-35.0)


def jar(m, at, size=1.0, tint=(1.0, 1.0, 1.0), sides=9):
    with m.placed(at, scale=size):
        m.lathe([(1.5, 0.0), (2.5, 1.6), (2.8, 3.2), (2.2, 5.0), (1.35, 5.7), (1.55, 6.2)], sides, "glaze",
                whole=True, tint=tint)
        m.lathe([(1.55, 6.2), (0.9, 6.7), (0.0, 6.8)], sides, "timber", tile=6.0)


def crate(m, at, wide, high, deep, yaw=0.0):
    with m.placed(at, yaw=yaw):
        m.box(-wide / 2, wide / 2, 0.0, high, -deep / 2, deep / 2, "crate", faces="nsewt", step=99.0,
              whole=(0, 0, 1, 1), grain=False)


def bale(m, at, yaw=0.0, long=8.0, thick=2.1):
    """A bale of rice in straw, lying down along x."""
    with m.placed(add(at, (0.0, thick, 0.0)), yaw=yaw, roll=90.0):
        h = long / 2
        m.lathe([(0.0, -h), (thick * 0.72, -h + 0.1), (thick, -h * 0.72), (thick, h * 0.72), (thick * 0.72, h - 0.1),
                 (0.0, h)], 9,
                "straw", around=2.0, tile=6.0)


def drum(m, at, yaw=0.0, r=5.0, deep=6.0):
    """A drum whose skin faces south, turned, its middle at `at`."""
    with m.placed(at, yaw=yaw):
        with m.placed((0.0, 0.0, deep / 2)):
            m.roundel(r, 16, "drum skin")
        with m.placed((0.0, 0.0, -deep / 2), yaw=180.0):
            m.roundel(r, 16, "drum skin")
        with m.placed(pitch=90.0):
            m.lathe([(r, -deep / 2), (r * 1.13, -deep / 5), (r * 1.13, deep / 5), (r, deep / 2)], 16, "red lacquer",
                    around=4.0, tile=8.0)
            for y in (-deep / 2 + 0.3, deep / 2 - 0.3):
                m.lathe([(r * 1.02, y - 0.35), (r * 1.07, y - 0.35), (r * 1.07, y + 0.35), (r * 1.02, y + 0.35)], 16,
                        "gilt",
                        around=4.0, tile=8.0, smooth=False)


def boulder(m, at, size, rng, tint, squash=0.72, sides=8, foot=True):
    """A rough stone, half in the ground."""
    rings = 5
    spots = []
    for j in range(rings + 1):
        up = -0.25 + 1.25 * j / rings if foot else -1.0 + 2.0 * j / rings
        wide = math.sqrt(max(0.0, 1.0 - up * up))
        spots.append([])
        for k in range(sides):
            a, wild = 2 * math.pi * (k + 0.5 * (j % 2)) / sides, rng.uniform(0.80, 1.14)
            spots[j].append(add(at, (size * wide * wild * math.sin(a), size * squash * up * rng.uniform(0.90, 1.08),
                                     size * wide * wild * math.cos(a))))
    for j in range(rings):
        for k in range(sides):
            a, b, c, d = (j, k), (j, (k + 1) % sides), (j + 1, (k + 1) % sides), (j + 1, k)
            corners = [spots[p][q] for p, q in (a, b, c, d)]
            uvs = [(2.0 * q / sides, p * 0.32) for p, q in ((j, k), (j, k + 1), (j + 1, k + 1), (j + 1, k))]
            m.face(corners[:3], uvs[:3], "stone", tint)
            m.face([corners[0], corners[2], corners[3]], [uvs[0], uvs[2], uvs[3]], "stone", tint)


def tuft(m, at, size, rng, material, tint, cards=3):
    """A few cards of leaves that cross each other."""
    turn = rng.uniform(0.0, 180.0)
    for k in range(cards):
        with m.placed(at, yaw=turn + 180.0 * k / cards, pitch=rng.uniform(-28.0, 28.0), scale=size):
            m.sheet((-1.0, -0.85, 0.0), (1, 0, 0), (0, 1, 0), [0.0, 2.0], [0.0, 1.7], material, whole=(0, 0, 1, 1),
                    tint=tint)


def bamboo(m, x, y, z, high, rng, thick=0.55):
    """A stalk of bamboo with leaves about its upper half."""
    lean = rng.uniform(-0.10, 0.10), rng.uniform(-0.10, 0.10)
    path = [(x + lean[0] * high * t * t, y + high * t, z + lean[1] * high * t * t) for t in (0.0, 0.34, 0.68, 1.0)]
    green = (0.24, 0.40, 0.17) if rng.random() < 0.6 else (0.36, 0.44, 0.16)
    m.tube(path, [thick, thick * 0.92, thick * 0.7, thick * 0.3], 5, "bamboo", around=1.0, tile=5.0, tint=green)
    for t in (0.55, 0.74, 0.92):
        p = tuple(a + (b - a) * t for a, b in zip(path[0], path[-1]))
        tuft(m, p, rng.uniform(3.6, 5.2), rng, "blades", mul((0.30, 0.52, 0.20), rng.uniform(0.7, 1.15)), cards=2)


def tree(m, at, high, rng, material, tint, spread=1.0, clumps=11):
    """An old bent tree: a trunk, a few boughs, and clumps of leaves or blossom."""
    top = add(at, (rng.uniform(-0.12, 0.12) * high, high * 0.62, rng.uniform(-0.12, 0.12) * high))
    bend = add(at, (rng.uniform(-0.16, 0.16) * high, high * 0.32, rng.uniform(-0.10, 0.10) * high))
    m.tube([at, bend, top], [high * 0.060, high * 0.045, high * 0.030], 7, "bark", around=2.0, tile=8.0)
    ends = []
    for k in range(5):
        a = 2 * math.pi * k / 5 + rng.uniform(-0.4, 0.4)
        reach = high * rng.uniform(0.30, 0.46) * spread
        start = bend if k % 2 else top
        end = add(start, (reach * math.sin(a), high * rng.uniform(0.10, 0.28), reach * math.cos(a)))
        middle = add(tuple((p + q) / 2 for p, q in zip(start, end)), (0.0, high * 0.05, 0.0))
        m.tube([start, middle, end], [high * 0.026, high * 0.018, high * 0.008], 5, "bark", around=1.0, tile=8.0)
        ends += [end, middle]
    ends.append(add(top, (0.0, high * 0.18, 0.0)))
    for p in ends[:clumps]:
        size = high * rng.uniform(0.15, 0.21) * (0.7 + 0.3 * spread)
        tuft(m, add(p, (0.0, size * 0.3, 0.0)), size, rng, material, mul(tint, rng.uniform(0.75, 1.15)))
