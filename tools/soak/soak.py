#!/usr/bin/env python3
"""Soak tests with random battles.

    soak.py zones  --session 30 [--build BIN] [--frames N]
        Replays the session with the zone and mode words watched and lists the
        stretches where the map has an encounter zone, for picking start frames.
    soak.py run    --session 30 --start F [--length N] [--mode roam|sail] [--guard]
                   [--name NAME] [--build BIN] [--out DIR]
        Replays the session to F, closes any menu, then roams (or sails) for N frames
        with random battles on, capturing every 300 frames. Runs through run.py.
        Both take --extra-args '...' for the game (--scripts DIR --check-scripts).
    soak.py report DIR...
        Counts the battles each soak met after its start, and flags one that never
        ended, a FATAL line, or a run that stopped early.

The session's recordings come from the play folder (SKIES_PLAY, default
~/projects/skies-play): padN.txt, cheatN.txt and the card as the session started
(cardN). Runs go to build/soak/<name> unless --out says otherwise.
"""
import argparse
import os
import re
import shlex
import shutil
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
PLAY = Path(os.environ.get("SKIES_PLAY", Path.home() / "projects/skies-play"))
DISC = Path(os.environ.get("SKIES_DISC", Path.home() / "projects/skiesrebuilt-direct/Skies of Arcadia Legends (USA).rvz"))
FONT = Path.home() / "projects/skies-eternal/font_western.bin"
WATCHES = """
0+ 32 0x803475CC ?    # main mode: 6 in the field, 7 in battle
0+ 32 0x80311AC4 ?    # route; 99 (0x63) is the world map
0+ 32 0x8034740C ?    # encounter zone in byte +2 (the ground probe's)
0+ 32 0x80346CD4 ?    # the world map's zone (lbl_80346CD4: the altitude grid's)
"""
WATCH = re.compile(r"frame (\d+): watch 32-bit 0x([0-9A-F]{8}) = 0x([0-9A-Fa-f]+)")


def default_build():
    builds = [p for p in ROOT.glob("build/*/skies-eternal") if p.is_file()]
    if not builds:
        sys.exit("soak.py: no build/*/skies-eternal; pass --build")
    return max(builds, key=lambda p: p.stat().st_mtime)


def prepare(args, out):
    out.mkdir(parents=True, exist_ok=True)
    cheat = out / "cheat.txt"
    cheat.write_text((PLAY / f"cheat{args.session}.txt").read_text() + WATCHES)
    card = out / "card"
    shutil.rmtree(card, ignore_errors=True)
    shutil.copytree(PLAY / f"card{args.session}", card)
    return cheat, card  # --card-dir takes the folder that holds USA/


def launch(args, out, extra, frames):
    cheat, card = prepare(args, out)
    build = Path(args.build).resolve() if args.build else default_build()
    cmd = [sys.executable, str(ROOT / "tools/run/run.py"), "--build", str(build),
           "--name", f"soak_{out.name}", "--timeout", "9000", "--log", str(out / "run.log"),
           "--", "--disc", str(DISC), "--font", str(FONT), "--fast", "--save-anywhere",
           "--no-encounters", "--replay-pad", str(PLAY / f"pad{args.session}.txt"),
           "--cheat", str(cheat), "--card-dir", str(card), "--frames", str(frames)] + extra
    cmd += shlex.split(args.extra_args or "")
    print(" ".join(cmd))
    return subprocess.call(cmd)


def watches(log):
    for line in open(log, errors="replace"):
        m = WATCH.search(line)
        if m:
            yield int(m[1]), m[2], int(m[3], 16)


def cmd_zones(args):
    out = Path(args.out or ROOT / f"build/soak/zones{args.session}")
    launch(args, out, ["--easy-battles"], args.frames)  # as the session was played
    # On the world map the scheduler reads the ambience task's zone (lbl_80346CD4), which
    # is 0 high above and deep below the clouds, not the probe's byte: list that one there.
    route, probe, world, zone, since, where = None, 0, 0, 0, 0, None
    for frame, addr, value in watches(out / "run.log"):
        if addr == "80311AC4":
            route = value
        elif addr == "8034740C":
            probe = (value >> 16) & 0xFF
        elif addr == "80346CD4":
            world = value
        else:
            continue
        z = world if route == 0x63 else probe
        if (z, route) != (zone, where):
            if zone:
                print(f"{since:>7}-{frame:<7} route {where:#x} zone {zone}")
            zone, since, where = z, frame, route


def cmd_run(args):
    out = Path(args.out or ROOT / f"build/soak/{args.name or f's{args.session}_{args.start}'}")
    # The autopilot reads `roam N guard`: the count comes before the word.
    step = f"{args.mode} {args.length}" + (" guard" if args.guard else "")
    script = out / "soak.ap"
    out.mkdir(parents=True, exist_ok=True)
    # A menu or save screen open at the start traps roam, which presses A when it
    # has no control: close it first.
    script.write_text(f"at {args.start}\n" + "press B 4\nwait 30\n" * 3 + f"{step}\n")
    (out / "start").write_text(str(args.start))
    caps = ",".join(str(f) for f in range(args.start, args.start + args.length, 300))
    extra = ["--encounters-from", str(args.start), "--autopilot", str(script),
             "--capture", caps, "--capture-dir", str(out / "captures")]
    # The session was played with --easy-battles, so the replay keeps it until the
    # start. Then --guard keeps only the party alive (main.c takes --easy-battles
    # over --invincible, so the two never go together).
    extra += ["--invincible-from", str(args.start)] if args.guard else ["--easy-battles"]
    sys.exit(launch(args, out, extra, args.start + args.length + 200))


def cmd_report(args):
    bad = 0
    for d in map(Path, args.dirs):
        log, start = d / "run.log", int((d / "start").read_text())
        mode, began, battles, open_since = None, None, 0, None
        for frame, addr, value in watches(log):
            if addr != "803475CC":
                continue
            if frame >= start and value == 7 and mode != 7:
                battles += 1
                open_since = frame
            elif value != 7:
                open_since = None
            mode = value
        text = open(log, errors="replace").read()
        fatal = len(re.findall(r"FATAL|AddressSanitizer", text))
        ran = re.search(r"ran (\d+) frames; stopping", text)
        notes = []
        if open_since is not None:
            notes.append(f"battle from {open_since} never ended")
        if fatal:
            notes.append(f"{fatal} FATAL/ASan lines")
        if not ran:
            notes.append("stopped before --frames")
        if not battles:
            notes.append("no battles: check the zone and the captures")
        bad += bool(notes)
        # --check-scripts logs its counts at the first and every tenth: the last of each.
        checked = {}
        for m in re.finditer(r"--check-scripts: (\d+) ([a-z' ,]+?), all as the disc's", text):
            checked[m[2]] = m[1]
        if checked:
            notes.append("checked (at least): " + ", ".join(f"{n} {what}" for what, n in checked.items()))
        print(f"{d.name}: {battles} battles from {start}; " + ("; ".join(notes) or "ok"))
    sys.exit(1 if bad else 0)


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = p.add_subparsers(dest="cmd", required=True)
    for name in ("zones", "run"):
        s = sub.add_parser(name)
        s.add_argument("--session", required=True)
        s.add_argument("--build")
        s.add_argument("--out")
        s.add_argument("--extra-args", help="arguments added to the game's (one string, split as a shell "
                       "does), such as '--scripts DIR --check-scripts'")
    sub.choices["zones"].add_argument("--frames", type=int, required=True)
    r = sub.choices["run"]
    r.add_argument("--start", type=int, required=True)
    r.add_argument("--length", type=int, default=20000)
    r.add_argument("--mode", choices=("roam", "sail"), default="roam")
    r.add_argument("--guard", action="store_true")
    r.add_argument("--name")
    rep = sub.add_parser("report")
    rep.add_argument("dirs", nargs="+")
    args = p.parse_args()
    {"zones": cmd_zones, "run": cmd_run, "report": cmd_report}[args.cmd](args)


if __name__ == "__main__":
    main()
