"""Get a room's scene out of Blender for `models.py room`, which runs this inside it
(docs/modding/rooms.md):

    blender -b scene.blend --python room_blend.py -- OUT.glb [--bake SAMPLES] [--detail UNITS] [--least LIGHT]
    python room_blend.py -- scene.blend OUT.glb [...]       (a Python with the bpy module)

What is written is what a render of the scene draws, and Blender itself says what that is: a
render of it is begun, and nothing is painted. So copies are there, by whatever they are made,
modifiers are set as for renders, and what is switched off for renders is left out, on its own
or with its collection. The .blend is not saved.

The game draws only the front of a face, and Blender both sides. So what can be seen from
the floor on its back alone, as a wall that was drawn inside out, is turned round, and what
can be seen on both sides, as a banner, gets a second face that looks the other way. Of what
one sees through the game draws both sides itself.

With --bake, the light that the scene's lamps, its glowing materials and its world throw is
worked out by Cycles at every corner of what is drawn, and multiplied into the vertex
colours. The game's rooms have no other light. Edges longer than --detail are cut first, so
that the light has corners to change at, and what no lamp reaches gets --least, so that it
is dim and not black. A corner that lies inside something, as a wall's does where a post
stands before it, gets the light of the corners next to it that do not. A floor to walk on
and a box to touch throw no shadow. What the camera's rays pass by (Ray Visibility) throws its
own, and is not drawn.
"""

import argparse
import math
import os
import sys

import bpy
import numpy as np
from mathutils import Matrix, Vector        # there only once bpy is

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import room_materials  # noqa: E402
import room_names  # noqa: E402

SURFACES = {"MESH", "CURVE", "SURFACE", "FONT", "META"}
DETAIL = 8.0
LEAST = 0.02
LIGHT = "room light"        # the colour attribute the baked light goes out in
EYES = (10.0, 22.0)         # above the floor: about the player's head, and the camera that follows them
OFF_EDGE = 4.0              # how far that camera stays from the floor's edge (camera_kinds.c)
NEAR, FAR = 16, 32          # of those points, how many of the nearest and of the others look at a face
INWARD, LIFT, SAMPLE = 0.4, 0.04, 0.08      # where a corner's light is measured, in units
FEELERS = 16                # rays that ask whether a corner lies inside something
EXACT = 0.001               # how far a corner may be from its place, in units
BOX = np.array([(x, y, z) for x in (-1.0, 1.0) for y in (-1.0, 1.0) for z in (-1.0, 1.0)])


def role_of(ob):
    """What an object is to the room builder: look, walk, touch or start."""
    chain = []
    while ob is not None:
        chain.append(ob)
        ob = ob.parent
    found = "look"
    for ob in reversed(chain):
        part = room_names.part(ob.name, ob) or (None,)
        if part[0] == "thing":
            found = "touch" if part[1] == room_names.TOUCH_KIND else "look"
        elif part[0] == "walk":
            found = "walk"
    # Only what has no surface is the start: a mesh of that name is drawn as any other (room.py).
    return "start" if part[0] == "start" and ob.type not in SURFACES else found


def select(objects):
    for ob in bpy.context.view_layer.objects:
        ob.select_set(ob in objects)
    bpy.context.view_layer.objects.active = objects[0] if objects else None


# --- what a render draws -----------------------------------------------------------------------------

FILLER = 2 ** 31 - 1        # behind the numbers that say which copy one is
FACELESS = {"CURVES": ("hair", "curves"), "POINTCLOUD": ("a cloud of points", "points"),        # and where they are
            "VOLUME": ("a volume", None), "GREASEPENCIL": ("a drawing", None), "GPENCIL": ("a drawing", None)}
RAYS = ("camera", "diffuse", "glossy", "transmission", "volume_scatter", "shadow")


class Drawn:
    """A thing that a render draws: an object, or a copy of one."""

    def __init__(self, ob, place, mesh=None, by=None, way=()):
        self.ob = ob                # the object, or that of which it is a copy
        self.place = place
        self.mesh = mesh            # its faces, all modifiers applied
        self.by = by                # a copy's: the object it comes by, and which of its copies it is:
        self.way = way              # its own number, and then those of the copies it is part of
        self.holder = None          # the nearest one of those, or what it comes by
        self.above = None           # what it hangs under
        self.new = None             # the object that stands for it in the end

    def stands(self):
        """The place that `new` comes to have: under nothing it has no skew, for which a mesh makes up (fit)."""
        return self.place if self.above else Matrix.LocRotScale(*self.place.decompose())


def properties(given, taking):
    """Give an object or a mesh the custom properties of another."""
    for key, value in given.items():
        taking[key] = value.to_dict() if hasattr(value, "to_dict") else value


def listed(graph):
    """What a render engine is given to draw, and a word on what has no faces."""
    out, kept, told = [], {}, set()
    for each in graph.object_instances:
        ob, mesh = each.object, None
        if ob.type == "MESH" and each.show_self:
            materials = [slot.material and slot.material.original for slot in ob.material_slots]
            key = ob.data.as_pointer(), *(material and material.as_pointer() for material in materials)
            mesh = kept.get(key)
            if mesh is None:
                mesh = kept[key] = bpy.data.meshes.new_from_object(ob, depsgraph=graph)
                for k, material in enumerate(materials):        # an object may have others than its mesh
                    if k < len(mesh.materials):
                        mesh.materials[k] = material
                    else:
                        mesh.materials.append(material)
                properties(ob.original.data, mesh)      # where they do nothing, and room.py says so
        hairy = each.show_particles and any(
            modifier.type == "PARTICLE_SYSTEM" and modifier.show_render and
            modifier.particle_system.settings.render_type == "PATH" for modifier in ob.modifiers)
        what, where = FACELESS.get(ob.type, ("hair", None))
        if hairy or ob.type in FACELESS and each.show_self and (not where or len(getattr(ob.data, where))):
            told.add((ob.original.name, what))
        by, way = (each.parent.original, each.persistent_id) if each.is_instance else (None, ())
        out.append(Drawn(ob.original, each.matrix_world.copy(), mesh, by, tuple(n for n in way if n != FILLER)))
    for name, what in sorted(told):
        print(f"note: {name}: a render draws {what} there, which has no faces, so it is left out")
    return out


def all_drawn(layer):
    """What a render draws of the scene. Blender tells it to a render engine alone; what its windows
    show has settings of its own."""
    out, failed = [], []

    class Lister(bpy.types.RenderEngine):
        bl_idname, bl_label = "ROOM_BUILDER", "Room builder"

        def render(self, graph):
            try:
                out[:] = listed(graph)
            except Exception as error:      # which Blender would print, and go on
                failed.append(error)

    scene = bpy.context.scene
    eye = bpy.data.objects.new("eye", bpy.data.cameras.new("eye"))      # no render without a camera
    wanted = {"engine": Lister.bl_idname, "use_compositing": False, "use_sequencer": False, "use_border": False,
              "use_multiview": False}
    had, camera = {name: getattr(scene.render, name) for name in wanted if name != "engine"}, scene.camera
    engine = scene.render.engine
    bpy.utils.register_class(Lister)
    try:
        for name, value in wanted.items():
            setattr(scene.render, name, value)
        scene.collection.objects.link(eye)
        scene.camera = eye
        layer.use = True            # for renders
        bpy.ops.render.render(layer=layer.name)
    finally:
        for name, value in had.items():
            setattr(scene.render, name, value)
        scene.render.engine, scene.camera = engine, camera
        bpy.data.objects.remove(eye)
        bpy.utils.unregister_class(Lister)      # Blender 4.5 does not end with it there
    if failed:
        raise failed[0]
    return [each for each in out if each.ob != eye]


def moved(points, given, meant):
    """How far points are, at the most, from where they are meant to be: `given` is the place, as a
    matrix, that their object gets, and `meant` the one it belongs at."""
    off = np.array(given) - np.array(meant)
    return float(np.abs(points @ off[:3, :3].T + off[:3, 3]).max(initial=0.0))


def fit(ob, given, meant):
    """Have a mesh make up for what its object's place cannot hold: a shift, a turn and a stretch
    do not make every matrix. What is turned and then stretched is skewed."""
    if moved(read(ob.data.vertices, "co", 3), given, meant) > EXACT and \
            np.linalg.matrix_rank(np.array(given)[:3, :3]) == 3:
        if ob.data.users > 1:
            ob.data = ob.data.copy()
        ob.data.transform(given.inverted() @ meant)


def like(name, mesh, ob):
    """A mesh object that light treats as it does another."""
    new = bpy.data.objects.new(name, mesh)
    for ray in RAYS:
        setattr(new, f"visible_{ray}", getattr(ob, f"visible_{ray}"))
    return new


def other(ob):
    """Whether an object may have faces and is no mesh, as a curve, a text or, by its nodes, hair."""
    return ob.type != "MESH" and (ob.type in SURFACES or ob.type in FACELESS)


def copied(ob, nothing):
    """A second object like one of the scene, but a mesh in any case where it may have faces."""
    if other(ob):
        new = like(ob.name, nothing, ob)
        properties(ob, new)
    else:
        new = ob.copy()
    part = room_names.part(ob.name, ob) or (None,)
    if part[0] == "thing" and part[2] is not None and "key" not in ob:
        new["key"] = part[2]            # which its name says, and a copy gets another name
    new.hide_render = False
    return new


def hang(ob, parent, place, above=None):
    """Have an object stand at a place, whatever has held it: under a parent, which stands at `above`, or
    under nothing. An object's own place is a shift, a turn and a stretch, and what it keeps of its parent's
    is any matrix."""
    ob.constraints.clear()
    ob.animation_data_clear()
    ob.parent, ob.parent_type = parent, "OBJECT"
    ob.matrix_parent_inverse = above.inverted_safe() @ place if parent else Matrix()
    ob.matrix_basis = Matrix() if parent else place


def lost():
    """Say what the scene has of other files that is not there. Blender keeps an empty place for it."""
    gone = {}
    for each in (*bpy.data.collections, *bpy.data.objects, *bpy.data.meshes, *bpy.data.curves, *bpy.data.materials):
        if each.is_missing and each.library:
            gone.setdefault(each.library.filepath, []).append(each.name)
    for path, names in sorted(gone.items()):
        print(f"note: {path}: this file is not there, or without {room_materials.several(sorted(set(names)))}, which "
              "the scene has from it. That is left out")


def tidy(role):
    """Have the scene hold what a render draws and nothing else: every copy an object of its own, under
    the copy of what it hangs under, and every mesh with its modifiers applied. An object that a render
    leaves out stays as a place for what hangs under it, with an empty mesh."""
    layer, scene = bpy.context.view_layer, bpy.context.scene
    lost()
    # What is hidden or locked in Blender's windows is there all the same, and its matrix is worked out
    # only where it shows.
    for thing in (*bpy.data.collections, *bpy.data.objects):
        thing.hide_viewport = thing.hide_select = False
    branches = [layer.layer_collection]
    for branch in branches:         # the list grows on the way
        branch.hide_viewport = False
        branches += branch.children
    for ob in layer.objects:
        ob.hide_set(False)
    # A floor, a box to touch and an empty are never drawn, and count whether renders have them or not.
    here, shown = set(layer.objects), []        # and what is shown a collection for as long as that takes
    for ob in bpy.data.objects:
        if role(ob) != "look":
            within = ob.instance_collection.all_objects if ob.instance_type == "COLLECTION" and \
                ob.instance_collection else ()
            for each in (ob, *within):
                each.hide_render = False
            if ob in here and ob.name not in scene.collection.objects:      # its collection may be left out
                scene.collection.objects.link(ob)
                shown.append((scene.collection, ob))
        elif ob.type == "EMPTY" and ob.instance_type == "NONE":
            ob.hide_render = False
    for kit in {ob.instance_collection for ob in bpy.data.objects if ob.instance_type == "COLLECTION"} - {None}:
        there, rendered = set(), [kit]
        for branch in rendered:     # this one grows too
            there |= set(branch.objects)
            rendered += [child for child in branch.children if not child.hide_render]
        for ob in sorted(set(kit.all_objects) - there, key=lambda ob: ob.name):
            if role(ob) != "look" and (kit.library or kit.override_library):
                print(f"note: {ob.name}: it is left out, for its collection is switched off for renders, and "
                      f"{kit.name}, which that is part of, is of another file. Switch it on there")
            elif role(ob) != "look":
                kit.objects.link(ob)
                shown.append((kit, ob))
    layer.update()
    real, copies, lit = {ob: Drawn(ob, ob.matrix_world.copy()) for ob in layer.objects}, [], set()
    for each in all_drawn(layer):
        if each.by is None and each.ob in real:
            real[each.ob] = each
            lit.add(each.ob)
        else:
            copies.append(each)
    for collection, ob in shown:
        collection.objects.unlink(ob)
    for ob in real:
        if ob.type == "LIGHT" and ob not in lit:        # such as one that only its copies on corners show
            ob.hide_render = True

    nothing = bpy.data.meshes.new("left out")
    latest = {}                 # a copy's own copies come right behind it
    for each in copies:
        above = (latest.get((each.by, each.way[k:])) for k in range(1, len(each.way)))
        each.holder = holder = next((one for one in above if one), None) or real.get(each.by)
        if holder is None or holder.ob != each.ob:
            each.new = copied(each.ob, nothing)
            latest[each.by, each.way] = each
        elif other(holder.ob) and len(each.way) == len(holder.way) + 1:
            holder.mesh = each.mesh or holder.mesh      # the faces of a curve or a text come as a copy of it
        elif each.mesh:                     # and what nodes put on an object as copies in it
            each.new = like(f"copy in {holder.ob.name}", nothing, holder.ob)
            if "detail" in holder.ob:
                each.new["detail"] = holder.ob["detail"]
    copies = [each for each in copies if each.new]
    for each in copies:             # a ray has to get by what a copy comes by as well
        for ray in RAYS if each.by and (each.new.type != "LIGHT" or bpy.app.version >= (4, 5, 0)) else ():
            if not getattr(each.by, f"visible_{ray}"):
                setattr(each.new, f"visible_{ray}", False)
    for ob, each in real.items():
        each.new = copied(ob, nothing) if other(ob) else ob

    exact, siblings = {(each.by, each.way, each.ob): each for each in copies}, {}
    for each in copies:
        siblings.setdefault((each.by, each.way[1:], each.ob), []).append(each)
    news = bpy.data.collections.new("copies")       # outside the scene for now: there each one takes its time
    for each in copies:
        above, parent = each.holder, each.ob.parent
        if parent and not (above and above.ob == each.ob):
            beside = siblings.get((each.by, each.way[1:], parent), ())
            above = exact.get((each.by, each.way, parent)) or (beside[0] if len(beside) == 1 else above)
        each.above = above
        news.objects.link(each.new)
    for ob, each in real.items():
        each.above = real.get(ob.parent)
        if each.new != ob:
            news.objects.link(each.new)
            each.new.hide_render = ob.hide_render
    for each in (*copies, *real.values()):
        ob, above = each.ob, each.above
        if each.new != ob or (above and above.new) != ob.parent or ob.parent_type != "OBJECT" or ob.constraints or \
                above and moved(BOX, above.stands(), above.place) > EXACT:
            hang(each.new, above and above.new, each.place, above and above.stands())
    scene.collection.children.link(news)
    for each in (*real.values(), *copies):
        each.new.instance_type = "NONE"
        if each.new.type == "MESH":
            each.new.modifiers.clear()
            each.new.data = each.mesh or nothing
    names = {ob.name: each.new for ob, each in real.items() if each.new != ob}
    kept = {each.new for each in (*real.values(), *copies)}
    for ob in list(scene.objects):
        if ob not in kept:
            bpy.data.objects.remove(ob)
    for name, ob in names.items():
        ob.name = name
    layer.update()
    for each in (*real.values(), *copies):
        if each.mesh:
            fit(each.new, each.new.matrix_world, each.place)


# --- light -------------------------------------------------------------------------------------------


def part(bm):
    """Give a face corners of its own where it shares two edges or more with another, as a sheet does whose back
    is a second face on the same corners: Blender's subdivide_edges never comes back from some such pairs, and
    crashes on others."""
    import bmesh        # there only once bpy is

    kept, twins = set(), []
    for face in bm.faces:
        beside = [other for edge in face.edges for other in edge.link_faces if other in kept]
        if len(set(beside)) < len(beside):
            twins.append(face)
        else:
            kept.add(face)
    for face in twins:          # one by one, or two of them would stay together
        bmesh.ops.split(bm, geom=[face])


def cut(ob, longest):
    """Halve every edge that is longer than `longest` in the room until none is, if that is not 0. A face
    whose middle lies beside it, as a wall's in its doorway, is cut up in any case: Bodies looks from there."""
    import bmesh        # there only once bpy is

    me = ob.data
    world = np.array(ob.matrix_world)[:3, :3]
    bm = bmesh.new()
    bm.from_mesh(me)
    hollow = [f for f in bm.faces
              if len(f.verts) > 3 and not bmesh.geometry.intersect_face_point(f, f.calc_center_median())]
    if hollow:
        bmesh.ops.triangulate(bm, faces=hollow)
    if longest > 0:
        part(bm)
    for _ in range(12 if longest > 0 else 0):
        wide = [f for f in bm.faces if len(f.verts) > 4]
        if wide:
            bmesh.ops.triangulate(bm, faces=wide)
        edges = [e for e in bm.edges
                 if e.link_faces and np.linalg.norm(world @ np.array(e.verts[0].co - e.verts[1].co)) > longest]
        if not edges:
            break
        bmesh.ops.subdivide_edges(bm, edges=edges, cuts=1, use_grid_fill=True)
    bm.to_mesh(me)
    bm.free()
    me.update()


def read(collection, name, width, kind=np.float32):
    out = np.zeros(len(collection) * width, kind)
    collection.foreach_get(name, out)
    return out.reshape(-1, width) if width > 1 else out


def unit(v):
    return v / np.maximum(np.linalg.norm(v, axis=1, keepdims=True), 1e-12)


def eyes(looks, floors):
    """For each object, the points it is seen from: above every stretch of the floors the
    player can stand on, about 10 units apart, and as far from the edge as the camera keeps."""
    out, edges = [], {}
    for n, ob in enumerate(floors):
        world = np.array(ob.matrix_world)
        me = ob.data
        me.calc_loop_triangles()
        place = read(me.vertices, "co", 3) @ world[:3, :3].T + world[:3, 3]
        held = [m is None or room_names.floor_holds(m.name, m) for m in me.materials] or [True]
        for t, slot in zip(read(me.loop_triangles, "vertices", 3, np.int32),
                           read(me.loop_triangles, "material_index", 1, np.int32)):
            if not held[min(slot, len(held) - 1)]:
                continue
            a, b, c = place[t]
            normal = np.cross(b - a, c - a)
            if abs(normal[2]) <= 0.05 * np.linalg.norm(normal):     # upright, or without an area: no floor
                continue
            for i, j in ((0, 1), (1, 2), (2, 0)):
                edges.setdefault((n, *sorted((int(t[i]), int(t[j])))), []).append((place[t[i]], place[t[j]]))
            k = max(1, math.ceil(max(np.linalg.norm(b - a), np.linalg.norm(c - a), np.linalg.norm(c - b)) / 10.0))
            out += [a + (b - a) * (i + 1 / 3) / k + (c - a) * (j + 1 / 3) / k for i in range(k) for j in range(k - i)]
    if not out:
        return [np.zeros((0, 3))] * len(looks)
    out = np.array(out)
    out = out[np.unique(np.round(out / 5.0).astype(np.int64), axis=0, return_index=True)[1]]
    border = np.array([sides[0] for sides in edges.values() if len(sides) == 1]).reshape(-1, 2, 3)[:, :, :2]
    start, along = border[:, 0], border[:, 1] - border[:, 0]
    to = out[:, None, :2] - start
    t = np.clip((to * along).sum(2) / np.maximum((along ** 2).sum(1), 1e-12), 0.0, 1.0)
    inside = np.linalg.norm(to - t[:, :, None] * along, axis=2).min(1, initial=np.inf) >= OFF_EDGE
    if inside.any():
        out = out[inside]
    return [np.concatenate([out + (0.0, 0.0, height) for height in EYES])] * len(looks)


def pieces(faces):
    """The number of the piece each face belongs to: faces that share an edge and whose
    fronts are on the same side of it are one piece."""
    parent = list(range(len(faces)))

    def top(i):
        while parent[i] != i:
            parent[i] = parent[parent[i]]
            i = parent[i]
        return i

    edges = {}
    for i, face in enumerate(faces):
        for a, b in zip(face, face[1:] + face[:1]):
            edges[a, b] = i
    for (a, b), i in edges.items():
        if (b, a) in edges:
            parent[top(i)] = top(edges[b, a])
    return np.array([top(i) for i in range(len(faces))])


class Bodies:
    """Every face that is drawn, for rays to meet. `views` are the points each object is seen from."""

    def __init__(self, looks, views):
        from mathutils.bvhtree import BVHTree

        vertices, faces, middles, normals, areas, clear, air, seen_from = [], [], [], [], [], [], [], []
        for ob, places in zip(looks, views):
            me, world = ob.data, np.array(ob.matrix_world)
            base, count = len(vertices), len(me.polygons)
            vertices += (read(me.vertices, "co", 3) @ world[:3, :3].T + world[:3, 3]).tolist()
            faces += [[base + v for v in face.vertices] for face in me.polygons]
            middles.append(read(me.polygons, "center", 3) @ world[:3, :3].T + world[:3, 3])
            normals.append(unit(read(me.polygons, "normal", 3) @ np.linalg.inv(world[:3, :3])))
            areas.append(read(me.polygons, "area", 1))
            through = np.array([room_materials.see_through(m) for m in me.materials] or [False])
            clear.append(through[np.minimum(read(me.polygons, "material_index", 1, np.int32), len(through) - 1)])
            # Light in the air is in nobody's way: lamps shine through it, and light does not bounce off it.
            air.append(np.full(count, not ob.visible_shadow and not ob.visible_diffuse))
            seen_from += [places] * count
        middles, self.normals, areas = np.concatenate(middles), np.concatenate(normals), np.concatenate(areas)
        clear, solid = np.concatenate(clear), ~np.concatenate(air)
        self.numbers = np.flatnonzero(solid)            # of the tree's faces
        self.tree = BVHTree.FromPolygons(vertices, [faces[i] for i in self.numbers])
        front = np.array([self.seen(*face) for face in zip(middles, self.normals, seen_from)], bool)
        back = np.array([self.seen(*face) for face in zip(middles, -self.normals, seen_from)], bool)
        # A piece is turned round when more of its back alone than of its front can be seen.
        piece = pieces(faces)
        weight = areas * ((back & ~front) * 1.0 - front)
        self.turned = (np.bincount(piece, weight, len(faces))[piece] > 0) & solid & ~clear
        self.normals[self.turned] *= -1.0
        self.both = np.where(self.turned, front, back) & solid & ~clear

    def seen(self, middle, normal, places):
        """Whether one of the places sees this side of a face: of those before it the nearest
        are asked, and some of the others."""
        to = places - middle
        far = np.linalg.norm(to, axis=1)
        ahead = np.flatnonzero(to @ normal > 0.05 * far)
        ahead = ahead[np.argsort(far[ahead])]
        others = ahead[NEAR:]
        ahead = np.concatenate([ahead[:NEAR], others[np.arange(min(FAR, len(others))) * len(others) // FAR]
                                if len(others) > FAR else others])
        start = Vector(middle + normal * LIFT)
        return any(self.tree.ray_cast(start, Vector(to[k]), float(far[k]))[0] is None for k in ahead)

    def buried(self, points, normals):
        """Which points lie inside something, or behind it: a good part of the ways out of them
        meet the back of a face."""
        turn = math.pi * (3.0 - math.sqrt(5.0))
        up = 1.0 - (np.arange(FEELERS) + 0.5) / FEELERS
        ways = np.stack([np.sqrt(1 - up ** 2) * np.cos(turn * np.arange(FEELERS)),
                         np.sqrt(1 - up ** 2) * np.sin(turn * np.arange(FEELERS)), up], 1)
        aside = np.where(np.abs(normals[:, 2:]) < 0.9, [[0.0, 0.0, 1.0]], [[1.0, 0.0, 0.0]])
        across = unit(np.cross(aside, normals))
        other = np.cross(normals, across)
        out = np.zeros(len(points), bool)
        for i, point in enumerate(points):
            start, met = Vector(point), 0
            for way in ways @ np.stack([across[i], other[i], normals[i]]):
                face = self.tree.ray_cast(start, Vector(way))[2]
                if face is not None:
                    face = self.numbers[face]
                    met += not self.both[face] and float(way @ self.normals[face]) > 0.0
            out[i] = 4 * met >= FEELERS
        return out


def outsides(looks, views):
    """Turn round what was drawn inside out, and give what is seen on both sides a back."""
    import bmesh

    bodies = Bodies(looks, views)
    first, told = 0, ({}, {})
    for ob in looks:
        count = len(ob.data.polygons)
        turned, both = bodies.turned[first:first + count], bodies.both[first:first + count]
        first += count
        if not turned.any() and not both.any():
            continue
        bm = bmesh.new()
        bm.from_mesh(ob.data)
        bm.faces.ensure_lookup_table()
        twins = [bm.faces[int(i)] for i in np.flatnonzero(both)]
        bmesh.ops.reverse_faces(bm, faces=[bm.faces[int(i)] for i in np.flatnonzero(turned)])
        if twins:
            made = bmesh.ops.duplicate(bm, geom=twins)["geom"]
            bmesh.ops.reverse_faces(bm, faces=[f for f in made if isinstance(f, bmesh.types.BMFace)])
        bm.to_mesh(ob.data)
        bm.free()
        ob.data.update()
        for which, faces in zip((turned, both), told):
            if which.any():
                faces[ob.name] = int(which.sum())
    for faces, what in zip(told, ("faces turned round, whose back is what shows", "faces drawn on both sides")):
        if faces:
            print(f"sides: {what}: {room_materials.several(list(faces), list(faces.values()))}")
    return bodies


def corners_of(ob):
    """(place, normal, where to measure its light) of every face corner, in the room."""
    me = ob.data
    world = np.array(ob.matrix_world)
    vertex = read(me.loops, "vertex_index", 1, np.int32)
    start, total = read(me.polygons, "loop_start", 1, np.int32), read(me.polygons, "loop_total", 1, np.int32)
    place = (read(me.vertices, "co", 3) @ world[:3, :3].T + world[:3, 3])[vertex]
    normal = unit(read(me.corner_normals, "vector", 3) @ np.linalg.inv(world[:3, :3]))
    here = np.arange(len(vertex))
    first, count = np.repeat(start, total), np.repeat(total, total)
    after = place[first + (here - first + 1) % count] - place
    before = place[first + (here - first - 1) % count] - place
    inward = unit(unit(after) + unit(before))
    reach = np.minimum(np.linalg.norm(after, axis=1), np.linalg.norm(before, axis=1))
    return place, normal, place + inward * np.minimum(INWARD, 0.25 * reach)[:, None] + normal * LIFT


def shared(place, normal):
    """The number of the group each corner belongs to: corners at one spot that face the
    same way (within about 10 degrees) get one light, so that no seam shows between them."""
    spots = {}
    group = np.zeros(len(place), np.int64)
    ways = []
    for i, spot in enumerate(map(tuple, np.round(place / 0.02).astype(np.int64))):
        for g in spots.setdefault(spot, []):
            if float(ways[g] @ normal[i]) > 0.985:
                group[i] = g
                break
        else:
            group[i] = len(ways)
            spots[spot].append(len(ways))
            ways.append(normal[i])
    return group


def spread(light, known, group, faces, place):
    """One light for each group of corners: the mean of its known ones; and for a group with
    none, the mean of its neighbours in the same faces, the nearer the more, from the known
    ones inward."""
    count = np.bincount(group, known, int(group.max()) + 1)
    total = np.stack([np.bincount(group, light[:, k] * known, len(count)) for k in range(light.shape[1])], 1)
    out = total / np.maximum(count, 1)[:, None]
    have = count > 0
    where = np.zeros((len(count), 3))
    where[group] = place
    beside = {g: set() for g in np.flatnonzero(~have)}
    for first, size in faces:
        ring = group[first:first + size].tolist()
        for g in ring:
            if g in beside:
                beside[g].update(ring)
    while True:
        found = {}
        for g, around in beside.items():
            near = [n for n in around if have[n]]
            if near:
                weight = 1.0 / np.maximum(np.linalg.norm(where[near] - where[g], axis=1), 0.1)
                found[g] = weight @ out[near] / weight.sum()
        if not found:
            break
        for g, value in found.items():
            out[g], have[g] = value, True
            del beside[g]
    for g in beside:            # nothing next to it is known either
        out[g] = light[group == g].mean(0)
    return out


def measure(points, normals, samples):
    """The light that falls on each point (linear, 1 is white in full light): small white
    faces stand there, which no ray hits, and Cycles lights them."""
    aside = np.where(np.abs(normals[:, 2:]) < 0.9, [[0.0, 0.0, 1.0]], [[1.0, 0.0, 0.0]])
    across = unit(np.cross(aside, normals))
    up = np.cross(normals, across)
    vertices = np.empty((len(points), 3, 3), np.float32)
    for k in range(3):
        a = 2 * math.pi * k / 3
        vertices[:, k] = points + SAMPLE * (math.cos(a) * across + math.sin(a) * up)
    n = len(points)
    me = bpy.data.meshes.new("light samples")
    me.vertices.add(3 * n)
    me.vertices.foreach_set("co", vertices.ravel())
    me.loops.add(3 * n)
    me.loops.foreach_set("vertex_index", np.arange(3 * n, dtype=np.int32))
    me.polygons.add(n)
    me.polygons.foreach_set("loop_start", np.arange(0, 3 * n, 3, dtype=np.int32))
    me.update()
    white = bpy.data.materials.new("light samples")
    if not white.node_tree:
        white.use_nodes = True
    white.node_tree.nodes.clear()
    diffuse = white.node_tree.nodes.new("ShaderNodeBsdfDiffuse")
    diffuse.inputs["Color"].default_value = (1.0, 1.0, 1.0, 1.0)
    output = white.node_tree.nodes.new("ShaderNodeOutputMaterial")
    white.node_tree.links.new(diffuse.outputs[0], output.inputs["Surface"])
    me.materials.append(white)
    me.color_attributes.active_color = me.color_attributes.new("light", "FLOAT_COLOR", "CORNER")
    ob = bpy.data.objects.new("light samples", me)
    bpy.context.scene.collection.objects.link(ob)
    # The camera's rays are left: a bake sends none. Blender 5.2 leaves out what no ray at all
    # can see, and all would come out dark.
    for ray in ("diffuse", "glossy", "transmission", "volume_scatter", "shadow"):
        setattr(ob, f"visible_{ray}", False)

    scene = bpy.context.scene
    scene.render.engine = "CYCLES"
    scene.cycles.device = "CPU"
    scene.cycles.samples = samples
    scene.cycles.use_adaptive_sampling = False
    scene.cycles.seed = 0
    scene.cycles.use_animated_seed = False
    select([ob])
    bpy.ops.object.bake(type="DIFFUSE", pass_filter={"DIRECT", "INDIRECT"}, target="VERTEX_COLORS",
                        use_selected_to_active=False)
    light = read(me.color_attributes["light"].data, "color", 4)[:, :3].reshape(n, 3, 3).mean(1)
    bpy.data.objects.remove(ob)
    return light


def meshes(role, longest):
    """What is drawn, no edge longer than longest(object), if that is not 0; and the floors."""
    looks, floors, unclear = [], [], []
    for ob in bpy.context.view_layer.objects:
        if ob.type == "MESH" and role(ob) != "look":
            if role(ob) == "walk":
                floors.append(ob)
            ob.hide_render = True
        # One that is scaled flat has no normals in the room. It is left as it is, and room.py says so.
        elif ob.type == "MESH" and ob.visible_camera and len(ob.data.polygons) and \
                np.linalg.matrix_rank(np.array(ob.matrix_world)[:3, :3]) == 3:
            looks.append(ob)
    for ob in looks:
        if ob.data.users > 1:
            ob.data = ob.data.copy()
        most = longest(ob)
        try:
            most = float(most)          # which may be kept as text
        except (TypeError, ValueError):
            unclear.append(ob.name)
            most = 0.0
        cut(ob, most)
    if unclear:
        print(f"note: {room_materials.several(unclear)}: its `detail` is not one number, so its long edges stay as "
              "they are")
    bpy.context.view_layer.update()
    return looks, floors


def bake(looks, bodies, samples, least):
    """Multiply the light of the scene into the vertex colours of all that is drawn."""
    parts = [corners_of(ob) for ob in looks]
    place, normal, points = (np.concatenate([p[k] for p in parts]) for k in range(3))
    group = shared(place, normal)
    buried = bodies.buried(points, normal)
    sizes = np.concatenate([read(ob.data.polygons, "loop_total", 1, np.int32) for ob in looks])
    faces = np.stack([np.cumsum(sizes) - sizes, sizes], 1).tolist()
    choosy = [ob for ob in bpy.context.scene.objects if ob.light_linking.receiver_collection]
    for ob in choosy:           # which would leave out the faces that the light is measured on
        ob.light_linking.receiver_collection = None
    if choosy:
        print(f"note: {room_materials.several([ob.name for ob in choosy])}: Light Linking says what it lights, which "
              "the bake cannot go by. It lights everything")
    mean = spread(measure(points, normal, samples), ~buried, group, faces, place)[group]
    mean = mean * 2.0 ** bpy.context.scene.view_settings.exposure + least

    at = 0
    for ob in looks:
        me = ob.data
        n = len(me.loops)
        colour = np.ones((n, 4), np.float32)
        painted = me.color_attributes.active_color
        if painted is not None:
            values = read(painted.data, "color", 4)
            colour = values[read(me.loops, "vertex_index", 1, np.int32)] if painted.domain == "POINT" else values
        lit = np.clip(mean[at:at + n], 0.0, 1.0).astype(np.float32)
        glowing = np.array([room_materials.glows(m) for m in me.materials] or [False])
        slot = np.minimum(read(me.polygons, "material_index", 1, np.int32), len(glowing) - 1)
        lit[np.repeat(glowing[slot], read(me.polygons, "loop_total", 1, np.int32))] = 1.0
        colour = np.hstack([colour[:, :3] * lit, colour[:, 3:]]).astype(np.float32)
        names = room_materials.paints(me) or [LIGHT]
        while me.color_attributes:              # one that is taken away moves the others
            me.color_attributes.remove(me.color_attributes[0])
        # Before Blender 5.2 a face gets none, unless they have the name that its material asks for.
        for name in names:
            me.color_attributes.new(name, "FLOAT_COLOR", "CORNER").data.foreach_set("color", colour.ravel())
        me.color_attributes.active_color_index = me.color_attributes.render_color_index = 0
        at += n
    mean = np.minimum(mean, 1.0)
    dark = float((mean.max(1) < 0.01 + least).mean())
    print(f"baked: {len(place)} corners of {len(looks)} objects, {samples} samples each, "
          f"light {mean.mean():.2f} of white on average, {dark:.0%} of it in the dark, "
          f"{int(buried.sum())} corners inside something")


# --- the file ----------------------------------------------------------------------------------------


def settle(role):
    """Have everything come out of the file where it stands. In there, an object that hangs under
    another has a shift, a turn and a stretch, and under one that is stretched it may need more."""
    layer = bpy.context.view_layer
    layer.update()
    meant = {ob: ob.matrix_world.copy() for ob in layer.objects}

    def over(ob):
        """What an object hangs under in the file, where no lamp is."""
        above = ob.parent
        while above and above.type == "LIGHT":
            above = above.parent
        return above

    def written(ob):
        """The place that an object has in the file (io_scene_gltf2, exp/nodes.py)."""
        above = over(ob)
        place = (above.matrix_world.inverted_safe() if above else Matrix()) @ ob.matrix_world
        return (written(above) if above else Matrix()) @ Matrix.LocRotScale(*place.decompose())

    # Faces make up for it. What counts by its own place, such as the middle that it turns round, does not
    # hang there then, and what hangs under it stays where it is.
    parents = {over(ob) for ob in meant}
    counts = [ob for ob in meant if (room_names.part(ob.name, ob) or (None,))[0] in ("thing", "start") or "turn" in ob
              or "bob" in ob or ob.type == "CAMERA" or ob.type == "EMPTY" and ob not in parents]
    while True:
        off = [ob for ob in counts if ob.parent and moved(BOX, written(ob), meant[ob]) > EXACT]
        if not off:
            break
        for ob in off:
            hang(ob, None, meant[ob])
        layer.update()
    for ob, place in meant.items():
        if ob.type == "MESH" and role(ob) == "look" and not ob.visible_camera:
            ob.data = bpy.data.meshes.new("left out")       # it has thrown its shadow
        elif ob.type == "MESH":
            fit(ob, written(ob), place)


def export(path):
    wanted = {
        "filepath": path, "export_format": "GLB", "export_extras": True, "export_yup": True, "export_apply": True,
        "export_normals": True, "export_texcoords": True, "export_materials": "EXPORT", "export_cameras": True,
        "export_lights": False, "export_animations": False, "export_skins": False, "export_morph": False,
        "export_image_format": "AUTO", "export_vertex_color": "ACTIVE", "export_all_vertex_colors": False,
        "export_active_vertex_color_when_no_material": True, "use_active_scene": True,
        "export_current_frame": True,       # not the first one, which the rest was not made at
    }
    known = bpy.ops.export_scene.gltf.get_rna_type().properties.keys()      # they differ by version
    bpy.ops.export_scene.gltf(**{k: v for k, v in wanted.items() if k in known})


def run(argv, name, what, detail, role, views, coarse=lambda ob: False):
    """The whole work of a script named `name`. `role(object)` tells what an object is to the
    builder, `views(looks, floors)` gives the points each is seen from, and what is `coarse`
    keeps its long edges."""
    parser = argparse.ArgumentParser(prog=name, description=f"Export {what} from Blender.")
    parser.add_argument("files", nargs="+", metavar="[scene.blend] OUT.glb")
    parser.add_argument("--bake", type=int, metavar="SAMPLES", help="work out the scene's light at every corner")
    parser.add_argument("--detail", type=float, default=detail, metavar="UNITS",
                        help=f"with --bake, the longest edge a drawn face keeps (default {detail:g}, 0 for any)")
    parser.add_argument("--least", type=float, default=LEAST, metavar="LIGHT",
                        help="with --bake, the light that the darkest corner gets, 1 being white "
                             f"(default {LEAST:g})")
    args = parser.parse_args(argv)
    if bpy.app.version < room_names.BLENDER:
        sys.exit("this needs Blender {}.{} or newer, and this one is {}".format(*room_names.BLENDER,
                                                                                bpy.app.version_string))
    if len(args.files) > 2:
        parser.error("give one scene and one file to write")
    if len(args.files) == 2:
        bpy.ops.wm.open_mainfile(filepath=os.path.abspath(args.files[0]))
    if bpy.context.mode != "OBJECT":
        bpy.ops.object.mode_set(mode="OBJECT")
    tidy(role)
    looks, floors = meshes(role, lambda ob: ob.get("detail", args.detail) if args.bake and not coarse(ob) else 0.0)
    room_materials.settle(looks)
    if looks:
        bodies = outsides(looks, views(looks, floors))
        if args.bake:
            bake(looks, bodies, args.bake, args.least)
    settle(role)
    room_materials.lend()
    export(os.path.abspath(args.files[-1]))


def arguments():
    return sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else sys.argv[1:]


if __name__ == "__main__":
    run(arguments(), "room_blend.py", "a room's scene", DETAIL, role_of, eyes)
