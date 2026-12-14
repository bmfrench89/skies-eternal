-- Made up: one field map's copy, and one world-map block.
patch.enemy(files.field.a001a_ep, 0, { stats = { hp = 70 } }, { here = true })
patch.enemy(files.field.a099a_ep, 0, {
  own_ai = function(self, battle, party, enemies) return run() end,
}, { block = 2 })
patch.formations(files.field.a099a_ep, { [0] = { id = 5 } }, { block = 2 })
patch.formations(files.field.a099a_ep, { [0] = { id = 6 } }, { block = 3 }) -- no block 3: reported, skipped
patch.enemy(files.battle.ecinit119, 0, { stats = { hp = 90 } }, { here = true })
