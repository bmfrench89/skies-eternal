-- Doc Hale's scenes: the light, the sound and the moment of the blow of each of his actions. The disc has no such
-- file: this makes it. The motions are in files/bchara/mg314.mld (mg314_std.lua says which action plays which), the
-- pieces of light and the cameras in files/beff/f050001ba.mlk; frames are the motion's, 30 a second.
-- tools/mods/crewless_ship/build_crew.py makes both files and compares these rows with them.

local ABORT = control.abortable

-- 0x00800000 alone: the effect drawer, in his own space, his pieces of light as their files say
local LIGHT = 0x00800000

local commands = {}
local function add(command) commands[#commands + 1] = command end
-- What is gathered since the last one, as the scene of an action.
local function scene_of(key)
  local made = scene(key)(commands)
  commands = {}
  return made
end

-- A piece of light: { its model, its first frame, its last }, each made for that many frames.
local function show(piece)
  add(putmodel_minus { control = ABORT, model = piece[1], flags = LIGHT, start = piece[2], finish = piece[3],
      active = piece[2], initial_vector = { 1.0, 1.0, 1.0 }, phase_step = 1.0 })
end
-- A shot of a camera of its own: { the camera, its first frame, its last }. mode 0 is his own space, 3 that of
-- the one he acts on.
local function film(shot, mode)
  add(motion_camera { control = ABORT, model = shot[1], flags = 0x08000000, start = shot[2], finish = shot[3],
      mode = mode or 0 })
end
-- A light of the battle's own, violet or cold and a flash bright, or as much of that as `part` says: what lasts would
-- bleach him.
local VIOLET, COLD = { 2.1, 1.1, 3.0 }, { 1.6, 2.1, 3.0 }
local function lamp(slot, colour, at, start, finish, rise, fall, near, far, part)
  part = part or 1.0
  add(point_light { control = ABORT, type = 0, start = start, finish = finish, first_duration = rise,
      second_duration = fall, source = at, resource_index = slot,
      target = { colour[1] * part, colour[2] * part, colour[3] * part }, base_first = near, base_second = far })
end
-- The stage goes dark round him, and light again.
local function dusk(start, finish)
  add(stage_light { control = ABORT, start = start, finish = finish, first_duration = 16, second_duration = 24,
      first_source = { 0.42, 0.42, 0.56 }, second_source = { 0.5, 0.5, 0.7 } })
end
-- Sounds by their numbers in the battle's fixed table, the ones the two S-moves use (never auditioned).
local WAKE, CHIME, LAND, WIND, RUSH, AFTER = 28, 81, 25, 111, 62, 115
local function sound(frame, id)
  add(se_request { control = 0x8000, start = frame, channel = 7, sound = id })
end
-- The blow lands at a frame of the motion instead of at its end. The turn is still over when the motion is.
local LANDS = 0x20000000
local function blow(frame)
  add(set_command { control = ABORT, options = LANDS, countdown = frame })
end
-- A scene of this file, by its number less 300, on the one he acts on.
local function on_target(frame, number)
  add(call_effect { control = ABORT, first = frame, second = 0x1D, first_14 = number - 300, selector = 3,
      flags = 0x20000000 })
end

local all = {}

-- He walks out of a cold mist, is on his place at 44, lifts his hat, bows low at 66, and raises the syringe at 100.
show { 5003100, 0, 120 }
sound(2, WIND)
sound(13, LAND)
sound(35, LAND)
sound(66, WAKE)
sound(101, CHIME)
all[#all + 1] = scene_of(system(0))

-- Three scalpels: out of his coat, and flicked at 36, 45 and 54; they cut the one he means from 41 on (that one's own
-- scene, 667).
local CUTS, NEEDLE, MIST = 667, 668, 670
for _, action_of in ipairs { 0x04, 0x05, 0x08 } do
  show { 5003101, 34, 70 }
  sound(36, RUSH)
  sound(45, RUSH)
  sound(54, RUSH)
  on_target(41, CUTS)
  blow(60)
  all[#all + 1] = scene_of(action(action_of))
end

show { 5003102, 0, 34 }
sound(1, LAND)
sound(10, LAND)
sound(19, LAND)
lamp(3, VIOLET, { 0.0, 10.0, 8.0 }, 0, 22, 1, 6, 14.0, 56.0, 0.6)
all[#all + 1] = scene_of(enemy_move(CUTS))

-- Bedside Manner: the watch is out at 20 and swings from 32 to 78. The mist gathers round the one he means from 50
-- (that one's own scene, 670), and the second camera is in that one's space. Sleep takes hold at 90, if it does.
film { 5003150, 0, 58 }
film({ 5003151, 58, 104 }, 3)
dusk(4, 80)
show { 5003103, 18, 92 }
sound(20, CHIME)
sound(39, CHIME)
sound(53, CHIME)
sound(67, CHIME)
sound(50, WIND)
lamp(1, VIOLET, { 4.0, 18.0, 10.0 }, 28, 76, 10, 14, 8.0, 40.0, 0.3)
on_target(50, MIST)
blow(90)
all[#all + 1] = scene_of(enemy_move(356))

show { 5003104, 0, 60 }
sound(6, WIND)
lamp(3, VIOLET, { 0.0, 12.0, 6.0 }, 4, 44, 12, 14, 12.0, 50.0, 0.3)
all[#all + 1] = scene_of(enemy_move(MIST))

-- The Operation: two taps at 22 and 29, a drop at 33, back at 44, and in at 52. The great needle falls on the one he
-- means (that one's own scene, 668) from 56, and strikes at 70.
film { 5003152, 0, 56 }
film({ 5003153, 56, 94 }, 3)
dusk(2, 76)
show { 5003105, 18, 76 }
sound(22, CHIME)
sound(29, CHIME)
sound(44, WAKE)
sound(52, RUSH)
lamp(1, VIOLET, { -2.0, 18.0, 16.0 }, 51, 58, 2, 12, 10.0, 48.0, 0.8)
on_target(56, NEEDLE)
blow(70)
all[#all + 1] = scene_of(enemy_move(357))

show { 5003106, 0, 38 }
sound(2, RUSH)
sound(14, LAND)
sound(18, AFTER)
lamp(3, VIOLET, { 0.0, 10.0, 8.0 }, 14, 30, 1, 14, 14.0, 62.0)
all[#all + 1] = scene_of(enemy_move(NEEDLE))

-- Cold Compress: the bag is in his hand at 14 and open at 31; he peers in, and shakes the frost out from 58. It is on
-- the party from 74.
film { 5003154, 0, 56 }
film { 5003155, 56, 112 }
dusk(4, 92)
show { 5003107, 28, 110 }
sound(14, LAND)
sound(32, WIND)
sound(58, RUSH)
sound(72, WIND)
sound(82, AFTER)
lamp(1, COLD, { 2.0, 14.0, 10.0 }, 32, 74, 8, 12, 8.0, 40.0, 0.35)
lamp(2, COLD, { 0.0, 16.0, 74.0 }, 72, 102, 6, 18, 26.0, 120.0, 0.7)
add(allhit { control = ABORT, start = 76, rate = 0.0 })
all[#all + 1] = scene_of(enemy_move(358))

-- He takes his own pulse from 32, looks at his watch from 56, shakes his head, is on his knees at 84 and on his side
-- at 112, and what is left of him goes as embers. DAMAGE SET's second number keeps the battle waiting until the last
-- of it has gone; the rest is as with the pagoda's twins (its mg3000_std.lua says why).
film { 5003156, 0, 170 }
sound(10, WIND)
sound(30, LAND)
sound(56, CHIME)
sound(86, LAND)
sound(112, AFTER)
show { 5003108, 24, 168 }
add(chara_fade { control = ABORT, fade_out_start = 122, fade_out_duration = 30, fade_in_start = 170, selector = 5 })
add(damage_set { control = ABORT, value = 0, value_12 = 160 })
all[#all + 1] = scene_of(action(0x0E))

return effects(all)
