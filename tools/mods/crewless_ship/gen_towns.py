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
    0xC50            the hunt is on: the lamplighter on Sailors' Island was told yes (gen_corner.py)
    0xC51            all six lanterns hang on his wall
    0xC52            the captain is beaten, and the ship has gone home (gen_finale.py)
    0xC53            the party has been aboard her and seen him come
    0xC58 to 0xC5D   the fight with that one was asked for: what the room asks about as the party comes back
    0xC5E            the same of the captain
    0x7F0 to 0x7F3   the game clears these as a room is entered, but not after a battle: the town has been seen to; the
                     fight was won (on Sailors' Island: the lamplighter is there); his corner is put away for now
    0xC7F            the fights keep to their own level (enemies.lua), set by hand for a test
"""

import argparse
import math
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
if str(HERE) not in sys.path:
    sys.path.insert(0, str(HERE))
import gen_corner       # noqa: E402
import gen_finale       # noqa: E402

MOD = HERE.parents[2] / "assets" / "mods" / "crewless_ship"
WON, HUNG, HUNT, ASKED = 0xC40, 0xC48, 0xC50, 0xC58

# All six in the order of their lanterns, whether they have a hide yet or not.
SIX = {"moll": ("Cinder Moll", "Red Lantern"), "teague": ("Mossy Teague", "Green Lantern"),
       "ansa": ("High Ansa", "Blue Lantern"), "hale": ("Doc Hale", "Purple Lantern"),
       "voss": ("Copper Voss", "Yellow Lantern"), "hush": ("Mother Hush", "Silver Lantern")}
# Where each hides: the town's script and the file that is brought into it; the place, and the way they look (degrees from
# the south to the east); the stage their battle is fought on; the flags the town's own `loop` puts its people in place by,
# once a visit; what they say (with a star before it, what the party sees); the prize. `also` is a second town with the same
# person in it.
CREW = {
    "moll": dict(
        name="Cinder Moll", order=0, they="she", script="me008b", file="a008bcm", where="Maramba's port", place=(-330.0, 0.0, -300.0),
        heading=270.0, stage=110, again=[0x740], lantern="Red Lantern", prize=(139, "Fuseproof Coat"),
        greets=["Ha! Somebody followed the smell of lamp oil.\nTook you long enough.",
                "The ship's red light? I lit it every night for\ntwenty years. It's mine. Mind the fuse!"],
        loses=["Out... My fuse is out... Fine! Take the light.\nIt never did burn hot enough for me.",
               "But if you hang it back up... he'll see it.\nThe captain always counts his lanterns."]),
    "teague": dict(
        name="Mossy Teague", order=1, they="he", script="me010a", file="a010acm", where="Horteka", place=(-116.0, 0.0, -40.0),
        heading=42.0, look=-32, stage=30, again=[0x746], lantern="Green Lantern", prize=(140, "Cast-Iron Apron"),
        greets=["You look thin. Sit, sit! I've had this pot\ngoing since Thursday. Or was it spring?",
                "The lantern? It keeps the stew warm, and\nit's the only light the stew looks good in.\nYou're not leaving until you've tried it."],
        loses=["Nobody... finished... their bowl.\nTake the light, then. The stew's all yours.",
               "Tell the captain I'd have come back.\nHe never once asked for seconds."]),
    "ansa": dict(
        name="High Ansa", order=2, they="she", script="me121a", file="a121acm", where="Mount Kazai", place=(6.0, 0.0, -36.0),
        heading=190.0, look=-32, stage=28, again=[0x740], lantern="Blue Lantern", prize=(227, "Lookout's Lens"),
        greets=["I saw you coming three days ago. Your\nsecond sail wants mending, by the way.",
                "This blue light and one good glass, and\nevery ship in the world signals back to me.\nYou'll have to come up and take it."],
        loses=["Didn't see... that one coming.\nTake it. My eyes are tired anyway.",
               "There's a ship I look for every night.\nNo lights. Still flying. He hasn't stopped."]),
    "hale": dict(
        name="Doc Hale", order=3, they="he", script="me123a", file="a123acm", where="Glacia", place=(26.0, 0.0, -180.0),
        heading=300.0, look=32, stage=43, again=[0x76C], lantern="Purple Lantern", prize=(141, "Winter Mantle"),
        greets=["Good evening. Do sit down. You look\ndreadful, and I say that as a professional.",
                "The purple light? It soothes my patients.\nNobody has ever complained. Not one word.\nNow, say ah."],
        loses=["Oh dear. My own pulse is... not what it was.\nTake the light. Twice a day, after meals.",
               "And do tell the captain his results came\nback. He won't care for them."]),
    "voss": dict(
        name="Copper Voss", order=4, they="he", script="me018b", file="a018bcm", where="Esparanza's harbor",
        place=(-330.0, -130.0, -185.0), heading=300.0, look=32, stage=130, again=[0x744], comes=0x3DE,
        lantern="Yellow Lantern", prize=(228, "Storm Goggles"),
        greets=["Mind the pieces! That's a rudder, that's a\nstove, and that one's... still ticking.\nStep back.",
                "I needed a light that never fails, so I took\none. Now hold still. I want to see what this\nhand can do."],
        loses=["Ha! Did you see that? Three lamps, and it\nheld! ...Nearly held.",
               "Take the lantern. His ship doesn't need an\nengineer, you know. That engine stopped\nyears ago. It just keeps flying."]),
    "hush": dict(
        name="Mother Hush", order=5, they="she", script="me103a", file="a103acm", where="Shrine Island", place=(-150.0, 0.0, 780.0),
        heading=40.0, look=32, stage=6, again=[0x740], comes=0x3DE, lantern="Silver Lantern",
        prize=(142, "Quiet Veil"),
        # Soltis rises where the island was, with the same landing place
        also=dict(script="me131a", where="Soltis, which was Shrine Island"),
        greets=["...", "*She lays a finger on her lips. She points at\nthe silver lantern, and then at you.\nVery slowly, she shakes her head."],
        loses=["*Her lips move. There is no sound, but you\nunderstand every word.",
               "*He is still steering. No stars, no lights,\nand nobody to tell him where he is.\nPlease. Take him home."]),
}
FIGURE, TOUCH = 3790, 4790      # their keys: no object of these towns has them


def words(text):
    """A line of ours as the game's texts are written: the spaces in one of its own characters."""
    for a, b in (('"', '\\"'), ("...", "\\x81c"), (" ", "\\x7F"), ("\n", "\\\\n")):
        text = text.replace(a, b)
    return text


def says(text, speaker=None, last="\\\\e"):
    """One line. With a star before it nobody says it."""
    if text.startswith("*"):
        text, speaker = text[1:], None
    if speaker:
        return f'{{ speaker = [[{speaker}]], "{words(text)}{last}" }}'
    return f'{{ "\\\\h(\\x81@){words(text)}{last}" }}'


def hides():
    """Each script one of them is in, with what is to be known of it there."""
    for who, one in CREW.items():
        yield who, one
        if "also" in one:
            yield who, {**one, **one["also"]}


def seen(one):
    """The camera on a face while its owner talks, `look` degrees beside where the figure looks, and the one who is
    played on the other side of it, face to face. Without `look` the room's own camera stays, which sees some of them
    from behind."""
    if "look" not in one:
        return []
    (x, y, z), way = one["place"], math.radians(one["heading"] + one["look"])
    side = one["heading"] - math.copysign(35, one["look"])
    eye, at = (x + 36 * math.sin(way), y + 15, z + 36 * math.cos(way)), (x, y + 10.5, z)
    here = x + 18 * math.sin(math.radians(side)), y, z + 18 * math.cos(math.radians(side))
    return [f"  post_object_tag04(var.v10, {', '.join(f'{round(v, 1):g}' for v in here)}, 0, {(side + 180) % 360:g}, 0, none)",
            "  camera_pose_from_live()",
            f"  camera_path_targets({{{{{', '.join(f'{v:g}' for v in (*(round(e, 1) for e in eye), *at))}, 1}}}})"]


def script(who, one=None):
    one = one or CREW[who]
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
             "      set(flags.f07F1)"]
    if "comes" in one:      # what the town knows best how to begin with: an arrival by ship
        lines += [f'      var.v15 = {one["comes"]}']
    lines += ["    end",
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
    lines += seen(one)
    lines += [f"  say(text.{who}_loses{k + 1}, 1)" for k in range(len(one["loses"]))]
    lines += ["  fade_to_black(20)",
              "  wait(20)",
              f"  object_shown({FIGURE}, 0)",
              f"  object_shown({TOUCH}, 0)",
              *(["  camera_effect_end(1)"] if "look" in one else []),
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
    lines += seen(one)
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
              *(["  camera_effect_end(1)"] if "look" in one else []),
              "  create_event_object(var.v10)",
              "  clear(flags.f043F)",
              "  ::done::",
              "  return",
              "end"]
    return "\n".join(lines) + "\n"


def texts(who, one=None):
    one = one or CREW[who]
    rows = [(f"{who}_greets{k + 1}", says(t, one["name"])) for k, t in enumerate(one["greets"])]
    rows += [(f"{who}_ask", says("[Fight.]\n[Not yet.]", f'Fight {one["name"]}?'))]
    rows += [(f"{who}_loses{k + 1}", says(t, one["name"])) for k, t in enumerate(one["loses"])]
    rows += [(f"{who}_goes", says(f'{one["name"]} is gone, like smoke. Where {one["they"]}\nstood, the [{one["lantern"]}] still burns.')),
             (f"{who}_prize", says(f'You take the [{one["lantern"]}],\nand the [{one["prize"][1]}] that lay beside it!'))]
    return (f'-- text/add/{one["script"]}.lua: {one["name"]} in {one["where"]}, the mod\'s own lines. Written by\n'
            "-- tools/mods/crewless_ship/gen_towns.py.\nreturn {\n"
            + "".join(f"  {name} = {text},\n" for name, text in rows) + "}\n")


def corner_texts():
    return (f"-- text/add/{gen_corner.SCRIPT}.lua: {gen_corner.NAME} and his board on Sailors' Island, the mod's own lines. Written by\n"
            "-- tools/mods/crewless_ship/gen_towns.py (gen_corner.py).\nreturn {\n"
            + "".join(f"  {name} = {text},\n" for name, text in gen_corner.texts(SIX, says)) + "}\n")


def names():
    rows = sorted([(one["file"], f'{one["name"]} in {one["where"]}') for one in CREW.values()]
                  + [(gen_corner.FILE, f"{gen_corner.NAME} and his board on Sailors' Island")])
    rows = [(f"{file}_mld", f"{file}.mld", what) for file, what in rows]
    return ("-- The names this mod's scripts pass as files.<name>, so that they compile for a player who never converted the\n"
            "-- disc. Written by tools/mods/crewless_ship/gen_towns.py.\nreturn {\n"
            + "".join(f'  {name} = "{file}", -- {what}\n' for name, file, what in rows + gen_finale.names()) + "}\n")


def made():
    corner = gen_corner.SCRIPT
    out = {"names/files.lua": names(), f"events/add/{corner}.lua": gen_corner.script(SIX, WON, HUNG),
           f"text/add/{corner}.lua": corner_texts()}
    for who, one in hides():
        out[f'events/add/{one["script"]}.lua'] = script(who, one)
        out[f'text/add/{one["script"]}.lua'] = texts(who, one)
    out.update(gen_finale.made(says))
    return out


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("--check", action="store_true", help="write nothing, and stop when a file is not what this makes")
    check = p.parse_args().check
    for path, content in made().items():
        file = MOD / path
        content = content if isinstance(content, bytes) else content.encode("utf-8")
        if check:
            if not file.exists() or file.read_bytes() != content:
                sys.exit(f"{file}: not what tools/mods/crewless_ship/gen_towns.py makes; run it")
        else:
            file.parent.mkdir(parents=True, exist_ok=True)
            file.write_bytes(content)
            print(path)


if __name__ == "__main__":
    main()
