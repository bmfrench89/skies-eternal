#!/usr/bin/env python3
"""Disc images with nothing of the game in them, to try --import-discs without a disc (docs/language.md).

    made_up_disc.py make <folder>    writes european.iso and japanese.iso
    made_up_disc.py check <folder> <imports>
        reads <imports>/european.skiesdisc and japanese.skiesdisc, the way a GameCube would,
        and compares every file with the made-up one; fails on a missing, extra or changed file

The images have a real one's layout and names of the kinds the port borrows, filled with
patterns, and files it must leave behind.
"""

import hashlib
import struct
import sys
from pathlib import Path

DOL_AT = 0x2500
MAGIC = 0xC2339F3D


def content(name, size):
    block = hashlib.sha512(name.encode()).digest()
    return (block * (size // len(block) + 1))[:size]


def files_of(disc):
    """path -> (contents, whether the import must keep it), in the disc's order."""
    made = {}
    # Sizes around the drive's 32 bytes and nod's 32 KB sectors, an empty file, and some large ones.
    sizes = [0, 1, 31, 32, 33, 0x7FFF, 0x8000, 0x8001, 250_001, 3_000_003]
    for i in range(300):
        size = sizes[i % len(sizes)]
        if disc == "european":
            made["text%03d.sot" % i] = (size, True)
        else:
            made["field/me%03da.sct" % i] = (size, True)
        made["zzleft/none%03d.xyz" % i] = (size, False)
    order = sorted(made, key=lambda path: path.split("/"))
    return {path: (content(path, made[path][0]), made[path][1]) for path in order}


def image(game_id, files):
    dol = bytearray(0x100 + 0x1000)
    struct.pack_into(">I", dol, 0x00, 0x100)         # the first section's place, address and size
    struct.pack_into(">I", dol, 0x48, 0x80003100)
    struct.pack_into(">I", dol, 0x90, 0x1000)
    struct.pack_into(">I", dol, 0xE0, 0x80003100)    # the entry point
    dol[0x100:] = content("main.dol", 0x1000)

    entries, names, places = [[0x01000000, 0, 0]], bytearray(b"\0"), {}
    folder = None
    for path in files:
        parent, _, name = path.rpartition("/")
        if parent != folder and folder:
            entries[places[folder]][2] = len(entries)
        if parent and parent != folder:
            places[parent] = len(entries)
            entries.append([0x01000000 | len(names), 0, 0])
            names += parent.encode() + b"\0"
        folder = parent
        places[path] = len(entries)
        entries.append([len(names), 0, len(files[path][0])])
        names += name.encode() + b"\0"
    if folder:
        entries[places[folder]][2] = len(entries)
    entries[0][2] = len(entries)

    table_at = (DOL_AT + len(dol) + 31) // 32 * 32
    table_size = 12 * len(entries) + len(names)
    at = table_at + table_size
    body = []
    for path, (data, _) in files.items():
        start = (at + 31) // 32 * 32
        body.append(bytes(start - at) + data)
        entries[places[path]][1] = start
        at = start + len(data)

    head = bytearray(DOL_AT)
    head[0:6] = game_id
    struct.pack_into(">I", head, 0x1C, MAGIC)
    head[0x20:0x2C] = b"Made-up disc"
    struct.pack_into(">4I", head, 0x420, DOL_AT, table_at, table_size, table_size)
    head[0x2440:0x244A] = b"2003/01/01"               # an empty apploader
    out = bytes(head) + bytes(dol)
    out += bytes(table_at - len(out)) + b"".join(struct.pack(">3I", *entry) for entry in entries) + names
    out += b"".join(body)
    return out + bytes(-len(out) % 0x8000)


def read_image(data):
    dol_at, table_at = struct.unpack_from(">2I", data, 0x420)
    count = struct.unpack_from(">I", data, table_at + 8)[0]
    names = table_at + 12 * count
    found, open_folders = {}, []
    for i in range(1, count):
        kind, at, size = struct.unpack_from(">3I", data, table_at + 12 * i)
        start = names + (kind & 0xFFFFFF)
        name = data[start:data.index(b"\0", start)].decode()
        while open_folders and i >= open_folders[-1][1]:
            open_folders.pop()
        if kind >> 24:
            open_folders.append((name, size))
        else:
            found["/".join([f[0] for f in open_folders] + [name])] = data[at:at + size]
    return data[dol_at:dol_at + 0x1100], found


DISCS = {"european": b"GEAP8P", "japanese": b"GEAJ8P"}


def main():
    folder = Path(sys.argv[2])
    if sys.argv[1] == "make":
        folder.mkdir(parents=True, exist_ok=True)
        for disc, game_id in DISCS.items():
            (folder / (disc + ".iso")).write_bytes(image(game_id, files_of(disc)))
        return 0
    failed = 0
    for disc in DISCS:
        original, everything = read_image((folder / (disc + ".iso")).read_bytes())
        dol, kept = read_image((Path(sys.argv[3]) / (disc + ".skiesdisc")).read_bytes())
        want = {path: data for path, (data, wanted) in files_of(disc).items() if wanted}
        same = dol == original and kept == want and set(want) < set(everything)
        print("%s: %d files kept of %d, %s" % (disc, len(kept), len(everything), "all as they were" if same else "WRONG"))
        failed |= not same
    return failed


if __name__ == "__main__":
    sys.exit(main())
