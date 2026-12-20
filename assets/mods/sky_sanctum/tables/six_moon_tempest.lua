-- Six-Moon Tempest, Vyse's new S-move: the Legend's Trial's first-win prize
-- (events/me360d.lua, party_learn). Record 26 of super_moves is magic id 62, one of the two
-- the port adds past the disc's table for mods (docs/modding/tables.md, "extra records").
-- Its learning record (super_move_learning 26) is left as it is, member -1: no Moonberry total
-- teaches it, only the prize.
--
-- Every enemy, as Rain of Swords. SP 28, one step past Vyse's attacking S-moves (7, 14, 21);
-- power 45, three times Rain of Swords' 15 on every enemy, short of Pirates' Wrath's 75 on one
-- (docs/new-moves.md, part 4).
return {
super_moves = {
  [26] = {
    name = "Six-Moon Tempest", -- 16 bytes, the field's whole width (the next field is 0)
    element = element.none,
    value_12 = 201, -- sorts after Cutlass Fury (200) in the battle list
    usable = usable.battle,
    effect = 0,
    target = 4, -- every enemy
    user = user.vyse,
    kind = 1, -- an attacking S-move
    sp = 28,
    power = 45,
    status = status.poison,
    status_chance = 0, -- no status: the field needs a name, the chance makes it nothing
    description = "Six moons fall as one silver tempest on\x0Aevery enemy.                                   SP 28",
  },
},
}
