#!/usr/bin/env python3
"""Float constants as literals: the compiler's .sdata2 constants written as numbers (decision 0040).

CodeWarrior put every floating-point constant a function uses in .sdata2 and loaded it
from there, so the decomp reads `lbl_80348000` where the source said `-1.0f`. The port
compiled those labels as `extern const f32` globals that the retail data loader fills
from the DOL. This tool writes each one back as the number it holds: the shortest
literal that rounds to the same bits, with an `f` for a float, so a float stays a float
in a double expression and a double stays a double.

    python3 tools/port/floatlits.py plan  [PATH...] [--dol DOL]   what apply would do, and what it skips
    python3 tools/port/floatlits.py apply [PATH...] [--dol DOL]   rewrite the sources under PATH (default src/)
    python3 tools/port/floatlits.py check --base REV [--dol DOL]  prove a commit made only those rewrites
    python3 tools/port/floatlits.py fold  --base REV              what the compiler now folds differently (below)

A label is written as a literal only when every declaration in src/ declares it a plain
`f32`/`float` or `f64`/`double` (const or not) and symbols.txt says the same (a 4-byte
`data:float` or an 8-byte `data:double` in .sdata2), and no source takes its address,
indexes it, writes it, declares it any other way, or reaches it through an array or
object declared at an earlier label. `plan` lists every label it leaves and why;
`config/float_literals.json` lists the ones kept by hand, with the reason.

`apply` replaces each use and removes the declarations that no use needs any more: a
source file's own when that file no longer uses the label, a header's (or a `.c` file
another source includes) once no source uses it. Run it on a module (`src/game/field`)
to land a batch; re-run it on current main rather than merging a batch by hand.

`check` compares every source a commit changed, token by token, with REV: each changed
run must be a label replaced by a literal (or `(-literal)`) whose type is the label's
and whose bits are the DOL's, or a declaration of such labels removed. Anything else
fails. It reads the DOL, so it runs only where a disc is (`--dol`, or SKIES_DOL, or the
decomp's `orig/GEAE8P/sys/main.dol` beside the submodule's checkout).

A literal can compute differently from a load in two ways, because the compiler can
now fold it, and `fold` looks for both. It compiles every source a commit changed, at
REV and now, and lists each function where either appears:

- A lost multiply-add. In a source retail built with fusing on (decision 0013),
  `lbl_a * lbl_b + x` was one fused multiply-add of the two loaded constants; with two
  literals clang folds the product first and rounds it, and the add rounds again. In the
  IR the front end emits, the function's count of `llvm.fmuladd` calls falls.
- A conversion folded out of range. A float converted to an integer outside the
  integer's range is undefined in C; at run time the host gives some value, but once
  the optimiser knows the float it folds the conversion to `poison`. In the optimised
  IR (-O2), the function stores, passes or returns `poison` where it did not.

Keep the labels involved in `config/float_literals.json` and apply again.

Nothing this tool writes comes from the disc except the literals themselves, which are
the compiler's own constants (Endymion approved committing them, decision 0040); tables,
strings and every other retail datum stay out of git (decision 0005).
"""

from __future__ import annotations

import argparse
import difflib
import json
import os
import re
import shlex
import struct
import subprocess
import sys
from collections import defaultdict
from fractions import Fraction
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(Path(__file__).resolve().parent))

SYMBOLS = ROOT / "extern/skiesrebuilt-direct/config/GEAE8P/symbols.txt"
KEEP = ROOT / "config/float_literals.json"
SOURCE_SUFFIXES = {".c", ".h", ".cpp", ".hpp", ".cc", ".inc", ".m", ".mm"}
DEFAULT_BUILD = ROOT / "build/units-only"

# --------------------------------------------------------------------------- numbers

FORMATS = {
    # kind: (struct format, mantissa bits including the hidden one, exponent bits)
    "float": (">f", ">I", 24, 8),
    "double": (">d", ">Q", 53, 11),
}


def round_to_bits(value: Fraction, negative: bool, kind: str) -> int:
    """The IEEE bits of the nearest `kind` to value (round half to even), as a C
    compiler converts a decimal literal: exactly, without a detour through another
    width."""
    _, _, mant, expbits = FORMATS[kind]
    bias = (1 << (expbits - 1)) - 1
    emin = 1 - bias
    sign = (1 << (mant - 1 + expbits)) if negative else 0
    if value == 0:
        return sign
    # value = m * 2^e with m in [2^(mant-1), 2^mant): find e.
    e = value.numerator.bit_length() - value.denominator.bit_length() - (mant - 1)
    while value / Fraction(2) ** e >= (1 << mant):
        e += 1
    while value / Fraction(2) ** e < (1 << (mant - 1)):
        e -= 1
    if e + (mant - 1) < emin:  # subnormal: fixed exponent
        e = emin - (mant - 1)
    scaled = value / Fraction(2) ** e
    m = scaled.numerator // scaled.denominator
    rest = scaled - m
    if rest > Fraction(1, 2) or (rest == Fraction(1, 2) and m & 1):
        m += 1
    if m == (1 << mant):
        m >>= 1
        e += 1
    if m < (1 << (mant - 1)):  # subnormal
        biased = 0
    else:
        biased = e + (mant - 1) + bias
        m -= 1 << (mant - 1)
    if biased >= (1 << expbits) - 1:
        raise ValueError("overflows to infinity")
    return sign | (biased << (mant - 1)) | m


LITERAL_RE = re.compile(r"^(-?)((?:\d+\.\d*|\.\d+|\d+)(?:[eE][+-]?\d+)?)([fF]?)$")


def literal_bits(text: str) -> tuple[str, int]:
    """(kind, bits) of a C floating literal, optionally negated: `-1.5f`."""
    m = LITERAL_RE.match(text)
    if not m or ("." not in m.group(2) and "e" not in m.group(2).lower()):
        raise ValueError(f"not a floating literal: {text}")
    kind = "float" if m.group(3) else "double"
    return kind, round_to_bits(Fraction(m.group(2)), bool(m.group(1)), kind)


def shortest_literal(bits: int, kind: str) -> str | None:
    """The shortest decimal that rounds back to bits, as C source (`-0.5f`, `1e-05f`,
    `3.0`). None for an infinity or a NaN, which have no literal."""
    sfmt, ifmt, _, _ = FORMATS[kind]
    value = struct.unpack(sfmt, struct.pack(ifmt, bits))[0]
    if value != value or value in (float("inf"), float("-inf")):
        return None
    for digits in range(1, 18):
        text = f"{value:.{digits}g}"
        body = text.lstrip("-")
        try:
            if Fraction(body) == 0 or round_to_bits(Fraction(body), text.startswith("-"), kind) == bits:
                break
        except ValueError:  # rounds past the largest finite value
            continue
    else:
        raise AssertionError(f"no literal for {bits:#x}")
    mantissa, _, exponent = text.partition("e")
    if exponent:
        exp = int(exponent)
        if -4 <= exp < 16:  # write it positionally, as Python's repr does
            sign = "-" if mantissa.startswith("-") else ""
            whole, _, frac = mantissa.lstrip("-").partition(".")
            digits, point = whole + frac, len(whole) + exp
            if point <= 0:
                text = sign + "0." + "0" * -point + digits
            elif point >= len(digits):
                text = sign + digits + "0" * (point - len(digits)) + ".0"
            else:
                text = sign + digits[:point] + "." + digits[point:]
        else:
            text = f"{mantissa}e{exp}"
    if "." not in text and "e" not in text:
        text += ".0"
    elif text.endswith("."):
        text += "0"
    if not text.lstrip("-")[0].isdigit():
        text = text.replace(".", "0.", 1)
    if kind == "float":
        text += "f"
    assert literal_bits(text) == (kind, bits), (text, bits)
    return text


# --------------------------------------------------------------------------- symbols


def sdata2_constants() -> dict[str, tuple[int, str]]:
    """label -> (address, 'float' or 'double') for every .sdata2 symbol symbols.txt
    calls a float or an 8-byte double. A float of size 8 is a 4-byte float and the padding
    before an aligned double (`padded_floats` has them; the padding must be zero in the DOL)."""
    out = {}
    pat = re.compile(r"^(lbl_[0-9A-F]{8}) = \.sdata2:0x([0-9A-F]{8}); // (.*)$")
    for line in SYMBOLS.read_text().splitlines():
        m = pat.match(line)
        if not m:
            continue
        attrs = dict(a.split(":", 1) for a in m.group(3).split() if ":" in a)
        size = int(attrs.get("size", "0"), 16)
        kind = {("float", 4): "float", ("float", 8): "float", ("double", 8): "double"}.get((attrs.get("data"), size))
        if kind:
            out[m.group(1)] = (int(m.group(2), 16), kind)
    return out


def sdata2_extents() -> list[tuple[int, int, str]]:
    """(address, size, label) of every .sdata2 symbol, in address order."""
    out = []
    pat = re.compile(r"^(lbl_[0-9A-F]{8}) = \.sdata2:0x([0-9A-F]{8}); // .*size:0x([0-9A-F]+)")
    for line in SYMBOLS.read_text().splitlines():
        m = pat.match(line)
        if m:
            out.append((int(m.group(2), 16), int(m.group(3), 16), m.group(1)))
    return sorted(out)


def padded_floats() -> set[str]:
    """The labels of the 8-byte .sdata2 symbols symbols.txt calls a float."""
    constants = sdata2_constants()
    return {label for _, size, label in sdata2_extents()
            if size == 8 and constants.get(label, (0, ""))[1] == "float"}


def nonzero_padding(path: Path, labels: set[str]) -> set[str]:
    """Those of `labels` whose second word is not zero in the DOL: not a padded float."""
    from layoutcheck import dol_reader, read_dol
    read = dol_reader(read_dol(path))
    return {label for label in labels if read(int(label[4:], 16) + 4, 4) not in (None, bytes(4))}


def find_dol(arg: str | None) -> Path:
    for candidate in (arg, os.environ.get("SKIES_DOL")):
        if candidate:
            return Path(candidate)
    decomp = Path(subprocess.run(
        ["git", "-C", str(ROOT / "extern/skiesrebuilt-direct"), "rev-parse", "--show-toplevel"],
        capture_output=True, text=True).stdout.strip() or ROOT / "extern/skiesrebuilt-direct")
    for base in (decomp, Path.home() / "projects/skiesrebuilt-direct"):
        dol = base / "orig/GEAE8P/sys/main.dol"
        if dol.exists():
            return dol
    raise SystemExit("no DOL: pass --dol (a main.dol, or a .iso/.gcm) or set SKIES_DOL")


def dol_values(path: Path, constants: dict[str, tuple[int, str]]) -> dict[str, int]:
    """label -> its bits in the DOL."""
    from layoutcheck import dol_reader, read_dol
    read = dol_reader(read_dol(path))
    out = {}
    for label, (address, kind) in constants.items():
        raw = read(address, 4 if kind == "float" else 8)
        if raw is not None:
            out[label] = int.from_bytes(raw, "big")
    return out


# --------------------------------------------------------------------------- C tokens

TOKEN_RE = re.compile(r"""
    (?P<ws>\s+)
  | (?P<comment>//[^\n]*|/\*.*?\*/)
  | (?P<pp>\#[ \t]*(?:include|pragma|error|warning|line)\b[^\n]*)
  | (?P<string>"(?:\\.|[^"\\\n])*"|'(?:\\.|[^'\\\n])*')
  | (?P<number>\.?\d(?:[eEpP][+-]|[0-9A-Za-z_.])*)
  | (?P<ident>[A-Za-z_]\w*)
  | (?P<punct>\.\.\.|<<=|>>=|->|\+\+|--|<<|>>|<=|>=|==|!=|&&|\|\||[-+*/%&|^]=|\#\#|[^\s\w])
""", re.VERBOSE | re.DOTALL)


class Tok:
    __slots__ = ("kind", "text", "start", "end")

    def __init__(self, kind, text, start, end):
        self.kind, self.text, self.start, self.end = kind, text, start, end


def tokens(text: str) -> list[Tok]:
    """The code tokens of a C source (no whitespace or comments). Include, pragma and
    similar directives are one token each."""
    out = []
    pos = 0
    while pos < len(text):
        m = TOKEN_RE.match(text, pos)
        if not m:
            raise ValueError(f"cannot tokenise at {pos}: {text[pos:pos + 20]!r}")
        kind = m.lastgroup
        if kind not in ("ws", "comment"):
            out.append(Tok(kind, m.group(), m.start(), m.end()))
        pos = m.end()
    return out


TYPES = {
    "float": {"f32", "float"},
    "double": {"f64", "double"},
}
QUALIFIERS = {"const", "volatile", "static", "extern"}
BAD_BEFORE = {"&", "++", "--", "sizeof", ".", "->", "#", "##", "defined"}
BAD_AFTER = {"[", "=", "+=", "-=", "*=", "/=", "%=", "&=", "|=", "^=", "<<=", ">>=",
             "++", "--", ".", "->", "(", "##"}
# A token before an identifier that makes it an expression, not a declarator.
EXPR_BEFORE = {"return", "case", "else", "do"}


def scan_extern(toks: list[Tok], i: int):
    """The extern declaration starting at toks[i] ('extern'): (end index of its ';',
    specifier token texts, [(first, last) token index range of each declarator])."""
    j = i + 1
    specs = []
    while j < len(toks) and toks[j].kind == "ident" and (
            toks[j + 1].kind == "ident" or toks[j + 1].text in ("*",)):
        specs.append(toks[j].text)
        j += 1
    declarators = []
    start = j
    depth = 0
    while j < len(toks):
        t = toks[j].text
        if t in "([{":
            depth += 1
        elif t in ")]}":
            depth -= 1
        elif depth == 0 and t in (",", ";"):
            declarators.append((start, j - 1))
            start = j + 1
            if t == ";":
                return j, specs, declarators
        elif depth == 0 and t == "{":
            return None
        j += 1
    return None


# --------------------------------------------------------------------------- the survey


def source_files(roots) -> list[Path]:
    out = []
    for root in roots:
        root = Path(root)
        if root.is_file():
            out.append(root.resolve())
            continue
        for p in sorted(root.rglob("*")):
            if p.suffix in SOURCE_SUFFIXES and p.is_file():
                out.append(p.resolve())
    return out


class Survey:
    """Every use and declaration of the .sdata2 constants in src/."""

    def __init__(self, dol_path: Path | None):
        self.constants = sdata2_constants()
        self.name_of = {}  # label -> the identifier sources use
        self.label_of = {}
        data = json.loads((ROOT / "config/names.json").read_text()).get("data", {})
        for address, row in data.items():
            label = f"lbl_{address.upper()}"
            if label in self.constants:
                self.name_of[label] = row["name"]
        for label in self.constants:
            self.label_of[self.name_of.get(label, label)] = label
        self.keep = {}
        if KEEP.exists():
            self.keep = json.loads(KEEP.read_text()).get("keep", {})
        self.files = source_files([ROOT / "src"])
        self.text = {p: p.read_text(errors="surrogateescape") for p in self.files}
        self.toks = {p: tokens(t) for p, t in self.text.items()}
        included = set()
        for p, toks in self.toks.items():
            for t in toks:
                m = re.match(r'#\s*include\s*[<"]([^>"]+)[>"]', t.text)
                if m:
                    included.add(Path(m.group(1)).name)
        self.included = {p for p in self.files if p.suffix != ".c" and p.suffix != ".cpp" or p.name in included}
        self.uses = defaultdict(list)      # label -> [(file, token index)]
        self.decls = defaultdict(list)     # label -> [(file, extern start, declarator range, specs)]
        self.reasons = defaultdict(set)    # label -> why it stays a label
        self.declared_arrays = []          # (label, reach in bytes or None for unknown)
        self._scan()
        self.bits = dol_values(dol_path, self.constants) if dol_path else {}
        self.not_padded = nonzero_padding(dol_path, padded_floats()) if dol_path else set()

    def _scan(self):
        for p, toks in self.toks.items():
            in_extern = {}
            for i, t in enumerate(toks):
                if t.text != "extern":
                    continue
                found = scan_extern(toks, i)
                if not found:
                    continue
                end, specs, declarators = found
                for first, last in declarators:
                    idents = [k for k in range(first, last + 1) if toks[k].kind == "ident"]
                    for k in idents:
                        label = self.label_of.get(toks[k].text)
                        if label is None:
                            continue
                        in_extern[k] = True
                        rest = [toks[x].text for x in range(first, last + 1)]
                        plain = rest == [toks[k].text]
                        kind = self.constants[label][1]
                        types = {s for s in specs if s not in QUALIFIERS}
                        if plain and types and types <= TYPES[kind] and len(types) == 1:
                            self.decls[label].append((p, i, (first, last), specs))
                        else:
                            self.reasons[label].add(
                                f"declared `{' '.join(specs + rest)}` in {rel(p)}")
                            self.decls[label].append((p, i, (first, last), specs))
                # Declarations of other .sdata2 symbols that reach past their extent.
                for first, last in declarators:
                    rest = [toks[x].text for x in range(first, last + 1)]
                    if len(rest) >= 3 and rest[1] == "[" and rest[0].startswith("lbl_8034"):
                        count = None
                        if rest[2] != "]":
                            try:
                                count = int(eval(" ".join(rest[2:-1]), {}))  # noqa: S307 - a constant
                            except Exception:
                                count = None
                        self.declared_arrays.append((rest[0], specs, count, p))
            for i, t in enumerate(toks):
                if t.kind != "ident" or i in in_extern:
                    continue
                label = self.label_of.get(t.text)
                if label is None:
                    continue
                before = toks[i - 1] if i else None
                after = toks[i + 1] if i + 1 < len(toks) else None
                if before is not None and before.text in BAD_BEFORE:
                    self.reasons[label].add(f"`{before.text}{t.text}` in {rel(p)}")
                elif after is not None and after.text in BAD_AFTER:
                    self.reasons[label].add(f"`{t.text} {after.text}` in {rel(p)}")
                elif before is not None and before.kind == "ident" and before.text not in EXPR_BEFORE:
                    self.reasons[label].add(f"declared `{before.text} {t.text}` in {rel(p)}")
                elif before is not None and before.text == "*" and i >= 2 and toks[i - 2].kind == "ident" \
                        and toks[i - 2].text in ("f32", "f64", "float", "double", "u8", "u16", "u32", "s32", "char", "void"):
                    self.reasons[label].add(f"declared `{toks[i - 2].text} *{t.text}` in {rel(p)}")
                elif before is not None and before.kind == "pp":
                    self.reasons[label].add(f"in a directive in {rel(p)}")
                else:
                    self.uses[label].append((p, i))
                    line_start = self.text[p].rfind("\n", 0, t.start) + 1
                    if re.match(r"\s*#\s*(if|elif|ifdef|ifndef|undef)\b", self.text[p][line_start:t.start]):
                        self.reasons[label].add(f"in a conditional directive in {rel(p)}")
        self._reach()

    def _reach(self):
        """Labels inside the reach of an array or object declared at an earlier label."""
        extents = sdata2_extents()
        addresses = [a for a, _, _ in extents]
        import bisect
        for label, specs, count, p in self.declared_arrays:
            address = int(label[4:], 16)
            k = bisect.bisect_left(addresses, address)
            if k >= len(extents) or extents[k][0] != address:
                continue
            types = {s for s in specs if s not in QUALIFIERS}
            width = {"f32": 4, "float": 4, "f64": 8, "double": 8, "u32": 4, "s32": 4, "u16": 2,
                     "s16": 2, "u8": 1, "s8": 1, "char": 1}.get(next(iter(types), ""), None)
            own = extents[k][1]
            # An open array (`char lbl[]`, a string) is read within its own extent.
            reach = count * width if count is not None and width else own
            end = address + reach
            if reach <= own:
                continue
            for a, _, inner in extents[k + 1:]:
                if a >= end:
                    break
                if inner in self.constants:
                    self.reasons[inner].add(
                        f"inside `{label}[{'' if count is None else count}]` ({rel(p)})")

    def eligible(self, label: str) -> str | None:
        """Why label stays a label, or None."""
        if label in self.keep:
            return f"kept: {self.keep[label]}"
        if self.reasons.get(label):
            return "; ".join(sorted(self.reasons[label]))
        if label in self.not_padded:
            return "an 8-byte symbol whose second word is not padding"
        if self.bits:
            if label not in self.bits:
                return "not in the DOL"
            if shortest_literal(self.bits[label], self.constants[label][1]) is None:
                return "an infinity or NaN"
        return None


def rel(p: Path) -> str:
    try:
        return str(p.relative_to(ROOT))
    except ValueError:
        return str(p)


# --------------------------------------------------------------------------- apply


def rewrite(survey: Survey, paths: list[Path]) -> dict[Path, str]:
    """New text of every file under paths (and of headers whose declarations no use
    needs any more)."""
    targets = set(source_files(paths))
    literal = {}
    for label in survey.constants:
        if (label in survey.uses or label in survey.decls) and survey.eligible(label) is None:
            literal[label] = shortest_literal(survey.bits[label], survey.constants[label][1])
    edits = defaultdict(list)  # file -> [(start, end, replacement)]
    remaining = defaultdict(set)  # label -> files still using it after this run
    for label, uses in survey.uses.items():
        for p, i in uses:
            if label in literal and p in targets:
                t = survey.toks[p][i]
                lit = literal[label]
                if lit.startswith("-"):
                    prev = survey.toks[p][i - 1].text if i else ""
                    nxt = survey.toks[p][i + 1].text if i + 1 < len(survey.toks[p]) else ""
                    if prev in ("-", "+") or nxt in ("[", ".", "->"):
                        lit = f"({lit})"
                edits[p].append((t.start, t.end, lit))
            else:
                remaining[label].add(p)
    # Declarations: a file's own once it no longer uses the label; a header's (or an
    # included .c) once nothing does.
    drop = defaultdict(set)  # (file, extern start) -> declarator ranges to drop
    for label, decls in survey.decls.items():
        if label not in literal:
            continue
        for p, i, rng, _ in decls:
            if p in survey.included:
                if remaining[label]:
                    continue
            else:
                if p not in targets or p in remaining[label]:
                    continue
            drop[(p, i)].add(rng)
    for (p, i), ranges in drop.items():
        toks = survey.toks[p]
        end, specs, declarators = scan_extern(toks, i)
        keep = [r for r in declarators if r not in ranges]
        text = survey.text[p]
        if not keep:
            start, stop = toks[i].start, toks[end].end
            line_start = text.rfind("\n", 0, start) + 1
            line_end = text.find("\n", stop)
            line_end = len(text) if line_end < 0 else line_end
            tail = text[stop:line_end]
            if not text[line_start:start].strip() and re.fullmatch(r"\s*(/\*[^\n]*?\*/\s*|//[^\n]*)?", tail):
                # The whole line goes, with a trailing comment on it, and a one-line
                # comment above it that names one of its labels.
                prev_start = text.rfind("\n", 0, max(line_start - 1, 0)) + 1
                above = text[prev_start:line_start]
                labels = [toks[k].text for a, b in declarators for k in range(a, b + 1)]
                if line_start and re.fullmatch(r"\s*/\*[^\n]*\*/\s*\n|\s*//[^\n]*\n", above) and \
                        any(re.search(rf"\b{re.escape(name)}\b", above) for name in labels):
                    line_start = prev_start
                edits[p].append((line_start, min(line_end + 1, len(text)), None))
            else:
                edits[p].append((start, stop, ""))
        else:
            # Keep the other declarators: rewrite the list.
            parts = [text[toks[a].start:toks[b].end] for a, b in keep]
            first, last = declarators[0][0], declarators[-1][1]
            edits[p].append((toks[first].start, toks[last].end, ", ".join(parts)))
    out = {}
    for p, items in edits.items():
        text = survey.text[p]
        for start, end, new in sorted(items, key=lambda e: (e[0], e[1]), reverse=True):
            if new is None:
                # Whole lines removed: don't leave two blank lines where there was one.
                text = text[:start] + text[end:]
                if text[max(start - 2, 0):start] == "\n\n" and text[start:start + 1] == "\n":
                    text = text[:start] + text[start + 1:]
            else:
                text = text[:start] + new + text[end:]
        out[p] = text
    return out


# --------------------------------------------------------------------------- check


def git_show(rev: str, path: str) -> str | None:
    r = subprocess.run(["git", "-C", str(ROOT), "show", f"{rev}:{path}"],
                       capture_output=True, text=True, errors="surrogateescape")
    return r.stdout if r.returncode == 0 else None


def changed_files(base: str) -> list[str]:
    r = subprocess.run(["git", "-C", str(ROOT), "diff", "--name-only", base, "--", "src"],
                       capture_output=True, text=True, check=True)
    return [line for line in r.stdout.splitlines() if Path(line).suffix in SOURCE_SUFFIXES]


def changed_runs(old_text: str, new_text: str):
    """(old tokens, new tokens) of each stretch where two versions of a source differ.
    Lines are aligned first, which is fast, then the tokens of each changed block of
    lines; a file whose blocks don't tokenise apart (a comment spanning a change) is
    aligned token by token whole."""
    old_lines = old_text.splitlines(keepends=True)
    new_lines = new_text.splitlines(keepends=True)
    runs = []
    try:
        lines = difflib.SequenceMatcher(None, old_lines, new_lines, autojunk=False)
        for op, a0, a1, b0, b1 in lines.get_opcodes():
            if op != "equal":
                runs += token_runs([t.text for t in tokens("".join(old_lines[a0:a1]))],
                                   [t.text for t in tokens("".join(new_lines[b0:b1]))])
        return runs
    except ValueError:
        return token_runs([t.text for t in tokens(old_text)], [t.text for t in tokens(new_text)])


def token_runs(old: list[str], new: list[str]):
    matcher = difflib.SequenceMatcher(None, old, new, autojunk=False)
    return [(old[a0:a1], new[b0:b1]) for op, a0, a1, b0, b1 in matcher.get_opcodes() if op != "equal"]


def check(base: str, dol: Path) -> int:
    constants = sdata2_constants()
    data = json.loads((ROOT / "config/names.json").read_text()).get("data", {})
    label_of = {}
    for address, row in data.items():
        if f"lbl_{address.upper()}" in constants:
            label_of[row["name"]] = f"lbl_{address.upper()}"
    for label in constants:
        label_of.setdefault(label, label)
    bits = dol_values(dol, constants)
    failures = []
    literals = 0
    removed = 0
    for path in changed_files(base):
        old_text = git_show(base, path) or ""
        new_path = ROOT / path
        new_text = new_path.read_text(errors="surrogateescape") if new_path.exists() else ""
        for o, n in changed_runs(old_text, new_text):
            where = f"{path}: {' '.join(o)[:120]!r} -> {' '.join(n)[:120]!r}"
            if not n:
                # Removed declarations: extern, specifiers, constant labels, ',' and ';'.
                ok = all(t in ("extern", ",", ";") or t in QUALIFIERS or t in TYPES["float"]
                         or t in TYPES["double"] or t in label_of for t in o)
                if ok:
                    removed += sum(1 for t in o if t in label_of)
                    continue
                failures.append("not a declaration removed: " + where)
                continue
            # Labels replaced by literals, one by one.
            groups = []
            k = 0
            good = True
            while k < len(n):
                if n[k] == "(" and k + 3 < len(n) + 1 and k + 3 <= len(n) - 1 and n[k + 1] == "-" and n[k + 3] == ")":
                    groups.append("-" + n[k + 2])
                    k += 4
                elif n[k] == "-" and k + 1 < len(n):
                    groups.append("-" + n[k + 1])
                    k += 2
                else:
                    groups.append(n[k])
                    k += 1
            if len(groups) != len(o):
                good = False
            else:
                for label_tok, lit in zip(o, groups):
                    label = label_of.get(label_tok)
                    if label is None:
                        good = False
                        break
                    try:
                        kind, value = literal_bits(lit)
                    except ValueError:
                        good = False
                        break
                    if kind != constants[label][1] or value != bits.get(label):
                        failures.append(f"{path}: {label_tok} is {constants[label][1]} "
                                        f"{bits.get(label, 0):#x}, written {lit}")
                    literals += 1
            if not good:
                failures.append("not labels replaced by literals: " + where)
    for f in failures:
        print("FAIL", f)
    print(f"{literals} literals checked against the DOL, {removed} declarations removed, "
          f"{len(failures)} failures")
    return 1 if failures else 0


# --------------------------------------------------------------------------- fold


def compile_ir(entry: dict, source_text: str, optimised: bool = False) -> str:
    """The IR of a source of the build, from its text: as the front end emits it, or
    at -O2."""
    args = shlex.split(entry["command"]) if "command" in entry else list(entry["arguments"])
    src = entry["file"]
    out = []
    skip = False
    for a in args[1:]:
        if skip:
            skip = False
            continue
        if a in ("-o", "-c", "-MF", "-MT", "-MQ"):
            skip = a != "-c"
            continue
        if a == src or a.endswith(".o") or a in ("-MD", "-MMD"):
            continue
        out.append(a)
    lang = "c++" if src.endswith((".cpp", ".cc")) else "c"
    level = ["-O2", "-g0"] if optimised else ["-O0", "-Xclang", "-disable-O0-optnone"]
    cmd = [args[0], *out, "-S", "-emit-llvm", *level,
           "-iquote", str(Path(src).parent), "-x", lang, "-", "-o", "-"]
    r = subprocess.run(cmd, input=source_text, capture_output=True, text=True,
                       cwd=entry.get("directory"))
    if r.returncode:
        # Not SystemExit: fold compiles in a Pool, and a worker that exits leaves the map waiting.
        raise RuntimeError(f"{src}: {r.stderr[:2000]}")
    return r.stdout


def per_function(ir: str, pattern: re.Pattern) -> dict[str, int]:
    """How many lines of each function's IR match pattern."""
    counts = {}
    current = None
    for line in ir.splitlines():
        if line.startswith("define "):
            m = re.search(r"@\"?([\w.$]+)\"?\(", line)
            current = m.group(1) if m else line
            counts[current] = 0
        elif line.startswith("}"):
            current = None
        elif current and pattern.search(line):
            counts[current] += 1
    return counts


FMULADD_RE = re.compile(r"\bcall\b.*@llvm\.fmuladd")
POISON_RE = re.compile(r"\b(store|ret|call)\b.*\bpoison\b")


def fold_one(job) -> list[str]:
    """A source that does not compile counts as a difference. The old text is compiled against
    today's headers, so that happens when a commit also removed a label from a header the old
    text reads: compare that source by hand with the declaration put back."""
    try:
        return fold_compare(job)
    except RuntimeError as e:
        return [f"{job[0]}: not compared, it does not compile: {e}"]


def fold_compare(job) -> list[str]:
    path, entry, base = job
    old_text = git_show(base, path) or ""
    new_text = (ROOT / path).read_text(errors="surrogateescape")
    found = []
    if "FP_CONTRACT" in old_text or "fp-contract=on" in entry.get("command", ""):
        before = per_function(compile_ir(entry, old_text), FMULADD_RE)
        after = per_function(compile_ir(entry, new_text), FMULADD_RE)
        for fn, count in sorted(before.items()):
            if after.get(fn, 0) < count:
                found.append(f"{path}: {fn}: {count} multiply-adds marked for fusing, now {after.get(fn, 0)}")
    before = per_function(compile_ir(entry, old_text, True), POISON_RE)
    after = per_function(compile_ir(entry, new_text, True), POISON_RE)
    for fn, count in sorted(after.items()):
        if count > before.get(fn, 0):
            found.append(f"{path}: {fn}: stores, passes or returns poison {count} times at -O2, "
                         f"was {before.get(fn, 0)}")
    return found


def fold(base: str, build: Path) -> int:
    from multiprocessing import Pool
    commands = json.loads((build / "compile_commands.json").read_text())
    by_file = {str(Path(e["file"]).resolve()): e for e in commands}
    jobs = []
    for path in changed_files(base):
        entry = by_file.get(str((ROOT / path).resolve()))
        if entry is None:
            if Path(path).suffix not in (".h", ".hpp", ".inc"):
                print(f"skip {path}: not in {rel(build)}'s compile commands")
            continue
        jobs.append((path, entry, base))
    with Pool(os.cpu_count()) as pool:
        found = [line for lines in pool.map(fold_one, jobs) for line in lines]
    for line in found:
        print(line)
    print(f"{len(jobs)} sources compared; {len(found)} functions fold differently")
    return 1 if found else 0


# --------------------------------------------------------------------------- main


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = parser.add_subparsers(dest="command", required=True)
    for name in ("plan", "apply"):
        p = sub.add_parser(name)
        p.add_argument("paths", nargs="*", default=["src"])
        p.add_argument("--dol")
        if name == "plan":
            p.add_argument("--list", action="store_true", help="every label it leaves, with the reason")
    p = sub.add_parser("check")
    p.add_argument("--base", required=True)
    p.add_argument("--dol")
    p = sub.add_parser("fold")
    p.add_argument("--base", required=True)
    p.add_argument("--build", default=str(DEFAULT_BUILD))
    args = parser.parse_args()

    if args.command == "check":
        return check(args.base, find_dol(args.dol))
    if args.command == "fold":
        return fold(args.base, Path(args.build))

    survey = Survey(find_dol(args.dol))
    paths = [Path(p).resolve() for p in args.paths]
    used = sorted(set(survey.uses) | set(survey.decls))
    left = {label: survey.eligible(label) for label in used}
    left = {k: v for k, v in left.items() if v}
    if args.command == "plan":
        targets = set(source_files(paths))
        n_uses = sum(1 for label, uses in survey.uses.items() if label not in left
                     for p, _ in uses if p in targets)
        print(f"{len(used)} .sdata2 float/double labels referenced in src/; "
              f"{len(used) - len(left)} become literals ({n_uses} uses under the given paths), "
              f"{len(left)} stay labels")
        if args.list:
            for label, why in sorted(left.items()):
                print(f"  {label}: {why}")
        return 0
    out = rewrite(survey, paths)
    for p, text in sorted(out.items()):
        p.write_text(text, errors="surrogateescape")
    print(f"rewrote {len(out)} files")
    return 0


if __name__ == "__main__":
    sys.exit(main())
