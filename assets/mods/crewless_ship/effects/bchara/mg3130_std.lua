-- The ship's crow's scenes: the light, the sound and the moment of the blow of each of its actions. The disc has no
-- such file: this makes it. The motions are in files/bchara/mg313.mld (mg313_std.lua says which action plays
-- which), the pieces of light and its camera in files/beff/f050001b9.mlk; frames are the motion's, 30 a second.
-- tools/mods/crewless_ship/build_crew.py makes both files and compares these rows with them.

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
-- A shot of a camera of its own: { the camera, its first frame, its last }. It is in the crow's own space.
local function film(shot)
  add(motion_camera { control = ABORT, model = shot[1], flags = 0x08000000, start = shot[2], finish = shot[3],
      mode = 0 })
end
local function lamp(slot, at, start, finish, rise, fall, near, far)
  add(point_light { control = ABORT, type = 0, start = start, finish = finish, first_duration = rise,
      second_duration = fall, source = at, resource_index = slot, target = { 0.6, 0.9, 1.8 }, base_first = near,
      base_second = far })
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
-- A scene of this file, by its number less 300, on the one it acts on.
local function on_target(frame, number)
  add(call_effect { control = ABORT, first = frame, second = 0x1D, first_14 = number - 300, selector = 3,
      flags = 0x20000000 })
end

local all = {}

-- It dives out of the sky, spreads its wings at 22, rings its bell and stays on the wing.
sound(2, RUSH)
show { 5003000, 10, 60 }
sound(24, WIND)
sound(34, CHIME)
all[#all + 1] = scene_of(system(0))

-- It rears, and its claws rake at 20; that one's own scene (666) cuts them.
local CUTS = 666
for _, action_of in ipairs { 0x04, 0x05, 0x08 } do
  show { 5003001, 14, 34 }
  sound(15, RUSH)
  on_target(19, CUTS)
  blow(23)
  all[#all + 1] = scene_of(action(action_of))
end

show { 5003002, 0, 40 }
sound(1, LAND)
sound(7, LAND)
lamp(3, { 0.0, 10.0, 8.0 }, 0, 12, 1, 6, 12.0, 48.0)
all[#all + 1] = scene_of(enemy_move(CUTS))

-- It is knocked out of the air, tumbles down in its own feathers by 32, and goes from 40 as she does. DAMAGE SET's
-- second number keeps the battle waiting until the last of it has gone (the pagoda's mg3000_std.lua says why).
film { 5003050, 0, 84 }
sound(5, RUSH)
sound(32, LAND)
sound(40, AFTER)
show { 5003003, 2, 76 }
add(chara_fade { control = ABORT, fade_out_start = 42, fade_out_duration = 18, fade_in_start = 84, selector = 5 })
add(damage_set { control = ABORT, value = 0, value_12 = 74 })
all[#all + 1] = scene_of(action(0x0E))

return effects(all)
