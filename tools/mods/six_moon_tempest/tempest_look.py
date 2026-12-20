# A Blender preview of each model: blender -b --python tempest_look.py -- GLB_DIR OUT_DIR
# Flat-shaded, textured, alpha over a dark ground (close to how an additive effect reads).
# Not the game's own drawing; it checks shape, size, facing and the picture on it.
import sys, os, glob, math
import bpy
from mathutils import Vector

glb_dir, out_dir = sys.argv[sys.argv.index("--") + 1:][:2]
os.makedirs(out_dir, exist_ok=True)

for path in sorted(glob.glob(os.path.join(glb_dir, "*.glb"))):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.gltf(filepath=path)
    scene = bpy.context.scene
    pts = []
    for o in scene.objects:
        if o.type == "MESH":
            pts += [o.matrix_world @ Vector(c) for c in o.bound_box]
    lo = Vector((min(p[i] for p in pts) for i in range(3)))
    hi = Vector((max(p[i] for p in pts) for i in range(3)))
    centre = (lo + hi) / 2
    size = max(hi - lo)
    cam = bpy.data.objects.new("cam", bpy.data.cameras.new("cam"))
    scene.collection.objects.link(cam)
    cam.data.type = "ORTHO"
    cam.data.ortho_scale = size * 1.5
    d = Vector((0.55, -0.80, 0.50)).normalized()
    cam.location = centre + d * size * 4
    cam.rotation_euler = (-d).to_track_quat("-Z", "Y").to_euler()
    scene.camera = cam
    scene.render.engine = "BLENDER_WORKBENCH"
    sh = scene.display.shading
    sh.light = "FLAT"
    sh.color_type = "TEXTURE"
    scene.world = bpy.data.worlds.new("w")
    scene.world.color = (0.02, 0.02, 0.05)
    scene.render.resolution_x = scene.render.resolution_y = 384
    scene.render.film_transparent = False
    scene.render.image_settings.file_format = "PNG"
    scene.render.filepath = os.path.join(out_dir, os.path.splitext(os.path.basename(path))[0] + ".png")
    bpy.ops.render.render(write_still=True)
    print("tempest_look: wrote", scene.render.filepath)
