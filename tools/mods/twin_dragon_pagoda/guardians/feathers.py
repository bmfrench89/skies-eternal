"""Feathers, and wings that fold: for the tengu, their crows, and whatever else flies in the pagoda.

A wing is made open and flat, in the plane that looks to +z: an arm of three bones from the shoulder blade out, and
the flight feathers in groups, each group on a joint of its own that opens or shuts like a fan. `Wing.joints` names
them for a rig, `Wing.dress` puts the feathers on them, `Wing.turns` folds, sweeps and beats it.

Angles in the wing's own plane are in degrees: 0 is straight out from the body, 90 up.
"""

import math

import numpy as np

from bones import about, unit
from paint import mix, smooth, tone
from trims import across

# How wide a feather is along its length, 0 its root and 1 its tip: broad, rounded, with a point.
OUTLINE = ((0.0, 0.26), (0.14, 0.62), (0.45, 1.0), (0.76, 0.92), (0.92, 0.56), (1.0, 0.06))


def feather(t, root, way, face, long, wide, patch, joint, back=None, arc=0.0, camber=0.10, outline=OUTLINE):
    """One feather, seen from both sides when it has a `back`. way: where it goes, face: where its front looks; arc:
    how far it bends in its own plane, in degrees from root to tip; camber: how much its middle stands out."""
    way, face = unit(way), unit(face)
    face = unit(face - way * (face @ way))
    p, rows, before = np.asarray(root, float), [], 0.0
    for h, w in outline:
        mean = arc * (before + h) / 2
        p = p + about(face, mean) @ way * (h - before) * long
        here = about(face, arc * h) @ way
        side = np.cross(face, here) * wide * w / 2
        rows.append([p - side, p + face * camber * wide * w, p + side])
        before = h
    first = [np.mean(row, 0) - face * 2 for row in rows]
    ways = [(h - outline[0][0]) / (1 - outline[0][0]) for h, _ in outline]
    return t.sheet(rows, patch, joint, back, ways=ways, thick=0.03 if back else 0.0, out=first)


def on_circle(degrees):
    a = math.radians(degrees)
    return np.array([math.cos(a), math.sin(a), 0.0])


class Wing:
    """places: where its four points are when it is open, for the side +x: the shoulder blade, the elbow, the wrist
    and the end of the hand. groups: {name: (the bone it hangs on (1 to 3), its feathers, the angle it is turned to
    when the wing is shut)}; a feather is (how far along that bone its root is, its angle, its length, its breadth).
    shut: the angles of the three bones when the wing is shut. coverts: rows of short feathers over the roots of the
    others, (bone, how many, from angle, to angle, length, breadth); with a group's name for the bone they lie on that
    group and turn with it, for a wing whose arm folds back on itself."""

    def __init__(self, places, groups, shut, coverts=(), thick=(1.2, 1.0, 0.8, 0.35), parent="chest", arc=-14.0):
        self.places = [np.array(p, float) for p in places]
        self.groups, self.shut, self.coverts, self.thick = groups, shut, coverts, thick
        self.parent, self.arc = parent, arc
        self.open = [math.degrees(math.atan2(b[1] - a[1], b[0] - a[0]))
                     for a, b in zip(self.places, self.places[1:])]
        self.middle = {g: float(np.mean([f[1] for f in feathers])) for g, (_, feathers, _) in groups.items()}

    def at(self, bone, share):
        a, b = self.places[bone - 1], self.places[bone]
        return a + (b - a) * share

    def joints(self):
        out = {}
        for s, side in (("L", 1), ("R", -1)):
            flip, before = (side, 1, 1), self.parent
            for k in range(3):
                out[f"wing{k + 1}{s}"] = (before, tuple(self.places[k] * flip), (0.5,) if k else ())
                before = f"wing{k + 1}{s}"
            for g, (bone, feathers, _) in self.groups.items():
                root = self.at(bone, float(np.mean([f[0] for f in feathers])))
                out[g + s] = (f"wing{bone}{s}", tuple(root * flip), ())
        return out

    def dress(self, t, side, front, back, arm, down, down_back):
        """The feathers and the arm. front, back: the pictures of a flight feather's two sides; arm: of the arm; down,
        down_back: of the short feathers over the roots. What lies over another stands a little before it."""
        s, flip = "L" if side > 0 else "R", np.array([side, 1, 1])
        deep = 0.0
        for g, (bone, feathers, _) in self.groups.items():
            for share, angle, long, wide in feathers:
                deep += 0.075
                root = self.at(bone, share) + (0, 0, deep - 0.6)
                feather(t, root * flip, on_circle(angle) * flip, (0, 0, 1), long, wide, front, g + s, back,
                        self.arc * side)
        for bone, count, first, last, long, wide in self.coverts:
            hung = f"wing{bone}{s}"
            if isinstance(bone, str):
                hung, on = bone + s, [f[0] for f in self.groups[bone][1]]
                bone = self.groups[bone][0]
            else:
                on = (0.0, 1.0)
            for e in (1, -1):                   # over the front and over the back
                for k in range(count):
                    share = (k + 0.5) / count
                    root = self.at(bone, on[0] + (on[-1] - on[0]) * share) + (0, 0, e * (0.62 + 0.05 * (k % 2)) - 0.1)
                    way = on_circle(first + (last - first) * share) * flip + (0, 0, -0.06 * e)
                    feather(t, root * flip, way, (0, 0, e), long, wide, down if e > 0 else down_back,
                            hung, None, self.arc * side * e, outline=OUTLINE[1:])
        line = [p * flip for p in self.places]
        t.group += 1
        hung = [f"wing1{s}", f"wing2{s}~0.5", f"wing3{s}~0.5", f"wing3{s}"]
        t.cord(line, self.thick, 7, arm, lambda i, k: hung[i], flat=0.8, side=(0, 0, 1))

    def turns(self, side, fold, sweep=0.0, lift=0.0, cup=0.0, fan=0.0):
        """{joint: its turn}. fold: 0 open to 1 shut; sweep: how far the whole wing goes back, lift: up; cup: how far
        its outer half comes forward; fan: how much further apart (or, below 0, together) its feathers stand."""
        s, out = "L" if side > 0 else "R", {}
        up, ahead = np.array([0.0, 0.0, 1.0]), np.array([0.0, 1.0, 0.0])

        def flat(a):
            return about(up, a * side)

        def round_(a):
            return about(ahead, a * side)
        gone = [(shut - was) * fold for shut, was in zip(self.shut, self.open)]
        out[f"wing1{s}"] = round_(sweep) @ flat(gone[0] + lift)
        out[f"wing2{s}"] = flat(gone[1] - gone[0] + lift * 0.3) @ round_(-cup * 0.6)
        out[f"wing3{s}"] = flat(gone[2] - gone[1]) @ round_(-cup * 0.8)
        for g, (bone, feathers, shut) in self.groups.items():
            spread = (self.middle[g] + 80) * fan / 60
            out[g + s] = flat((shut - self.middle[g]) * fold - gone[bone - 1] + spread * (1 - fold))
        return out


# --- their pictures -------------------------------------------------------------------------------

def barbs(h, w, seed):
    """A feather's barbs, which run out from its quill to its tip, light and dark; and how far from the quill."""
    y, x = across(h, w)
    out = np.abs(x - 0.5) * 2
    table = np.random.default_rng(seed).uniform(0, 1, 160)
    fine = table[np.floor((y * 1.6 + 0.35 * (1 - out)) * 60).astype(int) % 160]
    return y, x, out, fine


def quill(dark, mid, tip, rim, seed):
    """A flight feather: dark at its root, a band of light before its tip, a pale rim."""
    def paint(h, w):
        y, x, out, fine = barbs(h, w, seed)
        c = mix(tone(*dark), tone(*mid), smooth(0.05, 0.75, y))
        c = mix(c, tone(*tip), smooth(0.62, 0.86, y + 0.10 * (1 - out)))
        c = mix(c, tone(*dark), 0.7 * smooth(0.90, 0.99, y + 0.05 * (1 - out)))
        c = c * (0.70 + 0.36 * fine + 0.18 * (x < 0.5))[..., None]
        c = mix(c, tone(*rim), 0.8 * smooth(0.86, 0.96, out))
        return mix(c, tone(*rim), smooth(0.075, 0.03, np.abs(x - 0.5)) * (1 - 0.7 * y))
    return paint


def scales(dark, mid, rim):
    """Small feathers in rows, over the arm of a wing."""
    def paint(h, w):
        y, x = across(h, w)
        rows, many = 12, 6
        k = np.floor(y * rows)
        u, v = (x * many + 0.5 * (k % 2)) % 1 - 0.5, y * rows - k
        edge = v - (1.0 - 1.5 * u * u)
        c = mix(tone(*mid), tone(*dark), np.where(edge > 0, 0.95, 1 - v))
        return mix(c, tone(*rim), smooth(0.20, 0.06, np.abs(edge + 0.1)))
    return paint
