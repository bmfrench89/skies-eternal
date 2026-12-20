# Renders each camera at its first, middle and last frame over stand-ins for the scene:
# blender -b --python tempest_preview.py -- CAMERAS_JSON OUT_DIR
# CAMERAS_JSON: {name: {"eyes": [[x,y,z]...], "targets": [...]}} a row a frame, as
# `new_model.sample_camera` gives them from the written camera files (build.py makes it).
# Stand-ins come from tempest_layout.py: a box for Vyse, boxes on the enemy line, spheres
# for the six moons and the full moon, a line for the slash's path. Game space (Y up, +Z
# ahead) maps to Blender's as the glTF importer does: (x, y, z) -> (x, -z, y).
import sys, os, json, math
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import bpy
from mathutils import Vector
import tempest_layout as L

cams_json, out_dir = sys.argv[sys.argv.index("--") + 1:][:2]
os.makedirs(out_dir, exist_ok=True)
cams = json.load(open(cams_json))


def B(p):
    return Vector((p[0], -p[2], p[1]))


COLOURS = [(0.2, 0.9, 0.3), (0.95, 0.2, 0.2), (0.7, 0.3, 0.95), (0.25, 0.45, 1.0), (1.0, 0.9, 0.2), (0.85, 0.9, 1.0)]


def material(colour):
    m = bpy.data.materials.new("m")
    m.diffuse_color = (*colour, 1.0)
    return m


def box(centre, size, colour):
    bpy.ops.mesh.primitive_cube_add(size=1, location=B(centre))
    o = bpy.context.object
    o.scale = (size[0], size[2], size[1])      # game x, z, y -> Blender x, y, z
    o.data.materials.append(material(colour))


def sphere(centre, radius, colour):
    bpy.ops.mesh.primitive_uv_sphere_add(radius=radius, location=B(centre), segments=24, ring_count=12)
    bpy.context.object.data.materials.append(material(colour))
    return bpy.context.object


GROUPS = {}
# what each beat shows: the pieces that exist by then
SHOWN = {"draw": ("column",), "rise": ("moons",), "moonfall": ("moons",), "convergence": ("moons", "full"),
         "tempest": ("full", "slash")}


def build_scene():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.mesh.primitive_plane_add(size=400, location=(0, -40, -0.05))
    bpy.context.object.data.materials.append(material((0.16, 0.17, 0.2)))
    # grid lines every 10 units show depth on the flat ground
    for i in range(-20, 21):
        for a in ("x", "z"):
            if a == "x":
                box((i * 10, -0.02, 40), (0.15, 0.02, 400), (0.28, 0.29, 0.34))
            else:
                box((0, -0.02, i * 10), (400, 0.02, 0.15), (0.28, 0.29, 0.34))
    box((0, L.VYSE_HEIGHT / 2, 0), (6, L.VYSE_HEIGHT, 6), (0.2, 0.55, 1.0))      # Vyse
    for x in L.ENEMY_XS:
        box((x, L.ENEMY_HEIGHT / 2, L.ENEMY_Z), (L.ENEMY_WIDTH, L.ENEMY_HEIGHT, L.ENEMY_WIDTH), (0.8, 0.25, 0.25))
    GROUPS["moons"] = [sphere((x, y, z), L.MOON_HALF * 0.6, c) for (x, y, z), c in zip(L.MOONS, COLOURS)]
    GROUPS["full"] = [sphere(L.FULL_MOON, L.FULL_MOON_HALF * 0.8, (0.9, 0.93, 1.0))]
    # the column drawn thin (a quarter of its radius) so Vyse inside it stays visible
    bpy.ops.mesh.primitive_cylinder_add(radius=L.COLUMN_RADIUS / 4, depth=L.COLUMN_HEIGHT, location=B((0, L.COLUMN_HEIGHT / 2, 0)))
    bpy.context.object.data.materials.append(material((1.0, 1.0, 0.7)))
    GROUPS["column"] = [bpy.context.object]
    bpy.ops.mesh.primitive_cylinder_add(radius=L.SIGIL_HALF, depth=0.1, location=B((0, 0.05, 0)))
    bpy.context.object.data.materials.append(material((0.5, 0.8, 0.6)))
    # the slash path: a row of small yellow beads along two segments
    a, b, c = (Vector(p) for p in L.SLASH)
    GROUPS["slash"] = [sphere(seg[0].lerp(seg[1], k / 12), 0.9, (1.0, 0.85, 0.1)) for seg in ((a, b), (b, c)) for k in range(12)]
    GROUPS["slash"].append(sphere(c, 0.9, (1.0, 0.85, 0.1)))
    s = bpy.context.scene
    s.render.engine = "BLENDER_WORKBENCH"
    sh = s.display.shading
    sh.light = "FLAT"
    sh.color_type = "MATERIAL"
    s.world = bpy.data.worlds.new("w")
    s.world.color = (0.03, 0.03, 0.09)
    s.render.resolution_x, s.render.resolution_y = 480, 360
    s.render.image_settings.file_format = "PNG"
    cam = bpy.data.objects.new("cam", bpy.data.cameras.new("cam"))
    s.collection.objects.link(cam)
    cam.data.sensor_fit = "VERTICAL"
    cam.data.angle_y = math.radians(L.FOV_DEGREES)
    cam.data.clip_start, cam.data.clip_end = 1.0, 2000.0
    s.camera = cam
    return s, cam


scene, cam = build_scene()
for name, path in cams.items():
    for g, objs in GROUPS.items():
        for o in objs:
            o.hide_render = g not in SHOWN[name]
    n = len(path["eyes"])
    for label, f in (("first", 1), ("mid", n // 2), ("last", n - 1)):
        eye, tgt = B(path["eyes"][f]), B(path["targets"][f])
        cam.location = eye
        cam.rotation_euler = (tgt - eye).to_track_quat("-Z", "Y").to_euler()
        scene.render.filepath = os.path.join(out_dir, f"{name}_{label}_{f}.png")
        bpy.ops.render.render(write_still=True)
        print("tempest_preview: wrote", scene.render.filepath)
