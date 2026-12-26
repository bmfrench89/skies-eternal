"""What comes out of Blender's materials, for room_blend.py, which runs inside Blender
(docs/modding/rooms.md, "What a material may be").

A file holds of a surface's colour a plain one, the mesh's paint and a picture, each once,
multiplied, and of its alpha the same. Blender's exporter looks for that among a material's
nodes and passes over the rest without a word. So this goes through the nodes the way the
exporter does (io_scene_gltf2, blender/exp/material), and says what is lost.
"""

import os

import bpy
import numpy as np

LIGHTS = {"BSDF_PRINCIPLED": ("Emission Color", "Emission Strength"), "EMISSION": ("Color", "Strength")}
MIXES = {"MIX_SHADER", "ADD_SHADER"}
PAINT = {"VERTEX_COLOR", "ATTRIBUTE"}
QUIET = {"TEX_IMAGE", "RGB", "VALUE", "MAPPING", "TEX_COORD", "UVMAP", *PAINT}      # no news in a note
OTHERS = ("gltf material output", "gltf settings")          # the exporter's own groups, for what the game has not
BAKE = ". Bake what it shows to a picture first"
SHOWN = {}                  # material: Shown


def has_nodes(material):
    return material is not None and material.node_tree is not None and getattr(material, "use_nodes", True)


def typed(socket):
    """The value that stands in an input itself, or None."""
    return None if socket.is_linked else socket.default_value


def exports(image):
    """Whether the exporter gets by a picture. It stops at one of UDIM tiles where a tile is not a file."""
    path = bpy.path.abspath(image.filepath, library=image.library)
    return image.source != "TILED" or all(os.path.isfile(path.replace("<UDIM>", str(tile.number)))
                                          for tile in image.tiles)


def simplify(material, engine):
    """Have a material's nodes say one thing to all who read them. The exporter asks neither for which
    engine an output is nor which way a mix goes nor what is the same all over, nor, before Blender 5.2,
    what is muted or has no effect."""
    tree = material.node_tree
    end = tree.get_output_node(engine)
    for node in [node for node in tree.nodes if node.type == "OUTPUT_MATERIAL" and node != end]:
        tree.nodes.remove(node)
    if end is not None:
        end.target, end.is_active_output = "ALL", True
    trees = [(tree, ())]
    for tree, groups in trees:      # the list grows on the way
        for link in [link for link in tree.links if link.is_muted or not link.is_valid]:    # such as in a circle
            tree.links.remove(link)
        for node in list(tree.nodes):
            if node.type == "GROUP" and not node.mute and not opened(material, tree, node):
                continue
            if node.mute or node.type == "GROUP_OUTPUT" and not node.is_active_output:
                ways = [(way.from_socket, way.to_socket) for way in node.internal_links]
            elif node.type == "MIX_SHADER" and typed(node.inputs[0]) in (0.0, 1.0):      # it is all one surface
                ways = [(node.inputs[1 + int(typed(node.inputs[0]))], node.outputs[0])]
            elif node.type == "MATH" and node.operation == "MULTIPLY" and 1.0 in map(typed, node.inputs[:2]):
                ways = [(node.inputs[1 - [*map(typed, node.inputs[:2])].index(1.0)], node.outputs[0])]
            else:
                if node.type == "TEX_IMAGE" and node.image and not exports(node.image):
                    print(f"note: picture {node.image.name}: Blender's exporter takes UDIM tiles from files alone, "
                          "and these are packed or gone. It is left out")
                    node.image = None
                continue
            for came, went in ways:
                for into in [link.to_socket for link in went.links]:
                    if came.is_linked:
                        tree.links.new(came.links[0].from_socket, into)
                    elif came.type == into.type != "SHADER":
                        into.default_value = came.default_value
            tree.nodes.remove(node)
        trees += [(node.node_tree, (*groups, node)) for node in tree.nodes if node.type == "GROUP"]
    for tree, groups in trees:
        for node, socket in [(node, socket) for node in tree.nodes for socket in node.inputs if socket.is_linked]:
            if socket.type in ("RGBA", "VALUE") or node.type == "MAPPING" and socket.name != "Vector":
                same = value(socket, groups)
                if same is not None:
                    tree.links.remove(socket.links[0])
                    socket.default_value = same


def opened(material, tree, node):
    """Have a group's nodes be this one node's own, so that they can be changed for it. Whether there is
    a group left to look into."""
    inside = node.node_tree
    if inside and inside.name.lower().startswith(OTHERS):       # with one of these it reads other nodes than it shows
        tree.nodes.remove(node)
    elif not inside or inside.is_missing or not any(each.type == "GROUP_OUTPUT" for each in inside.nodes):
        print(f"note: material {material.name}: its node group {inside.name if inside else node.name} is empty, or "
              "of a file that is not there, and is left out")
        tree.nodes.remove(node)
    else:
        if inside.users > 1:
            node.node_tree = inside.copy()
        if not any(each.type == "GROUP_INPUT" for each in inside.nodes):        # nothing comes in
            for link in [link for socket in node.inputs for link in socket.links]:
                tree.links.remove(link)
        return True
    return False


# --- the way back through the nodes --------------------------------------------------------------------


def source(socket, groups=()):
    """Where an input's value comes from, behind groups and reroutes: the output of a node, and the
    groups that is in. Where there is none, the third is the input that has a value of its own."""
    been = set()
    while socket.is_linked and (socket, groups) not in been:        # nodes can run in a circle
        been.add((socket, groups))
        used, inside, on = socket.links[0].from_socket, groups, ()
        if used.node.type == "REROUTE":
            on = used.node.inputs
        elif used.node.type == "GROUP" and used.node.node_tree:
            inside = (*groups, used.node)
            on = [i for end in used.node.node_tree.nodes if end.type == "GROUP_OUTPUT" and end.is_active_output
                  for i in end.inputs if i.identifier == used.identifier]
        elif used.node.type == "GROUP_INPUT" and groups:
            inside = groups[:-1]
            on = [i for i in groups[-1].inputs if i.identifier == used.identifier]
        if not on:
            return used, groups, None
        socket, groups = on[0], inside
    return None, groups, socket


def behind(used, groups, ends=()):
    """An output and all that its value comes through, the nearest first, each with the groups it is in.
    It does not go on behind a node whose type is one of `ends`."""
    out = [(used, groups)] if used is not None else []
    been = {(used.node, groups) for used, groups in out}
    for used, groups in out:        # the list grows on the way
        for socket in used.node.inputs if used.node.type not in ends else ():
            on, inside, _ = source(socket, groups)
            if on is not None and (on.node, inside) not in been:
                been.add((on.node, inside))
                out.append((on, inside))
    return out


def pictures(socket, groups):
    """The Image Textures whose colours or alphas an input's value comes from, the nearest first."""
    return [each for each in behind(*source(socket, groups)[:2], {"TEX_IMAGE"}) if each[0].node.type == "TEX_IMAGE"]


def value(socket, groups):
    """What an input has the same everywhere, or None."""
    used, _, own = source(socket, groups)
    if used is not None and used.node.type not in ("VALUE", "RGB"):
        return None
    own = own if used is None else used
    if own.type == socket.type:
        return own.default_value
    kinds = "VALUE", "RGBA", "VECTOR"
    if socket.type not in kinds or own.type not in (*kinds, "INT", "BOOLEAN"):
        return None
    # One kind of value turns into another as Blender has it.
    many = [*own.default_value] if own.type in ("RGBA", "VECTOR") else [float(own.default_value)] * 3
    if socket.type == "VALUE":
        return float(np.dot(many[:3], (0.2126, 0.7152, 0.0722) if own.type == "RGBA" else (1 / 3, 1 / 3, 1 / 3)))
    return many[:3] if socket.type == "VECTOR" else [*many[:3], 1.0]


def kind(used, part):
    """What the exporter takes an output for in the "Color" or the "Alpha" of a surface: "plain", "paint"
    or a "picture". None for anything else."""
    if used is None or used.node.type == ("VALUE" if part == "Alpha" else "RGB"):
        return "plain"
    node = used.node
    if node.type == "TEX_IMAGE" and used.identifier in (part, "Color"):     # its colour may be an alpha
        return "picture"
    if node.type in PAINT and used.identifier == part and \
            (node.type == "VERTEX_COLOR" or node.attribute_type == "GEOMETRY" and node.attribute_name):
        return "paint"
    return None


def product(socket, groups, part, deep=0):
    """What is multiplied to an input's value, as (kind, output, groups, value). The exporter looks behind
    a product that has something plain or paint on one side."""
    used, inside, _ = source(socket, groups)
    sides = ()
    if used is not None and deep < 9:
        node = used.node
        if part == "Alpha" and node.type == "MATH" and node.operation == "MULTIPLY":
            sides = node.inputs[:2]
        elif part == "Color" and node.type == "MIX" and node.data_type == "RGBA" and \
                node.blend_type == "MULTIPLY" and value(node.inputs[0], inside) == 1.0:
            sides = [i for i in node.inputs if i.type == "RGBA"]
    if any(kind(source(i, inside)[0], part) in ("plain", "paint") for i in sides):
        return [each for i in sides for each in product(i, inside, part, deep + 1)]
    return [(kind(used, part), used, inside, value(socket, groups))]


def edge(socket, groups):
    """The input that an Alpha cuts at a hard edge, in the ways the exporter knows, or None."""
    turned = False
    while True:
        used, groups, _ = source(socket, groups)
        if used is None or used.node.type != "MATH":
            return None
        how, sides = used.node.operation, used.node.inputs[:2]
        plain = [value(i, groups) is not None for i in sides]
        if how == "ROUND" and not turned:
            return sides[0], groups
        for way, k in (("GREATER_THAN", 1), ("LESS_THAN", 0)):      # x > edge, or edge < x
            if how == way and plain[k ^ turned]:
                return sides[k ^ turned ^ 1], groups
        if how != "SUBTRACT" or turned or value(sides[0], groups) != 1.0:
            return None
        socket, turned = sides[1], True                             # 1 - (x < edge), or 1 - (edge > x)


def laid(node, groups):
    """How a picture lies: by which UV map ("" for the active one) and moved how; and in words what of it
    a file cannot say."""
    odd = set() if node.projection == "FLAT" else {f"{node.projection.lower()} projection"}
    used, groups, _ = source(node.inputs["Vector"], groups)
    how, by = None, ""
    if used is not None and used.node.type == "MAPPING":
        way, inputs = used.node.vector_type, used.node.inputs
        _, turn, size = how = [value(inputs[name], groups) if name in inputs else (0.0, 0.0, 0.0)
                                   for name in ("Location", "Rotation", "Scale")]
        used, groups, _ = source(inputs["Vector"], groups)
        if None in how or way == "NORMAL" or any(turn[:2]) or way == "TEXTURE" and (
                0.0 in size[:2] or turn[2] and abs(size[0] - size[1]) > 1e-5):
            odd.add("Mapping")
        elif used is None:
            odd.add("a Mapping that has nothing to move")
        else:
            how = way, *map(tuple, how)
    for used, _ in behind(used, groups):
        if used.node.type == "UVMAP":
            by = used.node.uv_map
        elif used.node.type == "ATTRIBUTE" and used.node.attribute_type == "GEOMETRY" and \
                used.identifier == "Vector":
            by = used.node.attribute_name
        elif used.node.type != "TEX_COORD":
            odd.add("a second Mapping" if used.node.type == "MAPPING" else used.node.bl_label)
        elif used.identifier != "UV":
            odd.add(f"{used.name} coordinates")
    return (by, how), odd


# --- a material ---------------------------------------------------------------------------------------


def a(name):
    return f"{'an' if name[0] in 'AEIOU' else 'a'} {name}"


class Shown:
    """What comes out of a material, and in `lost`, in words, what does not."""

    def __init__(self, material):
        self.lost, self.maps, self.paints = [], set(), set()        # the UV maps and the paint it goes by
        self.glows, self.black = False, False       # drawn at its full colour; a light that gives none
        self.clear = ""             # "cut" at a hard edge, or clear in "part"
        self.fades = self.lent = False              # its Alpha is painted; and by that alone (lend)
        self.base = None            # the Base Color that is not shown, and the groups that is in
        # From 5.2 on the exporter takes the nodes as a render does: all groups opened, and what is plain
        # worked out.
        self.flat = bpy.types.InlineShaderNodes.from_material(material) if bpy.app.version >= (5, 2, 0) else material
        end = next((node.inputs["Surface"] for node in self.flat.node_tree.nodes
                    if node.type == "OUTPUT_MATERIAL" and node.is_active_output), None)
        if end is None or source(end)[0] is None:
            self.lost.append("it has no surface, and comes out white")
            return
        socket, groups, alpha, light_path = front(end)
        used, inside, _ = source(socket, groups)
        if used is not None and used.type == "RGBA":
            self.glows = True               # a colour that is a surface by itself
        else:
            if not (light_path and used is not None and used.node.type == "EMISSION"):
                used, inside = self.surface(end, used, material.get("effect_blend"))
                if used is None:
                    return
            bare, (socket, groups, alpha) = alpha, self.colour(used.node, inside, light_path)
            alpha = alpha or bare
        if alpha and front(end)[2]:
            mine, its = ({each[0].node.image for each in pictures(*side)[:1]} for side in ((socket, groups), alpha))
            if mine and mine != its:
                self.lost.append("it is mixed with a Transparent BSDF by something else than its picture's own "
                                 "alpha, and its picture is lost. Give it a Principled BSDF alone, and the factor of "
                                 "the mix to that one's Alpha")
        lies = self.held("colour", socket, groups, "Color")
        if alpha:
            self.see_through(alpha, lies)
            its = pictures(*alpha)[:1]
            if its and its[0][0].identifier == "Alpha" and bpy.app.version < (4, 5, 0) and \
                    not pictures(socket, groups):
                self.lost.append(f"the picture of its Alpha, {its[0][0].node.image.name}, comes out with its colours "
                                 "before Blender 4.5. Make them white")

    def surface(self, end, front, blend):
        """The shader that comes out, and the groups it is in: the first Emission, or else Principled BSDF."""
        every = [each for each in behind(*source(end)[:2]) if each[0].type == "SHADER"
                 and each[0].node.type not in MIXES]
        known = sorted((each for each in every if each[0].node.type in LIGHTS),
                       key=lambda each: each[0].node.type != "EMISSION")
        names = sorted({used.node.bl_label for used, _ in every})
        if not known:
            self.lost.append(f"its surface is {' and '.join(map(a, names))}, and comes out white. Give it a "
                             "Principled BSDF")
            return None, ()
        used, inside = known[0]
        added = front is not None and front.node.type == "ADD_SHADER"
        if len(known) == 1 and front == used:
            pass
        elif names == sorted({used.node.bl_label, "Transparent BSDF"}) and len(known) == 1:
            if not added:
                self.lost.append("it is mixed with a Transparent BSDF, which is lost, and comes out solid. Give it a "
                                 "Principled BSDF alone, and the factor of the mix to that one's Alpha")
            elif blend != "additive":
                self.lost.append("it is added to a Transparent BSDF, which is lost, and comes out solid. Give it the "
                                 "custom property effect_blend = additive")
        else:
            many = [*map(a, names), *([] if len(names) > 1 else ["another"] if len(known) > 1 else ["nothing"])]
            self.lost.append(f"it mixes {' with '.join(many)}, and does not come out like that{BAKE}")
        return used, inside

    def colour(self, node, groups, light_path):
        """The input that a shader's colour comes in by, the groups that is in, and its alpha."""
        colour, strength = (node.inputs[name] for name in LIGHTS[node.type])
        much, shade = value(strength, groups), value(colour, groups)
        self.glows = much != 0.0 and (shade is None or max(shade[:3]) > 0.0)
        if self.glows and (much is None or light_path and much != 1.0):
            self.lost.append(f"its Strength is {'behind a Light Path' if light_path else 'worked out with nodes'}, "
                             "and counts as 1")
        if node.type == "EMISSION":
            self.black = not self.glows
            return colour, groups, None
        if value(node.inputs["Transmission Weight"], groups) != 0.0:
            self.lost.append("its Transmission is lost, and it comes out solid. Lower its Alpha instead")
        # What gives light shows the light it gives, and its own picture where that has none (room.py).
        base = node.inputs["Base Color"]
        own, light = pictures(base, groups), pictures(colour, groups)
        if not self.glows or own and not light:
            return base, groups, (node.inputs["Alpha"], groups)
        self.base = base, groups
        if own and own[0][0].node.image not in (None, light[0][0].node.image):
            self.lost.append(f"it is drawn in the light it gives, and the picture of its Base Color, "
                             f"{own[0][0].node.image.name}, is lost{BAKE}")
        return colour, groups, (node.inputs["Alpha"], groups)

    def see_through(self, alpha, lies):
        """Look at an alpha. `lies` is how the picture of the colour lies."""
        hard = edge(*alpha)
        much = value(*alpha)
        self.clear = "cut" if hard or much == 0.0 else "" if much is not None and much >= 1.0 else "part"
        painted = self.painted      # its colour
        also = self.held("Alpha", *(hard or alpha), "Alpha")
        if not hard and much is None and bpy.app.version >= (5, 1, 0) and any(
                how == "plain" and each == 1.0 for how, _, _, each in product(*alpha, "Alpha")):
            self.lost.append("its Alpha is multiplied by 1, which the exporter takes for solid. Leave that out")
        under = pictures(*self.base)[:1] if self.base else ()       # which the file has it with
        if under or self.base:
            lies = laid(under[0][0].node, under[0][1])[0] if under else also
        if lies and also and lies != also:
            self.lost.append("the picture of its Alpha lies another way than the one of its colour, and comes out "
                             "laid like that")
        self.fades = self.painted
        self.lent = self.fades and painted and self.base is not None and \
            "paint" not in [each[0] for each in product(*self.base, "Color")]
        if self.fades and not painted:
            self.lost.append("its Alpha comes from a colour attribute and its colour does not. Then no paint of what "
                             "it is on comes out, nor any light. Multiply its colour by that attribute too")

    def held(self, what, socket, groups, part):
        """Look at what a colour or an alpha is made of, and return how its picture lies, if it has one."""
        parts = product(socket, groups, part)
        kinds = [each[0] for each in parts]
        for how, more in (("plain", "plain one"), ("paint", "colour attribute")):
            if kinds.count(how) > 1:
                self.lost.append(f"its {what} is multiplied by more than one {more}, and only one of them counts")
        self.painted = "paint" in kinds
        self.paints |= {used.node.layer_name if used.node.type == "VERTEX_COLOR" else used.node.attribute_name
                        for how, used, _, _ in parts if how == "paint"}
        found = pictures(socket, groups)
        if None in kinds:
            odd = {"several pictures"} if len(found) > 1 else set()
            for used, inside in [each[1:3] for each in parts if each[0] is None]:
                odd |= {each.node.bl_label for each, _ in behind(used, inside, {"TEX_IMAGE"})
                        if each.node.type not in QUIET}.difference(odd and {"Mix"})
                if used.node.type in QUIET:
                    odd.add(f"the {used.name} of {a(used.node.bl_label)}")
            self.lost.append(f"its {what} is worked out with {', '.join(sorted(odd))}, and "
                             + ("one bare picture comes out" if found else
                                f"it comes out {'solid' if part == 'Alpha' else 'white'}") + BAKE)
        return self.picture(*found[0], part) if found else None

    def picture(self, used, groups, part):
        """Look at a picture, and return how it lies."""
        node, image = used.node, used.node.image
        if image is None or not image.size[0]:
            self.lost.append("its Image Texture has no picture, and it comes out white" if image is None else
                             f"its picture {image.name} is not at {image.filepath or 'its place'}, and it comes "
                             "out white")
            return None
        # The colours of a file are sRGB's, and what is an alpha is taken as it is.
        space = image.colorspace_settings.name
        if used.identifier == "Color" and (space == "sRGB") == (part == "Alpha"):
            self.lost.append(f"its picture {image.name} is set to {space}, and comes out lighter or darker. Set its "
                             f"Color Space to {'Non-Color' if part == 'Alpha' else 'sRGB'}")
        if image.source == "TILED":
            self.lost.append(f"its picture {image.name} is of UDIM tiles, and may come out laid wrong. Make it one")
        if node.extension == "CLIP":
            self.lost.append("its picture is set to Clip, and outside of it the colours of its edge go on")
        lies, odd = laid(node, groups)
        if odd:
            self.lost.append(f"its picture is laid with {', '.join(sorted(odd))}, and comes out laid by the UV map "
                             "alone")
            return None
        self.maps |= {lies[0]} - {""}
        return lies


def unlit(used, groups):
    """Whether a surface is the first of the two mixes that front() is about, of a bare colour or an
    Emission: with an alpha before it, what Blender makes of a glTF material without light."""
    if used.node.type != "MIX_SHADER":
        return False
    by, over = (source(used.node.inputs[k], groups)[0] for k in (0, 2))
    return by is not None and by.node.type == "LIGHT_PATH" and by.identifier == "Is Camera Ray" and \
        over is not None and (over.type == "RGBA" or over.node.type == "EMISSION")


def front(socket, groups=()):
    """The input that the surface a camera sees comes in by, the groups that is in, its alpha, and whether
    it is behind a Light Path. The exporter knows two mixes: the one that shows the camera another surface
    than the light, and that of a Transparent BSDF with a bare colour, whose factor is an alpha."""
    alpha, light_path = None, False
    while True:
        used, inside, _ = source(socket, groups)
        if used is None or used.node.type != "MIX_SHADER":
            break
        way, one, other = used.node.inputs
        by, under, over = (source(each, inside)[0] for each in (way, one, other))
        if by is not None and by.node.type == "LIGHT_PATH" and by.identifier == "Is Camera Ray":
            light_path = True
        elif not alpha and not light_path and under is not None and under.node.type == "BSDF_TRANSPARENT" and \
                over is not None and (over.type == "RGBA" or unlit(over, source(other, inside)[1])):
            alpha = way, inside
        else:
            break
        socket, groups = other, inside
    return socket, groups, alpha, light_path


# --- the materials of what is drawn ---------------------------------------------------------------------


def shown(material):
    if material not in SHOWN:
        SHOWN[material] = Shown(material)
    return SHOWN[material]


def paints(mesh):
    """The names of the colour attributes that a mesh's materials ask for, whether it has them or not.
    Where one gives no name, that is the attribute with the camera icon."""
    here = mesh.color_attributes
    icon = here[here.render_color_index].name if 0 <= here.render_color_index < len(here) else ""
    asked = {name or icon for material in mesh.materials if has_nodes(material) for name in shown(material).paints}
    return sorted(asked - {""})


def glows(material):
    """Whether a material gives light of its own: it is drawn at its full colour."""
    return bool(has_nodes(material) and shown(material).glows)


def see_through(material):
    """Whether what lies behind a material shows, so that the game draws both its sides (room.Surface)."""
    if material is None:
        return False
    clear = shown(material).clear if has_nodes(material) else ""
    blend = material.get("effect_blend") or ("alpha" if clear else "opaque")
    return blend != "opaque" and (blend != "alpha" or clear != "cut")


def settle(looks):
    """Have the materials of what is drawn come out as a render shows them, where that can be, and say
    where it cannot. Of a mesh's colour attributes a file holds one: that which its materials show, or
    where none shows any, the active one."""
    used, notes = {}, {}
    for ob in looks:
        slots, faces = [slot.material for slot in ob.material_slots], np.zeros(len(ob.data.polygons), np.int32)
        ob.data.polygons.foreach_get("material_index", faces)
        for k in np.unique(np.minimum(faces, len(slots) - 1)) if slots else ():
            if has_nodes(slots[k]):
                used.setdefault(slots[k], []).append(ob)
    engine = "EEVEE" if "EEVEE" in bpy.context.scene.render.engine else "CYCLES"
    for material in used:
        simplify(material, engine)
        if shown(material).black:       # which the exporter takes for no light, and so for white
            tree = material.node_tree
            coal = tree.nodes.new("ShaderNodeBsdfPrincipled")
            coal.inputs["Base Color"].default_value = 0.0, 0.0, 0.0, 1.0
            tree.links.new(coal.outputs[0], tree.get_output_node("ALL").inputs["Surface"])
            del SHOWN[material]
    for material, objects in used.items():
        here = notes.setdefault(material.name, [])
        here += [what for what in shown(material).lost if what not in here]
        for names, held, what in ((shown(material).maps, "uv_layers", "UV map"),
                                  (shown(material).paints, "color_attributes", "colour attribute")):
            for name in sorted(names - {""}):
                without = [ob.name for ob in objects if name not in getattr(ob.data, held)]
                if without:
                    here.append(f"it goes by the {what} {name}, which {several(without)} does not have")
    for name in sorted(notes):
        for what in notes[name]:
            print(f"note: material {name}: {what}")
    torn = {}
    for ob in looks:
        here = ob.data.color_attributes
        names = [name for name in paints(ob.data) if name in here]
        if len(names) > 1:
            torn.setdefault(" and ".join(names), []).append(ob.name)
        if len(here):
            here.active_color_index = here.render_color_index = here.find(names[0]) if names else \
                max(here.active_color_index, 0)
            whole(ob.data)
    for names, objects in torn.items():
        print(f"note: {several(objects)}: its materials show the colour attributes {names}, and only the first of "
              "them comes out")


def whole(mesh):
    """Have a mesh's paint thin out only what is painted to be thin. A file's paint has an alpha, which
    counts whether the material asks for it or not."""
    keep = np.array([not has_nodes(each) or not shown(each).clear or shown(each).fades for each in mesh.materials]
                    or [True])
    slot, size = np.zeros(len(mesh.polygons), np.int32), np.zeros(len(mesh.polygons), np.int32)
    mesh.polygons.foreach_get("material_index", slot)
    mesh.polygons.foreach_get("loop_total", size)
    full, paint = np.repeat(~keep[np.minimum(slot, len(keep) - 1)], size), mesh.color_attributes.active_color
    colour = np.zeros(4 * len(paint.data), np.float32)
    paint.data.foreach_get("color", colour)
    colour = colour.reshape(-1, 4)
    if paint.domain == "POINT":         # which faces of other materials share
        corner = np.zeros(len(mesh.loops), np.int32)
        mesh.loops.foreach_get("vertex_index", corner)
        colour = colour[corner]
    if (colour[full, 3] == 1.0).all():
        return
    colour[full, 3] = 1.0
    name = paint.name
    mesh.color_attributes.remove(paint)
    mesh.color_attributes.new(name, "FLOAT_COLOR", "CORNER").data.foreach_set("color", colour.ravel())
    here = mesh.color_attributes
    here.active_color_index = here.render_color_index = here.find(name)


def lend():
    """Have the paint of what glows come out. The exporter looks for it behind the Base Color alone, which
    is not what such a material is drawn in, but what light that bounces off it takes on: so not before a bake."""
    for material, what in SHOWN.items():
        trees = [material.node_tree] if what.lent else []
        for tree in trees:
            trees += [node.node_tree for node in tree.nodes if node.type == "GROUP"]
            for node in tree.nodes:
                if node.type == "BSDF_PRINCIPLED" and node.inputs["Emission Color"].is_linked:
                    tree.links.new(node.inputs["Emission Color"].links[0].from_socket, node.inputs["Base Color"])


def several(names, faces=()):
    """The names of objects, those that differ in Blender's number alone as one, with how many
    there are of it and how many faces, if that is given."""
    alike, out = {}, []
    for k, name in enumerate(names):
        stem, dot, number = name.rpartition(".")
        alike.setdefault(stem if dot and number.isdigit() else name, []).append(k)
    for stem, which in alike.items():
        said = ([f"x{len(which)}"] if len(which) > 1 else []) + ([str(sum(faces[k] for k in which))] if faces else [])
        out.append((stem if len(which) > 1 else names[which[0]]) + (f" ({', '.join(said)})" if said else ""))
    return ", ".join(out)
