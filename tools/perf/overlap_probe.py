#!/usr/bin/env python3
"""Summarise a SKIES_OVERLAP_PROBE file (src/host/write_barrier.c).

Each line covers frame N: the game's time for frame N+1, frame N's end (mostly the wait for
aurora to read frame N), and when frame N+1 first wrote memory frame N handed aurora. From
those it estimates what pipelining would give: aurora reading frame N while the game runs
frame N+1, with the game waiting for aurora at its first write to that memory (the write
barrier), against the serial frame end the port has now and against an overlap no write
interrupts.

    tools/perf/overlap_probe.py PROBE_FILE [--skip FRAMES]
"""

import argparse
import statistics


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("probe")
    parser.add_argument("--skip", type=int, default=300, help="frames to leave out at the start (boot)")
    args = parser.parse_args()

    rows = []
    with open(args.probe) as handle:
        for line in handle:
            if line.startswith("#") or not line.strip():
                continue
            parts = line.split()
            rows.append(
                {
                    "frame": int(parts[0]),
                    "game": int(parts[1]),
                    "end": int(parts[2]),
                    "fault": int(parts[3]),
                    "kind": parts[4],
                    "faults_game": int(parts[5]),
                    "faults_other": int(parts[6]),
                    "runs": int(parts[7]),
                    "pages": int(parts[8]),
                    "bytes": int(parts[9]),
                    "arm": int(parts[10]),
                    "unguarded": int(parts[11]) if len(parts) > 11 else 0,
                }
            )
    rows = [row for row in rows if row["frame"] > args.skip]
    if not rows:
        print("no frames")
        return

    serial = barrier = ideal = 0
    fractions = []
    kinds = {}
    for row in rows:
        game, end, fault = row["game"], row["end"], row["fault"]
        serial += game + end
        ideal += max(game, end)
        wait = end - fault if 0 <= fault < end else 0
        barrier += max(game + wait, end) + row["arm"]
        if fault >= 0 and game > 0:
            fractions.append(fault / game)
        kinds[row["kind"]] = kinds.get(row["kind"], 0) + 1

    count = len(rows)
    print(f"frames {count} (from {rows[0]['frame']} to {rows[-1]['frame']})")
    print(f"game per frame   median {statistics.median(r['game'] for r in rows)} us")
    print(f"end per frame    median {statistics.median(r['end'] for r in rows)} us")
    print(f"serial           {serial / count:8.0f} us per frame")
    print(f"barrier estimate {barrier / count:8.0f} us per frame ({100 * (serial - barrier) / serial:.1f}% less)")
    print(f"no-write ideal   {ideal / count:8.0f} us per frame ({100 * (serial - ideal) / serial:.1f}% less)")
    print(f"first write kinds {kinds} (m MEM1, o retail image, k disc read, - none)")
    if fractions:
        quantiles = statistics.quantiles(fractions, n=10)
        print("first write, as a fraction of the game's frame: deciles " + " ".join(f"{q:.2f}" for q in quantiles))
    print(f"faults per frame  game {statistics.mean(r['faults_game'] for r in rows):.1f}"
          f" other {statistics.mean(r['faults_other'] for r in rows):.1f}")
    print(f"protected per frame: runs median {statistics.median(r['runs'] for r in rows)}"
          f" pages median {statistics.median(r['pages'] for r in rows)}"
          f" handed KB median {statistics.median(r['bytes'] for r in rows) / 1024:.0f}"
          f" unguarded KB median {statistics.median(r['unguarded'] for r in rows) / 1024:.0f}"
          f" protect us median {statistics.median(r['arm'] for r in rows)}")


if __name__ == "__main__":
    main()
