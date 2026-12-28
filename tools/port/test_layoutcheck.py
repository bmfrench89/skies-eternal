"""Tests for the retail table and shared view checks (python3 -m unittest discover -s tools/port).

The libclang tests run where `clang.cindex` imports (`pip install libclang`) and are
skipped elsewhere."""

import json
import tempfile
import unittest
from pathlib import Path
from types import SimpleNamespace

import layoutcheck as lc

try:
    import clang.cindex  # noqa: F401
    HAVE_CLANG = True
except ImportError:
    HAVE_CLANG = False

START = 0x80000000


def symbol(address, size, section=".data"):
    return SimpleNamespace(address=address, size=size, section=section, kind="object")


def retail(swaps, own=None, end=0x100):
    return {"image": {"start": f"0x{START:08X}", "end": f"0x{START + end:08X}", "swaps": swaps},
            "symbols": own or {}}


VEC3 = ("Vec3f", ((0, 0, "w", 3, 4, 4),), 12, False)
S16 = ("short", ((0, 0, "h", 1, 2, 2),), 2, False)
CHAR = ("char", ((0, 0, "b", 1, 1, 1),), 1, True)
POINTERS = ("Callbacks", ((0, 0, "p", 2, 4, 8),), 8, False)


class FieldsTest(unittest.TestCase):
    # A quad whose pointer at +0x04 the drawer declares and the maker keeps as bytes.
    DRAWER = ("Quad", ((0, 0, "p", 2, 4, 8), (8, 16, "w", 2, 4, 4)), 16, False)
    MAKER = {"type": "QuadView", "unit": "maker.c", "ops": [[0, 0, "p", 1, 4, 8], [4, 8, "b", 4, 1, 1],
                                                          [8, 12, "w", 2, 4, 4]]}
    REACHED = {("L", "lbl_A"): {(0, DRAWER): "drawer.c:1: parameter as Quad *"}}

    def test_two_views_that_part_after_a_pointer_hit(self):
        hits = lc.field_hits(["lbl_A"], self.REACHED, {"lbl_A": [self.MAKER]})
        self.assertEqual(list(hits), ["lbl_A"])
        self.assertIn("retail +0x8 is host +0x10 in one", hits["lbl_A"][0]["why"])

    def test_views_that_agree_do_not_hit(self):
        same = dict(self.MAKER, ops=[list(op) for op in self.DRAWER[1]])
        self.assertEqual(lc.field_hits(["lbl_A"], self.REACHED, {"lbl_A": [same]}), {})

    def test_without_a_pointer_there_is_nothing_to_move(self):
        views = [{"type": name, "unit": "a.c", "ops": [[0, at, "w", 1, 4, 4]]} for name, at in (("A", 0), ("B", 4))]
        self.assertEqual(lc.field_hits(["lbl_A"], {}, {"lbl_A": views}), {})


class TablesTest(unittest.TestCase):
    symbols = {"lbl_A": symbol(START, 0x30), "lbl_B": symbol(START + 0x30, 0x10), "lbl_C": symbol(START + 0x40, 0x10)}

    def hits(self, reached, swaps=(), curated=(), declared=None, own=None):
        return lc.table_hits(self.symbols, retail(list(swaps), own), set(curated), reached, declared or {})

    def test_a_typed_view_of_unswapped_bytes_hits(self):
        hits = self.hits({("L", "lbl_A"): {(0xC, VEC3): "user.c:3: view as Vec3f *"}})
        self.assertEqual(list(hits), ["lbl_A"])
        self.assertEqual(hits["lbl_A"][0]["kind"], "unswapped")

    def test_a_view_the_program_swaps_does_not_hit(self):
        self.assertEqual(self.hits({("L", "lbl_A"): {(0xC, VEC3): "x"}}, swaps=[[0xC, "w", 3, 4]]), {})

    def test_curated_and_own_layout_symbols_are_cleared(self):
        reached = {("L", "lbl_A"): {(0, VEC3): "x"}}
        self.assertEqual(self.hits(reached, curated=["lbl_A"]), {})
        self.assertEqual(self.hits(reached, own={"lbl_A": {}}), {})

    def test_a_pool_view_is_charged_to_the_symbol_it_reads(self):
        hits = self.hits({("L", "lbl_A"): {(0x34, S16): "pool.c:9: view as short *"}})
        self.assertEqual(list(hits), ["lbl_B"])
        self.assertEqual(hits["lbl_B"][0]["offset"], 4)
        self.assertIn("lbl_A+0x34", hits["lbl_B"][0]["where"])

    def test_an_unknown_offset_counts_only_in_a_table_with_no_swaps(self):
        reached = {("L", "lbl_C"): {(None, S16): "sine.c:14: view as short *"}}
        self.assertEqual(list(self.hits(reached)), ["lbl_C"])
        self.assertEqual(self.hits(reached, swaps=[[0x40, "h", 1, 2]]), {})

    def test_an_unknown_offset_into_a_pool_is_skipped(self):
        reached = {("L", "lbl_C"): {(None, S16): "x", (0x40, CHAR): "y"}}
        self.assertEqual(self.hits(reached), {})

    def test_a_host_pointer_view_of_retail_data_hits(self):
        hits = self.hits({("L", "lbl_B"): {(0, POINTERS): "x"}}, swaps=[[0x30, "w", 4, 4]])
        self.assertEqual(hits["lbl_B"][0]["kind"], "pointer")

    def test_a_string_view_of_swapped_words_hits(self):
        hits = self.hits({("L", "lbl_B"): {(4, CHAR): "fmt.c:7: argument 2 of sprintf as char *"}},
                         swaps=[[0x30, "w", 4, 4]])
        self.assertEqual(hits["lbl_B"][0]["kind"], "string")

    def test_a_declared_type_the_layout_left_as_bytes_hits(self):
        declared = {"lbl_B": [{"type": "s16[8]", "element": False, "retail_size": 16, "host_size": 16,
                               "ops": [[0, 0, "h", 8, 2, 2]], "unit": "a.c"}]}
        self.assertEqual(list(self.hits({}, declared=declared)), ["lbl_B"])


class PropagateTest(unittest.TestCase):
    def test_views_follow_arguments_into_callees(self):
        views = [(("P", "helper", 0), 0, S16, "helper.c", 5, "parameter"),
                 (("P", "inner", 1), 4, VEC3, "inner.c", 9, "view")]
        edges = [(("L", "lbl_A"), 8, "helper", 0, "user.c", 3),
                 (("P", "helper", 0), 2, "inner", 1, "helper.c", 6)]
        reached = lc.propagate(views, edges)
        self.assertIn((8, S16), reached[("L", "lbl_A")])
        self.assertIn((14, VEC3), reached[("L", "lbl_A")])
        self.assertIn("passed to helper argument 1", reached[("L", "lbl_A")][(8, S16)])

    def test_an_unknown_offset_stays_unknown(self):
        reached = lc.propagate([(("P", "f", 0), 4, S16, "f.c", 1, "view")], [(("L", "x"), None, "f", 0, "u.c", 2)])
        self.assertIn((None, S16), reached[("L", "x")])


class ViewsTest(unittest.TestCase):
    symbols = {"lbl_P": symbol(START, 4, ".sbss"), "lbl_R": symbol(START + 8, 0xC, ".bss")}
    layouts = {"lbl_P": {"source": "type void *", "size": 4, "host_size": 8, "ops": [[0, 0, "p", 1, 4, 8]]},
               # struct { int a; void *p; int b; }: the pointer moves b to host +0x10.
               "lbl_R": {"source": "type R", "size": 12, "host_size": 24,
                         "ops": [[0, 0, "w", 1, 4, 4], [4, 8, "p", 1, 4, 8], [8, 16, "w", 1, 4, 4]]}}

    def hits(self, accesses):
        return lc.view_hits(self.symbols, {"symbols": self.layouts}, accesses)

    def test_a_word_store_into_a_pointer_hits(self):
        hits = self.hits([("a.c", "lbl_P", 0, 4, False, None, True, 7)])
        self.assertTrue(hits["lbl_P"]["writes"])
        self.assertIn("a pointer at host +0x0", hits["lbl_P"]["views"][0]["why"])

    def test_both_sides_storing_is_flagged(self):
        hits = self.hits([("a.c", "lbl_P", 0, 4, False, None, True, 7), ("b.c", "lbl_P", 0, 8, True, None, True, 3)])
        self.assertTrue(hits["lbl_P"]["both_write"])

    def test_the_pointer_itself_agrees(self):
        self.assertEqual(self.hits([("b.c", "lbl_P", 0, 8, True, None, False, 3)]), {})

    def test_a_field_at_its_retail_offset_hits(self):
        # b read at host +8 (its retail offset) lands in the pointer.
        self.assertIn("lbl_R", self.hits([("c.c", "lbl_R", 8, 4, False, None, False, 1)]))
        self.assertEqual(self.hits([("c.c", "lbl_R", 16, 4, False, None, False, 1)]), {})

    def test_an_unknown_index_checks_the_field_in_every_element(self):
        # A 4-byte stride over 8-byte pointers: the second element lands in the first pointer.
        self.assertIn("lbl_P", self.hits([("d.c", "lbl_P", None, 4, False, (0, 4, None), False, 1)]))

    def test_scalars_alone_are_not_a_layout_question(self):
        self.assertEqual(self.hits([("e.c", "lbl_R", 0, 1, False, None, False, 1)]), {})

    def test_a_retail_stride_hits_past_the_second_element(self):
        # The journal's records {word; word; pointer}, 0xC bytes in retail and 0x10 here, read at
        # +4 with the retail stride: elements 0 and 1 land on words, element 2 in a pointer.
        records = {"lbl_T": {"source": "curated", "size": 0x30, "host_size": 0x40,
                             "ops": [[0, 0, "w", 4, 12, 16], [4, 4, "w", 4, 12, 16], [8, 8, "p", 4, 12, 16]]}}
        symbols = {"lbl_T": symbol(START, 0x30)}
        def hits(hint):
            return lc.view_hits(symbols, {"symbols": records}, [("f.c", "lbl_T", None, 4, False, hint, False, 1)])
        self.assertIn("host +0x1C", hits((4, 12, None))["lbl_T"]["views"][0]["why"])
        self.assertEqual(hits((4, 16, None)), {})
        self.assertEqual(hits((0, 4, 2)), {})  # a declared bound: a two-word array, not the table


ACTOR = {"actor": {"marker": "the actor payload is 0x270 bytes", "size": 0x270, "seeds": {}, "tasks": {},
                   "globals": {}}}


class HeapTest(unittest.TestCase):
    def test_reach_follows_seeds_overrides_and_unchanged_arguments(self):
        objects = {"actor": dict(ACTOR["actor"], seeds={"handler": "table"}, tasks={"task": "slot 0"},
                                 globals={"lbl_P": "player"})}
        seeds = [("declared", 1, "actor", "src/game/a.c", 3, "declared Actor *")]
        edges = [(("H", "actor"), 0, "passed", 0, "src/game/a.c", 9),
                 (("P", "handler", 0), 0, "inner", 2, "handler.c", 4),
                 (("P", "handler", 0), 0x38, "vector", 0, "handler.c", 5),
                 (("D", ("P", "task", 0), 0x28), 0, "from_task", 0, "task.c", 6),
                 (("D", ("L", "lbl_P"), 0), 0, "from_global", 0, "g.c", 7)]
        reached = lc.heap_reach(objects, seeds, edges)
        for source in (("P", "handler", 0), ("P", "declared", 1), ("P", "passed", 0), ("P", "inner", 2),
                       ("P", "from_task", 0), ("P", "from_global", 0)):
            self.assertIn("actor", reached[source], source)
        self.assertNotIn(("P", "vector", 0), reached)  # a field's address, not the actor
        self.assertIn("passed to inner argument 3", reached[("P", "inner", 2)]["actor"])

    def test_reach_follows_an_argument_back_from_a_declared_parameter(self):
        # fn_80099F28 read its task's slot 0 at retail +0x24 and passed it to
        # fn_8015E600, whose override declares the actor: the slot holds the actor.
        seeds = [("declared", 0, "actor", "src/game/a.c", 3, "declared Actor *")]
        slot = ("D", ("P", "task", 0), 0x24)
        edges = [(slot, 0, "declared", 0, "task.c", 6),
                 (slot, 0, "other", 1, "task.c", 7),
                 (("D", ("P", "task", 0), 0x30), 0x38, "declared", 0, "task.c", 8)]  # a field's address
        reached = lc.heap_reach(ACTOR, seeds, edges)
        self.assertIn("declared there as the actor", reached[slot]["actor"])
        self.assertIn("actor", reached[("P", "other", 1)])
        self.assertNotIn(("D", ("P", "task", 0), 0x30), reached)
        hits = lc.heap_hits(ACTOR, reached, [("task.c", "task", slot, 0x1C8, 0x1C8, 8, True, False, 9)])
        self.assertIn("host pointer at retail +0x1C8", hits["task"]["views"][0]["why"])
        self.assertIn("slot 0 at its retail offset", hits["task"]["views"][0]["why"])

    def test_hits(self):
        reached = {("P", "f", 0): {"actor": "seed"}, ("D", ("L", "lbl_P"), 0): {"actor": "player"}}
        accesses = [("f.c", "f", ("P", "f", 0), 0xE8, 0xE8, 8, True, False, 3),      # host pointer
                    ("f.c", "f", ("P", "f", 0), 0x18C, 0x190, 4, False, False, 4),   # moved by it
                    ("f.c", "f", ("P", "f", 0), 0x170, 0x170, 2, False, True, 5),    # in place
                    ("f.c", "f", ("P", "f", 0), 0x280, 0x288, 8, True, False, 6),    # past the actor
                    ("g.c", "g", ("D", ("L", "lbl_P"), 0), 0x1B8, 0x1B8, 8, True, False, 7),
                    ("h.c", "h", ("P", "h", 0), 0xE8, 0xE8, 8, True, False, 8)]      # not reached
        hits = lc.heap_hits(ACTOR, reached, accesses)
        self.assertEqual(sorted(hits), ["f", "g"])
        self.assertEqual(len(hits["f"]["views"]), 2)
        self.assertIn("host pointer at retail +0xE8", hits["f"]["views"][0]["why"])
        self.assertIn("retail +0x18C at host +0x190", hits["f"]["views"][1]["why"])
        self.assertIn("*(lbl_P + 0x0)", hits["g"]["views"][0]["why"])

    def test_endian_widths_of_a_field(self):
        reached = {("P", "f", 0): {"actor": "seed"}, ("P", "g", 0): {"actor": "seed"}, ("P", "h", 0): {"actor": "seed"}}
        stored = [("f.c", "f", ("P", "f", 0), 0x10, 0x10, 4, False, True, 3),     # a word store
                  ("g.c", "g", ("P", "g", 0), 0x12, 0x12, 2, False, False, 4),    # its retail low half
                  ("h.c", "h", ("P", "h", 0), 0x10, 0x10, 4, False, False, 5)]    # the word: fine
        hits = lc.endian_heap_hits(ACTOR, reached, stored)
        self.assertEqual(sorted(hits), ["g"])
        self.assertIn("a store of 4 bytes at +0x10 (f.c:3)", hits["g"][0]["why"])
        # No store in reach: the odd load out.
        loads = [("g.c", "g", ("P", "g", 0), 0x12, 0x12, 2, False, False, 4),
                 ("h.c", "h", ("P", "h", 0), 0x12, 0x12, 2, False, False, 5),
                 ("f.c", "f", ("P", "f", 0), 0x10, 0x10, 4, False, False, 3),
                 ("f.c", "f", ("P", "f", 0), 0xE8, 0xE8, 8, True, False, 6)]       # a pointer: the heap check's
        self.assertEqual(sorted(lc.endian_heap_hits(ACTOR, reached, loads)), ["f"])

    def test_objects_from_the_allowlist(self):
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "checks.json"
            path.write_text(json.dumps({"heap_objects": {"_comment": "x", "actor": {
                "marker": "m", "size": "0x270", "seeds": {"fn_A": "n"}}}}))
            self.assertEqual(lc.load_heap_objects(path),
                             {"actor": {"marker": "m", "size": 0x270, "seeds": {"fn_A": "n"}, "tasks": {},
                                        "globals": {}}})


class EndianDataTest(unittest.TestCase):
    # lbl_W: a word the loader swaps at +0 and halfwords at +4 and +6; lbl_O: its own
    # layout (a pointer, then a word); lbl_Z: .bss, filled only by the units.
    symbols = {"lbl_W": symbol(START, 8), "lbl_O": symbol(START + 8, 8), "lbl_Z": symbol(START + 0x40, 8, ".bss")}
    retail = retail([[0, "w", 1, 4], [4, "h", 2, 2]], own={"lbl_O": {
        "source": "type O", "size": 8, "host_size": 16, "ops": [[0, 0, "p", 1, 4, 8], [4, 8, "w", 1, 4, 4]]}})

    def hits(self, accesses):
        return lc.endian_data_hits(self.symbols, self.retail, accesses)

    def test_a_half_of_a_swapped_word_hits(self):
        hits = self.hits([("a.c", "lbl_W", 0, 2, False, None, False, 3)])
        self.assertIn("reads 2 bytes at +0x0, where the loader swaps 4 bytes at +0x0", hits["lbl_W"][0]["why"])
        self.assertIn("lbl_W", self.hits([("a.c", "lbl_W", 3, 1, False, None, True, 3)]))  # a byte of it

    def test_the_swapped_widths_agree(self):
        self.assertEqual(self.hits([("a.c", "lbl_W", 0, 4, False, None, False, 1),
                                    ("a.c", "lbl_W", 6, 2, False, None, False, 2),
                                    ("a.c", "lbl_W", 0, 8, True, None, False, 3)]), {})

    def test_a_word_over_two_swapped_halves_hits(self):
        self.assertIn("2 bytes at +0x4, 2 bytes at +0x6",
                      self.hits([("a.c", "lbl_W", 4, 4, False, None, False, 1)])["lbl_W"][0]["why"])

    def test_an_unknown_index_checks_the_first_element(self):
        self.assertIn("lbl_W", self.hits([("a.c", "lbl_W", None, 2, False, (0, 8), False, 1)]))
        self.assertEqual(self.hits([("a.c", "lbl_W", None, 2, False, (6, 8), False, 1)]), {})

    def test_an_own_layout_symbol_at_host_offsets(self):
        self.assertIn("lbl_O", self.hits([("a.c", "lbl_O", 8, 2, False, None, False, 1)]))
        self.assertEqual(self.hits([("a.c", "lbl_O", 8, 4, False, None, False, 1)]), {})

    def test_bss_loads_against_stores(self):
        stores = [("s.c", "lbl_Z", 0, 4, False, None, True, 9)]
        hits = self.hits(stores + [("r.c", "lbl_Z", 2, 2, False, None, False, 4)])
        self.assertIn("where s.c:9 stores 4 bytes at +0x0", hits["lbl_Z"][0]["why"])
        self.assertEqual(self.hits(stores + [("r.c", "lbl_Z", 0, 4, False, None, False, 4)]), {})
        self.assertEqual(self.hits([("r.c", "lbl_Z", 2, 2, False, None, False, 4)]), {})  # nothing stores

    def test_an_unknown_index_into_bss_is_skipped(self):
        self.assertEqual(self.hits([("s.c", "lbl_Z", 0, 4, False, None, True, 9),
                                    ("c.c", "lbl_Z", None, 1, False, (0, 1), True, 2)]), {})


class AllowlistTest(unittest.TestCase):
    def test_fine_and_known_bugs(self):
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "checks.json"
            path.write_text(json.dumps({"tables": {"a": "fine"}, "views": {},
                                        "known_bugs": {"views": {"b": "bug"}}}))
            self.assertEqual(lc.load_allowlist(path), {"tables": {"a": "fine"}, "views": {"b": "known bug"}, "fields": {},
                                                       "heap": {}, "endian": {}})
            path.write_text(json.dumps({"views": {"b": "fine"}, "known_bugs": {"views": {"b": "bug"}}}))
            with self.assertRaises(SystemExit):
                lc.load_allowlist(path)


class RankTest(unittest.TestCase):
    def test_floats_and_text(self):
        import struct
        shares = lc.rank(struct.pack(">3f", 1.0, 2.5, -3.0) + b"ab\0\0")
        self.assertAlmostEqual(shares["floats"], 0.75)
        self.assertEqual(shares["addresses"], 0.0)


@unittest.skipUnless(HAVE_CLANG, "needs libclang (pip install libclang)")
class ScannerTest(unittest.TestCase):
    """Small units through the libclang scanner, as compiled units would be."""

    DATA = {"lbl_A", "lbl_B", "lbl_C", "lbl_D", "lbl_E"}

    def scan(self, source: str) -> dict:
        temporary = tempfile.TemporaryDirectory()
        self.addCleanup(temporary.cleanup)
        directory = Path(temporary.name) / "src/game"
        directory.mkdir(parents=True)
        path = directory / "unit.c"
        path.write_text(source)
        lc._init_worker(self.DATA, {"sprintf"})
        return lc.scan_entry({"file": str(path), "arguments": ["clang", "-x", "c", "-std=gnu99", "-fsigned-char",
                                                               str(path)]})

    def test_a_cast_of_a_byte_table(self):
        result = self.scan("""
            typedef struct { float x, y, z; } Vec3f;
            extern unsigned char lbl_A[];
            void reader(Vec3f *points, int count);
            void user(void) { unsigned char *table = lbl_A; reader((Vec3f *)(table + 0x0C), 4); }
        """)
        views = {(v[0], v[1], v[2][0]) for v in result["views"]}
        self.assertIn((("L", "lbl_A"), 12, "Vec3f"), views)
        self.assertIn((("L", "lbl_A"), 12, "reader", 0), {tuple(e[:4]) for e in result["edges"]})

    def test_a_record_passed_to_a_typed_parameter(self):
        result = self.scan("""
            typedef struct { unsigned char pad[8]; } Bytes;
            typedef struct { short index[4]; } Face;
            extern Bytes lbl_B[];
            int helper(const Face *face) { return face->index[1]; }
            int user(void) { return helper((const Face *)(void *)&lbl_B[1]); }
        """)
        reached = lc.propagate(result["views"], result["edges"])
        self.assertIn("const Face", {described[0] for _, described in reached[("L", "lbl_B")]})
        self.assertIn(8, {offset for offset, _ in reached[("L", "lbl_B")]})

    def test_an_unknown_offset(self):
        result = self.scan("""
            extern unsigned char lbl_C[];
            short sine(int offset) { return *(short *)(lbl_C + offset); }
        """)
        self.assertIn((("L", "lbl_C"), None, "short"), {(v[0], v[1], v[2][0]) for v in result["views"]})

    def test_a_byte_routine_says_nothing_about_its_callers(self):
        result = self.scan("""
            extern unsigned char lbl_D[];
            void copy(unsigned char *out, unsigned char *in) { *(unsigned *)out = *(unsigned *)in; }
            void user(unsigned char *out) { copy(out, lbl_D); }
        """)
        reached = lc.propagate(result["views"], result["edges"])
        self.assertEqual(reached.get(("L", "lbl_D"), {}), {})

    def test_a_string_argument(self):
        result = self.scan("""
            extern char lbl_D[];
            int sprintf(char *out, const char *format, ...);
            void user(char *out) { sprintf(out, lbl_D + 4, 1); }
        """)
        self.assertIn((("L", "lbl_D"), 4, True), {(v[0], v[1], v[2][3]) for v in result["views"]})

    def test_loads_and_stores(self):
        result = self.scan("""
            typedef struct { int a; void *p; int b; } R;
            extern int lbl_E;
            extern R lbl_A;
            void user(void) { lbl_E = 0; lbl_A.b = lbl_A.a; }
            int *address(void) { return &lbl_E; }
        """)
        accesses = {tuple(a[1:7]) for a in result["accesses"]}
        self.assertIn(("lbl_E", 0, 4, False, None, True), accesses)
        self.assertIn(("lbl_A", 16, 4, False, None, True), accesses)
        self.assertIn(("lbl_A", 0, 4, False, None, False), accesses)
        self.assertNotIn(("lbl_E", 0, 4, False, None, False), accesses)  # taking the address is no load

    def endian(self, source: str) -> set:
        """(function, kind) of each endian hit in `source`."""
        result = self.scan("typedef unsigned char u8; typedef unsigned short u16; typedef short s16;\n"
                           "typedef unsigned int u32; void *memcpy(void *, const void *, unsigned long);\n" + source)
        return {(hit[0], hit[1]) for hit in result["endian"]}

    def test_endian_a_copied_word_read_in_halves(self):
        # fn_8002EB4C: the word copied to a local and read through an s16 pointer.
        self.assertEqual(self.endian("""
            extern u32 lbl_A;
            int pick(int i) { u32 word = lbl_A; s16 *mode = (s16 *)&word; return mode[i]; }
        """), {("pick", "cast")})

    def test_endian_bytes_of_a_field_and_a_double(self):
        hits = self.endian("""
            typedef struct { u16 id; u32 value; } R;
            int byte(R *r) { return ((u8 *)&r->value)[3]; }
            int half(double d) { return *(s16 *)&d & 0x8000; }
            int second(R *r) { return ((u16 *)r)[0]; }
        """)
        self.assertEqual(hits, {("byte", "cast"), ("half", "cast")})

    def test_endian_raw_offsets_copies_and_labels_are_skipped(self):
        self.assertEqual(self.endian("""
            typedef struct { u32 a; u32 b; } R;
            extern R lbl_B;
            void clear(u8 *bytes, int count);
            float field(R *r) { return *(float *)((u8 *)r + 4); }
            void copy(R *out, R *in) { memcpy(out, in, sizeof(R)); clear((u8 *)&out->a, 4); }
            int label(void) { return *(u16 *)&lbl_B; }
        """), set())

    def test_endian_a_byte_buffer_viewed_wider(self):
        # fn_8012813C: a word stored into a local byte buffer whose bytes are then
        # read one at a time; a buffer only read wider (a callee's output) is not.
        self.assertEqual(self.endian("""
            extern u32 lbl_A;
            void fill(u8 *out);
            void bytes(u8 *row) { u8 value[8]; *(u32 *)(value + 4) = lbl_A; row[0] = value[4]; }
            float output(void) { u8 out[8]; fill(out); return *(float *)(out + 4); }
        """), {("bytes", "cast")})

    def test_endian_unions_and_copies(self):
        hits = self.endian("""
            typedef union { u32 word; u8 bytes[4]; } Colour;
            u8 alpha(u32 value) { Colour c; c.word = value; return c.bytes[0]; }
            u32 same(u32 value) { Colour c; c.word = value; return c.word; }
            typedef union { u8 raw; signed char value; } Id;
            int promoted(Id id) { return 1 << id.value; }
            void widen(u32 *out, s16 *in) { memcpy(out, in, 4); }
        """)
        self.assertEqual(hits, {("alpha", "union"), ("widen", "memcpy")})

    def scan_heap(self, source: str, name: str = "unit.c", directory: str = "src/game") -> dict:
        temporary = tempfile.TemporaryDirectory()
        self.addCleanup(temporary.cleanup)
        folder = Path(temporary.name) / directory
        folder.mkdir(parents=True)
        path = folder / name
        path.write_text(source)
        lc._init_worker(self.DATA, set(), {"actor": "the actor payload is 0x270 bytes"})
        return lc.scan_entry({"file": str(path), "arguments": ["clang", "-x", "c", "-std=gnu99", str(path)]})

    def test_an_override_seeds_the_actor(self):
        result = self.scan_heap("""
            typedef struct { unsigned char pad[0xE8]; unsigned int motion; } Actor;
            _Static_assert(sizeof(Actor) <= 0x270, "the actor payload is 0x270 bytes");
            extern void declared(int index, Actor *actor);
            extern void passed(void *actor);
            void user(Actor *actor) { passed(actor); passed((unsigned char *)actor + 0x38); }
        """)
        self.assertIn(("declared", 1, "actor"), {tuple(s[:3]) for s in result["seeds"]})
        self.assertIn((("H", "actor"), 0, "passed", 0), {tuple(e[:4]) for e in result["edges"]})
        self.assertIn((("H", "actor"), 0x38, "passed", 0), {tuple(e[:4]) for e in result["edges"]})

    def test_raw_views_of_parameters_slots_and_globals(self):
        result = self.scan_heap("""
            typedef struct { unsigned char pad[0x24]; void *slot; } Task;
            typedef struct { unsigned char pad[0xE8]; void *motion; float frame; } Actor;
            extern unsigned char *lbl_A;
            void callee(void *actor);
            float user(unsigned char *state, Task *task) {
                void *p = *(void **)(state + 0xE8);
                Actor *actor = task->slot;
                callee(task->slot);
                return actor->frame + (float)(*(void **)(lbl_A + 0x1B8) != 0) + (float)(p != 0);
            }
        """)
        accesses = {tuple(a[1:8]) for a in result["source_accesses"]}
        self.assertIn(("user", ("P", "user", 0), 0xE8, 0xE8, 8, True, False), accesses)
        self.assertIn(("user", ("D", ("P", "user", 1), 0x28), 0xEC, 0xF0, 4, False, False), accesses)
        self.assertIn(("user", ("D", ("L", "lbl_A"), 0), 0x1B8, 0x1B8, 8, True, False), accesses)
        self.assertIn((("D", ("P", "user", 1), 0x28), 0, "callee", 0), {tuple(e[:4]) for e in result["edges"]})

    def test_views_inside_a_macro(self):
        # fn_801E5F8C read the actor's +0xE8 and +0x1B0 slots through macros: every
        # cursor of an expansion has the macro's use as its extent, so the operators
        # must come from the AST, not the tokens.
        result = self.scan_heap("""
            typedef struct State State;
            #define MOTION(obj) (*(State **)((unsigned char *)(obj) + 0xE8))
            #define FRAME(obj) (*(float *)((unsigned char *)(obj) - 0x10 + 0x19C))
            void user(void *route) {
                void *obj = route;
                if (MOTION(obj) != 0) { FRAME(obj) = 1.0f; }
            }
        """)
        accesses = {tuple(a[1:8]) for a in result["source_accesses"]}
        self.assertIn(("user", ("P", "user", 0), 0xE8, 0xE8, 8, True, False), accesses)
        self.assertIn(("user", ("P", "user", 0), 0x18C, 0x18C, 4, False, True), accesses)


if __name__ == "__main__":
    unittest.main()
