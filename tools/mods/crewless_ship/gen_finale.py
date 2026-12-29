"""The end of The Crewless Ship: what gen_towns.py writes for the battle with the Long Night (route 584) and for her deck (363a).

With all six lanterns lit (0xC51) Old Tallow sees her come, and takes the party to her. The battle is a copy of the disc's 573,
which the mod adds to: our words, our rules for her guns, and twice a turn in the fog, where a bell says which way she has
gone. Won, it leads to her deck, a room of the mod's own. The lanterns light themselves, the captain comes, and waits: the
party may rest at his cabin first, which heals and saves. Then the duel, story battle 262 on stage 201.
"""

import struct

BATTLE, DECK = "me584a", "me363a"
BATTLE_OF, DECK_OF = "me573a", "me101b"         # the player's own scripts whose copies make ours exist
RULES, RULES_FILE = "ships/r584a.lua", "files/field/r584a.tec"
ALL_LIT, HOME = 0xC51, 0xC52                    # all six burn; the captain is beaten, and she has gone home
ABOARD, DUEL = 0xC53, 0xC5E                     # the party has seen him come; the fight with him was asked for
STAGE, ROW = 201, 262
PRIZE = (229, "Last Lantern")

# Her deck (deck.py), in the game's axes.
START, START_HEADING = (0.0, 0.0, 153.0), 180
CAPTAIN, CAPTAIN_HEADING = (0.0, 0.0, -98.0), 0.0
MEET, MEET_HEADING = (0.0, 0.0, -66.0), 180     # where the party stands before him
LIGHTS = (0.0, 28.6, -150.4)                    # the middle of the row of six lanterns, 17 apart
FIGURE, TOUCH, CABIN, PLANK = 3790, 4790, 4000, 4001
LANTERN, SHINE = 5001, 5011                     # the first of the six lanterns, and of their light
STAND, SPENT = 0, 1                             # of his motions: `stand` and `tired`
FILE = "a363acm"

CAPTAIN_NAME = "Captain Blackwick"
VOICE = "A Voice in the Fog"
WHAT = "What will you do?"

# The words of the battle: (name, speaker, text)
BATTLE_TEXTS = [
    ("ghost_hail1", "Aika", "No lights. No crew. And it's turning\ntoward us!"),
    ("ghost_hail2", VOICE, "My lanterns... I can see my lanterns.\nYou have them. Give them back."),
    ("ghost_hail3", "Vyse", "We'll talk about it on your deck, Captain.\nBattle stations!"),
    ("fog_near", "Fina", "She's gone into the fog...\nListen! A bell. It's close, and it's coming\nup behind us!"),
    ("fog_far", "Fina", "She's gone into the fog again...\nThe bell is ahead of us, and it's getting\nquieter."),
    ("fog_ask", WHAT, "[Hold still and let her pass.]\n[Full speed after her!]"),
    ("near_right", "Vyse", "Hold... Hold... There! She slid right past us.\nNow we've got her stern!"),
    ("near_wrong", "Aika", "There's nothing here but fog...\nVyse, she's behind us!"),
    ("far_right", "Vyse", "Full speed! ...There she is.\nWe're right behind her!"),
    ("far_wrong", "Aika", "It's too quiet.\n...Oh no. She went all the way around us!"),
    ("ghost_half", VOICE, "Red. Green. Blue. Purple. Yellow. Silver.\nThey burned for me before they burned for\nyou. They'll burn for me again!"),
    ("ghost_still", "Vyse", "Her guns have stopped. She's just... drifting.\nBring us alongside. We're going over."),
]

# The words on deck
DECK_TEXTS = [
    ("board1", "Aika", "There's nobody here. Nobody at the helm,\nnobody on the ropes..."),
    ("board2", "Vyse", "Six empty hooks. This is where the lanterns\nused to hang."),
    ("board3", "Fina", "Vyse... They're lighting themselves."),
    ("comes1", CAPTAIN_NAME, "Red. Green. Blue. Purple. Yellow. Silver.\nI count them every night. Tonight, for once,\nI got to six."),
    ("comes2", CAPTAIN_NAME, "My crew took my lights and ran. I kept the\nhelm. You don't leave a ship just because\nit's dark."),
    ("comes3", "Vyse", "They asked about you, Captain. Every one\nof them."),
    ("comes4", CAPTAIN_NAME, "Did they. ...Who carries my lanterns carries\nmy ship, and she is not for strangers.\nWhen you're ready, show me your hands."),
    ("ready", f"{CAPTAIN_NAME} waits.", "[Draw your swords.]\n[Not yet.]"),
    ("not_yet", CAPTAIN_NAME, "Take your time.\nI've had nothing else for years."),
    ("cabin", None, "The captain's cabin. Seven cups on the table,\nand the stove is still warm. You sit down for\na while, and feel rested."),
    ("plank", None, "The plank back to your own ship. Vyse looks\nat the captain, and stays."),
    ("won1", CAPTAIN_NAME, "...Well held. That's how she wants to be\nheld. I had forgotten."),
    ("won2", CAPTAIN_NAME, "The fog's lifting. I can see... No, those\naren't stars. Those are harbor lights.\nSomebody left a lamp on for us."),
    ("won3", "Vyse", "Old Tallow. He kept six empty hooks on his\nwall, all this time."),
    ("won4", CAPTAIN_NAME, "Tallow? My lamp boy? He overslept, the\nmorning we sailed. We laughed about it for\na week. ...He waited?"),
    ("won5", CAPTAIN_NAME, "Then I'm late.\nAll hands! We're going home."),
    ("won6", None, "Footsteps on the empty deck. One, two...\nsix of them. Somebody laughs.\nSomebody is cooking."),
    ("won7", None, "Where the captain stood, a small lantern\nburns in all six colors."),
    ("prize", None, f"You take the [{PRIZE[1]}]!"),
]

# What the lamplighter says once all six burn (gen_corner.py)
COMES = ["There. In the fog, past the last buoy.\nNo lights. She's come for them.",
         "I'll put the lanterns in your bow, where he\ncan see them. Is your ship ready, captain?\nThere's no turning back halfway."]
COMES_ASK = ("Meet the Crewless Ship?", "[To the ship!]\n[Not yet.]")
COMES_NO = "She'll wait. She's good at it."
WENT_HOME = ["I saw her go over at first light, all six\nlit. She dipped her flag to me. To me!",
             "I was her lamp boy, see. I slept in, the one\nmorning it mattered. I've been meaning to\nsay sorry ever since.",
             "He rang the bell twice. That's \"all aboard.\"\nBut I'm not packing yet, captain.\nSomebody has to mind the light."]

# Her rules without Lua, a row of four rounds for each of the five paths of the battle's script: (test, value, play, play if
# the test fails). Test -1 is always, 1 her own hull at most `value` per cent. A play is (kind, gun, spell, rounds ahead).
ALWAYS, HULL = -1, 1
GUN, FOCUS, GUARD = (0, 0, -1, 0), (2, -1, -1, 0), (3, -1, -1, 0)


def spell(n):
    return 1, -1, n, 0


PYRES, WEVLES, CRYSTALES, ELECTRES = 24, 21, 27, 33
FOR_SURE = [[(ALWAYS, 0, play, GUARD) for play in row] for row in (
    (GUARD, FOCUS, GUN, FOCUS),         # the first turn: she looks at you
    (GUN, GUN, FOCUS, GUN),
    (FOCUS, GUARD, FOCUS, GUARD),       # you are behind her: her guns do not reach
)] + [
    [(ALWAYS, 0, GUN, GUARD), (HULL, 50, spell(PYRES), GUN), (ALWAYS, 0, GUN, GUARD), (HULL, 50, spell(WEVLES), FOCUS)],
    [(ALWAYS, 0, GUN, GUARD), (ALWAYS, 0, GUN, GUARD), (HULL, 50, spell(CRYSTALES), GUN), (HULL, 50, spell(ELECTRES), GUN)],
]


def rules_file():
    """The bytes of a ship battle's rule file (docs/game/ship-battles.md): a rule is ten halfwords, and {-2, -2} the end."""
    out = b"".join(struct.pack(">10h", test, value, *play, *other) for row in FOR_SURE for test, value, play, other in row)
    return out + struct.pack(">2h", -2, -2)


def fingerprint():
    """What the port finds a rule file's script by (src/formats/ship_rules.c): FNV-1a over its halfwords."""
    n = 0xCBF29CE484222325
    for byte in rules_file():
        n = (n ^ byte) * 0x100000001B3 & 0xFFFFFFFFFFFFFFFF
    return n


def rules():
    return f"""-- ships/r584a.lua: what the Long Night does in her battle, a turn of four rounds for each of the five paths that
-- events/add/{BATTLE}.lua takes. Written by tools/mods/crewless_ship/gen_towns.py (gen_finale.py), with the rule file it
-- belongs to: the port finds it by that file's fingerprint.
--
-- Below half her hull she burns in her lanterns' colors: a spell of another one each time.
local lights = {{ {PYRES}, {WEVLES}, {CRYSTALES}, {ELECTRES} }} -- Pyres, Wevles, Crystales, Electres
local n = 0

local function burns(play)
  return function(self)
    if self.hull_at_most(50) then
      n = n % #lights + 1
      return magic(lights[n])
    end
    return play
  end
end

ship_ai {{
  source = {{ program = 0x{fingerprint():016X} }},
  turns = {{
    {{ guard(), focus(), cannon(0), focus() }},                -- the first turn: she looks at you
    {{ cannon(0), cannon(0), focus(), cannon(0) }},
    {{ focus(), guard(), focus(), guard() }},                  -- you are behind her: her guns do not reach
    {{ cannon(0), burns(cannon(0)), cannon(0), burns(focus()) }},
    {{ cannon(0), cannon(0), burns(cannon(0)), burns(cannon(0)) }}, -- she is behind you
  }},
}}
"""


def battle():
    """What is added to the copy of the disc's battle. byte.b130 is the path of the turn, byte.b262 her hull in per cent."""
    return f"""-- events/add/{BATTLE}.lua: the battle with the Long Night, a copy of the disc's {BATTLE_OF[2:]} with our words, our turns
-- in the fog and our end. Written by tools/mods/crewless_ship/gen_towns.py (gen_finale.py): edit that and run it again.

function around.init()
  init_disc()
  byte.b240 = 0                                 -- which way she goes in the fog: 0 close by, 1 far ahead
  byte.b241 = 0                                 -- her lanterns burn
  return
end

function around._MES_START()
  say(text.ghost_hail1, 1)
  say(text.ghost_hail2, 1)
  say(text.ghost_hail3, 1)
  return
end

function around._TURN_CHK()
  if byte.b241 == 0 and byte.b262 <= 50 and byte.b262 > 0 and byte.b128 > 0 then
    byte.b241 = 1
    say(text.ghost_half, 1)
  end
  _TURN_CHK_disc()
  return
end

-- As she turns away
function around._MES_TURN2A()
  in_the_fog()
  return
end

function around._MES_TURN4()
  in_the_fog()
  return
end

function in_the_fog()
  if byte.b240 == 0 then
    say(text.fog_near, 1)
  else
    say(text.fog_far, 1)
  end
  return
end

function around._EV_TURN2()
  fog_turn()
  return
end

function around._EV_TURN4()
  fog_turn()
  return
end

-- Whoever listens to the bell comes out behind her, and whoever does not has her behind.
function fog_turn()
  _EV_SENKAI()
  refresh_party_row()
  ask(2, text.fog_ask, unset)
  ship_party_menu_drop_list()
  if var.answer == byte.b240 then
    if byte.b240 == 0 then
      say(text.near_right, 1)
    else
      say(text.far_right, 1)
    end
    tunagi1()
    byte.b130 = 2
  else
    tunagi0()
    if byte.b240 == 0 then
      say(text.near_wrong, 1)
    else
      say(text.far_wrong, 1)
    end
    tunagi1()
    byte.b130 = 4
  end
  byte.b240 = 1 - byte.b240
  _SET_PATH()
  return
end

-- She is not sunk: her guns fall silent, and the party goes over.
function around.win()
  ship_scene_controller_clear_flag()
  create_slot_object(var.v10)
  create_slot_object(9000)
  post_object_tag04(var.v10, 70, 0, 20, 0, 0, 0, none)
  post_object_tag04(9000, 200, 0, 0, 0, 0, 0, none)
  camera_pose_from_live()
  camera_set_pose(228, 40, -119, 346.38, 144.87, 0)
  wait(2)
  fn_8020170C(20)
  wait(40)
  say(text.ghost_still, 1)
  fade_to_black(30)
  wait(30)
  create_event_object(var.v10)
  create_event_object(9000)
  return
end

function around.co573a()
  ship_route_warp_to_name(files.{DECK}_sct)
  return
end

function around._LOSE()
  fade_to_black(5)
  ship_clock_pause()
  lose()
  cont()
  if var.answer == 0 then
    ship_route_warp_start(files.{BATTLE}_sct)
  else
    warp_request_stage(files.me090a_sct)
  end
  return
end
"""


def v(place):
    return ", ".join(f"{x:g}" for x in place)


def shot(eye, at, frames=1):
    return f"camera_path_targets({{{{{v(eye)}, {v(at)}, {frames}}}}})"


def deck():
    x, y, z = CAPTAIN
    on_hooks = shot((LIGHTS[0], LIGHTS[1] - 12, LIGHTS[2] + 72), LIGHTS)
    on_him = shot((x + 20, y + 17, z + 46), (x, y + 18, z))         # he is half as tall again as the party
    on_both = shot((x - 48, y + 26, z + 68), (x + 2, y + 13, z + 10))
    lights = "\n".join(f"""  go.sound_effect_priority(0, 5, 7, 1)
  object_shown({LANTERN + k}, 1)
  object_shown({SHINE + k}, 1)
  wait({26 - 3 * k})""" for k in range(6))
    all_lit = "\n".join(f"    object_shown({first + k}, {{}})" for first in (LANTERN, SHINE) for k in range(6))
    says = lambda *names: "\n".join(f"  say(text.{name}, 1)" for name in names)  # noqa: E731
    return f"""-- events/{DECK}.lua: the deck of the Long Night (route 363a, a room of the mod's own: files/field/a363a.mld). Written by
-- tools/mods/crewless_ship/gen_towns.py (gen_finale.py): edit that and run it again. The flags are listed there.
--
--   {PLANK}  the plank          the way back, which nobody takes
--   {CABIN}  his cabin's door   heals, and saves
--   {TOUCH}  the captain        the duel
local text = require "text/{DECK}"

date(2026, 12, 28, 0)

function init()
  set(flags.f043F)
  fade_layer_level(1)
  fade_layer_enabled(1)
  dispatch_prefixed(files.M5280000)     -- the Great Silver Shrine's quiet sounds, and no music
  release_playback()
  if flag(flags.f0{DUEL:X}) == 1 or flag(flags.f0{ABOARD:X}) == 1 then
    route_command_kind1(0, {v(MEET)}, {MEET_HEADING})
  else
    route_command_kind1(0, {v(START)}, {START_HEADING})
  end
  camera_effect1_vector28(0, 23, 27, 0)
  if flag(flags.f0{ABOARD:X}) == 0 then
{all_lit.format(*[0] * 12)}
  end
  clear(flags.f07F0)
  return
end

function loop()
  if flag(flags.f07F0) == 0 then
    set(flags.f07F0)
    request_file_wait(files.{FILE}_mld)
    if flag(flags.f0{ABOARD:X}) == 0 then
      object_shown({FIGURE}, 0)
      object_shown({TOUCH}, 0)
      boarding()
    elseif flag(flags.f0{DUEL:X}) == 1 and var.v15 == 10000 then
      clear(flags.f0{DUEL:X})
      going_home()
    else
      clear(flags.f0{DUEL:X})
      object_shown({FIGURE}, 2)        -- from every floor: the deck's own list does not know him
      object_shown({TOUCH}, 2)
      fn_8020170C(30)
      wait(30)
    end
    clear(flags.f043F)
  end
  return
end

-- The six lanterns light themselves, one after the other, and he is there.
function boarding()
  create_slot_object(var.v10)
  wait(1)
  post_type6_tag12(var.v10, 1, none, 1)
  fn_8020170C(30)
  wait(40)
{says("board1")}
  camera_pose_from_live()
  {on_hooks}
{says("board2")}
  wait(20)
{lights}
  wait(20)
{says("board3")}
  fade_to_black(15)
  wait(15)
  post_object_tag04(var.v10, {v(MEET)}, 0, {MEET_HEADING}, 0, none)
  object_shown({FIGURE}, 2)
  create_slot_object({FIGURE})
  wait(1)
  create_objects_tag1e(0, {FIGURE})
  {on_both}
  fn_8020170C(15)
  wait(20)
  create_objects_tag1d(60, {FIGURE})
  wait(20)
  {on_him}
{says("comes1", "comes2")}
  {on_both}
{says("comes3")}
  {on_him}
{says("comes4")}
  camera_effect_end(1)
  object_shown({TOUCH}, 2)
  create_event_object({FIGURE})
  create_event_object(var.v10)
  set(flags.f0{ABOARD:X})
  return
end

function M0{TOUCH}()
  set(flags.f043F)
  create_slot_object(var.v10)
  wait(1)
  post_type6_tag12(var.v10, 1, none, 1)
  ask(2, text.ready, 1)
  switch(var.answer, 0, fight, 1, stay)
  ::fight::
  set(flags.f0{DUEL:X})
  fade_to_black(30)
  wait(30)
  create_event_object(var.v10)
  request_battle(1, {ROW}, {STAGE}, 3)
  goto done
  ::stay::
{says("not_yet")}
  create_event_object(var.v10)
  clear(flags.f043F)
  ::done::
  return
end

function M0{FIGURE}()
  M0{TOUCH}()
  return
end

-- The duel is won.
function going_home()
  create_slot_object(var.v10)
  object_shown({FIGURE}, 2)
  create_slot_object({FIGURE})
  wait(1)
  post_type6_tag12(var.v10, 1, none, 1)
  post_type6_tag12({FIGURE}, {SPENT}, none, 1)
  camera_pose_from_live()
  {on_him}
  fn_8020170C(30)
  wait(40)
{says("won1")}
  post_type6_tag12({FIGURE}, {STAND}, none, 1)
{says("won2")}
  {on_both}
{says("won3")}
  {on_him}
{says("won4", "won5")}
  {on_both}
  create_objects_tag1e(60, {FIGURE})
  object_shown({FIGURE}, 0)
{says("won6")}
  {on_hooks}
{says("won7")}
  add_item({PRIZE[0]})
{says("prize")}
  set(flags.f0{HOME:X})
  fade_to_black(60)
  wait(60)
  camera_effect_end(1)
  create_event_object({FIGURE})
  create_event_object(var.v10)
  clear(flags.f043F)
  warp_request_stage(files.me004a_sct)
  return
end

-- His cabin: as a disc save point does, the party is healed, the scene's place is the save's, and the save screen opens.
function M0{CABIN}()
  set(flags.f043F)
  create_slot_object(var.v10)
  wait(1)
  post_type6_tag12(var.v10, 1, none, 1)
  party_restore_hp()
  party_restore_mp()
{says("cabin")}
  byte.b44 = 45
  route_transition_wait()
  create_event_object(var.v10)
  clear(flags.f043F)
  return
end

function M0{PLANK}()
  set(flags.f043F)
  create_slot_object(var.v10)
  wait(1)
  post_type6_tag12(var.v10, 1, none, 1)
{says("plank")}
  create_event_object(var.v10)
  clear(flags.f043F)
  return
end
"""


def texts(name, what, rows, says):
    return (f"-- text/{name}.lua: {what}, the mod's own lines. Written by\n-- tools/mods/crewless_ship/gen_towns.py"
            " (gen_finale.py).\nreturn {\n"
            + "".join(f"  {key} = {says(text, speaker)},\n" for key, speaker, text in rows) + "}\n")


def names():
    """What the scripts pass as files.<name>, besides the towns' people."""
    return [(f"{BATTLE}_sct", f"{BATTLE}.sct", "the battle with the Long Night"), (f"{DECK}_sct", f"{DECK}.sct", "her deck"),
            (f"{FILE}_mld", f"{FILE}.mld", "Captain Blackwick on it"), ("me004a_sct", "me004a.sct", "Sailors' Island"),
            ("me090a_sct", "me090a.sct", "the game is over"), ("M5280000", "M5280000", "the shrine's sounds")]


def made(says):
    return {f"events/add/{BATTLE}.lua": battle(),
            f"text/add/{BATTLE}.lua": texts("add/" + BATTLE, "the battle with the Long Night", BATTLE_TEXTS, says),
            f"events/{DECK}.lua": deck(),
            f"text/{DECK}.lua": texts(DECK, "the deck of the Long Night", DECK_TEXTS, says),
            f"files/field/{BATTLE}.sct.from": f"field/{BATTLE_OF}.sct\n",
            f"files/field/{DECK}.sct.from": f"field/{DECK_OF}.sct\n",
            RULES: rules(), RULES_FILE: rules_file()}
