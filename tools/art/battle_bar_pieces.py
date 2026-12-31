#!/usr/bin/env python3
"""Cuts the battle bar's pieces (assets/battle-bar) from the drawings they were made as.

    battle_bar_pieces.py <folder of drawings> [theme ...]

A drawing is <letter>-<piece>.png, big and with room round it: the room is cut off and the rest made
the size the bar draws it at on a 4K screen (src/features/controls/battle_bar_theme.cpp has where
a frame's corners are cut). The other pieces and the icons came cut to size. Needs Pillow.
"""
import pathlib
import sys

from PIL import Image

OUT = pathlib.Path(__file__).resolve().parents[2] / "assets" / "battle-bar"
THEMES = {"brass": "A", "chart": "B", "moonlit": "C"}
PIECES = {"bar": ("bar", None, 400), "panel": ("panel", 512, 512), "tile": ("button", 256, 256), "tile_on": ("button-on", 256, 256)}
CHART_TILE = 512  # a frame, whose corners are drawn larger than a round one's whole


def main():
    if len(sys.argv) < 2:
        sys.exit(__doc__)
    for theme in sys.argv[2:] or THEMES:
        for name, (drawing, wide, high) in PIECES.items():
            image = Image.open(pathlib.Path(sys.argv[1]) / f"{THEMES[theme]}-{drawing}.png").convert("RGBA")
            box = image.getchannel("A").point(lambda v: 255 if v > 40 else 0).getbbox()
            image = image.crop(box)
            if theme == "chart" and name.startswith("tile"):
                wide = high = CHART_TILE
            wide_now = wide or round(image.width * high / image.height)
            # with its alpha multiplied in, so that nothing outside the edge bleeds into it
            image = image.convert("RGBa").resize((wide_now, high), Image.LANCZOS).convert("RGBA")
            (OUT / theme).mkdir(parents=True, exist_ok=True)
            image.save(OUT / theme / f"{name}.png", optimize=True)


if __name__ == "__main__":
    main()
