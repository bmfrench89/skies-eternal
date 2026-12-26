-- The Dragon Pearl, Aika's new S-move: what the pearl on the pagoda's roof teaches her once the
-- twins have fallen (events/me362z.lua, party_learn). Record 27 of super_moves is magic id 63,
-- the second of the two the port adds past the disc's table for mods (docs/modding/tables.md,
-- "extra records"); the first is the Six-Moon Tempest's.
-- Its learning record (super_move_learning 27) is left as it is, member -1: no Moonberry total
-- teaches it, only the altar.
--
-- Every enemy, for 28 SP as the Tempest. The power is not on the Tempest's scale: for Aika the
-- battle works out 2 x (Will + power) less the target's magic defence (battle_action_damage in
-- src/game/battle/command_actions.c), so 300 is a first value, to be tuned beside her own moves.
return {
super_moves = {
  [27] = {
    name = "Dragon Pearl", -- at most 16 bytes
    element = element.none,
    value_12 = 999, -- the battle list's order: after her own five
    usable = usable.battle,
    effect = 0,
    target = 4, -- every enemy
    user = user.aika,
    kind = 1, -- an attacking S-move
    sp = 28,
    power = 300,
    status = status.poison,
    status_chance = 0, -- no status: the field needs a name, the chance makes it nothing
    description = "Two dragons wind round the Dragon Pearl and\x0Astrike every enemy.                        SP 28",
  },
},
}
