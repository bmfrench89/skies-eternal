-- The Dragon Pearl's hit side (magic id 63): what each enemy ALLHIT reaches plays, from our own
-- piece. The disc has a leftover hit scene keyed (0x18, 63) that nothing plays; a move 63 would
-- play it, so this replaces it. Commands of a hit scene carry slot = 2 (as the disc's do:
-- battle_command_params_apply_to_actor takes only slot 2 for a target in its hit action), and
-- position relative to the struck enemy (mode 0). Nothing of the disc's scenes is in this file.

local ABORT = control.abortable

-- the pieces: model, first frame, last frame, frames of fade in, frames of fade out
local PIECES = {
  { 5001320, 0, 20, 0, 0 }, -- a gold and a silver claw cross on it, a ring runs out under it
}

local commands = {}
local function add(command) commands[#commands + 1] = command end

-- the enemy goes pearl-white and back over 40 frames (the colour the move's own scene gives Aika:
-- the battle has one tint colour at a time)
add(chara_color { slot = 2, control = ABORT, red = 250, green = 240, blue = 225, limit = 0.9,
    rate_in = 0.05, rate_out = -0.05, in_start = 0, in_end = 20, out_start = 20, out_end = 40 })
-- each piece moves by the motion in its file, a row a frame (phase_step 1)
for _, p in ipairs(PIECES) do
  add(putmodel_minus { slot = 2, control = ABORT, model = p[1], flags = 0x00800000, start = p[2], finish = p[3],
      active = p[2], fade_in = p[4], fade_out = p[5], initial_vector = { 1.0, 1.0, 1.0 }, phase_step = 1.0 })
end
-- a short light on it (light 3: the move's own scene is done with it by then)
add(point_light { slot = 2, control = ABORT, type = 0, start = 0, finish = 4, first_duration = 2,
    second_duration = 12, source = { 0.0, 10.0, 0.0 }, resource_index = 3, target = { 3.0, 2.7, 2.2 },
    base_first = 10.0, base_second = 45.0 })

-- Ginryu's Moonlit Balm (enemy move 313) on the one it heals: moonlight that draws in on it and rises
-- round it (files/beff/f050001ad.mlk, tools/mods/twin_dragon_pagoda/twin_lights.py).
local balm = {
  putmodel_minus { slot = 2, control = ABORT, model = 5001805, flags = 0x00800000, start = 0, finish = 60, active = 0,
      initial_vector = { 1.0, 1.0, 1.0 }, phase_step = 1.0 },
  point_light { slot = 2, control = ABORT, type = 0, start = 4, finish = 40, first_duration = 14,
      second_duration = 16, source = { 0.0, 14.0, 12.0 }, resource_index = 3, target = { 1.6, 2.1, 3.0 },
      base_first = 12.0, base_second = 60.0 },
  se_request { slot = 2, control = 0x8000, start = 4, channel = 7, sound = 81 },
}

return effects {
  patch = files.bchara.damage_std,
  scene(move(63))(commands),
  scene(enemy_move(313))(balm),
}
