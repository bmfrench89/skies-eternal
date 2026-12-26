"""Everything of the Dragon Pearl's scene that is not a dragon: the night and its lake, the sigil,
the pearl, the marks the dragons leave, the burst, the shed scales, the light on a struck enemy.

Each piece is one model with a motion of its own that runs with the scene's clock, a row a frame
from the frame its command starts at (pearl_layout.py's PIECES), so the scene's Lua file only
says when each begins and ends. A flat piece of light is turned to the camera by that motion
too: the cameras' paths are known (pearl_cameras.py). Only the night comes and goes by its
command's fades (pearl_file.py says why); everything else opens, closes, thins or shrinks by
its own motion, so that nothing is there in one frame and gone in the next.
"""

import math

import numpy as np

import pearl_flight as F
import pearl_layout as L
from pearl_cameras import watcher
from pearl_file import Paint, Part, angles_of
from pearl_textures import LIGHT_SIZE, LIGHTS, SIGIL, SIGIL_SIZE, SKY_HEIGHT, light_at, sky_v

LIGHT = Paint("dp_lights", "light")
SIGIL_LIGHT = Paint("dp_sigil", "light")
GOLD, SILVER = (1.0, 0.62, 0.20), (0.45, 0.70, 1.0)
WARM, WHITE = (1.0, 0.86, 0.60), (1.0, 0.98, 0.94)
UP = np.array([0.0, 1.0, 0.0])


def byte(*rgb, a=1.0):
    return tuple(int(round(np.clip(c, 0, 1) * 255)) for c in (*rgb, a))


def dim(rgb, k):
    return tuple(c * k for c in rgb)


def ease_out(t, power=3.0):
    return 1 - (1 - np.clip(t, 0, 1)) ** power


def spring(t):
    """0 to 1 and a little past it on the way."""
    t = np.clip(t, 0, 1)
    return 1 + 2.2 * (t - 1) ** 3 + 1.2 * (t - 1) ** 2


def pulse(frame, first, rise, fall):
    """0, up to 1 over `rise` frames from `first`, back to 0 over `fall`."""
    t = np.asarray(frame, float) - first
    return np.where(t < rise, F.smooth(0, rise, t), 1 - F.smooth(rise, rise + fall, t))


def closing(first, last, x):
    """0 to 1, faster and faster. Light that thins out gently ends as a row of dots; this way it is
    a thin line for a frame, and gone."""
    return np.clip((np.asarray(x, float) - first) / (last - first), 0, 1) ** 1.7


def toward(eye, place, spin=0.0):
    """The turn that takes +Z to the eye and keeps +Y up, spun about the line of sight."""
    z = F.unit(np.asarray(eye, float) - place)
    x = F.unit(np.cross(UP, z))
    y = np.cross(z, x)
    c, s = math.cos(spin), math.sin(spin)
    return np.column_stack([x * c + y * s, y * c - x * s, z])


def degrees(rows):
    return np.asarray(rows, float) * 65536 / 360


def facing(eyes, places, spins=None, on=None):
    """Angles a row a frame that turn a part's +Z to the camera; where `on` is 0 the last ones stay."""
    rows, near = np.zeros((len(places), 3)), None
    for f, place in enumerate(places):
        if near is None or on is None or on[f]:
            near = angles_of(toward(eyes[f], place, 0.0 if spins is None else spins[f]), near)
        rows[f] = near
    return rows


def card(part, paint, name, half, colour, middle=(0.0, 0.0, 0.0), places=LIGHTS, size=LIGHT_SIZE, turned=0.0):
    """One of the pictures' lights on a flat piece in the part's own x and y."""
    w, h = half if isinstance(half, tuple) else (half, half)
    c, s = math.cos(turned), math.sin(turned)
    ids = [part.corner((middle[0] + x * w * c - y * h * s, middle[1] + x * w * s + y * h * c, middle[2]), (0, 0, 1),
                       colour)
           for x, y in ((-1, 1), (-1, -1), (1, -1), (1, 1))]
    uvs = [light_at(name, u, v, places, size) for u, v in ((0, 0), (0, 1), (1, 1), (1, 0))]
    corners = [(part, i, uv) for i, uv in zip(ids, uvs)]
    part.face(paint, corners[0], corners[1], corners[2])
    part.face(paint, corners[0], corners[2], corners[3])


def band(part, paint, name, inner, outer, sides, around, colours, turns=(0.0, 1.0), places=LIGHTS, size=LIGHT_SIZE,
         y=(0.0, 0.0),
         u=None):
    """A ring of a picture laid round the part's +Y: v 0 at the outer edge. `around`: how often the
    picture goes round it. `colours`: (inner, outer)."""
    rows = []
    for k in range(sides + 1):
        t = turns[0] + (turns[1] - turns[0]) * k / sides
        a = 2 * math.pi * t
        way = np.array([math.sin(a), 0.0, math.cos(a)])
        at = (u[0] + (u[1] - u[0]) * k / sides) if u else around * k / sides
        rows.append([(part, part.corner(way * outer + (0, y[1], 0), (0, 1, 0), colours[1]),
                      light_at(name, at, 0.0, places, size)),
                     (part, part.corner(way * inner + (0, y[0], 0), (0, 1, 0), colours[0]),
                      light_at(name, at, 1.0, places, size))])
    for (a, b), (c, d) in zip(rows, rows[1:]):
        part.face(paint, a, b, d)
        part.face(paint, a, d, c)


def ball(part, paints, radius, colour, sides=24, rows=14, repeat=2, stretch=1.0):
    """A ball round the part's middle, its picture `repeat` times round it."""
    grid = []
    for i in range(rows + 1):
        a = math.pi * i / rows
        line = []
        for k in range(sides + 1):
            b = 2 * math.pi * k / sides
            n = (math.sin(a) * math.sin(b), math.cos(a), math.sin(a) * math.cos(b))
            line.append((part.corner(tuple(c * radius for c in n), tuple(c * stretch for c in n), colour),
                         (repeat * k / sides, i / rows)))
        grid.append(line)
    for i in range(rows):
        for k in range(sides):
            a, b, c, d = ((part, *grid[i][k]), (part, *grid[i + 1][k]), (part, *grid[i + 1][k + 1]),
                          (part, *grid[i][k + 1]))
            for paint in paints:
                if i < rows - 1:
                    part.face(paint, a, b, c)
                if i:
                    part.face(paint, a, c, d)


def span(first, last):
    return np.arange(first, last + 1, dtype=float)


def hoop(root, name, at, colour, wide, inner, sides=22, around=3, tall=0.0, stands=None):
    """A ring of light that lies flat, its two edges parts of their own: when the inner one has
    caught up with the outer the ring is a line, and gone. wide, inner: the edges' radii, a row a
    frame. Light may stand on its rim, `tall`, times `stands` a row a frame."""
    inner = np.where(wide - inner < 0.9 + 0.02 * wide, wide, inner)     # thinner is a row of dots
    near, far = root.add(Part(f"{name} in", at)), root.add(Part(f"{name} out", at))
    rows = []
    for k in range(sides + 1):
        a = 2 * math.pi * k / sides
        way = (math.sin(a), 0.0, math.cos(a))
        rows.append(((far, far.corner(way, UP, byte(*colour)), light_at("wave", around * k / sides, 0.0)),
                     (near, near.corner(way, UP, byte(*dim(colour, 0.4))),
                      light_at("wave", around * k / sides, 1.0))))
    for (a, b), (c, d) in zip(rows, rows[1:]):
        far.face(LIGHT, a, b, d)
        far.face(LIGHT, a, d, c)
    if tall:
        wall(far, 0.94, tall, sides, dim(colour, 0.75))
    still = np.ones(len(wide))
    near.track = {"scale": np.stack([inner, still, inner], axis=1)}
    far.track = {"scale": np.stack([wide, still if stands is None else stands, wide], axis=1)}
    return near, far


# --- the night -------------------------------------------------------------------------------------

DOME, HORIZON = 150.0, (0.0, 0.0, 35.0)
LAKE_Y = 0.3


def night(first, last):
    """A dome of night over a dark lake: the sky and the water cover what is there, clouds, stars
    and ripples are light on them, and mist takes the lake's far side. Its root stands far beyond
    the sky and the rest is set back by as much: the drawer sorts by the root, and this must be
    drawn before every other light."""
    frames = last - first + 1
    root = Part("night", (0.0, 0.0, 2400.0))
    here = root.add(Part("place", (HORIZON[0], HORIZON[1], HORIZON[2] - 2400.0)))
    cover = Paint("dp_sky", "veil", clamp=(False, True))
    sides = 24

    def aloft(up, round_, far=DOME):
        a, b = math.radians(up), 2 * math.pi * round_
        return far * math.cos(a) * math.sin(b), LAKE_Y + far * math.sin(a) * 0.92, far * math.cos(a) * math.cos(b)

    def shell(part, paint, heights, sides, far, uv):
        rows = [[(part, part.corner(aloft(up, k / sides, far), UP), uv(k / sides, up)) for k in range(sides + 1)]
                for up in heights]
        for a, b in zip(rows, rows[1:]):
            for k in range(sides):
                part.face(paint, a[k], a[k + 1], b[k + 1])
                part.face(paint, a[k], b[k + 1], b[k])

    def water(part, paint, uv, y=0.0, far=DOME):
        hub = (part, part.corner((0.0, LAKE_Y + y, 0.0), UP))
        rim = [(part, part.corner((far * math.sin(a), LAKE_Y + y, far * math.cos(a)), UP), a)
               for a in (2 * math.pi * k / sides for k in range(sides + 1))]
        for (_, i, a), (_, j, b) in zip(rim, rim[1:]):
            part.face(paint, (*hub, uv(0.0, (a + b) / 2)), (part, i, uv(far, a)), (part, j, uv(far, b)))

    lake = here.add(Part("lake"))
    water(lake, cover, lambda r, a: (0.5, (SKY_HEIGHT - 0.5) / SKY_HEIGHT))
    dome = here.add(Part("dome"))
    shell(dome, cover, (0, 3, 8, 16, 28, 45, 65, 90), sides, DOME, lambda u, up: (u, sky_v(up)))
    # two skins of ripples that slide across each other
    t = np.linspace(0, 1, frames)
    for s, tile in ((1, 34.0), (-1, 47.0)):
        skin = here.add(Part(f"ripples{s}", (0.0, 0.02 * s + 0.03, 0.0)))
        water(skin, Paint("dp_ripples", "light", strength=0.5),
              lambda r, a: (r * math.sin(a) / tile, r * math.cos(a) / tile), far=135.0)
        skin.track = {"pos": np.stack([s * 9 * (t - 0.5), t * 0 + skin.at[1], s * 15 * (t - 0.5)], axis=1)}
    mist = here.add(Part("mist"))
    water(mist, Paint("dp_mist", "veil", clamp=(False, True)), lambda r, a: (a / (2 * math.pi), r / DOME), y=0.12)
    # the clouds wander slowly, and the stars with them
    sky = here.add(Part("clouds"))
    shell(sky, Paint("dp_clouds", "light", clamp=(False, True)), (0, 10, 20, 30), 30, DOME * 0.97,
          lambda u, up: (3 * u, 1 - up / 30))
    rng = np.random.default_rng(52)
    for _ in range(120):
        up, round_, size = 14 + 70 * rng.random() ** 1.3, rng.random(), rng.random() ** 4
        half, bright = 0.34 + 0.56 * size, int(2.99 * size ** 0.4)
        wide = half / math.cos(math.radians(up)) / 360
        corners = [(sky, sky.corner(aloft(up + dy * half, round_ + dx * wide, 143.0), UP),
                    (0.5 + 0.5 * dx, 0.5 - 0.5 * dy))
                   for dx, dy in ((-1, 1), (-1, -1), (1, -1), (1, 1))]
        paint = Paint("dp_star", "light", strength=(0.45, 0.7, 1.0)[bright])
        sky.face(paint, corners[0], corners[1], corners[2])
        sky.face(paint, corners[0], corners[2], corners[3])
    sky.track = {"ang": np.stack([t * 0, degrees(t * 14), t * 0], axis=1)}
    return [root], frames


# --- the sigil -------------------------------------------------------------------------------------


def sigil(first, last):
    """Two dragons of light chase the pearl round Aika's feet, between a border of clouds and a
    key pattern; light stands up from the rim. Each ring opens in its turn, goes on turning, and
    at the end closes in its turn, the outermost first."""
    frames, now = last - first + 1, span(first, last)
    root = Part("sigil", (0.0, 0.62, 0.0))
    gold, silver = byte(*GOLD), byte(*SILVER)

    def ring(name, opens, over, speed, shuts, y=0.0):
        p = root.add(Part(name, (0.0, y, 0.0)))
        closing = 1 - F.smooth(last - shuts - 13, last - shuts, now)
        grown = np.maximum(spring((now - opens) / over), 0.0) * (now > opens) * closing
        turned = (speed * (now - first) + 90 * (1 - ease_out((now - opens) / (over * 2.2)))
                  + 100 * F.smooth(last - shuts - 18, last, now))
        p.track = {"scale": np.stack([grown, np.ones(frames), grown], axis=1),
                   "ang": np.stack([now * 0, degrees(turned), now * 0], axis=1)}
        return p

    ground = ring("ground", first, 14, 0.0, 1, -0.05)
    card_flat(ground, "glow", 33.0, byte(0.10, 0.24, 0.72))
    card_flat(ground, "glow", 15.0, byte(0.62, 0.50, 0.30))
    heart = ring("heart", first, 10, 1.6, 1)
    card_flat(heart, "heart", 7.6, byte(*WARM))
    fret = ring("fret", first + 4, 11, -1.1, 4, 0.02)
    band(fret, SIGIL_LIGHT, "fret", 8.3, 10.6, 48, 3, (byte(*SILVER), byte(*SILVER)), places=SIGIL, size=SIGIL_SIZE)
    pair = ring("dragons", first + 7, 13, 0.9, 7, 0.04)
    for k, colour in enumerate((gold, silver)):
        for half, name in ((0, "back"), (1, "front")):
            band(pair, SIGIL_LIGHT, name, 11.0, 19.4, 16, 1, (colour, colour),
                 turns=(k / 2 + half / 4, k / 2 + half / 4 + 0.25), u=(0.0, 1.0),
                 places=SIGIL, size=SIGIL_SIZE)
        a = 2 * math.pi * (k / 2 - 0.015)           # the pearl each of them is after
        card_flat(pair, "star", 3.0, byte(*WHITE), (15.4 * math.sin(a), 0.0, 15.4 * math.cos(a)))
    cloud = ring("cloud", first + 11, 14, -0.5, 10, 0.02)
    band(cloud, SIGIL_LIGHT, "cloud", 19.9, 24.0, 48, 4, (gold, gold), places=SIGIL, size=SIGIL_SIZE)
    # the curtain of light: up in ten frames, then low
    veil = root.add(Part("curtain"))
    band(veil, SIGIL_LIGHT, "curtain", 24.4, 23.2, 36, 1, (byte(1.0, 0.70, 0.30), byte(0.5, 0.6, 1.0)), y=(0.0, 17.0),
         u=(0.0, 0.0), places=SIGIL, size=SIGIL_SIZE)
    recurtain(veil, 36, 9)
    rise = ease_out((now - first - 12) / 12) * (now > first + 12)
    rise = rise * (1.0 - 0.72 * F.smooth(first + 30, first + 58, now)) * (1 - F.smooth(last - 26, last - 12, now))
    wide = cloud.track["scale"][:, 0]
    veil.track = {"scale": np.stack([wide, rise, wide], axis=1),
                  "ang": np.stack([now * 0, degrees(1.3 * (now - first)), now * 0], axis=1)}
    return [root], frames


def card_flat(part, name, half, colour, middle=(0.0, 0.0, 0.0)):
    """One of the sigil's pictures flat on the ground."""
    ids = [part.corner((middle[0] + x * half, middle[1], middle[2] + z * half), (0, 1, 0), colour)
           for x, z in ((-1, 1), (-1, -1), (1, -1), (1, 1))]
    corners = [(part, i, light_at(name, u, v, SIGIL, SIGIL_SIZE))
               for i, (u, v) in zip(ids, ((0, 0), (0, 1), (1, 1), (1, 0)))]
    part.face(SIGIL_LIGHT, corners[0], corners[2], corners[1])
    part.face(SIGIL_LIGHT, corners[0], corners[3], corners[2])


def recurtain(part, sides, folds):
    """The curtain's picture is no whole row of its sheet, so it cannot tile: it runs forth and
    back `folds` times round the ring instead."""
    faces, part.faces = part.faces, []

    def u_of(k):
        t = (k * folds / sides) % 2
        return t if t <= 1 else 2 - t

    x, _, w, _ = SIGIL["curtain"]
    for paint, corners in faces:
        out = []
        for p, i, uv in corners:
            out.append((p, i, ((x + 0.5 + u_of(i // 2) * (w - 1)) / SIGIL_SIZE[0], uv[1])))
        part.faces.append((paint, tuple(out)))


# --- the pearl -------------------------------------------------------------------------------------

SMALL, GREAT = 4.4, 12.0        # the pearl's radius while it is flown to and fro, and full
FLAMES = 12


def pearl_path(frame):
    """Where the pearl is, and how large (its radius)."""
    wake, high = np.array(L.WAKE), np.array(L.HIGH)
    rise = float(F.smooth(14, 36, frame))
    place = np.array([wake[0], 1.5 + (wake[1] - 1.5) * rise, 9.0 + (wake[2] - 9.0) * rise * rise])     # up before her
    size = 3.0 * float(ease_out((frame - 12) / 14)) if frame > 12 else 0.0
    go = float(F.smooth(47, 66, frame))
    if go > 0:
        arc = np.array([0.0, 7.0 * math.sin(math.pi * go), 0.0])
        place = place + (high - wake) * go + arc
        size += (SMALL - 3.0) * go
    if L.BEATS[5][1] <= frame:
        size = SMALL + (GREAT - SMALL) * float(F.smooth(L.BEATS[5][1] + 2, L.DROP - 6, frame))
        size *= 1 + 0.035 * math.sin((frame - L.BEATS[5][1]) * 0.42)
    if frame > L.DROP:
        place = np.array(F.pearl_at(frame))
        size *= 1 - 0.35 * float(F.smooth(L.DROP, L.STRIKE, frame))
    if frame > L.STRIKE:
        size = 0.0
    bob = 0.9 * math.sin(frame * 0.13) * go * float(frame <= L.DROP)
    return place + (0.0, bob, 0.0), size


def pearl(first, last):
    """The pearl from its waking to its fall. Two balls share its place, since the light on a ball
    is only right near its own size: the second is the great one. Round them, always turned to the
    camera: a halo, a slow glint, twelve flames that lick upward; and its light on the lake."""
    frames, now = last - first + 1, span(first, last)
    eyes = watcher()[first:last + 1]
    path = [pearl_path(f) for f in now]
    places, sizes = np.array([p for p, _ in path]), np.array([s for _, s in path])
    swell = L.BEATS[5][1]
    root = Part("pearl")
    body = root.add(Part("body"))
    body.track = {"pos": places}
    turn = np.stack([degrees(12 * np.sin(now * 0.05)), degrees(now * 2.6), degrees(18 + 0 * now)], axis=1)
    skins = [Paint("dp_pearl"), Paint("dp_pearl_shade", "shade", light_map=True)]
    for name, radius, on in (("small", SMALL, now < swell), ("great", GREAT, now >= swell)):
        ball_ = body.add(Part(name))
        ball(ball_, skins, radius, (255, 255, 255, 255))
        ball_.track = {"ang": turn, "scale": np.repeat((sizes / radius * on)[:, None], 3, axis=1)}
    # what faces the camera is made for a pearl of radius 1
    face = body.add(Part("face"))
    face.track = {"ang": facing(eyes, places, on=sizes > 0),
                  "scale": np.repeat(np.maximum(sizes, 0)[:, None], 3, axis=1)}
    card(face, LIGHT, "glow", 6.0, byte(0.10, 0.20, 0.62))
    card(face, LIGHT, "glow", 3.3, byte(0.92, 0.52, 0.17))
    card(face, LIGHT, "glow", 1.0, byte(0.20, 0.17, 0.12), (0.0, 0.0, 1.05))        # the glow from inside it
    glint = face.add(Part("glint", (0.0, 0.0, 0.02)))
    card(glint, LIGHT, "star", 4.6, byte(0.50, 0.46, 0.40))
    glint.track = {"ang": np.stack([now * 0, now * 0, degrees(now * 0.8)], axis=1),
                   "scale": np.repeat((0.86 + 0.14 * np.sin(now * 0.37))[:, None], 3, axis=1)}
    for k in range(FLAMES):
        a = -90 + 360 * (k + 0.5) / FLAMES
        colour = ((1.0, 0.56, 0.13), (1.0, 0.80, 0.42))[k % 2]
        flame = face.add(Part(f"flame{k}", (0.0, 0.0, -0.03 if k % 2 else -0.06)))
        up = math.sin(math.radians(a))
        card(flame, LIGHT, "tongue", (0.98, 0.62), byte(*colour), (1.80, 0.0, 0.0))
        phase = k * 2.4
        lean = (90 - (a % 360 if a % 360 < 270 else a % 360 - 360)) * 0.24        # every flame leans up
        sway = 9 * np.sin(now * 0.31 + phase) + 5 * np.sin(now * 0.53 + phase * 1.7)
        reach = 0.98 + 0.34 * up + 0.17 * np.sin(now * 0.43 + phase * 1.3)
        side = 1.0 if math.cos(math.radians(a)) < 0 else -1.0       # and curls up at its tip
        flame.track = {"ang": np.stack([now * 0, now * 0, degrees(a + lean + sway)], axis=1),
                       "scale": np.stack([reach, side * (0.94 + 0.1 * np.sin(now * 0.37 + phase)), now * 0 + 1],
                                         axis=1)}
    # its light on the water, where the mirror would show it, drawn out along the view
    glade = root.add(Part("glade"))
    card(glade, LIGHT, "glow", (0.9, 3.4), byte(0.74, 0.55, 0.34))
    card(glade, LIGHT, "glow", (2.2, 5.5), byte(0.08, 0.15, 0.40))
    spots, turns, near = np.zeros((frames, 3)), np.zeros((frames, 3)), None
    for f in range(frames):
        eye, p = eyes[f], places[f]
        k = (eye[1] - 0.5) / (eye[1] + p[1] - 1.0)
        spot = np.array([eye[0] + (p[0] - eye[0]) * k, 0.55, eye[2] + (p[2] - eye[2]) * k])
        away = F.unit(np.array([p[0] - eye[0], 0.0, p[2] - eye[2]]))
        near = angles_of(np.column_stack([np.cross(away, UP), away, UP]), near)
        spots[f], turns[f] = spot, near
    shine = sizes * (0.95 + 0.10 * np.sin(now * 0.29)) * F.smooth(48, 60, now) * (now <= L.DROP + 9)
    glade.track = {"pos": spots, "ang": turns, "scale": np.stack([shine, shine, now * 0 + 1], axis=1)}
    return [root], frames


# --- what the dragons leave ------------------------------------------------------------------------


def crossings(tone):
    """[(frame, place)] where a dragon's neck comes over the marks' places along the enemy line,
    both ways."""
    flight, out = F.Flight(tone, L.OUT, L.GONE), []
    frames = np.arange(L.BEATS[3][1], L.BEATS[4][2] + 1, 0.25)
    places = np.array([flight.at(flight.head(f))[0] for f in frames])
    for x in (40, 20, 0, -20, -40):
        for i in np.nonzero(np.diff(np.sign(places[:, 0] - x)))[0]:
            out.append((float(frames[i]), places[i]))
    return sorted(out, key=lambda c: c[0])


def wall(part, radius, tall, sides, colour):
    """Light that stands on a ring, bright at its foot and nothing at its top."""
    foot = [part.corner((radius * math.sin(b), 0.0, radius * math.cos(b)), (0, 1, 0), byte(*colour))
            for b in (2 * math.pi * k / sides for k in range(sides))]
    top = [part.corner((radius * math.sin(b), tall, radius * math.cos(b)), (0, 1, 0), byte(0, 0, 0))
           for b in (2 * math.pi * k / sides for k in range(sides))]
    uv = light_at("glow", 0.5, 0.5)
    for k in range(sides):
        m = (k + 1) % sides
        part.face(LIGHT, (part, foot[k], uv), (part, foot[m], uv), (part, top[m], uv))
        part.face(LIGHT, (part, foot[k], uv), (part, top[m], uv), (part, top[k], uv))


def marks(first, last):
    """Where each dragon passes over the line it leaves a ring of its light on the water, a burst
    of sparks at the enemies' heights, and a trail of glints that sink. While the pearl swells the
    rings go out one after the other, in the order they came."""
    frames, now = last - first + 1, span(first, last)
    eyes = watcher()[first:last + 1]
    root = Part("marks")
    rng = np.random.default_rng(63)
    began, ended = L.BEATS[3][1], L.BEATS[4][2]
    for tone, colour in (("gold", GOLD), ("silver", SILVER)):
        for n, (at, place) in enumerate(crossings(tone)):
            size = 11.5 if n % 2 == 0 else 9.0
            out = ended + 6 + (last - ended - 20) * (at - began) / (ended - began)
            wide = size * (ease_out((now - at - 1) / 15) + 0.05 * F.smooth(at + 15, last, now)) * (now > at + 1)
            height = 0.50 + 0.012 * n + (0.006 if tone == "gold" else 0.0)      # none on another
            hoop(root, f"ring {tone}{n}", (place[0], height, place[2]), colour, wide,
                 wide * (0.55 + 0.45 * closing(out, out + 12, now)), tall=2.6,
                 stands=1 - F.smooth(at + 14, at + 40, now))
            if abs(place[0]) > 30:
                continue
            blow = root.add(Part(f"blow {tone}{n}"))
            card(blow, LIGHT, "star", 1.0, byte(*(0.30 + 0.60 * c for c in colour)))
            card(blow, LIGHT, "glow", 0.60, byte(*dim(colour, 0.6)))
            for k in range(5):
                a = 2 * math.pi * k / 5 + 0.4
                card(blow, LIGHT, "streak", (0.52, 0.10), byte(*colour),
                     (0.86 * math.cos(a), 0.86 * math.sin(a), 0.01 * k), turned=a)
            grown = 13.0 * pulse(now, at, 3, 9)
            where = np.tile([place[0], place[1] + 1.0, L.ENEMY_Z - 4.0 if at < L.BEATS[4][1] else L.ENEMY_Z + 4.0],
                            (frames, 1))
            spins = np.full(frames, float(rng.uniform(0, 6)))
            blow.track = {"pos": where, "ang": facing(eyes, where, spins, on=grown > 0.01),
                          "scale": np.repeat(grown[:, None], 3, axis=1)}
        flight = F.Flight(tone, L.OUT, L.GONE)
        for n, at in enumerate(np.linspace(began + 4, ended - 4, 26)):
            glint = root.add(Part(f"glint {tone}{n}"))
            card(glint, LIGHT, "star", 1.0, byte(*(0.4 + 0.6 * c for c in colour)))
            place, _, _ = flight.at(flight.head(at) - rng.uniform(4, 40))
            place = place + rng.uniform(-4.5, 4.5, 3)
            size = rng.uniform(1.6, 3.4) * pulse(now, at, 4, 16)
            where = place + np.outer(np.clip(now - at, 0, 22), (0.0, -0.16, 0.0))
            glint.track = {"pos": where, "ang": facing(eyes, where, on=size > 0.01),
                           "scale": np.repeat(size[:, None], 3, axis=1)}
    return [root], frames


# --- the burst -------------------------------------------------------------------------------------


def burst(first, last):
    """The pearl's light set free: a ball of it, a dome that runs outward and opens from its top
    down to its rim, two rings over the water, a pillar, rays, and sparks in gold and silver."""
    frames, now = last - first + 1, span(first, last)
    eyes = watcher()[np.minimum(np.arange(first, last + 1), L.BEATS[-1][2])]
    t = now - L.STRIKE + 1
    root = Part("burst", L.LAND)
    here = np.tile(L.LAND, (frames, 1))
    rng = np.random.default_rng(64)

    heart = root.add(Part("heart"))
    card(heart, LIGHT, "glow", 0.9, byte(0.92, 0.72, 0.44))
    card(heart, LIGHT, "glow", 1.9, byte(0.62, 0.32, 0.09))
    card(heart, LIGHT, "star", 2.6, byte(0.62, 0.50, 0.32))
    grown = 20.0 * ease_out(t / 5) * (1 - F.smooth(4, 18, t)) * (t > 0)
    heart.track = {"ang": facing(eyes, here, now * 0.03), "scale": np.repeat(grown[:, None], 3, axis=1)}

    # the dome's rows are parts of their own, so that it can open; `opened` takes the top to the rim
    opened, sides = F.smooth(5, 23, t), 28
    wide = 40.0 * ease_out(t / 16, 2.4) * (t > 0) * (opened < 0.95)
    rows, before = [], None
    for n, (a, v) in enumerate(((0.0, 0.10), (0.20, 0.30), (0.45, 0.52), (0.80, 0.74), (1.15, 0.90))):
        row = root.add(Part(f"dome{n}"))
        shade = byte(*(0.6 * (c * (1 - v) + s * v) for c, s in zip(GOLD, SILVER)))
        corners = [(row, row.corner((math.sin(b), 0.0, math.cos(b)), UP, shade), light_at("wave", 3 * k / sides, v))
                   for k in range(sides + 1) for b in (2 * math.pi * k / sides,)]
        out, up = wide * (math.cos(a) + (1 - math.cos(a)) * opened), wide * math.sin(a) * 0.9 * (1 - opened)
        row.track = {"pos": np.stack([t * 0, up - L.LAND[1] + 0.4, t * 0], axis=1),
                     "scale": np.stack([out, t * 0 + 1, out], axis=1)}
        if before:
            for k in range(sides):
                row.face(LIGHT, before[k], before[k + 1], corners[k + 1])
                row.face(LIGHT, before[k], corners[k + 1], corners[k])
        before = corners
    for name, colour, reach, delay in (("gold ring", GOLD, 62.0, 0), ("silver ring", SILVER, 44.0, 4)):
        open_ = reach * ease_out((t - delay) / 22, 2.2) * (t > delay)
        hoop(root, name, (0.0, -L.LAND[1] + 0.7 + 0.05 * delay, 0.0), colour, open_,
             open_ * (0.62 + 0.38 * closing(delay + 9, delay + 26, t)), sides=40, around=4)
    # the pillar: a card on its edge that turns with the camera about the upright only
    pillar = root.add(Part("pillar", (0.0, -L.LAND[1], 0.0)))
    for half, colour in ((9.0, (0.42, 0.52, 0.95)), (4.2, WARM), (1.8, WHITE)):
        rows = []
        for y, k in ((0.0, 1.0), (45.0, 0.9), (100.0, 0.45), (150.0, 0.0)):
            rows.append([(pillar, pillar.corner((x * half, y, 0.02 * half), (0, 0, 1), byte(*dim(colour, k))),
                          light_at("glow", 0.5 + 0.5 * x, 0.5))
                         for x in (-1, 0, 1)])
        for a, b in zip(rows, rows[1:]):
            for i in (0, 1):
                pillar.face(LIGHT, a[i], a[i + 1], b[i + 1])
                pillar.face(LIGHT, a[i], b[i + 1], b[i])
    flat = np.stack([eyes[:, 0], here[:, 1], eyes[:, 2]], axis=1)
    thin = ease_out(t / 4) * (1 - closing(5, 21, t)) * (t > 0)
    pillar.track = {"ang": facing(flat, here),
                    "scale": np.stack([thin, ease_out(t / 5) * (t > 0), now * 0 + 1], axis=1)}
    # rays that stand out from the heart
    for k in range(12):
        a = 180 * (k + 0.5) / 12 + rng.uniform(-5, 5)
        ray = heart.add(Part(f"ray{k}"))
        card(ray, LIGHT, "streak", (1.15, 0.085), byte(*(GOLD if k % 2 else SILVER)), (1.5, 0.0, 0.03))
        long = rng.uniform(0.8, 1.35) * (0.55 + 0.75 * ease_out((t - 1) / 9))
        ray.track = {"ang": np.tile(degrees([0, 0, a]), (frames, 1)), "scale": np.stack([long, long, long], axis=1)}
    for k in range(34):
        spark = root.add(Part(f"spark{k}"))
        card(spark, LIGHT, "star", 1.0, byte(*(0.35 + 0.65 * c for c in (GOLD if k % 2 else SILVER))))
        a, up, out = rng.uniform(0, 2 * math.pi), rng.uniform(1.2, 3.9), rng.uniform(0.9, 3.3)
        u = np.clip(t - 1, 0, None)
        drag = (1 - np.exp(-u * 0.085)) / 0.085
        where = np.stack([math.sin(a) * out * drag, up * drag - 0.030 * u * u, math.cos(a) * out * drag], axis=1)
        where[:, 1] = np.maximum(where[:, 1], -3.0)
        size = rng.uniform(1.8, 3.8) * pulse(t, 0, 2, rng.uniform(16, 27))
        spark.track = {"pos": where, "ang": facing(eyes, where + L.LAND, on=size > 0.01),
                       "scale": np.repeat(size[:, None], 3, axis=1)}
    return [root], frames


# --- the shed scales -------------------------------------------------------------------------------


def scales(tone, first, last):
    """Scales of one dragon, thrown up by the burst, that turn and flutter down, glinting, and
    melt away one by one."""
    frames, now = last - first + 1, span(first, last)
    rng = np.random.default_rng(65 if tone == "gold" else 66)
    paints = [Paint("dp_scale"), Paint(f"dp_{tone}_shade", "shade", light_map=True)]
    colour = byte(1.0, 0.80, 0.34) if tone == "gold" else byte(0.84, 0.90, 1.0)
    root = Part(f"{tone} scales")
    outline = [(0.0, 1.0), (0.80, 0.52), (0.72, -0.58), (0.0, -1.0), (-0.72, -0.58), (-0.80, 0.52)]
    n = len(outline)
    for k in range(26):
        p = root.add(Part(f"scale{k}"))
        for s in (1, -1):               # a shallow bowl on each side, so it has two faces of its own
            rim = [p.corner((x, y, 0.0), F.unit((x * 0.8, y * 0.8, s)), colour) for x, y in outline]
            hub = p.corner((0.0, 0.1, 0.24 * s), (0.0, 0.0, s), colour)
            for i in range(n):
                m = (i + 1) % n
                f = [(p, hub, (0.5, 0.45)), (p, rim[m], (0.5 + 0.5 * outline[m][0], 0.5 - 0.5 * outline[m][1])),
                     (p, rim[i], (0.5 + 0.5 * outline[i][0], 0.5 - 0.5 * outline[i][1]))]
                for paint in paints:
                    p.face(paint, *(f if s > 0 else f[::-1]))
        a = 2 * math.pi * (k + rng.uniform(-0.4, 0.4)) / 26
        reach, top = 8 + 40 * rng.random() ** 0.8, rng.uniform(20, 52)
        t = now - L.STRIKE - rng.uniform(0, 5)
        out = ease_out(t / 26, 2.6)
        fall = np.clip(t - 13, 0, None)
        y = L.LAND[1] + (top - L.LAND[1]) * ease_out(t / 17, 2.2) - rng.uniform(0.40, 0.78) * fall * fall / (fall + 9)
        sway, phase = rng.uniform(1.2, 2.8), rng.uniform(0, 6)
        swing = sway * np.sin(t * 0.17 + phase) * F.smooth(8, 24, t)
        x = math.sin(a) * reach * out + swing
        z = L.ENEMY_Z + math.cos(a) * reach * 0.8 * out + 0.6 * sway * np.cos(t * 0.15 + phase) * F.smooth(8, 24, t)
        spin = rng.uniform(5, 12) * rng.choice((-1, 1))
        slow = np.where(t < 18, t * 1.0, 18 + (t - 18) * 0.62)
        size = rng.uniform(1.5, 2.5) * F.smooth(0, 3, t) * F.smooth(0.2, 1.8, y)
        melts = last - rng.uniform(1, 15)
        size = size * (1 - F.smooth(melts - 9, melts, now))
        p.track = {"pos": np.stack([x, y, z], axis=1),
                   "ang": np.stack([degrees(slow * spin + phase * 57), degrees(slow * spin * 0.43),
                                    degrees(25 * np.sin(t * 0.14 + phase))], axis=1),
                   "scale": np.repeat(size[:, None], 3, axis=1)}
    return [root], frames


# --- a struck enemy --------------------------------------------------------------------------------


def strike(first, last):
    """On each enemy the burst reaches: crossed gold and silver claws of light, a ring, a glint.
    +Z is the way the enemy faces, which is where the party and this beat's camera are, so the
    claws stand before its body."""
    frames, now = last - first + 1, span(first, last)
    t = now - first
    root = Part("strike")
    for k, (tone, tilt) in enumerate(((GOLD, 52), (SILVER, -52))):
        claw = root.add(Part(f"claw{k}", (0.0, 12.0, 9.0 + 0.3 * k)))
        for j in (-1, 0, 1):
            card(claw, LIGHT, "streak", (14.0 - 2.5 * abs(j), 1.7), byte(*tone), (0.0, 3.8 * j, 0.0))
        go = ease_out((t - 2 * k) / 7) * (t > 2 * k)
        gone = 1 - closing(8 + 2 * k, 17 + 2 * k, t)
        claw.track = {"ang": np.tile(degrees([0, 0, tilt]), (frames, 1)),
                      "scale": np.stack([go, go * gone, go], axis=1)}
    open_ = 15.0 * ease_out(t / 12)
    hoop(root, "ring", (0.0, 0.8, 0.0), GOLD, open_, open_ * (0.6 + 0.4 * closing(7, 19, t)), sides=28)
    glint = root.add(Part("glint", (0.0, 12.0, 10.0)))
    card(glint, LIGHT, "star", 11.0, byte(*WHITE))
    card(glint, LIGHT, "glow", 9.0, byte(1.0, 0.7, 0.35))
    glint.track = {"scale": np.repeat(pulse(t, 0, 3, 11)[:, None], 3, axis=1)}
    return [root], frames
