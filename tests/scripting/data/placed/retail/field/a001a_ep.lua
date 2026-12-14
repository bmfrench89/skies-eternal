-- Made up: another field map with the same enemy, the same bytes.
formations {
  source = { block = 0x7203 },
  formations = {
    [0] = { id = 1, group = 0, enemies = { 0 } },
  },
}
enemy {
  source = { id = 0, program = 0x7001, record = 0x7101 },
  stats = { hp = 50 },
  ai = function(self, battle, party, enemies) return guard() end,
}
