-- A mist shade's scenes: the light, the sound and the moment of the blow of each of its actions. The disc has no
-- such file: this makes it. The motions are in files/bchara/mg309.mld (mg309_std.lua says which action plays
-- which), the pieces of light and its cameras in files/beff/f050001b5.mlk; frames are the motion's, 30 a
-- second. tools/mods/twin_dragon_pagoda/build_guardians.py makes both files and compares these rows with them.

local ABORT = control.abortable

-- 0x00800000 alone: the effect drawer, in its own space, its pieces of light as their files say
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
-- A shot of a camera of its own: { the camera, its first frame, its last }. It is in
-- the shade's own space.
local function film(shot)
  add(motion_camera { control = ABORT, model = shot[1], flags = 0x08000000, start = shot[2], finish = shot[3],
      mode = 0 })
end
local function lamp(slot, at, start, finish, rise, fall, near, far)
  add(point_light { control = ABORT, type = 0, start = start, finish = finish, first_duration = rise,
      second_duration = fall, source = at, resource_index = slot, target = { 1.6, 2.3, 3.2 }, base_first = near,
      base_second = far })
end
-- Sounds by their numbers in the battle's fixed table, the ones the two S-moves use (never auditioned).
local WAKE, LAND, WIND, RUSH = 28, 25, 111, 62
local function sound(frame, id)
  add(se_request { control = 0x8000, start = frame, channel = 7, sound = id })
end
-- The blow lands at a frame of the motion instead of at its end. The turn is still over when the motion is.
local LANDS = 0x20000000
local function blow(frame)
  add(set_command { control = ABORT, options = LANDS, countdown = frame })
end
-- A scene of this file, by its number less 300, on the one it acts on.
local function on_target(frame, number)
  add(call_effect { control = ABORT, first = frame, second = 0x1D, first_14 = number - 300, selector = 3,
      flags = 0x20000000 })
end

local all = {}

-- The mist gathers on its place, and stands up out of the ground at 24.
sound(2, WIND)
show { 5002600, 0, 70 }
sound(38, WAKE)
all[#all + 1] = scene_of(system(0))

-- It stays in its mist when it bites: jaws of mist close on the one it means at 23 (that one's own scene).
local MAW, HUSHED = 665, 666
for _, action_of in ipairs { 0x04, 0x05, 0x08 } do
  sound(17, RUSH)
  on_target(13, MAW)
  blow(24)
  sound(24, LAND)
  all[#all + 1] = scene_of(action(action_of))
end
show { 5002601, 0, 26 }
all[#all + 1] = scene_of(enemy_move(MAW))

-- Hushing Mist: its breath leaves it at 30 without a sound, and closes on the voice of the one it means at 43.
film { 5002650, 16, 74 }
show { 5002602, 24, 64 }
sound(10, WAKE)
on_target(38, HUSHED)
blow(52)
all[#all + 1] = scene_of(enemy_move(347))

show { 5002603, 0, 36 }
sound(1, WIND)
sound(13, LAND)
all[#all + 1] = scene_of(enemy_move(HUSHED))

-- It comes apart, and its eyes go out.
film { 5002651, 0, 104 }
sound(8, WAKE)
sound(34, WIND)
show { 5002604, 26, 92 }
add(chara_fade { control = ABORT, fade_out_start = 48, fade_out_duration = 28, fade_in_start = 104, selector = 5 })
add(damage_set { control = ABORT, value = 0, value_12 = 90 })
all[#all + 1] = scene_of(action(0x0E))

return effects(all)
