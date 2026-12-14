-- Skies of Arcadia Legends: Hard Mode 1.0, as a Lua patch mod. Written by tools/mods/disc_mod.py from the mod's own
-- files: only the values the mod changes, named by file and number.

patch.enemy(files.battle.ebinit000, 128, {
  stats = {
    exp = 18,
    gold = 82,
    drops = { [1] = { item = items.sacri_crystal } },
  },
})

patch.enemy(files.battle.ebinit001, 129, {
  stats = {
    exp = 191,
    gold = 611,
    stats = { [5] = 40 },  -- quick
    derived = { [1] = 111 },  -- attack
  },
})

patch.enemy(files.battle.ebinit002, 130, {
  stats = {
    stats = { [2] = 82, [3] = 59, [5] = 64 },  -- will, vigor, quick
    derived = { [1] = 162, [2] = 106, [3] = 106 },  -- attack, defense, magic defense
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
    stats = { [2] = 123 },  -- will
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
    rank = 20,
    stats = { [2] = 621, [3] = 226, [4] = 15, [5] = 203 },  -- will, vigor, agile, quick
    derived = { [1] = 680, [2] = 374, [3] = 374, [4] = 120, [5] = 10 },  -- attack, defense, magic defense, hit, dodge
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
    exp = 355,
    gold = 635,
    hp = 834,
    stats = { [2] = 186, [3] = 82, [4] = 25, [5] = 68 },  -- will, vigor, agile, quick
    derived = { [1] = 166, [2] = 136, [3] = 235 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.ebinit006, 134, {
  stats = {
    hp = 5223,
    statuses = { [4] = 0, [5] = 0 },
    stats = { [2] = 109, [3] = 104, [5] = 87 },  -- will, vigor, quick
    derived = { [1] = 298, [2] = 218, [3] = 257, [5] = 5 },  -- attack, defense, magic defense, dodge
  },
})

patch.enemy(files.battle.ebinit008, 136, {
  stats = {
    exp = 2004,
    gold = 795,
    statuses = { [1] = 0, [3] = 0, [4] = 0, [5] = 0, [9] = 0 },
    stats = { [5] = 101 },  -- quick
    drops = { [1] = { item = items.sacrum_crystal } },
  },
})

patch.enemy(files.battle.ebinit009, 137, {
  stats = {
    hp = 13739,
    statuses = { [1] = 0, [3] = 0, [4] = 0, [5] = 0, [9] = 0 },
    stats = { [2] = 234, [3] = 116, [5] = 116 },  -- will, vigor, quick
    derived = { [1] = 401, [2] = 206, [3] = 206 },  -- attack, defense, magic defense
    drops = { [1] = { item = items.moonberry } },
  },
})

patch.enemy(files.battle.ebinit010, 138, {
  stats = {
    rank = 30,
    hp = 6621,
    stats = { [2] = 188, [3] = 282, [4] = 15, [5] = 129 },  -- will, vigor, agile, quick
    derived = { [1] = 316, [2] = 675, [3] = 175, [4] = 115 },  -- attack, defense, magic defense, hit
  },
})

patch.enemy(files.battle.ebinit011, 139, {
  stats = {
    rank = 30,
    hp = 6621,
    stats = { [2] = 188, [3] = 282, [4] = 15, [5] = 129 },  -- will, vigor, agile, quick
    derived = { [1] = 316, [2] = 675, [3] = 175, [4] = 115 },  -- attack, defense, magic defense, hit
  },
})

patch.enemy(files.battle.ebinit012, 140, {
  stats = {
    rank = 20,
    stats = { [2] = 757, [3] = 232, [4] = 20, [5] = 213 },  -- will, vigor, agile, quick
    derived = { [1] = 1044, [2] = 383, [3] = 383, [4] = 120, [5] = 20 },  -- attack, defense, magic defense, hit, dodge
  },
})

patch.enemy(files.battle.ebinit013, 141, {
  stats = {
    hp = 10473,
    stats = { [2] = 191, [3] = 280, [5] = 135 },  -- will, vigor, quick
    derived = { [1] = 552, [2] = 278, [3] = 278 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.ebinit014, 142, {
  stats = {
    exp = 4027,
    gold = 2339,
    statuses = { [4] = 0, [5] = 0, [9] = 0 },
    stats = { [2] = 194, [3] = 176, [5] = 134 },  -- will, vigor, quick
    derived = { [1] = 422, [2] = 325, [3] = 266 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.ebinit016, 144, {
  stats = {
    exp = 13448,
    gold = 3462,
    hp = 16298,
    statuses = { [1] = 0, [3] = 0, [4] = 0, [5] = 0, [6] = 0, [9] = 0 },
    stats = { [2] = 1042, [3] = 358, [5] = 163 },  -- will, vigor, quick
    derived = { [1] = 699, [2] = 394, [3] = 394 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.ebinit017, 145, {
  stats = {
    exp = 2161,
    hp = 9384,
    statuses = { [1] = 0, [3] = 0, [4] = 0, [5] = 0, [9] = 0 },
    stats = { [2] = 321, [3] = 178 },  -- will, vigor
    derived = { [1] = 702, [2] = 295, [3] = 295 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.ebinit018, 146, {
  stats = {
    exp = 2161,
    hp = 9384,
    statuses = { [1] = 0, [3] = 0, [4] = 0, [5] = 0, [9] = 0 },
    stats = { [2] = 321, [3] = 178 },  -- will, vigor
    derived = { [1] = 702, [2] = 295, [3] = 295 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.ebinit019, 147, {
  stats = {
    hp = 19716,
    statuses = { [3] = 0, [4] = 0, [9] = 0 },
    stats = { [2] = 1673, [3] = 186, [5] = 252 },  -- will, vigor, quick
    derived = { [1] = 372, [3] = 672 },  -- attack, magic defense
  },
})

patch.enemy(files.battle.ebinit020, 148, {
  stats = {
    exp = 6714,
    gold = 3246,
    hp = 12881,
    statuses = { [3] = 0, [4] = 0, [5] = 0, [9] = 0 },
    stats = { [2] = 600, [3] = 374, [5] = 218 },  -- will, vigor, quick
    derived = { [1] = 700, [2] = 413, [3] = 413 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.ebinit021, 149, {
  stats = {
    exp = 14085,
    hp = 46424,
    stats = { [2] = 396, [3] = 486, [5] = 200 },  -- will, vigor, quick
    derived = { [1] = 697, [2] = 402, [3] = 402 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.ebinit022, 150, {
  stats = {
    hp = 12386,
    stats = { [2] = 685, [3] = 344, [5] = 211 },  -- will, vigor, quick
    derived = { [1] = 774, [2] = 435, [3] = 378 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.ebinit023, 151, {
  stats = {
    exp = 22952,
    hp = 47403,
    stats = { [2] = 621, [3] = 226, [5] = 203 },  -- will, vigor, quick
    derived = { [1] = 680, [2] = 374, [3] = 374 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.ebinit024, 152, {
  stats = {
    rank = 20,
    stats = { [2] = 757, [3] = 232, [4] = 20, [5] = 213 },  -- will, vigor, agile, quick
    derived = { [1] = 1044, [2] = 383, [3] = 383, [5] = 20 },  -- attack, defense, magic defense, dodge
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
    exp = 23824,
    gold = 15669,
    hp = 27407,
    stats = { [2] = 757, [3] = 232, [5] = 213 },  -- will, vigor, quick
    derived = { [1] = 987, [2] = 383, [3] = 383 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.ebinit026, 154, {
  stats = {
    exp = 9315,
    hp = 33671,
    stats = { [2] = 528, [3] = 232, [5] = 207 },  -- will, vigor, quick
    derived = { [1] = 825, [2] = 365, [3] = 402 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.ebinit027, 155, {
  stats = {
    hp = 6174,
    stats = { [2] = 300, [3] = 132, [5] = 130 },  -- will, vigor, quick
    derived = { [1] = 425, [2] = 250, [3] = 250 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.ebinit028, 156, {
  stats = {
    hp = 1122,
    stats = { [2] = 270, [3] = 126, [5] = 119 },  -- will, vigor, quick
    derived = { [1] = 333, [2] = 240, [3] = 240 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.ebinit029, 157, {
  stats = {
    exp = 16961,
    gold = 19586,
    hp = 56703,
    stats = { [2] = 770, [3] = 268, [5] = 218 },  -- will, vigor, quick
    derived = { [1] = 1056, [2] = 444, [3] = 444 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.ebinit030, 158, {
  stats = {
    element = element.blue,
    hp = 6874,
    elements = { [1] = 11, [2] = 9, [3] = 11, [5] = 9 },  -- green, red, purple, yellow
    stats = { [2] = 297, [3] = 108 },  -- will, vigor
    derived = { [1] = 401, [2] = 120 },  -- attack, defense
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
    hp = 8819,
    elements = { [1] = 11, [2] = 9, [3] = 11, [5] = 9 },  -- green, red, purple, yellow
    stats = { [2] = 435, [3] = 130 },  -- will, vigor
    derived = { [1] = 477, [2] = 164 },  -- attack, defense
  },
})

patch.enemy(files.battle.ebinit032, 160, {
  stats = {
    element = element.blue,
    hp = 10812,
    elements = { [1] = 11, [2] = 9, [3] = 11, [5] = 9 },  -- green, red, purple, yellow
    stats = { [2] = 666, [3] = 158 },  -- will, vigor
    derived = { [1] = 570, [2] = 202 },  -- attack, defense
  },
})

patch.enemy(files.battle.ebinit033, 161, {
  stats = {
    element = element.blue,
    hp = 12401,
    elements = { [1] = 11, [2] = 9, [3] = 11, [5] = 9 },  -- green, red, purple, yellow
    stats = { [2] = 894, [3] = 192 },  -- will, vigor
    derived = { [1] = 676, [2] = 266 },  -- attack, defense
  },
})

patch.enemy(files.battle.ebinit034, 162, {
  stats = {
    element = element.blue,
    hp = 14975,
    elements = { [1] = 11, [2] = 9, [3] = 11, [5] = 9 },  -- green, red, purple, yellow
    stats = { [2] = 1125, [3] = 228 },  -- will, vigor
    derived = { [1] = 781, [2] = 342 },  -- attack, defense
  },
})

patch.enemy(files.battle.ebinit035, 163, {
  stats = {
    element = element.blue,
    hp = 9166,
    elements = { [1] = 11, [2] = 9, [3] = 11, [5] = 9 },  -- green, red, purple, yellow
    stats = { [2] = 654, [3] = 216 },  -- will, vigor
    derived = { [1] = 702, [2] = 270 },  -- attack, defense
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
    hp = 10086,
    elements = { [1] = 11, [2] = 9, [3] = 11, [5] = 9 },  -- green, red, purple, yellow
    stats = { [2] = 746, [3] = 258 },  -- will, vigor
    derived = { [1] = 764, [2] = 455 },  -- attack, defense
  },
})

patch.enemy(files.battle.ebinit037, 165, {
  stats = {
    element = element.blue,
    elements = { [1] = 11, [2] = 9, [3] = 11, [5] = 9 },  -- green, red, purple, yellow
    stats = { [2] = 900, [3] = 352 },  -- will, vigor
    derived = { [1] = 868, [2] = 905 },  -- attack, defense
  },
})

patch.enemy(files.battle.ebinit038, 166, {
  stats = {
    element = element.blue,
    elements = { [1] = 11, [2] = 9, [3] = 11, [5] = 9 },  -- green, red, purple, yellow
    stats = { [2] = 1052, [3] = 394 },  -- will, vigor
    derived = { [1] = 972, [2] = 1015 },  -- attack, defense
  },
})

patch.enemy(files.battle.ebinit039, 167, {
  stats = {
    element = element.blue,
    elements = { [1] = 11, [2] = 9, [3] = 11, [5] = 9 },  -- green, red, purple, yellow
    stats = { [2] = 1206, [3] = 434 },  -- will, vigor
    derived = { [1] = 1076, [2] = 1120 },  -- attack, defense
  },
})

patch.enemy(files.battle.ebinit040, 168, {
  stats = {
    element = element.blue,
    elements = { [1] = 11, [2] = 9, [3] = 11, [5] = 9 },  -- green, red, purple, yellow
    stats = { [2] = 838, [3] = 332 },  -- will, vigor
    derived = { [1] = 822, [2] = 381, [3] = 620 },  -- attack, defense, magic defense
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
    elements = { [1] = 11, [2] = 9, [3] = 11, [5] = 9 },  -- green, red, purple, yellow
    stats = { [2] = 934, [3] = 358 },  -- will, vigor
    derived = { [1] = 886, [2] = 409, [3] = 669 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.ebinit042, 170, {
  stats = {
    element = element.blue,
    hp = 12500,
    elements = { [1] = 11, [2] = 9, [3] = 11, [5] = 9 },  -- green, red, purple, yellow
    stats = { [2] = 1092, [3] = 374 },  -- will, vigor
    derived = { [1] = 992, [2] = 376, [3] = 748 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.ebinit043, 171, {
  stats = {
    element = element.blue,
    hp = 13872,
    elements = { [1] = 11, [2] = 9, [3] = 11, [5] = 9 },  -- green, red, purple, yellow
    stats = { [2] = 1250, [3] = 414 },  -- will, vigor
    derived = { [1] = 1096, [2] = 420, [3] = 827 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.ebinit044, 172, {
  stats = {
    element = element.blue,
    hp = 15154,
    elements = { [1] = 11, [2] = 9, [3] = 11, [5] = 9 },  -- green, red, purple, yellow
    stats = { [2] = 1408, [3] = 456 },  -- will, vigor
    derived = { [1] = 1202, [2] = 466, [3] = 908 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.ebinit045, 173, {
  stats = {
    element = element.blue,
    hp = 23444,
    elements = { [1] = 11, [2] = 9, [3] = 11, [5] = 9 },  -- green, red, purple, yellow
    stats = { [2] = 1007, [3] = 362 },  -- will, vigor
    derived = { [1] = 814, [2] = 417 },  -- attack, defense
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
    hp = 27142,
    elements = { [1] = 11, [2] = 9, [3] = 11, [5] = 9 },  -- green, red, purple, yellow
    stats = { [2] = 1101, [3] = 387 },  -- will, vigor
    derived = { [1] = 917, [2] = 445 },  -- attack, defense
    drops = { [1] = { chance = 100, count = 1, item = items.light_dress } },
  },
})

patch.enemy(files.battle.ebinit047, 175, {
  stats = {
    element = element.blue,
    hp = 28098,
    elements = { [1] = 11, [2] = 9, [3] = 11, [5] = 9 },  -- green, red, purple, yellow
    stats = { [2] = 1259, [3] = 429 },  -- will, vigor
    derived = { [1] = 1015, [2] = 494 },  -- attack, defense
    drops = { [1] = { chance = 100, count = 1, item = items.light_dress } },
  },
})

patch.enemy(files.battle.ebinit048, 176, {
  stats = {
    element = element.blue,
    hp = 31632,
    elements = { [1] = 11, [2] = 9, [3] = 11, [5] = 9 },  -- green, red, purple, yellow
    stats = { [2] = 1419, [3] = 450 },  -- will, vigor
    derived = { [1] = 1099, [2] = 542 },  -- attack, defense
    drops = { [1] = { chance = 100, count = 1, item = items.light_dress } },
  },
})

patch.enemy(files.battle.ebinit049, 177, {
  stats = {
    element = element.blue,
    hp = 34278,
    elements = { [1] = 11, [2] = 9, [3] = 11, [5] = 9 },  -- green, red, purple, yellow
    stats = { [2] = 1575, [3] = 527 },  -- will, vigor
    derived = { [1] = 1180, [2] = 591 },  -- attack, defense
    drops = { [1] = { chance = 100, count = 1, item = items.light_dress } },
  },
})

patch.enemy(files.battle.ebinit050, 178, {
  stats = {
    hp = 9714,
    elements = { [1] = 9, [2] = 9, [3] = 11, [4] = 11, [5] = 9, [6] = 11 },  -- green, red, purple, blue, yellow, silver
    stats = { [2] = 434, [3] = 330 },  -- will, vigor
    derived = { [1] = 688, [2] = 402, [3] = 206 },  -- attack, defense, magic defense
    drops = { [1] = { chance = 100 } },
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
    hp = 10596,
    elements = { [1] = 9, [2] = 9, [3] = 11, [4] = 11, [5] = 9, [6] = 11 },  -- green, red, purple, blue, yellow, silver
    stats = { [2] = 469, [3] = 422 },  -- will, vigor
    derived = { [1] = 872, [2] = 554, [3] = 221 },  -- attack, defense, magic defense
    drops = { [1] = { chance = 100 } },
  },
})

patch.enemy(files.battle.ebinit052, 180, {
  stats = {
    hp = 11968,
    elements = { [1] = 9, [2] = 9, [3] = 11, [4] = 11, [5] = 9, [6] = 11 },  -- green, red, purple, blue, yellow, silver
    stats = { [2] = 525, [3] = 468 },  -- will, vigor
    derived = { [1] = 1026, [2] = 612, [3] = 248 },  -- attack, defense, magic defense
    drops = { [1] = { chance = 100 } },
  },
})

patch.enemy(files.battle.ebinit053, 181, {
  stats = {
    hp = 13358,
    elements = { [1] = 9, [2] = 9, [3] = 11, [4] = 11, [5] = 9, [6] = 11 },  -- green, red, purple, blue, yellow, silver
    stats = { [2] = 581, [3] = 522 },  -- will, vigor
    derived = { [1] = 1238, [2] = 686, [3] = 274 },  -- attack, defense, magic defense
    drops = { [1] = { chance = 100 } },
  },
})

patch.enemy(files.battle.ebinit054, 182, {
  stats = {
    hp = 15086,
    elements = { [1] = 9, [2] = 9, [3] = 11, [4] = 11, [5] = 9, [6] = 11 },  -- green, red, purple, blue, yellow, silver
    stats = { [2] = 637, [3] = 586 },  -- will, vigor
    derived = { [1] = 1452, [2] = 777, [3] = 300 },  -- attack, defense, magic defense
    drops = { [1] = { chance = 100 } },
  },
})

patch.enemy(files.battle.ebinit055, 183, {
  stats = {
    hp = 8366,
    elements = { [1] = 10, [4] = 11 },  -- green, blue
    stats = { [2] = 742, [3] = 202 },  -- will, vigor
    derived = { [1] = 402, [2] = 226, [3] = 446 },  -- attack, defense, magic defense
    drops = { [1] = { chance = 100, item = items.moonberry } },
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
    hp = 9010,
    elements = { [1] = 10, [4] = 11 },  -- green, blue
    stats = { [2] = 914, [3] = 262 },  -- will, vigor
    derived = { [1] = 433, [2] = 387, [3] = 480 },  -- attack, defense, magic defense
    drops = { [1] = { chance = 100, item = items.moonberry } },
  },
})

patch.enemy(files.battle.ebinit057, 185, {
  stats = {
    hp = 10172,
    elements = { [1] = 10, [4] = 11 },  -- green, blue
    stats = { [2] = 1183, [3] = 298 },  -- will, vigor
    derived = { [1] = 484, [2] = 450, [3] = 537 },  -- attack, defense, magic defense
    drops = { [1] = { chance = 100, item = items.moonberry } },
  },
})

patch.enemy(files.battle.ebinit058, 186, {
  stats = {
    hp = 11148,
    elements = { [1] = 10, [4] = 11 },  -- green, blue
    stats = { [2] = 1477, [3] = 332 },  -- will, vigor
    derived = { [1] = 535, [2] = 507, [3] = 594 },  -- attack, defense, magic defense
    drops = { [1] = { chance = 100, item = items.moonberry } },
  },
})

patch.enemy(files.battle.ebinit059, 187, {
  stats = {
    hp = 12170,
    elements = { [1] = 10, [4] = 11 },  -- green, blue
    stats = { [2] = 1922, [3] = 372 },  -- will, vigor
    derived = { [1] = 588, [2] = 576, [3] = 651 },  -- attack, defense, magic defense
    drops = { [1] = { chance = 100, item = items.moonberry } },
  },
})

patch.enemy(files.battle.ebinit060, 188, {
  stats = {
    hp = 9532,
    elements = { [1] = 9, [4] = 11 },  -- green, blue
    stats = { [2] = 396, [3] = 200 },  -- will, vigor
    derived = { [1] = 568, [2] = 332, [3] = 332 },  -- attack, defense, magic defense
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
    hp = 10242,
    elements = { [1] = 9, [4] = 11 },  -- green, blue
    stats = { [2] = 469, [3] = 258 },  -- will, vigor
    derived = { [1] = 617, [2] = 498, [3] = 358 },  -- attack, defense, magic defense
    drops = { [1] = { chance = 100 } },
  },
})

patch.enemy(files.battle.ebinit062, 190, {
  stats = {
    hp = 11380,
    elements = { [1] = 9, [4] = 11 },  -- green, blue
    stats = { [2] = 588, [3] = 290 },  -- will, vigor
    derived = { [1] = 697, [2] = 558, [3] = 400 },  -- attack, defense, magic defense
    drops = { [1] = { chance = 100 } },
  },
})

patch.enemy(files.battle.ebinit063, 191, {
  stats = {
    hp = 12500,
    elements = { [1] = 9, [4] = 11 },  -- green, blue
    stats = { [2] = 711, [3] = 314 },  -- will, vigor
    derived = { [1] = 781, [2] = 598, [3] = 443 },  -- attack, defense, magic defense
    drops = { [1] = { chance = 100 } },
  },
})

patch.enemy(files.battle.ebinit064, 192, {
  stats = {
    hp = 13592,
    elements = { [1] = 9, [4] = 11 },  -- green, blue
    stats = { [2] = 816, [3] = 346 },  -- will, vigor
    derived = { [1] = 861, [2] = 661, [3] = 486 },  -- attack, defense, magic defense
    drops = { [1] = { chance = 100 } },
  },
})

patch.enemy(files.battle.ebinit065, 193, {
  stats = {
    hp = 26084,
    stats = { [2] = 615, [3] = 302 },  -- will, vigor
    derived = { [1] = 760, [2] = 424, [3] = 410 },  -- attack, defense, magic defense
    drops = { [1] = { chance = 100, item = items.pharax_idol }, [2] = { chance = -1, count = -1, item = -1 } },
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
    hp = 28061,
    stats = { [2] = 690, [3] = 316 },  -- will, vigor
    derived = { [1] = 835, [2] = 433, [3] = 438 },  -- attack, defense, magic defense
    drops = { [1] = { chance = 100, item = items.pharax_idol }, [2] = { chance = -1, count = -1, item = -1 } },
  },
})

patch.enemy(files.battle.ebinit067, 195, {
  stats = {
    hp = 33212,
    stats = { [2] = 810, [3] = 342 },  -- will, vigor
    derived = { [1] = 950, [2] = 458, [3] = 484 },  -- attack, defense, magic defense
    drops = { [1] = { chance = 100, item = items.pharax_idol }, [2] = { chance = -1, count = -1, item = -1 } },
  },
})

patch.enemy(files.battle.ebinit068, 196, {
  stats = {
    hp = 36147,
    stats = { [2] = 935, [3] = 376 },  -- will, vigor
    derived = { [1] = 1064, [2] = 506, [3] = 531 },  -- attack, defense, magic defense
    drops = { [1] = { chance = 100, item = items.pharax_idol }, [2] = { chance = -1, count = -1, item = -1 } },
  },
})

patch.enemy(files.battle.ebinit069, 197, {
  stats = {
    hp = 39509,
    stats = { [2] = 1065, [3] = 420 },  -- will, vigor
    derived = { [1] = 1181, [2] = 578, [3] = 578 },  -- attack, defense, magic defense
    drops = { [1] = { chance = 100, item = items.pharax_idol }, [2] = { chance = -1, count = -1, item = -1 } },
  },
})

patch.enemy(files.battle.ebinit070, 198, {
  stats = {
    exp = 1955,
    gold = 2990,
    hp = 5757,
    elements = { [1] = 9, [2] = 9, [3] = 11, [4] = 11 },  -- green, red, purple, blue
    stats = { [1] = 15, [2] = 375, [3] = 114, [5] = 82 },  -- power, will, vigor, quick
    derived = { [1] = 322, [2] = 110, [3] = 167 },  -- attack, defense, magic defense
    drops = { [1] = { chance = 100, item = items.assassin_ring } },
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

patch.enemy(files.battle.ebinit071, 199, {
  stats = {
    exp = 2787,
    gold = 3722,
    hp = 7977,
    elements = { [1] = 9, [2] = 9, [3] = 11, [4] = 11 },  -- green, red, purple, blue
    stats = { [1] = 18, [2] = 378, [3] = 134, [5] = 95 },  -- power, will, vigor, quick
    derived = { [1] = 385, [2] = 132, [3] = 193 },  -- attack, defense, magic defense
    drops = { [1] = { chance = 100, item = items.assassin_ring } },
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

patch.enemy(files.battle.ebinit072, 200, {
  stats = {
    exp = 4452,
    gold = 4994,
    hp = 12033,
    elements = { [1] = 9, [2] = 9, [3] = 11, [4] = 11 },  -- green, red, purple, blue
    stats = { [1] = 23, [2] = 468, [3] = 186, [5] = 116 },  -- power, will, vigor, quick
    derived = { [1] = 476, [2] = 165, [3] = 280 },  -- attack, defense, magic defense
    drops = { [1] = { chance = 100, item = items.assassin_ring } },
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

patch.enemy(files.battle.ebinit073, 201, {
  stats = {
    exp = 8773,
    gold = 7703,
    hp = 21285,
    elements = { [1] = 9, [2] = 9, [3] = 11, [4] = 11 },  -- green, red, purple, blue
    stats = { [1] = 33, [2] = 648, [3] = 274, [5] = 159 },  -- power, will, vigor, quick
    derived = { [1] = 665, [2] = 209, [3] = 444 },  -- attack, defense, magic defense
    drops = { [1] = { chance = 100, item = items.assassin_ring } },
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

patch.enemy(files.battle.ebinit074, 202, {
  stats = {
    exp = 12539,
    gold = 9703,
    hp = 40411,
    elements = { [1] = 9, [2] = 9, [3] = 11, [4] = 11 },  -- green, red, purple, blue
    stats = { [1] = 40, [2] = 993, [3] = 366, [5] = 190 },  -- power, will, vigor, quick
    derived = { [1] = 1005, [2] = 413, [3] = 545 },  -- attack, defense, magic defense
    drops = { [1] = { chance = 100, item = items.assassin_ring } },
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
    gold = 644,
    hp = 6511,
    elements = { [1] = 9, [2] = 9, [3] = 11, [4] = 11 },  -- green, red, purple, blue
    stats = { [1] = 15, [2] = 60, [3] = 92, [5] = 116 },  -- power, will, vigor, quick
    derived = { [1] = 299, [2] = 130, [3] = 60 },  -- attack, defense, magic defense
    drops = { [1] = { chance = 100 } },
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
    gold = 802,
    hp = 8888,
    elements = { [1] = 9, [2] = 9, [3] = 11, [4] = 11 },  -- green, red, purple, blue
    stats = { [1] = 18, [2] = 70, [3] = 108, [5] = 142 },  -- power, will, vigor, quick
    derived = { [1] = 421, [2] = 150, [3] = 70 },  -- attack, defense, magic defense
    drops = { [1] = { chance = 100 } },
  },
})

patch.enemy(files.battle.ebinit082, 210, {
  stats = {
    exp = 16980,
    gold = 1076,
    hp = 12996,
    elements = { [1] = 9, [2] = 9, [3] = 11, [4] = 11 },  -- green, red, purple, blue
    stats = { [1] = 23, [2] = 86, [3] = 150, [5] = 184 },  -- power, will, vigor, quick
    derived = { [1] = 554, [2] = 220, [3] = 86 },  -- attack, defense, magic defense
    drops = { [1] = { chance = 100 } },
  },
})

patch.enemy(files.battle.ebinit083, 211, {
  stats = {
    exp = 33457,
    gold = 1660,
    hp = 24093,
    elements = { [1] = 9, [2] = 9, [3] = 11, [4] = 11 },  -- green, red, purple, blue
    stats = { [1] = 33, [2] = 118, [3] = 194, [5] = 253 },  -- power, will, vigor, quick
    derived = { [1] = 727, [2] = 270, [3] = 118 },  -- attack, defense, magic defense
    drops = { [1] = { chance = 100 } },
  },
})

patch.enemy(files.battle.ebinit084, 212, {
  stats = {
    exp = 47823,
    gold = 2091,
    hp = 52045,
    elements = { [1] = 9, [2] = 9, [3] = 11, [4] = 11 },  -- green, red, purple, blue
    stats = { [1] = 40, [2] = 140, [3] = 294, [5] = 316 },  -- power, will, vigor, quick
    derived = { [1] = 1190, [2] = 563, [3] = 140 },  -- attack, defense, magic defense
    drops = { [1] = { chance = 100 } },
  },
})

patch.enemy(files.battle.ebinit085, 213, {
  stats = {
    element = element.blue,
    hp = 13514,
    elements = { [1] = 11, [2] = 9, [3] = 11, [5] = 9 },  -- green, red, purple, yellow
    stats = { [2] = 248, [3] = 214 },  -- will, vigor
    derived = { [1] = 962, [2] = 380 },  -- attack, defense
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
    hp = 14784,
    elements = { [1] = 11, [2] = 9, [3] = 11, [5] = 9 },  -- green, red, purple, yellow
    stats = { [2] = 268, [3] = 232 },  -- will, vigor
    derived = { [1] = 1050, [2] = 413 },  -- attack, defense
    drops = { [1] = { chance = 100 } },
  },
})

patch.enemy(files.battle.ebinit087, 215, {
  stats = {
    element = element.blue,
    hp = 16520,
    elements = { [1] = 11, [2] = 9, [3] = 11, [5] = 9 },  -- green, red, purple, yellow
    stats = { [2] = 300, [3] = 254 },  -- will, vigor
    derived = { [1] = 1158, [2] = 451 },  -- attack, defense
    drops = { [1] = { chance = 100 } },
  },
})

patch.enemy(files.battle.ebinit088, 216, {
  stats = {
    element = element.blue,
    hp = 16580,
    elements = { [1] = 11, [2] = 9, [3] = 11, [5] = 9 },  -- green, red, purple, yellow
    stats = { [2] = 332, [3] = 280 },  -- will, vigor
    derived = { [1] = 1264, [2] = 495 },  -- attack, defense
    drops = { [1] = { chance = 100 } },
  },
})

patch.enemy(files.battle.ebinit089, 217, {
  stats = {
    element = element.blue,
    hp = 19286,
    elements = { [1] = 11, [2] = 9, [3] = 11, [5] = 9 },  -- green, red, purple, yellow
    stats = { [2] = 364, [3] = 364 },  -- will, vigor
    derived = { [1] = 1596, [2] = 638 },  -- attack, defense
    drops = { [1] = { chance = 100 } },
  },
})

patch.enemy(files.battle.ebinit090, 218, {
  stats = {
    element = element.red,
    hp = 12482,
    elements = { [1] = 9, [2] = 9, [3] = 11, [4] = 11 },  -- green, red, purple, blue
    stats = { [2] = 556, [3] = 194 },  -- will, vigor
    derived = { [1] = 705, [2] = 333 },  -- attack, defense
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
    hp = 13474,
    elements = { [1] = 9, [2] = 9, [3] = 11, [4] = 11 },  -- green, red, purple, blue
    stats = { [2] = 616, [3] = 210 },  -- will, vigor
    derived = { [1] = 775, [2] = 362 },  -- attack, defense
    drops = { [1] = { chance = 100 } },
  },
})

patch.enemy(files.battle.ebinit092, 220, {
  stats = {
    element = element.red,
    hp = 15354,
    elements = { [1] = 9, [2] = 9, [3] = 11, [4] = 11 },  -- green, red, purple, blue
    stats = { [2] = 716, [3] = 238 },  -- will, vigor
    derived = { [1] = 826, [2] = 413 },  -- attack, defense
    drops = { [1] = { chance = 100 } },
  },
})

patch.enemy(files.battle.ebinit093, 221, {
  stats = {
    element = element.red,
    hp = 17314,
    elements = { [1] = 9, [2] = 9, [3] = 11, [4] = 11 },  -- green, red, purple, blue
    stats = { [2] = 816, [3] = 264 },  -- will, vigor
    derived = { [1] = 915, [2] = 461 },  -- attack, defense
    drops = { [1] = { chance = 100 } },
  },
})

patch.enemy(files.battle.ebinit094, 222, {
  stats = {
    element = element.red,
    hp = 18628,
    elements = { [1] = 9, [2] = 9, [3] = 11, [4] = 11 },  -- green, red, purple, blue
    stats = { [2] = 916, [3] = 306 },  -- will, vigor
    derived = { [1] = 1064, [2] = 547 },  -- attack, defense
    drops = { [1] = { chance = 100 } },
  },
})

patch.enemy(files.battle.ebinit095, 223, {
  stats = {
    element = element.yellow,
    rank = 0,
    hp = 11486,
    elements = { [1] = 9, [4] = 11, [5] = 9, [6] = 11 },  -- green, blue, yellow, silver
    stats = { [2] = 579, [3] = 200 },  -- will, vigor
    derived = { [1] = 501, [2] = 293 },  -- attack, defense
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
    hp = 12722,
    elements = { [1] = 9, [4] = 11, [5] = 9, [6] = 11 },  -- green, blue, yellow, silver
    stats = { [2] = 675, [3] = 220 },  -- will, vigor
    derived = { [1] = 539, [2] = 329 },  -- attack, defense
    drops = { [1] = { chance = 100, count = 1, item = items.focus_robe } },
  },
})

patch.enemy(files.battle.ebinit097, 225, {
  stats = {
    element = element.yellow,
    rank = 0,
    hp = 14522,
    elements = { [1] = 9, [4] = 11, [5] = 9, [6] = 11 },  -- green, blue, yellow, silver
    stats = { [2] = 827, [3] = 258 },  -- will, vigor
    derived = { [1] = 604, [2] = 391 },  -- attack, defense
    drops = { [1] = { chance = 100, count = 1, item = items.focus_robe } },
  },
})

patch.enemy(files.battle.ebinit098, 226, {
  stats = {
    element = element.yellow,
    rank = 0,
    hp = 16500,
    elements = { [1] = 9, [4] = 11, [5] = 9, [6] = 11 },  -- green, blue, yellow, silver
    stats = { [2] = 989, [3] = 284 },  -- will, vigor
    derived = { [1] = 669, [2] = 432 },  -- attack, defense
    drops = { [1] = { chance = 100, count = 1, item = items.focus_robe } },
  },
})

patch.enemy(files.battle.ebinit099, 227, {
  stats = {
    element = element.yellow,
    rank = 0,
    hp = 17714,
    elements = { [1] = 9, [4] = 11, [5] = 9, [6] = 11 },  -- green, blue, yellow, silver
    stats = { [2] = 1160, [3] = 324 },  -- will, vigor
    derived = { [1] = 737, [2] = 501 },  -- attack, defense
    drops = { [1] = { chance = 100, count = 1, item = items.focus_robe } },
  },
})

patch.enemy(files.battle.ebinit100, 228, {
  stats = {
    hp = 27208,
    elements = { [1] = 9, [2] = 9, [3] = 11, [4] = 11 },  -- green, red, purple, blue
    stats = { [2] = 700, [3] = 236 },  -- will, vigor
    derived = { [1] = 735, [2] = 426, [3] = 224 },  -- attack, defense, magic defense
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
    hp = 29470,
    elements = { [1] = 9, [2] = 9, [3] = 11, [4] = 11 },  -- green, red, purple, blue
    stats = { [2] = 750, [3] = 252 },  -- will, vigor
    derived = { [1] = 791, [2] = 454, [3] = 240 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.ebinit102, 230, {
  stats = {
    hp = 32573,
    elements = { [1] = 9, [2] = 9, [3] = 11, [4] = 11 },  -- green, red, purple, blue
    stats = { [2] = 830, [3] = 282 },  -- will, vigor
    derived = { [1] = 884, [2] = 512, [3] = 265 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.ebinit103, 231, {
  stats = {
    hp = 36155,
    elements = { [1] = 9, [2] = 9, [3] = 11, [4] = 11 },  -- green, red, purple, blue
    stats = { [2] = 910, [3] = 308 },  -- will, vigor
    derived = { [1] = 977, [2] = 561, [3] = 290 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.ebinit104, 232, {
  stats = {
    hp = 39028,
    elements = { [1] = 9, [2] = 9, [3] = 11, [4] = 11 },  -- green, red, purple, blue
    stats = { [2] = 990, [3] = 344 },  -- will, vigor
    derived = { [1] = 1071, [2] = 622, [3] = 327 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.ebinit105, 233, {
  stats = {
    hp = 14091,
    elements = { [4] = 10, [5] = 9, [6] = 11 },  -- blue, yellow, silver
    stats = { [3] = 149 },  -- vigor
    derived = { [1] = 422, [2] = 367 },  -- attack, defense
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
    hp = 15393,
    elements = { [4] = 10, [5] = 9, [6] = 11 },  -- blue, yellow, silver
    stats = { [3] = 170 },  -- vigor
    derived = { [1] = 448, [2] = 423 },  -- attack, defense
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
    hp = 17136,
    elements = { [4] = 10, [5] = 9, [6] = 11 },  -- blue, yellow, silver
    stats = { [3] = 201 },  -- vigor
    derived = { [1] = 482, [2] = 504 },  -- attack, defense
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
    hp = 20118,
    elements = { [4] = 10, [5] = 9, [6] = 11 },  -- blue, yellow, silver
    stats = { [1] = 45, [2] = 156, [3] = 258, [5] = 123 },  -- power, will, vigor, quick
    derived = { [1] = 587, [2] = 658, [3] = 117 },  -- attack, defense, magic defense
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
    hp = 26966,
    elements = { [4] = 10, [5] = 9, [6] = 11 },  -- blue, yellow, silver
    stats = { [1] = 52, [2] = 179, [3] = 295, [5] = 151 },  -- power, will, vigor, quick
    derived = { [1] = 781, [2] = 707, [3] = 179 },  -- attack, defense, magic defense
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
    hp = 30471,
    stats = { [1] = 60, [2] = 204, [3] = 426, [5] = 230 },  -- power, will, vigor, quick
    derived = { [1] = 904, [2] = 716, [3] = 563 },  -- attack, defense, magic defense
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
    exp = 51290,
    gold = 13181,
    hp = 37486,
    stats = { [1] = 65, [2] = 220, [3] = 458, [4] = 21, [5] = 273 },  -- power, will, vigor, agile, quick
    derived = { [1] = 952, [2] = 756, [3] = 618, [4] = 96, [5] = 21 },  -- attack, defense, magic defense, hit, dodge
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
    rank = 80,
    exp = 58735,
    gold = 14407,
    hp = 45604,
    stats = { [1] = 70, [2] = 236, [3] = 487, [4] = 22, [5] = 319 },  -- power, will, vigor, agile, quick
    derived = { [1] = 1002, [2] = 793, [3] = 668, [4] = 97, [5] = 22 },  -- attack, defense, magic defense, hit, dodge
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
    exp = 9417,
    gold = 16911,
    hp = 58136,
    stats = { [1] = 80, [2] = 268, [3] = 555, [4] = 25, [5] = 423 },  -- power, will, vigor, agile, quick
    derived = { [1] = 1126, [2] = 893, [3] = 772, [4] = 100, [5] = 25 },  -- attack, defense, magic defense, hit, dodge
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
    exp = 44967,
    gold = 21839,
    hp = 72818,
    stats = { [1] = 99, [2] = 329, [3] = 659, [4] = 25, [5] = 519 },  -- power, will, vigor, agile, quick
    derived = { [1] = 1910, [2] = 1030, [3] = 947, [4] = 100, [5] = 25 },  -- attack, defense, magic defense, hit, dodge
    drops = { [1] = { chance = 100, item = items.mesh_tights }, [2] = { chance = -1, count = -1, item = -1 }, [3] = { chance = -1, count = -1, item = -1 } },
  },
  own_ai = function(self, battle, party, enemies)
    local step8

    step8 = function()
      if chance(71) then return move(moves.vigoros_charm_60, target.aika_first()) end
      if chance(41) then return attack(target.random_party()) end
      if chance(61) then return move(moves.random_fire, target.party_least_hp()) end
      return move(moves.cannon_fire, target.party_most_hp())
    end

    if self.used_move_this_round() then
      if chance(41) then return attack(target.random_party()) end
      if chance(51) then return move(moves.random_fire, target.party_least_hp()) end
      if chance(71) then return move(moves.vigoros_charm_60, target.aika_first()) end
      return move(moves.cannon_fire, target.party_most_hp())
    end
    if battle.round_is(1) then return step8() end
    if battle.round_is(4) then return step8() end
    if chance(41) then return move(moves.cannon_fire, target.party_most_hp()) end
    if chance(51) then return move(moves.random_fire, target.party_least_hp()) end
    if chance(71) then return move(moves.vigoros_charm_60, target.aika_first()) end
    return attack(target.random_party())
  end,
})

patch.enemy(files.battle.ebinit115, 243, {
  stats = {
    hp = 9680,
    statuses = { [2] = 0, [6] = 0 },
    stats = { [2] = 415, [3] = 90 },  -- will, vigor
    derived = { [1] = 521, [2] = 316, [3] = 316 },  -- attack, defense, magic defense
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
    exp = 2784,
    gold = 747,
    hp = 12096,
    statuses = { [1] = 0, [2] = 0, [3] = 0, [4] = 0, [5] = 0, [6] = 0, [9] = 0 },
    stats = { [2] = 836, [3] = 180, [5] = 368 },  -- will, vigor, quick
    derived = { [1] = 708, [2] = 402, [3] = 507 },  -- attack, defense, magic defense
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
    exp = 2333,
    gold = 578,
    hp = 13944,
    statuses = { [1] = 0, [2] = 0, [3] = 0, [4] = 0, [5] = 0, [6] = 0, [9] = 0 },
    stats = { [2] = 720, [3] = 250 },  -- will, vigor
    derived = { [1] = 818, [2] = 409, [3] = 421 },  -- attack, defense, magic defense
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
    exp = 2144,
    gold = 495,
    hp = 11144,
    statuses = { [1] = 0, [2] = 0, [3] = 0, [4] = 0, [5] = 0, [6] = 0, [9] = 0 },
    stats = { [2] = 816, [3] = 304 },  -- will, vigor
    derived = { [1] = 936, [2] = 486 },  -- attack, defense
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
    hp = 6021,
    elements = { [1] = 10, [3] = 10 },  -- green, purple
    stats = { [2] = 693, [3] = 264 },  -- will, vigor
    derived = { [1] = 919, [2] = 441, [3] = 436 },  -- attack, defense, magic defense
    drops = { [1] = { chance = 5, count = 1, item = items.gold_pollen } },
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
    hp = 6006,
    elements = { [1] = 10, [3] = 10 },  -- green, purple
    stats = { [2] = 693, [3] = 258 },  -- will, vigor
    derived = { [1] = 850, [2] = 419, [3] = 436 },  -- attack, defense, magic defense
    drops = { [1] = { chance = 5, count = 1, item = items.gold_pollen } },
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
    hp = 7578,
    stats = { [2] = 664, [3] = 298 },  -- will, vigor
    derived = { [1] = 667, [2] = 458, [3] = 365 },  -- attack, defense, magic defense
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
    hp = 11256,
    stats = { [2] = 792, [3] = 356 },  -- will, vigor
    derived = { [1] = 802, [2] = 546, [3] = 436 },  -- attack, defense, magic defense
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
    exp = 971,
    gold = 429,
    hp = 2780,
    elements = { [1] = 9, [4] = 11, [5] = 9, [6] = 11 },  -- green, blue, yellow, silver
    stats = { [1] = 55, [2] = 188, [3] = 125, [4] = 60, [5] = 220 },  -- power, will, vigor, agile, quick
    derived = { [1] = 457, [2] = 212, [3] = 542 },  -- attack, defense, magic defense
    drops = { [1] = { chance = 5, count = 1, item = items.thermal_grease } },
  },
})

patch.enemy(files.battle.ecinit000, 0, {
  stats = {
    drops = { [1] = { item = items.sacri_crystal } },
  },
})

patch.enemy(files.battle.ecinit001, 1, {
  stats = {
    rank = 15,
    gold = 3,
    hp = 40,
    elements = { [4] = 10, [5] = 10 },  -- blue, yellow
    statuses = { [3] = 10, [4] = 10, [5] = 10, [6] = 0 },
    stats = { [2] = 16, [3] = 12, [5] = 27 },  -- will, vigor, quick
    derived = { [1] = 36, [2] = 38, [3] = 50, [4] = 105 },  -- attack, defense, magic defense, hit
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
    exp = 21,
    gold = 123,
    hp = 148,
    elements = { [1] = 10, [5] = 11, [6] = 9 },  -- green, yellow, silver
    statuses = { [2] = 9, [3] = 10, [4] = 10, [5] = 10, [9] = 11 },
    stats = { [2] = 30, [3] = 25, [4] = 5, [5] = 39 },  -- will, vigor, agile, quick
    derived = { [1] = 96, [2] = 91, [3] = 60 },  -- attack, defense, magic defense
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
    hp = 110,
    elements = { [1] = 8, [2] = 5, [3] = 20, [4] = 10, [5] = 5 },  -- green, red, purple, blue, yellow
    statuses = { [1] = 20, [2] = 20, [3] = 20, [4] = 20, [5] = 20, [6] = 0, [9] = 20 },
    stats = { [1] = 4, [2] = 25, [3] = 5, [4] = 20, [5] = 37 },  -- power, will, vigor, agile, quick
    derived = { [1] = 66, [2] = 90, [3] = 32, [4] = 80 },  -- attack, defense, magic defense, hit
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
    exp = 12,
    gold = 48,
    hp = 635,
    elements = { [1] = 11, [2] = 14, [3] = 7, [4] = 9 },  -- green, red, purple, blue
    statuses = { [1] = 11, [2] = 10, [4] = 9, [5] = 9 },
    stats = { [2] = 33, [3] = 28, [4] = 10, [5] = 52 },  -- will, vigor, agile, quick
    derived = { [1] = 96, [2] = 74, [3] = 68 },  -- attack, defense, magic defense
    drops = { [1] = { chance = 4, count = 1, item = items.throwing_blade }, [2] = { chance = 1, count = 1, item = items.moonberry } },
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
    hp = 406,
    elements = { [1] = 9, [6] = 11 },  -- green, silver
    statuses = { [1] = 5, [2] = 5, [3] = 5, [4] = 5, [5] = 5, [6] = 10, [9] = 5 },
    stats = { [2] = 132, [3] = 40, [5] = 55 },  -- will, vigor, quick
    derived = { [1] = 100, [2] = 89, [3] = 156, [4] = 70, [5] = 25 },  -- attack, defense, magic defense, hit, dodge
    drops = { [1] = { chance = 50, count = 1, item = items.sacres_crystal }, [2] = { chance = 100, count = 1, item = items.risan_crystal } },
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
    exp = 6,
    gold = 18,
    hp = 137,
    elements = { [1] = 11, [2] = 9, [3] = 11, [4] = 10, [5] = 9 },  -- green, red, purple, blue, yellow
    statuses = { [1] = 22, [2] = 20, [3] = 20, [5] = 22, [6] = 0, [9] = 18 },
    stats = { [1] = 6, [2] = 28, [3] = 19, [5] = 41 },  -- power, will, vigor, quick
    derived = { [1] = 82, [3] = 50, [4] = 85 },  -- attack, magic defense, hit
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
    hp = 303,
    stats = { [2] = 122, [3] = 58, [5] = 62 },  -- will, vigor, quick
    derived = { [1] = 136, [2] = 101 },  -- attack, defense
  },
})

patch.enemy(files.battle.ecinit010, 10, {
  stats = {
    hp = 420,
    stats = { [2] = 60, [3] = 57, [5] = 46 },  -- will, vigor, quick
    derived = { [1] = 151, [2] = 111 },  -- attack, defense
    drops = { [1] = { item = items.sacres_crystal } },
  },
})

patch.enemy(files.battle.ecinit011, 11, {
  stats = {
    hp = 517,
    stats = { [2] = 222, [3] = 128, [5] = 108 },  -- will, vigor, quick
    derived = { [1] = 251, [2] = 224 },  -- attack, defense
  },
})

patch.enemy(files.battle.ecinit012, 12, {
  stats = {
    hp = 331,
    stats = { [5] = 109 },  -- quick
    derived = { [1] = 216, [2] = 236, [3] = 236 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.ecinit013, 13, {
  stats = {
    hp = 267,
    stats = { [2] = 94, [3] = 55 },  -- will, vigor
    derived = { [1] = 175 },  -- attack
  },
})

patch.enemy(files.battle.ecinit014, 14, {
  stats = {
    rank = 20,
    exp = 596,
    gold = 1898,
    hp = 1662,
    elements = { [1] = 9, [4] = 11 },  -- green, blue
    statuses = { [1] = 4, [2] = 4, [3] = 4, [4] = 4, [5] = 4, [6] = 0, [9] = 4 },
    stats = { [2] = 87, [3] = 91, [4] = 20, [5] = 80 },  -- will, vigor, agile, quick
    derived = { [1] = 202, [2] = 164, [3] = 135, [4] = 115, [5] = 20 },  -- attack, defense, magic defense, hit, dodge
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
    hp = 85,
    elements = { [1] = 10, [2] = 11, [3] = 9, [4] = 9, [5] = 11, [6] = 10 },  -- green, red, purple, blue, yellow, silver
    statuses = { [2] = 10, [4] = 9, [5] = 9, [6] = 0, [9] = 11 },
    stats = { [1] = 4, [2] = 25, [3] = 64, [4] = 5, [5] = 35 },  -- power, will, vigor, agile, quick
    derived = { [1] = 57, [2] = 64, [3] = 64, [5] = 15 },  -- attack, defense, magic defense, dodge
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
    hp = 297,
    stats = { [2] = 264, [3] = 152, [5] = 153 },  -- will, vigor, quick
    derived = { [1] = 384, [2] = 224, [3] = 282 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.ecinit017, 17, {
  stats = {
    hp = 298,
    stats = { [2] = 145, [5] = 66 },  -- will, quick
    derived = { [1] = 143, [2] = 90, [3] = 82 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.ecinit018, 18, {
  stats = {
    rank = 10,
    exp = 26,
    gold = 30,
    hp = 243,
    elements = { [1] = 11, [2] = 9, [3] = 11, [4] = 10, [5] = 9 },  -- green, red, purple, blue, yellow
    statuses = { [1] = 11, [2] = 10, [4] = 10, [6] = 0, [9] = 9 },
    stats = { [2] = 35, [3] = 29, [5] = 56 },  -- will, vigor, quick
    derived = { [1] = 119, [2] = 99, [3] = 108, [4] = 85, [5] = 25 },  -- attack, defense, magic defense, hit, dodge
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
    hp = 292,
    elements = { [1] = 14, [2] = 14, [3] = 7, [4] = 7 },  -- green, red, purple, blue
    statuses = { [1] = 22, [2] = 20, [3] = 20, [4] = 18, [5] = 18, [9] = 22 },
    stats = { [1] = 7, [2] = 36, [3] = 30, [4] = 25, [5] = 59 },  -- power, will, vigor, agile, quick
    derived = { [1] = 122, [2] = 125, [3] = 81, [4] = 95, [5] = 15 },  -- attack, defense, magic defense, hit, dodge
    drops = { [1] = { chance = 5, count = 1, item = items.revered_voice }, [2] = { chance = 1, count = 1, item = items.moonberry } },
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
    hp = 287,
    stats = { [2] = 186, [3] = 114, [5] = 112 },  -- will, vigor, quick
    derived = { [1] = 236, [2] = 224 },  -- attack, defense
  },
})

patch.enemy(files.battle.ecinit021, 21, {
  stats = {
    hp = 317,
    stats = { [2] = 215, [3] = 144 },  -- will, vigor
    derived = { [1] = 251, [2] = 246 },  -- attack, defense
  },
})

patch.enemy(files.battle.ecinit022, 22, {
  stats = {
    hp = 521,
    stats = { [2] = 297, [3] = 128, [5] = 123 },  -- will, vigor, quick
    derived = { [1] = 267, [2] = 232, [3] = 232 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.ecinit023, 23, {
  stats = {
    hp = 344,
    stats = { [2] = 152, [3] = 74, [5] = 65 },  -- will, vigor, quick
    derived = { [1] = 148, [2] = 82, [3] = 82 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.ecinit024, 24, {
  stats = {
    hp = 311,
    stats = { [2] = 157, [3] = 77, [5] = 79 },  -- will, vigor, quick
    derived = { [1] = 208, [2] = 182, [3] = 182 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.ecinit025, 25, {
  stats = {
    hp = 252,
    stats = { [2] = 174, [3] = 68, [5] = 63 },  -- will, vigor, quick
    derived = { [1] = 186, [2] = 154, [3] = 154 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.ecinit026, 26, {
  stats = {
    hp = 220,
    stats = { [2] = 186, [3] = 128, [5] = 136 },  -- will, vigor, quick
    derived = { [1] = 221, [2] = 224 },  -- attack, defense
  },
})

patch.enemy(files.battle.ecinit027, 27, {
  stats = {
    hp = 222,
    stats = { [2] = 170, [3] = 64, [5] = 83 },  -- will, vigor, quick
    derived = { [1] = 180, [2] = 143, [3] = 143 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.ecinit028, 28, {
  stats = {
    hp = 603,
    stats = { [2] = 156, [3] = 58, [5] = 62 },  -- will, vigor, quick
    derived = { [1] = 173, [2] = 157, [3] = 94 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.ecinit029, 29, {
  stats = {
    hp = 20,
  },
})

patch.enemy(files.battle.ecinit030, 30, {
  stats = {
    hp = 75,
    stats = { [2] = 140, [3] = 100 },  -- will, vigor
    derived = { [1] = 169 },  -- attack
  },
})

patch.enemy(files.battle.ecinit031, 31, {
  stats = {
    hp = 531,
    stats = { [2] = 300, [3] = 100, [5] = 147 },  -- will, vigor, quick
    derived = { [1] = 324, [2] = 264, [3] = 264 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.ecinit032, 32, {
  stats = {
    exp = 245,
    gold = 128,
    hp = 1376,
    stats = { [2] = 243, [3] = 142, [5] = 126 },  -- will, vigor, quick
    derived = { [1] = 301, [2] = 298, [3] = 288 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.ecinit033, 33, {
  stats = {
    hp = 1917,
    stats = { [2] = 254, [3] = 89, [5] = 99 },  -- will, vigor, quick
    derived = { [1] = 292, [2] = 249, [3] = 249 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.ecinit034, 34, {
  stats = {
    hp = 211,
    stats = { [2] = 141, [3] = 49 },  -- will, vigor
    derived = { [1] = 139, [2] = 109, [3] = 109 },  -- attack, defense, magic defense
    drops = { [1] = { chance = 6, item = items.risan_crystal }, [2] = { chance = 2, item = items.ivy_band }, [3] = { chance = 1, count = 1, item = items.moonberry } },
  },
})

patch.enemy(files.battle.ecinit035, 35, {
  stats = {
    hp = 437,
    stats = { [2] = 277, [3] = 128, [5] = 106 },  -- will, vigor, quick
    derived = { [1] = 249, [2] = 232, [3] = 232 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.ecinit036, 36, {
  stats = {
    hp = 397,
    stats = { [5] = 101 },  -- quick
    derived = { [1] = 234, [2] = 280, [3] = 280 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.ecinit037, 37, {
  stats = {
    hp = 444,
    stats = { [2] = 306, [3] = 126, [5] = 188 },  -- will, vigor, quick
    derived = { [1] = 389, [2] = 285, [3] = 285 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.ecinit038, 38, {
  stats = {
    hp = 2933,
    stats = { [2] = 276, [3] = 192, [5] = 80 },  -- will, vigor, quick
    derived = { [1] = 303, [2] = 232, [3] = 232 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.ecinit039, 39, {
  stats = {
    hp = 285,
    stats = { [2] = 276, [3] = 152, [5] = 115 },  -- will, vigor, quick
    derived = { [1] = 276, [2] = 280, [3] = 280 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.ecinit040, 40, {
  stats = {
    hp = 1617,
    stats = { [5] = 98 },  -- quick
    derived = { [1] = 289, [2] = 265, [3] = 265 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.ecinit041, 41, {
  stats = {
    hp = 96,
    stats = { [5] = 110 },  -- quick
    derived = { [1] = 264, [2] = 268 },  -- attack, defense
  },
})

patch.enemy(files.battle.ecinit042, 42, {
  stats = {
    hp = 290,
    stats = { [2] = 186, [3] = 128, [5] = 119 },  -- will, vigor, quick
    derived = { [1] = 280, [2] = 294, [3] = 294 },  -- attack, defense, magic defense
    drops = { [1] = { chance = 10, count = 4 }, [2] = { chance = 33, count = 3, item = items.grapor_meat }, [3] = { chance = 50, count = 2, item = items.grapor_meat }, [4] = { chance = 100, count = 1, item = items.grapor_meat } },
  },
})

patch.enemy(files.battle.ecinit043, 43, {
  stats = {
    hp = 626,
    stats = { [2] = 324, [3] = 162, [5] = 161 },  -- will, vigor, quick
    derived = { [1] = 381, [2] = 305, [3] = 305 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.ecinit044, 44, {
  stats = {
    hp = 716,
    stats = { [2] = 372, [3] = 140, [5] = 156 },  -- will, vigor, quick
    derived = { [1] = 341, [2] = 284, [3] = 284 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.ecinit045, 45, {
  stats = {
    hp = 518,
    stats = { [2] = 264, [3] = 152, [5] = 153 },  -- will, vigor, quick
    derived = { [1] = 374, [2] = 224, [3] = 282 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.ecinit046, 46, {
  stats = {
    hp = 779,
    stats = { [2] = 398, [5] = 180 },  -- will, quick
    derived = { [1] = 564, [2] = 195, [3] = 195 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.ecinit047, 47, {
  stats = {
    hp = 228,
    stats = { [2] = 258, [3] = 88, [5] = 88 },  -- will, vigor, quick
    derived = { [1] = 236, [2] = 236, [3] = 236 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.ecinit048, 48, {
  stats = {
    hp = 453,
    stats = { [2] = 240, [3] = 91, [5] = 103 },  -- will, vigor, quick
    derived = { [1] = 194, [2] = 241, [3] = 188 },  -- attack, defense, magic defense
    drops = { [1] = { chance = 2, item = items.sacres_crystal } },
  },
})

patch.enemy(files.battle.ecinit049, 49, {
  stats = {
    hp = 432,
    stats = { [2] = 256, [3] = 136, [5] = 152 },  -- will, vigor, quick
    derived = { [1] = 374, [2] = 224, [3] = 224 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.ecinit050, 50, {
  stats = {
    hp = 744,
    stats = { [2] = 186, [3] = 38, [5] = 118 },  -- will, vigor, quick
    derived = { [1] = 228, [2] = 380 },  -- attack, defense
  },
})

patch.enemy(files.battle.ecinit051, 51, {
  stats = {
    hp = 4143,
    stats = { [2] = 465, [3] = 208, [5] = 150 },  -- will, vigor, quick
    derived = { [1] = 589, [2] = 313, [3] = 285 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.ecinit052, 52, {
  stats = {
    hp = 868,
    stats = { [2] = 456, [3] = 140, [5] = 190 },  -- will, vigor, quick
    derived = { [1] = 592, [2] = 276, [3] = 276 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.ecinit053, 53, {
  stats = {
    hp = 974,
    stats = { [2] = 456, [3] = 140, [5] = 190 },  -- will, vigor, quick
    derived = { [1] = 624, [2] = 276, [3] = 276 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.ecinit054, 54, {
  stats = {
    hp = 425,
    stats = { [2] = 208, [3] = 102 },  -- will, vigor
    derived = { [1] = 256 },  -- attack
  },
})

patch.enemy(files.battle.ecinit055, 55, {
  stats = {
    hp = 4166,
    stats = { [2] = 411, [3] = 184, [5] = 160 },  -- will, vigor, quick
    derived = { [1] = 476, [2] = 347, [3] = 347 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.ecinit056, 56, {
  stats = {
    hp = 1456,
    stats = { [2] = 704, [3] = 246, [5] = 199 },  -- will, vigor, quick
    derived = { [1] = 604, [2] = 295, [3] = 517 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.ecinit057, 57, {
  stats = {
    hp = 454,
    stats = { [2] = 274, [3] = 180, [5] = 157 },  -- will, vigor, quick
    derived = { [1] = 402, [2] = 326, [3] = 326 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.ecinit058, 58, {
  stats = {
    hp = 164,
    stats = { [2] = 272, [3] = 380, [5] = 188 },  -- will, vigor, quick
    derived = { [1] = 376, [2] = 326, [3] = 1044 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.ecinit059, 59, {
  stats = {
    hp = 3324,
    statuses = { [2] = 0, [4] = 0, [5] = 0 },
    stats = { [2] = 324, [3] = 208, [5] = 168 },  -- will, vigor, quick
    derived = { [1] = 400, [2] = 1095, [3] = 68 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.ecinit060, 60, {
  stats = {
    hp = 2208,
    stats = { [2] = 448, [3] = 168, [5] = 166 },  -- will, vigor, quick
    derived = { [1] = 413, [2] = 308, [3] = 246 },  -- attack, defense, magic defense
    drops = { [1] = { item = items.moonberry }, [2] = { chance = -1, count = -1, item = -1 } },
  },
})

patch.enemy(files.battle.ecinit061, 61, {
  stats = {
    hp = 450,
    stats = { [2] = 256, [3] = 170, [5] = 143 },  -- will, vigor, quick
    derived = { [1] = 384, [2] = 282, [3] = 282 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.ecinit062, 62, {
  stats = {
    hp = 1244,
    stats = { [2] = 498, [3] = 228, [5] = 201 },  -- will, vigor, quick
    derived = { [1] = 602, [2] = 616, [3] = 588 },  -- attack, defense, magic defense
    drops = { [1] = { item = items.moonberry }, [2] = { chance = -1, count = -1, item = -1 } },
  },
})

patch.enemy(files.battle.ecinit063, 63, {
  stats = {
    hp = 318,
    stats = { [2] = 278, [3] = 352, [5] = 153 },  -- will, vigor, quick
    derived = { [1] = 379, [2] = 317, [3] = 317 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.ecinit064, 64, {
  stats = {
    stats = { [5] = 95 },  -- quick
    derived = { [1] = 236 },  -- attack
  },
})

patch.enemy(files.battle.ecinit065, 65, {
  stats = {
    hp = 2284,
    stats = { [2] = 456, [3] = 888, [5] = 185 },  -- will, vigor, quick
    derived = { [1] = 673, [2] = 367, [3] = 367 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.ecinit066, 66, {
  stats = {
    hp = 2283,
    stats = { [2] = 395, [3] = 176, [5] = 177 },  -- will, vigor, quick
    derived = { [1] = 606, [2] = 293, [3] = 293 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.ecinit067, 67, {
  stats = {
    hp = 4914,
    stats = { [2] = 484, [3] = 182, [5] = 197 },  -- will, vigor, quick
    derived = { [1] = 738, [2] = 300, [3] = 300 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.ecinit068, 68, {
  stats = {
    hp = 846,
    stats = { [2] = 295, [3] = 196 },  -- will, vigor
    derived = { [1] = 564, [2] = 358, [3] = 293 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.ecinit069, 69, {
  stats = {
    hp = 1776,
    stats = { [2] = 496, [3] = 234, [5] = 196 },  -- will, vigor, quick
    derived = { [1] = 632, [2] = 429, [3] = 343 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.ecinit070, 70, {
  stats = {
    hp = 9763,
    stats = { [2] = 496, [3] = 234, [5] = 196 },  -- will, vigor, quick
    derived = { [1] = 936, [2] = 429, [3] = 343 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.ecinit071, 71, {
  stats = {
    hp = 1237,
    stats = { [2] = 448, [3] = 168, [5] = 168 },  -- will, vigor, quick
    derived = { [1] = 459, [2] = 308, [3] = 246 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.ecinit072, 72, {
  stats = {
    hp = 314,
    stats = { [2] = 136, [3] = 56, [5] = 70 },  -- will, vigor, quick
    derived = { [1] = 153, [2] = 120, [3] = 120 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.ecinit073, 73, {
  stats = {
    hp = 695,
    stats = { [2] = 248, [3] = 85, [5] = 110 },  -- will, vigor, quick
    derived = { [1] = 236, [2] = 197, [3] = 197 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.ecinit074, 74, {
  stats = {
    hp = 5690,
    stats = { [2] = 1135, [3] = 236, [5] = 181 },  -- will, vigor, quick
    derived = { [1] = 675, [2] = 391, [3] = 391 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.ecinit075, 75, {
  stats = {
    hp = 1167,
    stats = { [2] = 291, [3] = 158, [5] = 153 },  -- will, vigor, quick
    derived = { [1] = 292, [2] = 303, [3] = 235 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.ecinit076, 76, {
  stats = {
    hp = 1749,
    stats = { [2] = 402, [3] = 252, [5] = 192 },  -- will, vigor, quick
    derived = { [1] = 662, [2] = 462, [3] = 370 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.ecinit077, 77, {
  stats = {
    hp = 16107,
    stats = { [2] = 685, [3] = 240, [5] = 211 },  -- will, vigor, quick
    derived = { [1] = 785, [2] = 378, [3] = 416 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.ecinit078, 78, {
  stats = {
    hp = 1544,
    stats = { [2] = 685, [3] = 252, [5] = 244 },  -- will, vigor, quick
    derived = { [1] = 630, [2] = 453, [3] = 378 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.ecinit079, 79, {
  stats = {
    hp = 2052,
    stats = { [2] = 685, [3] = 252, [5] = 211 },  -- will, vigor, quick
    derived = { [1] = 688, [2] = 453, [3] = 378 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.ecinit080, 80, {
  stats = {
    hp = 12386,
    stats = { [2] = 685, [3] = 228, [5] = 207 },  -- will, vigor, quick
    derived = { [1] = 800, [2] = 378, [3] = 378 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.ecinit081, 81, {
  stats = {
    hp = 7500,
    stats = { [2] = 295, [3] = 296, [5] = 177 },  -- will, vigor, quick
    derived = { [1] = 675, [2] = 326, [3] = 326 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.ecinit082, 82, {
  stats = {
    hp = 6931,
    stats = { [2] = 492, [3] = 308, [5] = 207 },  -- will, vigor, quick
    derived = { [1] = 825, [2] = 339, [3] = 339 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.ecinit083, 83, {
  stats = {
    hp = 11163,
    stats = { [2] = 1024, [3] = 1008, [5] = 207 },  -- will, vigor, quick
    derived = { [1] = 762, [2] = 454, [3] = 454 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.ecinit084, 84, {
  stats = {
    hp = 801,
    stats = { [2] = 395, [3] = 196, [5] = 183 },  -- will, vigor, quick
    derived = { [1] = 564, [2] = 326, [3] = 326 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.ecinit085, 85, {
  stats = {
    hp = 486,
    stats = { [2] = 378, [3] = 30, [5] = 187 },  -- will, vigor, quick
    derived = { [1] = 378, [2] = 317, [3] = 317 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.ecinit086, 86, {
  stats = {
    hp = 209,
    stats = { [2] = 186, [3] = 244 },  -- will, vigor
    derived = { [1] = 234 },  -- attack
  },
})

patch.enemy(files.battle.ecinit087, 87, {
  stats = {
    hp = 695,
    stats = { [2] = 268, [3] = 104, [5] = 155 },  -- will, vigor, quick
    derived = { [1] = 378, [2] = 190, [3] = 190 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.ecinit088, 88, {
  stats = {
    hp = 647,
    stats = { [2] = 166, [3] = 138, [5] = 128 },  -- will, vigor, quick
    derived = { [1] = 259, [2] = 300 },  -- attack, defense
  },
})

patch.enemy(files.battle.ecinit089, 89, {
  stats = {
    hp = 201,
    stats = { [2] = 370, [3] = 414, [5] = 223 },  -- will, vigor, quick
    derived = { [1] = 576, [2] = 326, [3] = 1042 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.ecinit090, 90, {
  stats = {
    hp = 487,
    stats = { [2] = 252, [5] = 125 },  -- will, quick
    derived = { [1] = 231, [2] = 240, [3] = 240 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.ecinit091, 91, {
  stats = {
    hp = 1502,
    stats = { [2] = 496, [3] = 218, [5] = 202 },  -- will, vigor, quick
    derived = { [1] = 655, [2] = 411, [3] = 308 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.ecinit092, 92, {
  stats = {
    hp = 235,
    stats = { [2] = 276, [3] = 76, [5] = 106 },  -- will, vigor, quick
    derived = { [1] = 294, [2] = 255, [3] = 255 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.ecinit093, 93, {
  stats = {
    hp = 299,
    stats = { [2] = 92, [3] = 65, [5] = 72 },  -- will, vigor, quick
    derived = { [1] = 169 },  -- attack
  },
})

patch.enemy(files.battle.ecinit094, 94, {
  stats = {
    hp = 165,
    stats = { [2] = 276, [3] = 128, [5] = 149 },  -- will, vigor, quick
    derived = { [1] = 250, [2] = 232, [3] = 232 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.ecinit095, 95, {
  stats = {
    hp = 513,
    stats = { [2] = 166, [3] = 138, [5] = 118 },  -- will, vigor, quick
    derived = { [1] = 274, [2] = 248, [3] = 188 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.ecinit096, 96, {
  stats = {
    hp = 509,
    stats = { [2] = 73, [3] = 59, [5] = 59 },  -- will, vigor, quick
    derived = { [1] = 188 },  -- attack
  },
})

patch.enemy(files.battle.ecinit097, 97, {
  stats = {
    hp = 731,
    stats = { [2] = 162, [3] = 122, [5] = 111 },  -- will, vigor, quick
    derived = { [1] = 287, [2] = 223, [3] = 223 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.ecinit098, 98, {
  stats = {
    hp = 836,
    stats = { [2] = 456, [3] = 162, [5] = 212 },  -- will, vigor, quick
    derived = { [1] = 556, [2] = 292, [3] = 292 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.ecinit099, 99, {
  stats = {
    hp = 6516,
    stats = { [2] = 292, [3] = 242, [5] = 136 },  -- will, vigor, quick
    derived = { [1] = 380, [2] = 262, [3] = 285 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.ecinit100, 100, {
  stats = {
    hp = 2298,
    stats = { [2] = 504, [3] = 218, [5] = 202 },  -- will, vigor, quick
    derived = { [1] = 712, [2] = 361, [3] = 361 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.ecinit101, 101, {
  stats = {
    hp = 1453,
    stats = { [2] = 531, [3] = 224, [5] = 200 },  -- will, vigor, quick
    derived = { [1] = 639, [2] = 370, [3] = 370 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.ecinit102, 102, {
  stats = {
    hp = 1348,
    stats = { [2] = 300, [3] = 152, [5] = 132 },  -- will, vigor, quick
    derived = { [1] = 302, [2] = 265, [3] = 254 },  -- attack, defense, magic defense
    drops = { [1] = { item = items.moonberry }, [2] = { chance = -1, count = -1, item = -1 } },
  },
})

patch.enemy(files.battle.ecinit103, 103, {
  stats = {
    hp = 876,
    stats = { [2] = 423, [3] = 166, [5] = 129 },  -- will, vigor, quick
    derived = { [1] = 285, [2] = 212, [3] = 349 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.ecinit104, 104, {
  stats = {
    hp = 678,
    stats = { [2] = 289, [3] = 152, [5] = 125 },  -- will, vigor, quick
    derived = { [1] = 296, [2] = 265, [3] = 254 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.ecinit105, 105, {
  stats = {
    hp = 1635,
    stats = { [2] = 224, [3] = 190, [5] = 164 },  -- will, vigor, quick
    derived = { [1] = 426, [2] = 323, [3] = 308 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.ecinit106, 106, {
  stats = {
    hp = 1238,
    stats = { [2] = 496, [3] = 212, [5] = 203 },  -- will, vigor, quick
    derived = { [1] = 610, [2] = 360, [3] = 343 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.ecinit107, 107, {
  stats = {
    hp = 391,
    stats = { [2] = 200, [3] = 112, [5] = 120 },  -- will, vigor, quick
    derived = { [1] = 251, [2] = 210, [3] = 210 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.ecinit108, 108, {
  stats = {
    hp = 6244,
    stats = { [2] = 606, [3] = 222, [5] = 196 },  -- will, vigor, quick
    derived = { [1] = 684, [2] = 406, [3] = 332 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.ecinit109, 109, {
  stats = {
    hp = 123,
    stats = { [2] = 278, [3] = 284, [5] = 132 },  -- will, vigor, quick
    derived = { [1] = 299, [2] = 244, [3] = 692 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.ecinit110, 110, {
  stats = {
    hp = 1560,
    stats = { [2] = 685, [3] = 228, [5] = 211 },  -- will, vigor, quick
    derived = { [1] = 654, [2] = 453, [3] = 303 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.ecinit111, 111, {
  stats = {
    hp = 3929,
    stats = { [2] = 276, [3] = 138, [5] = 102 },  -- will, vigor, quick
    derived = { [1] = 319, [2] = 272, [3] = 233, [4] = 175 },  -- attack, defense, magic defense, hit
  },
})

patch.enemy(files.battle.ecinit112, 112, {
  stats = {
    hp = 4217,
    stats = { [2] = 286, [3] = 154, [5] = 116 },  -- will, vigor, quick
    derived = { [1] = 340, [2] = 276, [3] = 242 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.ecinit113, 113, {
  stats = {
    hp = 7501,
    stats = { [2] = 184, [3] = 166, [5] = 130 },  -- will, vigor, quick
    derived = { [1] = 332, [2] = 262, [3] = 215 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.ecinit114, 114, {
  stats = {
    hp = 9686,
    stats = { [2] = 204, [3] = 184, [5] = 155 },  -- will, vigor, quick
    derived = { [1] = 550, [2] = 282, [3] = 224 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.ecinit115, 115, {
  stats = {
    hp = 11574,
    stats = { [2] = 216, [3] = 194, [5] = 162 },  -- will, vigor, quick
    derived = { [1] = 600, [2] = 326, [3] = 260 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.ecinit116, 116, {
  stats = {
    hp = 13998,
    stats = { [2] = 295, [3] = 212, [5] = 183 },  -- will, vigor, quick
    derived = { [1] = 761, [2] = 355, [3] = 283 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.ecinit118, 118, {
  stats = {
    hp = 1560,
    stats = { [2] = 685, [3] = 228, [5] = 211 },  -- will, vigor, quick
    derived = { [1] = 654, [2] = 453, [3] = 303 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.ecinit119, 119, {
  stats = {
    hp = 1544,
    stats = { [2] = 685, [3] = 252, [5] = 244 },  -- will, vigor, quick
    derived = { [1] = 630, [2] = 453, [3] = 378 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.ecinit120, 120, {
  stats = {
    hp = 2052,
    stats = { [2] = 685, [3] = 252, [5] = 211 },  -- will, vigor, quick
    derived = { [1] = 688, [2] = 453, [3] = 378 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.epevent, 0, {
  stats = {
    exp = 1,
    gold = 2,
    drops = { [1] = { chance = 50, item = items.risan_crystal }, [2] = { chance = 100, item = items.sacri_crystal } },
  },
})

patch.enemy(files.battle.epevent, 1, {
  stats = {
    gold = 2,
    hp = 40,
    stats = { [5] = 27 },  -- quick
    derived = { [3] = 50 },  -- magic defense
    drops = { [1] = { chance = 50, item = items.risan_crystal }, [2] = { chance = 100, item = items.sacri_crystal } },
  },
})

patch.enemy(files.battle.epevent, 3, {
  stats = {
    exp = 3,
    gold = 15,
    hp = 110,
    elements = { [1] = 8 },  -- green
    stats = { [5] = 37 },  -- quick
    derived = { [1] = 66, [2] = 90 },  -- attack, defense
    drops = { [3] = { chance = 75, count = 1, item = items.risan_crystal } },
  },
})

patch.enemy(files.battle.epevent, 4, {
  stats = {
    exp = 9,
    hp = 635,
    stats = { [5] = 52 },  -- quick
    derived = { [1] = 96 },  -- attack
    drops = { [3] = { chance = 100, count = 1, item = items.risan_crystal } },
  },
})

patch.enemy(files.battle.epevent, 7, {
  stats = {
    stats = { [2] = 132 },  -- will
    drops = { [2] = { chance = 100, count = 1, item = items.risan_crystal } },
  },
})

patch.enemy(files.battle.epevent, 14, {
  stats = {
    hp = 1662,
    stats = { [2] = 87, [3] = 91, [5] = 80 },  -- will, vigor, quick
    derived = { [1] = 202, [2] = 164, [3] = 135 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.epevent, 17, {
  stats = {
    hp = 298,
    stats = { [2] = 145, [5] = 66 },  -- will, quick
    derived = { [1] = 143, [2] = 90, [3] = 82 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.epevent, 24, {
  stats = {
    hp = 311,
    stats = { [2] = 157, [3] = 77, [5] = 79 },  -- will, vigor, quick
    derived = { [1] = 208, [2] = 182, [3] = 182 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.epevent, 32, {
  stats = {
    exp = 245,
    gold = 128,
    hp = 1376,
    stats = { [2] = 243, [3] = 142, [5] = 126 },  -- will, vigor, quick
    derived = { [1] = 301, [2] = 298, [3] = 288 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.epevent, 59, {
  stats = {
    hp = 3324,
    statuses = { [2] = 0, [4] = 0, [5] = 0 },
    stats = { [2] = 324, [3] = 208, [5] = 168 },  -- will, vigor, quick
    derived = { [1] = 400, [2] = 1095, [3] = 68 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.epevent, 60, {
  stats = {
    hp = 2208,
    stats = { [2] = 448, [3] = 168, [5] = 166 },  -- will, vigor, quick
    derived = { [1] = 413, [2] = 308, [3] = 246 },  -- attack, defense, magic defense
    drops = { [1] = { item = items.moonberry }, [2] = { chance = -1, count = -1, item = -1 } },
  },
})

patch.enemy(files.battle.epevent, 71, {
  stats = {
    hp = 1237,
    stats = { [2] = 448, [3] = 168, [5] = 168 },  -- will, vigor, quick
    derived = { [1] = 459, [2] = 308, [3] = 246 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.epevent, 72, {
  stats = {
    hp = 314,
    stats = { [2] = 136, [3] = 56, [5] = 70 },  -- will, vigor, quick
    derived = { [1] = 153, [2] = 120, [3] = 120 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.epevent, 73, {
  stats = {
    hp = 695,
    stats = { [2] = 248, [3] = 85, [5] = 110 },  -- will, vigor, quick
    derived = { [1] = 236, [2] = 197, [3] = 197 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.epevent, 75, {
  stats = {
    hp = 1167,
    stats = { [2] = 291, [3] = 158, [5] = 153 },  -- will, vigor, quick
    derived = { [1] = 292, [2] = 303, [3] = 235 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.epevent, 99, {
  stats = {
    hp = 6516,
    stats = { [2] = 292, [3] = 242, [5] = 136 },  -- will, vigor, quick
    derived = { [1] = 380, [2] = 262, [3] = 285 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.epevent, 100, {
  stats = {
    hp = 2298,
    stats = { [2] = 504, [3] = 218, [5] = 202 },  -- will, vigor, quick
    derived = { [1] = 712, [2] = 361, [3] = 361 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.epevent, 102, {
  stats = {
    hp = 1348,
    stats = { [2] = 300, [3] = 152, [5] = 132 },  -- will, vigor, quick
    derived = { [1] = 302, [2] = 265, [3] = 254 },  -- attack, defense, magic defense
    drops = { [1] = { item = items.moonberry }, [2] = { chance = -1, count = -1, item = -1 } },
  },
})

patch.enemy(files.battle.epevent, 105, {
  stats = {
    hp = 1635,
    stats = { [2] = 224, [3] = 190, [5] = 164 },  -- will, vigor, quick
    derived = { [1] = 426, [2] = 323, [3] = 308 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.epevent, 106, {
  stats = {
    hp = 1238,
    stats = { [2] = 496, [3] = 212, [5] = 203 },  -- will, vigor, quick
    derived = { [1] = 610, [2] = 360, [3] = 343 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.epevent, 108, {
  stats = {
    hp = 6244,
    stats = { [2] = 606, [3] = 222, [5] = 196 },  -- will, vigor, quick
    derived = { [1] = 684, [2] = 406, [3] = 332 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.epevent, 111, {
  stats = {
    hp = 3929,
    stats = { [2] = 276, [3] = 138, [5] = 102 },  -- will, vigor, quick
    derived = { [1] = 319, [2] = 272, [3] = 233, [4] = 175 },  -- attack, defense, magic defense, hit
  },
})

patch.enemy(files.battle.epevent, 112, {
  stats = {
    hp = 4217,
    stats = { [2] = 286, [3] = 154, [5] = 116 },  -- will, vigor, quick
    derived = { [1] = 340, [2] = 276, [3] = 242 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.epevent, 113, {
  stats = {
    hp = 7501,
    stats = { [2] = 184, [3] = 166, [5] = 130 },  -- will, vigor, quick
    derived = { [1] = 332, [2] = 262, [3] = 215 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.epevent, 114, {
  stats = {
    hp = 9686,
    stats = { [2] = 204, [3] = 184, [5] = 155 },  -- will, vigor, quick
    derived = { [1] = 550, [2] = 282, [3] = 224 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.epevent, 115, {
  stats = {
    hp = 11574,
    stats = { [2] = 216, [3] = 194, [5] = 162 },  -- will, vigor, quick
    derived = { [1] = 600, [2] = 326, [3] = 260 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.epevent, 116, {
  stats = {
    hp = 13998,
    stats = { [2] = 295, [3] = 212, [5] = 183 },  -- will, vigor, quick
    derived = { [1] = 761, [2] = 355, [3] = 283 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.epevent, 128, {
  stats = {
    exp = 18,
    gold = 82,
    drops = { [1] = { item = items.sacri_crystal } },
  },
})

patch.enemy(files.battle.epevent, 129, {
  stats = {
    exp = 191,
    gold = 611,
    stats = { [5] = 40 },  -- quick
    derived = { [1] = 111 },  -- attack
  },
})

patch.enemy(files.battle.epevent, 130, {
  stats = {
    stats = { [2] = 82, [3] = 59, [5] = 64 },  -- will, vigor, quick
    derived = { [1] = 162, [2] = 106, [3] = 106 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.epevent, 131, {
  stats = {
    stats = { [2] = 123 },  -- will
  },
})

patch.enemy(files.battle.epevent, 132, {
  stats = {
    rank = 20,
    stats = { [2] = 621, [3] = 226, [4] = 15, [5] = 203 },  -- will, vigor, agile, quick
    derived = { [1] = 680, [2] = 374, [3] = 374, [4] = 120, [5] = 10 },  -- attack, defense, magic defense, hit, dodge
  },
})

patch.enemy(files.battle.epevent, 133, {
  stats = {
    exp = 355,
    gold = 635,
    hp = 834,
    stats = { [2] = 186, [3] = 82, [4] = 25, [5] = 68 },  -- will, vigor, agile, quick
    derived = { [1] = 166, [2] = 136, [3] = 235 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.epevent, 134, {
  stats = {
    hp = 5223,
    statuses = { [4] = 0, [5] = 0 },
    stats = { [2] = 109, [3] = 104, [5] = 87 },  -- will, vigor, quick
    derived = { [1] = 298, [2] = 218, [3] = 257, [5] = 5 },  -- attack, defense, magic defense, dodge
  },
})

patch.enemy(files.battle.epevent, 136, {
  stats = {
    exp = 2004,
    gold = 795,
    statuses = { [1] = 0, [3] = 0, [4] = 0, [5] = 0, [9] = 0 },
    stats = { [5] = 101 },  -- quick
    drops = { [1] = { item = items.sacrum_crystal } },
  },
})

patch.enemy(files.battle.epevent, 137, {
  stats = {
    hp = 13739,
    statuses = { [1] = 0, [3] = 0, [4] = 0, [5] = 0, [9] = 0 },
    stats = { [2] = 234, [3] = 116, [5] = 116 },  -- will, vigor, quick
    derived = { [1] = 401, [2] = 206, [3] = 206 },  -- attack, defense, magic defense
    drops = { [1] = { item = items.moonberry } },
  },
})

patch.enemy(files.battle.epevent, 138, {
  stats = {
    rank = 30,
    hp = 6621,
    stats = { [2] = 188, [3] = 282, [4] = 15, [5] = 129 },  -- will, vigor, agile, quick
    derived = { [1] = 316, [2] = 675, [3] = 175, [4] = 115 },  -- attack, defense, magic defense, hit
  },
})

patch.enemy(files.battle.epevent, 139, {
  stats = {
    rank = 30,
    hp = 6621,
    stats = { [2] = 188, [3] = 282, [4] = 15, [5] = 129 },  -- will, vigor, agile, quick
    derived = { [1] = 316, [2] = 675, [3] = 175, [4] = 115 },  -- attack, defense, magic defense, hit
  },
})

patch.enemy(files.battle.epevent, 140, {
  stats = {
    rank = 20,
    stats = { [2] = 757, [3] = 232, [4] = 20, [5] = 213 },  -- will, vigor, agile, quick
    derived = { [1] = 1044, [2] = 383, [3] = 383, [4] = 120, [5] = 20 },  -- attack, defense, magic defense, hit, dodge
  },
})

patch.enemy(files.battle.epevent, 141, {
  stats = {
    hp = 10473,
    stats = { [2] = 191, [3] = 280, [5] = 135 },  -- will, vigor, quick
    derived = { [1] = 552, [2] = 278, [3] = 278 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.epevent, 142, {
  stats = {
    exp = 4027,
    gold = 2339,
    statuses = { [4] = 0, [5] = 0, [9] = 0 },
    stats = { [2] = 194, [3] = 176, [5] = 134 },  -- will, vigor, quick
    derived = { [1] = 422, [2] = 325, [3] = 266 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.epevent, 144, {
  stats = {
    exp = 13448,
    gold = 3462,
    hp = 16298,
    statuses = { [1] = 0, [3] = 0, [4] = 0, [5] = 0, [6] = 0, [9] = 0 },
    stats = { [2] = 1042, [3] = 358, [5] = 163 },  -- will, vigor, quick
    derived = { [1] = 699, [2] = 394, [3] = 394 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.epevent, 145, {
  stats = {
    exp = 2161,
    hp = 9384,
    statuses = { [1] = 0, [3] = 0, [4] = 0, [5] = 0, [9] = 0 },
    stats = { [2] = 321, [3] = 178 },  -- will, vigor
    derived = { [1] = 702, [2] = 295, [3] = 295 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.epevent, 146, {
  stats = {
    exp = 2161,
    hp = 9384,
    statuses = { [1] = 0, [3] = 0, [4] = 0, [5] = 0, [9] = 0 },
    stats = { [2] = 321, [3] = 178 },  -- will, vigor
    derived = { [1] = 702, [2] = 295, [3] = 295 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.epevent, 147, {
  stats = {
    hp = 19716,
    statuses = { [3] = 0, [4] = 0, [9] = 0 },
    stats = { [2] = 1673, [3] = 186, [5] = 252 },  -- will, vigor, quick
    derived = { [1] = 372, [3] = 672 },  -- attack, magic defense
  },
})

patch.enemy(files.battle.epevent, 148, {
  stats = {
    exp = 6714,
    gold = 3246,
    hp = 12881,
    statuses = { [3] = 0, [4] = 0, [5] = 0, [9] = 0 },
    stats = { [2] = 600, [3] = 374, [5] = 218 },  -- will, vigor, quick
    derived = { [1] = 700, [2] = 413, [3] = 413 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.epevent, 149, {
  stats = {
    exp = 14085,
    hp = 46424,
    stats = { [2] = 396, [3] = 486, [5] = 200 },  -- will, vigor, quick
    derived = { [1] = 697, [2] = 402, [3] = 402 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.epevent, 150, {
  stats = {
    hp = 12386,
    stats = { [2] = 685, [3] = 344, [5] = 211 },  -- will, vigor, quick
    derived = { [1] = 774, [2] = 435, [3] = 378 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.epevent, 151, {
  stats = {
    exp = 22952,
    hp = 47403,
    stats = { [2] = 621, [3] = 226, [5] = 203 },  -- will, vigor, quick
    derived = { [1] = 680, [2] = 374, [3] = 374 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.epevent, 152, {
  stats = {
    rank = 20,
    stats = { [2] = 757, [3] = 232, [4] = 20, [5] = 213 },  -- will, vigor, agile, quick
    derived = { [1] = 1044, [2] = 383, [3] = 383, [5] = 20 },  -- attack, defense, magic defense, dodge
  },
})

patch.enemy(files.battle.epevent, 153, {
  stats = {
    exp = 23824,
    gold = 15669,
    hp = 27407,
    stats = { [2] = 757, [3] = 232, [5] = 213 },  -- will, vigor, quick
    derived = { [1] = 987, [2] = 383, [3] = 383 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.epevent, 154, {
  stats = {
    exp = 9315,
    hp = 33671,
    stats = { [2] = 528, [3] = 232, [5] = 207 },  -- will, vigor, quick
    derived = { [1] = 825, [2] = 365, [3] = 402 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.epevent, 155, {
  stats = {
    hp = 6174,
    stats = { [2] = 300, [3] = 132, [5] = 130 },  -- will, vigor, quick
    derived = { [1] = 425, [2] = 250, [3] = 250 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.epevent, 156, {
  stats = {
    hp = 1122,
    stats = { [2] = 270, [3] = 126, [5] = 119 },  -- will, vigor, quick
    derived = { [1] = 333, [2] = 240, [3] = 240 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.epevent, 157, {
  stats = {
    exp = 16961,
    gold = 19586,
    hp = 56703,
    stats = { [2] = 770, [3] = 268, [5] = 218 },  -- will, vigor, quick
    derived = { [1] = 1056, [2] = 444, [3] = 444 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.epevent, 158, {
  stats = {
    hp = 6874,
    stats = { [2] = 297, [3] = 108 },  -- will, vigor
    derived = { [1] = 401, [2] = 120 },  -- attack, defense
  },
})

patch.enemy(files.battle.epevent, 159, {
  stats = {
    hp = 8819,
    stats = { [2] = 435, [3] = 130 },  -- will, vigor
    derived = { [1] = 477, [2] = 164 },  -- attack, defense
  },
})

patch.enemy(files.battle.epevent, 160, {
  stats = {
    hp = 10812,
    stats = { [2] = 666, [3] = 158 },  -- will, vigor
    derived = { [1] = 570, [2] = 202 },  -- attack, defense
  },
})

patch.enemy(files.battle.epevent, 161, {
  stats = {
    hp = 12401,
    stats = { [2] = 894, [3] = 192 },  -- will, vigor
    derived = { [1] = 676, [2] = 266 },  -- attack, defense
  },
})

patch.enemy(files.battle.epevent, 162, {
  stats = {
    hp = 14975,
    stats = { [2] = 1125, [3] = 228 },  -- will, vigor
    derived = { [1] = 781, [2] = 342 },  -- attack, defense
  },
})

patch.enemy(files.battle.epevent, 163, {
  stats = {
    stats = { [2] = 654, [3] = 216 },  -- will, vigor
    derived = { [1] = 702, [2] = 270 },  -- attack, defense
  },
})

patch.enemy(files.battle.epevent, 164, {
  stats = {
    stats = { [2] = 746, [3] = 258 },  -- will, vigor
    derived = { [1] = 764, [2] = 455 },  -- attack, defense
  },
})

patch.enemy(files.battle.epevent, 165, {
  stats = {
    stats = { [2] = 900, [3] = 352 },  -- will, vigor
    derived = { [1] = 868, [2] = 905 },  -- attack, defense
  },
})

patch.enemy(files.battle.epevent, 166, {
  stats = {
    stats = { [2] = 1052, [3] = 394 },  -- will, vigor
    derived = { [1] = 972, [2] = 1015 },  -- attack, defense
  },
})

patch.enemy(files.battle.epevent, 167, {
  stats = {
    stats = { [2] = 1206, [3] = 434 },  -- will, vigor
    derived = { [1] = 1076, [2] = 1120 },  -- attack, defense
  },
})

patch.enemy(files.battle.epevent, 168, {
  stats = {
    stats = { [2] = 838, [3] = 332 },  -- will, vigor
    derived = { [1] = 822, [2] = 381, [3] = 620 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.epevent, 169, {
  stats = {
    stats = { [2] = 934, [3] = 358 },  -- will, vigor
    derived = { [1] = 886, [2] = 409, [3] = 669 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.epevent, 170, {
  stats = {
    stats = { [2] = 1092, [3] = 374 },  -- will, vigor
    derived = { [1] = 992, [2] = 376, [3] = 748 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.epevent, 171, {
  stats = {
    stats = { [2] = 1250, [3] = 414 },  -- will, vigor
    derived = { [1] = 1096, [2] = 420, [3] = 827 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.epevent, 172, {
  stats = {
    stats = { [2] = 1408, [3] = 456 },  -- will, vigor
    derived = { [1] = 1202, [2] = 466, [3] = 908 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.epevent, 173, {
  stats = {
    hp = 23444,
    stats = { [2] = 1007, [3] = 362 },  -- will, vigor
    derived = { [1] = 814, [2] = 417 },  -- attack, defense
  },
})

patch.enemy(files.battle.epevent, 174, {
  stats = {
    hp = 27142,
    stats = { [2] = 1101, [3] = 387 },  -- will, vigor
    derived = { [1] = 917, [2] = 445 },  -- attack, defense
  },
})

patch.enemy(files.battle.epevent, 175, {
  stats = {
    hp = 28098,
    stats = { [2] = 1259, [3] = 429 },  -- will, vigor
    derived = { [1] = 1015, [2] = 494 },  -- attack, defense
  },
})

patch.enemy(files.battle.epevent, 176, {
  stats = {
    hp = 31632,
    stats = { [2] = 1419, [3] = 450 },  -- will, vigor
    derived = { [1] = 1099, [2] = 542 },  -- attack, defense
  },
})

patch.enemy(files.battle.epevent, 177, {
  stats = {
    hp = 34278,
    stats = { [2] = 1575, [3] = 527 },  -- will, vigor
    derived = { [1] = 1180, [2] = 591 },  -- attack, defense
  },
})

patch.enemy(files.battle.epevent, 178, {
  stats = {
    hp = 9714,
    stats = { [2] = 434, [3] = 330 },  -- will, vigor
    derived = { [1] = 688, [2] = 402, [3] = 206 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.epevent, 179, {
  stats = {
    hp = 10596,
    stats = { [2] = 469, [3] = 422 },  -- will, vigor
    derived = { [1] = 872, [2] = 554, [3] = 221 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.epevent, 180, {
  stats = {
    hp = 11968,
    stats = { [2] = 525, [3] = 468 },  -- will, vigor
    derived = { [1] = 1026, [2] = 612, [3] = 248 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.epevent, 181, {
  stats = {
    hp = 13358,
    stats = { [2] = 581, [3] = 522 },  -- will, vigor
    derived = { [1] = 1238, [2] = 686, [3] = 274 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.epevent, 182, {
  stats = {
    hp = 15086,
    stats = { [2] = 637, [3] = 586 },  -- will, vigor
    derived = { [1] = 1452, [2] = 777, [3] = 300 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.epevent, 183, {
  stats = {
    hp = 8366,
    stats = { [2] = 742, [3] = 202 },  -- will, vigor
    derived = { [1] = 402, [2] = 226, [3] = 446 },  -- attack, defense, magic defense
    drops = { [1] = { item = items.moonberry } },
  },
})

patch.enemy(files.battle.epevent, 184, {
  stats = {
    hp = 9010,
    stats = { [2] = 914, [3] = 262 },  -- will, vigor
    derived = { [1] = 433, [2] = 387, [3] = 480 },  -- attack, defense, magic defense
    drops = { [1] = { item = items.moonberry } },
  },
})

patch.enemy(files.battle.epevent, 185, {
  stats = {
    hp = 10172,
    stats = { [2] = 1183, [3] = 298 },  -- will, vigor
    derived = { [1] = 484, [2] = 450, [3] = 537 },  -- attack, defense, magic defense
    drops = { [1] = { item = items.moonberry } },
  },
})

patch.enemy(files.battle.epevent, 186, {
  stats = {
    hp = 11148,
    stats = { [2] = 1477, [3] = 332 },  -- will, vigor
    derived = { [1] = 535, [2] = 507, [3] = 594 },  -- attack, defense, magic defense
    drops = { [1] = { item = items.moonberry } },
  },
})

patch.enemy(files.battle.epevent, 187, {
  stats = {
    hp = 12170,
    stats = { [2] = 1922, [3] = 372 },  -- will, vigor
    derived = { [1] = 588, [2] = 576, [3] = 651 },  -- attack, defense, magic defense
    drops = { [1] = { item = items.moonberry } },
  },
})

patch.enemy(files.battle.epevent, 188, {
  stats = {
    hp = 9532,
    stats = { [2] = 396, [3] = 200 },  -- will, vigor
    derived = { [1] = 568, [2] = 332, [3] = 332 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.epevent, 189, {
  stats = {
    hp = 10242,
    stats = { [2] = 469, [3] = 258 },  -- will, vigor
    derived = { [1] = 617, [2] = 498, [3] = 358 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.epevent, 190, {
  stats = {
    hp = 11380,
    stats = { [2] = 588, [3] = 290 },  -- will, vigor
    derived = { [1] = 697, [2] = 558, [3] = 400 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.epevent, 191, {
  stats = {
    hp = 12500,
    stats = { [2] = 711, [3] = 314 },  -- will, vigor
    derived = { [1] = 781, [2] = 598, [3] = 443 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.epevent, 192, {
  stats = {
    hp = 13592,
    stats = { [2] = 816, [3] = 346 },  -- will, vigor
    derived = { [1] = 861, [2] = 661, [3] = 486 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.epevent, 193, {
  stats = {
    hp = 26084,
    stats = { [2] = 615, [3] = 302 },  -- will, vigor
    derived = { [1] = 760, [2] = 424, [3] = 410 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.epevent, 194, {
  stats = {
    hp = 28061,
    stats = { [2] = 690, [3] = 316 },  -- will, vigor
    derived = { [1] = 835, [2] = 433, [3] = 438 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.epevent, 195, {
  stats = {
    hp = 33212,
    stats = { [2] = 810, [3] = 342 },  -- will, vigor
    derived = { [1] = 950, [2] = 458, [3] = 484 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.epevent, 196, {
  stats = {
    hp = 36147,
    stats = { [2] = 935, [3] = 376 },  -- will, vigor
    derived = { [1] = 1064, [2] = 506, [3] = 531 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.epevent, 197, {
  stats = {
    hp = 39509,
    stats = { [2] = 1065, [3] = 420 },  -- will, vigor
    derived = { [1] = 1181, [2] = 578, [3] = 578 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.epevent, 198, {
  stats = {
    hp = 5757,
    stats = { [2] = 375, [3] = 114 },  -- will, vigor
    derived = { [1] = 322, [2] = 110 },  -- attack, defense
    drops = { [1] = { item = items.assassin_ring } },
  },
  ai = function(self, battle, party, enemies)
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

patch.enemy(files.battle.epevent, 199, {
  stats = {
    hp = 7977,
    stats = { [2] = 378, [3] = 134 },  -- will, vigor
    derived = { [1] = 385, [2] = 132 },  -- attack, defense
    drops = { [1] = { item = items.assassin_ring } },
  },
  ai = function(self, battle, party, enemies)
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

patch.enemy(files.battle.epevent, 200, {
  stats = {
    hp = 12033,
    stats = { [2] = 468, [3] = 186 },  -- will, vigor
    derived = { [1] = 476, [2] = 165 },  -- attack, defense
    drops = { [1] = { item = items.assassin_ring } },
  },
})

patch.enemy(files.battle.epevent, 201, {
  stats = {
    hp = 21285,
    stats = { [2] = 648, [3] = 274 },  -- will, vigor
    derived = { [1] = 665, [2] = 209 },  -- attack, defense
    drops = { [1] = { item = items.assassin_ring } },
  },
})

patch.enemy(files.battle.epevent, 202, {
  stats = {
    hp = 40411,
    stats = { [2] = 993, [3] = 366 },  -- will, vigor
    derived = { [1] = 1005, [2] = 413 },  -- attack, defense
    drops = { [1] = { item = items.assassin_ring } },
  },
})

patch.enemy(files.battle.epevent, 208, {
  stats = {
    hp = 6511,
    stats = { [3] = 92 },  -- vigor
    derived = { [1] = 299, [2] = 130 },  -- attack, defense
  },
})

patch.enemy(files.battle.epevent, 209, {
  stats = {
    hp = 8888,
    stats = { [3] = 108 },  -- vigor
    derived = { [1] = 421, [2] = 150 },  -- attack, defense
  },
})

patch.enemy(files.battle.epevent, 210, {
  stats = {
    hp = 12996,
    stats = { [3] = 150 },  -- vigor
    derived = { [1] = 554, [2] = 220 },  -- attack, defense
  },
})

patch.enemy(files.battle.epevent, 211, {
  stats = {
    hp = 24093,
    stats = { [3] = 194 },  -- vigor
    derived = { [1] = 727, [2] = 270 },  -- attack, defense
  },
})

patch.enemy(files.battle.epevent, 212, {
  stats = {
    hp = 52045,
    stats = { [3] = 294 },  -- vigor
    derived = { [1] = 1190, [2] = 563 },  -- attack, defense
  },
})

patch.enemy(files.battle.epevent, 213, {
  stats = {
    hp = 13514,
    stats = { [2] = 248, [3] = 214 },  -- will, vigor
    derived = { [1] = 962 },  -- attack
  },
})

patch.enemy(files.battle.epevent, 214, {
  stats = {
    hp = 14784,
    stats = { [2] = 268, [3] = 232 },  -- will, vigor
    derived = { [1] = 1050 },  -- attack
  },
})

patch.enemy(files.battle.epevent, 215, {
  stats = {
    hp = 16520,
    stats = { [2] = 300, [3] = 254 },  -- will, vigor
    derived = { [1] = 1158 },  -- attack
  },
})

patch.enemy(files.battle.epevent, 216, {
  stats = {
    hp = 16580,
    stats = { [2] = 332, [3] = 280 },  -- will, vigor
    derived = { [1] = 1264 },  -- attack
  },
})

patch.enemy(files.battle.epevent, 217, {
  stats = {
    hp = 19286,
    stats = { [2] = 364, [3] = 364 },  -- will, vigor
    derived = { [1] = 1596 },  -- attack
  },
})

patch.enemy(files.battle.epevent, 218, {
  stats = {
    hp = 12482,
    stats = { [2] = 556, [3] = 194 },  -- will, vigor
    derived = { [1] = 705 },  -- attack
  },
})

patch.enemy(files.battle.epevent, 219, {
  stats = {
    hp = 13474,
    stats = { [2] = 616, [3] = 210 },  -- will, vigor
    derived = { [1] = 775 },  -- attack
  },
})

patch.enemy(files.battle.epevent, 220, {
  stats = {
    hp = 15354,
    stats = { [2] = 716, [3] = 238 },  -- will, vigor
    derived = { [1] = 826 },  -- attack
  },
})

patch.enemy(files.battle.epevent, 221, {
  stats = {
    hp = 17314,
    stats = { [2] = 816, [3] = 264 },  -- will, vigor
    derived = { [1] = 915 },  -- attack
  },
})

patch.enemy(files.battle.epevent, 222, {
  stats = {
    hp = 18628,
    stats = { [2] = 916, [3] = 306 },  -- will, vigor
    derived = { [1] = 1064 },  -- attack
  },
})

patch.enemy(files.battle.epevent, 223, {
  stats = {
    hp = 11486,
    stats = { [2] = 579, [3] = 200 },  -- will, vigor
    derived = { [1] = 501 },  -- attack
  },
})

patch.enemy(files.battle.epevent, 224, {
  stats = {
    hp = 12722,
    stats = { [2] = 675, [3] = 220 },  -- will, vigor
    derived = { [1] = 539 },  -- attack
  },
})

patch.enemy(files.battle.epevent, 225, {
  stats = {
    hp = 14522,
    stats = { [2] = 827, [3] = 258 },  -- will, vigor
    derived = { [1] = 604 },  -- attack
  },
})

patch.enemy(files.battle.epevent, 226, {
  stats = {
    hp = 16500,
    stats = { [2] = 989, [3] = 284 },  -- will, vigor
    derived = { [1] = 669 },  -- attack
  },
})

patch.enemy(files.battle.epevent, 227, {
  stats = {
    hp = 17714,
    stats = { [2] = 1160, [3] = 324 },  -- will, vigor
    derived = { [1] = 737 },  -- attack
  },
})

patch.enemy(files.battle.epevent, 228, {
  stats = {
    hp = 27208,
    stats = { [2] = 700, [3] = 236 },  -- will, vigor
    derived = { [1] = 735, [2] = 426, [3] = 224 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.epevent, 229, {
  stats = {
    hp = 29470,
    stats = { [2] = 750, [3] = 252 },  -- will, vigor
    derived = { [1] = 791, [2] = 454, [3] = 240 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.epevent, 230, {
  stats = {
    hp = 32573,
    stats = { [2] = 830, [3] = 282 },  -- will, vigor
    derived = { [1] = 884, [2] = 512, [3] = 265 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.epevent, 231, {
  stats = {
    hp = 36155,
    stats = { [2] = 910, [3] = 308 },  -- will, vigor
    derived = { [1] = 977, [2] = 561, [3] = 290 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.epevent, 232, {
  stats = {
    hp = 39028,
    stats = { [2] = 990, [3] = 344 },  -- will, vigor
    derived = { [1] = 1071, [2] = 622, [3] = 327 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.epevent, 233, {
  stats = {
    hp = 14091,
    derived = { [1] = 422 },  -- attack
  },
})

patch.enemy(files.battle.epevent, 234, {
  stats = {
    hp = 15393,
    derived = { [1] = 448 },  -- attack
  },
})

patch.enemy(files.battle.epevent, 235, {
  stats = {
    hp = 17136,
    derived = { [1] = 482 },  -- attack
  },
})

patch.enemy(files.battle.epevent, 236, {
  stats = {
    hp = 20118,
    derived = { [1] = 587 },  -- attack
  },
})

patch.enemy(files.battle.epevent, 237, {
  stats = {
    hp = 26966,
    derived = { [1] = 781 },  -- attack
  },
})

patch.enemy(files.battle.epevent, 243, {
  stats = {
    hp = 9680,
    stats = { [2] = 415, [3] = 90 },  -- will, vigor
    derived = { [1] = 521, [2] = 316, [3] = 316 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.epevent, 244, {
  stats = {
    exp = 2784,
    gold = 747,
    hp = 12096,
    statuses = { [1] = 0, [3] = 0, [4] = 0, [5] = 0, [9] = 0 },
    stats = { [2] = 836, [3] = 180, [5] = 368 },  -- will, vigor, quick
    derived = { [1] = 708, [2] = 402, [3] = 507 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.epevent, 245, {
  stats = {
    exp = 2333,
    gold = 578,
    hp = 13944,
    statuses = { [1] = 0, [3] = 0, [4] = 0, [5] = 0, [9] = 0 },
    stats = { [2] = 720, [3] = 250 },  -- will, vigor
    derived = { [1] = 818, [2] = 409, [3] = 421 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.epevent, 246, {
  stats = {
    exp = 2144,
    gold = 495,
    hp = 11144,
    statuses = { [1] = 0, [3] = 0, [4] = 0, [5] = 0, [9] = 0 },
    stats = { [2] = 816, [3] = 304 },  -- will, vigor
    derived = { [1] = 936 },  -- attack
  },
})

patch.enemy(files.battle.epevent, 248, {
  stats = {
    hp = 6021,
    stats = { [2] = 693, [3] = 264 },  -- will, vigor
    derived = { [1] = 919, [2] = 441, [3] = 436 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.epevent, 250, {
  stats = {
    hp = 6006,
    stats = { [2] = 693, [3] = 258 },  -- will, vigor
    derived = { [1] = 850, [2] = 419, [3] = 436 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.epevent, 251, {
  stats = {
    hp = 7578,
    stats = { [2] = 664, [3] = 298 },  -- will, vigor
    derived = { [1] = 667, [2] = 458, [3] = 365 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.epevent, 252, {
  stats = {
    hp = 11256,
    stats = { [2] = 792, [3] = 356 },  -- will, vigor
    derived = { [1] = 802, [2] = 546, [3] = 436 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.battle.epevent, 254, {
  stats = {
    hp = 2780,
    derived = { [1] = 457 },  -- attack
  },
})

patch.enemy(files.field.a017a_ep, 42, {
  stats = {
    hp = 290,
    stats = { [2] = 186, [3] = 128, [5] = 119 },  -- will, vigor, quick
    derived = { [1] = 280, [2] = 294, [3] = 294 },  -- attack, defense, magic defense
    drops = { [1] = { chance = 10, count = 4 }, [2] = { chance = 33, count = 3, item = items.grapor_meat }, [3] = { chance = 50, count = 2, item = items.grapor_meat }, [4] = { chance = 100, count = 1, item = items.grapor_meat } },
  },
})

patch.enemy(files.field.a017a_ep, 99, {
  stats = {
    hp = 6516,
    stats = { [2] = 292, [3] = 242, [5] = 136 },  -- will, vigor, quick
    derived = { [1] = 380, [2] = 262, [3] = 285 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a020b_ep, 71, {
  stats = {
    hp = 1237,
    stats = { [2] = 448, [3] = 168, [5] = 168 },  -- will, vigor, quick
    derived = { [1] = 459, [2] = 308, [3] = 246 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a020b_ep, 99, {
  stats = {
    hp = 6516,
    stats = { [2] = 292, [3] = 242, [5] = 136 },  -- will, vigor, quick
    derived = { [1] = 380, [2] = 262, [3] = 285 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a035b_ep, 60, {
  stats = {
    hp = 2208,
    stats = { [2] = 448, [3] = 168, [5] = 166 },  -- will, vigor, quick
    derived = { [1] = 413, [2] = 308, [3] = 246 },  -- attack, defense, magic defense
    drops = { [1] = { item = items.moonberry }, [2] = { chance = -1, count = -1, item = -1 } },
  },
})

patch.enemy(files.field.a035b_ep, 99, {
  stats = {
    hp = 6516,
    stats = { [2] = 292, [3] = 242, [5] = 136 },  -- will, vigor, quick
    derived = { [1] = 380, [2] = 262, [3] = 285 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a035b_ep, 105, {
  stats = {
    hp = 1635,
    stats = { [2] = 224, [3] = 190, [5] = 164 },  -- will, vigor, quick
    derived = { [1] = 426, [2] = 323, [3] = 308 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a099a_01ep, 3, {
  stats = {
    hp = 110,
    elements = { [1] = 8 },  -- green
    stats = { [5] = 37 },  -- quick
    derived = { [1] = 66, [2] = 90 },  -- attack, defense
  },
})

patch.enemy(files.field.a099a_01ep, 4, {
  stats = {
    exp = 12,
    hp = 635,
    stats = { [5] = 52 },  -- quick
    derived = { [1] = 96 },  -- attack
  },
})

patch.enemy(files.field.a099a_01ep, 15, {
  stats = {
    hp = 85,
    stats = { [5] = 35 },  -- quick
  },
})

patch.enemy(files.field.a099a_01ep, 29, {
  stats = {
    hp = 20,
  },
})

patch.enemy(files.field.a099a_01ep, 99, {
  stats = {
    hp = 6516,
    stats = { [2] = 292, [3] = 242, [5] = 136 },  -- will, vigor, quick
    derived = { [1] = 380, [2] = 262, [3] = 285 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a099a_02ep, 3, {
  stats = {
    hp = 110,
    elements = { [1] = 8 },  -- green
    stats = { [5] = 37 },  -- quick
    derived = { [1] = 66, [2] = 90 },  -- attack, defense
  },
})

patch.enemy(files.field.a099a_02ep, 4, {
  stats = {
    exp = 12,
    hp = 635,
    stats = { [5] = 52 },  -- quick
    derived = { [1] = 96 },  -- attack
  },
})

patch.enemy(files.field.a099a_02ep, 17, {
  stats = {
    hp = 298,
    stats = { [2] = 145, [5] = 66 },  -- will, quick
    derived = { [1] = 143, [2] = 90, [3] = 82 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a099a_02ep, 18, {
  stats = {
    hp = 243,
    stats = { [5] = 56 },  -- quick
    derived = { [1] = 119, [2] = 99, [3] = 108 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a099a_02ep, 19, {
  stats = {
    hp = 292,
    stats = { [5] = 59 },  -- quick
    derived = { [1] = 122, [2] = 125, [3] = 81 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a099a_02ep, 99, {
  stats = {
    hp = 6516,
    stats = { [2] = 292, [3] = 242, [5] = 136 },  -- will, vigor, quick
    derived = { [1] = 380, [2] = 262, [3] = 285 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a099a_03ep, 13, {
  stats = {
    hp = 267,
    stats = { [2] = 94, [3] = 55 },  -- will, vigor
    derived = { [1] = 175 },  -- attack
  },
})

patch.enemy(files.field.a099a_03ep, 19, {
  stats = {
    hp = 292,
    stats = { [5] = 59 },  -- quick
    derived = { [1] = 122, [2] = 125, [3] = 81 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a099a_03ep, 30, {
  stats = {
    hp = 75,
    stats = { [2] = 140, [3] = 100 },  -- will, vigor
    derived = { [1] = 169 },  -- attack
  },
})

patch.enemy(files.field.a099a_03ep, 93, {
  stats = {
    hp = 299,
    stats = { [2] = 92, [3] = 65, [5] = 72 },  -- will, vigor, quick
    derived = { [1] = 169 },  -- attack
  },
})

patch.enemy(files.field.a099a_03ep, 96, {
  stats = {
    hp = 509,
    stats = { [2] = 73, [3] = 59, [5] = 59 },  -- will, vigor, quick
    derived = { [1] = 188 },  -- attack
  },
})

patch.enemy(files.field.a099a_03ep, 99, {
  stats = {
    hp = 6516,
    stats = { [2] = 292, [3] = 242, [5] = 136 },  -- will, vigor, quick
    derived = { [1] = 380, [2] = 262, [3] = 285 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a099a_04ep, 30, {
  stats = {
    hp = 75,
    stats = { [2] = 140, [3] = 100 },  -- will, vigor
    derived = { [1] = 169 },  -- attack
  },
})

patch.enemy(files.field.a099a_04ep, 64, {
  stats = {
    stats = { [5] = 95 },  -- quick
    derived = { [1] = 236 },  -- attack
  },
})

patch.enemy(files.field.a099a_04ep, 99, {
  stats = {
    hp = 6516,
    stats = { [2] = 292, [3] = 242, [5] = 136 },  -- will, vigor, quick
    derived = { [1] = 380, [2] = 262, [3] = 285 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a099a_05ep, 12, {
  stats = {
    hp = 331,
    stats = { [5] = 109 },  -- quick
    derived = { [1] = 216, [2] = 236, [3] = 236 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a099a_05ep, 36, {
  stats = {
    hp = 397,
    stats = { [5] = 101 },  -- quick
    derived = { [1] = 234, [2] = 280, [3] = 280 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a099a_05ep, 41, {
  stats = {
    hp = 96,
    stats = { [5] = 110 },  -- quick
    derived = { [1] = 264, [2] = 268 },  -- attack, defense
  },
})

patch.enemy(files.field.a099a_05ep, 64, {
  stats = {
    stats = { [5] = 95 },  -- quick
    derived = { [1] = 236 },  -- attack
  },
})

patch.enemy(files.field.a099a_05ep, 90, {
  stats = {
    hp = 487,
    stats = { [2] = 252, [5] = 125 },  -- will, quick
    derived = { [1] = 231, [2] = 240, [3] = 240 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a099a_05ep, 99, {
  stats = {
    hp = 6516,
    stats = { [2] = 292, [3] = 242, [5] = 136 },  -- will, vigor, quick
    derived = { [1] = 380, [2] = 262, [3] = 285 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a099a_06ep, 12, {
  stats = {
    hp = 331,
    stats = { [5] = 109 },  -- quick
    derived = { [1] = 216, [2] = 236, [3] = 236 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a099a_06ep, 36, {
  stats = {
    hp = 397,
    stats = { [5] = 101 },  -- quick
    derived = { [1] = 234, [2] = 280, [3] = 280 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a099a_06ep, 40, {
  stats = {
    hp = 1617,
    stats = { [5] = 98 },  -- quick
    derived = { [1] = 289, [2] = 265, [3] = 265 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a099a_06ep, 41, {
  stats = {
    hp = 96,
    stats = { [5] = 110 },  -- quick
    derived = { [1] = 264, [2] = 268 },  -- attack, defense
  },
})

patch.enemy(files.field.a099a_06ep, 92, {
  stats = {
    hp = 235,
    stats = { [2] = 276, [3] = 76, [5] = 106 },  -- will, vigor, quick
    derived = { [1] = 294, [2] = 255, [3] = 255 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a099a_06ep, 99, {
  stats = {
    hp = 6516,
    stats = { [2] = 292, [3] = 242, [5] = 136 },  -- will, vigor, quick
    derived = { [1] = 380, [2] = 262, [3] = 285 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a099a_07ep, 88, {
  stats = {
    hp = 647,
    stats = { [2] = 166, [3] = 138, [5] = 128 },  -- will, vigor, quick
    derived = { [1] = 259, [2] = 300 },  -- attack, defense
  },
})

patch.enemy(files.field.a099a_07ep, 95, {
  stats = {
    hp = 513,
    stats = { [2] = 166, [3] = 138, [5] = 118 },  -- will, vigor, quick
    derived = { [1] = 274, [2] = 248, [3] = 188 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a099a_07ep, 97, {
  stats = {
    hp = 731,
    stats = { [2] = 162, [3] = 122, [5] = 111 },  -- will, vigor, quick
    derived = { [1] = 287, [2] = 223, [3] = 223 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a099a_07ep, 99, {
  stats = {
    hp = 6516,
    stats = { [2] = 292, [3] = 242, [5] = 136 },  -- will, vigor, quick
    derived = { [1] = 380, [2] = 262, [3] = 285 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a099a_07ep, 107, {
  stats = {
    hp = 391,
    stats = { [2] = 200, [3] = 112, [5] = 120 },  -- will, vigor, quick
    derived = { [1] = 251, [2] = 210, [3] = 210 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a099a_07ep, 109, {
  stats = {
    hp = 123,
    stats = { [2] = 278, [3] = 284, [5] = 132 },  -- will, vigor, quick
    derived = { [1] = 299, [2] = 244, [3] = 692 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a099a_08ep, 50, {
  stats = {
    hp = 744,
    stats = { [2] = 186, [3] = 38, [5] = 118 },  -- will, vigor, quick
    derived = { [1] = 228, [2] = 380 },  -- attack, defense
  },
})

patch.enemy(files.field.a099a_08ep, 54, {
  stats = {
    hp = 425,
    stats = { [2] = 208, [3] = 102 },  -- will, vigor
    derived = { [1] = 256 },  -- attack
  },
})

patch.enemy(files.field.a099a_08ep, 86, {
  stats = {
    hp = 209,
    stats = { [2] = 186, [3] = 244 },  -- will, vigor
    derived = { [1] = 234 },  -- attack
  },
})

patch.enemy(files.field.a099a_08ep, 88, {
  stats = {
    hp = 647,
    stats = { [2] = 166, [3] = 138, [5] = 128 },  -- will, vigor, quick
    derived = { [1] = 259, [2] = 300 },  -- attack, defense
  },
})

patch.enemy(files.field.a099a_08ep, 95, {
  stats = {
    hp = 513,
    stats = { [2] = 166, [3] = 138, [5] = 118 },  -- will, vigor, quick
    derived = { [1] = 274, [2] = 248, [3] = 188 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a099a_08ep, 99, {
  stats = {
    hp = 6516,
    stats = { [2] = 292, [3] = 242, [5] = 136 },  -- will, vigor, quick
    derived = { [1] = 380, [2] = 262, [3] = 285 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a099a_09ep, 31, {
  stats = {
    hp = 531,
    stats = { [2] = 300, [3] = 100, [5] = 147 },  -- will, vigor, quick
    derived = { [1] = 324, [2] = 264, [3] = 264 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a099a_09ep, 44, {
  stats = {
    hp = 716,
    stats = { [2] = 372, [3] = 140, [5] = 156 },  -- will, vigor, quick
    derived = { [1] = 341, [2] = 284, [3] = 284 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a099a_09ep, 51, {
  stats = {
    hp = 4143,
    stats = { [2] = 465, [3] = 208, [5] = 150 },  -- will, vigor, quick
    derived = { [1] = 589, [2] = 313, [3] = 285 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a099a_09ep, 54, {
  stats = {
    hp = 425,
    stats = { [2] = 208, [3] = 102 },  -- will, vigor
    derived = { [1] = 256 },  -- attack
  },
})

patch.enemy(files.field.a099a_09ep, 85, {
  stats = {
    hp = 486,
    stats = { [2] = 378, [3] = 30, [5] = 187 },  -- will, vigor, quick
    derived = { [1] = 378, [2] = 317, [3] = 317 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a099a_09ep, 99, {
  stats = {
    hp = 6516,
    stats = { [2] = 292, [3] = 242, [5] = 136 },  -- will, vigor, quick
    derived = { [1] = 380, [2] = 262, [3] = 285 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a099a_10ep, 54, {
  stats = {
    hp = 425,
    stats = { [2] = 208, [3] = 102 },  -- will, vigor
    derived = { [1] = 256 },  -- attack
  },
})

patch.enemy(files.field.a099a_10ep, 58, {
  stats = {
    hp = 164,
    stats = { [2] = 272, [3] = 380, [5] = 188 },  -- will, vigor, quick
    derived = { [1] = 376, [2] = 326, [3] = 1044 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a099a_10ep, 63, {
  stats = {
    hp = 318,
    stats = { [2] = 278, [3] = 352, [5] = 153 },  -- will, vigor, quick
    derived = { [1] = 379, [2] = 317, [3] = 317 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a099a_10ep, 85, {
  stats = {
    hp = 486,
    stats = { [2] = 378, [3] = 30, [5] = 187 },  -- will, vigor, quick
    derived = { [1] = 378, [2] = 317, [3] = 317 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a099a_10ep, 87, {
  stats = {
    hp = 695,
    stats = { [2] = 268, [3] = 104, [5] = 155 },  -- will, vigor, quick
    derived = { [1] = 378, [2] = 190, [3] = 190 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a099a_10ep, 99, {
  stats = {
    hp = 6516,
    stats = { [2] = 292, [3] = 242, [5] = 136 },  -- will, vigor, quick
    derived = { [1] = 380, [2] = 262, [3] = 285 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a099a_11ep, 46, {
  stats = {
    hp = 779,
    stats = { [2] = 398, [5] = 180 },  -- will, quick
    derived = { [1] = 564, [2] = 195, [3] = 195 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a099a_11ep, 68, {
  stats = {
    hp = 846,
    stats = { [2] = 295, [3] = 196 },  -- will, vigor
    derived = { [1] = 564, [2] = 358, [3] = 293 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a099a_11ep, 84, {
  stats = {
    hp = 801,
    stats = { [2] = 395, [3] = 196, [5] = 183 },  -- will, vigor, quick
    derived = { [1] = 564, [2] = 326, [3] = 326 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a099a_11ep, 89, {
  stats = {
    hp = 201,
    stats = { [2] = 370, [3] = 414, [5] = 223 },  -- will, vigor, quick
    derived = { [1] = 576, [2] = 326, [3] = 1042 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a099a_11ep, 99, {
  stats = {
    hp = 6516,
    stats = { [2] = 292, [3] = 242, [5] = 136 },  -- will, vigor, quick
    derived = { [1] = 380, [2] = 262, [3] = 285 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a099a_12ep, 78, {
  stats = {
    hp = 1544,
    stats = { [2] = 685, [3] = 252, [5] = 244 },  -- will, vigor, quick
    derived = { [1] = 630, [2] = 453, [3] = 378 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a099a_12ep, 99, {
  stats = {
    hp = 6516,
    stats = { [2] = 292, [3] = 242, [5] = 136 },  -- will, vigor, quick
    derived = { [1] = 380, [2] = 262, [3] = 285 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a099a_12ep, 110, {
  stats = {
    hp = 1560,
    stats = { [2] = 685, [3] = 228, [5] = 211 },  -- will, vigor, quick
    derived = { [1] = 654, [2] = 453, [3] = 303 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a099a_12ep, 150, {
  stats = {
    hp = 12386,
    stats = { [2] = 685, [3] = 344, [5] = 211 },  -- will, vigor, quick
    derived = { [1] = 774, [2] = 435, [3] = 378 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a099a_13ep, 29, {
  stats = {
    hp = 20,
  },
})

patch.enemy(files.field.a099a_13ep, 30, {
  stats = {
    hp = 75,
    stats = { [2] = 140, [3] = 100 },  -- will, vigor
    derived = { [1] = 169 },  -- attack
  },
})

patch.enemy(files.field.a099a_13ep, 41, {
  stats = {
    hp = 96,
    stats = { [5] = 110 },  -- quick
    derived = { [1] = 264, [2] = 268 },  -- attack, defense
  },
})

patch.enemy(files.field.a099a_13ep, 58, {
  stats = {
    hp = 164,
    stats = { [2] = 272, [3] = 380, [5] = 188 },  -- will, vigor, quick
    derived = { [1] = 376, [2] = 326, [3] = 1044 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a099a_13ep, 89, {
  stats = {
    hp = 201,
    stats = { [2] = 370, [3] = 414, [5] = 223 },  -- will, vigor, quick
    derived = { [1] = 576, [2] = 326, [3] = 1042 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a099a_13ep, 99, {
  stats = {
    hp = 6516,
    stats = { [2] = 292, [3] = 242, [5] = 136 },  -- will, vigor, quick
    derived = { [1] = 380, [2] = 262, [3] = 285 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a099a_13ep, 109, {
  stats = {
    hp = 123,
    stats = { [2] = 278, [3] = 284, [5] = 132 },  -- will, vigor, quick
    derived = { [1] = 299, [2] = 244, [3] = 692 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a099a_ep, 3, {
  stats = {
    hp = 110,
    elements = { [1] = 8 },  -- green
    stats = { [5] = 37 },  -- quick
    derived = { [1] = 66, [2] = 90 },  -- attack, defense
  },
})

patch.enemy(files.field.a099a_ep, 4, {
  stats = {
    exp = 12,
    hp = 635,
    stats = { [5] = 52 },  -- quick
    derived = { [1] = 96 },  -- attack
  },
})

patch.enemy(files.field.a099a_ep, 12, {
  stats = {
    hp = 331,
    stats = { [5] = 109 },  -- quick
    derived = { [1] = 216, [2] = 236, [3] = 236 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a099a_ep, 13, {
  stats = {
    hp = 267,
    stats = { [2] = 94, [3] = 55 },  -- will, vigor
    derived = { [1] = 175 },  -- attack
  },
})

patch.enemy(files.field.a099a_ep, 15, {
  stats = {
    hp = 85,
    stats = { [5] = 35 },  -- quick
  },
})

patch.enemy(files.field.a099a_ep, 17, {
  stats = {
    hp = 298,
    stats = { [2] = 145, [5] = 66 },  -- will, quick
    derived = { [1] = 143, [2] = 90, [3] = 82 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a099a_ep, 18, {
  stats = {
    hp = 243,
    stats = { [5] = 56 },  -- quick
    derived = { [1] = 119, [2] = 99, [3] = 108 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a099a_ep, 19, {
  stats = {
    hp = 292,
    stats = { [5] = 59 },  -- quick
    derived = { [1] = 122, [2] = 125, [3] = 81 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a099a_ep, 29, {
  stats = {
    hp = 20,
  },
})

patch.enemy(files.field.a099a_ep, 30, {
  stats = {
    hp = 75,
    stats = { [2] = 140, [3] = 100 },  -- will, vigor
    derived = { [1] = 169 },  -- attack
  },
})

patch.enemy(files.field.a099a_ep, 31, {
  stats = {
    hp = 531,
    stats = { [2] = 300, [3] = 100, [5] = 147 },  -- will, vigor, quick
    derived = { [1] = 324, [2] = 264, [3] = 264 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a099a_ep, 36, {
  stats = {
    hp = 397,
    stats = { [5] = 101 },  -- quick
    derived = { [1] = 234, [2] = 280, [3] = 280 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a099a_ep, 40, {
  stats = {
    hp = 1617,
    stats = { [5] = 98 },  -- quick
    derived = { [1] = 289, [2] = 265, [3] = 265 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a099a_ep, 41, {
  stats = {
    hp = 96,
    stats = { [5] = 110 },  -- quick
    derived = { [1] = 264, [2] = 268 },  -- attack, defense
  },
})

patch.enemy(files.field.a099a_ep, 44, {
  stats = {
    hp = 716,
    stats = { [2] = 372, [3] = 140, [5] = 156 },  -- will, vigor, quick
    derived = { [1] = 341, [2] = 284, [3] = 284 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a099a_ep, 46, {
  stats = {
    hp = 779,
    stats = { [2] = 398, [5] = 180 },  -- will, quick
    derived = { [1] = 564, [2] = 195, [3] = 195 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a099a_ep, 50, {
  stats = {
    hp = 744,
    stats = { [2] = 186, [3] = 38, [5] = 118 },  -- will, vigor, quick
    derived = { [1] = 228, [2] = 380 },  -- attack, defense
  },
})

patch.enemy(files.field.a099a_ep, 51, {
  stats = {
    hp = 4143,
    stats = { [2] = 465, [3] = 208, [5] = 150 },  -- will, vigor, quick
    derived = { [1] = 589, [2] = 313, [3] = 285 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a099a_ep, 54, {
  stats = {
    hp = 425,
    stats = { [2] = 208, [3] = 102 },  -- will, vigor
    derived = { [1] = 256 },  -- attack
  },
})

patch.enemy(files.field.a099a_ep, 58, {
  stats = {
    hp = 164,
    stats = { [2] = 272, [3] = 380, [5] = 188 },  -- will, vigor, quick
    derived = { [1] = 376, [2] = 326, [3] = 1044 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a099a_ep, 63, {
  stats = {
    hp = 318,
    stats = { [2] = 278, [3] = 352, [5] = 153 },  -- will, vigor, quick
    derived = { [1] = 379, [2] = 317, [3] = 317 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a099a_ep, 64, {
  stats = {
    stats = { [5] = 95 },  -- quick
    derived = { [1] = 236 },  -- attack
  },
})

patch.enemy(files.field.a099a_ep, 68, {
  stats = {
    hp = 846,
    stats = { [2] = 295, [3] = 196 },  -- will, vigor
    derived = { [1] = 564, [2] = 358, [3] = 293 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a099a_ep, 78, {
  stats = {
    hp = 1544,
    stats = { [2] = 685, [3] = 252, [5] = 244 },  -- will, vigor, quick
    derived = { [1] = 630, [2] = 453, [3] = 378 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a099a_ep, 84, {
  stats = {
    hp = 801,
    stats = { [2] = 395, [3] = 196, [5] = 183 },  -- will, vigor, quick
    derived = { [1] = 564, [2] = 326, [3] = 326 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a099a_ep, 85, {
  stats = {
    hp = 486,
    stats = { [2] = 378, [3] = 30, [5] = 187 },  -- will, vigor, quick
    derived = { [1] = 378, [2] = 317, [3] = 317 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a099a_ep, 86, {
  stats = {
    hp = 209,
    stats = { [2] = 186, [3] = 244 },  -- will, vigor
    derived = { [1] = 234 },  -- attack
  },
})

patch.enemy(files.field.a099a_ep, 87, {
  stats = {
    hp = 695,
    stats = { [2] = 268, [3] = 104, [5] = 155 },  -- will, vigor, quick
    derived = { [1] = 378, [2] = 190, [3] = 190 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a099a_ep, 88, {
  stats = {
    hp = 647,
    stats = { [2] = 166, [3] = 138, [5] = 128 },  -- will, vigor, quick
    derived = { [1] = 259, [2] = 300 },  -- attack, defense
  },
})

patch.enemy(files.field.a099a_ep, 89, {
  stats = {
    hp = 201,
    stats = { [2] = 370, [3] = 414, [5] = 223 },  -- will, vigor, quick
    derived = { [1] = 576, [2] = 326, [3] = 1042 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a099a_ep, 90, {
  stats = {
    hp = 487,
    stats = { [2] = 252, [5] = 125 },  -- will, quick
    derived = { [1] = 231, [2] = 240, [3] = 240 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a099a_ep, 92, {
  stats = {
    hp = 235,
    stats = { [2] = 276, [3] = 76, [5] = 106 },  -- will, vigor, quick
    derived = { [1] = 294, [2] = 255, [3] = 255 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a099a_ep, 93, {
  stats = {
    hp = 299,
    stats = { [2] = 92, [3] = 65, [5] = 72 },  -- will, vigor, quick
    derived = { [1] = 169 },  -- attack
  },
})

patch.enemy(files.field.a099a_ep, 95, {
  stats = {
    hp = 513,
    stats = { [2] = 166, [3] = 138, [5] = 118 },  -- will, vigor, quick
    derived = { [1] = 274, [2] = 248, [3] = 188 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a099a_ep, 96, {
  stats = {
    hp = 509,
    stats = { [2] = 73, [3] = 59, [5] = 59 },  -- will, vigor, quick
    derived = { [1] = 188 },  -- attack
  },
})

patch.enemy(files.field.a099a_ep, 97, {
  stats = {
    hp = 731,
    stats = { [2] = 162, [3] = 122, [5] = 111 },  -- will, vigor, quick
    derived = { [1] = 287, [2] = 223, [3] = 223 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a099a_ep, 99, {
  stats = {
    hp = 6516,
    stats = { [2] = 292, [3] = 242, [5] = 136 },  -- will, vigor, quick
    derived = { [1] = 380, [2] = 262, [3] = 285 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a099a_ep, 107, {
  stats = {
    hp = 391,
    stats = { [2] = 200, [3] = 112, [5] = 120 },  -- will, vigor, quick
    derived = { [1] = 251, [2] = 210, [3] = 210 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a099a_ep, 109, {
  stats = {
    hp = 123,
    stats = { [2] = 278, [3] = 284, [5] = 132 },  -- will, vigor, quick
    derived = { [1] = 299, [2] = 244, [3] = 692 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a099a_ep, 110, {
  stats = {
    hp = 1560,
    stats = { [2] = 685, [3] = 228, [5] = 211 },  -- will, vigor, quick
    derived = { [1] = 654, [2] = 453, [3] = 303 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a099a_ep, 150, {
  stats = {
    hp = 12386,
    stats = { [2] = 685, [3] = 344, [5] = 211 },  -- will, vigor, quick
    derived = { [1] = 774, [2] = 435, [3] = 378 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a101b_ep, 0, {
  stats = {
    drops = { [1] = { item = items.sacri_crystal } },
  },
})

patch.enemy(files.field.a101b_ep, 1, {
  stats = {
    hp = 40,
    stats = { [5] = 27 },  -- quick
    derived = { [3] = 50 },  -- magic defense
  },
})

patch.enemy(files.field.a101b_ep, 99, {
  stats = {
    hp = 6516,
    stats = { [2] = 292, [3] = 242, [5] = 136 },  -- will, vigor, quick
    derived = { [1] = 380, [2] = 262, [3] = 285 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a103b_ep, 2, {
  stats = {
    exp = 21,
    hp = 148,
    stats = { [5] = 39 },  -- quick
  },
})

patch.enemy(files.field.a103b_ep, 3, {
  stats = {
    hp = 110,
    elements = { [1] = 8 },  -- green
    stats = { [5] = 37 },  -- quick
    derived = { [1] = 66, [2] = 90 },  -- attack, defense
  },
})

patch.enemy(files.field.a103b_ep, 8, {
  stats = {
    exp = 6,
    hp = 137,
    stats = { [1] = 6, [5] = 41 },  -- power, quick
    derived = { [1] = 82 },  -- attack
  },
})

patch.enemy(files.field.a103b_ep, 29, {
  stats = {
    hp = 20,
  },
})

patch.enemy(files.field.a103b_ep, 99, {
  stats = {
    hp = 6516,
    stats = { [2] = 292, [3] = 242, [5] = 136 },  -- will, vigor, quick
    derived = { [1] = 380, [2] = 262, [3] = 285 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a103c_ep, 3, {
  stats = {
    hp = 110,
    elements = { [1] = 8 },  -- green
    stats = { [5] = 37 },  -- quick
    derived = { [1] = 66, [2] = 90 },  -- attack, defense
  },
})

patch.enemy(files.field.a103c_ep, 4, {
  stats = {
    exp = 12,
    hp = 635,
    stats = { [5] = 52 },  -- quick
    derived = { [1] = 96 },  -- attack
  },
})

patch.enemy(files.field.a103c_ep, 8, {
  stats = {
    exp = 6,
    hp = 137,
    stats = { [1] = 6, [5] = 41 },  -- power, quick
    derived = { [1] = 82 },  -- attack
  },
})

patch.enemy(files.field.a103c_ep, 29, {
  stats = {
    hp = 20,
  },
})

patch.enemy(files.field.a103c_ep, 99, {
  stats = {
    hp = 6516,
    stats = { [2] = 292, [3] = 242, [5] = 136 },  -- will, vigor, quick
    derived = { [1] = 380, [2] = 262, [3] = 285 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a103d_ep, 2, {
  stats = {
    exp = 21,
    hp = 148,
    stats = { [5] = 39 },  -- quick
  },
})

patch.enemy(files.field.a103d_ep, 8, {
  stats = {
    exp = 6,
    hp = 137,
    stats = { [1] = 6, [5] = 41 },  -- power, quick
    derived = { [1] = 82 },  -- attack
  },
})

patch.enemy(files.field.a103d_ep, 29, {
  stats = {
    hp = 20,
  },
})

patch.enemy(files.field.a103d_ep, 99, {
  stats = {
    hp = 6516,
    stats = { [2] = 292, [3] = 242, [5] = 136 },  -- will, vigor, quick
    derived = { [1] = 380, [2] = 262, [3] = 285 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a103e_ep, 3, {
  stats = {
    hp = 110,
    elements = { [1] = 8 },  -- green
    stats = { [5] = 37 },  -- quick
    derived = { [1] = 66, [2] = 90 },  -- attack, defense
  },
})

patch.enemy(files.field.a103e_ep, 8, {
  stats = {
    exp = 6,
    hp = 137,
    stats = { [1] = 6, [5] = 41 },  -- power, quick
    derived = { [1] = 82 },  -- attack
  },
})

patch.enemy(files.field.a103e_ep, 29, {
  stats = {
    hp = 20,
  },
})

patch.enemy(files.field.a103e_ep, 99, {
  stats = {
    hp = 6516,
    stats = { [2] = 292, [3] = 242, [5] = 136 },  -- will, vigor, quick
    derived = { [1] = 380, [2] = 262, [3] = 285 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a106a_ep, 9, {
  stats = {
    hp = 303,
    stats = { [2] = 122, [3] = 58, [5] = 62 },  -- will, vigor, quick
    derived = { [1] = 136, [2] = 101 },  -- attack, defense
  },
})

patch.enemy(files.field.a106a_ep, 10, {
  stats = {
    hp = 420,
    stats = { [2] = 60, [3] = 57, [5] = 46 },  -- will, vigor, quick
    derived = { [1] = 151, [2] = 111 },  -- attack, defense
    drops = { [1] = { item = items.sacres_crystal } },
  },
})

patch.enemy(files.field.a106a_ep, 17, {
  stats = {
    hp = 298,
    stats = { [2] = 145, [5] = 66 },  -- will, quick
    derived = { [1] = 143, [2] = 90, [3] = 82 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a106a_ep, 23, {
  stats = {
    hp = 344,
    stats = { [2] = 152, [3] = 74, [5] = 65 },  -- will, vigor, quick
    derived = { [1] = 148, [2] = 82, [3] = 82 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a106a_ep, 34, {
  stats = {
    hp = 211,
    stats = { [2] = 141, [3] = 49 },  -- will, vigor
    derived = { [1] = 139, [2] = 109, [3] = 109 },  -- attack, defense, magic defense
    drops = { [1] = { chance = 6, item = items.risan_crystal }, [2] = { chance = 2, item = items.ivy_band }, [3] = { chance = 1, count = 1, item = items.moonberry } },
  },
})

patch.enemy(files.field.a106a_ep, 99, {
  stats = {
    hp = 6516,
    stats = { [2] = 292, [3] = 242, [5] = 136 },  -- will, vigor, quick
    derived = { [1] = 380, [2] = 262, [3] = 285 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a106c_ep, 9, {
  stats = {
    hp = 303,
    stats = { [2] = 122, [3] = 58, [5] = 62 },  -- will, vigor, quick
    derived = { [1] = 136, [2] = 101 },  -- attack, defense
  },
})

patch.enemy(files.field.a106c_ep, 10, {
  stats = {
    hp = 420,
    stats = { [2] = 60, [3] = 57, [5] = 46 },  -- will, vigor, quick
    derived = { [1] = 151, [2] = 111 },  -- attack, defense
    drops = { [1] = { item = items.sacres_crystal } },
  },
})

patch.enemy(files.field.a106c_ep, 17, {
  stats = {
    hp = 298,
    stats = { [2] = 145, [5] = 66 },  -- will, quick
    derived = { [1] = 143, [2] = 90, [3] = 82 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a106c_ep, 23, {
  stats = {
    hp = 344,
    stats = { [2] = 152, [3] = 74, [5] = 65 },  -- will, vigor, quick
    derived = { [1] = 148, [2] = 82, [3] = 82 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a106c_ep, 34, {
  stats = {
    hp = 211,
    stats = { [2] = 141, [3] = 49 },  -- will, vigor
    derived = { [1] = 139, [2] = 109, [3] = 109 },  -- attack, defense, magic defense
    drops = { [1] = { chance = 6, item = items.risan_crystal }, [2] = { chance = 2, item = items.ivy_band }, [3] = { chance = 1, count = 1, item = items.moonberry } },
  },
})

patch.enemy(files.field.a106c_ep, 99, {
  stats = {
    hp = 6516,
    stats = { [2] = 292, [3] = 242, [5] = 136 },  -- will, vigor, quick
    derived = { [1] = 380, [2] = 262, [3] = 285 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a109b_ep, 24, {
  stats = {
    hp = 311,
    stats = { [2] = 157, [3] = 77, [5] = 79 },  -- will, vigor, quick
    derived = { [1] = 208, [2] = 182, [3] = 182 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a109b_ep, 27, {
  stats = {
    hp = 222,
    stats = { [2] = 170, [3] = 64, [5] = 83 },  -- will, vigor, quick
    derived = { [1] = 180, [2] = 143, [3] = 143 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a109b_ep, 28, {
  stats = {
    hp = 603,
    stats = { [2] = 156, [3] = 58, [5] = 62 },  -- will, vigor, quick
    derived = { [1] = 173, [2] = 157, [3] = 94 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a109b_ep, 30, {
  stats = {
    hp = 75,
    stats = { [2] = 140, [3] = 100 },  -- will, vigor
    derived = { [1] = 169 },  -- attack
  },
})

patch.enemy(files.field.a109b_ep, 93, {
  stats = {
    hp = 299,
    stats = { [2] = 92, [3] = 65, [5] = 72 },  -- will, vigor, quick
    derived = { [1] = 169 },  -- attack
  },
})

patch.enemy(files.field.a109c_ep, 24, {
  stats = {
    hp = 311,
    stats = { [2] = 157, [3] = 77, [5] = 79 },  -- will, vigor, quick
    derived = { [1] = 208, [2] = 182, [3] = 182 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a109c_ep, 27, {
  stats = {
    hp = 222,
    stats = { [2] = 170, [3] = 64, [5] = 83 },  -- will, vigor, quick
    derived = { [1] = 180, [2] = 143, [3] = 143 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a109c_ep, 28, {
  stats = {
    hp = 603,
    stats = { [2] = 156, [3] = 58, [5] = 62 },  -- will, vigor, quick
    derived = { [1] = 173, [2] = 157, [3] = 94 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a109c_ep, 30, {
  stats = {
    hp = 75,
    stats = { [2] = 140, [3] = 100 },  -- will, vigor
    derived = { [1] = 169 },  -- attack
  },
})

patch.enemy(files.field.a109c_ep, 93, {
  stats = {
    hp = 299,
    stats = { [2] = 92, [3] = 65, [5] = 72 },  -- will, vigor, quick
    derived = { [1] = 169 },  -- attack
  },
})

patch.enemy(files.field.a109d_ep, 24, {
  stats = {
    hp = 311,
    stats = { [2] = 157, [3] = 77, [5] = 79 },  -- will, vigor, quick
    derived = { [1] = 208, [2] = 182, [3] = 182 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a109d_ep, 25, {
  stats = {
    hp = 252,
    stats = { [2] = 174, [3] = 68, [5] = 63 },  -- will, vigor, quick
    derived = { [1] = 186, [2] = 154, [3] = 154 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a109d_ep, 30, {
  stats = {
    hp = 75,
    stats = { [2] = 140, [3] = 100 },  -- will, vigor
    derived = { [1] = 169 },  -- attack
  },
})

patch.enemy(files.field.a109d_ep, 99, {
  stats = {
    hp = 6516,
    stats = { [2] = 292, [3] = 242, [5] = 136 },  -- will, vigor, quick
    derived = { [1] = 380, [2] = 262, [3] = 285 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a111b_ep, 33, {
  stats = {
    hp = 1917,
    stats = { [2] = 254, [3] = 89, [5] = 99 },  -- will, vigor, quick
    derived = { [1] = 292, [2] = 249, [3] = 249 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a111b_ep, 41, {
  stats = {
    hp = 96,
    stats = { [5] = 110 },  -- quick
    derived = { [1] = 264, [2] = 268 },  -- attack, defense
  },
})

patch.enemy(files.field.a111b_ep, 47, {
  stats = {
    hp = 228,
    stats = { [2] = 258, [3] = 88, [5] = 88 },  -- will, vigor, quick
    derived = { [1] = 236, [2] = 236, [3] = 236 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a111b_ep, 48, {
  stats = {
    hp = 453,
    stats = { [2] = 240, [3] = 91, [5] = 103 },  -- will, vigor, quick
    derived = { [1] = 194, [2] = 241, [3] = 188 },  -- attack, defense, magic defense
    drops = { [1] = { chance = 2, item = items.sacres_crystal } },
  },
})

patch.enemy(files.field.a111b_ep, 73, {
  stats = {
    hp = 695,
    stats = { [2] = 248, [3] = 85, [5] = 110 },  -- will, vigor, quick
    derived = { [1] = 236, [2] = 197, [3] = 197 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a111b_ep, 90, {
  stats = {
    hp = 487,
    stats = { [2] = 252, [5] = 125 },  -- will, quick
    derived = { [1] = 231, [2] = 240, [3] = 240 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a111b_ep, 99, {
  stats = {
    hp = 6516,
    stats = { [2] = 292, [3] = 242, [5] = 136 },  -- will, vigor, quick
    derived = { [1] = 380, [2] = 262, [3] = 285 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a111c_ep, 33, {
  stats = {
    hp = 1917,
    stats = { [2] = 254, [3] = 89, [5] = 99 },  -- will, vigor, quick
    derived = { [1] = 292, [2] = 249, [3] = 249 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a111c_ep, 41, {
  stats = {
    hp = 96,
    stats = { [5] = 110 },  -- quick
    derived = { [1] = 264, [2] = 268 },  -- attack, defense
  },
})

patch.enemy(files.field.a111c_ep, 47, {
  stats = {
    hp = 228,
    stats = { [2] = 258, [3] = 88, [5] = 88 },  -- will, vigor, quick
    derived = { [1] = 236, [2] = 236, [3] = 236 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a111c_ep, 48, {
  stats = {
    hp = 453,
    stats = { [2] = 240, [3] = 91, [5] = 103 },  -- will, vigor, quick
    derived = { [1] = 194, [2] = 241, [3] = 188 },  -- attack, defense, magic defense
    drops = { [1] = { chance = 2, item = items.sacres_crystal } },
  },
})

patch.enemy(files.field.a111c_ep, 73, {
  stats = {
    hp = 695,
    stats = { [2] = 248, [3] = 85, [5] = 110 },  -- will, vigor, quick
    derived = { [1] = 236, [2] = 197, [3] = 197 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a111c_ep, 90, {
  stats = {
    hp = 487,
    stats = { [2] = 252, [5] = 125 },  -- will, quick
    derived = { [1] = 231, [2] = 240, [3] = 240 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a111c_ep, 99, {
  stats = {
    hp = 6516,
    stats = { [2] = 292, [3] = 242, [5] = 136 },  -- will, vigor, quick
    derived = { [1] = 380, [2] = 262, [3] = 285 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a111d_ep, 33, {
  stats = {
    hp = 1917,
    stats = { [2] = 254, [3] = 89, [5] = 99 },  -- will, vigor, quick
    derived = { [1] = 292, [2] = 249, [3] = 249 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a111d_ep, 41, {
  stats = {
    hp = 96,
    stats = { [5] = 110 },  -- quick
    derived = { [1] = 264, [2] = 268 },  -- attack, defense
  },
})

patch.enemy(files.field.a111d_ep, 47, {
  stats = {
    hp = 228,
    stats = { [2] = 258, [3] = 88, [5] = 88 },  -- will, vigor, quick
    derived = { [1] = 236, [2] = 236, [3] = 236 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a111d_ep, 48, {
  stats = {
    hp = 453,
    stats = { [2] = 240, [3] = 91, [5] = 103 },  -- will, vigor, quick
    derived = { [1] = 194, [2] = 241, [3] = 188 },  -- attack, defense, magic defense
    drops = { [1] = { chance = 2, item = items.sacres_crystal } },
  },
})

patch.enemy(files.field.a111d_ep, 73, {
  stats = {
    hp = 695,
    stats = { [2] = 248, [3] = 85, [5] = 110 },  -- will, vigor, quick
    derived = { [1] = 236, [2] = 197, [3] = 197 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a111d_ep, 90, {
  stats = {
    hp = 487,
    stats = { [2] = 252, [5] = 125 },  -- will, quick
    derived = { [1] = 231, [2] = 240, [3] = 240 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a111d_ep, 99, {
  stats = {
    hp = 6516,
    stats = { [2] = 292, [3] = 242, [5] = 136 },  -- will, vigor, quick
    derived = { [1] = 380, [2] = 262, [3] = 285 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a112b_ep, 22, {
  stats = {
    hp = 521,
    stats = { [2] = 297, [3] = 128, [5] = 123 },  -- will, vigor, quick
    derived = { [1] = 267, [2] = 232, [3] = 232 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a112b_ep, 35, {
  stats = {
    hp = 437,
    stats = { [2] = 277, [3] = 128, [5] = 106 },  -- will, vigor, quick
    derived = { [1] = 249, [2] = 232, [3] = 232 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a112b_ep, 38, {
  stats = {
    hp = 2933,
    stats = { [2] = 276, [3] = 192, [5] = 80 },  -- will, vigor, quick
    derived = { [1] = 303, [2] = 232, [3] = 232 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a112b_ep, 39, {
  stats = {
    hp = 285,
    stats = { [2] = 276, [3] = 152, [5] = 115 },  -- will, vigor, quick
    derived = { [1] = 276, [2] = 280, [3] = 280 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a112b_ep, 92, {
  stats = {
    hp = 235,
    stats = { [2] = 276, [3] = 76, [5] = 106 },  -- will, vigor, quick
    derived = { [1] = 294, [2] = 255, [3] = 255 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a112b_ep, 94, {
  stats = {
    hp = 165,
    stats = { [2] = 276, [3] = 128, [5] = 149 },  -- will, vigor, quick
    derived = { [1] = 250, [2] = 232, [3] = 232 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a112b_ep, 99, {
  stats = {
    hp = 6516,
    stats = { [2] = 292, [3] = 242, [5] = 136 },  -- will, vigor, quick
    derived = { [1] = 380, [2] = 262, [3] = 285 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a114a_ep, 42, {
  stats = {
    hp = 290,
    stats = { [2] = 186, [3] = 128, [5] = 119 },  -- will, vigor, quick
    derived = { [1] = 280, [2] = 294, [3] = 294 },  -- attack, defense, magic defense
    drops = { [1] = { chance = 10, count = 4 }, [2] = { chance = 33, count = 3, item = items.grapor_meat }, [3] = { chance = 50, count = 2, item = items.grapor_meat }, [4] = { chance = 100, count = 1, item = items.grapor_meat } },
  },
})

patch.enemy(files.field.a114a_ep, 99, {
  stats = {
    hp = 6516,
    stats = { [2] = 292, [3] = 242, [5] = 136 },  -- will, vigor, quick
    derived = { [1] = 380, [2] = 262, [3] = 285 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a115b_ep, 11, {
  stats = {
    hp = 517,
    stats = { [2] = 222, [3] = 128, [5] = 108 },  -- will, vigor, quick
    derived = { [1] = 251, [2] = 224 },  -- attack, defense
  },
})

patch.enemy(files.field.a115b_ep, 20, {
  stats = {
    hp = 287,
    stats = { [2] = 186, [3] = 114, [5] = 112 },  -- will, vigor, quick
    derived = { [1] = 236, [2] = 224 },  -- attack, defense
  },
})

patch.enemy(files.field.a115b_ep, 21, {
  stats = {
    hp = 317,
    stats = { [2] = 215, [3] = 144 },  -- will, vigor
    derived = { [1] = 251, [2] = 246 },  -- attack, defense
  },
})

patch.enemy(files.field.a115b_ep, 26, {
  stats = {
    hp = 220,
    stats = { [2] = 186, [3] = 128, [5] = 136 },  -- will, vigor, quick
    derived = { [1] = 221, [2] = 224 },  -- attack, defense
  },
})

patch.enemy(files.field.a115b_ep, 50, {
  stats = {
    hp = 744,
    stats = { [2] = 186, [3] = 38, [5] = 118 },  -- will, vigor, quick
    derived = { [1] = 228, [2] = 380 },  -- attack, defense
  },
})

patch.enemy(files.field.a115b_ep, 99, {
  stats = {
    hp = 6516,
    stats = { [2] = 292, [3] = 242, [5] = 136 },  -- will, vigor, quick
    derived = { [1] = 380, [2] = 262, [3] = 285 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a116a_ep, 75, {
  stats = {
    hp = 1167,
    stats = { [2] = 291, [3] = 158, [5] = 153 },  -- will, vigor, quick
    derived = { [1] = 292, [2] = 303, [3] = 235 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a116a_ep, 99, {
  stats = {
    hp = 6516,
    stats = { [2] = 292, [3] = 242, [5] = 136 },  -- will, vigor, quick
    derived = { [1] = 380, [2] = 262, [3] = 285 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a116a_ep, 102, {
  stats = {
    hp = 1348,
    stats = { [2] = 300, [3] = 152, [5] = 132 },  -- will, vigor, quick
    derived = { [1] = 302, [2] = 265, [3] = 254 },  -- attack, defense, magic defense
    drops = { [1] = { item = items.moonberry }, [2] = { chance = -1, count = -1, item = -1 } },
  },
})

patch.enemy(files.field.a116a_ep, 103, {
  stats = {
    hp = 876,
    stats = { [2] = 423, [3] = 166, [5] = 129 },  -- will, vigor, quick
    derived = { [1] = 285, [2] = 212, [3] = 349 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a116a_ep, 104, {
  stats = {
    hp = 678,
    stats = { [2] = 289, [3] = 152, [5] = 125 },  -- will, vigor, quick
    derived = { [1] = 296, [2] = 265, [3] = 254 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a116c_ep, 75, {
  stats = {
    hp = 1167,
    stats = { [2] = 291, [3] = 158, [5] = 153 },  -- will, vigor, quick
    derived = { [1] = 292, [2] = 303, [3] = 235 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a116c_ep, 99, {
  stats = {
    hp = 6516,
    stats = { [2] = 292, [3] = 242, [5] = 136 },  -- will, vigor, quick
    derived = { [1] = 380, [2] = 262, [3] = 285 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a116c_ep, 102, {
  stats = {
    hp = 1348,
    stats = { [2] = 300, [3] = 152, [5] = 132 },  -- will, vigor, quick
    derived = { [1] = 302, [2] = 265, [3] = 254 },  -- attack, defense, magic defense
    drops = { [1] = { item = items.moonberry }, [2] = { chance = -1, count = -1, item = -1 } },
  },
})

patch.enemy(files.field.a116c_ep, 103, {
  stats = {
    hp = 876,
    stats = { [2] = 423, [3] = 166, [5] = 129 },  -- will, vigor, quick
    derived = { [1] = 285, [2] = 212, [3] = 349 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a116c_ep, 104, {
  stats = {
    hp = 678,
    stats = { [2] = 289, [3] = 152, [5] = 125 },  -- will, vigor, quick
    derived = { [1] = 296, [2] = 265, [3] = 254 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a116d_ep, 75, {
  stats = {
    hp = 1167,
    stats = { [2] = 291, [3] = 158, [5] = 153 },  -- will, vigor, quick
    derived = { [1] = 292, [2] = 303, [3] = 235 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a116d_ep, 99, {
  stats = {
    hp = 6516,
    stats = { [2] = 292, [3] = 242, [5] = 136 },  -- will, vigor, quick
    derived = { [1] = 380, [2] = 262, [3] = 285 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a116d_ep, 102, {
  stats = {
    hp = 1348,
    stats = { [2] = 300, [3] = 152, [5] = 132 },  -- will, vigor, quick
    derived = { [1] = 302, [2] = 265, [3] = 254 },  -- attack, defense, magic defense
    drops = { [1] = { item = items.moonberry }, [2] = { chance = -1, count = -1, item = -1 } },
  },
})

patch.enemy(files.field.a116d_ep, 103, {
  stats = {
    hp = 876,
    stats = { [2] = 423, [3] = 166, [5] = 129 },  -- will, vigor, quick
    derived = { [1] = 285, [2] = 212, [3] = 349 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a116d_ep, 104, {
  stats = {
    hp = 678,
    stats = { [2] = 289, [3] = 152, [5] = 125 },  -- will, vigor, quick
    derived = { [1] = 296, [2] = 265, [3] = 254 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a116e_ep, 75, {
  stats = {
    hp = 1167,
    stats = { [2] = 291, [3] = 158, [5] = 153 },  -- will, vigor, quick
    derived = { [1] = 292, [2] = 303, [3] = 235 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a116e_ep, 99, {
  stats = {
    hp = 6516,
    stats = { [2] = 292, [3] = 242, [5] = 136 },  -- will, vigor, quick
    derived = { [1] = 380, [2] = 262, [3] = 285 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a116e_ep, 102, {
  stats = {
    hp = 1348,
    stats = { [2] = 300, [3] = 152, [5] = 132 },  -- will, vigor, quick
    derived = { [1] = 302, [2] = 265, [3] = 254 },  -- attack, defense, magic defense
    drops = { [1] = { item = items.moonberry }, [2] = { chance = -1, count = -1, item = -1 } },
  },
})

patch.enemy(files.field.a116e_ep, 103, {
  stats = {
    hp = 876,
    stats = { [2] = 423, [3] = 166, [5] = 129 },  -- will, vigor, quick
    derived = { [1] = 285, [2] = 212, [3] = 349 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a116e_ep, 104, {
  stats = {
    hp = 678,
    stats = { [2] = 289, [3] = 152, [5] = 125 },  -- will, vigor, quick
    derived = { [1] = 296, [2] = 265, [3] = 254 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a116g_ep, 75, {
  stats = {
    hp = 1167,
    stats = { [2] = 291, [3] = 158, [5] = 153 },  -- will, vigor, quick
    derived = { [1] = 292, [2] = 303, [3] = 235 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a116g_ep, 99, {
  stats = {
    hp = 6516,
    stats = { [2] = 292, [3] = 242, [5] = 136 },  -- will, vigor, quick
    derived = { [1] = 380, [2] = 262, [3] = 285 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a116g_ep, 102, {
  stats = {
    hp = 1348,
    stats = { [2] = 300, [3] = 152, [5] = 132 },  -- will, vigor, quick
    derived = { [1] = 302, [2] = 265, [3] = 254 },  -- attack, defense, magic defense
    drops = { [1] = { item = items.moonberry }, [2] = { chance = -1, count = -1, item = -1 } },
  },
})

patch.enemy(files.field.a116g_ep, 103, {
  stats = {
    hp = 876,
    stats = { [2] = 423, [3] = 166, [5] = 129 },  -- will, vigor, quick
    derived = { [1] = 285, [2] = 212, [3] = 349 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a116g_ep, 104, {
  stats = {
    hp = 678,
    stats = { [2] = 289, [3] = 152, [5] = 125 },  -- will, vigor, quick
    derived = { [1] = 296, [2] = 265, [3] = 254 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a116h_ep, 75, {
  stats = {
    hp = 1167,
    stats = { [2] = 291, [3] = 158, [5] = 153 },  -- will, vigor, quick
    derived = { [1] = 292, [2] = 303, [3] = 235 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a116h_ep, 99, {
  stats = {
    hp = 6516,
    stats = { [2] = 292, [3] = 242, [5] = 136 },  -- will, vigor, quick
    derived = { [1] = 380, [2] = 262, [3] = 285 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a116h_ep, 102, {
  stats = {
    hp = 1348,
    stats = { [2] = 300, [3] = 152, [5] = 132 },  -- will, vigor, quick
    derived = { [1] = 302, [2] = 265, [3] = 254 },  -- attack, defense, magic defense
    drops = { [1] = { item = items.moonberry }, [2] = { chance = -1, count = -1, item = -1 } },
  },
})

patch.enemy(files.field.a116h_ep, 103, {
  stats = {
    hp = 876,
    stats = { [2] = 423, [3] = 166, [5] = 129 },  -- will, vigor, quick
    derived = { [1] = 285, [2] = 212, [3] = 349 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a116h_ep, 104, {
  stats = {
    hp = 678,
    stats = { [2] = 289, [3] = 152, [5] = 125 },  -- will, vigor, quick
    derived = { [1] = 296, [2] = 265, [3] = 254 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a121b_ep, 37, {
  stats = {
    hp = 444,
    stats = { [2] = 306, [3] = 126, [5] = 188 },  -- will, vigor, quick
    derived = { [1] = 389, [2] = 285, [3] = 285 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a121b_ep, 43, {
  stats = {
    hp = 626,
    stats = { [2] = 324, [3] = 162, [5] = 161 },  -- will, vigor, quick
    derived = { [1] = 381, [2] = 305, [3] = 305 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a121b_ep, 55, {
  stats = {
    hp = 4166,
    stats = { [2] = 411, [3] = 184, [5] = 160 },  -- will, vigor, quick
    derived = { [1] = 476, [2] = 347, [3] = 347 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a121b_ep, 57, {
  stats = {
    hp = 454,
    stats = { [2] = 274, [3] = 180, [5] = 157 },  -- will, vigor, quick
    derived = { [1] = 402, [2] = 326, [3] = 326 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a121b_ep, 58, {
  stats = {
    hp = 164,
    stats = { [2] = 272, [3] = 380, [5] = 188 },  -- will, vigor, quick
    derived = { [1] = 376, [2] = 326, [3] = 1044 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a121b_ep, 99, {
  stats = {
    hp = 6516,
    stats = { [2] = 292, [3] = 242, [5] = 136 },  -- will, vigor, quick
    derived = { [1] = 380, [2] = 262, [3] = 285 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a121c_ep, 37, {
  stats = {
    hp = 444,
    stats = { [2] = 306, [3] = 126, [5] = 188 },  -- will, vigor, quick
    derived = { [1] = 389, [2] = 285, [3] = 285 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a121c_ep, 43, {
  stats = {
    hp = 626,
    stats = { [2] = 324, [3] = 162, [5] = 161 },  -- will, vigor, quick
    derived = { [1] = 381, [2] = 305, [3] = 305 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a121c_ep, 55, {
  stats = {
    hp = 4166,
    stats = { [2] = 411, [3] = 184, [5] = 160 },  -- will, vigor, quick
    derived = { [1] = 476, [2] = 347, [3] = 347 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a121c_ep, 57, {
  stats = {
    hp = 454,
    stats = { [2] = 274, [3] = 180, [5] = 157 },  -- will, vigor, quick
    derived = { [1] = 402, [2] = 326, [3] = 326 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a121c_ep, 58, {
  stats = {
    hp = 164,
    stats = { [2] = 272, [3] = 380, [5] = 188 },  -- will, vigor, quick
    derived = { [1] = 376, [2] = 326, [3] = 1044 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a121c_ep, 99, {
  stats = {
    hp = 6516,
    stats = { [2] = 292, [3] = 242, [5] = 136 },  -- will, vigor, quick
    derived = { [1] = 380, [2] = 262, [3] = 285 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a122a_ep, 16, {
  stats = {
    hp = 297,
    stats = { [2] = 264, [3] = 152, [5] = 153 },  -- will, vigor, quick
    derived = { [1] = 384, [2] = 224, [3] = 282 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a122a_ep, 31, {
  stats = {
    hp = 531,
    stats = { [2] = 300, [3] = 100, [5] = 147 },  -- will, vigor, quick
    derived = { [1] = 324, [2] = 264, [3] = 264 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a122a_ep, 45, {
  stats = {
    hp = 518,
    stats = { [2] = 264, [3] = 152, [5] = 153 },  -- will, vigor, quick
    derived = { [1] = 374, [2] = 224, [3] = 282 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a122a_ep, 49, {
  stats = {
    hp = 432,
    stats = { [2] = 256, [3] = 136, [5] = 152 },  -- will, vigor, quick
    derived = { [1] = 374, [2] = 224, [3] = 224 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a122a_ep, 54, {
  stats = {
    hp = 425,
    stats = { [2] = 208, [3] = 102 },  -- will, vigor
    derived = { [1] = 256 },  -- attack
  },
})

patch.enemy(files.field.a122a_ep, 61, {
  stats = {
    hp = 450,
    stats = { [2] = 256, [3] = 170, [5] = 143 },  -- will, vigor, quick
    derived = { [1] = 384, [2] = 282, [3] = 282 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a122a_ep, 85, {
  stats = {
    hp = 486,
    stats = { [2] = 378, [3] = 30, [5] = 187 },  -- will, vigor, quick
    derived = { [1] = 378, [2] = 317, [3] = 317 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a122a_ep, 99, {
  stats = {
    hp = 6516,
    stats = { [2] = 292, [3] = 242, [5] = 136 },  -- will, vigor, quick
    derived = { [1] = 380, [2] = 262, [3] = 285 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a123b_ep, 66, {
  stats = {
    hp = 2283,
    stats = { [2] = 395, [3] = 176, [5] = 177 },  -- will, vigor, quick
    derived = { [1] = 606, [2] = 293, [3] = 293 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a123b_ep, 68, {
  stats = {
    hp = 846,
    stats = { [2] = 295, [3] = 196 },  -- will, vigor
    derived = { [1] = 564, [2] = 358, [3] = 293 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a123b_ep, 74, {
  stats = {
    hp = 5690,
    stats = { [2] = 1135, [3] = 236, [5] = 181 },  -- will, vigor, quick
    derived = { [1] = 675, [2] = 391, [3] = 391 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a123b_ep, 81, {
  stats = {
    hp = 7500,
    stats = { [2] = 295, [3] = 296, [5] = 177 },  -- will, vigor, quick
    derived = { [1] = 675, [2] = 326, [3] = 326 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a123b_ep, 84, {
  stats = {
    hp = 801,
    stats = { [2] = 395, [3] = 196, [5] = 183 },  -- will, vigor, quick
    derived = { [1] = 564, [2] = 326, [3] = 326 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a123b_ep, 89, {
  stats = {
    hp = 201,
    stats = { [2] = 370, [3] = 414, [5] = 223 },  -- will, vigor, quick
    derived = { [1] = 576, [2] = 326, [3] = 1042 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a123b_ep, 99, {
  stats = {
    hp = 6516,
    stats = { [2] = 292, [3] = 242, [5] = 136 },  -- will, vigor, quick
    derived = { [1] = 380, [2] = 262, [3] = 285 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a123d_ep, 66, {
  stats = {
    hp = 2283,
    stats = { [2] = 395, [3] = 176, [5] = 177 },  -- will, vigor, quick
    derived = { [1] = 606, [2] = 293, [3] = 293 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a123d_ep, 68, {
  stats = {
    hp = 846,
    stats = { [2] = 295, [3] = 196 },  -- will, vigor
    derived = { [1] = 564, [2] = 358, [3] = 293 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a123d_ep, 74, {
  stats = {
    hp = 5690,
    stats = { [2] = 1135, [3] = 236, [5] = 181 },  -- will, vigor, quick
    derived = { [1] = 675, [2] = 391, [3] = 391 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a123d_ep, 81, {
  stats = {
    hp = 7500,
    stats = { [2] = 295, [3] = 296, [5] = 177 },  -- will, vigor, quick
    derived = { [1] = 675, [2] = 326, [3] = 326 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a123d_ep, 84, {
  stats = {
    hp = 801,
    stats = { [2] = 395, [3] = 196, [5] = 183 },  -- will, vigor, quick
    derived = { [1] = 564, [2] = 326, [3] = 326 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a123d_ep, 89, {
  stats = {
    hp = 201,
    stats = { [2] = 370, [3] = 414, [5] = 223 },  -- will, vigor, quick
    derived = { [1] = 576, [2] = 326, [3] = 1042 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a123d_ep, 99, {
  stats = {
    hp = 6516,
    stats = { [2] = 292, [3] = 242, [5] = 136 },  -- will, vigor, quick
    derived = { [1] = 380, [2] = 262, [3] = 285 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a125a_ep, 52, {
  stats = {
    hp = 868,
    stats = { [2] = 456, [3] = 140, [5] = 190 },  -- will, vigor, quick
    derived = { [1] = 592, [2] = 276, [3] = 276 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a125a_ep, 53, {
  stats = {
    hp = 974,
    stats = { [2] = 456, [3] = 140, [5] = 190 },  -- will, vigor, quick
    derived = { [1] = 624, [2] = 276, [3] = 276 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a125a_ep, 65, {
  stats = {
    hp = 2284,
    stats = { [2] = 456, [3] = 888, [5] = 185 },  -- will, vigor, quick
    derived = { [1] = 673, [2] = 367, [3] = 367 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a125a_ep, 67, {
  stats = {
    hp = 4914,
    stats = { [2] = 484, [3] = 182, [5] = 197 },  -- will, vigor, quick
    derived = { [1] = 738, [2] = 300, [3] = 300 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a125a_ep, 82, {
  stats = {
    hp = 6931,
    stats = { [2] = 492, [3] = 308, [5] = 207 },  -- will, vigor, quick
    derived = { [1] = 825, [2] = 339, [3] = 339 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a125a_ep, 98, {
  stats = {
    hp = 836,
    stats = { [2] = 456, [3] = 162, [5] = 212 },  -- will, vigor, quick
    derived = { [1] = 556, [2] = 292, [3] = 292 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a125a_ep, 99, {
  stats = {
    hp = 6516,
    stats = { [2] = 292, [3] = 242, [5] = 136 },  -- will, vigor, quick
    derived = { [1] = 380, [2] = 262, [3] = 285 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a126b_ep, 69, {
  stats = {
    hp = 1776,
    stats = { [2] = 496, [3] = 234, [5] = 196 },  -- will, vigor, quick
    derived = { [1] = 632, [2] = 429, [3] = 343 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a126b_ep, 70, {
  stats = {
    hp = 9763,
    stats = { [2] = 496, [3] = 234, [5] = 196 },  -- will, vigor, quick
    derived = { [1] = 936, [2] = 429, [3] = 343 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a126b_ep, 91, {
  stats = {
    hp = 1502,
    stats = { [2] = 496, [3] = 218, [5] = 202 },  -- will, vigor, quick
    derived = { [1] = 655, [2] = 411, [3] = 308 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a126b_ep, 99, {
  stats = {
    hp = 6516,
    stats = { [2] = 292, [3] = 242, [5] = 136 },  -- will, vigor, quick
    derived = { [1] = 380, [2] = 262, [3] = 285 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a126b_ep, 106, {
  stats = {
    hp = 1238,
    stats = { [2] = 496, [3] = 212, [5] = 203 },  -- will, vigor, quick
    derived = { [1] = 610, [2] = 360, [3] = 343 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a126d_ep, 69, {
  stats = {
    hp = 1776,
    stats = { [2] = 496, [3] = 234, [5] = 196 },  -- will, vigor, quick
    derived = { [1] = 632, [2] = 429, [3] = 343 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a126d_ep, 70, {
  stats = {
    hp = 9763,
    stats = { [2] = 496, [3] = 234, [5] = 196 },  -- will, vigor, quick
    derived = { [1] = 936, [2] = 429, [3] = 343 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a126d_ep, 91, {
  stats = {
    hp = 1502,
    stats = { [2] = 496, [3] = 218, [5] = 202 },  -- will, vigor, quick
    derived = { [1] = 655, [2] = 411, [3] = 308 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a126d_ep, 99, {
  stats = {
    hp = 6516,
    stats = { [2] = 292, [3] = 242, [5] = 136 },  -- will, vigor, quick
    derived = { [1] = 380, [2] = 262, [3] = 285 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a126d_ep, 106, {
  stats = {
    hp = 1238,
    stats = { [2] = 496, [3] = 212, [5] = 203 },  -- will, vigor, quick
    derived = { [1] = 610, [2] = 360, [3] = 343 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a130b_ep, 56, {
  stats = {
    hp = 1456,
    stats = { [2] = 704, [3] = 246, [5] = 199 },  -- will, vigor, quick
    derived = { [1] = 604, [2] = 295, [3] = 517 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a130b_ep, 62, {
  stats = {
    hp = 1244,
    stats = { [2] = 498, [3] = 228, [5] = 201 },  -- will, vigor, quick
    derived = { [1] = 602, [2] = 616, [3] = 588 },  -- attack, defense, magic defense
    drops = { [1] = { item = items.moonberry }, [2] = { chance = -1, count = -1, item = -1 } },
  },
})

patch.enemy(files.field.a130b_ep, 76, {
  stats = {
    hp = 1749,
    stats = { [2] = 402, [3] = 252, [5] = 192 },  -- will, vigor, quick
    derived = { [1] = 662, [2] = 462, [3] = 370 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a130b_ep, 99, {
  stats = {
    hp = 6516,
    stats = { [2] = 292, [3] = 242, [5] = 136 },  -- will, vigor, quick
    derived = { [1] = 380, [2] = 262, [3] = 285 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a130b_ep, 101, {
  stats = {
    hp = 1453,
    stats = { [2] = 531, [3] = 224, [5] = 200 },  -- will, vigor, quick
    derived = { [1] = 639, [2] = 370, [3] = 370 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a130b_ep, 108, {
  stats = {
    hp = 6244,
    stats = { [2] = 606, [3] = 222, [5] = 196 },  -- will, vigor, quick
    derived = { [1] = 684, [2] = 406, [3] = 332 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a130c_ep, 56, {
  stats = {
    hp = 1456,
    stats = { [2] = 704, [3] = 246, [5] = 199 },  -- will, vigor, quick
    derived = { [1] = 604, [2] = 295, [3] = 517 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a130c_ep, 62, {
  stats = {
    hp = 1244,
    stats = { [2] = 498, [3] = 228, [5] = 201 },  -- will, vigor, quick
    derived = { [1] = 602, [2] = 616, [3] = 588 },  -- attack, defense, magic defense
    drops = { [1] = { item = items.moonberry }, [2] = { chance = -1, count = -1, item = -1 } },
  },
})

patch.enemy(files.field.a130c_ep, 76, {
  stats = {
    hp = 1749,
    stats = { [2] = 402, [3] = 252, [5] = 192 },  -- will, vigor, quick
    derived = { [1] = 662, [2] = 462, [3] = 370 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a130c_ep, 99, {
  stats = {
    hp = 6516,
    stats = { [2] = 292, [3] = 242, [5] = 136 },  -- will, vigor, quick
    derived = { [1] = 380, [2] = 262, [3] = 285 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a130c_ep, 101, {
  stats = {
    hp = 1453,
    stats = { [2] = 531, [3] = 224, [5] = 200 },  -- will, vigor, quick
    derived = { [1] = 639, [2] = 370, [3] = 370 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a130c_ep, 108, {
  stats = {
    hp = 6244,
    stats = { [2] = 606, [3] = 222, [5] = 196 },  -- will, vigor, quick
    derived = { [1] = 684, [2] = 406, [3] = 332 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a131c_ep, 77, {
  stats = {
    hp = 16107,
    stats = { [2] = 685, [3] = 240, [5] = 211 },  -- will, vigor, quick
    derived = { [1] = 785, [2] = 378, [3] = 416 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a131c_ep, 80, {
  stats = {
    hp = 12386,
    stats = { [2] = 685, [3] = 228, [5] = 207 },  -- will, vigor, quick
    derived = { [1] = 800, [2] = 378, [3] = 378 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a131c_ep, 83, {
  stats = {
    hp = 11163,
    stats = { [2] = 1024, [3] = 1008, [5] = 207 },  -- will, vigor, quick
    derived = { [1] = 762, [2] = 454, [3] = 454 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a131c_ep, 99, {
  stats = {
    hp = 6516,
    stats = { [2] = 292, [3] = 242, [5] = 136 },  -- will, vigor, quick
    derived = { [1] = 380, [2] = 262, [3] = 285 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a131c_ep, 118, {
  stats = {
    hp = 1560,
    stats = { [2] = 685, [3] = 228, [5] = 211 },  -- will, vigor, quick
    derived = { [1] = 654, [2] = 453, [3] = 303 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a131c_ep, 119, {
  stats = {
    hp = 1544,
    stats = { [2] = 685, [3] = 252, [5] = 244 },  -- will, vigor, quick
    derived = { [1] = 630, [2] = 453, [3] = 378 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a131c_ep, 120, {
  stats = {
    hp = 2052,
    stats = { [2] = 685, [3] = 252, [5] = 211 },  -- will, vigor, quick
    derived = { [1] = 688, [2] = 453, [3] = 378 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a131c_ep, 150, {
  stats = {
    hp = 12386,
    stats = { [2] = 685, [3] = 344, [5] = 211 },  -- will, vigor, quick
    derived = { [1] = 774, [2] = 435, [3] = 378 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a131e_ep, 77, {
  stats = {
    hp = 16107,
    stats = { [2] = 685, [3] = 240, [5] = 211 },  -- will, vigor, quick
    derived = { [1] = 785, [2] = 378, [3] = 416 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a131e_ep, 78, {
  stats = {
    hp = 1544,
    stats = { [2] = 685, [3] = 252, [5] = 244 },  -- will, vigor, quick
    derived = { [1] = 630, [2] = 453, [3] = 378 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a131e_ep, 79, {
  stats = {
    hp = 2052,
    stats = { [2] = 685, [3] = 252, [5] = 211 },  -- will, vigor, quick
    derived = { [1] = 688, [2] = 453, [3] = 378 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a131e_ep, 80, {
  stats = {
    hp = 12386,
    stats = { [2] = 685, [3] = 228, [5] = 207 },  -- will, vigor, quick
    derived = { [1] = 800, [2] = 378, [3] = 378 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a131e_ep, 83, {
  stats = {
    hp = 11163,
    stats = { [2] = 1024, [3] = 1008, [5] = 207 },  -- will, vigor, quick
    derived = { [1] = 762, [2] = 454, [3] = 454 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a131e_ep, 99, {
  stats = {
    hp = 6516,
    stats = { [2] = 292, [3] = 242, [5] = 136 },  -- will, vigor, quick
    derived = { [1] = 380, [2] = 262, [3] = 285 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a131e_ep, 110, {
  stats = {
    hp = 1560,
    stats = { [2] = 685, [3] = 228, [5] = 211 },  -- will, vigor, quick
    derived = { [1] = 654, [2] = 453, [3] = 303 },  -- attack, defense, magic defense
  },
})

patch.enemy(files.field.a131e_ep, 150, {
  stats = {
    hp = 12386,
    stats = { [2] = 685, [3] = 344, [5] = 211 },  -- will, vigor, quick
    derived = { [1] = 774, [2] = 435, [3] = 378 },  -- attack, defense, magic defense
  },
})

