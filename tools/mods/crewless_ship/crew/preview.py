#!/usr/bin/env python3
"""Draws one of the crew without the game: its body as build() makes it, in a pose of its motions, from some sides.

    python tools/mods/crewless_ship/crew/preview.py moll --skins FOLDER [--motion shoot --frames 0 12 20]
        [--turns 20 200] [--near head] [-o moll.png]

A picture a turn, and a row a frame. It is a drawer of its own, so it tells how a body is shaped, painted and moved, not
how the battle's lights fall on it.
"""

import argparse
import importlib
import json
import math
import sys
from pathlib import Path

import numpy as np
from PIL import Image

from people import preorder

sys.path.insert(0, str(Path(__file__).resolve().parent))   # first: the pagoda's folder has crow_*.py files too

WAY = np.array([0.35, 0.75, 0.56])


def draw(parts, world, pictures, turn, size, middle, high, hidden=()):
    """world: {part: (its turn, its place)}; turn: degrees round from the front."""
    w, h = size
    a = math.radians(turn)
    look = np.array([[math.cos(a), 0, -math.sin(a)], [0, 1, 0], [math.sin(a), 0, math.cos(a)]])
    look = np.array([[1, 0, 0], [0, math.cos(0.12), -math.sin(0.12)], [0, math.sin(0.12), math.cos(0.12)]]) @ look
    image, depth = np.zeros((h, w, 3)) + (0.36, 0.40, 0.46), np.full((h, w), -1e9)
    scale = h / high
    for part in parts:
        if part.hidden and part.name not in hidden:
            continue
        for paint, corners in part.faces:
            places, ways, uvs = [], [], []
            for p, i, uv in corners:
                r, at = world[p.name]
                place, normal, _ = p.corners[i]
                places.append(look @ (at + r @ np.array(place) - middle))
                ways.append(look @ r @ np.array(normal))
                uvs.append(uv)
            q = np.array(places)
            x, y, z = w / 2 + q[:, 0] * scale, h / 2 - q[:, 1] * scale, q[:, 2]
            area = (x[1] - x[0]) * (y[2] - y[0]) - (x[2] - x[0]) * (y[1] - y[0])
            solid = paint.blend == "solid"
            if abs(area) < 1e-9 or solid and area > 0:
                continue
            x0, x1 = max(int(x.min()), 0), min(int(x.max()) + 2, w)
            y0, y1 = max(int(y.min()), 0), min(int(y.max()) + 2, h)
            if x0 >= x1 or y0 >= y1:
                continue
            px, py = np.meshgrid(np.arange(x0, x1) + 0.5, np.arange(y0, y1) + 0.5)
            b = ((x[2] - x[0]) * (py - y[0]) - (px - x[0]) * (y[2] - y[0])) / -area
            c = ((px - x[0]) * (y[1] - y[0]) - (x[1] - x[0]) * (py - y[0])) / -area
            on = (b >= -1e-6) & (c >= -1e-6) & (b + c <= 1 + 1e-6)
            deep = z[0] + b * (z[1] - z[0]) + c * (z[2] - z[0])
            on &= deep > depth[y0:y1, x0:x1]
            if not on.any():
                continue
            b, c = b[on][:, None], c[on][:, None]
            uv = np.array(uvs[0]) * (1 - b - c) + np.array(uvs[1]) * b + np.array(uvs[2]) * c
            rgba = pictures[paint.picture].rgba
            th, tw = rgba.shape[:2]
            colour = rgba[np.floor(uv[:, 1] * th).astype(int) % th, np.floor(uv[:, 0] * tw).astype(int) % tw, :3] / 255
            spot = image[y0:y1, x0:x1]
            if solid:
                n = np.array(ways[0]) * (1 - b - c) + np.array(ways[1]) * b + np.array(ways[2]) * c
                lit = 0.50 + 0.62 * np.clip(n @ WAY / np.maximum(np.linalg.norm(n, axis=1), 1e-6), 0, 1)
                spot[on] = colour * lit[:, None]
                depth[y0:y1, x0:x1][on] = deep[on]
            else:
                spot[on] = spot[on] + colour
    return np.clip(image, 0, 1)


def where_parts(rig, tracks, frame):
    """Each part's turn and place in a frame of what play() gives."""
    from pearl_file import turn_of
    out = {}

    def walk(part, r, p):
        got = tracks.get(part, {})
        turn = turn_of(got["ang"][frame]) if "ang" in got else turn_of(part.angles)
        size = got["scale"][frame] if "scale" in got else part.scale
        here = p + r @ np.array(got["pos"][frame] if "pos" in got else part.at)
        r = r @ turn * np.asarray(size)
        out[part.name] = (r, here)
        for child in part.children:
            walk(child, r, here)
    walk(rig.root, np.eye(3), np.zeros(3))
    return out


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("name")
    p.add_argument("--skins", required=True)
    p.add_argument("--motion", help="one of its MOTIONS; none is the body at rest")
    p.add_argument("--frames", type=int, nargs="+", default=[0])
    p.add_argument("--turns", type=float, nargs="+", default=[20, 110, 200])
    p.add_argument("--near", help="a joint to look at from close by")
    p.add_argument("--high", type=float, help="how much of the world is seen")
    p.add_argument("--show", nargs="*", default=[], help="hidden parts that are drawn")
    p.add_argument("--size", type=int, nargs=2, default=[460, 560])
    p.add_argument("--pictures", help="a folder that gets the body's pictures")
    p.add_argument("-o", "--output", default="preview.png")
    a = p.parse_args()
    body = importlib.import_module(a.name + "_body")
    skin = json.loads((Path(a.skins) / f"{a.name}.json").read_text(encoding="utf-8"))
    pictures, rig = body.pictures(skin), body.build(skin)
    if a.pictures:
        for name, picture in pictures.items():
            Image.fromarray(picture.rgba[..., :3]).save(Path(a.pictures) / f"{name}.png")
    tracks = importlib.import_module(a.name + "_moves").play(rig, a.motion)[1] if a.motion else {}
    parts, rows = list(preorder([rig.root])), []
    corners = sum(len(q.corners) for q in parts)
    print(f"{len(parts)} parts, {corners} corners, {sum(len(q.faces) for q in parts)} triangles")
    for frame in a.frames:
        world = where_parts(rig, tracks, frame)
        middle = world[a.near][1] if a.near else np.array([0.0, 10.4, 0.0])
        high = a.high or (9.0 if a.near else 25.0)
        rows.append(np.concatenate([draw(parts, world, pictures, t, a.size, middle, high, a.show) for t in a.turns], 1))
    Image.fromarray((np.concatenate(rows) * 255).astype(np.uint8)).save(a.output)


if __name__ == "__main__":
    main()
