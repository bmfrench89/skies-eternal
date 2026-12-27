#!/usr/bin/env python3
"""The field's two big dispatch tables for the bench (docs/offline-bench.md), written by meaning into a C file.

    tables.py <out.c>

lbl_802E2888         the map objects' handlers by kind name: config/map_objects.json (the port's own list).
script_opcode_table  the field scripts' commands: the numbers, flags and kinds that the comments in src/game give,
                     and free numbers for the rest. The port's Lua compiler and its script reader look a command's
                     number up in this table at run time, so a table with other numbers runs the port's own scripts.
                     It cannot run a script file of a disc's.
No disc byte is in either.
"""
import glob
import json
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
COMMANDS = 0x10A
FIXED = {"script_cmd_if": 0, "script_cmd_switch": 3, "script_cmd_skip_to_marker": 9, "script_cmd_goto": 0xA,
         "script_cmd_call": 0xB, "script_cmd_return": 0xC, "script_cmd_message_payload": 0x81}


def read(path):
    with open(os.path.join(ROOT, path), encoding="utf-8") as f:
        return f.read()


def command_handlers():
    text = read("src/formats/script_data.c")
    text = text[text.index("handler_layouts[] = {"):]
    return [name for name, _ in re.findall(r'\{(\w+), "([^"]*)"\}', text[:text.index("};")])]


def told_of(names):
    """{handler: (number, flags, kind)}, None where the comment above it does not say."""
    out = {}
    for path in glob.glob("src/game/**/*.c", root_dir=ROOT, recursive=True):
        source = read(path)
        for name in names:
            if name not in source:
                continue
            m = re.search(r"^(?!extern)[\w \*]+\b" + name + r"\([^;]*?\)\s*\{", source, re.M)
            if not m:
                continue
            text = source[max(source.rfind("/* --- 0x", 0, m.start()), 0):m.start()]
            number = (re.findall(r"script_opcode_table\[(0x[0-9A-Fa-f]+)\]", text)
                      or re.findall(r"(?:[Oo]pcode|[Cc]ommand) (0x[0-9A-Fa-f]+)", text))
            flags = re.findall(r"flags (\d)[,)]", text)
            kind = re.findall(r"kind (0x[0-9A-Fa-f]+|\d+)", text)
            out[name] = (int(number[0], 16) if number else None, int(flags[0]) if flags else None,
                         int(kind[0], 0) if kind else None)
    return out


def write(path):
    kinds = {k["index"]: k for k in json.loads(read("config/map_objects.json"))["kinds"]}
    handlers = [h for h in command_handlers() if h != "script_cmd_party_learn"]
    known = told_of(handlers)
    rows, more = {}, {}
    for h in handlers:
        number, flags, kind = known.get(h, (None, None, None))
        number = FIXED.get(h, number)
        if number is not None and number < COMMANDS and number not in rows:
            rows[number] = h
        # A command whose flags the comments do not give gets 0, blocking: the cursor waits for it
        # (docs/field-scripts.md), at worst a tick longer than on the console. A nonzero one parses the next
        # command in the same tick, without end for one that never moves the cursor.
        more[h] = (flags or 0, kind or 0)
    free = [n for n in range(COMMANDS) if n not in rows and n not in (0xD, 0x1D)]
    placed = set(rows.values())
    for h in handlers:
        if h not in placed and h != "script_cmd_undefined":
            rows[free.pop(0)] = h
    out = ["/* written by tools/bench/tables.py */", '#include "harness.h"',
           "typedef struct { char name[16]; void (*handler)(); } KindRow;", "extern KindRow lbl_802E2888[];",
           "typedef struct { s32 flags; u16 kind; u16 pad; int (*handler)(); } OpcodeRow;",
           "extern OpcodeRow script_opcode_table[];"]
    out += [f"extern void {h}();" for h in sorted({k["handler"] for k in kinds.values()})]
    out += [f"extern int {h}();" for h in handlers]
    out += ["void harness_tables(void) {", "    int i;"]
    for i in range(max(kinds) + 1):
        kind = kinds.get(i, {"name": f"(unused {i})", "handler": "pla_default_act_handler"})
        out.append(f'    strncpy(lbl_802E2888[{i}].name, "{kind["name"]}", 16); '
                   f'lbl_802E2888[{i}].handler = {kind["handler"]};')
    out += [f"    lbl_802E2888[{max(kinds) + 1}].name[0] = 0;",
            f"    for (i = 0; i < 0x{COMMANDS:X}; i++) {{",
            "        script_opcode_table[i].flags = 0; script_opcode_table[i].handler = script_cmd_undefined;",
            "    }"]
    for n in sorted(rows):
        row, (flags, kind) = f"script_opcode_table[0x{n:X}]", more[rows[n]]
        out.append(f"    {row}.handler = {rows[n]}; {row}.flags = {flags}; {row}.kind = {kind};")
    with open(path, "w", encoding="utf-8") as f:
        f.write("\n".join([*out, "}"]) + "\n")
    print(len(kinds), "kinds,", len(rows), "commands")


if __name__ == "__main__":
    write(sys.argv[1])
