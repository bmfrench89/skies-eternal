"""Write a glTF exported by gltf_export.py, edited or not, back into its model file.

The glTF's scene names the records and model references it came from (node extras
`record` and `model_reference`), and its animations the motions (`<record>.motion<n>.
model<k>`). For each model reference and motion whose content differs from a fresh
export of the original file (or for all of them with rebuild=True), a new chunk is
written after the model part and the reference or motion list item is pointed at it;
everything else keeps its original bytes. Images that differ from the decoded original
texture replace it (as GX RGBA8, which is exact); images with new names are added.

How the geometry is written:
  - a tree exported as one mesh per node: each node's model gets one vertex chunk (0x2A
    with vertex colours, else 0x29) in the node's own space and its triangles as
    three-vertex strips, after a material chunk and a texture chunk for each primitive;
  - a skinned tree: each vertex bound to one joint is written by that joint's node
    (0x29, a run of buffer indices per node), each vertex shared between joints by every
    joint's node as a weighted chunk (0x2C: the first starts it, the others add to it),
    and all triangles are drawn by the last node of the walk, when every vertex is
    complete, as the game's own characters cache their strips for (op 4/5).
Cameras are not written back.
"""

import ast
import hashlib
import json
import math
import re
import struct

import numpy as np

import gltf_export
import gx_texture
import ninja
import ninja_write

BUFFER_BYTES = 0x80000   # the vertex buffer boot.c allocates (effect_system_reset)

# --- reading glTF --------------------------------------------------------------------------------

COMPONENT = {5120: np.int8, 5121: np.uint8, 5122: np.int16, 5123: np.uint16, 5125: np.uint32, 5126: np.float32}
WIDTH = {"SCALAR": 1, "VEC2": 2, "VEC3": 3, "VEC4": 4, "MAT4": 16}


class Glb:
    def __init__(self, data):
        if data[:4] != b"glTF":
            raise ValueError("not a binary glTF (.glb)")
        if len(data) < 20 or len(data) < struct.unpack_from("<I", data, 8)[0]:
            raise ValueError("the .glb is cut short")
        (jlen,) = struct.unpack_from("<I", data, 12)
        self.j = json.loads(data[20:20 + jlen])
        self.bin = b""
        at = 20 + jlen
        if at + 8 <= len(data):
            (blen,) = struct.unpack_from("<I", data, at)
            self.bin = data[at + 8:at + 8 + blen]
        self.nodes = self.j.get("nodes", [])
        self.parent = {}
        for i, n in enumerate(self.nodes):
            for c in n.get("children", []):
                self.parent[c] = i

    def glb(self):
        """The (possibly edited) glTF as .glb bytes again."""
        j = json.dumps(self.j, separators=(",", ":")).encode()
        j += b" " * (-len(j) % 4)
        b = bytes(self.bin) + b"\0" * (-len(self.bin) % 4)
        out = struct.pack("<4sII", b"glTF", 2, 12 + 8 + len(j) + (8 + len(b) if b else 0))
        out += struct.pack("<I4s", len(j), b"JSON") + j
        if b:
            out += struct.pack("<I4s", len(b), b"BIN\0") + b
        return out

    def view_bytes(self, index):
        v = self.j["bufferViews"][index]
        return self.bin[v.get("byteOffset", 0):v.get("byteOffset", 0) + v["byteLength"]]

    def accessor(self, index):
        a = self.j["accessors"][index]
        dtype = np.dtype(COMPONENT[a["componentType"]]).newbyteorder("<")
        width = WIDTH[a["type"]]
        count = a["count"]
        if "bufferView" not in a:
            out = np.zeros((count, width), dtype)
        else:
            v = self.j["bufferViews"][a["bufferView"]]
            start = v.get("byteOffset", 0) + a.get("byteOffset", 0)
            stride = v.get("byteStride", 0) or dtype.itemsize * width
            raw = np.frombuffer(self.bin, np.uint8, count=(count - 1) * stride + dtype.itemsize * width if count else 0,
                                offset=start)
            out = np.lib.stride_tricks.as_strided(raw, (count, width * dtype.itemsize), (stride, 1)).copy()
            out = out.view(dtype).reshape(count, width)
        sparse = a.get("sparse")
        if sparse:
            # Blender writes morph targets this way: the listed elements replace zeros (or
            # the bufferView's values).
            n = sparse["count"]
            ix = sparse["indices"]
            it = np.dtype(COMPONENT[ix["componentType"]]).newbyteorder("<")
            iv = self.j["bufferViews"][ix["bufferView"]]
            indices = np.frombuffer(self.bin, it, count=n, offset=iv.get("byteOffset", 0) + ix.get("byteOffset", 0))
            vx = sparse["values"]
            vv = self.j["bufferViews"][vx["bufferView"]]
            values = np.frombuffer(self.bin, dtype, count=n * width,
                                   offset=vv.get("byteOffset", 0) + vx.get("byteOffset", 0)).reshape(n, width)
            out = out.copy()
            out[indices.astype(int)] = values
        if a.get("normalized"):
            out = out.astype(np.float64) / float(np.iinfo(dtype).max)
        return out

    def image_rgba(self, index):
        from PIL import Image
        import io
        img = self.j["images"][index]
        if "bufferView" not in img:
            raise ValueError(f"image {img.get('name')} is not embedded in the .glb")
        picture = Image.open(io.BytesIO(self.view_bytes(img["bufferView"])))
        if picture.mode.startswith("I"):        # 16 bits of grey, which Pillow would cut off at 255
            picture = Image.fromarray((np.asarray(picture) // 257).astype(np.uint8))
        return np.array(picture.convert("RGBA"))

    def trs(self, i):
        n = self.nodes[i]
        if "matrix" in n:
            m = np.array(n["matrix"], float).reshape(4, 4).T
            t = list(m[:3, 3])
            s = [float(np.linalg.norm(m[:3, k])) for k in range(3)]
            r = gltf_export.quat_of(m @ np.diag([1 / (x or 1) for x in s] + [1]))
            return t, r, s
        return (list(n.get("translation", [0, 0, 0])), list(n.get("rotation", [0, 0, 0, 1])),
                list(n.get("scale", [1, 1, 1])))


# --- angles ---------------------------------------------------------------------------------------


def angles_of(q, other_order, near=None):
    """Ninja angles (s32, 0x10000 a turn) whose rotation (gltf_export.m_euler) is the
    quaternion's: of the two solutions (and, at gimbal lock, the line of them), the one
    nearest `near`, each angle taken in the turn nearest it."""
    m = gltf_export.m_quat(q)
    keep = None if near is None else near[1 if other_order else 0] * gltf_export.ANGLE
    if other_order:   # Ry Rx Rz: x in the middle, y kept at gimbal lock
        c = math.hypot(m[1, 0], m[1, 1])
        x = math.atan2(-m[1, 2], c)
        if c > 1e-6:
            y, z = math.atan2(m[0, 2], m[2, 2]), math.atan2(m[1, 0], m[1, 1])
            candidates = [(x, y, z), (math.pi - x, y + math.pi, z + math.pi)]
        else:
            y = keep or 0.0
            z = y - math.atan2(m[0, 1], m[0, 0]) if x > 0 else math.atan2(-m[0, 1], m[0, 0]) - y
            candidates = [(x, y, z)]
    else:             # Rz Ry Rx: y in the middle, x kept at gimbal lock
        c = math.hypot(m[2, 1], m[2, 2])
        y = math.atan2(-m[2, 0], c)
        if c > 1e-6:
            x, z = math.atan2(m[2, 1], m[2, 2]), math.atan2(m[1, 0], m[0, 0])
            candidates = [(x, y, z), (x + math.pi, math.pi - y, z + math.pi)]
        else:
            x = keep or 0.0
            z = x - math.atan2(m[0, 1], m[1, 1]) if y > 0 else math.atan2(-m[0, 1], m[1, 1]) - x
            candidates = [(x, y, z)]
    best = None
    for cand in candidates:
        units = [a / gltf_export.ANGLE for a in cand]
        if near is not None:
            units = [u + 65536.0 * round((n - u) / 65536.0) for u, n in zip(units, near)]
        units = [int(round(u)) for u in units]
        cost = sum(abs(u - n) for u, n in zip(units, near)) if near is not None else 0
        if best is None or cost < best[0]:
            best = (cost, units)
    return best[1]


def same_rotation(q, angles, other_order, tolerance=1e-5):
    p = gltf_export.euler_quat(angles, other_order)
    return abs(abs(float(np.dot(p, q))) - 1.0) < tolerance


# --- fingerprints: what changed --------------------------------------------------------------------


def _digest(*parts):
    h = hashlib.sha1()
    for p in parts:
        h.update(p if isinstance(p, bytes) else json.dumps(p, sort_keys=True).encode())
    return h.hexdigest()


def subtree_fingerprint(g, root):
    """A digest of everything under a node: transforms, meshes (accessor bytes),
    materials, skins and image bytes."""
    parts = []

    def acc(i):
        a = g.j["accessors"][i]
        return g.accessor(i).tobytes() + json.dumps({k: a[k] for k in ("componentType", "type", "count")}).encode()

    def visit(i):
        n = g.nodes[i]
        parts.append({k: n.get(k) for k in ("translation", "rotation", "scale", "matrix", "extras")})
        if "mesh" in n:
            for p in g.j["meshes"][n["mesh"]]["primitives"]:
                for name in sorted(p["attributes"]):
                    parts.append(acc(p["attributes"][name]))
                parts.append(acc(p["indices"]) if "indices" in p else b"")
                mat = g.j["materials"][p["material"]] if "material" in p else {}
                parts.append(json.dumps({k: v for k, v in mat.items() if k != "name"}, sort_keys=True,
                                        default=str).encode())
                tex = mat.get("pbrMetallicRoughness", {}).get("baseColorTexture")
                if tex:
                    t = g.j["textures"][tex["index"]]
                    parts.append(json.dumps(g.j["samplers"][t["sampler"]] if "sampler" in t else {}).encode())
                    img = g.j["images"][t["source"]]
                    parts.append(g.view_bytes(img["bufferView"]))
        if "skin" in n:
            s = g.j["skins"][n["skin"]]
            parts.append(acc(s["inverseBindMatrices"]))
            parts.append(json.dumps(s["joints"]).encode())
        for c in n.get("children", []):
            visit(c)

    visit(root)
    return _digest(*parts)


def animation_fingerprint(g, anim):
    parts = []
    for ch in anim["channels"]:
        s = anim["samplers"][ch["sampler"]]
        parts.append(json.dumps(ch["target"]).encode())
        parts.append(g.accessor(s["input"]).tobytes())
        parts.append(g.accessor(s["output"]).tobytes())
        parts.append(s.get("interpolation", "LINEAR").encode())
    return _digest(*parts)


# --- geometry --------------------------------------------------------------------------------------


def wrap_bits(sampler):
    bits = 0
    s = sampler.get("wrapS", 10497)
    t = sampler.get("wrapT", 10497)
    bits |= 0x2000 if s == 33071 else 0x8000 if s == 33648 else 0
    bits |= 0x1000 if t == 33071 else 0x4000 if t == 33648 else 0
    return bits


def sampler_bits(word):
    """The S and T wrap a texture chunk word gives (material_bind_list_texture: clamp
    before mirror before repeat)."""
    s = 0 if word & 0x2000 else 2 if word & 0x8000 else 1
    t = 0 if word & 0x1000 else 2 if word & 0x4000 else 1
    return s, t


def colour_units(rgba):
    """The two units of a material colour (material_apply_material_chunk's byte order)."""
    r, g, b, a = (int(round(max(0.0, min(1.0, c)) * 255)) for c in rgba)
    return [b << 8 | g, r << 8 | a]


class Textures:
    """The texture archive and a model reference's texture list being rebuilt."""

    def __init__(self, mf, g, exact=False):
        self.mf = mf
        self.g = g
        self.exact = exact
        self.entries = [(t.name, t.image) for t in mf.textures]
        self.index = {t.name.lower(): i for i, t in reversed(list(enumerate(mf.textures)))}
        self.decoded = {}
        self.changed = False
        self.done = {}

    def original_rgba(self, i):
        if i not in self.decoded:
            t = self.mf.textures[i]
            if t.format not in gx_texture.BLOCKS:
                self.decoded[i] = None
            else:
                palette = None
                if t.format in (8, 9) and t.flags & 0x08:
                    palette = t.image[t.texels - (32 if t.format == 8 else 512):t.texels]
                self.decoded[i] = gx_texture.decode(t.format, t.width, t.height, t.image[t.texels:], palette,
                                                    (t.flags >> 4) & 3)
        return self.decoded[i]

    def use(self, image_index):
        """The archive name of a glTF image, adding or replacing the archive entry when
        its pixels are new."""
        if image_index in self.done:
            return self.done[image_index]
        img = self.g.j["images"][image_index]
        name = img.get("name") or f"img{image_index:04d}"
        rgba = self.g.image_rgba(image_index)
        i = self.index.get(name.lower())
        if i is not None:
            orig = self.original_rgba(i)
            if orig is None or orig.shape != rgba.shape or not np.array_equal(orig, rgba):
                t = self.mf.textures[i]
                image = None if self.exact else ninja_write.gvr_like(t, rgba)
                if image is None:
                    image = ninja_write.gvr_rgba8(rgba, t.global_index or 0)
                self.entries[i] = (t.name, image)
                self.changed = True
        else:
            gindex = 0x7F000000 | int(hashlib.sha1(name.encode()).hexdigest()[:6], 16)
            image = ninja_write.gvr_rgba8(rgba, gindex) if self.exact else ninja_write.gvr_new(rgba, gindex)
            self.entries.append((name, image))
            self.index[name.lower()] = len(self.entries) - 1
            self.changed = True
        self.done[image_index] = name
        return name


def _material_extras(g, prim):
    if "material" not in prim:
        return {}
    return g.j["materials"][prim["material"]].get("extras") or {}


def _chunk_extra(value):
    """A raw chunk from material extras: a flat list of numbers (or the nested form, or
    either as text, which some tools turn lists into)."""
    if isinstance(value, str):
        try:
            value = ast.literal_eval(value)
        except (ValueError, SyntaxError):
            return None
    if not value:
        return None
    flat = []
    for v in value:
        if isinstance(v, (list, tuple)):
            flat.extend(int(x) for x in v)
        elif v is not None:
            flat.append(int(v))
    return flat


class PrimitiveOps:
    """The material, texture and strip chunks of one glTF primitive."""

    def __init__(self, g, textures, names, prim):
        self.g = g
        mat = g.j["materials"][prim["material"]] if "material" in prim else {}
        ex = mat.get("extras", {}) or {}
        pbr = mat.get("pbrMetallicRoughness", {})
        base = pbr.get("baseColorFactor", [1, 1, 1, 1])
        tex = pbr.get("baseColorTexture")
        self.textured = tex is not None and "TEXCOORD_0" in prim["attributes"]
        if self.textured and texture_coordinates(g, prim, tex) is None:
            raise ValueError(f"material {mat.get('name')}: its picture lies by a UV map that the mesh does not have")
        self.ops = []
        # Material chunk: the original's when its colours still say the same.
        diffuse = ex.get("diffuse") or [255, 255, 255, 255]
        if "COLOR_0" in prim["attributes"] or ex.get("draws_nothing") or (ex.get("multiply") and not self.textured):
            # (A material that draws nothing shows clear, and a multiply as black over;
            # its colour stays the chunk's, in extras.)
            want = [c / 255.0 for c in diffuse]
        elif self.textured:
            want = [diffuse[0] / 255.0, diffuse[1] / 255.0, diffuse[2] / 255.0, base[3]]
        else:
            want = base
        raw = _chunk_extra(ex.get("material_chunk"))
        units = colour_units(want)
        # The blend the strips draw with: a blend op (1) after the last material chunk
        # can have changed it, so the material chunk written carries it.
        blend = (4, 5)
        if ex.get("blend"):
            src, dst = ex["blend"]
            # The source slot's names (gltf_export.BLEND_SRC); older exports used the
            # destination slot's for both, which differ only at 2 and 3.
            blend = (gltf_export.BLEND_SRC.index(src) if src in gltf_export.BLEND_SRC else gltf_export.BLEND.index(src),
                     gltf_export.BLEND.index(dst))
        if raw and len(raw) >= 3 and raw[0] & 0xFF in range(0x10, 0x40) and ((raw[0] & 0xFF) - 0x10) & 1:
            word, values = raw[0], list(raw[1:])
            values[0:2] = units
        else:
            word, values = 0x11, units
        word = (word & ~0x3F00) | blend[0] << 11 | blend[1] << 8
        self.ops.append(("material", word, values))
        # Texture chunk.
        self.texture_name = None
        if self.textured:
            t = g.j["textures"][tex["index"]]
            name = textures.use(t["source"])
            self.texture_name = name
            if name not in names:
                names.append(name)
            tid = names.index(name)
            sampler = g.j["samplers"][t["sampler"]] if "sampler" in t else {}
            raw = _chunk_extra(ex.get("texture_chunk"))
            word, unit, following = ((raw[0], raw[1], raw[2:10] if len(raw) >= 10 else None) if raw and len(raw) >= 2
                                     else (0x0008, 0x4000, None))
            # Keep the chunk's own wrap bits while they still say what the sampler says
            # (the disc has clamp and mirror both set, where clamp wins).
            if sampler_bits(word) != sampler_bits(wrap_bits(sampler)):
                word = (word & ~0xF000) | wrap_bits(sampler)
            self.ops.append(("texture", word, (unit & ~0x1FFF) | tid, following))
        # Strip flags.
        flags = ex.get("strip_flags")
        if flags is None:
            flags = 0x02
            if mat.get("alphaMode") == "BLEND":
                flags |= 0x08
            if "KHR_materials_unlit" in mat.get("extensions", {}):
                flags |= 0x01
        self.flags = flags
        self.strip_op = ex.get("strip_op") if self.textured else 0x40
        if self.textured and self.strip_op not in (0x41, 0x42):
            self.strip_op = 0x41

    def strips(self, triangles, uvs):
        """Strip chunks for triangles [(i0, i1, i2)] with uvs [(uv0, uv1, uv2)] or None."""
        op = self.strip_op
        scale = 256.0 if op == 0x41 else 1024.0
        # 1/256 units reach -128 to 127.996; past that, 1/1024 units (-32 to 31.999).
        if op == 0x41 and uvs is not None and len(uvs) and not (
                -32768 <= np.round(np.array(uvs) * 256).min() and np.round(np.array(uvs) * 256).max() <= 32767):
            op, scale = 0x42, 1024.0
        out = []
        per_chunk = 4000
        for start in range(0, len(triangles), per_chunk):
            strips = []
            for k in range(start, min(len(triangles), start + per_chunk)):
                corners = []
                for c in range(3):
                    pair = None
                    if uvs is not None:
                        u, v = uvs[k][c]
                        pair = (int(round(u * scale)), int(round(v * scale)))
                        pair = tuple(max(-32768, min(32767, p)) for p in pair)
                    corners.append((triangles[k][c], pair))
                strips.append((False, corners))
            out.append(("strip", op | self.flags << 8, len(strips), strips))
        return out


def texture_coordinates(g, prim, info):
    """A primitive's texture coordinates for a picture of its material (a glTF textureInfo, or
    None): the UV map it names, scaled, turned and moved as its KHR_texture_transform says,
    which is Blender's Mapping node. None when the primitive has no such map."""
    info = info or {}
    how = (info.get("extensions") or {}).get("KHR_texture_transform") or {}
    at = prim["attributes"].get(f"TEXCOORD_{how.get('texCoord', info.get('texCoord', 0))}")
    if at is None:
        return None
    uv = g.accessor(at).astype(float)
    if not how:
        return uv
    turn = float(how.get("rotation", 0.0))
    u, v = (uv * how.get("scale", (1.0, 1.0))).T
    return np.stack([math.cos(turn) * u + math.sin(turn) * v, math.cos(turn) * v - math.sin(turn) * u], 1) \
        + how.get("offset", (0.0, 0.0))


def primitive_arrays(g, prim):
    at = prim["attributes"]
    pos = g.accessor(at["POSITION"]).astype(float)
    nrm = g.accessor(at["NORMAL"]).astype(float) if "NORMAL" in at else None
    material = g.j["materials"][prim["material"]] if "material" in prim else {}
    uv = texture_coordinates(g, prim, material.get("pbrMetallicRoughness", {}).get("baseColorTexture"))
    col = None
    if "COLOR_0" in at:
        c = g.accessor(at["COLOR_0"])
        c = c if c.dtype.kind == "f" else c / 255.0
        if c.shape[1] == 3:
            c = np.hstack([c, np.ones((len(c), 1))])
        col = np.clip(np.round(c * 255), 0, 255).astype(np.uint32)
    joints = g.accessor(at["JOINTS_0"]).astype(int) if "JOINTS_0" in at else None
    weights = g.accessor(at["WEIGHTS_0"]).astype(float) if "WEIGHTS_0" in at else None
    if "indices" in prim:
        idx = g.accessor(prim["indices"]).reshape(-1).astype(int)
    else:
        idx = np.arange(len(pos))
    mode = prim.get("mode", 4)
    if mode == 4:
        tris = idx.reshape(-1, 3)
    elif mode == 5:
        tris = np.array([(idx[i], idx[i + 1], idx[i + 2]) if i % 2 == 0 else (idx[i + 1], idx[i], idx[i + 2])
                         for i in range(len(idx) - 2)])
    elif mode == 6:
        tris = np.array([(idx[0], idx[i], idx[i + 1]) for i in range(1, len(idx) - 1)])
    else:
        raise ValueError(f"primitive mode {mode} has no triangles")
    if nrm is None:
        nrm = np.zeros_like(pos)
        for a, b, c in tris:
            n = np.cross(pos[b] - pos[a], pos[c] - pos[a])
            nrm[[a, b, c]] += n
        lengths = np.linalg.norm(nrm, axis=1, keepdims=True)
        nrm = np.where(lengths > 0, nrm / np.maximum(lengths, 1e-12), [0, 1, 0])
    return pos, nrm, uv, col, joints, weights, tris


def word_of(rgba):
    r, g, b, a = (int(x) for x in rgba)
    return r << 24 | g << 16 | b << 8 | a


class TreeBuilder:
    """A model reference's object tree from the glTF nodes under its holder."""

    def __init__(self, g, holder, original_model, textures, names):
        self.g = g
        self.holder = holder
        self.textures = textures
        self.names = names
        # Under the holder: the node tree, and the skinned meshes. A tool may put its
        # own nodes between them (Blender's armature): a skinned tree is its skin's
        # joints, and whatever lies between the holder and a root is folded into it.
        under = []

        def collect(i):
            for c in g.nodes[i].get("children", []):
                under.append(c)
                collect(c)

        collect(holder)
        self.skinned_nodes = [i for i in under if "skin" in g.nodes[i] and "mesh" in g.nodes[i]]
        if self.skinned_nodes:
            joints = set()
            for i in self.skinned_nodes:
                joints.update(g.j["skins"][g.nodes[i]["skin"]]["joints"])
            self.tree_children = lambda i: [c for c in g.nodes[i].get("children", []) if c in joints]
            roots = [i for i in under if i in joints and g.parent.get(i) not in joints]
        else:
            self.tree_children = lambda i: [c for c in g.nodes[i].get("children", []) if "camera" not in g.nodes[c]]
            roots = [c for c in g.nodes[holder].get("children", []) if "camera" not in g.nodes[c]]
        self.order = []          # glTF node indices, depth first
        self.wnodes = {}
        originals = original_model.nodes if original_model is not None else []

        def above(i):
            """The matrix of the nodes between the holder and node i."""
            m = np.identity(4)
            p = g.parent.get(i)
            while p is not None and p != holder:
                m = gltf_export.trs_matrix(*g.trs(p)) @ m
                p = g.parent.get(p)
            return m

        def build(i):
            n = g.nodes[i]
            t, r, s = g.trs(i)
            if i in roots:
                base = above(i)
                if not np.allclose(base, np.identity(4)):
                    m = base @ gltf_export.trs_matrix(t, r, s)
                    t = list(m[:3, 3])
                    s = [float(np.linalg.norm(m[:3, c])) for c in range(3)]
                    r = gltf_export.quat_of(m @ np.diag([1 / (x or 1) for x in s] + [1]))
            k = len(self.order)
            self.order.append(i)
            orig = originals[k] if k < len(originals) else None
            extras = n.get("extras") or {}
            flags = extras.get("ninja_flags", orig.flags if orig is not None else 0) & ~0x400
            other = bool(flags & 0x20)
            if orig is not None and not orig.flags & 0x400 and same_rotation(r, orig.angles, other):
                angles = list(orig.angles)
            else:
                angles = angles_of(r, other, orig.angles if orig is not None and not orig.flags & 0x400 else None)
            # Leave the "no position / rotation / scale" bits only where the value is
            # still the identity.
            if any(abs(x) > 1e-9 for x in t):
                flags &= ~1
            if not same_rotation(r, [0, 0, 0], False, 1e-9):
                flags &= ~2
            if any(abs(x - 1) > 1e-9 for x in s):
                flags &= ~4
            w = ninja_write.WNode(flags, [float(x) for x in t], angles, [float(x) for x in s])
            self.wnodes[i] = w
            w.children = [build(c) for c in self.tree_children(i)]
            return w

        self.roots = [build(c) for c in roots]
        # Model-space matrices of the nodes at rest, as the game draws them.
        self.world = {}

        def place(i, parent):
            w = self.wnodes[i]
            m = parent @ gltf_export.trs_matrix(*gltf_export.node_rest(_AsNode(w)))
            self.world[i] = m
            for c in self.tree_children(i):
                place(c, m)

        for c in roots:
            place(c, np.identity(4))

    def rigid(self):
        for i in self.order:
            n = self.g.nodes[i]
            if "mesh" not in n:
                continue
            records = {}
            vlist = []
            ops = []
            colour = any("COLOR_0" in p["attributes"] for p in self.g.j["meshes"][n["mesh"]]["primitives"])
            for prim in self.g.j["meshes"][n["mesh"]]["primitives"]:
                pos, nrm, uv, col, _, _, tris = primitive_arrays(self.g, prim)
                po = PrimitiveOps(self.g, self.textures, self.names, prim)
                local = []
                for v in range(len(pos)):
                    word = word_of(col[v]) if col is not None else (0xFFFFFFFF if colour else None)
                    key = (tuple(np.round(pos[v], 6)), tuple(np.round(nrm[v], 6)), word)
                    if key not in records:
                        records[key] = len(vlist)
                        vlist.append(([float(x) for x in pos[v]], [float(x) for x in nrm[v]], word))
                    local.append(records[key])
                triangles = [tuple(local[c] for c in t) for t in tris]
                uvs = [tuple(tuple(uv[c]) for c in t) for t in tris] if uv is not None and po.textured else None
                ops += po.ops + po.strips(triangles, uvs)
            if len(vlist) * 28 > BUFFER_BYTES:
                raise ValueError(f"node {n.get('name')}: {len(vlist)} vertices are more than the vertex buffer holds")
            chunks = []
            # Without normals the game draws the vertices unlit (0x23 with a colour, 0x22
            # without).
            prims = self.g.j["meshes"][n["mesh"]]["primitives"]
            normals = all("NORMAL" in p["attributes"] and _material_extras(self.g, p).get("vertex_normals", True)
                          for p in prims)
            vtype = (0x2A if normals else 0x23) if colour else (0x29 if normals else 0x22)
            for start in range(0, len(vlist), 0x2000):
                chunks.append((vtype, 0, start, vlist[start:start + 0x2000]))
            self.wnodes[i].model = ninja_write.WModel(chunks, ops)

    def skinned(self):
        g = self.g
        for mesh_node in self.skinned_nodes:
            n = g.nodes[mesh_node]
            skin = g.j["skins"][n["skin"]]
            joint_nodes = skin["joints"]
            # Where each joint takes a vertex: its rest matrix in the game's tree times
            # its inverse bind matrix (the identity for a skin as exported).
            ibm = (g.accessor(skin["inverseBindMatrices"]).astype(float).reshape(-1, 4, 4).transpose(0, 2, 1)
                   if "inverseBindMatrices" in skin else np.tile(np.identity(4), (len(joint_nodes), 1, 1)))
            to_model = {j: self.world[node] @ ibm[j] for j, node in enumerate(joint_nodes) if node in self.world}
            verts = {}
            vertex_list = []        # (model pos, model nrm, {tree node: weight})
            prims = []
            for prim in g.j["meshes"][n["mesh"]]["primitives"]:
                pos, nrm, uv, col, joints, weights, tris = primitive_arrays(g, prim)
                local = []
                for v in range(len(pos)):
                    influence = {}
                    if joints is not None:
                        for j, w in zip(joints[v], weights[v]):
                            if w > 1e-6:
                                node = joint_nodes[j]
                                influence[node] = influence.get(node, 0.0) + float(w)
                    if not influence:
                        influence = {self.order[0]: 1.0}
                    skinning = np.zeros((4, 4))
                    total = 0.0
                    if joints is not None:
                        for j, w in zip(joints[v], weights[v]):
                            if w > 1e-6 and j in to_model:
                                skinning += float(w) * to_model[j]
                                total += float(w)
                    skinning = skinning / total if total > 0 else np.identity(4)
                    p = (skinning @ np.append(pos[v], 1.0))[:3]
                    q = skinning[:3, :3] @ nrm[v]
                    q = q / (np.linalg.norm(q) or 1.0)
                    key = (tuple(np.round(p, 6)), tuple(np.round(q, 6)),
                           tuple(sorted((k, round(w, 6)) for k, w in influence.items())))
                    if key not in verts:
                        verts[key] = len(vertex_list)
                        vertex_list.append((p, q, influence))
                    local.append(verts[key])
                prims.append((prim, uv, tris, local))
            self.write_skinned(vertex_list, prims)

    def write_skinned(self, vertex_list, prims):
        order_index = {i: k for k, i in enumerate(self.order)}
        quantised = []
        for pos, nrm, influence in vertex_list:
            items = sorted(influence.items(), key=lambda kv: order_index.get(kv[0], 1 << 30))
            items = [(j, w) for j, w in items if j in order_index]
            total = sum(w for _, w in items) or 1.0
            # Shares of ninja.WEIGHT_ONE (255), as the game scales them.
            q = [(j, int(round(w / total * ninja.WEIGHT_ONE))) for j, w in items]
            q = [(j, w) for j, w in q if w > 0]
            if not q:
                q = [(self.order[0], ninja.WEIGHT_ONE)]
            diff = ninja.WEIGHT_ONE - sum(w for _, w in q)
            big = max(range(len(q)), key=lambda k: q[k][1])
            q[big] = (q[big][0], q[big][1] + diff)
            quantised.append(q)
        # Buffer indices: each node's single-joint vertices as one run, then the shared ones.
        index = [None] * len(vertex_list)
        runs = {}
        next_index = 0
        for node in self.order:
            members = [v for v, q in enumerate(quantised) if len(q) == 1 and q[0][0] == node]
            runs[node] = (next_index, members)
            for v in members:
                index[v] = next_index
                next_index += 1
        for v, q in enumerate(quantised):
            if index[v] is None:
                index[v] = next_index
                next_index += 1
        if next_index * 24 > BUFFER_BYTES or next_index > 0xFFFF:
            raise ValueError(f"{next_index} vertices are more than the vertex buffer holds")
        chunks = {node: [] for node in self.order}
        for node in self.order:
            start, members = runs[node]
            if members:
                inv = np.linalg.inv(self.world[node])
                recs = []
                for v in members:
                    p, nn, _ = vertex_list[v]
                    recs.append(([float(x) for x in (inv @ np.append(p, 1.0))[:3]],
                                 [float(x) for x in (inv[:3, :3] @ nn)], None))
                chunks[node].append((0x29, 0, start, recs))
        # Weighted: per node, the entries that start a vertex, then those that add to it.
        weighted = {node: {0x80: [], 0x81: [], 0x82: []} for node in self.order}
        for v, q in enumerate(quantised):
            if len(q) == 1:
                continue
            p, nn, _ = vertex_list[v]
            for k, (node, w) in enumerate(q):
                inv = np.linalg.inv(self.world[node])
                status = 0x80 if k == 0 else 0x82 if k == len(q) - 1 else 0x81
                weighted[node][status].append(([float(x) for x in (inv @ np.append(p, 1.0))[:3]],
                                               [float(x) for x in (inv[:3, :3] @ nn)], w << 16 | index[v]))
        for node in self.order:
            for status in (0x80, 0x81, 0x82):
                recs = weighted[node][status]
                for start in range(0, len(recs), 0x1000):
                    chunks[node].append((0x2C, status, 0, recs[start:start + 0x1000]))
        # The triangles, drawn by the last visible node of the walk.
        drawer = None
        for node in reversed(self.order):
            if not self.wnodes[node].flags & 8:
                drawer = node
                break
        if drawer is None:
            drawer = self.order[-1]
            self.wnodes[drawer].flags &= ~8
        ops = []
        for prim, uv, tris, local in prims:
            po = PrimitiveOps(self.g, self.textures, self.names, prim)
            triangles = [tuple(index[local[c]] for c in t) for t in tris]
            uvs = [tuple(tuple(uv[c]) for c in t) for t in tris] if uv is not None and po.textured else None
            ops += po.ops + po.strips(triangles, uvs)
        for node in self.order:
            if chunks[node] or node == drawer:
                self.wnodes[node].model = ninja_write.WModel(chunks[node], ops if node == drawer else [])


class _AsNode:
    """A WNode seen as a parsed ninja.Node, for gltf_export.node_rest."""

    def __init__(self, w):
        self.flags = w.flags
        self.pos = w.pos
        self.angles = w.angles
        self.scale = w.scale
        self.quat = w.quat[:3] if w.quat else [0, 0, 0]
        self.quat_w = w.quat[3] if w.quat else 1.0


# --- motions ----------------------------------------------------------------------------------------


def sample_channel(g, sampler, frames, fps):
    times = g.accessor(sampler["input"]).reshape(-1)
    values = g.accessor(sampler["output"]).astype(float)
    interp = sampler.get("interpolation", "LINEAR")
    if interp == "CUBICSPLINE":
        values = values[1::3]
    out = []
    for f in range(frames):
        t = f / fps
        k = int(np.searchsorted(times, t, side="right")) - 1
        if k < 0:
            out.append(values[0])
        elif k >= len(times) - 1 or interp == "STEP":
            out.append(values[min(k, len(values) - 1)])
        else:
            span = times[k + 1] - times[k]
            a = (t - times[k]) / span if span > 0 else 0.0
            if values.shape[1] == 4:
                q0, q1 = values[k], values[k + 1]
                if np.dot(q0, q1) < 0:
                    q1 = -q1
                q = q0 + a * (q1 - q0)
                out.append(q / (np.linalg.norm(q) or 1.0))
            else:
                out.append(values[k] + a * (values[k + 1] - values[k]))
    return np.array(out)


def reduce_keys(values, interpolate, close):
    """Keys at the frames that linear interpolation (as `interpolate` gives it) needs to
    reproduce every frame's value."""
    n = len(values)
    if n == 1:
        return [0]
    keep = [0]
    a = 0
    while a < n - 1:
        b = a + 1
        while b + 1 < n and all(close(interpolate(values[a], values[b + 1], (f - a) / (b + 1 - a)), values[f])
                                for f in range(a + 1, b + 1)):
            b += 1
        keep.append(b)
        a = b
    return keep


def motion_from_animation(g, anim, builder, original_model, fps):
    frames = int((anim.get("extras") or {}).get("frames") or 0)
    if not frames:
        t_max = max(float(g.accessor(s["input"]).max()) for s in anim["samplers"])
        frames = int(round(t_max * fps)) + 1
    users = [i for i in builder.order if not builder.wnodes[i].flags & 0x40]
    by_node = {}
    for ch in anim["channels"]:
        node = ch["target"].get("node")
        if node in builder.wnodes:
            by_node.setdefault(node, {})[ch["target"]["path"]] = sample_channel(g, anim["samplers"][ch["sampler"]],
                                                                                frames, fps)
    has_scale = any("scale" in c for c in by_node.values())
    mtype = 0x7 if has_scale else 0x3
    nodes = []
    for i in users:
        chans = by_node.get(i, {})
        w = builder.wnodes[i]
        tracks = {}
        # Only the channels the animation has: a node it leaves alone keeps the rest
        # pose of whichever tree plays the motion, as on the disc.
        if "translation" in chans:
            v = chans["translation"]
            keep = reduce_keys(v, lambda a, b, t: a + t * (b - a), lambda x, y: np.allclose(x, y, rtol=1e-6, atol=1e-5))
            tracks["pos"] = [(f, [float(x) for x in v[f]]) for f in keep]
        if "rotation" in chans:
            other = bool(w.flags & 0x20)
            ang = []
            near = list(w.angles)
            for q in chans["rotation"]:
                near = angles_of(q, other, near)
                ang.append(near)

            def lerp(a, b, t):
                return [int(a[k] + t * gltf_export._s16(b[k] - a[k])) for k in range(3)]

            def close(x, y):
                return all(abs(gltf_export._s16(x[k] - y[k])) <= 1 for k in range(3))

            keep = reduce_keys(ang, lerp, close)
            tracks["ang"] = [(f, ang[f]) for f in keep]
        if "scale" in chans:
            v = chans["scale"]
            keep = reduce_keys(v, lambda a, b, t: a + t * (b - a), lambda x, y: np.allclose(x, y, rtol=1e-6, atol=1e-5))
            tracks["scale"] = [(f, [float(x) for x in v[f]]) for f in keep]
        nodes.append(tracks)
    n = 3 if mtype == 7 else 2
    return ninja_write.nmdm(frames, mtype, n, nodes)


# --- the import -------------------------------------------------------------------------------------

MOTION_NAME = re.compile(r"\.motion(\d+)\.model(\d+)$")


def _rotate(q, v):
    """Vector v turned by the unit quaternion q = (x, y, z, w)."""
    x, y, z, w = q
    u = np.array([x, y, z])
    v = np.asarray(v, float)
    return v + 2.0 * np.cross(u, np.cross(u, v) + w * v)


def sample_weights(g, sampler, frames, fps, count):
    """A morph weight channel sampled at each frame: (frames, count)."""
    times = g.accessor(sampler["input"]).reshape(-1)
    values = g.accessor(sampler["output"]).astype(float).reshape(len(times), -1)
    if sampler.get("interpolation", "LINEAR") == "CUBICSPLINE":
        values = values.reshape(len(times), 3, -1)[:, 1]
    values = values[:, :count]
    out = np.zeros((frames, values.shape[1]))
    for f in range(frames):
        t = f / fps
        k = int(np.searchsorted(times, t, side="right")) - 1
        if k < 0:
            out[f] = values[0]
        elif k >= len(times) - 1 or sampler.get("interpolation") == "STEP":
            out[f] = values[min(k, len(values) - 1)]
        else:
            span = times[k + 1] - times[k]
            a = (t - times[k]) / span if span > 0 else 0.0
            out[f] = values[k] + a * (values[k + 1] - values[k])
    return out


def node_vertex_values(chunk_model):
    """A node's vertex records as a shape motion's value arrays hold them: (positions,
    normals of the chunks with normals)."""
    positions = [rec[0] for c in chunk_model.vertex_chunks for rec in c.records]
    normals = [rec[1] for c in chunk_model.vertex_chunks if c.stride >= 6 for rec in c.records]
    return np.array(positions, float).reshape(-1, 3), np.array(normals, float).reshape(-1, 3)


def _target_deltas(g, mesh_index, target):
    """Per primitive: (base positions, the target's position and normal deltas)."""
    out = []
    for prim in g.j["meshes"][mesh_index]["primitives"]:
        base = g.accessor(prim["attributes"]["POSITION"]).astype(float)
        ts = prim.get("targets") or []
        if target >= len(ts):
            out.append((base, None, None))
            continue
        d = g.accessor(ts[target]["POSITION"]).astype(float) if "POSITION" in ts[target] else np.zeros_like(base)
        dn = g.accessor(ts[target]["NORMAL"]).astype(float) if "NORMAL" in ts[target] else None
        out.append((base, d, dn))
    return out


def shape_from_animation(g, anim, fresh, fresh_anim, exporter, record, model, shape, mi, fps):
    """An NSSM chunk for an edited shape animation and the morph targets it plays.

    Each target's value array is the disc's, moved by how far the edited target's
    vertices moved from the fresh export's (each edited vertex is matched to the fresh
    vertex at the same base position, and its move is turned back into the vertex
    records it came from: through the node's matrix and weight in a skinned mesh).
    Then every frame's values are baked from the edited weights (glTF's base + sum of
    weight * (target - base)) and keyed where linear interpolation needs it. One shape
    motion can play on trees whose nodes hold different numbers of vertices (Pirate
    Isle's promi): each array keeps the disc's values past this tree's, so the larger
    trees read what they read before. Returns (chunk, None) or (None, why not)."""
    records = gltf_export.shape_records(model, shape)
    if not records:
        return None, "does not fit its tree"
    if fresh_anim is None:
        return None, "not in the export"
    world = gltf_export.draw_tree(model)[1]
    # The longest value arrays any tree of the record reads, per record and track.
    longest = {}
    for ref in record.models:
        if ref is None or ref.model is None:
            continue
        for rec, i in gltf_export.shape_records(ref.model, shape) or []:
            counts = gltf_export.vertex_counts(ref.model.nodes[i].model)
            for t, name in enumerate(("pos", "nrm")):
                longest[(rec, name)] = max(longest.get((rec, name), 0), counts[t])
    # Each driven mesh, paired with the fresh export's by the node's name (names are
    # unique within a record's tree, record names are not).
    fresh_nodes = {fresh.nodes[ch["target"]["node"]].get("name"): ch["target"]["node"]
                   for ch in fresh_anim["channels"] if "node" in ch["target"]}
    mine_by_node = {}
    for ch in anim["channels"]:
        if ch["target"]["path"] == "weights" and "node" in ch["target"]:
            mine_by_node[ch["target"]["node"]] = anim["samplers"][ch["sampler"]]
    frames = int((anim.get("extras") or {}).get("frames") or 0)
    times = [float(g.accessor(s["input"]).max()) for s in anim["samplers"]]
    frames = max(frames, int(round(max(times) * fps)) + 1) if times else frames
    frames = max(1, frames)
    # Target value arrays, and their weights per frame.
    arrays = {}       # (record, track, value array) -> values
    weights = {}      # same key -> per-frame weights
    for (rec, i) in records:
        positions, normals = node_vertex_values(model.nodes[i].model)
        for name, track in shape.nodes[rec].items():
            for _, at in track:
                arrays[(rec, name, at)] = shape.values(at, len(positions) if name == "pos" else len(normals)).copy()
    for gl_node, sampler in mine_by_node.items():
        mesh_index = g.nodes[gl_node].get("mesh")
        if mesh_index is None:
            continue
        name = g.j["meshes"][mesh_index].get("name")
        fresh_node = fresh_nodes.get(g.nodes[gl_node].get("name"))
        fresh_index = fresh.nodes[fresh_node].get("mesh") if fresh_node is not None else None
        if fresh_index is None or fresh_index not in exporter.mesh_targets:
            return None, f"mesh {name} is not in the export"
        ids = exporter.mesh_targets[fresh_index]
        mine_names = (g.j["meshes"][mesh_index].get("extras") or {}).get("targetNames")
        fresh_names = (fresh.j["meshes"][fresh_index].get("extras") or {}).get("targetNames")
        if mine_names is not None and fresh_names is not None and list(mine_names) != list(fresh_names):
            return None, f"mesh {name}: its morph targets are not the exported ones"
        w = sample_weights(g, sampler, frames, fps, len(ids))
        if w.shape[1] < len(ids):
            return None, f"mesh {name}: fewer weights than morph targets"
        mode, sources = exporter.vertex_sources[fresh_index]
        for t, tid in enumerate(ids):
            tmi, rec, track, at, node = tid
            if tmi != mi:
                continue
            weights[(rec, track, at)] = w[:, t]
            mine = _target_deltas(g, mesh_index, t)
            theirs = _target_deltas(fresh, fresh_index, t)
            rot = np.asarray(world[node], float)[:3, :3]
            inverse = np.linalg.inv(rot) if mode == "model" else np.identity(3)
            values = arrays[(rec, track, at)]
            moved = {}
            for p, ((base_m, d_m, n_m), (base_f, d_f, n_f)) in enumerate(zip(mine, theirs)):
                if d_m is None or d_f is None:
                    continue
                edit = d_m if track == "pos" else n_m
                fresh_edit = d_f if track == "pos" else n_f
                if edit is None or fresh_edit is None:
                    continue
                if base_m.shape == base_f.shape and np.allclose(base_m, base_f, atol=1e-5):
                    match = np.arange(len(base_m))
                else:
                    # Another program re-indexed the vertices: match each to the fresh
                    # vertex at the same base position.
                    scale = max(1.0, float(np.abs(base_f).max()))
                    match = np.empty(len(base_m), int)
                    for v in range(len(base_m)):
                        dist = np.abs(base_f - base_m[v]).max(axis=1)
                        match[v] = int(np.argmin(dist))
                        if dist[match[v]] > 1e-3 * scale:
                            return None, f"mesh {name}: its vertices are not the exported ones"
                change = edit - fresh_edit[match]
                for v, fv in enumerate(match):
                    if not np.any(np.abs(change[v]) > 1e-6):
                        continue
                    for src_node, p_index, n_index, wt in sources[p][fv]:
                        if src_node != node:
                            continue
                        index = p_index if track == "pos" else n_index
                        if index is None or wt <= 0:
                            continue
                        moved.setdefault(index, []).append(inverse @ change[v] / wt)
            for index, deltas in moved.items():
                values[index] = values[index] + np.mean(deltas, axis=0)
    # Bake each track: the record's own values plus the weighted moves of its targets.
    out_nodes = []
    by_record = dict(records)
    for rec in range(len([n for n in model.nodes if not n.flags & 0x80])):
        node = {}
        if rec in by_record:
            positions, normals = node_vertex_values(model.nodes[by_record[rec]].model)
            for name, track in shape.nodes[rec].items():
                if not track:
                    continue
                base = positions if name == "pos" else normals
                if not len(base):
                    # A normal track on a node without normals: the game never reads
                    # its values; keep its keys.
                    node[name] = [(f, np.zeros((0, 3))) for f, _ in track]
                    continue
                beyond = longest.get((rec, name), len(base))
                ats = list(dict.fromkeys(at for _, at in track))
                per_frame = []
                for f in range(frames):
                    v = base.copy()
                    for at in ats:
                        wf = weights.get((rec, name, at))
                        if wf is None:
                            # A mesh the animation does not drive: the disc's weights.
                            wf = np.array([gltf_export.shape_weights(shape, records, float(x)).get((rec, name, at), 0.0)
                                           for x in range(frames)])
                            weights[(rec, name, at)] = wf
                        v = v + wf[f] * (arrays[(rec, name, at)] - base)
                    if beyond > len(base):
                        rest = gltf_export.sample_shape(shape, track, float(f), beyond)[len(base):]
                        v = np.concatenate([v, rest])
                    per_frame.append(v)
                scale = max(1.0, float(np.abs(base).max()) if base.size else 1.0)
                close = lambda a, b: np.allclose(a, b, rtol=0, atol=1e-5 * scale)
                lerp = lambda a, b, t: a + t * (b - a)
                keys = reduce_keys(per_frame, lerp, close)
                # A key that lands on one of the track's arrays takes it exactly, so keys
                # that repeat a shape share one array again (as the disc's do).
                known = []
                for at in ats:
                    full = arrays[(rec, name, at)]
                    if beyond > len(base):
                        full = np.concatenate([full, shape.values(at, beyond)[len(base):]])
                    known.append(full)
                out = []
                for f in keys:
                    v = per_frame[f]
                    v = next((a for a in known if a.shape == v.shape and np.allclose(a, v, rtol=0, atol=1e-6 * scale)), v)
                    out.append((f, v))
                node[name] = out
        out_nodes.append(node)
    return ninja_write.nssm(frames, shape.type, shape.channels, out_nodes), None


def camera_node_paths(g, anim, frames, fps, node=None):
    """(eyes, rotations) of the node an animation drives (or `node`, with no animation),
    a row a frame: its translation and rotation (xyzw) sampled at `frames` frames, the
    node's own where the animation leaves one alone."""
    paths = {}
    for ch in anim["channels"]:
        node = ch["target"].get("node", node)
        paths[ch["target"]["path"]] = sample_channel(g, anim["samplers"][ch["sampler"]], frames, fps)
    n = g.nodes[node] if node is not None else {}
    eyes = paths.get("translation")
    if eyes is None:
        eyes = np.array([n.get("translation", [0.0, 0.0, 0.0])] * frames, float)
    rots = paths.get("rotation")
    if rots is None:
        rots = np.array([n.get("rotation", [0.0, 0.0, 0.0, 1.0])] * frames, float)
    return eyes, rots


def look_forward(rotation):
    """The direction a glTF camera with this rotation (xyzw) looks in: down its -Z."""
    q = np.asarray(rotation, float)
    return _rotate(q / (np.linalg.norm(q) or 1.0), (0.0, 0.0, -1.0))


def camera_from_animation(g, anim, cam, fps):
    """An NCAM chunk for an edited camera animation (gltf_export's camera: the node's
    translation is the eye, its rotation looks down -Z at the target). The eye gets a
    key wherever linear interpolation needs one (the spline flag is cleared); the target,
    which the game steps, a key a frame, at the distance from the eye the disc's camera
    had at that frame (100 past its end). Channels 7 and 8 keep their keys. None when the
    camera has channels whose keys are not understood."""
    known = (0, 6, 7, 8)
    if any(c not in known and (cam.channels >> c) & 1 for c in range(12)):
        return None
    frames = int((anim.get("extras") or {}).get("frames") or 0)
    times = [float(g.accessor(s["input"]).max()) for s in anim["samplers"]]
    frames = max(frames if frames and abs((frames - 1) / fps - max(times)) < 0.5 / fps else 0,
                 int(round(max(times) * fps)) + 1)
    eyes, rots = camera_node_paths(g, anim, frames, fps)
    targets = []
    for f in range(frames):
        if cam.tracks.get(0) and cam.tracks.get(6) and f < max(1, cam.frames):
            eye0, target0 = gltf_export.camera_at(cam, f)
            distance = float(np.linalg.norm(np.subtract(target0, eye0))) or 100.0
        else:
            distance = 100.0
        targets.append(eyes[f] + look_forward(rots[f]) * distance)
    close = lambda a, b: np.allclose(a, b, rtol=1e-6, atol=1e-4)
    lerp = lambda a, b, t: a + t * (b - a)
    eye_keys = reduce_keys([np.asarray(e, float) for e in eyes], lerp, close)
    tracks = {0: [(f, [float(v) for v in eyes[f]]) for f in eye_keys],
              6: [(f, [float(v) for v in targets[f]]) for f in range(frames)]}
    for c in (7, 8):
        if cam.tracks.get(c):
            tracks[c] = cam.tracks[c]
    channels = cam.channels | 1 | 1 << 6
    flags = (cam.flags & ~0x4F) | bin(channels).count("1")
    return ninja_write.ncam(frames, channels, flags, tracks)


def import_glb(original, glb_bytes, label="", rebuild=False, fps=gltf_export.FPS, exact_textures=False):
    """The model file `original` (bytes) with the glTF's changes written in. Returns
    (bytes, report). A changed texture keeps its disc format (ninja_write.gvr_like);
    `exact_textures` stores it as RGBA8 instead, which is exact but takes up to eight
    times the memory. The report's texture_bytes is (the disc's, the new) size of the
    texture images, which the game's texture heap of 12 MB must hold."""
    mf = ninja.ModelFile(original, label)
    g = Glb(glb_bytes)
    fresh = None
    exporter = reference = None
    shape_anims = [a for a in g.j.get("animations", []) if "shape" in (a.get("extras") or {})]
    if not rebuild or shape_anims:
        # The fresh export: what changed is found against it, and shape motions need
        # its vertices' records.
        exporter = gltf_export.Exporter(mf, label)
        reference = Glb(exporter.build())
        if not rebuild:
            fresh = reference
    patch = ninja_write.Patch(original)
    textures = Textures(mf, g, exact_textures)
    old_bytes = sum(len(t.image) for t in mf.textures)
    report = {"models": 0, "motions": 0, "cameras": 0, "shapes": 0, "textures": 0,
              "texture_bytes": (old_bytes, old_bytes)}

    def holders(glb):
        out = {}
        for scene in glb.j.get("scenes", []):
            for top in scene.get("nodes", []):
                ex = glb.nodes[top].get("extras") or {}
                if "record" not in ex:
                    continue
                for c in glb.nodes[top].get("children", []):
                    cx = glb.nodes[c].get("extras") or {}
                    if "model_reference" in cx:
                        out[(ex["record"], cx["model_reference"])] = c
        return out

    mine = holders(g)
    theirs = holders(fresh) if fresh else {}
    builders = {}
    # Records may share one model reference (a room's things to look at all name one box);
    # a changed tree under a shared reference gets a reference of its own.
    users = {}
    for record in mf.records:
        for ref in record.models:
            if ref is not None:
                users[ref.offset] = users.get(ref.offset, 0) + 1
    for (ri, k), holder in sorted(mine.items()):
        if ri >= len(mf.records) or k >= len(mf.records[ri].models) or mf.records[ri].models[k] is None:
            raise ValueError(f"record {ri} model {k} is not in {label}")
        ref = mf.records[ri].models[k]
        changed = rebuild or (ri, k) not in theirs or (
            subtree_fingerprint(g, holder) != subtree_fingerprint(fresh, theirs[(ri, k)]))
        names = list(ref.textures.names) if ref.textures else (
            list(mf.records[ri].textures.names) if mf.records[ri].textures else [])
        attributes = list(ref.textures.attributes) if ref.textures else [0] * len(names)
        b = TreeBuilder(g, holder, ref.model, textures, names)
        builders[(ri, k)] = (b, ref)
        if not changed:
            continue
        b.rigid()
        b.skinned()
        at = ref.offset
        if users[ref.offset] > 1:
            # {NJCM offset, flags, NJTL offset, extra}, offsets from itself; the record's
            # model list item (a file offset) points at it
            at = patch.append(bytes(16))
            patch.set_word(at + 4, ref.flags)
            patch.set_word(at + 12, ref.extra)
            patch.set_word(mf.records[ri].lists[3] + 4 + 4 * k, at)
        njcm_at = patch.append(ninja_write.njcm(b.roots))
        patch.set_word(at, njcm_at - at)
        if ref.njtl or len(names) > len(attributes):
            attributes += [0] * (len(names) - len(attributes))
            njtl_at = patch.append(ninja_write.njtl(list(zip(names, attributes))))
            patch.set_word(at + 8, njtl_at - at)
        report["models"] += 1
    # Motions: by the record, motion and model reference the export names in the
    # animation's extras (record names repeat), else by its name.
    def where(anim, glb):
        ex = anim.get("extras") or {}
        if all(k in ex for k in ("record", "motion", "model_reference")):
            return ex["record"], ex["motion"], ex["model_reference"]
        m = MOTION_NAME.search(anim.get("name", ""))
        if not m:
            return None
        mi, k = int(m.group(1)), int(m.group(2))
        name = anim["name"][:m.start()]
        for ri, record in enumerate(mf.records):
            if record.name == name and (ri, k) in builders and mi < len(record.motions):
                return ri, mi, k
        return None

    fresh_anims = {}
    for anim in (fresh.j.get("animations", []) if fresh else []):
        w = where(anim, fresh)
        if w:
            fresh_anims[w] = anim
    written = set()
    for anim in g.j.get("animations", []):
        w = where(anim, g)
        if w is None or (w[0], w[2]) not in builders or w[1] >= len(mf.records[w[0]].motions):
            continue
        ri, mi, k = w
        if not rebuild and w in fresh_anims and (
                animation_fingerprint(g, anim) == animation_fingerprint(fresh, fresh_anims[w])):
            continue
        # A motion that fits several trees is exported for each; one writes it.
        if (ri, mi) in written:
            continue
        written.add((ri, mi))
        b, ref = builders[(ri, k)]
        chunk = motion_from_animation(g, anim, b, ref.model, fps)
        at = patch.append(chunk)
        patch.set_word(mf.records[ri].lists[5] + 4 + 4 * mi, at)
        report["motions"] += 1
    # Cameras: by the record and motion list item the export names in the extras.
    def camera_where(anim):
        ex = anim.get("extras") or {}
        return (ex["record"], ex["camera"]) if "record" in ex and "camera" in ex else None

    fresh_cameras = {}
    for anim in (fresh.j.get("animations", []) if fresh else []):
        w = camera_where(anim)
        if w:
            fresh_cameras[w] = anim
    for anim in g.j.get("animations", []):
        w = camera_where(anim)
        if w is None or w[0] >= len(mf.records) or w[1] >= len(mf.records[w[0]].motions):
            continue
        ri, mi = w
        cam = mf.records[ri].motions[mi]
        if not isinstance(cam, ninja.CameraMotion):
            continue
        if not rebuild and w in fresh_cameras and (
                animation_fingerprint(g, anim) == animation_fingerprint(fresh, fresh_cameras[w])):
            continue
        chunk = camera_from_animation(g, anim, cam, fps)
        if chunk is None:
            report.setdefault("skipped", []).append(f"{mf.records[ri].name} camera {mi}: channels not understood")
            continue
        at = patch.append(chunk)
        patch.set_word(mf.records[ri].lists[5] + 4 + 4 * mi, at)
        report["cameras"] += 1
    # Shape motions: rewritten when their weights or any of their morph targets changed.
    def shape_where(anim):
        ex = anim.get("extras") or {}
        if all(k in ex for k in ("record", "shape", "model_reference")):
            return ex["record"], ex["shape"], ex["model_reference"]
        return None

    def shape_fingerprint(glb, anim):
        parts = [animation_fingerprint(glb, anim).encode()]
        for ch in anim["channels"]:
            mesh = glb.nodes[ch["target"]["node"]].get("mesh") if "node" in ch["target"] else None
            if mesh is None:
                continue
            names = (glb.j["meshes"][mesh].get("extras") or {}).get("targetNames")
            mine = f"shape{(anim.get('extras') or {}).get('shape')}."
            for prim in glb.j["meshes"][mesh]["primitives"]:
                for n, t in enumerate(prim.get("targets") or []):
                    # Only this shape motion's targets (a mesh carries every shape's).
                    if names and n < len(names) and not str(names[n]).startswith(mine):
                        continue
                    for attr in sorted(t):
                        parts.append(glb.accessor(t[attr]).astype(np.float32).tobytes())
        return _digest(*parts)

    reference_shapes = {}
    for anim in (reference.j.get("animations", []) if reference else []):
        w = shape_where(anim)
        if w:
            reference_shapes[w] = anim
    fresh_shapes = reference_shapes if fresh else {}
    shapes_written = set()
    for anim in shape_anims:
        w = shape_where(anim)
        if w is None or w[0] >= len(mf.records) or w[1] >= len(mf.records[w[0]].motions):
            continue
        ri, mi, k = w
        shape = mf.records[ri].motions[mi]
        ref = mf.records[ri].models[k] if k < len(mf.records[ri].models) else None
        if not isinstance(shape, ninja.ShapeMotion) or ref is None or ref.model is None:
            continue
        if not rebuild and w in fresh_shapes and shape_fingerprint(g, anim) == shape_fingerprint(fresh, fresh_shapes[w]):
            continue
        if (ri, mi) in shapes_written:
            continue
        shapes_written.add((ri, mi))
        chunk, why = shape_from_animation(g, anim, reference, reference_shapes.get(w), exporter, mf.records[ri],
                                          ref.model, shape, mi, fps)
        if chunk is None:
            report.setdefault("skipped", []).append(f"{mf.records[ri].name} shape {mi}: {why}")
            continue
        at = patch.append(chunk)
        patch.set_word(mf.records[ri].lists[5] + 4 + 4 * mi, at)
        report["shapes"] += 1
    # Textures used by unchanged models still count: their images are compared too.
    for i in range(len(g.j.get("images", []))):
        textures.use(i)
    if not patch.words and not textures.changed:
        return original, report
    if textures.changed:
        patch.set_textures(textures.entries)
        report["textures"] = sum(1 for e, t in zip(textures.entries, mf.textures) if e[1] is not t.image) + max(
            0, len(textures.entries) - len(mf.textures))
        report["texture_bytes"] = (old_bytes, sum(len(image) for _, image in textures.entries))
    out = patch.build(mf.textures)
    ninja.ModelFile(out, label)   # it must read back
    return out, report
