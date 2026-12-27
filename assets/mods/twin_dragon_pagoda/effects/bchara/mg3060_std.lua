-- Shirasagi's scenes: the light, the sound and the moment of the blow of each of her actions. The disc has no
-- such file: this makes it. The motions are in files/bchara/mg306.mld (mg306_std.lua says which action plays
-- which), the pieces of light and the cameras in files/beff/f050001b2.mlk; frames are the motion's, 30 a
-- second. tools/mods/twin_dragon_pagoda/build_guardians.py makes both files and compares these rows with them.

local ABORT = control.abortable

-- 0x00800000 alone: the effect drawer, in her own space, her pieces of light as their files say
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
-- A shot of a camera of its own: { the camera, its first frame, its last }. mode 0 is her own space, 3 that of
-- the one she acts on.
local function film(shot, mode)
  add(motion_camera { control = ABORT, model = shot[1], flags = 0x08000000, start = shot[2], finish = shot[3],
      mode = mode or 0 })
end
local function lamp(slot, at, start, finish, rise, fall, near, far, tint)
  add(point_light { control = ABORT, type = 0, start = start, finish = finish, first_duration = rise,
      second_duration = fall, source = at, resource_index = slot, target = tint or { 1.9, 2.2, 3.2 },
      base_first = near, base_second = far })
end
-- The stage goes dark round her, and light again.
local function dusk(start, finish)
  add(stage_light { control = ABORT, start = start, finish = finish, first_duration = 16, second_duration = 24,
      first_source = { 0.38, 0.38, 0.62 }, second_source = { 0.46, 0.46, 0.76 } })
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
-- A scene of this file, by its number less 300, on the one she acts on.
local function on_target(frame, number)
  add(call_effect { control = ABORT, first = frame, second = 0x1D, first_14 = number - 300, selector = 3,
      flags = 0x20000000 })
end

local all = {}

-- Moonlight stands on her place; she glides down through it, brakes at 34, and is on the ground at 60.
sound(2, CHIME)
show { 5002300, 0, 96 }
sound(30, WIND)
lamp(2, { 0.0, 34.0, 12.0 }, 20, 62, 16, 26, 18.0, 80.0)
sound(60, LAND)
sound(84, CHIME)
all[#all + 1] = scene_of(system(0))

-- Her beak, at the one beside her, or a critical one, or from where she stands.
for _, action_of in ipairs { 0x04, 0x05, 0x08 } do
  sound(21, RUSH)
  show { 5002301, 18, 42 }
  blow(25)
  sound(26, LAND)
  all[#all + 1] = scene_of(action(action_of))
end

-- Lullaby: she sings from 30. From 54 the camera is with the one she sings to, in that one's space, where a small
-- moon rises over the head (that one's own scene); sleep comes at 84.
local DROWSE, ICE = 640, 641
film { 5002350, 0, 54 }
film({ 5002351, 54, 114 }, 3)
dusk(14, 96)
show { 5002302, 26, 106 }
sound(30, CHIME)
sound(48, CHIME)
sound(66, CHIME)
on_target(46, DROWSE)
blow(84)
all[#all + 1] = scene_of(enemy_move(334))

show { 5002303, 0, 62 }
sound(4, WAKE)
lamp(3, { 0.0, 24.0, 8.0 }, 4, 48, 10, 14, 12.0, 54.0)
all[#all + 1] = scene_of(enemy_move(DROWSE))

-- Frost Wing: three beats of her wings, at 40, 60 and 80, each with its snow over the party; where the last one
-- comes down ice stands up, and they all feel it at 90.
film { 5002352, 0, 41 }
film { 5002353, 41, 126 }
dusk(10, 98)
show { 5002304, 34, 122 }
sound(40, WIND)
sound(60, WIND)
sound(80, RUSH)
sound(90, LAND)
sound(92, CHIME)
lamp(2, { 0.0, 14.0, 74.0 }, 84, 102, 6, 16, 26.0, 110.0)
add(allhit { control = ABORT, start = 90, rate = 0.0 })
all[#all + 1] = scene_of(enemy_move(335))

-- Frozen Dream: she closes her wings before her as a roof at 24. From 32 ice closes round the sleeper, in that
-- one's space; her beak strikes at 66, and it breaks.
film { 5002354, 0, 36 }
film({ 5002355, 36, 58 }, 3)
film { 5002356, 58, 67 }
film({ 5002357, 67, 114 }, 3)
dusk(6, 70)
show { 5002305, 14, 82 }
sound(16, WAKE)
on_target(32, ICE)
sound(61, RUSH)
blow(67)
all[#all + 1] = scene_of(enemy_move(336))

show { 5002306, 0, 66 }
sound(2, CHIME)
sound(34, LAND)
sound(36, AFTER)
lamp(3, { 0.0, 14.0, 8.0 }, 28, 44, 3, 18, 18.0, 80.0)
all[#all + 1] = scene_of(enemy_move(ICE))

-- Moon Feather: she draws one of her three at 30 and lifts it at 46; it goes up as a moon, and its light heals
-- her at 80.
film { 5002358, 0, 114 }
dusk(16, 88)
show { 5002307, 24, 108 }
sound(30, WAKE)
sound(48, CHIME)
sound(62, WIND)
lamp(2, { 0.0, 48.0, 14.0 }, 54, 90, 10, 20, 20.0, 90.0, { 2.6, 2.5, 2.4 })
blow(80)
all[#all + 1] = scene_of(enemy_move(337))

-- She cries out, sinks, and lies down to sleep with her beak under her wing; snow falls on her, and from 100 she
-- goes up as feathers. DAMAGE SET's second number keeps the battle waiting until the last of it has gone; the rest
-- is as with the twins (mg3000_std.lua says why).
film { 5002359, 0, 170 }
sound(10, WAKE)
show { 5002308, 40, 156 }
sound(70, LAND)
sound(84, CHIME)
sound(106, WIND)
add(chara_fade { control = ABORT, fade_out_start = 104, fade_out_duration = 34, fade_in_start = 170, selector = 5 })
add(damage_set { control = ABORT, value = 0, value_12 = 156 })
all[#all + 1] = scene_of(action(0x0E))

return effects(all)
