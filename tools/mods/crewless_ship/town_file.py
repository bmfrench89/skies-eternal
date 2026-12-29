#!/usr/bin/env python3
"""Writes a small file of people and things to touch that a script brings into a disc town.

The disc's own towns are left as they are: the mod adds a function round the town's `init`
(events/add/) that calls request_file_wait on this file, as the disc's scripts do for the people of a
scene, and the game puts what the file holds into the room. Nothing in it comes from a disc file.

A figure is a fighter's own model file (bchara/mgNNN.mld), its body, pictures and motions, as a `man`
who stands still. A prop is a model file, too, that only stands there and is seen: the script shows and hides it by its
key (object_shown). A touch is a box of `goscript`, whose key names the script's function (4790: M04790).
"""

import struct
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
MODELS = HERE.parents[1] / "models"
if str(MODELS) not in sys.path:
    sys.path.insert(0, str(MODELS))
import mld_check        # noqa: E402
import mld_write        # noqa: E402
import ninja            # noqa: E402
import ninja_write as nw    # noqa: E402
import room             # noqa: E402

FIGURE, TOUCH, PROP = "man", "goscript", "wall"
NONE = 0xFFFFFFFF


def _chunk(data, at):
    """A chunk with the table of its own pointers after it, as it lies in the file."""
    end = at + 8 + struct.unpack_from(">I", data, at + 4)[0]
    if data[end:end + 4] == b"POF0":
        end += 8 + struct.unpack_from(">I", data, end + 4)[0]
    return bytes(data[at:end])


def _one_model(data, key):
    """(the file, its one record, the reference to its one model)"""
    file = ninja.ModelFile(data, "figure")
    if file.count != 1 or len(file.records[0].models) != 1:
        raise ValueError(f"{key}: such a file has one record with one model")
    return file, file.records[0], file.records[0].models[0]


def _model(data, reference):
    return mld_write.Model(_chunk(data, reference.offset + reference.njcm), _chunk(data, reference.offset + reference.njtl),
                           reference.flags)


class Figure:
    """The one body of a fighter's model file, `data`. `motions` are the numbers of those to bring, all of them
    if None; the script's post_type6_tag12(key, n, ...) then plays the nth of them."""

    def __init__(self, data, key, place, heading=0.0, motions=None, leave=("ts",), speed=60, draw=0):
        file, record, reference = _one_model(data, key)
        r = file.reader
        listed = r.words(record.lists[5] + 4, r.s32(record.lists[5]))
        # The name tag is the battle's: nothing of the body is painted with it.
        self.textures = [(t.name, t.image) for t in file.textures if not t.name.startswith(tuple(leave))]
        names = [n for n, _ in self.textures]
        self.record = mld_write.Record(
            FIGURE, key, position=place, rotation=(0.0, heading, 0.0),
            # A `man`: no parent; how it is drawn; it stands (9); its motions' speed in a hundred (12).
            params=[NONE, 0, 0, 0, 0, draw, 0, 0, 11, 0, 0, 0, speed, 1],
            models=[_model(data, reference)],
            motions=[_chunk(data, listed[k]) for k in (range(len(listed)) if motions is None else motions)],
            textures=names)


class Prop:
    """The one model of a file, `data`, as a thing that stands there. `draw` is the record's word on how the game draws it
    (docs/modding/map-objects.md): 1 with the light its corners carry, 0x5001 so and after all else, for a glow."""

    def __init__(self, data, key, place, heading=0.0, draw=1):
        file, _, reference = _one_model(data, key)
        self.textures = [(t.name, t.image) for t in file.textures]
        self.record = mld_write.Record(PROP, key, position=place, rotation=(0.0, heading, 0.0),
                                       params=[NONE, 0, 0, 0, 0, draw, 0, 0], models=[_model(data, reference)],
                                       textures=[n for n, _ in self.textures])


class Touch:
    """A box `size` wide (x), high and deep (z) about the middle of its foot, `place`."""

    def __init__(self, key, place, size, heading=0.0):
        w, h, d = size
        box = room.touch_box([-w / 2, 0.0, -d / 2], [w / 2, float(h), d / 2])
        self.textures = []
        self.record = mld_write.Record(TOUCH, key, position=place, rotation=(0.0, heading, 0.0),
                                       params=[NONE] + [0] * 7, models=[mld_write.Model(nw.njcm([box]), nw.njtl([]))])


def write(things):
    """The file of the Figures and Touches."""
    textures, keys = {}, set()
    for k, thing in enumerate(things):
        thing.record.number = k
        if thing.record.key in keys:
            raise ValueError(f"two things have the key {thing.record.key}")
        keys.add(thing.record.key)
        for name, image in thing.textures:
            if textures.setdefault(name, image) != image:
                raise ValueError(f"two pictures are called {name}")
    out = mld_write.write([thing.record for thing in things], list(textures.items()))
    faults = mld_check.faults(out, touch=(TOUCH,))
    if faults:
        raise ValueError("the game could not use the file this makes:\n" + mld_check.summary(faults))
    return out
