# Renders a room's glTF as the game draws it: each texture times its vertex colours, unlit,
# both sides; the trigger boxes hidden.
#   blender -b --python hall_look.py -- ROOM.glb OUT.png [x,y,z:ax,ay,az:lens ...]
# Views are game coordinates (y up); the defaults look from the south, the north, the west
# and straight down. OUT gets _<n> before .png for each view.
import bpy, sys
from mathutils import Vector

argv = sys.argv[sys.argv.index("--") + 1:]
GLB, OUT = argv[0], argv[1]
VIEWS = argv[2:] or ["8,40,34:-2,4,-14:16", "-6,40,-32:4,4,14:16", "-30,36,6:18,4,0:16", "0.01,170,0:0,0,0:30"]
HIDE = ("goscript", "hasigo1", "hasigo3", "doorwall")

bpy.ops.wm.read_factory_settings(use_empty=True)
sc = bpy.context.scene
bpy.ops.import_scene.gltf(filepath=GLB)

for o in list(bpy.data.objects):
    top = o
    while top.parent:
        top = top.parent
    if top.name.split(".")[0] in HIDE:
        o.hide_render = True

for m in bpy.data.materials:
    if not m.use_nodes:
        continue
    nt = m.node_tree
    img = next((n for n in nt.nodes if n.type == "TEX_IMAGE"), None)
    for n in list(nt.nodes):
        if n.type != "TEX_IMAGE":
            nt.nodes.remove(n)
    out = nt.nodes.new("ShaderNodeOutputMaterial")
    emit = nt.nodes.new("ShaderNodeEmission")
    vc = nt.nodes.new("ShaderNodeVertexColor"); vc.layer_name = "Color"
    mix = nt.nodes.new("ShaderNodeMix"); mix.data_type = "RGBA"; mix.blend_type = "MULTIPLY"
    mix.inputs["Factor"].default_value = 1.0
    if img:
        img.interpolation = "Closest"
        nt.links.new(img.outputs["Color"], mix.inputs["A"])
    else:
        mix.inputs["A"].default_value = (1, 1, 1, 1)
    nt.links.new(vc.outputs["Color"], mix.inputs["B"])
    nt.links.new(mix.outputs["Result"], emit.inputs["Color"])
    if img and m.blend_method != "OPAQUE" or (img and "a" in m.name.lower() and False):
        tr = nt.nodes.new("ShaderNodeBsdfTransparent")
        mx = nt.nodes.new("ShaderNodeMixShader")
        nt.links.new(img.outputs["Alpha"], mx.inputs["Fac"])
        nt.links.new(tr.outputs["BSDF"], mx.inputs[1]); nt.links.new(emit.outputs["Emission"], mx.inputs[2])
        nt.links.new(mx.outputs["Shader"], out.inputs["Surface"])
    else:
        nt.links.new(emit.outputs["Emission"], out.inputs["Surface"])
# the importer names the colour attribute; point every material's node at it
for o in bpy.data.objects:
    if o.type == "MESH" and o.data.color_attributes:
        name = o.data.color_attributes[0].name
        for slot in o.material_slots:
            if slot.material and slot.material.use_nodes:
                for n in slot.material.node_tree.nodes:
                    if n.type == "VERTEX_COLOR":
                        n.layer_name = name

cd = bpy.data.cameras.new("cam"); cd.clip_end = 5000
cam = bpy.data.objects.new("cam", cd); sc.collection.objects.link(cam); sc.camera = cam
try:
    sc.render.engine = "BLENDER_EEVEE"
except TypeError:
    sc.render.engine = "BLENDER_EEVEE_NEXT"
sc.render.resolution_x, sc.render.resolution_y = 1280, 720
sc.view_settings.view_transform = "Standard"
w = bpy.data.worlds.new("w"); sc.world = w
for k, v in enumerate(VIEWS):
    loc, at, lens = v.split(":")
    loc = [float(x) for x in loc.split(",")]; at = [float(x) for x in at.split(",")]
    cd.lens = float(lens)
    cam.location = (loc[0], -loc[2], loc[1])
    cam.rotation_euler = (Vector((at[0], -at[2], at[1])) - cam.location).to_track_quat("-Z", "Y").to_euler()
    sc.render.filepath = OUT.replace(".png", f"_{k}.png")
    bpy.ops.render.render(write_still=True)
