"""Get a battle stage's scene out of Blender for `models.py stage`, which runs this inside it
(docs/modding/stages.md):

    blender -b scene.blend --python stage_blend.py -- OUT.glb [--bake SAMPLES] [--detail UNITS] [--least LIGHT]
    python stage_blend.py -- scene.blend OUT.glb [...]      (a Python with the bpy module)

It is room_blend.py's work, seen from the places a battle's camera goes to: a face whose back
alone those see is turned round, one that they see from both sides gets a second face, and with
--bake the light of the scene's lamps goes into the vertex colours. A piece that steps aside for
the camera counts as seen only from before it. What is `sky` keeps its long edges, for it is
large and far away.
"""

import math
import os
import sys

import numpy as np

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import room_blend  # noqa: E402
import stage_names  # noqa: E402

DETAIL = 16.0
OUTWARD = {"east": (0, 1.0), "west": (0, -1.0), "south": (1, -1.0), "north": (1, 1.0), "top": (2, 1.0)}   # axis, sign


def role(ob):
    while ob is not None:
        if stage_names.BLOCKED.match(ob.name):
            return "blocked"
        ob = ob.parent
    return "look"


def piece_of(ob):
    return stage_names.piece_of(ob.name, ob, piece_of(ob.parent) if ob.parent else stage_names.COURT)


def said(what):
    """{piece: the value of a property} of the pieces that have it."""
    import bpy

    return {piece_of(ob): ob[what] for ob in bpy.context.view_layer.objects if what in ob}


def views(looks, floors):
    """For each object, the places the battle's camera sees it from."""
    places = np.array([(x, -z, up) for x, up, z in stage_names.places()])
    sides = {piece: OUTWARD[side] for piece, side in said("side").items()
             if isinstance(side, str) and side in OUTWARD}
    planes, found = {piece: stage_names.number(plane) for piece, plane in said("plane").items()}, {}
    planes = {piece: plane for piece, plane in planes.items() if plane is not None}
    for ob in looks:            # where a wall stands: at its innermost point, if it does not say
        piece = piece_of(ob)
        if piece in sides and piece not in planes and len(ob.data.vertices):
            axis, sign = sides[piece]
            world = np.array(ob.matrix_world)
            points = room_blend.read(ob.data.vertices, "co", 3) @ world[:3, :3].T + world[:3, 3]
            found[piece] = min(found.get(piece, math.inf), float((points[:, axis] * sign).min()))
    planes.update(found)
    out = []
    for ob in looks:
        piece = piece_of(ob)
        axis, sign = sides.get(piece, (0, 0.0))
        out.append(places[places[:, axis] * sign <= planes.get(piece, 0.0)] if piece in sides else places)
    return out


def far_off(ob):
    return bool(stage_names.number(said("sky").get(piece_of(ob))))


def lamps():
    """Lamps that look as if they were to light the fighters: none is in the .glb for stage.py to tell of."""
    import bpy

    for ob in bpy.context.view_layer.objects:
        if ob.type == "LIGHT" and stage_names.LIGHT.match(ob.name) and ("ambient" in ob or "colour" in ob):
            print(f"note: {ob.name}: {stage_names.A_LAMP}")


if __name__ == "__main__":
    room_blend.run(room_blend.arguments(), "stage_blend.py", "a battle stage's scene", DETAIL, role, views, far_off)
    lamps()
