-- Rare Finds: who carries the four weapons of tables/rare_weapons.lua.
--
-- A drop row is tried in order and the first whose chance comes up is the drop
-- (docs/enemy-scripts.md, "Stats and drops"). On the disc each of these enemies uses its
-- first two rows (a find of its own, then a Moonberry) and leaves the last two empty, so
-- the weapon goes in the third: 4 in 100 when the first two miss, about 1 in 26 for each
-- one beaten. The disc's own rows are left as they are.
--
-- A patch reaches the enemy's copies in the map's other rooms (the same bytes on the disc),
-- and only random battles on foot: the battle files' copies (battle/ecinit*) keep theirs.

-- The Temple of Pyrynn (route 109): the Gale Crescent, Aika's.
patch.enemy(files.field.a109b_ep, 27, {
  stats = { drops = { [3] = { chance = 4, count = 1, item = 75 } } },
})

-- The sewers below Valua (route 106): the Harpoon Arm, Drachma's.
patch.enemy(files.field.a106a_ep, 23, {
  stats = { drops = { [3] = { chance = 4, count = 1, item = 76 } } },
})

-- Daccat's island (route 115): the Heartbreaker, Gilder's.
patch.enemy(files.field.a115b_ep, 11, {
  stats = { drops = { [3] = { chance = 4, count = 1, item = 77 } } },
})

-- Glacia (route 123): the Prince's Sabre, Enrique's.
patch.enemy(files.field.a123b_ep, 66, {
  stats = { drops = { [3] = { chance = 4, count = 1, item = 78 } } },
})
