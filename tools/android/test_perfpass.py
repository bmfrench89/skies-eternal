"""Tests for perfpass.py's analysis, on a made-up session (no device needed)."""
import json
import sys
import tempfile
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import perfpass  # noqa: E402

perfpass.set_package("pass")

TICK = 1000.0 / 29.97
BOOT = 100.0  # the log's clock when frame 1 is shown


def log_line(t, tag, msg, level="I"):
    return "%12.3f  4242  4250 %s %-12s: %s" % (t, level, tag, msg)


def made_up_session(folder, stall_frame=1103, stall_ms=520, load_frame=2000, judder=(2500, 2800), frames=3600,
                    fps=30):
    """A session where frame stall_frame stops the screen, frame load_frame is a load the game
    itself waits 700 ms for, and judder's frames are shown 25 and 42 ms apart instead of 33."""
    folder.mkdir(parents=True, exist_ok=True)
    times = {1: BOOT}
    lines = []
    t = BOOT
    for f in range(2, frames + 1):
        host, virtual = TICK, TICK
        if f == stall_frame:
            host = TICK + stall_ms
        if f == load_frame:
            host = virtual = 700.0
        t += host / 1000.0
        times[f] = t
        lines.append("%d %.1f %.1f" % (f, host, virtual))
    (folder / "frametime.txt").write_text("\n".join(lines) + "\n")

    log = [log_line(BOOT, "skies::vi", "first frame presented 2.1 s after SDL started"),
           log_line(times[5], "skies::cheat", "frame 5: watch 32-bit 0x803475CC = 0x00000006 (cheat.txt:2)"),
           log_line(times[5], "skies::cheat", "frame 5: watch 32-bit 0x80311AC4 = 0x00000001 (cheat.txt:3)"),
           log_line(times[2400], "skies::cheat", "frame 2400: watch 32-bit 0x80311AC4 = 0x00000063 (cheat.txt:3)"),
           log_line(times[stall_frame], "skies::vi", "pace frame %d behind %.1f ms frame end" % (stall_frame, stall_ms)),
           log_line(times[3000], "skies::audio", "frame 3000: the output ran dry", "W"),
           log_line(times[frames], "skies::vi", "ran %d frames; stopping as --frames asked" % frames)]
    (folder / "logcat.txt").write_text("\n".join(log) + "\n")

    # One present a frame, on the 120 Hz grid; in the judder stretch alternately 25 and 41.7 ms.
    vsync = 1e9 / 120
    presents = []
    for f in range(2, frames + 1):
        ns = round(times[f] * 1e9 / vsync) * vsync
        if judder[0] <= f <= judder[1] and f % 2:
            ns -= vsync
        presents.append(int(ns))
    samples = [{"kind": "presents", "t": 0, "vsync_ns": int(vsync), "ns": presents}]
    for i in range(60):
        samples.append({"kind": "slow", "t": i * 2, "mono": BOOT + i * 2, "gpu_busy": 0.5, "gpu_mhz": 500,
                        "gpu_cap_mhz": 680, "gpu_top_mhz": 680, "gpu_c": 60 + i / 10, "cpu_c": 55, "rss_mb": 900 + i,
                        "battery_pct": 90})
    samples.append({"kind": "thermal", "t": 10, "status": 1})
    (folder / "samples.jsonl").write_text("".join(json.dumps(s) + "\n" for s in samples))
    (folder / "meta.json").write_text(json.dumps({"frames": frames, "frames_ran": frames, "outcome": "finished",
                                                  "session": "made-up", "config": "default"}))
    return times


class Analysis(unittest.TestCase):
    def setUp(self):
        self.limits = perfpass.load_config()["thresholds"]
        self.tmp = tempfile.TemporaryDirectory()
        self.folder = Path(self.tmp.name) / "s"

    def tearDown(self):
        self.tmp.cleanup()

    def result(self, **kw):
        made_up_session(self.folder, **kw)
        return perfpass.analyse(self.folder, "made-up", "default", self.limits, 30)

    def kinds(self, result):
        return {(f["kind"], f["severity"]) for f in result["findings"]}

    def test_stall_found_and_load_left_alone(self):
        r = self.result()
        stalls = [f for f in r["findings"] if f["kind"] == "stall"]
        self.assertEqual([f["frame"] for f in stalls], [1103])
        self.assertEqual(stalls[0]["severity"], "fail")
        self.assertNotIn(2000, [s[0] for s in r["stalls"]])

    def test_small_stall_is_a_warning(self):
        r = self.result(stall_ms=80)
        stall = next(f for f in r["findings"] if f["kind"] == "stall")
        self.assertEqual(stall["severity"], "warn")

    def test_judder_named_by_scene(self):
        r = self.result()
        judder = [f for f in r["findings"] if f["kind"] in ("judder", "rate dip")]
        self.assertTrue(any(f["kind"] == "judder" for f in judder), r["findings"])
        self.assertTrue(all(f["scene"] == "world map, route 99" for f in judder if f["kind"] == "judder"))

    def test_steady_session_passes(self):
        r = self.result(stall_ms=0, judder=(0, -1))
        self.assertNotIn("stall", {f["kind"] for f in r["findings"]})
        self.assertNotIn("judder", {f["kind"] for f in r["findings"]})
        self.assertAlmostEqual(r["presented"]["fps"], 29.97, delta=0.1)

    def test_sound_gap_and_scenes(self):
        r = self.result()
        self.assertIn(("sound gaps", "warn"), self.kinds(r))
        names = [s[2] for s in r["segments"]]
        self.assertEqual(names, ["boot and title", "field, route 1", "world map, route 99"])

    def test_card_error_and_a_replay_that_never_played(self):
        made_up_session(self.folder)
        with open(self.folder / "logcat.txt", "a") as f:
            f.write(log_line(BOOT + 30, "aurora::card", "Failed to read 24576 bytes from card", "E") + "\n")
        recorded = Path(self.tmp.name) / "pos21.txt"
        recorded.write_text("".join("%d %.1f 160.0 468.0 0\n" % (1163 + i, 1668.0 + i) for i in range(200)))
        (self.folder / "pos.txt").write_text("389 0.0 0.0 0.0 0\n")
        meta = json.loads((self.folder / "meta.json").read_text())
        meta["recorded_pos"] = str(recorded)
        (self.folder / "meta.json").write_text(json.dumps(meta))
        r = perfpass.analyse(self.folder, "made-up", "default", self.limits, 30)
        self.assertIn(("memory card", "fail"), self.kinds(r))
        self.assertIn(("never played", "fail"), self.kinds(r))
        self.assertNotIn("replay drift", {f["kind"] for f in r["findings"]})
        self.assertTrue(perfpass.play_again(r))

    def test_clocks_the_device_does_not_normally_have(self):
        def session(gold_cap, slow_samples):
            return [{"kind": "slow", "cpu_cap_mhz": [gold_cap, 3187],
                     "cpu_mhz": [2000, 1843 if i < slow_samples else 3187]} for i in range(100)]
        limits = {"cpu_caps_mhz": [2707, 3187]}
        # An idle fastest core alone is a light scene, not a changed device.
        self.assertEqual(perfpass.clock_findings(session(2707, 95), limits), ({"fastest_core_slow_share": 0.95}, []))
        _, findings = perfpass.clock_findings(session(2803, 5), limits)
        self.assertEqual([(f["kind"], f["severity"]) for f in findings], [("device clocks", "warn")])
        self.assertIn("2803/3187 MHz, where this device normally has 2707/3187", findings[0]["what"])
        self.assertEqual(perfpass.clock_findings(session(2803, 5), {})[1], [])  # a device not described

    def test_another_app_in_front(self):
        made_up_session(self.folder)
        with open(self.folder / "samples.jsonl", "a") as f:
            f.write(json.dumps({"kind": "away", "t": 50, "frame": 1500,
                                "top": "topResumedActivity=ActivityRecord{1 u0 io.github.itsendymion.skieseternal/"
                                       ".SkiesActivity t9}"}) + "\n")
        r = perfpass.analyse(self.folder, "made-up", "default", self.limits, 30)
        self.assertIn(("interrupted", "fail"), self.kinds(r))
        self.assertIn("interrupted", perfpass.play_again(r))

    def test_another_apps_crash_is_not_the_games(self):
        made_up_session(self.folder)
        with open(self.folder / "logcat.txt", "a") as f:
            f.write("%12.3f  5151  5160 E %-12s: %s\n" % (BOOT + 40, "AndroidRuntime",
                                                         "FATAL EXCEPTION: Thread-4, Process: com.odin.mapping"))
        r = perfpass.analyse(self.folder, "made-up", "default", self.limits, 30)
        self.assertNotIn("crash", {f["kind"] for f in r["findings"]})

    def test_timeline_maps_frames_both_ways(self):
        times = made_up_session(self.folder)
        events = perfpass.parse_log((self.folder / "logcat.txt").read_text())
        ft = perfpass.parse_frame_times((self.folder / "frametime.txt").read_text())
        tl = perfpass.Timeline(ft, events["anchors"], 3600)
        for f in (2, 1102, 1104, 2500, 3599):
            self.assertAlmostEqual(tl.time_of(f), times[f], delta=0.002)
            self.assertEqual(tl.frame_at(times[f] + 0.001), f)


class Pieces(unittest.TestCase):
    def test_drift(self):
        rec = [(f, float(f), 0.0, 0.0) for f in range(0, 2000, 10)]
        same = list(rec)
        self.assertIsNone(perfpass.drift(rec, same))
        off = [(f, float(f) + (100.0 if f >= 1200 else 0.0), 0.0, 0.0) for f in range(0, 2000, 10)]
        self.assertEqual(perfpass.drift(rec, off), 1200)

    def test_fps_findings(self):
        limits = perfpass.load_config()["thresholds"]
        text = "\n".join([
            log_line(10.0, "skies::fps", "asked Android for 60 pictures a second"),
            log_line(10.0, "skies::fps", "in-between pictures blended by the refresh they are shown in"),
            log_line(20.0, "skies::fps", "150 ticks' in-between pictures: 150 blended at 0.564 on average (0.502 to "
                                         "0.739), 12 made too late for their own refresh or skipped"),
            log_line(30.0, "skies::fps", "of the last 30 ticks 3 came late (the game at 97% speed) and 18 made their "
                                         "in-between pictures too late for their own refresh (the pictures cost more "
                                         "than a tick has): 1 a tick now, the ticks shown as they are", "W"),
        ])
        events = perfpass.parse_log(text)
        found = perfpass.fps_findings(events, 60, None, [[1, 10, "x"]], limits)
        kinds = {f["kind"]: f["severity"] for f in found}
        self.assertEqual(kinds.get("uneven blend"), "fail")
        self.assertEqual(kinds.get("late pictures"), "fail")  # 12 of 150
        self.assertEqual(kinds.get("governor"), "fail")

    def test_lines_logged_as_errors(self):
        text = "\n".join([log_line(5.0, "skies::vi", "[INFO] first frame presented 2.1 s after SDL started", "E"),
                          log_line(6.0, "skies::vi", "[WARNING] pace frame 40 behind 120.0 ms frame end", "E"),
                          log_line(7.0, "skies::vi", "a real error", "E")])
        events = perfpass.parse_log(text)
        self.assertEqual(events["first"], 5.0)
        self.assertEqual(events["pace"], [(40, "behind", 120.0)])
        self.assertEqual(len(events["errors"]), 1)

    def test_resolve_regress_session(self):
        spec = perfpass.resolve({"session": "opening", "to": 3600}, perfpass.load_config())[0]
        self.assertEqual(spec["name"], "opening-to3600")
        self.assertEqual(spec["frames"], 3600)
        self.assertTrue(spec["press"].startswith("600:START"))
        args = perfpass.command_line(spec, {"dir": "/d", "card": "/d/card", "cheat": "/d/cheat.txt"}, "/disc.rvz",
                                     None, ["--widescreen"])
        self.assertIn("--pace", args)
        self.assertEqual(args[-1], "--widescreen")

    def test_a_silent_shell_times_out(self):
        class Local:
            def cmd(self, *args):
                return ["sh"]

        shell = perfpass.Shell(Local())
        self.assertEqual(shell("echo hi").strip(), "hi")
        with self.assertRaises(RuntimeError):
            shell("sleep 5", timeout=1)
        with self.assertRaises(RuntimeError):
            shell("echo again")  # ended, so the link is reopened
        shell.close()

    def test_a_fast_forward_keeps_the_timeline_in_step(self):
        # 3,000 frames of 7 ms that the trace leaves out, then 300 of 33 ms, an anchor each 150.
        times, t = {1: BOOT}, BOOT
        for f in range(2, 3301):
            t += 0.007 if f <= 3000 else 0.033
            times[f] = t
        traced = {f: (33.0, 33.0) for f in range(3001, 3301)}
        line = perfpass.Timeline(traced, [(f, times[f]) for f in [1] + list(range(150, 3301, 150))], 3300)
        self.assertEqual(line.times[1:], sorted(line.times[1:]))
        for f in (700, 2999, 3000, 3001, 3075, 3299):
            self.assertAlmostEqual(line.time_of(f), times[f], places=2)
            self.assertLessEqual(abs(line.frame_at(times[f] + 0.001) - f), 1)

    def test_no_stderr_from_inside_a_pipeline(self):
        class Local:
            def cmd(self, *args):
                return ["sh"]

        shell = perfpass.Shell(Local())
        # Like dumpsys piped into grep -m1: the first command of the pipeline writes to stderr.
        self.assertEqual(shell("echo 'Broken pipe' >&2 | grep -m1 x; true"), "")
        self.assertEqual(shell("[ -d / ] && echo up").split(), ["up"])
        shell.close()

    def test_push_tree_makes_folders_over_the_shell(self):
        calls = []

        class FakeAdb:
            def sh(self, command, **kw):
                calls.append(("sh", command))

            def run(self, *args, **kw):
                calls.append(args)

        with tempfile.TemporaryDirectory() as tmp:
            card = Path(tmp) / "card21"
            (card / "USA" / "Card A").mkdir(parents=True)
            (card / "USA" / "Card A" / "save.gci").write_bytes(b"x")
            perfpass.push_tree(FakeAdb(), card, "/d/s21/card")
        self.assertEqual(calls[0][0], "sh")
        self.assertIn("'/d/s21/card/USA/Card A'", calls[0][1])
        self.assertEqual(calls[1], ("push", str(card / "USA" / "Card A" / "save.gci"), "/d/s21/card/USA/Card A"))
        self.assertEqual(len(calls), 2)  # no push of a folder, which would make one

    def test_find_layer_on_both_androids(self):
        pkg = perfpass.PKG
        thirteen = ["SurfaceView[%s/x.SkiesActivity]@0(BLAST)#123" % pkg,
                    "Background for SurfaceView[%s/x.SkiesActivity]@0#124" % pkg]
        fifteen = ["Bounds for - %s/x.SkiesActivity@0#9" % pkg,
                   "SurfaceView[%s/x.SkiesActivity]@0#130" % pkg,
                   "Background for SurfaceView[%s/x.SkiesActivity]@0#131" % pkg]
        wrapped = ["RequestedLayerState{Surface(name=animation-leash of starting_reveal %s/x)#80 parentId=4}" % pkg,
                   "RequestedLayerState{SurfaceView[%s/x.SkiesActivity](BLAST)#396 parentId=395}" % pkg,
                   "RequestedLayerState{SurfaceView[%s/x.SkiesActivity]#395 parentId=390 relativeParentId=1 z=-2}" % pkg]
        for listing, want, names in ((thirteen, thirteen[0], thirteen), (fifteen, fifteen[1], fifteen),
                                     (wrapped, "SurfaceView[%s/x.SkiesActivity](BLAST)#396" % pkg, wrapped)):
            seen = []
            got = perfpass.find_layer(lambda command: "\n".join(listing) + "\n", seen)
            self.assertEqual(got, want)
            self.assertEqual(seen, names)


if __name__ == "__main__":
    unittest.main()
