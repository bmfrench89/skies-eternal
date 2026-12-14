-- Made up: a world-map-like file with two encounter blocks and one enemy in both.
formations {
  source = { block = 0x7201 },
  formations = {
    [0] = { id = 1, group = 0, enemies = { 0 } },
  },
}
formations {
  source = { block = 0x7202 },
  formations = {
    [0] = { id = 1, group = 0, enemies = { 0 } },
  },
}
enemy {
  source = { id = 0, program = 0x7001, record = 0x7101 },
  stats = { hp = 50 },
  ai = function(self, battle, party, enemies) return guard() end,
}
