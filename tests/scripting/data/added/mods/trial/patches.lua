-- Made up: new story-battle enemies (patch.enemy's copy_of).
patch.enemy(files.battle.epevent, 20, {
  copy_of = 3,
  stats = { hp = 2000 },
  own_ai = function(self, battle, party, enemies) return run() end,
})
patch.enemy(files.battle.epevent, 21, { copy_of = 3, model = 300, stats = { hp = 2100 } }) -- with a model of its own
patch.enemy(files.battle.epevent, 20, { stats = { exp = 5 } }) -- the copy again, without copy_of
patch.enemy(files.battle.epevent, 7, { copy_of = 3 })  -- 7 is the disc's: reported, skipped
patch.enemy(files.battle.epevent, 21, { copy_of = 7 }) -- 21 is a copy of 3: reported, skipped
patch.enemy(files.battle.epevent, 22, { copy_of = 9 }) -- no enemy 9: reported, skipped, not listed
patch.enemy(files.battle.epevent, 23, { copy_of = 20 }) -- a copy of a copy: reported, skipped
patch.enemy(files.battle.epevent, 24, { copy_of = 3 }) -- in its source's model, after one that has its own
