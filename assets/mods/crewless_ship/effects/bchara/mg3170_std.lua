-- Captain Blackwick's scenes: the light, the sound and the moment of the blow of each of his actions. The disc has no
-- such file: this makes it. The motions are in files/bchara/mg317.mld (mg317_std.lua says which action plays which),
-- the pieces of light and the cameras in files/beff/f050001bd.mlk; frames are the motion's, 30 a second.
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
-- A light of the battle's own, a flash bright in a colour, or as much of that as `part` says: what lasts would bleach
-- him.
local function lamp(slot, colour, at, start, finish, rise, fall, near, far, part)
  part = part or 1.0
  add(point_light { control = ABORT, type = 0, start = start, finish = finish, first_duration = rise,
      second_duration = fall, source = at, resource_index = slot,
      target = { colour[1] * part, colour[2] * part, colour[3] * part }, base_first = near, base_second = far })
end
-- The stage goes dark round him, and light again.
local function dusk(start, finish)
  add(stage_light { control = ABORT, start = start, finish = finish, first_duration = 16, second_duration = 24,
      first_source = { 0.34, 0.38, 0.46 }, second_source = { 0.44, 0.48, 0.6 } })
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
-- A part of his model is shown at a frame, or hidden with a number below nothing (in the scene of an added move
-- only).
local SHOWS = 0x00040000
local function part(frame, number)
  add(set_command { control = ABORT, options = SHOWS, countdown = frame, value = number })
end
-- A scene of this file, by its number less 300, on the one he acts on.
local function on_target(frame, number)
  add(call_effect { control = ABORT, first = frame, second = 0x1D, first_14 = number - 300, selector = 3,
      flags = 0x20000000 })
end

-- The parts of his model that are the burning blade and the lit lantern, red to silver (build_crew.py).
local FIRST_BLADE, FIRST_LAMP = 83, 89
-- The six colours as the battle's lights take them, the pieces of light of each, and the scene of its blow.
local COLOURS = {
  { 3.0, 0.7, 0.5 }, { 0.7, 3.0, 0.9 }, { 0.6, 1.3, 3.0 }, { 2.0, 0.7, 3.0 }, { 3.0, 2.3, 0.5 }, { 2.0, 2.3, 2.7 },
}
local KINDLE = {
  { 5003403, 8, 86 }, { 5003404, 8, 86 }, { 5003405, 8, 86 }, { 5003406, 8, 86 }, { 5003407, 8, 86 },
  { 5003408, 8, 86 },
}
local DROP = {
  { 5003409, 0, 32 }, { 5003410, 0, 32 }, { 5003411, 0, 32 }, { 5003412, 0, 32 }, { 5003413, 0, 32 },
  { 5003414, 0, 32 },
}
local SLASH, BLADES = 680, 681
local PALE, GREEN = { 1.7, 2.3, 2.7 }, { 1.0, 2.6, 1.7 }

local all = {}

-- Fog. Two amber eyes light in it at 22, he is there at 44, raises the lantern and his head, and draws at 90.
show { 5003400, 0, 110 }
sound(2, WIND)
sound(22, CHIME)
sound(44, AFTER)
sound(52, WAKE)
sound(89, RUSH)
lamp(2, PALE, { 0.0, 14.0, 12.0 }, 88, 96, 2, 14, 16.0, 70.0, 0.7)
all[#all + 1] = scene_of(system(0))

-- One slow cut: the crescent leaves the blade at 38 and meets the one he means at 46 (that one's own scene, 680).
for _, action_of in ipairs { 0x04, 0x05, 0x08 } do
  show { 5003401, 26, 58 }
  sound(34, RUSH)
  lamp(2, PALE, { 0.0, 16.0, 14.0 }, 36, 42, 2, 10, 14.0, 60.0, 0.7)
  on_target(46, SLASH)
  blow(48)
  all[#all + 1] = scene_of(action(action_of))
end

show { 5003402, 0, 24 }
sound(1, LAND)
lamp(3, PALE, { 0.0, 10.0, 8.0 }, 1, 8, 2, 12, 14.0, 56.0)
all[#all + 1] = scene_of(enemy_move(SLASH))

-- Lantern Blade: he draws the sword along the lantern, it takes its colour at 26, he lifts it, and brings it down at
-- 66; a tall blade of that colour falls on the one he means from 60 (that one's own scenes, 681 to 686).
for i, colour in ipairs(COLOURS) do
  film { 5003450, 0, 58 }
  film({ 5003451, 58, 100 }, 3)
  dusk(4, 76)
  show(KINDLE[i])
  for k = 0, 5 do
    if k ~= i - 1 then
      part(2, -(FIRST_BLADE + k))
      part(2, -(FIRST_LAMP + k))
    end
  end
  part(26, FIRST_LAMP + i - 1)
  part(27, FIRST_BLADE + i - 1)
  sound(14, WIND)
  sound(26, CHIME)
  sound(50, WAKE)
  sound(64, RUSH)
  lamp(1, colour, { 4.0, 15.0, 10.0 }, 26, 54, 4, 14, 10.0, 44.0, 0.35)
  on_target(60, BLADES + i - 1)
  blow(70)
  all[#all + 1] = scene_of(enemy_move(365 + i))
end

for i, colour in ipairs(COLOURS) do
  show(DROP[i])
  sound(2, RUSH)
  sound(9, LAND)
  lamp(3, colour, { 0.0, 12.0, 8.0 }, 8, 16, 2, 16, 16.0, 66.0)
  all[#all + 1] = scene_of(enemy_move(BLADES + i - 1))
end

-- All Hands: he calls with his head back from 14, and strikes the deck with the sword's point at 50 and 64.
film { 5003452, 0, 104 }
dusk(6, 84)
show { 5003415, 10, 100 }
sound(14, WIND)
sound(20, WAKE)
sound(50, LAND)
sound(64, LAND)
lamp(2, GREEN, { 0.0, 3.0, 14.0 }, 49, 54, 1, 10, 12.0, 60.0, 0.8)
lamp(1, GREEN, { 0.0, 3.0, 14.0 }, 63, 68, 1, 12, 12.0, 60.0, 0.8)
add(call_chara { control = ABORT, ready = 72 })
all[#all + 1] = scene_of(enemy_move(372))

-- The Light Dims: he lifts the lantern before his face, and all the light runs into it.
film { 5003453, 0, 84 }
dusk(6, 70)
show { 5003416, 6, 82 }
sound(8, WIND)
sound(30, CHIME)
sound(50, CHIME)
lamp(1, PALE, { 4.0, 19.0, 10.0 }, 30, 70, 20, 12, 6.0, 26.0, 0.4)
all[#all + 1] = scene_of(enemy_move(373))

-- Last Light: six colours run into the lantern, which goes through them in turn; he throws it up, it bursts at 50,
-- six beams turn round once, join to one at 90, and it breaks over the party at 96.
film { 5003454, 0, 62 }
film { 5003455, 62, 140 }
dusk(2, 126)
show { 5003417, 2, 70 }
show { 5003418, 48, 128 }
show { 5003419, 90, 138 }
for k = 0, 5 do
  part(16 + 5 * k, FIRST_LAMP + k)
  part(21 + 5 * k, -(FIRST_LAMP + k))
end
sound(4, WIND)
sound(18, CHIME)
sound(30, CHIME)
sound(48, WAKE)
sound(50, LAND)
sound(88, RUSH)
sound(96, LAND)
sound(108, AFTER)
lamp(1, PALE, { 4.0, 24.0, 8.0 }, 48, 86, 3, 14, 20.0, 90.0, 0.6)
lamp(2, { 2.7, 2.6, 2.5 }, { 0.0, 16.0, 74.0 }, 94, 112, 3, 22, 30.0, 130.0)
add(allhit { control = ABORT, start = 98, rate = 0.0 })
all[#all + 1] = scene_of(enemy_move(374))

-- His end: the sword's point sinks, he looks at the lantern, lets the sword go through the deck, takes off his hat
-- and goes out from below from 114. DAMAGE SET's second number keeps the battle waiting until the last of it has
-- gone; the rest is as with the pagoda's twins (its mg3000_std.lua says why).
film { 5003456, 0, 172 }
sound(10, WIND)
sound(44, CHIME)
sound(82, AFTER)
sound(112, WIND)
sound(140, CHIME)
show { 5003420, 36, 172 }
add(chara_fade { control = ABORT, fade_out_start = 130, fade_out_duration = 34, fade_in_start = 172, selector = 5 })
add(damage_set { control = ABORT, value = 0, value_12 = 166 })
all[#all + 1] = scene_of(action(0x0E))

return effects(all)
