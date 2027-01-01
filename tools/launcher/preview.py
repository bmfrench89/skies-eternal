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
diamond), touch-select (the control chosen in it, by number), languages (language mods, ca=Català/pl=Polski), sky (day or night), preparing (the first Set Sail's
screen instead, with that much done, 0 to 1), newer (the newest version, as the notice of it has it), in-game (1: open over the game, on black) and version (this
build's, v1.2.0 unless given). With no shots it draws one of each deck. The imgui sources are the ones aurora fetches (build/<preset>/_deps/imgui-src)
or any imgui 1.91 checkout. Needs a C++20 compiler and Pillow.
"""

import argparse
import concurrent.futures
import glob
import os
import shutil
import subprocess
import sys
import tempfile

from PIL import Image

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
LAUNCHER = os.path.join(ROOT, "src", "launcher")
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


def compile_all(imgui, work, sources):
    """The sources' objects, compiled side by side."""
    cxx = [os.environ.get("CXX", "c++"), "-std=c++20"]
    cc = [os.environ.get("CC", "cc")]

    def one(source):
        output = os.path.join(work, os.path.basename(source) + ".o")
        subprocess.run([*(cc if source.endswith(".c") else cxx), "-O2", "-I", imgui, "-c", source, "-o", output], check=True)
        return output

    with concurrent.futures.ThreadPoolExecutor(os.cpu_count()) as pool:
        return list(pool.map(one, sources))


def shared_objects(imgui, work):
    """ImGui, the touch layout, the scene list and preview_frame.cpp: what the preview links besides the launcher."""
    sources = [os.path.join(ROOT, "tools", "launcher", "preview_frame.cpp"),
               os.path.join(ROOT, "src", "features", "controls", "touch_layout.cpp"),
               os.path.join(ROOT, "src", "features", "scenes", "scene_list.c")]
    sources += [os.path.join(imgui, name) for name in
                ("imgui.cpp", "imgui_draw.cpp", "imgui_tables.cpp", "imgui_widgets.cpp")]
    # Some imgui copies (imgui_bundle's) carry a stack-layout extension imgui.cpp calls into.
    sources += glob.glob(os.path.join(imgui, "imgui_stacklayout.cpp"))
    return compile_all(imgui, work, sources)


def build(imgui, work, shared):
    """The preview program (src/launcher/examples/preview.rs)."""
    objects = compile_all(imgui, work, [os.path.join(LAUNCHER, "c", "imgui_layer.cpp")]) + shared
    target = os.path.join(ROOT, "build", "cargo-launcher")
    link = [flag for path in objects + ["-lc++" if sys.platform == "darwin" else "-lstdc++"]
            for flag in ("-C", "link-arg=" + path)]
    subprocess.run([os.environ.get("CARGO", "cargo"), "rustc", "--quiet", "--locked", "--release", "--features", "screen,new-version",
                    "--example", "preview", "--manifest-path", os.path.join(LAUNCHER, "Cargo.toml"), "--"] + link,
                   check=True, env={**os.environ, "CARGO_TARGET_DIR": target})
    binary = os.path.join(work, "launcher-preview")
    shutil.copy(os.path.join(target, "release", "examples", "preview"), binary)
    return binary


def write_logo(work):
    """The title's logo as raw pixels: the arguments that name it."""
    logo = Image.open(LOGO).convert("RGBA")
    logo = logo.resize((1100, round(1100 * logo.height / logo.width)), Image.LANCZOS)
    path = os.path.join(work, "logo.rgba")
    with open(path, "wb") as handle:
        handle.write(logo.tobytes())
    return [path, str(logo.width), str(logo.height)]


def save_picture(raw, width, height, path):
    with open(raw, "rb") as handle:
        Image.frombytes("RGBA", (width, height), handle.read()).convert("RGB").save(path)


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
        imgui = find_imgui(args.imgui)
        shared = shared_objects(imgui, work)
        binary = build(imgui, work, shared)
        logo = write_logo(work)
        sample = os.path.join(work, "sample.ini")
        with open(sample, "w") as handle:
            handle.write(SAMPLE_SETTINGS)

        def draw(shot):
            name, _, spec = shot.partition(":")
            raw = os.path.join(work, name + ".rgba")
            command = [binary, raw, str(width), str(height), str(args.scale), ASSETS,
                       *logo]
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
            path = os.path.join(args.out, name + ".png")
            save_picture(raw, w, h, path)
            return path

        with concurrent.futures.ThreadPoolExecutor(os.cpu_count()) as pool:
            for path in pool.map(draw, args.shots or DEFAULT_SHOTS):
                print(path)


if __name__ == "__main__":
    main()
