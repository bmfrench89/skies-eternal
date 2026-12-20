# The Six-Moon Tempest's effect models, one .glb each, for `models.py new`.
# blender -b --python tempest_models.py -- TEX_DIR OUT_DIR
# Axes: Blender Z is up, exported Y-up, so the ground plane is Blender's XY. Crossed squares
# are billboard-ish stand-ins; the sigil and the ground flash lie flat; the column stands on
# Z; blades and slash are crescents in the XZ plane (facing the camera along Y).
# Blend modes come from build.py's `models.py new --blend`, not from here.
import sys, os, math
import bpy

tex_dir, out_dir = sys.argv[sys.argv.index("--") + 1:][:2]
os.makedirs(out_dir, exist_ok=True)

COLOURS = ["green", "red", "purple", "blue", "yellow", "silver"]


# ---- mesh helpers: a list of quads, each corner with its own UV (unwelded, so seams are free)

class Quads:
    def __init__(self):
        self.verts, self.faces, self.uvs = [], [], []

    def quad(self, corners, uvs=((0, 0), (1, 0), (1, 1), (0, 1))):
        base = len(self.verts)
        self.verts.extend(corners)
        self.faces.append((base, base + 1, base + 2, base + 3))
        self.uvs.extend(uvs)


def crossed(half):
    q = Quads()
    h = half
    q.quad([(-h, -h, 0), (h, -h, 0), (h, h, 0), (-h, h, 0)])      # flat on the ground
    q.quad([(-h, 0, -h), (h, 0, -h), (h, 0, h), (-h, 0, h)])      # upright, across X
    q.quad([(0, -h, -h), (0, h, -h), (0, h, h), (0, -h, h)])      # upright, across Y
    return q


def flat(half):
    q = Quads()
    h = half
    q.quad([(-h, -h, 0), (h, -h, 0), (h, h, 0), (-h, h, 0)])
    return q


def column(radius, height, sides=14):
    q = Quads()
    for i in range(sides):
        a0 = 2 * math.pi * i / sides
        a1 = 2 * math.pi * (i + 1) / sides
        p0 = (radius * math.cos(a0), radius * math.sin(a0))
        p1 = (radius * math.cos(a1), radius * math.sin(a1))
        q.quad([(p0[0], p0[1], 0), (p1[0], p1[1], 0), (p1[0], p1[1], height), (p0[0], p0[1], height)],
               uvs=((i / sides, 0), ((i + 1) / sides, 0), ((i + 1) / sides, 1), (i / sides, 1)))
    return q


def crescent(length, width, half_angle_deg=62, centred=False, steps=24):
    """An arc in the XZ plane, u along it (arc length ~ length), v across it. Width tapers to
    points at both ends. v = 1 is the outer (convex) edge; `centred` spreads the width on both
    sides of the arc instead (for a glow)."""
    a = math.radians(half_angle_deg)
    radius = length / (2 * a)
    q = Quads()
    for i in range(steps):
        row = []
        for u in (i / steps, (i + 1) / steps):
            th = a * (2 * u - 1)
            w = width * math.sin(math.pi * u)
            r_in = radius + (-w / 2 if centred else -w)
            r_out = radius + (w / 2 if centred else 0)
            row.append(((r_in * math.sin(th), 0, r_in * math.cos(th)), (r_out * math.sin(th), 0, r_out * math.cos(th)), u))
        (i0, o0, u0), (i1, o1, u1) = row
        q.quad([i0, i1, o1, o0], uvs=((u0, 0), (u1, 0), (u1, 1), (u0, 1)))
    return q


def build(stem, quads, picture):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    mesh = bpy.data.meshes.new(stem)
    mesh.from_pydata(quads.verts, [], quads.faces)
    uv = mesh.uv_layers.new(name="UVMap")
    for loop in mesh.loops:
        uv.data[loop.index].uv = quads.uvs[loop.vertex_index]
    obj = bpy.data.objects.new(stem, mesh)
    bpy.context.scene.collection.objects.link(obj)
    mat = bpy.data.materials.new(stem)
    mat.use_nodes = True
    mat.use_backface_culling = False  # double-sided
    bsdf = next(n for n in mat.node_tree.nodes if n.type == "BSDF_PRINCIPLED")
    tex = mat.node_tree.nodes.new("ShaderNodeTexImage")
    image = bpy.data.images.load(os.path.join(tex_dir, picture + ".png"))
    image.name = picture
    tex.image = image
    tex.extension = "EXTEND"
    mat.node_tree.links.new(tex.outputs["Color"], bsdf.inputs["Base Color"])
    mat.node_tree.links.new(tex.outputs["Alpha"], bsdf.inputs["Alpha"])
    mesh.materials.append(mat)
    path = os.path.join(out_dir, stem + ".glb")
    bpy.ops.export_scene.gltf(filepath=path, export_format="GLB", export_extras=True,
                              export_image_format="AUTO", export_yup=True)
    print("tempest_models: wrote", path)


# (stem, shape, picture)
build("e5000200", flat(30), "sigil")
build("e5000210", column(4, 120), "column")
build("e5000220", crossed(4), "sparkle")
build("e5000230", crossed(2), "dust")
build("e5000240", flat(16), "flash_ring")
for i, c in enumerate(COLOURS):
    build(f"e500010{i}", crossed(8), f"moon_{c}")
    build(f"e500011{i}", crossed(14), f"halo_{c}")
    build(f"e500030{i}", crescent(20, 5), f"blade_{c}")
build("e5000400", crossed(24), "fullmoon")
build("e5000401", crossed(24 * 1.6), "fullmoon_halo")
build("e5000500", crescent(60, 13), "slash")
build("e5000501", crescent(60, 30, centred=True), "slash_glow")
