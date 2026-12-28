#!/usr/bin/env python3
"""The Android app icon: the launcher's ship, drawn as vectors (docs/android.md, "App icon").

    python3 tools/android/app_icon.py write   [--variant NAME]   # the app's res/ files
    python3 tools/android/app_icon.py preview [-o DIR]           # a sheet of every variant
    python3 tools/android/app_icon.py linux   [--variant NAME]   # the Linux desktop icons
    python3 tools/android/app_icon.py macos   [--variant NAME]   # the Mac app's AppIcon.icns
    python3 tools/android/app_icon.py windows [--variant NAME]   # the Windows .exe's icon

The ship is the one src/launcher/src/screen/sky.rs draws with ImGui (ship()), at
the same coordinates, so the icon and the launcher stay one ship: change one, change
the other. Every shape is built once here and written both as an Android vector drawable
(the adaptive icon's foreground, background and monochrome layers) and as SVG, which
cairosvg turns into the legacy PNGs and the previews.

An adaptive icon is 108x108 dp; launchers mask it to a circle, squircle or rounded
square that shows the middle 72 dp, and keep the middle 66 dp circle whole. Everything
below is in that 108 unit space. Needs `pip install cairosvg pillow`.
"""

import argparse
import io
import math
import os
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
RES = os.path.join(ROOT, "platforms", "android", "app", "src", "main", "res")
LINUX_ICONS = os.path.join(ROOT, "platforms", "linux", "icons")
LINUX_SIZES = (64, 128, 256, 512)
MACOS_DIR = os.path.join(ROOT, "platforms", "macos")
WINDOWS_ICON = os.path.join(ROOT, "platforms", "windows", "skies-eternal.ico")
# The sizes Explorer, the taskbar and Alt+Tab ask a .ico for, at 100% to 300% scaling.
WINDOWS_SIZES = (16, 20, 24, 32, 40, 48, 64, 96, 128, 256)

DEFAULT_VARIANT = "moonlit"

# ---- Shapes ------------------------------------------------------------------------


def colour(r, g, b, a=1.0):
    return (r, g, b, max(0.0, min(1.0, a)))


class Linear:
    """A linear gradient from (x0, y0) to (x1, y1), stops as (offset, colour)."""

    def __init__(self, x0, y0, x1, y1, stops):
        self.x0, self.y0, self.x1, self.y1, self.stops = x0, y0, x1, y1, stops


class Radial:
    def __init__(self, cx, cy, r, stops):
        self.cx, self.cy, self.r, self.stops = cx, cy, r, stops


class Shape:
    """One path: a fill (colour or gradient) or a stroke, with SVG path data, which is
    also what a vector drawable's pathData takes."""

    def __init__(self, d, fill=None, stroke=None, width=0.0, even_odd=False, cap="butt"):
        self.d, self.fill, self.stroke, self.width, self.even_odd, self.cap = d, fill, stroke, width, even_odd, cap


def n(v):
    s = f"{v:.2f}".rstrip("0").rstrip(".")
    return "0" if s in ("-0", "") else s


def poly(points):
    return "M" + " L".join(f"{n(x)},{n(y)}" for x, y in points) + " Z"


def circle(cx, cy, r):
    return (f"M{n(cx - r)},{n(cy)} A{n(r)},{n(r)} 0 1,0 {n(cx + r)},{n(cy)} "
            f"A{n(r)},{n(r)} 0 1,0 {n(cx - r)},{n(cy)} Z")


def line(a, b):
    return f"M{n(a[0])},{n(a[1])} L{n(b[0])},{n(b[1])}"


def clip_below(points, y, keep_above):
    """Sutherland-Hodgman against the line Y = y: the part above it (smaller y) or below."""
    inside = (lambda p: p[1] <= y) if keep_above else (lambda p: p[1] >= y)
    out = []
    for i, cur in enumerate(points):
        prev = points[i - 1]
        if inside(cur):
            if not inside(prev):
                out.append(_cross(prev, cur, y))
            out.append(cur)
        elif inside(prev):
            out.append(_cross(prev, cur, y))
    return out


def _cross(a, b, y):
    t = (y - a[1]) / (b[1] - a[1])
    return (a[0] + (b[0] - a[0]) * t, y)


# ---- The ship (sky.rs, ship()) --------------------------------------------

# The launcher's colours for it.
WOOD = colour(122, 74, 42)
DARK = colour(84, 52, 30)
TRIM = colour(236, 186, 74)
SAIL = colour(255, 246, 222)
SAIL_SHADE = colour(226, 214, 190)
WING = colour(214, 160, 64, 0.9)
PENNANT = colour(228, 72, 62)
CABIN = colour(156, 107, 66)
LAMP = colour(255, 220, 140)
PORTHOLE = colour(60, 38, 22)
BLADE = colour(120, 128, 140)
HUB = colour(90, 96, 108)

# The launcher's ship outline, in its own units (bow to the right, y down).
HULL = [(-50, -2), (46, -2), (62, -7), (48, 10), (14, 18), (-28, 15), (-50, 6)]
WING_PTS = [(-6, 8), (-46, 26), (-30, 28), (18, 12)]
MAIN_SAIL = [(5, -48), (34, -43), (38, -24), (33, -7), (5, -5)]
MAIN_SHADE = [(5, -48), (14, -46), (14, -6), (5, -5)]
BACK_SAIL = [(-24, -29), (-6, -9), (-24, -6)]
CABIN_PTS = [(-46, -14), (-28, -14), (-28, -2), (-46, -2)]
PORTHOLES = [(-14 + i * 16, 8) for i in range(3)]


class Placement:
    """Where the ship sits in the icon: its point (cx, cy) goes to (x, y), turned by
    `tilt` radians (negative lifts the bow) and drawn `scale` icon units per ship unit."""

    def __init__(self, x, y, scale, tilt, cx=3.0, cy=-11.0):
        self.x, self.y, self.scale, self.tilt, self.cx, self.cy = x, y, scale, tilt, cx, cy

    def __call__(self, px, py):
        px, py = px - self.cx, py - self.cy
        c, s = math.cos(self.tilt), math.sin(self.tilt)
        return (self.x + (px * c - py * s) * self.scale, self.y + (px * s + py * c) * self.scale)

    def pts(self, points):
        return [self(*p) for p in points]


def ship(at, blade=0.75, flap=0.6, outline=None, width=1.6):
    """The ship as the launcher draws it, with the propeller caught at `blade` of its
    reach and the pennant at `flap` (both -1..1). `outline` draws a rim `width` icon
    units wide around every part, so the ship stands out from a pale moon behind it."""
    k = at.scale
    shapes = []
    shapes.append(Shape(poly(at.pts(WING_PTS)), fill=WING))
    shapes.append(Shape(line(at(2, 0), at(2, -50)), stroke=DARK, width=3.0 * k))
    shapes.append(Shape(line(at(-26, 0), at(-26, -30)), stroke=DARK, width=2.5 * k))
    shapes.append(Shape(poly(at.pts(MAIN_SAIL)), fill=SAIL))
    shapes.append(Shape(poly(at.pts(MAIN_SHADE)), fill=SAIL_SHADE))
    shapes.append(Shape(poly(at.pts(BACK_SAIL)), fill=SAIL))
    shapes.append(Shape(poly(at.pts([(2, -50), (18 + flap * 3, -47 + flap), (2, -44)])), fill=PENNANT))
    shapes.append(Shape(poly(at.pts(HULL)), fill=WOOD))
    shapes.append(Shape(line(at(-48, 3), at(52, 3)), stroke=TRIM, width=2.0 * k))
    shapes.append(Shape(poly(at.pts(CABIN_PTS)), fill=CABIN))
    shapes.append(Shape(circle(*at(-37, -8), 2.5 * k), fill=LAMP))
    for p in PORTHOLES:
        shapes.append(Shape(circle(*at(*p), 2.2 * k), fill=PORTHOLE))
    b = 12 * blade
    shapes.append(Shape(line(at(-54, 4 - b), at(-54, 4 + b)), stroke=BLADE, width=3.0 * k))
    shapes.append(Shape(circle(*at(-54, 4), 2.5 * k), fill=HUB))
    if outline is not None:
        shapes = rim(shapes, outline, width) + shapes
    return shapes


def rim(shapes, colour_, width):
    """Every shape again, stroked `width` wider (a filled one stroked `width` wide), in one
    colour: drawn underneath, it leaves a rim of that width around the whole."""
    out = []
    for s in shapes:
        if s.stroke is not None:
            out.append(Shape(s.d, stroke=colour_, width=s.width + 2 * width, cap="round"))
        else:
            out.append(Shape(s.d, stroke=colour_, width=2 * width, cap="round"))
    return out


def ship_monochrome(at, blade=0.75, flap=0.6):
    """The ship for themed icons: one colour, so the parts are told apart by gaps and
    holes (the trim line is a gap through the hull, the portholes and the lamp holes)
    and the wing is drawn fainter. Android tints it and keeps only the alpha."""
    k = at.scale
    solid = colour(0, 0, 0)
    faint = colour(0, 0, 0, 0.55)
    shapes = [Shape(poly(at.pts(WING_PTS)), fill=faint)]
    shapes.append(Shape(line(at(2, -2), at(2, -50)), stroke=solid, width=3.0 * k))
    shapes.append(Shape(line(at(-26, -2), at(-26, -30)), stroke=solid, width=2.5 * k))
    shapes.append(Shape(poly(at.pts(MAIN_SAIL)), fill=solid))
    shapes.append(Shape(poly(at.pts(BACK_SAIL)), fill=solid))
    shapes.append(Shape(poly(at.pts([(2, -50), (18 + flap * 3, -47 + flap), (2, -44)])), fill=solid))
    # The hull above the trim (with the cabin) and below it, apart by the trim's width.
    upper = clip_below(HULL, 1.8, keep_above=True)
    lower = clip_below(HULL, 4.2, keep_above=False)
    cabin = poly(at.pts(CABIN_PTS)) + " " + circle(*at(-37, -8), 2.5 * k)
    shapes.append(Shape(cabin, fill=solid, even_odd=True))
    shapes.append(Shape(poly(at.pts(upper)), fill=solid))
    holes = " ".join(circle(*at(*p), 2.2 * k) for p in PORTHOLES)
    shapes.append(Shape(poly(at.pts(lower)) + " " + holes, fill=solid, even_odd=True))
    b = 12 * blade
    shapes.append(Shape(line(at(-54, 4 - b), at(-54, 4 + b)), stroke=solid, width=3.0 * k))
    shapes.append(Shape(circle(*at(-54, 4), 2.5 * k), fill=solid))
    return shapes


def contrail(at, puffs=6, alpha=0.6, spacing=13.0):
    """The puffs the launcher's ship leaves behind its stern (13 apart there; closer
    here, so a few fit inside the icon's mask)."""
    k = at.scale
    out = []
    for i in range(1, puffs + 1):
        back = i * spacing
        x, y = at(-58 - back, 4 + i * 0.6 + math.sin(i) * 1.5)
        out.append(Shape(circle(x, y, (3.0 + i * 0.9) * k), fill=colour(255, 255, 255, alpha * (1 - i / (puffs + 1)))))
    return out


def cloud_row(y, step, r, colour_, seed, wobble=2.5, x0=-6, x1=114):
    """A row of cloud-sea puffs, as the launcher rolls along its horizon."""
    out = []
    i = 0
    x = x0
    while x < x1 + step:
        h = _hash(seed * 31 + i)
        out.append(Shape(circle(x, y + wobble * _hash(seed * 7 + i), r * (0.8 + 0.4 * h)), fill=colour_))
        x += step
        i += 1
    return out


def puff(cx, cy, scale, alpha=1.0, seed=1):
    """A launcher cloud: overlapping circles over a soft blue underside."""
    out = []
    count = 5
    for pass_ in range(2):
        for i in range(count):
            u = i / (count - 1) - 0.5
            r = scale * (22 + 18 * _hash(seed * 31 + i)) * (1 - abs(u) * 0.9)
            px, py = cx + u * scale * 120, cy - r * 0.35 + _hash(seed * 17 + i) * scale * 6
            if pass_ == 0:
                out.append(Shape(circle(px, py + r * 0.28, r), fill=colour(170, 196, 232, alpha * 0.85)))
            else:
                out.append(Shape(circle(px, py, r), fill=colour(255, 255, 255, alpha)))
    return out


def _hash(i):
    x = (i * 747796405 + 2891336453) & 0xFFFFFFFF
    x = (((x >> ((x >> 28) + 4)) ^ x) * 277803737) & 0xFFFFFFFF
    x = (x >> 22) ^ x
    return (x & 0xFFFFFF) / 0xFFFFFF


def full(fill):
    return Shape(poly([(0, 0), (108, 0), (108, 108), (0, 108)]), fill=fill)


# ---- The variants ------------------------------------------------------------------

# The launcher's sky (draw_sky): top, middle, low and the warm band at the horizon.
SKY_TOP = colour(38, 104, 206)
SKY_MID = colour(118, 178, 238)
SKY_LOW = colour(214, 234, 252)
SKY_WARM = colour(252, 236, 210)
NAVY = colour(13, 32, 64)
GOLD = colour(242, 193, 78)


def sun(cx, cy, r, haze):
    out = [Shape(circle(cx, cy, haze), fill=Radial(cx, cy, haze, [(0.0, colour(255, 246, 214, 0.55)),
                                                                   (1.0, colour(255, 246, 214, 0.0))]))]
    out.append(Shape(circle(cx, cy, r * 1.2), fill=colour(255, 250, 230, 0.6)))
    out.append(Shape(circle(cx, cy, r), fill=colour(255, 252, 238)))
    return out


def variant_sky():
    """Morning sky: the launcher's own sky, the sun up and to the right, the cloud sea
    rolling along the bottom, and the ship crossing with its contrail."""
    at = Placement(55, 54, 0.46, -0.07)
    bg = [full(Linear(0, 18, 0, 92, [(0.0, SKY_TOP), (0.45, SKY_MID), (0.8, SKY_LOW), (1.0, SKY_WARM)]))]
    bg += sun(77, 31, 6.0, 20.0)
    bg += cloud_row(84, 11, 9, colour(214, 226, 248), seed=3, x0=-4)
    bg += cloud_row(92, 13, 11, colour(250, 252, 255), seed=5, x0=-10)
    bg.append(Shape(poly([(0, 96), (108, 96), (108, 108), (0, 108)]), fill=colour(250, 252, 255)))
    fg = contrail(at, puffs=3, alpha=0.75, spacing=8.0) + ship(at)
    return bg, fg, ship_monochrome(at)


def variant_sunset():
    """Sun behind the sails: a big low sun the ship crosses in front of, the sky warming
    from the launcher's blue to gold, and a rosy cloud sea."""
    at = Placement(55, 53, 0.46, -0.05)
    bg = [full(Linear(0, 12, 0, 92, [(0.0, colour(34, 72, 168)), (0.45, colour(130, 150, 220)),
                                     (0.75, colour(248, 190, 150)), (1.0, colour(255, 226, 170))]))]
    bg.append(Shape(circle(58, 52, 30), fill=Radial(58, 52, 30, [(0.0, colour(255, 240, 200, 0.7)),
                                                                   (1.0, colour(255, 240, 200, 0.0))])))
    bg.append(Shape(circle(58, 52, 19), fill=colour(255, 236, 178)))
    bg.append(Shape(circle(58, 52, 16.5), fill=colour(255, 246, 214)))
    bg += cloud_row(82, 11, 9, colour(246, 206, 200), seed=7, x0=-4)
    bg += cloud_row(91, 13, 11, colour(255, 240, 234), seed=9, x0=-10)
    bg.append(Shape(poly([(0, 96), (108, 96), (108, 108), (0, 108)]), fill=colour(255, 240, 234)))
    fg = contrail(at, puffs=3, alpha=0.7, spacing=8.0) + ship(at)
    return bg, fg, ship_monochrome(at)


MOON_RIM = colour(30, 38, 92)


def moon(cx, cy, r, face, glow):
    """A big moon with a soft glow and a couple of faint seas on its face."""
    out = [Shape(circle(cx, cy, r * 1.6), fill=Radial(cx, cy, r * 1.6, [(0.0, glow), (1.0, glow[:3] + (0.0,))]))]
    out.append(Shape(circle(cx, cy, r), fill=face))
    sea = colour(face[0] - 26, face[1] - 30, face[2] - 30, 0.55)
    for dx, dy, rr in ((-0.35, -0.3, 0.22), (0.3, 0.25, 0.16), (0.42, -0.42, 0.1)):
        out.append(Shape(circle(cx + dx * r, cy + dy * r, rr * r), fill=sea))
    return out


def variant_moon():
    """The moon behind the sails, outlined: the sunset look with a bigger moon that the
    whole ship crosses, and a dark navy rim around the ship so its pale sails stand out
    from the moon's face."""
    at = Placement(55, 53, 0.46, -0.05)
    bg = [full(Linear(0, 12, 0, 92, [(0.0, colour(30, 60, 150)), (0.45, colour(112, 128, 206)),
                                     (0.75, colour(240, 176, 150)), (1.0, colour(255, 220, 170))]))]
    bg += moon(56, 50, 25, colour(255, 232, 170), colour(255, 236, 190, 0.6))
    bg += cloud_row(82, 11, 9, colour(240, 196, 196), seed=7, x0=-4)
    bg += cloud_row(91, 13, 11, colour(255, 238, 232), seed=9, x0=-10)
    bg.append(Shape(poly([(0, 96), (108, 96), (108, 108), (0, 108)]), fill=colour(255, 238, 232)))
    fg = contrail(at, puffs=3, alpha=0.7, spacing=8.0) + ship(at, outline=MOON_RIM, width=1.3)
    return bg, fg, ship_monochrome(at)


def variant_moonlit():
    """Moonlit: a night sky (the launcher's blue gone deep) with a few stars, a big gold
    moon the whole ship crosses, the ship rimmed in navy, and a cloud sea in moonlight."""
    at = Placement(55, 53, 0.46, -0.05)
    bg = [full(Linear(0, 10, 0, 96, [(0.0, colour(14, 26, 74)), (0.55, colour(36, 64, 146)),
                                     (0.85, colour(92, 110, 186)), (1.0, colour(150, 150, 206))]))]
    for i, (x, y) in enumerate(((26, 28), (84, 24), (20, 50), (90, 58), (36, 20), (72, 16), (30, 66))):
        bg.append(Shape(circle(x, y, 0.55 + 0.5 * _hash(i + 60)), fill=colour(255, 246, 224, 0.85)))
    bg += moon(56, 50, 25, colour(255, 214, 120), colour(255, 214, 140, 0.45))
    bg += cloud_row(82, 11, 9, colour(118, 134, 200), seed=7, x0=-4)
    bg += cloud_row(91, 13, 11, colour(196, 206, 240), seed=9, x0=-10)
    bg.append(Shape(poly([(0, 96), (108, 96), (108, 108), (0, 108)]), fill=colour(196, 206, 240)))
    fg = contrail(at, puffs=3, alpha=0.55, spacing=8.0) + ship(at, outline=MOON_RIM, width=1.3)
    return bg, fg, ship_monochrome(at)


def variant_spyglass():
    """Through the spyglass: the launcher's navy panel and gold rim around a round
    window on the sky, with the ship sailing out past the rim."""
    at = Placement(55, 54, 0.5, -0.08)
    bg = [full(Radial(54, 54, 54, [(0.0, colour(28, 62, 118)), (1.0, NAVY)]))]
    sky_r = 27.0
    bg.append(Shape(circle(54, 54, sky_r), fill=Linear(0, 27, 0, 81, [(0.0, SKY_TOP), (0.55, SKY_MID),
                                                                       (0.85, SKY_LOW), (1.0, SKY_WARM)])))
    # The cloud sea inside the window, clipped to it by drawing it as chords.
    for y, r, c in ((68.0, 0.0, colour(214, 226, 248)), (73.0, 0.0, colour(250, 252, 255))):
        half = math.sqrt(max(0.0, sky_r * sky_r - (y - 54) ** 2))
        d = (f"M{n(54 - half)},{n(y)} Q{n(54 - half / 2)},{n(y - 5)} {n(54 - half / 4)},{n(y - 1)} "
             f"Q{n(54)},{n(y - 6)} {n(54 + half / 3)},{n(y - 1.5)} Q{n(54 + half * 0.7)},{n(y - 5)} {n(54 + half)},{n(y)} "
             f"A{n(sky_r)},{n(sky_r)} 0 0,1 {n(54 - half)},{n(y)} Z")
        bg.append(Shape(d, fill=c))
    bg.append(Shape(circle(54, 54, sky_r + 1.2), stroke=GOLD, width=2.4))
    # A few stars on the navy.
    for i, (x, y) in enumerate(((24, 30), (86, 26), (82, 84), (28, 80), (72, 20), (20, 58))):
        bg.append(Shape(circle(x, y, 0.6 + 0.5 * _hash(i + 40)), fill=colour(255, 246, 224, 0.7)))
    fg = contrail(at, puffs=2, alpha=0.8, spacing=8.0) + ship(at)
    return bg, fg, ship_monochrome(at)


VARIANTS = {
    "sky": ("Morning sky", variant_sky),
    "sunset": ("Sun behind the sails", variant_sunset),
    "spyglass": ("Through the spyglass", variant_spyglass),
    "moon": ("Moon behind the sails, outlined", variant_moon),
    "moonlit": ("Moonlit", variant_moonlit),
}

# ---- Writers -----------------------------------------------------------------------


def hex_colour(c):
    r, g, b, a = c
    return f"#{round(a * 255):02X}{r:02X}{g:02X}{b:02X}"


def vector_xml(shapes, comment):
    uses_aapt = any(isinstance(s.fill, (Linear, Radial)) for s in shapes)
    out = ['<?xml version="1.0" encoding="utf-8"?>',
           f"<!-- {comment} Written by tools/android/app_icon.py; edit that, not this. -->",
           '<vector xmlns:android="http://schemas.android.com/apk/res/android"']
    if uses_aapt:
        out.append('    xmlns:aapt="http://schemas.android.com/aapt"')
    out += ['    android:width="108dp"', '    android:height="108dp"',
            '    android:viewportWidth="108"', '    android:viewportHeight="108">']
    for s in shapes:
        attrs = [f'android:pathData="{s.d}"']
        body = []
        if s.stroke is not None:
            attrs += [f'android:strokeColor="{hex_colour(s.stroke)}"', f'android:strokeWidth="{n(s.width)}"',
                      f'android:strokeLineCap="{s.cap}"']
            if s.cap == "round":
                attrs.append('android:strokeLineJoin="round"')
        elif isinstance(s.fill, Linear):
            g = s.fill
            body = ['        <aapt:attr name="android:fillColor">',
                    f'            <gradient android:type="linear" android:startX="{n(g.x0)}" android:startY="{n(g.y0)}"'
                    f' android:endX="{n(g.x1)}" android:endY="{n(g.y1)}">']
            body += [f'                <item android:offset="{n(o)}" android:color="{hex_colour(c)}" />' for o, c in g.stops]
            body += ["            </gradient>", "        </aapt:attr>"]
        elif isinstance(s.fill, Radial):
            g = s.fill
            body = ['        <aapt:attr name="android:fillColor">',
                    f'            <gradient android:type="radial" android:centerX="{n(g.cx)}" android:centerY="{n(g.cy)}"'
                    f' android:gradientRadius="{n(g.r)}">']
            body += [f'                <item android:offset="{n(o)}" android:color="{hex_colour(c)}" />' for o, c in g.stops]
            body += ["            </gradient>", "        </aapt:attr>"]
        else:
            attrs.append(f'android:fillColor="{hex_colour(s.fill)}"')
        if s.even_odd:
            attrs.append('android:fillType="evenOdd"')
        head = "    <path\n" + "\n".join("        " + a for a in attrs)
        out.append(head + (">\n" + "\n".join(body) + "\n    </path>" if body else " />"))
    out.append("</vector>")
    return "\n".join(out) + "\n"


def svg_paths(shapes, ids):
    defs, body = [], []
    for s in shapes:
        fill = "none"
        if isinstance(s.fill, Linear):
            gid = f"g{next(ids)}"
            g = s.fill
            stops = "".join(f'<stop offset="{o}" stop-color="rgb{c[:3]}" stop-opacity="{c[3]}"/>' for o, c in g.stops)
            defs.append(f'<linearGradient id="{gid}" gradientUnits="userSpaceOnUse" x1="{g.x0}" y1="{g.y0}" '
                        f'x2="{g.x1}" y2="{g.y1}">{stops}</linearGradient>')
            fill = f"url(#{gid})"
        elif isinstance(s.fill, Radial):
            gid = f"g{next(ids)}"
            g = s.fill
            stops = "".join(f'<stop offset="{o}" stop-color="rgb{c[:3]}" stop-opacity="{c[3]}"/>' for o, c in g.stops)
            defs.append(f'<radialGradient id="{gid}" gradientUnits="userSpaceOnUse" cx="{g.cx}" cy="{g.cy}" '
                        f'r="{g.r}">{stops}</radialGradient>')
            fill = f"url(#{gid})"
        elif s.fill is not None:
            fill = f"rgb{s.fill[:3]}"
        a = [f'd="{s.d}"', f'fill="{fill}"']
        if s.fill is not None and not isinstance(s.fill, (Linear, Radial)):
            a.append(f'fill-opacity="{s.fill[3]}"')
        if s.stroke is not None:
            a += [f'stroke="rgb{s.stroke[:3]}"', f'stroke-opacity="{s.stroke[3]}"', f'stroke-width="{s.width}"',
                  f'stroke-linecap="{s.cap}"', f'stroke-linejoin="{"round" if s.cap == "round" else "miter"}"']
        if s.even_odd:
            a.append('fill-rule="evenodd"')
        body.append("<path " + " ".join(a) + "/>")
    return defs, body


def svg(layers, size, mask=None, view=(0, 0, 108, 108)):
    """The layers as one SVG of `size` pixels showing `view`, cut to `mask` (circle,
    squircle, rounded or None)."""
    import itertools
    ids = itertools.count()
    defs, body = [], []
    for shapes in layers:
        d, b = svg_paths(shapes, ids)
        defs += d
        body += b
    x, y, w, h = view
    clip = ""
    if mask:
        cx, cy, r = x + w / 2, y + h / 2, w / 2
        if mask == "circle":
            path = circle(cx, cy, r)
        elif mask == "rounded":
            path = rounded_rect(x, y, w, h, w * 0.18)
        else:
            path = squircle(cx, cy, r)
        defs.append(f'<clipPath id="mask"><path d="{path}"/></clipPath>')
        clip = ' clip-path="url(#mask)"'
    group = "".join(body)
    return (f'<svg xmlns="http://www.w3.org/2000/svg" width="{size}" height="{size}" viewBox="{x} {y} {w} {h}">'
            f'<defs>{"".join(defs)}</defs><g{clip}>{group}</g></svg>')


def rounded_rect(x, y, w, h, r):
    return (f"M{n(x + r)},{n(y)} H{n(x + w - r)} A{n(r)},{n(r)} 0 0,1 {n(x + w)},{n(y + r)} V{n(y + h - r)} "
            f"A{n(r)},{n(r)} 0 0,1 {n(x + w - r)},{n(y + h)} H{n(x + r)} A{n(r)},{n(r)} 0 0,1 {n(x)},{n(y + h - r)} "
            f"V{n(y + r)} A{n(r)},{n(r)} 0 0,1 {n(x + r)},{n(y)} Z")


def squircle(cx, cy, r, steps=96):
    pts = []
    for i in range(steps):
        t = 2 * math.pi * i / steps
        c, s = math.cos(t), math.sin(t)
        pts.append((cx + r * math.copysign(abs(c) ** 0.5, c), cy + r * math.copysign(abs(s) ** 0.5, s)))
    return poly(pts)


def png(svg_text):
    import cairosvg
    from PIL import Image
    return Image.open(io.BytesIO(cairosvg.svg2png(bytestring=svg_text.encode()))).convert("RGBA")


VISIBLE = (18, 18, 72, 72)  # the part of the 108 dp icon a launcher shows
DENSITIES = {"mdpi": 1.0, "hdpi": 1.5, "xhdpi": 2.0, "xxhdpi": 3.0, "xxxhdpi": 4.0}


def write(name):
    title, make = VARIANTS[name]
    bg, fg, mono = make()
    note = f'Variant "{name}" ({title}).'
    files = {
        "drawable/ic_launcher_background.xml": vector_xml(bg, f"App icon background. {note}"),
        "drawable/ic_launcher_foreground.xml": vector_xml(fg, f"App icon foreground: the launcher's ship. {note}"),
        "drawable/ic_launcher_monochrome.xml": vector_xml(mono, f"App icon for themed icons. {note}"),
    }
    adaptive = ('<?xml version="1.0" encoding="utf-8"?>\n'
                "<!-- Written by tools/android/app_icon.py. -->\n"
                '<adaptive-icon xmlns:android="http://schemas.android.com/apk/res/android">\n'
                '    <background android:drawable="@drawable/ic_launcher_background" />\n'
                '    <foreground android:drawable="@drawable/ic_launcher_foreground" />\n'
                '    <monochrome android:drawable="@drawable/ic_launcher_monochrome" />\n'
                "</adaptive-icon>\n")
    files["mipmap-anydpi-v26/ic_launcher.xml"] = adaptive
    files["mipmap-anydpi-v26/ic_launcher_round.xml"] = adaptive
    for rel, text in files.items():
        path = os.path.join(RES, rel)
        os.makedirs(os.path.dirname(path), exist_ok=True)
        with open(path, "w") as f:
            f.write(text)
    # The legacy icons, for launchers before adaptive icons (API 25 and older): the
    # layers flattened at 48 dp, square with rounded corners and round.
    for dpi, k in DENSITIES.items():
        size = round(48 * k)
        for suffix, mask in (("", "rounded"), ("_round", "circle")):
            image = png(svg([bg, fg], size, mask=mask, view=VISIBLE))
            path = os.path.join(RES, f"mipmap-{dpi}", f"ic_launcher{suffix}.png")
            os.makedirs(os.path.dirname(path), exist_ok=True)
            image.save(path, optimize=True)
    print(f"wrote variant {name} to {os.path.relpath(RES, ROOT)}")


def write_linux(name):
    """The desktop icons of the Linux download (docs/steam-deck.md): the same layers
    flattened as a rounded square, at the hicolor theme's sizes. Steam shows the desktop
    entry's icon for the game once it is added as a non-Steam game."""
    title, make = VARIANTS[name]
    bg, fg, _ = make()
    os.makedirs(LINUX_ICONS, exist_ok=True)
    for size in LINUX_SIZES:
        path = os.path.join(LINUX_ICONS, f"skies-eternal-{size}.png")
        png(svg([bg, fg], size, mask="rounded", view=VISIBLE)).save(path, optimize=True)
    print(f"wrote variant {name} to {os.path.relpath(LINUX_ICONS, ROOT)}")


def write_windows(name):
    """The icon of the Windows download (docs/windows.md): the Linux desktop icon's
    rounded square, drawn from the vectors at each size a .ico holds, which
    platforms/windows/skies-eternal.rc puts in the .exe."""
    title, make = VARIANTS[name]
    bg, fg, _ = make()
    os.makedirs(os.path.dirname(WINDOWS_ICON), exist_ok=True)
    images = [png(svg([bg, fg], size, mask="rounded", view=VISIBLE)).convert("RGBA") for size in WINDOWS_SIZES]
    largest = images[-1]
    largest.save(WINDOWS_ICON, format="ICO", sizes=[(s, s) for s in WINDOWS_SIZES], append_images=images[:-1])
    print(f"wrote variant {name} to {os.path.relpath(WINDOWS_ICON, ROOT)}")


# The .icns entries, as macOS 11's iconutil writes them: each a PNG, by OSType, at its
# pixel size. icp4 and icp5 are 16 and 32 at 1x, ic11 to ic14 the @2x of 16 to 256, ic07
# to ic10 128 to 1024 (ic10 is 512@2x).
ICNS_ENTRIES = (("icp4", 16), ("icp5", 32), ("ic11", 32), ("ic12", 64), ("ic07", 128), ("ic13", 256),
                ("ic08", 256), ("ic14", 512), ("ic09", 512), ("ic10", 1024))


def macos_icon(size):
    """The icon on the Mac's grid (macOS 11 on): a 1024 canvas with the body, a rounded
    square of 824 with corners of 185 as in Apple's template, 100 in from each edge,
    over a soft shadow. The body shows what Android's launchers show (VISIBLE), drawn
    from the vectors at this size so the small sizes stay sharp."""
    from PIL import Image, ImageDraw, ImageFilter
    k = size / 1024
    body = max(1, round(824 * k))
    left = round(100 * k)
    art = png(svg([*VARIANTS[ICON_VARIANT][1]()[:2]], body, view=VISIBLE))
    # The rounded square: straight sides and corners of 185 in 824, as Apple's template,
    # drawn 4x and scaled down for its edge.
    ss = body * 4
    mask = Image.new("L", (ss, ss), 0)
    ImageDraw.Draw(mask).rounded_rectangle([0, 0, ss - 1, ss - 1], radius=round(ss * 185 / 824), fill=255)
    mask = mask.resize((body, body), Image.LANCZOS)
    art.putalpha(Image.composite(art.getchannel("A"), Image.new("L", (body, body), 0), mask))
    canvas = Image.new("RGBA", (size, size), (0, 0, 0, 0))
    if size >= 64:
        # Apple's template shadow: black, 12 down, a 28 blur, about a third strong.
        shadow = Image.new("RGBA", (size, size), (0, 0, 0, 0))
        dark = Image.new("RGBA", (body, body), (0, 0, 0, 90))
        shadow.paste(dark, (left, left + round(12 * k)), mask)
        canvas.alpha_composite(shadow.filter(ImageFilter.GaussianBlur(14 * k)))
    canvas.alpha_composite(art, (left, left))
    return canvas


ICON_VARIANT = DEFAULT_VARIANT


def write_icns(path, images):
    """A .icns of PNG entries (images: pixel size to image)."""
    import struct
    chunks = []
    for ostype, size in ICNS_ENTRIES:
        data = io.BytesIO()
        images[size].save(data, "PNG", optimize=True)
        chunks.append(ostype.encode() + struct.pack(">I", 8 + len(data.getvalue())) + data.getvalue())
    body = b"".join(chunks)
    with open(path, "wb") as f:
        f.write(b"icns" + struct.pack(">I", 8 + len(body)) + body)


def write_macos(name):
    """The Mac app's icon (docs/macos.md): platforms/macos/AppIcon.icns, which the app
    bundle carries as its CFBundleIconFile, and its 1024 master as a PNG beside it."""
    global ICON_VARIANT
    ICON_VARIANT = name
    os.makedirs(MACOS_DIR, exist_ok=True)
    images = {size: macos_icon(size) for size in sorted({size for _, size in ICNS_ENTRIES})}
    images[1024].save(os.path.join(MACOS_DIR, "AppIcon-1024.png"), optimize=True)
    write_icns(os.path.join(MACOS_DIR, "AppIcon.icns"), images)
    print(f"wrote variant {name} to {os.path.relpath(MACOS_DIR, ROOT)}")


def preview(out_dir):
    """A sheet per variant: the masks launchers use, small sizes as on a home screen,
    the themed (monochrome) icon on light and dark, and the layers on their own."""
    from PIL import Image, ImageDraw, ImageFont
    os.makedirs(out_dir, exist_ok=True)
    try:
        font = ImageFont.truetype(os.path.join(ROOT, "assets", "launcher", "Fredoka-SemiBold.ttf"), 30)
        small = ImageFont.truetype(os.path.join(ROOT, "assets", "launcher", "Fredoka-Medium.ttf"), 20)
    except OSError:
        font = small = ImageFont.load_default()
    sheets = []
    for name, (title, make) in VARIANTS.items():
        bg, fg, mono = make()
        sheet = Image.new("RGBA", (1600, 560), (240, 236, 228, 255))
        d = ImageDraw.Draw(sheet)
        d.text((30, 18), f"{title}  ({name})", font=font, fill=(30, 40, 60))
        x = 30
        for mask in ("circle", "squircle", "rounded"):
            sheet.alpha_composite(png(svg([bg, fg], 300, mask=mask, view=VISIBLE)), (x, 70))
            d.text((x, 380), mask, font=small, fill=(80, 90, 110))
            x += 320
        # The whole 108 dp canvas with the 72 dp view and the 66 dp safe circle marked.
        whole = png(svg([bg, fg], 300))
        dd = ImageDraw.Draw(whole)
        k = 300 / 108
        dd.rectangle([18 * k, 18 * k, 90 * k, 90 * k], outline=(255, 0, 120), width=2)
        dd.ellipse([21 * k, 21 * k, 87 * k, 87 * k], outline=(255, 0, 120), width=2)
        sheet.alpha_composite(whole, (x, 70))
        d.text((x, 380), "full 108 dp, 72 dp view, 66 dp safe", font=small, fill=(80, 90, 110))
        x += 320
        # Home screen sizes on a wallpaper, and themed icons.
        wall = Image.new("RGBA", (290, 300), (52, 60, 84, 255))
        wd = ImageDraw.Draw(wall)
        for i in range(300):
            wd.line([(0, i), (290, i)], fill=(40 + i // 6, 52 + i // 8, 90 + i // 10, 255))
        wall.alpha_composite(png(svg([bg, fg], 96, mask="circle", view=VISIBLE)), (20, 20))
        wall.alpha_composite(png(svg([bg, fg], 64, mask="squircle", view=VISIBLE)), (140, 36))
        wall.alpha_composite(png(svg([bg, fg], 48, mask="rounded", view=VISIBLE)), (225, 44))
        # Themed: Material You tints the background a pale tone and the glyph a dark one.
        for j, (paper, ink) in enumerate((((214, 227, 255), (16, 48, 96)), ((28, 44, 72), (180, 205, 255)))):
            alpha = png(svg([mono], 96, mask="circle", view=VISIBLE)).getchannel("A")
            glyph = Image.new("RGBA", (96, 96), ink + (255,))
            glyph.putalpha(alpha)
            backing = png(svg([[full(colour(*paper))]], 96, mask="circle", view=VISIBLE))
            backing.alpha_composite(glyph)
            wall.alpha_composite(backing, (20 + j * 120, 170))
        sheet.alpha_composite(wall, (x, 70))
        d.text((x, 380), "home screen sizes, themed", font=small, fill=(80, 90, 110))
        # The layers on their own.
        y = 420
        lx = 30
        for label, layer in (("background layer", bg), ("foreground layer", fg), ("monochrome layer", mono)):
            check = Image.new("RGBA", (120, 120), (255, 255, 255, 255))
            cd = ImageDraw.Draw(check)
            for i in range(0, 120, 12):
                for j in range(0, 120, 12):
                    if (i + j) // 12 % 2:
                        cd.rectangle([i, j, i + 11, j + 11], fill=(214, 214, 214, 255))
            check.alpha_composite(png(svg([layer], 120)))
            sheet.alpha_composite(check, (lx, y))
            d.text((lx + 130, y + 48), label, font=small, fill=(80, 90, 110))
            lx += 330
        path = os.path.join(out_dir, f"icon-{name}.png")
        sheet.save(path)
        sheets.append(sheet)
        print(path)
    combined = Image.new("RGBA", (1600, 560 * len(sheets)), (255, 255, 255, 255))
    for i, s in enumerate(sheets):
        combined.alpha_composite(s, (0, 560 * i))
    path = os.path.join(out_dir, "icon-variants.png")
    combined.convert("RGB").save(path)
    print(path)


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = ap.add_subparsers(dest="cmd", required=True)
    w = sub.add_parser("write", help="write the app's icon resources")
    w.add_argument("--variant", default=DEFAULT_VARIANT, choices=sorted(VARIANTS))
    lx = sub.add_parser("linux", help="write the Linux desktop icons")
    lx.add_argument("--variant", default=DEFAULT_VARIANT, choices=sorted(VARIANTS))
    mc = sub.add_parser("macos", help="write the Mac app's icon")
    mc.add_argument("--variant", default=DEFAULT_VARIANT, choices=sorted(VARIANTS))
    wi = sub.add_parser("windows", help="write the Windows .exe's icon")
    wi.add_argument("--variant", default=DEFAULT_VARIANT, choices=sorted(VARIANTS))
    p = sub.add_parser("preview", help="draw a sheet of every variant")
    p.add_argument("-o", "--out", default=os.path.join(ROOT, "build", "app-icon"))
    args = ap.parse_args()
    if args.cmd == "write":
        write(args.variant)
    elif args.cmd == "linux":
        write_linux(args.variant)
    elif args.cmd == "macos":
        write_macos(args.variant)
    elif args.cmd == "windows":
        write_windows(args.variant)
    else:
        preview(args.out)


if __name__ == "__main__":
    sys.exit(main())
