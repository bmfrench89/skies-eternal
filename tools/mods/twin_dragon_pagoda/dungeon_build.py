# The Twin Dragon Pagoda's dungeon: walls, floors, ceiling and fittings for one of the disc
# rooms the pagoda's rooms are copies of (shells.py), built on that room's walkable floor.
#   blender -b --python dungeon_build.py -- SHELL TEXDIR OUT.glb [PREVIEW.png]
# Coordinates are the game's (x east, y up, z south) throughout; build_object turns them into
# Blender's (x, -z, y), which the glTF exporter turns back. The ground collision stays the
# disc room's, so everything keeps to its plan: the sunken middle (y -1, apothem 31.6), the
# walkway (y 0) to the walls (apothem 41.8, 47.7 high), the door's landing (y 1) in the
# south-west, the dais (y 7) in the east, the posts before it and the closed north-west corner.
# Every surface is lit in its vertex colours (the game draws the room unlit: texture times
# vertex colour): a dim dungeon, warm round its lanterns and braziers, a little moonlight
# from above. The mesh helpers follow tools/mods/six_moon_ring/hall_build.py.
import bpy, bmesh, math, sys, os, random
from math import cos, sin, pi, radians, sqrt, tan
from mathutils import Vector

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
from shells import ROLES, POSTS, DAIS, FITTINGS, CORNER  # noqa: E402

argv = sys.argv[sys.argv.index("--") + 1:]
SHELL, TEX, OUT = argv[0], argv[1], argv[2]
PREVIEW = argv[3] if len(argv) > 3 else None
T = ROLES[SHELL]

bpy.ops.wm.read_factory_settings(use_empty=True)
sc = bpy.context.scene
COLL = sc.collection

Y_IN, Y_OUT, Y_LANDING, Y_DAIS = -1.0, 0.0, 1.0, 7.0
A_IN, A_CURB, A_WALL, H_WALL = 31.6, 33.0, 41.8, 47.7
R_CORNER = A_WALL / cos(pi / 8)
SIDE = 2 * A_WALL * tan(pi / 8)

WARM = (1.0, 0.64, 0.34)
LIGHTS = []  # (game xyz, colour, reach, strength)


def light(p, reach, strength=0.8, col=WARM):
    LIGHTS.append((tuple(p), col, reach, strength))


# ---------------------------------------------------------------- materials
MATS = {}


def material(tex):
    """One material per texture: unlit, the image times the vertex colour."""
    if tex in MATS:
        return MATS[tex]
    m = bpy.data.materials.new(tex)
    m.use_nodes = True
    nt = m.node_tree
    for nd in list(nt.nodes):
        nt.nodes.remove(nd)
    out = nt.nodes.new("ShaderNodeOutputMaterial")
    emit = nt.nodes.new("ShaderNodeEmission")
    img = nt.nodes.new("ShaderNodeTexImage")
    im = bpy.data.images.get(tex) or bpy.data.images.load(os.path.join(TEX, tex + ".png"))
    im.name = tex
    img.image = im
    vc = nt.nodes.new("ShaderNodeVertexColor"); vc.layer_name = "Col"
    mul = nt.nodes.new("ShaderNodeMix"); mul.data_type = "RGBA"; mul.blend_type = "MULTIPLY"
    mul.inputs["Factor"].default_value = 1.0
    nt.links.new(img.outputs["Color"], mul.inputs["A"]); nt.links.new(vc.outputs["Color"], mul.inputs["B"])
    nt.links.new(mul.outputs["Result"], emit.inputs["Color"])
    nt.links.new(emit.outputs["Emission"], out.inputs["Surface"])
    MATS[tex] = m
    return m


# ---------------------------------------------------------------- mesh building
# The atlas's quarters (dungeon_textures.atlas), each used whole: a face on one gets its uvs
# (0..1 across the quarter) squeezed into it, a little in from the edges.
ATLAS = {"paper": (0.0, 0.0), "iron": (0.5, 0.0), "flame": (0.0, 0.5), "medal": (0.5, 0.5)}


def resolve(tex, uvs):
    if tex.startswith("atlas:"):
        u0, v0 = ATLAS[tex[6:]]
        m = 0.012
        uvs = [(u0 + m + min(1, max(0, u)) * (0.5 - 2 * m), v0 + m + min(1, max(0, v)) * (0.5 - 2 * m)) for u, v in uvs]
        return T["atlas"], uvs
    return T.get(tex, tex), uvs


class Part:
    """Geometry gathered for one node: faces in game coordinates, each with its texture (a
    role, or atlas:<quarter>), uvs and a tint, lit later per vertex."""

    def __init__(self, name):
        self.name = name
        self.faces = []  # (points [game xyz], uvs, tex, tint, glow)

    def face(self, pts, uvs, tex, tint=(1, 1, 1), glow=0.0):
        tex, uvs = resolve(tex, uvs)
        self.faces.append(([tuple(p) for p in pts], [tuple(u) for u in uvs], tex, tint, glow))

    def quad_grid(self, p0, du, dv, nu, nv, tex, uv0, uv_du, uv_dv, tint=(1, 1, 1), glow=0.0):
        """A quad from p0 along du and dv, cut nu x nv (so the vertex light has points to vary
        on); uvs from uv0 by uv_du and uv_dv for the whole quad."""
        P = lambda a, b: tuple(p0[k] + du[k] * a + dv[k] * b for k in range(3))
        U = lambda a, b: (uv0[0] + uv_du[0] * a + uv_dv[0] * b, uv0[1] + uv_du[1] * a + uv_dv[1] * b)
        for i in range(nu):
            for j in range(nv):
                a0, a1, b0, b1 = i / nu, (i + 1) / nu, j / nv, (j + 1) / nv
                self.face([P(a0, b0), P(a1, b0), P(a1, b1), P(a0, b1)], [U(a0, b0), U(a1, b0), U(a1, b1), U(a0, b1)], tex, tint, glow)


PARTS = {}


def part(name):
    if name not in PARTS:
        PARTS[name] = Part(name)
    return PARTS[name]


def sub(a, b): return tuple(a[k] - b[k] for k in range(3))
def add(a, b): return tuple(a[k] + b[k] for k in range(3))
def mul(a, s): return tuple(a[k] * s for k in range(3))
def length(a): return sqrt(sum(x * x for x in a))
def norm(a):
    L = length(a) or 1.0
    return mul(a, 1 / L)
def cross(a, b): return (a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0])
def dot(a, b): return sum(a[k] * b[k] for k in range(3))


def wall_quad(P, a, b, y0, y1, tex, tile=16.0, u0=0.0, tint=(1, 1, 1), glow=0.0, cell=4.0):
    """A vertical quad from (a.x, a.z) to (b.x, b.z), y0 to y1, world-tiled uvs."""
    w = length((b[0] - a[0], 0, b[1] - a[1])); h = y1 - y0
    if w < 1e-4 or h < 1e-4:
        return
    nu = max(1, int(math.ceil(w / cell))); nv = max(1, int(math.ceil(h / cell)))
    P.quad_grid((a[0], y0, a[1]), (b[0] - a[0], 0, b[1] - a[1]), (0, h, 0), nu, nv, tex,
                (u0 / tile, -y0 / tile), (w / tile, 0), (0, -h / tile), tint, glow)


def floor_poly(P, pts, y, tex, tile=16.0, tint=(1, 1, 1), glow=0.0, cell=5.0, rot=0.0):
    """A flat convex polygon at height y (points (x, z)), cut into a fan of strips so the
    vertex light varies; world-tiled uvs."""
    cx = sum(p[0] for p in pts) / len(pts); cz = sum(p[1] for p in pts) / len(pts)
    cr, sr = cos(rot), sin(rot)
    uv = lambda x, z: ((x * cr - z * sr) / tile, (x * sr + z * cr) / tile)
    n = len(pts)
    for i in range(n):
        a, b = pts[i], pts[(i + 1) % n]
        rings = max(1, int(math.ceil(max(length((a[0] - cx, 0, a[1] - cz)), length((b[0] - cx, 0, b[1] - cz))) / cell)))
        for r in range(rings):
            t0, t1 = r / rings, (r + 1) / rings
            q = [(cx + (a[0] - cx) * t0, cz + (a[1] - cz) * t0), (cx + (a[0] - cx) * t1, cz + (a[1] - cz) * t1),
                 (cx + (b[0] - cx) * t1, cz + (b[1] - cz) * t1), (cx + (b[0] - cx) * t0, cz + (b[1] - cz) * t0)]
            if r == 0:
                q = [q[0], q[1], q[2]]
            P.face([(x, y, z) for x, z in q], [uv(x, z) for x, z in q], tex, tint, glow)


def ring_band(P, r_in, r_out, y, tex, tile=16.0, tint=(1, 1, 1), cell=4.0, uv_mode="world"):
    """A flat octagonal ring (apothems) at height y."""
    def pt(r, k):
        R = r / cos(pi / 8)
        t = pi / 8 + 2 * pi * k / 8
        return (R * cos(t), R * sin(t))
    steps = max(1, int(math.ceil((r_out - r_in) / cell)))
    for k in range(8):
        for s in range(steps):
            ra = r_in + (r_out - r_in) * s / steps; rb = r_in + (r_out - r_in) * (s + 1) / steps
            # cut each side along its length too, so the light varies along it
            m = max(1, int(math.ceil(2 * rb * tan(pi / 8) / cell)))
            for j in range(m):
                f0, f1 = j / m, (j + 1) / m
                lerp = lambda p, q, f: (p[0] + (q[0] - p[0]) * f, p[1] + (q[1] - p[1]) * f)
                q = [lerp(pt(ra, k), pt(ra, k + 1), f0), lerp(pt(rb, k), pt(rb, k + 1), f0),
                     lerp(pt(rb, k), pt(rb, k + 1), f1), lerp(pt(ra, k), pt(ra, k + 1), f1)]
                if uv_mode == "world":
                    uvs = [(x / tile, z / tile) for x, z in q]
                else:  # along the ring: u along the side, v across the band once
                    L = 2 * ra * tan(pi / 8)
                    uvs = [((k + f0) * L / tile, 0), ((k + f0) * L / tile, 1), ((k + f1) * L / tile, 1), ((k + f1) * L / tile, 0)]
                P.face([(x, y, z) for x, z in q], uvs, tex, tint)


def prism(P, pts, y0, y1, tex_side, tex_top=None, tile=8.0, tint=(1, 1, 1), glow=0.0, top=True, cell=4.0, skip=()):
    """A vertical prism on the convex polygon pts ((x, z)); sides listed in skip are left out
    (those against a wall)."""
    n = len(pts); u = 0.0
    for i in range(n):
        a, b = pts[i], pts[(i + 1) % n]
        w = length((b[0] - a[0], 0, b[1] - a[1]))
        if i not in skip:
            wall_quad(P, a, b, y0, y1, tex_side, tile, u, tint, glow, cell)
        u += w
    if top:
        floor_poly(P, pts, y1, tex_top or tex_side, tile, tint, glow, cell)


def circle(cx, cz, r, n, rot=0.0):
    return [(cx + r * cos(rot + 2 * pi * k / n), cz + r * sin(rot + 2 * pi * k / n)) for k in range(n)]


def octagon(a):
    R = a / cos(pi / 8)
    return [(R * cos(pi / 8 + 2 * pi * k / 8), R * sin(pi / 8 + 2 * pi * k / 8)) for k in range(8)]


def cylinder(P, cx, cz, r0, r1, y0, y1, n, tex, tint=(1, 1, 1), glow=0.0, cap=True, tex_cap=None, rot=0.0):
    """A frustum standing at (cx, cz), uv u round it once, v up (within 0..1)."""
    h = y1 - y0
    for k in range(n):
        t0, t1 = rot + 2 * pi * k / n, rot + 2 * pi * (k + 1) / n
        a0 = (cx + r0 * cos(t0), y0, cz + r0 * sin(t0)); a1 = (cx + r0 * cos(t1), y0, cz + r0 * sin(t1))
        b0 = (cx + r1 * cos(t0), y1, cz + r1 * sin(t0)); b1 = (cx + r1 * cos(t1), y1, cz + r1 * sin(t1))
        u0, u1 = k / n, (k + 1) / n
        vt = max(0.0, 1 - h / max(0.5, 2 * pi * max(r0, r1)))
        P.face([a0, a1, b1, b0], [(u0, 1), (u1, 1), (u1, vt), (u0, vt)], tex, tint, glow)
    if cap and r1 > 0.01:
        floor_poly(P, circle(cx, cz, r1, n, rot), y1, tex_cap or tex, max(2 * r1, 1.0), tint, glow, cell=r1 + 1)


def obox(P, c, ax, ay, az, h, tex, tile=8.0, tint=(1, 1, 1), glow=0.0, faces="xXyYzZ", grain=True):
    """A box centred at c with unit axes ax, ay, az and half sizes h; on each face the uvs run
    world-tiled with v along the face's longer side when grain (wood) is set."""
    axes = (ax, ay, az)
    for k, (lo, hi) in enumerate((("x", "X"), ("y", "Y"), ("z", "Z"))):
        for sign, key in ((-1, lo), (1, hi)):
            if key not in faces:
                continue
            n = mul(axes[k], sign * h[k])
            i, j = [m for m in range(3) if m != k]
            if sign < 0:
                i, j = j, i
            a, b = mul(axes[i], h[i]), mul(axes[j], h[j])
            o = add(c, n)
            pts = [sub(sub(o, a), b), add(sub(o, b), a), add(add(o, a), b), add(sub(o, a), b)]
            wa, wb = 2 * h[i], 2 * h[j]
            if grain and wa > wb:  # v along a
                uvs = [(0, 0), (0, wa / tile), (wb / tile, wa / tile), (wb / tile, 0)]
            else:
                uvs = [(0, 0), (wa / tile, 0), (wa / tile, wb / tile), (0, wb / tile)]
            P.face(pts, uvs, tex, tint, glow)


def ybox(P, cx, y0, cz, sx, sy, sz, tex, rot=0.0, **kw):
    """An upright box from y0 to y0 + sy, sx by sz, turned rot about y."""
    ax = (cos(rot), 0, sin(rot)); az = (-sin(rot), 0, cos(rot))
    obox(P, (cx, y0 + sy / 2, cz), ax, (0, 1, 0), az, (sx / 2, sy / 2, sz / 2), tex, **kw)


def beam(P, p, q, y, w, h, tex="wood", tint=(1, 1, 1), faces="xXyYzZ"):
    """A beam along the floor plan from p to q ((x, z)), its centre line at height y."""
    d = (q[0] - p[0], 0, q[1] - p[1]); L = length(d); ax = norm(d)
    az = (-ax[2], 0, ax[0])
    c = ((p[0] + q[0]) / 2, y, (p[1] + q[1]) / 2)
    obox(P, c, ax, (0, 1, 0), az, (L / 2, h / 2, w / 2), tex, tint=tint, faces=faces)


def vdisc(P, c, right, up, r, n, tex, tint=(1, 1, 1), glow=0.0):
    """A disc standing in the plane of right and up about c, the whole picture on it."""
    ring = [add(c, add(mul(right, r * cos(2 * pi * k / n)), mul(up, r * sin(2 * pi * k / n)))) for k in range(n)]
    for k in range(n):
        pts = [c, ring[k], ring[(k + 1) % n]]
        uvs = [(0.5 + dot(sub(p, c), right) / (2 * r), 0.5 - dot(sub(p, c), up) / (2 * r)) for p in pts]
        P.face(pts, uvs, tex, tint, glow)


def disc(P, cx, y, cz, r, n, tex, tint=(1, 1, 1), glow=0.0):
    """A flat disc with the whole picture on it (an atlas quarter)."""
    ring = circle(cx, cz, r, n)
    for k in range(n):
        a, b = ring[k], ring[(k + 1) % n]
        pts = [(cx, y, cz), (a[0], y, a[1]), (b[0], y, b[1])]
        uvs = [(0.5 + (p[0] - cx) / (2 * r), 0.5 + (p[2] - cz) / (2 * r)) for p in pts]
        P.face(pts, uvs, tex, tint, glow)


# ---------------------------------------------------------------- the walls' frames
def frame(phi):
    """A wall's outward normal and its direction across (x, z), from its angle in degrees."""
    f = radians(phi)
    return (cos(f), sin(f)), (-sin(f), cos(f))


def at(phi, ap, u):
    n, t = frame(phi)
    return (n[0] * ap + t[0] * u, n[1] * ap + t[1] * u)


def at3(phi, ap, u, y):
    x, z = at(phi, ap, u)
    return (x, y, z)


# ---------------------------------------------------------------- the floors
floor = part("floor")
floor_poly(floor, octagon(A_IN), Y_IN, "floor", tile=16.0, cell=4.0)
# the twin dragons' medallion in the middle, ringed in dark stone
cylinder(floor, 0, 0, 9.4, 9.4, Y_IN, Y_IN + 0.12, 32, "walk", tint=(0.55, 0.52, 0.5), tex_cap="walk")
disc(floor, 0, Y_IN + 0.14, 0, 8.6, 32, "atlas:medal")
# the step up to the walkway: a stone riser and a curb of long stones
for k in range(8):
    o = octagon(A_IN)
    wall_quad(floor, o[k], o[(k + 1) % 8], Y_IN, Y_OUT, "wall", tile=8.0, tint=(0.8, 0.78, 0.75), cell=3.0)
ring_band(floor, A_IN, A_CURB, Y_OUT, "floor", tile=8.0, tint=(0.92, 0.9, 0.86), cell=2.0, uv_mode="along")
ring_band(floor, A_CURB, A_WALL, Y_OUT, "walk", tile=16.0, cell=3.0)

# ---------------------------------------------------------------- the walls
# Openings each wall keeps for the fittings: (u0, u1, y0, y1, depth), u across the wall.
OPENINGS = {135: [(-10.2, 10.2, 0.0, 21.0, 2.6)]}  # the door's recess, south-west
OPENING_OF = {  # a fitting's recess: half its width, its sill and head, its depth
    "gate": (6.5, 0.0, 20.0, 5.0), "storehouse": (5.0, 0.0, 12.0, 1.0), "stairdoor": (5.0, Y_DAIS, 20.0, 2.5),
    "seal": (7.0, 0.0, 22.0, 2.0), "niche": (5.0, 0.0, 15.0, 3.0), "altar": (6.0, 0.0, 18.0, 5.0)}
STAIRS = []  # where a stair comes down off the dais (x, z)
for kind, phi, u, *extra in FITTINGS[SHELL]:
    if kind in OPENING_OF:
        hw, y0, y1, depth = OPENING_OF[kind]
        OPENINGS.setdefault(phi, []).append((u - hw, u + hw, y0, y1, depth))
    if kind == "stairdoor":
        STAIRS.append(extra[0])

walls = part("walls")
trim = part("trim")
BANDS = [(22.0, 24.0), (32.0, 33.6)]
for side in range(8):
    phi = side * 45
    ops = sorted(OPENINGS.get(phi, []))
    cuts = sorted({-SIDE / 2, SIDE / 2, *[o[0] for o in ops], *[o[1] for o in ops]})
    for ua, ub in zip(cuts, cuts[1:]):
        op = next((o for o in ops if o[0] <= ua + 1e-6 and ub <= o[1] + 1e-6), None)
        a, b = at(phi, A_WALL, ua), at(phi, A_WALL, ub)
        if op is None:
            wall_quad(walls, a, b, Y_OUT, H_WALL, "wall", tile=16.0, u0=ua + SIDE / 2)
            # a stone plinth along the foot
            wall_quad(trim, at(phi, A_WALL - 1.0, ua), at(phi, A_WALL - 1.0, ub), Y_OUT, 1.4, "wall", tile=8.0, u0=ua, tint=(0.8, 0.78, 0.74))
            P0, P1 = at(phi, A_WALL - 1.0, ua), at(phi, A_WALL - 1.0, ub)
            floor_poly(trim, [P0, P1, b, a], 1.4, "floor", tile=8.0, tint=(0.85, 0.82, 0.78))
        else:
            if op[2] > Y_OUT:
                wall_quad(walls, a, b, Y_OUT, op[2], "wall", tile=16.0, u0=ua + SIDE / 2)
            wall_quad(walls, a, b, op[3], H_WALL, "wall", tile=16.0, u0=ua + SIDE / 2)
    for u0, u1, y0, y1, depth in ops:
        # the recess: its sides, its head and its floor; its back is the fitting's
        for u in (u0, u1):
            wall_quad(walls, at(phi, A_WALL, u), at(phi, A_WALL + depth, u), y0, y1, "wall", tile=8.0, tint=(0.75, 0.72, 0.7))
        floor_poly(walls, [at(phi, A_WALL, u0), at(phi, A_WALL, u1), at(phi, A_WALL + depth, u1), at(phi, A_WALL + depth, u0)],
                   y1, "wall", tile=8.0, tint=(0.6, 0.58, 0.55))
        floor_poly(walls, [at(phi, A_WALL, u0), at(phi, A_WALL, u1), at(phi, A_WALL + depth, u1), at(phi, A_WALL + depth, u0)],
                   y0 + 0.01, "walk", tile=16.0, tint=(0.7, 0.68, 0.65))
    # timber bands round the room above the openings; the beam's +z faces the room, and the
    # face against the wall is left out (drawn, it fights the wall for the same depth)
    for y0, y1 in BANDS:
        beam(trim, at(phi, A_WALL - 0.45, -SIDE / 2 - 0.4), at(phi, A_WALL - 0.45, SIDE / 2 + 0.4), (y0 + y1) / 2, 0.9, y1 - y0, faces="xXyYZ")

# the corner posts, each on a stone footing, a lantern hung from each
for k in range(8):
    ang = pi / 8 + k * pi / 4
    cx, cz = (R_CORNER - 1.4) * cos(ang), (R_CORNER - 1.4) * sin(ang)
    ybox(trim, cx, Y_OUT, cz, 4.2, 2.4, 4.2, "wall", rot=ang, tile=4.0, tint=(0.85, 0.82, 0.78))
    ybox(trim, cx, 2.4, cz, 3.2, H_WALL - 2.4, 3.2, "wood", rot=ang, tile=8.0)
    # an iron bracket out to a paper lantern
    ix, iz = -cos(ang), -sin(ang)
    bx, bz = cx + ix * 2.9, cz + iz * 2.9
    beam(trim, (cx + ix * 1.5, cz + iz * 1.5), (bx + ix * 0.6, bz + iz * 0.6), 14.6, 0.35, 0.35, tex="atlas:iron")
    lantern = part("lanterns")
    ybox(lantern, bx, 13.6, bz, 1.7, 0.35, 1.7, "atlas:iron", rot=ang)
    ybox(lantern, bx, 11.2, bz, 1.5, 2.4, 1.5, "atlas:paper", rot=ang, tint=(1.0, 0.9, 0.75), glow=1.0, grain=False)
    ybox(lantern, bx, 10.9, bz, 1.7, 0.3, 1.7, "atlas:iron", rot=ang)
    light((bx, 12.4, bz), 24.0, 0.85)

# the ceiling: dark coffers between heavy beams
ceil = part("ceiling")
floor_poly(ceil, octagon(A_WALL), H_WALL, "ceil", tile=11.0, cell=8.0)
for k in range(4):
    ang = k * pi / 4
    p = (-A_WALL * cos(ang) * 1.05, -A_WALL * sin(ang) * 1.05); q = (A_WALL * cos(ang) * 1.05, A_WALL * sin(ang) * 1.05)
    beam(ceil, p, q, H_WALL - 1.6, 2.2, 3.2)


# ---------------------------------------------------------------- stone lanterns
def toro(P, x, y0, z, s=1.0, rot=0.0, lit=True):
    """A stone lantern: base, shaft, the fire box with paper windows, a pyramid roof."""
    cylinder(P, x, z, 2.2 * s, 2.0 * s, y0, y0 + 1.2 * s, 8, "floor", rot=pi / 8)
    cylinder(P, x, z, 1.0 * s, 1.0 * s, y0 + 1.2 * s, y0 + 7.0 * s, 8, "floor", cap=False, rot=pi / 8)
    cylinder(P, x, z, 1.5 * s, 2.1 * s, y0 + 7.0 * s, y0 + 7.8 * s, 8, "floor", rot=pi / 8)
    ybox(P, x, y0 + 7.8 * s, z, 2.6 * s, 3.2 * s, 2.6 * s, "atlas:paper", rot=rot, glow=1.0 if lit else 0.0,
         tint=(1.0, 0.86, 0.66) if lit else (0.4, 0.36, 0.3), grain=False)
    for cxo, czo in ((-1, -1), (1, -1), (1, 1), (-1, 1)):  # stone corners round the fire box
        ox = (cxo * cos(rot) - czo * sin(rot)) * 1.2 * s; oz = (cxo * sin(rot) + czo * cos(rot)) * 1.2 * s
        ybox(P, x + ox, y0 + 7.8 * s, z + oz, 0.55 * s, 3.2 * s, 0.55 * s, "floor", rot=rot)
    ybox(P, x, y0 + 11.0 * s, z, 4.6 * s, 0.6 * s, 4.6 * s, "floor", rot=rot)
    apex = (x, y0 + 13.6 * s, z)
    c = [(x + (a * cos(rot) - b * sin(rot)) * 2.3 * s, y0 + 11.6 * s, z + (a * sin(rot) + b * cos(rot)) * 2.3 * s)
         for a, b in ((-1, -1), (1, -1), (1, 1), (-1, 1))]
    for k in range(4):
        P.face([c[k], c[(k + 1) % 4], apex], [(0, 1), (1, 1), (0.5, 0)], "floor")
    cylinder(P, x, z, 0.35 * s, 0.25 * s, y0 + 13.4 * s, y0 + 15.0 * s, 6, "floor")
    if lit:
        light((x, y0 + 9.4 * s, z), 17.0 * s, 0.8)


# ---------------------------------------------------------------- the door, south-west
door = part("door")
landing = [(-4.3, 30.1), (4.2, 30.1), (10.1, 36.0), (10.0, 44.4), (-10.2, 44.4), (-10.3, 36.0)]
landing_xz = [at(135, w, -u) for u, w in landing]
prism(door, landing_xz[::-1], Y_IN, Y_LANDING, "wall", "floor", tile=8.0, tint=(0.82, 0.8, 0.76))
for w0, w1, y in ((26.6, 28.4, -0.33), (28.4, 30.2, 0.33)):  # two steps up from the sunken floor
    prism(door, [at(135, w0, 5.2), at(135, w0, -5.2), at(135, w1, -5.2), at(135, w1, 5.2)], Y_IN, y, "wall", "floor",
          tile=8.0, tint=(0.82, 0.8, 0.76))
# the recess's back: the wall about the doorway, the doorway's iron-bound leaves
back = A_WALL + 2.6
for ua, ub, ya, yb in ((-10.2, -5.2, Y_LANDING, 21.0), (5.2, 10.2, Y_LANDING, 21.0), (-5.2, 5.2, 16.0, 21.0)):
    wall_quad(door, at(135, back, ua), at(135, back, ub), ya, yb, "wall", tile=8.0, tint=(0.7, 0.68, 0.65))
for ua, ub in ((-5.2, 0.0), (0.0, 5.2)):
    wall_quad(door, at(135, back - 0.15, ua), at(135, back - 0.15, ub), Y_LANDING, 16.0, "wood", tile=6.0, cell=3.0)
    for y in (4.0, 8.6, 13.2):
        P0, P1 = at(135, back - 0.3, ua + 0.2), at(135, back - 0.3, ub - 0.2)
        door.quad_grid((P0[0], y, P0[1]), (P1[0] - P0[0], 0, P1[1] - P0[1]), (0, 0.8, 0), 2, 1, "atlas:iron", (0, 0.3), (1, 0), (0, 0.4))
beam(door, at(135, back - 0.4, -0.15), at(135, back - 0.4, 0.15), 8.5, 0.5, 15.0, tex="atlas:iron")
# a torii before the doors, red lacquer gone dark
RED = (1.0, 0.36, 0.26)
for u in (-6.2, 6.2):
    x, z = at(135, A_WALL + 1.2, u)
    cylinder(door, x, z, 0.8, 0.75, Y_LANDING, 19.0, 10, "wood", tint=RED, cap=False)
beam(door, at(135, A_WALL + 1.2, -7.6), at(135, A_WALL + 1.2, 7.6), 16.1, 0.8, 1.0, tint=RED)
beam(door, at(135, A_WALL + 1.2, -8.8), at(135, A_WALL + 1.2, 8.8), 19.5, 1.4, 1.2, tint=(0.35, 0.3, 0.28))
beam(door, at(135, A_WALL + 1.2, -8.4), at(135, A_WALL + 1.2, 8.4), 18.6, 1.2, 0.7, tint=RED)
# the stone lanterns either side, where the collision keeps the old room's pillars
for u in (-7.8, 7.8):
    x, z = at(135, 40.2, u)
    toro(door, x, Y_LANDING, z, 1.0, rot=radians(135))

# ---------------------------------------------------------------- the dais, east
dais = part("dais")
edge = DAIS
on_wall = {len(edge) - 2, len(edge) - 1}  # the sides along the south-east and east walls
prism(dais, edge, Y_IN, Y_DAIS - 0.8, "wall", tile=8.0, top=False, skip=on_wall, tint=(0.86, 0.83, 0.8))
prism(dais, edge, Y_DAIS - 0.8, Y_DAIS, "wood", tile=4.0, top=False, skip=on_wall)
floor_poly(dais, edge, Y_DAIS, "wood", tile=6.0, cell=4.0, rot=pi / 2, tint=(0.9, 0.86, 0.82))
# a low railing along its edge
inner = [(x - 0.6 * (x - 31) / max(1, length((x - 31, 0, z - 14))), z - 0.6 * (z - 14) / max(1, length((x - 31, 0, z - 14)))) for x, z in edge]
def near_stair(p, q):
    """Whether a stair comes down within reach of the edge from p to q."""
    for sx_, sz_ in STAIRS:
        d = (q[0] - p[0], q[1] - p[1]); L2 = d[0] ** 2 + d[1] ** 2
        t = max(0.0, min(1.0, ((sx_ - p[0]) * d[0] + (sz_ - p[1]) * d[1]) / L2))
        if math.hypot(p[0] + d[0] * t - sx_, p[1] + d[1] * t - sz_) < 4.0:
            return True
    return False


for k in range(len(edge) - 1):
    if k in on_wall:
        continue
    p, q = inner[k], inner[k + 1]
    ybox(dais, p[0], Y_DAIS, p[1], 0.7, 3.4, 0.7, "wood")
    if not near_stair(edge[k], edge[k + 1]):
        beam(dais, p, q, Y_DAIS + 3.1, 0.45, 0.45)
        beam(dais, p, q, Y_DAIS + 1.6, 0.35, 0.3)
ybox(dais, inner[len(edge) - 2][0], Y_DAIS, inner[len(edge) - 2][1], 0.7, 3.4, 0.7, "wood")
# stairs down off the dais where a doorway opens above it
for sx_, sz_ in STAIRS:
    dx, dz = -sx_, -sz_
    L = math.hypot(dx, dz); dx, dz = dx / L, dz / L
    rot = math.atan2(dz, dx)
    for i, top in enumerate((5.4, 3.8, 2.2, 0.6)):
        reach = 0.8 * (i + 1)
        cx, cz = sx_ + dx * (reach - 0.8 * (i + 1) / 2 - 0.3), sz_ + dz * (reach - 0.8 * (i + 1) / 2 - 0.3)
        ybox(dais, cx, Y_IN, cz, 0.8 * (i + 1) + 0.6, top - Y_IN, 6.0 + 0.12 * i, "floor", rot=rot, tile=8.0,
             tint=(0.82, 0.8, 0.76), grain=False)
# a small shrine on it, facing the room, its lattice lit from within
sx, sz = 35.0, 13.5
if not STAIRS:
    ybox(dais, sx, Y_DAIS, sz, 5.0, 6.0, 7.0, "wood", tint=(0.8, 0.74, 0.7))
    dais.quad_grid((sx - 2.55, Y_DAIS + 0.9, sz + 2.6), (0, 0, -5.2), (0, 4.4, 0), 2, 2, "atlas:paper", (0, 1), (1, 0), (0, -1),
                   tint=(1.0, 0.8, 0.55), glow=0.7)
    ridge, eave = Y_DAIS + 9.6, Y_DAIS + 6.0
    for x_eave in (sx - 3.8, sx + 3.8):
        dais.quad_grid((x_eave, eave, sz - 4.7), (sx - x_eave, ridge - eave, 0), (0, 0, 9.4), 1, 3, "wood",
                       (0, 0), (0, 1), (1.2, 0), tint=(0.55, 0.5, 0.48))
    for zz in (sz - 3.5, sz + 3.5):
        dais.face([(sx - 2.5, eave, zz), (sx + 2.5, eave, zz), (sx, ridge - 0.3, zz)], [(0, 1), (1, 1), (0.5, 0)], "wood", (0.7, 0.66, 0.62))
    light((sx - 4.0, Y_DAIS + 3.0, sz), 13.0, 0.55)
    for x, z in ((27.5, 3.4), (25.8, 28.0)):
        toro(dais, x, Y_DAIS, z, 0.55, rot=pi / 4)

# ---------------------------------------------------------------- braziers on the posts
# A flame's outline (across, up): a tall middle tongue between two lower ones, licking out
# at the sides. It is a fan from the middle of its base (every point is seen from there in
# turn), so it needs no texture's alpha: the shape is the geometry.
FLAME = [(1.0, 0.0), (0.95, 0.35), (0.7, 0.7), (0.85, 1.05), (0.45, 0.95), (0.35, 1.4), (0.15, 1.75), (0.0, 2.4),
         (-0.2, 1.6), (-0.45, 1.2), (-0.75, 1.45), (-0.65, 0.9), (-0.95, 0.4), (-1.0, 0.0)]


def flame(P, x, y0, z, a, w, h, tint, flip=1):
    """A flat flame standing at (x, y0, z), across along angle a, w half wide and h tall."""
    ux, uz = cos(a) * flip, sin(a) * flip
    pts = [(x + ux * fx * w, y0 + fy / 2.4 * h, z + uz * fx * w) for fx, fy in FLAME]
    uvs = [(0.5 + fx * 0.4, 0.95 - fy / 2.4 * 0.9) for fx, fy in FLAME]
    for k in range(len(pts) - 1):
        P.face([(x, y0, z), pts[k], pts[k + 1]], [(0.5, 0.95), uvs[k], uvs[k + 1]], "atlas:flame", tint, glow=1.0)


brazier = part("braziers")
fire_rng = random.Random(23)
for x, z, r in POSTS[SHELL]:
    cylinder(brazier, x, z, 0.9, 0.7, Y_IN, 1.8, 8, "atlas:iron", cap=False)
    cylinder(brazier, x, z, 0.9, r, 1.8, 3.3, 10, "atlas:iron", cap=False)
    cylinder(brazier, x, z, r, r - 0.3, 3.3, 3.6, 10, "atlas:iron", cap=False)  # the bowl's lip
    disc(brazier, x, 3.0, z, r - 0.6, 10, "atlas:flame", tint=(0.5, 0.15, 0.05), glow=1.0)  # the coals' bed
    for k in range(9):  # coals heaped in it, some burnt dark, most glowing
        a, d = fire_rng.uniform(0, 2 * pi), fire_rng.uniform(0, r - 0.9)
        s = fire_rng.uniform(0.35, 0.6)
        glowing = k % 3 != 0
        ybox(brazier, x + d * cos(a), 2.9, z + d * sin(a), s * 1.3, s, s, "atlas:flame" if glowing else "atlas:iron",
             rot=fire_rng.uniform(0, pi), tile=1.0, grain=False,
             tint=(0.8, 0.3, 0.08) if glowing else (0.5, 0.45, 0.42), glow=1.0 if glowing else 0.0)
    base = fire_rng.uniform(0, pi)
    for k in range(3):  # three tall tongues crossed, deep orange, and three short yellow ones between
        flame(brazier, x, 3.1, z, base + k * pi / 3, 1.15, fire_rng.uniform(3.6, 4.6), (1.0, 0.66, 0.32), flip=1 if k % 2 else -1)
        flame(brazier, x, 3.1, z, base + k * pi / 3 + pi / 6, 0.7, fire_rng.uniform(2.2, 2.8), (1.0, 0.97, 0.62), flip=-1 if k % 2 else 1)
    light((x, 4.6, z), 16.0, 0.95)

# ---------------------------------------------------------------- the north-west corner
corner = part("corner")
rng = random.Random(7)
if CORNER[SHELL] == "rubble":
    # a fallen wall: blocks heaped against the corner, a beam or two across them
    for i in range(26):
        u = rng.uniform(-10.0, 10.0); ap = rng.uniform(30.5, 41.0)
        y0 = max(0.0, (ap - 30.0) * rng.uniform(0.25, 0.7))
        s = (rng.uniform(2.4, 5.4), rng.uniform(1.6, 3.6), rng.uniform(2.4, 5.0))
        yaw = rng.uniform(0, pi); tilt = rng.uniform(-0.25, 0.25)
        x, z = at(225, ap, u)
        ax = (cos(yaw), 0, sin(yaw)); az = (-sin(yaw) * cos(tilt), sin(tilt), cos(yaw) * cos(tilt))
        ay = cross(az, ax)
        grey = rng.uniform(0.62, 0.92)
        obox(corner, (x, y0 + s[1] / 2, z), ax, ay, az, (s[0] / 2, s[1] / 2, s[2] / 2), "floor", tile=22.0,
             tint=(grey, grey * 0.97, grey * 0.94), grain=False)
    for u0, u1, ap0, ap1, y0, y1 in ((-9.0, 3.0, 30.5, 41.0, 0.5, 11.0), (8.0, -2.0, 31.5, 40.5, 0.8, 8.0)):
        p = at3(225, ap0, u0, y0); q = at3(225, ap1, u1, y1)
        d = norm(sub(q, p)); side = norm(cross(d, (0, 1, 0))); up = cross(side, d)
        obox(corner, mul(add(p, q), 0.5), d, up, side, (length(sub(q, p)) / 2, 0.55, 0.55), "wood", tint=(0.7, 0.62, 0.55))
else:
    blk = [at(225, 30.0, -10.5), at(225, 30.0, 10.5), at(225, A_WALL, 10.5), at(225, A_WALL, -10.5)]
    prism(corner, blk, Y_IN, 4.6, "wall", "floor", tile=8.0, tint=(0.82, 0.8, 0.76))

# ---------------------------------------------------------------- the keys' fittings
fit = part("fittings")
GOLD, SILVER = (1.0, 0.76, 0.32), (0.86, 0.9, 0.98)
for kind, phi, u, *extra in FITTINGS[SHELL]:
    n2, t2 = frame(phi)
    inward, across = (-n2[0], 0, -n2[1]), (t2[0], 0, t2[1])
    if kind == "gate":
        # a torii before a dark passage
        u0, u1, depth = u - 6.5, u + 6.5, 5.0
        wall_quad(fit, at(phi, A_WALL + depth, u0), at(phi, A_WALL + depth, u1), Y_OUT, 20.0, "wall", tile=8.0, tint=(0.12, 0.1, 0.09))
        for uu in (u - 5.6, u + 5.6):
            x, z = at(phi, A_WALL - 1.2, uu)
            cylinder(fit, x, z, 0.85, 0.8, Y_OUT, 19.2, 10, "wood", tint=RED, cap=False)
            cylinder(fit, x, z, 1.05, 1.0, Y_OUT, 1.4, 10, "wood", tint=(0.2, 0.17, 0.15))
        beam(fit, at(phi, A_WALL - 1.2, u - 7.2), at(phi, A_WALL - 1.2, u + 7.2), 15.5, 0.8, 1.0, tint=RED)
        beam(fit, at(phi, A_WALL - 1.2, u - 8.6), at(phi, A_WALL - 1.2, u + 8.6), 19.6, 1.5, 1.3, tint=(0.33, 0.28, 0.26))
        beam(fit, at(phi, A_WALL - 1.2, u - 8.2), at(phi, A_WALL - 1.2, u + 8.2), 18.6, 1.2, 0.7, tint=RED)
        beam(fit, at(phi, A_WALL - 1.2, u - 0.7), at(phi, A_WALL - 1.2, u + 0.7), 17.0, 0.6, 2.3, tint=(0.3, 0.26, 0.24))
        light(at3(phi, A_WALL + 3.5, u, 5.0), 9.0, 0.35)
    elif kind == "storehouse":
        # a low iron-bound door in a stone frame, a step before it
        u0, u1 = u - 5.0, u + 5.0
        for ua, ub in ((u0, u), (u, u1)):
            wall_quad(fit, at(phi, A_WALL + 0.9, ua), at(phi, A_WALL + 0.9, ub), Y_OUT, 12.0, "wood", tile=6.0, cell=3.0)
            for y in (2.5, 6.0, 9.5):
                P0, P1 = at(phi, A_WALL + 0.8, ua + 0.2), at(phi, A_WALL + 0.8, ub - 0.2)
                fit.quad_grid((P0[0], y, P0[1]), (P1[0] - P0[0], 0, P1[1] - P0[1]), (0, 0.7, 0), 2, 1, "atlas:iron", (0, 0.3), (1, 0), (0, 0.4))
        beam(fit, at(phi, A_WALL - 0.3, u0 - 1.2), at(phi, A_WALL - 0.3, u1 + 1.2), 12.8, 1.4, 1.6, tex="wall", tint=(0.85, 0.82, 0.78))
        for uu in (u0 - 0.3, u1 + 0.3):
            x, z = at(phi, A_WALL - 0.2, uu)
            ybox(fit, x, Y_OUT, z, 1.0, 12.0, 1.2, "wall", rot=radians(phi), tile=8.0, tint=(0.85, 0.82, 0.78))
        prism(fit, [at(phi, A_WALL - 1.8, u1 + 0.6), at(phi, A_WALL - 1.8, u0 - 0.6), at(phi, A_WALL, u0 - 0.6), at(phi, A_WALL, u1 + 0.6)],
              Y_OUT, 0.6, "wall", "floor", tile=8.0, tint=(0.85, 0.82, 0.78))


    elif kind == "stairdoor":
        # a doorway up on the dais: a dark way through, a timber frame, a lantern over it
        hw, y0, y1, depth = OPENING_OF[kind]
        wall_quad(fit, at(phi, A_WALL + depth, u - hw), at(phi, A_WALL + depth, u + hw), y0, y1, "wall", tile=8.0, tint=(0.1, 0.09, 0.08))
        for uu in (u - hw - 0.4, u + hw + 0.4):
            x, z = at(phi, A_WALL - 0.4, uu)
            ybox(fit, x, y0, z, 1.0, y1 - y0 + 1.0, 1.0, "wood", rot=radians(phi))
        beam(fit, at(phi, A_WALL - 0.4, u - hw - 1.4), at(phi, A_WALL - 0.4, u + hw + 1.4), y1 + 0.8, 1.1, 1.6)
        x, z = at(phi, A_WALL - 1.6, u)
        ybox(fit, x, y1 - 4.2, z, 1.5, 2.4, 1.5, "atlas:paper", rot=radians(phi), tint=(1.0, 0.88, 0.7), glow=1.0, grain=False)
        beam(fit, at(phi, A_WALL - 1.6, u - 0.1), at(phi, A_WALL - 0.4, u + 0.1), y1 - 0.9, 0.3, 0.3, tex="atlas:iron")
        light((x, y1 - 3.0, z), 15.0, 0.7)
    elif kind == "seal":
        # a great door with two hollows, one rimmed in gold and one in silver; the twin dragons
        # carved over it
        hw, y0, y1, depth = OPENING_OF[kind]
        back = A_WALL + depth
        for ua, ub in ((u - hw, u), (u, u + hw)):
            wall_quad(fit, at(phi, back - 0.1, ua), at(phi, back - 0.1, ub), y0, y1, "wood", tile=8.0, cell=3.0)
            for y in (2.5, 7.5, 15.0, 19.5):
                P0, P1 = at(phi, back - 0.25, ua + 0.3), at(phi, back - 0.25, ub - 0.3)
                fit.quad_grid((P0[0], y, P0[1]), (P1[0] - P0[0], 0, P1[1] - P0[1]), (0, 0.9, 0), 3, 1, "atlas:iron", (0, 0.3), (1, 0), (0, 0.4))
        for uu, rim in ((u - hw / 2, GOLD), (u + hw / 2, SILVER)):
            c = at3(phi, back - 0.3, uu, 11.0)
            vdisc(fit, c, across, (0, 1, 0), 2.1, 16, "atlas:iron", tint=rim)
            vdisc(fit, add(c, mul(inward, 0.05)), across, (0, 1, 0), 1.5, 16, "atlas:iron", tint=(0.06, 0.05, 0.05))
        beam(fit, at(phi, A_WALL - 0.5, u - hw - 1.6), at(phi, A_WALL - 0.5, u + hw + 1.6), y1 + 1.0, 1.6, 2.0, tex="wall")
        for uu in (u - hw - 0.7, u + hw + 0.7):
            x, z = at(phi, A_WALL - 0.4, uu)
            ybox(fit, x, Y_OUT, z, 1.5, y1, 1.4, "wall", rot=radians(phi), tile=8.0, tint=(0.85, 0.82, 0.78))
        vdisc(fit, at3(phi, A_WALL - 0.08, u, y1 + 5.4), across, (0, 1, 0), 3.2, 24, "atlas:medal")
        light(at3(phi, A_WALL - 4.0, u, 12.0), 14.0, 0.45)
    elif kind == "niche":
        # a niche with a stone basin of spring water under a hanging scroll
        hw, y0, y1, depth = OPENING_OF[kind]
        back = A_WALL + depth
        wall_quad(fit, at(phi, back, u - hw), at(phi, back, u + hw), y0, y1, "wall", tile=8.0, tint=(0.62, 0.6, 0.58))
        P0 = at3(phi, back - 0.1, u - 2.4, 13.6)
        fit.quad_grid(P0, mul(across, 4.8), (0, -8.8, 0), 1, 2, "scroll", (0, 0), (1, 0), (0, 1), tint=(0.95, 0.92, 0.88))
        blk = [at(phi, A_WALL + 0.3, u + 3.2), at(phi, A_WALL + 0.3, u - 3.2), at(phi, back - 0.3, u - 3.2), at(phi, back - 0.3, u + 3.2)]
        prism(fit, blk, Y_OUT, 3.0, "floor", "floor", tile=8.0, tint=(0.8, 0.78, 0.74))
        water = [at(phi, A_WALL + 0.7, u + 2.7), at(phi, A_WALL + 0.7, u - 2.7), at(phi, back - 0.7, u - 2.7), at(phi, back - 0.7, u + 2.7)]
        floor_poly(fit, water, 3.02, "water", tile=4.0, tint=(0.8, 0.95, 1.0), glow=0.3)
        light(at3(phi, A_WALL + 1.0, u, 7.0), 11.0, 0.5, col=(0.8, 0.85, 0.9))
    elif kind == "altar":
        # a deep niche: water falling behind a stone altar, a dark seat on it
        hw, y0, y1, depth = OPENING_OF[kind]
        back = A_WALL + depth
        P0 = at3(phi, back - 0.15, u - 4.2, y1)
        fit.quad_grid(P0, mul(across, 8.4), (0, -y1, 0), 2, 6, "water", (0, 0), (2, 0), (0, 4.5), tint=(0.85, 0.97, 1.0), glow=0.35)
        pool = [at(phi, back - 1.6, u + 4.6), at(phi, back - 1.6, u - 4.6), at(phi, back, u - 4.6), at(phi, back, u + 4.6)]
        prism(fit, pool, Y_OUT, 1.2, "floor", "water", tile=4.0, tint=(0.8, 0.78, 0.74))
        alt = [at(phi, A_WALL + 0.4, u + 2.5), at(phi, A_WALL + 0.4, u - 2.5), at(phi, A_WALL + 2.6, u - 2.5), at(phi, A_WALL + 2.6, u + 2.5)]
        prism(fit, alt, Y_OUT, 4.2, "wall", "floor", tile=8.0, tint=(0.85, 0.82, 0.78))
        top = [at(phi, A_WALL + 0.1, u + 3.0), at(phi, A_WALL + 0.1, u - 3.0), at(phi, A_WALL + 2.9, u - 3.0), at(phi, A_WALL + 2.9, u + 3.0)]
        prism(fit, top, 4.2, 4.8, "floor", "floor", tile=8.0)
        x, z = at(phi, A_WALL + 1.5, u)
        cylinder(fit, x, z, 0.9, 0.9, 4.8, 5.4, 12, "atlas:iron", tint=(0.4, 0.36, 0.34))
        light(at3(phi, A_WALL + 3.5, u, 8.0), 13.0, 0.55, col=(0.6, 0.8, 1.0))
    elif kind == "panel":
        # the twin dragons carved large on the wall, framed in timber, an offering table under it
        c = at3(phi, A_WALL - 0.08, u, 12.5)
        vdisc(fit, c, across, (0, 1, 0), 5.6, 32, "atlas:medal")
        for a_, b_ in ((-6.6, 6.6),):
            beam(fit, at(phi, A_WALL - 0.3, u + a_), at(phi, A_WALL - 0.3, u + b_), 19.0, 0.7, 0.9)
            beam(fit, at(phi, A_WALL - 0.3, u + a_), at(phi, A_WALL - 0.3, u + b_), 6.0, 0.7, 0.9)
        for uu in (u - 6.6, u + 6.6):
            x, z = at(phi, A_WALL - 0.3, uu)
            ybox(fit, x, 5.5, z, 0.9, 14.0, 0.7, "wood", rot=radians(phi))
        tb = [at(phi, A_WALL - 1.8, u + 4.0), at(phi, A_WALL - 1.8, u - 4.0), at(phi, A_WALL, u - 4.0), at(phi, A_WALL, u + 4.0)]
        prism(fit, tb, Y_OUT, 2.6, "wood", "wood", tile=6.0, tint=(0.7, 0.62, 0.56))
        light(at3(phi, A_WALL - 5.0, u, 10.0), 13.0, 0.4)
    elif kind == "crack":
        # a crack split down the wall over the dais, dark inside, stones fallen from it
        rng2 = random.Random(11)
        # a zigzag from the dais up the wall: its middle line wanders, its width opens wide
        # low down and narrows to a hairline at the top
        mid, cuts = 0.0, []
        for i in range(13):
            y = Y_DAIS + i * 1.25
            mid += rng2.uniform(-0.9, 0.9) if i else 0.0
            half = 0.15 + 0.85 * (1 - i / 12) ** 1.3
            cuts.append((mid - half, mid + half, y))
        for (l0, r0, y0_), (l1, r1, y1_) in zip(cuts, cuts[1:]):
            a0 = at3(phi, A_WALL - 0.06, u + l0, y0_); a1 = at3(phi, A_WALL - 0.06, u + l1, y1_)
            b0 = at3(phi, A_WALL - 0.06, u + r0, y0_); b1 = at3(phi, A_WALL - 0.06, u + r1, y1_)
            fit.face([a0, b0, b1, a1], [(0, 0), (1, 0), (1, 1), (0, 1)], "wall", tint=(0.05, 0.04, 0.04))
        for i in range(6):
            x, z = at(phi, A_WALL - rng2.uniform(1.0, 3.5), u + rng2.uniform(-3.5, 3.5))
            sz_ = rng2.uniform(0.8, 1.8)
            ybox(fit, x, Y_DAIS, z, sz_, sz_ * 0.7, sz_ * 0.9, "floor", rot=rng2.uniform(0, pi), tile=16.0, grain=False)
    elif kind == "lift":
        # the lantern lift's cage on the corner's platform, its ropes running up into the dark
        cx, cz = at(phi, 36.2, u)
        rot = radians(phi)
        y0 = 4.6
        for a_, b_ in ((-4.4, -3.2), (4.4, -3.2), (4.4, 3.2), (-4.4, 3.2)):
            x = cx + a_ * cos(rot + pi / 2) + b_ * cos(rot); z = cz + a_ * sin(rot + pi / 2) + b_ * sin(rot)
            ybox(fit, x, y0, z, 0.8, 12.0, 0.8, "wood", rot=rot)
        ybox(fit, cx, y0 + 12.0, cz, 10.0, 0.9, 7.6, "wood", rot=rot, tint=(0.7, 0.64, 0.6))
        ybox(fit, cx, y0, cz, 9.6, 0.6, 7.2, "wood", rot=rot, tint=(0.8, 0.74, 0.7))
        for k in range(-5, 6):  # slats down the back and sides
            off = k * 0.8
            for side in (-1, 1):
                x = cx + side * 4.4 * cos(rot + pi / 2) + off * 0.55 * cos(rot); z = cz + side * 4.4 * sin(rot + pi / 2) + off * 0.55 * sin(rot)
                ybox(fit, x, y0 + 0.6, z, 0.25, 11.4, 0.25, "wood", rot=rot)
            x = cx + 3.2 * cos(rot) + off * 0.8 * cos(rot + pi / 2); z = cz + 3.2 * sin(rot) + off * 0.8 * sin(rot + pi / 2)
            ybox(fit, x, y0 + 0.6, z, 0.25, 11.4, 0.25, "wood", rot=rot)
        for side in (-1.5, 1.5):
            x = cx + side * cos(rot + pi / 2); z = cz + side * sin(rot + pi / 2)
            ybox(fit, x, y0 + 12.9, z, 0.3, H_WALL - y0 - 12.9, 0.3, "atlas:iron", tint=(0.8, 0.62, 0.45), grain=False)
        ybox(fit, cx, y0 + 5.0, cz, 2.4, 3.6, 2.4, "atlas:paper", rot=rot, tint=(1.0, 0.86, 0.64), glow=1.0, grain=False)
        ybox(fit, cx, y0 + 8.6, cz, 0.3, 3.4, 0.3, "atlas:iron", grain=False)
        light((cx, y0 + 7.0, cz), 20.0, 0.9)
    elif kind == "bench":
        # a worn stone bench on the corner's platform, an incense burner gone cold beside it
        y0 = 4.6
        for uu in (u - 3.4, u + 0.4):
            x, z = at(phi, 37.0, uu)
            ybox(fit, x, y0, z, 1.0, 2.0, 2.0, "floor", rot=radians(phi), tile=8.0)
        x, z = at(phi, 37.0, u - 1.5)
        ybox(fit, x, y0 + 2.0, z, 2.6, 0.7, 7.0, "floor", rot=radians(phi), tile=8.0, grain=False)
        x, z = at(phi, 33.6, u + 5.0)
        cylinder(fit, x, z, 0.9, 1.3, y0, y0 + 1.6, 10, "atlas:iron", tint=(0.6, 0.5, 0.4))
        cylinder(fit, x, z, 1.3, 1.5, y0 + 1.6, y0 + 2.1, 10, "atlas:iron", tint=(0.6, 0.5, 0.4))
        disc(fit, x, y0 + 2.0, z, 1.2, 10, "atlas:flame", tint=(0.35, 0.12, 0.05), glow=1.0)


# ---------------------------------------------------------------- the light
MOON = (0.55, 0.62, 0.8)


def light_at(p, n, tint, glow):
    """The vertex colour: a dim stone room, warm round its fires, a little moonlight down
    the middle."""
    if glow >= 1.0:
        return tuple(min(1.0, c) for c in tint)
    ceiling = p[1] > H_WALL - 2.0 and n[1] < -0.5
    if n[1] < -0.5 and not ceiling:
        n = mul(n, -1)  # floors and caps face up whichever way they were wound
    wallish = abs(n[1]) < 0.5
    if ceiling:
        base = 0.3
    elif wallish:
        # walls darken high up, where no lantern reaches
        base = 0.52 * (1.0 - 0.5 * min(1.0, max(0.0, (p[1] - 18.0) / 26.0)))
    else:
        base = 0.56
    r, g, b = base, base * 0.97, base * 0.94
    # moonlight from cracks in the roof: on what faces up near the middle
    m = max(0.0, 1 - length((p[0], 0, p[2])) / 40.0) * (max(0.0, n[1]) * 0.8 + 0.2) * 0.25
    r += MOON[0] * m; g += MOON[1] * m; b += MOON[2] * m
    for pos, col, reach, s in LIGHTS:
        d = sub(pos, p); dist = length(d)
        if dist > reach or dist < 1e-6:
            continue
        dn = mul(d, 1 / dist)
        facing = max(0.25, abs(dot(n, dn))) if wallish else 0.25 + 0.75 * max(0.0, dot(n, dn))
        f = facing * (1 - dist / reach) ** 1.5 * s * 1.25
        r += col[0] * f; g += col[1] * f; b += col[2] * f
    c = (min(1.0, r * tint[0]), min(1.0, g * tint[1]), min(1.0, b * tint[2]))
    if glow > 0:
        c = tuple(c[k] * (1 - glow) + min(1.0, tint[k]) * glow for k in range(3))
    return c


# ---------------------------------------------------------------- objects
def build_object(P):
    bm = bmesh.new()
    col = bm.loops.layers.color.new("Col")
    uvl = bm.loops.layers.uv.new("UVMap")
    texes = sorted(set(f[2] for f in P.faces))
    verts = {}
    def V(p):
        k = tuple(round(x, 4) for x in p)
        if k not in verts:
            verts[k] = bm.verts.new((p[0], -p[2], p[1]))
        return verts[k]
    for pts, uvs, tex, tint, glow in P.faces:
        keep = [i for i in range(len(pts)) if V(pts[i]) is not V(pts[i - 1])]
        pts = [pts[i] for i in keep]; uvs = [uvs[i] for i in keep]
        vs = [V(p) for p in pts]
        if len(set(vs)) < 3 or len(set(vs)) != len(vs):
            continue
        try:
            f = bm.faces.new(vs)
        except ValueError:  # a face already there (both sides of a thin wall): skip
            continue
        f.material_index = texes.index(tex)
        a, b, c = pts[0], pts[1], pts[2]
        n = norm(cross(sub(b, a), sub(c, a)))
        for loop, p, uv in zip(f.loops, pts, uvs):
            loop[uvl].uv = (uv[0], 1 - uv[1])
            rgb = light_at(p, n, tint, glow)
            loop[col] = (rgb[0], rgb[1], rgb[2], 1.0)
    me = bpy.data.meshes.new(P.name)
    bm.to_mesh(me); bm.free()
    me.color_attributes.active_color = me.color_attributes["Col"]
    me.color_attributes.render_color_index = me.color_attributes.active_color_index
    for t in texes:
        me.materials.append(material(t))
    o = bpy.data.objects.new(P.name, me)
    COLL.objects.link(o)
    return o


objs = [build_object(P) for P in PARTS.values() if P.faces]
total = 0
for o in objs:
    print(o.name, len(o.data.vertices), "vertices", len(o.data.polygons), "faces")
    total += len(o.data.vertices)
print("total", total, "vertices,", len(LIGHTS), "lights")

bpy.ops.object.select_all(action="DESELECT")
for o in objs:
    o.select_set(True)
bpy.ops.export_scene.gltf(filepath=OUT, export_format="GLB", use_selection=True, export_extras=False,
                          export_yup=True, export_apply=True, export_vertex_color="ACTIVE",
                          export_all_vertex_colors=False, export_normals=True, export_texcoords=True,
                          export_materials="EXPORT", export_image_format="AUTO")
print("exported", OUT)

if PREVIEW:
    cd = bpy.data.cameras.new("cam"); cd.lens = 18; cd.clip_end = 5000
    cam = bpy.data.objects.new("cam", cd); COLL.objects.link(cam); sc.camera = cam
    def look(loc, at_):
        cam.location = (loc[0], -loc[2], loc[1])
        cam.rotation_euler = (Vector((at_[0], -at_[2], at_[1])) - cam.location).to_track_quat("-Z", "Y").to_euler()
    try:
        sc.render.engine = "BLENDER_EEVEE"
    except TypeError:
        sc.render.engine = "BLENDER_EEVEE_NEXT"
    sc.render.resolution_x, sc.render.resolution_y = 1280, 720
    # as the game draws it: the picture's bytes times the vertex colour, no gamma either side
    for im in bpy.data.images:
        im.colorspace_settings.name = "Non-Color"
    sc.view_settings.view_transform = "Raw"
    sc.world = bpy.data.worlds.new("w")
    for name, loc, at_ in (("south", (0, 30, 36), (0, 2, -16)), ("north", (-4, 30, -34), (4, 2, 14)),
                           ("west", (-34, 30, 0), (14, 2, 0)), ("east", (12, 30, 0), (-30, 2, 0))):
        look(loc, at_)
        sc.render.filepath = PREVIEW.replace(".png", "_" + name + ".png")
        bpy.ops.render.render(write_still=True)
