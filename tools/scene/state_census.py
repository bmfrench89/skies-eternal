#!/usr/bin/env python3
"""The engine state a scene item could have to carry, read from the code.

For each engine draw function the scene path records (src/features/graphics/scene.c), this
walks the functions it calls by name, transitively, within src/engine and src/game, and
lists the globals their bodies name, with their retail sizes (the decomp's symbols.txt).
That is an upper bound on what a draw reads from outside its arguments: it counts globals
a draw only writes, and it cannot see calls through pointers (the renderer's registered
callbacks, frame_callbacks_run_*). The runs measure the other side: which of the pieces
scene.c copies actually moved between a call and its draw (the `pieces drifted / leaked`
log lines).

    tools/scene/state_census.py [--root NAME ...] [--top N]

Reads only the port's sources, config/names.json and the decomp's symbols.txt.
"""

from __future__ import annotations

import argparse
import json
import os
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools/port"))
from decomp import DEFAULT_DECOMP  # noqa: E402
from decomp_names import addressed  # noqa: E402

ROOTS = ["model_draw_with_staged_command", "model_draw_with_motions", "effect_draw_textured_strip",
         "primitive_coloured_strip_3d", "primitive_textured_strip_3d", "primitive_textured_strip_2d",
         "motion_draw_tree_set2", "motion_draw_tree_with_shape"]
# The pieces scene.c copies, by global (the curated state).
CURATED = {
    "matrix_stack_top", "loaded_position_matrix", "projection_state", "view_frustum", "light_bank1",
    "light_bank2", "fog_near", "fog_far", "field_fog_enabled", "view_near", "view_far", "skies_texture_list",
    "render_state_current", "model_lod_control_args", "actor_draw_state_latched", "actor_draw_state",
    "motion_angle_no_wrap", "draw_context_stack", "draw_context_depth", "draw_context_current",
    "chunk_draw_flags", "forced_strip_keep_mask", "forced_strip_set_mask", "deferred_model_script_vector",
    "model_draw_current_handle", "loaded_projection", "primitive_preset_current", "primitive_preset_enabled",
    "fade_layer_current", "fog_off_color", "model_projection", "scene_diffuse_offset",
    "scene_render_flags", "scene_render_flags_extra", "deferred_depth_key_mode", "draw_alpha_threshold",
    "models_use_default_texture", "material_blend_override", "alpha_compare_0", "alpha_compare_1",
    "alpha_compare_op", "alpha_ref_0", "alpha_ref_1", "alpha_compare_0_no_alpha", "alpha_compare_1_no_alpha",
    "alpha_compare_op_no_alpha", "alpha_ref_0_no_alpha", "alpha_ref_1_no_alpha", "z_compare_before_texture",
    "z_compare_before_texture_no_alpha", "simple_light1_drawer", "simple_light2_drawer",
    "simple_light1_gx_light0", "simple_light1_gx_light1", "simple_light2_gx_light0", "simple_light2_gx_light1",
    "scene_lights",
}
HEADER = re.compile(r"^/\* --- 0x([0-9A-F]{8})")
TOKEN = re.compile(r"\b([A-Za-z_]\w*)\b(\s*\()?")
COMMENT = re.compile(r"/\*.*?\*/|//[^\n]*", re.S)


def load_functions() -> dict[str, dict]:
    names = json.loads((ROOT / "config/names.json").read_text())["names"]
    funcs: dict[str, dict] = {}
    for folder in ("src/game", "src/engine"):
        for d, _, files in os.walk(ROOT / folder):
            for f in sorted(files):
                if not f.endswith(".c"):
                    continue
                path = Path(d) / f
                cur = None
                for line in path.read_text(errors="replace").splitlines(keepends=True):
                    m = HEADER.match(line)
                    if m:
                        name = names.get(m.group(1), "fn_" + m.group(1))
                        cur = funcs[name] = {"path": str(path.relative_to(ROOT)), "body": []}
                        continue
                    if cur is not None:
                        cur["body"].append(line)
    for f in funcs.values():
        f["text"] = COMMENT.sub("", "".join(f.pop("body")))
    return funcs


def load_globals(decomp: Path) -> dict[str, tuple[str, int]]:
    """Global data name -> (address, retail size)."""
    data = json.loads((ROOT / "config/names.json").read_text())["data"]
    by_address = {address: entry["name"] for address, entry in data.items()}
    out: dict[str, tuple[str, int]] = {}
    sym = re.compile(r"^(\S+) = \.(\w+):0x([0-9A-F]{8}); // type:object size:0x([0-9A-F]+)")
    for line in (decomp / "config/GEAE8P/symbols.txt").read_text().splitlines():
        m = sym.match(line)
        if not m:
            continue
        address = m.group(3)
        name = by_address.get(address, m.group(1))
        out[name] = (address, int(m.group(4), 16))
    return out


def closure(funcs: dict[str, dict], root: str) -> set[str]:
    seen = {root}
    todo = [root]
    while todo:
        name = todo.pop()
        for m in TOKEN.finditer(funcs[name]["text"]):
            callee = m.group(1)
            if m.group(2) and callee in funcs and callee not in seen:
                seen.add(callee)
                todo.append(callee)
    return seen


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    parser.add_argument("--root", action="append", help="an engine draw function (default: those scene.c records)")
    parser.add_argument("--top", type=int, default=15, help="list this many of the largest globals not copied")
    parser.add_argument("--decomp", type=Path, default=DEFAULT_DECOMP)
    args = parser.parse_args()
    funcs = load_functions()
    globals_ = load_globals(addressed(args.decomp))
    for root in args.root or ROOTS:
        if root not in funcs:
            print(f"{root}: no such function", file=sys.stderr)
            return 1
        reached = closure(funcs, root)
        named: set[str] = set()
        for name in reached:
            for m in TOKEN.finditer(funcs[name]["text"]):
                token = m.group(1)
                if not m.group(2) and token in globals_:
                    named.add(token)
        size = sum(globals_[g][1] for g in named)
        copied = named & CURATED
        rest = sorted(named - CURATED, key=lambda g: -globals_[g][1])
        print(f"{root}: {len(reached)} functions reached by name; {len(named)} globals named, "
              f"{size:,} bytes at their retail sizes; scene.c copies {len(copied)} of them "
              f"({sum(globals_[g][1] for g in copied):,} bytes)")
        for g in rest[: args.top]:
            print(f"    not copied: {g} ({globals_[g][1]:,} bytes, 0x{globals_[g][0]})")
        if len(rest) > args.top:
            print(f"    and {len(rest) - args.top} more not copied, "
                  f"{sum(globals_[g][1] for g in rest[args.top:]):,} bytes")
    return 0


if __name__ == "__main__":
    sys.exit(main())
