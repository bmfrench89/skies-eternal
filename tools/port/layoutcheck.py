#!/usr/bin/env python3
"""Check retail data and retail-layout heap objects against the units' views of them.

The retail data loader (decision 0005) lays each symbol out by the C types the units
declare for it (tools/port/datalayout.py, config/retail_data.json). Several kinds of
view escape that and read wrong values on the host, usually without a crash. These checks
guard against them until each module's shared header gives every view one definition
(decision 0021), which makes the views agree by construction.

`tables`: a table that its units declare as bytes (`u8[]`, a struct of `u8 pad[]`)
stays in disc order, big-endian, but a reader takes it as floats, halfwords or words.
The camera points lbl_802DB110 (a `u8[]` cast to `Vec3f *`), the box face corner
indices lbl_802F89E0 (`u8[8]` records handed to fn_801C81DC, whose definition reads
`s16` corners), the effect curves lbl_802B3214 (`u8[]` passed to fn_8011B024's
`f32 *`) and MusyX's sine table lbl_802FDB90 (`*(s16 *)(table + offset)`) were all
of this kind. The check follows each label's address through every game
source: casts, pointer arithmetic, locals, member and array access, and the
definitions of the functions it is passed to, transitively through their
parameters. A function whose parameter is a byte pointer is a byte routine (a copy,
a compare), and its casts are not followed. The check fails when a view reads a 2,
4 or 8-byte scalar where the swap program leaves bytes, or a host pointer from a
table that keeps retail layout. A view at a known offset is charged to the symbol
that holds that address, so pools reached through one label (`base + 0x7D4`) are
checked too. It also reports the converse where it is cheap: a string argument (to
the C library, OSReport or a variadic function) whose bytes the program swaps as
words. A string copied through a word struct (lbl_802C4478) is out of reach, and so
is a table stored opaquely into a record field (lbl_802E3B88).

`views`: a symbol whose host layout differs from retail's (it holds pointers) is
read through each unit's own type. The check records every load and store of such a
global's scalars and pointers (through its declared type, a cast, or raw pointer
arithmetic), with the host offset the unit computes, and fails where one lands on
the layout's pointer as an integer, or reads a pointer where the layout has
anything else: a 4-byte store into a pointer slot keeps its high half, and a field
read at its retail offset reads the moved neighbour (decision 0008). Only actual
reads and writes count; a declaration that disagrees but is never used through
its own type is harmless.

`fields`: the scalars of a global that holds pointers sit later on the host than on the
console, by as much as the pointers before them grew, so a unit that declares one of
those pointers as bytes or a word puts every field after it in the wrong place. No
pointer is misread, so `views` passes: fld_moon2_task filled the moon's quad that way,
4 bytes before where effect_quad_draw, which it hands it to, reads it, and the world map
had no moons (2026-12-23). The check compares every type a unit declares or views a
global as, functions it is passed to included, and fails where two put the field of one
retail offset at two host offsets.

`heap`: an object on the heap that keeps retail layout (the 0x270-byte actor payload,
decision 0009; its script state; a collision volume list) holds guest addresses in its
4-byte address slots (decision 0008), and no laid-out global shows it to `views`. The
check follows each such object from where the code gets it: parameters an override
declares as a pointer to a record type asserted to be that object (`sizeof(T) <=
0x270, "the actor payload is 0x270 bytes"`), the parameters an override passes such a
pointer to, and the curated paths in config/layout_checks.json's `heap_objects`
(functions reached only through a dispatch table, task functions whose slot 0 holds
the object, pointer globals that hold it); then through every call that passes it on
unchanged. A value a unit passes unchanged to a parameter an override declares as the
object is the object too (fn_80099F28, a task reached only through a dispatch table,
handed its task's slot 0 to fn_8015E600). It fails where a unit reads or writes the object at a known offset through
a host layout: an 8-byte pointer where retail keeps a 4-byte slot (fn_80113AF0 read
the actor's +0xE8 motion so), or a field that a pointer before it moved. It does not
follow an object reached through a second record's slot.

`endian`: a value stored at one width and read at another, or at an offset inside
it, reads a different part on the little-endian host. fn_8002EB4C copied the halfword
pair lbl_80348548 (00 0D 00 0C) into a u32 and read it through an `s16 *`, so the
host probed the reaction modes in the other order. The check reports, in every
game source: a pointer view of an integer or float type (explicit or
implicit) of an object whose scalar there is wider or narrower, when the view is read
or written (`*(u16 *)&word`, `((s16 *)&copy)[3]`, `((u8 *)&field)[k]`, the high word
of a double), directly, through pointer arithmetic, through a local pointer, or by a
callee it is passed to; a union whose members a unit uses at different widths over
the same bytes; and a memcpy between scalars of different widths. Byte pointers
used as raw offsets, byte views passed to a function (copies, clears, checksums),
byte arrays only ever read wider, accesses through one union member and views of
labels are skipped by rule. For labels it compares each load and store with
what the loader swaps (config/retail_data.json): a halfword read of a word the
loader swapped as a word, or a byte of a swapped halfword; in .bss, which the loader
does not fill, a load at a known offset against the units' stores of other widths
there. For the retail-layout heap objects the heap check follows, it
compares each load with the stores, or else the other loads, made at another width
over the same bytes (fn_80222C80 stored the collision volume list's key as one word,
whose halves every reader takes). A hit reads retail's value only when both sides agree on the
order: copies that keep the bytes in place, byte clears and order-agnostic checksums
are fine and go in the allowlist (by function, or by symbol for data). It does not
see a host-built object outside the heap check's reach whose units disagree on a
field's width, or shifts that assume the in-memory order of bytes read one at a time.

A symbol curated in config/data_layouts.json is cleared by `tables`: its entry states the
real layout with evidence. `views` and `endian` check the sources against it, because a
source can still read it another way (the journal's table, curated with 0x10-byte records
and read with retail's 0xC until 2026-12-15). A hit that is fine goes in config/layout_checks.json with a
one-line note (`tables`, `views`, `fields`, `heap` by function, `endian` by function or data
symbol); a real hit not fixed yet
goes under `known_bugs`. An allowlisted symbol that no longer hits fails the check, so the
list stays current. Fix a hit by declaring the real type in the source that reads
the symbol, or by curating its layout.

The checks key data by its symbols.txt name (lbl_<address>). A global the port has
named (config/names.json, decision 0035) is read from the sources, the curated layouts
and this allowlist through the table, and printed under its name.

All five checks derive only from the game sources and config (libclang over a
configured build's compile_commands.json; `cmake --preset
units-only` is enough), so they run in CI without a disc. `--disc PATH` (or
SKIES_DISC) also reads the DOL from a local disc image (.iso/.gcm) or main.dol and
shows, for each table hit, what its bytes look like (floats, retail addresses,
halfwords, text). That mode is for local use only: it prints, and never writes
anything derived from the disc. It needs libclang (`pip install libclang`).
"""

from __future__ import annotations

import argparse
import ctypes
import json
import os
import re
import struct
import sys
from multiprocessing import Pool
from pathlib import Path

import datalayout
from datalayout import SCALAR_SIZES, Unsupported, Walker
import names
from decomp_names import addressed
from decomp import DEFAULT_DECOMP, REPO_ROOT, load_regions, load_symbols

ALLOWLIST = REPO_ROOT / "config/layout_checks.json"
DEFAULT_BUILD = datalayout.DEFAULT_BUILD
COMPILED_RE = re.compile(r"/src/(game|engine|musyx)/")
MAX_ROUNDS = 8
WIDTHS = {"h": 2, "w": 4, "d": 8, "p": 4}
STRING_REGIONS = ("msl", "os_report")


def _shown(path: str) -> str:
    return os.path.relpath(path, REPO_ROOT)


# ---------------------------------------------------------------------------
# Following label addresses through a unit (libclang)

# clang-c/Index.h CXBinaryOperatorKind and CXUnaryOperatorKind (libclang 17+).
BINARY_OPERATORS = {3: "*", 4: "/", 5: "%", 6: "+", 7: "-", 8: "<<", 9: ">>", 11: "<", 12: ">", 13: "<=", 14: ">=",
                    15: "==", 16: "!=", 17: "&", 18: "^", 19: "|", 20: "&&", 21: "||", 22: "=", 23: "*=", 24: "/=",
                    25: "%=", 26: "+=", 27: "-=", 28: "<<=", 29: ">>=", 30: "&=", 31: "^=", 32: "|=", 33: ","}
UNARY_OPERATORS = {1: "++", 2: "--", 3: "++", 4: "--", 5: "&", 6: "*", 7: "+", 8: "-", 9: "~", 10: "!"}
POSTFIX_OPERATORS = (1, 2)


class _Eval:
    """clang_Cursor_Evaluate and the operator kinds, which the Python bindings do not
    wrap. The operators come from the AST, not the tokens: inside a macro expansion
    every cursor's extent is the macro's use, so its tokens are the macro's name and
    arguments (`FLOAT_STATE(obj)`), not the `*` and `+` it expands to."""

    def __init__(self, ci):
        lib = ci.conf.lib
        self.lib = lib
        lib.clang_Cursor_Evaluate.argtypes = [ci.Cursor]
        lib.clang_Cursor_Evaluate.restype = ctypes.c_void_p
        lib.clang_EvalResult_getKind.argtypes = [ctypes.c_void_p]
        lib.clang_EvalResult_getKind.restype = ctypes.c_int
        lib.clang_EvalResult_getAsLongLong.argtypes = [ctypes.c_void_p]
        lib.clang_EvalResult_getAsLongLong.restype = ctypes.c_longlong
        lib.clang_EvalResult_dispose.argtypes = [ctypes.c_void_p]
        lib.clang_EvalResult_dispose.restype = None
        lib.clang_getCursorBinaryOperatorKind.argtypes = [ci.Cursor]
        lib.clang_getCursorBinaryOperatorKind.restype = ctypes.c_int
        lib.clang_getCursorUnaryOperatorKind.argtypes = [ci.Cursor]
        lib.clang_getCursorUnaryOperatorKind.restype = ctypes.c_int

    def binary(self, cursor) -> str | None:
        """A BINARY_OPERATOR's or COMPOUND_ASSIGNMENT_OPERATOR's operator."""
        return BINARY_OPERATORS.get(self.lib.clang_getCursorBinaryOperatorKind(cursor))

    def unary(self, cursor) -> tuple[str, bool] | None:
        """A UNARY_OPERATOR's operator and whether it is a prefix one."""
        kind = self.lib.clang_getCursorUnaryOperatorKind(cursor)
        if kind not in UNARY_OPERATORS:
            return None
        return UNARY_OPERATORS[kind], kind not in POSTFIX_OPERATORS

    def integer(self, cursor) -> int | None:
        result = self.lib.clang_Cursor_Evaluate(cursor)
        if not result:
            return None
        try:
            if self.lib.clang_EvalResult_getKind(result) != 1:  # CXEval_Int
                return None
            return self.lib.clang_EvalResult_getAsLongLong(result)
        finally:
            self.lib.clang_EvalResult_dispose(result)


def _add(offset, delta):
    """Adds a (retail, host) delta to an offset (retail, host, stride hint); None
    stays unknown. The hint, kept when the host offset is unknown (a variable
    index), is (host offset in the element, element host size, element count or None)."""
    retail, host, hint = offset
    retail = None if retail is None or delta[0] is None else retail + delta[0]
    host = None if host is None or delta[1] is None else host + delta[1]
    if hint is not None:
        hint = None if delta[1] is None else (hint[0] + delta[1], *hint[1:])
    return retail, host, hint


def _shift(refs, delta):
    """Adds a (retail, host) `delta` to each (source, offset) in `refs`."""
    return frozenset((source, _add(offset, delta)) for source, offset in refs)


def _index(refs, element_host_size, count=None):
    """An unknown index into an array of elements of `element_host_size` bytes, `count` of
    them where the array's declaration says so."""
    out = set()
    for source, (_, host, hint) in refs:
        if host is not None and element_host_size:
            hint = (host, element_host_size, count)
        out.add((source, (None, None, hint)))
    return frozenset(out)


UNKNOWN = (None, None)
ORIGIN = (0, 0, None)


class UnitScanner:
    """Follows retail label addresses and pointer parameters through the function
    definitions of one unit.

    A value is ("addr", refs), an address of some source plus an offset, or ("obj",
    refs), an lvalue designating the object there. A source is ("L", label) or ("P",
    function key, parameter index); an offset is (retail bytes, host bytes, hint),
    the first two None when unknown, the hint as in _add. Records:
    - each typed view an address reaches: an expression of type T * whose value
      derives from a source (`views`, at retail offsets);
    - each call that passes one on (`edges`);
    - each load or store of a scalar or pointer in a label (`accesses`: host
      offset, or for an unknown index the field's place in its element; width;
      whether a pointer; whether a store), for the views check."""

    def __init__(self, ci, tu, path: str, data: set[str], strings: set[str] = frozenset(),
                 objects: dict[str, str] | None = None):
        self.ci = ci
        self.K = ci.CursorKind
        self.T = ci.TypeKind
        self.tu = tu
        self.path = path
        self.data = data
        self.strings = strings
        self.walker = Walker(ci)
        self.eval = _Eval(ci)
        self.byte_kinds = (self.T.CHAR_S, self.T.SCHAR, self.T.UCHAR, self.T.CHAR_U)
        self.byte_parameters: set = set()
        self.types: dict[str, tuple | None] = {}
        self.views: dict = {}
        self.edges: dict = {}
        self.accesses: dict = {}
        self.recording = False
        self.locals: dict = {}
        # The heap check: retail-layout objects (name: the message of the sizeof
        # assertion that marks an override's record type as that object), the record
        # types this unit marks, the parameters its declarations type as one (seeds),
        # and every load or store at a known offset from a pointer parameter or from
        # a pointer loaded from a label or a parameter ("D" sources).
        self.objects = objects or {}
        self.designated: dict[str, str] = {}
        self.seeds: dict = {}
        self.source_accesses: dict = {}
        self.function = ""

    # Types -----------------------------------------------------------------

    def describe(self, pointee):
        """(spelling, ops, retail size, plain char) for a view of `pointee`, or None
        when the view tells nothing (void, bytes, an incomplete type)."""
        canonical = pointee.get_canonical()
        key = canonical.spelling
        if key in self.types:
            return self.types[key]
        found = None
        char = canonical.kind in (self.T.CHAR_S, self.T.CHAR_U)
        if canonical.kind not in (self.T.VOID, self.T.FUNCTIONPROTO, self.T.FUNCTIONNOPROTO) and \
                canonical.get_size() > 0:
            try:
                size, _ = self.walker.retail_size_align(canonical)
                ops: list = []
                self.walker.ops(canonical, 0, 0, ops)
                ops = datalayout.merge(ops)
                if char or any(op[2] != "b" for op in ops):
                    found = (pointee.spelling, tuple(tuple(op) for op in ops), size, char)
            except Unsupported:
                found = None
        self.types[key] = found
        return found

    def sizes(self, t) -> tuple:
        """(retail size, host size) of a pointee, for pointer arithmetic (void counts 1)."""
        canonical = t.get_canonical()
        if canonical.kind == self.T.VOID:
            return 1, 1
        try:
            return self.walker.retail_size_align(canonical)[0], canonical.get_size()
        except Unsupported:
            return UNKNOWN

    def count(self, cursor):
        """The element count of the array `cursor` decays from, or None when its declaration
        gives none (an extern of unknown size, a pointer, a cast)."""
        while cursor.type.get_canonical().kind != self.T.CONSTANTARRAY:
            children = list(cursor.get_children())
            if cursor.kind not in (self.K.UNEXPOSED_EXPR, self.K.PAREN_EXPR) or len(children) != 1:
                return None
            cursor = children[0]
        return cursor.type.get_canonical().get_array_size()

    def field_offset(self, member) -> tuple:
        """(retail, host) offset of a member in its record."""
        field = member.referenced
        if field is None or field.kind != self.K.FIELD_DECL:
            return UNKNOWN
        # libclang shows a member of an anonymous struct or union as a member of the
        # record that holds it, so add the anonymous member's own place, outwards.
        retail_total = host_total = 0
        for _ in range(8):
            parent = field.semantic_parent
            try:
                fields, _, _ = self.walker.record_layout(parent.type.get_canonical())
            except Unsupported:
                return UNKNOWN
            for cursor, retail, host in fields:
                if cursor == field:
                    retail_total += retail
                    host_total += host
                    break
            else:
                return UNKNOWN
            outer = parent.semantic_parent
            if parent.is_anonymous() and outer is not None \
                    and outer.kind in (self.K.STRUCT_DECL, self.K.UNION_DECL):
                try:
                    listed = any(cursor is not None and cursor == parent for cursor, _, _ in
                                 self.walker.record_layout(outer.type.get_canonical())[0])
                except Unsupported:
                    return UNKNOWN
                if listed:
                    field = parent
                    continue
            return retail_total, host_total
        return UNKNOWN

    # Functions -------------------------------------------------------------

    def takes_strings(self, function) -> bool:
        """Whether a function's `char *` parameters are strings: the C library's
        (the msl and OSReport regions) and variadic functions' (formats)."""
        return function.spelling in self.strings or function.type.is_function_variadic()

    def function_key(self, cursor) -> str:
        if cursor.storage_class == self.ci.StorageClass.STATIC:
            return f"{_shown(self.path)}:{cursor.spelling}"
        return cursor.spelling

    def designate(self) -> None:
        """Marks the record types this unit asserts to be a retail-layout object
        (`_Static_assert(sizeof(T) <= 0x270, "the actor payload is 0x270 bytes")`),
        and seeds each parameter a function declaration types as a pointer to one."""
        if not self.objects:
            return
        for cursor in self.tu.cursor.get_children():
            if cursor.kind != self.K.STATIC_ASSERT or cursor.location.file is None or \
                    cursor.location.file.name != self.path:
                continue
            tokens = self.tokens(cursor)
            if "sizeof" not in tokens:
                continue
            message = " ".join(t[1:-1] for t in tokens if t.startswith('"'))
            name = next((name for name, marker in self.objects.items() if marker in message), None)
            if name is None:
                continue
            for child in cursor.walk_preorder():
                if child.kind == self.K.TYPE_REF and child.referenced is not None:
                    self.designated[child.referenced.type.get_canonical().spelling] = name
                    break
        if not self.designated:
            return
        for cursor in self.tu.cursor.get_children():
            if cursor.kind != self.K.FUNCTION_DECL:
                continue
            for index, parameter in enumerate(cursor.get_arguments()):
                name = self.points_to_object(parameter.type)
                if name is not None:
                    self.seeds.setdefault((self.function_key(cursor), index, name),
                                          (_shown(self.path), parameter.location.line,
                                           f"declared {parameter.type.spelling}"))

    def points_to_object(self, t) -> str | None:
        """The retail-layout object a pointer type designates in this unit, or None."""
        canonical = t.get_canonical()
        if canonical.kind != self.T.POINTER:
            return None
        return self.designated.get(canonical.get_pointee().get_canonical().spelling)

    def scan(self) -> None:
        self.designate()
        for cursor in self.tu.cursor.get_children():
            if cursor.kind != self.K.FUNCTION_DECL or not cursor.is_definition():
                continue
            if cursor.location.file is None or cursor.location.file.name != self.path:
                continue
            body = [c for c in cursor.get_children() if c.kind == self.K.COMPOUND_STMT]
            if not body:
                continue
            key = self.function_key(cursor)
            self.function = key
            self.locals = {}
            self.byte_parameters = set()
            for index, parameter in enumerate(cursor.get_arguments()):
                canonical = parameter.type.get_canonical()
                if canonical.kind not in (self.T.POINTER, self.T.CONSTANTARRAY, self.T.INCOMPLETEARRAY):
                    continue
                source = ("P", key, index)
                self.locals[parameter.hash] = frozenset({(source, ORIGIN)})
                pointee = canonical.get_pointee() if canonical.kind == self.T.POINTER else canonical.element_type
                if pointee.get_canonical().kind in self.byte_kinds:
                    # A function that takes bytes and reads them wider inside is a
                    # byte routine (a copy, a compare): its casts say nothing about
                    # what its callers pass.
                    self.byte_parameters.add(source)
                self.recording = True
                self.record(source, 0, parameter.type, parameter.location.line, "parameter",
                            strings=self.takes_strings(cursor))
            # Locals are flow-insensitive: what any assignment gives them, everywhere.
            self.recording = False
            for _ in range(3):
                before = dict(self.locals)
                self.visit(body[0])
                if self.locals == before:
                    break
            self.recording = True
            self.visit(body[0])
            self.recording = False

    def record(self, source, offset, pointer_type, line, how, strings: bool = False) -> None:
        """Records a view of `source` + `offset` (retail) through `pointer_type`. A
        plain char view counts only as a string argument or parameter (`strings`):
        units use `char *` for any bytes too."""
        canonical = pointer_type.get_canonical()
        if canonical.kind != self.T.POINTER:
            return
        if source in self.byte_parameters and how != "parameter":
            return
        described = self.describe(canonical.get_pointee())
        if described is not None and (strings or not described[3]):
            self.views.setdefault((source, offset, described), (_shown(self.path), line, how))

    def access(self, cursor, refs, write: bool = False) -> None:
        """Records a load (or a store, `write`) of the scalar or pointer the lvalue
        `cursor` designates. Taking its address is neither."""
        canonical = cursor.type.get_canonical()
        if canonical.kind in (self.T.RECORD, self.T.CONSTANTARRAY, self.T.INCOMPLETEARRAY, self.T.VOID):
            return
        width = canonical.get_size()
        if width not in (1, 2, 4, 8):
            return
        pointer = canonical.kind == self.T.POINTER
        for source, (retail, host, hint) in refs:
            if source[0] in ("P", "D") and retail is not None and host is not None:
                key = (self.function, source, retail, host, width, pointer, write)
                self.source_accesses.setdefault(key, cursor.location.line)
            if source[0] != "L":
                continue
            key = (source[1], host, width, pointer, None if host is not None else hint, write)
            self.accesses.setdefault(key, cursor.location.line)

    def written(self, target, value) -> None:
        """Records a store to the lvalue `target` (its value `value`)."""
        if self.recording and value is not None and value[0] == "obj":
            self.access(target, value[1], write=True)

    def assign(self, var, value) -> None:
        if value is None or value[0] != "addr":
            return
        merged = dict(self.locals.get(var, frozenset()))
        for source, offset in value[1]:
            if source in merged and merged[source] != offset:
                merged[source] = tuple(a if a == b else None for a, b in zip(merged[source], offset))
            else:
                merged.setdefault(source, offset)
        self.locals[var] = frozenset(merged.items())

    def taint(self, target) -> None:
        while target.kind in (self.K.PAREN_EXPR, self.K.UNEXPOSED_EXPR) and list(target.get_children()):
            target = list(target.get_children())[-1]
        if target.kind == self.K.DECL_REF_EXPR and target.referenced is not None and \
                target.referenced.hash in self.locals:
            self.locals[target.referenced.hash] = _shift(self.locals[target.referenced.hash], UNKNOWN)

    # Expressions -----------------------------------------------------------

    def tokens(self, cursor) -> list[str]:
        return [t.spelling for t in cursor.get_tokens()]

    def operator(self, cursor, lhs) -> str | None:
        return self.eval.binary(cursor)

    def is_local(self, ref) -> bool:
        return ref is not None and ref.semantic_parent is not None and \
            ref.semantic_parent.kind != self.K.TRANSLATION_UNIT

    def visit(self, cursor):
        K = self.K
        kind = cursor.kind
        children = list(cursor.get_children())
        values = [self.visit(child) for child in children]
        value = None

        if kind == K.DECL_REF_EXPR:
            ref = cursor.referenced
            if ref is not None and ref.kind == K.VAR_DECL and names.label(ref.spelling) in self.data and \
                    not self.is_local(ref):
                value = ("obj", frozenset({(("L", names.label(ref.spelling)), ORIGIN)}))
            elif ref is not None and ref.hash in self.locals:
                value = ("addr", self.locals[ref.hash])
        elif kind == K.PAREN_EXPR and values:
            value = values[-1]
        elif kind in (K.UNEXPOSED_EXPR, K.CSTYLE_CAST_EXPR) and values and values[-1] is not None:
            inner, child = values[-1], children[-1]
            child_kind = child.type.get_canonical().kind
            if inner[0] == "addr":
                value = inner
            elif cursor.type.get_canonical().kind == self.T.POINTER and \
                    child_kind in (self.T.CONSTANTARRAY, self.T.INCOMPLETEARRAY):
                value = ("addr", inner[1])  # an array decays to its address
            elif kind == K.UNEXPOSED_EXPR and child_kind == cursor.type.get_canonical().kind and \
                    child_kind == self.T.RECORD:
                value = inner  # an implicit no-op around a structure lvalue
            else:
                if self.recording:
                    self.access(child, inner[1])  # a load of the scalar or pointer there
                if inner[0] == "obj" and child_kind == self.T.POINTER:
                    # A pointer loaded from a label or a parameter at a known host
                    # offset (a pointer global, a task's slot 0): the heap check
                    # follows the object it points at as a source of its own.
                    derived = frozenset((("D", source, host), ORIGIN) for source, (_, host, _) in inner[1]
                                        if source[0] in ("L", "P") and host is not None)
                    if derived:
                        value = ("addr", derived)
        elif kind == K.UNARY_OPERATOR and values and values[-1] is not None:
            op = self.eval.unary(cursor)
            if op is not None and op[0] == "&" and values[-1][0] == "obj":
                value = ("addr", values[-1][1])
            elif op is not None and op[0] == "*" and values[-1][0] == "addr":
                value = ("obj", values[-1][1])
            elif op is not None and op[0] in ("++", "--"):
                self.written(children[-1], values[-1])
                if values[-1][0] == "addr":
                    self.taint(children[-1])
        elif kind == K.ARRAY_SUBSCRIPT_EXPR and len(values) == 2:
            base, base_cursor = values[0], children[0]
            if base is not None and base[0] == "addr":
                pointer = base_cursor.type.get_canonical()
                if pointer.kind == self.T.POINTER:
                    retail, host = self.sizes(pointer.get_pointee())
                    index = self.eval.integer(children[1])
                    if index is None:
                        value = ("obj", _index(base[1], host, self.count(base_cursor)))
                    else:
                        value = ("obj", _shift(base[1], (None if retail is None else retail * index,
                                                         None if host is None else host * index)))
        elif kind == K.MEMBER_REF_EXPR and values and values[0] is not None:
            base, base_cursor = values[0], children[0]
            arrow = base_cursor.type.get_canonical().kind == self.T.POINTER
            if (arrow and base[0] == "addr") or (not arrow and base[0] == "obj"):
                value = ("obj", _shift(base[1], self.field_offset(cursor)))
        elif kind == K.BINARY_OPERATOR and len(values) == 2:
            op = self.operator(cursor, children[0]) if any(v is not None for v in values) else None
            if op == "=":
                self.written(children[0], values[0])
                target = children[0]
                while target.kind in (K.PAREN_EXPR, K.UNEXPOSED_EXPR) and list(target.get_children()):
                    target = list(target.get_children())[-1]
                if target.kind == K.DECL_REF_EXPR and self.is_local(target.referenced):
                    self.assign(target.referenced.hash, values[1])
                value = values[1] if values[1] is not None and values[1][0] == "addr" else None
            elif op in ("+", "-"):
                for side, other in ((0, 1), (1, 0)):
                    if values[side] is not None and values[side][0] == "addr" and \
                            children[side].type.get_canonical().kind == self.T.POINTER:
                        if op == "-" and side == 1:
                            break
                        retail, host = self.sizes(children[side].type.get_canonical().get_pointee())
                        index = self.eval.integer(children[other])
                        if index is None:
                            value = ("addr", _index(values[side][1], host, self.count(children[side])))
                            break
                        if op == "-":
                            index = -index
                        value = ("addr", _shift(values[side][1], (None if retail is None else retail * index,
                                                                  None if host is None else host * index)))
                        break
            elif op == ",":
                value = values[1]
        elif kind == K.COMPOUND_ASSIGNMENT_OPERATOR and values and values[0] is not None:
            self.written(children[0], values[0])
            self.taint(children[0])
        elif kind == K.CONDITIONAL_OPERATOR and len(values) == 3:
            arms = [v for v in values[1:] if v is not None and v[0] == "addr"]
            if arms:
                value = ("addr", frozenset().union(*(v[1] for v in arms)))
        elif kind == K.VAR_DECL and children:
            if values[-1] is not None and self.is_local(cursor):
                self.assign(cursor.hash, values[-1])
        elif kind == K.CALL_EXPR and self.recording:
            callee = cursor.referenced
            if callee is not None and callee.kind == K.FUNCTION_DECL:
                by_hash = {child.hash: value for child, value in zip(children, values)}
                key = self.function_key(callee)
                prototype = callee.type.get_canonical()
                parameters = list(prototype.argument_types()) if prototype.kind == self.T.FUNCTIONPROTO else []
                for index, argument in enumerate(cursor.get_arguments()):
                    argument_value = by_hash.get(argument.hash)
                    if argument_value is None or argument_value[0] != "addr":
                        continue
                    for source, (offset, _, _) in argument_value[1]:
                        if index < len(parameters):
                            self.record(source, offset, parameters[index], argument.location.line,
                                        f"argument {index + 1} of {callee.spelling}",
                                        strings=self.takes_strings(callee))
                        self.edges.setdefault((source, offset, key, index),
                                              (_shown(self.path), argument.location.line))

        if self.designated and kind.is_expression():
            name = self.points_to_object(cursor.type)
            if name is not None and (value is None or value[0] == "addr"):
                held = frozenset({(("H", name), ORIGIN)})
                value = ("addr", held if value is None else value[1] | held)

        if value is not None and value[0] == "addr" and self.recording:
            for source, (offset, _, _) in value[1]:
                self.record(source, offset, cursor.type, cursor.location.line, "view")
        return value


class EndianScanner:
    """Finds, in one unit's function bodies, accesses at one width into an object of
    another, whose result depends on byte order (the `endian` check):

    - `cast`: a pointer view of an integer or float type, explicit or implicit, of an
      object whose scalar at that offset is wider or narrower (`*(u16 *)&word`,
      `((s16 *)&copy)[i]`, `((u8 *)&field)[k]`, the high word of a double), when the
      view is read or written there, through pointer arithmetic, through a local
      pointer that is dereferenced, or by a function it is passed to (a byte view
      passed to a function is a byte routine: a copy, a clear, a checksum);
    - `union`: a union whose members the unit reads or writes at different widths
      over the same bytes (a word and its halves or bytes, a double and its words);
    - `memcpy`: a copy between objects whose scalars have different widths.

    A byte pointer's arithmetic (`(T *)((u8 *)base + 0x10)`) is the decomp's raw
    offset idiom, not a narrower view; a byte array viewed wider counts only when the
    function also indexes its bytes (fn_8012813C stores a word into a local `u8[]` and
    reads it back a byte at a time). A view of a label (a retail data or .bss symbol)
    is left to the data half of the check, which knows its swap."""

    ARITHMETIC = ("BOOL", "CHAR_U", "UCHAR", "USHORT", "UINT", "ULONG", "ULONGLONG", "CHAR_S", "SCHAR", "SHORT",
                  "INT", "LONG", "LONGLONG", "FLOAT", "DOUBLE", "ENUM")
    COPIES = ("memcpy", "memmove")

    def __init__(self, ci, tu, path: str, data: set[str], evaluate: _Eval):
        self.ci = ci
        self.K = ci.CursorKind
        self.T = ci.TypeKind
        self.tu = tu
        self.path = path
        self.data = data
        self.eval = evaluate
        self.arithmetic = {getattr(self.T, name) for name in self.ARITHMETIC}
        self.pointers = (self.T.POINTER, self.T.CONSTANTARRAY, self.T.INCOMPLETEARRAY)
        self.hits: dict = {}
        self.function = ""

    # Types -----------------------------------------------------------------

    def scalar(self, t):
        """(size, spelling) of an integer or float type, else None."""
        canonical = t.get_canonical()
        if canonical.kind in self.arithmetic and canonical.get_size() > 0:
            return canonical.get_size(), canonical.spelling
        return None

    def scalar_at(self, t, offset):
        """(size, spelling, offset in it) of the integer or float scalar of an object
        of type `t` that holds byte `offset` (arrays to their elements, records to the
        field there, a union to its largest member, as the loader swaps it), or
        None."""
        canonical = t.get_canonical()
        offset = offset or 0
        for _ in range(16):
            if canonical.kind in (self.T.CONSTANTARRAY, self.T.INCOMPLETEARRAY):
                canonical = canonical.element_type.get_canonical()
                size = canonical.get_size()
                if size > 0:
                    offset %= size
            elif canonical.kind == self.T.RECORD:
                found = None
                union = canonical.get_declaration().kind == self.K.UNION_DECL
                for field in canonical.get_fields():
                    bits = field.get_field_offsetof()
                    size = field.type.get_canonical().get_size()
                    if bits < 0 or size <= 0 or not bits // 8 <= offset < bits // 8 + size:
                        continue
                    if found is None or (union and size > found[0].get_size()):
                        found = (field.type.get_canonical(), offset - bits // 8)
                    if not union:
                        break
                if found is None:
                    return None
                canonical, offset = found
            else:
                break
        found = self.scalar(canonical)
        return None if found is None else found + (offset,)

    def pointee(self, t):
        canonical = t.get_canonical()
        if canonical.kind == self.T.POINTER:
            return canonical.get_pointee()
        if canonical.kind in (self.T.CONSTANTARRAY, self.T.INCOMPLETEARRAY):
            return canonical.element_type
        return None

    # Expressions -----------------------------------------------------------

    def children(self, cursor) -> list:
        return list(cursor.get_children())

    def strip(self, cursor):
        while cursor.kind in (self.K.PAREN_EXPR, self.K.UNEXPOSED_EXPR):
            children = self.children(cursor)
            if len(children) != 1:
                break
            cursor = children[0]
        return cursor

    def unary(self, cursor) -> str | None:
        """The prefix operator of a UNARY_OPERATOR, or None for a postfix one."""
        op = self.eval.unary(cursor)
        return op[0] if op is not None and op[1] else None

    def is_local(self, ref) -> bool:
        return ref is not None and ref.semantic_parent is not None and \
            ref.semantic_parent.kind != self.K.TRANSLATION_UNIT

    def origin(self, cursor, inner: set):
        """Follows a pointer expression back to where its address comes from:
        ("lvalue", the object's cursor, byte offset) for `&x` (plus arithmetic),
        ("pointer", the expression, byte offset) for a pointer or an array, or None.
        Casts passed on the way are marked `inner`, reported (if at all) as part of
        the outer view. An unknown offset is None."""
        offset = 0
        for _ in range(64):
            children = self.children(cursor)
            kind = cursor.kind
            if kind == self.K.PAREN_EXPR and children:
                cursor = children[-1]
                continue
            if kind in (self.K.UNEXPOSED_EXPR, self.K.CSTYLE_CAST_EXPR) and children:
                child = children[-1]
                if child.type.get_canonical().kind not in self.pointers:
                    return None
                if kind == self.K.CSTYLE_CAST_EXPR:
                    inner.add(cursor.hash)
                cursor = child
                continue
            if kind == self.K.UNARY_OPERATOR and children:
                if self.unary(cursor) == "&":
                    return "lvalue", self.strip(children[-1]), offset
                return None
            if kind == self.K.BINARY_OPERATOR and len(children) == 2 and \
                    cursor.type.get_canonical().kind == self.T.POINTER:
                sides = [c.type.get_canonical().kind in self.pointers for c in children]
                if sides.count(True) != 1:
                    return None
                side = sides.index(True)
                element = self.pointee(children[side].type)
                size = 1 if element is None or element.get_canonical().kind == self.T.VOID else \
                    element.get_canonical().get_size()
                index = self.eval.integer(children[1 - side])
                if index is None or offset is None or size <= 0:
                    offset = None
                else:
                    minus = self.eval.binary(cursor) == "-"
                    offset += (-index if minus else index) * size
                cursor = children[side]
                continue
            if cursor.type.get_canonical().kind in self.pointers:
                return "pointer", cursor, offset
            return None
        return None

    def local_of(self, cursor):
        """The local variable a pointer expression is (through parens, implicit
        casts, increments and pointer arithmetic), or None."""
        for _ in range(32):
            cursor = self.strip(cursor)
            children = self.children(cursor)
            if cursor.kind == self.K.DECL_REF_EXPR:
                ref = cursor.referenced
                return ref.hash if self.is_local(ref) else None
            if cursor.kind == self.K.UNARY_OPERATOR and children and self.unary(cursor) in ("++", "--", None):
                cursor = children[-1]
                continue
            if cursor.kind == self.K.BINARY_OPERATOR and len(children) == 2 and \
                    cursor.type.get_canonical().kind == self.T.POINTER:
                pointers = [c for c in children if c.type.get_canonical().kind in self.pointers]
                if len(pointers) != 1:
                    return None
                cursor = pointers[0]
                continue
            return None
        return None

    def use(self, cursor, stack):
        """How a view is used: ("access", bytes past the view) where it is
        dereferenced or indexed (None when the index is unknown), ("local", variable)
        when it is stored in a local pointer, ("call", callee) when passed to a
        function, else ("other",) (compared, stored elsewhere)."""
        child = cursor
        delta = 0
        width = self.pointee(cursor.type).get_canonical().get_size()
        for parent in reversed(stack):
            kind = parent.kind
            children = self.children(parent)
            if kind in (self.K.PAREN_EXPR, self.K.UNEXPOSED_EXPR):
                child = parent
                continue
            if kind == self.K.BINARY_OPERATOR and len(children) == 2 and \
                    parent.type.get_canonical().kind == self.T.POINTER:
                if all(c.type.get_canonical().kind in self.pointers for c in children):
                    target = self.strip(children[0])
                    if child.hash == children[1].hash and target.kind == self.K.DECL_REF_EXPR and \
                            self.is_local(target.referenced):
                        return "local", target.referenced.hash
                    return ("other",)
                # Pointer arithmetic: follow the result.
                other = children[1] if children[0].hash == child.hash else children[0]
                index = self.eval.integer(other)
                minus = self.eval.binary(parent) == "-"
                delta = None if index is None or delta is None else delta + (-index if minus else index) * width
                child = parent
                continue
            if kind == self.K.UNARY_OPERATOR:
                return ("access", delta) if self.unary(parent) == "*" else ("other",)
            if kind == self.K.ARRAY_SUBSCRIPT_EXPR:
                if not children or children[0].hash != child.hash:
                    return ("other",)
                index = self.eval.integer(children[1]) if len(children) > 1 else None
                return "access", None if index is None or delta is None else delta + index * width
            if kind == self.K.VAR_DECL:
                return "local", parent.hash
            if kind == self.K.CALL_EXPR:
                return "call", parent.spelling
            return ("other",)
        return ("other",)

    # Scanning --------------------------------------------------------------

    def add(self, kind: str, line: int, why: str) -> None:
        self.hits.setdefault((self.function, kind, line, why), None)

    def scan(self, function_key) -> None:
        for cursor in self.tu.cursor.get_children():
            if cursor.kind != self.K.FUNCTION_DECL or not cursor.is_definition():
                continue
            if cursor.location.file is None or cursor.location.file.name != self.path:
                continue
            self.function = function_key(cursor)
            self.pending: list = []
            self.pending_arrays: list = []
            self.dereferenced: set = set()
            self.byte_indexed: set = set()
            self.members: dict = {}
            self.visit(cursor, [], set())
            for variable, line, why in self.pending:
                if variable in self.dereferenced:
                    self.add("cast", line, why + " through a local pointer")
            for array, line, why in self.pending_arrays:
                if array in self.byte_indexed:
                    self.add("cast", line, why + ", whose bytes the function also indexes")
            self.unions()

    def visit(self, cursor, stack: list, inner: set) -> None:
        K = self.K
        kind = cursor.kind
        children = self.children(cursor)
        if kind in (K.CSTYLE_CAST_EXPR, K.UNEXPOSED_EXPR) and children and cursor.hash not in inner:
            self.view(cursor, children[-1], stack, inner)
        if kind == K.UNARY_OPERATOR and children and self.unary(cursor) == "*":
            variable = self.local_of(children[-1])
            if variable is not None:
                self.dereferenced.add(variable)
        elif kind == K.ARRAY_SUBSCRIPT_EXPR and children:
            variable = self.local_of(children[0])
            if variable is not None:
                self.dereferenced.add(variable)
            array = self.array_of(self.strip(children[0]))
            if array is not None and cursor.type.get_canonical().get_size() == 1:
                self.byte_indexed.add(array)
        elif kind == K.MEMBER_REF_EXPR:
            self.member(cursor, stack)
        elif kind == K.CALL_EXPR and cursor.spelling in self.COPIES:
            self.copy(cursor)
        stack.append(cursor)
        for child in children:
            self.visit(child, stack, inner)
        stack.pop()

    def view(self, cursor, child, stack, inner) -> None:
        target = cursor.type.get_canonical()
        source = child.type.get_canonical()
        if target.kind != self.T.POINTER or source.kind not in self.pointers:
            return
        view = self.scalar(target.get_pointee())
        if view is None:
            return
        if cursor.kind == self.K.UNEXPOSED_EXPR:
            # An implicit conversion counts only when it changes the pointee.
            before = self.pointee(source)
            if before is None or before.get_canonical().spelling.replace("const ", "").replace("volatile ", "") == \
                    target.get_pointee().get_canonical().spelling.replace("const ", "").replace("volatile ", ""):
                return
        found = self.origin(child, inner)
        if found is None:
            return
        how, where, offset = found
        array = None
        root = self.root(where) if how == "lvalue" or \
            where.type.get_canonical().kind in (self.T.CONSTANTARRAY, self.T.INCOMPLETEARRAY) else None
        if root is not None and root.kind == self.K.DECL_REF_EXPR and root.referenced is not None and \
                names.label(root.referenced.spelling) in self.data and not self.is_local(root.referenced):
            return  # in a label: the data half of the check
        if how == "lvalue":
            what = self.name(where)
            object_type = where.type
        else:
            object_type = self.pointee(where.type)
            if object_type is None:
                return
            size = object_type.get_canonical().get_size()
            if size > 0 and offset is not None:
                offset %= size  # a pointer into an array of them
            start = self.scalar_at(object_type, offset)
            if start is not None and start[0] == 1:
                # A byte pointer is the raw offset idiom. A byte array viewed wider
                # counts when the function also indexes its bytes (a word stored
                # into a byte buffer and read back a byte at a time, or the reverse).
                array = self.array_of(where)
                if array is None:
                    return
            what = f"what {self.name(self.strip(where))} points to"
        use = self.use(cursor, stack)
        if use[0] == "other" or (use[0] == "call" and view[0] == 1):
            return
        if use[0] == "access" and use[1] is not None and offset is not None:
            offset += use[1]
            size = object_type.get_canonical().get_size()
            if how == "pointer" and size > 0:
                offset %= size
        held = self.scalar_at(object_type, offset)
        if held is None or (held[0] == view[0] and not held[2]):
            return
        at = "" if offset in (0, None) else f" +0x{offset:X}"
        inside = f" (from its byte {held[2]})" if held[2] else ""
        why = f"{view[1]} view ({view[0]} bytes) of {what}{at}, a {held[0]}-byte {held[1]}{inside}"
        if array is not None:
            self.pending_arrays.append((array, cursor.location.line, why))
        elif use[0] == "local":
            self.pending.append((use[1], cursor.location.line, why))
        elif use[0] == "call":
            self.add("cast", cursor.location.line, f"{why}, passed to {use[1]}")
        else:
            self.add("cast", cursor.location.line, why)

    def array_of(self, cursor):
        """The declaration of the array variable or field an expression names, or None."""
        cursor = self.strip(cursor)
        if cursor.type.get_canonical().kind not in (self.T.CONSTANTARRAY, self.T.INCOMPLETEARRAY):
            return None
        if cursor.kind in (self.K.DECL_REF_EXPR, self.K.MEMBER_REF_EXPR) and cursor.referenced is not None:
            return cursor.referenced.hash
        return None

    def root(self, cursor):
        """The variable an lvalue lies in, through `.` members and subscripts of
        arrays (not through pointers), or None."""
        for _ in range(32):
            cursor = self.strip(cursor)
            children = self.children(cursor)
            if cursor.kind == self.K.DECL_REF_EXPR:
                return cursor
            if cursor.kind == self.K.MEMBER_REF_EXPR and children and \
                    children[0].type.get_canonical().kind == self.T.RECORD:
                cursor = children[0]
                continue
            if cursor.kind == self.K.ARRAY_SUBSCRIPT_EXPR and children:
                base = self.strip(children[0])
                if base.type.get_canonical().kind in (self.T.CONSTANTARRAY, self.T.INCOMPLETEARRAY):
                    cursor = base
                    continue
            return None
        return None

    def name(self, cursor) -> str:
        if cursor.kind == self.K.DECL_REF_EXPR and cursor.referenced is not None:
            ref = cursor.referenced
            if ref.kind == self.K.PARM_DECL:
                return f"parameter {ref.spelling}"
            return f"{'local' if self.is_local(ref) else 'global'} {ref.spelling}"
        if cursor.kind == self.K.MEMBER_REF_EXPR:
            return f"field {cursor.spelling}"
        if cursor.kind == self.K.ARRAY_SUBSCRIPT_EXPR:
            return f"an element of {self.name(self.strip(self.children(cursor)[0]))}"
        return "an object"

    def member(self, cursor, stack) -> None:
        """Records a member access into a union: the accessed scalar's byte range in
        the union and its width (the outermost member or subscript chain above it)."""
        children = self.children(cursor)
        field = cursor.referenced
        if not children or field is None or field.kind != self.K.FIELD_DECL:
            return
        parent = field.semantic_parent
        if parent is None or parent.kind != self.K.UNION_DECL:
            return
        union = parent.type.get_canonical().spelling
        offset = field.get_field_offsetof() // 8
        low, high = offset, offset + max(field.type.get_canonical().get_size(), 1)
        node = cursor
        known = True
        for outer in reversed(stack):
            if outer.kind == self.K.PAREN_EXPR or (
                    outer.kind == self.K.UNEXPOSED_EXPR and (
                        outer.type.get_canonical().spelling == node.type.get_canonical().spelling or
                        node.type.get_canonical().kind in (self.T.CONSTANTARRAY, self.T.INCOMPLETEARRAY))):
                node = outer  # parens, an array's decay, the load itself (not a conversion)
                continue
            outer_children = self.children(outer)
            if outer.kind == self.K.MEMBER_REF_EXPR and outer_children and outer_children[0].hash == node.hash and \
                    node.type.get_canonical().kind == self.T.RECORD and outer.referenced is not None and \
                    outer.referenced.get_field_offsetof() >= 0:
                if known:
                    low += outer.referenced.get_field_offsetof() // 8
                    high = low + max(outer.type.get_canonical().get_size(), 1)
                node = outer
                continue
            if outer.kind == self.K.ARRAY_SUBSCRIPT_EXPR and outer_children and outer_children[0].hash == node.hash:
                index = self.eval.integer(outer_children[1]) if len(outer_children) > 1 else None
                size = outer.type.get_canonical().get_size()
                if index is None or not known:
                    known = False  # anywhere in the array: the range stays the whole member
                else:
                    low += index * size
                    high = low + size
                node = outer
                continue
            break
        scalar = self.scalar(node.type)
        if scalar is None:
            return
        if known:
            high = low + scalar[0]
        self.members.setdefault(union, {}).setdefault((low, high, scalar[0], field.spelling), node.location.line)

    def unions(self) -> None:
        for union, accesses in sorted(self.members.items()):
            items = sorted(accesses.items())
            for index, ((low, high, width, name), line) in enumerate(items):
                for (other_low, other_high, other_width, other_name), other_line in items[index + 1:]:
                    # Two members (one member's own fields are a record's, not a union's).
                    if other_low < high and low < other_high and width != other_width and name != other_name:
                        first, second = sorted(((line, name, width), (other_line, other_name, other_width)))
                        self.add("union", second[0],
                                 f"{union}: member {first[1]} ({first[2]} bytes, line {first[0]}) and member "
                                 f"{second[1]} ({second[2]} bytes) share bytes")

    def copy(self, cursor) -> None:
        arguments = list(cursor.get_arguments())
        if len(arguments) < 2:
            return
        held = []
        for argument in arguments[:2]:
            stripped = self.strip(argument)
            element = self.pointee(stripped.type)
            held.append(None if element is None else self.scalar_at(element, 0))
        held = [None if h is None or h[2] else h for h in held]
        if held[0] and held[1] and held[0][0] != held[1][0]:
            self.add("memcpy", cursor.location.line,
                     f"{cursor.spelling} from {held[1][1]} ({held[1][0]} bytes) into {held[0][1]} ({held[0][0]} bytes)")


_DATA: set[str] = set()
_STRINGS: set[str] = set()
_OBJECTS: dict[str, str] = {}


def _init_worker(data: set[str], strings: set[str] = frozenset(), objects: dict[str, str] | None = None) -> None:
    global _DATA, _STRINGS, _OBJECTS
    _DATA = data
    _STRINGS = strings
    _OBJECTS = objects or {}
    datalayout._init_worker(data)


def scan_entry(entry: dict) -> dict:
    """One unit's facts: declarations of data symbols, typed views, calls and accesses."""
    import clang.cindex as ci

    if not COMPILED_RE.search(entry["file"]):
        return {"declarations": {}, "views": [], "edges": [], "accesses": [], "seeds": [], "source_accesses": [],
                "endian": []}
    declarations = datalayout._declarations(entry)
    shown = _shown(entry["file"])
    tu = ci.Index.create().parse(entry["file"], args=datalayout._compile_args(entry))
    scanner = UnitScanner(ci, tu, entry["file"], _DATA, _STRINGS, _OBJECTS)
    scanner.scan()
    endian = EndianScanner(ci, tu, entry["file"], _DATA, scanner.eval)
    endian.scan(scanner.function_key)
    return {"declarations": {key: dict(value, unit=shown) for key, value in declarations.items()},
            "views": sorted((key + where for key, where in scanner.views.items()), key=repr),
            "edges": sorted((key + where for key, where in scanner.edges.items()), key=repr),
            "accesses": sorted(((shown,) + key + (line,) for key, line in scanner.accesses.items()), key=repr),
            "seeds": sorted((key + where for key, where in scanner.seeds.items()), key=repr),
            "source_accesses": sorted(((shown,) + key + (line,)
                                          for key, line in scanner.source_accesses.items()), key=repr),
            "endian": sorted((key + (shown,) for key in endian.hits), key=repr)}


def string_functions(decomp: Path, symbols: dict) -> set[str]:
    """The C library's functions (and OSReport's), whose `char *` parameters are strings."""
    regions = [region for region in load_regions(decomp) if region.key in STRING_REGIONS]
    return {name for name, symbol in symbols.items() if symbol.kind == "function"
            and any(region.contains(symbol.address) for region in regions)}


def collect(build: Path, data: set[str], jobs: int, strings: set[str] = frozenset(),
            objects: dict[str, str] | None = None) -> list[dict]:
    """Every compiled unit's facts (scan_entry), in a fixed order."""
    commands = json.loads((build / "compile_commands.json").read_text(encoding="utf-8"))
    # A source the build generates (language_letters_bin.c) declares no retail data, and isn't there
    # until something is built: these checks run on a build that is only configured.
    commands = [entry for entry in commands if build.resolve() not in Path(entry["file"]).resolve().parents]
    commands.sort(key=lambda entry: os.path.relpath(entry["file"], REPO_ROOT))
    with Pool(jobs, initializer=_init_worker, initargs=(data, strings, objects)) as pool:
        return pool.map(scan_entry, commands, chunksize=8)


# ---------------------------------------------------------------------------
# Following parameters across functions

def propagate(views: list, edges: list) -> dict:
    """Every typed view each source reaches, directly or through the parameters of the
    functions it is passed to (transitively, up to MAX_ROUNDS calls deep).

    Returns {source: {(offset, type description): provenance}}."""
    reached: dict = {}
    for source, offset, described, unit, line, how in views:
        reached.setdefault(source, {}).setdefault((offset, described), f"{unit}:{line}: {how} as {described[0]} *")
    calls: dict = {}
    for source, offset, callee, index, unit, line in edges:
        calls.setdefault(source, []).append((offset, ("P", callee, index), f"{unit}:{line}: passed to "
                                                                             f"{callee.split(':')[-1]} argument "
                                                                             f"{index + 1}"))
    for _ in range(MAX_ROUNDS):
        changed = False
        for source, outgoing in calls.items():
            mine = reached.setdefault(source, {})
            for offset, parameter, where in outgoing:
                for (inner_offset, described), provenance in list(reached.get(parameter, {}).items()):
                    total = None if offset is None or inner_offset is None else offset + inner_offset
                    key = (total, described)
                    if key not in mine:
                        mine[key] = f"{where}; {provenance}"
                        changed = True
        if not changed:
            break
    return reached


# ---------------------------------------------------------------------------
# The tables check

def coverage(retail: dict) -> tuple[int, bytearray, bytearray]:
    """(image start, kind per byte, run start flags) from the image's swap program:
    kind 0 for bytes the program leaves alone, else the scalar width."""
    start = int(retail["image"]["start"], 16)
    end = int(retail["image"]["end"], 16)
    kinds = bytearray(end - start)
    starts = bytearray(end - start)
    for offset, kind, count, stride in retail["image"]["swaps"]:
        width = SCALAR_SIZES[kind]
        for index in range(count):
            at = offset + index * stride
            kinds[at:at + width] = bytes([width]) * width
            starts[at] = 1
    return start, kinds, starts


def compare(described, base: int, extent: tuple[int, int], image: tuple) -> dict:
    """How a view of `described` at retail address `base` reads the image inside
    `extent`: counts of scalars the swap program leaves in disc order, host pointers
    (8 bytes where retail has 4), and, for a plain char view, bytes it swaps."""
    start, kinds, _ = image
    low, high = extent
    _, ops, size, char = described
    found = {"unswapped": 0, "pointer": 0, "string": 0}
    if char:
        for at in range(max(base, low), min(base + max(size, 1), high)):
            if kinds[at - start]:
                found["string"] += 1
        return found
    for retail, _, kind, count, stride, _ in ops:
        if kind == "b":
            continue
        width = WIDTHS[kind]
        for index in range(count):
            at = base + retail + index * stride
            if at < low or at + width > high:
                continue
            if kind == "p":
                found["pointer"] += 1
            elif not any(kinds[at - start:at - start + width]):
                found["unswapped"] += 1
    return found


class Image:
    """The retail image's symbols: which one holds an address, and whether the
    tables check looks at it (initialized, laid out in the image, not curated)."""

    INITIALIZED = (".data", ".rodata", ".sdata", ".sdata2")

    def __init__(self, symbols: dict, retail: dict, curated: set[str]):
        self.coverage = coverage(retail)
        self.start = self.coverage[0]
        self.end = self.start + len(self.coverage[1])
        self.symbols = symbols
        self.skipped = set(retail["symbols"]) | curated
        ordered = sorted((s.address, -s.size, name) for name, s in symbols.items()
                         if s.size and self.start <= s.address < self.end)
        self.addresses = [address for address, _, _ in ordered]
        self.names = [name for _, _, name in ordered]

    def checked(self, name: str) -> bool:
        symbol = self.symbols.get(name)
        return symbol is not None and name not in self.skipped and symbol.section in self.INITIALIZED and \
            self.start <= symbol.address < self.end

    def holder(self, address: int) -> str | None:
        """The symbol whose extent holds `address` (the first of aliases)."""
        import bisect
        index = bisect.bisect_right(self.addresses, address) - 1
        while index >= 0:
            symbol = self.symbols[self.names[index]]
            if symbol.address + symbol.size > address:
                return self.names[index]
            if self.addresses[index] < address - 0x10000:
                break
            index -= 1
        return None


def table_hits(symbols: dict, retail: dict, curated: set[str], reached: dict, declared: dict) -> dict:
    """Per symbol in the retail image: the views that read scalars its layout leaves in
    disc order, host pointers, or (plain char views) bytes it swaps.

    A view at a known offset is charged to the symbol that holds its address, which
    is another one when a unit reaches a pool through one label (base + 0x7D4). A
    view at an unknown offset (a variable index) counts only when the swap program
    swaps nothing in the label's own extent and the label is not used as a pool."""
    image = Image(symbols, retail, curated)
    hits: dict = {}

    def add(name, offset, described, provenance, found, unknown):
        if found["unswapped"] or found["pointer"] or found["string"]:
            kind = "unswapped" if found["unswapped"] else "pointer" if found["pointer"] else "string"
            hits.setdefault(name, []).append({"kind": kind, "offset": offset, "type": described[0],
                                              "unknown_offset": unknown, "where": provenance})

    for source, views in reached.items():
        if source[0] != "L" or source[1] not in symbols:
            continue
        label = symbols[source[1]]
        pool = any(offset is not None and not 0 <= offset < label.size for offset, _ in views)
        for (offset, described), provenance in sorted(views.items(), key=lambda item: repr(item[0])):
            if offset is None:
                name = source[1]
                if pool or not image.checked(name):
                    continue
                own = image.coverage[1][label.address - image.start:label.address + label.size - image.start]
                if any(own) and not described[3]:
                    continue
                if described[2] > label.size:
                    continue
                add(name, None, described, provenance,
                    compare(described, label.address, (label.address, label.address + label.size), image.coverage),
                    True)
                continue
            address = label.address + offset
            name = image.holder(address)
            if name is None or not image.checked(name):
                continue
            symbol = symbols[name]
            if name != source[1]:
                provenance = f"{source[1]}+0x{offset:X}: {provenance}"
            add(name, address - symbol.address, described, provenance,
                compare(described, address, (symbol.address, symbol.address + symbol.size), image.coverage), False)
    for name, decls in declared.items():
        if not image.checked(name):
            continue
        symbol = symbols[name]
        for decl in decls:
            if decl.get("error"):
                continue
            ops, _, _, _ = datalayout.resolve(decl, symbol.size)
            ops = datalayout.clip(ops, symbol.size)
            described = (decl["type"], tuple(tuple(op) for op in ops), symbol.size, False)
            add(name, 0, described, f"{decl['unit']}: declared {decl['type']}",
                compare(described, symbol.address, (symbol.address, symbol.address + symbol.size), image.coverage),
                False)
    return hits


# ---------------------------------------------------------------------------
# The views check

def expand(ops: list) -> list[tuple[int, int, str]]:
    """(retail offset, host offset, kind) of every scalar in `ops`."""
    out = []
    for retail, host, kind, count, retail_stride, host_stride in ops:
        for index in range(count):
            out.append((retail + index * retail_stride, host + index * host_stride, kind))
    return out


def _clash(layout: list, host: int, width: int, pointer: bool) -> str | None:
    """How an access of `width` bytes at `host` disagrees with a host layout (sorted
    (host start, host end, kind, retail) of its scalars and pointers), or None: a
    pointer access that is not exactly one of the layout's pointers, or a scalar
    access that overlaps one. Bytes in the layout are opaque and agree with
    anything."""
    import bisect
    end = host + width
    index = max(bisect.bisect_left(layout, (host - 8,)), 0)
    for low, high, kind, retail in layout[index:]:
        if low >= end:
            break
        if high <= host:
            continue
        if low == host and high == end and (kind == "p") == pointer:
            return None
        if not pointer and kind != "p":
            continue  # two scalars: a byte order question, not a layout one
        what = "a pointer" if kind == "p" else f"a {high - low}-byte scalar"
        return f"{what} at host +0x{low:X} (retail +0x{retail:X})"
    return None


def view_hits(symbols: dict, retail: dict, accesses: list) -> dict:
    """Per symbol laid out on its own with pointers: the units whose reads and writes
    of it disagree with the host layout config/retail_data.json gives it, which
    follows one unit's declared type. A unit that reads a pointer slot as a 4-byte
    integer, or a field at a retail offset that the layout moved, reads the wrong
    bytes (decision 0008)."""
    layouts = {}
    for name, entry in retail["symbols"].items():
        if name not in symbols or not any(op[2] == "p" for op in entry["ops"]):
            continue
        scalars = sorted((host, host + (8 if kind == "p" else SCALAR_SIZES[kind]), kind, retail_offset)
                         for retail_offset, host, kind in expand(entry["ops"]) if kind != "b")
        layouts[name] = (entry, scalars)
    hits: dict = {}
    writers: dict = {}
    for unit, name, host, width, pointer, hint, write, line in accesses:
        if name not in layouts:
            continue
        entry, scalars = layouts[name]
        if host is not None:
            places = [host]
        elif hint is not None:
            # An unknown index: the field in every element, since a stride that differs
            # from the layout's can fall on like fields in the first few (a 12-byte view
            # of 16-byte records meets a pointer only in the third).
            field, size, count = hint
            places = [field + k * size for k in range(entry["host_size"] // size if count is None else count)]
        else:
            continue
        clash = None
        for place in places:
            if place < 0 or place + width > entry["host_size"]:
                continue
            why = _clash(scalars, place, width, pointer)
            if why:
                clash = (place, why)
                break
        if clash is None:
            if write:
                writers.setdefault(name, set()).add(unit)
            continue
        place, why = clash
        what = "a pointer" if pointer else f"{width} bytes"
        verb = "writes" if write else "reads"
        found = hits.setdefault(name, {"layout": entry["source"], "views": [], "writes": False})
        found["views"].append({"view": f"{unit}:{line}",
                               "why": f"{verb} {what} at host +0x{place:X}, where the layout has {why}"})
        found["writes"] |= write
    for name, found in hits.items():
        # Both sides store: one leaves the other's bytes stale (a 4-byte store of 0
        # into a pointer slot keeps the high half).
        found["both_write"] = found["writes"] and bool(writers.get(name))
    return hits


# ---------------------------------------------------------------------------
# The heap check

TASK_SLOT0 = 0x28  # host offset of a task's slot 0 (src/game/include/task.h, decision 0009)
TASK_SLOT0_RETAIL = 0x24  # its retail offset, which a raw-offset view of the host header reads


def _places(ops) -> dict:
    """{retail offset: (host offset, kind)} of a layout's scalars and pointers."""
    return {retail + index * stride: (host + index * host_stride, kind)
            for retail, host, kind, count, stride, host_stride in ops if kind != "b" for index in range(count)}


def field_hits(names_of_data, reached: dict, declared: dict) -> dict:
    """Per symbol some view of which holds a pointer: the pairs of types that put the field of
    one retail offset at two host offsets."""
    hits: dict = {}
    for name in names_of_data:
        types: dict = {}
        for (offset, described), provenance in sorted(reached.get(("L", name), {}).items(), key=repr):
            if offset == 0 and not described[3]:
                types.setdefault(described[0], (_places(described[1]), provenance))
        for value in declared.get(name, []):
            if value.get("ops"):
                types.setdefault(value["type"], (_places(value["ops"]), f"{value['unit']}: declared {value['type']}"))
        if not any(kind == "p" for places, _ in types.values() for _, kind in places.values()):
            continue
        ordered = sorted(types.items())
        for index, (first, (mine, my_where)) in enumerate(ordered):
            for second, (theirs, their_where) in ordered[index + 1:]:
                apart = [at for at in sorted(set(mine) & set(theirs)) if mine[at][0] != theirs[at][0]]
                if apart:
                    at = apart[0]
                    hits.setdefault(name, []).append({
                        "view": f"{first} and {second}",
                        "why": f"retail +0x{at:X} is host +0x{mine[at][0]:X} in one ({my_where}) and "
                               f"+0x{theirs[at][0]:X} in the other ({their_where}), {len(apart)} field(s) apart"})
    return hits


def load_heap_objects(path: Path = ALLOWLIST) -> dict:
    """{name: {"marker", "size", "seeds", "tasks", "globals"}} from
    config/layout_checks.json's `heap_objects`: the retail-layout heap objects, the
    message of the sizeof assertion that marks an override's record type as one, the
    object's retail size, and the access paths no declaration shows ({name: note}):
    functions reached only through a dispatch table, whose first parameter is the
    object (`seeds`); task functions whose task's slot 0 holds it (`tasks`); and
    pointer globals that hold it (`globals`)."""
    if not path.exists():
        return {}
    loaded = json.loads(path.read_text(encoding="utf-8")).get("heap_objects", {})
    return {name: {"marker": entry["marker"], "size": int(entry["size"], 0), "seeds": entry.get("seeds", {}),
                   "tasks": entry.get("tasks", {}), "globals": entry.get("globals", {})}
            for name, entry in loaded.items() if not name.startswith("_")}


def describe_source(source) -> str:
    if source[0] == "P":
        return f"{source[1]} argument {source[2] + 1}"
    if source[0] == "D":
        return f"*({describe_source(source[1])} + 0x{source[2]:X})"
    return source[1]


def heap_reach(objects: dict, seeds: list, edges: list) -> dict:
    """The sources each retail-layout object reaches: the parameters the overrides
    declare as a pointer to it or pass it to, the curated paths (dispatch-table
    functions, task slot 0, pointer globals), the sources a unit passes unchanged to a
    parameter declared as one, and, transitively, the parameters a reached source is
    passed on to unchanged (offset 0).

    Returns {source: {object: provenance}}, a source being ("P", function key,
    parameter index) or ("D", base source, host offset) for a pointer loaded there."""
    reached: dict = {}
    queue = []

    def reach(source, name, provenance):
        if name not in reached.setdefault(source, {}):
            reached[source][name] = provenance
            queue.append((source, name))

    for name, entry in sorted(objects.items()):
        for function, note in sorted(entry["seeds"].items()):
            reach(("P", function, 0), name, f"config/layout_checks.json: {note}")
        for function, note in sorted(entry["tasks"].items()):
            reach(("D", ("P", function, 0), TASK_SLOT0), name, f"config/layout_checks.json: {note}")
        for label, note in sorted(entry["globals"].items()):
            reach(("D", ("L", names.label(label)), 0), name, f"config/layout_checks.json: {note}")
    declared: dict = {}
    for function, index, name, unit, line, how in seeds:
        reach(("P", function, index), name, f"{unit}:{line}: {how}")
        declared.setdefault(("P", function, index), (name, f"{unit}:{line}: {how}"))
    calls: dict = {}
    for source, offset, callee, index, unit, line in edges:
        if offset != 0 or source[0] not in ("H", "P", "D"):
            continue
        where = f"{unit}:{line}: passed to {callee.split(':')[-1]} argument {index + 1}"
        if source[0] == "H":
            if source[1] in objects:
                reach(("P", callee, index), source[1], where)
        else:
            calls.setdefault(source, []).append((("P", callee, index), where))
            # What a unit passes unchanged to a parameter an override declares as the
            # object is the object (fn_80099F28 handed its task's slot 0 to fn_8015E600).
            if ("P", callee, index) in declared:
                name, how = declared[("P", callee, index)]
                reach(source, name, f"{where}, declared there as the {name} ({how})")
    while queue:
        source, name = queue.pop()
        for callee, where in calls.get(source, ()):
            reach(callee, name, f"{where}; {reached[source][name]}")
    return reached


def heap_hits(objects: dict, reached: dict, accesses: list) -> dict:
    """Per function: its loads and stores, at a known offset inside a retail-layout
    object one of its sources reaches, that read the object through a host layout: a
    host pointer (8 bytes where retail keeps a 4-byte guest address, decision 0008)
    or a field at a host offset that a pointer before it moved."""
    hits: dict = {}
    for unit, function, source, retail, host, width, pointer, write, line in accesses:
        for name, provenance in reached.get(source, {}).items():
            if not 0 <= retail < objects[name]["size"]:
                continue
            verb = "writes" if write else "reads"
            if pointer and width == 8:
                why = f"{verb} a host pointer at retail +0x{retail:X}, where the {name} keeps a 4-byte guest address"
            elif host != retail:
                why = f"{verb} {width} bytes of retail +0x{retail:X} at host +0x{host:X}"
            else:
                continue
            if source[0] == "D" and source[2] == TASK_SLOT0_RETAIL:
                why += f"; it was loaded from +0x{TASK_SLOT0_RETAIL:X}, a task's slot 0 at its retail offset (task.h)"
            found = hits.setdefault(function, {"object": name, "via": provenance, "views": []})
            found["views"].append({"view": f"{unit}:{line}", "why": f"{describe_source(source)} ({name}) {why}"})
    return hits


# ---------------------------------------------------------------------------
# The endian check

def _scalars(layout: list, low: int, high: int) -> list:
    """The (start, end) of the swapped scalars of a sorted layout (start, end) that
    overlap [low, high)."""
    import bisect
    index = max(bisect.bisect_left(layout, (low - 8,)), 0)
    return [(start, end) for start, end in layout[index:index + 16] if start < high and low < end]


def _order(scalars: list, place: int, width: int) -> str | None:
    """How an access of `width` bytes at `place` reads scalars the loader swapped at
    another width, or None when it reads exactly one of them, or bytes it leaves."""
    if not scalars or scalars == [(place, place + width)]:
        return None
    shown = ", ".join(f"{end - start} bytes at +0x{start:X}" for start, end in scalars)
    return f"where the loader swaps {shown}"


def endian_data_hits(symbols: dict, retail: dict, accesses: list) -> dict:
    """Per data symbol: the loads and stores whose width or offset cuts across the
    scalars the loader byte-swaps (config/retail_data.json, which follows one unit's
    declared type): a halfword read of a word the loader swapped as a word reads the
    other half on the host. A symbol the loader does not fill (.bss) has no swap; its
    loads are checked against the stores the units make, which play that part, at
    known offsets only (an unknown index into .bss says nothing about which record
    field it reaches).
    Bytes the loader leaves in disc order are the tables check's."""
    start, kinds, starts = coverage(retail)
    end = start + len(kinds)
    own: dict = {}
    for name, entry in retail["symbols"].items():
        own[name] = (entry["host_size"], sorted((host, host + SCALAR_SIZES[kind])
                                                for _, host, kind in expand(entry["ops"]) if kind not in ("b", "p")))
    hits: dict = {}
    stores: dict = {}
    loads: dict = {}

    def places(host, hint):
        # An unknown index: the field in the first element, which the others repeat.
        if host is not None:
            return [host]
        return [hint[0]] if hint is not None else []

    def image_scalars(address, width):
        """The swapped scalars of the image overlapping [address, address + width)."""
        found = []
        at = address
        while at > start and kinds[at - start] and not starts[at - start]:
            at -= 1
        while at < address + width and at < end:
            size = kinds[at - start]
            if size and starts[at - start]:
                found.append((at, at + size))
                at += size
            else:
                at += 1
        return [(low, high) for low, high in found if low < address + width and address < high]

    for unit, name, host, width, pointer, hint, write, line in accesses:
        symbol = symbols.get(name)
        if pointer or symbol is None:
            continue
        for place in places(host, hint):
            if place < 0:
                continue
            why = None
            if name in own:
                size, layout = own[name]
                if place + width <= size:
                    why = _order(_scalars(layout, place, place + width), place, width)
            elif start <= symbol.address < end and symbol.section in Image.INITIALIZED:
                if place + width <= symbol.size:
                    found = image_scalars(symbol.address + place, width)
                    why = _order([(low - symbol.address, high - symbol.address) for low, high in found],
                                 place, width)
            elif host is None:
                break  # .bss at an unknown index: no layout says which record field it is
            else:
                (stores if write else loads).setdefault(name, []).append((place, width, unit, line))
                continue
            if why:
                verb = "writes" if write else "reads"
                hits.setdefault(name, []).append({"view": f"{unit}:{line}",
                                                  "why": f"{verb} {width} bytes at +0x{place:X}, {why}"})
                break
    for name, reads in loads.items():
        layout = sorted({(place, place + width) for place, width, _, _ in stores.get(name, ())})
        for place, width, unit, line in reads:
            clash = [(low, high) for low, high in layout if low < place + width and place < high]
            if all(found == (place, place + width) for found in clash):
                continue
            writers = sorted({f"{u}:{l}" for p, w, u, l in stores[name] if (p, p + w) in clash})
            shown = ", ".join(f"{high - low} bytes at +0x{low:X}" for low, high in clash)
            hits.setdefault(name, []).append({"view": f"{unit}:{line}",
                                              "why": f"reads {width} bytes at +0x{place:X}, where {writers[0]} "
                                                     f"stores {shown}"})
    return hits


def endian_heap_hits(objects: dict, reached: dict, accesses: list) -> dict:
    """Per function: its loads, at a known offset inside a retail-layout heap object
    (the heap check's reach), that cut across another access at another width: a
    store (fn_80222C80 stored the volume list's key as one word, whose high half every
    reader takes), or, where no reached store shows the width, the loads most units
    make there (the odd one out is reported). Pointers are the heap check's."""
    spans: dict = {}
    for unit, function, source, retail, host, width, pointer, write, line in accesses:
        if pointer:
            continue
        for name in reached.get(source, {}):
            if 0 <= retail < objects[name]["size"]:
                found = spans.setdefault(name, {}).setdefault((retail, retail + width), {"stores": {}, "loads": {}})
                found["stores" if write else "loads"].setdefault(function, f"{unit}:{line}")
    hits: dict = {}
    for name, found in sorted(spans.items()):
        ordered = sorted(found.items())
        for index, (span, mine) in enumerate(ordered):
            for other, theirs in ordered:
                if other == span or not (other[0] < span[1] and span[0] < other[1]):
                    continue
                if theirs["stores"]:
                    culprits, against = mine["loads"], f"a store of {other[1] - other[0]} bytes at +0x{other[0]:X} " \
                                                       f"({min(theirs['stores'].values())})"
                elif not mine["stores"] and len(mine["loads"]) < len(theirs["loads"]):
                    culprits, against = mine["loads"], f"{len(theirs['loads'])} function(s) read " \
                                                       f"{other[1] - other[0]} bytes at +0x{other[0]:X}"
                else:
                    continue
                for function, where in culprits.items():
                    hits.setdefault(function, []).append({
                        "view": where, "why": f"reads {span[1] - span[0]} bytes of the {name} at retail "
                                              f"+0x{span[0]:X}, where {against}"})
    return hits


# ---------------------------------------------------------------------------
# Disc ranking (local only)

def read_dol(path: Path) -> bytes:
    """The main DOL from a GameCube disc image (.iso/.gcm) or a main.dol."""
    with open(path, "rb") as handle:
        head = handle.read(0x440)
        if len(head) >= 0x20 and struct.unpack(">I", head[0x1C:0x20])[0] == 0xC2339F3D:
            dol_offset = struct.unpack(">I", head[0x420:0x424])[0]
            handle.seek(dol_offset)
            header = handle.read(0x100)
            offsets = struct.unpack(">18I", header[0:72])
            sizes = struct.unpack(">18I", header[144:216])
            size = max(o + s for o, s in zip(offsets, sizes) if s)
            handle.seek(dol_offset)
            return handle.read(size)
    data = path.read_bytes()
    if path.suffix.lower() != ".dol":
        raise SystemExit(f"{path}: not a GameCube disc image (.iso/.gcm) or a .dol")
    return data


def dol_reader(dol: bytes):
    offsets = struct.unpack(">18I", dol[0:72])
    addresses = struct.unpack(">18I", dol[72:144])
    sizes = struct.unpack(">18I", dol[144:216])

    def read(address: int, size: int) -> bytes | None:
        for offset, base, length in zip(offsets, addresses, sizes):
            if base <= address and address + size <= base + length:
                return dol[offset + address - base:offset + address - base + size]
        return None
    return read


def rank(data: bytes) -> dict:
    """What a table's disc bytes look like, as shares of its nonzero words or
    halfwords: plausible big-endian floats, retail addresses (0x80000000 to
    0x81800000), halfwords that are small big-endian but large little-endian, and
    printable bytes."""
    words = [struct.unpack(">I", data[i:i + 4])[0] for i in range(0, len(data) - 3, 4)]
    nonzero = [w for w in words if w]
    floats = sum(1 for w in nonzero if 1e-4 < abs(struct.unpack(">f", struct.pack(">I", w))[0]) < 1e6)
    addresses = sum(1 for w in nonzero if 0x80000000 <= w < 0x81800000)
    halves = [data[i:i + 2] for i in range(0, len(data) - 1, 2)]
    nonzero_halves = [h for h in halves if any(h)]
    small = sum(1 for h in nonzero_halves
                if abs(struct.unpack(">h", h)[0]) < 0x1000 <= abs(struct.unpack("<h", h)[0]))
    printable = sum(1 for c in data if 32 <= c < 127)
    return {"floats": floats / len(nonzero) if nonzero else 0.0,
            "addresses": addresses / len(nonzero) if nonzero else 0.0,
            "halfwords": small / len(nonzero_halves) if nonzero_halves else 0.0,
            "text": printable / len(data) if data else 0.0}


# ---------------------------------------------------------------------------

def load_allowlist(path: Path = ALLOWLIST) -> dict:
    """{check: {symbol: "fine" or "known bug"}} from config/layout_checks.json: the
    hits that are fine (`tables`, `views`, `fields`, for `heap` the function, for `endian` the
    function or data symbol) and the real ones still to fix (`known_bugs`), each with
    a one-line note."""
    allowed: dict = {"tables": {}, "views": {}, "fields": {}, "heap": {}, "endian": {}}
    if not path.exists():
        return allowed
    loaded = json.loads(path.read_text(encoding="utf-8"))
    for check in allowed:
        # A global the port has named (config/names.json) is its lbl_<address> here.
        for name in loaded.get(check, {}):
            allowed[check][names.label(name)] = "fine"
        for name in loaded.get("known_bugs", {}).get(check, {}):
            name = names.label(name)
            if name in allowed[check]:
                raise SystemExit(f"config/layout_checks.json: {name} is both fine and a known bug ({check})")
            allowed[check][name] = "known bug"
    return allowed


def _summary(check: str, hits: dict, allow: dict) -> str:
    fine = sum(1 for name in hits if allow.get(name) == "fine")
    known = sum(1 for name in hits if allow.get(name) == "known bug")
    return (f"layoutcheck {check}: {len(hits)} symbol(s) hit; {fine} allowlisted as fine, {known} known bug(s) "
            f"to fix, {len(hits) - fine - known} new")


def _declared(results: list[dict]) -> dict:
    by_symbol: dict = {}
    for result in results:
        for key, value in result["declarations"].items():
            name, canonical = key.split("\0")
            by_symbol.setdefault(name, {}).setdefault(canonical, value)
    return {name: list(decls.values()) for name, decls in sorted(by_symbol.items())}


def _format_offset(offset) -> str:
    return "+?" if offset is None else f"+0x{offset:X}"


def _show(*parts, **kwargs) -> None:
    """Print with each global and function under the name config/names.json gives it: the
    checks work in symbols.txt names (lbl_<address>), the sources and configs use the names."""
    print(*(names.to_names(str(part)) for part in parts), **kwargs)


def run_tables(args, results, data, curated, allow) -> list[str]:
    views = [_freeze(v) for result in results for v in result["views"]]
    edges = [_freeze(e) for result in results for e in result["edges"]]
    retail = json.loads(datalayout.OUTPUT.read_text(encoding="utf-8"))
    hits = table_hits(data, retail, curated, propagate(views, edges), _declared(results))
    disc = args.disc or os.environ.get("SKIES_DISC")
    # Local only: the disc's bytes rank the hits on the terminal and go nowhere else.
    read = dol_reader(read_dol(Path(disc))) if disc else None
    problems = []
    for name, found in sorted(hits.items()):
        symbol = data[name]
        score = ""
        if read is not None and (raw := read(symbol.address, symbol.size)) is not None:
            score = " [disc: " + ", ".join(f"{share:.0%} {what}" for what, share in rank(raw).items()) + "]"
        first = found[0]
        line = (f"{name} ({symbol.section} 0x{symbol.address:08X}, 0x{symbol.size:X} bytes): "
                f"{'/'.join(sorted({f['kind'] for f in found}))}: {len(found)} view(s); first {first['type']} "
                f"at {_format_offset(first['offset'])} via {first['where']}{score}")
        if args.verbose or read is not None:
            _show((f"[{allow[name]}] " if name in allow else "") + line)
            if args.verbose:
                for f in found[1:]:
                    _show(f"    {f['kind']}: {f['type']} at {_format_offset(f['offset'])} via {f['where']}")
        if name not in allow:
            problems.append(line)
    problems += [f"{name}: allowlisted in config/layout_checks.json (tables) but no longer hits; remove it"
                 for name in sorted(set(allow) - set(hits))]
    _show(_summary("tables", hits, allow))
    return problems


def run_views(args, results, data, curated, allow) -> list[str]:
    retail = json.loads(datalayout.OUTPUT.read_text(encoding="utf-8"))
    hits = view_hits(data, retail, [_freeze(a) for result in results for a in result["accesses"]])
    problems = []
    for name, found in sorted(hits.items()):
        views = found["views"]
        both = "; views that disagree both store into it" if found["both_write"] else \
            "; the disagreeing views store into it" if found["writes"] else ""
        line = (f"{name} (laid out by {found['layout']}): {len(views)} access(es) disagree{both}; first "
                f"{views[0]['view']}: {views[0]['why']}")
        if args.verbose:
            _show((f"[{allow[name]}] " if name in allow else "") + line)
            for view in views[1:]:
                _show(f"    {view['view']}: {view['why']}")
        if name not in allow:
            problems.append(line)
    problems += [f"{name}: allowlisted in config/layout_checks.json (views) but no longer hits; remove it"
                 for name in sorted(set(allow) - set(hits))]
    _show(_summary("views", hits, allow))
    return problems


def run_fields(args, results, data, allow) -> list[str]:
    reached = propagate([_freeze(v) for result in results for v in result["views"]],
                        [_freeze(e) for result in results for e in result["edges"]])
    hits = field_hits(sorted(data), reached, _declared(results))
    problems = []
    for name, views in sorted(hits.items()):
        line = f"{name}: {len(views)} pair(s) of types disagree; first {views[0]['view']}: {views[0]['why']}"
        if args.verbose:
            _show((f"[{allow[name]}] " if name in allow else "") + line)
            for view in views[1:]:
                _show(f"    {view['view']}: {view['why']}")
        if name not in allow:
            problems.append(line)
    problems += [f"{name}: allowlisted in config/layout_checks.json (fields) but no longer hits; remove it"
                 for name in sorted(set(allow) - set(hits))]
    _show(_summary("fields", hits, allow))
    return problems


def run_heap(args, results, objects, allow) -> list[str]:
    reached = heap_reach(objects, [_freeze(s) for result in results for s in result["seeds"]],
                         [_freeze(e) for result in results for e in result["edges"]])
    hits = heap_hits(objects, reached, [_freeze(a) for result in results for a in result["source_accesses"]])
    problems = []
    for function, found in sorted(hits.items()):
        views = found["views"]
        line = (f"{function} ({found['object']}): {len(views)} access(es) through a host layout; first "
                f"{views[0]['view']}: {views[0]['why']}; reached via {found['via']}")
        if args.verbose:
            _show((f"[{allow[function]}] " if function in allow else "") + line)
            for view in views[1:]:
                _show(f"    {view['view']}: {view['why']}")
        if function not in allow:
            problems.append(line)
    problems += [f"{function}: allowlisted in config/layout_checks.json (heap) but no longer hits; remove it"
                 for function in sorted(set(allow) - set(hits))]
    _show(_summary("heap", hits, allow).replace("symbol(s)", "function(s)"))
    return problems


def run_endian(args, results, data, objects, allow) -> list[str]:
    retail = json.loads(datalayout.OUTPUT.read_text(encoding="utf-8"))
    hits: dict = {}
    for result in results:
        for function, kind, line, why, unit in (_freeze(h) for h in result["endian"]):
            hits.setdefault(function, []).append({"view": f"{unit}:{line}", "why": f"{kind}: {why}"})
    for name, found in endian_data_hits(data, retail, [_freeze(a) for result in results
                                                       for a in result["accesses"]]).items():
        hits.setdefault(name, []).extend(found)
    reached = heap_reach(objects, [_freeze(s) for result in results for s in result["seeds"]],
                         [_freeze(e) for result in results for e in result["edges"]])
    for function, found in endian_heap_hits(objects, reached, [_freeze(a) for result in results
                                                               for a in result["source_accesses"]]).items():
        hits.setdefault(function, []).extend(found)
    problems = []
    for name, views in sorted(hits.items()):
        line = f"{name}: {len(views)} access(es) at another width; first {views[0]['view']}: {views[0]['why']}"
        if args.verbose:
            _show((f"[{allow[name]}] " if name in allow else "") + line)
            for view in views[1:]:
                _show(f"    {view['view']}: {view['why']}")
        if name not in allow:
            problems.append(line)
    problems += [f"{name}: allowlisted in config/layout_checks.json (endian) but no longer hits; remove it"
                 for name in sorted(set(allow) - set(hits))]
    _show(_summary("endian", hits, allow).replace("symbol(s)", "function(s) or symbol(s)"))
    return problems


def _freeze(value):
    """Lists from a worker back into the tuples the checks compare."""
    if isinstance(value, list):
        return tuple(_freeze(v) for v in value)
    return value


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("command", choices=("tables", "views", "fields", "heap", "endian", "check"),
                        help="`check` runs all five over one pass of the units")
    parser.add_argument("--decomp", type=Path, default=DEFAULT_DECOMP)
    parser.add_argument("--build", type=Path, default=DEFAULT_BUILD,
                        help="a configured build directory (its compile_commands.json)")
    parser.add_argument("--jobs", type=int, default=os.cpu_count() or 4)
    parser.add_argument("--disc", help="local only: a disc image (.iso/.gcm) or main.dol whose bytes rank the "
                                       "table hits (also SKIES_DISC); never in CI, and nothing is written")
    parser.add_argument("-v", "--verbose", action="store_true", help="list every hit, allowlisted ones included")
    args = parser.parse_args()
    args.build = args.build.resolve()

    decomp = addressed(args.decomp)
    symbols = load_symbols(decomp)
    data = {name: symbol for name, symbol in symbols.items() if symbol.kind != "function"
            and symbol.section != ".text" and not name.startswith("jumptable_")}
    curated = set(datalayout.load_curated())
    allow = load_allowlist()
    objects = load_heap_objects()
    results = collect(args.build, set(data), args.jobs, string_functions(decomp, symbols),
                      {name: entry["marker"] for name, entry in objects.items()})
    problems = []
    if args.command in ("tables", "check"):
        problems += run_tables(args, results, data, curated, allow["tables"])
    if args.command in ("views", "check"):
        problems += run_views(args, results, data, curated, allow["views"])
    if args.command in ("fields", "check"):
        problems += run_fields(args, results, data, allow["fields"])
    if args.command in ("heap", "check"):
        problems += run_heap(args, results, objects, allow["heap"])
    if args.command in ("endian", "check"):
        problems += run_endian(args, results, data, objects, allow["endian"])
    for problem in problems:
        _show(problem, file=sys.stderr)
    if problems:
        print(f"layoutcheck: {len(problems)} problem(s). Declare the real type in the source that reads the "
              f"symbol, curate its layout in config/data_layouts.json, name the half or byte the console reads "
              f"(endian), or (when it is fine) allowlist it with a one-line note in config/layout_checks.json",
              file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
