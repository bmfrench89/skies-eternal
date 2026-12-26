"""Bodies as clay: shapes that say how far a point is from them, melted into one another.

A `Clay` is a list of round shapes, each joined to what is there before it (`add`) or taken out of it
(`cut`), with a blend that says how soft the join is. From it come the skin (`net`: points and faces, even
and fine; Blender then thins it and lays it flat, sculpt_blender.py) and, for the painter, what the surface
looks like close up: its true normal, how much open sky a point sees, and which shape it belongs to. So a crease
that the few triangles of the model cannot hold is still there in its picture.

Only numpy, so that Blender's own Python can read the same shapes.
"""

import math

import numpy as np


def rows(p):
    return np.asarray(p, float)


def turn(x=0.0, y=0.0, z=0.0):
    """A turn by degrees: first about x, then y, then z."""
    a, b, c = (math.radians(v) for v in (x, y, z))
    rx = np.array([[1, 0, 0], [0, math.cos(a), -math.sin(a)], [0, math.sin(a), math.cos(a)]])
    ry = np.array([[math.cos(b), 0, math.sin(b)], [0, 1, 0], [-math.sin(b), 0, math.cos(b)]])
    rz = np.array([[math.cos(c), -math.sin(c), 0], [math.sin(c), math.cos(c), 0], [0, 0, 1]])
    return rz @ ry @ rx


def ball(at, radii, turned=None):
    """A ball, or an egg of three radii, turned."""
    at, r = rows(at), np.broadcast_to(rows(radii), (3,)).copy()

    def far(p):
        q = p - at
        if turned is not None:
            q = q @ turned
        a = np.sqrt(((q / r) ** 2).sum(1))
        b = np.sqrt(((q / (r * r)) ** 2).sum(1))
        return np.where(b > 1e-9, a * (a - 1) / np.maximum(b, 1e-9), -r.min())
    return far


def limb(a, b, ra, rb, flat=None):
    """A round bar from a to b, so thick at each end. flat: (way, how much): thinner along a way."""
    a, b = rows(a), rows(b)
    line = b - a
    long = float(line @ line)
    squash = None
    if flat is not None:
        way = rows(flat[0]) / np.linalg.norm(flat[0])
        squash = np.eye(3) + (flat[1] - 1) * np.outer(way, way)

    def far(p):
        t = np.clip((p - a) @ line / long, 0, 1)
        q = p - a - t[:, None] * line
        if squash is not None:
            q = q @ squash
        return np.sqrt((q * q).sum(1)) - (ra + (rb - ra) * t)
    return far


def chain(points, radii):
    """Bars one after another."""
    bars = [limb(a, b, ra, rb) for a, b, ra, rb in zip(points, points[1:], radii, radii[1:])]

    def far(p):
        return np.min([bar(p) for bar in bars], axis=0)
    return far


def block(at, half, round_by, turned=None):
    at, half = rows(at), rows(half) - round_by

    def far(p):
        q = p - at
        if turned is not None:
            q = q @ turned
        q = np.abs(q) - half
        return np.sqrt((np.maximum(q, 0) ** 2).sum(1)) + np.minimum(q.max(1), 0) - round_by
    return far


def hoop(at, way, radius, thick):
    """A ring round a way."""
    at, way = rows(at), rows(way) / np.linalg.norm(way)

    def far(p):
        q = p - at
        h = q @ way
        r = np.sqrt(np.maximum((q * q).sum(1) - h * h, 0))
        return np.hypot(r - radius, h) - thick
    return far


def melt(a, b, k):
    """The nearer of two, rounded where they meet."""
    if k <= 0:
        return np.minimum(a, b)
    h = np.maximum(k - np.abs(a - b), 0) / k
    return np.minimum(a, b) - h * h * k * 0.25


class Clay:
    """mirrored: only the shapes of the side +x are given, and each stands on the other side too."""

    def __init__(self, mirrored=False):
        self.shapes, self.mirrored = [], mirrored       # (what it is called, how far, blend, taken out)

    def add(self, shape, blend=0.6, name=""):
        self.shapes.append((name, shape, blend, False))
        return self

    def cut(self, shape, blend=0.3, name=""):
        self.shapes.append((name, shape, blend, True))
        return self

    def far(self, p, only=None):
        """How far points are from the surface; inside is below nothing. only: just the shapes of these names."""
        p, d = rows(p), None
        if self.mirrored:
            p = p * (1, 1, 1)
            p[:, 0] = np.abs(p[:, 0])
        for name, shape, k, out in self.shapes:
            if only is not None and name not in only:
                continue
            e = shape(p)
            d = e if d is None else -melt(-d, e, k) if out else melt(d, e, k)
        return d

    def way(self, p, step=0.02):
        """The surface's normal."""
        g = np.stack([self.far(p + d) - self.far(p - d) for d in np.eye(3) * step], axis=1)
        return g / np.maximum(np.linalg.norm(g, axis=1, keepdims=True), 1e-9)

    def onto(self, p, steps=4, most=0.4):
        """The points moved onto the surface."""
        p = rows(p).copy()
        for _ in range(steps):
            d = np.clip(self.far(p), -most, most)
            p -= self.way(p) * d[:, None]
        return p

    def open_sky(self, p, n, reach=3.0, steps=5):
        """How much of the air over each point is free, 0 to 1: creases and hollows are dark."""
        shut, weight = np.zeros(len(p)), 0.0
        for k in range(1, steps + 1):
            h = reach * (k / steps) ** 1.6
            w = 1.0 / (0.35 + h / reach)
            shut += w * np.clip((h - self.far(p + n * h)) / h, 0, 1.2)
            weight += w
        return np.clip(1 - shut / weight, 0, 1)

    def hollow(self, p, size=0.25):
        """How far the surface bends in (above nothing) or out at each point, over a size."""
        around = np.concatenate([np.eye(3), -np.eye(3)]) * size
        return np.mean([self.far(p + d) for d in around], axis=0) * -6 / size

    def nearest(self, p, names):
        """Which of the named shapes each point is nearest to, as a place in `names`."""
        return np.argmin([self.far(p, only=(n,)) for n in names], axis=0)


def net(clay, low, high, step):
    """(points, faces of four) of the clay's surface in a box: one point for each cell it passes through."""
    low, high = rows(low), rows(high)
    count = np.ceil((high - low) / step).astype(int) + 1
    axes = [low[i] + step * np.arange(count[i]) for i in range(3)]
    d = np.empty(count)
    for i, x in enumerate(axes[0]):         # a slice at a time, for the memory
        y, z = np.meshgrid(axes[1], axes[2], indexing="ij")
        d[i] = clay.far(np.stack([np.full(y.size, x), y.ravel(), z.ravel()], axis=1)).reshape(y.shape)
    inside = d < 0
    cells = tuple(count - 1)
    total, hits = np.zeros((*cells, 3)), np.zeros(cells, int)
    corners = [(a, b, c) for a in (0, 1) for b in (0, 1) for c in (0, 1)]

    def part(field, c):
        return field[c[0]:c[0] + cells[0], c[1]:c[1] + cells[1], c[2]:c[2] + cells[2]]
    for a in corners:
        for axis in range(3):
            if a[axis]:
                continue
            b = tuple(v + (i == axis) for i, v in enumerate(a))
            da, db = part(d, a), part(d, b)
            cross = part(inside, a) != part(inside, b)
            t = np.where(cross, da / np.where(cross, da - db, 1), 0)
            for i in range(3):
                total[..., i] += np.where(cross, a[i] + (t if i == axis else 0), 0)
            hits += cross
    used = hits > 0
    ids = np.full(cells, -1)
    ids[used] = np.arange(int(used.sum()))
    where = np.argwhere(used)
    points = low + step * (where + total[used] / hits[used][:, None])
    faces = []
    for axis in range(3):                   # an edge of the grid that crosses the surface: the four cells round it
        u, v = (axis + 1) % 3, (axis + 2) % 3
        lo = [slice(1, -1)] * 3
        lo[axis] = slice(0, -1)
        hi = list(lo)
        hi[axis] = slice(1, None)
        a, b = inside[tuple(lo)], inside[tuple(hi)]
        for state, flip in ((a & ~b, False), (~a & b, True)):
            at = np.argwhere(state)
            at += [0 if i == axis else 1 for i in range(3)]
            ring = []
            for du, dv in ((0, 0), (-1, 0), (-1, -1), (0, -1)):
                cell = at.copy()
                cell[:, u] += du
                cell[:, v] += dv
                ring.append(ids[tuple(cell.T)])
            ring = np.stack(ring[::-1] if flip else ring, axis=1)
            faces.append(ring)
    return points, np.concatenate(faces)
