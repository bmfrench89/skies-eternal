#!/usr/bin/env python3
"""The same-code check: prove that a commit which only moves code changed no function.

Decision 0021 restructures the game code in steps that must change nothing: the import
of the decomp units, files merged into modules, shared headers. `snapshot` compiles
every game source of a configured build (`cmake --preset units-only` is enough) to
LLVM IR as the front end emits it, before any optimisation pass, splits it into
functions, normalises the names
that carry no meaning (value and block numbers, struct type names, private constants,
metadata) and writes one hash per function and per defined global. `compare` reports
what differs between two snapshots: functions or globals added, removed or changed.

Functions are matched by name, not by file, so moving a function to another file or
merging files is invisible, and a change to its code is not. No pass has run, so two
functions sharing a file compare as they did apart; what differs is what the source
says: a statement, a type, or a declaration the function now sees differently.

    python3 tools/port/samecode.py snapshot build/before.json      # on the old commit
    python3 tools/port/samecode.py snapshot build/after.json       # on the new one
    python3 tools/port/samecode.py compare build/before.json build/after.json

`--diff NAME` on `compare` needs both snapshots taken with `--keep-ir`, and prints the
normalised IR difference of one function.

A merge that also settles declarations (one struct where two files each had their own
view of the same record, one prototype where they disagreed on a pointer type) changes
the front end's IR without changing what the code does. `snapshot --asm` is the check
for those commits: it compares each function's unoptimised machine code, where a field
is its offset and a pointer is a pointer whatever the source called them, together with
its count of volatile reads and writes and of multiply-adds the front end marked for
fusing (neither of which unoptimised x86 code shows; the second is what a misplaced
`#pragma STDC FP_CONTRACT` changes, and an ARM build would act on it). It still
sees every statement, width, sign, offset, call and argument. Take both snapshots the
same way; `compare` refuses a mixed pair. It reads ELF assembly, so it runs on Linux.
Where it reports a function whose arguments are only loaded in another order or widened
by another route (a callee declared once where two files declared it differently),
`--asm --optimised` settles it: such a function is identical there.

A commit that renames helpers private to a source (which config/names.json does not list)
takes the second snapshot with `--renamed FILE`, a JSON object {old name: new name}: the
compiled code is put back under the old names before it is hashed, so only a real change shows.

It reads only source and config, so it runs without a disc. Snapshots hold hashes of
compiled code; keep them under build/.
"""

from __future__ import annotations

import argparse
import difflib
import hashlib
import json
import os
import re
import shlex
import subprocess
import sys
from multiprocessing import Pool
from pathlib import Path

import names
from decomp import REPO_ROOT

DEFAULT_BUILD = REPO_ROOT / "build/units-only"
# The IR as the compiler's front end emits it for optimisation, before any pass runs. A
# function's IR then depends only on its own source and the declarations it sees, not on
# what else shares its file: optimisation passes that look across a file's functions
# (inlining, inferred attributes, constant propagation into statics) would otherwise
# make a merged file differ from its parts.
IR_FLAGS = ["-O2", "-Xclang", "-disable-llvm-passes", "-S", "-emit-llvm", "-g0", "-fno-discard-value-names"]

STRUCT_NAME_RE = re.compile(r"%(?:struct|union)\.[\w.]+")
LOCAL_RE = re.compile(r"%[\w.\-]+")
LABEL_RE = re.compile(r"^([\w.\-]+):", re.MULTILINE)
METADATA_RE = re.compile(r"!\d+|![A-Za-z_.][\w.]*")


def normalise(ir: str) -> str:
    """The module's code with the names that carry no meaning numbered by first use."""
    lines = []
    for line in ir.splitlines():
        if not line or line.startswith((";", "source_filename", "target ", "!", "attributes #")):
            continue
        line = re.sub(r"\s*#\d+", "", line)
        line = re.sub(r",\s*!\w+ !\d+", "", line)
        # A block's `; preds = ...` comment is padded to a column after the block's own
        # name, whose number suffix moves when any other name in the function changes
        # (a renamed field that now collides with a local).
        line = re.sub(r"^([\w.\-]+:)\s+;.*$", r"\1", line)
        lines.append(line)
    text = "\n".join(lines)
    # Struct types: identical layouts under different names are the same code.
    definitions = {}
    for match in re.finditer(r"^(%(?:struct|union)\.[\w.]+) = type (.*)$", text, re.MULTILINE):
        definitions[match.group(1)] = match.group(2)
    text = re.sub(r"^%(?:struct|union)\.[\w.]+ = type .*\n?", "", text, flags=re.MULTILINE)

    def struct(match):
        name = match.group(0)
        return "%T<" + definitions.get(name, "?") + ">"
    for _ in range(4):
        new = STRUCT_NAME_RE.sub(struct, text)
        if new == text:
            break
        text = new
    out = []
    for function in re.split(r"(?m)^(?=define )", text):
        names: dict[str, str] = {}

        def local(match):
            name = match.group(0)
            if name.startswith("%T<"):
                return name
            if name not in names:
                names[name] = f"%v{len(names)}"
            return names[name]

        function = LABEL_RE.sub(lambda m: "%" + m.group(1) + ":", function)
        function = LOCAL_RE.sub(local, function)
        out.append(function)
    return METADATA_RE.sub("", "\n".join(out))


PRIVATE_RE = re.compile(
    r"^(@[\w.$\-]+|@\"[^\"]+\") = (?:private|internal) (?:unnamed_addr )?constant (.*)$", re.MULTILINE)
GLOBAL_RE = re.compile(r"^(@[\w.$\-]+|@\"[^\"]+\") = (.*)$", re.MULTILINE)
DEFINE_RE = re.compile(r"^define (.*?)(@[\w.$\-]+|@\"[^\"]+\")\(", re.MULTILINE)
# clang numbers a second static of the same name in one module: `name.1`.
SUFFIX_RE = re.compile(r"\.\d+$")


def game_commands(build: Path) -> list[tuple[str, list[str]]]:
    """(source, argument list without output, -c and -g) for every source of the build
    under src/: not the test programs (each has its own `main`) or extern/'s libraries."""
    entries = json.loads((build / "compile_commands.json").read_text(encoding="utf-8"))
    commands = []
    for entry in entries:
        if not Path(entry["file"]).resolve().is_relative_to(REPO_ROOT / "src"):
            continue
        args, out, skip = shlex.split(entry["command"]), [], False
        for arg in args:
            if skip:
                skip = False
                continue
            if arg in ("-o", "-c"):
                skip = True
                continue
            if arg == "-g":
                continue
            out.append(arg)
        commands.append((entry["file"], out))
    return commands


def inline_private_constants(ir: str) -> str:
    """Replace each private constant's name with its contents: `@.str.3` in one file and
    `@.str.7` in another are the same string."""
    constants = {m.group(1): m.group(2) for m in PRIVATE_RE.finditer(ir)}
    if not constants:
        return ir
    ir = PRIVATE_RE.sub("", ir)
    names = sorted(constants, key=len, reverse=True)
    pattern = re.compile("|".join(re.escape(name) + r"(?![\w.$\-])" for name in names))
    for _ in range(4):  # a constant table may name another constant
        new = pattern.sub(lambda m: "@K<" + constants[m.group(0)] + ">", ir)
        if new == ir:
            break
        ir = new
    return ir


def functions_of(ir: str) -> tuple[dict[str, str], dict[str, str]]:
    """({function key: normalised IR}, {global name: definition}) of one module."""
    text = normalise(inline_private_constants(ir))
    functions: dict[str, str] = {}
    globals_: dict[str, str] = {}
    pieces = re.split(r"(?m)^(?=define )", text)
    for match in GLOBAL_RE.finditer(pieces[0]):
        name, body = match.group(1), match.group(2)
        if body.startswith(("external ", "extern_weak ")):
            continue
        if body.startswith("internal "):
            name = SUFFIX_RE.sub("", name) + "#" + hashlib.sha1(body.encode()).hexdigest()[:8]
        globals_[name] = body
    for piece in pieces[1:]:
        # Declarations of what the module calls follow its last function; they are not it.
        piece = "\n".join(line for line in piece.splitlines() if line and not line.startswith("declare ")) + "\n"
        match = DEFINE_RE.match(piece)
        if match is None:
            continue
        name = match.group(2)
        if "internal" in match.group(1).split():
            # A static function: two files may each have their own of one name.
            bare = SUFFIX_RE.sub("", name)
            body = piece.replace(name + "(", bare + "(", 1)
            name = bare + "#" + hashlib.sha1(body.encode()).hexdigest()[:8]
            piece = body
        functions[name] = piece
    return functions, globals_


# Without position-independent code a call or an address looks the same whether its
# target is in this file or another.
ASM_FLAGS = ["-O0", "-S", "-g0", "-fno-pic", "-fno-asynchronous-unwind-tables", "-fno-ident"]
# --optimised: what the unoptimised comparison cannot settle. Arguments loaded in another
# order, or a 16-bit value widened by another route, differ unoptimised and are the same
# code optimised. Optimised code depends on what shares a file, so a merged function may
# differ from its parts here without any change: use it on the functions --asm reported.
ASM_OPTIMISED_FLAGS = ["-O2", "-fno-inline", "-S", "-g0", "-fno-pic", "-fno-asynchronous-unwind-tables",
                       "-fno-ident"]
ASM_LABEL_RE = re.compile(r"^([A-Za-z_.$][\w.$]*):")
ASM_LOCAL_RE = re.compile(r"\.L[\w.$]+")
ASM_DROP = (".cfi_", ".p2align", ".size", ".type", ".globl", ".file", ".loc", ".addrsig", ".ident", ".weak",
            ".local", ".comm", ".hidden")
VOLATILE_RE = re.compile(r"\b(load|store) volatile\b")


def asm_functions(asm: str) -> dict[str, str]:
    """{function key: normalised assembly} of one module's unoptimised ELF assembly."""
    if "__TEXT" in asm:
        raise SystemExit("error: samecode --asm reads ELF assembly; run it on Linux")
    in_text = True
    functions: dict[str, list[str]] = {}
    data: dict[str, list[str]] = {}
    exported = set()
    current: list[str] | None = None
    for raw in asm.splitlines():
        line = raw.split("#", 1)[0].rstrip() if '"' not in raw else raw.rstrip()
        stripped = line.strip()
        if not stripped:
            continue
        if stripped.startswith(".globl"):
            exported.add(stripped.split()[1])
        if stripped.startswith((".text", ".section", ".data", ".bss", ".rodata")):
            in_text = stripped.startswith(".text") or stripped.startswith(".section\t.text") \
                or stripped.startswith(".section .text")
            current = None
            continue
        label = ASM_LABEL_RE.match(line)
        if label is not None:
            name = label.group(1)
            if in_text and not name.startswith(".L"):
                current = functions.setdefault(name, [])
                continue
            if not in_text:
                current = data.setdefault(name, [])
                continue
        if stripped.startswith(ASM_DROP) or current is None:
            continue
        current.append(" ".join(stripped.split()))
    # A private constant (a string, a float pool entry, a jump table) is its contents.
    private = {name: "K<" + ";".join(lines) + ">" for name, lines in data.items() if name.startswith(".L")}
    pattern = None
    if private:
        names = sorted(private, key=len, reverse=True)
        pattern = re.compile("|".join(re.escape(name) + r"(?![\w.$])" for name in names))
    result = {}
    for name, lines in functions.items():
        text = "\n".join(lines)
        for _ in range(3):
            if pattern is None:
                break
            new = pattern.sub(lambda m: private[m.group(0)], text)
            if new == text:
                break
            text = new
        numbers: dict[str, str] = {}

        def local(match):
            return numbers.setdefault(match.group(0), f".L{len(numbers)}")
        text = ASM_LOCAL_RE.sub(local, text) + "\n"
        if name not in exported:
            name = SUFFIX_RE.sub("", name) + "#" + hashlib.sha1(text.encode()).hexdigest()[:8]
        result["@" + name] = text
    return result


def _old_names(text: str) -> str:
    """The compiled code under address names, and under the names `--renamed` says were there before."""
    text = names.to_addresses(text)
    path = os.environ.get("SAMECODE_RENAMED")
    if not path:
        return text
    if path not in _RENAMED:
        table = json.loads(Path(path).read_text(encoding="utf-8"))
        back = {new: old for old, new in table.items()}
        if len(back) != len(table):
            raise SystemExit(f"error: {path} gives two names one new name")
        _RENAMED[path] = back
    back = _RENAMED[path]
    return re.sub(r"(?<!\w)[A-Za-z_]\w*", lambda match: back.get(match.group(0), match.group(0)), text)


_RENAMED: dict[str, dict[str, str]] = {}


def _compile_asm(job: tuple[str, list[str]]) -> tuple[str, dict[str, str], dict[str, str], str]:
    source, command = job
    source, ir_functions, globals_, error = _compile(job)
    if error:
        return source, {}, {}, error
    flags = ASM_OPTIMISED_FLAGS if os.environ.get("SAMECODE_OPTIMISED") else ASM_FLAGS
    result = subprocess.run(command + flags + ["-o", "-", "-c", source], capture_output=True, text=True,
                            errors="replace")
    if result.returncode != 0:
        return source, {}, {}, result.stderr[-2000:]
    functions = asm_functions(_old_names(result.stdout))
    for name in functions:
        counts = VOLATILE_RE.findall(ir_functions.get(name, ""))
        functions[name] += f"volatile: {counts.count('load')} reads, {counts.count('store')} writes\n"
        fused = ir_functions.get(name, "").count("@llvm.fmuladd")
        functions[name] += f"fused multiply-adds: {fused}\n"
    return source, functions, globals_, ""


def _compile(job: tuple[str, list[str]]) -> tuple[str, dict[str, str], dict[str, str], str]:
    source, command = job
    result = subprocess.run(command + IR_FLAGS + ["-o", "-", "-c", source], capture_output=True, text=True,
                            errors="replace")
    if result.returncode != 0:
        return source, {}, {}, result.stderr[-2000:]
    # Under address names, so that naming a function or a global (config/names.json) compares as
    # the same code.
    functions, globals_ = functions_of(_old_names(result.stdout))
    return source, functions, globals_, ""


def digest(text: str) -> str:
    return hashlib.sha256(text.encode("utf-8", "replace")).hexdigest()[:20]


def snapshot(build: Path, out: Path, jobs: int, keep_ir: bool, asm: bool = False) -> int:
    commands = game_commands(build)
    functions: dict[str, str] = {}
    globals_: dict[str, str] = {}
    bodies: dict[str, str] = {}
    failed = []
    duplicates = []
    with Pool(jobs) as pool:
        for source, unit_functions, unit_globals, error in pool.imap_unordered(_compile_asm if asm else _compile, commands, chunksize=8):
            if error:
                failed.append((source, error))
                continue
            for name, body in unit_functions.items():
                if name in functions and functions[name] != digest(body):
                    duplicates.append(name)
                functions[name] = digest(body)
                if keep_ir:
                    bodies[name] = body
            for name, body in unit_globals.items():
                globals_[name] = digest(body)
    for source, error in failed[:10]:
        print(f"error: {source} did not compile:\n{error}", file=sys.stderr)
    for name in duplicates[:10]:
        print(f"error: {name} is defined twice with different code", file=sys.stderr)
    if failed or duplicates:
        print(f"samecode: {len(failed)} source(s) failed, {len(duplicates)} conflicting definition(s)",
              file=sys.stderr)
        return 1
    mode = "asm" if asm else "ir"
    if asm and os.environ.get("SAMECODE_OPTIMISED"):
        mode = "asm-optimised"
    data = {"mode": mode, "sources": len(commands), "functions": dict(sorted(functions.items())),
            "globals": dict(sorted(globals_.items()))}
    if keep_ir:
        data["ir"] = bodies
    out.parent.mkdir(parents=True, exist_ok=True)
    out.write_text(json.dumps(data, indent=0) + "\n", encoding="utf-8")
    print(f"samecode: {len(functions)} functions and {len(globals_)} globals from {len(commands)} sources -> {out}")
    return 0


def compare(before: Path, after: Path, diff: str | None) -> int:
    a = json.loads(before.read_text(encoding="utf-8"))
    b = json.loads(after.read_text(encoding="utf-8"))
    if a.get("mode", "ir") != b.get("mode", "ir"):
        raise SystemExit("error: one snapshot was taken with --asm and the other without")
    if diff is not None:
        if "ir" not in a or "ir" not in b:
            raise SystemExit("error: --diff needs both snapshots taken with --keep-ir")
        old, new = a["ir"].get(diff), b["ir"].get(diff)
        if old is None or new is None:
            raise SystemExit(f"error: {diff} is not in both snapshots")
        sys.stdout.writelines(difflib.unified_diff(old.splitlines(True), new.splitlines(True), "before", "after"))
        return 0
    total = 0
    for kind in ("functions", "globals"):
        old, new = a[kind], b[kind]
        removed = sorted(set(old) - set(new))
        added = sorted(set(new) - set(old))
        changed = sorted(name for name in set(old) & set(new) if old[name] != new[name])
        for label, names in (("removed", removed), ("added", added), ("changed", changed)):
            if names:
                shown = ", ".join(names[:12]) + (" ..." if len(names) > 12 else "")
                print(f"{kind} {label}: {len(names)}: {shown}")
            total += len(names)
        print(f"{kind}: {len(set(old) & set(new)) - len(changed)} identical of {len(old)} before, {len(new)} after")
    if total:
        print(f"samecode: {total} difference(s)")
        return 1
    print("samecode: the same code")
    return 0


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    commands = parser.add_subparsers(dest="command", required=True)
    take = commands.add_parser("snapshot", help="hash every function of a configured build")
    take.add_argument("out", type=Path)
    take.add_argument("--build", type=Path, default=DEFAULT_BUILD)
    take.add_argument("--jobs", type=int, default=os.cpu_count())
    take.add_argument("--keep-ir", action="store_true", help="store the normalised IR too, for compare --diff")
    take.add_argument("--optimised", action="store_true",
                      help="with --asm: compare optimised machine code (for the functions --asm reported)")
    take.add_argument("--asm", action="store_true",
                      help="compare unoptimised machine code: for a merge that also settles declarations")
    take.add_argument("--renamed", type=Path, metavar="FILE",
                      help="JSON {old name: new name} of renamed private helpers, undone before hashing")
    check = commands.add_parser("compare", help="report what differs between two snapshots")
    check.add_argument("before", type=Path)
    check.add_argument("after", type=Path)
    check.add_argument("--diff", metavar="NAME", help="print one function's normalised difference")
    args = parser.parse_args()
    if args.command == "snapshot" and args.optimised:
        if not args.asm:
            parser.error("--optimised needs --asm")
        os.environ["SAMECODE_OPTIMISED"] = "1"
    if args.command == "snapshot":
        if args.renamed:
            os.environ["SAMECODE_RENAMED"] = str(args.renamed.resolve())
        return snapshot(args.build, args.out, args.jobs, args.keep_ir, args.asm)
    return compare(args.before, args.after, args.diff)


if __name__ == "__main__":
    sys.exit(main())
