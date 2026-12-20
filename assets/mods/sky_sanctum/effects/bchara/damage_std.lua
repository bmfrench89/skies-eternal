-- Six-Moon Tempest's hit side (magic id 62): what each enemy ALLHIT reaches plays, from our
-- own pieces. The disc has a leftover hit scene keyed (0x18, 62) that nothing plays; a move 62
-- would play it, so this replaces it. Commands of a hit scene carry slot = 2 (as the disc's do:
-- battle_command_params_apply_to_actor takes only slot 2 for a target in its hit action), and
-- position relative to the struck enemy (mode 0 of putmodel_minus, flags 0x20800000).
-- Nothing of the disc's scenes is in this file.

local ABORT = control.abortable
local HIT = 0x20800000 -- relative to the struck enemy, additive, as the move's own pieces
local FLASH_RING, SPARKLE, HALO_SILVER = 5000240, 5000220, 5000115

local commands = {}
local function add(command) commands[#commands + 1] = command end

-- the enemy goes silver-white and back over 40 frames
add(chara_color { slot = 2, control = ABORT, red = 230, green = 235, blue = 255, limit = 0.9,
    rate_in = 0.05, rate_out = -0.05, in_start = 0, in_end = 20, out_start = 20, out_end = 40 })
-- a ground ring spreads under it
add(putmodel_minus { slot = 2, control = ABORT, model = FLASH_RING, flags = HIT, start = 0, finish = 6,
    active = 0, fade_in = 1, fade_out = 10, base = { 0.0, 0.3, 0.0 }, initial_vector = { 0.5, 0.5, 0.5 },
    vector_delta = { 0.15, 0.15, 0.15 }, vector_start = 0, vector_count = 10 })
-- a silver halo flashes at its chest and swells
add(putmodel_minus { slot = 2, control = ABORT, model = HALO_SILVER, flags = HIT, start = 0, finish = 4,
    active = 0, fade_in = 1, fade_out = 12, base = { 0.0, 10.0, 0.0 }, initial_vector = { 0.6, 0.6, 0.6 },
    vector_delta = { 0.1, 0.1, 0.1 }, vector_start = 0, vector_count = 10 })
-- six sparkles fly out round it
for s = 0, 5 do
  local angle = math.rad(60 * s)
  add(putmodel_minus { slot = 2, control = ABORT, model = SPARKLE, flags = HIT, start = 0, finish = 8,
      active = 0, fade_in = 1, fade_out = 8, base = { 0.0, 10.0, 0.0 }, initial_vector = { 1.0, 1.0, 1.0 },
      velocity = { 1.4 * math.cos(angle), 0.6, 1.4 * math.sin(angle) } })
end
-- a short silver light on it (light 3: the move's own scene is done with it by then)
add(point_light { slot = 2, control = ABORT, type = 0, start = 0, finish = 4, first_duration = 2,
    second_duration = 12, source = { 0.0, 10.0, 0.0 }, resource_index = 3, target = { 2.2, 2.4, 3.0 },
    base_first = 10.0, base_second = 45.0 })

return effects {
  patch = files.bchara.damage_std,
  scene(move(62))(commands),
}
