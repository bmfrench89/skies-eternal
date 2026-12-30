"""Tests of run.py with a stand-in for the port: the line of waiting runs, and a run's end on every system."""

import importlib.util
import os
import shlex
import signal
import subprocess
import sys
import tempfile
import time
import unittest
from pathlib import Path

HERE = Path(__file__).resolve().parent
spec = importlib.util.spec_from_file_location("run", HERE / "run.py")
run = importlib.util.module_from_spec(spec)
spec.loader.exec_module(run)

# run.py with its runs directory moved, so that a test never meets the real line.
WRAPPER = """
import importlib.util, sys
from pathlib import Path
spec = importlib.util.spec_from_file_location("run", sys.argv[1])
run = importlib.util.module_from_spec(spec)
spec.loader.exec_module(run)
run.RUNS = Path(sys.argv[2])
run.POLL = 0.05
run.GAME = sys.argv.pop(3)
sys.argv = ["run.py", *sys.argv[3:]]
sys.exit(run.main())
"""

# Notes its start in the order file, then runs until its own stop file appears, or the test's folder is gone: one that a wrapper had
# only just started when the test ended was in no PID file yet, and two ran on for days (Mac, 2026-12-28).
PORT = """#!/bin/sh
echo "$1" >> "$2/order"
while [ -e "$2/order" ] && [ ! -e "$2/stop-$1" ]; do sleep 0.05; done
"""


class EndTest(unittest.TestCase):
    """The port here is this Python, so these run on Windows too."""

    def setUp(self):
        self.folder = tempfile.TemporaryDirectory(ignore_cleanup_errors=True)
        self.root = Path(self.folder.name)
        self.addCleanup(self.folder.cleanup)

    def wrapper(self, name, code, *options):
        return subprocess.Popen([sys.executable, "-c", WRAPPER, str(HERE / "run.py"), str(self.root / "runs"),
                                 "", "--build", sys.executable, "--name", name, *options, "--window", "--", "-c", code],
                                stdout=subprocess.PIPE, text=True)

    def port_of(self, name):
        path, deadline = self.root / "runs" / f"{name}.pid", time.monotonic() + 30
        while time.monotonic() < deadline:
            try:
                return int(path.read_text().split()[0])
            except (OSError, IndexError):
                time.sleep(0.05)
        self.fail(f"{name} did not start")

    def gone(self, pid):
        deadline = time.monotonic() + 10
        while run.alive(pid) and time.monotonic() < deadline:
            time.sleep(0.05)
        return not run.alive(pid)

    def test_the_exit_code_and_the_log_decide(self):
        for code, status in (("print('fine')", 0), ("raise SystemExit(3)", 1), ("print('[FATAL: skies] no')", 1)):
            wrapper = self.wrapper("a", code)
            said, _ = wrapper.communicate(timeout=60)
            self.assertEqual(wrapper.returncode, status, said)

    def test_a_hung_run_is_killed_at_its_time_limit(self):
        wrapper = self.wrapper("hung", "import time; time.sleep(120)", "--timeout", "3")
        port = self.port_of("hung")
        said, _ = wrapper.communicate(timeout=60)
        self.assertIn("killed after", said)
        self.assertTrue(self.gone(port))

    def test_the_next_run_of_a_name_replaces_the_first(self):
        first = self.wrapper("same", "import time; time.sleep(120)")
        port = self.port_of("same")
        second = self.wrapper("same", "print('second')")
        self.assertIn("killed the earlier run", second.communicate(timeout=60)[0])
        self.assertTrue(self.gone(port))
        first.communicate(timeout=60)

    def test_a_killed_wrapper_takes_its_run_along(self):
        wrapper = self.wrapper("orphan", "import time; time.sleep(120)")
        port = self.port_of("orphan")
        wrapper.kill()
        wrapper.communicate()
        if not run.WINDOWS:  # there the next wrapper does it
            self.wrapper("next", "").communicate(timeout=60)
        self.assertTrue(self.gone(port))

    def test_two_wait_in_line(self):
        first = self.wrapper("one", "import time; time.sleep(3)", "--max-running", "1")
        self.port_of("one")
        second = self.wrapper("two", "print('two')", "--max-running", "1")
        self.assertIn("waiting: 1 runs live", second.communicate(timeout=60)[0])
        self.assertEqual((first.wait(), second.returncode), (0, 0))
        first.stdout.close()


@unittest.skipIf(run.WINDOWS, "the stand-in for the port is a shell script")
class LineTest(unittest.TestCase):
    def setUp(self):
        self.folder = tempfile.TemporaryDirectory()
        self.root = Path(self.folder.name)
        self.runs = self.root / "runs"
        self.port = self.root / "skies-eternal"
        self.port.write_text(PORT)
        self.port.chmod(0o755)
        self.wrappers = []

    def tearDown(self):
        for wrapper in self.wrappers:
            if wrapper.poll() is None:
                wrapper.send_signal(signal.SIGCONT)
                wrapper.terminate()
            wrapper.wait()
        for path in self.runs.glob("*.pid"):
            try:
                os.kill(int(path.read_text().split()[0]), signal.SIGKILL)
            except ProcessLookupError:
                pass
        self.folder.cleanup()

    def wrapper(self, name, *options):
        return [sys.executable, "-c", WRAPPER, str(HERE / "run.py"), str(self.runs), "skies-eternal", "--build", str(self.port),
                "--name", name, *options, "--", name, str(self.root)]

    def start(self, name, cap=1, options=()):
        wrapper = subprocess.Popen(self.wrapper(name, "--max-running", str(cap), *options), stdout=subprocess.DEVNULL)
        self.wrappers.append(wrapper)
        self.wait(lambda: name in self.order() or any(name in t.read_text().split() for t in self.tickets()))
        return wrapper

    def stop(self, name):
        (self.root / f"stop-{name}").touch()

    def tickets(self):
        return sorted(self.runs.glob("*.ticket"))

    def order(self):
        path = self.root / "order"
        return path.read_text().split() if path.exists() else []

    def wait(self, condition):
        deadline = time.monotonic() + 20
        while time.monotonic() < deadline:
            try:
                if condition():
                    return
            except FileNotFoundError:
                pass  # a ticket went while it was being read
            time.sleep(0.02)
        self.fail(f"timed out; started so far: {self.order()}")

    def test_the_longest_wait_starts_first(self):
        names = ["a", "b", "c", "d", "e"]
        for name in names:
            self.start(name)
        for count, name in enumerate(names, 1):
            self.wait(lambda: len(self.order()) == count)
            self.assertEqual(self.order(), names[:count])
            self.stop(name)
        self.wait(lambda: not self.tickets())

    def test_a_killed_wrapper_loses_its_place(self):
        self.start("a")
        killed = self.start("b")
        self.start("c")
        killed.kill()
        killed.wait()
        self.stop("a")
        self.wait(lambda: self.order() == ["a", "c"])
        self.assertEqual(self.tickets(), [])

    def test_a_lower_cap_does_not_hold_up_the_line(self):
        self.start("a", cap=2)
        self.start("alone", cap=1)
        self.start("b", cap=2)
        self.wait(lambda: self.order() == ["a", "b"])
        self.stop("a")
        self.stop("b")
        self.wait(lambda: self.order() == ["a", "b", "alone"])

    def test_the_cap_holds_when_runs_arrive_together(self):
        self.start("a")
        waiting = [subprocess.Popen(self.wrapper(f"n{i}", "--max-running", "3"), stdout=subprocess.DEVNULL)
                   for i in range(8)]
        self.wrappers += waiting
        self.wait(lambda: len(self.order()) == 3 and len(self.tickets()) == 6)
        time.sleep(0.5)
        self.assertEqual(len(self.order()), 3)
        self.assertEqual(len(list(self.runs.glob("*.pid"))), 3)

    def held(self):
        return list(self.runs.glob("*-holds-slot-*.pid"))

    def test_an_alone_run_waits_for_the_others_and_holds_up_the_line(self):
        self.start("a", cap=3)
        self.start("b", cap=3)
        self.start("alone", cap=3, options=["--alone"])
        self.start("c", cap=3)
        self.wait(self.held)
        time.sleep(0.5)
        self.assertEqual(self.order(), ["a", "b"])  # a slot is free, and nobody takes it
        self.stop("a")
        time.sleep(0.5)
        self.assertEqual(self.order(), ["a", "b"])
        self.stop("b")
        self.wait(lambda: self.order() == ["a", "b", "alone"])
        time.sleep(0.5)
        self.assertEqual(self.order(), ["a", "b", "alone"])
        self.stop("alone")
        self.wait(lambda: self.order() == ["a", "b", "alone", "c"])
        self.assertEqual(self.held(), [])

    def test_an_alone_run_waits_its_turn(self):
        self.start("a")
        self.start("b")
        self.start("alone", options=["--alone"])
        time.sleep(0.5)
        self.assertEqual(self.held(), [])  # not while b is before it; once b has started it may hold the slots at any moment
        self.stop("a")
        self.wait(lambda: self.order() == ["a", "b"])
        self.stop("b")
        self.wait(lambda: self.order() == ["a", "b", "alone"])

    def test_a_killed_alone_wrapper_gives_the_slots_back(self):
        self.start("a", cap=3)
        alone = self.start("alone", cap=3, options=["--alone"])
        self.start("b", cap=3)
        self.wait(self.held)
        alone.kill()
        alone.wait()
        self.wait(lambda: self.order() == ["a", "b"])

    def test_an_alone_run_ends_at_its_time_limit(self):
        alone = self.start("alone", options=["--alone", "--timeout", "1"])
        self.start("b")
        self.wait(lambda: self.order() == ["alone", "b"])
        self.assertEqual(alone.wait(), 1)
        self.assertEqual(self.held(), [])

    def test_an_alone_command_starts_its_runs_at_once(self):
        script = self.root / "timings.sh"
        script.write_text("".join(f"{shlex.join(self.wrapper(name))}\n" for name in ("one", "two")))
        self.start("a", cap=3)
        timings = subprocess.Popen(
            [sys.executable, "-c", WRAPPER, str(HERE / "run.py"), str(self.runs), "skies-eternal", "--name", "timings",
             "--alone-command", "--", "/bin/sh", str(script)], stdout=subprocess.DEVNULL)
        self.wrappers.append(timings)
        self.wait(self.held)
        self.start("b", cap=3)
        self.stop("a")
        self.stop("one")
        self.wait(lambda: self.order() == ["a", "one", "two"])
        self.stop("two")
        self.wait(lambda: self.order() == ["a", "one", "two", "b"])
        self.assertEqual(timings.wait(), 0)

    def test_an_alone_command_stops_its_runs_at_its_time_limit(self):
        timings = subprocess.Popen(
            [sys.executable, "-c", WRAPPER, str(HERE / "run.py"), str(self.runs), "skies-eternal", "--name", "timings",
             "--timeout", "2", "--alone-command", "--", *self.wrapper("one")], stdout=subprocess.DEVNULL)
        self.wrappers.append(timings)
        self.wait(lambda: self.order() == ["one"])
        port = int((self.runs / "one.pid").read_text().split()[0])
        self.assertEqual(timings.wait(), 1)
        self.assertFalse(run.alive(port))
        self.assertEqual(self.held(), [])

    def test_a_wrapper_that_stopped_looking_is_passed_over(self):
        self.runs.mkdir()
        run.RUNS = self.runs
        first = run.join_line("first", 3)
        second = self.runs / f"{time.time_ns():020d}-1.ticket"
        second.write_text(f"{os.getpid()} 3 two words\n")
        self.assertEqual([name for _, _, name in run.waiting_line()], ["first", "two words"])
        old = time.time() - run.STALE - 5
        os.utime(first, (old, old))
        self.assertEqual([name for _, _, name in run.waiting_line()], ["two words"])
        self.assertTrue(run.may_start(first))  # looking again gives it its place back
        self.assertFalse(run.may_start(second))


if __name__ == "__main__":
    unittest.main()
