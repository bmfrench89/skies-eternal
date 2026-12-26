"""Writes the Dragon Pearl's effect models: trees of parts that move, in files with no disc file under them.

`models.py new` writes one still part from a glTF. This move needs more, all of it read by the
same drawer (src/engine/render/chunk_cpu.c, the effect drawer) and the same player
(battle_attached_effect_tweaked_task in src/game/battle/command_screen.c):

- a motion of its own in the file (NMDM), which the player runs a frame a frame (`phase_step`);
- a skin over many parts: every part turns its own corners, and the last one draws the strips
  that join them, since the drawer keeps all corners of a model in one buffer;
- strips lit by a picture of light (strip flag 0x40): the corner's normal, as the camera sees
  it, is the place in the picture;
- pictures of plain light (I8), which fall off more smoothly than the colour formats.

A command's fade in and fade out are added to the alpha of the material (draw_context.c,
material_apply_material_chunk). Corners that carry a colour take the alpha from there instead, so
no fade reaches them: only a model made with FADING can come and go by its command's fades, and
its colours are its pictures' (the drawer takes the material's own colour as white). Every other
model of this scene opens and closes by its own motion.
"""

import struct
import sys
from pathlib import Path

import numpy as np

HERE = Path(__file__).resolve().parent
MODELS = HERE.parents[1] / "models"
if str(MODELS) not in sys.path:
    sys.path.insert(0, str(MODELS))
import gltf_export      # noqa: E402
import gltf_import      # noqa: E402
import gx_texture       # noqa: E402
import new_model        # noqa: E402
import ninja            # noqa: E402
import ninja_write as nw    # noqa: E402
import room             # noqa: E402

UNLIT, NO_SPECULAR, ALPHA_PASS, DOUBLE_SIDED, MIRRORED_LIGHT = 0x01, 0x02, 0x08, 0x10, 0x40
FACTORS = {"zero": 0, "one": 1, "other": 2, "inv_other": 3, "alpha": 4, "inv_alpha": 5}
# (source, destination, drawn in the alpha pass). `shade` multiplies what is there by twice the
# picture: half grey leaves it, white doubles it, black takes it away.
BLENDS = {
    "solid": ("alpha", "inv_alpha", False),
    "shade": ("other", "other", False),
    "sheen": ("alpha", "one", False),
    "light": ("alpha", "one", True),
    "veil": ("alpha", "inv_alpha", True),
}
# What a corner carries: place and colour; place, normal and colour; place and normal.
COLOURED, LIT, FADING = 0x23, 0x2A, 0x29
MOST_PARTS = 128                # motion.c keeps the pose of 128 nodes
LONGEST = 200


def quat_of(m):
    """A turn as a quaternion (x, y, z, w)."""
    t = np.trace(m)
    if t > 0:
        s = np.sqrt(t + 1) * 2
        q = [(m[2, 1] - m[1, 2]) / s, (m[0, 2] - m[2, 0]) / s, (m[1, 0] - m[0, 1]) / s, s / 4]
    else:
        i = int(np.argmax(np.diag(m)))
        j, k = (i + 1) % 3, (i + 2) % 3
        s = np.sqrt(max(1 + m[i, i] - m[j, j] - m[k, k], 1e-12)) * 2
        q = [0.0] * 4
        q[i], q[j], q[k], q[3] = s / 4, (m[j, i] + m[i, j]) / s, (m[k, i] + m[i, k]) / s, (m[k, j] - m[j, k]) / s
    q = np.array(q, float)
    return q / np.linalg.norm(q)


def angles_of(m, near=None):
    """The game's three angles (0x10000 a turn) for a turn, near the ones before it."""
    return gltf_import.angles_of(quat_of(np.asarray(m, float)), False, near)


def turn_of(angles):
    return np.asarray(gltf_export.m_euler(angles, False))[:3, :3]


class Paint:
    """How strips are drawn: their picture, their blend, whether the picture is found by the way
    the corners face, and in a FADING model how strong they are."""

    def __init__(self, picture, blend="solid", light_map=False, clamp=(False, False), strength=1.0, lit=None):
        self.picture, self.blend, self.light_map = picture, blend, light_map
        self.clamp, self.strength = clamp, strength
        self.lit = lit                      # the battle's lights fall on it, so bright
        self.key = (picture, blend, light_map, clamp, strength, lit)

    def chunks(self, names, mipmapped):
        source, destination, alpha_pass = BLENDS[self.blend]
        self.flags = ((UNLIT if self.lit is None else 0) | NO_SPECULAR | DOUBLE_SIDED
                      | (ALPHA_PASS if alpha_pass else 0)
                      | (MIRRORED_LIGHT if self.light_map else 0))
        word = 0x13 | FACTORS[source] << 11 | FACTORS[destination] << 8
        clamp = (True, True) if self.light_map else self.clamp
        wrap = (0x2000 if clamp[0] else 0) | (0x1000 if clamp[1] else 0)
        # the unit's top bits are the filter: 0x4000 smooth, 0xC000 smooth between the sizes too
        unit = 0xC000 if self.picture in mipmapped else 0x4000
        alpha = int(round(self.strength * 255))         # the second unit is alpha and red
        own = 0xFF if self.lit is None else int(round(self.lit * 255))
        return [("material", word, [own << 8 | own, alpha << 8 | own, 0xFFFF, 0xFFFF]),
                ("texture", new_model.TEXTURE_CHUNK[0] | wrap, unit | names.index(self.picture), None)]


class Part:
    """One node: where it stands on its parent, its corners, and the faces it draws. A face is
    three (part, corner, (u, v)); the parts it names must stand before this one in the tree. A `hidden`
    one is not drawn until the game shows it (an enemy's script can: self.show_part)."""

    def __init__(self, name, at=(0.0, 0.0, 0.0), turn=None, scale=(1.0, 1.0, 1.0)):
        self.name, self.at, self.scale = name, tuple(map(float, at)), tuple(map(float, scale))
        self.angles = [0, 0, 0] if turn is None else (turn if isinstance(turn, list) else angles_of(turn))
        self.children, self.corners, self.faces, self.hidden = [], [], [], False
        self.track = {}         # "pos", "ang", "scale" -> a row a frame

    def add(self, child):
        self.children.append(child)
        return child

    def corner(self, place, normal=(0.0, 1.0, 0.0), colour=(255, 255, 255, 255)):
        self.corners.append((tuple(place), tuple(normal), tuple(colour)))
        return len(self.corners) - 1

    def face(self, paint, a, b, c):
        self.faces.append((paint, (a, b, c)))

    def mesh(self, paint, places, normals, colours, faces, uvs):
        """A whole mesh of its own: faces [(a, b, c)] of corners, uvs a corner."""
        first = len(self.corners)
        for p, n, c in zip(places, normals, colours):
            self.corner(p, n, c)
        for f in faces:
            self.face(paint, *((self, first + i, tuple(uvs[i])) for i in f))


def preorder(parts):
    for p in parts:
        yield p
        yield from preorder(p.children)


def keep_keys(rows, tolerance, true_zero=False):
    """The fewest rows that a straight line between them brings back every row within the
    tolerance: [(frame, row)]. With `true_zero` a 0 comes back as 0: for sizes, where a little
    more than nothing is a thin line on the screen."""
    rows = np.asarray(rows, float)
    n = len(rows)
    tolerance = np.where(rows == 0, 1e-9, tolerance) if true_zero else np.full(rows.shape, float(tolerance))
    if (np.abs(rows - rows[0]) <= tolerance * 0.25).all():
        return [(0, rows[0])]
    keep = [0]
    while keep[-1] < n - 1:
        a = keep[-1]
        good, step, b = a + 1, 1, a + 1
        while b < n:                    # stride ahead while the line holds, then close in
            t = np.arange(b - a + 1)[:, None] / (b - a)
            line = rows[a] + (rows[b] - rows[a]) * t
            if (np.abs(line - rows[a:b + 1]) > tolerance[a:b + 1]).any():
                break
            good, step, b = b, step * 2, b + step * 2 if b + step * 2 < n else (n - 1 if b < n - 1 else n)
        low, high = good, min(b, n - 1)
        while high - low > 1:
            b = (low + high) // 2
            t = np.arange(b - a + 1)[:, None] / (b - a)
            line = rows[a] + (rows[b] - rows[a]) * t
            low, high = (low, b) if (np.abs(line - rows[a:b + 1]) > tolerance[a:b + 1]).any() else (b, high)
        keep.append(low)
    return [(k, rows[k]) for k in keep]


def _strips(faces, op, longest):
    out = []
    for strip in room.strips_of(faces, longest):
        out.append((False, [(corner[0], (corner[1], corner[2]) if op != 0x40 else None) for corner in strip]))
    return out


def _node_model(part, bases, kind, names, mipmapped):
    """A part's corners and its strips, a chunk for each paint in the order they were used."""
    chunks, ops = [], []
    if part.corners:
        records = []
        for place, normal, (r, g, b, a) in part.corners:
            records.append((place, normal, int(r) << 24 | int(g) << 16 | int(b) << 8 | int(a)))
        chunks.append((kind, 0, bases[id(part)], records))
    order, faces = [], {}
    for paint, corners in part.faces:
        if paint.key not in faces:
            order.append(paint)
            faces[paint.key] = []
        faces[paint.key].append(corners)
    for paint in order:
        ops += paint.chunks(names, mipmapped)
        uvs = np.array([[c[2] for c in f] for f in faces[paint.key]], float) if not paint.light_map else np.zeros(1)
        op = 0x40 if paint.light_map else 0x42 if np.abs(uvs).max() < 31.9 else 0x41
        unit = {0x40: 0, 0x41: 256, 0x42: 1024}[op]
        joined = [tuple((bases[id(p)] + i, int(round(uv[0] * unit)), int(round(uv[1] * unit))) for p, i, uv in f)
                  for f in faces[paint.key]]
        strips = _strips(joined, op, LONGEST)
        for k in range(0, len(strips), 1000):
            some = strips[k:k + 1000]
            ops.append(("strip", op | paint.flags << 8, len(some), some))
    if not chunks and not ops:
        return None, 0
    # No ball round it: a part's strips may join the corners of others, and a ball of no size is
    # never taken for out of sight (cull_test_bounding_sphere).
    return nw.WModel(chunks, ops, [0.0, 0.0, 0.0], 0.0), len(part.faces)


def _motion(name, parts, frames, tracks, limit):
    """(chunk, its keys) of a motion: tracks has {channel: a row a frame} for each part, by its place in the tree."""
    wanted = [c for c in ("pos", "ang", "scale") if any(c in t for t in tracks)]
    bits, keys, records = {"pos": 1, "ang": 2, "scale": 4}, 0, []
    for p, track in zip(parts, tracks):
        row = {}
        for c, rows in track.items():
            if len(rows) != frames:
                raise ValueError(f"{name}: {p.name} has {len(rows)} rows of {c}, not {frames}")
            found = keep_keys(rows, limit[c], c == "scale")
            keys += len(found)
            row[c] = [(k, [int(round(v)) for v in r] if c == "ang" else [float(v) for v in r]) for k, r in found]
        records.append(row)
    return nw.nmdm(frames, sum(bits[c] for c in wanted), len(wanted), records), keys


def model_file(name, roots, pictures, frames=0, kind=COLOURED, tolerance=(0.05, 180.0, 0.01), motions=(), also=()):
    """(bytes, report). roots: the tree. pictures: {name: Picture} (pearl_textures.py), the ones
    its paints name are packed. frames: the motion's length, from the parts' tracks; a file of several
    motions gives `motions` instead, [(frames, {part: {channel: a row a frame}})]. kind: what its
    corners carry. tolerance: how far a place, an angle and a size may be from the track. also: names
    of pictures that no paint has, which the record's list takes up after the others."""
    parts = list(preorder(roots))
    if len(parts) > MOST_PARTS:
        raise ValueError(f"{name}: {len(parts)} parts, and the game keeps the pose of {MOST_PARTS}")
    bases, count = {}, 0
    for p in parts:
        bases[id(p)] = count
        count += len(p.corners)
    if count > 0xFFFF:
        raise ValueError(f"{name}: {count} corners")
    names = []
    for p in parts:
        for paint, _ in p.faces:
            if paint.picture not in names:
                names.append(paint.picture)
    mipmapped = {n for n in names if pictures[n].mipmaps}
    made, triangles = {}, 0
    for p in parts:
        if p.corners or p.faces:
            made[id(p)], n = _node_model(p, bases, kind, names, mipmapped)
            triangles += n

    if frames:
        motions = [(frames, {p: p.track for p in parts})]
    moved = {(p, c) for _, tracks in motions for p, track in tracks.items() for c in track}

    def node(p):
        flags = 0
        if p.at == (0.0, 0.0, 0.0) and (p, "pos") not in moved:
            flags |= 0x01
        if not any(p.angles) and (p, "ang") not in moved:
            flags |= 0x02
        if p.scale == (1.0, 1.0, 1.0) and (p, "scale") not in moved:
            flags |= 0x04
        if p.hidden:
            flags |= 0x08
        w = nw.WNode(flags, p.at, p.angles, p.scale, made.get(id(p)))
        w.children = [node(c) for c in p.children]
        return w

    tree = [node(r) for r in roots]
    packed = names + list(also)
    body, motions_at = new_model._lists_and_model(name, nw.njcm(tree), nw.njtl([(n, 0) for n in names]), packed,
                                                  len(motions), new_model.REFERENCE_FLAGS)
    patch = nw.Patch(body)
    keys, limit = 0, dict(zip(("pos", "ang", "scale"), tolerance))
    for k, (length, tracks) in enumerate(motions):
        chunk, some = _motion(name, parts, length, [tracks.get(p, {}) for p in parts], limit)
        patch.set_word(motions_at + 4 + 4 * k, patch.append(chunk))
        keys += some
    patch.set_textures([(n, pictures[n].image()) for n in packed])
    out = patch.build([])
    back = ninja.ModelFile(out, name)       # it must read back
    record = back.records[0]
    if len(record.motions) != len(motions) or not record.models:
        raise ValueError(f"{name}: it did not read back")
    return out, {"name": name, "parts": len(parts), "corners": count, "triangles": triangles, "keys": keys,
                 "frames": frames, "bytes": len(out), "pictures": packed}


class Picture:
    """A picture in one of the graphics chip's own formats: rgba is uint8 (height, width, 4)."""

    FORMATS = {"i4": 0x0, "i8": 0x1, "ia8": 0x3, "rgb565": 0x4, "rgb5a3": 0x5, "rgba8": 0x6, "cmpr": 0xE}

    def __init__(self, rgba, form, mipmaps=False):
        self.rgba, self.form, self.mipmaps, self._image = rgba, form, mipmaps, None

    def image(self):
        if self._image is None:
            code = self.FORMATS[self.form]
            h, w = self.rgba.shape[:2]
            texels, level = gx_texture.encode(code, self.rgba), self.rgba
            while self.mipmaps and max(level.shape[:2]) > 1:
                level = gx_texture.downsample(level)
                if self.form == "cmpr":
                    level[..., 3] = np.where(level[..., 3] < 128, 0, 255)
                texels += gx_texture.encode(code, level)
            word = code | (0x100 if self.mipmaps else 0)
            self._image = (b"GCIX" + struct.pack("<I", 8) + struct.pack(">I", new_model.GLOBAL_INDEX) + bytes(4)
                           + b"GVRT" + struct.pack("<I", len(texels) + 8) + struct.pack(">IHH", word, w, h) + texels)
        return self._image
