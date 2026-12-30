#!/usr/bin/env python3
"""Writes marches of the real clouds to time against each other in the running game (SKIES_REAL_CLOUDS_TRIALS).

    tools/scene/clouds/trials.py parts <out folder>            the march with one part of the weather left out, each a file
    tools/scene/clouds/trials.py twice <out folder>            the march with one function worked out twice, each a file: the same
                                                               picture, and what it takes longer is what the function costs
    tools/scene/clouds/trials.py rest <out folder>             what is no function's: every noise look-up done twice at places far apart
                                                               ("twice" reads the same texels again, which are in the chip's cache),
                                                               and marches without their steps, light, edges or second span
    tools/scene/clouds/trials.py sizes <out folder>            a handheld's march with the noise whole everywhere, and halved from twice as near by;
                                                               and with four halvings to find a tower's skin
    tools/scene/clouds/trials.py groups <out folder>           the march in workgroups of other sizes than 8 by 8 (a chip that runs 128 samples together
                                                               may leave half of them idle with 64), and one that marches nothing: what the
                                                               rest of the timed pass takes
    tools/scene/clouds/trials.py of <real_clouds.cpp> <file>   the march of another version of the source

Then run the game with weather and

    AURORA_GPU_TIMES=<pictures> SKIES_REAL_CLOUDS_TRIALS=-:<file>:<file>...

The marches take turns, a picture each ("-" is the game's own), and the line AURORA_GPU_TIMES logs has "March <file>" for each:
its time is added up over all pictures, so multiply it by how many take turns.
"""
import pathlib
import re
import sys

SOURCE = pathlib.Path(__file__).resolve().parents[3] / "src/features/graphics/real_clouds.cpp"

# What each part's functions give when it is left out.
PARTS = {
    "storms": {"storm_at": "0.0", "storm_shadow": "0.0"},
    "ragged": {"ragged": "at"},
    "rags": {"rags": "0.35"},
    "rain": {"rain_shafts": "res_in"},
    "walls": {"march_walls": "res_in"},
    "tornadoes": {"march_twisters": "res_in", "twisting": "false"},
    "rift": {"rift_strength": "0.0"},
    "sunbreak": {"sun_breaks": "0.0"},
    "lightning": {"lightning": "vec3f(0.0)"},
    "darkness": {"dark_at": "0.0", "dark_across": "0.0"},
}
# Parts that are seldom all there at once, left out together.
RARE = {"rift+tornadoes": ("rift", "tornadoes"), "rift+tornadoes+sunbreak": ("rift", "tornadoes", "sunbreak")}
# Parts that are no function of their own: text of the march, and what stands there instead.
SWAPS = {
    "behind": [("if (!sky && fog > select(0.004, 0.04, weathered())) {", "if (!sky && fog > select(0.004, 9.0, weathered())) {")],
    "steps": [("let most = select(steps, steps * 3, tall);", "let most = 0;")],
    "edges": [("if (tall && dens > 0.001 && outside && storm > 0.2) {", "if (tall && dens > 9.0 && outside && storm > 0.2) {")],
    "light": [("select(0, select(light_steps, 2, brisk && dark > 0.6), share > 0.001)", "0"),
              ("select(5, 0, off.y > 0.5 || known)", "0")],
}
APART = "select(0.0, samples_apart(t), brisk)"
SIZES = {
    "whole": [(APART, "0.0")],
    "twice": [(APART, "select(0.0, 2.0 * samples_apart(t), brisk)")],
    "four-halvings": [("k < select(4, 2, brisk)", "k < 4")],
}
GROUP = "@compute @workgroup_size(8, 8)\nfn march("
GROUPS = {f"groups-{x}-by-{y}": [(GROUP, f"@compute @workgroup_size({x}, {y})\nfn march(")] for x, y in ((16, 8), (8, 16), (16, 16), (32, 4))}
# The dispatch counts groups of 8 by 8, so these start some past the picture's edges, which return at once.
GROUPS["nothing"] = [("if (st.seen.x < 0.5) {", "if (st.seen.x > -1.0) {")]
# These are in Common, which goes in front of a trial as it is: the march calls functions of its own instead.
IN_COMMON = {"dark_at": "at: vec2f", "dark_across": "o: vec2f, along: vec2f, t: f32"}


TWICE = ["storm_at", "storm_shadow", "density", "large_rags", "small_rags", "wall_at", "wall_away", "wall_density", "rift_wall", "rift_from",
         "lightning", "sunbreak", "rift_near", "storm_near", "in_haze"]


def march_of(source):
    text = pathlib.Path(source).read_text()
    start = text.index('const char *const MarchShader = R"(') + len('const char *const MarchShader = R"(')
    return text[start:text.index('\n)";', start)] + "\n"


def without(march, functions):
    for name, value in functions.items():
        if name in IN_COMMON:
            march = march.replace(name + "(", "no_" + name + "(")
            march += f"fn no_{name}({IN_COMMON[name]}) -> f32 {{\n    return {value};\n}}\n"
            continue
        start = march.index(f"fn {name}(")
        body = march.index("{\n", start) + 2
        end = march.index("\n}\n", body)
        march = march[:body] + f"    return {value};" + march[end:]
    return march


def swapped(march, swaps):
    for old, new in swaps:
        if old not in march:
            sys.exit(f"the march has changed: it has no {old}")
        march = march.replace(old, new)
    return march


def twice(march, name):
    at = march.index(f"fn {name}(")
    head = march[at:march.index("{", at)].strip()
    params = re.search(r"\((.*)\) -> (.*)$", head, re.S)
    args = [part.split(":") for part in params.group(1).split(", ")]
    place = args[0][0].strip()  # the first is where: the second time a hair beside it, or the compiler works it out once
    again = ", ".join([f"{place} + p.size.x * 1e-9", *(a[0].strip() for a in args[1:])])
    once = ", ".join(a[0].strip() for a in args)
    march = march[:at] + march[at:].replace(f"fn {name}(", f"fn once_{name}(", 1)
    return march + f"{head} {{\n    return once_{name}({once}) + 1e-9 * once_{name}({again});\n}}\n"


def noise_twice(march):
    march = march.replace("textureSampleLevel(noise_tex, noise_smp, ", "noise_at(")
    return march + """fn noise_at(q: vec3f, lod: f32) -> vec4f {
    return textureSampleLevel(noise_tex, noise_smp, q, lod) + 1e-9 * textureSampleLevel(noise_tex, noise_smp, q.zxy + vec3f(0.37, 0.59, 0.23), lod);
}
"""


def main():
    if len(sys.argv) == 3 and sys.argv[1] == "parts":
        out = pathlib.Path(sys.argv[2])
        out.mkdir(parents=True, exist_ok=True)
        march = march_of(SOURCE)
        together = {name: {f: v for part in parts for f, v in PARTS[part].items()} for name, parts in RARE.items()}
        for part, functions in {**PARTS, **together}.items():
            (out / f"no-{part}").write_text(without(march, functions))
        for part, swaps in SWAPS.items():
            (out / f"no-{part}").write_text(swapped(march, swaps))
        everything = {name: value for functions in PARTS.values() for name, value in functions.items()}
        (out / "no-weather").write_text(without(march, everything))
        print(":".join(["-"] + [str(out / f"no-{part}") for part in [*PARTS, *RARE, *SWAPS, "weather"]]))
    elif len(sys.argv) == 3 and sys.argv[1] == "twice":
        out = pathlib.Path(sys.argv[2])
        out.mkdir(parents=True, exist_ok=True)
        march = march_of(SOURCE)
        for name in TWICE:
            (out / f"twice-{name}").write_text(twice(march, name))
        print(":".join(["-"] + [str(out / f"twice-{name}") for name in TWICE]))
    elif len(sys.argv) == 3 and sys.argv[1] == "rest":
        out = pathlib.Path(sys.argv[2])
        out.mkdir(parents=True, exist_ok=True)
        march = march_of(SOURCE)
        (out / "twice-noise").write_text(noise_twice(march))
        for part, swaps in SWAPS.items():
            (out / f"no-{part}").write_text(swapped(march, swaps))
        print(":".join(["-", str(out / "twice-noise")] + [str(out / f"no-{part}") for part in SWAPS]))
    elif len(sys.argv) == 3 and sys.argv[1] == "sizes":
        out = pathlib.Path(sys.argv[2])
        out.mkdir(parents=True, exist_ok=True)
        march = march_of(SOURCE)
        for name, swaps in SIZES.items():
            (out / name).write_text(swapped(march, swaps))
        print(":".join(["-"] + [str(out / name) for name in SIZES]))
    elif len(sys.argv) == 3 and sys.argv[1] == "groups":
        out = pathlib.Path(sys.argv[2])
        out.mkdir(parents=True, exist_ok=True)
        march = march_of(SOURCE)
        for name, swaps in GROUPS.items():
            (out / name).write_text(swapped(march, swaps))
        print(":".join(["-"] + [str(out / name) for name in GROUPS]))
    elif len(sys.argv) == 4 and sys.argv[1] == "of":
        pathlib.Path(sys.argv[3]).write_text(march_of(sys.argv[2]))
    else:
        sys.exit(__doc__)


if __name__ == "__main__":
    main()
