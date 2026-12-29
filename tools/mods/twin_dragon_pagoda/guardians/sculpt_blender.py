# Clay to a model's skin, in Blender: thinned to the triangles the game can carry, and laid flat for a picture.
#   blender -b --python sculpt_blender.py -- SHAPES OUT.json [FOLDER]     (SHAPES: a module here, as
#                                                                          ikazuchi_shape, or one in FOLDER)
#   python sculpt_blender.py -- SHAPES OUT.json                   (a Python that has the bpy module does as well)
#
# The clay is cut into an even net (sculpt.py), Blender's Decimate takes the points a face can do without, and its
# unwrap lays every piece flat, cut where `seams` of the shapes says. Pieces marked as mirrored are made for the
# side +x alone and share their half of the picture with the other side.
import importlib
import json
import sys
from pathlib import Path

import bpy
import bmesh
import numpy as np

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
import sculpt       # noqa: E402

SHAPES, OUT, *FOLDERS = sys.argv[sys.argv.index("--") + 1:]
sys.path[:0] = FOLDERS
shapes = importlib.import_module(SHAPES)
PLACES = 4


def thinned(name):
    """An object of the piece's skin, with about as many triangles as it may have."""
    make, low, high, step, wanted, _ = shapes.PIECES[name]
    clay, half = make(), name in shapes.MIRRORED
    low = np.array(low, float)
    if half:
        low[0] = -3 * step
    points, faces = sculpt.net(clay, low, high, step)
    points = clay.onto(points, 3)
    mesh = bpy.data.meshes.new(name)
    mesh.from_pydata([tuple(p) for p in points], [], [tuple(int(i) for i in f) for f in faces])
    thing = bpy.data.objects.new(name, mesh)
    bpy.context.scene.collection.objects.link(thing)
    if half:                                    # cut at the middle, and the cut lies in it
        b = bmesh.new()
        b.from_mesh(mesh)
        bmesh.ops.bisect_plane(b, geom=[*b.verts, *b.edges, *b.faces], dist=1e-4, plane_co=(0, 0, 0),
                               plane_no=(-1, 0, 0), clear_outer=True)
        b.to_mesh(mesh)
        b.free()
    m = thing.modifiers.new("thin", "DECIMATE")
    m.ratio = min(1.0, wanted / sum(len(p.vertices) - 2 for p in mesh.polygons))
    m.use_collapse_triangulate = True
    made = bpy.data.meshes.new_from_object(thing.evaluated_get(bpy.context.evaluated_depsgraph_get()))
    thing.modifiers.clear()
    thing.data = made
    b = bmesh.new()
    b.from_mesh(made)
    b.faces.ensure_lookup_table()
    if half:
        edge = {v for e in b.edges if len(e.link_faces) == 1 for v in e.verts}
        for v in edge:
            v.co.x = 0.0 if abs(v.co.x) < step else v.co.x
    bmesh.ops.dissolve_degenerate(b, dist=1e-3, edges=b.edges)
    bmesh.ops.triangulate(b, faces=b.faces)
    b.faces.ensure_lookup_table()
    middles = np.array([f.calc_center_median()[:] for f in b.faces])
    ways = np.array([f.normal[:] for f in b.faces])
    label, angle = shapes.seams(name, middles, ways)      # a face's part of the skin, and where round it it is
    settle(b, label)
    for e in b.edges:
        if len(e.link_faces) == 2:
            i, j = (f.index for f in e.link_faces)
            e.seam = bool(label[i] != label[j] or abs(angle[i] - angle[j]) > np.pi)
    b.to_mesh(made)
    b.free()
    return thing


def settle(b, label, least=14):
    """A patch of few faces goes to the patch round it: a crumb of the picture is all edge."""
    for _ in range(4):
        seen, small = set(), []
        for f in b.faces:
            if f.index in seen:
                continue
            patch, wave = {f.index}, [f]
            while wave:
                for e in wave.pop().edges:
                    for g in e.link_faces:
                        if g.index not in patch and label[g.index] == label[f.index]:
                            patch.add(g.index)
                            wave.append(g)
            seen |= patch
            if len(patch) < least:
                small.append(patch)
        for patch in small:
            near = [label[g.index] for i in patch for e in b.faces[i].edges for g in e.link_faces
                    if g.index not in patch]
            if near:
                label[list(patch)] = max(sorted(set(near)), key=near.count)
        if not small:
            return


def flat(things):
    """Laid flat, each piece in a share of the picture that goes with its size and what it asks for."""
    for thing in things:
        thing.data.uv_layers.new(name="UVMap")
        thing.select_set(True)
    bpy.context.view_layer.objects.active = things[0]
    bpy.ops.object.mode_set(mode="EDIT")
    bpy.ops.mesh.select_all(action="SELECT")
    bpy.ops.uv.unwrap(method="ANGLE_BASED", margin=0.0)
    bpy.ops.uv.minimize_stretch(iterations=40)
    bpy.ops.uv.select_all(action="SELECT")
    bpy.ops.uv.average_islands_scale()
    bpy.ops.object.mode_set(mode="OBJECT")
    for thing in things:
        share = shapes.PIECES[thing.name][5]
        for loop in thing.data.uv_layers.active.data:
            loop.uv *= share
    bpy.ops.object.mode_set(mode="EDIT")
    bpy.ops.mesh.select_all(action="SELECT")
    bpy.ops.uv.select_all(action="SELECT")
    bpy.ops.uv.pack_islands(rotate=True, margin_method="FRACTION", margin=shapes.MARGIN)
    bpy.ops.object.mode_set(mode="OBJECT")


def main():
    for thing in list(bpy.data.objects):
        bpy.data.objects.remove(thing)
    things = [thinned(name) for name in shapes.PIECES]
    flat(things)
    out = {}
    for thing in things:
        mesh = thing.data
        uvs = mesh.uv_layers.active.data
        out[thing.name] = {
            "places": [[round(c, PLACES) for c in v.co] for v in mesh.vertices],
            "faces": [list(p.vertices) for p in mesh.polygons],
            "uvs": [[[round(c, 5) for c in uvs[k].uv] for k in p.loop_indices] for p in mesh.polygons]}
        print(f"sculpt: {thing.name}: {len(mesh.vertices)} points, {len(mesh.polygons)} triangles")
    with open(OUT, "w", encoding="utf-8", newline="\n") as f:
        json.dump(out, f, separators=(",", ":"))


main()
