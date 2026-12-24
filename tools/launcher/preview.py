#!/usr/bin/env python3
"""Draws the launcher to PNGs without a window or a GPU (docs/launcher.md, "Previews").

    python3 tools/launcher/preview.py --imgui <imgui source dir> -o build/launcher-preview \\
        [--size 1280x720] [--scale 2] [shot...]

A shot is NAME[:key=value,...] with keys deck (0-8), time (seconds), base (command-line
flags, with + for spaces), settings (a settings file), hover (x/y), wheel (notches scrolled down at the hover point), mods (a/b/_c, _ for
off), shaders (a count), sail (seconds since Set Sail), ui (the launcher's size),
handheld (1: as a Steam Deck or Android lays it out), android (1: Android's advice
to turn on Fewer draws), import (the Dreamcast music
import: none, found, DONE/TOTAL with + for /, done, failed or missing), texture-import
(the same for the Dreamcast textures), disc-import (the same for the Japanese disc, on deck 0), old-import (1: the soundtrack's folder is from
before 1.4.2, so its row shows the hint to import again), scenes (1 or 0 for each cutscene, reached or not), controls (the Controls deck:
pad, none, listen or own), touch-edit (Arrange the touch controls, open: gamecube or
diamond), touch-select (the control chosen in it, by number) and version (this
build's, v1.2.0 unless given). With no shots it draws one of each deck. The imgui sources are the ones aurora fetches (build/<preset>/_deps/imgui-src)
or any imgui 1.91 checkout. Needs a C++20 compiler and Pillow.
"""

import argparse
import glob
import os
import subprocess
import sys
import tempfile

from PIL import Image

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
LAUNCHER = os.path.join(ROOT, "src", "features", "launcher")
ASSETS = os.path.join(ROOT, "assets", "launcher")
LOGO = os.path.join(ROOT, "assets", "title", "eternal-logo.png")
CHANGELOG = os.path.join(ROOT, "CHANGELOG.md")

DEFAULT_SHOTS = [
    "papers:deck=0",
    "sails:deck=1",
    "crew:deck=2",
    "shanties:deck=3",
    "uncharted:deck=4",
    "stowaways:deck=5,mods=drill_sergeant/harder_bosses/_pink_village",
    "helm:deck=6",
    "cutscenes:deck=7,scenes=1/1/1/0/0",
    "news:deck=8",
]

SAMPLE_SETTINGS = """\
disc = /Users/captain/Games/Skies of Arcadia Legends (USA).rvz
font = /Users/captain/Library/Application Support/Dolphin/GC/font_western.bin
widescreen = on
fps = 60
fps_lead = on
bloom = subtle
save_anywhere = on
load_where_saved = on
dreamcast_music = /Users/captain/skies-dreamcast/dcmusic
"""


def find_imgui(given):
    if given:
        return given
    for path in glob.glob(os.path.join(ROOT, "build", "*", "_deps", "imgui-src")):
        return path
    sys.exit("preview.py: no imgui sources; pass --imgui <dir> (aurora fetches them into "
             "build/<preset>/_deps/imgui-src)")


def build(imgui, work):
    binary = os.path.join(work, "launcher-preview")
    sources = [os.path.join(ROOT, "tools", "launcher", "preview.cpp"),
               os.path.join(LAUNCHER, "launcher_ui.cpp"),
               os.path.join(LAUNCHER, "launcher_model.cpp"),
               os.path.join(LAUNCHER, "release_notes.cpp"),
               os.path.join(ROOT, "src", "features", "controls", "touch_layout.cpp"),
               os.path.join(ROOT, "src", "features", "scenes", "scene_list.c")]
    sources += [os.path.join(imgui, name) for name in
                ("imgui.cpp", "imgui_draw.cpp", "imgui_tables.cpp", "imgui_widgets.cpp")]
    # Some imgui copies (imgui_bundle's) carry a stack-layout extension imgui.cpp calls into.
    sources += glob.glob(os.path.join(imgui, "imgui_stacklayout.cpp"))
    compiler = os.environ.get("CXX", "c++")
    subprocess.run([compiler, "-std=c++20", "-O2", "-I", imgui, "-I", LAUNCHER, "-o", binary] + sources,
                   check=True)
    return binary


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--imgui")
    parser.add_argument("-o", "--out", default=os.path.join(ROOT, "build", "launcher-preview"))
    parser.add_argument("--size", default="1280x720")
    parser.add_argument("--scale", type=float, default=2.0)
    parser.add_argument("shots", nargs="*")
    args = parser.parse_args()
    width, height = (int(v) for v in args.size.split("x"))
    os.makedirs(args.out, exist_ok=True)
    with tempfile.TemporaryDirectory() as work:
        binary = build(find_imgui(args.imgui), work)
        logo = Image.open(LOGO).convert("RGBA")
        logo = logo.resize((1100, round(1100 * logo.height / logo.width)), Image.LANCZOS)
        logo_raw = os.path.join(work, "logo.rgba")
        with open(logo_raw, "wb") as handle:
            handle.write(logo.tobytes())
        sample = os.path.join(work, "sample.ini")
        with open(sample, "w") as handle:
            handle.write(SAMPLE_SETTINGS)
        for shot in args.shots or DEFAULT_SHOTS:
            name, _, spec = shot.partition(":")
            command = [binary, os.path.join(work, "frame.rgba"), str(width), str(height), str(args.scale), ASSETS,
                       logo_raw, str(logo.width), str(logo.height)]
            if "settings=" not in spec:
                command += ["--settings", sample]
            if "version=" not in spec:
                command += ["--version", "v1.2.0"]
            command += ["--whats-new", CHANGELOG]
            for item in filter(None, spec.split(",")):
                key, _, value = item.partition("=")
                if key == "base":
                    value = value.replace("+", " ")
                elif key == "hover":
                    value = value.replace("/", ",")
                elif key in ("mods", "scenes"):
                    value = value.replace("/", ",")
                elif key in ("import", "texture-import", "disc-import"):
                    value = value.replace("+", "/")
                elif key == "settings" and value == "none":
                    value = os.devnull
                command += ["--" + key, value]
            subprocess.run(command, check=True)
            w, h = round(width * args.scale), round(height * args.scale)
            with open(os.path.join(work, "frame.rgba"), "rb") as handle:
                image = Image.frombytes("RGBA", (w, h), handle.read())
            path = os.path.join(args.out, name + ".png")
            image.convert("RGB").save(path)
            print(path)


if __name__ == "__main__":
    main()
