-- Raikirin's scenes: the light, the sound and the moment of the blow of each of his actions. The disc has no such
-- file: this makes it. The motions are in files/bchara/mg307.mld (mg307_std.lua says which action plays which), the
-- pieces of light and the cameras in files/beff/f050001b3.mlk; frames are the motion's, 30 a second.
-- tools/mods/twin_dragon_pagoda/build_guardians.py makes both files and compares these rows with them.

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
local function lamp(slot, at, start, finish, rise, fall, near, far)
  add(point_light { control = ABORT, type = 0, start = start, finish = finish, first_duration = rise,
      second_duration = fall, source = at, resource_index = slot, target = { 3.0, 2.6, 1.6 }, base_first = near,
      base_second = far })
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
-- The one he acts on starts back at a frame, unhurt yet: a blow lands once in a move, so of two hooves only the
-- second may be the blow. What starts it is a point that goes out from him, and this one is off the board with its
-- first step: a point that met nobody there finds the one he acts on, and nobody else, wherever that one stands.
local OFF_THE_BOARD = 400.0
local function flinch(frame)
  add(colision_box { start = frame - 2, finish = 0, velocity = { 0.0, 0.0, OFF_THE_BOARD }, flags = 0x400 })
end
-- A part of him is seen from a frame on, or not any more. Its number is the one enemies.lua knows it by, which sets
-- all of them right as the next round begins.
local MANTLE, CHARGE = 81, 82
local function part(frame, number, shown)
  add(set_command { control = ABORT, options = 0x00040000, countdown = frame, value = shown and number or -number })
end
-- A scene of this file, by its number less 300, on the one he acts on.
local function on_target(frame, number)
  add(call_effect { control = ABORT, first = frame, second = 0x1D, first_14 = number - 300, selector = 3,
      flags = 0x20000000 })
end

local all = {}

-- He gallops down out of the storm, is on the ground at 24, and rears at 46.
show { 5002400, 0, 70 }
sound(2, WIND)
sound(24, LAND)
lamp(2, { 0.0, 10.0, 12.0 }, 24, 30, 2, 18, 16.0, 70.0)
sound(48, AFTER)
all[#all + 1] = scene_of(system(0))

-- His horn, at the one beside him, or a critical one, or from where he stands.
for _, action_of in ipairs { 0x04, 0x05, 0x08 } do
  sound(20, RUSH)
  show { 5002401, 19, 42 }
  blow(25)
  sound(26, LAND)
  all[#all + 1] = scene_of(action(action_of))
end

-- Gathering Storm: the sky draws together over his horn, strikes it at 42, and the light stays on it.
film { 5002452, 0, 96 }
dusk(8, 80)
show { 5002405, 14, 92 }
sound(12, WIND)
sound(24, CHIME)
sound(42, LAND)
lamp(1, { 0.0, 56.0, 0.0 }, 42, 70, 2, 14, 14.0, 80.0)
part(43, CHARGE, true)
sound(46, AFTER)
blow(48)
all[#all + 1] = scene_of(enemy_move(338))

-- Heaven's Lance: he lowers his horn at the one he means, and at 46 all of it leaves as one line. From 52 the camera
-- is with that one, in that one's space, whose own scene it goes through.
local HOOF, HOOF_AGAIN, PIERCED = 650, 651, 652
film { 5002453, 0, 43 }
film { 5002454, 43, 52 }
film({ 5002455, 52, 96 }, 3)
dusk(4, 60)
show { 5002406, 14, 66 }
sound(12, WAKE)
sound(28, CHIME)
part(47, CHARGE, false)
sound(46, RUSH)
on_target(50, PIERCED)
sound(52, LAND)
blow(54)
all[#all + 1] = scene_of(enemy_move(339))

show { 5002407, 0, 32 }
sound(3, AFTER)
lamp(3, { 0.0, 12.0, 8.0 }, 0, 8, 1, 16, 18.0, 90.0)
all[#all + 1] = scene_of(enemy_move(PIERCED))

-- Twin Hoof: he rears and stamps at 34 and 56, and each hoof comes down on the one he means as a hoof of lightning.
-- That one starts back at the first; the second is the blow.
film { 5002450, 0, 31 }
film({ 5002451, 31, 88 }, 3)
show { 5002402, 30, 90 }
sound(16, WAKE)
sound(34, LAND)
on_target(35, HOOF)
flinch(37)
sound(56, LAND)
on_target(57, HOOF_AGAIN)
blow(59)
all[#all + 1] = scene_of(enemy_move(340))

show { 5002403, 0, 32 }
sound(1, RUSH)
all[#all + 1] = scene_of(enemy_move(HOOF))

show { 5002404, 0, 34 }
sound(1, AFTER)
lamp(3, { 0.0, 10.0, 8.0 }, 0, 6, 1, 14, 14.0, 60.0)
all[#all + 1] = scene_of(enemy_move(HOOF_AGAIN))

-- Storm Mantle: the storm goes round him, closer and closer, strikes him at 48, and lies down on his back.
film { 5002456, 0, 108 }
dusk(4, 92)
show { 5002408, 8, 88 }
sound(6, WIND)
sound(24, WIND)
sound(48, LAND)
lamp(2, { 0.0, 34.0, 14.0 }, 48, 60, 1, 20, 20.0, 110.0)
part(50, MANTLE, true)
sound(54, AFTER)
blow(58)
sound(64, WAKE)
all[#all + 1] = scene_of(enemy_move(341))

-- Thunder Gallop: he starts at 18, is among the party at 36, and past it; they all feel it at 40. He comes back down
-- out of the storm at 74.
film { 5002457, 0, 53 }
film { 5002458, 53, 112 }
dusk(4, 84)
show { 5002409, 16, 98 }
sound(18, RUSH)
sound(26, WIND)
sound(37, LAND)
sound(43, AFTER)
lamp(2, { 0.0, 12.0, 74.0 }, 36, 52, 2, 16, 26.0, 110.0)
add(allhit { control = ABORT, start = 40, rate = 0.0 })
sound(74, LAND)
all[#all + 1] = scene_of(enemy_move(342))

-- He rears once more, kneels, lies down and lays his head on the ground; and goes back up, bolt by bolt. DAMAGE
-- SET's second number keeps the battle waiting until the last of it has gone; the rest is as with the twins
-- (mg3000_std.lua says why).
film { 5002459, 0, 164 }
sound(14, WAKE)
sound(52, LAND)
show { 5002410, 66, 150 }
sound(74, AFTER)
add(chara_fade { control = ABORT, fade_out_start = 88, fade_out_duration = 40, fade_in_start = 164, selector = 5 })
add(damage_set { control = ABORT, value = 0, value_12 = 150 })
all[#all + 1] = scene_of(action(0x0E))

return effects(all)
