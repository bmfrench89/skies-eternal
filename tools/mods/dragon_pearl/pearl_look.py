"""Draws the Dragon Pearl's scene out of the finished archive, to look at without the game.

    python pearl_look.py ARCHIVE OUT_DIR

storyboard.png: every beat near its first frame, at its middle and at its last, through the beat's
own camera, then the end through a view of the battle's kind. models.png: each model alone. Only
numpy and Pillow are needed.

It is a plain renderer that keeps the rules of the game's effect drawer that this move leans on:
a model's motion runs a row a frame from its command's start, the picture is seen through the
camera of the frame before, solid strips come first, the see-through ones after them from the
farthest root to the nearest, `shade` strips take their place in the picture from the corners'
normals, and light goes by its grey twice. Aika, three enemies and the arena are stand-ins, and
the lights, the tint and the shadows the battle puts on them are not here. What the game's own
drawer makes of the same archive is still the better judge.
"""

import math
import sys
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw

import pearl_layout as L
from pearl_file import BLENDS, FACTORS, gltf_export, gx_texture, new_model, ninja

WIDE, HIGH = 640, 480               # drawn at this size, shown at half of it
FOCAL = HIGH / 2 / math.tan(math.radians(L.FOV_DEGREES / 2))
NEAR = 1.0
BLEND_NAMES = {(FACTORS[s], FACTORS[d], late): name for name, (s, d, late) in BLENDS.items()}
REST = ((-58.0, 44.0, -34.0), (0.0, 8.0, 34.0))     # a view like the battle's own, for the end
STAGE_GONE, STAGE_BACK = 20, 282    # the scene's stage_fade: the arena goes under a whole night
FLASH = (251, 254, 2, 12, (1.0, 0.98, 0.93))        # first, last, frames in and out, colour
STRIKES = ((0.0, 252), (-20.0, 254), (20.0, 254))   # when ALLHIT's ring is at each stand-in


class Model:
    """A model of the archive: its corners, its triangles by the paint they are drawn with, and the
    motion of its parts."""

    def __init__(self, blob):
        file = ninja.ModelFile(blob)
        record = file.records[0]
        reference = record.models[0]
        self.nodes, self.motion = reference.model.nodes, record.motions[0]
        by_name = file.texture_by_name()
        self.pictures = [picture_of(by_name[name.lower()]) for name in reference.textures.names]
        corners = {}
        for n, node in enumerate(self.nodes):
            for chunk in node.model.vertex_chunks if node.model else ():
                for k, (place, normal, word) in enumerate(chunk.records):
                    colour = [255] * 4 if word is None else [word >> s & 255 for s in (24, 16, 8, 0)]
                    corners[chunk.index + k] = (n, place, normal or (0, 1, 0), colour)
        rows = [corners[i] for i in range(len(corners))]
        self.owner = np.array([r[0] for r in rows])
        self.places, self.normals = np.array([r[1] for r in rows], float), np.array([r[2] for r in rows], float)
        self.colours = np.array([r[3] for r in rows], float) / 255
        self.fades = all(c.type == 0x29 for node in self.nodes if node.model for c in node.model.vertex_chunks)
        self.groups = []            # [paint, [corner triples], [(u, v) triples]]
        for node in self.nodes:
            paint, picture = None, None
            for op in node.model.polygons if node.model and node.model.polygons else ():
                if op.kind == "material":
                    paint = (op.word >> 11 & 7, op.word >> 8 & 7, (op.values[1] >> 8) / 255)
                elif op.kind == "texture":
                    picture = (op.unit & 0x1FFF, bool(op.word & 0x2000), bool(op.word & 0x1000))
                elif op.kind == "strip":
                    flags = op.word >> 8
                    look = (BLEND_NAMES[paint[0], paint[1], bool(flags & 8)], bool(flags & 0x40), paint[2], picture)
                    if not self.groups or self.groups[-1][0] != look:
                        self.groups.append([look, [], []])
                    unit = {0x40: 1, 0x41: 256, 0x42: 1024}[op.op]
                    for strip in op.strips:
                        ids = [c[0] for c in strip.corners]
                        uvs = [(c[1][0] / unit, c[1][1] / unit) if c[1] else (0.0, 0.0) for c in strip.corners]
                        self.groups[-1][1] += zip(ids, ids[1:], ids[2:])
                        self.groups[-1][2] += zip(uvs, uvs[1:], uvs[2:])
        self.groups = [(look, np.array(ids), np.array(uvs, float)) for look, ids, uvs in self.groups]
        self.largest = np.bincount(self.owner).argmax()     # a dragon's head, the pearl's ball

    def stand(self, row):
        """Every corner's place and normal at a row of the motion, and every part's place."""
        matrices = []
        for node, tracks in zip(self.nodes, self.motion.nodes):
            value = {"pos": node.pos, "ang": node.angles, "scale": node.scale}
            for name, keys in tracks.items():
                times = [k[0] for k in keys]
                value[name] = [np.interp(row, times, [k[1][i] for k in keys]) for i in range(3)]
            own = gltf_export.m_translate(value["pos"]) @ gltf_export.m_euler(value["ang"], False)
            own = own @ gltf_export.m_scale(value["scale"])
            matrices.append(own if node.parent is None else matrices[node.parent] @ own)
        m = np.array(matrices)[self.owner]
        return (np.einsum("nij,nj->ni", m[:, :3, :3], self.places) + m[:, :3, 3],
                np.einsum("nij,nj->ni", m[:, :3, :3], self.normals), np.array(matrices)[:, :3, 3])


def picture_of(texture):
    size = gx_texture.base_level_size(texture.format, texture.width, texture.height)
    data = texture.image[texture.texels:texture.texels + size]
    return gx_texture.decode(texture.format, texture.width, texture.height, data).astype(float) / 255


def colour_at(picture, uv, clamp):
    """The picture's colour at each (u, v), smooth between its dots."""
    size = np.array(picture.shape[1::-1])
    at = uv * size - 0.5
    low = np.floor(at).astype(int)
    part = at - low
    out = 0.0
    for dx in (0, 1):
        for dy in (0, 1):
            cell = low + (dx, dy)
            x, y = (np.clip(cell[:, i], 0, size[i] - 1) if clamp[i] else cell[:, i] % size[i] for i in (0, 1))
            weight = (part[:, 0] if dx else 1 - part[:, 0]) * (part[:, 1] if dy else 1 - part[:, 1])
            out = out + picture[y, x] * weight[:, None]
    return out


def in_front(points, extra):
    """Triangles cut where they pass behind the eye. points (n, 3, 3), extra (n, 3, k)."""
    whole = np.concatenate([points, extra], axis=2)
    ahead = -points[:, :, 2] > NEAR
    out = [whole[ahead.all(axis=1)]]
    for t in whole[ahead.any(axis=1) & ~ahead.all(axis=1)]:
        shape = []
        for a, b in zip(t, np.roll(t, -1, axis=0)):
            if -a[2] > NEAR:
                shape.append(a)
            if (-a[2] > NEAR) != (-b[2] > NEAR):
                shape.append(a + (b - a) * ((-NEAR - a[2]) / (b[2] - a[2])))
        out += [np.array([[shape[0], shape[k], shape[k + 1]]]) for k in range(1, len(shape) - 1)]
    whole = np.concatenate(out)
    return whole[:, :, :3], whole[:, :, 3:]


def dots(points, extra):
    """The dots of the picture that triangles cover: (dot, nearness, the extra values there)."""
    points, extra = in_front(points, extra)
    near = 1.0 / -points[:, :, 2]
    x, y = WIDE / 2 + FOCAL * points[:, :, 0] * near, HIGH / 2 - FOCAL * points[:, :, 1] * near
    left, top = np.clip(np.floor(x.min(axis=1)), 0, WIDE), np.clip(np.floor(y.min(axis=1)), 0, HIGH)
    right, foot = np.clip(np.ceil(x.max(axis=1)), 0, WIDE), np.clip(np.ceil(y.max(axis=1)), 0, HIGH)
    span = np.maximum(right - left, foot - top)
    area = (x[:, 1] - x[:, 0]) * (y[:, 2] - y[:, 0]) - (x[:, 2] - x[:, 0]) * (y[:, 1] - y[:, 0])
    seen = (span > 0) & (np.abs(area) > 1e-9)
    found = [(np.zeros(0, int), np.zeros(0), np.zeros((0, extra.shape[2])))]
    side = 1
    while seen.any():
        some = np.flatnonzero(seen & (span <= side))
        seen[some] = False
        step = max(1, (1 << 21) // side ** 2)
        for k in range(0, len(some), step):
            t = some[k:k + step]
            px = left[t][:, None, None] + np.arange(side)[None, None, :]
            py = top[t][:, None, None] + np.arange(side)[None, :, None]
            cx, cy, a = px + 0.5, py + 0.5, area[t][:, None, None]
            corner = [(x[t, i][:, None, None], y[t, i][:, None, None]) for i in range(3)]
            w = [((corner[i][0] - cx) * (corner[j][1] - cy) - (corner[j][0] - cx) * (corner[i][1] - cy)) / a
                 for i, j in ((1, 2), (2, 0), (0, 1))]
            n, r, c = np.nonzero((w[0] >= 0) & (w[1] >= 0) & (w[2] >= 0) & (px < WIDE) & (py < HIGH))
            share = np.stack([w[i][n, r, c] * near[t][n, i] for i in range(3)], axis=1)
            total = share.sum(axis=1)
            value = np.einsum("ni,nik->nk", share, extra[t][n]) / total[:, None]
            found.append(((py[n, r, 0] * WIDE + px[n, 0, c]).astype(int), total, value))
        side *= 2
    return tuple(np.concatenate(parts) for parts in zip(*found))


class View:
    """One picture: what is drawn into it is seen from `eye` towards `target`."""

    def __init__(self, eye, target, ground):
        eye, ahead = np.array(eye, float), np.subtract(target, eye)
        ahead = ahead / np.linalg.norm(ahead)
        right = np.cross(ahead, (0.0, 1.0, 0.0))
        right /= np.linalg.norm(right)
        self.eye, self.turn = eye, np.stack([right, np.cross(right, ahead), -ahead])
        self.frame = np.tile(np.array(ground, float), (WIDE * HIGH, 1))
        self.near = np.zeros(WIDE * HIGH)
        self.late = []

    def solid(self, triangles, colours):
        """Plain triangles, for the stand-ins."""
        dot, near, value = dots((triangles - self.eye) @ self.turn.T, colours)
        np.maximum.at(self.near, dot, near)
        front = near >= self.near[dot]
        self.frame[dot[front]] = value[front]

    def model(self, model, row, fade=0.0, place=(0.0, 0.0, 0.0), about=0.0):
        """A model at a row of its motion. Its solid parts go in now, the rest waits for `finish`."""
        places, normals, parts = model.stand(row)
        turn = gltf_export.m_rot("y", about)[:3, :3]
        places, normals = places @ turn.T + place, normals @ turn.T
        far = float(np.sum((turn @ parts[0] + place - self.eye) ** 2))
        seen, facing = (places - self.eye) @ self.turn.T, normals @ self.turn.T
        for k, (look, ids, uvs) in enumerate(model.groups):
            blend, by_normal, strength, (number, *clamp) = look
            colours = model.colours.copy()
            if model.fades:
                colours[:, 3] = np.clip(strength + fade, 0, 1)
            if by_normal:
                uvs = np.stack([0.5 + facing[ids][:, :, 0] / 2, 0.5 - facing[ids][:, :, 1] / 2], axis=2)
                clamp = (True, True)
            corners = np.concatenate([uvs, colours[ids]], axis=2)
            job = (far, k, blend, seen[ids], corners, model.pictures[number], clamp)
            if blend in ("solid", "shade", "sheen"):
                self.draw(*job[2:])
            else:
                self.late.append(job)

    def draw(self, blend, points, extra, picture, clamp):
        dot, near, value = dots(points, extra)
        front = near >= self.near[dot] * (1.0 if blend == "solid" else 1 - 2e-4)
        dot, near, value = dot[front], near[front], value[front]
        colour = colour_at(picture, value[:, :2], clamp) * value[:, 2:]
        if blend == "solid":
            np.maximum.at(self.near, dot, near)
            front = near >= self.near[dot]
            self.frame[dot[front]] = colour[front, :3]
        elif blend in ("light", "sheen"):
            for c in range(3):
                self.frame[:, c] += np.bincount(dot, colour[:, c] * colour[:, 3], WIDE * HIGH)
        while blend in ("shade", "veil") and len(dot):      # one layer at a time
            at, first = np.unique(dot, return_index=True)
            if blend == "shade":
                self.frame[at] *= 2 * colour[first, :3]
                break
            alpha = colour[first, 3:]
            self.frame[at] = self.frame[at] * (1 - alpha) + colour[first, :3] * alpha
            rest = np.ones(len(dot), bool)
            rest[first] = False
            dot, colour = dot[rest], colour[rest]
        np.minimum(self.frame, 1.0, out=self.frame)

    def finish(self, flash=0.0, tint=(1.0, 1.0, 1.0)):
        for job in sorted(self.late, key=lambda j: (-j[0], j[1])):
            self.draw(*job[2:])
        frame = self.frame + np.array(tint) * flash         # the flash is added, as the scene's flags ask
        picture = (np.clip(frame, 0, 1).reshape(HIGH, WIDE, 3) * 255 + 0.5).astype(np.uint8)
        return Image.fromarray(picture).resize((WIDE // 2, HIGH // 2), Image.LANCZOS)


# --- stand-ins --------------------------------------------------------------------------------------


def turned(rings, place, heading, sides=12):
    """A figure of rings from the ground up: [(height, forward, half its width, half its depth, colour)]."""
    triangles, colours = [], []
    light = np.array([0.4, 0.75, -0.5]) / np.linalg.norm([0.4, 0.75, 0.5])
    grid = []
    for y, z, wide, deep, colour in rings:
        angles = 2 * math.pi * np.arange(sides + 1) / sides
        points = np.stack([wide * np.sin(angles), angles * 0 + y, z + deep * np.cos(angles)], axis=1)
        points = points * (heading, 1, heading) + place
        way = np.stack([np.sin(angles), angles * 0 + 0.2, np.cos(angles)], axis=1) * (heading, 1, heading)
        grid.append((points, np.array(colour) * (0.40 + 0.60 * np.clip(way @ light, 0, 1))[:, None]))
    for (a, p), (b, q) in zip(grid, grid[1:]):
        for k in range(sides):
            triangles += [(a[k], a[k + 1], b[k + 1]), (a[k], b[k + 1], b[k])]
            colours += [(p[k], p[k + 1], q[k + 1]), (p[k], q[k + 1], q[k])]
    return np.array(triangles), np.array(colours)


DRESS, SKIN, HAIR, BOOT = (0.92, 0.68, 0.20), (0.92, 0.74, 0.58), (0.88, 0.38, 0.14), (0.42, 0.25, 0.16)
HIDE, BELLY, HORN = (0.34, 0.26, 0.44), (0.52, 0.22, 0.28), (0.80, 0.74, 0.64)
AIKA = ((0, 0, 1.9, 1.3, BOOT), (4.2, 0, 1.8, 1.2, BOOT), (6.2, 0, 1.8, 1.2, SKIN), (6.6, 0, 3.0, 2.5, DRESS),
        (9.4, 0, 1.6, 1.3, DRESS), (12.6, 0, 2.2, 1.3, DRESS), (13.4, 0, 0.8, 0.8, SKIN), (14.2, 0, 1.8, 1.7, SKIN),
        (15.6, -0.2, 2.6, 2.0, HAIR), (17.2, -0.3, 2.1, 1.9, HAIR), (18.0, -0.3, 0.2, 0.2, HAIR))
ENEMY = ((0, 0, 4.0, 2.4, HIDE), (7, 0, 3.8, 2.8, BELLY), (14.5, 0, 6.0, 3.6, HIDE), (17.4, 0, 2.2, 1.8, HIDE),
         (19, 0.5, 2.5, 2.4, HIDE), (21.2, 0.2, 2.6, 2.0, HORN), (22, 0, 0.3, 0.3, HORN))


def arena():
    """A floor of flags, seen before the night comes and after it goes."""
    triangles, colours = [], []
    for i, (inner, outer) in enumerate(((0.1, 18), (18, 40), (40, 70), (70, 110), (110, 170))):
        for k in range(32):
            a, b = 2 * math.pi * k / 32, 2 * math.pi * (k + 1) / 32
            shade = np.array((0.50, 0.40, 0.31)) * (0.86 + 0.20 * ((i + k) % 2))
            p, q, r, s = ((d * math.sin(t), 0.0, 30 + d * math.cos(t))
                          for d, t in ((inner, a), (outer, a), (outer, b), (inner, b)))
            triangles += [(p, q, r), (p, r, s)]
            colours += [(shade,) * 3] * 2
    return np.array(triangles), np.array(colours)


# --- the scene -------------------------------------------------------------------------------------


def seen_from(cameras, frame):
    """The eye and the target of the picture of a frame: the row its camera stood at a frame before."""
    for name, first, last, model_id in L.BEATS:
        if first + 1 < frame <= last + 1:
            return new_model.sample_camera(cameras[model_id], 0, frame - 1 - first)
    return REST


def scene_picture(models, cameras, frame):
    eye, target = seen_from(cameras, frame)
    view = View(eye, target, (0.42, 0.34, 0.44))
    if not STAGE_GONE <= frame < STAGE_BACK:
        view.solid(*arena())
    view.solid(*turned(AIKA, (0.0, 0.0, 0.0), 1))
    for x in L.ENEMY_XS:
        view.solid(*turned(ENEMY, (x, 0.0, L.ENEMY_Z), -1))
    for model_id, (_, start, finish, fade_in, fade_out) in L.PIECES.items():
        if start < frame <= finish + max(fade_out - 1, 0):
            coming = (frame - start + 1) / fade_in - 1 if fade_in else 0.0
            going = -(frame - finish + 1) / fade_out if fade_out and frame >= finish else 0.0
            view.model(models[model_id], frame - start, min(coming, going, 0.0))
    for model_id, (_, start, finish, _, _) in L.STRIKE_PIECES.items():
        for x, hit in STRIKES:
            if hit + start < frame <= hit + finish:
                view.model(models[model_id], frame - hit - start, 0.0, (x, 0.0, L.ENEMY_Z), math.pi)
    first, last, rising, falling, tint = FLASH
    flash = min((frame - first + 1) / rising, 1 - (frame - last) / falling, 1.0) if frame >= first else 0.0
    return view.finish(max(flash, 0.0), tint)


def sheet(cells, columns, path):
    """[(label, picture)] in rows."""
    wide, high = cells[0][1].size
    rows = (len(cells) + columns - 1) // columns
    out = Image.new("RGB", (columns * (wide + 4), rows * (high + 18)), (16, 16, 20))
    pen = ImageDraw.Draw(out)
    for i, (label, picture) in enumerate(cells):
        x, y = i % columns * (wide + 4) + 2, i // columns * (high + 18)
        pen.text((x + 2, y + 3), label, fill=(230, 226, 210))
        out.paste(picture, (x, y + 16))
    out.save(path)
    return path


def read(data):
    members = dict(ninja.archive_members(data))
    ids = {beat[3] for beat in L.BEATS}
    return ({key: Model(blob) for key, blob in members.items() if key not in ids},
            {key: ninja.ModelFile(members[key]).records[0] for key in ids})


def storyboard(data, out):
    models, cameras = read(data)
    cells = []
    for name, first, last, _ in L.BEATS:
        for frame in (first + 2, (first + last) // 2 + 1, last + 1):
            cells.append((f"{name}, frame {frame}", scene_picture(models, cameras, frame)))
    for frame in (284, 293, L.FINISH - 4):
        cells.append((f"the end, frame {frame}", scene_picture(models, cameras, frame)))
    return sheet(cells, 3, Path(out) / "storyboard.png")


# model, the scene's frame it is seen at, the eye, the target; "near": both from its largest part, as
# it flies (to its left, up, ahead)
ALONE = (
    (5001100, 127, (19, 6, 18), (0, 0, -2), "near"),
    (5001100, 212, (0, 30, -8), (-6, 46, 55), ""),
    (5001101, 161, (-19, 6, 18), (0, 0, -2), "near"),
    (5001101, 212, (0, 30, -8), (-3, 33, 55), ""),
    (5001200, 46, (0, 46, 20), (0, 0, 0), ""),
    (5001300, 60, (9, 5, -20), (0, 1, 0), "near"),
    (5001400, 100, (0, 20, -60), (0, 34, 60), ""),
    (5001240, 182, (0, 62, 8), (0, 0, 56), ""),
    (5001310, 257, (18, 22, 4), (0, 12, 55), ""),
    (5001320, 6, (6, 14, 40), (0, 11, 4), ""),
    (5001230, 262, (6, 18, 10), (0, 19, 55), ""),
    (5001231, 262, (6, 18, 10), (0, 19, 55), ""),
)


def portraits(data, out):
    models, _ = read(data)
    cells = []
    for model_id, frame, eye, target, near in ALONE:
        what, start = {**L.PIECES, **L.STRIKE_PIECES}[model_id][:2]
        model = models[model_id]
        about, axes = np.zeros(3), np.identity(3)
        if near:
            before, about, after = (model.stand(frame - start + k)[2][model.largest] for k in (-1, 0, 1))
            ahead = (after - before) * (1, 0, 1) / np.hypot(*(after - before)[[0, 2]])
            axes = np.stack([np.cross((0, 1, 0), ahead), (0, 1, 0), ahead])
        picture = View(about + eye @ axes, about + target @ axes, (0.030, 0.055, 0.150))
        picture.model(model, frame - start)
        cells.append((f"{model_id} {what}, frame {frame}", picture.finish()))
    return sheet(cells, 4, Path(out) / "models.png")


def main():
    data, out = Path(sys.argv[1]).read_bytes(), Path(sys.argv[2])
    out.mkdir(parents=True, exist_ok=True)
    print("wrote", storyboard(data, out))
    print("wrote", portraits(data, out))


if __name__ == "__main__":
    main()
