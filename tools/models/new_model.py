"""Write a new effect model file (.mld) from a glTF binary, with no disc file under it
(`models.py new`, docs/modding/models.md "A new effect model").

The file is laid out as the disc's effect models are (header of five words, one record,
its lists, one model reference with its NJCM and NJTL chunks, the GVR texture archive),
and its geometry, materials and textures come from the glTF through gltf_import's
TreeBuilder, so they are written as `import --rebuild` writes them. Nothing of a disc
file is in the output.

A glTF of cameras and no meshes becomes a camera file instead, which the battle effect
command MOTION CAMERA (0x3001F) plays (camera_file).
"""

import os
import struct
from types import SimpleNamespace

import numpy as np

import gltf_export
import gltf_import
import ninja
import ninja_write as nw

BLENDS = {
    # (source factor, destination factor, uses the alpha pass) by name, each as the disc's
    # effect models of that kind carry it (the six single-picture glows 103600, 103608,
    # 103609 and kin: additive, material 0x2113, strips 0x1B41; the smoke 103605: alpha,
    # 0x2513, 0x1B41; the opaque-picture discs 103604 and 103610: 0x2513, strips 0x1341, no
    # alpha pass). An opaque picture still blends source alpha over, as the disc's do, so
    # the effect command's fade works on it.
    "additive": ("src_alpha", "one", True),
    "alpha": ("src_alpha", "inv_src_alpha", True),
    "opaque": ("src_alpha", "inv_src_alpha", False),
}

# Strip flags (Ninja's chunk strip flags, as the disc's effects use them): 0x01 unlit,
# 0x02 no specular, 0x08 alpha pass, 0x10 double sided.
UNLIT, NO_SPECULAR, ALPHA_PASS, DOUBLE_SIDED = 0x01, 0x02, 0x08, 0x10
# Material chunk 0x13: diffuse and ambient colours, all white (the unlit strips ignore them).
MATERIAL_CHUNK = [0x13, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF]
# The texture chunk of every textured strip on the disc's effect models: header 0x0408
# (op 8, the mipmap D-adjust nibble 4; the wrap bits 0x3000 are the sampler's) and unit
# 0x4000. The nibble reaches the game's texture LOD hook (material_bind_list_texture), and
# no disc chunk has any other (a chunk of 0x0008, as gltf_import wrote, has 0).
TEXTURE_CHUNK = [0x0408, 0x4000]
# The model reference's flags word on the disc's six single-picture additive effect
# models. The game replaces it with -1 when it resolves the reference
# (model_file_resolve_chunk), so nothing reads it; it is written as the disc has it.
REFERENCE_FLAGS = 0x160
# The texture's global index in every disc effect archive. The game keys these textures by
# their serial number instead (texture_cache_register_gvr), so it is not read either.
GLOBAL_INDEX = 0
MAX_TEXTURE = 256
MIN_TEXTURE = 8     # the GX formats' tiles are 4 and 8 texels wide
# How far past the eye a camera's target lies (the game takes only the direction from the
# eye to it), unless the camera node's extras give `target_distance`.
TARGET_DISTANCE = 100.0


def _power_of_two(n):
    return n > 0 and n & (n - 1) == 0


def prepare(g, blend):
    """Give the glTF the extras gltf_import reads for an unlit effect, per material, and
    a holder node over the scene's nodes. Returns the holder's node index."""
    j = g.j
    if j.get("skins"):
        raise ValueError("a skinned model cannot be written as a new effect model (no skins; use a node per part)")
    if blend not in BLENDS:
        raise ValueError(f"blend {blend!r}: use additive, alpha or opaque")
    materials = j.setdefault("materials", [])
    for mesh in j.get("meshes", []):
        for prim in mesh["primitives"]:
            if "material" not in prim:
                materials.append({"name": "default"})
                prim["material"] = len(materials) - 1
    for mat in materials:
        ex = mat.setdefault("extras", {}) or {}
        mat["extras"] = ex
        choice = ex.get("effect_blend", blend)
        if choice not in BLENDS:
            raise ValueError(f"material {mat.get('name')}: effect_blend {choice!r} is not additive, alpha or opaque")
        src, dst, alpha_pass = BLENDS[choice]
        ex["blend"] = [src, dst]
        flags = UNLIT | NO_SPECULAR | (ALPHA_PASS if alpha_pass else 0) | (DOUBLE_SIDED if mat.get("doubleSided") else 0)
        ex["strip_flags"] = flags
        ex.setdefault("material_chunk", list(MATERIAL_CHUNK))
        ex["vertex_normals"] = True
        for key in ("draws_nothing", "multiply", "additive"):
            ex.pop(key, None)
        ex["texture_chunk"] = list(TEXTURE_CHUNK)
        mat["alphaMode"] = "BLEND" if alpha_pass else "OPAQUE"
    # The textures: sizes the game's formats take, names the archive holds.
    used = set()
    for mat in materials:
        tex = mat.get("pbrMetallicRoughness", {}).get("baseColorTexture")
        if tex is not None:
            used.add(j["textures"][tex["index"]]["source"])
    names = {}
    for i in sorted(used):
        img = j["images"][i]
        name = img.get("name") or f"img{i:04d}"
        for ext in (".png", ".jpg", ".jpeg", ".tga"):
            if name.lower().endswith(ext):
                name = name[:-len(ext)]
        if len(name) > 0x1F:
            raise ValueError(f"texture name {name!r} is longer than 31 characters")
        if name.lower() in names:
            raise ValueError(f"two textures are named {name!r}")
        names[name.lower()] = i
        img["name"] = name
        h, w = g.image_rgba(i).shape[:2]
        for side, label in ((w, "width"), (h, "height")):
            if not _power_of_two(side) or not MIN_TEXTURE <= side <= MAX_TEXTURE:
                raise ValueError(f"texture {name} is {w}x{h}: its {label} must be a power of two from "
                                 f"{MIN_TEXTURE} to {MAX_TEXTURE}")
    # The holder: the scene's top nodes become the model's roots.
    scenes = j.get("scenes") or [{"nodes": [i for i in range(len(g.nodes)) if i not in g.parent]}]
    tops = scenes[j.get("scene", 0)].get("nodes", [])
    g.nodes.append({"name": "holder", "children": list(tops)})
    g.parent = {}
    for i, n in enumerate(g.nodes):
        for c in n.get("children", []):
            g.parent[c] = i
    return len(g.nodes) - 1


def _lists_and_model(name, njcm, njtl, names, motions=0, reference_flags=0):
    """The file before its texture archive: header, record, lists, reference, chunks.
    Returns (bytes, file offset of the record's motion list, `motions` null words long,
    for the caller to point at the motion chunks it appends)."""
    out = bytearray(0x14)
    struct.pack_into(">iI", out, 0, 1, 0x14)
    rec = len(out)
    out += bytes(0x68)
    struct.pack_into(">I", out, 8, len(out))        # the end of the records, as the disc's files have it
    out[rec + 0x24:rec + 0x24 + len(name)] = name.encode("latin-1")
    struct.pack_into(">9f", out, rec + 0x44, 0, 0, 0, 0, 0, 0, 1, 1, 1)

    def list_of(items):
        at = len(out)
        out.extend(struct.pack(">i", len(items)) + bytes(4 * len(items)))
        return at

    for slot in (0, 1, 4):          # empty lists: linked, shown with, collision
        struct.pack_into(">I", out, rec + 8 + 4 * slot, list_of([]))
    motions_at = list_of([0] * motions)
    struct.pack_into(">I", out, rec + 8 + 4 * 5, motions_at)
    struct.pack_into(">I", out, rec + 8 + 4 * 2, list_of([0]))     # one null parameter, as the disc's effects
    models_at = list_of([0])
    struct.pack_into(">I", out, rec + 8 + 4 * 3, models_at)
    # The record's texture list: {entries, count}, 12-byte {name, attributes, texture}, strings.
    tl = len(out)
    out += bytes(8)
    entries = len(out)
    out += bytes(12 * len(names))
    for k, n in enumerate(names):
        struct.pack_into(">I", out, entries + 12 * k, len(out))
        out += n.encode("latin-1") + b"\0"
    struct.pack_into(">II", out, tl, entries if names else 0, len(names))
    struct.pack_into(">I", out, rec + 0x20, tl)
    # The model reference {njcm offset, flags, njtl offset, 0} and its chunks.
    out += bytes(-len(out) % 4)
    ref = len(out)
    struct.pack_into(">I", out, models_at + 4, ref)
    struct.pack_into(">I", out, 0xC, ref)           # the start of the chunk area
    out += bytes(16)
    struct.pack_into(">I", out, ref + 4, reference_flags)
    out += bytes(-len(out) % 32)
    struct.pack_into(">i", out, ref, len(out) - ref)
    out += njcm
    out += bytes(-len(out) % 32)
    struct.pack_into(">i", out, ref + 8, len(out) - ref)
    out += njtl
    return bytes(out), motions_at


def identity_flags(nodes):
    """Set the node flags 1, 2 and 4 (no position, rotation, scale) on every node whose
    value is the identity, as the disc's effect models have them (0x17 on a lone node).
    With all three the game's tree walk applies no matrix of the node's own
    (chunk_cpu_walk_tree_without_motion); gltf_import leaves them clear on a node it is
    given no disc flags for."""
    for w in nodes:
        if w.flags & 0x400:
            continue
        if not any(abs(x) > 1e-9 for x in w.pos):
            w.flags |= 1
        if not any(w.angles):
            w.flags |= 2
        if not any(abs(x - 1) > 1e-9 for x in w.scale):
            w.flags |= 4


def camera_nodes(g):
    """The glTF's camera nodes in the order their pairs of motions are written: by name,
    then by place in the file."""
    found = [i for i, n in enumerate(g.nodes) if "camera" in n]
    return sorted(found, key=lambda i: (g.nodes[i].get("name") or "", i))


def _camera_frames(g, index, fps):
    """The channels that animate camera node `index` (translation and rotation, from
    every animation that has one) as a pseudo-animation, and its length in frames (at
    least 2: the game never shows a motion's first key, so a camera needs a second)."""
    samplers, channels = [], []
    for anim in g.j.get("animations", []):
        for ch in anim["channels"]:
            if ch["target"].get("node") == index and ch["target"]["path"] in ("translation", "rotation"):
                samplers.append(anim["samplers"][ch["sampler"]])
                channels.append({"sampler": len(samplers) - 1, "target": ch["target"]})
    frames = 1
    for s in samplers:
        times = g.accessor(s["input"]).reshape(-1)
        if len(times):
            frames = max(frames, int(round(float(times.max()) * fps)) + 1)
    return {"samplers": samplers, "channels": channels}, max(2, frames)


def _above(g, index):
    """The matrix of the nodes above node `index` (their own transforms; animation of a
    parent is not read)."""
    m = np.identity(4)
    p = g.parent.get(index)
    while p is not None:
        m = gltf_export.trs_matrix(*g.trs(p)) @ m
        p = g.parent.get(p)
    return m


def camera_paths(g, index, fps=gltf_export.FPS):
    """(eyes, targets) of camera node `index`, a row of three floats a frame, in the
    glTF's own axes: the eye is the node's translation (under its parents), the target
    lies `target_distance` (the node's extra, default 100) along its -Z."""
    node = g.nodes[index]
    distance = float((node.get("extras") or {}).get("target_distance", TARGET_DISTANCE))
    if not distance > 0:
        raise ValueError(f"camera {node.get('name')}: target_distance must be above 0")
    anim, frames = _camera_frames(g, index, fps)
    eyes, rots = gltf_import.camera_node_paths(g, anim, frames, fps, node=index)
    above = _above(g, index)
    out_eyes, out_targets = [], []
    for eye, rot in zip(eyes, rots):
        eye_w = (above @ np.append(eye, 1.0))[:3]
        forward = above[:3, :3] @ gltf_import.look_forward(rot)
        forward /= np.linalg.norm(forward) or 1.0
        out_eyes.append(eye_w)
        out_targets.append(eye_w + forward * distance)
    return np.array(out_eyes), np.array(out_targets)


def camera_file(g, cameras, name):
    """(file bytes, report) for a glTF of cameras and no meshes: the record has no
    geometry (one empty node, as the disc's camera files do) and a pair of position
    motions for each camera, eye then target, at the record's motion list items 2k and
    2k + 1 (what MOTION CAMERA reads, `random_count` choosing the pair). A key every
    frame, since the game's interpolation between keys is only right for the first of
    two (battle_key_animation_step_two_stream)."""
    chunks, lengths = [], []
    for index in cameras:
        eyes, targets = camera_paths(g, index)
        for path in (eyes, targets):
            track = [(f, [float(v) for v in row]) for f, row in enumerate(path)]
            chunks.append(nw.nmdm(len(path), 3, 2, [{"pos": track}]))
        lengths.append(len(eyes))
    root = nw.WNode(0x06, (0.0, 0.0, 0.0), (0, 0, 0), (1.0, 1.0, 1.0))
    body, motions_at = _lists_and_model(name, nw.njcm([root]), nw.njtl([]), [], len(chunks))
    patch = nw.Patch(body)
    for k, chunk in enumerate(chunks):
        patch.set_word(motions_at + 4 + 4 * k, patch.append(chunk))
    out = bytearray(patch.build([]))
    # An empty texture table, as the disc's camera files end in (count 0): the battle loader
    # registers every archive member's textures, and a table offset of 0 at +0x10 stops the
    # game ("texture table offset at +0x10 (0x0)", seen on the Thor 2026-12-20).
    while len(out) % 32:
        out.append(0)
    struct.pack_into(">I", out, 0x10, len(out))
    out += bytes(8)
    out = bytes(out)
    mf = ninja.ModelFile(out, name)     # it must read back
    if len(mf.records[0].motions) != len(chunks):
        raise ValueError("the camera motions did not read back")
    return out, {"name": name, "cameras": len(cameras), "frames": lengths, "bytes": len(out)}


def sample_camera(record, variant, time):
    """(eye, target) the game's MOTION CAMERA places at `time` (a whole number of frames,
    as it steps) from the camera pair `variant` of a record read by ninja.py: the keys at
    or before it, a key's own value exactly, between two keys the previous key's value
    plus the difference scaled by time / the later key's frame
    (battle_key_animation_step_two_stream), after the last key that key's value."""
    def stream(motion):
        track = motion.nodes[0]["pos"]
        for k, (frame, values) in enumerate(track):
            if frame == time or (frame > time and k == 0):
                return list(values)
            if frame > time:
                before = track[k - 1][1]
                return [a + (b - a) * time / frame for a, b in zip(before, values)]
        return list(track[-1][1])
    return stream(record.motions[2 * variant]), stream(record.motions[2 * variant + 1])


def new_model_file(glb_bytes, name, blend="additive"):
    """(file bytes, report) for the glTF's meshes as a new one-record effect model; or, for
    a glTF of cameras and no meshes, the camera file of camera_file."""
    if not name or len(name) > 0x1F:
        raise ValueError("the record name must be 1 to 31 characters")
    g = gltf_import.Glb(glb_bytes)
    cameras = camera_nodes(g)
    if cameras and not any("mesh" in n for n in g.nodes):
        return camera_file(g, cameras, name)
    holder = prepare(g, blend)
    textures = gltf_import.Textures(SimpleNamespace(textures=[]), g)
    names = []
    builder = gltf_import.TreeBuilder(g, holder, None, textures, names)
    if not builder.roots:
        raise ValueError("the glTF has no nodes in its scene")
    builder.rigid()
    triangles = sum(len(gltf_import.primitive_arrays(g, p)[6])
                    for n in builder.order if "mesh" in g.nodes[n] for p in g.j["meshes"][g.nodes[n]["mesh"]]["primitives"])
    if not triangles:
        raise ValueError("the glTF has no triangles")
    identity_flags(builder.wnodes.values())
    body, _ = _lists_and_model(name, nw.njcm(builder.roots), nw.njtl([(n, 0) for n in names]), names,
                               reference_flags=REFERENCE_FLAGS)
    entries = []
    for tname, image in textures.entries:
        image = bytearray(image)
        struct.pack_into(">I", image, 8, GLOBAL_INDEX)
        entries.append((tname, bytes(image)))
    patch = nw.Patch(body)
    patch.set_textures(entries)
    out = patch.build([])
    mf = ninja.ModelFile(out, name)     # it must read back
    nodes = len(mf.records[0].models[0].model.nodes)
    return out, {"name": name, "nodes": nodes, "triangles": triangles, "textures": len(entries), "bytes": len(out),
                 "cameras_ignored": len(cameras)}


def command_new(args):
    name = args.name or os.path.splitext(os.path.basename(args.glb))[0]
    with open(args.glb, "rb") as f:
        out, report = new_model_file(f.read(), name, args.blend)
    with open(args.output, "wb") as f:
        f.write(out)
    if "cameras" in report:
        print(f"{report['name']}: {report['cameras']} cameras ({', '.join(str(n) for n in report['frames'])} frames), "
              f"{report['bytes']} bytes")
        return
    if report["cameras_ignored"]:
        print(f"note: {report['cameras_ignored']} cameras ignored (a glTF with meshes is an effect model; "
              f"cameras go in a glTF of their own)")
    print(f"{report['name']}: {report['nodes']} nodes, {report['triangles']} triangles, "
          f"{report['textures']} textures, {report['bytes']} bytes ({args.blend} unless a material says otherwise)")
