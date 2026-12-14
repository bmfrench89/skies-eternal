-- Made up: two battle files holding one enemy, the same bytes (as ecinit078 and 119 do).
enemy {
  source = { id = 0, program = 0x7002, record = 0x7102 },
  stats = { hp = 80 },
  ai = function(self, battle, party, enemies) return guard() end,
}
