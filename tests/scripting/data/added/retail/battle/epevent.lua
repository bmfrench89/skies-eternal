-- Made up: a story-battle file with two enemies, 3 and 7.
enemy {
  source = { id = 3, program = 0x7301, record = 0x7401 },
  stats = { hp = 300 },
  ai = function(self, battle, party, enemies) return guard() end,
}
enemy {
  source = { id = 7, program = 0x7302, record = 0x7402 },
  stats = { hp = 700 },
  ai = function(self, battle, party, enemies) return guard() end,
}
