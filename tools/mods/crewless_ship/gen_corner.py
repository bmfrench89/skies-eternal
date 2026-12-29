"""The lamplighter's corner on Sailors' Island: what gen_towns.py writes into me004a's script and texts, and where its things
stand (crew/board.py makes them, build_corner.py puts them in a file).

Old Tallow stands beside his board once the Delphinus can fly above the high clouds (the ship's class, byte.b6, is 10 or more),
as the pagoda does. Then all six hides can be reached, and the party is about as strong as the first of them. He begins the
hunt (0xC50) when he is told yes, hangs every lantern the party brings, and once all six burn sets 0xC51: the ghost ship may
come. From the next talk on he sends the party to her (gen_finale.py), and when she has gone home (0xC52) his hooks are empty.
"""

import gen_finale

SCRIPT, FILE = "me004a", "a004acm"
HUNT, ALL_LIT, HOME = 0xC50, gen_finale.ALL_LIT, gen_finale.HOME
AWAY = 0x7F2        # the corner is put away: the party is in one of the houses, whose walls would not hide it
BROUGHT = 0x7F3     # he has just hung one, and has no hint to give besides
SHIP = 10           # the class of the ship that gets above the high clouds

PLACE, HEADING = (-44.0, 32.0, 104.6), 0.0      # the board: before the inn's south wall, looking at the lane
MAN, MAN_HEADING = (-13.5, 32.0, 108.0), -14.0
TALKS = 312                                     # the way he turns to the party, which stands at PARTY and looks at him
PARTY, PARTY_HEADING = (-23.0, 32.0, 113.0), 118
TALK_SHOT = "{0, 47, 135, -21, 42.5, 107, 1}"   # both of them, with the board behind
ASIDE = (-78.0, 32.0, 113.0)                    # where the party waits while the posters are read, out of the picture
HOOKS = [-17.0 + 6.8 * k for k in range(6)]     # x of each hook from the board's middle, in the order of the crew
HANGS = 21.4                                    # how high the hooks are
REACH = (-7.0, 1.0)                             # where he holds his pole's hook in the motion `light`: x and z from his feet
FIGURE, TOUCH, READ, BOARD, LANTERN, SHINE, STAMP = 3790, 4790, 4791, 3780, 3781, 3791, 3801
STAND, TALK, POINT, LIGHT = 0, 1, 2, 3          # his motions
HUNG_AT = 48                                    # the frame of `light` in which the lantern is on its hook

NAME = "Old Tallow"
MEETS = ["Evening, captain. Or is it morning?\nI light the lamps. I don't read clocks.",
         "There's a ship adrift out there, and nobody\naboard. The Crewless Ship. Everyone tells\nthe story, and nobody asks where they went.",
         "I'll tell you. Six of her crew ran off one\nnight, and each took one of her lanterns.\nWithout lights, a ship never gets home.",
         "Here's my board: six faces, and six hooks.\nBring me the lanterns and I'll hang them up.\nWhatever else they stole, you keep."]
ASKS = ("Hunt the crew?", "[I'll find them.]\n[Not today.]")
YES = "Good! The posters say where they were seen.\nGo in any order. But word gets around, so\nthe last ones will be ready for you."
NO = "No hurry. That ship's been dark for years.\nIt can be dark a little longer."
ALL = ["Six lights. I've waited a long time to see\nthat wall.",
       "But nobody lights six lamps without being\nseen. When the fog comes up, captain, keep\nyour cannons loaded."]
EMPTY = "Six faces, six stamps. All six lanterns are\nlit."
GONE = "Six faces, six stamps, and six empty hooks.\nThe lanterns are where they belong."
# For each of the crew: what the poster says, what he says of one who is still out there, and of the lantern as it hangs.
CREW = {
    "moll": ("Gunner of the Crewless Ship. Somebody\nkeeps buying all the lamp oil in town.\nLast seen in Maramba.",
             "Moll? Walk down to the port of Maramba.\nIf you smell lamp oil, you're close.",
             "There. Burns like it never left.\nStill smells of her, mind."),
    "teague": ("Cook of the Crewless Ship. He is very\ngenerous, and nobody asks for seconds.\nLast seen in Horteka.",
               "Teague will be where people eat. Horteka,\nI hear. Take something for a bad stomach.",
               "There. Had to scrape the gravy off.\nDon't ask what kind."),
    "ansa": ("Lookout of the Crewless Ship. On the\nmountain, something flashes at every ship\nthat passes. Last seen on Mount Kazai.",
             "Ansa always had to be higher up than\nanybody. Try Mount Kazai, and watch out\nfor her birds.",
             "There. Polished like a lens. You could\nsignal the moon with that one."),
    "hale": ("Surgeon of the Crewless Ship. He says the\ncold keeps his patients fresh.\nLast seen in Glacia.",
             "Doc Hale... Brrr. Glacia, they say.\nWhatever you do, stay awake near him.",
             "There. Cold to the touch, even lit.\nI don't like that one."),
    "voss": ("Engineer of the Crewless Ship. The wrecks\nin the harbor lose parts every night.\nLast seen in Esparanza.",
             "Voss can't leave broken things alone.\nEsparanza's harbor is full of them.",
             "There. He put a second wick in it.\nBrighter than new, the show-off."),
    "hush": ("Navigator of the Crewless Ship. Go in\nsinging. If you come out quiet, she was\nthere. Last seen on Shrine Island.",
             "Mother Hush knew all the quiet places.\nLook on Shrine Island, and mind your voice.",
             "There. ...Did you hear that? No.\nNeither did I."),
}


def things():
    """The keys of what always stands there."""
    return [BOARD, FIGURE, TOUCH, READ]


def at(x, y, z):
    return f"{PLACE[0] + x:g}, {PLACE[1] + y:g}, {PLACE[2] + z:g}"


def put(who, place, heading):
    return f"  post_object_tag04({who}, {', '.join(f'{v:g}' for v in place)}, 0, {heading % 360:g}, 0, none)"


def party_to(place, heading):
    """Puts the one who is played somewhere at once. (route_command_kind1 would wait for the end of the scene.)"""
    return put("var.v10", place, heading)


def man_to(place, heading):
    """Puts the lamplighter somewhere at once."""
    return put(FIGURE, place, heading)


def script(crew, won, hung):
    """crew: gen_towns' names in order. won, hung: the first flags."""
    who = list(CREW)
    begins = ["  set(flags.f043F)", "  create_slot_object(var.v10)", f"  create_slot_object({FIGURE})", "  wait(1)",
              "  post_type6_tag12(var.v10, 1, none, 1)", "  camera_pose_from_live()", "  face_to_face()"]
    ends = ["  camera_effect_end(1)", man_to(MAN, MAN_HEADING),
            f"  post_type6_tag12({FIGURE}, {STAND}, none, 1)", f"  create_event_object({FIGURE})",
            "  create_event_object(var.v10)", "  clear(flags.f043F)", "  return", "end", ""]
    out = [f"-- events/add/{SCRIPT}.lua: {NAME}, the lamplighter, and his board on Sailors' Island. Written by",
           "-- tools/mods/crewless_ship/gen_towns.py (gen_corner.py), which lists the flags: edit its texts and run it again.", "",
           "function around.loop()",
           "  if flag(flags.f07F0) == 0 then",
           "    set(flags.f07F0)",
           f"    if byte.b6 >= {SHIP} or flag(flags.f0{HUNT:X}) == 1 then",
           f"      request_file_wait(files.{FILE}_mld)",
           "      set(flags.f07F1)",
           f"      set(flags.f0{AWAY:X})                       -- the next round shows it, unless the game begins in the inn",
           "    end",
           "  elseif flag(flags.f07F1) == 1 then",
           f"    if flag(flags.f0400) == 1 and flag(flags.f0{AWAY:X}) == 0 then",
           f"      set(flags.f0{AWAY:X})",
           "      corner_hidden()",
           f"    elseif flag(flags.f0400) == 0 and flag(flags.f0{AWAY:X}) == 1 then",
           f"      clear(flags.f0{AWAY:X})",
           "      corner_shown()",
           "    end",
           "  end",
           "  loop_disc()",
           "  return",
           "end", "",
           "function corner_shown()"]
    out += [f"  object_shown({key}, 2)" for key in things()]
    for k in range(6):
        out += [f"  if flag(flags.f0{hung + k:X}) == 1 then", f"    object_shown({STAMP + k}, 2)",
                f"    if flag(flags.f0{HOME:X}) == 0 then"]
        out += [f"      object_shown({first + k}, 2)" for first in (LANTERN, SHINE)]
        out += ["    end", "  end"]
    out += ["  return", "end", "", "function corner_hidden()"]
    out += [f"  object_shown({key}, 0)" for key in things()]
    out += [f"  object_shown({first + k}, 0)" for k in range(6) for first in (LANTERN, SHINE, STAMP)]
    out += ["  return", "end", "", "function face_to_face()",
            man_to(MAN, TALKS),
            party_to(PARTY, PARTY_HEADING),
            f"  post_type6_tag12({FIGURE}, {TALK}, none, 1)",
            f"  camera_path_targets({{{TALK_SHOT}}})",
            "  return", "end", "",
            f"function M0{TOUCH}()"] + begins
    out += [f"  if flag(flags.f0{HUNT:X}) == 0 then"]
    out += [f"    say(text.tallow_meets{n + 1}, 1)" for n in range(len(MEETS) - 1)]
    out += [f"    post_type6_tag13({FIGURE}, {POINT}, none, 1)",
            f"    say(text.tallow_meets{len(MEETS)}, 1)",
            f"    post_type6_tag12({FIGURE}, {TALK}, none, 1)",
            "    ask(2, text.tallow_asks, 1)",
            "    if var.answer == 0 then",
            f"      set(flags.f0{HUNT:X})",
            "      say(text.tallow_yes, 1)",
            "    else",
            "      say(text.tallow_no, 1)",
            "    end"]
    out += ["  else", f"    clear(flags.f0{BROUGHT:X})"]
    for k, name in enumerate(who):
        out += [f"    if flag(flags.f0{won + k:X}) == 1 and flag(flags.f0{hung + k:X}) == 0 then",
                f"      {name}_hangs()", "    end"]
    lit = " and ".join(f"flag(flags.f0{hung + k:X}) == 1" for k in range(6))
    out += [f"    if flag(flags.f0{ALL_LIT:X}) == 0 and {lit} then", f"      set(flags.f0{ALL_LIT:X})"]
    out += [f"      say(text.tallow_all{n + 1}, 1)" for n in range(len(ALL))]
    out += [f"    elseif flag(flags.f0{BROUGHT:X}) == 1 then", f"      clear(flags.f0{BROUGHT:X})"]
    for k, name in enumerate(who):
        out += [f"    elseif flag(flags.f0{won + k:X}) == 0 then", f"      say(text.tallow_{name}, 1)"]
    out += [f"    elseif flag(flags.f0{HOME:X}) == 1 then"]
    out += [f"      say(text.tallow_home{n + 1}, 1)" for n in range(len(gen_finale.WENT_HOME))]
    out += ["    else"]
    out += [f"      say(text.tallow_comes{n + 1}, 1)" for n in range(len(gen_finale.COMES))]
    out += ["      ask(2, text.tallow_comes_ask, 1)",
            "      if var.answer == 0 then",
            "        fade_to_black(30)",
            "        wait(30)",
            "        camera_effect_end(1)",
            f"        create_event_object({FIGURE})",
            "        create_event_object(var.v10)",
            f"        ship_route_warp_start(files.{gen_finale.BATTLE}_sct)",
            "        jump(to_the_ship)",
            "      end",
            "      say(text.tallow_comes_no, 1)",
            "    end"]
    out += ["  end"] + ends + ["function to_the_ship()", "  return", "end", ""]
    for k, name in enumerate(who):
        x = PLACE[0] + HOOKS[k]
        out += [f"function {name}_hangs()",
                f"  say(text.{name}_brings, 1)",
                "  fade_to_black(15)",
                "  wait(15)",
                man_to((x + REACH[0], PLACE[1], PLACE[2] + 2.0 + REACH[1]), 180),
                party_to((MAN[0] - 6, MAN[1], MAN[2] + 4), 280),
                f"  post_type6_tag12({FIGURE}, {STAND}, none, 1)",
                f"  camera_path_targets({{{{{at(HOOKS[k] * 0.6, 17.5, 42)}, {at(HOOKS[k] * 0.8, 13.5, 0)}, 1}}}})",
                "  fn_8020170C(15)",
                "  wait(20)",
                f"  go.post_type6_tag13({FIGURE}, {LIGHT}, none, 1)",
                f"  wait({HUNG_AT})",
                f"  object_shown({LANTERN + k}, 2)",
                f"  object_shown({SHINE + k}, 2)",
                "  go.sound_effect_priority(0, 5, 7, 1)",
                "  wait(40)",
                f"  object_shown({STAMP + k}, 2)",
                f"  set(flags.f0{hung + k:X})",
                f"  set(flags.f0{BROUGHT:X})",
                "  wait(20)",
                f"  say(text.{name}_hung, 1)",
                "  fade_to_black(15)",
                "  wait(15)",
                "  face_to_face()",
                "  wait(2)",
                "  fn_8020170C(15)",
                "  wait(15)",
                "  return", "end", ""]
    out += ["-- The board: whoever is still wanted, one poster after the other", f"function M0{READ}()",
            "  set(flags.f043F)", "  create_slot_object(var.v10)", "  wait(1)", "  post_type6_tag12(var.v10, 1, none, 1)",
            party_to(ASIDE, 90),
            "  camera_pose_from_live()", f"  camera_path_targets({{{{{at(0, 15, 36)}, {at(0, 12.5, 0)}, 1}}}})", "  wait(20)"]
    for k, name in enumerate(who):
        out += [f"  if flag(flags.f0{hung + k:X}) == 0 then",
                f"    camera_path_targets({{{{{at(HOOKS[k], 10.6, 17)}, {at(HOOKS[k], 8.4, 0)}, 12}}}})",
                f"    say(text.{name}_poster, 1)", "  end"]
    out += [f"  if flag(flags.f0{HOME:X}) == 1 then", "    say(text.board_gone, 1)",
            f"  elseif {lit} then",
            "    say(text.board_empty, 1)", "  end",
            party_to((PLACE[0], PLACE[1], PLACE[2] + 9.5), 180),
            "  camera_effect_end(1)", "  create_event_object(var.v10)", "  clear(flags.f043F)", "  return", "end"]
    return "\n".join(out) + "\n"


def texts(crew, says):
    """The rows of the text file: crew is gen_towns' CREW as far as it goes, says makes a line of the game's."""
    names = {who: one for who, one in crew.items()}
    rows = [(f"tallow_meets{n + 1}", says(t, NAME)) for n, t in enumerate(MEETS)]
    rows += [("tallow_asks", says(ASKS[1], ASKS[0])), ("tallow_yes", says(YES, NAME)), ("tallow_no", says(NO, NAME)),
             ("board_empty", says(EMPTY)), ("board_gone", says(GONE))]
    rows += [(f"tallow_comes{n + 1}", says(t, NAME)) for n, t in enumerate(gen_finale.COMES)]
    rows += [("tallow_comes_ask", says(gen_finale.COMES_ASK[1], gen_finale.COMES_ASK[0])),
             ("tallow_comes_no", says(gen_finale.COMES_NO, NAME))]
    rows += [(f"tallow_home{n + 1}", says(t, NAME)) for n, t in enumerate(gen_finale.WENT_HOME)]
    rows += [(f"tallow_all{n + 1}", says(t, NAME)) for n, t in enumerate(ALL)]
    for who, (poster, hint, hung) in CREW.items():
        name, lantern = names[who]
        rows += [(f"{who}_poster", says(poster, f"Wanted: {name}")), (f"tallow_{who}", says(hint, NAME)),
                 (f"{who}_brings", says(f"Let me see... The [{lantern}]!\nHold it up, and mind my moustache.", NAME)),
                 (f"{who}_hung", says(hung, NAME))]
    return rows
