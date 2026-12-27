"""Get an island's scene out of Blender for `models.py island`, which runs this inside it
(docs/modding/islands.md):

    blender -b scene.blend --python island_blend.py -- OUT.glb [--bake SAMPLES] [--detail UNITS] [--least LIGHT]
    python island_blend.py -- scene.blend OUT.glb [...]     (a Python with the bpy module)

It is room_blend.py's work, seen from a ship that goes round the island, above it and below: a
face whose back alone that sees is turned round, and one that it sees from both sides gets a
second face. The balls that the ship cannot get into are not drawn, and throw no shadow.
"""

import math
import os
import sys

import numpy as np

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import island_names  # noqa: E402
import room_blend  # noqa: E402

DETAIL = 16.0
AWAY, WAYS = (1.3, 2.5), 60     # how far off the ship is, in the island's own radii, and how many places at each


def role(ob):
    """What an object is to the builder: a solid thing and a landing are not drawn, nor is what hangs under them."""
    while ob is not None:
        if island_names.role_of(ob.name):
            return "touch"
        ob = ob.parent
    return "look"


def around():
    """WAYS directions, spread evenly over a ball."""
    turn = math.pi * (3.0 - math.sqrt(5.0))
    out = []
    for k in range(WAYS):
        up = 1.0 - (2.0 * k + 1.0) / WAYS
        flat = math.sqrt(1.0 - up * up)
        out.append((flat * math.cos(turn * k), flat * math.sin(turn * k), up))
    return np.array(out)


def views(looks, floors):
    """For each object, the places the ship sees it from: all round the island."""
    corners = [room_blend.read(ob.data.vertices, "co", 3) @ np.array(ob.matrix_world)[:3, :3].T
               + np.array(ob.matrix_world)[:3, 3] for ob in looks if len(ob.data.vertices)]
    if not corners:
        return [np.zeros((0, 3))] * len(looks)
    points = np.concatenate(corners)
    middle = (points.min(0) + points.max(0)) / 2
    radius = float(np.linalg.norm(points - middle, axis=1).max())
    return [np.concatenate([middle + around() * radius * away for away in AWAY])] * len(looks)


if __name__ == "__main__":
    room_blend.run(room_blend.arguments(), "island_blend.py", "an island's scene", DETAIL, role, views)
