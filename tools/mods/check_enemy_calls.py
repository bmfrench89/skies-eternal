"""Checks the bundled mods' enemy scripts for a value the game refuses.

Some questions of the enemy script API take only certain values: `chance(11)` to
`chance(91)` in steps of ten, `self.hp_at_most(1/2)`, `(1/4)` and `(1/10)`, and so on
(config/script_api.json, docs/modding/enemy-api.md). Any other value is an error when the
game loads the file, and the game then refuses the whole file: every enemy it changes
falls back to the disc's program. This finds such a value before a run does.

    python3 tools/mods/check_enemy_calls.py [file.lua ...]

With no files it reads assets/mods/*/enemies.lua and the example mod's patches.lua. Only
calls whose argument is a plain number (12, 0x4000, 1/2) are checked; a name
(`status.sleep`) is left to the game. Exits 1 when it finds a refused value.
"""
import glob
import json
import os
import re
import sys
from fractions import Fraction

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..")
API = os.path.join(ROOT, "config", "script_api.json")
DEFAULT_FILES = ["assets/mods/*/enemies.lua", "docs/modding/example-mod/*/patches.lua"]

CALL = re.compile(r"([A-Za-z_][\w.:]*)\(\s*([^()]*?)\s*\)")
NUMBER = re.compile(r"^-?(0[xX][0-9a-fA-F]+|\d+(\.\d+)?)(/(\d+))?$")


def number(text):
    """The value of a plain number (12, 0x4000, 1/2, 0.5) or None."""
    text = text.replace(" ", "")
    m = NUMBER.match(text)
    if not m:
        return None
    head = text.split("/")[0]
    value = Fraction(int(head, 0)) if head.lower().lstrip("-").startswith("0x") else Fraction(head)
    if m.group(4):
        value /= int(m.group(4))
    return value


def allowed_values(api):
    """{call name: set of values} for the on-foot questions and pickers that take a
    fixed number."""
    allowed = {}
    for section in ("tests", "pickers"):
        for entry in api.get(section, []):
            m = CALL.fullmatch(entry.get("lua") or "")
            if not m:
                continue
            value = number(m.group(2))
            if value is not None:
                allowed.setdefault(m.group(1), set()).add(value)
    return allowed


def strip_comments(line):
    """The line without a `--` comment (outside a string)."""
    quote = None
    i = 0
    while i < len(line):
        c = line[i]
        if quote:
            if c == "\\":
                i += 1
            elif c == quote:
                quote = None
        elif c in "\"'":
            quote = c
        elif line.startswith("--", i):
            return line[:i]
        i += 1
    return line


def check_text(text, allowed):
    """[(line number, call, the values it takes)] for each refused value."""
    problems = []
    in_block = False
    for number_, line in enumerate(text.splitlines(), 1):
        if in_block:
            if "]]" in line:
                in_block = False
                line = line.split("]]", 1)[1]
            else:
                continue
        if "--[[" in line:
            line, rest = line.split("--[[", 1)
            in_block = "]]" not in rest
        for m in CALL.finditer(strip_comments(line)):
            name, value = m.group(1), number(m.group(2))
            if name in allowed and value is not None and value not in allowed[name]:
                takes = ", ".join(format_value(v) for v in sorted(allowed[name]))
                problems.append((number_, m.group(0), takes))
    return problems


def format_value(value):
    return str(value.numerator) if value.denominator == 1 else f"{value.numerator}/{value.denominator}"


def main(argv):
    with open(API) as f:
        allowed = allowed_values(json.load(f))
    files = argv or sorted(p for pattern in DEFAULT_FILES for p in glob.glob(os.path.join(ROOT, pattern)))
    bad = 0
    for path in files:
        with open(path, encoding="utf-8") as f:
            for line, call, takes in check_text(f.read(), allowed):
                print(f"{os.path.relpath(path, ROOT)}:{line}: {call}: the game takes only {takes}")
                bad += 1
    print(f"{len(files)} enemy script files, {bad} refused values")
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
