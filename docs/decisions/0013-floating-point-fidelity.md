# 0013: Floating point the way retail computed it

Status: accepted (2026-10-05)

The opening's night chase drew no cloud banks. Dolphin showed each cloud's scale
comes from the last keyframe of a path that fn_801DEF3C builds by arc length. In the
port the segment lengths were 0, so every keyframe after the first stayed empty. Two
PowerPC habits the host does not share were behind it.

## Float and double in prototypes

The PowerPC EABI passes and returns `float` and `double` alike in floating-point
registers. A caller that declares a parameter `f32` where the definition takes a
`double` works on the console. On arm64 and x86-64 the callee reads a different
register width and gets garbage. The decomp keeps each call site's view
(porting rules, "Caller/callee prototype width mismatches"). Its signed square root
fn_80291A5C takes a `double`, and 41 units and overrides declared it `f32`: distances,
camera angles and the cloud paths all came out wrong.

**Decision:** `tools/port/prototypes.py check` compares every declaration of an `fn_`
function in the compiled units and overrides with its definition, for float against
double in each parameter and the result. CI runs it beside the layout check. A decomp
unit is fixed by the `prototype` transform, which declares the listed parameters as the
definition does, and an override is fixed in its source.

The SDK's math is defined by the bridge (`src/sdk/bridge_generated.c`) with the C
library's types, so the check compares declarations with those definitions too. 64
declarations in 35 units and overrides passed `f32` to atan2, acos, sin, cos or floor,
and one took sin's result as `f32`. The battle camera's roll (fn_801DD078) came from
atan2 of two near-zero garbage values, so every battle shot was tilted. The `prototype`
transform also gives a listed function's declarations the definition's `double` result.

Integer parameters have the same hazard. A PowerPC callee narrows a `u16` or `s8`
parameter itself; an arm64 or x86-64 callee trusts the caller to have extended it. With
the camera angles right, fn_8001FABC passed a full `s32` heading difference to
fn_8006116C (defined `u16`), which turned it into tens of millions of degrees, and the
first battle's turn never ended. The `prototype` transform's `PROTOTYPE_NARROW` list
gave a listed function's declarations the definition's narrow type. A libclang survey
found about 1,800 declarations (in about 820 units and overrides) that declare an
`int` or a differently signed type where the definition takes 8 or 16 bits.

**Decision (2026-10-06, Endymion):** fix it at the definitions, not the declarations. A
transform gives every function defined with an 8- or 16-bit parameter a full `int`
parameter in its place and narrows it to the declared type on entry, which is what the
PowerPC callee did. Every call site is then right, whatever it declares. Overrides that
define such functions are edited by hand until decision 0014's migration covers them,
and `tools/port/prototypes.py` fails on a new override that defines one unwidened.

Implemented by the `widen` transform (`tools/port/transforms.py`), which replaced
`PROTOTYPE_NARROW`:
- A definition's `u16 value` becomes `int value_wide`, and the body starts with
  `u16 value = (u16)value_wide;`. The cast gives the PowerPC callee's value for any
  32-bit pattern, so `int` serves callers of either signedness. Static and inline
  functions are widened too, and so are definitions in headers and in the SDK and
  MusyX sources that units include. Pointers, arrays and function-pointer parameters
  are not narrow. A variadic function's `va_start` names the `int`.
- Every declaration of a widened function also takes `int` there: the defining unit's
  own declarations and headers must agree with its definition, and Apple's arm64 ABI
  packs narrow arguments passed on the stack (after eight integer arguments), so a
  caller still declaring `u8` there would put that argument and every later one in
  the wrong place. The table of widened functions covers the compiled and overridden
  units, the files they include, and the retail names MusyX functions are bound to.
- `_Bool` is not widened: the decomp has no `_Bool` parameter (MusyX's `bool` is
  `unsigned long`), so there is no retail narrowing to reproduce. `prototypes.py`
  reports a `_Bool` parameter if one appears, for a decision then.
- At the time of writing it widens 723 definitions in 582 compiled units and 136 in
  19 included files, and rewrites declarations in 271 more. 341 overrides were widened
  by hand. The SDK bridge widens the same way: `tools/port/bridge.py` gives its wrappers
  an `int` and narrows it in the call to aurora, and the 9 hand-written adapters with
  such parameters (`src/bridge/`, `src/sdk/gx_misc.c`) were widened by hand.

### Integer results

Results have the same hazard in the other direction. A PowerPC callee extends an 8- or
16-bit result before returning it (CodeWarrior's `clrlwi`/`extsh`), so a retail caller
could declare `int` and read all 32 bits. On the host only Apple's arm64 callee extends
it. An x86-64 callee (Linux and Windows) and an Android arm64 callee leave the upper
bits undefined, and a caller that declares `int` reads them. Checked with clang at -O2:
`unsigned char f(int x) { return x + 1; }` compiles to `lea 1(%rdi), %eax` on x86-64.

**Implementation (2026-10-08):** fixed at the declarations, unlike the parameters. A
libclang survey found 60 declarations of 31 functions that declare a 32-bit result
where the definition returns 8 or 16 bits. A fix at the definitions would have to
rewrite every `return` of every such function to keep its narrowing. The `prototype`
transform's `PROTOTYPE_NARROW_RESULTS` gives a decomp unit's declarations the
definition's type (18 functions); overrides were edited by hand (24 declarations). The
caller then extends the value, as the retail callee did. `tools/port/prototypes.py`
fails on any new declaration that reads a narrow result as 32 bits.

## Fused multiply-add

CodeWarrior fuses `a * b + c` into one rounding when a unit is built with
`-fp_contract on` (187 units in the decomp's `cflag_overrides.json`) or turns it on with
`#pragma fp_contract on` (154 units). The port built everything with
`-ffp-contract=off`, so those expressions rounded twice.

**Decision:** a unit retail built with `-fp_contract on` gets `-ffp-contract=on`, and the
`fp-contract` transform turns CodeWarrior's pragma into `#pragma STDC FP_CONTRACT`. Other
units keep `-ffp-contract=off`, as retail did. On arm64 (macOS, Android) Clang fuses
those expressions with FMA instructions, as the Gekko did. x86-64 builds fuse them only
when the target has FMA (`-mfma`). The Steam Deck preset opted in on 2026-11-24
([0034](0034-steam-deck.md)) and both Windows presets on 2026-12-15
([0050](0050-windows-x86-64-v3.md)), with `SKIES_CPU=x86-64-v3`. The other Linux presets
are plain x86-64 and round those expressions twice.

Overrides are not transformed, so the 75 that copied CodeWarrior's pragma from their
unit had kept it, and clang ignored it. They were rewritten to the standard spelling
on 2026-10-08 (108 pragmas). An override now spells it `#pragma STDC FP_CONTRACT`.
