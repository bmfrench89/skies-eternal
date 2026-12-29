#!/usr/bin/env python3
"""Find calls an optimised build would rewrite into the wrong arguments.

A source may call a function through a cast to another function type:

    ((void (*)(f32, s32, s32))fn_800E88FC)(depth, row, item);

where the definition is `void fn_800E88FC(int row, s32 item, f32 depth)`. While the
definition is in another file this works on the hosts we build for: floats and integers
travel in separate registers, so each value arrives whatever the order. Once the
definition is in the same file, the optimiser turns the call into a direct call of the
definition's type and converts each argument *by position*, reusing the bits where the
two types have the same size (a float for an s32, a double for a pointer). Every
argument then lands in the wrong parameter. The same-code check compares code before
optimisation and does not see it (lessons-learned, "A call through a cast to a function
in the same file").

A declaration in the same file is enough for clang 18 (the Linux and Steam Deck
build's compiler): it converts a cast call to the declared type in the same way, where
the Mac's Apple clang leaves the call alone. GXSetFog called through a cast that put
the colour second, in a file declaring it with the colour last, fogged the Deck's
whole field (lessons-learned, "x86-64 and clang 18 on the Steam Deck").

`check` compiles every game source of a configured build to unoptimised IR and fails on
each call to a function defined or declared in the same source whose argument types
differ from that definition's or declaration's in a way the optimiser can convert in
place. Fix one by calling the function directly with its arguments in the definition's
order, and give the source's declaration the definition's parameters.

    python3 tools/port/callcheck.py check [--build build/units-only] [--all]

`--all` also lists the calls that disagree with their definition but cannot be
converted in place (another size or count), which stay as they were.

It also fails on a call, in any source, whose arguments are integers and floats in
another interleaving than the definition's parameters, wherever the definition is.
System V x86-64, arm64 and the GameCube's PowerPC number the integer and the float
registers apart, so such a call works there; Windows x64 gives argument N the Nth
register of either kind (RCX/XMM0, RDX/XMM1, R8/XMM2, R9/XMM3, then the stack), so the
callee reads the wrong values. A cast of sprite_group_emit_to_ring_logo with its
pointer moved before the floats crashed 1.0.0 on Windows at the title (lessons-learned,
"Windows x64 numbers argument registers by position"). Fix one by declaring the callee
as defined and passing the arguments in the definition's order: integers and floats each
keep their own order, so System V and arm64 load the same registers as before.

Two width rules come with it, both Windows-only hazards. From the fifth argument on Windows
x64 uses the stack, where a caller passing a 32-bit integer writes 4 of the slot's 8 bytes:
a pointer or 64-bit parameter there reads garbage above them (System V and arm64 still use
registers, which a 32-bit write clears). And Windows leaves the bits of an 8- or 16-bit
argument above its width undefined, where clang's System V and arm64 callers extend it: a
callee that reads that parameter wider, in any use, without narrowing it first (decision
0013) reads garbage. One narrowed use does not clear the others: script_slot_object_post
stored `(u16)identifier` but posted `identifier` whole, and froze Rixis's platforms. Fix either by declaring the definition's type, casting the argument to the old
narrow type where it is wider (`(u8)value`), so System V passes the same value as before.
NARROW_SAFE lists callees that only read the low bits, with why.
"""

from __future__ import annotations

import argparse
import re
import subprocess
import sys
from multiprocessing import Pool
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from samecode import IR_FLAGS, game_commands  # noqa: E402

ROOT = Path(__file__).resolve().parents[2]
DEFINE_RE = re.compile(r"^define [^@\n]*@([\w.$]+)\((.*)\)[^()\n]*\{$", re.MULTILINE)
DECLARE_RE = re.compile(r"^declare [^@\n]*@([\w.$]+)\((.*)\)[^()\n]*$", re.MULTILINE)
CALL_RE = re.compile(r"\bcall [^@\n]*?@([\w.$]+)\((.*)\)(?:[^()\n]*)$", re.MULTILINE)
TYPE_RE = re.compile(r"^(ptr|float|double|x86_fp80|fp128|i\d+|%[\w.$\-\"]+|\{.*?\}|\[.*?\]|<.*?>|metadata|\.\.\.)")
# Same-size groups the optimiser converts between by reusing the bits (the host is
# 64-bit: a pointer is eight bytes).
BITS = {"float": 32, "i32": 32, "double": 64, "i64": 64, "ptr": 64}
CLASS = {"float": "f", "double": "f", "i32": "i", "i64": "i", "ptr": "i"}


def split_arguments(text: str) -> list[str]:
    parts, depth, start = [], 0, 0
    for index, char in enumerate(text):
        if char in "([{<":
            depth += 1
        elif char in ")]}>":
            depth -= 1
        elif char == "," and depth == 0:
            parts.append(text[start:index])
            start = index + 1
    tail = text[start:].strip()
    if tail:
        parts.append(tail)
    return parts


def types_of(text: str) -> list[str]:
    types = []
    for part in split_arguments(text):
        match = TYPE_RE.match(part.strip())
        types.append(match.group(1) if match else part.strip().split(" ")[0])
    return types


def verdict(arguments: list[str], parameters: list[str]) -> str | None:
    """None when the call agrees with the definition; "converted" when the optimiser
    rewrites it in place and a value changes register class; else "kept"."""
    if arguments == parameters:
        return None
    if parameters and parameters[-1] == "...":
        return None
    if len(arguments) < len(parameters):
        return "kept"
    crossed = False
    for argument, parameter in zip(arguments, parameters):
        if argument == parameter:
            continue
        if BITS.get(argument) is None or BITS.get(argument) != BITS.get(parameter):
            return "kept"
        if CLASS[argument] != CLASS[parameter]:
            crossed = True
    return "converted" if crossed else "kept"


def calls_of(ir: str) -> list[tuple[str, str, list[str], list[str], str]]:
    """(caller, callee, argument types, parameter types, verdict) for each call that
    disagrees with a definition or declaration in the same module."""
    definitions = {m.group(1): types_of(m.group(2)) for m in DECLARE_RE.finditer(ir)}
    definitions.update({m.group(1): types_of(m.group(2)) for m in DEFINE_RE.finditer(ir)})
    found = []
    caller = "?"
    for line in ir.splitlines():
        match = DEFINE_RE.match(line)
        if match:
            caller = match.group(1)
            continue
        match = CALL_RE.search(line)
        if not match or match.group(1) not in definitions:
            continue
        arguments = types_of(match.group(2))
        parameters = definitions[match.group(1)]
        result = verdict(arguments, parameters)
        if result:
            found.append((caller, match.group(1), arguments, parameters, result))
    return found


def register_class(type_: str) -> str:
    """'f' for a value Windows x64 passes in an XMM register, 'i' for one in a general one."""
    return "f" if type_ in ("float", "double", "x86_fp80", "fp128", "half") or type_.startswith("<") else "i"


PARAM_NAME_RE = re.compile(r"%([\w.\-]+)$")
LOAD_PARAM_RE = re.compile(r"(%[\w.\-]+) = load i32, ptr %([\w.\-]+)\.addr\b")
STORE_PARAM_RE = re.compile(r"^\s*store i32 ([^,]+), ptr %([\w.\-]+)\.addr\b")
TRUNC_RE = re.compile(r"= trunc i32 (%[\w.\-]+) to i(\d+)")
MASK_RE = re.compile(r"= and i32 (%[\w.\-]+), (\d+)$")
VALUE_RE = re.compile(r"%[\w.\-]+")


def narrowed_parameters(body: list[str], names: list) -> dict[int, int]:
    """{position: width} of the 32-bit parameters a function's body reads only through a
    narrowing (a cast or a mask), or narrows in place before anything else reads them.
    One use of the whole value anywhere is enough to leave a parameter out: reading
    `(u16)identifier` in one place and passing `identifier` on in another is what sent
    Rixis's platform request to actor 0xFFFFFFFF on Windows."""
    loads: dict[str, int] = {}
    widths: dict[int, int] = {}
    whole: set[int] = set()
    replaced: set[int] = set()
    blocks = 0
    for line in body:
        if re.match(r"[\w.\-]+:", line):
            blocks += 1
            continue
        line = line.split(", !", 1)[0].rstrip()
        load = LOAD_PARAM_RE.search(line)
        if load and load.group(2) in names:
            position = names.index(load.group(2)) + 1
            if position not in replaced:
                loads[load.group(1)] = position
            continue
        store = STORE_PARAM_RE.match(line)
        if store and store.group(2) in names and store.group(1) != "%" + store.group(2) and blocks <= 1:
            # `value = (u16)value;` in the first block: every later read is of the new value.
            replaced.add(names.index(store.group(2)) + 1)
        trunc, mask = TRUNC_RE.search(line), MASK_RE.search(line)
        if trunc and trunc.group(1) in loads:
            width, position = int(trunc.group(2)), loads[trunc.group(1)]
        elif mask and mask.group(1) in loads:
            width, position = int(mask.group(2)).bit_length(), loads[mask.group(1)]
        else:
            whole.update(loads[value] for value in VALUE_RE.findall(line) if value in loads)
            continue
        widths[position] = max(width, widths.get(position, 0))
    return {position: width for position, width in sorted(widths.items()) if position not in whole}


def linkage_of(ir: str) -> tuple[dict[str, tuple], list[tuple[str, str, list[str]]]]:
    """The module's definitions (name: (internal, parameter types, {position: width the
    body narrows that 32-bit parameter to, wherever it reads it})), its declarations (internal None),
    and every call (caller, callee, argument types) to a function by name."""
    definitions = {}
    for match in DECLARE_RE.finditer(ir):
        definitions[match.group(1)] = (None, types_of(match.group(2)), {})
    calls = []
    caller = "?"
    names: list = []
    body: list[str] = []
    for line in ir.splitlines():
        match = DEFINE_RE.match(line)
        if match:
            caller = match.group(1)
            parameters = split_arguments(match.group(2))
            names = [(PARAM_NAME_RE.search(p.strip()) or [None, None])[1] for p in parameters]
            body = []
            definitions[caller] = (" internal " in line.split("@", 1)[0] + " ", types_of(match.group(2)), {})
            continue
        if line == "}" and caller in definitions:
            definitions[caller][2].update(narrowed_parameters(body, names))
            body = []
            continue
        body.append(line)
        match = CALL_RE.search(line)
        if match and not match.group(1).startswith("llvm."):
            calls.append((caller, match.group(1), types_of(match.group(2))))
    return definitions, calls


def class_mismatch(arguments: list[str], parameters: list[str]) -> bool:
    """Whether the call puts an integer where the definition has a float, or the reverse,
    at any position both have: what Windows x64 passes in the wrong register."""
    if "..." in parameters or "..." in arguments:
        return False
    return any(register_class(a) != register_class(p) for a, p in zip(arguments, parameters))


# Windows x64 passes the fifth argument and those after it on the stack, where a caller
# that declares an 8-, 16- or 32-bit integer writes only those bytes of the 8-byte slot.
# System V and arm64 pass the fifth and sixth integers in registers, which a 32-bit
# write clears, so a pointer parameter there still reads a clean 0.
STACK_FROM = 5
NARROW = {"i1", "i8", "i16", "i32"}
WIDE = {"i64", "ptr"}


def width_mismatch(arguments: list[str], parameters: list[str]) -> list[int]:
    """1-based positions from the fifth on where the call passes a narrow integer for a
    64-bit parameter (a pointer or a 64-bit integer)."""
    if "..." in parameters or "..." in arguments:
        return []
    return [k + 1 for k, (a, p) in enumerate(zip(arguments, parameters))
            if k + 1 >= STACK_FROM and a in NARROW and p in WIDE]


# Windows x64 leaves the bits of an 8- or 16-bit argument above its width undefined; System V
# and arm64 callers (as clang compiles them) and PowerPC ones extend it to 32. A callee that
# reads the parameter as 32 bits without narrowing it on entry (decision 0013) reads garbage
# there on Windows: GXBegin's primitive declared u8 crashed the opening's first dialogue.
NARROW_WIDTH = {"i1": 1, "i8": 8, "i16": 16}
NARROW_SAFE = {
    # Callees that read only the low bits of the parameter, or pass it on to one that narrows it.
    "fn_802832E8": "sndSin masks its angle with 0xFFF",
    "fn_8026DDC8": "seqGetMIDIPriority indexes with (u8) of both",
    "fn_802841E4": "hwGetStreamPlayBuffer passes the handle to fn_80284F94, which narrows it to u8",
    "fn_8026DC0C": "sndSeqSpeed passes the speed to fn_80267A20, which narrows it to u16",
    "battle_character_action_archive_exists": "passes both to battle_character_action_archive_name, which narrows them",
    "battle_model_apply_palette_colour": "passes the index to battle_palette_colour, which narrows it to s8",
    "moonberry_screen_slide_list": "its first parameter is unused",
}
SDK_DEFINITION_RE = re.compile(r"^(?:static\s+)?[A-Za-z_][\w \t*]*?\b([A-Za-z_]\w*)\s*\(([^)]*)\)\s*\{", re.MULTILINE)
SDK_NARROW = {"u8": 8, "s8": 8, "u16": 16, "s16": 16, "GXBool": 8, "char": 8, "unsigned char": 8,
              "signed char": 8, "short": 16, "unsigned short": 16, "bool": 8, "_Bool": 8}


def sdk_definitions() -> dict[str, list[tuple[int, int | None]]]:
    """The SDK and host functions the game calls (src/sdk, src/host, not compiled by the
    units-only build): each parameter's width and the width the body narrows it to."""
    found: dict[str, list[tuple[int, int | None]]] = {}
    for path in sorted(list((ROOT / "src/sdk").rglob("*.c")) + list((ROOT / "src/host").rglob("*.c"))):
        sdk_definitions_in(path.read_text(encoding="utf-8", errors="replace"), found)
    return found


def sdk_definitions_in(text: str, found: dict[str, list[tuple[int, int | None]]]) -> None:
    """Adds the definitions in one source's text to `found` (see sdk_definitions)."""
    for match in SDK_DEFINITION_RE.finditer(text):
        if match.group(1) in ("if", "while", "for", "switch", "return", "sizeof"):
            continue
        params = [p.strip() for p in match.group(2).split(",")]
        if params in ([""], ["void"]) or "..." in params:
            continue
        end = text.find("\n}", match.end())
        body = text[match.end():min(end if end >= 0 else len(text), match.end() + 1500)]
        widths = []
        for param in params:
            words = re.sub(r"\b(const|volatile)\b", " ", param).split()
            name = words[-1].lstrip("*") if words else ""
            width = 64 if "*" in param or "(" in param else SDK_NARROW.get(" ".join(words[:-1]), 32)
            # (GXBool) alone is not a narrowing: GXBool is bool on the host, and converting
            # an int to bool tests all 32 bits (the Windows red tint, GXCopyTex's clear).
            narrows = re.search(r"\(\s*(u8|s8|u16|s16|unsigned char|signed char|unsigned short|short|char)"
                                r"\s*\)\s*" + re.escape(name) + r"\b", body)
            widths.append((width, SDK_NARROW[narrows.group(1)] if narrows else None))
        found.setdefault(match.group(1), widths)


def narrow_mismatch(arguments: list[str], parameters: list[tuple[int, int | None]]) -> list[int]:
    """1-based positions where the call passes an 8- or 16-bit integer for a wider parameter
    that the callee does not narrow on entry to that width or less."""
    found = []
    for k, (argument, (width, narrows)) in enumerate(zip(arguments, parameters)):
        bits = NARROW_WIDTH.get(argument)
        if bits is not None and width > bits and (narrows is None or narrows > bits):
            found.append(k + 1)
    return found


IR_WIDTH = {"i1": 1, "i8": 8, "i16": 16, "i32": 32, "i64": 64, "ptr": 64}


def _compile(job: tuple[str, list[str]]):
    source, command = job
    result = subprocess.run(command + IR_FLAGS + ["-o", "-", "-c", source], capture_output=True, text=True,
                            errors="replace")
    if result.returncode != 0:
        return source, [], ({}, []), result.stderr[-2000:]
    return source, calls_of(result.stdout), linkage_of(result.stdout), ""


def position_mismatches(linkage: dict[str, tuple[dict, list]], sdk: dict | None = None) -> list[str]:
    """Calls whose integer and float arguments interleave otherwise than the definition's
    parameters, with the definition in any source (a static one only in its own); that
    pass a narrow integer where the callee reads more; or a 32-bit one where Windows reads a
    64-bit one from the stack."""
    sdk = sdk_definitions() if sdk is None else sdk
    public = {}
    public_narrowed = {}
    declared: dict[str, list[list[str]]] = {}
    for source, (definitions, _) in linkage.items():
        for name, (internal, parameters, narrowed) in definitions.items():
            if internal is None:
                declared.setdefault(name, []).append(parameters)
            elif not internal:
                public[name] = parameters
                public_narrowed[name] = (internal, parameters, narrowed)
    found = []
    for source, (definitions, calls) in linkage.items():
        for caller, callee, arguments in calls:
            local = definitions.get(callee)
            parameters = local[1] if local and local[0] is not None else public.get(callee)
            if parameters is not None and class_mismatch(arguments, parameters):
                shape = "".join(register_class(t) for t in arguments)
                want = "".join(register_class(t) for t in parameters)
                found.append(f"{source}: {caller} calls {callee} with integers and floats as {shape}; "
                             f"it is defined {want}")
            # Narrow integers: against the definition, or the SDK's.
            if callee not in NARROW_SAFE:
                if parameters is not None and "..." not in parameters:
                    narrowed = (local if local and local[0] is not None else public_narrowed.get(callee, (0, 0, {})))[2]
                    views = [(IR_WIDTH.get(t, 64), narrowed.get(k + 1)) for k, t in enumerate(parameters)]
                elif parameters is None and callee in sdk:
                    views = sdk[callee]
                else:
                    views = []
                for position in narrow_mismatch(arguments, views):
                    found.append(f"{source}: {caller} calls {callee} with a {arguments[position - 1]} argument "
                                 f"{position}, where it takes {views[position - 1][0]} bits and does not narrow them: "
                                 f"Windows x64 leaves the bits above undefined")
            # Width: against the definition, or for a function defined outside the game
            # sources (the SDK) against any source's declaration of it.
            for views in ([parameters] if parameters is not None else declared.get(callee, [])):
                for position in width_mismatch(arguments, views):
                    found.append(f"{source}: {caller} calls {callee} with a {arguments[position - 1]} argument "
                                 f"{position}, where {'it is defined' if parameters is not None else 'a declaration has'} "
                                 f"{views[position - 1]}: Windows x64 writes only its low bytes on the stack")
    return sorted(set(found))


def check(build: Path, jobs: int, show_all: bool) -> int:
    converted = kept = 0
    failed = []
    lines = []
    linkage = {}
    with Pool(jobs) as pool:
        for source, calls, module, error in pool.imap_unordered(_compile, game_commands(build), chunksize=8):
            if error:
                failed.append((source, error))
                continue
            try:
                name = str(Path(source).resolve().relative_to(ROOT))
            except ValueError:
                name = source
            linkage[name] = module
            for caller, callee, arguments, parameters, result in calls:
                if result == "converted":
                    converted += 1
                else:
                    kept += 1
                    if not show_all:
                        continue
                lines.append(f"{name}: {caller} calls {callee}({', '.join(arguments)}); it is defined "
                             f"({', '.join(parameters)}): {result}")
    for source, error in failed[:10]:
        print(f"error: {source} did not compile:\n{error}", file=sys.stderr)
    for line in sorted(set(lines)):
        print(line)
    print(f"callcheck: {converted} call(s) an optimised build converts in place; {kept} other call(s) "
          f"disagree with a definition in their source and stay in register order")
    positions = position_mismatches(linkage)
    for line in positions:
        print(line)
    print(f"callcheck: {len(positions)} call(s) interleave integers and floats otherwise than their "
          f"definition, or pass a narrow integer where Windows x64 reads 8 bytes from the stack")
    if failed:
        return 1
    if converted or positions:
        print("Call the function directly, with its arguments in the definition's order.")
        return 1
    return 0


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = parser.add_subparsers(dest="command", required=True)
    run = sub.add_parser("check")
    run.add_argument("--build", type=Path, default=ROOT / "build" / "units-only")
    run.add_argument("--jobs", type=int, default=8)
    run.add_argument("--all", action="store_true")
    args = parser.parse_args()
    return check(args.build, args.jobs, args.all)


if __name__ == "__main__":
    sys.exit(main())
