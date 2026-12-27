-- islands.lua: the Twin Dragon Pagoda's rock on the world map (docs/modding/islands.md). It hangs from
-- Yafutoma's landing (4035), to the south (-z on the map) and above the high clouds, where only the
-- Delphinus with her last engine can fly, and its own landing looks back at Yafutoma. The model is made by
-- tools/mods/twin_dragon_pagoda/isle.py; the landing's entry is M04362 in events/add/me099.lua.
island {
  file = "isle362.mld",
  near = 4035,
  at = { 0, -320 },
  height = 240,
  landings = {
    [4362] = { name = "Twin Dragon Pagoda", reach = 110 },
  },
}
