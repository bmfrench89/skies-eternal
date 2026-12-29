import unittest

import callcheck

IR = """
define dso_local void @fn_800E88FC(i32 noundef %row, i32 noundef %a, i32 noundef %b, i32 noundef %slot, float noundef %depth) #0 {
  ret void
}

define dso_local i32 @fn_800BE54C(ptr noundef %p, ptr noundef %c, i32 noundef %planar, float noundef %d) #0 {
  ret i32 0
}

declare void @GXSetFog(i32 noundef, float noundef, float noundef, float noundef, float noundef, i32) #1

define dso_local void @caller() #0 {
  call void @fn_800E88FC(float noundef 1.0, i32 noundef 1, i32 noundef 2, i32 noundef 3, i32 noundef 4)
  call void @fn_800E88FC(i32 noundef 1, i32 noundef 2, i32 noundef 3, i32 noundef 4, float noundef 1.0)
  %r = call i32 @fn_800BE54C(ptr noundef %x, ptr noundef %y, float noundef 1.0, i32 noundef 0)
  call void @fn_800E88FC(i32 noundef 1, i32 noundef 2)
  call void @fn_800E88FC(i16 noundef signext 1, i32 noundef 2, i32 noundef 3, i32 noundef 4, float noundef 1.0)
  call void @elsewhere(float noundef 1.0)
  call void @GXSetFog(i32 noundef 4, i32 %color, float noundef 1.0, float noundef 2.0, float noundef 3.0, float noundef 4.0)
  ret void
}
"""


class CallCheck(unittest.TestCase):
    def test_calls(self):
        found = callcheck.calls_of(IR)
        self.assertEqual([(callee, verdict) for _, callee, _, _, verdict in found],
                         [("fn_800E88FC", "converted"), ("fn_800BE54C", "converted"),
                          ("fn_800E88FC", "kept"), ("fn_800E88FC", "kept"), ("GXSetFog", "converted")])
        self.assertTrue(all(caller == "caller" for caller, *_ in found))

    def test_verdict(self):
        self.assertIsNone(callcheck.verdict(["i32", "float"], ["i32", "float"]))
        self.assertEqual(callcheck.verdict(["double", "ptr"], ["ptr", "double"]), "converted")
        self.assertEqual(callcheck.verdict(["i64"], ["ptr"]), "kept")
        self.assertEqual(callcheck.verdict(["float", "i32", "i32"], ["i32", "float"]), "converted")
        self.assertIsNone(callcheck.verdict(["ptr", "i32"], ["ptr", "..."]))

    def test_class_mismatch(self):
        # Windows x64 numbers registers by position: only the interleaving matters.
        self.assertFalse(callcheck.class_mismatch(["ptr", "i16", "float"], ["ptr", "i32", "double"]))
        self.assertTrue(callcheck.class_mismatch(["ptr", "float", "i32"], ["ptr", "i32", "float"]))
        self.assertFalse(callcheck.class_mismatch(["ptr", "i32", "float", "i32"], ["ptr", "i32", "float"]))
        self.assertFalse(callcheck.class_mismatch(["float", "ptr"], ["ptr", "..."]))

    def test_width_mismatch(self):
        # Only from the fifth argument on, where Windows x64 uses the stack.
        self.assertEqual(callcheck.width_mismatch(["i32", "i32", "i32", "i32", "i32", "i32"],
                                                  ["ptr", "ptr", "ptr", "ptr", "ptr", "i32"]), [5])
        self.assertEqual(callcheck.width_mismatch(["ptr", "i32", "ptr", "i32", "ptr", "i32"],
                                                  ["ptr", "i32", "ptr", "i32", "ptr", "ptr"]), [6])

    def test_narrow_mismatch(self):
        # An 8-bit argument for a 32-bit parameter the callee narrows to 8 bits is fine; to 16
        # bits or not at all, it is not.
        self.assertEqual(callcheck.narrow_mismatch(["i8", "i8", "i8", "i32"], [(32, 8), (32, 16), (32, None), (32, None)]),
                         [2, 3])
        self.assertEqual(callcheck.narrow_mismatch(["i16"], [(16, None)]), [])

    def test_narrowing_on_entry(self):
        ir = ("define void @f(i32 noundef %value_wide, i32 noundef %count) {\n"
              "entry:\n  %value_wide.addr = alloca i32, align 4\n"
              "  %0 = load i32, ptr %value_wide.addr, align 4\n  %conv = trunc i32 %0 to i8\n"
              "  ret void\n}\n")
        definitions, _ = callcheck.linkage_of(ir)
        self.assertEqual(definitions["f"][2], {1: 8})

    @staticmethod
    def narrowed(*body):
        ir = ("define void @f(i32 noundef %id) {\nentry:\n  %id.addr = alloca i32, align 4\n"
              "  store i32 %id, ptr %id.addr, align 4\n" + "".join(f"  {line}\n" for line in body) + "  ret void\n}\n")
        return callcheck.linkage_of(ir)[0]["f"][2]

    def test_one_whole_use_is_not_narrowed(self):
        # script_slot_object_post: stored as (u16)identifier, posted whole.
        trim = ("%0 = load i32, ptr %id.addr, align 4", "%conv = trunc i32 %0 to i16")
        whole = ("%1 = load i32, ptr %id.addr, align 4", "%call = call i32 @post(i32 noundef %1)")
        self.assertEqual(self.narrowed(*trim), {1: 16})
        self.assertEqual(self.narrowed(*trim, *whole), {})
        self.assertEqual(self.narrowed(*whole, *trim), {})

    def test_widest_narrowing_counts(self):
        self.assertEqual(self.narrowed("%0 = load i32, ptr %id.addr, align 4", "%a = trunc i32 %0 to i8",
                                       "%1 = load i32, ptr %id.addr, align 4", "%b = and i32 %1, 65535"), {1: 16})

    def test_narrowed_in_place(self):
        # actor_find_by_id: `id = (u16)id;` first, so the later whole read is of the new value.
        self.assertEqual(self.narrowed("%0 = load i32, ptr %id.addr, align 4", "%conv = trunc i32 %0 to i16",
                                       "%conv1 = zext i16 %conv to i32", "store i32 %conv1, ptr %id.addr, align 4",
                                       "%1 = load i32, ptr %id.addr, align 4", "call void @g(i32 noundef %1)"), {1: 16})

    def test_sdk_bool_is_not_narrowed(self):
        # GXBool is bool on the host: converting an int to it tests all 32 bits, so only
        # a byte cast before it narrows the parameter.
        found = {}
        callcheck.sdk_definitions_in("void fn_1(void *game, int clear_wide) {\n    GXBool clear = (GXBool)clear_wide;\n}\n"
                                     "void fn_2(void *game, int clear_wide) {\n    GXBool clear = (GXBool)(u8)clear_wide;\n}\n",
                                     found)
        self.assertEqual(found["fn_1"], [(64, None), (32, None)])
        self.assertEqual(found["fn_2"], [(64, None), (32, 8)])

    def test_position_mismatches(self):
        logo = "define void @logo(ptr %g, i32 %a, i32 %b, float %x, float %y, ptr %list) {\n  ret void\n}\n"
        title = ("define void @title() {\n"
                 "  call void @logo(ptr null, i32 0, i32 0, ptr null, float 1.0, float 1.0)\n"
                 "  call void @logo(ptr null, i32 0, i32 0, float 1.0, float 1.0, ptr null)\n"
                 "  call void @own(i32 1, float 1.0)\n"
                 "  ret void\n}\n"
                 "define internal void @own(float %x, i32 %y) {\n  ret void\n}\n")
        other = "define internal void @own(i32 %y, float %x) {\n  ret void\n}\n"
        found = callcheck.position_mismatches({"a.c": callcheck.linkage_of(logo), "b.c": callcheck.linkage_of(title),
                                               "c.c": callcheck.linkage_of(other)}, sdk={})
        self.assertEqual(found, ["b.c: title calls logo with integers and floats as iiiiff; it is defined iiiffi",
                                 "b.c: title calls own with integers and floats as if; it is defined fi"])


if __name__ == "__main__":
    unittest.main()
