"""The cameras of the twin dragons' moves: for each shot an eye and a target a frame.

The battle's own camera stands close in front of whoever acts, which leaves a dragon's breath and the
one it heals out of the picture. A shot is in the space of the dragon that acts, or of the one it acts on
(the command's mode 3): the ground under it is the origin, +z the way it faces, one unit the game's. The
party's line is about 75 ahead of the dragons' and the twins stand 60 apart, Ginryu on Kinryu's +x side,
so what is on one side of a gold shot is on the other of a silver one.
"""

import struct
import sys
from pathlib import Path

import numpy as np

PEARL = Path(__file__).resolve().parent.parent / "dragon_pearl"
if str(PEARL) not in sys.path:
    sys.path.insert(0, str(PEARL))
from pearl_cameras import FARTHEST_TURN, path_file       # noqa: E402
from pearl_file import new_model, ninja     # noqa: E402

# Each shot: its first and last frame, then (frame, eye, target); between those it glides.
SHOTS = {
    # it draws breath, seen from the ground before it
    "breath draw": (0, 46, [(0, (-30, 12, 58), (0, 26, 6)), (46, (-20, 9, 50), (0, 30, 8))]),
    # the breath goes out over the party, seen from behind the dragon's shoulder
    "breath out": (46, 124, [(46, (-46, 40, -10), (4, 10, 56)), (124, (-40, 34, -2), (3, 8, 60))]),
    # it draws back for a bite from afar, and its jaws of light close on the one it bites
    "fang draw": (0, 20, [(0, (-24, 14, 60), (0, 24, 6)), (20, (-20, 12, 56), (0, 28, 4))]),
    "fang out": (20, 74, [(20, (-44, 34, 8), (4, 12, 62)), (74, (-40, 30, 14), (3, 10, 66))]),
    # it raises its head and calls: the moon down on its twin, or its twin back
    "cry": (0, 41, [(0, (-26, 10, 66), (0, 28, 2)), (32, (-20, 8, 58), (0, 32, 3)), (41, (-20, 8, 58), (0, 32, 3))]),
    # and the moonlight falls on the one it heals (in that one's space)
    "balm falls": (32, 92, [(32, (34, 24, 64), (0, 20, 2)), (92, (26, 18, 58), (0, 20, 2))]),
    # the twin that is called comes down out of the sky, wherever the battle has a square for it
    "return": (0, 126, [(0, (-30, 16, 76), (0, 62, -8)), (48, (-30, 14, 74), (0, 22, 0)),
                         (84, (-29, 12, 74), (0, 33, 3)), (126, (-26, 11, 72), (0, 31, 4))]),
    # it falls, and goes as light
    "fall": (0, 164, [(0, (-36, 22, 72), (2, 32, 2)), (34, (-36, 24, 72), (2, 31, 2)),
                      (72, (-32, 30, 64), (9, 8, -2)),
                         (164, (-24, 33, 56), (10, 9, -4))]),
}
ONLY = {"cry": "silver", "balm falls": "silver", "return": "silver"}
SIDE = {"gold": 1.0, "silver": -1.0}
ONE_SIDED = ("return", "fall")      # the same for both: a fallen twin lies as the other does
NEAREST = 38.0      # an eye to the middle of the dragon it looks at


def glide(keys, first, last):
    """A row a frame from `first` to `last`: slow at both ends of each part."""
    frames = np.arange(first, last + 1, dtype=float)
    at = np.array([k[0] for k in keys], dtype=float)
    values = np.array([k[1:] for k in keys], dtype=float)
    out = np.empty((len(frames), 2, 3))
    for row, f in zip(out, frames):
        i = min(max(int(np.searchsorted(at, f, side="right")) - 1, 0), len(at) - 2)
        s = (f - at[i]) / (at[i + 1] - at[i])
        row[:] = values[i] + (values[i + 1] - values[i]) * s * s * (3 - 2 * s)
    return out[:, 0], out[:, 1]


def shot(name, tone):
    first, last, keys = SHOTS[name]
    eyes, targets = glide(keys, first, last)
    side = 1.0 if name in ONE_SIDED else SIDE[tone]
    return eyes * (side, 1.0, 1.0), targets * (side, 1.0, 1.0)


def shot_file(name, tone, key):
    """The shot as the file MOTION CAMERA reads, and read back: the same path, no jump, no eye in a dragon."""
    eyes, targets = shot(name, tone)
    data = path_file(f"e{key}", (eyes, targets))
    record = ninja.ModelFile(data, f"e{key}").records[0]
    for f in range(len(eyes)):
        eye, target = new_model.sample_camera(record, 0, f)
        if max(np.abs(np.subtract(eye, eyes[f])).max(), np.abs(np.subtract(target, targets[f])).max()) > 1e-3:
            raise ValueError(f"{name}: frame {f} reads back elsewhere")
    view = targets - eyes
    view /= np.linalg.norm(view, axis=1)[:, None]
    turn = float(np.degrees(np.arccos(np.clip((view[1:] * view[:-1]).sum(1), -1, 1))).max())
    if turn > FARTHEST_TURN or np.linalg.norm(eyes - (0.0, 20.0, 0.0), axis=1).min() < NEAREST:
        raise ValueError(f"{name}: the view turns {turn:.1f} degrees a frame, or an eye is in the dragon")
    if struct.unpack_from(">I", data, 0x10)[0] == 0:
        raise ValueError(f"{name}: a file without a table of pictures stops the game")
    return data
