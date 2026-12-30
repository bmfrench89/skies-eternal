#!/usr/bin/env python3
"""Runs the game's own code with no disc, on files made from nothing, and takes pictures of it
(docs/offline-bench.md): a room of the pagoda, the world map with the mod's island, or one of its fights.

    bench.py build
    bench.py room LETTER [-o OUT] [-n FRAMES] [KEY=VALUE...]
    bench.py sky [-o OUT] [-n FRAMES] [--at X HEIGHT Z HEADING] [KEY=VALUE...]
    bench.py fight NAME [-o OUT] [-n FRAMES] [--do ORDERS] [--shots LIST] [KEY=VALUE...]
    bench.py sheet OUT COLUMNS WIDTH PICTURE...

It needs the finished build of the preset linux-x64-release, Xvfb, Mesa's software Vulkan driver, lld, and a Python
with numpy and Pillow. Everything it makes is in build/bench. A run writes OUT.png and OUT.log and ends with the
program's exit code: 0 is a run to the last frame.
"""
import argparse
import contextlib
import os
import re
import shlex
import shutil
import struct
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
WORK = os.path.join(ROOT, "build", "bench")
FILES = os.path.join(WORK, "files")
PROGRAM = os.path.join(WORK, "harness")
MOD = os.path.join(ROOT, "assets", "mods", "twin_dragon_pagoda")
TESTS = os.path.join(ROOT, "build", "units-only")
MADE = os.path.join(TESTS, "pagoda_fights_tests_out")       # the made-up epevent.evp and its Lua, by the fights' test
SOURCES = ("harness.c", "stand_ins.c", "field.c", "watch.c", "fight.c", "stage.c", "ai_tables.c", "world.c")
WRAPPED = ("deferred_record_model", "battle_resource_load_common_tables", "battle_enemy_config_lookup",
           "battle_enemy_slot_fallen", "sailing_panels_create_for_ship")
INCLUDES = ("src/game/include", "src/features/modfiles", "src/features/language", "src/formats",
            "src/features/effects", "src/features/scripting")
# Each fight's flag, and who stands where: enemy:column:row from slot 4 on (docs/twin-dragon-pagoda.md, slice 3).
FIGHTS = {"ikazuchi": ("0xD20", "49:5:2"), "utsusemi": ("0xD21", "50:5:2"),
          "hayate": ("0xD22", "51:5:2,52:2:3,52:8:3"), "shirasagi": ("0xD23", "53:5:2"),
          "raikirin": ("0xD24", "54:5:2"), "kiri": ("0xD25", "55:5:2,56:3:3,56:8:3"), "twins": ("0xD26", None)}
START = "route_command_kind1(0, -5000, 60, 1180, 180)"      # world_map.lua: north of the island, over Yafutoma


# --- building -----------------------------------------------------------------------------------------


def link(out, build, sources, less=("src/app/main.c",), wrapped=(), includes=()):
    """The game as built, less some of its files, with `sources` in their place. Nothing changes in the build's
    folder. (Also what the second screen's preview runs companion.c with, tools/android/companion_preview.)"""
    with open(os.path.join(build, "build.ninja"), encoding="utf-8") as f:
        text = f.read()

    def block(start):
        i = text.index(start)
        head, *rest = text[i:text.index("\n\n", i)].split("\n")
        return head, dict(m.groups() for m in (re.match(r"\s+(\w+) = (.*)", line) for line in rest) if m)

    head, made = block("build skies-eternal:")
    objects = [os.path.join(build, w) for w in head.split(" | ")[0].split()[3:]
               if w.endswith(".o") and not w.endswith(tuple(name + ".o" for name in less))]
    libraries = [w if w[0] in "-/" else os.path.join(build, w) for w in shlex.split(made["LINK_LIBRARIES"])]
    _, unit = block("build CMakeFiles/skies-eternal.dir/src/app/main.c.o:")
    folder = os.path.join(WORK, "objects")
    os.makedirs(folder, exist_ok=True)
    own, running = [], []
    for source in sources:
        own.append(os.path.join(folder, os.path.basename(source) + ".o"))
        running.append(subprocess.Popen(
            ["clang", "-g", "-O1", "-fno-omit-frame-pointer", "-pthread", "-std=gnu11", "-Wall",
             "-Wno-unused-function", *shlex.split(unit["DEFINES"]), *shlex.split(unit["INCLUDES"]),
             *(f"-I{ROOT}/{i}" for i in (*INCLUDES, *includes)), "-c", source, "-o", own[-1]]))
    if any([p.wait() for p in running]):
        sys.exit("the bench's own files do not compile")
    listed = os.path.join(folder, os.path.basename(out) + ".rsp")
    with open(listed, "w", encoding="utf-8") as f:
        f.writelines(f'"{o}"\n' for o in objects + own + libraries)
    subprocess.run(["clang++", "-O2", "-g", "-pthread", "@" + listed, "-o", out, "-fuse-ld=lld",
                    *("-Wl,--wrap=" + name for name in wrapped)], check=True)
    print("linked", out, "from", len(objects), "of the game's objects")


def command_build(args):
    tables = os.path.join(WORK, "objects", "tables_field.c")
    os.makedirs(os.path.dirname(tables), exist_ok=True)
    subprocess.run([sys.executable, os.path.join(HERE, "tables.py"), tables], check=True)
    link(PROGRAM, args.build, [os.path.join(HERE, s) for s in SOURCES] + [tables], wrapped=WRAPPED,
         includes=("tools/bench",))
    subprocess.run([sys.executable, os.path.join(HERE, "files.py"), FILES], check=True)
    if not os.path.isfile(os.path.join(TESTS, "build.ninja")):
        subprocess.run(["cmake", "--preset", "units-only"], cwd=ROOT, check=True, stdout=subprocess.DEVNULL)
    subprocess.run(["cmake", "--build", "--preset", "units-only", "--target", "pagoda_fights_tests"], cwd=ROOT,
                   check=True, stdout=subprocess.DEVNULL)
    subprocess.run([os.path.join(TESTS, "pagoda_fights_tests")], cwd=ROOT, check=True)


# --- running ------------------------------------------------------------------------------------------


@contextlib.contextmanager
def display():
    """A display of the run's own; its number comes from Xvfb."""
    reading, writing = os.pipe()
    server = subprocess.Popen(["Xvfb", "-displayfd", str(writing), "-screen", "0", "1280x960x24", "-nolisten", "tcp"],
                              pass_fds=[writing], stderr=subprocess.DEVNULL)
    os.close(writing)
    try:
        with os.fdopen(reading) as told:
            number = told.readline().strip()
        if not number:
            sys.exit("Xvfb gave no display")
        yield ":" + number
    finally:
        server.terminate()
        server.wait()


def play(options, log=None, limit=60, debug=False):
    """The program with these options; its exit code."""
    if not os.path.isfile(PROGRAM):
        sys.exit("no program yet: bench.py build")
    return run([PROGRAM, *(f"{k}={v}" for k, v in options.items() if v is not None)], log, limit, debug)


def run(command, log=None, limit=60, debug=False):
    """A program on a display and in a home folder of its own; its exit code."""
    if debug:
        command = ["gdb", "-q", "-batch", "-ex", "handle SIGFPE SIGSEGV SIGBUS nostop noprint pass",
                   "-ex", "break harness_crash", "-ex", "run", "-ex", "bt", "--args", *command]
    with tempfile.TemporaryDirectory(prefix="home", dir=WORK) as home, display() as number:
        driver = "/usr/share/vulkan/icd.d/lvp_icd.json"
        env = {**os.environ, "HOME": home, "DISPLAY": number, "SDL_AUDIODRIVER": "dummy",
               "VK_ICD_FILENAMES": driver, "VK_DRIVER_FILES": driver}
        for name in ("DATA_HOME", "CONFIG_HOME", "CACHE_HOME", "RUNTIME_DIR"):
            env["XDG_" + name] = os.path.join(home, name.lower())
            os.makedirs(env["XDG_" + name], mode=0o700)
        with open(log, "w", encoding="utf-8") if log else contextlib.nullcontext() as f:
            try:
                return subprocess.run(command, cwd=home, env=env, stdout=f, stderr=subprocess.STDOUT if f else None,
                                      timeout=limit).returncode
            except subprocess.TimeoutExpired:
                return 124


def end(args, code):
    with open(args.out + ".log", encoding="utf-8", errors="replace") as f:
        lines = [line.rstrip() for line in f]
    told = [line for line in lines if re.search(r"crash: signal|FATAL|cannot |could not|\[script [34]\]", line)]
    folder, name = os.path.split(args.out)
    pictures = [f for f in sorted(os.listdir(folder)) if re.fullmatch(re.escape(name) + r"(\.\d+)?\.png", f)]
    print("\n".join([*told[:12], f"exit {code}: {args.out}.log, pictures: {' '.join(pictures) or 'none'}"]))
    return code


def on_disc(folder, place):
    """The stand-in disc of a place in `folder`, with the mod's files for the field on it, and the mod's scripts."""
    disc, scripts = os.path.join(folder, "disc"), os.path.join(folder, "scripts")
    shutil.copytree(os.path.join(FILES, place), disc)
    os.makedirs(os.path.join(disc, "field"), exist_ok=True)
    fields = os.path.join(MOD, "files", "field")
    for name in os.listdir(fields):
        if name.endswith(".mld"):
            os.symlink(os.path.join(fields, name), os.path.join(disc, "field", name))
        if re.fullmatch(r"a362.\.mld", name):               # a script file with no script: the mod brings its own
            with open(os.path.join(disc, "field", f"me{name[1:5]}.sct"), "wb") as f:
                f.write(struct.pack(">8I", 0x20, 0, 0, *[0xC] * 5))
    # The effects are the battle's, which is not set up in the field.
    shutil.copytree(MOD, os.path.join(scripts, "mods", os.path.basename(MOD)),
                    ignore=shutil.ignore_patterns("files", "effects"))
    with open(os.path.join(scripts, "mods", "load_order.txt"), "w", encoding="utf-8") as f:
        f.write(os.path.basename(MOD) + "\n")
    return {"mode": "field", "disc": os.path.join(FILES, "empty.gcm"), "files": disc, "scripts": scripts}


def command_room(args):
    with tempfile.TemporaryDirectory(prefix="room", dir=WORK) as folder:
        options = {**on_disc(folder, "disc"), "route": 362, "letter": args.letter, "out": args.out + ".png",
                   "frames": args.frames, **args.more}
        return end(args, play(options, args.out + ".log", args.limit, args.gdb))


def command_sky(args):
    with tempfile.TemporaryDirectory(prefix="sky", dir=WORK) as folder:
        options = on_disc(folder, "sky")
        with open(os.path.join(HERE, "world_map.lua"), encoding="utf-8") as f:
            script = f.read()
        if START not in script:
            sys.exit("world_map.lua no longer has the start this command moves")
        if args.at:
            script = script.replace(START, "route_command_kind1(0, {:g}, {:g}, {:g}, {:g})".format(*args.at))
        source, empty = os.path.join(folder, "me099k.lua"), os.path.join(folder, "empty")
        with open(source, "w", encoding="utf-8") as f:
            f.write(script)
        os.makedirs(os.path.join(empty, "mods"))
        with open(os.path.join(empty, "mods", "load_order.txt"), "w", encoding="utf-8"):
            pass
        made = os.path.join(options["files"], "field", "me099k.sct")
        code = play({"disc": options["disc"], "files": options["files"], "scripts": empty, "compile": source,
                     "to": made}, args.out + ".log")
        if code or not os.path.isfile(made):
            return end(args, code or 2)
        if args.battle:
            os.environ["AFTERBATTLE"] = "1"
        options |= {"route": 99, "letter": "k", "out": args.out + ".png", "frames": args.frames, **args.more}
        return end(args, play(options, args.out + ".log", args.limit, args.gdb))


def command_fight(args):
    flag, foes = FIGHTS[args.name]
    with tempfile.TemporaryDirectory(prefix="fight", dir=WORK) as folder:
        run, name = os.path.join(folder, "run"), os.path.basename(MOD)
        shutil.copytree(os.path.join(FILES, "fight"), run)
        shutil.copytree(os.path.join(MADE, "retail"), os.path.join(run, "retail"))
        shutil.copytree(MOD, os.path.join(run, "mods", name),
                        ignore=shutil.ignore_patterns("field", "events", "text", "names", "islands.lua"))
        shutil.copy(os.path.join(MOD, "files", "beff", "d240630000.mlk"),
                    os.path.join(run, "mods", "aaa_standins", "files", "bchara", "crew.mlk"))
        about = os.path.join(run, "mods", name, "mod.txt")
        with open(about, encoding="utf-8") as f:
            lines = [line for line in f if not line.startswith("starts")]
        with open(about, "w", encoding="utf-8") as f:
            f.writelines(lines)
        with open(os.path.join(run, "mods", "load_order.txt"), "w", encoding="utf-8") as f:
            f.write(f"aaa_standins\n{name}\n")
        last = args.frames
        options = {"mode": "fight", "disc": os.path.join(FILES, "empty.gcm"), "scripts": run,
                   "files": os.path.join(run, "loose"), "events": os.path.join(MADE, "epevent.evp"), "out": args.out,
                   "flag": flag, "foes": foes, "width": 640, "height": 448, "rest": 8, "tags": 1, "frames": last,
                   "do": args.do, "shots": args.shots or f"{last}", **args.more}
        return end(args, play(options, args.out + ".log", args.limit, args.gdb))


def command_sheet(args):
    from PIL import Image, ImageDraw
    pictures = []
    for path in args.pictures:
        with Image.open(path) as image:
            picture = image.convert("RGB")
        picture = picture.resize((args.width, picture.height * args.width // picture.width), Image.LANCZOS)
        label, pen = os.path.basename(path).removesuffix(".png"), ImageDraw.Draw(picture)
        pen.rectangle((0, 0, 7 * len(label) + 6, 13), fill=(0, 0, 0))
        pen.text((3, 1), label, fill=(255, 255, 0))
        pictures.append(picture)
    rows, high = -(-len(pictures) // args.columns), max(p.height for p in pictures) + 4
    sheet = Image.new("RGB", (args.columns * (args.width + 4) - 4, rows * high - 4), (60, 60, 60))
    for k, picture in enumerate(pictures):
        sheet.paste(picture, (k % args.columns * (args.width + 4), k // args.columns * high))
    sheet.save(args.out)
    print(args.out, sheet.size)


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = p.add_subparsers(dest="command", required=True)
    s = sub.add_parser("build", help="link the program and make its files")
    s.add_argument("--build", default=os.path.join(ROOT, "build", "linux-x64-release"))
    s.set_defaults(func=command_build)
    for name, func, frames in (("room", command_room, 90), ("sky", command_sky, 120), ("fight", command_fight, 700)):
        s = sub.add_parser(name)
        if name == "room":
            s.add_argument("letter")
        elif name == "sky":
            s.add_argument("--at", type=float, nargs=4, metavar=("X", "HEIGHT", "Z", "HEADING"))
            s.add_argument("--battle", action="store_true", help="come back as after a battle beside the island")
        else:
            s.add_argument("name", choices=FIGHTS)
            s.add_argument("--do", default="4:turn:0:0", help="slot:what:value:target,... in turn")
            s.add_argument("--shots", help="the frames to take pictures of: 40,60 or 40-600/20")
        s.add_argument("-o", "--out", default=os.path.join(WORK, "out", name))
        s.add_argument("-n", "--frames", type=int, default=frames)
        s.add_argument("--limit", type=int, default=100, help="seconds until it is stopped")
        s.add_argument("--gdb", action="store_true", help="a backtrace when it crashes")
        s.add_argument("more", nargs="*", metavar="KEY=VALUE", help="options of the program itself")
        s.set_defaults(func=func)
    s = sub.add_parser("sheet", help="pictures side by side, each with its name")
    s.add_argument("out")
    s.add_argument("columns", type=int)
    s.add_argument("width", type=int)
    s.add_argument("pictures", nargs="+")
    s.set_defaults(func=command_sheet)
    args = p.parse_args()
    if hasattr(args, "more"):
        if any("=" not in m for m in args.more):
            p.error("an option of the program is KEY=VALUE")
        args.more = dict(m.split("=", 1) for m in args.more)
        args.out = os.path.abspath(args.out.removesuffix(".png"))
        os.makedirs(os.path.dirname(args.out), exist_ok=True)
    return args.func(args)


if __name__ == "__main__":
    sys.exit(main())
