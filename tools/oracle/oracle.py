#!/usr/bin/env python3
"""Compare the port's output with the game running in Dolphin (decision 0011).

Dolphin is the oracle: it runs the retail game from the same disc. This tool drives a
Dolphin build that has the local automation service (the `dolphin-ai` fork; see its
docs/DolphinAutomation.md). `launch` starts it with the debugger enabled so
breakpoints fire, as:

    Dolphin -d -b -e <disc> -u <private user dir> \\
            -C Main.General.AutomationEnabled=true \\
            -C Main.General.AutomationSocket=<socket> \\
            -C Main.Interface.ConfirmStop=False

A private user dir does not inherit the user's settings, so the stop confirmation
must be turned off there; otherwise quitting leaves Dolphin waiting on a dialog and
the process survives a plain kill. `launch` records the PID in the user dir, stops
the instance an earlier run left in the same dir first, and `stop` ends it (SIGTERM,
then SIGKILL after a few seconds). Neither touches a Dolphin started with another
user dir, such as the owner's own.

Commands:

  launch      start Dolphin on the disc with automation on; with --foreground, stay
              attached and stop it when this process exits or is signalled
  stop        stop the Dolphin `launch` started with the same --user dir

  frames      save Dolphin's presented frames every N frames (PNG)
  calls       break on a retail function and log its r3, the 4 bytes at a pointer
              register and the caller, once per distinct combination
  breakcheck  break on a function and count the stops Dolphin lets go by unseen, from
              its own hit counter
  press       replay a --press route (tools/routes) on controller 1, at Dolphin's
              presented frames, then wait to a given frame
  replay      play a --record-pad file on controller 1 at its presented frames, with
              its exact stick and trigger values (the fork's set_gc_pad_script), and
              capture frames; run it straight after `launch`, before the first change.
              --seeds gives Dolphin the port's random seeds where the game reseeds
              from the OS tick, so random encounters and battles play out alike
  memory      read retail memory (hex)
  write       write retail memory (hex bytes, big-endian as the console stores them);
              the Dolphin side of a --cheat entry (docs/cheats.md)
  sheet       lay out captured frames, the port's and Dolphin's, as a contact sheet
  textures    compare the port's texture dumps (--dump-textures) with Dolphin's
              (GFX.ini DumpTextures); both use Dolphin's names, so equal names mean
              equal source bytes and the decoded pixels must match

Everything this writes is derived from the user's disc. Keep it under build/ or
another ignored directory; never commit it.
"""

from __future__ import annotations

import argparse
import base64
import configparser
import json
import os
import re
import signal
import socket
import subprocess
import sys
import time
from pathlib import Path

DEFAULT_SOCKET = "/tmp/dolphin-auto.sock"
SEED_SLACK = 300  # port frames: how far a srand may land from the port's to take its seed
SLOW_CALLS = float(os.environ.get("ORACLE_SLOW_CALLS", "0"))  # seconds: log calls slower than this


class Dolphin:
    """A line-delimited JSON client for Dolphin's automation socket."""

    REPLY_TIMEOUT = 120  # seconds; longer than any call's own timeout_ms

    def __init__(self, path: str):
        self.path = path
        self.next_id = 0
        self.connect()

    def connect(self) -> None:
        self.sock = socket.socket(socket.AF_UNIX)
        self.sock.settimeout(self.REPLY_TIMEOUT)
        self.sock.connect(self.path)
        self.buffer = b""

    def readline(self, deadline: float) -> bytes:
        """One line, or TimeoutError at the deadline even while bytes trickle in."""
        while b"\n" not in self.buffer:
            left = deadline - time.monotonic()
            if left <= 0:
                raise TimeoutError(f"{len(self.buffer)} bytes without a newline: {self.buffer[:200]!r}")
            self.sock.settimeout(left)
            chunk = self.sock.recv(1 << 20)
            if not chunk:
                raise OSError("Dolphin closed the socket")
            self.buffer += chunk
        line, _, self.buffer = self.buffer.partition(b"\n")
        return line

    def call(self, method: str, **params):
        for attempt in range(3):
            self.next_id += 1
            request = {"id": self.next_id, "method": method, "params": params}
            try:
                self.sock.settimeout(self.REPLY_TIMEOUT)
                self.sock.sendall((json.dumps(request) + "\n").encode())
                deadline = time.monotonic() + self.REPLY_TIMEOUT
                while True:
                    message = json.loads(self.readline(deadline))
                    if message.get("id") != self.next_id and time.monotonic() > deadline:
                        # Events keep coming (pause, resume) but never this call's reply.
                        raise TimeoutError(f"only other messages, the last {str(message)[:300]}")
                    if message.get("id") == self.next_id:
                        if SLOW_CALLS and time.monotonic() - deadline + self.REPLY_TIMEOUT > SLOW_CALLS:
                            print(f"slow call {method} {params}: {time.monotonic() - deadline + self.REPLY_TIMEOUT:.1f}s "
                                  f"{'ok' if message['ok'] else message['error']}", file=sys.stderr, flush=True)
                        if not message["ok"]:
                            raise RuntimeError(f"{method}: {message['error']}")
                        return message["result"]
            except (TimeoutError, OSError, ValueError) as error:
                # Dolphin sometimes never answers a call (a session replay sat on one
                # for hours in the Tenkou Spellship fight while the game ran on):
                # reconnect and ask again.
                print(f"{method}: no reply ({error!r}); reconnecting", file=sys.stderr, flush=True)
                try:
                    self.sock.close()
                except OSError:
                    pass
                time.sleep(1)
                self.connect()
        raise RuntimeError(f"{method}: Dolphin did not answer after reconnecting")

    def framebuffer_png(self, path: Path) -> dict:
        result = self.call("capture_framebuffer", format="png")
        if result.get("transport") == "artifact":
            artifact = result["artifact"]
            data = b""
            while len(data) < artifact["byte_length"]:
                chunk = self.call("read_artifact", artifact_id=artifact["artifact_id"], offset=len(data),
                                  size=262144)
                data += base64.b64decode(chunk["data_base64"])
        else:
            data = base64.b64decode(result["data_base64"])
        path.write_bytes(data)
        return result

    def pause_and_wait(self) -> None:
        """pause only asks the CPU thread to stop; memory and captures need it stopped."""
        for _ in range(200):
            if self.call("get_status")["state"] == "paused":
                return
            try:
                self.call("pause")
            except RuntimeError:
                pass
            time.sleep(0.01)
        raise RuntimeError("Dolphin did not pause")

    def resume_if_paused(self) -> None:
        if self.call("get_status")["state"] == "paused":
            self.call("resume")


SEED = 0x803469A8          # the C library's rand() seed, lbl_803469A8
SRAND = 0x8025ECBC         # srand (fn_8025ECBC): stw r3, seed; blr
RAND_STATE = 0x803469A8    # rand's LCG state (lbl_803469A8)
DVD_READ = 0x8023AB88      # DVDReadAsyncPrio (fn_8023AB88): r3 DVDFileInfo, r5 length, r6 offset

DEFAULT_DOLPHIN = Path.home() / "projects/dolphin-ai/build-app/Binaries/Dolphin.app/Contents/MacOS/Dolphin"
PID_FILE = "oracle.pid"


def process_command(pid: int) -> str:
    result = subprocess.run(["ps", "-o", "command=", "-p", str(pid)], capture_output=True, text=True)
    return result.stdout.strip()


def running(pid: int) -> bool:
    # A Dolphin this process started stays a zombie until it is waited for; that counts as gone.
    result = subprocess.run(["ps", "-o", "stat=", "-p", str(pid)], capture_output=True, text=True)
    state = result.stdout.strip()
    return bool(state) and not state.startswith("Z")


def stop_instance(user: Path, grace: float = 5.0) -> bool:
    """Stop the Dolphin whose PID `launch` recorded in `user`, if it still runs there."""
    pid_file = user / PID_FILE
    if not pid_file.exists():
        return False
    pid = int(pid_file.read_text().split()[0])
    pid_file.unlink()
    # The PID may have been reused since: only signal a Dolphin running on this user dir.
    command = process_command(pid)
    if "Dolphin" not in command or str(user) not in command:
        return False
    os.kill(pid, signal.SIGTERM)
    deadline = time.monotonic() + grace
    while time.monotonic() < deadline:
        if not running(pid):
            return True
        time.sleep(0.2)
    os.kill(pid, signal.SIGKILL)
    return True


def disable_confirm_stop(user: Path) -> None:
    """Also set ConfirmStop in the user dir's Dolphin.ini, for runs not started by `launch`."""
    ini = user / "Config" / "Dolphin.ini"
    ini.parent.mkdir(parents=True, exist_ok=True)
    config = configparser.ConfigParser(interpolation=None, strict=False)
    config.optionxform = str
    if ini.exists():
        config.read(ini)
    if not config.has_section("Interface"):
        config.add_section("Interface")
    config.set("Interface", "ConfirmStop", "False")
    with ini.open("w") as f:
        config.write(f, space_around_delimiters=True)


def cmd_launch(args) -> int:
    user = args.user.resolve()
    if len(args.socket.encode()) >= 104:
        print(f"socket path is {len(args.socket.encode())} bytes; macOS allows 103", file=sys.stderr)
        return 2
    if stop_instance(user):
        print("stopped the Dolphin an earlier run left in this user dir")
    disable_confirm_stop(user)
    if os.path.exists(args.socket):
        os.unlink(args.socket)
    command = [str(args.dolphin), "-u", str(user), "-b", "-e", str(args.disc),
               "-C", "Main.General.AutomationEnabled=true",
               "-C", f"Main.General.AutomationSocket={args.socket}",
               "-C", "Main.Interface.ConfirmStop=False"]
    if not args.audio:
        # Muted, so a run never plays over Endymion's port playthrough.
        command += ["-C", "Main.DSP.Volume=0"]
    if not args.no_debugger:
        command.insert(1, "-d")
    for setting in args.config:
        command += ["-C", setting]
    process = subprocess.Popen(command, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL,
                               start_new_session=True)
    (user / PID_FILE).write_text(f"{process.pid}\n")
    deadline = time.monotonic() + args.timeout
    while not os.path.exists(args.socket):
        if process.poll() is not None or time.monotonic() > deadline:
            print("Dolphin did not open the automation socket", file=sys.stderr)
            stop_instance(user)
            return 1
        time.sleep(0.5)
    print(f"Dolphin {process.pid} on {args.socket}", flush=True)
    if not args.foreground:
        return 0

    def finish(*_):
        stop_instance(user)
        sys.exit(0)

    for sig in (signal.SIGTERM, signal.SIGINT, signal.SIGHUP):
        signal.signal(sig, finish)
    try:
        process.wait()
    finally:
        stop_instance(user)
    return 0


def cmd_stop(args) -> int:
    stopped = stop_instance(args.user.resolve())
    print("stopped" if stopped else "no Dolphin recorded for this user dir")
    return 0


def cmd_frames(args) -> int:
    dolphin = Dolphin(args.socket)
    args.out.mkdir(parents=True, exist_ok=True)
    dolphin.resume_if_paused()
    for _ in range(args.count):
        frame = dolphin.call("get_status")["frame_count"]
        result = dolphin.framebuffer_png(args.out / f"frame_{frame}.png")
        print(f"frame {frame}: {result['width']}x{result['height']}", flush=True)
        dolphin.call("wait_frames", frames=args.every)
    return 0


def cmd_calls(args) -> int:
    dolphin = Dolphin(args.socket)
    address = int(args.address, 16)
    dolphin.call("set_breakpoint", address=address, break_on_hit=True, enabled=True)
    seen: dict[tuple, int] = {}
    try:
        dolphin.resume_if_paused()
        for _ in range(args.hits):
            stop = dolphin.call("wait_for_pause_or_break", timeout_ms=args.timeout * 1000)
            registers = dolphin.call("read_registers")
            gpr = [int(value, 16) for value in registers["gpr"]]
            pointer = gpr[args.pointer]
            data = dolphin.call("read_memory", address=pointer, size=4)["bytes_hex"] if pointer >= 0x80000000 else "-"
            key = (f"r3={gpr[3]:#x}", f"*r{args.pointer}={data}", f"lr={registers['lr']}")
            if key not in seen:
                print(stop["frame_count"], *key, flush=True)
            seen[key] = seen.get(key, 0) + 1
            dolphin.call("resume")
    finally:
        dolphin.call("remove_breakpoint", address=address)
        dolphin.resume_if_paused()
    for key, count in seen.items():
        print(count, *key)
    return 0


def cmd_breakcheck(args) -> int:
    """Counts breakpoint stops Dolphin lets go by unseen. Sets a breakpoint and handles its
    stops the way replay --rng-break does (registers and memory at each stop, then resume and
    poll status until Dolphin has left it; status polls and memory reads while the game runs),
    and compares each seen stop's hit count (Dolphin's own counter, last_pause.match.num_hits)
    with the last one: a step of more than one is a stop that never reached the harness
    (the development notes)."""
    dolphin = Dolphin(args.socket)
    address = int(args.address, 16)

    def key(status):
        if "pause_generation" in status:
            return status["pause_generation"]
        pause = status.get("last_pause", {})
        return (pause.get("emulation_frame_count"), pause.get("pc"), pause.get("match", {}).get("num_hits"))

    def resume(status):
        if args.generations and "pause_generation" in status:
            return dolphin.call("resume", pause_generation=status["pause_generation"]).get("resumed", True)
        dolphin.call("resume")
        return True

    dolphin.pause_and_wait()
    dolphin.call("set_breakpoint", address=address, break_on_hit=True, enabled=True)
    status = dolphin.call("get_status")
    handled = key(status)
    first_frame = status["frame_count"]
    seen = unseen = gaps = polls = 0
    last_hits = read_frame = None
    started = time.monotonic()
    try:
        resume(status)
        while seen < args.stops and time.monotonic() - started < args.seconds:
            status = dolphin.call("get_status")
            polls += 1
            pause = status.get("last_pause", {})
            if status["state"] != "paused":
                if args.reads and status["frame_count"] != read_frame:
                    # as replay --sync does, once a frame (read_memory needs the game paused):
                    # an explicit pause and a read, then back to the loop, which resumes the
                    # pause, or handles the stop it landed on
                    read_frame = status["frame_count"]
                    dolphin.call("pause")
                    try:
                        dolphin.call("read_memory", address=RAND_STATE, size=4)
                    except RuntimeError:
                        pass  # not stopped yet
                continue
            if key(status) == handled or pause.get("reason") != "breakpoint" or int(str(pause.get("pc", "0")), 16) != address:
                # a pause the harness takes for one it has handled (or not a breakpoint's):
                # the replay resumes it, as here
                resume(status)
                continue
            handled = key(status)
            hits = pause.get("match", {}).get("num_hits")
            dolphin.call("read_registers")
            dolphin.call("read_memory", address=RAND_STATE, size=4)
            seen += 1
            if last_hits is not None and hits is not None and hits != last_hits + 1:
                gaps += 1
                unseen += hits - last_hits - 1
                print(f"frame {status['frame_count']}: hit {hits} after {last_hits}: "
                      f"{hits - last_hits - 1} stop(s) not seen", flush=True)
            last_hits = hits
            if not resume(status):
                continue  # a newer stop is waiting
            for _ in range(100):  # resume_stop: wait until Dolphin has left the stop
                after = dolphin.call("get_status")
                polls += 1
                if after["state"] != "paused" or key(after) != handled:
                    break
                time.sleep(0.002)
    finally:
        dolphin.pause_and_wait()
        # Dolphin's own count of every hit since the breakpoint was set, seen or not (gaps
        # between seen stops miss those after the last one)
        total = next((b.get("num_hits") for b in dolphin.call("list_breakpoints")["breakpoints"]
                      if int(str(b.get("address", "0")), 16) == address), None)
        dolphin.call("remove_breakpoint", address=address)
        final = dolphin.call("get_status")
        dolphin.call("resume")
    frames = final["frame_count"] - first_frame
    # the pause that ends the run may itself have landed on a hit, never handled
    missed = max(total - seen - 1, 0) if total is not None else unseen
    print(f"{seen} stops seen over {frames} frames ({time.monotonic() - started:.0f} s, {polls} status polls); "
          f"{unseen} not seen in {gaps} gaps; Dolphin counted {total} hits in all, {missed} not seen"
          f"{'; pause_generation: yes' if 'pause_generation' in final else '; pause_generation: no (older build)'}")
    return 1 if unseen or missed else 0


def cmd_memory(args) -> int:
    dolphin = Dolphin(args.socket)
    paused = dolphin.call("get_status")["state"] == "paused"
    if not paused:
        dolphin.call("pause")
    try:
        print(dolphin.call("read_memory", address=int(args.address, 16), size=args.size)["bytes_hex"])
    finally:
        if not paused:
            dolphin.call("resume")
    return 0


def cmd_write(args) -> int:
    dolphin = Dolphin(args.socket)
    data = args.bytes.replace(" ", "")
    bytes.fromhex(data)  # reject malformed input before touching Dolphin
    paused = dolphin.call("get_status")["state"] == "paused"
    if not paused:
        dolphin.call("pause")
    try:
        match = re.fullmatch(r"\[(?:0x)?([0-9A-Fa-f]+)\](?:\+(?:0x)?([0-9A-Fa-f]+))?", args.address)
        if match:  # [POINTER]+OFFSET, as in a --cheat file: follow the pointer now
            pointer = int(dolphin.call("read_memory", address=int(match[1], 16), size=4)["bytes_hex"], 16)
            if pointer == 0:
                raise SystemExit(f"the pointer at 0x{match[1]} is NULL")
            address = pointer + int(match[2] or "0", 16)
        else:
            address = int(args.address, 16)
        dolphin.call("write_memory", address=address, bytes_hex=data)
        status = dolphin.call("get_status")
        print(f"frame {status['frame_count']}: wrote {data} at {address:#010x}")
    finally:
        if not paused:
            dolphin.call("resume")
    return 0


def cmd_press(args) -> int:
    """Holds each entry's buttons from its frame for its hold (default 4 frames), as
    the port's --press does (src/sdk/pad.c), then waits to --until."""
    dolphin = Dolphin(args.socket)
    entries = []
    for entry in args.route.read_text().replace("\n", ",").split(","):
        if entry.strip():
            parts = entry.strip().split(":")
            entries.append((int(parts[0]) + args.offset, parts[1].split("+"), int(parts[2]) if len(parts) > 2 else 4))
    dolphin.resume_if_paused()
    for frame, buttons, hold in sorted(entries):
        now = dolphin.call("get_status")["frame_count"]
        if frame > now:
            dolphin.call("wait_frames", frames=frame - now, timeout_ms=600000)
        dolphin.call("hold_gc_buttons", port=0, buttons=buttons, frames=hold)
    now = dolphin.call("get_status")["frame_count"]
    if args.until is not None and args.until > now:
        dolphin.call("wait_frames", frames=args.until - now, timeout_ms=3600000)
    print(f"frame {dolphin.call('get_status')['frame_count']}: replayed {len(entries)} presses")
    return 0


def frame_number(path: Path) -> int:
    match = re.search(r"(\d+)", path.stem)
    return int(match.group(1)) if match else 0


def cmd_sheet(args) -> int:
    from PIL import Image, ImageDraw

    rows = []
    for directory in args.dirs:
        rows.append(sorted(Path(directory).glob("*.png"), key=frame_number)[: args.columns])
    width, height = 320, 240
    sheet = Image.new("RGB", (width * args.columns, height * len(rows)))
    for y, row in enumerate(rows):
        for x, path in enumerate(row):
            image = Image.open(path).convert("RGB").resize((width, height))
            ImageDraw.Draw(image).text((4, 4), f"{Path(args.dirs[y]).name} {frame_number(path)}", fill=(255, 255, 0))
            sheet.paste(image, (x * width, y * height))
    sheet.save(args.out)
    print(args.out)
    return 0


def texture_key(name: str) -> str:
    return re.sub(r"_mip0$", "", Path(name).stem).replace("_m_", "_")


def cmd_textures(args) -> int:
    import numpy as np
    from PIL import Image

    dolphin = {texture_key(p.name): p for p in Path(args.dolphin).iterdir()
               if "_mip" not in p.name or p.stem.endswith("_mip0")}
    port = {texture_key(p.name): p for p in Path(args.port).iterdir()}
    common = sorted(set(dolphin) & set(port))
    print(f"port {len(port)}, Dolphin {len(dolphin)}, same source bytes {len(common)}")
    for key in sorted(set(port) - set(dolphin)):
        print(f"only the port: {key} (its source bytes differ from anything Dolphin decoded)")
    differ = 0
    for key in common:
        a = np.asarray(Image.open(port[key]).convert("RGBA"), dtype=int)
        b = np.asarray(Image.open(dolphin[key]).convert("RGBA"), dtype=int)
        if a.shape != b.shape:
            print(f"{key}: size {a.shape} against {b.shape}")
            differ += 1
            continue
        worst = np.abs(a - b).max(axis=(0, 1))
        if worst.max() > args.tolerance:
            print(f"{key}: largest RGBA difference {worst.tolist()}")
            differ += 1
    print(f"{differ} decoded differently")
    return 1 if differ else 0


# The cheats menu (src/features/cheats/cheat_menu.cpp, decision 0020) as the port runs it on a
# recording: L + R + Start opens and closes it, the D-pad or the stick past 48 moves, A
# toggles a line, B closes. While it has the controller the game reads controller 1
# released, and after it closes the game gets it back once every button is let go.
PAD_LEFT, PAD_RIGHT, PAD_DOWN, PAD_UP = 0x0001, 0x0002, 0x0004, 0x0008
PAD_TRIGGER_R, PAD_TRIGGER_L, PAD_A, PAD_B, PAD_START = 0x0020, 0x0040, 0x0100, 0x0200, 0x1000
MENU_COMBO = PAD_TRIGGER_L | PAD_TRIGGER_R | PAD_START
MENU_STICK_STEP = 48
ENCOUNTER_FLAGS = 0x80310BBC   # lbl_80310B3C + 0x80; bit 2 stops fn_800C1C24
ENCOUNTER_OFF_BIT = 2
ROUTE = 0x80311AC4             # lbl_80311AC0 + 4; 99 is the world map
WORLD_MAP_ROUTE = 99
SHIP_ROUTES = range(500, 532)  # the ship battles' routes (500 the first, 531 Bluheim)
A_BUTTON = 0x0100
MASH_LATE_AFTER = 30           # frames a route change is late before --mash-late presses A


def cheat_menu(entries, no_encounters: bool, quit_line: bool = False, options_line: bool = False):
    """Runs the cheats menu over a recording's entries ([frame, buttons, stick x, stick
    y, ...], one per change). Returns the entries the game sees, with controller 1
    released while the menu has it, and the encounter toggles as (frame, on foot, world
    map); the first is the starting state when --no-encounters set one, else None until
    a toggle is changed (the port leaves the bit alone until then). quit_line says the
    recording has "# cheats-menu quit": the menu's last line was Quit game; options_line the
    same of "# cheats-menu options", the line above it, whose changes Dolphin has no use for."""
    state = {"open": False, "draining": False, "combo_was_held": False, "previous": 0, "selected": 0,
             "confirming": False, "confirm_quit": False}
    lines = ["on foot", "world map"] + ["options"] * options_line + ["quit"] * quit_line
    encounters = [not no_encounters, not no_encounters]
    toggles = [(0, encounters[0], encounters[1])] if no_encounters else []

    def step(entry) -> bool:
        buttons = entry[1]
        if entry[3] > MENU_STICK_STEP:
            buttons |= PAD_UP
        elif entry[3] < -MENU_STICK_STEP:
            buttons |= PAD_DOWN
        pressed = buttons & ~state["previous"]
        state["previous"] = buttons
        held = (entry[1] & MENU_COMBO) == MENU_COMBO
        if held and not state["combo_was_held"]:
            state["combo_was_held"] = True
            state["open"] = not state["open"]
            state["draining"] = not state["open"]
            state["confirming"] = False
            return True
        state["combo_was_held"] = held
        if not state["open"]:
            if state["draining"] and buttons == 0:
                state["draining"] = False
            return state["draining"]
        if state["confirming"]:
            if pressed & PAD_B:
                state["confirming"] = False
            elif pressed & (PAD_UP | PAD_DOWN):
                state["confirm_quit"] = not state["confirm_quit"]
            elif pressed & PAD_A:
                state["confirming"] = False  # on Quit game the port's recording ends here
        elif pressed & PAD_B:
            state["open"] = False
            state["draining"] = True
        elif pressed & PAD_UP:
            state["selected"] = (state["selected"] - 1) % len(lines)
        elif pressed & PAD_DOWN:
            state["selected"] = (state["selected"] + 1) % len(lines)
        elif pressed & PAD_A and lines[state["selected"]] == "quit":
            state["confirming"], state["confirm_quit"] = True, False
        elif pressed & PAD_A and lines[state["selected"]] == "options":
            state["open"] = False
            state["draining"] = True
        elif pressed & PAD_A:
            encounters[state["selected"]] = not encounters[state["selected"]]
            toggles.append((entry[0], encounters[0], encounters[1]))
        return True

    seen = []
    for entry in entries:
        seen.append([entry[0]] + [0] * 9 if step(entry) else list(entry))
    return seen, toggles


def dialogue_presses(entries, turns):
    """Adds a press of A for each page the port turned by itself ("# dialogue FRAME",
    --auto-dialogue): the console has only the button. Each lasts one tick (two frames) from
    its frame. An A the player held just then is let go for the tick before, since the game
    takes a press, not a hold."""
    def at(frame):  # what the recording holds at that frame
        held = [0] * 9
        for entry in entries:
            if entry[0] > frame:
                break
            held = list(entry[1:])
        return held

    forced = {}
    for turn in turns:
        for frame in (turn - 2, turn - 1):
            if at(frame)[0] & A_BUTTON:
                forced.setdefault(frame, False)
        forced[turn] = forced[turn + 1] = True
    frames = {entry[0] for entry in entries} | set(forced) | {frame + 1 for frame in forced}
    seen = []
    for frame in sorted(frame for frame in frames if frame >= 0):
        held = at(frame)
        if frame in forced:
            held[0] = held[0] | A_BUTTON if forced[frame] else held[0] & ~A_BUTTON
        if not seen or seen[-1][1:] != held:
            seen.append([frame] + held)
    return seen


SYNC_WATCH = re.compile(r"frame (\d+): watch 32-bit 0x([0-9A-Fa-f]{8}) = 0x([0-9A-Fa-f]{8})")
SYNC_WINDOW = 90  # frames before an expected change that Dolphin is read every frame
SYNC_HOLD_LIMIT = 240  # frames a change may be late before the replay stops waiting for it
# A battle's end (the main mode back to the field) may be much later in Dolphin: under
# --cast the battle plays at its own pace, and the presses after it (the results screen)
# have to wait for it (2026-11-16: the deck battle at 12114 ended about 450 frames
# after the port's, and the results screen's presses landed in the battle).
SYNC_BATTLE_HOLD_LIMIT = 6000
SYNC_FADE_WINDOW = 60          # frames either side in which...
SYNC_FADE_CHANGES = 4          # ...this many changes of one word make it a fade, not a load
SYNC_MATCH_RANGE = 300         # port frames from where the replay is that a change may match
SYNC_BYTE_SLACK = 2            # a byte of a sync word may round this far apart in Dolphin
SYNC_FOG_AHEAD = 60            # port frames ahead of the replay a fog word's change may match


def close(a: int, b: int) -> bool:
    """Whether two words match to within SYNC_BYTE_SLACK in each byte."""
    return all(abs(((a >> shift) & 0xFF) - ((b >> shift) & 0xFF)) <= SYNC_BYTE_SLACK for shift in (0, 8, 16, 24))


class Sync:
    """Lines a port recording up with Dolphin across loads. The port's run logs the
    sync words (a --cheat file's `ADDRESS ?` watches) whenever they change; Dolphin
    reads the same words and, at each change that matches the port's next one, the
    recording's later presses move by the difference between the two frames. Until an
    expected change shows up in Dolphin, the presses after it are held back."""

    def __init__(self, log: Path):
        self.events = []  # (port frame, address, value), in the port's order
        for line in log.read_text(errors="replace").splitlines():
            match = SYNC_WATCH.search(line)
            if match and int(match.group(1)) > 0:  # frame 0 logs the starting values
                self.events.append((int(match.group(1)), int(match.group(2), 16), int(match.group(3), 16)))
        # A flag (a word the port only ever sets to 0 or 1, as the card-work word) marks
        # each step of a save or a load however close together they come, and it must
        # match exactly: Dolphin's slower card makes the replay wait at each one.
        self.flags = {address for address in {event[1] for event in self.events}
                      if all(event[2] in (0, 1) for event in self.events if event[1] == address)}
        # A word that changes every few frames is fading (the fog colour through a
        # transition, which rounds differently in Dolphin), not marking a load: its
        # changes are left out, and the run's first one is kept.
        busy = set()
        for address in {event[1] for event in self.events} - self.flags:
            frames = [event[0] for event in self.events if event[1] == address]
            for i in range(len(frames)):
                near = [f for f in frames if abs(f - frames[i]) <= SYNC_FADE_WINDOW]
                if len(near) >= SYNC_FADE_CHANGES and frames[i] != min(near):
                    busy.add((frames[i], address))
        self.events = [event for event in self.events if (event[0], event[1]) not in busy]
        self.addresses = sorted({event[1] for event in self.events})
        # The main mode's changes from battle (7) back to the field (6): a battle's end. A
        # ship battle keeps the field's mode; its end is the route leaving the battle's.
        self.battle_ends = set()
        mode = route = None
        for k, (_, address, value) in enumerate(self.events):
            if address == MAIN_MODE:
                if mode == BATTLE_MODE and value == FIELD_MODE:
                    self.battle_ends.add(k)
                mode = value
            if address == ROUTE:
                if route in SHIP_ROUTES and value not in SHIP_ROUTES:
                    self.battle_ends.add(k)
                route = value
        self.next = 0
        self.mash_late = False  # --mash-late: a route change is waited for as long as a battle's end
        self.matched = set()
        self.segments = [(0, 0)]  # (port frame, shift): presses after the frame move by the shift
        self.values = None

    def shift_after(self, port_frame: int) -> int:
        shift = 0
        for frame, value in self.segments:
            if port_frame > frame:
                shift = value
        return shift

    def shift_now(self) -> int:
        return self.segments[-1][1]

    def holding_route(self, port_frame: int) -> bool:
        """Whether the replay is held at a change Dolphin has not made, with a route change or
        a battle's end among the port's changes from there to MASH_LATE_AFTER frames on (a
        load's fog words change a few frames before its route: session 25's 0x21 to the world
        map, fog at port frame 10,667, route at 10,676)."""
        if self.next >= len(self.events) or self.events[self.next][0] > port_frame + 1:
            return False
        return any(k in self.battle_ends or self.events[k][1] == ROUTE
                   for k in range(self.next, len(self.events))
                   if k not in self.matched and self.events[k][0] <= port_frame + 1 + MASH_LATE_AFTER)

    def expected(self):
        """Dolphin's frame for the next port change, at the current shift."""
        if self.next >= len(self.events):
            return None
        return self.events[self.next][0] + self.shift_now()

    def schedule(self, entries):
        return [[entry[0] + self.shift_after(entry[0])] + entry[1:] for entry in entries]

    def observe(self, frame: int, values: dict) -> bool:
        """Takes Dolphin's sync words at `frame`; returns whether the schedule moved."""
        moved = False
        if self.values is None:
            # Changes the port made before Dolphin's first read have passed already.
            self.values = values
            while self.next < len(self.events) and self.events[self.next][0] <= frame:
                self.matched.add(self.next)
                self.next += 1
            return False
        for address in self.addresses:
            value = values.get(address)
            if value is None or value == self.values.get(address):
                continue
            self.values[address] = value
            # The earliest unmatched port change of this word to this value, among the
            # next few changes of this word.
            # A change further off than SYNC_MATCH_RANGE is another one (a colour that
            # keeps changing on the world map comes back to the same values).
            now = frame - self.shift_now()
            candidates = [k for k in range(self.next, len(self.events))
                          if k not in self.matched and self.events[k][1] == address
                          and abs(self.events[k][0] - now) <= SYNC_MATCH_RANGE
                          and not self.fog_ahead(address, self.events[k][0] - now)][:4]
            if address == MAIN_MODE and value == FIELD_MODE:
                # A battle's end matches the port's next one however far off: a fight runs
                # its own length in each (session 37's deck fight ended 400 frames early
                # in Dolphin, and the replay then waited for it for ever).
                ends = [k for k in range(self.next, len(self.events))
                        if k in self.battle_ends and k not in self.matched][:1]
                candidates = [k for k in candidates if k not in ends] + ends
            for k in candidates:
                # The port logs a word as the host reads it: a word the loader swaps reads
                # as Dolphin's, but bytes kept in memory order (a byte record such as the
                # fog layer) read swapped. A colour partway through a fade can round a
                # step apart in Dolphin, so bytes may differ by SYNC_BYTE_SLACK.
                # A fog word that only goes from 0 to 1 counts as a flag, in either order too
                # (MS Mtn. Entrance, 2026-12-23: the replay waited there and missed the load).
                orders = (value, int.from_bytes(value.to_bytes(4, "big"), "little"))
                if (self.events[k][2] in orders if address in self.flags else
                        any(close(self.events[k][2], seen) for seen in orders)):
                    port_frame = self.events[k][0]
                    self.matched.add(k)
                    self.set_segment(port_frame, frame - port_frame)
                    print(f"frame {frame}: {address:08x} = {value:08x}, port frame {port_frame}, "
                          f"shift {frame - port_frame:+d}", flush=True)
                    moved = True
                    break
            else:
                print(f"frame {frame}: {address:08x} = {value:08x} has no match in the port's next changes",
                      flush=True)
        while self.next < len(self.events) and self.next in self.matched:
            self.next += 1
        expected = self.expected()
        if expected is not None and frame >= expected:
            port_frame, address, value = self.events[self.next]
            held = frame + 1 - port_frame - self.shift_after(port_frame - 1)
            # Under --mash-late a route change is waited for as long as a battle's end: the A
            # presses that bring it may take more than SYNC_HOLD_LIMIT (session 25's dialog
            # before the world map came 18 frames after the wait gave up on it).
            long_wait = self.next in self.battle_ends or (self.mash_late and self.holding_route(port_frame - 1))
            limit = SYNC_BATTLE_HOLD_LIMIT if long_wait else SYNC_HOLD_LIMIT
            if held > limit:
                # Dolphin never made this change: give up on it and go on at the old shift.
                print(f"frame {frame}: no {address:08x} = {value:08x} (port frame {port_frame}) after "
                      f"{limit} frames; skipped", flush=True)
                self.set_segment(port_frame, self.shift_after(port_frame - 1))
                self.matched.add(self.next)
                self.next += 1
            else:
                # The change is late in Dolphin: hold the presses after it back a frame.
                self.set_segment(port_frame, frame + 1 - port_frame)
            moved = True
        return moved

    def fog_ahead(self, address: int, ahead: int) -> bool:
        """Whether a change of `address` lies too far ahead of the replay to be the one Dolphin
        just made. The fog words drift through near values on the world map: session 35's
        colour came within SYNC_BYTE_SLACK of the port's values 108 to 227 frames later,
        each match moved the replay on, and the player was then 800 units from the port's,
        too far to be placed, and missed the next room (2026-11-17). The route, the main
        mode and the flags mark their moments exactly and may match anywhere in range."""
        return address not in self.flags and address not in (ROUTE, MAIN_MODE) and ahead > SYNC_FOG_AHEAD

    def set_segment(self, port_frame: int, shift: int) -> None:
        self.segments = [segment for segment in self.segments if segment[0] < port_frame]
        self.segments.append((port_frame, shift))


FATAL_PARAM = 0x80317278      # lbl_80317278, OSFatal's parameters; the message pointer at +8
PPC_HALT = (0x80231A20, 0x80231A34)  # PPCHalt, where fn_80234540 ends after drawing the message


def fatal_message(dolphin):
    """The game's OSFatal message when Dolphin's CPU sits in PPCHalt, else None."""
    dolphin.pause_and_wait()
    try:
        pc = int(dolphin.call("read_registers")["pc"], 16)
        if not PPC_HALT[0] <= pc < PPC_HALT[1]:
            return None
        pointer = int(dolphin.call("read_memory", address=FATAL_PARAM + 8, size=4)["bytes_hex"], 16)
        data = bytes.fromhex(dolphin.call("read_memory", address=pointer, size=256)["bytes_hex"])
        return data.split(b"\0")[0].decode("latin-1")
    except (RuntimeError, KeyError, ValueError):
        return None
    finally:
        dolphin.call("resume")


PLAYER = 0x80347450            # the player actor's address; position at +0x38 (floats)
FIELD_MODE = 6                 # lbl_803475CC in the field
BATTLE_MODE = 7                # lbl_803475CC in battle
MAIN_MODE = 0x803475CC
FOLLOW_PLACE_GAP = 0.3         # units off the port's position at which the follower places the player
FOLLOW_PLACE_LIMIT = 50.0      # units off beyond which it leaves him (another room, or lost)
RNG_STATE = 0x803469A8         # game_rand's state (lbl_803469A8, src/engine/platform/stdlib.c)


class PortPath:
    """A port run's --trace-pos file: the player's position at each change."""

    def __init__(self, path: Path):
        self.frames, self.points, self.headings = [], [], []
        for line in path.read_text().splitlines():
            fields = line.split()
            if len(fields) == 5:
                self.frames.append(int(fields[0]))
                self.points.append((float(fields[1]), float(fields[2]), float(fields[3])))
                self.headings.append(int(fields[4]))

    def at(self, frame: int):
        import bisect
        index = bisect.bisect_right(self.frames, frame) - 1
        return self.points[index] if index >= 0 else None

    def heading(self, frame: int) -> int:
        import bisect
        return self.headings[max(0, bisect.bisect_right(self.frames, frame) - 1)]


def load_cheats(path):
    """The writes of a port --cheat file (src/features/cheats/cheats.c), as
    (first, last, address, offset or None, bytes, operation): "=" writes the bytes, "|" sets
    those bits and "&~" clears them, keeping the rest. Watches (?) are left out. Contiguous single-byte writes over the
    same frames are merged into one write, so a party record's bytes cost one call."""
    entries = []
    for number, line in enumerate(path.read_text().splitlines(), 1):
        fields = line.split("#", 1)[0].split()
        if len(fields) < 4 or fields[3].startswith("?"):
            continue
        frames, size, address, value = fields[:4]
        if frames.endswith("+"):
            first, last = int(frames[:-1]), 1 << 62
        elif "-" in frames:
            first, last = (int(part) for part in frames.split("-"))
        else:
            first = last = int(frames)
        width = int(size) // 8
        operation = next((o for o in ("|", "&~") if value.startswith(o)), "=")
        value = value.removeprefix(operation)
        match = re.fullmatch(r"\[(?:0x)?([0-9A-Fa-f]+)\](?:\+(?:0x)?([0-9A-Fa-f]+))?", address)
        if match:
            base, offset = int(match.group(1), 16), int(match.group(2) or "0", 16)
        else:
            base, offset = int(address, 16), None
        data = (int(value, 16) & ((1 << (8 * width)) - 1)).to_bytes(width, "big")
        last_entry = entries[-1] if entries else None
        if (last_entry and operation == last_entry[5] == "=" and offset is None and last_entry[3] is None and last_entry[:2] == (first, last)
                and last_entry[2] + len(last_entry[4]) == base):
            entries[-1] = (first, last, last_entry[2], None, last_entry[4] + data, "=")
        else:
            entries.append((first, last, base, offset, data, operation))
    print(f"--cheat: {len(entries)} writes from {path}", flush=True)
    return entries


def cmd_replay(args) -> int:
    """Hands Dolphin the whole recording up front, so each change lands on its own
    frame however long the captures and --or writes take."""
    dolphin = Dolphin(args.socket)
    entries, page_turns = [], []
    quit_line = options_line = False
    for line in args.recording.read_text().splitlines():
        fields = line.split()
        quit_line = quit_line or line.startswith("# cheats-menu quit")
        options_line = options_line or line.startswith("# cheats-menu options")
        if line.startswith("# dialogue ") and len(fields) == 3:
            page_turns.append(int(fields[2]))
        if len(fields) == 10 and not line.startswith("#"):
            entries.append([int(fields[0]), int(fields[1], 16)] + [int(value) for value in fields[2:]])
    toggles = []
    if args.cheat_menu or args.no_encounters:
        entries, toggles = cheat_menu(entries, args.no_encounters, quit_line, options_line)
        if args.encounters_from is not None:
            # The port's --encounters-from: random battles come back at that frame.
            toggles = [t for t in toggles if t[0] < args.encounters_from] + [(args.encounters_from, True, True)]
        for frame, on_foot, world_map in toggles:
            print(f"frame {frame}: random battles on foot {'on' if on_foot else 'off'}, "
                  f"on the world map {'on' if world_map else 'off'}", flush=True)
    if page_turns:
        entries = dialogue_presses(entries, page_turns)
    first = dolphin.call("get_status")["frame_count"]
    if entries and first > entries[0][0]:
        print(f"warning: Dolphin is at frame {first}, past the recording's first change", file=sys.stderr)
    sync = Sync(args.sync) if args.sync else None
    if sync:
        sync.mash_late = getattr(args, "mash_late", False)
        print(f"sync: {len(sync.events)} port changes of {', '.join(f'{a:08x}' for a in sync.addresses)}",
              flush=True)
    if args.resume:
        # A checkpoint from --save-state: Dolphin's state, and the replay's own (the
        # sync's matched changes and shift, the next seed) beside it as JSON.
        saved = json.loads(Path(str(args.resume) + ".json").read_text())
        dolphin.call("load_state", path=str(args.resume), pause_immediately=True)
        if sync:
            sync.next, sync.values = saved["sync_next"], {int(k): v for k, v in saved["sync_values"].items()}
            sync.matched = set(saved["sync_matched"])
            sync.segments = [tuple(segment) for segment in saved["sync_segments"]]
        print(f"resumed {args.resume} at Dolphin frame {dolphin.call('get_status')['frame_count']}, "
              f"port frame {saved['port_frame']}", flush=True)
    dolphin.call("set_gc_pad_script", port=0, entries=sync.schedule(entries) if sync else entries)
    ors = []
    for item in args.or_bits:  # ADDRESS:BITS, the Dolphin side of a --cheat |VALUE entry
        address, bits = item.split(":")
        ors.append((int(address, 16), int(bits, 16)))
    holds = []
    for item in args.hold:  # ADDRESS:VALUE, the Dolphin side of a plain --cheat word (the gold)
        address, value = item.split(":")
        holds.append((int(address, 16), int(value, 16)))
    cheats = load_cheats(args.cheat) if args.cheat else []
    watches = []  # ADDRESS:SIZE or [POINTER]+OFFSET:SIZE, printed with the frame when the bytes change
    for item in args.watch:
        address, size = item.rsplit(":", 1)
        watches.append([address, int(size), None])
    if args.invincible_from is not None or args.sparring_from is not None or args.sturdy_from is not None:
        args.easy_battles = True
    periodic = bool(cheats) or bool(ors) or bool(holds) or bool(watches) or bool(toggles) or bool(sync) or args.easy_ships or args.easy_battles
    captures = sorted(int(frame) for frame in args.capture.split(",")) if args.capture else []
    saves = {int(item.split(":", 1)[0]): Path(item.split(":", 1)[1]) for item in args.save_state}
    stops = sorted(set(captures + list(saves) + ([args.until] if args.until else [])))
    if args.out:
        args.out.mkdir(parents=True, exist_ok=True)

    seeds = []  # the port's reseeds (--trace-seeds), given to Dolphin's srand in order
    if args.seeds:
        seed_frames = [int(line.split()[0]) for line in args.seeds.read_text().splitlines() if line.strip()]
        seeds = [int(line.split()[1], 16) for line in args.seeds.read_text().splitlines() if line.strip()]
        dolphin.call("set_breakpoint", address=SRAND, break_on_hit=True, enabled=True)
    if args.trace_dvd:
        if not args.seeds:
            raise SystemExit("--trace-dvd needs --seeds (it shares the breakpoint handling)")
        dolphin.call("set_breakpoint", address=DVD_READ, break_on_hit=True, enabled=True)
    trace_breaks = {int(a, 16) for a in args.trace_break}
    if args.sturdy_from is not None:
        # --sturdy-from: what the port's hold does at a knock-out (easy_battles.c,
        # skies_easy_battles_spare): at battle_member_retire_defeated's entry, a party
        # member whose HP is 0 gets it back, so the function finds it standing and knocks
        # nobody out. Without it an instant knock-out (Eternum) downs a member in Dolphin
        # that the port keeps up, and the battles part (session 44, 2026-11-20). Patching
        # the function's code instead closed Dolphin at the first battle action.
        if not args.seeds:
            raise SystemExit("--sturdy-from needs --seeds (it shares the breakpoint handling)")
        dolphin.call("set_breakpoint", address=RETIRE_DEFEATED, break_on_hit=True, enabled=True)
    # --rng-break ADDRESS FILE (repeatable): address -> [(port frame, state)] in port-frame order
    rng_breaks = {}
    rng_break_regs = {}
    for address_text, path in args.rng_break or ():
        # ADDRESS[:rN]: the register holding the actor the third column names (r3 by default)
        address_text, _, reg = address_text.partition(":")
        address = int(address_text, 16)
        rng_break_regs[address] = int(reg.lstrip("r")) if reg else 3
        states = rng_breaks.setdefault(address, [])
        for line in Path(path).read_text().splitlines():
            parts = line.split()
            if len(parts) >= 2 and not line.startswith("#"):
                # an optional third column: the call's actor index, matched as well
                states.append((int(parts[0]), int(parts[1], 16), int(parts[2]) if len(parts) > 2 else None))
        states.sort(key=lambda entry: entry[0])  # by frame only: a frame's calls keep the trace's order
        trace_breaks.add(address)
    if trace_breaks and not args.seeds:
        raise SystemExit("--trace-break needs --seeds (it shares the breakpoint handling)")
    for address in trace_breaks:
        dolphin.call("set_breakpoint", address=address, break_on_hit=True, enabled=True)
    def pause_key(status):  # tells one breakpoint stop from the next
        if "pause_generation" in status:  # Dolphin AI builds from 2026-11-21 count their stops
            return status["pause_generation"]
        pause = status.get("last_pause", {})
        return (pause.get("emulation_frame_count"), pause.get("pc"), pause.get("match", {}).get("num_hits"))

    first = dolphin.call("get_status")
    seed_state = {"next": saved["seed_next"] if args.resume else 0,
                  "generation": pause_key(first), "looked": first.get("pause_generation")}

    def resume_seen() -> bool:
        """Resumes from the last stop take_seed_breaks looked at, never from a newer one: a
        Dolphin that counts its stops refuses (resumed false) when another stop came since,
        and the caller's loop handles that stop next. Older builds resume regardless."""
        if seed_state["looked"] is None:
            dolphin.call("resume")
            return True
        return dolphin.call("resume", pause_generation=seed_state["looked"]).get("resumed", True)

    def save_checkpoint(path: Path, port_frame: int) -> None:
        """--save-state: Dolphin's state at a paused frame, and the replay's beside it."""
        path.parent.mkdir(parents=True, exist_ok=True)
        dolphin.call("save_state", path=str(path))
        Path(str(path) + ".json").write_text(json.dumps({
            "port_frame": port_frame, "seed_next": seed_state["next"],
            "sync_next": sync.next if sync else 0,
            "sync_values": {str(k): v for k, v in (sync.values or {}).items()} if sync else {},
            "sync_matched": sorted(sync.matched) if sync else [],
            "sync_segments": sync.segments if sync else []}))
        print(f"saved {path} at port frame {port_frame}", flush=True)

    def resume_stop() -> None:
        """Resumes from the breakpoint stop just handled and waits until Dolphin has left it:
        resume only asks the CPU thread, and a status read straight after still shows the
        old stop, so the caller took the game for paused, resumed it again later and let
        the next breakpoint's stop (a second call in the same frame) go by unhandled."""
        if not resume_seen():
            return  # a newer stop is waiting: the caller's loop takes it
        for _ in range(100):
            status = dolphin.call("get_status")
            if status["state"] != "paused" or pause_key(status) != seed_state["generation"]:
                return
            time.sleep(0.002)
    def take_seed_breaks() -> bool:
        """At a stop on srand, lets it store its seed (one instruction; a breakpoint
        inside the two-instruction block doesn't fire), then overwrites it with the port's."""
        status = dolphin.call("get_status")
        seed_state["looked"] = status.get("pause_generation")
        pause = status.get("last_pause", {})
        if (status["state"] != "paused" or pause.get("reason") != "breakpoint"
                or pause_key(status) == seed_state["generation"]):
            return False
        seed_state["generation"] = pause_key(status)
        if int(str(pause.get("pc", "0")), 16) == RETIRE_DEFEATED:
            slot = int(dolphin.call("read_registers")["gpr"][3], 16) & 0xFFFF
            slot = slot - 0x10000 if slot >= 0x8000 else slot
            frame = status["frame_count"] - (sync.shift_now() if sync else 0)
            if 0 <= slot < 4 and frame >= args.sturdy_from:
                member = int(dolphin.call("read_memory", address=0x80309DE4 + 4 * slot, size=4)["bytes_hex"], 16)
                if 0x80000000 <= member < 0x81800000:
                    hp = int(dolphin.call("read_memory", address=member + 0x14, size=4)["bytes_hex"], 16)
                    if hp == 0 or hp >= 0x80000000:
                        dolphin.call("write_memory", address=member + 0x14, bytes_hex=f"{9999:08x}")
                        dolphin.call("write_memory", address=member + 0x18, bytes_hex=f"{9999:08x}")
                        print(f"frame {status['frame_count']}: kept party slot {slot} up (port frame {frame}), "
                              f"as the port's --sturdy-from", flush=True)
            resume_stop()
            return True
        if int(str(pause.get("pc", "0")), 16) in trace_breaks:
            # --trace-break: r3 to r5 and rand's state (lbl_803469A8) at the address, by port frame
            gpr = [int(value, 16) for value in dolphin.call("read_registers")["gpr"]]
            state = dolphin.call("read_memory", address=RAND_STATE, size=4)["bytes_hex"]
            frame = status["frame_count"] - (sync.shift_now() if sync else 0)
            pc = int(str(pause.get("pc", "0")), 16)
            pending = rng_breaks.get(pc) or []
            # a call the port made and Dolphin skipped (a miss in one game, a hit in the other)
            # leaves its state behind: drop those older than the window, or every later call
            # takes the one before its own
            while args.rng_break_window and pending and pending[0][0] < frame - args.rng_break_window:
                stale = pending.pop(0)
                print(f"frame {status['frame_count']}: rng-break dropped port frame {stale[0]}'s state", flush=True)
            actor = gpr[rng_break_regs.get(pc, 3)] & 0xFFFF
            actor = actor - 0x10000 if actor >= 0x8000 else actor
            # Dolphin can let a stop go by unseen (a second call in the frame): where the chain
            # already holds a listed state of this actor's, that is this call; the actor's
            # entries before it were the unseen calls
            same = next((i for i, (at, listed, who) in enumerate(pending)
                         if at <= frame and listed == int(state, 16) and who in (None, actor)), None)
            if same is not None:
                for i in reversed(range(same)):
                    if pending[i][2] in (None, actor):
                        print(f"frame {status['frame_count']}: rng-break passed port frame "
                              f"{pending[i][0]}'s state (a call not seen)", flush=True)
                        pending.pop(i)
                        same -= 1
            match = same if same is not None else next(
                (i for i, (at, _, who) in enumerate(pending) if at <= frame and who in (None, actor)), None)
            if match is not None:
                # --rng-break: the port's random state at this same call (the same actor's next
                # one, when the file names it: Dolphin's turns can come in another order)
                at, port_state, _ = pending.pop(match)
                dolphin.call("write_memory", address=RAND_STATE, bytes_hex=f"{port_state:08x}")
                print(f"frame {status['frame_count']}: rng-break at port frame {frame} (from {at}): "
                      f"rand state {state} -> {port_state:08x}", flush=True)
                state = f"{port_state:08x}"
            print(f"frame {status['frame_count']}: break {pause.get('pc')} port frame {frame} "
                  f"r3={gpr[3]:x} r4={gpr[4]:x} r5={gpr[5]:x} rand state {state}", flush=True)
            resume_stop()
            return True
        if int(str(pause.get("pc", "0")), 16) == DVD_READ:
            # --trace-dvd: the read as the port's --trace-dvd writes it (disc address and
            # length), with the file's own start and length after it.
            gpr = [int(value, 16) for value in dolphin.call("read_registers")["gpr"]]
            info = bytes.fromhex(dolphin.call("read_memory", address=gpr[3] + 0x30, size=8)["bytes_hex"])
            start, size = int.from_bytes(info[:4], "big"), int.from_bytes(info[4:], "big")
            frame = status["frame_count"] - (sync.shift_now() if sync else 0)
            with open(args.trace_dvd, "a") as out:
                out.write(f"{frame} req {start + gpr[6]:x} {gpr[5]:x} file {start:x} {size:x}"
                          f"{' PAST THE END' if gpr[6] + gpr[5] > size else ''}\n")
            resume_stop()
            return True
        dolphin.call("step_instruction")
        if sync:
            # Match the seed by the port frame, not only by order: a seed missed earlier
            # (the dropped srand stop, or a resumed state's count) otherwise shifted every
            # later battle onto an older battle's seed (session 37's deck fight, 2026-11-17).
            port_frame = status["frame_count"] - sync.shift_now()
            while (seed_state["next"] < len(seeds)
                   and seed_frames[seed_state["next"]] < port_frame - SEED_SLACK):
                print(f"frame {status['frame_count']}: skipped seed {seed_state['next']} "
                      f"(port frame {seed_frames[seed_state['next']]}, now {port_frame})", flush=True)
                seed_state["next"] += 1
            if (seed_state["next"] < len(seeds)
                    and seed_frames[seed_state["next"]] > port_frame + SEED_SLACK):
                print(f"frame {status['frame_count']}: srand at port frame {port_frame} with no port seed "
                      f"near it (next at {seed_frames[seed_state['next']]}); Dolphin keeps its own", flush=True)
                resume_stop()
                return True
        if seed_state["next"] < len(seeds):
            value = seeds[seed_state["next"]]
            dolphin.call("write_memory", address=SEED, bytes_hex=f"{value:08x}")
            print(f"frame {status['frame_count']}: seed {seed_state['next']} = {value:08x}", flush=True)
        else:
            print(f"frame {status['frame_count']}: srand past the port's {len(seeds)} seeds", flush=True)
        seed_state["next"] += 1
        resume_stop()
        return True

    def read_word(address):
        return int(dolphin.call("read_memory", address=address, size=4)["bytes_hex"], 16)

    def write_word(address, value, size=4):
        dolphin.call("write_memory", address=address, bytes_hex=f"{value:0{size * 2}x}")

    def easy_ships(enemies_too=True):
        """The Dolphin side of the port's --easy-battles in a ship battle (easy_battles.c):
        while the route id (lbl_80311AC0 +4) is a ship-battle route (500 and up) and the
        table lbl_8034727C is made, the party's hull (+0x20) and crew entry are held at
        their maximum, the enemy's (+0x24) at 1, and the crew's spirit (lbl_803063F0:
        s16 at +0x08, maximum at +0x06) full. A crew entry (lbl_80308EF8, 0x14 bytes:
        value +0x08, maximum +0x0C) is the party's when its maximum is the party hull's."""
        try:
            if read_word(0x80311AC4) < 500 or read_word(0x8034727C) == 0:
                return
        except RuntimeError:
            return
        table = read_word(0x8034727C)
        # Only pointers into MEM1: mid-battle the enemy slot can hold something
        # else, and a read there stops Dolphin on an "Invalid read" alert (the
        # Tenkou Spellship fight hung the replay this way).
        in_mem1 = lambda address: 0x80000000 <= address < 0x81800000
        party, enemy = read_word(table + 0x20), read_word(table + 0x24)
        for name, address in (("party", party), ("enemy", enemy)):
            if address and not in_mem1(address):
                print(f"easy_ships: {name} hull pointer {address:08x} is outside MEM1; skipped")
        party = party if in_mem1(party) else 0
        enemy = enemy if in_mem1(enemy) else 0
        party_max = read_word(party + 0x14) if party else -1
        if party and 0 < read_word(party + 0x18) < party_max:
            write_word(party + 0x18, party_max)
        if enemy and read_word(enemy + 0x18) > 1 and enemies_too:
            write_word(enemy + 0x18, 1)
        for i in range(min(read_word(0x8034729C), 8)):
            entry = 0x80308EF8 + i * 0x14
            value, maximum = read_word(entry + 0x08), read_word(entry + 0x0C)
            if maximum == party_max:
                if 0 < value < maximum:
                    write_word(entry + 0x08, maximum)
            elif value > 1 and enemies_too:
                write_word(entry + 0x08, 1)
        spirit = read_word(0x803063F4)  # s16 maximum at +0x06, current at +0x08
        maximum = spirit & 0xFFFF
        if (read_word(0x803063F8) >> 16) < maximum:
            write_word(0x803063F8, maximum, 2)

    def easy_battles(enemies_too=True, enemies_full=False, party_sturdy=False):
        """The Dolphin side of the port's --easy-battles in a field battle (easy_battles.c):
        while the main mode (lbl_803475CC) is battle (7), the members lbl_80309DE4[0..11]
        point at (HP at +0x14, maximum at +0x18) are held, the party (0 to 3) full and
        the enemies (4 to 11) at 1. The port starts at the battle's set-up; here a
        member is written only while its pointer lies in MEM1 and its HP is above 0.
        Without enemies_too it is the port's --invincible: the party alone is held."""
        try:
            if read_word(0x803475CC) != 7:
                return
        except RuntimeError:
            return
        for i in range(12):
            member = read_word(0x80309DE4 + i * 4)
            if not 0x80000000 <= member < 0x81800000:
                continue
            hp, maximum = read_word(member + 0x14), read_word(member + 0x18)
            if hp >= 0x80000000:
                hp = hp - 0x100000000
            if hp <= 0 or hp >= 0x80000000:
                continue
            if i < 4 and (enemies_full or party_sturdy):
                # The port's --sparring-from: the party at 9999 HP, maximum too, so no
                # single hit knocks a member out.
                if hp != 9999 or maximum != 9999:
                    write_word(member + 0x14, 9999)
                    write_word(member + 0x18, 9999)
            elif i < 4 and hp < maximum:
                write_word(member + 0x14, maximum)
            elif i >= 4 and hp > 1 and enemies_too:
                write_word(member + 0x14, 1)
            elif i >= 4 and enemies_full and hp < maximum:
                write_word(member + 0x14, maximum)

    def watch_address(text):
        match = re.fullmatch(r"\[(?:0x)?([0-9A-Fa-f]+)\]\+(?:0x)?([0-9A-Fa-f]+)", text)
        if match:
            pointer = read_word(int(match.group(1), 16))
            if not 0x80000000 <= pointer < 0x81800000:
                raise RuntimeError("null pointer")
            return pointer + int(match.group(2), 16)
        return int(text, 16)

    def report_watches(frame):
        for watch in watches:
            try:
                data = dolphin.call("read_memory", address=watch_address(watch[0]), size=watch[1])["bytes_hex"]
            except RuntimeError:
                continue
            if data != watch[2]:
                watch[2] = data
                print(f"frame {frame}: {watch[0]} {data}", flush=True)

    def apply_menu(frame):
        """The menu's encounter bit at the current route, as skies_cheat_menu_frame
        writes it each frame once a toggle owns it."""
        current = None
        for toggle in toggles:
            if toggle[0] > frame:
                break
            current = toggle
        if current is None:
            return
        try:
            route = read_word(ROUTE)
            word = read_word(ENCOUNTER_FLAGS)
        except RuntimeError:
            return
        on = current[2] if route == WORLD_MAP_ROUTE else current[1]
        wanted = word & ~ENCOUNTER_OFF_BIT if on else word | ENCOUNTER_OFF_BIT
        if wanted != word:
            write_word(ENCOUNTER_FLAGS, wanted)

    def apply_cheats(frame):
        for first, last, address, offset, data, operation in cheats:
            if not first <= frame <= last:
                continue
            try:
                if offset is not None:
                    pointer = read_word(address)
                    if not 0x80000000 <= pointer < 0x81800000:
                        continue
                    address_now = pointer + offset
                else:
                    address_now = address
                if operation != "=":
                    held = bytes.fromhex(dolphin.call("read_memory", address=address_now, size=len(data))["bytes_hex"])
                    data = bytes(h | d if operation == "|" else h & ~d & 0xFF for h, d in zip(held, data))
                dolphin.call("write_memory", address=address_now, bytes_hex=data.hex())
            except RuntimeError:  # before the game has mapped it, early in boot
                continue

    def apply_ors():
        if cheats:
            apply_cheats(dolphin.call("get_status")["frame_count"] - (sync.shift_now() if sync else 0))
        if args.sparring_from is not None:
            # The port's --sparring-from (easy_battles.c): --easy-battles until that port
            # frame, then the party and the enemies held at full HP.
            frame = dolphin.call("get_status")["frame_count"] - (sync.shift_now() if sync else 0)
            if frame < args.sparring_from:
                easy_battles()
                easy_ships()
            else:
                easy_battles(enemies_too=False, enemies_full=True)
        elif args.sturdy_from is not None:
            # The port's --sturdy-from (easy_battles.c): --easy-battles until that port
            # frame, then the party at 9999 HP (maximum too) and the enemies alone, so no
            # hit knocks a member out; ship battles as --invincible-from.
            frame = dolphin.call("get_status")["frame_count"] - (sync.shift_now() if sync else 0)
            if frame < args.sturdy_from:
                easy_battles()
                easy_ships()
            else:
                easy_battles(enemies_too=False, party_sturdy=True)
                easy_ships(enemies_too=False)
        elif args.invincible_from is not None:
            # The port's --invincible-from (easy_battles.c): --easy-battles until that
            # port frame, then the party alone, in field and ship battles.
            frame = dolphin.call("get_status")["frame_count"] - (sync.shift_now() if sync else 0)
            easy_battles(enemies_too=frame < args.invincible_from)
            easy_ships(enemies_too=frame < args.invincible_from)
        else:
            if args.easy_battles:
                easy_battles()
            if args.easy_ships or args.easy_battles:
                easy_ships()
        for address, bits in ors:
            try:
                word = int(dolphin.call("read_memory", address=address, size=4)["bytes_hex"], 16)
            except RuntimeError:  # before the game has mapped it, early in boot
                continue
            if word & bits != bits:
                dolphin.call("write_memory", address=address, bytes_hex=f"{word | bits:08x}")
        for address, value in holds:
            try:
                if read_word(address) != value:
                    write_word(address, value)
            except RuntimeError:
                continue

    def check_sync(frame):
        values = {}
        for address in sync.addresses:
            try:
                values[address] = read_word(address)
            except RuntimeError:
                pass
        if sync.observe(frame, values):
            dolphin.call("set_gc_pad_script", port=0, entries=sync.schedule(entries))

    if args.follow:
        return follow(dolphin, args, entries, sync, captures, apply_ors, apply_menu, check_sync, read_word,
                      take_seed_breaks if seeds else None, report_watches, save_checkpoint)

    for stop in stops:
        while True:
            status = dolphin.call("get_status")
            target = stop + (sync.shift_after(stop) if sync else 0)
            if status["frame_count"] >= target:
                break
            if status["state"] == "paused":
                # a breakpoint can stop the game again just after take_seed_breaks resumed it
                # (two calls in a frame): handle that stop before resuming, or its call goes
                # by unseen and its --rng-break state is paired with a later call
                if seeds and take_seed_breaks():
                    continue
                if seeds:
                    resume_seen()
                else:
                    dolphin.call("resume")
            step = target - status["frame_count"]
            if sync and sync.expected() is not None:
                step = max(1, min(step, sync.expected() - SYNC_WINDOW - status["frame_count"]))
            if seeds:
                try:
                    dolphin.call("wait_frames", frames=min(step, args.or_every if periodic else 60), timeout_ms=2000)
                except RuntimeError:
                    pass  # a breakpoint stopped the frames
                if take_seed_breaks():
                    continue
            else:
                # A short timeout, then the loop looks again: a pause request that lands
                # after the resume (pause only asks the CPU thread) leaves Dolphin paused,
                # and a long wait then never returns.
                try:
                    dolphin.call("wait_frames", frames=min(step, args.or_every) if periodic else step,
                                 timeout_ms=5000)
                except RuntimeError:
                    pass
            if periodic:
                dolphin.pause_and_wait()
                if seeds and take_seed_breaks():
                    continue  # the stop was a breakpoint's (now resumed): the periodic work waits a turn
                apply_ors()
                if toggles or watches or sync:
                    frame = dolphin.call("get_status")["frame_count"]
                    apply_menu(frame - (sync.shift_now() if sync else 0))
                    report_watches(frame)
                    if sync:
                        check_sync(frame)
                if seeds:
                    resume_seen()
                else:
                    dolphin.call("resume")
        if stop in captures and args.out:
            dolphin.pause_and_wait()
            dolphin.framebuffer_png(args.out / f"frame_{stop}.png")
            dolphin.call("resume")
            print(f"frame {stop}", flush=True)
        if stop in saves:
            dolphin.pause_and_wait()
            save_checkpoint(saves[stop], stop)
            dolphin.call("resume")
    if seeds:
        dolphin.call("remove_breakpoint", address=SRAND)
    print(f"frame {dolphin.call('get_status')['frame_count']}: replayed {len(entries)} changes")
    return 0


GC_BUTTONS = {"LEFT": 0x0001, "RIGHT": 0x0002, "DOWN": 0x0004, "UP": 0x0008, "Z": 0x0010, "R": 0x0020,
              "L": 0x0040, "A": 0x0100, "B": 0x0200, "X": 0x0400, "Y": 0x0800, "START": 0x1000}
RING_TASK = 0x80347318   # the battle command ring's task (fn_8007CAB0); its state byte is +0x19
RETIRE_DEFEATED = 0x8002BC4C  # battle_member_retire_defeated (--sturdy-from)
TURN_SLOT = 0x80347330   # the party slot whose turn it is
TURN_SPACING = 24


class Caster:
    """--cast: the port autopilot's queue and cast (src/devtools/autopilot.c) on Dolphin's
    controller, so each member casts its queued turns when its own command ring opens,
    whatever frame that is. The port's recording can't do it: Dolphin's battle drifts
    from the port's (the order actions play in), and recorded presses then land mid-action."""

    def __init__(self, path):
        self.start = None
        self.attack_until = None
        self.queues = {slot: [] for slot in range(4)}
        for number, line in enumerate(path.read_text().splitlines(), 1):
            fields = line.split("#", 1)[0].split()
            if len(fields) >= 3 and fields[0] == "queue":
                self.queues[int(fields[1])].append((number, fields[2:]))
            elif len(fields) == 2 and fields[0] == "at" and self.start is None:
                self.start = int(fields[1])
            elif len(fields) == 2 and fields[0] == "attack-until":
                # Before this port frame, a member with an empty queue attacks (A)
                # instead of guarding, as a recording's own battle presses did (an
                # --easy-battles battle on the way to the one under test), or as the
                # port's autopilot does with the same line (a full-phase boss fight).
                self.attack_until = int(fields[1])
        self.next = {slot: 0 for slot in range(4)}
        self.ring_reset = True
        self.started = False
        self.left = False
        self.begun = 0
        self.last_state = None
        self.keys = []
        # A turn with an empty queue (attack or guard) presses by the ring's state and
        # cursor instead of fixed frames: in Dolphin a press in the frame the ring opens,
        # or while it turns, is dropped (2026-11-16), and Attack needs its target confirmed.
        self.auto = None
        self.stage = 0
        self.next_try = 0
        self.press_end = -1
        self.held = 0
        self.first_selected = None
        self.selected = None  # the ring's cursor (menu +5), set by the caller each frame

    def press(self, frame, name, retry):
        print(f"frame {frame}: {self.auto} stage {self.stage}: {name} (cursor {self.selected})", flush=True)
        self.held, self.press_end, self.next_try = GC_BUTTONS[name], frame + 4, frame + retry
        return self.held

    def auto_buttons(self, frame, ring_state):
        """Attack: A on the ring (state 3), then A on each target menu (state 4) until it
        closes. Guard: LEFT once the cursor rests, A once it has moved off where it
        started; a dropped press is pressed again."""
        if frame < self.press_end:
            return self.held
        resting = ring_state == 3 and self.selected is not None and self.selected >= 0
        if frame < self.next_try:
            return 0
        if self.auto == "attack":
            if self.stage == 0 and ring_state in (4, 5):
                self.stage = 1
            if self.stage == 0 and resting:
                return self.press(frame, "A", 20)
            if self.stage == 1 and ring_state == 4:
                return self.press(frame, "A", 20)
            return 0
        if self.stage == 0 and resting:
            self.first_selected = self.selected
            self.stage = 1
            return self.press(frame, "LEFT", 20)
        if self.stage == 1 and resting:
            if self.selected != self.first_selected:
                self.stage = 2
                return self.press(frame, "A", 30)
            self.stage = 0  # the LEFT was dropped
            return 0
        if self.stage == 2 and resting:
            return self.press(frame, "A", 30)  # the A was dropped
        return 0

    def buttons(self, frame, keys):
        at = 0
        for key in keys:
            if key.isdigit():
                at += int(key)
                continue
            if at <= frame < at + 4:
                return sum(GC_BUTTONS[name] for name in key.split("+")), False
            at += TURN_SPACING
        return 0, frame >= at

    def pad(self, frame, port_frame, mode, ring_state, slot):
        """The buttons for this (Dolphin) frame. A ring_state of None (the reads failed)
        changes nothing: the turn's keys go on."""
        if ring_state is None:
            if not self.started:
                return 0
            if self.auto:
                return self.held if frame < self.press_end else 0
            buttons, done = self.buttons(frame - self.begun, self.keys)
            return buttons
        if self.started and ring_state != self.last_state:
            print(f"frame {frame}: ring state {self.last_state} -> {ring_state} (mode {mode}, slot {slot}, "
                  f"{frame - self.begun} frames into the turn)", flush=True)
        self.last_state = ring_state
        if mode != 7 or ring_state != 3:
            self.ring_reset = True
        if self.started:
            if ring_state != 3:
                self.left = True
            elif self.left:
                print(f"frame {frame}: turn ended {frame - self.begun} frames in: the next ring is up", flush=True)
                self.started = False
                self.ring_reset = True
        if not self.started:
            if mode == 7 and self.ring_reset and ring_state == 3:
                self.started, self.left, self.ring_reset, self.begun = True, False, False, frame
                self.auto, self.stage, self.next_try, self.press_end = None, 0, frame, -1
                queue = self.queues.get(slot, [])
                if self.next.get(slot, 0) < len(queue):
                    line, self.keys = queue[self.next[slot]]
                    self.next[slot] += 1
                    print(f"frame {frame} (port frame {port_frame}): cast (line {line}) for slot {slot}: "
                          f"{' '.join(self.keys)}", flush=True)
                elif self.attack_until is not None and port_frame < self.attack_until:
                    self.auto = "attack"
                    print(f"frame {frame} (port frame {port_frame}): cast: slot {slot}'s queue is empty "
                          f"before {self.attack_until}: attack", flush=True)
                else:
                    self.auto = "guard"
                    print(f"frame {frame} (port frame {port_frame}): cast: slot {slot}'s queue is empty: guard",
                          flush=True)
            else:
                return 0
        if self.auto:
            return self.auto_buttons(frame, ring_state)
        buttons, done = self.buttons(frame - self.begun, self.keys)
        if done:
            self.started = False
        return buttons


def follow(dolphin, args, entries, sync, captures, apply_ors, apply_menu, check_sync, read_word, seed_breaks,
           report_watches, save_checkpoint) -> int:
    """--follow: drives Dolphin a frame at a time. Buttons and the stick come from the
    recording, at the port frame the load sync maps Dolphin's frame to; in the field, when
    Dolphin's player strays from where the port's stood (the --trace-pos file), he is put
    back there with the port's heading. Steering him with the stick instead lost the path
    within a few hundred frames: the stick moves him relative to a camera that turns."""
    import bisect
    import math
    import struct

    if not sync:
        raise SystemExit("--follow needs --sync")
    path = PortPath(args.follow)
    rng_states = {}  # --follow-rng: port frame -> game_rand's state after it

    def load_rng():
        # Read again when the follow catches up with the file's end: the port run that
        # writes it may still be going (it runs several times faster than Dolphin).
        for line in args.follow_rng.read_text().splitlines():
            parts = line.split()
            if len(parts) >= 2 and len(parts[1]) == 8:
                rng_states[int(parts[0])] = int(parts[1], 16)

    if args.follow_rng:
        load_rng()
    # --follow-rng-log: Dolphin's random state as each frame starts, before any write, beside
    # the port frame it stands for, to compare with the port's --trace-rng (which is the
    # state after that frame).
    rng_log = args.follow_rng_log.open("w", buffering=1) if args.follow_rng_log else None
    frames = [entry[0] for entry in entries]
    captures = list(captures)
    states = sorted((int(item.split(":", 1)[0]), Path(item.split(":", 1)[1])) for item in args.save_state)
    until = args.until or (entries[-1][0] if entries else 0)
    placed = 0
    stalls = 0
    # The game frame and emulation frame at the last timed-out wait, and how many waits in
    # a row found the game frame stuck while the emulation ran on (over 100 frames each).
    frozen = [-1, 0, 0]
    held_for = [0]  # frames sync has held the port frame for (--mash-late)
    last_port_frame = [None]  # the port frame of the frame before: sync holds it while a change is late

    def unstick_ai() -> bool:
        """--unstick-ai: a blank enemy record (HP 0 of 0, flags 0x8000, its program all
        zeros) that battle_slot_is_able still lets act walks step 0 {test 0 "HP equals
        the maximum", next 0}: 0 == 0, so it jumps to step next - 1 = -1, reads zeros
        again and loops for ever (session 37's deck fight in Dolphin, 2026-11-17). Writes
        a step {1, 0x226, 0xFF} where that loop reads (the program's step -1, config
        +0x84): command 0x226 becomes command 3, what the decide pass gives every enemy
        when the battle has none left (fn_80070C18). Dolphin only, to get past it."""
        dolphin.pause_and_wait()
        slot = int(dolphin.call("read_registers")["gpr"][29], 16)
        if not 4 <= slot <= 11:
            return False
        member = read_word(0x80309DE4 + slot * 4)
        if not 0x80000000 <= member < 0x81800000 or read_word(member + 0x18) != 0:
            return False
        config = read_word(member + 0x110)
        dolphin.call("write_memory", address=config + 0x84, bytes_hex="0001022600ff")
        print(f"  unstuck slot {slot}: wrote step {{1, 0x226, 0xFF}} at {config + 0x84:08x}", flush=True)
        return True

    def dump_stuck_game():
        """Where a game that stopped polling the pad is: a few PCs, and each battle
        member's HP, maximum, flags and AI program (the {kind, index, next} steps at its
        config's +0x8A, battle_ai_assign_enemy_command)."""
        for _ in range(6):
            dolphin.pause_and_wait()
            registers = dolphin.call("read_registers")
            gpr = [int(value, 16) for value in registers["gpr"]]
            print(f"  pc {registers['pc']} lr {registers['lr']} r3 {gpr[3]:#x} r4 {gpr[4]:#x} "
                  f"r29 {gpr[29]:#x} r30 {gpr[30]:#x} r31 {gpr[31]:#x}", flush=True)
            dolphin.call("resume")
            time.sleep(0.05)
        dolphin.pause_and_wait()
        for i in range(12):
            member = read_word(0x80309DE4 + i * 4)
            if not 0x80000000 <= member < 0x81800000:
                continue
            head = dolphin.call("read_memory", address=member, size=0x30)["bytes_hex"]
            config = read_word(member + 0x110)
            print(f"  member {i} at {member:08x}: hp {read_word(member + 0x14)} max {read_word(member + 0x18)} "
                  f"flags_1C {read_word(member + 0x1C):08x} config {config:08x} head {head}", flush=True)
            if 0x80000000 <= config < 0x81800000:
                steps = bytes.fromhex(dolphin.call("read_memory", address=config + 0x8A, size=64 * 6)["bytes_hex"])
                program = []
                for k in range(64):
                    kind, index, next_ = struct.unpack(">hhh", steps[k * 6:k * 6 + 6])
                    program.append(f"{k}:{kind}/{index}/{next_}")
                    if kind not in (0, 1):
                        break
                print("    steps " + " ".join(program), flush=True)
    gap = 0.0
    caster = Caster(args.cast) if args.cast else None

    def write(address, data):
        dolphin.call("write_memory", address=address, bytes_hex=data.hex())

    def position():
        try:
            player = read_word(PLAYER)
            if not 0x80000000 <= player < 0x81800000:
                return None
            data = bytes.fromhex(dolphin.call("read_memory", address=player + 0x38, size=12)["bytes_hex"])
            return struct.unpack(">3f", data)
        except RuntimeError:
            return None

    while True:
        dolphin.pause_and_wait()
        if seed_breaks:
            # A stop on srand that came as the last frame's wait returned: write the seed
            # before anything resumes Dolphin past it (the run otherwise kept Dolphin's own).
            while seed_breaks():
                dolphin.pause_and_wait()
        frame = dolphin.call("get_status")["frame_count"]
        apply_ors()
        if sync:
            check_sync(frame)
        shift = sync.shift_now() if sync else 0
        port_frame = frame - shift
        apply_menu(port_frame)
        report_watches(frame)
        if captures and port_frame >= captures[0] and args.out:
            dolphin.framebuffer_png(args.out / f"frame_{captures[0]}.png")
            print(f"frame {captures.pop(0)} (Dolphin {frame})", flush=True)
        while states and port_frame >= states[0][0]:
            save_checkpoint(states.pop(0)[1], port_frame)
        if port_frame >= until:
            break
        if frame % 300 == 0:
            print(f"frame {frame}: port frame {port_frame}, {gap:.1f} units from the port's player", flush=True)
        index = bisect.bisect_right(frames, port_frame) - 1
        pad = list(entries[index][1:]) if index >= 0 else [0] * 9
        if caster and port_frame >= caster.start:
            try:
                ring = read_word(RING_TASK)
                ring_state = (int(dolphin.call("read_memory", address=ring + 0x19, size=1)["bytes_hex"], 16)
                              if 0x80000000 <= ring < 0x81800000 else -1)
                caster.selected = None
                if ring_state == 3:  # the ring's menu record (task +0x24); its cursor at +5 (s8)
                    menu = read_word(ring + 0x24)
                    if 0x80000000 <= menu < 0x81800000:
                        cursor = int(dolphin.call("read_memory", address=menu + 5, size=1)["bytes_hex"], 16)
                        caster.selected = cursor - 0x100 if cursor >= 0x80 else cursor
                slot = read_word(TURN_SLOT)
                cast_mode = read_word(MAIN_MODE)
            except RuntimeError:  # a read that failed says nothing about the ring
                ring_state, slot, cast_mode = None, None, None
            buttons = caster.pad(frame, port_frame, cast_mode, ring_state, slot)
            # Only in battle: outside it the recording plays on (the sailing between
            # battles, the results screen), and in it the recording's sticks and
            # triggers would move the ring.
            if cast_mode is None or cast_mode == BATTLE_MODE:
                pad = [buttons] + [0] * (len(pad) - 1)
        if args.mash_late and sync and held_for[0] >= MASH_LATE_AFTER and sync.holding_route(port_frame):
            # The port's presses ran out before Dolphin got there: its fight or its dialog
            # ran longer. Route 520 (session 34) ended in the port on 12,388's press and sat
            # 360 frames on while Dolphin still fought; route 0x21 (session 25) is a dialog
            # of some sixty presses that Dolphin's text ran a press short of. Press A, four
            # frames on and four off, until the change comes.
            pad = [A_BUTTON if frame % 8 < 4 else 0] + [0] * (len(pad) - 1)
        here = position()
        try:
            mode = read_word(MAIN_MODE)
        except RuntimeError:
            mode = -1
        # The trace holds the position after each port frame; Dolphin is about to run
        # port_frame, so it should stand where the port did after the frame before.
        port_here = path.at(port_frame - 1)
        # While sync holds the port frame for a late change, the player is left to walk: put
        # back each frame where the port's stood the frame before, he took one step and was
        # put back again, short of the exit whose room change sync was waiting for
        # (session 23 before route 509, port frame 5,527).
        held = port_frame == last_port_frame[0]
        last_port_frame[0] = port_frame
        held_for[0] = held_for[0] + 1 if held else 0
        if mode == FIELD_MODE and here and port_here:
            gap = math.hypot(port_here[0] - here[0], port_here[2] - here[2])
            if gap > args.follow_gap and gap < args.follow_limit and not held:
                # Put the player where the port's was: the stick then moves him as it
                # moved the port's, and the triggers he walks into are the port's.
                write(read_word(PLAYER) + 0x38, struct.pack(">3f", *port_here))
                write(read_word(PLAYER) + 0x4A, struct.pack(">H", path.heading(port_frame - 1)))
                placed += 1
        if args.follow_trace and args.follow_trace[0] <= port_frame <= args.follow_trace[1]:
            print(f"trace {frame} port {port_frame} mode {mode} here {here and tuple(round(v, 1) for v in here)} "
                  f"port {port_here and tuple(round(v, 1) for v in port_here)} gap {gap:.1f} "
                  f"recorded {entries[index][2:4] if index >= 0 else None} sent {pad[0]:04x} {pad[1]} {pad[2]}",
                  flush=True)
        if rng_log:
            try:
                rng_log.write(f"{port_frame - 1} {frame} {read_word(RNG_STATE):08x}\n")
            except RuntimeError:
                pass  # booting: the game's memory isn't mapped yet
        if args.follow_rng and port_frame - 1 not in rng_states and port_frame > 1:
            load_rng()
        if rng_states and port_frame - 1 in rng_states and (
                args.follow_rng_until is None or port_frame < args.follow_rng_until
                or port_frame in (args.follow_rng_at or ())):
            try:
                write(RNG_STATE, struct.pack(">I", rng_states[port_frame - 1]))
            except RuntimeError:
                pass  # booting: Dolphin refuses writes before the game's memory is mapped
        dolphin.call("set_gc_pad_script", port=0, entries=[[frame] + pad])
        dolphin.call("resume")
        for _ in range(4):
            try:
                dolphin.call("wait_frames", frames=1, timeout_ms=5000)
                break
            except RuntimeError:
                # A breakpoint stopped the frame (seed_breaks takes it), or a pause
                # asked for before the resume landed after it: Dolphin sat paused and
                # the replay crawled a frame per timeout (the Tenkou Spellship intro).
                status = dolphin.call("get_status")
                if (seed_breaks and status["state"] == "paused"
                        and status.get("last_pause", {}).get("reason") == "breakpoint" and seed_breaks()):
                    # srand (or a --trace-dvd read): handled before the fatal check below,
                    # whose pause would otherwise replace the stop and lose the seed.
                    continue
                if SLOW_CALLS:
                    print(f"wait_frames timed out: {status['state']} frame {status['frame_count']} "
                          f"emulation {status.get('emulation_frame_count')} last_pause {status.get('last_pause')}",
                          file=sys.stderr, flush=True)
                if (status["state"] == "running" and status["frame_count"] == frozen[0]
                        and (status.get("emulation_frame_count") or 0) > frozen[1] + 100):
                    frozen[2] += 1
                else:
                    frozen[2] = 0
                if frozen[2] >= 3:
                    # The game runs (video frames go on) but polls the pad no more: a loop
                    # in game code (session 37's deck fight, the enemy AI). Show where and stop.
                    print(f"frame {frame}: the game runs without polling the pad (emulation "
                          f"{status.get('emulation_frame_count')}); stopping", flush=True)
                    dump_stuck_game()
                    if args.unstick_ai and unstick_ai():
                        frozen[2] = 0
                        dolphin.call("resume")
                        continue
                    return 1
                frozen[:2] = [status["frame_count"], status.get("emulation_frame_count") or 0]
                if status["state"] != "paused" or status.get("last_pause", {}).get("reason") == "breakpoint":
                    fatal = fatal_message(dolphin)
                    if fatal is not None:
                        print(f"frame {frame}: the game stopped in OSFatal: {fatal!r}", flush=True)
                        if SLOW_CALLS:  # the fatal's stack, for finding the caller's arguments
                            dolphin.pause_and_wait()
                            stack = dolphin.call("read_memory", address=0x8035D1D0, size=0x140)["bytes_hex"]
                            for k in range(0, len(stack), 64):
                                print(f"  {0x8035D1D0 + k // 2:08x}: {stack[k:k + 64]}", flush=True)
                            for word in sorted({int(stack[k:k + 8], 16) for k in range(0, len(stack), 8)}):
                                if 0x80000000 <= word < 0x81800000:
                                    block = dolphin.call("read_memory", address=word, size=0x60)["bytes_hex"]
                                    print(f"  *{word:08x}: {block}", flush=True)
                        return 1
                    break
                stalls += 1
                dolphin.call("resume")
        if seed_breaks:
            while seed_breaks():
                pass
    print(f"frame {frame}: followed to port frame {port_frame}; the player was placed on {placed} frames; "
          f"resumed {stalls} stray pauses")
    return 0


def main() -> int:
    import faulthandler
    faulthandler.register(signal.SIGUSR1, all_threads=True)  # kill -USR1: where a stuck replay waits
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--socket", default=os.environ.get("DOLPHIN_AUTOMATION_SOCKET", DEFAULT_SOCKET))
    sub = parser.add_subparsers(dest="command", required=True)

    p = sub.add_parser("launch")
    p.add_argument("--disc", type=Path, required=True)
    p.add_argument("--user", type=Path, required=True, help="private Dolphin user dir")
    p.add_argument("--dolphin", type=Path, default=DEFAULT_DOLPHIN, help="Dolphin binary (a private copy of the app)")
    p.add_argument("--config", "-C", action="append", default=[], help="extra System.Section.Key=Value")
    p.add_argument("--audio", action="store_true", help="leave Dolphin's sound on (launch mutes it)")
    p.add_argument("--no-debugger", action="store_true", help="omit -d (breakpoints then do not fire)")
    p.add_argument("--foreground", action="store_true", help="stay attached; stop Dolphin on exit or signal")
    p.add_argument("--timeout", type=int, default=120, help="seconds to wait for the socket")
    p.set_defaults(run=cmd_launch)

    p = sub.add_parser("stop")
    p.add_argument("--user", type=Path, required=True)
    p.set_defaults(run=cmd_stop)

    p = sub.add_parser("frames")
    p.add_argument("--out", type=Path, required=True)
    p.add_argument("--every", type=int, default=100)
    p.add_argument("--count", type=int, default=20)
    p.set_defaults(run=cmd_frames)

    p = sub.add_parser("calls")
    p.add_argument("address", help="retail function address, hex")
    p.add_argument("--hits", type=int, default=100)
    p.add_argument("--pointer", type=int, default=4, help="register whose pointee to read (default r4)")
    p.add_argument("--timeout", type=int, default=60, help="seconds to wait for each hit")
    p.set_defaults(run=cmd_calls)

    p = sub.add_parser("breakcheck", help="count breakpoint stops Dolphin lets go by unseen")
    p.add_argument("address", help="hex address; one called several times a frame, e.g. 8025ECC4 (rand)")
    p.add_argument("--stops", type=int, default=2000, help="stop after this many seen stops")
    p.add_argument("--seconds", type=float, default=600, help="or after this long")
    p.add_argument("--reads", action="store_true", help="also pause, read memory and resume while the game runs, as --sync does")
    p.add_argument("--generations", action="store_true",
                   help="resume with pause_generation (only from the stop seen; needs a 2026-11-21 build)")
    p.set_defaults(run=cmd_breakcheck)

    p = sub.add_parser("press")
    p.add_argument("route", type=Path, help="a --press script file")
    p.add_argument("--offset", type=int, default=0, help="frames added to every entry")
    p.add_argument("--until", type=int, help="presented frame to wait for afterwards")
    p.set_defaults(run=cmd_press)

    p = sub.add_parser("replay")
    p.add_argument("recording", type=Path, help="a --record-pad file")
    p.add_argument("--capture", help="FRAME[,FRAME...] to save, named as the port's --capture names them")
    p.add_argument("--out", type=Path, help="directory for the captures")
    p.add_argument("--until", type=int, help="presented frame to run to")
    p.add_argument("--or", dest="or_bits", action="append", default=[], metavar="ADDRESS:BITS",
                   help="keep these bits set in a retail word, as a --cheat |VALUE entry does (hex)")
    p.add_argument("--cheat", type=Path, metavar="FILE",
                   help="apply the port's --cheat file's writes (FRAME, FRAME-LAST or FRAME+, 8/16/32-bit, "
                        "ADDRESS or [POINTER]+OFFSET), at port frames, every --or-every frames; "
                        "with |VALUE and &~VALUE; watches (?) are skipped")
    p.add_argument("--cast", type=Path, metavar="FILE",
                   help="(--follow) the port's --autopilot file: from its `at` frame, play its queue lines "
                        "as its cast step does, each member's next turn when its command ring opens, instead of "
                        "the recording's presses")
    p.add_argument("--sparring-from", type=int, metavar="FRAME",
                   help="as the port's --sparring-from: --easy-battles until this (port) frame, then the party "
                        "and the enemies held at full HP (implies --easy-battles)")
    p.add_argument("--sturdy-from", type=int, metavar="FRAME",
                   help="as the port's --sturdy-from: --easy-battles until this (port) frame, then the party "
                        "at 9999 HP (maximum too) and the enemies left alone (implies --easy-battles)")
    p.add_argument("--hold", action="append", default=[], metavar="ADDRESS:VALUE",
                   help="keep a retail word at this value, as a plain --cheat word does (hex); "
                        "the port's play runs hold the gold (0x8030BB40) at 0x98967F")
    p.add_argument("--or-every", type=int, default=30, help="frames between --or and --easy-ships writes")
    p.add_argument("--cheat-menu", action="store_true",
                   help="run the port's cheats menu over the recording: hide its input from the game "
                        "and make its random-battle toggles (implied by --no-encounters)")
    p.add_argument("--encounters-from", type=int, metavar="FRAME",
                   help="with --no-encounters, turn random battles back on at this port frame (soak runs)")
    p.add_argument("--no-encounters", action="store_true",
                   help="the menu starts with random battles off, as the port's --no-encounters")
    p.add_argument("--follow", type=Path, metavar="POS_FILE",
                   help="the session's --trace-pos file: drive Dolphin a frame at a time and keep the "
                        "player on that path in the field "
                        "(use with --sync; --capture and --until are port frames)")
    p.add_argument("--follow-limit", type=float, default=FOLLOW_PLACE_LIMIT, metavar="UNITS",
                   help="units off the port's path beyond which the follower leaves the player alone "
                        f"(default {FOLLOW_PLACE_LIMIT:g}: another room, or lost); sailing a sky route "
                        "drifts further in a frame or two of load shift, so a sailed session needs more")
    p.add_argument("--follow-gap", type=float, default=FOLLOW_PLACE_GAP, metavar="UNITS",
                   help="units off the port's path at which the follower places the player "
                        f"(default {FOLLOW_PLACE_GAP:g}); 0 places him, and his heading, every frame, "
                        "which session 41's cabinet door needed")
    p.add_argument("--follow-rng", type=Path, metavar="RNG_FILE",
                   help="--follow: the port run's --trace-rng file; before each port frame, write the "
                        "random state the port had after the frame before (game_rand's lbl_803469A8). "
                        "The game draws 30 to 70 numbers a frame, so a frame of replay drift sends any "
                        "random event (a Moonfish's swim, an enemy's move) another way; session 41's "
                        "follow lost the path at frame 2,550 that way. Leave it off for a comparison of "
                        "random outcomes, or stop it with --follow-rng-until")
    p.add_argument("--follow-rng-until", type=int, metavar="PORT_FRAME",
                   help="--follow-rng: stop writing the random state at this port frame. Pick one "
                        "where the port draws nothing (its --trace-rng state unchanged around it): "
                        "Dolphin's frame starts part-way through the game's, so a last write into a "
                        "battle drawing every frame leaves Dolphin a draw off (Zelos, 2026-11-20)")
    p.add_argument("--follow-rng-at", type=int, nargs="+", metavar="PORT_FRAME",
                   help="--follow-rng: after --follow-rng-until, write the random state again once at each "
                        "of these port frames (quiet ones, as for --follow-rng-until). A scene that runs "
                        "a few frames late in Dolphin (Zelos's turn 5, 7 frames) leaves it short of draws "
                        "an effect makes every frame; a write at the next turn compares that turn from "
                        "the port's state")
    p.add_argument("--rng-break-window", type=int, default=0, metavar="FRAMES",
                   help="(--rng-break) with FRAMES, drop a listed state once the port frame is this far past it: "
                        "the port made that call and Dolphin did not")
    p.add_argument("--rng-break", nargs=2, action="append", metavar=("ADDRESS", "FILE"),
                   help="(--seeds) break at ADDRESS (a function's first instruction) and, at its first hit "
                        "on or after each port frame FILE lists ('PORT_FRAME STATE [ACTOR]' lines, the state "
                        "hex; with ACTOR, the next call whose r3 holds it, or the register ADDRESS:rN names: "
                        "Dolphin can take a round's actions in another order), "
                        "write STATE as rand's state before the call goes on: the port's state at that same "
                        "call, from a trace in the port. A frame-start write can't reach a draw in a frame "
                        "that draws throughout: Zelos computes each round's rolls in the frame its "
                        "7-a-frame effect ends. Repeat it for more functions")
    p.add_argument("--follow-rng-log", type=Path, metavar="FILE",
                   help="--follow: write Dolphin's random state (lbl_803469A8) at each followed frame, "
                        "before --follow-rng writes it, as 'port frame, Dolphin frame, state'")
    p.add_argument("--follow-trace", type=int, nargs=2, metavar=("FIRST", "LAST"),
                   help="print the follower's every frame between these port frames")
    p.add_argument("--sync", type=Path, metavar="PORT_LOG",
                   help="a port run's log with --cheat `ADDRESS ?` watches (tools/oracle/sync_watches.txt): "
                        "line the recording up with Dolphin at each change of those words (loads take other frame counts); "
                        "--capture and --until are then port frames")
    p.add_argument("--watch", action="append", default=[], metavar="ADDRESS:SIZE",
                   help="print these retail bytes (hex address or [POINTER]+OFFSET, decimal size) with the "
                        "frame when they change")
    p.add_argument("--easy-ships", action="store_true",
                   help="hold ship battles as the port's --easy-battles does (party full, enemy at 1 HP, spirit full)")
    p.add_argument("--mash-late", action="store_true",
                   help=f"--follow: once the replay has waited {MASH_LATE_AFTER} frames for a route change or "
                        "a battle's end Dolphin hasn't made, press A every 8 frames until it comes (the "
                        "port's presses for a fight or a dialog ran out first)")
    p.add_argument("--unstick-ai", action="store_true",
                   help="--follow: when the game stops polling the pad in a blank enemy record's AI loop "
                        "(session 37's deck fight), give that program an exit step and go on (Dolphin only)")
    p.add_argument("--easy-battles", action="store_true",
                   help="hold field and ship battles as the port's --easy-battles does (implies --easy-ships)")
    p.add_argument("--save-state", action="append", default=[], metavar="FRAME:PATH",
                   help="save a checkpoint at this port frame: Dolphin's state at PATH "
                        "and the replay's at PATH.json, for --resume")
    p.add_argument("--trace-dvd", type=Path, metavar="FILE",
                   help="(--follow, --seeds) append each disc read as the port's --trace-dvd does, "
                        "with its file's start and length")
    p.add_argument("--trace-break", action="append", default=[], metavar="ADDRESS",
                   help="(--seeds) at each hit of this hex address print r3 to r5 and rand's state, with "
                        "Dolphin's and the port's frame (an AI roll after its rand call: 8014593C)")
    p.add_argument("--resume", type=Path, metavar="PATH",
                   help="start from a --save-state checkpoint instead of where Dolphin is")
    p.add_argument("--invincible-from", type=int, metavar="FRAME",
                   help="as the port's --invincible-from: --easy-battles until this (port) frame, then only "
                        "the party is held in field and ship battles, so enemies keep their HP (implies --easy-battles)")
    p.add_argument("--seeds", type=Path,
                   help="the port's --trace-seeds file: each srand Dolphin makes gets the port's seed, in order")
    p.set_defaults(run=cmd_replay)

    p = sub.add_parser("memory")
    p.add_argument("address", help="retail address, hex")
    p.add_argument("--size", type=int, default=16)
    p.set_defaults(run=cmd_memory)

    p = sub.add_parser("write")
    p.add_argument("address", help="retail address, hex, or [POINTER]+OFFSET (the pointer is read first)")
    p.add_argument("bytes", help="hex bytes in memory order, e.g. 00012345 for a 32-bit 0x12345")
    p.set_defaults(run=cmd_write)

    p = sub.add_parser("sheet")
    p.add_argument("dirs", nargs="+", help="one row per directory of frame PNGs")
    p.add_argument("--out", type=Path, required=True)
    p.add_argument("--columns", type=int, default=6)
    p.set_defaults(run=cmd_sheet)

    p = sub.add_parser("textures")
    p.add_argument("--port", required=True, help="<--dump-textures dir>/texture_dumps")
    p.add_argument("--dolphin", required=True, help="Dolphin's Dump/Textures/GEAE8P")
    p.add_argument("--tolerance", type=int, default=8)
    p.set_defaults(run=cmd_textures)

    args = parser.parse_args()
    return args.run(args)


if __name__ == "__main__":
    sys.exit(main())
