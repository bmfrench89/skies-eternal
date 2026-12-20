# The Six-Moon Ring hall: the arena's walls, floors and fittings, built for the Sanctum room
# the Ring's field is copied from (field/a028e.mld), on that room's walkable floor.
#   blender -b --python hall_build.py -- TEXDIR OUT.glb [PREVIEW.png]
# Coordinates are the game's (x, y up, z) throughout; obj() turns them into Blender's
# (x, -z, y), which the glTF exporter turns back. The ground collision stays the room's, so
# everything here keeps to its floor: the sunken fighting floor (y -1, apothem 31.6), the
# walkway (y 0, out to 40.7) and the parts the collision leaves out (the moon font's dais
# north-west, the victors' dais east, the two posts before it, the gate's towers).
# Every surface is lit in its vertex colours (the game draws the room unlit: texture times
# vertex colour), from the six moon fires and a moonlight from above.
import bpy, bmesh, math, sys, os
from math import cos, sin, pi, radians, sqrt
from mathutils import Vector

argv = sys.argv[sys.argv.index("--") + 1:]
TEX, OUT = argv[0], argv[1]
PREVIEW = argv[2] if len(argv) > 2 else None

bpy.ops.wm.read_factory_settings(use_empty=True)
sc = bpy.context.scene
COLL = sc.collection

# ---------------------------------------------------------------- the moons and their fires
MOON = {"green": (0.3, 0.95, 0.35), "red": (1.0, 0.3, 0.2), "purple": (0.75, 0.4, 1.0),
        "blue": (0.3, 0.55, 1.0), "yellow": (1.0, 0.82, 0.25), "silver": (0.75, 0.85, 1.0)}
# where each fire burns (game x, y, z): the green and silver braziers stand in the south and
# west wall niches (the scripts' 4600 and 4601), red and purple crown the posts before the
# victors' dais, blue and yellow the gate's towers.
FIRES = {}

# ---------------------------------------------------------------- materials
MATS = {}


def material(tex, blend=False):
    """One material per texture: unlit, the image times the vertex colour."""
    key = (tex, blend)
    if key in MATS:
        return MATS[key]
    m = bpy.data.materials.new(tex + ("_a" if blend else ""))
    m.use_nodes = True
    nt = m.node_tree
    for nd in list(nt.nodes):
        nt.nodes.remove(nd)
    out = nt.nodes.new("ShaderNodeOutputMaterial")
    emit = nt.nodes.new("ShaderNodeEmission")
    img = nt.nodes.new("ShaderNodeTexImage")
    path = os.path.join(TEX, tex + ".png")
    im = bpy.data.images.get(tex) or bpy.data.images.load(path)
    im.name = tex
    img.image = im
    vc = nt.nodes.new("ShaderNodeVertexColor"); vc.layer_name = "Col"
    mul = nt.nodes.new("ShaderNodeMix"); mul.data_type = "RGBA"; mul.blend_type = "MULTIPLY"
    mul.inputs["Factor"].default_value = 1.0
    nt.links.new(img.outputs["Color"], mul.inputs["A"]); nt.links.new(vc.outputs["Color"], mul.inputs["B"])
    nt.links.new(mul.outputs["Result"], emit.inputs["Color"])
    nt.links.new(emit.outputs["Emission"], out.inputs["Surface"])
    MATS[key] = m
    return m


# ---------------------------------------------------------------- mesh building
class Part:
    """Geometry gathered for one node: quads and triangles in game coordinates, each with
    its texture, uvs and a tint, lit later per vertex."""

    def __init__(self, name):
        self.name = name
        self.faces = []  # (points [game xyz], uvs, tex, tint, glow)

    def face(self, pts, uvs, tex, tint=(1, 1, 1), glow=0.0):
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
    nu = max(1, int(math.ceil(w / cell))); nv = max(1, int(math.ceil(h / cell)))
    P.quad_grid((a[0], y0, a[1]), (b[0] - a[0], 0, b[1] - a[1]), (0, h, 0), nu, nv, tex,
                (u0 / tile, -y0 / tile), (w / tile, 0), (0, -h / tile), tint, glow)


def floor_poly(P, pts, y, tex, tile=16.0, tint=(1, 1, 1), glow=0.0, cell=5.0, rot=0.0):
    """A flat convex polygon at height y (points (x, z) counter-clockwise seen from above),
    cut into a fan of strips so the vertex light varies; world-tiled uvs."""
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


def ring_band(P, r_in, r_out, y, sides, tex, rot=0.0, tile=16.0, tint=(1, 1, 1), glow=0.0, uv_mode="world", cell=5.0):
    """A flat ring (apothems for polygons; sides >= 24 reads as a circle) at height y."""
    def pt(r, k):
        R = r / cos(pi / sides)
        t = rot + 2 * pi * k / sides
        return (R * cos(t), R * sin(t))
    steps = max(1, int(math.ceil((r_out - r_in) / cell)))
    for k in range(sides):
        for s in range(steps):
            ra = r_in + (r_out - r_in) * s / steps; rb = r_in + (r_out - r_in) * (s + 1) / steps
            q = [pt(ra, k), pt(rb, k), pt(rb, k + 1), pt(ra, k + 1)]
            if uv_mode == "world":
                uvs = [(x / tile, z / tile) for x, z in q]
            else:  # along the ring
                L = 2 * (rb / cos(pi / sides)) * sin(pi / sides)
                uvs = [(k * L / tile, s / steps), (k * L / tile, (s + 1) / steps), ((k + 1) * L / tile, (s + 1) / steps), ((k + 1) * L / tile, s / steps)]
            P.face([(x, y, z) for x, z in q], uvs, tex, tint, glow)


def prism(P, pts, y0, y1, tex_side, tex_top=None, tile=8.0, tint=(1, 1, 1), glow=0.0, top=True, cell=4.0, side_uv="world"):
    """A vertical prism on the polygon pts ((x, z), counter-clockwise from above)."""
    n = len(pts); u = 0.0
    for i in range(n):
        a, b = pts[i], pts[(i + 1) % n]
        w = length((b[0] - a[0], 0, b[1] - a[1]))
        if side_uv == "band":  # a frieze: v spans the height once
            h = y1 - y0
            nu = max(1, int(math.ceil(w / cell)))
            P.quad_grid((a[0], y0, a[1]), (b[0] - a[0], 0, b[1] - a[1]), (0, h, 0), nu, 1, tex_side,
                        (u / tile, 1.0), (w / tile, 0), (0, -1.0), tint, glow)
        else:
            wall_quad(P, a, b, y0, y1, tex_side, tile, u, tint, glow, cell)
        u += w
    if top:
        floor_poly(P, pts, y1, tex_top or tex_side, tile, tint, glow, cell)


def circle(cx, cz, r, n, rot=0.0):
    return [(cx + r * cos(rot + 2 * pi * k / n), cz + r * sin(rot + 2 * pi * k / n)) for k in range(n)]


def octagon(a, rot=pi / 8):
    R = a / cos(pi / 8)
    return [(R * cos(rot + 2 * pi * k / 8), R * sin(rot + 2 * pi * k / 8)) for k in range(8)]


def cylinder(P, cx, cz, r0, r1, y0, y1, n, tex, tint=(1, 1, 1), glow=0.0, tile=None, cap=True, tex_cap=None):
    """A frustum standing at (cx, cz), uv u around once (or tiled), v up."""
    h = y1 - y0
    tile_u = tile or (2 * pi * max(r0, r1))
    for k in range(n):
        t0, t1 = 2 * pi * k / n, 2 * pi * (k + 1) / n
        a0 = (cx + r0 * cos(t0), y0, cz + r0 * sin(t0)); a1 = (cx + r0 * cos(t1), y0, cz + r0 * sin(t1))
        b0 = (cx + r1 * cos(t0), y1, cz + r1 * sin(t0)); b1 = (cx + r1 * cos(t1), y1, cz + r1 * sin(t1))
        u0 = (2 * pi * max(r0, r1) * k / n) / tile_u; u1 = (2 * pi * max(r0, r1) * (k + 1) / n) / tile_u
        P.face([a0, a1, b1, b0], [(u0, 1), (u1, 1), (u1, 1 - min(1.0, h / tile_u)), (u0, 1 - min(1.0, h / tile_u))], tex, tint, glow)
    if cap and r1 > 0.01:
        floor_poly(P, circle(cx, cz, r1, n), y1, tex_cap or tex, max(2 * r1, 1.0), tint, glow, cell=r1 + 1)


def box(P, cx, cy, cz, sx, sy, sz, tex, rot=0.0, tile=8.0, tint=(1, 1, 1), glow=0.0, top=True):
    """An upright box centred at (cx, cz), from cy to cy + sy, turned rot about y."""
    c, s = cos(rot), sin(rot)
    pts = [(cx + c * x - s * z, cz + s * x + c * z) for x, z in ((-sx / 2, -sz / 2), (sx / 2, -sz / 2), (sx / 2, sz / 2), (-sx / 2, sz / 2))]
    prism(P, pts, cy, cy + sy, tex, tex, tile, tint, glow, top)


def crystal(P, cx, cy, cz, r, h, moon, glow=1.0):
    """A six-sided moon crystal: a third below its girdle, two thirds above."""
    col = MOON[moon]
    top = (cx, cy + h, cz); bot = (cx, cy, cz)
    g = [(cx + r * cos(2 * pi * k / 6), cy + h / 3, cz + r * sin(2 * pi * k / 6)) for k in range(6)]
    for k in range(6):
        a, b = g[k], g[(k + 1) % 6]
        P.face([a, b, top], [(0, 1), (1, 1), (0.5, 0)], "h28a028", col, glow)
        P.face([b, a, bot], [(1, 0), (0, 0), (0.5, 1)], "h28a028", col, glow)


def arch_wall(P, a, b, y0, y_spring, y_top, depth, tex, tile=16.0, segs=10, sky=True):
    """A wall panel from a to b (x, z), y0 to y_top, with a round-headed opening through it:
    jambs from y0 up to y_spring, the arch on them. The opening's back (depth behind the face)
    shows the sky; the reveals line the opening. The face's normal points to the room."""
    ax, az = a; bx, bz = b
    w = length((bx - ax, 0, bz - az)); ux, uz = (bx - ax) / w, (bz - az) / w
    nx, nz = uz, -ux  # outward (away from the room) for a counter-clockwise wall seen from above
    half = w / 2; r = half * 0.72; cxm, czm = ax + ux * half, az + uz * half
    jamb = half - r
    # the face: the two piers beside the opening, and the spandrel above the arch
    wall_quad(P, a, (ax + ux * jamb, az + uz * jamb), y0, y_top, tex, tile, 0.0)
    wall_quad(P, (bx - ux * jamb, bz - uz * jamb), b, y0, y_top, tex, tile, w - jamb)
    # spandrel: a strip of quads between the arch curve and y_top
    for k in range(segs):
        t0, t1 = pi - pi * k / segs, pi - pi * (k + 1) / segs
        p0 = (cxm + ux * r * cos(t0), y_spring + r * sin(t0), czm + uz * r * cos(t0))
        p1 = (cxm + ux * r * cos(t1), y_spring + r * sin(t1), czm + uz * r * cos(t1))
        q0 = (p0[0], y_top, p0[2]); q1 = (p1[0], y_top, p1[2])
        uv = lambda p: ((jamb + r + (p[0] - cxm) * ux + (p[2] - czm) * uz) / tile, -p[1] / tile)
        P.face([p0, p1, q1, q0], [uv(p0), uv(p1), uv(q1), uv(q0)], tex, (1, 1, 1))
    # the reveals: jambs and the arch soffit, depth deep
    d = (nx * depth, 0, nz * depth)
    j0 = (cxm - ux * r, y0, czm - uz * r); j1 = (cxm + ux * r, y0, czm + uz * r)
    for j in (j0, j1):
        P.quad_grid(j, d, (0, y_spring - y0, 0), 1, max(1, int((y_spring - y0) / 4)), "ob017203", (0, 0), (depth / 8, 0), (0, (y_spring - y0) / 8))
    for k in range(segs):
        t0, t1 = pi - pi * k / segs, pi - pi * (k + 1) / segs
        p0 = (cxm + ux * r * cos(t0), y_spring + r * sin(t0), czm + uz * r * cos(t0))
        p1 = (cxm + ux * r * cos(t1), y_spring + r * sin(t1), czm + uz * r * cos(t1))
        P.face([p0, p1, add(p1, d), add(p0, d)], [(k / 4, 0), ((k + 1) / 4, 0), ((k + 1) / 4, depth / 8), (k / 4, depth / 8)], "ob017203")
    # the sill: a balustrade top across the opening's foot
    sill = 5.0
    P.quad_grid((j0[0], y0 + sill, j0[2]), (j1[0] - j0[0], 0, j1[2] - j0[2]), d, 4, 1, "h28a027", (0, 0), (2 * r / 8, 0), (0, 1))
    wall_quad(P, (j0[0], j0[2]), (j1[0], j1[2]), y0, y0 + sill, "h28a027", 2 * r / 2, 0.0)
    if sky:
        # the sky behind: a panel at the back of the reveal, filling the whole opening
        back = (nx * depth, 0, nz * depth)
        k0 = add((cxm - ux * r, y0 + sill, czm - uz * r), back)
        P.quad_grid(k0, (ux * 2 * r, 0, uz * 2 * r), (0, y_spring + r - y0 - sill, 0), 4, 4, "h28a002",
                    (0, 1), (2 * r / 34.0, 0), (0, -1), (1, 1, 1), glow=1.0)


# ---------------------------------------------------------------- the floors
Y_IN, Y_OUT = -1.0, 0.0
A_IN, A_WALL = 31.6, 41.6
floor = part("floor")
floor_poly(floor, octagon(A_IN), Y_IN, "h28a009", tile=16.0, cell=4.5)
ring_band(floor, A_IN, A_WALL, Y_OUT, 8, "h28a021", rot=pi / 8, tile=16.0, cell=3.0)
# the step between them: a gold-edged riser
trim = part("trim")
o_in = octagon(A_IN)
for k in range(8):
    a, b = o_in[k], o_in[(k + 1) % 8]
    wall_quad(trim, b, a, Y_IN, Y_OUT, "h28a024", tile=8.0, cell=3.0)
ring_band(trim, A_IN, A_IN + 0.8, Y_OUT + 0.1, 8, "h28a024", rot=pi / 8, tile=8.0, uv_mode="along")

# the emblem in the fighting floor: a lapis disc rimmed in gold, a six-pointed star, the six
# moons round it inlaid in their colours, gold spokes out to the step between them
emb = part("emblem")
E = 18.0
ring_band(emb, E, E + 1.0, Y_IN + 0.12, 48, "h28a024", tile=8.0, uv_mode="along", cell=2)
ring_band(emb, E * 0.36, E * 0.36 + 0.6, Y_IN + 0.12, 48, "h28a024", tile=8.0, uv_mode="along", cell=2)
# the star: twelve points round the centre
star = []
for k in range(12):
    r = E * 0.3 if k % 2 == 0 else E * 0.13
    t = pi / 2 + pi * k / 6
    star.append((r * cos(t), r * sin(t)))
for k in range(12):
    a, b = star[k], star[(k + 1) % 12]
    emb.face([(0, Y_IN + 0.14, 0), (b[0], Y_IN + 0.14, b[1]), (a[0], Y_IN + 0.14, a[1])],
             [(0.5, 0.5), (0.5 + b[0] / 16, 0.5 + b[1] / 16), (0.5 + a[0] / 16, 0.5 + a[1] / 16)], "h28a024")
ORDER = ["green", "red", "purple", "blue", "yellow", "silver"]
for k, moon in enumerate(ORDER):
    t = -pi / 2 + 2 * pi * k / 6
    mx, mz = E * 0.68 * cos(t), E * 0.68 * sin(t)
    ring_band(emb, 0, 2.6, Y_IN + 0.13, 24, "h28a028", tile=5.2, tint=MOON[moon], glow=0.85, cell=3)
    # ring_band centres at the origin: move this moon's last faces into place
    moved = emb.faces[-24:]
    emb.faces[-24:] = [([(p[0] + mx, p[1], p[2] + mz) for p in pts], uvs, tex, tint, glow) for pts, uvs, tex, tint, glow in moved]
    ring_band(emb, 2.6, 3.1, Y_IN + 0.13, 24, "h28a024", tile=6.0, uv_mode="along", cell=3)
    moved = emb.faces[-24:]
    emb.faces[-24:] = [([(p[0] + mx, p[1], p[2] + mz) for p in pts], uvs, tex, tint, glow) for pts, uvs, tex, tint, glow in moved]
    # a spoke out to the step, between this moon and the next
    ts = t + pi / 6
    r0, r1 = E + 1.0, A_IN / cos(pi / 8) * 0.97
    for (ra, rb) in ((r0, r1),):
        w = 0.35
        px, pz = -sin(ts) * w, cos(ts) * w
        p = [(ra * cos(ts) - px, Y_IN + 0.12, ra * sin(ts) - pz), (rb * cos(ts) - px, Y_IN + 0.12, rb * sin(ts) - pz),
             (rb * cos(ts) + px, Y_IN + 0.12, rb * sin(ts) + pz), (ra * cos(ts) + px, Y_IN + 0.12, ra * sin(ts) + pz)]
        emb.face(p, [(0, 0), ((rb - ra) / 8, 0), ((rb - ra) / 8, 0.1), (0, 0.1)], "h28a024")

# ---------------------------------------------------------------- the walls: an arcade
WALL_TOP = 47.5
Y_SPRING = 24.0
walls = part("walls")
cornice = part("cornice")
o_w = octagon(A_WALL)
# sides by their outward direction: k=0 faces +x+z ... the octagon's side k runs from vertex k
# to k+1, centred at angle pi/8 + pi/8 + 2*pi*k/8 = pi/4 * (k + 1)
SIDE_ANGLE = [pi / 4 * (k + 1) for k in range(8)]


def side_of(angle_deg):
    a = math.radians(angle_deg) % (2 * pi)
    return min(range(8), key=lambda k: abs(((SIDE_ANGLE[k] - a + pi) % (2 * pi)) - pi))


# what each side holds, and the stretch of it (fractions from its first corner) a special
# bay takes: placed where the scripts' triggers ask the player to look
SPECIAL = {}
SPECIAL[side_of(315)] = ("altar", 0.45, 0.80)    # north-east: the altar (trigger 31, -21)
SPECIAL[side_of(0)] = ("dais", None, None)       # east, behind the victors' dais
SPECIAL[side_of(45)] = ("dais_se", None, None)   # south-east
SPECIAL[side_of(90)] = ("green", 0.58, 0.91)     # south: the green brazier (trigger -9, 36)
SPECIAL[side_of(135)] = ("gate", 1 / 3, 2 / 3)   # south-west: the gate (the way out, -27.5, 27.5)
SPECIAL[side_of(180)] = ("silver", 0.07, 0.40)   # west: the silver brazier (trigger -36, 9)
SPECIAL[side_of(225)] = ("font", None, None)     # north-west, behind the moon font
SPECIAL[side_of(270)] = ("north", None, None)    # north


def lerp2(a, b, t): return (a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t)


def arcade(a, b, f0, f1):
    """Arches from fraction f0 to f1 of the side a-b, about 11.5 a bay; a plain wall where
    the stretch is too short for one."""
    L = length((b[0] - a[0], 0, b[1] - a[1])) * (f1 - f0)
    if L < 1e-3:
        return
    n = int(round(L / 11.5))
    p0, p1 = lerp2(a, b, f0), lerp2(a, b, f1)
    if n == 0:
        wall_quad(walls, p0, p1, Y_OUT, WALL_TOP - 6, "h28a001", 16.0)
        return
    for i in range(n):
        arch_wall(walls, lerp2(p0, p1, i / n), lerp2(p0, p1, (i + 1) / n), Y_OUT, Y_SPRING, WALL_TOP - 6, 3.0, "h28a001")


for k in range(8):
    a, b = o_w[k], o_w[(k + 1) % 8]
    kind, f0, f1 = SPECIAL.get(k, ("", None, None))
    if f0 is None:
        arcade(a, b, 0.0, 1.0)
    else:
        arcade(a, b, 0.0, f0)
        arcade(a, b, f1, 1.0)
    # the frieze band and the cornice along the whole side
    for (y0, y1, tex) in ((WALL_TOP - 6, WALL_TOP - 1.5, "h28a027"),):
        L = length((b[0] - a[0], 0, b[1] - a[1]))
        nu = max(1, int(L / 4))
        cornice.quad_grid((b[0], y0, b[1]), (a[0] - b[0], 0, a[1] - b[1]), (0, y1 - y0, 0), nu, 1, tex, (0, 1), (L / 8, 0), (0, -1))
    L = length((b[0] - a[0], 0, b[1] - a[1]))
    cornice.quad_grid((b[0], WALL_TOP - 1.5, b[1]), (a[0] - b[0], 0, a[1] - b[1]), (0, 1.5, 0), max(1, int(L / 4)), 1, "h28a024", (0, 1), (L / 8, 0), (0, -1))
# a pilaster at every corner of the octagon, gold-capped
for k in range(8):
    x, z = o_w[k]
    t = math.atan2(z, x)
    # (on the corner, 2.4 across: it stands no more than 0.8 into the walk's corner)
    box(walls, x, Y_OUT, z, 2.4, WALL_TOP - Y_OUT, 2.4, "ob017203", rot=t, tile=8.0, top=False)
    box(cornice, x, WALL_TOP - 6.8, z, 3.0, 0.8, 3.0, "h28a024", rot=t, tile=4.0)


def middle_bay(kind):
    k = next(s for s, v in SPECIAL.items() if v[0] == kind)
    a, b = o_w[k], o_w[(k + 1) % 8]
    return lerp2(a, b, SPECIAL[k][1]), lerp2(a, b, SPECIAL[k][2])


def niche(P, p, q, depth, y_top, floor_y, back_tex="ob017201"):
    """A deep round-headed recess through the wall between p and q (an alcove)."""
    arch_wall(P, p, q, Y_OUT, Y_SPRING - 4, WALL_TOP - 6, depth, "h28a001", sky=False)
    # its back wall and floor
    w = length((q[0] - p[0], 0, q[1] - p[1])); ux, uz = (q[0] - p[0]) / w, (q[1] - p[1]) / w
    nx, nz = uz, -ux  # outward
    half = w / 2; r = half * 0.72
    c = ((p[0] + q[0]) / 2 + nx * depth, (p[1] + q[1]) / 2 + nz * depth)
    k0 = (c[0] - ux * r, c[1] - uz * r); k1 = (c[0] + ux * r, c[1] + uz * r)
    wall_quad(P, k0, k1, floor_y, Y_SPRING - 4 + r, back_tex, 8.0)
    m0 = ((p[0] + q[0]) / 2 - ux * r, (p[1] + q[1]) / 2 - uz * r); m1 = ((p[0] + q[0]) / 2 + ux * r, (p[1] + q[1]) / 2 + uz * r)
    floor_poly(P, [m0, m1, k1, k0][::-1], floor_y + 0.01, "h28a021", 16.0)
    return c, (nx, nz), (ux, uz)


# ---------------------------------------------------------------- the niches and their fires
fix = part("fittings")


def brazier(P, cx, cz, y0, moon, height=9.0, r=1.4):
    """A bronze brazier: a fluted ivory stem, a gold collar, a bowl and the moon's crystal."""
    cylinder(P, cx, cz, r * 1.3, r * 1.1, y0, y0 + 1.0, 12, "ob017203")
    cylinder(P, cx, cz, r * 0.75, r * 0.6, y0 + 1.0, y0 + height, 8, "ob017203", tile=6.0)
    cylinder(P, cx, cz, r * 0.95, r * 0.95, y0 + height * 0.62, y0 + height * 0.68, 12, "h28a024", cap=False)
    cylinder(P, cx, cz, r * 0.5, r * 1.9, y0 + height, y0 + height + 1.6, 12, "h28a025", tex_cap="h28a025")
    cylinder(P, cx, cz, r * 1.9, r * 2.05, y0 + height + 1.6, y0 + height + 1.9, 12, "h28a024", cap=False)
    crystal(P, cx, y0 + height + 0.9, cz, r * 1.1, r * 4.2, moon)
    FIRES[moon] = (cx, y0 + height + 3.0, cz)


for kind, moon in (("green", "green"), ("silver", "silver")):
    p, q = middle_bay(kind)
    c, nrm, u = niche(fix, p, q, 5.5, WALL_TOP - 6, Y_OUT)
    # the brazier stands in the niche's mouth, a little in
    bx, bz = c[0] - nrm[0] * 3.2, c[1] - nrm[1] * 3.2
    brazier(fix, bx, bz, Y_OUT, moon)

# ---------------------------------------------------------------- the altar's alcove (north-east)
p, q = middle_bay("altar")
# the alcove sits where the trigger (31, -21) faces the wall: slide it along the side
w_dir = norm((q[0] - p[0], 0, q[1] - p[1]))
c, nrm, u = niche(fix, p, q, 7.0, WALL_TOP - 6, Y_OUT)
ax, az = c[0] - nrm[0] * 3.5, c[1] - nrm[1] * 3.5
for k, (rad, h) in enumerate(((5.0, 0.8), (3.8, 1.6), (2.8, 2.4))):
    prism(fix, circle(ax, az, rad, 8, pi / 8), Y_OUT, Y_OUT + h, "ob017203" if k != 1 else "h28a001", "ob017203", tile=8.0)
cylinder(fix, ax, az, 1.0, 0.75, Y_OUT + 2.4, Y_OUT + 8.6, 8, "ob017203", tile=6.0)
cylinder(fix, ax, az, 1.8, 1.8, Y_OUT + 8.6, Y_OUT + 9.4, 8, "h28a024")
crystal(fix, ax, Y_OUT + 10.6, az, 1.6, 5.2, "silver", glow=1.0)
FIRES["altar"] = (ax, Y_OUT + 13.0, az)

# ---------------------------------------------------------------- the gate (south-west)
p, q = middle_bay("gate")
gw = part("gate")
arch_wall(gw, p, q, Y_OUT, Y_SPRING + 2, WALL_TOP - 6, 10.0, "h28a001", sky=True)
# two towers on the collision's notches beside the gate, crowned with the blue and yellow fires
for (tx, tz), moon in (((-34.0, 22.5), "blue"), ((-22.5, 34.0), "yellow")):
    prism(gw, circle(tx, tz, 2.2, 8, pi / 8), Y_OUT, 30.0, "h28a001", "ob017203", tile=8.0)
    prism(gw, circle(tx, tz, 2.7, 8, pi / 8), 30.0, 31.2, "h28a027", "h28a024", tile=6.0, side_uv="band")
    brazier(gw, tx, tz, 31.2, moon, height=2.5, r=1.6)

# ---------------------------------------------------------------- the moon font (north-west)
font = part("font")
# the dais fills what the collision leaves out of the corner: from the north wall's
# (-16.9, -40.7) along the walk's edge to the west wall's (-40.7, -16.9), stepped up
edge = [(-16.0, -41.6), (-14.8, -33.6), (-14.4, -29.0), (-29.0, -14.4), (-33.6, -14.8), (-41.6, -16.0)]
fc = (-28.5, -28.5)  # the basin's centre
def inset(pts, d, c):
    return [(x + (c[0] - x) * d / max(1e-6, length((c[0] - x, 0, c[1] - z))), z + (c[1] - z) * d / max(1e-6, length((c[0] - x, 0, c[1] - z)))) for x, z in pts]
poly = edge + [o_w[4], o_w[5]]
prism(font, inset(poly, 0.6, fc), Y_OUT, Y_OUT + 1.2, "h28a027", "ob017203", tile=8.0, side_uv="band")
prism(font, inset(poly, 3.0, fc), Y_OUT + 1.2, Y_OUT + 2.4, "ob017203", "h28a021", tile=8.0)
# the basin: an octagonal kerb, the water, a crescent moon rising from it
prism(font, circle(fc[0], fc[1], 7.0, 16, 0), Y_OUT + 2.4, Y_OUT + 4.4, "ob017203", "ob017203", tile=8.0, top=False)
ring_band(font, 5.8, 7.0, Y_OUT + 4.4, 16, "h28a024", tile=8.0, uv_mode="along", cell=2)
moved = font.faces[-16:]
font.faces[-16:] = [([(pp[0] + fc[0], pp[1], pp[2] + fc[1]) for pp in pts], uvs, tex, tint, glow) for pts, uvs, tex, tint, glow in moved]
water = circle(fc[0], fc[1], 5.85, 16, 0)
floor_poly(font, water, Y_OUT + 3.9, "ob017202", tile=6.0, tint=(0.8, 0.95, 1.0), glow=0.6, cell=3)
# the crescent: two arcs of the same circle's thickness, standing upright, facing the room
cr_c = (fc[0] - 1.0, Y_OUT + 13.0, fc[1] - 1.0); R1, R2 = 6.0, 4.2
facing = norm((1, 0, 1))  # towards the room
side = norm(cross(facing, (0, 1, 0)))
pts_o, pts_i = [], []
for k in range(15):
    t = -pi * 0.85 + 1.7 * pi * k / 14
    o = add(cr_c, add(mul(side, R1 * cos(t + pi / 2)), (0, R1 * sin(t + pi / 2), 0)))
    i_ = add(cr_c, add(mul(side, R2 * cos(t + pi / 2) - 1.4), (0, R2 * sin(t + pi / 2), 0)))
    pts_o.append(o); pts_i.append(i_)
for k in range(14):
    for off, sgn in ((0.5, 1), (-0.5, -1)):
        f = mul(facing, off)
        a0, a1, b0, b1 = add(pts_o[k], f), add(pts_o[k + 1], f), add(pts_i[k], f), add(pts_i[k + 1], f)
        font.face([a0, a1, b1, b0] if sgn > 0 else [a1, a0, b0, b1], [(k / 14, 0), ((k + 1) / 14, 0), ((k + 1) / 14, 1), (k / 14, 1)], "h28a024")
    for pa, pb in ((pts_o[k], pts_o[k + 1]), (pts_i[k + 1], pts_i[k])):
        font.face([add(pa, mul(facing, 0.5)), add(pb, mul(facing, 0.5)), add(pb, mul(facing, -0.5)), add(pa, mul(facing, -0.5))],
                  [(0, 0), (1, 0), (1, 0.1), (0, 0.1)], "h28a024")
cylinder(font, fc[0], fc[1], 0.7, 0.5, Y_OUT + 3.9, cr_c[1] - R1 * 0.3, 8, "h28a024", cap=False)
FIRES["font"] = (fc[0], Y_OUT + 8.0, fc[1])

# ---------------------------------------------------------------- the victors' dais (east)
dais = part("dais")
# its front follows the walk's edge, 1.2 in from it; the back is the east walls
front = [(26.4, 32.4), (23.2, 28.4), (22.2, 24.0), (21.6, 19.8), (21.8, 12.4), (23.0, 8.6), (24.8, 5.8),
         (29.6, 0.6), (32.4, -1.0), (36.0, -3.0), (41.8, -3.6)]
outline = front[:-1] + [(41.6, -3.6), o_w[0]]
prism(dais, outline, Y_OUT, Y_OUT + 2.0, "h28a027", "ob017203", tile=8.0, side_uv="band")
# a second, smaller step
dc = (36.0, 16.0)
prism(dais, inset(outline, 3.0, dc), Y_OUT + 2.0, Y_OUT + 4.0, "ob017203", "h28a021", tile=8.0)
prism(dais, inset(outline, 6.0, dc), Y_OUT + 4.0, Y_OUT + 6.0, "h28a027", "ob017203", tile=8.0, side_uv="band")
# the stele of the four trials on the dais by the tablet's trigger (21, 23), facing the room
sx, sz = 31.0, 24.5
fn = norm((-sx, 0, -sz)); fx_, fz_ = fn[0], fn[2]       # its face's normal
ax_, az_ = -fz_, fx_                                     # across its face
rot = math.atan2(az_, ax_)
box(dais, sx, Y_OUT + 6.0, sz, 13.0, 1.4, 2.6, "h28a024", rot=rot, tile=4.0)
box(dais, sx, Y_OUT + 7.4, sz, 11.6, 22.0, 1.6, "ob017203", rot=rot, tile=8.0)
fc_ = (sx + fx_ * 0.85, sz + fz_ * 0.85)
a0 = (fc_[0] - ax_ * 5.2, fc_[1] - az_ * 5.2); a1 = (fc_[0] + ax_ * 5.2, fc_[1] + az_ * 5.2)
fy0, fy1 = Y_OUT + 9.0, Y_OUT + 27.6
dais.face([(a0[0], fy0, a0[1]), (a1[0], fy0, a1[1]), (a1[0], fy1, a1[1]), (a0[0], fy1, a0[1])],
          [(0, 1), (1, 1), (1, 0), (0, 0)], "h28a000", glow=0.25)
# its cap, crowned with a moon crystal
box(dais, sx, Y_OUT + 29.4, sz, 12.8, 1.2, 2.4, "h28a024", rot=rot, tile=4.0)
crystal(dais, sx, Y_OUT + 30.6, sz, 1.3, 4.5, "blue", glow=0.9)
# the two moon pillars on the collision's posts before the dais (red and purple fires)
for (px, pz), moon in (((16.4, 22.5), "red"), ((18.8, 5.8), "purple")):
    brazier(dais, px, pz, Y_OUT, moon, height=10.0, r=1.5)

# banners: one per arcade side without a special bay in the middle, on the middle bay's piers
banners = part("banners")
BANNER_MOONS = {"north": "red", "dais": "yellow", "dais_se": "purple", "font": "green"}
for k in range(8):
    kind = SPECIAL.get(k, ("",))[0]
    if kind not in BANNER_MOONS:
        continue
    a, b = o_w[k], o_w[(k + 1) % 8]
    for t, moon in ((1 / 3, BANNER_MOONS[kind]), (2 / 3, BANNER_MOONS[kind])):
        x, z = lerp2(a, b, t)
        ux, uz = norm((b[0] - a[0], 0, b[1] - a[1]))[0], norm((b[0] - a[0], 0, b[1] - a[1]))[2]
        inx, inz = -uz, ux  # into the room (the wall runs counter-clockwise)
        cx, cz = x + inx * 0.6 * -1, z + inz * 0.6 * -1
        # the banner hangs flat before the pier, 3 wide, from under the frieze
        w, top, bottom = 3.2, WALL_TOP - 7.5, WALL_TOP - 25.0
        p0 = (x - ux * w / 2 - inx * 0.9, top, z - uz * w / 2 - inz * 0.9)
        p1 = (x + ux * w / 2 - inx * 0.9, top, z + uz * w / 2 - inz * 0.9)
        p2 = (p1[0], bottom, p1[2]); p3 = (p0[0], bottom, p0[2])
        tip = ((p2[0] + p3[0]) / 2, bottom - 2.2, (p2[2] + p3[2]) / 2)
        banners.quad_grid(p3, sub(p2, p3), sub(p0, p3), 1, 4, "h28a026", (0, 0.85), (1, 0), (0, -0.85), MOON[moon])
        banners.face([p3, tip, p2], [(0, 0.85), (0.5, 1.0), (1, 0.85)], "h28a026", MOON[moon])
        box(banners, (p0[0] + p1[0]) / 2, top, (p0[2] + p1[2]) / 2, w + 1.2, 0.5, 0.5, "h28a024", rot=math.atan2(uz, ux), tile=4.0)

# ---------------------------------------------------------------- the light
LIGHTS = [(pos, MOON[m] if m in MOON else (0.8, 0.88, 1.0), 20.0 if m in MOON else 16.0) for m, pos in FIRES.items()]


def light_at(p, n, tint, glow):
    """The vertex colour: moonlight from above, a soft fall-off to the floor, the fires."""
    if glow >= 1.0:
        return tuple(min(1.0, c) for c in tint)
    if n[1] < -0.5:
        n = mul(n, -1)  # floors and caps face up whichever way they were wound
    up = max(0.0, n[1])
    key = norm((-0.35, 1.0, 0.45))
    direct = abs(dot(n, key)) if abs(n[1]) < 0.5 else max(0.0, dot(n, key))
    base = 0.55 + 0.25 * direct + 0.1 * up
    # walls darken towards their foot and the tops of tall walls catch more of the sky
    if abs(n[1]) < 0.5:
        base *= 0.78 + 0.22 * min(1.0, max(0.0, (p[1] - Y_OUT) / 18.0))
    r = g = b = base
    for pos, col, reach in LIGHTS:
        d = sub(pos, p); dist = length(d)
        if dist > reach * 2.2:
            continue
        facing = max(0.15, abs(dot(n, norm(d))) if abs(n[1]) < 0.5 else dot(n, norm(d)))
        f = facing * max(0.0, 1 - dist / (reach * 2.2)) ** 2 * 0.65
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
        # drop corners that repeat (a fan's centre twice), keeping their order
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
        # the face's normal, in game coordinates (towards the room for the walls)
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


objs = [build_object(P) for P in PARTS.values()]
for o in objs:
    print(o.name, len(o.data.vertices), "vertices", len(o.data.polygons), "faces")

# the exporter keeps the corners' colours apart where they differ (per-loop colours)
bpy.ops.object.select_all(action="DESELECT")
for o in objs:
    o.select_set(True)
bpy.ops.export_scene.gltf(filepath=OUT, export_format="GLB", use_selection=True, export_extras=False,
                          export_yup=True, export_apply=True, export_vertex_color="ACTIVE",
                          export_all_vertex_colors=False, export_normals=True, export_texcoords=True,
                          export_materials="EXPORT", export_image_format="AUTO")
print("exported", OUT)

if PREVIEW:
    # a quick look from the field camera's height
    cd = bpy.data.cameras.new("cam"); cd.lens = 16; cd.clip_end = 5000
    cam = bpy.data.objects.new("cam", cd); COLL.objects.link(cam); sc.camera = cam
    def look(loc, at):
        cam.location = (loc[0], -loc[2], loc[1])
        cam.rotation_euler = (Vector((at[0], -at[2], at[1])) - cam.location).to_track_quat("-Z", "Y").to_euler()
    try:
        sc.render.engine = "BLENDER_EEVEE"
    except TypeError:
        sc.render.engine = "BLENDER_EEVEE_NEXT"
    sc.render.resolution_x, sc.render.resolution_y = 1280, 720
    sc.view_settings.view_transform = "Standard"
    w = bpy.data.worlds.new("w"); sc.world = w
    for name, loc, at in (("south", (8, 40, 34), (-2, 4, -14)), ("north", (-6, 40, -32), (4, 4, 14)),
                          ("west", (-30, 36, 6), (18, 4, 0)), ("top", (0.01, 160, 0.0), (0, 0, 0))):
        look(loc, at)
        sc.render.filepath = PREVIEW.replace(".png", "_" + name + ".png")
        bpy.ops.render.render(write_still=True)
