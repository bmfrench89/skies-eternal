"""Write the game's model data: Ninja chunks with their POF0 streams, GVR textures, and
model files with chunks appended or replaced. The inverse of ninja.py, in the disc's
big-endian byte order, laid out as model_data.c and texture_data.c read it.
"""

import struct

import numpy as np

import gx_texture

import ninja

# --- Ninja chunks -----------------------------------------------------------------------------


class Body:
    """A chunk body being laid out: big-endian words and halfwords, and the offsets of
    its pointer words (for the POF0 stream)."""

    def __init__(self):
        self.data = bytearray()
        self.pointers = []

    def tell(self):
        return len(self.data)

    def align(self, n=4):
        while len(self.data) % n:
            self.data.append(0)

    def u32(self, v):
        self.data += struct.pack(">I", v & 0xFFFFFFFF)

    def s32(self, v):
        self.data += struct.pack(">i", v)

    def f32(self, v):
        self.data += struct.pack(">f", v)

    def u16(self, v):
        self.data += struct.pack(">H", v & 0xFFFF)

    def s16(self, v):
        self.data += struct.pack(">h", v)

    def pointer(self, at, value):
        """Set the word at `at` to the body offset `value` (0 stays a null pointer)."""
        struct.pack_into(">I", self.data, at, value)
        if value:
            self.pointers.append(at)


def pof0(pointers):
    """A POF0 command stream (model_chunk_apply_pof0): the pointer words' offsets as deltas
    from the previous one in words, 1, 2 or 4 bytes each by size; padded with zero bytes
    (skipped) to a word."""
    out = bytearray()
    last = 0
    for at in sorted(set(pointers)):
        delta = (at - last) >> 2
        last = at
        if delta < 0x40:
            out.append(0x40 | delta)
        elif delta < 0x4000:
            out += bytes([0x80 | delta >> 8, delta & 0xFF])
        else:
            out += bytes([0xC0 | (delta >> 24) & 0x3F, (delta >> 16) & 0xFF, (delta >> 8) & 0xFF, delta & 0xFF])
    while len(out) % 4:
        out.append(0)
    return bytes(out)


def chunk(tag, body):
    body.align(4)
    stream = pof0(body.pointers)
    return (tag + struct.pack(">I", len(body.data)) + bytes(body.data) + b"POF0"
            + struct.pack(">I", len(stream)) + stream)


class WNode:
    def __init__(self, flags, pos, angles, scale, model=None, quat=None):
        self.flags = flags
        self.pos = pos
        self.angles = angles     # s32[3], or None with flag 0x400
        self.quat = quat         # (x, y, z, w) with flag 0x400
        self.scale = scale
        self.model = model
        self.children = []


class WModel:
    """vertex_chunks: [(type, flags, index, [(pos, nrm, word)])]; polygons: [op] with op
    one of ("material", word, values), ("texture", word, unit, following),
    ("strip", word, header, [(reversed, [(index, (u, v) or None)])]), ("cache", slot),
    ("recall", slot), ("blend", word)."""

    def __init__(self, vertex_chunks, polygons, center=None, radius=None):
        self.vertex_chunks = vertex_chunks
        self.polygons = polygons
        self.center = center
        self.radius = radius


def bounds(model):
    pts = [p for _, _, _, recs in model.vertex_chunks for p, _, _ in recs]
    if not pts:
        return [0.0, 0.0, 0.0], 0.0
    a = np.array(pts, float)
    c = (a.min(0) + a.max(0)) / 2
    return [float(x) for x in c], float(np.linalg.norm(a - c, axis=1).max())


def vertex_list(b, chunks):
    for vtype, flags, index, records in chunks:
        stride = ninja.VERTEX_TYPES[vtype][0]
        b.u32(vtype | (flags & 0xFF) << 8 | (1 + stride * len(records)) << 16)
        b.u32((index & 0xFFFF) | len(records) << 16)
        for pos, nrm, word in records:
            for v in pos:
                b.f32(v)
            if stride >= 6:
                for v in nrm:
                    b.f32(v)
            if stride in (4, 7):
                b.u32(word or 0)
    b.u32(0xFF)


def polygon_list(b, ops):
    for op in ops:
        kind = op[0]
        if kind == "material":
            _, word, values = op
            b.u16(word)
            b.s16(len(values))
            for v in values:
                b.u16(v)
        elif kind == "texture":
            _, word, unit, following = op
            b.u16(word)
            b.u16(unit)
            if following:
                for v in following:
                    b.u16(v)
        elif kind == "blend":
            b.u16(op[1])
        elif kind == "cache":
            b.u16(0x04 | op[1] << 8)
        elif kind == "recall":
            b.u16(0x05 | op[1] << 8)
        elif kind == "strip":
            _, word, header, strips = op
            uv = (word & 0xFF) != 0x40
            b.u16(word)
            length_at = b.tell()
            b.u16(0)
            b.u16(header)
            for reversed_, corners in strips:
                b.s16(-len(corners) if reversed_ else len(corners))
                for index, pair in corners:
                    b.u16(index)
                    if uv:
                        b.s16(pair[0])
                        b.s16(pair[1])
            length = (b.tell() - length_at) // 2 - 1
            if length > 0xFFFF:
                raise ValueError("strip chunk longer than 65535 units")
            struct.pack_into(">H", b.data, length_at, length)
        else:
            raise ValueError(kind)
    b.u16(0xFF)


def njcm(root_nodes):
    """An "NJCM" chunk of an object tree (the first root at the body's start, its
    siblings after it)."""
    b = Body()
    order = []

    def visit(nodes):
        for n in nodes:
            order.append(n)
            visit(n.children)

    # Siblings are linked; the walk is depth first, so lay nodes out in that order.
    visit(root_nodes)
    at = {}
    for n in order:
        at[id(n)] = b.tell()
        b.data += bytes(0x38 if n.flags & 0x400 else 0x34)
    models = {}
    for n in order:
        if n.model is not None and id(n.model) not in models:
            models[id(n.model)] = b.tell()
            b.data += bytes(0x18)
    lists = {}
    for n in order:
        m = n.model
        if m is None or id(m) in lists:
            continue
        b.align(4)
        vat = b.tell() if m.vertex_chunks else 0
        if m.vertex_chunks:
            vertex_list(b, m.vertex_chunks)
        pat = 0
        if m.polygons:
            b.align(4)
            pat = b.tell()
            polygon_list(b, m.polygons)
        lists[id(m)] = (vat, pat)
    b.align(4)
    # Fill in the nodes and models.
    siblings = {}

    def link(nodes):
        for i, n in enumerate(nodes):
            siblings[id(n)] = nodes[i + 1] if i + 1 < len(nodes) else None
            link(n.children)

    link(root_nodes)
    for n in order:
        o = at[id(n)]
        # The game's tree walkers go down to a node's child unless flag 0x10 is set, and draw
        # its model unless flag 8 is (chunk_cpu_walk_tree_without_motion): a node with no child
        # or no model must say so, or the walk follows a null pointer. The disc's trees all
        # do; a tree whose shape changed in a 3D tool may not.
        flags = n.flags | (0 if n.children else 0x10) | (0 if n.model is not None else 0x08)
        struct.pack_into(">I", b.data, o, flags)
        b.pointer(o + 4, models[id(n.model)] if n.model is not None else 0)
        struct.pack_into(">3f", b.data, o + 8, *n.pos)
        if n.flags & 0x400:
            struct.pack_into(">3f", b.data, o + 0x14, *n.quat[:3])
            struct.pack_into(">f", b.data, o + 0x34, n.quat[3])
        else:
            struct.pack_into(">3i", b.data, o + 0x14, *n.angles)
        struct.pack_into(">3f", b.data, o + 0x20, *n.scale)
        b.pointer(o + 0x2C, at[id(n.children[0])] if n.children else 0)
        sib = siblings[id(n)]
        b.pointer(o + 0x30, at[id(sib)] if sib is not None else 0)
    for n in order:
        m = n.model
        if m is None:
            continue
        o = models[id(m)]
        vat, pat = lists[id(m)]
        b.pointer(o, vat)
        b.pointer(o + 4, pat)
        center, radius = (m.center, m.radius) if m.center is not None else bounds(m)
        struct.pack_into(">4f", b.data, o + 8, *center, radius)
    return chunk(b"NJCM", b)


def njtl(names):
    """An "NJTL" texture list: {names; count}, 12-byte names {file name; attributes;
    texture}, then the strings."""
    b = Body()
    b.u32(0)
    b.u32(len(names))
    table = b.tell()
    b.data += bytes(12 * len(names))
    b.pointer(0, table if names else 0)
    for i, (name, attributes) in enumerate(names):
        b.align(4)
        at = b.tell()
        b.data += name.encode("latin-1") + b"\0"
        b.pointer(table + 12 * i, at)
        struct.pack_into(">I", b.data, table + 12 * i + 4, attributes)
    return chunk(b"NJTL", b)


def nmdm(frames, mtype, interpolation, nodes):
    """An "NMDM" motion. nodes: per node record, a dict channel name -> [(frame,
    values)] for the channels of `mtype` (pos f32[3], ang s32[3], quat f32[4], scale
    f32[3])."""
    present = [c for c in ninja.Motion.CHANNELS if mtype & c[0]]
    n = interpolation & ~0xC0
    if len(present) != n:
        raise ValueError("motion type and channel count disagree")
    b = Body()
    b.u32(0)
    b.u32(frames)
    b.u16(mtype)
    b.u16(interpolation)
    arrays = []
    for node in nodes:
        row = []
        for bit, name, fmt, width in present:
            track = node.get(name)
            if not track:
                row.append((0, 0))
                continue
            b.align(4)
            at = b.tell()
            for frame, values in track:
                b.u32(frame)
                for v in values:
                    (b.f32 if fmt == "f" else b.s32)(v)
            row.append((at, len(track)))
        arrays.append(row)
    b.align(4)
    records = b.tell()
    b.pointer(0, records)
    for row in arrays:
        start = b.tell()
        b.data += bytes(8 * n)
        for slot, (at, count) in enumerate(row):
            b.pointer(start + 4 * slot, at)
            struct.pack_into(">I", b.data, start + 4 * n + 4 * slot, count)
    return chunk(b"NMDM", b)


def nssm(frames, stype, channels, nodes):
    """An "NSSM" shape motion (ninja.ShapeMotion). nodes: per node record, a dict
    "pos"/"nrm" -> [(frame, values)], values an (n, 3) array for every vertex record (or
    normal) of the node's vertex list; tracks in type order (0x10 pos, 0x20 nrm), as
    many as `channels & ~0xC0`. Key arrays share a value array that is the same."""
    names = [name for bit, name in ((0x10, "pos"), (0x20, "nrm")) if stype & bit]
    n = channels & ~0xC0 & 0xFFFF
    if len(names) != n:
        raise ValueError("shape motion type and channel count disagree")
    b = Body()
    b.u32(0)
    b.u32(frames)
    b.u16(stype)
    b.u16(channels)
    arrays = {}
    rows = []
    for node in nodes:
        row = []
        for name in names:
            track = node.get(name)
            if not track:
                row.append((0, 0))
                continue
            ats = []
            for _, values in track:
                raw = np.asarray(values, ">f4").reshape(-1).tobytes()
                if raw not in arrays:
                    b.align(4)
                    arrays[raw] = b.tell()
                    b.data += raw
                ats.append(arrays[raw])
            b.align(4)
            at = b.tell()
            for (frame, _), value_at in zip(track, ats):
                b.u32(frame)
                b.u32(0)
                b.pointer(b.tell() - 4, value_at)
            row.append((at, len(track)))
        rows.append(row)
    b.align(4)
    records = b.tell()
    b.pointer(0, records)
    for row in rows:
        start = b.tell()
        b.data += bytes(8 * n)
        for slot, (at, count) in enumerate(row):
            b.pointer(start + 4 * slot, at)
            struct.pack_into(">I", b.data, start + 4 * n + 4 * slot, count)
    return chunk(b"NSSM", b)


def ncam(frames, channels, flags, tracks):
    """An "NCAM" camera motion (ninja.CameraMotion): the motion header, then one node
    record {u32 keys[n]; u32 counts[n]} with n = flags & 0xF tracks, taken by the
    channels set in `channels` in order. tracks: channel -> [(frame, values)]; channels
    0 (eye) and 6 (target) are 16-byte keys {u32 frame; f32 x, y, z}, 7 and 8 8-byte
    keys {u32 frame; s32 value}."""
    n = flags & 0xF
    order = [c for c in range(12) if channels & (1 << c)][:n]
    if len(order) != n:
        raise ValueError("camera channel mask and track count disagree")
    b = Body()
    b.u32(0)
    b.u32(frames)
    b.u16(channels)
    b.u16(flags)
    row = []
    for channel in order:
        track = tracks.get(channel)
        if not track:
            row.append((0, 0))
            continue
        b.align(4)
        at = b.tell()
        for frame, values in track:
            b.u32(frame)
            if channel in (0, 6):
                for v in values:
                    b.f32(v)
            elif channel in (7, 8):
                b.s32(values[0])
            else:
                raise ValueError(f"camera channel {channel} has no known key layout")
        row.append((at, len(track)))
    b.align(4)
    record = b.tell()
    b.pointer(0, record)
    b.data += bytes(8 * n)
    for slot, (at, count) in enumerate(row):
        b.pointer(record + 4 * slot, at)
        struct.pack_into(">I", b.data, record + 4 * n + 4 * slot, count)
    return chunk(b"NCAM", b)


# --- GVR textures -----------------------------------------------------------------------------


def gvr_rgba8(rgba, global_index):
    """A GVR image in GX RGBA8 (exact, 4 bytes a texel): "GCIX" {8, little-endian;
    global index, big-endian; 4 zero bytes}, "GVRT" {data length; format word 6; width;
    height}, the texels in 4x4 blocks of AR pairs then GB pairs."""
    h, w = rgba.shape[:2]
    ph, pw = (h + 3) // 4 * 4, (w + 3) // 4 * 4
    full = np.zeros((ph, pw, 4), np.uint8)
    full[:h, :w] = rgba
    blocks = full.reshape(ph // 4, 4, pw // 4, 4, 4).transpose(0, 2, 1, 3, 4).reshape(-1, 16, 4)
    out = np.empty((len(blocks), 2, 16, 2), np.uint8)
    out[:, 0, :, 0] = blocks[:, :, 3]
    out[:, 0, :, 1] = blocks[:, :, 0]
    out[:, 1, :, 0] = blocks[:, :, 1]
    out[:, 1, :, 1] = blocks[:, :, 2]
    texels = out.tobytes()
    return (b"GCIX" + struct.pack("<I", 8) + struct.pack(">I", global_index) + bytes(4)
            + b"GVRT" + struct.pack("<I", len(texels) + 8) + struct.pack(">IHH", 0x06, w, h) + texels)


def gvr_new(rgba, global_index, mipmaps=False):
    """A GVR image for a texture the disc does not have: CMPR when its texels are opaque
    or clear (as most of the game's are), RGB5A3 when some are part-transparent. With
    `mipmaps`, every level down to one texel follows the base level, and the format word's
    flag 0x100 says so (render_texture_format_and_size)."""
    alpha = rgba[..., 3]
    fmt = 0xE if np.all((alpha == 0) | (alpha == 255)) else 0x5
    h, w = rgba.shape[:2]
    texels = gx_texture.encode(fmt, rgba)
    level = rgba
    while mipmaps and max(level.shape[:2]) > 1:
        level = gx_texture.downsample(level)
        if fmt == 0xE:      # its texels are one or the other at every size
            level[..., 3] = np.where(level[..., 3] < 128, 0, 255)
        texels += gx_texture.encode(fmt, level)
    word = fmt | (0x100 if mipmaps else 0)
    return (b"GCIX" + struct.pack("<I", 8) + struct.pack(">I", global_index) + bytes(4)
            + b"GVRT" + struct.pack("<I", len(texels) + 8) + struct.pack(">IHH", word, w, h) + texels)


def gvr_like(texture, rgba):
    """`rgba` as a GVR image in the format of the disc's `texture` (a ninja.Texture): the
    same header (global index, format word, flags), palette format and number of mipmap
    levels, so a texture repainted at its size takes the bytes it took on the disc (the
    game's texture heap is 12 MB, shared with scripts and more). Lossy where the format is: CMPR is encoded
    anew, CI4 / CI8 keep the disc's palette when every colour is in it and get a new one
    otherwise. None when the texture cannot be written in its format (an unknown format,
    or a palette kept outside the image), for the caller to store RGBA8 instead."""
    t = texture
    fmt = t.format
    if t.texels is None or fmt not in gx_texture.BLOCKS:
        return None
    pal_size = 0
    if fmt in (8, 9):
        if not t.flags & 0x08:
            return None
        pal_size = 32 if fmt == 8 else 512
    h, w = rgba.shape[:2]
    head = bytearray(t.image[:t.texels - pal_size])
    at = head.find(b"GVRT")
    if at < 0 or w > 0xFFFF or h > 0xFFFF:
        return None
    old_payload = len(t.image) - t.texels
    levels = gx_texture.mip_levels(fmt, t.width, t.height, old_payload)
    palette = b""
    colours = None
    if fmt in (8, 9):
        count = 16 if fmt == 8 else 256
        pf = (t.flags >> 4) & 3
        indices, palette = gx_texture.quantize(rgba, count, pf, t.image[t.texels - pal_size:t.texels])
        colours = gx_texture.palette_colours(palette, pf)
    payload = bytearray()
    level = rgba
    for n in range(levels):
        if colours is not None and n > 0:
            indices = gx_texture.nearest_indices(level, colours)
        payload += gx_texture.encode(fmt, level, indices if colours is not None else None)
        if n + 1 < levels:
            level = gx_texture.downsample(level)
    if (w, h) == (t.width, t.height) and len(payload) < old_payload:
        payload += t.image[t.texels + len(payload):]  # whatever the disc's image kept after its levels
    struct.pack_into(">HH", head, at + 12, w, h)
    struct.pack_into("<I", head, at + 4, 8 + len(palette) + len(payload))
    return bytes(head) + palette + bytes(payload)


# --- model files ------------------------------------------------------------------------------


class Patch:
    """A model file being changed: chunks appended after its model part, words of the
    model part rewritten to point at them, and its texture archive rebuilt."""

    def __init__(self, data):
        self.data = bytearray(data)
        (self.table,) = struct.unpack_from(">I", data, 0x10)
        self.model_end = self.table if self.table else len(data)
        self.extra = bytearray()
        self.words = {}
        self.textures = None

    def append(self, blob, align=32):
        """Place a blob after the model part; returns its file offset."""
        while (self.model_end + len(self.extra)) % align:
            self.extra.append(0)
        at = self.model_end + len(self.extra)
        self.extra += blob
        return at

    def set_word(self, at, value):
        self.words[at] = value & 0xFFFFFFFF

    def set_textures(self, entries):
        """entries: [(name, GVR image bytes)] for the archive."""
        self.textures = entries

    def build_keeping_textures(self):
        """The new file with the texture archive's bytes as they were, moved down by the
        appended chunks; for a change that touches no texture."""
        out = bytearray(self.data[:self.model_end])
        out += self.extra
        for at, value in self.words.items():
            struct.pack_into(">I", out, at, value)
        if self.table:
            out += bytes((self.table - len(out)) % 32)  # keep the images' alignment
            struct.pack_into(">I", out, 0x10, len(out))
            out += self.data[self.table:]
        return bytes(out)

    def build(self, original_textures):
        """The new file: model part, appended chunks, texture table and images."""
        out = bytearray(self.data[:self.model_end])
        out += self.extra
        for at, value in self.words.items():  # words of the model part or of what was appended
            struct.pack_into(">I", out, at, value)
        entries = self.textures if self.textures is not None else [(t.name, t.image) for t in original_textures]
        if entries:
            while len(out) % 32:
                out.append(0)
            table = len(out)
            struct.pack_into(">I", out, 0x10, table)
            out += struct.pack(">I", len(entries))
            for name, image in entries:
                out += name.encode("latin-1")[:0x1F].ljust(0x20, b"\0") + bytes(8) + struct.pack(">I", len(image))
            while len(out) % 32:
                out.append(0)
            for _, image in entries:
                out += image
                while len(out) % 32:
                    out.append(0)
        elif self.table:
            struct.pack_into(">I", out, 0x10, 0)
        return bytes(out)


def archive(members, header=None):
    """A .mlk / .sml archive of (key, data) members after the original's header halfwords,
    laid out as the disc's are: the first member right after the entries (the layout the
    port's skies_battle_archive_to_host takes as well formed), each member 8-byte aligned."""
    head = bytearray(header[:8] if header else struct.pack(">hhhh", -1, -1, 0, -1))
    struct.pack_into(">h", head, 4, len(members))
    out = head + bytes(0x10 * len(members))
    for i, (key, data) in enumerate(members):
        at = len(out)
        struct.pack_into(">iIIi", out, 8 + 0x10 * i, key, at, len(data), -1)
        out += data
        while len(out) % 8:
            out.append(0)
    return bytes(out)
