"""What a fighter wears and carries: turned, drawn and pointed shapes with their own small picture.

Every corner names the joint it hangs on. The picture is a sheet of patches; a shape is laid on one of them,
so one picture and one paint do for all of it.
"""

import math

import numpy as np

from bones import unit


class Patches:
    """places: {name: (left, top, width, height)} in points of a picture `size` across."""

    def __init__(self, size, places, inset=1.5):
        self.size, self.places, self.inset = size, places, inset

    def spot(self, name, s, t):
        x, y, w, h = self.places[name]
        i = self.inset
        return (x + i + min(max(s, 0.0), 1.0) * (w - 2 * i)) / self.size, \
            (y + i + min(max(t, 0.0), 1.0) * (h - 2 * i)) / self.size

    def lay(self, paints):
        """The whole sheet: paints {name: a function of (height, width) that gives its colours}."""
        out = np.zeros((self.size, self.size, 3))
        for name, (x, y, w, h) in self.places.items():
            out[y:y + h, x:x + w] = paints[name](h, w)
        return out


class Things:
    """Corners, faces and the joints they hang on. Corners of one place and one `group` share their normal."""

    def __init__(self, patches):
        self.patches = patches
        self.places, self.uvs, self.joints, self.groups, self.faces, self.group = [], [], [], [], [], 0

    def corner(self, p, patch, s, t, joint):
        self.places.append(np.asarray(p, float))
        self.uvs.append(self.patches.spot(patch, s, t))
        self.joints.append(joint)
        self.groups.append(self.group)
        return len(self.places) - 1

    def face(self, *c):
        self.faces += [(c[0], c[1], c[2])] + ([(c[0], c[2], c[3])] if len(c) == 4 else [])

    def normals(self):
        total = {}
        keys = [(g, *np.round(p, 3)) for g, p in zip(self.groups, self.places)]
        for a, b, c in self.faces:
            n = np.cross(self.places[b] - self.places[a], self.places[c] - self.places[a])
            for k in (a, b, c):
                total[keys[k]] = total.get(keys[k], 0) + n
        return [unit(total.get(k, (0, 1, 0))) for k in keys]

    def rings(self, rings, patch, joint, s=(0.0, 1.0), t=(0.0, 1.0), around=1.0, tip=None, ways=None):
        """Rings of points joined one after another, from the first (t[0]) to the last (t[1]); each is closed. joint:
        a name, or one for each ring, or a function of (ring, point). around: how often the patch goes round."""
        n, ids, first = len(rings[0]), [], len(self.faces)
        far = np.concatenate([[0.0], np.cumsum([np.linalg.norm(np.mean(b, 0) - np.mean(a, 0)) + 1e-6
                                                for a, b in zip(rings, rings[1:])])])
        end = far[-1] + (np.linalg.norm(np.asarray(tip) - np.mean(rings[-1], 0)) if tip is not None else 0.0)
        ways = ways or [f / end for f in far]

        def hangs(i, k):
            return joint if isinstance(joint, str) else joint(i, k) if callable(joint) else joint[i]
        for i, ring in enumerate(rings):
            v = t[0] + (t[1] - t[0]) * ways[i]
            row = []
            for k in range(n + 1):
                u = k / n * around % 2.0        # there and back again, so that it meets itself
                u = 2.0 - u if u > 1.0 else u
                row.append(self.corner(ring[k % n], patch, s[0] + (s[1] - s[0]) * u, v, hangs(i, k % n)))
            ids.append(row)
        for a, b in zip(ids, ids[1:]):
            for k in range(n):
                self.face(a[k], b[k], b[k + 1], a[k + 1])
        if tip is not None:
            end = [self.corner(tip, patch, s[0] + (s[1] - s[0]) * 0.5, t[1], hangs(len(rings) - 1, 0))
                   for _ in range(n)]
            for k in range(n):
                self.face(ids[-1][k], end[k], ids[-1][k + 1])
        self.outward(first, [np.mean(ring, 0) for ring in rings])
        return ids

    def sheet(self, rows, patch, joint, lining=None, s=(0.0, 1.0), t=(0.0, 1.0), ways=None, thick=0.06, out=None):
        """Cloth: rows of points, each row open at its ends, seen from both sides. joint: a name or a function of
        (row, point); lining: the patch of its back; thick 0: it has no back; out: a point behind it (the front looks
        away from there)."""
        n, first = len(rows[0]), len(self.faces)
        ways = ways or [i / (len(rows) - 1) for i in range(len(rows))]
        self.group += 1
        ids = [[self.corner(p, patch, s[0] + (s[1] - s[0]) * k / (n - 1), t[0] + (t[1] - t[0]) * ways[i],
                            joint if isinstance(joint, str) else joint(i, k)) for k, p in enumerate(row)]
               for i, row in enumerate(rows)]
        for a, b in zip(ids, ids[1:]):
            for k in range(n - 1):
                self.face(a[k], b[k], b[k + 1], a[k + 1])
        if out is not None:
            self.outward(first, [out] if np.ndim(out) == 1 else out)
        if thick:
            self.lined(first, ids, lining or patch, thick)
        return ids

    def lined(self, first, ids, patch, thick=0.06):
        """The back of the faces from the `first` on, whose corners are the rows `ids`: the same turned round, a
        little way in."""
        front, ways = self.faces[first:], {}
        for a, b, c in front:
            n = np.cross(self.places[b] - self.places[a], self.places[c] - self.places[a])
            for k in (a, b, c):
                key = tuple(np.round(self.places[k], 3))
                ways[key] = ways.get(key, 0) + n
        self.group += 1
        back = {}
        for i, row in enumerate(ids):
            for k, c in enumerate(row):
                p = self.places[c]
                back[c] = self.corner(p - unit(ways.get(tuple(np.round(p, 3)), (0, 0, 0))) * thick, patch,
                                      k / max(len(row) - 1, 1), i / max(len(ids) - 1, 1), self.joints[c])
        self.faces += [(back[a], back[c], back[b]) for a, b, c in front]

    def inward(self, first, middle):
        """The faces from the `first` on turned to look at a point."""
        self.outward(first, [middle])
        self.faces[first:] = [(a, c, b) for a, b, c in self.faces[first:]]

    def outward(self, first, middles):
        """The faces from the `first` on turned to look away from the line of middles: the drawer leaves out the
        ones that look away from the camera."""
        out, middles = 0.0, np.array(middles)
        for a, b, c in self.faces[first:]:
            p, q, r = self.places[a], self.places[b], self.places[c]
            at = (p + q + r) / 3
            near = middles[np.argmin(((middles - at) ** 2).sum(1))]
            out += float(np.cross(q - p, r - p) @ (at - near))
        if out < 0:
            self.faces[first:] = [(a, c, b) for a, b, c in self.faces[first:]]

    def turned(self, at, way, profile, sides, patch, joint, t=(0.0, 1.0), around=2.0, up=(0.0, 1.0, 0.0), start=0.0):
        """A shape off a lathe: profile [(how far along the way, how wide)]."""
        way = unit(way)
        u = np.cross(up, way)
        u = unit(u if np.linalg.norm(u) > 1e-3 else np.cross((1.0, 0.0, 0.0), way))
        v = np.cross(way, u)
        rings = [[np.asarray(at) + way * h + (u * math.cos(a) + v * math.sin(a)) * r
                  for a in (start + 2 * math.pi * k / sides for k in range(sides))] for h, r in profile]
        far = np.concatenate([[0.0], np.cumsum([math.hypot(b[0] - a[0], b[1] - a[1])
                                                for a, b in zip(profile, profile[1:])])])
        return self.rings(rings, patch, joint, t=t, around=around, ways=list(far / far[-1]))

    def disc(self, at, way, radius, sides, patch, joint, up=(0.0, 1.0, 0.0), start=0.0):
        """A flat round, its patch laid square on it."""
        way = unit(way)
        u = np.cross(up, way)
        u = unit(u if np.linalg.norm(u) > 1e-3 else np.cross((1.0, 0.0, 0.0), way))
        v = np.cross(way, u)
        middle, ring = self.corner(at, patch, 0.5, 0.5, joint), []
        for k in range(sides):
            a = start + 2 * math.pi * k / sides
            ring.append(self.corner(np.asarray(at) + (u * math.cos(a) + v * math.sin(a)) * radius, patch,
                                    0.5 + 0.5 * math.cos(a), 0.5 - 0.5 * math.sin(a), joint))
        for k in range(sides):
            self.face(middle, ring[k], ring[(k + 1) % sides])       # (u, v and the way are a right hand's)

    def cord(self, points, radii, sides, patch, joint, flat=1.0, side=(0.0, 1.0, 0.0), smooth=0, tip=False, **how):
        """A bar that tapers, through points; flat: how thick it is across `side`."""
        points = [np.asarray(p, float) for p in points]
        if smooth:
            points, radii = curve(points, radii, smooth)
        last = points[-1] if tip else None
        rings = []
        for i in range(len(points) - (1 if tip else 0)):
            way = unit(points[min(i + 1, len(points) - 1)] - points[max(i - 1, 0)])
            across = np.cross(side, way)
            across = unit(across if np.linalg.norm(across) > 1e-3 else np.cross((0.0, 0.0, 1.0), way))
            over = np.cross(way, across)
            rings.append([points[i] + radii[i] * (across * math.cos(a) + over * flat * math.sin(a))
                          for a in (2 * math.pi * k / sides for k in range(sides))])
        return self.rings(rings, patch, joint, tip=last, **how)


def curve(points, radii, count):
    """The points and radii again, `count` of them, on a smooth line through them."""
    n, out, thick = len(points), [], []
    for k in range(count):
        at = k / (count - 1) * (n - 1)
        i = min(int(at), n - 2)
        t = at - i
        a, b, c, d = (points[min(max(j, 0), n - 1)] for j in (i - 1, i, i + 1, i + 2))
        out.append(0.5 * (2 * b + (c - a) * t + (2 * a - 5 * b + 4 * c - d) * t * t + (3 * b - a - 3 * c + d)
                          * t ** 3))
        thick.append(radii[i] * (1 - t) + radii[i + 1] * t)
    return out, thick


def wear(rig, skin, shape, hangs, placed, paint, under, sides=None):
    """A body's skin (what sculpt_blender.py made of the clay of `shape`) hung on a rig: every piece's corners on
    their parts, its faces on `under`, the last part of the tree. hangs: a function of (piece, side, places) that
    names the part of each corner; placed: one of (piece, side, places, ways) that moves a piece which was made in a
    space of its own; sides: on which sides a piece stands (one of a mirrored body on both)."""
    for name in shape.PIECES:
        piece, clay = skin[name], shape.PIECES[name][0]()
        p = np.array(piece["places"])
        n = clay.way(p, 0.12)
        if name in shape.MIRRORED:      # the middle belongs to both halves
            n[p[:, 0] < 1e-6, 0] = 0
        for side in (sides or {}).get(name, (1, -1) if name in shape.MIRRORED else (1,)):
            q, m = placed(name, side, p * (side, 1, 1), n * (side, 1, 1))
            parts, made = hangs(name, side, p), {}

            def corner(i, uv):
                key = (i, tuple(uv))
                if key not in made:
                    made[key] = (*rig.corner(parts[i], q[i], m[i]), tuple(uv))
                return made[key]
            for face, flat in zip(piece["faces"], piece["uvs"]):
                c = [corner(i, uv) for i, uv in zip(face, flat)]
                under.face(paint, *(c if side > 0 else c[::-1]))


def lay(rig, things, under, paint):
    """What was made on a Things, put on its joints; `under` draws it."""
    ways = things.normals()
    corners = [(*rig.corner(j, p, n), uv) for j, p, n, uv in zip(things.joints, things.places, ways, things.uvs)]
    for f in things.faces:
        under.face(paint, *(corners[c] for c in f))


def step_of(at, steps):
    """The name among [(name, where it is)] that is nearest to a place."""
    return min(steps, key=lambda s: abs(s[1] - at))[0]


def along(p, a, b):
    """How far a point is on the way from a to b."""
    way = b - a
    return float((p - a) @ way / (way @ way))
