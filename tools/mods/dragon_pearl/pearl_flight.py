"""The way each dragon flies, from the sigil to the pearl's fall: one track in space that the head
runs along and the whole body follows, as a snake does.

A track is laid through points at frames, smoothed in time, then measured along its length. Where
a ring of the body is at a frame is the head's place less the ring's distance behind it. A ring
that has not left the sigil yet, or that the falling pearl has already taken, has no size.
"""

import math

import numpy as np

import pearl_layout as L

STEP = 0.25         # frames between the track's samples
LENGTH = 72.0       # from the neck to the last ring
COIL_RADIUS = 14.5
RING_RADII = 30.0, 27.0     # the ring round the swelling pearl, when it forms and when it is closed


def unit(v):
    v = np.asarray(v, float)
    n = np.linalg.norm(v, axis=-1, keepdims=True)
    return v / np.maximum(n, 1e-9)


def smooth(edge0, edge1, x):
    t = np.clip((np.asarray(x, float) - edge0) / (edge1 - edge0), 0, 1)
    return t * t * (3 - 2 * t)


def blur(rows, sigma):
    """Rows softened along their first axis; the ends stay where they are."""
    if sigma <= 0:
        return rows
    reach = int(math.ceil(sigma * 3))
    k = np.exp(-0.5 * (np.arange(-reach, reach + 1) / sigma) ** 2)
    k /= k.sum()
    head = 2 * rows[0] - rows[reach:0:-1]
    tail = 2 * rows[-1] - rows[-2:-reach - 2:-1]
    padded = np.concatenate([head, rows, tail])
    return np.stack([np.convolve(padded[:, c], k, "valid") for c in range(rows.shape[1])], axis=1)


def through(points, times):
    """A smooth curve through [(frame, place)], sampled at the times (a cubic between each two)."""
    f = np.array([p[0] for p in points], float)
    p = np.array([p[1] for p in points], float)
    slope = np.empty_like(p)
    before, after = (f[1:-1] - f[:-2])[:, None], (f[2:] - f[1:-1])[:, None]
    slope[1:-1] = ((p[2:] - p[1:-1]) / after * before
                   + (p[1:-1] - p[:-2]) / before * after) / (f[2:] - f[:-2])[:, None]
    slope[0], slope[-1] = (p[1] - p[0]) / (f[1] - f[0]), (p[-1] - p[-2]) / (f[-1] - f[-2])
    k = np.clip(np.searchsorted(f, times, side="right") - 1, 0, len(f) - 2)
    h = (f[k + 1] - f[k])[:, None]
    t = np.clip((times - f[k]) / h[:, 0], 0, 1)[:, None]
    return ((2 * t ** 3 - 3 * t ** 2 + 1) * p[k] + (t ** 3 - 2 * t ** 2 + t) * h * slope[k]
            + (-2 * t ** 3 + 3 * t ** 2) * p[k + 1] + (t ** 3 - t ** 2) * h * slope[k + 1])


def helix(turned):
    """The coil round the hanging pearl, by how far a dragon has turned in it: (place, outward).
    Gold's strand; silver's is the same half a turn on."""
    a = COIL_START - turned
    t = turned / (2 * math.pi)
    out = np.array([math.cos(a), 0.0, math.sin(a)])
    return np.array([L.HIGH[0], L.HIGH[1] - 12.5 + PITCH * t, L.HIGH[2]]) + out * COIL_RADIUS, out


def ring(angle, radius, tilt=1.0, centre=L.HIGH):
    """The ring round the swelling pearl, which leans to face the low camera; tilt 0 lays it flat."""
    lean = F_LEAN * tilt + math.pi / 2 * (1 - tilt)
    over = np.array([0.0, math.cos(lean), -math.sin(lean)])
    out = math.cos(angle) * np.array([1.0, 0.0, 0.0]) + math.sin(angle) * over
    return np.asarray(centre, float) + out * radius, out


def pearl_at(frame):
    """Where the pearl is: it hangs at HIGH until it falls."""
    t = np.clip((frame - L.DROP) / (L.STRIKE - L.DROP), 0, 1)
    return tuple(h + (g - h) * t * t for h, g in zip(L.HIGH, L.LAND))


COIL_START, PITCH, F_LEAN = math.radians(-118), 16.0, math.radians(26)
RING_TURN = 5.0             # how far the ring turns, in radians, before the pearl falls
UP = (0.0, 1.0, 0.0)


def points_of(tone):
    """[(frame, place, which way its back should face)] for one dragon. Round the pearl and
    through the enemy line silver flies as gold does turned half about the pearl's upright
    axis, a little later, and at another height, so the two never meet."""
    gold = tone == "gold"
    late = 0.0 if gold else 5.0
    out = []

    def go(frame, place, back=UP):
        out.append((float(frame), tuple(map(float, place)), tuple(map(float, back))))

    def turned(frame, place, back=UP):
        """The same for both, silver's on the other side of the enemy line's middle."""
        k = 1.0 if gold else -1.0
        go(frame, (k * place[0], place[1], L.ENEMY_Z + k * (place[2] - L.ENEMY_Z)),
           (k * back[0], back[1], k * back[2]))

    # out of the sigil and over to the pearl: gold on her left, then silver on her right
    if gold:
        go(35, (15, -26, 4), (1, 0, -0.5))
        go(42, (15, 0, 3), (1, 0, -0.5))
        go(47, (16.5, 19, 1), (0.8, 0.3, -0.8))
        go(52, (11, 31, 11), (0.2, 1, -0.3))
        go(56, (1, 31.5, 27))
        first, enter = 60.0, 0.0
    else:
        go(43, (-15, -26, 4), (-1, 0, -0.5))
        go(50, (-15, 0, 3), (-1, 0, -0.5))
        go(56, (-18.5, 21, 1), (-0.8, 0.3, -0.8))
        go(62, (-19, 34, 13), (-0.3, 1, -0.3))
        go(68, (-16.5, 38, 34), (-0.8, 0.8, 0))
        first, enter = 76.0, math.radians(242)
    # round it and up, until the way points out of the coil
    leave = math.radians(512)
    last = 97.0 + late
    for k in range(13):
        t = k / 12
        place, away = helix(enter + (leave - enter) * t)
        k2 = 1.0 if gold else -1.0
        place = np.array([k2 * place[0], place[1], L.ENEMY_Z + k2 * (place[2] - L.ENEMY_Z)])
        go(first + (last - first) * t, place, (k2 * away[0], 0.2, k2 * away[2]))
    # over on its back and down in a half loop, which brings it upright to the side of the enemy line
    turned(102 + late, (31, 50.5, 69), (0, -0.5, 0.85))
    turned(107 + late, (61, 43, 66), (-0.4, -0.9, 0.2))
    turned(111.5 + late, (77, 25, 63), (-1, 0.1, 0))
    turned(115 + late, (68, 10.5, 62), (-0.3, 1, 0))
    # through the line, before one enemy and behind the next
    low, high = (8.5, 19.0) if gold else (19.0, 8.5)
    for x in range(50, -51, -10):
        weave = 7.0 * math.cos(math.pi * x / 20) * smooth(62, 45, abs(x))
        turned(118 + late + (50 - x) * 0.2, (x, low + 1.5 * math.sin(x * 0.11), L.ENEMY_Z - weave),
               (0, 1, 0.35 * math.sin(math.pi * x / 20)))
    # round, and back through it at the other's height
    turned(141.5 + late, (-68, low + 2, 57), (0, 1, 0))
    turned(145.5 + late, (-80, (low + high) / 2, 47), (0.2, 1, 0.5))
    turned(149.5 + late, (-70, high, 38), (0, 1, 0.6))
    for x in range(-50, 41, 10):
        weave = 7.0 * math.cos(math.pi * x / 20) * smooth(62, 45, abs(x))
        turned(153.5 + late + (x + 50) * 0.2, (x, high + 1.5 * math.sin(x * 0.11), L.ENEMY_Z + weave),
               (0, 1, -0.35 * math.sin(math.pi * x / 20)))
    # up into the ring, each at its own half: gold from below, silver over the top
    if gold:
        go(174, (52, 18, 62), (0.2, 1, 0))
        go(178, (60, 15, 73), (-0.3, 1, 0))
        go(182, (47, 15, 82), (0, 1, -0.4))
        go(186, (34, 22, 74), (0.6, 0.8, 0.1))
        start = math.radians(-12)
    else:
        go(178.5, (-53, 10, 49), (0, 1, 0))
        go(182.5, (-68, 26, 47), (1, 0.1, 0))
        go(186.5, (-57, 47, 47), (0.2, -1, 0))
        start = math.radians(168)
    # the ring draws in as it turns
    for k in range(17):
        t = k / 16
        place, away = ring(start + RING_TURN * t, RING_RADII[0] + (RING_RADII[1] - RING_RADII[0]) * t)
        go(190.5 + (L.DROP - 190.5) * t, place, away)
    # down with the falling pearl, faster and closer round it, and into the light
    angle = start + RING_TURN
    span = L.STRIKE - L.DROP
    for k in range(1, 2 * span + 1):
        t = k / (2 * span)
        radius = RING_RADII[1] * (1 - t) ** 0.8 + 1.0
        angle += 0.5 * 7.0 / max(radius, 7.0)
        place, away = ring(angle, radius, 1 - float(smooth(0.0, 0.7, t)), pearl_at(L.DROP + span * t))
        go(L.DROP + span * t, place, away)
    return out


class Flight:
    """places, backs along a dragon's track, by length; and where its head is at each frame."""

    def __init__(self, tone, first, last):
        self.tone, self.first, self.last = tone, first, last
        keys = points_of(tone)
        times = np.arange(keys[0][0], keys[-1][0] + STEP / 2, STEP)
        track = blur(through([(f, p) for f, p, _ in keys], times), 1.2 / STEP)
        backs = blur(through([(f, b) for f, _, b in keys], times), 2.0 / STEP)
        steps = np.linalg.norm(np.diff(track, axis=0), axis=1)
        length = np.concatenate([[0.0], np.cumsum(steps)])
        self.times, self.reach = times, length
        # the same track again, a sample every half unit of its length
        self.s = np.arange(0.0, length[-1], 0.5)
        self.track = np.stack([np.interp(self.s, length, track[:, c]) for c in range(3)], axis=1)
        way = unit(np.gradient(self.track, axis=0))
        back = np.stack([np.interp(self.s, length, backs[:, c]) for c in range(3)], axis=1)
        back = unit(back - (back * way).sum(1)[:, None] * way)
        back = blur(back, 6.0)
        self.way = way
        self.back = unit(back - (back * way).sum(1)[:, None] * way)

        # it is out of the sigil where the track first comes above the ground
        self.start = float(self.s[np.argmax(self.track[:, 1] > -0.5)])
        self.end = float(self.s[-1])

    def head(self, frame):
        """How far along the track the head is; past its end it runs on as fast as it came."""
        beyond = max(0.0, frame - self.times[-1])
        return float(np.interp(frame, self.times, self.reach)) + beyond * L.SWALLOW

    def size(self, s):
        """1 for what flies, 0 for what the sigil has not let go yet or the light has taken."""
        return float(smooth(0.0, 6.0, s - self.start) * smooth(0.0, 9.0, self.end - s))

    def at(self, s):
        """(place, way, back) at a length along the track."""
        s = np.clip(s, 0, self.s[-1])
        p = np.array([np.interp(s, self.s, self.track[:, c]) for c in range(3)])
        w = unit([np.interp(s, self.s, self.way[:, c]) for c in range(3)])
        b = np.array([np.interp(s, self.s, self.back[:, c]) for c in range(3)])
        b = unit(b - np.dot(b, w) * w)
        return p, w, b
