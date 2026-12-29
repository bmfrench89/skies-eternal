#!/usr/bin/env python3
"""Fails on an #include "..." in src/ that names no file of this tree.

tools/checks.sh compiles the game code but not src/features, src/devtools or src/host, which need
aurora's dependencies. A commit moved from one branch to another can so name a header only the
other branch has, pass the checks and build nowhere (2d639d09, 2026-12-27).

    python3 tools/port/includecheck.py check
"""

import re
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
INCLUDE = re.compile(r'^\s*#\s*include\s+"([^"]+)"', re.M)
SOURCES = (".c", ".h", ".cpp", ".hpp", ".cc", ".m", ".mm", ".inc")


def tracked(*paths):
    out = subprocess.run(["git", "ls-files", "-z", "--cached", "--others", "--exclude-standard", "--", *paths],
                         cwd=ROOT, check=True, capture_output=True, text=True).stdout
    return [ROOT / name for name in out.split("\0") if name]


def missing(sources, elsewhere):
    """(source, included name) of each include that is neither beside its source nor, for a name
    that does not step up a folder, at the end of the path of some file in `elsewhere`."""
    tails = set()
    for path in elsewhere:
        parts = path.parts
        tails.update("/".join(parts[i:]) for i in range(max(0, len(parts) - 6), len(parts)))
    found = []
    for source in sources:
        for name in INCLUDE.findall(source.read_text(errors="replace")):
            if not (source.parent / name).is_file() and (name.startswith("..") or name not in tails):
                found.append((source, name))
    return found


def main():
    if sys.argv[1:] != ["check"]:
        sys.exit(__doc__)
    sources = [path for path in tracked("src") if path.suffix in SOURCES and path.is_file()]
    headers = sources + [path for path in (ROOT / "extern").rglob("*.h*") if path.is_file()]
    found = missing(sources, headers)
    for source, name in found:
        print(f"{source.relative_to(ROOT)}: no file for #include \"{name}\"")
    print(f"includecheck: {len(sources)} sources, {len(found)} include(s) that name no file")
    return 1 if found else 0


if __name__ == "__main__":
    sys.exit(main())
