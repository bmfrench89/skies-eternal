"""Round-trip tests of the model pipeline on model files built here (no disc data):
export to glTF, import back unchanged and rebuilt, and edits of geometry, motions and
textures arriving in the file."""

import math
import os
import struct
import sys
import unittest

import numpy as np

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import gltf_export  # noqa: E402
import gltf_import  # noqa: E402
import gx_texture  # noqa: E402
import ninja  # noqa: E402
import ninja_write as nw  # noqa: E402
import roundtrip  # noqa: E402


def model_file(records, textures):
    """A model file: records [(name, [(njcm, njtl)], [nmdm])], textures [(name, gvr)]."""
    out = bytearray(0x20)
    struct.pack_into(">iI", out, 0, len(records), 0x20)
    out[0x14:0x18] = b"NMLD"
    out += bytes(0x68 * len(records))
    for ri, (name, refs, motions) in enumerate(records):
        rec = 0x20 + 0x68 * ri
        struct.pack_into(">II", out, rec, ri, 0x100 + ri)
        out[rec + 0x24:rec + 0x24 + len(name)] = name.encode()
        struct.pack_into(">9f", out, rec + 0x44, 0, 0, 0, 0, 0, 0, 1, 1, 1)
        # Model list and references.
        models_at = len(out)
        out += struct.pack(">i", len(refs)) + bytes(4 * len(refs))
        ref_at = []
        for k in range(len(refs)):
            ref_at.append(len(out))
            struct.pack_into(">I", out, models_at + 4 + 4 * k, len(out))
            out += bytes(16)
        struct.pack_into(">I", out, rec + 0x14, models_at)
        motions_at = 0
        if motions:
            motions_at = len(out)
            out += struct.pack(">i", len(motions)) + bytes(4 * len(motions))
            struct.pack_into(">I", out, rec + 0x1C, motions_at)
        for k, (njcm, njtl) in enumerate(refs):
            out += bytes(-len(out) % 32)
            at = len(out)
            out += njcm
            struct.pack_into(">i", out, ref_at[k], at - ref_at[k])
            if njtl:
                out += bytes(-len(out) % 32)
                at = len(out)
                out += njtl
                struct.pack_into(">i", out, ref_at[k] + 8, at - ref_at[k])
        for mi, motion in enumerate(motions):
            out += bytes(-len(out) % 32)
            struct.pack_into(">I", out, motions_at + 4 + 4 * mi, len(out))
            out += motion
    patch = nw.Patch(bytes(out))
    patch.set_textures(textures)
    return patch.build([])


def checker(size=8):
    rgba = np.zeros((size, size, 4), np.uint8)
    rgba[..., 3] = 255
    rgba[(np.arange(size)[:, None] + np.arange(size)[None, :]) % 2 == 0] = (200, 40, 40, 255)
    return rgba


def material(rgba=(255, 255, 255, 255)):
    r, g, b, a = rgba
    return ("material", 0x11 | 4 << 11 | 5 << 8, [b << 8 | g, r << 8 | a])


def rigid_box():
    """Two nodes: a textured quad at the root, a vertex-coloured triangle on its child."""
    quad = [([-1, 0, -1], [0, 1, 0], None), ([1, 0, -1], [0, 1, 0], None),
            ([-1, 0, 1], [0, 1, 0], None), ([1, 0, 1], [0, 1, 0], None)]
    root = nw.WNode(0, [0.0, 0.0, 0.0], [0, 0x2000, 0], [1.0, 1.0, 1.0])
    root.model = nw.WModel([(0x29, 0, 0, quad)], [
        material(), ("texture", 0x0008, 0x4000, None),
        ("strip", 0x41 | 0x02 << 8, 1, [(False, [(0, (0, 0)), (2, (0, 256)), (1, (256, 0)), (3, (256, 256))])])])
    tri = [([0, 0, 0], [0, 0, 1], 0xFF0000FF), ([1, 0, 0], [0, 0, 1], 0x00FF00FF), ([0, 1, 0], [0, 0, 1], 0x0000FFFF)]
    child = nw.WNode(0, [0.0, 2.0, 0.0], [0x1000, 0, 0], [1.0, 2.0, 1.0])
    child.model = nw.WModel([(0x2A, 0, 0, tri)], [
        material((255, 255, 255, 255)), ("strip", 0x40 | 0x01 << 8, 1, [(False, [(0, None), (1, None), (2, None)])])])
    # An unlit, vertex-coloured triangle without normals (0x23), as the field's walls.
    lamp = nw.WNode(0, [0.0, 1.0, 0.0], [0, 0, 0], [1.0, 1.0, 1.0])
    # One corner is black and clear (colour word 0); a blend op after the material
    # chunk makes it additive, as some field walls are.
    lamp.model = nw.WModel([(0x23, 0, 0, [([0, 0, 0], None, 0xFFFF00FF), ([1, 0, 0], None, 0),
                                          ([0, 0, 1], None, 0x00FFFF80)])], [
        material(), ("blend", 0x01 | 4 << 11 | 1 << 8), ("texture", 0x0008, 0x4000, None),
        ("strip", 0x41 | 0x0A << 8, 1, [(False, [(0, (0, 0)), (1, (-32768, 0)), (2, (30720, 256))])])])
    child.children = [lamp]
    root.children = [child]
    return nw.njcm([root]), nw.njtl([("tex0", 0)])


def skinned_arm():
    """Three bones in a row; the elbow's vertices are shared between bones 1 and 2 with
    weighted chunks, and bone 2 draws every strip."""
    b0 = nw.WNode(0, [0.0, 0.0, 0.0], [0, 0, 0], [1.0, 1.0, 1.0])
    b1 = nw.WNode(0, [2.0, 0.0, 0.0], [0, 0, 0x800], [1.0, 1.0, 1.0])
    b2 = nw.WNode(0, [2.0, 0.0, 0.0], [0, 0, 0], [1.0, 1.0, 1.0])
    b0.children, b1.children = [b1], [b2]
    n = [0, 0, 1]
    b0.model = nw.WModel([(0x29, 0, 0, [([0, -0.5, 0], n, None), ([0, 0.5, 0], n, None)])], [])
    b1.model = nw.WModel([
        (0x29, 0, 2, [([0, -0.5, 0], n, None), ([0, 0.5, 0], n, None)]),
        (0x2C, 0x80, 0, [([1, -0.5, 0], n, 128 << 16 | 4), ([1, 0.5, 0], n, 128 << 16 | 5)])], [])
    b2.model = nw.WModel([
        (0x2C, 0x82, 0, [([-1, -0.5, 0], n, 127 << 16 | 4), ([-1, 0.5, 0], n, 127 << 16 | 5)]),
        (0x29, 0, 6, [([1, -0.5, 0], n, None), ([1, 0.5, 0], n, None)])], [
        material(), ("texture", 0x0008, 0x4000, None),
        ("strip", 0x41 | 0x02 << 8, 1, [(False, [(i, (i * 32, (i % 2) * 256)) for i in (0, 1, 2, 3, 4, 5, 6, 7)])])])
    motion = nw.nmdm(10, 0x3, 2, [
        {"pos": [(0, [0.0, 0.0, 0.0]), (9, [0.0, 3.0, 0.0])], "ang": [(0, [0, 0, 0])]},
        {"pos": [(0, [2.0, 0.0, 0.0])], "ang": [(0, [0, 0, 0x800]), (5, [0, 0, -0x1000]), (9, [0, 0, 0x800])]},
        {"pos": [(0, [2.0, 0.0, 0.0])], "ang": [(0, [0, 0, 0]), (9, [0x2000, 0, 0])]},
    ])
    return nw.njcm([b0]), nw.njtl([("tex0", 0)]), motion


def twins():
    """Two trees of one record whose rest poses differ, and a motion that keys only
    the child's angles: each tree keeps its own rest elsewhere (the field fish,
    fldFish2, are made like this)."""
    trees = []
    for height in (1.0, 3.0):
        root = nw.WNode(0, [0.0, 0.0, 0.0], [0, 0, 0], [1.0, 1.0, 1.0])
        child = nw.WNode(0, [0.0, height, 0.0], [0, 0x1000, 0], [1.0, 1.0, 1.0])
        # The second tree's strips blend (zero, one) and so draw nothing; their grey
        # material must survive a rebuild all the same.
        mat = material() if height == 1.0 else ("material", 0x11 | 0 << 11 | 1 << 8, [0x8080 | 0, 0x80FF])
        child.model = nw.WModel([(0x29, 0, 0, [([0, 0, 0], [0, 1, 0], None), ([1, 0, 0], [0, 1, 0], None),
                                               ([0, 0, 1], [0, 1, 0], None)])], [
            mat, ("strip", 0x40 | 0x02 << 8, 1, [(False, [(0, None), (1, None), (2, None)])])])
        root.children = [child]
        trees.append((nw.njcm([root]), None))
    motion = nw.nmdm(8, 0x3, 2, [{}, {"ang": [(0, [0, 0, 0]), (7, [0x2000, 0, 0])]}])
    return trees, motion


def sample_file():
    box, box_tl = rigid_box()
    arm, arm_tl, motion = skinned_arm()
    twin_trees, twin_motion = twins()
    return model_file([("box", [(box, box_tl)], []), ("arm", [(arm, arm_tl)], [motion]),
                       ("twins", twin_trees, [twin_motion])],
                      [("tex0", nw.gvr_rgba8(checker(), 0x1234))])


class RoundTrip(unittest.TestCase):
    def setUp(self):
        self.original = sample_file()
        self.mf = ninja.ModelFile(self.original, "sample")
        self.glb, self.stats = gltf_export.export(self.mf, "sample")

    def test_reads_what_was_written(self):
        box, arm, _ = self.mf.records
        self.assertEqual(len(box.models[0].model.nodes), 3)
        self.assertEqual(len(arm.models[0].model.nodes), 3)
        self.assertEqual(len(arm.motions[0].nodes), 3)
        self.assertEqual(self.mf.textures[0].global_index, 0x1234)
        self.assertEqual(self.stats["skins"], 1)
        self.assertEqual(self.stats["animations"], 3)

    def test_leaf_and_empty_nodes_say_so(self):
        # The game's tree walkers step into a node's child unless flag 0x10 is set, and draw
        # its model unless flag 0x08 is: a leaf without 0x10 sends them through a null
        # pointer (the Six-Moon Ring's first hall crashed so), whatever flags the tree gave.
        bare = nw.WNode(0, [0, 0, 0], [0, 0, 0], [1, 1, 1])
        bare.children = [nw.WNode(0, [1, 0, 0], [0, 0, 0], [1, 1, 1])]
        written = ninja.ModelFile(model_file([("bare", [(nw.njcm([bare]), None)], [])], []), "bare")
        nodes = written.records[0].models[0].model.nodes
        self.assertEqual([n.flags & 0x18 for n in nodes], [0x08, 0x18])
        for record in self.mf.records:
            for ref in record.models:
                for n in ref.model.nodes:
                    self.assertEqual(bool(n.flags & 0x10), not n.children)
                    self.assertEqual(bool(n.flags & 0x08), n.model is None)

    def test_weighted_vertices_meet(self):
        triangles, _, rigid = gltf_export.draw_tree(self.mf.records[1].models[0].model)
        self.assertFalse(rigid)
        # Bone 1 turns 0x800 about Z; the elbow vertices land where both bones put them.
        elbow = {id(v): v for t in triangles for v, _ in t.corners if len(v.joints) == 2}
        self.assertEqual(len(elbow), 2)
        for v in elbow.values():
            self.assertEqual(set(v.joints), {1, 2})
            self.assertAlmostEqual(sum(v.joints.values()), 1.0, places=6)
            # Shares of 255 (the game's scale): the elbow lies past bone 1, at about x 3,
            # not at the origin (as 1/65535 put every shared vertex of the characters).
            self.assertGreater(float(np.linalg.norm(np.asarray(v.pos, float))), 2.5)

    def test_blend_zero_one_shows_clear(self):
        g = gltf_import.Glb(self.glb)
        clear = [m for m in g.j["materials"] if (m.get("extras") or {}).get("draws_nothing")]
        self.assertEqual(len(clear), 1)
        self.assertEqual(clear[0]["pbrMetallicRoughness"]["baseColorFactor"][3], 0.0)

    def test_untextured_multiply_shows_clear(self):
        """Pirate Isle's potted plants hold a white, untextured box blended (dst colour,
        zero), and the townspeople a grey one: multiplies the game shows as nothing."""
        def plant(rgba):
            root = nw.WNode(0, [0.0, 0.0, 0.0], [0, 0, 0], [1.0, 1.0, 1.0])
            r, g, b, a = rgba
            mat = ("material", 0x11 | 2 << 11 | 0 << 8, [b << 8 | g, r << 8 | a])
            root.model = nw.WModel([(0x29, 0, 0, [([0, 0, 0], [0, 1, 0], None), ([1, 0, 0], [0, 1, 0], None),
                                                  ([0, 0, 1], [0, 1, 0], None)])], [
                mat, ("strip", 0x40 | 0x02 << 8, 1, [(False, [(0, None), (1, None), (2, None)])])])
            return nw.njcm([root])
        original = model_file([("wall", [(plant((255, 255, 255, 255)), None)], []),
                               ("shade", [(plant((128, 128, 128, 255)), None)], [])], [])
        glb, _ = gltf_export.export(ninja.ModelFile(original, "plants"), "plants")
        g = gltf_import.Glb(glb)
        mats = {m["extras"]["diffuse"][0]: m for m in g.j["materials"]}
        self.assertTrue(mats[255]["extras"]["draws_nothing"])
        self.assertEqual(mats[255]["pbrMetallicRoughness"]["baseColorFactor"][3], 0.0)
        self.assertEqual(mats[255]["extras"]["blend"], ["dst_colour", "zero"])
        # The grey ones inside the townspeople are not drawn either.
        self.assertTrue(mats[128]["extras"]["draws_nothing"])
        self.assertTrue(mats[128]["extras"]["multiply"])
        rebuilt, _ = gltf_import.import_glb(original, glb, "plants", rebuild=True)
        self.assertEqual(roundtrip.compare(original, rebuilt, "plants"), [])

    def test_unchanged_import_is_the_original(self):
        out, report = gltf_import.import_glb(self.original, self.glb, "sample")
        self.assertEqual(out, self.original)
        self.assertEqual(report, {"models": 0, "motions": 0, "cameras": 0, "shapes": 0, "textures": 0,
                                  "texture_bytes": (288, 288)})

    def test_rebuild_draws_the_same(self):
        out, report = gltf_import.import_glb(self.original, self.glb, "sample", rebuild=True)
        self.assertEqual(report["models"], 4)
        self.assertEqual(report["motions"], 2)
        self.assertEqual(roundtrip.compare(self.original, out, "sample"), [])
        # And once more: a rebuilt file exports and rebuilds to the same drawing.
        again, _ = gltf_import.import_glb(out, gltf_export.export(ninja.ModelFile(out), "")[0], "", rebuild=True)
        self.assertEqual(roundtrip.compare(self.original, again, "sample"), [])

    def test_moved_vertex_arrives(self):
        g = gltf_import.Glb(self.glb)
        box_mesh = next(n["mesh"] for n in g.nodes if n.get("name") == "box.0.node0" and "mesh" in n)
        acc = g.j["accessors"][g.j["meshes"][box_mesh]["primitives"][0]["attributes"]["POSITION"]]
        view = g.j["bufferViews"][acc["bufferView"]]
        at = view.get("byteOffset", 0) + acc.get("byteOffset", 0)
        data = bytearray(g.bin)
        x, y, z = struct.unpack_from("<3f", data, at)
        struct.pack_into("<3f", data, at, x, y + 5.0, z)
        acc["max"] = [max(a, b) for a, b in zip(acc["max"], [x, y + 5.0, z])]
        g.bin = bytes(data)
        out, report = gltf_import.import_glb(self.original, g.glb(), "sample")
        self.assertEqual(report["models"], 1)
        diffs = roundtrip.compare(self.original, out, "sample")
        self.assertTrue(diffs and "box model 0" in diffs[0], diffs)
        moved = ninja.ModelFile(out)
        tris, world, _ = gltf_export.draw_tree(moved.records[0].models[0].model)
        ys = sorted({round(float(v.pos[1]), 4) for t in tris for v, _ in t.corners})
        self.assertIn(5.0, ys)
        # The arm, untouched, keeps its bytes.
        self.assertEqual(moved.records[1].models[0].njcm, self.mf.records[1].models[0].njcm)

    def test_edited_motion_arrives(self):
        g = gltf_import.Glb(self.glb)
        anim = g.j["animations"][0]
        ch = next(c for c in anim["channels"] if c["target"]["path"] == "translation")
        acc = g.j["accessors"][anim["samplers"][ch["sampler"]]["output"]]
        view = g.j["bufferViews"][acc["bufferView"]]
        at = view.get("byteOffset", 0) + acc.get("byteOffset", 0)
        data = bytearray(g.bin)
        for f in range(acc["count"]):
            x, y, z = struct.unpack_from("<3f", data, at + 12 * f)
            struct.pack_into("<3f", data, at + 12 * f, x, y, z + f)
        g.bin = bytes(data)
        out, report = gltf_import.import_glb(self.original, g.glb(), "sample")
        self.assertEqual(report, {"models": 0, "motions": 1, "cameras": 0, "shapes": 0, "textures": 0,
                                  "texture_bytes": (288, 288)})
        motion = ninja.ModelFile(out).records[1].motions[0]
        node = motion.nodes[0]
        z = gltf_export.sample_vector(node["pos"], 7.0, False)[2]
        self.assertAlmostEqual(z, 7.0, places=3)

    def test_repainted_texture_arrives(self):
        g = gltf_import.Glb(self.glb)
        img = g.j["images"][0]
        painted = checker()
        painted[0, 0] = (1, 2, 3, 255)
        png = gltf_export.png_bytes(painted)
        view = g.j["bufferViews"][img["bufferView"]]
        start = view.get("byteOffset", 0)
        g.bin = g.bin[:start] + png + g.bin[start + view["byteLength"]:]
        delta = len(png) - view["byteLength"]
        view["byteLength"] = len(png)
        for v in g.j["bufferViews"]:
            if v is not view and v.get("byteOffset", 0) > start:
                v["byteOffset"] += delta
        g.j["buffers"][0]["byteLength"] = len(g.bin)
        out, report = gltf_import.import_glb(self.original, g.glb(), "sample")
        self.assertEqual(report["textures"], 1)
        tex = ninja.ModelFile(out).textures[0]
        self.assertEqual(tex.global_index, 0x1234)
        self.assertEqual(tuple(roundtrip._decode(tex)[0, 0]), (1, 2, 3, 255))
        self.assertEqual(roundtrip.compare(self.original, out), ["texture tex0 pixels differ"])


def gradient(w=32, h=16, alpha=True):
    y, x = np.mgrid[0:h, 0:w]
    rgba = np.empty((h, w, 4), np.uint8)
    rgba[..., 0] = x * 255 // (w - 1)
    rgba[..., 1] = y * 255 // (h - 1)
    rgba[..., 2] = 128
    rgba[..., 3] = np.where(alpha & (x < 4), 0, 255)
    return rgba


def gvr_image(fmt, rgba, flags=0, palette=b"", levels=1):
    """A GVR image of `fmt` built with the encoder, with mipmap levels as the disc's have."""
    payload = b""
    level = rgba
    for n in range(levels):
        payload += gx_texture.encode(fmt, level, None)
        level = gx_texture.downsample(level)
    h, w = rgba.shape[:2]
    return (b"GCIX" + struct.pack("<I", 8) + struct.pack(">I", 0x55) + bytes(4) + b"GVRT"
            + struct.pack("<I", 8 + len(palette) + len(payload)) + struct.pack(">IHH", flags << 8 | fmt, w, h)
            + palette + payload)


class TextureFormats(unittest.TestCase):
    """Changed textures keep their disc format, so they take the memory they took."""

    def test_exact_formats_give_back_what_they_can_hold(self):
        rgba = gradient(alpha=False)
        for fmt, keep in ((0x6, rgba), (0x1, None), (0x3, None)):
            data = gx_texture.encode(fmt, rgba)
            self.assertEqual(len(data), gx_texture.base_level_size(fmt, 32, 16))
            back = gx_texture.decode(fmt, 32, 16, data)
            if keep is not None:
                self.assertTrue(np.array_equal(back, keep))
            else:   # intensity formats: once through, then exact
                self.assertTrue(np.array_equal(gx_texture.decode(fmt, 32, 16, gx_texture.encode(fmt, back)), back))
        for fmt in (0x4, 0x5, 0x0, 0x2):
            once = gx_texture.decode(fmt, 32, 16, gx_texture.encode(fmt, rgba))
            again = gx_texture.decode(fmt, 32, 16, gx_texture.encode(fmt, once))
            self.assertTrue(np.array_equal(once, again), gx_texture.NAMES[fmt])
            if fmt in (0x4, 0x5):
                self.assertLessEqual(int(np.abs(once.astype(int) - rgba).max()), 9)

    def test_cmpr_is_close_and_keeps_clear_texels_clear(self):
        rgba = gradient()
        data = gx_texture.encode(0xE, rgba)
        self.assertEqual(len(data), gx_texture.base_level_size(0xE, 32, 16))
        back = gx_texture.decode(0xE, 32, 16, data)
        self.assertTrue(np.array_equal(back[..., 3] == 0, rgba[..., 3] == 0))
        opaque = rgba[..., 3] == 255
        err = np.abs(back[opaque][:, :3].astype(int) - rgba[opaque][:, :3])
        self.assertLess(err.mean(), 6)
        flat = np.zeros((8, 8, 4), np.uint8)
        flat[:4] = (200, 40, 220, 255)
        flat[4:] = (10, 90, 30, 255)
        self.assertTrue(np.array_equal(gx_texture.decode(0xE, 8, 8, gx_texture.encode(0xE, flat)),
                                       gx_texture.decode(0xE, 8, 8, gx_texture.encode(0xE, gx_texture.decode(
                                           0xE, 8, 8, gx_texture.encode(0xE, flat))))))

    def test_palette_kept_when_colours_are_in_it(self):
        colours = np.array([[255, 0, 0, 255], [0, 255, 0, 255], [0, 0, 255, 255], [0, 0, 0, 0]], np.uint8)
        palette = gx_texture._palette_entries(np.vstack([colours, np.zeros((12, 4), np.uint8)]), 2).astype(">u2")
        shown = gx_texture.palette_colours(palette.tobytes(), 2)
        picture = shown[np.arange(64).reshape(8, 8) % 4]
        indices, kept = gx_texture.quantize(picture, 16, 2, palette.tobytes())
        self.assertEqual(kept, palette.tobytes())
        self.assertTrue(np.array_equal(shown[indices], picture))
        fresh, made = gx_texture.quantize(gradient(alpha=False), 16, 2, palette.tobytes())
        self.assertNotEqual(made, palette.tobytes())
        self.assertLess(int(fresh.max()), 16)

    def test_repainted_cmpr_texture_keeps_its_size(self):
        rgba = gradient()
        disc_image = gvr_image(0xE, rgba, flags=0x04, levels=3)
        g = ninja.texture_archive(_archive_file(disc_image))[0]
        painted = rgba.copy()
        painted[..., 0] = 255 - painted[..., 0]
        image = nw.gvr_like(g, painted)
        self.assertEqual(len(image), len(disc_image))
        self.assertEqual(image[:0x10], disc_image[:0x10])  # global index, format word, flags
        t = ninja.parse_gvr(image)
        back = gx_texture.decode(0xE, 32, 16, image[t[4]:])
        # Red runs across and green down each block, which no DXT1 line holds exactly.
        self.assertLess(np.abs(back[..., 0].astype(int) - painted[..., 0])[painted[..., 3] == 255].mean(), 10)

    def test_ci8_texture_keeps_its_palette_and_size(self):
        colours = gradient(16, 16, alpha=False).reshape(-1, 4)
        palette = gx_texture._palette_entries(colours, 1).astype(">u2").tobytes()
        shown = gx_texture.palette_colours(palette, 1)
        indices = (np.arange(256, dtype=np.uint32)[::-1]).reshape(16, 16)
        payload = gx_texture.encode(0x9, None, indices)
        image = (b"GCIX" + struct.pack("<I", 8) + struct.pack(">I", 7) + bytes(4) + b"GVRT"
                 + struct.pack("<I", 8 + 512 + len(payload)) + struct.pack(">IHH", 0x18 << 8 | 0x9, 16, 16)
                 + palette + payload)
        t = ninja.texture_archive(_archive_file(image))[0]
        repainted = shown[indices[:, ::-1]]
        out = nw.gvr_like(t, repainted)
        self.assertEqual(len(out), len(image))
        self.assertEqual(out[0x20:0x20 + 512], palette)
        t2 = ninja.texture_archive(_archive_file(out))[0]
        back = gx_texture.decode(0x9, 16, 16, out[t2.texels:], out[t2.texels - 512:t2.texels], 1)
        self.assertTrue(np.array_equal(back, repainted))

    def test_new_texture_is_cmpr_or_rgb5a3(self):
        self.assertEqual(ninja.parse_gvr(nw.gvr_new(gradient(), 1))[1], 0xE)
        soft = gradient()
        soft[..., 3] = 100
        self.assertEqual(ninja.parse_gvr(nw.gvr_new(soft, 1))[1], 0x5)


def shape_file():
    """The box tree with a vertex shape motion (the quad's corners rise and fall, the
    lamp's triangle stretches over three keys) and the arm with a vertex and normal shape
    motion on its middle bone, whose weighted elbow records it moves too."""
    box, box_tl = rigid_box()
    quad = np.array([[-1, 0, -1], [1, 0, -1], [-1, 0, 1], [1, 0, 1]], float)
    lamp = np.array([[0, 0, 0], [1, 0, 0], [0, 0, 1]], float)
    box_shape = nw.nssm(10, 0x10, 1, [
        {"pos": [(0, quad), (6, quad + [0, 1, 0])]},
        {},
        {"pos": [(0, lamp), (3, lamp * 2), (9, lamp * [1, 3, 1])]},
    ])
    arm, arm_tl, _ = skinned_arm()
    b1 = np.array([[0, -0.5, 0], [0, 0.5, 0], [1, -0.5, 0], [1, 0.5, 0]], float)
    n = np.array([[0, 0, 1]] * 4, float)
    arm_shape = nw.nssm(8, 0x30, 2, [
        {},
        {"pos": [(0, b1), (7, b1 * [1, 2, 1])], "nrm": [(0, n), (7, np.array([[0, 1, 0]] * 4, float))]},
        {},
    ])
    return model_file([("box", [(box, box_tl)], [box_shape]), ("arm", [(arm, arm_tl)], [arm_shape])],
                      [("tex0", nw.gvr_rgba8(checker(), 0x1234))])


class Shapes(unittest.TestCase):
    def setUp(self):
        self.original = shape_file()
        self.mf = ninja.ModelFile(self.original, "shape")
        self.glb, self.stats = gltf_export.export(self.mf, "shape")

    def test_reads_what_was_written(self):
        box, arm = self.mf.records
        shape = box.motions[0]
        self.assertIsInstance(shape, ninja.ShapeMotion)
        self.assertEqual((shape.frames, shape.type, len(shape.nodes)), (10, 0x10, 3))
        self.assertEqual([f for f, _ in shape.nodes[2]["pos"]], [0, 3, 9])
        self.assertEqual(gltf_export.shape_records(box.models[0].model, shape), [(0, 0), (2, 2)])
        self.assertEqual(gltf_export.shape_records(arm.models[0].model, arm.motions[0]), [(1, 1)])
        # Half way between the lamp's first two keys.
        v = gltf_export.sample_shape(shape, shape.nodes[2]["pos"], 1.5, 3)
        np.testing.assert_allclose(v[1], [1.5, 0, 0])
        self.assertEqual(self.stats["shape_animations"], 2)

    def test_morph_targets_play_the_motion(self):
        g = gltf_import.Glb(self.glb)
        quad = next(m for m in g.j["meshes"] if m["name"] == "box.0.node0")
        self.assertEqual(len(quad["primitives"][0]["targets"]), 2)
        self.assertEqual(quad["extras"]["targetNames"], ["shape0.vertices.node0.key0", "shape0.vertices.node0.key1"])
        anim = next(a for a in g.j["animations"] if a["name"] == "box.shape0.model0")
        ch = next(c for c in anim["channels"] if g.nodes[c["target"]["node"]].get("mesh") ==
                  g.j["meshes"].index(quad))
        w = g.accessor(anim["samplers"][ch["sampler"]]["output"]).reshape(10, 2)
        np.testing.assert_allclose(w[3], [0.5, 0.5])
        np.testing.assert_allclose(w[6], [0.0, 1.0])
        arm = next(m for m in g.j["meshes"] if m["name"] == "arm.0")
        self.assertEqual(len(arm["primitives"][0]["targets"]), 4)

    def test_unchanged_import_is_the_original(self):
        out, report = gltf_import.import_glb(self.original, self.glb, "shape")
        self.assertEqual(out, self.original)
        self.assertEqual(report["shapes"], 0)

    def test_rebuild_morphs_the_same(self):
        out, report = gltf_import.import_glb(self.original, self.glb, "shape", rebuild=True)
        self.assertEqual(report["shapes"], 2, report)
        self.assertEqual(roundtrip.compare(self.original, out, "shape"), [])

    @staticmethod
    def _edit(g, accessor, change):
        acc = g.j["accessors"][accessor]
        view = g.j["bufferViews"][acc["bufferView"]]
        at = view.get("byteOffset", 0) + acc.get("byteOffset", 0)
        width = {"SCALAR": 1, "VEC3": 3}[acc["type"]]
        values = np.frombuffer(g.bin, "<f4", count=acc["count"] * width, offset=at).reshape(acc["count"], width)
        values = change(values.copy()).astype("<f4")
        g.bin = g.bin[:at] + values.tobytes() + g.bin[at + values.nbytes:]

    def test_edited_target_arrives(self):
        g = gltf_import.Glb(self.glb)
        quad = next(n for n, m in enumerate(g.j["meshes"]) if m["name"] == "box.0.node0")
        prim = g.j["meshes"][quad]["primitives"][0]
        base = g.accessor(prim["attributes"]["POSITION"])
        corner = int(np.argmin(np.abs(base - [1, 0, 1]).sum(axis=1)))

        def lift(d):
            d[corner] += [0, 4, 0]
            return d
        self._edit(g, prim["targets"][1]["POSITION"], lift)
        out, report = gltf_import.import_glb(self.original, g.glb(), "shape")
        self.assertEqual(report["shapes"], 1, report)
        shape = ninja.ModelFile(out).records[0].motions[0]
        at6 = gltf_export.sample_shape(shape, shape.nodes[0]["pos"], 6.0, 4)
        np.testing.assert_allclose(at6[3], [1, 5, 1], atol=1e-5)
        np.testing.assert_allclose(at6[0], [-1, 1, -1], atol=1e-5)
        diffs = roundtrip.compare(self.original, out, "shape")
        self.assertTrue(diffs and "box shape 0 model 0: node 0 pos" in diffs[0], diffs)

    def test_edited_skinned_target_arrives(self):
        g = gltf_import.Glb(self.glb)
        arm = next(n for n, m in enumerate(g.j["meshes"]) if m["name"] == "arm.0")
        prim = g.j["meshes"][arm]["primitives"][0]
        self._edit(g, prim["targets"][1]["POSITION"], lambda d: d + [0, 0, 1])
        out, report = gltf_import.import_glb(self.original, g.glb(), "shape")
        self.assertEqual(report["shapes"], 1, report)
        shape = ninja.ModelFile(out).records[1].motions[0]
        # Bone 1 turns 0x800 about Z, which leaves z alone: its own records move 1 in z;
        # the elbow's, which hold 128/255 of the drawn vertex, move 255/128 so that the
        # vertex moves 1.
        at7 = gltf_export.sample_shape(shape, shape.nodes[1]["pos"], 7.0, 4)
        np.testing.assert_allclose(at7[:, 2], [1, 1, 255 / 128, 255 / 128], atol=1e-4)
        tris, _, _ = gltf_export.draw_tree(ninja.ModelFile(out).records[1].models[0].model,
                                           {1: (at7, None)})
        elbow = {id(v): v for t in tris for v, _ in t.corners if len(v.joints) == 2}
        for v in elbow.values():
            self.assertAlmostEqual(float(v.pos[2]), 1.0, places=4)

    def test_edited_weights_arrive(self):
        g = gltf_import.Glb(self.glb)
        anim = next(a for a in g.j["animations"] if a["name"] == "box.shape0.model0")
        quad = next(n for n, m in enumerate(g.j["meshes"]) if m["name"] == "box.0.node0")
        ch = next(c for c in anim["channels"] if g.nodes[c["target"]["node"]].get("mesh") == quad)
        # Hold the raised quad from frame 0.
        self._edit(g, anim["samplers"][ch["sampler"]]["output"],
                   lambda w: np.tile([0.0, 1.0], len(w) // 2).reshape(-1, 1))
        out, report = gltf_import.import_glb(self.original, g.glb(), "shape")
        self.assertEqual(report["shapes"], 1, report)
        shape = ninja.ModelFile(out).records[0].motions[0]
        for f in (0, 2, 9):
            v = gltf_export.sample_shape(shape, shape.nodes[0]["pos"], float(f), 4)
            np.testing.assert_allclose(v[:, 1], [1, 1, 1, 1], atol=1e-5)
        # The lamp, which the edit left alone, plays as before.
        before = self.mf.records[0].motions[0]
        for f in range(10):
            np.testing.assert_allclose(gltf_export.sample_shape(shape, shape.nodes[2]["pos"], float(f), 3),
                                       gltf_export.sample_shape(before, before.nodes[2]["pos"], float(f), 3),
                                       atol=1e-5)


def strip_tree(points):
    """One node drawing a strip through `points` (vertex chunk 0x29)."""
    root = nw.WNode(0, [0.0, 0.0, 0.0], [0, 0, 0], [1.0, 1.0, 1.0])
    root.model = nw.WModel([(0x29, 0, 0, [(p, [0, 1, 0], None) for p in points])], [
        material(), ("strip", 0x40 | 0x02 << 8, 1, [(False, [(k, None) for k in range(len(points))])])])
    return nw.njcm([root])


class ShapeCases(unittest.TestCase):
    """What the disc's files do: record names that repeat, one shape motion on trees of
    several sizes, several shape motions on one mesh, normal tracks on nodes without
    normals."""

    def test_repeated_record_names(self):
        records = []
        for lift in (1.0, 3.0):
            pts = np.array([[0, 0, 0], [1, 0, 0], [0, 0, 1], [1, 0, 1]], float)
            shape = nw.nssm(6, 0x10, 1, [{"pos": [(0, pts), (5, pts + [0, lift, 0])]}])
            records.append(("wing", [(strip_tree(pts.tolist()), None)], [shape]))
        original = model_file(records, [])
        glb, _ = gltf_export.export(ninja.ModelFile(original), "")
        out, report = gltf_import.import_glb(original, glb, "", rebuild=True)
        self.assertEqual(report["shapes"], 2)
        self.assertEqual(roundtrip.compare(original, out), [])

    def test_one_shape_on_trees_of_several_sizes(self):
        big = np.array([[k, 0, 0] for k in range(6)], float)
        shape = nw.nssm(4, 0x10, 1, [{"pos": [(0, big), (3, big + [0, 2, 0])]}])
        original = model_file([("promi", [(strip_tree(big[:3].tolist()), None),
                                          (strip_tree(big.tolist()), None)], [shape])], [])
        glb, _ = gltf_export.export(ninja.ModelFile(original), "")
        g = gltf_import.Glb(glb)
        # Rebuild from the small tree only: the large one must still read its values.
        g.j["animations"] = [a for a in g.j["animations"] if a["extras"].get("model_reference") == 0]
        out, report = gltf_import.import_glb(original, g.glb(), "", rebuild=True)
        self.assertEqual(report["shapes"], 1)
        self.assertEqual(roundtrip.compare(original, out), [])

    def test_editing_one_shape_rewrites_only_it(self):
        pts = np.array([[0, 0, 0], [1, 0, 0], [0, 0, 1], [1, 0, 1]], float)
        shapes = [nw.nssm(6, 0x10, 1, [{"pos": [(0, pts), (5, pts * s)]}]) for s in (2.0, 3.0)]
        original = model_file([("blob", [(strip_tree(pts.tolist()), None)], shapes)], [])
        glb, _ = gltf_export.export(ninja.ModelFile(original), "")
        g = gltf_import.Glb(glb)
        prim = g.j["meshes"][0]["primitives"][0]
        self.assertEqual(g.j["meshes"][0]["extras"]["targetNames"][2], "shape1.vertices.node0.key0")
        Shapes._edit(g, prim["targets"][1]["POSITION"], lambda d: d + [0, 1, 0])
        out, report = gltf_import.import_glb(original, g.glb(), "")
        self.assertEqual(report["shapes"], 1)
        diffs = roundtrip.compare(original, out)
        self.assertTrue(len(diffs) == 1 and "shape 0" in diffs[0], diffs)

    def test_normal_track_without_normals(self):
        # The lamp (0x23: positions and colours, no normals) with a type 0x30 shape motion,
        # as Nasr's wallmot (a008aa) has: the normal keys are never read.
        box, box_tl = rigid_box()
        lamp = np.array([[0, 0, 0], [1, 0, 0], [0, 0, 1]], float)
        shape = nw.nssm(5, 0x30, 2, [{}, {}, {"pos": [(0, lamp), (4, lamp * 2)],
                                              "nrm": [(0, np.zeros((0, 3))), (4, np.zeros((0, 3)))]}])
        original = model_file([("wallmot", [(box, box_tl)], [shape])], [("tex0", nw.gvr_rgba8(checker(), 0x1234))])
        mf = ninja.ModelFile(original)
        self.assertEqual(gltf_export.shape_records(mf.records[0].models[0].model, mf.records[0].motions[0]), [(2, 2)])
        glb, stats = gltf_export.export(mf, "")
        self.assertEqual(stats["shape_animations"], 1)
        out, report = gltf_import.import_glb(original, glb, "", rebuild=True)
        self.assertEqual(report["shapes"], 1)
        self.assertEqual(roundtrip.compare(original, out), [])


def camera_file():
    """A record holding only a camera: a spline eye (flags 0x40) over 12 frames, a target
    stepped over 3 keys, and channel 8 (stepped s32) keys."""
    eye = [(0, [0.0, 10.0, 50.0]), (5, [20.0, 12.0, 40.0]), (11, [30.0, 20.0, 0.0])]
    target = [(0, [0.0, 0.0, 0.0]), (4, [5.0, 0.0, 0.0]), (8, [5.0, 5.0, 0.0])]
    roll = [(0, [0]), (6, [0x400])]
    channels = 1 | 1 << 6 | 1 << 8
    cam = nw.ncam(12, channels, 0x40 | 3, {0: eye, 6: target, 8: roll})
    return model_file([("cam", [], [cam])], [])


class Cameras(unittest.TestCase):
    def setUp(self):
        self.original = camera_file()
        self.glb, self.stats = gltf_export.export(ninja.ModelFile(self.original, "cam"), "cam")

    def test_reads_what_was_written(self):
        cam = ninja.ModelFile(self.original).records[0].motions[0]
        self.assertIsInstance(cam, ninja.CameraMotion)
        self.assertEqual((cam.frames, cam.spline, len(cam.tracks[0]), len(cam.tracks[6])), (12, 1, 3, 3))
        self.assertEqual(cam.tracks[8], [(0, [0]), (6, [0x400])])
        self.assertEqual(self.stats["cameras"], 1)

    def test_unchanged_import_is_the_original(self):
        out, report = gltf_import.import_glb(self.original, self.glb, "cam")
        self.assertEqual(out, self.original)
        self.assertEqual(report["cameras"], 0)

    def test_rebuild_shows_the_same(self):
        out, report = gltf_import.import_glb(self.original, self.glb, "cam", rebuild=True)
        self.assertEqual(report["cameras"], 1)
        cam = ninja.ModelFile(out).records[0].motions[0]
        # Written linear, with a target key a frame; channel 8 kept.
        self.assertEqual((cam.spline, len(cam.tracks[6])), (0, 12))
        self.assertEqual(cam.tracks[8], [(0, [0]), (6, [0x400])])
        self.assertEqual(roundtrip.compare(self.original, out, "cam"), [])

    def test_moved_eye_arrives(self):
        g = gltf_import.Glb(self.glb)
        anim = g.j["animations"][0]
        ch = next(c for c in anim["channels"] if c["target"]["path"] == "translation")
        acc = g.j["accessors"][anim["samplers"][ch["sampler"]]["output"]]
        view = g.j["bufferViews"][acc["bufferView"]]
        at = view.get("byteOffset", 0) + acc.get("byteOffset", 0)
        data = bytearray(g.bin)
        x, y, z = struct.unpack_from("<3f", data, at + 12 * 3)
        struct.pack_into("<3f", data, at + 12 * 3, x, y + 7.0, z)
        g.bin = bytes(data)
        out, report = gltf_import.import_glb(self.original, g.glb(), "cam")
        self.assertEqual(report["cameras"], 1)
        before = ninja.ModelFile(self.original).records[0].motions[0]
        after = ninja.ModelFile(out).records[0].motions[0]
        e0, t0 = gltf_export.camera_at(before, 3)
        e1, t1 = gltf_export.camera_at(after, 3)
        self.assertAlmostEqual(e1[1] - e0[1], 7.0, places=3)
        # The camera still looks along the same line: the target moved with the eye.
        np.testing.assert_allclose(np.subtract(t1, e1), np.subtract(t0, e0), atol=1e-3)
        diffs = roundtrip.compare(self.original, out, "cam")
        self.assertTrue(diffs and "eye at frame 3" in diffs[0], diffs)


def _archive_file(image):
    """A model file with no records whose texture archive holds `image` (named tex0)."""
    table = 0x18
    entry = b"tex0".ljust(0x20, b"\0") + bytes(8) + struct.pack(">I", len(image))
    head = struct.pack(">iIIII4s", 0, 0x18, 0x18, 0x18, table, b"NMLD")
    return head + struct.pack(">I", 1) + entry + bytes(-(table + 4 + 0x2C) % 32 or 32) + image


BLENDER_SCRIPT = """
import sys, bpy
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.context.scene.render.fps = 30
bpy.ops.import_scene.gltf(filepath=sys.argv[-2])
bpy.ops.export_scene.gltf(filepath=sys.argv[-1], export_format="GLB", export_extras=True, export_animations=True)
"""


@unittest.skipUnless(os.environ.get("SKIES_BLENDER_PYTHON"), "set SKIES_BLENDER_PYTHON to a Python with bpy")
class ThroughBlender(unittest.TestCase):
    """Through Blender's glTF importer and exporter unchanged, the file draws the same."""

    def test_blender_round_trip(self):
        import subprocess
        import tempfile
        original = sample_file()
        glb, _ = gltf_export.export(ninja.ModelFile(original), "sample")
        with tempfile.TemporaryDirectory() as d:
            src, dst, script = (os.path.join(d, n) for n in ("in.glb", "out.glb", "through.py"))
            with open(src, "wb") as f:
                f.write(glb)
            with open(script, "w") as f:
                f.write(BLENDER_SCRIPT)
            subprocess.run([os.environ["SKIES_BLENDER_PYTHON"], script, src, dst], check=True,
                           capture_output=True)
            with open(dst, "rb") as f:
                out, report = gltf_import.import_glb(original, f.read(), "sample")
        self.assertEqual(report["models"], 4)
        self.assertEqual(roundtrip.compare(original, out, "sample"), [])


class Angles(unittest.TestCase):
    def test_angles_round_trip(self):
        rng = np.random.default_rng(1)
        for other in (False, True):
            for _ in range(200):
                angles = [int(a) for a in rng.integers(-0x4000, 0x4000, 3)]
                q = gltf_export.euler_quat(angles, other)
                back = gltf_import.angles_of(q, other)
                self.assertTrue(gltf_import.same_rotation(q, back, other, 1e-6), (angles, back))
                self.assertEqual(gltf_import.angles_of(q, other, angles), angles)

    def test_gimbal_lock(self):
        # player.mld holds nodes turned a quarter turn about the middle axis.
        for other, angles in ((False, [-7735, -49152, 7735]), (True, [-0x4000, 1234, -800]),
                              (False, [300, 0x4000, -700]), (True, [0x4000, -5000, 2500])):
            q = gltf_export.euler_quat(angles, other)
            back = gltf_import.angles_of(q, other, angles)
            self.assertTrue(gltf_import.same_rotation(q, back, other, 1e-6), (angles, back))
            self.assertTrue(gltf_import.same_rotation(q, gltf_import.angles_of(q, other), other, 1e-6))


def small_glb(size=16, material_extras=None, two_nodes=False, double_sided=True, rgba=None, lies=None):
    """A glb made by hand: a textured quad (two triangles) on a node, optionally a second
    quad on a child node, one material with a base colour picture of size x size. `lies` says
    how the picture lies (a textureInfo), and gives the quad a second UV map, a quarter the size."""
    import io
    import json
    from PIL import Image
    pixels = np.zeros((size, size, 4), np.uint8) if rgba is None else rgba
    if rgba is None:
        pixels[..., :3] = 200
        pixels[..., 3] = 255
    png = io.BytesIO()
    Image.fromarray(pixels).save(png, "PNG")
    pos = np.array([[-1, -1, 0], [1, -1, 0], [1, 1, 0], [-1, 1, 0]], "<f4")
    uv = np.array([[0, 1], [1, 1], [1, 0], [0, 0]], "<f4")
    idx = np.array([0, 1, 2, 0, 2, 3], "<u2")
    blob = bytearray()
    views, accessors = [], []

    def add(data, target=None, **accessor):
        blob.extend(bytes(-len(blob) % 4))
        views.append({"buffer": 0, "byteOffset": len(blob), "byteLength": len(data)})
        blob.extend(data)
        if accessor:
            accessors.append({"bufferView": len(views) - 1, **accessor})
        return len(views) - 1
    add(pos.tobytes(), componentType=5126, count=4, type="VEC3", min=[-1, -1, 0], max=[1, 1, 0])
    add(uv.tobytes(), componentType=5126, count=4, type="VEC2")
    add(idx.tobytes(), componentType=5123, count=6, type="SCALAR")
    image_view = add(png.getvalue())
    mat = {"name": "m", "pbrMetallicRoughness": {"baseColorTexture": {"index": 0, **(lies or {})}},
           "doubleSided": double_sided}
    if material_extras:
        mat["extras"] = material_extras
    attributes = {"POSITION": 0, "TEXCOORD_0": 1}
    if lies is not None:
        add((uv / 4).tobytes(), componentType=5126, count=4, type="VEC2")
        attributes["TEXCOORD_1"] = 3
    nodes = [{"name": "a", "mesh": 0, "children": [1]}, {"name": "b", "mesh": 0, "translation": [0, 3, 0]}] if two_nodes \
        else [{"name": "a", "mesh": 0}]
    j = {"asset": {"version": "2.0"}, "scene": 0, "scenes": [{"nodes": [0]}], "nodes": nodes,
         "meshes": [{"primitives": [{"attributes": attributes, "indices": 2, "material": 0}]}],
         "materials": [mat], "textures": [{"source": 0}], "images": [{"name": "spark.png", "bufferView": image_view}],
         "buffers": [{"byteLength": len(blob)}], "bufferViews": views, "accessors": accessors}
    return _pack_glb(j, bytes(blob))


def _pack_glb(j, blob):
    import json
    text = json.dumps(j).encode()
    text += b" " * (-len(text) % 4)
    blob += bytes(-len(blob) % 4)
    return (struct.pack("<4sII", b"glTF", 2, 12 + 8 + len(text) + 8 + len(blob)) + struct.pack("<I4s", len(text), b"JSON")
            + text + struct.pack("<I4s", len(blob), b"BIN\0") + blob)


class NewEffectModel(unittest.TestCase):
    """`models.py new`: a model file written from a glTF alone."""

    def written(self, **kw):
        import new_model
        blend = kw.pop("blend", "additive")
        out, report = new_model.new_model_file(small_glb(**kw), "e5000100", blend)
        return out, report, ninja.ModelFile(out, "new")

    def test_reads_back(self):
        out, report, mf = self.written(two_nodes=True)
        self.assertEqual(len(mf.records), 1)
        self.assertEqual(mf.records[0].name, "e5000100")
        self.assertEqual(len(mf.records[0].models[0].model.nodes), 2)
        self.assertEqual([(t.name, t.width, t.height) for t in mf.textures], [("spark", 16, 16)])
        self.assertEqual(mf.records[0].models[0].textures.names, ["spark"])
        glb, stats = gltf_export.export(mf, "new")
        self.assertEqual(stats["triangles"], 4)
        self.assertEqual(report["triangles"], 4)
        g = gltf_import.Glb(glb)
        node_b = [n for n in g.nodes if n.get("translation") == [0.0, 3.0, 0.0]]
        self.assertEqual(len(node_b), 1)
        # The disc's tools read it as they read a disc file: unchanged import is the identity.
        again, _ = gltf_import.import_glb(out, glb, "new")
        self.assertEqual(again, out)

    def test_where_a_picture_lies(self):
        """By the UV map its material names, moved as that says, which is what Blender's Mapping node is."""
        moved = {"KHR_texture_transform": {"offset": [0.25, 0.5], "scale": [2.0, 3.0], "rotation": math.pi / 2}}
        for lies, where in (({}, lambda u, v: (u, v)), ({"texCoord": 1}, lambda u, v: (u / 4, v / 4)),
                            ({"extensions": moved}, lambda u, v: (3 * v + 0.25, 0.5 - 2 * u)),
                            ({"texCoord": 1, "extensions": moved}, lambda u, v: (3 / 4 * v + 0.25, 0.5 - u / 2))):
            _, _, mf = self.written(lies=lies)
            g = gltf_import.Glb(gltf_export.export(mf, "new")[0])
            prim, = next(m for m in g.j["meshes"])["primitives"]
            pos, uv = (g.accessor(prim["attributes"][name]) for name in ("POSITION", "TEXCOORD_0"))
            np.testing.assert_allclose(uv, [where((x + 1) / 2, (1 - y) / 2) for x, y, _ in pos], atol=1 / 255,
                                       err_msg=str(lies))
        with self.assertRaisesRegex(ValueError, "material m: its picture lies by a UV map that the mesh does not"):
            self.written(lies={"texCoord": 2})

    def materials(self, **kw):
        out, _, mf = self.written(**kw)
        g = gltf_import.Glb(gltf_export.export(mf, "new")[0])
        return g.j["materials"][0]

    def test_blend_words(self):
        for blend, factors, alpha in (("additive", ["src_alpha", "one"], True),
                                      ("alpha", ["src_alpha", "inv_src_alpha"], True),
                                      ("opaque", ["src_alpha", "inv_src_alpha"], False)):
            m = self.materials(blend=blend)
            self.assertEqual(m["extras"]["blend"], factors, blend)
            # Unlit (0x01), no specular (0x02), the alpha pass (0x08), double sided (0x10).
            self.assertEqual(m["extras"]["strip_flags"], 0x13 | (0x08 if alpha else 0), blend)
            self.assertIn("KHR_materials_unlit", m["extensions"])
        self.assertEqual(self.materials(blend="additive")["extras"]["material_chunk"][0], 0x2113)

    def test_material_extras_and_single_sided(self):
        m = self.materials(blend="additive", material_extras={"effect_blend": "opaque"}, double_sided=False)
        self.assertEqual(m["extras"]["blend"], ["src_alpha", "inv_src_alpha"])
        self.assertEqual(m["extras"]["strip_flags"], 0x03)

    def test_polygon_words_are_the_discs(self):
        """What the game needs of an additive model, as the disc's six single-picture glows
        have it (material 0x2113, texture 0x?408 / 0x4000, strips 0x1B41), and of the others."""
        for blend, material, strips in (("additive", 0x2113, 0x1B41), ("alpha", 0x2513, 0x1B41),
                                        ("opaque", 0x2513, 0x1341)):
            _, _, mf = self.written(blend=blend)
            ops = [op for m in mf.records[0].models[0].model.models.values() for op in m.polygons]
            kinds = [(op.kind, op.word) for op in ops if op.kind != "end"]
            self.assertEqual(kinds[0], ("material", material), blend)
            self.assertEqual(ops[0].values, [0xFFFF] * 4)
            # Mipmap D-adjust 4 (the disc's chunks all carry it), the sampler's wrap in the
            # top nibble (this glTF has none: repeat), texture 0 of the list.
            self.assertEqual(kinds[1], ("texture", 0x0408), blend)
            self.assertEqual(ops[1].unit, 0x4000)
            self.assertEqual(kinds[2], ("strip", strips), blend)

    def test_header_reference_node_and_texture_fields(self):
        out, _, mf = self.written()
        # The reference {NJCM offset; flags; NJTL offset; 0}: the disc's flags word.
        ref = mf.records[0].models[0]
        self.assertEqual(ref.flags, 0x160)
        self.assertEqual(ref.extra, 0)
        # The header's end of records and start of the chunk area, as the disc's files.
        self.assertEqual(struct.unpack_from(">4I", out, 0)[2:], (0x7C, ref.offset))
        # A lone node at the identity: no position, rotation or scale (0x07) and no child
        # (0x10), as the disc's effect models (0x17).
        self.assertEqual([n.flags for n in ref.model.nodes[:1]], [0x17])
        # The texture's global index is the disc's 0, whatever the picture is called.
        self.assertEqual([t.global_index for t in mf.textures], [0])

    def test_node_flags_leave_moved_values_alone(self):
        import new_model
        node = nw.WNode(0x10, [0.0, 1.0, 0.0], [0, 0x4000, 0], [1.0, 1.0, 1.0])
        new_model.identity_flags([node])
        self.assertEqual(node.flags, 0x10 | 0x04)
        node = nw.WNode(0x10, [0.0, 0.0, 0.0], [0, 0, 0], [2.0, 1.0, 1.0])
        new_model.identity_flags([node])
        self.assertEqual(node.flags, 0x10 | 0x01 | 0x02)

    def test_texture_formats(self):
        clear = np.full((16, 16, 4), 255, np.uint8)
        _, _, mf = self.written(rgba=clear)
        self.assertEqual(mf.textures[0].format, 0xE)
        soft = clear.copy()
        soft[..., 3] = 90
        _, _, mf = self.written(rgba=soft)
        self.assertEqual(mf.textures[0].format, 0x5)

    def test_refused(self):
        import new_model
        for size in (24, 512, 4):
            with self.assertRaisesRegex(ValueError, "power of two"):
                new_model.new_model_file(small_glb(size=size), "e5000100")
        with self.assertRaisesRegex(ValueError, "blend"):
            new_model.new_model_file(small_glb(), "e5000100", "glowy")
        with self.assertRaisesRegex(ValueError, "no triangles|no nodes"):
            new_model.new_model_file(_pack_glb({"asset": {"version": "2.0"}, "scenes": [{"nodes": []}], "nodes": []}, b""),
                                     "e5000100")


def camera_glb(nodes, tracks, scene=None):
    """A glb of camera nodes made by hand. nodes: glTF node dicts (a camera node has
    "camera": 0); tracks: [(node, "translation" or "rotation", times, values)], each
    its own sampler of an animation."""
    blob = bytearray()
    views, accessors = [], []

    def add(array, **accessor):
        data = np.asarray(array, "<f4").tobytes()
        blob.extend(bytes(-len(blob) % 4))
        views.append({"buffer": 0, "byteOffset": len(blob), "byteLength": len(data)})
        blob.extend(data)
        accessors.append({"bufferView": len(views) - 1, "componentType": 5126, **accessor})
        return len(accessors) - 1

    samplers, channels = [], []
    for node, path, times, values in tracks:
        times = np.asarray(times, float)
        values = np.asarray(values, float)
        a = add(times, count=len(times), type="SCALAR", min=[float(times.min())], max=[float(times.max())])
        b = add(values, count=len(values), type="VEC3" if path == "translation" else "VEC4")
        samplers.append({"input": a, "output": b, "interpolation": "LINEAR"})
        channels.append({"sampler": len(samplers) - 1, "target": {"node": node, "path": path}})
    j = {"asset": {"version": "2.0"}, "scene": 0,
         "scenes": [{"nodes": scene if scene is not None else [i for i in range(len(nodes))
                                                              if not any(i in n.get("children", []) for n in nodes)]}],
         "nodes": nodes, "cameras": [{"type": "perspective", "perspective": {"yfov": 1.0, "znear": 1.0}}]}
    if samplers:
        j["animations"] = [{"samplers": samplers, "channels": channels}]
        j["buffers"] = [{"byteLength": len(blob)}]
        j["bufferViews"] = views
        j["accessors"] = accessors
    return _pack_glb(j, bytes(blob))


class NewCameraFile(unittest.TestCase):
    """`models.py new` with cameras and no meshes: a file MOTION CAMERA plays (a pair of
    position motions, eye and target, for each camera)."""

    FPS = 30.0
    TURN_LEFT = [0.0, float(np.sqrt(0.5)), 0.0, float(np.sqrt(0.5))]     # a quarter turn about +Y

    def written(self, nodes, tracks, scene=None):
        import new_model
        out, report = new_model.new_model_file(camera_glb(nodes, tracks, scene), "e5000200")
        mf = ninja.ModelFile(out, "cam")
        return out, report, mf

    def test_animated_camera_reads_back(self):
        import new_model
        times = [0.0, 0.1, 0.2, 0.3]                       # 10 frames (0 to 9) at 30 a second
        eyes = [[0, 5, 40], [10, 5, 30], [20, 8, 20], [30, 5, 10]]
        # Looks down -Z, then a quarter turn about +Y (towards -X) by the end.
        rots = [[0, 0, 0, 1]] * 2 + [self.TURN_LEFT] * 2
        out, report, mf = self.written([{"name": "cam", "camera": 0}],
                                       [(0, "translation", times, eyes), (0, "rotation", times, rots)])
        self.assertEqual(report["cameras"], 1)
        self.assertEqual(report["frames"], [10])
        # An empty texture table at +0x10, as the disc's camera files have: 0 there stops the
        # battle loader.
        (table,) = struct.unpack_from(">I", out, 0x10)
        self.assertNotEqual(table, 0)
        self.assertEqual(table % 32, 0)
        self.assertEqual(struct.unpack_from(">I", out, table)[0], 0)
        self.assertEqual(ninja.texture_archive(out), [])
        rec = mf.records[0]
        self.assertEqual(rec.name, "e5000200")
        self.assertEqual(len(rec.models[0].model.nodes), 1)
        self.assertEqual([type(m).__name__ for m in rec.motions], ["Motion", "Motion"])
        for m in rec.motions:
            self.assertEqual((m.frames, m.type, m.interpolation, len(m.nodes[0]["pos"])), (10, 3, 2, 10))
        g = gltf_import.Glb(camera_glb([{"name": "cam", "camera": 0}],
                                       [(0, "translation", times, eyes), (0, "rotation", times, rots)]))
        want_eyes, want_targets = new_model.camera_paths(g, 0)
        for frame in (0, 1, 4, 9):
            eye, target = new_model.sample_camera(rec, 0, frame)
            np.testing.assert_allclose(eye, want_eyes[frame], atol=1e-4)
            np.testing.assert_allclose(target, want_targets[frame], atol=1e-3)
        # The eye is the node's translation: 0.1 s is frame 3, 0.2 s frame 6.
        np.testing.assert_allclose(new_model.sample_camera(rec, 0, 3)[0], [10, 5, 30], atol=1e-4)
        np.testing.assert_allclose(new_model.sample_camera(rec, 0, 6)[0], [20, 8, 20], atol=1e-4)
        # Frame 0 looks down -Z from the eye; frame 9 a quarter turn on, down -X.
        np.testing.assert_allclose(new_model.sample_camera(rec, 0, 0)[1], [0, 5, 40 - 100], atol=1e-3)
        np.testing.assert_allclose(new_model.sample_camera(rec, 0, 9)[1], [30 - 100, 5, 10], atol=1e-3)
        # Written as a model, it reads as the tools read the disc's files.
        glb, _ = gltf_export.export(mf, "cam")
        again, _ = gltf_import.import_glb(out, glb, "cam")
        self.assertEqual(again, out)

    def test_target_distance_and_parent(self):
        import new_model
        nodes = [{"name": "rig", "translation": [0, 0, 100], "rotation": self.TURN_LEFT, "children": [1]},
                 {"name": "cam", "camera": 0, "translation": [0, 2, 0], "extras": {"target_distance": 10}}]
        _, _, mf = self.written(nodes, [(1, "translation", [0.0, 0.1], [[0, 2, 0], [0, 2, 3]])], scene=[0])
        rec = mf.records[0]
        # The rig turns a quarter about +Y: the camera's own +Z (its back) lies along +X,
        # its view, -Z, along -X; its offsets add to the rig's place.
        eye, target = new_model.sample_camera(rec, 0, 0)
        np.testing.assert_allclose(eye, [0, 2, 100], atol=1e-4)
        np.testing.assert_allclose(target, [-10, 2, 100], atol=1e-4)
        eye, target = new_model.sample_camera(rec, 0, 3)
        np.testing.assert_allclose(eye, [3, 2, 100], atol=1e-4)

    def test_still_camera_has_two_frames(self):
        import new_model
        _, report, mf = self.written([{"name": "cam", "camera": 0, "translation": [1, 2, 3]}], [])
        self.assertEqual(report["frames"], [2])
        eye, target = new_model.sample_camera(mf.records[0], 0, 1)
        np.testing.assert_allclose(eye, [1, 2, 3], atol=1e-6)
        np.testing.assert_allclose(target, [1, 2, -97], atol=1e-4)

    def test_cameras_pair_in_name_order(self):
        import new_model
        nodes = [{"name": "b", "camera": 0, "translation": [0, 0, 20]},
                 {"name": "a", "camera": 0, "translation": [0, 0, 10]}]
        out, report, mf = self.written(nodes, [(0, "translation", [0.0, 0.1], [[0, 0, 20], [0, 0, 21]])])
        self.assertEqual((report["cameras"], report["frames"]), (2, [2, 4]))
        rec = mf.records[0]
        self.assertEqual(len(rec.motions), 4)
        self.assertEqual(new_model.sample_camera(rec, 0, 1)[0], [0, 0, 10])
        np.testing.assert_allclose(new_model.sample_camera(rec, 1, 3)[0], [0, 0, 21], atol=1e-4)

    def test_game_interpolation_between_keys(self):
        # battle_key_animation_step_two_stream: between two keys, the previous key's value
        # plus the difference scaled by time / the later key's frame, not the span.
        import new_model
        track = [(0, [0.0, 0.0, 0.0]), (4, [4.0, 0.0, 0.0]), (8, [8.0, 0.0, 0.0])]
        motion = ninja.Motion.__new__(ninja.Motion)
        motion.nodes = [{"pos": track}]
        record = SimpleNamespaceRecord([motion, motion])
        self.assertEqual(new_model.sample_camera(record, 0, 2)[0], [2.0, 0.0, 0.0])
        self.assertEqual(new_model.sample_camera(record, 0, 6)[0], [4.0 + 4.0 * 6 / 8, 0.0, 0.0])
        self.assertEqual(new_model.sample_camera(record, 0, 99)[0], [8.0, 0.0, 0.0])

    def test_meshes_make_an_effect_model_and_cameras_are_ignored(self):
        import new_model
        glb = small_glb()
        g = gltf_import.Glb(glb)
        g.j["cameras"] = [{"type": "perspective", "perspective": {"yfov": 1.0, "znear": 1.0}}]
        g.j["nodes"].append({"name": "cam", "camera": 0})
        g.j["scenes"][0]["nodes"].append(len(g.j["nodes"]) - 1)
        out, report = new_model.new_model_file(g.glb(), "e5000100")
        self.assertEqual(report["cameras_ignored"], 1)
        self.assertEqual(ninja.ModelFile(out, "x").records[0].motions, [])

    def test_refused(self):
        import new_model
        nodes = [{"name": "cam", "camera": 0, "extras": {"target_distance": 0}}]
        with self.assertRaisesRegex(ValueError, "target_distance"):
            self.written(nodes, [])


class SharedReference(unittest.TestCase):
    """A room's things to look at name one model reference between them (the box their
    trigger is built from); changing one record's tree gives that record a reference of
    its own and leaves the others theirs."""

    def setUp(self):
        def box():
            root = nw.WNode(0, [0.0, 0.0, 0.0], [0, 0, 0], [1.0, 1.0, 1.0])
            root.model = nw.WModel([(0x29, 0, 0, [([0, 0, 0], [0, 1, 0], None), ([1, 0, 0], [0, 1, 0], None),
                                                  ([0, 0, 1], [0, 1, 0], None)])], [
                material(), ("strip", 0x40 | 0x02 << 8, 1, [(False, [(0, None), (1, None), (2, None)])])])
            return nw.njcm([root])
        data = bytearray(model_file([("one", [(box(), None)], []), ("two", [(box(), None)], [])], []))
        mf = ninja.ModelFile(bytes(data), "shared")
        # Point the second record's list item at the first record's reference.
        self.shared = mf.records[0].models[0].offset
        struct.pack_into(">I", data, mf.records[1].lists[3] + 4, self.shared)
        self.original = bytes(data)
        mf = ninja.ModelFile(self.original, "shared")
        self.assertEqual(mf.records[1].models[0].offset, self.shared)
        self.glb, _ = gltf_export.export(mf, "shared")

    def test_a_changed_tree_gets_its_own_reference(self):
        g = gltf_import.Glb(self.glb)
        node = next(n for n in g.nodes if n.get("name") == "two.0.node0")
        node["translation"] = [3.0, 0.0, -2.0]
        out, report = gltf_import.import_glb(self.original, g.glb(), "shared")
        self.assertEqual(report["models"], 1)
        mf = ninja.ModelFile(out, "shared")
        one, two = mf.records[0].models[0], mf.records[1].models[0]
        self.assertEqual(one.offset, self.shared)
        self.assertNotEqual(two.offset, self.shared)
        self.assertEqual(list(one.model.nodes[0].pos), [0.0, 0.0, 0.0])
        self.assertEqual(list(two.model.nodes[0].pos), [3.0, 0.0, -2.0])
        self.assertEqual((two.flags, two.extra), (one.flags, one.extra))
        # And an unchanged import is still the original.
        same, _ = gltf_import.import_glb(self.original, self.glb, "shared")
        self.assertEqual(same, self.original)


class SimpleNamespaceRecord:
    def __init__(self, motions):
        self.motions = motions


class ArchiveLayout(unittest.TestCase):
    """nw.archive lays members out as the disc's archives are: the first right after
    the entries (what skies_battle_archive_to_host takes as well formed), 8-byte aligned."""

    def test_first_member_follows_the_entries(self):
        members = [(103660, bytes(13)), (5000100, bytes(40)), (5000600, bytes(8))]
        out = nw.archive(members, struct.pack(">hhhh", 0x18, 62, 0, -1))
        self.assertEqual(struct.unpack_from(">hhhh", out, 0), (0x18, 62, 3, -1))
        offsets = [struct.unpack_from(">iII", out, 8 + 0x10 * i) for i in range(3)]
        self.assertEqual(offsets[0][1], 8 + 0x10 * 3)
        self.assertEqual([o % 8 for _, o, _ in offsets], [0, 0, 0])
        self.assertEqual([(k, s) for k, _, s in offsets], [(103660, 13), (5000100, 40), (5000600, 8)])
        self.assertEqual(ninja.archive_members(out), members)


if __name__ == "__main__":
    unittest.main()
