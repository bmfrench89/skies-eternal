"""Write a whole model file (.mld) of many records, with nothing of a disc file in it.

The file is laid out as the disc's map files are (src/formats/map_objects.h): a header of
six words, the records, the records' lists in the one order the port's map-object reader
accepts (record by record: links, reveals, parameters, models, ground, motions, then the
texture list), "GAP " words up to a multiple of 0x20, the chunks, and the texture archive.
room.py makes the records from a Blender scene.

Every record has all six lists, empty ones with a count of 0: the game reads the
parameter, model, ground and motion lists of every record without asking whether there
is one (field_data_spawn_objects, spawned_task_init_object).
"""

import struct

RECORD_SIZE = 0x68
HEADER_SIZE = 0x18
NAME_SIZE = 0x20
GAP = b"GAP "
MAX_RECORDS = 0xFFFF   # field_index_store keeps a record's index in 16 bits
LIST_NAMES = ("links", "reveals", "params", "models", "ground", "motions")


class Model:
    """A model reference: an NJCM chunk, its NJTL texture list, and the reference's flags
    word (the game writes over it before anything reads it). Two records may share one."""

    def __init__(self, njcm, njtl, flags=0):
        self.njcm = njcm
        self.njtl = njtl
        self.flags = flags


class Record:
    """One record. `links`, `reveals` and `params` are lists of numbers (a float is
    written as a float, an int as a 32-bit word); `models` holds Model objects, `ground`
    and `motions` whole chunks as bytes, None anywhere for a null item. `rotation` is in
    degrees. `textures` are the names of the record's own texture list."""

    def __init__(self, name, key, *, number=0, position=(0, 0, 0), rotation=(0, 0, 0), scale=(1, 1, 1),
                 links=(), reveals=(), params=(), models=(), ground=(), motions=(), textures=()):
        self.name = name
        self.key = key
        self.number = number
        self.position = position
        self.rotation = rotation
        self.scale = scale
        self.links = list(links)
        self.reveals = list(reveals)
        self.params = list(params)
        self.models = list(models)
        self.ground = list(ground)
        self.motions = list(motions)
        self.textures = list(textures)


def _name(text, what):
    raw = text.encode("latin-1", "replace")
    if not 0 < len(raw) < NAME_SIZE or any(not 0x20 <= c < 0x7F for c in raw):
        raise ValueError(f"{what} name {text!r}: 1 to {NAME_SIZE - 1} plain characters")
    return raw.ljust(NAME_SIZE, b"\0")


def _word(value):
    if isinstance(value, float):
        return struct.pack(">f", value)
    return struct.pack(">I", int(value) & 0xFFFFFFFF)


def write(records, textures=()):
    """The file of `records` and `textures` [(name, GVR image bytes)]."""
    if not 0 < len(records) <= MAX_RECORDS:
        raise ValueError(f"{len(records)} records: a model file has at least one")
    out = bytearray(HEADER_SIZE + RECORD_SIZE * len(records))
    lists_at = len(out)
    later = []      # (offset of the list word, the record's list, the object it names)

    for i, record in enumerate(records):
        at = HEADER_SIZE + RECORD_SIZE * i
        struct.pack_into(">II", out, at, record.number & 0xFFFFFFFF, record.key & 0xFFFFFFFF)
        for k, which in enumerate(LIST_NAMES):
            items = getattr(record, which)
            struct.pack_into(">I", out, at + 8 + 4 * k, len(out))
            out += struct.pack(">I", len(items))
            for item in items:
                if which in ("links", "reveals", "params"):
                    out += _word(item)
                else:
                    if item is not None:
                        later.append((len(out), which, item))
                    out += bytes(4)
        struct.pack_into(">I", out, at + 0x20, len(out))
        entries = len(out) + 8
        names = entries + 12 * len(record.textures)
        out += struct.pack(">II", entries, len(record.textures))
        for k in range(len(record.textures)):
            out += struct.pack(">III", names + NAME_SIZE * k, 0, 0)
        for texture in record.textures:
            out += _name(texture, "texture")
        out[at + 0x24:at + 0x44] = _name(record.name, "record")
        struct.pack_into(">9f", out, at + 0x44, *record.position, *record.rotation, *record.scale)

    while len(out) % 32:
        out += GAP
    chunks_at = len(out)

    placed = {}     # id of a chunk or Model -> its offset
    kept = []       # what `placed` names stays alive, so no id is used twice

    def align():
        out.extend(bytes(-len(out) % 32))

    def chunk(data):
        if id(data) not in placed:
            align()
            placed[id(data)] = len(out)
            kept.append(data)
            out.extend(data)
        return placed[id(data)]

    # The references first, as the disc has them, then the chunks each names.
    for _, which, item in later:
        if which == "models" and id(item) not in placed:
            placed[id(item)] = len(out)
            kept.append(item)
            out.extend(struct.pack(">iIiI", 0, item.flags & 0xFFFFFFFF, 0, 0))
    done = set()
    for at, which, item in later:
        if which == "models":
            reference = placed[id(item)]
            if id(item) not in done:
                done.add(id(item))
                for word, data in ((0, item.njcm), (8, item.njtl)):
                    if data is not None:
                        struct.pack_into(">i", out, reference + word, chunk(data) - reference)
            struct.pack_into(">I", out, at, reference)
        else:
            struct.pack_into(">I", out, at, chunk(item))

    # The texture archive ends the file. An empty one is still a table: a table offset of 0
    # stops the game.
    align()
    table = len(out)
    out += struct.pack(">I", len(textures))
    for name, image in textures:
        out += _name(name, "texture") + bytes(8) + struct.pack(">I", len(image))
    align()
    for _, image in textures:
        if len(image) % 32:
            raise ValueError("a texture's image must be a multiple of 32 bytes long")
        out += image
    struct.pack_into(">IIIII4s", out, 0, len(records), HEADER_SIZE, lists_at, chunks_at, table, b"NMLD")
    return bytes(out)
