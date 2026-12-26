"""Decode GameCube (GX) texture data to RGBA, for the textures in a model file's archive.

Formats as the GX hardware stores them (tiled, big-endian): I4, I8, IA4, IA8, RGB565,
RGB5A3, RGBA8, CI4 and CI8 with an IA8 / RGB565 / RGB5A3 palette, and CMPR. The base
level only; mipmaps follow it in the image and are left out.
"""

import numpy as np

# (block width, block height, bytes per block)
BLOCKS = {
    0x0: (8, 8, 32),   # I4
    0x1: (8, 4, 32),   # I8
    0x2: (8, 4, 32),   # IA4
    0x3: (4, 4, 32),   # IA8
    0x4: (4, 4, 32),   # RGB565
    0x5: (4, 4, 32),   # RGB5A3
    0x6: (4, 4, 64),   # RGBA8
    0x8: (8, 8, 32),   # CI4
    0x9: (8, 4, 32),   # CI8
    0xE: (8, 8, 32),   # CMPR
}
NAMES = {0: "I4", 1: "I8", 2: "IA4", 3: "IA8", 4: "RGB565", 5: "RGB5A3", 6: "RGBA8", 8: "CI4",
         9: "CI8", 0xE: "CMPR"}


def base_level_size(fmt, width, height):
    bw, bh, size = BLOCKS[fmt]
    return ((width + bw - 1) // bw) * ((height + bh - 1) // bh) * size


def _untile(values, width, height, bw, bh):
    """Values in block order (blocks left to right, top to bottom, each bw x bh texels
    row by row) to a height x width array (cropped to the size)."""
    pw = (width + bw - 1) // bw * bw
    ph = (height + bh - 1) // bh * bh
    blocks = values.reshape(ph // bh, pw // bw, bh, bw, *values.shape[1:])
    full = blocks.swapaxes(1, 2).reshape(ph, pw, *values.shape[1:])
    return full[:height, :width]


def _expand(v, bits):
    v = v.astype(np.uint32)
    if bits == 3:
        return ((v << 5) | (v << 2) | (v >> 1)).astype(np.uint8)
    if bits == 4:
        return ((v << 4) | v).astype(np.uint8)
    if bits == 5:
        return ((v << 3) | (v >> 2)).astype(np.uint8)
    if bits == 6:
        return ((v << 2) | (v >> 4)).astype(np.uint8)
    return v.astype(np.uint8)


def _rgb565(v):
    out = np.empty(v.shape + (4,), np.uint8)
    out[..., 0] = _expand((v >> 11) & 31, 5)
    out[..., 1] = _expand((v >> 5) & 63, 6)
    out[..., 2] = _expand(v & 31, 5)
    out[..., 3] = 255
    return out


def _rgb5a3(v):
    v = v.astype(np.uint32)
    opaque = (v & 0x8000) != 0
    out = np.empty(v.shape + (4,), np.uint8)
    for i, (s5, s4) in enumerate(((10, 8), (5, 4), (0, 0))):
        out[..., i] = np.where(opaque, _expand((v >> s5) & 31, 5), _expand((v >> s4) & 15, 4))
    out[..., 3] = np.where(opaque, 255, _expand((v >> 12) & 7, 3))
    return out


def _ia8(v):
    out = np.empty(v.shape + (4,), np.uint8)
    out[..., 0] = out[..., 1] = out[..., 2] = v & 0xFF
    out[..., 3] = v >> 8
    return out


def palette_colours(palette, fmt):
    """A palette of big-endian 16-bit entries: 0 IA8, 1 RGB565, 2 RGB5A3."""
    v = np.frombuffer(palette, ">u2")
    return (_ia8, _rgb565, _rgb5a3)[fmt](v)


def _cmpr(data, width, height):
    raw = np.frombuffer(data, np.uint8).reshape(-1, 8)  # DXT1 blocks: 4 per 8x8 tile
    c0 = raw[:, 0].astype(np.uint32) << 8 | raw[:, 1]
    c1 = raw[:, 2].astype(np.uint32) << 8 | raw[:, 3]
    bits = (raw[:, 4].astype(np.uint32) << 24 | raw[:, 5].astype(np.uint32) << 16
            | raw[:, 6].astype(np.uint32) << 8 | raw[:, 7])
    p0 = _rgb565(c0).astype(np.int32)
    p1 = _rgb565(c1).astype(np.int32)
    four = (c0 > c1)[:, None]
    pal = np.empty((len(raw), 4, 4), np.int32)
    pal[:, 0] = p0
    pal[:, 1] = p1
    # GX blends 3/8 and 5/8 as Dolphin does: (2a+b)/3 and (a+2b)/3 in the 4-colour mode.
    pal[:, 2] = np.where(four, (2 * p0 + p1) // 3, (p0 + p1) // 2)
    pal[:, 3] = np.where(four, (p0 + 2 * p1) // 3, 0)
    pal[:, 2, 3] = 255
    pal[:, 3, 3] = np.where(four[:, 0], 255, 0)
    shifts = 30 - 2 * np.arange(16, dtype=np.uint32)
    idx = (bits[:, None] >> shifts[None, :]) & 3          # (blocks, 16) row by row
    texels = np.take_along_axis(pal, idx[:, :, None].repeat(4, 2), 1).astype(np.uint8)
    # Blocks: 8x8 tiles made of 2x2 sub-blocks of 4x4.
    pw = (width + 7) // 8 * 8
    ph = (height + 7) // 8 * 8
    t = texels.reshape(ph // 8, pw // 8, 2, 2, 4, 4, 4)       # ty tx sy sx y x c
    t = t.transpose(0, 2, 4, 1, 3, 5, 6).reshape(ph, pw, 4)
    return t[:height, :width]


def decode(fmt, width, height, data, palette=None, palette_format=2):
    """RGBA uint8 array (height, width, 4) of a GX image's base level."""
    size = base_level_size(fmt, width, height)
    data = bytes(data[:size])
    if len(data) < size:
        data = data + bytes(size - len(data))
    bw, bh, _ = BLOCKS[fmt]
    if fmt == 0xE:
        return _cmpr(data, width, height)
    b = np.frombuffer(data, np.uint8)
    if fmt in (0x0, 0x8):
        v = np.empty(len(b) * 2, np.uint8)
        v[0::2] = b >> 4
        v[1::2] = b & 15
    elif fmt in (0x1, 0x2, 0x9):
        v = b
    elif fmt in (0x3, 0x4, 0x5):
        v = np.frombuffer(data, ">u2")
    elif fmt == 0x6:
        # RGBA8: each 4x4 block is 32 bytes of AR pairs, then 32 of GB pairs.
        blk = b.reshape(-1, 2, 16, 2)
        a, r = blk[:, 0, :, 0], blk[:, 0, :, 1]
        g, bb = blk[:, 1, :, 0], blk[:, 1, :, 1]
        rgba = np.stack([r, g, bb, a], -1).reshape(-1, 4)
        return _untile(rgba, width, height, 4, 4)
    else:
        raise ValueError(f"GX format {fmt:#x}")
    t = _untile(v, width, height, bw, bh)
    if fmt == 0x0:
        g = _expand(t, 4)
        return np.stack([g, g, g, g], -1)
    if fmt == 0x1:
        return np.stack([t, t, t, t], -1)
    if fmt == 0x2:
        i = _expand(t & 15, 4)
        a = _expand(t >> 4, 4)
        return np.stack([i, i, i, a], -1)
    if fmt == 0x3:
        return _ia8(t)
    if fmt == 0x4:
        return _rgb565(t)
    if fmt == 0x5:
        return _rgb5a3(t)
    # CI4 / CI8
    if palette is None:
        g = (t * (255 // (15 if fmt == 0x8 else 255))).astype(np.uint8)
        return np.stack([g, g, g, np.full_like(g, 255)], -1)
    colours = palette_colours(palette, palette_format)
    return colours[np.minimum(t, len(colours) - 1)]


# --- Encoding -----------------------------------------------------------------------------
#
# The importer stores an edited texture in the format the disc's has, so the file's
# textures take the memory they took on the disc: the game's texture heap holds 12 MB,
# and an archive that outgrows it stops caching textures part way (the first test
# of a mod, 2026-11-18, stored 158 repainted textures as RGBA8, six times the disc's
# CMPR, and the field crashed on the texture that did not fit).


def _tile(rgba_like, bw, bh):
    """A height x width (x c) array to block order (the inverse of _untile), padded with
    the edge texels to whole blocks."""
    h, w = rgba_like.shape[:2]
    ph, pw = (h + bh - 1) // bh * bh, (w + bw - 1) // bw * bw
    if (ph, pw) != (h, w):
        pad = [(0, ph - h), (0, pw - w)] + [(0, 0)] * (rgba_like.ndim - 2)
        rgba_like = np.pad(rgba_like, pad, mode="edge")
    rest = rgba_like.shape[2:]
    blocks = rgba_like.reshape(ph // bh, bh, pw // bw, bw, *rest).swapaxes(1, 2)
    return blocks.reshape(-1, *rest)


def _bits(v, bits):
    """8-bit channel values to `bits` bits, rounded so _expand gives back the nearest."""
    return (v.astype(np.uint32) * ((1 << bits) - 1) + 127) // 255


def _to_rgb565(rgb):
    return (_bits(rgb[..., 0], 5) << 11) | (_bits(rgb[..., 1], 6) << 5) | _bits(rgb[..., 2], 5)


def _to_rgb5a3(rgba):
    opaque = rgba[..., 3] >= 0xF0
    a5 = 0x8000 | (_bits(rgba[..., 0], 5) << 10) | (_bits(rgba[..., 1], 5) << 5) | _bits(rgba[..., 2], 5)
    a3 = ((_bits(rgba[..., 3], 3) << 12) | (_bits(rgba[..., 0], 4) << 8) | (_bits(rgba[..., 1], 4) << 4)
          | _bits(rgba[..., 2], 4))
    return np.where(opaque, a5, a3).astype(np.uint32)


def _to_ia8(rgba):
    i = (rgba[..., 0].astype(np.uint32) * 77 + rgba[..., 1].astype(np.uint32) * 150
         + rgba[..., 2].astype(np.uint32) * 29 + 128) >> 8
    return (rgba[..., 3].astype(np.uint32) << 8) | i


def _luma(rgba):
    return ((rgba[..., 0].astype(np.uint32) * 77 + rgba[..., 1].astype(np.uint32) * 150
             + rgba[..., 2].astype(np.uint32) * 29 + 128) >> 8).astype(np.uint8)


def _cmpr_palette(c0, c1):
    p0 = _rgb565(c0).astype(np.int32)[:, :3]
    p1 = _rgb565(c1).astype(np.int32)[:, :3]
    four = (c0 > c1)[:, None]
    pal = np.empty((len(c0), 4, 3), np.int32)
    pal[:, 0], pal[:, 1] = p0, p1
    pal[:, 2] = np.where(four, (2 * p0 + p1) // 3, (p0 + p1) // 2)
    pal[:, 3] = np.where(four, (p0 + 2 * p1) // 3, 0)
    return pal, four[:, 0]


def _cmpr_pick(rgb, clear, c0, c1):
    """Each texel's palette entry, and the block's squared error."""
    pal, four = _cmpr_palette(c0, c1)
    dist = ((rgb[:, :, None, :] - pal[:, None, :, :]) ** 2).sum(-1)  # blocks, 16, 4
    dist[:, :, 3] = np.where(four[:, None], dist[:, :, 3], 1 << 40)    # entry 3 is clear in 3-colour
    idx = np.argmin(dist, 2)
    idx = np.where(clear & ~four[:, None], 3, idx)
    err = np.where(clear, 0, np.take_along_axis(dist, idx[:, :, None], 2)[:, :, 0]).sum(1)
    return idx.astype(np.uint32), err


def _cmpr_endpoints(e0, e1, three):
    """565 endpoints for the mode: four colours need c0 > c1, three (a clear texel) c0 <= c1."""
    c0, c1 = _to_rgb565(np.clip(np.rint(e0), 0, 255)), _to_rgb565(np.clip(np.rint(e1), 0, 255))
    swap = np.where(three, c0 > c1, c0 < c1)
    c0, c1 = np.where(swap, c1, c0), np.where(swap, c0, c1)
    same = (c0 == c1) & ~three
    c1 = np.where(same & (c0 > 0), c0 - 1, c1)
    c0 = np.where(same & (c0 == 0), 1, c0)
    return c0.astype(np.uint32), c1.astype(np.uint32)


def _encode_cmpr(rgba):
    """DXT1 as GX stores it: 8x8 tiles of four 4x4 blocks, colours big-endian, two bits a
    texel from the high bits down. Endpoints span each block's colours along their
    principal axis, then are refitted by least squares to the texels' choices (kept where
    that lowers the error); a block with a texel under half alpha uses the three-colour
    mode, whose fourth entry is clear."""
    h, w = rgba.shape[:2]
    ph, pw = (h + 7) // 8 * 8, (w + 7) // 8 * 8
    full = np.pad(rgba, [(0, ph - h), (0, pw - w), (0, 0)], mode="edge") if (ph, pw) != (h, w) else rgba
    # ty, sy, y, tx, sx, x, c -> ty, tx, sy, sx, y, x, c: blocks in GX order, 16 texels each.
    t = full.reshape(ph // 8, 2, 4, pw // 8, 2, 4, 4).transpose(0, 3, 1, 4, 2, 5, 6).reshape(-1, 16, 4)
    rgb = t[:, :, :3].astype(np.int64)
    clear = t[:, :, 3] < 128
    three = clear.any(1)
    weight = (~clear).astype(np.float64)[:, :, None]
    count = np.maximum(weight.sum(1), 1)
    mean = (rgb * weight).sum(1) / count
    centred = (rgb - mean[:, None, :]) * weight
    cov = np.einsum("bni,bnj->bij", centred, centred)
    axis = np.ones((len(t), 3))
    for _ in range(8):
        axis = np.einsum("bij,bj->bi", cov, axis)
        axis /= np.maximum(np.linalg.norm(axis, axis=1, keepdims=True), 1e-12)
    proj = np.einsum("bnc,bc->bn", rgb - mean[:, None, :], axis)
    big = 1e9
    pmax = np.where(clear, -big, proj).max(1)
    pmin = np.where(clear, big, proj).min(1)
    pmax = np.where(pmax == -big, 0, pmax)
    pmin = np.where(pmin == big, 0, pmin)
    c0, c1 = _cmpr_endpoints(mean + axis * pmax[:, None], mean + axis * pmin[:, None], three)
    idx, err = _cmpr_pick(rgb, clear, c0, c1)
    for _ in range(2):
        # Least squares: texel = a*e0 + b*e1 with (a, b) from its entry.
        four = c0 > c1
        a_of = np.where(four[:, None], np.array([1, 0, 2 / 3, 1 / 3])[idx], np.array([1, 0, 0.5, 0])[idx])
        a_of = np.where(clear, 0, a_of)
        b_of = np.where(clear, 0, 1 - a_of)
        aa, bb, ab = (a_of * a_of).sum(1), (b_of * b_of).sum(1), (a_of * b_of).sum(1)
        ax = (a_of[:, :, None] * rgb).sum(1)
        bx = (b_of[:, :, None] * rgb).sum(1)
        det = aa * bb - ab * ab
        ok = np.abs(det) > 1e-9
        d = np.where(ok, det, 1)[:, None]
        e0 = (ax * bb[:, None] - bx * ab[:, None]) / d
        e1 = (bx * aa[:, None] - ax * ab[:, None]) / d
        n0, n1 = _cmpr_endpoints(e0, e1, three)
        nidx, nerr = _cmpr_pick(rgb, clear, n0, n1)
        better = ok & (nerr < err)
        c0, c1 = np.where(better, n0, c0), np.where(better, n1, c1)
        idx = np.where(better[:, None], nidx, idx)
        err = np.where(better, nerr, err)
    shifts = 30 - 2 * np.arange(16, dtype=np.uint32)
    bits = (idx << shifts).sum(1).astype(np.uint32)
    out = np.empty((len(t), 8), np.uint8)
    out[:, 0], out[:, 1] = c0 >> 8, c0 & 0xFF
    out[:, 2], out[:, 3] = c1 >> 8, c1 & 0xFF
    for k in range(4):
        out[:, 4 + k] = (bits >> (24 - 8 * k)) & 0xFF
    return out.tobytes()


def _palette_entries(colours, palette_format):
    if palette_format == 0:
        return _to_ia8(colours)
    if palette_format == 1:
        return _to_rgb565(colours)
    return _to_rgb5a3(colours)


def quantize(rgba, count, palette_format, palette=None):
    """(indices height x width, palette bytes) for a CI4 / CI8 image. When every colour
    of the image is in `palette` (the disc's, as decoded), that palette is kept and the
    indices are exact; otherwise a new palette of `count` colours is made."""
    h, w = rgba.shape[:2]
    if palette is not None:
        colours = palette_colours(palette, palette_format)
        key = lambda c: (c[..., 0].astype(np.uint32) << 24) | (c[..., 1].astype(np.uint32) << 16) | (
            c[..., 2].astype(np.uint32) << 8) | c[..., 3]
        keys = key(colours)
        order = {}
        for i, k in enumerate(keys.tolist()):
            order.setdefault(k, i)
        pixels = key(rgba.reshape(-1, 4)).tolist()
        if all(p in order for p in pixels):
            return np.array([order[p] for p in pixels], np.uint32).reshape(h, w), bytes(palette)
    from PIL import Image
    img = Image.fromarray(np.ascontiguousarray(rgba), "RGBA")
    q = img.quantize(colors=count, method=Image.Quantize.FASTOCTREE, dither=Image.Dither.NONE)
    pal = np.array(q.getpalette(rawmode="RGBA")[:4 * count], np.uint8).reshape(-1, 4)
    pal = np.vstack([pal, np.zeros((count - len(pal), 4), np.uint8)]) if len(pal) < count else pal
    entries = _palette_entries(pal, palette_format).astype(">u2")
    return np.array(q, np.uint32), entries.tobytes()


def encode(fmt, rgba, indices=None):
    """A GX image's base level from RGBA uint8 (height, width, 4); CI4 / CI8 take their
    `indices` (from quantize) instead."""
    bw, bh, _ = BLOCKS[fmt]
    if fmt == 0xE:
        return _encode_cmpr(rgba)
    if fmt == 0x6:
        t = _tile(rgba, 4, 4).reshape(-1, 16, 4)
        out = np.empty((len(t), 2, 16, 2), np.uint8)
        out[:, 0, :, 0], out[:, 0, :, 1] = t[:, :, 3], t[:, :, 0]
        out[:, 1, :, 0], out[:, 1, :, 1] = t[:, :, 1], t[:, :, 2]
        return out.tobytes()
    if fmt in (0x8, 0x9):
        v = _tile(indices, bw, bh)
    elif fmt == 0x0:
        v = _bits(_tile(_luma(rgba), bw, bh), 4)
    elif fmt == 0x1:
        v = _tile(_luma(rgba), bw, bh)
    elif fmt == 0x2:
        v = (_bits(_tile(rgba[..., 3], bw, bh), 4) << 4) | _bits(_tile(_luma(rgba), bw, bh), 4)
    elif fmt == 0x3:
        return _to_ia8(_tile(rgba, bw, bh)).astype(">u2").tobytes()
    elif fmt == 0x4:
        return _to_rgb565(_tile(rgba, bw, bh)).astype(">u2").tobytes()
    elif fmt == 0x5:
        return _to_rgb5a3(_tile(rgba, bw, bh)).astype(">u2").tobytes()
    else:
        raise ValueError(f"GX format {fmt:#x}")
    if fmt in (0x0, 0x8):
        v = v.astype(np.uint8)
        return ((v[0::2] << 4) | v[1::2]).astype(np.uint8).tobytes()
    return v.astype(np.uint8).tobytes()


def mip_levels(fmt, width, height, payload_size):
    """How many levels (base included) a payload of `payload_size` bytes holds: the base
    level, then each half the size, as long as whole levels fit."""
    levels, used, w, h = 0, 0, width, height
    while w >= 1 and h >= 1:
        size = base_level_size(fmt, w, h)
        if used + size > payload_size:
            break
        used += size
        levels += 1
        if w == 1 and h == 1:
            break
        w, h = max(1, w // 2), max(1, h // 2)
    return max(levels, 1)


def downsample(rgba):
    """Half size by averaging 2x2 texels (premultiplied by alpha)."""
    h, w = rgba.shape[:2]
    h2, w2 = max(1, h // 2), max(1, w // 2)
    f = rgba[:h2 * 2 if h > 1 else 1, :w2 * 2 if w > 1 else 1].astype(np.float64)
    f = f.reshape(h2, f.shape[0] // h2, w2, f.shape[1] // w2, 4)
    a = f[..., 3:4]
    rgb = (f[..., :3] * a).sum((1, 3))
    asum = a.sum((1, 3))
    out = np.empty((h2, w2, 4))
    out[..., :3] = np.where(asum > 0, rgb / np.maximum(asum, 1e-9), f[..., :3].mean((1, 3)))
    out[..., 3:] = asum / (f.shape[1] * f.shape[3])
    return np.clip(np.rint(out), 0, 255).astype(np.uint8)


def nearest_indices(rgba, colours):
    """Each texel's nearest palette entry (squared RGBA distance)."""
    flat = rgba.reshape(-1, 1, 4).astype(np.int32)
    best = np.zeros(len(flat), np.uint32)
    best_d = np.full(len(flat), 1 << 40, np.int64)
    for i, c in enumerate(colours.astype(np.int32)):
        d = ((flat[:, 0, :] - c) ** 2).sum(1)
        better = d < best_d
        best[better], best_d[better] = i, d[better]
    return best.reshape(rgba.shape[:2])
