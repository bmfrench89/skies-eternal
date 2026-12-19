-- Made-up enemies for the tests; not converted from any disc.
local phases = require("lib.phases")

enemy {
  source = { id = 1, program = 0x1111 },
  ai = function(self, battle, party, enemies)
    if battle.round_is(1) then return move(moves.rock_toss, target.random_party()) end
    if phases.angry(self) then return magic(spells.sacri, target.enemy_least_hp()) end
    if chance(51) then return attack(target.party_least_hp()) end
    return guard()
  end,
}

enemy {
  source = { id = 2, program = 0x2222 },
  ai = function(self, battle, party, enemies)
    return 42
  end,
}

enemy {
  source = { id = 3, program = 0x3333 },
  ai = function(self, battle, party, enemies)
    return stuck()
  end,
}

enemy {
  source = { id = 4, program = 0x4444 },
  ai = function(self, battle, party, enemies)
    -- Through a variable: written as a plain 1/3 it is refused when the file loads.
    local third = 1/3
    if self.hp_at_most(third) then return guard() end
    return guard()
  end,
}
