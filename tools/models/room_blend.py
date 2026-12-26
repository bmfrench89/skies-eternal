"""Get a room's scene out of Blender for `models.py room`, which runs this inside it
(docs/modding/rooms.md):

    blender -b scene.blend --python room_blend.py -- OUT.glb [--bake SAMPLES] [--detail UNITS] [--least LIGHT]
    python room_blend.py -- scene.blend OUT.glb [...]       (a Python with the bpy module)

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
and a box to touch throw no shadow.

Drawn objects switched off for renders are left out, and so are those of a collection whose
checkbox is off. The .blend is not saved.
"""

import argparse
import math
import os
import sys

import bpy
import numpy as np

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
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


def make_real(ob):
    """Have the copies that Geometry Nodes put into an object be faces of it."""
    group = bpy.data.node_groups.get("make copies real")
    if group is None:
        group = bpy.data.node_groups.new("make copies real", "GeometryNodeTree")
        for way in ("INPUT", "OUTPUT"):
            group.interface.new_socket("Geometry", in_out=way, socket_type="NodeSocketGeometry")
        first, middle, last = (group.nodes.new(kind) for kind in (
            "NodeGroupInput", "GeometryNodeRealizeInstances", "NodeGroupOutput"))
        group.links.new(first.outputs[0], middle.inputs[0])
        group.links.new(middle.outputs[0], last.inputs[0])
    ob.modifiers.new("make copies real", "NODES").node_group = group


def scatters(ob):
    """Whether Blender draws copies of other objects here: a collection's, or one at each of the
    object's vertices, faces or particles."""
    return ob.instance_type != "NONE" or any(
        system.settings.render_type in ("OBJECT", "COLLECTION") for system in ob.particle_systems)


def tidy(role):
    """Leave only what the scene is made of: the copies that Blender draws as objects of their
    own, nothing of a switched off collection, and an empty mesh for what renders leave out."""
    layer = bpy.context.view_layer
    # What is hidden or locked in Blender's windows is there all the same, and Blender's own commands
    # pass it by.
    for thing in (*bpy.data.collections, *bpy.data.objects):
        thing.hide_viewport = thing.hide_select = False
    branches = [layer.layer_collection]
    for branch in branches:         # the list grows on the way
        branch.hide_viewport = False
        branches += branch.children
    for ob in layer.objects:
        ob.hide_set(False)
    for ob in layer.objects:
        if any(modifier.type == "NODES" for modifier in ob.modifiers):
            make_real(ob)
    while True:
        instances = [ob for ob in layer.objects if scatters(ob)]
        if not instances:
            break
        # Blender does not draw what it copies to vertices or faces where that itself stands.
        first = [child for ob in instances if ob.instance_type in ("VERTS", "FACES") for child in ob.children]
        select([ob for ob in instances if not ob.hide_render or role(ob) != "look"])
        bpy.ops.object.duplicates_make_real(use_base_parent=True, use_hierarchy=True)
        for ob in instances:
            if ob.type != "EMPTY" and not ob.show_instancer_for_render:
                ob.hide_render = True
            ob.instance_type = "NONE"
            for modifier in [m for m in ob.modifiers if m.type == "PARTICLE_SYSTEM"]:
                ob.modifiers.remove(modifier)
        for ob in first:
            ob.hide_render = True
    for ob in list(bpy.context.scene.objects):      # last, for a switched off collection may have instances
        if ob.name not in layer.objects:
            bpy.data.objects.remove(ob)
    for ob in list(layer.objects):
        if ob.type in SURFACES and ob.hide_render and role(ob) == "look":
            if ob.type == "MESH":
                ob.modifiers.clear()
                ob.data = bpy.data.meshes.new("left out")
            else:
                bpy.data.objects.remove(ob)


# --- what the file cannot hold ------------------------------------------------------------------------

SHADERS = {"BSDF_PRINCIPLED": "Base Color", "EMISSION": "Color"}        # and the input a surface's colour is
AMONG = {"MIX_SHADER", "ADD_SHADER", "BSDF_TRANSPARENT", "LIGHT_PATH"}  # what may stand round one of them
COLOURS = {"TEX_IMAGE", "VERTEX_COLOR", "ATTRIBUTE", "RGB", "VALUE"}


def behind(socket, groups, ends):
    """Every (node, the groups it is in, the output that is used) that an input's value comes
    through, the nearest first. It does not go on behind a node whose type is one of `ends`."""
    out, queue = [], [(socket, groups)]
    for socket, groups in queue:        # the list grows on the way
        for link in socket.links:
            node, used = link.from_node, link.from_socket
            if node.type == "GROUP" and node.node_tree:
                queue += [(i, (*groups, node)) for end in node.node_tree.nodes if end.type == "GROUP_OUTPUT"
                          for i in end.inputs if end.is_active_output and i.identifier == used.identifier]
            elif node.type == "GROUP_INPUT" and groups:
                queue += [(i, groups[:-1]) for i in groups[-1].inputs if i.identifier == used.identifier]
            elif node.type == "REROUTE":
                queue.append((node.inputs[0], groups))
            elif all(node != n for n, _, _ in out):
                out.append((node, groups, used))
                queue += [(i, groups) for i in node.inputs if node.type not in ends]
    return out


def multiplies(node):
    return node.type == "MIX" and node.data_type == "RGBA" and node.blend_type == "MULTIPLY" and \
        not node.inputs[0].is_linked and node.inputs[0].default_value == 1.0


def lost(material):
    """What Blender shows of a material and a .glb does not hold, in words. Its exporter says nothing."""
    ends = [node for node in material.node_tree.nodes if node.type == "OUTPUT_MATERIAL" and node.is_active_output]
    if not ends or not ends[0].inputs["Surface"].is_linked:
        return ["it has no surface, and comes out white"]
    surface = behind(ends[0].inputs["Surface"], (), {*SHADERS, *COLOURS})
    shaders = [(node, groups) for node, groups, _ in surface if node.type in SHADERS]
    others = sorted({node.bl_label for node, _, _ in surface if node.type not in {*SHADERS, *AMONG}
                     and any(out.type == "SHADER" for out in node.outputs)})
    if others and not shaders:
        return [f"its surface is a {' and a '.join(others)}, and comes out white. Give it a Principled BSDF"]
    if len({node.type for node, _ in shaders}) < len(shaders):
        return ["it mixes surfaces, and only one of them comes out"]
    # What gives light shows the light it gives (room.py), and a colour may be a surface by itself.
    colour, inside = ends[0].inputs["Surface"], ()
    for shader, groups in sorted(shaders, key=lambda each: each[0].type == "EMISSION"):
        given = shader.type == "BSDF_PRINCIPLED" and glows(material)
        colour, inside = shader.inputs["Emission Color" if given else SHADERS[shader.type]], groups
    colours = behind(colour, inside, {"TEX_IMAGE"})
    pictures = [(node, groups) for node, groups, _ in colours if node.type == "TEX_IMAGE"]
    out = []
    for node, _ in pictures:
        if node.image is None:
            out.append("its Image Texture has no picture, and it comes out white")
        elif not node.image.size[0]:
            out.append(f"its picture {node.image.name} is not at {node.image.filepath or 'its place'}, and it comes "
                       "out white")
    odd = sorted({node.bl_label for node, _, _ in colours if node.type not in COLOURS and not multiplies(node)})
    if odd or len(pictures) > 1:
        out.append(f"its colour is worked out with {', '.join(odd) or 'several pictures'}, and "
                   + ("one bare picture comes out" if pictures else "it comes out white")
                   + ". Bake what it shows to a picture first")
    for node, groups in pictures[:1]:
        by = {n.bl_label if n.type != "TEX_COORD" else f"{used.name} coordinates"
              for n, _, used in behind(node.inputs["Vector"], groups, ()) if not lies_by_a_map(n, used)}
        by |= {f"{node.projection.lower()} projection"} if node.projection != "FLAT" else set()
        if by:
            out.append(f"its picture is laid with {', '.join(sorted(by))}, and comes out laid by the UV map alone")
    return out


def lies_by_a_map(node, used):
    """Whether the exporter passes on what a node says of where a picture lies."""
    if node.type == "MAPPING":
        x, y, z = node.inputs["Rotation"].default_value
        wide, high, _ = node.inputs["Scale"].default_value
        return node.vector_type != "NORMAL" and not x and not y and \
            not any(i.is_linked for i in node.inputs if i.name != "Vector") and \
            (node.vector_type != "TEXTURE" or not z or abs(wide - high) < 1e-5)
    return node.type == "UVMAP" or node.type == "TEX_COORD" and used.name == "UV"


def tell_what_is_lost(looks):
    told = {}
    for ob in looks:
        slots = [slot.material for slot in ob.material_slots]
        for k in np.unique(read(ob.data.polygons, "material_index", 1, np.int32)):
            material = slots[min(k, len(slots) - 1)] if slots else None
            if material is not None and material.node_tree:
                told.setdefault(material.name, material)
    for name in sorted(told):
        for what in lost(told[name]):
            print(f"note: material {name}: {what}")


# --- light -------------------------------------------------------------------------------------------


def cut_long_edges(ob, longest):
    """Halve every edge that is longer than `longest` in the room until none is."""
    import bmesh        # there only once bpy is

    me = ob.data
    world = np.array(ob.matrix_world)[:3, :3]
    bm = bmesh.new()
    bm.from_mesh(me)
    for _ in range(12):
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
        me = ob.evaluated_get(bpy.context.evaluated_depsgraph_get()).to_mesh()
        me.calc_loop_triangles()
        place = read(me.vertices, "co", 3) @ world[:3, :3].T + world[:3, 3]
        held = [m is None or room_names.floor_holds(m.name, m) for m in me.materials] or [True]
        for t, slot in zip(read(me.loop_triangles, "vertices", 3, np.int32),
                           read(me.loop_triangles, "material_index", 1, np.int32)):
            if not held[min(slot, len(held) - 1)]:
                continue
            a, b, c = place[t]
            for i, j in ((0, 1), (1, 2), (2, 0)):
                edges.setdefault((n, *sorted((int(t[i]), int(t[j])))), []).append((place[t[i]], place[t[j]]))
            k = max(1, math.ceil(max(np.linalg.norm(b - a), np.linalg.norm(c - a), np.linalg.norm(c - b)) / 10.0))
            out += [a + (b - a) * (i + 1 / 3) / k + (c - a) * (j + 1 / 3) / k for i in range(k) for j in range(k - i)]
    if not out:
        return [np.zeros((0, 3))] * len(looks)
    out = np.array(out)
    out = out[np.unique(np.round(out / 5.0).astype(np.int64), axis=0, return_index=True)[1]]
    border = np.array([sides[0] for sides in edges.values() if len(sides) == 1])[:, :, :2]
    start, along = border[:, 0], border[:, 1] - border[:, 0]
    to = out[:, None, :2] - start
    t = np.clip((to * along).sum(2) / np.maximum((along ** 2).sum(1), 1e-12), 0.0, 1.0)
    inside = np.linalg.norm(to - t[:, :, None] * along, axis=2).min(1) >= OFF_EDGE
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


def see_through(material):
    """Whether what lies behind a material shows, so that the game draws both its sides."""
    if material is None:
        return False
    if material.get("effect_blend"):
        return material["effect_blend"] != "opaque"
    for node in material.node_tree.nodes if material.node_tree else ():
        if node.type == "BSDF_PRINCIPLED":
            alpha = node.inputs["Alpha"]
            if alpha.is_linked:
                return alpha.links[0].from_node.type != "MATH"      # a sum there is a hard edge: a cut-out
            return alpha.default_value < 1.0
    return False


class Bodies:
    """Every face that is drawn, for rays to meet. `views` are the points each object is seen from."""

    def __init__(self, looks, views):
        from mathutils import Vector
        from mathutils.bvhtree import BVHTree

        self.vector = Vector
        vertices, faces, middles, normals, areas, clear, air, seen_from = [], [], [], [], [], [], [], []
        for ob, places in zip(looks, views):
            me, world = ob.data, np.array(ob.matrix_world)
            base, count = len(vertices), len(me.polygons)
            vertices += (read(me.vertices, "co", 3) @ world[:3, :3].T + world[:3, 3]).tolist()
            faces += [[base + v for v in face.vertices] for face in me.polygons]
            middles.append(read(me.polygons, "center", 3) @ world[:3, :3].T + world[:3, 3])
            normals.append(unit(read(me.polygons, "normal", 3) @ np.linalg.inv(world[:3, :3])))
            areas.append(read(me.polygons, "area", 1))
            through = np.array([see_through(m) for m in me.materials] or [False])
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
        start = self.vector(middle + normal * LIFT)
        return any(self.tree.ray_cast(start, self.vector(to[k]), float(far[k]))[0] is None for k in ahead)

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
            start, met = self.vector(point), 0
            for way in ways @ np.stack([across[i], other[i], normals[i]]):
                face = self.tree.ray_cast(start, self.vector(way))[2]
                if face is not None:
                    face = self.numbers[face]
                    met += not self.both[face] and float(way @ self.normals[face]) > 0.0
            out[i] = 4 * met >= FEELERS
        return out


def outsides(looks, views):
    """Turn round what was drawn inside out, and give what is seen on both sides a back."""
    import bmesh

    bodies = Bodies(looks, views)
    first, told = 0, ([], [])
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
        for which, names in zip((turned, both), told):
            if which.any():
                names.append(f"{ob.name} ({int(which.sum())})")
    for names, what in zip(told, ("faces turned round, whose back is what shows", "faces drawn on both sides")):
        if names:
            print(f"sides: {what}: {', '.join(names)}")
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
    bpy.ops.object.bake(type="DIFFUSE", pass_filter={"DIRECT", "INDIRECT"}, target="VERTEX_COLORS")
    light = read(me.color_attributes["light"].data, "color", 4)[:, :3].reshape(n, 3, 3).mean(1)
    bpy.data.objects.remove(ob)
    return light


def glows(material):
    """Whether a material gives light of its own: it is drawn at its full colour."""
    if material is None or not material.node_tree:
        return False
    for node in material.node_tree.nodes:
        if node.type == "EMISSION":
            colour, strength = node.inputs["Color"], node.inputs["Strength"]
        elif node.type == "BSDF_PRINCIPLED":
            colour, strength = node.inputs["Emission Color"], node.inputs["Emission Strength"]
        else:
            continue
        if (strength.is_linked or strength.default_value > 0) and \
                (colour.is_linked or max(colour.default_value[:3]) > 0):
            return True
    return False


def meshes(role, longest):
    """What is drawn, each object a mesh of its own with its modifiers applied and no edge
    longer than longest(object), if that is not 0; and the floors."""
    layer = bpy.context.view_layer
    looks, floors = [], []
    for ob in list(layer.objects):
        if ob.type in SURFACES and role(ob) == "look" and not ob.hide_render:
            if ob.data.users > 1:
                ob.data = ob.data.copy()
            looks.append(ob)
        elif ob.type in SURFACES:
            if role(ob) == "walk":
                floors.append(ob)
            ob.hide_render = True
    if looks:
        select(looks)
        bpy.ops.object.convert(target="MESH")
    # One that is scaled flat has no normals in the room. It is left as it is, and room.py says so.
    looks = [ob for ob in layer.objects if ob.select_get() and ob.type == "MESH" and len(ob.data.polygons)
             and np.linalg.matrix_rank(np.array(ob.matrix_world)[:3, :3]) == 3]
    for ob in looks:
        most = longest(ob)
        try:
            most = float(most)          # which may be kept as text
        except (TypeError, ValueError):
            print(f"note: {ob.name}: its `detail` is not one number, so its long edges stay as they are")
            most = 0.0
        if most > 0:
            cut_long_edges(ob, most)
    layer.update()
    return looks, floors


def bake(looks, bodies, samples, least):
    """Multiply the light of the scene into the vertex colours of all that is drawn."""
    parts = [corners_of(ob) for ob in looks]
    place, normal, points = (np.concatenate([p[k] for p in parts]) for k in range(3))
    group = shared(place, normal)
    buried = bodies.buried(points, normal)
    sizes = np.concatenate([read(ob.data.polygons, "loop_total", 1, np.int32) for ob in looks])
    faces = np.stack([np.cumsum(sizes) - sizes, sizes], 1).tolist()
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
        glowing = np.array([glows(m) for m in me.materials] or [False])
        slot = np.minimum(read(me.polygons, "material_index", 1, np.int32), len(glowing) - 1)
        lit[np.repeat(glowing[slot], read(me.polygons, "loop_total", 1, np.int32))] = 1.0
        colour = np.hstack([colour[:, :3] * lit, colour[:, 3:]]).astype(np.float32)
        while me.color_attributes:              # one that is taken away moves the others
            me.color_attributes.remove(me.color_attributes[0])
        attribute = me.color_attributes.new(LIGHT, "FLOAT_COLOR", "CORNER")
        attribute.data.foreach_set("color", colour.ravel())
        me.color_attributes.active_color = attribute
        me.color_attributes.render_color_index = 0
        at += n
    mean = np.minimum(mean, 1.0)
    dark = float((mean.max(1) < 0.01 + least).mean())
    print(f"baked: {len(place)} corners of {len(looks)} objects, {samples} samples each, "
          f"light {mean.mean():.2f} of white on average, {dark:.0%} of it in the dark, "
          f"{int(buried.sum())} corners inside something")


# --- the file ----------------------------------------------------------------------------------------


def export(path):
    wanted = {
        "filepath": path, "export_format": "GLB", "export_extras": True, "export_yup": True, "export_apply": True,
        "export_normals": True, "export_texcoords": True, "export_materials": "EXPORT", "export_cameras": True,
        "export_lights": False, "export_animations": False, "export_skins": False, "export_morph": False,
        "export_image_format": "AUTO", "export_vertex_color": "ACTIVE", "export_all_vertex_colors": False,
        "export_active_vertex_color_when_no_material": True, "use_active_scene": True,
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
    tell_what_is_lost(looks)
    if looks:
        bodies = outsides(looks, views(looks, floors))
        if args.bake:
            bake(looks, bodies, args.bake, args.least)
    export(os.path.abspath(args.files[-1]))


def arguments():
    return sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else sys.argv[1:]


if __name__ == "__main__":
    run(arguments(), "room_blend.py", "a room's scene", DETAIL, role_of, eyes)
