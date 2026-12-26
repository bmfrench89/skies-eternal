"""Cameras for the guardians' moves, as twin_cameras.py's: an eye and a target a frame, in the space of the one
who acts (or, with the command's mode 3, of the one it acts on). The ground under that one is the origin, +z the
way it faces, one unit the game's; the party's line is about 75 ahead."""

import struct

import numpy as np

from pearl_cameras import FARTHEST_TURN, path_file
from pearl_file import new_model, ninja
from twin_cameras import glide


def shot_file(name, key, first, last, keys, middle, nearest):
    """The shot as the file MOTION CAMERA reads, and read back: the same path, no jump, no eye in the one it looks
    at, whose middle and reach are given."""
    eyes, targets = glide(keys, first, last)
    data = path_file(f"e{key}", (eyes, targets))
    record = ninja.ModelFile(data, f"e{key}").records[0]
    for f in range(len(eyes)):
        eye, target = new_model.sample_camera(record, 0, f)
        if max(np.abs(np.subtract(eye, eyes[f])).max(), np.abs(np.subtract(target, targets[f])).max()) > 1e-3:
            raise ValueError(f"{name}: frame {f} reads back elsewhere")
    view = targets - eyes
    view /= np.linalg.norm(view, axis=1)[:, None]
    turn = float(np.degrees(np.arccos(np.clip((view[1:] * view[:-1]).sum(1), -1, 1))).max())
    if turn > FARTHEST_TURN or np.linalg.norm(eyes - np.array(middle), axis=1).min() < nearest:
        raise ValueError(f"{name}: the view turns {turn:.1f} degrees a frame, or an eye is in the fighter")
    if struct.unpack_from(">I", data, 0x10)[0] == 0:
        raise ValueError(f"{name}: a file without a table of pictures stops the game")
    return data
