#!/usr/bin/env python3
"""Run the port unattended, and never leave a process behind.

Scripted runs (--press routes, --capture, --cheat) used to be started by hand from
shell scripts, and a run whose script or agent died kept its window, CPU and memory
until someone killed it. This wrapper owns the run instead:

    tools/run/run.py [--build macos-asan] [--name NAME] [--timeout SECONDS] \\
                     [--log FILE] [--window] -- --disc <image> --fast --frames 28400 ...

- The port starts with --background (no Dock icon, no focus, no error dialog) unless
  --window is given.
- The run is recorded in the runs directory (PID file with the wrapper's PID). At
  startup the wrapper kills runs whose wrapper is gone, and an earlier run with the
  same --name.
- It waits while --max-running runs are live (default 3), so agents running in
  parallel do not pile up. A free slot goes to the run that has waited longest: each
  waiting run holds a ticket in the runs directory, dated when it joined the line. A
  ticket whose wrapper is gone or has stopped looking is passed over, and so is one that
  asked for a lower --max-running than the slots now taken.
- --alone is for timings. The run waits its turn; at the front of the line it takes all
  the slots, so that no new run starts, lets the live ones finish, plays by itself and
  gives the slots back. It is killed after --timeout (default 20 minutes, at most 30).
  Several runs in a row, or a script that starts its own runs through this file, go in
  one turn with --alone-command:

    tools/run/run.py --alone-command --name gpu -- python3 tools/perf/gpu_mac.py ...
- The port is killed when the wrapper exits or is signalled, and when it runs past
  --timeout (a hang).
- The log goes to --log (default <runs dir>/<name>.log). Afterwards the wrapper prints
  a summary and exits non-zero when the port did, or when the log has a FATAL or an
  AddressSanitizer report.

    tools/run/run.py --list     live runs and their wrappers, and the line of waiting runs
    tools/run/run.py --reap     kill runs whose wrapper is gone
    tools/run/run.py --stop NAME

On Windows (py -3 tools\\run\\run.py) the port is in a job of the wrapper's that Windows ends with it,
since a wrapper that is killed there gets no signal to act on.
"""

from __future__ import annotations

import argparse
import contextlib
import os
import re
import signal
import subprocess
import sys
import tempfile
import time
from pathlib import Path

WINDOWS = os.name == "nt"
if WINDOWS:
    import ctypes
    import msvcrt
    from ctypes import wintypes
else:
    import fcntl

REPO = Path(__file__).resolve().parents[2]
RUNS = Path(tempfile.gettempdir()) / "skies-eternal-runs" if WINDOWS else Path(f"/tmp/skies-eternal-runs-{os.getuid()}")
GAME = "skies-eternal"  # in the command line (on Windows the program's path) of every process this file may kill
KILL = signal.SIGTERM if WINDOWS else signal.SIGKILL  # os.kill ends a process at once with either
FAILURE = re.compile(rb"\[FATAL: |ERROR: AddressSanitizer|SUMMARY: AddressSanitizer")
# How often a waiting run looks for a slot. Copies of this file from before the line look
# every 5 s and know nothing of tickets: looking more often keeps the line from losing
# every slot to them.
POLL = 2.0
# A waiting wrapper that has not looked for this long (a stopped process, say) is passed
# over until it looks again; it keeps its place.
STALE = 30.0
# A run that plays alone takes this many slots besides its own: the default cap, so that
# copies of this file that don't know --alone see no free slot either.
HOLDS = 3
# It renews them this often, and they count as given back when they are this old.
HOLD_RENEW = 10.0
HOLD_STALE = 60.0
ALONE_TIMEOUT, ALONE_LIMIT = 1200.0, 1800.0
# Set for what --alone-command starts: the PID of the wrapper that holds the slots.
ALONE_ENV = "SKIES_RUN_ALONE"


if WINDOWS:
    kernel32 = ctypes.WinDLL("kernel32", use_last_error=True)
    kernel32.OpenProcess.restype = kernel32.CreateJobObjectW.restype = wintypes.HANDLE
    kernel32.OpenProcess.argtypes = [wintypes.DWORD, wintypes.BOOL, wintypes.DWORD]
    kernel32.CloseHandle.argtypes = [wintypes.HANDLE]
    kernel32.WaitForSingleObject.argtypes = [wintypes.HANDLE, wintypes.DWORD]
    kernel32.QueryFullProcessImageNameW.argtypes = [wintypes.HANDLE, wintypes.DWORD, wintypes.LPWSTR,
                                                    ctypes.POINTER(wintypes.DWORD)]
    kernel32.CreateJobObjectW.argtypes = [ctypes.c_void_p, wintypes.LPCWSTR]
    kernel32.SetInformationJobObject.argtypes = [wintypes.HANDLE, ctypes.c_int, ctypes.c_void_p, wintypes.DWORD]
    kernel32.AssignProcessToJobObject.argtypes = [wintypes.HANDLE, wintypes.HANDLE]
    SYNCHRONIZE, QUERY_LIMITED, STILL_RUNNING = 0x100000, 0x1000, 0x102

    class JobLimits(ctypes.Structure):  # JOBOBJECT_EXTENDED_LIMIT_INFORMATION
        _fields_ = [("times", ctypes.c_int64 * 2), ("flags", wintypes.DWORD), ("working_set", ctypes.c_size_t * 2),
                    ("processes", wintypes.DWORD), ("affinity", ctypes.c_size_t), ("classes", wintypes.DWORD * 2),
                    ("io", ctypes.c_uint64 * 6), ("memory", ctypes.c_size_t * 4)]


def die_with_wrapper(process: subprocess.Popen) -> None:
    """On Windows, put the port in a job that ends when this process does, however it ends."""
    if not WINDOWS:
        return
    job = kernel32.CreateJobObjectW(None, None)  # never closed: Windows closes it as the wrapper ends
    limits = JobLimits(flags=0x2000)  # JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE
    if not (job and kernel32.SetInformationJobObject(job, 9, ctypes.byref(limits), ctypes.sizeof(limits))
            and kernel32.AssignProcessToJobObject(job, int(process._handle))):
        print(f"no job for PID {process.pid} (error {ctypes.get_last_error()}): it outlives a killed wrapper", flush=True)


def remove(path: Path) -> None:
    """Unlink a file of the runs directory. Windows refuses while another wrapper reads it."""
    for _ in range(50):
        try:
            path.unlink(missing_ok=True)
            return
        except PermissionError:
            time.sleep(0.02)


def alive(pid: int) -> bool:
    if WINDOWS:
        handle = kernel32.OpenProcess(SYNCHRONIZE, False, pid)
        state = kernel32.WaitForSingleObject(handle, 0) if handle else 0
        if handle:
            kernel32.CloseHandle(handle)
        return state == STILL_RUNNING
    # A child that exited stays a zombie until it is waited for; that counts as gone.
    result = subprocess.run(["ps", "-o", "stat=", "-p", str(pid)], capture_output=True, text=True)
    state = result.stdout.strip()
    return bool(state) and not state.startswith("Z")


def command_of(pid: int) -> str:
    if WINDOWS:
        handle = kernel32.OpenProcess(QUERY_LIMITED, False, pid)
        path, size = ctypes.create_unicode_buffer(32768), wintypes.DWORD(32768)
        found = handle and kernel32.QueryFullProcessImageNameW(handle, 0, path, ctypes.byref(size))
        if handle:
            kernel32.CloseHandle(handle)
        return path.value if found else ""
    return subprocess.run(["ps", "-o", "command=", "-p", str(pid)], capture_output=True, text=True).stdout.strip()


def runs() -> list[tuple[str, int, int]]:
    """(name, port PID, wrapper PID) of each recorded run."""
    found = []
    for path in sorted(RUNS.glob("*.pid")):
        try:
            port, wrapper = (int(word) for word in path.read_text().split()[:2])
        except (OSError, ValueError):
            continue
        found.append((path.stem, port, wrapper))
    return found


def kill_run(name: str, port: int) -> bool:
    """Kill a recorded run's port process, if it is still the port."""
    remove(RUNS / f"{name}.pid")
    # The PID may have been reused since: only signal a skies-eternal process.
    if not alive(port) or GAME not in command_of(port):
        return False
    os.kill(port, KILL)
    return True


def fresh(name: str) -> bool:
    """Whether a held slot was renewed lately."""
    try:
        return time.time() - (RUNS / f"{name}.pid").stat().st_mtime < HOLD_STALE
    except OSError:
        return False


def reap(quiet: bool = False) -> None:
    for name, port, wrapper in runs():
        if not alive(port) or (port == wrapper and not fresh(name)):
            remove(RUNS / f"{name}.pid")
        elif not alive(wrapper) and kill_run(name, port) and not quiet:
            print(f"killed run {name} (PID {port}); its wrapper {wrapper} is gone", flush=True)


def live() -> list[tuple[str, int, int]]:
    return [run for run in runs() if run[1] != run[2] and alive(run[1])]


def holders() -> set[int]:
    """The wrappers that hold all the slots for a run of their own."""
    return {wrapper for name, port, wrapper in runs() if port == wrapper and fresh(name) and alive(wrapper)}


@contextlib.contextmanager
def queue_lock():
    """One wrapper at a time joins the line, or counts the live runs and starts its own."""
    with open(RUNS / "queue.lock", "w") as lock:
        while WINDOWS:
            try:
                msvcrt.locking(lock.fileno(), msvcrt.LK_NBLCK, 1)
                break
            except OSError:
                time.sleep(0.05)
        if not WINDOWS:
            fcntl.flock(lock, fcntl.LOCK_EX)
        try:
            yield
        finally:
            if WINDOWS:
                lock.seek(0)
                msvcrt.locking(lock.fileno(), msvcrt.LK_UNLCK, 1)


def exists(pid: int) -> bool:
    if WINDOWS:  # os.kill(pid, 0) is a Ctrl+C there
        return alive(pid)
    try:
        os.kill(pid, 0)
    except ProcessLookupError:
        return False
    except PermissionError:
        pass
    return True


def join_line(name: str, max_running: int) -> Path:
    """Take a ticket. Its file name sorts by the time it was taken."""
    ticket = RUNS / f"{time.time_ns():020d}-{os.getpid()}.ticket"
    ticket.write_text(f"{os.getpid()} {max_running} {name}\n")
    return ticket


def waiting_line() -> list[tuple[Path, int, str]]:
    """(ticket, --max-running, name) of each waiting run, the longest wait first. Removes
    the tickets of wrappers that are gone. Call it under queue_lock."""
    waiting = []
    for ticket in sorted(RUNS.glob("*.ticket")):
        try:
            pid, max_running, name = ticket.read_text().rstrip("\n").split(" ", 2)
            looked = ticket.stat().st_mtime
            gone = not exists(int(pid))
            cap = int(max_running)
        except (OSError, ValueError):
            continue
        if gone:
            remove(ticket)
        elif time.time() - looked < STALE:
            waiting.append((ticket, cap, name))
    return waiting


def may_start(ticket: Path) -> bool:
    """Whether a slot is free and nobody ahead in the line can take it. Call it under
    queue_lock, and start the run before letting go."""
    os.utime(ticket)
    if holders():
        return False
    taken = len(live())
    return next((first for first, cap, _ in waiting_line() if taken < cap), None) == ticket


class Alone:
    """The slots a run holds to play alone. A held slot is recorded like a live run whose
    port is the wrapper itself, which any copy of this file counts as taken and which goes
    when the wrapper does."""

    def __init__(self, name: str):
        self.files = [RUNS / f"{name}-holds-slot-{i}.pid" for i in range(1, HOLDS + 1)]
        self.holding = False
        self.quiet = 0

    def hold(self) -> None:
        self.holding = True
        for path in self.files:
            path.write_text(f"{os.getpid()} {os.getpid()}\n")

    def release(self) -> None:
        self.holding = False
        for path in self.files:
            remove(path)

    def may_start(self, ticket: Path) -> bool:
        """Take the slots when the run is at the front of the line; then whether the others
        have finished, seen twice, for one an older copy was just starting. Call it under
        queue_lock."""
        os.utime(ticket)
        if not self.holding and (holders() or waiting_line()[0][0] != ticket):
            return False
        self.hold()
        self.quiet = 0 if live() else self.quiet + 1
        return self.quiet >= 2


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--build", default="macos-release", help="build preset directory under build/, or a binary path")
    parser.add_argument("--name", help="run name (default run-<wrapper PID>); a live run of the same name is killed")
    parser.add_argument("--log", type=Path, help="log file (default <runs dir>/<name>.log)")
    parser.add_argument("--timeout", type=float,
                        help="seconds before a hung run is killed (default 3600; 1200 alone, at most 1800)")
    parser.add_argument("--max-running", type=int, default=3, help="wait while this many runs are live")
    parser.add_argument("--alone", action="store_true", help="play with no other run live, for timings")
    parser.add_argument("--alone-command", action="store_true",
                        help="as --alone, but after -- comes a command, whose own runs start at once")
    parser.add_argument("--window", action="store_true", help="a normal window (no --background)")
    parser.add_argument("--list", action="store_true")
    parser.add_argument("--reap", action="store_true")
    parser.add_argument("--stop", metavar="NAME")
    parser.add_argument("port_args", nargs=argparse.REMAINDER, help="-- then the port's arguments")
    args = parser.parse_args()

    RUNS.mkdir(parents=True, exist_ok=True)
    if args.list:
        for name, port, wrapper in live():
            state = "wrapper live" if alive(wrapper) else "orphaned"
            print(f"{name}: PID {port}, wrapper {wrapper} ({state})")
        with queue_lock():
            waiting = waiting_line()
        for wrapper in holders():
            print(f"wrapper {wrapper} holds the slots, to play alone")
        for place, (ticket, _, name) in enumerate(waiting, 1):
            minutes = (time.time_ns() - int(ticket.name.split("-")[0])) / 60e9
            print(f"waiting {place}: {name}, {minutes:.0f} min")
        return 0
    if args.reap:
        reap()
        return 0
    if args.stop:
        for name, port, _ in runs():
            if name == args.stop:
                print("stopped" if kill_run(name, port) else "not running")
                return 0
        print("no such run")
        return 1

    port_args = args.port_args[1:] if args.port_args[:1] == ["--"] else args.port_args
    if not port_args:
        parser.error("give the port's arguments after --")
    turn = args.alone or args.alone_command
    timeout = args.timeout if args.timeout is not None else ALONE_TIMEOUT if turn else 3600
    if turn and timeout > ALONE_LIMIT:
        parser.error(f"alone, --timeout is at most {ALONE_LIMIT:.0f}")
    binary = Path(args.build)
    if not binary.is_file():
        binary = REPO / "build" / args.build / ("skies-eternal.exe" if WINDOWS else "skies-eternal")
    name = args.name or f"run-{os.getpid()}"
    log = args.log or RUNS / f"{name}.log"

    reap()
    for other, port, _ in runs():
        if other == name and kill_run(other, port):
            print(f"killed the earlier run {name} (PID {port})", flush=True)

    command = [str(binary), *port_args]
    if not args.window and "--background" not in command:
        command.append("--background")
    env, folder = None, REPO
    if args.alone_command:
        command, folder = port_args, None
        env = {**os.environ, ALONE_ENV: str(os.getpid())}
    # A run that --alone-command started has its turn already.
    has_turn = os.environ.get(ALONE_ENV, "") in {str(pid) for pid in holders()}
    alone = Alone(name) if turn and not has_turn else None

    def start() -> subprocess.Popen:
        with open(log, "wb") as out:
            process = subprocess.Popen(command, stdout=out, stderr=subprocess.STDOUT, cwd=folder, env=env,
                                       start_new_session=args.alone_command)
        die_with_wrapper(process)
        if not args.alone_command:
            (RUNS / f"{name}.pid").write_text(f"{process.pid} {os.getpid()}\n")
        return process

    with queue_lock():
        ticket = join_line(name, args.max_running)
    process = None
    try:
        waited = False
        while True:
            with queue_lock():
                if has_turn or (alone.may_start(ticket) if alone else may_start(ticket)):
                    process = start()
                    break
                ahead = [first for first, _, _ in waiting_line()].index(ticket)
            if not waited:
                print(f"waiting: {len(live())} runs live (--max-running {args.max_running}), {ahead} ahead in line"
                      + (", to play alone" if alone else ""), flush=True)
                waited = True
            time.sleep(POLL)
            reap()
    finally:
        remove(ticket)
        if alone and process is None:
            alone.release()
    print(f"run {name}: PID {process.pid}, log {log}", flush=True)

    def stop() -> None:
        if not args.alone_command:
            kill_run(name, process.pid)
        elif process.poll() is None and WINDOWS:
            subprocess.run(["taskkill", "/T", "/F", "/PID", str(process.pid)], capture_output=True)
            process.wait()
        elif process.poll() is None:
            # Its own run.py wrappers stop their ports on SIGTERM.
            os.killpg(process.pid, signal.SIGTERM)
            try:
                process.wait(timeout=10)
            except subprocess.TimeoutExpired:
                os.killpg(process.pid, signal.SIGKILL)
                process.wait()

    def finish(signum, _frame):
        stop()
        sys.exit(128 + signum)

    for sig in (signal.SIGTERM, signal.SIGINT, signal.SIGBREAK if WINDOWS else signal.SIGHUP):
        signal.signal(sig, finish)
    timed_out = False
    company = set()
    deadline = time.monotonic() + timeout
    try:
        while True:
            left = max(0.0, deadline - time.monotonic())
            try:
                status = process.wait(timeout=min(HOLD_RENEW, left) if alone else left)
                break
            except subprocess.TimeoutExpired:
                if alone:
                    alone.hold()
                    if not args.alone_command:
                        company |= {other for other, _, _ in live()} - {name}
                if time.monotonic() >= deadline:
                    timed_out = True
                    if args.alone_command:
                        stop()
                    else:
                        process.kill()
                    status = process.wait()
                    break
    finally:
        stop()
        if alone:
            alone.release()

    failures = [line.decode(errors="replace").strip() for line in open(log, "rb") if FAILURE.search(line)]
    tail = open(log, "rb").read()[-4096:].decode(errors="replace").strip().splitlines()[-1:]
    if timed_out:
        print(f"run {name}: killed after {timeout:.0f} s (hung?)")
    if company:
        print(f"run {name}: not alone, live meanwhile: {', '.join(sorted(company))}")
    print(f"run {name}: exit {status}; {len(failures)} FATAL/AddressSanitizer line(s)")
    for line in failures[:5]:
        print(f"  {line}")
    if tail:
        print(f"  last line: {tail[0]}")
    return 1 if timed_out or status != 0 or failures else 0


if __name__ == "__main__":
    sys.exit(main())
