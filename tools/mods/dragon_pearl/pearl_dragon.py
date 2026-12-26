"""The two dragons: one model each, a train of rings that the skin is stretched over.

Every ring of the body is a part of its own, and the file's motion moves it along the flight
(pearl_flight.py). The skin's strips join the rings' corners, so the body bends like a rope and
never breaks at a joint. The head, the jaw, the legs and the tail's tuft are solid parts from
Blender (pearl_models.py) that ride on the rings; the whiskers trail behind the nose.
Along a part +Z is toward the head, +Y toward its back, +X to its left.
"""

import math

import numpy as np

import pearl_flight as F
from pearl_file import Paint, Part, angles_of
from pearl_textures import spot

SPACING = 2.4
RINGS = int(F.LENGTH / SPACING) + 1
SIDES = 10
# (how far down the body, 0 the neck to 1 the tail; its half thickness)
GIRTH = ((0.0, 2.3), (0.08, 2.35), (0.28, 2.85), (0.50, 2.7), (0.72, 1.9), (0.9, 1.0), (1.0, 0.5))
FIN = ((0.0, 1.8), (0.1, 2.4), (0.5, 2.5), (0.8, 1.6), (1.0, 0.8))
LEGS = ((7, "foreleg"), (20, "hindleg"))
WHISKER = (10, 2.0)         # how many joints a whisker has, and how far apart
# the whisker's first joints beside the head: out, up and ahead of the neck
WAYS = ((1.5, 1.0, 10.3), (3.2, 1.6, 10.9), (4.9, 1.7, 10.0), (5.9, 1.5, 8.3), (6.3, 1.2, 6.4), (6.4, 1.0, 4.4),
        (6.4, 1.0, 2.2))
BELLY = 0.494               # the picture's half that is body, less a hair
GLOW = {"gold": (0.62, 0.30, 0.07), "silver": (0.12, 0.28, 0.66)}       # the light round the body
EYES = {"gold": (0.35, 0.85, 1.0), "silver": (1.0, 0.70, 0.25)}         # and before the eyes


def along(table, t):
    return float(np.interp(t, [a for a, _ in table], [b for _, b in table]))


def turn_from(way, back):
    """The turn that takes +Z to the way and +Y to the back."""
    z = F.unit(way)
    x = F.unit(np.cross(back, z))
    return np.column_stack([x, np.cross(z, x), z])


def grey(shade):
    v = int(round(np.clip(shade, 0, 1) * 255))
    return (v, v, v, 255)


class Skin:
    """The paints of a dragon: its picture, then the light on it, over the same faces."""

    def __init__(self, tone):
        self.paints = [Paint(f"dp_{tone}"), Paint(f"dp_{tone}_shade", "shade", light_map=True)]
        self.eye = self.paints[0]

    def face(self, part, *corners):
        for paint in self.paints:
            part.face(paint, *corners)

    def quad(self, part, a, b, c, d):
        self.face(part, a, b, c)
        self.face(part, a, c, d)

    def solid(self, part, pieces, mirror=False):
        """Blender's pieces (pearl_models.py) as faces of a part. A corner is drawn twice, by the
        picture and by the light, so its shade is the root of the one that was measured."""
        side = -1.0 if mirror else 1.0
        for piece in pieces:
            ids, place = [], piece["place"]
            least = {"claw": 0.7, "eye": 1.0}.get(place, 0.25)
            for (x, y, z), (nx, ny, nz), shade in zip(piece["corners"], piece["normals"], piece["shade"]):
                ids.append(part.corner((x * side, y, z), (nx * side, ny, nz),
                                       grey(math.sqrt(least + (1 - least) * shade))))
            for f in piece["faces"]:
                corners = [(part, ids[i], spot(place, *piece["uvs"][i])) for i in f]
                corners = corners[::-1] if mirror else corners
                if place == "eye":          # its own light: nothing shades it
                    part.face(self.eye, *corners)
                else:
                    self.face(part, *corners)


def eye_light(head, aura, colour):
    """A small fan of light before each eye, bright in its middle."""
    for side in (-1, 1):
        middle = np.array([2.95 * side, 2.15, 3.75])
        out = F.unit(np.array([side, 0.22, 0.45]))
        across = F.unit(np.cross((0.0, 1.0, 0.0), out))
        over = np.cross(out, across)
        hub = head.corner(middle, out, tuple(int(c * 255) for c in colour) + (255,))
        rim = [head.corner(middle + (across * math.cos(a) + over * math.sin(a)) * 2.3, out, (0, 0, 0, 255))
               for a in (2 * math.pi * k / 8 for k in range(8))]
        for k in range(8):
            head.face(aura, *((head, i, (0.02, 0.5)) for i in (hub, rim[k], rim[(k + 1) % 8])))


def whiskers(head, skin):
    """Two long whiskers of joints that only move, on the head; their threads are drawn by the skin."""
    out = []
    for side in (-1, 1):
        joints = []
        for k in range(WHISKER[0]):
            p = head.add(Part(f"whisker{side}{k}"))
            r = 0.30 * (1 - k / (WHISKER[0] - 1)) + 0.05
            p.ids = [p.corner(q, F.unit(q), (255, 255, 255, 255))
                     for q in ((r, 0, 0), (0, r, 0), (0, 0, r), (-r * 0.6,) * 3)]
            joints.append(p)
        out.append((side, joints))
    return out


def body(tone, solids, skin, aura=None):
    """The dragon at no pose: its tree, and the parts that move by name. Without `aura`, no light is round it."""
    root = Part("dragon")
    lengths = [k * SPACING for k in range(RINGS)]
    rings, tile = [], 0.0
    for k, back in enumerate(lengths):
        t = back / F.LENGTH
        r = along(GIRTH, t)
        if k:
            tile += SPACING / (math.pi * r)
        ring = root.add(Part(f"ring{k}"))
        ring.r, ring.v = r, tile
        ring.ids = []
        for j in range(SIDES):
            a = 2 * math.pi * j / SIDES
            ring.ids.append(ring.corner((r * math.sin(a), r * 1.06 * math.cos(a), 0.0),
                                        (math.sin(a), math.cos(a), 0.0)))
        h = along(FIN, t)
        ring.fin = {}
        for s in (-1, 1):       # the fin's two faces, a wedge that meets at the edge
            ring.fin[s] = (ring.corner((s * 0.30, r * 0.93, 0.0), F.unit((s, 0.5, 0.0)), grey(0.72)),
                           ring.corner((s * 0.03, r + h, -SPACING * 0.75), F.unit((s, 0.8, 0.2))))
        # two crossed ribbons of light along the body, bright where they are inside it
        w = r * 1.75 + 1.5
        lit = tuple(int(c * 255 * min(1.0, 0.35 + 3.0 * t)) for c in GLOW[tone]) + (255,)
        ring.aura = [ring.corner(q, (0, 1, 0), lit if i == 0 else (0, 0, 0, 255))
                     for i, q in enumerate(((0, 0, 0), (0, w, 0), (0, -w, 0), (w, 0, 0), (-w, 0, 0)))]
        rings.append(ring)
    limbs = []
    for at, which in LEGS:
        for side in (-1, 1):
            r = rings[at].r
            limb = rings[at].add(Part(f"{which}{side}", (side * r * 0.70, -r * 0.42, 0.0)))
            skin.solid(limb, solids[which], mirror=side < 0)
            limbs.append((limb, at, side))
    skin.solid(rings[-1], solids["tuft"])
    head = root.add(Part("head"))
    skin.solid(head, solids["head"])
    jaw = head.add(Part("jaw", solids["hinge"]))
    skin.solid(jaw, solids["jaw"])
    if aura:
        eye_light(head, aura, EYES[tone])
    threads = whiskers(head, skin)

    hide = Part("skin")
    for k in range(RINGS - 1):
        a, b = rings[k], rings[k + 1]
        for j in range(SIDES):
            m = (j + 1) % SIDES
            u0, u1 = (BELLY * (min(i, SIDES - i) / (SIDES / 2)) for i in (j, j + 1))
            skin.quad(hide, (a, a.ids[j], (u0, a.v)), (b, b.ids[j], (u0, b.v)), (b, b.ids[m], (u1, b.v)),
                      (a, a.ids[m], (u1, a.v)))
        if 0 < k:
            for s in (-1, 1):
                corners = [(a, a.fin[s][0], spot("fin", 0.1, 0.0)), (b, b.fin[s][0], spot("fin", 0.9, 0.0)),
                           (b, b.fin[s][1], spot("fin", 0.5, 1.0))]
                skin.face(hide, *(corners if s < 0 else corners[::-1]))
    for side, joints in threads:
        for a, b in zip(joints, joints[1:]):
            for i, m in ((0, 1), (1, 2), (2, 0), (1, 0), (2, 1), (0, 2))[:3]:
                skin.quad(hide, *((p, p.ids[q], spot("mane", 0.5, 0.75))
                                  for p, q in ((a, i), (b, i), (b, m), (a, m))))
                skin.quad(hide, *((p, p.ids[q], spot("mane", 0.5, 0.75))
                                  for p, q in ((a, m), (b, m), (b, i), (a, i))))
    for k, (a, b) in enumerate(zip(rings, rings[1:]) if aura else ()):
        for i in range(1, 5):
            v = (0.5 * k, 0.5 * k + 0.5)
            quad = [(a, a.aura[0], (0.0, v[0])), (b, b.aura[0], (0.0, v[1])), (b, b.aura[i], (1.0, v[1])),
                    (a, a.aura[i], (1.0, v[0]))]
            hide.face(aura, quad[0], quad[1], quad[2])
            hide.face(aura, quad[0], quad[2], quad[3])
    root.add(hide)
    return root, dict(rings=rings, lengths=lengths, head=head, jaw=jaw, limbs=limbs, threads=threads)


def dragon(tone, solids, flight, first, last):
    """(roots, frames): the model's tree with a row a frame, `first` the scene's frame of row 0."""
    root, parts = body(tone, solids, Skin(tone), Paint("dp_aura", "light"))
    return [root], move(**parts, flight=flight, first=first, last=last)


def move(rings, lengths, head, jaw, limbs, threads, flight, first, last):
    """Give every part its row a frame along the flight."""
    frames = last - first + 1
    beat = np.arange(frames, dtype=float)
    riders = [(head, 0.0)] + list(zip(rings, lengths))
    for p, back in riders:
        places, turns, sizes, near = np.zeros((frames, 3)), np.zeros((frames, 3)), np.ones((frames, 3)), None
        for f in range(frames):
            s = flight.head(first + f) - back
            place, way, up = flight.at(s)
            near = angles_of(turn_from(way, up), near)
            places[f], turns[f], sizes[f] = place, near, flight.size(s)
        p.track = {"pos": places, "ang": turns, "scale": sizes}
    jaw.track = {"ang": np.stack([(20 + 9 * np.sin(beat * 0.21)) * 65536 / 360, beat * 0, beat * 0], axis=1)}
    for limb, at, side in limbs:        # the legs pedal the air a little, not together
        swing = np.sin(beat * 0.16 + at * 0.7 + side * 1.1)
        limb.track = {"ang": np.stack([swing * 11 * 65536 / 360, swing * side * 5 * 65536 / 360, beat * 0], axis=1)}
    for side, joints in threads:
        rows = np.zeros((len(joints), frames, 3))
        for f in range(frames):
            s = flight.head(first + f)
            nose, way, up = flight.at(s)
            turn = turn_from(way, up)
            for k in range(len(joints)):
                # out from beside the nose, round, and back along the head, where they sway
                place, way, up = flight.at(s - max(0.0, k * WHISKER[1] - 13.0))
                across = np.cross(up, way)
                out, over, ahead = WAYS[k] if k < len(WAYS) else (WAYS[-1][0], WAYS[-1][1], 0.0)
                sway = 0.14 * k * math.sin(beat[f] * 0.30 - k * 0.55 + side)
                there = place + way * ahead + across * side * (out + 0.5 * sway) + up * (over + sway)
                rows[k, f] = (there - nose) @ turn
        for k, p in enumerate(joints):
            p.track = {"pos": rows[k]}
    return frames
