-- Ikazuchi's scenes: the light, the sound and the moment of the blow of each of his actions. The disc
-- has no such file: this makes it. The motions are in files/bchara/mg302.mld (mg302_std.lua says which
-- action plays which), the pieces of light and the cameras in files/beff/f050001ae.mlk; frames are the
-- motion's, 30 a second. tools/mods/twin_dragon_pagoda/build_guardians.py makes both files and compares
-- these rows with them.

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
-- A scene of this file, by its number less 300, on the one he acts on.
local function on_target(frame, number)
  add(call_effect { control = ABORT, first = frame, second = 0x1D, first_14 = number - 300, selector = 3,
      flags = 0x20000000 })
end

local all = {}

-- He comes down with a bolt out of the storm at 24, and cries out from 62.
sound(4, WIND)
show { 5001900, 22, 62 }
sound(24, LAND)
lamp(2, { 0.0, 10.0, 10.0 }, 22, 30, 3, 18, 16.0, 70.0)
sound(62, WAKE)
all[#all + 1] = scene_of(system(0))

-- His club falls at 30, on the one beside him, or a critical one, or from where he stands.
for _, action_of in ipairs { 0x04, 0x05, 0x08 } do
  sound(22, RUSH)
  blow(30)
  show { 5001901, 22, 46 }
  sound(31, LAND)
  all[#all + 1] = scene_of(action(action_of))
end

-- Drum Roll: he stamps at 32 and 52, then the seven drums on his back beat one after another.
film { 5001950, 0, 60 }
film { 5001951, 60, 120 }
dusk(20, 96)
show { 5001902, 30, 78 }
sound(32, LAND)
sound(52, LAND)
show { 5001903, 60, 112 }
sound(62, WAKE)
sound(88, AFTER)
lamp(1, { 0.0, 40.0, -14.0 }, 62, 104, 12, 14, 10.0, 46.0)
blow(100)
all[#all + 1] = scene_of(enemy_move(316))

-- Thunderclap: the sky strikes his raised club at 28, the club the ground at 62, and the thunder runs to the
-- party, who all feel it at 70.
film { 5001952, 0, 54 }
film { 5001953, 54, 122 }
dusk(6, 90)
sound(8, WIND)
show { 5001904, 22, 98 }
sound(28, LAND)
lamp(1, { -8.0, 62.0, 8.0 }, 28, 58, 3, 5, 14.0, 70.0)
sound(44, CHIME)
sound(62, LAND)
sound(68, AFTER)
lamp(2, { 0.0, 12.0, 74.0 }, 64, 80, 3, 16, 26.0, 110.0)
add(allhit { control = ABORT, start = 70, rate = 0.0 })
all[#all + 1] = scene_of(enemy_move(317))

-- Club Smash: he leaps, his club bursts the ground before him at 46, and the crack comes up under the one he
-- meant (the scene ERUPTION, in that one's space).
local ERUPTION, STRIKE = 610, 611
film { 5001954, 0, 42 }
film { 5001955, 42, 88 }
sound(20, WIND)
sound(40, RUSH)
show { 5001907, 44, 82 }
sound(46, LAND)
lamp(2, { 0.0, 10.0, 26.0 }, 46, 54, 2, 16, 14.0, 60.0)
on_target(55, ERUPTION)
blow(57)
all[#all + 1] = scene_of(enemy_move(318))

show { 5001908, 0, 34 }
sound(1, AFTER)
all[#all + 1] = scene_of(enemy_move(ERUPTION))

-- Thunder Drum: he strikes one drum with his open hand at 24, points, and its bolt falls at 44 on the one he
-- points at.
film { 5001956, 0, 31 }
film({ 5001957, 31, 76 }, 3)
dusk(8, 50)
show { 5001905, 22, 44 }
sound(24, LAND)
on_target(43, STRIKE)
blow(45)
all[#all + 1] = scene_of(enemy_move(319))

show { 5001906, 0, 30 }
sound(1, RUSH)
lamp(3, { 0.0, 12.0, 8.0 }, 0, 6, 1, 14, 14.0, 60.0)
all[#all + 1] = scene_of(enemy_move(STRIKE))

-- He falls to his knees, bows, and goes as light. DAMAGE SET's second number keeps the battle waiting until the
-- last of it has gone; the rest is as with the twins (mg3000_std.lua says why).
film { 5001958, 0, 164 }
sound(14, WAKE)
sound(50, LAND)
show { 5001909, 66, 150 }
sound(74, AFTER)
add(chara_fade { control = ABORT, fade_out_start = 88, fade_out_duration = 40, fade_in_start = 164, selector = 5 })
add(damage_set { control = ABORT, value = 0, value_12 = 150 })
all[#all + 1] = scene_of(action(0x0E))

return effects(all)
