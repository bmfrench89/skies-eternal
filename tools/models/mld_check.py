"""Find in a model file what the game would not forgive, before it runs it.

The port stops with a message at a file whose offsets are wrong (src/formats/model_data.c).
It takes everything below, and the game then reads past a list, draws garbage or never
comes back. room.py and stage.py ask this about every file they write.
"""

import math
import re

import gx_texture
import ninja

MAX_LINKS = 16          # what the floor test copies a mesh's links into (collision_tests.c)
PARAMETERS = 8          # every kind of object reads that many
MAX_VERTICES = 0x7FFF   # a strip's index is a signed halfword
WEIGHTED = 0x2C         # a vertex chunk whose vertices belong to several nodes and carry their numbers
MAX_DEPTH = 60
SKY = 1000.0            # a node this large can be taken for the sky (real_clouds.cpp)
TREE_FLAGS = 0x70000000 | 0x1C000       # on a root they send the tree to other drawers
TEXTURE_SIDES = (8, 1024)
DRAWN, CHILDREN = 0x08, 0x10            # a node's flags: draws nothing, has no child


def _lists(record, count):
    """Faults in what a record's lists say (field_data_spawn_objects and the floor test)."""
    if any(at == 0 for at in record.lists):
        yield "a list is missing: even an empty one needs its count of 0"
    if len(record.parameters or ()) < PARAMETERS:
        yield f"{len(record.parameters or ())} parameters, and the game reads {PARAMETERS}"
    links = getattr(record, "links", [])
    if len(links) > MAX_LINKS:
        yield f"{len(links)} links, and the game has room for {MAX_LINKS}"
    for what, numbers in (("links to", links), ("shows", getattr(record, "shown", []))):
        for number in numbers:
            if number >= count:
                yield f"{what} record {number}, which there is not"


def _circles(records):
    """Records that wait for one another, or for one there is not. The game makes a record with a
    floor after the one it hangs on, whose key is its first parameter (-1 or its own for none), and
    in a circle it waits for ever (field_data_spawn_objects)."""
    over = {r.key: r.parameters[0] for r in records if r.collision and r.parameters}
    for r in records:
        at, seen = r.key, set()
        while over.get(at, 0xFFFFFFFF) not in (0xFFFFFFFF, at):
            if at in seen:
                yield f"record {r.local_id} hangs on itself"
                break
            seen.add(at)
            at = over[at]
            if at not in over:
                yield f"record {r.local_id} hangs on key {at}, which no record with a floor has"
                break


def _strips(op, corners, pictures):
    if not op.strips:
        yield f"a strip chunk {op.op:#x} without strips"
        return
    if op.op != 0x40 and not pictures:
        yield "textured strips, and the model has no texture list"
    if any(len(s.corners) < 3 for s in op.strips):
        yield "a strip of fewer than 3 corners"
    named = {c[0] for s in op.strips for c in s.corners}
    if isinstance(corners, int):
        if max(named, default=0) >= corners:
            yield f"a strip names vertex {max(named)} of {corners}"
    elif named - corners:
        yield f"a strip names vertex {max(named - corners)}, which no node up to it gives"


def _corners(model, laid):
    """What the strips of a node's model may name: its own vertices by their count, or the numbers in
    `laid`. A skin that lies over many nodes is drawn by the last of them, and the others only lay
    their vertices down for it, each at a place of its own (chunk.index)."""
    for chunk in model.vertex_chunks:
        laid.update(chunk.index + (word & 0xFFFF if chunk.type == WEIGHTED else k)
                    for k, (_, _, word) in enumerate(chunk.records))
    if any(chunk.index == 0 and chunk.type != WEIGHTED for chunk in model.vertex_chunks):
        return sum(chunk.count for chunk in model.vertex_chunks)
    return laid


def _polygons(model, corners, pictures):
    """Faults in a node's polygon list, as chunk_cpu_walk_strips_plain walks it."""
    ops = [op for op in model.polygons or () if op.kind != "null"]
    for op, after in zip(ops, ops[1:]):
        if op.kind == "texture":
            if after.kind != "strip":
                yield "a texture chunk that no strip chunk follows"
            if op.unit & 0x1FFF >= pictures:
                yield f"a strip chunk with picture {op.unit & 0x1FFF} of {pictures}"
        elif op.kind == "strip":
            yield from _strips(op, corners, pictures)


def _node(nodes, index, pictures, volumes, radius, laid):
    node = nodes[index]
    if node.model is None and not node.flags & DRAWN:
        yield "it has no model and does not say so (flag 0x08)"
    if not node.children and not node.flags & CHILDREN:
        yield "it has no child and does not say so (flag 0x10)"
    if node.parent is None and node.flags & TREE_FLAGS:
        yield f"root flags {node.flags:#x}"
    if node.model is None:
        return
    model = node.model
    corners = _corners(model, laid)
    points = [p for chunk in model.vertex_chunks for p, _, _ in chunk.records]
    if len({chunk.type for chunk in model.vertex_chunks}) > 1:
        yield "vertex chunks of more than one type"
    if len(points) > MAX_VERTICES:
        yield f"{len(points)} vertices, and a strip can name {MAX_VERTICES}"
    if not all(math.isfinite(v) for p in points for v in p):
        yield "a vertex that is not a number"
        return
    if radius is not None and model.radius >= radius:
        yield f"a radius of {model.radius:g}: from {radius:g} it can be taken for the sky"
    # A ball of no size is never taken for out of sight (chunk_draw_model_callback asks for one above 0).
    if model.radius > 0 and any(math.dist(p, model.center) > model.radius * 1.001 + 0.01 for p in points):
        yield "vertices outside its bounding sphere: it would vanish at the edge of the screen"
    if not volumes and node.parent == 0 and len(set(map(tuple, points))) == 8 and len(points) in (8, 24):
        yield f"{len(points)} vertices at 8 places: the game takes it for a box to touch and hides it"
    yield from _polygons(model, corners, pictures)


def _textures(file):
    seen = set()
    for t in file.textures:
        if t.name.lower() in seen:
            yield f"two textures named {t.name}"
        seen.add(t.name.lower())
        if t.format is None:
            yield f"texture {t.name} is not a GVR picture"
            continue
        for side in (t.width, t.height):
            if side & (side - 1) or not TEXTURE_SIDES[0] <= side <= TEXTURE_SIDES[1]:
                yield f"texture {t.name} is {t.width} by {t.height}: its sides are powers of two, " \
                      f"{TEXTURE_SIDES[0]} to {TEXTURE_SIDES[1]}"
                break
        else:
            w, h, need = t.width, t.height, gx_texture.base_level_size(t.format, t.width, t.height)
            while t.flags & 1 and max(w, h) > 1:
                w, h = max(w // 2, 1), max(h // 2, 1)
                need += gx_texture.base_level_size(t.format, w, h)
            if len(t.image) - t.texels < need:
                yield f"texture {t.name} is cut short: {len(t.image) - t.texels} bytes of {need}"


def faults(data, touch=(), radius=SKY):
    """What is wrong with a model file, as sentences. `touch` are the names of the records
    whose boxes are there to be touched and not seen. A model's radius is less than `radius`;
    None is no limit, for what may be taken for the sky because it is one."""
    try:
        file = ninja.ModelFile(data)
    except ninja.Malformed as e:
        return [str(e)]
    if not file.records:
        return ["it has no record"]
    out = list(_circles(file.records))
    keys, held = {}, {t.name.lower() for t in file.textures}
    for i, record in enumerate(file.records):
        who = f"record {i} ({record.name} {record.key})"
        if record.local_id != i:
            out.append(f"{who} is numbered {record.local_id}")
        if record.key in keys:
            out.append(f"{who} has the key of record {keys[record.key]}")
        keys.setdefault(record.key, i)
        if record.key > 0xFFFF:
            out.append(f"{who}: a key is at most 65535")
        out += [f"{who}: {fault}" for fault in _lists(record, len(file.records))]
        for reference in record.models:
            if reference is None or reference.model is None:
                continue
            names = reference.textures.names if reference.textures else []
            out += [f"{who}: the picture {n} is not in the file" for n in names if n.lower() not in held]
            nodes = reference.model.nodes
            depth, laid = {}, set()
            for k, node in enumerate(nodes):
                depth[k] = 0 if node.parent is None else depth[node.parent] + 1
                found = _node(nodes, k, len(names), record.name in touch, radius, laid)
                out += [f"{who}, node {k}: {fault}" for fault in found]
            if max(depth.values()) >= MAX_DEPTH:
                out.append(f"{who}: its nodes hang {max(depth.values())} deep, and the game follows {MAX_DEPTH}")
    return out + list(_textures(file))


def summary(found, most=5):
    """The first few of the faults, on one line each."""
    more = len(found) - most
    return "\n".join(re.sub(r"\s+", " ", f) for f in found[:most]) + (f"\nand {more} more" if more > 0 else "")
