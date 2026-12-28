#!/usr/bin/env python3
"""The starter shader pipeline cache every download ships (the APK, and since 2.0 the Mac, Windows
and Linux ones), so a new install doesn't draw scenes with objects missing while their pipelines
compile (docs/android.md, "The starter shader cache"; decision 0052).

    tools/android/pipeline_seed.py refresh                    # the committed seed, from this Mac's cache
    tools/android/pipeline_seed.py refresh --from <mac.db> --from <android.db>   # merged
    tools/android/pipeline_seed.py refresh --from <mac.db> --first <new-player.db>  # with what a new player meets first in front
    tools/android/pipeline_seed.py check                      # the committed seed matches this aurora
    tools/android/pipeline_seed.py install --build build/android-arm64-release
    tools/android/pipeline_seed.py write                      # this Mac's cache straight into a build
    tools/android/pipeline_seed.py show <db>                  # rows by shader type and version

Aurora skips a draw whose pipeline is still compiling, and a new install has none compiled.
At startup aurora merges `initial_pipeline_cache.db` (read through SDL, so from the APK's
assets on Android and from beside the game elsewhere) into its own cache and compiles every config in it in the background,
the earliest used first.

The seed holds pipeline configs: the GX state of each pipeline (which TEV inputs and
operations, blend and depth modes, vertex attribute formats), not compiled shaders, not
textures, not anything read from the disc's files. `refresh` merges one or more caches
(an Android device's adds what its settings draw that the Mac's don't), keeps only the
configs of the aurora being built, renumbers the frame each was first used at into its rank (so the
file keeps the order to compile in and nothing about when or how long anyone played),
and rebuilds the file, so nothing deleted survives in its free pages. The result is
committed as assets/starter_pipeline_cache.db; `install` copies it into the
native build's android/assets, which Gradle packages, after `check`; the desktop packages
(platforms/*/) copy it themselves. When aurora changes a
config version the seed's rows no longer load: `check` (in tools/checks.sh) fails, and
`refresh` on the Mac, after playing a little on the new aurora, makes a new one.
"""
import argparse
import os
import re
import shutil
import sqlite3
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
DEFAULT_SOURCE = Path.home() / "Library/Application Support/Skies Eternal/pipeline_cache.db"
SEED_NAME = "initial_pipeline_cache.db"
COMMITTED = ROOT / "assets/starter_pipeline_cache.db"

# ShaderType values (aurora lib/gfx/pipeline_cache.hpp) and the header naming each config version.
VERSIONS = {
    0: ("extern/aurora/lib/gfx/clear.hpp", "ClearPipelineConfigVersion"),
    1: ("extern/aurora/lib/gx/pipeline.hpp", "GXPipelineConfigVersion"),
}
SCHEMA = ("extern/aurora/lib/gfx/pipeline_cache.cpp", "PipelineCacheSchema")
# Below this many GX configs a seed is too thin to help (the Mac's cache held 4,460 on
# 2026-12-09): a refresh from a cache that has barely been played is refused.
MIN_GX_CONFIGS = 1000


def header_value(header, name):
    text = (ROOT / header).read_text()
    m = re.search(rf"{name}\s*=\s*(\d+)", text)
    if not m:
        sys.exit(f"{header}: no {name} (run git submodule update --init?)")
    return int(m.group(1))


def current_versions():
    return {t: header_value(h, n) for t, (h, n) in VERSIONS.items()}


def counts(db):
    con = sqlite3.connect(f"file:{db}?mode=ro", uri=True)
    try:
        return con.execute("SELECT type, config_version, count(*) FROM pipeline_cache GROUP BY 1, 2").fetchall()
    finally:
        con.close()


def show(db):
    for row in counts(db):
        print("type %d, version %d: %d configs" % row)


def read_rows(source, versions):
    """source's configs of the current aurora, {(type, hash): row}, each with its place in
    the source's order of first use as a fraction (0 first, 1 last); and how many it dropped."""
    con = sqlite3.connect(f"file:{source}?mode=ro", uri=True)  # through the WAL, writing nothing
    try:
        rows = con.execute("SELECT type, hash, config_version, config_size, config FROM pipeline_cache "
                           "ORDER BY first_frame_used, type, hash").fetchall()
    finally:
        con.close()
    kept = [r for r in rows if versions.get(r[0]) == r[2]]
    n = max(len(kept) - 1, 1)
    return {(r[0], r[1]): (r, i / n) for i, r in enumerate(kept)}, len(rows) - len(kept)


def first_use(first, versions):
    """{(type, hash): frame} over the caches in first: the earliest frame each config was used at."""
    frames = {}
    for source in first:
        con = sqlite3.connect(f"file:{source}?mode=ro", uri=True)
        try:
            for t, h, v, frame in con.execute("SELECT type, hash, config_version, first_frame_used FROM pipeline_cache"):
                if versions.get(t) == v:
                    frames[(t, h)] = min(frame, frames.get((t, h), frame))
        finally:
            con.close()
    return frames


def make_seed(sources, out, first=()):
    """Merge the sources' configs of the current aurora into out; return (kept, dropped).

    A config in several sources takes the earliest place it has in any of them, so a scene's
    configs keep coming before the next scene's whichever machine played it. The frame each
    was first used at becomes its rank: the order to compile in, and no play times.

    What the caches in first used goes before everything else, in the order they used it. They hold
    runs of a new player's first minutes: a source played for weeks has those spread over its list."""
    out.parent.mkdir(parents=True, exist_ok=True)
    tmp = out.with_name(out.name + ".tmp")
    if tmp.exists():
        tmp.unlink()
    versions = current_versions()
    merged, dropped = {}, 0
    for source in sources:
        rows, d = read_rows(source, versions)
        dropped += d
        for key, (row, place) in rows.items():
            old = merged.get(key)
            if old is not None and old[0][4] != row[4]:
                sys.exit(f"{source}: config {key} differs from the same hash in an earlier source")
            if old is None or place < old[1]:
                merged[key] = (row, place)

    # The first source's file gives the tables and the schema number, emptied and rebuilt.
    con = sqlite3.connect(f"file:{sources[0]}?mode=ro", uri=True)
    con.execute("VACUUM INTO ?", (str(tmp),))
    con.close()
    seed = sqlite3.connect(tmp)
    names = {r[0] for r in seed.execute("SELECT name FROM sqlite_master WHERE type = 'table'")}
    for name in names - {"aurora_schema", "pipeline_cache"}:  # nothing aurora reads from a seed
        seed.execute(f'DROP TABLE "{name}"')
    seed.execute("DELETE FROM pipeline_cache")
    lead = first_use(first, versions)
    ordered = sorted(merged.values(), key=lambda rp: ((0, lead[rp[0][:2]]) if rp[0][:2] in lead else (1, rp[1]),
                                                      rp[0][0], rp[0][1]))
    seed.executemany("INSERT INTO pipeline_cache (type, hash, config_version, config_size, config, first_frame_used) "
                     "VALUES (?, ?, ?, ?, ?, ?)", [(*row, rank) for rank, (row, _) in enumerate(ordered, 1)])
    seed.commit()
    seed.execute("VACUUM")
    seed.close()
    os.replace(tmp, out)
    return len(ordered), dropped


def problems(db):
    """What keeps db from serving the aurora being built, as sentences; empty when it can."""
    if not db.exists():
        return [f"{db.relative_to(ROOT)} is missing"]
    found = []
    con = sqlite3.connect(f"file:{db}?mode=ro", uri=True)
    try:
        schema = header_value(*SCHEMA)
        if not con.execute("SELECT 1 FROM aurora_schema WHERE value = ?", (schema,)).fetchone():
            found.append(f"its schema is not aurora's {schema}")
        versions = current_versions()
        rows = con.execute("SELECT type, config_version, count(*) FROM pipeline_cache GROUP BY 1, 2").fetchall()
        for t, v, n in rows:
            if versions.get(t) != v:
                found.append(f"{n} configs of type {t} are version {v}, aurora's is {versions.get(t)}")
        gx = sum(n for t, v, n in rows if t == 1 and versions.get(t) == v)
        if gx < MIN_GX_CONFIGS:
            found.append(f"it has {gx} GX configs of aurora's version, fewer than {MIN_GX_CONFIGS}")
        frames = con.execute("SELECT count(*), max(first_frame_used) FROM pipeline_cache").fetchone()
        if frames[0] and frames[1] != frames[0]:
            found.append("its first_frame_used values are frame numbers, not ranks (make it with refresh)")
    except sqlite3.Error as e:
        found.append(f"it can't be read: {e}")
    finally:
        con.close()
    return found


def sources(args):
    found = [Path(p).expanduser() for p in (args.source or [str(DEFAULT_SOURCE)])]
    for source in found:
        if not source.exists():
            sys.exit(f"{source}: no such cache (run the game once on this machine, or pass --from)")
    return found


def check(_args):
    found = problems(COMMITTED)
    if found:
        for p in found:
            print(f"{COMMITTED.relative_to(ROOT)}: {p}", file=sys.stderr)
        sys.exit("The starter shader cache doesn't match this aurora: on the Mac, play a few scenes on "
                 "this build, then run tools/android/pipeline_seed.py refresh and commit the result.")
    print(f"{COMMITTED.relative_to(ROOT)}: " + ", ".join("type %d v%d: %d" % r for r in counts(COMMITTED)))


def refresh(args):
    out = Path(args.out).resolve()
    first = [Path(p).expanduser() for p in args.first or []]
    kept, dropped = make_seed([*sources(args), *first], out, first)
    print(f"{out}: {kept} configs ({dropped} of other versions dropped), {out.stat().st_size // 1024} KB")
    if out == COMMITTED:
        found = problems(out)
        if found:
            sys.exit(f"{out.relative_to(ROOT)}: " + "; ".join(found))


def install(args):
    check(args)
    assets = Path(args.build).resolve() / "android" / "assets"
    assets.mkdir(parents=True, exist_ok=True)
    shutil.copyfile(COMMITTED, assets / SEED_NAME)
    print(f"{assets / SEED_NAME}: installed")


def write(args):
    out = Path(args.build).resolve() / "android" / "assets" / SEED_NAME
    kept, dropped = make_seed(sources(args), out)
    print(f"{out}: {kept} configs ({dropped} of other versions dropped), {out.stat().st_size // 1024} KB")
    print("Now package it: gradle -p platforms/android assembleDebug -PskiesNativeBuildDir=" + str(Path(args.build).resolve()))


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = p.add_subparsers(dest="cmd", required=True)
    r = sub.add_parser("refresh", help="make the committed seed from a desktop cache")
    r.add_argument("--from", dest="source", action="append",
                   help="a pipeline_cache.db to merge in (repeat for several; default this Mac's)")
    r.add_argument("--first", action="append",
                   help="a pipeline_cache.db to merge in whose configs go first (runs of the opening, a sail and a first battle)")
    r.add_argument("--out", default=str(COMMITTED), help="where to write the seed")
    sub.add_parser("check", help="the committed seed matches the aurora being built")
    i = sub.add_parser("install", help="copy the committed seed into a native build's APK assets")
    i.add_argument("--build", default=str(ROOT / "build/android-arm64-release"), help="native build folder")
    w = sub.add_parser("write", help="copy a desktop cache straight into a native build's APK assets")
    w.add_argument("--from", dest="source", action="append",
                   help="a pipeline_cache.db to merge in (repeat for several; default this Mac's)")
    w.add_argument("--build", default=str(ROOT / "build/android-arm64-release"), help="native build folder")
    s = sub.add_parser("show", help="count a cache's configs by shader type and version")
    s.add_argument("db")
    args = p.parse_args()
    {"refresh": refresh, "check": check, "install": install, "write": write,
     "show": lambda a: show(a.db)}[args.cmd](args)


if __name__ == "__main__":
    main()
