-- High Ansa's scenes: the light, the sound and the moment of the blow of each of her actions. The disc has no such
-- file: this makes it. The motions are in files/bchara/mg312.mld (mg312_std.lua says which action plays which), the
-- pieces of light and the cameras in files/beff/f050001b8.mlk; frames are the motion's, 30 a second.
-- tools/mods/crewless_ship/build_crew.py makes both files and compares these rows with them.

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
-- A light of the battle's own, a flash bright in a colour, or as much of that as `part` says: what lasts would bleach
-- her.
local SKY, SUN = { 1.0, 1.7, 3.0 }, { 3.0, 2.3, 1.0 }
local function lamp(slot, colour, at, start, finish, rise, fall, near, far, part)
  part = part or 1.0
  add(point_light { control = ABORT, type = 0, start = start, finish = finish, first_duration = rise,
      second_duration = fall, source = at, resource_index = slot,
      target = { colour[1] * part, colour[2] * part, colour[3] * part }, base_first = near, base_second = far })
end
-- The stage goes dark round her, and light again.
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
-- A scene of this file, by its number less 300, on the one she acts on.
local function on_target(frame, number)
  add(call_effect { control = ABORT, first = frame, second = 0x1D, first_14 = number - 300, selector = 3,
      flags = 0x20000000 })
end

local all = {}

-- She slides down a rope, is on her toes at 22, snaps the spyglass out at 50 and looks the party over until 90.
show { 5002900, 18, 98 }
sound(3, WIND)
sound(22, LAND)
sound(50, CHIME)
sound(76, WAKE)
all[#all + 1] = scene_of(system(0))

-- Three feathers: they leave her fingers at 30, 39 and 48, and cut the one she means from 37 on (that one's own
-- scene, 664).
local CUTS, BURNT = 664, 665
for _, action_of in ipairs { 0x04, 0x05, 0x08 } do
  show { 5002901, 28, 66 }
  sound(30, RUSH)
  sound(39, RUSH)
  sound(48, RUSH)
  on_target(37, CUTS)
  blow(56)
  all[#all + 1] = scene_of(action(action_of))
end

show { 5002902, 0, 40 }
sound(1, LAND)
sound(10, LAND)
sound(19, LAND)
lamp(3, SKY, { 0.0, 10.0, 8.0 }, 0, 24, 1, 6, 14.0, 56.0, 0.7)
all[#all + 1] = scene_of(enemy_move(CUTS))

-- Eight Bells: she rings at 28, 36, 44 and 52, whistles at 76, throws her arm up at 90, and a crow comes. From then
-- on it is the one she acts on, so the second camera, in that one's space, is before it wherever it lands. Its own
-- entrance brings its light and its sound.
film { 5002950, 0, 92 }
film({ 5002951, 92, 128 }, 3)
dusk(10, 84)
show { 5002903, 24, 128 }
sound(28, CHIME)
sound(36, CHIME)
sound(44, CHIME)
sound(52, CHIME)
sound(76, RUSH)
sound(90, WIND)
for _, at in ipairs { 28, 36, 44, 52 } do
  lamp(1, SKY, { 4.0, 20.0, 8.0 }, at - 1, at + 2, 1, 5, 10.0, 44.0, 0.4)
end
add(call_chara { control = ABORT, ready = 88 })
all[#all + 1] = scene_of(enemy_move(354))

-- Sunglint: the spyglass to her eye, then to the sun, which flashes in it at 50; the beam goes at 58 and falls on the
-- one she means (that one's own scene, 665).
film { 5002952, 0, 56 }
film { 5002953, 56, 92 }
dusk(2, 68)
show { 5002904, 14, 82 }
sound(24, WAKE)
sound(50, CHIME)
sound(58, RUSH)
lamp(1, SUN, { -3.0, 20.0, 9.0 }, 48, 56, 2, 12, 10.0, 44.0, 0.8)
on_target(59, BURNT)
blow(68)
all[#all + 1] = scene_of(enemy_move(355))

show { 5002905, 0, 34 }
sound(3, LAND)
sound(9, AFTER)
lamp(3, SUN, { 0.0, 10.0, 8.0 }, 3, 20, 2, 12, 12.0, 60.0)
all[#all + 1] = scene_of(enemy_move(BURNT))

-- The feather leaves her cap at 16, she looks up after a bird, is on her knees at 70, and what is left of her goes as
-- embers and dark feathers from 100. DAMAGE SET's second number keeps the battle waiting until the last of it has
-- gone; the rest is as with the pagoda's twins (its mg3000_std.lua says why).
film { 5002954, 0, 170 }
sound(10, WIND)
sound(34, WAKE)
sound(70, LAND)
sound(98, AFTER)
show { 5002906, 12, 154 }
add(chara_fade { control = ABORT, fade_out_start = 104, fade_out_duration = 34, fade_in_start = 170, selector = 5 })
add(damage_set { control = ABORT, value = 0, value_12 = 156 })
all[#all + 1] = scene_of(action(0x0E))

return effects(all)
