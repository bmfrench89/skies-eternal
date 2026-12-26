# The solid parts of the Dragon Pearl's two dragons, modelled in Blender: the head, the jaw, the
# legs, the mane, the tail's tuft.
#   blender -b --python pearl_models.py -- OUT.json
#   python pearl_models.py -- OUT.json          (a Python that has the bpy module does as well)
#
# Each piece is a rough cage that Blender's subdivision rounds. How much open air each corner sees
# is then measured with rays and kept as its shade, so the mouth, the brows and the mane's roots
# are dark without any light. pearl_dragon.py reads the .json and puts the parts on the body.
# Along a part +Z is toward the nose, +Y toward the back (up), +X to the dragon's left.
import json
import math
import sys

import bpy          # noqa: F401  bmesh and mathutils are only there once bpy is
import bmesh
from mathutils import Vector
from mathutils.bvhtree import BVHTree

OUT = sys.argv[sys.argv.index("--") + 1]
RAYS = 48
PLACES = 5          # decimals kept, so that a last bit does not change the file


def unit(v):
    n = math.sqrt(sum(c * c for c in v)) or 1.0
    return tuple(c / n for c in v)


def add(a, b, k=1.0):
    return tuple(p + q * k for p, q in zip(a, b))


def cross(a, b):
    return a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]


def dot(a, b):
    return sum(p * q for p, q in zip(a, b))


class Piece:
    """Corners with a place in the picture (its name, u, v) and the faces between them."""

    def __init__(self, place):
        self.place, self.places, self.uvs, self.faces = place, [], [], []

    def corner(self, p, u, v):
        self.places.append(tuple(map(float, p)))
        self.uvs.append((float(u), float(v)))
        return len(self.places) - 1

    def face(self, *corners):
        self.faces.append(corners)

    def rounded(self, times):
        """The same piece after Blender's subdivision, its faces turned outward."""
        mesh = bpy.data.meshes.new("piece")
        mesh.from_pydata(self.places, [], self.faces)
        layer = mesh.uv_layers.new(name="UVMap")
        for loop in mesh.loops:
            layer.data[loop.index].uv = self.uvs[loop.vertex_index]
        thing = bpy.data.objects.new("piece", mesh)
        bpy.context.scene.collection.objects.link(thing)
        if times:
            m = thing.modifiers.new("round", "SUBSURF")
            m.levels = m.render_levels = times
            m.uv_smooth = "NONE"
        made = thing.evaluated_get(bpy.context.evaluated_depsgraph_get())
        shape = made.to_mesh()
        b = bmesh.new()
        b.from_mesh(shape)
        bmesh.ops.recalc_face_normals(b, faces=b.faces)
        if b.calc_volume(signed=True) < 0:
            bmesh.ops.reverse_faces(b, faces=b.faces)
        bmesh.ops.triangulate(b, faces=b.faces, quad_method="BEAUTY")
        b.verts.index_update()
        b.normal_update()
        uv = b.loops.layers.uv.active
        out = Piece(self.place)
        out.places = [tuple(v.co) for v in b.verts]
        out.normals = [tuple(v.normal) for v in b.verts]
        out.uvs = [(0.0, 0.0)] * len(b.verts)
        for f in b.faces:
            for corner in f.loops:
                out.uvs[corner.vert.index] = tuple(corner[uv].uv)
            out.faces.append(tuple(v.index for v in f.verts))
        b.free()
        made.to_mesh_clear()
        bpy.data.objects.remove(thing)
        bpy.data.meshes.remove(mesh)
        return out


def loft(place, sections, uv_of, ends=(True, True)):
    """Rings of points joined one after another, each end closed with a point."""
    p = Piece(place)
    n = len(sections[0])
    for i, ring in enumerate(sections):
        for k, spot in enumerate(ring):
            p.corner(spot, *uv_of(i / (len(sections) - 1), k, n))
    for i in range(len(sections) - 1):
        for k in range(n):
            a, b = i * n + k, i * n + (k + 1) % n
            p.face(a, b, b + n, a + n)
    for i, wanted in ((0, ends[0]), (len(sections) - 1, ends[1])):
        if wanted:
            p.face(*(i * n + k for k in (range(n) if i else range(n - 1, -1, -1))))
    return p


def curve(points, radii, joints):
    """The points and radii again, `joints` of them, on a smooth curve through the given ones."""
    n, out, thick = len(points), [], []
    for k in range(joints):
        at = k / (joints - 1) * (n - 1)
        i = min(int(at), n - 2)
        t = at - i
        a, b, c, d = (points[min(max(j, 0), n - 1)] for j in (i - 1, i, i + 1, i + 2))
        out.append(tuple(0.5 * (2 * q + (r - p) * t + (2 * p - 5 * q + 4 * r - s) * t * t
                                + (3 * q - p - 3 * r + s) * t ** 3)
                         for p, q, r, s in zip(a, b, c, d)))
        thick.append(radii[i] * (1 - t) + radii[i + 1] * t)
    return out, thick


def rope(place, points, radii, sides, flat=1.0, u=(0.0, 1.0), side=None, joints=0, v=(0.0, 1.0)):
    """A tapering limb through points; `flat` squashes it along its own up."""
    points = [tuple(map(float, q)) for q in points]
    if joints:
        points, radii = curve(points, radii, joints)
    rings = []
    n = len(points)
    for i in range(n):
        way = unit(add(points[min(i + 1, n - 1)], points[max(i - 1, 0)], -1.0))
        across = unit(cross(side or (0.0, 1.0, 0.0), way))
        over = cross(way, across)
        ring = []
        for k in range(sides):
            a = 2 * math.pi * k / sides
            ring.append(add(add(points[i], across, radii[i] * math.cos(a)), over, radii[i] * flat * math.sin(a)))
        rings.append(ring)
    return loft(place, rings, lambda t, k, m: (u[0] + (u[1] - u[0]) * t, v[0] + (v[1] - v[0]) * abs(1 - 2 * k / m)))


def ball(place, centre, radius, look, sides=8, rows=5):
    """A ball with its picture laid flat on the side that looks the way."""
    look, p = unit(look), Piece(place)
    across = unit(cross((0.0, 1.0, 0.0), look))
    over = cross(look, across)
    first = p.corner(add(centre, look, radius), 0.5, 0.5)
    rings = []
    for i in range(1, rows):
        a = math.pi * i / rows
        rings.append([p.corner(add(add(add(centre, look, radius * math.cos(a)), across,
                                       radius * math.sin(a) * math.cos(b)),
                                   over, radius * math.sin(a) * math.sin(b)), 0.5 + 0.5 * math.sin(a) * math.cos(b),
                               0.5 - 0.5 * math.sin(a) * math.sin(b))
                      for k in range(sides) for b in (2 * math.pi * k / sides,)])
    last = p.corner(add(centre, look, -radius), 0.5, 0.5)
    for k in range(sides):
        m = (k + 1) % sides
        p.face(first, rings[0][k], rings[0][m])
        p.face(last, rings[-1][m], rings[-1][k])
        for a, b in zip(rings, rings[1:]):
            p.face(a[k], b[k], b[m], a[m])
    return p


def lock(place, root, way, face, length, width, curl, thick=0.24, steps=3):
    """A lock of the mane: a leaf with a ridge on its face, that sweeps the way and curls."""
    way, p = unit(way), Piece(place)
    face = unit(add(face, way, -dot(face, way)))
    side = cross(way, face)
    rings = []
    for i in range(steps):
        t = i / steps
        mid = add(add(root, way, length * t), face, curl * length * t * t)
        w = width * 0.5 * (0.55 + 1.5 * t * (1 - t)) * (1 - t * 0.35)
        h = thick * width * (1 - 0.7 * t)
        rings.append([p.corner(add(mid, side, w), 0.0, t), p.corner(add(mid, face, h), 0.5, t),
                      p.corner(add(mid, side, -w), 1.0, t)])
    tip = p.corner(add(add(root, way, length), face, curl * length), 0.5, 1.0)
    for a, b in zip(rings, rings[1:]):
        for k in range(3):
            p.face(a[k], a[(k + 1) % 3], b[(k + 1) % 3], b[k])
    for k in range(3):
        p.face(rings[-1][k], rings[-1][(k + 1) % 3], tip)
    p.face(*reversed(rings[0]))
    return p


def mirrored(pieces):
    """The pieces and their images on the other side."""
    out = []
    for piece, times in pieces:
        out.append((piece, times))
        twin = Piece(piece.place)
        twin.places = [(-x, y, z) for x, y, z in piece.places]
        twin.uvs = list(piece.uvs)
        twin.faces = [tuple(reversed(f)) for f in piece.faces]
        out.append((twin, times))
    return out


# --- the head -------------------------------------------------------------------------------------

UPPER = (       # z, then half a section from the crown round to the palate: (x, y) six times
    (-1.2, ((0, 2.35), (1.35, 1.95), (2.25, 0.75), (2.25, -0.6), (1.4, -1.9), (0, -2.35))),
    (0.5, ((0, 3.0), (1.75, 2.7), (3.05, 1.25), (3.3, -0.4), (2.1, -1.85), (0, -2.0))),
    (2.2, ((0, 3.35), (1.9, 3.45), (2.85, 1.7), (3.2, 0.0), (2.4, -1.2), (0, -1.15))),
    (3.5, ((0, 2.85), (1.9, 3.35), (2.1, 1.75), (2.45, 0.3), (2.1, -0.75), (0, -0.7))),
    (4.7, ((0, 2.0), (1.0, 2.0), (1.65, 1.2), (1.95, 0.25), (1.8, -0.5), (0, -0.45))),
    (6.6, ((0, 1.75), (0.85, 1.7), (1.45, 1.05), (1.75, 0.25), (1.75, -0.4), (0, -0.3))),
    (8.6, ((0, 1.9), (1.0, 2.0), (1.75, 1.3), (1.9, 0.35), (1.85, -0.45), (0, -0.25))),
    (10.2, ((0, 2.35), (1.15, 2.45), (1.75, 1.6), (1.7, 0.45), (1.55, -0.5), (0, -0.3))),
    (11.3, ((0, 1.7), (0.8, 1.7), (1.15, 1.1), (1.1, 0.35), (0.9, -0.3), (0, -0.2))),
)
HINGE = (0.0, -1.2, 1.4)
ROUND = 1.045       # the subdivision draws a cage in; this much larger, it ends where it was drawn
LOWER = (       # z, half width, top, bottom, about the hinge
    (-1.4, 1.7, 0.2, -1.1), (0.6, 2.2, 0.2, -1.35), (2.6, 1.85, 0.2, -1.0),
    (5.0, 1.5, 0.3, -0.75), (7.2, 1.35, 0.55, -0.55), (8.3, 0.75, 0.6, -0.1),
)


def whole(z, half):
    middle = (half[0][1] + half[-1][1]) / 2
    half = [(x * ROUND, middle + (y - middle) * ROUND) for x, y in half]
    return [(x, y, z) for x, y in half] + [(-x, y, z) for x, y in half[-2:0:-1]]


def head():
    pieces = [(loft("skin", [whole(z, half) for z, half in UPPER], lambda t, k, n: (t, min(k, n - k) / (n / 2))), 1)]
    # the palate, a red floor under the skull
    p = Piece("mouth")
    for z, x, y in ((2.6, 1.9, -1.0), (6.6, 1.35, -0.46), (10.6, 1.0, -0.5)):
        for s in (-1, 1):
            p.corner((x * s, y, z), 0.1 + z / 16, 0.5 + 0.4 * s)
            p.corner((x * s * 0.9, y - 0.12, z), 0.1 + z / 16, 0.5 + 0.35 * s)
    for i in (0, 4):
        p.face(i, i + 2, i + 6, i + 4)
        p.face(i + 1, i + 5, i + 7, i + 3)
        p.face(i, i + 4, i + 5, i + 1)
        p.face(i + 2, i + 3, i + 7, i + 6)
    p.face(0, 1, 3, 2)
    p.face(8, 10, 11, 9)
    pieces.append((p, 0))
    half = [
        # an antler with two branches
        (rope("horn", [(1.2, 2.5, 1.4), (1.8, 4.4, -0.6), (2.5, 5.9, -3.0), (2.9, 7.6, -5.3), (2.4, 9.8, -6.9)],
              [0.70, 0.60, 0.48, 0.34, 0.03], 6, joints=8), 0),
        (rope("horn", [(2.1, 5.0, -1.5), (3.5, 6.6, -1.5), (4.1, 8.4, -2.4)], [0.40, 0.30, 0.03], 5, u=(0.35, 1.0),
              joints=5), 0),
        (rope("horn", [(2.75, 6.9, -4.3), (4.1, 7.7, -5.6), (4.6, 8.7, -7.2)], [0.32, 0.24, 0.03], 5, u=(0.45, 1.0),
              joints=5), 0),
        # a nostril's flare
        (rope("skin", [(0.9, 1.5, 9.9), (1.3, 2.45, 10.1), (1.3, 2.75, 9.2)], [0.70, 0.62, 0.10], 6, u=(0.8, 0.9),
              joints=5), 0),
        # the lip that curls up beside the great fang
        (rope("skin", [(1.45, 0.0, 7.2), (1.75, 0.2, 9.0), (1.6, 0.8, 10.4), (1.2, 1.5, 10.9)],
              [0.2, 0.48, 0.40, 0.05], 5,
              u=(0.7, 0.95), joints=6), 0),
        # the eye in its lids
        (ball("eye", (1.95, 1.95, 3.35), 0.95, (1.0, 0.18, 0.45)), 0),
        (rope("fin", [(1.7, 2.45, 4.6), (2.5, 2.95, 3.7), (2.75, 2.65, 2.4), (2.5, 1.9, 1.5)],
              [0.12, 0.42, 0.40, 0.08], 5,
              u=(0.4, 0.4), joints=6), 0),
        (rope("skin", [(1.6, 1.2, 4.7), (2.45, 0.95, 3.6), (2.75, 1.2, 2.3)], [0.10, 0.36, 0.10], 5, u=(0.3, 0.4),
              joints=5), 0),
        # an ear
        (lock("mane", (2.2, 1.3, 0.8), (0.85, 0.42, -0.75), (0.3, 1.0, 0.1), 5.2, 2.6, 0.12), 0),
    ]
    # the brow's flames, and a beard of them along the cheek
    for k in range(3):
        half.append((lock("mane", (1.75 + 0.35 * k, 2.75 - 0.25 * k, 3.5 - 1.0 * k),
                          (0.5 + 0.2 * k, 0.85 - 0.12 * k, -0.95),
                          (0.7, 0.6, 0.3), 4.2 + 0.3 * k, 1.45, 0.22), 0))
        half.append((lock("mane", (2.3 - 0.1 * k, -0.2 - 0.6 * k, 1.5 - 0.5 * k),
                          (0.62 - 0.08 * k, -0.30 - 0.12 * k, -0.9),
                          (1.0, 0.2, 0.2), 5.2, 1.7, 0.10), 0))
    for z, long in ((9.5, 2.3), (4.4, 0.9), (5.5, 0.95), (6.6, 0.95), (7.7, 1.0)):
        half.append((rope("claw", [(1.35, -0.1, z), (1.42, -0.4 - long * 0.55, z + 0.12),
                                   (1.36, -0.4 - long, z - 0.05)],
                          [0.36 if long > 2 else 0.27, 0.24 if long > 2 else 0.17, 0.02], 4), 0))
    pieces += mirrored(half)
    # the mane: three crowns of locks behind the cheeks, each lower crown longer
    for row, (z, reach, count, length, spread) in enumerate(((0.6, 2.9, 12, 7.4, 0.92), (-1.0, 2.5, 11, 9.8, 0.60),
                                                            (-2.8, 2.2, 10, 11.6, 0.36))):
        for k in range(count):
            a = math.radians(-156 + 312 * k / (count - 1))
            out = (math.sin(a), math.cos(a), 0.0)
            wave = 0.84 + 0.18 * math.cos(a * 5 + 1.7 * row) + 0.12 * math.cos(a)
            root = (out[0] * reach * 0.85, out[1] * reach * 0.9 + 0.1, z + 0.6)
            # they bow out and sweep back in, one a little up and the next a little down
            pieces.append((lock("mane", root, (out[0] * spread, out[1] * spread + 0.10, -1.0),
                                add(out, (0.0, 1.0, 0.0), 0.35 if k % 2 else -0.2), length * wave, 1.75,
                                -0.16 + 0.10 * math.sin(3 * a + row), thick=0.30), 0))
    return pieces


def jaw():
    sections = []
    for z, w, top, bottom in LOWER:
        half = [(0, top), (w * 0.82, top), (w, (top + bottom) / 2), (w * 0.62, bottom), (0, bottom)]
        sections.append(whole(z, half))
    pieces = [(loft("skin", sections, lambda t, k, n: (0.4 + 0.55 * t, 0.55 + 0.4 * min(k, n - k) / (n / 2))), 1)]
    # the tongue, with a curl at its end
    pieces.append((rope("mouth", [(0, 0.35, -0.4), (0, 0.75, 2.4), (0, 0.85, 5.0), (0, 1.35, 7.0), (0, 2.2, 7.9)],
                        [1.1, 1.15, 0.95, 0.65, 0.1], 6, flat=0.35, joints=6), 0))
    half = []
    for z, long in ((7.1, 1.9), (2.4, 0.8), (3.6, 0.85), (4.8, 0.85), (5.9, 0.9)):
        half.append((rope("claw", [(1.2, 0.2, z), (1.27, 0.35 + long * 0.55, z + 0.12), (1.2, 0.35 + long, z - 0.02)],
                          [0.30 if long > 1.5 else 0.22, 0.20 if long > 1.5 else 0.14, 0.02], 4), 0))
    for k in range(3):
        half.append((lock("mane", (1.2 - 0.25 * k, -0.55 - 0.05 * k, 0.8 + 2.0 * k), (0.45 - 0.1 * k, -0.75, -0.85),
                          (0.6, -0.6, 0.6),
                          4.6 - 0.3 * k, 1.5, 0.12), 0))
    pieces += mirrored(half)
    pieces.append((lock("mane", (0, 0.0, 7.3), (0, -0.95, -0.55), (0, -0.4, 1.0), 4.8, 1.6, -0.12), 0))
    return pieces


def leg(reach):
    """The left leg from its hip: reaching forward (1) or trailing (-1), four claws spread."""
    if reach > 0:
        joints = [(-0.9, 0.6, 0.9), (1.0, 0.1, -0.7), (2.7, -0.9, -2.0), (3.2, -2.6, 0.2), (3.35, -3.5, 2.2)]
    else:
        joints = [(-0.9, 0.6, -0.9), (1.0, 0.1, 0.7), (2.6, -0.9, 1.7), (3.1, -2.6, -1.4), (3.3, -3.5, -3.6)]
    pieces = [(rope("skin", joints, [0.8, 1.5, 1.0, 0.72, 0.80], 7, u=(0.05, 0.62), joints=9, v=(0.25, 0.65)), 0)]
    foot = joints[-1]
    ahead = (0.0, -0.40, 1.0) if reach > 0 else (0.0, -0.85, -0.70)
    for spread in (-1.0, -0.34, 0.34, 1.0):
        way = unit(add(ahead, (1.0, 0.0, 0.0), spread))
        pieces.append((rope("skin", [add(foot, way, -0.2), add(add(foot, way, 1.3), (0.0, 0.42, 0.0)),
                                     add(add(foot, way, 2.5), (0.0, 0.05, 0.0))],
                            [0.60, 0.48, 0.38], 5, u=(0.5, 0.75)), 0))
        pieces.append((rope("claw", [add(foot, way, 2.1), add(add(foot, way, 3.2), (0, 0.05, 0)),
                                     add(add(foot, way, 4.0), (0, -0.75, 0))],
                            [0.42, 0.30, 0.02], 4), 0))
    for k in range(3):          # flames at the elbow
        pieces.append((lock("mane", add(joints[2], (-0.3, 0.3 - 0.35 * k, 0.5)), (0.45, 0.75 - 0.45 * k, -1.0),
                            (1.0, 0.3, 0.0),
                            4.8 - 0.5 * k, 1.6, 0.12), 0))
    return pieces


def tuft():
    """The tail's end: a flame of locks."""
    pieces = []
    for a, length in ((-70, 6.0), (-38, 8.0), (-12, 10.0), (12, 10.5), (38, 8.6), (70, 6.4)):
        w = math.radians(a)
        pieces.append((lock("mane", (0.0, 0.25 * math.sin(w), 0.8),
                            (0.10 * math.sin(3 * w), math.sin(w) * 0.85, -math.cos(w)),
                            (1.0, 0.1, 0.0), length, 1.9, 0.08 * math.cos(2.7 * w)), 0))
    return pieces


# --- shade, and out -------------------------------------------------------------------------------


def directions(count):
    """Ways spread evenly over a ball."""
    golden = math.pi * (3 - math.sqrt(5))
    out = []
    for k in range(count):
        y = 1 - 2 * (k + 0.5) / count
        r = math.sqrt(1 - y * y)
        out.append(Vector((math.cos(golden * k) * r, y, math.sin(golden * k) * r)))
    return out


def finish(pieces, around=(), reach=7.0):
    """Round the pieces, and shade each corner by the open air it sees past them all."""
    made = [p.rounded(times) for p, times in pieces]
    walls = made + [p.rounded(times) for p, times in around]
    spots, faces = [], []
    for p in walls:
        first = len(spots)
        spots += [Vector(q) for q in p.places]
        faces += [tuple(first + i for i in f) for f in p.faces]
    tree = BVHTree.FromPolygons(spots, faces)
    rays = directions(RAYS * 2)
    out = []
    for p in made:
        shade = []
        for place, normal in zip(p.places, p.normals):
            n, seen, total = Vector(normal), 0.0, 0.0
            start = Vector(place) + n * 0.06
            for d in rays:
                weight = d.dot(n)
                if weight <= 0.05:
                    continue
                total += weight
                hit = tree.ray_cast(start, d, reach)
                seen += weight * (1.0 if hit[0] is None else 0.55 * hit[3] / reach)
            shade.append(round(seen / total if total else 1.0, 3))
        out.append({"place": p.place, "corners": [[round(c, PLACES) for c in q] for q in p.places],
                    "normals": [[round(c, PLACES) for c in q] for q in p.normals],
                    "uvs": [[round(c, PLACES) for c in q] for q in p.uvs], "shade": shade,
                    "faces": [list(f) for f in p.faces]})
    return out


def moved(pieces, by):
    out = []
    for p, times in pieces:
        q = Piece(p.place)
        q.places, q.uvs, q.faces = [add(c, by) for c in p.places], p.uvs, p.faces
        out.append((q, times))
    return out


def main():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    neck = [(rope("skin", [(0, 0, -9.0), (0, 0, 0.0)], [2.6, 2.3], 10), 0)]
    skull, chin = head(), jaw()
    parts = {
        "head": finish(skull, around=moved(chin, HINGE) + neck),
        "jaw": finish(chin, around=moved(skull, tuple(-c for c in HINGE))),
        "foreleg": finish(leg(1)),
        "hindleg": finish(leg(-1)),
        "tuft": finish(tuft()),
    }
    parts["hinge"] = list(HINGE)
    with open(OUT, "w", encoding="utf-8", newline="\n") as f:
        json.dump(parts, f, separators=(",", ":"))
    for name, pieces in parts.items():
        if name != "hinge":
            print(f"pearl_models: {name}: {sum(len(p['corners']) for p in pieces)} corners, "
                  f"{sum(len(p['faces']) for p in pieces)} triangles")


main()
