#!/usr/bin/env python3
"""Tests the stones --rocks makes (src/features/graphics/rocks.c, docs/rocks.md) without the game.

    python3 tools/scene/rocks_test.py [--picture out.png] [--words detail=8,...]

Builds a boulder and a card in the game's list format from nothing of the disc's, has the feature
make its stones of them, walks the lists as the game's drawers do, and checks that each stone is
closed, wound one way, inside the size of the original and lit from outside. A sheet with a made-up
picture of pebbles must give a stone or a card for each, in its place. --picture draws the original and the
stone side by side. Needs numpy and a C and C++ compiler (and Pillow for the picture).
"""
import argparse
import ctypes
import math
import pathlib
import struct
import subprocess
import sys
import tempfile

import numpy as np

HERE = pathlib.Path(__file__).resolve().parent


def boulder(radius, seed):
    """An octahedron split once, pushed out of round: 18 corners and 32 triangles, as the game's."""
    rng = np.random.default_rng(seed)
    points, faces = [], []
    base = np.array([[1, 0, 0], [-1, 0, 0], [0, 1, 0], [0, -1, 0], [0, 0, 1], [0, 0, -1]], float)

    def corner(p):
        for i, q in enumerate(points):
            if np.allclose(p, q):
                return i
        points.append(p)
        return len(points) - 1

    for x in (0, 1):
        for y in (2, 3):
            for z in (4, 5):
                a, b, c = base[x], base[y], base[z]
                if np.dot(np.cross(b - a, c - a), a + b + c) < 0:
                    b, c = c, b
                m = [(a + b) / 2, (b + c) / 2, (c + a) / 2]
                m = [p / np.linalg.norm(p) for p in m]
                for t in ((a, m[0], m[2]), (m[0], b, m[1]), (m[2], m[1], c), (m[0], m[1], m[2])):
                    faces.append([corner(p) for p in t])
    points = np.array(points)
    normals = points.copy()
    points *= radius * rng.uniform(0.75, 1.0, (len(points), 1)) * np.array([1.0, 0.85, 0.9])
    uv = np.stack([0.5 + 0.45 * normals[:, 0], 0.5 + 0.45 * normals[:, 1]], 1)
    return points, normals, faces, uv


def card(radius):
    turn = np.arange(7) / 7 * 2 * math.pi
    points = np.stack([np.cos(turn) * radius, np.sin(turn) * radius, np.zeros(7)], 1)
    normals = np.tile([0.0, 0.0, 1.0], (7, 1))
    uv = np.stack([0.5 + 0.5 * np.cos(turn), 0.5 - 0.5 * np.sin(turn)], 1)
    return points, normals, [[0, i, i + 1] for i in range(1, 6)], uv


def sheet(wide, tall):
    """A bent sheet of 12 corners and 12 triangles, as a pebble cloud's."""
    across = [(-wide / 2 + wide * i / 3, 40.0 * math.sin(i)) for i in range(4)]
    points = np.array([(x, y, z) for y in (-tall / 2, 0.0, tall / 2) for x, z in across])
    faces = []
    for row in (0, 4):
        for i in range(3):
            a = row + i
            faces += [[a, a + 1, a + 4], [a + 1, a + 5, a + 4]]
    uv = np.stack([points[:, 0] / wide + 0.5, 0.5 - points[:, 1] / tall], 1)
    return points, np.tile([0.0, 0.0, 1.0], (12, 1)), faces, uv


def painted(size, seed=1):
    """A picture of pebbles that goes on past its edges: its texels, and each one's middle and half
    lengths in texels. Some touch."""
    rng = np.random.default_rng(seed)
    y, x = np.mgrid[0:size, 0:size] + 0.5
    texels, made = np.zeros((size, size), np.uint16), []
    for _ in range(size * size // 40):
        long, cx, cy, turn = rng.uniform(3, 8), *rng.uniform(0, size, 2), rng.uniform(0, math.pi)
        wide = long * rng.uniform(0.6, 1)
        near = [math.hypot((cx - m[0] + size / 2) % size - size / 2, (cy - m[1] + size / 2) % size - size / 2) / (long + m[2]) for m in made]
        if near and min(near) < 0.95:
            continue
        made.append((cx, cy, long, wide))
        dx, dy = (x - cx + size / 2) % size - size / 2, (y - cy + size / 2) % size - size / 2
        along, across = (dx * math.cos(turn) + dy * math.sin(turn)) / long, (dy * math.cos(turn) - dx * math.sin(turn)) / wide
        light = np.clip(22 - 14 * dy / long, 4, 31).astype(int)
        texels = np.where(along**2 + across**2 < 1, 0x8000 | light << 10 | light * 3 // 4 << 5 | light // 2, texels)
    return texels.astype(">u2"), np.array(made)


def lists(points, normals, faces, uv, first, clear=False, chunks=1):
    n = len(points)
    vertices = struct.pack("<II", 0x29 | (1 + n * 6) << 16, n << 16 | first)
    for p, m in zip(points, normals):
        vertices += struct.pack("<6f", *p, *m)
    vertices += struct.pack("<I", 0xFF)
    alpha = 0 if clear else 0xFF
    strips = struct.pack("<HHHH", 0x11, 2, 0x90A1, 0xB2 << 8 | alpha)  # material: blue and green, red and alpha
    for part in range(chunks):  # each strip chunk after its texture's
        some = faces[len(faces) * part // chunks:len(faces) * (part + 1) // chunks]
        body = struct.pack("<H", len(some))
        for i, f in enumerate(some):
            backwards = i % 2
            order = [f[1], f[0], f[2]] if backwards else f
            body += struct.pack("<h", -3 if backwards else 3)
            for k in order:
                # The picture's coordinates stay big-endian, as on the disc.
                body += struct.pack("<H", first + k) + struct.pack(">hh", round(uv[k][0] * 256), round(uv[k][1] * 256))
        strips += struct.pack("<HH", 0x08, 0)  # texture 0
        strips += struct.pack("<HH", 0x0041, len(body) // 2) + body
    strips += struct.pack("<H", 0xFF)
    return vertices, strips


def walk(vertices, strips, first_words=None):
    """The drawers' walk: triangles as (position, normal, uv), wound as drawn."""
    size, header = struct.unpack_from("<II", (ctypes.c_char * 8).from_address(vertices))
    count, first = header >> 16, header & 0xFFFF
    wide = {0x29: 6, 0x2A: 7}[size & 0xFF]
    data = []
    while size & 0xFF != 0xFF:  # a large model's are in several chunks, one after another
        assert size >> 16 == 1 + count * wide and header & 0xFFFF == first + sum(map(len, data))
        data.append(np.ctypeslib.as_array((ctypes.c_float * (count * wide)).from_address(vertices + 8)).reshape(-1, wide).copy())
        vertices += 8 + count * wide * 4
        size, header = struct.unpack_from("<II", (ctypes.c_char * 8).from_address(vertices))
        count = header >> 16
    data = np.concatenate(data)
    words = (ctypes.c_int16 * (3 << 18)).from_address(strips)
    at, out, solid, seen = 0, [], [], []
    while words[at] & 0xFF != 0xFF:
        op = words[at] & 0xFF
        seen.append(op)
        if op < 8:
            at += 1
        elif op < 0x10:
            at += 2 + (8 if words[at + 2] & 0x18 else 0)
        elif op < 0x40:
            at += 2 + words[at + 1]
        else:
            size = words[at + 1] & 0xFFFF
            strip_count, to = words[at + 2] & 0x3FFF, at + 3
            step = 1 if op == 0x40 else 3
            for _ in range(strip_count):
                length = words[to]
                to += 1
                turned = length < 0
                run = np.array(words[to:to + abs(length) * step]).reshape(-1, step)
                to += abs(length) * step
                for i in range(len(run) - 2):
                    t = run[[i + 1, i, i + 2]] if (i & 1) ^ turned else run[i:i + 3]
                    if len({*t[:, 0]}) == 3:
                        (solid if op == 0x40 else out).append(t)
            at += 2 + size
            assert to == at
    out = solid or out  # a sheet's solid pebbles, after the sheet itself
    if not out:
        return data, None, None, seen
    out = np.array(out)
    uv = out[:, :, 1:].astype(np.int16).byteswap() / (1024.0 if 0x42 in seen else 256.0)
    return data, (out[:, :, 0] & 0xFFFF) - first, uv, seen


def check(name, data, triangles, uv, centre, radius):
    points = data[:, :3][triangles]
    keys = {}
    ids = np.array([[keys.setdefault(tuple(np.round(p / radius * 2000).astype(int)), len(keys)) for p in t] for t in points])
    edges = {}
    for a, b, c in ids:
        for e in ((a, b), (b, c), (c, a)):
            edges[e] = edges.get(e, 0) + 1
    normals = np.cross(points[:, 1] - points[:, 0], points[:, 2] - points[:, 0])
    area = np.linalg.norm(normals, axis=1)
    out = np.einsum("ij,ij->i", normals, points.mean(1) - centre)
    lit = np.einsum("ij,ij->i", normals, data[:, 3:][triangles].mean(1))
    far = np.linalg.norm(points.reshape(-1, 3) - centre, axis=1).max()
    open_edges = sum(1 for (a, b), n in edges.items() if a != b and edges.get((b, a), 0) != n)
    results = {
        "closed and wound one way": open_edges == 0,
        "faces out": (out > 0).mean() > 0.995,
        "lit from outside": (lit > 0).mean() > 0.995,
        "no larger than the original": far <= radius * 1.02,
        "unit normals": np.allclose(np.linalg.norm(data[:, 3:], axis=1), 1, atol=1e-3),
        "picture inside its edges": uv.min() >= 0 and uv.max() <= 1,
    }
    if name.startswith("card"):
        # How many times longer the picture is drawn one way than the other, on each triangle.
        side, other = points[:, 1] - points[:, 0], points[:, 2] - points[:, 0]
        along = side / np.linalg.norm(side, axis=1, keepdims=True)
        up = np.cross(normals, along) / area[:, None]
        flat = np.stack([np.stack([(e * d).sum(1) for d in (along, up)], 1) for e in (side, other)], 2)
        drawn = np.stack([uv[:, 1] - uv[:, 0], uv[:, 2] - uv[:, 0]], 2)
        sizes = np.linalg.svd(drawn @ np.linalg.inv(flat), compute_uv=False)
        stretch = np.quantile(sizes[:, 0] / np.maximum(sizes[:, 1], 1e-9), 0.9)
        results[f"picture not smeared (nine in ten under {stretch:.1f} to 1)"] = stretch < 4
    print(f"{name}: {len(triangles)} triangles, reach {far / radius:.2f}, smallest area {area.min():.4g}")
    for what, good in results.items():
        print(f"  {'ok  ' if good else 'FAIL'} {what}" + ("" if good or "closed" not in what else f" ({open_edges} edges)"))
    return all(results.values())


def check_pebbles(data, triangles, sheet_points, corners_each, places=None):
    """The sheet's corners are kept; every pebble is a whole solid, wound outward, lit from above, and near it."""
    kept = places is not None or np.allclose(data[:len(sheet_points), :3], sheet_points, atol=1e-3) and (
        data[:len(sheet_points), 6].copy().view(np.uint32) == 0xB2A190FF).all()
    if places is None:
        data, triangles = data[len(sheet_points):], triangles - len(sheet_points)
    colours = data[:, 6].copy().view(np.uint32)
    _, one, same = np.unique(np.round(data[:, :3], 3), axis=0, return_index=True, return_inverse=True)
    drawn, lit_as = triangles, data[:, 3:6]
    data, triangles = data[one], same.reshape(-1)[triangles]  # a broken stone's facets have corners of their own
    owner = np.arange(len(data))
    for _ in range(12):  # corners that share a triangle are one pebble's
        low = owner[triangles].min(1)
        for k in range(3):
            np.minimum.at(owner, triangles[:, k], low)
    names, ball, corners = np.unique(owner, return_inverse=True, return_counts=True)
    faces = np.bincount(ball[triangles[:, 0]])
    middle = np.stack([np.bincount(ball, data[:, k]) / corners for k in range(3)], 1)
    points = data[:, :3][triangles]
    normals = np.cross(points[:, 1] - points[:, 0], points[:, 2] - points[:, 0])
    out = np.einsum("ij,ij->i", normals, points.mean(1) - middle[ball[triangles[:, 0]]])
    red, clear = colours >> 24, colours & 0xFF
    up = normals[:, 1] / np.linalg.norm(normals, axis=1)
    shade = red[drawn].mean(1)  # each triangle's
    results = {
        "the sheet as it was": kept and triangles.min() >= 0,
        "every one closed": (faces == 2 * corners - 4).all() and set(corners) <= set(corners_each) and len({tuple(sorted(t)) for t in triangles}) == len(triangles),
        "faces out": (out > 0).mean() > 0.995,
        "near the sheet": (middle >= sheet_points.min(0) - 97).all() and (middle <= sheet_points.max(0) + 97).all(),
        "all over it": np.histogram2d(middle[:, 0], middle[:, 1], 4)[0].min() > len(names) / 16 / 5,
        "bright above, dark below, none clear": shade[up > 0.8].mean() > 1.25 * shade[up < -0.8].mean() and (clear == 255).all(),
        "lit as the sheet is": np.allclose(lit_as, lit_as[0], atol=1e-3),
    }
    if places is not None:
        # The sheet of the test faces along z, so a painted pebble's stone is anywhere on that line.
        apart = np.linalg.norm(places[:, None] - middle[None, :, :2], axis=2).min(1)
        results[f"one where each is painted ({(apart < 3).sum()} of {len(places)})"] = (apart < 3).mean() > 0.96
    print(f"sheet: {len(names)} pebbles, {len(triangles)} triangles, tops {shade[up > 0.8].mean() / shade[up < -0.8].mean():.2f} times as bright as undersides")
    for what, good in results.items():
        print(f"  {'ok  ' if good else 'FAIL'} {what}")
    return all(results.values())


def check_cells(lib, base, model, got, shape, texels, pebbles):
    """A sheet whose picture is read: a stone for each painted pebble where a cell is near, the cell's
    piece of the painted sheet where it is far, and nothing where it is out of sight."""
    found = np.zeros((1024, 9), np.float32)
    found = found[:lib.test_patches(found.ctypes.data_as(ctypes.c_void_p), 1024)]
    area = math.pi * np.hypot(*found[:, 2:4].T) * np.hypot(*found[:, 4:6].T) * texels.size / (texels != 0).sum()
    good = abs(len(found) - len(pebbles)) <= 3 and abs(area.sum() - 1) < 0.06
    print(f"painted sheet: {'ok  ' if good else 'FAIL'} {len(found)} pebbles found of {len(pebbles)} painted, {area.sum():.2f} of their area")
    # The picture runs two and a half times across the sheet and twice up it.
    places = np.concatenate([pebbles[:, :2] / len(texels) + [i, j] for i in range(3) for j in range(2)])
    places = np.stack([(places[:, 0] / 2.5 - 0.5) * 500, (0.5 - places[:, 1] / 2) * 400], 1)
    places = places[(np.abs(places) < [248, 198]).all(1)]

    def drawn(away, ticks=120, leave=None):
        for _ in range(ticks):  # a few of a sheet's pieces are made each tick
            lib.test_tick(away)
            if leave is not None:
                lib.test_leave(leave)
            taken = lib.skies_rock_model(ctypes.c_void_p(base + model), *map(ctypes.byref, got))
        return walk(got[0].value, got[1].value) if taken else None

    size = len(texels)
    shown = texels != 0
    sizes, covered = [], []
    for away in (90.0, 250.0, 500.0, 1000.0):
        kept = got[1].value, ctypes.string_at(got[1].value, 4096)
        data, triangles, uv, seen = drawn(away, 1)
        # aurora still has the last draw's picture coordinates to read when the next draw is made.
        good &= kept[0] is None or away == 90.0 or ctypes.string_at(kept[0], 4096) == kept[1]
        data, triangles, uv, seen = drawn(away)
        assert seen[0] == 0x11 and set(seen[1:]) == {0x08, 0x42}
        owner = np.arange(len(data))
        for _ in range(12):  # corners that share a triangle are one pebble's
            low = owner[triangles].min(1)
            for k in range(3):
                np.minimum.at(owner, triangles[:, k], low)
        names, one, corners = np.unique(owner, return_inverse=True, return_counts=True)
        faces = np.bincount(one[triangles[:, 0]])
        middle = np.stack([np.bincount(one, data[:, k]) / corners for k in range(3)], 1)
        points = data[:, :3][triangles]
        normals = np.cross(points[:, 1] - points[:, 0], points[:, 2] - points[:, 0])
        area = np.linalg.norm(normals, axis=1)
        stone = corners[one[triangles[:, 0]]] > 8
        toward = np.array([0, 0, away]) - middle[one[triangles[:, 0]]]
        facing = np.einsum("ij,ij->i", normals, toward) / np.maximum(area * np.linalg.norm(toward, axis=1), 1e-9)
        out = np.einsum("ij,ij->i", normals, points.mean(1) - middle[one[triangles[:, 0]]])
        apart = np.linalg.norm(places[:, None] - middle[None, :, :2], axis=2).min(1)
        # Where each solid's faces have the picture, five places in each: all on the painted pebble.
        share = np.array([[1, 1, 1], [4, 1, 1], [1, 4, 1], [1, 1, 4], [2, 2, 1]], float)
        share /= share.sum(1, keepdims=True)
        at = np.floor(np.einsum("pk,tkc->tpc", share, uv[stone]) * size).astype(int) % size
        solid = shown[at[..., 1], at[..., 0]].mean() if stone.any() else 1.0
        # Seen from the front: what of each card shows, and a solid's outline.
        flat = 0.0
        for t, q in zip(points[~stone], uv[~stone] * size):
            low, high = np.floor(q.min(0)).astype(int), np.ceil(q.max(0)).astype(int)
            y, x = np.mgrid[low[1]:high[1], low[0]:high[0]] + 0.5
            if np.linalg.norm(np.cross(t[1] - t[0], t[2] - t[0])) < 1e-3:
                continue  # two of a card's edges meet in one place
            det = (q[1, 0] - q[0, 0]) * (q[2, 1] - q[0, 1]) - (q[2, 0] - q[0, 0]) * (q[1, 1] - q[0, 1])
            b = ((x - q[0, 0]) * (q[2, 1] - q[0, 1]) - (q[2, 0] - q[0, 0]) * (y - q[0, 1])) / det
            c = ((q[1, 0] - q[0, 0]) * (y - q[0, 1]) - (x - q[0, 0]) * (q[1, 1] - q[0, 1])) / det
            here = (b >= 0) & (c >= 0) & (b + c < 1)
            flat += (here & shown[y.astype(int) % size, x.astype(int) % size]).sum() * np.linalg.norm(np.cross(t[1] - t[0], t[2] - t[0])) / abs(det)
        flat += np.abs(normals[stone][:, 2]).sum() / 4
        covered.append(flat / (500 * 400 * shown.mean()))
        sizes.append(len(triangles))
        counts = [int((corners == n).sum()) for n in (162, 42, 8, 4)]
        results = {
            f"one where each is painted ({(apart < 3).sum()} of {len(places)})": (apart < 3).mean() > 0.96,
            "each a solid or a card": sum(counts) == len(names) and (faces == np.where(corners > 8, corners * 2 - 4, corners - 2)).all(),
            "solids wound outward": (out[stone] > 0).mean() > 0.98 if stone.any() else True,
            "cards facing the camera": facing[~stone & (area > 1e-2)].min() > 0.99,
            f"solids covered by their own picture ({solid:.3f})": solid > 0.995,
        }
        print(f"  at {away:g} units, {counts[0]} solids of 320 faces, {counts[1]} of 80, {counts[2]} cards of eight corners, {counts[3]} of four, {lib.test_sent()} sent")
        for what, fine in results.items():
            print(f"    {'ok  ' if fine else 'FAIL'} {what}")
        good &= all(results.values())
    data, triangles, uv, seen = drawn(1500.0) or (None,) * 4
    far = data is None
    ctypes.c_float.in_dll(lib, "test_sight").value = 75.0
    in_sight = drawn(150.0)
    ctypes.c_float.in_dll(lib, "test_sight").value = 1e9
    drawn(60.0, leave=20000)
    sent = lib.test_sent() - lib.test_budget() + 20000
    data, triangles, uv, seen = drawn(1190.0)
    # What the painted cells have: the triangles still in the sheet's own plane.
    where = data[:, :3][triangles]
    here = np.abs(where[:, :, 2]).max(1) < 1e-4
    expect = np.stack([(where[here][:, :, 0] / 500 + 0.5) * 2.5, (0.5 - where[here][:, :, 1] / 400) * 2], 2)
    apart = np.abs((uv[here] - expect + 0.5) % 1 - 0.5).max()
    facing = np.cross(where[here][:, 1] - where[here][:, 0], where[here][:, 2] - where[here][:, 0])[:, 2]
    results = {
        f"{sent} corners sent when 20,000 may be": sent <= 20000,
        f"fewer triangles with distance {sizes}": all(a > b for a, b in zip(sizes, sizes[1:])),
        f"as much of the view covered as is painted ({', '.join(f'{c:.2f}' for c in covered)})": min(covered) > 0.85 and max(covered) < 1.2,
        f"some cells painted and some not at the edge ({here.sum()} and {(~here).sum()} triangles)": here.any() and not here.all(),
        "cells out of sight left out": in_sight[3].count(0x42) == 12 and in_sight[0][:, 0].max() < 90,
        "the painted ones where they were": apart < 0.002 and (facing > 0).all(),
        "far off, the sheet as it was": far,
    }
    for what, fine in results.items():
        print(f"  {'ok  ' if fine else 'FAIL'} {what}")
    return good and all(results.values())


def draw(data, triangles, uv, size, radius):
    """A small z-buffered picture with one sun and a noise for the rock's picture."""
    rng = np.random.default_rng(3)
    stone = np.zeros((128, 128))
    for step, much in ((32, 1.0), (16, 0.8), (8, 0.6), (4, 0.5), (2, 0.4)):
        grid = rng.uniform(-1, 1, (128 // step, 128 // step))
        stone += much * np.kron(grid, np.ones((step, step)))
    stone = 0.55 + 0.12 * stone
    picture = np.zeros((size, size, 3), np.uint8)
    picture[:] = (150, 170, 215)
    depth = np.full((size, size), -1e9)
    turn = np.array([[0.8, 0, 0.6], [0.18, 0.95, -0.24], [-0.57, 0.3, 0.76]])
    sun = np.array([0.75, 0.45, 0.48])
    at = data[:, :3] @ turn.T
    normal = data[:, 3:] @ turn.T
    screen = at[:, :2] * [1, -1] / radius * size * 0.46 + size / 2
    for t, st in zip(triangles, uv):
        p = screen[t]
        low = np.maximum(np.floor(p.min(0)).astype(int), 0)
        high = np.minimum(np.ceil(p.max(0)).astype(int) + 1, size)
        det = (p[1, 0] - p[0, 0]) * (p[2, 1] - p[0, 1]) - (p[2, 0] - p[0, 0]) * (p[1, 1] - p[0, 1])
        if abs(det) < 1e-6 or (high <= low).any():
            continue
        y, x = np.mgrid[low[1]:high[1], low[0]:high[0]] + 0.5
        b = ((x - p[0, 0]) * (p[2, 1] - p[0, 1]) - (p[2, 0] - p[0, 0]) * (y - p[0, 1])) / det
        c = ((p[1, 0] - p[0, 0]) * (y - p[0, 1]) - (x - p[0, 0]) * (p[1, 1] - p[0, 1])) / det
        w = np.stack([1 - b - c, b, c], -1)
        z = w @ at[t, 2]
        here = (w >= -1e-4).all(-1) & (z > depth[low[1]:high[1], low[0]:high[0]])
        n = w @ normal[t]
        n /= np.linalg.norm(n, axis=-1, keepdims=True) + 1e-9
        light = np.clip(n @ sun, 0, 1)[..., None] * [1.25, 0.95, 0.7] + np.array([0.3, 0.3, 0.42])
        q = np.clip((w @ st) * 127, 0, 127).astype(int)
        colour = np.clip(stone[q[..., 1], q[..., 0]][..., None] * [0.85, 0.72, 0.58] * light * 255, 0, 255)
        picture[low[1]:high[1], low[0]:high[0]][here] = colour[here]
        depth[low[1]:high[1], low[0]:high[0]][here] = z[here]
    return picture


def check_fine(lib, base):
    """What rocks.c hands the GPU for a card and a sheet: a stone as wide as the card, and the sheet's over its area."""
    good, rows = True, (ctypes.c_float * (14 * 512))()
    lib.test_fine_at.restype = lib.test_fine_from.restype = ctypes.c_float
    assert lib.skies_rocks_configure(b"gpu=1,stones=40,grit=0,thick=0,least=4,most=30,strewn=50")
    for name, kind, shape in (("card", 1, card(14.0)), ("sheet", 2, sheet(500.0, 400.0))):
        at = 0x60000 + kind * 0x4000
        vertices, strips = lists(*shape, first=5)
        ctypes.memmove(base + at + 0x100, vertices, len(vertices))
        ctypes.memmove(base + at + 0x2000, strips, len(strips))
        ctypes.memmove(base + at + 0x40, struct.pack("<II4f", at + 0x100, at + 0x2000, 0, 0, 0, 341.0), 24)
        ctypes.memmove(base + at, struct.pack("<II9fII f", 0, at + 0x40, *[0.0] * 9, 0, 0, 0), 0x38)
        lib.skies_rocks_note(ctypes.c_void_p(base + at), kind)
        got = [ctypes.c_void_p(7) for _ in range(3)]
        model = ctypes.c_void_p(base + at + 0x40)
        lib.test_fine_ready(0)
        waits = not lib.skies_rock_model(model, *map(ctypes.byref, got)) and not lib.skies_rock_solid(model)
        lib.test_fine_ready(1)
        drawn = lib.skies_rock_model(model, *map(ctypes.byref, got)) and ctypes.c_int16.from_address(got[1].value).value == 0xFF
        count = lib.test_fine(rows)
        stones = np.array(rows[: 14 * count]).reshape(-1, 14)
        middles, points = stones[:, [3, 7, 11]], shape[0]
        slack = 0.01 if name == "card" else 50.0
        inside = np.all(middles >= points.min(0) - slack) and np.all(middles <= points.max(0) + slack)
        sized = np.isclose(stones[:, 12], np.ptp(points, 0).max() / 2 * 1.05).all() if name == "card" else (
            stones[:, 12].min() >= 4 and stones[:, 12].max() <= 30 and np.median(stones[:, 12]) < 12)
        lib.skies_rock_model(model, *map(ctypes.byref, got))
        again = (ctypes.c_float * (14 * 512))()
        same = lib.test_fine(again) == count and again[: 14 * count] == rows[: 14 * count]
        apart = np.linalg.norm(middles[:, None] - middles[None], axis=2) + np.eye(count) * 1e9
        same &= bool(np.all(apart >= (stones[:, None, 12] + stones[None, :, 12]) * 0.94))
        shapes = np.all((stones[:, 13] >= 0) & (stones[:, 13] < 8))
        fine = bool(waits and drawn and count == (1 if name == "card" else 40) and inside and sized and same and shapes)
        print(f"GPU {name}: {'ok  ' if fine else 'FAIL'} {count} stones, {stones[:, 12].min():.1f} to {stones[:, 12].max():.1f} units")
        good &= fine
    # The same sheet again, with those that are there only round the ship; another picture coordinate makes it another model.
    assert lib.skies_rocks_configure(b"stones=40,grit=0,thick=600,least=4,most=30,strewn=50")
    vertices, strips = lists(*sheet(520.0, 400.0), first=5)
    at = 0x70000
    ctypes.memmove(base + at + 0x100, vertices, len(vertices))
    ctypes.memmove(base + at + 0x2000, strips, len(strips))
    ctypes.memmove(base + at + 0x40, struct.pack("<II4f", at + 0x100, at + 0x2000, 0, 0, 0, 341.0), 24)
    ctypes.memmove(base + at, struct.pack("<II9fII f", 0, at + 0x40, *[0.0] * 9, 0, 0, 0), 0x38)
    lib.skies_rocks_note(ctypes.c_void_p(base + at), 2)
    got = [ctypes.c_void_p(7) for _ in range(3)]
    lib.skies_rock_model(ctypes.c_void_p(base + at + 0x40), *map(ctypes.byref, got))
    rows = (ctypes.c_float * (14 * 700))()
    stones = np.array(rows[: 14 * lib.test_fine(rows)]).reshape(-1, 14)
    near = stones[:, 13] >= 0x100
    fine = near.sum() > 550 and np.all(near[-near.sum():]) and stones[near, 12].min() >= 2 and stones[near, 12].max() <= 6
    print(f"GPU sheet round the ship: {'ok  ' if fine else 'FAIL'} {near.sum()} more of 600")
    good &= bool(fine)
    # A rock that flies past: where it is, seen from the view, three quarters of its picture's size; none at the camera.
    lib.test_tick(ctypes.c_float(300.0))
    place = (ctypes.c_float * 3)(3.0, 4.0, 5.0)
    key = ctypes.c_void_p(0x1230)
    fine = lib.skies_rocks_flying(key, None, place, ctypes.c_float(0.4), 30) == 1 and lib.test_fine(rows) == 1 and abs(rows[12] - 0.3) < 1e-5
    fine &= [round(lib.test_fine_at(i), 4) for i in (3, 7, 11)] == [3.0, 4.0, round(lib.test_fine_from() + 5.0, 4)]
    print(f"GPU flying rock: {'ok  ' if fine else 'FAIL'}")
    good &= bool(fine)
    # A boulder's picture says what it is, each time as another map has it at one address: 0 brown, 1 grey, 2 ice.
    for name, red, blue, number, what in (("brown", 20, 8, 0, 0), ("blue", 18, 31, 1, 2), ("grey", 18, 23, 2, 1), ("tan", 20, 21, 3, None), ("brown again", 20, 8, 0, 0)):
        other, strips = lists(*boulder(60.0, 5 + number), first=5)
        ctypes.memmove(base + at + 0x100, other, len(other))
        ctypes.memmove(base + at + 0x2000, strips, len(strips))
        texel = np.full(256, 0x8000 | red << 10 | 16 << 5 | blue, ">u2").tobytes()
        ctypes.memmove(base + 0x80000, texel, len(texel))
        lib.test_picture(16)
        lib.skies_rocks_note(ctypes.c_void_p(base + at), 0)
        taken = lib.skies_rock_model(ctypes.c_void_p(base + at + 0x40), *map(ctypes.byref, got)) != 0
        fine = taken == (what is not None) and (not taken or lib.test_fine_what() == what)
        if what == 2:  # as large as the game's, upright
            assert lib.test_fine(rows) == 1
            points, turned = boulder(60.0, 5 + number)[0], np.array(rows[:12]).reshape(3, 4)
            fine &= np.allclose(np.abs(turned[:, :3]).sum(1), np.ptp(points, axis=0) / 2) and rows[4] == rows[6] == 0
        print(f"GPU {name} boulder: {'ok  ' if fine else 'FAIL'} {('a brown stone', 'a grey stone', 'ice')[lib.test_fine_what()] if taken else 'left alone'}")
        good &= bool(fine)
    # An iceberg of two pieces that don't touch, in two strip chunks: the last drawn is the second.
    points, normals, faces, uv = boulder(60.0, 6)
    two = np.concatenate([points, points * 0.5 + [200.0, 0.0, 0.0]]), np.tile(normals, (2, 1)), faces + [[k + len(points) for k in f] for f in faces], np.tile(uv, (2, 1))
    vertices, strips = lists(*two, first=5, chunks=2)
    ctypes.memmove(base + at + 0x100, vertices, len(vertices))
    ctypes.memmove(base + at + 0x2000, strips, len(strips))
    texel = np.full(256, 0x8000 | 18 << 10 | 16 << 5 | 31, ">u2").tobytes()
    ctypes.memmove(base + 0x80000, texel, len(texel))
    lib.skies_rocks_note(ctypes.c_void_p(base + at), 0)
    fine = lib.skies_rock_model(ctypes.c_void_p(base + at + 0x40), *map(ctypes.byref, got)) != 0 and lib.test_fine(rows) == 1
    fine &= rows[3] > 150 and abs(np.abs(rows[4:7]).sum() - np.ptp(points[:, 1]) / 4) < 0.01
    print(f"GPU iceberg of two pieces: {'ok  ' if fine else 'FAIL'}")
    return good and bool(fine)


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--picture")
    parser.add_argument("--words", default="")
    options = parser.parse_args()
    with tempfile.TemporaryDirectory() as folder:
        library = pathlib.Path(folder) / "rocks.so"
        for compiler, source, name in (("cc", HERE / "rocks_test.c", "rocks.o"), ("c++", HERE.parents[1] / "src/formats/texture_images.cpp", "images.o")):
            standard = "-std=gnu11" if compiler == "cc" else "-std=c++20"
            subprocess.run([compiler, standard, "-O2", "-fPIC", "-c", source, "-o", library.with_name(name)], check=True)
        subprocess.run(["c++", "-shared", "-o", library, library.with_name("rocks.o"), library.with_name("images.o"), "-lm"], check=True)
        lib = ctypes.CDLL(str(library))
        lib.test_memory.restype = ctypes.c_void_p
        lib.test_tick.argtypes = [ctypes.c_float]
        base = lib.test_memory()
        assert not lib.skies_rocks_configure(b"nonsense=1") and not lib.skies_rocks_configure(b"detail=99")
        assert lib.skies_rocks_configure(",".join(filter(None, ["gpu=0", options.words])).encode())
        good, pictures = True, []
        cases = [(f"boulder {i}", boulder(60.0, i), 60.0, False) for i in range(3)]
        cases += [("card", card(14.0), 14.0, False), ("clear box", boulder(60.0, 9), 60.0, True)]
        cases += [("sheet", sheet(500.0, 400.0), 341.0, False)]
        wall = sheet(500.0, 400.0)
        wall[0][:, 2] = 0.0
        wall[3][:] *= [2.5, 2.0]
        cases += [("painted sheet", wall, 341.0, False)]
        texels, pebbles = painted(256)
        ctypes.memmove(base + 0x80000, texels.reshape(64, 4, 64, 4).transpose(0, 2, 1, 3).tobytes(), 256 * 256 * 2)
        for number, (name, shape, radius, clear) in enumerate(cases):
            at = 0x1000 + number * 0x4000
            vertices, strips = lists(*shape, first=5, clear=clear, chunks=2 if name == "painted sheet" else 1)
            v, s, model, node = at + 0x100, at + 0x1800, at + 0x40, at
            ctypes.memmove(base + v, vertices, len(vertices))
            ctypes.memmove(base + s, strips, len(strips))
            ctypes.memmove(base + model, struct.pack("<II4f", v, s, 0, 0, 0, radius), 24)
            ctypes.memmove(base + node, struct.pack("<II9fII f", 0, model, *[0.0] * 9, 0, 0, 0), 0x38)
            is_sheet = name.endswith("sheet")
            lib.test_picture(256 if name == "painted sheet" else 0)
            kind = 1 if name == "card" else 2 if is_sheet else 0
            lib.skies_rocks_note(ctypes.c_void_p(base + node), kind)
            lib.skies_rocks_note(ctypes.c_void_p(base + node), kind)  # the second tick finds the first's
            got = [ctypes.c_void_p() for _ in range(3)]
            lib.test_tick(0.0)
            taken = lib.skies_rock_model(ctypes.c_void_p(base + model), *map(ctypes.byref, got))
            if clear:
                print(f"{name}: {'FAIL taken' if taken else 'ok   left alone'}")
                good &= not taken
                continue
            assert taken or name == "painted sheet", name
            if name == "painted sheet":
                good &= check_cells(lib, base, model, got, shape, texels, pebbles)
                continue
            data, triangles, uv, seen = walk(got[0].value, got[1].value)
            # A sheet whose picture can't be read is kept.
            assert seen == ([0x11, 0x08, 0x41, 0x40] if is_sheet else [0x11, 0x08, 0x42]) and got[2].value
            made = data[len(shape[0]):]
            centre = (shape[0].min(0) + shape[0].max(0)) / 2
            reach = np.linalg.norm(shape[0] - centre, axis=1).max()
            unturned = lib.skies_rock_solid(ctypes.c_void_p(base + model)) != 0
            print(f"{name}: {'ok  ' if unturned == (name == 'card') else 'FAIL'} {'stays as its node has it' if unturned else 'turned as before'}")
            good &= unturned == (name == "card")
            if is_sheet:
                for away, corners_each in ((0.0, (12, 42)), (2.0, (6, 12)), (5.0, (4, 6))):
                    lib.test_tick(away * radius)
                    assert lib.skies_rock_model(ctypes.c_void_p(base + model), *map(ctypes.byref, got))
                    data, triangles, _, _ = walk(got[0].value, got[1].value)
                    good &= check_pebbles(data, triangles, shape[0], corners_each)
                continue
            good &= check(name, made, triangles - len(shape[0]), uv, centre, reach)
            if name != "card":
                apart = np.abs(shape[3][:, None] - uv.reshape(1, -1, 2)).max(2).min(1).max()
                print(f"  {'ok  ' if apart < 0.005 else 'FAIL'} the picture where the original has it")
                good &= apart < 0.005
            if options.picture and number in (0, 1, 3):
                old = walk(base + v, base + s)
                pictures.append(np.vstack([draw(*old[:3], 420, radius), draw(data, triangles, uv, 420, radius)]))
            if name != "sheet":
                sizes = [len(triangles)]
                for away in (9.0, 30.0):
                    lib.test_tick(away * radius)
                    assert lib.skies_rock_model(ctypes.c_void_p(base + model), *map(ctypes.byref, got))
                    data, triangles, uv, _ = walk(got[0].value, got[1].value)
                    sizes.append(len(triangles))
                    good &= check(f"{name} at {away:g} radii", data[len(shape[0]):], triangles - len(shape[0]), uv, centre, reach)
                times = 0
                while times < 2500 and lib.skies_rock_model(ctypes.c_void_p(base + model), *map(ctypes.byref, got)):
                    times += 1
                fewer, bounded = sizes[0] > sizes[1] > sizes[2], (times < 2500) == (name != "card")
                print(f"  {'ok  ' if fewer else 'FAIL'} fewer triangles with distance {sizes}")
                print(f"  {'ok  ' if bounded else 'FAIL'} {'never stops: its card would show edge on' if name == 'card' else f'stops at the budget, after {times} more'}")
                good &= fewer and bounded
            # Another map's model at the same place is not mistaken for it.
            ctypes.c_float.from_address(base + v + 8).value += 1.0
            assert not lib.skies_rock_model(ctypes.c_void_p(base + model), *map(ctypes.byref, got))
        good &= check_fine(lib, base)
    if options.picture:
        from PIL import Image
        Image.fromarray(np.hstack(pictures)).save(options.picture)
    print("passed" if good else "FAILED")
    return 0 if good else 1


if __name__ == "__main__":
    sys.exit(main())
