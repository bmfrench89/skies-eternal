-- Hayate's scenes: the light, the sound and the moment of the blow of each of his actions. The disc has no
-- such file: this makes it. The motions are in files/bchara/mg304.mld (mg304_std.lua says which action plays
-- which), the pieces of light and the cameras in files/beff/f050001b0.mlk; frames are the motion's, 30 a
-- second. tools/mods/twin_dragon_pagoda/build_guardians.py makes both files and compares these rows with them.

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
      second_duration = fall, source = at, resource_index = slot, target = { 1.6, 2.3, 3.2 }, base_first = near,
      base_second = far })
end
-- The stage goes dark round him, and light again.
local function dusk(start, finish)
  add(stage_light { control = ABORT, start = start, finish = finish, first_duration = 16, second_duration = 24,
      first_source = { 0.38, 0.44, 0.60 }, second_source = { 0.44, 0.52, 0.74 } })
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

-- A whirlwind stands on his place; he falls down it, opens his wings at 30, and is on the ground at 52.
sound(2, WIND)
show { 5002100, 0, 84 }
sound(30, RUSH)
lamp(2, { 0.0, 26.0, 10.0 }, 28, 36, 3, 18, 16.0, 70.0)
sound(52, LAND)
sound(76, CHIME)
all[#all + 1] = scene_of(system(0))

-- The edge of his fan, across the one beside him, or a critical one, or from where he stands.
for _, action_of in ipairs { 0x04, 0x05, 0x08 } do
  sound(20, RUSH)
  show { 5002101, 18, 44 }
  blow(26)
  sound(27, LAND)
  all[#all + 1] = scene_of(action(action_of))
end

-- Gale Fan: three sweeps, at 38, 56 and 74, each with its wind over the party; the last one stands up as a
-- whirlwind, and they all feel it at 90.
film { 5002150, 0, 54 }
film { 5002151, 54, 124 }
dusk(10, 96)
show { 5002102, 30, 122 }
sound(38, WIND)
sound(56, WIND)
sound(74, RUSH)
sound(83, WIND)
sound(90, LAND)
lamp(2, { 0.0, 14.0, 74.0 }, 82, 100, 6, 16, 26.0, 110.0)
add(allhit { control = ABORT, start = 90, rate = 0.0 })
all[#all + 1] = scene_of(enemy_move(329))

-- Crow Call: he blows his conch from 34, and at 52 a crow comes down. From then on it is the one he acts on, so the
-- second camera, in that one's space, is before it wherever it lands. Its own entrance (mg3050_std.lua) brings its
-- light and its sound.
film { 5002152, 0, 56 }
film({ 5002159, 56, 112 }, 3)
show { 5002103, 30, 100 }
sound(36, WAKE)
sound(54, WAKE)
add(call_chara { control = ABORT, ready = 52 })
all[#all + 1] = scene_of(enemy_move(330))

-- Wind Scythe: he turns once about himself, the blade leaves the fan at 34, and is through the one he means at 45
-- (that one's own scene).
local CUT, STAR = 630, 631
film { 5002153, 0, 34 }
film { 5002154, 34, 80 }
show { 5002104, 18, 58 }
sound(20, WIND)
sound(34, RUSH)
on_target(44, CUT)
blow(46)
all[#all + 1] = scene_of(enemy_move(331))

show { 5002105, 0, 26 }
sound(1, LAND)
lamp(3, { 0.0, 12.0, 8.0 }, 0, 8, 1, 14, 14.0, 56.0)
all[#all + 1] = scene_of(enemy_move(CUT))

-- Falling Star: he leaps at 18 and is gone at 32. The star falls from 35 on the one he means, in that one's space,
-- and strikes at 47; then he comes down where he stood, at 82.
film { 5002155, 0, 34 }
film({ 5002156, 34, 66 }, 3)
film { 5002157, 66, 116 }
dusk(14, 60)
show { 5002106, 16, 52 }
sound(19, RUSH)
sound(34, WIND)
on_target(34, STAR)
blow(48)
sound(82, LAND)
all[#all + 1] = scene_of(enemy_move(332))

show { 5002107, 0, 46 }
sound(12, LAND)
sound(14, AFTER)
lamp(3, { 0.0, 14.0, 8.0 }, 10, 20, 2, 18, 18.0, 80.0)
all[#all + 1] = scene_of(enemy_move(STAR))

-- The wind that held him lets him fall; he bows, and from 90 it comes for him and takes him as feathers. DAMAGE
-- SET's second number keeps the battle waiting until the last of it has gone; the rest is as with the twins
-- (mg3000_std.lua says why).
film { 5002158, 0, 172 }
sound(12, WAKE)
sound(48, LAND)
show { 5002108, 48, 162 }
sound(92, WIND)
sound(108, AFTER)
add(chara_fade { control = ABORT, fade_out_start = 104, fade_out_duration = 36, fade_in_start = 172, selector = 5 })
add(damage_set { control = ABORT, value = 0, value_12 = 158 })
all[#all + 1] = scene_of(action(0x0E))

return effects(all)
