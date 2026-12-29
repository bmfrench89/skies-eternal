-- Mother Hush's scenes: the light, the sound and the moment of the blow of each of her actions. The disc has no
-- such file: this makes it. The motions are in files/bchara/mg316.mld (mg316_std.lua says which action plays which),
-- the pieces of light and the cameras in files/beff/f050001bc.mlk; frames are the motion's, 30 a second.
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
-- A light of the battle's own, silver and a flash bright, or as much of that as `part` says: what lasts would bleach
-- her.
local function lamp(slot, at, start, finish, rise, fall, near, far, part)
  part = part or 1.0
  add(point_light { control = ABORT, type = 0, start = start, finish = finish, first_duration = rise,
      second_duration = fall, source = at, resource_index = slot,
      target = { 1.8 * part, 2.2 * part, 3.0 * part }, base_first = near, base_second = far })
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

-- A bank of fog with her lantern in it; she is there at 24, drifts forward out of it until 64, opens her veil at 76
-- and lays her finger on her lips at 100.
show { 5003300, 0, 112 }
sound(3, WIND)
sound(24, WAKE)
sound(100, CHIME)
lamp(1, { 0.0, 12.0, -6.0 }, 4, 70, 14, 20, 10.0, 46.0, 0.25)
all[#all + 1] = scene_of(system(0))

-- Three stars: they leave her astrolabe at 30, 39 and 48 and drop on the one she means from 42 on (that one's own
-- scene, 675).
local PRICKS, HUSHED = 675, 676
for _, action_of in ipairs { 0x04, 0x05, 0x08 } do
  show { 5003301, 28, 66 }
  sound(30, CHIME)
  sound(39, CHIME)
  sound(48, CHIME)
  on_target(42, PRICKS)
  blow(62)
  all[#all + 1] = scene_of(action(action_of))
end

show { 5003302, 0, 34 }
sound(1, LAND)
sound(10, LAND)
sound(19, LAND)
lamp(3, { 0.0, 10.0, 8.0 }, 0, 24, 1, 6, 12.0, 50.0, 0.7)
all[#all + 1] = scene_of(enemy_move(PRICKS))

-- Not a Word: she leans in until 36, everything stops, and at 46 the ring stands round that one's head (that one's
-- own scene, 676), where the second camera is; it snaps shut at 68.
film { 5003350, 0, 48 }
film({ 5003351, 48, 95 }, 3)
dusk(8, 74)
show { 5003303, 28, 74 }
sound(34, WAKE)
on_target(46, HUSHED)
blow(72)
all[#all + 1] = scene_of(enemy_move(363))

show { 5003304, 0, 40 }
sound(2, WIND)
sound(22, CHIME)
sound(23, LAND)
lamp(3, { 0.0, 14.0, 6.0 }, 22, 34, 1, 12, 8.0, 40.0)
all[#all + 1] = scene_of(enemy_move(HUSHED))

-- Quiet Mending: her hands fold on the staff at 16, the rings spin, and moonlight runs down her veil.
show { 5003305, 10, 80 }
sound(14, WAKE)
sound(32, CHIME)
sound(56, AFTER)
lamp(1, { 0.0, 16.0, 10.0 }, 14, 66, 14, 16, 8.0, 40.0, 0.3)
all[#all + 1] = scene_of(enemy_move(364))

-- Dead Reckoning: the staff goes up at 34, the chart is over the party from 24, its stars light from 40 on, and its
-- beams fall at 80.
film { 5003352, 0, 40 }
film { 5003353, 40, 112 }
dusk(6, 96)
show { 5003306, 18, 110 }
sound(12, WIND)
sound(34, WAKE)
sound(42, CHIME)
sound(54, CHIME)
sound(66, CHIME)
sound(80, RUSH)
sound(84, LAND)
sound(90, AFTER)
lamp(1, { 0.0, 20.0, 10.0 }, 28, 76, 8, 14, 10.0, 46.0, 0.3)
lamp(2, { 0.0, 30.0, 76.0 }, 40, 78, 16, 6, 24.0, 110.0, 0.3)
lamp(3, { 0.0, 12.0, 76.0 }, 80, 98, 2, 16, 26.0, 120.0)
add(allhit { control = ABORT, start = 84, rate = 0.0 })
all[#all + 1] = scene_of(enemy_move(365))

-- The needle stops at 14, she takes her finger from her lips, would speak, smiles, and from 90 sinks into her dress;
-- the empty veil goes down last, and what is left goes as silver motes and embers from 118. DAMAGE SET's second
-- number keeps the battle waiting until the last of it has gone; the rest is as with the pagoda's twins (its
-- mg3000_std.lua says why).
film { 5003354, 0, 175 }
sound(14, CHIME)
sound(44, WAKE)
sound(92, WIND)
sound(136, AFTER)
show { 5003307, 12, 158 }
add(chara_fade { control = ABORT, fade_out_start = 126, fade_out_duration = 30, fade_in_start = 175, selector = 5 })
add(damage_set { control = ABORT, value = 0, value_12 = 162 })
all[#all + 1] = scene_of(action(0x0E))

return effects(all)
