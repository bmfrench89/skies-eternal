#!/usr/bin/env python3
"""Writes what the crew of the ghost ship do in the disc's towns: the scripts and the texts of the mod's events/add and
text/add, and the names of its files, from the table CREW.

    python tools/mods/crewless_ship/gen_towns.py            writes them into assets/mods/crewless_ship
    python tools/mods/crewless_ship/gen_towns.py --check    stops when one of them is not what this makes

Each of the six hides in a town of the disc, once the hunt is on (0xC50) and until the lantern is won. The town's own files
stay as they are (docs/modding/rooms.md, "People in a disc town"); build_crew.py makes the file with the person in it.

The flags, 0xC40 to 0xC7F:

    0xC40 to 0xC45   the lantern of Moll, Teague, Ansa, Hale, Voss, Hush is won
    0xC48 to 0xC4D   it hangs on its hook again
    0xC50            the hunt is on
    0xC58 to 0xC5D   the fight with that one was asked for: what the room asks about as the party comes back
    0x7F0, 0x7F1     the game clears these as a room is entered, but not after a battle: the town has been seen to, and
                     the fight was won
    0xC7F            the fights keep to their own level (enemies.lua), set by hand for a test
"""

import argparse
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
MOD = HERE.parents[2] / "assets" / "mods" / "crewless_ship"
WON, HUNG, HUNT, ASKED = 0xC40, 0xC48, 0xC50, 0xC58

# Where each hides: the town's script and the file that is brought into it; the place, and the way they look (degrees from
# the south to the east); the stage their battle is fought on; the flags the town's own `loop` puts its people in place by,
# once a visit; what they say; the prize.
CREW = {
    "moll": dict(
        name="Cinder Moll", order=0, script="me008b", file="a008bcm", where="Maramba's port", place=(-330.0, 0.0, -300.0),
        heading=270.0, stage=110, again=[0x740], lantern="Red Lantern", prize=(139, "Fuseproof Coat"),
        greets=["Ha! Somebody followed the smell of lamp oil.\nTook you long enough.",
                "The ship's red light? I lit it every night for\ntwenty years. It's mine. Mind the fuse!"],
        loses=["Out... My fuse is out... Fine! Take the light.\nIt never did burn hot enough for me.",
               "But if you hang it back up... he'll see it.\nThe captain always counts his lanterns."]),
}
FIGURE, TOUCH = 3790, 4790      # their keys: no object of these towns has them


def words(text):
    """A line of ours as the game's texts are written: the spaces in one of its own characters."""
    for a, b in (("...", "\\x81c"), (" ", "\\x7F"), ("\n", "\\\\n")):
        text = text.replace(a, b)
    return text


def says(text, speaker=None, last="\\\\e"):
    if speaker:
        return f'{{ speaker = [[{speaker}]], "{words(text)}{last}" }}'
    return f'{{ "\\\\h(\\x81@){words(text)}{last}" }}'


def script(who):
    one = CREW[who]
    n = one["order"]
    lines = [f'-- events/add/{one["script"]}.lua: {one["name"]} in {one["where"]}, until the lantern is won. Written by',
             "-- tools/mods/crewless_ship/gen_towns.py, which lists the flags: edit its table and run it again.",
             "", "-- The disc never fights in this town. After a battle the game loads it again and keeps the flags of the visit, so",
             "-- its people would not be put in place again, and the screen would stay black.",
             "function around.init()",
             "  if var.v15 == 10000 then",
             "    clear(flags.f07F0)"]
    lines += [f"    clear(flags.f0{f:X})" for f in one["again"]]
    lines += ["  end",
             "  init_disc()",
             "  return",
             "end",
             "", "function around.loop()",
             "  if flag(flags.f07F0) == 1 then",
             "    loop_disc()",
             "    return",
             "  end",
             "  set(flags.f07F0)",
             f"  if flag(flags.f0{ASKED + n:X}) == 1 then",
             f"    clear(flags.f0{ASKED + n:X})",
             "    if var.v15 == 10000 then",
             "      set(flags.f07F1)",
             "    end",
             "  end",
             f"  if flag(flags.f0{HUNT:X}) == 1 and flag(flags.f0{WON + n:X}) == 0 then",
             f'    request_file_wait(files.{one["file"]}_mld)',
             f"    object_shown({FIGURE}, 2)",
             f"    object_shown({TOUCH}, 2)",
             "  end",
             "  loop_disc()",
             "  if flag(flags.f07F1) == 1 then",
             "    clear(flags.f07F1)",
             f"    set(flags.f0{WON + n:X})",
             "    apply_route_snapshot()",
             "    camera_selector_idle()",
             "    select_ship_map(9000)",
             "    fn_8020170C(30)",
             "    wait(30)",
             f"    {who}_falls()",
             "  end",
             "  return",
             "end", "",
             f"function {who}_falls()",
             "  set(flags.f043F)",
             "  create_slot_object(var.v10)",
             "  wait(1)",
             "  post_type6_tag12(var.v10, 1, none, 1)"]
    lines += [f"  say(text.{who}_loses{k + 1}, 1)" for k in range(len(one["loses"]))]
    lines += ["  fade_to_black(20)",
              "  wait(20)",
              f"  object_shown({FIGURE}, 0)",
              f"  object_shown({TOUCH}, 0)",
              "  wait(10)",
              "  fn_8020170C(20)",
              "  wait(20)",
              f"  say(text.{who}_goes, 1)",
              f'  add_item({one["prize"][0]})',
              f"  say(text.{who}_prize, 1)",
              "  create_event_object(var.v10)",
              "  clear(flags.f043F)",
              "  return",
              "end", "",
              f"function M0{TOUCH}()",
              f"  available(flag(flags.f0{WON + n:X}) == 0)",
              "  set(flags.f043F)",
              "  create_slot_object(var.v10)",
              "  wait(1)",
              "  post_type6_tag12(var.v10, 1, none, 1)"]
    lines += [f"  say(text.{who}_greets{k + 1}, 1)" for k in range(len(one["greets"]))]
    lines += [f"  ask(2, text.{who}_ask, 1)",
              "  switch(var.answer, 0, fight, 1, stay)",
              "  ::fight::",
              f"  set(flags.f0{ASKED + n:X})",
              "  fade_to_black(30)",
              "  wait(30)",
              "  create_event_object(var.v10)",
              f'  request_battle(1, {256 + n}, {one["stage"]}, 3)',
              "  goto done",
              "  ::stay::",
              "  create_event_object(var.v10)",
              "  clear(flags.f043F)",
              "  ::done::",
              "  return",
              "end"]
    return "\n".join(lines) + "\n"


def texts(who):
    one = CREW[who]
    rows = [(f"{who}_greets{k + 1}", says(t, one["name"])) for k, t in enumerate(one["greets"])]
    rows += [(f"{who}_ask", says("[Fight.]\n[Not yet.]", f'Fight {one["name"]}?'))]
    rows += [(f"{who}_loses{k + 1}", says(t, one["name"])) for k, t in enumerate(one["loses"])]
    rows += [(f"{who}_goes", says(f'{one["name"]} is gone, like smoke. Where she\nstood, the [{one["lantern"]}] still burns.')),
             (f"{who}_prize", says(f'You take the [{one["lantern"]}],\nand the [{one["prize"][1]}] that lay beside it!'))]
    return (f'-- text/add/{one["script"]}.lua: {one["name"]} in {one["where"]}, the mod\'s own lines. Written by\n'
            "-- tools/mods/crewless_ship/gen_towns.py.\nreturn {\n"
            + "".join(f"  {name} = {text},\n" for name, text in rows) + "}\n")


def names():
    rows = sorted((one["file"], one) for one in CREW.values())
    return ("-- The names this mod's scripts pass as files.<name>, so that they compile for a player who never converted the\n"
            "-- disc. Written by tools/mods/crewless_ship/gen_towns.py.\nreturn {\n"
            + "".join(f'  {file}_mld = "{file}.mld", -- {one["name"]} in {one["where"]}\n' for file, one in rows) + "}\n")


def made():
    out = {"names/files.lua": names()}
    for who, one in CREW.items():
        out[f'events/add/{one["script"]}.lua'] = script(who)
        out[f'text/add/{one["script"]}.lua'] = texts(who)
    return out


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("--check", action="store_true", help="write nothing, and stop when a file is not what this makes")
    check = p.parse_args().check
    for path, text in made().items():
        file = MOD / path
        if check:
            if not file.exists() or file.read_text(encoding="utf-8") != text:
                sys.exit(f"{file}: not what tools/mods/crewless_ship/gen_towns.py makes; run it")
        else:
            file.parent.mkdir(parents=True, exist_ok=True)
            file.write_text(text, encoding="utf-8", newline="\n")
            print(path)


if __name__ == "__main__":
    main()
