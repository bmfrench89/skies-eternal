-- Maeson 1.51, as a Lua patch mod. Written by tools/mods/disc_mod.py from the mod's own
-- files: only the values the mod changes, named by file and number.

patch.enemy(files.battle.ebinit000, 128, {
  stats = {
    exp = 40,
    hp = 1765,
    elements = { [1] = 20, [2] = 20, [3] = 20, [4] = 20, [5] = 20, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 11 },
    stats = { [1] = 4, [2] = 23, [3] = 20, [5] = 25 },  -- power, will, vigor, quick
    derived = { [1] = 72, [3] = 40 },  -- attack, magic defense
  },
})

patch.enemy(files.battle.ebinit001, 129, {
  stats = {
    hp = 6571,
    elements = { [1] = 22, [2] = 18, [3] = 20, [4] = 20, [5] = 22, [6] = 18 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10 },
    stats = { [2] = 60, [3] = 50, [5] = 40 },  -- will, vigor, quick
    derived = { [1] = 155, [2] = 120, [3] = 60 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.ebinit002, 130, {
  stats = {
    hp = 12001,
    elements = { [1] = 18, [2] = 22, [3] = 18, [4] = 18, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [4] = 4, [5] = 6 },
    stats = { [2] = 60, [3] = 35, [5] = 41 },  -- will, vigor, quick
    derived = { [1] = 145, [2] = 120, [3] = 90, [4] = 70 },  -- attack, defense, magic defense, hit
  },
  ai = function(self, battle, party, enemies)
    local step9

    step9 = function()
      if chance(41) then return move(moves.poisonous_bile, target.self()) end
      return attack(target.random_party())
    end

    if battle.round_is(1) then
      if chance(51) then return move(moves.frost_breath_183, target.self()) end
      return attack(target.random_party())
    end
    if battle.round_is(2) then
      if self.used_move_this_round() then return step9() end
      if chance(51) then return move(moves.poisonous_bile, target.self()) end
      return step9()
    end
    if self.used_move_this_round() then
      if chance(21) then return move(moves.frost_breath_183, target.self()) end
      return attack(target.random_party())
    end
    if chance(51) then return move(moves.poisonous_bile, target.self()) end
    if chance(21) then return move(moves.frost_breath_183, target.self()) end
    return attack(target.random_party())
  end,
})

patch.enemy(files.battle.ebinit003, 131, {
  stats = {
    hp = 10009,
    elements = { [1] = 18, [2] = 20, [3] = 20, [4] = 22, [5] = 18, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 15, [3] = 0, [5] = 8, [9] = 13 },
    stats = { [2] = 55, [3] = 85, [5] = 55 },  -- will, vigor, quick
    derived = { [1] = 180, [2] = 165, [3] = 110 },  -- attack, defense, magic defense
  },
  ai = function(self, battle, party, enemies)
    local step9

    step9 = function()
      if self.used_move_this_round() then
        if chance(51) then return attack(target.random_party()) end
        return magic(spells.electres, target.random_party())
      end
      return move(moves.tackle, target.party_most_hp())
    end

    if self.is_last_enemy() then
      if self.used_move_this_round() then
        if chance(41) then return attack(target.random_party()) end
        if chance(41) then return move(moves.sonic_wave, target.random_party()) end
        if chance(61) then return magic(spells.electres, target.random_party()) end
        return guard()
      end
      if chance(51) then return move(moves.tackle, target.party_most_hp()) end
      return move(moves.sonic_wave, target.random_party())
    end
    if self.has_status(0x200) then
      if self.used_move_this_round() then
        if chance(51) then return attack(target.random_party()) end
        if chance(61) then return move(moves.sonic_wave, target.random_party()) end
        return guard()
      end
      if chance(21) then return attack(target.random_party()) end
      if chance(41) then return move(moves.sonic_wave, target.random_party()) end
      if chance(81) then return move(moves.tackle, target.party_most_hp()) end
      return guard()
    end
    if battle.round_is(1) then
      if chance(51) then return attack(target.random_party()) end
      return move(moves.sonic_wave, target.random_party())
    end
    if battle.round_is(2) then return step9() end
    if battle.round_is(3) then return step9() end
    if self.used_move_this_round() then
      if chance(51) then return attack(target.random_party()) end
      if chance(81) then return magic(spells.electres, target.random_party()) end
      return guard()
    end
    if chance(41) then return move(moves.sonic_wave, target.random_party()) end
    if chance(71) then return move(moves.tackle, target.party_most_hp()) end
    return attack(target.random_party())
  end,
})

patch.enemy(files.battle.ebinit004, 132, {
  stats = {
    elements = { [3] = 9, [5] = 10 },  -- purple, yellow
  },
  ai = function(self, battle, party, enemies)
    local step7

    step7 = function()
      if chance(51) then return attack(target.random_party()) end
      return move(moves.devolver, target.self())
    end

    if self.hp_at_most(1/2) then return magic(spells.sacrulen, target.self()) end
    if battle.round_is(1) then return step7() end
    if battle.round_is(2) then return step7() end
    if chance(51) then return attack(target.random_party()) end
    if chance(61) then return magic(spells.eternes, target.self()) end
    return magic(spells.electrum, target.random_party())
  end,
})

patch.enemy(files.battle.ebinit005, 133, {
  stats = {
    exp = 220,
    hp = 3800,
    elements = { [1] = 18, [2] = 20, [3] = 18, [4] = 22, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 11, [9] = 4 },
    stats = { [2] = 80, [3] = 55, [5] = 61 },  -- will, vigor, quick
    derived = { [1] = 170, [2] = 136 },  -- attack, defense
  },
})

patch.enemy(files.battle.ebinit006, 134, {
  stats = {
    hp = 14823,
    elements = { [1] = 18, [2] = 20, [3] = 22, [4] = 22, [5] = 20, [6] = 18 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 15, [4] = 0, [5] = 5, [9] = 4 },
    stats = { [2] = 120, [3] = 120, [5] = 83 },  -- will, vigor, quick
    derived = { [1] = 260, [2] = 168, [3] = 140 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.ebinit008, 136, {
  stats = {
    hp = 17066,
    elements = { [1] = 18, [2] = 20, [3] = 18, [4] = 23, [5] = 20, [6] = 23 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10, [3] = 0, [4] = 0, [5] = 7, [9] = 4 },
    stats = { [2] = 102, [3] = 146, [5] = 92 },  -- will, vigor, quick
    derived = { [1] = 318, [2] = 200, [3] = 188 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.ebinit009, 137, {
  stats = {
    exp = 3619,
    gold = 2250,
    hp = 13113,
    elements = { [1] = 18, [2] = 22, [3] = 18, [4] = 18, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [3] = 0, [4] = 0, [5] = 0 },
    stats = { [2] = 145, [3] = 125, [5] = 149 },  -- will, vigor, quick
    derived = { [1] = 320, [2] = 210, [3] = 200 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.ebinit010, 138, {
  stats = {
    hp = 16021,
    elements = { [1] = 18, [2] = 20, [3] = 22, [4] = 22, [5] = 20, [6] = 18 },  -- green, red, purple, blue, yellow, silver
    stats = { [2] = 120, [3] = 121, [5] = 110 },  -- will, vigor, quick
    derived = { [1] = 346, [2] = 305, [3] = 205 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.ebinit011, 139, {
  stats = {
    hp = 16021,
    elements = { [1] = 20, [2] = 22, [3] = 18, [4] = 18, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    stats = { [2] = 120, [3] = 121, [5] = 110 },  -- will, vigor, quick
    derived = { [1] = 346, [2] = 305, [3] = 205 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.ebinit012, 140, {
  stats = {
    elements = { [1] = 12, [5] = 12 },  -- green, yellow
    derived = { [1] = 802 },  -- attack
  },
})

patch.enemy(files.battle.ebinit013, 141, {
  stats = {
    hp = 16473,
    elements = { [1] = 18, [2] = 20, [3] = 22, [4] = 22, [5] = 20, [6] = 18 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 15, [3] = 0, [4] = 0, [5] = 0 },
    stats = { [2] = 150, [5] = 160 },  -- will, quick
    derived = { [1] = 520, [2] = 268, [3] = 188 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.ebinit014, 142, {
  stats = {
    rank = 16,
    hp = 16571,
    elements = { [1] = 18, [2] = 20, [3] = 22, [4] = 22, [5] = 20, [6] = 18 },  -- green, red, purple, blue, yellow, silver
    statuses = { [4] = 0, [5] = 0, [9] = 16 },
    stats = { [2] = 100, [3] = 135 },  -- will, vigor
    derived = { [1] = 400, [2] = 325, [3] = 166 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.ebinit016, 144, {
  stats = {
    exp = 20214,
    hp = 24865,
    elements = { [1] = 22, [2] = 18, [3] = 22, [4] = 20, [5] = 18, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 11, [3] = 0, [4] = 0, [5] = 5, [6] = 5, [9] = 4 },
    stats = { [2] = 464, [3] = 160 },  -- will, vigor
    derived = { [1] = 480, [2] = 408 },  -- attack, defense
  },
})

patch.enemy(files.battle.ebinit017, 145, {
  stats = {
    exp = 3626,
    hp = 14081,
    elements = { [1] = 22, [2] = 18, [3] = 22, [4] = 20, [5] = 18, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    statuses = { [3] = 0, [4] = 0, [5] = 5, [9] = 4 },
    stats = { [2] = 137, [3] = 150, [5] = 166 },  -- will, vigor, quick
    derived = { [1] = 355, [2] = 238, [3] = 238 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.ebinit018, 146, {
  stats = {
    exp = 3636,
    hp = 14081,
    elements = { [1] = 22, [2] = 18, [3] = 22, [4] = 20, [5] = 18, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    statuses = { [3] = 0, [4] = 0, [5] = 5, [9] = 4 },
    stats = { [2] = 137, [3] = 150, [5] = 166 },  -- will, vigor, quick
    derived = { [1] = 355, [2] = 238, [3] = 238 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.ebinit019, 147, {
  stats = {
    exp = 4112,
    hp = 14286,
    elements = { [1] = 22, [2] = 18, [3] = 22, [4] = 20, [5] = 18, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    statuses = { [3] = 0, [4] = 0, [9] = 4 },
    stats = { [2] = 350, [3] = 100, [5] = 146 },  -- will, vigor, quick
    derived = { [2] = 284, [3] = 366 },  -- defense, magic defense
    drops = { [1] = { count = 5 } },
  },
})

patch.enemy(files.battle.ebinit020, 148, {
  stats = {
    exp = 16427,
    hp = 22800,
    elements = { [1] = 20, [2] = 22, [3] = 18, [4] = 18, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 15, [3] = 0, [4] = 0 },
    stats = { [2] = 175, [3] = 207, [5] = 239 },  -- will, vigor, quick
    derived = { [1] = 510, [2] = 465, [3] = 315 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.ebinit021, 149, {
  stats = {
    hp = 40444,
    elements = { [1] = 18, [2] = 20, [3] = 22, [4] = 22, [5] = 20, [6] = 18 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 15, [3] = 0, [4] = 0, [5] = 0, [9] = 5 },
    stats = { [1] = 43, [2] = 222, [3] = 202, [5] = 222 },  -- power, will, vigor, quick
    derived = { [1] = 666, [3] = 312 },  -- attack, magic defense
    drops = { [1] = { item = items.silver_deck } },
  },
})

patch.enemy(files.battle.ebinit022, 150, {
  stats = {
    exp = 6544,
    gold = 2500,
    hp = 20193,
    elements = { [1] = 18, [2] = 20, [3] = 22, [4] = 22, [5] = 20, [6] = 18 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 15, [2] = 0, [3] = 0, [4] = 6, [5] = 6, [9] = 18 },
    stats = { [2] = 167, [3] = 250, [5] = 214 },  -- will, vigor, quick
    derived = { [1] = 604, [2] = 384 },  -- attack, defense
  },
})

patch.enemy(files.battle.ebinit023, 151, {
  stats = {
    exp = 34500,
    hp = 40000,
    elements = { [1] = 18, [2] = 20, [3] = 18, [4] = 22, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 15 },
    stats = { [1] = 45, [2] = 500, [3] = 205, [5] = 230 },  -- power, will, vigor, quick
    derived = { [1] = 750, [2] = 400, [3] = 240 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.ebinit024, 152, {
  stats = {
    elements = { [1] = 12, [5] = 12 },  -- green, yellow
    derived = { [1] = 800 },  -- attack
  },
  ai = function(self, battle, party, enemies)
    local step12, step14, step16

    step12 = function()
      if chance(61) then return move(moves.silver_eclipse_43, target.self()) end
      return attack(target.random_party())
    end

    step14 = function()
      if party.all_have_status(0x80000) then return step16() end
      if chance(31) then return magic(spells.drilnos, target.self()) end
      return step16()
    end

    step16 = function()
      if chance(41) then return move(moves.silver_eclipse_43, target.self()) end
      if chance(61) then return magic(spells.eternum, target.random_party()) end
      return attack(target.random_party())
    end

    if self.hp_at_most(1/2) then return magic(spells.sacrulen, target.self()) end
    if battle.round_is(1) then
      if chance(51) then return magic(spells.drilnos, target.self()) end
      return step12()
    end
    if battle.round_is(2) then
      if self.cast_other_magic(1) then return step12() end
      return magic(spells.drilnos, target.self())
    end
    if battle.round_is(3) then return step14() end
    if battle.round_is(4) then return step14() end
    if chance(31) then return move(moves.silver_eclipse_43, target.self()) end
    return step14()
  end,
})

patch.enemy(files.battle.ebinit025, 153, {
  stats = {
    hp = 33000,
    elements = { [1] = 21, [2] = 16, [3] = 18, [4] = 18, [5] = 21, [6] = 18 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10 },
    stats = { [1] = 43, [2] = 480, [3] = 175, [5] = 250 },  -- power, will, vigor, quick
    derived = { [1] = 700, [2] = 430, [3] = 320 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.ebinit026, 154, {
  stats = {
    exp = 16000,
    hp = 24000,
    elements = { [1] = 22, [2] = 18, [3] = 20, [4] = 20, [5] = 22, [6] = 18 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10, [3] = 0, [4] = 0, [5] = 0, [9] = 16 },
    stats = { [1] = 44, [2] = 215, [3] = 220, [5] = 210 },  -- power, will, vigor, quick
    derived = { [1] = 620, [2] = 400, [3] = 230 },  -- attack, defense, magic defense
    drops = { [1] = { item = items.electril_torpedo } },
  },
})

patch.enemy(files.battle.ebinit027, 155, {
  stats = {
    exp = 1000,
    gold = 1000,
    hp = 10858,
    elements = { [1] = 18, [2] = 20, [3] = 22, [4] = 22, [5] = 20, [6] = 18 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10, [3] = 5, [4] = 4, [5] = 4, [6] = 4, [9] = 4 },
    stats = { [2] = 120, [3] = 106, [5] = 88 },  -- will, vigor, quick
    derived = { [1] = 305, [2] = 250, [3] = 250 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.ebinit028, 156, {
  stats = {
    exp = 350,
    gold = 200,
    hp = 3661,
    elements = { [1] = 18, [2] = 20, [3] = 22, [4] = 22, [5] = 20, [6] = 18 },  -- green, red, purple, blue, yellow, silver
    statuses = { [3] = 5, [4] = 6, [5] = 10, [6] = 10, [9] = 4 },
    stats = { [2] = 130, [3] = 90 },  -- will, vigor
    derived = { [1] = 263, [2] = 170, [3] = 200 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.ebinit029, 157, {
  stats = {
    hp = 50000,
    elements = { [1] = 27, [2] = 22, [3] = 25, [4] = 25, [5] = 27, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10 },
    stats = { [1] = 50, [2] = 520, [3] = 300, [5] = 204 },  -- power, will, vigor, quick
    derived = { [1] = 900, [2] = 550, [3] = 400 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.ebinit030, 158, {
  stats = {
    element = element.blue,
    hp = 9228,
    elements = { [1] = 22, [2] = 18, [3] = 22, [4] = 20, [5] = 18, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10 },
    stats = { [3] = 100 },  -- vigor
    derived = { [2] = 60, [3] = 110 },  -- defense, magic defense
    drops = { [1] = { chance = 100, count = 1, item = items.guided_torpedo } },
  },
  ai = function(self, battle, party, enemies)
    local step16, step26, step28

    step16 = function()
      if chance(41) then return magic(spells.eterni, target.random_party()) end
      return magic(spells.wevli, target.random_party())
    end

    step26 = function()
      if self.used_move_this_round() then
        if chance(61) then return magic(spells.eterni, target.random_party()) end
        return magic(spells.wevli, target.random_party())
      end
      if self.cast_magic_this_round() then return step28() end
      return step28()
    end

    step28 = function()
      if chance(81) then return move(moves.tempest_dance_302, target.random_party()) end
      return attack(target.random_party())
    end

    if self.hp_at_most(1/4) then
      if chance(51) then return move(moves.tempest_dance_302, target.random_party()) end
      if chance(21) then return guard() end
      return magic(spells.eterni, target.random_party())
    end
    if self.is_last_enemy() then return step26() end
    if battle.spirit_at_most(1/2) then
      if self.hp_at_most(1/2) then return step16() end
      if self.used_move_this_round() then
        if chance(31) then return attack(target.random_party()) end
        return step16()
      end
      if self.cast_magic_this_round() then
        if chance(41) then return move(moves.tempest_dance_302, target.random_party()) end
        if chance(61) then return attack(target.random_party()) end
        return guard()
      end
      if chance(31) then return move(moves.tempest_dance_302, target.random_party()) end
      if chance(61) then return attack(target.random_party()) end
      if chance(41) then return magic(spells.eterni, target.random_party()) end
      return magic(spells.wevli, target.random_party())
    end
    return step26()
  end,
})

patch.enemy(files.battle.ebinit031, 159, {
  stats = {
    element = element.blue,
    hp = 10539,
    elements = { [1] = 22, [2] = 18, [3] = 22, [4] = 20, [5] = 18, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10 },
    stats = { [3] = 115 },  -- vigor
    derived = { [2] = 82, [3] = 130 },  -- defense, magic defense
    drops = { [1] = { chance = 100, count = 1, item = items.guided_torpedo } },
  },
})

patch.enemy(files.battle.ebinit032, 160, {
  stats = {
    element = element.blue,
    hp = 11178,
    elements = { [1] = 22, [2] = 18, [3] = 22, [4] = 20, [5] = 18, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10 },
    stats = { [3] = 130 },  -- vigor
    derived = { [2] = 101, [3] = 150 },  -- defense, magic defense
    drops = { [1] = { chance = 100, count = 1, item = items.guided_torpedo } },
  },
})

patch.enemy(files.battle.ebinit033, 161, {
  stats = {
    element = element.blue,
    hp = 13086,
    elements = { [1] = 22, [2] = 18, [3] = 22, [4] = 20, [5] = 18, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10 },
    stats = { [3] = 145 },  -- vigor
    derived = { [2] = 133, [3] = 208 },  -- defense, magic defense
    drops = { [1] = { chance = 100, count = 1, item = items.guided_torpedo } },
  },
})

patch.enemy(files.battle.ebinit034, 162, {
  stats = {
    element = element.blue,
    hp = 15557,
    elements = { [1] = 22, [2] = 18, [3] = 22, [4] = 20, [5] = 18, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10 },
    stats = { [3] = 155 },  -- vigor
    derived = { [2] = 171, [3] = 258 },  -- defense, magic defense
    drops = { [1] = { chance = 100, count = 1, item = items.guided_torpedo } },
  },
})

patch.enemy(files.battle.ebinit035, 163, {
  stats = {
    element = element.blue,
    hp = 13666,
    elements = { [1] = 22, [2] = 18, [3] = 22, [4] = 20, [5] = 18, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10 },
    stats = { [3] = 108 },  -- vigor
    derived = { [2] = 108, [3] = 224 },  -- defense, magic defense
    drops = { [1] = { chance = 100, count = 1, item = items._12blaster } },
  },
  ai = function(self, battle, party, enemies)
    local step4, step29

    step4 = function()
      if self.hp_at_most(1/4) then
        if chance(51) then return move(moves.tempest_dance_303, target.random_party()) end
        if chance(41) then return guard() end
        return magic(spells.eterni, target.random_party())
      end
      if self.is_last_enemy() then
        if self.used_move_this_round() then
          if chance(61) then return magic(spells.eterni, target.random_party()) end
          return magic(spells.wevles, target.random_party())
        end
        if self.cast_magic_this_round() then return step29() end
        return step29()
      end
      if self.hp_at_most(1/2) then
        if chance(11) then return move(moves.tempest_dance_303, target.random_party()) end
        if chance(21) then return attack(target.random_party()) end
        if chance(41) then return guard() end
        if chance(41) then return magic(spells.eterni, target.random_party()) end
        return magic(spells.wevles, target.random_party())
      end
      if self.used_move_this_round() then
        if chance(31) then return attack(target.random_party()) end
        if chance(41) then return magic(spells.eterni, target.random_party()) end
        return magic(spells.wevles, target.random_party())
      end
      if self.cast_magic_this_round() then
        if chance(41) then return move(moves.tempest_dance_303, target.random_party()) end
        if chance(61) then return attack(target.random_party()) end
        return guard()
      end
      if chance(31) then return move(moves.tempest_dance_303, target.random_party()) end
      if chance(61) then return attack(target.random_party()) end
      if chance(41) then return magic(spells.eterni, target.random_party()) end
      return magic(spells.wevles, target.random_party())
    end

    step29 = function()
      if chance(81) then return move(moves.tempest_dance_303, target.random_party()) end
      return attack(target.random_party())
    end

    if battle.spirit_at_most(1/2) then return step4() end
    if chance(41) then return move(moves.tempest_dance_303, target.random_party()) end
    if chance(81) then return magic(spells.eterni, target.random_party()) end
    return step4()
  end,
})

patch.enemy(files.battle.ebinit036, 164, {
  stats = {
    element = element.blue,
    hp = 15786,
    elements = { [1] = 22, [2] = 18, [3] = 22, [4] = 20, [5] = 18, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10 },
    stats = { [3] = 129 },  -- vigor
    derived = { [2] = 183, [3] = 276 },  -- defense, magic defense
    drops = { [1] = { chance = 100, count = 1, item = items._12blaster } },
  },
})

patch.enemy(files.battle.ebinit037, 165, {
  stats = {
    element = element.blue,
    hp = 18946,
    elements = { [1] = 22, [2] = 18, [3] = 22, [4] = 20, [5] = 18, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10 },
    derived = { [3] = 318 },  -- magic defense
    drops = { [1] = { chance = 100, count = 1, item = items._12blaster } },
  },
})

patch.enemy(files.battle.ebinit038, 166, {
  stats = {
    element = element.blue,
    hp = 20668,
    elements = { [1] = 22, [2] = 18, [3] = 22, [4] = 20, [5] = 18, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10 },
    derived = { [3] = 369 },  -- magic defense
    drops = { [1] = { chance = 100, count = 1, item = items._12blaster } },
  },
})

patch.enemy(files.battle.ebinit039, 167, {
  stats = {
    element = element.blue,
    hp = 23024,
    elements = { [1] = 22, [2] = 18, [3] = 22, [4] = 20, [5] = 18, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10 },
    derived = { [3] = 400 },  -- magic defense
    drops = { [1] = { chance = 100, count = 1, item = items._12blaster } },
  },
})

patch.enemy(files.battle.ebinit040, 168, {
  stats = {
    element = element.blue,
    hp = 19371,
    elements = { [1] = 22, [2] = 18, [3] = 22, [4] = 20, [5] = 18, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10 },
    derived = { [3] = 264 },  -- magic defense
    drops = { [1] = { chance = 100, count = 1, item = items.high_torque_kit } },
  },
  ai = function(self, battle, party, enemies)
    local step26

    step26 = function()
      if self.used_move_this_round() then
        if chance(51) then return magic(spells.eternes, target.self()) end
        if chance(61) then return magic(spells.wevlum, target.random_party()) end
        return attack(target.random_party())
      end
      if self.cast_magic_this_round() then
        if chance(71) then return move(moves.tempest_dance_304, target.party_most_hp()) end
        return move(moves.deluge, target.self())
      end
      return magic(spells.eternes, target.self())
    end

    if self.hp_at_most(1/4) then
      if chance(41) then return move(moves.tempest_dance_304, target.party_most_hp()) end
      if chance(51) then return move(moves.deluge, target.self()) end
      return magic(spells.eternes, target.self())
    end
    if self.is_last_enemy() then return step26() end
    if battle.spirit_at_most(1/2) then
      if self.hp_at_most(1/2) then
        if chance(41) then return move(moves.deluge, target.self()) end
        if chance(21) then return attack(target.random_party()) end
        if chance(41) then return guard() end
        if chance(41) then return magic(spells.eternes, target.self()) end
        return magic(spells.wevlum, target.random_party())
      end
      if self.used_move_this_round() then
        if chance(31) then return attack(target.random_party()) end
        if chance(41) then return magic(spells.eternes, target.self()) end
        return magic(spells.wevlum, target.random_party())
      end
      if self.cast_magic_this_round() then
        if chance(21) then return move(moves.tempest_dance_304, target.party_most_hp()) end
        if chance(61) then return move(moves.deluge, target.self()) end
        return attack(target.random_party())
      end
      if chance(21) then return move(moves.tempest_dance_304, target.party_most_hp()) end
      if chance(41) then return attack(target.random_party()) end
      if chance(81) then return move(moves.deluge, target.self()) end
      return magic(spells.wevlum, target.random_party())
    end
    return step26()
  end,
})

patch.enemy(files.battle.ebinit041, 169, {
  stats = {
    element = element.blue,
    hp = 21183,
    elements = { [1] = 22, [2] = 18, [3] = 22, [4] = 20, [5] = 18, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10 },
    derived = { [3] = 308 },  -- magic defense
    drops = { [1] = { chance = 100, count = 1, item = items.high_torque_kit } },
  },
})

patch.enemy(files.battle.ebinit042, 170, {
  stats = {
    element = element.blue,
    hp = 24500,
    elements = { [1] = 22, [2] = 18, [3] = 22, [4] = 20, [5] = 18, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10 },
    stats = { [3] = 187 },  -- vigor
    derived = { [2] = 342, [3] = 350 },  -- defense, magic defense
    drops = { [1] = { chance = 100, count = 1, item = items.high_torque_kit } },
  },
})

patch.enemy(files.battle.ebinit043, 171, {
  stats = {
    element = element.blue,
    hp = 26872,
    elements = { [1] = 22, [2] = 18, [3] = 22, [4] = 20, [5] = 18, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10 },
    stats = { [3] = 207 },  -- vigor
    derived = { [2] = 382, [3] = 402 },  -- defense, magic defense
    drops = { [1] = { chance = 100, count = 1, item = items.high_torque_kit } },
  },
})

patch.enemy(files.battle.ebinit044, 172, {
  stats = {
    element = element.blue,
    hp = 28154,
    elements = { [1] = 22, [2] = 18, [3] = 22, [4] = 20, [5] = 18, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10 },
    stats = { [3] = 228 },  -- vigor
    derived = { [2] = 424, [3] = 435 },  -- defense, magic defense
    drops = { [1] = { chance = 100, count = 1, item = items.high_torque_kit } },
  },
})

patch.enemy(files.battle.ebinit045, 173, {
  stats = {
    element = element.blue,
    hp = 24922,
    elements = { [1] = 22, [2] = 18, [3] = 22, [4] = 20, [5] = 18, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10 },
    derived = { [1] = 493, [3] = 320 },  -- attack, magic defense
    drops = { [1] = { chance = 100, count = 1, item = items.light_dress } },
  },
  ai = function(self, battle, party, enemies)
    local step28

    step28 = function()
      if self.used_move_this_round() then
        if chance(51) then return magic(spells.eternum, target.random_party()) end
        if chance(61) then return magic(spells.wevlen, target.random_party()) end
        return attack(target.random_party())
      end
      if self.cast_magic_this_round() then
        if chance(71) then return move(moves.tempest_dance_305, target.party_most_hp()) end
        return move(moves.deluge, target.self())
      end
      return magic(spells.eternes, target.self())
    end

    if self.hp_at_most(1/4) then
      if chance(41) then return move(moves.tempest_dance_305, target.party_most_hp()) end
      if chance(51) then return move(moves.deluge, target.self()) end
      return step28()
    end
    if self.is_last_enemy() then return step28() end
    if battle.spirit_at_most(1/2) then
      if self.hp_at_most(1/2) then
        if chance(41) then return move(moves.deluge, target.self()) end
        if chance(21) then return attack(target.random_party()) end
        if chance(21) then return guard() end
        if chance(51) then return magic(spells.eternum, target.random_party()) end
        return magic(spells.wevlen, target.random_party())
      end
      if self.used_move_this_round() then
        if chance(31) then return attack(target.random_party()) end
        if chance(41) then return magic(spells.eternes, target.self()) end
        if chance(61) then return magic(spells.wevlen, target.random_party()) end
        return magic(spells.eternum, target.random_party())
      end
      if self.cast_magic_this_round() then
        if chance(31) then return move(moves.tempest_dance_305, target.party_most_hp()) end
        if chance(41) then return move(moves.deluge, target.self()) end
        return attack(target.random_party())
      end
      if chance(21) then return move(moves.tempest_dance_305, target.party_most_hp()) end
      if chance(41) then return move(moves.deluge, target.self()) end
      if chance(41) then return attack(target.random_party()) end
      return magic(spells.wevlen, target.random_party())
    end
    if chance(61) then return move(moves.tempest_dance_305, target.party_most_hp()) end
    return move(moves.deluge, target.self())
  end,
})

patch.enemy(files.battle.ebinit046, 174, {
  stats = {
    element = element.blue,
    hp = 27871,
    elements = { [1] = 22, [2] = 18, [3] = 22, [4] = 20, [5] = 18, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10 },
    derived = { [1] = 556, [3] = 350 },  -- attack, magic defense
    drops = { [1] = { chance = 100, count = 1, item = items.light_dress } },
  },
})

patch.enemy(files.battle.ebinit047, 175, {
  stats = {
    element = element.blue,
    hp = 30049,
    elements = { [1] = 22, [2] = 18, [3] = 22, [4] = 20, [5] = 18, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10 },
    derived = { [1] = 615, [3] = 397 },  -- attack, magic defense
    drops = { [1] = { chance = 100, count = 1, item = items.light_dress } },
  },
})

patch.enemy(files.battle.ebinit048, 176, {
  stats = {
    element = element.blue,
    hp = 34816,
    elements = { [1] = 22, [2] = 18, [3] = 22, [4] = 20, [5] = 18, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10 },
    stats = { [3] = 257 },  -- vigor
    derived = { [1] = 666, [2] = 456, [3] = 439 },  -- attack, defense, magic defense
    drops = { [1] = { chance = 100, count = 1, item = items.light_dress } },
  },
})

patch.enemy(files.battle.ebinit049, 177, {
  stats = {
    element = element.blue,
    hp = 38139,
    elements = { [1] = 22, [2] = 18, [3] = 15, [4] = 20, [5] = 18, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10 },
    stats = { [3] = 301 },  -- vigor
    derived = { [1] = 715, [2] = 605, [3] = 482 },  -- attack, defense, magic defense
    drops = { [1] = { chance = 100, count = 1, item = items.light_dress } },
  },
})

patch.enemy(files.battle.ebinit050, 178, {
  stats = {
    hp = 15857,
    elements = { [1] = 17, [2] = 22, [3] = 15, [4] = 15, [5] = 17, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10 },
    stats = { [3] = 165 },  -- vigor
    derived = { [1] = 543, [2] = 365 },  -- attack, defense
    drops = { [1] = { chance = 100, item = items.quetya_figure } },
  },
  ai = function(self, battle, party, enemies)
    local step14

    step14 = function()
      if party.count_is(3) then return attack(target.random_party()) end
      if self.used_move_this_round() then return attack(target.random_party()) end
      if enemies.count_is(3) then return move(moves.chak_mol, target.self()) end
      return attack(target.random_party())
    end

    if battle.spirit_at_most(1/2) then
      if enemies.any_hp_at_most(1/4) then
        if chance(61) then return attack(target.random_party()) end
        return step14()
      end
      if enemies.any_hp_at_most(1/2) then
        if chance(51) then return attack(target.random_party()) end
        if chance(61) then return guard() end
        return step14()
      end
      if chance(61) then return attack(target.random_party()) end
      if chance(71) then return guard() end
      return step14()
    end
    if chance(81) then return step14() end
    return guard()
  end,
})

patch.enemy(files.battle.ebinit051, 179, {
  stats = {
    hp = 17798,
    elements = { [1] = 17, [2] = 22, [3] = 15, [4] = 15, [5] = 17, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10 },
    stats = { [3] = 211 },  -- vigor
    derived = { [1] = 670, [2] = 504 },  -- attack, defense
    drops = { [1] = { chance = 100, item = items.quetya_figure } },
  },
})

patch.enemy(files.battle.ebinit052, 180, {
  stats = {
    hp = 20984,
    elements = { [1] = 17, [2] = 22, [3] = 15, [4] = 15, [5] = 17, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10 },
    stats = { [3] = 234 },  -- vigor
    derived = { [1] = 775, [2] = 556 },  -- attack, defense
    drops = { [1] = { chance = 100, item = items.quetya_figure } },
  },
})

patch.enemy(files.battle.ebinit053, 181, {
  stats = {
    hp = 24679,
    elements = { [1] = 17, [2] = 22, [3] = 15, [4] = 15, [5] = 17, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10 },
    stats = { [3] = 261 },  -- vigor
    derived = { [1] = 910, [2] = 624 },  -- attack, defense
    drops = { [1] = { chance = 100, item = items.quetya_figure } },
  },
})

patch.enemy(files.battle.ebinit054, 182, {
  stats = {
    hp = 27543,
    elements = { [1] = 17, [2] = 22, [3] = 15, [4] = 15, [5] = 17, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10 },
    stats = { [3] = 293 },  -- vigor
    derived = { [1] = 1000, [2] = 706 },  -- attack, defense
    drops = { [1] = { chance = 100, item = items.quetya_figure } },
  },
})

patch.enemy(files.battle.ebinit055, 183, {
  stats = {
    exp = 4566,
    hp = 12883,
    elements = { [1] = 22, [2] = 17, [3] = 17, [4] = 22, [5] = 15, [6] = 15 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10 },
    stats = { [2] = 472 },  -- will
    derived = { [1] = 460, [2] = 205 },  -- attack, defense
    drops = { [1] = { chance = 100 } },
  },
  ai = function(self, battle, party, enemies)
    local step4, step13

    step4 = function()
      if chance(41) then return attack(target.party_least_hp()) end
      if chance(61) then return magic(spells.noxus, target.self()) end
      return guard()
    end

    step13 = function()
      if self.cast_magic_this_round() then return step4() end
      return magic(spells.sacres, target.enemy_least_hp())
    end

    if enemies.any_hp_at_most(1/4) then
      if chance(71) then
        if self.cast_magic_this_round() then return step4() end
        return magic(spells.sacrum, target.self())
      end
      return attack(target.party_least_hp())
    end
    if self.hp_at_most(1/4) then
      if chance(61) then return step13() end
      if chance(71) then return guard() end
      return step13()
    end
    if enemies.any_hp_at_most(1/2) then
      if chance(71) then return step13() end
      return attack(target.party_least_hp())
    end
    return step4()
  end,
})

patch.enemy(files.battle.ebinit056, 184, {
  stats = {
    exp = 5155,
    hp = 14505,
    elements = { [1] = 22, [2] = 17, [3] = 17, [4] = 22, [5] = 15, [6] = 15 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10 },
    stats = { [2] = 501, [3] = 131 },  -- will, vigor
    derived = { [1] = 524, [2] = 302 },  -- attack, defense
    drops = { [1] = { chance = 100 } },
  },
})

patch.enemy(files.battle.ebinit057, 185, {
  stats = {
    exp = 6223,
    hp = 18086,
    elements = { [1] = 22, [2] = 17, [3] = 17, [4] = 22, [5] = 15, [6] = 15 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10 },
    stats = { [2] = 548, [3] = 149 },  -- will, vigor
    derived = { [1] = 624, [2] = 359 },  -- attack, defense
    drops = { [1] = { chance = 100 } },
  },
})

patch.enemy(files.battle.ebinit058, 186, {
  stats = {
    exp = 7397,
    hp = 22574,
    elements = { [1] = 22, [2] = 17, [3] = 17, [4] = 22, [5] = 15, [6] = 15 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10 },
    stats = { [2] = 602, [3] = 166 },  -- will, vigor
    derived = { [1] = 700, [2] = 381 },  -- attack, defense
    drops = { [1] = { chance = 100 } },
  },
})

patch.enemy(files.battle.ebinit059, 187, {
  stats = {
    exp = 8676,
    hp = 26585,
    elements = { [1] = 22, [2] = 17, [3] = 17, [4] = 22, [5] = 15, [6] = 15 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10 },
    stats = { [2] = 729, [3] = 186 },  -- will, vigor
    derived = { [1] = 780, [2] = 414 },  -- attack, defense
    drops = { [1] = { chance = 100 } },
  },
})

patch.enemy(files.battle.ebinit060, 188, {
  stats = {
    hp = 12566,
    elements = { [1] = 15, [2] = 15, [3] = 22, [4] = 17, [5] = 22, [6] = 17 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10 },
    stats = { [3] = 100 },  -- vigor
    derived = { [1] = 500, [2] = 302, [3] = 272 },  -- attack, defense, magic defense
    drops = { [1] = { chance = 100 } },
  },
  ai = function(self, battle, party, enemies)
    local step3

    step3 = function()
      if battle.round_is(8) then
        if chance(51) then return magic(spells.quika, target.self()) end
        return magic(spells.incremus, target.self())
      end
      if battle.round_is(2) then return magic(spells.incremus, target.self()) end
      if battle.round_is(1) then return magic(spells.quika, target.self()) end
      if self.hp_at_most(1/2) then
        if chance(21) then return guard() end
        if chance(61) then return attack(target.party_least_hp()) end
        if chance(61) then return magic(spells.sylenis, target.random_party_without_status(0x200)) end
        return magic(spells.drilnos, target.self())
      end
      if chance(31) then return attack(target.party_least_hp()) end
      if chance(11) then return guard() end
      if chance(51) then return magic(spells.drilnos, target.self()) end
      return magic(spells.sylenis, target.random_party_without_status(0x200))
    end

    if battle.spirit_at_most(1/2) then return step3() end
    if chance(61) then return attack(target.party_least_hp()) end
    return step3()
  end,
})

patch.enemy(files.battle.ebinit061, 189, {
  stats = {
    hp = 14121,
    elements = { [1] = 15, [2] = 15, [3] = 22, [4] = 17, [5] = 22, [6] = 17 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10 },
    stats = { [3] = 129 },  -- vigor
    derived = { [1] = 600, [2] = 453, [3] = 395 },  -- attack, defense, magic defense
    drops = { [1] = { chance = 100 } },
  },
})

patch.enemy(files.battle.ebinit062, 190, {
  stats = {
    hp = 18890,
    elements = { [1] = 15, [2] = 15, [3] = 22, [4] = 17, [5] = 22, [6] = 17 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10 },
    stats = { [3] = 145 },  -- vigor
    derived = { [1] = 700, [2] = 507, [3] = 324 },  -- attack, defense, magic defense
    drops = { [1] = { chance = 100 } },
  },
})

patch.enemy(files.battle.ebinit063, 191, {
  stats = {
    hp = 21450,
    elements = { [1] = 15, [2] = 15, [3] = 22, [4] = 17, [5] = 22, [6] = 17 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10 },
    stats = { [3] = 157 },  -- vigor
    derived = { [1] = 800, [2] = 544, [3] = 363 },  -- attack, defense, magic defense
    drops = { [1] = { chance = 100 } },
  },
})

patch.enemy(files.battle.ebinit064, 192, {
  stats = {
    hp = 26596,
    elements = { [1] = 15, [2] = 15, [3] = 22, [4] = 17, [5] = 22, [6] = 17 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10 },
    stats = { [3] = 173 },  -- vigor
    derived = { [1] = 900, [2] = 601, [3] = 402 },  -- attack, defense, magic defense
    drops = { [1] = { chance = 100 } },
  },
})

patch.enemy(files.battle.ebinit065, 193, {
  stats = {
    hp = 25389,
    elements = { [1] = 18, [2] = 22, [3] = 18, [4] = 20, [5] = 22, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10 },
    stats = { [2] = 340, [3] = 200 },  -- will, vigor
    derived = { [1] = 720, [2] = 385 },  -- attack, defense
    drops = { [1] = { chance = 100, item = items.dragon_deck }, [2] = { chance = -1, count = -1, item = -1 } },
  },
  ai = function(self, battle, party, enemies)
    local step8, step35, step43

    step8 = function()
      if battle.round_is(8) then
        if chance(71) then return step43() end
        if chance(71) then return magic(spells.slipara, target.self()) end
        return attack(target.random_party())
      end
      if battle.round_is(3) then
        if chance(61) then return step43() end
        if chance(51) then return attack(target.random_party()) end
        return magic(spells.slipara, target.self())
      end
      if self.hp_at_most(1/2) then
        if chance(41) then return attack(target.random_party()) end
        if chance(21) then return step43() end
        if chance(61) then return magic(spells.eternes, target.self()) end
        return magic(spells.electrulen, target.party_most_hp())
      end
      if self.cast_other_magic(2) then
        if chance(41) then return attack(target.random_party()) end
        if chance(51) then return magic(spells.electrulen, target.party_most_hp()) end
        if chance(71) then return magic(spells.eternes, target.self()) end
        return step43()
      end
      if chance(31) then return attack(target.random_party()) end
      if chance(41) then return magic(spells.slipara, target.self()) end
      if chance(51) then return magic(spells.electrulen, target.party_most_hp()) end
      if chance(51) then return magic(spells.eternes, target.self()) end
      return step43()
    end

    step35 = function()
      if battle.room_to_summon() then
        if self.hp_at_most(1/2) then return move(moves.bodyguard_308, target.self()) end
        if chance(51) then return move(moves.bodyguard_282, target.self()) end
        return move(moves.bodyguard_308, target.self())
      end
      if chance(41) then return magic(spells.electrulen, target.party_most_hp()) end
      if chance(51) then return magic(spells.eternes, target.self()) end
      if chance(71) then return attack(target.random_party()) end
      return step43()
    end

    step43 = function()
      if self.used_move_this_round() then
        if chance(41) then return magic(spells.electrulen, target.party_most_hp()) end
        if chance(51) then return magic(spells.eternes, target.self()) end
        if chance(71) then return attack(target.random_party()) end
        return attack(target.random_party())
      end
      return move(moves.golden_flurry, target.self())
    end

    if battle.spirit_at_most(1/2) then
      if self.hp_at_most(1/4) then
        if chance(41) then return step43() end
        if chance(51) then return magic(spells.eternes, target.self()) end
        if chance(71) then return magic(spells.electrulen, target.party_most_hp()) end
        return attack(target.random_party())
      end
      if self.is_last_enemy() then return step35() end
      if enemies.count_at_most(3) then
        if chance(61) then return step35() end
        return step8()
      end
      return step8()
    end
    return step43()
  end,
})

patch.enemy(files.battle.ebinit066, 194, {
  stats = {
    hp = 27707,
    elements = { [1] = 18, [2] = 22, [3] = 18, [4] = 20, [5] = 22, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10 },
    stats = { [2] = 380, [3] = 214 },  -- will, vigor
    derived = { [1] = 770, [2] = 394 },  -- attack, defense
    drops = { [1] = { chance = 100, item = items.dragon_deck }, [2] = { chance = -1, count = -1, item = -1 } },
  },
})

patch.enemy(files.battle.ebinit067, 195, {
  stats = {
    hp = 29141,
    elements = { [1] = 18, [2] = 22, [3] = 18, [4] = 20, [5] = 22, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10 },
    stats = { [2] = 430, [3] = 228 },  -- will, vigor
    derived = { [1] = 850, [2] = 416 },  -- attack, defense
    drops = { [1] = { chance = 100, item = items.dragon_deck }, [2] = { chance = -1, count = -1, item = -1 } },
  },
})

patch.enemy(files.battle.ebinit068, 196, {
  stats = {
    hp = 33098,
    elements = { [1] = 18, [2] = 22, [3] = 18, [4] = 20, [5] = 22, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10 },
    stats = { [2] = 470, [3] = 242 },  -- will, vigor
    derived = { [1] = 950, [2] = 460 },  -- attack, defense
    drops = { [1] = { chance = 100, item = items.dragon_deck }, [2] = { chance = -1, count = -1, item = -1 } },
  },
})

patch.enemy(files.battle.ebinit069, 197, {
  stats = {
    hp = 37339,
    elements = { [1] = 18, [2] = 22, [3] = 18, [4] = 20, [5] = 22, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10 },
    stats = { [2] = 530, [3] = 255 },  -- will, vigor
    derived = { [1] = 1050, [2] = 525 },  -- attack, defense
    drops = { [1] = { chance = 100, item = items.dragon_deck }, [2] = { chance = -1, count = -1, item = -1 } },
  },
})

patch.enemy(files.battle.ebinit070, 198, {
  stats = {
    exp = 1955,
    gold = 2990,
    hp = 10571,
    elements = { [1] = 17, [2] = 20, [3] = 22, [4] = 22, [5] = 20, [6] = 17 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10 },
    stats = { [1] = 15, [2] = 249, [3] = 57, [5] = 82 },  -- power, will, vigor, quick
    derived = { [1] = 184, [2] = 100, [3] = 167 },  -- attack, defense, magic defense
    drops = { [1] = { chance = 100 } },
  },
  own_ai = function(self, battle, party, enemies)
    local step11, step21, step23

    step11 = function()
      if party.all_have_status(0x80000) then
        if chance(31) then return magic(spells.sacri, target.first_on_either_side()) end
        if chance(41) then return magic(spells.panika, target.random_party_without_status(0x800)) end
        if chance(51) then return magic(spells.increm, target.random_enemy_unflagged()) end
        return guard()
      end
      return magic(spells.drilnos, target.self())
    end

    step21 = function()
      if chance(61) then return magic(spells.pyrum, target.self()) end
      return guard()
    end

    step23 = function()
      if chance(41) then return magic(spells.panika, target.random_party_without_status(0x800)) end
      return magic(spells.pyrum, target.self())
    end

    if self.is_last_enemy() then return step23() end
    if self.hp_at_most(1/2) then
      if self.is_last_enemy() then return step23() end
      if party.count_is(2) then return step21() end
      if self.used_move_this_round() then return step21() end
      if chance(71) then return move(moves.berserk_rupee, target.party_least_hp()) end
      return step21()
    end
    if battle.round_is(8) then return step11() end
    if battle.round_is(4) then return magic(spells.increm, target.random_enemy_unflagged()) end
    if battle.round_is(3) then return step11() end
    if battle.round_is(1) then return magic(spells.increm, target.random_enemy_unflagged()) end
    if chance(31) then return magic(spells.panika, target.random_party_without_status(0x800)) end
    if chance(41) then return magic(spells.sacri, target.first_on_either_side()) end
    if chance(51) then return guard() end
    return step11()
  end,
})

patch.enemy(files.battle.ebinit071, 199, {
  stats = {
    exp = 2787,
    gold = 3722,
    hp = 12047,
    elements = { [1] = 17, [2] = 20, [3] = 22, [4] = 22, [5] = 20, [6] = 17 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10 },
    stats = { [1] = 18, [2] = 252, [3] = 67, [5] = 95 },  -- power, will, vigor, quick
    derived = { [1] = 217, [2] = 117, [3] = 193 },  -- attack, defense, magic defense
    drops = { [1] = { chance = 100 } },
  },
  own_ai = function(self, battle, party, enemies)
    local step11, step21, step23

    step11 = function()
      if party.all_have_status(0x80000) then
        if chance(31) then return guard() end
        if chance(41) then return magic(spells.panika, target.random_party_without_status(0x800)) end
        if chance(51) then return magic(spells.increm, target.random_enemy_unflagged()) end
        return magic(spells.sacri, target.first_on_either_side())
      end
      return magic(spells.drilnos, target.self())
    end

    step21 = function()
      if chance(61) then return magic(spells.pyrum, target.self()) end
      return guard()
    end

    step23 = function()
      if chance(31) then return magic(spells.panika, target.random_party_without_status(0x800)) end
      return magic(spells.pyrum, target.self())
    end

    if self.is_last_enemy() then return step23() end
    if self.hp_at_most(1/2) then
      if self.is_last_enemy() then return step23() end
      if party.count_is(2) then return step21() end
      if self.used_move_this_round() then return step21() end
      if chance(71) then return move(moves.berserk_rupee, target.party_least_hp()) end
      return step21()
    end
    if battle.round_is(8) then return step11() end
    if battle.round_is(4) then return magic(spells.increm, target.random_enemy_unflagged()) end
    if battle.round_is(3) then return step11() end
    if battle.round_is(1) then return magic(spells.increm, target.random_enemy_unflagged()) end
    if chance(31) then return magic(spells.panika, target.random_party_without_status(0x800)) end
    if chance(41) then return guard() end
    if chance(51) then return magic(spells.sacri, target.first_on_either_side()) end
    return step11()
  end,
})

patch.enemy(files.battle.ebinit072, 200, {
  stats = {
    exp = 4452,
    gold = 4994,
    hp = 14079,
    elements = { [1] = 17, [2] = 20, [3] = 22, [4] = 22, [5] = 20, [6] = 17 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10 },
    stats = { [1] = 23, [2] = 312, [3] = 93, [5] = 116 },  -- power, will, vigor, quick
    derived = { [1] = 271, [2] = 151, [3] = 280 },  -- attack, defense, magic defense
    drops = { [1] = { chance = 100 } },
  },
  own_ai = function(self, battle, party, enemies)
    local step11, step21, step23

    step11 = function()
      if party.all_have_status(0x80000) then
        if chance(31) then return guard() end
        if chance(41) then return magic(spells.panika, target.random_party_without_status(0x800)) end
        if chance(51) then return magic(spells.increm, target.random_enemy_unflagged()) end
        return magic(spells.sacri, target.first_on_either_side())
      end
      return magic(spells.drilnos, target.self())
    end

    step21 = function()
      if chance(61) then return magic(spells.pyrum, target.self()) end
      return guard()
    end

    step23 = function()
      if chance(31) then return magic(spells.panika, target.random_party_without_status(0x800)) end
      return magic(spells.pyrum, target.self())
    end

    if self.is_last_enemy() then return step23() end
    if self.hp_at_most(1/2) then
      if self.is_last_enemy() then return step23() end
      if party.count_is(2) then return step21() end
      if self.used_move_this_round() then return step21() end
      if chance(71) then return move(moves.berserk_rupee, target.party_least_hp()) end
      return step21()
    end
    if battle.round_is(8) then return step11() end
    if battle.round_is(4) then return magic(spells.increm, target.random_enemy_unflagged()) end
    if battle.round_is(3) then return step11() end
    if battle.round_is(1) then return magic(spells.increm, target.random_enemy_unflagged()) end
    if chance(31) then return magic(spells.panika, target.random_party_without_status(0x800)) end
    if chance(41) then return guard() end
    if chance(51) then return magic(spells.sacri, target.first_on_either_side()) end
    return step11()
  end,
})

patch.enemy(files.battle.ebinit073, 201, {
  stats = {
    exp = 8773,
    gold = 7703,
    hp = 20076,
    elements = { [1] = 17, [2] = 20, [3] = 22, [4] = 22, [5] = 20, [6] = 17 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10 },
    stats = { [1] = 33, [2] = 462, [3] = 137, [5] = 159 },  -- power, will, vigor, quick
    derived = { [1] = 370, [2] = 192, [3] = 404 },  -- attack, defense, magic defense
    drops = { [1] = { chance = 100 } },
  },
  own_ai = function(self, battle, party, enemies)
    local step11, step21, step23

    step11 = function()
      if party.all_have_status(0x80000) then
        if chance(31) then return guard() end
        if chance(41) then return magic(spells.panika, target.random_party_without_status(0x800)) end
        if chance(51) then return magic(spells.increm, target.random_enemy_unflagged()) end
        return magic(spells.sacri, target.first_on_either_side())
      end
      return magic(spells.drilnos, target.self())
    end

    step21 = function()
      if chance(61) then return magic(spells.pyrum, target.self()) end
      return guard()
    end

    step23 = function()
      if chance(31) then return magic(spells.panika, target.random_party_without_status(0x800)) end
      return magic(spells.pyrum, target.self())
    end

    if self.is_last_enemy() then return step23() end
    if self.hp_at_most(1/2) then
      if self.is_last_enemy() then return step23() end
      if party.count_is(2) then return step21() end
      if self.used_move_this_round() then return step21() end
      if chance(71) then return move(moves.berserk_rupee, target.party_least_hp()) end
      return step21()
    end
    if battle.round_is(8) then return step11() end
    if battle.round_is(4) then return magic(spells.increm, target.random_enemy_unflagged()) end
    if battle.round_is(3) then return step11() end
    if battle.round_is(1) then return magic(spells.increm, target.random_enemy_unflagged()) end
    if chance(31) then return magic(spells.panika, target.random_party_without_status(0x800)) end
    if chance(41) then return guard() end
    if chance(51) then return magic(spells.sacri, target.first_on_either_side()) end
    return step11()
  end,
})

patch.enemy(files.battle.ebinit074, 202, {
  stats = {
    exp = 12539,
    gold = 9703,
    hp = 23861,
    elements = { [1] = 17, [2] = 20, [3] = 22, [4] = 22, [5] = 20, [6] = 17 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10 },
    stats = { [1] = 40, [2] = 662, [3] = 183, [5] = 190 },  -- power, will, vigor, quick
    derived = { [1] = 430, [2] = 302, [3] = 505 },  -- attack, defense, magic defense
    drops = { [1] = { chance = 100 } },
  },
  own_ai = function(self, battle, party, enemies)
    local step12, step14, step22, step24

    step12 = function()
      if party.all_have_status(0x80000) then return step14() end
      return magic(spells.drilnos, target.self())
    end

    step14 = function()
      if chance(31) then return guard() end
      if chance(41) then return magic(spells.panika, target.random_party_without_status(0x800)) end
      if chance(51) then return magic(spells.increm, target.random_enemy_unflagged()) end
      return magic(spells.sacres, target.first_on_either_side())
    end

    step22 = function()
      if chance(61) then return magic(spells.pyrum, target.self()) end
      return guard()
    end

    step24 = function()
      if chance(31) then return magic(spells.panika, target.random_party_without_status(0x800)) end
      return magic(spells.pyrum, target.self())
    end

    if self.is_last_enemy() then return step24() end
    if self.hp_at_most(1/2) then
      if self.is_last_enemy() then return step24() end
      if party.count_is(2) then return step22() end
      if self.used_move_this_round() then return step22() end
      if chance(71) then return move(moves.berserk_rupee, target.party_least_hp()) end
      return step22()
    end
    if enemies.any_hp_at_most(1/2) then
      if chance(21) then return magic(spells.sacrulen, target.first_on_either_side()) end
      if chance(51) then return magic(spells.sacres, target.first_on_either_side()) end
      return step14()
    end
    if battle.round_is(8) then return step12() end
    if battle.round_is(4) then return magic(spells.increm, target.random_enemy_unflagged()) end
    if battle.round_is(3) then return step12() end
    if battle.round_is(1) then return magic(spells.increm, target.random_enemy_unflagged()) end
    if chance(31) then return magic(spells.panika, target.random_party_without_status(0x800)) end
    if chance(41) then return guard() end
    if chance(51) then return magic(spells.sacres, target.first_on_either_side()) end
    return step12()
  end,
})

patch.enemy(files.battle.ebinit080, 208, {
  stats = {
    exp = 7454,
    gold = 1000,
    hp = 12341,
    elements = { [1] = 17, [2] = 20, [3] = 22, [4] = 22, [5] = 20, [6] = 17 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10 },
    stats = { [1] = 15, [2] = 60, [3] = 46, [5] = 116 },  -- power, will, vigor, quick
    derived = { [1] = 166, [2] = 127, [3] = 80 },  -- attack, defense, magic defense
    drops = { [1] = { chance = 100, item = items.arcwhale_figure } },
  },
  ai = function(self, battle, party, enemies)
    if self.is_last_enemy() then
      if chance(51) then return move(moves.legendary_punch, target.party_most_hp()) end
      if chance(61) then return move(moves.legendary_fire, target.random_party()) end
      return attack(target.random_party())
    end
    if self.take_charged() then return move(moves.legendary_punch, target.party_most_hp()) end
    if enemies.any_hp_at_most(1/4) then
      if chance(71) then return move(moves.sacri_crystal_287, target.first_on_either_side()) end
      return move(moves.legendary_punch, target.party_most_hp())
    end
    if enemies.any_hp_at_most(1/2) then
      if chance(51) then return move(moves.sacri_crystal_287, target.first_on_either_side()) end
      return move(moves.legendary_charge, target.self())
    end
    if self.hp_at_most(1/4) then
      if chance(41) then return move(moves.legendary_fire, target.random_party()) end
      return guard()
    end
    if self.hp_at_most(1/2) then
      if chance(41) then return move(moves.legendary_charge, target.self()) end
      if chance(51) then return move(moves.legendary_fire, target.random_party()) end
      if chance(71) then return attack(target.random_party()) end
      return guard()
    end
    if chance(51) then return attack(target.random_party()) end
    if chance(41) then return move(moves.legendary_fire, target.random_party()) end
    return move(moves.legendary_charge, target.self())
  end,
})

patch.enemy(files.battle.ebinit081, 209, {
  stats = {
    exp = 10627,
    gold = 1600,
    hp = 14079,
    elements = { [1] = 17, [2] = 20, [3] = 22, [4] = 22, [5] = 20, [6] = 17 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10 },
    stats = { [1] = 18, [2] = 70, [5] = 142 },  -- power, will, quick
    derived = { [1] = 234, [2] = 149, [3] = 100 },  -- attack, defense, magic defense
    drops = { [1] = { chance = 100, item = items.arcwhale_figure } },
  },
})

patch.enemy(files.battle.ebinit082, 210, {
  stats = {
    exp = 16980,
    gold = 2200,
    hp = 17876,
    elements = { [1] = 17, [2] = 20, [3] = 22, [4] = 22, [5] = 20, [6] = 17 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10 },
    stats = { [1] = 23, [2] = 86, [3] = 75, [5] = 184 },  -- power, will, vigor, quick
    derived = { [1] = 308, [2] = 216, [3] = 156 },  -- attack, defense, magic defense
    drops = { [1] = { chance = 100, item = items.arcwhale_figure } },
  },
})

patch.enemy(files.battle.ebinit083, 211, {
  stats = {
    exp = 24241,
    gold = 2800,
    hp = 24831,
    elements = { [1] = 17, [2] = 20, [3] = 22, [4] = 22, [5] = 20, [6] = 17 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10 },
    stats = { [1] = 33, [2] = 118, [3] = 97, [5] = 253 },  -- power, will, vigor, quick
    derived = { [1] = 403, [2] = 272, [3] = 188 },  -- attack, defense, magic defense
    drops = { [1] = { chance = 100, item = items.arcwhale_figure } },
  },
})

patch.enemy(files.battle.ebinit084, 212, {
  stats = {
    exp = 32552,
    gold = 3400,
    hp = 28051,
    elements = { [1] = 17, [2] = 20, [3] = 22, [4] = 22, [5] = 20, [6] = 17 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10 },
    stats = { [1] = 40, [2] = 140, [3] = 147, [5] = 316 },  -- power, will, vigor, quick
    derived = { [1] = 495, [2] = 450, [3] = 240 },  -- attack, defense, magic defense
    drops = { [1] = { chance = 100, item = items.arcwhale_figure } },
  },
})

patch.enemy(files.battle.ebinit085, 213, {
  stats = {
    element = element.blue,
    hp = 15757,
    elements = { [1] = 22, [2] = 17, [3] = 22, [4] = 20, [5] = 17, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10, [5] = 8 },
    stats = { [3] = 107 },  -- vigor
    derived = { [1] = 580, [2] = 380, [3] = 186 },  -- attack, defense, magic defense
    drops = { [1] = { chance = 100 } },
  },
  ai = function(self, battle, party, enemies)
    local step15, step17

    step15 = function()
      if chance(61) then return move(moves.cutlass_wrath, target.aika_first()) end
      return move(moves.cutlass_wrath, target.random_party())
    end

    step17 = function()
      if chance(61) then return attack(target.aika_first()) end
      return attack(target.random_party())
    end

    if battle.spirit_at_most(1/2) then
      if self.hp_at_most(1/4) then
        if chance(61) then return step15() end
        if chance(81) then return guard() end
        return step17()
      end
      if self.hp_at_most(1/2) then
        if chance(61) then return move(moves.revenge, target.self()) end
        if chance(51) then return step17() end
        return guard()
      end
      if chance(31) then return step17() end
      if chance(41) then return move(moves.revenge, target.self()) end
      if chance(51) then return step15() end
      return guard()
    end
    return step15()
  end,
})

patch.enemy(files.battle.ebinit086, 214, {
  stats = {
    element = element.blue,
    hp = 18392,
    elements = { [1] = 22, [2] = 17, [3] = 22, [4] = 20, [5] = 17, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10, [5] = 8 },
    stats = { [3] = 116 },  -- vigor
    derived = { [1] = 660, [2] = 413, [3] = 198 },  -- attack, defense, magic defense
    drops = { [1] = { chance = 100 } },
  },
})

patch.enemy(files.battle.ebinit087, 215, {
  stats = {
    element = element.blue,
    hp = 21260,
    elements = { [1] = 22, [2] = 17, [3] = 22, [4] = 20, [5] = 17, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10, [5] = 8 },
    stats = { [3] = 127 },  -- vigor
    derived = { [1] = 750, [2] = 451, [3] = 228 },  -- attack, defense, magic defense
    drops = { [1] = { chance = 100 } },
  },
})

patch.enemy(files.battle.ebinit088, 216, {
  stats = {
    element = element.blue,
    hp = 24290,
    elements = { [1] = 22, [2] = 17, [3] = 22, [4] = 20, [5] = 17, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10, [5] = 8 },
    stats = { [3] = 140 },  -- vigor
    derived = { [1] = 800, [2] = 495, [3] = 248 },  -- attack, defense, magic defense
    drops = { [1] = { chance = 100 } },
  },
})

patch.enemy(files.battle.ebinit089, 217, {
  stats = {
    element = element.blue,
    hp = 27643,
    elements = { [1] = 22, [2] = 17, [3] = 22, [4] = 20, [5] = 17, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10, [5] = 8 },
    stats = { [3] = 182 },  -- vigor
    derived = { [1] = 980, [2] = 638, [3] = 303 },  -- attack, defense, magic defense
    drops = { [1] = { chance = 100 } },
  },
})

patch.enemy(files.battle.ebinit090, 218, {
  stats = {
    element = element.red,
    hp = 14241,
    elements = { [1] = 17, [2] = 20, [3] = 22, [4] = 22, [5] = 20, [6] = 17 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10, [5] = 8 },
    stats = { [3] = 97 },  -- vigor
    derived = { [1] = 550, [2] = 333 },  -- attack, defense
    drops = { [1] = { chance = 100 } },
  },
  ai = function(self, battle, party, enemies)
    local step5, step8

    step5 = function()
      if self.hit_by_magic_this_round() then
        if chance(61) then return move(moves.anita_shield, target.self()) end
        return step8()
      end
      return step8()
    end

    step8 = function()
      if self.hp_at_most(1/4) then
        if chance(61) then return move(moves.anita_burst, target.self()) end
        if chance(81) then return guard() end
        return attack(target.random_party())
      end
      if self.hp_at_most(1/2) then
        if chance(51) then return attack(target.random_party()) end
        if chance(61) then return move(moves.anita_burst, target.self()) end
        return guard()
      end
      if chance(61) then return attack(target.random_party()) end
      if chance(51) then return move(moves.anita_shield, target.self()) end
      if chance(51) then return move(moves.anita_burst, target.self()) end
      return guard()
    end

    if battle.round_is(8) then return magic(spells.quika, target.self()) end
    if battle.round_is(1) then return magic(spells.quika, target.self()) end
    if battle.spirit_at_most(1/2) then return step5() end
    if chance(81) then return move(moves.anita_burst, target.self()) end
    return step5()
  end,
})

patch.enemy(files.battle.ebinit091, 219, {
  stats = {
    element = element.red,
    hp = 16437,
    elements = { [1] = 17, [2] = 20, [3] = 22, [4] = 22, [5] = 20, [6] = 17 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10, [5] = 8 },
    stats = { [3] = 105 },  -- vigor
    derived = { [1] = 610, [2] = 362 },  -- attack, defense
    drops = { [1] = { chance = 100 } },
  },
})

patch.enemy(files.battle.ebinit092, 220, {
  stats = {
    element = element.red,
    hp = 19877,
    elements = { [1] = 17, [2] = 20, [3] = 22, [4] = 22, [5] = 20, [6] = 17 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10, [5] = 8 },
    stats = { [3] = 119 },  -- vigor
    derived = { [1] = 670, [2] = 413 },  -- attack, defense
    drops = { [1] = { chance = 100 } },
  },
})

patch.enemy(files.battle.ebinit093, 221, {
  stats = {
    element = element.red,
    hp = 22657,
    elements = { [1] = 17, [2] = 20, [3] = 22, [4] = 22, [5] = 20, [6] = 17 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10, [5] = 8 },
    stats = { [3] = 132 },  -- vigor
    derived = { [1] = 730, [2] = 461 },  -- attack, defense
    drops = { [1] = { chance = 100 } },
  },
})

patch.enemy(files.battle.ebinit094, 222, {
  stats = {
    element = element.red,
    hp = 25314,
    elements = { [1] = 17, [2] = 20, [3] = 22, [4] = 22, [5] = 20, [6] = 17 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10, [5] = 8 },
    stats = { [3] = 153 },  -- vigor
    derived = { [1] = 800, [2] = 547 },  -- attack, defense
    drops = { [1] = { chance = 100 } },
  },
})

patch.enemy(files.battle.ebinit095, 223, {
  stats = {
    element = element.yellow,
    rank = 0,
    hp = 13543,
    elements = { [1] = 17, [2] = 20, [3] = 17, [4] = 22, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10, [5] = 8 },
    stats = { [2] = 476, [3] = 100 },  -- will, vigor
    derived = { [2] = 293 },  -- defense
    drops = { [1] = { chance = 100, count = 1, item = items.focus_robe } },
  },
  ai = function(self, battle, party, enemies)
    local step13, step28

    step13 = function()
      if chance(61) then return magic(spells.pyrulen, target.self()) end
      return magic(spells.noxus, target.self())
    end

    step28 = function()
      if party.all_have_status(0x80000) then return step13() end
      return magic(spells.drilnos, target.self())
    end

    if self.hp_at_most(1/4) then
      if chance(71) then return magic(spells.sacrum, target.self()) end
      if chance(41) then return magic(spells.sylenis, target.self()) end
      if chance(61) then return magic(spells.noxus, target.self()) end
      return magic(spells.pyrulen, target.self())
    end
    if enemies.any_hp_at_most(1/4) then
      if chance(51) then return magic(spells.sacrum, target.self()) end
      if chance(41) then return magic(spells.noxus, target.self()) end
      if chance(71) then return magic(spells.sylenis, target.self()) end
      return magic(spells.pyrulen, target.self())
    end
    if battle.spirit_at_most(1/2) then
      if battle.round_is(8) then return step28() end
      if battle.round_is(4) then return magic(spells.incremus, target.self()) end
      if battle.round_is(3) then return magic(spells.sylenis, target.self()) end
      if battle.round_is(2) then return step28() end
      if battle.round_is(1) then return magic(spells.incremus, target.self()) end
      if enemies.any_hp_at_most(1/2) then
        if chance(41) then return magic(spells.sacrum, target.self()) end
        if chance(51) then return magic(spells.noxus, target.self()) end
        return magic(spells.pyrulen, target.self())
      end
      if self.hp_at_most(1/2) then
        if chance(51) then return magic(spells.noxus, target.self()) end
        return magic(spells.sacrum, target.self())
      end
      return step13()
    end
    if chance(71) then return magic(spells.pyrulen, target.self()) end
    return magic(spells.noxus, target.self())
  end,
})

patch.enemy(files.battle.ebinit096, 224, {
  stats = {
    element = element.yellow,
    rank = 0,
    hp = 15061,
    elements = { [1] = 17, [2] = 20, [3] = 17, [4] = 22, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10, [5] = 8 },
    stats = { [2] = 570, [3] = 110 },  -- will, vigor
    derived = { [2] = 329 },  -- defense
    drops = { [1] = { chance = 100, count = 1, item = items.focus_robe } },
  },
})

patch.enemy(files.battle.ebinit097, 225, {
  stats = {
    element = element.yellow,
    rank = 0,
    hp = 18961,
    elements = { [1] = 17, [2] = 20, [3] = 17, [4] = 22, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10, [5] = 8 },
    stats = { [2] = 671, [3] = 129 },  -- will, vigor
    derived = { [2] = 391 },  -- defense
    drops = { [1] = { chance = 100, count = 1, item = items.focus_robe } },
  },
})

patch.enemy(files.battle.ebinit098, 226, {
  stats = {
    element = element.yellow,
    rank = 0,
    hp = 21850,
    elements = { [1] = 17, [2] = 20, [3] = 17, [4] = 22, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10, [5] = 8 },
    stats = { [2] = 779, [3] = 142 },  -- will, vigor
    derived = { [2] = 432 },  -- defense
    drops = { [1] = { chance = 100, count = 1, item = items.focus_robe } },
  },
})

patch.enemy(files.battle.ebinit099, 227, {
  stats = {
    element = element.yellow,
    rank = 0,
    hp = 23857,
    elements = { [1] = 17, [2] = 20, [3] = 17, [4] = 22, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10, [5] = 8 },
    stats = { [2] = 893, [3] = 162 },  -- will, vigor
    derived = { [2] = 501 },  -- defense
    drops = { [1] = { chance = 100, count = 1, item = items.focus_robe } },
  },
})

patch.enemy(files.battle.ebinit100, 228, {
  stats = {
    hp = 18883,
    elements = { [1] = 15, [2] = 17, [3] = 22, [4] = 22, [5] = 20, [6] = 17 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10 },
    stats = { [5] = 245 },  -- quick
    derived = { [1] = 550, [2] = 407 },  -- attack, defense
  },
  ai = function(self, battle, party, enemies)
    local step10, step14, step17, step24, step27, step33, step36, step40, step45

    step10 = function()
      if chance(41) then return attack(target.random_party()) end
      if chance(41) then return move(moves.explosive_powder, target.self()) end
      if chance(61) then return step40() end
      return step33()
    end

    step14 = function()
      if chance(41) then return step36() end
      if chance(61) then return move(moves.explosive_powder, target.self()) end
      return attack(target.random_party())
    end

    step17 = function()
      if chance(31) then return move(moves.explosive_powder, target.self()) end
      if chance(41) then return step33() end
      if chance(51) then return step40() end
      if chance(51) then return attack(target.random_party()) end
      return guard()
    end

    step24 = function()
      if chance(31) then return move(moves.magic_lamp, target.self()) end
      return step17()
    end

    step27 = function()
      if chance(41) then return move(moves.magic_lamp, target.self()) end
      return step10()
    end

    step33 = function()
      if enemies.count_at_most(3) then return step45() end
      if chance(51) then return step36() end
      return step40()
    end

    step36 = function()
      if self.word0_is_zero() then return move(moves.medicine_box, target.self()) end
      if chance(61) then return guard() end
      if chance(71) then return attack(target.random_party()) end
      return move(moves.explosive_powder, target.self())
    end

    step40 = function()
      if party.all_have_status(0x80000) then
        if chance(61) then return guard() end
        if chance(81) then return attack(target.random_party()) end
        return move(moves.explosive_powder, target.self())
      end
      return move(moves.vase_of_echos, target.self())
    end

    step45 = function()
      if battle.room_to_summon() then return move(moves.pipes_of_doom, target.self()) end
      if chance(31) then return move(moves.explosive_powder, target.self()) end
      if chance(31) then return move(moves.magic_lamp, target.self()) end
      if chance(41) then return attack(target.random_party()) end
      if chance(71) then return step40() end
      return guard()
    end

    if battle.round_is(1) then return move(moves.explosive_powder, target.self()) end
    if battle.round_is(2) then return move(moves.medicine_box, target.self()) end
    if battle.round_is(3) then return step45() end
    if self.hp_at_most(1/4) then return step14() end
    if self.is_last_enemy() then return step45() end
    if party.any_has_status(0x200000) then
      if party.any_word0_positive() then
        if party.any_has_status(0x100000) then return move(moves.magic_lamp, target.self()) end
        return step27()
      end
      if party.any_has_status(0x100000) then return step27() end
      return step24()
    end
    if party.any_has_status(0x100000) then
      if party.any_word0_positive() then return step27() end
      if chance(31) then return move(moves.magic_lamp, target.self()) end
      return step14()
    end
    if party.any_word0_positive() then return step24() end
    if self.hp_at_most(1/2) then return step17() end
    return step10()
  end,
})

patch.enemy(files.battle.ebinit101, 229, {
  stats = {
    hp = 21788,
    elements = { [1] = 15, [2] = 17, [3] = 22, [4] = 22, [5] = 20, [6] = 17 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10 },
    stats = { [5] = 276 },  -- quick
    derived = { [1] = 642, [2] = 443 },  -- attack, defense
  },
})

patch.enemy(files.battle.ebinit102, 230, {
  stats = {
    hp = 23029,
    elements = { [1] = 15, [2] = 17, [3] = 22, [4] = 22, [5] = 20, [6] = 17 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10 },
    stats = { [5] = 320 },  -- quick
    derived = { [1] = 735, [2] = 485 },  -- attack, defense
  },
})

patch.enemy(files.battle.ebinit103, 231, {
  stats = {
    hp = 26462,
    elements = { [1] = 15, [2] = 17, [3] = 22, [4] = 22, [5] = 20, [6] = 17 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10 },
    stats = { [5] = 368 },  -- quick
    derived = { [1] = 788, [2] = 530 },  -- attack, defense
  },
})

patch.enemy(files.battle.ebinit104, 232, {
  stats = {
    hp = 31611,
    elements = { [1] = 15, [2] = 17, [3] = 22, [4] = 22, [5] = 20, [6] = 17 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10 },
    stats = { [5] = 415 },  -- quick
    derived = { [1] = 880, [2] = 580, [3] = 300 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.ebinit105, 233, {
  stats = {
    hp = 17052,
    elements = { [1] = 15, [2] = 20, [3] = 15, [4] = 22, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [9] = 4 },
    stats = { [3] = 149, [5] = 93 },  -- vigor, quick
    derived = { [1] = 403, [2] = 367, [3] = 130 },  -- attack, defense, magic defense
    drops = { [1] = { chance = 100, item = items.berzerker_mail }, [2] = { chance = -1, count = -1, item = -1 } },
  },
  own_ai = function(self, battle, party, enemies)
    local step17, step21

    step17 = function()
      if enemies.count_at_most(3) then return step21() end
      if chance(41) then return move(moves.target_search_301, target.self()) end
      if chance(61) then return move(moves.moonstone_blast, target.party_most_hp()) end
      return move(moves.sidewinder, target.self())
    end

    step21 = function()
      if battle.room_to_summon() then return move(moves.charge_298, target.self()) end
      if chance(41) then return move(moves.target_search_301, target.self()) end
      if chance(61) then return move(moves.moonstone_blast, target.party_most_hp()) end
      return move(moves.sidewinder, target.self())
    end

    if self.take_target_searched() then return move(moves.rampage, target.party_least_hp()) end
    if self.hp_at_most(1/4) then
      if chance(41) then return move(moves.rampage, target.party_least_hp()) end
      if chance(61) then return move(moves.moonstone_blast, target.party_most_hp()) end
      if chance(51) then return step17() end
      return move(moves.sidewinder, target.self())
    end
    if self.is_last_enemy() then return step21() end
    if self.hp_at_most(1/2) then
      if chance(41) then return move(moves.target_search_301, target.self()) end
      if chance(51) then return step17() end
      if chance(71) then return move(moves.sidewinder, target.self()) end
      return move(moves.moonstone_blast, target.party_most_hp())
    end
    if chance(31) then return move(moves.sidewinder, target.self()) end
    if chance(41) then return step17() end
    if chance(51) then return move(moves.moonstone_blast, target.party_most_hp()) end
    return move(moves.target_search_301, target.self())
  end,
})

patch.enemy(files.battle.ebinit106, 234, {
  stats = {
    hp = 19796,
    elements = { [1] = 15, [2] = 20, [3] = 15, [4] = 22, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [9] = 4 },
    stats = { [3] = 170, [5] = 106 },  -- vigor, quick
    derived = { [1] = 437, [2] = 423, [3] = 160 },  -- attack, defense, magic defense
    drops = { [1] = { chance = 100, item = items.berzerker_mail }, [2] = { chance = -1, count = -1, item = -1 } },
  },
  own_ai = function(self, battle, party, enemies)
    local step17, step21

    step17 = function()
      if enemies.count_at_most(3) then return step21() end
      if chance(41) then return move(moves.target_search_301, target.self()) end
      if chance(61) then return move(moves.moonstone_blast, target.party_most_hp()) end
      return move(moves.sidewinder, target.self())
    end

    step21 = function()
      if battle.room_to_summon() then return move(moves.charge_298, target.self()) end
      if chance(41) then return move(moves.target_search_301, target.self()) end
      if chance(61) then return move(moves.moonstone_blast, target.party_most_hp()) end
      return move(moves.sidewinder, target.self())
    end

    if self.take_target_searched() then return move(moves.rampage, target.party_least_hp()) end
    if self.hp_at_most(1/4) then
      if chance(41) then return move(moves.rampage, target.party_least_hp()) end
      if chance(61) then return move(moves.moonstone_blast, target.party_most_hp()) end
      if chance(51) then return step17() end
      return move(moves.sidewinder, target.self())
    end
    if self.is_last_enemy() then return step21() end
    if self.hp_at_most(1/2) then
      if chance(41) then return move(moves.target_search_301, target.self()) end
      if chance(51) then return step17() end
      if chance(71) then return move(moves.sidewinder, target.self()) end
      return move(moves.moonstone_blast, target.party_most_hp())
    end
    if chance(31) then return move(moves.sidewinder, target.self()) end
    if chance(41) then return step17() end
    if chance(51) then return move(moves.moonstone_blast, target.party_most_hp()) end
    return move(moves.target_search_301, target.self())
  end,
})

patch.enemy(files.battle.ebinit107, 235, {
  stats = {
    hp = 23792,
    elements = { [1] = 15, [2] = 20, [3] = 15, [4] = 22, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [9] = 4 },
    stats = { [3] = 201, [5] = 118 },  -- vigor, quick
    derived = { [1] = 468, [2] = 504, [3] = 200, [4] = 110 },  -- attack, defense, magic defense, hit
    drops = { [1] = { chance = 100, item = items.berzerker_mail }, [2] = { chance = -1, count = -1, item = -1 } },
  },
  own_ai = function(self, battle, party, enemies)
    local step17, step21

    step17 = function()
      if enemies.count_at_most(3) then return step21() end
      if chance(41) then return move(moves.target_search_301, target.self()) end
      if chance(61) then return move(moves.moonstone_blast, target.party_most_hp()) end
      return move(moves.sidewinder, target.self())
    end

    step21 = function()
      if battle.room_to_summon() then return move(moves.charge_298, target.self()) end
      if chance(41) then return move(moves.target_search_301, target.self()) end
      if chance(61) then return move(moves.moonstone_blast, target.party_most_hp()) end
      return move(moves.sidewinder, target.self())
    end

    if self.take_target_searched() then return move(moves.rampage, target.party_least_hp()) end
    if self.hp_at_most(1/4) then
      if chance(41) then return move(moves.rampage, target.party_least_hp()) end
      if chance(61) then return move(moves.moonstone_blast, target.party_most_hp()) end
      if chance(51) then return step17() end
      return move(moves.sidewinder, target.self())
    end
    if self.is_last_enemy() then return step21() end
    if self.hp_at_most(1/2) then
      if chance(41) then return move(moves.target_search_301, target.self()) end
      if chance(51) then return move(moves.moonstone_blast, target.party_most_hp()) end
      if chance(71) then return step17() end
      return move(moves.sidewinder, target.self())
    end
    if chance(31) then return move(moves.sidewinder, target.self()) end
    if chance(41) then return step17() end
    if chance(51) then return move(moves.moonstone_blast, target.party_most_hp()) end
    return move(moves.target_search_301, target.self())
  end,
})

patch.enemy(files.battle.ebinit108, 236, {
  stats = {
    exp = 17945,
    gold = 7997,
    hp = 27496,
    elements = { [1] = 15, [2] = 20, [3] = 15, [4] = 22, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [9] = 4 },
    stats = { [1] = 45, [2] = 156, [3] = 258, [5] = 133 },  -- power, will, vigor, quick
    derived = { [1] = 533, [2] = 658, [3] = 235, [4] = 110 },  -- attack, defense, magic defense, hit
    drops = { [1] = { chance = 100, item = items.berzerker_mail }, [2] = { chance = -1, count = -1, item = -1 } },
  },
  own_ai = function(self, battle, party, enemies)
    local step17, step21

    step17 = function()
      if enemies.count_at_most(3) then return step21() end
      if chance(41) then return move(moves.target_search_301, target.self()) end
      if chance(61) then return move(moves.moonstone_blast, target.party_most_hp()) end
      return move(moves.sidewinder, target.self())
    end

    step21 = function()
      if battle.room_to_summon() then return move(moves.charge_298, target.self()) end
      if chance(41) then return move(moves.target_search_301, target.self()) end
      if chance(61) then return move(moves.moonstone_blast, target.party_most_hp()) end
      return move(moves.sidewinder, target.self())
    end

    if self.take_target_searched() then return move(moves.rampage, target.party_least_hp()) end
    if self.hp_at_most(1/4) then
      if chance(41) then return move(moves.rampage, target.party_least_hp()) end
      if chance(61) then return move(moves.moonstone_blast, target.party_most_hp()) end
      if chance(51) then return step17() end
      return move(moves.sidewinder, target.self())
    end
    if self.is_last_enemy() then return step21() end
    if self.hp_at_most(1/2) then
      if chance(41) then return move(moves.target_search_301, target.self()) end
      if chance(51) then return move(moves.moonstone_blast, target.party_most_hp()) end
      if chance(71) then return step17() end
      return move(moves.sidewinder, target.self())
    end
    if chance(31) then return move(moves.sidewinder, target.self()) end
    if chance(41) then return step17() end
    if chance(51) then return move(moves.moonstone_blast, target.party_most_hp()) end
    return move(moves.target_search_301, target.self())
  end,
})

patch.enemy(files.battle.ebinit109, 237, {
  stats = {
    exp = 23419,
    gold = 9512,
    hp = 32409,
    elements = { [1] = 15, [2] = 20, [3] = 15, [4] = 22, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [9] = 4 },
    stats = { [1] = 52, [2] = 179, [3] = 295, [5] = 165 },  -- power, will, vigor, quick
    derived = { [1] = 710, [2] = 707, [3] = 280 },  -- attack, defense, magic defense
    drops = { [1] = { chance = 100, item = items.berzerker_mail }, [2] = { chance = -1, count = -1, item = -1 } },
  },
  own_ai = function(self, battle, party, enemies)
    local step17, step21

    step17 = function()
      if enemies.count_at_most(3) then return step21() end
      if chance(41) then return move(moves.target_search_301, target.self()) end
      if chance(61) then return move(moves.moonstone_blast, target.party_most_hp()) end
      return move(moves.sidewinder, target.self())
    end

    step21 = function()
      if battle.room_to_summon() then return move(moves.charge_298, target.self()) end
      if chance(41) then return move(moves.target_search_301, target.self()) end
      if chance(61) then return move(moves.moonstone_blast, target.party_most_hp()) end
      return move(moves.sidewinder, target.self())
    end

    if self.take_target_searched() then return move(moves.rampage, target.party_least_hp()) end
    if self.hp_at_most(1/4) then
      if chance(41) then return move(moves.rampage, target.party_least_hp()) end
      if chance(61) then return move(moves.moonstone_blast, target.party_most_hp()) end
      if chance(51) then return step17() end
      return move(moves.sidewinder, target.self())
    end
    if self.is_last_enemy() then return step21() end
    if self.hp_at_most(1/2) then
      if chance(41) then return move(moves.target_search_301, target.self()) end
      if chance(51) then return move(moves.moonstone_blast, target.party_most_hp()) end
      if chance(71) then return step17() end
      return move(moves.sidewinder, target.self())
    end
    if chance(31) then return move(moves.sidewinder, target.self()) end
    if chance(41) then return step17() end
    if chance(51) then return move(moves.moonstone_blast, target.party_most_hp()) end
    return move(moves.target_search_301, target.self())
  end,
})

patch.enemy(files.battle.ebinit110, 238, {
  stats = {
    rank = 60,
    exp = 44296,
    gold = 11974,
    hp = 50471,
    elements = { [1] = 17, [2] = 20, [3] = 22, [4] = 22, [5] = 20, [6] = 17 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10, [9] = 8 },
    stats = { [1] = 60, [2] = 204, [3] = 426, [5] = 230 },  -- power, will, vigor, quick
    derived = { [1] = 904, [2] = 716, [3] = 503 },  -- attack, defense, magic defense
    drops = { [1] = { chance = 100, item = items.mesh_tights }, [2] = { chance = -1, count = -1, item = -1 }, [3] = { chance = -1, count = -1, item = -1 } },
  },
  own_ai = function(self, battle, party, enemies)
    local step11

    step11 = function()
      if chance(71) then return move(moves.vigoros_charm_60, target.aika_first()) end
      if chance(41) then return attack(target.random_party()) end
      if chance(61) then return move(moves.random_fire, target.party_least_hp()) end
      return move(moves.cannon_fire, target.party_most_hp())
    end

    if battle.spirit_at_most(1/2) then
      if self.used_move_this_round() then
        if chance(41) then return attack(target.random_party()) end
        if chance(51) then return move(moves.random_fire, target.party_least_hp()) end
        if chance(71) then return move(moves.vigoros_charm_60, target.aika_first()) end
        return move(moves.cannon_fire, target.party_most_hp())
      end
      if battle.round_is(1) then return step11() end
      if battle.round_is(4) then return step11() end
      if chance(41) then return move(moves.cannon_fire, target.party_most_hp()) end
      if chance(51) then return move(moves.random_fire, target.party_least_hp()) end
      if chance(71) then return move(moves.vigoros_charm_60, target.aika_first()) end
      return attack(target.random_party())
    end
    if chance(61) then return move(moves.random_fire, target.party_least_hp()) end
    return move(moves.cannon_fire, target.party_most_hp())
  end,
})

patch.enemy(files.battle.ebinit111, 239, {
  stats = {
    rank = 70,
    exp = 48290,
    gold = 13181,
    hp = 57486,
    elements = { [1] = 17, [2] = 20, [3] = 22, [4] = 22, [5] = 20, [6] = 17 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10, [9] = 8 },
    stats = { [1] = 65, [2] = 220, [3] = 458, [4] = 21, [5] = 273 },  -- power, will, vigor, agile, quick
    derived = { [1] = 952, [2] = 756, [3] = 558, [4] = 96, [5] = 21 },  -- attack, defense, magic defense, hit, dodge
    drops = { [1] = { chance = 100, item = items.mesh_tights }, [2] = { chance = -1, count = -1, item = -1 }, [3] = { chance = -1, count = -1, item = -1 } },
  },
  own_ai = function(self, battle, party, enemies)
    local step11

    step11 = function()
      if chance(71) then return move(moves.vigoros_charm_60, target.aika_first()) end
      if chance(41) then return attack(target.random_party()) end
      if chance(61) then return move(moves.random_fire, target.party_least_hp()) end
      return move(moves.cannon_fire, target.party_most_hp())
    end

    if battle.spirit_at_most(1/2) then
      if self.used_move_this_round() then
        if chance(41) then return attack(target.random_party()) end
        if chance(51) then return move(moves.random_fire, target.party_least_hp()) end
        if chance(71) then return move(moves.vigoros_charm_60, target.aika_first()) end
        return move(moves.cannon_fire, target.party_most_hp())
      end
      if battle.round_is(1) then return step11() end
      if battle.round_is(4) then return step11() end
      if chance(41) then return move(moves.cannon_fire, target.party_most_hp()) end
      if chance(51) then return move(moves.random_fire, target.party_least_hp()) end
      if chance(71) then return move(moves.vigoros_charm_60, target.aika_first()) end
      return attack(target.random_party())
    end
    if chance(61) then return move(moves.random_fire, target.party_least_hp()) end
    return move(moves.cannon_fire, target.party_most_hp())
  end,
})

patch.enemy(files.battle.ebinit112, 240, {
  stats = {
    rank = 17,
    exp = 52735,
    gold = 14407,
    hp = 64604,
    elements = { [1] = 17, [2] = 20, [3] = 22, [4] = 22, [5] = 20, [6] = 17 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10, [9] = 8 },
    stats = { [1] = 70, [2] = 236, [3] = 487, [4] = 22, [5] = 319 },  -- power, will, vigor, agile, quick
    derived = { [1] = 1002, [2] = 793, [3] = 608, [4] = 97, [5] = 22 },  -- attack, defense, magic defense, hit, dodge
    drops = { [1] = { chance = 100, item = items.mesh_tights }, [2] = { chance = -1, count = -1, item = -1 }, [3] = { chance = -1, count = -1, item = -1 } },
  },
  own_ai = function(self, battle, party, enemies)
    local step11

    step11 = function()
      if chance(71) then return move(moves.vigoros_charm_60, target.aika_first()) end
      if chance(41) then return attack(target.random_party()) end
      if chance(61) then return move(moves.random_fire, target.party_least_hp()) end
      return move(moves.cannon_fire, target.party_most_hp())
    end

    if battle.spirit_at_most(1/2) then
      if self.used_move_this_round() then
        if chance(41) then return attack(target.random_party()) end
        if chance(51) then return move(moves.random_fire, target.party_least_hp()) end
        if chance(71) then return move(moves.vigoros_charm_60, target.aika_first()) end
        return move(moves.cannon_fire, target.party_most_hp())
      end
      if battle.round_is(1) then return step11() end
      if battle.round_is(4) then return step11() end
      if chance(41) then return move(moves.cannon_fire, target.party_most_hp()) end
      if chance(51) then return move(moves.random_fire, target.party_least_hp()) end
      if chance(71) then return move(moves.vigoros_charm_60, target.aika_first()) end
      return attack(target.random_party())
    end
    if chance(61) then return move(moves.random_fire, target.party_least_hp()) end
    return move(moves.cannon_fire, target.party_most_hp())
  end,
})

patch.enemy(files.battle.ebinit113, 241, {
  stats = {
    rank = 99,
    exp = 56417,
    gold = 16911,
    hp = 70136,
    elements = { [1] = 17, [2] = 20, [3] = 22, [4] = 22, [5] = 20, [6] = 17 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10, [9] = 8 },
    stats = { [1] = 80, [2] = 268, [3] = 555, [4] = 25, [5] = 423 },  -- power, will, vigor, agile, quick
    derived = { [1] = 1126, [2] = 893, [3] = 652, [4] = 100, [5] = 25 },  -- attack, defense, magic defense, hit, dodge
    drops = { [1] = { chance = 100, item = items.mesh_tights }, [2] = { chance = -1, count = -1, item = -1 }, [3] = { chance = -1, count = -1, item = -1 } },
  },
  own_ai = function(self, battle, party, enemies)
    local step11

    step11 = function()
      if chance(71) then return move(moves.vigoros_charm_60, target.aika_first()) end
      if chance(41) then return attack(target.random_party()) end
      if chance(61) then return move(moves.random_fire, target.party_least_hp()) end
      return move(moves.cannon_fire, target.party_most_hp())
    end

    if battle.spirit_at_most(1/2) then
      if self.used_move_this_round() then
        if chance(41) then return attack(target.random_party()) end
        if chance(51) then return move(moves.random_fire, target.party_least_hp()) end
        if chance(71) then return move(moves.vigoros_charm_60, target.aika_first()) end
        return move(moves.cannon_fire, target.party_most_hp())
      end
      if battle.round_is(1) then return step11() end
      if battle.round_is(4) then return step11() end
      if chance(41) then return move(moves.cannon_fire, target.party_most_hp()) end
      if chance(51) then return move(moves.random_fire, target.party_least_hp()) end
      if chance(71) then return move(moves.vigoros_charm_60, target.aika_first()) end
      return attack(target.random_party())
    end
    if chance(61) then return move(moves.random_fire, target.party_least_hp()) end
    return move(moves.cannon_fire, target.party_most_hp())
  end,
})

patch.enemy(files.battle.ebinit114, 242, {
  stats = {
    rank = 99,
    exp = 58967,
    gold = 21839,
    hp = 85818,
    elements = { [1] = 17, [2] = 20, [3] = 22, [4] = 22, [5] = 20, [6] = 17 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10, [9] = 8 },
    stats = { [1] = 99, [2] = 329, [3] = 659, [4] = 25, [5] = 519 },  -- power, will, vigor, agile, quick
    derived = { [1] = 1910, [2] = 1030, [3] = 777, [4] = 100, [5] = 25 },  -- attack, defense, magic defense, hit, dodge
    drops = { [1] = { chance = 100, item = items.mesh_tights }, [2] = { chance = -1, count = -1, item = -1 }, [3] = { chance = -1, count = -1, item = -1 } },
  },
})

patch.enemy(files.battle.ebinit115, 243, {
  stats = {
    hp = 7080,
    elements = { [1] = 17, [2] = 22, [3] = 14, [4] = 14, [5] = 17, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 11, [2] = 0, [6] = 0 },
    stats = { [3] = 45 },  -- vigor
    derived = { [2] = 58, [3] = 180 },  -- defense, magic defense
  },
  own_ai = function(self, battle, party, enemies)
    local step4

    step4 = function()
      if enemies.any_hp_at_most(1/2) then
        if chance(71) then return magic(spells.sacri, target.first_on_either_side()) end
        if chance(71) then return attack(target.random_party_without_status(0x1000)) end
        return magic(spells.noxi, target.random_party_without_status(0x80))
      end
      if battle.round_is(1) then
        if chance(31) then return magic(spells.noxi, target.random_party_without_status(0x80)) end
        if chance(41) then return attack(target.random_party_without_status(0x1000)) end
        if chance(51) then return magic(spells.incremus, target.self()) end
        return guard()
      end
      if battle.round_is(4) then
        if chance(41) then return magic(spells.incremus, target.self()) end
        if chance(51) then return attack(target.random_party_without_status(0x1000)) end
        if chance(71) then return magic(spells.noxi, target.random_party_without_status(0x80)) end
        return guard()
      end
      if chance(41) then return magic(spells.sacri, target.first_on_either_side()) end
      if chance(51) then return attack(target.random_party_without_status(0x1000)) end
      return magic(spells.noxi, target.random_party_without_status(0x80))
    end

    if self.is_last_enemy() then
      if chance(61) then return attack(target.random_party_without_status(0x1000)) end
      return magic(spells.noxi, target.random_party_without_status(0x80))
    end
    if battle.spirit_at_most(1/2) then return step4() end
    if chance(81) then return attack(target.random_party_without_status(0x1000)) end
    return step4()
  end,
})

patch.enemy(files.battle.ebinit116, 244, {
  stats = {
    hp = 8092,
    elements = { [1] = 17, [2] = 22, [3] = 14, [4] = 14, [5] = 17, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 11, [2] = 0, [6] = 0 },
    stats = { [3] = 90 },  -- vigor
    derived = { [1] = 354, [2] = 201 },  -- attack, defense
  },
  own_ai = function(self, battle, party, enemies)
    local step4

    step4 = function()
      if enemies.any_hp_at_most(1/2) then
        if chance(71) then return magic(spells.sacres, target.first_on_either_side()) end
        if chance(71) then return attack(target.random_party_without_status(0x1000)) end
        return magic(spells.noxi, target.random_party_without_status(0x80))
      end
      if battle.round_is(1) then
        if chance(31) then return magic(spells.noxi, target.random_party_without_status(0x80)) end
        if chance(41) then return attack(target.random_party_without_status(0x1000)) end
        if chance(51) then return magic(spells.incremus, target.self()) end
        return guard()
      end
      if battle.round_is(4) then
        if chance(41) then return magic(spells.incremus, target.self()) end
        if chance(51) then return attack(target.random_party_without_status(0x1000)) end
        if chance(71) then return magic(spells.noxi, target.random_party_without_status(0x80)) end
        return guard()
      end
      if chance(41) then return magic(spells.sacres, target.first_on_either_side()) end
      if chance(51) then return attack(target.random_party_without_status(0x1000)) end
      return magic(spells.noxi, target.random_party_without_status(0x80))
    end

    if self.is_last_enemy() then
      if chance(61) then return attack(target.random_party_without_status(0x1000)) end
      return magic(spells.noxi, target.random_party_without_status(0x80))
    end
    if battle.spirit_at_most(1/2) then return step4() end
    if chance(81) then return attack(target.random_party_without_status(0x1000)) end
    return step4()
  end,
})

patch.enemy(files.battle.ebinit117, 245, {
  stats = {
    hp = 10038,
    elements = { [1] = 17, [2] = 22, [3] = 14, [4] = 14, [5] = 17, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 11, [2] = 0, [6] = 0 },
    stats = { [3] = 125 },  -- vigor
    derived = { [1] = 409, [2] = 372 },  -- attack, defense
  },
  own_ai = function(self, battle, party, enemies)
    if self.is_last_enemy() then
      if chance(61) then return attack(target.random_party_without_status(0x1000)) end
      return magic(spells.noxus, target.self())
    end
    if battle.spirit_at_most(1/2) then
      if enemies.any_hp_at_most(1/2) then
        if chance(71) then return magic(spells.sacres, target.first_on_either_side()) end
        if chance(71) then return attack(target.random_party_without_status(0x1000)) end
        return magic(spells.noxus, target.self())
      end
      if battle.round_is(1) then
        if chance(31) then return magic(spells.noxus, target.self()) end
        if chance(41) then return attack(target.random_party_without_status(0x1000)) end
        if chance(51) then return magic(spells.incremus, target.self()) end
        return guard()
      end
      if battle.round_is(4) then
        if chance(41) then return magic(spells.incremus, target.self()) end
        if chance(51) then return attack(target.random_party_without_status(0x1000)) end
        if chance(71) then return magic(spells.noxus, target.self()) end
        return guard()
      end
      if chance(41) then return magic(spells.sacres, target.first_on_either_side()) end
      if chance(51) then return attack(target.random_party_without_status(0x1000)) end
      return magic(spells.noxus, target.self())
    end
    if chance(41) then return attack(target.random_party_without_status(0x1000)) end
    return magic(spells.noxus, target.self())
  end,
})

patch.enemy(files.battle.ebinit118, 246, {
  stats = {
    hp = 14665,
    elements = { [1] = 17, [2] = 22, [3] = 14, [4] = 14, [5] = 17, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 11, [2] = 0, [6] = 0 },
    stats = { [3] = 152 },  -- vigor
    derived = { [1] = 468, [2] = 486 },  -- attack, defense
  },
  own_ai = function(self, battle, party, enemies)
    if self.is_last_enemy() then
      if chance(61) then return attack(target.random_party_without_status(0x1000)) end
      return magic(spells.noxus, target.self())
    end
    if enemies.any_hp_at_most(1/4) then
      if chance(21) then return attack(target.random_party_without_status(0x1000)) end
      if chance(91) then return magic(spells.sacrum, target.first_on_either_side()) end
      return attack(target.random_party_without_status(0x1000))
    end
    if battle.spirit_at_most(1/2) then
      if enemies.any_hp_at_most(1/2) then
        if chance(71) then return magic(spells.sacrum, target.first_on_either_side()) end
        if chance(71) then return attack(target.random_party_without_status(0x1000)) end
        return magic(spells.noxus, target.self())
      end
      if battle.round_is(1) then
        if chance(31) then return magic(spells.noxus, target.self()) end
        if chance(41) then return attack(target.random_party_without_status(0x1000)) end
        if chance(51) then return magic(spells.incremus, target.self()) end
        return guard()
      end
      if battle.round_is(4) then
        if chance(41) then return magic(spells.incremus, target.self()) end
        if chance(51) then return attack(target.random_party_without_status(0x1000)) end
        if chance(71) then return magic(spells.noxus, target.self()) end
        return guard()
      end
      if chance(41) then return magic(spells.sacrum, target.first_on_either_side()) end
      if chance(51) then return attack(target.random_party_without_status(0x1000)) end
      return magic(spells.noxus, target.self())
    end
    if chance(41) then return attack(target.random_party_without_status(0x1000)) end
    return magic(spells.noxus, target.self())
  end,
})

patch.enemy(files.battle.ebinit120, 248, {
  stats = {
    exp = 4000,
    gold = 2000,
    hp = 8222,
    elements = { [1] = 22, [2] = 18, [3] = 22, [4] = 20, [5] = 18, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    statuses = { [5] = 10, [9] = 10 },
    stats = { [3] = 132 },  -- vigor
    derived = { [1] = 707, [2] = 401 },  -- attack, defense
    drops = { [1] = { chance = 100, count = 1, item = items.expensive_wheel } },
  },
  own_ai = function(self, battle, party, enemies)
    if battle.spirit_at_most(1/2) then
      if chance(41) then return move(moves.wind_slash, target.random_party()) end
      if chance(51) then return attack(target.random_party()) end
      if chance(71) then return move(moves.counter_stance_21, target.self()) end
      return guard()
    end
    if chance(81) then return move(moves.wind_slash, target.random_party()) end
    if chance(41) then return move(moves.counter_stance_21, target.self()) end
    if chance(41) then return guard() end
    return attack(target.random_party())
  end,
})

patch.enemy(files.battle.ebinit122, 250, {
  stats = {
    exp = 4000,
    gold = 2000,
    hp = 8222,
    elements = { [1] = 22, [2] = 18, [3] = 22, [4] = 20, [5] = 18, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    statuses = { [5] = 10, [9] = 10 },
    stats = { [3] = 129 },  -- vigor
    derived = { [1] = 654, [2] = 381 },  -- attack, defense
    drops = { [1] = { chance = 100, count = 1, item = items.pharax_idol } },
  },
  own_ai = function(self, battle, party, enemies)
    local step15

    step15 = function()
      if chance(81) then return attack(target.random_party()) end
      return guard()
    end

    if enemies.any_hp_at_most(1/2) then return move(moves.sacres_crystal_118, target.first_on_either_side()) end
    if battle.round_is(1) then
      if chance(31) then return move(moves.power_potion, target.random_enemy_unflagged()) end
      if chance(41) then return move(moves.speed_potion, target.self()) end
      return step15()
    end
    if battle.round_is(2) then
      if chance(41) then return move(moves.power_potion, target.random_enemy_unflagged()) end
      if chance(41) then return move(moves.speed_potion, target.self()) end
      return step15()
    end
    if battle.spirit_at_most(1/2) then
      if chance(21) then return move(moves.power_potion, target.random_enemy_unflagged()) end
      if chance(21) then return move(moves.speed_potion, target.self()) end
      return step15()
    end
    return attack(target.random_party())
  end,
})

patch.enemy(files.battle.ebinit123, 251, {
  stats = {
    hp = 3526,
    elements = { [1] = 17, [2] = 20, [3] = 22, [4] = 22, [5] = 20, [6] = 17 },  -- green, red, purple, blue, yellow, silver
    stats = { [5] = 245 },  -- quick
    derived = { [1] = 431 },  -- attack
  },
  own_ai = function(self, battle, party, enemies)
    if battle.round_is(1) then
      if chance(71) then return attack(target.party_least_hp()) end
      return move(moves.burst, target.random_party())
    end
    if battle.round_is(2) then
      if self.used_move_this_round() then return attack(target.party_least_hp()) end
      return move(moves.burst, target.random_party())
    end
    if self.used_move_this_round() then
      if chance(71) then return attack(target.party_least_hp()) end
      if chance(61) then return move(moves.burst, target.random_party()) end
      return guard()
    end
    if chance(61) then return attack(target.party_least_hp()) end
    return move(moves.burst, target.random_party())
  end,
})

patch.enemy(files.battle.ebinit124, 252, {
  stats = {
    hp = 4552,
    elements = { [1] = 17, [2] = 20, [3] = 22, [4] = 22, [5] = 20, [6] = 17 },  -- green, red, purple, blue, yellow, silver
    stats = { [5] = 275 },  -- quick
    derived = { [1] = 508 },  -- attack
  },
  own_ai = function(self, battle, party, enemies)
    if battle.round_is(1) then
      if chance(71) then return attack(target.party_least_hp()) end
      return move(moves.burst, target.random_party())
    end
    if battle.round_is(2) then
      if self.used_move_this_round() then return attack(target.party_least_hp()) end
      return move(moves.burst, target.random_party())
    end
    if self.used_move_this_round() then
      if chance(71) then return attack(target.party_least_hp()) end
      if chance(61) then return move(moves.burst, target.random_party()) end
      return guard()
    end
    if chance(61) then return attack(target.party_least_hp()) end
    return move(moves.burst, target.random_party())
  end,
})

patch.enemy(files.battle.ebinit126, 254, {
  stats = {
    exp = 700,
    gold = 600,
    hp = 2000,
    elements = { [1] = 18, [2] = 20, [3] = 18, [4] = 22, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [5] = 15 },
    stats = { [1] = 55, [2] = 188, [3] = 125, [4] = 60, [5] = 220 },  -- power, will, vigor, agile, quick
    derived = { [1] = 417, [2] = 212, [3] = 342 },  -- attack, defense, magic defense
    drops = { [1] = { chance = 5, count = 1, item = items.thermal_grease } },
  },
})

patch.enemy(files.battle.ecinit000, 0, {
  stats = {
    hp = 180,
    elements = { [1] = 18, [2] = 20, [3] = 18, [4] = 22, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    derived = { [1] = 38, [2] = 43 },  -- attack, defense
  },
})

patch.enemy(files.battle.ecinit001, 1, {
  stats = {
    rank = 15,
    gold = 3,
    hp = 155,
    elements = { [1] = 18, [2] = 20, [3] = 18, [4] = 22, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [3] = 10, [4] = 10, [5] = 10, [6] = 0 },
    stats = { [2] = 16, [3] = 12, [5] = 19 },  -- will, vigor, quick
    derived = { [1] = 36, [2] = 38, [3] = 38, [4] = 105 },  -- attack, defense, magic defense, hit
    drops = { [1] = { chance = 6, count = 1, item = items.sacri_crystal }, [2] = { chance = 1, count = 1, item = items.moonberry } },
  },
  own_ai = function(self, battle, party, enemies)
    local step3

    step3 = function()
      if chance(91) then return attack(target.random_party()) end
      return guard()
    end

    if self.used_healing_move(1) then return step3() end
    if enemies.any_hp_at_most(1/4) then
      if chance(51) then return move(moves.sacri_crystal_79, target.enemy_least_hp()) end
      return attack(target.random_party())
    end
    return step3()
  end,
})

patch.enemy(files.battle.ecinit002, 2, {
  stats = {
    rank = 15,
    exp = 28,
    gold = 123,
    hp = 604,
    elements = { [1] = 22, [2] = 18, [3] = 20, [4] = 20, [5] = 22, [6] = 18 },  -- green, red, purple, blue, yellow, silver
    statuses = { [2] = 9, [3] = 10, [4] = 10, [5] = 10, [9] = 11 },
    stats = { [2] = 30, [3] = 25, [4] = 5, [5] = 42 },  -- will, vigor, agile, quick
    derived = { [1] = 116, [2] = 51, [3] = 60 },  -- attack, defense, magic defense
    drops = { [1] = { chance = 3, count = 1, item = items.vidal_seed }, [2] = { chance = 1, count = 1, item = items.moonberry } },
  },
  ai = function(self, battle, party, enemies)
    local step4, step7

    step4 = function()
      if party.vyse_level_ahead_by(4) then
        if chance(41) then return run() end
        return step7()
      end
      return step7()
    end

    step7 = function()
      if self.used_move_this_round() then return attack(target.random_party()) end
      if chance(41) then return move(moves.laser, target.random_party()) end
      return attack(target.random_party())
    end

    if party.vyse_level_ahead_by(8) then
      if chance(81) then return run() end
      return step4()
    end
    return step4()
  end,
})

patch.enemy(files.battle.ecinit003, 3, {
  stats = {
    exp = 8,
    gold = 31,
    hp = 614,
    elements = { [1] = 22, [2] = 18, [3] = 22, [4] = 20, [5] = 18, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 20, [2] = 20, [3] = 20, [4] = 20, [5] = 20, [6] = 0, [9] = 20 },
    stats = { [1] = 4, [2] = 25, [3] = 5, [4] = 20, [5] = 20 },  -- power, will, vigor, agile, quick
    derived = { [1] = 65, [2] = 90, [3] = 50, [4] = 80 },  -- attack, defense, magic defense, hit
    drops = { [1] = { chance = 6, count = 1, item = items.maroccas_shell }, [2] = { chance = 1, count = 1, item = items.moonberry } },
  },
  ai = function(self, battle, party, enemies)
    local step4

    step4 = function()
      if self.hp_at_most(1/2) then return attack(target.first_on_party_side()) end
      if chance(81) then return attack(target.first_on_party_side()) end
      return guard()
    end

    if party.vyse_level_ahead_by(4) then
      if chance(61) then return run() end
      return step4()
    end
    return step4()
  end,
})

patch.enemy(files.battle.ecinit004, 4, {
  stats = {
    rank = 25,
    exp = 19,
    gold = 48,
    hp = 1157,
    elements = { [1] = 20, [2] = 22, [3] = 18, [4] = 18, [5] = 18, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 11, [2] = 10, [4] = 9, [5] = 9 },
    stats = { [1] = 6, [2] = 38, [3] = 33, [5] = 37 },  -- power, will, vigor, quick
    derived = { [1] = 91, [2] = 79, [3] = 72 },  -- attack, defense, magic defense
    drops = { [1] = { chance = 15, count = 1, item = items.throwing_blade }, [2] = { chance = 1, count = 1, item = items.moonberry } },
  },
  ai = function(self, battle, party, enemies)
    local step3, step5

    step3 = function()
      if self.cast_other_magic(2) then return step5() end
      if chance(21) then return magic(spells.panika, target.random_party_without_status(0x800)) end
      return step5()
    end

    step5 = function()
      if chance(31) then return move(moves.eerie_wail, target.random_party()) end
      if chance(21) then return guard() end
      return attack(target.random_party())
    end

    if self.cast_attack_magic(1) then return step3() end
    if chance(21) then return magic(spells.wevli, target.random_party()) end
    return step3()
  end,
})

patch.enemy(files.battle.ecinit007, 7, {
  stats = {
    exp = 35,
    gold = 54,
    hp = 1158,
    elements = { [1] = 18, [2] = 20, [3] = 18, [4] = 22, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 6, [2] = 6, [3] = 6, [4] = 6, [5] = 6, [6] = 18, [9] = 6 },
    stats = { [2] = 110, [3] = 47, [4] = 12, [5] = 60 },  -- will, vigor, agile, quick
    derived = { [1] = 110, [2] = 93, [3] = 156, [4] = 70, [5] = 10 },  -- attack, defense, magic defense, hit, dodge
    drops = { [1] = { chance = 50, count = 1, item = items.sacres_crystal } },
  },
  ai = function(self, battle, party, enemies)
    local step8

    step8 = function()
      if battle.round_at_least(5) then
        if chance(41) then return magic(spells.crystali, target.random_party()) end
        if chance(41) then return attack(target.first_on_party_side()) end
        if chance(41) then return move(moves.focus, target.self()) end
        if chance(51) then return magic(spells.sacri, target.enemy_best_magic()) end
        return guard()
      end
      if chance(51) then return magic(spells.crystali, target.random_party()) end
      if chance(61) then return attack(target.first_on_party_side()) end
      return guard()
    end

    if self.is_last_enemy() then return guard() end
    if self.cast_other_magic(1) then return step8() end
    if chance(41) then return magic(spells.increm, target.enemy_best_magic()) end
    if self.cast_healing_magic(2) then return step8() end
    if enemies.any_hp_at_most(1/4) then return magic(spells.sacri, target.enemy_least_hp()) end
    if battle.round_is(1) then return step8() end
    if chance(21) then return magic(spells.sacri, target.enemy_best_magic()) end
    return step8()
  end,
})

patch.enemy(files.battle.ecinit008, 8, {
  stats = {
    exp = 9,
    gold = 18,
    hp = 380,
    elements = { [1] = 22, [2] = 18, [3] = 22, [4] = 20, [5] = 18, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 22, [2] = 20, [3] = 20, [5] = 22, [6] = 0, [9] = 18 },
    stats = { [2] = 35, [3] = 19, [4] = 17, [5] = 40 },  -- will, vigor, agile, quick
    derived = { [1] = 77, [3] = 50, [4] = 85 },  -- attack, magic defense, hit
    drops = { [1] = { chance = 3, count = 1, item = items.curia_crystal }, [2] = { chance = 1, count = 1, item = items.moonberry } },
  },
  ai = function(self, battle, party, enemies)
    local step4, step9

    step4 = function()
      if self.hp_at_most(1/4) then
        if chance(41) then return run() end
        return step9()
      end
      if self.hurt_this_round() then
        if chance(81) then return attack(target.first_on_party_side()) end
        return guard()
      end
      return step9()
    end

    step9 = function()
      if chance(61) then return attack(target.first_on_party_side()) end
      if chance(61) then return guard() end
      return run()
    end

    if party.vyse_level_ahead_by(4) then
      if chance(81) then return run() end
      return step4()
    end
    return step4()
  end,
})

patch.enemy(files.battle.ecinit009, 9, {
  stats = {
    hp = 663,
    elements = { [1] = 18, [2] = 20, [3] = 22, [4] = 22, [5] = 20, [6] = 18 },  -- green, red, purple, blue, yellow, silver
    stats = { [2] = 42, [3] = 33, [4] = 20, [5] = 62 },  -- will, vigor, agile, quick
    derived = { [1] = 95, [2] = 95 },  -- attack, defense
  },
})

patch.enemy(files.battle.ecinit010, 10, {
  stats = {
    hp = 1257,
    elements = { [1] = 20, [2] = 22, [3] = 18, [4] = 18, [5] = 22, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    stats = { [2] = 46, [3] = 34, [5] = 44 },  -- will, vigor, quick
    derived = { [1] = 127 },  -- attack
    drops = { [1] = { chance = 15 } },
  },
})

patch.enemy(files.battle.ecinit011, 11, {
  stats = {
    exp = 205,
    hp = 2017,
    elements = { [1] = 20, [2] = 22, [3] = 20, [4] = 18, [5] = 18, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [4] = 8, [5] = 8, [6] = 18 },
    stats = { [2] = 160, [3] = 77, [5] = 80 },  -- will, vigor, quick
    derived = { [1] = 270, [2] = 214, [3] = 184 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.ecinit012, 12, {
  stats = {
    hp = 1191,
    elements = { [1] = 20, [2] = 22, [3] = 18, [4] = 18, [5] = 22, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 15, [4] = 15, [5] = 15, [9] = 15 },
    stats = { [2] = 100, [4] = 25, [5] = 143 },  -- will, agile, quick
    derived = { [1] = 166 },  -- attack
    drops = { [1] = { chance = 8 }, [2] = { chance = 15, item = items.ivy_band } },
  },
})

patch.enemy(files.battle.ecinit013, 13, {
  stats = {
    hp = 849,
    elements = { [1] = 22, [2] = 18, [3] = 22, [4] = 20, [5] = 18, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    stats = { [2] = 84, [3] = 44, [4] = 35, [5] = 99 },  -- will, vigor, agile, quick
    derived = { [1] = 159 },  -- attack
    drops = { [1] = { chance = 15 }, [2] = { chance = 15, item = items.eye_of_truth } },
  },
})

patch.enemy(files.battle.ecinit014, 14, {
  stats = {
    rank = 20,
    exp = 596,
    gold = 1898,
    hp = 3562,
    elements = { [1] = 18, [2] = 20, [3] = 22, [4] = 22, [5] = 20, [6] = 18 },  -- green, red, purple, blue, yellow, silver
    statuses = { [2] = 4, [3] = 4, [4] = 4, [5] = 4, [6] = 0, [9] = 4 },
    stats = { [1] = 16, [2] = 65, [3] = 57, [4] = 20, [5] = 81 },  -- power, will, vigor, agile, quick
    derived = { [1] = 177, [2] = 144, [3] = 85, [4] = 138, [5] = 20 },  -- attack, defense, magic defense, hit, dodge
    drops = { [1] = { chance = 10, count = 1, item = items.dexus_seed }, [2] = { chance = 33, count = 1, item = items.paranta_seed }, [3] = { chance = 50, count = 1, item = items.icyl_seed }, [4] = { chance = 100, count = 1, item = items.zaal_seed } },
  },
  ai = function(self, battle, party, enemies)
    if battle.round_is(1) then
      if chance(71) then return attack(target.party_least_hp()) end
      return move(moves.burst, target.random_party())
    end
    if battle.round_is(2) then
      if self.used_move_this_round() then return attack(target.party_least_hp()) end
      return move(moves.burst, target.random_party())
    end
    if self.used_move_this_round() then
      if chance(71) then return attack(target.party_least_hp()) end
      if chance(61) then return move(moves.burst, target.random_party()) end
      return guard()
    end
    if chance(31) then return attack(target.party_least_hp()) end
    return move(moves.burst, target.random_party())
  end,
})

patch.enemy(files.battle.ecinit015, 15, {
  stats = {
    rank = 5,
    exp = 4,
    gold = 15,
    hp = 330,
    elements = { [1] = 20, [2] = 22, [3] = 18, [4] = 18, [5] = 22, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    statuses = { [2] = 10, [4] = 9, [5] = 9, [6] = 0, [9] = 11 },
    stats = { [1] = 4, [2] = 35, [3] = 64, [4] = 5, [5] = 36 },  -- power, will, vigor, agile, quick
    derived = { [1] = 80, [2] = 64, [3] = 64, [5] = 15 },  -- attack, defense, magic defense, dodge
    drops = { [1] = { chance = 3, count = 1, item = items.sacri_crystal }, [2] = { chance = 1, count = 1, item = items.moonberry } },
  },
  ai = function(self, battle, party, enemies)
    local step4, step7

    step4 = function()
      if self.hp_full() then return step7() end
      if self.used_absorb_move(1) then return step7() end
      if chance(91) then return move(moves.hp_absorb_210, target.party_most_hp()) end
      return step7()
    end

    step7 = function()
      if party.any_at_least_away(45) then
        if chance(71) then return attack(target.first_on_party_side()) end
        if chance(81) then return move(moves.hp_absorb_210, target.party_most_hp()) end
        return guard()
      end
      if chance(71) then return attack(target.first_on_party_side()) end
      if chance(81) then return run() end
      return guard()
    end

    if party.vyse_level_ahead_by(4) then
      if chance(81) then return run() end
      return step4()
    end
    return step4()
  end,
})

patch.enemy(files.battle.ecinit016, 16, {
  stats = {
    rank = 15,
    hp = 1850,
    elements = { [1] = 20, [2] = 22, [3] = 20, [4] = 18, [5] = 18, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    stats = { [2] = 152, [3] = 103, [5] = 155 },  -- will, vigor, quick
    derived = { [1] = 336, [2] = 252, [3] = 236, [4] = 85 },  -- attack, defense, magic defense, hit
  },
})

patch.enemy(files.battle.ecinit017, 17, {
  stats = {
    hp = 569,
    elements = { [1] = 20, [2] = 22, [3] = 20, [4] = 18, [5] = 18, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [4] = 15, [5] = 15 },
    stats = { [2] = 55, [5] = 90 },  -- will, quick
    derived = { [1] = 108 },  -- attack
  },
})

patch.enemy(files.battle.ecinit018, 18, {
  stats = {
    rank = 10,
    exp = 26,
    gold = 30,
    hp = 749,
    elements = { [1] = 22, [2] = 18, [3] = 22, [4] = 20, [5] = 18, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 11, [2] = 10, [4] = 10, [5] = 18, [6] = 0, [9] = 9 },
    stats = { [2] = 35, [3] = 29, [5] = 39 },  -- will, vigor, quick
    derived = { [1] = 99, [2] = 88, [3] = 88, [4] = 85, [5] = 25 },  -- attack, defense, magic defense, hit, dodge
    drops = { [1] = { chance = 3, count = 1, item = items.throkryns_scale }, [2] = { chance = 1, count = 1, item = items.moonberry } },
  },
  ai = function(self, battle, party, enemies)
    local step4, step8

    step4 = function()
      if self.take_charged() then return move(moves.needle_storm, target.random_party()) end
      if battle.round_is(1) then
        if chance(51) then return move(moves.gather_strength, target.self()) end
        return step8()
      end
      return step8()
    end

    step8 = function()
      if chance(71) then return attack(target.random_party()) end
      if chance(71) then return guard() end
      return run()
    end

    if party.vyse_level_ahead_by(4) then
      if chance(41) then return run() end
      return step4()
    end
    return step4()
  end,
})

patch.enemy(files.battle.ecinit019, 19, {
  stats = {
    rank = 25,
    exp = 49,
    gold = 44,
    hp = 746,
    elements = { [1] = 20, [2] = 22, [3] = 20, [4] = 18, [5] = 18, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 20, [2] = 20, [3] = 20, [4] = 18, [5] = 18, [9] = 22 },
    stats = { [1] = 7, [2] = 46, [3] = 30, [4] = 25, [5] = 45 },  -- power, will, vigor, agile, quick
    derived = { [1] = 97, [2] = 115, [3] = 69, [4] = 95, [5] = 15 },  -- attack, defense, magic defense, hit, dodge
    drops = { [1] = { chance = 15, count = 1, item = items.revered_voice }, [2] = { chance = 1, count = 1, item = items.moonberry } },
  },
  ai = function(self, battle, party, enemies)
    local step4

    step4 = function()
      if chance(11) then return run() end
      if chance(11) then return guard() end
      return attack(target.first_on_party_side())
    end

    if party.vyse_level_ahead_by(8) then
      if chance(41) then return run() end
      return step4()
    end
    return step4()
  end,
})

patch.enemy(files.battle.ecinit020, 20, {
  stats = {
    hp = 1527,
    elements = { [1] = 22, [2] = 18, [3] = 22, [4] = 20, [5] = 18, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    statuses = { [3] = 15, [5] = 10, [9] = 5 },
    stats = { [2] = 120, [5] = 157 },  -- will, quick
    derived = { [1] = 246, [3] = 171, [5] = 20 },  -- attack, magic defense, dodge
    drops = { [1] = { chance = 10 }, [2] = { chance = 10 } },
  },
})

patch.enemy(files.battle.ecinit021, 21, {
  stats = {
    hp = 1457,
    elements = { [1] = 20, [2] = 22, [3] = 18, [4] = 18, [5] = 22, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    statuses = { [4] = 6, [5] = 18, [6] = 6, [9] = 10 },
    stats = { [2] = 160 },  -- will
    derived = { [1] = 261, [2] = 246, [3] = 246 },  -- attack, defense, magic defense
    drops = { [1] = { chance = 15, item = items.eye_of_truth } },
  },
})

patch.enemy(files.battle.ecinit022, 22, {
  stats = {
    hp = 1451,
    elements = { [1] = 20, [2] = 22, [3] = 18, [4] = 18, [5] = 22, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    statuses = { [4] = 5, [5] = 5, [9] = 15 },
    stats = { [2] = 147, [3] = 70, [5] = 133 },  -- will, vigor, quick
    derived = { [1] = 273, [5] = 14 },  -- attack, dodge
    drops = { [1] = { chance = 5 } },
  },
})

patch.enemy(files.battle.ecinit023, 23, {
  stats = {
    hp = 806,
    elements = { [1] = 20, [2] = 22, [3] = 18, [4] = 18, [5] = 22, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    statuses = { [9] = 18 },
    stats = { [3] = 33, [5] = 83 },  -- vigor, quick
    derived = { [1] = 125 },  -- attack
    drops = { [1] = { chance = 5 } },
  },
})

patch.enemy(files.battle.ecinit024, 24, {
  stats = {
    hp = 1555,
    elements = { [1] = 18, [2] = 20, [3] = 22, [4] = 22, [5] = 20, [6] = 18 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10 },
    stats = { [2] = 65, [3] = 65 },  -- will, vigor
    derived = { [1] = 198, [2] = 250, [3] = 175 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.ecinit025, 25, {
  stats = {
    hp = 1076,
    elements = { [1] = 18, [2] = 20, [3] = 22, [4] = 22, [5] = 20, [6] = 18 },  -- green, red, purple, blue, yellow, silver
    statuses = { [4] = 15 },
    stats = { [2] = 90, [3] = 55, [4] = 15, [5] = 65 },  -- will, vigor, agile, quick
    derived = { [1] = 172, [2] = 164 },  -- attack, defense
    drops = { [1] = { chance = 8 } },
  },
})

patch.enemy(files.battle.ecinit026, 26, {
  stats = {
    exp = 103,
    hp = 1430,
    elements = { [1] = 18, [2] = 20, [3] = 22, [4] = 22, [5] = 20, [6] = 18 },  -- green, red, purple, blue, yellow, silver
    statuses = { [3] = 5, [4] = 15, [5] = 5 },
    stats = { [2] = 96, [3] = 74, [5] = 166 },  -- will, vigor, quick
    derived = { [1] = 261, [2] = 214, [3] = 184 },  -- attack, defense, magic defense
    drops = { [1] = { chance = 3 } },
  },
})

patch.enemy(files.battle.ecinit027, 27, {
  stats = {
    rank = 20,
    gold = 74,
    hp = 1031,
    elements = { [1] = 22, [2] = 18, [3] = 22, [4] = 20, [5] = 18, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    stats = { [2] = 80, [3] = 54 },  -- will, vigor
    derived = { [1] = 155 },  -- attack
    drops = { [1] = { chance = 15 } },
  },
})

patch.enemy(files.battle.ecinit028, 28, {
  stats = {
    hp = 1603,
    elements = { [1] = 20, [2] = 22, [3] = 18, [4] = 18, [5] = 22, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    stats = { [2] = 66, [3] = 46 },  -- will, vigor
    derived = { [1] = 183, [2] = 174 },  -- attack, defense
    drops = { [1] = { chance = 10 } },
  },
})

patch.enemy(files.battle.ecinit029, 29, {
  stats = {
    hp = 55,
    elements = { [1] = 12, [2] = 9, [5] = 12 },  -- green, red, yellow
    derived = { [1] = 72, [3] = 104, [5] = 120 },  -- attack, magic defense, dodge
  },
})

patch.enemy(files.battle.ecinit030, 30, {
  stats = {
    hp = 182,
    elements = { [2] = 10, [3] = 11, [6] = 9 },  -- red, purple, silver
    derived = { [3] = 300, [5] = 120 },  -- magic defense, dodge
  },
})

patch.enemy(files.battle.ecinit031, 31, {
  stats = {
    hp = 1957,
    elements = { [1] = 22, [2] = 18, [3] = 22, [4] = 20, [5] = 18, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    stats = { [2] = 130, [3] = 100, [4] = 15, [5] = 133 },  -- will, vigor, agile, quick
    derived = { [1] = 306, [2] = 171 },  -- attack, defense
    drops = { [1] = { chance = 15 } },
  },
})

patch.enemy(files.battle.ecinit032, 32, {
  stats = {
    hp = 1688,
    elements = { [1] = 18, [2] = 20, [3] = 18, [4] = 22, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    stats = { [2] = 110, [3] = 86, [5] = 113 },  -- will, vigor, quick
    derived = { [1] = 246, [2] = 238 },  -- attack, defense
  },
})

patch.enemy(files.battle.ecinit033, 33, {
  stats = {
    rank = 18,
    hp = 2317,
    elements = { [1] = 20, [2] = 22, [3] = 18, [4] = 18, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 6, [4] = 6, [5] = 6, [9] = 18 },
    stats = { [2] = 110, [3] = 69, [5] = 81 },  -- will, vigor, quick
    derived = { [1] = 320, [2] = 169 },  -- attack, defense
    drops = { [1] = { chance = 20 } },
  },
})

patch.enemy(files.battle.ecinit034, 34, {
  stats = {
    hp = 553,
    elements = { [1] = 13, [2] = 17, [3] = 10, [4] = 10, [5] = 13, [6] = 17 },  -- green, red, purple, blue, yellow, silver
    statuses = { [4] = 10, [5] = 10, [9] = 12 },
    stats = { [3] = 36, [5] = 39 },  -- vigor, quick
    drops = { [1] = { chance = 15 } },
  },
})

patch.enemy(files.battle.ecinit035, 35, {
  stats = {
    rank = 35,
    exp = 350,
    hp = 2200,
    elements = { [1] = 18, [2] = 20, [3] = 22, [4] = 22, [5] = 20, [6] = 18 },  -- green, red, purple, blue, yellow, silver
    statuses = { [4] = 6, [5] = 18, [6] = 6, [9] = 12 },
    stats = { [2] = 117, [3] = 104, [5] = 116 },  -- will, vigor, quick
    derived = { [1] = 285, [2] = 212, [3] = 222 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.ecinit036, 36, {
  stats = {
    rank = 25,
    hp = 1387,
    elements = { [1] = 20, [2] = 22, [3] = 18, [4] = 18, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 15, [2] = 10, [3] = 18, [4] = 18, [5] = 6, [9] = 6 },
    stats = { [2] = 75, [5] = 91 },  -- will, quick
    derived = { [1] = 184, [2] = 200 },  -- attack, defense
    drops = { [1] = { chance = 6 } },
  },
})

patch.enemy(files.battle.ecinit037, 37, {
  stats = {
    rank = 25,
    exp = 540,
    hp = 2655,
    elements = { [1] = 20, [2] = 22, [3] = 18, [4] = 18, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [4] = 18, [5] = 6, [9] = 8 },
    stats = { [2] = 156, [3] = 73, [5] = 200 },  -- will, vigor, quick
    derived = { [1] = 360 },  -- attack
  },
})

patch.enemy(files.battle.ecinit038, 38, {
  stats = {
    gold = 300,
    hp = 5433,
    elements = { [1] = 20, [2] = 22, [3] = 18, [4] = 18, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 15, [2] = 6, [3] = 6, [4] = 6, [5] = 15, [9] = 15 },
    stats = { [2] = 116, [3] = 126 },  -- will, vigor
    derived = { [1] = 320, [2] = 222, [3] = 142 },  -- attack, defense, magic defense
    drops = { [1] = { chance = 20 } },
  },
})

patch.enemy(files.battle.ecinit039, 39, {
  stats = {
    hp = 1385,
    elements = { [1] = 15, [2] = 20, [3] = 14, [4] = 14, [5] = 14, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    statuses = { [4] = 10, [5] = 10, [9] = 10 },
    stats = { [2] = 116, [3] = 106 },  -- will, vigor
    derived = { [1] = 266, [2] = 250 },  -- attack, defense
    drops = { [1] = { chance = 5 } },
  },
})

patch.enemy(files.battle.ecinit040, 40, {
  stats = {
    rank = 30,
    hp = 2017,
    elements = { [1] = 22, [2] = 18, [3] = 22, [4] = 20, [5] = 18, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10, [5] = 18, [9] = 10 },
    stats = { [2] = 83, [3] = 105, [5] = 84 },  -- will, vigor, quick
    derived = { [1] = 283, [2] = 185 },  -- attack, defense
  },
})

patch.enemy(files.battle.ecinit041, 41, {
  stats = {
    hp = 276,
    elements = { [5] = 10, [6] = 11 },  -- yellow, silver
    statuses = { [1] = 10, [4] = 10, [5] = 10 },
    derived = { [3] = 380, [5] = 120 },  -- magic defense, dodge
    drops = { [1] = { chance = 7 } },
  },
})

patch.enemy(files.battle.ecinit042, 42, {
  stats = {
    exp = 1,
    elements = { [5] = 10, [6] = 20 },  -- yellow, silver
  },
})

patch.enemy(files.battle.ecinit043, 43, {
  stats = {
    rank = 15,
    exp = 640,
    hp = 2201,
    elements = { [1] = 22, [2] = 18, [3] = 22, [4] = 20, [5] = 18, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    statuses = { [4] = 18, [5] = 10, [9] = 6 },
    stats = { [2] = 128 },  -- will
    derived = { [1] = 304, [2] = 264, [3] = 264 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.ecinit044, 44, {
  stats = {
    rank = 25,
    hp = 1858,
    elements = { [1] = 20, [2] = 22, [3] = 18, [4] = 18, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    stats = { [2] = 134, [3] = 90, [4] = 25, [5] = 185 },  -- will, vigor, agile, quick
    derived = { [1] = 337 },  -- attack
  },
})

patch.enemy(files.battle.ecinit045, 45, {
  stats = {
    rank = 20,
    hp = 2285,
    elements = { [1] = 20, [2] = 22, [3] = 18, [4] = 18, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [3] = 15, [4] = 5, [6] = 5 },
    stats = { [2] = 152, [3] = 100 },  -- will, vigor
    derived = { [1] = 330, [2] = 234, [3] = 276 },  -- attack, defense, magic defense
    drops = { [1] = { chance = 6 } },
  },
})

patch.enemy(files.battle.ecinit046, 46, {
  stats = {
    hp = 3849,
    elements = { [1] = 22, [2] = 18, [3] = 22, [4] = 20, [5] = 18, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    statuses = { [5] = 16, [9] = 10 },
    stats = { [2] = 175, [5] = 186 },  -- will, quick
    derived = { [1] = 392, [2] = 157, [3] = 307 },  -- attack, defense, magic defense
    drops = { [1] = { chance = 10 } },
  },
})

patch.enemy(files.battle.ecinit047, 47, {
  stats = {
    rank = 20,
    hp = 1008,
    elements = { [1] = 20, [2] = 22, [3] = 18, [4] = 18, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10, [4] = 10, [5] = 10, [9] = 12 },
    stats = { [2] = 118, [5] = 83 },  -- will, quick
    derived = { [1] = 196, [2] = 188 },  -- attack, defense
    drops = { [1] = { chance = 10 } },
  },
})

patch.enemy(files.battle.ecinit048, 48, {
  stats = {
    rank = 35,
    hp = 1553,
    elements = { [1] = 18, [2] = 20, [3] = 18, [4] = 22, [5] = 18, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [4] = 6, [5] = 18, [9] = 6 },
    derived = { [1] = 244, [2] = 241 },  -- attack, defense
    drops = { [1] = { chance = 5 } },
  },
})

patch.enemy(files.battle.ecinit049, 49, {
  stats = {
    rank = 15,
    exp = 881,
    gold = 150,
    hp = 1807,
    elements = { [1] = 20, [2] = 22, [3] = 18, [4] = 18, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [4] = 6, [5] = 18, [6] = 6 },
    stats = { [2] = 148, [3] = 98, [4] = 35, [5] = 189 },  -- will, vigor, agile, quick
    derived = { [1] = 314, [2] = 224 },  -- attack, defense
    drops = { [1] = { chance = 8 } },
  },
})

patch.enemy(files.battle.ecinit050, 50, {
  stats = {
    rank = 25,
    hp = 2045,
    elements = { [1] = 22, [2] = 18, [3] = 22, [4] = 20, [5] = 18, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    statuses = { [2] = 10, [3] = 0, [4] = 6, [5] = 10, [9] = 18 },
    stats = { [2] = 136, [3] = 49 },  -- will, vigor
    derived = { [1] = 300, [2] = 330, [3] = 158, [5] = 15 },  -- attack, defense, magic defense, dodge
    drops = { [1] = { chance = 8 } },
  },
})

patch.enemy(files.battle.ecinit051, 51, {
  stats = {
    rank = 35,
    exp = 2122,
    hp = 2881,
    elements = { [1] = 20, [2] = 22, [3] = 18, [4] = 18, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [4] = 10 },
    stats = { [2] = 178, [3] = 124, [5] = 130 },  -- will, vigor, quick
    derived = { [1] = 364, [2] = 298, [3] = 228 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.ecinit052, 52, {
  stats = {
    rank = 15,
    exp = 600,
    gold = 300,
    hp = 3617,
    elements = { [1] = 22, [2] = 18, [3] = 22, [4] = 20, [5] = 18, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    statuses = { [5] = 6, [6] = 6, [9] = 18 },
    stats = { [2] = 162, [3] = 90, [5] = 195 },  -- will, vigor, quick
    derived = { [1] = 460, [2] = 240, [3] = 210, [5] = 15 },  -- attack, defense, magic defense, dodge
  },
})

patch.enemy(files.battle.ecinit053, 53, {
  stats = {
    rank = 15,
    exp = 600,
    gold = 300,
    hp = 3900,
    elements = { [1] = 22, [2] = 18, [3] = 22, [4] = 20, [5] = 18, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    statuses = { [4] = 18, [5] = 10, [6] = 6, [9] = 6 },
    stats = { [2] = 172, [3] = 90, [5] = 165 },  -- will, vigor, quick
    derived = { [1] = 382, [2] = 285, [3] = 235, [5] = 15 },  -- attack, defense, magic defense, dodge
  },
})

patch.enemy(files.battle.ecinit054, 54, {
  stats = {
    exp = 100,
    gold = 1500,
    hp = 1205,
    elements = { [1] = 20, [2] = 22, [3] = 18, [4] = 18, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [4] = 18, [5] = 10, [9] = 10 },
    stats = { [4] = 35 },  -- agile
    derived = { [1] = 266, [3] = 608 },  -- attack, magic defense
    drops = { [1] = { chance = 8 } },
  },
})

patch.enemy(files.battle.ecinit055, 55, {
  stats = {
    exp = 1150,
    hp = 4022,
    elements = { [1] = 18, [2] = 22, [3] = 18, [4] = 18, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [4] = 6, [5] = 6, [9] = 18 },
    stats = { [2] = 165, [3] = 112, [5] = 120 },  -- will, vigor, quick
    derived = { [1] = 460, [2] = 270, [3] = 211 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.ecinit056, 56, {
  stats = {
    rank = 15,
    exp = 1800,
    gold = 700,
    hp = 4000,
    elements = { [1] = 18, [2] = 20, [3] = 18, [4] = 22, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10, [2] = 0, [3] = 6, [4] = 6, [5] = 12, [6] = 18, [9] = 6 },
    stats = { [2] = 620, [3] = 133, [5] = 230 },  -- will, vigor, quick
    derived = { [1] = 400, [2] = 330, [3] = 420, [4] = 90 },  -- attack, defense, magic defense, hit
    drops = { [1] = { chance = 6 } },
  },
})

patch.enemy(files.battle.ecinit057, 57, {
  stats = {
    rank = 25,
    exp = 550,
    gold = 250,
    hp = 2577,
    elements = { [1] = 18, [2] = 20, [3] = 22, [4] = 22, [5] = 20, [6] = 18 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 15, [3] = 6, [4] = 6, [5] = 20, [6] = 6 },
    stats = { [2] = 187, [3] = 110, [4] = 15, [5] = 135 },  -- will, vigor, agile, quick
    derived = { [1] = 357, [2] = 292, [5] = 15 },  -- attack, defense, dodge
    drops = { [1] = { chance = 8 } },
  },
})

patch.enemy(files.battle.ecinit058, 58, {
  stats = {
    hp = 382,
    statuses = { [9] = 10 },
    derived = { [3] = 600, [5] = 120 },  -- magic defense, dodge
    drops = { [1] = { chance = 8 } },
  },
})

patch.enemy(files.battle.ecinit059, 59, {
  stats = {
    exp = 825,
    hp = 3662,
    elements = { [1] = 22, [2] = 18, [3] = 22, [4] = 20, [5] = 18, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    statuses = { [3] = 6, [4] = 6, [5] = 10, [9] = 18 },
    derived = { [1] = 430, [2] = 400, [3] = 312 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.ecinit060, 60, {
  stats = {
    hp = 3383,
    elements = { [1] = 22, [2] = 18, [3] = 22, [4] = 20, [5] = 18, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    statuses = { [9] = 10 },
    stats = { [2] = 132, [3] = 104, [5] = 158 },  -- will, vigor, quick
    derived = { [1] = 395, [2] = 330, [3] = 254 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.ecinit061, 61, {
  stats = {
    rank = 20,
    hp = 2077,
    elements = { [1] = 20, [2] = 22, [3] = 18, [4] = 18, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [4] = 18, [5] = 6, [6] = 6, [9] = 10 },
    stats = { [2] = 138, [3] = 115, [4] = 25, [5] = 142 },  -- will, vigor, agile, quick
    derived = { [1] = 316, [2] = 276 },  -- attack, defense
    drops = { [1] = { chance = 3 } },
  },
})

patch.enemy(files.battle.ecinit062, 62, {
  stats = {
    rank = 35,
    exp = 1800,
    gold = 700,
    hp = 4800,
    elements = { [1] = 18, [2] = 20, [3] = 18, [4] = 22, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 11, [4] = 18, [5] = 18, [6] = 6 },
    stats = { [2] = 500, [3] = 180, [5] = 225 },  -- will, vigor, quick
    derived = { [1] = 540, [2] = 410, [3] = 320 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.ecinit063, 63, {
  stats = {
    hp = 2466,
    elements = { [1] = 20, [2] = 22, [3] = 18, [4] = 18, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10, [4] = 10, [5] = 10, [9] = 15 },
    stats = { [2] = 150, [5] = 148 },  -- will, quick
    derived = { [1] = 307, [3] = 224 },  -- attack, magic defense
  },
})

patch.enemy(files.battle.ecinit064, 64, {
  stats = {
    hp = 882,
    elements = { [1] = 20, [2] = 22, [3] = 18, [4] = 18, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    derived = { [1] = 150, [2] = 200, [3] = 180 },  -- attack, defense, magic defense
    drops = { [1] = { chance = 5 } },
  },
})

patch.enemy(files.battle.ecinit065, 65, {
  stats = {
    rank = 15,
    hp = 4227,
    elements = { [1] = 18, [2] = 20, [3] = 22, [4] = 22, [5] = 20, [6] = 18 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 5, [3] = 18, [4] = 10, [5] = 6, [6] = 6, [9] = 6 },
    stats = { [5] = 143 },  -- quick
    derived = { [1] = 424 },  -- attack
    drops = { [1] = { chance = 5 } },
  },
})

patch.enemy(files.battle.ecinit066, 66, {
  stats = {
    exp = 1000,
    hp = 4161,
    elements = { [1] = 20, [2] = 22, [3] = 18, [4] = 18, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [4] = 10, [5] = 6, [6] = 18 },
    stats = { [2] = 348, [3] = 108, [5] = 143 },  -- will, vigor, quick
    derived = { [1] = 500, [2] = 288 },  -- attack, defense
    drops = { [1] = { chance = 5 } },
  },
})

patch.enemy(files.battle.ecinit067, 67, {
  stats = {
    hp = 5057,
    elements = { [1] = 22, [2] = 18, [3] = 22, [4] = 20, [5] = 18, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    statuses = { [5] = 18, [9] = 10 },
    stats = { [2] = 141, [3] = 131, [5] = 153 },  -- will, vigor, quick
    derived = { [1] = 540, [2] = 303 },  -- attack, defense
    drops = { [1] = { chance = 3 } },
  },
})

patch.enemy(files.battle.ecinit068, 68, {
  stats = {
    exp = 800,
    hp = 2888,
    elements = { [1] = 20, [2] = 22, [3] = 18, [4] = 18, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [3] = 15, [4] = 6, [5] = 6, [9] = 6 },
    stats = { [5] = 229 },  -- quick
    derived = { [1] = 452 },  -- attack
    drops = { [1] = { chance = 10 } },
  },
})

patch.enemy(files.battle.ecinit069, 69, {
  stats = {
    hp = 4015,
    elements = { [1] = 18, [2] = 20, [3] = 18, [4] = 22, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [4] = 6, [5] = 6, [9] = 18 },
    stats = { [2] = 144, [3] = 129, [5] = 192 },  -- will, vigor, quick
    derived = { [1] = 650, [2] = 440 },  -- attack, defense
  },
})

patch.enemy(files.battle.ecinit070, 70, {
  stats = {
    exp = 3000,
    gold = 2000,
    hp = 10550,
    elements = { [1] = 18, [2] = 20, [3] = 22, [4] = 22, [5] = 20, [6] = 18 },  -- green, red, purple, blue, yellow, silver
    statuses = { [4] = 6, [5] = 10, [9] = 18 },
    stats = { [2] = 154, [3] = 137, [5] = 180 },  -- will, vigor, quick
    derived = { [1] = 650, [2] = 450 },  -- attack, defense
  },
})

patch.enemy(files.battle.ecinit071, 71, {
  stats = {
    hp = 3689,
    elements = { [1] = 22, [2] = 18, [3] = 22, [4] = 20, [5] = 18, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    statuses = { [5] = 15 },
    stats = { [2] = 132, [3] = 124, [5] = 193 },  -- will, vigor, quick
    derived = { [1] = 377, [2] = 300 },  -- attack, defense
  },
})

patch.enemy(files.battle.ecinit072, 72, {
  stats = {
    exp = 25,
    hp = 884,
    elements = { [1] = 18, [2] = 20, [3] = 18, [4] = 22, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [4] = 15 },
    stats = { [2] = 85, [3] = 56, [5] = 67 },  -- will, vigor, quick
    derived = { [1] = 156, [2] = 140 },  -- attack, defense
  },
})

patch.enemy(files.battle.ecinit073, 73, {
  stats = {
    hp = 1495,
    elements = { [1] = 18, [2] = 20, [3] = 18, [4] = 22, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [4] = 10, [5] = 6, [6] = 18, [9] = 6 },
    stats = { [2] = 128, [3] = 95, [5] = 96 },  -- will, vigor, quick
    derived = { [1] = 196, [2] = 178 },  -- attack, defense
  },
})

patch.enemy(files.battle.ecinit074, 74, {
  stats = {
    rank = 15,
    exp = 3000,
    hp = 6345,
    elements = { [1] = 20, [2] = 22, [3] = 18, [4] = 18, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 11, [4] = 10, [5] = 6, [6] = 18, [9] = 6 },
    stats = { [2] = 400, [5] = 130 },  -- will, quick
    derived = { [1] = 530, [2] = 405, [3] = 305 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.ecinit075, 75, {
  stats = {
    exp = 284,
    hp = 1507,
    elements = { [1] = 18, [2] = 20, [3] = 18, [4] = 22, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [3] = 6, [4] = 10, [6] = 6, [9] = 12 },
    stats = { [5] = 103 },  -- quick
    derived = { [2] = 333, [3] = 333 },  -- defense, magic defense
  },
})

patch.enemy(files.battle.ecinit076, 76, {
  stats = {
    rank = 35,
    exp = 1800,
    gold = 700,
    hp = 4500,
    elements = { [1] = 18, [2] = 20, [3] = 18, [4] = 22, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [2] = 6, [4] = 0, [5] = 12, [9] = 18 },
    stats = { [2] = 160, [3] = 140, [5] = 200 },  -- will, vigor, quick
    derived = { [1] = 880, [2] = 500, [3] = 250, [4] = 90, [5] = 20 },  -- attack, defense, magic defense, hit, dodge
    drops = { [1] = { chance = 10 } },
  },
})

patch.enemy(files.battle.ecinit077, 77, {
  stats = {
    exp = 8000,
    gold = 2800,
    hp = 15669,
    elements = { [1] = 22, [2] = 18, [3] = 20, [4] = 20, [5] = 22, [6] = 18 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 15, [2] = 4, [3] = 6, [4] = 6, [5] = 10, [9] = 18 },
    stats = { [1] = 49, [2] = 400, [3] = 270, [5] = 210 },  -- power, will, vigor, quick
    derived = { [1] = 750, [2] = 500, [3] = 308 },  -- attack, defense, magic defense
    drops = { [1] = { chance = 8 } },
  },
})

patch.enemy(files.battle.ecinit078, 78, {
  stats = {
    rank = 20,
    exp = 900,
    gold = 600,
    hp = 4594,
    elements = { [1] = 22, [2] = 18, [3] = 20, [4] = 20, [5] = 22, [6] = 18 },  -- green, red, purple, blue, yellow, silver
    statuses = { [4] = 6, [9] = 15 },
    stats = { [1] = 49 },  -- power
    derived = { [1] = 700 },  -- attack
    drops = { [1] = { chance = 5 } },
  },
}, { here = true })

patch.enemy(files.battle.ecinit079, 79, {
  stats = {
    exp = 2800,
    gold = 2000,
    hp = 9500,
    elements = { [1] = 22, [2] = 18, [3] = 20, [4] = 20, [5] = 22, [6] = 18 },  -- green, red, purple, blue, yellow, silver
    statuses = { [4] = 16, [5] = 16, [9] = 12 },
    stats = { [1] = 49, [2] = 230, [3] = 240 },  -- power, will, vigor
    derived = { [1] = 700 },  -- attack
    drops = { [1] = { chance = 5 } },
  },
}, { here = true })

patch.enemy(files.battle.ecinit080, 80, {
  stats = {
    exp = 10000,
    gold = 3000,
    hp = 26193,
    elements = { [1] = 22, [2] = 18, [3] = 20, [4] = 20, [5] = 22, [6] = 18 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 15, [2] = 0, [3] = 0, [4] = 6, [5] = 6, [9] = 18 },
    stats = { [1] = 49, [2] = 300, [3] = 250, [5] = 250 },  -- power, will, vigor, quick
    derived = { [1] = 800, [2] = 360, [3] = 360 },  -- attack, defense, magic defense
    drops = { [1] = { chance = 15 } },
  },
})

patch.enemy(files.battle.ecinit081, 81, {
  stats = {
    rank = 30,
    exp = 3000,
    hp = 8050,
    elements = { [1] = 20, [2] = 22, [3] = 18, [4] = 18, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10, [2] = 6, [3] = 6, [4] = 6, [5] = 18, [9] = 12 },
    stats = { [5] = 110 },  -- quick
    derived = { [1] = 575, [2] = 346, [3] = 300 },  -- attack, defense, magic defense
    drops = { [1] = { chance = 15 } },
  },
})

patch.enemy(files.battle.ecinit082, 82, {
  stats = {
    rank = 35,
    hp = 9545,
    elements = { [1] = 20, [2] = 22, [3] = 18, [4] = 18, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10, [2] = 0, [3] = 6, [4] = 0, [5] = 16, [9] = 18 },
    stats = { [2] = 143, [3] = 174, [5] = 208 },  -- will, vigor, quick
    derived = { [1] = 600, [2] = 378 },  -- attack, defense
  },
})

patch.enemy(files.battle.ecinit083, 83, {
  stats = {
    exp = 6000,
    gold = 3000,
    hp = 14821,
    elements = { [1] = 20, [2] = 22, [3] = 18, [4] = 18, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10, [3] = 0, [4] = 0, [5] = 4, [6] = 18, [9] = 18 },
    stats = { [2] = 506, [3] = 350, [5] = 205 },  -- will, vigor, quick
    derived = { [1] = 800, [2] = 478 },  -- attack, defense
    drops = { [1] = { chance = 10 } },
  },
})

patch.enemy(files.battle.ecinit084, 84, {
  stats = {
    exp = 650,
    hp = 3778,
    elements = { [1] = 20, [2] = 22, [3] = 18, [4] = 18, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [2] = 10, [3] = 5, [4] = 18, [5] = 0, [6] = 10, [9] = 0 },
    stats = { [2] = 320, [3] = 138, [5] = 190 },  -- will, vigor, quick
    derived = { [1] = 440, [2] = 326 },  -- attack, defense
  },
})

patch.enemy(files.battle.ecinit085, 85, {
  stats = {
    rank = 15,
    hp = 1143,
    elements = { [1] = 20, [2] = 22, [3] = 18, [4] = 18, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    stats = { [2] = 136, [3] = 55, [4] = 35 },  -- will, vigor, agile
    derived = { [1] = 352, [3] = 552 },  -- attack, magic defense
    drops = { [1] = { chance = 10 } },
  },
})

patch.enemy(files.battle.ecinit086, 86, {
  stats = {
    hp = 1509,
    elements = { [1] = 20, [2] = 22, [3] = 18, [4] = 18, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    stats = { [2] = 146, [5] = 136 },  -- will, quick
    derived = { [1] = 234 },  -- attack
  },
})

patch.enemy(files.battle.ecinit087, 87, {
  stats = {
    hp = 2963,
    elements = { [1] = 22, [2] = 18, [3] = 22, [4] = 20, [5] = 18, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    stats = { [2] = 185, [5] = 154 },  -- will, quick
    derived = { [1] = 332, [3] = 358 },  -- attack, magic defense
    drops = { [1] = { chance = 10 } },
  },
})

patch.enemy(files.battle.ecinit088, 88, {
  stats = {
    hp = 1647,
    elements = { [1] = 20, [2] = 22, [3] = 18, [4] = 18, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    stats = { [2] = 133, [5] = 122 },  -- will, quick
    derived = { [1] = 279 },  -- attack
    drops = { [1] = { chance = 15 } },
  },
})

patch.enemy(files.battle.ecinit089, 89, {
  stats = {
    hp = 434,
    elements = { [1] = 20, [2] = 22, [3] = 18, [4] = 18, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    derived = { [3] = 700, [5] = 120 },  -- magic defense, dodge
    drops = { [1] = { chance = 10 } },
  },
})

patch.enemy(files.battle.ecinit090, 90, {
  stats = {
    hp = 1227,
    elements = { [1] = 22, [2] = 18, [3] = 22, [4] = 20, [5] = 18, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    statuses = { [6] = 15, [9] = 15 },
    stats = { [2] = 110, [5] = 130 },  -- will, quick
    derived = { [1] = 191 },  -- attack
  },
})

patch.enemy(files.battle.ecinit091, 91, {
  stats = {
    hp = 4226,
    elements = { [1] = 18, [2] = 20, [3] = 18, [4] = 22, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [4] = 5, [5] = 15, [6] = 5, [9] = 10 },
    stats = { [2] = 144, [3] = 139, [5] = 190 },  -- will, vigor, quick
    derived = { [1] = 514, [2] = 400, [3] = 310 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.ecinit092, 92, {
  stats = {
    hp = 1395,
    elements = { [1] = 22, [2] = 18, [3] = 22, [4] = 20, [5] = 18, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    statuses = { [3] = 10, [9] = 10 },
    stats = { [2] = 126, [3] = 68, [5] = 106 },  -- will, vigor, quick
    derived = { [1] = 234, [2] = 135 },  -- attack, defense
    drops = { [1] = { chance = 15 } },
  },
})

patch.enemy(files.battle.ecinit093, 93, {
  stats = {
    rank = 20,
    hp = 793,
    elements = { [1] = 22, [2] = 18, [3] = 22, [4] = 20, [5] = 18, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    stats = { [2] = 78, [3] = 53, [5] = 71 },  -- will, vigor, quick
    derived = { [1] = 140, [2] = 140 },  -- attack, defense
    drops = { [1] = { chance = 15 } },
  },
})

patch.enemy(files.battle.ecinit094, 94, {
  stats = {
    hp = 1350,
    elements = { [1] = 18, [2] = 20, [3] = 22, [4] = 22, [5] = 20, [6] = 18 },  -- green, red, purple, blue, yellow, silver
    statuses = { [2] = 20, [4] = 18, [5] = 10, [9] = 6 },
    stats = { [2] = 126, [3] = 104, [5] = 140 },  -- will, vigor, quick
    derived = { [1] = 265 },  -- attack
  },
})

patch.enemy(files.battle.ecinit095, 95, {
  stats = {
    hp = 1773,
    elements = { [1] = 22, [2] = 18, [3] = 22, [4] = 20, [5] = 18, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    statuses = { [5] = 18, [9] = 6 },
    stats = { [5] = 113 },  -- quick
    derived = { [1] = 264, [2] = 238 },  -- attack, defense
    drops = { [1] = { chance = 8 } },
  },
})

patch.enemy(files.battle.ecinit096, 96, {
  stats = {
    hp = 1309,
    elements = { [1] = 18, [2] = 20, [3] = 18, [4] = 22, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    stats = { [2] = 72, [3] = 59, [5] = 73 },  -- will, vigor, quick
    derived = { [1] = 220 },  -- attack
    drops = { [1] = { chance = 5 } },
  },
})

patch.enemy(files.battle.ecinit097, 97, {
  stats = {
    hp = 2031,
    elements = { [1] = 18, [2] = 20, [3] = 18, [4] = 22, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    stats = { [2] = 101, [5] = 102 },  -- will, quick
    derived = { [1] = 337 },  -- attack
    drops = { [1] = { chance = 15 } },
  },
})

patch.enemy(files.battle.ecinit098, 98, {
  stats = {
    hp = 3478,
    elements = { [1] = 20, [2] = 22, [3] = 18, [4] = 18, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [3] = 15, [4] = 5, [5] = 15, [6] = 5 },
    stats = { [5] = 197 },  -- quick
    derived = { [1] = 388, [2] = 273 },  -- attack, defense
    drops = { [1] = { chance = 10 } },
  },
})

patch.enemy(files.battle.ecinit099, 99, {
  stats = {
    rank = 35,
    hp = 5716,
    elements = { [1] = 18, [2] = 20, [3] = 18, [4] = 22, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 11, [3] = 0, [4] = 0, [5] = 8, [9] = 8 },
    stats = { [2] = 132, [3] = 141, [5] = 143 },  -- will, vigor, quick
    derived = { [1] = 350, [2] = 272, [3] = 225 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.ecinit100, 100, {
  stats = {
    exp = 2500,
    gold = 2000,
    hp = 5049,
    elements = { [1] = 22, [2] = 18, [3] = 22, [4] = 20, [5] = 18, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    statuses = { [6] = 18 },
    stats = { [2] = 430, [5] = 211 },  -- will, quick
    derived = { [1] = 580, [2] = 300, [3] = 300 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.ecinit101, 101, {
  stats = {
    exp = 1800,
    gold = 700,
    hp = 4300,
    elements = { [1] = 22, [2] = 18, [3] = 22, [4] = 20, [5] = 18, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10, [2] = 0, [3] = 4, [4] = 16, [5] = 0, [6] = 16, [9] = 0 },
    stats = { [2] = 450, [3] = 132, [5] = 216 },  -- will, vigor, quick
    derived = { [1] = 550, [2] = 300, [3] = 300 },  -- attack, defense, magic defense
    drops = { [1] = { chance = 10 } },
  },
})

patch.enemy(files.battle.ecinit102, 102, {
  stats = {
    hp = 2548,
    elements = { [1] = 18, [2] = 20, [3] = 18, [4] = 22, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [4] = 8 },
    stats = { [2] = 137, [3] = 116, [4] = 10, [5] = 140 },  -- will, vigor, agile, quick
    derived = { [1] = 342, [2] = 275 },  -- attack, defense
  },
})

patch.enemy(files.battle.ecinit103, 103, {
  stats = {
    hp = 1876,
    elements = { [1] = 18, [2] = 20, [3] = 18, [4] = 22, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    stats = { [2] = 153, [3] = 93, [4] = 15, [5] = 132 },  -- will, vigor, agile, quick
    derived = { [1] = 285, [2] = 212 },  -- attack, defense
  },
})

patch.enemy(files.battle.ecinit104, 104, {
  stats = {
    gold = 162,
    hp = 2078,
    elements = { [1] = 18, [2] = 20, [3] = 18, [4] = 22, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [4] = 5, [5] = 15, [9] = 5 },
    stats = { [2] = 139, [3] = 106, [4] = 15, [5] = 130 },  -- will, vigor, agile, quick
    derived = { [1] = 320, [2] = 265 },  -- attack, defense
    drops = { [1] = { chance = 5 } },
  },
})

patch.enemy(files.battle.ecinit105, 105, {
  stats = {
    rank = 20,
    hp = 3229,
    elements = { [1] = 18, [2] = 20, [3] = 18, [4] = 22, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    stats = { [2] = 132, [3] = 125, [5] = 146 },  -- will, vigor, quick
    derived = { [1] = 354, [2] = 344 },  -- attack, defense
    drops = { [1] = { chance = 5 } },
  },
})

patch.enemy(files.battle.ecinit106, 106, {
  stats = {
    exp = 760,
    gold = 300,
    hp = 4216,
    elements = { [1] = 18, [2] = 20, [3] = 18, [4] = 22, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [3] = 5, [4] = 18, [5] = 0, [9] = 10 },
    stats = { [3] = 136, [5] = 201 },  -- vigor, quick
    derived = { [1] = 479, [2] = 357 },  -- attack, defense
    drops = { [1] = { chance = 10 } },
  },
})

patch.enemy(files.battle.ecinit107, 107, {
  stats = {
    hp = 1631,
    elements = { [1] = 22, [2] = 18, [3] = 22, [4] = 20, [5] = 18, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    stats = { [4] = 35 },  -- agile
    derived = { [1] = 251, [2] = 190 },  -- attack, defense
    drops = { [1] = { chance = 15 } },
  },
})

patch.enemy(files.battle.ecinit108, 108, {
  stats = {
    exp = 2000,
    gold = 1000,
    hp = 5800,
    elements = { [1] = 18, [2] = 20, [3] = 18, [4] = 22, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 15, [2] = 0, [4] = 0, [5] = 0, [6] = 14, [9] = 18 },
    stats = { [2] = 460, [3] = 151, [5] = 170 },  -- will, vigor, quick
    derived = { [1] = 540, [2] = 460, [3] = 280 },  -- attack, defense, magic defense
    drops = { [1] = { chance = 10 } },
  },
})

patch.enemy(files.battle.ecinit109, 109, {
  stats = {
    hp = 393,
    elements = { [3] = 9, [5] = 10 },  -- purple, yellow
    derived = { [3] = 500, [5] = 120 },  -- magic defense, dodge
    drops = { [1] = { chance = 5 } },
  },
})

patch.enemy(files.battle.ecinit110, 110, {
  stats = {
    exp = 800,
    gold = 600,
    hp = 3800,
    elements = { [1] = 22, [2] = 18, [3] = 20, [4] = 20, [5] = 22, [6] = 18 },  -- green, red, purple, blue, yellow, silver
    statuses = { [2] = 5, [3] = 5, [4] = 18, [5] = 15, [9] = 10 },
    stats = { [1] = 49, [5] = 220 },  -- power, quick
    derived = { [1] = 640 },  -- attack
    drops = { [1] = { chance = 10 } },
  },
}, { here = true })

patch.enemy(files.battle.ecinit111, 111, {
  stats = {
    hp = 5229,
    elements = { [1] = 12, [2] = 14, [3] = 16, [4] = 16, [5] = 14, [6] = 12 },  -- green, red, purple, blue, yellow, silver
    statuses = { [5] = 7, [9] = 7 },
    derived = { [1] = 279, [3] = 186 },  -- attack, magic defense
  },
})

patch.enemy(files.battle.ecinit112, 112, {
  stats = {
    exp = 6,
    hp = 3817,
    elements = { [1] = 12, [2] = 14, [3] = 16, [4] = 16, [5] = 14, [6] = 12 },  -- green, red, purple, blue, yellow, silver
    statuses = { [5] = 7, [9] = 7 },
    derived = { [1] = 276, [2] = 266, [3] = 192 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.ecinit113, 113, {
  stats = {
    hp = 6761,
    elements = { [1] = 12, [2] = 14, [3] = 16, [4] = 16, [5] = 14, [6] = 12 },  -- green, red, purple, blue, yellow, silver
    statuses = { [5] = 7, [9] = 7 },
    derived = { [1] = 322, [2] = 262 },  -- attack, defense
  },
})

patch.enemy(files.battle.ecinit114, 114, {
  stats = {
    hp = 7443,
    elements = { [1] = 12, [2] = 14, [3] = 16, [4] = 16, [5] = 14, [6] = 12 },  -- green, red, purple, blue, yellow, silver
    statuses = { [5] = 7, [9] = 7 },
    derived = { [1] = 365, [2] = 276 },  -- attack, defense
  },
})

patch.enemy(files.battle.ecinit115, 115, {
  stats = {
    hp = 8044,
    elements = { [1] = 12, [2] = 14, [3] = 16, [4] = 16, [5] = 14, [6] = 12 },  -- green, red, purple, blue, yellow, silver
    statuses = { [5] = 7, [9] = 7 },
    derived = { [1] = 390, [2] = 302 },  -- attack, defense
  },
})

patch.enemy(files.battle.ecinit116, 116, {
  stats = {
    hp = 9099,
    elements = { [1] = 12, [2] = 14, [3] = 16, [4] = 16, [5] = 14, [6] = 12 },  -- green, red, purple, blue, yellow, silver
    statuses = { [5] = 7, [9] = 7 },
  },
})

patch.enemy(files.battle.ecinit117, 117, {
  stats = {
    elements = { [2] = 10, [3] = 16, [4] = 16, [6] = 9 },  -- red, purple, blue, silver
    statuses = { [5] = 7, [9] = 7 },
  },
})

patch.enemy(files.battle.ecinit118, 118, {
  stats = {
    hp = 4556,
    elements = { [1] = 22, [2] = 18, [3] = 20, [4] = 20, [5] = 22, [6] = 18 },  -- green, red, purple, blue, yellow, silver
    statuses = { [4] = 0 },
    stats = { [5] = 220 },  -- quick
    derived = { [1] = 640 },  -- attack
    drops = { [1] = { chance = 8 } },
  },
}, { here = true })

patch.enemy(files.battle.ecinit119, 119, {
  stats = {
    rank = 20,
    exp = 1000,
    gold = 750,
    hp = 5566,
    elements = { [1] = 22, [2] = 18, [3] = 20, [4] = 20, [5] = 22, [6] = 18 },  -- green, red, purple, blue, yellow, silver
    statuses = { [4] = 6, [5] = 18 },
    derived = { [1] = 620 },  -- attack
    drops = { [1] = { chance = 5 } },
  },
}, { here = true })

patch.enemy(files.battle.ecinit120, 120, {
  stats = {
    hp = 5084,
    elements = { [1] = 22, [2] = 18, [3] = 20, [4] = 20, [5] = 22, [6] = 18 },  -- green, red, purple, blue, yellow, silver
    statuses = { [4] = 13, [5] = 0 },
    drops = { [1] = { chance = 5 } },
  },
}, { here = true })

patch.enemy(files.battle.ecinit121, 121, {
  stats = {
    hp = 13000,
  },
})

patch.enemy(files.battle.epevent, 0, {
  stats = {
    hp = 163,
    elements = { [1] = 18, [2] = 20, [3] = 18, [4] = 22, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    derived = { [1] = 36, [2] = 39 },  -- attack, defense
  },
})

patch.enemy(files.battle.epevent, 1, {
  stats = {
    hp = 155,
    elements = { [1] = 18, [2] = 20, [3] = 18, [4] = 22, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
  },
})

patch.enemy(files.battle.epevent, 3, {
  stats = {
    hp = 614,
    elements = { [1] = 22, [2] = 18, [3] = 22, [4] = 20, [5] = 18, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    derived = { [1] = 65, [2] = 90, [3] = 50 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.epevent, 4, {
  stats = {
    hp = 1157,
    elements = { [1] = 20, [2] = 22, [3] = 18, [4] = 18, [5] = 18, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    stats = { [1] = 6, [2] = 38, [3] = 33, [4] = 15, [5] = 37 },  -- power, will, vigor, agile, quick
    derived = { [1] = 91, [2] = 79, [3] = 72 },  -- attack, defense, magic defense
    drops = { [1] = { chance = 15 } },
  },
})

patch.enemy(files.battle.epevent, 7, {
  stats = {
    hp = 1158,
    elements = { [1] = 18, [2] = 20, [3] = 18, [4] = 22, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 6, [2] = 6, [3] = 6, [4] = 6, [5] = 6, [6] = 18, [9] = 6 },
    stats = { [2] = 110, [3] = 47, [4] = 12, [5] = 60 },  -- will, vigor, agile, quick
    derived = { [1] = 110, [2] = 93, [5] = 10 },  -- attack, defense, dodge
  },
})

patch.enemy(files.battle.epevent, 14, {
  stats = {
    hp = 3562,
    elements = { [1] = 18, [2] = 20, [3] = 22, [4] = 22, [5] = 20, [6] = 18 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10 },
    stats = { [1] = 16, [2] = 65, [3] = 57, [5] = 81 },  -- power, will, vigor, quick
    derived = { [1] = 177, [3] = 85, [4] = 138 },  -- attack, magic defense, hit
  },
})

patch.enemy(files.battle.epevent, 17, {
  stats = {
    hp = 569,
    elements = { [1] = 20, [2] = 22, [3] = 20, [4] = 18, [5] = 18, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [4] = 15, [5] = 15 },
    stats = { [2] = 55, [5] = 90 },  -- will, quick
    derived = { [1] = 108 },  -- attack
  },
})

patch.enemy(files.battle.epevent, 24, {
  stats = {
    hp = 1555,
    elements = { [1] = 18, [2] = 20, [3] = 22, [4] = 22, [5] = 20, [6] = 18 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10 },
    stats = { [2] = 65, [3] = 65 },  -- will, vigor
    derived = { [1] = 198, [2] = 250, [3] = 175 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.epevent, 32, {
  stats = {
    hp = 1688,
    elements = { [1] = 18, [2] = 20, [3] = 18, [4] = 22, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    stats = { [2] = 110, [3] = 86, [5] = 113 },  -- will, vigor, quick
    derived = { [1] = 246, [2] = 238 },  -- attack, defense
  },
})

patch.enemy(files.battle.epevent, 59, {
  stats = {
    exp = 825,
    hp = 3662,
    elements = { [1] = 22, [2] = 18, [3] = 22, [4] = 20, [5] = 18, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    statuses = { [3] = 6, [4] = 6, [5] = 10, [9] = 18 },
    derived = { [1] = 430, [2] = 400, [3] = 312 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.epevent, 60, {
  stats = {
    hp = 3383,
    elements = { [1] = 22, [2] = 18, [3] = 22, [4] = 20, [5] = 18, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    statuses = { [9] = 10 },
    stats = { [2] = 132, [3] = 104, [5] = 158 },  -- will, vigor, quick
    derived = { [1] = 395, [2] = 330, [3] = 254 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.epevent, 71, {
  stats = {
    hp = 3689,
    elements = { [1] = 22, [2] = 18, [3] = 22, [4] = 20, [5] = 18, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    statuses = { [5] = 15 },
    stats = { [2] = 132, [3] = 124, [5] = 193 },  -- will, vigor, quick
    derived = { [1] = 377, [2] = 300 },  -- attack, defense
  },
})

patch.enemy(files.battle.epevent, 72, {
  stats = {
    exp = 25,
    hp = 884,
    elements = { [1] = 18, [2] = 20, [3] = 18, [4] = 22, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [4] = 15 },
    stats = { [2] = 85, [3] = 56, [5] = 67 },  -- will, vigor, quick
    derived = { [1] = 156, [2] = 140 },  -- attack, defense
  },
})

patch.enemy(files.battle.epevent, 73, {
  stats = {
    hp = 1495,
    elements = { [1] = 18, [2] = 20, [3] = 18, [4] = 22, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [4] = 10, [5] = 6, [6] = 18, [9] = 6 },
    stats = { [2] = 128, [3] = 95, [5] = 96 },  -- will, vigor, quick
    derived = { [1] = 196, [2] = 178 },  -- attack, defense
  },
})

patch.enemy(files.battle.epevent, 75, {
  stats = {
    exp = 284,
    hp = 1507,
    elements = { [1] = 18, [2] = 20, [3] = 18, [4] = 22, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [3] = 6, [4] = 10, [6] = 6, [9] = 12 },
    stats = { [5] = 103 },  -- quick
    derived = { [2] = 333, [3] = 333 },  -- defense, magic defense
  },
})

patch.enemy(files.battle.epevent, 99, {
  stats = {
    rank = 35,
    hp = 5716,
    elements = { [1] = 18, [2] = 20, [3] = 18, [4] = 22, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 11, [3] = 0, [4] = 0, [5] = 8, [9] = 8 },
    stats = { [2] = 132, [3] = 141, [5] = 143 },  -- will, vigor, quick
    derived = { [1] = 350, [2] = 272, [3] = 225 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.epevent, 100, {
  stats = {
    exp = 2500,
    gold = 2000,
    hp = 5049,
    elements = { [1] = 22, [2] = 18, [3] = 22, [4] = 20, [5] = 18, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    statuses = { [6] = 18 },
    stats = { [2] = 430, [5] = 211 },  -- will, quick
    derived = { [1] = 580, [2] = 300, [3] = 300 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.epevent, 102, {
  stats = {
    hp = 2548,
    elements = { [1] = 18, [2] = 20, [3] = 18, [4] = 22, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [4] = 8 },
    stats = { [2] = 137, [3] = 116, [4] = 10, [5] = 140 },  -- will, vigor, agile, quick
    derived = { [1] = 342, [2] = 275 },  -- attack, defense
  },
})

patch.enemy(files.battle.epevent, 105, {
  stats = {
    rank = 20,
    hp = 3229,
    elements = { [1] = 18, [2] = 20, [3] = 18, [4] = 22, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    stats = { [2] = 132, [3] = 125, [5] = 146 },  -- will, vigor, quick
    derived = { [1] = 354, [2] = 344 },  -- attack, defense
    drops = { [1] = { chance = 5 } },
  },
})

patch.enemy(files.battle.epevent, 106, {
  stats = {
    exp = 760,
    gold = 300,
    hp = 4216,
    elements = { [1] = 18, [2] = 20, [3] = 18, [4] = 22, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [3] = 5, [4] = 18, [5] = 0, [9] = 10 },
    stats = { [3] = 136, [5] = 201 },  -- vigor, quick
    derived = { [1] = 479, [2] = 357 },  -- attack, defense
    drops = { [1] = { chance = 10 } },
  },
})

patch.enemy(files.battle.epevent, 108, {
  stats = {
    exp = 2000,
    gold = 1000,
    hp = 5800,
    elements = { [1] = 18, [2] = 20, [3] = 18, [4] = 22, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 15, [2] = 0, [4] = 0, [5] = 0, [6] = 14, [9] = 18 },
    stats = { [2] = 460, [3] = 151, [5] = 170 },  -- will, vigor, quick
    derived = { [1] = 540, [2] = 460, [3] = 280 },  -- attack, defense, magic defense
    drops = { [1] = { chance = 10 } },
  },
})

patch.enemy(files.battle.epevent, 111, {
  stats = {
    hp = 5229,
    elements = { [1] = 12, [2] = 14, [3] = 16, [4] = 16, [5] = 14, [6] = 12 },  -- green, red, purple, blue, yellow, silver
    statuses = { [5] = 7, [9] = 7 },
    derived = { [1] = 279, [3] = 186 },  -- attack, magic defense
  },
})

patch.enemy(files.battle.epevent, 112, {
  stats = {
    exp = 6,
    hp = 3817,
    elements = { [1] = 12, [2] = 14, [3] = 16, [4] = 16, [5] = 14, [6] = 12 },  -- green, red, purple, blue, yellow, silver
    statuses = { [5] = 7, [9] = 7 },
    derived = { [1] = 276, [2] = 266, [3] = 192 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.epevent, 113, {
  stats = {
    hp = 6761,
    elements = { [1] = 12, [2] = 14, [3] = 16, [4] = 16, [5] = 14, [6] = 12 },  -- green, red, purple, blue, yellow, silver
    statuses = { [5] = 7, [9] = 7 },
    derived = { [1] = 322, [2] = 262 },  -- attack, defense
  },
})

patch.enemy(files.battle.epevent, 114, {
  stats = {
    hp = 7443,
    elements = { [1] = 12, [2] = 14, [3] = 16, [4] = 16, [5] = 14, [6] = 12 },  -- green, red, purple, blue, yellow, silver
    statuses = { [5] = 7, [9] = 7 },
    derived = { [1] = 365, [2] = 276 },  -- attack, defense
  },
})

patch.enemy(files.battle.epevent, 115, {
  stats = {
    hp = 8044,
    elements = { [1] = 12, [2] = 14, [3] = 16, [4] = 16, [5] = 14, [6] = 12 },  -- green, red, purple, blue, yellow, silver
    statuses = { [5] = 7, [9] = 7 },
    derived = { [1] = 390, [2] = 302 },  -- attack, defense
  },
})

patch.enemy(files.battle.epevent, 116, {
  stats = {
    hp = 9099,
    elements = { [1] = 12, [2] = 14, [3] = 16, [4] = 16, [5] = 14, [6] = 12 },  -- green, red, purple, blue, yellow, silver
    statuses = { [5] = 7, [9] = 7 },
  },
})

patch.enemy(files.battle.epevent, 117, {
  stats = {
    elements = { [2] = 10, [3] = 16, [4] = 16, [6] = 9 },  -- red, purple, blue, silver
    statuses = { [5] = 7, [9] = 7 },
  },
})

patch.enemy(files.battle.epevent, 121, {
  stats = {
    hp = 13000,
  },
})

patch.enemy(files.battle.epevent, 128, {
  stats = {
    exp = 40,
    hp = 1765,
    elements = { [1] = 20, [2] = 20, [3] = 20, [4] = 20, [5] = 20, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 11 },
    stats = { [1] = 4, [2] = 23, [3] = 20, [5] = 25 },  -- power, will, vigor, quick
    derived = { [1] = 72, [3] = 40 },  -- attack, magic defense
  },
})

patch.enemy(files.battle.epevent, 129, {
  stats = {
    hp = 6571,
    elements = { [1] = 22, [2] = 18, [3] = 20, [4] = 20, [5] = 22, [6] = 18 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10 },
    stats = { [2] = 60, [3] = 50, [5] = 40 },  -- will, vigor, quick
    derived = { [1] = 155, [2] = 120, [3] = 60 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.epevent, 130, {
  stats = {
    hp = 12001,
    elements = { [1] = 18, [2] = 22, [3] = 18, [4] = 18, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [4] = 4, [5] = 6 },
    stats = { [2] = 60, [3] = 35, [5] = 41 },  -- will, vigor, quick
    derived = { [1] = 145, [2] = 120, [3] = 90, [4] = 70 },  -- attack, defense, magic defense, hit
  },
})

patch.enemy(files.battle.epevent, 131, {
  stats = {
    hp = 10009,
    elements = { [1] = 18, [2] = 20, [3] = 20, [4] = 22, [5] = 18, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 15, [3] = 0, [5] = 8, [9] = 13 },
    stats = { [2] = 55, [3] = 85, [5] = 55 },  -- will, vigor, quick
    derived = { [1] = 180, [2] = 165, [3] = 110 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.epevent, 132, {
  stats = {
    elements = { [3] = 9, [5] = 10 },  -- purple, yellow
  },
})

patch.enemy(files.battle.epevent, 133, {
  stats = {
    exp = 220,
    hp = 3800,
    elements = { [1] = 18, [2] = 20, [3] = 18, [4] = 22, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 11, [9] = 4 },
    stats = { [2] = 80, [3] = 55, [5] = 61 },  -- will, vigor, quick
    derived = { [1] = 170, [2] = 136 },  -- attack, defense
  },
})

patch.enemy(files.battle.epevent, 134, {
  stats = {
    hp = 14823,
    elements = { [1] = 18, [2] = 20, [3] = 22, [4] = 22, [5] = 20, [6] = 18 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 15, [4] = 0, [5] = 5, [9] = 4 },
    stats = { [2] = 120, [3] = 120, [5] = 83 },  -- will, vigor, quick
    derived = { [1] = 260, [2] = 168, [3] = 140 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.epevent, 136, {
  stats = {
    hp = 17066,
    elements = { [1] = 18, [2] = 20, [3] = 18, [4] = 23, [5] = 20, [6] = 23 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10, [3] = 0, [4] = 0, [5] = 7, [9] = 4 },
    stats = { [2] = 102, [3] = 146, [5] = 92 },  -- will, vigor, quick
    derived = { [1] = 318, [2] = 200, [3] = 188 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.epevent, 137, {
  stats = {
    exp = 3619,
    gold = 2250,
    hp = 13113,
    elements = { [1] = 18, [2] = 22, [3] = 18, [4] = 18, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [3] = 0, [4] = 0, [5] = 0 },
    stats = { [2] = 145, [3] = 125, [5] = 149 },  -- will, vigor, quick
    derived = { [1] = 320, [2] = 210, [3] = 200 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.epevent, 138, {
  stats = {
    hp = 16021,
    elements = { [1] = 18, [2] = 20, [3] = 22, [4] = 22, [5] = 20, [6] = 18 },  -- green, red, purple, blue, yellow, silver
    stats = { [2] = 120, [3] = 121, [5] = 110 },  -- will, vigor, quick
    derived = { [1] = 346, [2] = 305, [3] = 205 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.epevent, 139, {
  stats = {
    hp = 16021,
    elements = { [1] = 20, [2] = 22, [3] = 18, [4] = 18, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    stats = { [2] = 120, [3] = 121, [5] = 110 },  -- will, vigor, quick
    derived = { [1] = 346, [2] = 305, [3] = 205 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.epevent, 140, {
  stats = {
    elements = { [1] = 12, [5] = 12 },  -- green, yellow
    derived = { [1] = 802 },  -- attack
  },
})

patch.enemy(files.battle.epevent, 141, {
  stats = {
    hp = 16473,
    elements = { [1] = 18, [2] = 20, [3] = 22, [4] = 22, [5] = 20, [6] = 18 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 15, [3] = 0, [4] = 0, [5] = 0 },
    stats = { [2] = 150, [5] = 160 },  -- will, quick
    derived = { [1] = 520, [2] = 268, [3] = 188 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.epevent, 142, {
  stats = {
    rank = 16,
    hp = 16571,
    elements = { [1] = 18, [2] = 20, [3] = 22, [4] = 22, [5] = 20, [6] = 18 },  -- green, red, purple, blue, yellow, silver
    statuses = { [4] = 0, [5] = 0, [9] = 16 },
    stats = { [2] = 100, [3] = 135 },  -- will, vigor
    derived = { [1] = 400, [2] = 325, [3] = 166 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.epevent, 144, {
  stats = {
    exp = 20214,
    hp = 24865,
    elements = { [1] = 22, [2] = 18, [3] = 22, [4] = 20, [5] = 18, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 11, [3] = 0, [4] = 0, [5] = 5, [6] = 5, [9] = 4 },
    stats = { [2] = 464, [3] = 160 },  -- will, vigor
    derived = { [1] = 480, [2] = 408 },  -- attack, defense
  },
})

patch.enemy(files.battle.epevent, 145, {
  stats = {
    exp = 3626,
    hp = 14081,
    elements = { [1] = 22, [2] = 18, [3] = 22, [4] = 20, [5] = 18, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    statuses = { [3] = 0, [4] = 0, [5] = 5, [9] = 4 },
    stats = { [2] = 137, [3] = 150, [5] = 166 },  -- will, vigor, quick
    derived = { [1] = 355, [2] = 238, [3] = 238 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.epevent, 146, {
  stats = {
    exp = 3636,
    hp = 14081,
    elements = { [1] = 22, [2] = 18, [3] = 22, [4] = 20, [5] = 18, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    statuses = { [3] = 0, [4] = 0, [5] = 5, [9] = 4 },
    stats = { [2] = 137, [3] = 150, [5] = 166 },  -- will, vigor, quick
    derived = { [1] = 355, [2] = 238, [3] = 238 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.epevent, 147, {
  stats = {
    exp = 4112,
    hp = 14286,
    elements = { [1] = 22, [2] = 18, [3] = 22, [4] = 20, [5] = 18, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    statuses = { [3] = 0, [4] = 0, [9] = 4 },
    stats = { [2] = 350, [3] = 100, [5] = 146 },  -- will, vigor, quick
    derived = { [2] = 284, [3] = 366 },  -- defense, magic defense
    drops = { [1] = { count = 5 } },
  },
})

patch.enemy(files.battle.epevent, 148, {
  stats = {
    exp = 16427,
    hp = 22800,
    elements = { [1] = 20, [2] = 22, [3] = 18, [4] = 18, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 15, [3] = 0, [4] = 0 },
    stats = { [2] = 175, [3] = 207, [5] = 239 },  -- will, vigor, quick
    derived = { [1] = 510, [2] = 465, [3] = 315 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.epevent, 149, {
  stats = {
    hp = 40444,
    elements = { [1] = 18, [2] = 20, [3] = 22, [4] = 22, [5] = 20, [6] = 18 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 15, [3] = 0, [4] = 0, [5] = 0, [9] = 5 },
    stats = { [1] = 43, [2] = 222, [3] = 202, [5] = 222 },  -- power, will, vigor, quick
    derived = { [1] = 666, [3] = 312 },  -- attack, magic defense
    drops = { [1] = { item = items.silver_deck } },
  },
})

patch.enemy(files.battle.epevent, 150, {
  stats = {
    exp = 6544,
    gold = 2500,
    hp = 20193,
    elements = { [1] = 18, [2] = 20, [3] = 22, [4] = 22, [5] = 20, [6] = 18 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 15, [2] = 0, [3] = 0, [4] = 6, [5] = 6, [9] = 18 },
    stats = { [2] = 167, [3] = 250, [5] = 214 },  -- will, vigor, quick
    derived = { [1] = 604, [2] = 384 },  -- attack, defense
  },
})

patch.enemy(files.battle.epevent, 151, {
  stats = {
    exp = 34500,
    hp = 40000,
    elements = { [1] = 18, [2] = 20, [3] = 18, [4] = 22, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 15 },
    stats = { [1] = 45, [2] = 500, [3] = 205, [5] = 230 },  -- power, will, vigor, quick
    derived = { [1] = 750, [2] = 400, [3] = 240 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.epevent, 152, {
  stats = {
    elements = { [1] = 12, [5] = 12 },  -- green, yellow
    derived = { [1] = 800 },  -- attack
  },
})

patch.enemy(files.battle.epevent, 153, {
  stats = {
    hp = 33000,
    elements = { [1] = 21, [2] = 16, [3] = 18, [4] = 18, [5] = 21, [6] = 18 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10 },
    stats = { [1] = 43, [2] = 480, [3] = 175, [5] = 250 },  -- power, will, vigor, quick
    derived = { [1] = 700, [2] = 430, [3] = 320 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.epevent, 154, {
  stats = {
    exp = 16000,
    hp = 24000,
    elements = { [1] = 22, [2] = 18, [3] = 20, [4] = 20, [5] = 22, [6] = 18 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10, [3] = 0, [4] = 0, [5] = 0, [9] = 16 },
    stats = { [1] = 44, [2] = 215, [3] = 220, [5] = 210 },  -- power, will, vigor, quick
    derived = { [1] = 620, [2] = 400, [3] = 230 },  -- attack, defense, magic defense
    drops = { [1] = { item = items.electril_torpedo } },
  },
})

patch.enemy(files.battle.epevent, 155, {
  stats = {
    exp = 1000,
    gold = 1000,
    hp = 10858,
    elements = { [1] = 18, [2] = 20, [3] = 22, [4] = 22, [5] = 20, [6] = 18 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10, [3] = 5, [4] = 4, [5] = 4, [6] = 4, [9] = 4 },
    stats = { [2] = 120, [3] = 106, [5] = 88 },  -- will, vigor, quick
    derived = { [1] = 305, [2] = 250, [3] = 250 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.epevent, 156, {
  stats = {
    exp = 350,
    gold = 200,
    hp = 3661,
    elements = { [1] = 18, [2] = 20, [3] = 22, [4] = 22, [5] = 20, [6] = 18 },  -- green, red, purple, blue, yellow, silver
    statuses = { [3] = 5, [4] = 6, [5] = 10, [6] = 10, [9] = 4 },
    stats = { [2] = 130, [3] = 90 },  -- will, vigor
    derived = { [1] = 263, [2] = 170, [3] = 200 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.epevent, 157, {
  stats = {
    hp = 50000,
    elements = { [1] = 27, [2] = 22, [3] = 25, [4] = 25, [5] = 27, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10 },
    stats = { [1] = 50, [2] = 520, [3] = 300, [5] = 204 },  -- power, will, vigor, quick
    derived = { [1] = 900, [2] = 550, [3] = 400 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.epevent, 158, {
  stats = {
    hp = 9228,
    elements = { [1] = 22, [2] = 18, [3] = 22, [4] = 20, [5] = 18, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10 },
    stats = { [3] = 100 },  -- vigor
    derived = { [3] = 110 },  -- magic defense
    drops = { [1] = { chance = 100, count = 1, item = items.guided_torpedo } },
  },
})

patch.enemy(files.battle.epevent, 159, {
  stats = {
    hp = 10539,
    elements = { [1] = 22, [2] = 18, [3] = 22, [4] = 20, [5] = 18, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10 },
    stats = { [3] = 115 },  -- vigor
    derived = { [3] = 130 },  -- magic defense
    drops = { [1] = { chance = 100, count = 1, item = items.guided_torpedo } },
  },
})

patch.enemy(files.battle.epevent, 160, {
  stats = {
    hp = 11178,
    elements = { [1] = 22, [2] = 18, [3] = 22, [4] = 20, [5] = 18, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10 },
    stats = { [3] = 130 },  -- vigor
    derived = { [3] = 150 },  -- magic defense
    drops = { [1] = { chance = 100, count = 1, item = items.guided_torpedo } },
  },
})

patch.enemy(files.battle.epevent, 161, {
  stats = {
    hp = 13086,
    elements = { [1] = 22, [2] = 18, [3] = 22, [4] = 20, [5] = 18, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10 },
    stats = { [3] = 145 },  -- vigor
    derived = { [3] = 208 },  -- magic defense
    drops = { [1] = { chance = 100, count = 1, item = items.guided_torpedo } },
  },
})

patch.enemy(files.battle.epevent, 162, {
  stats = {
    hp = 15557,
    elements = { [1] = 22, [2] = 18, [3] = 22, [4] = 20, [5] = 18, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10 },
    stats = { [3] = 155 },  -- vigor
    derived = { [3] = 258 },  -- magic defense
    drops = { [1] = { chance = 100, count = 1, item = items.guided_torpedo } },
  },
})

patch.enemy(files.battle.epevent, 163, {
  stats = {
    hp = 13666,
    elements = { [1] = 22, [2] = 18, [3] = 22, [4] = 20, [5] = 18, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10 },
    derived = { [3] = 224 },  -- magic defense
    drops = { [1] = { chance = 100, count = 1, item = items._12blaster } },
  },
})

patch.enemy(files.battle.epevent, 164, {
  stats = {
    hp = 15786,
    elements = { [1] = 22, [2] = 18, [3] = 22, [4] = 20, [5] = 18, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10 },
    derived = { [3] = 276 },  -- magic defense
    drops = { [1] = { chance = 100, count = 1, item = items._12blaster } },
  },
})

patch.enemy(files.battle.epevent, 165, {
  stats = {
    hp = 18946,
    elements = { [1] = 22, [2] = 18, [3] = 22, [4] = 20, [5] = 18, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10 },
    derived = { [3] = 318 },  -- magic defense
    drops = { [1] = { chance = 100, count = 1, item = items._12blaster } },
  },
})

patch.enemy(files.battle.epevent, 166, {
  stats = {
    hp = 20668,
    elements = { [1] = 22, [2] = 18, [3] = 22, [4] = 20, [5] = 18, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10 },
    derived = { [3] = 369 },  -- magic defense
    drops = { [1] = { chance = 100, count = 1, item = items._12blaster } },
  },
})

patch.enemy(files.battle.epevent, 167, {
  stats = {
    hp = 23024,
    elements = { [1] = 22, [2] = 18, [3] = 22, [4] = 20, [5] = 18, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10 },
    derived = { [3] = 400 },  -- magic defense
    drops = { [1] = { chance = 100, count = 1, item = items._12blaster } },
  },
})

patch.enemy(files.battle.epevent, 168, {
  stats = {
    hp = 19371,
    elements = { [1] = 22, [2] = 18, [3] = 22, [4] = 20, [5] = 18, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10 },
    derived = { [3] = 264 },  -- magic defense
    drops = { [1] = { chance = 100, count = 1, item = items.high_torque_kit } },
  },
})

patch.enemy(files.battle.epevent, 169, {
  stats = {
    hp = 21183,
    elements = { [1] = 22, [2] = 18, [3] = 22, [4] = 20, [5] = 18, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10 },
    derived = { [3] = 308 },  -- magic defense
    drops = { [1] = { chance = 100, count = 1, item = items.high_torque_kit } },
  },
})

patch.enemy(files.battle.epevent, 170, {
  stats = {
    hp = 24500,
    elements = { [1] = 22, [2] = 18, [3] = 22, [4] = 20, [5] = 18, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10 },
    derived = { [3] = 350 },  -- magic defense
    drops = { [1] = { chance = 100, count = 1, item = items.high_torque_kit } },
  },
})

patch.enemy(files.battle.epevent, 171, {
  stats = {
    hp = 26872,
    elements = { [1] = 22, [2] = 18, [3] = 22, [4] = 20, [5] = 18, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10 },
    derived = { [3] = 402 },  -- magic defense
    drops = { [1] = { chance = 100, count = 1, item = items.high_torque_kit } },
  },
})

patch.enemy(files.battle.epevent, 172, {
  stats = {
    hp = 28154,
    elements = { [1] = 22, [2] = 18, [3] = 22, [4] = 20, [5] = 18, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10 },
    derived = { [3] = 435 },  -- magic defense
    drops = { [1] = { chance = 100, count = 1, item = items.high_torque_kit } },
  },
})

patch.enemy(files.battle.epevent, 173, {
  stats = {
    hp = 24922,
    elements = { [1] = 22, [2] = 18, [3] = 22, [4] = 20, [5] = 18, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10 },
    derived = { [3] = 320 },  -- magic defense
  },
})

patch.enemy(files.battle.epevent, 174, {
  stats = {
    hp = 27871,
    elements = { [1] = 22, [2] = 18, [3] = 22, [4] = 20, [5] = 18, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10 },
    derived = { [3] = 350 },  -- magic defense
  },
})

patch.enemy(files.battle.epevent, 175, {
  stats = {
    hp = 30049,
    elements = { [1] = 22, [2] = 18, [3] = 22, [4] = 20, [5] = 18, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10 },
    derived = { [3] = 397 },  -- magic defense
  },
})

patch.enemy(files.battle.epevent, 176, {
  stats = {
    hp = 34816,
    elements = { [1] = 22, [2] = 18, [3] = 22, [4] = 20, [5] = 18, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10 },
    derived = { [3] = 439 },  -- magic defense
  },
})

patch.enemy(files.battle.epevent, 177, {
  stats = {
    hp = 38139,
    elements = { [1] = 22, [2] = 18, [3] = 15, [4] = 20, [5] = 18, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10 },
    derived = { [3] = 482 },  -- magic defense
  },
})

patch.enemy(files.battle.epevent, 178, {
  stats = {
    hp = 15857,
    elements = { [1] = 17, [2] = 22, [3] = 15, [4] = 15, [5] = 17, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10 },
    derived = { [1] = 543 },  -- attack
    drops = { [1] = { item = items.quetya_figure } },
  },
})

patch.enemy(files.battle.epevent, 179, {
  stats = {
    hp = 17798,
    elements = { [1] = 17, [2] = 22, [3] = 15, [4] = 15, [5] = 17, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10 },
    derived = { [1] = 670 },  -- attack
    drops = { [1] = { item = items.quetya_figure } },
  },
})

patch.enemy(files.battle.epevent, 180, {
  stats = {
    hp = 20984,
    elements = { [1] = 17, [2] = 22, [3] = 15, [4] = 15, [5] = 17, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10 },
    derived = { [1] = 775 },  -- attack
    drops = { [1] = { item = items.quetya_figure } },
  },
})

patch.enemy(files.battle.epevent, 181, {
  stats = {
    hp = 24679,
    elements = { [1] = 17, [2] = 22, [3] = 15, [4] = 15, [5] = 17, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10 },
    derived = { [1] = 910 },  -- attack
    drops = { [1] = { item = items.quetya_figure } },
  },
})

patch.enemy(files.battle.epevent, 182, {
  stats = {
    hp = 27543,
    elements = { [1] = 17, [2] = 22, [3] = 15, [4] = 15, [5] = 17, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10 },
    derived = { [1] = 1000 },  -- attack
    drops = { [1] = { item = items.quetya_figure } },
  },
})

patch.enemy(files.battle.epevent, 183, {
  stats = {
    exp = 4566,
    hp = 12883,
    elements = { [1] = 22, [2] = 17, [3] = 17, [4] = 22, [5] = 15, [6] = 15 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10 },
    stats = { [2] = 472 },  -- will
    derived = { [1] = 460 },  -- attack
  },
})

patch.enemy(files.battle.epevent, 184, {
  stats = {
    exp = 5155,
    hp = 14505,
    elements = { [1] = 22, [2] = 17, [3] = 17, [4] = 22, [5] = 15, [6] = 15 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10 },
    stats = { [2] = 501 },  -- will
    derived = { [1] = 524, [2] = 302 },  -- attack, defense
  },
})

patch.enemy(files.battle.epevent, 185, {
  stats = {
    exp = 6223,
    hp = 18086,
    elements = { [1] = 22, [2] = 17, [3] = 17, [4] = 22, [5] = 15, [6] = 15 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10 },
    stats = { [2] = 548 },  -- will
    derived = { [1] = 624, [2] = 359 },  -- attack, defense
  },
})

patch.enemy(files.battle.epevent, 186, {
  stats = {
    exp = 7397,
    hp = 22574,
    elements = { [1] = 22, [2] = 17, [3] = 17, [4] = 22, [5] = 15, [6] = 15 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10 },
    stats = { [2] = 602 },  -- will
    derived = { [1] = 700, [2] = 381 },  -- attack, defense
  },
})

patch.enemy(files.battle.epevent, 187, {
  stats = {
    exp = 8676,
    hp = 26585,
    elements = { [1] = 22, [2] = 17, [3] = 17, [4] = 22, [5] = 15, [6] = 15 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10 },
    stats = { [2] = 729 },  -- will
    derived = { [1] = 780, [2] = 414 },  -- attack, defense
  },
})

patch.enemy(files.battle.epevent, 188, {
  stats = {
    hp = 12566,
    elements = { [1] = 15, [2] = 15, [3] = 22, [4] = 17, [5] = 22, [6] = 17 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10 },
    derived = { [1] = 500, [3] = 272 },  -- attack, magic defense
  },
})

patch.enemy(files.battle.epevent, 189, {
  stats = {
    hp = 14121,
    elements = { [1] = 15, [2] = 15, [3] = 22, [4] = 17, [5] = 22, [6] = 17 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10 },
    derived = { [1] = 600, [3] = 395 },  -- attack, magic defense
  },
})

patch.enemy(files.battle.epevent, 190, {
  stats = {
    hp = 18890,
    elements = { [1] = 15, [2] = 15, [3] = 22, [4] = 17, [5] = 22, [6] = 17 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10 },
    derived = { [1] = 700, [3] = 324 },  -- attack, magic defense
  },
})

patch.enemy(files.battle.epevent, 191, {
  stats = {
    hp = 21450,
    elements = { [1] = 15, [2] = 15, [3] = 22, [4] = 17, [5] = 22, [6] = 17 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10 },
    derived = { [1] = 800, [3] = 363 },  -- attack, magic defense
  },
})

patch.enemy(files.battle.epevent, 192, {
  stats = {
    hp = 26596,
    elements = { [1] = 15, [2] = 15, [3] = 22, [4] = 17, [5] = 22, [6] = 17 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10 },
    derived = { [1] = 900, [3] = 402 },  -- attack, magic defense
  },
})

patch.enemy(files.battle.epevent, 193, {
  stats = {
    hp = 25389,
    elements = { [1] = 18, [2] = 22, [3] = 18, [4] = 20, [5] = 22, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10 },
    stats = { [2] = 340, [3] = 200 },  -- will, vigor
    derived = { [1] = 720 },  -- attack
    drops = { [1] = { item = items.dragon_deck } },
  },
})

patch.enemy(files.battle.epevent, 194, {
  stats = {
    hp = 27707,
    elements = { [1] = 18, [2] = 22, [3] = 18, [4] = 20, [5] = 22, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10 },
    stats = { [2] = 380, [3] = 214 },  -- will, vigor
    derived = { [1] = 770 },  -- attack
    drops = { [1] = { item = items.dragon_deck } },
  },
})

patch.enemy(files.battle.epevent, 195, {
  stats = {
    hp = 29141,
    elements = { [1] = 18, [2] = 22, [3] = 18, [4] = 20, [5] = 22, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10 },
    stats = { [2] = 430, [3] = 228 },  -- will, vigor
    derived = { [1] = 850 },  -- attack
    drops = { [1] = { item = items.dragon_deck } },
  },
})

patch.enemy(files.battle.epevent, 196, {
  stats = {
    hp = 33098,
    elements = { [1] = 18, [2] = 22, [3] = 18, [4] = 20, [5] = 22, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10 },
    stats = { [2] = 470, [3] = 242 },  -- will, vigor
    derived = { [1] = 950 },  -- attack
    drops = { [1] = { item = items.dragon_deck } },
  },
})

patch.enemy(files.battle.epevent, 197, {
  stats = {
    hp = 37339,
    elements = { [1] = 18, [2] = 22, [3] = 18, [4] = 20, [5] = 22, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10 },
    stats = { [2] = 530, [3] = 255 },  -- will, vigor
    derived = { [1] = 1050 },  -- attack
    drops = { [1] = { item = items.dragon_deck } },
  },
})

patch.enemy(files.battle.epevent, 198, {
  stats = {
    hp = 10571,
    elements = { [1] = 17, [2] = 20, [3] = 22, [4] = 22, [5] = 20, [6] = 17 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10 },
  },
})

patch.enemy(files.battle.epevent, 199, {
  stats = {
    hp = 12047,
    elements = { [1] = 17, [2] = 20, [3] = 22, [4] = 22, [5] = 20, [6] = 17 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10 },
  },
})

patch.enemy(files.battle.epevent, 200, {
  stats = {
    hp = 14079,
    elements = { [1] = 17, [2] = 20, [3] = 22, [4] = 22, [5] = 20, [6] = 17 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10 },
  },
})

patch.enemy(files.battle.epevent, 201, {
  stats = {
    hp = 20076,
    elements = { [1] = 17, [2] = 20, [3] = 22, [4] = 22, [5] = 20, [6] = 17 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10 },
    stats = { [2] = 462 },  -- will
    derived = { [1] = 370, [3] = 404 },  -- attack, magic defense
  },
})

patch.enemy(files.battle.epevent, 202, {
  stats = {
    hp = 23861,
    elements = { [1] = 17, [2] = 20, [3] = 22, [4] = 22, [5] = 20, [6] = 17 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10 },
    derived = { [1] = 430, [3] = 505 },  -- attack, magic defense
  },
})

patch.enemy(files.battle.epevent, 208, {
  stats = {
    gold = 1000,
    hp = 12341,
    elements = { [1] = 17, [2] = 20, [3] = 22, [4] = 22, [5] = 20, [6] = 17 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10 },
    derived = { [3] = 80 },  -- magic defense
    drops = { [1] = { item = items.arcwhale_figure } },
  },
})

patch.enemy(files.battle.epevent, 209, {
  stats = {
    gold = 1600,
    hp = 14079,
    elements = { [1] = 17, [2] = 20, [3] = 22, [4] = 22, [5] = 20, [6] = 17 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10 },
    derived = { [3] = 100 },  -- magic defense
    drops = { [1] = { item = items.arcwhale_figure } },
  },
})

patch.enemy(files.battle.epevent, 210, {
  stats = {
    gold = 2200,
    hp = 17876,
    elements = { [1] = 17, [2] = 20, [3] = 22, [4] = 22, [5] = 20, [6] = 17 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10 },
    derived = { [3] = 156 },  -- magic defense
    drops = { [1] = { item = items.arcwhale_figure } },
  },
})

patch.enemy(files.battle.epevent, 211, {
  stats = {
    exp = 24241,
    gold = 2800,
    hp = 24831,
    elements = { [1] = 17, [2] = 20, [3] = 22, [4] = 22, [5] = 20, [6] = 17 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10 },
    derived = { [3] = 188 },  -- magic defense
    drops = { [1] = { item = items.arcwhale_figure } },
  },
})

patch.enemy(files.battle.epevent, 212, {
  stats = {
    exp = 32552,
    gold = 3400,
    hp = 28051,
    elements = { [1] = 17, [2] = 20, [3] = 22, [4] = 22, [5] = 20, [6] = 17 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10 },
    derived = { [1] = 495, [3] = 240 },  -- attack, magic defense
    drops = { [1] = { item = items.arcwhale_figure } },
  },
})

patch.enemy(files.battle.epevent, 213, {
  stats = {
    hp = 15757,
    elements = { [1] = 22, [2] = 17, [3] = 22, [4] = 20, [5] = 17, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10, [5] = 8 },
    derived = { [1] = 580, [3] = 186 },  -- attack, magic defense
  },
})

patch.enemy(files.battle.epevent, 214, {
  stats = {
    hp = 18392,
    elements = { [1] = 22, [2] = 17, [3] = 22, [4] = 20, [5] = 17, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10, [5] = 8 },
    derived = { [1] = 660, [3] = 198 },  -- attack, magic defense
  },
})

patch.enemy(files.battle.epevent, 215, {
  stats = {
    hp = 21260,
    elements = { [1] = 22, [2] = 17, [3] = 22, [4] = 20, [5] = 17, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10, [5] = 8 },
    derived = { [1] = 750, [3] = 228 },  -- attack, magic defense
  },
})

patch.enemy(files.battle.epevent, 216, {
  stats = {
    hp = 24290,
    elements = { [1] = 22, [2] = 17, [3] = 22, [4] = 20, [5] = 17, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10, [5] = 8 },
    derived = { [1] = 800, [3] = 248 },  -- attack, magic defense
  },
})

patch.enemy(files.battle.epevent, 217, {
  stats = {
    hp = 27643,
    elements = { [1] = 22, [2] = 17, [3] = 22, [4] = 20, [5] = 17, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10, [5] = 8 },
    derived = { [1] = 980, [3] = 303 },  -- attack, magic defense
  },
})

patch.enemy(files.battle.epevent, 218, {
  stats = {
    hp = 14241,
    elements = { [1] = 17, [2] = 20, [3] = 22, [4] = 22, [5] = 20, [6] = 17 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10, [5] = 8 },
    derived = { [1] = 550 },  -- attack
  },
})

patch.enemy(files.battle.epevent, 219, {
  stats = {
    hp = 16437,
    elements = { [1] = 17, [2] = 20, [3] = 22, [4] = 22, [5] = 20, [6] = 17 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10, [5] = 8 },
    derived = { [1] = 610 },  -- attack
  },
})

patch.enemy(files.battle.epevent, 220, {
  stats = {
    hp = 19877,
    elements = { [1] = 17, [2] = 20, [3] = 22, [4] = 22, [5] = 20, [6] = 17 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10, [5] = 8 },
    derived = { [1] = 670 },  -- attack
  },
})

patch.enemy(files.battle.epevent, 221, {
  stats = {
    hp = 22657,
    elements = { [1] = 17, [2] = 20, [3] = 22, [4] = 22, [5] = 20, [6] = 17 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10, [5] = 8 },
    derived = { [1] = 730 },  -- attack
  },
})

patch.enemy(files.battle.epevent, 222, {
  stats = {
    hp = 25314,
    elements = { [1] = 17, [2] = 20, [3] = 22, [4] = 22, [5] = 20, [6] = 17 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10, [5] = 8 },
    derived = { [1] = 800 },  -- attack
  },
})

patch.enemy(files.battle.epevent, 223, {
  stats = {
    hp = 13543,
    elements = { [1] = 17, [2] = 20, [3] = 17, [4] = 22, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10, [5] = 8 },
    stats = { [2] = 476 },  -- will
  },
})

patch.enemy(files.battle.epevent, 224, {
  stats = {
    hp = 15061,
    elements = { [1] = 17, [2] = 20, [3] = 17, [4] = 22, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10, [5] = 8 },
    stats = { [2] = 570 },  -- will
  },
})

patch.enemy(files.battle.epevent, 225, {
  stats = {
    hp = 18961,
    elements = { [1] = 17, [2] = 20, [3] = 17, [4] = 22, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10, [5] = 8 },
    stats = { [2] = 671 },  -- will
  },
})

patch.enemy(files.battle.epevent, 226, {
  stats = {
    hp = 21850,
    elements = { [1] = 17, [2] = 20, [3] = 17, [4] = 22, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10, [5] = 8 },
    stats = { [2] = 779 },  -- will
  },
})

patch.enemy(files.battle.epevent, 227, {
  stats = {
    hp = 23857,
    elements = { [1] = 17, [2] = 20, [3] = 17, [4] = 22, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10, [5] = 8 },
    stats = { [2] = 893 },  -- will
  },
})

patch.enemy(files.battle.epevent, 228, {
  stats = {
    hp = 18883,
    elements = { [1] = 15, [2] = 17, [3] = 22, [4] = 22, [5] = 20, [6] = 17 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10 },
    stats = { [5] = 245 },  -- quick
    derived = { [1] = 550, [2] = 407 },  -- attack, defense
  },
})

patch.enemy(files.battle.epevent, 229, {
  stats = {
    hp = 21788,
    elements = { [1] = 15, [2] = 17, [3] = 22, [4] = 22, [5] = 20, [6] = 17 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10 },
    stats = { [5] = 276 },  -- quick
    derived = { [1] = 642, [2] = 443 },  -- attack, defense
  },
})

patch.enemy(files.battle.epevent, 230, {
  stats = {
    hp = 23029,
    elements = { [1] = 15, [2] = 17, [3] = 22, [4] = 22, [5] = 20, [6] = 17 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10 },
    stats = { [5] = 320 },  -- quick
    derived = { [1] = 735, [2] = 485 },  -- attack, defense
  },
})

patch.enemy(files.battle.epevent, 231, {
  stats = {
    hp = 26462,
    elements = { [1] = 15, [2] = 17, [3] = 22, [4] = 22, [5] = 20, [6] = 17 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10 },
    stats = { [5] = 368 },  -- quick
    derived = { [1] = 788, [2] = 530 },  -- attack, defense
  },
})

patch.enemy(files.battle.epevent, 232, {
  stats = {
    hp = 31611,
    elements = { [1] = 15, [2] = 17, [3] = 22, [4] = 22, [5] = 20, [6] = 17 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10 },
    stats = { [5] = 415 },  -- quick
    derived = { [1] = 880, [2] = 580, [3] = 300 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.epevent, 233, {
  stats = {
    hp = 17052,
    elements = { [1] = 15, [2] = 20, [3] = 15, [4] = 22, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [9] = 4 },
    stats = { [5] = 93 },  -- quick
    derived = { [1] = 403, [3] = 130 },  -- attack, magic defense
  },
})

patch.enemy(files.battle.epevent, 234, {
  stats = {
    hp = 19796,
    elements = { [1] = 15, [2] = 20, [3] = 15, [4] = 22, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [9] = 4 },
    stats = { [5] = 106 },  -- quick
    derived = { [1] = 437, [3] = 160 },  -- attack, magic defense
  },
})

patch.enemy(files.battle.epevent, 235, {
  stats = {
    hp = 23792,
    elements = { [1] = 15, [2] = 20, [3] = 15, [4] = 22, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [9] = 4 },
    stats = { [5] = 118 },  -- quick
    derived = { [1] = 468, [3] = 200, [4] = 110 },  -- attack, magic defense, hit
  },
})

patch.enemy(files.battle.epevent, 236, {
  stats = {
    hp = 27496,
    elements = { [1] = 15, [2] = 20, [3] = 15, [4] = 22, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [9] = 4 },
    stats = { [5] = 133 },  -- quick
    derived = { [3] = 235, [4] = 110 },  -- magic defense, hit
  },
})

patch.enemy(files.battle.epevent, 237, {
  stats = {
    hp = 32409,
    elements = { [1] = 15, [2] = 20, [3] = 15, [4] = 22, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [9] = 4 },
    stats = { [5] = 165 },  -- quick
    derived = { [3] = 280 },  -- magic defense
  },
})

patch.enemy(files.battle.epevent, 238, {
  stats = {
    hp = 50471,
    elements = { [1] = 17, [2] = 20, [3] = 22, [4] = 22, [5] = 20, [6] = 17 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10, [9] = 8 },
    derived = { [3] = 503 },  -- magic defense
  },
})

patch.enemy(files.battle.epevent, 239, {
  stats = {
    exp = 48290,
    hp = 57486,
    elements = { [1] = 17, [2] = 20, [3] = 22, [4] = 22, [5] = 20, [6] = 17 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10, [9] = 8 },
    derived = { [3] = 558 },  -- magic defense
  },
})

patch.enemy(files.battle.epevent, 240, {
  stats = {
    rank = 17,
    exp = 52735,
    hp = 64604,
    elements = { [1] = 17, [2] = 20, [3] = 22, [4] = 22, [5] = 20, [6] = 17 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10, [9] = 8 },
    derived = { [3] = 608 },  -- magic defense
  },
})

patch.enemy(files.battle.epevent, 241, {
  stats = {
    exp = 56417,
    hp = 70136,
    elements = { [1] = 17, [2] = 20, [3] = 22, [4] = 22, [5] = 20, [6] = 17 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10, [9] = 8 },
    derived = { [3] = 652 },  -- magic defense
  },
})

patch.enemy(files.battle.epevent, 242, {
  stats = {
    exp = 58967,
    hp = 85818,
    elements = { [1] = 17, [2] = 20, [3] = 22, [4] = 22, [5] = 20, [6] = 17 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10, [9] = 8 },
    derived = { [3] = 777 },  -- magic defense
  },
  ai = function(self, battle, party, enemies)
    local step8

    step8 = function()
      if chance(71) then return move(moves.vigoros_charm_60, target.aika_first()) end
      if chance(81) then return attack(target.random_party()) end
      if chance(91) then return move(moves.random_fire, target.random_party()) end
      return move(moves.cannon_fire, target.random_party())
    end

    if self.used_move_this_round() then
      if chance(41) then return attack(target.random_party()) end
      if chance(71) then return move(moves.random_fire, target.random_party()) end
      if chance(81) then return move(moves.cannon_fire, target.random_party()) end
      return move(moves.vigoros_charm_60, target.aika_first())
    end
    if battle.round_is(1) then return step8() end
    if battle.round_is(4) then return step8() end
    if chance(11) then return attack(target.random_party()) end
    if chance(41) then return move(moves.random_fire, target.random_party()) end
    if chance(81) then return move(moves.cannon_fire, target.random_party()) end
    return move(moves.vigoros_charm_60, target.aika_first())
  end,
})

patch.enemy(files.battle.epevent, 243, {
  stats = {
    hp = 7080,
    elements = { [1] = 17, [2] = 22, [3] = 14, [4] = 14, [5] = 17, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 11 },
    derived = { [3] = 180 },  -- magic defense
  },
})

patch.enemy(files.battle.epevent, 244, {
  stats = {
    hp = 8092,
    elements = { [1] = 17, [2] = 22, [3] = 14, [4] = 14, [5] = 17, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 11 },
  },
})

patch.enemy(files.battle.epevent, 245, {
  stats = {
    hp = 10038,
    elements = { [1] = 17, [2] = 22, [3] = 14, [4] = 14, [5] = 17, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 11 },
  },
})

patch.enemy(files.battle.epevent, 246, {
  stats = {
    hp = 14665,
    elements = { [1] = 17, [2] = 22, [3] = 14, [4] = 14, [5] = 17, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 11 },
  },
})

patch.enemy(files.battle.epevent, 248, {
  stats = {
    exp = 4000,
    gold = 2000,
    hp = 8222,
    elements = { [1] = 22, [2] = 18, [3] = 22, [4] = 20, [5] = 18, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    statuses = { [5] = 10, [9] = 10 },
    drops = { [1] = { chance = 100, item = items.expensive_wheel } },
  },
})

patch.enemy(files.battle.epevent, 250, {
  stats = {
    exp = 4000,
    gold = 2000,
    hp = 8222,
    elements = { [1] = 22, [2] = 18, [3] = 22, [4] = 20, [5] = 18, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    statuses = { [5] = 10, [9] = 10 },
    drops = { [1] = { chance = 100, item = items.pharax_idol } },
  },
})

patch.enemy(files.battle.epevent, 251, {
  stats = {
    hp = 3526,
    elements = { [1] = 17, [2] = 20, [3] = 22, [4] = 22, [5] = 20, [6] = 17 },  -- green, red, purple, blue, yellow, silver
    stats = { [5] = 245 },  -- quick
    derived = { [1] = 431 },  -- attack
  },
})

patch.enemy(files.battle.epevent, 252, {
  stats = {
    hp = 4552,
    elements = { [1] = 17, [2] = 20, [3] = 22, [4] = 22, [5] = 20, [6] = 17 },  -- green, red, purple, blue, yellow, silver
    stats = { [5] = 275 },  -- quick
    derived = { [1] = 508 },  -- attack
  },
})

patch.enemy(files.battle.epevent, 254, {
  stats = {
    exp = 700,
    gold = 600,
    hp = 2000,
    elements = { [1] = 18, [2] = 20, [3] = 18, [4] = 22, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [5] = 15 },
    derived = { [3] = 342 },  -- magic defense
  },
})

patch.enemy(files.field.a017a_ep, 42, {
  stats = {
    exp = 1,
    elements = { [5] = 10, [6] = 20 },  -- yellow, silver
  },
})

patch.enemy(files.field.a017a_ep, 99, {
  stats = {
    rank = 35,
    hp = 5716,
    elements = { [1] = 18, [2] = 20, [3] = 18, [4] = 22, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 11, [3] = 0, [4] = 0, [5] = 8, [9] = 8 },
    stats = { [2] = 132, [3] = 141, [5] = 143 },  -- will, vigor, quick
    derived = { [1] = 350, [2] = 272, [3] = 225 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a020b_ep, 71, {
  stats = {
    hp = 3689,
    elements = { [1] = 22, [2] = 18, [3] = 22, [4] = 20, [5] = 18, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    statuses = { [5] = 15 },
    stats = { [2] = 132, [3] = 124, [5] = 193 },  -- will, vigor, quick
    derived = { [1] = 377, [2] = 300 },  -- attack, defense
  },
})

patch.enemy(files.field.a020b_ep, 99, {
  stats = {
    rank = 35,
    hp = 5716,
    elements = { [1] = 18, [2] = 20, [3] = 18, [4] = 22, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 11, [3] = 0, [4] = 0, [5] = 8, [9] = 8 },
    stats = { [2] = 132, [3] = 141, [5] = 143 },  -- will, vigor, quick
    derived = { [1] = 350, [2] = 272, [3] = 225 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a035b_ep, 60, {
  stats = {
    hp = 3383,
    elements = { [1] = 22, [2] = 18, [3] = 22, [4] = 20, [5] = 18, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    statuses = { [9] = 10 },
    stats = { [2] = 132, [3] = 104, [5] = 158 },  -- will, vigor, quick
    derived = { [1] = 395, [2] = 330, [3] = 254 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a035b_ep, 99, {
  stats = {
    rank = 35,
    hp = 5716,
    elements = { [1] = 18, [2] = 20, [3] = 18, [4] = 22, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 11, [3] = 0, [4] = 0, [5] = 8, [9] = 8 },
    stats = { [2] = 132, [3] = 141, [5] = 143 },  -- will, vigor, quick
    derived = { [1] = 350, [2] = 272, [3] = 225 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a035b_ep, 105, {
  stats = {
    rank = 20,
    hp = 3229,
    elements = { [1] = 18, [2] = 20, [3] = 18, [4] = 22, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    stats = { [2] = 132, [3] = 125, [5] = 146 },  -- will, vigor, quick
    derived = { [1] = 354, [2] = 344 },  -- attack, defense
    drops = { [1] = { chance = 5 } },
  },
})

patch.enemy(files.field.a099a_01ep, 3, {
  stats = {
    hp = 614,
    elements = { [1] = 22, [2] = 18, [3] = 22, [4] = 20, [5] = 18, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    derived = { [1] = 65, [2] = 90, [3] = 50 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a099a_01ep, 4, {
  stats = {
    hp = 1157,
    elements = { [1] = 20, [2] = 22, [3] = 18, [4] = 18, [5] = 18, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    stats = { [1] = 6, [2] = 38, [3] = 33, [4] = 15, [5] = 37 },  -- power, will, vigor, agile, quick
    derived = { [1] = 91, [2] = 79, [3] = 72 },  -- attack, defense, magic defense
    drops = { [1] = { chance = 15 } },
  },
})

patch.enemy(files.field.a099a_01ep, 15, {
  stats = {
    hp = 330,
    elements = { [1] = 20, [2] = 22, [3] = 18, [4] = 18, [5] = 22, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    stats = { [2] = 35, [5] = 36 },  -- will, quick
    derived = { [1] = 80 },  -- attack
  },
})

patch.enemy(files.field.a099a_01ep, 29, {
  stats = {
    hp = 55,
    elements = { [1] = 12, [2] = 9, [5] = 12 },  -- green, red, yellow
    derived = { [1] = 72, [3] = 104, [5] = 120 },  -- attack, magic defense, dodge
  },
})

patch.enemy(files.field.a099a_01ep, 99, {
  stats = {
    rank = 35,
    hp = 5716,
    elements = { [1] = 18, [2] = 20, [3] = 18, [4] = 22, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 11, [3] = 0, [4] = 0, [5] = 8, [9] = 8 },
    stats = { [2] = 132, [3] = 141, [5] = 143 },  -- will, vigor, quick
    derived = { [1] = 350, [2] = 272, [3] = 225 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a099a_02ep, 3, {
  stats = {
    hp = 614,
    elements = { [1] = 22, [2] = 18, [3] = 22, [4] = 20, [5] = 18, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    derived = { [1] = 65, [2] = 90, [3] = 50 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a099a_02ep, 4, {
  stats = {
    hp = 1157,
    elements = { [1] = 20, [2] = 22, [3] = 18, [4] = 18, [5] = 18, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    stats = { [1] = 6, [2] = 38, [3] = 33, [4] = 15, [5] = 37 },  -- power, will, vigor, agile, quick
    derived = { [1] = 91, [2] = 79, [3] = 72 },  -- attack, defense, magic defense
    drops = { [1] = { chance = 15 } },
  },
})

patch.enemy(files.field.a099a_02ep, 17, {
  stats = {
    hp = 569,
    elements = { [1] = 20, [2] = 22, [3] = 20, [4] = 18, [5] = 18, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [4] = 15, [5] = 15 },
    stats = { [2] = 55, [5] = 90 },  -- will, quick
    derived = { [1] = 108 },  -- attack
  },
})

patch.enemy(files.field.a099a_02ep, 18, {
  stats = {
    hp = 749,
    elements = { [1] = 22, [2] = 18, [3] = 22, [4] = 20, [5] = 18, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    statuses = { [5] = 18 },
  },
})

patch.enemy(files.field.a099a_02ep, 19, {
  stats = {
    hp = 746,
    elements = { [1] = 20, [2] = 22, [3] = 20, [4] = 18, [5] = 18, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 20 },
    stats = { [2] = 46 },  -- will
    drops = { [1] = { chance = 15 } },
  },
})

patch.enemy(files.field.a099a_02ep, 99, {
  stats = {
    rank = 35,
    hp = 5716,
    elements = { [1] = 18, [2] = 20, [3] = 18, [4] = 22, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 11, [3] = 0, [4] = 0, [5] = 8, [9] = 8 },
    stats = { [2] = 132, [3] = 141, [5] = 143 },  -- will, vigor, quick
    derived = { [1] = 350, [2] = 272, [3] = 225 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a099a_03ep, 13, {
  stats = {
    hp = 849,
    elements = { [1] = 22, [2] = 18, [3] = 22, [4] = 20, [5] = 18, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    stats = { [2] = 84, [3] = 44, [4] = 35, [5] = 99 },  -- will, vigor, agile, quick
    derived = { [1] = 159 },  -- attack
    drops = { [1] = { chance = 15 }, [2] = { chance = 15, item = items.eye_of_truth } },
  },
})

patch.enemy(files.field.a099a_03ep, 19, {
  stats = {
    hp = 746,
    elements = { [1] = 20, [2] = 22, [3] = 20, [4] = 18, [5] = 18, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 20 },
    stats = { [2] = 46 },  -- will
    drops = { [1] = { chance = 15 } },
  },
})

patch.enemy(files.field.a099a_03ep, 30, {
  stats = {
    hp = 182,
    elements = { [2] = 10, [3] = 11, [6] = 9 },  -- red, purple, silver
    derived = { [3] = 300, [5] = 120 },  -- magic defense, dodge
  },
})

patch.enemy(files.field.a099a_03ep, 93, {
  stats = {
    rank = 20,
    hp = 793,
    elements = { [1] = 22, [2] = 18, [3] = 22, [4] = 20, [5] = 18, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    stats = { [2] = 78, [3] = 53, [5] = 71 },  -- will, vigor, quick
    derived = { [1] = 140, [2] = 140 },  -- attack, defense
    drops = { [1] = { chance = 15 } },
  },
})

patch.enemy(files.field.a099a_03ep, 96, {
  stats = {
    hp = 1309,
    elements = { [1] = 18, [2] = 20, [3] = 18, [4] = 22, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    stats = { [2] = 72, [3] = 59, [5] = 73 },  -- will, vigor, quick
    derived = { [1] = 220 },  -- attack
    drops = { [1] = { chance = 5 } },
  },
})

patch.enemy(files.field.a099a_03ep, 99, {
  stats = {
    rank = 35,
    hp = 5716,
    elements = { [1] = 18, [2] = 20, [3] = 18, [4] = 22, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 11, [3] = 0, [4] = 0, [5] = 8, [9] = 8 },
    stats = { [2] = 132, [3] = 141, [5] = 143 },  -- will, vigor, quick
    derived = { [1] = 350, [2] = 272, [3] = 225 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a099a_04ep, 30, {
  stats = {
    hp = 182,
    elements = { [2] = 10, [3] = 11, [6] = 9 },  -- red, purple, silver
    derived = { [3] = 300, [5] = 120 },  -- magic defense, dodge
  },
})

patch.enemy(files.field.a099a_04ep, 64, {
  stats = {
    hp = 882,
    elements = { [1] = 20, [2] = 22, [3] = 18, [4] = 18, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    derived = { [1] = 150, [2] = 200, [3] = 180 },  -- attack, defense, magic defense
    drops = { [1] = { chance = 5 } },
  },
})

patch.enemy(files.field.a099a_04ep, 99, {
  stats = {
    rank = 35,
    hp = 5716,
    elements = { [1] = 18, [2] = 20, [3] = 18, [4] = 22, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 11, [3] = 0, [4] = 0, [5] = 8, [9] = 8 },
    stats = { [2] = 132, [3] = 141, [5] = 143 },  -- will, vigor, quick
    derived = { [1] = 350, [2] = 272, [3] = 225 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a099a_05ep, 12, {
  stats = {
    hp = 1191,
    elements = { [1] = 20, [2] = 22, [3] = 18, [4] = 18, [5] = 22, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 15, [4] = 15, [5] = 15, [9] = 15 },
    stats = { [2] = 100, [4] = 25, [5] = 143 },  -- will, agile, quick
    derived = { [1] = 166 },  -- attack
    drops = { [1] = { chance = 8 }, [2] = { chance = 15, item = items.ivy_band } },
  },
})

patch.enemy(files.field.a099a_05ep, 36, {
  stats = {
    rank = 25,
    hp = 1387,
    elements = { [1] = 20, [2] = 22, [3] = 18, [4] = 18, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 15, [2] = 10, [3] = 18, [4] = 18, [5] = 6, [9] = 6 },
    stats = { [2] = 75, [5] = 91 },  -- will, quick
    derived = { [1] = 184, [2] = 200 },  -- attack, defense
    drops = { [1] = { chance = 6 } },
  },
})

patch.enemy(files.field.a099a_05ep, 41, {
  stats = {
    hp = 276,
    elements = { [5] = 10, [6] = 11 },  -- yellow, silver
    statuses = { [1] = 10, [4] = 10, [5] = 10 },
    derived = { [3] = 380, [5] = 120 },  -- magic defense, dodge
    drops = { [1] = { chance = 7 } },
  },
})

patch.enemy(files.field.a099a_05ep, 64, {
  stats = {
    hp = 882,
    elements = { [1] = 20, [2] = 22, [3] = 18, [4] = 18, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    derived = { [1] = 150, [2] = 200, [3] = 180 },  -- attack, defense, magic defense
    drops = { [1] = { chance = 5 } },
  },
})

patch.enemy(files.field.a099a_05ep, 90, {
  stats = {
    hp = 1227,
    elements = { [1] = 22, [2] = 18, [3] = 22, [4] = 20, [5] = 18, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    statuses = { [6] = 15, [9] = 15 },
    stats = { [2] = 110, [5] = 130 },  -- will, quick
    derived = { [1] = 191 },  -- attack
  },
})

patch.enemy(files.field.a099a_05ep, 99, {
  stats = {
    rank = 35,
    hp = 5716,
    elements = { [1] = 18, [2] = 20, [3] = 18, [4] = 22, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 11, [3] = 0, [4] = 0, [5] = 8, [9] = 8 },
    stats = { [2] = 132, [3] = 141, [5] = 143 },  -- will, vigor, quick
    derived = { [1] = 350, [2] = 272, [3] = 225 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a099a_06ep, 12, {
  stats = {
    hp = 1191,
    elements = { [1] = 20, [2] = 22, [3] = 18, [4] = 18, [5] = 22, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 15, [4] = 15, [5] = 15, [9] = 15 },
    stats = { [2] = 100, [4] = 25, [5] = 143 },  -- will, agile, quick
    derived = { [1] = 166 },  -- attack
    drops = { [1] = { chance = 8 }, [2] = { chance = 15, item = items.ivy_band } },
  },
})

patch.enemy(files.field.a099a_06ep, 36, {
  stats = {
    rank = 25,
    hp = 1387,
    elements = { [1] = 20, [2] = 22, [3] = 18, [4] = 18, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 15, [2] = 10, [3] = 18, [4] = 18, [5] = 6, [9] = 6 },
    stats = { [2] = 75, [5] = 91 },  -- will, quick
    derived = { [1] = 184, [2] = 200 },  -- attack, defense
    drops = { [1] = { chance = 6 } },
  },
})

patch.enemy(files.field.a099a_06ep, 40, {
  stats = {
    rank = 30,
    hp = 2017,
    elements = { [1] = 22, [2] = 18, [3] = 22, [4] = 20, [5] = 18, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10, [5] = 18, [9] = 10 },
    stats = { [2] = 83, [3] = 105, [5] = 84 },  -- will, vigor, quick
    derived = { [1] = 283, [2] = 185 },  -- attack, defense
  },
})

patch.enemy(files.field.a099a_06ep, 41, {
  stats = {
    hp = 276,
    elements = { [5] = 10, [6] = 11 },  -- yellow, silver
    statuses = { [1] = 10, [4] = 10, [5] = 10 },
    derived = { [3] = 380, [5] = 120 },  -- magic defense, dodge
    drops = { [1] = { chance = 7 } },
  },
})

patch.enemy(files.field.a099a_06ep, 92, {
  stats = {
    hp = 1395,
    elements = { [1] = 22, [2] = 18, [3] = 22, [4] = 20, [5] = 18, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    statuses = { [3] = 10, [9] = 10 },
    stats = { [2] = 126, [3] = 68, [5] = 106 },  -- will, vigor, quick
    derived = { [1] = 234, [2] = 135 },  -- attack, defense
    drops = { [1] = { chance = 15 } },
  },
})

patch.enemy(files.field.a099a_06ep, 99, {
  stats = {
    rank = 35,
    hp = 5716,
    elements = { [1] = 18, [2] = 20, [3] = 18, [4] = 22, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 11, [3] = 0, [4] = 0, [5] = 8, [9] = 8 },
    stats = { [2] = 132, [3] = 141, [5] = 143 },  -- will, vigor, quick
    derived = { [1] = 350, [2] = 272, [3] = 225 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a099a_07ep, 88, {
  stats = {
    hp = 1647,
    elements = { [1] = 20, [2] = 22, [3] = 18, [4] = 18, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    stats = { [2] = 133, [5] = 122 },  -- will, quick
    derived = { [1] = 279 },  -- attack
    drops = { [1] = { chance = 15 } },
  },
})

patch.enemy(files.field.a099a_07ep, 95, {
  stats = {
    hp = 1773,
    elements = { [1] = 22, [2] = 18, [3] = 22, [4] = 20, [5] = 18, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    statuses = { [5] = 18, [9] = 6 },
    stats = { [5] = 113 },  -- quick
    derived = { [1] = 264, [2] = 238 },  -- attack, defense
    drops = { [1] = { chance = 8 } },
  },
})

patch.enemy(files.field.a099a_07ep, 97, {
  stats = {
    hp = 2031,
    elements = { [1] = 18, [2] = 20, [3] = 18, [4] = 22, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    stats = { [2] = 101, [5] = 102 },  -- will, quick
    derived = { [1] = 337 },  -- attack
    drops = { [1] = { chance = 15 } },
  },
})

patch.enemy(files.field.a099a_07ep, 99, {
  stats = {
    rank = 35,
    hp = 5716,
    elements = { [1] = 18, [2] = 20, [3] = 18, [4] = 22, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 11, [3] = 0, [4] = 0, [5] = 8, [9] = 8 },
    stats = { [2] = 132, [3] = 141, [5] = 143 },  -- will, vigor, quick
    derived = { [1] = 350, [2] = 272, [3] = 225 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a099a_07ep, 107, {
  stats = {
    hp = 1631,
    elements = { [1] = 22, [2] = 18, [3] = 22, [4] = 20, [5] = 18, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    stats = { [4] = 35 },  -- agile
    derived = { [1] = 251, [2] = 190 },  -- attack, defense
    drops = { [1] = { chance = 15 } },
  },
})

patch.enemy(files.field.a099a_07ep, 109, {
  stats = {
    hp = 393,
    elements = { [3] = 9, [5] = 10 },  -- purple, yellow
    derived = { [3] = 500, [5] = 120 },  -- magic defense, dodge
    drops = { [1] = { chance = 5 } },
  },
})

patch.enemy(files.field.a099a_08ep, 50, {
  stats = {
    rank = 25,
    hp = 2045,
    elements = { [1] = 22, [2] = 18, [3] = 22, [4] = 20, [5] = 18, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    statuses = { [2] = 10, [3] = 0, [4] = 6, [5] = 10, [9] = 18 },
    stats = { [2] = 136, [3] = 49 },  -- will, vigor
    derived = { [1] = 300, [2] = 330, [3] = 158, [5] = 15 },  -- attack, defense, magic defense, dodge
    drops = { [1] = { chance = 8 } },
  },
})

patch.enemy(files.field.a099a_08ep, 54, {
  stats = {
    exp = 100,
    gold = 1500,
    hp = 1205,
    elements = { [1] = 20, [2] = 22, [3] = 18, [4] = 18, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [4] = 18, [5] = 10, [9] = 10 },
    stats = { [4] = 35 },  -- agile
    derived = { [1] = 266, [3] = 608 },  -- attack, magic defense
    drops = { [1] = { chance = 8 } },
  },
})

patch.enemy(files.field.a099a_08ep, 86, {
  stats = {
    hp = 1509,
    elements = { [1] = 20, [2] = 22, [3] = 18, [4] = 18, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    stats = { [2] = 146, [5] = 136 },  -- will, quick
    derived = { [1] = 234 },  -- attack
  },
})

patch.enemy(files.field.a099a_08ep, 88, {
  stats = {
    hp = 1647,
    elements = { [1] = 20, [2] = 22, [3] = 18, [4] = 18, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    stats = { [2] = 133, [5] = 122 },  -- will, quick
    derived = { [1] = 279 },  -- attack
    drops = { [1] = { chance = 15 } },
  },
})

patch.enemy(files.field.a099a_08ep, 95, {
  stats = {
    hp = 1773,
    elements = { [1] = 22, [2] = 18, [3] = 22, [4] = 20, [5] = 18, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    statuses = { [5] = 18, [9] = 6 },
    stats = { [5] = 113 },  -- quick
    derived = { [1] = 264, [2] = 238 },  -- attack, defense
    drops = { [1] = { chance = 8 } },
  },
})

patch.enemy(files.field.a099a_08ep, 99, {
  stats = {
    rank = 35,
    hp = 5716,
    elements = { [1] = 18, [2] = 20, [3] = 18, [4] = 22, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 11, [3] = 0, [4] = 0, [5] = 8, [9] = 8 },
    stats = { [2] = 132, [3] = 141, [5] = 143 },  -- will, vigor, quick
    derived = { [1] = 350, [2] = 272, [3] = 225 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a099a_09ep, 31, {
  stats = {
    hp = 1957,
    elements = { [1] = 22, [2] = 18, [3] = 22, [4] = 20, [5] = 18, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    stats = { [2] = 130, [3] = 100, [4] = 15, [5] = 133 },  -- will, vigor, agile, quick
    derived = { [1] = 306, [2] = 171 },  -- attack, defense
    drops = { [1] = { chance = 15 } },
  },
})

patch.enemy(files.field.a099a_09ep, 44, {
  stats = {
    rank = 25,
    hp = 1858,
    elements = { [1] = 20, [2] = 22, [3] = 18, [4] = 18, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    stats = { [2] = 134, [3] = 90, [4] = 25, [5] = 185 },  -- will, vigor, agile, quick
    derived = { [1] = 337 },  -- attack
  },
})

patch.enemy(files.field.a099a_09ep, 51, {
  stats = {
    rank = 35,
    exp = 2122,
    hp = 2881,
    elements = { [1] = 20, [2] = 22, [3] = 18, [4] = 18, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [4] = 10 },
    stats = { [2] = 178, [3] = 124, [5] = 130 },  -- will, vigor, quick
    derived = { [1] = 364, [2] = 298, [3] = 228 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a099a_09ep, 54, {
  stats = {
    exp = 100,
    gold = 1500,
    hp = 1205,
    elements = { [1] = 20, [2] = 22, [3] = 18, [4] = 18, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [4] = 18, [5] = 10, [9] = 10 },
    stats = { [4] = 35 },  -- agile
    derived = { [1] = 266, [3] = 608 },  -- attack, magic defense
    drops = { [1] = { chance = 8 } },
  },
})

patch.enemy(files.field.a099a_09ep, 85, {
  stats = {
    rank = 15,
    hp = 1143,
    elements = { [1] = 20, [2] = 22, [3] = 18, [4] = 18, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    stats = { [2] = 136, [3] = 55, [4] = 35 },  -- will, vigor, agile
    derived = { [1] = 352, [3] = 552 },  -- attack, magic defense
    drops = { [1] = { chance = 10 } },
  },
})

patch.enemy(files.field.a099a_09ep, 99, {
  stats = {
    rank = 35,
    hp = 5716,
    elements = { [1] = 18, [2] = 20, [3] = 18, [4] = 22, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 11, [3] = 0, [4] = 0, [5] = 8, [9] = 8 },
    stats = { [2] = 132, [3] = 141, [5] = 143 },  -- will, vigor, quick
    derived = { [1] = 350, [2] = 272, [3] = 225 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a099a_10ep, 54, {
  stats = {
    exp = 100,
    gold = 1500,
    hp = 1205,
    elements = { [1] = 20, [2] = 22, [3] = 18, [4] = 18, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [4] = 18, [5] = 10, [9] = 10 },
    stats = { [4] = 35 },  -- agile
    derived = { [1] = 266, [3] = 608 },  -- attack, magic defense
    drops = { [1] = { chance = 8 } },
  },
})

patch.enemy(files.field.a099a_10ep, 58, {
  stats = {
    hp = 382,
    statuses = { [9] = 10 },
    derived = { [3] = 600, [5] = 120 },  -- magic defense, dodge
    drops = { [1] = { chance = 8 } },
  },
})

patch.enemy(files.field.a099a_10ep, 63, {
  stats = {
    hp = 2466,
    elements = { [1] = 20, [2] = 22, [3] = 18, [4] = 18, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10, [4] = 10, [5] = 10, [9] = 15 },
    stats = { [2] = 150, [5] = 148 },  -- will, quick
    derived = { [1] = 307, [3] = 224 },  -- attack, magic defense
  },
})

patch.enemy(files.field.a099a_10ep, 85, {
  stats = {
    rank = 15,
    hp = 1143,
    elements = { [1] = 20, [2] = 22, [3] = 18, [4] = 18, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    stats = { [2] = 136, [3] = 55, [4] = 35 },  -- will, vigor, agile
    derived = { [1] = 352, [3] = 552 },  -- attack, magic defense
    drops = { [1] = { chance = 10 } },
  },
})

patch.enemy(files.field.a099a_10ep, 87, {
  stats = {
    hp = 2963,
    elements = { [1] = 22, [2] = 18, [3] = 22, [4] = 20, [5] = 18, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    stats = { [2] = 185, [5] = 154 },  -- will, quick
    derived = { [1] = 332, [3] = 358 },  -- attack, magic defense
    drops = { [1] = { chance = 10 } },
  },
})

patch.enemy(files.field.a099a_10ep, 99, {
  stats = {
    rank = 35,
    hp = 5716,
    elements = { [1] = 18, [2] = 20, [3] = 18, [4] = 22, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 11, [3] = 0, [4] = 0, [5] = 8, [9] = 8 },
    stats = { [2] = 132, [3] = 141, [5] = 143 },  -- will, vigor, quick
    derived = { [1] = 350, [2] = 272, [3] = 225 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a099a_11ep, 46, {
  stats = {
    hp = 3849,
    elements = { [1] = 22, [2] = 18, [3] = 22, [4] = 20, [5] = 18, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    statuses = { [5] = 16, [9] = 10 },
    stats = { [2] = 175, [5] = 186 },  -- will, quick
    derived = { [1] = 392, [2] = 157, [3] = 307 },  -- attack, defense, magic defense
    drops = { [1] = { chance = 10 } },
  },
})

patch.enemy(files.field.a099a_11ep, 68, {
  stats = {
    exp = 800,
    hp = 2888,
    elements = { [1] = 20, [2] = 22, [3] = 18, [4] = 18, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [3] = 15, [4] = 6, [5] = 6, [9] = 6 },
    stats = { [5] = 229 },  -- quick
    derived = { [1] = 452 },  -- attack
    drops = { [1] = { chance = 10 } },
  },
})

patch.enemy(files.field.a099a_11ep, 84, {
  stats = {
    exp = 650,
    hp = 3778,
    elements = { [1] = 20, [2] = 22, [3] = 18, [4] = 18, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [2] = 10, [3] = 5, [4] = 18, [5] = 0, [6] = 10, [9] = 0 },
    stats = { [2] = 320, [3] = 138, [5] = 190 },  -- will, vigor, quick
    derived = { [1] = 440, [2] = 326 },  -- attack, defense
  },
})

patch.enemy(files.field.a099a_11ep, 89, {
  stats = {
    hp = 434,
    elements = { [1] = 20, [2] = 22, [3] = 18, [4] = 18, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    derived = { [3] = 700, [5] = 120 },  -- magic defense, dodge
    drops = { [1] = { chance = 10 } },
  },
})

patch.enemy(files.field.a099a_11ep, 99, {
  stats = {
    rank = 35,
    hp = 5716,
    elements = { [1] = 18, [2] = 20, [3] = 18, [4] = 22, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 11, [3] = 0, [4] = 0, [5] = 8, [9] = 8 },
    stats = { [2] = 132, [3] = 141, [5] = 143 },  -- will, vigor, quick
    derived = { [1] = 350, [2] = 272, [3] = 225 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a099a_12ep, 78, {
  stats = {
    rank = 20,
    exp = 900,
    gold = 600,
    hp = 4594,
    elements = { [1] = 22, [2] = 18, [3] = 20, [4] = 20, [5] = 22, [6] = 18 },  -- green, red, purple, blue, yellow, silver
    statuses = { [4] = 6, [9] = 15 },
    stats = { [1] = 49 },  -- power
    derived = { [1] = 700 },  -- attack
    drops = { [1] = { chance = 5 } },
  },
}, { here = true })

patch.enemy(files.field.a099a_12ep, 99, {
  stats = {
    rank = 35,
    hp = 5716,
    elements = { [1] = 18, [2] = 20, [3] = 18, [4] = 22, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 11, [3] = 0, [4] = 0, [5] = 8, [9] = 8 },
    stats = { [2] = 132, [3] = 141, [5] = 143 },  -- will, vigor, quick
    derived = { [1] = 350, [2] = 272, [3] = 225 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a099a_12ep, 110, {
  stats = {
    exp = 800,
    gold = 600,
    hp = 3800,
    elements = { [1] = 22, [2] = 18, [3] = 20, [4] = 20, [5] = 22, [6] = 18 },  -- green, red, purple, blue, yellow, silver
    statuses = { [2] = 5, [3] = 5, [4] = 18, [5] = 15, [9] = 10 },
    stats = { [1] = 49, [5] = 220 },  -- power, quick
    derived = { [1] = 640 },  -- attack
    drops = { [1] = { chance = 10 } },
  },
}, { here = true })

patch.enemy(files.field.a099a_12ep, 150, {
  stats = {
    exp = 6544,
    gold = 2500,
    hp = 20193,
    elements = { [1] = 18, [2] = 20, [3] = 22, [4] = 22, [5] = 20, [6] = 18 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 15, [2] = 0, [3] = 0, [4] = 6, [5] = 6, [9] = 18 },
    stats = { [2] = 167, [3] = 250, [5] = 214 },  -- will, vigor, quick
    derived = { [1] = 604, [2] = 384 },  -- attack, defense
  },
})

patch.enemy(files.field.a099a_13ep, 29, {
  stats = {
    hp = 55,
    elements = { [1] = 12, [2] = 9, [5] = 12 },  -- green, red, yellow
    derived = { [1] = 72, [3] = 104, [5] = 120 },  -- attack, magic defense, dodge
  },
})

patch.enemy(files.field.a099a_13ep, 30, {
  stats = {
    hp = 182,
    elements = { [2] = 10, [3] = 11, [6] = 9 },  -- red, purple, silver
    derived = { [3] = 300, [5] = 120 },  -- magic defense, dodge
  },
})

patch.enemy(files.field.a099a_13ep, 41, {
  stats = {
    hp = 276,
    elements = { [5] = 10, [6] = 11 },  -- yellow, silver
    statuses = { [1] = 10, [4] = 10, [5] = 10 },
    derived = { [3] = 380, [5] = 120 },  -- magic defense, dodge
    drops = { [1] = { chance = 7 } },
  },
})

patch.enemy(files.field.a099a_13ep, 58, {
  stats = {
    hp = 382,
    statuses = { [9] = 10 },
    derived = { [3] = 600, [5] = 120 },  -- magic defense, dodge
    drops = { [1] = { chance = 8 } },
  },
})

patch.enemy(files.field.a099a_13ep, 89, {
  stats = {
    hp = 434,
    elements = { [1] = 20, [2] = 22, [3] = 18, [4] = 18, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    derived = { [3] = 700, [5] = 120 },  -- magic defense, dodge
    drops = { [1] = { chance = 10 } },
  },
})

patch.enemy(files.field.a099a_13ep, 99, {
  stats = {
    rank = 35,
    hp = 5716,
    elements = { [1] = 18, [2] = 20, [3] = 18, [4] = 22, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 11, [3] = 0, [4] = 0, [5] = 8, [9] = 8 },
    stats = { [2] = 132, [3] = 141, [5] = 143 },  -- will, vigor, quick
    derived = { [1] = 350, [2] = 272, [3] = 225 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a099a_13ep, 109, {
  stats = {
    hp = 393,
    elements = { [3] = 9, [5] = 10 },  -- purple, yellow
    derived = { [3] = 500, [5] = 120 },  -- magic defense, dodge
    drops = { [1] = { chance = 5 } },
  },
})

patch.enemy(files.field.a099a_ep, 3, {
  stats = {
    hp = 614,
    elements = { [1] = 22, [2] = 18, [3] = 22, [4] = 20, [5] = 18, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    derived = { [1] = 65, [2] = 90, [3] = 50 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a099a_ep, 4, {
  stats = {
    hp = 1157,
    elements = { [1] = 20, [2] = 22, [3] = 18, [4] = 18, [5] = 18, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    stats = { [1] = 6, [2] = 38, [3] = 33, [4] = 15, [5] = 37 },  -- power, will, vigor, agile, quick
    derived = { [1] = 91, [2] = 79, [3] = 72 },  -- attack, defense, magic defense
    drops = { [1] = { chance = 15 } },
  },
})

patch.enemy(files.field.a099a_ep, 12, {
  stats = {
    hp = 1191,
    elements = { [1] = 20, [2] = 22, [3] = 18, [4] = 18, [5] = 22, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 15, [4] = 15, [5] = 15, [9] = 15 },
    stats = { [2] = 100, [4] = 25, [5] = 143 },  -- will, agile, quick
    derived = { [1] = 166 },  -- attack
    drops = { [1] = { chance = 8 }, [2] = { chance = 15, item = items.ivy_band } },
  },
})

patch.enemy(files.field.a099a_ep, 13, {
  stats = {
    hp = 849,
    elements = { [1] = 22, [2] = 18, [3] = 22, [4] = 20, [5] = 18, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    stats = { [2] = 84, [3] = 44, [4] = 35, [5] = 99 },  -- will, vigor, agile, quick
    derived = { [1] = 159 },  -- attack
    drops = { [1] = { chance = 15 }, [2] = { chance = 15, item = items.eye_of_truth } },
  },
})

patch.enemy(files.field.a099a_ep, 15, {
  stats = {
    hp = 330,
    elements = { [1] = 20, [2] = 22, [3] = 18, [4] = 18, [5] = 22, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    stats = { [2] = 35, [5] = 36 },  -- will, quick
    derived = { [1] = 80 },  -- attack
  },
})

patch.enemy(files.field.a099a_ep, 17, {
  stats = {
    hp = 569,
    elements = { [1] = 20, [2] = 22, [3] = 20, [4] = 18, [5] = 18, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [4] = 15, [5] = 15 },
    stats = { [2] = 55, [5] = 90 },  -- will, quick
    derived = { [1] = 108 },  -- attack
  },
})

patch.enemy(files.field.a099a_ep, 18, {
  stats = {
    hp = 749,
    elements = { [1] = 22, [2] = 18, [3] = 22, [4] = 20, [5] = 18, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    statuses = { [5] = 18 },
  },
})

patch.enemy(files.field.a099a_ep, 19, {
  stats = {
    hp = 746,
    elements = { [1] = 20, [2] = 22, [3] = 20, [4] = 18, [5] = 18, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 20 },
    stats = { [2] = 46 },  -- will
    drops = { [1] = { chance = 15 } },
  },
})

patch.enemy(files.field.a099a_ep, 29, {
  stats = {
    hp = 55,
    elements = { [1] = 12, [2] = 9, [5] = 12 },  -- green, red, yellow
    derived = { [1] = 72, [3] = 104, [5] = 120 },  -- attack, magic defense, dodge
  },
})

patch.enemy(files.field.a099a_ep, 30, {
  stats = {
    hp = 182,
    elements = { [2] = 10, [3] = 11, [6] = 9 },  -- red, purple, silver
    derived = { [3] = 300, [5] = 120 },  -- magic defense, dodge
  },
})

patch.enemy(files.field.a099a_ep, 31, {
  stats = {
    hp = 1957,
    elements = { [1] = 22, [2] = 18, [3] = 22, [4] = 20, [5] = 18, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    stats = { [2] = 130, [3] = 100, [4] = 15, [5] = 133 },  -- will, vigor, agile, quick
    derived = { [1] = 306, [2] = 171 },  -- attack, defense
    drops = { [1] = { chance = 15 } },
  },
})

patch.enemy(files.field.a099a_ep, 36, {
  stats = {
    rank = 25,
    hp = 1387,
    elements = { [1] = 20, [2] = 22, [3] = 18, [4] = 18, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 15, [2] = 10, [3] = 18, [4] = 18, [5] = 6, [9] = 6 },
    stats = { [2] = 75, [5] = 91 },  -- will, quick
    derived = { [1] = 184, [2] = 200 },  -- attack, defense
    drops = { [1] = { chance = 6 } },
  },
})

patch.enemy(files.field.a099a_ep, 40, {
  stats = {
    rank = 30,
    hp = 2017,
    elements = { [1] = 22, [2] = 18, [3] = 22, [4] = 20, [5] = 18, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10, [5] = 18, [9] = 10 },
    stats = { [2] = 83, [3] = 105, [5] = 84 },  -- will, vigor, quick
    derived = { [1] = 283, [2] = 185 },  -- attack, defense
  },
})

patch.enemy(files.field.a099a_ep, 41, {
  stats = {
    hp = 276,
    elements = { [5] = 10, [6] = 11 },  -- yellow, silver
    statuses = { [1] = 10, [4] = 10, [5] = 10 },
    derived = { [3] = 380, [5] = 120 },  -- magic defense, dodge
    drops = { [1] = { chance = 7 } },
  },
})

patch.enemy(files.field.a099a_ep, 44, {
  stats = {
    rank = 25,
    hp = 1858,
    elements = { [1] = 20, [2] = 22, [3] = 18, [4] = 18, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    stats = { [2] = 134, [3] = 90, [4] = 25, [5] = 185 },  -- will, vigor, agile, quick
    derived = { [1] = 337 },  -- attack
  },
})

patch.enemy(files.field.a099a_ep, 46, {
  stats = {
    hp = 3849,
    elements = { [1] = 22, [2] = 18, [3] = 22, [4] = 20, [5] = 18, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    statuses = { [5] = 16, [9] = 10 },
    stats = { [2] = 175, [5] = 186 },  -- will, quick
    derived = { [1] = 392, [2] = 157, [3] = 307 },  -- attack, defense, magic defense
    drops = { [1] = { chance = 10 } },
  },
})

patch.enemy(files.field.a099a_ep, 50, {
  stats = {
    rank = 25,
    hp = 2045,
    elements = { [1] = 22, [2] = 18, [3] = 22, [4] = 20, [5] = 18, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    statuses = { [2] = 10, [3] = 0, [4] = 6, [5] = 10, [9] = 18 },
    stats = { [2] = 136, [3] = 49 },  -- will, vigor
    derived = { [1] = 300, [2] = 330, [3] = 158, [5] = 15 },  -- attack, defense, magic defense, dodge
    drops = { [1] = { chance = 8 } },
  },
})

patch.enemy(files.field.a099a_ep, 51, {
  stats = {
    rank = 35,
    exp = 2122,
    hp = 2881,
    elements = { [1] = 20, [2] = 22, [3] = 18, [4] = 18, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [4] = 10 },
    stats = { [2] = 178, [3] = 124, [5] = 130 },  -- will, vigor, quick
    derived = { [1] = 364, [2] = 298, [3] = 228 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a099a_ep, 54, {
  stats = {
    exp = 100,
    gold = 1500,
    hp = 1205,
    elements = { [1] = 20, [2] = 22, [3] = 18, [4] = 18, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [4] = 18, [5] = 10, [9] = 10 },
    stats = { [4] = 35 },  -- agile
    derived = { [1] = 266, [3] = 608 },  -- attack, magic defense
    drops = { [1] = { chance = 8 } },
  },
})

patch.enemy(files.field.a099a_ep, 58, {
  stats = {
    hp = 382,
    statuses = { [9] = 10 },
    derived = { [3] = 600, [5] = 120 },  -- magic defense, dodge
    drops = { [1] = { chance = 8 } },
  },
})

patch.enemy(files.field.a099a_ep, 63, {
  stats = {
    hp = 2466,
    elements = { [1] = 20, [2] = 22, [3] = 18, [4] = 18, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10, [4] = 10, [5] = 10, [9] = 15 },
    stats = { [2] = 150, [5] = 148 },  -- will, quick
    derived = { [1] = 307, [3] = 224 },  -- attack, magic defense
  },
})

patch.enemy(files.field.a099a_ep, 64, {
  stats = {
    hp = 882,
    elements = { [1] = 20, [2] = 22, [3] = 18, [4] = 18, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    derived = { [1] = 150, [2] = 200, [3] = 180 },  -- attack, defense, magic defense
    drops = { [1] = { chance = 5 } },
  },
})

patch.enemy(files.field.a099a_ep, 68, {
  stats = {
    exp = 800,
    hp = 2888,
    elements = { [1] = 20, [2] = 22, [3] = 18, [4] = 18, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [3] = 15, [4] = 6, [5] = 6, [9] = 6 },
    stats = { [5] = 229 },  -- quick
    derived = { [1] = 452 },  -- attack
    drops = { [1] = { chance = 10 } },
  },
})

patch.enemy(files.field.a099a_ep, 78, {
  stats = {
    rank = 20,
    exp = 900,
    gold = 600,
    hp = 4594,
    elements = { [1] = 22, [2] = 18, [3] = 20, [4] = 20, [5] = 22, [6] = 18 },  -- green, red, purple, blue, yellow, silver
    statuses = { [4] = 6, [9] = 15 },
    stats = { [1] = 49 },  -- power
    derived = { [1] = 700 },  -- attack
    drops = { [1] = { chance = 5 } },
  },
}, { block = 12 })

patch.enemy(files.field.a099a_ep, 84, {
  stats = {
    exp = 650,
    hp = 3778,
    elements = { [1] = 20, [2] = 22, [3] = 18, [4] = 18, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [2] = 10, [3] = 5, [4] = 18, [5] = 0, [6] = 10, [9] = 0 },
    stats = { [2] = 320, [3] = 138, [5] = 190 },  -- will, vigor, quick
    derived = { [1] = 440, [2] = 326 },  -- attack, defense
  },
})

patch.enemy(files.field.a099a_ep, 85, {
  stats = {
    rank = 15,
    hp = 1143,
    elements = { [1] = 20, [2] = 22, [3] = 18, [4] = 18, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    stats = { [2] = 136, [3] = 55, [4] = 35 },  -- will, vigor, agile
    derived = { [1] = 352, [3] = 552 },  -- attack, magic defense
    drops = { [1] = { chance = 10 } },
  },
})

patch.enemy(files.field.a099a_ep, 86, {
  stats = {
    hp = 1509,
    elements = { [1] = 20, [2] = 22, [3] = 18, [4] = 18, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    stats = { [2] = 146, [5] = 136 },  -- will, quick
    derived = { [1] = 234 },  -- attack
  },
})

patch.enemy(files.field.a099a_ep, 87, {
  stats = {
    hp = 2963,
    elements = { [1] = 22, [2] = 18, [3] = 22, [4] = 20, [5] = 18, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    stats = { [2] = 185, [5] = 154 },  -- will, quick
    derived = { [1] = 332, [3] = 358 },  -- attack, magic defense
    drops = { [1] = { chance = 10 } },
  },
})

patch.enemy(files.field.a099a_ep, 88, {
  stats = {
    hp = 1647,
    elements = { [1] = 20, [2] = 22, [3] = 18, [4] = 18, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    stats = { [2] = 133, [5] = 122 },  -- will, quick
    derived = { [1] = 279 },  -- attack
    drops = { [1] = { chance = 15 } },
  },
})

patch.enemy(files.field.a099a_ep, 89, {
  stats = {
    hp = 434,
    elements = { [1] = 20, [2] = 22, [3] = 18, [4] = 18, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    derived = { [3] = 700, [5] = 120 },  -- magic defense, dodge
    drops = { [1] = { chance = 10 } },
  },
})

patch.enemy(files.field.a099a_ep, 90, {
  stats = {
    hp = 1227,
    elements = { [1] = 22, [2] = 18, [3] = 22, [4] = 20, [5] = 18, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    statuses = { [6] = 15, [9] = 15 },
    stats = { [2] = 110, [5] = 130 },  -- will, quick
    derived = { [1] = 191 },  -- attack
  },
})

patch.enemy(files.field.a099a_ep, 92, {
  stats = {
    hp = 1395,
    elements = { [1] = 22, [2] = 18, [3] = 22, [4] = 20, [5] = 18, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    statuses = { [3] = 10, [9] = 10 },
    stats = { [2] = 126, [3] = 68, [5] = 106 },  -- will, vigor, quick
    derived = { [1] = 234, [2] = 135 },  -- attack, defense
    drops = { [1] = { chance = 15 } },
  },
})

patch.enemy(files.field.a099a_ep, 93, {
  stats = {
    rank = 20,
    hp = 793,
    elements = { [1] = 22, [2] = 18, [3] = 22, [4] = 20, [5] = 18, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    stats = { [2] = 78, [3] = 53, [5] = 71 },  -- will, vigor, quick
    derived = { [1] = 140, [2] = 140 },  -- attack, defense
    drops = { [1] = { chance = 15 } },
  },
})

patch.enemy(files.field.a099a_ep, 95, {
  stats = {
    hp = 1773,
    elements = { [1] = 22, [2] = 18, [3] = 22, [4] = 20, [5] = 18, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    statuses = { [5] = 18, [9] = 6 },
    stats = { [5] = 113 },  -- quick
    derived = { [1] = 264, [2] = 238 },  -- attack, defense
    drops = { [1] = { chance = 8 } },
  },
})

patch.enemy(files.field.a099a_ep, 96, {
  stats = {
    hp = 1309,
    elements = { [1] = 18, [2] = 20, [3] = 18, [4] = 22, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    stats = { [2] = 72, [3] = 59, [5] = 73 },  -- will, vigor, quick
    derived = { [1] = 220 },  -- attack
    drops = { [1] = { chance = 5 } },
  },
})

patch.enemy(files.field.a099a_ep, 97, {
  stats = {
    hp = 2031,
    elements = { [1] = 18, [2] = 20, [3] = 18, [4] = 22, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    stats = { [2] = 101, [5] = 102 },  -- will, quick
    derived = { [1] = 337 },  -- attack
    drops = { [1] = { chance = 15 } },
  },
})

patch.enemy(files.field.a099a_ep, 99, {
  stats = {
    rank = 35,
    hp = 5716,
    elements = { [1] = 18, [2] = 20, [3] = 18, [4] = 22, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 11, [3] = 0, [4] = 0, [5] = 8, [9] = 8 },
    stats = { [2] = 132, [3] = 141, [5] = 143 },  -- will, vigor, quick
    derived = { [1] = 350, [2] = 272, [3] = 225 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a099a_ep, 107, {
  stats = {
    hp = 1631,
    elements = { [1] = 22, [2] = 18, [3] = 22, [4] = 20, [5] = 18, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    stats = { [4] = 35 },  -- agile
    derived = { [1] = 251, [2] = 190 },  -- attack, defense
    drops = { [1] = { chance = 15 } },
  },
})

patch.enemy(files.field.a099a_ep, 109, {
  stats = {
    hp = 393,
    elements = { [3] = 9, [5] = 10 },  -- purple, yellow
    derived = { [3] = 500, [5] = 120 },  -- magic defense, dodge
    drops = { [1] = { chance = 5 } },
  },
})

patch.enemy(files.field.a099a_ep, 110, {
  stats = {
    exp = 800,
    gold = 600,
    hp = 3800,
    elements = { [1] = 22, [2] = 18, [3] = 20, [4] = 20, [5] = 22, [6] = 18 },  -- green, red, purple, blue, yellow, silver
    statuses = { [2] = 5, [3] = 5, [4] = 18, [5] = 15, [9] = 10 },
    stats = { [1] = 49, [5] = 220 },  -- power, quick
    derived = { [1] = 640 },  -- attack
    drops = { [1] = { chance = 10 } },
  },
}, { block = 12 })

patch.enemy(files.field.a099a_ep, 150, {
  stats = {
    exp = 6544,
    gold = 2500,
    hp = 20193,
    elements = { [1] = 18, [2] = 20, [3] = 22, [4] = 22, [5] = 20, [6] = 18 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 15, [2] = 0, [3] = 0, [4] = 6, [5] = 6, [9] = 18 },
    stats = { [2] = 167, [3] = 250, [5] = 214 },  -- will, vigor, quick
    derived = { [1] = 604, [2] = 384 },  -- attack, defense
  },
})

patch.enemy(files.field.a101b_ep, 0, {
  stats = {
    hp = 180,
    elements = { [1] = 18, [2] = 20, [3] = 18, [4] = 22, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    derived = { [1] = 38, [2] = 43 },  -- attack, defense
  },
})

patch.enemy(files.field.a101b_ep, 1, {
  stats = {
    hp = 155,
    elements = { [1] = 18, [2] = 20, [3] = 18, [4] = 22, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
  },
})

patch.enemy(files.field.a101b_ep, 99, {
  stats = {
    rank = 35,
    hp = 5716,
    elements = { [1] = 18, [2] = 20, [3] = 18, [4] = 22, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 11, [3] = 0, [4] = 0, [5] = 8, [9] = 8 },
    stats = { [2] = 132, [3] = 141, [5] = 143 },  -- will, vigor, quick
    derived = { [1] = 350, [2] = 272, [3] = 225 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a103b_ep, 2, {
  stats = {
    hp = 604,
    elements = { [1] = 22, [2] = 18, [3] = 20, [4] = 20, [5] = 22, [6] = 18 },  -- green, red, purple, blue, yellow, silver
    stats = { [5] = 42 },  -- quick
    derived = { [1] = 116, [2] = 51 },  -- attack, defense
  },
})

patch.enemy(files.field.a103b_ep, 3, {
  stats = {
    hp = 614,
    elements = { [1] = 22, [2] = 18, [3] = 22, [4] = 20, [5] = 18, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    derived = { [1] = 65, [2] = 90, [3] = 50 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a103b_ep, 8, {
  stats = {
    hp = 380,
    elements = { [1] = 22, [2] = 18, [3] = 22, [4] = 20, [5] = 18, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    stats = { [2] = 35, [4] = 17, [5] = 40 },  -- will, agile, quick
    derived = { [1] = 77 },  -- attack
  },
})

patch.enemy(files.field.a103b_ep, 29, {
  stats = {
    hp = 55,
    elements = { [1] = 12, [2] = 9, [5] = 12 },  -- green, red, yellow
    derived = { [1] = 72, [3] = 104, [5] = 120 },  -- attack, magic defense, dodge
  },
})

patch.enemy(files.field.a103b_ep, 99, {
  stats = {
    rank = 35,
    hp = 5716,
    elements = { [1] = 18, [2] = 20, [3] = 18, [4] = 22, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 11, [3] = 0, [4] = 0, [5] = 8, [9] = 8 },
    stats = { [2] = 132, [3] = 141, [5] = 143 },  -- will, vigor, quick
    derived = { [1] = 350, [2] = 272, [3] = 225 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a103c_ep, 3, {
  stats = {
    hp = 614,
    elements = { [1] = 22, [2] = 18, [3] = 22, [4] = 20, [5] = 18, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    derived = { [1] = 65, [2] = 90, [3] = 50 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a103c_ep, 4, {
  stats = {
    hp = 1157,
    elements = { [1] = 20, [2] = 22, [3] = 18, [4] = 18, [5] = 18, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    stats = { [1] = 6, [2] = 38, [3] = 33, [4] = 15, [5] = 37 },  -- power, will, vigor, agile, quick
    derived = { [1] = 91, [2] = 79, [3] = 72 },  -- attack, defense, magic defense
    drops = { [1] = { chance = 15 } },
  },
})

patch.enemy(files.field.a103c_ep, 8, {
  stats = {
    hp = 380,
    elements = { [1] = 22, [2] = 18, [3] = 22, [4] = 20, [5] = 18, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    stats = { [2] = 35, [4] = 17, [5] = 40 },  -- will, agile, quick
    derived = { [1] = 77 },  -- attack
  },
})

patch.enemy(files.field.a103c_ep, 29, {
  stats = {
    hp = 55,
    elements = { [1] = 12, [2] = 9, [5] = 12 },  -- green, red, yellow
    derived = { [1] = 72, [3] = 104, [5] = 120 },  -- attack, magic defense, dodge
  },
})

patch.enemy(files.field.a103c_ep, 99, {
  stats = {
    rank = 35,
    hp = 5716,
    elements = { [1] = 18, [2] = 20, [3] = 18, [4] = 22, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 11, [3] = 0, [4] = 0, [5] = 8, [9] = 8 },
    stats = { [2] = 132, [3] = 141, [5] = 143 },  -- will, vigor, quick
    derived = { [1] = 350, [2] = 272, [3] = 225 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a103d_ep, 2, {
  stats = {
    hp = 604,
    elements = { [1] = 22, [2] = 18, [3] = 20, [4] = 20, [5] = 22, [6] = 18 },  -- green, red, purple, blue, yellow, silver
    stats = { [5] = 42 },  -- quick
    derived = { [1] = 116, [2] = 51 },  -- attack, defense
  },
})

patch.enemy(files.field.a103d_ep, 8, {
  stats = {
    hp = 380,
    elements = { [1] = 22, [2] = 18, [3] = 22, [4] = 20, [5] = 18, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    stats = { [2] = 35, [4] = 17, [5] = 40 },  -- will, agile, quick
    derived = { [1] = 77 },  -- attack
  },
})

patch.enemy(files.field.a103d_ep, 29, {
  stats = {
    hp = 55,
    elements = { [1] = 12, [2] = 9, [5] = 12 },  -- green, red, yellow
    derived = { [1] = 72, [3] = 104, [5] = 120 },  -- attack, magic defense, dodge
  },
})

patch.enemy(files.field.a103d_ep, 99, {
  stats = {
    rank = 35,
    hp = 5716,
    elements = { [1] = 18, [2] = 20, [3] = 18, [4] = 22, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 11, [3] = 0, [4] = 0, [5] = 8, [9] = 8 },
    stats = { [2] = 132, [3] = 141, [5] = 143 },  -- will, vigor, quick
    derived = { [1] = 350, [2] = 272, [3] = 225 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a103e_ep, 3, {
  stats = {
    hp = 614,
    elements = { [1] = 22, [2] = 18, [3] = 22, [4] = 20, [5] = 18, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    derived = { [1] = 65, [2] = 90, [3] = 50 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a103e_ep, 8, {
  stats = {
    hp = 380,
    elements = { [1] = 22, [2] = 18, [3] = 22, [4] = 20, [5] = 18, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    stats = { [2] = 35, [4] = 17, [5] = 40 },  -- will, agile, quick
    derived = { [1] = 77 },  -- attack
  },
})

patch.enemy(files.field.a103e_ep, 29, {
  stats = {
    hp = 55,
    elements = { [1] = 12, [2] = 9, [5] = 12 },  -- green, red, yellow
    derived = { [1] = 72, [3] = 104, [5] = 120 },  -- attack, magic defense, dodge
  },
})

patch.enemy(files.field.a103e_ep, 99, {
  stats = {
    rank = 35,
    hp = 5716,
    elements = { [1] = 18, [2] = 20, [3] = 18, [4] = 22, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 11, [3] = 0, [4] = 0, [5] = 8, [9] = 8 },
    stats = { [2] = 132, [3] = 141, [5] = 143 },  -- will, vigor, quick
    derived = { [1] = 350, [2] = 272, [3] = 225 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a106a_ep, 9, {
  stats = {
    hp = 663,
    elements = { [1] = 18, [2] = 20, [3] = 22, [4] = 22, [5] = 20, [6] = 18 },  -- green, red, purple, blue, yellow, silver
    stats = { [2] = 42, [3] = 33, [4] = 20, [5] = 62 },  -- will, vigor, agile, quick
    derived = { [1] = 95, [2] = 95 },  -- attack, defense
  },
})

patch.enemy(files.field.a106a_ep, 10, {
  stats = {
    hp = 1257,
    elements = { [1] = 20, [2] = 22, [3] = 18, [4] = 18, [5] = 22, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    stats = { [2] = 46, [3] = 34, [5] = 44 },  -- will, vigor, quick
    derived = { [1] = 127 },  -- attack
    drops = { [1] = { chance = 15 } },
  },
})

patch.enemy(files.field.a106a_ep, 17, {
  stats = {
    hp = 569,
    elements = { [1] = 20, [2] = 22, [3] = 20, [4] = 18, [5] = 18, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [4] = 15, [5] = 15 },
    stats = { [2] = 55, [5] = 90 },  -- will, quick
    derived = { [1] = 108 },  -- attack
  },
})

patch.enemy(files.field.a106a_ep, 23, {
  stats = {
    hp = 806,
    elements = { [1] = 20, [2] = 22, [3] = 18, [4] = 18, [5] = 22, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    statuses = { [9] = 18 },
    stats = { [3] = 33, [5] = 83 },  -- vigor, quick
    derived = { [1] = 125 },  -- attack
    drops = { [1] = { chance = 5 } },
  },
})

patch.enemy(files.field.a106a_ep, 34, {
  stats = {
    hp = 553,
    elements = { [1] = 13, [2] = 17, [3] = 10, [4] = 10, [5] = 13, [6] = 17 },  -- green, red, purple, blue, yellow, silver
    statuses = { [4] = 10, [5] = 10, [9] = 12 },
    stats = { [3] = 36, [5] = 39 },  -- vigor, quick
    drops = { [1] = { chance = 15 } },
  },
})

patch.enemy(files.field.a106a_ep, 99, {
  stats = {
    rank = 35,
    hp = 5716,
    elements = { [1] = 18, [2] = 20, [3] = 18, [4] = 22, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 11, [3] = 0, [4] = 0, [5] = 8, [9] = 8 },
    stats = { [2] = 132, [3] = 141, [5] = 143 },  -- will, vigor, quick
    derived = { [1] = 350, [2] = 272, [3] = 225 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a106c_ep, 9, {
  stats = {
    hp = 663,
    elements = { [1] = 18, [2] = 20, [3] = 22, [4] = 22, [5] = 20, [6] = 18 },  -- green, red, purple, blue, yellow, silver
    stats = { [2] = 42, [3] = 33, [4] = 20, [5] = 62 },  -- will, vigor, agile, quick
    derived = { [1] = 95, [2] = 95 },  -- attack, defense
  },
})

patch.enemy(files.field.a106c_ep, 10, {
  stats = {
    hp = 1257,
    elements = { [1] = 20, [2] = 22, [3] = 18, [4] = 18, [5] = 22, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    stats = { [2] = 46, [3] = 34, [5] = 44 },  -- will, vigor, quick
    derived = { [1] = 127 },  -- attack
    drops = { [1] = { chance = 15 } },
  },
})

patch.enemy(files.field.a106c_ep, 17, {
  stats = {
    hp = 569,
    elements = { [1] = 20, [2] = 22, [3] = 20, [4] = 18, [5] = 18, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [4] = 15, [5] = 15 },
    stats = { [2] = 55, [5] = 90 },  -- will, quick
    derived = { [1] = 108 },  -- attack
  },
})

patch.enemy(files.field.a106c_ep, 23, {
  stats = {
    hp = 806,
    elements = { [1] = 20, [2] = 22, [3] = 18, [4] = 18, [5] = 22, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    statuses = { [9] = 18 },
    stats = { [3] = 33, [5] = 83 },  -- vigor, quick
    derived = { [1] = 125 },  -- attack
    drops = { [1] = { chance = 5 } },
  },
})

patch.enemy(files.field.a106c_ep, 34, {
  stats = {
    hp = 553,
    elements = { [1] = 13, [2] = 17, [3] = 10, [4] = 10, [5] = 13, [6] = 17 },  -- green, red, purple, blue, yellow, silver
    statuses = { [4] = 10, [5] = 10, [9] = 12 },
    stats = { [3] = 36, [5] = 39 },  -- vigor, quick
    drops = { [1] = { chance = 15 } },
  },
})

patch.enemy(files.field.a106c_ep, 99, {
  stats = {
    rank = 35,
    hp = 5716,
    elements = { [1] = 18, [2] = 20, [3] = 18, [4] = 22, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 11, [3] = 0, [4] = 0, [5] = 8, [9] = 8 },
    stats = { [2] = 132, [3] = 141, [5] = 143 },  -- will, vigor, quick
    derived = { [1] = 350, [2] = 272, [3] = 225 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a109b_ep, 24, {
  stats = {
    hp = 1555,
    elements = { [1] = 18, [2] = 20, [3] = 22, [4] = 22, [5] = 20, [6] = 18 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10 },
    stats = { [2] = 65, [3] = 65 },  -- will, vigor
    derived = { [1] = 198, [2] = 250, [3] = 175 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a109b_ep, 27, {
  stats = {
    rank = 20,
    gold = 74,
    hp = 1031,
    elements = { [1] = 22, [2] = 18, [3] = 22, [4] = 20, [5] = 18, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    stats = { [2] = 80, [3] = 54 },  -- will, vigor
    derived = { [1] = 155 },  -- attack
    drops = { [1] = { chance = 15 } },
  },
})

patch.enemy(files.field.a109b_ep, 28, {
  stats = {
    hp = 1603,
    elements = { [1] = 20, [2] = 22, [3] = 18, [4] = 18, [5] = 22, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    stats = { [2] = 66, [3] = 46 },  -- will, vigor
    derived = { [1] = 183, [2] = 174 },  -- attack, defense
    drops = { [1] = { chance = 10 } },
  },
})

patch.enemy(files.field.a109b_ep, 30, {
  stats = {
    hp = 182,
    elements = { [2] = 10, [3] = 11, [6] = 9 },  -- red, purple, silver
    derived = { [3] = 300, [5] = 120 },  -- magic defense, dodge
  },
})

patch.enemy(files.field.a109b_ep, 93, {
  stats = {
    rank = 20,
    hp = 793,
    elements = { [1] = 22, [2] = 18, [3] = 22, [4] = 20, [5] = 18, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    stats = { [2] = 78, [3] = 53, [5] = 71 },  -- will, vigor, quick
    derived = { [1] = 140, [2] = 140 },  -- attack, defense
    drops = { [1] = { chance = 15 } },
  },
})

patch.enemy(files.field.a109c_ep, 24, {
  stats = {
    hp = 1555,
    elements = { [1] = 18, [2] = 20, [3] = 22, [4] = 22, [5] = 20, [6] = 18 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10 },
    stats = { [2] = 65, [3] = 65 },  -- will, vigor
    derived = { [1] = 198, [2] = 250, [3] = 175 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a109c_ep, 27, {
  stats = {
    rank = 20,
    gold = 74,
    hp = 1031,
    elements = { [1] = 22, [2] = 18, [3] = 22, [4] = 20, [5] = 18, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    stats = { [2] = 80, [3] = 54 },  -- will, vigor
    derived = { [1] = 155 },  -- attack
    drops = { [1] = { chance = 15 } },
  },
})

patch.enemy(files.field.a109c_ep, 28, {
  stats = {
    hp = 1603,
    elements = { [1] = 20, [2] = 22, [3] = 18, [4] = 18, [5] = 22, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    stats = { [2] = 66, [3] = 46 },  -- will, vigor
    derived = { [1] = 183, [2] = 174 },  -- attack, defense
    drops = { [1] = { chance = 10 } },
  },
})

patch.enemy(files.field.a109c_ep, 30, {
  stats = {
    hp = 182,
    elements = { [2] = 10, [3] = 11, [6] = 9 },  -- red, purple, silver
    derived = { [3] = 300, [5] = 120 },  -- magic defense, dodge
  },
})

patch.enemy(files.field.a109c_ep, 93, {
  stats = {
    rank = 20,
    hp = 793,
    elements = { [1] = 22, [2] = 18, [3] = 22, [4] = 20, [5] = 18, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    stats = { [2] = 78, [3] = 53, [5] = 71 },  -- will, vigor, quick
    derived = { [1] = 140, [2] = 140 },  -- attack, defense
    drops = { [1] = { chance = 15 } },
  },
})

patch.enemy(files.field.a109d_ep, 24, {
  stats = {
    hp = 1555,
    elements = { [1] = 18, [2] = 20, [3] = 22, [4] = 22, [5] = 20, [6] = 18 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10 },
    stats = { [2] = 65, [3] = 65 },  -- will, vigor
    derived = { [1] = 198, [2] = 250, [3] = 175 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a109d_ep, 25, {
  stats = {
    hp = 1076,
    elements = { [1] = 18, [2] = 20, [3] = 22, [4] = 22, [5] = 20, [6] = 18 },  -- green, red, purple, blue, yellow, silver
    statuses = { [4] = 15 },
    stats = { [2] = 90, [3] = 55, [4] = 15, [5] = 65 },  -- will, vigor, agile, quick
    derived = { [1] = 172, [2] = 164 },  -- attack, defense
    drops = { [1] = { chance = 8 } },
  },
})

patch.enemy(files.field.a109d_ep, 30, {
  stats = {
    hp = 182,
    elements = { [2] = 10, [3] = 11, [6] = 9 },  -- red, purple, silver
    derived = { [3] = 300, [5] = 120 },  -- magic defense, dodge
  },
})

patch.enemy(files.field.a109d_ep, 99, {
  stats = {
    rank = 35,
    hp = 5716,
    elements = { [1] = 18, [2] = 20, [3] = 18, [4] = 22, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 11, [3] = 0, [4] = 0, [5] = 8, [9] = 8 },
    stats = { [2] = 132, [3] = 141, [5] = 143 },  -- will, vigor, quick
    derived = { [1] = 350, [2] = 272, [3] = 225 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a111b_ep, 33, {
  stats = {
    rank = 18,
    hp = 2317,
    elements = { [1] = 20, [2] = 22, [3] = 18, [4] = 18, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 6, [4] = 6, [5] = 6, [9] = 18 },
    stats = { [2] = 110, [3] = 69, [5] = 81 },  -- will, vigor, quick
    derived = { [1] = 320, [2] = 169 },  -- attack, defense
    drops = { [1] = { chance = 20 } },
  },
})

patch.enemy(files.field.a111b_ep, 41, {
  stats = {
    hp = 276,
    elements = { [5] = 10, [6] = 11 },  -- yellow, silver
    statuses = { [1] = 10, [4] = 10, [5] = 10 },
    derived = { [3] = 380, [5] = 120 },  -- magic defense, dodge
    drops = { [1] = { chance = 7 } },
  },
})

patch.enemy(files.field.a111b_ep, 47, {
  stats = {
    rank = 20,
    hp = 1008,
    elements = { [1] = 20, [2] = 22, [3] = 18, [4] = 18, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10, [4] = 10, [5] = 10, [9] = 12 },
    stats = { [2] = 118, [5] = 83 },  -- will, quick
    derived = { [1] = 196, [2] = 188 },  -- attack, defense
    drops = { [1] = { chance = 10 } },
  },
})

patch.enemy(files.field.a111b_ep, 48, {
  stats = {
    rank = 35,
    hp = 1553,
    elements = { [1] = 18, [2] = 20, [3] = 18, [4] = 22, [5] = 18, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [4] = 6, [5] = 18, [9] = 6 },
    derived = { [1] = 244, [2] = 241 },  -- attack, defense
    drops = { [1] = { chance = 5 } },
  },
})

patch.enemy(files.field.a111b_ep, 73, {
  stats = {
    hp = 1495,
    elements = { [1] = 18, [2] = 20, [3] = 18, [4] = 22, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [4] = 10, [5] = 6, [6] = 18, [9] = 6 },
    stats = { [2] = 128, [3] = 95, [5] = 96 },  -- will, vigor, quick
    derived = { [1] = 196, [2] = 178 },  -- attack, defense
  },
})

patch.enemy(files.field.a111b_ep, 90, {
  stats = {
    hp = 1227,
    elements = { [1] = 22, [2] = 18, [3] = 22, [4] = 20, [5] = 18, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    statuses = { [6] = 15, [9] = 15 },
    stats = { [2] = 110, [5] = 130 },  -- will, quick
    derived = { [1] = 191 },  -- attack
  },
})

patch.enemy(files.field.a111b_ep, 99, {
  stats = {
    rank = 35,
    hp = 5716,
    elements = { [1] = 18, [2] = 20, [3] = 18, [4] = 22, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 11, [3] = 0, [4] = 0, [5] = 8, [9] = 8 },
    stats = { [2] = 132, [3] = 141, [5] = 143 },  -- will, vigor, quick
    derived = { [1] = 350, [2] = 272, [3] = 225 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a111c_ep, 33, {
  stats = {
    rank = 18,
    hp = 2317,
    elements = { [1] = 20, [2] = 22, [3] = 18, [4] = 18, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 6, [4] = 6, [5] = 6, [9] = 18 },
    stats = { [2] = 110, [3] = 69, [5] = 81 },  -- will, vigor, quick
    derived = { [1] = 320, [2] = 169 },  -- attack, defense
    drops = { [1] = { chance = 20 } },
  },
})

patch.enemy(files.field.a111c_ep, 41, {
  stats = {
    hp = 276,
    elements = { [5] = 10, [6] = 11 },  -- yellow, silver
    statuses = { [1] = 10, [4] = 10, [5] = 10 },
    derived = { [3] = 380, [5] = 120 },  -- magic defense, dodge
    drops = { [1] = { chance = 7 } },
  },
})

patch.enemy(files.field.a111c_ep, 47, {
  stats = {
    rank = 20,
    hp = 1008,
    elements = { [1] = 20, [2] = 22, [3] = 18, [4] = 18, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10, [4] = 10, [5] = 10, [9] = 12 },
    stats = { [2] = 118, [5] = 83 },  -- will, quick
    derived = { [1] = 196, [2] = 188 },  -- attack, defense
    drops = { [1] = { chance = 10 } },
  },
})

patch.enemy(files.field.a111c_ep, 48, {
  stats = {
    rank = 35,
    hp = 1553,
    elements = { [1] = 18, [2] = 20, [3] = 18, [4] = 22, [5] = 18, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [4] = 6, [5] = 18, [9] = 6 },
    derived = { [1] = 244, [2] = 241 },  -- attack, defense
    drops = { [1] = { chance = 5 } },
  },
})

patch.enemy(files.field.a111c_ep, 73, {
  stats = {
    hp = 1495,
    elements = { [1] = 18, [2] = 20, [3] = 18, [4] = 22, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [4] = 10, [5] = 6, [6] = 18, [9] = 6 },
    stats = { [2] = 128, [3] = 95, [5] = 96 },  -- will, vigor, quick
    derived = { [1] = 196, [2] = 178 },  -- attack, defense
  },
})

patch.enemy(files.field.a111c_ep, 90, {
  stats = {
    hp = 1227,
    elements = { [1] = 22, [2] = 18, [3] = 22, [4] = 20, [5] = 18, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    statuses = { [6] = 15, [9] = 15 },
    stats = { [2] = 110, [5] = 130 },  -- will, quick
    derived = { [1] = 191 },  -- attack
  },
})

patch.enemy(files.field.a111c_ep, 99, {
  stats = {
    rank = 35,
    hp = 5716,
    elements = { [1] = 18, [2] = 20, [3] = 18, [4] = 22, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 11, [3] = 0, [4] = 0, [5] = 8, [9] = 8 },
    stats = { [2] = 132, [3] = 141, [5] = 143 },  -- will, vigor, quick
    derived = { [1] = 350, [2] = 272, [3] = 225 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a111d_ep, 33, {
  stats = {
    rank = 18,
    hp = 2317,
    elements = { [1] = 20, [2] = 22, [3] = 18, [4] = 18, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 6, [4] = 6, [5] = 6, [9] = 18 },
    stats = { [2] = 110, [3] = 69, [5] = 81 },  -- will, vigor, quick
    derived = { [1] = 320, [2] = 169 },  -- attack, defense
    drops = { [1] = { chance = 20 } },
  },
})

patch.enemy(files.field.a111d_ep, 41, {
  stats = {
    hp = 276,
    elements = { [5] = 10, [6] = 11 },  -- yellow, silver
    statuses = { [1] = 10, [4] = 10, [5] = 10 },
    derived = { [3] = 380, [5] = 120 },  -- magic defense, dodge
    drops = { [1] = { chance = 7 } },
  },
})

patch.enemy(files.field.a111d_ep, 47, {
  stats = {
    rank = 20,
    hp = 1008,
    elements = { [1] = 20, [2] = 22, [3] = 18, [4] = 18, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10, [4] = 10, [5] = 10, [9] = 12 },
    stats = { [2] = 118, [5] = 83 },  -- will, quick
    derived = { [1] = 196, [2] = 188 },  -- attack, defense
    drops = { [1] = { chance = 10 } },
  },
})

patch.enemy(files.field.a111d_ep, 48, {
  stats = {
    rank = 35,
    hp = 1553,
    elements = { [1] = 18, [2] = 20, [3] = 18, [4] = 22, [5] = 18, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [4] = 6, [5] = 18, [9] = 6 },
    derived = { [1] = 244, [2] = 241 },  -- attack, defense
    drops = { [1] = { chance = 5 } },
  },
})

patch.enemy(files.field.a111d_ep, 73, {
  stats = {
    hp = 1495,
    elements = { [1] = 18, [2] = 20, [3] = 18, [4] = 22, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [4] = 10, [5] = 6, [6] = 18, [9] = 6 },
    stats = { [2] = 128, [3] = 95, [5] = 96 },  -- will, vigor, quick
    derived = { [1] = 196, [2] = 178 },  -- attack, defense
  },
})

patch.enemy(files.field.a111d_ep, 90, {
  stats = {
    hp = 1227,
    elements = { [1] = 22, [2] = 18, [3] = 22, [4] = 20, [5] = 18, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    statuses = { [6] = 15, [9] = 15 },
    stats = { [2] = 110, [5] = 130 },  -- will, quick
    derived = { [1] = 191 },  -- attack
  },
})

patch.enemy(files.field.a111d_ep, 99, {
  stats = {
    rank = 35,
    hp = 5716,
    elements = { [1] = 18, [2] = 20, [3] = 18, [4] = 22, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 11, [3] = 0, [4] = 0, [5] = 8, [9] = 8 },
    stats = { [2] = 132, [3] = 141, [5] = 143 },  -- will, vigor, quick
    derived = { [1] = 350, [2] = 272, [3] = 225 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a112b_ep, 22, {
  stats = {
    hp = 1451,
    elements = { [1] = 20, [2] = 22, [3] = 18, [4] = 18, [5] = 22, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    statuses = { [4] = 5, [5] = 5, [9] = 15 },
    stats = { [2] = 147, [3] = 70, [5] = 133 },  -- will, vigor, quick
    derived = { [1] = 273, [5] = 14 },  -- attack, dodge
    drops = { [1] = { chance = 5 } },
  },
})

patch.enemy(files.field.a112b_ep, 35, {
  stats = {
    rank = 35,
    exp = 350,
    hp = 2200,
    elements = { [1] = 18, [2] = 20, [3] = 22, [4] = 22, [5] = 20, [6] = 18 },  -- green, red, purple, blue, yellow, silver
    statuses = { [4] = 6, [5] = 18, [6] = 6, [9] = 12 },
    stats = { [2] = 117, [3] = 104, [5] = 116 },  -- will, vigor, quick
    derived = { [1] = 285, [2] = 212, [3] = 222 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a112b_ep, 38, {
  stats = {
    gold = 300,
    hp = 5433,
    elements = { [1] = 20, [2] = 22, [3] = 18, [4] = 18, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 15, [2] = 6, [3] = 6, [4] = 6, [5] = 15, [9] = 15 },
    stats = { [2] = 116, [3] = 126 },  -- will, vigor
    derived = { [1] = 320, [2] = 222, [3] = 142 },  -- attack, defense, magic defense
    drops = { [1] = { chance = 20 } },
  },
})

patch.enemy(files.field.a112b_ep, 39, {
  stats = {
    hp = 1385,
    elements = { [1] = 15, [2] = 20, [3] = 14, [4] = 14, [5] = 14, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    statuses = { [4] = 10, [5] = 10, [9] = 10 },
    stats = { [2] = 116, [3] = 106 },  -- will, vigor
    derived = { [1] = 266, [2] = 250 },  -- attack, defense
    drops = { [1] = { chance = 5 } },
  },
})

patch.enemy(files.field.a112b_ep, 92, {
  stats = {
    hp = 1395,
    elements = { [1] = 22, [2] = 18, [3] = 22, [4] = 20, [5] = 18, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    statuses = { [3] = 10, [9] = 10 },
    stats = { [2] = 126, [3] = 68, [5] = 106 },  -- will, vigor, quick
    derived = { [1] = 234, [2] = 135 },  -- attack, defense
    drops = { [1] = { chance = 15 } },
  },
})

patch.enemy(files.field.a112b_ep, 94, {
  stats = {
    hp = 1350,
    elements = { [1] = 18, [2] = 20, [3] = 22, [4] = 22, [5] = 20, [6] = 18 },  -- green, red, purple, blue, yellow, silver
    statuses = { [2] = 20, [4] = 18, [5] = 10, [9] = 6 },
    stats = { [2] = 126, [3] = 104, [5] = 140 },  -- will, vigor, quick
    derived = { [1] = 265 },  -- attack
  },
})

patch.enemy(files.field.a112b_ep, 99, {
  stats = {
    rank = 35,
    hp = 5716,
    elements = { [1] = 18, [2] = 20, [3] = 18, [4] = 22, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 11, [3] = 0, [4] = 0, [5] = 8, [9] = 8 },
    stats = { [2] = 132, [3] = 141, [5] = 143 },  -- will, vigor, quick
    derived = { [1] = 350, [2] = 272, [3] = 225 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a114a_ep, 42, {
  stats = {
    exp = 1,
    elements = { [5] = 10, [6] = 20 },  -- yellow, silver
  },
})

patch.enemy(files.field.a114a_ep, 99, {
  stats = {
    rank = 35,
    hp = 5716,
    elements = { [1] = 18, [2] = 20, [3] = 18, [4] = 22, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 11, [3] = 0, [4] = 0, [5] = 8, [9] = 8 },
    stats = { [2] = 132, [3] = 141, [5] = 143 },  -- will, vigor, quick
    derived = { [1] = 350, [2] = 272, [3] = 225 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a115b_ep, 11, {
  stats = {
    exp = 205,
    hp = 2017,
    elements = { [1] = 20, [2] = 22, [3] = 20, [4] = 18, [5] = 18, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [4] = 8, [5] = 8, [6] = 18 },
    stats = { [2] = 160, [3] = 77, [5] = 80 },  -- will, vigor, quick
    derived = { [1] = 270, [2] = 214, [3] = 184 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a115b_ep, 20, {
  stats = {
    hp = 1527,
    elements = { [1] = 22, [2] = 18, [3] = 22, [4] = 20, [5] = 18, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    statuses = { [3] = 15, [5] = 10, [9] = 5 },
    stats = { [2] = 120, [5] = 157 },  -- will, quick
    derived = { [1] = 246, [3] = 171, [5] = 20 },  -- attack, magic defense, dodge
    drops = { [1] = { chance = 10 }, [2] = { chance = 10 } },
  },
})

patch.enemy(files.field.a115b_ep, 21, {
  stats = {
    hp = 1457,
    elements = { [1] = 20, [2] = 22, [3] = 18, [4] = 18, [5] = 22, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    statuses = { [4] = 6, [5] = 18, [6] = 6, [9] = 10 },
    stats = { [2] = 160 },  -- will
    derived = { [1] = 261, [2] = 246, [3] = 246 },  -- attack, defense, magic defense
    drops = { [1] = { chance = 15, item = items.eye_of_truth } },
  },
})

patch.enemy(files.field.a115b_ep, 26, {
  stats = {
    exp = 103,
    hp = 1430,
    elements = { [1] = 18, [2] = 20, [3] = 22, [4] = 22, [5] = 20, [6] = 18 },  -- green, red, purple, blue, yellow, silver
    statuses = { [3] = 5, [4] = 15, [5] = 5 },
    stats = { [2] = 96, [3] = 74, [5] = 166 },  -- will, vigor, quick
    derived = { [1] = 261, [2] = 214, [3] = 184 },  -- attack, defense, magic defense
    drops = { [1] = { chance = 3 } },
  },
})

patch.enemy(files.field.a115b_ep, 50, {
  stats = {
    rank = 25,
    hp = 2045,
    elements = { [1] = 22, [2] = 18, [3] = 22, [4] = 20, [5] = 18, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    statuses = { [2] = 10, [3] = 0, [4] = 6, [5] = 10, [9] = 18 },
    stats = { [2] = 136, [3] = 49 },  -- will, vigor
    derived = { [1] = 300, [2] = 330, [3] = 158, [5] = 15 },  -- attack, defense, magic defense, dodge
    drops = { [1] = { chance = 8 } },
  },
})

patch.enemy(files.field.a115b_ep, 99, {
  stats = {
    rank = 35,
    hp = 5716,
    elements = { [1] = 18, [2] = 20, [3] = 18, [4] = 22, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 11, [3] = 0, [4] = 0, [5] = 8, [9] = 8 },
    stats = { [2] = 132, [3] = 141, [5] = 143 },  -- will, vigor, quick
    derived = { [1] = 350, [2] = 272, [3] = 225 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a116a_ep, 75, {
  stats = {
    exp = 284,
    hp = 1507,
    elements = { [1] = 18, [2] = 20, [3] = 18, [4] = 22, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [3] = 6, [4] = 10, [6] = 6, [9] = 12 },
    stats = { [5] = 103 },  -- quick
    derived = { [2] = 333, [3] = 333 },  -- defense, magic defense
  },
})

patch.enemy(files.field.a116a_ep, 99, {
  stats = {
    rank = 35,
    hp = 5716,
    elements = { [1] = 18, [2] = 20, [3] = 18, [4] = 22, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 11, [3] = 0, [4] = 0, [5] = 8, [9] = 8 },
    stats = { [2] = 132, [3] = 141, [5] = 143 },  -- will, vigor, quick
    derived = { [1] = 350, [2] = 272, [3] = 225 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a116a_ep, 102, {
  stats = {
    hp = 2548,
    elements = { [1] = 18, [2] = 20, [3] = 18, [4] = 22, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [4] = 8 },
    stats = { [2] = 137, [3] = 116, [4] = 10, [5] = 140 },  -- will, vigor, agile, quick
    derived = { [1] = 342, [2] = 275 },  -- attack, defense
  },
})

patch.enemy(files.field.a116a_ep, 103, {
  stats = {
    hp = 1876,
    elements = { [1] = 18, [2] = 20, [3] = 18, [4] = 22, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    stats = { [2] = 153, [3] = 93, [4] = 15, [5] = 132 },  -- will, vigor, agile, quick
    derived = { [1] = 285, [2] = 212 },  -- attack, defense
  },
})

patch.enemy(files.field.a116a_ep, 104, {
  stats = {
    gold = 162,
    hp = 2078,
    elements = { [1] = 18, [2] = 20, [3] = 18, [4] = 22, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [4] = 5, [5] = 15, [9] = 5 },
    stats = { [2] = 139, [3] = 106, [4] = 15, [5] = 130 },  -- will, vigor, agile, quick
    derived = { [1] = 320, [2] = 265 },  -- attack, defense
    drops = { [1] = { chance = 5 } },
  },
})

patch.enemy(files.field.a116c_ep, 75, {
  stats = {
    exp = 284,
    hp = 1507,
    elements = { [1] = 18, [2] = 20, [3] = 18, [4] = 22, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [3] = 6, [4] = 10, [6] = 6, [9] = 12 },
    stats = { [5] = 103 },  -- quick
    derived = { [2] = 333, [3] = 333 },  -- defense, magic defense
  },
})

patch.enemy(files.field.a116c_ep, 99, {
  stats = {
    rank = 35,
    hp = 5716,
    elements = { [1] = 18, [2] = 20, [3] = 18, [4] = 22, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 11, [3] = 0, [4] = 0, [5] = 8, [9] = 8 },
    stats = { [2] = 132, [3] = 141, [5] = 143 },  -- will, vigor, quick
    derived = { [1] = 350, [2] = 272, [3] = 225 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a116c_ep, 102, {
  stats = {
    hp = 2548,
    elements = { [1] = 18, [2] = 20, [3] = 18, [4] = 22, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [4] = 8 },
    stats = { [2] = 137, [3] = 116, [4] = 10, [5] = 140 },  -- will, vigor, agile, quick
    derived = { [1] = 342, [2] = 275 },  -- attack, defense
  },
})

patch.enemy(files.field.a116c_ep, 103, {
  stats = {
    hp = 1876,
    elements = { [1] = 18, [2] = 20, [3] = 18, [4] = 22, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    stats = { [2] = 153, [3] = 93, [4] = 15, [5] = 132 },  -- will, vigor, agile, quick
    derived = { [1] = 285, [2] = 212 },  -- attack, defense
  },
})

patch.enemy(files.field.a116c_ep, 104, {
  stats = {
    gold = 162,
    hp = 2078,
    elements = { [1] = 18, [2] = 20, [3] = 18, [4] = 22, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [4] = 5, [5] = 15, [9] = 5 },
    stats = { [2] = 139, [3] = 106, [4] = 15, [5] = 130 },  -- will, vigor, agile, quick
    derived = { [1] = 320, [2] = 265 },  -- attack, defense
    drops = { [1] = { chance = 5 } },
  },
})

patch.enemy(files.field.a116d_ep, 75, {
  stats = {
    exp = 284,
    hp = 1507,
    elements = { [1] = 18, [2] = 20, [3] = 18, [4] = 22, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [3] = 6, [4] = 10, [6] = 6, [9] = 12 },
    stats = { [5] = 103 },  -- quick
    derived = { [2] = 333, [3] = 333 },  -- defense, magic defense
  },
})

patch.enemy(files.field.a116d_ep, 99, {
  stats = {
    rank = 35,
    hp = 5716,
    elements = { [1] = 18, [2] = 20, [3] = 18, [4] = 22, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 11, [3] = 0, [4] = 0, [5] = 8, [9] = 8 },
    stats = { [2] = 132, [3] = 141, [5] = 143 },  -- will, vigor, quick
    derived = { [1] = 350, [2] = 272, [3] = 225 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a116d_ep, 102, {
  stats = {
    hp = 2548,
    elements = { [1] = 18, [2] = 20, [3] = 18, [4] = 22, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [4] = 8 },
    stats = { [2] = 137, [3] = 116, [4] = 10, [5] = 140 },  -- will, vigor, agile, quick
    derived = { [1] = 342, [2] = 275 },  -- attack, defense
  },
})

patch.enemy(files.field.a116d_ep, 103, {
  stats = {
    hp = 1876,
    elements = { [1] = 18, [2] = 20, [3] = 18, [4] = 22, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    stats = { [2] = 153, [3] = 93, [4] = 15, [5] = 132 },  -- will, vigor, agile, quick
    derived = { [1] = 285, [2] = 212 },  -- attack, defense
  },
})

patch.enemy(files.field.a116d_ep, 104, {
  stats = {
    gold = 162,
    hp = 2078,
    elements = { [1] = 18, [2] = 20, [3] = 18, [4] = 22, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [4] = 5, [5] = 15, [9] = 5 },
    stats = { [2] = 139, [3] = 106, [4] = 15, [5] = 130 },  -- will, vigor, agile, quick
    derived = { [1] = 320, [2] = 265 },  -- attack, defense
    drops = { [1] = { chance = 5 } },
  },
})

patch.enemy(files.field.a116e_ep, 75, {
  stats = {
    exp = 284,
    hp = 1507,
    elements = { [1] = 18, [2] = 20, [3] = 18, [4] = 22, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [3] = 6, [4] = 10, [6] = 6, [9] = 12 },
    stats = { [5] = 103 },  -- quick
    derived = { [2] = 333, [3] = 333 },  -- defense, magic defense
  },
})

patch.enemy(files.field.a116e_ep, 99, {
  stats = {
    rank = 35,
    hp = 5716,
    elements = { [1] = 18, [2] = 20, [3] = 18, [4] = 22, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 11, [3] = 0, [4] = 0, [5] = 8, [9] = 8 },
    stats = { [2] = 132, [3] = 141, [5] = 143 },  -- will, vigor, quick
    derived = { [1] = 350, [2] = 272, [3] = 225 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a116e_ep, 102, {
  stats = {
    hp = 2548,
    elements = { [1] = 18, [2] = 20, [3] = 18, [4] = 22, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [4] = 8 },
    stats = { [2] = 137, [3] = 116, [4] = 10, [5] = 140 },  -- will, vigor, agile, quick
    derived = { [1] = 342, [2] = 275 },  -- attack, defense
  },
})

patch.enemy(files.field.a116e_ep, 103, {
  stats = {
    hp = 1876,
    elements = { [1] = 18, [2] = 20, [3] = 18, [4] = 22, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    stats = { [2] = 153, [3] = 93, [4] = 15, [5] = 132 },  -- will, vigor, agile, quick
    derived = { [1] = 285, [2] = 212 },  -- attack, defense
  },
})

patch.enemy(files.field.a116e_ep, 104, {
  stats = {
    gold = 162,
    hp = 2078,
    elements = { [1] = 18, [2] = 20, [3] = 18, [4] = 22, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [4] = 5, [5] = 15, [9] = 5 },
    stats = { [2] = 139, [3] = 106, [4] = 15, [5] = 130 },  -- will, vigor, agile, quick
    derived = { [1] = 320, [2] = 265 },  -- attack, defense
    drops = { [1] = { chance = 5 } },
  },
})

patch.enemy(files.field.a116g_ep, 75, {
  stats = {
    exp = 284,
    hp = 1507,
    elements = { [1] = 18, [2] = 20, [3] = 18, [4] = 22, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [3] = 6, [4] = 10, [6] = 6, [9] = 12 },
    stats = { [5] = 103 },  -- quick
    derived = { [2] = 333, [3] = 333 },  -- defense, magic defense
  },
})

patch.enemy(files.field.a116g_ep, 99, {
  stats = {
    rank = 35,
    hp = 5716,
    elements = { [1] = 18, [2] = 20, [3] = 18, [4] = 22, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 11, [3] = 0, [4] = 0, [5] = 8, [9] = 8 },
    stats = { [2] = 132, [3] = 141, [5] = 143 },  -- will, vigor, quick
    derived = { [1] = 350, [2] = 272, [3] = 225 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a116g_ep, 102, {
  stats = {
    hp = 2548,
    elements = { [1] = 18, [2] = 20, [3] = 18, [4] = 22, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [4] = 8 },
    stats = { [2] = 137, [3] = 116, [4] = 10, [5] = 140 },  -- will, vigor, agile, quick
    derived = { [1] = 342, [2] = 275 },  -- attack, defense
  },
})

patch.enemy(files.field.a116g_ep, 103, {
  stats = {
    hp = 1876,
    elements = { [1] = 18, [2] = 20, [3] = 18, [4] = 22, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    stats = { [2] = 153, [3] = 93, [4] = 15, [5] = 132 },  -- will, vigor, agile, quick
    derived = { [1] = 285, [2] = 212 },  -- attack, defense
  },
})

patch.enemy(files.field.a116g_ep, 104, {
  stats = {
    gold = 162,
    hp = 2078,
    elements = { [1] = 18, [2] = 20, [3] = 18, [4] = 22, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [4] = 5, [5] = 15, [9] = 5 },
    stats = { [2] = 139, [3] = 106, [4] = 15, [5] = 130 },  -- will, vigor, agile, quick
    derived = { [1] = 320, [2] = 265 },  -- attack, defense
    drops = { [1] = { chance = 5 } },
  },
})

patch.enemy(files.field.a116h_ep, 75, {
  stats = {
    exp = 284,
    hp = 1507,
    elements = { [1] = 18, [2] = 20, [3] = 18, [4] = 22, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [3] = 6, [4] = 10, [6] = 6, [9] = 12 },
    stats = { [5] = 103 },  -- quick
    derived = { [2] = 333, [3] = 333 },  -- defense, magic defense
  },
})

patch.enemy(files.field.a116h_ep, 99, {
  stats = {
    rank = 35,
    hp = 5716,
    elements = { [1] = 18, [2] = 20, [3] = 18, [4] = 22, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 11, [3] = 0, [4] = 0, [5] = 8, [9] = 8 },
    stats = { [2] = 132, [3] = 141, [5] = 143 },  -- will, vigor, quick
    derived = { [1] = 350, [2] = 272, [3] = 225 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a116h_ep, 102, {
  stats = {
    hp = 2548,
    elements = { [1] = 18, [2] = 20, [3] = 18, [4] = 22, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [4] = 8 },
    stats = { [2] = 137, [3] = 116, [4] = 10, [5] = 140 },  -- will, vigor, agile, quick
    derived = { [1] = 342, [2] = 275 },  -- attack, defense
  },
})

patch.enemy(files.field.a116h_ep, 103, {
  stats = {
    hp = 1876,
    elements = { [1] = 18, [2] = 20, [3] = 18, [4] = 22, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    stats = { [2] = 153, [3] = 93, [4] = 15, [5] = 132 },  -- will, vigor, agile, quick
    derived = { [1] = 285, [2] = 212 },  -- attack, defense
  },
})

patch.enemy(files.field.a116h_ep, 104, {
  stats = {
    gold = 162,
    hp = 2078,
    elements = { [1] = 18, [2] = 20, [3] = 18, [4] = 22, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [4] = 5, [5] = 15, [9] = 5 },
    stats = { [2] = 139, [3] = 106, [4] = 15, [5] = 130 },  -- will, vigor, agile, quick
    derived = { [1] = 320, [2] = 265 },  -- attack, defense
    drops = { [1] = { chance = 5 } },
  },
})

patch.enemy(files.field.a121b_ep, 37, {
  stats = {
    rank = 25,
    exp = 540,
    hp = 2655,
    elements = { [1] = 20, [2] = 22, [3] = 18, [4] = 18, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [4] = 18, [5] = 6, [9] = 8 },
    stats = { [2] = 156, [3] = 73, [5] = 200 },  -- will, vigor, quick
    derived = { [1] = 360 },  -- attack
  },
})

patch.enemy(files.field.a121b_ep, 43, {
  stats = {
    rank = 15,
    exp = 640,
    hp = 2201,
    elements = { [1] = 22, [2] = 18, [3] = 22, [4] = 20, [5] = 18, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    statuses = { [4] = 18, [5] = 10, [9] = 6 },
    stats = { [2] = 128 },  -- will
    derived = { [1] = 304, [2] = 264, [3] = 264 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a121b_ep, 55, {
  stats = {
    exp = 1150,
    hp = 4022,
    elements = { [1] = 18, [2] = 22, [3] = 18, [4] = 18, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [4] = 6, [5] = 6, [9] = 18 },
    stats = { [2] = 165, [3] = 112, [5] = 120 },  -- will, vigor, quick
    derived = { [1] = 460, [2] = 270, [3] = 211 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a121b_ep, 57, {
  stats = {
    rank = 25,
    exp = 550,
    gold = 250,
    hp = 2577,
    elements = { [1] = 18, [2] = 20, [3] = 22, [4] = 22, [5] = 20, [6] = 18 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 15, [3] = 6, [4] = 6, [5] = 20, [6] = 6 },
    stats = { [2] = 187, [3] = 110, [4] = 15, [5] = 135 },  -- will, vigor, agile, quick
    derived = { [1] = 357, [2] = 292, [5] = 15 },  -- attack, defense, dodge
    drops = { [1] = { chance = 8 } },
  },
})

patch.enemy(files.field.a121b_ep, 58, {
  stats = {
    hp = 382,
    statuses = { [9] = 10 },
    derived = { [3] = 600, [5] = 120 },  -- magic defense, dodge
    drops = { [1] = { chance = 8 } },
  },
})

patch.enemy(files.field.a121b_ep, 99, {
  stats = {
    rank = 35,
    hp = 5716,
    elements = { [1] = 18, [2] = 20, [3] = 18, [4] = 22, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 11, [3] = 0, [4] = 0, [5] = 8, [9] = 8 },
    stats = { [2] = 132, [3] = 141, [5] = 143 },  -- will, vigor, quick
    derived = { [1] = 350, [2] = 272, [3] = 225 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a121c_ep, 37, {
  stats = {
    rank = 25,
    exp = 540,
    hp = 2655,
    elements = { [1] = 20, [2] = 22, [3] = 18, [4] = 18, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [4] = 18, [5] = 6, [9] = 8 },
    stats = { [2] = 156, [3] = 73, [5] = 200 },  -- will, vigor, quick
    derived = { [1] = 360 },  -- attack
  },
})

patch.enemy(files.field.a121c_ep, 43, {
  stats = {
    rank = 15,
    exp = 640,
    hp = 2201,
    elements = { [1] = 22, [2] = 18, [3] = 22, [4] = 20, [5] = 18, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    statuses = { [4] = 18, [5] = 10, [9] = 6 },
    stats = { [2] = 128 },  -- will
    derived = { [1] = 304, [2] = 264, [3] = 264 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a121c_ep, 55, {
  stats = {
    exp = 1150,
    hp = 4022,
    elements = { [1] = 18, [2] = 22, [3] = 18, [4] = 18, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [4] = 6, [5] = 6, [9] = 18 },
    stats = { [2] = 165, [3] = 112, [5] = 120 },  -- will, vigor, quick
    derived = { [1] = 460, [2] = 270, [3] = 211 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a121c_ep, 57, {
  stats = {
    rank = 25,
    exp = 550,
    gold = 250,
    hp = 2577,
    elements = { [1] = 18, [2] = 20, [3] = 22, [4] = 22, [5] = 20, [6] = 18 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 15, [3] = 6, [4] = 6, [5] = 20, [6] = 6 },
    stats = { [2] = 187, [3] = 110, [4] = 15, [5] = 135 },  -- will, vigor, agile, quick
    derived = { [1] = 357, [2] = 292, [5] = 15 },  -- attack, defense, dodge
    drops = { [1] = { chance = 8 } },
  },
})

patch.enemy(files.field.a121c_ep, 58, {
  stats = {
    hp = 382,
    statuses = { [9] = 10 },
    derived = { [3] = 600, [5] = 120 },  -- magic defense, dodge
    drops = { [1] = { chance = 8 } },
  },
})

patch.enemy(files.field.a121c_ep, 99, {
  stats = {
    rank = 35,
    hp = 5716,
    elements = { [1] = 18, [2] = 20, [3] = 18, [4] = 22, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 11, [3] = 0, [4] = 0, [5] = 8, [9] = 8 },
    stats = { [2] = 132, [3] = 141, [5] = 143 },  -- will, vigor, quick
    derived = { [1] = 350, [2] = 272, [3] = 225 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a122a_ep, 16, {
  stats = {
    rank = 15,
    hp = 1850,
    elements = { [1] = 20, [2] = 22, [3] = 20, [4] = 18, [5] = 18, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    stats = { [2] = 152, [3] = 103, [5] = 155 },  -- will, vigor, quick
    derived = { [1] = 336, [2] = 252, [3] = 236, [4] = 85 },  -- attack, defense, magic defense, hit
  },
})

patch.enemy(files.field.a122a_ep, 31, {
  stats = {
    hp = 1957,
    elements = { [1] = 22, [2] = 18, [3] = 22, [4] = 20, [5] = 18, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    stats = { [2] = 130, [3] = 100, [4] = 15, [5] = 133 },  -- will, vigor, agile, quick
    derived = { [1] = 306, [2] = 171 },  -- attack, defense
    drops = { [1] = { chance = 15 } },
  },
})

patch.enemy(files.field.a122a_ep, 45, {
  stats = {
    rank = 20,
    hp = 2285,
    elements = { [1] = 20, [2] = 22, [3] = 18, [4] = 18, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [3] = 15, [4] = 5, [6] = 5 },
    stats = { [2] = 152, [3] = 100 },  -- will, vigor
    derived = { [1] = 330, [2] = 234, [3] = 276 },  -- attack, defense, magic defense
    drops = { [1] = { chance = 6 } },
  },
})

patch.enemy(files.field.a122a_ep, 49, {
  stats = {
    rank = 15,
    exp = 881,
    gold = 150,
    hp = 1807,
    elements = { [1] = 20, [2] = 22, [3] = 18, [4] = 18, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [4] = 6, [5] = 18, [6] = 6 },
    stats = { [2] = 148, [3] = 98, [4] = 35, [5] = 189 },  -- will, vigor, agile, quick
    derived = { [1] = 314, [2] = 224 },  -- attack, defense
    drops = { [1] = { chance = 8 } },
  },
})

patch.enemy(files.field.a122a_ep, 54, {
  stats = {
    exp = 100,
    gold = 1500,
    hp = 1205,
    elements = { [1] = 20, [2] = 22, [3] = 18, [4] = 18, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [4] = 18, [5] = 10, [9] = 10 },
    stats = { [4] = 35 },  -- agile
    derived = { [1] = 266, [3] = 608 },  -- attack, magic defense
    drops = { [1] = { chance = 8 } },
  },
})

patch.enemy(files.field.a122a_ep, 61, {
  stats = {
    rank = 20,
    hp = 2077,
    elements = { [1] = 20, [2] = 22, [3] = 18, [4] = 18, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [4] = 18, [5] = 6, [6] = 6, [9] = 10 },
    stats = { [2] = 138, [3] = 115, [4] = 25, [5] = 142 },  -- will, vigor, agile, quick
    derived = { [1] = 316, [2] = 276 },  -- attack, defense
    drops = { [1] = { chance = 3 } },
  },
})

patch.enemy(files.field.a122a_ep, 85, {
  stats = {
    rank = 15,
    hp = 1143,
    elements = { [1] = 20, [2] = 22, [3] = 18, [4] = 18, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    stats = { [2] = 136, [3] = 55, [4] = 35 },  -- will, vigor, agile
    derived = { [1] = 352, [3] = 552 },  -- attack, magic defense
    drops = { [1] = { chance = 10 } },
  },
})

patch.enemy(files.field.a122a_ep, 99, {
  stats = {
    rank = 35,
    hp = 5716,
    elements = { [1] = 18, [2] = 20, [3] = 18, [4] = 22, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 11, [3] = 0, [4] = 0, [5] = 8, [9] = 8 },
    stats = { [2] = 132, [3] = 141, [5] = 143 },  -- will, vigor, quick
    derived = { [1] = 350, [2] = 272, [3] = 225 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a123b_ep, 66, {
  stats = {
    exp = 1000,
    hp = 4161,
    elements = { [1] = 20, [2] = 22, [3] = 18, [4] = 18, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [4] = 10, [5] = 6, [6] = 18 },
    stats = { [2] = 348, [3] = 108, [5] = 143 },  -- will, vigor, quick
    derived = { [1] = 500, [2] = 288 },  -- attack, defense
    drops = { [1] = { chance = 5 } },
  },
})

patch.enemy(files.field.a123b_ep, 68, {
  stats = {
    exp = 800,
    hp = 2888,
    elements = { [1] = 20, [2] = 22, [3] = 18, [4] = 18, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [3] = 15, [4] = 6, [5] = 6, [9] = 6 },
    stats = { [5] = 229 },  -- quick
    derived = { [1] = 452 },  -- attack
    drops = { [1] = { chance = 10 } },
  },
})

patch.enemy(files.field.a123b_ep, 74, {
  stats = {
    rank = 15,
    exp = 3000,
    hp = 6345,
    elements = { [1] = 20, [2] = 22, [3] = 18, [4] = 18, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 11, [4] = 10, [5] = 6, [6] = 18, [9] = 6 },
    stats = { [2] = 400, [5] = 130 },  -- will, quick
    derived = { [1] = 530, [2] = 405, [3] = 305 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a123b_ep, 81, {
  stats = {
    rank = 30,
    exp = 3000,
    hp = 8050,
    elements = { [1] = 20, [2] = 22, [3] = 18, [4] = 18, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10, [2] = 6, [3] = 6, [4] = 6, [5] = 18, [9] = 12 },
    stats = { [5] = 110 },  -- quick
    derived = { [1] = 575, [2] = 346, [3] = 300 },  -- attack, defense, magic defense
    drops = { [1] = { chance = 15 } },
  },
})

patch.enemy(files.field.a123b_ep, 84, {
  stats = {
    exp = 650,
    hp = 3778,
    elements = { [1] = 20, [2] = 22, [3] = 18, [4] = 18, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [2] = 10, [3] = 5, [4] = 18, [5] = 0, [6] = 10, [9] = 0 },
    stats = { [2] = 320, [3] = 138, [5] = 190 },  -- will, vigor, quick
    derived = { [1] = 440, [2] = 326 },  -- attack, defense
  },
})

patch.enemy(files.field.a123b_ep, 89, {
  stats = {
    hp = 434,
    elements = { [1] = 20, [2] = 22, [3] = 18, [4] = 18, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    derived = { [3] = 700, [5] = 120 },  -- magic defense, dodge
    drops = { [1] = { chance = 10 } },
  },
})

patch.enemy(files.field.a123b_ep, 99, {
  stats = {
    rank = 35,
    hp = 5716,
    elements = { [1] = 18, [2] = 20, [3] = 18, [4] = 22, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 11, [3] = 0, [4] = 0, [5] = 8, [9] = 8 },
    stats = { [2] = 132, [3] = 141, [5] = 143 },  -- will, vigor, quick
    derived = { [1] = 350, [2] = 272, [3] = 225 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a123d_ep, 66, {
  stats = {
    exp = 1000,
    hp = 4161,
    elements = { [1] = 20, [2] = 22, [3] = 18, [4] = 18, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [4] = 10, [5] = 6, [6] = 18 },
    stats = { [2] = 348, [3] = 108, [5] = 143 },  -- will, vigor, quick
    derived = { [1] = 500, [2] = 288 },  -- attack, defense
    drops = { [1] = { chance = 5 } },
  },
})

patch.enemy(files.field.a123d_ep, 68, {
  stats = {
    exp = 800,
    hp = 2888,
    elements = { [1] = 20, [2] = 22, [3] = 18, [4] = 18, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [3] = 15, [4] = 6, [5] = 6, [9] = 6 },
    stats = { [5] = 229 },  -- quick
    derived = { [1] = 452 },  -- attack
    drops = { [1] = { chance = 10 } },
  },
})

patch.enemy(files.field.a123d_ep, 74, {
  stats = {
    rank = 15,
    exp = 3000,
    hp = 6345,
    elements = { [1] = 20, [2] = 22, [3] = 18, [4] = 18, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 11, [4] = 10, [5] = 6, [6] = 18, [9] = 6 },
    stats = { [2] = 400, [5] = 130 },  -- will, quick
    derived = { [1] = 530, [2] = 405, [3] = 305 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a123d_ep, 81, {
  stats = {
    rank = 30,
    exp = 3000,
    hp = 8050,
    elements = { [1] = 20, [2] = 22, [3] = 18, [4] = 18, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10, [2] = 6, [3] = 6, [4] = 6, [5] = 18, [9] = 12 },
    stats = { [5] = 110 },  -- quick
    derived = { [1] = 575, [2] = 346, [3] = 300 },  -- attack, defense, magic defense
    drops = { [1] = { chance = 15 } },
  },
})

patch.enemy(files.field.a123d_ep, 84, {
  stats = {
    exp = 650,
    hp = 3778,
    elements = { [1] = 20, [2] = 22, [3] = 18, [4] = 18, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [2] = 10, [3] = 5, [4] = 18, [5] = 0, [6] = 10, [9] = 0 },
    stats = { [2] = 320, [3] = 138, [5] = 190 },  -- will, vigor, quick
    derived = { [1] = 440, [2] = 326 },  -- attack, defense
  },
})

patch.enemy(files.field.a123d_ep, 89, {
  stats = {
    hp = 434,
    elements = { [1] = 20, [2] = 22, [3] = 18, [4] = 18, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    derived = { [3] = 700, [5] = 120 },  -- magic defense, dodge
    drops = { [1] = { chance = 10 } },
  },
})

patch.enemy(files.field.a123d_ep, 99, {
  stats = {
    rank = 35,
    hp = 5716,
    elements = { [1] = 18, [2] = 20, [3] = 18, [4] = 22, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 11, [3] = 0, [4] = 0, [5] = 8, [9] = 8 },
    stats = { [2] = 132, [3] = 141, [5] = 143 },  -- will, vigor, quick
    derived = { [1] = 350, [2] = 272, [3] = 225 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a125a_ep, 52, {
  stats = {
    rank = 15,
    exp = 600,
    gold = 300,
    hp = 3617,
    elements = { [1] = 22, [2] = 18, [3] = 22, [4] = 20, [5] = 18, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    statuses = { [5] = 6, [6] = 6, [9] = 18 },
    stats = { [2] = 162, [3] = 90, [5] = 195 },  -- will, vigor, quick
    derived = { [1] = 460, [2] = 240, [3] = 210, [5] = 15 },  -- attack, defense, magic defense, dodge
  },
})

patch.enemy(files.field.a125a_ep, 53, {
  stats = {
    rank = 15,
    exp = 600,
    gold = 300,
    hp = 3900,
    elements = { [1] = 22, [2] = 18, [3] = 22, [4] = 20, [5] = 18, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    statuses = { [4] = 18, [5] = 10, [6] = 6, [9] = 6 },
    stats = { [2] = 172, [3] = 90, [5] = 165 },  -- will, vigor, quick
    derived = { [1] = 382, [2] = 285, [3] = 235, [5] = 15 },  -- attack, defense, magic defense, dodge
  },
})

patch.enemy(files.field.a125a_ep, 65, {
  stats = {
    rank = 15,
    hp = 4227,
    elements = { [1] = 18, [2] = 20, [3] = 22, [4] = 22, [5] = 20, [6] = 18 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 5, [3] = 18, [4] = 10, [5] = 6, [6] = 6, [9] = 6 },
    stats = { [5] = 143 },  -- quick
    derived = { [1] = 424 },  -- attack
    drops = { [1] = { chance = 5 } },
  },
})

patch.enemy(files.field.a125a_ep, 67, {
  stats = {
    hp = 5057,
    elements = { [1] = 22, [2] = 18, [3] = 22, [4] = 20, [5] = 18, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    statuses = { [5] = 18, [9] = 10 },
    stats = { [2] = 141, [3] = 131, [5] = 153 },  -- will, vigor, quick
    derived = { [1] = 540, [2] = 303 },  -- attack, defense
    drops = { [1] = { chance = 3 } },
  },
})

patch.enemy(files.field.a125a_ep, 82, {
  stats = {
    rank = 35,
    hp = 9545,
    elements = { [1] = 20, [2] = 22, [3] = 18, [4] = 18, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10, [2] = 0, [3] = 6, [4] = 0, [5] = 16, [9] = 18 },
    stats = { [2] = 143, [3] = 174, [5] = 208 },  -- will, vigor, quick
    derived = { [1] = 600, [2] = 378 },  -- attack, defense
  },
})

patch.enemy(files.field.a125a_ep, 98, {
  stats = {
    hp = 3478,
    elements = { [1] = 20, [2] = 22, [3] = 18, [4] = 18, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [3] = 15, [4] = 5, [5] = 15, [6] = 5 },
    stats = { [5] = 197 },  -- quick
    derived = { [1] = 388, [2] = 273 },  -- attack, defense
    drops = { [1] = { chance = 10 } },
  },
})

patch.enemy(files.field.a125a_ep, 99, {
  stats = {
    rank = 35,
    hp = 5716,
    elements = { [1] = 18, [2] = 20, [3] = 18, [4] = 22, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 11, [3] = 0, [4] = 0, [5] = 8, [9] = 8 },
    stats = { [2] = 132, [3] = 141, [5] = 143 },  -- will, vigor, quick
    derived = { [1] = 350, [2] = 272, [3] = 225 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a126b_ep, 69, {
  stats = {
    hp = 4015,
    elements = { [1] = 18, [2] = 20, [3] = 18, [4] = 22, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [4] = 6, [5] = 6, [9] = 18 },
    stats = { [2] = 144, [3] = 129, [5] = 192 },  -- will, vigor, quick
    derived = { [1] = 650, [2] = 440 },  -- attack, defense
  },
})

patch.enemy(files.field.a126b_ep, 70, {
  stats = {
    exp = 3000,
    gold = 2000,
    hp = 10550,
    elements = { [1] = 18, [2] = 20, [3] = 22, [4] = 22, [5] = 20, [6] = 18 },  -- green, red, purple, blue, yellow, silver
    statuses = { [4] = 6, [5] = 10, [9] = 18 },
    stats = { [2] = 154, [3] = 137, [5] = 180 },  -- will, vigor, quick
    derived = { [1] = 650, [2] = 450 },  -- attack, defense
  },
})

patch.enemy(files.field.a126b_ep, 91, {
  stats = {
    hp = 4226,
    elements = { [1] = 18, [2] = 20, [3] = 18, [4] = 22, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [4] = 5, [5] = 15, [6] = 5, [9] = 10 },
    stats = { [2] = 144, [3] = 139, [5] = 190 },  -- will, vigor, quick
    derived = { [1] = 514, [2] = 400, [3] = 310 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a126b_ep, 99, {
  stats = {
    rank = 35,
    hp = 5716,
    elements = { [1] = 18, [2] = 20, [3] = 18, [4] = 22, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 11, [3] = 0, [4] = 0, [5] = 8, [9] = 8 },
    stats = { [2] = 132, [3] = 141, [5] = 143 },  -- will, vigor, quick
    derived = { [1] = 350, [2] = 272, [3] = 225 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a126b_ep, 106, {
  stats = {
    exp = 760,
    gold = 300,
    hp = 4216,
    elements = { [1] = 18, [2] = 20, [3] = 18, [4] = 22, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [3] = 5, [4] = 18, [5] = 0, [9] = 10 },
    stats = { [3] = 136, [5] = 201 },  -- vigor, quick
    derived = { [1] = 479, [2] = 357 },  -- attack, defense
    drops = { [1] = { chance = 10 } },
  },
})

patch.enemy(files.field.a126d_ep, 69, {
  stats = {
    hp = 4015,
    elements = { [1] = 18, [2] = 20, [3] = 18, [4] = 22, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [4] = 6, [5] = 6, [9] = 18 },
    stats = { [2] = 144, [3] = 129, [5] = 192 },  -- will, vigor, quick
    derived = { [1] = 650, [2] = 440 },  -- attack, defense
  },
})

patch.enemy(files.field.a126d_ep, 70, {
  stats = {
    exp = 3000,
    gold = 2000,
    hp = 10550,
    elements = { [1] = 18, [2] = 20, [3] = 22, [4] = 22, [5] = 20, [6] = 18 },  -- green, red, purple, blue, yellow, silver
    statuses = { [4] = 6, [5] = 10, [9] = 18 },
    stats = { [2] = 154, [3] = 137, [5] = 180 },  -- will, vigor, quick
    derived = { [1] = 650, [2] = 450 },  -- attack, defense
  },
})

patch.enemy(files.field.a126d_ep, 91, {
  stats = {
    hp = 4226,
    elements = { [1] = 18, [2] = 20, [3] = 18, [4] = 22, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [4] = 5, [5] = 15, [6] = 5, [9] = 10 },
    stats = { [2] = 144, [3] = 139, [5] = 190 },  -- will, vigor, quick
    derived = { [1] = 514, [2] = 400, [3] = 310 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a126d_ep, 99, {
  stats = {
    rank = 35,
    hp = 5716,
    elements = { [1] = 18, [2] = 20, [3] = 18, [4] = 22, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 11, [3] = 0, [4] = 0, [5] = 8, [9] = 8 },
    stats = { [2] = 132, [3] = 141, [5] = 143 },  -- will, vigor, quick
    derived = { [1] = 350, [2] = 272, [3] = 225 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a126d_ep, 106, {
  stats = {
    exp = 760,
    gold = 300,
    hp = 4216,
    elements = { [1] = 18, [2] = 20, [3] = 18, [4] = 22, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [3] = 5, [4] = 18, [5] = 0, [9] = 10 },
    stats = { [3] = 136, [5] = 201 },  -- vigor, quick
    derived = { [1] = 479, [2] = 357 },  -- attack, defense
    drops = { [1] = { chance = 10 } },
  },
})

patch.enemy(files.field.a130b_ep, 56, {
  stats = {
    rank = 15,
    exp = 1800,
    gold = 700,
    hp = 4000,
    elements = { [1] = 18, [2] = 20, [3] = 18, [4] = 22, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10, [2] = 0, [3] = 6, [4] = 6, [5] = 12, [6] = 18, [9] = 6 },
    stats = { [2] = 620, [3] = 133, [5] = 230 },  -- will, vigor, quick
    derived = { [1] = 400, [2] = 330, [3] = 420, [4] = 90 },  -- attack, defense, magic defense, hit
    drops = { [1] = { chance = 6 } },
  },
})

patch.enemy(files.field.a130b_ep, 62, {
  stats = {
    rank = 35,
    exp = 1800,
    gold = 700,
    hp = 4800,
    elements = { [1] = 18, [2] = 20, [3] = 18, [4] = 22, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 11, [4] = 18, [5] = 18, [6] = 6 },
    stats = { [2] = 500, [3] = 180, [5] = 225 },  -- will, vigor, quick
    derived = { [1] = 540, [2] = 410, [3] = 320 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a130b_ep, 76, {
  stats = {
    rank = 35,
    exp = 1800,
    gold = 700,
    hp = 4500,
    elements = { [1] = 18, [2] = 20, [3] = 18, [4] = 22, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [2] = 6, [4] = 0, [5] = 12, [9] = 18 },
    stats = { [2] = 160, [3] = 140, [5] = 200 },  -- will, vigor, quick
    derived = { [1] = 880, [2] = 500, [3] = 250, [4] = 90, [5] = 20 },  -- attack, defense, magic defense, hit, dodge
    drops = { [1] = { chance = 10 } },
  },
})

patch.enemy(files.field.a130b_ep, 99, {
  stats = {
    rank = 35,
    hp = 5716,
    elements = { [1] = 18, [2] = 20, [3] = 18, [4] = 22, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 11, [3] = 0, [4] = 0, [5] = 8, [9] = 8 },
    stats = { [2] = 132, [3] = 141, [5] = 143 },  -- will, vigor, quick
    derived = { [1] = 350, [2] = 272, [3] = 225 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a130b_ep, 101, {
  stats = {
    exp = 1800,
    gold = 700,
    hp = 4300,
    elements = { [1] = 22, [2] = 18, [3] = 22, [4] = 20, [5] = 18, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10, [2] = 0, [3] = 4, [4] = 16, [5] = 0, [6] = 16, [9] = 0 },
    stats = { [2] = 450, [3] = 132, [5] = 216 },  -- will, vigor, quick
    derived = { [1] = 550, [2] = 300, [3] = 300 },  -- attack, defense, magic defense
    drops = { [1] = { chance = 10 } },
  },
})

patch.enemy(files.field.a130b_ep, 108, {
  stats = {
    exp = 2000,
    gold = 1000,
    hp = 5800,
    elements = { [1] = 18, [2] = 20, [3] = 18, [4] = 22, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 15, [2] = 0, [4] = 0, [5] = 0, [6] = 14, [9] = 18 },
    stats = { [2] = 460, [3] = 151, [5] = 170 },  -- will, vigor, quick
    derived = { [1] = 540, [2] = 460, [3] = 280 },  -- attack, defense, magic defense
    drops = { [1] = { chance = 10 } },
  },
})

patch.enemy(files.field.a130c_ep, 56, {
  stats = {
    rank = 15,
    exp = 1800,
    gold = 700,
    hp = 4000,
    elements = { [1] = 18, [2] = 20, [3] = 18, [4] = 22, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10, [2] = 0, [3] = 6, [4] = 6, [5] = 12, [6] = 18, [9] = 6 },
    stats = { [2] = 620, [3] = 133, [5] = 230 },  -- will, vigor, quick
    derived = { [1] = 400, [2] = 330, [3] = 420, [4] = 90 },  -- attack, defense, magic defense, hit
    drops = { [1] = { chance = 6 } },
  },
})

patch.enemy(files.field.a130c_ep, 62, {
  stats = {
    rank = 35,
    exp = 1800,
    gold = 700,
    hp = 4800,
    elements = { [1] = 18, [2] = 20, [3] = 18, [4] = 22, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 11, [4] = 18, [5] = 18, [6] = 6 },
    stats = { [2] = 500, [3] = 180, [5] = 225 },  -- will, vigor, quick
    derived = { [1] = 540, [2] = 410, [3] = 320 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a130c_ep, 76, {
  stats = {
    rank = 35,
    exp = 1800,
    gold = 700,
    hp = 4500,
    elements = { [1] = 18, [2] = 20, [3] = 18, [4] = 22, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [2] = 6, [4] = 0, [5] = 12, [9] = 18 },
    stats = { [2] = 160, [3] = 140, [5] = 200 },  -- will, vigor, quick
    derived = { [1] = 880, [2] = 500, [3] = 250, [4] = 90, [5] = 20 },  -- attack, defense, magic defense, hit, dodge
    drops = { [1] = { chance = 10 } },
  },
})

patch.enemy(files.field.a130c_ep, 99, {
  stats = {
    rank = 35,
    hp = 5716,
    elements = { [1] = 18, [2] = 20, [3] = 18, [4] = 22, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 11, [3] = 0, [4] = 0, [5] = 8, [9] = 8 },
    stats = { [2] = 132, [3] = 141, [5] = 143 },  -- will, vigor, quick
    derived = { [1] = 350, [2] = 272, [3] = 225 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a130c_ep, 101, {
  stats = {
    exp = 1800,
    gold = 700,
    hp = 4300,
    elements = { [1] = 22, [2] = 18, [3] = 22, [4] = 20, [5] = 18, [6] = 20 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10, [2] = 0, [3] = 4, [4] = 16, [5] = 0, [6] = 16, [9] = 0 },
    stats = { [2] = 450, [3] = 132, [5] = 216 },  -- will, vigor, quick
    derived = { [1] = 550, [2] = 300, [3] = 300 },  -- attack, defense, magic defense
    drops = { [1] = { chance = 10 } },
  },
})

patch.enemy(files.field.a130c_ep, 108, {
  stats = {
    exp = 2000,
    gold = 1000,
    hp = 5800,
    elements = { [1] = 18, [2] = 20, [3] = 18, [4] = 22, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 15, [2] = 0, [4] = 0, [5] = 0, [6] = 14, [9] = 18 },
    stats = { [2] = 460, [3] = 151, [5] = 170 },  -- will, vigor, quick
    derived = { [1] = 540, [2] = 460, [3] = 280 },  -- attack, defense, magic defense
    drops = { [1] = { chance = 10 } },
  },
})

patch.enemy(files.field.a131c_ep, 77, {
  stats = {
    exp = 8000,
    gold = 2800,
    hp = 15669,
    elements = { [1] = 22, [2] = 18, [3] = 20, [4] = 20, [5] = 22, [6] = 18 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 15, [2] = 4, [3] = 6, [4] = 6, [5] = 10, [9] = 18 },
    stats = { [1] = 49, [2] = 400, [3] = 270, [5] = 210 },  -- power, will, vigor, quick
    derived = { [1] = 750, [2] = 500, [3] = 308 },  -- attack, defense, magic defense
    drops = { [1] = { chance = 8 } },
  },
})

patch.enemy(files.field.a131c_ep, 80, {
  stats = {
    exp = 10000,
    gold = 3000,
    hp = 26193,
    elements = { [1] = 22, [2] = 18, [3] = 20, [4] = 20, [5] = 22, [6] = 18 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 15, [2] = 0, [3] = 0, [4] = 6, [5] = 6, [9] = 18 },
    stats = { [1] = 49, [2] = 300, [3] = 250, [5] = 250 },  -- power, will, vigor, quick
    derived = { [1] = 800, [2] = 360, [3] = 360 },  -- attack, defense, magic defense
    drops = { [1] = { chance = 15 } },
  },
})

patch.enemy(files.field.a131c_ep, 83, {
  stats = {
    exp = 6000,
    gold = 3000,
    hp = 14821,
    elements = { [1] = 20, [2] = 22, [3] = 18, [4] = 18, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10, [3] = 0, [4] = 0, [5] = 4, [6] = 18, [9] = 18 },
    stats = { [2] = 506, [3] = 350, [5] = 205 },  -- will, vigor, quick
    derived = { [1] = 800, [2] = 478 },  -- attack, defense
    drops = { [1] = { chance = 10 } },
  },
})

patch.enemy(files.field.a131c_ep, 99, {
  stats = {
    rank = 35,
    hp = 5716,
    elements = { [1] = 18, [2] = 20, [3] = 18, [4] = 22, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 11, [3] = 0, [4] = 0, [5] = 8, [9] = 8 },
    stats = { [2] = 132, [3] = 141, [5] = 143 },  -- will, vigor, quick
    derived = { [1] = 350, [2] = 272, [3] = 225 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a131c_ep, 118, {
  stats = {
    hp = 4556,
    elements = { [1] = 22, [2] = 18, [3] = 20, [4] = 20, [5] = 22, [6] = 18 },  -- green, red, purple, blue, yellow, silver
    statuses = { [4] = 0 },
    stats = { [5] = 220 },  -- quick
    derived = { [1] = 640 },  -- attack
    drops = { [1] = { chance = 8 } },
  },
}, { here = true })

patch.enemy(files.field.a131c_ep, 119, {
  stats = {
    rank = 20,
    exp = 1000,
    gold = 750,
    hp = 5566,
    elements = { [1] = 22, [2] = 18, [3] = 20, [4] = 20, [5] = 22, [6] = 18 },  -- green, red, purple, blue, yellow, silver
    statuses = { [4] = 6, [5] = 18 },
    derived = { [1] = 620 },  -- attack
    drops = { [1] = { chance = 5 } },
  },
}, { here = true })

patch.enemy(files.field.a131c_ep, 120, {
  stats = {
    hp = 5084,
    elements = { [1] = 22, [2] = 18, [3] = 20, [4] = 20, [5] = 22, [6] = 18 },  -- green, red, purple, blue, yellow, silver
    statuses = { [4] = 13, [5] = 0 },
    drops = { [1] = { chance = 5 } },
  },
}, { here = true })

patch.enemy(files.field.a131c_ep, 150, {
  stats = {
    exp = 6544,
    gold = 2500,
    hp = 20193,
    elements = { [1] = 18, [2] = 20, [3] = 22, [4] = 22, [5] = 20, [6] = 18 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 15, [2] = 0, [3] = 0, [4] = 6, [5] = 6, [9] = 18 },
    stats = { [2] = 167, [3] = 250, [5] = 214 },  -- will, vigor, quick
    derived = { [1] = 604, [2] = 384 },  -- attack, defense
  },
})

patch.enemy(files.field.a131e_ep, 77, {
  stats = {
    exp = 8000,
    gold = 2800,
    hp = 15669,
    elements = { [1] = 22, [2] = 18, [3] = 20, [4] = 20, [5] = 22, [6] = 18 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 15, [2] = 4, [3] = 6, [4] = 6, [5] = 10, [9] = 18 },
    stats = { [1] = 49, [2] = 400, [3] = 270, [5] = 210 },  -- power, will, vigor, quick
    derived = { [1] = 750, [2] = 500, [3] = 308 },  -- attack, defense, magic defense
    drops = { [1] = { chance = 8 } },
  },
})

patch.enemy(files.field.a131e_ep, 78, {
  stats = {
    rank = 20,
    exp = 900,
    gold = 600,
    hp = 4594,
    elements = { [1] = 22, [2] = 18, [3] = 20, [4] = 20, [5] = 22, [6] = 18 },  -- green, red, purple, blue, yellow, silver
    statuses = { [4] = 6, [9] = 15 },
    stats = { [1] = 49 },  -- power
    derived = { [1] = 700 },  -- attack
    drops = { [1] = { chance = 5 } },
  },
}, { here = true })

patch.enemy(files.field.a131e_ep, 79, {
  stats = {
    exp = 2800,
    gold = 2000,
    hp = 9500,
    elements = { [1] = 22, [2] = 18, [3] = 20, [4] = 20, [5] = 22, [6] = 18 },  -- green, red, purple, blue, yellow, silver
    statuses = { [4] = 16, [5] = 16, [9] = 12 },
    stats = { [1] = 49, [2] = 230, [3] = 240 },  -- power, will, vigor
    derived = { [1] = 700 },  -- attack
    drops = { [1] = { chance = 5 } },
  },
}, { here = true })

patch.enemy(files.field.a131e_ep, 80, {
  stats = {
    exp = 10000,
    gold = 3000,
    hp = 26193,
    elements = { [1] = 22, [2] = 18, [3] = 20, [4] = 20, [5] = 22, [6] = 18 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 15, [2] = 0, [3] = 0, [4] = 6, [5] = 6, [9] = 18 },
    stats = { [1] = 49, [2] = 300, [3] = 250, [5] = 250 },  -- power, will, vigor, quick
    derived = { [1] = 800, [2] = 360, [3] = 360 },  -- attack, defense, magic defense
    drops = { [1] = { chance = 15 } },
  },
})

patch.enemy(files.field.a131e_ep, 83, {
  stats = {
    exp = 6000,
    gold = 3000,
    hp = 14821,
    elements = { [1] = 20, [2] = 22, [3] = 18, [4] = 18, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 10, [3] = 0, [4] = 0, [5] = 4, [6] = 18, [9] = 18 },
    stats = { [2] = 506, [3] = 350, [5] = 205 },  -- will, vigor, quick
    derived = { [1] = 800, [2] = 478 },  -- attack, defense
    drops = { [1] = { chance = 10 } },
  },
})

patch.enemy(files.field.a131e_ep, 99, {
  stats = {
    rank = 35,
    hp = 5716,
    elements = { [1] = 18, [2] = 20, [3] = 18, [4] = 22, [5] = 20, [6] = 22 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 11, [3] = 0, [4] = 0, [5] = 8, [9] = 8 },
    stats = { [2] = 132, [3] = 141, [5] = 143 },  -- will, vigor, quick
    derived = { [1] = 350, [2] = 272, [3] = 225 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a131e_ep, 110, {
  stats = {
    exp = 800,
    gold = 600,
    hp = 3800,
    elements = { [1] = 22, [2] = 18, [3] = 20, [4] = 20, [5] = 22, [6] = 18 },  -- green, red, purple, blue, yellow, silver
    statuses = { [2] = 5, [3] = 5, [4] = 18, [5] = 15, [9] = 10 },
    stats = { [1] = 49, [5] = 220 },  -- power, quick
    derived = { [1] = 640 },  -- attack
    drops = { [1] = { chance = 10 } },
  },
}, { here = true })

patch.enemy(files.field.a131e_ep, 150, {
  stats = {
    exp = 6544,
    gold = 2500,
    hp = 20193,
    elements = { [1] = 18, [2] = 20, [3] = 22, [4] = 22, [5] = 20, [6] = 18 },  -- green, red, purple, blue, yellow, silver
    statuses = { [1] = 15, [2] = 0, [3] = 0, [4] = 6, [5] = 6, [9] = 18 },
    stats = { [2] = 167, [3] = 250, [5] = 214 },  -- will, vigor, quick
    derived = { [1] = 604, [2] = 384 },  -- attack, defense
  },
})

