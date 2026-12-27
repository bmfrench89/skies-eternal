"""Build a room of your own: a glTF scene written as a whole map file (.mld), with its own
look, its own walkable floor and its own things to touch, and nothing of a disc file in it
(`models.py room`, docs/modding/rooms.md).

The scene says what everything is by the objects' names, or by custom properties:

  - `walk` (and walk.001, walk_stairs, ...): the walkable floor, never drawn. Its
    materials' names say what kind of floor each face is (ground.py: floor, zone1, ...).
  - `touch.<key>`: a box the player can press A at (or walk into), for the field script's
    entry of that key. A mesh's bounds are the box; an empty is 16 units a side.
  - an object with the custom property `kind`: a map object of that kind of its own, with a
    `key`, and `params` when given. Its meshes, and those under it, are its look, in its own
    space; a `walk` mesh under it is its own floor, which the player crosses to and from.
  - `start`, an empty: where the player comes in and which way they face (its front, -y in
    Blender), for the walk check and the script line. A camera gives a script line too.
  - everything else is the room itself: one `ground` object with key 0.

One unit is one of the game's, y is up, and the glTF's axes are the game's (Blender's
exporter turns its z up into y up). A surface is its texture times its material's colour
times its vertex colours, with no light of the game's on it: what Blender shows of it in
the Standard view, without lamps. (glTF holds colours as amounts of light and the game as
the numbers a screen takes, so they are turned into those here; a material that
`models.py export` wrote has the game's numbers already, and they stay.)

A material's alpha mode says how its picture's clear parts are taken: OPAQUE draws them
too, MASK leaves them out with a hard edge, and BLEND shows what is behind. What the game
draws of BLEND must come after all else, so the room's go into a record of their own.
"""

import ast
import difflib
import heapq
import json
import math
import os
import re
import shutil
import subprocess
import sys
import tempfile
from collections import defaultdict, deque

import numpy as np

import gltf_export
import gltf_import
import ground
import mld_check
import mld_write
import ninja_write as nw
import new_model
import room_names
import walk
from room_names import ROOM_KIND, TOUCH_KIND

ROOM_KEY = 0
TOUCH_SIZE = 16.0           # an empty's box, as the disc's most common one
DEGREES = 360.0 / 65536.0

MAX_TEXTURE = 256
MIN_TEXTURE = 8
NODE_VERTICES = 0x80000 // 28       # what boot.c's vertex buffer holds of a node's vertices
CELL = 100.0                        # a node's faces lie within this, so that what is off the screen is left out
CHUNK_VERTICES = 0x2000             # a vertex chunk's u16 size
STRIP_UNITS = 0xF000                # a strip chunk's u16 size, with room to spare
MAX_STRIPS = 0x3FFF                 # its strip count
LONGEST_STRIP = 84                  # corners: Android joins shorter strips into one draw (aurora, 85)
BEHIND = (27.0, 23.0)               # behind the player and above their feet: where the camera that follows begins


class RoomError(ValueError):
    pass


# --- the scene --------------------------------------------------------------------------------------


def _property(extras, name):
    """A custom property, which 3D tools may keep as text."""
    value = extras.get(name)
    if isinstance(value, str) and name != "kind":
        try:
            return ast.literal_eval(value.strip())
        except (ValueError, SyntaxError):
            raise RoomError(f"the property {name} = {value!r} is not a number or a list of numbers") from None
    return value


def _numbers(extras, name, default=()):
    value = _property(extras, name)
    if value is None:
        return list(default)
    if isinstance(value, (int, float)):
        value = [value]
    out = []
    for v in value:
        if isinstance(v, bool) or not isinstance(v, (int, float)):
            raise RoomError(f"the property {name} holds {v!r}, which is not a number")
        out.append(v)
    return out


def _whole(who, extras, name):
    """A custom property of `who` that is one whole number, or None when it is not there."""
    try:
        value = _property(extras, name)
    except RoomError as e:
        raise RoomError(f"{who}: {e}") from None
    if value is None:
        return None
    if isinstance(value, bool) or not isinstance(value, (int, float)):
        raise RoomError(f"{who}: the property {name} = {value!r} is not one number")
    if not math.isfinite(value) or value != int(value):
        raise RoomError(f"{who}: the property {name} takes a whole number, not {value:g}")
    return int(value)


def misplaced(g, node, name, extras, known):
    """Notes on an object's custom properties that say nothing, though they look as if they should.
    `known` are the names that say something."""
    for key in extras:
        meant = difflib.get_close_matches(key.lower(), sorted(known), 1, 0.8)
        if key not in known and meant:
            yield f"{name}: a property `{key}` says nothing here. Is `{meant[0]}` meant?"
    if "mesh" in node:
        for key in sorted(known & set(g.j["meshes"][node["mesh"]].get("extras") or {})):
            yield f"{name}: the property `{key}` is on its mesh, where it says nothing. It goes on the object"


class Thing:
    """An object of the scene with a record of its own."""

    def __init__(self, node, name, kind, key, extras, matrix):
        self.node = node
        self.name = name
        self.kind = kind
        self.key = key
        self.extras = extras
        self.matrix = matrix        # its place in the room
        self.look = []              # (node index, matrix in the thing's own space)
        self.walk = []


class Scene:
    """What each node of a glTF scene is."""

    def __init__(self, data):
        try:
            self.g = g = gltf_import.Glb(data)
        except ValueError as e:
            raise RoomError(str(e)) from None
        if g.j.get("skins"):
            raise RoomError("a room cannot hold a mesh with an armature")
        self.room = Thing(None, "the room", ROOM_KIND, ROOM_KEY, {}, np.identity(4))
        self.things = []
        self.start = None           # (position, heading in degrees)
        self.cameras = []           # (name, position)
        self.notes = []
        scenes = g.j.get("scenes")
        roots = scenes[g.j.get("scene", 0)].get("nodes", []) if scenes else \
            [i for i in range(len(g.nodes)) if i not in g.parent]
        for i in roots:
            self._visit(i, np.identity(4), self.room, False)

    def _visit(self, i, above, owner, walking):
        g = self.g
        node = g.nodes[i]
        name = node.get("name") or f"node{i}"
        world = above @ gltf_export.trs_matrix(*g.trs(i))
        extras = dict(node.get("extras") or {})
        part = room_names.part(name, extras) or (None,)
        self._slips(name, node, extras, part[0], owner)
        if part[0] == "thing":
            key = _whole(name, extras, "key")
            if key is None:
                key = part[2]
            if key is None:
                raise RoomError(f"{name}: an object with a kind needs a key (its custom property `key`)")
            owner = Thing(i, name, part[1], int(key), extras, world)
            self.things.append(owner)
            walking = False
        elif part[0] == "walk":
            walking = True
        elif part[0] == "start" and "mesh" not in node:
            forward = world[:3, :3] @ np.array([0.0, 0.0, 1.0])
            if self.start is not None:
                raise RoomError(f"{name}: a room has one start")
            self.start = ([float(v) for v in world[:3, 3]], math.degrees(math.atan2(forward[0], forward[2])) % 360.0)
        if "camera" in node:
            self.cameras.append((name, [float(v) for v in world[:3, 3]]))
        if "mesh" in node:
            local = world if owner.node is None else np.linalg.inv(place_of(owner)) @ world
            (owner.walk if walking else owner.look).append((i, local))
        for child in node.get("children", []):
            self._visit(child, world, owner, walking)

    def _slips(self, name, node, extras, part, owner):
        """Note what looks as if it should make a thing of an object, or a floor, and does not."""
        self.notes += misplaced(self.g, node, name, extras, room_names.PROPERTIES)
        for key in sorted(room_names.OF_MATERIALS & set(extras)):
            self.notes.append(f"{name}: the property `{key}` is a material's, and says nothing on an object")
        if part != "thing":
            left = [f"`{key}`" for key in room_names.OF_THINGS if key in extras]
            if left and "record" not in extras:         # which `models.py export` writes, with the key it had
                self.notes.append(f"{name}: it has {' and '.join(left)} and no `kind`, so it is no thing of its own")
            if room_names.NUMBERLESS.match(name) and owner.kind != room_names.TOUCH_KIND:
                self.notes.append(f"{name}: a thing to touch has its number in its name, as touch.4000 has. This one "
                                  + (f"is drawn with {owner.name}" if "mesh" in node else "is nothing"))


def yaw_only(rotation):
    """The turn about y (degrees) of a rotation that is nothing else, or None."""
    if abs(rotation[1, 1] - 1) > 1e-6:
        return None
    return math.degrees(math.atan2(rotation[0, 2], rotation[0, 0])) % 360.0


def split(thing):
    """(position, rotation, whether it is skewed) of a thing's matrix. What is turned under an
    object that is scaled unevenly is skewed, and the rotation is then the one nearest to it."""
    linear = thing.matrix[:3, :3]
    scale = np.linalg.norm(linear, axis=0)
    if np.any(scale < 1e-9):
        raise RoomError(f"{thing.name}: it is scaled to nothing")
    if np.linalg.det(linear) < 0:
        scale = scale * np.array([-1.0, 1.0, 1.0])
    rotation = linear / scale
    skewed = not np.allclose(rotation.T @ rotation, np.identity(3), atol=1e-5)
    if skewed:
        u, _, v = np.linalg.svd(linear * np.sign(scale))
        rotation = u @ v
    return thing.matrix[:3, 3].copy(), rotation, skewed


def place_of(thing):
    """The part of a thing's place its record holds: where it stands and which way it
    faces. Its scale, and any tilt or skew, go into its model."""
    position, rotation, _ = split(thing)
    yaw = yaw_only(rotation)
    m = np.identity(4)
    m[:3, 3] = position
    if yaw is not None:
        m[:3, :3] = rotation
    return m


# --- triangles ---------------------------------------------------------------------------------------


def on_screen(light):
    """A colour kept as amounts of light, as the numbers a screen shows it with (sRGB)."""
    light = np.clip(np.asarray(light, float), 0.0, 1.0)
    return np.where(light <= 0.0031308, 12.92 * light, 1.055 * np.maximum(light, 0.0031308) ** (1 / 2.4) - 0.055)


def exported(material):
    """Whether a glTF material came from `models.py export`, with the game's own numbers."""
    return "strip_op" in (material.get("extras") or {})


def vertex_colours(g, prim):
    """The primitive's vertex colours as the game draws them, 0 to 1, or None."""
    if "COLOR_0" not in prim["attributes"]:
        return None
    c = g.accessor(prim["attributes"]["COLOR_0"])
    c = c.astype(float) if c.dtype.kind == "f" else c / float(np.iinfo(c.dtype).max)
    if c.shape[1] == 3:
        c = np.hstack([c, np.ones((len(c), 1))])
    material = g.j["materials"][prim["material"]] if "material" in prim else {}
    if not exported(material):
        c = np.hstack([on_screen(c[:, :3]), c[:, 3:]])
    return np.clip(c, 0.0, 1.0)


def picture_of(material):
    """The picture a glTF material shows (a textureInfo), or None."""
    picture = material.get("pbrMetallicRoughness", {}).get("baseColorTexture")
    if any(material.get("emissiveFactor", ())) and not exported(material):
        picture = material.get("emissiveTexture") or picture    # what gives light shows the light it gives
    return picture


def mesh_triangles(g, node, matrix):
    """The faces of a node's mesh in the space `matrix` takes them to: per primitive
    (material index or None, positions, normals, texture coordinates or None, colours or
    None, triangles). A mirrored node's faces keep their outsides out."""
    out = []
    linear = matrix[:3, :3]
    if np.linalg.matrix_rank(linear) < 3:
        raise RoomError(f"{g.nodes[node].get('name')}: its scale is 0 on an axis; apply the scale, so that it is "
                        "the mesh that is flat")
    normal_matrix = np.linalg.inv(linear).T
    for prim in g.j["meshes"][g.nodes[node]["mesh"]]["primitives"]:
        if prim.get("mode", 4) not in (4, 5, 6):
            continue            # loose edges and points
        pos, nrm, _, _, _, _, tris = gltf_import.primitive_arrays(g, prim)
        if not len(tris):
            continue
        uv = gltf_import.texture_coordinates(
            g, prim, picture_of(g.j["materials"][prim["material"]] if "material" in prim else {}))
        col = vertex_colours(g, prim)
        pos = pos @ linear.T + matrix[:3, 3]
        nrm = nrm @ normal_matrix.T
        nrm = nrm / np.maximum(np.linalg.norm(nrm, axis=1, keepdims=True), 1e-12)
        if np.linalg.det(linear) < 0:
            tris = tris[:, ::-1]
        out.append((prim.get("material"), pos, nrm, uv, col, np.asarray(tris, int)))
    return out


def floor_flags(g, material, ones):
    if material is None:
        return 0
    m = g.j["materials"][material]
    value = _whole(f"the material {m.get('name')}", m.get("extras") or {}, "ground_flags")
    if value is not None:
        return value
    try:
        return ground.named_flags(m.get("name", ""), ones)
    except ground.GroundError:
        # A floor mesh with a material of the look's on it is plain floor.
        if re.match(r"(floor_)?zone|wall|ceiling|ground_", m.get("name", ""), re.I):
            raise
        return 0


def floor_triangles(g, walk, ones=None):
    """The faces of a thing's `walk` meshes (ground.Triangle), turned to point up."""
    out, upright = [], 0
    for node, matrix in walk:
        for material, pos, _, _, _, tris in mesh_triangles(g, node, matrix):
            flags = floor_flags(g, material, ones)
            for a, b, c in tris:
                corners = [tuple(float(np.float32(v)) for v in pos[k]) for k in (a, b, c)]
                normal = np.cross(np.subtract(corners[1], corners[0]), np.subtract(corners[2], corners[0]))
                length = float(np.linalg.norm(normal))
                edge = max(float(np.sum(np.subtract(corners[k], corners[k - 1]) ** 2)) for k in range(3))
                if length <= 1e-6 * edge:
                    continue            # a face with no area holds nobody
                if abs(normal[1]) < 0.05 * length:
                    upright += 1        # a riser or a skirt: no floor
                    continue
                if normal[1] < 0:
                    corners.reverse()
                out.append(ground.Triangle(tuple(corners), flags))
    return out, upright


# --- textures ----------------------------------------------------------------------------------------


def fit_image(rgba, largest=MAX_TEXTURE):
    """The picture at a size the game takes: each side the nearest power of two, from 8 to
    `largest`."""
    def side(n):
        return max(MIN_TEXTURE, min(largest, 1 << int(round(math.log2(max(n, 1))))))

    h, w = rgba.shape[:2]
    size = side(w), side(h)
    if (w, h) == size:
        return rgba
    from PIL import Image
    return np.array(Image.fromarray(rgba, "RGBA").resize(size, Image.LANCZOS))


def with_alpha(rgba, other=None):
    """A picture with the alpha of another one, both as large as the larger, or all solid."""
    rgba = rgba.copy()
    rgba[..., 3] = 255
    if other is None:
        return rgba
    from PIL import Image
    size = tuple(max(a, b) for a, b in zip(rgba.shape[:2], other.shape[:2]))
    colours, alpha = (np.array(Image.fromarray(np.ascontiguousarray(part)).resize(size[::-1], Image.LANCZOS))
                      if part.shape[:2] != size else part for part in (rgba, other[..., 3]))
    return np.dstack([colours[..., :3], alpha])


OWN_ALPHA = "its own"


class Textures:
    """The room's texture archive: each picture used, once for each way its clear parts are
    taken, with its mipmaps."""

    def __init__(self, g, prefix, largest=MAX_TEXTURE):
        self.g = g
        self.prefix = re.sub(r"[^A-Za-z0-9_]+", "_", prefix)      # a file's name may hold anything
        self.largest = largest
        self.entries = []           # (name, GVR image)
        self.names = {}             # (glTF image, that of its alpha, how it is cut) -> name
        self.resized = []           # (name, was, now)
        self.notes = []             # on the materials

    def read(self, image):
        try:
            return self.g.image_rgba(image)
        except (ValueError, OSError) as e:      # it is a file of its own, or of a kind that cannot be read
            raise RoomError(f"the picture {self.g.j['images'][image].get('name') or image}: {e}. Export the "
                            "pictures inside the .glb, as PNG or JPEG") from None

    def use(self, image, cut, holes=OWN_ALPHA):
        """The name of a glTF image in the archive. `cut` says what its alpha means, as a
        glTF material does: None for nothing (OPAQUE), a number for clear below it and solid
        from it (MASK), True for how clear it is (BLEND). `holes` is the image that has that alpha,
        if it is another one, or None where all is solid."""
        was = self.read(image)
        if cut is None or holes == image:
            holes = OWN_ALPHA
        if holes is not OWN_ALPHA:
            was = with_alpha(was, None if holes is None else self.read(holes))
        if np.all(was[..., 3] == 255):
            cut, holes = None, OWN_ALPHA
        if (image, holes, cut) in self.names:
            return self.names[image, holes, cut]
        name = self.g.j["images"][image].get("name") or f"picture{image}"
        name = re.sub(r"\.(png|jpe?g|tga|webp)$", "", name, flags=re.I)
        name = re.sub(r"[^A-Za-z0-9_]+", "_", name) or f"picture{image}"
        # The game keeps one picture per name over every file it has loaded, so a room's
        # carry the room's name.
        if not name.lower().startswith(self.prefix.lower()):
            name = f"{self.prefix}_{name}"
        taken = {n.lower() for n, _ in self.entries}
        base, n = name[:0x1F], 1
        name = base
        while name.lower() in taken:
            n += 1
            name = f"{base[:0x1F - len(str(n)) - 1]}_{n}"
        rgba = fit_image(was, self.largest).copy()
        if rgba.shape != was.shape:
            self.resized.append((name, was.shape[1::-1], rgba.shape[1::-1]))
        if cut is None:
            rgba[..., 3] = 255
        elif cut is not True:
            rgba[..., 3] = np.where(rgba[..., 3] < 255 * cut, 0, 255)
        self.entries.append((name, nw.gvr_new(rgba, new_model.GLOBAL_INDEX, mipmaps=True)))
        self.names[image, holes, cut] = name
        return name


# --- materials ---------------------------------------------------------------------------------------


class Surface:
    """How the faces of one material are drawn: its chunks and strip flags, and which layer
    they are in: "solid", "cut" (its picture's clear parts are left out) or "clear" (what is
    behind it shows through)."""

    ORDER = {"solid": 0, "cut": 1, "clear": 2}

    def __init__(self, g, index, textures):
        material = g.j["materials"][index] if index is not None else {}
        extras = material.get("extras") or {}
        pbr = material.get("pbrMetallicRoughness", {})
        base = [float(c) for c in pbr.get("baseColorFactor", [1, 1, 1, 1])]
        mode = material.get("alphaMode", "OPAQUE")
        blend = extras.get("effect_blend") or ("opaque" if mode == "OPAQUE" else "alpha")
        if not isinstance(blend, str) or blend not in new_model.BLENDS:
            raise RoomError(f"material {material.get('name')}: effect_blend {blend!r} is not one of "
                            f"{', '.join(sorted(new_model.BLENDS))}")
        self.name = material.get("name") or "no material"
        self.layer = "solid" if blend == "opaque" else "cut" if mode == "MASK" and blend == "alpha" else "clear"
        source, destination, alpha_pass = new_model.BLENDS[blend]
        self.flags = new_model.UNLIT | new_model.NO_SPECULAR | (new_model.ALPHA_PASS if alpha_pass else 0)
        texture = picture_of(material)
        if any(material.get("emissiveFactor", ())) and not exported(material):
            strength = (material.get("extensions") or {}).get("KHR_materials_emissive_strength", {})
            base[:3] = [float(c) * strength.get("emissiveStrength", 1.0) for c in material["emissiveFactor"]]
        # The vertex colours carry the material's.
        self.tint = np.array(base if exported(material) else [*on_screen(base[:3]), base[3]])
        self.glows = bool(any(material.get("emissiveFactor", ())) and not exported(material))
        self.texture = None
        wrap = 0
        if texture is not None:
            image, wrap = self.image(g, texture)
            cut = float(material.get("alphaCutoff", 0.5)) if mode == "MASK" else mode == "BLEND" or None
            holes = pbr.get("baseColorTexture")         # a material's alpha is this one's, whatever it shows
            if holes is texture:
                self.texture = textures.use(image, cut)
            else:
                its, around = self.image(g, holes) if holes else (None, wrap)
                self.texture = textures.use(image, cut, its)
                odd = f"material {self.name}: the picture of its alpha lies another way than the one it shows, and " \
                    "comes out laid like that"
                if cut and holes and its != image and odd not in textures.notes and (
                        around != wrap or any((texture.get(k) or None) != (holes.get(k) or None)
                                             for k in ("texCoord", "extensions"))):
                    textures.notes.append(odd)
        word = 0x11 | gltf_export.BLEND_SRC.index(source) << 11 | gltf_export.BLEND.index(destination) << 8
        self.blend = word
        self.wrap = new_model.TEXTURE_CHUNK[0] | wrap
        self.unit = new_model.TEXTURE_CHUNK[1]
        self.key = (self.ORDER[self.layer], blend, self.texture or "", self.flags, wrap)

    def image(self, g, texture):
        """The image of a textureInfo, and how it goes on outside of itself."""
        t = g.j["textures"][texture["index"]]
        # A WebP picture is named in an extension.
        image = next((at["source"] for at in (t, *(t.get("extensions") or {}).values()) if "source" in at), None)
        if image is None:
            raise RoomError(f"material {self.name}: its picture is not in the file")
        return image, gltf_import.wrap_bits(g.j["samplers"][t["sampler"]] if "sampler" in t else {})

    def chunks(self, names, lit=False):
        # What the game lights has a colour of its own for the light that is everywhere, or gets none of it.
        out = [("material", self.blend | 2, [0xFFFF] * 4) if lit else ("material", self.blend, [0xFFFF] * 2)]
        if self.texture is not None:
            out.append(("texture", self.wrap, self.unit | names.index(self.texture), None))
        return out


def strips_of(faces, longest=LONGEST_STRIP):
    """Join triangles [(a, b, c)] into strips of corners. Triangle k of a strip is its
    corners k, k+1, k+2, turned over when k is odd, as the graphics chip takes them. A strip
    whose first triangle would be a turned one begins with the same corner twice."""
    across = defaultdict(list)      # an edge, in the order a face goes round it -> the faces
    for f, (a, b, c) in enumerate(faces):
        for e in ((a, b), (b, c), (c, a)):
            across[e].append(f)
    used = [False] * len(faces)

    def beside(x, y, taken):
        """An unused face that goes round the edge from x to y, and its third corner."""
        for n in across.get((x, y), ()):
            if not used[n] and n not in taken:
                a, b, c = faces[n]
                return n, c if (a, b) == (x, y) else a if (b, c) == (x, y) else b
        return None

    def line(f, turn):
        """The strip through a face that leaves it over two of its edges, both ways."""
        strip = deque(faces[f][(turn + k) % 3] for k in range(3))
        taken, before = {f}, 0
        while len(taken) < longest - 3:
            x, y = strip[-2], strip[-1]
            found = beside(x, y, taken) if (len(strip) - before) % 2 == 0 else beside(y, x, taken)
            if found is None:
                break
            taken.add(found[0])
            strip.append(found[1])
        while len(taken) < longest - 3:
            x, y = strip[0], strip[1]
            found = beside(y, x, taken) if before % 2 == 0 else beside(x, y, taken)
            if found is None:
                break
            taken.add(found[0])
            strip.appendleft(found[1])
            before += 1
        if before % 2:
            if len(taken) % 2:
                strip.reverse()
            else:
                strip.appendleft(strip[0])
        return list(strip), taken

    def alone(f):
        """How many unused faces lie beside a face: strips begin where the fewest do."""
        a, b, c = faces[f]
        return sum(1 for x, y in ((b, a), (c, b), (a, c)) for n in across.get((x, y), ()) if not used[n])

    out = []
    queue = [(alone(f), f) for f in range(len(faces))]
    heapq.heapify(queue)
    while queue:
        neighbours, f = heapq.heappop(queue)
        if used[f]:
            continue
        now = alone(f)
        if now != neighbours:
            heapq.heappush(queue, (now, f))
            continue
        strip, taken = max((line(f, turn) for turn in range(3)), key=lambda s: (len(s[1]), -len(s[0])))
        for t in taken:
            used[t] = True
        out.append(strip)
    return out


# How a kind of object that moves its picture counts: the strip op, whose steps are 1/1024 (0x42) or
# 1/256 (0x41) of the picture, and how many steps either way its texture coordinates may take.
MOVING = {"walluv": (0x42, 0x3FFF), "chgptnmat": (0x41, 0x7FFF)}
STEPS = {0x42: 1024.0, 0x41: 256.0}


def _uv_units(uv, kind=None):
    """(strip op, corner values): 1/1024 of the picture where the coordinates allow it
    (up to 32 repeats either way), else 1/256."""
    ways = (MOVING[kind],) if kind in MOVING else ((0x42, 0x7FFF), (0x41, 0x7FFF))
    for op, most in ways:
        units = np.round(uv * STEPS[op])
        if np.abs(units).max() <= most:
            return op, units.astype(int)
    op, most = ways[-1]
    raise RoomError(f"a face's texture coordinates run past {(most + 1) / STEPS[op]:g} repeats of its picture"
                    + (f", the most for the kind {kind}" if kind in MOVING else ""))


class Look:
    """The drawn part of a thing: every face by surface, written as model trees. With
    `lit` the game shades it with its own light, for which its corners need normals."""

    def __init__(self, g, textures, kind=ROOM_KIND, lit=False):
        self.g = g
        self.textures = textures
        self.kind = kind
        self.lit = lit
        self.surfaces = {}          # material index -> Surface
        self.faces = defaultdict(list)      # Surface key -> [(Surface, arrays)]
        self.notes = []
        self.triangles = 0
        self.strips = 0
        self.corners = 0

    def add(self, node, matrix, glowing=None):
        """Take in the faces of a node; with `glowing`, only those whose material glows, or does not."""
        name = self.g.nodes[node].get("name")
        for material, pos, nrm, uv, col, tris in mesh_triangles(self.g, node, matrix):
            surface = self.surfaces.get(material)
            if surface is None:
                surface = self.surfaces[material] = Surface(self.g, material, self.textures)
            if glowing is not None and surface.glows != glowing:
                continue
            if surface.texture is not None and uv is None:
                raise RoomError(f"{name}: a textured face has no texture coordinates")
            pos = pos.astype(np.float32).astype(float)
            a, b, c = (pos[tris[:, k]] for k in range(3))
            longest = np.maximum.reduce([np.sum((p - q) ** 2, axis=1) for p, q in ((a, b), (b, c), (c, a))])
            seen = np.linalg.norm(np.cross(b - a, c - a), axis=1) > 1e-9 * longest
            if not seen.any():
                self.notes.append(f"{name}: no face of its material {surface.name} has an area, so none is drawn")
                continue
            tris = tris[seen]
            colour = np.round((col if col is not None else np.ones((len(pos), 4))) * surface.tint * 255).astype(int)
            self.faces[surface.key].append((surface, pos, nrm, uv if surface.texture else None, colour, tris))
            self.triangles += len(tris)

    def layers(self):
        return {entries[0][0].layer for entries in self.faces.values()}

    def tree(self, names, layers=("solid", "cut", "clear"), cell=CELL):
        """The root node of the model of the faces in those layers, or None when there are
        none: child nodes with what lies in one part of the room each and fits the game's
        vertex buffer, the faces drawn solid ones first. `names` takes on its pictures."""
        wanted = [(key, entry) for key in sorted(self.faces) for entry in self.faces[key] if entry[0].layer in layers]
        if not wanted:
            return None
        middles = [entry[1][entry[5]][:, :, [0, 2]].mean(1) for _, entry in wanted]
        low = np.min([m.min(0) for m in middles], axis=0)
        size = np.max([m.max(0) for m in middles], axis=0) - low
        parts = np.maximum(1, np.ceil(size / cell).astype(int))
        cells = [np.minimum((m - low) / np.maximum(size, 1e-9) * parts, parts - 1).astype(int) @ [1, parts[0]]
                 for m in middles]
        root = nw.WNode(0, (0.0, 0.0, 0.0), (0, 0, 0), (1.0, 1.0, 1.0))
        for part_of_it in np.unique(np.concatenate(cells)):
            node, begun = None, (None, None)        # the node and surface whose chunks were written last
            for (key, (surface, pos, nrm, uv, colour, tris)), where in zip(wanted, cells):
                if surface.texture is not None and surface.texture not in names:
                    names.append(surface.texture)
                for part in _parts(tris[where == part_of_it]):
                    vertices, corners = _corners(pos, nrm if self.lit else None, uv, colour, part)
                    if node is None or node.count + len(vertices) > NODE_VERTICES - 1:
                        node = _Node(self.lit)
                        root.children.append(node.wnode)
                    if begun != (node, key):
                        node.ops += surface.chunks(names, self.lit)
                        begun = node, key
                    strips = node.draw(surface, vertices, corners, self.kind)
                    self.strips += len(strips)
                    self.corners += sum(len(s) for s in strips)
        for child in root.children:
            child.finish()
        new_model.identity_flags([root] + root.children)
        return root


def _parts(tris):
    """Runs of faces that fit one vertex buffer with room for others."""
    size = NODE_VERTICES // 3 - 1
    return [tris[k:k + size] for k in range(0, len(tris), size)]


def _corners(pos, nrm, uv, colour, tris):
    """(vertex records, per face three (record, uv row)) with equal vertices joined."""
    used = np.unique(tris)
    index, records, place = {}, [], {}
    for v in used:
        word = int(colour[v][0]) << 24 | int(colour[v][1]) << 16 | int(colour[v][2]) << 8 | int(colour[v][3])
        normal = None if nrm is None else [float(x) for x in nrm[v]]
        key = (tuple(pos[v].tolist()), normal and tuple(round(x, 3) for x in normal), word)
        if key not in index:
            index[key] = len(records)
            records.append((list(key[0]), normal, word))
        place[int(v)] = index[key]
    return records, [tuple((place[int(v)], tuple(uv[v]) if uv is not None else None) for v in t) for t in tris]


class _Node:
    """One model node being filled."""

    def __init__(self, lit):
        self.lit = lit
        self.wnode = _FinishedNode(self)
        self.records = []
        self.ops = []

    @property
    def count(self):
        return len(self.records)

    def draw(self, surface, vertices, faces, kind):
        base = len(self.records)
        self.records += vertices
        op = 0x40
        if faces[0][0][1] is not None:
            op, units = _uv_units(np.array([uv for face in faces for _, uv in face], float), kind)
            units = [tuple(int(x) for x in u) for u in units]
            faces = [tuple((face[c][0], units[3 * k + c]) for c in range(3)) for k, face in enumerate(faces)]
        strips = strips_of(faces)
        run, units = [], 0
        for strip in strips:
            cost = 1 + 3 * len(strip)
            if run and (units + cost > STRIP_UNITS or len(run) == MAX_STRIPS):
                self.ops.append(("strip", op | surface.flags << 8, len(run), run))
                run, units = [], 0
            run.append((False, [(base + v, uv) for v, uv in strip]))
            units += cost
        self.ops.append(("strip", op | surface.flags << 8, len(run), run))
        return strips


class _FinishedNode(nw.WNode):
    def __init__(self, builder):
        super().__init__(0, (0.0, 0.0, 0.0), (0, 0, 0), (1.0, 1.0, 1.0))
        self.builder = builder

    def finish(self):
        records = self.builder.records
        # The game takes a node of 8 vertices, or of 24 at 8 places, for the box of a thing
        # to touch, and hides it (collision_list_from_tree). A drawn one gets a ninth
        # vertex that no face uses.
        if len(records) in (8, 24):
            records.append(records[-1])
        # A place and a colour, as the disc's unlit walls have, or a normal between them.
        chunks = [(0x2A if self.builder.lit else 0x23, 0, start, records[start:start + CHUNK_VERTICES])
                  for start in range(0, len(records), CHUNK_VERTICES)]
        self.model = nw.WModel(chunks, self.builder.ops)
        self.count = len(records)


# --- things to touch ---------------------------------------------------------------------------------

SHAPES = {"box": 4, "sphere": 1, "capsule": 2}      # the source blend factor says which


def touch_box(low, high, shape="box", turn=None):
    """The model of a thing to touch: a node over one node of a box's eight corners, which
    collision_list_from_tree makes the volume of, and the game never draws."""
    if not isinstance(shape, str) or shape not in SHAPES:
        raise RoomError(f"a touch shape is one of {', '.join(sorted(SHAPES))}, not {shape!r}")
    corners = [((high if k & 1 else low)[0], (high if k & 2 else low)[1], (high if k & 4 else low)[2])
               for k in range(8)]
    middle = [(a + b) / 2 for a, b in zip(low, high)]
    records = []
    for c in corners:
        n = np.subtract(c, middle)
        n = n / (np.linalg.norm(n) or 1.0)
        records.append(([float(v) for v in c], [float(v) for v in n], None))
    quads = ((0, 2, 3, 1), (4, 5, 7, 6), (0, 1, 5, 4), (2, 6, 7, 3), (0, 4, 6, 2), (1, 3, 7, 5))
    strips = [(False, [(a, None), (b, None), (d, None), (c, None)]) for a, b, c, d in quads]
    ops = [("material", 0x11 | SHAPES[shape] << 11 | 5 << 8, [0xFFFF, 0xFFFF]),
           ("strip", 0x40 | (new_model.UNLIT | new_model.NO_SPECULAR) << 8, len(strips), strips)]
    root = nw.WNode(0, (0.0, 0.0, 0.0), (0, 0, 0), (1.0, 1.0, 1.0))
    child = nw.WNode(0, (0.0, 0.0, 0.0), tuple(turn or (0, 0, 0)), (1.0, 1.0, 1.0),
                     nw.WModel([(0x29, 0, 0, records)], ops))
    root.children.append(child)
    new_model.identity_flags([root, child])
    return root


def touch_bounds(g, thing):
    """(low, high) of a touch object's box in its own space, before any tilt: its meshes'
    bounds, or TOUCH_SIZE a side about its middle."""
    _, rotation, _ = split(thing)
    if not thing.look:
        corners = TOUCH_SIZE * (np.array(list(np.ndindex(2, 2, 2))) - 0.5)
        points = corners @ (rotation.T @ thing.matrix[:3, :3]).T
        return points.min(0), points.max(0)
    turn = np.identity(4)
    if yaw_only(rotation) is None:
        turn[:3, :3] = rotation.T       # back out of the tilt, which the node carries
    points = np.vstack([p for node, m in thing.look for _, p, _, _, _, _ in mesh_triangles(g, node, turn @ m)])
    return points.min(0), points.max(0)


# --- the room ----------------------------------------------------------------------------------------


def known_kinds():
    """Every kind of map object the game has a name for, and by their index the types of those of its
    parameters that are known (config/map_objects.json)."""
    path = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "config", "map_objects.json")
    with open(path, encoding="utf-8") as f:
        table = json.load(f)
    return {k["name"]: {p["index"]: p["type"] for p in (*table["header"], *k.get("params", ()))}
            for part in ("kinds", "others") for k in table[part]}


# The parameters every kind of object begins with (config/map_objects.json, `header`): the record it
# hangs on (none), and sixth how it is drawn (route_object_draw_animated). 0 and 2 put the game's
# light on it; 1 draws its picture times its vertex colours, which hold the room's own light.
PARAMS = [-1, 0, 0, 0, 0, 1, 0, 0]
DRAW, LIT = 5, (0, 2)
# Two bits go with that one (draw_command.c): draw only what is half solid or more, with a hard
# edge; or draw it after all else, the farthest first, hiding nothing that lies behind.
CUT, CLEAR = 0x8000, 0x5000
WALL_KIND = "wall"                      # a thing that only stands there and is seen


# The parameters that move a kind which moves by itself (docs/modding/rooms.md, "Things that move").
MOVED_BY = {"roll1": (9,), "walluv": (8, 9)}


def _params(thing, types):
    """A thing's parameters. A 3D tool keeps a list as floats as soon as one number in it has a point,
    so what is known for a whole number is written as one, and the rest as the scene has it."""
    try:
        values = _numbers(thing.extras, "params", PARAMS)
    except RoomError as e:
        raise RoomError(f"{thing.name}: {e}") from None
    values += PARAMS[len(values):]
    for i, value in enumerate(values):
        if not math.isfinite(value):
            raise RoomError(f"{thing.name}: parameter {i} is {value:g}, which is no number")
        if i == DRAW or types.get(i, "float") != "float":
            if value != int(value):
                raise RoomError(f"{thing.name}: parameter {i} takes a whole number, not {value:g}")
            values[i] = int(value)
    return values


def link_floors(records):
    """Link every floor to the others (the nearest 16), since the player's floor test asks
    only the mesh the player stands on and the ones it is linked to; and have each say that
    the whole room is drawn while they stand on it, which is its record's to say
    (light_area_switch_record)."""
    floors = []
    for record, triangles in records:
        if triangles:
            m = walk.record_matrix(record.position, record.rotation, record.scale)
            points = np.array([(m @ [*p, 1.0])[:3] for t in triangles for p in t.corners])
            floors.append((record, points.min(0), points.max(0)))
    for record, low, high in floors:
        def gap(other):
            return float(np.linalg.norm(np.maximum(0.0, np.maximum(low - other[2], other[1] - high))))

        others = sorted((o for o in floors if o[0] is not record), key=gap)
        record.links = [o[0].number for o in others[:mld_check.MAX_LINKS]]
        record.reveals = [r.number for r, _ in records if r is not record]


def build(data, name, ones=None, cell=None, largest=MAX_TEXTURE):
    """(file bytes, report) of the room in a .glb. `name` is the file's name without its
    ending; the textures carry it."""
    scene = Scene(data)
    g = scene.g
    textures = Textures(g, name, largest)
    kinds = known_kinds()
    report = {"name": name, "things": [], "notes": scene.notes, "start": scene.start, "cameras": scene.cameras,
              "triangles": 0, "strips": 0, "corners": 0, "vertices": 0}
    keys = {ROOM_KEY: "the room"}
    for thing in scene.things:
        if thing.kind not in kinds:
            raise RoomError(f"{thing.name}: the game has no kind {thing.kind!r} (docs/modding/map-objects.md)")
        if thing.key in keys:
            raise RoomError(f"{thing.name} and {keys[thing.key]} have the same key, {thing.key}")
        if not 0 < thing.key < 0x8000:
            raise RoomError(f"{thing.name}: key {thing.key} is not 1 to 32767")
        keys[thing.key] = thing.name
    records = []                        # (Record, the faces of its floor)

    def put(kind, key, params, models, names, triangles=(), position=(0.0, 0.0, 0.0), yaw=0.0):
        records.append((mld_write.Record(
            kind, key, number=len(records), position=position, rotation=(0.0, yaw, 0.0), params=params, models=models,
            ground=[ground.write_grnd(triangles, cell)] if triangles else [], textures=names), triangles))

    def look_of(thing, params):
        """[(model, its pictures' names, its parameters)], one for each record the thing's look needs."""
        look = Look(g, textures, thing.kind, params[DRAW] & 0x7F in LIT)
        for node, matrix in thing.look:
            look.add(node, matrix)
        groups = [look.layers()]
        if "clear" in groups[0] and len(groups[0]) > 1:
            if thing.node is None or thing.kind == WALL_KIND:
                groups = [groups[0] - {"clear"}, {"clear"}]
            else:
                look.notes.append(f"{thing.name}: some of it is see-through and some is not, and one object is drawn "
                                  "one way; make the see-through part an object of its own")
        out = []
        for layers in groups:
            names = []
            tree = look.tree(names, layers)
            if tree is not None:
                draw = params[DRAW] | (CUT if "cut" in layers else 0) | (CLEAR if layers == {"clear"} else 0)
                out.append((mld_write.Model(nw.njcm([tree]), nw.njtl([(n, 0) for n in names])), names,
                            params[:DRAW] + [draw] + params[DRAW + 1:]))
                report["vertices"] += sum(node.count for node in tree.children)
        report["notes"] += look.notes
        for count in ("triangles", "strips", "corners"):
            report[count] += getattr(look, count)
        return out

    def floor_of(thing):
        triangles, upright = floor_triangles(g, thing.walk, ones)
        if thing.walk and not triangles:
            raise RoomError(f"{thing.name}: its walk mesh has no face to stand on")
        if upright:
            report["notes"].append(f"{thing.name}: {upright} upright faces of its walk mesh are left out")
        over = walk.stacked_faces(triangles) if triangles else 0
        if over:
            report["notes"].append(
                f"{thing.name}: {over} faces of its floor lie under others of it, and the game only finds the upper "
                f"one; give the bridge above (or the floor below) an object of its own, of kind {ROOM_KIND}")
        return triangles

    def touch_model(thing, rotation, tilted):
        low, high = touch_bounds(g, thing)
        if np.any(high - low < 0.5):
            raise RoomError(f"{thing.name}: its box is flat; give it a height, a width and a depth")
        turn = gltf_import.angles_of(gltf_export.quat_of(rotation), False) if tilted else None
        tree = touch_box([float(v) for v in low], [float(v) for v in high], thing.extras.get("shape", "box"), turn)
        return mld_write.Model(nw.njcm([tree]), nw.njtl([]))

    looks = look_of(scene.room, list(PARAMS))
    if not looks:
        raise RoomError("the scene has nothing to draw")
    if not scene.room.walk:
        raise RoomError("the scene has no floor to walk on: name a mesh `walk`")
    clear = [(looks, (0.0, 0.0, 0.0), 0.0, None)]       # what is left of each look for a record of its own
    model, names, params = looks.pop(0)
    put(ROOM_KIND, ROOM_KEY, params, [model], names, floor_of(scene.room))
    for thing in scene.things:
        place = place_of(thing)
        position = [float(v) for v in place[:3, 3]]
        _, rotation, skewed = split(thing)
        yaw = yaw_only(rotation)
        params = _params(thing, kinds[thing.kind])
        if thing.kind in MOVED_BY and not any(params[i] for i in MOVED_BY[thing.kind] if i < len(params)):
            report["notes"].append(f"{thing.name}: it stands still: a {thing.kind} moves by the numbers at 8 and 9 "
                                   "of its params, and they are missing or 0")
        if thing.kind == TOUCH_KIND:
            if thing.walk:
                raise RoomError(f"{thing.name}: a thing to touch has no floor of its own")
            if skewed:
                report["notes"].append(f"{thing.name}: it is turned under an object that is scaled unevenly, which "
                                       "skews it. A box to touch has square corners, so the one round it is taken")
            model = touch_model(thing, rotation, yaw is None)
            put(thing.kind, thing.key, params, [model], [], (), position, yaw or 0.0)
        else:
            looks = look_of(thing, params)
            if not looks:
                report["notes"].append(f"{thing.name}: it has no mesh, so nothing of it is drawn")
                looks = [(None, [], params)]
            model, names, params = looks.pop(0)
            put(thing.kind, thing.key, params, [model] if model else [], names, floor_of(thing), position, yaw or 0.0)
            clear.append((looks, position, yaw or 0.0, thing.name))
        report["things"].append((thing.name, thing.kind, thing.key))
    for looks, position, yaw, name in clear:
        for model, names, params in looks:
            key = next(k for k in range(1, 0x8000) if k not in keys)
            keys[key] = "what shows through"
            put(WALL_KIND, key, params, [model], names, (), position, yaw)
            if name is not None:
                report["notes"].append(f"{name}: its see-through part is an object of its own, with the key {key}. A "
                                       "script that shows and hides it has to do both; or make them two objects")

    link_floors(records)
    out = mld_write.write([record for record, _ in records], textures.entries)
    faults = mld_check.faults(out, touch=(TOUCH_KIND,))
    if faults:
        raise RoomError("the game could not use the file this makes:\n" + mld_check.summary(faults))
    report["textures"] = [(n, len(image)) for n, image in textures.entries]
    report["notes"] += textures.notes
    for texture, was, now in textures.resized:
        report["notes"].append(f"{texture}: {was[0]} by {was[1]} made {now[0]} by {now[1]}")
    report["bytes"] = len(out)
    return out, report


# --- is it playable? ---------------------------------------------------------------------------------

# The keys the player's touch can start (field_ship_nearest_target): A, and walking in.
PRESSED, WALKED_IN = range(3000, 5000), range(6000, 7000)


def check(data, start, ones=None):
    """(room, reached, lines, problems): the room walked from `start` ((x, y, z), heading)
    with the game's rule, and each thing to touch tried."""
    room = walk.Room(data, ones)
    lines, problems = [], []
    if start is None:
        problems.append("no start: add an empty named `start` where the player comes in, or give --start")
        return room, {}, lines, problems
    (x, y, z), heading = start
    reached = room.walk((x, y, z))
    if not reached:
        problems.append(f"the start ({x:g}, {y:g}, {z:g}) is not on the floor")
        return room, {}, lines, problems
    mesh, height = room.start_mesh(x, y, z)
    if abs(height - y) > walk.STEP:
        problems.append(f"the start is at height {y:g} and the floor there at {height:g}")
    if not room.fits(mesh, x, height, z, math.radians(heading)):
        problems.append(f"the player does not fit at the start facing {heading:g}: they need floor "
                        f"{walk.FEET[0][1]:g} units ahead and {walk.FEET[0][0]:g} to each side")
    xs, zs = [p[0] for p in reached.values()], [p[2] for p in reached.values()]
    lines.append(f"walk: from the start the player gets to {len(reached)} places {walk.LATTICE:g} units apart, "
                 f"x {min(xs):g} to {max(xs):g}, z {min(zs):g} to {max(zs):g}")
    apart = [f"{m.name} {m.key}" for m in room.meshes if m.walked and all(m is not p[3] for p in reached.values())]
    if apart:
        lines.append(f"note: the player never gets onto the floor of {', '.join(apart)}. Where a bridge or a stair "
                     "begins, the floor beside it has to end: it answers for as long as it goes on underneath")
    for box in room.boxes:
        if box.name != TOUCH_KIND:
            continue
        if box.key not in PRESSED and box.key not in WALKED_IN:
            problems.append(f"touch.{box.key}: a touch answers for keys 3000 to 4999 (pressing A) and 6000 to 6999 "
                            "(walking in) only")
            continue
        found = room.reach(box, reached)
        if found is None:
            nearest = room.nearest(box, reached)
            problems.append(f"touch.{box.key}: the player cannot reach it: the nearest they come is {nearest:.1f} "
                            f"units from its box, and {walk.REACH:g} ahead is the most")
        else:
            px, _, pz = found.position
            lines.append(f"touch.{box.key}: reached from {px:g}, {pz:g} facing {found.heading:.0f}, "
                         f"{found.distance:.1f} units ahead")
    return room, reached, lines, problems


def script_lines(report):
    """The script lines that belong to the room's start and cameras. The game's camera follows
    the player from where its own line puts it, given from their feet; one of the scene stays."""
    out = []
    if report["start"] is not None:
        (x, y, z), heading = report["start"]
        out.append(f"route_command_kind1(0, {_short(x)}, {_short(y)}, {_short(z)}, {_short(heading)})")
        turned = math.radians(heading)
        eye = (-BEHIND[0] * math.sin(turned), BEHIND[1], -BEHIND[0] * math.cos(turned))
        out.append(f"camera_effect1_vector28({', '.join(_short(round(v, 1)) for v in eye)}, 0)")
    for name, (x, y, z) in report["cameras"]:
        out.append(f"camera_effect5({_short(x)}, {_short(y)}, {_short(z)}, none, none, none, 0)  "
                   f"-- or stay at {name}")
    return out


def _short(v):
    return f"{round(float(v), 3) + 0.0:g}"


def find_blender(given=None):
    for candidate in (given, os.environ.get("BLENDER"), "blender"):
        found = candidate and shutil.which(candidate)
        if found:
            return found
    raise RoomError("no Blender found: give --blender <path to blender>, or export the scene to a .glb with "
                    "Custom Properties on")


def run_blender(given, script, args, scene=None):
    """Run a script in Blender, on a scene or on none, and return what it said. A Python
    with the bpy module does for Blender: the script then finds the scene before `args`."""
    program = find_blender(given)
    if os.path.basename(program).lower().startswith("python"):
        command = [program, script, "--", *([scene] if scene else [])]
    else:
        command = [program, "-b", *([scene] if scene else []), "--python-exit-code", "1", "--python", script, "--"]
    done = subprocess.run([*command, *map(str, args)], stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                          encoding="utf-8", errors="replace")       # which Blender writes on every system
    if done.returncode:
        raise RoomError(f"Blender could not run {os.path.basename(script)}:\n"
                        + "\n".join(done.stdout.splitlines()[-15:]))
    return done.stdout


def scene_bytes(path, blender=None, bake=None, detail=None, least=None, script="room_blend.py"):
    """A scene's .glb bytes: the file's own, or a .blend's as the script here exports it."""
    if not path.lower().endswith(".blend") and (bake or detail is not None or least is not None):
        raise RoomError("--bake, --detail and --least need the .blend: a .glb has its light in it already")
    if not os.path.exists(path):
        raise RoomError(f"{path}: no such file")
    if not path.lower().endswith(".blend"):
        with open(path, "rb") as f:
            return f.read()
    script = os.path.join(os.path.dirname(os.path.abspath(__file__)), script)
    with tempfile.TemporaryDirectory() as folder:
        out = os.path.join(folder, "scene.glb")
        args = [out]
        for option, value in (("--bake", bake or None), ("--detail", detail), ("--least", least)):
            args += [option, value] if value is not None else []
        said = run_blender(blender, script, args, scene=path)
        for line in said.splitlines():      # what the script has to say, among Blender's own lines
            if line.startswith(("baked: ", "sides: ", "note: ")):
                print(line)
        if not os.path.exists(out):
            raise RoomError("Blender wrote no scene:\n" + "\n".join(said.splitlines()[-15:]))
        with open(out, "rb") as f:
            return f.read()


def _finish(args, data, start, ones):
    """The walk check's lines, and the plan when one is asked for. True when it can be played."""
    room, reached, lines, problems = check(data, start, ones)
    for line in lines:
        print(line)
    if args.plan:
        walk.picture(room, reached, start, args.plan)
    for problem in problems:
        print(f"problem: {problem}", file=sys.stderr)
    return not problems


def _start_of(args):
    if args.start is None:
        return None
    if not all(map(math.isfinite, args.start)):
        raise RoomError("--start takes four numbers: x, height, z and the way the player faces")
    return tuple(args.start[:3]), args.start[3]


def command_room(args, ones):
    """`models.py room`. True when the room can be played."""
    name = args.name or os.path.splitext(os.path.basename(args.output))[0]
    scene = scene_bytes(args.scene, args.blender, args.bake, args.detail, args.least)
    data, report = build(scene, name, ones, args.cell, args.texture_size)
    if args.start is not None:
        report["start"] = _start_of(args)
    os.makedirs(os.path.dirname(args.output) or ".", exist_ok=True)
    with open(args.output, "wb") as f:
        f.write(data)
    print(f"{name}: {report['triangles']} triangles in {report['strips']} strips, {report['vertices']} vertices, "
          f"{len(report['textures'])} textures ({sum(n for _, n in report['textures'])} bytes), "
          f"{len(report['things'])} things, {report['bytes']} bytes")
    for note in report["notes"]:
        print(f"note: {note}")
    for line in script_lines(report):
        print(f"script: {line}")
    return _finish(args, data, report["start"], ones)


def command_walk(args, data, ones):
    """`models.py walk`. True when the player can get to everything there is to touch."""
    return _finish(args, data, _start_of(args), ones)
