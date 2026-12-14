-- Made up patches.
patch.enemy(files.battle.ecinit001, 0, { stats = { hp = 99 } })
patch.formations(files.field.a001a_ep, { [2] = { id = 9 } })
patch.enemy(files.battle.ecinit001, 7, { stats = { hp = 1 } }) -- no enemy 7: reported, skipped
-- Made up: this record alone runs; the program's other records keep second's ai.
patch.enemy(files.battle.ecinit001, 0, {
  own_ai = function(self, battle, party, enemies) return run() end,
})
