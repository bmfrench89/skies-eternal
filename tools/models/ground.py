"""Read and write a room's walkable floor: the "GRND" and "GOBJ" chunks a model file's
records list at +0x18 (docs/modding/models.md, "The walkable floor").

The layouts are the ones src/formats/model_data.c documents. What the fields mean is what
the game's own queries do with them (src/engine/graphics/model_probe.c), and
tests/formats/ground_tests.c holds this writer to those queries.

The plain form is a list of Triangle: three corners in the record's own space, seen
anticlockwise from above (+y), and the flags value as the file stores it. That value is
a decimal number: the game turns it into the bits it tests with a table per digit
(ground_attribute_code_from_decimal).
"""

import heapq
import json
import math
import os
import re
import struct
from collections import namedtuple

import numpy as np

import gltf_export
import gltf_import
import ninja
import ninja_write

Triangle = namedtuple("Triangle", "corners flags")  # ((x, y, z),) * 3, the stored value
# kind "GRND" or "GOBJ"; tree: a GOBJ's root nodes; dropped: zero-area triangles left out
Floor = namedtuple("Floor", "kind triangles tree dropped", defaults=(None, 0))
# A GOBJ node; triangles are in the node's space, None for a node without a mesh
Node = namedtuple("Node", "selector position angles scale triangles children")
Record = namedtuple("Record", "index name key at items")

RECORD_SIZE = 0x68
VERTEX_TYPE = 0x22  # position only, as some of the disc's collision meshes use
MAX_S16 = 0x7FFF
MESH_TRIANGLES = (MAX_S16 - 1) // 4 + 1       # a reference's s16 corner is 4 * triangle + 1
MESH_VERTICES = (0xFFFF - 1) // 3             # the vertex chunk's u16 size: 1 + 3 * vertices
MAX_COORDINATE = 1e6                          # beyond this a float no longer holds 1/16 of a unit
MAX_NODE_DEPTH = 256


class GroundError(ValueError):
    pass


# --- flags ------------------------------------------------------------------------------------

# The tens and hundreds tables of ground_attribute_code_from_decimal as they lie in the
# game's program, the ones table's ten halfwords right before them (802F8A20, 802F8A34).
TENS = (0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 0, 0)
HUNDREDS = (0, 0x10, 0x20, 0x30, 0x40, 0x50, 0x60, 0)
THOUSANDS = (0, 0x8000, 0x8200, 0x8400, 0x8600, 0x8800, 0x8A00, 0x8C00, 0x8E00, 0x9000)


def ones_table(dol):
    """The ten codes of the ones digit, read from the disc's main.dol: they are the game's
    data, so this repository does not hold them."""
    signature = struct.pack(">20H", *TENS, *HUNDREDS)
    at = dol.find(signature)
    if at < 20 or dol.find(signature, at + 1) >= 0:
        raise GroundError("the game's flag tables are not in this file (give the disc's sys/main.dol)")
    return struct.unpack_from(">10H", dol, at - 20)


DECOMPILED = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "extern", "skiesrebuilt-direct",
                          "src", "matching", "fn_80223228.c")


def decompiled_ones(path=DECOMPILED):
    """The same ten codes as the decompilation linked under extern/ has them, or None when
    that submodule is not checked out."""
    try:
        with open(path, encoding="utf-8") as f:
            found = re.search(r"ground_attribute_ones_codes\[10\]\s*=\s*\{([^}]*)\}", f.read())
    except OSError:
        return None
    codes = tuple(int(word, 0) for word in found[1].split(",") if word.strip()) if found else ()
    return codes if len(codes) == 10 else None


def game_code(flags, ones):
    """The bits the game tests, for a stored flags value (ones: ones_table)."""
    code = ones[flags % 10]
    if flags >= 10:
        code |= TENS[flags // 10 % 10]
    if flags >= 100:
        code |= HUNDREDS[flags // 100 % 10]
    if flags >= 1000:
        code += THOUSANDS[flags // 1000 % 10]
    return code & 0xFFFF


def named_flags(name, ones=None):
    """The stored flags value a material's name stands for."""
    base = name.split(".")[0].strip().lower()  # Blender's copies are "wall.001"
    zone = base[6:] if base.startswith("floor_") else base
    if base == "floor":
        return 0
    if zone.startswith("zone") and zone[4:].isdigit() and int(zone[4:]) <= 9:
        return 10 * int(zone[4:])
    if base.startswith("ground_") and base[7:].isdigit():
        return int(base[7:])
    if base in ("wall", "ceiling"):
        if ones is None:
            raise GroundError(f"material {name!r}: which number means {base} is in the game's own table; "
                              f"give --dol <the disc's sys/main.dol>, or give the material a ground_flags value")
        want, without = (0x4800, 0) if base == "wall" else (0x0400, 0x4800)
        digits = [d for d in range(10) if ones[d] & want == want and not (without and ones[d] & without == without)]
        if not digits:
            raise GroundError(f"material {name!r}: no ones digit of this disc gives a {base}")
        return min(digits, key=lambda d: (bin(ones[d]).count("1"), d))
    raise GroundError(f"material {name!r} is not a known floor name (floor, wall, ceiling, zone0 to zone9, "
                      f"floor_zone0 to floor_zone9, ground_<number>) and has no ground_flags value")


# --- triangles --------------------------------------------------------------------------------


def _f32(v):
    return float(np.float32(v))


def _normal(corners):
    a, b, c = np.array(corners, float)
    return np.cross(b - a, c - a)


def _degenerate(corners):
    a, b, c = np.array(corners, float)
    edge = max(((b - a) ** 2).sum(), ((c - b) ** 2).sum(), ((a - c) ** 2).sum())
    return edge == 0 or np.linalg.norm(_normal(corners)) <= 1e-6 * edge


def checked(triangles):
    """The triangles rounded to the floats the file holds, refusing what it cannot."""
    out = []
    for i, (corners, flags) in enumerate(triangles):
        if not all(math.isfinite(v) and abs(v) <= MAX_COORDINATE for p in corners for v in p):
            raise GroundError(f"triangle {i} has a corner that is not finite or is beyond {MAX_COORDINATE:g}: {corners}")
        corners = tuple(tuple(_f32(v) for v in p) for p in corners)
        if _degenerate(corners):
            raise GroundError(f"triangle {i} is degenerate (no area): {corners}")
        if not (0 <= flags <= MAX_S16) or flags // 100 % 10 > 7:
            raise GroundError(f"triangle {i}: flags value {flags} is not 0 to {MAX_S16} with a hundreds digit of 7 "
                              f"or less (the game has no codes for 8 and 9 there)")
        out.append(Triangle(corners, int(flags)))
    return out


def downward(triangles):
    """How many faces point down: no query ever finds them, whatever their flags."""
    return sum(1 for t in triangles if _normal(t.corners)[1] < -1e-6 * np.linalg.norm(_normal(t.corners)))


def _order(count, edges):
    """0..count-1 with each edge's first before its second, else in rising order (and so
    for whatever a cycle leaves)."""
    after = [[] for _ in range(count)]
    waiting = [0] * count
    for a, b in edges:
        after[a].append(b)
        waiting[b] += 1
    ready = [i for i in range(count) if not waiting[i]]
    heapq.heapify(ready)
    out, done, lowest = [], [False] * count, 0
    while len(out) < count:
        if ready:
            i = heapq.heappop(ready)
            if done[i]:
                continue
        else:  # a cycle: faces that cut through each other
            while done[lowest]:
                lowest += 1
            i = lowest
        done[i] = True
        out.append(i)
        for j in after[i]:
            waiting[j] -= 1
            if not waiting[j] and not done[j]:
                heapq.heappush(ready, j)
    return out


def _height(corners, normal, x, z):
    a = corners[0]
    return a[1] - (normal[0] * (x - a[0]) + normal[2] * (z - a[2])) / normal[1]


def _clip(polygon, corners):
    """The part of an (x, z) polygon inside a triangle seen from above (edges included)."""
    (ax, _, az), (bx, _, bz), (cx, _, cz) = corners
    turn = 1 if (bx - ax) * (cz - az) - (bz - az) * (cx - ax) > 0 else -1
    for (px, pz), (qx, qz) in (((ax, az), (bx, bz)), ((bx, bz), (cx, cz)), ((cx, cz), (ax, az))):
        dx, dz = qx - px, qz - pz
        slack = 1e-6 * math.hypot(dx, dz)
        side = [turn * (dx * (z - pz) - dz * (x - px)) for x, z in polygon]
        out = []
        for i, point in enumerate(polygon):
            j = (i + 1) % len(polygon)
            if side[i] >= -slack:
                out.append(point)
            if (side[i] > slack and side[j] < -slack) or (side[i] < -slack and side[j] > slack):
                t = side[i] / (side[i] - side[j])
                out.append((point[0] + t * (polygon[j][0] - point[0]), point[1] + t * (polygon[j][1] - point[1])))
        polygon = out
        if not polygon:
            break
    return polygon


def _above(triangles, normals, i, j):
    """1 when face i lies over face j where they meet seen from above, -1 for under, else 0."""
    p, q = triangles[i].corners, triangles[j].corners
    n, m = normals[i], normals[j]
    if abs(n[1]) <= 1e-6 * np.linalg.norm(n) or abs(m[1]) <= 1e-6 * np.linalg.norm(m):
        return 0
    overlap = _clip([(c[0], c[2]) for c in p], q)
    if not overlap:
        return 0
    gaps = [_height(p, n, x, z) - _height(q, m, x, z) for x, z in overlap]
    low, high = min(gaps), max(gaps)
    if high > 1e-4 and low > -1e-4:
        return 1
    if low < -1e-4 and high < 1e-4:
        return -1
    return 0


def _meeting(triangles, groups):
    """Every pair (i, j) of faces that share a group and may meet, seen from above: the boxes round
    them do. In a floor of small faces few of a group's pairs are left to look at."""
    points = np.array([t.corners for t in triangles])[:, :, [0, 2]]
    low, high = points.min(1) - 1e-5, points.max(1) + 1e-5      # _clip takes what lies 1e-6 outside
    seen = set()
    for group in groups:
        if len(group) < 2:
            continue
        reach = (low[group][:, None] <= high[group][None]).all(2)
        for a, b in np.argwhere(np.triu(reach & reach.T, 1)).tolist():
            pair = group[a], group[b]
            if pair not in seen:
                seen.add(pair)
                yield pair


def _stacking(triangles, groups):
    """Edges (higher, lower) between the faces that share a group and meet seen from above.
    The queries take the first face of a list that holds the point, so the higher of two
    has to come first for a bridge to be found from on it."""
    normals = [_normal(t.corners) for t in triangles]
    edges = []
    for i, j in _meeting(triangles, groups):
        order = _above(triangles, normals, i, j)
        if order:
            edges.append((i, j) if order > 0 else (j, i))
    return edges


# --- GRND ---------------------------------------------------------------------------------------


def _vertex_chunk(points):
    size = 1 + 3 * len(points)
    out = bytearray(struct.pack(">II", VERTEX_TYPE | size << 16, len(points) << 16))
    for p in points:
        out += struct.pack(">3f", *p)
    return out


def _indexed(triangles):
    """(points, per triangle its three float indices from the vertex chunk's header)"""
    index, points, corners = {}, [], []
    for t in triangles:
        row = []
        for p in t.corners:
            key = struct.pack(">3f", *p)
            if key not in index:
                index[key] = len(points)
                points.append(p)
            row.append(2 + 3 * index[key])
        corners.append(row)
    return points, corners


def _strips(triangles, corners):
    """One strip of three corners a triangle: the third corner's sign, which would reverse
    the face, is never set."""
    out = bytearray()
    for t, (a, b, c) in zip(triangles, corners):
        out += struct.pack(">HHHhHhHh", 3, 0, a, t.flags, b, t.flags, c, t.flags)
    return out


def _split(triangles):
    """Runs of triangles that fit one mesh's 16-bit fields."""
    meshes, run, points = [], [], set()
    for t in triangles:
        more = set(t.corners) - points
        if run and (len(run) == MESH_TRIANGLES or len(points) + len(more) > MESH_VERTICES):
            meshes.append(run)
            run, points, more = [], set(), set(t.corners)
        run.append(t)
        points |= more
    meshes.append(run)
    return meshes


def _grid(triangles, cell):
    """(origin x, z, columns, rows, cell size, per cell the triangles touching it)"""
    pts = np.array([t.corners for t in triangles])
    low, high = pts.min(1), pts.max(1)  # per triangle
    # the queries' tolerance and their float subtraction
    slack = 0.01 + 4e-7 * float(np.abs(pts).max())
    ox, oz = (math.floor(float(low[:, a].min()) - slack - 1) for a in (0, 2))
    ex, ez = (float(high[:, a].max()) + slack - o for a, o in ((0, ox), (2, oz)))

    def shape(size):
        return int(ex // size) + 1, int(ez // size) + 1

    if cell is None:
        cell = max(10, math.ceil(math.sqrt(2 * ex * ez / len(triangles))))
        while cell <= MAX_S16 and math.prod(shape(cell)) > MAX_S16:
            cell += max(1, cell // 4)
    if not 1 <= cell <= MAX_S16:
        raise GroundError(f"a cell of {cell} units does not fit the grid's 16-bit size")
    columns, rows = shape(cell)
    if columns * rows > MAX_S16:
        raise GroundError(f"too many cells: {columns} by {rows} of {cell} units; a grid holds {MAX_S16}")
    cells = [[] for _ in range(columns * rows)]
    for i in range(len(triangles)):
        first_column, last_column = (int((v - ox) // cell) for v in (low[i, 0] - slack, high[i, 0] + slack))
        first_row, last_row = (int((v - oz) // cell) for v in (low[i, 2] - slack, high[i, 2] + slack))
        for row in range(max(first_row, 0), min(last_row, rows - 1) + 1):
            for column in range(max(first_column, 0), min(last_column, columns - 1) + 1):
                cells[column + columns * row].append(i)
    return ox, oz, columns, rows, cell, cells


def write_grnd(triangles, cell=None, flags=0, extra=0):
    """A "GRND" chunk. `cell` is the grid's cell size; by default about two triangles' worth."""
    triangles = checked(triangles)
    if not triangles:
        raise GroundError("a floor needs at least one triangle")
    ox, oz, columns, rows, cell, cells = _grid(triangles, cell)
    order = _order(len(triangles), _stacking(triangles, cells))
    rank = {old: new for new, old in enumerate(order)}
    triangles = [triangles[i] for i in order]
    cells = [sorted(rank[i] for i in c) for c in cells]
    meshes = _split(triangles)
    if len(meshes) > MAX_S16:
        raise GroundError(f"{len(meshes)} meshes; a grid holds {MAX_S16}")
    place = [(m, k) for m, mesh in enumerate(meshes) for k in range(len(mesh))]

    # Every mesh's origin stays zero: ground_grid_nearest_triangle mixes the point in the
    # record's space with vertices relative to the origin, and is only right with none.
    body = bytearray(0x1C + 0x18 * len(meshes) + 8 * len(cells))
    cells_at = 0x1C + 0x18 * len(meshes)
    struct.pack_into(">II2f6h", body, 0, 0x1C, cells_at - 4, ox, oz, columns, rows, cell, cell,
                     len(meshes), len(cells))
    for i, members in enumerate(cells):
        at = cells_at + 8 * i
        struct.pack_into(">iI", body, at, len(members), len(body) - (at + 4) if members else 0)
        for m, k in (place[t] for t in members):
            body += struct.pack(">hh", m, 4 * k + 1)
    for m, mesh in enumerate(meshes):
        entry = 0x1C + 0x18 * m
        points, corners = _indexed(mesh)
        strips_at = len(body)
        body += _strips(mesh, corners)
        struct.pack_into(">IIi", body, entry + 0xC, len(body) - (entry + 0xC), strips_at - (entry + 0x10), len(mesh))
        body += _vertex_chunk(points)
    return b"GRND" + struct.pack(">iII", flags, 0, extra) + bytes(body)


# --- GOBJ ---------------------------------------------------------------------------------------


def one_node(triangles, selector=0):
    """A tree of one node holding the triangles as they are."""
    triangles = checked(triangles)
    # A grid's cells, only to find which faces can meet without trying every pair.
    edges = _stacking(triangles, _grid(triangles, None)[-1]) if triangles else []
    return [Node(selector, (0.0, 0.0, 0.0), (0, 0, 0), (1.0, 1.0, 1.0),
                 [triangles[i] for i in _order(len(triangles), edges)], [])]


def write_gobj(tree, flags=0, extra=0):
    """A "GOBJ" chunk of a node tree, each node's triangles in the order given."""
    body = bytearray()

    def mesh(triangles):
        triangles = checked(triangles)
        at = len(body)
        body.extend(bytes(0x58))
        if not triangles:
            return at
        points, corners = _indexed(triangles)
        if len(points) > MESH_VERTICES:
            raise GroundError(f"{len(points)} vertices in one node; its mesh holds {MESH_VERTICES}")
        pts = np.array(points)
        centre = (pts.min(0) + pts.max(0)) / 2
        # The queries compare the word at +0x0C with a squared distance.
        radius = float(((pts - centre) ** 2).sum(1).max()) * 1.001 + 1.0
        body.extend(_strips(triangles, corners))
        vertices = len(body)
        body.extend(_vertex_chunk(points))
        struct.pack_into(">4fIi", body, at, *centre, radius, vertices - (at + 0x10), len(triangles))
        return at

    def nodes(siblings, depth):
        if depth > MAX_NODE_DEPTH:
            raise GroundError("the node tree is too deep")
        first = previous = None
        for node in siblings:
            at = len(body)
            body.extend(bytes(0x34))
            first = at if first is None else first
            if previous is not None:
                struct.pack_into(">I", body, previous + 0x30, at - (previous + 0x30))
            previous = at
            struct.pack_into(">Hh3f3i3f", body, at + 4, 0, node.selector, *node.position, *node.angles, *node.scale)
            if node.triangles is not None:
                struct.pack_into(">I", body, at, mesh(node.triangles) - at)
            if node.children:
                struct.pack_into(">I", body, at + 0x2C, nodes(node.children, depth + 1) - (at + 0x2C))
        return first

    if not tree:
        raise GroundError("a node tree needs a node")
    nodes(tree, 0)
    return b"GOBJ" + struct.pack(">iII", flags, 0, extra) + bytes(body)


# --- reading ------------------------------------------------------------------------------------


def _strip_triangle(r, corner, vertices, origin=(0.0, 0.0, 0.0)):
    """The triangle from the corner at file offset `corner`, wound as the queries take it."""
    points = []
    for k in range(3):
        floats = r.floats(vertices + 4 * r.u16(corner + 4 * k), 3)
        points.append(tuple(_f32(v + o) for v, o in zip(floats, origin)))
    flags = r.s16(corner + 10)
    if flags < 0:
        points.reverse()
    return Triangle(tuple(points), flags & MAX_S16)


def _read_grnd(r, body):
    meshes_at = body + r.u32(body)
    cells_at = body + 4 + r.s32(body + 4)
    columns, rows = r.s16(body + 0x10), r.s16(body + 0x12)
    found, lists = {}, []
    for i in range(max(columns, 0) * max(rows, 0)):
        cell = cells_at + 8 * i
        members = []
        for k in range(r.s32(cell)):
            at = cell + 4 + r.s32(cell + 4) + 4 * k
            members.append((r.s16(at), r.s16(at + 2)))
        lists.append(members)
        for mesh, corner in members:
            if (mesh, corner) not in found:
                entry = meshes_at + 0x18 * mesh
                found[mesh, corner] = _strip_triangle(r, entry + 0x10 + r.s32(entry + 0x10) + 4 * corner,
                                                      entry + 0xC + r.s32(entry + 0xC), r.floats(entry, 3))
    # Keep the order the cells list them in, which decides which of two faces answers.
    keys = sorted(found)
    index = {key: i for i, key in enumerate(keys)}
    edges = {(index[a], index[b]) for members in lists for a, b in zip(members, members[1:])}
    triangles = [found[keys[i]] for i in _order(len(keys), edges)]
    kept = [t for t in triangles if not _degenerate(t.corners)]
    return Floor("GRND", kept, None, len(triangles) - len(kept))


def _read_gobj(r, body):
    dropped = [0]
    seen = set()

    def mesh(at):
        vertices = at + 0x10 + r.s32(at + 0x10)
        cursor, out = at + 0x58, []
        for _ in range(r.s32(at + 0x14)):
            count = r.u16(cursor)
            for k in range(count - 2):
                t = _strip_triangle(r, cursor + 4 + 4 * k, vertices)
                if _degenerate(t.corners):
                    dropped[0] += 1
                else:
                    out.append(t)
            cursor += 4 + 4 * count
        return out

    def nodes(at, depth):
        out = []
        while True:
            if depth > MAX_NODE_DEPTH or at in seen:
                raise GroundError("the node tree is too deep or loops")
            seen.add(at)
            data, child, sibling = r.u32(at), r.u32(at + 0x2C), r.u32(at + 0x30)
            out.append(Node(r.s16(at + 6), tuple(r.floats(at + 8, 3)),
                            tuple(r.s32(at + 0x14 + 4 * i) for i in range(3)), tuple(r.floats(at + 0x20, 3)),
                            mesh(at + r.s32(at)) if data else None,
                            nodes(at + 0x2C + r.s32(at + 0x2C), depth + 1) if child else []))
            if not sibling:
                return out
            at += 0x30 + r.s32(at + 0x30)

    tree = nodes(body, 0)
    return Floor("GOBJ", flatten(tree), tree, dropped[0])


def flatten(tree, parent=np.identity(4)):
    """A node tree's triangles in the record's space (the queries' translate, turn about
    Z, Y, X and scale, parent first)."""
    out = []
    for node in tree:
        m = (parent @ gltf_export.m_translate(node.position) @ gltf_export.m_euler(node.angles, False)
             @ gltf_export.m_scale(node.scale))
        for t in node.triangles or ():
            corners = tuple(tuple(_f32(v) for v in (m @ [*p, 1.0])[:3]) for p in t.corners)
            out.append(Triangle(corners[::-1] if np.linalg.det(m) < 0 else corners, t.flags))
        out += flatten(node.children, m)
    return out


def read_chunk(data, at):
    r = ninja.Reader(data)
    tag = bytes(data[at:at + 4])
    if tag == b"GRND":
        return _read_grnd(r, at + 0x10)
    if tag == b"GOBJ":
        return _read_gobj(r, at + 0x10)
    raise GroundError(f"the chunk at {at:#x} is {tag!r}, not a floor")


def records(data):
    """Every record of a model file, with the file offsets its +0x18 list names."""
    r = ninja.Reader(data)
    if data[0x14:0x18] != b"NMLD":
        raise GroundError("not a model file (.mld)")
    out = []
    for i in range(r.s32(0)):
        at = r.u32(4) + RECORD_SIZE * i
        floor = r.u32(at + 0x18)
        items = r.words(floor + 4, max(r.s32(floor), 0)) if floor else []
        out.append(Record(i, r.cstring(at + 0x24, 0x20), r.u32(at + 4), at, list(items)))
    return out


def find_record(data, which):
    """A record by its index, else by its name."""
    every = records(data)
    named = [r for r in every if r.name == which]
    if len(named) == 1:
        return named[0]
    if not named and which.isdigit() and int(which) < len(every):
        return every[int(which)]
    if named:
        raise GroundError(f"{len(named)} records are named {which!r}; give the index: "
                          + ", ".join(str(r.index) for r in named))
    raise GroundError(f"no record {which!r}")


def floor_of(data, record):
    """The record's floor (the first item of its list is the one the game asks), or None."""
    return read_chunk(data, record.items[0]) if record.items and record.items[0] else None


# --- changing a model file ----------------------------------------------------------------------


def replace_floor(data, record, chunk):
    """`data` with `chunk` appended and the record's floor list naming it."""
    patch = ninja_write.Patch(data)
    r = ninja.Reader(data)
    at = patch.append(chunk)
    floor = r.u32(record.at + 0x18)
    shared = any(r.u32(other.at + 8 + 4 * k) == floor
                 for other in records(data) for k in range(6) if (other.index, k) != (record.index, 4))
    if floor and record.items and not shared:
        patch.set_word(floor + 4, at)
    else:
        items = [at, *record.items[1:]]
        patch.set_word(record.at + 0x18, patch.append(struct.pack(f">i{len(items)}I", len(items), *items), align=4))
    return patch.build_keeping_textures()


def move_record(data, record, position=None, rotation=None, scale=None):
    """`data` with the record's position, rotation (degrees) or scale changed."""
    out = bytearray(data)
    for offset, values in ((0x44, position), (0x50, rotation), (0x5C, scale)):
        if values is None:
            continue
        if not all(math.isfinite(v) and abs(v) <= MAX_COORDINATE for v in values):
            raise GroundError(f"not a finite value a record can hold: {values}")
        if offset == 0x5C and 0 in values:
            raise GroundError("a scale of zero leaves the game no matrix to invert")
        struct.pack_into(">3f", out, record.at + offset, *values)
    return bytes(out)


def same_triangles(a, b):
    """Whether two lists are the same faces, in any order and from any first corner."""
    def key(t):
        corners = [tuple(_f32(v) for v in p) for p in t.corners]
        return min(tuple(corners[k:] + corners[:k]) for k in range(3)), t.flags

    return sorted(map(key, a)) == sorted(map(key, b))


# --- glTF ---------------------------------------------------------------------------------------


def to_glb(triangles):
    """A .glb of the triangles: one mesh, one material for each flags value."""
    g = gltf_export.Gltf()
    primitives = []
    for flags in sorted({t.flags for t in triangles}):
        pos = np.array([p for t in triangles if t.flags == flags for p in t.corners], np.float32)
        name = "floor" if flags == 0 else f"zone{flags // 10}" if flags < 100 and flags % 10 == 0 else f"ground_{flags}"
        hue = [0.25 + 0.75 * ((flags * k + 3) % 7) / 6 for k in (1, 3, 5)]
        material = g.add("materials", {"name": name, "doubleSided": True, "extras": {"ground_flags": flags},
                                       "pbrMetallicRoughness": {"baseColorFactor": [*hue, 1.0]}})
        primitives.append({"attributes": {"POSITION": g.accessor(pos, "VEC3", 34962, minmax=True)},
                           "material": material})
    mesh = g.add("meshes", {"name": "floor", "primitives": primitives})
    g.add("nodes", {"name": "floor", "mesh": mesh})
    g.j["scene"] = 0
    g.add("scenes", {"nodes": [0]})
    return g.glb()


def from_glb(data, ones=None):
    """The triangles of a .glb's scene, its nodes' transforms applied."""
    g = gltf_import.Glb(data)
    out = []

    def material_flags(index):
        if index is None:
            raise GroundError("a face without a material: name one floor, wall, ceiling or zoneN")
        material = g.j["materials"][index]
        value = (material.get("extras") or {}).get("ground_flags")
        if value is None:
            return named_flags(material.get("name", ""), ones)
        if isinstance(value, str):  # a custom property typed as text
            value = json.loads(value)
        if value != int(value):
            raise GroundError(f"material {material.get('name')!r}: ground_flags {value} is not a whole number")
        return int(value)

    def visit(i, parent):
        node = g.nodes[i]
        t, q, s = g.trs(i)
        m = parent @ gltf_export.trs_matrix(t, q, s)
        if "mesh" in node:
            for prim in g.j["meshes"][node["mesh"]]["primitives"]:
                pos, _, _, _, _, _, tris = gltf_import.primitive_arrays(g, prim)
                flags = material_flags(prim.get("material"))
                world = pos @ m[:3, :3].T + m[:3, 3]
                for tri in tris:
                    corners = [tuple(_f32(v) for v in world[k]) for k in tri]
                    if np.linalg.det(m[:3, :3]) < 0:  # a mirrored node turns its faces over
                        corners.reverse()
                    out.append(Triangle(tuple(corners), flags))
        for child in node.get("children", []):
            visit(child, m)

    scenes = g.j.get("scenes")
    roots = scenes[g.j.get("scene", 0)].get("nodes", []) if scenes else \
        [i for i in range(len(g.nodes)) if i not in g.parent]
    for root in roots:
        visit(root, np.identity(4))
    if not out:
        raise GroundError("the glTF holds no triangles")
    return out


def import_floor(data, record, triangles, cell=None):
    """The model file with the record's floor made of `triangles`, in the kind it has
    (GRND when it has none). The same faces as it has leave every byte alone."""
    old = floor_of(data, record)
    if old and same_triangles(old.triangles, triangles):
        return bytes(data)
    head = struct.unpack_from(">iII", data, record.items[0] + 4) if old else (0, 0, 0)
    if head[1]:
        raise GroundError("this floor chunk links a second tree, which nothing here writes")
    if old and old.kind == "GOBJ":
        chunk = write_gobj(one_node(triangles, old.tree[0].selector), head[0], head[2])
    else:
        chunk = write_grnd(triangles, cell, head[0], head[2])
    return replace_floor(data, record, chunk)
