"""Build an island for the world map: a glTF scene written as a model file (.mld) of the kind
the map's own cells are, with nothing of a disc file in it (`models.py island`,
docs/modding/islands.md). The mod's islands.lua says where on the map it stands.

The scene says what everything is by the objects' names:

  - `landing.<key>`: where the ship lands, for the function of that key of the map's script
    (`M04362` for 4362). An empty will do; it is not drawn.
  - `solid` (solid.001, `solid rock`, ...): a ball that the ship cannot get into. A mesh's
    bounds say how large; an empty shown as a sphere is as large as it is scaled, with its size
    left at 1. It is not drawn. A rock is some balls that fill it.
  - everything else is what one sees.

The scene's own middle is the point that islands.lua puts somewhere, and height 0 is the height
it gives. One unit is one of the game's, y is up, and Blender's +Y is the game's -z, as in a room
(room.py). On the world map that is the south, not the north: `turn = 180` turns an island round.
The disc's islands are 50 to some hundred units in radius, and the camera is 15 behind the ship.

A surface is its texture times its material's colour times its vertex colours, times the light
of the map, which the day and the night go through. What glows (a material with an emission) is
drawn as it is, by day and by night. The map draws each record of the file one way, so what is
lit, what glows, and what one sees through, are records of their own.
"""

import os
import re

import numpy as np

import gltf_export
import gltf_import
import mld_check
import mld_write
import ninja_write as nw
import room
from island_names import LANDING, NUMBERLESS, role_of

LOOK_KIND = "fldIsland"         # map_cell_follower_delayed: kept in its cell as the map wraps round
LANDING_KIND = "fldName"        # world_cell_marker_task: the label, and the A button
SOLID_KIND = "fldSolid"         # ours: island_tasks.c makes the volume, and hides the model
NAME = re.compile(r"[a-z0-9_]{1,27}")   # with .mld at most 31 characters, as islands.lua takes it
# Parameters (room.PARAMS): the fifth has a bit for "as it comes, not with what is sorted by distance"
# (map_cell_follower_delayed), and the sixth says how it is drawn.
FLAGS, AT_ONCE = 4, 0x10
IN_THE_LIGHT, AS_IT_IS = 0, 1
SMALLEST = 1.0                  # radius of a ball


class IslandError(room.RoomError):
    pass


class Scene:
    """What each node of a glTF scene is to the island."""

    def __init__(self, data):
        try:
            self.g = g = gltf_import.Glb(data)
        except ValueError as e:
            raise IslandError(str(e)) from None
        if g.j.get("skins"):
            raise IslandError("an island cannot hold a mesh with an armature")
        self.look = []              # (node, its place)
        self.landings = []          # (key, position, name)
        self.solids = []            # (middle, radius, name)
        self.notes = []
        scenes = g.j.get("scenes")
        roots = scenes[g.j.get("scene", 0)].get("nodes", []) if scenes else \
            [i for i in range(len(g.nodes)) if i not in g.parent]
        for i in roots:
            self._visit(i, np.identity(4))

    def _visit(self, i, above):
        node = self.g.nodes[i]
        name = node.get("name") or f"node{i}"
        world = above @ gltf_export.trs_matrix(*self.g.trs(i))
        self.notes += room.misplaced(self.g, node, name, dict(node.get("extras") or {}), {"detail"})
        role = role_of(name)
        if role == "landing":
            self._landing(int(LANDING.match(name)[1]), [float(v) for v in world[:3, 3]], name)
            return
        if role == "solid":
            self._solid(i, world, name)
            return
        if NUMBERLESS.match(name):
            self.notes.append(f"{name}: a landing has its number in its name, as landing.4362 has. This one "
                              + ("is drawn" if "mesh" in node else "is nothing"))
        if "mesh" in node:
            self.look.append((i, world))
        for child in node.get("children", []):
            self._visit(child, world)

    def _landing(self, key, position, name):
        if not 1 <= key <= 9999:
            raise IslandError(f"{name}: a landing's key is 1 to 9999, not {key}")
        if key in (k for k, _, _ in self.landings):
            raise IslandError(f"{name}: there is a landing {key} already")
        self.landings.append((key, position, name))

    def _solid(self, i, world, name):
        middle = world[:3, 3]
        if "mesh" in self.g.nodes[i]:
            points = [p for _, p, _, _, _, _ in room.mesh_triangles(self.g, i, world)]
            if not points:
                raise IslandError(f"{name}: it has no faces, so it is no ball")
            points = np.vstack(points)
            low, high = points.min(0), points.max(0)
            middle, size = (low + high) / 2, high - low
        else:
            size = 2 * np.linalg.norm(world[:3, :3], axis=0)
        radius = float(size.max()) / 2
        if radius < SMALLEST:
            raise IslandError(f"{name}: a ball of radius {radius:g} is too small to be in anybody's way")
        if float(size.min()) < 0.8 * float(size.max()):
            self.notes.append(f"{name}: it is no ball, {', '.join(f'{v:.0f}' for v in size)} units a side. The ship "
                              f"is kept out of the ball round it, of radius {radius:.0f}")
        self.solids.append(([float(v) for v in middle], radius, name))


def look_records(g, look, textures, report):
    """[(model, its pictures, parameters)]: what is lit and what glows, and of each what is solid and what
    one sees through."""
    out = []
    for glowing in (False, True):
        part = room.Look(g, textures, LOOK_KIND, not glowing)
        for node, matrix in look:
            part.add(node, matrix, glowing)
        there = part.layers()
        for layers in (there - {"clear"}, there & {"clear"}):
            names = []
            tree = part.tree(names, layers) if layers else None
            if tree is None:
                continue
            params = list(room.PARAMS)
            params[room.DRAW] = AS_IT_IS if glowing else IN_THE_LIGHT
            if layers == {"clear"}:
                params[room.DRAW] |= room.CLEAR
            else:
                params[FLAGS] = AT_ONCE
                params[room.DRAW] |= room.CUT if "cut" in layers else 0
            out.append((mld_write.Model(nw.njcm([tree]), nw.njtl([(n, 0) for n in names])), names, params))
            report["vertices"] += sum(node.count for node in tree.children)
        report["notes"] += part.notes
        for count in ("triangles", "strips"):
            report[count] += getattr(part, count)
    return out


def build(data, name, largest=room.MAX_TEXTURE):
    """(file bytes, report) of the island in a .glb. `name` is the file's name without its ending; the
    textures carry it."""
    scene = Scene(data)
    textures = room.Textures(scene.g, name, largest)
    report = {"name": name, "notes": scene.notes, "landings": scene.landings, "solids": scene.solids,
              "triangles": 0, "strips": 0, "vertices": 0}
    records = []
    taken = {key for key, _, _ in scene.landings}

    def put(kind, params, models, names=(), position=(0.0, 0.0, 0.0), key=None):
        if key is None:
            key = next(k for k in range(10000) if k not in taken)
            taken.add(key)
        records.append(mld_write.Record(kind, key, number=len(records), position=position, params=params,
                                        models=models, textures=names))

    looks = look_records(scene.g, scene.look, textures, report)
    if not looks:
        raise IslandError("the scene has nothing to draw")
    for model, names, params in looks:
        put(LOOK_KIND, params, [model], names)
    for key, position, _ in scene.landings:
        put(LANDING_KIND, room.PARAMS, [], (), position, key)
    for middle, radius, _ in scene.solids:
        ball = room.touch_box([-radius] * 3, [radius] * 3, "sphere")
        put(SOLID_KIND, room.PARAMS, [mld_write.Model(nw.njcm([ball]), nw.njtl([]))], (), middle)
    if not scene.landings:
        report["notes"].append("it has no landing: add an empty named landing.<key>, or nobody can go there")
    if not scene.solids:
        report["notes"].append("nothing of it is solid: the ship flies through it. Add balls named solid")

    points = np.vstack([p for node, m in scene.look for _, p, _, _, _, _ in room.mesh_triangles(scene.g, node, m)])
    report["bounds"] = points.min(0), points.max(0)
    out = mld_write.write(records, textures.entries)
    faults = mld_check.faults(out, touch=(SOLID_KIND,))
    if faults:
        raise IslandError("the game could not use the file this makes:\n" + mld_check.summary(faults))
    report["textures"] = [(n, len(image)) for n, image in textures.entries]
    report["notes"] += textures.notes
    report["notes"] += [f"{t}: {was[0]} by {was[1]} made {now[0]} by {now[1]}" for t, was, now in textures.resized]
    report["bytes"] = len(out)
    return out, report


def command_island(args):
    """`models.py island`."""
    name, ending = os.path.splitext(os.path.basename(args.output))
    if ending != ".mld" or not NAME.fullmatch(name):
        raise IslandError(f"{name}{ending}: an island's file is named with small letters, digits and _, 27 at the "
                          "most, and .mld")
    scene = room.scene_bytes(args.scene, args.blender, args.bake, args.detail, args.least, "island_blend.py")
    data, report = build(scene, name, args.texture_size)
    os.makedirs(os.path.dirname(args.output) or ".", exist_ok=True)
    with open(args.output, "wb") as f:
        f.write(data)
    low, high = report["bounds"]
    print(f"{name}: {report['triangles']} triangles in {report['strips']} strips, {report['vertices']} vertices, "
          f"{len(report['textures'])} textures ({sum(n for _, n in report['textures'])} bytes), "
          f"{report['bytes']} bytes")
    print("size: " + ", ".join(f"{axis} {a:.0f} to {b:.0f}" for axis, a, b in zip("xyz", low, high)))
    for key, place, _ in report["landings"]:
        print(f"landing: {key} at {place[0]:.0f}, {place[1]:.0f}, {place[2]:.0f}")
    for middle, radius, who in report["solids"]:
        print(f"solid: {who}, radius {radius:.0f} at {middle[0]:.0f}, {middle[1]:.0f}, {middle[2]:.0f}")
    for note in report["notes"]:
        print(f"note: {note}")
