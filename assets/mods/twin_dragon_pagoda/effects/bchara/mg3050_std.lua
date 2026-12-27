-- A crow tengu's scenes: the light, the sound and the moment of the blow of each of its actions. The disc has no
-- such file: this makes it. The motions are in files/bchara/mg305.mld (mg305_std.lua says which action plays
-- which), the pieces of light and its camera in files/beff/f050001b1.mlk; frames are the motion's, 30 a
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
-- the crow's own space.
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
local LAND, WIND, RUSH = 25, 111, 62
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

-- It dives out of the sky, brakes at 22, and stays on the wing.
sound(4, RUSH)
show { 5002200, 14, 58 }
sound(22, WIND)
all[#all + 1] = scene_of(system(0))

-- The head of its staff comes down at 20.
for _, action_of in ipairs { 0x04, 0x05, 0x08 } do
  show { 5002201, 12, 36 }
  sound(16, RUSH)
  blow(20)
  sound(21, LAND)
  all[#all + 1] = scene_of(action(action_of))
end

-- Feather Dart: three feathers leave its wings at 22, and are there at 32 (that one's own scene).
local PIERCED = 635
film { 5002250, 18, 62 }
show { 5002202, 18, 46 }
sound(22, RUSH)
on_target(29, PIERCED)
blow(31)
all[#all + 1] = scene_of(enemy_move(333))

show { 5002203, 0, 24 }
sound(1, LAND)
lamp(3, { 0.0, 12.0, 8.0 }, 0, 6, 1, 12, 12.0, 48.0)
all[#all + 1] = scene_of(enemy_move(PIERCED))

-- It falls out of the air at 30, and goes in a heap of feathers.
film { 5002251, 0, 98 }
sound(6, RUSH)
sound(30, LAND)
show { 5002204, 24, 88 }
sound(40, WIND)
add(chara_fade { control = ABORT, fade_out_start = 42, fade_out_duration = 22, fade_in_start = 98, selector = 5 })
add(damage_set { control = ABORT, value = 0, value_12 = 84 })
all[#all + 1] = scene_of(action(0x0E))

return effects(all)
