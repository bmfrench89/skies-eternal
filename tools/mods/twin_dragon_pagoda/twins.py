"""The twin dragons as fighters: Kinryu, the gold one, and Ginryu, the silver one.

They are the dragons of Aika's Dragon Pearl (tools/mods/dragon_pearl): the same solid parts from
Blender and the same skin over rings, larger, lit by the battle's own lights and without the light
round the body, with the motions of twin_poses.py.
"""

import math
import sys
from pathlib import Path

import numpy as np

HERE = Path(__file__).resolve().parent
PEARL = HERE.parent / "dragon_pearl"
for folder in (HERE, PEARL):
    if str(folder) not in sys.path:
        sys.path.insert(0, str(folder))
import pearl_dragon as D        # noqa: E402
import twin_poses as poses      # noqa: E402
import twin_tags                # noqa: E402
from pearl_file import FADING, Paint, Part, angles_of, model_file, preorder        # noqa: E402

SIZE = 1.3                      # against the Dragon Pearl's
SHADES, DARKEST = 6, 0.42       # how many steps its corners' shadows are told apart in, and the darkest
FINE = (0.10, 200.0, 0.01)
DEGREE = 65536 / 360
AIM = (0.0, 24.0, 4.0)          # the chest at rest: what cameras and blows look for


class Hide(D.Skin):
    """The paint of a fighter: its picture under the battle's lights. The battle fades and tints a fighter by
    its material, which a corner's own colour would hide, so a face takes the mean shade of its corners, in steps."""

    def __init__(self, tone):
        self.paints = [Paint(f"dp_{tone}", lit=DARKEST + (1 - DARKEST) * k / (SHADES - 1)) for k in range(SHADES)]
        self.eye = Paint(f"dp_{tone}")

    def face(self, part, *corners):
        shade = np.mean([p.corners[i][2][0] / 255 for p, i, _ in corners]) ** 2
        part.face(self.paints[int(round(np.clip((shade - DARKEST) / (1 - DARKEST), 0, 1) * (SHADES - 1)))], *corners)


def rig(tone, solids):
    """(root, its moving parts by name): the dragon at no pose, at its full size. The battle takes the place
    of a fighter's last part, as it stands in the file, for the point its cameras and blows look for, so an
    empty one ends the tree."""
    root, parts = D.body(tone, solids, Hide(tone))
    for p in preorder([root]):
        p.at = tuple(c * SIZE for c in p.at)
        p.corners = [(tuple(c * SIZE for c in place), normal, colour) for place, normal, colour in p.corners]
    parts["lengths"] = [back * SIZE for back in parts["lengths"]]
    root.add(Part("aim", AIM))
    return root, parts


def turned(up, left, roll):
    """A turn from a way of looking: up and to its left in degrees, then rolled about its own way."""
    a, b, c = (math.radians(v) for v in (-up, left, roll))
    x = np.array([[1, 0, 0], [0, math.cos(a), -math.sin(a)], [0, math.sin(a), math.cos(a)]])
    y = np.array([[math.cos(b), 0, math.sin(b)], [0, 1, 0], [-math.sin(b), 0, math.cos(b)]])
    z = np.array([[math.cos(c), -math.sin(c), 0], [math.sin(c), math.cos(c), 0], [0, 0, 1]])
    return y @ x @ z


def along(line, backs, lengths):
    """The rings' places, ways toward the head and backs, so far along the line from its head end."""
    far = np.concatenate([[0.0], np.cumsum(np.linalg.norm(np.diff(line, axis=0), axis=1))])
    over = np.maximum(np.asarray(lengths) - far[-1], 0.0)       # past the line's end it goes straight on
    inside = np.minimum(lengths, far[-1])

    def at(rows, where):
        return np.stack([np.interp(where, far, rows[:, c]) for c in range(3)], axis=1)
    ways = poses.unit(at(line, np.maximum(inside - 1.6, 0.0)) - at(line, np.minimum(inside + 1.6, far[-1])))
    return at(line, inside) - ways * over[:, None], ways, at(backs, inside)


def tracks(parts, motion):
    """{part: {channel: a row a frame}} of a motion."""
    frames = motion.frames
    riders = [parts["head"], *parts["rings"]]
    lengths = [0.0, *parts["lengths"]]
    rows = {p: {"pos": np.zeros((frames, 3)), "ang": np.zeros((frames, 3)), "scale": np.ones((frames, 3))}
            for p in riders}
    rests, near = [], {p: None for p in riders}
    for f in range(frames):
        line, backs, rest = motion.at(f)
        rests.append(rest)
        places, ways, ups = along(line, backs, lengths)
        for k, p in enumerate(riders):
            turn = D.turn_from(ways[k], ups[k])
            if k == 0:
                turn = turn @ turned(*rest[:3])
            near[p] = angles_of(turn, near[p])
            rows[p]["pos"][f], rows[p]["ang"][f], rows[p]["scale"][f] = places[k], near[p], rest[7]
    rests = np.array(rests)
    beat = np.arange(frames) * 2 * math.pi / (frames - 1)
    still = np.zeros(frames)
    rows[parts["jaw"]] = {"ang": np.stack([(rests[:, 3] + 1.5 * np.sin(beat)) * DEGREE, still, still], axis=1)}
    for limb, at, side in parts["limbs"]:       # the legs hang from it and swing, not together
        swing = rests[:, 4 if at < 14 else 5]
        rows[limb] = {"ang": np.stack([(-swing + 5 * np.sin(beat + at + side)) * DEGREE,
                                       side * 4 * np.cos(beat + at) * DEGREE, still], axis=1)}
    for side, joints in parts["threads"]:       # the whiskers arch out and trail, a wave running down them
        for k, joint in enumerate(joints):
            out, over, ahead = D.WAYS[k] if k < len(D.WAYS) else (D.WAYS[-1][0], D.WAYS[-1][1],
                                                                 D.WAYS[-1][2] - 2.0 * (k - len(D.WAYS) + 1))
            sway = 0.12 * k * np.sin(2 * beat * max(1, round(frames / 60)) - 0.6 * k + side)
            lift = 0.10 * k * (rests[:, 6] * 2.2 - 0.9)
            rows[joint] = {"pos": np.stack([side * (out + 0.6 * sway), over + sway + lift, np.full(frames, ahead)],
                                           axis=1) * SIZE}
    return rows


def fighter(name, tone, solids, pictures, order, tag):
    """(bytes, report) of a dragon's model file, with the motions named in `order` and, as picture `tag`,
    its name tag."""
    root, parts = rig(tone, solids)
    motions = [(poses.MOTIONS[m].frames, tracks(parts, poses.MOTIONS[m])) for m in order]
    pictures = {**pictures, tag: twin_tags.tag(tone)}
    return model_file(name, [root], pictures, kind=FADING, tolerance=FINE, motions=motions, also=[tag])
