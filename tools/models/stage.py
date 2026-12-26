"""Build a battle stage of your own: a glTF scene written as the two files a battle has for the
place it is fought in, with nothing of a disc file in them (`models.py stage`,
docs/modding/stages.md):

  battle/sNNN.sml  the stage's pieces, a model file each, with their pictures
  battle/sNNN.sst  what each piece does, the light on the fighters, and the board they stand on

The stage's middle is at 0, 0, its floor at height 0, y is up and one unit is one of the
game's: the fighters stand within 75 units of the middle, the party toward +z (the south, -y
in Blender) and the enemies toward -z. The camera has no test for walls. The one that shows
the whole fight comes as far as 150 out, and the player turns it to any side and lowers it to
20 high, so what stands upright belongs 155 out, or steps aside.

The scene is drawn as a room's is (room.py): a surface is its texture times its material's
colour times its vertex colours. Custom properties say the rest, on an object or on one it
hangs under:

  - `piece`: the name of the piece it belongs to. Without it, an object that has one of the
    properties below is a piece of its own, and what has none of them is the court itself.
  - `side`: "north", "south", "east", "west" or "top", for a wall (or a ceiling): it fades as the
    camera backs into it, and is gone once the camera is behind it. It stands where its innermost
    point is, or as many units from the middle as its `plane` says.
  - `sky`: 1 for what the battle's light leaves alone, as a sky, a far view or a flame.
  - `turn`: the seconds in which it turns once round the object's own origin (or three numbers,
    about x, y and z; 0 for none, below 0 for the other way), to the nearest the game can do.
  - `bob`: (how far, in how many seconds) it goes up and down.
  - `scroll`: (across, up) how far its picture runs over it in a second, in pictures.

`light` is an empty whose arrow points the way the light on the fighters falls, with `ambient`
(red, green, blue: what they get without it, 0 to 1). `colour` is the light's own, 0 to 1 too;
without it the light is as strong as shows the court as Blender does. `blocked` (blocked.001,
...) are boxes over cells of the board where nobody can stand.
"""

import math
import os
import re
import struct
from collections import Counter

import numpy as np

import gltf_export
import gltf_import
import mld_check
import mld_write
import ninja
import ninja_write as nw
import new_model
import room
from stage_names import A_LAMP, BLOCKED, COURT, FIGHT, LIGHT, LOWEST, SAYS, around, piece_of, places

SIDES = {"east": 0, "west": 1, "south": 2, "north": 3, "top": 4}    # battle_stage_edge_approach_factor's
AXIS = {"east": (0, 1), "west": (0, -1), "south": (2, 1), "north": (2, -1), "top": (1, 1)}
# The object type of a piece (battle_stage_object_create), by whether the battle's light falls on it.
STILL = {True: 1, False: 6}
FADING = {True: {"east": 2, "west": 3, "south": 4, "north": 5, "top": 13},
          False: {"east": 9, "west": 10, "south": 11, "north": 12, "top": 14}}
PLAIN = 2                       # a piece's drawing mode: one texture stage and no highlight
SCROLL_KIND = "chgptnmat"       # texture coordinates in 1/256, the steps the game scrolls by
RUN = 256.0                     # those steps, in a picture
REPEATS = 127                   # of a picture that runs: the game counts its steps in 16 bits
FRAMES = 30.0                   # a battle's frames a second
WHOLE_TURN = 65536.0            # of the game's angles, of which it turns a piece a whole number a frame
LARGEST = 100000.0              # of a custom property's numbers
LAST_STAGE = 255
FADES = 150                     # the first stage whose walls the port lets fade (SKIES_FIRST_MOD_STAGE)
OWN = {*SAYS, "piece", "ambient", "colour", "detail"}       # the custom properties that say something here
# The stages that the game's own code knows by number, for another shot at the start, another way to
# draw, or walls that fade in another way (battle_camera.c, stage_effects.c, stage_objects.c).
KNOWN = {1, 2, 3, 6, 15, 16, 26, 30, 31, 32, 53, 62, 63, 70, 71, 73, 75, 110, 113, 116, 120, 128, 129, 130, 137,
         146, 147, 148, 149}

CELLS, CELL_SIZE, FIRST_CELL = 9, 15.0, -75.0       # cell n lies about 15 n - 75 (battle_board_create_grid_piece)
# Where fights begin: the party's four places, and the enemies' in the fights of the pagoda and of
# Sky Sanctum, (column, row).
STARTS = ((4, 8), (6, 8), (3, 7), (7, 7), (5, 2), (3, 3), (7, 3), (3, 2), (7, 2), (5, 3), (2, 3), (8, 3))

# The camera that shows the whole fight is asked for what hides it: at so many places round, for lines to these marks.
VIEWS = 64
MARKS = np.array([(x, 10.0, z) for x in (-45.0, -15.0, 15.0, 45.0) for z in (-45.0, -15.0, 15.0, 45.0)])
WINDS = ("south", "south-east", "east", "north-east", "north", "north-west", "west", "south-west")

FALLING, AMBIENT = (-0.4, -0.8, -0.45), (0.45, 0.45, 0.45)

# The commands of a .sst and the bytes each one's payload has (battle_stage_layout_command_buffer).
MODEL, LIGHTS, WAVES, SCROLL, TURN, STEP, BOB, FLIP, FACE, LIGHT_FADE, MOVE = 0, 1, 2, 3, 4, 6, 7, 8, 9, 10, 11
SIZES = {MODEL: 0x4C, LIGHTS: 0xD0, WAVES: 0x44, SCROLL: 0x08, TURN: 0x18, STEP: 0x10, BOB: 0x14, FLIP: 0x14,
         FACE: 0x0C, LIGHT_FADE: 0x18, MOVE: 0x18}
MOVING_TYPES = {7, 8, 15, 16, 17, 18, 19, 20}       # they play a motion of the model file
LIT_TYPES = {1, 2, 3, 4, 5, 7, 13, 15, 17, 18, 19, 20}      # the battle's light falls on them


class StageError(room.RoomError):
    pass


# --- the scene --------------------------------------------------------------------------------------


class Piece:
    """What moves, fades and is lit as one."""

    def __init__(self, name):
        self.name = name
        self.said = {}              # property -> (value, the object that says it)
        self.look = []              # (node index, matrix)
        self.pivot = np.zeros(3)

    def say(self, what, value, who, matrix):
        if what in self.said and self.said[what][0] != value:
            raise StageError(f"{who} and {self.said[what][1]} are of the piece {self.name}, and each has another "
                             f"`{what}`")
        if what not in self.said and what == "turn":
            self.pivot = matrix[:3, 3].copy()
        self.said.setdefault(what, (value, who))

    def get(self, what, default=None):
        return self.said[what][0] if what in self.said else default

    @property
    def lit(self):
        return not self.get("sky")


def _read(how, extras, name, who):
    """A custom property as room.py reads it, whose errors do not say whose it is."""
    try:
        return how(extras, name)
    except room.RoomError as e:
        raise StageError(f"{who}: {e}") from None


def _finite(values, name, who):
    if not all(abs(v) < LARGEST for v in values):       # nor is what is no number
        raise StageError(f"{who}: `{name}` cannot be {', '.join(f'{v:g}' for v in values)}")
    return tuple(float(v) for v in values)


def _several(extras, name, count, who):
    """A custom property of `count` numbers."""
    values = _read(room._numbers, extras, name, who)
    if len(values) != count:
        raise StageError(f"{who}: `{name}` takes {count} number{'s' * (count > 1)}")
    return _finite(values, name, who)


def _property_of(name, extras, who):
    """The value of one of a piece's properties, checked."""
    if name == "side":
        if not isinstance(extras[name], str) or extras[name] not in SIDES:
            raise StageError(f"{who}: `side` is one of {', '.join(SIDES)}, not {extras[name]!r}")
        return extras[name]
    if name == "sky":
        value = _read(room._property, extras, name, who)
        if value not in (0, 1):
            raise StageError(f"{who}: `sky` is 1, or 0 for none, not {value!r}")
        return bool(value)
    if name == "plane":
        value = _several(extras, name, 1, who)[0]
        if value < 0:
            raise StageError(f"{who}: `plane` is how far out to its side the wall stands, so it cannot be {value:g}")
        return value
    if name == "turn":
        values = _finite(_read(room._numbers, extras, name, who), name, who)
        if len(values) not in (1, 3):
            raise StageError(f"{who}: `turn` takes one number, or three")
        values = (0.0, *values, 0.0) if len(values) == 1 else values
        return values if any(values) else None
    return _several(extras, name, 2, who)


class Scene:
    """What each node of a glTF scene is to the stage."""

    def __init__(self, data):
        try:
            self.g = g = gltf_import.Glb(data)
        except ValueError as e:
            raise StageError(str(e)) from None
        if g.j.get("skins"):
            raise StageError("a stage cannot hold a mesh with an armature")
        self.pieces = {COURT: Piece(COURT)}
        self.light = None           # (the way it falls, colour or None, ambient)
        self.blocked = []           # ((x0, z0), (x1, z1), its name)
        self.notes = []
        scenes, shown = g.j.get("scenes"), g.j.get("scene", 0)
        if scenes and not 0 <= shown < len(scenes):
            raise StageError(f"the file shows its scene {shown}, and has {len(scenes)}")
        roots = scenes[shown].get("nodes", []) if scenes else [i for i in range(len(g.nodes)) if i not in g.parent]
        for i in roots:
            self._visit(i, np.identity(4), COURT)
        self.pieces = [p for p in self.pieces.values() if p.look or p.name == COURT]
        court = self.pieces[0]
        if not court.look:
            raise StageError("the scene has no floor: what is of no other piece is the court, and there is nothing "
                             "of it")
        if court.said:
            what, (_, who) = next(iter(court.said.items()))
            raise StageError(f"{who} is of the court, which stays as it is, and has a `{what}`: give it a `piece` "
                             "of its own")
        for piece in self.pieces:
            if "plane" in piece.said and "side" not in piece.said:
                raise StageError(f"{piece.said['plane'][1]}: a `plane` goes with a `side`")

    def _visit(self, i, above, piece, blocked=False):
        g = self.g
        node = g.nodes[i]
        name = node.get("name") or f"node{i}"
        world = above @ gltf_export.trs_matrix(*g.trs(i))
        extras = dict(node.get("extras") or {})
        self.notes += room.misplaced(g, node, name, extras, OWN)
        if LIGHT.match(name) and "mesh" not in node:
            if not self._is_lamp(node):         # a lamp of Blender's is named Light too; it is for a bake
                self._light(name, extras, world)
            elif {"ambient", "colour"} & set(extras):
                self.notes.append(f"{name}: {A_LAMP}")
        elif blocked or BLOCKED.match(name):
            blocked = True
            if "mesh" in node:
                points = [p for _, p, _, _, _, _ in room.mesh_triangles(g, i, world)]
                if not points:
                    raise StageError(f"{name}: it has no faces, so it blocks nothing")
                points = np.vstack(points)
                self.blocked.append((points.min(0)[[0, 2]], points.max(0)[[0, 2]], name))
        else:
            if "piece" in extras and not str(extras["piece"]).strip():
                raise StageError(f"{name}: `piece` takes a name")
            piece = piece_of(name, extras, piece)
            into = self.pieces.setdefault(piece, Piece(piece))
            for what in SAYS:
                if what in extras:
                    into.say(what, _property_of(what, extras, name), name, world)
            if "mesh" in node:
                into.look.append((i, world))
        for child in node.get("children", []):
            self._visit(child, world, piece, blocked)

    def _is_lamp(self, node):
        return any("KHR_lights_punctual" in (n.get("extensions") or {})
                   for n in (node, *(self.g.nodes[k] for k in node.get("children", []))))

    def _light(self, name, extras, world):
        if self.light is not None:
            raise StageError(f"{name}: a stage has one light")
        way = world[:3, :3] @ np.array([0.0, 1.0, 0.0])
        if np.linalg.norm(way) < 1e-9:
            raise StageError(f"{name}: its scale is 0, so its arrow points nowhere")
        way = way / np.linalg.norm(way)
        colour = _several(extras, "colour", 3, name) if "colour" in extras else None
        self.light = way, colour, _several(extras, "ambient", 3, name) if "ambient" in extras else AMBIENT


def light_of(scene):
    """(the way it falls, colour, ambient, what the court gets of it). Every corner of the
    court is lit as a level floor is, so that the light the scene has baked into it stays as
    it is, and still answers when a spell dims the stage."""
    way, colour, ambient = scene.light or (np.array(FALLING) / np.linalg.norm(FALLING), None, AMBIENT)
    down = -float(way[1])
    if down < 0.1:
        raise StageError("the light does not fall from above, so the floor would get none of it")
    if any(not 0.0 <= v <= 1.0 for v in (*ambient, *(colour or ()))):
        raise StageError("a light's `ambient` and its `colour` are 0 to 1")
    if colour is None:          # the game cuts one at 1 (battle_effect_channels_apply)
        colour = tuple(min((1.0 - a) / down, 1.0) for a in ambient)
    return [float(v) for v in way], [float(c) for c in colour], [float(a) for a in ambient], \
        [a + c * down for a, c in zip(ambient, colour)]


# --- the .sst ---------------------------------------------------------------------------------------


def model_record(kind, position=(0.0, 0.0, 0.0), mode=PLAIN):
    out = bytearray(SIZES[MODEL])
    struct.pack_into(">h", out, 0x18, kind)
    struct.pack_into(">3f", out, 0x1C, *position)
    struct.pack_into(">3f", out, 0x34, 1.0, 1.0, 1.0)
    out[0x44] = mode
    return bytes(out)


def light_list(way, colour, ambient):
    """The one light a stage has, and the entry that ends the list (battle_stage_lights_start_list)."""
    entry = bytearray(0x68)
    entry[0] = 4
    struct.pack_into(">h", entry, 0x02, 2)
    struct.pack_into(">3f", entry, 0x0C, *way)
    struct.pack_into(">6f", entry, 0x30, *colour, *ambient)
    struct.pack_into(">f", entry, 0x60, 1.0)
    end = bytearray(0x68)
    end[0] = 0xFF
    return bytes(entry + end)


def commands(items, after=b""):
    """One piece's entry: its commands [(type, payload)], and what follows them."""
    out = struct.pack(">I", len(items))
    for kind, payload in items:
        if len(payload) != SIZES[kind]:
            raise ValueError(f"a command of type {kind} has {SIZES[kind]} bytes, not {len(payload)}")
        out += struct.pack(">hhIII", kind, 0, 0, 0, 0)
    out += struct.pack(">hhIII", -1, 0, 0, 0, 0)
    return out + b"".join(payload for _, payload in items) + after


def movements(piece, scrolled):
    """The commands that move a piece, and what they do, in words. `scrolled` are the numbers
    of its nodes whose picture runs."""
    out, words = [], []
    if piece.get("turn"):
        axes = piece.get("turn")
        backward = any(v < 0 for v in axes)
        if backward and any(v > 0 for v in axes):
            raise StageError(f"the piece {piece.name} cannot turn one way about one axis and the other way about "
                             "another")
        if piece.get("bob") and (axes[0] or axes[2]):       # its height is its model's, so it would swing
            raise StageError(f"the piece {piece.name}: what goes up and down turns about y alone")
        steps = [round(WHOLE_TURN / (FRAMES * abs(v))) if v else 0 for v in axes]
        if any(v and not n for v, n in zip(axes, steps)):
            raise StageError(f"the piece {piece.name}: the slowest turn the game has takes {WHOLE_TURN / FRAMES:.0f} "
                             "seconds")
        # The game drops what is over a whole step, so half a step more is the same turn, for certain.
        seconds = [WHOLE_TURN / (FRAMES * (n + 0.5)) if n else 0.0 for n in steps]
        out.append((TURN, struct.pack(">hhI3fI", 0, 0, backward, *seconds, 0)))
        words.append("turns in " + " and ".join(f"{WHOLE_TURN / (FRAMES * n):.0f} s" for n in steps if n))
    if piece.get("bob"):
        far, seconds = piece.get("bob")
        if seconds < 0.1:
            raise StageError(f"the piece {piece.name}: `bob` takes how far and in how many seconds, 0.1 at least")
        out.append((BOB, struct.pack(">hhffII", 0, 0, far, 360.0 / (FRAMES * seconds), 0, 0)))
        words.append(f"goes {abs(far):g} up and down in {seconds:g} s")
    if piece.get("scroll"):
        u, v = piece.get("scroll")
        # A picture runs the other way than its coordinates, and these count from its top.
        steps = [int(round(RUN * s / FRAMES)) for s in (-u, v)]
        for wanted, step in zip((u, v), steps):
            if wanted and not step or abs(step) > RUN / 2:
                raise StageError(f"the piece {piece.name}: a picture that runs takes {FRAMES / RUN:.2f} to "
                                 f"{FRAMES / 2:.0f} of itself a second")
        out += [(SCROLL, struct.pack(">hHhh", 0, node, *steps)) for node in scrolled]
        across, up = (FRAMES / RUN * s for s in (-steps[0], steps[1]))
        words.append(f"its picture runs {across:.2f} across and {up:.2f} up a second")
    return out, words


def _may_run(piece, look, names, nodes):
    """The game moves the first faces of each node alone, all their corners by the same steps, and
    brings them back when one has come too far (chunk_edit_scroll_strip_texcoords)."""
    if len(look.faces) > 1:
        raise StageError(f"the piece {piece.name}: a picture that runs is the only one of its piece")
    if not names:
        raise StageError(f"the piece {piece.name}: `scroll` runs a picture, and it has none")
    runs = [v != 0 for v in piece.get("scroll")]
    for node in nodes:
        strips = [op for op in node.builder.ops if op[0] == "strip"]
        if len(strips) != 1:
            raise StageError(f"the piece {piece.name}: {look.triangles} triangles, and a picture that runs lies on "
                             "6,000 at most")
        spots = np.array([spot for _, strip in strips[0][3] for _, spot in strip])
        if max(np.ptp(spots, axis=0)[runs]) > REPEATS * RUN:
            raise StageError(f"the piece {piece.name}: a picture that runs repeats {REPEATS} times at most from one "
                             "end to the other")


def board_of(blocked, notes):
    """The 81 cells of the board, row by row: 1 where nobody can stand."""
    out = bytearray(CELLS * CELLS)
    for low, high, name in blocked:
        over = [(row, column) for row in range(CELLS) for column in range(CELLS)
                if all(a < FIRST_CELL + CELL_SIZE * (n + 1) < b for a, n, b in zip(low, (column, row), high))]
        if not over:
            notes.append(f"{name}: it is over the middle of no cell of the board, so it blocks none, and what is "
                         "named blocked is not drawn")
        for row, column in over:
            out[row * CELLS + column] = 1
    held = [start for start in STARTS if out[(start[1] - 1) * CELLS + start[0] - 1]]
    if held:
        raise StageError("fighters begin on blocked cells: " + ", ".join(f"column {c}, row {r}" for c, r in held))
    for who, rows in (("enemies'", range(0, 3)), ("party's", range(5, 7))):
        if all(any(out[(row + k // 3) * CELLS + column + k % 3] for k in range(9))
               for row in rows for column in range(CELLS - 2)):
            notes.append(f"the {who} side of the board has no free place three cells wide: the game tries places "
                         "for a body that size until one is free, for ever if there is none")
    return bytes(out)


# --- what the camera sees ----------------------------------------------------------------------------


def _solid(g, look, node, matrix):
    """The faces of a node that hide what is behind them, on the stage: (n, 3, 3)."""
    return np.concatenate([np.zeros((0, 3, 3)), *(
        p[t] for material, p, _, _, _, t in room.mesh_triangles(g, node, matrix)
        if look.surfaces[material].layer != "clear")])


def sides_seen(eyes, faces):
    """Which faces show one of the eyes their front, and which their back."""
    a = faces[:, 0]
    out = np.cross(faces[:, 1] - a, faces[:, 2] - a)
    out /= np.maximum(np.linalg.norm(out, axis=1, keepdims=True), 1e-12)
    before = out @ eyes.T - (out * a).sum(1)[:, None]
    return (before > 0.01).any(1), (before < -0.01).any(1)


def hidden(eyes, faces):
    """For each eye, which faces' fronts are across lines from it to the fighters, and whether they
    cut a quarter of the lines."""
    a, u, v = faces[:, 0], faces[:, 1] - faces[:, 0], faces[:, 2] - faces[:, 0]
    out = np.cross(u, v)
    size = np.maximum((out * out).sum(1, keepdims=True), 1e-12)
    along, up = np.cross(v, out) / size, np.cross(out, u) / size        # how far along u and v a point is
    for eye in eyes:
        way, off = MARKS - eye, eye - a
        before, toward = (off * out).sum(1), way @ out.T
        with np.errstate(divide="ignore", invalid="ignore"):
            at = -before / toward
            s, t = ((off * axis).sum(1) + at * (way @ axis.T) for axis in (along, up))
            cut = (before > 0) & (toward < 0) & (at < 1) & (s >= 0) & (t >= 0) & (s + t <= 1)
        yield cut.any(0), 4 * int(cut.any(1).sum()) >= len(MARKS)


def before(eyes, stands):
    """The eyes that a piece is there for. One that steps aside, which `stands` (axis, sign, how far
    out), has faded for those behind it, and is gone 2.5 further out (battle_stage_edge_approach_factor)."""
    if stands is None:
        return eyes
    axis, sign, plane = stands
    return eyes[eyes[:, axis] * sign <= plane]


def in_the_way(objects, stands, moves):
    """A note on what of a piece hides the fighters from the camera that shows them all, or None.
    `objects` are (name, faces), and what `moves` cannot step aside."""
    eyes = np.array([place for far in FIGHT for up in (far, (far + LOWEST) / 2, LOWEST)
                     for place in around((far, up), VIEWS)])
    count, eyes = len(eyes), before(eyes, stands)
    faces = np.concatenate([np.zeros((0, 3, 3)), *(f for _, f in objects)])
    whose = np.repeat(np.arange(len(objects)), [len(f) for _, f in objects])
    low, high = faces.min(1), faces.max(1)
    near = (high[:, 1] > MARKS[0, 1]) & (low[:, [0, 2]] < FIGHT[-1]).all(1) & (high[:, [0, 2]] > -FIGHT[-1]).all(1)
    if not near.any():
        return None
    times, first, found = np.zeros(len(objects), int), None, 0
    for eye, (across, much) in zip(eyes, hidden(eyes, faces[near])):
        if much:
            first, found = eye if first is None else first, found + 1
            times += np.bincount(whose[near][across], minlength=len(objects)) > 0
    if 100 * found < count:         # a thin post close to the eye, now and then
        return None
    names = [objects[k][0] for k in np.argsort(-times, kind="stable") if times[k]]
    wind = WINDS[round(math.degrees(math.atan2(first[0], first[2])) / 45.0) % 8]
    return (f"{', '.join(names[:3])}{' and more' * (len(names) > 3)}: in the way of the camera that shows the whole "
            f"fight at {found} of {count} places, as in the {wind}, {np.hypot(first[0], first[2]):.0f} out and "
            f"{first[1]:.0f} high" + (", where the piece has not stepped aside" if stands else "")
            + ". Put it 155 out" + ("" if stands or moves else ", or give it a `side`"))


# --- the stage ---------------------------------------------------------------------------------------


def _in_order(pieces):
    """The court first, whose entry holds the light and the board; the sky and such last, so that
    what stands before them is drawn already and hides them at no cost. Each kind goes by name: the
    see-through faces of pieces that stand still are all as far off as the stage's middle, and the
    game then draws them in this order (deferred_register_list)."""
    return pieces[:1] + sorted(pieces[1:], key=lambda p: (not p.lit, p.name))


def build(data, number, largest=room.MAX_TEXTURE, turned=True):
    """(.sml bytes, .sst bytes, report) of the stage in a .glb. `turned` when stage_blend.py wrote
    it, which has turned round what was drawn inside out."""
    scene = Scene(data)
    g = scene.g
    way, colour, ambient, falls = light_of(scene)
    report = {"pieces": [], "notes": scene.notes, "triangles": 0, "strips": 0, "vertices": 0, "textures": {}}
    if number in KNOWN:
        report["notes"].append(f"the game's own code treats stage {number} in a way of its own; another number is "
                               "safer")
    elif number < FADES and any("side" in piece.said for piece in scene.pieces):
        report["notes"].append(f"the walls of a stage below {FADES} do not fade: each is whole until the camera is "
                               "behind it, and gone then")
    if max(abs(f - 1.0) for f in falls) > 0.02:
        report["notes"].append("the light shows the court at " + ", ".join(f"{f:.2f}" for f in falls)
                               + " of its red, green and blue")
    models, entries = [], []
    # The game keeps one picture of each name, whichever piece brings it, so the pieces share a list of them.
    textures = room.Textures(g, f"s{number:03d}", largest)
    for piece in _in_order(scene.pieces):
        look = room.Look(g, textures, SCROLL_KIND if piece.get("scroll") else room.ROOM_KIND, piece.lit)
        place = np.array([piece.pivot[0], 0.0 if piece.get("bob") else piece.pivot[1], piece.pivot[2]])
        side, stands, moves = piece.get("side"), None, bool(piece.get("turn") or piece.get("bob"))
        if side is not None:
            if moves:
                raise StageError(f"the piece {piece.name}: what steps aside for the camera cannot move")
            axis, sign = AXIS[side]
            plane = piece.get("plane")
            told = plane is not None
            if not told:
                plane = min((float((p[np.unique(t)][:, axis] * sign).min()) for node, m in piece.look
                             for _, p, _, _, _, t in room.mesh_triangles(g, node, m)), default=0.0)
            place[axis] = plane * sign
            stands = axis, sign, plane
            seen = len(before(np.array(places()), stands))
            if 4 * seen < len(places()):        # it stands beyond the fighters, so it would never be in their way
                raise StageError(f"the piece {piece.name}: its `side` is {side} and it stands {plane:g} out to "
                                 f"there, so the camera would see it from {seen} of {len(places())} places. Give it "
                                 "the `side` that it is on" + ("" if told else ". If that is it, and only a part of "
                                 "the piece reaches in so far, say by `plane` how far out the wall or the ceiling "
                                 "itself stands"))
        shift = np.identity(4)
        shift[:3, 3] = -place
        for node, matrix in piece.look:
            look.add(node, shift @ matrix)
        if not look.faces:
            raise StageError(f"the piece {piece.name} has nothing to draw")
        eyes = before(np.array(places()), stands)
        objects = [(g.nodes[node].get("name", "?"), _solid(g, look, node, matrix)) for node, matrix in piece.look]
        for name, faces in objects:
            front, back = sides_seen(eyes, faces)
            if not turned and back.any() and not front.any():
                report["notes"].append(f"{name}: the camera sees only the backs of its faces, and the game does not "
                                       "draw those. Turn them round, or give the .blend, whose faces the tool turns")
        note = in_the_way(objects, stands, moves)
        report["notes"] += [note] if note else []
        for faces in look.faces.values():
            for k, (surface, pos, nrm, uv, colours, tris) in enumerate(faces):
                if piece.lit:
                    nrm = np.tile([0.0, 1.0, 0.0], (len(pos), 1))
                if surface.layer == "clear":        # drawn from both sides, but what is turned away comes first
                    front, back = sides_seen(eyes - place, pos[tris])
                    tris = np.where((back & ~front)[:, None], tris[:, ::-1], tris)
                faces[k] = surface, pos, nrm, uv, colours, tris
        names = []
        tree = look.tree(names, cell=math.inf)      # a stage is in sight as a whole
        # The game goes to a piece's model over a root and a child, without asking whether they are there.
        middle = nw.WNode(0, (0.0, 0.0, 0.0), (0, 0, 0), (1.0, 1.0, 1.0))
        middle.children, tree.children = tree.children, [middle]
        new_model.identity_flags([tree, middle])
        scrolled = [2 + k for k in range(len(middle.children))]
        if piece.get("scroll"):
            _may_run(piece, look, names, middle.children)
        model = mld_write.Model(nw.njcm([tree]), nw.njtl([(n, 0) for n in names]))
        record = mld_write.Record(re.sub(r"[^ -~]", "_", piece.name)[:0x1F], 0, params=room.PARAMS, models=[model],
                                  textures=names)
        models.append(mld_write.write([record], [entry for entry in textures.entries if entry[0] in names]))
        kind = STILL[piece.lit] if side is None else FADING[piece.lit][side]
        motions, words = movements(piece, scrolled)
        items = [(MODEL, model_record(kind, [float(v) for v in place])), *motions]
        if not entries:
            items.append((LIGHTS, light_list(way, colour, ambient)))
            report["board"] = board_of(scene.blocked, report["notes"])
        entries.append(commands(items, b"" if entries else report["board"]))
        words = ["unlit"] * (not piece.lit) + [f"steps aside to the {side}"] * (side is not None) + words
        report["pieces"].append((piece.name, look.triangles, words))
        report["notes"] += look.notes
        report["triangles"] += look.triangles
        report["strips"] += look.strips
        report["vertices"] += sum(n.count for n in middle.children)
    report["notes"] += textures.notes
    report["notes"] += [f"{t}: {was[0]} by {was[1]} made {now[0]} by {now[1]}" for t, was, now in textures.resized]
    report["textures"] = {name: len(image) for name, image in textures.entries}
    sml, sst = (nw.archive([(k, _whole(one)) for k, one in enumerate(held)]) for held in (models, entries))
    wrong = faults(sml, sst)
    if wrong:
        raise StageError("the game could not use the files this makes:\n" + mld_check.summary(wrong))
    report["bytes"] = len(sml), len(sst)
    return sml, sst, report


def _whole(member):
    """A member with its end at a multiple of 32, which the next one begins at."""
    return member + bytes(-len(member) % 32)


# --- would the game take it? --------------------------------------------------------------------------


def members(data):
    """The members of a battle archive, as battle_stage_load_models_and_buffers finds them."""
    if len(data) < 8:
        raise StageError("the file is cut short")
    _, _, count, last = struct.unpack_from(">4h", data)
    if count <= 0 or count > 0xFF or last != -1 or len(data) < 8 + 0x10 * count:
        raise StageError("it is no battle archive")
    out = []
    for k in range(count):
        key, offset, size, _ = struct.unpack_from(">iIIi", data, 8 + 0x10 * k)
        if key != k:
            raise StageError(f"entry {k} has the key {key}")
        if (k == 0 and offset != 8 + 0x10 * count) or offset % 8 or offset + size > len(data):
            raise StageError(f"entry {k} is at {offset:#x}, {size:#x} bytes long, in a file of {len(data):#x}")
        out.append(data[offset:offset + size])
    return out


def _command_list(entry):
    """[(type, payload)] of one entry of a .sst, and where its payloads end."""
    count = struct.unpack_from(">I", entry)[0]
    if not 0 < count <= 0xFF or len(entry) < 4 + 0x10 * (count + 1):
        raise StageError(f"it has {count} commands")
    at, out = 4 + 0x10 * (count + 1), []
    for k in range(count + 1):
        kind = struct.unpack_from(">h", entry, 4 + 0x10 * k)[0]
        if k == count:
            if kind != -1:
                raise StageError("its list of commands has no end")
        elif kind not in SIZES:
            raise StageError(f"a command of type {kind}, which there is not")
        else:
            out.append((kind, entry[at:at + SIZES[kind]]))
            at += SIZES[kind]
    if at > len(entry):
        raise StageError("its commands run past its end")
    return out, at


def _piece_faults(file, kind):
    """Faults of one piece's model file, for its object type."""
    if len(file.records) != 1:
        yield f"{len(file.records)} records, and the game takes one"
        return
    record = file.records[0]
    if kind not in range(1, 21):
        yield f"an object of type {kind}, which there is not"
    elif kind in MOVING_TYPES and not record.motions:
        yield f"an object of type {kind} and no motion for it"
    if not record.models or record.models[0] is None or record.models[0].model is None:
        yield "no model"
        return
    nodes = record.models[0].model.nodes
    if len(nodes) < 3 or nodes[1].parent != 0 or nodes[2].parent != 1:
        yield "its model does not hang on a root and a child"
        return
    lit = kind in LIT_TYPES
    for k, node in enumerate(nodes):
        if node.model is None:
            continue
        kinds = {chunk.type for chunk in node.model.vertex_chunks}
        if lit and not kinds <= {0x29, 0x2A, 0x2C}:
            yield f"node {k} is lit and its corners have no normals"
        first = node.model.vertex_chunks[0] if node.model.vertex_chunks else None
        if not lit and k == 2 and first is not None and first.type != 0x23:
            yield f"node {k}: what no light falls on has corners of kind 0x23 here"


def faults(sml, sst):
    """What is wrong with a stage's two files, as sentences."""
    try:
        models, entries = members(sml), members(sst)
    except StageError as e:
        return [str(e)]
    out = []
    if len(entries) < len(models):
        out.append(f"{len(models)} models and commands for {len(entries)}")
    held, lights = {}, 0
    for k, entry in enumerate(entries):
        try:
            items, end = _command_list(entry)
        except StageError as e:
            out.append(f"piece {k}: {e}")
            continue
        if items[0][0] != MODEL or Counter(kind for kind, _ in items)[MODEL] != 1:
            out.append(f"piece {k}: the first command, and it alone, is to show the model")
            continue
        lights += sum(kind == LIGHTS for kind, _ in items)
        for kind, payload in items:
            if kind == LIGHTS:
                if payload[0] != 4 or struct.unpack_from(">h", payload, 2)[0] != 2 or payload[0x68] < 0x80:
                    out.append(f"piece {k}: its light is not one light and an end")
            elif struct.unpack_from(">h", payload)[0] != 0 and kind != MODEL:
                out.append(f"piece {k}: a command for another record")
        if k == 0 and len(entry) < end + CELLS * CELLS:
            out.append("the board is missing")
        elif k == 0:
            board = entry[end:end + CELLS * CELLS]
            out += [f"a fighter's place, column {c}, row {r}, is blocked" for c, r in STARTS
                    if board[(r - 1) * CELLS + c - 1]]
        if k >= len(models):
            continue
        kind = struct.unpack_from(">h", items[0][1], 0x18)[0]
        # What no light falls on is a sky, and one may be as wide as it likes.
        limit = mld_check.SKY if kind in LIT_TYPES else None
        out += [f"piece {k}: {fault}" for fault in mld_check.faults(models[k], radius=limit)]
        try:
            file = ninja.ModelFile(models[k])
        except ninja.Malformed:
            continue
        out += [f"piece {k}: {fault}" for fault in _piece_faults(file, kind)]
        for texture in file.textures:
            if held.setdefault(texture.name.lower(), bytes(texture.image)) != bytes(texture.image):
                out.append(f"piece {k}: the picture {texture.name} is not the one another piece has by that name")
    if lights != 1:
        out.append(f"{lights} lists of lights, and a stage has one: without it the fighters are black")
    return out


def command_stage(args):
    """`models.py stage`: writes the stage's two files side by side."""
    folder, name = os.path.split(args.output)
    found = re.fullmatch(r"s(\d{3})\.sml", name, re.I)
    if not found or int(found[1]) > LAST_STAGE:
        raise StageError(f"{name}: a stage's file is named s000.sml to s{LAST_STAGE}.sml")
    scene = room.scene_bytes(args.scene, args.blender, args.bake, args.detail, args.least, "stage_blend.py")
    sml, sst, report = build(scene, int(found[1]), args.texture_size, not args.scene.lower().endswith(".glb"))
    os.makedirs(folder or ".", exist_ok=True)
    for ending, made in (("sml", sml), ("sst", sst)):
        with open(os.path.join(folder, f"s{found[1]}.{ending}"), "wb") as f:
            f.write(made)
    print(f"s{found[1]}: {report['triangles']} triangles in {report['strips']} strips, {report['vertices']} "
          f"vertices, {len(report['textures'])} textures ({sum(report['textures'].values())} bytes), "
          f"{len(report['pieces'])} pieces, {len(sml)} and {len(sst)} bytes")
    for piece, triangles, words in report["pieces"]:
        print(f"piece: {piece}, {', '.join([f'{triangles} triangles', *words])}")
    if any(report["board"]):
        print("board: nobody can stand on the cells marked #, the north at the top")
        for row in range(CELLS):
            print("       " + "".join(".#"[b] for b in report["board"][row * CELLS:][:CELLS]))
    for note in report["notes"]:
        print(f"note: {note}")
