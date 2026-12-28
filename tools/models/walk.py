"""Walk a model file's floors with the game's own rule, to find out on a PC whether a room
can be played: where the player can get to from where they come in, and which things to
touch they can reach from there (`models.py walk`; `models.py room` does it to every room
it writes).

There are no walls in the game, only floors (docs/game/field-collision.md). The player
fits a place when there is floor under their centre and under two points 6.8 units ahead of
it and 4 to each side, each reached from the centre in steps of 1.7 units that rise or
fall no more than 3 (floor_probe_sample_points, src/game/field/player_change.c). A floor
asks one mesh at a time: the one the player stands on, then the ones it is linked to
(ground_floor_pool_position); and of one mesh, only the highest face over a point ever
answers.

This is that rule over a lattice of points, as the port's own pathfinding does it
(src/devtools/navigate.c). It does not know what a script does: a flight of stairs that a
scene opens later is closed here.
"""

import itertools
import math
from collections import namedtuple

import numpy as np

import gltf_export
import ground
import ninja

STEP = 3.0                              # the most one stride may rise or fall
STRIDE = 1.7
FEET = ((4.0, 6.8), (-4.0, 6.8))        # right and left of the centre, ahead of it
LATTICE = 2.0
HEADINGS = 16
# How far ahead of the player's centre a thing to touch may begin for A to reach it. The
# box they reach with is the game's own data; boxes 7 and 9.1 units ahead answered in the
# pagoda's rooms on the Thor.
REACH = 9.0
TALL = 12.0                             # of the player, about: a box above that is out of reach
EDGE = -0.01                            # triangle_contains_xz's tolerance: on the edge counts

BARRED = 0x4800                         # a face with both bits is no floor for the player
CEILING = 0x0400                        # a face the camera is held down to

Box = namedtuple("Box", "name key corners")         # eight points in the room's space
Reach = namedtuple("Reach", "position heading distance")


def record_matrix(position, rotation, scale):
    """Where a record's own space lies in the room: moved, turned about y, x, z (degrees),
    scaled (ground_test_position)."""
    x, y, z = (math.radians(a) for a in rotation)
    return (gltf_export.m_translate(position) @ gltf_export.m_rot("y", y) @ gltf_export.m_rot("x", x)
            @ gltf_export.m_rot("z", z) @ gltf_export.m_scale(scale))


class Mesh:
    """The floor of one record, asked as ground_grid_triangle_under is."""

    CELL = 8.0

    def __init__(self, record, triangles, ones):
        self.name = record.name
        self.key = record.key
        self.links = []
        self.faces = []
        self.cells = {}
        self.walked = False             # whether it has a face that is there to be walked on
        matrix = record_matrix(record.position, record.rotation, record.scale)
        for t in triangles:
            points = [(matrix @ [*p, 1.0])[:3] for p in t.corners]
            (ax, ay, az), (bx, by, bz), (cx, cy, cz) = points
            normal = np.cross(np.subtract(points[1], points[0]), np.subtract(points[2], points[0]))
            if normal[1] <= 0:
                continue                # no query finds a face that looks down
            code = ground.game_code(t.flags, ones) if ones else (BARRED if t.flags % 10 else 0)
            self.walked = self.walked or not (code & BARRED == BARRED or code & CEILING)
            face = (ax, az, bx, bz, cx, cz, -normal[0] / normal[1], -normal[2] / normal[1],
                    ay + (normal[0] * ax + normal[2] * az) / normal[1], code & BARRED == BARRED)
            index = len(self.faces)
            self.faces.append(face)
            low, high = np.min(points, axis=0), np.max(points, axis=0)
            for column in range(math.floor(low[0] / self.CELL), math.floor(high[0] / self.CELL) + 1):
                for row in range(math.floor(low[2] / self.CELL), math.floor(high[2] / self.CELL) + 1):
                    self.cells.setdefault((column, row), []).append(index)

    def height(self, x, z):
        """(height, barred) of the face that answers at a point, or None."""
        for index in self.cells.get((math.floor(x / self.CELL), math.floor(z / self.CELL)), ()):
            ax, az, bx, bz, cx, cz, px, pz, d, barred = self.faces[index]
            ax, az, bx, bz, cx, cz = ax - x, az - z, bx - x, bz - z, cx - x, cz - z
            if bx * az - ax * bz >= EDGE and cx * bz - bx * cz >= EDGE and ax * cz - cx * az >= EDGE:
                return px * x + pz * z + d, barred
        return None


class Room:
    """The floors and the things to touch of a model file."""

    def __init__(self, data, ones=None):
        self.file = ninja.ModelFile(data)
        self.meshes = []
        by_number = {}
        for record, floor_record in zip(self.file.records, ground.records(data)):
            floor = ground.floor_of(data, floor_record)
            if floor is None or not floor.triangles:
                continue
            mesh = Mesh(record, floor.triangles, ones)
            by_number[record.local_id] = mesh
            self.meshes.append(mesh)
            mesh.numbers = _words(self.file.reader, record.lists[0])
        for mesh in self.meshes:
            for number in mesh.numbers[:16]:
                if number not in by_number:
                    break               # ground_links_wire stops at the first it does not find
                mesh.links.append(by_number[number])
        self.boxes = [box for record in self.file.records for box in touch_boxes(record)]

    # --- the game's test ---

    def floor(self, mesh, x, z):
        """(mesh, height) of the floor under a point for somebody who stands on `mesh`."""
        for other in (mesh, *mesh.links):
            found = other.height(x, z)
            if found is not None:
                return None if found[1] else (other, found[0])
        return None

    def centre(self, mesh, x, y, z):
        """The player's centre moved to a point: the mesh and height there, or None."""
        found = self.floor(mesh, x, z)
        return found if found is not None and abs(found[1] - y) <= STEP else None

    def fits(self, mesh, x, y, z, heading):
        """Whether the player fits there facing `heading` (radians; 0 faces +z, a quarter turn +x)."""
        found = self.centre(mesh, x, y, z)
        if found is None:
            return False
        mesh, y = found
        s, c = math.sin(heading), math.cos(heading)
        for side, ahead in FEET:
            dx, dz = side * c + ahead * s, -side * s + ahead * c
            length = math.hypot(dx, dz)
            if self.floor(mesh, x + dx, z + dz) is None:
                return False
            height, walked = y, 0.0
            while walked < length:
                walked = min(walked + STRIDE, length)
                under = self.floor(mesh, x + dx * walked / length, z + dz * walked / length)
                if under is None or abs(under[1] - height) > STEP:
                    return False
                height = under[1]
        return True

    # --- walking ---

    def start_mesh(self, x, y, z):
        """The first mesh with a floor there, as the player's first query finds it."""
        for mesh in self.meshes:
            found = mesh.height(x, z)
            if found is not None and not found[1]:
                return mesh, found[0]
        return None

    def walk(self, start, ways=1):
        """Every lattice point the player can get to from `start`: {(column, row, level, mesh):
        (x, y, z, mesh)}, the player's centre with some way to face, or with `ways` of the
        HEADINGS: at 5 a hand on the stick has room, where with one it catches on every edge. A
        bridge and the bed below it may be on one level, and each has its own places."""
        x0, y0, z0 = start
        found = self.start_mesh(x0, y0, z0)
        if found is None:
            return {}
        reached = {}
        queue = [(0, 0, *found)]
        reached[0, 0, math.floor(found[1] / 12.0), found[0]] = (x0, found[1], z0, found[0])
        while queue:
            column, row, mesh, y = queue.pop()
            x, z = x0 + column * LATTICE, z0 + row * LATTICE
            for dc, dr in ((1, 0), (1, 1), (0, 1), (-1, 1), (-1, 0), (-1, -1), (0, -1), (1, -1)):
                half = self.centre(mesh, x + dc * LATTICE / 2, y, z + dr * LATTICE / 2)
                if half is None:
                    continue
                there = self.centre(half[0], x + dc * LATTICE, half[1], z + dr * LATTICE)
                if there is None:
                    continue
                key = (column + dc, row + dr, math.floor(there[1] / 12.0), there[0])
                if key in reached:
                    continue
                nx, nz = x + dc * LATTICE, z + dr * LATTICE
                fitting = (k for k in range(HEADINGS) if self.fits(there[0], nx, there[1], nz, 2 * math.pi * k / HEADINGS))
                if sum(1 for _ in itertools.islice(fitting, ways)) == ways:
                    reached[key] = (nx, there[1], nz, there[0])
                    queue.append((column + dc, row + dr, *there))
        return reached

    def reach(self, box, reached):
        """The nearest place to press A at a box from: where the player fits facing it and it
        begins no more than REACH ahead of them. None when there is none."""
        corners = np.array(box.corners)
        low, high = corners[:, 1].min(), corners[:, 1].max()
        outline, middle = _hull([(c[0], c[2]) for c in corners]), corners.mean(0)
        best = None
        for x, y, z, mesh in reached.values():
            if y > high or y + TALL < low:
                continue
            px, pz = _nearest(outline, x, z)
            distance = math.hypot(px - x, pz - z)
            if distance > REACH or (best is not None and distance >= best.distance):
                continue
            heading = math.atan2(px - x, pz - z) if distance > 0.5 else math.atan2(middle[0] - x, middle[2] - z)
            if self.fits(mesh, x, y, z, heading):
                best = Reach((x, y, z), math.degrees(heading) % 360.0, distance)
        return best

    def nearest(self, box, reached):
        """How near the player can come to a box at all (for a message)."""
        outline = _hull([(c[0], c[2]) for c in box.corners])
        return min((math.dist((x, z), _nearest(outline, x, z)) for x, _, z, _ in reached.values()), default=math.inf)


def _words(reader, at):
    return [] if not at else reader.words(at + 4, max(reader.s32(at), 0))


def touch_boxes(record):
    """The volumes a record's model holds (collision_list_from_tree): each child of the root
    whose model has eight vertices, or 24 at eight places, at the record's place."""
    if not record.models or record.models[0] is None or record.models[0].model is None:
        return []
    nodes = record.models[0].model.nodes
    place = record_matrix(record.position, record.rotation, record.scale)
    out = []
    for index in nodes[0].children:
        node = nodes[index]
        if node.model is None:
            continue
        points = [tuple(p) for chunk in node.model.vertex_chunks for p, _, _ in chunk.records]
        distinct = list(dict.fromkeys(points))
        if len(distinct) != 8 or len(points) not in (8, 24):
            continue
        matrix = place @ gltf_export.trs_matrix(*gltf_export.node_rest(nodes[0])) \
            @ gltf_export.trs_matrix(*gltf_export.node_rest(node))
        out.append(Box(record.name, record.key, [tuple((matrix @ [*p, 1.0])[:3]) for p in distinct]))
    return out


def stacked_faces(triangles):
    """How many faces of one floor lie over another of it with room to stand between: the
    game only ever finds the upper one, so the lower floor has to be a record of its own."""
    try:
        groups = ground._grid(triangles, None)[-1]
    except ground.GroundError:
        return 0
    normals = [ground._normal(t.corners) for t in triangles]
    over = set()
    for i, j in ground._meeting(triangles, groups):
        p, q = triangles[i].corners, triangles[j].corners
        shared = ground._clip([(c[0], c[2]) for c in p], q)
        if len(shared) < 3:
            continue
        area = abs(sum(shared[n][0] * shared[n - 1][1] - shared[n - 1][0] * shared[n][1]
                       for n in range(len(shared)))) / 2
        gaps = [ground._height(p, normals[i], x, z) - ground._height(q, normals[j], x, z) for x, z in shared]
        if area > 0.01 and max(abs(g) for g in gaps) > 2 * STEP:
            over.add(j if sum(gaps) > 0 else i)
    return len(over)


# --- a picture of it -----------------------------------------------------------------------------------


def picture(room, reached, start, path, scale=6, margin=10):
    """A plan of the room from above, north (-z) up: its floors, where the player can get
    to, the things to touch and where the player comes in."""
    from PIL import Image, ImageDraw

    points = [(f[k], f[k + 1]) for mesh in room.meshes for f in mesh.faces for k in (0, 2, 4)]
    points += [(c[0], c[2]) for box in room.boxes for c in box.corners]
    low = np.min(points, axis=0) - margin
    high = np.max(points, axis=0) + margin
    size = [int(v) for v in np.ceil((high - low) * scale)]
    image = Image.new("RGB", size, (24, 26, 32))
    draw = ImageDraw.Draw(image)

    def at(x, z):
        return (x - low[0]) * scale, (z - low[1]) * scale

    heights = [f[8] + f[6] * f[0] + f[7] * f[1] for mesh in room.meshes for f in mesh.faces]
    bottom, span = min(heights, default=0.0), max(max(heights, default=1.0) - min(heights, default=0.0), 1.0)
    for mesh in room.meshes:
        for f in reversed(mesh.faces):
            shade = int(70 + 70 * (f[8] + f[6] * f[0] + f[7] * f[1] - bottom) / span)
            colour = (110, 50, 50) if f[9] else (shade, shade, shade + 12)
            draw.polygon([at(f[k], f[k + 1]) for k in (0, 2, 4)], fill=colour)
    for x, _, z, _ in reached.values():
        px, pz = at(x, z)
        r = LATTICE * scale / 2 - 2
        draw.ellipse([px - r, pz - r, px + r, pz + r], fill=(86, 180, 120))
    for box in room.boxes:
        corners = np.array(box.corners)
        flat = _hull([(c[0], c[2]) for c in corners])
        found = room.reach(box, reached)
        colour = (255, 196, 60) if found else (235, 70, 60)
        draw.polygon([at(*p) for p in flat], outline=colour, width=3)
        middle = corners.mean(0)
        px, pz = at(middle[0], middle[2])
        draw.text((px, pz), str(box.key), fill=colour, anchor="mm")
        if found:
            draw.line([at(found.position[0], found.position[2]), (px, pz)], fill=colour, width=1)
    if start is not None:
        (x, _, z), heading = start
        px, pz = at(x, z)
        turn = math.radians(heading)
        draw.ellipse([px - 8, pz - 8, px + 8, pz + 8], fill=(90, 160, 255))
        draw.line([px, pz, px + 30 * math.sin(turn), pz + 30 * math.cos(turn)], fill=(90, 160, 255), width=4)
    image.save(path)


def _hull(points):
    """The outline of some points in a plane."""
    points = sorted(set(points))

    def half(run):
        out = []
        for p in run:
            while len(out) > 1 and (out[-1][0] - out[-2][0]) * (p[1] - out[-2][1]) \
                    <= (out[-1][1] - out[-2][1]) * (p[0] - out[-2][0]):
                out.pop()
            out.append(p)
        return out[:-1]

    return half(points) + half(points[::-1])


def _nearest(outline, x, z):
    """The point of an outline (its corners in turn), or of what it holds, nearest (x, z)."""
    inside, best, at = True, math.inf, (x, z)
    for k, (bx, bz) in enumerate(outline):
        ax, az = outline[k - 1]
        dx, dz = bx - ax, bz - az
        if dx * (z - az) - dz * (x - ax) < 0:
            inside = False
        along = min(max(((x - ax) * dx + (z - az) * dz) / ((dx * dx + dz * dz) or 1.0), 0.0), 1.0)
        px, pz = ax + along * dx, az + along * dz
        if math.hypot(px - x, pz - z) < best:
            best, at = math.hypot(px - x, pz - z), (px, pz)
    return (x, z) if inside else at
