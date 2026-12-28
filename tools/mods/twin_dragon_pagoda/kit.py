"""The pagoda's building kit: rooms put together in Blender out of walls, beams, columns and
lamps, and saved as an ordinary .blend to go on with by hand (gate_hall.py uses it).
`models.py room` makes the game's file of it (docs/modding/rooms.md).

Everything is in the game's coordinates: x east, y up, z south, one unit one of the game's.
Mesh turns them into Blender's (x, -z, y). A picture's u runs to the right and its v up.
"""

import math
import os

import bpy
from mathutils import Matrix, Vector

# For each way of looking: which way is right.
RIGHT = {"n": (1, 0, 0), "s": (-1, 0, 0), "e": (0, 0, 1), "w": (0, 0, -1)}
UP = (0, 1, 0)
WHITE = (1.0, 1.0, 1.0)


def add(a, b):
    return tuple(x + y for x, y in zip(a, b))


def sub(a, b):
    return tuple(x - y for x, y in zip(a, b))


def mul(a, s):
    return tuple(x * s for x in a)


def dot(a, b):
    return sum(x * y for x, y in zip(a, b))


def cross(a, b):
    return a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]


def unit(a):
    return mul(a, 1.0 / (math.sqrt(dot(a, a)) or 1.0))


def cuts(low, high, step, also=()):
    """Places from low to high no more than `step` apart, those in `also` among them."""
    fixed = sorted({low, high, *(v for v in also if low < v < high)})
    out = [fixed[0]]
    for a, b in zip(fixed, fixed[1:]):
        n = max(1, math.ceil((b - a) / step - 1e-6))
        out += [a + (b - a) * k / n for k in range(1, n + 1)]
    return out


def cut(corners, side):
    """The part of a convex polygon inside a side, (a, b, c) for a * x + b * z <= c, or None."""
    a, b, c = side
    out = []
    for p, q in zip(corners, [*corners[1:], corners[0]]):
        off, after = a * p[0] + b * p[1] - c, a * q[0] + b * q[1] - c
        if off <= 1e-6:
            out.append(p)
        if (off < -1e-6 and after > 1e-6) or (off > 1e-6 and after < -1e-6):
            t = off / (off - after)
            out.append((p[0] + (q[0] - p[0]) * t, p[1] + (q[1] - p[1]) * t))
    area = sum(p[0] * q[1] - q[0] * p[1] for p, q in zip(out, [*out[1:], *out[:1]]))
    return out if abs(area) > 1e-3 else None


def parted(corners, sides):
    """What of a convex polygon lies inside all the sides (or None), and the pieces that do not."""
    outside = []
    for side in sides:
        a, b, c = side
        beyond = cut(corners, (-a, -b, -c))
        if beyond:
            outside.append(beyond)
        corners = cut(corners, side)
        if not corners:
            return None, outside
    return corners, outside


class Mesh:
    """The faces of one object of the scene."""

    def __init__(self, room, name):
        self.room = room
        self.name = name
        self.places = {}            # rounded place -> index
        self.points = []
        self.faces = []             # (vertex numbers, uvs, material, tints, smooth)
        self.shadow = True          # whether it stands in the light of the lamps
        self.air = False            # whether it is only light in the air, for eyes and not for light
        self.says = {}              # custom properties, for the builder
        self.at = None              # where a thing that turns stands: its points are from there
        self.matrix = Matrix.Identity(4)

    def placed(self, at=(0, 0, 0), yaw=0.0, pitch=0.0, roll=0.0, scale=1.0):
        """`with mesh.placed(...)`: what is drawn inside stands at `at`, turned (degrees;
        yaw 90 turns what faces south, +z, to face east) and scaled."""
        return _Placed(self, Matrix.Translation(at) @ Matrix.Rotation(math.radians(yaw), 4, "Y")
                       @ Matrix.Rotation(math.radians(pitch), 4, "X") @ Matrix.Rotation(math.radians(roll), 4, "Z")
                       @ Matrix.Scale(scale, 4))

    def face(self, points, uvs, material, tint=WHITE, smooth=False):
        """A face, its corners anticlockwise as its front is seen. `tint` is one colour, or a
        list of one a corner."""
        numbers, kept, tints = [], [], []
        for p, uv, colour in zip(points, uvs or [(0.0, 0.0)] * len(points),
                                 tint if isinstance(tint, list) else [tint] * len(points)):
            p = self.matrix @ Vector(p)
            key = tuple(round(c, 3) for c in p)
            if key not in self.places:
                self.places[key] = len(self.points)
                self.points.append((p.x, -p.z, p.y))
            if self.places[key] not in numbers:
                numbers.append(self.places[key])
                kept.append(uv)
                tints.append(colour)
        if len(numbers) > 2:
            self.faces.append((numbers, kept, material, tints, smooth))

    # --- flat things ---

    def sheet(self, at, a, b, along, up, material, tile=16.0, whole=None, skip=None, tint=WHITE, turn=False):
        """A flat sheet from `at` along the unit vectors a and b, seen from a x b, cut at the
        distances `along` and `up`. Its picture repeats every `tile` units of the room, turned
        a quarter with `turn`; or lies on it once, over (u0, v0, u1, v1) = `whole`. `skip(i, j)`
        says which pieces to leave out."""
        width, height = along[-1] - along[0], up[-1] - up[0]

        def uv(s, t):
            if whole is not None:
                u0, v0, u1, v1 = whole
                return u0 + (u1 - u0) * (s - along[0]) / width, v0 + (v1 - v0) * (t - up[0]) / height
            u, v = (dot(at, a) + s) / tile, (dot(at, b) + t) / tile
            return (v, u) if turn else (u, v)

        for i, (s0, s1) in enumerate(zip(along, along[1:])):
            for j, (t0, t1) in enumerate(zip(up, up[1:])):
                if skip is not None and skip(i, j):
                    continue
                corners = ((s0, t0), (s1, t0), (s1, t1), (s0, t1))
                self.face([add(at, add(mul(a, s), mul(b, t))) for s, t in corners], [uv(s, t) for s, t in corners],
                          material, tint)

    def wall(self, looking, at, low, high, y0, y1, material, step=8.0, also=(), rows=(), holes=(), **kw):
        """An upright wall as somebody looking that way ("n", "s", "e" or "w") sees it, at
        z = `at` ("n", "s") or x = `at`, from `low` to `high` along the other axis. `holes`
        are (low, high, y0, y1) openings in it."""
        right = RIGHT[looking]
        axis = 0 if right[0] else 2
        way = right[axis]
        places = cuts(low, high, step, [*also, *(v for h in holes for v in h[:2])])
        levels = cuts(y0, y1, step, [*rows, *(v for h in holes for v in h[2:])])
        begin = low if way > 0 else high
        along = sorted((v - begin) * way for v in places)
        origin = (begin, 0, at) if axis == 0 else (at, 0, begin)

        def skip(i, j):
            place, level = begin + way * (along[i] + along[i + 1]) / 2, (levels[j] + levels[j + 1]) / 2
            return any(h[0] < place < h[1] and h[2] < level < h[3] for h in holes)

        self.sheet(origin, right, UP, along, levels, material, skip=skip, **kw)

    def floor(self, y, x0, x1, z0, z1, material, step=8.0, xs=(), zs=(), holes=(), under=False, **kw):
        """A level floor (or, `under`, a ceiling), with (x0, x1, z0, z1) holes left in it."""
        columns = cuts(x0, x1, step, [*xs, *(v for h in holes for v in h[:2])])
        rows = cuts(z0, z1, step, [*zs, *(v for h in holes for v in h[2:])])
        if not under:
            rows = rows[::-1]

        def skip(i, j):
            x, z = (columns[i] + columns[i + 1]) / 2, (rows[j] + rows[j + 1]) / 2
            return any(h[0] < x < h[1] and h[2] < z < h[3] for h in holes)

        way = 1 if under else -1
        self.sheet((0, y, 0), (1, 0, 0), (0, 0, way), columns, [r * way for r in rows], material, skip=skip, **kw)

    def box(self, x0, x1, y0, y1, z0, z1, material, tile=16.0, faces="nsewtb", step=16.0, grain=True, **kw):
        """A box, of which the sides that face north, south, east, west, up (t) and down (b)
        are drawn. With `grain` its picture's v runs along its longest side."""
        size = (x1 - x0, y1 - y0, z1 - z0)
        longest = size.index(max(size)) if grain else 1
        for side, at, low, high in (("s", z0, x0, x1), ("n", z1, x0, x1), ("w", x1, z0, z1), ("e", x0, z0, z1)):
            if {"s": "n", "n": "s", "w": "e", "e": "w"}[side] in faces:
                axis = 0 if side in "ns" else 2
                self.wall(side, at, low, high, y0, y1, material, step=step, tile=tile, turn=longest == axis, **kw)
        if "t" in faces:
            self.floor(y1, x0, x1, z0, z1, material, step=step, tile=tile, turn=longest == 0, **kw)
        if "b" in faces:
            self.floor(y0, x0, x1, z0, z1, material, step=step, tile=tile, turn=longest == 0, under=True, **kw)

    def roundel(self, r, sides, material, tint=WHITE, rings=1):
        """A disc that faces +z with the whole picture on it, its top at +y."""
        def at(q, k):
            t = 2 * math.pi * k / sides
            return ((q * math.cos(t), q * math.sin(t), 0.0),
                    (0.5 + q / r * 0.5 * math.cos(t), 0.5 + q / r * 0.5 * math.sin(t)))

        for ring in range(rings):
            near, far = r * ring / rings, r * (ring + 1) / rings
            for k in range(sides):
                corners = [at(near, k), at(far, k), at(far, k + 1), at(near, k + 1)]
                self.face([p for p, _ in corners], [uv for _, uv in corners], material, tint)

    def round_hole(self, x0, x1, y0, y1, r, sides, material, tile=16.0, shift=(0.0, 0.0), tint=WHITE):
        """The sheet from (x0, y0) to (x1, y1) that faces +z, with a round hole about 0, 0.
        `shift` moves its picture, to meet what lies next to it."""
        angles = {2 * math.pi * k / sides for k in range(sides)}
        angles |= {math.atan2(y, x) % (2 * math.pi) for x in (x0, x1) for y in (y0, y1)}
        angles = sorted(angles)
        angles = [t for t, after in zip(angles, [*angles[1:], angles[0] + 2 * math.pi]) if after - t > 1e-4]

        def rim(t):
            c, s = math.cos(t), math.sin(t)
            out = min((x1 if c > 0 else x0) / c if abs(c) > 1e-9 else math.inf,
                      (y1 if s > 0 else y0) / s if abs(s) > 1e-9 else math.inf)
            return c * out, s * out

        for t0, t1 in zip(angles, angles[1:] + angles[:1]):
            corners = [(r * math.cos(t0), r * math.sin(t0)), rim(t0), rim(t1), (r * math.cos(t1), r * math.sin(t1))]
            self.face([(x, y, 0.0) for x, y in corners],
                      [(x / tile + shift[0], y / tile + shift[1]) for x, y in corners],
                      material, tint)

    # --- round things ---

    def lathe(self, profile, sides, material, around=1.0, tile=16.0, whole=False, tint=WHITE, smooth=True, turn=0.0):
        """A shape turned about the y axis: `profile` is (radius, y) from the bottom up. The
        picture goes `around` times round it; up, once with `whole`, else once a `tile`."""
        run = [0.0]
        for (r0, y0), (r1, y1) in zip(profile, profile[1:]):
            run.append(run[-1] + math.hypot(r1 - r0, y1 - y0))
        level = [v / (run[-1] if whole else tile) for v in run]
        turn = math.radians(turn)

        def at(k, j):
            t = turn + 2 * math.pi * k / sides
            r, y = profile[j]
            return (r * math.sin(t), y, r * math.cos(t)), (around * k / sides, level[j])

        for j in range(len(profile) - 1):
            for k in range(sides):
                corners = [at(k, j), at(k + 1, j), at(k + 1, j + 1), at(k, j + 1)]
                self.face([p for p, _ in corners], [uv for _, uv in corners], material, tint, smooth)

    def tube(self, path, radii, sides, material, around=1.0, tile=16.0, tint=WHITE, outward=None, flat=1.0):
        """A tube along a path, its radius at each point given, closed where that is 0.
        `outward(i)` says which way the first line of its picture looks. Returns, for each
        point, (place, way on, outward, sideways)."""
        frames, last = [], None
        for i, p in enumerate(path):
            on = unit(sub(path[min(i + 1, len(path) - 1)], path[max(i - 1, 0)]))
            out = outward(i) if outward else last or (UP if abs(on[1]) < 0.9 else (1, 0, 0))
            out = unit(sub(out, mul(on, dot(out, on))))
            last = out
            frames.append((p, on, out, cross(on, out)))
        run = [0.0]
        for p, q in zip(path, path[1:]):
            run.append(run[-1] + math.dist(p, q))

        def at(i, k):
            t = 2 * math.pi * k / sides
            p, _, out, side = frames[i]
            r = radii[i]
            return add(p, add(mul(out, r * math.cos(t)),
                              mul(side, r * flat * math.sin(t)))), (around * k / sides, run[i] / tile)

        for i in range(len(path) - 1):
            for k in range(sides):
                corners = [at(i, k), at(i, k + 1), at(i + 1, k + 1), at(i + 1, k)]
                self.face([p for p, _ in corners], [uv for _, uv in corners], material, tint, True)
        return frames

    # --- into Blender ---

    def link(self):
        if not self.faces:
            return None
        me = bpy.data.meshes.new(self.name)
        me.from_pydata(self.points, [], [f[0] for f in self.faces])
        materials = sorted({f[2] for f in self.faces})
        for m in materials:
            me.materials.append(self.room.material(m))
        uv = me.uv_layers.new(name="UV")
        paint = me.color_attributes.new("Tint", "FLOAT_COLOR", "CORNER")
        corner = 0
        for polygon, (_, uvs, material, tints, smooth) in zip(me.polygons, self.faces):
            polygon.material_index = materials.index(material)
            polygon.use_smooth = smooth
            for at, tint in zip(uvs, tints):
                uv.data[corner].uv = at
                paint.data[corner].color = (*tint, 1.0)
                corner += 1
        me.color_attributes.active_color = paint
        me.update()
        ob = bpy.data.objects.new(self.name, me)
        if self.at is not None:
            ob.location = (self.at[0], -self.at[2], self.at[1])
        ob.visible_shadow = self.shadow and not self.air
        if self.air:
            ob.visible_diffuse = ob.visible_glossy = ob.visible_transmission = False
        for name, value in self.says.items():
            ob[name] = value
        self.room.look.objects.link(ob)
        return ob


class _Placed:
    def __init__(self, mesh, matrix):
        self.mesh = mesh
        self.matrix = matrix

    def __enter__(self):
        self.before = self.mesh.matrix
        self.mesh.matrix = self.before @ self.matrix
        return self.mesh

    def __exit__(self, *_):
        self.mesh.matrix = self.before


class Room:
    """A new scene. `pictures` is the folder its pictures are in; `kinds` gives a material a
    picture and how it looks: {name: (picture or a colour, how much light it gives or None)},
    with "additive" third for one that is added to what is behind it, and "cut" for a picture
    with holes, where its alpha is under a half."""

    def __init__(self, pictures, kinds):
        bpy.ops.wm.read_factory_settings(use_empty=True)
        self.pictures = pictures
        self.kinds = kinds
        self.meshes = {}
        self.zone = None                    # the encounter zone of the floor (encounters.py)
        self.under = []                     # floors that belong to a mesh of their own, and its name
        self.scene = bpy.context.scene
        self.look, self.lamps, self.plan = (self._collection(n) for n in ("Look", "Lamps", "Walking and touching"))
        self.scene.view_settings.view_transform = "Standard"
        self.scene.world = bpy.data.worlds.new("Dark")

    def _collection(self, name):
        made = bpy.data.collections.new(name)
        self.scene.collection.children.link(made)
        return made

    def mesh(self, name):
        if name not in self.meshes:
            self.meshes[name] = Mesh(self, name)
        return self.meshes[name]

    def material(self, name):
        found = bpy.data.materials.get(name)
        if found:
            return found
        picture, glow, *added = self.kinds[name]
        m = bpy.data.materials.new(name)
        if not m.node_tree:
            m.use_nodes = True
        nodes, links = m.node_tree.nodes, m.node_tree.links
        nodes.clear()
        out = nodes.new("ShaderNodeOutputMaterial")
        body = nodes.new("ShaderNodeBsdfPrincipled")
        body.inputs["Roughness"].default_value = 1.0
        body.inputs["Specular IOR Level"].default_value = 0.0
        links.new(body.outputs[0], out.inputs["Surface"])
        colour = "Base Color" if glow is None else "Emission Color"
        if isinstance(picture, str):
            image = nodes.new("ShaderNodeTexImage")
            image.image = bpy.data.images.load(os.path.join(self.pictures, picture + ".png"), check_existing=True)
            tint = nodes.new("ShaderNodeVertexColor")
            tint.layer_name = "Tint"
            both = nodes.new("ShaderNodeMix")
            both.data_type, both.blend_type = "RGBA", "MULTIPLY"
            both.inputs["Factor"].default_value = 1.0
            colours = [s for s in both.inputs if s.type == "RGBA"]
            links.new(image.outputs["Color"], colours[0])
            links.new(tint.outputs["Color"], colours[1])
            links.new(next(s for s in both.outputs if s.type == "RGBA"), body.inputs[colour])
        else:
            body.inputs[colour].default_value = (*picture, 1.0)
        if glow is not None:
            body.inputs["Base Color"].default_value = (0.0, 0.0, 0.0, 1.0)
            body.inputs["Emission Strength"].default_value = glow
        if added == ["cut"]:
            hole = nodes.new("ShaderNodeMath")
            hole.operation = "GREATER_THAN"
            hole.inputs[1].default_value = 0.5
            links.new(image.outputs["Alpha"], hole.inputs[0])
            links.new(hole.outputs[0], body.inputs["Alpha"])
        elif added:
            m["effect_blend"] = added[0]        # for the builder; and Blender shows it so
            both, clear = nodes.new("ShaderNodeAddShader"), nodes.new("ShaderNodeBsdfTransparent")
            links.new(body.outputs[0], both.inputs[0])
            links.new(clear.outputs[0], both.inputs[1])
            links.new(both.outputs[0], out.inputs["Surface"])
        return m

    # --- lamps ---

    def lamp(self, name, at, watts, colour, size=1.0, shadow=True):
        light = bpy.data.lights.new(name, "POINT")
        light.energy, light.color, light.shadow_soft_size, light.use_shadow = watts, colour, size, shadow
        return self._stand(self.lamps, name, light, at)

    def panel(self, name, at, toward, width, height, watts, colour):
        """A lit panel at `at` that shines toward a place, as a window does."""
        light = bpy.data.lights.new(name, "AREA")
        light.energy, light.color, light.shape, light.size, light.size_y = watts, colour, "RECTANGLE", width, height
        return self._turn(self._stand(self.lamps, name, light, at), sub(toward, at))

    def sun(self, name, at, toward, strength, colour, wide=1.0):
        """The sun's or the moon's light, the way from `at` to `toward`; `wide` is how many
        degrees of the sky it takes, which makes its shadows soft."""
        light = bpy.data.lights.new(name, "SUN")
        light.energy, light.color, light.angle = strength, colour, math.radians(wide)
        return self._turn(self._stand(self.lamps, name, light, at), sub(toward, at))

    def light(self, at, way, ambient):
        """What lights the fighters on a battle's stage: an arrow the way it falls."""
        ob = self._turn(self._stand(self.lamps, "light", None, at), way, "Z")
        ob.empty_display_type, ob.empty_display_size = "SINGLE_ARROW", 20.0
        ob["ambient"] = ambient

    def camera(self, name, at, toward):
        view = bpy.data.cameras.new(name)
        view.sensor_fit, view.angle_y, view.clip_end = "VERTICAL", math.radians(47.0), 2000.0
        return self._turn(self._stand(self.lamps, name, view, at), sub(toward, at))

    @staticmethod
    def _turn(ob, way, front="-Z"):
        ob.rotation_euler = Vector((way[0], -way[2], way[1])).to_track_quat(front, "Y").to_euler()
        return ob

    @staticmethod
    def _stand(collection, name, data, at):
        ob = bpy.data.objects.new(name, data)
        ob.location = (at[0], -at[2], at[1])
        collection.objects.link(ob)
        return ob

    # --- what the player does there ---

    def walk(self, rooms, solid=(), step=16.0, keep=(), under=None):
        """The floor to walk on. `rooms` are (x0, x1, z0, z1, height), or for a ramp
        (x0, x1, z0, z1, (height at x0 or z0, at x1 or z1), "x" or "z"); where they lie over
        each other the first counts. `solid` are (x0, x1, z0, z1) that columns and the like
        stand on: floor that bars the player and lets the camera pass over it. Those of `rooms`
        in `keep` are never barred, like a bridge over a pool that is. `under` names a mesh whose
        own floor this is (its `says` has the kind `ground` and a key): a script can take it away
        (collision_select_entry, docs/modding/rooms.md)."""
        xs = cuts(min(r[0] for r in rooms), max(r[1] for r in rooms), step,
                  [v for r in [*rooms, *solid] for v in r[:2]])
        zs = cuts(min(r[2] for r in rooms), max(r[3] for r in rooms), step,
                  [v for r in [*rooms, *solid] for v in r[2:4]])
        faces, barred = [], []

        def height(r, x, z):
            if len(r) == 5:
                return r[4]
            low, high, at = (r[0], r[1], x) if r[5] == "x" else (r[2], r[3], z)
            return r[4][0] + (r[4][1] - r[4][0]) * (at - low) / (high - low)

        for x0, x1 in zip(xs, xs[1:]):
            for z0, z1 in zip(zs, zs[1:]):
                x, z = (x0 + x1) / 2, (z0 + z1) / 2
                r = next((r for r in rooms if r[0] < x < r[1] and r[2] < z < r[3]), None)
                if r is None:
                    continue
                faces.append([(px, height(r, px, pz), pz) for px, pz in ((x0, z1), (x1, z1), (x1, z0), (x0, z0))])
                barred.append(r not in keep and any(s[0] < x < s[1] and s[2] < z < s[3] for s in solid))
        self.ground(faces, barred, under)

    def shape(self, parts, whole, solid=(), step=8.0, places=()):
        """A level floor to walk on with slanting sides. `parts` are (sides, barred): the area inside all of
        its sides, each (a, b, c) for a * x + b * z <= c, and whether it bars the player; where they lie over
        each other the first counts. `whole` is (x0, x1, z0, z1), round them all; `solid` as in walk(), and
        `places` are more x to cut at. The edges are straight lines, not the steps walk() would make: the
        game looks where the line to the camera meets the line an edge of the floor lies on, however far that
        edge is, and would draw the camera up to the player (docs/modding/rooms.md)."""
        xs = cuts(whole[0], whole[1], step, [*places, *(v for s in solid for v in s[:2])])
        zs = cuts(whole[2], whole[3], step, [v for s in solid for v in s[2:]])
        faces, barred = [], []
        for x0, x1 in zip(xs, xs[1:]):
            for z0, z1 in zip(zs, zs[1:]):
                x, z = (x0 + x1) / 2, (z0 + z1) / 2
                stands = any(s[0] < x < s[1] and s[2] < z < s[3] for s in solid)
                left = [[(x0, z1), (x1, z1), (x1, z0), (x0, z0)]]
                for sides, bars in parts:
                    rest = []
                    for piece in left:
                        inside, outside = parted(piece, sides)
                        rest += outside
                        if inside:
                            faces.append([(a, 0.0, b) for a, b in inside])
                            barred.append(bars or stands)
                    left = rest
        self.ground(faces, barred)

    def ground(self, corners, barred, under=None):
        """The floor to walk on, face by face: the corners of each, anticlockwise from above, and
        whether it bars the player. `under` as in walk()."""
        points, places, faces = [], {}, []
        for face in corners:
            faces.append([])
            for x, y, z in face:
                p = (x, -z, y)
                faces[-1].append(places.setdefault(p, len(points)))
                if faces[-1][-1] == len(points):
                    points.append(p)
        me = bpy.data.meshes.new("walk")
        me.from_pydata(points, [], faces)
        free = f"zone{self.zone}" if self.zone else "floor"
        for name, colour in ((free, (0.2, 0.8, 0.4)), ("wall", (0.9, 0.2, 0.15))):
            m = bpy.data.materials.new(name)
            m.diffuse_color = (*colour, 1.0)
            me.materials.append(m)
        me.polygons.foreach_set("material_index", [int(b) for b in barred])
        me.update()
        ob = bpy.data.objects.new("walk", me)
        ob.hide_render = True
        ob.show_wire = True
        self.plan.objects.link(ob)
        if under is not None:
            self.under.append((ob, under))

    def touch(self, key, x0, x1, y0, y1, z0, z1):
        """A box the player can press A at, for the script's entry of that key."""
        points = [(x, -z, y) for x in (x0, x1) for y in (y0, y1) for z in (z0, z1)]
        me = bpy.data.meshes.new(f"touch.{key}")
        me.from_pydata(points, [], [(0, 1, 3, 2), (4, 6, 7, 5), (0, 4, 5, 1), (2, 3, 7, 6), (0, 2, 6, 4),
                                    (1, 5, 7, 3)])
        ob = bpy.data.objects.new(f"touch.{key}", me)
        ob.display_type = "WIRE"
        ob.hide_render = True
        self.plan.objects.link(ob)

    def start(self, x, y, z, heading):
        ob = self._stand(self.plan, "start", None, (x, y, z))
        ob.empty_display_type, ob.empty_display_size = "SINGLE_ARROW", 8.0
        ob.rotation_euler = (0.0, 0.0, math.radians(heading))

    def save(self, path):
        things = {name: mesh.link() for name, mesh in self.meshes.items()}
        for ob, name in self.under:
            ob.parent = things[name]
        for image in bpy.data.images:
            if image.filepath and not image.packed_file:
                image.pack()
        bpy.ops.wm.save_as_mainfile(filepath=os.path.abspath(path), compress=True)
